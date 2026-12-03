// src/audio/stream/entry_pool_01ed.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <mutex>
#include <thread>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <functional>
#include <cmath>
#include <string>

namespace ath::audio {

static constexpr const char* kBuild_01ed = "41.30-beta";

// PacketMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoicePacketMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixerStable {
public:
    void add(const VoicePacketMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixerStable> voices_;
};

// PixelSamplerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class PixelSamplerEx {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphPlanner {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkTableFast: reflected CRC table for polynomial 0xF160F947.
static const uint32_t kChunkTableFast[256] = {
    0x00000000u, 0xD1339A29u, 0x40A6C6DDu, 0x91955CF4u, 0x814D8DBAu, 0x507E1793u,
    0xC1EB4B67u, 0x10D8D14Eu, 0xE05AE9FBu, 0x316973D2u, 0xA0FC2F26u, 0x71CFB50Fu,
    0x61176441u, 0xB024FE68u, 0x21B1A29Cu, 0xF08238B5u, 0x22742179u, 0xF347BB50u,
    0x62D2E7A4u, 0xB3E17D8Du, 0xA339ACC3u, 0x720A36EAu, 0xE39F6A1Eu, 0x32ACF037u,
    0xC22EC882u, 0x131D52ABu, 0x82880E5Fu, 0x53BB9476u, 0x43634538u, 0x9250DF11u,
    0x03C583E5u, 0xD2F619CCu, 0x44E842F2u, 0x95DBD8DBu, 0x044E842Fu, 0xD57D1E06u,
    0xC5A5CF48u, 0x14965561u, 0x85030995u, 0x543093BCu, 0xA4B2AB09u, 0x75813120u,
    0xE4146DD4u, 0x3527F7FDu, 0x25FF26B3u, 0xF4CCBC9Au, 0x6559E06Eu, 0xB46A7A47u,
    0x669C638Bu, 0xB7AFF9A2u, 0x263AA556u, 0xF7093F7Fu, 0xE7D1EE31u, 0x36E27418u,
    0xA77728ECu, 0x7644B2C5u, 0x86C68A70u, 0x57F51059u, 0xC6604CADu, 0x1753D684u,
    0x078B07CAu, 0xD6B89DE3u, 0x472DC117u, 0x961E5B3Eu, 0x89D085E4u, 0x58E31FCDu,
    0xC9764339u, 0x1845D910u, 0x089D085Eu, 0xD9AE9277u, 0x483BCE83u, 0x990854AAu,
    0x698A6C1Fu, 0xB8B9F636u, 0x292CAAC2u, 0xF81F30EBu, 0xE8C7E1A5u, 0x39F47B8Cu,
    0xA8612778u, 0x7952BD51u, 0xABA4A49Du, 0x7A973EB4u, 0xEB026240u, 0x3A31F869u,
    0x2AE92927u, 0xFBDAB30Eu, 0x6A4FEFFAu, 0xBB7C75D3u, 0x4BFE4D66u, 0x9ACDD74Fu,
    0x0B588BBBu, 0xDA6B1192u, 0xCAB3C0DCu, 0x1B805AF5u, 0x8A150601u, 0x5B269C28u,
    0xCD38C716u, 0x1C0B5D3Fu, 0x8D9E01CBu, 0x5CAD9BE2u, 0x4C754AACu, 0x9D46D085u,
    0x0CD38C71u, 0xDDE01658u, 0x2D622EEDu, 0xFC51B4C4u, 0x6DC4E830u, 0xBCF77219u,
    0xAC2FA357u, 0x7D1C397Eu, 0xEC89658Au, 0x3DBAFFA3u, 0xEF4CE66Fu, 0x3E7F7C46u,
    0xAFEA20B2u, 0x7ED9BA9Bu, 0x6E016BD5u, 0xBF32F1FCu, 0x2EA7AD08u, 0xFF943721u,
    0x0F160F94u, 0xDE2595BDu, 0x4FB0C949u, 0x9E835360u, 0x8E5B822Eu, 0x5F681807u,
    0xCEFD44F3u, 0x1FCEDEDAu, 0xF160F947u, 0x2053636Eu, 0xB1C63F9Au, 0x60F5A5B3u,
    0x702D74FDu, 0xA11EEED4u, 0x308BB220u, 0xE1B82809u, 0x113A10BCu, 0xC0098A95u,
    0x519CD661u, 0x80AF4C48u, 0x90779D06u, 0x4144072Fu, 0xD0D15BDBu, 0x01E2C1F2u,
    0xD314D83Eu, 0x02274217u, 0x93B21EE3u, 0x428184CAu, 0x52595584u, 0x836ACFADu,
    0x12FF9359u, 0xC3CC0970u, 0x334E31C5u, 0xE27DABECu, 0x73E8F718u, 0xA2DB6D31u,
    0xB203BC7Fu, 0x63302656u, 0xF2A57AA2u, 0x2396E08Bu, 0xB588BBB5u, 0x64BB219Cu,
    0xF52E7D68u, 0x241DE741u, 0x34C5360Fu, 0xE5F6AC26u, 0x7463F0D2u, 0xA5506AFBu,
    0x55D2524Eu, 0x84E1C867u, 0x15749493u, 0xC4470EBAu, 0xD49FDFF4u, 0x05AC45DDu,
    0x94391929u, 0x450A8300u, 0x97FC9ACCu, 0x46CF00E5u, 0xD75A5C11u, 0x0669C638u,
    0x16B11776u, 0xC7828D5Fu, 0x5617D1ABu, 0x87244B82u, 0x77A67337u, 0xA695E91Eu,
    0x3700B5EAu, 0xE6332FC3u, 0xF6EBFE8Du, 0x27D864A4u, 0xB64D3850u, 0x677EA279u,
    0x78B07CA3u, 0xA983E68Au, 0x3816BA7Eu, 0xE9252057u, 0xF9FDF119u, 0x28CE6B30u,
    0xB95B37C4u, 0x6868ADEDu, 0x98EA9558u, 0x49D90F71u, 0xD84C5385u, 0x097FC9ACu,
    0x19A718E2u, 0xC89482CBu, 0x5901DE3Fu, 0x88324416u, 0x5AC45DDAu, 0x8BF7C7F3u,
    0x1A629B07u, 0xCB51012Eu, 0xDB89D060u, 0x0ABA4A49u, 0x9B2F16BDu, 0x4A1C8C94u,
    0xBA9EB421u, 0x6BAD2E08u, 0xFA3872FCu, 0x2B0BE8D5u, 0x3BD3399Bu, 0xEAE0A3B2u,
    0x7B75FF46u, 0xAA46656Fu, 0x3C583E51u, 0xED6BA478u, 0x7CFEF88Cu, 0xADCD62A5u,
    0xBD15B3EBu, 0x6C2629C2u, 0xFDB37536u, 0x2C80EF1Fu, 0xDC02D7AAu, 0x0D314D83u,
    0x9CA41177u, 0x4D978B5Eu, 0x5D4F5A10u, 0x8C7CC039u, 0x1DE99CCDu, 0xCCDA06E4u,
    0x1E2C1F28u, 0xCF1F8501u, 0x5E8AD9F5u, 0x8FB943DCu, 0x9F619292u, 0x4E5208BBu,
    0xDFC7544Fu, 0x0EF4CE66u, 0xFE76F6D3u, 0x2F456CFAu, 0xBED0300Eu, 0x6FE3AA27u,
    0x7F3B7B69u, 0xAE08E140u, 0x3F9DBDB4u, 0xEEAE279Du,
};
inline uint32_t crcChunkTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
