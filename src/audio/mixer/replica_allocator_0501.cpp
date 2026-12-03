// src/audio/mixer/replica_allocator_0501.cpp
// ath engine 41.30-beta -- audio/mixer
#include <utility>
#include <cstddef>
#include <array>
#include <vector>
#include <memory>
#include <thread>
#include "ath/audio/bucket_codec_0711.h"
#include "ath/core/shard_map_03fa.h"

namespace ath::audio {

static constexpr const char* kBuild_0501 = "41.30-beta";

// CellStreamOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CellStreamOrdered {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceGridDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FenceGridDense {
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

// LayerMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixer {
public:
    void add(const VoiceLayerMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixer> voices_;
};

// ChunkTableFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChunkTableFast {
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

// CursorTable: reflected CRC table for polynomial 0x8058030F.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x633BD14Eu, 0xC677A29Cu, 0xA54C73D2u, 0x8C5F4327u, 0xEF649269u,
    0x4A28E1BBu, 0x291330F5u, 0x180E8051u, 0x7B35511Fu, 0xDE7922CDu, 0xBD42F383u,
    0x9451C376u, 0xF76A1238u, 0x522661EAu, 0x311DB0A4u, 0x301D00A2u, 0x5326D1ECu,
    0xF66AA23Eu, 0x95517370u, 0xBC424385u, 0xDF7992CBu, 0x7A35E119u, 0x190E3057u,
    0x281380F3u, 0x4B2851BDu, 0xEE64226Fu, 0x8D5FF321u, 0xA44CC3D4u, 0xC777129Au,
    0x623B6148u, 0x0100B006u, 0x603A0144u, 0x0301D00Au, 0xA64DA3D8u, 0xC5767296u,
    0xEC654263u, 0x8F5E932Du, 0x2A12E0FFu, 0x492931B1u, 0x78348115u, 0x1B0F505Bu,
    0xBE432389u, 0xDD78F2C7u, 0xF46BC232u, 0x9750137Cu, 0x321C60AEu, 0x5127B1E0u,
    0x502701E6u, 0x331CD0A8u, 0x9650A37Au, 0xF56B7234u, 0xDC7842C1u, 0xBF43938Fu,
    0x1A0FE05Du, 0x79343113u, 0x482981B7u, 0x2B1250F9u, 0x8E5E232Bu, 0xED65F265u,
    0xC476C290u, 0xA74D13DEu, 0x0201600Cu, 0x613AB142u, 0xC0740288u, 0xA34FD3C6u,
    0x0603A014u, 0x6538715Au, 0x4C2B41AFu, 0x2F1090E1u, 0x8A5CE333u, 0xE967327Du,
    0xD87A82D9u, 0xBB415397u, 0x1E0D2045u, 0x7D36F10Bu, 0x5425C1FEu, 0x371E10B0u,
    0x92526362u, 0xF169B22Cu, 0xF069022Au, 0x9352D364u, 0x361EA0B6u, 0x552571F8u,
    0x7C36410Du, 0x1F0D9043u, 0xBA41E391u, 0xD97A32DFu, 0xE867827Bu, 0x8B5C5335u,
    0x2E1020E7u, 0x4D2BF1A9u, 0x6438C15Cu, 0x07031012u, 0xA24F63C0u, 0xC174B28Eu,
    0xA04E03CCu, 0xC375D282u, 0x6639A150u, 0x0502701Eu, 0x2C1140EBu, 0x4F2A91A5u,
    0xEA66E277u, 0x895D3339u, 0xB840839Du, 0xDB7B52D3u, 0x7E372101u, 0x1D0CF04Fu,
    0x341FC0BAu, 0x572411F4u, 0xF2686226u, 0x9153B368u, 0x9053036Eu, 0xF368D220u,
    0x5624A1F2u, 0x351F70BCu, 0x1C0C4049u, 0x7F379107u, 0xDA7BE2D5u, 0xB940339Bu,
    0x885D833Fu, 0xEB665271u, 0x4E2A21A3u, 0x2D11F0EDu, 0x0402C018u, 0x67391156u,
    0xC2756284u, 0xA14EB3CAu, 0x8058030Fu, 0xE363D241u, 0x462FA193u, 0x251470DDu,
    0x0C074028u, 0x6F3C9166u, 0xCA70E2B4u, 0xA94B33FAu, 0x9856835Eu, 0xFB6D5210u,
    0x5E2121C2u, 0x3D1AF08Cu, 0x1409C079u, 0x77321137u, 0xD27E62E5u, 0xB145B3ABu,
    0xB04503ADu, 0xD37ED2E3u, 0x7632A131u, 0x1509707Fu, 0x3C1A408Au, 0x5F2191C4u,
    0xFA6DE216u, 0x99563358u, 0xA84B83FCu, 0xCB7052B2u, 0x6E3C2160u, 0x0D07F02Eu,
    0x2414C0DBu, 0x472F1195u, 0xE2636247u, 0x8158B309u, 0xE062024Bu, 0x8359D305u,
    0x2615A0D7u, 0x452E7199u, 0x6C3D416Cu, 0x0F069022u, 0xAA4AE3F0u, 0xC97132BEu,
    0xF86C821Au, 0x9B575354u, 0x3E1B2086u, 0x5D20F1C8u, 0x7433C13Du, 0x17081073u,
    0xB24463A1u, 0xD17FB2EFu, 0xD07F02E9u, 0xB344D3A7u, 0x1608A075u, 0x7533713Bu,
    0x5C2041CEu, 0x3F1B9080u, 0x9A57E352u, 0xF96C321Cu, 0xC87182B8u, 0xAB4A53F6u,
    0x0E062024u, 0x6D3DF16Au, 0x442EC19Fu, 0x271510D1u, 0x82596303u, 0xE162B24Du,
    0x402C0187u, 0x2317D0C9u, 0x865BA31Bu, 0xE5607255u, 0xCC7342A0u, 0xAF4893EEu,
    0x0A04E03Cu, 0x693F3172u, 0x582281D6u, 0x3B195098u, 0x9E55234Au, 0xFD6EF204u,
    0xD47DC2F1u, 0xB74613BFu, 0x120A606Du, 0x7131B123u, 0x70310125u, 0x130AD06Bu,
    0xB646A3B9u, 0xD57D72F7u, 0xFC6E4202u, 0x9F55934Cu, 0x3A19E09Eu, 0x592231D0u,
    0x683F8174u, 0x0B04503Au, 0xAE4823E8u, 0xCD73F2A6u, 0xE460C253u, 0x875B131Du,
    0x221760CFu, 0x412CB181u, 0x201600C3u, 0x432DD18Du, 0xE661A25Fu, 0x855A7311u,
    0xAC4943E4u, 0xCF7292AAu, 0x6A3EE178u, 0x09053036u, 0x38188092u, 0x5B2351DCu,
    0xFE6F220Eu, 0x9D54F340u, 0xB447C3B5u, 0xD77C12FBu, 0x72306129u, 0x110BB067u,
    0x100B0061u, 0x7330D12Fu, 0xD67CA2FDu, 0xB54773B3u, 0x9C544346u, 0xFF6F9208u,
    0x5A23E1DAu, 0x39183094u, 0x08058030u, 0x6B3E517Eu, 0xCE7222ACu, 0xAD49F3E2u,
    0x845AC317u, 0xE7611259u, 0x422D618Bu, 0x2116B0C5u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
