// src/core/serialize/bone_planner_02d8.cpp
// ath engine 41.30-beta -- core/serialize
#include <utility>
#include <string>
#include <condition_variable>
#include <new>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <vector>
#include <atomic>
#include <array>

namespace ath::core {

static constexpr const char* kBuild_02d8 = "41.30-beta";

class CursorWriterOrdered {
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
class NodeReaderFast {
public:
    NodeReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactMsgFast {
    uint16_t ping{};
    uint64_t weapon{};
    uint32_t mask{};
    int32_t state{};
    float posX{};
    float velZ{};
    uint16_t flags{};
    uint32_t health{};
};
inline void write(CursorWriterOrdered& w, const ContactMsgFast& s) {
    w.writeVarint(0xCDAC);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
}
inline bool read(NodeReaderFast& r, ContactMsgFast& s) {
    if (r.readVarint() != 0xCDACu) return false;
    s.ping = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.state = static_cast<int32_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.health = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

// IslandSinkLinear: ring of formatted log records; oldest overwritten when full.
class IslandSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashEntryMixLite(const void* data, size_t n, uint32_t seed = 0x8F24EBBCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEE23DE8Du; k = (k << 16) | (k >> 16); k *= 0x56D35C0Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x271D15A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEE23DE8Du; t = (t << 16) | (t >> 16); t *= 0x56D35C0Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class RegionWriterLocal {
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
class SpanReader {
public:
    SpanReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecordMt {
    float posZ{};
    float posY{};
    float pitch{};
    uint32_t tick{};
    float yaw{};
    uint16_t health{};
    uint16_t score{};
};
inline void write(RegionWriterLocal& w, const BucketRecordMt& s) {
    w.writeVarint(0xC469);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
}
inline bool read(SpanReader& r, BucketRecordMt& s) {
    if (r.readVarint() != 0xC469u) return false;
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.tick = static_cast<uint32_t>(r.readBits(16));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint16_t>(r.readBits(8));
    s.score = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

class SocketWriter {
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
class FrameReader {
public:
    FrameReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactRecord {
    float pitch{};
    int32_t ping{};
    uint32_t stance{};
    float velY{};
    int32_t weapon{};
    float yaw{};
};
inline void write(SocketWriter& w, const ContactRecord& s) {
    w.writeVarint(0xFB5A);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
}
inline bool read(FrameReader& r, ContactRecord& s) {
    if (r.readVarint() != 0xFB5Au) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

class CellWriterDense {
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
class EpochReader {
public:
    EpochReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct RegionMsg {
    uint64_t ammo{};
    float yaw{};
    float velX{};
    uint16_t mask{};
    float posX{};
    uint8_t tick{};
    uint8_t score{};
    uint8_t state{};
    float posZ{};
};
inline void write(CellWriterDense& w, const RegionMsg& s) {
    w.writeVarint(0x354A);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
}
inline bool read(EpochReader& r, RegionMsg& s) {
    if (r.readVarint() != 0x354Au) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.mask = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// EpochTable: reflected CRC table for polynomial 0xABC21F6D.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x06A69CB8u, 0x0D4D3970u, 0x0BEBA5C8u, 0x1A9A72E0u, 0x1C3CEE58u,
    0x17D74B90u, 0x1171D728u, 0x3534E5C0u, 0x33927978u, 0x3879DCB0u, 0x3EDF4008u,
    0x2FAE9720u, 0x29080B98u, 0x22E3AE50u, 0x244532E8u, 0x6A69CB80u, 0x6CCF5738u,
    0x6724F2F0u, 0x61826E48u, 0x70F3B960u, 0x765525D8u, 0x7DBE8010u, 0x7B181CA8u,
    0x5F5D2E40u, 0x59FBB2F8u, 0x52101730u, 0x54B68B88u, 0x45C75CA0u, 0x4361C018u,
    0x488A65D0u, 0x4E2CF968u, 0xD4D39700u, 0xD2750BB8u, 0xD99EAE70u, 0xDF3832C8u,
    0xCE49E5E0u, 0xC8EF7958u, 0xC304DC90u, 0xC5A24028u, 0xE1E772C0u, 0xE741EE78u,
    0xECAA4BB0u, 0xEA0CD708u, 0xFB7D0020u, 0xFDDB9C98u, 0xF6303950u, 0xF096A5E8u,
    0xBEBA5C80u, 0xB81CC038u, 0xB3F765F0u, 0xB551F948u, 0xA4202E60u, 0xA286B2D8u,
    0xA96D1710u, 0xAFCB8BA8u, 0x8B8EB940u, 0x8D2825F8u, 0x86C38030u, 0x80651C88u,
    0x9114CBA0u, 0x97B25718u, 0x9C59F2D0u, 0x9AFF6E68u, 0xFE2310DBu, 0xF8858C63u,
    0xF36E29ABu, 0xF5C8B513u, 0xE4B9623Bu, 0xE21FFE83u, 0xE9F45B4Bu, 0xEF52C7F3u,
    0xCB17F51Bu, 0xCDB169A3u, 0xC65ACC6Bu, 0xC0FC50D3u, 0xD18D87FBu, 0xD72B1B43u,
    0xDCC0BE8Bu, 0xDA662233u, 0x944ADB5Bu, 0x92EC47E3u, 0x9907E22Bu, 0x9FA17E93u,
    0x8ED0A9BBu, 0x88763503u, 0x839D90CBu, 0x853B0C73u, 0xA17E3E9Bu, 0xA7D8A223u,
    0xAC3307EBu, 0xAA959B53u, 0xBBE44C7Bu, 0xBD42D0C3u, 0xB6A9750Bu, 0xB00FE9B3u,
    0x2AF087DBu, 0x2C561B63u, 0x27BDBEABu, 0x211B2213u, 0x306AF53Bu, 0x36CC6983u,
    0x3D27CC4Bu, 0x3B8150F3u, 0x1FC4621Bu, 0x1962FEA3u, 0x12895B6Bu, 0x142FC7D3u,
    0x055E10FBu, 0x03F88C43u, 0x0813298Bu, 0x0EB5B533u, 0x40994C5Bu, 0x463FD0E3u,
    0x4DD4752Bu, 0x4B72E993u, 0x5A033EBBu, 0x5CA5A203u, 0x574E07CBu, 0x51E89B73u,
    0x75ADA99Bu, 0x730B3523u, 0x78E090EBu, 0x7E460C53u, 0x6F37DB7Bu, 0x699147C3u,
    0x627AE20Bu, 0x64DC7EB3u, 0xABC21F6Du, 0xAD6483D5u, 0xA68F261Du, 0xA029BAA5u,
    0xB1586D8Du, 0xB7FEF135u, 0xBC1554FDu, 0xBAB3C845u, 0x9EF6FAADu, 0x98506615u,
    0x93BBC3DDu, 0x951D5F65u, 0x846C884Du, 0x82CA14F5u, 0x8921B13Du, 0x8F872D85u,
    0xC1ABD4EDu, 0xC70D4855u, 0xCCE6ED9Du, 0xCA407125u, 0xDB31A60Du, 0xDD973AB5u,
    0xD67C9F7Du, 0xD0DA03C5u, 0xF49F312Du, 0xF239AD95u, 0xF9D2085Du, 0xFF7494E5u,
    0xEE0543CDu, 0xE8A3DF75u, 0xE3487ABDu, 0xE5EEE605u, 0x7F11886Du, 0x79B714D5u,
    0x725CB11Du, 0x74FA2DA5u, 0x658BFA8Du, 0x632D6635u, 0x68C6C3FDu, 0x6E605F45u,
    0x4A256DADu, 0x4C83F115u, 0x476854DDu, 0x41CEC865u, 0x50BF1F4Du, 0x561983F5u,
    0x5DF2263Du, 0x5B54BA85u, 0x157843EDu, 0x13DEDF55u, 0x18357A9Du, 0x1E93E625u,
    0x0FE2310Du, 0x0944ADB5u, 0x02AF087Du, 0x040994C5u, 0x204CA62Du, 0x26EA3A95u,
    0x2D019F5Du, 0x2BA703E5u, 0x3AD6D4CDu, 0x3C704875u, 0x379BEDBDu, 0x313D7105u,
    0x55E10FB6u, 0x5347930Eu, 0x58AC36C6u, 0x5E0AAA7Eu, 0x4F7B7D56u, 0x49DDE1EEu,
    0x42364426u, 0x4490D89Eu, 0x60D5EA76u, 0x667376CEu, 0x6D98D306u, 0x6B3E4FBEu,
    0x7A4F9896u, 0x7CE9042Eu, 0x7702A1E6u, 0x71A43D5Eu, 0x3F88C436u, 0x392E588Eu,
    0x32C5FD46u, 0x346361FEu, 0x2512B6D6u, 0x23B42A6Eu, 0x285F8FA6u, 0x2EF9131Eu,
    0x0ABC21F6u, 0x0C1ABD4Eu, 0x07F11886u, 0x0157843Eu, 0x10265316u, 0x1680CFAEu,
    0x1D6B6A66u, 0x1BCDF6DEu, 0x813298B6u, 0x8794040Eu, 0x8C7FA1C6u, 0x8AD93D7Eu,
    0x9BA8EA56u, 0x9D0E76EEu, 0x96E5D326u, 0x90434F9Eu, 0xB4067D76u, 0xB2A0E1CEu,
    0xB94B4406u, 0xBFEDD8BEu, 0xAE9C0F96u, 0xA83A932Eu, 0xA3D136E6u, 0xA577AA5Eu,
    0xEB5B5336u, 0xEDFDCF8Eu, 0xE6166A46u, 0xE0B0F6FEu, 0xF1C121D6u, 0xF767BD6Eu,
    0xFC8C18A6u, 0xFA2A841Eu, 0xDE6FB6F6u, 0xD8C92A4Eu, 0xD3228F86u, 0xD584133Eu,
    0xC4F5C416u, 0xC25358AEu, 0xC9B8FD66u, 0xCF1E61DEu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorTable: reflected CRC table for polynomial 0x077EC9F5.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x05D936B7u, 0x054FFE85u, 0x0096C832u, 0x04626EE1u, 0x01BB5856u,
    0x012D9064u, 0x04F4A6D3u, 0x06394E29u, 0x03E0789Eu, 0x0376B0ACu, 0x06AF861Bu,
    0x025B20C8u, 0x0782167Fu, 0x0714DE4Du, 0x02CDE8FAu, 0x028F0FB9u, 0x0756390Eu,
    0x07C0F13Cu, 0x0219C78Bu, 0x06ED6158u, 0x033457EFu, 0x03A29FDDu, 0x067BA96Au,
    0x04B64190u, 0x016F7727u, 0x01F9BF15u, 0x042089A2u, 0x00D42F71u, 0x050D19C6u,
    0x059BD1F4u, 0x0042E743u, 0x051E1F72u, 0x00C729C5u, 0x0051E1F7u, 0x0588D740u,
    0x017C7193u, 0x04A54724u, 0x04338F16u, 0x01EAB9A1u, 0x0327515Bu, 0x06FE67ECu,
    0x0668AFDEu, 0x03B19969u, 0x07453FBAu, 0x029C090Du, 0x020AC13Fu, 0x07D3F788u,
    0x079110CBu, 0x0248267Cu, 0x02DEEE4Eu, 0x0707D8F9u, 0x03F37E2Au, 0x062A489Du,
    0x06BC80AFu, 0x0365B618u, 0x01A85EE2u, 0x04716855u, 0x04E7A067u, 0x013E96D0u,
    0x05CA3003u, 0x001306B4u, 0x0085CE86u, 0x055CF831u, 0x04C1AD0Fu, 0x01189BB8u,
    0x018E538Au, 0x0457653Du, 0x00A3C3EEu, 0x057AF559u, 0x05EC3D6Bu, 0x00350BDCu,
    0x02F8E326u, 0x0721D591u, 0x07B71DA3u, 0x026E2B14u, 0x069A8DC7u, 0x0343BB70u,
    0x03D57342u, 0x060C45F5u, 0x064EA2B6u, 0x03979401u, 0x03015C33u, 0x06D86A84u,
    0x022CCC57u, 0x07F5FAE0u, 0x076332D2u, 0x02BA0465u, 0x0077EC9Fu, 0x05AEDA28u,
    0x0538121Au, 0x00E124ADu, 0x0415827Eu, 0x01CCB4C9u, 0x015A7CFBu, 0x04834A4Cu,
    0x01DFB27Du, 0x040684CAu, 0x04904CF8u, 0x01497A4Fu, 0x05BDDC9Cu, 0x0064EA2Bu,
    0x00F22219u, 0x052B14AEu, 0x07E6FC54u, 0x023FCAE3u, 0x02A902D1u, 0x07703466u,
    0x038492B5u, 0x065DA402u, 0x06CB6C30u, 0x03125A87u, 0x0350BDC4u, 0x06898B73u,
    0x061F4341u, 0x03C675F6u, 0x0732D325u, 0x02EBE592u, 0x027D2DA0u, 0x07A41B17u,
    0x0569F3EDu, 0x00B0C55Au, 0x00260D68u, 0x05FF3BDFu, 0x010B9D0Cu, 0x04D2ABBBu,
    0x04446389u, 0x019D553Eu, 0x077EC9F5u, 0x02A7FF42u, 0x02313770u, 0x07E801C7u,
    0x031CA714u, 0x06C591A3u, 0x06535991u, 0x038A6F26u, 0x014787DCu, 0x049EB16Bu,
    0x04087959u, 0x01D14FEEu, 0x0525E93Du, 0x00FCDF8Au, 0x006A17B8u, 0x05B3210Fu,
    0x05F1C64Cu, 0x0028F0FBu, 0x00BE38C9u, 0x05670E7Eu, 0x0193A8ADu, 0x044A9E1Au,
    0x04DC5628u, 0x0105609Fu, 0x03C88865u, 0x0611BED2u, 0x068776E0u, 0x035E4057u,
    0x07AAE684u, 0x0273D033u, 0x02E51801u, 0x073C2EB6u, 0x0260D687u, 0x07B9E030u,
    0x072F2802u, 0x02F61EB5u, 0x0602B866u, 0x03DB8ED1u, 0x034D46E3u, 0x06947054u,
    0x045998AEu, 0x0180AE19u, 0x0116662Bu, 0x04CF509Cu, 0x003BF64Fu, 0x05E2C0F8u,
    0x057408CAu, 0x00AD3E7Du, 0x00EFD93Eu, 0x0536EF89u, 0x05A027BBu, 0x0079110Cu,
    0x048DB7DFu, 0x01548168u, 0x01C2495Au, 0x041B7FEDu, 0x06D69717u, 0x030FA1A0u,
    0x03996992u, 0x06405F25u, 0x02B4F9F6u, 0x076DCF41u, 0x07FB0773u, 0x022231C4u,
    0x03BF64FAu, 0x0666524Du, 0x06F09A7Fu, 0x0329ACC8u, 0x07DD0A1Bu, 0x02043CACu,
    0x0292F49Eu, 0x074BC229u, 0x05862AD3u, 0x005F1C64u, 0x00C9D456u, 0x0510E2E1u,
    0x01E44432u, 0x043D7285u, 0x04ABBAB7u, 0x01728C00u, 0x01306B43u, 0x04E95DF4u,
    0x047F95C6u, 0x01A6A371u, 0x055205A2u, 0x008B3315u, 0x001DFB27u, 0x05C4CD90u,
    0x0709256Au, 0x02D013DDu, 0x0246DBEFu, 0x079FED58u, 0x036B4B8Bu, 0x06B27D3Cu,
    0x0624B50Eu, 0x03FD83B9u, 0x06A17B88u, 0x03784D3Fu, 0x03EE850Du, 0x0637B3BAu,
    0x02C31569u, 0x071A23DEu, 0x078CEBECu, 0x0255DD5Bu, 0x009835A1u, 0x05410316u,
    0x05D7CB24u, 0x000EFD93u, 0x04FA5B40u, 0x01236DF7u, 0x01B5A5C5u, 0x046C9372u,
    0x042E7431u, 0x01F74286u, 0x01618AB4u, 0x04B8BC03u, 0x004C1AD0u, 0x05952C67u,
    0x0503E455u, 0x00DAD2E2u, 0x02173A18u, 0x07CE0CAFu, 0x0758C49Du, 0x0281F22Au,
    0x067554F9u, 0x03AC624Eu, 0x033AAA7Cu, 0x06E39CCBu,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x061F3183u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5EBBCDBu; k = (k << 16) | (k >> 16); k *= 0x048676B5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE0B51B5Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5EBBCDBu; t = (t << 16) | (t >> 16); t *= 0x048676B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceSinkShared: ring of formatted log records; oldest overwritten when full.
class FenceSinkShared {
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

} // namespace ath::core
