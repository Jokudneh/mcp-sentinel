// src/audio/mixer/pixel_store_038a.h
// ath engine 41.30-beta -- audio/mixer
#pragma once
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <memory>
#include <cstddef>
#include <string>
#include <cstdint>
#include <condition_variable>
#include <array>
#include "ath/render/island_cache_0a1b.h"
#include "ath/net/layer_mixer_0a3a.h"
#include "ath/audio/pixel_store_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_038a = "41.30-beta";

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphWindowPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphWindowPacked {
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
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleResolverDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class HandleResolverDense {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTableSparse: reflected CRC table for polynomial 0x8C3A3ED5.
static const uint32_t kCellTableSparse[256] = {
    0x00000000u, 0xB9FABBCAu, 0x6B810A3Fu, 0xD27BB1F5u, 0xD702147Eu, 0x6EF8AFB4u,
    0xBC831E41u, 0x0579A58Bu, 0xB6705557u, 0x0F8AEE9Du, 0xDDF15F68u, 0x640BE4A2u,
    0x61724129u, 0xD888FAE3u, 0x0AF34B16u, 0xB309F0DCu, 0x7494D705u, 0xCD6E6CCFu,
    0x1F15DD3Au, 0xA6EF66F0u, 0xA396C37Bu, 0x1A6C78B1u, 0xC817C944u, 0x71ED728Eu,
    0xC2E48252u, 0x7B1E3998u, 0xA965886Du, 0x109F33A7u, 0x15E6962Cu, 0xAC1C2DE6u,
    0x7E679C13u, 0xC79D27D9u, 0xE929AE0Au, 0x50D315C0u, 0x82A8A435u, 0x3B521FFFu,
    0x3E2BBA74u, 0x87D101BEu, 0x55AAB04Bu, 0xEC500B81u, 0x5F59FB5Du, 0xE6A34097u,
    0x34D8F162u, 0x8D224AA8u, 0x885BEF23u, 0x31A154E9u, 0xE3DAE51Cu, 0x5A205ED6u,
    0x9DBD790Fu, 0x2447C2C5u, 0xF63C7330u, 0x4FC6C8FAu, 0x4ABF6D71u, 0xF345D6BBu,
    0x213E674Eu, 0x98C4DC84u, 0x2BCD2C58u, 0x92379792u, 0x404C2667u, 0xF9B69DADu,
    0xFCCF3826u, 0x453583ECu, 0x974E3219u, 0x2EB489D3u, 0xCA2721BFu, 0x73DD9A75u,
    0xA1A62B80u, 0x185C904Au, 0x1D2535C1u, 0xA4DF8E0Bu, 0x76A43FFEu, 0xCF5E8434u,
    0x7C5774E8u, 0xC5ADCF22u, 0x17D67ED7u, 0xAE2CC51Du, 0xAB556096u, 0x12AFDB5Cu,
    0xC0D46AA9u, 0x792ED163u, 0xBEB3F6BAu, 0x07494D70u, 0xD532FC85u, 0x6CC8474Fu,
    0x69B1E2C4u, 0xD04B590Eu, 0x0230E8FBu, 0xBBCA5331u, 0x08C3A3EDu, 0xB1391827u,
    0x6342A9D2u, 0xDAB81218u, 0xDFC1B793u, 0x663B0C59u, 0xB440BDACu, 0x0DBA0666u,
    0x230E8FB5u, 0x9AF4347Fu, 0x488F858Au, 0xF1753E40u, 0xF40C9BCBu, 0x4DF62001u,
    0x9F8D91F4u, 0x26772A3Eu, 0x957EDAE2u, 0x2C846128u, 0xFEFFD0DDu, 0x47056B17u,
    0x427CCE9Cu, 0xFB867556u, 0x29FDC4A3u, 0x90077F69u, 0x579A58B0u, 0xEE60E37Au,
    0x3C1B528Fu, 0x85E1E945u, 0x80984CCEu, 0x3962F704u, 0xEB1946F1u, 0x52E3FD3Bu,
    0xE1EA0DE7u, 0x5810B62Du, 0x8A6B07D8u, 0x3391BC12u, 0x36E81999u, 0x8F12A253u,
    0x5D6913A6u, 0xE493A86Cu, 0x8C3A3ED5u, 0x35C0851Fu, 0xE7BB34EAu, 0x5E418F20u,
    0x5B382AABu, 0xE2C29161u, 0x30B92094u, 0x89439B5Eu, 0x3A4A6B82u, 0x83B0D048u,
    0x51CB61BDu, 0xE831DA77u, 0xED487FFCu, 0x54B2C436u, 0x86C975C3u, 0x3F33CE09u,
    0xF8AEE9D0u, 0x4154521Au, 0x932FE3EFu, 0x2AD55825u, 0x2FACFDAEu, 0x96564664u,
    0x442DF791u, 0xFDD74C5Bu, 0x4EDEBC87u, 0xF724074Du, 0x255FB6B8u, 0x9CA50D72u,
    0x99DCA8F9u, 0x20261333u, 0xF25DA2C6u, 0x4BA7190Cu, 0x651390DFu, 0xDCE92B15u,
    0x0E929AE0u, 0xB768212Au, 0xB21184A1u, 0x0BEB3F6Bu, 0xD9908E9Eu, 0x606A3554u,
    0xD363C588u, 0x6A997E42u, 0xB8E2CFB7u, 0x0118747Du, 0x0461D1F6u, 0xBD9B6A3Cu,
    0x6FE0DBC9u, 0xD61A6003u, 0x118747DAu, 0xA87DFC10u, 0x7A064DE5u, 0xC3FCF62Fu,
    0xC68553A4u, 0x7F7FE86Eu, 0xAD04599Bu, 0x14FEE251u, 0xA7F7128Du, 0x1E0DA947u,
    0xCC7618B2u, 0x758CA378u, 0x70F506F3u, 0xC90FBD39u, 0x1B740CCCu, 0xA28EB706u,
    0x461D1F6Au, 0xFFE7A4A0u, 0x2D9C1555u, 0x9466AE9Fu, 0x911F0B14u, 0x28E5B0DEu,
    0xFA9E012Bu, 0x4364BAE1u, 0xF06D4A3Du, 0x4997F1F7u, 0x9BEC4002u, 0x2216FBC8u,
    0x276F5E43u, 0x9E95E589u, 0x4CEE547Cu, 0xF514EFB6u, 0x3289C86Fu, 0x8B7373A5u,
    0x5908C250u, 0xE0F2799Au, 0xE58BDC11u, 0x5C7167DBu, 0x8E0AD62Eu, 0x37F06DE4u,
    0x84F99D38u, 0x3D0326F2u, 0xEF789707u, 0x56822CCDu, 0x53FB8946u, 0xEA01328Cu,
    0x387A8379u, 0x818038B3u, 0xAF34B160u, 0x16CE0AAAu, 0xC4B5BB5Fu, 0x7D4F0095u,
    0x7836A51Eu, 0xC1CC1ED4u, 0x13B7AF21u, 0xAA4D14EBu, 0x1944E437u, 0xA0BE5FFDu,
    0x72C5EE08u, 0xCB3F55C2u, 0xCE46F049u, 0x77BC4B83u, 0xA5C7FA76u, 0x1C3D41BCu,
    0xDBA06665u, 0x625ADDAFu, 0xB0216C5Au, 0x09DBD790u, 0x0CA2721Bu, 0xB558C9D1u,
    0x67237824u, 0xDED9C3EEu, 0x6DD03332u, 0xD42A88F8u, 0x0651390Du, 0xBFAB82C7u,
    0xBAD2274Cu, 0x03289C86u, 0xD1532D73u, 0x68A996B9u,
};
inline uint32_t crcCellTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanRingFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SpanRingFast {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelVecLocal: 3-component vector helpers.
struct PixelVecLocal { float x, y, z; };
inline PixelVecLocal operator+(PixelVecLocal a, PixelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLocal operator-(PixelVecLocal a, PixelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLocal operator*(PixelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLocal a, PixelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLocal cross(PixelVecLocal a, PixelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLocal a) { return std::sqrt(dot(a, a)); }
inline PixelVecLocal normalize(PixelVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecLocal{0, 0, 0}; }
inline PixelVecLocal lerp(PixelVecLocal a, PixelVecLocal b, float t) { return a + (b - a) * t; }

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class EpochAllocator {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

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
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceReplicaMixer> voices_;
};

// NodeSinkMt: ring of formatted log records; oldest overwritten when full.
class NodeSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneTableOrdered: reflected CRC table for polynomial 0x0FDF49EB.
static const uint32_t kLaneTableOrdered[256] = {
    0x00000000u, 0x073293DFu, 0x0E6527BEu, 0x0957B461u, 0x0374DCABu, 0x04464F74u,
    0x0D11FB15u, 0x0A2368CAu, 0x06E9B956u, 0x01DB2A89u, 0x088C9EE8u, 0x0FBE0D37u,
    0x059D65FDu, 0x02AFF622u, 0x0BF84243u, 0x0CCAD19Cu, 0x0DD372ACu, 0x0AE1E173u,
    0x03B65512u, 0x0484C6CDu, 0x0EA7AE07u, 0x09953DD8u, 0x00C289B9u, 0x07F01A66u,
    0x0B3ACBFAu, 0x0C085825u, 0x055FEC44u, 0x026D7F9Bu, 0x084E1751u, 0x0F7C848Eu,
    0x062B30EFu, 0x0119A330u, 0x0418768Fu, 0x032AE550u, 0x0A7D5131u, 0x0D4FC2EEu,
    0x076CAA24u, 0x005E39FBu, 0x09098D9Au, 0x0E3B1E45u, 0x02F1CFD9u, 0x05C35C06u,
    0x0C94E867u, 0x0BA67BB8u, 0x01851372u, 0x06B780ADu, 0x0FE034CCu, 0x08D2A713u,
    0x09CB0423u, 0x0EF997FCu, 0x07AE239Du, 0x009CB042u, 0x0ABFD888u, 0x0D8D4B57u,
    0x04DAFF36u, 0x03E86CE9u, 0x0F22BD75u, 0x08102EAAu, 0x01479ACBu, 0x06750914u,
    0x0C5661DEu, 0x0B64F201u, 0x02334660u, 0x0501D5BFu, 0x0830ED1Eu, 0x0F027EC1u,
    0x0655CAA0u, 0x0167597Fu, 0x0B4431B5u, 0x0C76A26Au, 0x0521160Bu, 0x021385D4u,
    0x0ED95448u, 0x09EBC797u, 0x00BC73F6u, 0x078EE029u, 0x0DAD88E3u, 0x0A9F1B3Cu,
    0x03C8AF5Du, 0x04FA3C82u, 0x05E39FB2u, 0x02D10C6Du, 0x0B86B80Cu, 0x0CB42BD3u,
    0x06974319u, 0x01A5D0C6u, 0x08F264A7u, 0x0FC0F778u, 0x030A26E4u, 0x0438B53Bu,
    0x0D6F015Au, 0x0A5D9285u, 0x007EFA4Fu, 0x074C6990u, 0x0E1BDDF1u, 0x09294E2Eu,
    0x0C289B91u, 0x0B1A084Eu, 0x024DBC2Fu, 0x057F2FF0u, 0x0F5C473Au, 0x086ED4E5u,
    0x01396084u, 0x060BF35Bu, 0x0AC122C7u, 0x0DF3B118u, 0x04A40579u, 0x039696A6u,
    0x09B5FE6Cu, 0x0E876DB3u, 0x07D0D9D2u, 0x00E24A0Du, 0x01FBE93Du, 0x06C97AE2u,
    0x0F9ECE83u, 0x08AC5D5Cu, 0x028F3596u, 0x05BDA649u, 0x0CEA1228u, 0x0BD881F7u,
    0x0712506Bu, 0x0020C3B4u, 0x097777D5u, 0x0E45E40Au, 0x04668CC0u, 0x03541F1Fu,
    0x0A03AB7Eu, 0x0D3138A1u, 0x0FDF49EBu, 0x08EDDA34u, 0x01BA6E55u, 0x0688FD8Au,
    0x0CAB9540u, 0x0B99069Fu, 0x02CEB2FEu, 0x05FC2121u, 0x0936F0BDu, 0x0E046362u,
    0x0753D703u, 0x006144DCu, 0x0A422C16u, 0x0D70BFC9u, 0x04270BA8u, 0x03159877u,
    0x020C3B47u, 0x053EA898u, 0x0C691CF9u, 0x0B5B8F26u, 0x0178E7ECu, 0x064A7433u,
    0x0F1DC052u, 0x082F538Du, 0x04E58211u, 0x03D711CEu, 0x0A80A5AFu, 0x0DB23670u,
    0x07915EBAu, 0x00A3CD65u, 0x09F47904u, 0x0EC6EADBu, 0x0BC73F64u, 0x0CF5ACBBu,
    0x05A218DAu, 0x02908B05u, 0x08B3E3CFu, 0x0F817010u, 0x06D6C471u, 0x01E457AEu,
    0x0D2E8632u, 0x0A1C15EDu, 0x034BA18Cu, 0x04793253u, 0x0E5A5A99u, 0x0968C946u,
    0x003F7D27u, 0x070DEEF8u, 0x06144DC8u, 0x0126DE17u, 0x08716A76u, 0x0F43F9A9u,
    0x05609163u, 0x025202BCu, 0x0B05B6DDu, 0x0C372502u, 0x00FDF49Eu, 0x07CF6741u,
    0x0E98D320u, 0x09AA40FFu, 0x03892835u, 0x04BBBBEAu, 0x0DEC0F8Bu, 0x0ADE9C54u,
    0x07EFA4F5u, 0x00DD372Au, 0x098A834Bu, 0x0EB81094u, 0x049B785Eu, 0x03A9EB81u,
    0x0AFE5FE0u, 0x0DCCCC3Fu, 0x01061DA3u, 0x06348E7Cu, 0x0F633A1Du, 0x0851A9C2u,
    0x0272C108u, 0x054052D7u, 0x0C17E6B6u, 0x0B257569u, 0x0A3CD659u, 0x0D0E4586u,
    0x0459F1E7u, 0x036B6238u, 0x09480AF2u, 0x0E7A992Du, 0x072D2D4Cu, 0x001FBE93u,
    0x0CD56F0Fu, 0x0BE7FCD0u, 0x02B048B1u, 0x0582DB6Eu, 0x0FA1B3A4u, 0x0893207Bu,
    0x01C4941Au, 0x06F607C5u, 0x03F7D27Au, 0x04C541A5u, 0x0D92F5C4u, 0x0AA0661Bu,
    0x00830ED1u, 0x07B19D0Eu, 0x0EE6296Fu, 0x09D4BAB0u, 0x051E6B2Cu, 0x022CF8F3u,
    0x0B7B4C92u, 0x0C49DF4Du, 0x066AB787u, 0x01582458u, 0x080F9039u, 0x0F3D03E6u,
    0x0E24A0D6u, 0x09163309u, 0x00418768u, 0x077314B7u, 0x0D507C7Du, 0x0A62EFA2u,
    0x03355BC3u, 0x0407C81Cu, 0x08CD1980u, 0x0FFF8A5Fu, 0x06A83E3Eu, 0x019AADE1u,
    0x0BB9C52Bu, 0x0C8B56F4u, 0x05DCE295u, 0x02EE714Au,
};
inline uint32_t crcLaneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerSparse {
public:
    void add(const VoiceFenceMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerSparse> voices_;
};

} // namespace ath::audio
