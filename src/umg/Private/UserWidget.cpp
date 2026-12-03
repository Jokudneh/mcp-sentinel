// Copyright (c) 2026 ath engine team
#include "UserWidget.h"

#include <cmath>

#include "CoreMinimal.h"

namespace ath
{
	float EvaluateEase(EEase Ease, float T)
	{
		const float C = T < 0.f ? 0.f : (T > 1.f ? 1.f : T);
		switch (Ease)
		{
		case EEase::EaseIn: return C * C * C;
		case EEase::EaseOut:
		{
			const float Inv = 1.0f - C;
			return 1.0f - Inv * Inv * Inv;
		}
		case EEase::EaseInOut: return C < 0.5f ? 4.0f * C * C * C : 1.0f - std::pow(-2.0f * C + 2.0f, 3.0f) * 0.5f;
		case EEase::Linear: break;
		}
		return C;
	}

	ERESULT UUserWidget::AddChild(UWidget* Child)
	{
		if (Child == nullptr || Child == this)
		{
			return ERESULT_INVALIDARG;
		}
		if (Children.Num() >= static_cast<int32>(MAX_CHILDREN))
		{
			return ERESULT_OVERFLOW;
		}
		for (UWidget* Existing : Children)
		{
			if (Existing == Child)
			{
				return ERESULT_BUSY;
			}
		}
		Child->ZOrder = static_cast<uint16>(Children.Num());
		Children.Add(Child);
		return ERESULT_OK;
	}

	void UUserWidget::RemoveChild(UWidget* Child)
	{
		for (int32 i = 0; i < Children.Num(); ++i)
		{
			if (Children[i] == Child)
			{
				Children.RemoveAt(i);
				// Keep ZOrder dense so hit testing order stays equal to insertion order.
				for (int32 j = i; j < Children.Num(); ++j)
				{
					Children[j]->ZOrder = static_cast<uint16>(j);
				}
				return;
			}
		}
	}

	ERESULT UUserWidget::PlayAnimation(const FWidgetAnimTrack& Track)
	{
		if (!(Track.Duration > 0.f))
		{
			return ERESULT_INVALIDARG;
		}
		if (Tracks.Num() >= static_cast<int32>(MAX_ANIMATIONS))
		{
			UE_LOG(LogSlate, Warning, "animation cap %u reached on widget %s", MAX_ANIMATIONS, *GetName());
			return ERESULT_OVERFLOW;
		}
		FWidgetAnimTrack Copy = Track;
		Copy.Elapsed = 0.f;
		Copy.bFinished = false;
		// A new track on the same property replaces the old one so animations never fight over a value.
		for (int32 i = 0; i < Tracks.Num(); ++i)
		{
			if (Tracks[i].Property == Copy.Property)
			{
				Tracks[i] = Copy;
				return ERESULT_OK;
			}
		}
		Tracks.Add(Copy);
		return ERESULT_OK;
	}

	void UUserWidget::ApplyTrack(const FWidgetAnimTrack& Track, float Value)
	{
		switch (Track.Property)
		{
		case EWidgetAnimProperty::Opacity: Opacity = Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value); break;
		case EWidgetAnimProperty::PositionX: X = Value; break;
		case EWidgetAnimProperty::PositionY: Y = Value; break;
		case EWidgetAnimProperty::Width: W = Value < 0.f ? 0.f : Value; break;
		case EWidgetAnimProperty::Height: H = Value < 0.f ? 0.f : Value; break;
		}
	}

	void UUserWidget::Tick(float DeltaSeconds)
	{
		for (int32 i = Tracks.Num() - 1; i >= 0; --i)
		{
			FWidgetAnimTrack& T = Tracks[i];
			T.Elapsed += DeltaSeconds;
			float Alpha = T.Elapsed / T.Duration;
			if (Alpha >= 1.0f)
			{
				if (T.bLoop)
				{
					T.Elapsed = std::fmod(T.Elapsed, T.Duration);
					Alpha = T.Elapsed / T.Duration;
				}
				else
				{
					Alpha = 1.0f;
					T.bFinished = true;
				}
			}
			const float Value = T.From + (T.To - T.From) * EvaluateEase(T.Ease, Alpha);
			ApplyTrack(T, Value);
			if (T.bFinished)
			{
				const FWidgetAnimTrack Done = T;
				Tracks.RemoveAtSwap(i);
				OnAnimationFinished(Done);
			}
		}
	}

	void UUserWidget::LayoutVertical(float Padding, float Gap)
	{
		float Cursor = Y + Padding;
		const float InnerWidth = W - Padding * 2.0f;
		for (UWidget* Child : Children)
		{
			if (!Child->bVisible)
			{
				continue;
			}
			Child->X = X + Padding;
			Child->Y = Cursor;
			Child->W = InnerWidth > 0.f ? InnerWidth : 0.f;
			Cursor += Child->H + Gap;
		}
	}

	UWidget* UUserWidget::FindChildAt(float Px, float Py) const
	{
		for (int32 i = Children.Num() - 1; i >= 0; --i)
		{
			if (Children[i]->HitTest(Px, Py))
			{
				return Children[i];
			}
		}
		return nullptr;
	}

	void UUserWidget::AddReferencedObjects(TArray<UObject*>& OutRefs) const
	{
		for (UWidget* Child : Children)
		{
			OutRefs.Add(Child);
		}
	}
}
