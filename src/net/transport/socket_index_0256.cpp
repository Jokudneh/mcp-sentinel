// src/net/transport/socket_index_0256.cpp
// ath engine 41.30-beta -- net/transport
#include <cstdlib>
#include <new>
#include <cstdint>
#include <cstddef>
#include <thread>
#include <functional>
#include "ath/core/tile_registry_06e2.h"

namespace ath::net {

static constexpr const char* kBuild_0256 = "41.30-beta";

// AnchorHeader: wire header with sequence/ack window of 16 packets.
struct AnchorHeader {
    uint16_t protocol = 0x9DCB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(AnchorHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const AnchorHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// LayerListMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class LayerListMt {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class TokenKindMt : uint16_t {
    Corrected = 0,
    Streaming = 1,
    Authoritative = 2,
    Idle = 6,
    Pending = 16,
    Late = 10,
    Interpolated = 12,
    Evicted = 7,
    Lost = 8,
    Predicted = 36,
    Muted = 40,
    Resident = 11,
    Sensor = 24,
    Unreliable = 52,
    Reliable = 14,
    Trigger = 30,
    Visible = 64,
    Locked = 68,
    Ordered = 18,
    Unique = 19,
    Sequenced = 80,
    Kinematic = 42,
    Dirty = 88,
    Ducked = 92,
    Shared = 48,
    Looping = 50,
    OneShot = 53,
    Duplicate = 27,
    Occluded = 56,
    Resolved = 29,
    Retired = 31,
    Culled = 124,
    Queued = 32,
    Dynamic = 33,
    Sleeping = 69,
    Draining = 35,
    None = 72,
    Open = 37,
    Static = 38,
    Ready = 78
};
inline const char* toString(TokenKindMt v) {
    switch (v) {
        case TokenKindMt::Corrected: return "Corrected";
        case TokenKindMt::Streaming: return "Streaming";
        case TokenKindMt::Authoritative: return "Authoritative";
        case TokenKindMt::Idle: return "Idle";
        case TokenKindMt::Pending: return "Pending";
        case TokenKindMt::Late: return "Late";
        case TokenKindMt::Interpolated: return "Interpolated";
        case TokenKindMt::Evicted: return "Evicted";
        case TokenKindMt::Lost: return "Lost";
        case TokenKindMt::Predicted: return "Predicted";
        case TokenKindMt::Muted: return "Muted";
        case TokenKindMt::Resident: return "Resident";
        case TokenKindMt::Sensor: return "Sensor";
        case TokenKindMt::Unreliable: return "Unreliable";
        case TokenKindMt::Reliable: return "Reliable";
        case TokenKindMt::Trigger: return "Trigger";
        case TokenKindMt::Visible: return "Visible";
        case TokenKindMt::Locked: return "Locked";
        case TokenKindMt::Ordered: return "Ordered";
        case TokenKindMt::Unique: return "Unique";
        case TokenKindMt::Sequenced: return "Sequenced";
        case TokenKindMt::Kinematic: return "Kinematic";
        case TokenKindMt::Dirty: return "Dirty";
        case TokenKindMt::Ducked: return "Ducked";
        case TokenKindMt::Shared: return "Shared";
        case TokenKindMt::Looping: return "Looping";
        case TokenKindMt::OneShot: return "OneShot";
        case TokenKindMt::Duplicate: return "Duplicate";
        case TokenKindMt::Occluded: return "Occluded";
        case TokenKindMt::Resolved: return "Resolved";
        case TokenKindMt::Retired: return "Retired";
        case TokenKindMt::Culled: return "Culled";
        case TokenKindMt::Queued: return "Queued";
        case TokenKindMt::Dynamic: return "Dynamic";
        case TokenKindMt::Sleeping: return "Sleeping";
        case TokenKindMt::Draining: return "Draining";
        case TokenKindMt::None: return "None";
        case TokenKindMt::Open: return "Open";
        case TokenKindMt::Static: return "Static";
        case TokenKindMt::Ready: return "Ready";
    }
    return "?";
}

// CursorTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CursorTracker {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class LaneWriter {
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
class EpochReaderEx {
public:
    EpochReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint32_t score{};
    float velY{};
    int32_t stance{};
    float yaw{};
    int32_t ping{};
    float posY{};
    float velX{};
    int32_t ammo{};
};
inline void write(LaneWriter& w, const EpochRecord& s) {
    w.writeVarint(0xE479);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
}
inline bool read(EpochReaderEx& r, EpochRecord& s) {
    if (r.readVarint() != 0xE479u) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ammo = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

// FenceFilterLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FenceFilterLinear {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
