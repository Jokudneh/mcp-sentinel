// src/net/replication/shard_ring_0700.inl
// ath engine 41.30-beta -- net/replication
#include <cstring>
#include <condition_variable>
#include <atomic>
#include <cstdint>
#include <vector>
#include "ath/core/bone_allocator_0d23.h"
#include "ath/core/region_list_03c6.h"

namespace ath::net {

static constexpr const char* kBuild_0700 = "41.30-beta";

inline uint32_t hashEpochMixFast(const void* data, size_t n, uint32_t seed = 0xC5A71B6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C405D99u; k = (k << 17) | (k >> 15); k *= 0x47CC6CF3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x58EB2516u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C405D99u; t = (t << 17) | (t >> 15); t *= 0x47CC6CF3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class GlyphWriter {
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
class CursorReaderLinear {
public:
    CursorReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameState {
    uint64_t ping{};
    float velZ{};
    float posY{};
    float posZ{};
    uint32_t flags{};
    uint16_t mask{};
    int32_t state{};
    uint32_t ammo{};
};
inline void write(GlyphWriter& w, const FrameState& s) {
    w.writeVarint(0xD877);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(CursorReaderLinear& r, FrameState& s) {
    if (r.readVarint() != 0xD877u) return false;
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.flags = static_cast<uint32_t>(r.readBits(16));
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.state = static_cast<int32_t>(r.readBits(16));
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// HandleTreeLinear: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class HandleTreeLinear {
public:
    explicit HandleTreeLinear(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6169997443798646065ull) >> 25) & mask_; }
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

class IslandWriter {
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
class HandleReaderMt {
public:
    HandleReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorStateMt {
    uint8_t score{};
    uint64_t anim{};
    float velY{};
    float posX{};
    float posZ{};
    uint16_t stance{};
    uint64_t armor{};
};
inline void write(IslandWriter& w, const AnchorStateMt& s) {
    w.writeVarint(0xBC75);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(HandleReaderMt& r, AnchorStateMt& s) {
    if (r.readVarint() != 0xBC75u) return false;
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// PacketSampler: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class PacketSampler {
public:
    explicit PacketSampler(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5115022739644082315ull) >> 36) & mask_; }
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

// EpochCache: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class EpochCache {
public:
    explicit EpochCache(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6744066669950939581ull) >> 37) & mask_; }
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

class SlotWriter {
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
class PixelReaderShared {
public:
    PixelReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneRecordLite {
    uint32_t flags{};
    float posZ{};
    float velX{};
    float posX{};
    uint32_t mask{};
};
inline void write(SlotWriter& w, const BoneRecordLite& s) {
    w.writeVarint(0x80D5);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
}
inline bool read(PixelReaderShared& r, BoneRecordLite& s) {
    if (r.readVarint() != 0x80D5u) return false;
    s.flags = static_cast<uint32_t>(r.readBits(16));
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.mask = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

// SpanTrackerLinear: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SpanTrackerLinear {
public:
    explicit SpanTrackerLinear(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6491789308061490373ull) >> 40) & mask_; }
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

// RegionActorLite: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionActorLite {
    uint64_t stance{};
    int32_t ping{};
    uint8_t state{};
    uint64_t anim{};
    uint8_t lod{};
    uint8_t health{};
};
class InputBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorLite(const RegionActorLite* base, const RegionActorLite* cur, size_t count, InputBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 4);
    }
    w.flush();
    return changed;
}

// NodeActorFast: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct NodeActorFast {
    int32_t ammo{};
    int32_t score{};
    uint64_t entityId{};
    uint16_t stance{};
    int32_t tick{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeActorFast(const NodeActorFast* base, const NodeActorFast* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
    }
    w.flush();
    return changed;
}

// CursorAllocator: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class CursorAllocator {
public:
    explicit CursorAllocator(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 706447823729557083ull) >> 39) & mask_; }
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

