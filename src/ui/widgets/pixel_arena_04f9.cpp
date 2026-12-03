// src/ui/widgets/pixel_arena_04f9.cpp
// ath engine 41.30-beta -- ui/widgets
#include <condition_variable>
#include <cmath>
#include <mutex>
#include <utility>
#include <cstdint>
#include <cstring>
#include "ath/audio/probe_set_0db3.h"

namespace ath::ui {

static constexpr const char* kBuild_04f9 = "41.30-beta";

// LaneDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderLinear {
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

// PixelLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutSparse(ItemPixelLayoutSparse* items, size_t n, float avail, float gap = 4.0f) {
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

inline uint32_t hashSpanMixLinear(const void* data, size_t n, uint32_t seed = 0x2FCCD00Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA5258941u; k = (k << 16) | (k >> 16); k *= 0x11EC9809u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x30492266u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA5258941u; t = (t << 16) | (t >> 16); t *= 0x11EC9809u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSinkLinear: ring of formatted log records; oldest overwritten when full.
class InputSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceTable: reflected CRC table for polynomial 0xF09529C1.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x50D3FE8Eu, 0xA1A7FD1Cu, 0xF1740392u, 0xA265A9BBu, 0xF2B65735u,
    0x03C254A7u, 0x5311AA29u, 0xA5E100F5u, 0xF532FE7Bu, 0x0446FDE9u, 0x54950367u,
    0x0784A94Eu, 0x575757C0u, 0xA6235452u, 0xF6F0AADCu, 0xAAE85269u, 0xFA3BACE7u,
    0x0B4FAF75u, 0x5B9C51FBu, 0x088DFBD2u, 0x585E055Cu, 0xA92A06CEu, 0xF9F9F840u,
    0x0F09529Cu, 0x5FDAAC12u, 0xAEAEAF80u, 0xFE7D510Eu, 0xAD6CFB27u, 0xFDBF05A9u,
    0x0CCB063Bu, 0x5C18F8B5u, 0xB4FAF751u, 0xE42909DFu, 0x155D0A4Du, 0x458EF4C3u,
    0x169F5EEAu, 0x464CA064u, 0xB738A3F6u, 0xE7EB5D78u, 0x111BF7A4u, 0x41C8092Au,
    0xB0BC0AB8u, 0xE06FF436u, 0xB37E5E1Fu, 0xE3ADA091u, 0x12D9A303u, 0x420A5D8Du,
    0x1E12A538u, 0x4EC15BB6u, 0xBFB55824u, 0xEF66A6AAu, 0xBC770C83u, 0xECA4F20Du,
    0x1DD0F19Fu, 0x4D030F11u, 0xBBF3A5CDu, 0xEB205B43u, 0x1A5458D1u, 0x4A87A65Fu,
    0x19960C76u, 0x4945F2F8u, 0xB831F16Au, 0xE8E20FE4u, 0x88DFBD21u, 0xD80C43AFu,
    0x2978403Du, 0x79ABBEB3u, 0x2ABA149Au, 0x7A69EA14u, 0x8B1DE986u, 0xDBCE1708u,
    0x2D3EBDD4u, 0x7DED435Au, 0x8C9940C8u, 0xDC4ABE46u, 0x8F5B146Fu, 0xDF88EAE1u,
    0x2EFCE973u, 0x7E2F17FDu, 0x2237EF48u, 0x72E411C6u, 0x83901254u, 0xD343ECDAu,
    0x805246F3u, 0xD081B87Du, 0x21F5BBEFu, 0x71264561u, 0x87D6EFBDu, 0xD7051133u,
    0x267112A1u, 0x76A2EC2Fu, 0x25B34606u, 0x7560B888u, 0x8414BB1Au, 0xD4C74594u,
    0x3C254A70u, 0x6CF6B4FEu, 0x9D82B76Cu, 0xCD5149E2u, 0x9E40E3CBu, 0xCE931D45u,
    0x3FE71ED7u, 0x6F34E059u, 0x99C44A85u, 0xC917B40Bu, 0x3863B799u, 0x68B04917u,
    0x3BA1E33Eu, 0x6B721DB0u, 0x9A061E22u, 0xCAD5E0ACu, 0x96CD1819u, 0xC61EE697u,
    0x376AE505u, 0x67B91B8Bu, 0x34A8B1A2u, 0x647B4F2Cu, 0x950F4CBEu, 0xC5DCB230u,
    0x332C18ECu, 0x63FFE662u, 0x928BE5F0u, 0xC2581B7Eu, 0x9149B157u, 0xC19A4FD9u,
    0x30EE4C4Bu, 0x603DB2C5u, 0xF09529C1u, 0xA046D74Fu, 0x5132D4DDu, 0x01E12A53u,
    0x52F0807Au, 0x02237EF4u, 0xF3577D66u, 0xA38483E8u, 0x55742934u, 0x05A7D7BAu,
    0xF4D3D428u, 0xA4002AA6u, 0xF711808Fu, 0xA7C27E01u, 0x56B67D93u, 0x0665831Du,
    0x5A7D7BA8u, 0x0AAE8526u, 0xFBDA86B4u, 0xAB09783Au, 0xF818D213u, 0xA8CB2C9Du,
    0x59BF2F0Fu, 0x096CD181u, 0xFF9C7B5Du, 0xAF4F85D3u, 0x5E3B8641u, 0x0EE878CFu,
    0x5DF9D2E6u, 0x0D2A2C68u, 0xFC5E2FFAu, 0xAC8DD174u, 0x446FDE90u, 0x14BC201Eu,
    0xE5C8238Cu, 0xB51BDD02u, 0xE60A772Bu, 0xB6D989A5u, 0x47AD8A37u, 0x177E74B9u,
    0xE18EDE65u, 0xB15D20EBu, 0x40292379u, 0x10FADDF7u, 0x43EB77DEu, 0x13388950u,
    0xE24C8AC2u, 0xB29F744Cu, 0xEE878CF9u, 0xBE547277u, 0x4F2071E5u, 0x1FF38F6Bu,
    0x4CE22542u, 0x1C31DBCCu, 0xED45D85Eu, 0xBD9626D0u, 0x4B668C0Cu, 0x1BB57282u,
    0xEAC17110u, 0xBA128F9Eu, 0xE90325B7u, 0xB9D0DB39u, 0x48A4D8ABu, 0x18772625u,
    0x784A94E0u, 0x28996A6Eu, 0xD9ED69FCu, 0x893E9772u, 0xDA2F3D5Bu, 0x8AFCC3D5u,
    0x7B88C047u, 0x2B5B3EC9u, 0xDDAB9415u, 0x8D786A9Bu, 0x7C0C6909u, 0x2CDF9787u,
    0x7FCE3DAEu, 0x2F1DC320u, 0xDE69C0B2u, 0x8EBA3E3Cu, 0xD2A2C689u, 0x82713807u,
    0x73053B95u, 0x23D6C51Bu, 0x70C76F32u, 0x201491BCu, 0xD160922Eu, 0x81B36CA0u,
    0x7743C67Cu, 0x279038F2u, 0xD6E43B60u, 0x8637C5EEu, 0xD5266FC7u, 0x85F59149u,
    0x748192DBu, 0x24526C55u, 0xCCB063B1u, 0x9C639D3Fu, 0x6D179EADu, 0x3DC46023u,
    0x6ED5CA0Au, 0x3E063484u, 0xCF723716u, 0x9FA1C998u, 0x69516344u, 0x39829DCAu,
    0xC8F69E58u, 0x982560D6u, 0xCB34CAFFu, 0x9BE73471u, 0x6A9337E3u, 0x3A40C96Du,
    0x665831D8u, 0x368BCF56u, 0xC7FFCCC4u, 0x972C324Au, 0xC43D9863u, 0x94EE66EDu,
    0x659A657Fu, 0x35499BF1u, 0xC3B9312Du, 0x936ACFA3u, 0x621ECC31u, 0x32CD32BFu,
    0x61DC9896u, 0x310F6618u, 0xC07B658Au, 0x90A89B04u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SlotState : uint16_t {
    Open = 0,
    Ducked = 2,
    OneShot = 8,
    Reliable = 12,
    None = 4,
    Ordered = 5,
    Evicted = 13,
    Acked = 7,
    Authoritative = 32,
    Late = 36,
    Streaming = 10,
    Clean = 44,
    Idle = 14,
    Retired = 15,
    Dirty = 16,
    Stalled = 30,
    Closed = 17,
    Looping = 68,
    Draining = 18,
    Awake = 19,
    Unique = 20,
    Visible = 21,
    Pending = 22,
    Active = 23,
    Kinematic = 24,
    Resident = 25
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Open: return "Open";
        case SlotState::Ducked: return "Ducked";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Reliable: return "Reliable";
        case SlotState::None: return "None";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Acked: return "Acked";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Late: return "Late";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Clean: return "Clean";
        case SlotState::Idle: return "Idle";
        case SlotState::Retired: return "Retired";
        case SlotState::Dirty: return "Dirty";
        case SlotState::Stalled: return "Stalled";
        case SlotState::Closed: return "Closed";
        case SlotState::Looping: return "Looping";
        case SlotState::Draining: return "Draining";
        case SlotState::Awake: return "Awake";
        case SlotState::Unique: return "Unique";
        case SlotState::Visible: return "Visible";
        case SlotState::Pending: return "Pending";
        case SlotState::Active: return "Active";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Resident: return "Resident";
    }
    return "?";
}

} // namespace ath::ui
