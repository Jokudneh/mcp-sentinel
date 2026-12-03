// include/ath/ui/node_codec_0007.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <new>
#include <memory>
#include <utility>
#include <thread>
#include <condition_variable>
#include <vector>

namespace ath::ui {

static constexpr const char* kBuild_0007 = "41.30-beta";

enum class LayerMode : uint16_t {
    Predicted = 0,
    Unique = 2,
    Late = 3,
    Kinematic = 4,
    Clean = 8,
    Ready = 20,
    Resolved = 6,
    Corrected = 7,
    Draining = 16,
    Active = 9,
    Lost = 21,
    Culled = 11,
    Duplicate = 48,
    Sequenced = 13,
    Occluded = 56,
    Locked = 15,
    Trigger = 32,
    Ducked = 17,
    Pending = 18,
    OneShot = 38
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::Unique: return "Unique";
        case LayerMode::Late: return "Late";
        case LayerMode::Kinematic: return "Kinematic";
        case LayerMode::Clean: return "Clean";
        case LayerMode::Ready: return "Ready";
        case LayerMode::Resolved: return "Resolved";
        case LayerMode::Corrected: return "Corrected";
        case LayerMode::Draining: return "Draining";
        case LayerMode::Active: return "Active";
        case LayerMode::Lost: return "Lost";
        case LayerMode::Culled: return "Culled";
        case LayerMode::Duplicate: return "Duplicate";
        case LayerMode::Sequenced: return "Sequenced";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Trigger: return "Trigger";
        case LayerMode::Ducked: return "Ducked";
        case LayerMode::Pending: return "Pending";
        case LayerMode::OneShot: return "OneShot";
    }
    return "?";
}

