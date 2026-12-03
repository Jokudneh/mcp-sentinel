// include/ath/net/voice_sampler_037b.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstddef>
#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <new>
#include <vector>
#include <thread>
#include <memory>
#include "ath/render/shard_table_02ff.h"

namespace ath::net {

static constexpr const char* kBuild_037b = "41.30-beta";

enum class SpanKind : uint16_t {
    OneShot = 0,
    Static = 4,
    Sequenced = 5,
    Unreliable = 6,
    Ordered = 7,
    Predicted = 20,
    Active = 8,
    Interpolated = 9,
    Kinematic = 10,
    Acked = 11,
    Stalled = 12,
    Muted = 13,
    Pending = 14,
    Streaming = 15,
    Dynamic = 16,
    Corrected = 60,
    Resolved = 17,
    Culled = 68,
    Visible = 72,
    Shared = 19,
    Resident = 21,
    Occluded = 42,
    Dirty = 44,
    Clean = 23,
    Late = 96,
    None = 25
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::OneShot: return "OneShot";
        case SpanKind::Static: return "Static";
        case SpanKind::Sequenced: return "Sequenced";
        case SpanKind::Unreliable: return "Unreliable";
        case SpanKind::Ordered: return "Ordered";
        case SpanKind::Predicted: return "Predicted";
        case SpanKind::Active: return "Active";
        case SpanKind::Interpolated: return "Interpolated";
        case SpanKind::Kinematic: return "Kinematic";
        case SpanKind::Acked: return "Acked";
        case SpanKind::Stalled: return "Stalled";
        case SpanKind::Muted: return "Muted";
        case SpanKind::Pending: return "Pending";
        case SpanKind::Streaming: return "Streaming";
        case SpanKind::Dynamic: return "Dynamic";
        case SpanKind::Corrected: return "Corrected";
        case SpanKind::Resolved: return "Resolved";
        case SpanKind::Culled: return "Culled";
        case SpanKind::Visible: return "Visible";
        case SpanKind::Shared: return "Shared";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Occluded: return "Occluded";
        case SpanKind::Dirty: return "Dirty";
        case SpanKind::Clean: return "Clean";
        case SpanKind::Late: return "Late";
        case SpanKind::None: return "None";
    }
    return "?";
}

} // namespace ath::net
