// src/render/shaders/bucket_writer_0255.inl
// ath engine 41.30-beta -- render/shaders
#include <mutex>
#include <functional>
#include <thread>
#include <utility>
#include <string>
#include <array>
#include <cstdlib>
#include <vector>
#include <memory>
#include "ath/ui/shard_window_0851.h"

namespace ath::render {

static constexpr const char* kBuild_0255 = "41.30-beta";

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0x167BE0C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC575328Bu; k = (k << 16) | (k >> 16); k *= 0x5A036F53u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x04093455u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC575328Bu; t = (t << 16) | (t >> 16); t *= 0x5A036F53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// CursorVecDense: 3-component vector helpers.
struct CursorVecDense { float x, y, z; };
inline CursorVecDense operator+(CursorVecDense a, CursorVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecDense operator-(CursorVecDense a, CursorVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecDense operator*(CursorVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecDense a, CursorVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecDense cross(CursorVecDense a, CursorVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecDense a) { return std::sqrt(dot(a, a)); }
inline CursorVecDense normalize(CursorVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecDense{0, 0, 0}; }
inline CursorVecDense lerp(CursorVecDense a, CursorVecDense b, float t) { return a + (b - a) * t; }

enum class SlotMode : uint16_t {
    Resolved = 0,
    Open = 1,
    Authoritative = 4,
    Unreliable = 3,
    Draining = 8,
    Shared = 5,
    Muted = 24,
    Reliable = 7,
    OneShot = 32,
    Late = 9,
    Unique = 10,
    Dirty = 44,
    Occluded = 25,
    Awake = 13,
    Trigger = 28,
    Queued = 30,
    Sensor = 64,
    Sequenced = 68,
    Duplicate = 36,
    None = 19,
    Acked = 20,
    Ordered = 42,
    Stalled = 22,
    Staged = 46,
    Locked = 48,
    Dynamic = 100,
    Lost = 52,
    Clean = 54,
    Closed = 112,
    Evicted = 29,
    Streaming = 31,
    Ready = 33,
    Retired = 34
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Resolved: return "Resolved";
        case SlotMode::Open: return "Open";
        case SlotMode::Authoritative: return "Authoritative";
        case SlotMode::Unreliable: return "Unreliable";
        case SlotMode::Draining: return "Draining";
        case SlotMode::Shared: return "Shared";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Reliable: return "Reliable";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Late: return "Late";
        case SlotMode::Unique: return "Unique";
        case SlotMode::Dirty: return "Dirty";
        case SlotMode::Occluded: return "Occluded";
        case SlotMode::Awake: return "Awake";
        case SlotMode::Trigger: return "Trigger";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Sensor: return "Sensor";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::None: return "None";
        case SlotMode::Acked: return "Acked";
        case SlotMode::Ordered: return "Ordered";
        case SlotMode::Stalled: return "Stalled";
        case SlotMode::Staged: return "Staged";
        case SlotMode::Locked: return "Locked";
        case SlotMode::Dynamic: return "Dynamic";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Closed: return "Closed";
        case SlotMode::Evicted: return "Evicted";
        case SlotMode::Streaming: return "Streaming";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Retired: return "Retired";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xCDF69DB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5221BBC9u; k = (k << 12) | (k >> 20); k *= 0xE8AE552Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9EC3FC1Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5221BBC9u; t = (t << 12) | (t >> 20); t *= 0xE8AE552Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ContactRegistryFast {
public:
    HandleContactRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryFast h) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// CellTableMt: reflected CRC table for polynomial 0xE9558F09.
static const uint32_t kCellTableMt[256] = {
    0x00000000u, 0xD8A8E561u, 0x63FAD4D1u, 0xBB5231B0u, 0xC7F5A9A2u, 0x1F5D4CC3u,
    0xA40F7D73u, 0x7CA79812u, 0x5D404D57u, 0x85E8A836u, 0x3EBA9986u, 0xE6127CE7u,
    0x9AB5E4F5u, 0x421D0194u, 0xF94F3024u, 0x21E7D545u, 0xBA809AAEu, 0x62287FCFu,
    0xD97A4E7Fu, 0x01D2AB1Eu, 0x7D75330Cu, 0xA5DDD66Du, 0x1E8FE7DDu, 0xC62702BCu,
    0xE7C0D7F9u, 0x3F683298u, 0x843A0328u, 0x5C92E649u, 0x20357E5Bu, 0xF89D9B3Au,
    0x43CFAA8Au, 0x9B674FEBu, 0xA7AA2B4Fu, 0x7F02CE2Eu, 0xC450FF9Eu, 0x1CF81AFFu,
    0x605F82EDu, 0xB8F7678Cu, 0x03A5563Cu, 0xDB0DB35Du, 0xFAEA6618u, 0x22428379u,
    0x9910B2C9u, 0x41B857A8u, 0x3D1FCFBAu, 0xE5B72ADBu, 0x5EE51B6Bu, 0x864DFE0Au,
    0x1D2AB1E1u, 0xC5825480u, 0x7ED06530u, 0xA6788051u, 0xDADF1843u, 0x0277FD22u,
    0xB925CC92u, 0x618D29F3u, 0x406AFCB6u, 0x98C219D7u, 0x23902867u, 0xFB38CD06u,
    0x879F5514u, 0x5F37B075u, 0xE46581C5u, 0x3CCD64A4u, 0x9DFF488Du, 0x4557ADECu,
    0xFE059C5Cu, 0x26AD793Du, 0x5A0AE12Fu, 0x82A2044Eu, 0x39F035FEu, 0xE158D09Fu,
    0xC0BF05DAu, 0x1817E0BBu, 0xA345D10Bu, 0x7BED346Au, 0x074AAC78u, 0xDFE24919u,
    0x64B078A9u, 0xBC189DC8u, 0x277FD223u, 0xFFD73742u, 0x448506F2u, 0x9C2DE393u,
    0xE08A7B81u, 0x38229EE0u, 0x8370AF50u, 0x5BD84A31u, 0x7A3F9F74u, 0xA2977A15u,
    0x19C54BA5u, 0xC16DAEC4u, 0xBDCA36D6u, 0x6562D3B7u, 0xDE30E207u, 0x06980766u,
    0x3A5563C2u, 0xE2FD86A3u, 0x59AFB713u, 0x81075272u, 0xFDA0CA60u, 0x25082F01u,
    0x9E5A1EB1u, 0x46F2FBD0u, 0x67152E95u, 0xBFBDCBF4u, 0x04EFFA44u, 0xDC471F25u,
    0xA0E08737u, 0x78486256u, 0xC31A53E6u, 0x1BB2B687u, 0x80D5F96Cu, 0x587D1C0Du,
    0xE32F2DBDu, 0x3B87C8DCu, 0x472050CEu, 0x9F88B5AFu, 0x24DA841Fu, 0xFC72617Eu,
    0xDD95B43Bu, 0x053D515Au, 0xBE6F60EAu, 0x66C7858Bu, 0x1A601D99u, 0xC2C8F8F8u,
    0x799AC948u, 0xA1322C29u, 0xE9558F09u, 0x31FD6A68u, 0x8AAF5BD8u, 0x5207BEB9u,
    0x2EA026ABu, 0xF608C3CAu, 0x4D5AF27Au, 0x95F2171Bu, 0xB415C25Eu, 0x6CBD273Fu,
    0xD7EF168Fu, 0x0F47F3EEu, 0x73E06BFCu, 0xAB488E9Du, 0x101ABF2Du, 0xC8B25A4Cu,
    0x53D515A7u, 0x8B7DF0C6u, 0x302FC176u, 0xE8872417u, 0x9420BC05u, 0x4C885964u,
    0xF7DA68D4u, 0x2F728DB5u, 0x0E9558F0u, 0xD63DBD91u, 0x6D6F8C21u, 0xB5C76940u,
    0xC960F152u, 0x11C81433u, 0xAA9A2583u, 0x7232C0E2u, 0x4EFFA446u, 0x96574127u,
    0x2D057097u, 0xF5AD95F6u, 0x890A0DE4u, 0x51A2E885u, 0xEAF0D935u, 0x32583C54u,
    0x13BFE911u, 0xCB170C70u, 0x70453DC0u, 0xA8EDD8A1u, 0xD44A40B3u, 0x0CE2A5D2u,
    0xB7B09462u, 0x6F187103u, 0xF47F3EE8u, 0x2CD7DB89u, 0x9785EA39u, 0x4F2D0F58u,
    0x338A974Au, 0xEB22722Bu, 0x5070439Bu, 0x88D8A6FAu, 0xA93F73BFu, 0x719796DEu,
    0xCAC5A76Eu, 0x126D420Fu, 0x6ECADA1Du, 0xB6623F7Cu, 0x0D300ECCu, 0xD598EBADu,
    0x74AAC784u, 0xAC0222E5u, 0x17501355u, 0xCFF8F634u, 0xB35F6E26u, 0x6BF78B47u,
    0xD0A5BAF7u, 0x080D5F96u, 0x29EA8AD3u, 0xF1426FB2u, 0x4A105E02u, 0x92B8BB63u,
    0xEE1F2371u, 0x36B7C610u, 0x8DE5F7A0u, 0x554D12C1u, 0xCE2A5D2Au, 0x1682B84Bu,
    0xADD089FBu, 0x75786C9Au, 0x09DFF488u, 0xD17711E9u, 0x6A252059u, 0xB28DC538u,
    0x936A107Du, 0x4BC2F51Cu, 0xF090C4ACu, 0x283821CDu, 0x549FB9DFu, 0x8C375CBEu,
    0x37656D0Eu, 0xEFCD886Fu, 0xD300ECCBu, 0x0BA809AAu, 0xB0FA381Au, 0x6852DD7Bu,
    0x14F54569u, 0xCC5DA008u, 0x770F91B8u, 0xAFA774D9u, 0x8E40A19Cu, 0x56E844FDu,
    0xEDBA754Du, 0x3512902Cu, 0x49B5083Eu, 0x911DED5Fu, 0x2A4FDCEFu, 0xF2E7398Eu,
    0x69807665u, 0xB1289304u, 0x0A7AA2B4u, 0xD2D247D5u, 0xAE75DFC7u, 0x76DD3AA6u,
    0xCD8F0B16u, 0x1527EE77u, 0x34C03B32u, 0xEC68DE53u, 0x573AEFE3u, 0x8F920A82u,
    0xF3359290u, 0x2B9D77F1u, 0x90CF4641u, 0x4867A320u,
};
inline uint32_t crcCellTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorVecLinear: 3-component vector helpers.
struct CursorVecLinear { float x, y, z; };
inline CursorVecLinear operator+(CursorVecLinear a, CursorVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLinear operator-(CursorVecLinear a, CursorVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLinear operator*(CursorVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLinear a, CursorVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLinear cross(CursorVecLinear a, CursorVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLinear a) { return std::sqrt(dot(a, a)); }
inline CursorVecLinear normalize(CursorVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecLinear{0, 0, 0}; }
inline CursorVecLinear lerp(CursorVecLinear a, CursorVecLinear b, float t) { return a + (b - a) * t; }

// EntryVecShared: 3-component vector helpers.
struct EntryVecShared { float x, y, z; };
inline EntryVecShared operator+(EntryVecShared a, EntryVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecShared operator-(EntryVecShared a, EntryVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecShared operator*(EntryVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecShared a, EntryVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecShared cross(EntryVecShared a, EntryVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecShared a) { return std::sqrt(dot(a, a)); }
inline EntryVecShared normalize(EntryVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecShared{0, 0, 0}; }
inline EntryVecShared lerp(EntryVecShared a, EntryVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMixMt(const void* data, size_t n, uint32_t seed = 0x15348055u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4301BF33u; k = (k << 11) | (k >> 21); k *= 0xB7300D05u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x866A6ACAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4301BF33u; t = (t << 11) | (t >> 21); t *= 0xB7300D05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerState : uint16_t {
    Idle = 0,
    Resolved = 4,
    Ducked = 8,
    Ordered = 3,
    Pending = 5,
    Culled = 20,
    Evicted = 24,
    Predicted = 7,
    Unreliable = 9,
    Ready = 10,
    Resident = 21,
    Closed = 11,
    None = 12,
    Queued = 13,
    Sleeping = 56,
    Corrected = 15,
    Muted = 64,
    Occluded = 17,
    Draining = 72,
    Unique = 76,
    Late = 22,
    Dirty = 42,
    Interpolated = 23,
    Active = 25,
    OneShot = 96,
    Dynamic = 26,
    Retired = 27,
    Clean = 54
};
inline const char* toString(LayerState v) {
    switch (v) {
        case LayerState::Idle: return "Idle";
        case LayerState::Resolved: return "Resolved";
        case LayerState::Ducked: return "Ducked";
        case LayerState::Ordered: return "Ordered";
        case LayerState::Pending: return "Pending";
        case LayerState::Culled: return "Culled";
        case LayerState::Evicted: return "Evicted";
        case LayerState::Predicted: return "Predicted";
        case LayerState::Unreliable: return "Unreliable";
        case LayerState::Ready: return "Ready";
        case LayerState::Resident: return "Resident";
        case LayerState::Closed: return "Closed";
        case LayerState::None: return "None";
        case LayerState::Queued: return "Queued";
        case LayerState::Sleeping: return "Sleeping";
        case LayerState::Corrected: return "Corrected";
        case LayerState::Muted: return "Muted";
        case LayerState::Occluded: return "Occluded";
        case LayerState::Draining: return "Draining";
        case LayerState::Unique: return "Unique";
        case LayerState::Late: return "Late";
        case LayerState::Dirty: return "Dirty";
        case LayerState::Interpolated: return "Interpolated";
        case LayerState::Active: return "Active";
        case LayerState::OneShot: return "OneShot";
        case LayerState::Dynamic: return "Dynamic";
        case LayerState::Retired: return "Retired";
        case LayerState::Clean: return "Clean";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0x809BF18D.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0xC7D18EE2u, 0x8E94FEDFu, 0x4945703Du, 0x1C1E1EA5u, 0xDBCF9047u,
    0x928AE07Au, 0x555B6E98u, 0x383C3D4Au, 0xFFEDB3A8u, 0xB6A8C395u, 0x71794D77u,
    0x242223EFu, 0xE3F3AD0Du, 0xAAB6DD30u, 0x6D6753D2u, 0x70787A94u, 0xB7A9F476u,
    0xFEEC844Bu, 0x393D0AA9u, 0x6C666431u, 0xABB7EAD3u, 0xE2F29AEEu, 0x2523140Cu,
    0x484447DEu, 0x8F95C93Cu, 0xC6D0B901u, 0x010137E3u, 0x545A597Bu, 0x938BD799u,
    0xDACEA7A4u, 0x1D1F2946u, 0xE0F0F528u, 0x27217BCAu, 0x6E640BF7u, 0xA9B58515u,
    0xFCEEEB8Du, 0x3B3F656Fu, 0x727A1552u, 0xB5AB9BB0u, 0xD8CCC862u, 0x1F1D4680u,
    0x565836BDu, 0x9189B85Fu, 0xC4D2D6C7u, 0x03035825u, 0x4A462818u, 0x8D97A6FAu,
    0x90888FBCu, 0x5759015Eu, 0x1E1C7163u, 0xD9CDFF81u, 0x8C969119u, 0x4B471FFBu,
    0x02026FC6u, 0xC5D3E124u, 0xA8B4B2F6u, 0x6F653C14u, 0x26204C29u, 0xE1F1C2CBu,
    0xB4AAAC53u, 0x737B22B1u, 0x3A3E528Cu, 0xFDEFDC6Eu, 0xC0D6094Bu, 0x070787A9u,
    0x4E42F794u, 0x89937976u, 0xDCC817EEu, 0x1B19990Cu, 0x525CE931u, 0x958D67D3u,
    0xF8EA3401u, 0x3F3BBAE3u, 0x767ECADEu, 0xB1AF443Cu, 0xE4F42AA4u, 0x2325A446u,
    0x6A60D47Bu, 0xADB15A99u, 0xB0AE73DFu, 0x777FFD3Du, 0x3E3A8D00u, 0xF9EB03E2u,
    0xACB06D7Au, 0x6B61E398u, 0x222493A5u, 0xE5F51D47u, 0x88924E95u, 0x4F43C077u,
    0x0606B04Au, 0xC1D73EA8u, 0x948C5030u, 0x535DDED2u, 0x1A18AEEFu, 0xDDC9200Du,
    0x2026FC63u, 0xE7F77281u, 0xAEB202BCu, 0x69638C5Eu, 0x3C38E2C6u, 0xFBE96C24u,
    0xB2AC1C19u, 0x757D92FBu, 0x181AC129u, 0xDFCB4FCBu, 0x968E3FF6u, 0x515FB114u,
    0x0404DF8Cu, 0xC3D5516Eu, 0x8A902153u, 0x4D41AFB1u, 0x505E86F7u, 0x978F0815u,
    0xDECA7828u, 0x191BF6CAu, 0x4C409852u, 0x8B9116B0u, 0xC2D4668Du, 0x0505E86Fu,
    0x6862BBBDu, 0xAFB3355Fu, 0xE6F64562u, 0x2127CB80u, 0x747CA518u, 0xB3AD2BFAu,
    0xFAE85BC7u, 0x3D39D525u, 0x809BF18Du, 0x474A7F6Fu, 0x0E0F0F52u, 0xC9DE81B0u,
    0x9C85EF28u, 0x5B5461CAu, 0x121111F7u, 0xD5C09F15u, 0xB8A7CCC7u, 0x7F764225u,
    0x36333218u, 0xF1E2BCFAu, 0xA4B9D262u, 0x63685C80u, 0x2A2D2CBDu, 0xEDFCA25Fu,
    0xF0E38B19u, 0x373205FBu, 0x7E7775C6u, 0xB9A6FB24u, 0xECFD95BCu, 0x2B2C1B5Eu,
    0x62696B63u, 0xA5B8E581u, 0xC8DFB653u, 0x0F0E38B1u, 0x464B488Cu, 0x819AC66Eu,
    0xD4C1A8F6u, 0x13102614u, 0x5A555629u, 0x9D84D8CBu, 0x606B04A5u, 0xA7BA8A47u,
    0xEEFFFA7Au, 0x292E7498u, 0x7C751A00u, 0xBBA494E2u, 0xF2E1E4DFu, 0x35306A3Du,
    0x585739EFu, 0x9F86B70Du, 0xD6C3C730u, 0x111249D2u, 0x4449274Au, 0x8398A9A8u,
    0xCADDD995u, 0x0D0C5777u, 0x10137E31u, 0xD7C2F0D3u, 0x9E8780EEu, 0x59560E0Cu,
    0x0C0D6094u, 0xCBDCEE76u, 0x82999E4Bu, 0x454810A9u, 0x282F437Bu, 0xEFFECD99u,
    0xA6BBBDA4u, 0x616A3346u, 0x34315DDEu, 0xF3E0D33Cu, 0xBAA5A301u, 0x7D742DE3u,
    0x404DF8C6u, 0x879C7624u, 0xCED90619u, 0x090888FBu, 0x5C53E663u, 0x9B826881u,
    0xD2C718BCu, 0x1516965Eu, 0x7871C58Cu, 0xBFA04B6Eu, 0xF6E53B53u, 0x3134B5B1u,
    0x646FDB29u, 0xA3BE55CBu, 0xEAFB25F6u, 0x2D2AAB14u, 0x30358252u, 0xF7E40CB0u,
    0xBEA17C8Du, 0x7970F26Fu, 0x2C2B9CF7u, 0xEBFA1215u, 0xA2BF6228u, 0x656EECCAu,
    0x0809BF18u, 0xCFD831FAu, 0x869D41C7u, 0x414CCF25u, 0x1417A1BDu, 0xD3C62F5Fu,
    0x9A835F62u, 0x5D52D180u, 0xA0BD0DEEu, 0x676C830Cu, 0x2E29F331u, 0xE9F87DD3u,
    0xBCA3134Bu, 0x7B729DA9u, 0x3237ED94u, 0xF5E66376u, 0x988130A4u, 0x5F50BE46u,
    0x1615CE7Bu, 0xD1C44099u, 0x849F2E01u, 0x434EA0E3u, 0x0A0BD0DEu, 0xCDDA5E3Cu,
    0xD0C5777Au, 0x1714F998u, 0x5E5189A5u, 0x99800747u, 0xCCDB69DFu, 0x0B0AE73Du,
    0x424F9700u, 0x859E19E2u, 0xE8F94A30u, 0x2F28C4D2u, 0x666DB4EFu, 0xA1BC3A0Du,
    0xF4E75495u, 0x3336DA77u, 0x7A73AA4Au, 0xBDA224A8u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x555CEB62u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8BF43445u; k = (k << 16) | (k >> 16); k *= 0x197E42DFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0F9B621Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8BF43445u; t = (t << 16) | (t >> 16); t *= 0x197E42DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketKindLocal : uint16_t {
    Static = 0,
    Streaming = 2,
    Sensor = 3,
    Ducked = 4,
    Staged = 8,
    Culled = 10,
    Unique = 12,
    Faded = 28,
    Queued = 9,
    OneShot = 11,
    Late = 13,
    Open = 14,
    Interpolated = 15
};
inline const char* toString(SocketKindLocal v) {
    switch (v) {
        case SocketKindLocal::Static: return "Static";
        case SocketKindLocal::Streaming: return "Streaming";
        case SocketKindLocal::Sensor: return "Sensor";
        case SocketKindLocal::Ducked: return "Ducked";
        case SocketKindLocal::Staged: return "Staged";
        case SocketKindLocal::Culled: return "Culled";
        case SocketKindLocal::Unique: return "Unique";
        case SocketKindLocal::Faded: return "Faded";
        case SocketKindLocal::Queued: return "Queued";
        case SocketKindLocal::OneShot: return "OneShot";
        case SocketKindLocal::Late: return "Late";
        case SocketKindLocal::Open: return "Open";
        case SocketKindLocal::Interpolated: return "Interpolated";
    }
    return "?";
}

inline uint32_t hashProbeMixShared(const void* data, size_t n, uint32_t seed = 0x3E76E2C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0C725869u; k = (k << 12) | (k >> 20); k *= 0x9542CF99u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7EFA1570u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0C725869u; t = (t << 12) | (t >> 20); t *= 0x9542CF99u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// SocketVecSparse: 3-component vector helpers.
struct SocketVecSparse { float x, y, z; };
inline SocketVecSparse operator+(SocketVecSparse a, SocketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecSparse operator-(SocketVecSparse a, SocketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecSparse operator*(SocketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecSparse a, SocketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecSparse cross(SocketVecSparse a, SocketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecSparse a) { return std::sqrt(dot(a, a)); }
inline SocketVecSparse normalize(SocketVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecSparse{0, 0, 0}; }
inline SocketVecSparse lerp(SocketVecSparse a, SocketVecSparse b, float t) { return a + (b - a) * t; }

enum class BoneKind : uint16_t {
    OneShot = 0,
    Ducked = 1,
    Reliable = 2,
    Pending = 3,
    Sensor = 16,
    Corrected = 5,
    Dirty = 6,
    Late = 7,
    Evicted = 32,
    Active = 18,
    Static = 10,
    Streaming = 22,
    Predicted = 12,
    Unreliable = 26
};
inline const char* toString(BoneKind v) {
    switch (v) {
        case BoneKind::OneShot: return "OneShot";
        case BoneKind::Ducked: return "Ducked";
        case BoneKind::Reliable: return "Reliable";
        case BoneKind::Pending: return "Pending";
        case BoneKind::Sensor: return "Sensor";
        case BoneKind::Corrected: return "Corrected";
        case BoneKind::Dirty: return "Dirty";
        case BoneKind::Late: return "Late";
        case BoneKind::Evicted: return "Evicted";
        case BoneKind::Active: return "Active";
        case BoneKind::Static: return "Static";
        case BoneKind::Streaming: return "Streaming";
        case BoneKind::Predicted: return "Predicted";
        case BoneKind::Unreliable: return "Unreliable";
    }
    return "?";
}

// GlyphVecLocal: 3-component vector helpers.
struct GlyphVecLocal { float x, y, z; };
inline GlyphVecLocal operator+(GlyphVecLocal a, GlyphVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLocal operator-(GlyphVecLocal a, GlyphVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLocal operator*(GlyphVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLocal a, GlyphVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLocal cross(GlyphVecLocal a, GlyphVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLocal a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLocal normalize(GlyphVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVecLocal{0, 0, 0}; }
inline GlyphVecLocal lerp(GlyphVecLocal a, GlyphVecLocal b, float t) { return a + (b - a) * t; }

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

// RegionVecFast: 3-component vector helpers.
struct RegionVecFast { float x, y, z; };
inline RegionVecFast operator+(RegionVecFast a, RegionVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecFast operator-(RegionVecFast a, RegionVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecFast operator*(RegionVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecFast a, RegionVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecFast cross(RegionVecFast a, RegionVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecFast a) { return std::sqrt(dot(a, a)); }
inline RegionVecFast normalize(RegionVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecFast{0, 0, 0}; }
inline RegionVecFast lerp(RegionVecFast a, RegionVecFast b, float t) { return a + (b - a) * t; }

} // namespace ath::render
