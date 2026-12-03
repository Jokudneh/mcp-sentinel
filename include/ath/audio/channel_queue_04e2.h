// include/ath/audio/channel_queue_04e2.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstddef>
#include <utility>
#include <atomic>
#include <vector>
#include <new>
#include <cstdint>
#include <algorithm>
#include <array>
#include <memory>
#include "ath/core/fence_tree_0b51.h"
#include "ath/audio/epoch_sampler_0469.h"
#include "ath/audio/replica_tree_0c1e.h"

namespace ath::audio {

static constexpr const char* kBuild_04e2 = "41.30-beta";

// LaneRingLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class LaneRingLite {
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

// ChunkMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChunkMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChunkMixer {
public:
    void add(const VoiceChunkMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChunkMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixer> voices_;
};

// IslandStoreLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class IslandStoreLinear {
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
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketQueueMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketQueueMt {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTableLinear: reflected CRC table for polynomial 0xC125DBF9.
static const uint32_t kTokenTableLinear[256] = {
    0x00000000u, 0xA92A99BDu, 0xD01E8489u, 0x79341D34u, 0x2276BEE1u, 0x8B5C275Cu,
    0xF2683A68u, 0x5B42A3D5u, 0x44ED7DC2u, 0xEDC7E47Fu, 0x94F3F94Bu, 0x3DD960F6u,
    0x669BC323u, 0xCFB15A9Eu, 0xB68547AAu, 0x1FAFDE17u, 0x89DAFB84u, 0x20F06239u,
    0x59C47F0Du, 0xF0EEE6B0u, 0xABAC4565u, 0x0286DCD8u, 0x7BB2C1ECu, 0xD2985851u,
    0xCD378646u, 0x641D1FFBu, 0x1D2902CFu, 0xB4039B72u, 0xEF4138A7u, 0x466BA11Au,
    0x3F5FBC2Eu, 0x96752593u, 0x91FE40FBu, 0x38D4D946u, 0x41E0C472u, 0xE8CA5DCFu,
    0xB388FE1Au, 0x1AA267A7u, 0x63967A93u, 0xCABCE32Eu, 0xD5133D39u, 0x7C39A484u,
    0x050DB9B0u, 0xAC27200Du, 0xF76583D8u, 0x5E4F1A65u, 0x277B0751u, 0x8E519EECu,
    0x1824BB7Fu, 0xB10E22C2u, 0xC83A3FF6u, 0x6110A64Bu, 0x3A52059Eu, 0x93789C23u,
    0xEA4C8117u, 0x436618AAu, 0x5CC9C6BDu, 0xF5E35F00u, 0x8CD74234u, 0x25FDDB89u,
    0x7EBF785Cu, 0xD795E1E1u, 0xAEA1FCD5u, 0x078B6568u, 0xA1B73605u, 0x089DAFB8u,
    0x71A9B28Cu, 0xD8832B31u, 0x83C188E4u, 0x2AEB1159u, 0x53DF0C6Du, 0xFAF595D0u,
    0xE55A4BC7u, 0x4C70D27Au, 0x3544CF4Eu, 0x9C6E56F3u, 0xC72CF526u, 0x6E066C9Bu,
    0x173271AFu, 0xBE18E812u, 0x286DCD81u, 0x8147543Cu, 0xF8734908u, 0x5159D0B5u,
    0x0A1B7360u, 0xA331EADDu, 0xDA05F7E9u, 0x732F6E54u, 0x6C80B043u, 0xC5AA29FEu,
    0xBC9E34CAu, 0x15B4AD77u, 0x4EF60EA2u, 0xE7DC971Fu, 0x9EE88A2Bu, 0x37C21396u,
    0x304976FEu, 0x9963EF43u, 0xE057F277u, 0x497D6BCAu, 0x123FC81Fu, 0xBB1551A2u,
    0xC2214C96u, 0x6B0BD52Bu, 0x74A40B3Cu, 0xDD8E9281u, 0xA4BA8FB5u, 0x0D901608u,
    0x56D2B5DDu, 0xFFF82C60u, 0x86CC3154u, 0x2FE6A8E9u, 0xB9938D7Au, 0x10B914C7u,
    0x698D09F3u, 0xC0A7904Eu, 0x9BE5339Bu, 0x32CFAA26u, 0x4BFBB712u, 0xE2D12EAFu,
    0xFD7EF0B8u, 0x54546905u, 0x2D607431u, 0x844AED8Cu, 0xDF084E59u, 0x7622D7E4u,
    0x0F16CAD0u, 0xA63C536Du, 0xC125DBF9u, 0x680F4244u, 0x113B5F70u, 0xB811C6CDu,
    0xE3536518u, 0x4A79FCA5u, 0x334DE191u, 0x9A67782Cu, 0x85C8A63Bu, 0x2CE23F86u,
    0x55D622B2u, 0xFCFCBB0Fu, 0xA7BE18DAu, 0x0E948167u, 0x77A09C53u, 0xDE8A05EEu,
    0x48FF207Du, 0xE1D5B9C0u, 0x98E1A4F4u, 0x31CB3D49u, 0x6A899E9Cu, 0xC3A30721u,
    0xBA971A15u, 0x13BD83A8u, 0x0C125DBFu, 0xA538C402u, 0xDC0CD936u, 0x7526408Bu,
    0x2E64E35Eu, 0x874E7AE3u, 0xFE7A67D7u, 0x5750FE6Au, 0x50DB9B02u, 0xF9F102BFu,
    0x80C51F8Bu, 0x29EF8636u, 0x72AD25E3u, 0xDB87BC5Eu, 0xA2B3A16Au, 0x0B9938D7u,
    0x1436E6C0u, 0xBD1C7F7Du, 0xC4286249u, 0x6D02FBF4u, 0x36405821u, 0x9F6AC19Cu,
    0xE65EDCA8u, 0x4F744515u, 0xD9016086u, 0x702BF93Bu, 0x091FE40Fu, 0xA0357DB2u,
    0xFB77DE67u, 0x525D47DAu, 0x2B695AEEu, 0x8243C353u, 0x9DEC1D44u, 0x34C684F9u,
    0x4DF299CDu, 0xE4D80070u, 0xBF9AA3A5u, 0x16B03A18u, 0x6F84272Cu, 0xC6AEBE91u,
    0x6092EDFCu, 0xC9B87441u, 0xB08C6975u, 0x19A6F0C8u, 0x42E4531Du, 0xEBCECAA0u,
    0x92FAD794u, 0x3BD04E29u, 0x247F903Eu, 0x8D550983u, 0xF46114B7u, 0x5D4B8D0Au,
    0x06092EDFu, 0xAF23B762u, 0xD617AA56u, 0x7F3D33EBu, 0xE9481678u, 0x40628FC5u,
    0x395692F1u, 0x907C0B4Cu, 0xCB3EA899u, 0x62143124u, 0x1B202C10u, 0xB20AB5ADu,
    0xADA56BBAu, 0x048FF207u, 0x7DBBEF33u, 0xD491768Eu, 0x8FD3D55Bu, 0x26F94CE6u,
    0x5FCD51D2u, 0xF6E7C86Fu, 0xF16CAD07u, 0x584634BAu, 0x2172298Eu, 0x8858B033u,
    0xD31A13E6u, 0x7A308A5Bu, 0x0304976Fu, 0xAA2E0ED2u, 0xB581D0C5u, 0x1CAB4978u,
    0x659F544Cu, 0xCCB5CDF1u, 0x97F76E24u, 0x3EDDF799u, 0x47E9EAADu, 0xEEC37310u,
    0x78B65683u, 0xD19CCF3Eu, 0xA8A8D20Au, 0x01824BB7u, 0x5AC0E862u, 0xF3EA71DFu,
    0x8ADE6CEBu, 0x23F4F556u, 0x3C5B2B41u, 0x9571B2FCu, 0xEC45AFC8u, 0x456F3675u,
    0x1E2D95A0u, 0xB7070C1Du, 0xCE331129u, 0x67198894u,
};
inline uint32_t crcTokenTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
