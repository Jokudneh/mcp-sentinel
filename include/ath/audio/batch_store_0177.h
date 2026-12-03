// include/ath/audio/batch_store_0177.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdint>
#include <new>
#include <utility>
#include <cstring>
#include <memory>
#include "ath/ui/ticket_mixer_00d1.h"

namespace ath::audio {

static constexpr const char* kBuild_0177 = "41.30-beta";

inline uint32_t hashContactMixLinear(const void* data, size_t n, uint32_t seed = 0x374F8D56u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD17FEA09u; k = (k << 15) | (k >> 17); k *= 0x8951A0BBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA71E419Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD17FEA09u; t = (t << 15) | (t >> 17); t *= 0x8951A0BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameArenaPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FrameArenaPacked {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x69BB416Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5F16EEEFu; k = (k << 13) | (k >> 19); k *= 0x227B9761u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFBEAC0B9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5F16EEEFu; t = (t << 13) | (t >> 19); t *= 0x227B9761u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BoneReader {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixer {
public:
    void add(const VoiceTokenMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixer> voices_;
};

// LayerFilter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LayerFilter {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeMixerStable: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixerStable {
public:
    void add(const VoiceProbeMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixerStable> voices_;
};

// BoneVecOrdered: 3-component vector helpers.
struct BoneVecOrdered { float x, y, z; };
inline BoneVecOrdered operator+(BoneVecOrdered a, BoneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecOrdered operator-(BoneVecOrdered a, BoneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecOrdered operator*(BoneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecOrdered a, BoneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecOrdered cross(BoneVecOrdered a, BoneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BoneVecOrdered normalize(BoneVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecOrdered{0, 0, 0}; }
inline BoneVecOrdered lerp(BoneVecOrdered a, BoneVecOrdered b, float t) { return a + (b - a) * t; }

// FenceSinkPacked: ring of formatted log records; oldest overwritten when full.
class FenceSinkPacked {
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

// SlotMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// RegionTable: reflected CRC table for polynomial 0x711CEA95.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x10CA0ADCu, 0x219415B8u, 0x315E1F64u, 0x43282B70u, 0x53E221ACu,
    0x62BC3EC8u, 0x72763414u, 0x646983CBu, 0x74A38917u, 0x45FD9673u, 0x55379CAFu,
    0x2741A8BBu, 0x378BA267u, 0x06D5BD03u, 0x161FB7DFu, 0x2AEAD2BDu, 0x3A20D861u,
    0x0B7EC705u, 0x1BB4CDD9u, 0x69C2F9CDu, 0x7908F311u, 0x4856EC75u, 0x589CE6A9u,
    0x4E835176u, 0x5E495BAAu, 0x6F1744CEu, 0x7FDD4E12u, 0x0DAB7A06u, 0x1D6170DAu,
    0x2C3F6FBEu, 0x3CF56562u, 0x55D5A57Au, 0x451FAFA6u, 0x7441B0C2u, 0x648BBA1Eu,
    0x16FD8E0Au, 0x063784D6u, 0x37699BB2u, 0x27A3916Eu, 0x31BC26B1u, 0x21762C6Du,
    0x10283309u, 0x00E239D5u, 0x72940DC1u, 0x625E071Du, 0x53001879u, 0x43CA12A5u,
    0x7F3F77C7u, 0x6FF57D1Bu, 0x5EAB627Fu, 0x4E6168A3u, 0x3C175CB7u, 0x2CDD566Bu,
    0x1D83490Fu, 0x0D4943D3u, 0x1B56F40Cu, 0x0B9CFED0u, 0x3AC2E1B4u, 0x2A08EB68u,
    0x587EDF7Cu, 0x48B4D5A0u, 0x79EACAC4u, 0x6920C018u, 0x49929FDFu, 0x59589503u,
    0x68068A67u, 0x78CC80BBu, 0x0ABAB4AFu, 0x1A70BE73u, 0x2B2EA117u, 0x3BE4ABCBu,
    0x2DFB1C14u, 0x3D3116C8u, 0x0C6F09ACu, 0x1CA50370u, 0x6ED33764u, 0x7E193DB8u,
    0x4F4722DCu, 0x5F8D2800u, 0x63784D62u, 0x73B247BEu, 0x42EC58DAu, 0x52265206u,
    0x20506612u, 0x309A6CCEu, 0x01C473AAu, 0x110E7976u, 0x0711CEA9u, 0x17DBC475u,
    0x2685DB11u, 0x364FD1CDu, 0x4439E5D9u, 0x54F3EF05u, 0x65ADF061u, 0x7567FABDu,
    0x1C473AA5u, 0x0C8D3079u, 0x3DD32F1Du, 0x2D1925C1u, 0x5F6F11D5u, 0x4FA51B09u,
    0x7EFB046Du, 0x6E310EB1u, 0x782EB96Eu, 0x68E4B3B2u, 0x59BAACD6u, 0x4970A60Au,
    0x3B06921Eu, 0x2BCC98C2u, 0x1A9287A6u, 0x0A588D7Au, 0x36ADE818u, 0x2667E2C4u,
    0x1739FDA0u, 0x07F3F77Cu, 0x7585C368u, 0x654FC9B4u, 0x5411D6D0u, 0x44DBDC0Cu,
    0x52C46BD3u, 0x420E610Fu, 0x73507E6Bu, 0x639A74B7u, 0x11EC40A3u, 0x01264A7Fu,
    0x3078551Bu, 0x20B25FC7u, 0x711CEA95u, 0x61D6E049u, 0x5088FF2Du, 0x4042F5F1u,
    0x3234C1E5u, 0x22FECB39u, 0x13A0D45Du, 0x036ADE81u, 0x1575695Eu, 0x05BF6382u,
    0x34E17CE6u, 0x242B763Au, 0x565D422Eu, 0x469748F2u, 0x77C95796u, 0x67035D4Au,
    0x5BF63828u, 0x4B3C32F4u, 0x7A622D90u, 0x6AA8274Cu, 0x18DE1358u, 0x08141984u,
    0x394A06E0u, 0x29800C3Cu, 0x3F9FBBE3u, 0x2F55B13Fu, 0x1E0BAE5Bu, 0x0EC1A487u,
    0x7CB79093u, 0x6C7D9A4Fu, 0x5D23852Bu, 0x4DE98FF7u, 0x24C94FEFu, 0x34034533u,
    0x055D5A57u, 0x1597508Bu, 0x67E1649Fu, 0x772B6E43u, 0x46757127u, 0x56BF7BFBu,
    0x40A0CC24u, 0x506AC6F8u, 0x6134D99Cu, 0x71FED340u, 0x0388E754u, 0x1342ED88u,
    0x221CF2ECu, 0x32D6F830u, 0x0E239D52u, 0x1EE9978Eu, 0x2FB788EAu, 0x3F7D8236u,
    0x4D0BB622u, 0x5DC1BCFEu, 0x6C9FA39Au, 0x7C55A946u, 0x6A4A1E99u, 0x7A801445u,
    0x4BDE0B21u, 0x5B1401FDu, 0x296235E9u, 0x39A83F35u, 0x08F62051u, 0x183C2A8Du,
    0x388E754Au, 0x28447F96u, 0x191A60F2u, 0x09D06A2Eu, 0x7BA65E3Au, 0x6B6C54E6u,
    0x5A324B82u, 0x4AF8415Eu, 0x5CE7F681u, 0x4C2DFC5Du, 0x7D73E339u, 0x6DB9E9E5u,
    0x1FCFDDF1u, 0x0F05D72Du, 0x3E5BC849u, 0x2E91C295u, 0x1264A7F7u, 0x02AEAD2Bu,
    0x33F0B24Fu, 0x233AB893u, 0x514C8C87u, 0x4186865Bu, 0x70D8993Fu, 0x601293E3u,
    0x760D243Cu, 0x66C72EE0u, 0x57993184u, 0x47533B58u, 0x35250F4Cu, 0x25EF0590u,
    0x14B11AF4u, 0x047B1028u, 0x6D5BD030u, 0x7D91DAECu, 0x4CCFC588u, 0x5C05CF54u,
    0x2E73FB40u, 0x3EB9F19Cu, 0x0FE7EEF8u, 0x1F2DE424u, 0x093253FBu, 0x19F85927u,
    0x28A64643u, 0x386C4C9Fu, 0x4A1A788Bu, 0x5AD07257u, 0x6B8E6D33u, 0x7B4467EFu,
    0x47B1028Du, 0x577B0851u, 0x66251735u, 0x76EF1DE9u, 0x049929FDu, 0x14532321u,
    0x250D3C45u, 0x35C73699u, 0x23D88146u, 0x33128B9Au, 0x024C94FEu, 0x12869E22u,
    0x60F0AA36u, 0x703AA0EAu, 0x4164BF8Eu, 0x51AEB552u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceChunkMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChunkMixerSparse {
public:
    void add(const VoiceChunkMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChunkMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixerSparse> voices_;
};

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x10660CCAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA52F91CBu; k = (k << 16) | (k >> 16); k *= 0xFEDFC669u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9D26FC50u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA52F91CBu; t = (t << 16) | (t >> 16); t *= 0xFEDFC669u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTable: reflected CRC table for polynomial 0x7273E0D5.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x621FD3BEu, 0x20D866D7u, 0x42C7B569u, 0x41B0CDAEu, 0x23AF1E10u,
    0x6168AB79u, 0x037778C7u, 0x67865AF7u, 0x05998949u, 0x475E3C20u, 0x2541EF9Eu,
    0x26369759u, 0x442944E7u, 0x06EEF18Eu, 0x64F12230u, 0x2BEB7445u, 0x49F4A7FBu,
    0x0B331292u, 0x692CC12Cu, 0x6A5BB9EBu, 0x08446A55u, 0x4A83DF3Cu, 0x289C0C82u,
    0x4C6D2EB2u, 0x2E72FD0Cu, 0x6CB54865u, 0x0EAA9BDBu, 0x0DDDE31Cu, 0x6FC230A2u,
    0x2D0585CBu, 0x4F1A5675u, 0x57D6E88Au, 0x35C93B34u, 0x770E8E5Du, 0x15115DE3u,
    0x16662524u, 0x7479F69Au, 0x36BE43F3u, 0x54A1904Du, 0x3050B27Du, 0x524F61C3u,
    0x1088D4AAu, 0x72970714u, 0x71E07FD3u, 0x13FFAC6Du, 0x51381904u, 0x3327CABAu,
    0x7C3D9CCFu, 0x1E224F71u, 0x5CE5FA18u, 0x3EFA29A6u, 0x3D8D5161u, 0x5F9282DFu,
    0x1D5537B6u, 0x7F4AE408u, 0x1BBBC638u, 0x79A41586u, 0x3B63A0EFu, 0x597C7351u,
    0x5A0B0B96u, 0x3814D828u, 0x7AD36D41u, 0x18CCBEFFu, 0x4B4A10BFu, 0x2955C301u,
    0x6B927668u, 0x098DA5D6u, 0x0AFADD11u, 0x68E50EAFu, 0x2A22BBC6u, 0x483D6878u,
    0x2CCC4A48u, 0x4ED399F6u, 0x0C142C9Fu, 0x6E0BFF21u, 0x6D7C87E6u, 0x0F635458u,
    0x4DA4E131u, 0x2FBB328Fu, 0x60A164FAu, 0x02BEB744u, 0x4079022Du, 0x2266D193u,
    0x2111A954u, 0x430E7AEAu, 0x01C9CF83u, 0x63D61C3Du, 0x07273E0Du, 0x6538EDB3u,
    0x27FF58DAu, 0x45E08B64u, 0x4697F3A3u, 0x2488201Du, 0x664F9574u, 0x045046CAu,
    0x1C9CF835u, 0x7E832B8Bu, 0x3C449EE2u, 0x5E5B4D5Cu, 0x5D2C359Bu, 0x3F33E625u,
    0x7DF4534Cu, 0x1FEB80F2u, 0x7B1AA2C2u, 0x1905717Cu, 0x5BC2C415u, 0x39DD17ABu,
    0x3AAA6F6Cu, 0x58B5BCD2u, 0x1A7209BBu, 0x786DDA05u, 0x37778C70u, 0x55685FCEu,
    0x17AFEAA7u, 0x75B03919u, 0x76C741DEu, 0x14D89260u, 0x561F2709u, 0x3400F4B7u,
    0x50F1D687u, 0x32EE0539u, 0x7029B050u, 0x123663EEu, 0x11411B29u, 0x735EC897u,
    0x31997DFEu, 0x5386AE40u, 0x7273E0D5u, 0x106C336Bu, 0x52AB8602u, 0x30B455BCu,
    0x33C32D7Bu, 0x51DCFEC5u, 0x131B4BACu, 0x71049812u, 0x15F5BA22u, 0x77EA699Cu,
    0x352DDCF5u, 0x57320F4Bu, 0x5445778Cu, 0x365AA432u, 0x749D115Bu, 0x1682C2E5u,
    0x59989490u, 0x3B87472Eu, 0x7940F247u, 0x1B5F21F9u, 0x1828593Eu, 0x7A378A80u,
    0x38F03FE9u, 0x5AEFEC57u, 0x3E1ECE67u, 0x5C011DD9u, 0x1EC6A8B0u, 0x7CD97B0Eu,
    0x7FAE03C9u, 0x1DB1D077u, 0x5F76651Eu, 0x3D69B6A0u, 0x25A5085Fu, 0x47BADBE1u,
    0x057D6E88u, 0x6762BD36u, 0x6415C5F1u, 0x060A164Fu, 0x44CDA326u, 0x26D27098u,
    0x422352A8u, 0x203C8116u, 0x62FB347Fu, 0x00E4E7C1u, 0x03939F06u, 0x618C4CB8u,
    0x234BF9D1u, 0x41542A6Fu, 0x0E4E7C1Au, 0x6C51AFA4u, 0x2E961ACDu, 0x4C89C973u,
    0x4FFEB1B4u, 0x2DE1620Au, 0x6F26D763u, 0x0D3904DDu, 0x69C826EDu, 0x0BD7F553u,
    0x4910403Au, 0x2B0F9384u, 0x2878EB43u, 0x4A6738FDu, 0x08A08D94u, 0x6ABF5E2Au,
    0x3939F06Au, 0x5B2623D4u, 0x19E196BDu, 0x7BFE4503u, 0x78893DC4u, 0x1A96EE7Au,
    0x58515B13u, 0x3A4E88ADu, 0x5EBFAA9Du, 0x3CA07923u, 0x7E67CC4Au, 0x1C781FF4u,
    0x1F0F6733u, 0x7D10B48Du, 0x3FD701E4u, 0x5DC8D25Au, 0x12D2842Fu, 0x70CD5791u,
    0x320AE2F8u, 0x50153146u, 0x53624981u, 0x317D9A3Fu, 0x73BA2F56u, 0x11A5FCE8u,
    0x7554DED8u, 0x174B0D66u, 0x558CB80Fu, 0x37936BB1u, 0x34E41376u, 0x56FBC0C8u,
    0x143C75A1u, 0x7623A61Fu, 0x6EEF18E0u, 0x0CF0CB5Eu, 0x4E377E37u, 0x2C28AD89u,
    0x2F5FD54Eu, 0x4D4006F0u, 0x0F87B399u, 0x6D986027u, 0x09694217u, 0x6B7691A9u,
    0x29B124C0u, 0x4BAEF77Eu, 0x48D98FB9u, 0x2AC65C07u, 0x6801E96Eu, 0x0A1E3AD0u,
    0x45046CA5u, 0x271BBF1Bu, 0x65DC0A72u, 0x07C3D9CCu, 0x04B4A10Bu, 0x66AB72B5u,
    0x246CC7DCu, 0x46731462u, 0x22823652u, 0x409DE5ECu, 0x025A5085u, 0x6045833Bu,
    0x6332FBFCu, 0x012D2842u, 0x43EA9D2Bu, 0x21F54E95u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0x3A3F03AF.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x0E1342E2u, 0x1C2685C4u, 0x1235C726u, 0x384D0B88u, 0x365E496Au,
    0x246B8E4Cu, 0x2A78CCAEu, 0x04E4104Fu, 0x0AF752ADu, 0x18C2958Bu, 0x16D1D769u,
    0x3CA91BC7u, 0x32BA5925u, 0x208F9E03u, 0x2E9CDCE1u, 0x09C8209Eu, 0x07DB627Cu,
    0x15EEA55Au, 0x1BFDE7B8u, 0x31852B16u, 0x3F9669F4u, 0x2DA3AED2u, 0x23B0EC30u,
    0x0D2C30D1u, 0x033F7233u, 0x110AB515u, 0x1F19F7F7u, 0x35613B59u, 0x3B7279BBu,
    0x2947BE9Du, 0x2754FC7Fu, 0x1390413Cu, 0x1D8303DEu, 0x0FB6C4F8u, 0x01A5861Au,
    0x2BDD4AB4u, 0x25CE0856u, 0x37FBCF70u, 0x39E88D92u, 0x17745173u, 0x19671391u,
    0x0B52D4B7u, 0x05419655u, 0x2F395AFBu, 0x212A1819u, 0x331FDF3Fu, 0x3D0C9DDDu,
    0x1A5861A2u, 0x144B2340u, 0x067EE466u, 0x086DA684u, 0x22156A2Au, 0x2C0628C8u,
    0x3E33EFEEu, 0x3020AD0Cu, 0x1EBC71EDu, 0x10AF330Fu, 0x029AF429u, 0x0C89B6CBu,
    0x26F17A65u, 0x28E23887u, 0x3AD7FFA1u, 0x34C4BD43u, 0x27208278u, 0x2933C09Au,
    0x3B0607BCu, 0x3515455Eu, 0x1F6D89F0u, 0x117ECB12u, 0x034B0C34u, 0x0D584ED6u,
    0x23C49237u, 0x2DD7D0D5u, 0x3FE217F3u, 0x31F15511u, 0x1B8999BFu, 0x159ADB5Du,
    0x07AF1C7Bu, 0x09BC5E99u, 0x2EE8A2E6u, 0x20FBE004u, 0x32CE2722u, 0x3CDD65C0u,
    0x16A5A96Eu, 0x18B6EB8Cu, 0x0A832CAAu, 0x04906E48u, 0x2A0CB2A9u, 0x241FF04Bu,
    0x362A376Du, 0x3839758Fu, 0x1241B921u, 0x1C52FBC3u, 0x0E673CE5u, 0x00747E07u,
    0x34B0C344u, 0x3AA381A6u, 0x28964680u, 0x26850462u, 0x0CFDC8CCu, 0x02EE8A2Eu,
    0x10DB4D08u, 0x1EC80FEAu, 0x3054D30Bu, 0x3E4791E9u, 0x2C7256CFu, 0x2261142Du,
    0x0819D883u, 0x060A9A61u, 0x143F5D47u, 0x1A2C1FA5u, 0x3D78E3DAu, 0x336BA138u,
    0x215E661Eu, 0x2F4D24FCu, 0x0535E852u, 0x0B26AAB0u, 0x19136D96u, 0x17002F74u,
    0x399CF395u, 0x378FB177u, 0x25BA7651u, 0x2BA934B3u, 0x01D1F81Du, 0x0FC2BAFFu,
    0x1DF77DD9u, 0x13E43F3Bu, 0x3A3F03AFu, 0x342C414Du, 0x2619866Bu, 0x280AC489u,
    0x02720827u, 0x0C614AC5u, 0x1E548DE3u, 0x1047CF01u, 0x3EDB13E0u, 0x30C85102u,
    0x22FD9624u, 0x2CEED4C6u, 0x06961868u, 0x08855A8Au, 0x1AB09DACu, 0x14A3DF4Eu,
    0x33F72331u, 0x3DE461D3u, 0x2FD1A6F5u, 0x21C2E417u, 0x0BBA28B9u, 0x05A96A5Bu,
    0x179CAD7Du, 0x198FEF9Fu, 0x3713337Eu, 0x3900719Cu, 0x2B35B6BAu, 0x2526F458u,
    0x0F5E38F6u, 0x014D7A14u, 0x1378BD32u, 0x1D6BFFD0u, 0x29AF4293u, 0x27BC0071u,
    0x3589C757u, 0x3B9A85B5u, 0x11E2491Bu, 0x1FF10BF9u, 0x0DC4CCDFu, 0x03D78E3Du,
    0x2D4B52DCu, 0x2358103Eu, 0x316DD718u, 0x3F7E95FAu, 0x15065954u, 0x1B151BB6u,
    0x0920DC90u, 0x07339E72u, 0x2067620Du, 0x2E7420EFu, 0x3C41E7C9u, 0x3252A52Bu,
    0x182A6985u, 0x16392B67u, 0x040CEC41u, 0x0A1FAEA3u, 0x24837242u, 0x2A9030A0u,
    0x38A5F786u, 0x36B6B564u, 0x1CCE79CAu, 0x12DD3B28u, 0x00E8FC0Eu, 0x0EFBBEECu,
    0x1D1F81D7u, 0x130CC335u, 0x01390413u, 0x0F2A46F1u, 0x25528A5Fu, 0x2B41C8BDu,
    0x39740F9Bu, 0x37674D79u, 0x19FB9198u, 0x17E8D37Au, 0x05DD145Cu, 0x0BCE56BEu,
    0x21B69A10u, 0x2FA5D8F2u, 0x3D901FD4u, 0x33835D36u, 0x14D7A149u, 0x1AC4E3ABu,
    0x08F1248Du, 0x06E2666Fu, 0x2C9AAAC1u, 0x2289E823u, 0x30BC2F05u, 0x3EAF6DE7u,
    0x1033B106u, 0x1E20F3E4u, 0x0C1534C2u, 0x02067620u, 0x287EBA8Eu, 0x266DF86Cu,
    0x34583F4Au, 0x3A4B7DA8u, 0x0E8FC0EBu, 0x009C8209u, 0x12A9452Fu, 0x1CBA07CDu,
    0x36C2CB63u, 0x38D18981u, 0x2AE44EA7u, 0x24F70C45u, 0x0A6BD0A4u, 0x04789246u,
    0x164D5560u, 0x185E1782u, 0x3226DB2Cu, 0x3C3599CEu, 0x2E005EE8u, 0x20131C0Au,
    0x0747E075u, 0x0954A297u, 0x1B6165B1u, 0x15722753u, 0x3F0AEBFDu, 0x3119A91Fu,
    0x232C6E39u, 0x2D3F2CDBu, 0x03A3F03Au, 0x0DB0B2D8u, 0x1F8575FEu, 0x1196371Cu,
    0x3BEEFBB2u, 0x35FDB950u, 0x27C87E76u, 0x29DB3C94u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkShared: ring of formatted log records; oldest overwritten when full.
class GlyphSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TileStore {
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

// TileTableMt: reflected CRC table for polynomial 0xC9033971.
static const uint32_t kTileTableMt[256] = {
    0x00000000u, 0xD84D7E94u, 0x229C8FCBu, 0xFAD1F15Fu, 0x45391F96u, 0x9D746102u,
    0x67A5905Du, 0xBFE8EEC9u, 0x8A723F2Cu, 0x523F41B8u, 0xA8EEB0E7u, 0x70A3CE73u,
    0xCF4B20BAu, 0x17065E2Eu, 0xEDD7AF71u, 0x359AD1E5u, 0x86E20CBBu, 0x5EAF722Fu,
    0xA47E8370u, 0x7C33FDE4u, 0xC3DB132Du, 0x1B966DB9u, 0xE1479CE6u, 0x390AE272u,
    0x0C903397u, 0xD4DD4D03u, 0x2E0CBC5Cu, 0xF641C2C8u, 0x49A92C01u, 0x91E45295u,
    0x6B35A3CAu, 0xB378DD5Eu, 0x9FC26B95u, 0x478F1501u, 0xBD5EE45Eu, 0x65139ACAu,
    0xDAFB7403u, 0x02B60A97u, 0xF867FBC8u, 0x202A855Cu, 0x15B054B9u, 0xCDFD2A2Du,
    0x372CDB72u, 0xEF61A5E6u, 0x50894B2Fu, 0x88C435BBu, 0x7215C4E4u, 0xAA58BA70u,
    0x1920672Eu, 0xC16D19BAu, 0x3BBCE8E5u, 0xE3F19671u, 0x5C1978B8u, 0x8454062Cu,
    0x7E85F773u, 0xA6C889E7u, 0x93525802u, 0x4B1F2696u, 0xB1CED7C9u, 0x6983A95Du,
    0xD66B4794u, 0x0E263900u, 0xF4F7C85Fu, 0x2CBAB6CBu, 0xAD82A5C9u, 0x75CFDB5Du,
    0x8F1E2A02u, 0x57535496u, 0xE8BBBA5Fu, 0x30F6C4CBu, 0xCA273594u, 0x126A4B00u,
    0x27F09AE5u, 0xFFBDE471u, 0x056C152Eu, 0xDD216BBAu, 0x62C98573u, 0xBA84FBE7u,
    0x40550AB8u, 0x9818742Cu, 0x2B60A972u, 0xF32DD7E6u, 0x09FC26B9u, 0xD1B1582Du,
    0x6E59B6E4u, 0xB614C870u, 0x4CC5392Fu, 0x948847BBu, 0xA112965Eu, 0x795FE8CAu,
    0x838E1995u, 0x5BC36701u, 0xE42B89C8u, 0x3C66F75Cu, 0xC6B70603u, 0x1EFA7897u,
    0x3240CE5Cu, 0xEA0DB0C8u, 0x10DC4197u, 0xC8913F03u, 0x7779D1CAu, 0xAF34AF5Eu,
    0x55E55E01u, 0x8DA82095u, 0xB832F170u, 0x607F8FE4u, 0x9AAE7EBBu, 0x42E3002Fu,
    0xFD0BEEE6u, 0x25469072u, 0xDF97612Du, 0x07DA1FB9u, 0xB4A2C2E7u, 0x6CEFBC73u,
    0x963E4D2Cu, 0x4E7333B8u, 0xF19BDD71u, 0x29D6A3E5u, 0xD30752BAu, 0x0B4A2C2Eu,
    0x3ED0FDCBu, 0xE69D835Fu, 0x1C4C7200u, 0xC4010C94u, 0x7BE9E25Du, 0xA3A49CC9u,
    0x59756D96u, 0x81381302u, 0xC9033971u, 0x114E47E5u, 0xEB9FB6BAu, 0x33D2C82Eu,
    0x8C3A26E7u, 0x54775873u, 0xAEA6A92Cu, 0x76EBD7B8u, 0x4371065Du, 0x9B3C78C9u,
    0x61ED8996u, 0xB9A0F702u, 0x064819CBu, 0xDE05675Fu, 0x24D49600u, 0xFC99E894u,
    0x4FE135CAu, 0x97AC4B5Eu, 0x6D7DBA01u, 0xB530C495u, 0x0AD82A5Cu, 0xD29554C8u,
    0x2844A597u, 0xF009DB03u, 0xC5930AE6u, 0x1DDE7472u, 0xE70F852Du, 0x3F42FBB9u,
    0x80AA1570u, 0x58E76BE4u, 0xA2369ABBu, 0x7A7BE42Fu, 0x56C152E4u, 0x8E8C2C70u,
    0x745DDD2Fu, 0xAC10A3BBu, 0x13F84D72u, 0xCBB533E6u, 0x3164C2B9u, 0xE929BC2Du,
    0xDCB36DC8u, 0x04FE135Cu, 0xFE2FE203u, 0x26629C97u, 0x998A725Eu, 0x41C70CCAu,
    0xBB16FD95u, 0x635B8301u, 0xD0235E5Fu, 0x086E20CBu, 0xF2BFD194u, 0x2AF2AF00u,
    0x951A41C9u, 0x4D573F5Du, 0xB786CE02u, 0x6FCBB096u, 0x5A516173u, 0x821C1FE7u,
    0x78CDEEB8u, 0xA080902Cu, 0x1F687EE5u, 0xC7250071u, 0x3DF4F12Eu, 0xE5B98FBAu,
    0x64819CB8u, 0xBCCCE22Cu, 0x461D1373u, 0x9E506DE7u, 0x21B8832Eu, 0xF9F5FDBAu,
    0x03240CE5u, 0xDB697271u, 0xEEF3A394u, 0x36BEDD00u, 0xCC6F2C5Fu, 0x142252CBu,
    0xABCABC02u, 0x7387C296u, 0x895633C9u, 0x511B4D5Du, 0xE2639003u, 0x3A2EEE97u,
    0xC0FF1FC8u, 0x18B2615Cu, 0xA75A8F95u, 0x7F17F101u, 0x85C6005Eu, 0x5D8B7ECAu,
    0x6811AF2Fu, 0xB05CD1BBu, 0x4A8D20E4u, 0x92C05E70u, 0x2D28B0B9u, 0xF565CE2Du,
    0x0FB43F72u, 0xD7F941E6u, 0xFB43F72Du, 0x230E89B9u, 0xD9DF78E6u, 0x01920672u,
    0xBE7AE8BBu, 0x6637962Fu, 0x9CE66770u, 0x44AB19E4u, 0x7131C801u, 0xA97CB695u,
    0x53AD47CAu, 0x8BE0395Eu, 0x3408D797u, 0xEC45A903u, 0x1694585Cu, 0xCED926C8u,
    0x7DA1FB96u, 0xA5EC8502u, 0x5F3D745Du, 0x87700AC9u, 0x3898E400u, 0xE0D59A94u,
    0x1A046BCBu, 0xC249155Fu, 0xF7D3C4BAu, 0x2F9EBA2Eu, 0xD54F4B71u, 0x0D0235E5u,
    0xB2EADB2Cu, 0x6AA7A5B8u, 0x907654E7u, 0x483B2A73u,
};
inline uint32_t crcTileTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TokenState : uint16_t {
    Occluded = 0,
    Late = 2,
    Sequenced = 3,
    Ducked = 12,
    Kinematic = 16,
    Idle = 10,
    Interpolated = 24,
    Active = 7,
    Predicted = 32,
    Static = 36,
    Dynamic = 40,
    Shared = 44,
    Acked = 13,
    Queued = 26,
    Ordered = 14,
    Lost = 60,
    Faded = 17,
    Culled = 18,
    Trigger = 19,
    None = 38,
    Draining = 41,
    Closed = 21,
    Unique = 88,
    Evicted = 46,
    Resident = 25,
    Retired = 50,
    Dirty = 27,
    Reliable = 108,
    Visible = 28,
    Open = 29
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Occluded: return "Occluded";
        case TokenState::Late: return "Late";
        case TokenState::Sequenced: return "Sequenced";
        case TokenState::Ducked: return "Ducked";
        case TokenState::Kinematic: return "Kinematic";
        case TokenState::Idle: return "Idle";
        case TokenState::Interpolated: return "Interpolated";
        case TokenState::Active: return "Active";
        case TokenState::Predicted: return "Predicted";
        case TokenState::Static: return "Static";
        case TokenState::Dynamic: return "Dynamic";
        case TokenState::Shared: return "Shared";
        case TokenState::Acked: return "Acked";
        case TokenState::Queued: return "Queued";
        case TokenState::Ordered: return "Ordered";
        case TokenState::Lost: return "Lost";
        case TokenState::Faded: return "Faded";
        case TokenState::Culled: return "Culled";
        case TokenState::Trigger: return "Trigger";
        case TokenState::None: return "None";
        case TokenState::Draining: return "Draining";
        case TokenState::Closed: return "Closed";
        case TokenState::Unique: return "Unique";
        case TokenState::Evicted: return "Evicted";
        case TokenState::Resident: return "Resident";
        case TokenState::Retired: return "Retired";
        case TokenState::Dirty: return "Dirty";
        case TokenState::Reliable: return "Reliable";
        case TokenState::Visible: return "Visible";
        case TokenState::Open: return "Open";
    }
    return "?";
}

} // namespace ath::audio
