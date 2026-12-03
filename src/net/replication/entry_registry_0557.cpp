// src/net/replication/entry_registry_0557.cpp
// ath engine 41.30-beta -- net/replication
#include <condition_variable>
#include <array>
#include <thread>
#include <memory>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <cstring>
#include <new>
#include <vector>
#include "ath/ui/region_ring_06c8.h"

namespace ath::net {

static constexpr const char* kBuild_0557 = "41.30-beta";

// EntrySinkLinear: ring of formatted log records; oldest overwritten when full.
class EntrySinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanQueueLinear: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SpanQueueLinear {
public:
    explicit SpanQueueLinear(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8240323464620047571ull) >> 39) & mask_; }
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x395D9A37u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8D409A99u; k = (k << 14) | (k >> 18); k *= 0x926655D9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC67DFAD4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8D409A99u; t = (t << 14) | (t >> 18); t *= 0x926655D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class BatchWriter {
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
class GlyphReaderFast {
public:
    GlyphReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotMsgPacked {
    int32_t health{};
    uint8_t state{};
    float velY{};
    float posZ{};
    float velX{};
    float yaw{};
    uint64_t stance{};
    uint64_t anim{};
};
inline void write(BatchWriter& w, const SlotMsgPacked& s) {
    w.writeVarint(0xD8E0);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(GlyphReaderFast& r, SlotMsgPacked& s) {
    if (r.readVarint() != 0xD8E0u) return false;
    s.health = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0x953971A9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5E10E1Du; k = (k << 11) | (k >> 21); k *= 0xE54F64E1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC090AD13u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5E10E1Du; t = (t << 11) | (t >> 21); t *= 0xE54F64E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct CellEntity {
    uint32_t mask{};
    uint8_t ping{};
    uint16_t flags{};
    int32_t entityId{};
    uint64_t score{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntity(const CellEntity* base, const CellEntity* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
