// Copyright (c) 2026 ath engine team
#include "AssetRegistry.h"

#include <cstring>
#include <utility>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		void SortByHash(FAssetData* Data, int32 Count)
		{
			// Heapsort: bounded O(n log n) with no recursion and no extra allocation for multi-million entry registries.
			auto SiftDown = [&](int32 Root, int32 End)
			{
				for (;;)
				{
					int32 Child = Root * 2 + 1;
					if (Child >= End)
					{
						return;
					}
					if (Child + 1 < End && Data[Child].PathHash < Data[Child + 1].PathHash)
					{
						++Child;
					}
					if (Data[Root].PathHash >= Data[Child].PathHash)
					{
						return;
					}
					FAssetData Tmp = std::move(Data[Root]);
					Data[Root] = std::move(Data[Child]);
					Data[Child] = std::move(Tmp);
					Root = Child;
				}
			};
			for (int32 i = Count / 2 - 1; i >= 0; --i)
			{
				SiftDown(i, Count);
			}
			for (int32 End = Count - 1; End > 0; --End)
			{
				FAssetData Tmp = std::move(Data[0]);
				Data[0] = std::move(Data[End]);
				Data[End] = std::move(Tmp);
				SiftDown(0, End);
			}
		}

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

		void Put32(TArray<uint8>& Out, uint32 V)
		{
			const uint8 B[4] = {static_cast<uint8>(V), static_cast<uint8>(V >> 8), static_cast<uint8>(V >> 16), static_cast<uint8>(V >> 24)};
			Out.Append(B, 4);
		}

		void Put64(TArray<uint8>& Out, uint64 V)
		{
			Put32(Out, static_cast<uint32>(V));
			Put32(Out, static_cast<uint32>(V >> 32));
		}

		uint32 Get32(const uint8* P)
		{
			return static_cast<uint32>(P[0]) | (static_cast<uint32>(P[1]) << 8) | (static_cast<uint32>(P[2]) << 16) | (static_cast<uint32>(P[3]) << 24);
		}
	}

	ERESULT FAssetRegistry::Add(const char* Path, uint32 ClassId, uint64 SizeBytes, uint32 Crc32)
	{
		if (Path == nullptr || Path[0] == '\0')
		{
			return ERESULT_INVALIDARG;
		}
		if (static_cast<uint32>(Pending.Num()) >= MAX_ASSETS)
		{
			return ERESULT_OVERFLOW;
		}
		FAssetData Data;
		Data.Path = FString(Path);
		Data.Path.ToLowerInline();
		Data.PathHash = HashBytes64(*Data.Path, Data.Path.Len());
		Data.ClassId = ClassId;
		Data.SizeBytes = SizeBytes;
		Data.Crc32 = Crc32;
		Pending.Add(std::move(Data));
		return ERESULT_OK;
	}

	void FAssetRegistry::Publish()
	{
		SortByHash(Pending.GetData(), Pending.Num());
		Sorted = std::move(Pending);
		Pending = TArray<FAssetData>();
		for (int32 i = 1; i < Sorted.Num(); ++i)
		{
			if (Sorted[i].PathHash == Sorted[i - 1].PathHash)
			{
				UE_LOG(LogPak, Warning, "hash collision or duplicate entry: %s vs %s", *Sorted[i].Path, *Sorted[i - 1].Path);
			}
		}
	}

	void FAssetRegistry::Clear()
	{
		Pending.Reset();
		Sorted.Reset();
	}

	const FAssetData* FAssetRegistry::Find(const char* Path) const
	{
		if (Path == nullptr)
		{
			return nullptr;
		}
		FString Key(Path);
		Key.ToLowerInline();
		const uint64 Hash = HashBytes64(*Key, Key.Len());
		int32 Lo = 0;
		int32 Hi = Sorted.Num() - 1;
		while (Lo <= Hi)
		{
			const int32 Mid = Lo + (Hi - Lo) / 2;
			const uint64 H = Sorted[Mid].PathHash;
			if (H == Hash)
			{
				return std::strcmp(*Sorted[Mid].Path, *Key) == 0 ? &Sorted[Mid] : nullptr;
			}
			if (H < Hash)
			{
				Lo = Mid + 1;
			}
			else
			{
				Hi = Mid - 1;
			}
		}
		return nullptr;
	}

	uint32 FAssetRegistry::CountByClass(uint32 ClassId) const
	{
		uint32 N = 0;
		for (const FAssetData& A : Sorted)
		{
			N += A.ClassId == ClassId ? 1u : 0u;
		}
		return N;
	}

	uint32 FAssetRegistry::GetAssetsByClass(uint32 ClassId, const FAssetData** Out, uint32 MaxResults) const
	{
		uint32 N = 0;
		for (const FAssetData& A : Sorted)
		{
			if (N == MaxResults)
			{
				break;
			}
			if (A.ClassId == ClassId)
			{
				Out[N++] = &A;
			}
		}
		return N;
	}

	uint64 FAssetRegistry::GetTotalBytes() const
	{
		uint64 Total = 0;
		for (const FAssetData& A : Sorted)
		{
			Total += A.SizeBytes;
		}
		return Total;
	}

	ERESULT FAssetRegistry::Serialize(TArray<uint8>& OutBlob) const
	{
		TArray<uint8> Payload;
		for (const FAssetData& A : Sorted)
		{
			Put64(Payload, A.PathHash);
			Put32(Payload, A.ClassId);
			Put64(Payload, A.SizeBytes);
			Put32(Payload, A.Crc32);
			Put32(Payload, A.Path.Len());
			Payload.Append(reinterpret_cast<const uint8*>(*A.Path), A.Path.Len());
			if (Payload.Num() < 0 || static_cast<uint64>(Payload.Num()) > 0x7FFFFFF0ull)
			{
				return ERESULT_OVERFLOW;
			}
		}
		OutBlob.Empty();
		Put32(OutBlob, BLOB_MAGIC);
		Put32(OutBlob, REGISTRY_VERSION);
		Put32(OutBlob, Num());
		Put32(OutBlob, static_cast<uint32>(Payload.Num()));
		Put32(OutBlob, Crc32Bytes(Payload.GetData(), static_cast<uint32>(Payload.Num())));
		Put32(OutBlob, 0);
		OutBlob.Append(Payload.GetData(), static_cast<uint32>(Payload.Num()));
		return ERESULT_OK;
	}

	ERESULT FAssetRegistry::Load(const uint8* Blob, uint32 BlobBytes)
	{
		if (Blob == nullptr || BlobBytes < sizeof(FRegistryBlobHeader))
		{
			return ERESULT_INVALIDARG;
		}
		if (Get32(Blob) != BLOB_MAGIC)
		{
			return ERESULT_CORRUPT;
		}
		if (Get32(Blob + 4) != REGISTRY_VERSION)
		{
			UE_LOG(LogPak, Error, "registry blob version %u, expected %u", Get32(Blob + 4), REGISTRY_VERSION);
			return ERESULT_INVALIDARG;
		}
		const uint32 Count = Get32(Blob + 8);
		const uint32 PayloadBytes = Get32(Blob + 12);
		if (Count > MAX_ASSETS || PayloadBytes != BlobBytes - sizeof(FRegistryBlobHeader))
		{
			return ERESULT_CORRUPT;
		}
		const uint8* P = Blob + sizeof(FRegistryBlobHeader);
		if (Crc32Bytes(P, PayloadBytes) != Get32(Blob + 16))
		{
			return ERESULT_CORRUPT;
		}
		TArray<FAssetData> Loaded;
		uint32 Offset = 0;
		for (uint32 i = 0; i < Count; ++i)
		{
			if (PayloadBytes - Offset < 28)
			{
				return ERESULT_CORRUPT;
			}
			FAssetData A;
			A.PathHash = static_cast<uint64>(Get32(P + Offset)) | (static_cast<uint64>(Get32(P + Offset + 4)) << 32);
			A.ClassId = Get32(P + Offset + 8);
			A.SizeBytes = static_cast<uint64>(Get32(P + Offset + 12)) | (static_cast<uint64>(Get32(P + Offset + 16)) << 32);
			A.Crc32 = Get32(P + Offset + 20);
			const uint32 PathLen = Get32(P + Offset + 24);
			Offset += 28;
			if (PathLen > PayloadBytes - Offset)
			{
				return ERESULT_CORRUPT;
			}
			A.Path = FString(reinterpret_cast<const char*>(P + Offset), PathLen);
			Offset += PathLen;
			Loaded.Add(std::move(A));
		}
		Sorted = std::move(Loaded);
		Pending.Reset();
		return ERESULT_OK;
	}
}
