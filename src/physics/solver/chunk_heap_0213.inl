// src/physics/solver/chunk_heap_0213.inl
// ath engine 41.30-beta -- physics/solver
#include <mutex>
#include <cstddef>
#include <array>
#include <thread>
#include <cstring>
#include <cstdlib>
#include "ath/render/region_pool_0df9.h"
#include "ath/ui/ticket_arena_0eee.h"

namespace ath::physics {

static constexpr const char* kBuild_0213 = "41.30-beta";

// BoneVecMt: 3-component vector helpers.
struct BoneVecMt { float x, y, z; };
inline BoneVecMt operator+(BoneVecMt a, BoneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecMt operator-(BoneVecMt a, BoneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecMt operator*(BoneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecMt a, BoneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecMt cross(BoneVecMt a, BoneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecMt a) { return std::sqrt(dot(a, a)); }
inline BoneVecMt normalize(BoneVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecMt{0, 0, 0}; }
inline BoneVecMt lerp(BoneVecMt a, BoneVecMt b, float t) { return a + (b - a) * t; }

// LayerVecDense: 3-component vector helpers.
struct LayerVecDense { float x, y, z; };
inline LayerVecDense operator+(LayerVecDense a, LayerVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecDense operator-(LayerVecDense a, LayerVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecDense operator*(LayerVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecDense a, LayerVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecDense cross(LayerVecDense a, LayerVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecDense a) { return std::sqrt(dot(a, a)); }
inline LayerVecDense normalize(LayerVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVecDense{0, 0, 0}; }
inline LayerVecDense lerp(LayerVecDense a, LayerVecDense b, float t) { return a + (b - a) * t; }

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

// EntryTable: reflected CRC table for polynomial 0xA8EEA661.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x331D85D4u, 0x663B0BA8u, 0x55268E7Cu, 0xCC761750u, 0xFF6B9284u,
    0xAA4D1CF8u, 0x9950992Cu, 0xC9316263u, 0xFA2CE7B7u, 0xAF0A69CBu, 0x9C17EC1Fu,
    0x05477533u, 0x365AF0E7u, 0x637C7E9Bu, 0x5061FB4Fu, 0xC3BF8805u, 0xF0A20DD1u,
    0xA58483ADu, 0x96990679u, 0x0FC99F55u, 0x3CD41A81u, 0x69F294FDu, 0x5AEF1129u,
    0x0A8EEA66u, 0x39936FB2u, 0x6CB5E1CEu, 0x5FA8641Au, 0xC6F8FD36u, 0xF5E578E2u,
    0xA0C3F69Eu, 0x93DE734Au, 0xD6A25CC9u, 0xE5BFD91Du, 0xB0995761u, 0x8384D2B5u,
    0x1AD44B99u, 0x29C9CE4Du, 0x7CEF4031u, 0x4FF2C5E5u, 0x1F933EAAu, 0x2C8EBB7Eu,
    0x79A83502u, 0x4AB5B0D6u, 0xD3E529FAu, 0xE0F8AC2Eu, 0xB5DE2252u, 0x86C3A786u,
    0x151DD4CCu, 0x26005118u, 0x7326DF64u, 0x403B5AB0u, 0xD96BC39Cu, 0xEA764648u,
    0xBF50C834u, 0x8C4D4DE0u, 0xDC2CB6AFu, 0xEF31337Bu, 0xBA17BD07u, 0x890A38D3u,
    0x105AA1FFu, 0x2347242Bu, 0x7661AA57u, 0x457C2F83u, 0xFC99F551u, 0xCF847085u,
    0x9AA2FEF9u, 0xA9BF7B2Du, 0x30EFE201u, 0x03F267D5u, 0x56D4E9A9u, 0x65C96C7Du,
    0x35A89732u, 0x06B512E6u, 0x53939C9Au, 0x608E194Eu, 0xF9DE8062u, 0xCAC305B6u,
    0x9FE58BCAu, 0xACF80E1Eu, 0x3F267D54u, 0x0C3BF880u, 0x591D76FCu, 0x6A00F328u,
    0xF3506A04u, 0xC04DEFD0u, 0x956B61ACu, 0xA676E478u, 0xF6171F37u, 0xC50A9AE3u,
    0x902C149Fu, 0xA331914Bu, 0x3A610867u, 0x097C8DB3u, 0x5C5A03CFu, 0x6F47861Bu,
    0x2A3BA998u, 0x19262C4Cu, 0x4C00A230u, 0x7F1D27E4u, 0xE64DBEC8u, 0xD5503B1Cu,
    0x8076B560u, 0xB36B30B4u, 0xE30ACBFBu, 0xD0174E2Fu, 0x8531C053u, 0xB62C4587u,
    0x2F7CDCABu, 0x1C61597Fu, 0x4947D703u, 0x7A5A52D7u, 0xE984219Du, 0xDA99A449u,
    0x8FBF2A35u, 0xBCA2AFE1u, 0x25F236CDu, 0x16EFB319u, 0x43C93D65u, 0x70D4B8B1u,
    0x20B543FEu, 0x13A8C62Au, 0x468E4856u, 0x7593CD82u, 0xECC354AEu, 0xDFDED17Au,
    0x8AF85F06u, 0xB9E5DAD2u, 0xA8EEA661u, 0x9BF323B5u, 0xCED5ADC9u, 0xFDC8281Du,
    0x6498B131u, 0x578534E5u, 0x02A3BA99u, 0x31BE3F4Du, 0x61DFC402u, 0x52C241D6u,
    0x07E4CFAAu, 0x34F94A7Eu, 0xADA9D352u, 0x9EB45686u, 0xCB92D8FAu, 0xF88F5D2Eu,
    0x6B512E64u, 0x584CABB0u, 0x0D6A25CCu, 0x3E77A018u, 0xA7273934u, 0x943ABCE0u,
    0xC11C329Cu, 0xF201B748u, 0xA2604C07u, 0x917DC9D3u, 0xC45B47AFu, 0xF746C27Bu,
    0x6E165B57u, 0x5D0BDE83u, 0x082D50FFu, 0x3B30D52Bu, 0x7E4CFAA8u, 0x4D517F7Cu,
    0x1877F100u, 0x2B6A74D4u, 0xB23AEDF8u, 0x8127682Cu, 0xD401E650u, 0xE71C6384u,
    0xB77D98CBu, 0x84601D1Fu, 0xD1469363u, 0xE25B16B7u, 0x7B0B8F9Bu, 0x48160A4Fu,
    0x1D308433u, 0x2E2D01E7u, 0xBDF372ADu, 0x8EEEF779u, 0xDBC87905u, 0xE8D5FCD1u,
    0x718565FDu, 0x4298E029u, 0x17BE6E55u, 0x24A3EB81u, 0x74C210CEu, 0x47DF951Au,
    0x12F91B66u, 0x21E49EB2u, 0xB8B4079Eu, 0x8BA9824Au, 0xDE8F0C36u, 0xED9289E2u,
    0x54775330u, 0x676AD6E4u, 0x324C5898u, 0x0151DD4Cu, 0x98014460u, 0xAB1CC1B4u,
    0xFE3A4FC8u, 0xCD27CA1Cu, 0x9D463153u, 0xAE5BB487u, 0xFB7D3AFBu, 0xC860BF2Fu,
    0x51302603u, 0x622DA3D7u, 0x370B2DABu, 0x0416A87Fu, 0x97C8DB35u, 0xA4D55EE1u,
    0xF1F3D09Du, 0xC2EE5549u, 0x5BBECC65u, 0x68A349B1u, 0x3D85C7CDu, 0x0E984219u,
    0x5EF9B956u, 0x6DE43C82u, 0x38C2B2FEu, 0x0BDF372Au, 0x928FAE06u, 0xA1922BD2u,
    0xF4B4A5AEu, 0xC7A9207Au, 0x82D50FF9u, 0xB1C88A2Du, 0xE4EE0451u, 0xD7F38185u,
    0x4EA318A9u, 0x7DBE9D7Du, 0x28981301u, 0x1B8596D5u, 0x4BE46D9Au, 0x78F9E84Eu,
    0x2DDF6632u, 0x1EC2E3E6u, 0x87927ACAu, 0xB48FFF1Eu, 0xE1A97162u, 0xD2B4F4B6u,
    0x416A87FCu, 0x72770228u, 0x27518C54u, 0x144C0980u, 0x8D1C90ACu, 0xBE011578u,
    0xEB279B04u, 0xD83A1ED0u, 0x885BE59Fu, 0xBB46604Bu, 0xEE60EE37u, 0xDD7D6BE3u,
    0x442DF2CFu, 0x7730771Bu, 0x2216F967u, 0x110B7CB3u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xBBBE0470u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE6DA4A53u; k = (k << 11) | (k >> 21); k *= 0x231993C3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE7D5860Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE6DA4A53u; t = (t << 11) | (t >> 21); t *= 0x231993C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChannelGrid { float min[3]; float max[3]; uint32_t id; };
class ChannelGrid {
public:
    explicit ChannelGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChannelGrid* b) {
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
    struct Item { uint64_t k; const AabbChannelGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChannelGrid& a, const AabbChannelGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbEpochGrid { float min[3]; float max[3]; uint32_t id; };
class EpochGrid {
public:
    explicit EpochGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGrid* b) {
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
    struct Item { uint64_t k; const AabbEpochGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGrid& a, const AabbEpochGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

enum class TokenStateLocal : uint16_t {
    None = 0,
    Draining = 4,
    Sequenced = 5,
    Faded = 12,
    Sleeping = 6,
    Ready = 20,
    Lost = 7,
    Stalled = 14,
    Looping = 8,
    Streaming = 36,
    Corrected = 40,
    Sensor = 44,
    Unique = 24,
    Idle = 13,
    Queued = 28,
    Staged = 30,
    Visible = 16,
    Ordered = 17,
    Retired = 18,
    OneShot = 76
};
inline const char* toString(TokenStateLocal v) {
    switch (v) {
        case TokenStateLocal::None: return "None";
        case TokenStateLocal::Draining: return "Draining";
        case TokenStateLocal::Sequenced: return "Sequenced";
        case TokenStateLocal::Faded: return "Faded";
        case TokenStateLocal::Sleeping: return "Sleeping";
        case TokenStateLocal::Ready: return "Ready";
        case TokenStateLocal::Lost: return "Lost";
        case TokenStateLocal::Stalled: return "Stalled";
        case TokenStateLocal::Looping: return "Looping";
        case TokenStateLocal::Streaming: return "Streaming";
        case TokenStateLocal::Corrected: return "Corrected";
        case TokenStateLocal::Sensor: return "Sensor";
        case TokenStateLocal::Unique: return "Unique";
        case TokenStateLocal::Idle: return "Idle";
        case TokenStateLocal::Queued: return "Queued";
        case TokenStateLocal::Staged: return "Staged";
        case TokenStateLocal::Visible: return "Visible";
        case TokenStateLocal::Ordered: return "Ordered";
        case TokenStateLocal::Retired: return "Retired";
        case TokenStateLocal::OneShot: return "OneShot";
    }
    return "?";
}

} // namespace ath::physics
