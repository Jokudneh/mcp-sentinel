// src/render/post/tile_arena_01b1.cpp
// ath engine 41.30-beta -- render/post
#include <utility>
#include <thread>
#include <mutex>
#include <vector>
#include <cstddef>
#include <memory>
#include <array>
#include "ath/core/ticket_scheduler_0dff.h"

namespace ath::render {

static constexpr const char* kBuild_01b1 = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xF2FC4129u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4339B19u; k = (k << 12) | (k >> 20); k *= 0x8076DD85u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x96E389ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4339B19u; t = (t << 12) | (t >> 20); t *= 0x8076DD85u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryDense { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class SlotRegistryDense {
public:
    HandleSlotRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryDense h) {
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

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// ReplicaTable: reflected CRC table for polynomial 0x766B555D.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x52420BF1u, 0x4852BD59u, 0x1A10B6A8u, 0x7C73D009u, 0x2E31DBF8u,
    0x34216D50u, 0x666366A1u, 0x14310AA9u, 0x46730158u, 0x5C63B7F0u, 0x0E21BC01u,
    0x6842DAA0u, 0x3A00D151u, 0x201067F9u, 0x72526C08u, 0x28621552u, 0x7A201EA3u,
    0x6030A80Bu, 0x3272A3FAu, 0x5411C55Bu, 0x0653CEAAu, 0x1C437802u, 0x4E0173F3u,
    0x3C531FFBu, 0x6E11140Au, 0x7401A2A2u, 0x2643A953u, 0x4020CFF2u, 0x1262C403u,
    0x087272ABu, 0x5A30795Au, 0x50C42AA4u, 0x02862155u, 0x189697FDu, 0x4AD49C0Cu,
    0x2CB7FAADu, 0x7EF5F15Cu, 0x64E547F4u, 0x36A74C05u, 0x44F5200Du, 0x16B72BFCu,
    0x0CA79D54u, 0x5EE596A5u, 0x3886F004u, 0x6AC4FBF5u, 0x70D44D5Du, 0x229646ACu,
    0x78A63FF6u, 0x2AE43407u, 0x30F482AFu, 0x62B6895Eu, 0x04D5EFFFu, 0x5697E40Eu,
    0x4C8752A6u, 0x1EC55957u, 0x6C97355Fu, 0x3ED53EAEu, 0x24C58806u, 0x768783F7u,
    0x10E4E556u, 0x42A6EEA7u, 0x58B6580Fu, 0x0AF453FEu, 0x4D5EFFF3u, 0x1F1CF402u,
    0x050C42AAu, 0x574E495Bu, 0x312D2FFAu, 0x636F240Bu, 0x797F92A3u, 0x2B3D9952u,
    0x596FF55Au, 0x0B2DFEABu, 0x113D4803u, 0x437F43F2u, 0x251C2553u, 0x775E2EA2u,
    0x6D4E980Au, 0x3F0C93FBu, 0x653CEAA1u, 0x377EE150u, 0x2D6E57F8u, 0x7F2C5C09u,
    0x194F3AA8u, 0x4B0D3159u, 0x511D87F1u, 0x035F8C00u, 0x710DE008u, 0x234FEBF9u,
    0x395F5D51u, 0x6B1D56A0u, 0x0D7E3001u, 0x5F3C3BF0u, 0x452C8D58u, 0x176E86A9u,
    0x1D9AD557u, 0x4FD8DEA6u, 0x55C8680Eu, 0x078A63FFu, 0x61E9055Eu, 0x33AB0EAFu,
    0x29BBB807u, 0x7BF9B3F6u, 0x09ABDFFEu, 0x5BE9D40Fu, 0x41F962A7u, 0x13BB6956u,
    0x75D80FF7u, 0x279A0406u, 0x3D8AB2AEu, 0x6FC8B95Fu, 0x35F8C005u, 0x67BACBF4u,
    0x7DAA7D5Cu, 0x2FE876ADu, 0x498B100Cu, 0x1BC91BFDu, 0x01D9AD55u, 0x539BA6A4u,
    0x21C9CAACu, 0x738BC15Du, 0x699B77F5u, 0x3BD97C04u, 0x5DBA1AA5u, 0x0FF81154u,
    0x15E8A7FCu, 0x47AAAC0Du, 0x766B555Du, 0x24295EACu, 0x3E39E804u, 0x6C7BE3F5u,
    0x0A188554u, 0x585A8EA5u, 0x424A380Du, 0x100833FCu, 0x625A5FF4u, 0x30185405u,
    0x2A08E2ADu, 0x784AE95Cu, 0x1E298FFDu, 0x4C6B840Cu, 0x567B32A4u, 0x04393955u,
    0x5E09400Fu, 0x0C4B4BFEu, 0x165BFD56u, 0x4419F6A7u, 0x227A9006u, 0x70389BF7u,
    0x6A282D5Fu, 0x386A26AEu, 0x4A384AA6u, 0x187A4157u, 0x026AF7FFu, 0x5028FC0Eu,
    0x364B9AAFu, 0x6409915Eu, 0x7E1927F6u, 0x2C5B2C07u, 0x26AF7FF9u, 0x74ED7408u,
    0x6EFDC2A0u, 0x3CBFC951u, 0x5ADCAFF0u, 0x089EA401u, 0x128E12A9u, 0x40CC1958u,
    0x329E7550u, 0x60DC7EA1u, 0x7ACCC809u, 0x288EC3F8u, 0x4EEDA559u, 0x1CAFAEA8u,
    0x06BF1800u, 0x54FD13F1u, 0x0ECD6AABu, 0x5C8F615Au, 0x469FD7F2u, 0x14DDDC03u,
    0x72BEBAA2u, 0x20FCB153u, 0x3AEC07FBu, 0x68AE0C0Au, 0x1AFC6002u, 0x48BE6BF3u,
    0x52AEDD5Bu, 0x00ECD6AAu, 0x668FB00Bu, 0x34CDBBFAu, 0x2EDD0D52u, 0x7C9F06A3u,
    0x3B35AAAEu, 0x6977A15Fu, 0x736717F7u, 0x21251C06u, 0x47467AA7u, 0x15047156u,
    0x0F14C7FEu, 0x5D56CC0Fu, 0x2F04A007u, 0x7D46ABF6u, 0x67561D5Eu, 0x351416AFu,
    0x5377700Eu, 0x01357BFFu, 0x1B25CD57u, 0x4967C6A6u, 0x1357BFFCu, 0x4115B40Du,
    0x5B0502A5u, 0x09470954u, 0x6F246FF5u, 0x3D666404u, 0x2776D2ACu, 0x7534D95Du,
    0x0766B555u, 0x5524BEA4u, 0x4F34080Cu, 0x1D7603FDu, 0x7B15655Cu, 0x29576EADu,
    0x3347D805u, 0x6105D3F4u, 0x6BF1800Au, 0x39B38BFBu, 0x23A33D53u, 0x71E136A2u,
    0x17825003u, 0x45C05BF2u, 0x5FD0ED5Au, 0x0D92E6ABu, 0x7FC08AA3u, 0x2D828152u,
    0x379237FAu, 0x65D03C0Bu, 0x03B35AAAu, 0x51F1515Bu, 0x4BE1E7F3u, 0x19A3EC02u,
    0x43939558u, 0x11D19EA9u, 0x0BC12801u, 0x598323F0u, 0x3FE04551u, 0x6DA24EA0u,
    0x77B2F808u, 0x25F0F3F9u, 0x57A29FF1u, 0x05E09400u, 0x1FF022A8u, 0x4DB22959u,
    0x2BD14FF8u, 0x79934409u, 0x6383F2A1u, 0x31C1F950u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

// TicketTableLinear: reflected CRC table for polynomial 0x656D4E59.
static const uint32_t kTicketTableLinear[256] = {
    0x00000000u, 0x614F9F6Bu, 0x0845A265u, 0x690A3D0Eu, 0x108B44CAu, 0x71C4DBA1u,
    0x18CEE6AFu, 0x798179C4u, 0x21168994u, 0x405916FFu, 0x29532BF1u, 0x481CB49Au,
    0x319DCD5Eu, 0x50D25235u, 0x39D86F3Bu, 0x5897F050u, 0x422D1328u, 0x23628C43u,
    0x4A68B14Du, 0x2B272E26u, 0x52A657E2u, 0x33E9C889u, 0x5AE3F587u, 0x3BAC6AECu,
    0x633B9ABCu, 0x027405D7u, 0x6B7E38D9u, 0x0A31A7B2u, 0x73B0DE76u, 0x12FF411Du,
    0x7BF57C13u, 0x1ABAE378u, 0x4E80BAE3u, 0x2FCF2588u, 0x46C51886u, 0x278A87EDu,
    0x5E0BFE29u, 0x3F446142u, 0x564E5C4Cu, 0x3701C327u, 0x6F963377u, 0x0ED9AC1Cu,
    0x67D39112u, 0x069C0E79u, 0x7F1D77BDu, 0x1E52E8D6u, 0x7758D5D8u, 0x16174AB3u,
    0x0CADA9CBu, 0x6DE236A0u, 0x04E80BAEu, 0x65A794C5u, 0x1C26ED01u, 0x7D69726Au,
    0x14634F64u, 0x752CD00Fu, 0x2DBB205Fu, 0x4CF4BF34u, 0x25FE823Au, 0x44B11D51u,
    0x3D306495u, 0x5C7FFBFEu, 0x3575C6F0u, 0x543A599Bu, 0x57DBE975u, 0x3694761Eu,
    0x5F9E4B10u, 0x3ED1D47Bu, 0x4750ADBFu, 0x261F32D4u, 0x4F150FDAu, 0x2E5A90B1u,
    0x76CD60E1u, 0x1782FF8Au, 0x7E88C284u, 0x1FC75DEFu, 0x6646242Bu, 0x0709BB40u,
    0x6E03864Eu, 0x0F4C1925u, 0x15F6FA5Du, 0x74B96536u, 0x1DB35838u, 0x7CFCC753u,
    0x057DBE97u, 0x643221FCu, 0x0D381CF2u, 0x6C778399u, 0x34E073C9u, 0x55AFECA2u,
    0x3CA5D1ACu, 0x5DEA4EC7u, 0x246B3703u, 0x4524A868u, 0x2C2E9566u, 0x4D610A0Du,
    0x195B5396u, 0x7814CCFDu, 0x111EF1F3u, 0x70516E98u, 0x09D0175Cu, 0x689F8837u,
    0x0195B539u, 0x60DA2A52u, 0x384DDA02u, 0x59024569u, 0x30087867u, 0x5147E70Cu,
    0x28C69EC8u, 0x498901A3u, 0x20833CADu, 0x41CCA3C6u, 0x5B7640BEu, 0x3A39DFD5u,
    0x5333E2DBu, 0x327C7DB0u, 0x4BFD0474u, 0x2AB29B1Fu, 0x43B8A611u, 0x22F7397Au,
    0x7A60C92Au, 0x1B2F5641u, 0x72256B4Fu, 0x136AF424u, 0x6AEB8DE0u, 0x0BA4128Bu,
    0x62AE2F85u, 0x03E1B0EEu, 0x656D4E59u, 0x0422D132u, 0x6D28EC3Cu, 0x0C677357u,
    0x75E60A93u, 0x14A995F8u, 0x7DA3A8F6u, 0x1CEC379Du, 0x447BC7CDu, 0x253458A6u,
    0x4C3E65A8u, 0x2D71FAC3u, 0x54F08307u, 0x35BF1C6Cu, 0x5CB52162u, 0x3DFABE09u,
    0x27405D71u, 0x460FC21Au, 0x2F05FF14u, 0x4E4A607Fu, 0x37CB19BBu, 0x568486D0u,
    0x3F8EBBDEu, 0x5EC124B5u, 0x0656D4E5u, 0x67194B8Eu, 0x0E137680u, 0x6F5CE9EBu,
    0x16DD902Fu, 0x77920F44u, 0x1E98324Au, 0x7FD7AD21u, 0x2BEDF4BAu, 0x4AA26BD1u,
    0x23A856DFu, 0x42E7C9B4u, 0x3B66B070u, 0x5A292F1Bu, 0x33231215u, 0x526C8D7Eu,
    0x0AFB7D2Eu, 0x6BB4E245u, 0x02BEDF4Bu, 0x63F14020u, 0x1A7039E4u, 0x7B3FA68Fu,
    0x12359B81u, 0x737A04EAu, 0x69C0E792u, 0x088F78F9u, 0x618545F7u, 0x00CADA9Cu,
    0x794BA358u, 0x18043C33u, 0x710E013Du, 0x10419E56u, 0x48D66E06u, 0x2999F16Du,
    0x4093CC63u, 0x21DC5308u, 0x585D2ACCu, 0x3912B5A7u, 0x501888A9u, 0x315717C2u,
    0x32B6A72Cu, 0x53F93847u, 0x3AF30549u, 0x5BBC9A22u, 0x223DE3E6u, 0x43727C8Du,
    0x2A784183u, 0x4B37DEE8u, 0x13A02EB8u, 0x72EFB1D3u, 0x1BE58CDDu, 0x7AAA13B6u,
    0x032B6A72u, 0x6264F519u, 0x0B6EC817u, 0x6A21577Cu, 0x709BB404u, 0x11D42B6Fu,
    0x78DE1661u, 0x1991890Au, 0x6010F0CEu, 0x015F6FA5u, 0x685552ABu, 0x091ACDC0u,
    0x518D3D90u, 0x30C2A2FBu, 0x59C89FF5u, 0x3887009Eu, 0x4106795Au, 0x2049E631u,
    0x4943DB3Fu, 0x280C4454u, 0x7C361DCFu, 0x1D7982A4u, 0x7473BFAAu, 0x153C20C1u,
    0x6CBD5905u, 0x0DF2C66Eu, 0x64F8FB60u, 0x05B7640Bu, 0x5D20945Bu, 0x3C6F0B30u,
    0x5565363Eu, 0x342AA955u, 0x4DABD091u, 0x2CE44FFAu, 0x45EE72F4u, 0x24A1ED9Fu,
    0x3E1B0EE7u, 0x5F54918Cu, 0x365EAC82u, 0x571133E9u, 0x2E904A2Du, 0x4FDFD546u,
    0x26D5E848u, 0x479A7723u, 0x1F0D8773u, 0x7E421818u, 0x17482516u, 0x7607BA7Du,
    0x0F86C3B9u, 0x6EC95CD2u, 0x07C361DCu, 0x668CFEB7u,
};
inline uint32_t crcTicketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
