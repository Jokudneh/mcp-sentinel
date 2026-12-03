// include/ath/net/epoch_list_03c1.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <cstddef>
#include <condition_variable>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstdlib>

namespace ath::net {

static constexpr const char* kBuild_03c1 = "41.30-beta";

// ReplicaHeader: wire header with sequence/ack window of 16 packets.
struct ReplicaHeader {
    uint16_t protocol = 0xD87F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ReplicaHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ReplicaHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class LaneWriterStable {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkState {
    uint8_t armor{};
    int32_t flags{};
    uint32_t score{};
    uint8_t ping{};
    uint32_t seq{};
    float posZ{};
};
inline void write(LaneWriterStable& w, const ChunkState& s) {
    w.writeVarint(0xACF2);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
}
inline bool read(FenceReader& r, ChunkState& s) {
    if (r.readVarint() != 0xACF2u) return false;
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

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
class PacketReaderDense {
public:
    PacketReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint64_t entityId{};
    uint16_t team{};
    float velZ{};
    uint8_t score{};
    float posY{};
};
inline void write(ChunkWriter& w, const VoiceRecord& s) {
    w.writeVarint(0x5823);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
}
inline bool read(PacketReaderDense& r, VoiceRecord& s) {
    if (r.readVarint() != 0x5823u) return false;
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// PacketEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct PacketEntity {
    uint8_t seq{};
    int32_t health{};
    int32_t ping{};
    uint32_t entityId{};
};
class AnchorBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketEntity(const PacketEntity* base, const PacketEntity* cur, size_t count, AnchorBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
    }
    w.flush();
    return changed;
}

// FrameHeaderShared: wire header with sequence/ack window of 16 packets.
struct FrameHeaderShared {
    uint16_t protocol = 0xAAB5;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FrameHeaderShared& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeaderShared& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// InputVecDense: 3-component vector helpers.
struct InputVecDense { float x, y, z; };
inline InputVecDense operator+(InputVecDense a, InputVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecDense operator-(InputVecDense a, InputVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecDense operator*(InputVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecDense a, InputVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecDense cross(InputVecDense a, InputVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecDense a) { return std::sqrt(dot(a, a)); }
inline InputVecDense normalize(InputVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecDense{0, 0, 0}; }
inline InputVecDense lerp(InputVecDense a, InputVecDense b, float t) { return a + (b - a) * t; }

// ChunkActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ChunkActor {
    uint32_t armor{};
    uint32_t team{};
    uint32_t ping{};
    uint32_t mask{};
    uint32_t entityId{};
    uint8_t health{};
};
class EntryBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActor(const ChunkActor* base, const ChunkActor* cur, size_t count, EntryBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 4);
    }
    w.flush();
    return changed;
}

// EntryHeaderPacked: wire header with sequence/ack window of 32 packets.
struct EntryHeaderPacked {
    uint16_t protocol = 0x5B36;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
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
class PacketReader {
public:
    PacketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochRecord {
    float posZ{};
    uint8_t stance{};
    uint32_t entityId{};
    int32_t ammo{};
    uint64_t mask{};
    float velY{};
    float yaw{};
    uint32_t health{};
};
inline void write(ReplicaWriter& w, const EpochRecord& s) {
    w.writeVarint(0xAA9A);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(PacketReader& r, EpochRecord& s) {
    if (r.readVarint() != 0xAA9Au) return false;
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<uint32_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// ReplicaHeaderStable: wire header with sequence/ack window of 32 packets.
struct ReplicaHeaderStable {
    uint16_t protocol = 0x5348;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ReplicaHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ReplicaHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class BucketMode : uint16_t {
    Ducked = 0,
    Acked = 1,
    Unreliable = 4,
    Reliable = 3,
    Lost = 8,
    Authoritative = 5,
    Open = 12,
    OneShot = 28,
    Kinematic = 32,
    Static = 9,
    Awake = 10,
    Muted = 44,
    Culled = 24,
    Sleeping = 26,
    Clean = 29,
    Stalled = 15,
    Sequenced = 16,
    Closed = 68,
    Visible = 18,
    Sensor = 19,
    None = 20,
    Staged = 21,
    Ordered = 22,
    Pending = 23,
    Resident = 96,
    Interpolated = 100,
    Faded = 104,
    Looping = 108,
    Queued = 56,
    Unique = 58,
    Dynamic = 30,
    Duplicate = 31,
    Late = 33,
    Shared = 34,
    Predicted = 136,
    Streaming = 35,
    Resolved = 36,
    Retired = 148
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Acked: return "Acked";
        case BucketMode::Unreliable: return "Unreliable";
        case BucketMode::Reliable: return "Reliable";
        case BucketMode::Lost: return "Lost";
        case BucketMode::Authoritative: return "Authoritative";
        case BucketMode::Open: return "Open";
        case BucketMode::OneShot: return "OneShot";
        case BucketMode::Kinematic: return "Kinematic";
        case BucketMode::Static: return "Static";
        case BucketMode::Awake: return "Awake";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Culled: return "Culled";
        case BucketMode::Sleeping: return "Sleeping";
        case BucketMode::Clean: return "Clean";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Closed: return "Closed";
        case BucketMode::Visible: return "Visible";
        case BucketMode::Sensor: return "Sensor";
        case BucketMode::None: return "None";
        case BucketMode::Staged: return "Staged";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Pending: return "Pending";
        case BucketMode::Resident: return "Resident";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Faded: return "Faded";
        case BucketMode::Looping: return "Looping";
        case BucketMode::Queued: return "Queued";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Dynamic: return "Dynamic";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Late: return "Late";
        case BucketMode::Shared: return "Shared";
        case BucketMode::Predicted: return "Predicted";
        case BucketMode::Streaming: return "Streaming";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::Retired: return "Retired";
    }
    return "?";
}

// PacketTableDense: reflected CRC table for polynomial 0x3602B94B.
static const uint32_t kPacketTableDense[256] = {
    0x00000000u, 0x03D42403u, 0x07A84806u, 0x047C6C05u, 0x0F50900Cu, 0x0C84B40Fu,
    0x08F8D80Au, 0x0B2CFC09u, 0x1EA12018u, 0x1D75041Bu, 0x1909681Eu, 0x1ADD4C1Du,
    0x11F1B014u, 0x12259417u, 0x1659F812u, 0x158DDC11u, 0x3D424030u, 0x3E966433u,
    0x3AEA0836u, 0x393E2C35u, 0x3212D03Cu, 0x31C6F43Fu, 0x35BA983Au, 0x366EBC39u,
    0x23E36028u, 0x2037442Bu, 0x244B282Eu, 0x279F0C2Du, 0x2CB3F024u, 0x2F67D427u,
    0x2B1BB822u, 0x28CF9C21u, 0x1681F2F7u, 0x1555D6F4u, 0x1129BAF1u, 0x12FD9EF2u,
    0x19D162FBu, 0x1A0546F8u, 0x1E792AFDu, 0x1DAD0EFEu, 0x0820D2EFu, 0x0BF4F6ECu,
    0x0F889AE9u, 0x0C5CBEEAu, 0x077042E3u, 0x04A466E0u, 0x00D80AE5u, 0x030C2EE6u,
    0x2BC3B2C7u, 0x281796C4u, 0x2C6BFAC1u, 0x2FBFDEC2u, 0x249322CBu, 0x274706C8u,
    0x233B6ACDu, 0x20EF4ECEu, 0x356292DFu, 0x36B6B6DCu, 0x32CADAD9u, 0x311EFEDAu,
    0x3A3202D3u, 0x39E626D0u, 0x3D9A4AD5u, 0x3E4E6ED6u, 0x2D03E5EEu, 0x2ED7C1EDu,
    0x2AABADE8u, 0x297F89EBu, 0x225375E2u, 0x218751E1u, 0x25FB3DE4u, 0x262F19E7u,
    0x33A2C5F6u, 0x3076E1F5u, 0x340A8DF0u, 0x37DEA9F3u, 0x3CF255FAu, 0x3F2671F9u,
    0x3B5A1DFCu, 0x388E39FFu, 0x1041A5DEu, 0x139581DDu, 0x17E9EDD8u, 0x143DC9DBu,
    0x1F1135D2u, 0x1CC511D1u, 0x18B97DD4u, 0x1B6D59D7u, 0x0EE085C6u, 0x0D34A1C5u,
    0x0948CDC0u, 0x0A9CE9C3u, 0x01B015CAu, 0x026431C9u, 0x06185DCCu, 0x05CC79CFu,
    0x3B821719u, 0x3856331Au, 0x3C2A5F1Fu, 0x3FFE7B1Cu, 0x34D28715u, 0x3706A316u,
    0x337ACF13u, 0x30AEEB10u, 0x25233701u, 0x26F71302u, 0x228B7F07u, 0x215F5B04u,
    0x2A73A70Du, 0x29A7830Eu, 0x2DDBEF0Bu, 0x2E0FCB08u, 0x06C05729u, 0x0514732Au,
    0x01681F2Fu, 0x02BC3B2Cu, 0x0990C725u, 0x0A44E326u, 0x0E388F23u, 0x0DECAB20u,
    0x18617731u, 0x1BB55332u, 0x1FC93F37u, 0x1C1D1B34u, 0x1731E73Du, 0x14E5C33Eu,
    0x1099AF3Bu, 0x134D8B38u, 0x3602B94Bu, 0x35D69D48u, 0x31AAF14Du, 0x327ED54Eu,
    0x39522947u, 0x3A860D44u, 0x3EFA6141u, 0x3D2E4542u, 0x28A39953u, 0x2B77BD50u,
    0x2F0BD155u, 0x2CDFF556u, 0x27F3095Fu, 0x24272D5Cu, 0x205B4159u, 0x238F655Au,
    0x0B40F97Bu, 0x0894DD78u, 0x0CE8B17Du, 0x0F3C957Eu, 0x04106977u, 0x07C44D74u,
    0x03B82171u, 0x006C0572u, 0x15E1D963u, 0x1635FD60u, 0x12499165u, 0x119DB566u,
    0x1AB1496Fu, 0x19656D6Cu, 0x1D190169u, 0x1ECD256Au, 0x20834BBCu, 0x23576FBFu,
    0x272B03BAu, 0x24FF27B9u, 0x2FD3DBB0u, 0x2C07FFB3u, 0x287B93B6u, 0x2BAFB7B5u,
    0x3E226BA4u, 0x3DF64FA7u, 0x398A23A2u, 0x3A5E07A1u, 0x3172FBA8u, 0x32A6DFABu,
    0x36DAB3AEu, 0x350E97ADu, 0x1DC10B8Cu, 0x1E152F8Fu, 0x1A69438Au, 0x19BD6789u,
    0x12919B80u, 0x1145BF83u, 0x1539D386u, 0x16EDF785u, 0x03602B94u, 0x00B40F97u,
    0x04C86392u, 0x071C4791u, 0x0C30BB98u, 0x0FE49F9Bu, 0x0B98F39Eu, 0x084CD79Du,
    0x1B015CA5u, 0x18D578A6u, 0x1CA914A3u, 0x1F7D30A0u, 0x1451CCA9u, 0x1785E8AAu,
    0x13F984AFu, 0x102DA0ACu, 0x05A07CBDu, 0x067458BEu, 0x020834BBu, 0x01DC10B8u,
    0x0AF0ECB1u, 0x0924C8B2u, 0x0D58A4B7u, 0x0E8C80B4u, 0x26431C95u, 0x25973896u,
    0x21EB5493u, 0x223F7090u, 0x29138C99u, 0x2AC7A89Au, 0x2EBBC49Fu, 0x2D6FE09Cu,
    0x38E23C8Du, 0x3B36188Eu, 0x3F4A748Bu, 0x3C9E5088u, 0x37B2AC81u, 0x34668882u,
    0x301AE487u, 0x33CEC084u, 0x0D80AE52u, 0x0E548A51u, 0x0A28E654u, 0x09FCC257u,
    0x02D03E5Eu, 0x01041A5Du, 0x05787658u, 0x06AC525Bu, 0x13218E4Au, 0x10F5AA49u,
    0x1489C64Cu, 0x175DE24Fu, 0x1C711E46u, 0x1FA53A45u, 0x1BD95640u, 0x180D7243u,
    0x30C2EE62u, 0x3316CA61u, 0x376AA664u, 0x34BE8267u, 0x3F927E6Eu, 0x3C465A6Du,
    0x383A3668u, 0x3BEE126Bu, 0x2E63CE7Au, 0x2DB7EA79u, 0x29CB867Cu, 0x2A1FA27Fu,
    0x21335E76u, 0x22E77A75u, 0x269B1670u, 0x254F3273u,
};
inline uint32_t crcPacketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceActorSparse: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FenceActorSparse {
    int32_t ammo{};
    uint16_t state{};
    uint8_t anim{};
    uint64_t team{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActorSparse(const FenceActorSparse* base, const FenceActorSparse* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
