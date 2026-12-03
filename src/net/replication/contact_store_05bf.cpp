// src/net/replication/contact_store_05bf.cpp
// ath engine 41.30-beta -- net/replication
#include <cstring>
#include <memory>
#include <condition_variable>
#include <vector>
#include <cstdint>
#include <array>
#include <string>
#include <cstdlib>
#include <cstddef>
#include "ath/net/replica_table_03a7.h"
#include "ath/net/contact_store_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_05bf = "41.30-beta";

// SocketVecMt: 3-component vector helpers.
struct SocketVecMt { float x, y, z; };
inline SocketVecMt operator+(SocketVecMt a, SocketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecMt operator-(SocketVecMt a, SocketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecMt operator*(SocketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecMt a, SocketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecMt cross(SocketVecMt a, SocketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecMt a) { return std::sqrt(dot(a, a)); }
inline SocketVecMt normalize(SocketVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecMt{0, 0, 0}; }
inline SocketVecMt lerp(SocketVecMt a, SocketVecMt b, float t) { return a + (b - a) * t; }

// FrameActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FrameActor {
    uint64_t ping{};
    uint8_t state{};
    uint64_t health{};
    uint32_t armor{};
};
class FenceBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActor(const FrameActor* base, const FrameActor* cur, size_t count, FenceBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

// SlotActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct SlotActor {
    uint16_t score{};
    uint16_t anim{};
    uint32_t team{};
    uint32_t ping{};
    uint64_t weapon{};
    uint16_t tick{};
};
class IslandBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotActor(const SlotActor* base, const SlotActor* cur, size_t count, IslandBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
    }
    w.flush();
    return changed;
}

class BucketWriterStable {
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
class EntryReaderStable {
public:
    EntryReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputRecordShared {
    uint64_t ping{};
    int32_t flags{};
    uint16_t ammo{};
    float pitch{};
    int32_t lod{};
};
inline void write(BucketWriterStable& w, const InputRecordShared& s) {
    w.writeVarint(0xDA3F);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
}
inline bool read(EntryReaderStable& r, InputRecordShared& s) {
    if (r.readVarint() != 0xDA3Fu) return false;
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.ammo = static_cast<uint16_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.lod = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// BucketActorFast: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BucketActorFast {
    int32_t ping{};
    uint8_t health{};
    int32_t seq{};
    uint16_t stance{};
    uint64_t state{};
    uint16_t entityId{};
};
class BatchBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketActorFast(const BucketActorFast* base, const BucketActorFast* cur, size_t count, BatchBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
    }
    w.flush();
    return changed;
}

// SpanArenaSparse: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SpanArenaSparse {
public:
    explicit SpanArenaSparse(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6062107253316403927ull) >> 30) & mask_; }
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

class ChannelWriterSparse {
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
class ChannelReaderEx {
public:
    ChannelReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsgOrdered {
    uint8_t health{};
    uint64_t ammo{};
    float velY{};
    uint8_t state{};
    int32_t weapon{};
    float velZ{};
};
inline void write(ChannelWriterSparse& w, const ChunkMsgOrdered& s) {
    w.writeVarint(0xA838);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
}
inline bool read(ChannelReaderEx& r, ChunkMsgOrdered& s) {
    if (r.readVarint() != 0xA838u) return false;
    s.health = static_cast<uint8_t>(r.readBits(8));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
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
class TicketReaderLocal {
public:
    TicketReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecordMt {
    uint32_t state{};
    uint64_t health{};
    float posY{};
    float yaw{};
    uint64_t stance{};
    uint64_t armor{};
};
inline void write(ReplicaWriter& w, const VoiceRecordMt& s) {
    w.writeVarint(0x326D);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(TicketReaderLocal& r, VoiceRecordMt& s) {
    if (r.readVarint() != 0x326Du) return false;
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class EpochWriter {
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
struct HandleRecordLite {
    uint8_t tick{};
    float velX{};
    uint32_t seq{};
    float posZ{};
    uint16_t mask{};
};
inline void write(EpochWriter& w, const HandleRecordLite& s) {
    w.writeVarint(0x78EB);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
}
inline bool read(CursorReader& r, HandleRecordLite& s) {
    if (r.readVarint() != 0x78EBu) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.mask = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

class ChannelWriterMt {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorMsgEx {
    int32_t health{};
    uint16_t tick{};
    uint32_t seq{};
    uint32_t ping{};
    uint32_t flags{};
    float velY{};
    uint64_t ammo{};
    uint8_t entityId{};
};
inline void write(ChannelWriterMt& w, const CursorMsgEx& s) {
    w.writeVarint(0x8B8B);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
}
inline bool read(SlotReader& r, CursorMsgEx& s) {
    if (r.readVarint() != 0x8B8Bu) return false;
    s.health = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// ProbeEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ProbeEntity {
    uint8_t state{};
    uint16_t armor{};
    int32_t tick{};
};
class ChunkBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntity(const ProbeEntity* base, const ProbeEntity* cur, size_t count, ChunkBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
    }
    w.flush();
    return changed;
}

class VoiceWriterPacked {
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
struct CursorMsgStable {
    uint32_t ping{};
    uint16_t lod{};
    uint64_t stance{};
    float posY{};
    uint16_t anim{};
    uint64_t seq{};
    float velZ{};
    float posZ{};
    uint32_t tick{};
};
inline void write(VoiceWriterPacked& w, const CursorMsgStable& s) {
    w.writeVarint(0xD145);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
}
inline bool read(IslandReader& r, CursorMsgStable& s) {
    if (r.readVarint() != 0xD145u) return false;
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<uint16_t>(r.readBits(4));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.tick = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// EpochVecSparse: 3-component vector helpers.
struct EpochVecSparse { float x, y, z; };
inline EpochVecSparse operator+(EpochVecSparse a, EpochVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecSparse operator-(EpochVecSparse a, EpochVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecSparse operator*(EpochVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecSparse a, EpochVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecSparse cross(EpochVecSparse a, EpochVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecSparse a) { return std::sqrt(dot(a, a)); }
inline EpochVecSparse normalize(EpochVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecSparse{0, 0, 0}; }
inline EpochVecSparse lerp(EpochVecSparse a, EpochVecSparse b, float t) { return a + (b - a) * t; }

// InputQueueLinear: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class InputQueueLinear {
public:
    explicit InputQueueLinear(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8022838307858242581ull) >> 28) & mask_; }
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
class ContactReader {
public:
    ContactReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandMsgFast {
    float pitch{};
    uint8_t seq{};
    float velY{};
    uint32_t team{};
    float posX{};
};
inline void write(EntryWriter& w, const IslandMsgFast& s) {
    w.writeVarint(0xD8E4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
}
inline bool read(ContactReader& r, IslandMsgFast& s) {
    if (r.readVarint() != 0xD8E4u) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.seq = static_cast<uint8_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.team = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

} // namespace ath::net
