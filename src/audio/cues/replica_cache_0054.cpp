// src/audio/cues/replica_cache_0054.cpp
// ath engine 41.30-beta -- audio/cues
#include <vector>
#include <array>
#include <algorithm>
#include <memory>
#include <atomic>
#include "ath/render/layer_tracker_0045.h"
#include "ath/ui/frame_sampler_076a.h"

namespace ath::audio {

static constexpr const char* kBuild_0054 = "41.30-beta";

// VoiceMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// FrameMixerEx: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerEx {
public:
    void add(const VoiceFrameMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerEx> voices_;
};

// TokenIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TokenIndex {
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

// LayerTable: reflected CRC table for polynomial 0xE8C6333D.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x3F0529FCu, 0x7E0A53F8u, 0x410F7A04u, 0xFC14A7F0u, 0xC3118E0Cu,
    0x821EF408u, 0xBD1BDDF4u, 0x29A5299Bu, 0x16A00067u, 0x57AF7A63u, 0x68AA539Fu,
    0xD5B18E6Bu, 0xEAB4A797u, 0xABBBDD93u, 0x94BEF46Fu, 0x534A5336u, 0x6C4F7ACAu,
    0x2D4000CEu, 0x12452932u, 0xAF5EF4C6u, 0x905BDD3Au, 0xD154A73Eu, 0xEE518EC2u,
    0x7AEF7AADu, 0x45EA5351u, 0x04E52955u, 0x3BE000A9u, 0x86FBDD5Du, 0xB9FEF4A1u,
    0xF8F18EA5u, 0xC7F4A759u, 0xA694A66Cu, 0x99918F90u, 0xD89EF594u, 0xE79BDC68u,
    0x5A80019Cu, 0x65852860u, 0x248A5264u, 0x1B8F7B98u, 0x8F318FF7u, 0xB034A60Bu,
    0xF13BDC0Fu, 0xCE3EF5F3u, 0x73252807u, 0x4C2001FBu, 0x0D2F7BFFu, 0x322A5203u,
    0xF5DEF55Au, 0xCADBDCA6u, 0x8BD4A6A2u, 0xB4D18F5Eu, 0x09CA52AAu, 0x36CF7B56u,
    0x77C00152u, 0x48C528AEu, 0xDC7BDCC1u, 0xE37EF53Du, 0xA2718F39u, 0x9D74A6C5u,
    0x206F7B31u, 0x1F6A52CDu, 0x5E6528C9u, 0x61600135u, 0x9CA52AA3u, 0xA3A0035Fu,
    0xE2AF795Bu, 0xDDAA50A7u, 0x60B18D53u, 0x5FB4A4AFu, 0x1EBBDEABu, 0x21BEF757u,
    0xB5000338u, 0x8A052AC4u, 0xCB0A50C0u, 0xF40F793Cu, 0x4914A4C8u, 0x76118D34u,
    0x371EF730u, 0x081BDECCu, 0xCFEF7995u, 0xF0EA5069u, 0xB1E52A6Du, 0x8EE00391u,
    0x33FBDE65u, 0x0CFEF799u, 0x4DF18D9Du, 0x72F4A461u, 0xE64A500Eu, 0xD94F79F2u,
    0x984003F6u, 0xA7452A0Au, 0x1A5EF7FEu, 0x255BDE02u, 0x6454A406u, 0x5B518DFAu,
    0x3A318CCFu, 0x0534A533u, 0x443BDF37u, 0x7B3EF6CBu, 0xC6252B3Fu, 0xF92002C3u,
    0xB82F78C7u, 0x872A513Bu, 0x1394A554u, 0x2C918CA8u, 0x6D9EF6ACu, 0x529BDF50u,
    0xEF8002A4u, 0xD0852B58u, 0x918A515Cu, 0xAE8F78A0u, 0x697BDFF9u, 0x567EF605u,
    0x17718C01u, 0x2874A5FDu, 0x956F7809u, 0xAA6A51F5u, 0xEB652BF1u, 0xD460020Du,
    0x40DEF662u, 0x7FDBDF9Eu, 0x3ED4A59Au, 0x01D18C66u, 0xBCCA5192u, 0x83CF786Eu,
    0xC2C0026Au, 0xFDC52B96u, 0xE8C6333Du, 0xD7C31AC1u, 0x96CC60C5u, 0xA9C94939u,
    0x14D294CDu, 0x2BD7BD31u, 0x6AD8C735u, 0x55DDEEC9u, 0xC1631AA6u, 0xFE66335Au,
    0xBF69495Eu, 0x806C60A2u, 0x3D77BD56u, 0x027294AAu, 0x437DEEAEu, 0x7C78C752u,
    0xBB8C600Bu, 0x848949F7u, 0xC58633F3u, 0xFA831A0Fu, 0x4798C7FBu, 0x789DEE07u,
    0x39929403u, 0x0697BDFFu, 0x92294990u, 0xAD2C606Cu, 0xEC231A68u, 0xD3263394u,
    0x6E3DEE60u, 0x5138C79Cu, 0x1037BD98u, 0x2F329464u, 0x4E529551u, 0x7157BCADu,
    0x3058C6A9u, 0x0F5DEF55u, 0xB24632A1u, 0x8D431B5Du, 0xCC4C6159u, 0xF34948A5u,
    0x67F7BCCAu, 0x58F29536u, 0x19FDEF32u, 0x26F8C6CEu, 0x9BE31B3Au, 0xA4E632C6u,
    0xE5E948C2u, 0xDAEC613Eu, 0x1D18C667u, 0x221DEF9Bu, 0x6312959Fu, 0x5C17BC63u,
    0xE10C6197u, 0xDE09486Bu, 0x9F06326Fu, 0xA0031B93u, 0x34BDEFFCu, 0x0BB8C600u,
    0x4AB7BC04u, 0x75B295F8u, 0xC8A9480Cu, 0xF7AC61F0u, 0xB6A31BF4u, 0x89A63208u,
    0x7463199Eu, 0x4B663062u, 0x0A694A66u, 0x356C639Au, 0x8877BE6Eu, 0xB7729792u,
    0xF67DED96u, 0xC978C46Au, 0x5DC63005u, 0x62C319F9u, 0x23CC63FDu, 0x1CC94A01u,
    0xA1D297F5u, 0x9ED7BE09u, 0xDFD8C40Du, 0xE0DDEDF1u, 0x27294AA8u, 0x182C6354u,
    0x59231950u, 0x662630ACu, 0xDB3DED58u, 0xE438C4A4u, 0xA537BEA0u, 0x9A32975Cu,
    0x0E8C6333u, 0x31894ACFu, 0x708630CBu, 0x4F831937u, 0xF298C4C3u, 0xCD9DED3Fu,
    0x8C92973Bu, 0xB397BEC7u, 0xD2F7BFF2u, 0xEDF2960Eu, 0xACFDEC0Au, 0x93F8C5F6u,
    0x2EE31802u, 0x11E631FEu, 0x50E94BFAu, 0x6FEC6206u, 0xFB529669u, 0xC457BF95u,
    0x8558C591u, 0xBA5DEC6Du, 0x07463199u, 0x38431865u, 0x794C6261u, 0x46494B9Du,
    0x81BDECC4u, 0xBEB8C538u, 0xFFB7BF3Cu, 0xC0B296C0u, 0x7DA94B34u, 0x42AC62C8u,
    0x03A318CCu, 0x3CA63130u, 0xA818C55Fu, 0x971DECA3u, 0xD61296A7u, 0xE917BF5Bu,
    0x540C62AFu, 0x6B094B53u, 0x2A063157u, 0x150318ABu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
