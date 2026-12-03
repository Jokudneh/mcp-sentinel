// include/ath/render/shard_index_05af.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include <functional>
#include "ath/core/bone_tracker_038c.h"
#include "ath/ui/token_table_04df.h"

namespace ath::render {

static constexpr const char* kBuild_05af = "41.30-beta";

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x34540474u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD98340C3u; k = (k << 15) | (k >> 17); k *= 0xE16FED47u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA55E34D4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD98340C3u; t = (t << 15) | (t >> 17); t *= 0xE16FED47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistryLinear { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TileRegistryLinear {
public:
    HandleTileRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistryLinear h) {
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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x30DB028Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A204327u; k = (k << 15) | (k >> 17); k *= 0xC2E1BF53u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x56204E55u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A204327u; t = (t << 15) | (t >> 17); t *= 0xC2E1BF53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandKind : uint16_t {
    Ducked = 0,
    Awake = 1,
    Unique = 2,
    Predicted = 6,
    Pending = 16,
    Unreliable = 10,
    Evicted = 12,
    Duplicate = 28,
    Acked = 32,
    Locked = 18,
    Ordered = 40,
    Active = 11,
    Authoritative = 13,
    Culled = 52,
    Sleeping = 14,
    Corrected = 30,
    Staged = 17,
    Dirty = 19,
    Sensor = 20,
    Open = 21,
    Interpolated = 80,
    Dynamic = 22,
    Occluded = 88,
    None = 46,
    Faded = 48,
    Resolved = 25,
    Muted = 53,
    Trigger = 27,
    Sequenced = 56,
    Reliable = 58,
    Ready = 31,
    Resident = 33,
    Closed = 128,
    Lost = 66,
    Draining = 136,
    Static = 140,
    Looping = 144,
    Idle = 74,
    Visible = 152
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Ducked: return "Ducked";
        case IslandKind::Awake: return "Awake";
        case IslandKind::Unique: return "Unique";
        case IslandKind::Predicted: return "Predicted";
        case IslandKind::Pending: return "Pending";
        case IslandKind::Unreliable: return "Unreliable";
        case IslandKind::Evicted: return "Evicted";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Acked: return "Acked";
        case IslandKind::Locked: return "Locked";
        case IslandKind::Ordered: return "Ordered";
        case IslandKind::Active: return "Active";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Sleeping: return "Sleeping";
        case IslandKind::Corrected: return "Corrected";
        case IslandKind::Staged: return "Staged";
        case IslandKind::Dirty: return "Dirty";
        case IslandKind::Sensor: return "Sensor";
        case IslandKind::Open: return "Open";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Dynamic: return "Dynamic";
        case IslandKind::Occluded: return "Occluded";
        case IslandKind::None: return "None";
        case IslandKind::Faded: return "Faded";
        case IslandKind::Resolved: return "Resolved";
        case IslandKind::Muted: return "Muted";
        case IslandKind::Trigger: return "Trigger";
        case IslandKind::Sequenced: return "Sequenced";
        case IslandKind::Reliable: return "Reliable";
        case IslandKind::Ready: return "Ready";
        case IslandKind::Resident: return "Resident";
        case IslandKind::Closed: return "Closed";
        case IslandKind::Lost: return "Lost";
        case IslandKind::Draining: return "Draining";
        case IslandKind::Static: return "Static";
        case IslandKind::Looping: return "Looping";
        case IslandKind::Idle: return "Idle";
        case IslandKind::Visible: return "Visible";
    }
    return "?";
}

inline uint32_t hashProbeMixFast(const void* data, size_t n, uint32_t seed = 0x7FC3BE17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x665D9289u; k = (k << 11) | (k >> 21); k *= 0x5722D359u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAABC9E07u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x665D9289u; t = (t << 11) | (t >> 21); t *= 0x5722D359u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixPacked(const void* data, size_t n, uint32_t seed = 0x22260A53u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x98916EE5u; k = (k << 11) | (k >> 21); k *= 0x15B7A533u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x322F2F2Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x98916EE5u; t = (t << 11) | (t >> 21); t *= 0x15B7A533u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeTable: reflected CRC table for polynomial 0x40AC834B.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x0589233Fu, 0x0B12467Eu, 0x0E9B6541u, 0x16248CFCu, 0x13ADAFC3u,
    0x1D36CA82u, 0x18BFE9BDu, 0x2C4919F8u, 0x29C03AC7u, 0x275B5F86u, 0x22D27CB9u,
    0x3A6D9504u, 0x3FE4B63Bu, 0x317FD37Au, 0x34F6F045u, 0x589233F0u, 0x5D1B10CFu,
    0x5380758Eu, 0x560956B1u, 0x4EB6BF0Cu, 0x4B3F9C33u, 0x45A4F972u, 0x402DDA4Du,
    0x74DB2A08u, 0x71520937u, 0x7FC96C76u, 0x7A404F49u, 0x62FFA6F4u, 0x677685CBu,
    0x69EDE08Au, 0x6C64C3B5u, 0x307D6177u, 0x35F44248u, 0x3B6F2709u, 0x3EE60436u,
    0x2659ED8Bu, 0x23D0CEB4u, 0x2D4BABF5u, 0x28C288CAu, 0x1C34788Fu, 0x19BD5BB0u,
    0x17263EF1u, 0x12AF1DCEu, 0x0A10F473u, 0x0F99D74Cu, 0x0102B20Du, 0x048B9132u,
    0x68EF5287u, 0x6D6671B8u, 0x63FD14F9u, 0x667437C6u, 0x7ECBDE7Bu, 0x7B42FD44u,
    0x75D99805u, 0x7050BB3Au, 0x44A64B7Fu, 0x412F6840u, 0x4FB40D01u, 0x4A3D2E3Eu,
    0x5282C783u, 0x570BE4BCu, 0x599081FDu, 0x5C19A2C2u, 0x60FAC2EEu, 0x6573E1D1u,
    0x6BE88490u, 0x6E61A7AFu, 0x76DE4E12u, 0x73576D2Du, 0x7DCC086Cu, 0x78452B53u,
    0x4CB3DB16u, 0x493AF829u, 0x47A19D68u, 0x4228BE57u, 0x5A9757EAu, 0x5F1E74D5u,
    0x51851194u, 0x540C32ABu, 0x3868F11Eu, 0x3DE1D221u, 0x337AB760u, 0x36F3945Fu,
    0x2E4C7DE2u, 0x2BC55EDDu, 0x255E3B9Cu, 0x20D718A3u, 0x1421E8E6u, 0x11A8CBD9u,
    0x1F33AE98u, 0x1ABA8DA7u, 0x0205641Au, 0x078C4725u, 0x09172264u, 0x0C9E015Bu,
    0x5087A399u, 0x550E80A6u, 0x5B95E5E7u, 0x5E1CC6D8u, 0x46A32F65u, 0x432A0C5Au,
    0x4DB1691Bu, 0x48384A24u, 0x7CCEBA61u, 0x7947995Eu, 0x77DCFC1Fu, 0x7255DF20u,
    0x6AEA369Du, 0x6F6315A2u, 0x61F870E3u, 0x647153DCu, 0x08159069u, 0x0D9CB356u,
    0x0307D617u, 0x068EF528u, 0x1E311C95u, 0x1BB83FAAu, 0x15235AEBu, 0x10AA79D4u,
    0x245C8991u, 0x21D5AAAEu, 0x2F4ECFEFu, 0x2AC7ECD0u, 0x3278056Du, 0x37F12652u,
    0x396A4313u, 0x3CE3602Cu, 0x40AC834Bu, 0x4525A074u, 0x4BBEC535u, 0x4E37E60Au,
    0x56880FB7u, 0x53012C88u, 0x5D9A49C9u, 0x58136AF6u, 0x6CE59AB3u, 0x696CB98Cu,
    0x67F7DCCDu, 0x627EFFF2u, 0x7AC1164Fu, 0x7F483570u, 0x71D35031u, 0x745A730Eu,
    0x183EB0BBu, 0x1DB79384u, 0x132CF6C5u, 0x16A5D5FAu, 0x0E1A3C47u, 0x0B931F78u,
    0x05087A39u, 0x00815906u, 0x3477A943u, 0x31FE8A7Cu, 0x3F65EF3Du, 0x3AECCC02u,
    0x225325BFu, 0x27DA0680u, 0x294163C1u, 0x2CC840FEu, 0x70D1E23Cu, 0x7558C103u,
    0x7BC3A442u, 0x7E4A877Du, 0x66F56EC0u, 0x637C4DFFu, 0x6DE728BEu, 0x686E0B81u,
    0x5C98FBC4u, 0x5911D8FBu, 0x578ABDBAu, 0x52039E85u, 0x4ABC7738u, 0x4F355407u,
    0x41AE3146u, 0x44271279u, 0x2843D1CCu, 0x2DCAF2F3u, 0x235197B2u, 0x26D8B48Du,
    0x3E675D30u, 0x3BEE7E0Fu, 0x35751B4Eu, 0x30FC3871u, 0x040AC834u, 0x0183EB0Bu,
    0x0F188E4Au, 0x0A91AD75u, 0x122E44C8u, 0x17A767F7u, 0x193C02B6u, 0x1CB52189u,
    0x205641A5u, 0x25DF629Au, 0x2B4407DBu, 0x2ECD24E4u, 0x3672CD59u, 0x33FBEE66u,
    0x3D608B27u, 0x38E9A818u, 0x0C1F585Du, 0x09967B62u, 0x070D1E23u, 0x02843D1Cu,
    0x1A3BD4A1u, 0x1FB2F79Eu, 0x112992DFu, 0x14A0B1E0u, 0x78C47255u, 0x7D4D516Au,
    0x73D6342Bu, 0x765F1714u, 0x6EE0FEA9u, 0x6B69DD96u, 0x65F2B8D7u, 0x607B9BE8u,
    0x548D6BADu, 0x51044892u, 0x5F9F2DD3u, 0x5A160EECu, 0x42A9E751u, 0x4720C46Eu,
    0x49BBA12Fu, 0x4C328210u, 0x102B20D2u, 0x15A203EDu, 0x1B3966ACu, 0x1EB04593u,
    0x060FAC2Eu, 0x03868F11u, 0x0D1DEA50u, 0x0894C96Fu, 0x3C62392Au, 0x39EB1A15u,
    0x37707F54u, 0x32F95C6Bu, 0x2A46B5D6u, 0x2FCF96E9u, 0x2154F3A8u, 0x24DDD097u,
    0x48B91322u, 0x4D30301Du, 0x43AB555Cu, 0x46227663u, 0x5E9D9FDEu, 0x5B14BCE1u,
    0x558FD9A0u, 0x5006FA9Fu, 0x64F00ADAu, 0x617929E5u, 0x6FE24CA4u, 0x6A6B6F9Bu,
    0x72D48626u, 0x775DA519u, 0x79C6C058u, 0x7C4FE367u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneTable: reflected CRC table for polynomial 0x64D42967.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x424B4A56u, 0x4D3EC663u, 0x0F758C35u, 0x53D5DE09u, 0x119E945Fu,
    0x1EEB186Au, 0x5CA0523Cu, 0x6E03EEDDu, 0x2C48A48Bu, 0x233D28BEu, 0x617662E8u,
    0x3DD630D4u, 0x7F9D7A82u, 0x70E8F6B7u, 0x32A3BCE1u, 0x15AF8F75u, 0x57E4C523u,
    0x58914916u, 0x1ADA0340u, 0x467A517Cu, 0x04311B2Au, 0x0B44971Fu, 0x490FDD49u,
    0x7BAC61A8u, 0x39E72BFEu, 0x3692A7CBu, 0x74D9ED9Du, 0x2879BFA1u, 0x6A32F5F7u,
    0x654779C2u, 0x270C3394u, 0x2B5F1EEAu, 0x691454BCu, 0x6661D889u, 0x242A92DFu,
    0x788AC0E3u, 0x3AC18AB5u, 0x35B40680u, 0x77FF4CD6u, 0x455CF037u, 0x0717BA61u,
    0x08623654u, 0x4A297C02u, 0x16892E3Eu, 0x54C26468u, 0x5BB7E85Du, 0x19FCA20Bu,
    0x3EF0919Fu, 0x7CBBDBC9u, 0x73CE57FCu, 0x31851DAAu, 0x6D254F96u, 0x2F6E05C0u,
    0x201B89F5u, 0x6250C3A3u, 0x50F37F42u, 0x12B83514u, 0x1DCDB921u, 0x5F86F377u,
    0x0326A14Bu, 0x416DEB1Du, 0x4E186728u, 0x0C532D7Eu, 0x56BE3DD4u, 0x14F57782u,
    0x1B80FBB7u, 0x59CBB1E1u, 0x056BE3DDu, 0x4720A98Bu, 0x485525BEu, 0x0A1E6FE8u,
    0x38BDD309u, 0x7AF6995Fu, 0x7583156Au, 0x37C85F3Cu, 0x6B680D00u, 0x29234756u,
    0x2656CB63u, 0x641D8135u, 0x4311B2A1u, 0x015AF8F7u, 0x0E2F74C2u, 0x4C643E94u,
    0x10C46CA8u, 0x528F26FEu, 0x5DFAAACBu, 0x1FB1E09Du, 0x2D125C7Cu, 0x6F59162Au,
    0x602C9A1Fu, 0x2267D049u, 0x7EC78275u, 0x3C8CC823u, 0x33F94416u, 0x71B20E40u,
    0x7DE1233Eu, 0x3FAA6968u, 0x30DFE55Du, 0x7294AF0Bu, 0x2E34FD37u, 0x6C7FB761u,
    0x630A3B54u, 0x21417102u, 0x13E2CDE3u, 0x51A987B5u, 0x5EDC0B80u, 0x1C9741D6u,
    0x403713EAu, 0x027C59BCu, 0x0D09D589u, 0x4F429FDFu, 0x684EAC4Bu, 0x2A05E61Du,
    0x25706A28u, 0x673B207Eu, 0x3B9B7242u, 0x79D03814u, 0x76A5B421u, 0x34EEFE77u,
    0x064D4296u, 0x440608C0u, 0x4B7384F5u, 0x0938CEA3u, 0x55989C9Fu, 0x17D3D6C9u,
    0x18A65AFCu, 0x5AED10AAu, 0x64D42967u, 0x269F6331u, 0x29EAEF04u, 0x6BA1A552u,
    0x3701F76Eu, 0x754ABD38u, 0x7A3F310Du, 0x38747B5Bu, 0x0AD7C7BAu, 0x489C8DECu,
    0x47E901D9u, 0x05A24B8Fu, 0x590219B3u, 0x1B4953E5u, 0x143CDFD0u, 0x56779586u,
    0x717BA612u, 0x3330EC44u, 0x3C456071u, 0x7E0E2A27u, 0x22AE781Bu, 0x60E5324Du,
    0x6F90BE78u, 0x2DDBF42Eu, 0x1F7848CFu, 0x5D330299u, 0x52468EACu, 0x100DC4FAu,
    0x4CAD96C6u, 0x0EE6DC90u, 0x019350A5u, 0x43D81AF3u, 0x4F8B378Du, 0x0DC07DDBu,
    0x02B5F1EEu, 0x40FEBBB8u, 0x1C5EE984u, 0x5E15A3D2u, 0x51602FE7u, 0x132B65B1u,
    0x2188D950u, 0x63C39306u, 0x6CB61F33u, 0x2EFD5565u, 0x725D0759u, 0x30164D0Fu,
    0x3F63C13Au, 0x7D288B6Cu, 0x5A24B8F8u, 0x186FF2AEu, 0x171A7E9Bu, 0x555134CDu,
    0x09F166F1u, 0x4BBA2CA7u, 0x44CFA092u, 0x0684EAC4u, 0x34275625u, 0x766C1C73u,
    0x79199046u, 0x3B52DA10u, 0x67F2882Cu, 0x25B9C27Au, 0x2ACC4E4Fu, 0x68870419u,
    0x326A14B3u, 0x70215EE5u, 0x7F54D2D0u, 0x3D1F9886u, 0x61BFCABAu, 0x23F480ECu,
    0x2C810CD9u, 0x6ECA468Fu, 0x5C69FA6Eu, 0x1E22B038u, 0x11573C0Du, 0x531C765Bu,
    0x0FBC2467u, 0x4DF76E31u, 0x4282E204u, 0x00C9A852u, 0x27C59BC6u, 0x658ED190u,
    0x6AFB5DA5u, 0x28B017F3u, 0x741045CFu, 0x365B0F99u, 0x392E83ACu, 0x7B65C9FAu,
    0x49C6751Bu, 0x0B8D3F4Du, 0x04F8B378u, 0x46B3F92Eu, 0x1A13AB12u, 0x5858E144u,
    0x572D6D71u, 0x15662727u, 0x19350A59u, 0x5B7E400Fu, 0x540BCC3Au, 0x1640866Cu,
    0x4AE0D450u, 0x08AB9E06u, 0x07DE1233u, 0x45955865u, 0x7736E484u, 0x357DAED2u,
    0x3A0822E7u, 0x784368B1u, 0x24E33A8Du, 0x66A870DBu, 0x69DDFCEEu, 0x2B96B6B8u,
    0x0C9A852Cu, 0x4ED1CF7Au, 0x41A4434Fu, 0x03EF0919u, 0x5F4F5B25u, 0x1D041173u,
    0x12719D46u, 0x503AD710u, 0x62996BF1u, 0x20D221A7u, 0x2FA7AD92u, 0x6DECE7C4u,
    0x314CB5F8u, 0x7307FFAEu, 0x7C72739Bu, 0x3E3939CDu,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// BatchVecSparse: 3-component vector helpers.
struct BatchVecSparse { float x, y, z; };
inline BatchVecSparse operator+(BatchVecSparse a, BatchVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecSparse operator-(BatchVecSparse a, BatchVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecSparse operator*(BatchVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecSparse a, BatchVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecSparse cross(BatchVecSparse a, BatchVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecSparse a) { return std::sqrt(dot(a, a)); }
inline BatchVecSparse normalize(BatchVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecSparse{0, 0, 0}; }
inline BatchVecSparse lerp(BatchVecSparse a, BatchVecSparse b, float t) { return a + (b - a) * t; }

enum class BucketMode : uint16_t {
    Open = 0,
    Clean = 4,
    Queued = 2,
    Unique = 12,
    Draining = 16,
    Ducked = 20,
    Ordered = 6,
    Resident = 14,
    Staged = 17,
    Stalled = 9,
    Corrected = 40,
    Kinematic = 22,
    Authoritative = 24,
    Evicted = 26,
    Retired = 15,
    None = 18,
    Duplicate = 19,
    Lost = 21,
    Sensor = 72,
    Streaming = 38,
    Culled = 23,
    Faded = 84,
    Muted = 25,
    Closed = 27,
    Idle = 48,
    Resolved = 50,
    Awake = 28
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Open: return "Open";
        case BucketMode::Clean: return "Clean";
        case BucketMode::Queued: return "Queued";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Draining: return "Draining";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Resident: return "Resident";
        case BucketMode::Staged: return "Staged";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::Corrected: return "Corrected";
        case BucketMode::Kinematic: return "Kinematic";
        case BucketMode::Authoritative: return "Authoritative";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Retired: return "Retired";
        case BucketMode::None: return "None";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Lost: return "Lost";
        case BucketMode::Sensor: return "Sensor";
        case BucketMode::Streaming: return "Streaming";
        case BucketMode::Culled: return "Culled";
        case BucketMode::Faded: return "Faded";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Closed: return "Closed";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::Awake: return "Awake";
    }
    return "?";
}

enum class ChunkState : uint16_t {
    Trigger = 0,
    Locked = 2,
    Sequenced = 4,
    Evicted = 3,
    Open = 5,
    Resident = 10,
    Late = 12,
    Unreliable = 7,
    Muted = 8,
    Sleeping = 18,
    Streaming = 11,
    OneShot = 22,
    Occluded = 13,
    Retired = 26,
    Staged = 28,
    Reliable = 60,
    Faded = 16,
    Visible = 17,
    Closed = 36,
    Ordered = 76,
    Ducked = 20,
    Predicted = 42,
    None = 44,
    Duplicate = 92
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::Locked: return "Locked";
        case ChunkState::Sequenced: return "Sequenced";
        case ChunkState::Evicted: return "Evicted";
        case ChunkState::Open: return "Open";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Late: return "Late";
        case ChunkState::Unreliable: return "Unreliable";
        case ChunkState::Muted: return "Muted";
        case ChunkState::Sleeping: return "Sleeping";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::OneShot: return "OneShot";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Retired: return "Retired";
        case ChunkState::Staged: return "Staged";
        case ChunkState::Reliable: return "Reliable";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Visible: return "Visible";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Ordered: return "Ordered";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::None: return "None";
        case ChunkState::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
