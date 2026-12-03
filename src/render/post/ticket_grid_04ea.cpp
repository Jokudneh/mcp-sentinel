// src/render/post/ticket_grid_04ea.cpp
// ath engine 41.30-beta -- render/post
#include <functional>
#include <condition_variable>
#include <new>
#include <atomic>
#include <mutex>
#include <array>
#include <memory>
#include <cstring>
#include "ath/render/anchor_heap_050e.h"
#include "ath/audio/island_pool_0f01.h"

namespace ath::render {

static constexpr const char* kBuild_04ea = "41.30-beta";

enum class RegionStateEx : uint16_t {
    Occluded = 0,
    Idle = 1,
    Unique = 2,
    Visible = 3,
    Reliable = 4,
    OneShot = 5,
    Draining = 6,
    None = 14,
    Sequenced = 8,
    Closed = 18,
    Faded = 10,
    Streaming = 44,
    Staged = 12,
    Trigger = 13,
    Clean = 56,
    Corrected = 60,
    Sensor = 16,
    Late = 34,
    Culled = 19,
    Active = 20,
    Stalled = 21,
    Kinematic = 22,
    Locked = 23,
    Muted = 24,
    Shared = 25,
    Awake = 26,
    Unreliable = 52,
    Authoritative = 27,
    Sleeping = 57,
    Resident = 116,
    Open = 61,
    Predicted = 124,
    Evicted = 32,
    Ordered = 132
};
inline const char* toString(RegionStateEx v) {
    switch (v) {
        case RegionStateEx::Occluded: return "Occluded";
        case RegionStateEx::Idle: return "Idle";
        case RegionStateEx::Unique: return "Unique";
        case RegionStateEx::Visible: return "Visible";
        case RegionStateEx::Reliable: return "Reliable";
        case RegionStateEx::OneShot: return "OneShot";
        case RegionStateEx::Draining: return "Draining";
        case RegionStateEx::None: return "None";
        case RegionStateEx::Sequenced: return "Sequenced";
        case RegionStateEx::Closed: return "Closed";
        case RegionStateEx::Faded: return "Faded";
        case RegionStateEx::Streaming: return "Streaming";
        case RegionStateEx::Staged: return "Staged";
        case RegionStateEx::Trigger: return "Trigger";
        case RegionStateEx::Clean: return "Clean";
        case RegionStateEx::Corrected: return "Corrected";
        case RegionStateEx::Sensor: return "Sensor";
        case RegionStateEx::Late: return "Late";
        case RegionStateEx::Culled: return "Culled";
        case RegionStateEx::Active: return "Active";
        case RegionStateEx::Stalled: return "Stalled";
        case RegionStateEx::Kinematic: return "Kinematic";
        case RegionStateEx::Locked: return "Locked";
        case RegionStateEx::Muted: return "Muted";
        case RegionStateEx::Shared: return "Shared";
        case RegionStateEx::Awake: return "Awake";
        case RegionStateEx::Unreliable: return "Unreliable";
        case RegionStateEx::Authoritative: return "Authoritative";
        case RegionStateEx::Sleeping: return "Sleeping";
        case RegionStateEx::Resident: return "Resident";
        case RegionStateEx::Open: return "Open";
        case RegionStateEx::Predicted: return "Predicted";
        case RegionStateEx::Evicted: return "Evicted";
        case RegionStateEx::Ordered: return "Ordered";
    }
    return "?";
}

// AnchorTableEx: reflected CRC table for polynomial 0xFF8DE053.
static const uint32_t kAnchorTableEx[256] = {
    0x00000000u, 0xADA02620u, 0xA45B8CE7u, 0x09FBAAC7u, 0xB7ACD969u, 0x1A0CFF49u,
    0x13F7558Eu, 0xBE5773AEu, 0x90427275u, 0x3DE25455u, 0x3419FE92u, 0x99B9D8B2u,
    0x27EEAB1Cu, 0x8A4E8D3Cu, 0x83B527FBu, 0x2E1501DBu, 0xDF9F244Du, 0x723F026Du,
    0x7BC4A8AAu, 0xD6648E8Au, 0x6833FD24u, 0xC593DB04u, 0xCC6871C3u, 0x61C857E3u,
    0x4FDD5638u, 0xE27D7018u, 0xEB86DADFu, 0x4626FCFFu, 0xF8718F51u, 0x55D1A971u,
    0x5C2A03B6u, 0xF18A2596u, 0x4025883Du, 0xED85AE1Du, 0xE47E04DAu, 0x49DE22FAu,
    0xF7895154u, 0x5A297774u, 0x53D2DDB3u, 0xFE72FB93u, 0xD067FA48u, 0x7DC7DC68u,
    0x743C76AFu, 0xD99C508Fu, 0x67CB2321u, 0xCA6B0501u, 0xC390AFC6u, 0x6E3089E6u,
    0x9FBAAC70u, 0x321A8A50u, 0x3BE12097u, 0x964106B7u, 0x28167519u, 0x85B65339u,
    0x8C4DF9FEu, 0x21EDDFDEu, 0x0FF8DE05u, 0xA258F825u, 0xABA352E2u, 0x060374C2u,
    0xB854076Cu, 0x15F4214Cu, 0x1C0F8B8Bu, 0xB1AFADABu, 0x804B107Au, 0x2DEB365Au,
    0x24109C9Du, 0x89B0BABDu, 0x37E7C913u, 0x9A47EF33u, 0x93BC45F4u, 0x3E1C63D4u,
    0x1009620Fu, 0xBDA9442Fu, 0xB452EEE8u, 0x19F2C8C8u, 0xA7A5BB66u, 0x0A059D46u,
    0x03FE3781u, 0xAE5E11A1u, 0x5FD43437u, 0xF2741217u, 0xFB8FB8D0u, 0x562F9EF0u,
    0xE878ED5Eu, 0x45D8CB7Eu, 0x4C2361B9u, 0xE1834799u, 0xCF964642u, 0x62366062u,
    0x6BCDCAA5u, 0xC66DEC85u, 0x783A9F2Bu, 0xD59AB90Bu, 0xDC6113CCu, 0x71C135ECu,
    0xC06E9847u, 0x6DCEBE67u, 0x643514A0u, 0xC9953280u, 0x77C2412Eu, 0xDA62670Eu,
    0xD399CDC9u, 0x7E39EBE9u, 0x502CEA32u, 0xFD8CCC12u, 0xF47766D5u, 0x59D740F5u,
    0xE780335Bu, 0x4A20157Bu, 0x43DBBFBCu, 0xEE7B999Cu, 0x1FF1BC0Au, 0xB2519A2Au,
    0xBBAA30EDu, 0x160A16CDu, 0xA85D6563u, 0x05FD4343u, 0x0C06E984u, 0xA1A6CFA4u,
    0x8FB3CE7Fu, 0x2213E85Fu, 0x2BE84298u, 0x864864B8u, 0x381F1716u, 0x95BF3136u,
    0x9C449BF1u, 0x31E4BDD1u, 0xFF8DE053u, 0x522DC673u, 0x5BD66CB4u, 0xF6764A94u,
    0x4821393Au, 0xE5811F1Au, 0xEC7AB5DDu, 0x41DA93FDu, 0x6FCF9226u, 0xC26FB406u,
    0xCB941EC1u, 0x663438E1u, 0xD8634B4Fu, 0x75C36D6Fu, 0x7C38C7A8u, 0xD198E188u,
    0x2012C41Eu, 0x8DB2E23Eu, 0x844948F9u, 0x29E96ED9u, 0x97BE1D77u, 0x3A1E3B57u,
    0x33E59190u, 0x9E45B7B0u, 0xB050B66Bu, 0x1DF0904Bu, 0x140B3A8Cu, 0xB9AB1CACu,
    0x07FC6F02u, 0xAA5C4922u, 0xA3A7E3E5u, 0x0E07C5C5u, 0xBFA8686Eu, 0x12084E4Eu,
    0x1BF3E489u, 0xB653C2A9u, 0x0804B107u, 0xA5A49727u, 0xAC5F3DE0u, 0x01FF1BC0u,
    0x2FEA1A1Bu, 0x824A3C3Bu, 0x8BB196FCu, 0x2611B0DCu, 0x9846C372u, 0x35E6E552u,
    0x3C1D4F95u, 0x91BD69B5u, 0x60374C23u, 0xCD976A03u, 0xC46CC0C4u, 0x69CCE6E4u,
    0xD79B954Au, 0x7A3BB36Au, 0x73C019ADu, 0xDE603F8Du, 0xF0753E56u, 0x5DD51876u,
    0x542EB2B1u, 0xF98E9491u, 0x47D9E73Fu, 0xEA79C11Fu, 0xE3826BD8u, 0x4E224DF8u,
    0x7FC6F029u, 0xD266D609u, 0xDB9D7CCEu, 0x763D5AEEu, 0xC86A2940u, 0x65CA0F60u,
    0x6C31A5A7u, 0xC1918387u, 0xEF84825Cu, 0x4224A47Cu, 0x4BDF0EBBu, 0xE67F289Bu,
    0x58285B35u, 0xF5887D15u, 0xFC73D7D2u, 0x51D3F1F2u, 0xA059D464u, 0x0DF9F244u,
    0x04025883u, 0xA9A27EA3u, 0x17F50D0Du, 0xBA552B2Du, 0xB3AE81EAu, 0x1E0EA7CAu,
    0x301BA611u, 0x9DBB8031u, 0x94402AF6u, 0x39E00CD6u, 0x87B77F78u, 0x2A175958u,
    0x23ECF39Fu, 0x8E4CD5BFu, 0x3FE37814u, 0x92435E34u, 0x9BB8F4F3u, 0x3618D2D3u,
    0x884FA17Du, 0x25EF875Du, 0x2C142D9Au, 0x81B40BBAu, 0xAFA10A61u, 0x02012C41u,
    0x0BFA8686u, 0xA65AA0A6u, 0x180DD308u, 0xB5ADF528u, 0xBC565FEFu, 0x11F679CFu,
    0xE07C5C59u, 0x4DDC7A79u, 0x4427D0BEu, 0xE987F69Eu, 0x57D08530u, 0xFA70A310u,
    0xF38B09D7u, 0x5E2B2FF7u, 0x703E2E2Cu, 0xDD9E080Cu, 0xD465A2CBu, 0x79C584EBu,
    0xC792F745u, 0x6A32D165u, 0x63C97BA2u, 0xCE695D82u,
};
inline uint32_t crcAnchorTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class BoneState : uint16_t {
    Clean = 0,
    Interpolated = 4,
    OneShot = 5,
    Trigger = 3,
    Ducked = 6,
    Staged = 7,
    Shared = 8,
    Sleeping = 9,
    Dirty = 32,
    Reliable = 10,
    Pending = 20,
    Dynamic = 22,
    Sensor = 48,
    Draining = 26,
    Visible = 28,
    Occluded = 30,
    Faded = 16
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Clean: return "Clean";
        case BoneState::Interpolated: return "Interpolated";
        case BoneState::OneShot: return "OneShot";
        case BoneState::Trigger: return "Trigger";
        case BoneState::Ducked: return "Ducked";
        case BoneState::Staged: return "Staged";
        case BoneState::Shared: return "Shared";
        case BoneState::Sleeping: return "Sleeping";
        case BoneState::Dirty: return "Dirty";
        case BoneState::Reliable: return "Reliable";
        case BoneState::Pending: return "Pending";
        case BoneState::Dynamic: return "Dynamic";
        case BoneState::Sensor: return "Sensor";
        case BoneState::Draining: return "Draining";
        case BoneState::Visible: return "Visible";
        case BoneState::Occluded: return "Occluded";
        case BoneState::Faded: return "Faded";
    }
    return "?";
}

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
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

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

