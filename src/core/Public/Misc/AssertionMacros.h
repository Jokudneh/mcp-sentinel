// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

#ifndef ATH_ENABLE_ENSURE
#define ATH_ENABLE_ENSURE 1
#endif

#ifndef ATH_CHECK_LEVEL
#define ATH_CHECK_LEVEL 2
#endif

namespace ath
{
	// Thrown by verify-style helpers on paths that cannot continue but must unwind (asset loading, pak mounting).
	// Never thrown across a module boundary compiled with -fno-exceptions; those use ERESULT instead.
	struct FError
	{
		ERESULT Code;
		const char* File;
		int32 Line;
		char Message[192];
	};

	enum class EAssertKind : uint8
	{
		Check,
		Ensure,
		Verify,
	};

	// One slot of the post-mortem ring. Strings are truncated copies so the record stays valid after the
	// offending frame unwinds; the crash reporter reads the ring from the faulting thread.
	struct FAssertRecord
	{
		EAssertKind Kind;
		int32 Line;
		uint64 Sequence;
		char File[48];
		char Expr[96];
	};

	constexpr uint32 ASSERT_RECORD_RING = 32;

	using FAssertHandler = void (*)(EAssertKind Kind, const char* Expr, const char* File, int32 Line, const char* Message);

	// Handler is read on every failed assert and written only at startup; release/acquire is sufficient.
	void SetAssertHandler(FAssertHandler Handler);
	[[nodiscard]] FAssertHandler GetAssertHandler();

	[[noreturn]] void AssertFailFatal(EAssertKind Kind, const char* Expr, const char* File, int32 Line, const char* Format, ...);

	// Returns false so ensureMsgf expands to an expression usable inside conditions. Fires once per call site.
	bool EnsureFailed(bool& bAlreadyFired, const char* Expr, const char* File, int32 Line, const char* Format, ...);

	[[nodiscard]] uint32 GetEnsureFireCount();
	void ResetEnsureState();

	// Copies up to MaxRecords of the most recent failures, newest first. Returns the number copied.
	[[nodiscard]] uint32 GetRecentAssertRecords(FAssertRecord* Out, uint32 MaxRecords);

	[[nodiscard]] ERESULT MakeErrorFromErrno(int ErrnoValue);
	[[nodiscard]] FError MakeError(ERESULT Code, const char* File, int32 Line, const char* Format, ...);
}

#if ATH_CHECK_LEVEL >= 1
#define check(expr) (ATH_LIKELY(!!(expr)) ? (void)0 : ::ath::AssertFailFatal(::ath::EAssertKind::Check, #expr, __FILE__, __LINE__, ""))
#define checkf(expr, ...) (ATH_LIKELY(!!(expr)) ? (void)0 : ::ath::AssertFailFatal(::ath::EAssertKind::Check, #expr, __FILE__, __LINE__, __VA_ARGS__))
#define checkNoEntry() ::ath::AssertFailFatal(::ath::EAssertKind::Check, "checkNoEntry", __FILE__, __LINE__, "unreachable code was entered")
#else
#define check(expr) ((void)0)
#define checkf(expr, ...) ((void)0)
#define checkNoEntry() ATH_DEBUGBREAK()
#endif

// checkSlow guards invariants whose evaluation is too expensive for Development builds (O(n) scans of containers).
#if ATH_CHECK_LEVEL >= 2
#define checkSlow(expr) check(expr)
#define checkSlowf(expr, ...) checkf(expr, __VA_ARGS__)
#else
#define checkSlow(expr) ((void)0)
#define checkSlowf(expr, ...) ((void)0)
#endif

// verify always evaluates its argument, including in builds where check compiles out.
#define verify(expr) (ATH_LIKELY(!!(expr)) ? (void)0 : ::ath::AssertFailFatal(::ath::EAssertKind::Verify, #expr, __FILE__, __LINE__, ""))
#define verifyf(expr, ...) (ATH_LIKELY(!!(expr)) ? (void)0 : ::ath::AssertFailFatal(::ath::EAssertKind::Verify, #expr, __FILE__, __LINE__, __VA_ARGS__))

// ensure is a statement and reports once per call site; the condition is still evaluated when ensures are off.
// ensureMsgf is the expression form, usable as `if (!ensureMsgf(Ptr != nullptr, "null %s", Name))`.
#if ATH_ENABLE_ENSURE
#define ensure(expr) \
	do { \
		static bool bEnsureFired_ = false; \
		if (ATH_UNLIKELY(!(expr))) { ::ath::EnsureFailed(bEnsureFired_, #expr, __FILE__, __LINE__, ""); } \
	} while (0)
#define ensureMsgf(expr, ...) \
	(ATH_LIKELY(!!(expr)) ? true : ([](const char* Expr_, const char* File_, int Line_, auto... Args_) { \
		static bool bFired_ = false; \
		return ::ath::EnsureFailed(bFired_, Expr_, File_, Line_, Args_...); \
	})(#expr, __FILE__, __LINE__, __VA_ARGS__))
#else
#define ensure(expr) do { (void)(!!(expr)); } while (0)
#define ensureMsgf(expr, ...) (!!(expr))
#endif
