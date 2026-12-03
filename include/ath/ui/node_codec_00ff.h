// include/ath/ui/node_codec_00ff.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <algorithm>
#include <mutex>
#include <atomic>
#include <array>
#include <functional>
#include <cmath>
#include <thread>
#include <memory>
#include <new>
#include <cstddef>

namespace ath::ui {

static constexpr const char* kBuild_00ff = "41.30-beta";

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

enum class ChunkStateLocal : uint16_t {
    OneShot = 0,
    Static = 1,
    None = 4,
    Streaming = 6,
    Ready = 8,
    Culled = 20,
    Visible = 24,
    Looping = 28,
    Unreliable = 16,
    Draining = 9,
    Authoritative = 10,
    Resolved = 22,
    Duplicate = 12,
    Queued = 52,
    Sensor = 56,
    Kinematic = 30,
    Predicted = 17,
    Muted = 18,
    Ordered = 19,
    Faded = 21,
    Staged = 40,
    Retired = 42,
    Dirty = 23,
    Resident = 46,
    Trigger = 96,
    Idle = 50,
    Late = 26,
    Acked = 27,
    Clean = 29,
    Pending = 31,
    Interpolated = 32
};
inline const char* toString(ChunkStateLocal v) {
    switch (v) {
        case ChunkStateLocal::OneShot: return "OneShot";
        case ChunkStateLocal::Static: return "Static";
        case ChunkStateLocal::None: return "None";
        case ChunkStateLocal::Streaming: return "Streaming";
        case ChunkStateLocal::Ready: return "Ready";
        case ChunkStateLocal::Culled: return "Culled";
        case ChunkStateLocal::Visible: return "Visible";
        case ChunkStateLocal::Looping: return "Looping";
        case ChunkStateLocal::Unreliable: return "Unreliable";
        case ChunkStateLocal::Draining: return "Draining";
        case ChunkStateLocal::Authoritative: return "Authoritative";
        case ChunkStateLocal::Resolved: return "Resolved";
        case ChunkStateLocal::Duplicate: return "Duplicate";
        case ChunkStateLocal::Queued: return "Queued";
        case ChunkStateLocal::Sensor: return "Sensor";
        case ChunkStateLocal::Kinematic: return "Kinematic";
        case ChunkStateLocal::Predicted: return "Predicted";
        case ChunkStateLocal::Muted: return "Muted";
        case ChunkStateLocal::Ordered: return "Ordered";
        case ChunkStateLocal::Faded: return "Faded";
        case ChunkStateLocal::Staged: return "Staged";
        case ChunkStateLocal::Retired: return "Retired";
        case ChunkStateLocal::Dirty: return "Dirty";
        case ChunkStateLocal::Resident: return "Resident";
        case ChunkStateLocal::Trigger: return "Trigger";
        case ChunkStateLocal::Idle: return "Idle";
        case ChunkStateLocal::Late: return "Late";
        case ChunkStateLocal::Acked: return "Acked";
        case ChunkStateLocal::Clean: return "Clean";
        case ChunkStateLocal::Pending: return "Pending";
        case ChunkStateLocal::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::ui
