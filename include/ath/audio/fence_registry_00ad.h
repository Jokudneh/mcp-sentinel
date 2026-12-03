// include/ath/audio/fence_registry_00ad.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <array>
#include <string>

namespace ath::audio {

static constexpr const char* kBuild_00ad = "41.30-beta";

// ShardMixerLinear: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceShardMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixerLinear {
public:
    void add(const VoiceShardMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixerLinear> voices_;
};

// SpanTable: reflected CRC table for polynomial 0x129B9FE3.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x03159342u, 0x062B2684u, 0x053EB5C6u, 0x0C564D08u, 0x0F43DE4Au,
    0x0A7D6B8Cu, 0x0968F8CEu, 0x18AC9A10u, 0x1BB90952u, 0x1E87BC94u, 0x1D922FD6u,
    0x14FAD718u, 0x17EF445Au, 0x12D1F19Cu, 0x11C462DEu, 0x146E0BE7u, 0x177B98A5u,
    0x12452D63u, 0x1150BE21u, 0x183846EFu, 0x1B2DD5ADu, 0x1E13606Bu, 0x1D06F329u,
    0x0CC291F7u, 0x0FD702B5u, 0x0AE9B773u, 0x09FC2431u, 0x0094DCFFu, 0x03814FBDu,
    0x06BFFA7Bu, 0x05AA6939u, 0x0DEB2809u, 0x0EFEBB4Bu, 0x0BC00E8Du, 0x08D59DCFu,
    0x01BD6501u, 0x02A8F643u, 0x07964385u, 0x0483D0C7u, 0x1547B219u, 0x1652215Bu,
    0x136C949Du, 0x107907DFu, 0x1911FF11u, 0x1A046C53u, 0x1F3AD995u, 0x1C2F4AD7u,
    0x198523EEu, 0x1A90B0ACu, 0x1FAE056Au, 0x1CBB9628u, 0x15D36EE6u, 0x16C6FDA4u,
    0x13F84862u, 0x10EDDB20u, 0x0129B9FEu, 0x023C2ABCu, 0x07029F7Au, 0x04170C38u,
    0x0D7FF4F6u, 0x0E6A67B4u, 0x0B54D272u, 0x08414130u, 0x1BD65012u, 0x18C3C350u,
    0x1DFD7696u, 0x1EE8E5D4u, 0x17801D1Au, 0x14958E58u, 0x11AB3B9Eu, 0x12BEA8DCu,
    0x037ACA02u, 0x006F5940u, 0x0551EC86u, 0x06447FC4u, 0x0F2C870Au, 0x0C391448u,
    0x0907A18Eu, 0x0A1232CCu, 0x0FB85BF5u, 0x0CADC8B7u, 0x09937D71u, 0x0A86EE33u,
    0x03EE16FDu, 0x00FB85BFu, 0x05C53079u, 0x06D0A33Bu, 0x1714C1E5u, 0x140152A7u,
    0x113FE761u, 0x122A7423u, 0x1B428CEDu, 0x18571FAFu, 0x1D69AA69u, 0x1E7C392Bu,
    0x163D781Bu, 0x1528EB59u, 0x10165E9Fu, 0x1303CDDDu, 0x1A6B3513u, 0x197EA651u,
    0x1C401397u, 0x1F5580D5u, 0x0E91E20Bu, 0x0D847149u, 0x08BAC48Fu, 0x0BAF57CDu,
    0x02C7AF03u, 0x01D23C41u, 0x04EC8987u, 0x07F91AC5u, 0x025373FCu, 0x0146E0BEu,
    0x04785578u, 0x076DC63Au, 0x0E053EF4u, 0x0D10ADB6u, 0x082E1870u, 0x0B3B8B32u,
    0x1AFFE9ECu, 0x19EA7AAEu, 0x1CD4CF68u, 0x1FC15C2Au, 0x16A9A4E4u, 0x15BC37A6u,
    0x10828260u, 0x13971122u, 0x129B9FE3u, 0x118E0CA1u, 0x14B0B967u, 0x17A52A25u,
    0x1ECDD2EBu, 0x1DD841A9u, 0x18E6F46Fu, 0x1BF3672Du, 0x0A3705F3u, 0x092296B1u,
    0x0C1C2377u, 0x0F09B035u, 0x066148FBu, 0x0574DBB9u, 0x004A6E7Fu, 0x035FFD3Du,
    0x06F59404u, 0x05E00746u, 0x00DEB280u, 0x03CB21C2u, 0x0AA3D90Cu, 0x09B64A4Eu,
    0x0C88FF88u, 0x0F9D6CCAu, 0x1E590E14u, 0x1D4C9D56u, 0x18722890u, 0x1B67BBD2u,
    0x120F431Cu, 0x111AD05Eu, 0x14246598u, 0x1731F6DAu, 0x1F70B7EAu, 0x1C6524A8u,
    0x195B916Eu, 0x1A4E022Cu, 0x1326FAE2u, 0x103369A0u, 0x150DDC66u, 0x16184F24u,
    0x07DC2DFAu, 0x04C9BEB8u, 0x01F70B7Eu, 0x02E2983Cu, 0x0B8A60F2u, 0x089FF3B0u,
    0x0DA14676u, 0x0EB4D534u, 0x0B1EBC0Du, 0x080B2F4Fu, 0x0D359A89u, 0x0E2009CBu,
    0x0748F105u, 0x045D6247u, 0x0163D781u, 0x027644C3u, 0x13B2261Du, 0x10A7B55Fu,
    0x15990099u, 0x168C93DBu, 0x1FE46B15u, 0x1CF1F857u, 0x19CF4D91u, 0x1ADADED3u,
    0x094DCFF1u, 0x0A585CB3u, 0x0F66E975u, 0x0C737A37u, 0x051B82F9u, 0x060E11BBu,
    0x0330A47Du, 0x0025373Fu, 0x11E155E1u, 0x12F4C6A3u, 0x17CA7365u, 0x14DFE027u,
    0x1DB718E9u, 0x1EA28BABu, 0x1B9C3E6Du, 0x1889AD2Fu, 0x1D23C416u, 0x1E365754u,
    0x1B08E292u, 0x181D71D0u, 0x1175891Eu, 0x12601A5Cu, 0x175EAF9Au, 0x144B3CD8u,
    0x058F5E06u, 0x069ACD44u, 0x03A47882u, 0x00B1EBC0u, 0x09D9130Eu, 0x0ACC804Cu,
    0x0FF2358Au, 0x0CE7A6C8u, 0x04A6E7F8u, 0x07B374BAu, 0x028DC17Cu, 0x0198523Eu,
    0x08F0AAF0u, 0x0BE539B2u, 0x0EDB8C74u, 0x0DCE1F36u, 0x1C0A7DE8u, 0x1F1FEEAAu,
    0x1A215B6Cu, 0x1934C82Eu, 0x105C30E0u, 0x1349A3A2u, 0x16771664u, 0x15628526u,
    0x10C8EC1Fu, 0x13DD7F5Du, 0x16E3CA9Bu, 0x15F659D9u, 0x1C9EA117u, 0x1F8B3255u,
    0x1AB58793u, 0x19A014D1u, 0x0864760Fu, 0x0B71E54Du, 0x0E4F508Bu, 0x0D5AC3C9u,
    0x04323B07u, 0x0727A845u, 0x02191D83u, 0x010C8EC1u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixer> voices_;
};

