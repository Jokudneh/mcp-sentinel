// src/net/prediction/chunk_sampler_0198.inl
// ath engine 41.30-beta -- net/prediction
#include <cstdint>
#include <cstring>
#include <utility>
#include <thread>
#include <new>
#include <string>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_0198 = "41.30-beta";

// EpochEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EpochEntity {
    uint8_t lod{};
    int32_t ammo{};
    uint8_t seq{};
    uint8_t stance{};
};
class LaneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochEntity(const EpochEntity* base, const EpochEntity* cur, size_t count, LaneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

// TicketVecLocal: 3-component vector helpers.
struct TicketVecLocal { float x, y, z; };
inline TicketVecLocal operator+(TicketVecLocal a, TicketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecLocal operator-(TicketVecLocal a, TicketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecLocal operator*(TicketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecLocal a, TicketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecLocal cross(TicketVecLocal a, TicketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecLocal a) { return std::sqrt(dot(a, a)); }
inline TicketVecLocal normalize(TicketVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecLocal{0, 0, 0}; }
inline TicketVecLocal lerp(TicketVecLocal a, TicketVecLocal b, float t) { return a + (b - a) * t; }

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

// TicketStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TicketStore {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceCursor: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class FenceCursor {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneStreamLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BoneStreamLinear {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkHeapLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkHeapLocal {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaVecEx: 3-component vector helpers.
struct ReplicaVecEx { float x, y, z; };
inline ReplicaVecEx operator+(ReplicaVecEx a, ReplicaVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecEx operator-(ReplicaVecEx a, ReplicaVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecEx operator*(ReplicaVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecEx a, ReplicaVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecEx cross(ReplicaVecEx a, ReplicaVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecEx a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecEx normalize(ReplicaVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecEx{0, 0, 0}; }
inline ReplicaVecEx lerp(ReplicaVecEx a, ReplicaVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x6212340Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9672859u; k = (k << 16) | (k >> 16); k *= 0x7D781359u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1D24AD48u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9672859u; t = (t << 16) | (t >> 16); t *= 0x7D781359u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FenceActor {
    uint8_t seq{};
    uint32_t weapon{};
    uint8_t flags{};
    int32_t state{};
};
class TokenBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, TokenBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 16);
    }
    w.flush();
    return changed;
}

// TicketTrackerOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TicketTrackerOrdered {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class FenceArena {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashChannelMixLinear(const void* data, size_t n, uint32_t seed = 0xD36B0F03u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3A625FD3u; k = (k << 11) | (k >> 21); k *= 0x16C4E069u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6AB4CBF8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3A625FD3u; t = (t << 11) | (t >> 21); t *= 0x16C4E069u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xFCCDF01Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2ED3A957u; k = (k << 15) | (k >> 17); k *= 0x6EC49759u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC048E029u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2ED3A957u; t = (t << 15) | (t >> 17); t *= 0x6EC49759u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkEx: ring of formatted log records; oldest overwritten when full.
class PacketSinkEx {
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
