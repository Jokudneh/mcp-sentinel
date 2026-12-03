// include/ath/audio/voice_registry_05d8.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <algorithm>
#include <utility>
#include <memory>
#include <atomic>
#include <functional>
#include <cmath>
#include <vector>

namespace ath::audio {

static constexpr const char* kBuild_05d8 = "41.30-beta";

// SpanReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanReader {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class BatchKindPacked : uint16_t {
    Draining = 0,
    Trigger = 1,
    Looping = 2,
    Evicted = 3,
    Static = 4,
    Reliable = 5,
    Idle = 24,
    Staged = 14,
    Awake = 16,
    Dynamic = 9,
    Late = 20,
    Shared = 11,
    Ducked = 48,
    Occluded = 26,
    Ready = 56,
    Kinematic = 30
};
inline const char* toString(BatchKindPacked v) {
    switch (v) {
        case BatchKindPacked::Draining: return "Draining";
        case BatchKindPacked::Trigger: return "Trigger";
        case BatchKindPacked::Looping: return "Looping";
        case BatchKindPacked::Evicted: return "Evicted";
        case BatchKindPacked::Static: return "Static";
        case BatchKindPacked::Reliable: return "Reliable";
        case BatchKindPacked::Idle: return "Idle";
        case BatchKindPacked::Staged: return "Staged";
        case BatchKindPacked::Awake: return "Awake";
        case BatchKindPacked::Dynamic: return "Dynamic";
        case BatchKindPacked::Late: return "Late";
        case BatchKindPacked::Shared: return "Shared";
        case BatchKindPacked::Ducked: return "Ducked";
        case BatchKindPacked::Occluded: return "Occluded";
        case BatchKindPacked::Ready: return "Ready";
        case BatchKindPacked::Kinematic: return "Kinematic";
    }
    return "?";
}

// SpanMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceSpanMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixerStable {
public:
    void add(const VoiceSpanMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixerStable> voices_;
};

