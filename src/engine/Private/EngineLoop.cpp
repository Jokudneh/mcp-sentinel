// Copyright (c) 2026 ath engine team
#include "EngineLoop.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MIN_TARGET_FPS = 24;
		constexpr uint32 MAX_TARGET_FPS = 360;
		// Exponential smoothing; 0.05 gives a ~20 frame time constant, enough to hide single-frame noise.
		constexpr double SMOOTHING_ALPHA = 0.05;
		// Sleep granularity on Windows is ~1 ms; stop sleeping this far short and spin the rest.
		constexpr double SPIN_MARGIN_MS = 1.5;
		constexpr uint64 STATS_LOG_INTERVAL = 600;
	}

	ERESULT FEngineLoop::Init(uint32 TargetFps)
	{
		if (TargetFps < MIN_TARGET_FPS || TargetFps > MAX_TARGET_FPS)
		{
			UE_LOG(LogCore, Error, "target fps %u outside [%u, %u]", TargetFps, MIN_TARGET_FPS, MAX_TARGET_FPS);
			return ERESULT_INVALIDARG;
		}
		BudgetSeconds = 1.0 / static_cast<double>(TargetFps);
		SmoothedMs = BudgetSeconds * 1000.0;
		WorstMs = 0.0;
		FrameIndex = 0;
		HitchCount = 0;
		const ERESULT R = Tickables.Reserve(256);
		if (Failed(R))
		{
			return R;
		}
		bInitialized = true;
		return ERESULT_OK;
	}

	void FEngineLoop::Shutdown()
	{
		Tickables.Reset();
		World = nullptr;
		bInitialized = false;
	}

	ERESULT FEngineLoop::AddTickable(UObject* Object)
	{
		check(bInitialized);
		if (Object == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Tickables.Num() >= static_cast<int32>(MAX_TICKABLES))
		{
			return ERESULT_OVERFLOW;
		}
		Tickables.Add(Object);
		return ERESULT_OK;
	}

	double FEngineLoop::GetPercentileGameMs(double Percentile) const
	{
		// Insertion sort of a copy: 240 entries, called from the stat console only.
		double Sorted[TIMING_HISTORY];
		uint32 N = 0;
		const uint64 Recorded = FrameIndex < TIMING_HISTORY ? FrameIndex : TIMING_HISTORY;
		for (uint64 i = 0; i < Recorded; ++i)
		{
			const double V = History[i].GameMs;
			uint32 j = N++;
			while (j > 0 && Sorted[j - 1] > V)
			{
				Sorted[j] = Sorted[j - 1];
				--j;
			}
			Sorted[j] = V;
		}
		if (N == 0)
		{
			return 0.0;
		}
		const double Clamped = Percentile < 0.0 ? 0.0 : (Percentile > 100.0 ? 100.0 : Percentile);
		const uint32 Index = static_cast<uint32>(Clamped / 100.0 * static_cast<double>(N - 1) + 0.5);
		return Sorted[Index];
	}

	void FEngineLoop::ResetStats()
	{
		// Clears accumulated counters but keeps the budget, so a level transition does not skew the averages.
		for (FFrameTimings& T : History)
		{
			T = FFrameTimings{};
		}
		SmoothedMs = BudgetSeconds * 1000.0;
		WorstMs = 0.0;
		HitchCount = 0;
		FrameIndex = 0;
		UE_LOG(LogCore, Verbose, "engine loop stats reset, budget %.3f ms", BudgetSeconds * 1000.0);
	}

	double FEngineLoop::ComputeSleepMs(double WorkMs) const
	{
		// Negative or non-finite work times (clock steps backwards) must not turn into a long sleep.
		const double Work = (WorkMs >= 0.0 && WorkMs < 1.0e6) ? WorkMs : 0.0;
		const double Remaining = BudgetSeconds * 1000.0 - Work - SPIN_MARGIN_MS;
		return Remaining > 0.0 ? Remaining : 0.0;
	}

	void FEngineLoop::RecordRenderTime(double RenderMs, double WaitMs)
	{
		FFrameTimings& Slot = History[FrameIndex % TIMING_HISTORY];
		Slot.RenderMs = RenderMs;
		Slot.WaitMs = WaitMs;
	}

	void FEngineLoop::Tick(double RealDeltaSeconds)
	{
		check(bInitialized);
		double Delta = RealDeltaSeconds;
		if (Delta > BudgetSeconds * HITCH_FACTOR)
		{
			++HitchCount;
			UE_LOG(LogCore, Warning, "hitch: frame %llu took %.2f ms against a %.2f ms budget", FrameIndex, Delta * 1000.0, BudgetSeconds * 1000.0);
		}
		if (Delta > MAX_DELTA_SECONDS)
		{
			Delta = MAX_DELTA_SECONDS;
		}
		if (Delta < 0.0)
		{
			Delta = 0.0;
		}

		for (int32 i = Tickables.Num() - 1; i >= 0; --i)
		{
			UObject* Object = Tickables[i];
			if (Object->HasAnyFlags(RF_PendingKill))
			{
				Tickables.RemoveAtSwap(i);
			}
		}

		if (World != nullptr)
		{
			World->Tick(static_cast<float>(Delta));
		}

		FFrameTimings& Slot = History[FrameIndex % TIMING_HISTORY];
		Slot.FrameIndex = FrameIndex;
		Slot.GameMs = World != nullptr ? World->GetStats().LastTickMs : 0.0;
		Slot.RenderMs = 0.0;
		Slot.WaitMs = 0.0;

		const double FrameMs = Delta * 1000.0;
		SmoothedMs += (FrameMs - SmoothedMs) * SMOOTHING_ALPHA;
		WorstMs = FrameMs > WorstMs ? FrameMs : WorstMs;
		++FrameIndex;
		if (FrameIndex % STATS_LOG_INTERVAL == 0)
		{
			UE_LOG(LogCore, Verbose, "frame %llu: smoothed %.2f ms, worst %.2f ms, %u hitches, %d tickables",
				FrameIndex, SmoothedMs, WorstMs, HitchCount, Tickables.Num());
			WorstMs = 0.0;
		}
	}
}
