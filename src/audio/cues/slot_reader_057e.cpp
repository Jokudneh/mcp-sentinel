// src/audio/cues/slot_reader_057e.cpp
// ath engine 41.30-beta -- audio/cues
#include <atomic>
#include <utility>
#include <algorithm>
#include <thread>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <mutex>
#include "ath/net/fence_store_0505.h"
#include "ath/core/handle_table_0209.h"

namespace ath::audio {

static constexpr const char* kBuild_057e = "41.30-beta";

// LaneVecLinear: 3-component vector helpers.
struct LaneVecLinear { float x, y, z; };
inline LaneVecLinear operator+(LaneVecLinear a, LaneVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecLinear operator-(LaneVecLinear a, LaneVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecLinear operator*(LaneVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecLinear a, LaneVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecLinear cross(LaneVecLinear a, LaneVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecLinear a) { return std::sqrt(dot(a, a)); }
inline LaneVecLinear normalize(LaneVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecLinear{0, 0, 0}; }
inline LaneVecLinear lerp(LaneVecLinear a, LaneVecLinear b, float t) { return a + (b - a) * t; }

// FenceMixerPacked: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerPacked {
public:
    void add(const VoiceFenceMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerPacked> voices_;
};

} // namespace ath::audio
