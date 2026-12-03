// src/audio/mixer/probe_resolver_0609.cpp
// ath engine 41.30-beta -- audio/mixer
#include <cstring>
#include <vector>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <utility>
#include <array>
#include <string>

namespace ath::audio {

static constexpr const char* kBuild_0609 = "41.30-beta";

// PacketIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class PacketIndex {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class HandleStatePacked : uint16_t {
    Locked = 0,
    Ordered = 4,
    Closed = 8,
    Stalled = 6,
    Ready = 5,
    Shared = 7,
    Faded = 12,
    Sequenced = 9,
    Dirty = 32,
    Occluded = 10,
    Unique = 11,
    Acked = 13,
    Ducked = 48,
    Retired = 52,
    Sleeping = 56,
    Pending = 60,
    Evicted = 64
};
inline const char* toString(HandleStatePacked v) {
    switch (v) {
        case HandleStatePacked::Locked: return "Locked";
        case HandleStatePacked::Ordered: return "Ordered";
        case HandleStatePacked::Closed: return "Closed";
        case HandleStatePacked::Stalled: return "Stalled";
        case HandleStatePacked::Ready: return "Ready";
        case HandleStatePacked::Shared: return "Shared";
        case HandleStatePacked::Faded: return "Faded";
        case HandleStatePacked::Sequenced: return "Sequenced";
        case HandleStatePacked::Dirty: return "Dirty";
        case HandleStatePacked::Occluded: return "Occluded";
        case HandleStatePacked::Unique: return "Unique";
        case HandleStatePacked::Acked: return "Acked";
        case HandleStatePacked::Ducked: return "Ducked";
        case HandleStatePacked::Retired: return "Retired";
        case HandleStatePacked::Sleeping: return "Sleeping";
        case HandleStatePacked::Pending: return "Pending";
        case HandleStatePacked::Evicted: return "Evicted";
    }
    return "?";
}

// ChannelMixerFast: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixerFast {
public:
    void add(const VoiceChannelMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixerFast> voices_;
};

// EpochAllocatorLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class EpochAllocatorLocal {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchTableShared: reflected CRC table for polynomial 0xBD93493D.
static const uint32_t kBatchTableShared[256] = {
    0x00000000u, 0x290523B0u, 0x520A4760u, 0x7B0F64D0u, 0xA4148EC0u, 0x8D11AD70u,
    0xF61EC9A0u, 0xDF1BEA10u, 0x330F8FFBu, 0x1A0AAC4Bu, 0x6105C89Bu, 0x4800EB2Bu,
    0x971B013Bu, 0xBE1E228Bu, 0xC511465Bu, 0xEC1465EBu, 0x661F1FF6u, 0x4F1A3C46u,
    0x34155896u, 0x1D107B26u, 0xC20B9136u, 0xEB0EB286u, 0x9001D656u, 0xB904F5E6u,
    0x5510900Du, 0x7C15B3BDu, 0x071AD76Du, 0x2E1FF4DDu, 0xF1041ECDu, 0xD8013D7Du,
    0xA30E59ADu, 0x8A0B7A1Du, 0xCC3E3FECu, 0xE53B1C5Cu, 0x9E34788Cu, 0xB7315B3Cu,
    0x682AB12Cu, 0x412F929Cu, 0x3A20F64Cu, 0x1325D5FCu, 0xFF31B017u, 0xD63493A7u,
    0xAD3BF777u, 0x843ED4C7u, 0x5B253ED7u, 0x72201D67u, 0x092F79B7u, 0x202A5A07u,
    0xAA21201Au, 0x832403AAu, 0xF82B677Au, 0xD12E44CAu, 0x0E35AEDAu, 0x27308D6Au,
    0x5C3FE9BAu, 0x753ACA0Au, 0x992EAFE1u, 0xB02B8C51u, 0xCB24E881u, 0xE221CB31u,
    0x3D3A2121u, 0x143F0291u, 0x6F306641u, 0x463545F1u, 0xE35AEDA3u, 0xCA5FCE13u,
    0xB150AAC3u, 0x98558973u, 0x474E6363u, 0x6E4B40D3u, 0x15442403u, 0x3C4107B3u,
    0xD0556258u, 0xF95041E8u, 0x825F2538u, 0xAB5A0688u, 0x7441EC98u, 0x5D44CF28u,
    0x264BABF8u, 0x0F4E8848u, 0x8545F255u, 0xAC40D1E5u, 0xD74FB535u, 0xFE4A9685u,
    0x21517C95u, 0x08545F25u, 0x735B3BF5u, 0x5A5E1845u, 0xB64A7DAEu, 0x9F4F5E1Eu,
    0xE4403ACEu, 0xCD45197Eu, 0x125EF36Eu, 0x3B5BD0DEu, 0x4054B40Eu, 0x695197BEu,
    0x2F64D24Fu, 0x0661F1FFu, 0x7D6E952Fu, 0x546BB69Fu, 0x8B705C8Fu, 0xA2757F3Fu,
    0xD97A1BEFu, 0xF07F385Fu, 0x1C6B5DB4u, 0x356E7E04u, 0x4E611AD4u, 0x67643964u,
    0xB87FD374u, 0x917AF0C4u, 0xEA759414u, 0xC370B7A4u, 0x497BCDB9u, 0x607EEE09u,
    0x1B718AD9u, 0x3274A969u, 0xED6F4379u, 0xC46A60C9u, 0xBF650419u, 0x966027A9u,
    0x7A744242u, 0x537161F2u, 0x287E0522u, 0x017B2692u, 0xDE60CC82u, 0xF765EF32u,
    0x8C6A8BE2u, 0xA56FA852u, 0xBD93493Du, 0x94966A8Du, 0xEF990E5Du, 0xC69C2DEDu,
    0x1987C7FDu, 0x3082E44Du, 0x4B8D809Du, 0x6288A32Du, 0x8E9CC6C6u, 0xA799E576u,
    0xDC9681A6u, 0xF593A216u, 0x2A884806u, 0x038D6BB6u, 0x78820F66u, 0x51872CD6u,
    0xDB8C56CBu, 0xF289757Bu, 0x898611ABu, 0xA083321Bu, 0x7F98D80Bu, 0x569DFBBBu,
    0x2D929F6Bu, 0x0497BCDBu, 0xE883D930u, 0xC186FA80u, 0xBA899E50u, 0x938CBDE0u,
    0x4C9757F0u, 0x65927440u, 0x1E9D1090u, 0x37983320u, 0x71AD76D1u, 0x58A85561u,
    0x23A731B1u, 0x0AA21201u, 0xD5B9F811u, 0xFCBCDBA1u, 0x87B3BF71u, 0xAEB69CC1u,
    0x42A2F92Au, 0x6BA7DA9Au, 0x10A8BE4Au, 0x39AD9DFAu, 0xE6B677EAu, 0xCFB3545Au,
    0xB4BC308Au, 0x9DB9133Au, 0x17B26927u, 0x3EB74A97u, 0x45B82E47u, 0x6CBD0DF7u,
    0xB3A6E7E7u, 0x9AA3C457u, 0xE1ACA087u, 0xC8A98337u, 0x24BDE6DCu, 0x0DB8C56Cu,
    0x76B7A1BCu, 0x5FB2820Cu, 0x80A9681Cu, 0xA9AC4BACu, 0xD2A32F7Cu, 0xFBA60CCCu,
    0x5EC9A49Eu, 0x77CC872Eu, 0x0CC3E3FEu, 0x25C6C04Eu, 0xFADD2A5Eu, 0xD3D809EEu,
    0xA8D76D3Eu, 0x81D24E8Eu, 0x6DC62B65u, 0x44C308D5u, 0x3FCC6C05u, 0x16C94FB5u,
    0xC9D2A5A5u, 0xE0D78615u, 0x9BD8E2C5u, 0xB2DDC175u, 0x38D6BB68u, 0x11D398D8u,
    0x6ADCFC08u, 0x43D9DFB8u, 0x9CC235A8u, 0xB5C71618u, 0xCEC872C8u, 0xE7CD5178u,
    0x0BD93493u, 0x22DC1723u, 0x59D373F3u, 0x70D65043u, 0xAFCDBA53u, 0x86C899E3u,
    0xFDC7FD33u, 0xD4C2DE83u, 0x92F79B72u, 0xBBF2B8C2u, 0xC0FDDC12u, 0xE9F8FFA2u,
    0x36E315B2u, 0x1FE63602u, 0x64E952D2u, 0x4DEC7162u, 0xA1F81489u, 0x88FD3739u,
    0xF3F253E9u, 0xDAF77059u, 0x05EC9A49u, 0x2CE9B9F9u, 0x57E6DD29u, 0x7EE3FE99u,
    0xF4E88484u, 0xDDEDA734u, 0xA6E2C3E4u, 0x8FE7E054u, 0x50FC0A44u, 0x79F929F4u,
    0x02F64D24u, 0x2BF36E94u, 0xC7E70B7Fu, 0xEEE228CFu, 0x95ED4C1Fu, 0xBCE86FAFu,
    0x63F385BFu, 0x4AF6A60Fu, 0x31F9C2DFu, 0x18FCE16Fu,
};
inline uint32_t crcBatchTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
