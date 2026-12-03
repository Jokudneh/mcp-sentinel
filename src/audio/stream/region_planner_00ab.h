// src/audio/stream/region_planner_00ab.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <algorithm>
#include <atomic>
#include <thread>
#include <memory>
#include <utility>
#include <cstring>
#include <vector>
#include <condition_variable>
#include "ath/ui/frame_buffer_02cd.h"
#include "ath/ui/frame_pool_0693.h"

namespace ath::audio {

static constexpr const char* kBuild_00ab = "41.30-beta";

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xF75A5256u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F1A4EF7u; k = (k << 11) | (k >> 21); k *= 0x7AED3E43u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF51D7569u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F1A4EF7u; t = (t << 11) | (t >> 21); t *= 0x7AED3E43u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoicePlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class VoicePlanner {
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x01435D00u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x609CBA7Fu; k = (k << 16) | (k >> 16); k *= 0x937E11A7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x68191FC0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x609CBA7Fu; t = (t << 16) | (t >> 16); t *= 0x937E11A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceRegionMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixer {
public:
    void add(const VoiceRegionMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixer> voices_;
};

// AnchorMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// PixelTable: reflected CRC table for polynomial 0x683F3AD5.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x7D066872u, 0x2A72A54Fu, 0x5774CD3Du, 0x54E54A9Eu, 0x29E322ECu,
    0x7E97EFD1u, 0x039187A3u, 0x79B4E097u, 0x04B288E5u, 0x53C645D8u, 0x2EC02DAAu,
    0x2D51AA09u, 0x5057C27Bu, 0x07230F46u, 0x7A256734u, 0x2317B485u, 0x5E11DCF7u,
    0x096511CAu, 0x746379B8u, 0x77F2FE1Bu, 0x0AF49669u, 0x5D805B54u, 0x20863326u,
    0x5AA35412u, 0x27A53C60u, 0x70D1F15Du, 0x0DD7992Fu, 0x0E461E8Cu, 0x734076FEu,
    0x2434BBC3u, 0x5932D3B1u, 0x462F690Au, 0x3B290178u, 0x6C5DCC45u, 0x115BA437u,
    0x12CA2394u, 0x6FCC4BE6u, 0x38B886DBu, 0x45BEEEA9u, 0x3F9B899Du, 0x429DE1EFu,
    0x15E92CD2u, 0x68EF44A0u, 0x6B7EC303u, 0x1678AB71u, 0x410C664Cu, 0x3C0A0E3Eu,
    0x6538DD8Fu, 0x183EB5FDu, 0x4F4A78C0u, 0x324C10B2u, 0x31DD9711u, 0x4CDBFF63u,
    0x1BAF325Eu, 0x66A95A2Cu, 0x1C8C3D18u, 0x618A556Au, 0x36FE9857u, 0x4BF8F025u,
    0x48697786u, 0x356F1FF4u, 0x621BD2C9u, 0x1F1DBABBu, 0x5C20A7BFu, 0x2126CFCDu,
    0x765202F0u, 0x0B546A82u, 0x08C5ED21u, 0x75C38553u, 0x22B7486Eu, 0x5FB1201Cu,
    0x25944728u, 0x58922F5Au, 0x0FE6E267u, 0x72E08A15u, 0x71710DB6u, 0x0C7765C4u,
    0x5B03A8F9u, 0x2605C08Bu, 0x7F37133Au, 0x02317B48u, 0x5545B675u, 0x2843DE07u,
    0x2BD259A4u, 0x56D431D6u, 0x01A0FCEBu, 0x7CA69499u, 0x0683F3ADu, 0x7B859BDFu,
    0x2CF156E2u, 0x51F73E90u, 0x5266B933u, 0x2F60D141u, 0x78141C7Cu, 0x0512740Eu,
    0x1A0FCEB5u, 0x6709A6C7u, 0x307D6BFAu, 0x4D7B0388u, 0x4EEA842Bu, 0x33ECEC59u,
    0x64982164u, 0x199E4916u, 0x63BB2E22u, 0x1EBD4650u, 0x49C98B6Du, 0x34CFE31Fu,
    0x375E64BCu, 0x4A580CCEu, 0x1D2CC1F3u, 0x602AA981u, 0x39187A30u, 0x441E1242u,
    0x136ADF7Fu, 0x6E6CB70Du, 0x6DFD30AEu, 0x10FB58DCu, 0x478F95E1u, 0x3A89FD93u,
    0x40AC9AA7u, 0x3DAAF2D5u, 0x6ADE3FE8u, 0x17D8579Au, 0x1449D039u, 0x694FB84Bu,
    0x3E3B7576u, 0x433D1D04u, 0x683F3AD5u, 0x153952A7u, 0x424D9F9Au, 0x3F4BF7E8u,
    0x3CDA704Bu, 0x41DC1839u, 0x16A8D504u, 0x6BAEBD76u, 0x118BDA42u, 0x6C8DB230u,
    0x3BF97F0Du, 0x46FF177Fu, 0x456E90DCu, 0x3868F8AEu, 0x6F1C3593u, 0x121A5DE1u,
    0x4B288E50u, 0x362EE622u, 0x615A2B1Fu, 0x1C5C436Du, 0x1FCDC4CEu, 0x62CBACBCu,
    0x35BF6181u, 0x48B909F3u, 0x329C6EC7u, 0x4F9A06B5u, 0x18EECB88u, 0x65E8A3FAu,
    0x66792459u, 0x1B7F4C2Bu, 0x4C0B8116u, 0x310DE964u, 0x2E1053DFu, 0x53163BADu,
    0x0462F690u, 0x79649EE2u, 0x7AF51941u, 0x07F37133u, 0x5087BC0Eu, 0x2D81D47Cu,
    0x57A4B348u, 0x2AA2DB3Au, 0x7DD61607u, 0x00D07E75u, 0x0341F9D6u, 0x7E4791A4u,
    0x29335C99u, 0x543534EBu, 0x0D07E75Au, 0x70018F28u, 0x27754215u, 0x5A732A67u,
    0x59E2ADC4u, 0x24E4C5B6u, 0x7390088Bu, 0x0E9660F9u, 0x74B307CDu, 0x09B56FBFu,
    0x5EC1A282u, 0x23C7CAF0u, 0x20564D53u, 0x5D502521u, 0x0A24E81Cu, 0x7722806Eu,
    0x341F9D6Au, 0x4919F518u, 0x1E6D3825u, 0x636B5057u, 0x60FAD7F4u, 0x1DFCBF86u,
    0x4A8872BBu, 0x378E1AC9u, 0x4DAB7DFDu, 0x30AD158Fu, 0x67D9D8B2u, 0x1ADFB0C0u,
    0x194E3763u, 0x64485F11u, 0x333C922Cu, 0x4E3AFA5Eu, 0x170829EFu, 0x6A0E419Du,
    0x3D7A8CA0u, 0x407CE4D2u, 0x43ED6371u, 0x3EEB0B03u, 0x699FC63Eu, 0x1499AE4Cu,
    0x6EBCC978u, 0x13BAA10Au, 0x44CE6C37u, 0x39C80445u, 0x3A5983E6u, 0x475FEB94u,
    0x102B26A9u, 0x6D2D4EDBu, 0x7230F460u, 0x0F369C12u, 0x5842512Fu, 0x2544395Du,
    0x26D5BEFEu, 0x5BD3D68Cu, 0x0CA71BB1u, 0x71A173C3u, 0x0B8414F7u, 0x76827C85u,
    0x21F6B1B8u, 0x5CF0D9CAu, 0x5F615E69u, 0x2267361Bu, 0x7513FB26u, 0x08159354u,
    0x512740E5u, 0x2C212897u, 0x7B55E5AAu, 0x06538DD8u, 0x05C20A7Bu, 0x78C46209u,
    0x2FB0AF34u, 0x52B6C746u, 0x2893A072u, 0x5595C800u, 0x02E1053Du, 0x7FE76D4Fu,
    0x7C76EAECu, 0x0170829Eu, 0x56044FA3u, 0x2B0227D1u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TilePlannerLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TilePlannerLinear {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenMixerMt: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerMt {
public:
    void add(const VoiceTokenMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerMt> voices_;
};

// TicketMixerLocal: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTicketMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TicketMixerLocal {
public:
    void add(const VoiceTicketMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTicketMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixerLocal> voices_;
};

// HandleIndexMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class HandleIndexMt {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class NodeStore {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
