// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

#include <atomic>

namespace ath
{
	enum class ELogVerbosity : uint8
	{
		NoLogging = 0,
		Fatal,
		Error,
		Warning,
		Display,
		Log,
		Verbose,
		VeryVerbose,
	};

	// Runtime verbosity is an atomic so the console can lower noise without taking the log lock.
	struct FLogCategory
	{
		const char* Name;
		std::atomic<uint8> RuntimeVerbosity;
		uint8 CompileTimeMax;

		constexpr FLogCategory(const char* InName, ELogVerbosity Default, ELogVerbosity CompileMax)
			: Name(InName), RuntimeVerbosity(static_cast<uint8>(Default)), CompileTimeMax(static_cast<uint8>(CompileMax)) {}

		[[nodiscard]] bool IsSuppressed(ELogVerbosity V) const
		{
			const uint8 Level = static_cast<uint8>(V);
			return Level > CompileTimeMax || Level > RuntimeVerbosity.load(std::memory_order_relaxed);
		}
	};

	constexpr uint32 LOG_HISTORY_LINES = 64;
	constexpr uint32 LOG_HISTORY_LINE_BYTES = 256;

	// Serialized by GLogSinkLock inside the implementation; callers never hold it.
	void LogInternal(const FLogCategory& Category, ELogVerbosity Verbosity, const char* Format, ...);
	void SetLogSink(void (*Sink)(const char* Line, uint32 Length));

	// Console hook: `log LogNet Verbose`. Returns false for an unknown category name.
	[[nodiscard]] bool SetCategoryVerbosity(const char* CategoryName, ELogVerbosity Verbosity);

	// Copies the newest lines (oldest first) into Out as a flat NUL separated block for the crash reporter.
	// Returns the number of bytes written, never more than Capacity.
	[[nodiscard]] uint32 CopyRecentLogLines(char* Out, uint32 Capacity);

	// Replays the history ring to the active sink; called by the crash reporter before the process exits.
	void FlushLogHistoryToSink();
}

#define ATH_DECLARE_LOG_CATEGORY(Name) extern ::ath::FLogCategory Name
#define ATH_DEFINE_LOG_CATEGORY(Name, Default, CompileMax) ::ath::FLogCategory Name(#Name, ::ath::ELogVerbosity::Default, ::ath::ELogVerbosity::CompileMax)

#define UE_LOG(Category, Verbosity, ...) \
	do { \
		if (!(Category).IsSuppressed(::ath::ELogVerbosity::Verbosity)) \
		{ \
			::ath::LogInternal(Category, ::ath::ELogVerbosity::Verbosity, __VA_ARGS__); \
		} \
	} while (0)

ATH_DECLARE_LOG_CATEGORY(LogTemp);
ATH_DECLARE_LOG_CATEGORY(LogCore);
ATH_DECLARE_LOG_CATEGORY(LogMemory);
ATH_DECLARE_LOG_CATEGORY(LogRHI);
ATH_DECLARE_LOG_CATEGORY(LogNet);
ATH_DECLARE_LOG_CATEGORY(LogPak);
ATH_DECLARE_LOG_CATEGORY(LogRenderer);
ATH_DECLARE_LOG_CATEGORY(LogPhysics);
ATH_DECLARE_LOG_CATEGORY(LogAudio);
ATH_DECLARE_LOG_CATEGORY(LogOnline);
ATH_DECLARE_LOG_CATEGORY(LogSlate);
ATH_DECLARE_LOG_CATEGORY(LogEditor);
ATH_DECLARE_LOG_CATEGORY(LogWorld);
ATH_DECLARE_LOG_CATEGORY(LogInput);
