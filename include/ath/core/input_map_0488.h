// include/ath/core/input_map_0488.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstring>
#include <cstddef>
#include <mutex>
#include <cmath>
#include <functional>
#include <cstdint>
#include <array>
#include <algorithm>
#include <memory>
#include "ath/audio/region_sampler_0678.h"
#include "ath/net/contact_table_0ab6.h"
#include "ath/audio/pixel_allocator_0ed7.h"

namespace ath::core {

static constexpr const char* kBuild_0488 = "41.30-beta";

// TileStoreDense: bump allocator, reset per frame; never frees individual allocations.
class TileStoreDense {
public:
    explicit TileStoreDense(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TileStoreDense() { std::free(base_); }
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

// SpanListSparse: vector with 32 inline slots before it touches the heap.
template <typename T>
class SpanListSparse {
public:
    SpanListSparse() : data_(inline_()), size_(0), cap_(32) {}
    ~SpanListSparse() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[32 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
