// src/ui/layout/token_grid_0439.cpp
// ath engine 41.30-beta -- ui/layout
#include <mutex>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <functional>
#include <vector>

namespace ath::ui {

static constexpr const char* kBuild_0439 = "41.30-beta";

// EpochDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderOrdered {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// HandleLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutLocal(ItemHandleLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// TokenSinkLocal: ring of formatted log records; oldest overwritten when full.
class TokenSinkLocal {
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

// TileLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayoutEx(ItemTileLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

inline uint32_t hashBucketMixEx(const void* data, size_t n, uint32_t seed = 0x7BFD3E1Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x79FE978Du; k = (k << 17) | (k >> 15); k *= 0xCA4197ADu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x83D161CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x79FE978Du; t = (t << 17) | (t >> 15); t *= 0xCA4197ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVecOrdered: 3-component vector helpers.
struct CursorVecOrdered { float x, y, z; };
inline CursorVecOrdered operator+(CursorVecOrdered a, CursorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecOrdered operator-(CursorVecOrdered a, CursorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecOrdered operator*(CursorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecOrdered a, CursorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecOrdered cross(CursorVecOrdered a, CursorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CursorVecOrdered normalize(CursorVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecOrdered{0, 0, 0}; }
inline CursorVecOrdered lerp(CursorVecOrdered a, CursorVecOrdered b, float t) { return a + (b - a) * t; }

// CellLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayoutLinear(ItemCellLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// IslandLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutSparse(ItemIslandLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// ProbeSinkLite: ring of formatted log records; oldest overwritten when full.
class ProbeSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketTableLocal: reflected CRC table for polynomial 0xC75DF29F.
static const uint32_t kPacketTableLocal[256] = {
    0x00000000u, 0xA660C7FFu, 0xC27A6AC1u, 0x641AAD3Eu, 0x0A4F30BDu, 0xAC2FF742u,
    0xC8355A7Cu, 0x6E559D83u, 0x149E617Au, 0xB2FEA685u, 0xD6E40BBBu, 0x7084CC44u,
    0x1ED151C7u, 0xB8B19638u, 0xDCAB3B06u, 0x7ACBFCF9u, 0x293CC2F4u, 0x8F5C050Bu,
    0xEB46A835u, 0x4D266FCAu, 0x2373F249u, 0x851335B6u, 0xE1099888u, 0x47695F77u,
    0x3DA2A38Eu, 0x9BC26471u, 0xFFD8C94Fu, 0x59B80EB0u, 0x37ED9333u, 0x918D54CCu,
    0xF597F9F2u, 0x53F73E0Du, 0x527985E8u, 0xF4194217u, 0x9003EF29u, 0x366328D6u,
    0x5836B555u, 0xFE5672AAu, 0x9A4CDF94u, 0x3C2C186Bu, 0x46E7E492u, 0xE087236Du,
    0x849D8E53u, 0x22FD49ACu, 0x4CA8D42Fu, 0xEAC813D0u, 0x8ED2BEEEu, 0x28B27911u,
    0x7B45471Cu, 0xDD2580E3u, 0xB93F2DDDu, 0x1F5FEA22u, 0x710A77A1u, 0xD76AB05Eu,
    0xB3701D60u, 0x1510DA9Fu, 0x6FDB2666u, 0xC9BBE199u, 0xADA14CA7u, 0x0BC18B58u,
    0x659416DBu, 0xC3F4D124u, 0xA7EE7C1Au, 0x018EBBE5u, 0xA4F30BD0u, 0x0293CC2Fu,
    0x66896111u, 0xC0E9A6EEu, 0xAEBC3B6Du, 0x08DCFC92u, 0x6CC651ACu, 0xCAA69653u,
    0xB06D6AAAu, 0x160DAD55u, 0x7217006Bu, 0xD477C794u, 0xBA225A17u, 0x1C429DE8u,
    0x785830D6u, 0xDE38F729u, 0x8DCFC924u, 0x2BAF0EDBu, 0x4FB5A3E5u, 0xE9D5641Au,
    0x8780F999u, 0x21E03E66u, 0x45FA9358u, 0xE39A54A7u, 0x9951A85Eu, 0x3F316FA1u,
    0x5B2BC29Fu, 0xFD4B0560u, 0x931E98E3u, 0x357E5F1Cu, 0x5164F222u, 0xF70435DDu,
    0xF68A8E38u, 0x50EA49C7u, 0x34F0E4F9u, 0x92902306u, 0xFCC5BE85u, 0x5AA5797Au,
    0x3EBFD444u, 0x98DF13BBu, 0xE214EF42u, 0x447428BDu, 0x206E8583u, 0x860E427Cu,
    0xE85BDFFFu, 0x4E3B1800u, 0x2A21B53Eu, 0x8C4172C1u, 0xDFB64CCCu, 0x79D68B33u,
    0x1DCC260Du, 0xBBACE1F2u, 0xD5F97C71u, 0x7399BB8Eu, 0x178316B0u, 0xB1E3D14Fu,
    0xCB282DB6u, 0x6D48EA49u, 0x09524777u, 0xAF328088u, 0xC1671D0Bu, 0x6707DAF4u,
    0x031D77CAu, 0xA57DB035u, 0xC75DF29Fu, 0x613D3560u, 0x0527985Eu, 0xA3475FA1u,
    0xCD12C222u, 0x6B7205DDu, 0x0F68A8E3u, 0xA9086F1Cu, 0xD3C393E5u, 0x75A3541Au,
    0x11B9F924u, 0xB7D93EDBu, 0xD98CA358u, 0x7FEC64A7u, 0x1BF6C999u, 0xBD960E66u,
    0xEE61306Bu, 0x4801F794u, 0x2C1B5AAAu, 0x8A7B9D55u, 0xE42E00D6u, 0x424EC729u,
    0x26546A17u, 0x8034ADE8u, 0xFAFF5111u, 0x5C9F96EEu, 0x38853BD0u, 0x9EE5FC2Fu,
    0xF0B061ACu, 0x56D0A653u, 0x32CA0B6Du, 0x94AACC92u, 0x95247777u, 0x3344B088u,
    0x575E1DB6u, 0xF13EDA49u, 0x9F6B47CAu, 0x390B8035u, 0x5D112D0Bu, 0xFB71EAF4u,
    0x81BA160Du, 0x27DAD1F2u, 0x43C07CCCu, 0xE5A0BB33u, 0x8BF526B0u, 0x2D95E14Fu,
    0x498F4C71u, 0xEFEF8B8Eu, 0xBC18B583u, 0x1A78727Cu, 0x7E62DF42u, 0xD80218BDu,
    0xB657853Eu, 0x103742C1u, 0x742DEFFFu, 0xD24D2800u, 0xA886D4F9u, 0x0EE61306u,
    0x6AFCBE38u, 0xCC9C79C7u, 0xA2C9E444u, 0x04A923BBu, 0x60B38E85u, 0xC6D3497Au,
    0x63AEF94Fu, 0xC5CE3EB0u, 0xA1D4938Eu, 0x07B45471u, 0x69E1C9F2u, 0xCF810E0Du,
    0xAB9BA333u, 0x0DFB64CCu, 0x77309835u, 0xD1505FCAu, 0xB54AF2F4u, 0x132A350Bu,
    0x7D7FA888u, 0xDB1F6F77u, 0xBF05C249u, 0x196505B6u, 0x4A923BBBu, 0xECF2FC44u,
    0x88E8517Au, 0x2E889685u, 0x40DD0B06u, 0xE6BDCCF9u, 0x82A761C7u, 0x24C7A638u,
    0x5E0C5AC1u, 0xF86C9D3Eu, 0x9C763000u, 0x3A16F7FFu, 0x54436A7Cu, 0xF223AD83u,
    0x963900BDu, 0x3059C742u, 0x31D77CA7u, 0x97B7BB58u, 0xF3AD1666u, 0x55CDD199u,
    0x3B984C1Au, 0x9DF88BE5u, 0xF9E226DBu, 0x5F82E124u, 0x25491DDDu, 0x8329DA22u,
    0xE733771Cu, 0x4153B0E3u, 0x2F062D60u, 0x8966EA9Fu, 0xED7C47A1u, 0x4B1C805Eu,
    0x18EBBE53u, 0xBE8B79ACu, 0xDA91D492u, 0x7CF1136Du, 0x12A48EEEu, 0xB4C44911u,
    0xD0DEE42Fu, 0x76BE23D0u, 0x0C75DF29u, 0xAA1518D6u, 0xCE0FB5E8u, 0x686F7217u,
    0x063AEF94u, 0xA05A286Bu, 0xC4408555u, 0x622042AAu,
};
inline uint32_t crcPacketTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderLite {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// FrameTableDense: reflected CRC table for polynomial 0x434D4BF1.
static const uint32_t kFrameTableDense[256] = {
    0x00000000u, 0x4C81F3D7u, 0x1F99704Du, 0x5318839Au, 0x3F32E09Au, 0x73B3134Du,
    0x20AB90D7u, 0x6C2A6300u, 0x7E65C134u, 0x32E432E3u, 0x61FCB179u, 0x2D7D42AEu,
    0x415721AEu, 0x0DD6D279u, 0x5ECE51E3u, 0x124FA234u, 0x7A51158Bu, 0x36D0E65Cu,
    0x65C865C6u, 0x29499611u, 0x4563F511u, 0x09E206C6u, 0x5AFA855Cu, 0x167B768Bu,
    0x0434D4BFu, 0x48B52768u, 0x1BADA4F2u, 0x572C5725u, 0x3B063425u, 0x7787C7F2u,
    0x249F4468u, 0x681EB7BFu, 0x7238BCF5u, 0x3EB94F22u, 0x6DA1CCB8u, 0x21203F6Fu,
    0x4D0A5C6Fu, 0x018BAFB8u, 0x52932C22u, 0x1E12DFF5u, 0x0C5D7DC1u, 0x40DC8E16u,
    0x13C40D8Cu, 0x5F45FE5Bu, 0x336F9D5Bu, 0x7FEE6E8Cu, 0x2CF6ED16u, 0x60771EC1u,
    0x0869A97Eu, 0x44E85AA9u, 0x17F0D933u, 0x5B712AE4u, 0x375B49E4u, 0x7BDABA33u,
    0x28C239A9u, 0x6443CA7Eu, 0x760C684Au, 0x3A8D9B9Du, 0x69951807u, 0x2514EBD0u,
    0x493E88D0u, 0x05BF7B07u, 0x56A7F89Du, 0x1A260B4Au, 0x62EBEE09u, 0x2E6A1DDEu,
    0x7D729E44u, 0x31F36D93u, 0x5DD90E93u, 0x1158FD44u, 0x42407EDEu, 0x0EC18D09u,
    0x1C8E2F3Du, 0x500FDCEAu, 0x03175F70u, 0x4F96ACA7u, 0x23BCCFA7u, 0x6F3D3C70u,
    0x3C25BFEAu, 0x70A44C3Du, 0x18BAFB82u, 0x543B0855u, 0x07238BCFu, 0x4BA27818u,
    0x27881B18u, 0x6B09E8CFu, 0x38116B55u, 0x74909882u, 0x66DF3AB6u, 0x2A5EC961u,
    0x79464AFBu, 0x35C7B92Cu, 0x59EDDA2Cu, 0x156C29FBu, 0x4674AA61u, 0x0AF559B6u,
    0x10D352FCu, 0x5C52A12Bu, 0x0F4A22B1u, 0x43CBD166u, 0x2FE1B266u, 0x636041B1u,
    0x3078C22Bu, 0x7CF931FCu, 0x6EB693C8u, 0x2237601Fu, 0x712FE385u, 0x3DAE1052u,
    0x51847352u, 0x1D058085u, 0x4E1D031Fu, 0x029CF0C8u, 0x6A824777u, 0x2603B4A0u,
    0x751B373Au, 0x399AC4EDu, 0x55B0A7EDu, 0x1931543Au, 0x4A29D7A0u, 0x06A82477u,
    0x14E78643u, 0x58667594u, 0x0B7EF60Eu, 0x47FF05D9u, 0x2BD566D9u, 0x6754950Eu,
    0x344C1694u, 0x78CDE543u, 0x434D4BF1u, 0x0FCCB826u, 0x5CD43BBCu, 0x1055C86Bu,
    0x7C7FAB6Bu, 0x30FE58BCu, 0x63E6DB26u, 0x2F6728F1u, 0x3D288AC5u, 0x71A97912u,
    0x22B1FA88u, 0x6E30095Fu, 0x021A6A5Fu, 0x4E9B9988u, 0x1D831A12u, 0x5102E9C5u,
    0x391C5E7Au, 0x759DADADu, 0x26852E37u, 0x6A04DDE0u, 0x062EBEE0u, 0x4AAF4D37u,
    0x19B7CEADu, 0x55363D7Au, 0x47799F4Eu, 0x0BF86C99u, 0x58E0EF03u, 0x14611CD4u,
    0x784B7FD4u, 0x34CA8C03u, 0x67D20F99u, 0x2B53FC4Eu, 0x3175F704u, 0x7DF404D3u,
    0x2EEC8749u, 0x626D749Eu, 0x0E47179Eu, 0x42C6E449u, 0x11DE67D3u, 0x5D5F9404u,
    0x4F103630u, 0x0391C5E7u, 0x5089467Du, 0x1C08B5AAu, 0x7022D6AAu, 0x3CA3257Du,
    0x6FBBA6E7u, 0x233A5530u, 0x4B24E28Fu, 0x07A51158u, 0x54BD92C2u, 0x183C6115u,
    0x74160215u, 0x3897F1C2u, 0x6B8F7258u, 0x270E818Fu, 0x354123BBu, 0x79C0D06Cu,
    0x2AD853F6u, 0x6659A021u, 0x0A73C321u, 0x46F230F6u, 0x15EAB36Cu, 0x596B40BBu,
    0x21A6A5F8u, 0x6D27562Fu, 0x3E3FD5B5u, 0x72BE2662u, 0x1E944562u, 0x5215B6B5u,
    0x010D352Fu, 0x4D8CC6F8u, 0x5FC364CCu, 0x1342971Bu, 0x405A1481u, 0x0CDBE756u,
    0x60F18456u, 0x2C707781u, 0x7F68F41Bu, 0x33E907CCu, 0x5BF7B073u, 0x177643A4u,
    0x446EC03Eu, 0x08EF33E9u, 0x64C550E9u, 0x2844A33Eu, 0x7B5C20A4u, 0x37DDD373u,
    0x25927147u, 0x69138290u, 0x3A0B010Au, 0x768AF2DDu, 0x1AA091DDu, 0x5621620Au,
    0x0539E190u, 0x49B81247u, 0x539E190Du, 0x1F1FEADAu, 0x4C076940u, 0x00869A97u,
    0x6CACF997u, 0x202D0A40u, 0x733589DAu, 0x3FB47A0Du, 0x2DFBD839u, 0x617A2BEEu,
    0x3262A874u, 0x7EE35BA3u, 0x12C938A3u, 0x5E48CB74u, 0x0D5048EEu, 0x41D1BB39u,
    0x29CF0C86u, 0x654EFF51u, 0x36567CCBu, 0x7AD78F1Cu, 0x16FDEC1Cu, 0x5A7C1FCBu,
    0x09649C51u, 0x45E56F86u, 0x57AACDB2u, 0x1B2B3E65u, 0x4833BDFFu, 0x04B24E28u,
    0x68982D28u, 0x2419DEFFu, 0x77015D65u, 0x3B80AEB2u,
};
inline uint32_t crcFrameTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ProbeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderPacked {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// TicketDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderPacked {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// GlyphDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderStable {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
