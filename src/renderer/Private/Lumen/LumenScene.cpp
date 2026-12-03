// Copyright (c) 2026 ath engine team
#include "Lumen/LumenScene.h"

#include <cmath>
#include <cstring>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 ATLAS_PAGES = LUMEN_ATLAS_PAGES_X * LUMEN_ATLAS_PAGES_Y;
		constexpr float RESIDENCY_DISTANCE = 12000.f;
		constexpr uint32 PROBE_STRIDE = 7919;

		ATH_FORCEINLINE uint32 PageIndex(uint32 X, uint32 Y)
		{
			return Y * LUMEN_ATLAS_PAGES_X + X;
		}
	}

	FLumenScene::FLumenScene()
	{
		verify(Succeeded(Cards.Reserve(1024)));
	}

	ERESULT FLumenScene::AddCard(const FVec3& Origin, float Extent, uint32 MeshId, uint32& OutCardIndex)
	{
		if (!(Extent > 0.f) || !std::isfinite(Origin.X) || !std::isfinite(Origin.Y) || !std::isfinite(Origin.Z))
		{
			return ERESULT_INVALIDARG;
		}
		FLumenCard Card;
		Card.Origin = Origin;
		Card.Extent = Extent;
		Card.MeshId = MeshId;
		// One page per ~256 cm of card extent, clamped to 1..8 pages per side so a single card cannot starve the atlas.
		const float Pages = std::ceil(Extent / 256.0f);
		Card.ResolutionPages = static_cast<uint16>(Pages < 1.f ? 1.f : (Pages > 8.f ? 8.f : Pages));
		if (!FreeCards.IsEmpty())
		{
			OutCardIndex = FreeCards[FreeCards.Num() - 1];
			FreeCards.RemoveAt(FreeCards.Num() - 1);
			Cards[static_cast<int32>(OutCardIndex)] = Card;
			return ERESULT_OK;
		}
		if (Cards.Num() >= static_cast<int32>(LUMEN_MAX_CARDS))
		{
			UE_LOG(LogRenderer, Warning, "lumen card cap %u reached", LUMEN_MAX_CARDS);
			return ERESULT_OVERFLOW;
		}
		OutCardIndex = static_cast<uint32>(Cards.Add(Card));
		return ERESULT_OK;
	}

	void FLumenScene::RemoveCard(uint32 CardIndex)
	{
		if (CardIndex >= static_cast<uint32>(Cards.Num()))
		{
			return;
		}
		FLumenCard& C = Cards[static_cast<int32>(CardIndex)];
		if (C.bResident)
		{
			FreePages(C.FirstPage, C.ResolutionPages);
			C.bResident = false;
			C.FirstPage = 0xFFFFFFFFu;
		}
		C.Extent = 0.f;
		FreeCards.Add(CardIndex);
	}

	bool FLumenScene::AllocatePages(uint16 Resolution, uint32& OutFirstPage)
	{
		const uint32 R = Resolution;
		for (uint32 y = 0; y + R <= LUMEN_ATLAS_PAGES_Y; ++y)
		{
			for (uint32 x = 0; x + R <= LUMEN_ATLAS_PAGES_X; ++x)
			{
				bool bFree = true;
				for (uint32 dy = 0; dy < R && bFree; ++dy)
				{
					for (uint32 dx = 0; dx < R; ++dx)
					{
						if (PageUsed[PageIndex(x + dx, y + dy)] != 0)
						{
							bFree = false;
							break;
						}
					}
				}
				if (!bFree)
				{
					continue;
				}
				for (uint32 dy = 0; dy < R; ++dy)
				{
					std::memset(&PageUsed[PageIndex(x, y + dy)], 1, R);
				}
				OutFirstPage = PageIndex(x, y);
				ResidentPages += R * R;
				return true;
			}
		}
		return false;
	}

	void FLumenScene::FreePages(uint32 FirstPage, uint16 Resolution)
	{
		const uint32 X = FirstPage % LUMEN_ATLAS_PAGES_X;
		const uint32 Y = FirstPage / LUMEN_ATLAS_PAGES_X;
		for (uint32 dy = 0; dy < Resolution; ++dy)
		{
			std::memset(&PageUsed[PageIndex(X, Y + dy)], 0, Resolution);
		}
		ResidentPages -= static_cast<uint32>(Resolution) * Resolution;
	}

	void FLumenScene::EvictLeastRecent(uint32 PagesNeeded, uint16 CurrentFrame)
	{
		while (GetFreePages() < PagesNeeded)
		{
			int32 Victim = -1;
			uint16 OldestAge = 0;
			for (int32 i = 0; i < Cards.Num(); ++i)
			{
				const FLumenCard& C = Cards[i];
				if (!C.bResident)
				{
					continue;
				}
				const uint16 Age = static_cast<uint16>(CurrentFrame - C.LastTouchedFrame);
				if (Victim < 0 || Age > OldestAge)
				{
					Victim = i;
					OldestAge = Age;
				}
			}
			if (Victim < 0)
			{
				return;
			}
			FLumenCard& V = Cards[Victim];
			FreePages(V.FirstPage, V.ResolutionPages);
			V.bResident = false;
			V.FirstPage = 0xFFFFFFFFu;
		}
	}

	uint32 FLumenScene::UpdateResidency(const FViewInfo& View, const FLumenFrameBudget& Budget, uint32* OutPages, uint32 MaxPages)
	{
		const uint16 Frame = static_cast<uint16>(View.FrameIndex & 0xFFFFu);
		uint32 Written = 0;
		uint32 Captures = 0;
		for (int32 i = 0; i < Cards.Num(); ++i)
		{
			FLumenCard& C = Cards[i];
			if (C.Extent <= 0.f)
			{
				continue;
			}
			const float Dist = (C.Origin - View.CameraPosition).Length();
			const bool bWanted = Dist <= RESIDENCY_DISTANCE;
			if (bWanted)
			{
				C.LastTouchedFrame = Frame;
			}
			if (C.bResident)
			{
				// Cards that were not touched for EvictAfterFrames frames are released eagerly.
				if (static_cast<uint16>(Frame - C.LastTouchedFrame) > Budget.EvictAfterFrames)
				{
					FreePages(C.FirstPage, C.ResolutionPages);
					C.bResident = false;
					C.FirstPage = 0xFFFFFFFFu;
				}
				continue;
			}
			if (!bWanted || Captures >= Budget.MaxPagesToUpdate)
			{
				continue;
			}
			const uint32 Need = static_cast<uint32>(C.ResolutionPages) * C.ResolutionPages;
			uint32 First = 0;
			if (!AllocatePages(C.ResolutionPages, First))
			{
				EvictLeastRecent(Need, Frame);
				if (!AllocatePages(C.ResolutionPages, First))
				{
					continue;
				}
			}
			C.FirstPage = First;
			C.bResident = true;
			Captures += Need;
			for (uint32 p = 0; p < Need && Written < MaxPages; ++p)
			{
				OutPages[Written++] = First + (p / C.ResolutionPages) * LUMEN_ATLAS_PAGES_X + (p % C.ResolutionPages);
			}
		}
		return Written;
	}

	uint32 FLumenScene::SelectProbes(const FViewInfo& View, const FLumenFrameBudget& Budget, uint32* OutProbes, uint32 MaxProbes)
	{
		// Probes are visited in a strided order so a small per-frame budget still covers the whole grid over time.
		const uint32 GridTotal = LUMEN_PROBE_GRID * LUMEN_PROBE_GRID * LUMEN_PROBE_GRID;
		const uint32 Limit = Budget.MaxProbesToTrace < MaxProbes ? Budget.MaxProbesToTrace : MaxProbes;
		for (uint32 n = 0; n < Limit; ++n)
		{
			ProbeCursor = (ProbeCursor + PROBE_STRIDE) % GridTotal;
			OutProbes[n] = ProbeCursor;
		}
		(void)View;
		return Limit;
	}
}
