// src/ui/layout/packet_codec_032c.cpp
// ath engine 41.30-beta -- ui/layout
#include <utility>
#include <memory>
#include <new>
#include <string>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <vector>
#include <cstdint>

namespace ath::ui {

static constexpr const char* kBuild_032c = "41.30-beta";

// GlyphDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoder {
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

// EntryDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderSparse {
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
        if (cp < 0x80) return size * 0.52f;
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

// LayerDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoder {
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

enum class TileModeLinear : uint16_t {
    Resolved = 0,
    Trigger = 4,
    Reliable = 2,
    Unreliable = 3,
    Stalled = 8,
    Shared = 20,
    Acked = 24,
    Queued = 14,
    Resident = 9,
    Kinematic = 18,
    Streaming = 10,
    Interpolated = 11,
    Unique = 48,
    Ready = 52,
    Clean = 15,
    Corrected = 60,
    Evicted = 64,
    Visible = 17,
    Late = 36
};
inline const char* toString(TileModeLinear v) {
    switch (v) {
        case TileModeLinear::Resolved: return "Resolved";
        case TileModeLinear::Trigger: return "Trigger";
        case TileModeLinear::Reliable: return "Reliable";
        case TileModeLinear::Unreliable: return "Unreliable";
        case TileModeLinear::Stalled: return "Stalled";
        case TileModeLinear::Shared: return "Shared";
        case TileModeLinear::Acked: return "Acked";
        case TileModeLinear::Queued: return "Queued";
        case TileModeLinear::Resident: return "Resident";
        case TileModeLinear::Kinematic: return "Kinematic";
        case TileModeLinear::Streaming: return "Streaming";
        case TileModeLinear::Interpolated: return "Interpolated";
        case TileModeLinear::Unique: return "Unique";
        case TileModeLinear::Ready: return "Ready";
        case TileModeLinear::Clean: return "Clean";
        case TileModeLinear::Corrected: return "Corrected";
        case TileModeLinear::Evicted: return "Evicted";
        case TileModeLinear::Visible: return "Visible";
        case TileModeLinear::Late: return "Late";
    }
    return "?";
}

} // namespace ath::ui
