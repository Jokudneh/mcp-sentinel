// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

namespace ath
{
	enum class EAttenuationModel : uint8
	{
		None,
		Linear,
		InverseSquare,
		LogarithmicReverse,
	};

	struct FAttenuationSettings
	{
		EAttenuationModel Model = EAttenuationModel::InverseSquare;
		float InnerRadius = 150.f;
		float FalloffDistance = 4000.f;
		float MinGain = 0.0f;
	};

	enum class ESourceState : uint8
	{
		Stopped,
		FadingIn,
		Playing,
		FadingOut,
	};

	// One playing sound. Holds a pointer to mono PCM16 owned by the sound bank and resamples it to the output
	// rate with linear interpolation. All members are touched by the audio thread only after Start; the game
	// thread communicates through the Request* setters, which write plain fields between blocks.
	class FAudioMixerSource
	{
	public:
		static constexpr uint32 MAX_PITCH_STEPS = 64;
		static constexpr float MIN_PITCH = 0.25f;
		static constexpr float MAX_PITCH = 4.0f;

		[[nodiscard]] ERESULT Start(const int16* InSamples, uint32 InLength, uint32 InSampleRate, bool bInLoop, float FadeInSeconds);
		void RequestStop(float FadeOutSeconds);
		void SetPitch(float InPitch);
		// Jumps to a time offset; clamped to the clip so a stale request after a short sound ends cannot read past it.
		void Seek(float Seconds);
		[[nodiscard]] bool IsAudible() const;
		[[nodiscard]] float GetDurationSeconds() const { return SampleRate != 0 ? static_cast<float>(Length) / static_cast<float>(SampleRate) : 0.f; }
		void SetSpatial(float DistanceCm, float PanNormalized, const FAttenuationSettings& Settings);

		// Renders Frames stereo frames, adding into Out. Returns false once the source has finished.
		[[nodiscard]] bool Render(float* Out, uint32 Frames);

		[[nodiscard]] ESourceState GetState() const { return State; }
		[[nodiscard]] float GetPlaybackSeconds() const { return static_cast<float>(Position) / static_cast<float>(SampleRate); }
		[[nodiscard]] float GetCurrentGain() const { return DistanceGain * FadeGain; }

	private:
		[[nodiscard]] static float ComputeAttenuation(float Distance, const FAttenuationSettings& S);
		[[nodiscard]] float Sample(double Pos) const;

		const int16* Samples = nullptr;
		uint32 Length = 0;
		uint32 SampleRate = 48000;
		double Position = 0.0;
		float Pitch = 1.0f;
		float Pan = 0.f;
		float DistanceGain = 1.0f;
		float FadeGain = 0.f;
		float FadeStep = 0.f;
		ESourceState State = ESourceState::Stopped;
		bool bLoop = false;
	};
}
