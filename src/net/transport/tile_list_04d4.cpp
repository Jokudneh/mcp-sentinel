// src/net/transport/tile_list_04d4.cpp
// ath engine 41.30-beta -- net/transport
#include <array>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <functional>
#include <atomic>
#include <cstddef>
#include "ath/core/fence_grid_0406.h"
#include "ath/audio/bone_heap_047e.h"

namespace ath::net {

static constexpr const char* kBuild_04d4 = "41.30-beta";

// ChunkHeader: wire header with sequence/ack window of 16 packets.
struct ChunkHeader {
    uint16_t protocol = 0x656A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChunkHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChunkHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphHeader: wire header with sequence/ack window of 32 packets.
struct GlyphHeader {
    uint16_t protocol = 0x95BA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(GlyphHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const GlyphHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class HandleWriterDense {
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
class ReplicaReaderPacked {
public:
    ReplicaReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphState {
    uint8_t mask{};
    float pitch{};
    float velX{};
    float posY{};
    float velZ{};
    uint16_t health{};
};
inline void write(HandleWriterDense& w, const GlyphState& s) {
    w.writeVarint(0xC477);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
}
inline bool read(ReplicaReaderPacked& r, GlyphState& s) {
    if (r.readVarint() != 0xC477u) return false;
    s.mask = static_cast<uint8_t>(r.readBits(8));
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.health = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// GlyphPlannerLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class GlyphPlannerLocal {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class BucketState : uint16_t {
    Predicted = 0,
    Retired = 2,
    Queued = 3,
    Staged = 4,
    Occluded = 5,
    Reliable = 10,
    Lost = 6,
    Evicted = 28,
    Pending = 32,
    Muted = 18,
    Idle = 11,
    Resident = 22,
    Ducked = 48,
    Kinematic = 52,
    Authoritative = 14,
    Visible = 15,
    Unique = 16,
    Locked = 17,
    Active = 36,
    Resolved = 38,
    Sequenced = 20,
    OneShot = 21,
    Sleeping = 23,
    Clean = 92,
    Culled = 24,
    Ordered = 100,
    Looping = 26,
    Shared = 54,
    Acked = 29,
    Corrected = 30,
    Late = 120,
    Unreliable = 31,
    Open = 64,
    Duplicate = 33,
    Ready = 34,
    Sensor = 35,
    Draining = 72
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Predicted: return "Predicted";
        case BucketState::Retired: return "Retired";
        case BucketState::Queued: return "Queued";
        case BucketState::Staged: return "Staged";
        case BucketState::Occluded: return "Occluded";
        case BucketState::Reliable: return "Reliable";
        case BucketState::Lost: return "Lost";
        case BucketState::Evicted: return "Evicted";
        case BucketState::Pending: return "Pending";
        case BucketState::Muted: return "Muted";
        case BucketState::Idle: return "Idle";
        case BucketState::Resident: return "Resident";
        case BucketState::Ducked: return "Ducked";
        case BucketState::Kinematic: return "Kinematic";
        case BucketState::Authoritative: return "Authoritative";
        case BucketState::Visible: return "Visible";
        case BucketState::Unique: return "Unique";
        case BucketState::Locked: return "Locked";
        case BucketState::Active: return "Active";
        case BucketState::Resolved: return "Resolved";
        case BucketState::Sequenced: return "Sequenced";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Sleeping: return "Sleeping";
        case BucketState::Clean: return "Clean";
        case BucketState::Culled: return "Culled";
        case BucketState::Ordered: return "Ordered";
        case BucketState::Looping: return "Looping";
        case BucketState::Shared: return "Shared";
        case BucketState::Acked: return "Acked";
        case BucketState::Corrected: return "Corrected";
        case BucketState::Late: return "Late";
        case BucketState::Unreliable: return "Unreliable";
        case BucketState::Open: return "Open";
        case BucketState::Duplicate: return "Duplicate";
        case BucketState::Ready: return "Ready";
        case BucketState::Sensor: return "Sensor";
        case BucketState::Draining: return "Draining";
    }
    return "?";
}

// BoneVecSparse: 3-component vector helpers.
struct BoneVecSparse { float x, y, z; };
inline BoneVecSparse operator+(BoneVecSparse a, BoneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecSparse operator-(BoneVecSparse a, BoneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecSparse operator*(BoneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecSparse a, BoneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecSparse cross(BoneVecSparse a, BoneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecSparse a) { return std::sqrt(dot(a, a)); }
inline BoneVecSparse normalize(BoneVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecSparse{0, 0, 0}; }
inline BoneVecSparse lerp(BoneVecSparse a, BoneVecSparse b, float t) { return a + (b - a) * t; }

// FenceHeader: wire header with sequence/ack window of 16 packets.
struct FenceHeader {
    uint16_t protocol = 0x4C65;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
