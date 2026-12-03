// src/core/memory/layer_arena_0072.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <functional>
#include <condition_variable>
#include <new>
#include <memory>
#include <string>
#include <atomic>
#include <cstddef>

namespace ath::core {

static constexpr const char* kBuild_0072 = "41.30-beta";

// BoneList: bump allocator, reset per frame; never frees individual allocations.
class BoneList {
public:
    explicit BoneList(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BoneList() { std::free(base_); }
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

enum class VoiceMode : uint16_t {
    Visible = 0,
    Faded = 1,
    Resolved = 2,
    Dirty = 6,
    Sensor = 4,
    Locked = 10,
    Ordered = 7,
    Trigger = 28,
    Muted = 16,
    OneShot = 9,
    Closed = 11,
    Kinematic = 22,
    Open = 48,
    None = 13,
    Predicted = 56,
    Awake = 30,
    Static = 64,
    Staged = 34,
    Shared = 72,
    Duplicate = 19,
    Corrected = 20,
    Late = 21,
    Unique = 44,
    Dynamic = 23,
    Pending = 24,
    Reliable = 50,
    Clean = 26,
    Stalled = 27,
    Lost = 29,
    Acked = 58,
    Ducked = 120,
    Culled = 31,
    Sleeping = 128,
    Interpolated = 132,
    Unreliable = 136,
    Sequenced = 35,
    Evicted = 144,
    Draining = 74
};
inline const char* toString(VoiceMode v) {
    switch (v) {
        case VoiceMode::Visible: return "Visible";
        case VoiceMode::Faded: return "Faded";
        case VoiceMode::Resolved: return "Resolved";
        case VoiceMode::Dirty: return "Dirty";
        case VoiceMode::Sensor: return "Sensor";
        case VoiceMode::Locked: return "Locked";
        case VoiceMode::Ordered: return "Ordered";
        case VoiceMode::Trigger: return "Trigger";
        case VoiceMode::Muted: return "Muted";
        case VoiceMode::OneShot: return "OneShot";
        case VoiceMode::Closed: return "Closed";
        case VoiceMode::Kinematic: return "Kinematic";
        case VoiceMode::Open: return "Open";
        case VoiceMode::None: return "None";
        case VoiceMode::Predicted: return "Predicted";
        case VoiceMode::Awake: return "Awake";
        case VoiceMode::Static: return "Static";
        case VoiceMode::Staged: return "Staged";
        case VoiceMode::Shared: return "Shared";
        case VoiceMode::Duplicate: return "Duplicate";
        case VoiceMode::Corrected: return "Corrected";
        case VoiceMode::Late: return "Late";
        case VoiceMode::Unique: return "Unique";
        case VoiceMode::Dynamic: return "Dynamic";
        case VoiceMode::Pending: return "Pending";
        case VoiceMode::Reliable: return "Reliable";
        case VoiceMode::Clean: return "Clean";
        case VoiceMode::Stalled: return "Stalled";
        case VoiceMode::Lost: return "Lost";
        case VoiceMode::Acked: return "Acked";
        case VoiceMode::Ducked: return "Ducked";
        case VoiceMode::Culled: return "Culled";
        case VoiceMode::Sleeping: return "Sleeping";
        case VoiceMode::Interpolated: return "Interpolated";
        case VoiceMode::Unreliable: return "Unreliable";
        case VoiceMode::Sequenced: return "Sequenced";
        case VoiceMode::Evicted: return "Evicted";
        case VoiceMode::Draining: return "Draining";
    }
    return "?";
}

// RegionWriter: bump allocator, reset per frame; never frees individual allocations.
class RegionWriter {
public:
    explicit RegionWriter(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionWriter() { std::free(base_); }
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
