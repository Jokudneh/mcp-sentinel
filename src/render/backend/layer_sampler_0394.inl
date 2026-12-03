// src/render/backend/layer_sampler_0394.inl
// ath engine 41.30-beta -- render/backend
#include <cmath>
#include <mutex>
#include <utility>
#include <condition_variable>
#include <cstdlib>
#include <array>
#include <new>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_0394 = "41.30-beta";

enum class SlotState : uint16_t {
    Evicted = 0,
    Interpolated = 4,
    Dynamic = 2,
    Staged = 6,
    Authoritative = 5,
    Idle = 10,
    Awake = 7,
    Duplicate = 14,
    Late = 32,
    Shared = 18,
    Streaming = 11,
    Predicted = 12,
    Trigger = 24,
    Active = 26,
    Acked = 15
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Evicted: return "Evicted";
        case SlotState::Interpolated: return "Interpolated";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Staged: return "Staged";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Idle: return "Idle";
        case SlotState::Awake: return "Awake";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Late: return "Late";
        case SlotState::Shared: return "Shared";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Trigger: return "Trigger";
        case SlotState::Active: return "Active";
        case SlotState::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x52CABE82u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x14781D05u; k = (k << 17) | (k >> 15); k *= 0x46623F29u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA996393Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x14781D05u; t = (t << 17) | (t >> 15); t *= 0x46623F29u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecPacked: 3-component vector helpers.
struct EpochVecPacked { float x, y, z; };
inline EpochVecPacked operator+(EpochVecPacked a, EpochVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecPacked operator-(EpochVecPacked a, EpochVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecPacked operator*(EpochVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecPacked a, EpochVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecPacked cross(EpochVecPacked a, EpochVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecPacked a) { return std::sqrt(dot(a, a)); }
inline EpochVecPacked normalize(EpochVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVecPacked{0, 0, 0}; }
inline EpochVecPacked lerp(EpochVecPacked a, EpochVecPacked b, float t) { return a + (b - a) * t; }

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

// HandleTableStable: reflected CRC table for polynomial 0xD09B0725.
static const uint32_t kHandleTableStable[256] = {
    0x00000000u, 0xA6A26678u, 0xEC72C2BBu, 0x4AD0A4C3u, 0x79D38B3Du, 0xDF71ED45u,
    0x95A14986u, 0x33032FFEu, 0xF3A7167Au, 0x55057002u, 0x1FD5D4C1u, 0xB977B2B9u,
    0x8A749D47u, 0x2CD6FB3Fu, 0x66065FFCu, 0xC0A43984u, 0x467822BFu, 0xE0DA44C7u,
    0xAA0AE004u, 0x0CA8867Cu, 0x3FABA982u, 0x9909CFFAu, 0xD3D96B39u, 0x757B0D41u,
    0xB5DF34C5u, 0x137D52BDu, 0x59ADF67Eu, 0xFF0F9006u, 0xCC0CBFF8u, 0x6AAED980u,
    0x207E7D43u, 0x86DC1B3Bu, 0x8CF0457Eu, 0x2A522306u, 0x608287C5u, 0xC620E1BDu,
    0xF523CE43u, 0x5381A83Bu, 0x19510CF8u, 0xBFF36A80u, 0x7F575304u, 0xD9F5357Cu,
    0x932591BFu, 0x3587F7C7u, 0x0684D839u, 0xA026BE41u, 0xEAF61A82u, 0x4C547CFAu,
    0xCA8867C1u, 0x6C2A01B9u, 0x26FAA57Au, 0x8058C302u, 0xB35BECFCu, 0x15F98A84u,
    0x5F292E47u, 0xF98B483Fu, 0x392F71BBu, 0x9F8D17C3u, 0xD55DB300u, 0x73FFD578u,
    0x40FCFA86u, 0xE65E9CFEu, 0xAC8E383Du, 0x0A2C5E45u, 0xB8D684B7u, 0x1E74E2CFu,
    0x54A4460Cu, 0xF2062074u, 0xC1050F8Au, 0x67A769F2u, 0x2D77CD31u, 0x8BD5AB49u,
    0x4B7192CDu, 0xEDD3F4B5u, 0xA7035076u, 0x01A1360Eu, 0x32A219F0u, 0x94007F88u,
    0xDED0DB4Bu, 0x7872BD33u, 0xFEAEA608u, 0x580CC070u, 0x12DC64B3u, 0xB47E02CBu,
    0x877D2D35u, 0x21DF4B4Du, 0x6B0FEF8Eu, 0xCDAD89F6u, 0x0D09B072u, 0xABABD60Au,
    0xE17B72C9u, 0x47D914B1u, 0x74DA3B4Fu, 0xD2785D37u, 0x98A8F9F4u, 0x3E0A9F8Cu,
    0x3426C1C9u, 0x9284A7B1u, 0xD8540372u, 0x7EF6650Au, 0x4DF54AF4u, 0xEB572C8Cu,
    0xA187884Fu, 0x0725EE37u, 0xC781D7B3u, 0x6123B1CBu, 0x2BF31508u, 0x8D517370u,
    0xBE525C8Eu, 0x18F03AF6u, 0x52209E35u, 0xF482F84Du, 0x725EE376u, 0xD4FC850Eu,
    0x9E2C21CDu, 0x388E47B5u, 0x0B8D684Bu, 0xAD2F0E33u, 0xE7FFAAF0u, 0x415DCC88u,
    0x81F9F50Cu, 0x275B9374u, 0x6D8B37B7u, 0xCB2951CFu, 0xF82A7E31u, 0x5E881849u,
    0x1458BC8Au, 0xB2FADAF2u, 0xD09B0725u, 0x7639615Du, 0x3CE9C59Eu, 0x9A4BA3E6u,
    0xA9488C18u, 0x0FEAEA60u, 0x453A4EA3u, 0xE39828DBu, 0x233C115Fu, 0x859E7727u,
    0xCF4ED3E4u, 0x69ECB59Cu, 0x5AEF9A62u, 0xFC4DFC1Au, 0xB69D58D9u, 0x103F3EA1u,
    0x96E3259Au, 0x304143E2u, 0x7A91E721u, 0xDC338159u, 0xEF30AEA7u, 0x4992C8DFu,
    0x03426C1Cu, 0xA5E00A64u, 0x654433E0u, 0xC3E65598u, 0x8936F15Bu, 0x2F949723u,
    0x1C97B8DDu, 0xBA35DEA5u, 0xF0E57A66u, 0x56471C1Eu, 0x5C6B425Bu, 0xFAC92423u,
    0xB01980E0u, 0x16BBE698u, 0x25B8C966u, 0x831AAF1Eu, 0xC9CA0BDDu, 0x6F686DA5u,
    0xAFCC5421u, 0x096E3259u, 0x43BE969Au, 0xE51CF0E2u, 0xD61FDF1Cu, 0x70BDB964u,
    0x3A6D1DA7u, 0x9CCF7BDFu, 0x1A1360E4u, 0xBCB1069Cu, 0xF661A25Fu, 0x50C3C427u,
    0x63C0EBD9u, 0xC5628DA1u, 0x8FB22962u, 0x29104F1Au, 0xE9B4769Eu, 0x4F1610E6u,
    0x05C6B425u, 0xA364D25Du, 0x9067FDA3u, 0x36C59BDBu, 0x7C153F18u, 0xDAB75960u,
    0x684D8392u, 0xCEEFE5EAu, 0x843F4129u, 0x229D2751u, 0x119E08AFu, 0xB73C6ED7u,
    0xFDECCA14u, 0x5B4EAC6Cu, 0x9BEA95E8u, 0x3D48F390u, 0x77985753u, 0xD13A312Bu,
    0xE2391ED5u, 0x449B78ADu, 0x0E4BDC6Eu, 0xA8E9BA16u, 0x2E35A12Du, 0x8897C755u,
    0xC2476396u, 0x64E505EEu, 0x57E62A10u, 0xF1444C68u, 0xBB94E8ABu, 0x1D368ED3u,
    0xDD92B757u, 0x7B30D12Fu, 0x31E075ECu, 0x97421394u, 0xA4413C6Au, 0x02E35A12u,
    0x4833FED1u, 0xEE9198A9u, 0xE4BDC6ECu, 0x421FA094u, 0x08CF0457u, 0xAE6D622Fu,
    0x9D6E4DD1u, 0x3BCC2BA9u, 0x711C8F6Au, 0xD7BEE912u, 0x171AD096u, 0xB1B8B6EEu,
    0xFB68122Du, 0x5DCA7455u, 0x6EC95BABu, 0xC86B3DD3u, 0x82BB9910u, 0x2419FF68u,
    0xA2C5E453u, 0x0467822Bu, 0x4EB726E8u, 0xE8154090u, 0xDB166F6Eu, 0x7DB40916u,
    0x3764ADD5u, 0x91C6CBADu, 0x5162F229u, 0xF7C09451u, 0xBD103092u, 0x1BB256EAu,
    0x28B17914u, 0x8E131F6Cu, 0xC4C3BBAFu, 0x6261DDD7u,
};
inline uint32_t crcHandleTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSocketMixEx(const void* data, size_t n, uint32_t seed = 0xFDEA77F6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6340D29u; k = (k << 14) | (k >> 18); k *= 0x3DB79F09u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7E095B3Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6340D29u; t = (t << 14) | (t >> 18); t *= 0x3DB79F09u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
