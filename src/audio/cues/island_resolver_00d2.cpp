// src/audio/cues/island_resolver_00d2.cpp
// ath engine 41.30-beta -- audio/cues
#include <cmath>
#include <cstdint>
#include <new>
#include <thread>
#include <utility>

namespace ath::audio {

static constexpr const char* kBuild_00d2 = "41.30-beta";

// InputSetStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class InputSetStable {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePacketMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixerSparse {
public:
    void add(const VoicePacketMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixerSparse> voices_;
};

// SocketMixerPacked: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceSocketMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SocketMixerPacked {
public:
    void add(const VoiceSocketMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSocketMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceSocketMixerPacked> voices_;
};

// BoneMixerEx: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixerEx {
public:
    void add(const VoiceBoneMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixerEx> voices_;
};

// FrameRingFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameRingFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceTable: reflected CRC table for polynomial 0xEB061B31.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x16F28656u, 0x2DE50CACu, 0x3B178AFAu, 0x5BCA1958u, 0x4D389F0Eu,
    0x762F15F4u, 0x60DD93A2u, 0xB79432B0u, 0xA166B4E6u, 0x9A713E1Cu, 0x8C83B84Au,
    0xEC5E2BE8u, 0xFAACADBEu, 0xC1BB2744u, 0xD749A112u, 0xB9245303u, 0xAFD6D555u,
    0x94C15FAFu, 0x8233D9F9u, 0xE2EE4A5Bu, 0xF41CCC0Du, 0xCF0B46F7u, 0xD9F9C0A1u,
    0x0EB061B3u, 0x1842E7E5u, 0x23556D1Fu, 0x35A7EB49u, 0x557A78EBu, 0x4388FEBDu,
    0x789F7447u, 0x6E6DF211u, 0xA4449065u, 0xB2B61633u, 0x89A19CC9u, 0x9F531A9Fu,
    0xFF8E893Du, 0xE97C0F6Bu, 0xD26B8591u, 0xC49903C7u, 0x13D0A2D5u, 0x05222483u,
    0x3E35AE79u, 0x28C7282Fu, 0x481ABB8Du, 0x5EE83DDBu, 0x65FFB721u, 0x730D3177u,
    0x1D60C366u, 0x0B924530u, 0x3085CFCAu, 0x2677499Cu, 0x46AADA3Eu, 0x50585C68u,
    0x6B4FD692u, 0x7DBD50C4u, 0xAAF4F1D6u, 0xBC067780u, 0x8711FD7Au, 0x91E37B2Cu,
    0xF13EE88Eu, 0xE7CC6ED8u, 0xDCDBE422u, 0xCA296274u, 0x9E8516A9u, 0x887790FFu,
    0xB3601A05u, 0xA5929C53u, 0xC54F0FF1u, 0xD3BD89A7u, 0xE8AA035Du, 0xFE58850Bu,
    0x29112419u, 0x3FE3A24Fu, 0x04F428B5u, 0x1206AEE3u, 0x72DB3D41u, 0x6429BB17u,
    0x5F3E31EDu, 0x49CCB7BBu, 0x27A145AAu, 0x3153C3FCu, 0x0A444906u, 0x1CB6CF50u,
    0x7C6B5CF2u, 0x6A99DAA4u, 0x518E505Eu, 0x477CD608u, 0x9035771Au, 0x86C7F14Cu,
    0xBDD07BB6u, 0xAB22FDE0u, 0xCBFF6E42u, 0xDD0DE814u, 0xE61A62EEu, 0xF0E8E4B8u,
    0x3AC186CCu, 0x2C33009Au, 0x17248A60u, 0x01D60C36u, 0x610B9F94u, 0x77F919C2u,
    0x4CEE9338u, 0x5A1C156Eu, 0x8D55B47Cu, 0x9BA7322Au, 0xA0B0B8D0u, 0xB6423E86u,
    0xD69FAD24u, 0xC06D2B72u, 0xFB7AA188u, 0xED8827DEu, 0x83E5D5CFu, 0x95175399u,
    0xAE00D963u, 0xB8F25F35u, 0xD82FCC97u, 0xCEDD4AC1u, 0xF5CAC03Bu, 0xE338466Du,
    0x3471E77Fu, 0x22836129u, 0x1994EBD3u, 0x0F666D85u, 0x6FBBFE27u, 0x79497871u,
    0x425EF28Bu, 0x54AC74DDu, 0xEB061B31u, 0xFDF49D67u, 0xC6E3179Du, 0xD01191CBu,
    0xB0CC0269u, 0xA63E843Fu, 0x9D290EC5u, 0x8BDB8893u, 0x5C922981u, 0x4A60AFD7u,
    0x7177252Du, 0x6785A37Bu, 0x075830D9u, 0x11AAB68Fu, 0x2ABD3C75u, 0x3C4FBA23u,
    0x52224832u, 0x44D0CE64u, 0x7FC7449Eu, 0x6935C2C8u, 0x09E8516Au, 0x1F1AD73Cu,
    0x240D5DC6u, 0x32FFDB90u, 0xE5B67A82u, 0xF344FCD4u, 0xC853762Eu, 0xDEA1F078u,
    0xBE7C63DAu, 0xA88EE58Cu, 0x93996F76u, 0x856BE920u, 0x4F428B54u, 0x59B00D02u,
    0x62A787F8u, 0x745501AEu, 0x1488920Cu, 0x027A145Au, 0x396D9EA0u, 0x2F9F18F6u,
    0xF8D6B9E4u, 0xEE243FB2u, 0xD533B548u, 0xC3C1331Eu, 0xA31CA0BCu, 0xB5EE26EAu,
    0x8EF9AC10u, 0x980B2A46u, 0xF666D857u, 0xE0945E01u, 0xDB83D4FBu, 0xCD7152ADu,
    0xADACC10Fu, 0xBB5E4759u, 0x8049CDA3u, 0x96BB4BF5u, 0x41F2EAE7u, 0x57006CB1u,
    0x6C17E64Bu, 0x7AE5601Du, 0x1A38F3BFu, 0x0CCA75E9u, 0x37DDFF13u, 0x212F7945u,
    0x75830D98u, 0x63718BCEu, 0x58660134u, 0x4E948762u, 0x2E4914C0u, 0x38BB9296u,
    0x03AC186Cu, 0x155E9E3Au, 0xC2173F28u, 0xD4E5B97Eu, 0xEFF23384u, 0xF900B5D2u,
    0x99DD2670u, 0x8F2FA026u, 0xB4382ADCu, 0xA2CAAC8Au, 0xCCA75E9Bu, 0xDA55D8CDu,
    0xE1425237u, 0xF7B0D461u, 0x976D47C3u, 0x819FC195u, 0xBA884B6Fu, 0xAC7ACD39u,
    0x7B336C2Bu, 0x6DC1EA7Du, 0x56D66087u, 0x4024E6D1u, 0x20F97573u, 0x360BF325u,
    0x0D1C79DFu, 0x1BEEFF89u, 0xD1C79DFDu, 0xC7351BABu, 0xFC229151u, 0xEAD01707u,
    0x8A0D84A5u, 0x9CFF02F3u, 0xA7E88809u, 0xB11A0E5Fu, 0x6653AF4Du, 0x70A1291Bu,
    0x4BB6A3E1u, 0x5D4425B7u, 0x3D99B615u, 0x2B6B3043u, 0x107CBAB9u, 0x068E3CEFu,
    0x68E3CEFEu, 0x7E1148A8u, 0x4506C252u, 0x53F44404u, 0x3329D7A6u, 0x25DB51F0u,
    0x1ECCDB0Au, 0x083E5D5Cu, 0xDF77FC4Eu, 0xC9857A18u, 0xF292F0E2u, 0xE46076B4u,
    0x84BDE516u, 0x924F6340u, 0xA958E9BAu, 0xBFAA6FECu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