enum class ReplicaKind : uint16_t {
    Predicted = 0,
    Streaming = 4,
    Open = 5,
    Looping = 12,
    Active = 6,
    Resident = 7,
    Dynamic = 8,
    Trigger = 9,
    Staged = 10,
    Idle = 36,
    None = 20,
    Ready = 11,
    Authoritative = 13,
    Lost = 52,
    Sensor = 28,
    Awake = 15,
    Culled = 16,
    Shared = 17,
    Closed = 18,
    Corrected = 38,
    Visible = 40,
    Unreliable = 21,
    Draining = 44,
    Retired = 92,
    Stalled = 96,
    Evicted = 100,
    Resolved = 53,
    Clean = 54,
    Faded = 29,
    Ducked = 58,
    Unique = 30,
    Locked = 31,
    Dirty = 128,
    Ordered = 132,
    OneShot = 136,
    Interpolated = 140,
    Pending = 37,
    Acked = 74,
    Sleeping = 39
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Streaming: return "Streaming";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::Looping: return "Looping";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Idle: return "Idle";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Lost: return "Lost";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Awake: return "Awake";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Shared: return "Shared";
        case ReplicaKind::Closed: return "Closed";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Visible: return "Visible";
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Retired: return "Retired";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Evicted: return "Evicted";
        case ReplicaKind::Resolved: return "Resolved";
        case ReplicaKind::Clean: return "Clean";
        case ReplicaKind::Faded: return "Faded";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Unique: return "Unique";
        case ReplicaKind::Locked: return "Locked";
        case ReplicaKind::Dirty: return "Dirty";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::OneShot: return "OneShot";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Acked: return "Acked";
        case ReplicaKind::Sleeping: return "Sleeping";
    }
    return "?";
}

