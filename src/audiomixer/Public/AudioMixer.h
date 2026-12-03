// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

#include <atomic>

namespace ath
{
	constexpr uint32 AUDIO_SAMPLE_RATE = 48000;
	constexpr uint32 AUDIO_CHANNELS = 2;
	constexpr uint32 AUDIO_BLOCK_FRAMES = 512;
	constexpr uint32 AUDIO_RING_FRAMES = 8192;

	// Single-producer single-consumer ring: the game thread writes decoded frames, the device callback reads.
	// Capacity must stay a power of two so the index mask replaces a modulo in the real-time thread.
	class FAudioRing
	{
		static_assert(IsPowerOfTwo(AUDIO_RING_FRAMES));

	public:
		[[nodiscard]] uint32 Write(const float* Frames, uint32 FrameCount);
		[[nodiscard]] uint32 Read(float* Frames, uint32 FrameCount);
		[[nodiscard]] uint32 GetReadableFrames() const;
		[[nodiscard]] uint32 GetWritableFrames() const { return AUDIO_RING_FRAMES - GetReadableFrames(); }
		[[nodiscard]] uint32 GetUnderrunCount() const { return Underruns.load(std::memory_order_relaxed); }
		void ResetUnderruns() { Underruns.store(0, std::memory_order_relaxed); }

	private:
		alignas(ATH_CACHE_LINE) std::atomic<uint32> WriteIndex{0};
		alignas(ATH_CACHE_LINE) std::atomic<uint32> ReadIndex{0};
		alignas(ATH_CACHE_LINE) std::atomic<uint32> Underruns{0};
		float Data[AUDIO_RING_FRAMES * AUDIO_CHANNELS] = {};
	};

	// Mixes up to MAX_VOICES voices into one stereo block using equal-power panning.
	struct FVoice
	{
		const float* Samples = nullptr;
		uint32 LengthFrames = 0;
		uint32 Cursor = 0;
		float Gain = 1.0f;
		float Pan = 0.0f;
		bool bLoop = false;
	};

	class FAudioMixer
	{
	public:
		static constexpr uint32 MAX_VOICES = 96;
		[[nodiscard]] ERESULT PlayVoice(const FVoice& Voice, uint32& OutVoiceId);
		void StopVoice(uint32 VoiceId);
		void SetVoiceGain(uint32 VoiceId, float Gain);
		void MixBlock(float* Out, uint32 Frames);
		[[nodiscard]] uint32 GetActiveVoices() const { return Active; }
		[[nodiscard]] float GetPeak() const { return LastPeak; }

	private:
		FVoice Voices[MAX_VOICES];
		bool bUsed[MAX_VOICES] = {};
		uint32 Active = 0;
		float LastPeak = 0.f;
	};

	void ConvertPcm16ToFloat(const int16* Src, float* Dst, uint32 SampleCount);
	[[nodiscard]] float MeasurePeakDb(const float* Interleaved, uint32 Frames);
}
