// src/render/resources/ticket_arena_01de.cpp
// ath engine 41.30-beta -- render/resources
#include <thread>
#include <cstdint>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <utility>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace ath::render {

static constexpr const char* kBuild_01de = "41.30-beta";

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x0E81D127u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A45D9B5u; k = (k << 17) | (k >> 15); k *= 0x4CC348FFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x49500F04u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A45D9B5u; t = (t << 17) | (t >> 15); t *= 0x4CC348FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class PixelRegistryLite {
public:
    HandlePixelRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryLite h) {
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

// SlotTableSparse: reflected CRC table for polynomial 0xB5F74901.
static const uint32_t kSlotTableSparse[256] = {
    0x00000000u, 0xD9832B8Fu, 0xD8E8C51Du, 0x016BEE92u, 0xDA3F1839u, 0x03BC33B6u,
    0x02D7DD24u, 0xDB54F6ABu, 0xDF90A271u, 0x061389FEu, 0x0778676Cu, 0xDEFB4CE3u,
    0x05AFBA48u, 0xDC2C91C7u, 0xDD477F55u, 0x04C454DAu, 0xD4CFD6E1u, 0x0D4CFD6Eu,
    0x0C2713FCu, 0xD5A43873u, 0x0EF0CED8u, 0xD773E557u, 0xD6180BC5u, 0x0F9B204Au,
    0x0B5F7490u, 0xD2DC5F1Fu, 0xD3B7B18Du, 0x0A349A02u, 0xD1606CA9u, 0x08E34726u,
    0x0988A9B4u, 0xD00B823Bu, 0xC2713FC1u, 0x1BF2144Eu, 0x1A99FADCu, 0xC31AD153u,
    0x184E27F8u, 0xC1CD0C77u, 0xC0A6E2E5u, 0x1925C96Au, 0x1DE19DB0u, 0xC462B63Fu,
    0xC50958ADu, 0x1C8A7322u, 0xC7DE8589u, 0x1E5DAE06u, 0x1F364094u, 0xC6B56B1Bu,
    0x16BEE920u, 0xCF3DC2AFu, 0xCE562C3Du, 0x17D507B2u, 0xCC81F119u, 0x1502DA96u,
    0x14693404u, 0xCDEA1F8Bu, 0xC92E4B51u, 0x10AD60DEu, 0x11C68E4Cu, 0xC845A5C3u,
    0x13115368u, 0xCA9278E7u, 0xCBF99675u, 0x127ABDFAu, 0xEF0CED81u, 0x368FC60Eu,
    0x37E4289Cu, 0xEE670313u, 0x3533F5B8u, 0xECB0DE37u, 0xEDDB30A5u, 0x34581B2Au,
    0x309C4FF0u, 0xE91F647Fu, 0xE8748AEDu, 0x31F7A162u, 0xEAA357C9u, 0x33207C46u,
    0x324B92D4u, 0xEBC8B95Bu, 0x3BC33B60u, 0xE24010EFu, 0xE32BFE7Du, 0x3AA8D5F2u,
    0xE1FC2359u, 0x387F08D6u, 0x3914E644u, 0xE097CDCBu, 0xE4539911u, 0x3DD0B29Eu,
    0x3CBB5C0Cu, 0xE5387783u, 0x3E6C8128u, 0xE7EFAAA7u, 0xE6844435u, 0x3F076FBAu,
    0x2D7DD240u, 0xF4FEF9CFu, 0xF595175Du, 0x2C163CD2u, 0xF742CA79u, 0x2EC1E1F6u,
    0x2FAA0F64u, 0xF62924EBu, 0xF2ED7031u, 0x2B6E5BBEu, 0x2A05B52Cu, 0xF3869EA3u,
    0x28D26808u, 0xF1514387u, 0xF03AAD15u, 0x29B9869Au, 0xF9B204A1u, 0x20312F2Eu,
    0x215AC1BCu, 0xF8D9EA33u, 0x238D1C98u, 0xFA0E3717u, 0xFB65D985u, 0x22E6F20Au,
    0x2622A6D0u, 0xFFA18D5Fu, 0xFECA63CDu, 0x27494842u, 0xFC1DBEE9u, 0x259E9566u,
    0x24F57BF4u, 0xFD76507Bu, 0xB5F74901u, 0x6C74628Eu, 0x6D1F8C1Cu, 0xB49CA793u,
    0x6FC85138u, 0xB64B7AB7u, 0xB7209425u, 0x6EA3BFAAu, 0x6A67EB70u, 0xB3E4C0FFu,
    0xB28F2E6Du, 0x6B0C05E2u, 0xB058F349u, 0x69DBD8C6u, 0x68B03654u, 0xB1331DDBu,
    0x61389FE0u, 0xB8BBB46Fu, 0xB9D05AFDu, 0x60537172u, 0xBB0787D9u, 0x6284AC56u,
    0x63EF42C4u, 0xBA6C694Bu, 0xBEA83D91u, 0x672B161Eu, 0x6640F88Cu, 0xBFC3D303u,
    0x649725A8u, 0xBD140E27u, 0xBC7FE0B5u, 0x65FCCB3Au, 0x778676C0u, 0xAE055D4Fu,
    0xAF6EB3DDu, 0x76ED9852u, 0xADB96EF9u, 0x743A4576u, 0x7551ABE4u, 0xACD2806Bu,
    0xA816D4B1u, 0x7195FF3Eu, 0x70FE11ACu, 0xA97D3A23u, 0x7229CC88u, 0xABAAE707u,
    0xAAC10995u, 0x7342221Au, 0xA349A021u, 0x7ACA8BAEu, 0x7BA1653Cu, 0xA2224EB3u,
    0x7976B818u, 0xA0F59397u, 0xA19E7D05u, 0x781D568Au, 0x7CD90250u, 0xA55A29DFu,
    0xA431C74Du, 0x7DB2ECC2u, 0xA6E61A69u, 0x7F6531E6u, 0x7E0EDF74u, 0xA78DF4FBu,
    0x5AFBA480u, 0x83788F0Fu, 0x8213619Du, 0x5B904A12u, 0x80C4BCB9u, 0x59479736u,
    0x582C79A4u, 0x81AF522Bu, 0x856B06F1u, 0x5CE82D7Eu, 0x5D83C3ECu, 0x8400E863u,
    0x5F541EC8u, 0x86D73547u, 0x87BCDBD5u, 0x5E3FF05Au, 0x8E347261u, 0x57B759EEu,
    0x56DCB77Cu, 0x8F5F9CF3u, 0x540B6A58u, 0x8D8841D7u, 0x8CE3AF45u, 0x556084CAu,
    0x51A4D010u, 0x8827FB9Fu, 0x894C150Du, 0x50CF3E82u, 0x8B9BC829u, 0x5218E3A6u,
    0x53730D34u, 0x8AF026BBu, 0x988A9B41u, 0x4109B0CEu, 0x40625E5Cu, 0x99E175D3u,
    0x42B58378u, 0x9B36A8F7u, 0x9A5D4665u, 0x43DE6DEAu, 0x471A3930u, 0x9E9912BFu,
    0x9FF2FC2Du, 0x4671D7A2u, 0x9D252109u, 0x44A60A86u, 0x45CDE414u, 0x9C4ECF9Bu,
    0x4C454DA0u, 0x95C6662Fu, 0x94AD88BDu, 0x4D2EA332u, 0x967A5599u, 0x4FF97E16u,
    0x4E929084u, 0x9711BB0Bu, 0x93D5EFD1u, 0x4A56C45Eu, 0x4B3D2ACCu, 0x92BE0143u,
    0x49EAF7E8u, 0x9069DC67u, 0x910232F5u, 0x4881197Au,
};
inline uint32_t crcSlotTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BatchStateEx : uint16_t {
    Unique = 0,
    Interpolated = 1,
    Ducked = 2,
    Resident = 6,
    Awake = 4,
    Unreliable = 5,
    Resolved = 7,
    Stalled = 8,
    Clean = 9,
    Ready = 18,
    Staged = 10,
    Corrected = 11,
    Dynamic = 24,
    Draining = 13,
    Faded = 14,
    Sensor = 15,
    Kinematic = 16,
    Looping = 17,
    Sequenced = 36,
    Acked = 19,
    Static = 40,
    Late = 21,
    Streaming = 44,
    None = 92,
    Ordered = 48,
    Culled = 25,
    Predicted = 26,
    Lost = 27
};
inline const char* toString(BatchStateEx v) {
    switch (v) {
        case BatchStateEx::Unique: return "Unique";
        case BatchStateEx::Interpolated: return "Interpolated";
        case BatchStateEx::Ducked: return "Ducked";
        case BatchStateEx::Resident: return "Resident";
        case BatchStateEx::Awake: return "Awake";
        case BatchStateEx::Unreliable: return "Unreliable";
        case BatchStateEx::Resolved: return "Resolved";
        case BatchStateEx::Stalled: return "Stalled";
        case BatchStateEx::Clean: return "Clean";
        case BatchStateEx::Ready: return "Ready";
        case BatchStateEx::Staged: return "Staged";
        case BatchStateEx::Corrected: return "Corrected";
        case BatchStateEx::Dynamic: return "Dynamic";
        case BatchStateEx::Draining: return "Draining";
        case BatchStateEx::Faded: return "Faded";
        case BatchStateEx::Sensor: return "Sensor";
        case BatchStateEx::Kinematic: return "Kinematic";
        case BatchStateEx::Looping: return "Looping";
        case BatchStateEx::Sequenced: return "Sequenced";
        case BatchStateEx::Acked: return "Acked";
        case BatchStateEx::Static: return "Static";
        case BatchStateEx::Late: return "Late";
        case BatchStateEx::Streaming: return "Streaming";
        case BatchStateEx::None: return "None";
        case BatchStateEx::Ordered: return "Ordered";
        case BatchStateEx::Culled: return "Culled";
        case BatchStateEx::Predicted: return "Predicted";
        case BatchStateEx::Lost: return "Lost";
    }
    return "?";
}

inline uint32_t hashInputMixShared(const void* data, size_t n, uint32_t seed = 0x5E9EAE34u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB733227u; k = (k << 17) | (k >> 15); k *= 0x39E40AAFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x272411CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB733227u; t = (t << 17) | (t >> 15); t *= 0x39E40AAFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryStable { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PixelRegistryStable {
public:
    HandlePixelRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryStable h) {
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

enum class RegionKind : uint16_t {
    Active = 0,
    Occluded = 2,
    Streaming = 4,
    Queued = 3,
    Corrected = 8,
    Unreliable = 20,
    Ducked = 24,
    Sensor = 7,
    Sequenced = 16,
    Kinematic = 9,
    Retired = 10,
    Lost = 11,
    Stalled = 25,
    Late = 52,
    Resident = 56,
    Pending = 15,
    Visible = 32,
    Dynamic = 68,
    None = 18,
    Interpolated = 19,
    Looping = 21,
    Static = 84,
    Ready = 22,
    Ordered = 23,
    Faded = 26,
    Resolved = 50,
    Open = 27,
    Draining = 28,
    Reliable = 57,
    Authoritative = 29,
    Unique = 60,
    Dirty = 31
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Active: return "Active";
        case RegionKind::Occluded: return "Occluded";
        case RegionKind::Streaming: return "Streaming";
        case RegionKind::Queued: return "Queued";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Unreliable: return "Unreliable";
        case RegionKind::Ducked: return "Ducked";
        case RegionKind::Sensor: return "Sensor";
        case RegionKind::Sequenced: return "Sequenced";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Retired: return "Retired";
        case RegionKind::Lost: return "Lost";
        case RegionKind::Stalled: return "Stalled";
        case RegionKind::Late: return "Late";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Pending: return "Pending";
        case RegionKind::Visible: return "Visible";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::None: return "None";
        case RegionKind::Interpolated: return "Interpolated";
        case RegionKind::Looping: return "Looping";
        case RegionKind::Static: return "Static";
        case RegionKind::Ready: return "Ready";
        case RegionKind::Ordered: return "Ordered";
        case RegionKind::Faded: return "Faded";
        case RegionKind::Resolved: return "Resolved";
        case RegionKind::Open: return "Open";
        case RegionKind::Draining: return "Draining";
        case RegionKind::Reliable: return "Reliable";
        case RegionKind::Authoritative: return "Authoritative";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Dirty: return "Dirty";
    }
    return "?";
}

enum class TokenKind : uint16_t {
    Late = 0,
    Ordered = 1,
    Resolved = 4,
    Ducked = 12,
    Closed = 5,
    Occluded = 10,
    Streaming = 24,
    OneShot = 7,
    Visible = 8,
    Queued = 36,
    Locked = 40,
    Resident = 11,
    Looping = 13,
    Staged = 14,
    Interpolated = 15,
    Shared = 60,
    Dynamic = 16,
    Acked = 17,
    Lost = 18,
    Active = 19,
    Kinematic = 80,
    Sequenced = 21,
    Stalled = 22,
    Culled = 46,
    Evicted = 25,
    None = 100,
    Retired = 26,
    Idle = 108,
    Sleeping = 28,
    Dirty = 116,
    Faded = 30,
    Static = 31,
    Trigger = 32,
    Sensor = 33,
    Open = 68,
    Duplicate = 70,
    Clean = 37,
    Awake = 74,
    Unique = 76,
    Corrected = 39
};
inline const char* toString(TokenKind v) {
    switch (v) {
        case TokenKind::Late: return "Late";
        case TokenKind::Ordered: return "Ordered";
        case TokenKind::Resolved: return "Resolved";
        case TokenKind::Ducked: return "Ducked";
        case TokenKind::Closed: return "Closed";
        case TokenKind::Occluded: return "Occluded";
        case TokenKind::Streaming: return "Streaming";
        case TokenKind::OneShot: return "OneShot";
        case TokenKind::Visible: return "Visible";
        case TokenKind::Queued: return "Queued";
        case TokenKind::Locked: return "Locked";
        case TokenKind::Resident: return "Resident";
        case TokenKind::Looping: return "Looping";
        case TokenKind::Staged: return "Staged";
        case TokenKind::Interpolated: return "Interpolated";
        case TokenKind::Shared: return "Shared";
        case TokenKind::Dynamic: return "Dynamic";
        case TokenKind::Acked: return "Acked";
        case TokenKind::Lost: return "Lost";
        case TokenKind::Active: return "Active";
        case TokenKind::Kinematic: return "Kinematic";
        case TokenKind::Sequenced: return "Sequenced";
        case TokenKind::Stalled: return "Stalled";
        case TokenKind::Culled: return "Culled";
        case TokenKind::Evicted: return "Evicted";
        case TokenKind::None: return "None";
        case TokenKind::Retired: return "Retired";
        case TokenKind::Idle: return "Idle";
        case TokenKind::Sleeping: return "Sleeping";
        case TokenKind::Dirty: return "Dirty";
        case TokenKind::Faded: return "Faded";
        case TokenKind::Static: return "Static";
        case TokenKind::Trigger: return "Trigger";
        case TokenKind::Sensor: return "Sensor";
        case TokenKind::Open: return "Open";
        case TokenKind::Duplicate: return "Duplicate";
        case TokenKind::Clean: return "Clean";
        case TokenKind::Awake: return "Awake";
        case TokenKind::Unique: return "Unique";
        case TokenKind::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