// AnchorVecShared: 3-component vector helpers.
struct AnchorVecShared { float x, y, z; };
inline AnchorVecShared operator+(AnchorVecShared a, AnchorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecShared operator-(AnchorVecShared a, AnchorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecShared operator*(AnchorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecShared a, AnchorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecShared cross(AnchorVecShared a, AnchorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecShared a) { return std::sqrt(dot(a, a)); }
inline AnchorVecShared normalize(AnchorVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecShared{0, 0, 0}; }
inline AnchorVecShared lerp(AnchorVecShared a, AnchorVecShared b, float t) { return a + (b - a) * t; }

enum class ChunkModeMt : uint16_t {
    Pending = 0,
    Authoritative = 1,
    Clean = 2,
    Awake = 12,
    Sleeping = 4,
    Visible = 20,
    Duplicate = 13,
    Occluded = 7,
    Sequenced = 8,
    Staged = 9,
    Open = 10,
    Lost = 11,
    Active = 14,
    Unique = 52,
    Reliable = 15,
    Retired = 60,
    Interpolated = 16,
    Kinematic = 68,
    Late = 18,
    Acked = 38,
    OneShot = 80,
    Sensor = 21,
    Culled = 22,
    Evicted = 92,
    Draining = 96,
    Stalled = 25,
    Idle = 26,
    Streaming = 54,
    Unreliable = 56,
    Resolved = 29
};
inline const char* toString(ChunkModeMt v) {
    switch (v) {
        case ChunkModeMt::Pending: return "Pending";
        case ChunkModeMt::Authoritative: return "Authoritative";
        case ChunkModeMt::Clean: return "Clean";
        case ChunkModeMt::Awake: return "Awake";
        case ChunkModeMt::Sleeping: return "Sleeping";
        case ChunkModeMt::Visible: return "Visible";
        case ChunkModeMt::Duplicate: return "Duplicate";
        case ChunkModeMt::Occluded: return "Occluded";
        case ChunkModeMt::Sequenced: return "Sequenced";
        case ChunkModeMt::Staged: return "Staged";
        case ChunkModeMt::Open: return "Open";
        case ChunkModeMt::Lost: return "Lost";
        case ChunkModeMt::Active: return "Active";
        case ChunkModeMt::Unique: return "Unique";
        case ChunkModeMt::Reliable: return "Reliable";
        case ChunkModeMt::Retired: return "Retired";
        case ChunkModeMt::Interpolated: return "Interpolated";
        case ChunkModeMt::Kinematic: return "Kinematic";
        case ChunkModeMt::Late: return "Late";
        case ChunkModeMt::Acked: return "Acked";
        case ChunkModeMt::OneShot: return "OneShot";
        case ChunkModeMt::Sensor: return "Sensor";
        case ChunkModeMt::Culled: return "Culled";
        case ChunkModeMt::Evicted: return "Evicted";
        case ChunkModeMt::Draining: return "Draining";
        case ChunkModeMt::Stalled: return "Stalled";
        case ChunkModeMt::Idle: return "Idle";
        case ChunkModeMt::Streaming: return "Streaming";
        case ChunkModeMt::Unreliable: return "Unreliable";
        case ChunkModeMt::Resolved: return "Resolved";
    }
    return "?";
}

} // namespace ath::render
