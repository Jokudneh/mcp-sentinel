// Copyright (c) 2026 ath engine team
#include "BoxLayout.h"

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr float EPSILON = 1.0e-4f;

		ATH_FORCEINLINE float ClampSize(const FSlot& S, float Value)
		{
			return Value < S.MinSize ? S.MinSize : (Value > S.MaxSize ? S.MaxSize : Value);
		}
	}

	void FBoxLayout::Arrange(EOrientation Axis)
	{
		check(Slots.Num() <= MAX_SLOTS);
		const float PaddingAxis = Axis == EOrientation::Horizontal ? Padding.Horizontal() : Padding.Vertical();
		const float SpacingTotal = Slots.Num() > 1 ? Spacing * static_cast<float>(Slots.Num() - 1) : 0.f;
		const float Inner = Available - PaddingAxis - SpacingTotal;

		float Fixed = 0.f;
		float TotalWeight = 0.f;
		for (FSlot& S : Slots)
		{
			S.Resolved = 0.f;
			if (S.FillWeight > 0.f)
			{
				TotalWeight += S.FillWeight;
			}
			else
			{
				S.Resolved = ClampSize(S, S.Desired);
				Fixed += S.Resolved;
			}
		}
		float Remaining = Inner - Fixed;
		if (Remaining < 0.f)
		{
			Remaining = 0.f;
		}

		bool bLocked[MAX_SLOTS] = {};
		for (uint32 Pass = 0; Pass < MAX_RELAX_PASSES && TotalWeight > EPSILON; ++Pass)
		{
			const float PerWeight = Remaining / TotalWeight;
			bool bChanged = false;
			for (int32 i = 0; i < Slots.Num(); ++i)
			{
				FSlot& S = Slots[i];
				if (S.FillWeight <= 0.f || bLocked[i])
				{
					continue;
				}
				const float Want = PerWeight * S.FillWeight;
				const float Clamped = ClampSize(S, Want);
				if (Clamped != Want)
				{
					// Lock the clamped slot and hand its surplus (or deficit) back to the shared pool.
					bLocked[i] = true;
					S.Resolved = Clamped;
					Remaining -= Clamped;
					TotalWeight -= S.FillWeight;
					bChanged = true;
					break;
				}
				S.Resolved = Want;
			}
			if (!bChanged)
			{
				break;
			}
		}
		// Slots still unlocked after the last pass keep the share computed in that pass.
		if (TotalWeight > EPSILON)
		{
			const float PerWeight = Remaining / TotalWeight;
			for (int32 i = 0; i < Slots.Num(); ++i)
			{
				if (Slots[i].FillWeight > 0.f && !bLocked[i])
				{
					Slots[i].Resolved = ClampSize(Slots[i], PerWeight * Slots[i].FillWeight);
				}
			}
		}
	}

	float FBoxLayout::GetSlotOffset(int32 Index, EOrientation Axis) const
	{
		check(Index >= 0 && Index < Slots.Num());
		float Offset = Axis == EOrientation::Horizontal ? Padding.Left : Padding.Top;
		for (int32 i = 0; i < Index; ++i)
		{
			Offset += Slots[i].Resolved + Spacing;
		}
		return Offset;
	}

	float FBoxLayout::GetFillWeightSum() const
	{
		float Sum = 0.f;
		for (const FSlot& S : Slots)
		{
			Sum += S.FillWeight > 0.f ? S.FillWeight : 0.f;
		}
		return Sum;
	}

	void FBoxLayout::SnapToPixels()
	{
		float FillTotal = 0.f;
		for (const FSlot& S : Slots)
		{
			FillTotal += S.FillWeight > 0.f ? S.Resolved : 0.f;
		}
		int32 Target = static_cast<int32>(FillTotal + 0.5f);
		int32 Assigned = 0;
		float Frac[MAX_SLOTS] = {};
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			FSlot& S = Slots[i];
			const float Floor = static_cast<float>(static_cast<int32>(S.Resolved));
			if (S.FillWeight > 0.f)
			{
				Frac[i] = S.Resolved - Floor;
				Assigned += static_cast<int32>(Floor);
			}
			S.Resolved = S.FillWeight > 0.f ? Floor : static_cast<float>(static_cast<int32>(S.Resolved + 0.5f));
		}
		// Hand the remaining whole pixels to the fill slots with the largest fractional parts first.
		while (Assigned < Target)
		{
			int32 Best = -1;
			for (int32 i = 0; i < Slots.Num(); ++i)
			{
				if (Slots[i].FillWeight > 0.f && (Best < 0 || Frac[i] > Frac[Best]))
				{
					Best = i;
				}
			}
			if (Best < 0)
			{
				break;
			}
			Slots[Best].Resolved += 1.0f;
			Frac[Best] = -1.0f;
			++Assigned;
		}
	}

	float FBoxLayout::GetTotalResolved() const
	{
		float Total = 0.f;
		for (const FSlot& S : Slots)
		{
			Total += S.Resolved;
		}
		return Slots.Num() > 1 ? Total + Spacing * static_cast<float>(Slots.Num() - 1) : Total;
	}
}
