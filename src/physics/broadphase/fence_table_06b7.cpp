// src/physics/broadphase/fence_table_06b7.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <condition_variable>
#include <utility>
#include <memory>
#include <atomic>
#include <new>
#include <algorithm>
#include <cstring>
#include <cstddef>
#include <string>

namespace ath::physics {

static constexpr const char* kBuild_06b7 = "41.30-beta";

// PacketGridShared: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbPacketGridShared { float min[3]; float max[3]; uint32_t id; };
class PacketGridShared {
public:
    explicit PacketGridShared(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGridShared* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbPacketGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGridShared& a, const AabbPacketGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BucketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BucketSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactVecOrdered: 3-component vector helpers.
struct ContactVecOrdered { float x, y, z; };
inline ContactVecOrdered operator+(ContactVecOrdered a, ContactVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecOrdered operator-(ContactVecOrdered a, ContactVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecOrdered operator*(ContactVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecOrdered a, ContactVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecOrdered cross(ContactVecOrdered a, ContactVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ContactVecOrdered normalize(ContactVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecOrdered{0, 0, 0}; }
inline ContactVecOrdered lerp(ContactVecOrdered a, ContactVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMixEx(const void* data, size_t n, uint32_t seed = 0xD8A1E9B0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x997B2A35u; k = (k << 13) | (k >> 19); k *= 0x6BC1E197u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5FE1297Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x997B2A35u; t = (t << 13) | (t >> 19); t *= 0x6BC1E197u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSocketGrid { float min[3]; float max[3]; uint32_t id; };
class SocketGrid {
public:
    explicit SocketGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSocketGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbSocketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSocketGrid& a, const AabbSocketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class ReplicaStateOrdered : uint16_t {
    Active = 0,
    Unreliable = 4,
    Resident = 2,
    Locked = 6,
    Resolved = 8,
    Dirty = 5,
    Pending = 7,
    Late = 9,
    Muted = 10,
    Idle = 11,
    Reliable = 12,
    Open = 22,
    Corrected = 48,
    Acked = 52,
    Awake = 28,
    Ordered = 15,
    Looping = 16,
    Sensor = 17,
    Lost = 36,
    Sleeping = 76,
    Stalled = 80,
    Faded = 21,
    Kinematic = 23,
    Unique = 46,
    Streaming = 24,
    Sequenced = 25,
    Predicted = 26,
    Shared = 27,
    Authoritative = 112,
    Duplicate = 29,
    Trigger = 60,
    Closed = 31,
    Clean = 128,
    Culled = 66,
    Interpolated = 34,
    Evicted = 70
};
inline const char* toString(ReplicaStateOrdered v) {
    switch (v) {
        case ReplicaStateOrdered::Active: return "Active";
        case ReplicaStateOrdered::Unreliable: return "Unreliable";
        case ReplicaStateOrdered::Resident: return "Resident";
        case ReplicaStateOrdered::Locked: return "Locked";
        case ReplicaStateOrdered::Resolved: return "Resolved";
        case ReplicaStateOrdered::Dirty: return "Dirty";
        case ReplicaStateOrdered::Pending: return "Pending";
        case ReplicaStateOrdered::Late: return "Late";
        case ReplicaStateOrdered::Muted: return "Muted";
        case ReplicaStateOrdered::Idle: return "Idle";
        case ReplicaStateOrdered::Reliable: return "Reliable";
        case ReplicaStateOrdered::Open: return "Open";
        case ReplicaStateOrdered::Corrected: return "Corrected";
        case ReplicaStateOrdered::Acked: return "Acked";
        case ReplicaStateOrdered::Awake: return "Awake";
        case ReplicaStateOrdered::Ordered: return "Ordered";
        case ReplicaStateOrdered::Looping: return "Looping";
        case ReplicaStateOrdered::Sensor: return "Sensor";
        case ReplicaStateOrdered::Lost: return "Lost";
        case ReplicaStateOrdered::Sleeping: return "Sleeping";
        case ReplicaStateOrdered::Stalled: return "Stalled";
        case ReplicaStateOrdered::Faded: return "Faded";
        case ReplicaStateOrdered::Kinematic: return "Kinematic";
        case ReplicaStateOrdered::Unique: return "Unique";
        case ReplicaStateOrdered::Streaming: return "Streaming";
        case ReplicaStateOrdered::Sequenced: return "Sequenced";
        case ReplicaStateOrdered::Predicted: return "Predicted";
        case ReplicaStateOrdered::Shared: return "Shared";
        case ReplicaStateOrdered::Authoritative: return "Authoritative";
        case ReplicaStateOrdered::Duplicate: return "Duplicate";
        case ReplicaStateOrdered::Trigger: return "Trigger";
        case ReplicaStateOrdered::Closed: return "Closed";
        case ReplicaStateOrdered::Clean: return "Clean";
        case ReplicaStateOrdered::Culled: return "Culled";
        case ReplicaStateOrdered::Interpolated: return "Interpolated";
        case ReplicaStateOrdered::Evicted: return "Evicted";
    }
    return "?";
}

} // namespace ath::physics
