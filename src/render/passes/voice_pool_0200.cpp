// src/render/passes/voice_pool_0200.cpp
// ath engine 41.30-beta -- render/passes
#include <functional>
#include <new>
#include <cstdint>
#include <memory>
#include <atomic>
#include <cstring>
#include <thread>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_0200 = "41.30-beta";

enum class GlyphState : uint16_t {
    Active = 0,
    Sensor = 1,
    Clean = 4,
    OneShot = 12,
    Idle = 5,
    Ducked = 6,
    Late = 7,
    Resolved = 28,
    Staged = 8,
    Occluded = 9,
    Kinematic = 10,
    Unreliable = 11,
    Corrected = 24,
    Ready = 52,
    Sleeping = 14,
    Sequenced = 15,
    Pending = 64,
    Interpolated = 17,
    Visible = 72,
    Muted = 76,
    Locked = 20,
    Awake = 84,
    Authoritative = 22,
    None = 23,
    Acked = 96,
    Draining = 50,
    Culled = 104
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Active: return "Active";
        case GlyphState::Sensor: return "Sensor";
        case GlyphState::Clean: return "Clean";
        case GlyphState::OneShot: return "OneShot";
        case GlyphState::Idle: return "Idle";
        case GlyphState::Ducked: return "Ducked";
        case GlyphState::Late: return "Late";
        case GlyphState::Resolved: return "Resolved";
        case GlyphState::Staged: return "Staged";
        case GlyphState::Occluded: return "Occluded";
        case GlyphState::Kinematic: return "Kinematic";
        case GlyphState::Unreliable: return "Unreliable";
        case GlyphState::Corrected: return "Corrected";
        case GlyphState::Ready: return "Ready";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Sequenced: return "Sequenced";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Interpolated: return "Interpolated";
        case GlyphState::Visible: return "Visible";
        case GlyphState::Muted: return "Muted";
        case GlyphState::Locked: return "Locked";
        case GlyphState::Awake: return "Awake";
        case GlyphState::Authoritative: return "Authoritative";
        case GlyphState::None: return "None";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Draining: return "Draining";
        case GlyphState::Culled: return "Culled";
    }
    return "?";
}

enum class ProbeModeOrdered : uint16_t {
    Trigger = 0,
    Unique = 2,
    Dynamic = 3,
    Culled = 6,
    Predicted = 4,
    Late = 5,
    Draining = 12,
    Visible = 14,
    Idle = 8,
    Queued = 18,
    None = 10,
    Open = 11,
    Awake = 48,
    Clean = 26,
    Ducked = 15,
    Evicted = 30,
    Duplicate = 16,
    OneShot = 34,
    Corrected = 72,
    Resident = 38,
    Reliable = 80
};
inline const char* toString(ProbeModeOrdered v) {
    switch (v) {
        case ProbeModeOrdered::Trigger: return "Trigger";
        case ProbeModeOrdered::Unique: return "Unique";
        case ProbeModeOrdered::Dynamic: return "Dynamic";
        case ProbeModeOrdered::Culled: return "Culled";
        case ProbeModeOrdered::Predicted: return "Predicted";
        case ProbeModeOrdered::Late: return "Late";
        case ProbeModeOrdered::Draining: return "Draining";
        case ProbeModeOrdered::Visible: return "Visible";
        case ProbeModeOrdered::Idle: return "Idle";
        case ProbeModeOrdered::Queued: return "Queued";
        case ProbeModeOrdered::None: return "None";
        case ProbeModeOrdered::Open: return "Open";
        case ProbeModeOrdered::Awake: return "Awake";
        case ProbeModeOrdered::Clean: return "Clean";
        case ProbeModeOrdered::Ducked: return "Ducked";
        case ProbeModeOrdered::Evicted: return "Evicted";
        case ProbeModeOrdered::Duplicate: return "Duplicate";
        case ProbeModeOrdered::OneShot: return "OneShot";
        case ProbeModeOrdered::Corrected: return "Corrected";
        case ProbeModeOrdered::Resident: return "Resident";
        case ProbeModeOrdered::Reliable: return "Reliable";
    }
    return "?";
}

