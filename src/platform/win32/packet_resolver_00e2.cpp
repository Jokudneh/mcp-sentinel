// src/platform/win32/packet_resolver_00e2.cpp
// ath engine 41.30-beta -- platform/win32
#include <string>
#include <algorithm>
#include <cstring>
#include <atomic>
#include <condition_variable>
#include <mutex>

namespace ath::platform {

static constexpr const char* kBuild_00e2 = "41.30-beta";

// IslandSinkEx: ring of formatted log records; oldest overwritten when full.
class IslandSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingLocal {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~IslandMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xBE0569A2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x82B9C0BDu; k = (k << 12) | (k >> 20); k *= 0xFD8C0FCDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAA9737A4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x82B9C0BDu; t = (t << 12) | (t >> 20); t *= 0xFD8C0FCDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorStateStable : uint16_t {
    Sequenced = 0,
    Clean = 1,
    Dirty = 4,
    Ducked = 3,
    Visible = 8,
    Evicted = 20,
    Static = 24,
    Awake = 7,
    Staged = 9,
    OneShot = 18,
    Queued = 21,
    Dynamic = 22,
    Reliable = 12,
    Unique = 13
};
inline const char* toString(CursorStateStable v) {
    switch (v) {
        case CursorStateStable::Sequenced: return "Sequenced";
        case CursorStateStable::Clean: return "Clean";
        case CursorStateStable::Dirty: return "Dirty";
        case CursorStateStable::Ducked: return "Ducked";
        case CursorStateStable::Visible: return "Visible";
        case CursorStateStable::Evicted: return "Evicted";
        case CursorStateStable::Static: return "Static";
        case CursorStateStable::Awake: return "Awake";
        case CursorStateStable::Staged: return "Staged";
        case CursorStateStable::OneShot: return "OneShot";
        case CursorStateStable::Queued: return "Queued";
        case CursorStateStable::Dynamic: return "Dynamic";
        case CursorStateStable::Reliable: return "Reliable";
        case CursorStateStable::Unique: return "Unique";
    }
    return "?";
}

// SlotSinkEx: ring of formatted log records; oldest overwritten when full.
class SlotSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketTableSparse: reflected CRC table for polynomial 0x5ECA0065.
static const uint32_t kBucketTableSparse[256] = {
    0x00000000u, 0x278CAC3Cu, 0x4F195878u, 0x6895F444u, 0x23A6B03Bu, 0x042A1C07u,
    0x6CBFE843u, 0x4B33447Fu, 0x474D6076u, 0x60C1CC4Au, 0x0854380Eu, 0x2FD89432u,
    0x64EBD04Du, 0x43677C71u, 0x2BF28835u, 0x0C7E2409u, 0x330EC027u, 0x14826C1Bu,
    0x7C17985Fu, 0x5B9B3463u, 0x10A8701Cu, 0x3724DC20u, 0x5FB12864u, 0x783D8458u,
    0x7443A051u, 0x53CF0C6Du, 0x3B5AF829u, 0x1CD65415u, 0x57E5106Au, 0x7069BC56u,
    0x18FC4812u, 0x3F70E42Eu, 0x661D804Eu, 0x41912C72u, 0x2904D836u, 0x0E88740Au,
    0x45BB3075u, 0x62379C49u, 0x0AA2680Du, 0x2D2EC431u, 0x2150E038u, 0x06DC4C04u,
    0x6E49B840u, 0x49C5147Cu, 0x02F65003u, 0x257AFC3Fu, 0x4DEF087Bu, 0x6A63A447u,
    0x55134069u, 0x729FEC55u, 0x1A0A1811u, 0x3D86B42Du, 0x76B5F052u, 0x51395C6Eu,
    0x39ACA82Au, 0x1E200416u, 0x125E201Fu, 0x35D28C23u, 0x5D477867u, 0x7ACBD45Bu,
    0x31F89024u, 0x16743C18u, 0x7EE1C85Cu, 0x596D6460u, 0x71AF0057u, 0x5623AC6Bu,
    0x3EB6582Fu, 0x193AF413u, 0x5209B06Cu, 0x75851C50u, 0x1D10E814u, 0x3A9C4428u,
    0x36E26021u, 0x116ECC1Du, 0x79FB3859u, 0x5E779465u, 0x1544D01Au, 0x32C87C26u,
    0x5A5D8862u, 0x7DD1245Eu, 0x42A1C070u, 0x652D6C4Cu, 0x0DB89808u, 0x2A343434u,
    0x6107704Bu, 0x468BDC77u, 0x2E1E2833u, 0x0992840Fu, 0x05ECA006u, 0x22600C3Au,
    0x4AF5F87Eu, 0x6D795442u, 0x264A103Du, 0x01C6BC01u, 0x69534845u, 0x4EDFE479u,
    0x17B28019u, 0x303E2C25u, 0x58ABD861u, 0x7F27745Du, 0x34143022u, 0x13989C1Eu,
    0x7B0D685Au, 0x5C81C466u, 0x50FFE06Fu, 0x77734C53u, 0x1FE6B817u, 0x386A142Bu,
    0x73595054u, 0x54D5FC68u, 0x3C40082Cu, 0x1BCCA410u, 0x24BC403Eu, 0x0330EC02u,
    0x6BA51846u, 0x4C29B47Au, 0x071AF005u, 0x20965C39u, 0x4803A87Du, 0x6F8F0441u,
    0x63F12048u, 0x447D8C74u, 0x2CE87830u, 0x0B64D40Cu, 0x40579073u, 0x67DB3C4Fu,
    0x0F4EC80Bu, 0x28C26437u, 0x5ECA0065u, 0x7946AC59u, 0x11D3581Du, 0x365FF421u,
    0x7D6CB05Eu, 0x5AE01C62u, 0x3275E826u, 0x15F9441Au, 0x19876013u, 0x3E0BCC2Fu,
    0x569E386Bu, 0x71129457u, 0x3A21D028u, 0x1DAD7C14u, 0x75388850u, 0x52B4246Cu,
    0x6DC4C042u, 0x4A486C7Eu, 0x22DD983Au, 0x05513406u, 0x4E627079u, 0x69EEDC45u,
    0x017B2801u, 0x26F7843Du, 0x2A89A034u, 0x0D050C08u, 0x6590F84Cu, 0x421C5470u,
    0x092F100Fu, 0x2EA3BC33u, 0x46364877u, 0x61BAE44Bu, 0x38D7802Bu, 0x1F5B2C17u,
    0x77CED853u, 0x5042746Fu, 0x1B713010u, 0x3CFD9C2Cu, 0x54686868u, 0x73E4C454u,
    0x7F9AE05Du, 0x58164C61u, 0x3083B825u, 0x170F1419u, 0x5C3C5066u, 0x7BB0FC5Au,
    0x1325081Eu, 0x34A9A422u, 0x0BD9400Cu, 0x2C55EC30u, 0x44C01874u, 0x634CB448u,
    0x287FF037u, 0x0FF35C0Bu, 0x6766A84Fu, 0x40EA0473u, 0x4C94207Au, 0x6B188C46u,
    0x038D7802u, 0x2401D43Eu, 0x6F329041u, 0x48BE3C7Du, 0x202BC839u, 0x07A76405u,
    0x2F650032u, 0x08E9AC0Eu, 0x607C584Au, 0x47F0F476u, 0x0CC3B009u, 0x2B4F1C35u,
    0x43DAE871u, 0x6456444Du, 0x68286044u, 0x4FA4CC78u, 0x2731383Cu, 0x00BD9400u,
    0x4B8ED07Fu, 0x6C027C43u, 0x04978807u, 0x231B243Bu, 0x1C6BC015u, 0x3BE76C29u,
    0x5372986Du, 0x74FE3451u, 0x3FCD702Eu, 0x1841DC12u, 0x70D42856u, 0x5758846Au,
    0x5B26A063u, 0x7CAA0C5Fu, 0x143FF81Bu, 0x33B35427u, 0x78801058u, 0x5F0CBC64u,
    0x37994820u, 0x1015E41Cu, 0x4978807Cu, 0x6EF42C40u, 0x0661D804u, 0x21ED7438u,
    0x6ADE3047u, 0x4D529C7Bu, 0x25C7683Fu, 0x024BC403u, 0x0E35E00Au, 0x29B94C36u,
    0x412CB872u, 0x66A0144Eu, 0x2D935031u, 0x0A1FFC0Du, 0x628A0849u, 0x4506A475u,
    0x7A76405Bu, 0x5DFAEC67u, 0x356F1823u, 0x12E3B41Fu, 0x59D0F060u, 0x7E5C5C5Cu,
    0x16C9A818u, 0x31450424u, 0x3D3B202Du, 0x1AB78C11u, 0x72227855u, 0x55AED469u,
    0x1E9D9016u, 0x39113C2Au, 0x5184C86Eu, 0x76086452u,
};
inline uint32_t crcBucketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingPacked {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~TokenMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class ChannelMode : uint16_t {
    None = 0,
    Unique = 4,
    Locked = 2,
    Clean = 12,
    Acked = 8,
    Stalled = 5,
    OneShot = 6,
    Trigger = 7,
    Sequenced = 9,
    Closed = 18,
    Corrected = 10,
    Draining = 11,
    Ordered = 13,
    Sleeping = 14,
    Authoritative = 56,
    Dirty = 30,
    Duplicate = 16,
    Awake = 68,
    Ready = 19,
    Active = 20,
    Pending = 40,
    Sensor = 21,
    Kinematic = 22,
    Late = 23,
    Streaming = 24,
    Queued = 50,
    Shared = 52,
    Staged = 27,
    Open = 28
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::None: return "None";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Locked: return "Locked";
        case ChannelMode::Clean: return "Clean";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Ordered: return "Ordered";
        case ChannelMode::Sleeping: return "Sleeping";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Dirty: return "Dirty";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Ready: return "Ready";
        case ChannelMode::Active: return "Active";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Kinematic: return "Kinematic";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Streaming: return "Streaming";
        case ChannelMode::Queued: return "Queued";
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashSlotMixPacked(const void* data, size_t n, uint32_t seed = 0x5440E552u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB59065D3u; k = (k << 15) | (k >> 17); k *= 0xD7632565u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8814FCF6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB59065D3u; t = (t << 15) | (t >> 17); t *= 0xD7632565u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMixPacked(const void* data, size_t n, uint32_t seed = 0x73DE8B34u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFF8224B5u; k = (k << 12) | (k >> 20); k *= 0x33B21CC7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8F1732BFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFF8224B5u; t = (t << 12) | (t >> 20); t *= 0x33B21CC7u;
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
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

} // namespace ath::platform
