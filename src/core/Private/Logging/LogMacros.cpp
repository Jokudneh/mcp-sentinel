// Copyright (c) 2026 ath engine team
#include "Logging/LogMacros.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "CoreMinimal.h"

ATH_DEFINE_LOG_CATEGORY(LogTemp, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogCore, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogMemory, Warning, Verbose);
ATH_DEFINE_LOG_CATEGORY(LogRHI, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogNet, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogPak, Log, Verbose);
ATH_DEFINE_LOG_CATEGORY(LogRenderer, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogPhysics, Warning, Verbose);
ATH_DEFINE_LOG_CATEGORY(LogAudio, Log, Verbose);
ATH_DEFINE_LOG_CATEGORY(LogOnline, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogSlate, Warning, Verbose);
ATH_DEFINE_LOG_CATEGORY(LogEditor, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogWorld, Log, VeryVerbose);
ATH_DEFINE_LOG_CATEGORY(LogInput, Warning, Verbose);

namespace ath
{
	namespace
	{
		constexpr uint32 LINE_BYTES = 1024;

		// GLogSinkLock serializes the history ring, the sink pointer and sink calls; it is held only inside
		// LogInternal, CopyRecentLogLines and SetLogSink, and never while a caller's own lock is being taken.
		std::mutex GLogSinkLock;
		void (*GLogSink)(const char*, uint32) = nullptr;

		char GHistory[LOG_HISTORY_LINES][LOG_HISTORY_LINE_BYTES];
		uint32 GHistoryHead = 0;
		uint32 GHistoryCount = 0;

		FLogCategory* const GCategories[] = {
			&LogTemp, &LogCore, &LogMemory, &LogRHI, &LogNet, &LogPak, &LogRenderer,
			&LogPhysics, &LogAudio, &LogOnline, &LogSlate, &LogEditor, &LogWorld, &LogInput,
		};

		void StderrSink(const char* Line, uint32 Length)
		{
			std::fwrite(Line, 1, Length, stderr);
		}

		const char* VerbosityName(ELogVerbosity V)
		{
			static const char* const Names[] = {"None", "Fatal", "Error", "Warning", "Display", "Log", "Verbose", "VeryVerbose"};
			return Names[static_cast<uint8>(V)];
		}

		uint64 NowMillis()
		{
			using namespace std::chrono;
			return static_cast<uint64>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
		}

		void RememberLine(const char* Line, uint32 Length)
		{
			char* Slot = GHistory[GHistoryHead];
			const uint32 Take = Length < LOG_HISTORY_LINE_BYTES - 1 ? Length : LOG_HISTORY_LINE_BYTES - 1;
			std::memcpy(Slot, Line, Take);
			Slot[Take] = '\0';
			GHistoryHead = (GHistoryHead + 1) % LOG_HISTORY_LINES;
			if (GHistoryCount < LOG_HISTORY_LINES)
			{
				++GHistoryCount;
			}
		}
	}

	void SetLogSink(void (*Sink)(const char*, uint32))
	{
		std::lock_guard<std::mutex> Guard(GLogSinkLock);
		GLogSink = Sink;
	}

	bool SetCategoryVerbosity(const char* CategoryName, ELogVerbosity Verbosity)
	{
		if (CategoryName == nullptr)
		{
			return false;
		}
		for (FLogCategory* Category : GCategories)
		{
			if (std::strcmp(Category->Name, CategoryName) == 0)
			{
				Category->RuntimeVerbosity.store(static_cast<uint8>(Verbosity), std::memory_order_relaxed);
				return true;
			}
		}
		return false;
	}

	uint32 CopyRecentLogLines(char* Out, uint32 Capacity)
	{
		if (Out == nullptr || Capacity == 0)
		{
			return 0;
		}
		std::lock_guard<std::mutex> Guard(GLogSinkLock);
		uint32 Written = 0;
		const uint32 First = (GHistoryHead + LOG_HISTORY_LINES - GHistoryCount) % LOG_HISTORY_LINES;
		for (uint32 i = 0; i < GHistoryCount; ++i)
		{
			const char* Line = GHistory[(First + i) % LOG_HISTORY_LINES];
			const uint32 N = static_cast<uint32>(std::strlen(Line)) + 1;
			if (Written + N > Capacity)
			{
				break;
			}
			std::memcpy(Out + Written, Line, N);
			Written += N;
		}
		return Written;
	}

	void LogInternal(const FLogCategory& Category, ELogVerbosity Verbosity, const char* Format, ...)
	{
		char Line[LINE_BYTES];
		const uint64 Ms = NowMillis();
		int Prefix = std::snprintf(Line, sizeof(Line), "[%llu.%03llu] %s: %s: ", Ms / 1000, Ms % 1000, Category.Name, VerbosityName(Verbosity));
		if (Prefix < 0 || static_cast<uint32>(Prefix) >= sizeof(Line) - 2)
		{
			return;
		}
		std::va_list Args;
		va_start(Args, Format);
		int Body = std::vsnprintf(Line + Prefix, sizeof(Line) - Prefix - 2, Format, Args);
		va_end(Args);
		if (Body < 0)
		{
			Body = 0;
		}
		uint32 Total = static_cast<uint32>(Prefix + Body);
		if (Total > sizeof(Line) - 2)
		{
			Total = sizeof(Line) - 2;
		}
		Line[Total++] = '\n';
		Line[Total] = '\0';

		std::lock_guard<std::mutex> Guard(GLogSinkLock);
		RememberLine(Line, Total);
		(GLogSink != nullptr ? GLogSink : &StderrSink)(Line, Total);
	}

	void FlushLogHistoryToSink()
	{
		std::lock_guard<std::mutex> Guard(GLogSinkLock);
		void (*Sink)(const char*, uint32) = GLogSink != nullptr ? GLogSink : &StderrSink;
		const uint32 First = (GHistoryHead + LOG_HISTORY_LINES - GHistoryCount) % LOG_HISTORY_LINES;
		for (uint32 i = 0; i < GHistoryCount; ++i)
		{
			const char* Line = GHistory[(First + i) % LOG_HISTORY_LINES];
			Sink(Line, static_cast<uint32>(std::strlen(Line)));
		}
	}
}
