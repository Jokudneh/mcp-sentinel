// Copyright (c) 2026 ath engine team
#pragma once

#include "UObject/Object.h"

namespace ath
{
	class UWidget : public UObject
	{
	public:
		float X = 0.f, Y = 0.f, W = 0.f, H = 0.f;
		float Opacity = 1.0f;
		bool bVisible = true;
		uint16 ZOrder = 0;
		uint32 PoolIndex = 0xFFFFFFFFu;

		[[nodiscard]] bool IsHitTestable() const { return bVisible && Opacity > 0.01f; }
		[[nodiscard]] bool HitTest(float Px, float Py) const { return IsHitTestable() && Px >= X && Py >= Y && Px < X + W && Py < Y + H; }
		void ResetToDefaults()
		{
			X = Y = W = H = 0.f;
			Opacity = 1.0f;
			bVisible = false;
			ZOrder = 0;
		}
	};

	struct FWidgetPoolStats
	{
		uint32 Acquired = 0;
		uint32 Released = 0;
		uint32 FailedAcquires = 0;
		uint32 HighWater = 0;
	};

	// Fixed-capacity pool of 2048 widgets. Acquire is O(1) from a free stack; Release clears state so that a
	// recycled widget never leaks the previous screen's layout. Game thread only.
	class FWidgetPool
	{
	public:
		static constexpr uint32 CAPACITY = 2048;

		FWidgetPool();
		~FWidgetPool();
		FWidgetPool(const FWidgetPool&) = delete;
		FWidgetPool& operator=(const FWidgetPool&) = delete;

		[[nodiscard]] UWidget* Acquire(float X, float Y, float W, float H);
		void Release(UWidget* Widget);
		[[nodiscard]] bool OwnsWidget(const UWidget* Widget) const { return Widget != nullptr && Widget->PoolIndex < CAPACITY && Widgets[Widget->PoolIndex] == Widget; }
		[[nodiscard]] uint32 GetInUse() const { return InUse; }
		[[nodiscard]] const FWidgetPoolStats& GetStats() const { return Stats; }

		// Returns the topmost acquired, visible widget under the point, or nullptr.
		[[nodiscard]] UWidget* HitTest(float Px, float Py) const;

		// Releases everything at once, e.g. when a screen is torn down; returns how many widgets were acquired.
		uint32 ReleaseAll();
		[[nodiscard]] uint32 CountVisible() const;
		[[nodiscard]] uint16 GetHighestZOrder() const;
		void DumpUsage() const;
		void ReportLeaks() const;

	private:
		UWidget* Widgets[CAPACITY];
		uint32 FreeStack[CAPACITY];
		bool bAcquired[CAPACITY] = {};
		uint32 FreeTop = 0;
		uint32 InUse = 0;
		FWidgetPoolStats Stats;
	};

	[[nodiscard]] bool ValidatePoolInvariants(const FWidgetPool& Pool);
}
