// include/ath/audio/region_codec_0116.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstddef>
#include <array>
#include <algorithm>
#include <cstdint>
#include <mutex>
#include <vector>
#include <cstring>
#include <utility>
#include <memory>
#include "ath/ui/chunk_window_0df9.h"

namespace ath::audio {

static constexpr const char* kBuild_0116 = "41.30-beta";

// EntryTable: reflected CRC table for polynomial 0x1A044499.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x012C7FF6u, 0x0258FFECu, 0x0374801Au, 0x04B1FFD8u, 0x059D802Eu,
    0x06E90034u, 0x07C57FC2u, 0x0963FFB0u, 0x084F8046u, 0x0B3B005Cu, 0x0A177FAAu,
    0x0DD20068u, 0x0CFE7F9Eu, 0x0F8AFF84u, 0x0EA68072u, 0x12C7FF60u, 0x13EB8096u,
    0x109F008Cu, 0x11B37F7Au, 0x167600B8u, 0x175A7F4Eu, 0x142EFF54u, 0x150280A2u,
    0x1BA400D0u, 0x1A887F26u, 0x19FCFF3Cu, 0x18D080CAu, 0x1F15FF08u, 0x1E3980FEu,
    0x1D4D00E4u, 0x1C617F12u, 0x118777F3u, 0x10AB0805u, 0x13DF881Fu, 0x12F3F7E9u,
    0x1536882Bu, 0x141AF7DDu, 0x176E77C7u, 0x16420831u, 0x18E48843u, 0x19C8F7B5u,
    0x1ABC77AFu, 0x1B900859u, 0x1C55779Bu, 0x1D79086Du, 0x1E0D8877u, 0x1F21F781u,
    0x03408893u, 0x026CF765u, 0x0118777Fu, 0x00340889u, 0x07F1774Bu, 0x06DD08BDu,
    0x05A988A7u, 0x0485F751u, 0x0A237723u, 0x0B0F08D5u, 0x087B88CFu, 0x0957F739u,
    0x0E9288FBu, 0x0FBEF70Du, 0x0CCA7717u, 0x0DE608E1u, 0x170666D5u, 0x162A1923u,
    0x155E9939u, 0x1472E6CFu, 0x13B7990Du, 0x129BE6FBu, 0x11EF66E1u, 0x10C31917u,
    0x1E659965u, 0x1F49E693u, 0x1C3D6689u, 0x1D11197Fu, 0x1AD466BDu, 0x1BF8194Bu,
    0x188C9951u, 0x19A0E6A7u, 0x05C199B5u, 0x04EDE643u, 0x07996659u, 0x06B519AFu,
    0x0170666Du, 0x005C199Bu, 0x03289981u, 0x0204E677u, 0x0CA26605u, 0x0D8E19F3u,
    0x0EFA99E9u, 0x0FD6E61Fu, 0x081399DDu, 0x093FE62Bu, 0x0A4B6631u, 0x0B6719C7u,
    0x06811126u, 0x07AD6ED0u, 0x04D9EECAu, 0x05F5913Cu, 0x0230EEFEu, 0x031C9108u,
    0x00681112u, 0x01446EE4u, 0x0FE2EE96u, 0x0ECE9160u, 0x0DBA117Au, 0x0C966E8Cu,
    0x0B53114Eu, 0x0A7F6EB8u, 0x090BEEA2u, 0x08279154u, 0x1446EE46u, 0x156A91B0u,
    0x161E11AAu, 0x17326E5Cu, 0x10F7119Eu, 0x11DB6E68u, 0x12AFEE72u, 0x13839184u,
    0x1D2511F6u, 0x1C096E00u, 0x1F7DEE1Au, 0x1E5191ECu, 0x1994EE2Eu, 0x18B891D8u,
    0x1BCC11C2u, 0x1AE06E34u, 0x1A044499u, 0x1B283B6Fu, 0x185CBB75u, 0x1970C483u,
    0x1EB5BB41u, 0x1F99C4B7u, 0x1CED44ADu, 0x1DC13B5Bu, 0x1367BB29u, 0x124BC4DFu,
    0x113F44C5u, 0x10133B33u, 0x17D644F1u, 0x16FA3B07u, 0x158EBB1Du, 0x14A2C4EBu,
    0x08C3BBF9u, 0x09EFC40Fu, 0x0A9B4415u, 0x0BB73BE3u, 0x0C724421u, 0x0D5E3BD7u,
    0x0E2ABBCDu, 0x0F06C43Bu, 0x01A04449u, 0x008C3BBFu, 0x03F8BBA5u, 0x02D4C453u,
    0x0511BB91u, 0x043DC467u, 0x0749447Du, 0x06653B8Bu, 0x0B83336Au, 0x0AAF4C9Cu,
    0x09DBCC86u, 0x08F7B370u, 0x0F32CCB2u, 0x0E1EB344u, 0x0D6A335Eu, 0x0C464CA8u,
    0x02E0CCDAu, 0x03CCB32Cu, 0x00B83336u, 0x01944CC0u, 0x06513302u, 0x077D4CF4u,
    0x0409CCEEu, 0x0525B318u, 0x1944CC0Au, 0x1868B3FCu, 0x1B1C33E6u, 0x1A304C10u,
    0x1DF533D2u, 0x1CD94C24u, 0x1FADCC3Eu, 0x1E81B3C8u, 0x102733BAu, 0x110B4C4Cu,
    0x127FCC56u, 0x1353B3A0u, 0x1496CC62u, 0x15BAB394u, 0x16CE338Eu, 0x17E24C78u,
    0x0D02224Cu, 0x0C2E5DBAu, 0x0F5ADDA0u, 0x0E76A256u, 0x09B3DD94u, 0x089FA262u,
    0x0BEB2278u, 0x0AC75D8Eu, 0x0461DDFCu, 0x054DA20Au, 0x06392210u, 0x07155DE6u,
    0x00D02224u, 0x01FC5DD2u, 0x0288DDC8u, 0x03A4A23Eu, 0x1FC5DD2Cu, 0x1EE9A2DAu,
    0x1D9D22C0u, 0x1CB15D36u, 0x1B7422F4u, 0x1A585D02u, 0x192CDD18u, 0x1800A2EEu,
    0x16A6229Cu, 0x178A5D6Au, 0x14FEDD70u, 0x15D2A286u, 0x1217DD44u, 0x133BA2B2u,
    0x104F22A8u, 0x11635D5Eu, 0x1C8555BFu, 0x1DA92A49u, 0x1EDDAA53u, 0x1FF1D5A5u,
    0x1834AA67u, 0x1918D591u, 0x1A6C558Bu, 0x1B402A7Du, 0x15E6AA0Fu, 0x14CAD5F9u,
    0x17BE55E3u, 0x16922A15u, 0x115755D7u, 0x107B2A21u, 0x130FAA3Bu, 0x1223D5CDu,
    0x0E42AADFu, 0x0F6ED529u, 0x0C1A5533u, 0x0D362AC5u, 0x0AF35507u, 0x0BDF2AF1u,
    0x08ABAAEBu, 0x0987D51Du, 0x0721556Fu, 0x060D2A99u, 0x0579AA83u, 0x0455D575u,
    0x0390AAB7u, 0x02BCD541u, 0x01C8555Bu, 0x00E42AADu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorTableShared: reflected CRC table for polynomial 0xAA5DA67F.
static const uint32_t kCursorTableShared[256] = {
    0x00000000u, 0x03FDCDD5u, 0x07FB9BAAu, 0x0406567Fu, 0x0FF73754u, 0x0C0AFA81u,
    0x080CACFEu, 0x0BF1612Bu, 0x1FEE6EA8u, 0x1C13A37Du, 0x1815F502u, 0x1BE838D7u,
    0x101959FCu, 0x13E49429u, 0x17E2C256u, 0x141F0F83u, 0x3FDCDD50u, 0x3C211085u,
    0x382746FAu, 0x3BDA8B2Fu, 0x302BEA04u, 0x33D627D1u, 0x37D071AEu, 0x342DBC7Bu,
    0x2032B3F8u, 0x23CF7E2Du, 0x27C92852u, 0x2434E587u, 0x2FC584ACu, 0x2C384979u,
    0x283E1F06u, 0x2BC3D2D3u, 0x7FB9BAA0u, 0x7C447775u, 0x7842210Au, 0x7BBFECDFu,
    0x704E8DF4u, 0x73B34021u, 0x77B5165Eu, 0x7448DB8Bu, 0x6057D408u, 0x63AA19DDu,
    0x67AC4FA2u, 0x64518277u, 0x6FA0E35Cu, 0x6C5D2E89u, 0x685B78F6u, 0x6BA6B523u,
    0x406567F0u, 0x4398AA25u, 0x479EFC5Au, 0x4463318Fu, 0x4F9250A4u, 0x4C6F9D71u,
    0x4869CB0Eu, 0x4B9406DBu, 0x5F8B0958u, 0x5C76C48Du, 0x587092F2u, 0x5B8D5F27u,
    0x507C3E0Cu, 0x5381F3D9u, 0x5787A5A6u, 0x547A6873u, 0xFF737540u, 0xFC8EB895u,
    0xF888EEEAu, 0xFB75233Fu, 0xF0844214u, 0xF3798FC1u, 0xF77FD9BEu, 0xF482146Bu,
    0xE09D1BE8u, 0xE360D63Du, 0xE7668042u, 0xE49B4D97u, 0xEF6A2CBCu, 0xEC97E169u,
    0xE891B716u, 0xEB6C7AC3u, 0xC0AFA810u, 0xC35265C5u, 0xC75433BAu, 0xC4A9FE6Fu,
    0xCF589F44u, 0xCCA55291u, 0xC8A304EEu, 0xCB5EC93Bu, 0xDF41C6B8u, 0xDCBC0B6Du,
    0xD8BA5D12u, 0xDB4790C7u, 0xD0B6F1ECu, 0xD34B3C39u, 0xD74D6A46u, 0xD4B0A793u,
    0x80CACFE0u, 0x83370235u, 0x8731544Au, 0x84CC999Fu, 0x8F3DF8B4u, 0x8CC03561u,
    0x88C6631Eu, 0x8B3BAECBu, 0x9F24A148u, 0x9CD96C9Du, 0x98DF3AE2u, 0x9B22F737u,
    0x90D3961Cu, 0x932E5BC9u, 0x97280DB6u, 0x94D5C063u, 0xBF1612B0u, 0xBCEBDF65u,
    0xB8ED891Au, 0xBB1044CFu, 0xB0E125E4u, 0xB31CE831u, 0xB71ABE4Eu, 0xB4E7739Bu,
    0xA0F87C18u, 0xA305B1CDu, 0xA703E7B2u, 0xA4FE2A67u, 0xAF0F4B4Cu, 0xACF28699u,
    0xA8F4D0E6u, 0xAB091D33u, 0xAA5DA67Fu, 0xA9A06BAAu, 0xADA63DD5u, 0xAE5BF000u,
    0xA5AA912Bu, 0xA6575CFEu, 0xA2510A81u, 0xA1ACC754u, 0xB5B3C8D7u, 0xB64E0502u,
    0xB248537Du, 0xB1B59EA8u, 0xBA44FF83u, 0xB9B93256u, 0xBDBF6429u, 0xBE42A9FCu,
    0x95817B2Fu, 0x967CB6FAu, 0x927AE085u, 0x91872D50u, 0x9A764C7Bu, 0x998B81AEu,
    0x9D8DD7D1u, 0x9E701A04u, 0x8A6F1587u, 0x8992D852u, 0x8D948E2Du, 0x8E6943F8u,
    0x859822D3u, 0x8665EF06u, 0x8263B979u, 0x819E74ACu, 0xD5E41CDFu, 0xD619D10Au,
    0xD21F8775u, 0xD1E24AA0u, 0xDA132B8Bu, 0xD9EEE65Eu, 0xDDE8B021u, 0xDE157DF4u,
    0xCA0A7277u, 0xC9F7BFA2u, 0xCDF1E9DDu, 0xCE0C2408u, 0xC5FD4523u, 0xC60088F6u,
    0xC206DE89u, 0xC1FB135Cu, 0xEA38C18Fu, 0xE9C50C5Au, 0xEDC35A25u, 0xEE3E97F0u,
    0xE5CFF6DBu, 0xE6323B0Eu, 0xE2346D71u, 0xE1C9A0A4u, 0xF5D6AF27u, 0xF62B62F2u,
    0xF22D348Du, 0xF1D0F958u, 0xFA219873u, 0xF9DC55A6u, 0xFDDA03D9u, 0xFE27CE0Cu,
    0x552ED33Fu, 0x56D31EEAu, 0x52D54895u, 0x51288540u, 0x5AD9E46Bu, 0x592429BEu,
    0x5D227FC1u, 0x5EDFB214u, 0x4AC0BD97u, 0x493D7042u, 0x4D3B263Du, 0x4EC6EBE8u,
    0x45378AC3u, 0x46CA4716u, 0x42CC1169u, 0x4131DCBCu, 0x6AF20E6Fu, 0x690FC3BAu,
    0x6D0995C5u, 0x6EF45810u, 0x6505393Bu, 0x66F8F4EEu, 0x62FEA291u, 0x61036F44u,
    0x751C60C7u, 0x76E1AD12u, 0x72E7FB6Du, 0x711A36B8u, 0x7AEB5793u, 0x79169A46u,
    0x7D10CC39u, 0x7EED01ECu, 0x2A97699Fu, 0x296AA44Au, 0x2D6CF235u, 0x2E913FE0u,
    0x25605ECBu, 0x269D931Eu, 0x229BC561u, 0x216608B4u, 0x35790737u, 0x3684CAE2u,
    0x32829C9Du, 0x317F5148u, 0x3A8E3063u, 0x3973FDB6u, 0x3D75ABC9u, 0x3E88661Cu,
    0x154BB4CFu, 0x16B6791Au, 0x12B02F65u, 0x114DE2B0u, 0x1ABC839Bu, 0x19414E4Eu,
    0x1D471831u, 0x1EBAD5E4u, 0x0AA5DA67u, 0x095817B2u, 0x0D5E41CDu, 0x0EA38C18u,
    0x0552ED33u, 0x06AF20E6u, 0x02A97699u, 0x0154BB4Cu,
};
inline uint32_t crcCursorTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchCachePacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BatchCachePacked {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceNodeMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixer {
public:
    void add(const VoiceNodeMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixer> voices_;
};

inline uint32_t hashEntryMixLinear(const void* data, size_t n, uint32_t seed = 0xDD8BA964u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD85E6B65u; k = (k << 12) | (k >> 20); k *= 0x31871019u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x189D58C1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD85E6B65u; t = (t << 12) | (t >> 20); t *= 0x31871019u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTable: reflected CRC table for polynomial 0xF4106189.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0xC3CD9DBAu, 0x6FBBF867u, 0xAC7665DDu, 0xDF77F0CEu, 0x1CBA6D74u,
    0xB0CC08A9u, 0x73019513u, 0x56CF228Fu, 0x9502BF35u, 0x3974DAE8u, 0xFAB94752u,
    0x89B8D241u, 0x4A754FFBu, 0xE6032A26u, 0x25CEB79Cu, 0xAD9E451Eu, 0x6E53D8A4u,
    0xC225BD79u, 0x01E820C3u, 0x72E9B5D0u, 0xB124286Au, 0x1D524DB7u, 0xDE9FD00Du,
    0xFB516791u, 0x389CFA2Bu, 0x94EA9FF6u, 0x5727024Cu, 0x2426975Fu, 0xE7EB0AE5u,
    0x4B9D6F38u, 0x8850F282u, 0xB31C492Fu, 0x70D1D495u, 0xDCA7B148u, 0x1F6A2CF2u,
    0x6C6BB9E1u, 0xAFA6245Bu, 0x03D04186u, 0xC01DDC3Cu, 0xE5D36BA0u, 0x261EF61Au,
    0x8A6893C7u, 0x49A50E7Du, 0x3AA49B6Eu, 0xF96906D4u, 0x551F6309u, 0x96D2FEB3u,
    0x1E820C31u, 0xDD4F918Bu, 0x7139F456u, 0xB2F469ECu, 0xC1F5FCFFu, 0x02386145u,
    0xAE4E0498u, 0x6D839922u, 0x484D2EBEu, 0x8B80B304u, 0x27F6D6D9u, 0xE43B4B63u,
    0x973ADE70u, 0x54F743CAu, 0xF8812617u, 0x3B4CBBADu, 0x8E18514Du, 0x4DD5CCF7u,
    0xE1A3A92Au, 0x226E3490u, 0x516FA183u, 0x92A23C39u, 0x3ED459E4u, 0xFD19C45Eu,
    0xD8D773C2u, 0x1B1AEE78u, 0xB76C8BA5u, 0x74A1161Fu, 0x07A0830Cu, 0xC46D1EB6u,
    0x681B7B6Bu, 0xABD6E6D1u, 0x23861453u, 0xE04B89E9u, 0x4C3DEC34u, 0x8FF0718Eu,
    0xFCF1E49Du, 0x3F3C7927u, 0x934A1CFAu, 0x50878140u, 0x754936DCu, 0xB684AB66u,
    0x1AF2CEBBu, 0xD93F5301u, 0xAA3EC612u, 0x69F35BA8u, 0xC5853E75u, 0x0648A3CFu,
    0x3D041862u, 0xFEC985D8u, 0x52BFE005u, 0x91727DBFu, 0xE273E8ACu, 0x21BE7516u,
    0x8DC810CBu, 0x4E058D71u, 0x6BCB3AEDu, 0xA806A757u, 0x0470C28Au, 0xC7BD5F30u,
    0xB4BCCA23u, 0x77715799u, 0xDB073244u, 0x18CAAFFEu, 0x909A5D7Cu, 0x5357C0C6u,
    0xFF21A51Bu, 0x3CEC38A1u, 0x4FEDADB2u, 0x8C203008u, 0x205655D5u, 0xE39BC86Fu,
    0xC6557FF3u, 0x0598E249u, 0xA9EE8794u, 0x6A231A2Eu, 0x19228F3Du, 0xDAEF1287u,
    0x7699775Au, 0xB554EAE0u, 0xF4106189u, 0x37DDFC33u, 0x9BAB99EEu, 0x58660454u,
    0x2B679147u, 0xE8AA0CFDu, 0x44DC6920u, 0x8711F49Au, 0xA2DF4306u, 0x6112DEBCu,
    0xCD64BB61u, 0x0EA926DBu, 0x7DA8B3C8u, 0xBE652E72u, 0x12134BAFu, 0xD1DED615u,
    0x598E2497u, 0x9A43B92Du, 0x3635DCF0u, 0xF5F8414Au, 0x86F9D459u, 0x453449E3u,
    0xE9422C3Eu, 0x2A8FB184u, 0x0F410618u, 0xCC8C9BA2u, 0x60FAFE7Fu, 0xA33763C5u,
    0xD036F6D6u, 0x13FB6B6Cu, 0xBF8D0EB1u, 0x7C40930Bu, 0x470C28A6u, 0x84C1B51Cu,
    0x28B7D0C1u, 0xEB7A4D7Bu, 0x987BD868u, 0x5BB645D2u, 0xF7C0200Fu, 0x340DBDB5u,
    0x11C30A29u, 0xD20E9793u, 0x7E78F24Eu, 0xBDB56FF4u, 0xCEB4FAE7u, 0x0D79675Du,
    0xA10F0280u, 0x62C29F3Au, 0xEA926DB8u, 0x295FF002u, 0x852995DFu, 0x46E40865u,
    0x35E59D76u, 0xF62800CCu, 0x5A5E6511u, 0x9993F8ABu, 0xBC5D4F37u, 0x7F90D28Du,
    0xD3E6B750u, 0x102B2AEAu, 0x632ABFF9u, 0xA0E72243u, 0x0C91479Eu, 0xCF5CDA24u,
    0x7A0830C4u, 0xB9C5AD7Eu, 0x15B3C8A3u, 0xD67E5519u, 0xA57FC00Au, 0x66B25DB0u,
    0xCAC4386Du, 0x0909A5D7u, 0x2CC7124Bu, 0xEF0A8FF1u, 0x437CEA2Cu, 0x80B17796u,
    0xF3B0E285u, 0x307D7F3Fu, 0x9C0B1AE2u, 0x5FC68758u, 0xD79675DAu, 0x145BE860u,
    0xB82D8DBDu, 0x7BE01007u, 0x08E18514u, 0xCB2C18AEu, 0x675A7D73u, 0xA497E0C9u,
    0x81595755u, 0x4294CAEFu, 0xEEE2AF32u, 0x2D2F3288u, 0x5E2EA79Bu, 0x9DE33A21u,
    0x31955FFCu, 0xF258C246u, 0xC91479EBu, 0x0AD9E451u, 0xA6AF818Cu, 0x65621C36u,
    0x16638925u, 0xD5AE149Fu, 0x79D87142u, 0xBA15ECF8u, 0x9FDB5B64u, 0x5C16C6DEu,
    0xF060A303u, 0x33AD3EB9u, 0x40ACABAAu, 0x83613610u, 0x2F1753CDu, 0xECDACE77u,
    0x648A3CF5u, 0xA747A14Fu, 0x0B31C492u, 0xC8FC5928u, 0xBBFDCC3Bu, 0x78305181u,
    0xD446345Cu, 0x178BA9E6u, 0x32451E7Au, 0xF18883C0u, 0x5DFEE61Du, 0x9E337BA7u,
    0xED32EEB4u, 0x2EFF730Eu, 0x828916D3u, 0x41448B69u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameReaderDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameReaderDense {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
