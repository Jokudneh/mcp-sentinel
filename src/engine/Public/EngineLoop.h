// Copyright (c) 2026 ath engine team
#pragma once

#include "UObject/Object.h"
#include "World.h"

namespace ath
{
	struct FFrameTimings
	{
		uint64 FrameIndex = 0;
		double GameMs = 0.0;
		double RenderMs = 0.0;
		double WaitMs = 0.0;
	};

	// Drives the fixed-budget main loop. Budget is 16666 us (60 Hz); a frame that overruns by more than
	// HITCH_FACTOR times the budget is reported once and its delta is clamped so simulation does not jump.
	class FEngineLoop
	{
	public:
		static constexpr uint32 BUDGET_US = 16666;
		static constexpr double HITCH_FACTOR = 3.0;
		static constexpr double MAX_DELTA_SECONDS = 0.1;
		static constexpr uint32 TIMING_HISTORY = 240;
		static constexpr uint32 MAX_TICKABLES = 4096;

		[[nodiscard]] ERESULT Init(uint32 TargetFps);
		void Shutdown();
		void Tick(double RealDeltaSeconds);

		[[nodiscard]] ERESULT AddTickable(UObject* Object);
		void SetWorld(UWorld* InWorld) { World = InWorld; }
		[[nodiscard]] UWorld* GetWorld() const { return World; }

		// Milliseconds the caller should sleep to hit the target frame time, given work already spent this frame.
		[[nodiscard]] double ComputeSleepMs(double WorkMs) const;
		void RecordRenderTime(double RenderMs, double WaitMs);

		[[nodiscard]] double GetSmoothedFrameMs() const { return SmoothedMs; }
		[[nodiscard]] double GetAverageFps() const { return SmoothedMs > 0.0 ? 1000.0 / SmoothedMs : 0.0; }
		void ResetStats();
		// Game-thread time at the given percentile (0..100) over the recorded history, e.g. 99 for the p99 hitch metric.
		[[nodiscard]] double GetPercentileGameMs(double Percentile) const;
		[[nodiscard]] double GetWorstFrameMs() const { return WorstMs; }
		[[nodiscard]] uint64 GetFrameIndex() const { return FrameIndex; }
		[[nodiscard]] uint32 GetHitchCount() const { return HitchCount; }
		[[nodiscard]] uint32 GetTickableCount() const { return static_cast<uint32>(Tickables.Num()); }
		[[nodiscard]] const FFrameTimings& GetTimings(uint64 Frame) const { return History[Frame % TIMING_HISTORY]; }

	private:
		TArray<UObject*> Tickables;
		FFrameTimings History[TIMING_HISTORY];
		UWorld* World = nullptr;
		double SmoothedMs = 16.666;
		double WorstMs = 0.0;
		double BudgetSeconds = BUDGET_US / 1.0e6;
		uint64 FrameIndex = 0;
		uint32 HitchCount = 0;
		bool bInitialized = false;
	};
}
