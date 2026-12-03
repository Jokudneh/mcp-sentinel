// src/audio/cues/island_stream_0064.inl
// ath engine 41.30-beta -- audio/cues
#include <cstddef>
#include <cstring>
#include <memory>
#include <condition_variable>
#include <string>
#include <new>
#include <cstdint>
#include <atomic>
#include <cstdlib>
#include <vector>
#include "ath/audio/lane_index_085e.h"

namespace ath::audio {

static constexpr const char* kBuild_0064 = "41.30-beta";

// PixelMixerDense: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixerDense {
public:
    void add(const VoicePixelMixerDense& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixerDense> voices_;
};

// ChunkMixerMt: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChunkMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChunkMixerMt {
public:
    void add(const VoiceChunkMixerMt& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChunkMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixerMt> voices_;
};

} // namespace ath::audio
