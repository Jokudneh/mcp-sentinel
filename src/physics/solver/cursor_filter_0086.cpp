// src/physics/solver/cursor_filter_0086.cpp
// ath engine 41.30-beta -- physics/solver
#include <vector>
#include <cmath>
#include <new>
#include <mutex>
#include <thread>
#include <atomic>
#include <cstdint>
#include "ath/core/bone_planner_0547.h"

namespace ath::physics {

static constexpr const char* kBuild_0086 = "41.30-beta";

// NodeVecMt: 3-component vector helpers.
struct NodeVecMt { float x, y, z; };
inline NodeVecMt operator+(NodeVecMt a, NodeVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecMt operator-(NodeVecMt a, NodeVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecMt operator*(NodeVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecMt a, NodeVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecMt cross(NodeVecMt a, NodeVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecMt a) { return std::sqrt(dot(a, a)); }
inline NodeVecMt normalize(NodeVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecMt{0, 0, 0}; }
inline NodeVecMt lerp(NodeVecMt a, NodeVecMt b, float t) { return a + (b - a) * t; }

enum class SpanKind : uint16_t {
    Clean = 0,
    Ordered = 2,
    Stalled = 3,
    None = 6,
    Draining = 4,
    Open = 20,
    Predicted = 7,
    Evicted = 8,
    Dirty = 9,
    Faded = 10,
    Shared = 40,
    Closed = 22,
    Queued = 12,
    Looping = 52,
    Active = 14,
    OneShot = 15,
    Sensor = 16,
    Duplicate = 17,
    Sequenced = 18,
    Lost = 19,
    Ducked = 21,
    Late = 23,
    Idle = 24,
    Awake = 25,
    Static = 96,
    Ready = 26,
    Culled = 27,
    Resident = 28,
    Interpolated = 112,
    Pending = 29,
    Sleeping = 120,
    Kinematic = 124,
    Locked = 64,
    Corrected = 33,
    Dynamic = 68,
    Visible = 35,
    Streaming = 72,
    Unique = 74,
    Retired = 152
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::Clean: return "Clean";
        case SpanKind::Ordered: return "Ordered";
        case SpanKind::Stalled: return "Stalled";
        case SpanKind::None: return "None";
        case SpanKind::Draining: return "Draining";
        case SpanKind::Open: return "Open";
        case SpanKind::Predicted: return "Predicted";
        case SpanKind::Evicted: return "Evicted";
        case SpanKind::Dirty: return "Dirty";
        case SpanKind::Faded: return "Faded";
        case SpanKind::Shared: return "Shared";
        case SpanKind::Closed: return "Closed";
        case SpanKind::Queued: return "Queued";
        case SpanKind::Looping: return "Looping";
        case SpanKind::Active: return "Active";
        case SpanKind::OneShot: return "OneShot";
        case SpanKind::Sensor: return "Sensor";
        case SpanKind::Duplicate: return "Duplicate";
        case SpanKind::Sequenced: return "Sequenced";
        case SpanKind::Lost: return "Lost";
        case SpanKind::Ducked: return "Ducked";
        case SpanKind::Late: return "Late";
        case SpanKind::Idle: return "Idle";
        case SpanKind::Awake: return "Awake";
        case SpanKind::Static: return "Static";
        case SpanKind::Ready: return "Ready";
        case SpanKind::Culled: return "Culled";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Interpolated: return "Interpolated";
        case SpanKind::Pending: return "Pending";
        case SpanKind::Sleeping: return "Sleeping";
        case SpanKind::Kinematic: return "Kinematic";
        case SpanKind::Locked: return "Locked";
        case SpanKind::Corrected: return "Corrected";
        case SpanKind::Dynamic: return "Dynamic";
        case SpanKind::Visible: return "Visible";
        case SpanKind::Streaming: return "Streaming";
        case SpanKind::Unique: return "Unique";
        case SpanKind::Retired: return "Retired";
    }
    return "?";
}

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// InputGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbInputGrid { float min[3]; float max[3]; uint32_t id; };
class InputGrid {
public:
    explicit InputGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGrid* b) {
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
    struct Item { uint64_t k; const AabbInputGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGrid& a, const AabbInputGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ShardGridStable: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbShardGridStable { float min[3]; float max[3]; uint32_t id; };
class ShardGridStable {
public:
    explicit ShardGridStable(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGridStable* b) {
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
    struct Item { uint64_t k; const AabbShardGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGridStable& a, const AabbShardGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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

// BoneVecPacked: 3-component vector helpers.
struct BoneVecPacked { float x, y, z; };
inline BoneVecPacked operator+(BoneVecPacked a, BoneVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecPacked operator-(BoneVecPacked a, BoneVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecPacked operator*(BoneVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecPacked a, BoneVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecPacked cross(BoneVecPacked a, BoneVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecPacked a) { return std::sqrt(dot(a, a)); }
inline BoneVecPacked normalize(BoneVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecPacked{0, 0, 0}; }
inline BoneVecPacked lerp(BoneVecPacked a, BoneVecPacked b, float t) { return a + (b - a) * t; }

// TileGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbTileGridLinear { float min[3]; float max[3]; uint32_t id; };
class TileGridLinear {
public:
    explicit TileGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGridLinear* b) {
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
    struct Item { uint64_t k; const AabbTileGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGridLinear& a, const AabbTileGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// SpanVecOrdered: 3-component vector helpers.
struct SpanVecOrdered { float x, y, z; };
inline SpanVecOrdered operator+(SpanVecOrdered a, SpanVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecOrdered operator-(SpanVecOrdered a, SpanVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecOrdered operator*(SpanVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecOrdered a, SpanVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecOrdered cross(SpanVecOrdered a, SpanVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SpanVecOrdered normalize(SpanVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecOrdered{0, 0, 0}; }
inline SpanVecOrdered lerp(SpanVecOrdered a, SpanVecOrdered b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0xE655298B.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0xEA6585E6u, 0x186158DBu, 0xF204DD3Du, 0x30C2B1B6u, 0xDAA73450u,
    0x28A3E96Du, 0xC2C66C8Bu, 0x6185636Cu, 0x8BE0E68Au, 0x79E43BB7u, 0x9381BE51u,
    0x5147D2DAu, 0xBB22573Cu, 0x49268A01u, 0xA3430FE7u, 0xC30AC6D8u, 0x296F433Eu,
    0xDB6B9E03u, 0x310E1BE5u, 0xF3C8776Eu, 0x19ADF288u, 0xEBA92FB5u, 0x01CCAA53u,
    0xA28FA5B4u, 0x48EA2052u, 0xBAEEFD6Fu, 0x508B7889u, 0x924D1402u, 0x782891E4u,
    0x8A2C4CD9u, 0x6049C93Fu, 0x4ABFDEA7u, 0xA0DA5B41u, 0x52DE867Cu, 0xB8BB039Au,
    0x7A7D6F11u, 0x9018EAF7u, 0x621C37CAu, 0x8879B22Cu, 0x2B3ABDCBu, 0xC15F382Du,
    0x335BE510u, 0xD93E60F6u, 0x1BF80C7Du, 0xF19D899Bu, 0x039954A6u, 0xE9FCD140u,
    0x89B5187Fu, 0x63D09D99u, 0x91D440A4u, 0x7BB1C542u, 0xB977A9C9u, 0x53122C2Fu,
    0xA116F112u, 0x4B7374F4u, 0xE8307B13u, 0x0255FEF5u, 0xF05123C8u, 0x1A34A62Eu,
    0xD8F2CAA5u, 0x32974F43u, 0xC093927Eu, 0x2AF61798u, 0x957FBD4Eu, 0x7F1A38A8u,
    0x8D1EE595u, 0x677B6073u, 0xA5BD0CF8u, 0x4FD8891Eu, 0xBDDC5423u, 0x57B9D1C5u,
    0xF4FADE22u, 0x1E9F5BC4u, 0xEC9B86F9u, 0x06FE031Fu, 0xC4386F94u, 0x2E5DEA72u,
    0xDC59374Fu, 0x363CB2A9u, 0x56757B96u, 0xBC10FE70u, 0x4E14234Du, 0xA471A6ABu,
    0x66B7CA20u, 0x8CD24FC6u, 0x7ED692FBu, 0x94B3171Du, 0x37F018FAu, 0xDD959D1Cu,
    0x2F914021u, 0xC5F4C5C7u, 0x0732A94Cu, 0xED572CAAu, 0x1F53F197u, 0xF5367471u,
    0xDFC063E9u, 0x35A5E60Fu, 0xC7A13B32u, 0x2DC4BED4u, 0xEF02D25Fu, 0x056757B9u,
    0xF7638A84u, 0x1D060F62u, 0xBE450085u, 0x54208563u, 0xA624585Eu, 0x4C41DDB8u,
    0x8E87B133u, 0x64E234D5u, 0x96E6E9E8u, 0x7C836C0Eu, 0x1CCAA531u, 0xF6AF20D7u,
    0x04ABFDEAu, 0xEECE780Cu, 0x2C081487u, 0xC66D9161u, 0x34694C5Cu, 0xDE0CC9BAu,
    0x7D4FC65Du, 0x972A43BBu, 0x652E9E86u, 0x8F4B1B60u, 0x4D8D77EBu, 0xA7E8F20Du,
    0x55EC2F30u, 0xBF89AAD6u, 0xE655298Bu, 0x0C30AC6Du, 0xFE347150u, 0x1451F4B6u,
    0xD697983Du, 0x3CF21DDBu, 0xCEF6C0E6u, 0x24934500u, 0x87D04AE7u, 0x6DB5CF01u,
    0x9FB1123Cu, 0x75D497DAu, 0xB712FB51u, 0x5D777EB7u, 0xAF73A38Au, 0x4516266Cu,
    0x255FEF53u, 0xCF3A6AB5u, 0x3D3EB788u, 0xD75B326Eu, 0x159D5EE5u, 0xFFF8DB03u,
    0x0DFC063Eu, 0xE79983D8u, 0x44DA8C3Fu, 0xAEBF09D9u, 0x5CBBD4E4u, 0xB6DE5102u,
    0x74183D89u, 0x9E7DB86Fu, 0x6C796552u, 0x861CE0B4u, 0xACEAF72Cu, 0x468F72CAu,
    0xB48BAFF7u, 0x5EEE2A11u, 0x9C28469Au, 0x764DC37Cu, 0x84491E41u, 0x6E2C9BA7u,
    0xCD6F9440u, 0x270A11A6u, 0xD50ECC9Bu, 0x3F6B497Du, 0xFDAD25F6u, 0x17C8A010u,
    0xE5CC7D2Du, 0x0FA9F8CBu, 0x6FE031F4u, 0x8585B412u, 0x7781692Fu, 0x9DE4ECC9u,
    0x5F228042u, 0xB54705A4u, 0x4743D899u, 0xAD265D7Fu, 0x0E655298u, 0xE400D77Eu,
    0x16040A43u, 0xFC618FA5u, 0x3EA7E32Eu, 0xD4C266C8u, 0x26C6BBF5u, 0xCCA33E13u,
    0x732A94C5u, 0x994F1123u, 0x6B4BCC1Eu, 0x812E49F8u, 0x43E82573u, 0xA98DA095u,
    0x5B897DA8u, 0xB1ECF84Eu, 0x12AFF7A9u, 0xF8CA724Fu, 0x0ACEAF72u, 0xE0AB2A94u,
    0x226D461Fu, 0xC808C3F9u, 0x3A0C1EC4u, 0xD0699B22u, 0xB020521Du, 0x5A45D7FBu,
    0xA8410AC6u, 0x42248F20u, 0x80E2E3ABu, 0x6A87664Du, 0x9883BB70u, 0x72E63E96u,
    0xD1A53171u, 0x3BC0B497u, 0xC9C469AAu, 0x23A1EC4Cu, 0xE16780C7u, 0x0B020521u,
    0xF906D81Cu, 0x13635DFAu, 0x39954A62u, 0xD3F0CF84u, 0x21F412B9u, 0xCB91975Fu,
    0x0957FBD4u, 0xE3327E32u, 0x1136A30Fu, 0xFB5326E9u, 0x5810290Eu, 0xB275ACE8u,
    0x407171D5u, 0xAA14F433u, 0x68D298B8u, 0x82B71D5Eu, 0x70B3C063u, 0x9AD64585u,
    0xFA9F8CBAu, 0x10FA095Cu, 0xE2FED461u, 0x089B5187u, 0xCA5D3D0Cu, 0x2038B8EAu,
    0xD23C65D7u, 0x3859E031u, 0x9B1AEFD6u, 0x717F6A30u, 0x837BB70Du, 0x691E32EBu,
    0xABD85E60u, 0x41BDDB86u, 0xB3B906BBu, 0x59DC835Du,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