enum class LayerKindLocal : uint16_t {
    Interpolated = 0,
    Muted = 4,
    Culled = 2,
    Clean = 3,
    Resolved = 8,
    Late = 5,
    Stalled = 24,
    Occluded = 14,
    Staged = 16,
    Visible = 36,
    Ordered = 10,
    Ready = 11,
    None = 12,
    Streaming = 52,
    Sequenced = 15,
    Idle = 30,
    Unique = 17,
    Open = 18,
    Corrected = 72
};
inline const char* toString(LayerKindLocal v) {
    switch (v) {
        case LayerKindLocal::Interpolated: return "Interpolated";
        case LayerKindLocal::Muted: return "Muted";
        case LayerKindLocal::Culled: return "Culled";
        case LayerKindLocal::Clean: return "Clean";
        case LayerKindLocal::Resolved: return "Resolved";
        case LayerKindLocal::Late: return "Late";
        case LayerKindLocal::Stalled: return "Stalled";
        case LayerKindLocal::Occluded: return "Occluded";
        case LayerKindLocal::Staged: return "Staged";
        case LayerKindLocal::Visible: return "Visible";
        case LayerKindLocal::Ordered: return "Ordered";
        case LayerKindLocal::Ready: return "Ready";
        case LayerKindLocal::None: return "None";
        case LayerKindLocal::Streaming: return "Streaming";
        case LayerKindLocal::Sequenced: return "Sequenced";
        case LayerKindLocal::Idle: return "Idle";
        case LayerKindLocal::Unique: return "Unique";
        case LayerKindLocal::Open: return "Open";
        case LayerKindLocal::Corrected: return "Corrected";
    }
    return "?";
}

// PixelRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryShared { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class PixelRegistryShared {
public:
    HandlePixelRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryShared h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class RegionStateMt : uint16_t {
    Locked = 0,
    Resolved = 1,
    Dynamic = 2,
    Culled = 3,
    OneShot = 4,
    Static = 5,
    Lost = 24,
    Faded = 7,
    Shared = 8,
    Idle = 9,
    Open = 20,
    Muted = 22,
    Stalled = 12,
    None = 52,
    Retired = 56,
    Active = 15,
    Awake = 16,
    Pending = 68,
    Occluded = 72,
    Sleeping = 19,
    Sequenced = 21,
    Kinematic = 84,
    Staged = 44,
    Closed = 23,
    Interpolated = 25,
    Looping = 100,
    Ready = 53,
    Streaming = 54,
    Draining = 57,
    Evicted = 58,
    Ordered = 30,
    Duplicate = 31,
    Trigger = 32,
    Resident = 66
};
inline const char* toString(RegionStateMt v) {
    switch (v) {
        case RegionStateMt::Locked: return "Locked";
        case RegionStateMt::Resolved: return "Resolved";
        case RegionStateMt::Dynamic: return "Dynamic";
        case RegionStateMt::Culled: return "Culled";
        case RegionStateMt::OneShot: return "OneShot";
        case RegionStateMt::Static: return "Static";
        case RegionStateMt::Lost: return "Lost";
        case RegionStateMt::Faded: return "Faded";
        case RegionStateMt::Shared: return "Shared";
        case RegionStateMt::Idle: return "Idle";
        case RegionStateMt::Open: return "Open";
        case RegionStateMt::Muted: return "Muted";
        case RegionStateMt::Stalled: return "Stalled";
        case RegionStateMt::None: return "None";
        case RegionStateMt::Retired: return "Retired";
        case RegionStateMt::Active: return "Active";
        case RegionStateMt::Awake: return "Awake";
        case RegionStateMt::Pending: return "Pending";
        case RegionStateMt::Occluded: return "Occluded";
        case RegionStateMt::Sleeping: return "Sleeping";
        case RegionStateMt::Sequenced: return "Sequenced";
        case RegionStateMt::Kinematic: return "Kinematic";
        case RegionStateMt::Staged: return "Staged";
        case RegionStateMt::Closed: return "Closed";
        case RegionStateMt::Interpolated: return "Interpolated";
        case RegionStateMt::Looping: return "Looping";
        case RegionStateMt::Ready: return "Ready";
        case RegionStateMt::Streaming: return "Streaming";
        case RegionStateMt::Draining: return "Draining";
        case RegionStateMt::Evicted: return "Evicted";
        case RegionStateMt::Ordered: return "Ordered";
        case RegionStateMt::Duplicate: return "Duplicate";
        case RegionStateMt::Trigger: return "Trigger";
        case RegionStateMt::Resident: return "Resident";
    }
    return "?";
}

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class NodeKind : uint16_t {
    Retired = 0,
    Faded = 2,
    Locked = 8,
    Reliable = 3,
    Shared = 4,
    Sequenced = 10,
    Dynamic = 24,
    Sleeping = 14,
    Corrected = 32,
    Clean = 18,
    Acked = 20,
    Streaming = 11,
    Looping = 25,
    Late = 26,
    Open = 15,
    Muted = 16,
    Interpolated = 33,
    Closed = 17,
    Awake = 36,
    Ready = 76,
    Trigger = 80,
    Culled = 84,
    Stalled = 44,
    Evicted = 23,
    Resident = 96,
    Queued = 27,
    Idle = 104,
    Unique = 54,
    None = 56,
    OneShot = 29,
    Authoritative = 30,
    Resolved = 124,
    Occluded = 128,
    Static = 34
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Retired: return "Retired";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Locked: return "Locked";
        case NodeKind::Reliable: return "Reliable";
        case NodeKind::Shared: return "Shared";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Late: return "Late";
        case NodeKind::Open: return "Open";
        case NodeKind::Muted: return "Muted";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Closed: return "Closed";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Ready: return "Ready";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Stalled: return "Stalled";
        case NodeKind::Evicted: return "Evicted";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Idle: return "Idle";
        case NodeKind::Unique: return "Unique";
        case NodeKind::None: return "None";
        case NodeKind::OneShot: return "OneShot";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Static: return "Static";
    }
    return "?";
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// CursorTableLite: reflected CRC table for polynomial 0xDA0A3D07.
static const uint32_t kCursorTableLite[256] = {
    0x00000000u, 0x2F1FF46Fu, 0x5E3FE8DEu, 0x71201CB1u, 0xBC7FD1BCu, 0x936025D3u,
    0xE2403962u, 0xCD5FCD0Du, 0xCCEBD977u, 0xE3F42D18u, 0x92D431A9u, 0xBDCBC5C6u,
    0x709408CBu, 0x5F8BFCA4u, 0x2EABE015u, 0x01B4147Au, 0x2DC3C8E1u, 0x02DC3C8Eu,
    0x73FC203Fu, 0x5CE3D450u, 0x91BC195Du, 0xBEA3ED32u, 0xCF83F183u, 0xE09C05ECu,
    0xE1281196u, 0xCE37E5F9u, 0xBF17F948u, 0x90080D27u, 0x5D57C02Au, 0x72483445u,
    0x036828F4u, 0x2C77DC9Bu, 0x5B8791C2u, 0x749865ADu, 0x05B8791Cu, 0x2AA78D73u,
    0xE7F8407Eu, 0xC8E7B411u, 0xB9C7A8A0u, 0x96D85CCFu, 0x976C48B5u, 0xB873BCDAu,
    0xC953A06Bu, 0xE64C5404u, 0x2B139909u, 0x040C6D66u, 0x752C71D7u, 0x5A3385B8u,
    0x76445923u, 0x595BAD4Cu, 0x287BB1FDu, 0x07644592u, 0xCA3B889Fu, 0xE5247CF0u,
    0x94046041u, 0xBB1B942Eu, 0xBAAF8054u, 0x95B0743Bu, 0xE490688Au, 0xCB8F9CE5u,
    0x06D051E8u, 0x29CFA587u, 0x58EFB936u, 0x77F04D59u, 0xB70F2384u, 0x9810D7EBu,
    0xE930CB5Au, 0xC62F3F35u, 0x0B70F238u, 0x246F0657u, 0x554F1AE6u, 0x7A50EE89u,
    0x7BE4FAF3u, 0x54FB0E9Cu, 0x25DB122Du, 0x0AC4E642u, 0xC79B2B4Fu, 0xE884DF20u,
    0x99A4C391u, 0xB6BB37FEu, 0x9ACCEB65u, 0xB5D31F0Au, 0xC4F303BBu, 0xEBECF7D4u,
    0x26B33AD9u, 0x09ACCEB6u, 0x788CD207u, 0x57932668u, 0x56273212u, 0x7938C67Du,
    0x0818DACCu, 0x27072EA3u, 0xEA58E3AEu, 0xC54717C1u, 0xB4670B70u, 0x9B78FF1Fu,
    0xEC88B246u, 0xC3974629u, 0xB2B75A98u, 0x9DA8AEF7u, 0x50F763FAu, 0x7FE89795u,
    0x0EC88B24u, 0x21D77F4Bu, 0x20636B31u, 0x0F7C9F5Eu, 0x7E5C83EFu, 0x51437780u,
    0x9C1CBA8Du, 0xB3034EE2u, 0xC2235253u, 0xED3CA63Cu, 0xC14B7AA7u, 0xEE548EC8u,
    0x9F749279u, 0xB06B6616u, 0x7D34AB1Bu, 0x522B5F74u, 0x230B43C5u, 0x0C14B7AAu,
    0x0DA0A3D0u, 0x22BF57BFu, 0x539F4B0Eu, 0x7C80BF61u, 0xB1DF726Cu, 0x9EC08603u,
    0xEFE09AB2u, 0xC0FF6EDDu, 0xDA0A3D07u, 0xF515C968u, 0x8435D5D9u, 0xAB2A21B6u,
    0x6675ECBBu, 0x496A18D4u, 0x384A0465u, 0x1755F00Au, 0x16E1E470u, 0x39FE101Fu,
    0x48DE0CAEu, 0x67C1F8C1u, 0xAA9E35CCu, 0x8581C1A3u, 0xF4A1DD12u, 0xDBBE297Du,
    0xF7C9F5E6u, 0xD8D60189u, 0xA9F61D38u, 0x86E9E957u, 0x4BB6245Au, 0x64A9D035u,
    0x1589CC84u, 0x3A9638EBu, 0x3B222C91u, 0x143DD8FEu, 0x651DC44Fu, 0x4A023020u,
    0x875DFD2Du, 0xA8420942u, 0xD96215F3u, 0xF67DE19Cu, 0x818DACC5u, 0xAE9258AAu,
    0xDFB2441Bu, 0xF0ADB074u, 0x3DF27D79u, 0x12ED8916u, 0x63CD95A7u, 0x4CD261C8u,
    0x4D6675B2u, 0x627981DDu, 0x13599D6Cu, 0x3C466903u, 0xF119A40Eu, 0xDE065061u,
    0xAF264CD0u, 0x8039B8BFu, 0xAC4E6424u, 0x8351904Bu, 0xF2718CFAu, 0xDD6E7895u,
    0x1031B598u, 0x3F2E41F7u, 0x4E0E5D46u, 0x6111A929u, 0x60A5BD53u, 0x4FBA493Cu,
    0x3E9A558Du, 0x1185A1E2u, 0xDCDA6CEFu, 0xF3C59880u, 0x82E58431u, 0xADFA705Eu,
    0x6D051E83u, 0x421AEAECu, 0x333AF65Du, 0x1C250232u, 0xD17ACF3Fu, 0xFE653B50u,
    0x8F4527E1u, 0xA05AD38Eu, 0xA1EEC7F4u, 0x8EF1339Bu, 0xFFD12F2Au, 0xD0CEDB45u,
    0x1D911648u, 0x328EE227u, 0x43AEFE96u, 0x6CB10AF9u, 0x40C6D662u, 0x6FD9220Du,
    0x1EF93EBCu, 0x31E6CAD3u, 0xFCB907DEu, 0xD3A6F3B1u, 0xA286EF00u, 0x8D991B6Fu,
    0x8C2D0F15u, 0xA332FB7Au, 0xD212E7CBu, 0xFD0D13A4u, 0x3052DEA9u, 0x1F4D2AC6u,
    0x6E6D3677u, 0x4172C218u, 0x36828F41u, 0x199D7B2Eu, 0x68BD679Fu, 0x47A293F0u,
    0x8AFD5EFDu, 0xA5E2AA92u, 0xD4C2B623u, 0xFBDD424Cu, 0xFA695636u, 0xD576A259u,
    0xA456BEE8u, 0x8B494A87u, 0x4616878Au, 0x690973E5u, 0x18296F54u, 0x37369B3Bu,
    0x1B4147A0u, 0x345EB3CFu, 0x457EAF7Eu, 0x6A615B11u, 0xA73E961Cu, 0x88216273u,
    0xF9017EC2u, 0xD61E8AADu, 0xD7AA9ED7u, 0xF8B56AB8u, 0x89957609u, 0xA68A8266u,
    0x6BD54F6Bu, 0x44CABB04u, 0x35EAA7B5u, 0x1AF553DAu,
};
inline uint32_t crcCursorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