class EntryWriter {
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
class EpochReaderOrdered {
public:
    EpochReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecordStable {
    int32_t state{};
    int32_t team{};
    float posY{};
    float posX{};
    float velX{};
    uint8_t seq{};
    float velY{};
    float yaw{};
    uint8_t anim{};
};
inline void write(EntryWriter& w, const BucketRecordStable& s) {
    w.writeVarint(0x75CA);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
}
inline bool read(EpochReaderOrdered& r, BucketRecordStable& s) {
    if (r.readVarint() != 0x75CAu) return false;
    s.state = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// TokenTable: reflected CRC table for polynomial 0x499DD169.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x31C9E394u, 0x6393C728u, 0x525A24BCu, 0x541C2C83u, 0x65D5CF17u,
    0x378FEBABu, 0x0646083Fu, 0x3B03FBD5u, 0x0ACA1841u, 0x58903CFDu, 0x6959DF69u,
    0x6F1FD756u, 0x5ED634C2u, 0x0C8C107Eu, 0x3D45F3EAu, 0x7607F7AAu, 0x47CE143Eu,
    0x15943082u, 0x245DD316u, 0x221BDB29u, 0x13D238BDu, 0x41881C01u, 0x7041FF95u,
    0x4D040C7Fu, 0x7CCDEFEBu, 0x2E97CB57u, 0x1F5E28C3u, 0x191820FCu, 0x28D1C368u,
    0x7A8BE7D4u, 0x4B420440u, 0x7F344D87u, 0x4EFDAE13u, 0x1CA78AAFu, 0x2D6E693Bu,
    0x2B286104u, 0x1AE18290u, 0x48BBA62Cu, 0x797245B8u, 0x4437B652u, 0x75FE55C6u,
    0x27A4717Au, 0x166D92EEu, 0x102B9AD1u, 0x21E27945u, 0x73B85DF9u, 0x4271BE6Du,
    0x0933BA2Du, 0x38FA59B9u, 0x6AA07D05u, 0x5B699E91u, 0x5D2F96AEu, 0x6CE6753Au,
    0x3EBC5186u, 0x0F75B212u, 0x323041F8u, 0x03F9A26Cu, 0x51A386D0u, 0x606A6544u,
    0x662C6D7Bu, 0x57E58EEFu, 0x05BFAA53u, 0x347649C7u, 0x6D5339DDu, 0x5C9ADA49u,
    0x0EC0FEF5u, 0x3F091D61u, 0x394F155Eu, 0x0886F6CAu, 0x5ADCD276u, 0x6B1531E2u,
    0x5650C208u, 0x6799219Cu, 0x35C30520u, 0x040AE6B4u, 0x024CEE8Bu, 0x33850D1Fu,
    0x61DF29A3u, 0x5016CA37u, 0x1B54CE77u, 0x2A9D2DE3u, 0x78C7095Fu, 0x490EEACBu,
    0x4F48E2F4u, 0x7E810160u, 0x2CDB25DCu, 0x1D12C648u, 0x205735A2u, 0x119ED636u,
    0x43C4F28Au, 0x720D111Eu, 0x744B1921u, 0x4582FAB5u, 0x17D8DE09u, 0x26113D9Du,
    0x1267745Au, 0x23AE97CEu, 0x71F4B372u, 0x403D50E6u, 0x467B58D9u, 0x77B2BB4Du,
    0x25E89FF1u, 0x14217C65u, 0x29648F8Fu, 0x18AD6C1Bu, 0x4AF748A7u, 0x7B3EAB33u,
    0x7D78A30Cu, 0x4CB14098u, 0x1EEB6424u, 0x2F2287B0u, 0x646083F0u, 0x55A96064u,
    0x07F344D8u, 0x363AA74Cu, 0x307CAF73u, 0x01B54CE7u, 0x53EF685Bu, 0x62268BCFu,
    0x5F637825u, 0x6EAA9BB1u, 0x3CF0BF0Du, 0x0D395C99u, 0x0B7F54A6u, 0x3AB6B732u,
    0x68EC938Eu, 0x5925701Au, 0x499DD169u, 0x785432FDu, 0x2A0E1641u, 0x1BC7F5D5u,
    0x1D81FDEAu, 0x2C481E7Eu, 0x7E123AC2u, 0x4FDBD956u, 0x729E2ABCu, 0x4357C928u,
    0x110DED94u, 0x20C40E00u, 0x2682063Fu, 0x174BE5ABu, 0x4511C117u, 0x74D82283u,
    0x3F9A26C3u, 0x0E53C557u, 0x5C09E1EBu, 0x6DC0027Fu, 0x6B860A40u, 0x5A4FE9D4u,
    0x0815CD68u, 0x39DC2EFCu, 0x0499DD16u, 0x35503E82u, 0x670A1A3Eu, 0x56C3F9AAu,
    0x5085F195u, 0x614C1201u, 0x331636BDu, 0x02DFD529u, 0x36A99CEEu, 0x07607F7Au,
    0x553A5BC6u, 0x64F3B852u, 0x62B5B06Du, 0x537C53F9u, 0x01267745u, 0x30EF94D1u,
    0x0DAA673Bu, 0x3C6384AFu, 0x6E39A013u, 0x5FF04387u, 0x59B64BB8u, 0x687FA82Cu,
    0x3A258C90u, 0x0BEC6F04u, 0x40AE6B44u, 0x716788D0u, 0x233DAC6Cu, 0x12F44FF8u,
    0x14B247C7u, 0x257BA453u, 0x772180EFu, 0x46E8637Bu, 0x7BAD9091u, 0x4A647305u,
    0x183E57B9u, 0x29F7B42Du, 0x2FB1BC12u, 0x1E785F86u, 0x4C227B3Au, 0x7DEB98AEu,
    0x24CEE8B4u, 0x15070B20u, 0x475D2F9Cu, 0x7694CC08u, 0x70D2C437u, 0x411B27A3u,
    0x1341031Fu, 0x2288E08Bu, 0x1FCD1361u, 0x2E04F0F5u, 0x7C5ED449u, 0x4D9737DDu,
    0x4BD13FE2u, 0x7A18DC76u, 0x2842F8CAu, 0x198B1B5Eu, 0x52C91F1Eu, 0x6300FC8Au,
    0x315AD836u, 0x00933BA2u, 0x06D5339Du, 0x371CD009u, 0x6546F4B5u, 0x548F1721u,
    0x69CAE4CBu, 0x5803075Fu, 0x0A5923E3u, 0x3B90C077u, 0x3DD6C848u, 0x0C1F2BDCu,
    0x5E450F60u, 0x6F8CECF4u, 0x5BFAA533u, 0x6A3346A7u, 0x3869621Bu, 0x09A0818Fu,
    0x0FE689B0u, 0x3E2F6A24u, 0x6C754E98u, 0x5DBCAD0Cu, 0x60F95EE6u, 0x5130BD72u,
    0x036A99CEu, 0x32A37A5Au, 0x34E57265u, 0x052C91F1u, 0x5776B54Du, 0x66BF56D9u,
    0x2DFD5299u, 0x1C34B10Du, 0x4E6E95B1u, 0x7FA77625u, 0x79E17E1Au, 0x48289D8Eu,
    0x1A72B932u, 0x2BBB5AA6u, 0x16FEA94Cu, 0x27374AD8u, 0x756D6E64u, 0x44A48DF0u,
    0x42E285CFu, 0x732B665Bu, 0x217142E7u, 0x10B8A173u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
