// Copyright (c) 2026 ath engine team
#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
#define ATH_FORCEINLINE __forceinline
#define ATH_NOINLINE __declspec(noinline)
#define ATH_DEBUGBREAK() __debugbreak()
#else
#define ATH_FORCEINLINE inline __attribute__((always_inline))
#define ATH_NOINLINE __attribute__((noinline))
#define ATH_DEBUGBREAK() __builtin_trap()
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define ATH_LIKELY(x) (!!(x))
#define ATH_UNLIKELY(x) (!!(x))
#else
#define ATH_LIKELY(x) (__builtin_expect(!!(x), 1))
#define ATH_UNLIKELY(x) (__builtin_expect(!!(x), 0))
#endif

#ifndef ATH_CACHE_LINE
#define ATH_CACHE_LINE 64
#endif

// Largest single allocation the engine accepts; Core.Build.cs defines the same value for dependent modules.
#ifndef ATH_MAX_ALLOC_BYTES
#define ATH_MAX_ALLOC_BYTES 0x7FFFFFFF
#endif

namespace ath
{
	using int8 = std::int8_t;
	using int16 = std::int16_t;
	using int32 = std::int32_t;
	using int64 = std::int64_t;
	using uint8 = std::uint8_t;
	using uint16 = std::uint16_t;
	using uint32 = std::uint32_t;
	using uint64 = std::uint64_t;
	using SIZE_T = std::size_t;

	// Negative values are failures; the numeric values are stable because they are written into crash reports
	// and replication traces.
	enum ERESULT : int32
	{
		ERESULT_OK = 0,
		ERESULT_FAIL = -1,
		ERESULT_OUTOFMEMORY = -2,
		ERESULT_INVALIDARG = -3,
		ERESULT_NOTFOUND = -4,
		ERESULT_CORRUPT = -5,
		ERESULT_TIMEOUT = -6,
		ERESULT_IOERROR = -7,
		ERESULT_OVERFLOW = -8,
		ERESULT_BUSY = -9,
	};

	[[nodiscard]] constexpr bool Succeeded(ERESULT R) { return R >= 0; }
	[[nodiscard]] constexpr bool Failed(ERESULT R) { return R < 0; }

	constexpr uint32 MIN_ALIGNMENT = 16;
	constexpr uint32 PAGE_SIZE_BYTES = 4096;
	constexpr uint32 LARGE_PAGE_SIZE_BYTES = 2u * 1024u * 1024u;

	[[nodiscard]] constexpr bool IsPowerOfTwo(uint64 V) { return V != 0 && (V & (V - 1)) == 0; }

	// Align must be a power of two; the caller checks overflow with AlignUpChecked when sizes come from disk or network.
	[[nodiscard]] constexpr uint64 AlignUp(uint64 V, uint64 Align) { return (V + Align - 1) & ~(Align - 1); }
	[[nodiscard]] constexpr uint64 AlignDown(uint64 V, uint64 Align) { return V & ~(Align - 1); }

	[[nodiscard]] constexpr bool AlignUpChecked(uint64 V, uint64 Align, uint64& Out)
	{
		if (!IsPowerOfTwo(Align) || V > UINT64_MAX - (Align - 1))
		{
			return false;
		}
		Out = AlignUp(V, Align);
		return true;
	}

	[[nodiscard]] ATH_FORCEINLINE bool IsAligned(const void* P, uint64 Align)
	{
		return (reinterpret_cast<std::uintptr_t>(P) & (Align - 1)) == 0;
	}
}
