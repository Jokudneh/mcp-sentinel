// include/ath/audio/cursor_grid_051f.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cmath>
#include <algorithm>
#include <utility>
#include <cstring>
#include <mutex>
#include <functional>
#include <cstdint>
#include <array>
#include <condition_variable>
#include "ath/net/node_reader_0a81.h"

namespace ath::audio {

static constexpr const char* kBuild_051f = "41.30-beta";

// FenceTable: reflected CRC table for polynomial 0x4BB27791.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x2BF06CCEu, 0x57E0D99Cu, 0x7C10B552u, 0x38A55C1Bu, 0x135530D5u,
    0x6F458587u, 0x44B5E949u, 0x714AB836u, 0x5ABAD4F8u, 0x26AA61AAu, 0x0D5A0D64u,
    0x49EFE42Du, 0x621F88E3u, 0x1E0F3DB1u, 0x35FF517Fu, 0x75F19F4Fu, 0x5E01F381u,
    0x221146D3u, 0x09E12A1Du, 0x4D54C354u, 0x66A4AF9Au, 0x1AB41AC8u, 0x31447606u,
    0x04BB2779u, 0x2F4B4BB7u, 0x535BFEE5u, 0x78AB922Bu, 0x3C1E7B62u, 0x17EE17ACu,
    0x6BFEA2FEu, 0x400ECE30u, 0x7C87D1BDu, 0x5777BD73u, 0x2B670821u, 0x009764EFu,
    0x44228DA6u, 0x6FD2E168u, 0x13C2543Au, 0x383238F4u, 0x0DCD698Bu, 0x263D0545u,
    0x5A2DB017u, 0x71DDDCD9u, 0x35683590u, 0x1E98595Eu, 0x6288EC0Cu, 0x497880C2u,
    0x09764EF2u, 0x2286223Cu, 0x5E96976Eu, 0x7566FBA0u, 0x31D312E9u, 0x1A237E27u,
    0x6633CB75u, 0x4DC3A7BBu, 0x783CF6C4u, 0x53CC9A0Au, 0x2FDC2F58u, 0x042C4396u,
    0x4099AADFu, 0x6B69C611u, 0x17797343u, 0x3C891F8Du, 0x6E6B4C59u, 0x459B2097u,
    0x398B95C5u, 0x127BF90Bu, 0x56CE1042u, 0x7D3E7C8Cu, 0x012EC9DEu, 0x2ADEA510u,
    0x1F21F46Fu, 0x34D198A1u, 0x48C12DF3u, 0x6331413Du, 0x2784A874u, 0x0C74C4BAu,
    0x706471E8u, 0x5B941D26u, 0x1B9AD316u, 0x306ABFD8u, 0x4C7A0A8Au, 0x678A6644u,
    0x233F8F0Du, 0x08CFE3C3u, 0x74DF5691u, 0x5F2F3A5Fu, 0x6AD06B20u, 0x412007EEu,
    0x3D30B2BCu, 0x16C0DE72u, 0x5275373Bu, 0x79855BF5u, 0x0595EEA7u, 0x2E658269u,
    0x12EC9DE4u, 0x391CF12Au, 0x450C4478u, 0x6EFC28B6u, 0x2A49C1FFu, 0x01B9AD31u,
    0x7DA91863u, 0x565974ADu, 0x63A625D2u, 0x4856491Cu, 0x3446FC4Eu, 0x1FB69080u,
    0x5B0379C9u, 0x70F31507u, 0x0CE3A055u, 0x2713CC9Bu, 0x671D02ABu, 0x4CED6E65u,
    0x30FDDB37u, 0x1B0DB7F9u, 0x5FB85EB0u, 0x7448327Eu, 0x0858872Cu, 0x23A8EBE2u,
    0x1657BA9Du, 0x3DA7D653u, 0x41B76301u, 0x6A470FCFu, 0x2EF2E686u, 0x05028A48u,
    0x79123F1Au, 0x52E253D4u, 0x4BB27791u, 0x60421B5Fu, 0x1C52AE0Du, 0x37A2C2C3u,
    0x73172B8Au, 0x58E74744u, 0x24F7F216u, 0x0F079ED8u, 0x3AF8CFA7u, 0x1108A369u,
    0x6D18163Bu, 0x46E87AF5u, 0x025D93BCu, 0x29ADFF72u, 0x55BD4A20u, 0x7E4D26EEu,
    0x3E43E8DEu, 0x15B38410u, 0x69A33142u, 0x42535D8Cu, 0x06E6B4C5u, 0x2D16D80Bu,
    0x51066D59u, 0x7AF60197u, 0x4F0950E8u, 0x64F93C26u, 0x18E98974u, 0x3319E5BAu,
    0x77AC0CF3u, 0x5C5C603Du, 0x204CD56Fu, 0x0BBCB9A1u, 0x3735A62Cu, 0x1CC5CAE2u,
    0x60D57FB0u, 0x4B25137Eu, 0x0F90FA37u, 0x246096F9u, 0x587023ABu, 0x73804F65u,
    0x467F1E1Au, 0x6D8F72D4u, 0x119FC786u, 0x3A6FAB48u, 0x7EDA4201u, 0x552A2ECFu,
    0x293A9B9Du, 0x02CAF753u, 0x42C43963u, 0x693455ADu, 0x1524E0FFu, 0x3ED48C31u,
    0x7A616578u, 0x519109B6u, 0x2D81BCE4u, 0x0671D02Au, 0x338E8155u, 0x187EED9Bu,
    0x646E58C9u, 0x4F9E3407u, 0x0B2BDD4Eu, 0x20DBB180u, 0x5CCB04D2u, 0x773B681Cu,
    0x25D93BC8u, 0x0E295706u, 0x7239E254u, 0x59C98E9Au, 0x1D7C67D3u, 0x368C0B1Du,
    0x4A9CBE4Fu, 0x616CD281u, 0x549383FEu, 0x7F63EF30u, 0x03735A62u, 0x288336ACu,
    0x6C36DFE5u, 0x47C6B32Bu, 0x3BD60679u, 0x10266AB7u, 0x5028A487u, 0x7BD8C849u,
    0x07C87D1Bu, 0x2C3811D5u, 0x688DF89Cu, 0x437D9452u, 0x3F6D2100u, 0x149D4DCEu,
    0x21621CB1u, 0x0A92707Fu, 0x7682C52Du, 0x5D72A9E3u, 0x19C740AAu, 0x32372C64u,
    0x4E279936u, 0x65D7F5F8u, 0x595EEA75u, 0x72AE86BBu, 0x0EBE33E9u, 0x254E5F27u,
    0x61FBB66Eu, 0x4A0BDAA0u, 0x361B6FF2u, 0x1DEB033Cu, 0x28145243u, 0x03E43E8Du,
    0x7FF48BDFu, 0x5404E711u, 0x10B10E58u, 0x3B416296u, 0x4751D7C4u, 0x6CA1BB0Au,
    0x2CAF753Au, 0x075F19F4u, 0x7B4FACA6u, 0x50BFC068u, 0x140A2921u, 0x3FFA45EFu,
    0x43EAF0BDu, 0x681A9C73u, 0x5DE5CD0Cu, 0x7615A1C2u, 0x0A051490u, 0x21F5785Eu,
    0x65409117u, 0x4EB0FDD9u, 0x32A0488Bu, 0x19502445u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeIndexShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class NodeIndexShared {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardCacheLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ShardCacheLite {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTable: reflected CRC table for polynomial 0x318EE50F.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x1401ED9Au, 0x2803DB34u, 0x3C0236AEu, 0x331A7C77u, 0x271B91EDu,
    0x1B19A743u, 0x0F184AD9u, 0x052932F1u, 0x1128DF6Bu, 0x2D2AE9C5u, 0x392B045Fu,
    0x36334E86u, 0x2232A31Cu, 0x1E3095B2u, 0x0A317828u, 0x0A5265E2u, 0x1E538878u,
    0x2251BED6u, 0x3650534Cu, 0x39481995u, 0x2D49F40Fu, 0x114BC2A1u, 0x054A2F3Bu,
    0x0F7B5713u, 0x1B7ABA89u, 0x27788C27u, 0x337961BDu, 0x3C612B64u, 0x2860C6FEu,
    0x1462F050u, 0x00631DCAu, 0x14A4CBC4u, 0x00A5265Eu, 0x3CA710F0u, 0x28A6FD6Au,
    0x27BEB7B3u, 0x33BF5A29u, 0x0FBD6C87u, 0x1BBC811Du, 0x118DF935u, 0x058C14AFu,
    0x398E2201u, 0x2D8FCF9Bu, 0x22978542u, 0x369668D8u, 0x0A945E76u, 0x1E95B3ECu,
    0x1EF6AE26u, 0x0AF743BCu, 0x36F57512u, 0x22F49888u, 0x2DECD251u, 0x39ED3FCBu,
    0x05EF0965u, 0x11EEE4FFu, 0x1BDF9CD7u, 0x0FDE714Du, 0x33DC47E3u, 0x27DDAA79u,
    0x28C5E0A0u, 0x3CC40D3Au, 0x00C63B94u, 0x14C7D60Eu, 0x29499788u, 0x3D487A12u,
    0x014A4CBCu, 0x154BA126u, 0x1A53EBFFu, 0x0E520665u, 0x325030CBu, 0x2651DD51u,
    0x2C60A579u, 0x386148E3u, 0x04637E4Du, 0x106293D7u, 0x1F7AD90Eu, 0x0B7B3494u,
    0x3779023Au, 0x2378EFA0u, 0x231BF26Au, 0x371A1FF0u, 0x0B18295Eu, 0x1F19C4C4u,
    0x10018E1Du, 0x04006387u, 0x38025529u, 0x2C03B8B3u, 0x2632C09Bu, 0x32332D01u,
    0x0E311BAFu, 0x1A30F635u, 0x1528BCECu, 0x01295176u, 0x3D2B67D8u, 0x292A8A42u,
    0x3DED5C4Cu, 0x29ECB1D6u, 0x15EE8778u, 0x01EF6AE2u, 0x0EF7203Bu, 0x1AF6CDA1u,
    0x26F4FB0Fu, 0x32F51695u, 0x38C46EBDu, 0x2CC58327u, 0x10C7B589u, 0x04C65813u,
    0x0BDE12CAu, 0x1FDFFF50u, 0x23DDC9FEu, 0x37DC2464u, 0x37BF39AEu, 0x23BED434u,
    0x1FBCE29Au, 0x0BBD0F00u, 0x04A545D9u, 0x10A4A843u, 0x2CA69EEDu, 0x38A77377u,
    0x32960B5Fu, 0x2697E6C5u, 0x1A95D06Bu, 0x0E943DF1u, 0x018C7728u, 0x158D9AB2u,
    0x298FAC1Cu, 0x3D8E4186u, 0x318EE50Fu, 0x258F0895u, 0x198D3E3Bu, 0x0D8CD3A1u,
    0x02949978u, 0x169574E2u, 0x2A97424Cu, 0x3E96AFD6u, 0x34A7D7FEu, 0x20A63A64u,
    0x1CA40CCAu, 0x08A5E150u, 0x07BDAB89u, 0x13BC4613u, 0x2FBE70BDu, 0x3BBF9D27u,
    0x3BDC80EDu, 0x2FDD6D77u, 0x13DF5BD9u, 0x07DEB643u, 0x08C6FC9Au, 0x1CC71100u,
    0x20C527AEu, 0x34C4CA34u, 0x3EF5B21Cu, 0x2AF45F86u, 0x16F66928u, 0x02F784B2u,
    0x0DEFCE6Bu, 0x19EE23F1u, 0x25EC155Fu, 0x31EDF8C5u, 0x252A2ECBu, 0x312BC351u,
    0x0D29F5FFu, 0x19281865u, 0x163052BCu, 0x0231BF26u, 0x3E338988u, 0x2A326412u,
    0x20031C3Au, 0x3402F1A0u, 0x0800C70Eu, 0x1C012A94u, 0x1319604Du, 0x07188DD7u,
    0x3B1ABB79u, 0x2F1B56E3u, 0x2F784B29u, 0x3B79A6B3u, 0x077B901Du, 0x137A7D87u,
    0x1C62375Eu, 0x0863DAC4u, 0x3461EC6Au, 0x206001F0u, 0x2A5179D8u, 0x3E509442u,
    0x0252A2ECu, 0x16534F76u, 0x194B05AFu, 0x0D4AE835u, 0x3148DE9Bu, 0x25493301u,
    0x18C77287u, 0x0CC69F1Du, 0x30C4A9B3u, 0x24C54429u, 0x2BDD0EF0u, 0x3FDCE36Au,
    0x03DED5C4u, 0x17DF385Eu, 0x1DEE4076u, 0x09EFADECu, 0x35ED9B42u, 0x21EC76D8u,
    0x2EF43C01u, 0x3AF5D19Bu, 0x06F7E735u, 0x12F60AAFu, 0x12951765u, 0x0694FAFFu,
    0x3A96CC51u, 0x2E9721CBu, 0x218F6B12u, 0x358E8688u, 0x098CB026u, 0x1D8D5DBCu,
    0x17BC2594u, 0x03BDC80Eu, 0x3FBFFEA0u, 0x2BBE133Au, 0x24A659E3u, 0x30A7B479u,
    0x0CA582D7u, 0x18A46F4Du, 0x0C63B943u, 0x186254D9u, 0x24606277u, 0x30618FEDu,
    0x3F79C534u, 0x2B7828AEu, 0x177A1E00u, 0x037BF39Au, 0x094A8BB2u, 0x1D4B6628u,
    0x21495086u, 0x3548BD1Cu, 0x3A50F7C5u, 0x2E511A5Fu, 0x12532CF1u, 0x0652C16Bu,
    0x0631DCA1u, 0x1230313Bu, 0x2E320795u, 0x3A33EA0Fu, 0x352BA0D6u, 0x212A4D4Cu,
    0x1D287BE2u, 0x09299678u, 0x0318EE50u, 0x171903CAu, 0x2B1B3564u, 0x3F1AD8FEu,
    0x30029227u, 0x24037FBDu, 0x18014913u, 0x0C00A489u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneMixerDense: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixerDense {
public:
    void add(const VoiceBoneMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixerDense> voices_;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileTable: reflected CRC table for polynomial 0x0F63DFC5.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x01B42DC6u, 0x03685B8Cu, 0x02DC764Au, 0x06D0B718u, 0x07649ADEu,
    0x05B8EC94u, 0x040CC152u, 0x0DA16E30u, 0x0C1543F6u, 0x0EC935BCu, 0x0F7D187Au,
    0x0B71D928u, 0x0AC5F4EEu, 0x081982A4u, 0x09ADAF62u, 0x058563EBu, 0x04314E2Du,
    0x06ED3867u, 0x075915A1u, 0x0355D4F3u, 0x02E1F935u, 0x003D8F7Fu, 0x0189A2B9u,
    0x08240DDBu, 0x0990201Du, 0x0B4C5657u, 0x0AF87B91u, 0x0EF4BAC3u, 0x0F409705u,
    0x0D9CE14Fu, 0x0C28CC89u, 0x0B0AC7D6u, 0x0ABEEA10u, 0x08629C5Au, 0x09D6B19Cu,
    0x0DDA70CEu, 0x0C6E5D08u, 0x0EB22B42u, 0x0F060684u, 0x06ABA9E6u, 0x071F8420u,
    0x05C3F26Au, 0x0477DFACu, 0x007B1EFEu, 0x01CF3338u, 0x03134572u, 0x02A768B4u,
    0x0E8FA43Du, 0x0F3B89FBu, 0x0DE7FFB1u, 0x0C53D277u, 0x085F1325u, 0x09EB3EE3u,
    0x0B3748A9u, 0x0A83656Fu, 0x032ECA0Du, 0x029AE7CBu, 0x00469181u, 0x01F2BC47u,
    0x05FE7D15u, 0x044A50D3u, 0x06962699u, 0x07220B5Fu, 0x08D23027u, 0x09661DE1u,
    0x0BBA6BABu, 0x0A0E466Du, 0x0E02873Fu, 0x0FB6AAF9u, 0x0D6ADCB3u, 0x0CDEF175u,
    0x05735E17u, 0x04C773D1u, 0x061B059Bu, 0x07AF285Du, 0x03A3E90Fu, 0x0217C4C9u,
    0x00CBB283u, 0x017F9F45u, 0x0D5753CCu, 0x0CE37E0Au, 0x0E3F0840u, 0x0F8B2586u,
    0x0B87E4D4u, 0x0A33C912u, 0x08EFBF58u, 0x095B929Eu, 0x00F63DFCu, 0x0142103Au,
    0x039E6670u, 0x022A4BB6u, 0x06268AE4u, 0x0792A722u, 0x054ED168u, 0x04FAFCAEu,
    0x03D8F7F1u, 0x026CDA37u, 0x00B0AC7Du, 0x010481BBu, 0x050840E9u, 0x04BC6D2Fu,
    0x06601B65u, 0x07D436A3u, 0x0E7999C1u, 0x0FCDB407u, 0x0D11C24Du, 0x0CA5EF8Bu,
    0x08A92ED9u, 0x091D031Fu, 0x0BC17555u, 0x0A755893u, 0x065D941Au, 0x07E9B9DCu,
    0x0535CF96u, 0x0481E250u, 0x008D2302u, 0x01390EC4u, 0x03E5788Eu, 0x02515548u,
    0x0BFCFA2Au, 0x0A48D7ECu, 0x0894A1A6u, 0x09208C60u, 0x0D2C4D32u, 0x0C9860F4u,
    0x0E4416BEu, 0x0FF03B78u, 0x0F63DFC5u, 0x0ED7F203u, 0x0C0B8449u, 0x0DBFA98Fu,
    0x09B368DDu, 0x0807451Bu, 0x0ADB3351u, 0x0B6F1E97u, 0x02C2B1F5u, 0x03769C33u,
    0x01AAEA79u, 0x001EC7BFu, 0x041206EDu, 0x05A62B2Bu, 0x077A5D61u, 0x06CE70A7u,
    0x0AE6BC2Eu, 0x0B5291E8u, 0x098EE7A2u, 0x083ACA64u, 0x0C360B36u, 0x0D8226F0u,
    0x0F5E50BAu, 0x0EEA7D7Cu, 0x0747D21Eu, 0x06F3FFD8u, 0x042F8992u, 0x059BA454u,
    0x01976506u, 0x002348C0u, 0x02FF3E8Au, 0x034B134Cu, 0x04691813u, 0x05DD35D5u,
    0x0701439Fu, 0x06B56E59u, 0x02B9AF0Bu, 0x030D82CDu, 0x01D1F487u, 0x0065D941u,
    0x09C87623u, 0x087C5BE5u, 0x0AA02DAFu, 0x0B140069u, 0x0F18C13Bu, 0x0EACECFDu,
    0x0C709AB7u, 0x0DC4B771u, 0x01EC7BF8u, 0x0058563Eu, 0x02842074u, 0x03300DB2u,
    0x073CCCE0u, 0x0688E126u, 0x0454976Cu, 0x05E0BAAAu, 0x0C4D15C8u, 0x0DF9380Eu,
    0x0F254E44u, 0x0E916382u, 0x0A9DA2D0u, 0x0B298F16u, 0x09F5F95Cu, 0x0841D49Au,
    0x07B1EFE2u, 0x0605C224u, 0x04D9B46Eu, 0x056D99A8u, 0x016158FAu, 0x00D5753Cu,
    0x02090376u, 0x03BD2EB0u, 0x0A1081D2u, 0x0BA4AC14u, 0x0978DA5Eu, 0x08CCF798u,
    0x0CC036CAu, 0x0D741B0Cu, 0x0FA86D46u, 0x0E1C4080u, 0x02348C09u, 0x0380A1CFu,
    0x015CD785u, 0x00E8FA43u, 0x04E43B11u, 0x055016D7u, 0x078C609Du, 0x06384D5Bu,
    0x0F95E239u, 0x0E21CFFFu, 0x0CFDB9B5u, 0x0D499473u, 0x09455521u, 0x08F178E7u,
    0x0A2D0EADu, 0x0B99236Bu, 0x0CBB2834u, 0x0D0F05F2u, 0x0FD373B8u, 0x0E675E7Eu,
    0x0A6B9F2Cu, 0x0BDFB2EAu, 0x0903C4A0u, 0x08B7E966u, 0x011A4604u, 0x00AE6BC2u,
    0x02721D88u, 0x03C6304Eu, 0x07CAF11Cu, 0x067EDCDAu, 0x04A2AA90u, 0x05168756u,
    0x093E4BDFu, 0x088A6619u, 0x0A561053u, 0x0BE23D95u, 0x0FEEFCC7u, 0x0E5AD101u,
    0x0C86A74Bu, 0x0D328A8Du, 0x049F25EFu, 0x052B0829u, 0x07F77E63u, 0x064353A5u,
    0x024F92F7u, 0x03FBBF31u, 0x0127C97Bu, 0x0093E4BDu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SocketRegistry {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

// AnchorTableLite: reflected CRC table for polynomial 0xCADBABB9.
static const uint32_t kAnchorTableLite[256] = {
    0x00000000u, 0x6D286BC3u, 0xDA50D786u, 0xB778BC45u, 0x2116F87Fu, 0x4C3E93BCu,
    0xFB462FF9u, 0x966E443Au, 0x422DF0FEu, 0x2F059B3Du, 0x987D2778u, 0xF5554CBBu,
    0x633B0881u, 0x0E136342u, 0xB96BDF07u, 0xD443B4C4u, 0x845BE1FCu, 0xE9738A3Fu,
    0x5E0B367Au, 0x33235DB9u, 0xA54D1983u, 0xC8657240u, 0x7F1DCE05u, 0x1235A5C6u,
    0xC6761102u, 0xAB5E7AC1u, 0x1C26C684u, 0x710EAD47u, 0xE760E97Du, 0x8A4882BEu,
    0x3D303EFBu, 0x50185538u, 0x9D00948Bu, 0xF028FF48u, 0x4750430Du, 0x2A7828CEu,
    0xBC166CF4u, 0xD13E0737u, 0x6646BB72u, 0x0B6ED0B1u, 0xDF2D6475u, 0xB2050FB6u,
    0x057DB3F3u, 0x6855D830u, 0xFE3B9C0Au, 0x9313F7C9u, 0x246B4B8Cu, 0x4943204Fu,
    0x195B7577u, 0x74731EB4u, 0xC30BA2F1u, 0xAE23C932u, 0x384D8D08u, 0x5565E6CBu,
    0xE21D5A8Eu, 0x8F35314Du, 0x5B768589u, 0x365EEE4Au, 0x8126520Fu, 0xEC0E39CCu,
    0x7A607DF6u, 0x17481635u, 0xA030AA70u, 0xCD18C1B3u, 0xAFB67E65u, 0xC29E15A6u,
    0x75E6A9E3u, 0x18CEC220u, 0x8EA0861Au, 0xE388EDD9u, 0x54F0519Cu, 0x39D83A5Fu,
    0xED9B8E9Bu, 0x80B3E558u, 0x37CB591Du, 0x5AE332DEu, 0xCC8D76E4u, 0xA1A51D27u,
    0x16DDA162u, 0x7BF5CAA1u, 0x2BED9F99u, 0x46C5F45Au, 0xF1BD481Fu, 0x9C9523DCu,
    0x0AFB67E6u, 0x67D30C25u, 0xD0ABB060u, 0xBD83DBA3u, 0x69C06F67u, 0x04E804A4u,
    0xB390B8E1u, 0xDEB8D322u, 0x48D69718u, 0x25FEFCDBu, 0x9286409Eu, 0xFFAE2B5Du,
    0x32B6EAEEu, 0x5F9E812Du, 0xE8E63D68u, 0x85CE56ABu, 0x13A01291u, 0x7E887952u,
    0xC9F0C517u, 0xA4D8AED4u, 0x709B1A10u, 0x1DB371D3u, 0xAACBCD96u, 0xC7E3A655u,
    0x518DE26Fu, 0x3CA589ACu, 0x8BDD35E9u, 0xE6F55E2Au, 0xB6ED0B12u, 0xDBC560D1u,
    0x6CBDDC94u, 0x0195B757u, 0x97FBF36Du, 0xFAD398AEu, 0x4DAB24EBu, 0x20834F28u,
    0xF4C0FBECu, 0x99E8902Fu, 0x2E902C6Au, 0x43B847A9u, 0xD5D60393u, 0xB8FE6850u,
    0x0F86D415u, 0x62AEBFD6u, 0xCADBABB9u, 0xA7F3C07Au, 0x108B7C3Fu, 0x7DA317FCu,
    0xEBCD53C6u, 0x86E53805u, 0x319D8440u, 0x5CB5EF83u, 0x88F65B47u, 0xE5DE3084u,
    0x52A68CC1u, 0x3F8EE702u, 0xA9E0A338u, 0xC4C8C8FBu, 0x73B074BEu, 0x1E981F7Du,
    0x4E804A45u, 0x23A82186u, 0x94D09DC3u, 0xF9F8F600u, 0x6F96B23Au, 0x02BED9F9u,
    0xB5C665BCu, 0xD8EE0E7Fu, 0x0CADBABBu, 0x6185D178u, 0xD6FD6D3Du, 0xBBD506FEu,
    0x2DBB42C4u, 0x40932907u, 0xF7EB9542u, 0x9AC3FE81u, 0x57DB3F32u, 0x3AF354F1u,
    0x8D8BE8B4u, 0xE0A38377u, 0x76CDC74Du, 0x1BE5AC8Eu, 0xAC9D10CBu, 0xC1B57B08u,
    0x15F6CFCCu, 0x78DEA40Fu, 0xCFA6184Au, 0xA28E7389u, 0x34E037B3u, 0x59C85C70u,
    0xEEB0E035u, 0x83988BF6u, 0xD380DECEu, 0xBEA8B50Du, 0x09D00948u, 0x64F8628Bu,
    0xF29626B1u, 0x9FBE4D72u, 0x28C6F137u, 0x45EE9AF4u, 0x91AD2E30u, 0xFC8545F3u,
    0x4BFDF9B6u, 0x26D59275u, 0xB0BBD64Fu, 0xDD93BD8Cu, 0x6AEB01C9u, 0x07C36A0Au,
    0x656DD5DCu, 0x0845BE1Fu, 0xBF3D025Au, 0xD2156999u, 0x447B2DA3u, 0x29534660u,
    0x9E2BFA25u, 0xF30391E6u, 0x27402522u, 0x4A684EE1u, 0xFD10F2A4u, 0x90389967u,
    0x0656DD5Du, 0x6B7EB69Eu, 0xDC060ADBu, 0xB12E6118u, 0xE1363420u, 0x8C1E5FE3u,
    0x3B66E3A6u, 0x564E8865u, 0xC020CC5Fu, 0xAD08A79Cu, 0x1A701BD9u, 0x7758701Au,
    0xA31BC4DEu, 0xCE33AF1Du, 0x794B1358u, 0x1463789Bu, 0x820D3CA1u, 0xEF255762u,
    0x585DEB27u, 0x357580E4u, 0xF86D4157u, 0x95452A94u, 0x223D96D1u, 0x4F15FD12u,
    0xD97BB928u, 0xB453D2EBu, 0x032B6EAEu, 0x6E03056Du, 0xBA40B1A9u, 0xD768DA6Au,
    0x6010662Fu, 0x0D380DECu, 0x9B5649D6u, 0xF67E2215u, 0x41069E50u, 0x2C2EF593u,
    0x7C36A0ABu, 0x111ECB68u, 0xA666772Du, 0xCB4E1CEEu, 0x5D2058D4u, 0x30083317u,
    0x87708F52u, 0xEA58E491u, 0x3E1B5055u, 0x53333B96u, 0xE44B87D3u, 0x8963EC10u,
    0x1F0DA82Au, 0x7225C3E9u, 0xC55D7FACu, 0xA875146Fu,
};
inline uint32_t crcAnchorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
