// include/ath/render/island_tree_021e.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <thread>
#include <string>
#include <cstdint>
#include <utility>
#include <cmath>
#include <cstddef>
#include <mutex>
#include "ath/render/lane_cursor_0593.h"

namespace ath::render {

static constexpr const char* kBuild_021e = "41.30-beta";

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x5AC798A5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xACABC863u; k = (k << 16) | (k >> 16); k *= 0x108076FDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF2B9F2B6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xACABC863u; t = (t << 16) | (t >> 16); t *= 0x108076FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xB9646DFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x221F5A79u; k = (k << 13) | (k >> 19); k *= 0x8183B413u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3FFC1F64u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x221F5A79u; t = (t << 13) | (t >> 19); t *= 0x8183B413u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryDense { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class PacketRegistryDense {
public:
    HandlePacketRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryDense h) {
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

// TileTable: reflected CRC table for polynomial 0x4BED8685.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x41773776u, 0x153563E7u, 0x54425491u, 0x2A6AC7CEu, 0x6B1DF0B8u,
    0x3F5FA429u, 0x7E28935Fu, 0x54D58F9Cu, 0x15A2B8EAu, 0x41E0EC7Bu, 0x0097DB0Du,
    0x7EBF4852u, 0x3FC87F24u, 0x6B8A2BB5u, 0x2AFD1CC3u, 0x3E701233u, 0x7F072545u,
    0x2B4571D4u, 0x6A3246A2u, 0x141AD5FDu, 0x556DE28Bu, 0x012FB61Au, 0x4058816Cu,
    0x6AA59DAFu, 0x2BD2AAD9u, 0x7F90FE48u, 0x3EE7C93Eu, 0x40CF5A61u, 0x01B86D17u,
    0x55FA3986u, 0x148D0EF0u, 0x7CE02466u, 0x3D971310u, 0x69D54781u, 0x28A270F7u,
    0x568AE3A8u, 0x17FDD4DEu, 0x43BF804Fu, 0x02C8B739u, 0x2835ABFAu, 0x69429C8Cu,
    0x3D00C81Du, 0x7C77FF6Bu, 0x025F6C34u, 0x43285B42u, 0x176A0FD3u, 0x561D38A5u,
    0x42903655u, 0x03E70123u, 0x57A555B2u, 0x16D262C4u, 0x68FAF19Bu, 0x298DC6EDu,
    0x7DCF927Cu, 0x3CB8A50Au, 0x1645B9C9u, 0x57328EBFu, 0x0370DA2Eu, 0x4207ED58u,
    0x3C2F7E07u, 0x7D584971u, 0x291A1DE0u, 0x686D2A96u, 0x6E1B45C7u, 0x2F6C72B1u,
    0x7B2E2620u, 0x3A591156u, 0x44718209u, 0x0506B57Fu, 0x5144E1EEu, 0x1033D698u,
    0x3ACECA5Bu, 0x7BB9FD2Du, 0x2FFBA9BCu, 0x6E8C9ECAu, 0x10A40D95u, 0x51D33AE3u,
    0x05916E72u, 0x44E65904u, 0x506B57F4u, 0x111C6082u, 0x455E3413u, 0x04290365u,
    0x7A01903Au, 0x3B76A74Cu, 0x6F34F3DDu, 0x2E43C4ABu, 0x04BED868u, 0x45C9EF1Eu,
    0x118BBB8Fu, 0x50FC8CF9u, 0x2ED41FA6u, 0x6FA328D0u, 0x3BE17C41u, 0x7A964B37u,
    0x12FB61A1u, 0x538C56D7u, 0x07CE0246u, 0x46B93530u, 0x3891A66Fu, 0x79E69119u,
    0x2DA4C588u, 0x6CD3F2FEu, 0x462EEE3Du, 0x0759D94Bu, 0x531B8DDAu, 0x126CBAACu,
    0x6C4429F3u, 0x2D331E85u, 0x79714A14u, 0x38067D62u, 0x2C8B7392u, 0x6DFC44E4u,
    0x39BE1075u, 0x78C92703u, 0x06E1B45Cu, 0x4796832Au, 0x13D4D7BBu, 0x52A3E0CDu,
    0x785EFC0Eu, 0x3929CB78u, 0x6D6B9FE9u, 0x2C1CA89Fu, 0x52343BC0u, 0x13430CB6u,
    0x47015827u, 0x06766F51u, 0x4BED8685u, 0x0A9AB1F3u, 0x5ED8E562u, 0x1FAFD214u,
    0x6187414Bu, 0x20F0763Du, 0x74B222ACu, 0x35C515DAu, 0x1F380919u, 0x5E4F3E6Fu,
    0x0A0D6AFEu, 0x4B7A5D88u, 0x3552CED7u, 0x7425F9A1u, 0x2067AD30u, 0x61109A46u,
    0x759D94B6u, 0x34EAA3C0u, 0x60A8F751u, 0x21DFC027u, 0x5FF75378u, 0x1E80640Eu,
    0x4AC2309Fu, 0x0BB507E9u, 0x21481B2Au, 0x603F2C5Cu, 0x347D78CDu, 0x750A4FBBu,
    0x0B22DCE4u, 0x4A55EB92u, 0x1E17BF03u, 0x5F608875u, 0x370DA2E3u, 0x767A9595u,
    0x2238C104u, 0x634FF672u, 0x1D67652Du, 0x5C10525Bu, 0x085206CAu, 0x492531BCu,
    0x63D82D7Fu, 0x22AF1A09u, 0x76ED4E98u, 0x379A79EEu, 0x49B2EAB1u, 0x08C5DDC7u,
    0x5C878956u, 0x1DF0BE20u, 0x097DB0D0u, 0x480A87A6u, 0x1C48D337u, 0x5D3FE441u,
    0x2317771Eu, 0x62604068u, 0x362214F9u, 0x7755238Fu, 0x5DA83F4Cu, 0x1CDF083Au,
    0x489D5CABu, 0x09EA6BDDu, 0x77C2F882u, 0x36B5CFF4u, 0x62F79B65u, 0x2380AC13u,
    0x25F6C342u, 0x6481F434u, 0x30C3A0A5u, 0x71B497D3u, 0x0F9C048Cu, 0x4EEB33FAu,
    0x1AA9676Bu, 0x5BDE501Du, 0x71234CDEu, 0x30547BA8u, 0x64162F39u, 0x2561184Fu,
    0x5B498B10u, 0x1A3EBC66u, 0x4E7CE8F7u, 0x0F0BDF81u, 0x1B86D171u, 0x5AF1E607u,
    0x0EB3B296u, 0x4FC485E0u, 0x31EC16BFu, 0x709B21C9u, 0x24D97558u, 0x65AE422Eu,
    0x4F535EEDu, 0x0E24699Bu, 0x5A663D0Au, 0x1B110A7Cu, 0x65399923u, 0x244EAE55u,
    0x700CFAC4u, 0x317BCDB2u, 0x5916E724u, 0x1861D052u, 0x4C2384C3u, 0x0D54B3B5u,
    0x737C20EAu, 0x320B179Cu, 0x6649430Du, 0x273E747Bu, 0x0DC368B8u, 0x4CB45FCEu,
    0x18F60B5Fu, 0x59813C29u, 0x27A9AF76u, 0x66DE9800u, 0x329CCC91u, 0x73EBFBE7u,
    0x6766F517u, 0x2611C261u, 0x725396F0u, 0x3324A186u, 0x4D0C32D9u, 0x0C7B05AFu,
    0x5839513Eu, 0x194E6648u, 0x33B37A8Bu, 0x72C44DFDu, 0x2686196Cu, 0x67F12E1Au,
    0x19D9BD45u, 0x58AE8A33u, 0x0CECDEA2u, 0x4D9BE9D4u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class IslandKindPacked : uint16_t {
    Ordered = 0,
    Acked = 1,
    Clean = 4,
    Authoritative = 3,
    Duplicate = 5,
    Sensor = 10,
    Sequenced = 12,
    Unreliable = 7,
    Resolved = 8,
    Visible = 9,
    Stalled = 11,
    Evicted = 22,
    Open = 48,
    Unique = 26,
    Queued = 14,
    Kinematic = 15,
    Pending = 32,
    Retired = 17,
    Dynamic = 18,
    Predicted = 19
};
inline const char* toString(IslandKindPacked v) {
    switch (v) {
        case IslandKindPacked::Ordered: return "Ordered";
        case IslandKindPacked::Acked: return "Acked";
        case IslandKindPacked::Clean: return "Clean";
        case IslandKindPacked::Authoritative: return "Authoritative";
        case IslandKindPacked::Duplicate: return "Duplicate";
        case IslandKindPacked::Sensor: return "Sensor";
        case IslandKindPacked::Sequenced: return "Sequenced";
        case IslandKindPacked::Unreliable: return "Unreliable";
        case IslandKindPacked::Resolved: return "Resolved";
        case IslandKindPacked::Visible: return "Visible";
        case IslandKindPacked::Stalled: return "Stalled";
        case IslandKindPacked::Evicted: return "Evicted";
        case IslandKindPacked::Open: return "Open";
        case IslandKindPacked::Unique: return "Unique";
        case IslandKindPacked::Queued: return "Queued";
        case IslandKindPacked::Kinematic: return "Kinematic";
        case IslandKindPacked::Pending: return "Pending";
        case IslandKindPacked::Retired: return "Retired";
        case IslandKindPacked::Dynamic: return "Dynamic";
        case IslandKindPacked::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
