// Copyright (c) 2026 ath engine team
#include "Misc/AssertionMacros.h"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MAX_ENSURE_REPORTS = 64;
		constexpr uint32 MESSAGE_BYTES = 512;
		constexpr uint32 RING_MASK = ASSERT_RECORD_RING - 1;
		static_assert(IsPowerOfTwo(ASSERT_RECORD_RING));

		std::atomic<FAssertHandler> GAssertHandler{nullptr};
		std::atomic<uint32> GEnsureFireCount{0};
		std::atomic<bool> GInFatalAssert{false};

		// Slots are claimed with fetch_add on GRecordSequence; a reader may observe a slot mid-write, which only
		// matters in the crash reporter where torn strings are acceptable and always NUL terminated.
		FAssertRecord GRecords[ASSERT_RECORD_RING];
		std::atomic<uint64> GRecordSequence{0};

		void FormatMessage(char* Out, uint32 OutSize, const char* Format, std::va_list Args)
		{
			if (Format == nullptr || Format[0] == '\0')
			{
				Out[0] = '\0';
				return;
			}
			const int Written = std::vsnprintf(Out, OutSize, Format, Args);
			if (Written < 0)
			{
				Out[0] = '\0';
			}
		}

		void DefaultHandler(EAssertKind Kind, const char* Expr, const char* File, int32 Line, const char* Message)
		{
			const char* KindName = Kind == EAssertKind::Ensure ? "ensure" : (Kind == EAssertKind::Verify ? "verify" : "check");
			std::fprintf(stderr, "[%s] failed: %s at %s:%d %s\n", KindName, Expr, File, Line, Message);
			std::fflush(stderr);
		}

		const char* StripDirectories(const char* Path)
		{
			const char* Last = Path;
			for (const char* P = Path; *P != '\0'; ++P)
			{
				if (*P == '/' || *P == '\\')
				{
					Last = P + 1;
				}
			}
			return Last;
		}

		void CopyTruncated(char* Dst, uint32 DstSize, const char* Src)
		{
			const SIZE_T N = std::strlen(Src);
			const SIZE_T Take = N < DstSize - 1 ? N : DstSize - 1;
			std::memcpy(Dst, Src, Take);
			Dst[Take] = '\0';
		}

		void PushRecord(EAssertKind Kind, const char* Expr, const char* File, int32 Line)
		{
			const uint64 Seq = GRecordSequence.fetch_add(1, std::memory_order_relaxed);
			FAssertRecord& R = GRecords[Seq & RING_MASK];
			R.Kind = Kind;
			R.Line = Line;
			R.Sequence = Seq;
			CopyTruncated(R.File, sizeof(R.File), StripDirectories(File));
			CopyTruncated(R.Expr, sizeof(R.Expr), Expr);
		}
	}

	void SetAssertHandler(FAssertHandler Handler)
	{
		GAssertHandler.store(Handler, std::memory_order_release);
	}

	FAssertHandler GetAssertHandler()
	{
		FAssertHandler H = GAssertHandler.load(std::memory_order_acquire);
		return H != nullptr ? H : &DefaultHandler;
	}

	void AssertFailFatal(EAssertKind Kind, const char* Expr, const char* File, int32 Line, const char* Format, ...)
	{
		PushRecord(Kind, Expr, File, Line);
		// A second fatal assert on another thread must not recurse into the handler; it parks until the first one aborts.
		bool bExpected = false;
		if (!GInFatalAssert.compare_exchange_strong(bExpected, true, std::memory_order_acq_rel))
		{
			for (;;)
			{
				std::abort();
			}
		}

		char Message[MESSAGE_BYTES];
		std::va_list Args;
		va_start(Args, Format);
		FormatMessage(Message, sizeof(Message), Format, Args);
		va_end(Args);

		UE_LOG(LogCore, Fatal, "%s failed: %s (%s:%d) %s", Kind == EAssertKind::Verify ? "verify" : "check", Expr, StripDirectories(File), Line, Message);
		GetAssertHandler()(Kind, Expr, File, Line, Message);
		ATH_DEBUGBREAK();
		std::abort();
	}

	bool EnsureFailed(bool& bAlreadyFired, const char* Expr, const char* File, int32 Line, const char* Format, ...)
	{
		const uint32 Count = GEnsureFireCount.fetch_add(1, std::memory_order_relaxed);
		if (bAlreadyFired || Count >= MAX_ENSURE_REPORTS)
		{
			return false;
		}
		bAlreadyFired = true;
		PushRecord(EAssertKind::Ensure, Expr, File, Line);

		char Message[MESSAGE_BYTES];
		std::va_list Args;
		va_start(Args, Format);
		FormatMessage(Message, sizeof(Message), Format, Args);
		va_end(Args);

		UE_LOG(LogCore, Error, "ensure failed: %s (%s:%d) %s", Expr, StripDirectories(File), Line, Message);
		GetAssertHandler()(EAssertKind::Ensure, Expr, File, Line, Message);
		return false;
	}

	uint32 GetEnsureFireCount()
	{
		return GEnsureFireCount.load(std::memory_order_relaxed);
	}

	void ResetEnsureState()
	{
		GEnsureFireCount.store(0, std::memory_order_relaxed);
	}

	uint32 GetRecentAssertRecords(FAssertRecord* Out, uint32 MaxRecords)
	{
		const uint64 Total = GRecordSequence.load(std::memory_order_acquire);
		const uint32 Available = Total < ASSERT_RECORD_RING ? static_cast<uint32>(Total) : ASSERT_RECORD_RING;
		const uint32 Count = Available < MaxRecords ? Available : MaxRecords;
		for (uint32 i = 0; i < Count; ++i)
		{
			Out[i] = GRecords[(Total - 1 - i) & RING_MASK];
		}
		return Count;
	}

	ERESULT MakeErrorFromErrno(int ErrnoValue)
	{
		switch (ErrnoValue)
		{
		case 0: return ERESULT_OK;
		case 2: return ERESULT_NOTFOUND;
		case 12: return ERESULT_OUTOFMEMORY;
		case 22: return ERESULT_INVALIDARG;
		case 16: return ERESULT_BUSY;
		case 110: return ERESULT_TIMEOUT;
		case 75: return ERESULT_OVERFLOW;
		case 5: return ERESULT_IOERROR;
		default: return ERESULT_FAIL;
		}
	}

	FError MakeError(ERESULT Code, const char* File, int32 Line, const char* Format, ...)
	{
		FError Error{};
		Error.Code = Code;
		Error.File = StripDirectories(File);
		Error.Line = Line;
		std::va_list Args;
		va_start(Args, Format);
		FormatMessage(Error.Message, sizeof(Error.Message), Format, Args);
		va_end(Args);
		return Error;
	}

	void DescribeResult(ERESULT Code, FString& Out)
	{
		const char* Name = "ERESULT_UNKNOWN";
		switch (Code)
		{
		case ERESULT_OK: Name = "ERESULT_OK"; break;
		case ERESULT_FAIL: Name = "ERESULT_FAIL"; break;
		case ERESULT_OUTOFMEMORY: Name = "ERESULT_OUTOFMEMORY"; break;
		case ERESULT_INVALIDARG: Name = "ERESULT_INVALIDARG"; break;
		case ERESULT_NOTFOUND: Name = "ERESULT_NOTFOUND"; break;
		case ERESULT_CORRUPT: Name = "ERESULT_CORRUPT"; break;
		case ERESULT_TIMEOUT: Name = "ERESULT_TIMEOUT"; break;
		case ERESULT_IOERROR: Name = "ERESULT_IOERROR"; break;
		case ERESULT_OVERFLOW: Name = "ERESULT_OVERFLOW"; break;
		case ERESULT_BUSY: Name = "ERESULT_BUSY"; break;
		}
		Out.Appendf("%s(%d)", Name, static_cast<int>(Code));
	}
}
