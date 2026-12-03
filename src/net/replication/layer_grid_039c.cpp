// src/net/replication/layer_grid_039c.cpp
// ath engine 41.30-beta -- net/replication
#include <atomic>
#include <algorithm>
#include <string>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <vector>
#include "ath/core/socket_list_00f2.h"

namespace ath::net {

static constexpr const char* kBuild_039c = "41.30-beta";

class InputWriterLocal {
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
class SocketReaderShared {
public:
    SocketReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorState {
    int32_t lod{};
    uint8_t state{};
    float posX{};
    uint32_t mask{};
    float velY{};
    float posY{};
};
inline void write(InputWriterLocal& w, const AnchorState& s) {
    w.writeVarint(0x466F);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
}
inline bool read(SocketReaderShared& r, AnchorState& s) {
    if (r.readVarint() != 0x466Fu) return false;
    s.lod = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// ReplicaEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ReplicaEntity {
    int32_t entityId{};
    int32_t team{};
    uint32_t armor{};
};
class TileBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntity(const ReplicaEntity* base, const ReplicaEntity* cur, size_t count, TileBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

// InputCursor: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class InputCursor {
public:
    explicit InputCursor(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1257387879377470083ull) >> 31) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// BoneTableSparse: reflected CRC table for polynomial 0x3C115833.
static const uint32_t kBoneTableSparse[256] = {
    0x00000000u, 0x0BCF0F59u, 0x179E1EB2u, 0x1C5111EBu, 0x2F3C3D64u, 0x24F3323Du,
    0x38A223D6u, 0x336D2C8Fu, 0x265ACAAFu, 0x2D95C5F6u, 0x31C4D41Du, 0x3A0BDB44u,
    0x0966F7CBu, 0x02A9F892u, 0x1EF8E979u, 0x1537E620u, 0x34972539u, 0x3F582A60u,
    0x23093B8Bu, 0x28C634D2u, 0x1BAB185Du, 0x10641704u, 0x0C3506EFu, 0x07FA09B6u,
    0x12CDEF96u, 0x1902E0CFu, 0x0553F124u, 0x0E9CFE7Du, 0x3DF1D2F2u, 0x363EDDABu,
    0x2A6FCC40u, 0x21A0C319u, 0x110CFA15u, 0x1AC3F54Cu, 0x0692E4A7u, 0x0D5DEBFEu,
    0x3E30C771u, 0x35FFC828u, 0x29AED9C3u, 0x2261D69Au, 0x375630BAu, 0x3C993FE3u,
    0x20C82E08u, 0x2B072151u, 0x186A0DDEu, 0x13A50287u, 0x0FF4136Cu, 0x043B1C35u,
    0x259BDF2Cu, 0x2E54D075u, 0x3205C19Eu, 0x39CACEC7u, 0x0AA7E248u, 0x0168ED11u,
    0x1D39FCFAu, 0x16F6F3A3u, 0x03C11583u, 0x080E1ADAu, 0x145F0B31u, 0x1F900468u,
    0x2CFD28E7u, 0x273227BEu, 0x3B633655u, 0x30AC390Cu, 0x2219F42Au, 0x29D6FB73u,
    0x3587EA98u, 0x3E48E5C1u, 0x0D25C94Eu, 0x06EAC617u, 0x1ABBD7FCu, 0x1174D8A5u,
    0x04433E85u, 0x0F8C31DCu, 0x13DD2037u, 0x18122F6Eu, 0x2B7F03E1u, 0x20B00CB8u,
    0x3CE11D53u, 0x372E120Au, 0x168ED113u, 0x1D41DE4Au, 0x0110CFA1u, 0x0ADFC0F8u,
    0x39B2EC77u, 0x327DE32Eu, 0x2E2CF2C5u, 0x25E3FD9Cu, 0x30D41BBCu, 0x3B1B14E5u,
    0x274A050Eu, 0x2C850A57u, 0x1FE826D8u, 0x14272981u, 0x0876386Au, 0x03B93733u,
    0x33150E3Fu, 0x38DA0166u, 0x248B108Du, 0x2F441FD4u, 0x1C29335Bu, 0x17E63C02u,
    0x0BB72DE9u, 0x007822B0u, 0x154FC490u, 0x1E80CBC9u, 0x02D1DA22u, 0x091ED57Bu,
    0x3A73F9F4u, 0x31BCF6ADu, 0x2DEDE746u, 0x2622E81Fu, 0x07822B06u, 0x0C4D245Fu,
    0x101C35B4u, 0x1BD33AEDu, 0x28BE1662u, 0x2371193Bu, 0x3F2008D0u, 0x34EF0789u,
    0x21D8E1A9u, 0x2A17EEF0u, 0x3646FF1Bu, 0x3D89F042u, 0x0EE4DCCDu, 0x052BD394u,
    0x197AC27Fu, 0x12B5CD26u, 0x3C115833u, 0x37DE576Au, 0x2B8F4681u, 0x204049D8u,
    0x132D6557u, 0x18E26A0Eu, 0x04B37BE5u, 0x0F7C74BCu, 0x1A4B929Cu, 0x11849DC5u,
    0x0DD58C2Eu, 0x061A8377u, 0x3577AFF8u, 0x3EB8A0A1u, 0x22E9B14Au, 0x2926BE13u,
    0x08867D0Au, 0x03497253u, 0x1F1863B8u, 0x14D76CE1u, 0x27BA406Eu, 0x2C754F37u,
    0x30245EDCu, 0x3BEB5185u, 0x2EDCB7A5u, 0x2513B8FCu, 0x3942A917u, 0x328DA64Eu,
    0x01E08AC1u, 0x0A2F8598u, 0x167E9473u, 0x1DB19B2Au, 0x2D1DA226u, 0x26D2AD7Fu,
    0x3A83BC94u, 0x314CB3CDu, 0x02219F42u, 0x09EE901Bu, 0x15BF81F0u, 0x1E708EA9u,
    0x0B476889u, 0x008867D0u, 0x1CD9763Bu, 0x17167962u, 0x247B55EDu, 0x2FB45AB4u,
    0x33E54B5Fu, 0x382A4406u, 0x198A871Fu, 0x12458846u, 0x0E1499ADu, 0x05DB96F4u,
    0x36B6BA7Bu, 0x3D79B522u, 0x2128A4C9u, 0x2AE7AB90u, 0x3FD04DB0u, 0x341F42E9u,
    0x284E5302u, 0x23815C5Bu, 0x10EC70D4u, 0x1B237F8Du, 0x07726E66u, 0x0CBD613Fu,
    0x1E08AC19u, 0x15C7A340u, 0x0996B2ABu, 0x0259BDF2u, 0x3134917Du, 0x3AFB9E24u,
    0x26AA8FCFu, 0x2D658096u, 0x385266B6u, 0x339D69EFu, 0x2FCC7804u, 0x2403775Du,
    0x176E5BD2u, 0x1CA1548Bu, 0x00F04560u, 0x0B3F4A39u, 0x2A9F8920u, 0x21508679u,
    0x3D019792u, 0x36CE98CBu, 0x05A3B444u, 0x0E6CBB1Du, 0x123DAAF6u, 0x19F2A5AFu,
    0x0CC5438Fu, 0x070A4CD6u, 0x1B5B5D3Du, 0x10945264u, 0x23F97EEBu, 0x283671B2u,
    0x34676059u, 0x3FA86F00u, 0x0F04560Cu, 0x04CB5955u, 0x189A48BEu, 0x135547E7u,
    0x20386B68u, 0x2BF76431u, 0x37A675DAu, 0x3C697A83u, 0x295E9CA3u, 0x229193FAu,
    0x3EC08211u, 0x350F8D48u, 0x0662A1C7u, 0x0DADAE9Eu, 0x11FCBF75u, 0x1A33B02Cu,
    0x3B937335u, 0x305C7C6Cu, 0x2C0D6D87u, 0x27C262DEu, 0x14AF4E51u, 0x1F604108u,
    0x033150E3u, 0x08FE5FBAu, 0x1DC9B99Au, 0x1606B6C3u, 0x0A57A728u, 0x0198A871u,
    0x32F584FEu, 0x393A8BA7u, 0x256B9A4Cu, 0x2EA49515u,
};
inline uint32_t crcBoneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class PixelWriterPacked {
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
class TicketReader {
public:
    TicketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactRecordPacked {
    uint64_t ping{};
    float velX{};
    float posZ{};
    uint16_t entityId{};
    float yaw{};
    uint32_t score{};
    int32_t anim{};
    float velZ{};
};
inline void write(PixelWriterPacked& w, const ContactRecordPacked& s) {
    w.writeVarint(0x12F5);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
}
inline bool read(TicketReader& r, ContactRecordPacked& s) {
    if (r.readVarint() != 0x12F5u) return false;
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.entityId = static_cast<uint16_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

class InputWriterStable {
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
class TokenReader {
public:
    TokenReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketState {
    int32_t flags{};
    float yaw{};
    float velY{};
    uint16_t tick{};
    uint64_t weapon{};
    float pitch{};
};
inline void write(InputWriterStable& w, const BucketState& s) {
    w.writeVarint(0x4846);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
}
inline bool read(TokenReader& r, BucketState& s) {
    if (r.readVarint() != 0x4846u) return false;
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// RegionEntityFast: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct RegionEntityFast {
    uint16_t health{};
    int32_t state{};
    uint64_t armor{};
    uint16_t seq{};
    int32_t entityId{};
};
class SlotBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntityFast(const RegionEntityFast* base, const RegionEntityFast* cur, size_t count, SlotBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

// InputWindow: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class InputWindow {
public:
    explicit InputWindow(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4629675512492389255ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

} // namespace ath::net
