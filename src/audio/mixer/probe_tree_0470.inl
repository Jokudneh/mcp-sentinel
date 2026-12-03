// src/audio/mixer/probe_tree_0470.inl
// ath engine 41.30-beta -- audio/mixer
#include <new>
#include <cmath>
#include <array>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <algorithm>
#include <vector>
#include "ath/net/voice_sampler_0813.h"
#include "ath/net/batch_writer_063e.h"

namespace ath::audio {

static constexpr const char* kBuild_0470 = "41.30-beta";

// TileTableLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TileTableLocal {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class InputState : uint16_t {
    Clean = 0,
    Resolved = 1,
    Kinematic = 8,
    Late = 12,
    None = 9,
    Interpolated = 5,
    Pending = 6,
    Acked = 7,
    Muted = 10,
    Awake = 11,
    Corrected = 13,
    Ready = 44,
    Duplicate = 14,
    Ordered = 15,
    Reliable = 28,
    Active = 16,
    Trigger = 64,
    Queued = 34,
    Open = 18,
    Lost = 38,
    Dynamic = 20,
    Faded = 42,
    Streaming = 22,
    Idle = 23,
    Stalled = 24,
    Static = 100,
    Resident = 104,
    Sequenced = 108,
    Evicted = 29,
    Culled = 30,
    Dirty = 31
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Clean: return "Clean";
        case InputState::Resolved: return "Resolved";
        case InputState::Kinematic: return "Kinematic";
        case InputState::Late: return "Late";
        case InputState::None: return "None";
        case InputState::Interpolated: return "Interpolated";
        case InputState::Pending: return "Pending";
        case InputState::Acked: return "Acked";
        case InputState::Muted: return "Muted";
        case InputState::Awake: return "Awake";
        case InputState::Corrected: return "Corrected";
        case InputState::Ready: return "Ready";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Ordered: return "Ordered";
        case InputState::Reliable: return "Reliable";
        case InputState::Active: return "Active";
        case InputState::Trigger: return "Trigger";
        case InputState::Queued: return "Queued";
        case InputState::Open: return "Open";
        case InputState::Lost: return "Lost";
        case InputState::Dynamic: return "Dynamic";
        case InputState::Faded: return "Faded";
        case InputState::Streaming: return "Streaming";
        case InputState::Idle: return "Idle";
        case InputState::Stalled: return "Stalled";
        case InputState::Static: return "Static";
        case InputState::Resident: return "Resident";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Evicted: return "Evicted";
        case InputState::Culled: return "Culled";
        case InputState::Dirty: return "Dirty";
    }
    return "?";
}

