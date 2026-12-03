// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

#include <cstdarg>
#include <cstring>

namespace ath
{
	// UTF-8 string with a trailing NUL always present once non-empty. Data lives in a TArray<char> so
	// growth, overflow and OOM behaviour match every other container.
	class FString
	{
	public:
		FString() = default;
		explicit FString(const char* Source);
		FString(const char* Source, uint32 Length);

		[[nodiscard]] uint32 Len() const { return Chars.IsEmpty() ? 0u : static_cast<uint32>(Chars.Num()) - 1u; }
		[[nodiscard]] const char* operator*() const { return Chars.IsEmpty() ? "" : Chars.GetData(); }
		[[nodiscard]] bool IsEmpty() const { return Len() == 0; }
		[[nodiscard]] const TArray<char>& GetCharArray() const { return Chars; }
		[[nodiscard]] char operator[](uint32 Index) const
		{
			checkf(Index < Len(), "FString index %u out of range %u", Index, Len());
			return Chars[static_cast<int32>(Index)];
		}
		[[nodiscard]] char Last() const { return IsEmpty() ? '\0' : Chars[static_cast<int32>(Len()) - 1]; }
		[[nodiscard]] bool EndsWithChar(char C) const { return !IsEmpty() && Last() == C; }

		void Append(const char* Source, uint32 Length);
		void AppendChar(char C);
		void Append(const FString& Other) { Append(*Other, Other.Len()); }

		// Returns the number of bytes appended or a negative ERESULT. Output is truncated at 1 MiB per call
		// to bound the damage of a runaway format string.
		int32 Appendf(const char* Format, ...);
		int32 AppendfV(const char* Format, std::va_list Args);

		[[nodiscard]] int32 Find(const char* Needle, uint32 StartAt = 0) const;
		[[nodiscard]] bool Contains(const char* Needle) const { return Find(Needle) >= 0; }
		[[nodiscard]] bool StartsWith(const char* Prefix) const;
		void ToLowerInline();
		[[nodiscard]] uint32 Hash() const;

		// Reserve is expressed in characters excluding the terminator, so Reserve(Len() + N) never reallocates
		// across the next N single-character appends.
		[[nodiscard]] ERESULT Reserve(uint32 NumChars) { return Chars.Reserve(NumChars + 1); }
		void Reset() { Chars.Reset(); }

		friend bool operator==(const FString& A, const FString& B);
		friend bool operator!=(const FString& A, const FString& B) { return !(A == B); }

	private:
		TArray<char> Chars;
	};

	// 32-bit variant is Murmur3 x86; 64-bit variant is an xxHash-style avalanche. Neither is stable across
	// engine major versions, so never persist them without the version tag from FBuildInfo.
	[[nodiscard]] uint32 HashBytes32(const void* Data, SIZE_T Size, uint32 Seed = 0x9E3779B1u);
	[[nodiscard]] uint64 HashBytes64(const void* Data, SIZE_T Size, uint64 Seed = 0x9E3779B97F4A7C15ull);

	[[nodiscard]] inline uint32 HashCString(const char* S) { return HashBytes32(S, std::strlen(S)); }
}
