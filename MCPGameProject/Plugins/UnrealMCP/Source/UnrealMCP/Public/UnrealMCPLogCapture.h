#pragma once

#include "CoreMinimal.h"
#include "Misc/OutputDevice.h"

/**
 * Captures the editor output log into a thread-safe ring buffer so MCP agents
 * can read back errors/warnings instead of eyeballing the Output Log window.
 */
class FMCPLogCapture : public FOutputDevice
{
public:
	struct FEntry
	{
		FDateTime Timestamp;
		FString Category;
		FString Verbosity;
		FString Text;
	};

	static FMCPLogCapture& Get();

	void Install();
	void Uninstall();

	/** Returns the newest entries first. CategoryFilter is a case-insensitive substring match. */
	TArray<FEntry> GetEntries(const FString& CategoryFilter, ELogVerbosity::Type MinSeverity, int32 MaxCount) const;

private:
	void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override;

	mutable FCriticalSection Mutex;
	TArray<FEntry> Buffer;
	int32 Head = 0;
	static constexpr int32 MaxEntries = 4000;
};
