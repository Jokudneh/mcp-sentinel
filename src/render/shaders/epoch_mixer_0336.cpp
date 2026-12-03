// src/render/shaders/epoch_mixer_0336.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <cstdlib>
#include <condition_variable>
#include <cmath>
#include <array>
#include <memory>
#include "ath/render/cursor_heap_023d.h"
#include "ath/audio/island_table_0fd5.h"

namespace ath::render {

static constexpr const char* kBuild_0336 = "41.30-beta";

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// LayerRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LayerRegistry {
public:
    HandleLayerRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistry h) {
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

enum class ChunkState : uint16_t {
    Culled = 0,
    Evicted = 2,
    Stalled = 3,
    None = 4,
    Ducked = 8,
    Closed = 5,
    Resident = 6,
    Retired = 14,
    Authoritative = 16,
    Queued = 18,
    OneShot = 40,
    Pending = 44,
    Interpolated = 12,
    Unique = 26,
    Sensor = 15,
    Corrected = 60,
    Occluded = 17,
    Looping = 68
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Culled: return "Culled";
        case ChunkState::Evicted: return "Evicted";
        case ChunkState::Stalled: return "Stalled";
        case ChunkState::None: return "None";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Retired: return "Retired";
        case ChunkState::Authoritative: return "Authoritative";
        case ChunkState::Queued: return "Queued";
        case ChunkState::OneShot: return "OneShot";
        case ChunkState::Pending: return "Pending";
        case ChunkState::Interpolated: return "Interpolated";
        case ChunkState::Unique: return "Unique";
        case ChunkState::Sensor: return "Sensor";
        case ChunkState::Corrected: return "Corrected";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Looping: return "Looping";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0x1E3C2609.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x18E5840Fu, 0x0DB3440Du, 0x1556C002u, 0x1B66881Au, 0x03830C15u,
    0x16D5CC17u, 0x0E304818u, 0x0AB55C27u, 0x1250D828u, 0x0706182Au, 0x1FE39C25u,
    0x11D3D43Du, 0x09365032u, 0x1C609030u, 0x0485143Fu, 0x156AB84Eu, 0x0D8F3C41u,
    0x18D9FC43u, 0x003C784Cu, 0x0E0C3054u, 0x16E9B45Bu, 0x03BF7459u, 0x1B5AF056u,
    0x1FDFE469u, 0x073A6066u, 0x126CA064u, 0x0A89246Bu, 0x04B96C73u, 0x1C5CE87Cu,
    0x090A287Eu, 0x11EFAC71u, 0x16AD3C8Fu, 0x0E48B880u, 0x1B1E7882u, 0x03FBFC8Du,
    0x0DCBB495u, 0x152E309Au, 0x0078F098u, 0x189D7497u, 0x1C1860A8u, 0x04FDE4A7u,
    0x11AB24A5u, 0x094EA0AAu, 0x077EE8B2u, 0x1F9B6CBDu, 0x0ACDACBFu, 0x122828B0u,
    0x03C784C1u, 0x1B2200CEu, 0x0E74C0CCu, 0x169144C3u, 0x18A10CDBu, 0x004488D4u,
    0x151248D6u, 0x0DF7CCD9u, 0x0972D8E6u, 0x11975CE9u, 0x04C19CEBu, 0x1C2418E4u,
    0x121450FCu, 0x0AF1D4F3u, 0x1FA714F1u, 0x074290FEu, 0x1122350Du, 0x09C7B102u,
    0x1C917100u, 0x0474F50Fu, 0x0A44BD17u, 0x12A13918u, 0x07F7F91Au, 0x1F127D15u,
    0x1B97692Au, 0x0372ED25u, 0x16242D27u, 0x0EC1A928u, 0x00F1E130u, 0x1814653Fu,
    0x0D42A53Du, 0x15A72132u, 0x04488D43u, 0x1CAD094Cu, 0x09FBC94Eu, 0x111E4D41u,
    0x1F2E0559u, 0x07CB8156u, 0x129D4154u, 0x0A78C55Bu, 0x0EFDD164u, 0x1618556Bu,
    0x034E9569u, 0x1BAB1166u, 0x159B597Eu, 0x0D7EDD71u, 0x18281D73u, 0x00CD997Cu,
    0x078F0982u, 0x1F6A8D8Du, 0x0A3C4D8Fu, 0x12D9C980u, 0x1CE98198u, 0x040C0597u,
    0x115AC595u, 0x09BF419Au, 0x0D3A55A5u, 0x15DFD1AAu, 0x008911A8u, 0x186C95A7u,
    0x165CDDBFu, 0x0EB959B0u, 0x1BEF99B2u, 0x030A1DBDu, 0x12E5B1CCu, 0x0A0035C3u,
    0x1F56F5C1u, 0x07B371CEu, 0x098339D6u, 0x1166BDD9u, 0x04307DDBu, 0x1CD5F9D4u,
    0x1850EDEBu, 0x00B569E4u, 0x15E3A9E6u, 0x0D062DE9u, 0x033665F1u, 0x1BD3E1FEu,
    0x0E8521FCu, 0x1660A5F3u, 0x1E3C2609u, 0x06D9A206u, 0x138F6204u, 0x0B6AE60Bu,
    0x055AAE13u, 0x1DBF2A1Cu, 0x08E9EA1Eu, 0x100C6E11u, 0x14897A2Eu, 0x0C6CFE21u,
    0x193A3E23u, 0x01DFBA2Cu, 0x0FEFF234u, 0x170A763Bu, 0x025CB639u, 0x1AB93236u,
    0x0B569E47u, 0x13B31A48u, 0x06E5DA4Au, 0x1E005E45u, 0x1030165Du, 0x08D59252u,
    0x1D835250u, 0x0566D65Fu, 0x01E3C260u, 0x1906466Fu, 0x0C50866Du, 0x14B50262u,
    0x1A854A7Au, 0x0260CE75u, 0x17360E77u, 0x0FD38A78u, 0x08911A86u, 0x10749E89u,
    0x05225E8Bu, 0x1DC7DA84u, 0x13F7929Cu, 0x0B121693u, 0x1E44D691u, 0x06A1529Eu,
    0x022446A1u, 0x1AC1C2AEu, 0x0F9702ACu, 0x177286A3u, 0x1942CEBBu, 0x01A74AB4u,
    0x14F18AB6u, 0x0C140EB9u, 0x1DFBA2C8u, 0x051E26C7u, 0x1048E6C5u, 0x08AD62CAu,
    0x069D2AD2u, 0x1E78AEDDu, 0x0B2E6EDFu, 0x13CBEAD0u, 0x174EFEEFu, 0x0FAB7AE0u,
    0x1AFDBAE2u, 0x02183EEDu, 0x0C2876F5u, 0x14CDF2FAu, 0x019B32F8u, 0x197EB6F7u,
    0x0F1E1304u, 0x17FB970Bu, 0x02AD5709u, 0x1A48D306u, 0x14789B1Eu, 0x0C9D1F11u,
    0x19CBDF13u, 0x012E5B1Cu, 0x05AB4F23u, 0x1D4ECB2Cu, 0x08180B2Eu, 0x10FD8F21u,
    0x1ECDC739u, 0x06284336u, 0x137E8334u, 0x0B9B073Bu, 0x1A74AB4Au, 0x02912F45u,
    0x17C7EF47u, 0x0F226B48u, 0x01122350u, 0x19F7A75Fu, 0x0CA1675Du, 0x1444E352u,
    0x10C1F76Du, 0x08247362u, 0x1D72B360u, 0x0597376Fu, 0x0BA77F77u, 0x1342FB78u,
    0x06143B7Au, 0x1EF1BF75u, 0x19B32F8Bu, 0x0156AB84u, 0x14006B86u, 0x0CE5EF89u,
    0x02D5A791u, 0x1A30239Eu, 0x0F66E39Cu, 0x17836793u, 0x130673ACu, 0x0BE3F7A3u,
    0x1EB537A1u, 0x0650B3AEu, 0x0860FBB6u, 0x10857FB9u, 0x05D3BFBBu, 0x1D363BB4u,
    0x0CD997C5u, 0x143C13CAu, 0x016AD3C8u, 0x198F57C7u, 0x17BF1FDFu, 0x0F5A9BD0u,
    0x1A0C5BD2u, 0x02E9DFDDu, 0x066CCBE2u, 0x1E894FEDu, 0x0BDF8FEFu, 0x133A0BE0u,
    0x1D0A43F8u, 0x05EFC7F7u, 0x10B907F5u, 0x085C83FAu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
