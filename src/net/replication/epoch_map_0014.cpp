// src/net/replication/epoch_map_0014.cpp
// ath engine 41.30-beta -- net/replication
#include <vector>
#include <cstring>
#include <cstdint>
#include <string>
#include <utility>
#include <functional>
#include <cstdlib>
#include "ath/ui/node_codec_0007.h"

namespace ath::net {

static constexpr const char* kBuild_0014 = "41.30-beta";

class VoiceWriterLinear {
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
struct InputRecord {
    uint64_t mask{};
    float posZ{};
    uint64_t armor{};
    float pitch{};
    uint8_t state{};
    int32_t flags{};
    uint8_t team{};
    uint64_t seq{};
};
inline void write(VoiceWriterLinear& w, const InputRecord& s) {
    w.writeVarint(0x93CC);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
}
inline bool read(IslandReader& r, InputRecord& s) {
    if (r.readVarint() != 0x93CCu) return false;
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

enum class NodeModeMt : uint16_t {
    Locked = 0,
    Resolved = 1,
    Unique = 8,
    Faded = 3,
    Evicted = 16,
    Clean = 20,
    Muted = 12,
    Static = 14,
    Kinematic = 32,
    Interpolated = 36,
    Reliable = 10,
    Sensor = 44,
    Ready = 13,
    Retired = 15,
    Culled = 17,
    Pending = 60,
    Shared = 18,
    Visible = 34,
    Duplicate = 19,
    Draining = 21,
    Ducked = 22,
    Looping = 23,
    Trigger = 88,
    Occluded = 46,
    Ordered = 24,
    Streaming = 50,
    Awake = 104,
    Idle = 108,
    Unreliable = 28,
    Staged = 58
};
inline const char* toString(NodeModeMt v) {
    switch (v) {
        case NodeModeMt::Locked: return "Locked";
        case NodeModeMt::Resolved: return "Resolved";
        case NodeModeMt::Unique: return "Unique";
        case NodeModeMt::Faded: return "Faded";
        case NodeModeMt::Evicted: return "Evicted";
        case NodeModeMt::Clean: return "Clean";
        case NodeModeMt::Muted: return "Muted";
        case NodeModeMt::Static: return "Static";
        case NodeModeMt::Kinematic: return "Kinematic";
        case NodeModeMt::Interpolated: return "Interpolated";
        case NodeModeMt::Reliable: return "Reliable";
        case NodeModeMt::Sensor: return "Sensor";
        case NodeModeMt::Ready: return "Ready";
        case NodeModeMt::Retired: return "Retired";
        case NodeModeMt::Culled: return "Culled";
        case NodeModeMt::Pending: return "Pending";
        case NodeModeMt::Shared: return "Shared";
        case NodeModeMt::Visible: return "Visible";
        case NodeModeMt::Duplicate: return "Duplicate";
        case NodeModeMt::Draining: return "Draining";
        case NodeModeMt::Ducked: return "Ducked";
        case NodeModeMt::Looping: return "Looping";
        case NodeModeMt::Trigger: return "Trigger";
        case NodeModeMt::Occluded: return "Occluded";
        case NodeModeMt::Ordered: return "Ordered";
        case NodeModeMt::Streaming: return "Streaming";
        case NodeModeMt::Awake: return "Awake";
        case NodeModeMt::Idle: return "Idle";
        case NodeModeMt::Unreliable: return "Unreliable";
        case NodeModeMt::Staged: return "Staged";
    }
    return "?";
}

class PixelWriter {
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
struct RegionMsgFast {
    uint16_t stance{};
    float yaw{};
    float velX{};
    uint64_t ammo{};
    int32_t team{};
    float velY{};
    uint64_t entityId{};
};
inline void write(PixelWriter& w, const RegionMsgFast& s) {
    w.writeVarint(0x141B);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(TileReader& r, RegionMsgFast& s) {
    if (r.readVarint() != 0x141Bu) return false;
    s.stance = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// PacketActorOrdered: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct PacketActorOrdered {
    uint16_t flags{};
    int32_t lod{};
    uint16_t armor{};
    uint16_t mask{};
    uint32_t team{};
};
class ShardBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketActorOrdered(const PacketActorOrdered* base, const PacketActorOrdered* cur, size_t count, ShardBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

class PacketWriterDense {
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
class ShardReaderOrdered {
public:
    ShardReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactMsgSparse {
    uint64_t armor{};
    float velY{};
    float posZ{};
    float pitch{};
    uint32_t lod{};
    uint16_t stance{};
};
inline void write(PacketWriterDense& w, const ContactMsgSparse& s) {
    w.writeVarint(0xE224);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
}
inline bool read(ShardReaderOrdered& r, ContactMsgSparse& s) {
    if (r.readVarint() != 0xE224u) return false;
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.stance = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// ReplicaEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ReplicaEntity {
    uint8_t stance{};
    int32_t entityId{};
    uint64_t ammo{};
    uint16_t tick{};
    uint64_t score{};
    int32_t armor{};
};
class BatchBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntity(const ReplicaEntity* base, const ReplicaEntity* cur, size_t count, BatchBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

// ShardActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ShardActor {
    int32_t team{};
    uint32_t weapon{};
    uint64_t armor{};
    uint32_t health{};
};
class CursorBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardActor(const ShardActor* base, const ShardActor* cur, size_t count, CursorBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
