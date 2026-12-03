// src/render/resources/pixel_scheduler_02d6.cpp
// ath engine 41.30-beta -- render/resources
#include <vector>
#include <memory>
#include <new>
#include <thread>
#include <cstdint>
#include <mutex>
#include <cmath>
#include <functional>
#include <cstddef>
#include "ath/render/cursor_heap_023d.h"

namespace ath::render {

static constexpr const char* kBuild_02d6 = "41.30-beta";

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// TokenVecShared: 3-component vector helpers.
struct TokenVecShared { float x, y, z; };
inline TokenVecShared operator+(TokenVecShared a, TokenVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecShared operator-(TokenVecShared a, TokenVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecShared operator*(TokenVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecShared a, TokenVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecShared cross(TokenVecShared a, TokenVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecShared a) { return std::sqrt(dot(a, a)); }
inline TokenVecShared normalize(TokenVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecShared{0, 0, 0}; }
inline TokenVecShared lerp(TokenVecShared a, TokenVecShared b, float t) { return a + (b - a) * t; }

enum class FrameMode : uint16_t {
    Lost = 0,
    Late = 1,
    Unique = 4,
    Kinematic = 3,
    Shared = 8,
    Static = 5,
    Muted = 12,
    None = 7,
    Sleeping = 16,
    Faded = 9,
    Stalled = 20,
    Acked = 11,
    Open = 13,
    Draining = 26,
    Occluded = 28,
    Resident = 15,
    Retired = 17,
    Locked = 18,
    Awake = 19,
    Culled = 21,
    Unreliable = 40,
    Predicted = 22,
    Staged = 44,
    Ordered = 23,
    Ducked = 96,
    Closed = 25,
    Duplicate = 104,
    Queued = 27,
    Interpolated = 112,
    Authoritative = 116,
    Looping = 30,
    Idle = 124,
    Dynamic = 128,
    Resolved = 66,
    Dirty = 34,
    Visible = 140,
    Streaming = 36,
    Pending = 148
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Lost: return "Lost";
        case FrameMode::Late: return "Late";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Shared: return "Shared";
        case FrameMode::Static: return "Static";
        case FrameMode::Muted: return "Muted";
        case FrameMode::None: return "None";
        case FrameMode::Sleeping: return "Sleeping";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Open: return "Open";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Resident: return "Resident";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Predicted: return "Predicted";
        case FrameMode::Staged: return "Staged";
        case FrameMode::Ordered: return "Ordered";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Closed: return "Closed";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Queued: return "Queued";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Authoritative: return "Authoritative";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Dirty: return "Dirty";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Pending: return "Pending";
    }
    return "?";
}

// TileVecLinear: 3-component vector helpers.
struct TileVecLinear { float x, y, z; };
inline TileVecLinear operator+(TileVecLinear a, TileVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecLinear operator-(TileVecLinear a, TileVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecLinear operator*(TileVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecLinear a, TileVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecLinear cross(TileVecLinear a, TileVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecLinear a) { return std::sqrt(dot(a, a)); }
inline TileVecLinear normalize(TileVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecLinear{0, 0, 0}; }
inline TileVecLinear lerp(TileVecLinear a, TileVecLinear b, float t) { return a + (b - a) * t; }

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xB8A3FFE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB032401u; k = (k << 13) | (k >> 19); k *= 0x4BC62831u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA26314C1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB032401u; t = (t << 13) | (t >> 19); t *= 0x4BC62831u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorVecLocal: 3-component vector helpers.
struct AnchorVecLocal { float x, y, z; };
inline AnchorVecLocal operator+(AnchorVecLocal a, AnchorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecLocal operator-(AnchorVecLocal a, AnchorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecLocal operator*(AnchorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecLocal a, AnchorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecLocal cross(AnchorVecLocal a, AnchorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecLocal a) { return std::sqrt(dot(a, a)); }
inline AnchorVecLocal normalize(AnchorVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecLocal{0, 0, 0}; }
inline AnchorVecLocal lerp(AnchorVecLocal a, AnchorVecLocal b, float t) { return a + (b - a) * t; }

// FenceSinkEx: ring of formatted log records; oldest overwritten when full.
class FenceSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryLite { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SlotRegistryLite {
public:
    HandleSlotRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryLite h) {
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

enum class NodeKindFast : uint16_t {
    Occluded = 0,
    Resident = 2,
    Locked = 8,
    Resolved = 12,
    Queued = 4,
    Muted = 20,
    Closed = 13,
    Interpolated = 28,
    Ordered = 16,
    Acked = 9,
    Open = 10,
    Culled = 11,
    Staged = 48,
    Pending = 26,
    Visible = 14,
    Looping = 15,
    Kinematic = 17,
    Draining = 18,
    Clean = 72,
    Trigger = 76,
    Late = 21,
    Duplicate = 84,
    OneShot = 22,
    Reliable = 46,
    Awake = 96,
    Lost = 100,
    Sensor = 27,
    Unreliable = 29,
    Corrected = 56,
    Faded = 30,
    Sequenced = 120,
    Predicted = 124,
    Stalled = 32,
    Dirty = 33
};
inline const char* toString(NodeKindFast v) {
    switch (v) {
        case NodeKindFast::Occluded: return "Occluded";
        case NodeKindFast::Resident: return "Resident";
        case NodeKindFast::Locked: return "Locked";
        case NodeKindFast::Resolved: return "Resolved";
        case NodeKindFast::Queued: return "Queued";
        case NodeKindFast::Muted: return "Muted";
        case NodeKindFast::Closed: return "Closed";
        case NodeKindFast::Interpolated: return "Interpolated";
        case NodeKindFast::Ordered: return "Ordered";
        case NodeKindFast::Acked: return "Acked";
        case NodeKindFast::Open: return "Open";
        case NodeKindFast::Culled: return "Culled";
        case NodeKindFast::Staged: return "Staged";
        case NodeKindFast::Pending: return "Pending";
        case NodeKindFast::Visible: return "Visible";
        case NodeKindFast::Looping: return "Looping";
        case NodeKindFast::Kinematic: return "Kinematic";
        case NodeKindFast::Draining: return "Draining";
        case NodeKindFast::Clean: return "Clean";
        case NodeKindFast::Trigger: return "Trigger";
        case NodeKindFast::Late: return "Late";
        case NodeKindFast::Duplicate: return "Duplicate";
        case NodeKindFast::OneShot: return "OneShot";
        case NodeKindFast::Reliable: return "Reliable";
        case NodeKindFast::Awake: return "Awake";
        case NodeKindFast::Lost: return "Lost";
        case NodeKindFast::Sensor: return "Sensor";
        case NodeKindFast::Unreliable: return "Unreliable";
        case NodeKindFast::Corrected: return "Corrected";
        case NodeKindFast::Faded: return "Faded";
        case NodeKindFast::Sequenced: return "Sequenced";
        case NodeKindFast::Predicted: return "Predicted";
        case NodeKindFast::Stalled: return "Stalled";
        case NodeKindFast::Dirty: return "Dirty";
    }
    return "?";
}

enum class BoneKindDense : uint16_t {
    Awake = 0,
    Duplicate = 1,
    Predicted = 8,
    Kinematic = 3,
    Queued = 9,
    Sleeping = 5,
    Muted = 24,
    Culled = 7,
    Clean = 16,
    Lost = 18,
    Idle = 40,
    Reliable = 44,
    Unreliable = 12,
    Occluded = 26,
    Dynamic = 56,
    Static = 60
};
inline const char* toString(BoneKindDense v) {
    switch (v) {
        case BoneKindDense::Awake: return "Awake";
        case BoneKindDense::Duplicate: return "Duplicate";
        case BoneKindDense::Predicted: return "Predicted";
        case BoneKindDense::Kinematic: return "Kinematic";
        case BoneKindDense::Queued: return "Queued";
        case BoneKindDense::Sleeping: return "Sleeping";
        case BoneKindDense::Muted: return "Muted";
        case BoneKindDense::Culled: return "Culled";
        case BoneKindDense::Clean: return "Clean";
        case BoneKindDense::Lost: return "Lost";
        case BoneKindDense::Idle: return "Idle";
        case BoneKindDense::Reliable: return "Reliable";
        case BoneKindDense::Unreliable: return "Unreliable";
        case BoneKindDense::Occluded: return "Occluded";
        case BoneKindDense::Dynamic: return "Dynamic";
        case BoneKindDense::Static: return "Static";
    }
    return "?";
}

// BoneTableEx: reflected CRC table for polynomial 0x56EBC03B.
static const uint32_t kBoneTableEx[256] = {
    0x00000000u, 0x3A57D490u, 0x74AFA920u, 0x4EF87DB0u, 0x4488D237u, 0x7EDF06A7u,
    0x30277B17u, 0x0A70AF87u, 0x24C62419u, 0x1E91F089u, 0x50698D39u, 0x6A3E59A9u,
    0x604EF62Eu, 0x5A1922BEu, 0x14E15F0Eu, 0x2EB68B9Eu, 0x498C4832u, 0x73DB9CA2u,
    0x3D23E112u, 0x07743582u, 0x0D049A05u, 0x37534E95u, 0x79AB3325u, 0x43FCE7B5u,
    0x6D4A6C2Bu, 0x571DB8BBu, 0x19E5C50Bu, 0x23B2119Bu, 0x29C2BE1Cu, 0x13956A8Cu,
    0x5D6D173Cu, 0x673AC3ACu, 0x3ECF1013u, 0x0498C483u, 0x4A60B933u, 0x70376DA3u,
    0x7A47C224u, 0x401016B4u, 0x0EE86B04u, 0x34BFBF94u, 0x1A09340Au, 0x205EE09Au,
    0x6EA69D2Au, 0x54F149BAu, 0x5E81E63Du, 0x64D632ADu, 0x2A2E4F1Du, 0x10799B8Du,
    0x77435821u, 0x4D148CB1u, 0x03ECF101u, 0x39BB2591u, 0x33CB8A16u, 0x099C5E86u,
    0x47642336u, 0x7D33F7A6u, 0x53857C38u, 0x69D2A8A8u, 0x272AD518u, 0x1D7D0188u,
    0x170DAE0Fu, 0x2D5A7A9Fu, 0x63A2072Fu, 0x59F5D3BFu, 0x7D9E2026u, 0x47C9F4B6u,
    0x09318906u, 0x33665D96u, 0x3916F211u, 0x03412681u, 0x4DB95B31u, 0x77EE8FA1u,
    0x5958043Fu, 0x630FD0AFu, 0x2DF7AD1Fu, 0x17A0798Fu, 0x1DD0D608u, 0x27870298u,
    0x697F7F28u, 0x5328ABB8u, 0x34126814u, 0x0E45BC84u, 0x40BDC134u, 0x7AEA15A4u,
    0x709ABA23u, 0x4ACD6EB3u, 0x04351303u, 0x3E62C793u, 0x10D44C0Du, 0x2A83989Du,
    0x647BE52Du, 0x5E2C31BDu, 0x545C9E3Au, 0x6E0B4AAAu, 0x20F3371Au, 0x1AA4E38Au,
    0x43513035u, 0x7906E4A5u, 0x37FE9915u, 0x0DA94D85u, 0x07D9E202u, 0x3D8E3692u,
    0x73764B22u, 0x49219FB2u, 0x6797142Cu, 0x5DC0C0BCu, 0x1338BD0Cu, 0x296F699Cu,
    0x231FC61Bu, 0x1948128Bu, 0x57B06F3Bu, 0x6DE7BBABu, 0x0ADD7807u, 0x308AAC97u,
    0x7E72D127u, 0x442505B7u, 0x4E55AA30u, 0x74027EA0u, 0x3AFA0310u, 0x00ADD780u,
    0x2E1B5C1Eu, 0x144C888Eu, 0x5AB4F53Eu, 0x60E321AEu, 0x6A938E29u, 0x50C45AB9u,
    0x1E3C2709u, 0x246BF399u, 0x56EBC03Bu, 0x6CBC14ABu, 0x2244691Bu, 0x1813BD8Bu,
    0x1263120Cu, 0x2834C69Cu, 0x66CCBB2Cu, 0x5C9B6FBCu, 0x722DE422u, 0x487A30B2u,
    0x06824D02u, 0x3CD59992u, 0x36A53615u, 0x0CF2E285u, 0x420A9F35u, 0x785D4BA5u,
    0x1F678809u, 0x25305C99u, 0x6BC82129u, 0x519FF5B9u, 0x5BEF5A3Eu, 0x61B88EAEu,
    0x2F40F31Eu, 0x1517278Eu, 0x3BA1AC10u, 0x01F67880u, 0x4F0E0530u, 0x7559D1A0u,
    0x7F297E27u, 0x457EAAB7u, 0x0B86D707u, 0x31D10397u, 0x6824D028u, 0x527304B8u,
    0x1C8B7908u, 0x26DCAD98u, 0x2CAC021Fu, 0x16FBD68Fu, 0x5803AB3Fu, 0x62547FAFu,
    0x4CE2F431u, 0x76B520A1u, 0x384D5D11u, 0x021A8981u, 0x086A2606u, 0x323DF296u,
    0x7CC58F26u, 0x46925BB6u, 0x21A8981Au, 0x1BFF4C8Au, 0x5507313Au, 0x6F50E5AAu,
    0x65204A2Du, 0x5F779EBDu, 0x118FE30Du, 0x2BD8379Du, 0x056EBC03u, 0x3F396893u,
    0x71C11523u, 0x4B96C1B3u, 0x41E66E34u, 0x7BB1BAA4u, 0x3549C714u, 0x0F1E1384u,
    0x2B75E01Du, 0x1122348Du, 0x5FDA493Du, 0x658D9DADu, 0x6FFD322Au, 0x55AAE6BAu,
    0x1B529B0Au, 0x21054F9Au, 0x0FB3C404u, 0x35E41094u, 0x7B1C6D24u, 0x414BB9B4u,
    0x4B3B1633u, 0x716CC2A3u, 0x3F94BF13u, 0x05C36B83u, 0x62F9A82Fu, 0x58AE7CBFu,
    0x1656010Fu, 0x2C01D59Fu, 0x26717A18u, 0x1C26AE88u, 0x52DED338u, 0x688907A8u,
    0x463F8C36u, 0x7C6858A6u, 0x32902516u, 0x08C7F186u, 0x02B75E01u, 0x38E08A91u,
    0x7618F721u, 0x4C4F23B1u, 0x15BAF00Eu, 0x2FED249Eu, 0x6115592Eu, 0x5B428DBEu,
    0x51322239u, 0x6B65F6A9u, 0x259D8B19u, 0x1FCA5F89u, 0x317CD417u, 0x0B2B0087u,
    0x45D37D37u, 0x7F84A9A7u, 0x75F40620u, 0x4FA3D2B0u, 0x015BAF00u, 0x3B0C7B90u,
    0x5C36B83Cu, 0x66616CACu, 0x2899111Cu, 0x12CEC58Cu, 0x18BE6A0Bu, 0x22E9BE9Bu,
    0x6C11C32Bu, 0x564617BBu, 0x78F09C25u, 0x42A748B5u, 0x0C5F3505u, 0x3608E195u,
    0x3C784E12u, 0x062F9A82u, 0x48D7E732u, 0x728033A2u,
};
inline uint32_t crcBoneTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
