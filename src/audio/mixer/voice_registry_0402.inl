// src/audio/mixer/voice_registry_0402.inl
// ath engine 41.30-beta -- audio/mixer
#include <mutex>
#include <string>
#include <new>
#include <memory>
#include <algorithm>
#include <cstring>
#include <array>
#include <vector>
#include <atomic>
#include "ath/ui/frame_scheduler_0e2c.h"

namespace ath::audio {

static constexpr const char* kBuild_0402 = "41.30-beta";

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// EntryMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixerLite {
public:
    void add(const VoiceEntryMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixerLite> voices_;
};

// ChunkScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChunkScheduler {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeTable: reflected CRC table for polynomial 0x1E0E0A5F.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x0F432112u, 0x1E864224u, 0x11C56336u, 0x011090F7u, 0x0E53B1E5u,
    0x1F96D2D3u, 0x10D5F3C1u, 0x022121EEu, 0x0D6200FCu, 0x1CA763CAu, 0x13E442D8u,
    0x0331B119u, 0x0C72900Bu, 0x1DB7F33Du, 0x12F4D22Fu, 0x044243DCu, 0x0B0162CEu,
    0x1AC401F8u, 0x158720EAu, 0x0552D32Bu, 0x0A11F239u, 0x1BD4910Fu, 0x1497B01Du,
    0x06636232u, 0x09204320u, 0x18E52016u, 0x17A60104u, 0x0773F2C5u, 0x0830D3D7u,
    0x19F5B0E1u, 0x16B691F3u, 0x088487B8u, 0x07C7A6AAu, 0x1602C59Cu, 0x1941E48Eu,
    0x0994174Fu, 0x06D7365Du, 0x1712556Bu, 0x18517479u, 0x0AA5A656u, 0x05E68744u,
    0x1423E472u, 0x1B60C560u, 0x0BB536A1u, 0x04F617B3u, 0x15337485u, 0x1A705597u,
    0x0CC6C464u, 0x0385E576u, 0x12408640u, 0x1D03A752u, 0x0DD65493u, 0x02957581u,
    0x135016B7u, 0x1C1337A5u, 0x0EE7E58Au, 0x01A4C498u, 0x1061A7AEu, 0x1F2286BCu,
    0x0FF7757Du, 0x00B4546Fu, 0x11713759u, 0x1E32164Bu, 0x11090F70u, 0x1E4A2E62u,
    0x0F8F4D54u, 0x00CC6C46u, 0x10199F87u, 0x1F5ABE95u, 0x0E9FDDA3u, 0x01DCFCB1u,
    0x13282E9Eu, 0x1C6B0F8Cu, 0x0DAE6CBAu, 0x02ED4DA8u, 0x1238BE69u, 0x1D7B9F7Bu,
    0x0CBEFC4Du, 0x03FDDD5Fu, 0x154B4CACu, 0x1A086DBEu, 0x0BCD0E88u, 0x048E2F9Au,
    0x145BDC5Bu, 0x1B18FD49u, 0x0ADD9E7Fu, 0x059EBF6Du, 0x176A6D42u, 0x18294C50u,
    0x09EC2F66u, 0x06AF0E74u, 0x167AFDB5u, 0x1939DCA7u, 0x08FCBF91u, 0x07BF9E83u,
    0x198D88C8u, 0x16CEA9DAu, 0x070BCAECu, 0x0848EBFEu, 0x189D183Fu, 0x17DE392Du,
    0x061B5A1Bu, 0x09587B09u, 0x1BACA926u, 0x14EF8834u, 0x052AEB02u, 0x0A69CA10u,
    0x1ABC39D1u, 0x15FF18C3u, 0x043A7BF5u, 0x0B795AE7u, 0x1DCFCB14u, 0x128CEA06u,
    0x03498930u, 0x0C0AA822u, 0x1CDF5BE3u, 0x139C7AF1u, 0x025919C7u, 0x0D1A38D5u,
    0x1FEEEAFAu, 0x10ADCBE8u, 0x0168A8DEu, 0x0E2B89CCu, 0x1EFE7A0Du, 0x11BD5B1Fu,
    0x00783829u, 0x0F3B193Bu, 0x1E0E0A5Fu, 0x114D2B4Du, 0x0088487Bu, 0x0FCB6969u,
    0x1F1E9AA8u, 0x105DBBBAu, 0x0198D88Cu, 0x0EDBF99Eu, 0x1C2F2BB1u, 0x136C0AA3u,
    0x02A96995u, 0x0DEA4887u, 0x1D3FBB46u, 0x127C9A54u, 0x03B9F962u, 0x0CFAD870u,
    0x1A4C4983u, 0x150F6891u, 0x04CA0BA7u, 0x0B892AB5u, 0x1B5CD974u, 0x141FF866u,
    0x05DA9B50u, 0x0A99BA42u, 0x186D686Du, 0x172E497Fu, 0x06EB2A49u, 0x09A80B5Bu,
    0x197DF89Au, 0x163ED988u, 0x07FBBABEu, 0x08B89BACu, 0x168A8DE7u, 0x19C9ACF5u,
    0x080CCFC3u, 0x074FEED1u, 0x179A1D10u, 0x18D93C02u, 0x091C5F34u, 0x065F7E26u,
    0x14ABAC09u, 0x1BE88D1Bu, 0x0A2DEE2Du, 0x056ECF3Fu, 0x15BB3CFEu, 0x1AF81DECu,
    0x0B3D7EDAu, 0x047E5FC8u, 0x12C8CE3Bu, 0x1D8BEF29u, 0x0C4E8C1Fu, 0x030DAD0Du,
    0x13D85ECCu, 0x1C9B7FDEu, 0x0D5E1CE8u, 0x021D3DFAu, 0x10E9EFD5u, 0x1FAACEC7u,
    0x0E6FADF1u, 0x012C8CE3u, 0x11F97F22u, 0x1EBA5E30u, 0x0F7F3D06u, 0x003C1C14u,
    0x0F07052Fu, 0x0044243Du, 0x1181470Bu, 0x1EC26619u, 0x0E1795D8u, 0x0154B4CAu,
    0x1091D7FCu, 0x1FD2F6EEu, 0x0D2624C1u, 0x026505D3u, 0x13A066E5u, 0x1CE347F7u,
    0x0C36B436u, 0x03759524u, 0x12B0F612u, 0x1DF3D700u, 0x0B4546F3u, 0x040667E1u,
    0x15C304D7u, 0x1A8025C5u, 0x0A55D604u, 0x0516F716u, 0x14D39420u, 0x1B90B532u,
    0x0964671Du, 0x0627460Fu, 0x17E22539u, 0x18A1042Bu, 0x0874F7EAu, 0x0737D6F8u,
    0x16F2B5CEu, 0x19B194DCu, 0x07838297u, 0x08C0A385u, 0x1905C0B3u, 0x1646E1A1u,
    0x06931260u, 0x09D03372u, 0x18155044u, 0x17567156u, 0x05A2A379u, 0x0AE1826Bu,
    0x1B24E15Du, 0x1467C04Fu, 0x04B2338Eu, 0x0BF1129Cu, 0x1A3471AAu, 0x157750B8u,
    0x03C1C14Bu, 0x0C82E059u, 0x1D47836Fu, 0x1204A27Du, 0x02D151BCu, 0x0D9270AEu,
    0x1C571398u, 0x1314328Au, 0x01E0E0A5u, 0x0EA3C1B7u, 0x1F66A281u, 0x10258393u,
    0x00F07052u, 0x0FB35140u, 0x1E763276u, 0x11351364u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
