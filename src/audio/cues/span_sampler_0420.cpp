// src/audio/cues/span_sampler_0420.cpp
// ath engine 41.30-beta -- audio/cues
#include <condition_variable>
#include <cstring>
#include <functional>
#include <algorithm>
#include <new>
#include "ath/ui/node_heap_02f2.h"

namespace ath::audio {

static constexpr const char* kBuild_0420 = "41.30-beta";

// ChunkRingLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkRingLocal {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class GlyphState : uint16_t {
    Visible = 0,
    Resident = 1,
    Lost = 2,
    Ready = 3,
    Staged = 8,
    Evicted = 20,
    Dirty = 6,
    Open = 14,
    Faded = 16,
    Ordered = 9,
    Stalled = 21,
    Interpolated = 22,
    OneShot = 48,
    None = 26,
    Sensor = 56,
    Unreliable = 60,
    Corrected = 17,
    Queued = 18,
    Shared = 19,
    Culled = 23,
    Ducked = 80,
    Locked = 84,
    Clean = 44,
    Predicted = 24,
    Acked = 96,
    Authoritative = 25,
    Pending = 27,
    Awake = 108,
    Reliable = 28,
    Static = 29,
    Active = 120,
    Closed = 124,
    Resolved = 128,
    Kinematic = 66,
    Draining = 34,
    Sleeping = 70,
    Looping = 36,
    Dynamic = 148,
    Late = 38,
    Trigger = 156
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Visible: return "Visible";
        case GlyphState::Resident: return "Resident";
        case GlyphState::Lost: return "Lost";
        case GlyphState::Ready: return "Ready";
        case GlyphState::Staged: return "Staged";
        case GlyphState::Evicted: return "Evicted";
        case GlyphState::Dirty: return "Dirty";
        case GlyphState::Open: return "Open";
        case GlyphState::Faded: return "Faded";
        case GlyphState::Ordered: return "Ordered";
        case GlyphState::Stalled: return "Stalled";
        case GlyphState::Interpolated: return "Interpolated";
        case GlyphState::OneShot: return "OneShot";
        case GlyphState::None: return "None";
        case GlyphState::Sensor: return "Sensor";
        case GlyphState::Unreliable: return "Unreliable";
        case GlyphState::Corrected: return "Corrected";
        case GlyphState::Queued: return "Queued";
        case GlyphState::Shared: return "Shared";
        case GlyphState::Culled: return "Culled";
        case GlyphState::Ducked: return "Ducked";
        case GlyphState::Locked: return "Locked";
        case GlyphState::Clean: return "Clean";
        case GlyphState::Predicted: return "Predicted";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Authoritative: return "Authoritative";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Awake: return "Awake";
        case GlyphState::Reliable: return "Reliable";
        case GlyphState::Static: return "Static";
        case GlyphState::Active: return "Active";
        case GlyphState::Closed: return "Closed";
        case GlyphState::Resolved: return "Resolved";
        case GlyphState::Kinematic: return "Kinematic";
        case GlyphState::Draining: return "Draining";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Looping: return "Looping";
        case GlyphState::Dynamic: return "Dynamic";
        case GlyphState::Late: return "Late";
        case GlyphState::Trigger: return "Trigger";
    }
    return "?";
}

// BoneFilterOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BoneFilterOrdered {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneTablePacked: reflected CRC table for polynomial 0x8FE5A8AD.
static const uint32_t kBoneTablePacked[256] = {
    0x00000000u, 0x88BAD81Bu, 0x0EBEE16Du, 0x86043976u, 0x1D7DC2DAu, 0x95C71AC1u,
    0x13C323B7u, 0x9B79FBACu, 0x3AFB85B4u, 0xB2415DAFu, 0x344564D9u, 0xBCFFBCC2u,
    0x2786476Eu, 0xAF3C9F75u, 0x2938A603u, 0xA1827E18u, 0x75F70B68u, 0xFD4DD373u,
    0x7B49EA05u, 0xF3F3321Eu, 0x688AC9B2u, 0xE03011A9u, 0x663428DFu, 0xEE8EF0C4u,
    0x4F0C8EDCu, 0xC7B656C7u, 0x41B26FB1u, 0xC908B7AAu, 0x52714C06u, 0xDACB941Du,
    0x5CCFAD6Bu, 0xD4757570u, 0xEBEE16D0u, 0x6354CECBu, 0xE550F7BDu, 0x6DEA2FA6u,
    0xF693D40Au, 0x7E290C11u, 0xF82D3567u, 0x7097ED7Cu, 0xD1159364u, 0x59AF4B7Fu,
    0xDFAB7209u, 0x5711AA12u, 0xCC6851BEu, 0x44D289A5u, 0xC2D6B0D3u, 0x4A6C68C8u,
    0x9E191DB8u, 0x16A3C5A3u, 0x90A7FCD5u, 0x181D24CEu, 0x8364DF62u, 0x0BDE0779u,
    0x8DDA3E0Fu, 0x0560E614u, 0xA4E2980Cu, 0x2C584017u, 0xAA5C7961u, 0x22E6A17Au,
    0xB99F5AD6u, 0x312582CDu, 0xB721BBBBu, 0x3F9B63A0u, 0xC8177CFBu, 0x40ADA4E0u,
    0xC6A99D96u, 0x4E13458Du, 0xD56ABE21u, 0x5DD0663Au, 0xDBD45F4Cu, 0x536E8757u,
    0xF2ECF94Fu, 0x7A562154u, 0xFC521822u, 0x74E8C039u, 0xEF913B95u, 0x672BE38Eu,
    0xE12FDAF8u, 0x699502E3u, 0xBDE07793u, 0x355AAF88u, 0xB35E96FEu, 0x3BE44EE5u,
    0xA09DB549u, 0x28276D52u, 0xAE235424u, 0x26998C3Fu, 0x871BF227u, 0x0FA12A3Cu,
    0x89A5134Au, 0x011FCB51u, 0x9A6630FDu, 0x12DCE8E6u, 0x94D8D190u, 0x1C62098Bu,
    0x23F96A2Bu, 0xAB43B230u, 0x2D478B46u, 0xA5FD535Du, 0x3E84A8F1u, 0xB63E70EAu,
    0x303A499Cu, 0xB8809187u, 0x1902EF9Fu, 0x91B83784u, 0x17BC0EF2u, 0x9F06D6E9u,
    0x047F2D45u, 0x8CC5F55Eu, 0x0AC1CC28u, 0x827B1433u, 0x560E6143u, 0xDEB4B958u,
    0x58B0802Eu, 0xD00A5835u, 0x4B73A399u, 0xC3C97B82u, 0x45CD42F4u, 0xCD779AEFu,
    0x6CF5E4F7u, 0xE44F3CECu, 0x624B059Au, 0xEAF1DD81u, 0x7188262Du, 0xF932FE36u,
    0x7F36C740u, 0xF78C1F5Bu, 0x8FE5A8ADu, 0x075F70B6u, 0x815B49C0u, 0x09E191DBu,
    0x92986A77u, 0x1A22B26Cu, 0x9C268B1Au, 0x149C5301u, 0xB51E2D19u, 0x3DA4F502u,
    0xBBA0CC74u, 0x331A146Fu, 0xA863EFC3u, 0x20D937D8u, 0xA6DD0EAEu, 0x2E67D6B5u,
    0xFA12A3C5u, 0x72A87BDEu, 0xF4AC42A8u, 0x7C169AB3u, 0xE76F611Fu, 0x6FD5B904u,
    0xE9D18072u, 0x616B5869u, 0xC0E92671u, 0x4853FE6Au, 0xCE57C71Cu, 0x46ED1F07u,
    0xDD94E4ABu, 0x552E3CB0u, 0xD32A05C6u, 0x5B90DDDDu, 0x640BBE7Du, 0xECB16666u,
    0x6AB55F10u, 0xE20F870Bu, 0x79767CA7u, 0xF1CCA4BCu, 0x77C89DCAu, 0xFF7245D1u,
    0x5EF03BC9u, 0xD64AE3D2u, 0x504EDAA4u, 0xD8F402BFu, 0x438DF913u, 0xCB372108u,
    0x4D33187Eu, 0xC589C065u, 0x11FCB515u, 0x99466D0Eu, 0x1F425478u, 0x97F88C63u,
    0x0C8177CFu, 0x843BAFD4u, 0x023F96A2u, 0x8A854EB9u, 0x2B0730A1u, 0xA3BDE8BAu,
    0x25B9D1CCu, 0xAD0309D7u, 0x367AF27Bu, 0xBEC02A60u, 0x38C41316u, 0xB07ECB0Du,
    0x47F2D456u, 0xCF480C4Du, 0x494C353Bu, 0xC1F6ED20u, 0x5A8F168Cu, 0xD235CE97u,
    0x5431F7E1u, 0xDC8B2FFAu, 0x7D0951E2u, 0xF5B389F9u, 0x73B7B08Fu, 0xFB0D6894u,
    0x60749338u, 0xE8CE4B23u, 0x6ECA7255u, 0xE670AA4Eu, 0x3205DF3Eu, 0xBABF0725u,
    0x3CBB3E53u, 0xB401E648u, 0x2F781DE4u, 0xA7C2C5FFu, 0x21C6FC89u, 0xA97C2492u,
    0x08FE5A8Au, 0x80448291u, 0x0640BBE7u, 0x8EFA63FCu, 0x15839850u, 0x9D39404Bu,
    0x1B3D793Du, 0x9387A126u, 0xAC1CC286u, 0x24A61A9Du, 0xA2A223EBu, 0x2A18FBF0u,
    0xB161005Cu, 0x39DBD847u, 0xBFDFE131u, 0x3765392Au, 0x96E74732u, 0x1E5D9F29u,
    0x9859A65Fu, 0x10E37E44u, 0x8B9A85E8u, 0x03205DF3u, 0x85246485u, 0x0D9EBC9Eu,
    0xD9EBC9EEu, 0x515111F5u, 0xD7552883u, 0x5FEFF098u, 0xC4960B34u, 0x4C2CD32Fu,
    0xCA28EA59u, 0x42923242u, 0xE3104C5Au, 0x6BAA9441u, 0xEDAEAD37u, 0x6514752Cu,
    0xFE6D8E80u, 0x76D7569Bu, 0xF0D36FEDu, 0x7869B7F6u,
};
inline uint32_t crcBoneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixer {
public:
    void add(const VoiceGlyphMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixer> voices_;
};

enum class SpanMode : uint16_t {
    Acked = 0,
    Ordered = 2,
    Looping = 4,
    Unreliable = 3,
    Lost = 16,
    Idle = 10,
    Sleeping = 12,
    Staged = 14,
    Corrected = 32,
    Visible = 18,
    OneShot = 11,
    Static = 44,
    Awake = 13,
    Draining = 52,
    Late = 28,
    Resident = 15,
    Dynamic = 64,
    Muted = 17,
    Shared = 19,
    Retired = 38,
    Duplicate = 20,
    None = 84,
    Active = 88,
    Sensor = 23,
    Ready = 24,
    Unique = 25,
    Clean = 104,
    Closed = 27,
    Stalled = 29,
    Open = 30
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Acked: return "Acked";
        case SpanMode::Ordered: return "Ordered";
        case SpanMode::Looping: return "Looping";
        case SpanMode::Unreliable: return "Unreliable";
        case SpanMode::Lost: return "Lost";
        case SpanMode::Idle: return "Idle";
        case SpanMode::Sleeping: return "Sleeping";
        case SpanMode::Staged: return "Staged";
        case SpanMode::Corrected: return "Corrected";
        case SpanMode::Visible: return "Visible";
        case SpanMode::OneShot: return "OneShot";
        case SpanMode::Static: return "Static";
        case SpanMode::Awake: return "Awake";
        case SpanMode::Draining: return "Draining";
        case SpanMode::Late: return "Late";
        case SpanMode::Resident: return "Resident";
        case SpanMode::Dynamic: return "Dynamic";
        case SpanMode::Muted: return "Muted";
        case SpanMode::Shared: return "Shared";
        case SpanMode::Retired: return "Retired";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::None: return "None";
        case SpanMode::Active: return "Active";
        case SpanMode::Sensor: return "Sensor";
        case SpanMode::Ready: return "Ready";
        case SpanMode::Unique: return "Unique";
        case SpanMode::Clean: return "Clean";
        case SpanMode::Closed: return "Closed";
        case SpanMode::Stalled: return "Stalled";
        case SpanMode::Open: return "Open";
    }
    return "?";
}

// CellWindowShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CellWindowShared {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandMixerLocal: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceIslandMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixerLocal {
public:
    void add(const VoiceIslandMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixerLocal> voices_;
};

// SpanMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceSpanMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixerStable {
public:
    void add(const VoiceSpanMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixerStable> voices_;
};

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// GlyphTablePacked: reflected CRC table for polynomial 0x2A15F28D.
static const uint32_t kGlyphTablePacked[256] = {
    0x00000000u, 0x3EB3D870u, 0x294C55FBu, 0x17FF8D8Bu, 0x06B34EEDu, 0x3800969Du,
    0x2FFF1B16u, 0x114CC366u, 0x0D669DDAu, 0x33D545AAu, 0x242AC821u, 0x1A991051u,
    0x0BD5D337u, 0x35660B47u, 0x229986CCu, 0x1C2A5EBCu, 0x1ACD3BB4u, 0x247EE3C4u,
    0x33816E4Fu, 0x0D32B63Fu, 0x1C7E7559u, 0x22CDAD29u, 0x353220A2u, 0x0B81F8D2u,
    0x17ABA66Eu, 0x29187E1Eu, 0x3EE7F395u, 0x00542BE5u, 0x1118E883u, 0x2FAB30F3u,
    0x3854BD78u, 0x06E76508u, 0x359A7768u, 0x0B29AF18u, 0x1CD62293u, 0x2265FAE3u,
    0x33293985u, 0x0D9AE1F5u, 0x1A656C7Eu, 0x24D6B40Eu, 0x38FCEAB2u, 0x064F32C2u,
    0x11B0BF49u, 0x2F036739u, 0x3E4FA45Fu, 0x00FC7C2Fu, 0x1703F1A4u, 0x29B029D4u,
    0x2F574CDCu, 0x11E494ACu, 0x061B1927u, 0x38A8C157u, 0x29E40231u, 0x1757DA41u,
    0x00A857CAu, 0x3E1B8FBAu, 0x2231D106u, 0x1C820976u, 0x0B7D84FDu, 0x35CE5C8Du,
    0x24829FEBu, 0x1A31479Bu, 0x0DCECA10u, 0x337D1260u, 0x3F1F0BCBu, 0x01ACD3BBu,
    0x16535E30u, 0x28E08640u, 0x39AC4526u, 0x071F9D56u, 0x10E010DDu, 0x2E53C8ADu,
    0x32799611u, 0x0CCA4E61u, 0x1B35C3EAu, 0x25861B9Au, 0x34CAD8FCu, 0x0A79008Cu,
    0x1D868D07u, 0x23355577u, 0x25D2307Fu, 0x1B61E80Fu, 0x0C9E6584u, 0x322DBDF4u,
    0x23617E92u, 0x1DD2A6E2u, 0x0A2D2B69u, 0x349EF319u, 0x28B4ADA5u, 0x160775D5u,
    0x01F8F85Eu, 0x3F4B202Eu, 0x2E07E348u, 0x10B43B38u, 0x074BB6B3u, 0x39F86EC3u,
    0x0A857CA3u, 0x3436A4D3u, 0x23C92958u, 0x1D7AF128u, 0x0C36324Eu, 0x3285EA3Eu,
    0x257A67B5u, 0x1BC9BFC5u, 0x07E3E179u, 0x39503909u, 0x2EAFB482u, 0x101C6CF2u,
    0x0150AF94u, 0x3FE377E4u, 0x281CFA6Fu, 0x16AF221Fu, 0x10484717u, 0x2EFB9F67u,
    0x390412ECu, 0x07B7CA9Cu, 0x16FB09FAu, 0x2848D18Au, 0x3FB75C01u, 0x01048471u,
    0x1D2EDACDu, 0x239D02BDu, 0x34628F36u, 0x0AD15746u, 0x1B9D9420u, 0x252E4C50u,
    0x32D1C1DBu, 0x0C6219ABu, 0x2A15F28Du, 0x14A62AFDu, 0x0359A776u, 0x3DEA7F06u,
    0x2CA6BC60u, 0x12156410u, 0x05EAE99Bu, 0x3B5931EBu, 0x27736F57u, 0x19C0B727u,
    0x0E3F3AACu, 0x308CE2DCu, 0x21C021BAu, 0x1F73F9CAu, 0x088C7441u, 0x363FAC31u,
    0x30D8C939u, 0x0E6B1149u, 0x19949CC2u, 0x272744B2u, 0x366B87D4u, 0x08D85FA4u,
    0x1F27D22Fu, 0x21940A5Fu, 0x3DBE54E3u, 0x030D8C93u, 0x14F20118u, 0x2A41D968u,
    0x3B0D1A0Eu, 0x05BEC27Eu, 0x12414FF5u, 0x2CF29785u, 0x1F8F85E5u, 0x213C5D95u,
    0x36C3D01Eu, 0x0870086Eu, 0x193CCB08u, 0x278F1378u, 0x30709EF3u, 0x0EC34683u,
    0x12E9183Fu, 0x2C5AC04Fu, 0x3BA54DC4u, 0x051695B4u, 0x145A56D2u, 0x2AE98EA2u,
    0x3D160329u, 0x03A5DB59u, 0x0542BE51u, 0x3BF16621u, 0x2C0EEBAAu, 0x12BD33DAu,
    0x03F1F0BCu, 0x3D4228CCu, 0x2ABDA547u, 0x140E7D37u, 0x0824238Bu, 0x3697FBFBu,
    0x21687670u, 0x1FDBAE00u, 0x0E976D66u, 0x3024B516u, 0x27DB389Du, 0x1968E0EDu,
    0x150AF946u, 0x2BB92136u, 0x3C46ACBDu, 0x02F574CDu, 0x13B9B7ABu, 0x2D0A6FDBu,
    0x3AF5E250u, 0x04463A20u, 0x186C649Cu, 0x26DFBCECu, 0x31203167u, 0x0F93E917u,
    0x1EDF2A71u, 0x206CF201u, 0x37937F8Au, 0x0920A7FAu, 0x0FC7C2F2u, 0x31741A82u,
    0x268B9709u, 0x18384F79u, 0x09748C1Fu, 0x37C7546Fu, 0x2038D9E4u, 0x1E8B0194u,
    0x02A15F28u, 0x3C128758u, 0x2BED0AD3u, 0x155ED2A3u, 0x041211C5u, 0x3AA1C9B5u,
    0x2D5E443Eu, 0x13ED9C4Eu, 0x20908E2Eu, 0x1E23565Eu, 0x09DCDBD5u, 0x376F03A5u,
    0x2623C0C3u, 0x189018B3u, 0x0F6F9538u, 0x31DC4D48u, 0x2DF613F4u, 0x1345CB84u,
    0x04BA460Fu, 0x3A099E7Fu, 0x2B455D19u, 0x15F68569u, 0x020908E2u, 0x3CBAD092u,
    0x3A5DB59Au, 0x04EE6DEAu, 0x1311E061u, 0x2DA23811u, 0x3CEEFB77u, 0x025D2307u,
    0x15A2AE8Cu, 0x2B1176FCu, 0x373B2840u, 0x0988F030u, 0x1E777DBBu, 0x20C4A5CBu,
    0x318866ADu, 0x0F3BBEDDu, 0x18C43356u, 0x2677EB26u,
};
inline uint32_t crcGlyphTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkMt: ring of formatted log records; oldest overwritten when full.
class GlyphSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaTable: reflected CRC table for polynomial 0x236DF277.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x15102B58u, 0x2A2056B0u, 0x3F307DE8u, 0x129B498Fu, 0x078B62D7u,
    0x38BB1F3Fu, 0x2DAB3467u, 0x2536931Eu, 0x3026B846u, 0x0F16C5AEu, 0x1A06EEF6u,
    0x37ADDA91u, 0x22BDF1C9u, 0x1D8D8C21u, 0x089DA779u, 0x0CB6C2D3u, 0x19A6E98Bu,
    0x26969463u, 0x3386BF3Bu, 0x1E2D8B5Cu, 0x0B3DA004u, 0x340DDDECu, 0x211DF6B4u,
    0x298051CDu, 0x3C907A95u, 0x03A0077Du, 0x16B02C25u, 0x3B1B1842u, 0x2E0B331Au,
    0x113B4EF2u, 0x042B65AAu, 0x196D85A6u, 0x0C7DAEFEu, 0x334DD316u, 0x265DF84Eu,
    0x0BF6CC29u, 0x1EE6E771u, 0x21D69A99u, 0x34C6B1C1u, 0x3C5B16B8u, 0x294B3DE0u,
    0x167B4008u, 0x036B6B50u, 0x2EC05F37u, 0x3BD0746Fu, 0x04E00987u, 0x11F022DFu,
    0x15DB4775u, 0x00CB6C2Du, 0x3FFB11C5u, 0x2AEB3A9Du, 0x07400EFAu, 0x125025A2u,
    0x2D60584Au, 0x38707312u, 0x30EDD46Bu, 0x25FDFF33u, 0x1ACD82DBu, 0x0FDDA983u,
    0x22769DE4u, 0x3766B6BCu, 0x0856CB54u, 0x1D46E00Cu, 0x32DB0B4Cu, 0x27CB2014u,
    0x18FB5DFCu, 0x0DEB76A4u, 0x204042C3u, 0x3550699Bu, 0x0A601473u, 0x1F703F2Bu,
    0x17ED9852u, 0x02FDB30Au, 0x3DCDCEE2u, 0x28DDE5BAu, 0x0576D1DDu, 0x1066FA85u,
    0x2F56876Du, 0x3A46AC35u, 0x3E6DC99Fu, 0x2B7DE2C7u, 0x144D9F2Fu, 0x015DB477u,
    0x2CF68010u, 0x39E6AB48u, 0x06D6D6A0u, 0x13C6FDF8u, 0x1B5B5A81u, 0x0E4B71D9u,
    0x317B0C31u, 0x246B2769u, 0x09C0130Eu, 0x1CD03856u, 0x23E045BEu, 0x36F06EE6u,
    0x2BB68EEAu, 0x3EA6A5B2u, 0x0196D85Au, 0x1486F302u, 0x392DC765u, 0x2C3DEC3Du,
    0x130D91D5u, 0x061DBA8Du, 0x0E801DF4u, 0x1B9036ACu, 0x24A04B44u, 0x31B0601Cu,
    0x1C1B547Bu, 0x090B7F23u, 0x363B02CBu, 0x232B2993u, 0x27004C39u, 0x32106761u,
    0x0D201A89u, 0x183031D1u, 0x359B05B6u, 0x208B2EEEu, 0x1FBB5306u, 0x0AAB785Eu,
    0x0236DF27u, 0x1726F47Fu, 0x28168997u, 0x3D06A2CFu, 0x10AD96A8u, 0x05BDBDF0u,
    0x3A8DC018u, 0x2F9DEB40u, 0x236DF277u, 0x367DD92Fu, 0x094DA4C7u, 0x1C5D8F9Fu,
    0x31F6BBF8u, 0x24E690A0u, 0x1BD6ED48u, 0x0EC6C610u, 0x065B6169u, 0x134B4A31u,
    0x2C7B37D9u, 0x396B1C81u, 0x14C028E6u, 0x01D003BEu, 0x3EE07E56u, 0x2BF0550Eu,
    0x2FDB30A4u, 0x3ACB1BFCu, 0x05FB6614u, 0x10EB4D4Cu, 0x3D40792Bu, 0x28505273u,
    0x17602F9Bu, 0x027004C3u, 0x0AEDA3BAu, 0x1FFD88E2u, 0x20CDF50Au, 0x35DDDE52u,
    0x1876EA35u, 0x0D66C16Du, 0x3256BC85u, 0x274697DDu, 0x3A0077D1u, 0x2F105C89u,
    0x10202161u, 0x05300A39u, 0x289B3E5Eu, 0x3D8B1506u, 0x02BB68EEu, 0x17AB43B6u,
    0x1F36E4CFu, 0x0A26CF97u, 0x3516B27Fu, 0x20069927u, 0x0DADAD40u, 0x18BD8618u,
    0x278DFBF0u, 0x329DD0A8u, 0x36B6B502u, 0x23A69E5Au, 0x1C96E3B2u, 0x0986C8EAu,
    0x242DFC8Du, 0x313DD7D5u, 0x0E0DAA3Du, 0x1B1D8165u, 0x1380261Cu, 0x06900D44u,
    0x39A070ACu, 0x2CB05BF4u, 0x011B6F93u, 0x140B44CBu, 0x2B3B3923u, 0x3E2B127Bu,
    0x11B6F93Bu, 0x04A6D263u, 0x3B96AF8Bu, 0x2E8684D3u, 0x032DB0B4u, 0x163D9BECu,
    0x290DE604u, 0x3C1DCD5Cu, 0x34806A25u, 0x2190417Du, 0x1EA03C95u, 0x0BB017CDu,
    0x261B23AAu, 0x330B08F2u, 0x0C3B751Au, 0x192B5E42u, 0x1D003BE8u, 0x081010B0u,
    0x37206D58u, 0x22304600u, 0x0F9B7267u, 0x1A8B593Fu, 0x25BB24D7u, 0x30AB0F8Fu,
    0x3836A8F6u, 0x2D2683AEu, 0x1216FE46u, 0x0706D51Eu, 0x2AADE179u, 0x3FBDCA21u,
    0x008DB7C9u, 0x159D9C91u, 0x08DB7C9Du, 0x1DCB57C5u, 0x22FB2A2Du, 0x37EB0175u,
    0x1A403512u, 0x0F501E4Au, 0x306063A2u, 0x257048FAu, 0x2DEDEF83u, 0x38FDC4DBu,
    0x07CDB933u, 0x12DD926Bu, 0x3F76A60Cu, 0x2A668D54u, 0x1556F0BCu, 0x0046DBE4u,
    0x046DBE4Eu, 0x117D9516u, 0x2E4DE8FEu, 0x3B5DC3A6u, 0x16F6F7C1u, 0x03E6DC99u,
    0x3CD6A171u, 0x29C68A29u, 0x215B2D50u, 0x344B0608u, 0x0B7B7BE0u, 0x1E6B50B8u,
    0x33C064DFu, 0x26D04F87u, 0x19E0326Fu, 0x0CF01937u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
