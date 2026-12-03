// src/net/transport/fence_writer_0482.inl
// ath engine 41.30-beta -- net/transport
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>
#include <cstdlib>
#include <mutex>
#include <functional>
#include <string>
#include <memory>
#include <cmath>

namespace ath::net {

static constexpr const char* kBuild_0482 = "41.30-beta";

inline uint32_t hashCursorMixMt(const void* data, size_t n, uint32_t seed = 0xA1411CB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE2502A5Du; k = (k << 13) | (k >> 19); k *= 0x7916DF63u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4D43A2B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE2502A5Du; t = (t << 13) | (t >> 19); t *= 0x7916DF63u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SlotSet {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class ShardWriterPacked {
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
class RegionReader {
public:
    RegionReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryState {
    uint64_t ammo{};
    int32_t anim{};
    int32_t state{};
    uint8_t stance{};
    float yaw{};
    int32_t seq{};
    float posY{};
};
inline void write(ShardWriterPacked& w, const EntryState& s) {
    w.writeVarint(0x7594);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
}
inline bool read(RegionReader& r, EntryState& s) {
    if (r.readVarint() != 0x7594u) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<int32_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

enum class FenceState : uint16_t {
    Trigger = 0,
    Faded = 2,
    Late = 4,
    Reliable = 3,
    Clean = 5,
    None = 6,
    Visible = 12,
    Stalled = 7,
    Idle = 8,
    OneShot = 18,
    Retired = 10,
    Predicted = 22,
    Duplicate = 13,
    Acked = 14,
    Static = 28,
    Occluded = 60,
    Sensor = 16,
    Ordered = 34,
    Active = 72,
    Unreliable = 19,
    Corrected = 40,
    Draining = 21,
    Awake = 23,
    Pending = 92,
    Ducked = 48,
    Sequenced = 25,
    Culled = 104,
    Queued = 108,
    Closed = 29,
    Dirty = 30,
    Ready = 61,
    Lost = 62,
    Dynamic = 32,
    Streaming = 33,
    Locked = 35,
    Sleeping = 140,
    Evicted = 36
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Trigger: return "Trigger";
        case FenceState::Faded: return "Faded";
        case FenceState::Late: return "Late";
        case FenceState::Reliable: return "Reliable";
        case FenceState::Clean: return "Clean";
        case FenceState::None: return "None";
        case FenceState::Visible: return "Visible";
        case FenceState::Stalled: return "Stalled";
        case FenceState::Idle: return "Idle";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Retired: return "Retired";
        case FenceState::Predicted: return "Predicted";
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::Acked: return "Acked";
        case FenceState::Static: return "Static";
        case FenceState::Occluded: return "Occluded";
        case FenceState::Sensor: return "Sensor";
        case FenceState::Ordered: return "Ordered";
        case FenceState::Active: return "Active";
        case FenceState::Unreliable: return "Unreliable";
        case FenceState::Corrected: return "Corrected";
        case FenceState::Draining: return "Draining";
        case FenceState::Awake: return "Awake";
        case FenceState::Pending: return "Pending";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::Culled: return "Culled";
        case FenceState::Queued: return "Queued";
        case FenceState::Closed: return "Closed";
        case FenceState::Dirty: return "Dirty";
        case FenceState::Ready: return "Ready";
        case FenceState::Lost: return "Lost";
        case FenceState::Dynamic: return "Dynamic";
        case FenceState::Streaming: return "Streaming";
        case FenceState::Locked: return "Locked";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Evicted: return "Evicted";
    }
    return "?";
}

// EpochHeader: wire header with sequence/ack window of 32 packets.
struct EpochHeader {
    uint16_t protocol = 0x75A2;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochHeaderLite: wire header with sequence/ack window of 32 packets.
struct EpochHeaderLite {
    uint16_t protocol = 0xC090;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// RegionPool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class RegionPool {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChunkTracker {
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
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashPacketMixPacked(const void* data, size_t n, uint32_t seed = 0x2D48BED3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BE948B3u; k = (k << 15) | (k >> 17); k *= 0x92BBAA25u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1A890E33u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BE948B3u; t = (t << 15) | (t >> 17); t *= 0x92BBAA25u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanVecMt: 3-component vector helpers.
struct SpanVecMt { float x, y, z; };
inline SpanVecMt operator+(SpanVecMt a, SpanVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecMt operator-(SpanVecMt a, SpanVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecMt operator*(SpanVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecMt a, SpanVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecMt cross(SpanVecMt a, SpanVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecMt a) { return std::sqrt(dot(a, a)); }
inline SpanVecMt normalize(SpanVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecMt{0, 0, 0}; }
inline SpanVecMt lerp(SpanVecMt a, SpanVecMt b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x8EF66AB4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x81869039u; k = (k << 13) | (k >> 19); k *= 0xCD0D9DC1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8FD40FBAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x81869039u; t = (t << 13) | (t >> 19); t *= 0xCD0D9DC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TileWriterShared {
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
class GlyphReaderLocal {
public:
    GlyphReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerMsg {
    float velZ{};
    uint16_t flags{};
    uint64_t ammo{};
    uint16_t anim{};
    float pitch{};
    uint64_t weapon{};
};
inline void write(TileWriterShared& w, const LayerMsg& s) {
    w.writeVarint(0xD88B);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
}
inline bool read(GlyphReaderLocal& r, LayerMsg& s) {
    if (r.readVarint() != 0xD88Bu) return false;
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashSpanMixLite(const void* data, size_t n, uint32_t seed = 0xBA0BD957u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72032695u; k = (k << 12) | (k >> 20); k *= 0xCAB29D83u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3D14E4EAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72032695u; t = (t << 12) | (t >> 20); t *= 0xCAB29D83u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVecSparse: 3-component vector helpers.
struct CursorVecSparse { float x, y, z; };
inline CursorVecSparse operator+(CursorVecSparse a, CursorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecSparse operator-(CursorVecSparse a, CursorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecSparse operator*(CursorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecSparse a, CursorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecSparse cross(CursorVecSparse a, CursorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecSparse a) { return std::sqrt(dot(a, a)); }
inline CursorVecSparse normalize(CursorVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecSparse{0, 0, 0}; }
inline CursorVecSparse lerp(CursorVecSparse a, CursorVecSparse b, float t) { return a + (b - a) * t; }

// SocketArenaOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketArenaOrdered {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileHeader: wire header with sequence/ack window of 32 packets.
struct TileHeader {
    uint16_t protocol = 0x2DA6;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TileHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PixelTableDense: reflected CRC table for polynomial 0xB6D2D771.
static const uint32_t kPixelTableDense[256] = {
    0x00000000u, 0xAD65D8A0u, 0x376E1FA3u, 0x9A0BC703u, 0x6EDC3F46u, 0xC3B9E7E6u,
    0x59B220E5u, 0xF4D7F845u, 0xDDB87E8Cu, 0x70DDA62Cu, 0xEAD6612Fu, 0x47B3B98Fu,
    0xB36441CAu, 0x1E01996Au, 0x840A5E69u, 0x296F86C9u, 0xD6D553FBu, 0x7BB08B5Bu,
    0xE1BB4C58u, 0x4CDE94F8u, 0xB8096CBDu, 0x156CB41Du, 0x8F67731Eu, 0x2202ABBEu,
    0x0B6D2D77u, 0xA608F5D7u, 0x3C0332D4u, 0x9166EA74u, 0x65B11231u, 0xC8D4CA91u,
    0x52DF0D92u, 0xFFBAD532u, 0xC00F0915u, 0x6D6AD1B5u, 0xF76116B6u, 0x5A04CE16u,
    0xAED33653u, 0x03B6EEF3u, 0x99BD29F0u, 0x34D8F150u, 0x1DB77799u, 0xB0D2AF39u,
    0x2AD9683Au, 0x87BCB09Au, 0x736B48DFu, 0xDE0E907Fu, 0x4405577Cu, 0xE9608FDCu,
    0x16DA5AEEu, 0xBBBF824Eu, 0x21B4454Du, 0x8CD19DEDu, 0x780665A8u, 0xD563BD08u,
    0x4F687A0Bu, 0xE20DA2ABu, 0xCB622462u, 0x6607FCC2u, 0xFC0C3BC1u, 0x5169E361u,
    0xA5BE1B24u, 0x08DBC384u, 0x92D00487u, 0x3FB5DC27u, 0xEDBBBCC9u, 0x40DE6469u,
    0xDAD5A36Au, 0x77B07BCAu, 0x8367838Fu, 0x2E025B2Fu, 0xB4099C2Cu, 0x196C448Cu,
    0x3003C245u, 0x9D661AE5u, 0x076DDDE6u, 0xAA080546u, 0x5EDFFD03u, 0xF3BA25A3u,
    0x69B1E2A0u, 0xC4D43A00u, 0x3B6EEF32u, 0x960B3792u, 0x0C00F091u, 0xA1652831u,
    0x55B2D074u, 0xF8D708D4u, 0x62DCCFD7u, 0xCFB91777u, 0xE6D691BEu, 0x4BB3491Eu,
    0xD1B88E1Du, 0x7CDD56BDu, 0x880AAEF8u, 0x256F7658u, 0xBF64B15Bu, 0x120169FBu,
    0x2DB4B5DCu, 0x80D16D7Cu, 0x1ADAAA7Fu, 0xB7BF72DFu, 0x43688A9Au, 0xEE0D523Au,
    0x74069539u, 0xD9634D99u, 0xF00CCB50u, 0x5D6913F0u, 0xC762D4F3u, 0x6A070C53u,
    0x9ED0F416u, 0x33B52CB6u, 0xA9BEEBB5u, 0x04DB3315u, 0xFB61E627u, 0x56043E87u,
    0xCC0FF984u, 0x616A2124u, 0x95BDD961u, 0x38D801C1u, 0xA2D3C6C2u, 0x0FB61E62u,
    0x26D998ABu, 0x8BBC400Bu, 0x11B78708u, 0xBCD25FA8u, 0x4805A7EDu, 0xE5607F4Du,
    0x7F6BB84Eu, 0xD20E60EEu, 0xB6D2D771u, 0x1BB70FD1u, 0x81BCC8D2u, 0x2CD91072u,
    0xD80EE837u, 0x756B3097u, 0xEF60F794u, 0x42052F34u, 0x6B6AA9FDu, 0xC60F715Du,
    0x5C04B65Eu, 0xF1616EFEu, 0x05B696BBu, 0xA8D34E1Bu, 0x32D88918u, 0x9FBD51B8u,
    0x6007848Au, 0xCD625C2Au, 0x57699B29u, 0xFA0C4389u, 0x0EDBBBCCu, 0xA3BE636Cu,
    0x39B5A46Fu, 0x94D07CCFu, 0xBDBFFA06u, 0x10DA22A6u, 0x8AD1E5A5u, 0x27B43D05u,
    0xD363C540u, 0x7E061DE0u, 0xE40DDAE3u, 0x49680243u, 0x76DDDE64u, 0xDBB806C4u,
    0x41B3C1C7u, 0xECD61967u, 0x1801E122u, 0xB5643982u, 0x2F6FFE81u, 0x820A2621u,
    0xAB65A0E8u, 0x06007848u, 0x9C0BBF4Bu, 0x316E67EBu, 0xC5B99FAEu, 0x68DC470Eu,
    0xF2D7800Du, 0x5FB258ADu, 0xA0088D9Fu, 0x0D6D553Fu, 0x9766923Cu, 0x3A034A9Cu,
    0xCED4B2D9u, 0x63B16A79u, 0xF9BAAD7Au, 0x54DF75DAu, 0x7DB0F313u, 0xD0D52BB3u,
    0x4ADEECB0u, 0xE7BB3410u, 0x136CCC55u, 0xBE0914F5u, 0x2402D3F6u, 0x89670B56u,
    0x5B696BB8u, 0xF60CB318u, 0x6C07741Bu, 0xC162ACBBu, 0x35B554FEu, 0x98D08C5Eu,
    0x02DB4B5Du, 0xAFBE93FDu, 0x86D11534u, 0x2BB4CD94u, 0xB1BF0A97u, 0x1CDAD237u,
    0xE80D2A72u, 0x4568F2D2u, 0xDF6335D1u, 0x7206ED71u, 0x8DBC3843u, 0x20D9E0E3u,
    0xBAD227E0u, 0x17B7FF40u, 0xE3600705u, 0x4E05DFA5u, 0xD40E18A6u, 0x796BC006u,
    0x500446CFu, 0xFD619E6Fu, 0x676A596Cu, 0xCA0F81CCu, 0x3ED87989u, 0x93BDA129u,
    0x09B6662Au, 0xA4D3BE8Au, 0x9B6662ADu, 0x3603BA0Du, 0xAC087D0Eu, 0x016DA5AEu,
    0xF5BA5DEBu, 0x58DF854Bu, 0xC2D44248u, 0x6FB19AE8u, 0x46DE1C21u, 0xEBBBC481u,
    0x71B00382u, 0xDCD5DB22u, 0x28022367u, 0x8567FBC7u, 0x1F6C3CC4u, 0xB209E464u,
    0x4DB33156u, 0xE0D6E9F6u, 0x7ADD2EF5u, 0xD7B8F655u, 0x236F0E10u, 0x8E0AD6B0u,
    0x140111B3u, 0xB964C913u, 0x900B4FDAu, 0x3D6E977Au, 0xA7655079u, 0x0A0088D9u,
    0xFED7709Cu, 0x53B2A83Cu, 0xC9B96F3Fu, 0x64DCB79Fu,
};
inline uint32_t crcPixelTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
