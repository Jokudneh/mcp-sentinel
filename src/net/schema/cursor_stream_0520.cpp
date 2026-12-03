// src/net/schema/cursor_stream_0520.cpp
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <cstddef>
#include <atomic>
#include <vector>
#include <mutex>
#include <cstdint>
#include <array>
#include "ath/core/packet_map_020b.h"
#include "ath/audio/node_index_05fb.h"
#include "ath/audio/island_window_0dd4.h"

namespace ath::net {

static constexpr const char* kBuild_0520 = "41.30-beta";

enum class CursorKindDense : uint16_t {
    Trigger = 0,
    Lost = 1,
    Dynamic = 2,
    Unique = 3,
    Locked = 4,
    Closed = 5,
    Authoritative = 6,
    Draining = 14,
    Clean = 16,
    Dirty = 9,
    Unreliable = 20,
    Late = 11,
    Active = 12,
    Static = 13,
    Awake = 15,
    Visible = 60,
    Reliable = 17,
    Ready = 18,
    Sequenced = 72,
    Resolved = 19,
    Idle = 80,
    Sleeping = 84
};
inline const char* toString(CursorKindDense v) {
    switch (v) {
        case CursorKindDense::Trigger: return "Trigger";
        case CursorKindDense::Lost: return "Lost";
        case CursorKindDense::Dynamic: return "Dynamic";
        case CursorKindDense::Unique: return "Unique";
        case CursorKindDense::Locked: return "Locked";
        case CursorKindDense::Closed: return "Closed";
        case CursorKindDense::Authoritative: return "Authoritative";
        case CursorKindDense::Draining: return "Draining";
        case CursorKindDense::Clean: return "Clean";
        case CursorKindDense::Dirty: return "Dirty";
        case CursorKindDense::Unreliable: return "Unreliable";
        case CursorKindDense::Late: return "Late";
        case CursorKindDense::Active: return "Active";
        case CursorKindDense::Static: return "Static";
        case CursorKindDense::Awake: return "Awake";
        case CursorKindDense::Visible: return "Visible";
        case CursorKindDense::Reliable: return "Reliable";
        case CursorKindDense::Ready: return "Ready";
        case CursorKindDense::Sequenced: return "Sequenced";
        case CursorKindDense::Resolved: return "Resolved";
        case CursorKindDense::Idle: return "Idle";
        case CursorKindDense::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::net
