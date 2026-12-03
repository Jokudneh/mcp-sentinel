// src/render/resources/voice_planner_067a.inl
// ath engine 41.30-beta -- render/resources
#include <cstdlib>
#include <cstddef>
#include <vector>
#include <mutex>
#include <thread>
#include <memory>
#include <functional>
#include <array>
#include <cmath>
#include <new>

namespace ath::render {

static constexpr const char* kBuild_067a = "41.30-beta";

// EntryTable: reflected CRC table for polynomial 0x424B6271.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x4DB95846u, 0x1FE4746Fu, 0x525D2C29u, 0x3FC8E8DEu, 0x7271B098u,
    0x202C9CB1u, 0x6D95C4F7u, 0x7F91D1BCu, 0x322889FAu, 0x6075A5D3u, 0x2DCCFD95u,
    0x40593962u, 0x0DE06124u, 0x5FBD4D0Du, 0x1204154Bu, 0x7BB5679Bu, 0x360C3FDDu,
    0x645113F4u, 0x29E84BB2u, 0x447D8F45u, 0x09C4D703u, 0x5B99FB2Au, 0x1620A36Cu,
    0x0424B627u, 0x499DEE61u, 0x1BC0C248u, 0x56799A0Eu, 0x3BEC5EF9u, 0x765506BFu,
    0x24082A96u, 0x69B172D0u, 0x73FC0BD5u, 0x3E455393u, 0x6C187FBAu, 0x21A127FCu,
    0x4C34E30Bu, 0x018DBB4Du, 0x53D09764u, 0x1E69CF22u, 0x0C6DDA69u, 0x41D4822Fu,
    0x1389AE06u, 0x5E30F640u, 0x33A532B7u, 0x7E1C6AF1u, 0x2C4146D8u, 0x61F81E9Eu,
    0x08496C4Eu, 0x45F03408u, 0x17AD1821u, 0x5A144067u, 0x37818490u, 0x7A38DCD6u,
    0x2865F0FFu, 0x65DCA8B9u, 0x77D8BDF2u, 0x3A61E5B4u, 0x683CC99Du, 0x258591DBu,
    0x4810552Cu, 0x05A90D6Au, 0x57F42143u, 0x1A4D7905u, 0x636ED349u, 0x2ED78B0Fu,
    0x7C8AA726u, 0x3133FF60u, 0x5CA63B97u, 0x111F63D1u, 0x43424FF8u, 0x0EFB17BEu,
    0x1CFF02F5u, 0x51465AB3u, 0x031B769Au, 0x4EA22EDCu, 0x2337EA2Bu, 0x6E8EB26Du,
    0x3CD39E44u, 0x716AC602u, 0x18DBB4D2u, 0x5562EC94u, 0x073FC0BDu, 0x4A8698FBu,
    0x27135C0Cu, 0x6AAA044Au, 0x38F72863u, 0x754E7025u, 0x674A656Eu, 0x2AF33D28u,
    0x78AE1101u, 0x35174947u, 0x58828DB0u, 0x153BD5F6u, 0x4766F9DFu, 0x0ADFA199u,
    0x1092D89Cu, 0x5D2B80DAu, 0x0F76ACF3u, 0x42CFF4B5u, 0x2F5A3042u, 0x62E36804u,
    0x30BE442Du, 0x7D071C6Bu, 0x6F030920u, 0x22BA5166u, 0x70E77D4Fu, 0x3D5E2509u,
    0x50CBE1FEu, 0x1D72B9B8u, 0x4F2F9591u, 0x0296CDD7u, 0x6B27BF07u, 0x269EE741u,
    0x74C3CB68u, 0x397A932Eu, 0x54EF57D9u, 0x19560F9Fu, 0x4B0B23B6u, 0x06B27BF0u,
    0x14B66EBBu, 0x590F36FDu, 0x0B521AD4u, 0x46EB4292u, 0x2B7E8665u, 0x66C7DE23u,
    0x349AF20Au, 0x7923AA4Cu, 0x424B6271u, 0x0FF23A37u, 0x5DAF161Eu, 0x10164E58u,
    0x7D838AAFu, 0x303AD2E9u, 0x6267FEC0u, 0x2FDEA686u, 0x3DDAB3CDu, 0x7063EB8Bu,
    0x223EC7A2u, 0x6F879FE4u, 0x02125B13u, 0x4FAB0355u, 0x1DF62F7Cu, 0x504F773Au,
    0x39FE05EAu, 0x74475DACu, 0x261A7185u, 0x6BA329C3u, 0x0636ED34u, 0x4B8FB572u,
    0x19D2995Bu, 0x546BC11Du, 0x466FD456u, 0x0BD68C10u, 0x598BA039u, 0x1432F87Fu,
    0x79A73C88u, 0x341E64CEu, 0x664348E7u, 0x2BFA10A1u, 0x31B769A4u, 0x7C0E31E2u,
    0x2E531DCBu, 0x63EA458Du, 0x0E7F817Au, 0x43C6D93Cu, 0x119BF515u, 0x5C22AD53u,
    0x4E26B818u, 0x039FE05Eu, 0x51C2CC77u, 0x1C7B9431u, 0x71EE50C6u, 0x3C570880u,
    0x6E0A24A9u, 0x23B37CEFu, 0x4A020E3Fu, 0x07BB5679u, 0x55E67A50u, 0x185F2216u,
    0x75CAE6E1u, 0x3873BEA7u, 0x6A2E928Eu, 0x2797CAC8u, 0x3593DF83u, 0x782A87C5u,
    0x2A77ABECu, 0x67CEF3AAu, 0x0A5B375Du, 0x47E26F1Bu, 0x15BF4332u, 0x58061B74u,
    0x2125B138u, 0x6C9CE97Eu, 0x3EC1C557u, 0x73789D11u, 0x1EED59E6u, 0x535401A0u,
    0x01092D89u, 0x4CB075CFu, 0x5EB46084u, 0x130D38C2u, 0x415014EBu, 0x0CE94CADu,
    0x617C885Au, 0x2CC5D01Cu, 0x7E98FC35u, 0x3321A473u, 0x5A90D6A3u, 0x17298EE5u,
    0x4574A2CCu, 0x08CDFA8Au, 0x65583E7Du, 0x28E1663Bu, 0x7ABC4A12u, 0x37051254u,
    0x2501071Fu, 0x68B85F59u, 0x3AE57370u, 0x775C2B36u, 0x1AC9EFC1u, 0x5770B787u,
    0x052D9BAEu, 0x4894C3E8u, 0x52D9BAEDu, 0x1F60E2ABu, 0x4D3DCE82u, 0x008496C4u,
    0x6D115233u, 0x20A80A75u, 0x72F5265Cu, 0x3F4C7E1Au, 0x2D486B51u, 0x60F13317u,
    0x32AC1F3Eu, 0x7F154778u, 0x1280838Fu, 0x5F39DBC9u, 0x0D64F7E0u, 0x40DDAFA6u,
    0x296CDD76u, 0x64D58530u, 0x3688A919u, 0x7B31F15Fu, 0x16A435A8u, 0x5B1D6DEEu,
    0x094041C7u, 0x44F91981u, 0x56FD0CCAu, 0x1B44548Cu, 0x491978A5u, 0x04A020E3u,
    0x6935E414u, 0x248CBC52u, 0x76D1907Bu, 0x3B68C83Du,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class InputKindShared : uint16_t {
    Predicted = 0,
    Unreliable = 2,
    Idle = 3,
    Unique = 4,
    Ducked = 16,
    Visible = 10,
    Shared = 24,
    Authoritative = 28,
    Streaming = 17,
    Resolved = 9,
    Sensor = 40,
    Pending = 11
};
inline const char* toString(InputKindShared v) {
    switch (v) {
        case InputKindShared::Predicted: return "Predicted";
        case InputKindShared::Unreliable: return "Unreliable";
        case InputKindShared::Idle: return "Idle";
        case InputKindShared::Unique: return "Unique";
        case InputKindShared::Ducked: return "Ducked";
        case InputKindShared::Visible: return "Visible";
        case InputKindShared::Shared: return "Shared";
        case InputKindShared::Authoritative: return "Authoritative";
        case InputKindShared::Streaming: return "Streaming";
        case InputKindShared::Resolved: return "Resolved";
        case InputKindShared::Sensor: return "Sensor";
        case InputKindShared::Pending: return "Pending";
    }
    return "?";
}

enum class BucketKind : uint16_t {
    Locked = 0,
    Muted = 4,
    Sleeping = 2,
    Unreliable = 12,
    Retired = 8,
    Evicted = 20,
    Closed = 6,
    Staged = 7,
    Sensor = 9,
    Trigger = 10,
    Resolved = 40,
    Interpolated = 22,
    Reliable = 48,
    OneShot = 26,
    Occluded = 14,
    Ordered = 15,
    Open = 16,
    Faded = 68,
    Resident = 18,
    Stalled = 76,
    Acked = 41,
    Visible = 21,
    Pending = 88,
    None = 23,
    Idle = 49,
    Active = 50,
    Duplicate = 27,
    Shared = 108,
    Queued = 56,
    Late = 116,
    Ready = 60,
    Clean = 124,
    Sequenced = 32,
    Corrected = 66,
    Looping = 34,
    Unique = 35
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Locked: return "Locked";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Unreliable: return "Unreliable";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Staged: return "Staged";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Resolved: return "Resolved";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::OneShot: return "OneShot";
        case BucketKind::Occluded: return "Occluded";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Open: return "Open";
        case BucketKind::Faded: return "Faded";
        case BucketKind::Resident: return "Resident";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::Acked: return "Acked";
        case BucketKind::Visible: return "Visible";
        case BucketKind::Pending: return "Pending";
        case BucketKind::None: return "None";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Active: return "Active";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Queued: return "Queued";
        case BucketKind::Late: return "Late";
        case BucketKind::Ready: return "Ready";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Sequenced: return "Sequenced";
        case BucketKind::Corrected: return "Corrected";
        case BucketKind::Looping: return "Looping";
        case BucketKind::Unique: return "Unique";
    }
    return "?";
}

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

