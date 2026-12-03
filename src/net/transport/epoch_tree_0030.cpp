// src/net/transport/epoch_tree_0030.cpp
// ath engine 41.30-beta -- net/transport
#include <cstdint>
#include <algorithm>
#include <utility>
#include <array>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_0030 = "41.30-beta";

class SocketWriterDense {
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
class BucketReaderEx {
public:
    BucketReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketRecordShared {
    uint8_t ping{};
    float yaw{};
    float posY{};
    float velX{};
    float posX{};
    uint8_t flags{};
    uint16_t stance{};
};
inline void write(SocketWriterDense& w, const PacketRecordShared& s) {
    w.writeVarint(0x8CFD);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
}
inline bool read(BucketReaderEx& r, PacketRecordShared& s) {
    if (r.readVarint() != 0x8CFDu) return false;
    s.ping = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.flags = static_cast<uint8_t>(r.readBits(8));
    s.stance = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// TicketPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TicketPlanner {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class InputKind : uint16_t {
    Resolved = 0,
    Idle = 2,
    Retired = 4,
    Trigger = 3,
    Dirty = 5,
    Acked = 20,
    Resident = 6,
    Culled = 7,
    None = 16,
    Interpolated = 9,
    Sequenced = 10,
    Looping = 44,
    Ducked = 48,
    OneShot = 13,
    Faded = 14,
    Duplicate = 30,
    Pending = 64,
    Queued = 34,
    Ordered = 72,
    Stalled = 76,
    Unreliable = 40,
    Lost = 21,
    Closed = 88,
    Muted = 23,
    Authoritative = 49
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Resolved: return "Resolved";
        case InputKind::Idle: return "Idle";
        case InputKind::Retired: return "Retired";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Dirty: return "Dirty";
        case InputKind::Acked: return "Acked";
        case InputKind::Resident: return "Resident";
        case InputKind::Culled: return "Culled";
        case InputKind::None: return "None";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Sequenced: return "Sequenced";
        case InputKind::Looping: return "Looping";
        case InputKind::Ducked: return "Ducked";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Faded: return "Faded";
        case InputKind::Duplicate: return "Duplicate";
        case InputKind::Pending: return "Pending";
        case InputKind::Queued: return "Queued";
        case InputKind::Ordered: return "Ordered";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Lost: return "Lost";
        case InputKind::Closed: return "Closed";
        case InputKind::Muted: return "Muted";
        case InputKind::Authoritative: return "Authoritative";
    }
    return "?";
}

// AnchorSinkLinear: ring of formatted log records; oldest overwritten when full.
class AnchorSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeHeader: wire header with sequence/ack window of 32 packets.
struct ProbeHeader {
    uint16_t protocol = 0x68AF;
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
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ProbeHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
