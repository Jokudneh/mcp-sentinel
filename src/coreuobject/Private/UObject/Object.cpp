// Copyright (c) 2026 ath engine team
#include "UObject/Object.h"

#include <cstring>

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	FObjectTable GObjectTable;

	FObjectTable::FObjectTable()
	{
		verify(Succeeded(FreeIndices.Reserve(1024)));
	}

	FObjectTable::~FObjectTable()
	{
		for (uint32 c = 0; c < ChunkCount; ++c)
		{
			for (uint32 i = 0; i < CHUNK_ENTRIES; ++i)
			{
				if (Chunks[c][i].bUsed)
				{
					delete Chunks[c][i].Object;
				}
			}
			AthFree(Chunks[c]);
			Chunks[c] = nullptr;
		}
	}

	ERESULT FObjectTable::Register(UObject* Object, const char* Name, FObjectHandle& OutHandle)
	{
		if (Object == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		uint32 Index;
		if (!FreeIndices.IsEmpty())
		{
			Index = FreeIndices[FreeIndices.Num() - 1];
			FreeIndices.RemoveAt(FreeIndices.Num() - 1);
		}
		else
		{
			const uint32 Used = ChunkCount * CHUNK_ENTRIES;
			if (Used >= FObjectHandle::INDEX_MASK)
			{
				return ERESULT_OVERFLOW;
			}
			if (ChunkCount == MAX_CHUNKS)
			{
				UE_LOG(LogCore, Error, "object table exhausted at %u chunks", MAX_CHUNKS);
				return ERESULT_OUTOFMEMORY;
			}
			FSlot* Chunk = static_cast<FSlot*>(AthMalloc(sizeof(FSlot) * CHUNK_ENTRIES, ATH_CACHE_LINE));
			if (Chunk == nullptr)
			{
				return ERESULT_OUTOFMEMORY;
			}
			std::memset(Chunk, 0, sizeof(FSlot) * CHUNK_ENTRIES);
			Chunks[ChunkCount++] = Chunk;
			// Index 0 is reserved so that a zero handle is always null; the rest of the chunk feeds the free list.
			for (uint32 i = CHUNK_ENTRIES - 1; i >= 1; --i)
			{
				FreeIndices.Add(Used + i);
			}
			Index = Used + 1;
			FreeIndices.RemoveAt(FreeIndices.Num() - 1);
			if (Used != 0)
			{
				FreeIndices.Add(Used);
			}
		}

		FSlot& Slot = Chunks[Index / CHUNK_ENTRIES][Index % CHUNK_ENTRIES];
		check(!Slot.bUsed);
		Slot.Object = Object;
		Slot.bUsed = true;
		Slot.Serial = static_cast<uint8>(Slot.Serial + 1);
		if (Slot.Serial == 0)
		{
			Slot.Serial = 1;
		}
		Object->Handle.Packed = (static_cast<uint32>(Slot.Serial) << FObjectHandle::INDEX_BITS) | Index;
		if (Name != nullptr)
		{
			Object->Name = FString(Name);
		}
		OutHandle = Object->Handle;
		LiveCount.fetch_add(1, std::memory_order_relaxed);
		return ERESULT_OK;
	}

	UObject* FObjectTable::Resolve(FObjectHandle Handle) const
	{
		const uint32 Index = Handle.Index();
		if (Index == 0 || Index / CHUNK_ENTRIES >= ChunkCount)
		{
			return nullptr;
		}
		const FSlot& Slot = Chunks[Index / CHUNK_ENTRIES][Index % CHUNK_ENTRIES];
		if (!Slot.bUsed || Slot.Serial != Handle.Serial())
		{
			return nullptr;
		}
		return Slot.Object;
	}

	uint32 FObjectTable::CollectGarbage(std::span<UObject* const> Roots)
	{
		// Mark phase: iterative DFS so deep object graphs cannot overflow the 1 MiB game-thread stack.
		TArray<UObject*> Stack;
		for (UObject* Root : Roots)
		{
			if (Root != nullptr)
			{
				Stack.Add(Root);
			}
		}
		for (uint32 c = 0; c < ChunkCount; ++c)
		{
			for (uint32 i = 0; i < CHUNK_ENTRIES; ++i)
			{
				FSlot& S = Chunks[c][i];
				if (S.bUsed && S.Object->HasAnyFlags(RF_RootSet))
				{
					Stack.Add(S.Object);
				}
			}
		}
		TArray<UObject*> Refs;
		while (!Stack.IsEmpty())
		{
			UObject* Current = Stack[Stack.Num() - 1];
			Stack.RemoveAt(Stack.Num() - 1);
			if (Current->HasAnyFlags(RF_MarkedReachable))
			{
				continue;
			}
			Current->SetFlags(RF_MarkedReachable);
			Refs.Empty();
			Current->AddReferencedObjects(Refs);
			for (UObject* Ref : Refs)
			{
				if (Ref != nullptr && !Ref->HasAnyFlags(RF_MarkedReachable))
				{
					Stack.Add(Ref);
				}
			}
		}

		// Sweep phase.
		uint32 Destroyed = 0;
		for (uint32 c = 0; c < ChunkCount; ++c)
		{
			for (uint32 i = 0; i < CHUNK_ENTRIES; ++i)
			{
				FSlot& S = Chunks[c][i];
				if (!S.bUsed)
				{
					continue;
				}
				if (S.Object->HasAnyFlags(RF_MarkedReachable))
				{
					S.Object->ClearFlags(RF_MarkedReachable);
					continue;
				}
				S.Object->BeginDestroy();
				delete S.Object;
				S.Object = nullptr;
				S.bUsed = false;
				FreeIndices.Add(c * CHUNK_ENTRIES + i);
				++Destroyed;
			}
		}
		LiveCount.fetch_sub(Destroyed, std::memory_order_relaxed);
		UE_LOG(LogCore, Verbose, "GC destroyed %u objects, %u live", Destroyed, GetLiveCount());
		return Destroyed;
	}
}
