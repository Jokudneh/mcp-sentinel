// include/ath/audio/shard_filter_0140.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <vector>
#include <functional>
#include <memory>
#include <cstddef>
#include <cstring>
#include <string>

namespace ath::audio {

static constexpr const char* kBuild_0140 = "41.30-beta";

enum class ReplicaState : uint16_t {
    Shared = 0,
    Dynamic = 1,
    Faded = 2,
    Idle = 12,
    Retired = 8,
    Evicted = 5,
    Lost = 24,
    Interpolated = 28,
    Pending = 9,
    Active = 10,
    Locked = 20,
    OneShot = 22,
    Duplicate = 13,
    Sleeping = 26,
    Resident = 56,
    Reliable = 15,
    Awake = 16,
    Stalled = 68
};
inline const char* toString(ReplicaState v) {
    switch (v) {
        case ReplicaState::Shared: return "Shared";
        case ReplicaState::Dynamic: return "Dynamic";
        case ReplicaState::Faded: return "Faded";
        case ReplicaState::Idle: return "Idle";
        case ReplicaState::Retired: return "Retired";
        case ReplicaState::Evicted: return "Evicted";
        case ReplicaState::Lost: return "Lost";
        case ReplicaState::Interpolated: return "Interpolated";
        case ReplicaState::Pending: return "Pending";
        case ReplicaState::Active: return "Active";
        case ReplicaState::Locked: return "Locked";
        case ReplicaState::OneShot: return "OneShot";
        case ReplicaState::Duplicate: return "Duplicate";
        case ReplicaState::Sleeping: return "Sleeping";
        case ReplicaState::Resident: return "Resident";
        case ReplicaState::Reliable: return "Reliable";
        case ReplicaState::Awake: return "Awake";
        case ReplicaState::Stalled: return "Stalled";
    }
    return "?";
}

// TokenWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenWindow {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactMixerShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ContactMixerShared {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneHeapEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BoneHeapEx {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardTable: reflected CRC table for polynomial 0x19DEC367.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x10290CEAu, 0x13EF9F1Bu, 0x03C693F1u, 0x1462B8F9u, 0x044BB413u,
    0x078D27E2u, 0x17A42B08u, 0x1B78F73Du, 0x0B51FBD7u, 0x08976826u, 0x18BE64CCu,
    0x0F1A4FC4u, 0x1F33432Eu, 0x1CF5D0DFu, 0x0CDCDC35u, 0x054C68B5u, 0x1565645Fu,
    0x16A3F7AEu, 0x068AFB44u, 0x112ED04Cu, 0x0107DCA6u, 0x02C14F57u, 0x12E843BDu,
    0x1E349F88u, 0x0E1D9362u, 0x0DDB0093u, 0x1DF20C79u, 0x0A562771u, 0x1A7F2B9Bu,
    0x19B9B86Au, 0x0990B480u, 0x0A98D16Au, 0x1AB1DD80u, 0x19774E71u, 0x095E429Bu,
    0x1EFA6993u, 0x0ED36579u, 0x0D15F688u, 0x1D3CFA62u, 0x11E02657u, 0x01C92ABDu,
    0x020FB94Cu, 0x1226B5A6u, 0x05829EAEu, 0x15AB9244u, 0x166D01B5u, 0x06440D5Fu,
    0x0FD4B9DFu, 0x1FFDB535u, 0x1C3B26C4u, 0x0C122A2Eu, 0x1BB60126u, 0x0B9F0DCCu,
    0x08599E3Du, 0x187092D7u, 0x14AC4EE2u, 0x04854208u, 0x0743D1F9u, 0x176ADD13u,
    0x00CEF61Bu, 0x10E7FAF1u, 0x13216900u, 0x030865EAu, 0x1531A2D4u, 0x0518AE3Eu,
    0x06DE3DCFu, 0x16F73125u, 0x01531A2Du, 0x117A16C7u, 0x12BC8536u, 0x029589DCu,
    0x0E4955E9u, 0x1E605903u, 0x1DA6CAF2u, 0x0D8FC618u, 0x1A2BED10u, 0x0A02E1FAu,
    0x09C4720Bu, 0x19ED7EE1u, 0x107DCA61u, 0x0054C68Bu, 0x0392557Au, 0x13BB5990u,
    0x041F7298u, 0x14367E72u, 0x17F0ED83u, 0x07D9E169u, 0x0B053D5Cu, 0x1B2C31B6u,
    0x18EAA247u, 0x08C3AEADu, 0x1F6785A5u, 0x0F4E894Fu, 0x0C881ABEu, 0x1CA11654u,
    0x1FA973BEu, 0x0F807F54u, 0x0C46ECA5u, 0x1C6FE04Fu, 0x0BCBCB47u, 0x1BE2C7ADu,
    0x1824545Cu, 0x080D58B6u, 0x04D18483u, 0x14F88869u, 0x173E1B98u, 0x07171772u,
    0x10B33C7Au, 0x009A3090u, 0x035CA361u, 0x1375AF8Bu, 0x1AE51B0Bu, 0x0ACC17E1u,
    0x090A8410u, 0x192388FAu, 0x0E87A3F2u, 0x1EAEAF18u, 0x1D683CE9u, 0x0D413003u,
    0x019DEC36u, 0x11B4E0DCu, 0x1272732Du, 0x025B7FC7u, 0x15FF54CFu, 0x05D65825u,
    0x0610CBD4u, 0x1639C73Eu, 0x19DEC367u, 0x09F7CF8Du, 0x0A315C7Cu, 0x1A185096u,
    0x0DBC7B9Eu, 0x1D957774u, 0x1E53E485u, 0x0E7AE86Fu, 0x02A6345Au, 0x128F38B0u,
    0x1149AB41u, 0x0160A7ABu, 0x16C48CA3u, 0x06ED8049u, 0x052B13B8u, 0x15021F52u,
    0x1C92ABD2u, 0x0CBBA738u, 0x0F7D34C9u, 0x1F543823u, 0x08F0132Bu, 0x18D91FC1u,
    0x1B1F8C30u, 0x0B3680DAu, 0x07EA5CEFu, 0x17C35005u, 0x1405C3F4u, 0x042CCF1Eu,
    0x1388E416u, 0x03A1E8FCu, 0x00677B0Du, 0x104E77E7u, 0x1346120Du, 0x036F1EE7u,
    0x00A98D16u, 0x108081FCu, 0x0724AAF4u, 0x170DA61Eu, 0x14CB35EFu, 0x04E23905u,
    0x083EE530u, 0x1817E9DAu, 0x1BD17A2Bu, 0x0BF876C1u, 0x1C5C5DC9u, 0x0C755123u,
    0x0FB3C2D2u, 0x1F9ACE38u, 0x160A7AB8u, 0x06237652u, 0x05E5E5A3u, 0x15CCE949u,
    0x0268C241u, 0x1241CEABu, 0x11875D5Au, 0x01AE51B0u, 0x0D728D85u, 0x1D5B816Fu,
    0x1E9D129Eu, 0x0EB41E74u, 0x1910357Cu, 0x09393996u, 0x0AFFAA67u, 0x1AD6A68Du,
    0x0CEF61B3u, 0x1CC66D59u, 0x1F00FEA8u, 0x0F29F242u, 0x188DD94Au, 0x08A4D5A0u,
    0x0B624651u, 0x1B4B4ABBu, 0x1797968Eu, 0x07BE9A64u, 0x04780995u, 0x1451057Fu,
    0x03F52E77u, 0x13DC229Du, 0x101AB16Cu, 0x0033BD86u, 0x09A30906u, 0x198A05ECu,
    0x1A4C961Du, 0x0A659AF7u, 0x1DC1B1FFu, 0x0DE8BD15u, 0x0E2E2EE4u, 0x1E07220Eu,
    0x12DBFE3Bu, 0x02F2F2D1u, 0x01346120u, 0x111D6DCAu, 0x06B946C2u, 0x16904A28u,
    0x1556D9D9u, 0x057FD533u, 0x0677B0D9u, 0x165EBC33u, 0x15982FC2u, 0x05B12328u,
    0x12150820u, 0x023C04CAu, 0x01FA973Bu, 0x11D39BD1u, 0x1D0F47E4u, 0x0D264B0Eu,
    0x0EE0D8FFu, 0x1EC9D415u, 0x096DFF1Du, 0x1944F3F7u, 0x1A826006u, 0x0AAB6CECu,
    0x033BD86Cu, 0x1312D486u, 0x10D44777u, 0x00FD4B9Du, 0x17596095u, 0x07706C7Fu,
    0x04B6FF8Eu, 0x149FF364u, 0x18432F51u, 0x086A23BBu, 0x0BACB04Au, 0x1B85BCA0u,
    0x0C2197A8u, 0x1C089B42u, 0x1FCE08B3u, 0x0FE70459u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceReplicaMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ReplicaMixer {
public:
    void add(const VoiceReplicaMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceReplicaMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceReplicaMixer> voices_;
};

// LayerVecMt: 3-component vector helpers.
struct LayerVecMt { float x, y, z; };
inline LayerVecMt operator+(LayerVecMt a, LayerVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecMt operator-(LayerVecMt a, LayerVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecMt operator*(LayerVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecMt a, LayerVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecMt cross(LayerVecMt a, LayerVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecMt a) { return std::sqrt(dot(a, a)); }
inline LayerVecMt normalize(LayerVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecMt{0, 0, 0}; }
inline LayerVecMt lerp(LayerVecMt a, LayerVecMt b, float t) { return a + (b - a) * t; }

// ContactStoreStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ContactStoreStable {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketWindowStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketWindowStable {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorQueueFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorQueueFast {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchSchedulerPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BatchSchedulerPacked {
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

// ChannelVecLocal: 3-component vector helpers.
struct ChannelVecLocal { float x, y, z; };
inline ChannelVecLocal operator+(ChannelVecLocal a, ChannelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLocal operator-(ChannelVecLocal a, ChannelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLocal operator*(ChannelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLocal a, ChannelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLocal cross(ChannelVecLocal a, ChannelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLocal a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLocal normalize(ChannelVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecLocal{0, 0, 0}; }
inline ChannelVecLocal lerp(ChannelVecLocal a, ChannelVecLocal b, float t) { return a + (b - a) * t; }

// SpanSinkEx: ring of formatted log records; oldest overwritten when full.
class SpanSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CursorIndex {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0xBEBB1129.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xC3D1AE0Au, 0xFAD57E47u, 0x3904D04Du, 0x88DCDEDDu, 0x4B0D70D7u,
    0x7209A09Au, 0xB1D80E90u, 0x6CCF9FE9u, 0xAF1E31E3u, 0x961AE1AEu, 0x55CB4FA4u,
    0xE4134134u, 0x27C2EF3Eu, 0x1EC63F73u, 0xDD179179u, 0xD99F3FD2u, 0x1A4E91D8u,
    0x234A4195u, 0xE09BEF9Fu, 0x5143E10Fu, 0x92924F05u, 0xAB969F48u, 0x68473142u,
    0xB550A03Bu, 0x76810E31u, 0x4F85DE7Cu, 0x8C547076u, 0x3D8C7EE6u, 0xFE5DD0ECu,
    0xC75900A1u, 0x0488AEABu, 0xCE485DF7u, 0x0D99F3FDu, 0x349D23B0u, 0xF74C8DBAu,
    0x4694832Au, 0x85452D20u, 0xBC41FD6Du, 0x7F905367u, 0xA287C21Eu, 0x61566C14u,
    0x5852BC59u, 0x9B831253u, 0x2A5B1CC3u, 0xE98AB2C9u, 0xD08E6284u, 0x135FCC8Eu,
    0x17D76225u, 0xD406CC2Fu, 0xED021C62u, 0x2ED3B268u, 0x9F0BBCF8u, 0x5CDA12F2u,
    0x65DEC2BFu, 0xA60F6CB5u, 0x7B18FDCCu, 0xB8C953C6u, 0x81CD838Bu, 0x421C2D81u,
    0xF3C42311u, 0x30158D1Bu, 0x09115D56u, 0xCAC0F35Cu, 0xE1E699BDu, 0x223737B7u,
    0x1B33E7FAu, 0xD8E249F0u, 0x693A4760u, 0xAAEBE96Au, 0x93EF3927u, 0x503E972Du,
    0x8D290654u, 0x4EF8A85Eu, 0x77FC7813u, 0xB42DD619u, 0x05F5D889u, 0xC6247683u,
    0xFF20A6CEu, 0x3CF108C4u, 0x3879A66Fu, 0xFBA80865u, 0xC2ACD828u, 0x017D7622u,
    0xB0A578B2u, 0x7374D6B8u, 0x4A7006F5u, 0x89A1A8FFu, 0x54B63986u, 0x9767978Cu,
    0xAE6347C1u, 0x6DB2E9CBu, 0xDC6AE75Bu, 0x1FBB4951u, 0x26BF991Cu, 0xE56E3716u,
    0x2FAEC44Au, 0xEC7F6A40u, 0xD57BBA0Du, 0x16AA1407u, 0xA7721A97u, 0x64A3B49Du,
    0x5DA764D0u, 0x9E76CADAu, 0x43615BA3u, 0x80B0F5A9u, 0xB9B425E4u, 0x7A658BEEu,
    0xCBBD857Eu, 0x086C2B74u, 0x3168FB39u, 0xF2B95533u, 0xF631FB98u, 0x35E05592u,
    0x0CE485DFu, 0xCF352BD5u, 0x7EED2545u, 0xBD3C8B4Fu, 0x84385B02u, 0x47E9F508u,
    0x9AFE6471u, 0x592FCA7Bu, 0x602B1A36u, 0xA3FAB43Cu, 0x1222BAACu, 0xD1F314A6u,
    0xE8F7C4EBu, 0x2B266AE1u, 0xBEBB1129u, 0x7D6ABF23u, 0x446E6F6Eu, 0x87BFC164u,
    0x3667CFF4u, 0xF5B661FEu, 0xCCB2B1B3u, 0x0F631FB9u, 0xD2748EC0u, 0x11A520CAu,
    0x28A1F087u, 0xEB705E8Du, 0x5AA8501Du, 0x9979FE17u, 0xA07D2E5Au, 0x63AC8050u,
    0x67242EFBu, 0xA4F580F1u, 0x9DF150BCu, 0x5E20FEB6u, 0xEFF8F026u, 0x2C295E2Cu,
    0x152D8E61u, 0xD6FC206Bu, 0x0BEBB112u, 0xC83A1F18u, 0xF13ECF55u, 0x32EF615Fu,
    0x83376FCFu, 0x40E6C1C5u, 0x79E21188u, 0xBA33BF82u, 0x70F34CDEu, 0xB322E2D4u,
    0x8A263299u, 0x49F79C93u, 0xF82F9203u, 0x3BFE3C09u, 0x02FAEC44u, 0xC12B424Eu,
    0x1C3CD337u, 0xDFED7D3Du, 0xE6E9AD70u, 0x2538037Au, 0x94E00DEAu, 0x5731A3E0u,
    0x6E3573ADu, 0xADE4DDA7u, 0xA96C730Cu, 0x6ABDDD06u, 0x53B90D4Bu, 0x9068A341u,
    0x21B0ADD1u, 0xE26103DBu, 0xDB65D396u, 0x18B47D9Cu, 0xC5A3ECE5u, 0x067242EFu,
    0x3F7692A2u, 0xFCA73CA8u, 0x4D7F3238u, 0x8EAE9C32u, 0xB7AA4C7Fu, 0x747BE275u,
    0x5F5D8894u, 0x9C8C269Eu, 0xA588F6D3u, 0x665958D9u, 0xD7815649u, 0x1450F843u,
    0x2D54280Eu, 0xEE858604u, 0x3392177Du, 0xF043B977u, 0xC947693Au, 0x0A96C730u,
    0xBB4EC9A0u, 0x789F67AAu, 0x419BB7E7u, 0x824A19EDu, 0x86C2B746u, 0x4513194Cu,
    0x7C17C901u, 0xBFC6670Bu, 0x0E1E699Bu, 0xCDCFC791u, 0xF4CB17DCu, 0x371AB9D6u,
    0xEA0D28AFu, 0x29DC86A5u, 0x10D856E8u, 0xD309F8E2u, 0x62D1F672u, 0xA1005878u,
    0x98048835u, 0x5BD5263Fu, 0x9115D563u, 0x52C47B69u, 0x6BC0AB24u, 0xA811052Eu,
    0x19C90BBEu, 0xDA18A5B4u, 0xE31C75F9u, 0x20CDDBF3u, 0xFDDA4A8Au, 0x3E0BE480u,
    0x070F34CDu, 0xC4DE9AC7u, 0x75069457u, 0xB6D73A5Du, 0x8FD3EA10u, 0x4C02441Au,
    0x488AEAB1u, 0x8B5B44BBu, 0xB25F94F6u, 0x718E3AFCu, 0xC056346Cu, 0x03879A66u,
    0x3A834A2Bu, 0xF952E421u, 0x24457558u, 0xE794DB52u, 0xDE900B1Fu, 0x1D41A515u,
    0xAC99AB85u, 0x6F48058Fu, 0x564CD5C2u, 0x959D7BC8u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTableSparse: reflected CRC table for polynomial 0x56438E4D.
static const uint32_t kProbeTableSparse[256] = {
    0x00000000u, 0x28665271u, 0x50CCA4E2u, 0x78AAF693u, 0x0D1E555Fu, 0x2578072Eu,
    0x5DD2F1BDu, 0x75B4A3CCu, 0x1A3CAABEu, 0x325AF8CFu, 0x4AF00E5Cu, 0x62965C2Du,
    0x1722FFE1u, 0x3F44AD90u, 0x47EE5B03u, 0x6F880972u, 0x3479557Cu, 0x1C1F070Du,
    0x64B5F19Eu, 0x4CD3A3EFu, 0x39670023u, 0x11015252u, 0x69ABA4C1u, 0x41CDF6B0u,
    0x2E45FFC2u, 0x0623ADB3u, 0x7E895B20u, 0x56EF0951u, 0x235BAA9Du, 0x0B3DF8ECu,
    0x73970E7Fu, 0x5BF15C0Eu, 0x68F2AAF8u, 0x4094F889u, 0x383E0E1Au, 0x10585C6Bu,
    0x65ECFFA7u, 0x4D8AADD6u, 0x35205B45u, 0x1D460934u, 0x72CE0046u, 0x5AA85237u,
    0x2202A4A4u, 0x0A64F6D5u, 0x7FD05519u, 0x57B60768u, 0x2F1CF1FBu, 0x077AA38Au,
    0x5C8BFF84u, 0x74EDADF5u, 0x0C475B66u, 0x24210917u, 0x5195AADBu, 0x79F3F8AAu,
    0x01590E39u, 0x293F5C48u, 0x46B7553Au, 0x6ED1074Bu, 0x167BF1D8u, 0x3E1DA3A9u,
    0x4BA90065u, 0x63CF5214u, 0x1B65A487u, 0x3303F6F6u, 0x7D62496Bu, 0x55041B1Au,
    0x2DAEED89u, 0x05C8BFF8u, 0x707C1C34u, 0x581A4E45u, 0x20B0B8D6u, 0x08D6EAA7u,
    0x675EE3D5u, 0x4F38B1A4u, 0x37924737u, 0x1FF41546u, 0x6A40B68Au, 0x4226E4FBu,
    0x3A8C1268u, 0x12EA4019u, 0x491B1C17u, 0x617D4E66u, 0x19D7B8F5u, 0x31B1EA84u,
    0x44054948u, 0x6C631B39u, 0x14C9EDAAu, 0x3CAFBFDBu, 0x5327B6A9u, 0x7B41E4D8u,
    0x03EB124Bu, 0x2B8D403Au, 0x5E39E3F6u, 0x765FB187u, 0x0EF54714u, 0x26931565u,
    0x1590E393u, 0x3DF6B1E2u, 0x455C4771u, 0x6D3A1500u, 0x188EB6CCu, 0x30E8E4BDu,
    0x4842122Eu, 0x6024405Fu, 0x0FAC492Du, 0x27CA1B5Cu, 0x5F60EDCFu, 0x7706BFBEu,
    0x02B21C72u, 0x2AD44E03u, 0x527EB890u, 0x7A18EAE1u, 0x21E9B6EFu, 0x098FE49Eu,
    0x7125120Du, 0x5943407Cu, 0x2CF7E3B0u, 0x0491B1C1u, 0x7C3B4752u, 0x545D1523u,
    0x3BD51C51u, 0x13B34E20u, 0x6B19B8B3u, 0x437FEAC2u, 0x36CB490Eu, 0x1EAD1B7Fu,
    0x6607EDECu, 0x4E61BF9Du, 0x56438E4Du, 0x7E25DC3Cu, 0x068F2AAFu, 0x2EE978DEu,
    0x5B5DDB12u, 0x733B8963u, 0x0B917FF0u, 0x23F72D81u, 0x4C7F24F3u, 0x64197682u,
    0x1CB38011u, 0x34D5D260u, 0x416171ACu, 0x690723DDu, 0x11ADD54Eu, 0x39CB873Fu,
    0x623ADB31u, 0x4A5C8940u, 0x32F67FD3u, 0x1A902DA2u, 0x6F248E6Eu, 0x4742DC1Fu,
    0x3FE82A8Cu, 0x178E78FDu, 0x7806718Fu, 0x506023FEu, 0x28CAD56Du, 0x00AC871Cu,
    0x751824D0u, 0x5D7E76A1u, 0x25D48032u, 0x0DB2D243u, 0x3EB124B5u, 0x16D776C4u,
    0x6E7D8057u, 0x461BD226u, 0x33AF71EAu, 0x1BC9239Bu, 0x6363D508u, 0x4B058779u,
    0x248D8E0Bu, 0x0CEBDC7Au, 0x74412AE9u, 0x5C277898u, 0x2993DB54u, 0x01F58925u,
    0x795F7FB6u, 0x51392DC7u, 0x0AC871C9u, 0x22AE23B8u, 0x5A04D52Bu, 0x7262875Au,
    0x07D62496u, 0x2FB076E7u, 0x571A8074u, 0x7F7CD205u, 0x10F4DB77u, 0x38928906u,
    0x40387F95u, 0x685E2DE4u, 0x1DEA8E28u, 0x358CDC59u, 0x4D262ACAu, 0x654078BBu,
    0x2B21C726u, 0x03479557u, 0x7BED63C4u, 0x538B31B5u, 0x263F9279u, 0x0E59C008u,
    0x76F3369Bu, 0x5E9564EAu, 0x311D6D98u, 0x197B3FE9u, 0x61D1C97Au, 0x49B79B0Bu,
    0x3C0338C7u, 0x14656AB6u, 0x6CCF9C25u, 0x44A9CE54u, 0x1F58925Au, 0x373EC02Bu,
    0x4F9436B8u, 0x67F264C9u, 0x1246C705u, 0x3A209574u, 0x428A63E7u, 0x6AEC3196u,
    0x056438E4u, 0x2D026A95u, 0x55A89C06u, 0x7DCECE77u, 0x087A6DBBu, 0x201C3FCAu,
    0x58B6C959u, 0x70D09B28u, 0x43D36DDEu, 0x6BB53FAFu, 0x131FC93Cu, 0x3B799B4Du,
    0x4ECD3881u, 0x66AB6AF0u, 0x1E019C63u, 0x3667CE12u, 0x59EFC760u, 0x71899511u,
    0x09236382u, 0x214531F3u, 0x54F1923Fu, 0x7C97C04Eu, 0x043D36DDu, 0x2C5B64ACu,
    0x77AA38A2u, 0x5FCC6AD3u, 0x27669C40u, 0x0F00CE31u, 0x7AB46DFDu, 0x52D23F8Cu,
    0x2A78C91Fu, 0x021E9B6Eu, 0x6D96921Cu, 0x45F0C06Du, 0x3D5A36FEu, 0x153C648Fu,
    0x6088C743u, 0x48EE9532u, 0x304463A1u, 0x182231D0u,
};
inline uint32_t crcProbeTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashChunkMixLinear(const void* data, size_t n, uint32_t seed = 0x3FB03A59u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBD69F20Bu; k = (k << 14) | (k >> 18); k *= 0xB3F5DF7Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF8E9BBA9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBD69F20Bu; t = (t << 14) | (t >> 18); t *= 0xB3F5DF7Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceTableFast: reflected CRC table for polynomial 0x4DE69F9B.
static const uint32_t kVoiceTableFast[256] = {
    0x00000000u, 0x160B995Eu, 0x2C1732BCu, 0x3A1CABE2u, 0x582E6578u, 0x4E25FC26u,
    0x743957C4u, 0x6232CE9Au, 0x2B91F5C7u, 0x3D9A6C99u, 0x0786C77Bu, 0x118D5E25u,
    0x73BF90BFu, 0x65B409E1u, 0x5FA8A203u, 0x49A33B5Du, 0x5723EB8Eu, 0x412872D0u,
    0x7B34D932u, 0x6D3F406Cu, 0x0F0D8EF6u, 0x190617A8u, 0x231ABC4Au, 0x35112514u,
    0x7CB21E49u, 0x6AB98717u, 0x50A52CF5u, 0x46AEB5ABu, 0x249C7B31u, 0x3297E26Fu,
    0x088B498Du, 0x1E80D0D3u, 0x358AE82Bu, 0x23817175u, 0x199DDA97u, 0x0F9643C9u,
    0x6DA48D53u, 0x7BAF140Du, 0x41B3BFEFu, 0x57B826B1u, 0x1E1B1DECu, 0x081084B2u,
    0x320C2F50u, 0x2407B60Eu, 0x46357894u, 0x503EE1CAu, 0x6A224A28u, 0x7C29D376u,
    0x62A903A5u, 0x74A29AFBu, 0x4EBE3119u, 0x58B5A847u, 0x3A8766DDu, 0x2C8CFF83u,
    0x16905461u, 0x009BCD3Fu, 0x4938F662u, 0x5F336F3Cu, 0x652FC4DEu, 0x73245D80u,
    0x1116931Au, 0x071D0A44u, 0x3D01A1A6u, 0x2B0A38F8u, 0x6B15D056u, 0x7D1E4908u,
    0x4702E2EAu, 0x51097BB4u, 0x333BB52Eu, 0x25302C70u, 0x1F2C8792u, 0x09271ECCu,
    0x40842591u, 0x568FBCCFu, 0x6C93172Du, 0x7A988E73u, 0x18AA40E9u, 0x0EA1D9B7u,
    0x34BD7255u, 0x22B6EB0Bu, 0x3C363BD8u, 0x2A3DA286u, 0x10210964u, 0x062A903Au,
    0x64185EA0u, 0x7213C7FEu, 0x480F6C1Cu, 0x5E04F542u, 0x17A7CE1Fu, 0x01AC5741u,
    0x3BB0FCA3u, 0x2DBB65FDu, 0x4F89AB67u, 0x59823239u, 0x639E99DBu, 0x75950085u,
    0x5E9F387Du, 0x4894A123u, 0x72880AC1u, 0x6483939Fu, 0x06B15D05u, 0x10BAC45Bu,
    0x2AA66FB9u, 0x3CADF6E7u, 0x750ECDBAu, 0x630554E4u, 0x5919FF06u, 0x4F126658u,
    0x2D20A8C2u, 0x3B2B319Cu, 0x01379A7Eu, 0x173C0320u, 0x09BCD3F3u, 0x1FB74AADu,
    0x25ABE14Fu, 0x33A07811u, 0x5192B68Bu, 0x47992FD5u, 0x7D858437u, 0x6B8E1D69u,
    0x222D2634u, 0x3426BF6Au, 0x0E3A1488u, 0x18318DD6u, 0x7A03434Cu, 0x6C08DA12u,
    0x561471F0u, 0x401FE8AEu, 0x4DE69F9Bu, 0x5BED06C5u, 0x61F1AD27u, 0x77FA3479u,
    0x15C8FAE3u, 0x03C363BDu, 0x39DFC85Fu, 0x2FD45101u, 0x66776A5Cu, 0x707CF302u,
    0x4A6058E0u, 0x5C6BC1BEu, 0x3E590F24u, 0x2852967Au, 0x124E3D98u, 0x0445A4C6u,
    0x1AC57415u, 0x0CCEED4Bu, 0x36D246A9u, 0x20D9DFF7u, 0x42EB116Du, 0x54E08833u,
    0x6EFC23D1u, 0x78F7BA8Fu, 0x315481D2u, 0x275F188Cu, 0x1D43B36Eu, 0x0B482A30u,
    0x697AE4AAu, 0x7F717DF4u, 0x456DD616u, 0x53664F48u, 0x786C77B0u, 0x6E67EEEEu,
    0x547B450Cu, 0x4270DC52u, 0x204212C8u, 0x36498B96u, 0x0C552074u, 0x1A5EB92Au,
    0x53FD8277u, 0x45F61B29u, 0x7FEAB0CBu, 0x69E12995u, 0x0BD3E70Fu, 0x1DD87E51u,
    0x27C4D5B3u, 0x31CF4CEDu, 0x2F4F9C3Eu, 0x39440560u, 0x0358AE82u, 0x155337DCu,
    0x7761F946u, 0x616A6018u, 0x5B76CBFAu, 0x4D7D52A4u, 0x04DE69F9u, 0x12D5F0A7u,
    0x28C95B45u, 0x3EC2C21Bu, 0x5CF00C81u, 0x4AFB95DFu, 0x70E73E3Du, 0x66ECA763u,
    0x26F34FCDu, 0x30F8D693u, 0x0AE47D71u, 0x1CEFE42Fu, 0x7EDD2AB5u, 0x68D6B3EBu,
    0x52CA1809u, 0x44C18157u, 0x0D62BA0Au, 0x1B692354u, 0x217588B6u, 0x377E11E8u,
    0x554CDF72u, 0x4347462Cu, 0x795BEDCEu, 0x6F507490u, 0x71D0A443u, 0x67DB3D1Du,
    0x5DC796FFu, 0x4BCC0FA1u, 0x29FEC13Bu, 0x3FF55865u, 0x05E9F387u, 0x13E26AD9u,
    0x5A415184u, 0x4C4AC8DAu, 0x76566338u, 0x605DFA66u, 0x026F34FCu, 0x1464ADA2u,
    0x2E780640u, 0x38739F1Eu, 0x1379A7E6u, 0x05723EB8u, 0x3F6E955Au, 0x29650C04u,
    0x4B57C29Eu, 0x5D5C5BC0u, 0x6740F022u, 0x714B697Cu, 0x38E85221u, 0x2EE3CB7Fu,
    0x14FF609Du, 0x02F4F9C3u, 0x60C63759u, 0x76CDAE07u, 0x4CD105E5u, 0x5ADA9CBBu,
    0x445A4C68u, 0x5251D536u, 0x684D7ED4u, 0x7E46E78Au, 0x1C742910u, 0x0A7FB04Eu,
    0x30631BACu, 0x266882F2u, 0x6FCBB9AFu, 0x79C020F1u, 0x43DC8B13u, 0x55D7124Du,
    0x37E5DCD7u, 0x21EE4589u, 0x1BF2EE6Bu, 0x0DF97735u,
};
inline uint32_t crcVoiceTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
