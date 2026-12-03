// Copyright (c) 2026 ath engine team
#pragma once

#include "PakFile.h"

namespace ath
{
	struct FPakMount
	{
		FPakFile* Pak = nullptr;
		FString Path;
		int32 Priority = 0;
		uint32 Hits = 0;
	};

	struct FPakIoStats
	{
		uint64 Reads = 0;
		uint64 BytesRead = 0;
		uint64 CacheHits = 0;
		uint64 CacheMisses = 0;
		uint32 CrcFailures = 0;
	};

	// Presents a set of mounted paks as one read-only file system. A higher Priority mount shadows a lower one,
	// which is how patch paks override base content. Small files are served from a byte-budgeted LRU cache.
	class FPakPlatformFile
	{
	public:
		static constexpr uint32 MAX_MOUNTED = 64;
		static constexpr uint32 CACHE_BUDGET_BYTES = 32u * 1024u * 1024u;
		static constexpr uint32 CACHE_MAX_ENTRY_BYTES = 64u * 1024u;

		FPakPlatformFile() = default;
		~FPakPlatformFile();
		FPakPlatformFile(const FPakPlatformFile&) = delete;
		FPakPlatformFile& operator=(const FPakPlatformFile&) = delete;

		[[nodiscard]] ERESULT Mount(const char* PakPath, int32 Priority);
		[[nodiscard]] ERESULT Unmount(const char* PakPath);
		[[nodiscard]] bool FileExists(const char* RelativePath) const;
		[[nodiscard]] ERESULT ReadFile(const char* RelativePath, TArray<uint8>& OutData, bool bVerifyCrc);
		[[nodiscard]] uint32 GetMountCount() const { return static_cast<uint32>(Mounts.Num()); }
		[[nodiscard]] const FPakIoStats& GetStats() const { return Stats; }
		void ClearCache();

	private:
		struct FCacheEntry
		{
			uint64 PathHash = 0;
			uint64 LastUsed = 0;
			TArray<uint8> Data;
		};

		[[nodiscard]] const FPakTocEntry* Resolve(const char* RelativePath, FPakMount*& OutMount) const;
		void InsertCache(uint64 PathHash, const TArray<uint8>& Data);

		TArray<FPakMount> Mounts;
		TArray<FCacheEntry> Cache;
		FPakIoStats Stats;
		uint64 Clock = 0;
		uint32 CacheBytes = 0;
	};
}
