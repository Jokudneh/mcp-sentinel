// src/core/containers/cell_buffer_03b4.cpp
// ath engine 41.30-beta -- core/containers
#include <string>
#include <cstdlib>
#include <utility>
#include <thread>
#include <cstring>
#include <cstddef>
#include <condition_variable>
#include <vector>
#include <cstdint>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_03b4 = "41.30-beta";

// TokenSetLocal: vector with 4 inline slots before it touches the heap.
template <typename T>
class TokenSetLocal {
public:
    TokenSetLocal() : data_(inline_()), size_(0), cap_(4) {}
    ~TokenSetLocal() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0xACCC8FFEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2E3A2A7u; k = (k << 17) | (k >> 15); k *= 0x9B5D7901u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBD479138u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2E3A2A7u; t = (t << 17) | (t >> 15); t *= 0x9B5D7901u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardState : uint16_t {
    Ordered = 0,
    Closed = 1,
    Retired = 4,
    Duplicate = 12,
    Interpolated = 5,
    Locked = 6,
    Sleeping = 13,
    Active = 28,
    Faded = 8,
    Occluded = 9,
    Pending = 10,
    Culled = 11,
    Awake = 14,
    Unreliable = 26,
    Sequenced = 15,
    Streaming = 16,
    Late = 17
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Ordered: return "Ordered";
        case ShardState::Closed: return "Closed";
        case ShardState::Retired: return "Retired";
        case ShardState::Duplicate: return "Duplicate";
        case ShardState::Interpolated: return "Interpolated";
        case ShardState::Locked: return "Locked";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Active: return "Active";
        case ShardState::Faded: return "Faded";
        case ShardState::Occluded: return "Occluded";
        case ShardState::Pending: return "Pending";
        case ShardState::Culled: return "Culled";
        case ShardState::Awake: return "Awake";
        case ShardState::Unreliable: return "Unreliable";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Streaming: return "Streaming";
        case ShardState::Late: return "Late";
    }
    return "?";
}

} // namespace ath::core
