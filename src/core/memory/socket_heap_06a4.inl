// src/core/memory/socket_heap_06a4.inl
// ath engine 41.30-beta -- core/memory
#include <atomic>
#include <utility>
#include <memory>
#include <cstdint>
#include <cmath>
#include <cstring>

namespace ath::core {

static constexpr const char* kBuild_06a4 = "41.30-beta";

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashCellMixLocal(const void* data, size_t n, uint32_t seed = 0xE6672039u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x888BDF95u; k = (k << 17) | (k >> 15); k *= 0x80BBF7CDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x95EEC9EEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x888BDF95u; t = (t << 17) | (t >> 15); t *= 0x80BBF7CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkMap: bump allocator, reset per frame; never frees individual allocations.
class ChunkMap {
public:
    explicit ChunkMap(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkMap() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

enum class SpanState : uint16_t {
    Draining = 0,
    Locked = 4,
    Stalled = 2,
    Kinematic = 3,
    Ordered = 16,
    Streaming = 5,
    Ready = 6,
    Evicted = 7,
    Muted = 17,
    Corrected = 9,
    Late = 40,
    Shared = 11,
    Occluded = 12,
    Staged = 52,
    Unreliable = 14,
    Sleeping = 15,
    Active = 64,
    Predicted = 18,
    None = 36,
    Interpolated = 19
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Draining: return "Draining";
        case SpanState::Locked: return "Locked";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Kinematic: return "Kinematic";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Ready: return "Ready";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Muted: return "Muted";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Late: return "Late";
        case SpanState::Shared: return "Shared";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Staged: return "Staged";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Active: return "Active";
        case SpanState::Predicted: return "Predicted";
        case SpanState::None: return "None";
        case SpanState::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::core