// PacketSinkEx: ring of formatted log records; oldest overwritten when full.
class PacketSinkEx {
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

// ChunkStoreLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ChunkStoreLinear {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleMixerFast: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerFast {
public:
    void add(const VoiceHandleMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerFast> voices_;
};

// NodeMixerFast: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerFast {
public:
    void add(const VoiceNodeMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerFast> voices_;
};

// PixelIndexShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PixelIndexShared {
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

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeSinkSparse: ring of formatted log records; oldest overwritten when full.
class NodeSinkSparse {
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

// NodeTable: reflected CRC table for polynomial 0xEF632DAB.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x9447C349u, 0xF649DDC5u, 0x620E1E8Cu, 0x3255E0DDu, 0xA6122394u,
    0xC41C3D18u, 0x505BFE51u, 0x64ABC1BAu, 0xF0EC02F3u, 0x92E21C7Fu, 0x06A5DF36u,
    0x56FE2167u, 0xC2B9E22Eu, 0xA0B7FCA2u, 0x34F03FEBu, 0xC9578374u, 0x5D10403Du,
    0x3F1E5EB1u, 0xAB599DF8u, 0xFB0263A9u, 0x6F45A0E0u, 0x0D4BBE6Cu, 0x990C7D25u,
    0xADFC42CEu, 0x39BB8187u, 0x5BB59F0Bu, 0xCFF25C42u, 0x9FA9A213u, 0x0BEE615Au,
    0x69E07FD6u, 0xFDA7BC9Fu, 0x4C695DBFu, 0xD82E9EF6u, 0xBA20807Au, 0x2E674333u,
    0x7E3CBD62u, 0xEA7B7E2Bu, 0x887560A7u, 0x1C32A3EEu, 0x28C29C05u, 0xBC855F4Cu,
    0xDE8B41C0u, 0x4ACC8289u, 0x1A977CD8u, 0x8ED0BF91u, 0xECDEA11Du, 0x78996254u,
    0x853EDECBu, 0x11791D82u, 0x7377030Eu, 0xE730C047u, 0xB76B3E16u, 0x232CFD5Fu,
    0x4122E3D3u, 0xD565209Au, 0xE1951F71u, 0x75D2DC38u, 0x17DCC2B4u, 0x839B01FDu,
    0xD3C0FFACu, 0x47873CE5u, 0x25892269u, 0xB1CEE120u, 0x98D2BB7Eu, 0x0C957837u,
    0x6E9B66BBu, 0xFADCA5F2u, 0xAA875BA3u, 0x3EC098EAu, 0x5CCE8666u, 0xC889452Fu,
    0xFC797AC4u, 0x683EB98Du, 0x0A30A701u, 0x9E776448u, 0xCE2C9A19u, 0x5A6B5950u,
    0x386547DCu, 0xAC228495u, 0x5185380Au, 0xC5C2FB43u, 0xA7CCE5CFu, 0x338B2686u,
    0x63D0D8D7u, 0xF7971B9Eu, 0x95990512u, 0x01DEC65Bu, 0x352EF9B0u, 0xA1693AF9u,
    0xC3672475u, 0x5720E73Cu, 0x077B196Du, 0x933CDA24u, 0xF132C4A8u, 0x657507E1u,
    0xD4BBE6C1u, 0x40FC2588u, 0x22F23B04u, 0xB6B5F84Du, 0xE6EE061Cu, 0x72A9C555u,
    0x10A7DBD9u, 0x84E01890u, 0xB010277Bu, 0x2457E432u, 0x4659FABEu, 0xD21E39F7u,
    0x8245C7A6u, 0x160204EFu, 0x740C1A63u, 0xE04BD92Au, 0x1DEC65B5u, 0x89ABA6FCu,
    0xEBA5B870u, 0x7FE27B39u, 0x2FB98568u, 0xBBFE4621u, 0xD9F058ADu, 0x4DB79BE4u,
    0x7947A40Fu, 0xED006746u, 0x8F0E79CAu, 0x1B49BA83u, 0x4B1244D2u, 0xDF55879Bu,
    0xBD5B9917u, 0x291C5A5Eu, 0xEF632DABu, 0x7B24EEE2u, 0x192AF06Eu, 0x8D6D3327u,
    0xDD36CD76u, 0x49710E3Fu, 0x2B7F10B3u, 0xBF38D3FAu, 0x8BC8EC11u, 0x1F8F2F58u,
    0x7D8131D4u, 0xE9C6F29Du, 0xB99D0CCCu, 0x2DDACF85u, 0x4FD4D109u, 0xDB931240u,
    0x2634AEDFu, 0xB2736D96u, 0xD07D731Au, 0x443AB053u, 0x14614E02u, 0x80268D4Bu,
    0xE22893C7u, 0x766F508Eu, 0x429F6F65u, 0xD6D8AC2Cu, 0xB4D6B2A0u, 0x209171E9u,
    0x70CA8FB8u, 0xE48D4CF1u, 0x8683527Du, 0x12C49134u, 0xA30A7014u, 0x374DB35Du,
    0x5543ADD1u, 0xC1046E98u, 0x915F90C9u, 0x05185380u, 0x67164D0Cu, 0xF3518E45u,
    0xC7A1B1AEu, 0x53E672E7u, 0x31E86C6Bu, 0xA5AFAF22u, 0xF5F45173u, 0x61B3923Au,
    0x03BD8CB6u, 0x97FA4FFFu, 0x6A5DF360u, 0xFE1A3029u, 0x9C142EA5u, 0x0853EDECu,
    0x580813BDu, 0xCC4FD0F4u, 0xAE41CE78u, 0x3A060D31u, 0x0EF632DAu, 0x9AB1F193u,
    0xF8BFEF1Fu, 0x6CF82C56u, 0x3CA3D207u, 0xA8E4114Eu, 0xCAEA0FC2u, 0x5EADCC8Bu,
    0x77B196D5u, 0xE3F6559Cu, 0x81F84B10u, 0x15BF8859u, 0x45E47608u, 0xD1A3B541u,
    0xB3ADABCDu, 0x27EA6884u, 0x131A576Fu, 0x875D9426u, 0xE5538AAAu, 0x711449E3u,
    0x214FB7B2u, 0xB50874FBu, 0xD7066A77u, 0x4341A93Eu, 0xBEE615A1u, 0x2AA1D6E8u,
    0x48AFC864u, 0xDCE80B2Du, 0x8CB3F57Cu, 0x18F43635u, 0x7AFA28B9u, 0xEEBDEBF0u,
    0xDA4DD41Bu, 0x4E0A1752u, 0x2C0409DEu, 0xB843CA97u, 0xE81834C6u, 0x7C5FF78Fu,
    0x1E51E903u, 0x8A162A4Au, 0x3BD8CB6Au, 0xAF9F0823u, 0xCD9116AFu, 0x59D6D5E6u,
    0x098D2BB7u, 0x9DCAE8FEu, 0xFFC4F672u, 0x6B83353Bu, 0x5F730AD0u, 0xCB34C999u,
    0xA93AD715u, 0x3D7D145Cu, 0x6D26EA0Du, 0xF9612944u, 0x9B6F37C8u, 0x0F28F481u,
    0xF28F481Eu, 0x66C88B57u, 0x04C695DBu, 0x90815692u, 0xC0DAA8C3u, 0x549D6B8Au,
    0x36937506u, 0xA2D4B64Fu, 0x962489A4u, 0x02634AEDu, 0x606D5461u, 0xF42A9728u,
    0xA4716979u, 0x3036AA30u, 0x5238B4BCu, 0xC67F77F5u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFrameMixFast(const void* data, size_t n, uint32_t seed = 0x2188E8E4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BE37987u; k = (k << 11) | (k >> 21); k *= 0x30748CC5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x313363FDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BE37987u; t = (t << 11) | (t >> 21); t *= 0x30748CC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTableStable: reflected CRC table for polynomial 0xC87A7C97.
static const uint32_t kSocketTableStable[256] = {
    0x00000000u, 0xD3C42E0Eu, 0x377CA533u, 0xE4B88B3Du, 0x6EF94A66u, 0xBD3D6468u,
    0x5985EF55u, 0x8A41C15Bu, 0xDDF294CCu, 0x0E36BAC2u, 0xEA8E31FFu, 0x394A1FF1u,
    0xB30BDEAAu, 0x60CFF0A4u, 0x84777B99u, 0x57B35597u, 0x2B11D0B7u, 0xF8D5FEB9u,
    0x1C6D7584u, 0xCFA95B8Au, 0x45E89AD1u, 0x962CB4DFu, 0x72943FE2u, 0xA15011ECu,
    0xF6E3447Bu, 0x25276A75u, 0xC19FE148u, 0x125BCF46u, 0x981A0E1Du, 0x4BDE2013u,
    0xAF66AB2Eu, 0x7CA28520u, 0x5623A16Eu, 0x85E78F60u, 0x615F045Du, 0xB29B2A53u,
    0x38DAEB08u, 0xEB1EC506u, 0x0FA64E3Bu, 0xDC626035u, 0x8BD135A2u, 0x58151BACu,
    0xBCAD9091u, 0x6F69BE9Fu, 0xE5287FC4u, 0x36EC51CAu, 0xD254DAF7u, 0x0190F4F9u,
    0x7D3271D9u, 0xAEF65FD7u, 0x4A4ED4EAu, 0x998AFAE4u, 0x13CB3BBFu, 0xC00F15B1u,
    0x24B79E8Cu, 0xF773B082u, 0xA0C0E515u, 0x7304CB1Bu, 0x97BC4026u, 0x44786E28u,
    0xCE39AF73u, 0x1DFD817Du, 0xF9450A40u, 0x2A81244Eu, 0xAC4742DCu, 0x7F836CD2u,
    0x9B3BE7EFu, 0x48FFC9E1u, 0xC2BE08BAu, 0x117A26B4u, 0xF5C2AD89u, 0x26068387u,
    0x71B5D610u, 0xA271F81Eu, 0x46C97323u, 0x950D5D2Du, 0x1F4C9C76u, 0xCC88B278u,
    0x28303945u, 0xFBF4174Bu, 0x8756926Bu, 0x5492BC65u, 0xB02A3758u, 0x63EE1956u,
    0xE9AFD80Du, 0x3A6BF603u, 0xDED37D3Eu, 0x0D175330u, 0x5AA406A7u, 0x896028A9u,
    0x6DD8A394u, 0xBE1C8D9Au, 0x345D4CC1u, 0xE79962CFu, 0x0321E9F2u, 0xD0E5C7FCu,
    0xFA64E3B2u, 0x29A0CDBCu, 0xCD184681u, 0x1EDC688Fu, 0x949DA9D4u, 0x475987DAu,
    0xA3E10CE7u, 0x702522E9u, 0x2796777Eu, 0xF4525970u, 0x10EAD24Du, 0xC32EFC43u,
    0x496F3D18u, 0x9AAB1316u, 0x7E13982Bu, 0xADD7B625u, 0xD1753305u, 0x02B11D0Bu,
    0xE6099636u, 0x35CDB838u, 0xBF8C7963u, 0x6C48576Du, 0x88F0DC50u, 0x5B34F25Eu,
    0x0C87A7C9u, 0xDF4389C7u, 0x3BFB02FAu, 0xE83F2CF4u, 0x627EEDAFu, 0xB1BAC3A1u,
    0x5502489Cu, 0x86C66692u, 0xC87A7C97u, 0x1BBE5299u, 0xFF06D9A4u, 0x2CC2F7AAu,
    0xA68336F1u, 0x754718FFu, 0x91FF93C2u, 0x423BBDCCu, 0x1588E85Bu, 0xC64CC655u,
    0x22F44D68u, 0xF1306366u, 0x7B71A23Du, 0xA8B58C33u, 0x4C0D070Eu, 0x9FC92900u,
    0xE36BAC20u, 0x30AF822Eu, 0xD4170913u, 0x07D3271Du, 0x8D92E646u, 0x5E56C848u,
    0xBAEE4375u, 0x692A6D7Bu, 0x3E9938ECu, 0xED5D16E2u, 0x09E59DDFu, 0xDA21B3D1u,
    0x5060728Au, 0x83A45C84u, 0x671CD7B9u, 0xB4D8F9B7u, 0x9E59DDF9u, 0x4D9DF3F7u,
    0xA92578CAu, 0x7AE156C4u, 0xF0A0979Fu, 0x2364B991u, 0xC7DC32ACu, 0x14181CA2u,
    0x43AB4935u, 0x906F673Bu, 0x74D7EC06u, 0xA713C208u, 0x2D520353u, 0xFE962D5Du,
    0x1A2EA660u, 0xC9EA886Eu, 0xB5480D4Eu, 0x668C2340u, 0x8234A87Du, 0x51F08673u,
    0xDBB14728u, 0x08756926u, 0xECCDE21Bu, 0x3F09CC15u, 0x68BA9982u, 0xBB7EB78Cu,
    0x5FC63CB1u, 0x8C0212BFu, 0x0643D3E4u, 0xD587FDEAu, 0x313F76D7u, 0xE2FB58D9u,
    0x643D3E4Bu, 0xB7F91045u, 0x53419B78u, 0x8085B576u, 0x0AC4742Du, 0xD9005A23u,
    0x3DB8D11Eu, 0xEE7CFF10u, 0xB9CFAA87u, 0x6A0B8489u, 0x8EB30FB4u, 0x5D7721BAu,
    0xD736E0E1u, 0x04F2CEEFu, 0xE04A45D2u, 0x338E6BDCu, 0x4F2CEEFCu, 0x9CE8C0F2u,
    0x78504BCFu, 0xAB9465C1u, 0x21D5A49Au, 0xF2118A94u, 0x16A901A9u, 0xC56D2FA7u,
    0x92DE7A30u, 0x411A543Eu, 0xA5A2DF03u, 0x7666F10Du, 0xFC273056u, 0x2FE31E58u,
    0xCB5B9565u, 0x189FBB6Bu, 0x321E9F25u, 0xE1DAB12Bu, 0x05623A16u, 0xD6A61418u,
    0x5CE7D543u, 0x8F23FB4Du, 0x6B9B7070u, 0xB85F5E7Eu, 0xEFEC0BE9u, 0x3C2825E7u,
    0xD890AEDAu, 0x0B5480D4u, 0x8115418Fu, 0x52D16F81u, 0xB669E4BCu, 0x65ADCAB2u,
    0x190F4F92u, 0xCACB619Cu, 0x2E73EAA1u, 0xFDB7C4AFu, 0x77F605F4u, 0xA4322BFAu,
    0x408AA0C7u, 0x934E8EC9u, 0xC4FDDB5Eu, 0x1739F550u, 0xF3817E6Du, 0x20455063u,
    0xAA049138u, 0x79C0BF36u, 0x9D78340Bu, 0x4EBC1A05u,
};
inline uint32_t crcSocketTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