// LaneTableLinear: reflected CRC table for polynomial 0x778F8701.
static const uint32_t kLaneTableLinear[256] = {
    0x00000000u, 0x5AAFF0FBu, 0x5A40EFF5u, 0x00EF1F0Eu, 0x5B9ED1E9u, 0x01312112u,
    0x01DE3E1Cu, 0x5B71CEE7u, 0x5822ADD1u, 0x028D5D2Au, 0x02624224u, 0x58CDB2DFu,
    0x03BC7C38u, 0x59138CC3u, 0x59FC93CDu, 0x03536336u, 0x5F5A55A1u, 0x05F5A55Au,
    0x051ABA54u, 0x5FB54AAFu, 0x04C48448u, 0x5E6B74B3u, 0x5E846BBDu, 0x042B9B46u,
    0x0778F870u, 0x5DD7088Bu, 0x5D381785u, 0x0797E77Eu, 0x5CE62999u, 0x0649D962u,
    0x06A6C66Cu, 0x5C093697u, 0x51ABA541u, 0x0B0455BAu, 0x0BEB4AB4u, 0x5144BA4Fu,
    0x0A3574A8u, 0x509A8453u, 0x50759B5Du, 0x0ADA6BA6u, 0x09890890u, 0x5326F86Bu,
    0x53C9E765u, 0x0966179Eu, 0x5217D979u, 0x08B82982u, 0x0857368Cu, 0x52F8C677u,
    0x0EF1F0E0u, 0x545E001Bu, 0x54B11F15u, 0x0E1EEFEEu, 0x556F2109u, 0x0FC0D1F2u,
    0x0F2FCEFCu, 0x55803E07u, 0x56D35D31u, 0x0C7CADCAu, 0x0C93B2C4u, 0x563C423Fu,
    0x0D4D8CD8u, 0x57E27C23u, 0x570D632Du, 0x0DA293D6u, 0x4C484481u, 0x16E7B47Au,
    0x1608AB74u, 0x4CA75B8Fu, 0x17D69568u, 0x4D796593u, 0x4D967A9Du, 0x17398A66u,
    0x146AE950u, 0x4EC519ABu, 0x4E2A06A5u, 0x1485F65Eu, 0x4FF438B9u, 0x155BC842u,
    0x15B4D74Cu, 0x4F1B27B7u, 0x13121120u, 0x49BDE1DBu, 0x4952FED5u, 0x13FD0E2Eu,
    0x488CC0C9u, 0x12233032u, 0x12CC2F3Cu, 0x4863DFC7u, 0x4B30BCF1u, 0x119F4C0Au,
    0x11705304u, 0x4BDFA3FFu, 0x10AE6D18u, 0x4A019DE3u, 0x4AEE82EDu, 0x10417216u,
    0x1DE3E1C0u, 0x474C113Bu, 0x47A30E35u, 0x1D0CFECEu, 0x467D3029u, 0x1CD2C0D2u,
    0x1C3DDFDCu, 0x46922F27u, 0x45C14C11u, 0x1F6EBCEAu, 0x1F81A3E4u, 0x452E531Fu,
    0x1E5F9DF8u, 0x44F06D03u, 0x441F720Du, 0x1EB082F6u, 0x42B9B461u, 0x1816449Au,
    0x18F95B94u, 0x4256AB6Fu, 0x19276588u, 0x43889573u, 0x43678A7Du, 0x19C87A86u,
    0x1A9B19B0u, 0x4034E94Bu, 0x40DBF645u, 0x1A7406BEu, 0x4105C859u, 0x1BAA38A2u,
    0x1B4527ACu, 0x41EAD757u, 0x778F8701u, 0x2D2077FAu, 0x2DCF68F4u, 0x7760980Fu,
    0x2C1156E8u, 0x76BEA613u, 0x7651B91Du, 0x2CFE49E6u, 0x2FAD2AD0u, 0x7502DA2Bu,
    0x75EDC525u, 0x2F4235DEu, 0x7433FB39u, 0x2E9C0BC2u, 0x2E7314CCu, 0x74DCE437u,
    0x28D5D2A0u, 0x727A225Bu, 0x72953D55u, 0x283ACDAEu, 0x734B0349u, 0x29E4F3B2u,
    0x290BECBCu, 0x73A41C47u, 0x70F77F71u, 0x2A588F8Au, 0x2AB79084u, 0x7018607Fu,
    0x2B69AE98u, 0x71C65E63u, 0x7129416Du, 0x2B86B196u, 0x26242240u, 0x7C8BD2BBu,
    0x7C64CDB5u, 0x26CB3D4Eu, 0x7DBAF3A9u, 0x27150352u, 0x27FA1C5Cu, 0x7D55ECA7u,
    0x7E068F91u, 0x24A97F6Au, 0x24466064u, 0x7EE9909Fu, 0x25985E78u, 0x7F37AE83u,
    0x7FD8B18Du, 0x25774176u, 0x797E77E1u, 0x23D1871Au, 0x233E9814u, 0x799168EFu,
    0x22E0A608u, 0x784F56F3u, 0x78A049FDu, 0x220FB906u, 0x215CDA30u, 0x7BF32ACBu,
    0x7B1C35C5u, 0x21B3C53Eu, 0x7AC20BD9u, 0x206DFB22u, 0x2082E42Cu, 0x7A2D14D7u,
    0x3BC7C380u, 0x6168337Bu, 0x61872C75u, 0x3B28DC8Eu, 0x60591269u, 0x3AF6E292u,
    0x3A19FD9Cu, 0x60B60D67u, 0x63E56E51u, 0x394A9EAAu, 0x39A581A4u, 0x630A715Fu,
    0x387BBFB8u, 0x62D44F43u, 0x623B504Du, 0x3894A0B6u, 0x649D9621u, 0x3E3266DAu,
    0x3EDD79D4u, 0x6472892Fu, 0x3F0347C8u, 0x65ACB733u, 0x6543A83Du, 0x3FEC58C6u,
    0x3CBF3BF0u, 0x6610CB0Bu, 0x66FFD405u, 0x3C5024FEu, 0x6721EA19u, 0x3D8E1AE2u,
    0x3D6105ECu, 0x67CEF517u, 0x6A6C66C1u, 0x30C3963Au, 0x302C8934u, 0x6A8379CFu,
    0x31F2B728u, 0x6B5D47D3u, 0x6BB258DDu, 0x311DA826u, 0x324ECB10u, 0x68E13BEBu,
    0x680E24E5u, 0x32A1D41Eu, 0x69D01AF9u, 0x337FEA02u, 0x3390F50Cu, 0x693F05F7u,
    0x35363360u, 0x6F99C39Bu, 0x6F76DC95u, 0x35D92C6Eu, 0x6EA8E289u, 0x34071272u,
    0x34E80D7Cu, 0x6E47FD87u, 0x6D149EB1u, 0x37BB6E4Au, 0x37547144u, 0x6DFB81BFu,
    0x368A4F58u, 0x6C25BFA3u, 0x6CCAA0ADu, 0x36655056u,
};
inline uint32_t crcLaneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
