// Copyright (c) 2026 ath engine team
#include "AudioMixerSource.h"

#include <cmath>

#include "CoreMinimal.h"
#include "AudioMixer.h"

namespace ath
{
	namespace
	{
		constexpr float HALF_PI = 1.57079632679f;
		constexpr float MIN_FADE_SECONDS = 0.002f;
		constexpr float INV_PCM16 = 1.0f / 32768.0f;
	}

	ERESULT FAudioMixerSource::Start(const int16* InSamples, uint32 InLength, uint32 InSampleRate, bool bInLoop, float FadeInSeconds)
	{
		if (InSamples == nullptr || InLength < 2 || InSampleRate < 8000 || InSampleRate > 192000)
		{
			return ERESULT_INVALIDARG;
		}
		Samples = InSamples;
		Length = InLength;
		SampleRate = InSampleRate;
		bLoop = bInLoop;
		Position = 0.0;
		Pitch = 1.0f;
		DistanceGain = 1.0f;
		Pan = 0.f;
		if (FadeInSeconds > MIN_FADE_SECONDS)
		{
			FadeGain = 0.f;
			FadeStep = 1.0f / (FadeInSeconds * static_cast<float>(AUDIO_SAMPLE_RATE));
			State = ESourceState::FadingIn;
		}
		else
		{
			FadeGain = 1.0f;
			FadeStep = 0.f;
			State = ESourceState::Playing;
		}
		return ERESULT_OK;
	}

	void FAudioMixerSource::RequestStop(float FadeOutSeconds)
	{
		if (State == ESourceState::Stopped)
		{
			return;
		}
		if (FadeOutSeconds <= MIN_FADE_SECONDS)
		{
			State = ESourceState::Stopped;
			return;
		}
		State = ESourceState::FadingOut;
		FadeStep = -(FadeGain > 0.f ? FadeGain : 1.0f) / (FadeOutSeconds * static_cast<float>(AUDIO_SAMPLE_RATE));
	}

	void FAudioMixerSource::SetPitch(float InPitch)
	{
		if (!std::isfinite(InPitch))
		{
			return;
		}
		Pitch = InPitch < MIN_PITCH ? MIN_PITCH : (InPitch > MAX_PITCH ? MAX_PITCH : InPitch);
	}

	bool FAudioMixerSource::IsAudible() const
	{
		// Virtualized sources keep their position but skip rendering, so audibility is the only gate.
		// Below -80 dB the voice cannot be heard against any realistic noise floor and may be virtualized.
		return State != ESourceState::Stopped && GetCurrentGain() > 1.0e-4f;
	}

	void FAudioMixerSource::Seek(float Seconds)
	{
		if (State == ESourceState::Stopped || !std::isfinite(Seconds))
		{
			return;
		}
		const double Target = static_cast<double>(Seconds < 0.f ? 0.f : Seconds) * static_cast<double>(SampleRate);
		const double Last = static_cast<double>(Length) - 1.0;
		Position = Target > Last ? Last : Target;
		// A seek during a fade keeps the fade state; only the read position moves.
		UE_LOG(LogAudio, VeryVerbose, "source seek to %.3f s", Seconds);
	}

	float FAudioMixerSource::ComputeAttenuation(float Distance, const FAttenuationSettings& S)
	{
		if (S.Model == EAttenuationModel::None || Distance <= S.InnerRadius)
		{
			return 1.0f;
		}
		const float Span = S.FalloffDistance > S.InnerRadius ? S.FalloffDistance - S.InnerRadius : 1.0f;
		const float T = (Distance - S.InnerRadius) / Span;
		float Gain = 1.0f;
		switch (S.Model)
		{
		case EAttenuationModel::Linear:
			Gain = 1.0f - T;
			break;
		case EAttenuationModel::InverseSquare:
		{
			const float Ratio = S.InnerRadius / Distance;
			Gain = Ratio * Ratio;
			break;
		}
		case EAttenuationModel::LogarithmicReverse:
			Gain = 1.0f - std::log10(1.0f + 9.0f * (T > 1.f ? 1.f : T));
			break;
		case EAttenuationModel::None:
			break;
		}
		return Gain < S.MinGain ? S.MinGain : (Gain > 1.0f ? 1.0f : Gain);
	}

	void FAudioMixerSource::SetSpatial(float DistanceCm, float PanNormalized, const FAttenuationSettings& Settings)
	{
		DistanceGain = ComputeAttenuation(DistanceCm, Settings);
		Pan = PanNormalized < -1.f ? -1.f : (PanNormalized > 1.f ? 1.f : PanNormalized);
	}

	float FAudioMixerSource::Sample(double Pos) const
	{
		const uint32 I = static_cast<uint32>(Pos);
		const float Frac = static_cast<float>(Pos - static_cast<double>(I));
		const uint32 J = I + 1 < Length ? I + 1 : (bLoop ? 0u : I);
		return (static_cast<float>(Samples[I]) * (1.0f - Frac) + static_cast<float>(Samples[J]) * Frac) * INV_PCM16;
	}

	bool FAudioMixerSource::Render(float* Out, uint32 Frames)
	{
		if (State == ESourceState::Stopped)
		{
			return false;
		}
		const double Step = static_cast<double>(Pitch) * static_cast<double>(SampleRate) / static_cast<double>(AUDIO_SAMPLE_RATE);
		const float Angle = (Pan + 1.0f) * 0.5f * HALF_PI;
		const float GainL = std::cos(Angle);
		const float GainR = std::sin(Angle);
		for (uint32 n = 0; n < Frames; ++n)
		{
			if (Position >= static_cast<double>(Length))
			{
				if (!bLoop)
				{
					State = ESourceState::Stopped;
					return false;
				}
				Position -= static_cast<double>(Length);
			}
			if (State == ESourceState::FadingIn)
			{
				FadeGain += FadeStep;
				if (FadeGain >= 1.0f)
				{
					FadeGain = 1.0f;
					State = ESourceState::Playing;
				}
			}
			else if (State == ESourceState::FadingOut)
			{
				FadeGain += FadeStep;
				if (FadeGain <= 0.f)
				{
					FadeGain = 0.f;
					State = ESourceState::Stopped;
					return false;
				}
			}
			const float S = Sample(Position) * DistanceGain * FadeGain;
			Out[n * AUDIO_CHANNELS] += S * GainL;
			Out[n * AUDIO_CHANNELS + 1] += S * GainR;
			Position += Step;
		}
		return true;
	}
}
