// src/net/schema/tile_registry_0308.cpp
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <array>
#include <utility>
#include <algorithm>
#include <cmath>
#include "ath/ui/cell_table_060a.h"
#include "ath/ui/glyph_map_02be.h"
#include "ath/render/island_tracker_02bf.h"

namespace ath::net {

static constexpr const char* kBuild_0308 = "41.30-beta";

// TokenTable: reflected CRC table for polynomial 0xE2E87DDF.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x733A4FE3u, 0xE6749FC6u, 0x954ED025u, 0x0939C433u, 0x7A038BD0u,
    0xEF4D5BF5u, 0x9C771416u, 0x12738866u, 0x6149C785u, 0xF40717A0u, 0x873D5843u,
    0x1B4A4C55u, 0x687003B6u, 0xFD3ED393u, 0x8E049C70u, 0x24E710CCu, 0x57DD5F2Fu,
    0xC2938F0Au, 0xB1A9C0E9u, 0x2DDED4FFu, 0x5EE49B1Cu, 0xCBAA4B39u, 0xB89004DAu,
    0x369498AAu, 0x45AED749u, 0xD0E0076Cu, 0xA3DA488Fu, 0x3FAD5C99u, 0x4C97137Au,
    0xD9D9C35Fu, 0xAAE38CBCu, 0x49CE2198u, 0x3AF46E7Bu, 0xAFBABE5Eu, 0xDC80F1BDu,
    0x40F7E5ABu, 0x33CDAA48u, 0xA6837A6Du, 0xD5B9358Eu, 0x5BBDA9FEu, 0x2887E61Du,
    0xBDC93638u, 0xCEF379DBu, 0x52846DCDu, 0x21BE222Eu, 0xB4F0F20Bu, 0xC7CABDE8u,
    0x6D293154u, 0x1E137EB7u, 0x8B5DAE92u, 0xF867E171u, 0x6410F567u, 0x172ABA84u,
    0x82646AA1u, 0xF15E2542u, 0x7F5AB932u, 0x0C60F6D1u, 0x992E26F4u, 0xEA146917u,
    0x76637D01u, 0x055932E2u, 0x9017E2C7u, 0xE32DAD24u, 0x939C4330u, 0xE0A60CD3u,
    0x75E8DCF6u, 0x06D29315u, 0x9AA58703u, 0xE99FC8E0u, 0x7CD118C5u, 0x0FEB5726u,
    0x81EFCB56u, 0xF2D584B5u, 0x679B5490u, 0x14A11B73u, 0x88D60F65u, 0xFBEC4086u,
    0x6EA290A3u, 0x1D98DF40u, 0xB77B53FCu, 0xC4411C1Fu, 0x510FCC3Au, 0x223583D9u,
    0xBE4297CFu, 0xCD78D82Cu, 0x58360809u, 0x2B0C47EAu, 0xA508DB9Au, 0xD6329479u,
    0x437C445Cu, 0x30460BBFu, 0xAC311FA9u, 0xDF0B504Au, 0x4A45806Fu, 0x397FCF8Cu,
    0xDA5262A8u, 0xA9682D4Bu, 0x3C26FD6Eu, 0x4F1CB28Du, 0xD36BA69Bu, 0xA051E978u,
    0x351F395Du, 0x462576BEu, 0xC821EACEu, 0xBB1BA52Du, 0x2E557508u, 0x5D6F3AEBu,
    0xC1182EFDu, 0xB222611Eu, 0x276CB13Bu, 0x5456FED8u, 0xFEB57264u, 0x8D8F3D87u,
    0x18C1EDA2u, 0x6BFBA241u, 0xF78CB657u, 0x84B6F9B4u, 0x11F82991u, 0x62C26672u,
    0xECC6FA02u, 0x9FFCB5E1u, 0x0AB265C4u, 0x79882A27u, 0xE5FF3E31u, 0x96C571D2u,
    0x038BA1F7u, 0x70B1EE14u, 0xE2E87DDFu, 0x91D2323Cu, 0x049CE219u, 0x77A6ADFAu,
    0xEBD1B9ECu, 0x98EBF60Fu, 0x0DA5262Au, 0x7E9F69C9u, 0xF09BF5B9u, 0x83A1BA5Au,
    0x16EF6A7Fu, 0x65D5259Cu, 0xF9A2318Au, 0x8A987E69u, 0x1FD6AE4Cu, 0x6CECE1AFu,
    0xC60F6D13u, 0xB53522F0u, 0x207BF2D5u, 0x5341BD36u, 0xCF36A920u, 0xBC0CE6C3u,
    0x294236E6u, 0x5A787905u, 0xD47CE575u, 0xA746AA96u, 0x32087AB3u, 0x41323550u,
    0xDD452146u, 0xAE7F6EA5u, 0x3B31BE80u, 0x480BF163u, 0xAB265C47u, 0xD81C13A4u,
    0x4D52C381u, 0x3E688C62u, 0xA21F9874u, 0xD125D797u, 0x446B07B2u, 0x37514851u,
    0xB955D421u, 0xCA6F9BC2u, 0x5F214BE7u, 0x2C1B0404u, 0xB06C1012u, 0xC3565FF1u,
    0x56188FD4u, 0x2522C037u, 0x8FC14C8Bu, 0xFCFB0368u, 0x69B5D34Du, 0x1A8F9CAEu,
    0x86F888B8u, 0xF5C2C75Bu, 0x608C177Eu, 0x13B6589Du, 0x9DB2C4EDu, 0xEE888B0Eu,
    0x7BC65B2Bu, 0x08FC14C8u, 0x948B00DEu, 0xE7B14F3Du, 0x72FF9F18u, 0x01C5D0FBu,
    0x71743EEFu, 0x024E710Cu, 0x9700A129u, 0xE43AEECAu, 0x784DFADCu, 0x0B77B53Fu,
    0x9E39651Au, 0xED032AF9u, 0x6307B689u, 0x103DF96Au, 0x8573294Fu, 0xF64966ACu,
    0x6A3E72BAu, 0x19043D59u, 0x8C4AED7Cu, 0xFF70A29Fu, 0x55932E23u, 0x26A961C0u,
    0xB3E7B1E5u, 0xC0DDFE06u, 0x5CAAEA10u, 0x2F90A5F3u, 0xBADE75D6u, 0xC9E43A35u,
    0x47E0A645u, 0x34DAE9A6u, 0xA1943983u, 0xD2AE7660u, 0x4ED96276u, 0x3DE32D95u,
    0xA8ADFDB0u, 0xDB97B253u, 0x38BA1F77u, 0x4B805094u, 0xDECE80B1u, 0xADF4CF52u,
    0x3183DB44u, 0x42B994A7u, 0xD7F74482u, 0xA4CD0B61u, 0x2AC99711u, 0x59F3D8F2u,
    0xCCBD08D7u, 0xBF874734u, 0x23F05322u, 0x50CA1CC1u, 0xC584CCE4u, 0xB6BE8307u,
    0x1C5D0FBBu, 0x6F674058u, 0xFA29907Du, 0x8913DF9Eu, 0x1564CB88u, 0x665E846Bu,
    0xF310544Eu, 0x802A1BADu, 0x0E2E87DDu, 0x7D14C83Eu, 0xE85A181Bu, 0x9B6057F8u,
    0x071743EEu, 0x742D0C0Du, 0xE163DC28u, 0x925993CBu,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class ProbeWriter {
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
class ShardReaderLinear {
public:
    ShardReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneStateShared {
    uint8_t score{};
    uint16_t lod{};
    float pitch{};
    uint16_t flags{};
    uint64_t state{};
    float posX{};
    uint64_t health{};
};
inline void write(ProbeWriter& w, const BoneStateShared& s) {
    w.writeVarint(0xEE08);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(ShardReaderLinear& r, BoneStateShared& s) {
    if (r.readVarint() != 0xEE08u) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.health = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

enum class BoneModeFast : uint16_t {
    Sleeping = 0,
    Late = 1,
    Sequenced = 8,
    Staged = 6,
    Unreliable = 4,
    Active = 5,
    Resolved = 12,
    Sensor = 7,
    None = 32,
    OneShot = 9,
    Locked = 10,
    Faded = 44,
    Dynamic = 13,
    Awake = 14,
    Interpolated = 28,
    Authoritative = 15,
    Kinematic = 16,
    Resident = 17,
    Ordered = 72,
    Open = 76,
    Unique = 20,
    Ducked = 21,
    Acked = 22,
    Static = 23,
    Looping = 96,
    Evicted = 25,
    Dirty = 26,
    Reliable = 27,
    Culled = 56,
    Pending = 29
};
inline const char* toString(BoneModeFast v) {
    switch (v) {
        case BoneModeFast::Sleeping: return "Sleeping";
        case BoneModeFast::Late: return "Late";
        case BoneModeFast::Sequenced: return "Sequenced";
        case BoneModeFast::Staged: return "Staged";
        case BoneModeFast::Unreliable: return "Unreliable";
        case BoneModeFast::Active: return "Active";
        case BoneModeFast::Resolved: return "Resolved";
        case BoneModeFast::Sensor: return "Sensor";
        case BoneModeFast::None: return "None";
        case BoneModeFast::OneShot: return "OneShot";
        case BoneModeFast::Locked: return "Locked";
        case BoneModeFast::Faded: return "Faded";
        case BoneModeFast::Dynamic: return "Dynamic";
        case BoneModeFast::Awake: return "Awake";
        case BoneModeFast::Interpolated: return "Interpolated";
        case BoneModeFast::Authoritative: return "Authoritative";
        case BoneModeFast::Kinematic: return "Kinematic";
        case BoneModeFast::Resident: return "Resident";
        case BoneModeFast::Ordered: return "Ordered";
        case BoneModeFast::Open: return "Open";
        case BoneModeFast::Unique: return "Unique";
        case BoneModeFast::Ducked: return "Ducked";
        case BoneModeFast::Acked: return "Acked";
        case BoneModeFast::Static: return "Static";
        case BoneModeFast::Looping: return "Looping";
        case BoneModeFast::Evicted: return "Evicted";
        case BoneModeFast::Dirty: return "Dirty";
        case BoneModeFast::Reliable: return "Reliable";
        case BoneModeFast::Culled: return "Culled";
        case BoneModeFast::Pending: return "Pending";
    }
    return "?";
}

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
