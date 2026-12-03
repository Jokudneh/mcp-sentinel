// src/audio/cues/packet_store_05d5.inl
// ath engine 41.30-beta -- audio/cues
#include <condition_variable>
#include <new>
#include <atomic>
#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <string>
#include <cstdlib>
#include <cstddef>

namespace ath::audio {

static constexpr const char* kBuild_05d5 = "41.30-beta";

// AnchorAllocatorLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class AnchorAllocatorLinear {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelMixerOrdered: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixerOrdered {
public:
    void add(const VoiceChannelMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixerOrdered> voices_;
};

inline uint32_t hashEntryMixLite(const void* data, size_t n, uint32_t seed = 0xF4BDE1FFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A8FAF9Bu; k = (k << 15) | (k >> 17); k *= 0x18A97193u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDA4A97ABu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A8FAF9Bu; t = (t << 15) | (t >> 17); t *= 0x18A97193u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenModeLocal : uint16_t {
    Interpolated = 0,
    Reliable = 2,
    Ordered = 8,
    OneShot = 3,
    Static = 4,
    Stalled = 20,
    Pending = 6,
    Dirty = 7,
    Kinematic = 32,
    Muted = 36,
    Closed = 40,
    Open = 22,
    Awake = 12,
    Occluded = 13,
    Resolved = 56,
    Authoritative = 15,
    Queued = 64,
    Sequenced = 17,
    Shared = 72,
    Visible = 76,
    Sleeping = 80
};
inline const char* toString(TokenModeLocal v) {
    switch (v) {
        case TokenModeLocal::Interpolated: return "Interpolated";
        case TokenModeLocal::Reliable: return "Reliable";
        case TokenModeLocal::Ordered: return "Ordered";
        case TokenModeLocal::OneShot: return "OneShot";
        case TokenModeLocal::Static: return "Static";
        case TokenModeLocal::Stalled: return "Stalled";
        case TokenModeLocal::Pending: return "Pending";
        case TokenModeLocal::Dirty: return "Dirty";
        case TokenModeLocal::Kinematic: return "Kinematic";
        case TokenModeLocal::Muted: return "Muted";
        case TokenModeLocal::Closed: return "Closed";
        case TokenModeLocal::Open: return "Open";
        case TokenModeLocal::Awake: return "Awake";
        case TokenModeLocal::Occluded: return "Occluded";
        case TokenModeLocal::Resolved: return "Resolved";
        case TokenModeLocal::Authoritative: return "Authoritative";
        case TokenModeLocal::Queued: return "Queued";
        case TokenModeLocal::Sequenced: return "Sequenced";
        case TokenModeLocal::Shared: return "Shared";
        case TokenModeLocal::Visible: return "Visible";
        case TokenModeLocal::Sleeping: return "Sleeping";
    }
    return "?";
}

// HandleMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerStable {
public:
    void add(const VoiceHandleMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerStable> voices_;
};

inline uint32_t hashHandleMixLite(const void* data, size_t n, uint32_t seed = 0x31619036u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBA8BBA5Bu; k = (k << 15) | (k >> 17); k *= 0x4989FF39u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1080EA5Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBA8BBA5Bu; t = (t << 15) | (t >> 17); t *= 0x4989FF39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardMixerShared: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceShardMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixerShared {
public:
    void add(const VoiceShardMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixerShared> voices_;
};

// PacketTable: reflected CRC table for polynomial 0x5AE0B2EF.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x4D86DDFAu, 0x2ECCDE2Bu, 0x634A03D1u, 0x5D99BC56u, 0x101F61ACu,
    0x7355627Du, 0x3ED3BF87u, 0x0EF21D73u, 0x4374C089u, 0x203EC358u, 0x6DB81EA2u,
    0x536BA125u, 0x1EED7CDFu, 0x7DA77F0Eu, 0x3021A2F4u, 0x1DE43AE6u, 0x5062E71Cu,
    0x3328E4CDu, 0x7EAE3937u, 0x407D86B0u, 0x0DFB5B4Au, 0x6EB1589Bu, 0x23378561u,
    0x13162795u, 0x5E90FA6Fu, 0x3DDAF9BEu, 0x705C2444u, 0x4E8F9BC3u, 0x03094639u,
    0x604345E8u, 0x2DC59812u, 0x3BC875CCu, 0x764EA836u, 0x1504ABE7u, 0x5882761Du,
    0x6651C99Au, 0x2BD71460u, 0x489D17B1u, 0x051BCA4Bu, 0x353A68BFu, 0x78BCB545u,
    0x1BF6B694u, 0x56706B6Eu, 0x68A3D4E9u, 0x25250913u, 0x466F0AC2u, 0x0BE9D738u,
    0x262C4F2Au, 0x6BAA92D0u, 0x08E09101u, 0x45664CFBu, 0x7BB5F37Cu, 0x36332E86u,
    0x55792D57u, 0x18FFF0ADu, 0x28DE5259u, 0x65588FA3u, 0x06128C72u, 0x4B945188u,
    0x7547EE0Fu, 0x38C133F5u, 0x5B8B3024u, 0x160DEDDEu, 0x7790EB98u, 0x3A163662u,
    0x595C35B3u, 0x14DAE849u, 0x2A0957CEu, 0x678F8A34u, 0x04C589E5u, 0x4943541Fu,
    0x7962F6EBu, 0x34E42B11u, 0x57AE28C0u, 0x1A28F53Au, 0x24FB4ABDu, 0x697D9747u,
    0x0A379496u, 0x47B1496Cu, 0x6A74D17Eu, 0x27F20C84u, 0x44B80F55u, 0x093ED2AFu,
    0x37ED6D28u, 0x7A6BB0D2u, 0x1921B303u, 0x54A76EF9u, 0x6486CC0Du, 0x290011F7u,
    0x4A4A1226u, 0x07CCCFDCu, 0x391F705Bu, 0x7499ADA1u, 0x17D3AE70u, 0x5A55738Au,
    0x4C589E54u, 0x01DE43AEu, 0x6294407Fu, 0x2F129D85u, 0x11C12202u, 0x5C47FFF8u,
    0x3F0DFC29u, 0x728B21D3u, 0x42AA8327u, 0x0F2C5EDDu, 0x6C665D0Cu, 0x21E080F6u,
    0x1F333F71u, 0x52B5E28Bu, 0x31FFE15Au, 0x7C793CA0u, 0x51BCA4B2u, 0x1C3A7948u,
    0x7F707A99u, 0x32F6A763u, 0x0C2518E4u, 0x41A3C51Eu, 0x22E9C6CFu, 0x6F6F1B35u,
    0x5F4EB9C1u, 0x12C8643Bu, 0x718267EAu, 0x3C04BA10u, 0x02D70597u, 0x4F51D86Du,
    0x2C1BDBBCu, 0x619D0646u, 0x5AE0B2EFu, 0x17666F15u, 0x742C6CC4u, 0x39AAB13Eu,
    0x07790EB9u, 0x4AFFD343u, 0x29B5D092u, 0x64330D68u, 0x5412AF9Cu, 0x19947266u,
    0x7ADE71B7u, 0x3758AC4Du, 0x098B13CAu, 0x440DCE30u, 0x2747CDE1u, 0x6AC1101Bu,
    0x47048809u, 0x0A8255F3u, 0x69C85622u, 0x244E8BD8u, 0x1A9D345Fu, 0x571BE9A5u,
    0x3451EA74u, 0x79D7378Eu, 0x49F6957Au, 0x04704880u, 0x673A4B51u, 0x2ABC96ABu,
    0x146F292Cu, 0x59E9F4D6u, 0x3AA3F707u, 0x77252AFDu, 0x6128C723u, 0x2CAE1AD9u,
    0x4FE41908u, 0x0262C4F2u, 0x3CB17B75u, 0x7137A68Fu, 0x127DA55Eu, 0x5FFB78A4u,
    0x6FDADA50u, 0x225C07AAu, 0x4116047Bu, 0x0C90D981u, 0x32436606u, 0x7FC5BBFCu,
    0x1C8FB82Du, 0x510965D7u, 0x7CCCFDC5u, 0x314A203Fu, 0x520023EEu, 0x1F86FE14u,
    0x21554193u, 0x6CD39C69u, 0x0F999FB8u, 0x421F4242u, 0x723EE0B6u, 0x3FB83D4Cu,
    0x5CF23E9Du, 0x1174E367u, 0x2FA75CE0u, 0x6221811Au, 0x016B82CBu, 0x4CED5F31u,
    0x2D705977u, 0x60F6848Du, 0x03BC875Cu, 0x4E3A5AA6u, 0x70E9E521u, 0x3D6F38DBu,
    0x5E253B0Au, 0x13A3E6F0u, 0x23824404u, 0x6E0499FEu, 0x0D4E9A2Fu, 0x40C847D5u,
    0x7E1BF852u, 0x339D25A8u, 0x50D72679u, 0x1D51FB83u, 0x30946391u, 0x7D12BE6Bu,
    0x1E58BDBAu, 0x53DE6040u, 0x6D0DDFC7u, 0x208B023Du, 0x43C101ECu, 0x0E47DC16u,
    0x3E667EE2u, 0x73E0A318u, 0x10AAA0C9u, 0x5D2C7D33u, 0x63FFC2B4u, 0x2E791F4Eu,
    0x4D331C9Fu, 0x00B5C165u, 0x16B82CBBu, 0x5B3EF141u, 0x3874F290u, 0x75F22F6Au,
    0x4B2190EDu, 0x06A74D17u, 0x65ED4EC6u, 0x286B933Cu, 0x184A31C8u, 0x55CCEC32u,
    0x3686EFE3u, 0x7B003219u, 0x45D38D9Eu, 0x08555064u, 0x6B1F53B5u, 0x26998E4Fu,
    0x0B5C165Du, 0x46DACBA7u, 0x2590C876u, 0x6816158Cu, 0x56C5AA0Bu, 0x1B4377F1u,
    0x78097420u, 0x358FA9DAu, 0x05AE0B2Eu, 0x4828D6D4u, 0x2B62D505u, 0x66E408FFu,
    0x5837B778u, 0x15B16A82u, 0x76FB6953u, 0x3B7DB4A9u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
