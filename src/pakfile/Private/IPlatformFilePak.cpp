// Copyright (c) 2026 ath engine team
#include "IPlatformFilePak.h"

#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		uint32 Crc32Bytes(const uint8* Data, uint32 Size)
		{
			uint32 C = 0xFFFFFFFFu;
			for (uint32 i = 0; i < Size; ++i)
			{
				C ^= Data[i];
				for (int k = 0; k < 8; ++k)
				{
					C = (C & 1) ? (0xEDB88320u ^ (C >> 1)) : (C >> 1);
				}
			}
			return ~C;
		}

		FString NormalizePath(const char* Path)
		{
			FString Out;
			for (const char* P = Path; *P != '\0'; ++P)
			{
				Out.AppendChar(*P == '\\' ? '/' : *P);
			}
			Out.ToLowerInline();
			return Out;
		}
	}

	FPakPlatformFile::~FPakPlatformFile()
	{
		for (FPakMount& M : Mounts)
		{
			delete M.Pak;
		}
	}

	ERESULT FPakPlatformFile::Mount(const char* PakPath, int32 Priority)
	{
		if (PakPath == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Mounts.Num() >= static_cast<int32>(MAX_MOUNTED))
		{
			return ERESULT_OVERFLOW;
		}
		for (const FPakMount& M : Mounts)
		{
			if (M.Path == FString(PakPath))
			{
				return ERESULT_BUSY;
			}
		}
		FPakFile* Pak = new FPakFile();
		const ERESULT R = Pak->Mount(PakPath);
		if (Failed(R))
		{
			delete Pak;
			return R;
		}
		FPakMount Mount;
		Mount.Pak = Pak;
		Mount.Path = FString(PakPath);
		Mount.Priority = Priority;
		// Keep Mounts sorted by descending priority so Resolve can take the first match.
		int32 Insert = 0;
		while (Insert < Mounts.Num() && Mounts[Insert].Priority >= Priority)
		{
			++Insert;
		}
		Mounts.Add(Mount);
		for (int32 i = Mounts.Num() - 1; i > Insert; --i)
		{
			FPakMount Tmp = Mounts[i];
			Mounts[i] = Mounts[i - 1];
			Mounts[i - 1] = Tmp;
		}
		ClearCache();
		UE_LOG(LogPak, Log, "mounted %s at priority %d (%u mounts)", PakPath, Priority, GetMountCount());
		return ERESULT_OK;
	}

	ERESULT FPakPlatformFile::Unmount(const char* PakPath)
	{
		if (PakPath == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		for (int32 i = 0; i < Mounts.Num(); ++i)
		{
			if (Mounts[i].Path == FString(PakPath))
			{
				delete Mounts[i].Pak;
				Mounts.RemoveAt(i);
				ClearCache();
				return ERESULT_OK;
			}
		}
		return ERESULT_NOTFOUND;
	}

	const FPakTocEntry* FPakPlatformFile::Resolve(const char* RelativePath, FPakMount*& OutMount) const
	{
		const FString Normal = NormalizePath(RelativePath);
		for (const FPakMount& M : Mounts)
		{
			const FPakTocEntry* Entry = M.Pak->FindEntry(*Normal);
			if (Entry == nullptr)
			{
				continue;
			}
			// A deleted marker in a patch pak hides the file even when a lower-priority pak still has it.
			if (Entry->IsDeleted())
			{
				return nullptr;
			}
			OutMount = const_cast<FPakMount*>(&M);
			return Entry;
		}
		return nullptr;
	}

	bool FPakPlatformFile::FileExists(const char* RelativePath) const
	{
		FPakMount* Mount = nullptr;
		return RelativePath != nullptr && Resolve(RelativePath, Mount) != nullptr;
	}

	void FPakPlatformFile::ClearCache()
	{
		Cache.Reset();
		CacheBytes = 0;
	}

	void FPakPlatformFile::InsertCache(uint64 PathHash, const TArray<uint8>& Data)
	{
		const uint32 Size = static_cast<uint32>(Data.Num());
		if (Size == 0 || Size > CACHE_MAX_ENTRY_BYTES)
		{
			return;
		}
		// Evict least recently used entries until the new one fits the byte budget.
		while (CacheBytes + Size > CACHE_BUDGET_BYTES && !Cache.IsEmpty())
		{
			int32 Victim = 0;
			for (int32 i = 1; i < Cache.Num(); ++i)
			{
				if (Cache[i].LastUsed < Cache[Victim].LastUsed)
				{
					Victim = i;
				}
			}
			CacheBytes -= static_cast<uint32>(Cache[Victim].Data.Num());
			Cache.RemoveAtSwap(Victim);
		}
		FCacheEntry Entry;
		Entry.PathHash = PathHash;
		Entry.LastUsed = ++Clock;
		Entry.Data = Data;
		Cache.Add(Entry);
		CacheBytes += Size;
	}

	ERESULT FPakPlatformFile::ReadFile(const char* RelativePath, TArray<uint8>& OutData, bool bVerifyCrc)
	{
		if (RelativePath == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		const FString Normal = NormalizePath(RelativePath);
		const uint64 Hash = HashBytes64(*Normal, Normal.Len());
		for (FCacheEntry& C : Cache)
		{
			if (C.PathHash == Hash)
			{
				C.LastUsed = ++Clock;
				OutData = C.Data;
				++Stats.CacheHits;
				return ERESULT_OK;
			}
		}
		++Stats.CacheMisses;

		FPakMount* Mount = nullptr;
		const FPakTocEntry* Entry = Resolve(RelativePath, Mount);
		if (Entry == nullptr)
		{
			return ERESULT_NOTFOUND;
		}
		const ERESULT R = Mount->Pak->ReadEntry(*Entry, OutData);
		if (Failed(R))
		{
			return R;
		}
		++Stats.Reads;
		Stats.BytesRead += Entry->Size;
		++Mount->Hits;
		if (bVerifyCrc && Entry->Crc32 != 0 && Crc32Bytes(OutData.GetData(), static_cast<uint32>(OutData.Num())) != Entry->Crc32)
		{
			++Stats.CrcFailures;
			UE_LOG(LogPak, Error, "crc mismatch reading %s from %s", RelativePath, *Mount->Path);
			OutData.Empty();
			return ERESULT_CORRUPT;
		}
		InsertCache(Hash, OutData);
		return ERESULT_OK;
	}
}
