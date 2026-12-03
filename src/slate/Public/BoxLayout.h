// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

namespace ath
{
	struct FMargin
	{
		float Left = 0.f, Top = 0.f, Right = 0.f, Bottom = 0.f;

		[[nodiscard]] float Horizontal() const { return Left + Right; }
		[[nodiscard]] float Vertical() const { return Top + Bottom; }
	};

	enum class EOrientation : uint8 { Horizontal, Vertical };

	struct FSlot
	{
		float Desired = 0.f;
		float FillWeight = 0.f;
		float MinSize = 0.f;
		float MaxSize = 1.0e9f;
		float Resolved = 0.f;
	};

	// One-axis box layout: fixed slots get Desired, fill slots share the remainder by weight and are clamped
	// to [MinSize, MaxSize]. Clamped slots return their surplus to the pool, so up to 8 relaxation passes run.
	class FBoxLayout
	{
	public:
		static constexpr uint32 MAX_RELAX_PASSES = 8;
		static constexpr int32 MAX_SLOTS = 512;

		void SetAvailable(float Size) { Available = Size; }
		void SetPadding(const FMargin& M) { Padding = M; }
		[[nodiscard]] int32 AddSlot(const FSlot& Slot) { return Slots.Add(Slot); }
		void ClearSlots() { Slots.Empty(); }
		void Arrange(EOrientation Axis);

		[[nodiscard]] const FSlot& GetSlot(int32 Index) const { return Slots[Index]; }
		[[nodiscard]] int32 GetSlotCount() const { return Slots.Num(); }

		// Offset of a slot's leading edge along the arranged axis, including padding and inter-slot spacing.
		[[nodiscard]] float GetSlotOffset(int32 Index, EOrientation Axis) const;
		[[nodiscard]] float GetTotalResolved() const;
		void SetSpacing(float InSpacing) { Spacing = InSpacing; }
		[[nodiscard]] float GetFillWeightSum() const;

		// Rounds every resolved size to whole pixels while keeping the total of the fill slots unchanged
		// (largest remainder method), so adjacent widgets never leave a one pixel seam.
		void SnapToPixels();

	private:
		TArray<FSlot> Slots;
		FMargin Padding;
		float Available = 0.f;
		float Spacing = 0.f;
	};
}
