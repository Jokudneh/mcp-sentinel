// Copyright (c) 2026 ath engine team
#include "Containers/String.h"

#include <cstdio>
#include <cstring>

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MAX_APPENDF_BYTES = 1u << 20;
		constexpr uint32 STACK_FORMAT_BYTES = 512;
		constexpr uint32 MAX_STRING_BYTES = 0x3FFFFFFFu;

		// Murmur3 finalizer constants; chosen for avalanche on 32-bit lanes, not for cryptographic use.
		constexpr uint32 MIX_C1 = 0xCC9E2D51u;
		constexpr uint32 MIX_C2 = 0x1B873593u;

		ATH_FORCEINLINE uint32 Rotl32(uint32 X, int R) { return (X << R) | (X >> (32 - R)); }
		ATH_FORCEINLINE uint64 Rotl64(uint64 X, int R) { return (X << R) | (X >> (64 - R)); }

		ATH_FORCEINLINE uint32 Load32(const uint8* P)
		{
			uint32 V;
			std::memcpy(&V, P, sizeof(V));
			return V;
		}

		ATH_FORCEINLINE uint64 Load64(const uint8* P)
		{
			uint64 V;
			std::memcpy(&V, P, sizeof(V));
			return V;
		}
	}

	FString::FString(const char* Source)
	{
		if (Source != nullptr)
		{
			Append(Source, static_cast<uint32>(std::strlen(Source)));
		}
	}

	FString::FString(const char* Source, uint32 Length)
	{
		Append(Source, Length);
	}

	void FString::Append(const char* Source, uint32 Length)
	{
		if (Length == 0 || Source == nullptr)
		{
			return;
		}
		if (Length > MAX_STRING_BYTES || Len() > MAX_STRING_BYTES - Length)
		{
			UE_LOG(LogCore, Error, "FString::Append rejected %u bytes onto %u", Length, Len());
			return;
		}
		const uint32 OldLen = Len();
		if (Chars.IsEmpty())
		{
			Chars.Add('\0');
		}
		// The new bytes may alias our own buffer, so copy through a temporary reserve before touching Data.
		const bool bAliases = Source >= Chars.GetData() && Source < Chars.GetData() + Chars.Num();
		const SIZE_T AliasOffset = bAliases ? static_cast<SIZE_T>(Source - Chars.GetData()) : 0;
		if (Failed(Chars.Reserve(OldLen + Length + 1)))
		{
			UE_LOG(LogCore, Error, "FString::Append out of memory for %u bytes", OldLen + Length + 1);
			return;
		}
		if (bAliases)
		{
			Source = Chars.GetData() + AliasOffset;
		}
		Chars.RemoveAt(Chars.Num() - 1);
		Chars.Append(Source, Length);
		Chars.Add('\0');
	}

	void FString::AppendChar(char C)
	{
		Append(&C, 1);
	}

	int32 FString::AppendfV(const char* Format, std::va_list Args)
	{
		if (Format == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		char Stack[STACK_FORMAT_BYTES];
		std::va_list Copy;
		va_copy(Copy, Args);
		const int Needed = std::vsnprintf(Stack, sizeof(Stack), Format, Copy);
		va_end(Copy);
		if (Needed < 0)
		{
			return ERESULT_FAIL;
		}
		if (static_cast<uint32>(Needed) < sizeof(Stack))
		{
			Append(Stack, static_cast<uint32>(Needed));
			return Needed;
		}
		const uint32 Clamped = static_cast<uint32>(Needed) > MAX_APPENDF_BYTES ? MAX_APPENDF_BYTES : static_cast<uint32>(Needed);
		char* Heap = static_cast<char*>(AthMalloc(static_cast<SIZE_T>(Clamped) + 1));
		if (Heap == nullptr)
		{
			return ERESULT_OUTOFMEMORY;
		}
		std::va_list Again;
		va_copy(Again, Args);
		std::vsnprintf(Heap, static_cast<SIZE_T>(Clamped) + 1, Format, Again);
		va_end(Again);
		Append(Heap, Clamped);
		AthFree(Heap);
		return static_cast<int32>(Clamped);
	}

	int32 FString::Appendf(const char* Format, ...)
	{
		std::va_list Args;
		va_start(Args, Format);
		const int32 Result = AppendfV(Format, Args);
		va_end(Args);
		return Result;
	}

	int32 FString::Find(const char* Needle, uint32 StartAt) const
	{
		if (Needle == nullptr || StartAt >= Len())
		{
			return -1;
		}
		const char* Hit = std::strstr(Chars.GetData() + StartAt, Needle);
		return Hit != nullptr ? static_cast<int32>(Hit - Chars.GetData()) : -1;
	}

	bool FString::StartsWith(const char* Prefix) const
	{
		if (Prefix == nullptr)
		{
			return false;
		}
		const SIZE_T PrefixLen = std::strlen(Prefix);
		return PrefixLen <= Len() && std::memcmp(**this, Prefix, PrefixLen) == 0;
	}

	void FString::ToLowerInline()
	{
		for (char& C : Chars)
		{
			if (C >= 'A' && C <= 'Z')
			{
				C = static_cast<char>(C + ('a' - 'A'));
			}
		}
	}

	uint32 FString::Hash() const
	{
		return HashBytes32(**this, Len());
	}

	bool operator==(const FString& A, const FString& B)
	{
		return A.Len() == B.Len() && std::memcmp(*A, *B, A.Len()) == 0;
	}

	uint32 HashBytes32(const void* Data, SIZE_T Size, uint32 Seed)
	{
		const uint8* P = static_cast<const uint8*>(Data);
		uint32 H = Seed;
		SIZE_T Blocks = Size / 4;
		for (SIZE_T i = 0; i < Blocks; ++i)
		{
			uint32 K = Load32(P + i * 4);
			K *= MIX_C1;
			K = Rotl32(K, 15);
			K *= MIX_C2;
			H ^= K;
			H = Rotl32(H, 13);
			H = H * 5 + 0xE6546B64u;
		}
		const uint8* Tail = P + Blocks * 4;
		uint32 K = 0;
		switch (Size & 3)
		{
		case 3: K ^= static_cast<uint32>(Tail[2]) << 16; [[fallthrough]];
		case 2: K ^= static_cast<uint32>(Tail[1]) << 8; [[fallthrough]];
		case 1:
			K ^= Tail[0];
			K *= MIX_C1;
			K = Rotl32(K, 15);
			K *= MIX_C2;
			H ^= K;
			break;
		default:
			break;
		}
		H ^= static_cast<uint32>(Size);
		H ^= H >> 16;
		H *= 0x85EBCA6Bu;
		H ^= H >> 13;
		H *= 0xC2B2AE35u;
		H ^= H >> 16;
		return H;
	}

	uint64 HashBytes64(const void* Data, SIZE_T Size, uint64 Seed)
	{
		constexpr uint64 P1 = 0x9E3779B185EBCA87ull;
		constexpr uint64 P2 = 0xC2B2AE3D27D4EB4Full;
		const uint8* P = static_cast<const uint8*>(Data);
		uint64 H = Seed + P1 + Size;
		while (Size >= 8)
		{
			uint64 K = Load64(P) * P2;
			K = Rotl64(K, 31) * P1;
			H ^= K;
			H = Rotl64(H, 27) * P1 + 0x165667B19E3779F9ull;
			P += 8;
			Size -= 8;
		}
		while (Size > 0)
		{
			H ^= static_cast<uint64>(*P++) * 0x27D4EB2F165667C5ull;
			H = Rotl64(H, 11) * P1;
			--Size;
		}
		H ^= H >> 33;
		H *= P2;
		H ^= H >> 29;
		return H;
	}
}
