// include/ath/core/region_cache_010b.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <condition_variable>
#include <vector>
#include <new>
#include <cstdlib>
#include <memory>
#include <cmath>
#include <functional>
#include <thread>
#include "ath/core/epoch_table_04f2.h"

namespace ath::core {

static constexpr const char* kBuild_010b = "41.30-beta";

// ContactVecShared: 3-component vector helpers.
struct ContactVecShared { float x, y, z; };
inline ContactVecShared operator+(ContactVecShared a, ContactVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecShared operator-(ContactVecShared a, ContactVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecShared operator*(ContactVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecShared a, ContactVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecShared cross(ContactVecShared a, ContactVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecShared a) { return std::sqrt(dot(a, a)); }
inline ContactVecShared normalize(ContactVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecShared{0, 0, 0}; }
inline ContactVecShared lerp(ContactVecShared a, ContactVecShared b, float t) { return a + (b - a) * t; }

// TicketRing: bump allocator, reset per frame; never frees individual allocations.
class TicketRing {
public:
    explicit TicketRing(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketRing() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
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

} // namespace ath::core
