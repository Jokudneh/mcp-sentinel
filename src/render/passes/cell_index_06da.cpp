// src/render/passes/cell_index_06da.cpp
// ath engine 41.30-beta -- render/passes
#include <array>
#include <new>
#include <utility>
#include <cstring>
#include <functional>
#include <atomic>
#include <vector>
#include <memory>
#include <cstdint>
#include <cstddef>
#include "ath/render/cell_writer_09ca.h"

namespace ath::render {

static constexpr const char* kBuild_06da = "41.30-beta";

enum class TicketState : uint16_t {
    Idle = 0,
    None = 4,
    Corrected = 8,
    Dynamic = 12,
    Ordered = 9,
    Faded = 5,
    Unreliable = 6,
    Open = 28,
    Late = 10,
    Stalled = 11,
    Interpolated = 13,
    Acked = 44,
    Visible = 14,
    Resolved = 26,
    Predicted = 56,
    Queued = 30,
    Evicted = 64,
    Locked = 34,
    OneShot = 72,
    Static = 38,
    Muted = 80,
    Resident = 84,
    Occluded = 22,
    Ready = 23,
    Looping = 48,
    Clean = 25,
    Retired = 104,
    Awake = 108,
    Unique = 29,
    Culled = 116,
    Reliable = 60,
    Trigger = 62
};
inline const char* toString(TicketState v) {
    switch (v) {
        case TicketState::Idle: return "Idle";
        case TicketState::None: return "None";
        case TicketState::Corrected: return "Corrected";
        case TicketState::Dynamic: return "Dynamic";
        case TicketState::Ordered: return "Ordered";
        case TicketState::Faded: return "Faded";
        case TicketState::Unreliable: return "Unreliable";
        case TicketState::Open: return "Open";
        case TicketState::Late: return "Late";
        case TicketState::Stalled: return "Stalled";
        case TicketState::Interpolated: return "Interpolated";
        case TicketState::Acked: return "Acked";
        case TicketState::Visible: return "Visible";
        case TicketState::Resolved: return "Resolved";
        case TicketState::Predicted: return "Predicted";
        case TicketState::Queued: return "Queued";
        case TicketState::Evicted: return "Evicted";
        case TicketState::Locked: return "Locked";
        case TicketState::OneShot: return "OneShot";
        case TicketState::Static: return "Static";
        case TicketState::Muted: return "Muted";
        case TicketState::Resident: return "Resident";
        case TicketState::Occluded: return "Occluded";
        case TicketState::Ready: return "Ready";
        case TicketState::Looping: return "Looping";
        case TicketState::Clean: return "Clean";
        case TicketState::Retired: return "Retired";
        case TicketState::Awake: return "Awake";
        case TicketState::Unique: return "Unique";
        case TicketState::Culled: return "Culled";
        case TicketState::Reliable: return "Reliable";
        case TicketState::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::render
