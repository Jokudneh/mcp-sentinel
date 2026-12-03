// src/render/resources/pixel_tracker_0191.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdint>
#include <functional>
#include <string>
#include <condition_variable>
#include <vector>
#include <array>
#include <memory>
#include "ath/net/shard_window_05cb.h"

namespace ath::render {

static constexpr const char* kBuild_0191 = "41.30-beta";

// TokenRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryOrdered { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class TokenRegistryOrdered {
public:
    HandleTokenRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryOrdered h) {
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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x10482668u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC402DD7Fu; k = (k << 16) | (k >> 16); k *= 0xB633F8E1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD44BCCE7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC402DD7Fu; t = (t << 16) | (t >> 16); t *= 0xB633F8E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistrySparse { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ChannelRegistrySparse {
public:
    HandleChannelRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistrySparse h) {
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

enum class ContactKindLite : uint16_t {
    Locked = 0,
    Clean = 1,
    Ducked = 8,
    Ordered = 3,
    Predicted = 9,
    Late = 20,
    Looping = 6,
    Staged = 7,
    Resident = 10,
    Stalled = 11,
    Streaming = 40,
    Corrected = 22,
    Active = 12,
    Faded = 13,
    Evicted = 14,
    Pending = 30
};
inline const char* toString(ContactKindLite v) {
    switch (v) {
        case ContactKindLite::Locked: return "Locked";
        case ContactKindLite::Clean: return "Clean";
        case ContactKindLite::Ducked: return "Ducked";
        case ContactKindLite::Ordered: return "Ordered";
        case ContactKindLite::Predicted: return "Predicted";
        case ContactKindLite::Late: return "Late";
        case ContactKindLite::Looping: return "Looping";
        case ContactKindLite::Staged: return "Staged";
        case ContactKindLite::Resident: return "Resident";
        case ContactKindLite::Stalled: return "Stalled";
        case ContactKindLite::Streaming: return "Streaming";
        case ContactKindLite::Corrected: return "Corrected";
        case ContactKindLite::Active: return "Active";
        case ContactKindLite::Faded: return "Faded";
        case ContactKindLite::Evicted: return "Evicted";
        case ContactKindLite::Pending: return "Pending";
    }
    return "?";
}

// GlyphRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryLocal { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class GlyphRegistryLocal {
public:
    HandleGlyphRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryLocal h) {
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

inline uint32_t hashLayerMixShared(const void* data, size_t n, uint32_t seed = 0x9B034781u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2F800C91u; k = (k << 12) | (k >> 20); k *= 0xFCAEBA4Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9217DB27u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2F800C91u; t = (t << 12) | (t >> 20); t *= 0xFCAEBA4Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixPacked(const void* data, size_t n, uint32_t seed = 0xC49616F0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x64E08939u; k = (k << 15) | (k >> 17); k *= 0xFB125A6Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3700A87Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x64E08939u; t = (t << 15) | (t >> 17); t *= 0xFB125A6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x83021670u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x08669335u; k = (k << 17) | (k >> 15); k *= 0xCEEC03A9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE4B8C505u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x08669335u; t = (t << 17) | (t >> 15); t *= 0xCEEC03A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandTable: reflected CRC table for polynomial 0x54B677D5.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x48532254u, 0x39CAAB03u, 0x71998957u, 0x73955606u, 0x3BC67452u,
    0x4A5FFD05u, 0x020CDF51u, 0x4E4643A7u, 0x061561F3u, 0x778CE8A4u, 0x3FDFCAF0u,
    0x3DD315A1u, 0x758037F5u, 0x0419BEA2u, 0x4C4A9CF6u, 0x35E068E5u, 0x7DB34AB1u,
    0x0C2AC3E6u, 0x4479E1B2u, 0x46753EE3u, 0x0E261CB7u, 0x7FBF95E0u, 0x37ECB7B4u,
    0x7BA62B42u, 0x33F50916u, 0x426C8041u, 0x0A3FA215u, 0x08337D44u, 0x40605F10u,
    0x31F9D647u, 0x79AAF413u, 0x6BC0D1CAu, 0x2393F39Eu, 0x520A7AC9u, 0x1A59589Du,
    0x185587CCu, 0x5006A598u, 0x219F2CCFu, 0x69CC0E9Bu, 0x2586926Du, 0x6DD5B039u,
    0x1C4C396Eu, 0x541F1B3Au, 0x5613C46Bu, 0x1E40E63Fu, 0x6FD96F68u, 0x278A4D3Cu,
    0x5E20B92Fu, 0x16739B7Bu, 0x67EA122Cu, 0x2FB93078u, 0x2DB5EF29u, 0x65E6CD7Du,
    0x147F442Au, 0x5C2C667Eu, 0x1066FA88u, 0x5835D8DCu, 0x29AC518Bu, 0x61FF73DFu,
    0x63F3AC8Eu, 0x2BA08EDAu, 0x5A39078Du, 0x126A25D9u, 0x7EED4C3Fu, 0x36BE6E6Bu,
    0x4727E73Cu, 0x0F74C568u, 0x0D781A39u, 0x452B386Du, 0x34B2B13Au, 0x7CE1936Eu,
    0x30AB0F98u, 0x78F82DCCu, 0x0961A49Bu, 0x413286CFu, 0x433E599Eu, 0x0B6D7BCAu,
    0x7AF4F29Du, 0x32A7D0C9u, 0x4B0D24DAu, 0x035E068Eu, 0x72C78FD9u, 0x3A94AD8Du,
    0x389872DCu, 0x70CB5088u, 0x0152D9DFu, 0x4901FB8Bu, 0x054B677Du, 0x4D184529u,
    0x3C81CC7Eu, 0x74D2EE2Au, 0x76DE317Bu, 0x3E8D132Fu, 0x4F149A78u, 0x0747B82Cu,
    0x152D9DF5u, 0x5D7EBFA1u, 0x2CE736F6u, 0x64B414A2u, 0x66B8CBF3u, 0x2EEBE9A7u,
    0x5F7260F0u, 0x172142A4u, 0x5B6BDE52u, 0x1338FC06u, 0x62A17551u, 0x2AF25705u,
    0x28FE8854u, 0x60ADAA00u, 0x11342357u, 0x59670103u, 0x20CDF510u, 0x689ED744u,
    0x19075E13u, 0x51547C47u, 0x5358A316u, 0x1B0B8142u, 0x6A920815u, 0x22C12A41u,
    0x6E8BB6B7u, 0x26D894E3u, 0x57411DB4u, 0x1F123FE0u, 0x1D1EE0B1u, 0x554DC2E5u,
    0x24D44BB2u, 0x6C8769E6u, 0x54B677D5u, 0x1CE55581u, 0x6D7CDCD6u, 0x252FFE82u,
    0x272321D3u, 0x6F700387u, 0x1EE98AD0u, 0x56BAA884u, 0x1AF03472u, 0x52A31626u,
    0x233A9F71u, 0x6B69BD25u, 0x69656274u, 0x21364020u, 0x50AFC977u, 0x18FCEB23u,
    0x61561F30u, 0x29053D64u, 0x589CB433u, 0x10CF9667u, 0x12C34936u, 0x5A906B62u,
    0x2B09E235u, 0x635AC061u, 0x2F105C97u, 0x67437EC3u, 0x16DAF794u, 0x5E89D5C0u,
    0x5C850A91u, 0x14D628C5u, 0x654FA192u, 0x2D1C83C6u, 0x3F76A61Fu, 0x7725844Bu,
    0x06BC0D1Cu, 0x4EEF2F48u, 0x4CE3F019u, 0x04B0D24Du, 0x75295B1Au, 0x3D7A794Eu,
    0x7130E5B8u, 0x3963C7ECu, 0x48FA4EBBu, 0x00A96CEFu, 0x02A5B3BEu, 0x4AF691EAu,
    0x3B6F18BDu, 0x733C3AE9u, 0x0A96CEFAu, 0x42C5ECAEu, 0x335C65F9u, 0x7B0F47ADu,
    0x790398FCu, 0x3150BAA8u, 0x40C933FFu, 0x089A11ABu, 0x44D08D5Du, 0x0C83AF09u,
    0x7D1A265Eu, 0x3549040Au, 0x3745DB5Bu, 0x7F16F90Fu, 0x0E8F7058u, 0x46DC520Cu,
    0x2A5B3BEAu, 0x620819BEu, 0x139190E9u, 0x5BC2B2BDu, 0x59CE6DECu, 0x119D4FB8u,
    0x6004C6EFu, 0x2857E4BBu, 0x641D784Du, 0x2C4E5A19u, 0x5DD7D34Eu, 0x1584F11Au,
    0x17882E4Bu, 0x5FDB0C1Fu, 0x2E428548u, 0x6611A71Cu, 0x1FBB530Fu, 0x57E8715Bu,
    0x2671F80Cu, 0x6E22DA58u, 0x6C2E0509u, 0x247D275Du, 0x55E4AE0Au, 0x1DB78C5Eu,
    0x51FD10A8u, 0x19AE32FCu, 0x6837BBABu, 0x206499FFu, 0x226846AEu, 0x6A3B64FAu,
    0x1BA2EDADu, 0x53F1CFF9u, 0x419BEA20u, 0x09C8C874u, 0x78514123u, 0x30026377u,
    0x320EBC26u, 0x7A5D9E72u, 0x0BC41725u, 0x43973571u, 0x0FDDA987u, 0x478E8BD3u,
    0x36170284u, 0x7E4420D0u, 0x7C48FF81u, 0x341BDDD5u, 0x45825482u, 0x0DD176D6u,
    0x747B82C5u, 0x3C28A091u, 0x4DB129C6u, 0x05E20B92u, 0x07EED4C3u, 0x4FBDF697u,
    0x3E247FC0u, 0x76775D94u, 0x3A3DC162u, 0x726EE336u, 0x03F76A61u, 0x4BA44835u,
    0x49A89764u, 0x01FBB530u, 0x70623C67u, 0x38311E33u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketTable: reflected CRC table for polynomial 0xFCEE1BC5.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x1A70D7FEu, 0x34E1AFFCu, 0x2E917802u, 0x69C35FF8u, 0x73B38806u,
    0x5D22F004u, 0x475227FAu, 0xD386BFF0u, 0xC9F6680Eu, 0xE767100Cu, 0xFD17C7F2u,
    0xBA45E008u, 0xA03537F6u, 0x8EA44FF4u, 0x94D4980Au, 0x5ED1486Bu, 0x44A19F95u,
    0x6A30E797u, 0x70403069u, 0x37121793u, 0x2D62C06Du, 0x03F3B86Fu, 0x19836F91u,
    0x8D57F79Bu, 0x97272065u, 0xB9B65867u, 0xA3C68F99u, 0xE494A863u, 0xFEE47F9Du,
    0xD075079Fu, 0xCA05D061u, 0xBDA290D6u, 0xA7D24728u, 0x89433F2Au, 0x9333E8D4u,
    0xD461CF2Eu, 0xCE1118D0u, 0xE08060D2u, 0xFAF0B72Cu, 0x6E242F26u, 0x7454F8D8u,
    0x5AC580DAu, 0x40B55724u, 0x07E770DEu, 0x1D97A720u, 0x3306DF22u, 0x297608DCu,
    0xE373D8BDu, 0xF9030F43u, 0xD7927741u, 0xCDE2A0BFu, 0x8AB08745u, 0x90C050BBu,
    0xBE5128B9u, 0xA421FF47u, 0x30F5674Du, 0x2A85B0B3u, 0x0414C8B1u, 0x1E641F4Fu,
    0x593638B5u, 0x4346EF4Bu, 0x6DD79749u, 0x77A740B7u, 0x82991627u, 0x98E9C1D9u,
    0xB678B9DBu, 0xAC086E25u, 0xEB5A49DFu, 0xF12A9E21u, 0xDFBBE623u, 0xC5CB31DDu,
    0x511FA9D7u, 0x4B6F7E29u, 0x65FE062Bu, 0x7F8ED1D5u, 0x38DCF62Fu, 0x22AC21D1u,
    0x0C3D59D3u, 0x164D8E2Du, 0xDC485E4Cu, 0xC63889B2u, 0xE8A9F1B0u, 0xF2D9264Eu,
    0xB58B01B4u, 0xAFFBD64Au, 0x816AAE48u, 0x9B1A79B6u, 0x0FCEE1BCu, 0x15BE3642u,
    0x3B2F4E40u, 0x215F99BEu, 0x660DBE44u, 0x7C7D69BAu, 0x52EC11B8u, 0x489CC646u,
    0x3F3B86F1u, 0x254B510Fu, 0x0BDA290Du, 0x11AAFEF3u, 0x56F8D909u, 0x4C880EF7u,
    0x621976F5u, 0x7869A10Bu, 0xECBD3901u, 0xF6CDEEFFu, 0xD85C96FDu, 0xC22C4103u,
    0x857E66F9u, 0x9F0EB107u, 0xB19FC905u, 0xABEF1EFBu, 0x61EACE9Au, 0x7B9A1964u,
    0x550B6166u, 0x4F7BB698u, 0x08299162u, 0x1259469Cu, 0x3CC83E9Eu, 0x26B8E960u,
    0xB26C716Au, 0xA81CA694u, 0x868DDE96u, 0x9CFD0968u, 0xDBAF2E92u, 0xC1DFF96Cu,
    0xEF4E816Eu, 0xF53E5690u, 0xFCEE1BC5u, 0xE69ECC3Bu, 0xC80FB439u, 0xD27F63C7u,
    0x952D443Du, 0x8F5D93C3u, 0xA1CCEBC1u, 0xBBBC3C3Fu, 0x2F68A435u, 0x351873CBu,
    0x1B890BC9u, 0x01F9DC37u, 0x46ABFBCDu, 0x5CDB2C33u, 0x724A5431u, 0x683A83CFu,
    0xA23F53AEu, 0xB84F8450u, 0x96DEFC52u, 0x8CAE2BACu, 0xCBFC0C56u, 0xD18CDBA8u,
    0xFF1DA3AAu, 0xE56D7454u, 0x71B9EC5Eu, 0x6BC93BA0u, 0x455843A2u, 0x5F28945Cu,
    0x187AB3A6u, 0x020A6458u, 0x2C9B1C5Au, 0x36EBCBA4u, 0x414C8B13u, 0x5B3C5CEDu,
    0x75AD24EFu, 0x6FDDF311u, 0x288FD4EBu, 0x32FF0315u, 0x1C6E7B17u, 0x061EACE9u,
    0x92CA34E3u, 0x88BAE31Du, 0xA62B9B1Fu, 0xBC5B4CE1u, 0xFB096B1Bu, 0xE179BCE5u,
    0xCFE8C4E7u, 0xD5981319u, 0x1F9DC378u, 0x05ED1486u, 0x2B7C6C84u, 0x310CBB7Au,
    0x765E9C80u, 0x6C2E4B7Eu, 0x42BF337Cu, 0x58CFE482u, 0xCC1B7C88u, 0xD66BAB76u,
    0xF8FAD374u, 0xE28A048Au, 0xA5D82370u, 0xBFA8F48Eu, 0x91398C8Cu, 0x8B495B72u,
    0x7E770DE2u, 0x6407DA1Cu, 0x4A96A21Eu, 0x50E675E0u, 0x17B4521Au, 0x0DC485E4u,
    0x2355FDE6u, 0x39252A18u, 0xADF1B212u, 0xB78165ECu, 0x99101DEEu, 0x8360CA10u,
    0xC432EDEAu, 0xDE423A14u, 0xF0D34216u, 0xEAA395E8u, 0x20A64589u, 0x3AD69277u,
    0x1447EA75u, 0x0E373D8Bu, 0x49651A71u, 0x5315CD8Fu, 0x7D84B58Du, 0x67F46273u,
    0xF320FA79u, 0xE9502D87u, 0xC7C15585u, 0xDDB1827Bu, 0x9AE3A581u, 0x8093727Fu,
    0xAE020A7Du, 0xB472DD83u, 0xC3D59D34u, 0xD9A54ACAu, 0xF73432C8u, 0xED44E536u,
    0xAA16C2CCu, 0xB0661532u, 0x9EF76D30u, 0x8487BACEu, 0x105322C4u, 0x0A23F53Au,
    0x24B28D38u, 0x3EC25AC6u, 0x79907D3Cu, 0x63E0AAC2u, 0x4D71D2C0u, 0x5701053Eu,
    0x9D04D55Fu, 0x877402A1u, 0xA9E57AA3u, 0xB395AD5Du, 0xF4C78AA7u, 0xEEB75D59u,
    0xC026255Bu, 0xDA56F2A5u, 0x4E826AAFu, 0x54F2BD51u, 0x7A63C553u, 0x601312ADu,
    0x27413557u, 0x3D31E2A9u, 0x13A09AABu, 0x09D04D55u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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

// BucketVecFast: 3-component vector helpers.
struct BucketVecFast { float x, y, z; };
inline BucketVecFast operator+(BucketVecFast a, BucketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecFast operator-(BucketVecFast a, BucketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecFast operator*(BucketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecFast a, BucketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecFast cross(BucketVecFast a, BucketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecFast a) { return std::sqrt(dot(a, a)); }
inline BucketVecFast normalize(BucketVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecFast{0, 0, 0}; }
inline BucketVecFast lerp(BucketVecFast a, BucketVecFast b, float t) { return a + (b - a) * t; }

enum class BatchKind : uint16_t {
    Resident = 0,
    Staged = 1,
    Unique = 4,
    Shared = 6,
    Culled = 8,
    Draining = 5,
    Unreliable = 24,
    Late = 7,
    Sensor = 9,
    Corrected = 18,
    Duplicate = 40,
    Retired = 11,
    Active = 25,
    Closed = 13,
    Acked = 56,
    Clean = 30,
    Ducked = 16,
    Static = 17,
    Awake = 19,
    Authoritative = 20,
    Predicted = 21,
    Dirty = 22
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Resident: return "Resident";
        case BatchKind::Staged: return "Staged";
        case BatchKind::Unique: return "Unique";
        case BatchKind::Shared: return "Shared";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Draining: return "Draining";
        case BatchKind::Unreliable: return "Unreliable";
        case BatchKind::Late: return "Late";
        case BatchKind::Sensor: return "Sensor";
        case BatchKind::Corrected: return "Corrected";
        case BatchKind::Duplicate: return "Duplicate";
        case BatchKind::Retired: return "Retired";
        case BatchKind::Active: return "Active";
        case BatchKind::Closed: return "Closed";
        case BatchKind::Acked: return "Acked";
        case BatchKind::Clean: return "Clean";
        case BatchKind::Ducked: return "Ducked";
        case BatchKind::Static: return "Static";
        case BatchKind::Awake: return "Awake";
        case BatchKind::Authoritative: return "Authoritative";
        case BatchKind::Predicted: return "Predicted";
        case BatchKind::Dirty: return "Dirty";
    }
    return "?";
}

inline uint32_t hashCellMixEx(const void* data, size_t n, uint32_t seed = 0x401DC5CEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x16494975u; k = (k << 15) | (k >> 17); k *= 0xD8716657u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE1AAFE5Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x16494975u; t = (t << 15) | (t >> 17); t *= 0xD8716657u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMixPacked(const void* data, size_t n, uint32_t seed = 0xAD3880C0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A3DE3FFu; k = (k << 13) | (k >> 19); k *= 0x765FF651u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEBA6C9C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A3DE3FFu; t = (t << 13) | (t >> 19); t *= 0x765FF651u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryEx { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class AnchorRegistryEx {
public:
    HandleAnchorRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryEx h) {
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

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xE95A3AC1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC7552FEDu; k = (k << 13) | (k >> 19); k *= 0xFD2E3EEFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x10883E74u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC7552FEDu; t = (t << 13) | (t >> 19); t *= 0xFD2E3EEFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixDense(const void* data, size_t n, uint32_t seed = 0x82E63474u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6954890Fu; k = (k << 13) | (k >> 19); k *= 0x9D23F7A7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA75B9C91u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6954890Fu; t = (t << 13) | (t >> 19); t *= 0x9D23F7A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// PacketRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryFast { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class PacketRegistryFast {
public:
    HandlePacketRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryFast h) {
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

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x0F5F04DEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2AAE9C3u; k = (k << 11) | (k >> 21); k *= 0x512D81DDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x48895579u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2AAE9C3u; t = (t << 11) | (t >> 21); t *= 0x512D81DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
