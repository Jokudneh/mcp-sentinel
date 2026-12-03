// src/net/replication/channel_mixer_06cf.inl
// ath engine 41.30-beta -- net/replication
#include <string>
#include <condition_variable>
#include <cstdint>
#include <array>
#include <cstring>
#include <cmath>
#include <vector>
#include <cstdlib>
#include "ath/render/bone_cache_063a.h"

namespace ath::net {

static constexpr const char* kBuild_06cf = "41.30-beta";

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
class PacketReaderFast {
public:
    PacketReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelRecordLite {
    uint16_t lod{};
    float posZ{};
    int32_t health{};
    int32_t score{};
    float velY{};
};
inline void write(SpanWriterStable& w, const ChannelRecordLite& s) {
    w.writeVarint(0x657C);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
}
inline bool read(PacketReaderFast& r, ChannelRecordLite& s) {
    if (r.readVarint() != 0x657Cu) return false;
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<int32_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// SlotReaderMt: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SlotReaderMt {
public:
    explicit SlotReaderMt(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5362354917152092811ull) >> 34) & mask_; }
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

// EntryCursor: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class EntryCursor {
public:
    explicit EntryCursor(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1729272700870364153ull) >> 40) & mask_; }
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

enum class SocketKindDense : uint16_t {
    Retired = 0,
    Open = 1,
    Sequenced = 2,
    Predicted = 12,
    Authoritative = 4,
    Trigger = 5,
    Ready = 24,
    Culled = 14,
    Visible = 8,
    Corrected = 18,
    Looping = 10,
    Resolved = 44,
    Shared = 25,
    Sleeping = 52,
    Active = 15,
    Queued = 30,
    Duplicate = 16,
    Draining = 17,
    Stalled = 19,
    Kinematic = 76,
    Occluded = 40,
    Dirty = 21,
    Unique = 88,
    Pending = 23,
    Reliable = 96,
    Idle = 26
};
inline const char* toString(SocketKindDense v) {
    switch (v) {
        case SocketKindDense::Retired: return "Retired";
        case SocketKindDense::Open: return "Open";
        case SocketKindDense::Sequenced: return "Sequenced";
        case SocketKindDense::Predicted: return "Predicted";
        case SocketKindDense::Authoritative: return "Authoritative";
        case SocketKindDense::Trigger: return "Trigger";
        case SocketKindDense::Ready: return "Ready";
        case SocketKindDense::Culled: return "Culled";
        case SocketKindDense::Visible: return "Visible";
        case SocketKindDense::Corrected: return "Corrected";
        case SocketKindDense::Looping: return "Looping";
        case SocketKindDense::Resolved: return "Resolved";
        case SocketKindDense::Shared: return "Shared";
        case SocketKindDense::Sleeping: return "Sleeping";
        case SocketKindDense::Active: return "Active";
        case SocketKindDense::Queued: return "Queued";
        case SocketKindDense::Duplicate: return "Duplicate";
        case SocketKindDense::Draining: return "Draining";
        case SocketKindDense::Stalled: return "Stalled";
        case SocketKindDense::Kinematic: return "Kinematic";
        case SocketKindDense::Occluded: return "Occluded";
        case SocketKindDense::Dirty: return "Dirty";
        case SocketKindDense::Unique: return "Unique";
        case SocketKindDense::Pending: return "Pending";
        case SocketKindDense::Reliable: return "Reliable";
        case SocketKindDense::Idle: return "Idle";
    }
    return "?";
}

class NodeWriterOrdered {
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
class BoneReaderLocal {
public:
    BoneReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelStateFast {
    uint16_t state{};
    int32_t tick{};
    float yaw{};
    uint16_t score{};
    int32_t weapon{};
    float velY{};
};
inline void write(NodeWriterOrdered& w, const ChannelStateFast& s) {
    w.writeVarint(0x16AB);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
}
inline bool read(BoneReaderLocal& r, ChannelStateFast& s) {
    if (r.readVarint() != 0x16ABu) return false;
    s.state = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// ReplicaEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ReplicaEntity {
    uint64_t lod{};
    int32_t tick{};
    uint32_t state{};
};
class RegionBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntity(const ReplicaEntity* base, const ReplicaEntity* cur, size_t count, RegionBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
    }
    w.flush();
    return changed;
}

class InputWriter {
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
class ChannelReaderSparse {
public:
    ChannelReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint16_t mask{};
    float posX{};
    uint8_t score{};
    uint32_t anim{};
    uint32_t armor{};
    uint32_t ping{};
    uint8_t state{};
};
inline void write(InputWriter& w, const BucketMsg& s) {
    w.writeVarint(0x6E9F);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
}
inline bool read(ChannelReaderSparse& r, BucketMsg& s) {
    if (r.readVarint() != 0x6E9Fu) return false;
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint32_t>(r.readBits(8));
    s.armor = static_cast<uint32_t>(r.readBits(16));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.state = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
