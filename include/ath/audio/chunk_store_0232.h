// include/ath/audio/chunk_store_0232.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <memory>
#include <cstdlib>
#include <condition_variable>
#include <cstddef>
#include <atomic>
#include "ath/audio/tile_writer_05bd.h"

namespace ath::audio {

static constexpr const char* kBuild_0232 = "41.30-beta";

// ShardMixerStable: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceShardMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixerStable {
public:
    void add(const VoiceShardMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixerStable> voices_;
};

// PixelTableDense: reflected CRC table for polynomial 0x1226F041.
static const uint32_t kPixelTableDense[256] = {
    0x00000000u, 0x0E01949Fu, 0x1C03293Eu, 0x1202BDA1u, 0x1C4BB2FFu, 0x124A2660u,
    0x00489BC1u, 0x0E490F5Eu, 0x1CDA857Du, 0x12DB11E2u, 0x00D9AC43u, 0x0ED838DCu,
    0x00913782u, 0x0E90A31Du, 0x1C921EBCu, 0x12938A23u, 0x1DF8EA79u, 0x13F97EE6u,
    0x01FBC347u, 0x0FFA57D8u, 0x01B35886u, 0x0FB2CC19u, 0x1DB071B8u, 0x13B1E527u,
    0x01226F04u, 0x0F23FB9Bu, 0x1D21463Au, 0x1320D2A5u, 0x1D69DDFBu, 0x13684964u,
    0x016AF4C5u, 0x0F6B605Au, 0x1FBC3471u, 0x11BDA0EEu, 0x03BF1D4Fu, 0x0DBE89D0u,
    0x03F7868Eu, 0x0DF61211u, 0x1FF4AFB0u, 0x11F53B2Fu, 0x0366B10Cu, 0x0D672593u,
    0x1F659832u, 0x11640CADu, 0x1F2D03F3u, 0x112C976Cu, 0x032E2ACDu, 0x0D2FBE52u,
    0x0244DE08u, 0x0C454A97u, 0x1E47F736u, 0x104663A9u, 0x1E0F6CF7u, 0x100EF868u,
    0x020C45C9u, 0x0C0DD156u, 0x1E9E5B75u, 0x109FCFEAu, 0x029D724Bu, 0x0C9CE6D4u,
    0x02D5E98Au, 0x0CD47D15u, 0x1ED6C0B4u, 0x10D7542Bu, 0x1B358861u, 0x15341CFEu,
    0x0736A15Fu, 0x093735C0u, 0x077E3A9Eu, 0x097FAE01u, 0x1B7D13A0u, 0x157C873Fu,
    0x07EF0D1Cu, 0x09EE9983u, 0x1BEC2422u, 0x15EDB0BDu, 0x1BA4BFE3u, 0x15A52B7Cu,
    0x07A796DDu, 0x09A60242u, 0x06CD6218u, 0x08CCF687u, 0x1ACE4B26u, 0x14CFDFB9u,
    0x1A86D0E7u, 0x14874478u, 0x0685F9D9u, 0x08846D46u, 0x1A17E765u, 0x141673FAu,
    0x0614CE5Bu, 0x08155AC4u, 0x065C559Au, 0x085DC105u, 0x1A5F7CA4u, 0x145EE83Bu,
    0x0489BC10u, 0x0A88288Fu, 0x188A952Eu, 0x168B01B1u, 0x18C20EEFu, 0x16C39A70u,
    0x04C127D1u, 0x0AC0B34Eu, 0x1853396Du, 0x1652ADF2u, 0x04501053u, 0x0A5184CCu,
    0x04188B92u, 0x0A191F0Du, 0x181BA2ACu, 0x161A3633u, 0x19715669u, 0x1770C2F6u,
    0x05727F57u, 0x0B73EBC8u, 0x053AE496u, 0x0B3B7009u, 0x1939CDA8u, 0x17385937u,
    0x05ABD314u, 0x0BAA478Bu, 0x19A8FA2Au, 0x17A96EB5u, 0x19E061EBu, 0x17E1F574u,
    0x05E348D5u, 0x0BE2DC4Au, 0x1226F041u, 0x1C2764DEu, 0x0E25D97Fu, 0x00244DE0u,
    0x0E6D42BEu, 0x006CD621u, 0x126E6B80u, 0x1C6FFF1Fu, 0x0EFC753Cu, 0x00FDE1A3u,
    0x12FF5C02u, 0x1CFEC89Du, 0x12B7C7C3u, 0x1CB6535Cu, 0x0EB4EEFDu, 0x00B57A62u,
    0x0FDE1A38u, 0x01DF8EA7u, 0x13DD3306u, 0x1DDCA799u, 0x1395A8C7u, 0x1D943C58u,
    0x0F9681F9u, 0x01971566u, 0x13049F45u, 0x1D050BDAu, 0x0F07B67Bu, 0x010622E4u,
    0x0F4F2DBAu, 0x014EB925u, 0x134C0484u, 0x1D4D901Bu, 0x0D9AC430u, 0x039B50AFu,
    0x1199ED0Eu, 0x1F987991u, 0x11D176CFu, 0x1FD0E250u, 0x0DD25FF1u, 0x03D3CB6Eu,
    0x1140414Du, 0x1F41D5D2u, 0x0D436873u, 0x0342FCECu, 0x0D0BF3B2u, 0x030A672Du,
    0x1108DA8Cu, 0x1F094E13u, 0x10622E49u, 0x1E63BAD6u, 0x0C610777u, 0x026093E8u,
    0x0C299CB6u, 0x02280829u, 0x102AB588u, 0x1E2B2117u, 0x0CB8AB34u, 0x02B93FABu,
    0x10BB820Au, 0x1EBA1695u, 0x10F319CBu, 0x1EF28D54u, 0x0CF030F5u, 0x02F1A46Au,
    0x09137820u, 0x0712ECBFu, 0x1510511Eu, 0x1B11C581u, 0x1558CADFu, 0x1B595E40u,
    0x095BE3E1u, 0x075A777Eu, 0x15C9FD5Du, 0x1BC869C2u, 0x09CAD463u, 0x07CB40FCu,
    0x09824FA2u, 0x0783DB3Du, 0x1581669Cu, 0x1B80F203u, 0x14EB9259u, 0x1AEA06C6u,
    0x08E8BB67u, 0x06E92FF8u, 0x08A020A6u, 0x06A1B439u, 0x14A30998u, 0x1AA29D07u,
    0x08311724u, 0x063083BBu, 0x14323E1Au, 0x1A33AA85u, 0x147AA5DBu, 0x1A7B3144u,
    0x08798CE5u, 0x0678187Au, 0x16AF4C51u, 0x18AED8CEu, 0x0AAC656Fu, 0x04ADF1F0u,
    0x0AE4FEAEu, 0x04E56A31u, 0x16E7D790u, 0x18E6430Fu, 0x0A75C92Cu, 0x04745DB3u,
    0x1676E012u, 0x1877748Du, 0x163E7BD3u, 0x183FEF4Cu, 0x0A3D52EDu, 0x043CC672u,
    0x0B57A628u, 0x055632B7u, 0x17548F16u, 0x19551B89u, 0x171C14D7u, 0x191D8048u,
    0x0B1F3DE9u, 0x051EA976u, 0x178D2355u, 0x198CB7CAu, 0x0B8E0A6Bu, 0x058F9EF4u,
    0x0BC691AAu, 0x05C70535u, 0x17C5B894u, 0x19C42C0Bu,
};
inline uint32_t crcPixelTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaTableOrdered: reflected CRC table for polynomial 0xE2E24E0B.
static const uint32_t kReplicaTableOrdered[256] = {
    0x00000000u, 0xEE82274Fu, 0x18C0D289u, 0xF642F5C6u, 0x3181A512u, 0xDF03825Du,
    0x2941779Bu, 0xC7C350D4u, 0x63034A24u, 0x8D816D6Bu, 0x7BC398ADu, 0x9541BFE2u,
    0x5282EF36u, 0xBC00C879u, 0x4A423DBFu, 0xA4C01AF0u, 0xC6069448u, 0x2884B307u,
    0xDEC646C1u, 0x3044618Eu, 0xF787315Au, 0x19051615u, 0xEF47E3D3u, 0x01C5C49Cu,
    0xA505DE6Cu, 0x4B87F923u, 0xBDC50CE5u, 0x53472BAAu, 0x94847B7Eu, 0x7A065C31u,
    0x8C44A9F7u, 0x62C68EB8u, 0x49C9B487u, 0xA74B93C8u, 0x5109660Eu, 0xBF8B4141u,
    0x78481195u, 0x96CA36DAu, 0x6088C31Cu, 0x8E0AE453u, 0x2ACAFEA3u, 0xC448D9ECu,
    0x320A2C2Au, 0xDC880B65u, 0x1B4B5BB1u, 0xF5C97CFEu, 0x038B8938u, 0xED09AE77u,
    0x8FCF20CFu, 0x614D0780u, 0x970FF246u, 0x798DD509u, 0xBE4E85DDu, 0x50CCA292u,
    0xA68E5754u, 0x480C701Bu, 0xECCC6AEBu, 0x024E4DA4u, 0xF40CB862u, 0x1A8E9F2Du,
    0xDD4DCFF9u, 0x33CFE8B6u, 0xC58D1D70u, 0x2B0F3A3Fu, 0x9393690Eu, 0x7D114E41u,
    0x8B53BB87u, 0x65D19CC8u, 0xA212CC1Cu, 0x4C90EB53u, 0xBAD21E95u, 0x545039DAu,
    0xF090232Au, 0x1E120465u, 0xE850F1A3u, 0x06D2D6ECu, 0xC1118638u, 0x2F93A177u,
    0xD9D154B1u, 0x375373FEu, 0x5595FD46u, 0xBB17DA09u, 0x4D552FCFu, 0xA3D70880u,
    0x64145854u, 0x8A967F1Bu, 0x7CD48ADDu, 0x9256AD92u, 0x3696B762u, 0xD814902Du,
    0x2E5665EBu, 0xC0D442A4u, 0x07171270u, 0xE995353Fu, 0x1FD7C0F9u, 0xF155E7B6u,
    0xDA5ADD89u, 0x34D8FAC6u, 0xC29A0F00u, 0x2C18284Fu, 0xEBDB789Bu, 0x05595FD4u,
    0xF31BAA12u, 0x1D998D5Du, 0xB95997ADu, 0x57DBB0E2u, 0xA1994524u, 0x4F1B626Bu,
    0x88D832BFu, 0x665A15F0u, 0x9018E036u, 0x7E9AC779u, 0x1C5C49C1u, 0xF2DE6E8Eu,
    0x049C9B48u, 0xEA1EBC07u, 0x2DDDECD3u, 0xC35FCB9Cu, 0x351D3E5Au, 0xDB9F1915u,
    0x7F5F03E5u, 0x91DD24AAu, 0x679FD16Cu, 0x891DF623u, 0x4EDEA6F7u, 0xA05C81B8u,
    0x561E747Eu, 0xB89C5331u, 0xE2E24E0Bu, 0x0C606944u, 0xFA229C82u, 0x14A0BBCDu,
    0xD363EB19u, 0x3DE1CC56u, 0xCBA33990u, 0x25211EDFu, 0x81E1042Fu, 0x6F632360u,
    0x9921D6A6u, 0x77A3F1E9u, 0xB060A13Du, 0x5EE28672u, 0xA8A073B4u, 0x462254FBu,
    0x24E4DA43u, 0xCA66FD0Cu, 0x3C2408CAu, 0xD2A62F85u, 0x15657F51u, 0xFBE7581Eu,
    0x0DA5ADD8u, 0xE3278A97u, 0x47E79067u, 0xA965B728u, 0x5F2742EEu, 0xB1A565A1u,
    0x76663575u, 0x98E4123Au, 0x6EA6E7FCu, 0x8024C0B3u, 0xAB2BFA8Cu, 0x45A9DDC3u,
    0xB3EB2805u, 0x5D690F4Au, 0x9AAA5F9Eu, 0x742878D1u, 0x826A8D17u, 0x6CE8AA58u,
    0xC828B0A8u, 0x26AA97E7u, 0xD0E86221u, 0x3E6A456Eu, 0xF9A915BAu, 0x172B32F5u,
    0xE169C733u, 0x0FEBE07Cu, 0x6D2D6EC4u, 0x83AF498Bu, 0x75EDBC4Du, 0x9B6F9B02u,
    0x5CACCBD6u, 0xB22EEC99u, 0x446C195Fu, 0xAAEE3E10u, 0x0E2E24E0u, 0xE0AC03AFu,
    0x16EEF669u, 0xF86CD126u, 0x3FAF81F2u, 0xD12DA6BDu, 0x276F537Bu, 0xC9ED7434u,
    0x71712705u, 0x9FF3004Au, 0x69B1F58Cu, 0x8733D2C3u, 0x40F08217u, 0xAE72A558u,
    0x5830509Eu, 0xB6B277D1u, 0x12726D21u, 0xFCF04A6Eu, 0x0AB2BFA8u, 0xE43098E7u,
    0x23F3C833u, 0xCD71EF7Cu, 0x3B331ABAu, 0xD5B13DF5u, 0xB777B34Du, 0x59F59402u,
    0xAFB761C4u, 0x4135468Bu, 0x86F6165Fu, 0x68743110u, 0x9E36C4D6u, 0x70B4E399u,
    0xD474F969u, 0x3AF6DE26u, 0xCCB42BE0u, 0x22360CAFu, 0xE5F55C7Bu, 0x0B777B34u,
    0xFD358EF2u, 0x13B7A9BDu, 0x38B89382u, 0xD63AB4CDu, 0x2078410Bu, 0xCEFA6644u,
    0x09393690u, 0xE7BB11DFu, 0x11F9E419u, 0xFF7BC356u, 0x5BBBD9A6u, 0xB539FEE9u,
    0x437B0B2Fu, 0xADF92C60u, 0x6A3A7CB4u, 0x84B85BFBu, 0x72FAAE3Du, 0x9C788972u,
    0xFEBE07CAu, 0x103C2085u, 0xE67ED543u, 0x08FCF20Cu, 0xCF3FA2D8u, 0x21BD8597u,
    0xD7FF7051u, 0x397D571Eu, 0x9DBD4DEEu, 0x733F6AA1u, 0x857D9F67u, 0x6BFFB828u,
    0xAC3CE8FCu, 0x42BECFB3u, 0xB4FC3A75u, 0x5A7E1D3Au,
};
inline uint32_t crcReplicaTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// TileSetLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TileSetLocal {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
