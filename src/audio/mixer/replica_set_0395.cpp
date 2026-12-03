// src/audio/mixer/replica_set_0395.cpp
// ath engine 41.30-beta -- audio/mixer
#include <thread>
#include <mutex>
#include <memory>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace ath::audio {

static constexpr const char* kBuild_0395 = "41.30-beta";

// ShardTableDense: reflected CRC table for polynomial 0xACE75B09.
static const uint32_t kShardTableDense[256] = {
    0x00000000u, 0x8B9D9179u, 0x4EF594E1u, 0xC5680598u, 0x9DEB29C2u, 0x1676B8BBu,
    0xD31EBD23u, 0x58832C5Au, 0x6218E597u, 0xE98574EEu, 0x2CED7176u, 0xA770E00Fu,
    0xFFF3CC55u, 0x746E5D2Cu, 0xB10658B4u, 0x3A9BC9CDu, 0xC431CB2Eu, 0x4FAC5A57u,
    0x8AC45FCFu, 0x0159CEB6u, 0x59DAE2ECu, 0xD2477395u, 0x172F760Du, 0x9CB2E774u,
    0xA6292EB9u, 0x2DB4BFC0u, 0xE8DCBA58u, 0x63412B21u, 0x3BC2077Bu, 0xB05F9602u,
    0x7537939Au, 0xFEAA02E3u, 0xD1AD204Fu, 0x5A30B136u, 0x9F58B4AEu, 0x14C525D7u,
    0x4C46098Du, 0xC7DB98F4u, 0x02B39D6Cu, 0x892E0C15u, 0xB3B5C5D8u, 0x382854A1u,
    0xFD405139u, 0x76DDC040u, 0x2E5EEC1Au, 0xA5C37D63u, 0x60AB78FBu, 0xEB36E982u,
    0x159CEB61u, 0x9E017A18u, 0x5B697F80u, 0xD0F4EEF9u, 0x8877C2A3u, 0x03EA53DAu,
    0xC6825642u, 0x4D1FC73Bu, 0x77840EF6u, 0xFC199F8Fu, 0x39719A17u, 0xB2EC0B6Eu,
    0xEA6F2734u, 0x61F2B64Du, 0xA49AB3D5u, 0x2F0722ACu, 0xFA94F68Du, 0x710967F4u,
    0xB461626Cu, 0x3FFCF315u, 0x677FDF4Fu, 0xECE24E36u, 0x298A4BAEu, 0xA217DAD7u,
    0x988C131Au, 0x13118263u, 0xD67987FBu, 0x5DE41682u, 0x05673AD8u, 0x8EFAABA1u,
    0x4B92AE39u, 0xC00F3F40u, 0x3EA53DA3u, 0xB538ACDAu, 0x7050A942u, 0xFBCD383Bu,
    0xA34E1461u, 0x28D38518u, 0xEDBB8080u, 0x662611F9u, 0x5CBDD834u, 0xD720494Du,
    0x12484CD5u, 0x99D5DDACu, 0xC156F1F6u, 0x4ACB608Fu, 0x8FA36517u, 0x043EF46Eu,
    0x2B39D6C2u, 0xA0A447BBu, 0x65CC4223u, 0xEE51D35Au, 0xB6D2FF00u, 0x3D4F6E79u,
    0xF8276BE1u, 0x73BAFA98u, 0x49213355u, 0xC2BCA22Cu, 0x07D4A7B4u, 0x8C4936CDu,
    0xD4CA1A97u, 0x5F578BEEu, 0x9A3F8E76u, 0x11A21F0Fu, 0xEF081DECu, 0x64958C95u,
    0xA1FD890Du, 0x2A601874u, 0x72E3342Eu, 0xF97EA557u, 0x3C16A0CFu, 0xB78B31B6u,
    0x8D10F87Bu, 0x068D6902u, 0xC3E56C9Au, 0x4878FDE3u, 0x10FBD1B9u, 0x9B6640C0u,
    0x5E0E4558u, 0xD593D421u, 0xACE75B09u, 0x277ACA70u, 0xE212CFE8u, 0x698F5E91u,
    0x310C72CBu, 0xBA91E3B2u, 0x7FF9E62Au, 0xF4647753u, 0xCEFFBE9Eu, 0x45622FE7u,
    0x800A2A7Fu, 0x0B97BB06u, 0x5314975Cu, 0xD8890625u, 0x1DE103BDu, 0x967C92C4u,
    0x68D69027u, 0xE34B015Eu, 0x262304C6u, 0xADBE95BFu, 0xF53DB9E5u, 0x7EA0289Cu,
    0xBBC82D04u, 0x3055BC7Du, 0x0ACE75B0u, 0x8153E4C9u, 0x443BE151u, 0xCFA67028u,
    0x97255C72u, 0x1CB8CD0Bu, 0xD9D0C893u, 0x524D59EAu, 0x7D4A7B46u, 0xF6D7EA3Fu,
    0x33BFEFA7u, 0xB8227EDEu, 0xE0A15284u, 0x6B3CC3FDu, 0xAE54C665u, 0x25C9571Cu,
    0x1F529ED1u, 0x94CF0FA8u, 0x51A70A30u, 0xDA3A9B49u, 0x82B9B713u, 0x0924266Au,
    0xCC4C23F2u, 0x47D1B28Bu, 0xB97BB068u, 0x32E62111u, 0xF78E2489u, 0x7C13B5F0u,
    0x249099AAu, 0xAF0D08D3u, 0x6A650D4Bu, 0xE1F89C32u, 0xDB6355FFu, 0x50FEC486u,
    0x9596C11Eu, 0x1E0B5067u, 0x46887C3Du, 0xCD15ED44u, 0x087DE8DCu, 0x83E079A5u,
    0x5673AD84u, 0xDDEE3CFDu, 0x18863965u, 0x931BA81Cu, 0xCB988446u, 0x4005153Fu,
    0x856D10A7u, 0x0EF081DEu, 0x346B4813u, 0xBFF6D96Au, 0x7A9EDCF2u, 0xF1034D8Bu,
    0xA98061D1u, 0x221DF0A8u, 0xE775F530u, 0x6CE86449u, 0x924266AAu, 0x19DFF7D3u,
    0xDCB7F24Bu, 0x572A6332u, 0x0FA94F68u, 0x8434DE11u, 0x415CDB89u, 0xCAC14AF0u,
    0xF05A833Du, 0x7BC71244u, 0xBEAF17DCu, 0x353286A5u, 0x6DB1AAFFu, 0xE62C3B86u,
    0x23443E1Eu, 0xA8D9AF67u, 0x87DE8DCBu, 0x0C431CB2u, 0xC92B192Au, 0x42B68853u,
    0x1A35A409u, 0x91A83570u, 0x54C030E8u, 0xDF5DA191u, 0xE5C6685Cu, 0x6E5BF925u,
    0xAB33FCBDu, 0x20AE6DC4u, 0x782D419Eu, 0xF3B0D0E7u, 0x36D8D57Fu, 0xBD454406u,
    0x43EF46E5u, 0xC872D79Cu, 0x0D1AD204u, 0x8687437Du, 0xDE046F27u, 0x5599FE5Eu,
    0x90F1FBC6u, 0x1B6C6ABFu, 0x21F7A372u, 0xAA6A320Bu, 0x6F023793u, 0xE49FA6EAu,
    0xBC1C8AB0u, 0x37811BC9u, 0xF2E91E51u, 0x79748F28u,
};
inline uint32_t crcShardTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketTable: reflected CRC table for polynomial 0xC7769911.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x738A75A5u, 0xE714EB4Au, 0x949E9EEFu, 0x40C4E4B7u, 0x334E9112u,
    0xA7D00FFDu, 0xD45A7A58u, 0x8189C96Eu, 0xF203BCCBu, 0x669D2224u, 0x15175781u,
    0xC14D2DD9u, 0xB2C7587Cu, 0x2659C693u, 0x55D3B336u, 0x8DFEA0FFu, 0xFE74D55Au,
    0x6AEA4BB5u, 0x19603E10u, 0xCD3A4448u, 0xBEB031EDu, 0x2A2EAF02u, 0x59A4DAA7u,
    0x0C776991u, 0x7FFD1C34u, 0xEB6382DBu, 0x98E9F77Eu, 0x4CB38D26u, 0x3F39F883u,
    0xABA7666Cu, 0xD82D13C9u, 0x951073DDu, 0xE69A0678u, 0x72049897u, 0x018EED32u,
    0xD5D4976Au, 0xA65EE2CFu, 0x32C07C20u, 0x414A0985u, 0x1499BAB3u, 0x6713CF16u,
    0xF38D51F9u, 0x8007245Cu, 0x545D5E04u, 0x27D72BA1u, 0xB349B54Eu, 0xC0C3C0EBu,
    0x18EED322u, 0x6B64A687u, 0xFFFA3868u, 0x8C704DCDu, 0x582A3795u, 0x2BA04230u,
    0xBF3EDCDFu, 0xCCB4A97Au, 0x99671A4Cu, 0xEAED6FE9u, 0x7E73F106u, 0x0DF984A3u,
    0xD9A3FEFBu, 0xAA298B5Eu, 0x3EB715B1u, 0x4D3D6014u, 0xA4CDD599u, 0xD747A03Cu,
    0x43D93ED3u, 0x30534B76u, 0xE409312Eu, 0x9783448Bu, 0x031DDA64u, 0x7097AFC1u,
    0x25441CF7u, 0x56CE6952u, 0xC250F7BDu, 0xB1DA8218u, 0x6580F840u, 0x160A8DE5u,
    0x8294130Au, 0xF11E66AFu, 0x29337566u, 0x5AB900C3u, 0xCE279E2Cu, 0xBDADEB89u,
    0x69F791D1u, 0x1A7DE474u, 0x8EE37A9Bu, 0xFD690F3Eu, 0xA8BABC08u, 0xDB30C9ADu,
    0x4FAE5742u, 0x3C2422E7u, 0xE87E58BFu, 0x9BF42D1Au, 0x0F6AB3F5u, 0x7CE0C650u,
    0x31DDA644u, 0x4257D3E1u, 0xD6C94D0Eu, 0xA54338ABu, 0x711942F3u, 0x02933756u,
    0x960DA9B9u, 0xE587DC1Cu, 0xB0546F2Au, 0xC3DE1A8Fu, 0x57408460u, 0x24CAF1C5u,
    0xF0908B9Du, 0x831AFE38u, 0x178460D7u, 0x640E1572u, 0xBC2306BBu, 0xCFA9731Eu,
    0x5B37EDF1u, 0x28BD9854u, 0xFCE7E20Cu, 0x8F6D97A9u, 0x1BF30946u, 0x68797CE3u,
    0x3DAACFD5u, 0x4E20BA70u, 0xDABE249Fu, 0xA934513Au, 0x7D6E2B62u, 0x0EE45EC7u,
    0x9A7AC028u, 0xE9F0B58Du, 0xC7769911u, 0xB4FCECB4u, 0x2062725Bu, 0x53E807FEu,
    0x87B27DA6u, 0xF4380803u, 0x60A696ECu, 0x132CE349u, 0x46FF507Fu, 0x357525DAu,
    0xA1EBBB35u, 0xD261CE90u, 0x063BB4C8u, 0x75B1C16Du, 0xE12F5F82u, 0x92A52A27u,
    0x4A8839EEu, 0x39024C4Bu, 0xAD9CD2A4u, 0xDE16A701u, 0x0A4CDD59u, 0x79C6A8FCu,
    0xED583613u, 0x9ED243B6u, 0xCB01F080u, 0xB88B8525u, 0x2C151BCAu, 0x5F9F6E6Fu,
    0x8BC51437u, 0xF84F6192u, 0x6CD1FF7Du, 0x1F5B8AD8u, 0x5266EACCu, 0x21EC9F69u,
    0xB5720186u, 0xC6F87423u, 0x12A20E7Bu, 0x61287BDEu, 0xF5B6E531u, 0x863C9094u,
    0xD3EF23A2u, 0xA0655607u, 0x34FBC8E8u, 0x4771BD4Du, 0x932BC715u, 0xE0A1B2B0u,
    0x743F2C5Fu, 0x07B559FAu, 0xDF984A33u, 0xAC123F96u, 0x388CA179u, 0x4B06D4DCu,
    0x9F5CAE84u, 0xECD6DB21u, 0x784845CEu, 0x0BC2306Bu, 0x5E11835Du, 0x2D9BF6F8u,
    0xB9056817u, 0xCA8F1DB2u, 0x1ED567EAu, 0x6D5F124Fu, 0xF9C18CA0u, 0x8A4BF905u,
    0x63BB4C88u, 0x1031392Du, 0x84AFA7C2u, 0xF725D267u, 0x237FA83Fu, 0x50F5DD9Au,
    0xC46B4375u, 0xB7E136D0u, 0xE23285E6u, 0x91B8F043u, 0x05266EACu, 0x76AC1B09u,
    0xA2F66151u, 0xD17C14F4u, 0x45E28A1Bu, 0x3668FFBEu, 0xEE45EC77u, 0x9DCF99D2u,
    0x0951073Du, 0x7ADB7298u, 0xAE8108C0u, 0xDD0B7D65u, 0x4995E38Au, 0x3A1F962Fu,
    0x6FCC2519u, 0x1C4650BCu, 0x88D8CE53u, 0xFB52BBF6u, 0x2F08C1AEu, 0x5C82B40Bu,
    0xC81C2AE4u, 0xBB965F41u, 0xF6AB3F55u, 0x85214AF0u, 0x11BFD41Fu, 0x6235A1BAu,
    0xB66FDBE2u, 0xC5E5AE47u, 0x517B30A8u, 0x22F1450Du, 0x7722F63Bu, 0x04A8839Eu,
    0x90361D71u, 0xE3BC68D4u, 0x37E6128Cu, 0x446C6729u, 0xD0F2F9C6u, 0xA3788C63u,
    0x7B559FAAu, 0x08DFEA0Fu, 0x9C4174E0u, 0xEFCB0145u, 0x3B917B1Du, 0x481B0EB8u,
    0xDC859057u, 0xAF0FE5F2u, 0xFADC56C4u, 0x89562361u, 0x1DC8BD8Eu, 0x6E42C82Bu,
    0xBA18B273u, 0xC992C7D6u, 0x5D0C5939u, 0x2E862C9Cu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphArenaLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class GlyphArenaLocal {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphMixerLite: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixerLite {
public:
    void add(const VoiceGlyphMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixerLite> voices_;
};

// EpochMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceEpochMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixer {
public:
    void add(const VoiceEpochMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixer> voices_;
};

// CursorMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCursorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixer {
public:
    void add(const VoiceCursorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixer> voices_;
};

// AnchorMixerLite: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerLite {
public:
    void add(const VoiceAnchorMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerLite> voices_;
};

// FrameMixerMt: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerMt {
public:
    void add(const VoiceFrameMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerMt> voices_;
};

// ChannelTable: reflected CRC table for polynomial 0x6C10F0E1.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x124FC88Fu, 0x249F911Eu, 0x36D05991u, 0x493F223Cu, 0x5B70EAB3u,
    0x6DA0B322u, 0x7FEF7BADu, 0x4A5FA5BBu, 0x58106D34u, 0x6EC034A5u, 0x7C8FFC2Au,
    0x03608787u, 0x112F4F08u, 0x27FF1699u, 0x35B0DE16u, 0x4C9EAAB5u, 0x5ED1623Au,
    0x68013BABu, 0x7A4EF324u, 0x05A18889u, 0x17EE4006u, 0x213E1997u, 0x3371D118u,
    0x06C10F0Eu, 0x148EC781u, 0x225E9E10u, 0x3011569Fu, 0x4FFE2D32u, 0x5DB1E5BDu,
    0x6B61BC2Cu, 0x792E74A3u, 0x411CB4A9u, 0x53537C26u, 0x658325B7u, 0x77CCED38u,
    0x08239695u, 0x1A6C5E1Au, 0x2CBC078Bu, 0x3EF3CF04u, 0x0B431112u, 0x190CD99Du,
    0x2FDC800Cu, 0x3D934883u, 0x427C332Eu, 0x5033FBA1u, 0x66E3A230u, 0x74AC6ABFu,
    0x0D821E1Cu, 0x1FCDD693u, 0x291D8F02u, 0x3B52478Du, 0x44BD3C20u, 0x56F2F4AFu,
    0x6022AD3Eu, 0x726D65B1u, 0x47DDBBA7u, 0x55927328u, 0x63422AB9u, 0x710DE236u,
    0x0EE2999Bu, 0x1CAD5114u, 0x2A7D0885u, 0x3832C00Au, 0x5A188891u, 0x4857401Eu,
    0x7E87198Fu, 0x6CC8D100u, 0x1327AAADu, 0x01686222u, 0x37B83BB3u, 0x25F7F33Cu,
    0x10472D2Au, 0x0208E5A5u, 0x34D8BC34u, 0x269774BBu, 0x59780F16u, 0x4B37C799u,
    0x7DE79E08u, 0x6FA85687u, 0x16862224u, 0x04C9EAABu, 0x3219B33Au, 0x20567BB5u,
    0x5FB90018u, 0x4DF6C897u, 0x7B269106u, 0x69695989u, 0x5CD9879Fu, 0x4E964F10u,
    0x78461681u, 0x6A09DE0Eu, 0x15E6A5A3u, 0x07A96D2Cu, 0x317934BDu, 0x2336FC32u,
    0x1B043C38u, 0x094BF4B7u, 0x3F9BAD26u, 0x2DD465A9u, 0x523B1E04u, 0x4074D68Bu,
    0x76A48F1Au, 0x64EB4795u, 0x515B9983u, 0x4314510Cu, 0x75C4089Du, 0x678BC012u,
    0x1864BBBFu, 0x0A2B7330u, 0x3CFB2AA1u, 0x2EB4E22Eu, 0x579A968Du, 0x45D55E02u,
    0x73050793u, 0x614ACF1Cu, 0x1EA5B4B1u, 0x0CEA7C3Eu, 0x3A3A25AFu, 0x2875ED20u,
    0x1DC53336u, 0x0F8AFBB9u, 0x395AA228u, 0x2B156AA7u, 0x54FA110Au, 0x46B5D985u,
    0x70658014u, 0x622A489Bu, 0x6C10F0E1u, 0x7E5F386Eu, 0x488F61FFu, 0x5AC0A970u,
    0x252FD2DDu, 0x37601A52u, 0x01B043C3u, 0x13FF8B4Cu, 0x264F555Au, 0x34009DD5u,
    0x02D0C444u, 0x109F0CCBu, 0x6F707766u, 0x7D3FBFE9u, 0x4BEFE678u, 0x59A02EF7u,
    0x208E5A54u, 0x32C192DBu, 0x0411CB4Au, 0x165E03C5u, 0x69B17868u, 0x7BFEB0E7u,
    0x4D2EE976u, 0x5F6121F9u, 0x6AD1FFEFu, 0x789E3760u, 0x4E4E6EF1u, 0x5C01A67Eu,
    0x23EEDDD3u, 0x31A1155Cu, 0x07714CCDu, 0x153E8442u, 0x2D0C4448u, 0x3F438CC7u,
    0x0993D556u, 0x1BDC1DD9u, 0x64336674u, 0x767CAEFBu, 0x40ACF76Au, 0x52E33FE5u,
    0x6753E1F3u, 0x751C297Cu, 0x43CC70EDu, 0x5183B862u, 0x2E6CC3CFu, 0x3C230B40u,
    0x0AF352D1u, 0x18BC9A5Eu, 0x6192EEFDu, 0x73DD2672u, 0x450D7FE3u, 0x5742B76Cu,
    0x28ADCCC1u, 0x3AE2044Eu, 0x0C325DDFu, 0x1E7D9550u, 0x2BCD4B46u, 0x398283C9u,
    0x0F52DA58u, 0x1D1D12D7u, 0x62F2697Au, 0x70BDA1F5u, 0x466DF864u, 0x542230EBu,
    0x36087870u, 0x2447B0FFu, 0x1297E96Eu, 0x00D821E1u, 0x7F375A4Cu, 0x6D7892C3u,
    0x5BA8CB52u, 0x49E703DDu, 0x7C57DDCBu, 0x6E181544u, 0x58C84CD5u, 0x4A87845Au,
    0x3568FFF7u, 0x27273778u, 0x11F76EE9u, 0x03B8A666u, 0x7A96D2C5u, 0x68D91A4Au,
    0x5E0943DBu, 0x4C468B54u, 0x33A9F0F9u, 0x21E63876u, 0x173661E7u, 0x0579A968u,
    0x30C9777Eu, 0x2286BFF1u, 0x1456E660u, 0x06192EEFu, 0x79F65542u, 0x6BB99DCDu,
    0x5D69C45Cu, 0x4F260CD3u, 0x7714CCD9u, 0x655B0456u, 0x538B5DC7u, 0x41C49548u,
    0x3E2BEEE5u, 0x2C64266Au, 0x1AB47FFBu, 0x08FBB774u, 0x3D4B6962u, 0x2F04A1EDu,
    0x19D4F87Cu, 0x0B9B30F3u, 0x74744B5Eu, 0x663B83D1u, 0x50EBDA40u, 0x42A412CFu,
    0x3B8A666Cu, 0x29C5AEE3u, 0x1F15F772u, 0x0D5A3FFDu, 0x72B54450u, 0x60FA8CDFu,
    0x562AD54Eu, 0x44651DC1u, 0x71D5C3D7u, 0x639A0B58u, 0x554A52C9u, 0x47059A46u,
    0x38EAE1EBu, 0x2AA52964u, 0x1C7570F5u, 0x0E3AB87Au,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerSparse {
public:
    void add(const VoiceTokenMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerSparse> voices_;
};

// SlotTableDense: reflected CRC table for polynomial 0x429EC985.
static const uint32_t kSlotTableDense[256] = {
    0x00000000u, 0x4956A04Cu, 0x1790D393u, 0x5EC673DFu, 0x2F21A726u, 0x6677076Au,
    0x38B174B5u, 0x71E7D4F9u, 0x5E434E4Cu, 0x1715EE00u, 0x49D39DDFu, 0x00853D93u,
    0x7162E96Au, 0x38344926u, 0x66F23AF9u, 0x2FA49AB5u, 0x39BB0F93u, 0x70EDAFDFu,
    0x2E2BDC00u, 0x677D7C4Cu, 0x169AA8B5u, 0x5FCC08F9u, 0x010A7B26u, 0x485CDB6Au,
    0x67F841DFu, 0x2EAEE193u, 0x7068924Cu, 0x393E3200u, 0x48D9E6F9u, 0x018F46B5u,
    0x5F49356Au, 0x161F9526u, 0x73761F26u, 0x3A20BF6Au, 0x64E6CCB5u, 0x2DB06CF9u,
    0x5C57B800u, 0x1501184Cu, 0x4BC76B93u, 0x0291CBDFu, 0x2D35516Au, 0x6463F126u,
    0x3AA582F9u, 0x73F322B5u, 0x0214F64Cu, 0x4B425600u, 0x158425DFu, 0x5CD28593u,
    0x4ACD10B5u, 0x039BB0F9u, 0x5D5DC326u, 0x140B636Au, 0x65ECB793u, 0x2CBA17DFu,
    0x727C6400u, 0x3B2AC44Cu, 0x148E5EF9u, 0x5DD8FEB5u, 0x031E8D6Au, 0x4A482D26u,
    0x3BAFF9DFu, 0x72F95993u, 0x2C3F2A4Cu, 0x65698A00u, 0x63D1AD47u, 0x2A870D0Bu,
    0x74417ED4u, 0x3D17DE98u, 0x4CF00A61u, 0x05A6AA2Du, 0x5B60D9F2u, 0x123679BEu,
    0x3D92E30Bu, 0x74C44347u, 0x2A023098u, 0x635490D4u, 0x12B3442Du, 0x5BE5E461u,
    0x052397BEu, 0x4C7537F2u, 0x5A6AA2D4u, 0x133C0298u, 0x4DFA7147u, 0x04ACD10Bu,
    0x754B05F2u, 0x3C1DA5BEu, 0x62DBD661u, 0x2B8D762Du, 0x0429EC98u, 0x4D7F4CD4u,
    0x13B93F0Bu, 0x5AEF9F47u, 0x2B084BBEu, 0x625EEBF2u, 0x3C98982Du, 0x75CE3861u,
    0x10A7B261u, 0x59F1122Du, 0x073761F2u, 0x4E61C1BEu, 0x3F861547u, 0x76D0B50Bu,
    0x2816C6D4u, 0x61406698u, 0x4EE4FC2Du, 0x07B25C61u, 0x59742FBEu, 0x10228FF2u,
    0x61C55B0Bu, 0x2893FB47u, 0x76558898u, 0x3F0328D4u, 0x291CBDF2u, 0x604A1DBEu,
    0x3E8C6E61u, 0x77DACE2Du, 0x063D1AD4u, 0x4F6BBA98u, 0x11ADC947u, 0x58FB690Bu,
    0x775FF3BEu, 0x3E0953F2u, 0x60CF202Du, 0x29998061u, 0x587E5498u, 0x1128F4D4u,
    0x4FEE870Bu, 0x06B82747u, 0x429EC985u, 0x0BC869C9u, 0x550E1A16u, 0x1C58BA5Au,
    0x6DBF6EA3u, 0x24E9CEEFu, 0x7A2FBD30u, 0x33791D7Cu, 0x1CDD87C9u, 0x558B2785u,
    0x0B4D545Au, 0x421BF416u, 0x33FC20EFu, 0x7AAA80A3u, 0x246CF37Cu, 0x6D3A5330u,
    0x7B25C616u, 0x3273665Au, 0x6CB51585u, 0x25E3B5C9u, 0x54046130u, 0x1D52C17Cu,
    0x4394B2A3u, 0x0AC212EFu, 0x2566885Au, 0x6C302816u, 0x32F65BC9u, 0x7BA0FB85u,
    0x0A472F7Cu, 0x43118F30u, 0x1DD7FCEFu, 0x54815CA3u, 0x31E8D6A3u, 0x78BE76EFu,
    0x26780530u, 0x6F2EA57Cu, 0x1EC97185u, 0x579FD1C9u, 0x0959A216u, 0x400F025Au,
    0x6FAB98EFu, 0x26FD38A3u, 0x783B4B7Cu, 0x316DEB30u, 0x408A3FC9u, 0x09DC9F85u,
    0x571AEC5Au, 0x1E4C4C16u, 0x0853D930u, 0x4105797Cu, 0x1FC30AA3u, 0x5695AAEFu,
    0x27727E16u, 0x6E24DE5Au, 0x30E2AD85u, 0x79B40DC9u, 0x5610977Cu, 0x1F463730u,
    0x418044EFu, 0x08D6E4A3u, 0x7931305Au, 0x30679016u, 0x6EA1E3C9u, 0x27F74385u,
    0x214F64C2u, 0x6819C48Eu, 0x36DFB751u, 0x7F89171Du, 0x0E6EC3E4u, 0x473863A8u,
    0x19FE1077u, 0x50A8B03Bu, 0x7F0C2A8Eu, 0x365A8AC2u, 0x689CF91Du, 0x21CA5951u,
    0x502D8DA8u, 0x197B2DE4u, 0x47BD5E3Bu, 0x0EEBFE77u, 0x18F46B51u, 0x51A2CB1Du,
    0x0F64B8C2u, 0x4632188Eu, 0x37D5CC77u, 0x7E836C3Bu, 0x20451FE4u, 0x6913BFA8u,
    0x46B7251Du, 0x0FE18551u, 0x5127F68Eu, 0x187156C2u, 0x6996823Bu, 0x20C02277u,
    0x7E0651A8u, 0x3750F1E4u, 0x52397BE4u, 0x1B6FDBA8u, 0x45A9A877u, 0x0CFF083Bu,
    0x7D18DCC2u, 0x344E7C8Eu, 0x6A880F51u, 0x23DEAF1Du, 0x0C7A35A8u, 0x452C95E4u,
    0x1BEAE63Bu, 0x52BC4677u, 0x235B928Eu, 0x6A0D32C2u, 0x34CB411Du, 0x7D9DE151u,
    0x6B827477u, 0x22D4D43Bu, 0x7C12A7E4u, 0x354407A8u, 0x44A3D351u, 0x0DF5731Du,
    0x533300C2u, 0x1A65A08Eu, 0x35C13A3Bu, 0x7C979A77u, 0x2251E9A8u, 0x6B0749E4u,
    0x1AE09D1Du, 0x53B63D51u, 0x0D704E8Eu, 0x4426EEC2u,
};
inline uint32_t crcSlotTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
