// src/audio/mixer/shard_mixer_0079.cpp
// ath engine 41.30-beta -- audio/mixer
#include <cmath>
#include <functional>
#include <cstddef>
#include <condition_variable>
#include <algorithm>
#include <memory>
#include "ath/ui/socket_set_005a.h"

namespace ath::audio {

static constexpr const char* kBuild_0079 = "41.30-beta";

// EntryTable: reflected CRC table for polynomial 0xCEEE7D29.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x921D2DC2u, 0xB9E6A1D7u, 0x2BFB8C15u, 0xEE11B9FDu, 0x7C0C943Fu,
    0x57F7182Au, 0xC5EA35E8u, 0x41FF89A9u, 0xD3E2A46Bu, 0xF819287Eu, 0x6A0405BCu,
    0xAFEE3054u, 0x3DF31D96u, 0x16089183u, 0x8415BC41u, 0x83FF1352u, 0x11E23E90u,
    0x3A19B285u, 0xA8049F47u, 0x6DEEAAAFu, 0xFFF3876Du, 0xD4080B78u, 0x461526BAu,
    0xC2009AFBu, 0x501DB739u, 0x7BE63B2Cu, 0xE9FB16EEu, 0x2C112306u, 0xBE0C0EC4u,
    0x95F782D1u, 0x07EAAF13u, 0x9A22DCF7u, 0x083FF135u, 0x23C47D20u, 0xB1D950E2u,
    0x7433650Au, 0xE62E48C8u, 0xCDD5C4DDu, 0x5FC8E91Fu, 0xDBDD555Eu, 0x49C0789Cu,
    0x623BF489u, 0xF026D94Bu, 0x35CCECA3u, 0xA7D1C161u, 0x8C2A4D74u, 0x1E3760B6u,
    0x19DDCFA5u, 0x8BC0E267u, 0xA03B6E72u, 0x322643B0u, 0xF7CC7658u, 0x65D15B9Au,
    0x4E2AD78Fu, 0xDC37FA4Du, 0x5822460Cu, 0xCA3F6BCEu, 0xE1C4E7DBu, 0x73D9CA19u,
    0xB633FFF1u, 0x242ED233u, 0x0FD55E26u, 0x9DC873E4u, 0xA99943BDu, 0x3B846E7Fu,
    0x107FE26Au, 0x8262CFA8u, 0x4788FA40u, 0xD595D782u, 0xFE6E5B97u, 0x6C737655u,
    0xE866CA14u, 0x7A7BE7D6u, 0x51806BC3u, 0xC39D4601u, 0x067773E9u, 0x946A5E2Bu,
    0xBF91D23Eu, 0x2D8CFFFCu, 0x2A6650EFu, 0xB87B7D2Du, 0x9380F138u, 0x019DDCFAu,
    0xC477E912u, 0x566AC4D0u, 0x7D9148C5u, 0xEF8C6507u, 0x6B99D946u, 0xF984F484u,
    0xD27F7891u, 0x40625553u, 0x858860BBu, 0x17954D79u, 0x3C6EC16Cu, 0xAE73ECAEu,
    0x33BB9F4Au, 0xA1A6B288u, 0x8A5D3E9Du, 0x1840135Fu, 0xDDAA26B7u, 0x4FB70B75u,
    0x644C8760u, 0xF651AAA2u, 0x724416E3u, 0xE0593B21u, 0xCBA2B734u, 0x59BF9AF6u,
    0x9C55AF1Eu, 0x0E4882DCu, 0x25B30EC9u, 0xB7AE230Bu, 0xB0448C18u, 0x2259A1DAu,
    0x09A22DCFu, 0x9BBF000Du, 0x5E5535E5u, 0xCC481827u, 0xE7B39432u, 0x75AEB9F0u,
    0xF1BB05B1u, 0x63A62873u, 0x485DA466u, 0xDA4089A4u, 0x1FAABC4Cu, 0x8DB7918Eu,
    0xA64C1D9Bu, 0x34513059u, 0xCEEE7D29u, 0x5CF350EBu, 0x7708DCFEu, 0xE515F13Cu,
    0x20FFC4D4u, 0xB2E2E916u, 0x99196503u, 0x0B0448C1u, 0x8F11F480u, 0x1D0CD942u,
    0x36F75557u, 0xA4EA7895u, 0x61004D7Du, 0xF31D60BFu, 0xD8E6ECAAu, 0x4AFBC168u,
    0x4D116E7Bu, 0xDF0C43B9u, 0xF4F7CFACu, 0x66EAE26Eu, 0xA300D786u, 0x311DFA44u,
    0x1AE67651u, 0x88FB5B93u, 0x0CEEE7D2u, 0x9EF3CA10u, 0xB5084605u, 0x27156BC7u,
    0xE2FF5E2Fu, 0x70E273EDu, 0x5B19FFF8u, 0xC904D23Au, 0x54CCA1DEu, 0xC6D18C1Cu,
    0xED2A0009u, 0x7F372DCBu, 0xBADD1823u, 0x28C035E1u, 0x033BB9F4u, 0x91269436u,
    0x15332877u, 0x872E05B5u, 0xACD589A0u, 0x3EC8A462u, 0xFB22918Au, 0x693FBC48u,
    0x42C4305Du, 0xD0D91D9Fu, 0xD733B28Cu, 0x452E9F4Eu, 0x6ED5135Bu, 0xFCC83E99u,
    0x39220B71u, 0xAB3F26B3u, 0x80C4AAA6u, 0x12D98764u, 0x96CC3B25u, 0x04D116E7u,
    0x2F2A9AF2u, 0xBD37B730u, 0x78DD82D8u, 0xEAC0AF1Au, 0xC13B230Fu, 0x53260ECDu,
    0x67773E94u, 0xF56A1356u, 0xDE919F43u, 0x4C8CB281u, 0x89668769u, 0x1B7BAAABu,
    0x308026BEu, 0xA29D0B7Cu, 0x2688B73Du, 0xB4959AFFu, 0x9F6E16EAu, 0x0D733B28u,
    0xC8990EC0u, 0x5A842302u, 0x717FAF17u, 0xE36282D5u, 0xE4882DC6u, 0x76950004u,
    0x5D6E8C11u, 0xCF73A1D3u, 0x0A99943Bu, 0x9884B9F9u, 0xB37F35ECu, 0x2162182Eu,
    0xA577A46Fu, 0x376A89ADu, 0x1C9105B8u, 0x8E8C287Au, 0x4B661D92u, 0xD97B3050u,
    0xF280BC45u, 0x609D9187u, 0xFD55E263u, 0x6F48CFA1u, 0x44B343B4u, 0xD6AE6E76u,
    0x13445B9Eu, 0x8159765Cu, 0xAAA2FA49u, 0x38BFD78Bu, 0xBCAA6BCAu, 0x2EB74608u,
    0x054CCA1Du, 0x9751E7DFu, 0x52BBD237u, 0xC0A6FFF5u, 0xEB5D73E0u, 0x79405E22u,
    0x7EAAF131u, 0xECB7DCF3u, 0xC74C50E6u, 0x55517D24u, 0x90BB48CCu, 0x02A6650Eu,
    0x295DE91Bu, 0xBB40C4D9u, 0x3F557898u, 0xAD48555Au, 0x86B3D94Fu, 0x14AEF48Du,
    0xD144C165u, 0x4359ECA7u, 0x68A260B2u, 0xFABF4D70u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketMixerStable: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBucketMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BucketMixerStable {
public:
    void add(const VoiceBucketMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBucketMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceBucketMixerStable> voices_;
};

// BatchRingSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BatchRingSparse {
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

// ReplicaMixerShared: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceReplicaMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ReplicaMixerShared {
public:
    void add(const VoiceReplicaMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceReplicaMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceReplicaMixerShared> voices_;
};

} // namespace ath::audio
