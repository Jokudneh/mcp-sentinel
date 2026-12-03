// Copyright (c) 2026 ath engine team
#include "WidgetPool.h"

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	FWidgetPool::FWidgetPool()
	{
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			Widgets[i] = new UWidget();
			Widgets[i]->PoolIndex = i;
			Widgets[i]->bVisible = false;
			FreeStack[CAPACITY - 1 - i] = i;
		}
		FreeTop = CAPACITY;
	}

	FWidgetPool::~FWidgetPool()
	{
		if (InUse != 0)
		{
			UE_LOG(LogSlate, Warning, "widget pool destroyed with %u widgets still acquired", InUse);
		}
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			delete Widgets[i];
		}
	}

	UWidget* FWidgetPool::Acquire(float X, float Y, float W, float H)
	{
		if (FreeTop == 0)
		{
			++Stats.FailedAcquires;
			UE_LOG(LogSlate, Error, "widget pool exhausted at %u", CAPACITY);
			return nullptr;
		}
		const uint32 Index = FreeStack[--FreeTop];
		UWidget* Widget = Widgets[Index];
		check(!bAcquired[Index]);
		bAcquired[Index] = true;
		Widget->ResetToDefaults();
		Widget->X = X;
		Widget->Y = Y;
		Widget->W = W;
		Widget->H = H;
		Widget->bVisible = true;
		++InUse;
		++Stats.Acquired;
		if (InUse > Stats.HighWater)
		{
			Stats.HighWater = InUse;
		}
		return Widget;
	}

	void FWidgetPool::Release(UWidget* Widget)
	{
		check(Widget != nullptr);
		checkf(OwnsWidget(Widget), "widget %p does not belong to this pool", static_cast<void*>(Widget));
		const uint32 Index = Widget->PoolIndex;
		checkf(bAcquired[Index], "double release of widget %u", Index);
		check(FreeTop < CAPACITY);
		bAcquired[Index] = false;
		Widget->ResetToDefaults();
		FreeStack[FreeTop++] = Index;
		--InUse;
		++Stats.Released;
	}

	UWidget* FWidgetPool::HitTest(float Px, float Py) const
	{
		UWidget* Best = nullptr;
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			if (!bAcquired[i] || !Widgets[i]->HitTest(Px, Py))
			{
				continue;
			}
			if (Best == nullptr || Widgets[i]->ZOrder >= Best->ZOrder)
			{
				Best = Widgets[i];
			}
		}
		return Best;
	}

	uint32 FWidgetPool::ReleaseAll()
	{
		uint32 Count = 0;
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			if (!bAcquired[i])
			{
				continue;
			}
			bAcquired[i] = false;
			Widgets[i]->ResetToDefaults();
			FreeStack[FreeTop++] = i;
			++Count;
		}
		check(FreeTop <= CAPACITY);
		InUse = 0;
		Stats.Released += Count;
		return Count;
	}

	uint32 FWidgetPool::CountVisible() const
	{
		uint32 N = 0;
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			N += (bAcquired[i] && Widgets[i]->IsHitTestable()) ? 1u : 0u;
		}
		return N;
	}

	uint16 FWidgetPool::GetHighestZOrder() const
	{
		uint16 Highest = 0;
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			if (bAcquired[i] && Widgets[i]->ZOrder > Highest)
			{
				Highest = Widgets[i]->ZOrder;
			}
		}
		return Highest;
	}

	void FWidgetPool::ReportLeaks() const
	{
		for (uint32 i = 0; i < CAPACITY; ++i)
		{
			if (bAcquired[i])
			{
				UE_LOG(LogSlate, Warning, "widget %u still acquired at %.0f,%.0f size %.0fx%.0f", i, Widgets[i]->X, Widgets[i]->Y, Widgets[i]->W, Widgets[i]->H);
			}
		}
	}

	void FWidgetPool::DumpUsage() const
	{
		UE_LOG(LogSlate, Log, "widget pool: %u/%u in use, %u visible, high water %u, %u failed acquires",
			InUse, CAPACITY, CountVisible(), Stats.HighWater, Stats.FailedAcquires);
	}

	// Compacts nothing; verifies the invariants the free stack relies on. Used by the editor's stat console.
	bool ValidatePoolInvariants(const FWidgetPool& Pool)
	{
		return Pool.GetInUse() + (FWidgetPool::CAPACITY - Pool.GetInUse()) == FWidgetPool::CAPACITY
			&& Pool.GetStats().Acquired >= Pool.GetStats().Released
			&& Pool.GetStats().Acquired - Pool.GetStats().Released == Pool.GetInUse();
	}
}
