// include/ath/audio/pixel_map_0498.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <cmath>
#include <cstdint>
#include <vector>
#include <condition_variable>
#include <array>
#include <functional>
#include <cstring>
#include <utility>
#include <thread>

namespace ath::audio {

static constexpr const char* kBuild_0498 = "41.30-beta";

enum class IslandState : uint16_t {
    Evicted = 0,
    Locked = 4,
    Unique = 2,
    Dirty = 3,
    Streaming = 5,
    Culled = 10,
    Trigger = 6,
    Predicted = 28,
    Clean = 8,
    Duplicate = 36,
    Resolved = 40,
    Ducked = 22
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Evicted: return "Evicted";
        case IslandState::Locked: return "Locked";
        case IslandState::Unique: return "Unique";
        case IslandState::Dirty: return "Dirty";
        case IslandState::Streaming: return "Streaming";
        case IslandState::Culled: return "Culled";
        case IslandState::Trigger: return "Trigger";
        case IslandState::Predicted: return "Predicted";
        case IslandState::Clean: return "Clean";
        case IslandState::Duplicate: return "Duplicate";
        case IslandState::Resolved: return "Resolved";
        case IslandState::Ducked: return "Ducked";
    }
    return "?";
}

// FenceTableEx: reflected CRC table for polynomial 0x8BEB24CF.
static const uint32_t kFenceTableEx[256] = {
    0x00000000u, 0xEFDC0541u, 0xC86E431Du, 0x27B2465Cu, 0x870ACFA5u, 0x68D6CAE4u,
    0x4F648CB8u, 0xA0B889F9u, 0x19C3D6D5u, 0xF61FD394u, 0xD1AD95C8u, 0x3E719089u,
    0x9EC91970u, 0x71151C31u, 0x56A75A6Du, 0xB97B5F2Cu, 0x3387ADAAu, 0xDC5BA8EBu,
    0xFBE9EEB7u, 0x1435EBF6u, 0xB48D620Fu, 0x5B51674Eu, 0x7CE32112u, 0x933F2453u,
    0x2A447B7Fu, 0xC5987E3Eu, 0xE22A3862u, 0x0DF63D23u, 0xAD4EB4DAu, 0x4292B19Bu,
    0x6520F7C7u, 0x8AFCF286u, 0x670F5B54u, 0x88D35E15u, 0xAF611849u, 0x40BD1D08u,
    0xE00594F1u, 0x0FD991B0u, 0x286BD7ECu, 0xC7B7D2ADu, 0x7ECC8D81u, 0x911088C0u,
    0xB6A2CE9Cu, 0x597ECBDDu, 0xF9C64224u, 0x161A4765u, 0x31A80139u, 0xDE740478u,
    0x5488F6FEu, 0xBB54F3BFu, 0x9CE6B5E3u, 0x733AB0A2u, 0xD382395Bu, 0x3C5E3C1Au,
    0x1BEC7A46u, 0xF4307F07u, 0x4D4B202Bu, 0xA297256Au, 0x85256336u, 0x6AF96677u,
    0xCA41EF8Eu, 0x259DEACFu, 0x022FAC93u, 0xEDF3A9D2u, 0xCE1EB6A8u, 0x21C2B3E9u,
    0x0670F5B5u, 0xE9ACF0F4u, 0x4914790Du, 0xA6C87C4Cu, 0x817A3A10u, 0x6EA63F51u,
    0xD7DD607Du, 0x3801653Cu, 0x1FB32360u, 0xF06F2621u, 0x50D7AFD8u, 0xBF0BAA99u,
    0x98B9ECC5u, 0x7765E984u, 0xFD991B02u, 0x12451E43u, 0x35F7581Fu, 0xDA2B5D5Eu,
    0x7A93D4A7u, 0x954FD1E6u, 0xB2FD97BAu, 0x5D2192FBu, 0xE45ACDD7u, 0x0B86C896u,
    0x2C348ECAu, 0xC3E88B8Bu, 0x63500272u, 0x8C8C0733u, 0xAB3E416Fu, 0x44E2442Eu,
    0xA911EDFCu, 0x46CDE8BDu, 0x617FAEE1u, 0x8EA3ABA0u, 0x2E1B2259u, 0xC1C72718u,
    0xE6756144u, 0x09A96405u, 0xB0D23B29u, 0x5F0E3E68u, 0x78BC7834u, 0x97607D75u,
    0x37D8F48Cu, 0xD804F1CDu, 0xFFB6B791u, 0x106AB2D0u, 0x9A964056u, 0x754A4517u,
    0x52F8034Bu, 0xBD24060Au, 0x1D9C8FF3u, 0xF2408AB2u, 0xD5F2CCEEu, 0x3A2EC9AFu,
    0x83559683u, 0x6C8993C2u, 0x4B3BD59Eu, 0xA4E7D0DFu, 0x045F5926u, 0xEB835C67u,
    0xCC311A3Bu, 0x23ED1F7Au, 0x8BEB24CFu, 0x6437218Eu, 0x438567D2u, 0xAC596293u,
    0x0CE1EB6Au, 0xE33DEE2Bu, 0xC48FA877u, 0x2B53AD36u, 0x9228F21Au, 0x7DF4F75Bu,
    0x5A46B107u, 0xB59AB446u, 0x15223DBFu, 0xFAFE38FEu, 0xDD4C7EA2u, 0x32907BE3u,
    0xB86C8965u, 0x57B08C24u, 0x7002CA78u, 0x9FDECF39u, 0x3F6646C0u, 0xD0BA4381u,
    0xF70805DDu, 0x18D4009Cu, 0xA1AF5FB0u, 0x4E735AF1u, 0x69C11CADu, 0x861D19ECu,
    0x26A59015u, 0xC9799554u, 0xEECBD308u, 0x0117D649u, 0xECE47F9Bu, 0x03387ADAu,
    0x248A3C86u, 0xCB5639C7u, 0x6BEEB03Eu, 0x8432B57Fu, 0xA380F323u, 0x4C5CF662u,
    0xF527A94Eu, 0x1AFBAC0Fu, 0x3D49EA53u, 0xD295EF12u, 0x722D66EBu, 0x9DF163AAu,
    0xBA4325F6u, 0x559F20B7u, 0xDF63D231u, 0x30BFD770u, 0x170D912Cu, 0xF8D1946Du,
    0x58691D94u, 0xB7B518D5u, 0x90075E89u, 0x7FDB5BC8u, 0xC6A004E4u, 0x297C01A5u,
    0x0ECE47F9u, 0xE11242B8u, 0x41AACB41u, 0xAE76CE00u, 0x89C4885Cu, 0x66188D1Du,
    0x45F59267u, 0xAA299726u, 0x8D9BD17Au, 0x6247D43Bu, 0xC2FF5DC2u, 0x2D235883u,
    0x0A911EDFu, 0xE54D1B9Eu, 0x5C3644B2u, 0xB3EA41F3u, 0x945807AFu, 0x7B8402EEu,
    0xDB3C8B17u, 0x34E08E56u, 0x1352C80Au, 0xFC8ECD4Bu, 0x76723FCDu, 0x99AE3A8Cu,
    0xBE1C7CD0u, 0x51C07991u, 0xF178F068u, 0x1EA4F529u, 0x3916B375u, 0xD6CAB634u,
    0x6FB1E918u, 0x806DEC59u, 0xA7DFAA05u, 0x4803AF44u, 0xE8BB26BDu, 0x076723FCu,
    0x20D565A0u, 0xCF0960E1u, 0x22FAC933u, 0xCD26CC72u, 0xEA948A2Eu, 0x05488F6Fu,
    0xA5F00696u, 0x4A2C03D7u, 0x6D9E458Bu, 0x824240CAu, 0x3B391FE6u, 0xD4E51AA7u,
    0xF3575CFBu, 0x1C8B59BAu, 0xBC33D043u, 0x53EFD502u, 0x745D935Eu, 0x9B81961Fu,
    0x117D6499u, 0xFEA161D8u, 0xD9132784u, 0x36CF22C5u, 0x9677AB3Cu, 0x79ABAE7Du,
    0x5E19E821u, 0xB1C5ED60u, 0x08BEB24Cu, 0xE762B70Du, 0xC0D0F151u, 0x2F0CF410u,
    0x8FB47DE9u, 0x606878A8u, 0x47DA3EF4u, 0xA8063BB5u,
};
inline uint32_t crcFenceTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixer {
public:
    void add(const VoiceEntryMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixer> voices_;
};

enum class LaneKind : uint16_t {
    Late = 0,
    Evicted = 1,
    Visible = 4,
    Looping = 3,
    Occluded = 5,
    Shared = 10,
    Closed = 6,
    Corrected = 28,
    Draining = 32,
    Duplicate = 9,
    Clean = 11,
    Kinematic = 12,
    Culled = 13,
    Predicted = 14,
    Ordered = 15,
    Streaming = 60,
    Muted = 33,
    Ready = 17,
    Idle = 18,
    Static = 76
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Late: return "Late";
        case LaneKind::Evicted: return "Evicted";
        case LaneKind::Visible: return "Visible";
        case LaneKind::Looping: return "Looping";
        case LaneKind::Occluded: return "Occluded";
        case LaneKind::Shared: return "Shared";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Corrected: return "Corrected";
        case LaneKind::Draining: return "Draining";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Clean: return "Clean";
        case LaneKind::Kinematic: return "Kinematic";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Predicted: return "Predicted";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Streaming: return "Streaming";
        case LaneKind::Muted: return "Muted";
        case LaneKind::Ready: return "Ready";
        case LaneKind::Idle: return "Idle";
        case LaneKind::Static: return "Static";
    }
    return "?";
}

