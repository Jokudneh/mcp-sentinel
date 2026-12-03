// src/audio/cues/slot_writer_039e.cpp
// ath engine 41.30-beta -- audio/cues
#include <array>
#include <memory>
#include <cstring>
#include <atomic>
#include <mutex>
#include "ath/net/bucket_writer_0bc2.h"

namespace ath::audio {

static constexpr const char* kBuild_039e = "41.30-beta";

// TileWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TileWindow {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelSinkLite: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellQueueSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class CellQueueSparse {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelMixerPacked: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixerPacked {
public:
    void add(const VoicePixelMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixerPacked> voices_;
};

// EpochWriterOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class EpochWriterOrdered {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashChunkMixShared(const void* data, size_t n, uint32_t seed = 0x8E65DB87u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A657DFFu; k = (k << 16) | (k >> 16); k *= 0xA372258Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x26706171u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A657DFFu; t = (t << 16) | (t >> 16); t *= 0xA372258Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandTable: reflected CRC table for polynomial 0xEF4726C1.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x5A776784u, 0xB4EECF08u, 0xEE99A88Cu, 0xB753D393u, 0xED24B417u,
    0x03BD1C9Bu, 0x59CA7B1Fu, 0xB029EAA5u, 0xEA5E8D21u, 0x04C725ADu, 0x5EB04229u,
    0x077A3936u, 0x5D0D5EB2u, 0xB394F63Eu, 0xE9E391BAu, 0xBEDD98C9u, 0xE4AAFF4Du,
    0x0A3357C1u, 0x50443045u, 0x098E4B5Au, 0x53F92CDEu, 0xBD608452u, 0xE717E3D6u,
    0x0EF4726Cu, 0x548315E8u, 0xBA1ABD64u, 0xE06DDAE0u, 0xB9A7A1FFu, 0xE3D0C67Bu,
    0x0D496EF7u, 0x573E0973u, 0xA3357C11u, 0xF9421B95u, 0x17DBB319u, 0x4DACD49Du,
    0x1466AF82u, 0x4E11C806u, 0xA088608Au, 0xFAFF070Eu, 0x131C96B4u, 0x496BF130u,
    0xA7F259BCu, 0xFD853E38u, 0xA44F4527u, 0xFE3822A3u, 0x10A18A2Fu, 0x4AD6EDABu,
    0x1DE8E4D8u, 0x479F835Cu, 0xA9062BD0u, 0xF3714C54u, 0xAABB374Bu, 0xF0CC50CFu,
    0x1E55F843u, 0x44229FC7u, 0xADC10E7Du, 0xF7B669F9u, 0x192FC175u, 0x4358A6F1u,
    0x1A92DDEEu, 0x40E5BA6Au, 0xAE7C12E6u, 0xF40B7562u, 0x98E4B5A1u, 0xC293D225u,
    0x2C0A7AA9u, 0x767D1D2Du, 0x2FB76632u, 0x75C001B6u, 0x9B59A93Au, 0xC12ECEBEu,
    0x28CD5F04u, 0x72BA3880u, 0x9C23900Cu, 0xC654F788u, 0x9F9E8C97u, 0xC5E9EB13u,
    0x2B70439Fu, 0x7107241Bu, 0x26392D68u, 0x7C4E4AECu, 0x92D7E260u, 0xC8A085E4u,
    0x916AFEFBu, 0xCB1D997Fu, 0x258431F3u, 0x7FF35677u, 0x9610C7CDu, 0xCC67A049u,
    0x22FE08C5u, 0x78896F41u, 0x2143145Eu, 0x7B3473DAu, 0x95ADDB56u, 0xCFDABCD2u,
    0x3BD1C9B0u, 0x61A6AE34u, 0x8F3F06B8u, 0xD548613Cu, 0x8C821A23u, 0xD6F57DA7u,
    0x386CD52Bu, 0x621BB2AFu, 0x8BF82315u, 0xD18F4491u, 0x3F16EC1Du, 0x65618B99u,
    0x3CABF086u, 0x66DC9702u, 0x88453F8Eu, 0xD232580Au, 0x850C5179u, 0xDF7B36FDu,
    0x31E29E71u, 0x6B95F9F5u, 0x325F82EAu, 0x6828E56Eu, 0x86B14DE2u, 0xDCC62A66u,
    0x3525BBDCu, 0x6F52DC58u, 0x81CB74D4u, 0xDBBC1350u, 0x8276684Fu, 0xD8010FCBu,
    0x3698A747u, 0x6CEFC0C3u, 0xEF4726C1u, 0xB5304145u, 0x5BA9E9C9u, 0x01DE8E4Du,
    0x5814F552u, 0x026392D6u, 0xECFA3A5Au, 0xB68D5DDEu, 0x5F6ECC64u, 0x0519ABE0u,
    0xEB80036Cu, 0xB1F764E8u, 0xE83D1FF7u, 0xB24A7873u, 0x5CD3D0FFu, 0x06A4B77Bu,
    0x519ABE08u, 0x0BEDD98Cu, 0xE5747100u, 0xBF031684u, 0xE6C96D9Bu, 0xBCBE0A1Fu,
    0x5227A293u, 0x0850C517u, 0xE1B354ADu, 0xBBC43329u, 0x555D9BA5u, 0x0F2AFC21u,
    0x56E0873Eu, 0x0C97E0BAu, 0xE20E4836u, 0xB8792FB2u, 0x4C725AD0u, 0x16053D54u,
    0xF89C95D8u, 0xA2EBF25Cu, 0xFB218943u, 0xA156EEC7u, 0x4FCF464Bu, 0x15B821CFu,
    0xFC5BB075u, 0xA62CD7F1u, 0x48B57F7Du, 0x12C218F9u, 0x4B0863E6u, 0x117F0462u,
    0xFFE6ACEEu, 0xA591CB6Au, 0xF2AFC219u, 0xA8D8A59Du, 0x46410D11u, 0x1C366A95u,
    0x45FC118Au, 0x1F8B760Eu, 0xF112DE82u, 0xAB65B906u, 0x428628BCu, 0x18F14F38u,
    0xF668E7B4u, 0xAC1F8030u, 0xF5D5FB2Fu, 0xAFA29CABu, 0x413B3427u, 0x1B4C53A3u,
    0x77A39360u, 0x2DD4F4E4u, 0xC34D5C68u, 0x993A3BECu, 0xC0F040F3u, 0x9A872777u,
    0x741E8FFBu, 0x2E69E87Fu, 0xC78A79C5u, 0x9DFD1E41u, 0x7364B6CDu, 0x2913D149u,
    0x70D9AA56u, 0x2AAECDD2u, 0xC437655Eu, 0x9E4002DAu, 0xC97E0BA9u, 0x93096C2Du,
    0x7D90C4A1u, 0x27E7A325u, 0x7E2DD83Au, 0x245ABFBEu, 0xCAC31732u, 0x90B470B6u,
    0x7957E10Cu, 0x23208688u, 0xCDB92E04u, 0x97CE4980u, 0xCE04329Fu, 0x9473551Bu,
    0x7AEAFD97u, 0x209D9A13u, 0xD496EF71u, 0x8EE188F5u, 0x60782079u, 0x3A0F47FDu,
    0x63C53CE2u, 0x39B25B66u, 0xD72BF3EAu, 0x8D5C946Eu, 0x64BF05D4u, 0x3EC86250u,
    0xD051CADCu, 0x8A26AD58u, 0xD3ECD647u, 0x899BB1C3u, 0x6702194Fu, 0x3D757ECBu,
    0x6A4B77B8u, 0x303C103Cu, 0xDEA5B8B0u, 0x84D2DF34u, 0xDD18A42Bu, 0x876FC3AFu,
    0x69F66B23u, 0x33810CA7u, 0xDA629D1Du, 0x8015FA99u, 0x6E8C5215u, 0x34FB3591u,
    0x6D314E8Eu, 0x3746290Au, 0xD9DF8186u, 0x83A8E602u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
