// include/ath/audio/packet_sampler_06f7.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#include <utility>

namespace ath::audio {

static constexpr const char* kBuild_06f7 = "41.30-beta";

// AnchorWindowSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class AnchorWindowSparse {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixer {
public:
    void add(const VoiceChannelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixer> voices_;
};

// TokenTableLite: reflected CRC table for polynomial 0xE49FCCA7.
static const uint32_t kTokenTableLite[256] = {
    0x00000000u, 0x55A0AC45u, 0xAB41588Au, 0xFEE1F4CFu, 0x9FBD285Bu, 0xCA1D841Eu,
    0x34FC70D1u, 0x615CDC94u, 0xF645C9F9u, 0xA3E565BCu, 0x5D049173u, 0x08A43D36u,
    0x69F8E1A2u, 0x3C584DE7u, 0xC2B9B928u, 0x9719156Du, 0x25B40ABDu, 0x7014A6F8u,
    0x8EF55237u, 0xDB55FE72u, 0xBA0922E6u, 0xEFA98EA3u, 0x11487A6Cu, 0x44E8D629u,
    0xD3F1C344u, 0x86516F01u, 0x78B09BCEu, 0x2D10378Bu, 0x4C4CEB1Fu, 0x19EC475Au,
    0xE70DB395u, 0xB2AD1FD0u, 0x4B68157Au, 0x1EC8B93Fu, 0xE0294DF0u, 0xB589E1B5u,
    0xD4D53D21u, 0x81759164u, 0x7F9465ABu, 0x2A34C9EEu, 0xBD2DDC83u, 0xE88D70C6u,
    0x166C8409u, 0x43CC284Cu, 0x2290F4D8u, 0x7730589Du, 0x89D1AC52u, 0xDC710017u,
    0x6EDC1FC7u, 0x3B7CB382u, 0xC59D474Du, 0x903DEB08u, 0xF161379Cu, 0xA4C19BD9u,
    0x5A206F16u, 0x0F80C353u, 0x9899D63Eu, 0xCD397A7Bu, 0x33D88EB4u, 0x667822F1u,
    0x0724FE65u, 0x52845220u, 0xAC65A6EFu, 0xF9C50AAAu, 0x96D02AF4u, 0xC37086B1u,
    0x3D91727Eu, 0x6831DE3Bu, 0x096D02AFu, 0x5CCDAEEAu, 0xA22C5A25u, 0xF78CF660u,
    0x6095E30Du, 0x35354F48u, 0xCBD4BB87u, 0x9E7417C2u, 0xFF28CB56u, 0xAA886713u,
    0x546993DCu, 0x01C93F99u, 0xB3642049u, 0xE6C48C0Cu, 0x182578C3u, 0x4D85D486u,
    0x2CD90812u, 0x7979A457u, 0x87985098u, 0xD238FCDDu, 0x4521E9B0u, 0x108145F5u,
    0xEE60B13Au, 0xBBC01D7Fu, 0xDA9CC1EBu, 0x8F3C6DAEu, 0x71DD9961u, 0x247D3524u,
    0xDDB83F8Eu, 0x881893CBu, 0x76F96704u, 0x2359CB41u, 0x420517D5u, 0x17A5BB90u,
    0xE9444F5Fu, 0xBCE4E31Au, 0x2BFDF677u, 0x7E5D5A32u, 0x80BCAEFDu, 0xD51C02B8u,
    0xB440DE2Cu, 0xE1E07269u, 0x1F0186A6u, 0x4AA12AE3u, 0xF80C3533u, 0xADAC9976u,
    0x534D6DB9u, 0x06EDC1FCu, 0x67B11D68u, 0x3211B12Du, 0xCCF045E2u, 0x9950E9A7u,
    0x0E49FCCAu, 0x5BE9508Fu, 0xA508A440u, 0xF0A80805u, 0x91F4D491u, 0xC45478D4u,
    0x3AB58C1Bu, 0x6F15205Eu, 0xE49FCCA7u, 0xB13F60E2u, 0x4FDE942Du, 0x1A7E3868u,
    0x7B22E4FCu, 0x2E8248B9u, 0xD063BC76u, 0x85C31033u, 0x12DA055Eu, 0x477AA91Bu,
    0xB99B5DD4u, 0xEC3BF191u, 0x8D672D05u, 0xD8C78140u, 0x2626758Fu, 0x7386D9CAu,
    0xC12BC61Au, 0x948B6A5Fu, 0x6A6A9E90u, 0x3FCA32D5u, 0x5E96EE41u, 0x0B364204u,
    0xF5D7B6CBu, 0xA0771A8Eu, 0x376E0FE3u, 0x62CEA3A6u, 0x9C2F5769u, 0xC98FFB2Cu,
    0xA8D327B8u, 0xFD738BFDu, 0x03927F32u, 0x5632D377u, 0xAFF7D9DDu, 0xFA577598u,
    0x04B68157u, 0x51162D12u, 0x304AF186u, 0x65EA5DC3u, 0x9B0BA90Cu, 0xCEAB0549u,
    0x59B21024u, 0x0C12BC61u, 0xF2F348AEu, 0xA753E4EBu, 0xC60F387Fu, 0x93AF943Au,
    0x6D4E60F5u, 0x38EECCB0u, 0x8A43D360u, 0xDFE37F25u, 0x21028BEAu, 0x74A227AFu,
    0x15FEFB3Bu, 0x405E577Eu, 0xBEBFA3B1u, 0xEB1F0FF4u, 0x7C061A99u, 0x29A6B6DCu,
    0xD7474213u, 0x82E7EE56u, 0xE3BB32C2u, 0xB61B9E87u, 0x48FA6A48u, 0x1D5AC60Du,
    0x724FE653u, 0x27EF4A16u, 0xD90EBED9u, 0x8CAE129Cu, 0xEDF2CE08u, 0xB852624Du,
    0x46B39682u, 0x13133AC7u, 0x840A2FAAu, 0xD1AA83EFu, 0x2F4B7720u, 0x7AEBDB65u,
    0x1BB707F1u, 0x4E17ABB4u, 0xB0F65F7Bu, 0xE556F33Eu, 0x57FBECEEu, 0x025B40ABu,
    0xFCBAB464u, 0xA91A1821u, 0xC846C4B5u, 0x9DE668F0u, 0x63079C3Fu, 0x36A7307Au,
    0xA1BE2517u, 0xF41E8952u, 0x0AFF7D9Du, 0x5F5FD1D8u, 0x3E030D4Cu, 0x6BA3A109u,
    0x954255C6u, 0xC0E2F983u, 0x3927F329u, 0x6C875F6Cu, 0x9266ABA3u, 0xC7C607E6u,
    0xA69ADB72u, 0xF33A7737u, 0x0DDB83F8u, 0x587B2FBDu, 0xCF623AD0u, 0x9AC29695u,
    0x6423625Au, 0x3183CE1Fu, 0x50DF128Bu, 0x057FBECEu, 0xFB9E4A01u, 0xAE3EE644u,
    0x1C93F994u, 0x493355D1u, 0xB7D2A11Eu, 0xE2720D5Bu, 0x832ED1CFu, 0xD68E7D8Au,
    0x286F8945u, 0x7DCF2500u, 0xEAD6306Du, 0xBF769C28u, 0x419768E7u, 0x1437C4A2u,
    0x756B1836u, 0x20CBB473u, 0xDE2A40BCu, 0x8B8AECF9u,
};
inline uint32_t crcTokenTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCellMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CellMixer {
public:
    void add(const VoiceCellMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCellMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceCellMixer> voices_;
};

// TileTable: reflected CRC table for polynomial 0x7EB7F639.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x3A428BFAu, 0x748517F4u, 0x4EC79C0Eu, 0x1465C39Bu, 0x2E274861u,
    0x60E0D46Fu, 0x5AA25F95u, 0x28CB8736u, 0x12890CCCu, 0x5C4E90C2u, 0x660C1B38u,
    0x3CAE44ADu, 0x06ECCF57u, 0x482B5359u, 0x7269D8A3u, 0x51970E6Cu, 0x6BD58596u,
    0x25121998u, 0x1F509262u, 0x45F2CDF7u, 0x7FB0460Du, 0x3177DA03u, 0x0B3551F9u,
    0x795C895Au, 0x431E02A0u, 0x0DD99EAEu, 0x379B1554u, 0x6D394AC1u, 0x577BC13Bu,
    0x19BC5D35u, 0x23FED6CFu, 0x5E41F0ABu, 0x64037B51u, 0x2AC4E75Fu, 0x10866CA5u,
    0x4A243330u, 0x7066B8CAu, 0x3EA124C4u, 0x04E3AF3Eu, 0x768A779Du, 0x4CC8FC67u,
    0x020F6069u, 0x384DEB93u, 0x62EFB406u, 0x58AD3FFCu, 0x166AA3F2u, 0x2C282808u,
    0x0FD6FEC7u, 0x3594753Du, 0x7B53E933u, 0x411162C9u, 0x1BB33D5Cu, 0x21F1B6A6u,
    0x6F362AA8u, 0x5574A152u, 0x271D79F1u, 0x1D5FF20Bu, 0x53986E05u, 0x69DAE5FFu,
    0x3378BA6Au, 0x093A3190u, 0x47FDAD9Eu, 0x7DBF2664u, 0x41EC0D25u, 0x7BAE86DFu,
    0x35691AD1u, 0x0F2B912Bu, 0x5589CEBEu, 0x6FCB4544u, 0x210CD94Au, 0x1B4E52B0u,
    0x69278A13u, 0x536501E9u, 0x1DA29DE7u, 0x27E0161Du, 0x7D424988u, 0x4700C272u,
    0x09C75E7Cu, 0x3385D586u, 0x107B0349u, 0x2A3988B3u, 0x64FE14BDu, 0x5EBC9F47u,
    0x041EC0D2u, 0x3E5C4B28u, 0x709BD726u, 0x4AD95CDCu, 0x38B0847Fu, 0x02F20F85u,
    0x4C35938Bu, 0x76771871u, 0x2CD547E4u, 0x1697CC1Eu, 0x58505010u, 0x6212DBEAu,
    0x1FADFD8Eu, 0x25EF7674u, 0x6B28EA7Au, 0x516A6180u, 0x0BC83E15u, 0x318AB5EFu,
    0x7F4D29E1u, 0x450FA21Bu, 0x37667AB8u, 0x0D24F142u, 0x43E36D4Cu, 0x79A1E6B6u,
    0x2303B923u, 0x194132D9u, 0x5786AED7u, 0x6DC4252Du, 0x4E3AF3E2u, 0x74787818u,
    0x3ABFE416u, 0x00FD6FECu, 0x5A5F3079u, 0x601DBB83u, 0x2EDA278Du, 0x1498AC77u,
    0x66F174D4u, 0x5CB3FF2Eu, 0x12746320u, 0x2836E8DAu, 0x7294B74Fu, 0x48D63CB5u,
    0x0611A0BBu, 0x3C532B41u, 0x7EB7F639u, 0x44F57DC3u, 0x0A32E1CDu, 0x30706A37u,
    0x6AD235A2u, 0x5090BE58u, 0x1E572256u, 0x2415A9ACu, 0x567C710Fu, 0x6C3EFAF5u,
    0x22F966FBu, 0x18BBED01u, 0x4219B294u, 0x785B396Eu, 0x369CA560u, 0x0CDE2E9Au,
    0x2F20F855u, 0x156273AFu, 0x5BA5EFA1u, 0x61E7645Bu, 0x3B453BCEu, 0x0107B034u,
    0x4FC02C3Au, 0x7582A7C0u, 0x07EB7F63u, 0x3DA9F499u, 0x736E6897u, 0x492CE36Du,
    0x138EBCF8u, 0x29CC3702u, 0x670BAB0Cu, 0x5D4920F6u, 0x20F60692u, 0x1AB48D68u,
    0x54731166u, 0x6E319A9Cu, 0x3493C509u, 0x0ED14EF3u, 0x4016D2FDu, 0x7A545907u,
    0x083D81A4u, 0x327F0A5Eu, 0x7CB89650u, 0x46FA1DAAu, 0x1C58423Fu, 0x261AC9C5u,
    0x68DD55CBu, 0x529FDE31u, 0x716108FEu, 0x4B238304u, 0x05E41F0Au, 0x3FA694F0u,
    0x6504CB65u, 0x5F46409Fu, 0x1181DC91u, 0x2BC3576Bu, 0x59AA8FC8u, 0x63E80432u,
    0x2D2F983Cu, 0x176D13C6u, 0x4DCF4C53u, 0x778DC7A9u, 0x394A5BA7u, 0x0308D05Du,
    0x3F5BFB1Cu, 0x051970E6u, 0x4BDEECE8u, 0x719C6712u, 0x2B3E3887u, 0x117CB37Du,
    0x5FBB2F73u, 0x65F9A489u, 0x17907C2Au, 0x2DD2F7D0u, 0x63156BDEu, 0x5957E024u,
    0x03F5BFB1u, 0x39B7344Bu, 0x7770A845u, 0x4D3223BFu, 0x6ECCF570u, 0x548E7E8Au,
    0x1A49E284u, 0x200B697Eu, 0x7AA936EBu, 0x40EBBD11u, 0x0E2C211Fu, 0x346EAAE5u,
    0x46077246u, 0x7C45F9BCu, 0x328265B2u, 0x08C0EE48u, 0x5262B1DDu, 0x68203A27u,
    0x26E7A629u, 0x1CA52DD3u, 0x611A0BB7u, 0x5B58804Du, 0x159F1C43u, 0x2FDD97B9u,
    0x757FC82Cu, 0x4F3D43D6u, 0x01FADFD8u, 0x3BB85422u, 0x49D18C81u, 0x7393077Bu,
    0x3D549B75u, 0x0716108Fu, 0x5DB44F1Au, 0x67F6C4E0u, 0x293158EEu, 0x1373D314u,
    0x308D05DBu, 0x0ACF8E21u, 0x4408122Fu, 0x7E4A99D5u, 0x24E8C640u, 0x1EAA4DBAu,
    0x506DD1B4u, 0x6A2F5A4Eu, 0x184682EDu, 0x22040917u, 0x6CC39519u, 0x56811EE3u,
    0x0C234176u, 0x3661CA8Cu, 0x78A65682u, 0x42E4DD78u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
