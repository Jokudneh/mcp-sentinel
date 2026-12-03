// src/render/post/token_tree_034c.cpp
// ath engine 41.30-beta -- render/post
#include <thread>
#include <array>
#include <cstdlib>
#include <string>
#include <memory>
#include <cstdint>
#include <mutex>
#include <cmath>
#include "ath/render/voice_filter_0ff5.h"

namespace ath::render {

static constexpr const char* kBuild_034c = "41.30-beta";

enum class FenceMode : uint16_t {
    Ordered = 0,
    Active = 2,
    Lost = 3,
    Sensor = 6,
    Queued = 16,
    Muted = 10,
    Locked = 7,
    Open = 14,
    OneShot = 32,
    Trigger = 9,
    Evicted = 40,
    Unique = 11,
    Kinematic = 24,
    Interpolated = 52,
    Culled = 56,
    Late = 30,
    Resident = 17,
    Static = 34,
    Duplicate = 18,
    Retired = 19,
    Pending = 41,
    Streaming = 21,
    Ducked = 22,
    Staged = 46,
    Faded = 96,
    Occluded = 25,
    Predicted = 26
};
inline const char* toString(FenceMode v) {
    switch (v) {
        case FenceMode::Ordered: return "Ordered";
        case FenceMode::Active: return "Active";
        case FenceMode::Lost: return "Lost";
        case FenceMode::Sensor: return "Sensor";
        case FenceMode::Queued: return "Queued";
        case FenceMode::Muted: return "Muted";
        case FenceMode::Locked: return "Locked";
        case FenceMode::Open: return "Open";
        case FenceMode::OneShot: return "OneShot";
        case FenceMode::Trigger: return "Trigger";
        case FenceMode::Evicted: return "Evicted";
        case FenceMode::Unique: return "Unique";
        case FenceMode::Kinematic: return "Kinematic";
        case FenceMode::Interpolated: return "Interpolated";
        case FenceMode::Culled: return "Culled";
        case FenceMode::Late: return "Late";
        case FenceMode::Resident: return "Resident";
        case FenceMode::Static: return "Static";
        case FenceMode::Duplicate: return "Duplicate";
        case FenceMode::Retired: return "Retired";
        case FenceMode::Pending: return "Pending";
        case FenceMode::Streaming: return "Streaming";
        case FenceMode::Ducked: return "Ducked";
        case FenceMode::Staged: return "Staged";
        case FenceMode::Faded: return "Faded";
        case FenceMode::Occluded: return "Occluded";
        case FenceMode::Predicted: return "Predicted";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0x76291A4B.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x065667F9u, 0x0CACCFF2u, 0x0AFAA80Bu, 0x19599FE4u, 0x1F0FF81Du,
    0x15F55016u, 0x13A337EFu, 0x32B33FC8u, 0x34E55831u, 0x3E1FF03Au, 0x384997C3u,
    0x2BEAA02Cu, 0x2DBCC7D5u, 0x27466FDEu, 0x21100827u, 0x65667F90u, 0x63301869u,
    0x69CAB062u, 0x6F9CD79Bu, 0x7C3FE074u, 0x7A69878Du, 0x70932F86u, 0x76C5487Fu,
    0x57D54058u, 0x518327A1u, 0x5B798FAAu, 0x5D2FE853u, 0x4E8CDFBCu, 0x48DAB845u,
    0x4220104Eu, 0x447677B7u, 0x269ECBB7u, 0x20C8AC4Eu, 0x2A320445u, 0x2C6463BCu,
    0x3FC75453u, 0x399133AAu, 0x336B9BA1u, 0x353DFC58u, 0x142DF47Fu, 0x127B9386u,
    0x18813B8Du, 0x1ED75C74u, 0x0D746B9Bu, 0x0B220C62u, 0x01D8A469u, 0x078EC390u,
    0x43F8B427u, 0x45AED3DEu, 0x4F547BD5u, 0x49021C2Cu, 0x5AA12BC3u, 0x5CF74C3Au,
    0x560DE431u, 0x505B83C8u, 0x714B8BEFu, 0x771DEC16u, 0x7DE7441Du, 0x7BB123E4u,
    0x6812140Bu, 0x6E4473F2u, 0x64BEDBF9u, 0x62E8BC00u, 0x4D3D976Eu, 0x4B6BF097u,
    0x4191589Cu, 0x47C73F65u, 0x5464088Au, 0x52326F73u, 0x58C8C778u, 0x5E9EA081u,
    0x7F8EA8A6u, 0x79D8CF5Fu, 0x73226754u, 0x757400ADu, 0x66D73742u, 0x608150BBu,
    0x6A7BF8B0u, 0x6C2D9F49u, 0x285BE8FEu, 0x2E0D8F07u, 0x24F7270Cu, 0x22A140F5u,
    0x3102771Au, 0x375410E3u, 0x3DAEB8E8u, 0x3BF8DF11u, 0x1AE8D736u, 0x1CBEB0CFu,
    0x164418C4u, 0x10127F3Du, 0x03B148D2u, 0x05E72F2Bu, 0x0F1D8720u, 0x094BE0D9u,
    0x6BA35CD9u, 0x6DF53B20u, 0x670F932Bu, 0x6159F4D2u, 0x72FAC33Du, 0x74ACA4C4u,
    0x7E560CCFu, 0x78006B36u, 0x59106311u, 0x5F4604E8u, 0x55BCACE3u, 0x53EACB1Au,
    0x4049FCF5u, 0x461F9B0Cu, 0x4CE53307u, 0x4AB354FEu, 0x0EC52349u, 0x089344B0u,
    0x0269ECBBu, 0x043F8B42u, 0x179CBCADu, 0x11CADB54u, 0x1B30735Fu, 0x1D6614A6u,
    0x3C761C81u, 0x3A207B78u, 0x30DAD373u, 0x368CB48Au, 0x252F8365u, 0x2379E49Cu,
    0x29834C97u, 0x2FD52B6Eu, 0x76291A4Bu, 0x707F7DB2u, 0x7A85D5B9u, 0x7CD3B240u,
    0x6F7085AFu, 0x6926E256u, 0x63DC4A5Du, 0x658A2DA4u, 0x449A2583u, 0x42CC427Au,
    0x4836EA71u, 0x4E608D88u, 0x5DC3BA67u, 0x5B95DD9Eu, 0x516F7595u, 0x5739126Cu,
    0x134F65DBu, 0x15190222u, 0x1FE3AA29u, 0x19B5CDD0u, 0x0A16FA3Fu, 0x0C409DC6u,
    0x06BA35CDu, 0x00EC5234u, 0x21FC5A13u, 0x27AA3DEAu, 0x2D5095E1u, 0x2B06F218u,
    0x38A5C5F7u, 0x3EF3A20Eu, 0x34090A05u, 0x325F6DFCu, 0x50B7D1FCu, 0x56E1B605u,
    0x5C1B1E0Eu, 0x5A4D79F7u, 0x49EE4E18u, 0x4FB829E1u, 0x454281EAu, 0x4314E613u,
    0x6204EE34u, 0x645289CDu, 0x6EA821C6u, 0x68FE463Fu, 0x7B5D71D0u, 0x7D0B1629u,
    0x77F1BE22u, 0x71A7D9DBu, 0x35D1AE6Cu, 0x3387C995u, 0x397D619Eu, 0x3F2B0667u,
    0x2C883188u, 0x2ADE5671u, 0x2024FE7Au, 0x26729983u, 0x076291A4u, 0x0134F65Du,
    0x0BCE5E56u, 0x0D9839AFu, 0x1E3B0E40u, 0x186D69B9u, 0x1297C1B2u, 0x14C1A64Bu,
    0x3B148D25u, 0x3D42EADCu, 0x37B842D7u, 0x31EE252Eu, 0x224D12C1u, 0x241B7538u,
    0x2EE1DD33u, 0x28B7BACAu, 0x09A7B2EDu, 0x0FF1D514u, 0x050B7D1Fu, 0x035D1AE6u,
    0x10FE2D09u, 0x16A84AF0u, 0x1C52E2FBu, 0x1A048502u, 0x5E72F2B5u, 0x5824954Cu,
    0x52DE3D47u, 0x54885ABEu, 0x472B6D51u, 0x417D0AA8u, 0x4B87A2A3u, 0x4DD1C55Au,
    0x6CC1CD7Du, 0x6A97AA84u, 0x606D028Fu, 0x663B6576u, 0x75985299u, 0x73CE3560u,
    0x79349D6Bu, 0x7F62FA92u, 0x1D8A4692u, 0x1BDC216Bu, 0x11268960u, 0x1770EE99u,
    0x04D3D976u, 0x0285BE8Fu, 0x087F1684u, 0x0E29717Du, 0x2F39795Au, 0x296F1EA3u,
    0x2395B6A8u, 0x25C3D151u, 0x3660E6BEu, 0x30368147u, 0x3ACC294Cu, 0x3C9A4EB5u,
    0x78EC3902u, 0x7EBA5EFBu, 0x7440F6F0u, 0x72169109u, 0x61B5A6E6u, 0x67E3C11Fu,
    0x6D196914u, 0x6B4F0EEDu, 0x4A5F06CAu, 0x4C096133u, 0x46F3C938u, 0x40A5AEC1u,
    0x5306992Eu, 0x5550FED7u, 0x5FAA56DCu, 0x59FC3125u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ChannelRegistryEx {
public:
    HandleChannelRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryEx h) {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xFC7B563Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4B7465B1u; k = (k << 15) | (k >> 17); k *= 0xBE93296Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE5842725u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4B7465B1u; t = (t << 15) | (t >> 17); t *= 0xBE93296Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xF490F7B4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5AFB92CFu; k = (k << 17) | (k >> 15); k *= 0x174613B5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2C152D3Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5AFB92CFu; t = (t << 17) | (t >> 15); t *= 0x174613B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellMode : uint16_t {
    Predicted = 0,
    Pending = 2,
    Staged = 3,
    Faded = 12,
    Occluded = 16,
    Clean = 5,
    OneShot = 6,
    Corrected = 28,
    Stalled = 32,
    Locked = 36,
    Unreliable = 40,
    Authoritative = 11,
    Retired = 13,
    Draining = 14,
    Ordered = 15,
    Static = 30,
    Acked = 17,
    Ducked = 68,
    Active = 18
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Predicted: return "Predicted";
        case CellMode::Pending: return "Pending";
        case CellMode::Staged: return "Staged";
        case CellMode::Faded: return "Faded";
        case CellMode::Occluded: return "Occluded";
        case CellMode::Clean: return "Clean";
        case CellMode::OneShot: return "OneShot";
        case CellMode::Corrected: return "Corrected";
        case CellMode::Stalled: return "Stalled";
        case CellMode::Locked: return "Locked";
        case CellMode::Unreliable: return "Unreliable";
        case CellMode::Authoritative: return "Authoritative";
        case CellMode::Retired: return "Retired";
        case CellMode::Draining: return "Draining";
        case CellMode::Ordered: return "Ordered";
        case CellMode::Static: return "Static";
        case CellMode::Acked: return "Acked";
        case CellMode::Ducked: return "Ducked";
        case CellMode::Active: return "Active";
    }
    return "?";
}

enum class EpochKindSparse : uint16_t {
    None = 0,
    Clean = 4,
    Retired = 8,
    Dirty = 12,
    Shared = 16,
    Culled = 5,
    Looping = 6,
    Sensor = 7,
    Visible = 17,
    Ducked = 9,
    Unreliable = 20,
    Closed = 11,
    Resolved = 13,
    Authoritative = 14,
    Ordered = 28,
    Trigger = 15,
    Unique = 18,
    Resident = 34,
    Static = 19,
    Lost = 21,
    Stalled = 22,
    Ready = 23,
    Awake = 44,
    Dynamic = 92,
    Sequenced = 96,
    Corrected = 50,
    Locked = 26,
    Muted = 108,
    Pending = 29
};
inline const char* toString(EpochKindSparse v) {
    switch (v) {
        case EpochKindSparse::None: return "None";
        case EpochKindSparse::Clean: return "Clean";
        case EpochKindSparse::Retired: return "Retired";
        case EpochKindSparse::Dirty: return "Dirty";
        case EpochKindSparse::Shared: return "Shared";
        case EpochKindSparse::Culled: return "Culled";
        case EpochKindSparse::Looping: return "Looping";
        case EpochKindSparse::Sensor: return "Sensor";
        case EpochKindSparse::Visible: return "Visible";
        case EpochKindSparse::Ducked: return "Ducked";
        case EpochKindSparse::Unreliable: return "Unreliable";
        case EpochKindSparse::Closed: return "Closed";
        case EpochKindSparse::Resolved: return "Resolved";
        case EpochKindSparse::Authoritative: return "Authoritative";
        case EpochKindSparse::Ordered: return "Ordered";
        case EpochKindSparse::Trigger: return "Trigger";
        case EpochKindSparse::Unique: return "Unique";
        case EpochKindSparse::Resident: return "Resident";
        case EpochKindSparse::Static: return "Static";
        case EpochKindSparse::Lost: return "Lost";
        case EpochKindSparse::Stalled: return "Stalled";
        case EpochKindSparse::Ready: return "Ready";
        case EpochKindSparse::Awake: return "Awake";
        case EpochKindSparse::Dynamic: return "Dynamic";
        case EpochKindSparse::Sequenced: return "Sequenced";
        case EpochKindSparse::Corrected: return "Corrected";
        case EpochKindSparse::Locked: return "Locked";
        case EpochKindSparse::Muted: return "Muted";
        case EpochKindSparse::Pending: return "Pending";
    }
    return "?";
}

} // namespace ath::render
