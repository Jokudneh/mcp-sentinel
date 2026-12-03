// src/audio/mixer/glyph_planner_0290.cpp
// ath engine 41.30-beta -- audio/mixer
#include <new>
#include <atomic>
#include <cstddef>
#include <functional>
#include <thread>
#include <memory>
#include <mutex>
#include <cstdint>
#include "ath/net/glyph_map_04c4.h"

namespace ath::audio {

static constexpr const char* kBuild_0290 = "41.30-beta";

// FenceQueueLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FenceQueueLite {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardTable: reflected CRC table for polynomial 0xF47409E7.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0xAFE4B665u, 0xB7217F05u, 0x18C5C960u, 0x86AAEDC5u, 0x294E5BA0u,
    0x318B92C0u, 0x9E6F24A5u, 0xE5BDC845u, 0x4A597E20u, 0x529CB740u, 0xFD780125u,
    0x63172580u, 0xCCF393E5u, 0xD4365A85u, 0x7BD2ECE0u, 0x23938345u, 0x8C773520u,
    0x94B2FC40u, 0x3B564A25u, 0xA5396E80u, 0x0ADDD8E5u, 0x12181185u, 0xBDFCA7E0u,
    0xC62E4B00u, 0x69CAFD65u, 0x710F3405u, 0xDEEB8260u, 0x4084A6C5u, 0xEF6010A0u,
    0xF7A5D9C0u, 0x58416FA5u, 0x4727068Au, 0xE8C3B0EFu, 0xF006798Fu, 0x5FE2CFEAu,
    0xC18DEB4Fu, 0x6E695D2Au, 0x76AC944Au, 0xD948222Fu, 0xA29ACECFu, 0x0D7E78AAu,
    0x15BBB1CAu, 0xBA5F07AFu, 0x2430230Au, 0x8BD4956Fu, 0x93115C0Fu, 0x3CF5EA6Au,
    0x64B485CFu, 0xCB5033AAu, 0xD395FACAu, 0x7C714CAFu, 0xE21E680Au, 0x4DFADE6Fu,
    0x553F170Fu, 0xFADBA16Au, 0x81094D8Au, 0x2EEDFBEFu, 0x3628328Fu, 0x99CC84EAu,
    0x07A3A04Fu, 0xA847162Au, 0xB082DF4Au, 0x1F66692Fu, 0x8E4E0D14u, 0x21AABB71u,
    0x396F7211u, 0x968BC474u, 0x08E4E0D1u, 0xA70056B4u, 0xBFC59FD4u, 0x102129B1u,
    0x6BF3C551u, 0xC4177334u, 0xDCD2BA54u, 0x73360C31u, 0xED592894u, 0x42BD9EF1u,
    0x5A785791u, 0xF59CE1F4u, 0xADDD8E51u, 0x02393834u, 0x1AFCF154u, 0xB5184731u,
    0x2B776394u, 0x8493D5F1u, 0x9C561C91u, 0x33B2AAF4u, 0x48604614u, 0xE784F071u,
    0xFF413911u, 0x50A58F74u, 0xCECAABD1u, 0x612E1DB4u, 0x79EBD4D4u, 0xD60F62B1u,
    0xC9690B9Eu, 0x668DBDFBu, 0x7E48749Bu, 0xD1ACC2FEu, 0x4FC3E65Bu, 0xE027503Eu,
    0xF8E2995Eu, 0x57062F3Bu, 0x2CD4C3DBu, 0x833075BEu, 0x9BF5BCDEu, 0x34110ABBu,
    0xAA7E2E1Eu, 0x059A987Bu, 0x1D5F511Bu, 0xB2BBE77Eu, 0xEAFA88DBu, 0x451E3EBEu,
    0x5DDBF7DEu, 0xF23F41BBu, 0x6C50651Eu, 0xC3B4D37Bu, 0xDB711A1Bu, 0x7495AC7Eu,
    0x0F47409Eu, 0xA0A3F6FBu, 0xB8663F9Bu, 0x178289FEu, 0x89EDAD5Bu, 0x26091B3Eu,
    0x3ECCD25Eu, 0x9128643Bu, 0xF47409E7u, 0x5B90BF82u, 0x435576E2u, 0xECB1C087u,
    0x72DEE422u, 0xDD3A5247u, 0xC5FF9B27u, 0x6A1B2D42u, 0x11C9C1A2u, 0xBE2D77C7u,
    0xA6E8BEA7u, 0x090C08C2u, 0x97632C67u, 0x38879A02u, 0x20425362u, 0x8FA6E507u,
    0xD7E78AA2u, 0x78033CC7u, 0x60C6F5A7u, 0xCF2243C2u, 0x514D6767u, 0xFEA9D102u,
    0xE66C1862u, 0x4988AE07u, 0x325A42E7u, 0x9DBEF482u, 0x857B3DE2u, 0x2A9F8B87u,
    0xB4F0AF22u, 0x1B141947u, 0x03D1D027u, 0xAC356642u, 0xB3530F6Du, 0x1CB7B908u,
    0x04727068u, 0xAB96C60Du, 0x35F9E2A8u, 0x9A1D54CDu, 0x82D89DADu, 0x2D3C2BC8u,
    0x56EEC728u, 0xF90A714Du, 0xE1CFB82Du, 0x4E2B0E48u, 0xD0442AEDu, 0x7FA09C88u,
    0x676555E8u, 0xC881E38Du, 0x90C08C28u, 0x3F243A4Du, 0x27E1F32Du, 0x88054548u,
    0x166A61EDu, 0xB98ED788u, 0xA14B1EE8u, 0x0EAFA88Du, 0x757D446Du, 0xDA99F208u,
    0xC25C3B68u, 0x6DB88D0Du, 0xF3D7A9A8u, 0x5C331FCDu, 0x44F6D6ADu, 0xEB1260C8u,
    0x7A3A04F3u, 0xD5DEB296u, 0xCD1B7BF6u, 0x62FFCD93u, 0xFC90E936u, 0x53745F53u,
    0x4BB19633u, 0xE4552056u, 0x9F87CCB6u, 0x30637AD3u, 0x28A6B3B3u, 0x874205D6u,
    0x192D2173u, 0xB6C99716u, 0xAE0C5E76u, 0x01E8E813u, 0x59A987B6u, 0xF64D31D3u,
    0xEE88F8B3u, 0x416C4ED6u, 0xDF036A73u, 0x70E7DC16u, 0x68221576u, 0xC7C6A313u,
    0xBC144FF3u, 0x13F0F996u, 0x0B3530F6u, 0xA4D18693u, 0x3ABEA236u, 0x955A1453u,
    0x8D9FDD33u, 0x227B6B56u, 0x3D1D0279u, 0x92F9B41Cu, 0x8A3C7D7Cu, 0x25D8CB19u,
    0xBBB7EFBCu, 0x145359D9u, 0x0C9690B9u, 0xA37226DCu, 0xD8A0CA3Cu, 0x77447C59u,
    0x6F81B539u, 0xC065035Cu, 0x5E0A27F9u, 0xF1EE919Cu, 0xE92B58FCu, 0x46CFEE99u,
    0x1E8E813Cu, 0xB16A3759u, 0xA9AFFE39u, 0x064B485Cu, 0x98246CF9u, 0x37C0DA9Cu,
    0x2F0513FCu, 0x80E1A599u, 0xFB334979u, 0x54D7FF1Cu, 0x4C12367Cu, 0xE3F68019u,
    0x7D99A4BCu, 0xD27D12D9u, 0xCAB8DBB9u, 0x655C6DDCu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x45B26A53u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x717E1147u; k = (k << 16) | (k >> 16); k *= 0x6427BF45u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD284D8A8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x717E1147u; t = (t << 16) | (t >> 16); t *= 0x6427BF45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTableMt: reflected CRC table for polynomial 0x22C0EF4D.
static const uint32_t kChunkTableMt[256] = {
    0x00000000u, 0x10B8F2BFu, 0x2171E57Eu, 0x31C917C1u, 0x07621467u, 0x17DAE6D8u,
    0x2613F119u, 0x36AB03A6u, 0x0EC428CEu, 0x1E7CDA71u, 0x2FB5CDB0u, 0x3F0D3F0Fu,
    0x09A63CA9u, 0x191ECE16u, 0x28D7D9D7u, 0x386F2B68u, 0x1D88519Cu, 0x0D30A323u,
    0x3CF9B4E2u, 0x2C41465Du, 0x1AEA45FBu, 0x0A52B744u, 0x3B9BA085u, 0x2B23523Au,
    0x134C7952u, 0x03F48BEDu, 0x323D9C2Cu, 0x22856E93u, 0x142E6D35u, 0x04969F8Au,
    0x355F884Bu, 0x25E77AF4u, 0x3B10A338u, 0x2BA85187u, 0x1A614646u, 0x0AD9B4F9u,
    0x3C72B75Fu, 0x2CCA45E0u, 0x1D035221u, 0x0DBBA09Eu, 0x35D48BF6u, 0x256C7949u,
    0x14A56E88u, 0x041D9C37u, 0x32B69F91u, 0x220E6D2Eu, 0x13C77AEFu, 0x037F8850u,
    0x2698F2A4u, 0x3620001Bu, 0x07E917DAu, 0x1751E565u, 0x21FAE6C3u, 0x3142147Cu,
    0x008B03BDu, 0x1033F102u, 0x285CDA6Au, 0x38E428D5u, 0x092D3F14u, 0x1995CDABu,
    0x2F3ECE0Du, 0x3F863CB2u, 0x0E4F2B73u, 0x1EF7D9CCu, 0x33A098EBu, 0x23186A54u,
    0x12D17D95u, 0x02698F2Au, 0x34C28C8Cu, 0x247A7E33u, 0x15B369F2u, 0x050B9B4Du,
    0x3D64B025u, 0x2DDC429Au, 0x1C15555Bu, 0x0CADA7E4u, 0x3A06A442u, 0x2ABE56FDu,
    0x1B77413Cu, 0x0BCFB383u, 0x2E28C977u, 0x3E903BC8u, 0x0F592C09u, 0x1FE1DEB6u,
    0x294ADD10u, 0x39F22FAFu, 0x083B386Eu, 0x1883CAD1u, 0x20ECE1B9u, 0x30541306u,
    0x019D04C7u, 0x1125F678u, 0x278EF5DEu, 0x37360761u, 0x06FF10A0u, 0x1647E21Fu,
    0x08B03BD3u, 0x1808C96Cu, 0x29C1DEADu, 0x39792C12u, 0x0FD22FB4u, 0x1F6ADD0Bu,
    0x2EA3CACAu, 0x3E1B3875u, 0x0674131Du, 0x16CCE1A2u, 0x2705F663u, 0x37BD04DCu,
    0x0116077Au, 0x11AEF5C5u, 0x2067E204u, 0x30DF10BBu, 0x15386A4Fu, 0x058098F0u,
    0x34498F31u, 0x24F17D8Eu, 0x125A7E28u, 0x02E28C97u, 0x332B9B56u, 0x239369E9u,
    0x1BFC4281u, 0x0B44B03Eu, 0x3A8DA7FFu, 0x2A355540u, 0x1C9E56E6u, 0x0C26A459u,
    0x3DEFB398u, 0x2D574127u, 0x22C0EF4Du, 0x32781DF2u, 0x03B10A33u, 0x1309F88Cu,
    0x25A2FB2Au, 0x351A0995u, 0x04D31E54u, 0x146BECEBu, 0x2C04C783u, 0x3CBC353Cu,
    0x0D7522FDu, 0x1DCDD042u, 0x2B66D3E4u, 0x3BDE215Bu, 0x0A17369Au, 0x1AAFC425u,
    0x3F48BED1u, 0x2FF04C6Eu, 0x1E395BAFu, 0x0E81A910u, 0x382AAAB6u, 0x28925809u,
    0x195B4FC8u, 0x09E3BD77u, 0x318C961Fu, 0x213464A0u, 0x10FD7361u, 0x004581DEu,
    0x36EE8278u, 0x265670C7u, 0x179F6706u, 0x072795B9u, 0x19D04C75u, 0x0968BECAu,
    0x38A1A90Bu, 0x28195BB4u, 0x1EB25812u, 0x0E0AAAADu, 0x3FC3BD6Cu, 0x2F7B4FD3u,
    0x171464BBu, 0x07AC9604u, 0x366581C5u, 0x26DD737Au, 0x107670DCu, 0x00CE8263u,
    0x310795A2u, 0x21BF671Du, 0x04581DE9u, 0x14E0EF56u, 0x2529F897u, 0x35910A28u,
    0x033A098Eu, 0x1382FB31u, 0x224BECF0u, 0x32F31E4Fu, 0x0A9C3527u, 0x1A24C798u,
    0x2BEDD059u, 0x3B5522E6u, 0x0DFE2140u, 0x1D46D3FFu, 0x2C8FC43Eu, 0x3C373681u,
    0x116077A6u, 0x01D88519u, 0x301192D8u, 0x20A96067u, 0x160263C1u, 0x06BA917Eu,
    0x377386BFu, 0x27CB7400u, 0x1FA45F68u, 0x0F1CADD7u, 0x3ED5BA16u, 0x2E6D48A9u,
    0x18C64B0Fu, 0x087EB9B0u, 0x39B7AE71u, 0x290F5CCEu, 0x0CE8263Au, 0x1C50D485u,
    0x2D99C344u, 0x3D2131FBu, 0x0B8A325Du, 0x1B32C0E2u, 0x2AFBD723u, 0x3A43259Cu,
    0x022C0EF4u, 0x1294FC4Bu, 0x235DEB8Au, 0x33E51935u, 0x054E1A93u, 0x15F6E82Cu,
    0x243FFFEDu, 0x34870D52u, 0x2A70D49Eu, 0x3AC82621u, 0x0B0131E0u, 0x1BB9C35Fu,
    0x2D12C0F9u, 0x3DAA3246u, 0x0C632587u, 0x1CDBD738u, 0x24B4FC50u, 0x340C0EEFu,
    0x05C5192Eu, 0x157DEB91u, 0x23D6E837u, 0x336E1A88u, 0x02A70D49u, 0x121FFFF6u,
    0x37F88502u, 0x274077BDu, 0x1689607Cu, 0x063192C3u, 0x309A9165u, 0x202263DAu,
    0x11EB741Bu, 0x015386A4u, 0x393CADCCu, 0x29845F73u, 0x184D48B2u, 0x08F5BA0Du,
    0x3E5EB9ABu, 0x2EE64B14u, 0x1F2F5CD5u, 0x0F97AE6Au,
};
inline uint32_t crcChunkTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixer> voices_;
};

// ShardMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardMixer {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeTableLocal: reflected CRC table for polynomial 0x3072ADDD.
static const uint32_t kNodeTableLocal[256] = {
    0x00000000u, 0x2575EAC6u, 0x2A0E8E37u, 0x0F7B64F1u, 0x34F847D5u, 0x118DAD13u,
    0x1EF6C9E2u, 0x3B832324u, 0x0915D411u, 0x2C603ED7u, 0x231B5A26u, 0x066EB0E0u,
    0x3DED93C4u, 0x18987902u, 0x17E31DF3u, 0x3296F735u, 0x122BA822u, 0x375E42E4u,
    0x38252615u, 0x1D50CCD3u, 0x26D3EFF7u, 0x03A60531u, 0x0CDD61C0u, 0x29A88B06u,
    0x1B3E7C33u, 0x3E4B96F5u, 0x3130F204u, 0x144518C2u, 0x2FC63BE6u, 0x0AB3D120u,
    0x05C8B5D1u, 0x20BD5F17u, 0x24575044u, 0x0122BA82u, 0x0E59DE73u, 0x2B2C34B5u,
    0x10AF1791u, 0x35DAFD57u, 0x3AA199A6u, 0x1FD47360u, 0x2D428455u, 0x08376E93u,
    0x074C0A62u, 0x2239E0A4u, 0x19BAC380u, 0x3CCF2946u, 0x33B44DB7u, 0x16C1A771u,
    0x367CF866u, 0x130912A0u, 0x1C727651u, 0x39079C97u, 0x0284BFB3u, 0x27F15575u,
    0x288A3184u, 0x0DFFDB42u, 0x3F692C77u, 0x1A1CC6B1u, 0x1567A240u, 0x30124886u,
    0x0B916BA2u, 0x2EE48164u, 0x219FE595u, 0x04EA0F53u, 0x284BFB33u, 0x0D3E11F5u,
    0x02457504u, 0x27309FC2u, 0x1CB3BCE6u, 0x39C65620u, 0x36BD32D1u, 0x13C8D817u,
    0x215E2F22u, 0x042BC5E4u, 0x0B50A115u, 0x2E254BD3u, 0x15A668F7u, 0x30D38231u,
    0x3FA8E6C0u, 0x1ADD0C06u, 0x3A605311u, 0x1F15B9D7u, 0x106EDD26u, 0x351B37E0u,
    0x0E9814C4u, 0x2BEDFE02u, 0x24969AF3u, 0x01E37035u, 0x33758700u, 0x16006DC6u,
    0x197B0937u, 0x3C0EE3F1u, 0x078DC0D5u, 0x22F82A13u, 0x2D834EE2u, 0x08F6A424u,
    0x0C1CAB77u, 0x296941B1u, 0x26122540u, 0x0367CF86u, 0x38E4ECA2u, 0x1D910664u,
    0x12EA6295u, 0x379F8853u, 0x05097F66u, 0x207C95A0u, 0x2F07F151u, 0x0A721B97u,
    0x31F138B3u, 0x1484D275u, 0x1BFFB684u, 0x3E8A5C42u, 0x1E370355u, 0x3B42E993u,
    0x34398D62u, 0x114C67A4u, 0x2ACF4480u, 0x0FBAAE46u, 0x00C1CAB7u, 0x25B42071u,
    0x1722D744u, 0x32573D82u, 0x3D2C5973u, 0x1859B3B5u, 0x23DA9091u, 0x06AF7A57u,
    0x09D41EA6u, 0x2CA1F460u, 0x3072ADDDu, 0x1507471Bu, 0x1A7C23EAu, 0x3F09C92Cu,
    0x048AEA08u, 0x21FF00CEu, 0x2E84643Fu, 0x0BF18EF9u, 0x396779CCu, 0x1C12930Au,
    0x1369F7FBu, 0x361C1D3Du, 0x0D9F3E19u, 0x28EAD4DFu, 0x2791B02Eu, 0x02E45AE8u,
    0x225905FFu, 0x072CEF39u, 0x08578BC8u, 0x2D22610Eu, 0x16A1422Au, 0x33D4A8ECu,
    0x3CAFCC1Du, 0x19DA26DBu, 0x2B4CD1EEu, 0x0E393B28u, 0x01425FD9u, 0x2437B51Fu,
    0x1FB4963Bu, 0x3AC17CFDu, 0x35BA180Cu, 0x10CFF2CAu, 0x1425FD99u, 0x3150175Fu,
    0x3E2B73AEu, 0x1B5E9968u, 0x20DDBA4Cu, 0x05A8508Au, 0x0AD3347Bu, 0x2FA6DEBDu,
    0x1D302988u, 0x3845C34Eu, 0x373EA7BFu, 0x124B4D79u, 0x29C86E5Du, 0x0CBD849Bu,
    0x03C6E06Au, 0x26B30AACu, 0x060E55BBu, 0x237BBF7Du, 0x2C00DB8Cu, 0x0975314Au,
    0x32F6126Eu, 0x1783F8A8u, 0x18F89C59u, 0x3D8D769Fu, 0x0F1B81AAu, 0x2A6E6B6Cu,
    0x25150F9Du, 0x0060E55Bu, 0x3BE3C67Fu, 0x1E962CB9u, 0x11ED4848u, 0x3498A28Eu,
    0x183956EEu, 0x3D4CBC28u, 0x3237D8D9u, 0x1742321Fu, 0x2CC1113Bu, 0x09B4FBFDu,
    0x06CF9F0Cu, 0x23BA75CAu, 0x112C82FFu, 0x34596839u, 0x3B220CC8u, 0x1E57E60Eu,
    0x25D4C52Au, 0x00A12FECu, 0x0FDA4B1Du, 0x2AAFA1DBu, 0x0A12FECCu, 0x2F67140Au,
    0x201C70FBu, 0x05699A3Du, 0x3EEAB919u, 0x1B9F53DFu, 0x14E4372Eu, 0x3191DDE8u,
    0x03072ADDu, 0x2672C01Bu, 0x2909A4EAu, 0x0C7C4E2Cu, 0x37FF6D08u, 0x128A87CEu,
    0x1DF1E33Fu, 0x388409F9u, 0x3C6E06AAu, 0x191BEC6Cu, 0x1660889Du, 0x3315625Bu,
    0x0896417Fu, 0x2DE3ABB9u, 0x2298CF48u, 0x07ED258Eu, 0x357BD2BBu, 0x100E387Du,
    0x1F755C8Cu, 0x3A00B64Au, 0x0183956Eu, 0x24F67FA8u, 0x2B8D1B59u, 0x0EF8F19Fu,
    0x2E45AE88u, 0x0B30444Eu, 0x044B20BFu, 0x213ECA79u, 0x1ABDE95Du, 0x3FC8039Bu,
    0x30B3676Au, 0x15C68DACu, 0x27507A99u, 0x0225905Fu, 0x0D5EF4AEu, 0x282B1E68u,
    0x13A83D4Cu, 0x36DDD78Au, 0x39A6B37Bu, 0x1CD359BDu,
};
inline uint32_t crcNodeTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
