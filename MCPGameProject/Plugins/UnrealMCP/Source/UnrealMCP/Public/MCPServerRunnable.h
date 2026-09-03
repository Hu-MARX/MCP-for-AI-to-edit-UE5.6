#pragma once

#include "CoreMinimal.h"
#include "HAL/Runnable.h"
#include "Sockets.h"
#include "Interfaces/IPv4/IPv4Address.h"

class UUnrealMCPBridge;

/**
 * Runnable class for the MCP server thread
 */
class FMCPServerRunnable : public FRunnable
{
public:
	FMCPServerRunnable(UUnrealMCPBridge* InBridge, TSharedPtr<FSocket> InListenerSocket);
	virtual ~FMCPServerRunnable();

	// FRunnable interface
	virtual bool Init() override;
	virtual uint32 Run() override;
	virtual void Stop() override;
	virtual void Exit() override;

protected:
	// Serve one connected client until disconnect or idle timeout (newline-delimited JSON framing)
	void ServeClient(TSharedPtr<FSocket> ClientSocket);
	// Parse and execute one complete JSON message, send back the response line
	void ProcessOneMessage(TSharedPtr<FSocket> Client, const FString& Message);
	// Send the full buffer, looping on partial sends
	static bool SendAll(TSharedPtr<FSocket> Client, const uint8* Data, int32 Length);

private:
	UUnrealMCPBridge* Bridge;
	TSharedPtr<FSocket> ListenerSocket;
	bool bRunning;
}; 