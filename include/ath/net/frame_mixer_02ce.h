// include/ath/net/frame_mixer_02ce.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <cstddef>
#include "ath/audio/ticket_resolver_01ef.h"

namespace ath::net {

static constexpr const char* kBuild_02ce = "41.30-beta";

// BatchHeader: wire header with sequence/ack window of 32 packets.
struct BatchHeader {
    uint16_t protocol = 0x3090;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ReplicaActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ReplicaActor {
    uint8_t seq{};
    uint32_t score{};
    uint64_t health{};
    int32_t armor{};
};
class ProbeBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaActor(const ReplicaActor* base, const ReplicaActor* cur, size_t count, ProbeBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

class ReplicaWriterStable {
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
class BatchReaderShared {
public:
    BatchReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketState {
    float velY{};
    float posZ{};
    float yaw{};
    float pitch{};
    int32_t seq{};
    int32_t anim{};
    int32_t weapon{};
};
inline void write(ReplicaWriterStable& w, const PacketState& s) {
    w.writeVarint(0x72DE);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
}
inline bool read(BatchReaderShared& r, PacketState& s) {
    if (r.readVarint() != 0x72DEu) return false;
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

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
class BoneReaderOrdered {
public:
    BoneReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorStateSparse {
    int32_t weapon{};
    float posZ{};
    uint32_t anim{};
    uint64_t mask{};
    int32_t ping{};
};
inline void write(IslandWriter& w, const CursorStateSparse& s) {
    w.writeVarint(0x3118);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
}
inline bool read(BoneReaderOrdered& r, CursorStateSparse& s) {
    if (r.readVarint() != 0x3118u) return false;
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.anim = static_cast<uint32_t>(r.readBits(16));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xFE93F0C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x58823CDBu; k = (k << 12) | (k >> 20); k *= 0x47E0B7DDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB7802FA5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x58823CDBu; t = (t << 12) | (t >> 20); t *= 0x47E0B7DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceHeader: wire header with sequence/ack window of 32 packets.
struct VoiceHeader {
    uint16_t protocol = 0xC3FB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(VoiceHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const VoiceHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class TicketWriter {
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
class BoneReader {
public:
    BoneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceStateOrdered {
    float velY{};
    int32_t anim{};
    uint32_t lod{};
    uint8_t state{};
    float posY{};
    uint32_t health{};
    uint8_t flags{};
    float posX{};
};
inline void write(TicketWriter& w, const FenceStateOrdered& s) {
    w.writeVarint(0xD47A);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
}
inline bool read(BoneReader& r, FenceStateOrdered& s) {
    if (r.readVarint() != 0xD47Au) return false;
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(16));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

enum class ChannelModeStable : uint16_t {
    Predicted = 0,
    Stalled = 2,
    Locked = 3,
    None = 12,
    Shared = 8,
    Late = 5,
    Unique = 6,
    Duplicate = 7,
    Kinematic = 32,
    Sequenced = 36,
    Resolved = 10,
    Occluded = 11,
    Idle = 24,
    Trigger = 52,
    Unreliable = 14,
    Ducked = 60,
    Visible = 16,
    Static = 34,
    Reliable = 18,
    Awake = 19,
    Acked = 20,
    Closed = 42,
    Resident = 88,
    Retired = 23,
    Muted = 25,
    Staged = 50,
    Dynamic = 26,
    Interpolated = 108,
    Sleeping = 112,
    Corrected = 29,
    Open = 120,
    Clean = 31
};
inline const char* toString(ChannelModeStable v) {
    switch (v) {
        case ChannelModeStable::Predicted: return "Predicted";
        case ChannelModeStable::Stalled: return "Stalled";
        case ChannelModeStable::Locked: return "Locked";
        case ChannelModeStable::None: return "None";
        case ChannelModeStable::Shared: return "Shared";
        case ChannelModeStable::Late: return "Late";
        case ChannelModeStable::Unique: return "Unique";
        case ChannelModeStable::Duplicate: return "Duplicate";
        case ChannelModeStable::Kinematic: return "Kinematic";
        case ChannelModeStable::Sequenced: return "Sequenced";
        case ChannelModeStable::Resolved: return "Resolved";
        case ChannelModeStable::Occluded: return "Occluded";
        case ChannelModeStable::Idle: return "Idle";
        case ChannelModeStable::Trigger: return "Trigger";
        case ChannelModeStable::Unreliable: return "Unreliable";
        case ChannelModeStable::Ducked: return "Ducked";
        case ChannelModeStable::Visible: return "Visible";
        case ChannelModeStable::Static: return "Static";
        case ChannelModeStable::Reliable: return "Reliable";
        case ChannelModeStable::Awake: return "Awake";
        case ChannelModeStable::Acked: return "Acked";
        case ChannelModeStable::Closed: return "Closed";
        case ChannelModeStable::Resident: return "Resident";
        case ChannelModeStable::Retired: return "Retired";
        case ChannelModeStable::Muted: return "Muted";
        case ChannelModeStable::Staged: return "Staged";
        case ChannelModeStable::Dynamic: return "Dynamic";
        case ChannelModeStable::Interpolated: return "Interpolated";
        case ChannelModeStable::Sleeping: return "Sleeping";
        case ChannelModeStable::Corrected: return "Corrected";
        case ChannelModeStable::Open: return "Open";
        case ChannelModeStable::Clean: return "Clean";
    }
    return "?";
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
