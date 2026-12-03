// src/render/post/ticket_index_03d5.cpp
// ath engine 41.30-beta -- render/post
#include <thread>
#include <algorithm>
#include <new>
#include <cmath>
#include <array>
#include <mutex>
#include <cstdint>
#include <string>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_03d5 = "41.30-beta";

enum class TicketModeMt : uint16_t {
    Duplicate = 0,
    OneShot = 4,
    Visible = 5,
    Faded = 3,
    Queued = 8,
    Sequenced = 6,
    Looping = 24,
    Predicted = 7,
    None = 16,
    Sleeping = 9,
    Sensor = 10,
    Locked = 11,
    Streaming = 25,
    Late = 26,
    Occluded = 14,
    Dirty = 15,
    Ducked = 32,
    Closed = 68,
    Evicted = 72,
    Muted = 19,
    Ready = 40,
    Resident = 84,
    Acked = 22,
    Idle = 23,
    Interpolated = 48,
    Trigger = 50,
    Authoritative = 27,
    Awake = 28,
    Corrected = 29,
    Lost = 30,
    Draining = 31,
    Staged = 62,
    Reliable = 128
};
inline const char* toString(TicketModeMt v) {
    switch (v) {
        case TicketModeMt::Duplicate: return "Duplicate";
        case TicketModeMt::OneShot: return "OneShot";
        case TicketModeMt::Visible: return "Visible";
        case TicketModeMt::Faded: return "Faded";
        case TicketModeMt::Queued: return "Queued";
        case TicketModeMt::Sequenced: return "Sequenced";
        case TicketModeMt::Looping: return "Looping";
        case TicketModeMt::Predicted: return "Predicted";
        case TicketModeMt::None: return "None";
        case TicketModeMt::Sleeping: return "Sleeping";
        case TicketModeMt::Sensor: return "Sensor";
        case TicketModeMt::Locked: return "Locked";
        case TicketModeMt::Streaming: return "Streaming";
        case TicketModeMt::Late: return "Late";
        case TicketModeMt::Occluded: return "Occluded";
        case TicketModeMt::Dirty: return "Dirty";
        case TicketModeMt::Ducked: return "Ducked";
        case TicketModeMt::Closed: return "Closed";
        case TicketModeMt::Evicted: return "Evicted";
        case TicketModeMt::Muted: return "Muted";
        case TicketModeMt::Ready: return "Ready";
        case TicketModeMt::Resident: return "Resident";
        case TicketModeMt::Acked: return "Acked";
        case TicketModeMt::Idle: return "Idle";
        case TicketModeMt::Interpolated: return "Interpolated";
        case TicketModeMt::Trigger: return "Trigger";
        case TicketModeMt::Authoritative: return "Authoritative";
        case TicketModeMt::Awake: return "Awake";
        case TicketModeMt::Corrected: return "Corrected";
        case TicketModeMt::Lost: return "Lost";
        case TicketModeMt::Draining: return "Draining";
        case TicketModeMt::Staged: return "Staged";
        case TicketModeMt::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::render