// LaneTable: reflected CRC table for polynomial 0x6CD80DD5.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x78791F58u, 0x2942251Bu, 0x513B3A43u, 0x52844A36u, 0x2AFD556Eu,
    0x7BC66F2Du, 0x03BF7075u, 0x7CB88FC7u, 0x04C1909Fu, 0x55FAAADCu, 0x2D83B584u,
    0x2E3CC5F1u, 0x5645DAA9u, 0x077EE0EAu, 0x7F07FFB2u, 0x20C10425u, 0x58B81B7Du,
    0x0983213Eu, 0x71FA3E66u, 0x72454E13u, 0x0A3C514Bu, 0x5B076B08u, 0x237E7450u,
    0x5C798BE2u, 0x240094BAu, 0x753BAEF9u, 0x0D42B1A1u, 0x0EFDC1D4u, 0x7684DE8Cu,
    0x27BFE4CFu, 0x5FC6FB97u, 0x4182084Au, 0x39FB1712u, 0x68C02D51u, 0x10B93209u,
    0x1306427Cu, 0x6B7F5D24u, 0x3A446767u, 0x423D783Fu, 0x3D3A878Du, 0x454398D5u,
    0x1478A296u, 0x6C01BDCEu, 0x6FBECDBBu, 0x17C7D2E3u, 0x46FCE8A0u, 0x3E85F7F8u,
    0x61430C6Fu, 0x193A1337u, 0x48012974u, 0x3078362Cu, 0x33C74659u, 0x4BBE5901u,
    0x1A856342u, 0x62FC7C1Au, 0x1DFB83A8u, 0x65829CF0u, 0x34B9A6B3u, 0x4CC0B9EBu,
    0x4F7FC99Eu, 0x3706D6C6u, 0x663DEC85u, 0x1E44F3DDu, 0x5AB40B3Fu, 0x22CD1467u,
    0x73F62E24u, 0x0B8F317Cu, 0x08304109u, 0x70495E51u, 0x21726412u, 0x590B7B4Au,
    0x260C84F8u, 0x5E759BA0u, 0x0F4EA1E3u, 0x7737BEBBu, 0x7488CECEu, 0x0CF1D196u,
    0x5DCAEBD5u, 0x25B3F48Du, 0x7A750F1Au, 0x020C1042u, 0x53372A01u, 0x2B4E3559u,
    0x28F1452Cu, 0x50885A74u, 0x01B36037u, 0x79CA7F6Fu, 0x06CD80DDu, 0x7EB49F85u,
    0x2F8FA5C6u, 0x57F6BA9Eu, 0x5449CAEBu, 0x2C30D5B3u, 0x7D0BEFF0u, 0x0572F0A8u,
    0x1B360375u, 0x634F1C2Du, 0x3274266Eu, 0x4A0D3936u, 0x49B24943u, 0x31CB561Bu,
    0x60F06C58u, 0x18897300u, 0x678E8CB2u, 0x1FF793EAu, 0x4ECCA9A9u, 0x36B5B6F1u,
    0x350AC684u, 0x4D73D9DCu, 0x1C48E39Fu, 0x6431FCC7u, 0x3BF70750u, 0x438E1808u,
    0x12B5224Bu, 0x6ACC3D13u, 0x69734D66u, 0x110A523Eu, 0x4031687Du, 0x38487725u,
    0x474F8897u, 0x3F3697CFu, 0x6E0DAD8Cu, 0x1674B2D4u, 0x15CBC2A1u, 0x6DB2DDF9u,
    0x3C89E7BAu, 0x44F0F8E2u, 0x6CD80DD5u, 0x14A1128Du, 0x459A28CEu, 0x3DE33796u,
    0x3E5C47E3u, 0x462558BBu, 0x171E62F8u, 0x6F677DA0u, 0x10608212u, 0x68199D4Au,
    0x3922A709u, 0x415BB851u, 0x42E4C824u, 0x3A9DD77Cu, 0x6BA6ED3Fu, 0x13DFF267u,
    0x4C1909F0u, 0x346016A8u, 0x655B2CEBu, 0x1D2233B3u, 0x1E9D43C6u, 0x66E45C9Eu,
    0x37DF66DDu, 0x4FA67985u, 0x30A18637u, 0x48D8996Fu, 0x19E3A32Cu, 0x619ABC74u,
    0x6225CC01u, 0x1A5CD359u, 0x4B67E91Au, 0x331EF642u, 0x2D5A059Fu, 0x55231AC7u,
    0x04182084u, 0x7C613FDCu, 0x7FDE4FA9u, 0x07A750F1u, 0x569C6AB2u, 0x2EE575EAu,
    0x51E28A58u, 0x299B9500u, 0x78A0AF43u, 0x00D9B01Bu, 0x0366C06Eu, 0x7B1FDF36u,
    0x2A24E575u, 0x525DFA2Du, 0x0D9B01BAu, 0x75E21EE2u, 0x24D924A1u, 0x5CA03BF9u,
    0x5F1F4B8Cu, 0x276654D4u, 0x765D6E97u, 0x0E2471CFu, 0x71238E7Du, 0x095A9125u,
    0x5861AB66u, 0x2018B43Eu, 0x23A7C44Bu, 0x5BDEDB13u, 0x0AE5E150u, 0x729CFE08u,
    0x366C06EAu, 0x4E1519B2u, 0x1F2E23F1u, 0x67573CA9u, 0x64E84CDCu, 0x1C915384u,
    0x4DAA69C7u, 0x35D3769Fu, 0x4AD4892Du, 0x32AD9675u, 0x6396AC36u, 0x1BEFB36Eu,
    0x1850C31Bu, 0x6029DC43u, 0x3112E600u, 0x496BF958u, 0x16AD02CFu, 0x6ED41D97u,
    0x3FEF27D4u, 0x4796388Cu, 0x442948F9u, 0x3C5057A1u, 0x6D6B6DE2u, 0x151272BAu,
    0x6A158D08u, 0x126C9250u, 0x4357A813u, 0x3B2EB74Bu, 0x3891C73Eu, 0x40E8D866u,
    0x11D3E225u, 0x69AAFD7Du, 0x77EE0EA0u, 0x0F9711F8u, 0x5EAC2BBBu, 0x26D534E3u,
    0x256A4496u, 0x5D135BCEu, 0x0C28618Du, 0x74517ED5u, 0x0B568167u, 0x732F9E3Fu,
    0x2214A47Cu, 0x5A6DBB24u, 0x59D2CB51u, 0x21ABD409u, 0x7090EE4Au, 0x08E9F112u,
    0x572F0A85u, 0x2F5615DDu, 0x7E6D2F9Eu, 0x061430C6u, 0x05AB40B3u, 0x7DD25FEBu,
    0x2CE965A8u, 0x54907AF0u, 0x2B978542u, 0x53EE9A1Au, 0x02D5A059u, 0x7AACBF01u,
    0x7913CF74u, 0x016AD02Cu, 0x5051EA6Fu, 0x2828F537u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanResolverEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SpanResolverEx {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// GlyphMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixer {
public:
    void add(const VoiceGlyphMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixer> voices_;
};

} // namespace ath::audio
