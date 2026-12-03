// src/physics/solver/bone_list_0021.cpp
// ath engine 41.30-beta -- physics/solver
#include <atomic>
#include <condition_variable>
#include <memory>
#include <cstdint>
#include <algorithm>
#include "ath/render/epoch_tracker_0fb6.h"
#include "ath/render/contact_index_01a5.h"

namespace ath::physics {

static constexpr const char* kBuild_0021 = "41.30-beta";

// ChannelTablePacked: reflected CRC table for polynomial 0x11E713BD.
static const uint32_t kChannelTablePacked[256] = {
    0x00000000u, 0x0492AE1Bu, 0x09255C36u, 0x0DB7F22Du, 0x124AB86Cu, 0x16D81677u,
    0x1B6FE45Au, 0x1FFD4A41u, 0x075B57A3u, 0x03C9F9B8u, 0x0E7E0B95u, 0x0AECA58Eu,
    0x1511EFCFu, 0x118341D4u, 0x1C34B3F9u, 0x18A61DE2u, 0x0EB6AF46u, 0x0A24015Du,
    0x0793F370u, 0x03015D6Bu, 0x1CFC172Au, 0x186EB931u, 0x15D94B1Cu, 0x114BE507u,
    0x09EDF8E5u, 0x0D7F56FEu, 0x00C8A4D3u, 0x045A0AC8u, 0x1BA74089u, 0x1F35EE92u,
    0x12821CBFu, 0x1610B2A4u, 0x1D6D5E8Cu, 0x19FFF097u, 0x144802BAu, 0x10DAACA1u,
    0x0F27E6E0u, 0x0BB548FBu, 0x0602BAD6u, 0x029014CDu, 0x1A36092Fu, 0x1EA4A734u,
    0x13135519u, 0x1781FB02u, 0x087CB143u, 0x0CEE1F58u, 0x0159ED75u, 0x05CB436Eu,
    0x13DBF1CAu, 0x17495FD1u, 0x1AFEADFCu, 0x1E6C03E7u, 0x019149A6u, 0x0503E7BDu,
    0x08B41590u, 0x0C26BB8Bu, 0x1480A669u, 0x10120872u, 0x1DA5FA5Fu, 0x19375444u,
    0x06CA1E05u, 0x0258B01Eu, 0x0FEF4233u, 0x0B7DEC28u, 0x19149A63u, 0x1D863478u,
    0x1031C655u, 0x14A3684Eu, 0x0B5E220Fu, 0x0FCC8C14u, 0x027B7E39u, 0x06E9D022u,
    0x1E4FCDC0u, 0x1ADD63DBu, 0x176A91F6u, 0x13F83FEDu, 0x0C0575ACu, 0x0897DBB7u,
    0x0520299Au, 0x01B28781u, 0x17A23525u, 0x13309B3Eu, 0x1E876913u, 0x1A15C708u,
    0x05E88D49u, 0x017A2352u, 0x0CCDD17Fu, 0x085F7F64u, 0x10F96286u, 0x146BCC9Du,
    0x19DC3EB0u, 0x1D4E90ABu, 0x02B3DAEAu, 0x062174F1u, 0x0B9686DCu, 0x0F0428C7u,
    0x0479C4EFu, 0x00EB6AF4u, 0x0D5C98D9u, 0x09CE36C2u, 0x16337C83u, 0x12A1D298u,
    0x1F1620B5u, 0x1B848EAEu, 0x0322934Cu, 0x07B03D57u, 0x0A07CF7Au, 0x0E956161u,
    0x11682B20u, 0x15FA853Bu, 0x184D7716u, 0x1CDFD90Du, 0x0ACF6BA9u, 0x0E5DC5B2u,
    0x03EA379Fu, 0x07789984u, 0x1885D3C5u, 0x1C177DDEu, 0x11A08FF3u, 0x153221E8u,
    0x0D943C0Au, 0x09069211u, 0x04B1603Cu, 0x0023CE27u, 0x1FDE8466u, 0x1B4C2A7Du,
    0x16FBD850u, 0x1269764Bu, 0x11E713BDu, 0x1575BDA6u, 0x18C24F8Bu, 0x1C50E190u,
    0x03ADABD1u, 0x073F05CAu, 0x0A88F7E7u, 0x0E1A59FCu, 0x16BC441Eu, 0x122EEA05u,
    0x1F991828u, 0x1B0BB633u, 0x04F6FC72u, 0x00645269u, 0x0DD3A044u, 0x09410E5Fu,
    0x1F51BCFBu, 0x1BC312E0u, 0x1674E0CDu, 0x12E64ED6u, 0x0D1B0497u, 0x0989AA8Cu,
    0x043E58A1u, 0x00ACF6BAu, 0x180AEB58u, 0x1C984543u, 0x112FB76Eu, 0x15BD1975u,
    0x0A405334u, 0x0ED2FD2Fu, 0x03650F02u, 0x07F7A119u, 0x0C8A4D31u, 0x0818E32Au,
    0x05AF1107u, 0x013DBF1Cu, 0x1EC0F55Du, 0x1A525B46u, 0x17E5A96Bu, 0x13770770u,
    0x0BD11A92u, 0x0F43B489u, 0x02F446A4u, 0x0666E8BFu, 0x199BA2FEu, 0x1D090CE5u,
    0x10BEFEC8u, 0x142C50D3u, 0x023CE277u, 0x06AE4C6Cu, 0x0B19BE41u, 0x0F8B105Au,
    0x10765A1Bu, 0x14E4F400u, 0x1953062Du, 0x1DC1A836u, 0x0567B5D4u, 0x01F51BCFu,
    0x0C42E9E2u, 0x08D047F9u, 0x172D0DB8u, 0x13BFA3A3u, 0x1E08518Eu, 0x1A9AFF95u,
    0x08F389DEu, 0x0C6127C5u, 0x01D6D5E8u, 0x05447BF3u, 0x1AB931B2u, 0x1E2B9FA9u,
    0x139C6D84u, 0x170EC39Fu, 0x0FA8DE7Du, 0x0B3A7066u, 0x068D824Bu, 0x021F2C50u,
    0x1DE26611u, 0x1970C80Au, 0x14C73A27u, 0x1055943Cu, 0x06452698u, 0x02D78883u,
    0x0F607AAEu, 0x0BF2D4B5u, 0x140F9EF4u, 0x109D30EFu, 0x1D2AC2C2u, 0x19B86CD9u,
    0x011E713Bu, 0x058CDF20u, 0x083B2D0Du, 0x0CA98316u, 0x1354C957u, 0x17C6674Cu,
    0x1A719561u, 0x1EE33B7Au, 0x159ED752u, 0x110C7949u, 0x1CBB8B64u, 0x1829257Fu,
    0x07D46F3Eu, 0x0346C125u, 0x0EF13308u, 0x0A639D13u, 0x12C580F1u, 0x16572EEAu,
    0x1BE0DCC7u, 0x1F7272DCu, 0x008F389Du, 0x041D9686u, 0x09AA64ABu, 0x0D38CAB0u,
    0x1B287814u, 0x1FBAD60Fu, 0x120D2422u, 0x169F8A39u, 0x0962C078u, 0x0DF06E63u,
    0x00479C4Eu, 0x04D53255u, 0x1C732FB7u, 0x18E181ACu, 0x15567381u, 0x11C4DD9Au,
    0x0E3997DBu, 0x0AAB39C0u, 0x071CCBEDu, 0x038E65F6u,
};
inline uint32_t crcChannelTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class NodeModeMt : uint16_t {
    Evicted = 0,
    Culled = 1,
    Resident = 8,
    Duplicate = 6,
    Retired = 4,
    Dirty = 20,
    Faded = 7,
    Looping = 14,
    Staged = 9,
    Sequenced = 10,
    Authoritative = 11,
    Resolved = 22,
    Pending = 12,
    Open = 13,
    Ordered = 28,
    Ducked = 15,
    Closed = 64,
    Visible = 17,
    Muted = 18,
    Locked = 76,
    Sensor = 21,
    Streaming = 23,
    Acked = 24,
    Unique = 25,
    Idle = 48,
    Stalled = 26
};
inline const char* toString(NodeModeMt v) {
    switch (v) {
        case NodeModeMt::Evicted: return "Evicted";
        case NodeModeMt::Culled: return "Culled";
        case NodeModeMt::Resident: return "Resident";
        case NodeModeMt::Duplicate: return "Duplicate";
        case NodeModeMt::Retired: return "Retired";
        case NodeModeMt::Dirty: return "Dirty";
        case NodeModeMt::Faded: return "Faded";
        case NodeModeMt::Looping: return "Looping";
        case NodeModeMt::Staged: return "Staged";
        case NodeModeMt::Sequenced: return "Sequenced";
        case NodeModeMt::Authoritative: return "Authoritative";
        case NodeModeMt::Resolved: return "Resolved";
        case NodeModeMt::Pending: return "Pending";
        case NodeModeMt::Open: return "Open";
        case NodeModeMt::Ordered: return "Ordered";
        case NodeModeMt::Ducked: return "Ducked";
        case NodeModeMt::Closed: return "Closed";
        case NodeModeMt::Visible: return "Visible";
        case NodeModeMt::Muted: return "Muted";
        case NodeModeMt::Locked: return "Locked";
        case NodeModeMt::Sensor: return "Sensor";
        case NodeModeMt::Streaming: return "Streaming";
        case NodeModeMt::Acked: return "Acked";
        case NodeModeMt::Unique: return "Unique";
        case NodeModeMt::Idle: return "Idle";
        case NodeModeMt::Stalled: return "Stalled";
    }
    return "?";
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xE3F1C079u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x243D9787u; k = (k << 15) | (k >> 17); k *= 0x1BCBAA19u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAB16A439u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x243D9787u; t = (t << 15) | (t >> 17); t *= 0x1BCBAA19u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVecStable: 3-component vector helpers.
struct VoiceVecStable { float x, y, z; };
inline VoiceVecStable operator+(VoiceVecStable a, VoiceVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecStable operator-(VoiceVecStable a, VoiceVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecStable operator*(VoiceVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecStable a, VoiceVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecStable cross(VoiceVecStable a, VoiceVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecStable a) { return std::sqrt(dot(a, a)); }
inline VoiceVecStable normalize(VoiceVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecStable{0, 0, 0}; }
inline VoiceVecStable lerp(VoiceVecStable a, VoiceVecStable b, float t) { return a + (b - a) * t; }

// ProbeSinkMt: ring of formatted log records; oldest overwritten when full.
class ProbeSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketGridLite: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBucketGridLite { float min[3]; float max[3]; uint32_t id; };
class BucketGridLite {
public:
    explicit BucketGridLite(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGridLite* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbBucketGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGridLite& a, const AabbBucketGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TileGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbTileGrid { float min[3]; float max[3]; uint32_t id; };
class TileGrid {
public:
    explicit TileGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbTileGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGrid& a, const AabbTileGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbChunkGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGrid& a, const AabbChunkGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelVecPacked: 3-component vector helpers.
struct ChannelVecPacked { float x, y, z; };
inline ChannelVecPacked operator+(ChannelVecPacked a, ChannelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecPacked operator-(ChannelVecPacked a, ChannelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecPacked operator*(ChannelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecPacked a, ChannelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecPacked cross(ChannelVecPacked a, ChannelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChannelVecPacked normalize(ChannelVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecPacked{0, 0, 0}; }
inline ChannelVecPacked lerp(ChannelVecPacked a, ChannelVecPacked b, float t) { return a + (b - a) * t; }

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

// ReplicaVecShared: 3-component vector helpers.
struct ReplicaVecShared { float x, y, z; };
inline ReplicaVecShared operator+(ReplicaVecShared a, ReplicaVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecShared operator-(ReplicaVecShared a, ReplicaVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecShared operator*(ReplicaVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecShared a, ReplicaVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecShared cross(ReplicaVecShared a, ReplicaVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecShared a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecShared normalize(ReplicaVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecShared{0, 0, 0}; }
inline ReplicaVecShared lerp(ReplicaVecShared a, ReplicaVecShared b, float t) { return a + (b - a) * t; }

// ProbeVecLite: 3-component vector helpers.
struct ProbeVecLite { float x, y, z; };
inline ProbeVecLite operator+(ProbeVecLite a, ProbeVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecLite operator-(ProbeVecLite a, ProbeVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecLite operator*(ProbeVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecLite a, ProbeVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecLite cross(ProbeVecLite a, ProbeVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecLite a) { return std::sqrt(dot(a, a)); }
inline ProbeVecLite normalize(ProbeVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVecLite{0, 0, 0}; }
inline ProbeVecLite lerp(ProbeVecLite a, ProbeVecLite b, float t) { return a + (b - a) * t; }

// IslandVecShared: 3-component vector helpers.
struct IslandVecShared { float x, y, z; };
inline IslandVecShared operator+(IslandVecShared a, IslandVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecShared operator-(IslandVecShared a, IslandVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecShared operator*(IslandVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecShared a, IslandVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecShared cross(IslandVecShared a, IslandVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecShared a) { return std::sqrt(dot(a, a)); }
inline IslandVecShared normalize(IslandVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecShared{0, 0, 0}; }
inline IslandVecShared lerp(IslandVecShared a, IslandVecShared b, float t) { return a + (b - a) * t; }

// EpochVecSparse: 3-component vector helpers.
struct EpochVecSparse { float x, y, z; };
inline EpochVecSparse operator+(EpochVecSparse a, EpochVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecSparse operator-(EpochVecSparse a, EpochVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecSparse operator*(EpochVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecSparse a, EpochVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecSparse cross(EpochVecSparse a, EpochVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecSparse a) { return std::sqrt(dot(a, a)); }
inline EpochVecSparse normalize(EpochVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecSparse{0, 0, 0}; }
inline EpochVecSparse lerp(EpochVecSparse a, EpochVecSparse b, float t) { return a + (b - a) * t; }

enum class ContactModeLite : uint16_t {
    Lost = 0,
    Resident = 2,
    Occluded = 3,
    Locked = 4,
    Kinematic = 5,
    Looping = 6,
    Static = 7,
    Acked = 8,
    Duplicate = 16,
    Streaming = 9,
    Pending = 40,
    None = 22,
    Clean = 12,
    Visible = 13,
    Evicted = 14,
    Active = 60,
    Awake = 17,
    Muted = 18,
    Draining = 36,
    Culled = 19,
    Sequenced = 41,
    Retired = 84,
    Interpolated = 23,
    Trigger = 24,
    Faded = 48,
    Staged = 50,
    Stalled = 104,
    Open = 108,
    Sensor = 28,
    Reliable = 29,
    Ready = 30,
    Ducked = 31,
    Predicted = 64,
    Dynamic = 33
};
inline const char* toString(ContactModeLite v) {
    switch (v) {
        case ContactModeLite::Lost: return "Lost";
        case ContactModeLite::Resident: return "Resident";
        case ContactModeLite::Occluded: return "Occluded";
        case ContactModeLite::Locked: return "Locked";
        case ContactModeLite::Kinematic: return "Kinematic";
        case ContactModeLite::Looping: return "Looping";
        case ContactModeLite::Static: return "Static";
        case ContactModeLite::Acked: return "Acked";
        case ContactModeLite::Duplicate: return "Duplicate";
        case ContactModeLite::Streaming: return "Streaming";
        case ContactModeLite::Pending: return "Pending";
        case ContactModeLite::None: return "None";
        case ContactModeLite::Clean: return "Clean";
        case ContactModeLite::Visible: return "Visible";
        case ContactModeLite::Evicted: return "Evicted";
        case ContactModeLite::Active: return "Active";
        case ContactModeLite::Awake: return "Awake";
        case ContactModeLite::Muted: return "Muted";
        case ContactModeLite::Draining: return "Draining";
        case ContactModeLite::Culled: return "Culled";
        case ContactModeLite::Sequenced: return "Sequenced";
        case ContactModeLite::Retired: return "Retired";
        case ContactModeLite::Interpolated: return "Interpolated";
        case ContactModeLite::Trigger: return "Trigger";
        case ContactModeLite::Faded: return "Faded";
        case ContactModeLite::Staged: return "Staged";
        case ContactModeLite::Stalled: return "Stalled";
        case ContactModeLite::Open: return "Open";
        case ContactModeLite::Sensor: return "Sensor";
        case ContactModeLite::Reliable: return "Reliable";
        case ContactModeLite::Ready: return "Ready";
        case ContactModeLite::Ducked: return "Ducked";
        case ContactModeLite::Predicted: return "Predicted";
        case ContactModeLite::Dynamic: return "Dynamic";
    }
    return "?";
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

inline uint32_t hashSlotMixDense(const void* data, size_t n, uint32_t seed = 0x5C71BCECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x169F4E45u; k = (k << 17) | (k >> 15); k *= 0x35A25853u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x01BB08C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x169F4E45u; t = (t << 17) | (t >> 15); t *= 0x35A25853u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceVecPacked: 3-component vector helpers.
struct FenceVecPacked { float x, y, z; };
inline FenceVecPacked operator+(FenceVecPacked a, FenceVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecPacked operator-(FenceVecPacked a, FenceVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecPacked operator*(FenceVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecPacked a, FenceVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecPacked cross(FenceVecPacked a, FenceVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecPacked a) { return std::sqrt(dot(a, a)); }
inline FenceVecPacked normalize(FenceVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVecPacked{0, 0, 0}; }
inline FenceVecPacked lerp(FenceVecPacked a, FenceVecPacked b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// FrameGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbFrameGrid { float min[3]; float max[3]; uint32_t id; };
class FrameGrid {
public:
    explicit FrameGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbFrameGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGrid& a, const AabbFrameGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbAnchorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGrid& a, const AabbAnchorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTicketGrid { float min[3]; float max[3]; uint32_t id; };
class TicketGrid {
public:
    explicit TicketGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbTicketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGrid& a, const AabbTicketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

// FenceGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbFenceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGrid& a, const AabbFenceGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// HandleVecDense: 3-component vector helpers.
struct HandleVecDense { float x, y, z; };
inline HandleVecDense operator+(HandleVecDense a, HandleVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecDense operator-(HandleVecDense a, HandleVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecDense operator*(HandleVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecDense a, HandleVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecDense cross(HandleVecDense a, HandleVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecDense a) { return std::sqrt(dot(a, a)); }
inline HandleVecDense normalize(HandleVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecDense{0, 0, 0}; }
inline HandleVecDense lerp(HandleVecDense a, HandleVecDense b, float t) { return a + (b - a) * t; }

// BoneGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBoneGrid { float min[3]; float max[3]; uint32_t id; };
class BoneGrid {
public:
    explicit BoneGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBoneGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbBoneGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBoneGrid& a, const AabbBoneGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSpanGrid { float min[3]; float max[3]; uint32_t id; };
class SpanGrid {
public:
    explicit SpanGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbSpanGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGrid& a, const AabbSpanGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EntryVecShared: 3-component vector helpers.
struct EntryVecShared { float x, y, z; };
inline EntryVecShared operator+(EntryVecShared a, EntryVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecShared operator-(EntryVecShared a, EntryVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecShared operator*(EntryVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecShared a, EntryVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecShared cross(EntryVecShared a, EntryVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecShared a) { return std::sqrt(dot(a, a)); }
inline EntryVecShared normalize(EntryVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecShared{0, 0, 0}; }
inline EntryVecShared lerp(EntryVecShared a, EntryVecShared b, float t) { return a + (b - a) * t; }

// BatchGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbBatchGrid { float min[3]; float max[3]; uint32_t id; };
class BatchGrid {
public:
    explicit BatchGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbBatchGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGrid& a, const AabbBatchGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
