// src/net/replication/layer_registry_0243.cpp
// ath engine 41.30-beta -- net/replication
#include <atomic>
#include <utility>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <array>
#include "ath/core/frame_registry_0c3b.h"
#include "ath/net/contact_tree_015e.h"

namespace ath::net {

static constexpr const char* kBuild_0243 = "41.30-beta";

class SpanWriter {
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
class ChunkReader {
public:
    ChunkReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphStateDense {
    uint8_t tick{};
    float posY{};
    uint32_t health{};
    uint64_t stance{};
    uint64_t ammo{};
};
inline void write(SpanWriter& w, const GlyphStateDense& s) {
    w.writeVarint(0x21B1);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(ChunkReader& r, GlyphStateDense& s) {
    if (r.readVarint() != 0x21B1u) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint32_t>(r.readBits(16));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

enum class TileKind : uint16_t {
    Predicted = 0,
    None = 1,
    Authoritative = 4,
    Sleeping = 12,
    Closed = 8,
    Resolved = 20,
    Dirty = 6,
    Unreliable = 7,
    Interpolated = 9,
    Faded = 18,
    Draining = 21,
    Sequenced = 11
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Predicted: return "Predicted";
        case TileKind::None: return "None";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Closed: return "Closed";
        case TileKind::Resolved: return "Resolved";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Faded: return "Faded";
        case TileKind::Draining: return "Draining";
        case TileKind::Sequenced: return "Sequenced";
    }
    return "?";
}

class AnchorWriter {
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
class TileReader {
public:
    TileReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketMsg {
    int32_t ping{};
    uint64_t lod{};
    float yaw{};
    uint32_t armor{};
    uint64_t health{};
    uint64_t weapon{};
    float velX{};
};
inline void write(AnchorWriter& w, const BucketMsg& s) {
    w.writeVarint(0x9EC9);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
}
inline bool read(TileReader& r, BucketMsg& s) {
    if (r.readVarint() != 0x9EC9u) return false;
    s.ping = static_cast<int32_t>(r.readBits(8));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.armor = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// ProbeEntityOrdered: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ProbeEntityOrdered {
    uint8_t mask{};
    uint16_t stance{};
    uint8_t anim{};
    uint8_t seq{};
    uint16_t health{};
};
class VoiceBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntityOrdered(const ProbeEntityOrdered* base, const ProbeEntityOrdered* cur, size_t count, VoiceBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

// BatchTableLite: reflected CRC table for polynomial 0x476DA585.
static const uint32_t kBatchTableLite[256] = {
    0x00000000u, 0x4C2811C4u, 0x168B6883u, 0x5AA37947u, 0x2D16D106u, 0x613EC0C2u,
    0x3B9DB985u, 0x77B5A841u, 0x5A2DA20Cu, 0x1605B3C8u, 0x4CA6CA8Fu, 0x008EDB4Bu,
    0x773B730Au, 0x3B1362CEu, 0x61B01B89u, 0x2D980A4Du, 0x3A800F13u, 0x76A81ED7u,
    0x2C0B6790u, 0x60237654u, 0x1796DE15u, 0x5BBECFD1u, 0x011DB696u, 0x4D35A752u,
    0x60ADAD1Fu, 0x2C85BCDBu, 0x7626C59Cu, 0x3A0ED458u, 0x4DBB7C19u, 0x01936DDDu,
    0x5B30149Au, 0x1718055Eu, 0x75001E26u, 0x39280FE2u, 0x638B76A5u, 0x2FA36761u,
    0x5816CF20u, 0x143EDEE4u, 0x4E9DA7A3u, 0x02B5B667u, 0x2F2DBC2Au, 0x6305ADEEu,
    0x39A6D4A9u, 0x758EC56Du, 0x023B6D2Cu, 0x4E137CE8u, 0x14B005AFu, 0x5898146Bu,
    0x4F801135u, 0x03A800F1u, 0x590B79B6u, 0x15236872u, 0x6296C033u, 0x2EBED1F7u,
    0x741DA8B0u, 0x3835B974u, 0x15ADB339u, 0x5985A2FDu, 0x0326DBBAu, 0x4F0ECA7Eu,
    0x38BB623Fu, 0x749373FBu, 0x2E300ABCu, 0x62181B78u, 0x64DB7747u, 0x28F36683u,
    0x72501FC4u, 0x3E780E00u, 0x49CDA641u, 0x05E5B785u, 0x5F46CEC2u, 0x136EDF06u,
    0x3EF6D54Bu, 0x72DEC48Fu, 0x287DBDC8u, 0x6455AC0Cu, 0x13E0044Du, 0x5FC81589u,
    0x056B6CCEu, 0x49437D0Au, 0x5E5B7854u, 0x12736990u, 0x48D010D7u, 0x04F80113u,
    0x734DA952u, 0x3F65B896u, 0x65C6C1D1u, 0x29EED015u, 0x0476DA58u, 0x485ECB9Cu,
    0x12FDB2DBu, 0x5ED5A31Fu, 0x29600B5Eu, 0x65481A9Au, 0x3FEB63DDu, 0x73C37219u,
    0x11DB6961u, 0x5DF378A5u, 0x075001E2u, 0x4B781026u, 0x3CCDB867u, 0x70E5A9A3u,
    0x2A46D0E4u, 0x666EC120u, 0x4BF6CB6Du, 0x07DEDAA9u, 0x5D7DA3EEu, 0x1155B22Au,
    0x66E01A6Bu, 0x2AC80BAFu, 0x706B72E8u, 0x3C43632Cu, 0x2B5B6672u, 0x677377B6u,
    0x3DD00EF1u, 0x71F81F35u, 0x064DB774u, 0x4A65A6B0u, 0x10C6DFF7u, 0x5CEECE33u,
    0x7176C47Eu, 0x3D5ED5BAu, 0x67FDACFDu, 0x2BD5BD39u, 0x5C601578u, 0x104804BCu,
    0x4AEB7DFBu, 0x06C36C3Fu, 0x476DA585u, 0x0B45B441u, 0x51E6CD06u, 0x1DCEDCC2u,
    0x6A7B7483u, 0x26536547u, 0x7CF01C00u, 0x30D80DC4u, 0x1D400789u, 0x5168164Du,
    0x0BCB6F0Au, 0x47E37ECEu, 0x3056D68Fu, 0x7C7EC74Bu, 0x26DDBE0Cu, 0x6AF5AFC8u,
    0x7DEDAA96u, 0x31C5BB52u, 0x6B66C215u, 0x274ED3D1u, 0x50FB7B90u, 0x1CD36A54u,
    0x46701313u, 0x0A5802D7u, 0x27C0089Au, 0x6BE8195Eu, 0x314B6019u, 0x7D6371DDu,
    0x0AD6D99Cu, 0x46FEC858u, 0x1C5DB11Fu, 0x5075A0DBu, 0x326DBBA3u, 0x7E45AA67u,
    0x24E6D320u, 0x68CEC2E4u, 0x1F7B6AA5u, 0x53537B61u, 0x09F00226u, 0x45D813E2u,
    0x684019AFu, 0x2468086Bu, 0x7ECB712Cu, 0x32E360E8u, 0x4556C8A9u, 0x097ED96Du,
    0x53DDA02Au, 0x1FF5B1EEu, 0x08EDB4B0u, 0x44C5A574u, 0x1E66DC33u, 0x524ECDF7u,
    0x25FB65B6u, 0x69D37472u, 0x33700D35u, 0x7F581CF1u, 0x52C016BCu, 0x1EE80778u,
    0x444B7E3Fu, 0x08636FFBu, 0x7FD6C7BAu, 0x33FED67Eu, 0x695DAF39u, 0x2575BEFDu,
    0x23B6D2C2u, 0x6F9EC306u, 0x353DBA41u, 0x7915AB85u, 0x0EA003C4u, 0x42881200u,
    0x182B6B47u, 0x54037A83u, 0x799B70CEu, 0x35B3610Au, 0x6F10184Du, 0x23380989u,
    0x548DA1C8u, 0x18A5B00Cu, 0x4206C94Bu, 0x0E2ED88Fu, 0x1936DDD1u, 0x551ECC15u,
    0x0FBDB552u, 0x4395A496u, 0x34200CD7u, 0x78081D13u, 0x22AB6454u, 0x6E837590u,
    0x431B7FDDu, 0x0F336E19u, 0x5590175Eu, 0x19B8069Au, 0x6E0DAEDBu, 0x2225BF1Fu,
    0x7886C658u, 0x34AED79Cu, 0x56B6CCE4u, 0x1A9EDD20u, 0x403DA467u, 0x0C15B5A3u,
    0x7BA01DE2u, 0x37880C26u, 0x6D2B7561u, 0x210364A5u, 0x0C9B6EE8u, 0x40B37F2Cu,
    0x1A10066Bu, 0x563817AFu, 0x218DBFEEu, 0x6DA5AE2Au, 0x3706D76Du, 0x7B2EC6A9u,
    0x6C36C3F7u, 0x201ED233u, 0x7ABDAB74u, 0x3695BAB0u, 0x412012F1u, 0x0D080335u,
    0x57AB7A72u, 0x1B836BB6u, 0x361B61FBu, 0x7A33703Fu, 0x20900978u, 0x6CB818BCu,
    0x1B0DB0FDu, 0x5725A139u, 0x0D86D87Eu, 0x41AEC9BAu,
};
inline uint32_t crcBatchTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class BatchWriterShared {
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
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochState {
    int32_t flags{};
    uint16_t team{};
    int32_t ammo{};
    float pitch{};
    uint32_t mask{};
    uint32_t state{};
    float velY{};
    float yaw{};
    float velX{};
};
inline void write(BatchWriterShared& w, const EpochState& s) {
    w.writeVarint(0xF2F6);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
}
inline bool read(CursorReader& r, EpochState& s) {
    if (r.readVarint() != 0xF2F6u) return false;
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.state = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

} // namespace ath::net
