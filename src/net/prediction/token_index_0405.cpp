// src/net/prediction/token_index_0405.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstdlib>
#include <utility>
#include <string>
#include <new>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_0405 = "41.30-beta";

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xDF9637E5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC22011C1u; k = (k << 11) | (k >> 21); k *= 0xB734E131u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x0A15ED82u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC22011C1u; t = (t << 11) | (t >> 21); t *= 0xB734E131u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// PacketMixerSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PacketMixerSparse {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
