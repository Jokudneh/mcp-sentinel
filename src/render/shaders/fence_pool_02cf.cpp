// src/render/shaders/fence_pool_02cf.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <memory>
#include <thread>
#include <cmath>
#include <array>
#include <functional>
#include <vector>
#include "ath/render/bone_planner_026a.h"

namespace ath::render {

static constexpr const char* kBuild_02cf = "41.30-beta";

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x8F942CE7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1B280DCFu; k = (k << 14) | (k >> 18); k *= 0xF1FBC5FBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x64238233u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1B280DCFu; t = (t << 14) | (t >> 18); t *= 0xF1FBC5FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryTableFast: reflected CRC table for polynomial 0x3546CFF1.
static const uint32_t kEntryTableFast[256] = {
    0x00000000u, 0x31AFDA2Fu, 0x09D22BBDu, 0x387DF192u, 0x13A4577Au, 0x220B8D55u,
    0x1A767CC7u, 0x2BD9A6E8u, 0x2748AEF4u, 0x16E774DBu, 0x2E9A8549u, 0x1F355F66u,
    0x34ECF98Eu, 0x054323A1u, 0x3D3ED233u, 0x0C91081Cu, 0x241CC20Bu, 0x15B31824u,
    0x2DCEE9B6u, 0x1C613399u, 0x37B89571u, 0x06174F5Eu, 0x3E6ABECCu, 0x0FC564E3u,
    0x03546CFFu, 0x32FBB6D0u, 0x0A864742u, 0x3B299D6Du, 0x10F03B85u, 0x215FE1AAu,
    0x19221038u, 0x288DCA17u, 0x22B41BF5u, 0x131BC1DAu, 0x2B663048u, 0x1AC9EA67u,
    0x31104C8Fu, 0x00BF96A0u, 0x38C26732u, 0x096DBD1Du, 0x05FCB501u, 0x34536F2Eu,
    0x0C2E9EBCu, 0x3D814493u, 0x1658E27Bu, 0x27F73854u, 0x1F8AC9C6u, 0x2E2513E9u,
    0x06A8D9FEu, 0x370703D1u, 0x0F7AF243u, 0x3ED5286Cu, 0x150C8E84u, 0x24A354ABu,
    0x1CDEA539u, 0x2D717F16u, 0x21E0770Au, 0x104FAD25u, 0x28325CB7u, 0x199D8698u,
    0x32442070u, 0x03EBFA5Fu, 0x3B960BCDu, 0x0A39D1E2u, 0x2FE5A809u, 0x1E4A7226u,
    0x263783B4u, 0x1798599Bu, 0x3C41FF73u, 0x0DEE255Cu, 0x3593D4CEu, 0x043C0EE1u,
    0x08AD06FDu, 0x3902DCD2u, 0x017F2D40u, 0x30D0F76Fu, 0x1B095187u, 0x2AA68BA8u,
    0x12DB7A3Au, 0x2374A015u, 0x0BF96A02u, 0x3A56B02Du, 0x022B41BFu, 0x33849B90u,
    0x185D3D78u, 0x29F2E757u, 0x118F16C5u, 0x2020CCEAu, 0x2CB1C4F6u, 0x1D1E1ED9u,
    0x2563EF4Bu, 0x14CC3564u, 0x3F15938Cu, 0x0EBA49A3u, 0x36C7B831u, 0x0768621Eu,
    0x0D51B3FCu, 0x3CFE69D3u, 0x04839841u, 0x352C426Eu, 0x1EF5E486u, 0x2F5A3EA9u,
    0x1727CF3Bu, 0x26881514u, 0x2A191D08u, 0x1BB6C727u, 0x23CB36B5u, 0x1264EC9Au,
    0x39BD4A72u, 0x0812905Du, 0x306F61CFu, 0x01C0BBE0u, 0x294D71F7u, 0x18E2ABD8u,
    0x209F5A4Au, 0x11308065u, 0x3AE9268Du, 0x0B46FCA2u, 0x333B0D30u, 0x0294D71Fu,
    0x0E05DF03u, 0x3FAA052Cu, 0x07D7F4BEu, 0x36782E91u, 0x1DA18879u, 0x2C0E5256u,
    0x1473A3C4u, 0x25DC79EBu, 0x3546CFF1u, 0x04E915DEu, 0x3C94E44Cu, 0x0D3B3E63u,
    0x26E2988Bu, 0x174D42A4u, 0x2F30B336u, 0x1E9F6919u, 0x120E6105u, 0x23A1BB2Au,
    0x1BDC4AB8u, 0x2A739097u, 0x01AA367Fu, 0x3005EC50u, 0x08781DC2u, 0x39D7C7EDu,
    0x115A0DFAu, 0x20F5D7D5u, 0x18882647u, 0x2927FC68u, 0x02FE5A80u, 0x335180AFu,
    0x0B2C713Du, 0x3A83AB12u, 0x3612A30Eu, 0x07BD7921u, 0x3FC088B3u, 0x0E6F529Cu,
    0x25B6F474u, 0x14192E5Bu, 0x2C64DFC9u, 0x1DCB05E6u, 0x17F2D404u, 0x265D0E2Bu,
    0x1E20FFB9u, 0x2F8F2596u, 0x0456837Eu, 0x35F95951u, 0x0D84A8C3u, 0x3C2B72ECu,
    0x30BA7AF0u, 0x0115A0DFu, 0x3968514Du, 0x08C78B62u, 0x231E2D8Au, 0x12B1F7A5u,
    0x2ACC0637u, 0x1B63DC18u, 0x33EE160Fu, 0x0241CC20u, 0x3A3C3DB2u, 0x0B93E79Du,
    0x204A4175u, 0x11E59B5Au, 0x29986AC8u, 0x1837B0E7u, 0x14A6B8FBu, 0x250962D4u,
    0x1D749346u, 0x2CDB4969u, 0x0702EF81u, 0x36AD35AEu, 0x0ED0C43Cu, 0x3F7F1E13u,
    0x1AA367F8u, 0x2B0CBDD7u, 0x13714C45u, 0x22DE966Au, 0x09073082u, 0x38A8EAADu,
    0x00D51B3Fu, 0x317AC110u, 0x3DEBC90Cu, 0x0C441323u, 0x3439E2B1u, 0x0596389Eu,
    0x2E4F9E76u, 0x1FE04459u, 0x279DB5CBu, 0x16326FE4u, 0x3EBFA5F3u, 0x0F107FDCu,
    0x376D8E4Eu, 0x06C25461u, 0x2D1BF289u, 0x1CB428A6u, 0x24C9D934u, 0x1566031Bu,
    0x19F70B07u, 0x2858D128u, 0x102520BAu, 0x218AFA95u, 0x0A535C7Du, 0x3BFC8652u,
    0x038177C0u, 0x322EADEFu, 0x38177C0Du, 0x09B8A622u, 0x31C557B0u, 0x006A8D9Fu,
    0x2BB32B77u, 0x1A1CF158u, 0x226100CAu, 0x13CEDAE5u, 0x1F5FD2F9u, 0x2EF008D6u,
    0x168DF944u, 0x2722236Bu, 0x0CFB8583u, 0x3D545FACu, 0x0529AE3Eu, 0x34867411u,
    0x1C0BBE06u, 0x2DA46429u, 0x15D995BBu, 0x24764F94u, 0x0FAFE97Cu, 0x3E003353u,
    0x067DC2C1u, 0x37D218EEu, 0x3B4310F2u, 0x0AECCADDu, 0x32913B4Fu, 0x033EE160u,
    0x28E74788u, 0x19489DA7u, 0x21356C35u, 0x109AB61Au,
};
inline uint32_t crcEntryTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x2C740DDBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF699BF99u; k = (k << 11) | (k >> 21); k *= 0x88F5C0C1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE8E0DFF9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF699BF99u; t = (t << 11) | (t >> 21); t *= 0x88F5C0C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistrySparse { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistrySparse {
public:
    HandleReplicaRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistrySparse h) {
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// EntryVecDense: 3-component vector helpers.
struct EntryVecDense { float x, y, z; };
inline EntryVecDense operator+(EntryVecDense a, EntryVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecDense operator-(EntryVecDense a, EntryVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecDense operator*(EntryVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecDense a, EntryVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecDense cross(EntryVecDense a, EntryVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecDense a) { return std::sqrt(dot(a, a)); }
inline EntryVecDense normalize(EntryVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecDense{0, 0, 0}; }
inline EntryVecDense lerp(EntryVecDense a, EntryVecDense b, float t) { return a + (b - a) * t; }

enum class CursorKind : uint16_t {
    Ready = 0,
    Corrected = 1,
    Sensor = 8,
    Lost = 12,
    Draining = 4,
    Resident = 20,
    Idle = 6,
    Authoritative = 14,
    Clean = 9,
    Unique = 36,
    Culled = 40,
    Sleeping = 11,
    Sequenced = 13
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Ready: return "Ready";
        case CursorKind::Corrected: return "Corrected";
        case CursorKind::Sensor: return "Sensor";
        case CursorKind::Lost: return "Lost";
        case CursorKind::Draining: return "Draining";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Idle: return "Idle";
        case CursorKind::Authoritative: return "Authoritative";
        case CursorKind::Clean: return "Clean";
        case CursorKind::Unique: return "Unique";
        case CursorKind::Culled: return "Culled";
        case CursorKind::Sleeping: return "Sleeping";
        case CursorKind::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class TicketModeMt : uint16_t {
    Unique = 0,
    Late = 2,
    Awake = 4,
    Dynamic = 6,
    Draining = 8,
    Open = 10,
    Lost = 24,
    Locked = 7,
    Idle = 16,
    Resolved = 9,
    Stalled = 20,
    Predicted = 44,
    Retired = 12,
    Corrected = 26,
    Queued = 28,
    Duplicate = 15,
    Resident = 17,
    Occluded = 34,
    Sequenced = 18,
    Faded = 38,
    Interpolated = 80,
    Pending = 42,
    OneShot = 22,
    Static = 92,
    Looping = 48,
    Shared = 25,
    Authoritative = 27,
    Ducked = 54,
    Active = 29,
    Visible = 116,
    Unreliable = 120,
    Staged = 62
};
inline const char* toString(TicketModeMt v) {
    switch (v) {
        case TicketModeMt::Unique: return "Unique";
        case TicketModeMt::Late: return "Late";
        case TicketModeMt::Awake: return "Awake";
        case TicketModeMt::Dynamic: return "Dynamic";
        case TicketModeMt::Draining: return "Draining";
        case TicketModeMt::Open: return "Open";
        case TicketModeMt::Lost: return "Lost";
        case TicketModeMt::Locked: return "Locked";
        case TicketModeMt::Idle: return "Idle";
        case TicketModeMt::Resolved: return "Resolved";
        case TicketModeMt::Stalled: return "Stalled";
        case TicketModeMt::Predicted: return "Predicted";
        case TicketModeMt::Retired: return "Retired";
        case TicketModeMt::Corrected: return "Corrected";
        case TicketModeMt::Queued: return "Queued";
        case TicketModeMt::Duplicate: return "Duplicate";
        case TicketModeMt::Resident: return "Resident";
        case TicketModeMt::Occluded: return "Occluded";
        case TicketModeMt::Sequenced: return "Sequenced";
        case TicketModeMt::Faded: return "Faded";
        case TicketModeMt::Interpolated: return "Interpolated";
        case TicketModeMt::Pending: return "Pending";
        case TicketModeMt::OneShot: return "OneShot";
        case TicketModeMt::Static: return "Static";
        case TicketModeMt::Looping: return "Looping";
        case TicketModeMt::Shared: return "Shared";
        case TicketModeMt::Authoritative: return "Authoritative";
        case TicketModeMt::Ducked: return "Ducked";
        case TicketModeMt::Active: return "Active";
        case TicketModeMt::Visible: return "Visible";
        case TicketModeMt::Unreliable: return "Unreliable";
        case TicketModeMt::Staged: return "Staged";
    }
    return "?";
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixMt(const void* data, size_t n, uint32_t seed = 0x7AC72883u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7836E473u; k = (k << 13) | (k >> 19); k *= 0x0E2E08E3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x261B95E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7836E473u; t = (t << 13) | (t >> 19); t *= 0x0E2E08E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x1D5C71EBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x695CC687u; k = (k << 12) | (k >> 20); k *= 0x1B900E5Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6F4F35A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x695CC687u; t = (t << 12) | (t >> 20); t *= 0x1B900E5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x24784187u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B6F0B69u; k = (k << 11) | (k >> 21); k *= 0x5BC4656Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5896E003u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B6F0B69u; t = (t << 11) | (t >> 21); t *= 0x5BC4656Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVecOrdered: 3-component vector helpers.
struct ProbeVecOrdered { float x, y, z; };
inline ProbeVecOrdered operator+(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecOrdered operator-(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecOrdered operator*(ProbeVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecOrdered a, ProbeVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecOrdered cross(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ProbeVecOrdered normalize(ProbeVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecOrdered{0, 0, 0}; }
inline ProbeVecOrdered lerp(ProbeVecOrdered a, ProbeVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0xAB10931Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF22DACE9u; k = (k << 13) | (k >> 19); k *= 0x8AFCA1A5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8902B69Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF22DACE9u; t = (t << 13) | (t >> 19); t *= 0x8AFCA1A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// LayerRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryEx { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LayerRegistryEx {
public:
    HandleLayerRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryEx h) {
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

} // namespace ath::render
