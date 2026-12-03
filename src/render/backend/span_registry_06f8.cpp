// src/render/backend/span_registry_06f8.cpp
// ath engine 41.30-beta -- render/backend
#include <new>
#include <cstddef>
#include <atomic>
#include <cstring>
#include <string>
#include <cstdint>
#include <utility>
#include <memory>
#include <mutex>
#include <cstdlib>
#include "ath/core/pixel_buffer_0465.h"

namespace ath::render {

static constexpr const char* kBuild_06f8 = "41.30-beta";

// CellTable: reflected CRC table for polynomial 0x533B9FD1.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x7681DF80u, 0x4B7480A3u, 0x3DF55F23u, 0x309E3EE5u, 0x461FE165u,
    0x7BEABE46u, 0x0D6B61C6u, 0x613C7DCAu, 0x17BDA24Au, 0x2A48FD69u, 0x5CC922E9u,
    0x51A2432Fu, 0x27239CAFu, 0x1AD6C38Cu, 0x6C571C0Cu, 0x640FC437u, 0x128E1BB7u,
    0x2F7B4494u, 0x59FA9B14u, 0x5491FAD2u, 0x22102552u, 0x1FE57A71u, 0x6964A5F1u,
    0x0533B9FDu, 0x73B2667Du, 0x4E47395Eu, 0x38C6E6DEu, 0x35AD8718u, 0x432C5898u,
    0x7ED907BBu, 0x0858D83Bu, 0x6E68B7CDu, 0x18E9684Du, 0x251C376Eu, 0x539DE8EEu,
    0x5EF68928u, 0x287756A8u, 0x1582098Bu, 0x6303D60Bu, 0x0F54CA07u, 0x79D51587u,
    0x44204AA4u, 0x32A19524u, 0x3FCAF4E2u, 0x494B2B62u, 0x74BE7441u, 0x023FABC1u,
    0x0A6773FAu, 0x7CE6AC7Au, 0x4113F359u, 0x37922CD9u, 0x3AF94D1Fu, 0x4C78929Fu,
    0x718DCDBCu, 0x070C123Cu, 0x6B5B0E30u, 0x1DDAD1B0u, 0x202F8E93u, 0x56AE5113u,
    0x5BC530D5u, 0x2D44EF55u, 0x10B1B076u, 0x66306FF6u, 0x7AA65039u, 0x0C278FB9u,
    0x31D2D09Au, 0x47530F1Au, 0x4A386EDCu, 0x3CB9B15Cu, 0x014CEE7Fu, 0x77CD31FFu,
    0x1B9A2DF3u, 0x6D1BF273u, 0x50EEAD50u, 0x266F72D0u, 0x2B041316u, 0x5D85CC96u,
    0x607093B5u, 0x16F14C35u, 0x1EA9940Eu, 0x68284B8Eu, 0x55DD14ADu, 0x235CCB2Du,
    0x2E37AAEBu, 0x58B6756Bu, 0x65432A48u, 0x13C2F5C8u, 0x7F95E9C4u, 0x09143644u,
    0x34E16967u, 0x4260B6E7u, 0x4F0BD721u, 0x398A08A1u, 0x047F5782u, 0x72FE8802u,
    0x14CEE7F4u, 0x624F3874u, 0x5FBA6757u, 0x293BB8D7u, 0x2450D911u, 0x52D10691u,
    0x6F2459B2u, 0x19A58632u, 0x75F29A3Eu, 0x037345BEu, 0x3E861A9Du, 0x4807C51Du,
    0x456CA4DBu, 0x33ED7B5Bu, 0x0E182478u, 0x7899FBF8u, 0x70C123C3u, 0x0640FC43u,
    0x3BB5A360u, 0x4D347CE0u, 0x405F1D26u, 0x36DEC2A6u, 0x0B2B9D85u, 0x7DAA4205u,
    0x11FD5E09u, 0x677C8189u, 0x5A89DEAAu, 0x2C08012Au, 0x216360ECu, 0x57E2BF6Cu,
    0x6A17E04Fu, 0x1C963FCFu, 0x533B9FD1u, 0x25BA4051u, 0x184F1F72u, 0x6ECEC0F2u,
    0x63A5A134u, 0x15247EB4u, 0x28D12197u, 0x5E50FE17u, 0x3207E21Bu, 0x44863D9Bu,
    0x797362B8u, 0x0FF2BD38u, 0x0299DCFEu, 0x7418037Eu, 0x49ED5C5Du, 0x3F6C83DDu,
    0x37345BE6u, 0x41B58466u, 0x7C40DB45u, 0x0AC104C5u, 0x07AA6503u, 0x712BBA83u,
    0x4CDEE5A0u, 0x3A5F3A20u, 0x5608262Cu, 0x2089F9ACu, 0x1D7CA68Fu, 0x6BFD790Fu,
    0x669618C9u, 0x1017C749u, 0x2DE2986Au, 0x5B6347EAu, 0x3D53281Cu, 0x4BD2F79Cu,
    0x7627A8BFu, 0x00A6773Fu, 0x0DCD16F9u, 0x7B4CC979u, 0x46B9965Au, 0x303849DAu,
    0x5C6F55D6u, 0x2AEE8A56u, 0x171BD575u, 0x619A0AF5u, 0x6CF16B33u, 0x1A70B4B3u,
    0x2785EB90u, 0x51043410u, 0x595CEC2Bu, 0x2FDD33ABu, 0x12286C88u, 0x64A9B308u,
    0x69C2D2CEu, 0x1F430D4Eu, 0x22B6526Du, 0x54378DEDu, 0x386091E1u, 0x4EE14E61u,
    0x73141142u, 0x0595CEC2u, 0x08FEAF04u, 0x7E7F7084u, 0x438A2FA7u, 0x350BF027u,
    0x299DCFE8u, 0x5F1C1068u, 0x62E94F4Bu, 0x146890CBu, 0x1903F10Du, 0x6F822E8Du,
    0x527771AEu, 0x24F6AE2Eu, 0x48A1B222u, 0x3E206DA2u, 0x03D53281u, 0x7554ED01u,
    0x783F8CC7u, 0x0EBE5347u, 0x334B0C64u, 0x45CAD3E4u, 0x4D920BDFu, 0x3B13D45Fu,
    0x06E68B7Cu, 0x706754FCu, 0x7D0C353Au, 0x0B8DEABAu, 0x3678B599u, 0x40F96A19u,
    0x2CAE7615u, 0x5A2FA995u, 0x67DAF6B6u, 0x115B2936u, 0x1C3048F0u, 0x6AB19770u,
    0x5744C853u, 0x21C517D3u, 0x47F57825u, 0x3174A7A5u, 0x0C81F886u, 0x7A002706u,
    0x776B46C0u, 0x01EA9940u, 0x3C1FC663u, 0x4A9E19E3u, 0x26C905EFu, 0x5048DA6Fu,
    0x6DBD854Cu, 0x1B3C5ACCu, 0x16573B0Au, 0x60D6E48Au, 0x5D23BBA9u, 0x2BA26429u,
    0x23FABC12u, 0x557B6392u, 0x688E3CB1u, 0x1E0FE331u, 0x136482F7u, 0x65E55D77u,
    0x58100254u, 0x2E91DDD4u, 0x42C6C1D8u, 0x34471E58u, 0x09B2417Bu, 0x7F339EFBu,
    0x7258FF3Du, 0x04D920BDu, 0x392C7F9Eu, 0x4FADA01Eu,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkMt: ring of formatted log records; oldest overwritten when full.
class GlyphSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0x13FF355Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD532390Du; k = (k << 12) | (k >> 20); k *= 0x972D130Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCC7F5E03u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD532390Du; t = (t << 12) | (t >> 20); t *= 0x972D130Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class ChunkModeSparse : uint16_t {
    Sleeping = 0,
    Pending = 2,
    Static = 8,
    Evicted = 12,
    Ready = 16,
    Muted = 20,
    Draining = 6,
    Unreliable = 7,
    Locked = 32,
    Lost = 9,
    Late = 40,
    Stalled = 11,
    Idle = 24,
    Trigger = 13,
    OneShot = 14,
    Unique = 60,
    Looping = 33,
    Faded = 68
};
inline const char* toString(ChunkModeSparse v) {
    switch (v) {
        case ChunkModeSparse::Sleeping: return "Sleeping";
        case ChunkModeSparse::Pending: return "Pending";
        case ChunkModeSparse::Static: return "Static";
        case ChunkModeSparse::Evicted: return "Evicted";
        case ChunkModeSparse::Ready: return "Ready";
        case ChunkModeSparse::Muted: return "Muted";
        case ChunkModeSparse::Draining: return "Draining";
        case ChunkModeSparse::Unreliable: return "Unreliable";
        case ChunkModeSparse::Locked: return "Locked";
        case ChunkModeSparse::Lost: return "Lost";
        case ChunkModeSparse::Late: return "Late";
        case ChunkModeSparse::Stalled: return "Stalled";
        case ChunkModeSparse::Idle: return "Idle";
        case ChunkModeSparse::Trigger: return "Trigger";
        case ChunkModeSparse::OneShot: return "OneShot";
        case ChunkModeSparse::Unique: return "Unique";
        case ChunkModeSparse::Looping: return "Looping";
        case ChunkModeSparse::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashNodeMixLite(const void* data, size_t n, uint32_t seed = 0x49BC1C8Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x34771E97u; k = (k << 13) | (k >> 19); k *= 0x58E39A57u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8990DDDCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x34771E97u; t = (t << 13) | (t >> 19); t *= 0x58E39A57u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryTable: reflected CRC table for polynomial 0xF1683EE5.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x633529DFu, 0xC66A53BEu, 0xA55F7A61u, 0x6E04DAB7u, 0x0D31F368u,
    0xA86E8909u, 0xCB5BA0D6u, 0xDC09B56Eu, 0xBF3C9CB1u, 0x1A63E6D0u, 0x7956CF0Fu,
    0xB20D6FD9u, 0xD1384606u, 0x74673C67u, 0x175215B8u, 0x5AC31717u, 0x39F63EC8u,
    0x9CA944A9u, 0xFF9C6D76u, 0x34C7CDA0u, 0x57F2E47Fu, 0xF2AD9E1Eu, 0x9198B7C1u,
    0x86CAA279u, 0xE5FF8BA6u, 0x40A0F1C7u, 0x2395D818u, 0xE8CE78CEu, 0x8BFB5111u,
    0x2EA42B70u, 0x4D9102AFu, 0xB5862E2Eu, 0xD6B307F1u, 0x73EC7D90u, 0x10D9544Fu,
    0xDB82F499u, 0xB8B7DD46u, 0x1DE8A727u, 0x7EDD8EF8u, 0x698F9B40u, 0x0ABAB29Fu,
    0xAFE5C8FEu, 0xCCD0E121u, 0x078B41F7u, 0x64BE6828u, 0xC1E11249u, 0xA2D43B96u,
    0xEF453939u, 0x8C7010E6u, 0x292F6A87u, 0x4A1A4358u, 0x8141E38Eu, 0xE274CA51u,
    0x472BB030u, 0x241E99EFu, 0x334C8C57u, 0x5079A588u, 0xF526DFE9u, 0x9613F636u,
    0x5D4856E0u, 0x3E7D7F3Fu, 0x9B22055Eu, 0xF8172C81u, 0x89DC2197u, 0xEAE90848u,
    0x4FB67229u, 0x2C835BF6u, 0xE7D8FB20u, 0x84EDD2FFu, 0x21B2A89Eu, 0x42878141u,
    0x55D594F9u, 0x36E0BD26u, 0x93BFC747u, 0xF08AEE98u, 0x3BD14E4Eu, 0x58E46791u,
    0xFDBB1DF0u, 0x9E8E342Fu, 0xD31F3680u, 0xB02A1F5Fu, 0x1575653Eu, 0x76404CE1u,
    0xBD1BEC37u, 0xDE2EC5E8u, 0x7B71BF89u, 0x18449656u, 0x0F1683EEu, 0x6C23AA31u,
    0xC97CD050u, 0xAA49F98Fu, 0x61125959u, 0x02277086u, 0xA7780AE7u, 0xC44D2338u,
    0x3C5A0FB9u, 0x5F6F2666u, 0xFA305C07u, 0x990575D8u, 0x525ED50Eu, 0x316BFCD1u,
    0x943486B0u, 0xF701AF6Fu, 0xE053BAD7u, 0x83669308u, 0x2639E969u, 0x450CC0B6u,
    0x8E576060u, 0xED6249BFu, 0x483D33DEu, 0x2B081A01u, 0x669918AEu, 0x05AC3171u,
    0xA0F34B10u, 0xC3C662CFu, 0x089DC219u, 0x6BA8EBC6u, 0xCEF791A7u, 0xADC2B878u,
    0xBA90ADC0u, 0xD9A5841Fu, 0x7CFAFE7Eu, 0x1FCFD7A1u, 0xD4947777u, 0xB7A15EA8u,
    0x12FE24C9u, 0x71CB0D16u, 0xF1683EE5u, 0x925D173Au, 0x37026D5Bu, 0x54374484u,
    0x9F6CE452u, 0xFC59CD8Du, 0x5906B7ECu, 0x3A339E33u, 0x2D618B8Bu, 0x4E54A254u,
    0xEB0BD835u, 0x883EF1EAu, 0x4365513Cu, 0x205078E3u, 0x850F0282u, 0xE63A2B5Du,
    0xABAB29F2u, 0xC89E002Du, 0x6DC17A4Cu, 0x0EF45393u, 0xC5AFF345u, 0xA69ADA9Au,
    0x03C5A0FBu, 0x60F08924u, 0x77A29C9Cu, 0x1497B543u, 0xB1C8CF22u, 0xD2FDE6FDu,
    0x19A6462Bu, 0x7A936FF4u, 0xDFCC1595u, 0xBCF93C4Au, 0x44EE10CBu, 0x27DB3914u,
    0x82844375u, 0xE1B16AAAu, 0x2AEACA7Cu, 0x49DFE3A3u, 0xEC8099C2u, 0x8FB5B01Du,
    0x98E7A5A5u, 0xFBD28C7Au, 0x5E8DF61Bu, 0x3DB8DFC4u, 0xF6E37F12u, 0x95D656CDu,
    0x30892CACu, 0x53BC0573u, 0x1E2D07DCu, 0x7D182E03u, 0xD8475462u, 0xBB727DBDu,
    0x7029DD6Bu, 0x131CF4B4u, 0xB6438ED5u, 0xD576A70Au, 0xC224B2B2u, 0xA1119B6Du,
    0x044EE10Cu, 0x677BC8D3u, 0xAC206805u, 0xCF1541DAu, 0x6A4A3BBBu, 0x097F1264u,
    0x78B41F72u, 0x1B8136ADu, 0xBEDE4CCCu, 0xDDEB6513u, 0x16B0C5C5u, 0x7585EC1Au,
    0xD0DA967Bu, 0xB3EFBFA4u, 0xA4BDAA1Cu, 0xC78883C3u, 0x62D7F9A2u, 0x01E2D07Du,
    0xCAB970ABu, 0xA98C5974u, 0x0CD32315u, 0x6FE60ACAu, 0x22770865u, 0x414221BAu,
    0xE41D5BDBu, 0x87287204u, 0x4C73D2D2u, 0x2F46FB0Du, 0x8A19816Cu, 0xE92CA8B3u,
    0xFE7EBD0Bu, 0x9D4B94D4u, 0x3814EEB5u, 0x5B21C76Au, 0x907A67BCu, 0xF34F4E63u,
    0x56103402u, 0x35251DDDu, 0xCD32315Cu, 0xAE071883u, 0x0B5862E2u, 0x686D4B3Du,
    0xA336EBEBu, 0xC003C234u, 0x655CB855u, 0x0669918Au, 0x113B8432u, 0x720EADEDu,
    0xD751D78Cu, 0xB464FE53u, 0x7F3F5E85u, 0x1C0A775Au, 0xB9550D3Bu, 0xDA6024E4u,
    0x97F1264Bu, 0xF4C40F94u, 0x519B75F5u, 0x32AE5C2Au, 0xF9F5FCFCu, 0x9AC0D523u,
    0x3F9FAF42u, 0x5CAA869Du, 0x4BF89325u, 0x28CDBAFAu, 0x8D92C09Bu, 0xEEA7E944u,
    0x25FC4992u, 0x46C9604Du, 0xE3961A2Cu, 0x80A333F3u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
