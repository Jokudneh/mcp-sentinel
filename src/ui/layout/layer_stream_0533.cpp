// src/ui/layout/layer_stream_0533.cpp
// ath engine 41.30-beta -- ui/layout
#include <string>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <vector>
#include <array>

namespace ath::ui {

static constexpr const char* kBuild_0533 = "41.30-beta";

// VoiceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct VoiceDecoder {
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
        if (cp < 0x80) return size * 0.5f;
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

// PixelDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderLocal {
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
        if (cp < 0x80) return size * 0.5f;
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderStable {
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

// EntryDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoder {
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

enum class HandleModeMt : uint16_t {
    Reliable = 0,
    Unique = 2,
    Active = 8,
    Authoritative = 3,
    Staged = 4,
    Kinematic = 5,
    Looping = 6,
    Visible = 28,
    Dirty = 9,
    Culled = 10,
    Awake = 11,
    Faded = 44
};
inline const char* toString(HandleModeMt v) {
    switch (v) {
        case HandleModeMt::Reliable: return "Reliable";
        case HandleModeMt::Unique: return "Unique";
        case HandleModeMt::Active: return "Active";
        case HandleModeMt::Authoritative: return "Authoritative";
        case HandleModeMt::Staged: return "Staged";
        case HandleModeMt::Kinematic: return "Kinematic";
        case HandleModeMt::Looping: return "Looping";
        case HandleModeMt::Visible: return "Visible";
        case HandleModeMt::Dirty: return "Dirty";
        case HandleModeMt::Culled: return "Culled";
        case HandleModeMt::Awake: return "Awake";
        case HandleModeMt::Faded: return "Faded";
    }
    return "?";
}

// VoiceTableShared: reflected CRC table for polynomial 0x59EAF0DF.
static const uint32_t kVoiceTableShared[256] = {
    0x00000000u, 0x2D21064Du, 0x5A420C9Au, 0x77630AD7u, 0x0751F88Bu, 0x2A70FEC6u,
    0x5D13F411u, 0x7032F25Cu, 0x0EA3F116u, 0x2382F75Bu, 0x54E1FD8Cu, 0x79C0FBC1u,
    0x09F2099Du, 0x24D30FD0u, 0x53B00507u, 0x7E91034Au, 0x1D47E22Cu, 0x3066E461u,
    0x4705EEB6u, 0x6A24E8FBu, 0x1A161AA7u, 0x37371CEAu, 0x4054163Du, 0x6D751070u,
    0x13E4133Au, 0x3EC51577u, 0x49A61FA0u, 0x648719EDu, 0x14B5EBB1u, 0x3994EDFCu,
    0x4EF7E72Bu, 0x63D6E166u, 0x3A8FC458u, 0x17AEC215u, 0x60CDC8C2u, 0x4DECCE8Fu,
    0x3DDE3CD3u, 0x10FF3A9Eu, 0x679C3049u, 0x4ABD3604u, 0x342C354Eu, 0x190D3303u,
    0x6E6E39D4u, 0x434F3F99u, 0x337DCDC5u, 0x1E5CCB88u, 0x693FC15Fu, 0x441EC712u,
    0x27C82674u, 0x0AE92039u, 0x7D8A2AEEu, 0x50AB2CA3u, 0x2099DEFFu, 0x0DB8D8B2u,
    0x7ADBD265u, 0x57FAD428u, 0x296BD762u, 0x044AD12Fu, 0x7329DBF8u, 0x5E08DDB5u,
    0x2E3A2FE9u, 0x031B29A4u, 0x74782373u, 0x5959253Eu, 0x751F88B0u, 0x583E8EFDu,
    0x2F5D842Au, 0x027C8267u, 0x724E703Bu, 0x5F6F7676u, 0x280C7CA1u, 0x052D7AECu,
    0x7BBC79A6u, 0x569D7FEBu, 0x21FE753Cu, 0x0CDF7371u, 0x7CED812Du, 0x51CC8760u,
    0x26AF8DB7u, 0x0B8E8BFAu, 0x68586A9Cu, 0x45796CD1u, 0x321A6606u, 0x1F3B604Bu,
    0x6F099217u, 0x4228945Au, 0x354B9E8Du, 0x186A98C0u, 0x66FB9B8Au, 0x4BDA9DC7u,
    0x3CB99710u, 0x1198915Du, 0x61AA6301u, 0x4C8B654Cu, 0x3BE86F9Bu, 0x16C969D6u,
    0x4F904CE8u, 0x62B14AA5u, 0x15D24072u, 0x38F3463Fu, 0x48C1B463u, 0x65E0B22Eu,
    0x1283B8F9u, 0x3FA2BEB4u, 0x4133BDFEu, 0x6C12BBB3u, 0x1B71B164u, 0x3650B729u,
    0x46624575u, 0x6B434338u, 0x1C2049EFu, 0x31014FA2u, 0x52D7AEC4u, 0x7FF6A889u,
    0x0895A25Eu, 0x25B4A413u, 0x5586564Fu, 0x78A75002u, 0x0FC45AD5u, 0x22E55C98u,
    0x5C745FD2u, 0x7155599Fu, 0x06365348u, 0x2B175505u, 0x5B25A759u, 0x7604A114u,
    0x0167ABC3u, 0x2C46AD8Eu, 0x59EAF0DFu, 0x74CBF692u, 0x03A8FC45u, 0x2E89FA08u,
    0x5EBB0854u, 0x739A0E19u, 0x04F904CEu, 0x29D80283u, 0x574901C9u, 0x7A680784u,
    0x0D0B0D53u, 0x202A0B1Eu, 0x5018F942u, 0x7D39FF0Fu, 0x0A5AF5D8u, 0x277BF395u,
    0x44AD12F3u, 0x698C14BEu, 0x1EEF1E69u, 0x33CE1824u, 0x43FCEA78u, 0x6EDDEC35u,
    0x19BEE6E2u, 0x349FE0AFu, 0x4A0EE3E5u, 0x672FE5A8u, 0x104CEF7Fu, 0x3D6DE932u,
    0x4D5F1B6Eu, 0x607E1D23u, 0x171D17F4u, 0x3A3C11B9u, 0x63653487u, 0x4E4432CAu,
    0x3927381Du, 0x14063E50u, 0x6434CC0Cu, 0x4915CA41u, 0x3E76C096u, 0x1357C6DBu,
    0x6DC6C591u, 0x40E7C3DCu, 0x3784C90Bu, 0x1AA5CF46u, 0x6A973D1Au, 0x47B63B57u,
    0x30D53180u, 0x1DF437CDu, 0x7E22D6ABu, 0x5303D0E6u, 0x2460DA31u, 0x0941DC7Cu,
    0x79732E20u, 0x5452286Du, 0x233122BAu, 0x0E1024F7u, 0x708127BDu, 0x5DA021F0u,
    0x2AC32B27u, 0x07E22D6Au, 0x77D0DF36u, 0x5AF1D97Bu, 0x2D92D3ACu, 0x00B3D5E1u,
    0x2CF5786Fu, 0x01D47E22u, 0x76B774F5u, 0x5B9672B8u, 0x2BA480E4u, 0x068586A9u,
    0x71E68C7Eu, 0x5CC78A33u, 0x22568979u, 0x0F778F34u, 0x781485E3u, 0x553583AEu,
    0x250771F2u, 0x082677BFu, 0x7F457D68u, 0x52647B25u, 0x31B29A43u, 0x1C939C0Eu,
    0x6BF096D9u, 0x46D19094u, 0x36E362C8u, 0x1BC26485u, 0x6CA16E52u, 0x4180681Fu,
    0x3F116B55u, 0x12306D18u, 0x655367CFu, 0x48726182u, 0x384093DEu, 0x15619593u,
    0x62029F44u, 0x4F239909u, 0x167ABC37u, 0x3B5BBA7Au, 0x4C38B0ADu, 0x6119B6E0u,
    0x112B44BCu, 0x3C0A42F1u, 0x4B694826u, 0x66484E6Bu, 0x18D94D21u, 0x35F84B6Cu,
    0x429B41BBu, 0x6FBA47F6u, 0x1F88B5AAu, 0x32A9B3E7u, 0x45CAB930u, 0x68EBBF7Du,
    0x0B3D5E1Bu, 0x261C5856u, 0x517F5281u, 0x7C5E54CCu, 0x0C6CA690u, 0x214DA0DDu,
    0x562EAA0Au, 0x7B0FAC47u, 0x059EAF0Du, 0x28BFA940u, 0x5FDCA397u, 0x72FDA5DAu,
    0x02CF5786u, 0x2FEE51CBu, 0x588D5B1Cu, 0x75AC5D51u,
};
inline uint32_t crcVoiceTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

enum class LaneKind : uint16_t {
    Resident = 0,
    Sequenced = 1,
    Dirty = 2,
    Ready = 3,
    Unique = 16,
    Locked = 10,
    Late = 24,
    Sleeping = 7,
    Ducked = 8,
    Lost = 9,
    Pending = 11,
    Static = 12,
    Streaming = 13,
    Faded = 26,
    Interpolated = 14,
    Stalled = 30,
    Acked = 64,
    Closed = 17,
    Queued = 18,
    Active = 38,
    None = 40,
    Ordered = 84,
    Trigger = 44,
    OneShot = 46,
    Visible = 25,
    Corrected = 27,
    Sensor = 28,
    Duplicate = 29,
    Retired = 31,
    Culled = 32,
    Idle = 33,
    Predicted = 124,
    Looping = 65
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Resident: return "Resident";
        case LaneKind::Sequenced: return "Sequenced";
        case LaneKind::Dirty: return "Dirty";
        case LaneKind::Ready: return "Ready";
        case LaneKind::Unique: return "Unique";
        case LaneKind::Locked: return "Locked";
        case LaneKind::Late: return "Late";
        case LaneKind::Sleeping: return "Sleeping";
        case LaneKind::Ducked: return "Ducked";
        case LaneKind::Lost: return "Lost";
        case LaneKind::Pending: return "Pending";
        case LaneKind::Static: return "Static";
        case LaneKind::Streaming: return "Streaming";
        case LaneKind::Faded: return "Faded";
        case LaneKind::Interpolated: return "Interpolated";
        case LaneKind::Stalled: return "Stalled";
        case LaneKind::Acked: return "Acked";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Queued: return "Queued";
        case LaneKind::Active: return "Active";
        case LaneKind::None: return "None";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Trigger: return "Trigger";
        case LaneKind::OneShot: return "OneShot";
        case LaneKind::Visible: return "Visible";
        case LaneKind::Corrected: return "Corrected";
        case LaneKind::Sensor: return "Sensor";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Retired: return "Retired";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Idle: return "Idle";
        case LaneKind::Predicted: return "Predicted";
        case LaneKind::Looping: return "Looping";
    }
    return "?";
}

// ChunkLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutShared(ItemChunkLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerTable: reflected CRC table for polynomial 0xCCF9AF81.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x88266434u, 0x89BF976Bu, 0x0199F35Fu, 0x8A8C71D5u, 0x02AA15E1u,
    0x0333E6BEu, 0x8B15828Au, 0x8CEBBCA9u, 0x04CDD89Du, 0x05542BC2u, 0x8D724FF6u,
    0x0667CD7Cu, 0x8E41A948u, 0x8FD85A17u, 0x07FE3E23u, 0x80242651u, 0x08024265u,
    0x099BB13Au, 0x81BDD50Eu, 0x0AA85784u, 0x828E33B0u, 0x8317C0EFu, 0x0B31A4DBu,
    0x0CCF9AF8u, 0x84E9FECCu, 0x85700D93u, 0x0D5669A7u, 0x8643EB2Du, 0x0E658F19u,
    0x0FFC7C46u, 0x87DA1872u, 0x99BB13A1u, 0x119D7795u, 0x100484CAu, 0x9822E0FEu,
    0x13376274u, 0x9B110640u, 0x9A88F51Fu, 0x12AE912Bu, 0x1550AF08u, 0x9D76CB3Cu,
    0x9CEF3863u, 0x14C95C57u, 0x9FDCDEDDu, 0x17FABAE9u, 0x166349B6u, 0x9E452D82u,
    0x199F35F0u, 0x91B951C4u, 0x9020A29Bu, 0x1806C6AFu, 0x93134425u, 0x1B352011u,
    0x1AACD34Eu, 0x928AB77Au, 0x95748959u, 0x1D52ED6Du, 0x1CCB1E32u, 0x94ED7A06u,
    0x1FF8F88Cu, 0x97DE9CB8u, 0x96476FE7u, 0x1E610BD3u, 0xAA857841u, 0x22A31C75u,
    0x233AEF2Au, 0xAB1C8B1Eu, 0x20090994u, 0xA82F6DA0u, 0xA9B69EFFu, 0x2190FACBu,
    0x266EC4E8u, 0xAE48A0DCu, 0xAFD15383u, 0x27F737B7u, 0xACE2B53Du, 0x24C4D109u,
    0x255D2256u, 0xAD7B4662u, 0x2AA15E10u, 0xA2873A24u, 0xA31EC97Bu, 0x2B38AD4Fu,
    0xA02D2FC5u, 0x280B4BF1u, 0x2992B8AEu, 0xA1B4DC9Au, 0xA64AE2B9u, 0x2E6C868Du,
    0x2FF575D2u, 0xA7D311E6u, 0x2CC6936Cu, 0xA4E0F758u, 0xA5790407u, 0x2D5F6033u,
    0x333E6BE0u, 0xBB180FD4u, 0xBA81FC8Bu, 0x32A798BFu, 0xB9B21A35u, 0x31947E01u,
    0x300D8D5Eu, 0xB82BE96Au, 0xBFD5D749u, 0x37F3B37Du, 0x366A4022u, 0xBE4C2416u,
    0x3559A69Cu, 0xBD7FC2A8u, 0xBCE631F7u, 0x34C055C3u, 0xB31A4DB1u, 0x3B3C2985u,
    0x3AA5DADAu, 0xB283BEEEu, 0x39963C64u, 0xB1B05850u, 0xB029AB0Fu, 0x380FCF3Bu,
    0x3FF1F118u, 0xB7D7952Cu, 0xB64E6673u, 0x3E680247u, 0xB57D80CDu, 0x3D5BE4F9u,
    0x3CC217A6u, 0xB4E47392u, 0xCCF9AF81u, 0x44DFCBB5u, 0x454638EAu, 0xCD605CDEu,
    0x4675DE54u, 0xCE53BA60u, 0xCFCA493Fu, 0x47EC2D0Bu, 0x40121328u, 0xC834771Cu,
    0xC9AD8443u, 0x418BE077u, 0xCA9E62FDu, 0x42B806C9u, 0x4321F596u, 0xCB0791A2u,
    0x4CDD89D0u, 0xC4FBEDE4u, 0xC5621EBBu, 0x4D447A8Fu, 0xC651F805u, 0x4E779C31u,
    0x4FEE6F6Eu, 0xC7C80B5Au, 0xC0363579u, 0x4810514Du, 0x4989A212u, 0xC1AFC626u,
    0x4ABA44ACu, 0xC29C2098u, 0xC305D3C7u, 0x4B23B7F3u, 0x5542BC20u, 0xDD64D814u,
    0xDCFD2B4Bu, 0x54DB4F7Fu, 0xDFCECDF5u, 0x57E8A9C1u, 0x56715A9Eu, 0xDE573EAAu,
    0xD9A90089u, 0x518F64BDu, 0x501697E2u, 0xD830F3D6u, 0x5325715Cu, 0xDB031568u,
    0xDA9AE637u, 0x52BC8203u, 0xD5669A71u, 0x5D40FE45u, 0x5CD90D1Au, 0xD4FF692Eu,
    0x5FEAEBA4u, 0xD7CC8F90u, 0xD6557CCFu, 0x5E7318FBu, 0x598D26D8u, 0xD1AB42ECu,
    0xD032B1B3u, 0x5814D587u, 0xD301570Du, 0x5B273339u, 0x5ABEC066u, 0xD298A452u,
    0x667CD7C0u, 0xEE5AB3F4u, 0xEFC340ABu, 0x67E5249Fu, 0xECF0A615u, 0x64D6C221u,
    0x654F317Eu, 0xED69554Au, 0xEA976B69u, 0x62B10F5Du, 0x6328FC02u, 0xEB0E9836u,
    0x601B1ABCu, 0xE83D7E88u, 0xE9A48DD7u, 0x6182E9E3u, 0xE658F191u, 0x6E7E95A5u,
    0x6FE766FAu, 0xE7C102CEu, 0x6CD48044u, 0xE4F2E470u, 0xE56B172Fu, 0x6D4D731Bu,
    0x6AB34D38u, 0xE295290Cu, 0xE30CDA53u, 0x6B2ABE67u, 0xE03F3CEDu, 0x681958D9u,
    0x6980AB86u, 0xE1A6CFB2u, 0xFFC7C461u, 0x77E1A055u, 0x7678530Au, 0xFE5E373Eu,
    0x754BB5B4u, 0xFD6DD180u, 0xFCF422DFu, 0x74D246EBu, 0x732C78C8u, 0xFB0A1CFCu,
    0xFA93EFA3u, 0x72B58B97u, 0xF9A0091Du, 0x71866D29u, 0x701F9E76u, 0xF839FA42u,
    0x7FE3E230u, 0xF7C58604u, 0xF65C755Bu, 0x7E7A116Fu, 0xF56F93E5u, 0x7D49F7D1u,
    0x7CD0048Eu, 0xF4F660BAu, 0xF3085E99u, 0x7B2E3AADu, 0x7AB7C9F2u, 0xF291ADC6u,
    0x79842F4Cu, 0xF1A24B78u, 0xF03BB827u, 0x781DDC13u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
