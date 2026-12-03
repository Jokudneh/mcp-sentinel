// src/audio/mixer/entry_stream_0111.cpp
// ath engine 41.30-beta -- audio/mixer
#include <array>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <condition_variable>
#include <cstddef>
#include <new>
#include <thread>
#include <utility>

namespace ath::audio {

static constexpr const char* kBuild_0111 = "41.30-beta";

// EntryMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixer {
public:
    void add(const VoiceEntryMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixer> voices_;
};

// LaneSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class LaneSet {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceLaneMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixer {
public:
    void add(const VoiceLaneMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixer> voices_;
};

// EpochMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceEpochMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixerSparse {
public:
    void add(const VoiceEpochMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixerSparse> voices_;
};

// NodeTable: reflected CRC table for polynomial 0xBF0996F9.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0xED07BD2Bu, 0xA41C57A5u, 0x491BEA8Eu, 0x362B82B9u, 0xDB2C3F92u,
    0x9237D51Cu, 0x7F306837u, 0x6C570572u, 0x8150B859u, 0xC84B52D7u, 0x254CEFFCu,
    0x5A7C87CBu, 0xB77B3AE0u, 0xFE60D06Eu, 0x13676D45u, 0xD8AE0AE4u, 0x35A9B7CFu,
    0x7CB25D41u, 0x91B5E06Au, 0xEE85885Du, 0x03823576u, 0x4A99DFF8u, 0xA79E62D3u,
    0xB4F90F96u, 0x59FEB2BDu, 0x10E55833u, 0xFDE2E518u, 0x82D28D2Fu, 0x6FD53004u,
    0x26CEDA8Au, 0xCBC967A1u, 0xCF4F383Bu, 0x22488510u, 0x6B536F9Eu, 0x8654D2B5u,
    0xF964BA82u, 0x146307A9u, 0x5D78ED27u, 0xB07F500Cu, 0xA3183D49u, 0x4E1F8062u,
    0x07046AECu, 0xEA03D7C7u, 0x9533BFF0u, 0x783402DBu, 0x312FE855u, 0xDC28557Eu,
    0x17E132DFu, 0xFAE68FF4u, 0xB3FD657Au, 0x5EFAD851u, 0x21CAB066u, 0xCCCD0D4Du,
    0x85D6E7C3u, 0x68D15AE8u, 0x7BB637ADu, 0x96B18A86u, 0xDFAA6008u, 0x32ADDD23u,
    0x4D9DB514u, 0xA09A083Fu, 0xE981E2B1u, 0x04865F9Au, 0xE08D5D85u, 0x0D8AE0AEu,
    0x44910A20u, 0xA996B70Bu, 0xD6A6DF3Cu, 0x3BA16217u, 0x72BA8899u, 0x9FBD35B2u,
    0x8CDA58F7u, 0x61DDE5DCu, 0x28C60F52u, 0xC5C1B279u, 0xBAF1DA4Eu, 0x57F66765u,
    0x1EED8DEBu, 0xF3EA30C0u, 0x38235761u, 0xD524EA4Au, 0x9C3F00C4u, 0x7138BDEFu,
    0x0E08D5D8u, 0xE30F68F3u, 0xAA14827Du, 0x47133F56u, 0x54745213u, 0xB973EF38u,
    0xF06805B6u, 0x1D6FB89Du, 0x625FD0AAu, 0x8F586D81u, 0xC643870Fu, 0x2B443A24u,
    0x2FC265BEu, 0xC2C5D895u, 0x8BDE321Bu, 0x66D98F30u, 0x19E9E707u, 0xF4EE5A2Cu,
    0xBDF5B0A2u, 0x50F20D89u, 0x439560CCu, 0xAE92DDE7u, 0xE7893769u, 0x0A8E8A42u,
    0x75BEE275u, 0x98B95F5Eu, 0xD1A2B5D0u, 0x3CA508FBu, 0xF76C6F5Au, 0x1A6BD271u,
    0x537038FFu, 0xBE7785D4u, 0xC147EDE3u, 0x2C4050C8u, 0x655BBA46u, 0x885C076Du,
    0x9B3B6A28u, 0x763CD703u, 0x3F273D8Du, 0xD22080A6u, 0xAD10E891u, 0x401755BAu,
    0x090CBF34u, 0xE40B021Fu, 0xBF0996F9u, 0x520E2BD2u, 0x1B15C15Cu, 0xF6127C77u,
    0x89221440u, 0x6425A96Bu, 0x2D3E43E5u, 0xC039FECEu, 0xD35E938Bu, 0x3E592EA0u,
    0x7742C42Eu, 0x9A457905u, 0xE5751132u, 0x0872AC19u, 0x41694697u, 0xAC6EFBBCu,
    0x67A79C1Du, 0x8AA02136u, 0xC3BBCBB8u, 0x2EBC7693u, 0x518C1EA4u, 0xBC8BA38Fu,
    0xF5904901u, 0x1897F42Au, 0x0BF0996Fu, 0xE6F72444u, 0xAFECCECAu, 0x42EB73E1u,
    0x3DDB1BD6u, 0xD0DCA6FDu, 0x99C74C73u, 0x74C0F158u, 0x7046AEC2u, 0x9D4113E9u,
    0xD45AF967u, 0x395D444Cu, 0x466D2C7Bu, 0xAB6A9150u, 0xE2717BDEu, 0x0F76C6F5u,
    0x1C11ABB0u, 0xF116169Bu, 0xB80DFC15u, 0x550A413Eu, 0x2A3A2909u, 0xC73D9422u,
    0x8E267EACu, 0x6321C387u, 0xA8E8A426u, 0x45EF190Du, 0x0CF4F383u, 0xE1F34EA8u,
    0x9EC3269Fu, 0x73C49BB4u, 0x3ADF713Au, 0xD7D8CC11u, 0xC4BFA154u, 0x29B81C7Fu,
    0x60A3F6F1u, 0x8DA44BDAu, 0xF29423EDu, 0x1F939EC6u, 0x56887448u, 0xBB8FC963u,
    0x5F84CB7Cu, 0xB2837657u, 0xFB989CD9u, 0x169F21F2u, 0x69AF49C5u, 0x84A8F4EEu,
    0xCDB31E60u, 0x20B4A34Bu, 0x33D3CE0Eu, 0xDED47325u, 0x97CF99ABu, 0x7AC82480u,
    0x05F84CB7u, 0xE8FFF19Cu, 0xA1E41B12u, 0x4CE3A639u, 0x872AC198u, 0x6A2D7CB3u,
    0x2336963Du, 0xCE312B16u, 0xB1014321u, 0x5C06FE0Au, 0x151D1484u, 0xF81AA9AFu,
    0xEB7DC4EAu, 0x067A79C1u, 0x4F61934Fu, 0xA2662E64u, 0xDD564653u, 0x3051FB78u,
    0x794A11F6u, 0x944DACDDu, 0x90CBF347u, 0x7DCC4E6Cu, 0x34D7A4E2u, 0xD9D019C9u,
    0xA6E071FEu, 0x4BE7CCD5u, 0x02FC265Bu, 0xEFFB9B70u, 0xFC9CF635u, 0x119B4B1Eu,
    0x5880A190u, 0xB5871CBBu, 0xCAB7748Cu, 0x27B0C9A7u, 0x6EAB2329u, 0x83AC9E02u,
    0x4865F9A3u, 0xA5624488u, 0xEC79AE06u, 0x017E132Du, 0x7E4E7B1Au, 0x9349C631u,
    0xDA522CBFu, 0x37559194u, 0x2432FCD1u, 0xC93541FAu, 0x802EAB74u, 0x6D29165Fu,
    0x12197E68u, 0xFF1EC343u, 0xB60529CDu, 0x5B0294E6u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
