// Copyright (c) 2026 ath engine team
#pragma once

#include "WidgetPool.h"
#include "Containers/Array.h"

namespace ath
{
	enum class EWidgetAnimProperty : uint8
	{
		Opacity,
		PositionX,
		PositionY,
		Width,
		Height,
	};

	enum class EEase : uint8
	{
		Linear,
		EaseIn,
		EaseOut,
		EaseInOut,
	};

	struct FWidgetAnimTrack
	{
		EWidgetAnimProperty Property = EWidgetAnimProperty::Opacity;
		EEase Ease = EEase::Linear;
		float From = 0.f;
		float To = 1.f;
		float Duration = 0.25f;
		float Elapsed = 0.f;
		bool bLoop = false;
		bool bFinished = false;
	};

	// Composite widget: a rect, a list of child widgets laid out relative to it, and a small animation player.
	// Children are owned by an FWidgetPool; the user widget only holds raw pointers and releases nothing.
	class UUserWidget : public UWidget
	{
	public:
		static constexpr uint32 MAX_CHILDREN = 128;
		static constexpr uint32 MAX_ANIMATIONS = 32;

		[[nodiscard]] ERESULT AddChild(UWidget* Child);
		void RemoveChild(UWidget* Child);
		[[nodiscard]] ERESULT PlayAnimation(const FWidgetAnimTrack& Track);
		void StopAllAnimations() { Tracks.Empty(); }

		// Advances animations, then positions children as a vertical stack with the given padding and gap.
		void Tick(float DeltaSeconds);
		void LayoutVertical(float Padding, float Gap);

		[[nodiscard]] uint32 GetChildCount() const { return static_cast<uint32>(Children.Num()); }
		[[nodiscard]] uint32 GetActiveAnimationCount() const { return static_cast<uint32>(Tracks.Num()); }
		[[nodiscard]] UWidget* FindChildAt(float Px, float Py) const;

		void AddReferencedObjects(TArray<UObject*>& OutRefs) const override;
		virtual void OnConstruct() {}
		virtual void OnAnimationFinished(const FWidgetAnimTrack& Track) { (void)Track; }

	private:
		void ApplyTrack(const FWidgetAnimTrack& Track, float Value);

		TArray<UWidget*> Children;
		TArray<FWidgetAnimTrack> Tracks;
	};

	[[nodiscard]] float EvaluateEase(EEase Ease, float T);
}
