// src/net/replication/span_arena_0592.cpp
// ath engine 41.30-beta -- net/replication
#include <mutex>
#include <memory>
#include <utility>
#include <cstdlib>
#include <functional>

namespace ath::net {

static constexpr const char* kBuild_0592 = "41.30-beta";

class RegionWriter {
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
class PixelReader {
public:
    PixelReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerRecordStable {
    uint16_t anim{};
    float yaw{};
    uint8_t flags{};
    int32_t seq{};
    int32_t armor{};
    float posY{};
};
inline void write(RegionWriter& w, const LayerRecordStable& s) {
    w.writeVarint(0x87E5);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
}
inline bool read(PixelReader& r, LayerRecordStable& s) {
    if (r.readVarint() != 0x87E5u) return false;
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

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
class ReplicaReader {
public:
    ReplicaReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    float velX{};
    uint16_t seq{};
    uint32_t armor{};
    uint16_t anim{};
    float posX{};
    int32_t health{};
    uint16_t team{};
};
inline void write(ChunkWriter& w, const BoneMsg& s) {
    w.writeVarint(0xFACA);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
}
inline bool read(ReplicaReader& r, BoneMsg& s) {
    if (r.readVarint() != 0xFACAu) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.armor = static_cast<uint32_t>(r.readBits(32));
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

enum class EpochKind : uint16_t {
    Acked = 0,
    Corrected = 1,
    OneShot = 2,
    Resolved = 6,
    Ordered = 4,
    Resident = 20,
    Kinematic = 7,
    Locked = 8,
    Staged = 9,
    Streaming = 18,
    Predicted = 21,
    Muted = 22,
    Active = 12,
    Late = 13,
    Unique = 56,
    Stalled = 15,
    Ready = 64,
    Awake = 17,
    Interpolated = 19,
    Sequenced = 38,
    Closed = 40,
    Sleeping = 23,
    Queued = 24
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Acked: return "Acked";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Resident: return "Resident";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Active: return "Active";
        case EpochKind::Late: return "Late";
        case EpochKind::Unique: return "Unique";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Queued: return "Queued";
    }
    return "?";
}

class RegionWriterPacked {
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
struct BoneStateMt {
    float posX{};
    float velY{};
    int32_t team{};
    float velZ{};
    float yaw{};
    int32_t flags{};
};
inline void write(RegionWriterPacked& w, const BoneStateMt& s) {
    w.writeVarint(0x0844);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
}
inline bool read(TileReader& r, BoneStateMt& s) {
    if (r.readVarint() != 0x0844u) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.team = static_cast<int32_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.flags = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

// AnchorActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct AnchorActor {
    uint16_t mask{};
    uint64_t score{};
    int32_t anim{};
    uint32_t armor{};
    uint64_t weapon{};
};
class LaneBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaAnchorActor(const AnchorActor* base, const AnchorActor* cur, size_t count, LaneBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// VoiceReaderSparse: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class VoiceReaderSparse {
public:
    explicit VoiceReaderSparse(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6813918018078403341ull) >> 20) & mask_; }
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

// NodeEntityEx: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct NodeEntityEx {
    uint8_t weapon{};
    uint8_t ping{};
    uint32_t state{};
    int32_t score{};
    uint64_t stance{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeEntityEx(const NodeEntityEx* base, const NodeEntityEx* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
}

// BucketBufferPacked: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BucketBufferPacked {
public:
    explicit BucketBufferPacked(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7996983425416186969ull) >> 26) & mask_; }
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

// ChannelEntityStable: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ChannelEntityStable {
    uint64_t ammo{};
    int32_t mask{};
    uint16_t seq{};
};
class CellBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChannelEntityStable(const ChannelEntityStable* base, const ChannelEntityStable* cur, size_t count, CellBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
    }
    w.flush();
    return changed;
}

// FrameSamplerLinear: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class FrameSamplerLinear {
public:
    explicit FrameSamplerLinear(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2651910793531043549ull) >> 28) & mask_; }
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

// EpochArena: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class EpochArena {
public:
    explicit EpochArena(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6599388763931341045ull) >> 40) & mask_; }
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

// BucketRegistry: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class BucketRegistry {
public:
    explicit BucketRegistry(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7806085248975149489ull) >> 38) & mask_; }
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

// CellEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct CellEntity {
    uint8_t mask{};
    uint8_t seq{};
    uint64_t health{};
    uint32_t armor{};
};
class TicketBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntity(const CellEntity* base, const CellEntity* cur, size_t count, TicketBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
