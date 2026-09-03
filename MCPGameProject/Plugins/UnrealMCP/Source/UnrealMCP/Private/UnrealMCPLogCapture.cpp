#include "UnrealMCPLogCapture.h"

#include "Logging/LogMacros.h"

FMCPLogCapture& FMCPLogCapture::Get()
{
    static FMCPLogCapture Instance;
    return Instance;
}

void FMCPLogCapture::Install()
{
    if (GLog)
    {
        GLog->AddOutputDevice(this);
    }
}

void FMCPLogCapture::Uninstall()
{
    if (GLog)
    {
        GLog->RemoveOutputDevice(this);
    }
}

void FMCPLogCapture::Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category)
{
    if (Verbosity == ELogVerbosity::NoLogging || !V)
    {
        return;
    }

    FEntry Entry;
    Entry.Timestamp = FDateTime::Now();
    Entry.Category = Category.ToString();
    Entry.Verbosity = ToString(Verbosity);
    Entry.Text = V;
    // strip trailing newlines for compact JSON
    Entry.Text.TrimEndInline();

    FScopeLock Lock(&Mutex);
    if (Buffer.Num() < MaxEntries)
    {
        Buffer.Add(MoveTemp(Entry));
    }
    else
    {
        Buffer[Head] = MoveTemp(Entry);
    }
    Head = (Head + 1) % MaxEntries;
}

TArray<FMCPLogCapture::FEntry> FMCPLogCapture::GetEntries(const FString& CategoryFilter, ELogVerbosity::Type MinSeverity, int32 MaxCount) const
{
    TArray<FEntry> Result;
    FScopeLock Lock(&Mutex);

    const int32 Count = Buffer.Num();
    if (Count == 0)
    {
        return Result;
    }

    for (int32 i = 0; i < Count && Result.Num() < MaxCount; ++i)
    {
        // newest entry first
        const int32 Index = (Count < MaxEntries)
            ? (Count - 1 - i)
            : (Head - 1 - i + MaxEntries) % MaxEntries;
        const FEntry& E = Buffer[Index];

        ELogVerbosity::Type V = ELogVerbosity::All;
        if (E.Verbosity == TEXT("Error")) V = ELogVerbosity::Error;
        else if (E.Verbosity == TEXT("Fatal")) V = ELogVerbosity::Fatal;
        else if (E.Verbosity == TEXT("Warning")) V = ELogVerbosity::Warning;
        else if (E.Verbosity == TEXT("Display")) V = ELogVerbosity::Display;
        else if (E.Verbosity == TEXT("Log")) V = ELogVerbosity::Log;
        else if (E.Verbosity == TEXT("Verbose")) V = ELogVerbosity::Verbose;
        else if (E.Verbosity == TEXT("VeryVerbose")) V = ELogVerbosity::VeryVerbose;
        if (V > MinSeverity)
        {
            continue;
        }
        if (!CategoryFilter.IsEmpty() && !E.Category.Contains(CategoryFilter, ESearchCase::IgnoreCase))
        {
            continue;
        }
        Result.Add(E);
    }
    return Result;
}