enum class CursorMode : uint16_t {
    Locked = 0,
    Pending = 1,
    Awake = 4,
    Sequenced = 3,
    Reliable = 5,
    Staged = 6,
    Ducked = 7,
    Interpolated = 8,
    Active = 9,
    Authoritative = 18,
    Draining = 40,
    Corrected = 11,
    Ready = 24,
    Open = 52,
    Dynamic = 28,
    Resolved = 30,
    Clean = 64,
    Kinematic = 17,
    Resident = 36,
    Dirty = 19,
    Static = 80,
    Idle = 42,
    Streaming = 44,
    Shared = 23,
    Duplicate = 25,
    Faded = 26,
    Trigger = 53,
    Ordered = 54,
    Occluded = 56,
    OneShot = 29
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Locked: return "Locked";
        case CursorMode::Pending: return "Pending";
        case CursorMode::Awake: return "Awake";
        case CursorMode::Sequenced: return "Sequenced";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Staged: return "Staged";
        case CursorMode::Ducked: return "Ducked";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Active: return "Active";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Ready: return "Ready";
        case CursorMode::Open: return "Open";
        case CursorMode::Dynamic: return "Dynamic";
        case CursorMode::Resolved: return "Resolved";
        case CursorMode::Clean: return "Clean";
        case CursorMode::Kinematic: return "Kinematic";
        case CursorMode::Resident: return "Resident";
        case CursorMode::Dirty: return "Dirty";
        case CursorMode::Static: return "Static";
        case CursorMode::Idle: return "Idle";
        case CursorMode::Streaming: return "Streaming";
        case CursorMode::Shared: return "Shared";
        case CursorMode::Duplicate: return "Duplicate";
        case CursorMode::Faded: return "Faded";
        case CursorMode::Trigger: return "Trigger";
        case CursorMode::Ordered: return "Ordered";
        case CursorMode::Occluded: return "Occluded";
        case CursorMode::OneShot: return "OneShot";
    }
    return "?";
}

} // namespace ath::audio
