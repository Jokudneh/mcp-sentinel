// src/net/replication/slot_writer_0214.inl
// ath engine 41.30-beta -- net/replication
#include <vector>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <atomic>
#include <cstdlib>
#include <memory>
#include <thread>
#include <algorithm>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_0214 = "41.30-beta";

// LaneActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct LaneActor {
    uint64_t tick{};
    uint32_t ping{};
    uint16_t score{};
    uint32_t stance{};
    uint32_t lod{};
};
class FenceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLaneActor(const LaneActor* base, const LaneActor* cur, size_t count, FenceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
    }
    w.flush();
    return changed;
}

// EntryGrid: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class EntryGrid {
public:
    explicit EntryGrid(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5974013220176861911ull) >> 23) & mask_; }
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

class VoiceWriter {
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
class ProbeReaderEx {
public:
    ProbeReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneMsg {
    uint64_t anim{};
    uint32_t score{};
    uint16_t weapon{};
    float velZ{};
    int32_t entityId{};
    uint8_t tick{};
};
inline void write(VoiceWriter& w, const BoneMsg& s) {
    w.writeVarint(0x0E3B);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(ProbeReaderEx& r, BoneMsg& s) {
    if (r.readVarint() != 0x0E3Bu) return false;
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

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
class AnchorReaderLite {
public:
    AnchorReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandState {
    uint64_t ammo{};
    float posZ{};
    uint32_t flags{};
    uint32_t stance{};
    uint64_t ping{};
    uint16_t armor{};
    float velX{};
    uint64_t score{};
};
inline void write(SpanWriter& w, const IslandState& s) {
    w.writeVarint(0xE9C8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(AnchorReaderLite& r, IslandState& s) {
    if (r.readVarint() != 0xE9C8u) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.flags = static_cast<uint32_t>(r.readBits(16));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.score = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// CursorActorLite: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct CursorActorLite {
    uint16_t entityId{};
    uint8_t lod{};
    int32_t team{};
    uint16_t anim{};
    uint32_t health{};
};
class TileBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCursorActorLite(const CursorActorLite* base, const CursorActorLite* cur, size_t count, TileBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 32);
    }
    w.flush();
    return changed;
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneArena: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class LaneArena {
public:
    explicit LaneArena(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5123408166580902093ull) >> 27) & mask_; }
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

// FrameTrackerShared: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class FrameTrackerShared {
public:
    explicit FrameTrackerShared(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5541201226612719227ull) >> 31) & mask_; }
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

// TokenSinkDense: ring of formatted log records; oldest overwritten when full.
class TokenSinkDense {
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

// ContactArenaMt: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ContactArenaMt {
public:
    explicit ContactArenaMt(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2465875763532740197ull) >> 25) & mask_; }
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

class ChunkWriter {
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
class SocketReader {
public:
    SocketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceMsgStable {
    float velX{};
    uint32_t score{};
    uint32_t ping{};
    float pitch{};
    uint32_t seq{};
    uint8_t flags{};
    int32_t weapon{};
    float yaw{};
};
inline void write(ChunkWriter& w, const FenceMsgStable& s) {
    w.writeVarint(0x355F);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
}
inline bool read(SocketReader& r, FenceMsgStable& s) {
    if (r.readVarint() != 0x355Fu) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.flags = static_cast<uint8_t>(r.readBits(8));
    s.weapon = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

class ChannelWriter {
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
class SocketReaderMt {
public:
    SocketReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsg {
    uint16_t seq{};
    float posY{};
    float velZ{};
    uint8_t mask{};
    uint64_t flags{};
};
inline void write(ChannelWriter& w, const NodeMsg& s) {
    w.writeVarint(0x924C);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
}
inline bool read(SocketReaderMt& r, NodeMsg& s) {
    if (r.readVarint() != 0x924Cu) return false;
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// IslandSetFast: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class IslandSetFast {
public:
    explicit IslandSetFast(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6621875924112992111ull) >> 23) & mask_; }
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

// CellStream: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class CellStream {
public:
    explicit CellStream(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8754899605191796879ull) >> 27) & mask_; }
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

// TileWriterFast: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TileWriterFast {
public:
    explicit TileWriterFast(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 9152032309053791355ull) >> 34) & mask_; }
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

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

// HandleTable: reflected CRC table for polynomial 0xE7F120C3.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x632980B7u, 0xC653016Eu, 0xA57A81D9u, 0x4344435Bu, 0x206DC3ECu,
    0x85174235u, 0xE63EC282u, 0x868886B6u, 0xE5A10601u, 0x40DB87D8u, 0x23F2076Fu,
    0xC5CCC5EDu, 0xA6E5455Au, 0x039FC483u, 0x60B64434u, 0xC2F34CEBu, 0xA1DACC5Cu,
    0x04A04D85u, 0x6789CD32u, 0x81B70FB0u, 0xE29E8F07u, 0x47E40EDEu, 0x24CD8E69u,
    0x447BCA5Du, 0x27524AEAu, 0x8228CB33u, 0xE1014B84u, 0x073F8906u, 0x641609B1u,
    0xC16C8868u, 0xA24508DFu, 0x4A04D851u, 0x292D58E6u, 0x8C57D93Fu, 0xEF7E5988u,
    0x09409B0Au, 0x6A691BBDu, 0xCF139A64u, 0xAC3A1AD3u, 0xCC8C5EE7u, 0xAFA5DE50u,
    0x0ADF5F89u, 0x69F6DF3Eu, 0x8FC81DBCu, 0xECE19D0Bu, 0x499B1CD2u, 0x2AB29C65u,
    0x88F794BAu, 0xEBDE140Du, 0x4EA495D4u, 0x2D8D1563u, 0xCBB3D7E1u, 0xA89A5756u,
    0x0DE0D68Fu, 0x6EC95638u, 0x0E7F120Cu, 0x6D5692BBu, 0xC82C1362u, 0xAB0593D5u,
    0x4D3B5157u, 0x2E12D1E0u, 0x8B685039u, 0xE841D08Eu, 0x9409B0A2u, 0xF7203015u,
    0x525AB1CCu, 0x3173317Bu, 0xD74DF3F9u, 0xB464734Eu, 0x111EF297u, 0x72377220u,
    0x12813614u, 0x71A8B6A3u, 0xD4D2377Au, 0xB7FBB7CDu, 0x51C5754Fu, 0x32ECF5F8u,
    0x97967421u, 0xF4BFF496u, 0x56FAFC49u, 0x35D37CFEu, 0x90A9FD27u, 0xF3807D90u,
    0x15BEBF12u, 0x76973FA5u, 0xD3EDBE7Cu, 0xB0C43ECBu, 0xD0727AFFu, 0xB35BFA48u,
    0x16217B91u, 0x7508FB26u, 0x933639A4u, 0xF01FB913u, 0x556538CAu, 0x364CB87Du,
    0xDE0D68F3u, 0xBD24E844u, 0x185E699Du, 0x7B77E92Au, 0x9D492BA8u, 0xFE60AB1Fu,
    0x5B1A2AC6u, 0x3833AA71u, 0x5885EE45u, 0x3BAC6EF2u, 0x9ED6EF2Bu, 0xFDFF6F9Cu,
    0x1BC1AD1Eu, 0x78E82DA9u, 0xDD92AC70u, 0xBEBB2CC7u, 0x1CFE2418u, 0x7FD7A4AFu,
    0xDAAD2576u, 0xB984A5C1u, 0x5FBA6743u, 0x3C93E7F4u, 0x99E9662Du, 0xFAC0E69Au,
    0x9A76A2AEu, 0xF95F2219u, 0x5C25A3C0u, 0x3F0C2377u, 0xD932E1F5u, 0xBA1B6142u,
    0x1F61E09Bu, 0x7C48602Cu, 0xE7F120C3u, 0x84D8A074u, 0x21A221ADu, 0x428BA11Au,
    0xA4B56398u, 0xC79CE32Fu, 0x62E662F6u, 0x01CFE241u, 0x6179A675u, 0x025026C2u,
    0xA72AA71Bu, 0xC40327ACu, 0x223DE52Eu, 0x41146599u, 0xE46EE440u, 0x874764F7u,
    0x25026C28u, 0x462BEC9Fu, 0xE3516D46u, 0x8078EDF1u, 0x66462F73u, 0x056FAFC4u,
    0xA0152E1Du, 0xC33CAEAAu, 0xA38AEA9Eu, 0xC0A36A29u, 0x65D9EBF0u, 0x06F06B47u,
    0xE0CEA9C5u, 0x83E72972u, 0x269DA8ABu, 0x45B4281Cu, 0xADF5F892u, 0xCEDC7825u,
    0x6BA6F9FCu, 0x088F794Bu, 0xEEB1BBC9u, 0x8D983B7Eu, 0x28E2BAA7u, 0x4BCB3A10u,
    0x2B7D7E24u, 0x4854FE93u, 0xED2E7F4Au, 0x8E07FFFDu, 0x68393D7Fu, 0x0B10BDC8u,
    0xAE6A3C11u, 0xCD43BCA6u, 0x6F06B479u, 0x0C2F34CEu, 0xA955B517u, 0xCA7C35A0u,
    0x2C42F722u, 0x4F6B7795u, 0xEA11F64Cu, 0x893876FBu, 0xE98E32CFu, 0x8AA7B278u,
    0x2FDD33A1u, 0x4CF4B316u, 0xAACA7194u, 0xC9E3F123u, 0x6C9970FAu, 0x0FB0F04Du,
    0x73F89061u, 0x10D110D6u, 0xB5AB910Fu, 0xD68211B8u, 0x30BCD33Au, 0x5395538Du,
    0xF6EFD254u, 0x95C652E3u, 0xF57016D7u, 0x96599660u, 0x332317B9u, 0x500A970Eu,
    0xB634558Cu, 0xD51DD53Bu, 0x706754E2u, 0x134ED455u, 0xB10BDC8Au, 0xD2225C3Du,
    0x7758DDE4u, 0x14715D53u, 0xF24F9FD1u, 0x91661F66u, 0x341C9EBFu, 0x57351E08u,
    0x37835A3Cu, 0x54AADA8Bu, 0xF1D05B52u, 0x92F9DBE5u, 0x74C71967u, 0x17EE99D0u,
    0xB2941809u, 0xD1BD98BEu, 0x39FC4830u, 0x5AD5C887u, 0xFFAF495Eu, 0x9C86C9E9u,
    0x7AB80B6Bu, 0x19918BDCu, 0xBCEB0A05u, 0xDFC28AB2u, 0xBF74CE86u, 0xDC5D4E31u,
    0x7927CFE8u, 0x1A0E4F5Fu, 0xFC308DDDu, 0x9F190D6Au, 0x3A638CB3u, 0x594A0C04u,
    0xFB0F04DBu, 0x9826846Cu, 0x3D5C05B5u, 0x5E758502u, 0xB84B4780u, 0xDB62C737u,
    0x7E1846EEu, 0x1D31C659u, 0x7D87826Du, 0x1EAE02DAu, 0xBBD48303u, 0xD8FD03B4u,
    0x3EC3C136u, 0x5DEA4181u, 0xF890C058u, 0x9BB940EFu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelQueueLite: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class PixelQueueLite {
public:
    explicit PixelQueueLite(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4137717322259748141ull) >> 23) & mask_; }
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

// NodeVecShared: 3-component vector helpers.
struct NodeVecShared { float x, y, z; };
inline NodeVecShared operator+(NodeVecShared a, NodeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecShared operator-(NodeVecShared a, NodeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecShared operator*(NodeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecShared a, NodeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecShared cross(NodeVecShared a, NodeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecShared a) { return std::sqrt(dot(a, a)); }
inline NodeVecShared normalize(NodeVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecShared{0, 0, 0}; }
inline NodeVecShared lerp(NodeVecShared a, NodeVecShared b, float t) { return a + (b - a) * t; }

// CursorTableEx: reflected CRC table for polynomial 0xE62F9A6B.
static const uint32_t kCursorTableEx[256] = {
    0x00000000u, 0x7F21D5CEu, 0xFE43AB9Cu, 0x81627E52u, 0x30D863EFu, 0x4FF9B621u,
    0xCE9BC873u, 0xB1BA1DBDu, 0x61B0C7DEu, 0x1E911210u, 0x9FF36C42u, 0xE0D2B98Cu,
    0x5168A431u, 0x2E4971FFu, 0xAF2B0FADu, 0xD00ADA63u, 0xC3618FBCu, 0xBC405A72u,
    0x3D222420u, 0x4203F1EEu, 0xF3B9EC53u, 0x8C98399Du, 0x0DFA47CFu, 0x72DB9201u,
    0xA2D14862u, 0xDDF09DACu, 0x5C92E3FEu, 0x23B33630u, 0x92092B8Du, 0xED28FE43u,
    0x6C4A8011u, 0x136B55DFu, 0x4A9C2BAFu, 0x35BDFE61u, 0xB4DF8033u, 0xCBFE55FDu,
    0x7A444840u, 0x05659D8Eu, 0x8407E3DCu, 0xFB263612u, 0x2B2CEC71u, 0x540D39BFu,
    0xD56F47EDu, 0xAA4E9223u, 0x1BF48F9Eu, 0x64D55A50u, 0xE5B72402u, 0x9A96F1CCu,
    0x89FDA413u, 0xF6DC71DDu, 0x77BE0F8Fu, 0x089FDA41u, 0xB925C7FCu, 0xC6041232u,
    0x47666C60u, 0x3847B9AEu, 0xE84D63CDu, 0x976CB603u, 0x160EC851u, 0x692F1D9Fu,
    0xD8950022u, 0xA7B4D5ECu, 0x26D6ABBEu, 0x59F77E70u, 0x9538575Eu, 0xEA198290u,
    0x6B7BFCC2u, 0x145A290Cu, 0xA5E034B1u, 0xDAC1E17Fu, 0x5BA39F2Du, 0x24824AE3u,
    0xF4889080u, 0x8BA9454Eu, 0x0ACB3B1Cu, 0x75EAEED2u, 0xC450F36Fu, 0xBB7126A1u,
    0x3A1358F3u, 0x45328D3Du, 0x5659D8E2u, 0x29780D2Cu, 0xA81A737Eu, 0xD73BA6B0u,
    0x6681BB0Du, 0x19A06EC3u, 0x98C21091u, 0xE7E3C55Fu, 0x37E91F3Cu, 0x48C8CAF2u,
    0xC9AAB4A0u, 0xB68B616Eu, 0x07317CD3u, 0x7810A91Du, 0xF972D74Fu, 0x86530281u,
    0xDFA47CF1u, 0xA085A93Fu, 0x21E7D76Du, 0x5EC602A3u, 0xEF7C1F1Eu, 0x905DCAD0u,
    0x113FB482u, 0x6E1E614Cu, 0xBE14BB2Fu, 0xC1356EE1u, 0x405710B3u, 0x3F76C57Du,
    0x8ECCD8C0u, 0xF1ED0D0Eu, 0x708F735Cu, 0x0FAEA692u, 0x1CC5F34Du, 0x63E42683u,
    0xE28658D1u, 0x9DA78D1Fu, 0x2C1D90A2u, 0x533C456Cu, 0xD25E3B3Eu, 0xAD7FEEF0u,
    0x7D753493u, 0x0254E15Du, 0x83369F0Fu, 0xFC174AC1u, 0x4DAD577Cu, 0x328C82B2u,
    0xB3EEFCE0u, 0xCCCF292Eu, 0xE62F9A6Bu, 0x990E4FA5u, 0x186C31F7u, 0x674DE439u,
    0xD6F7F984u, 0xA9D62C4Au, 0x28B45218u, 0x579587D6u, 0x879F5DB5u, 0xF8BE887Bu,
    0x79DCF629u, 0x06FD23E7u, 0xB7473E5Au, 0xC866EB94u, 0x490495C6u, 0x36254008u,
    0x254E15D7u, 0x5A6FC019u, 0xDB0DBE4Bu, 0xA42C6B85u, 0x15967638u, 0x6AB7A3F6u,
    0xEBD5DDA4u, 0x94F4086Au, 0x44FED209u, 0x3BDF07C7u, 0xBABD7995u, 0xC59CAC5Bu,
    0x7426B1E6u, 0x0B076428u, 0x8A651A7Au, 0xF544CFB4u, 0xACB3B1C4u, 0xD392640Au,
    0x52F01A58u, 0x2DD1CF96u, 0x9C6BD22Bu, 0xE34A07E5u, 0x622879B7u, 0x1D09AC79u,
    0xCD03761Au, 0xB222A3D4u, 0x3340DD86u, 0x4C610848u, 0xFDDB15F5u, 0x82FAC03Bu,
    0x0398BE69u, 0x7CB96BA7u, 0x6FD23E78u, 0x10F3EBB6u, 0x919195E4u, 0xEEB0402Au,
    0x5F0A5D97u, 0x202B8859u, 0xA149F60Bu, 0xDE6823C5u, 0x0E62F9A6u, 0x71432C68u,
    0xF021523Au, 0x8F0087F4u, 0x3EBA9A49u, 0x419B4F87u, 0xC0F931D5u, 0xBFD8E41Bu,
    0x7317CD35u, 0x0C3618FBu, 0x8D5466A9u, 0xF275B367u, 0x43CFAEDAu, 0x3CEE7B14u,
    0xBD8C0546u, 0xC2ADD088u, 0x12A70AEBu, 0x6D86DF25u, 0xECE4A177u, 0x93C574B9u,
    0x227F6904u, 0x5D5EBCCAu, 0xDC3CC298u, 0xA31D1756u, 0xB0764289u, 0xCF579747u,
    0x4E35E915u, 0x31143CDBu, 0x80AE2166u, 0xFF8FF4A8u, 0x7EED8AFAu, 0x01CC5F34u,
    0xD1C68557u, 0xAEE75099u, 0x2F852ECBu, 0x50A4FB05u, 0xE11EE6B8u, 0x9E3F3376u,
    0x1F5D4D24u, 0x607C98EAu, 0x398BE69Au, 0x46AA3354u, 0xC7C84D06u, 0xB8E998C8u,
    0x09538575u, 0x767250BBu, 0xF7102EE9u, 0x8831FB27u, 0x583B2144u, 0x271AF48Au,
    0xA6788AD8u, 0xD9595F16u, 0x68E342ABu, 0x17C29765u, 0x96A0E937u, 0xE9813CF9u,
    0xFAEA6926u, 0x85CBBCE8u, 0x04A9C2BAu, 0x7B881774u, 0xCA320AC9u, 0xB513DF07u,
    0x3471A155u, 0x4B50749Bu, 0x9B5AAEF8u, 0xE47B7B36u, 0x65190564u, 0x1A38D0AAu,
    0xAB82CD17u, 0xD4A318D9u, 0x55C1668Bu, 0x2AE0B345u,
};
inline uint32_t crcCursorTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
