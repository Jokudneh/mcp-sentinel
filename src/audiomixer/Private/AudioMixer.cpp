// Copyright (c) 2026 ath engine team
#include "AudioMixer.h"

#include <cmath>
#include <cstring>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 RING_MASK = AUDIO_RING_FRAMES - 1;
		constexpr float HALF_PI = 1.57079632679f;
		constexpr float SOFT_CLIP_KNEE = 0.89f;

		// tanh-like soft clip above the knee; below it the signal passes untouched to keep transients clean.
		ATH_FORCEINLINE float SoftClip(float X)
		{
			const float A = std::fabs(X);
			if (A <= SOFT_CLIP_KNEE)
			{
				return X;
			}
			const float Over = (A - SOFT_CLIP_KNEE) / (1.0f - SOFT_CLIP_KNEE);
			const float Shaped = SOFT_CLIP_KNEE + (1.0f - SOFT_CLIP_KNEE) * (Over / (1.0f + Over));
			return X < 0.f ? -Shaped : Shaped;
		}
	}

	uint32 FAudioRing::GetReadableFrames() const
	{
		return WriteIndex.load(std::memory_order_acquire) - ReadIndex.load(std::memory_order_acquire);
	}

	uint32 FAudioRing::Write(const float* Frames, uint32 FrameCount)
	{
		const uint32 W = WriteIndex.load(std::memory_order_relaxed);
		const uint32 R = ReadIndex.load(std::memory_order_acquire);
		const uint32 Free = AUDIO_RING_FRAMES - (W - R);
		const uint32 N = FrameCount < Free ? FrameCount : Free;
		for (uint32 i = 0; i < N; ++i)
		{
			const uint32 Slot = ((W + i) & RING_MASK) * AUDIO_CHANNELS;
			Data[Slot] = Frames[i * AUDIO_CHANNELS];
			Data[Slot + 1] = Frames[i * AUDIO_CHANNELS + 1];
		}
		WriteIndex.store(W + N, std::memory_order_release);
		return N;
	}

	uint32 FAudioRing::Read(float* Frames, uint32 FrameCount)
	{
		const uint32 R = ReadIndex.load(std::memory_order_relaxed);
		const uint32 W = WriteIndex.load(std::memory_order_acquire);
		const uint32 Avail = W - R;
		const uint32 N = FrameCount < Avail ? FrameCount : Avail;
		for (uint32 i = 0; i < N; ++i)
		{
			const uint32 Slot = ((R + i) & RING_MASK) * AUDIO_CHANNELS;
			Frames[i * AUDIO_CHANNELS] = Data[Slot];
			Frames[i * AUDIO_CHANNELS + 1] = Data[Slot + 1];
		}
		if (N < FrameCount)
		{
			std::memset(Frames + N * AUDIO_CHANNELS, 0, (FrameCount - N) * AUDIO_CHANNELS * sizeof(float));
			Underruns.fetch_add(1, std::memory_order_relaxed);
		}
		ReadIndex.store(R + N, std::memory_order_release);
		return N;
	}

	ERESULT FAudioMixer::PlayVoice(const FVoice& Voice, uint32& OutVoiceId)
	{
		if (Voice.Samples == nullptr || Voice.LengthFrames == 0)
		{
			return ERESULT_INVALIDARG;
		}
		for (uint32 i = 0; i < MAX_VOICES; ++i)
		{
			if (!bUsed[i])
			{
				Voices[i] = Voice;
				Voices[i].Cursor = 0;
				Voices[i].Pan = Voice.Pan < -1.f ? -1.f : (Voice.Pan > 1.f ? 1.f : Voice.Pan);
				bUsed[i] = true;
				++Active;
				OutVoiceId = i;
				return ERESULT_OK;
			}
		}
		UE_LOG(LogAudio, Warning, "voice limit %u reached, dropping request", MAX_VOICES);
		return ERESULT_BUSY;
	}

	void FAudioMixer::StopVoice(uint32 VoiceId)
	{
		if (VoiceId < MAX_VOICES && bUsed[VoiceId])
		{
			bUsed[VoiceId] = false;
			--Active;
		}
	}

	void FAudioMixer::SetVoiceGain(uint32 VoiceId, float Gain)
	{
		if (VoiceId < MAX_VOICES && bUsed[VoiceId] && std::isfinite(Gain))
		{
			Voices[VoiceId].Gain = Gain < 0.f ? 0.f : (Gain > 4.f ? 4.f : Gain);
		}
	}

	void FAudioMixer::MixBlock(float* Out, uint32 Frames)
	{
		check(Frames <= AUDIO_BLOCK_FRAMES * 4);
		std::memset(Out, 0, static_cast<SIZE_T>(Frames) * AUDIO_CHANNELS * sizeof(float));
		for (uint32 v = 0; v < MAX_VOICES; ++v)
		{
			if (!bUsed[v])
			{
				continue;
			}
			FVoice& Voice = Voices[v];
			const float Angle = (Voice.Pan + 1.0f) * 0.5f * HALF_PI;
			const float GainL = Voice.Gain * std::cos(Angle);
			const float GainR = Voice.Gain * std::sin(Angle);
			for (uint32 i = 0; i < Frames; ++i)
			{
				if (Voice.Cursor >= Voice.LengthFrames)
				{
					if (!Voice.bLoop)
					{
						bUsed[v] = false;
						--Active;
						break;
					}
					Voice.Cursor = 0;
				}
				const float S = Voice.Samples[Voice.Cursor++];
				Out[i * AUDIO_CHANNELS] += S * GainL;
				Out[i * AUDIO_CHANNELS + 1] += S * GainR;
			}
		}
		const uint32 Total = Frames * AUDIO_CHANNELS;
		float Peak = 0.f;
		for (uint32 i = 0; i < Total; ++i)
		{
			Out[i] = SoftClip(Out[i]);
			const float A = std::fabs(Out[i]);
			Peak = A > Peak ? A : Peak;
		}
		LastPeak = Peak;
	}

	// Converts 16-bit PCM to float in [-1, 1). Used by the cue loader; the scale is 1/32768 so that -32768 maps
	// to exactly -1.0 and +32767 stays strictly below 1.0.
	void ConvertPcm16ToFloat(const int16* Src, float* Dst, uint32 SampleCount)
	{
		constexpr float SCALE = 1.0f / 32768.0f;
		for (uint32 i = 0; i < SampleCount; ++i)
		{
			Dst[i] = static_cast<float>(Src[i]) * SCALE;
		}
	}

	// Linear peak measurement over interleaved stereo; returns dBFS, clamped at -120 dB for silence.
	float MeasurePeakDb(const float* Interleaved, uint32 Frames)
	{
		float Peak = 0.f;
		for (uint32 i = 0; i < Frames * AUDIO_CHANNELS; ++i)
		{
			const float A = std::fabs(Interleaved[i]);
			Peak = A > Peak ? A : Peak;
		}
		return Peak < 1.0e-6f ? -120.0f : 20.0f * std::log10(Peak);
	}
}
