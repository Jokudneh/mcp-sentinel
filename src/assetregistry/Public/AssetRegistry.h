// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/String.h"

namespace ath
{
	struct FAssetData
	{
		uint64 PathHash = 0;
		uint32 ClassId = 0;
		uint64 SizeBytes = 0;
		uint32 Crc32 = 0;
		FString Path;
	};

	// Serialized registry header, 24 bytes: magic, version, count, crc of the payload that follows.
	struct FRegistryBlobHeader
	{
		uint32 Magic;
		uint32 Version;
		uint32 Count;
		uint32 PayloadBytes;
		uint32 PayloadCrc;
		uint32 Reserved;
	};
	static_assert(sizeof(FRegistryBlobHeader) == 24);

	// Sorted-by-hash vector with binary search. Rebuilt from pak TOCs at mount time; lookups are lock-free
	// because the vector is replaced wholesale by Publish() on the game thread between frames.
	class FAssetRegistry
	{
	public:
		static constexpr uint32 REGISTRY_VERSION = 7;
		static constexpr uint32 BLOB_MAGIC = 0x52474541u;
		static constexpr uint32 MAX_ASSETS = 1u << 21;

		[[nodiscard]] ERESULT Add(const char* Path, uint32 ClassId, uint64 SizeBytes, uint32 Crc32);
		void Publish();
		[[nodiscard]] const FAssetData* Find(const char* Path) const;
		[[nodiscard]] uint32 Num() const { return static_cast<uint32>(Sorted.Num()); }
		[[nodiscard]] uint32 PendingNum() const { return static_cast<uint32>(Pending.Num()); }
		[[nodiscard]] uint32 CountByClass(uint32 ClassId) const;

		// Copies up to MaxResults entries of the given class into Out and returns how many were written.
		[[nodiscard]] uint32 GetAssetsByClass(uint32 ClassId, const FAssetData** Out, uint32 MaxResults) const;
		[[nodiscard]] uint64 GetTotalBytes() const;

		// Binary round trip used by the cooked registry file. Load validates magic, version, size and CRC and
		// leaves the registry untouched on any failure.
		[[nodiscard]] ERESULT Serialize(TArray<uint8>& OutBlob) const;
		[[nodiscard]] ERESULT Load(const uint8* Blob, uint32 BlobBytes);
		void Clear();
		[[nodiscard]] bool IsEmpty() const { return Sorted.IsEmpty() && Pending.IsEmpty(); }
		[[nodiscard]] const FAssetData& GetAsset(uint32 Index) const { return Sorted[static_cast<int32>(Index)]; }

	private:
		TArray<FAssetData> Pending;
		TArray<FAssetData> Sorted;
	};
}
