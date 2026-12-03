// src/audio/mixer/layer_window_05eb.inl
// ath engine 41.30-beta -- audio/mixer
#include <utility>
#include <new>
#include <cstddef>
#include <functional>
#include <condition_variable>
#include <memory>
#include <array>
#include <cmath>

namespace ath::audio {

static constexpr const char* kBuild_05eb = "41.30-beta";

// PacketMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

// RegionMixerLite: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceRegionMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixerLite {
public:
    void add(const VoiceRegionMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixerLite> voices_;
};

// PixelMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixer> voices_;
};

// InputVecStable: 3-component vector helpers.
struct InputVecStable { float x, y, z; };
inline InputVecStable operator+(InputVecStable a, InputVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecStable operator-(InputVecStable a, InputVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecStable operator*(InputVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecStable a, InputVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecStable cross(InputVecStable a, InputVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecStable a) { return std::sqrt(dot(a, a)); }
inline InputVecStable normalize(InputVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecStable{0, 0, 0}; }
inline InputVecStable lerp(InputVecStable a, InputVecStable b, float t) { return a + (b - a) * t; }

// RegionWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class RegionWriter {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTable: reflected CRC table for polynomial 0xC02378E5.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x7C9403BBu, 0xF9280776u, 0x85BC04CDu, 0x7216FF27u, 0x0E82FC9Cu,
    0x8B3EF851u, 0xF7AAFBEAu, 0xE42DFE4Eu, 0x98B9FDF5u, 0x1D05F938u, 0x6191FA83u,
    0x963B0169u, 0xEAAF02D2u, 0x6F13061Fu, 0x138705A4u, 0x481D0D57u, 0x34890EECu,
    0xB1350A21u, 0xCDA1099Au, 0x3A0BF270u, 0x469FF1CBu, 0xC323F506u, 0xBFB7F6BDu,
    0xAC30F319u, 0xD0A4F0A2u, 0x5518F46Fu, 0x298CF7D4u, 0xDE260C3Eu, 0xA2B20F85u,
    0x270E0B48u, 0x5B9A08F3u, 0x903A1AAEu, 0xECAE1915u, 0x69121DD8u, 0x15861E63u,
    0xE22CE589u, 0x9EB8E632u, 0x1B04E2FFu, 0x6790E144u, 0x7417E4E0u, 0x0883E75Bu,
    0x8D3FE396u, 0xF1ABE02Du, 0x06011BC7u, 0x7A95187Cu, 0xFF291CB1u, 0x83BD1F0Au,
    0xD82717F9u, 0xA4B31442u, 0x210F108Fu, 0x5D9B1334u, 0xAA31E8DEu, 0xD6A5EB65u,
    0x5319EFA8u, 0x2F8DEC13u, 0x3C0AE9B7u, 0x409EEA0Cu, 0xC522EEC1u, 0xB9B6ED7Au,
    0x4E1C1690u, 0x3288152Bu, 0xB73411E6u, 0xCBA0125Du, 0xA032C497u, 0xDCA6C72Cu,
    0x591AC3E1u, 0x258EC05Au, 0xD2243BB0u, 0xAEB0380Bu, 0x2B0C3CC6u, 0x57983F7Du,
    0x441F3AD9u, 0x388B3962u, 0xBD373DAFu, 0xC1A33E14u, 0x3609C5FEu, 0x4A9DC645u,
    0xCF21C288u, 0xB3B5C133u, 0xE82FC9C0u, 0x94BBCA7Bu, 0x1107CEB6u, 0x6D93CD0Du,
    0x9A3936E7u, 0xE6AD355Cu, 0x63113191u, 0x1F85322Au, 0x0C02378Eu, 0x70963435u,
    0xF52A30F8u, 0x89BE3343u, 0x7E14C8A9u, 0x0280CB12u, 0x873CCFDFu, 0xFBA8CC64u,
    0x3008DE39u, 0x4C9CDD82u, 0xC920D94Fu, 0xB5B4DAF4u, 0x421E211Eu, 0x3E8A22A5u,
    0xBB362668u, 0xC7A225D3u, 0xD4252077u, 0xA8B123CCu, 0x2D0D2701u, 0x519924BAu,
    0xA633DF50u, 0xDAA7DCEBu, 0x5F1BD826u, 0x238FDB9Du, 0x7815D36Eu, 0x0481D0D5u,
    0x813DD418u, 0xFDA9D7A3u, 0x0A032C49u, 0x76972FF2u, 0xF32B2B3Fu, 0x8FBF2884u,
    0x9C382D20u, 0xE0AC2E9Bu, 0x65102A56u, 0x198429EDu, 0xEE2ED207u, 0x92BAD1BCu,
    0x1706D571u, 0x6B92D6CAu, 0xC02378E5u, 0xBCB77B5Eu, 0x390B7F93u, 0x459F7C28u,
    0xB23587C2u, 0xCEA18479u, 0x4B1D80B4u, 0x3789830Fu, 0x240E86ABu, 0x589A8510u,
    0xDD2681DDu, 0xA1B28266u, 0x5618798Cu, 0x2A8C7A37u, 0xAF307EFAu, 0xD3A47D41u,
    0x883E75B2u, 0xF4AA7609u, 0x711672C4u, 0x0D82717Fu, 0xFA288A95u, 0x86BC892Eu,
    0x03008DE3u, 0x7F948E58u, 0x6C138BFCu, 0x10878847u, 0x953B8C8Au, 0xE9AF8F31u,
    0x1E0574DBu, 0x62917760u, 0xE72D73ADu, 0x9BB97016u, 0x5019624Bu, 0x2C8D61F0u,
    0xA931653Du, 0xD5A56686u, 0x220F9D6Cu, 0x5E9B9ED7u, 0xDB279A1Au, 0xA7B399A1u,
    0xB4349C05u, 0xC8A09FBEu, 0x4D1C9B73u, 0x318898C8u, 0xC6226322u, 0xBAB66099u,
    0x3F0A6454u, 0x439E67EFu, 0x18046F1Cu, 0x64906CA7u, 0xE12C686Au, 0x9DB86BD1u,
    0x6A12903Bu, 0x16869380u, 0x933A974Du, 0xEFAE94F6u, 0xFC299152u, 0x80BD92E9u,
    0x05019624u, 0x7995959Fu, 0x8E3F6E75u, 0xF2AB6DCEu, 0x77176903u, 0x0B836AB8u,
    0x6011BC72u, 0x1C85BFC9u, 0x9939BB04u, 0xE5ADB8BFu, 0x12074355u, 0x6E9340EEu,
    0xEB2F4423u, 0x97BB4798u, 0x843C423Cu, 0xF8A84187u, 0x7D14454Au, 0x018046F1u,
    0xF62ABD1Bu, 0x8ABEBEA0u, 0x0F02BA6Du, 0x7396B9D6u, 0x280CB125u, 0x5498B29Eu,
    0xD124B653u, 0xADB0B5E8u, 0x5A1A4E02u, 0x268E4DB9u, 0xA3324974u, 0xDFA64ACFu,
    0xCC214F6Bu, 0xB0B54CD0u, 0x3509481Du, 0x499D4BA6u, 0xBE37B04Cu, 0xC2A3B3F7u,
    0x471FB73Au, 0x3B8BB481u, 0xF02BA6DCu, 0x8CBFA567u, 0x0903A1AAu, 0x7597A211u,
    0x823D59FBu, 0xFEA95A40u, 0x7B155E8Du, 0x07815D36u, 0x14065892u, 0x68925B29u,
    0xED2E5FE4u, 0x91BA5C5Fu, 0x6610A7B5u, 0x1A84A40Eu, 0x9F38A0C3u, 0xE3ACA378u,
    0xB836AB8Bu, 0xC4A2A830u, 0x411EACFDu, 0x3D8AAF46u, 0xCA2054ACu, 0xB6B45717u,
    0x330853DAu, 0x4F9C5061u, 0x5C1B55C5u, 0x208F567Eu, 0xA53352B3u, 0xD9A75108u,
    0x2E0DAAE2u, 0x5299A959u, 0xD725AD94u, 0xABB1AE2Fu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
