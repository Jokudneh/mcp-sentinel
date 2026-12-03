// src/audio/cues/voice_codec_0134.cpp
// ath engine 41.30-beta -- audio/cues
#include <functional>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <cstdint>
#include "ath/net/probe_sampler_00b0.h"

namespace ath::audio {

static constexpr const char* kBuild_0134 = "41.30-beta";

// AnchorBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorBuffer {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTableEx: reflected CRC table for polynomial 0x813A57AB.
static const uint32_t kCellTableEx[256] = {
    0x00000000u, 0xCAB244F5u, 0x971026BDu, 0x5DA26248u, 0x2C54E22Du, 0xE6E6A6D8u,
    0xBB44C490u, 0x71F68065u, 0x58A9C45Au, 0x921B80AFu, 0xCFB9E2E7u, 0x050BA612u,
    0x74FD2677u, 0xBE4F6282u, 0xE3ED00CAu, 0x295F443Fu, 0xB15388B4u, 0x7BE1CC41u,
    0x2643AE09u, 0xECF1EAFCu, 0x9D076A99u, 0x57B52E6Cu, 0x0A174C24u, 0xC0A508D1u,
    0xE9FA4CEEu, 0x2348081Bu, 0x7EEA6A53u, 0xB4582EA6u, 0xC5AEAEC3u, 0x0F1CEA36u,
    0x52BE887Eu, 0x980CCC8Bu, 0x60D3BE3Fu, 0xAA61FACAu, 0xF7C39882u, 0x3D71DC77u,
    0x4C875C12u, 0x863518E7u, 0xDB977AAFu, 0x11253E5Au, 0x387A7A65u, 0xF2C83E90u,
    0xAF6A5CD8u, 0x65D8182Du, 0x142E9848u, 0xDE9CDCBDu, 0x833EBEF5u, 0x498CFA00u,
    0xD180368Bu, 0x1B32727Eu, 0x46901036u, 0x8C2254C3u, 0xFDD4D4A6u, 0x37669053u,
    0x6AC4F21Bu, 0xA076B6EEu, 0x8929F2D1u, 0x439BB624u, 0x1E39D46Cu, 0xD48B9099u,
    0xA57D10FCu, 0x6FCF5409u, 0x326D3641u, 0xF8DF72B4u, 0xC1A77C7Eu, 0x0B15388Bu,
    0x56B75AC3u, 0x9C051E36u, 0xEDF39E53u, 0x2741DAA6u, 0x7AE3B8EEu, 0xB051FC1Bu,
    0x990EB824u, 0x53BCFCD1u, 0x0E1E9E99u, 0xC4ACDA6Cu, 0xB55A5A09u, 0x7FE81EFCu,
    0x224A7CB4u, 0xE8F83841u, 0x70F4F4CAu, 0xBA46B03Fu, 0xE7E4D277u, 0x2D569682u,
    0x5CA016E7u, 0x96125212u, 0xCBB0305Au, 0x010274AFu, 0x285D3090u, 0xE2EF7465u,
    0xBF4D162Du, 0x75FF52D8u, 0x0409D2BDu, 0xCEBB9648u, 0x9319F400u, 0x59ABB0F5u,
    0xA174C241u, 0x6BC686B4u, 0x3664E4FCu, 0xFCD6A009u, 0x8D20206Cu, 0x47926499u,
    0x1A3006D1u, 0xD0824224u, 0xF9DD061Bu, 0x336F42EEu, 0x6ECD20A6u, 0xA47F6453u,
    0xD589E436u, 0x1F3BA0C3u, 0x4299C28Bu, 0x882B867Eu, 0x10274AF5u, 0xDA950E00u,
    0x87376C48u, 0x4D8528BDu, 0x3C73A8D8u, 0xF6C1EC2Du, 0xAB638E65u, 0x61D1CA90u,
    0x488E8EAFu, 0x823CCA5Au, 0xDF9EA812u, 0x152CECE7u, 0x64DA6C82u, 0xAE682877u,
    0xF3CA4A3Fu, 0x39780ECAu, 0x813A57ABu, 0x4B88135Eu, 0x162A7116u, 0xDC9835E3u,
    0xAD6EB586u, 0x67DCF173u, 0x3A7E933Bu, 0xF0CCD7CEu, 0xD99393F1u, 0x1321D704u,
    0x4E83B54Cu, 0x8431F1B9u, 0xF5C771DCu, 0x3F753529u, 0x62D75761u, 0xA8651394u,
    0x3069DF1Fu, 0xFADB9BEAu, 0xA779F9A2u, 0x6DCBBD57u, 0x1C3D3D32u, 0xD68F79C7u,
    0x8B2D1B8Fu, 0x419F5F7Au, 0x68C01B45u, 0xA2725FB0u, 0xFFD03DF8u, 0x3562790Du,
    0x4494F968u, 0x8E26BD9Du, 0xD384DFD5u, 0x19369B20u, 0xE1E9E994u, 0x2B5BAD61u,
    0x76F9CF29u, 0xBC4B8BDCu, 0xCDBD0BB9u, 0x070F4F4Cu, 0x5AAD2D04u, 0x901F69F1u,
    0xB9402DCEu, 0x73F2693Bu, 0x2E500B73u, 0xE4E24F86u, 0x9514CFE3u, 0x5FA68B16u,
    0x0204E95Eu, 0xC8B6ADABu, 0x50BA6120u, 0x9A0825D5u, 0xC7AA479Du, 0x0D180368u,
    0x7CEE830Du, 0xB65CC7F8u, 0xEBFEA5B0u, 0x214CE145u, 0x0813A57Au, 0xC2A1E18Fu,
    0x9F0383C7u, 0x55B1C732u, 0x24474757u, 0xEEF503A2u, 0xB35761EAu, 0x79E5251Fu,
    0x409D2BD5u, 0x8A2F6F20u, 0xD78D0D68u, 0x1D3F499Du, 0x6CC9C9F8u, 0xA67B8D0Du,
    0xFBD9EF45u, 0x316BABB0u, 0x1834EF8Fu, 0xD286AB7Au, 0x8F24C932u, 0x45968DC7u,
    0x34600DA2u, 0xFED24957u, 0xA3702B1Fu, 0x69C26FEAu, 0xF1CEA361u, 0x3B7CE794u,
    0x66DE85DCu, 0xAC6CC129u, 0xDD9A414Cu, 0x172805B9u, 0x4A8A67F1u, 0x80382304u,
    0xA967673Bu, 0x63D523CEu, 0x3E774186u, 0xF4C50573u, 0x85338516u, 0x4F81C1E3u,
    0x1223A3ABu, 0xD891E75Eu, 0x204E95EAu, 0xEAFCD11Fu, 0xB75EB357u, 0x7DECF7A2u,
    0x0C1A77C7u, 0xC6A83332u, 0x9B0A517Au, 0x51B8158Fu, 0x78E751B0u, 0xB2551545u,
    0xEFF7770Du, 0x254533F8u, 0x54B3B39Du, 0x9E01F768u, 0xC3A39520u, 0x0911D1D5u,
    0x911D1D5Eu, 0x5BAF59ABu, 0x060D3BE3u, 0xCCBF7F16u, 0xBD49FF73u, 0x77FBBB86u,
    0x2A59D9CEu, 0xE0EB9D3Bu, 0xC9B4D904u, 0x03069DF1u, 0x5EA4FFB9u, 0x9416BB4Cu,
    0xE5E03B29u, 0x2F527FDCu, 0x72F01D94u, 0xB8425961u,
};
inline uint32_t crcCellTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTileMixLocal(const void* data, size_t n, uint32_t seed = 0x5CFBCAECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x88C42295u; k = (k << 16) | (k >> 16); k *= 0xC4C8857Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC649E27Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x88C42295u; t = (t << 16) | (t >> 16); t *= 0xC4C8857Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketCodec {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotTableDense: reflected CRC table for polynomial 0x36EE6661.
static const uint32_t kSlotTableDense[256] = {
    0x00000000u, 0x0909A554u, 0x12134AA8u, 0x1B1AEFFCu, 0x24269550u, 0x2D2F3004u,
    0x3635DFF8u, 0x3F3C7AACu, 0x2591E663u, 0x2C984337u, 0x3782ACCBu, 0x3E8B099Fu,
    0x01B77333u, 0x08BED667u, 0x13A4399Bu, 0x1AAD9CCFu, 0x26FF0005u, 0x2FF6A551u,
    0x34EC4AADu, 0x3DE5EFF9u, 0x02D99555u, 0x0BD03001u, 0x10CADFFDu, 0x19C37AA9u,
    0x036EE666u, 0x0A674332u, 0x117DACCEu, 0x1874099Au, 0x27487336u, 0x2E41D662u,
    0x355B399Eu, 0x3C529CCAu, 0x2022CCC9u, 0x292B699Du, 0x32318661u, 0x3B382335u,
    0x04045999u, 0x0D0DFCCDu, 0x16171331u, 0x1F1EB665u, 0x05B32AAAu, 0x0CBA8FFEu,
    0x17A06002u, 0x1EA9C556u, 0x2195BFFAu, 0x289C1AAEu, 0x3386F552u, 0x3A8F5006u,
    0x06DDCCCCu, 0x0FD46998u, 0x14CE8664u, 0x1DC72330u, 0x22FB599Cu, 0x2BF2FCC8u,
    0x30E81334u, 0x39E1B660u, 0x234C2AAFu, 0x2A458FFBu, 0x315F6007u, 0x3856C553u,
    0x076ABFFFu, 0x0E631AABu, 0x1579F557u, 0x1C705003u, 0x2D995551u, 0x2490F005u,
    0x3F8A1FF9u, 0x3683BAADu, 0x09BFC001u, 0x00B66555u, 0x1BAC8AA9u, 0x12A52FFDu,
    0x0808B332u, 0x01011666u, 0x1A1BF99Au, 0x13125CCEu, 0x2C2E2662u, 0x25278336u,
    0x3E3D6CCAu, 0x3734C99Eu, 0x0B665554u, 0x026FF000u, 0x19751FFCu, 0x107CBAA8u,
    0x2F40C004u, 0x26496550u, 0x3D538AACu, 0x345A2FF8u, 0x2EF7B337u, 0x27FE1663u,
    0x3CE4F99Fu, 0x35ED5CCBu, 0x0AD12667u, 0x03D88333u, 0x18C26CCFu, 0x11CBC99Bu,
    0x0DBB9998u, 0x04B23CCCu, 0x1FA8D330u, 0x16A17664u, 0x299D0CC8u, 0x2094A99Cu,
    0x3B8E4660u, 0x3287E334u, 0x282A7FFBu, 0x2123DAAFu, 0x3A393553u, 0x33309007u,
    0x0C0CEAABu, 0x05054FFFu, 0x1E1FA003u, 0x17160557u, 0x2B44999Du, 0x224D3CC9u,
    0x3957D335u, 0x305E7661u, 0x0F620CCDu, 0x066BA999u, 0x1D714665u, 0x1478E331u,
    0x0ED57FFEu, 0x07DCDAAAu, 0x1CC63556u, 0x15CF9002u, 0x2AF3EAAEu, 0x23FA4FFAu,
    0x38E0A006u, 0x31E90552u, 0x36EE6661u, 0x3FE7C335u, 0x24FD2CC9u, 0x2DF4899Du,
    0x12C8F331u, 0x1BC15665u, 0x00DBB999u, 0x09D21CCDu, 0x137F8002u, 0x1A762556u,
    0x016CCAAAu, 0x08656FFEu, 0x37591552u, 0x3E50B006u, 0x254A5FFAu, 0x2C43FAAEu,
    0x10116664u, 0x1918C330u, 0x02022CCCu, 0x0B0B8998u, 0x3437F334u, 0x3D3E5660u,
    0x2624B99Cu, 0x2F2D1CC8u, 0x35808007u, 0x3C892553u, 0x2793CAAFu, 0x2E9A6FFBu,
    0x11A61557u, 0x18AFB003u, 0x03B55FFFu, 0x0ABCFAABu, 0x16CCAAA8u, 0x1FC50FFCu,
    0x04DFE000u, 0x0DD64554u, 0x32EA3FF8u, 0x3BE39AACu, 0x20F97550u, 0x29F0D004u,
    0x335D4CCBu, 0x3A54E99Fu, 0x214E0663u, 0x2847A337u, 0x177BD99Bu, 0x1E727CCFu,
    0x05689333u, 0x0C613667u, 0x3033AAADu, 0x393A0FF9u, 0x2220E005u, 0x2B294551u,
    0x14153FFDu, 0x1D1C9AA9u, 0x06067555u, 0x0F0FD001u, 0x15A24CCEu, 0x1CABE99Au,
    0x07B10666u, 0x0EB8A332u, 0x3184D99Eu, 0x388D7CCAu, 0x23979336u, 0x2A9E3662u,
    0x1B773330u, 0x127E9664u, 0x09647998u, 0x006DDCCCu, 0x3F51A660u, 0x36580334u,
    0x2D42ECC8u, 0x244B499Cu, 0x3EE6D553u, 0x37EF7007u, 0x2CF59FFBu, 0x25FC3AAFu,
    0x1AC04003u, 0x13C9E557u, 0x08D30AABu, 0x01DAAFFFu, 0x3D883335u, 0x34819661u,
    0x2F9B799Du, 0x2692DCC9u, 0x19AEA665u, 0x10A70331u, 0x0BBDECCDu, 0x02B44999u,
    0x1819D556u, 0x11107002u, 0x0A0A9FFEu, 0x03033AAAu, 0x3C3F4006u, 0x3536E552u,
    0x2E2C0AAEu, 0x2725AFFAu, 0x3B55FFF9u, 0x325C5AADu, 0x2946B551u, 0x204F1005u,
    0x1F736AA9u, 0x167ACFFDu, 0x0D602001u, 0x04698555u, 0x1EC4199Au, 0x17CDBCCEu,
    0x0CD75332u, 0x05DEF666u, 0x3AE28CCAu, 0x33EB299Eu, 0x28F1C662u, 0x21F86336u,
    0x1DAAFFFCu, 0x14A35AA8u, 0x0FB9B554u, 0x06B01000u, 0x398C6AACu, 0x3085CFF8u,
    0x2B9F2004u, 0x22968550u, 0x383B199Fu, 0x3132BCCBu, 0x2A285337u, 0x2321F663u,
    0x1C1D8CCFu, 0x1514299Bu, 0x0E0EC667u, 0x07076333u,
};
inline uint32_t crcSlotTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
