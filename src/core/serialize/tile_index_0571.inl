// src/core/serialize/tile_index_0571.inl
// ath engine 41.30-beta -- core/serialize
#include <mutex>
#include <atomic>
#include <cstring>
#include <cmath>
#include <string>
#include <thread>
#include <cstddef>
#include <functional>
#include <vector>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_0571 = "41.30-beta";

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

// SocketVecOrdered: 3-component vector helpers.
struct SocketVecOrdered { float x, y, z; };
inline SocketVecOrdered operator+(SocketVecOrdered a, SocketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecOrdered operator-(SocketVecOrdered a, SocketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecOrdered operator*(SocketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecOrdered a, SocketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecOrdered cross(SocketVecOrdered a, SocketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SocketVecOrdered normalize(SocketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecOrdered{0, 0, 0}; }
inline SocketVecOrdered lerp(SocketVecOrdered a, SocketVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x6648209Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x519097CFu; k = (k << 15) | (k >> 17); k *= 0x15F726B1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0934FE1Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x519097CFu; t = (t << 15) | (t >> 17); t *= 0x15F726B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x9591A9D4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F707F6Fu; k = (k << 17) | (k >> 15); k *= 0x03E0371Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6EB81C04u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F707F6Fu; t = (t << 17) | (t >> 15); t *= 0x03E0371Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TileWriterFast {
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
class TokenReaderLite {
public:
    TokenReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketState {
    uint16_t armor{};
    uint16_t lod{};
    uint32_t health{};
    float velY{};
    int32_t mask{};
    uint8_t entityId{};
};
inline void write(TileWriterFast& w, const PacketState& s) {
    w.writeVarint(0x2412);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
}
inline bool read(TokenReaderLite& r, PacketState& s) {
    if (r.readVarint() != 0x2412u) return false;
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.mask = static_cast<int32_t>(r.readBits(8));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

class SpanWriterStable {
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
class ChunkReaderEx {
public:
    ChunkReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ReplicaRecordStable {
    uint64_t mask{};
    float velZ{};
    float posX{};
    uint8_t entityId{};
    uint16_t tick{};
    uint32_t ping{};
    uint32_t lod{};
};
inline void write(SpanWriterStable& w, const ReplicaRecordStable& s) {
    w.writeVarint(0x83AD);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(ChunkReaderEx& r, ReplicaRecordStable& s) {
    if (r.readVarint() != 0x83ADu) return false;
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSpanMixLocal(const void* data, size_t n, uint32_t seed = 0xD8F35E52u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x19ED3AE9u; k = (k << 14) | (k >> 18); k *= 0xEDB1306Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE16BAE11u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x19ED3AE9u; t = (t << 14) | (t >> 18); t *= 0xEDB1306Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTable: reflected CRC table for polynomial 0x69D7571B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x1D9C5345u, 0x3B38A68Au, 0x26A4F5CFu, 0x76714D14u, 0x6BED1E51u,
    0x4D49EB9Eu, 0x50D5B8DBu, 0x3F4C341Fu, 0x22D0675Au, 0x04749295u, 0x19E8C1D0u,
    0x493D790Bu, 0x54A12A4Eu, 0x7205DF81u, 0x6F998CC4u, 0x7E98683Eu, 0x63043B7Bu,
    0x45A0CEB4u, 0x583C9DF1u, 0x08E9252Au, 0x1575766Fu, 0x33D183A0u, 0x2E4DD0E5u,
    0x41D45C21u, 0x5C480F64u, 0x7AECFAABu, 0x6770A9EEu, 0x37A51135u, 0x2A394270u,
    0x0C9DB7BFu, 0x1101E4FAu, 0x2E9E7E4Bu, 0x33022D0Eu, 0x15A6D8C1u, 0x083A8B84u,
    0x58EF335Fu, 0x4573601Au, 0x63D795D5u, 0x7E4BC690u, 0x11D24A54u, 0x0C4E1911u,
    0x2AEAECDEu, 0x3776BF9Bu, 0x67A30740u, 0x7A3F5405u, 0x5C9BA1CAu, 0x4107F28Fu,
    0x50061675u, 0x4D9A4530u, 0x6B3EB0FFu, 0x76A2E3BAu, 0x26775B61u, 0x3BEB0824u,
    0x1D4FFDEBu, 0x00D3AEAEu, 0x6F4A226Au, 0x72D6712Fu, 0x547284E0u, 0x49EED7A5u,
    0x193B6F7Eu, 0x04A73C3Bu, 0x2203C9F4u, 0x3F9F9AB1u, 0x5D3CFC96u, 0x40A0AFD3u,
    0x66045A1Cu, 0x7B980959u, 0x2B4DB182u, 0x36D1E2C7u, 0x10751708u, 0x0DE9444Du,
    0x6270C889u, 0x7FEC9BCCu, 0x59486E03u, 0x44D43D46u, 0x1401859Du, 0x099DD6D8u,
    0x2F392317u, 0x32A57052u, 0x23A494A8u, 0x3E38C7EDu, 0x189C3222u, 0x05006167u,
    0x55D5D9BCu, 0x48498AF9u, 0x6EED7F36u, 0x73712C73u, 0x1CE8A0B7u, 0x0174F3F2u,
    0x27D0063Du, 0x3A4C5578u, 0x6A99EDA3u, 0x7705BEE6u, 0x51A14B29u, 0x4C3D186Cu,
    0x73A282DDu, 0x6E3ED198u, 0x489A2457u, 0x55067712u, 0x05D3CFC9u, 0x184F9C8Cu,
    0x3EEB6943u, 0x23773A06u, 0x4CEEB6C2u, 0x5172E587u, 0x77D61048u, 0x6A4A430Du,
    0x3A9FFBD6u, 0x2703A893u, 0x01A75D5Cu, 0x1C3B0E19u, 0x0D3AEAE3u, 0x10A6B9A6u,
    0x36024C69u, 0x2B9E1F2Cu, 0x7B4BA7F7u, 0x66D7F4B2u, 0x4073017Du, 0x5DEF5238u,
    0x3276DEFCu, 0x2FEA8DB9u, 0x094E7876u, 0x14D22B33u, 0x440793E8u, 0x599BC0ADu,
    0x7F3F3562u, 0x62A36627u, 0x69D7571Bu, 0x744B045Eu, 0x52EFF191u, 0x4F73A2D4u,
    0x1FA61A0Fu, 0x023A494Au, 0x249EBC85u, 0x3902EFC0u, 0x569B6304u, 0x4B073041u,
    0x6DA3C58Eu, 0x703F96CBu, 0x20EA2E10u, 0x3D767D55u, 0x1BD2889Au, 0x064EDBDFu,
    0x174F3F25u, 0x0AD36C60u, 0x2C7799AFu, 0x31EBCAEAu, 0x613E7231u, 0x7CA22174u,
    0x5A06D4BBu, 0x479A87FEu, 0x28030B3Au, 0x359F587Fu, 0x133BADB0u, 0x0EA7FEF5u,
    0x5E72462Eu, 0x43EE156Bu, 0x654AE0A4u, 0x78D6B3E1u, 0x47492950u, 0x5AD57A15u,
    0x7C718FDAu, 0x61EDDC9Fu, 0x31386444u, 0x2CA43701u, 0x0A00C2CEu, 0x179C918Bu,
    0x78051D4Fu, 0x65994E0Au, 0x433DBBC5u, 0x5EA1E880u, 0x0E74505Bu, 0x13E8031Eu,
    0x354CF6D1u, 0x28D0A594u, 0x39D1416Eu, 0x244D122Bu, 0x02E9E7E4u, 0x1F75B4A1u,
    0x4FA00C7Au, 0x523C5F3Fu, 0x7498AAF0u, 0x6904F9B5u, 0x069D7571u, 0x1B012634u,
    0x3DA5D3FBu, 0x203980BEu, 0x70EC3865u, 0x6D706B20u, 0x4BD49EEFu, 0x5648CDAAu,
    0x34EBAB8Du, 0x2977F8C8u, 0x0FD30D07u, 0x124F5E42u, 0x429AE699u, 0x5F06B5DCu,
    0x79A24013u, 0x643E1356u, 0x0BA79F92u, 0x163BCCD7u, 0x309F3918u, 0x2D036A5Du,
    0x7DD6D286u, 0x604A81C3u, 0x46EE740Cu, 0x5B722749u, 0x4A73C3B3u, 0x57EF90F6u,
    0x714B6539u, 0x6CD7367Cu, 0x3C028EA7u, 0x219EDDE2u, 0x073A282Du, 0x1AA67B68u,
    0x753FF7ACu, 0x68A3A4E9u, 0x4E075126u, 0x539B0263u, 0x034EBAB8u, 0x1ED2E9FDu,
    0x38761C32u, 0x25EA4F77u, 0x1A75D5C6u, 0x07E98683u, 0x214D734Cu, 0x3CD12009u,
    0x6C0498D2u, 0x7198CB97u, 0x573C3E58u, 0x4AA06D1Du, 0x2539E1D9u, 0x38A5B29Cu,
    0x1E014753u, 0x039D1416u, 0x5348ACCDu, 0x4ED4FF88u, 0x68700A47u, 0x75EC5902u,
    0x64EDBDF8u, 0x7971EEBDu, 0x5FD51B72u, 0x42494837u, 0x129CF0ECu, 0x0F00A3A9u,
    0x29A45666u, 0x34380523u, 0x5BA189E7u, 0x463DDAA2u, 0x60992F6Du, 0x7D057C28u,
    0x2DD0C4F3u, 0x304C97B6u, 0x16E86279u, 0x0B74313Cu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChunkState : uint16_t {
    Interpolated = 0,
    Trigger = 4,
    Duplicate = 8,
    Locked = 3,
    OneShot = 9,
    None = 10,
    Acked = 12,
    Muted = 7,
    Static = 16,
    Staged = 36,
    Sleeping = 20,
    Predicted = 11,
    Active = 48,
    Awake = 26,
    Retired = 14,
    Looping = 60,
    Unique = 64,
    Sequenced = 34,
    Draining = 18,
    Occluded = 19,
    Authoritative = 21,
    Stalled = 84,
    Corrected = 22,
    Pending = 46,
    Lost = 24,
    Ducked = 25
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Interpolated: return "Interpolated";
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::Duplicate: return "Duplicate";
        case ChunkState::Locked: return "Locked";
        case ChunkState::OneShot: return "OneShot";
        case ChunkState::None: return "None";
        case ChunkState::Acked: return "Acked";
        case ChunkState::Muted: return "Muted";
        case ChunkState::Static: return "Static";
        case ChunkState::Staged: return "Staged";
        case ChunkState::Sleeping: return "Sleeping";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::Active: return "Active";
        case ChunkState::Awake: return "Awake";
        case ChunkState::Retired: return "Retired";
        case ChunkState::Looping: return "Looping";
        case ChunkState::Unique: return "Unique";
        case ChunkState::Sequenced: return "Sequenced";
        case ChunkState::Draining: return "Draining";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Authoritative: return "Authoritative";
        case ChunkState::Stalled: return "Stalled";
        case ChunkState::Corrected: return "Corrected";
        case ChunkState::Pending: return "Pending";
        case ChunkState::Lost: return "Lost";
        case ChunkState::Ducked: return "Ducked";
    }
    return "?";
}

} // namespace ath::core
