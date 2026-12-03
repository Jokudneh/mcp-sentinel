// src/audio/cues/span_registry_03c4.inl
// ath engine 41.30-beta -- audio/cues
#include <condition_variable>
#include <string>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ath::audio {

static constexpr const char* kBuild_03c4 = "41.30-beta";

// BoneTablePacked: reflected CRC table for polynomial 0xC8E462BB.
static const uint32_t kBoneTablePacked[256] = {
    0x00000000u, 0x58773697u, 0xB0EE6D2Eu, 0xE8995BB9u, 0xF0141F2Bu, 0xA86329BCu,
    0x40FA7205u, 0x188D4492u, 0x71E0FB21u, 0x2997CDB6u, 0xC10E960Fu, 0x9979A098u,
    0x81F4E40Au, 0xD983D29Du, 0x311A8924u, 0x696DBFB3u, 0xE3C1F642u, 0xBBB6C0D5u,
    0x532F9B6Cu, 0x0B58ADFBu, 0x13D5E969u, 0x4BA2DFFEu, 0xA33B8447u, 0xFB4CB2D0u,
    0x92210D63u, 0xCA563BF4u, 0x22CF604Du, 0x7AB856DAu, 0x62351248u, 0x3A4224DFu,
    0xD2DB7F66u, 0x8AAC49F1u, 0x564B29F3u, 0x0E3C1F64u, 0xE6A544DDu, 0xBED2724Au,
    0xA65F36D8u, 0xFE28004Fu, 0x16B15BF6u, 0x4EC66D61u, 0x27ABD2D2u, 0x7FDCE445u,
    0x9745BFFCu, 0xCF32896Bu, 0xD7BFCDF9u, 0x8FC8FB6Eu, 0x6751A0D7u, 0x3F269640u,
    0xB58ADFB1u, 0xEDFDE926u, 0x0564B29Fu, 0x5D138408u, 0x459EC09Au, 0x1DE9F60Du,
    0xF570ADB4u, 0xAD079B23u, 0xC46A2490u, 0x9C1D1207u, 0x748449BEu, 0x2CF37F29u,
    0x347E3BBBu, 0x6C090D2Cu, 0x84905695u, 0xDCE76002u, 0xAC9653E6u, 0xF4E16571u,
    0x1C783EC8u, 0x440F085Fu, 0x5C824CCDu, 0x04F57A5Au, 0xEC6C21E3u, 0xB41B1774u,
    0xDD76A8C7u, 0x85019E50u, 0x6D98C5E9u, 0x35EFF37Eu, 0x2D62B7ECu, 0x7515817Bu,
    0x9D8CDAC2u, 0xC5FBEC55u, 0x4F57A5A4u, 0x17209333u, 0xFFB9C88Au, 0xA7CEFE1Du,
    0xBF43BA8Fu, 0xE7348C18u, 0x0FADD7A1u, 0x57DAE136u, 0x3EB75E85u, 0x66C06812u,
    0x8E5933ABu, 0xD62E053Cu, 0xCEA341AEu, 0x96D47739u, 0x7E4D2C80u, 0x263A1A17u,
    0xFADD7A15u, 0xA2AA4C82u, 0x4A33173Bu, 0x124421ACu, 0x0AC9653Eu, 0x52BE53A9u,
    0xBA270810u, 0xE2503E87u, 0x8B3D8134u, 0xD34AB7A3u, 0x3BD3EC1Au, 0x63A4DA8Du,
    0x7B299E1Fu, 0x235EA888u, 0xCBC7F331u, 0x93B0C5A6u, 0x191C8C57u, 0x416BBAC0u,
    0xA9F2E179u, 0xF185D7EEu, 0xE908937Cu, 0xB17FA5EBu, 0x59E6FE52u, 0x0191C8C5u,
    0x68FC7776u, 0x308B41E1u, 0xD8121A58u, 0x80652CCFu, 0x98E8685Du, 0xC09F5ECAu,
    0x28060573u, 0x707133E4u, 0xC8E462BBu, 0x9093542Cu, 0x780A0F95u, 0x207D3902u,
    0x38F07D90u, 0x60874B07u, 0x881E10BEu, 0xD0692629u, 0xB904999Au, 0xE173AF0Du,
    0x09EAF4B4u, 0x519DC223u, 0x491086B1u, 0x1167B026u, 0xF9FEEB9Fu, 0xA189DD08u,
    0x2B2594F9u, 0x7352A26Eu, 0x9BCBF9D7u, 0xC3BCCF40u, 0xDB318BD2u, 0x8346BD45u,
    0x6BDFE6FCu, 0x33A8D06Bu, 0x5AC56FD8u, 0x02B2594Fu, 0xEA2B02F6u, 0xB25C3461u,
    0xAAD170F3u, 0xF2A64664u, 0x1A3F1DDDu, 0x42482B4Au, 0x9EAF4B48u, 0xC6D87DDFu,
    0x2E412666u, 0x763610F1u, 0x6EBB5463u, 0x36CC62F4u, 0xDE55394Du, 0x86220FDAu,
    0xEF4FB069u, 0xB73886FEu, 0x5FA1DD47u, 0x07D6EBD0u, 0x1F5BAF42u, 0x472C99D5u,
    0xAFB5C26Cu, 0xF7C2F4FBu, 0x7D6EBD0Au, 0x25198B9Du, 0xCD80D024u, 0x95F7E6B3u,
    0x8D7AA221u, 0xD50D94B6u, 0x3D94CF0Fu, 0x65E3F998u, 0x0C8E462Bu, 0x54F970BCu,
    0xBC602B05u, 0xE4171D92u, 0xFC9A5900u, 0xA4ED6F97u, 0x4C74342Eu, 0x140302B9u,
    0x6472315Du, 0x3C0507CAu, 0xD49C5C73u, 0x8CEB6AE4u, 0x94662E76u, 0xCC1118E1u,
    0x24884358u, 0x7CFF75CFu, 0x1592CA7Cu, 0x4DE5FCEBu, 0xA57CA752u, 0xFD0B91C5u,
    0xE586D557u, 0xBDF1E3C0u, 0x5568B879u, 0x0D1F8EEEu, 0x87B3C71Fu, 0xDFC4F188u,
    0x375DAA31u, 0x6F2A9CA6u, 0x77A7D834u, 0x2FD0EEA3u, 0xC749B51Au, 0x9F3E838Du,
    0xF6533C3Eu, 0xAE240AA9u, 0x46BD5110u, 0x1ECA6787u, 0x06472315u, 0x5E301582u,
    0xB6A94E3Bu, 0xEEDE78ACu, 0x323918AEu, 0x6A4E2E39u, 0x82D77580u, 0xDAA04317u,
    0xC22D0785u, 0x9A5A3112u, 0x72C36AABu, 0x2AB45C3Cu, 0x43D9E38Fu, 0x1BAED518u,
    0xF3378EA1u, 0xAB40B836u, 0xB3CDFCA4u, 0xEBBACA33u, 0x0323918Au, 0x5B54A71Du,
    0xD1F8EEECu, 0x898FD87Bu, 0x611683C2u, 0x3961B555u, 0x21ECF1C7u, 0x799BC750u,
    0x91029CE9u, 0xC975AA7Eu, 0xA01815CDu, 0xF86F235Au, 0x10F678E3u, 0x48814E74u,
    0x500C0AE6u, 0x087B3C71u, 0xE0E267C8u, 0xB895515Fu,
};
inline uint32_t crcBoneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactTableEx: reflected CRC table for polynomial 0x3A1458FB.
static const uint32_t kContactTableEx[256] = {
    0x00000000u, 0x2AA65EE5u, 0x21640C3Du, 0x0BC252D8u, 0x36E0A98Du, 0x1C46F768u,
    0x1784A5B0u, 0x3D22FB55u, 0x19E9E2EDu, 0x334FBC08u, 0x388DEED0u, 0x122BB035u,
    0x2F094B60u, 0x05AF1585u, 0x0E6D475Du, 0x24CB19B8u, 0x33D3C5DAu, 0x19759B3Fu,
    0x12B7C9E7u, 0x38119702u, 0x05336C57u, 0x2F9532B2u, 0x2457606Au, 0x0EF13E8Fu,
    0x2A3A2737u, 0x009C79D2u, 0x0B5E2B0Au, 0x21F875EFu, 0x1CDA8EBAu, 0x367CD05Fu,
    0x3DBE8287u, 0x1718DC62u, 0x138F3A43u, 0x392964A6u, 0x32EB367Eu, 0x184D689Bu,
    0x256F93CEu, 0x0FC9CD2Bu, 0x040B9FF3u, 0x2EADC116u, 0x0A66D8AEu, 0x20C0864Bu,
    0x2B02D493u, 0x01A48A76u, 0x3C867123u, 0x16202FC6u, 0x1DE27D1Eu, 0x374423FBu,
    0x205CFF99u, 0x0AFAA17Cu, 0x0138F3A4u, 0x2B9EAD41u, 0x16BC5614u, 0x3C1A08F1u,
    0x37D85A29u, 0x1D7E04CCu, 0x39B51D74u, 0x13134391u, 0x18D11149u, 0x32774FACu,
    0x0F55B4F9u, 0x25F3EA1Cu, 0x2E31B8C4u, 0x0497E621u, 0x271E7486u, 0x0DB82A63u,
    0x067A78BBu, 0x2CDC265Eu, 0x11FEDD0Bu, 0x3B5883EEu, 0x309AD136u, 0x1A3C8FD3u,
    0x3EF7966Bu, 0x1451C88Eu, 0x1F939A56u, 0x3535C4B3u, 0x08173FE6u, 0x22B16103u,
    0x297333DBu, 0x03D56D3Eu, 0x14CDB15Cu, 0x3E6BEFB9u, 0x35A9BD61u, 0x1F0FE384u,
    0x222D18D1u, 0x088B4634u, 0x034914ECu, 0x29EF4A09u, 0x0D2453B1u, 0x27820D54u,
    0x2C405F8Cu, 0x06E60169u, 0x3BC4FA3Cu, 0x1162A4D9u, 0x1AA0F601u, 0x3006A8E4u,
    0x34914EC5u, 0x1E371020u, 0x15F542F8u, 0x3F531C1Du, 0x0271E748u, 0x28D7B9ADu,
    0x2315EB75u, 0x09B3B590u, 0x2D78AC28u, 0x07DEF2CDu, 0x0C1CA015u, 0x26BAFEF0u,
    0x1B9805A5u, 0x313E5B40u, 0x3AFC0998u, 0x105A577Du, 0x07428B1Fu, 0x2DE4D5FAu,
    0x26268722u, 0x0C80D9C7u, 0x31A22292u, 0x1B047C77u, 0x10C62EAFu, 0x3A60704Au,
    0x1EAB69F2u, 0x340D3717u, 0x3FCF65CFu, 0x15693B2Au, 0x284BC07Fu, 0x02ED9E9Au,
    0x092FCC42u, 0x238992A7u, 0x3A1458FBu, 0x10B2061Eu, 0x1B7054C6u, 0x31D60A23u,
    0x0CF4F176u, 0x2652AF93u, 0x2D90FD4Bu, 0x0736A3AEu, 0x23FDBA16u, 0x095BE4F3u,
    0x0299B62Bu, 0x283FE8CEu, 0x151D139Bu, 0x3FBB4D7Eu, 0x34791FA6u, 0x1EDF4143u,
    0x09C79D21u, 0x2361C3C4u, 0x28A3911Cu, 0x0205CFF9u, 0x3F2734ACu, 0x15816A49u,
    0x1E433891u, 0x34E56674u, 0x102E7FCCu, 0x3A882129u, 0x314A73F1u, 0x1BEC2D14u,
    0x26CED641u, 0x0C6888A4u, 0x07AADA7Cu, 0x2D0C8499u, 0x299B62B8u, 0x033D3C5Du,
    0x08FF6E85u, 0x22593060u, 0x1F7BCB35u, 0x35DD95D0u, 0x3E1FC708u, 0x14B999EDu,
    0x30728055u, 0x1AD4DEB0u, 0x11168C68u, 0x3BB0D28Du, 0x069229D8u, 0x2C34773Du,
    0x27F625E5u, 0x0D507B00u, 0x1A48A762u, 0x30EEF987u, 0x3B2CAB5Fu, 0x118AF5BAu,
    0x2CA80EEFu, 0x060E500Au, 0x0DCC02D2u, 0x276A5C37u, 0x03A1458Fu, 0x29071B6Au,
    0x22C549B2u, 0x08631757u, 0x3541EC02u, 0x1FE7B2E7u, 0x1425E03Fu, 0x3E83BEDAu,
    0x1D0A2C7Du, 0x37AC7298u, 0x3C6E2040u, 0x16C87EA5u, 0x2BEA85F0u, 0x014CDB15u,
    0x0A8E89CDu, 0x2028D728u, 0x04E3CE90u, 0x2E459075u, 0x2587C2ADu, 0x0F219C48u,
    0x3203671Du, 0x18A539F8u, 0x13676B20u, 0x39C135C5u, 0x2ED9E9A7u, 0x047FB742u,
    0x0FBDE59Au, 0x251BBB7Fu, 0x1839402Au, 0x329F1ECFu, 0x395D4C17u, 0x13FB12F2u,
    0x37300B4Au, 0x1D9655AFu, 0x16540777u, 0x3CF25992u, 0x01D0A2C7u, 0x2B76FC22u,
    0x20B4AEFAu, 0x0A12F01Fu, 0x0E85163Eu, 0x242348DBu, 0x2FE11A03u, 0x054744E6u,
    0x3865BFB3u, 0x12C3E156u, 0x1901B38Eu, 0x33A7ED6Bu, 0x176CF4D3u, 0x3DCAAA36u,
    0x3608F8EEu, 0x1CAEA60Bu, 0x218C5D5Eu, 0x0B2A03BBu, 0x00E85163u, 0x2A4E0F86u,
    0x3D56D3E4u, 0x17F08D01u, 0x1C32DFD9u, 0x3694813Cu, 0x0BB67A69u, 0x2110248Cu,
    0x2AD27654u, 0x007428B1u, 0x24BF3109u, 0x0E196FECu, 0x05DB3D34u, 0x2F7D63D1u,
    0x125F9884u, 0x38F9C661u, 0x333B94B9u, 0x199DCA5Cu,
};
inline uint32_t crcContactTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0xCD90D846u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2016C793u; k = (k << 12) | (k >> 20); k *= 0x93700BC7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC2D99F98u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2016C793u; t = (t << 12) | (t >> 20); t *= 0x93700BC7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixer> voices_;
};

// ShardWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ShardWindow {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
