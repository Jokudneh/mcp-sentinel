// Copyright (c) 2026 ath engine team
#include "HAL/MallocBinned.h"

#include <cstdlib>
#include <cstring>
#include <new>

#if defined(_WIN32)
#include <malloc.h>
#define ATH_OS_ALIGNED_ALLOC(Size, Align) _aligned_malloc(Size, Align)
#define ATH_OS_ALIGNED_FREE(Ptr) _aligned_free(Ptr)
#else
#define ATH_OS_ALIGNED_ALLOC(Size, Align) std::aligned_alloc(Align, ((Size) + (Align) - 1) & ~((SIZE_T)(Align) - 1))
#define ATH_OS_ALIGNED_FREE(Ptr) std::free(Ptr)
#endif

#include "CoreMinimal.h"
#include "Containers/Array.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	FMallocBinned* GMalloc = nullptr;

	namespace
	{
		// Pool sizes: 16..128 in steps of 16 (8 pools), then 4 sub-steps per octave from 160 to 32768 (28 pools).
		uint32 BuildPoolSize(uint32 Index)
		{
			if (Index < 8)
			{
				return (Index + 1) * 16;
			}
			const uint32 Octave = (Index - 8) / 4;
			const uint32 Step = (Index - 8) % 4;
			const uint32 Base = 128u << Octave;
			return Base + (Base / 4) * (Step + 1);
		}

		constexpr uint32 LARGE_MAGIC = 0xFEEDFACEu;
		constexpr uint32 LARGE_HEADER_BYTES = 64;
	}

	FMallocBinned::FMallocBinned()
	{
		for (uint32 i = 0; i < NUM_POOLS; ++i)
		{
			Pools[i].BlockSize = BuildPoolSize(i);
		}
		UE_LOG(LogMemory, Verbose, "FMallocBinned: %u pools, smallest %u largest %u", NUM_POOLS, Pools[0].BlockSize, Pools[NUM_POOLS - 1].BlockSize);
	}

	FMallocBinned::~FMallocBinned()
	{
		const SIZE_T Leaked = BytesInUse.load(std::memory_order_relaxed);
		if (Leaked != 0)
		{
			UE_LOG(LogMemory, Warning, "FMallocBinned destroyed with %zu bytes still live", Leaked);
		}
	}

	uint32 FMallocBinned::GetPoolBlockSize(uint32 PoolIndex) const
	{
		check(PoolIndex < NUM_POOLS);
		return Pools[PoolIndex].BlockSize;
	}

	uint32 FMallocBinned::GetPoolForSize(SIZE_T Size) const
	{
		// Linear scan is fine: 36 entries, all in one 512 byte span, and the hot sizes sit at the front.
		for (uint32 i = 0; i < NUM_POOLS; ++i)
		{
			if (Pools[i].BlockSize >= Size)
			{
				return i;
			}
		}
		return NUM_POOLS;
	}

	void* FMallocBinned::AllocateFromPool(FPool& Pool, uint32 PoolIndex)
	{
		// Pool.Lock held by the caller (the allocating thread).
		if (Pool.FreeList == nullptr)
		{
			const uint32 Stride = static_cast<uint32>(AlignUp(Pool.BlockSize + sizeof(FHeader), MIN_ALIGNMENT));
			uint8* Block = static_cast<uint8*>(ATH_OS_ALIGNED_ALLOC(BLOCK_BYTES, PAGE_SIZE_BYTES));
			if (Block == nullptr)
			{
				UE_LOG(LogMemory, Error, "pool %u failed to map a %u byte block", PoolIndex, BLOCK_BYTES);
				return nullptr;
			}
			const uint32 Count = BLOCK_BYTES / Stride;
			for (uint32 i = 0; i < Count; ++i)
			{
				void** Slot = reinterpret_cast<void**>(Block + static_cast<SIZE_T>(i) * Stride + sizeof(FHeader));
				*Slot = Pool.FreeList;
				Pool.FreeList = Slot;
			}
		}
		void** Head = static_cast<void**>(Pool.FreeList);
		Pool.FreeList = *Head;
		FHeader* Header = reinterpret_cast<FHeader*>(reinterpret_cast<uint8*>(Head) - sizeof(FHeader));
		Header->PoolIndex = PoolIndex;
		Header->Magic = HEADER_MAGIC;
		++Pool.LiveBlocks;
		return Head;
	}

	void* FMallocBinned::AllocateLarge(SIZE_T Size, uint32 Alignment)
	{
		uint64 Total = 0;
		if (!AlignUpChecked(Size + LARGE_HEADER_BYTES, Alignment < PAGE_SIZE_BYTES ? PAGE_SIZE_BYTES : Alignment, Total))
		{
			UE_LOG(LogMemory, Error, "large allocation of %zu bytes overflows", Size);
			return nullptr;
		}
		uint8* Raw = static_cast<uint8*>(ATH_OS_ALIGNED_ALLOC(static_cast<SIZE_T>(Total), PAGE_SIZE_BYTES));
		if (Raw == nullptr)
		{
			return nullptr;
		}
		FHeader* Header = reinterpret_cast<FHeader*>(Raw + LARGE_HEADER_BYTES - sizeof(FHeader));
		Header->PoolIndex = NUM_POOLS;
		Header->Magic = LARGE_MAGIC;
		return Raw + LARGE_HEADER_BYTES;
	}

	void* FMallocBinned::Malloc(SIZE_T Size, uint32 Alignment)
	{
		if (Size == 0)
		{
			Size = 1;
		}
		if (Size > ATH_MAX_ALLOC_BYTES || !IsPowerOfTwo(Alignment))
		{
			return nullptr;
		}
		if (Alignment < MIN_ALIGNMENT)
		{
			Alignment = MIN_ALIGNMENT;
		}
		void* Result = nullptr;
		const uint32 PoolIndex = (Size <= SMALL_LIMIT && Alignment <= MIN_ALIGNMENT) ? GetPoolForSize(Size) : NUM_POOLS;
		if (PoolIndex < NUM_POOLS)
		{
			FPool& Pool = Pools[PoolIndex];
			std::lock_guard<std::mutex> Guard(Pool.Lock);
			Result = AllocateFromPool(Pool, PoolIndex);
		}
		else
		{
			Result = AllocateLarge(Size, Alignment);
		}
		if (Result != nullptr)
		{
			BytesInUse.fetch_add(Size, std::memory_order_relaxed);
		}
		return Result;
	}

	void FMallocBinned::Free(void* Ptr)
	{
		if (Ptr == nullptr)
		{
			return;
		}
		FHeader* Header = reinterpret_cast<FHeader*>(static_cast<uint8*>(Ptr) - sizeof(FHeader));
		checkf(Header->Magic == HEADER_MAGIC || Header->Magic == LARGE_MAGIC, "heap corruption: bad header %08X for %p", Header->Magic, Ptr);
		if (Header->PoolIndex >= NUM_POOLS)
		{
			ATH_OS_ALIGNED_FREE(static_cast<uint8*>(Ptr) - LARGE_HEADER_BYTES);
			return;
		}
		FPool& Pool = Pools[Header->PoolIndex];
		BytesInUse.fetch_sub(Pool.BlockSize, std::memory_order_relaxed);
		Header->Magic = 0xDEADDEADu;
		std::lock_guard<std::mutex> Guard(Pool.Lock);
		void** Slot = static_cast<void**>(Ptr);
		*Slot = Pool.FreeList;
		Pool.FreeList = Slot;
		--Pool.LiveBlocks;
	}

	void* FMallocBinned::Realloc(void* Ptr, SIZE_T OldSize, SIZE_T NewSize, uint32 Alignment)
	{
		if (Ptr == nullptr)
		{
			return Malloc(NewSize, Alignment);
		}
		if (NewSize == 0)
		{
			Free(Ptr);
			return nullptr;
		}
		void* Fresh = Malloc(NewSize, Alignment);
		if (Fresh == nullptr)
		{
			return nullptr;
		}
		std::memcpy(Fresh, Ptr, OldSize < NewSize ? OldSize : NewSize);
		Free(Ptr);
		return Fresh;
	}

	void* AthMalloc(SIZE_T Size, uint32 Alignment)
	{
		if (GMalloc == nullptr)
		{
			static FMallocBinned Fallback;
			GMalloc = &Fallback;
		}
		return GMalloc->Malloc(Size, Alignment);
	}

	void* AthRealloc(void* Ptr, SIZE_T OldSize, SIZE_T NewSize, uint32 Alignment)
	{
		check(GMalloc != nullptr || Ptr == nullptr);
		return GMalloc != nullptr ? GMalloc->Realloc(Ptr, OldSize, NewSize, Alignment) : AthMalloc(NewSize, Alignment);
	}

	void AthFree(void* Ptr)
	{
		if (Ptr != nullptr)
		{
			check(GMalloc != nullptr);
			GMalloc->Free(Ptr);
		}
	}
}
