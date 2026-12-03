// Copyright (c) 2026 ath engine team
#pragma once

// Umbrella header for translation units that need the base vocabulary: fixed-width integers, ERESULT,
// the container and string types, logging and the assertion family. Keep this list short; every .cpp pays
// for it. Anything heavier (atomics-heavy allocators, platform headers) is included explicitly by users.

#include "HAL/Platform.h"
#include "Misc/AssertionMacros.h"
#include "Logging/LogMacros.h"
#include "Containers/Array.h"
#include "Containers/String.h"

namespace ath
{
	// Version baked into every binary; the numbers are injected by Target.cs through GlobalDefinitions.
#ifndef ATH_VERSION_MAJOR
#define ATH_VERSION_MAJOR 41
#endif
#ifndef ATH_VERSION_MINOR
#define ATH_VERSION_MINOR 30
#endif

	struct FBuildInfo
	{
		static constexpr uint32 MAJOR = ATH_VERSION_MAJOR;
		static constexpr uint32 MINOR = ATH_VERSION_MINOR;
		static constexpr const char* CHANNEL = "beta";

		[[nodiscard]] static constexpr uint32 Packed() { return (MAJOR << 16) | MINOR; }
		[[nodiscard]] static constexpr bool IsCompatibleWith(uint32 PackedOther)
		{
			// Major must match exactly; minors are forward compatible within a major.
			return (PackedOther >> 16) == MAJOR && (PackedOther & 0xFFFFu) <= MINOR;
		}
	};

	template <typename T>
	[[nodiscard]] constexpr T Min(T A, T B) { return B < A ? B : A; }

	template <typename T>
	[[nodiscard]] constexpr T Max(T A, T B) { return A < B ? B : A; }

	template <typename T>
	[[nodiscard]] constexpr T Clamp(T V, T Lo, T Hi) { return V < Lo ? Lo : (Hi < V ? Hi : V); }

	template <typename T, SIZE_T N>
	[[nodiscard]] constexpr uint32 ArrayCount(const T (&)[N]) { return static_cast<uint32>(N); }

	template <typename T>
	constexpr void Swap(T& A, T& B)
	{
		T Tmp = static_cast<T&&>(A);
		A = static_cast<T&&>(B);
		B = static_cast<T&&>(Tmp);
	}

	// Number of set bits; used by the page bitmaps in the Lumen surface cache and the shadow atlas.
	[[nodiscard]] constexpr uint32 CountSetBits(uint64 V)
	{
		uint32 N = 0;
		for (; V != 0; V &= V - 1)
		{
			++N;
		}
		return N;
	}

	// Rounds up to the next power of two; 0 maps to 1 and values above 2^63 saturate to 0 (callers check).
	[[nodiscard]] constexpr uint64 RoundUpToPowerOfTwo(uint64 V)
	{
		if (V <= 1) { return 1; }
		--V;
		V |= V >> 1; V |= V >> 2; V |= V >> 4; V |= V >> 8; V |= V >> 16; V |= V >> 32;
		return V + 1;
	}
}
