// src/net/transport/lane_tree_056c.cpp
// ath engine 41.30-beta -- net/transport
#include <atomic>
#include <string>
#include <thread>
#include <vector>
#include <array>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <mutex>
#include "ath/audio/island_cache_09fe.h"

namespace ath::net {

static constexpr const char* kBuild_056c = "41.30-beta";

class BatchWriterStable {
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
class BucketReader {
public:
    BucketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint16_t armor{};
    uint8_t weapon{};
    float pitch{};
    uint8_t flags{};
    uint8_t anim{};
    float yaw{};
    int32_t seq{};
    uint32_t health{};
    float velY{};
};
inline void write(BatchWriterStable& w, const VoiceRecord& s) {
    w.writeVarint(0xC4AD);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
}
inline bool read(BucketReader& r, VoiceRecord& s) {
    if (r.readVarint() != 0xC4ADu) return false;
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.flags = static_cast<uint8_t>(r.readBits(8));
    s.anim = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

// BucketTreeLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketTreeLinear {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeHeaderFast: wire header with sequence/ack window of 32 packets.
struct NodeHeaderFast {
    uint16_t protocol = 0xE6C1;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(NodeHeaderFast& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const NodeHeaderFast& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SocketHeaderDense: wire header with sequence/ack window of 16 packets.
struct SocketHeaderDense {
    uint16_t protocol = 0xA1EE;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SocketHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SocketHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EntryHeaderLocal: wire header with sequence/ack window of 16 packets.
struct EntryHeaderLocal {
    uint16_t protocol = 0x0A8E;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EpochHeaderSparse: wire header with sequence/ack window of 16 packets.
struct EpochHeaderSparse {
    uint16_t protocol = 0x7682;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderSparse& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderSparse& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BoneWriterStable {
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
class HandleReaderStable {
public:
    HandleReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochRecordPacked {
    float posZ{};
    float posY{};
    uint64_t flags{};
    uint64_t mask{};
    uint8_t armor{};
    float yaw{};
    uint16_t ping{};
    float velX{};
};
inline void write(BoneWriterStable& w, const EpochRecordPacked& s) {
    w.writeVarint(0x0CDC);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
}
inline bool read(HandleReaderStable& r, EpochRecordPacked& s) {
    if (r.readVarint() != 0x0CDCu) return false;
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.ping = static_cast<uint16_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

enum class TileKind : uint16_t {
    Late = 0,
    Corrected = 2,
    Resolved = 3,
    Sleeping = 6,
    Trigger = 4,
    None = 20,
    Ready = 7,
    Muted = 8,
    Occluded = 32,
    Duplicate = 9,
    Interpolated = 40,
    Looping = 11,
    Locked = 48,
    Pending = 26,
    Staged = 28,
    Sequenced = 15,
    Closed = 16,
    Resident = 17,
    Faded = 18,
    Authoritative = 19,
    Shared = 21,
    Kinematic = 22,
    Predicted = 88,
    Sensor = 23
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Late: return "Late";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Resolved: return "Resolved";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Trigger: return "Trigger";
        case TileKind::None: return "None";
        case TileKind::Ready: return "Ready";
        case TileKind::Muted: return "Muted";
        case TileKind::Occluded: return "Occluded";
        case TileKind::Duplicate: return "Duplicate";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Looping: return "Looping";
        case TileKind::Locked: return "Locked";
        case TileKind::Pending: return "Pending";
        case TileKind::Staged: return "Staged";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Closed: return "Closed";
        case TileKind::Resident: return "Resident";
        case TileKind::Faded: return "Faded";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Shared: return "Shared";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Predicted: return "Predicted";
        case TileKind::Sensor: return "Sensor";
    }
    return "?";
}

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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
class BatchReaderMt {
public:
    BatchReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecordShared {
    uint8_t score{};
    float posY{};
    int32_t weapon{};
    int32_t armor{};
    uint8_t anim{};
    float velX{};
    uint8_t lod{};
};
inline void write(ReplicaWriter& w, const VoiceRecordShared& s) {
    w.writeVarint(0x16EC);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(BatchReaderMt& r, VoiceRecordShared& s) {
    if (r.readVarint() != 0x16ECu) return false;
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.armor = static_cast<int32_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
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
class ChunkReaderFast {
public:
    ChunkReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputMsgLite {
    uint64_t weapon{};
    float posY{};
    float velX{};
    uint32_t mask{};
    uint16_t team{};
};
inline void write(VoiceWriterPacked& w, const InputMsgLite& s) {
    w.writeVarint(0xD98A);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(ChunkReaderFast& r, InputMsgLite& s) {
    if (r.readVarint() != 0xD98Au) return false;
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// CursorHeader: wire header with sequence/ack window of 16 packets.
struct CursorHeader {
    uint16_t protocol = 0x7DBC;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(CursorHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CursorHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PacketHeaderStable: wire header with sequence/ack window of 16 packets.
struct PacketHeaderStable {
    uint16_t protocol = 0xE254;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PacketHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PacketHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BoneWriter {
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
class ShardReader {
public:
    ShardReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneRecordStable {
    uint32_t ping{};
    uint32_t mask{};
    float yaw{};
    uint8_t armor{};
    int32_t flags{};
    uint64_t weapon{};
    float posX{};
};
inline void write(BoneWriter& w, const BoneRecordStable& s) {
    w.writeVarint(0x8F1F);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
}
inline bool read(ShardReader& r, BoneRecordStable& s) {
    if (r.readVarint() != 0x8F1Fu) return false;
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// FrameHeaderFast: wire header with sequence/ack window of 32 packets.
struct FrameHeaderFast {
    uint16_t protocol = 0xBA5A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FrameHeaderFast& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeaderFast& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class ShardWriter {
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
class ChannelReader {
public:
    ChannelReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotMsg {
    uint32_t state{};
    uint32_t health{};
    float velZ{};
    uint16_t weapon{};
    uint16_t seq{};
    float posZ{};
    int32_t flags{};
    uint32_t team{};
};
inline void write(ShardWriter& w, const SlotMsg& s) {
    w.writeVarint(0xEC15);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(ChannelReader& r, SlotMsg& s) {
    if (r.readVarint() != 0xEC15u) return false;
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.team = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class BoneWriterEx {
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
struct TileRecordStable {
    uint64_t state{};
    uint16_t armor{};
    float posZ{};
    float yaw{};
    float posX{};
};
inline void write(BoneWriterEx& w, const TileRecordStable& s) {
    w.writeVarint(0x61FF);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
}
inline bool read(PixelReader& r, TileRecordStable& s) {
    if (r.readVarint() != 0x61FFu) return false;
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

enum class GlyphMode : uint16_t {
    Kinematic = 0,
    Locked = 1,
    Shared = 8,
    Unreliable = 3,
    Clean = 4,
    Ready = 5,
    Interpolated = 6,
    Authoritative = 7,
    Pending = 32,
    Resident = 9,
    Dynamic = 40,
    Streaming = 11,
    Corrected = 12,
    Resolved = 52,
    Muted = 14,
    Visible = 30,
    Stalled = 16,
    Occluded = 34,
    Evicted = 18,
    Trigger = 38,
    None = 20,
    Awake = 21,
    Staged = 22,
    Lost = 23,
    Sequenced = 24,
    Duplicate = 25,
    Retired = 26,
    Looping = 54,
    Closed = 28,
    Reliable = 58,
    Dirty = 31,
    Ducked = 33
};
inline const char* toString(GlyphMode v) {
    switch (v) {
        case GlyphMode::Kinematic: return "Kinematic";
        case GlyphMode::Locked: return "Locked";
        case GlyphMode::Shared: return "Shared";
        case GlyphMode::Unreliable: return "Unreliable";
        case GlyphMode::Clean: return "Clean";
        case GlyphMode::Ready: return "Ready";
        case GlyphMode::Interpolated: return "Interpolated";
        case GlyphMode::Authoritative: return "Authoritative";
        case GlyphMode::Pending: return "Pending";
        case GlyphMode::Resident: return "Resident";
        case GlyphMode::Dynamic: return "Dynamic";
        case GlyphMode::Streaming: return "Streaming";
        case GlyphMode::Corrected: return "Corrected";
        case GlyphMode::Resolved: return "Resolved";
        case GlyphMode::Muted: return "Muted";
        case GlyphMode::Visible: return "Visible";
        case GlyphMode::Stalled: return "Stalled";
        case GlyphMode::Occluded: return "Occluded";
        case GlyphMode::Evicted: return "Evicted";
        case GlyphMode::Trigger: return "Trigger";
        case GlyphMode::None: return "None";
        case GlyphMode::Awake: return "Awake";
        case GlyphMode::Staged: return "Staged";
        case GlyphMode::Lost: return "Lost";
        case GlyphMode::Sequenced: return "Sequenced";
        case GlyphMode::Duplicate: return "Duplicate";
        case GlyphMode::Retired: return "Retired";
        case GlyphMode::Looping: return "Looping";
        case GlyphMode::Closed: return "Closed";
        case GlyphMode::Reliable: return "Reliable";
        case GlyphMode::Dirty: return "Dirty";
        case GlyphMode::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashGlyphMixFast(const void* data, size_t n, uint32_t seed = 0x000D3A57u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA3EBE8D5u; k = (k << 15) | (k >> 17); k *= 0x39CD6159u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8EF7A771u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA3EBE8D5u; t = (t << 15) | (t >> 17); t *= 0x39CD6159u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellReaderFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class CellReaderFast {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeHeader: wire header with sequence/ack window of 16 packets.
struct ProbeHeader {
    uint16_t protocol = 0x5BF2;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ProbeHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ProbeHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