// EntryVecOrdered: 3-component vector helpers.
struct EntryVecOrdered { float x, y, z; };
inline EntryVecOrdered operator+(EntryVecOrdered a, EntryVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecOrdered operator-(EntryVecOrdered a, EntryVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecOrdered operator*(EntryVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecOrdered a, EntryVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecOrdered cross(EntryVecOrdered a, EntryVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EntryVecOrdered normalize(EntryVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecOrdered{0, 0, 0}; }
inline EntryVecOrdered lerp(EntryVecOrdered a, EntryVecOrdered b, float t) { return a + (b - a) * t; }

// EpochTableMt: reflected CRC table for polynomial 0x3E325043.
static const uint32_t kEpochTableMt[256] = {
    0x00000000u, 0x1BB8EACCu, 0x3771D598u, 0x2CC93F54u, 0x12870BB7u, 0x093FE17Bu,
    0x25F6DE2Fu, 0x3E4E34E3u, 0x250E176Eu, 0x3EB6FDA2u, 0x127FC2F6u, 0x09C7283Au,
    0x37891CD9u, 0x2C31F615u, 0x00F8C941u, 0x1B40238Du, 0x36788E5Bu, 0x2DC06497u,
    0x01095BC3u, 0x1AB1B10Fu, 0x24FF85ECu, 0x3F476F20u, 0x138E5074u, 0x0836BAB8u,
    0x13769935u, 0x08CE73F9u, 0x24074CADu, 0x3FBFA661u, 0x01F19282u, 0x1A49784Eu,
    0x3680471Au, 0x2D38ADD6u, 0x1095BC31u, 0x0B2D56FDu, 0x27E469A9u, 0x3C5C8365u,
    0x0212B786u, 0x19AA5D4Au, 0x3563621Eu, 0x2EDB88D2u, 0x359BAB5Fu, 0x2E234193u,
    0x02EA7EC7u, 0x1952940Bu, 0x271CA0E8u, 0x3CA44A24u, 0x106D7570u, 0x0BD59FBCu,
    0x26ED326Au, 0x3D55D8A6u, 0x119CE7F2u, 0x0A240D3Eu, 0x346A39DDu, 0x2FD2D311u,
    0x031BEC45u, 0x18A30689u, 0x03E32504u, 0x185BCFC8u, 0x3492F09Cu, 0x2F2A1A50u,
    0x11642EB3u, 0x0ADCC47Fu, 0x2615FB2Bu, 0x3DAD11E7u, 0x212B7862u, 0x3A9392AEu,
    0x165AADFAu, 0x0DE24736u, 0x33AC73D5u, 0x28149919u, 0x04DDA64Du, 0x1F654C81u,
    0x04256F0Cu, 0x1F9D85C0u, 0x3354BA94u, 0x28EC5058u, 0x16A264BBu, 0x0D1A8E77u,
    0x21D3B123u, 0x3A6B5BEFu, 0x1753F639u, 0x0CEB1CF5u, 0x202223A1u, 0x3B9AC96Du,
    0x05D4FD8Eu, 0x1E6C1742u, 0x32A52816u, 0x291DC2DAu, 0x325DE157u, 0x29E50B9Bu,
    0x052C34CFu, 0x1E94DE03u, 0x20DAEAE0u, 0x3B62002Cu, 0x17AB3F78u, 0x0C13D5B4u,
    0x31BEC453u, 0x2A062E9Fu, 0x06CF11CBu, 0x1D77FB07u, 0x2339CFE4u, 0x38812528u,
    0x14481A7Cu, 0x0FF0F0B0u, 0x14B0D33Du, 0x0F0839F1u, 0x23C106A5u, 0x3879EC69u,
    0x0637D88Au, 0x1D8F3246u, 0x31460D12u, 0x2AFEE7DEu, 0x07C64A08u, 0x1C7EA0C4u,
    0x30B79F90u, 0x2B0F755Cu, 0x154141BFu, 0x0EF9AB73u, 0x22309427u, 0x39887EEBu,
    0x22C85D66u, 0x3970B7AAu, 0x15B988FEu, 0x0E016232u, 0x304F56D1u, 0x2BF7BC1Du,
    0x073E8349u, 0x1C866985u, 0x3E325043u, 0x258ABA8Fu, 0x094385DBu, 0x12FB6F17u,
    0x2CB55BF4u, 0x370DB138u, 0x1BC48E6Cu, 0x007C64A0u, 0x1B3C472Du, 0x0084ADE1u,
    0x2C4D92B5u, 0x37F57879u, 0x09BB4C9Au, 0x1203A656u, 0x3ECA9902u, 0x257273CEu,
    0x084ADE18u, 0x13F234D4u, 0x3F3B0B80u, 0x2483E14Cu, 0x1ACDD5AFu, 0x01753F63u,
    0x2DBC0037u, 0x3604EAFBu, 0x2D44C976u, 0x36FC23BAu, 0x1A351CEEu, 0x018DF622u,
    0x3FC3C2C1u, 0x247B280Du, 0x08B21759u, 0x130AFD95u, 0x2EA7EC72u, 0x351F06BEu,
    0x19D639EAu, 0x026ED326u, 0x3C20E7C5u, 0x27980D09u, 0x0B51325Du, 0x10E9D891u,
    0x0BA9FB1Cu, 0x101111D0u, 0x3CD82E84u, 0x2760C448u, 0x192EF0ABu, 0x02961A67u,
    0x2E5F2533u, 0x35E7CFFFu, 0x18DF6229u, 0x036788E5u, 0x2FAEB7B1u, 0x34165D7Du,
    0x0A58699Eu, 0x11E08352u, 0x3D29BC06u, 0x269156CAu, 0x3DD17547u, 0x26699F8Bu,
    0x0AA0A0DFu, 0x11184A13u, 0x2F567EF0u, 0x34EE943Cu, 0x1827AB68u, 0x039F41A4u,
    0x1F192821u, 0x04A1C2EDu, 0x2868FDB9u, 0x33D01775u, 0x0D9E2396u, 0x1626C95Au,
    0x3AEFF60Eu, 0x21571CC2u, 0x3A173F4Fu, 0x21AFD583u, 0x0D66EAD7u, 0x16DE001Bu,
    0x289034F8u, 0x3328DE34u, 0x1FE1E160u, 0x04590BACu, 0x2961A67Au, 0x32D94CB6u,
    0x1E1073E2u, 0x05A8992Eu, 0x3BE6ADCDu, 0x205E4701u, 0x0C977855u, 0x172F9299u,
    0x0C6FB114u, 0x17D75BD8u, 0x3B1E648Cu, 0x20A68E40u, 0x1EE8BAA3u, 0x0550506Fu,
    0x29996F3Bu, 0x322185F7u, 0x0F8C9410u, 0x14347EDCu, 0x38FD4188u, 0x2345AB44u,
    0x1D0B9FA7u, 0x06B3756Bu, 0x2A7A4A3Fu, 0x31C2A0F3u, 0x2A82837Eu, 0x313A69B2u,
    0x1DF356E6u, 0x064BBC2Au, 0x380588C9u, 0x23BD6205u, 0x0F745D51u, 0x14CCB79Du,
    0x39F41A4Bu, 0x224CF087u, 0x0E85CFD3u, 0x153D251Fu, 0x2B7311FCu, 0x30CBFB30u,
    0x1C02C464u, 0x07BA2EA8u, 0x1CFA0D25u, 0x0742E7E9u, 0x2B8BD8BDu, 0x30333271u,
    0x0E7D0692u, 0x15C5EC5Eu, 0x390CD30Au, 0x22B439C6u,
};
inline uint32_t crcEpochTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoder {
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

// TokenDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderLocal {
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

// ShardLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayoutEx(ItemShardLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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

// PacketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoder {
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

// BoneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoder {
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
