// Copyright (c) 2026 ath engine team
#pragma once

#include "RenderTypes.h"
#include "Containers/Array.h"

namespace ath
{
	constexpr uint32 LUMEN_PAGE_SIZE = 128;
	constexpr uint32 LUMEN_ATLAS_PAGES_X = 64;
	constexpr uint32 LUMEN_ATLAS_PAGES_Y = 64;
	constexpr uint32 LUMEN_MAX_CARDS = 16384;
	constexpr uint32 LUMEN_PROBE_GRID = 32;

	struct FLumenCard
	{
		FVec3 Origin;
		float Extent = 1.f;
		uint32 MeshId = 0;
		uint32 FirstPage = 0xFFFFFFFFu;
		uint16 ResolutionPages = 1;
		uint16 LastTouchedFrame = 0;
		bool bResident = false;
	};

	struct FLumenFrameBudget
	{
		uint32 MaxPagesToUpdate = 128;
		uint32 MaxProbesToTrace = 2048;
		uint32 EvictAfterFrames = 600;
	};

	// Surface cache bookkeeping. The atlas is a 64x64 grid of 128x128 pages; a card of N x N pages takes a
	// contiguous square. Residency is decided per frame by distance to the camera and a recency counter.
	class FLumenScene
	{
	public:
		FLumenScene();

		[[nodiscard]] ERESULT AddCard(const FVec3& Origin, float Extent, uint32 MeshId, uint32& OutCardIndex);
		void RemoveCard(uint32 CardIndex);

		// Returns the number of pages whose radiance must be re-captured this frame, written to OutPages.
		[[nodiscard]] uint32 UpdateResidency(const FViewInfo& View, const FLumenFrameBudget& Budget, uint32* OutPages, uint32 MaxPages);
		[[nodiscard]] uint32 SelectProbes(const FViewInfo& View, const FLumenFrameBudget& Budget, uint32* OutProbes, uint32 MaxProbes);

		[[nodiscard]] uint32 GetCardCount() const { return static_cast<uint32>(Cards.Num()); }
		[[nodiscard]] uint32 GetResidentPages() const { return ResidentPages; }
		[[nodiscard]] uint32 GetFreePages() const { return LUMEN_ATLAS_PAGES_X * LUMEN_ATLAS_PAGES_Y - ResidentPages; }
		[[nodiscard]] const FLumenCard& GetCard(uint32 Index) const { return Cards[static_cast<int32>(Index)]; }

	private:
		[[nodiscard]] bool AllocatePages(uint16 Resolution, uint32& OutFirstPage);
		void FreePages(uint32 FirstPage, uint16 Resolution);
		void EvictLeastRecent(uint32 PagesNeeded, uint16 CurrentFrame);

		TArray<FLumenCard> Cards;
		TArray<uint32> FreeCards;
		uint8 PageUsed[LUMEN_ATLAS_PAGES_X * LUMEN_ATLAS_PAGES_Y] = {};
		uint32 ResidentPages = 0;
		uint32 ProbeCursor = 0;
	};
}
