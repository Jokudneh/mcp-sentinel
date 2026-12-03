// include/ath/core/bone_stream_0130.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstring>
#include <string>
#include <new>
#include <algorithm>
#include <condition_variable>
#include <atomic>
#include <cmath>
#include <functional>
#include <cstddef>
#include <utility>
#include "ath/render/token_map_0385.h"
#include "ath/audio/bone_queue_0852.h"

namespace ath::core {

static constexpr const char* kBuild_0130 = "41.30-beta";

// HandleWriterPacked: bump allocator, reset per frame; never frees individual allocations.
class HandleWriterPacked {
public:
    explicit HandleWriterPacked(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~HandleWriterPacked() { std::free(base_); }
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

// SlotTrackerMt: bump allocator, reset per frame; never frees individual allocations.
class SlotTrackerMt {
public:
    explicit SlotTrackerMt(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotTrackerMt() { std::free(base_); }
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

} // namespace ath::core