inline uint32_t hashBoneMixDense(const void* data, size_t n, uint32_t seed = 0x24B35471u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3BF5C73Du; k = (k << 17) | (k >> 15); k *= 0x4F053C39u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF13F8FCDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3BF5C73Du; t = (t << 17) | (t >> 15); t *= 0x4F053C39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x4931DE30u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5B25A09Du; k = (k << 17) | (k >> 15); k *= 0x12F4D023u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x09F04FBAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5B25A09Du; t = (t << 17) | (t >> 15); t *= 0x12F4D023u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochKindFast : uint16_t {
    Draining = 0,
    Staged = 4,
    Streaming = 8,
    Sensor = 12,
    Resolved = 9,
    None = 20,
    Static = 6,
    Trigger = 14,
    Duplicate = 16,
    Ordered = 10,
    Clean = 11,
    Authoritative = 22,
    Late = 13
};
inline const char* toString(EpochKindFast v) {
    switch (v) {
        case EpochKindFast::Draining: return "Draining";
        case EpochKindFast::Staged: return "Staged";
        case EpochKindFast::Streaming: return "Streaming";
        case EpochKindFast::Sensor: return "Sensor";
        case EpochKindFast::Resolved: return "Resolved";
        case EpochKindFast::None: return "None";
        case EpochKindFast::Static: return "Static";
        case EpochKindFast::Trigger: return "Trigger";
        case EpochKindFast::Duplicate: return "Duplicate";
        case EpochKindFast::Ordered: return "Ordered";
        case EpochKindFast::Clean: return "Clean";
        case EpochKindFast::Authoritative: return "Authoritative";
        case EpochKindFast::Late: return "Late";
    }
    return "?";
}

inline uint32_t hashProbeMixLinear(const void* data, size_t n, uint32_t seed = 0x5EA399A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE01C643u; k = (k << 16) | (k >> 16); k *= 0x4528F979u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5EE60A1Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE01C643u; t = (t << 16) | (t >> 16); t *= 0x4528F979u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x5986E59Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x94832F27u; k = (k << 17) | (k >> 15); k *= 0x0C692A8Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE3F27BADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x94832F27u; t = (t << 17) | (t >> 15); t *= 0x0C692A8Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

enum class BatchKind : uint16_t {
    Trigger = 0,
    Sequenced = 2,
    Visible = 4,
    OneShot = 3,
    Ready = 5,
    Active = 10,
    Looping = 24,
    Open = 7,
    Resident = 32,
    Late = 36,
    Predicted = 20,
    Culled = 11,
    Authoritative = 12,
    Kinematic = 13,
    Faded = 56,
    Ordered = 60,
    Evicted = 16,
    Awake = 68,
    Dynamic = 18
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Trigger: return "Trigger";
        case BatchKind::Sequenced: return "Sequenced";
        case BatchKind::Visible: return "Visible";
        case BatchKind::OneShot: return "OneShot";
        case BatchKind::Ready: return "Ready";
        case BatchKind::Active: return "Active";
        case BatchKind::Looping: return "Looping";
        case BatchKind::Open: return "Open";
        case BatchKind::Resident: return "Resident";
        case BatchKind::Late: return "Late";
        case BatchKind::Predicted: return "Predicted";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Authoritative: return "Authoritative";
        case BatchKind::Kinematic: return "Kinematic";
        case BatchKind::Faded: return "Faded";
        case BatchKind::Ordered: return "Ordered";
        case BatchKind::Evicted: return "Evicted";
        case BatchKind::Awake: return "Awake";
        case BatchKind::Dynamic: return "Dynamic";
    }
    return "?";
}

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

enum class PixelKindStable : uint16_t {
    Evicted = 0,
    Sensor = 1,
    Ducked = 4,
    Open = 3,
    Stalled = 5,
    Kinematic = 20,
    Reliable = 6,
    Duplicate = 28,
    Pending = 16,
    Staged = 9,
    Ordered = 40,
    Corrected = 11,
    Faded = 12,
    Acked = 52
};
inline const char* toString(PixelKindStable v) {
    switch (v) {
        case PixelKindStable::Evicted: return "Evicted";
        case PixelKindStable::Sensor: return "Sensor";
        case PixelKindStable::Ducked: return "Ducked";
        case PixelKindStable::Open: return "Open";
        case PixelKindStable::Stalled: return "Stalled";
        case PixelKindStable::Kinematic: return "Kinematic";
        case PixelKindStable::Reliable: return "Reliable";
        case PixelKindStable::Duplicate: return "Duplicate";
        case PixelKindStable::Pending: return "Pending";
        case PixelKindStable::Staged: return "Staged";
        case PixelKindStable::Ordered: return "Ordered";
        case PixelKindStable::Corrected: return "Corrected";
        case PixelKindStable::Faded: return "Faded";
        case PixelKindStable::Acked: return "Acked";
    }
    return "?";
}

enum class FenceState : uint16_t {
    Active = 0,
    Culled = 4,
    Ready = 2,
    Sleeping = 3,
    Duplicate = 16,
    Authoritative = 20,
    OneShot = 6,
    Interpolated = 7,
    Retired = 17,
    Closed = 9,
    Sensor = 10,
    Lost = 44,
    Stalled = 12,
    Resident = 26,
    Streaming = 14,
    Resolved = 15,
    Draining = 18,
    Kinematic = 34,
    Shared = 19,
    Evicted = 38,
    Sequenced = 40,
    None = 42,
    Reliable = 22,
    Visible = 46,
    Ducked = 24,
    Faded = 25,
    Acked = 104,
    Ordered = 27,
    Locked = 112,
    Dynamic = 58,
    Static = 60,
    Muted = 31
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Active: return "Active";
        case FenceState::Culled: return "Culled";
        case FenceState::Ready: return "Ready";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::Authoritative: return "Authoritative";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Interpolated: return "Interpolated";
        case FenceState::Retired: return "Retired";
        case FenceState::Closed: return "Closed";
        case FenceState::Sensor: return "Sensor";
        case FenceState::Lost: return "Lost";
        case FenceState::Stalled: return "Stalled";
        case FenceState::Resident: return "Resident";
        case FenceState::Streaming: return "Streaming";
        case FenceState::Resolved: return "Resolved";
        case FenceState::Draining: return "Draining";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::Shared: return "Shared";
        case FenceState::Evicted: return "Evicted";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::None: return "None";
        case FenceState::Reliable: return "Reliable";
        case FenceState::Visible: return "Visible";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Faded: return "Faded";
        case FenceState::Acked: return "Acked";
        case FenceState::Ordered: return "Ordered";
        case FenceState::Locked: return "Locked";
        case FenceState::Dynamic: return "Dynamic";
        case FenceState::Static: return "Static";
        case FenceState::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::render
