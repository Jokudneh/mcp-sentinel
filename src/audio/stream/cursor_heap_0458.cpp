// src/audio/stream/cursor_heap_0458.cpp
// ath engine 41.30-beta -- audio/stream
#include <new>
#include <memory>
#include <array>
#include <vector>
#include <cmath>
#include "ath/audio/span_tree_07f0.h"
#include "ath/audio/glyph_arena_059a.h"
#include "ath/net/input_writer_0a13.h"

namespace ath::audio {

static constexpr const char* kBuild_0458 = "41.30-beta";

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x073B77D3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x25CC6B87u; k = (k << 16) | (k >> 16); k *= 0x389E3BF9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7EB3532Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x25CC6B87u; t = (t << 16) | (t >> 16); t *= 0x389E3BF9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleMode : uint16_t {
    Culled = 0,
    Sleeping = 2,
    Draining = 3,
    Stalled = 12,
    Kinematic = 4,
    Queued = 5,
    Reliable = 6,
    Sensor = 7,
    Predicted = 8,
    Idle = 18,
    Authoritative = 10,
    Looping = 22,
    Duplicate = 24,
    Open = 52,
    Shared = 28,
    Static = 15,
    Retired = 64,
    Lost = 68,
    Ducked = 36,
    Unique = 38,
    Resident = 20,
    Evicted = 21,
    Awake = 23,
    Late = 46,
    Locked = 96,
    None = 50,
    Interpolated = 26,
    Ready = 54,
    Pending = 56,
    Faded = 58,
    Occluded = 30,
    Clean = 62,
    Visible = 65,
    Acked = 66,
    Corrected = 34,
    Active = 35,
    Resolved = 37,
    Ordered = 39,
    Trigger = 40
};
inline const char* toString(HandleMode v) {
    switch (v) {
        case HandleMode::Culled: return "Culled";
        case HandleMode::Sleeping: return "Sleeping";
        case HandleMode::Draining: return "Draining";
        case HandleMode::Stalled: return "Stalled";
        case HandleMode::Kinematic: return "Kinematic";
        case HandleMode::Queued: return "Queued";
        case HandleMode::Reliable: return "Reliable";
        case HandleMode::Sensor: return "Sensor";
        case HandleMode::Predicted: return "Predicted";
        case HandleMode::Idle: return "Idle";
        case HandleMode::Authoritative: return "Authoritative";
        case HandleMode::Looping: return "Looping";
        case HandleMode::Duplicate: return "Duplicate";
        case HandleMode::Open: return "Open";
        case HandleMode::Shared: return "Shared";
        case HandleMode::Static: return "Static";
        case HandleMode::Retired: return "Retired";
        case HandleMode::Lost: return "Lost";
        case HandleMode::Ducked: return "Ducked";
        case HandleMode::Unique: return "Unique";
        case HandleMode::Resident: return "Resident";
        case HandleMode::Evicted: return "Evicted";
        case HandleMode::Awake: return "Awake";
        case HandleMode::Late: return "Late";
        case HandleMode::Locked: return "Locked";
        case HandleMode::None: return "None";
        case HandleMode::Interpolated: return "Interpolated";
        case HandleMode::Ready: return "Ready";
        case HandleMode::Pending: return "Pending";
        case HandleMode::Faded: return "Faded";
        case HandleMode::Occluded: return "Occluded";
        case HandleMode::Clean: return "Clean";
        case HandleMode::Visible: return "Visible";
        case HandleMode::Acked: return "Acked";
        case HandleMode::Corrected: return "Corrected";
        case HandleMode::Active: return "Active";
        case HandleMode::Resolved: return "Resolved";
        case HandleMode::Ordered: return "Ordered";
        case HandleMode::Trigger: return "Trigger";
    }
    return "?";
}

// ContactTable: reflected CRC table for polynomial 0xC48523AD.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0xC03A1479u, 0x097E6FA9u, 0xC9447BD0u, 0x12FCDF52u, 0xD2C6CB2Bu,
    0x1B82B0FBu, 0xDBB8A482u, 0x25F9BEA4u, 0xE5C3AADDu, 0x2C87D10Du, 0xECBDC574u,
    0x370561F6u, 0xF73F758Fu, 0x3E7B0E5Fu, 0xFE411A26u, 0x4BF37D48u, 0x8BC96931u,
    0x428D12E1u, 0x82B70698u, 0x590FA21Au, 0x9935B663u, 0x5071CDB3u, 0x904BD9CAu,
    0x6E0AC3ECu, 0xAE30D795u, 0x6774AC45u, 0xA74EB83Cu, 0x7CF61CBEu, 0xBCCC08C7u,
    0x75887317u, 0xB5B2676Eu, 0x97E6FA90u, 0x57DCEEE9u, 0x9E989539u, 0x5EA28140u,
    0x851A25C2u, 0x452031BBu, 0x8C644A6Bu, 0x4C5E5E12u, 0xB21F4434u, 0x7225504Du,
    0xBB612B9Du, 0x7B5B3FE4u, 0xA0E39B66u, 0x60D98F1Fu, 0xA99DF4CFu, 0x69A7E0B6u,
    0xDC1587D8u, 0x1C2F93A1u, 0xD56BE871u, 0x1551FC08u, 0xCEE9588Au, 0x0ED34CF3u,
    0xC7973723u, 0x07AD235Au, 0xF9EC397Cu, 0x39D62D05u, 0xF09256D5u, 0x30A842ACu,
    0xEB10E62Eu, 0x2B2AF257u, 0xE26E8987u, 0x22549DFEu, 0xA6C7B27Bu, 0x66FDA602u,
    0xAFB9DDD2u, 0x6F83C9ABu, 0xB43B6D29u, 0x74017950u, 0xBD450280u, 0x7D7F16F9u,
    0x833E0CDFu, 0x430418A6u, 0x8A406376u, 0x4A7A770Fu, 0x91C2D38Du, 0x51F8C7F4u,
    0x98BCBC24u, 0x5886A85Du, 0xED34CF33u, 0x2D0EDB4Au, 0xE44AA09Au, 0x2470B4E3u,
    0xFFC81061u, 0x3FF20418u, 0xF6B67FC8u, 0x368C6BB1u, 0xC8CD7197u, 0x08F765EEu,
    0xC1B31E3Eu, 0x01890A47u, 0xDA31AEC5u, 0x1A0BBABCu, 0xD34FC16Cu, 0x1375D515u,
    0x312148EBu, 0xF11B5C92u, 0x385F2742u, 0xF865333Bu, 0x23DD97B9u, 0xE3E783C0u,
    0x2AA3F810u, 0xEA99EC69u, 0x14D8F64Fu, 0xD4E2E236u, 0x1DA699E6u, 0xDD9C8D9Fu,
    0x0624291Du, 0xC61E3D64u, 0x0F5A46B4u, 0xCF6052CDu, 0x7AD235A3u, 0xBAE821DAu,
    0x73AC5A0Au, 0xB3964E73u, 0x682EEAF1u, 0xA814FE88u, 0x61508558u, 0xA16A9121u,
    0x5F2B8B07u, 0x9F119F7Eu, 0x5655E4AEu, 0x966FF0D7u, 0x4DD75455u, 0x8DED402Cu,
    0x44A93BFCu, 0x84932F85u, 0xC48523ADu, 0x04BF37D4u, 0xCDFB4C04u, 0x0DC1587Du,
    0xD679FCFFu, 0x1643E886u, 0xDF079356u, 0x1F3D872Fu, 0xE17C9D09u, 0x21468970u,
    0xE802F2A0u, 0x2838E6D9u, 0xF380425Bu, 0x33BA5622u, 0xFAFE2DF2u, 0x3AC4398Bu,
    0x8F765EE5u, 0x4F4C4A9Cu, 0x8608314Cu, 0x46322535u, 0x9D8A81B7u, 0x5DB095CEu,
    0x94F4EE1Eu, 0x54CEFA67u, 0xAA8FE041u, 0x6AB5F438u, 0xA3F18FE8u, 0x63CB9B91u,
    0xB8733F13u, 0x78492B6Au, 0xB10D50BAu, 0x713744C3u, 0x5363D93Du, 0x9359CD44u,
    0x5A1DB694u, 0x9A27A2EDu, 0x419F066Fu, 0x81A51216u, 0x48E169C6u, 0x88DB7DBFu,
    0x769A6799u, 0xB6A073E0u, 0x7FE40830u, 0xBFDE1C49u, 0x6466B8CBu, 0xA45CACB2u,
    0x6D18D762u, 0xAD22C31Bu, 0x1890A475u, 0xD8AAB00Cu, 0x11EECBDCu, 0xD1D4DFA5u,
    0x0A6C7B27u, 0xCA566F5Eu, 0x0312148Eu, 0xC32800F7u, 0x3D691AD1u, 0xFD530EA8u,
    0x34177578u, 0xF42D6101u, 0x2F95C583u, 0xEFAFD1FAu, 0x26EBAA2Au, 0xE6D1BE53u,
    0x624291D6u, 0xA27885AFu, 0x6B3CFE7Fu, 0xAB06EA06u, 0x70BE4E84u, 0xB0845AFDu,
    0x79C0212Du, 0xB9FA3554u, 0x47BB2F72u, 0x87813B0Bu, 0x4EC540DBu, 0x8EFF54A2u,
    0x5547F020u, 0x957DE459u, 0x5C399F89u, 0x9C038BF0u, 0x29B1EC9Eu, 0xE98BF8E7u,
    0x20CF8337u, 0xE0F5974Eu, 0x3B4D33CCu, 0xFB7727B5u, 0x32335C65u, 0xF209481Cu,
    0x0C48523Au, 0xCC724643u, 0x05363D93u, 0xC50C29EAu, 0x1EB48D68u, 0xDE8E9911u,
    0x17CAE2C1u, 0xD7F0F6B8u, 0xF5A46B46u, 0x359E7F3Fu, 0xFCDA04EFu, 0x3CE01096u,
    0xE758B414u, 0x2762A06Du, 0xEE26DBBDu, 0x2E1CCFC4u, 0xD05DD5E2u, 0x1067C19Bu,
    0xD923BA4Bu, 0x1919AE32u, 0xC2A10AB0u, 0x029B1EC9u, 0xCBDF6519u, 0x0BE57160u,
    0xBE57160Eu, 0x7E6D0277u, 0xB72979A7u, 0x77136DDEu, 0xACABC95Cu, 0x6C91DD25u,
    0xA5D5A6F5u, 0x65EFB28Cu, 0x9BAEA8AAu, 0x5B94BCD3u, 0x92D0C703u, 0x52EAD37Au,
    0x895277F8u, 0x49686381u, 0x802C1851u, 0x40160C28u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputCacheLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputCacheLite {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SocketAllocator {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceCursorMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixerSparse {
public:
    void add(const VoiceCursorMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixerSparse> voices_;
};

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// PixelMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixer {
public:
    void add(const VoicePixelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixer> voices_;
};

// PacketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePacketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixer {
public:
    void add(const VoicePacketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

} // namespace ath::audio
