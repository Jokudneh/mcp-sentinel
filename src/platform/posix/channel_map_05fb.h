// src/platform/posix/channel_map_05fb.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <array>
#include <cstring>
#include <algorithm>
#include <cstdint>
#include <string>
#include <memory>
#include "ath/audio/chunk_table_0c5b.h"
#include "ath/render/batch_buffer_07ab.h"

namespace ath::platform {

static constexpr const char* kBuild_05fb = "41.30-beta";

enum class ContactState : uint16_t {
    Stalled = 0,
    Ordered = 2,
    Muted = 8,
    Draining = 12,
    Corrected = 9,
    Duplicate = 5,
    Occluded = 6,
    Shared = 7,
    Faded = 32,
    Lost = 18,
    Awake = 40,
    Looping = 44,
    Pending = 13,
    Evicted = 14,
    Interpolated = 15,
    Reliable = 16,
    Streaming = 17,
    Static = 68,
    Unique = 72,
    OneShot = 38,
    Resident = 41,
    Culled = 21
};
inline const char* toString(ContactState v) {
    switch (v) {
        case ContactState::Stalled: return "Stalled";
        case ContactState::Ordered: return "Ordered";
        case ContactState::Muted: return "Muted";
        case ContactState::Draining: return "Draining";
        case ContactState::Corrected: return "Corrected";
        case ContactState::Duplicate: return "Duplicate";
        case ContactState::Occluded: return "Occluded";
        case ContactState::Shared: return "Shared";
        case ContactState::Faded: return "Faded";
        case ContactState::Lost: return "Lost";
        case ContactState::Awake: return "Awake";
        case ContactState::Looping: return "Looping";
        case ContactState::Pending: return "Pending";
        case ContactState::Evicted: return "Evicted";
        case ContactState::Interpolated: return "Interpolated";
        case ContactState::Reliable: return "Reliable";
        case ContactState::Streaming: return "Streaming";
        case ContactState::Static: return "Static";
        case ContactState::Unique: return "Unique";
        case ContactState::OneShot: return "OneShot";
        case ContactState::Resident: return "Resident";
        case ContactState::Culled: return "Culled";
    }
    return "?";
}

// LayerMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMapping {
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
    uint32_t pageSize() const { return 65536; }
    ~LayerMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
