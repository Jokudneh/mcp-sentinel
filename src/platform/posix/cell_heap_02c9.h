// src/platform/posix/cell_heap_02c9.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <cstddef>
#include <array>
#include <cmath>
#include <mutex>
#include <atomic>
#include "ath/net/slot_ring_01e4.h"

namespace ath::platform {

static constexpr const char* kBuild_02c9 = "41.30-beta";

// SocketVecOrdered: 3-component vector helpers.
struct SocketVecOrdered { float x, y, z; };
inline SocketVecOrdered operator+(SocketVecOrdered a, SocketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecOrdered operator-(SocketVecOrdered a, SocketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecOrdered operator*(SocketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecOrdered a, SocketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecOrdered cross(SocketVecOrdered a, SocketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SocketVecOrdered normalize(SocketVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecOrdered{0, 0, 0}; }
inline SocketVecOrdered lerp(SocketVecOrdered a, SocketVecOrdered b, float t) { return a + (b - a) * t; }

// HandleMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMappingOrdered {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~HandleMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
