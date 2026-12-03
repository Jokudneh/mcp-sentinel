// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

#include <atomic>
#include <mutex>

namespace ath
{
	struct FMallocStats
	{
		SIZE_T BytesInUse = 0;
		uint32 LiveBlocks = 0;
		uint32 PoolsWithFreeBlocks = 0;
	};

	// Size-class allocator. Classes are 16-byte steps up to 128, then 4 steps per power of two up to 32 KiB.
	// Larger requests go straight to the OS. Each pool owns one 64 KiB block table guarded by its own lock.
	class FMallocBinned
	{
	public:
		static constexpr uint32 NUM_POOLS = 36;
		static constexpr uint32 SMALL_LIMIT = 32768;
		static constexpr uint32 BLOCK_BYTES = 65536;

		FMallocBinned();
		~FMallocBinned();
		FMallocBinned(const FMallocBinned&) = delete;
		FMallocBinned& operator=(const FMallocBinned&) = delete;

		[[nodiscard]] void* Malloc(SIZE_T Size, uint32 Alignment);
		[[nodiscard]] void* Realloc(void* Ptr, SIZE_T OldSize, SIZE_T NewSize, uint32 Alignment);
		void Free(void* Ptr);

		[[nodiscard]] SIZE_T GetBytesInUse() const { return BytesInUse.load(std::memory_order_relaxed); }
		[[nodiscard]] uint32 GetPoolForSize(SIZE_T Size) const;
		[[nodiscard]] uint32 GetPoolBlockSize(uint32 PoolIndex) const;

		// Takes each pool lock in index order, one at a time, so it never holds two pool locks at once and cannot
		// deadlock against Malloc or Free. The snapshot is therefore per-pool consistent, not global.
		[[nodiscard]] FMallocStats GetStats()
		{
			FMallocStats S;
			S.BytesInUse = GetBytesInUse();
			for (FPool& Pool : Pools)
			{
				std::lock_guard<std::mutex> Guard(Pool.Lock);
				S.LiveBlocks += Pool.LiveBlocks;
				S.PoolsWithFreeBlocks += Pool.FreeList != nullptr ? 1u : 0u;
			}
			return S;
		}

	private:
		struct alignas(ATH_CACHE_LINE) FPool
		{
			std::mutex Lock;
			void* FreeList = nullptr;
			uint32 BlockSize = 0;
			uint32 LiveBlocks = 0;
		};

		struct FHeader
		{
			uint32 PoolIndex;
			uint32 Magic;
		};

		static constexpr uint32 HEADER_MAGIC = 0xA7B1C00Du;

		void* AllocateFromPool(FPool& Pool, uint32 PoolIndex);
		void* AllocateLarge(SIZE_T Size, uint32 Alignment);

		FPool Pools[NUM_POOLS];
		std::atomic<SIZE_T> BytesInUse{0};
	};

	extern FMallocBinned* GMalloc;
}
