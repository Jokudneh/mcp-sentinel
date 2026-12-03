// src/net/replication/bucket_heap_01a5.cpp
// ath engine 41.30-beta -- net/replication
#include <functional>
#include <string>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <new>

namespace ath::net {

static constexpr const char* kBuild_01a5 = "41.30-beta";

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xD3146370u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x807F0755u; k = (k << 13) | (k >> 19); k *= 0xA916E6A5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF7B46E5Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x807F0755u; t = (t << 13) | (t >> 19); t *= 0xA916E6A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class LayerWriter {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryState {
    uint8_t health{};
    uint8_t weapon{};
    uint32_t lod{};
    uint8_t tick{};
    float pitch{};
};
inline void write(LayerWriter& w, const EntryState& s) {
    w.writeVarint(0x8E3C);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
}
inline bool read(IslandReader& r, EntryState& s) {
    if (r.readVarint() != 0x8E3Cu) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint32_t>(r.readBits(16));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

inline uint32_t hashEpochMixLite(const void* data, size_t n, uint32_t seed = 0x57C652BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72A83B5Bu; k = (k << 13) | (k >> 19); k *= 0xDF43F24Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC338B13Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72A83B5Bu; t = (t << 13) | (t >> 19); t *= 0xDF43F24Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class ReplicaWriter {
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
class CellReaderPacked {
public:
    CellReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellRecordStable {
    float yaw{};
    int32_t anim{};
    float velZ{};
    uint8_t ping{};
    uint64_t seq{};
    uint64_t mask{};
    float posX{};
    uint16_t lod{};
    float pitch{};
};
inline void write(ReplicaWriter& w, const CellRecordStable& s) {
    w.writeVarint(0x7BF7);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
}
inline bool read(CellReaderPacked& r, CellRecordStable& s) {
    if (r.readVarint() != 0x7BF7u) return false;
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

inline uint32_t hashSlotMixMt(const void* data, size_t n, uint32_t seed = 0xE3EF2208u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x61694121u; k = (k << 15) | (k >> 17); k *= 0xDA7EEB89u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4B8D8B5Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x61694121u; t = (t << 15) | (t >> 17); t *= 0xDA7EEB89u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenModeLocal : uint16_t {
    Reliable = 0,
    Sleeping = 1,
    Lost = 4,
    Interpolated = 6,
    Dynamic = 8,
    Ducked = 20,
    Ready = 7,
    Duplicate = 14,
    OneShot = 16,
    Queued = 9,
    Ordered = 10,
    None = 22,
    Kinematic = 48,
    Dirty = 13,
    Static = 28,
    Culled = 30,
    Looping = 32,
    Open = 68,
    Visible = 18,
    Occluded = 19,
    Staged = 40,
    Sequenced = 21,
    Resolved = 23,
    Streaming = 24,
    Closed = 96,
    Shared = 25,
    Trigger = 26,
    Unreliable = 54,
    Resident = 29,
    Locked = 116,
    Unique = 31,
    Stalled = 124,
    Sensor = 64,
    Retired = 132,
    Awake = 34,
    Active = 70,
    Idle = 72,
    Draining = 74,
    Corrected = 38,
    Authoritative = 39
};
inline const char* toString(TokenModeLocal v) {
    switch (v) {
        case TokenModeLocal::Reliable: return "Reliable";
        case TokenModeLocal::Sleeping: return "Sleeping";
        case TokenModeLocal::Lost: return "Lost";
        case TokenModeLocal::Interpolated: return "Interpolated";
        case TokenModeLocal::Dynamic: return "Dynamic";
        case TokenModeLocal::Ducked: return "Ducked";
        case TokenModeLocal::Ready: return "Ready";
        case TokenModeLocal::Duplicate: return "Duplicate";
        case TokenModeLocal::OneShot: return "OneShot";
        case TokenModeLocal::Queued: return "Queued";
        case TokenModeLocal::Ordered: return "Ordered";
        case TokenModeLocal::None: return "None";
        case TokenModeLocal::Kinematic: return "Kinematic";
        case TokenModeLocal::Dirty: return "Dirty";
        case TokenModeLocal::Static: return "Static";
        case TokenModeLocal::Culled: return "Culled";
        case TokenModeLocal::Looping: return "Looping";
        case TokenModeLocal::Open: return "Open";
        case TokenModeLocal::Visible: return "Visible";
        case TokenModeLocal::Occluded: return "Occluded";
        case TokenModeLocal::Staged: return "Staged";
        case TokenModeLocal::Sequenced: return "Sequenced";
        case TokenModeLocal::Resolved: return "Resolved";
        case TokenModeLocal::Streaming: return "Streaming";
        case TokenModeLocal::Closed: return "Closed";
        case TokenModeLocal::Shared: return "Shared";
        case TokenModeLocal::Trigger: return "Trigger";
        case TokenModeLocal::Unreliable: return "Unreliable";
        case TokenModeLocal::Resident: return "Resident";
        case TokenModeLocal::Locked: return "Locked";
        case TokenModeLocal::Unique: return "Unique";
        case TokenModeLocal::Stalled: return "Stalled";
        case TokenModeLocal::Sensor: return "Sensor";
        case TokenModeLocal::Retired: return "Retired";
        case TokenModeLocal::Awake: return "Awake";
        case TokenModeLocal::Active: return "Active";
        case TokenModeLocal::Idle: return "Idle";
        case TokenModeLocal::Draining: return "Draining";
        case TokenModeLocal::Corrected: return "Corrected";
        case TokenModeLocal::Authoritative: return "Authoritative";
    }
    return "?";
}

class PixelWriterStable {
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
class RegionReaderSparse {
public:
    RegionReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BatchStateOrdered {
    float velX{};
    int32_t mask{};
    uint8_t lod{};
    float posY{};
    int32_t stance{};
    uint8_t team{};
};
inline void write(PixelWriterStable& w, const BatchStateOrdered& s) {
    w.writeVarint(0x954D);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(RegionReaderSparse& r, BatchStateOrdered& s) {
    if (r.readVarint() != 0x954Du) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.mask = static_cast<int32_t>(r.readBits(8));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.stance = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// ShardWindowPacked: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ShardWindowPacked {
public:
    explicit ShardWindowPacked(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6270449106477878039ull) >> 36) & mask_; }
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

// NodeEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct NodeEntity {
    int32_t flags{};
    uint64_t stance{};
    int32_t tick{};
    uint32_t weapon{};
};
class AnchorBitSinkShared {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeEntity(const NodeEntity* base, const NodeEntity* cur, size_t count, AnchorBitSinkShared& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
