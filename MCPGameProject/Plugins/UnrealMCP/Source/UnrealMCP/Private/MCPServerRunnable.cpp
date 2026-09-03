#include "MCPServerRunnable.h"
#include "UnrealMCPBridge.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/ScopeLock.h"
#include "HAL/PlatformTime.h"

FMCPServerRunnable::FMCPServerRunnable(UUnrealMCPBridge* InBridge, TSharedPtr<FSocket> InListenerSocket)
    : Bridge(InBridge)
    , ListenerSocket(InListenerSocket)
    , bRunning(true)
{
    UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Created server runnable"));
}

FMCPServerRunnable::~FMCPServerRunnable()
{
    // Note: We don't delete the sockets here as they're owned by the bridge
}

bool FMCPServerRunnable::Init()
{
    return true;
}

uint32 FMCPServerRunnable::Run()
{
    UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Server thread starting..."));

    while (bRunning)
    {
        bool bPending = false;
        if (ListenerSocket->HasPendingConnection(bPending) && bPending)
        {
            TSharedPtr<FSocket> NewClient = MakeShareable(ListenerSocket->Accept(TEXT("MCPClient")));
            if (NewClient.IsValid())
            {
                UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Client connection accepted"));

                NewClient->SetNoDelay(true);
                int32 SocketBufferSize = 1024 * 1024; // 1MB, large responses must not truncate
                NewClient->SetSendBufferSize(SocketBufferSize, SocketBufferSize);
                NewClient->SetReceiveBufferSize(SocketBufferSize, SocketBufferSize);

                // Serve this client until it disconnects or goes idle.
                // Clients queue in the listen backlog and are served one at a time.
                ServeClient(NewClient);

                NewClient->Close();
                UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Client session ended"));
            }
        }

        // Small sleep to prevent tight loop
        FPlatformProcess::Sleep(0.01f);
    }

    UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Server thread stopping"));
    return 0;
}

void FMCPServerRunnable::Stop()
{
    bRunning = false;
}

void FMCPServerRunnable::Exit()
{
}

bool FMCPServerRunnable::SendAll(TSharedPtr<FSocket> Client, const uint8* Data, int32 Length)
{
    int32 TotalSent = 0;
    while (TotalSent < Length)
    {
        int32 BytesSent = 0;
        if (!Client->Send(Data + TotalSent, Length - TotalSent, BytesSent))
        {
            return false;
        }
        if (BytesSent <= 0)
        {
            return false;
        }
        TotalSent += BytesSent;
    }
    return true;
}

void FMCPServerRunnable::ServeClient(TSharedPtr<FSocket> Client)
{
    // Newline-delimited JSON framing: one complete JSON object per line, both ways.
    // JSON serializers never emit raw newlines inside strings, so '\n' is a safe delimiter.
    TArray<uint8> Pending;
    uint8 RecvBuffer[4096];
    double LastActivitySeconds = FPlatformTime::Seconds();
    const double IdleTimeoutSeconds = 300.0;

    while (bRunning && Client.IsValid())
    {
        int32 BytesRead = 0;
        if (Client->Recv(RecvBuffer, sizeof(RecvBuffer), BytesRead))
        {
            if (BytesRead == 0)
            {
                // FSocketBSD::Recv returns true/0 for a non-blocking socket with no data
                // available ("would block") — this is NOT a disconnect.
                if (FPlatformTime::Seconds() - LastActivitySeconds > IdleTimeoutSeconds)
                {
                    UE_LOG(LogTemp, Warning, TEXT("MCPServerRunnable: Client idle timeout, closing"));
                    return;
                }
                FPlatformProcess::Sleep(0.005f);
                continue;
            }
            LastActivitySeconds = FPlatformTime::Seconds();
            Pending.Append(RecvBuffer, BytesRead);

            // Process every complete line currently buffered
            for (;;)
            {
                int32 NewlineIndex = INDEX_NONE;
                for (int32 i = 0; i < Pending.Num(); ++i)
                {
                    if (Pending[i] == '\n')
                    {
                        NewlineIndex = i;
                        break;
                    }
                }
                if (NewlineIndex == INDEX_NONE)
                {
                    break; // wait for more data
                }

                FString Message;
                if (NewlineIndex > 0)
                {
                    FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Pending.GetData()), NewlineIndex);
                    Message = FString(Converter.Length(), Converter.Get());
                }
                Pending.RemoveAt(0, NewlineIndex + 1, EAllowShrinking::No);

                if (!Message.IsEmpty())
                {
                    ProcessOneMessage(Client, Message);
                    LastActivitySeconds = FPlatformTime::Seconds();
                }
            }
        }
        else
        {
            // Recv() == false: graceful disconnect or socket error (streaming socket)
            return;
        }
    }
}

void FMCPServerRunnable::ProcessOneMessage(TSharedPtr<FSocket> Client, const FString& Message)
{
    TSharedPtr<FJsonObject> JsonObject;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Message);

    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("MCPServerRunnable: Failed to parse JSON (length %d)"), Message.Len());
        return;
    }

    // Accept both {"type": ...} and {"command": ...} request shapes
    FString CommandType;
    if (!JsonObject->TryGetStringField(TEXT("type"), CommandType))
    {
        JsonObject->TryGetStringField(TEXT("command"), CommandType);
    }
    if (CommandType.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("MCPServerRunnable: Missing 'type' field in command"));
        return;
    }

    TSharedPtr<FJsonObject> Params = MakeShareable(new FJsonObject());
    if (JsonObject->HasField(TEXT("params")))
    {
        TSharedPtr<FJsonValue> ParamsValue = JsonObject->TryGetField(TEXT("params"));
        if (ParamsValue.IsValid() && ParamsValue->Type == EJson::Object)
        {
            Params = ParamsValue->AsObject();
        }
    }

    UE_LOG(LogTemp, Display, TEXT("MCPServerRunnable: Executing command: %s"), *CommandType);

    FString Response = Bridge->ExecuteCommand(CommandType, Params);

    // UE's JSON writer pretty-prints with raw \r\n; our framing is one JSON object
    // per line, so strip them (raw control chars never occur inside serialized strings).
    Response.ReplaceInline(TEXT("\r"), TEXT(""));
    Response.ReplaceInline(TEXT("\n"), TEXT(""));

    FTCHARToUTF8 ResponseUtf8(*Response);
    if (!SendAll(Client, reinterpret_cast<const uint8*>(ResponseUtf8.Get()), ResponseUtf8.Length()))
    {
        UE_LOG(LogTemp, Warning, TEXT("MCPServerRunnable: Failed to send response (%d bytes)"), ResponseUtf8.Length());
        return;
    }
    static const uint8 NewlineByte = (uint8)'\n';
    SendAll(Client, &NewlineByte, 1);
}
