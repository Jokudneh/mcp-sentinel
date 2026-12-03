// src/net/replication/token_buffer_06ef.cpp
// ath engine 41.30-beta -- net/replication
#include <array>
#include <cmath>
#include <string>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <utility>
#include <mutex>
#include "ath/audio/cursor_tracker_0f00.h"
#include "ath/render/entry_heap_067f.h"

namespace ath::net {

static constexpr const char* kBuild_06ef = "41.30-beta";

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
class LayerReaderLinear {
public:
    LayerReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ReplicaStateSparse {
    uint8_t tick{};
    uint16_t weapon{};
    float posX{};
    uint16_t stance{};
    uint16_t lod{};
    float velZ{};
    uint8_t health{};
    uint8_t team{};
};
inline void write(BatchWriter& w, const ReplicaStateSparse& s) {
    w.writeVarint(0x0413);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(LayerReaderLinear& r, ReplicaStateSparse& s) {
    if (r.readVarint() != 0x0413u) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.stance = static_cast<uint16_t>(r.readBits(4));
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// ChunkActorLinear: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ChunkActorLinear {
    uint16_t tick{};
    uint32_t state{};
    int32_t health{};
    int32_t entityId{};
};
class IslandBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActorLinear(const ChunkActorLinear* base, const ChunkActorLinear* cur, size_t count, IslandBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

// SlotEntityPacked: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct SlotEntityPacked {
    uint8_t team{};
    uint64_t tick{};
    uint64_t stance{};
    uint16_t ammo{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotEntityPacked(const SlotEntityPacked* base, const SlotEntityPacked* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
    }
    w.flush();
    return changed;
}

inline uint32_t hashFenceMixPacked(const void* data, size_t n, uint32_t seed = 0x87D2C77Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE84855Fu; k = (k << 17) | (k >> 15); k *= 0x7B3F277Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4A9B87DBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE84855Fu; t = (t << 17) | (t >> 15); t *= 0x7B3F277Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class FrameWriter {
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
class SocketReaderSparse {
public:
    SocketReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorMsg {
    float pitch{};
    float posZ{};
    float posX{};
    float velZ{};
    int32_t state{};
    uint32_t lod{};
};
inline void write(FrameWriter& w, const AnchorMsg& s) {
    w.writeVarint(0x341F);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(SocketReaderSparse& r, AnchorMsg& s) {
    if (r.readVarint() != 0x341Fu) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<int32_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xF9A53AB2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAF447F47u; k = (k << 13) | (k >> 19); k *= 0x51322AF3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB2659450u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAF447F47u; t = (t << 13) | (t >> 19); t *= 0x51322AF3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenActorLite: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TokenActorLite {
    uint16_t mask{};
    int32_t health{};
    uint64_t stance{};
    uint8_t weapon{};
};
class RegionBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenActorLite(const TokenActorLite* base, const TokenActorLite* cur, size_t count, RegionBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
    }
    w.flush();
    return changed;
}

// TokenVecStable: 3-component vector helpers.
struct TokenVecStable { float x, y, z; };
inline TokenVecStable operator+(TokenVecStable a, TokenVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecStable operator-(TokenVecStable a, TokenVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecStable operator*(TokenVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecStable a, TokenVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecStable cross(TokenVecStable a, TokenVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecStable a) { return std::sqrt(dot(a, a)); }
inline TokenVecStable normalize(TokenVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVecStable{0, 0, 0}; }
inline TokenVecStable lerp(TokenVecStable a, TokenVecStable b, float t) { return a + (b - a) * t; }

// ContactArena: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ContactArena {
public:
    explicit ContactArena(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3956802509429268883ull) >> 27) & mask_; }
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

// BatchReaderSparse: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class BatchReaderSparse {
public:
    explicit BatchReaderSparse(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2155046053081333517ull) >> 27) & mask_; }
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

// PixelEntityPacked: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct PixelEntityPacked {
    int32_t anim{};
    uint64_t mask{};
    uint32_t armor{};
    uint64_t ping{};
    uint64_t entityId{};
    uint32_t stance{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelEntityPacked(const PixelEntityPacked* base, const PixelEntityPacked* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
    }
    w.flush();
    return changed;
}

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

class VoiceWriterShared {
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
class FenceReaderStable {
public:
    FenceReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketRecord {
    uint32_t weapon{};
    float posZ{};
    float posX{};
    float yaw{};
    float velY{};
};
inline void write(VoiceWriterShared& w, const PacketRecord& s) {
    w.writeVarint(0xDAB8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
}
inline bool read(FenceReaderStable& r, PacketRecord& s) {
    if (r.readVarint() != 0xDAB8u) return false;
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// ChannelVecStable: 3-component vector helpers.
struct ChannelVecStable { float x, y, z; };
inline ChannelVecStable operator+(ChannelVecStable a, ChannelVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecStable operator-(ChannelVecStable a, ChannelVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecStable operator*(ChannelVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecStable a, ChannelVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecStable cross(ChannelVecStable a, ChannelVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecStable a) { return std::sqrt(dot(a, a)); }
inline ChannelVecStable normalize(ChannelVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecStable{0, 0, 0}; }
inline ChannelVecStable lerp(ChannelVecStable a, ChannelVecStable b, float t) { return a + (b - a) * t; }

// LaneEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct LaneEntity {
    int32_t tick{};
    uint16_t ping{};
    uint64_t score{};
    uint8_t anim{};
};
class SpanBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLaneEntity(const LaneEntity* base, const LaneEntity* cur, size_t count, SpanBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
    }
    w.flush();
    return changed;
}

// ContactEntityMt: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ContactEntityMt {
    int32_t weapon{};
    uint64_t lod{};
    uint32_t flags{};
    uint64_t team{};
};
class LayerBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntityMt(const ContactEntityMt* base, const ContactEntityMt* cur, size_t count, LayerBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

// RegionActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct RegionActor {
    uint16_t health{};
    uint64_t stance{};
    uint64_t ammo{};
    uint64_t armor{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActor(const RegionActor* base, const RegionActor* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

class ContactWriter {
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
class PixelReaderLocal {
public:
    PixelReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecord {
    uint32_t tick{};
    uint16_t flags{};
    float pitch{};
    float posX{};
    uint8_t armor{};
};
inline void write(ContactWriter& w, const VoiceRecord& s) {
    w.writeVarint(0x7836);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
}
inline bool read(PixelReaderLocal& r, VoiceRecord& s) {
    if (r.readVarint() != 0x7836u) return false;
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.armor = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// TileHeapShared: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class TileHeapShared {
public:
    explicit TileHeapShared(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2878486174152790937ull) >> 39) & mask_; }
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
