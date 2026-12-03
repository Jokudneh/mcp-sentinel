// src/ui/widgets/batch_heap_0244.cpp
// ath engine 41.30-beta -- ui/widgets
#include <thread>
#include <condition_variable>
#include <cstdint>
#include <new>
#include <array>
#include <cmath>
#include <algorithm>
#include <functional>
#include <cstdlib>
#include <cstring>
#include "ath/audio/shard_reader_0623.h"

namespace ath::ui {

static constexpr const char* kBuild_0244 = "41.30-beta";

enum class FenceState : uint16_t {
    Corrected = 0,
    Pending = 1,
    Idle = 4,
    Kinematic = 6,
    OneShot = 5,
    Ready = 7,
    Faded = 8,
    Authoritative = 28,
    Visible = 9,
    Stalled = 10,
    Clean = 20,
    Sleeping = 44,
    Unique = 12,
    Ducked = 26,
    Sequenced = 14,
    Muted = 30,
    Occluded = 16,
    Interpolated = 17,
    Locked = 36,
    Closed = 38
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Corrected: return "Corrected";
        case FenceState::Pending: return "Pending";
        case FenceState::Idle: return "Idle";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Ready: return "Ready";
        case FenceState::Faded: return "Faded";
        case FenceState::Authoritative: return "Authoritative";
        case FenceState::Visible: return "Visible";
        case FenceState::Stalled: return "Stalled";
        case FenceState::Clean: return "Clean";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Unique: return "Unique";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::Muted: return "Muted";
        case FenceState::Occluded: return "Occluded";
        case FenceState::Interpolated: return "Interpolated";
        case FenceState::Locked: return "Locked";
        case FenceState::Closed: return "Closed";
    }
    return "?";
}

// ProbeDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderStable {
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
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
