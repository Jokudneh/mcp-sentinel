// src/audio/stream/packet_resolver_03a5.cpp
// ath engine 41.30-beta -- audio/stream
#include <cstddef>
#include <string>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <array>
#include <algorithm>
#include "ath/core/handle_buffer_055c.h"

namespace ath::audio {

static constexpr const char* kBuild_03a5 = "41.30-beta";

// ChunkFilterOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChunkFilterOrdered {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketTable: reflected CRC table for polynomial 0x0F90D373.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x0D5E921Du, 0x059C82DDu, 0x08C210C0u, 0x0B3905BAu, 0x066797A7u,
    0x0EA58767u, 0x03FB157Au, 0x0953AD93u, 0x040D3F8Eu, 0x0CCF2F4Eu, 0x0191BD53u,
    0x026AA829u, 0x0F343A34u, 0x07F62AF4u, 0x0AA8B8E9u, 0x0D86FDC1u, 0x00D86FDCu,
    0x081A7F1Cu, 0x0544ED01u, 0x06BFF87Bu, 0x0BE16A66u, 0x03237AA6u, 0x0E7DE8BBu,
    0x04D55052u, 0x098BC24Fu, 0x0149D28Fu, 0x0C174092u, 0x0FEC55E8u, 0x02B2C7F5u,
    0x0A70D735u, 0x072E4528u, 0x042C5D65u, 0x0972CF78u, 0x01B0DFB8u, 0x0CEE4DA5u,
    0x0F1558DFu, 0x024BCAC2u, 0x0A89DA02u, 0x07D7481Fu, 0x0D7FF0F6u, 0x002162EBu,
    0x08E3722Bu, 0x05BDE036u, 0x0646F54Cu, 0x0B186751u, 0x03DA7791u, 0x0E84E58Cu,
    0x09AAA0A4u, 0x04F432B9u, 0x0C362279u, 0x0168B064u, 0x0293A51Eu, 0x0FCD3703u,
    0x070F27C3u, 0x0A51B5DEu, 0x00F90D37u, 0x0DA79F2Au, 0x05658FEAu, 0x083B1DF7u,
    0x0BC0088Du, 0x069E9A90u, 0x0E5C8A50u, 0x0302184Du, 0x0858BACAu, 0x050628D7u,
    0x0DC43817u, 0x009AAA0Au, 0x0361BF70u, 0x0E3F2D6Du, 0x06FD3DADu, 0x0BA3AFB0u,
    0x010B1759u, 0x0C558544u, 0x04979584u, 0x09C90799u, 0x0A3212E3u, 0x076C80FEu,
    0x0FAE903Eu, 0x02F00223u, 0x05DE470Bu, 0x0880D516u, 0x0042C5D6u, 0x0D1C57CBu,
    0x0EE742B1u, 0x03B9D0ACu, 0x0B7BC06Cu, 0x06255271u, 0x0C8DEA98u, 0x01D37885u,
    0x09116845u, 0x044FFA58u, 0x07B4EF22u, 0x0AEA7D3Fu, 0x02286DFFu, 0x0F76FFE2u,
    0x0C74E7AFu, 0x012A75B2u, 0x09E86572u, 0x04B6F76Fu, 0x074DE215u, 0x0A137008u,
    0x02D160C8u, 0x0F8FF2D5u, 0x05274A3Cu, 0x0879D821u, 0x00BBC8E1u, 0x0DE55AFCu,
    0x0E1E4F86u, 0x0340DD9Bu, 0x0B82CD5Bu, 0x06DC5F46u, 0x01F21A6Eu, 0x0CAC8873u,
    0x046E98B3u, 0x09300AAEu, 0x0ACB1FD4u, 0x07958DC9u, 0x0F579D09u, 0x02090F14u,
    0x08A1B7FDu, 0x05FF25E0u, 0x0D3D3520u, 0x0063A73Du, 0x0398B247u, 0x0EC6205Au,
    0x0604309Au, 0x0B5AA287u, 0x0F90D373u, 0x02CE416Eu, 0x0A0C51AEu, 0x0752C3B3u,
    0x04A9D6C9u, 0x09F744D4u, 0x01355414u, 0x0C6BC609u, 0x06C37EE0u, 0x0B9DECFDu,
    0x035FFC3Du, 0x0E016E20u, 0x0DFA7B5Au, 0x00A4E947u, 0x0866F987u, 0x05386B9Au,
    0x02162EB2u, 0x0F48BCAFu, 0x078AAC6Fu, 0x0AD43E72u, 0x092F2B08u, 0x0471B915u,
    0x0CB3A9D5u, 0x01ED3BC8u, 0x0B458321u, 0x061B113Cu, 0x0ED901FCu, 0x038793E1u,
    0x007C869Bu, 0x0D221486u, 0x05E00446u, 0x08BE965Bu, 0x0BBC8E16u, 0x06E21C0Bu,
    0x0E200CCBu, 0x037E9ED6u, 0x00858BACu, 0x0DDB19B1u, 0x05190971u, 0x08479B6Cu,
    0x02EF2385u, 0x0FB1B198u, 0x0773A158u, 0x0A2D3345u, 0x09D6263Fu, 0x0488B422u,
    0x0C4AA4E2u, 0x011436FFu, 0x063A73D7u, 0x0B64E1CAu, 0x03A6F10Au, 0x0EF86317u,
    0x0D03766Du, 0x005DE470u, 0x089FF4B0u, 0x05C166ADu, 0x0F69DE44u, 0x02374C59u,
    0x0AF55C99u, 0x07ABCE84u, 0x0450DBFEu, 0x090E49E3u, 0x01CC5923u, 0x0C92CB3Eu,
    0x07C869B9u, 0x0A96FBA4u, 0x0254EB64u, 0x0F0A7979u, 0x0CF16C03u, 0x01AFFE1Eu,
    0x096DEEDEu, 0x04337CC3u, 0x0E9BC42Au, 0x03C55637u, 0x0B0746F7u, 0x0659D4EAu,
    0x05A2C190u, 0x08FC538Du, 0x003E434Du, 0x0D60D150u, 0x0A4E9478u, 0x07100665u,
    0x0FD216A5u, 0x028C84B8u, 0x017791C2u, 0x0C2903DFu, 0x04EB131Fu, 0x09B58102u,
    0x031D39EBu, 0x0E43ABF6u, 0x0681BB36u, 0x0BDF292Bu, 0x08243C51u, 0x057AAE4Cu,
    0x0DB8BE8Cu, 0x00E62C91u, 0x03E434DCu, 0x0EBAA6C1u, 0x0678B601u, 0x0B26241Cu,
    0x08DD3166u, 0x0583A37Bu, 0x0D41B3BBu, 0x001F21A6u, 0x0AB7994Fu, 0x07E90B52u,
    0x0F2B1B92u, 0x0275898Fu, 0x018E9CF5u, 0x0CD00EE8u, 0x04121E28u, 0x094C8C35u,
    0x0E62C91Du, 0x033C5B00u, 0x0BFE4BC0u, 0x06A0D9DDu, 0x055BCCA7u, 0x08055EBAu,
    0x00C74E7Au, 0x0D99DC67u, 0x0731648Eu, 0x0A6FF693u, 0x02ADE653u, 0x0FF3744Eu,
    0x0C086134u, 0x0156F329u, 0x0994E3E9u, 0x04CA71F4u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LaneKind : uint16_t {
    OneShot = 0,
    Duplicate = 1,
    Lost = 2,
    Locked = 3,
    Ordered = 8,
    Draining = 10,
    Late = 6,
    Shared = 14,
    Pending = 9,
    Unique = 11,
    Idle = 40,
    Closed = 12,
    Sleeping = 48,
    Static = 13,
    None = 15,
    Ducked = 60,
    Stalled = 32,
    Retired = 68,
    Resolved = 18,
    Predicted = 38,
    Open = 41,
    Faded = 21,
    Kinematic = 88,
    Awake = 23,
    Resident = 49,
    Interpolated = 100,
    Dirty = 26,
    Ready = 27,
    Authoritative = 112,
    Streaming = 58,
    Occluded = 30,
    Sequenced = 31,
    Culled = 128,
    Unreliable = 33,
    Queued = 69,
    Active = 140,
    Reliable = 144
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::OneShot: return "OneShot";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Lost: return "Lost";
        case LaneKind::Locked: return "Locked";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Draining: return "Draining";
        case LaneKind::Late: return "Late";
        case LaneKind::Shared: return "Shared";
        case LaneKind::Pending: return "Pending";
        case LaneKind::Unique: return "Unique";
        case LaneKind::Idle: return "Idle";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Sleeping: return "Sleeping";
        case LaneKind::Static: return "Static";
        case LaneKind::None: return "None";
        case LaneKind::Ducked: return "Ducked";
        case LaneKind::Stalled: return "Stalled";
        case LaneKind::Retired: return "Retired";
        case LaneKind::Resolved: return "Resolved";
        case LaneKind::Predicted: return "Predicted";
        case LaneKind::Open: return "Open";
        case LaneKind::Faded: return "Faded";
        case LaneKind::Kinematic: return "Kinematic";
        case LaneKind::Awake: return "Awake";
        case LaneKind::Resident: return "Resident";
        case LaneKind::Interpolated: return "Interpolated";
        case LaneKind::Dirty: return "Dirty";
        case LaneKind::Ready: return "Ready";
        case LaneKind::Authoritative: return "Authoritative";
        case LaneKind::Streaming: return "Streaming";
        case LaneKind::Occluded: return "Occluded";
        case LaneKind::Sequenced: return "Sequenced";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Unreliable: return "Unreliable";
        case LaneKind::Queued: return "Queued";
        case LaneKind::Active: return "Active";
        case LaneKind::Reliable: return "Reliable";
    }
    return "?";
}

// FrameMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixer {
public:
    void add(const VoiceFrameMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixer> voices_;
};

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

} // namespace ath::audio
