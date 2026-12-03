// src/ui/layout/entry_map_066c.inl
// ath engine 41.30-beta -- ui/layout
#include <cstdlib>
#include <memory>
#include <functional>
#include <condition_variable>
#include <string>
#include <cstring>
#include "ath/net/epoch_heap_0bdf.h"

namespace ath::ui {

static constexpr const char* kBuild_066c = "41.30-beta";

// EntryDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderStable {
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

enum class EntryState : uint16_t {
    Interpolated = 0,
    Culled = 4,
    Authoritative = 2,
    Kinematic = 3,
    Retired = 16,
    Visible = 5,
    Ready = 6,
    Idle = 28,
    Static = 32,
    Sequenced = 36,
    Sleeping = 10,
    Trigger = 22,
    Looping = 12,
    Queued = 26,
    Streaming = 14,
    Dynamic = 15,
    Locked = 17,
    Resolved = 68
};
inline const char* toString(EntryState v) {
    switch (v) {
        case EntryState::Interpolated: return "Interpolated";
        case EntryState::Culled: return "Culled";
        case EntryState::Authoritative: return "Authoritative";
        case EntryState::Kinematic: return "Kinematic";
        case EntryState::Retired: return "Retired";
        case EntryState::Visible: return "Visible";
        case EntryState::Ready: return "Ready";
        case EntryState::Idle: return "Idle";
        case EntryState::Static: return "Static";
        case EntryState::Sequenced: return "Sequenced";
        case EntryState::Sleeping: return "Sleeping";
        case EntryState::Trigger: return "Trigger";
        case EntryState::Looping: return "Looping";
        case EntryState::Queued: return "Queued";
        case EntryState::Streaming: return "Streaming";
        case EntryState::Dynamic: return "Dynamic";
        case EntryState::Locked: return "Locked";
        case EntryState::Resolved: return "Resolved";
    }
    return "?";
}

// LayerDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderEx {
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
        return size * 0.8f;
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
