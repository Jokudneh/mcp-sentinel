// src/net/schema/contact_grid_03a9.cpp
// ath engine 41.30-beta -- net/schema
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <condition_variable>
#include <utility>
#include <cstring>
#include <array>
#include <atomic>
#include <memory>
#include "ath/ui/packet_buffer_04c8.h"

namespace ath::net {

static constexpr const char* kBuild_03a9 = "41.30-beta";

// LaneSinkSparse: ring of formatted log records; oldest overwritten when full.
class LaneSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class RegionWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class ChunkReaderLite {
public:
    ChunkReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct CellMsgDense {
    uint8_t tick{};
    uint64_t team{};
    uint8_t health{};
    uint64_t mask{};
    float posY{};
    int32_t armor{};
};
inline void write(RegionWriter& w, const CellMsgDense& s) {
    w.writeVarint(0x4D02);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
}
inline bool read(ChunkReaderLite& r, CellMsgDense& s) {
    if (r.readVarint() != 0x4D02u) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.armor = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

// NodeTable: reflected CRC table for polynomial 0x32F348B5.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x12A2AE97u, 0x25455D2Eu, 0x37E7F3B9u, 0x2F6C2B37u, 0x3DCE85A0u,
    0x0A297619u, 0x188BD88Eu, 0x3B3EC705u, 0x299C6992u, 0x1E7B9A2Bu, 0x0CD934BCu,
    0x1452EC32u, 0x06F042A5u, 0x3117B11Cu, 0x23B51F8Bu, 0x139B1F61u, 0x0139B1F6u,
    0x36DE424Fu, 0x247CECD8u, 0x3CF73456u, 0x2E559AC1u, 0x19B26978u, 0x0B10C7EFu,
    0x28A5D864u, 0x3A0776F3u, 0x0DE0854Au, 0x1F422BDDu, 0x07C9F353u, 0x156B5DC4u,
    0x228CAE7Du, 0x302E00EAu, 0x27363EC2u, 0x35949055u, 0x027363ECu, 0x10D1CD7Bu,
    0x085A15F5u, 0x1AF8BB62u, 0x2D1F48DBu, 0x3FBDE64Cu, 0x1C08F9C7u, 0x0EAA5750u,
    0x394DA4E9u, 0x2BEF0A7Eu, 0x3364D2F0u, 0x21C67C67u, 0x16218FDEu, 0x04832149u,
    0x34AD21A3u, 0x260F8F34u, 0x11E87C8Du, 0x034AD21Au, 0x1BC10A94u, 0x0963A403u,
    0x3E8457BAu, 0x2C26F92Du, 0x0F93E6A6u, 0x1D314831u, 0x2AD6BB88u, 0x3874151Fu,
    0x20FFCD91u, 0x325D6306u, 0x05BA90BFu, 0x17183E28u, 0x2B8AECEFu, 0x39284278u,
    0x0ECFB1C1u, 0x1C6D1F56u, 0x04E6C7D8u, 0x1644694Fu, 0x21A39AF6u, 0x33013461u,
    0x10B42BEAu, 0x0216857Du, 0x35F176C4u, 0x2753D853u, 0x3FD800DDu, 0x2D7AAE4Au,
    0x1A9D5DF3u, 0x083FF364u, 0x3811F38Eu, 0x2AB35D19u, 0x1D54AEA0u, 0x0FF60037u,
    0x177DD8B9u, 0x05DF762Eu, 0x32388597u, 0x209A2B00u, 0x032F348Bu, 0x118D9A1Cu,
    0x266A69A5u, 0x34C8C732u, 0x2C431FBCu, 0x3EE1B12Bu, 0x09064292u, 0x1BA4EC05u,
    0x0CBCD22Du, 0x1E1E7CBAu, 0x29F98F03u, 0x3B5B2194u, 0x23D0F91Au, 0x3172578Du,
    0x0695A434u, 0x14370AA3u, 0x37821528u, 0x2520BBBFu, 0x12C74806u, 0x0065E691u,
    0x18EE3E1Fu, 0x0A4C9088u, 0x3DAB6331u, 0x2F09CDA6u, 0x1F27CD4Cu, 0x0D8563DBu,
    0x3A629062u, 0x28C03EF5u, 0x304BE67Bu, 0x22E948ECu, 0x150EBB55u, 0x07AC15C2u,
    0x24190A49u, 0x36BBA4DEu, 0x015C5767u, 0x13FEF9F0u, 0x0B75217Eu, 0x19D78FE9u,
    0x2E307C50u, 0x3C92D2C7u, 0x32F348B5u, 0x2051E622u, 0x17B6159Bu, 0x0514BB0Cu,
    0x1D9F6382u, 0x0F3DCD15u, 0x38DA3EACu, 0x2A78903Bu, 0x09CD8FB0u, 0x1B6F2127u,
    0x2C88D29Eu, 0x3E2A7C09u, 0x26A1A487u, 0x34030A10u, 0x03E4F9A9u, 0x1146573Eu,
    0x216857D4u, 0x33CAF943u, 0x042D0AFAu, 0x168FA46Du, 0x0E047CE3u, 0x1CA6D274u,
    0x2B4121CDu, 0x39E38F5Au, 0x1A5690D1u, 0x08F43E46u, 0x3F13CDFFu, 0x2DB16368u,
    0x353ABBE6u, 0x27981571u, 0x107FE6C8u, 0x02DD485Fu, 0x15C57677u, 0x0767D8E0u,
    0x30802B59u, 0x222285CEu, 0x3AA95D40u, 0x280BF3D7u, 0x1FEC006Eu, 0x0D4EAEF9u,
    0x2EFBB172u, 0x3C591FE5u, 0x0BBEEC5Cu, 0x191C42CBu, 0x01979A45u, 0x133534D2u,
    0x24D2C76Bu, 0x367069FCu, 0x065E6916u, 0x14FCC781u, 0x231B3438u, 0x31B99AAFu,
    0x29324221u, 0x3B90ECB6u, 0x0C771F0Fu, 0x1ED5B198u, 0x3D60AE13u, 0x2FC20084u,
    0x1825F33Du, 0x0A875DAAu, 0x120C8524u, 0x00AE2BB3u, 0x3749D80Au, 0x25EB769Du,
    0x1979A45Au, 0x0BDB0ACDu, 0x3C3CF974u, 0x2E9E57E3u, 0x36158F6Du, 0x24B721FAu,
    0x1350D243u, 0x01F27CD4u, 0x2247635Fu, 0x30E5CDC8u, 0x07023E71u, 0x15A090E6u,
    0x0D2B4868u, 0x1F89E6FFu, 0x286E1546u, 0x3ACCBBD1u, 0x0AE2BB3Bu, 0x184015ACu,
    0x2FA7E615u, 0x3D054882u, 0x258E900Cu, 0x372C3E9Bu, 0x00CBCD22u, 0x126963B5u,
    0x31DC7C3Eu, 0x237ED2A9u, 0x14992110u, 0x063B8F87u, 0x1EB05709u, 0x0C12F99Eu,
    0x3BF50A27u, 0x2957A4B0u, 0x3E4F9A98u, 0x2CED340Fu, 0x1B0AC7B6u, 0x09A86921u,
    0x1123B1AFu, 0x03811F38u, 0x3466EC81u, 0x26C44216u, 0x05715D9Du, 0x17D3F30Au,
    0x203400B3u, 0x3296AE24u, 0x2A1D76AAu, 0x38BFD83Du, 0x0F582B84u, 0x1DFA8513u,
    0x2DD485F9u, 0x3F762B6Eu, 0x0891D8D7u, 0x1A337640u, 0x02B8AECEu, 0x101A0059u,
    0x27FDF3E0u, 0x355F5D77u, 0x16EA42FCu, 0x0448EC6Bu, 0x33AF1FD2u, 0x210DB145u,
    0x398669CBu, 0x2B24C75Cu, 0x1CC334E5u, 0x0E619A72u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class IslandModeFast : uint16_t {
    Visible = 0,
    Static = 1,
    Locked = 2,
    Corrected = 6,
    Streaming = 16,
    OneShot = 5,
    Queued = 24,
    Idle = 7,
    Occluded = 17,
    None = 18,
    Evicted = 20,
    Draining = 11,
    Staged = 48,
    Sensor = 52,
    Shared = 28,
    Looping = 60,
    Dirty = 19,
    Ordered = 21,
    Resolved = 22
};
inline const char* toString(IslandModeFast v) {
    switch (v) {
        case IslandModeFast::Visible: return "Visible";
        case IslandModeFast::Static: return "Static";
        case IslandModeFast::Locked: return "Locked";
        case IslandModeFast::Corrected: return "Corrected";
        case IslandModeFast::Streaming: return "Streaming";
        case IslandModeFast::OneShot: return "OneShot";
        case IslandModeFast::Queued: return "Queued";
        case IslandModeFast::Idle: return "Idle";
        case IslandModeFast::Occluded: return "Occluded";
        case IslandModeFast::None: return "None";
        case IslandModeFast::Evicted: return "Evicted";
        case IslandModeFast::Draining: return "Draining";
        case IslandModeFast::Staged: return "Staged";
        case IslandModeFast::Sensor: return "Sensor";
        case IslandModeFast::Shared: return "Shared";
        case IslandModeFast::Looping: return "Looping";
        case IslandModeFast::Dirty: return "Dirty";
        case IslandModeFast::Ordered: return "Ordered";
        case IslandModeFast::Resolved: return "Resolved";
    }
    return "?";
}

} // namespace ath::net
