// src/physics/broadphase/replica_tree_04a7.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <condition_variable>
#include <utility>
#include <mutex>
#include <algorithm>
#include <array>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_04a7 = "41.30-beta";

enum class CellKindMt : uint16_t {
    Unique = 0,
    Visible = 4,
    Resident = 2,
    Dirty = 6,
    Acked = 16,
    Corrected = 20,
    Authoritative = 7,
    Ducked = 28,
    Interpolated = 8,
    Resolved = 9,
    Kinematic = 10,
    Muted = 22,
    Awake = 12,
    Evicted = 52,
    Dynamic = 14,
    Pending = 15,
    Ready = 17,
    None = 34,
    Queued = 18,
    Static = 19,
    Culled = 80,
    Sequenced = 84,
    Locked = 44,
    Lost = 23,
    Clean = 24,
    Streaming = 50,
    Retired = 104,
    Draining = 27,
    Duplicate = 112,
    Late = 29,
    Faded = 120,
    Sleeping = 62,
    Occluded = 64,
    Stalled = 132,
    Shared = 35,
    Closed = 140,
    Active = 36,
    Trigger = 74,
    Reliable = 152,
    Looping = 78
};
inline const char* toString(CellKindMt v) {
    switch (v) {
        case CellKindMt::Unique: return "Unique";
        case CellKindMt::Visible: return "Visible";
        case CellKindMt::Resident: return "Resident";
        case CellKindMt::Dirty: return "Dirty";
        case CellKindMt::Acked: return "Acked";
        case CellKindMt::Corrected: return "Corrected";
        case CellKindMt::Authoritative: return "Authoritative";
        case CellKindMt::Ducked: return "Ducked";
        case CellKindMt::Interpolated: return "Interpolated";
        case CellKindMt::Resolved: return "Resolved";
        case CellKindMt::Kinematic: return "Kinematic";
        case CellKindMt::Muted: return "Muted";
        case CellKindMt::Awake: return "Awake";
        case CellKindMt::Evicted: return "Evicted";
        case CellKindMt::Dynamic: return "Dynamic";
        case CellKindMt::Pending: return "Pending";
        case CellKindMt::Ready: return "Ready";
        case CellKindMt::None: return "None";
        case CellKindMt::Queued: return "Queued";
        case CellKindMt::Static: return "Static";
        case CellKindMt::Culled: return "Culled";
        case CellKindMt::Sequenced: return "Sequenced";
        case CellKindMt::Locked: return "Locked";
        case CellKindMt::Lost: return "Lost";
        case CellKindMt::Clean: return "Clean";
        case CellKindMt::Streaming: return "Streaming";
        case CellKindMt::Retired: return "Retired";
        case CellKindMt::Draining: return "Draining";
        case CellKindMt::Duplicate: return "Duplicate";
        case CellKindMt::Late: return "Late";
        case CellKindMt::Faded: return "Faded";
        case CellKindMt::Sleeping: return "Sleeping";
        case CellKindMt::Occluded: return "Occluded";
        case CellKindMt::Stalled: return "Stalled";
        case CellKindMt::Shared: return "Shared";
        case CellKindMt::Closed: return "Closed";
        case CellKindMt::Active: return "Active";
        case CellKindMt::Trigger: return "Trigger";
        case CellKindMt::Reliable: return "Reliable";
        case CellKindMt::Looping: return "Looping";
    }
    return "?";
}

// TokenVecLite: 3-component vector helpers.
struct TokenVecLite { float x, y, z; };
inline TokenVecLite operator+(TokenVecLite a, TokenVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLite operator-(TokenVecLite a, TokenVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLite operator*(TokenVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLite a, TokenVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLite cross(TokenVecLite a, TokenVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLite a) { return std::sqrt(dot(a, a)); }
inline TokenVecLite normalize(TokenVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVecLite{0, 0, 0}; }
inline TokenVecLite lerp(TokenVecLite a, TokenVecLite b, float t) { return a + (b - a) * t; }

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// BucketTable: reflected CRC table for polynomial 0xCC799283.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0xBDA4E5D5u, 0xE3BAEEADu, 0x5E1E0B78u, 0x5F86F85Du, 0xE2221D88u,
    0xBC3C16F0u, 0x0198F325u, 0xBF0DF0BAu, 0x02A9156Fu, 0x5CB71E17u, 0xE113FBC2u,
    0xE08B08E7u, 0x5D2FED32u, 0x0331E64Au, 0xBE95039Fu, 0xE6E8C473u, 0x5B4C21A6u,
    0x05522ADEu, 0xB8F6CF0Bu, 0xB96E3C2Eu, 0x04CAD9FBu, 0x5AD4D283u, 0xE7703756u,
    0x59E534C9u, 0xE441D11Cu, 0xBA5FDA64u, 0x07FB3FB1u, 0x0663CC94u, 0xBBC72941u,
    0xE5D92239u, 0x587DC7ECu, 0x5522ADE1u, 0xE8864834u, 0xB698434Cu, 0x0B3CA699u,
    0x0AA455BCu, 0xB700B069u, 0xE91EBB11u, 0x54BA5EC4u, 0xEA2F5D5Bu, 0x578BB88Eu,
    0x0995B3F6u, 0xB4315623u, 0xB5A9A506u, 0x080D40D3u, 0x56134BABu, 0xEBB7AE7Eu,
    0xB3CA6992u, 0x0E6E8C47u, 0x5070873Fu, 0xEDD462EAu, 0xEC4C91CFu, 0x51E8741Au,
    0x0FF67F62u, 0xB2529AB7u, 0x0CC79928u, 0xB1637CFDu, 0xEF7D7785u, 0x52D99250u,
    0x53416175u, 0xEEE584A0u, 0xB0FB8FD8u, 0x0D5F6A0Du, 0xAA455BC2u, 0x17E1BE17u,
    0x49FFB56Fu, 0xF45B50BAu, 0xF5C3A39Fu, 0x4867464Au, 0x16794D32u, 0xABDDA8E7u,
    0x1548AB78u, 0xA8EC4EADu, 0xF6F245D5u, 0x4B56A000u, 0x4ACE5325u, 0xF76AB6F0u,
    0xA974BD88u, 0x14D0585Du, 0x4CAD9FB1u, 0xF1097A64u, 0xAF17711Cu, 0x12B394C9u,
    0x132B67ECu, 0xAE8F8239u, 0xF0918941u, 0x4D356C94u, 0xF3A06F0Bu, 0x4E048ADEu,
    0x101A81A6u, 0xADBE6473u, 0xAC269756u, 0x11827283u, 0x4F9C79FBu, 0xF2389C2Eu,
    0xFF67F623u, 0x42C313F6u, 0x1CDD188Eu, 0xA179FD5Bu, 0xA0E10E7Eu, 0x1D45EBABu,
    0x435BE0D3u, 0xFEFF0506u, 0x406A0699u, 0xFDCEE34Cu, 0xA3D0E834u, 0x1E740DE1u,
    0x1FECFEC4u, 0xA2481B11u, 0xFC561069u, 0x41F2F5BCu, 0x198F3250u, 0xA42BD785u,
    0xFA35DCFDu, 0x47913928u, 0x4609CA0Du, 0xFBAD2FD8u, 0xA5B324A0u, 0x1817C175u,
    0xA682C2EAu, 0x1B26273Fu, 0x45382C47u, 0xF89CC992u, 0xF9043AB7u, 0x44A0DF62u,
    0x1ABED41Au, 0xA71A31CFu, 0xCC799283u, 0x71DD7756u, 0x2FC37C2Eu, 0x926799FBu,
    0x93FF6ADEu, 0x2E5B8F0Bu, 0x70458473u, 0xCDE161A6u, 0x73746239u, 0xCED087ECu,
    0x90CE8C94u, 0x2D6A6941u, 0x2CF29A64u, 0x91567FB1u, 0xCF4874C9u, 0x72EC911Cu,
    0x2A9156F0u, 0x9735B325u, 0xC92BB85Du, 0x748F5D88u, 0x7517AEADu, 0xC8B34B78u,
    0x96AD4000u, 0x2B09A5D5u, 0x959CA64Au, 0x2838439Fu, 0x762648E7u, 0xCB82AD32u,
    0xCA1A5E17u, 0x77BEBBC2u, 0x29A0B0BAu, 0x9404556Fu, 0x995B3F62u, 0x24FFDAB7u,
    0x7AE1D1CFu, 0xC745341Au, 0xC6DDC73Fu, 0x7B7922EAu, 0x25672992u, 0x98C3CC47u,
    0x2656CFD8u, 0x9BF22A0Du, 0xC5EC2175u, 0x7848C4A0u, 0x79D03785u, 0xC474D250u,
    0x9A6AD928u, 0x27CE3CFDu, 0x7FB3FB11u, 0xC2171EC4u, 0x9C0915BCu, 0x21ADF069u,
    0x2035034Cu, 0x9D91E699u, 0xC38FEDE1u, 0x7E2B0834u, 0xC0BE0BABu, 0x7D1AEE7Eu,
    0x2304E506u, 0x9EA000D3u, 0x9F38F3F6u, 0x229C1623u, 0x7C821D5Bu, 0xC126F88Eu,
    0x663CC941u, 0xDB982C94u, 0x858627ECu, 0x3822C239u, 0x39BA311Cu, 0x841ED4C9u,
    0xDA00DFB1u, 0x67A43A64u, 0xD93139FBu, 0x6495DC2Eu, 0x3A8BD756u, 0x872F3283u,
    0x86B7C1A6u, 0x3B132473u, 0x650D2F0Bu, 0xD8A9CADEu, 0x80D40D32u, 0x3D70E8E7u,
    0x636EE39Fu, 0xDECA064Au, 0xDF52F56Fu, 0x62F610BAu, 0x3CE81BC2u, 0x814CFE17u,
    0x3FD9FD88u, 0x827D185Du, 0xDC631325u, 0x61C7F6F0u, 0x605F05D5u, 0xDDFBE000u,
    0x83E5EB78u, 0x3E410EADu, 0x331E64A0u, 0x8EBA8175u, 0xD0A48A0Du, 0x6D006FD8u,
    0x6C989CFDu, 0xD13C7928u, 0x8F227250u, 0x32869785u, 0x8C13941Au, 0x31B771CFu,
    0x6FA97AB7u, 0xD20D9F62u, 0xD3956C47u, 0x6E318992u, 0x302F82EAu, 0x8D8B673Fu,
    0xD5F6A0D3u, 0x68524506u, 0x364C4E7Eu, 0x8BE8ABABu, 0x8A70588Eu, 0x37D4BD5Bu,
    0x69CAB623u, 0xD46E53F6u, 0x6AFB5069u, 0xD75FB5BCu, 0x8941BEC4u, 0x34E55B11u,
    0x357DA834u, 0x88D94DE1u, 0xD6C74699u, 0x6B63A34Cu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

// BoneVecStable: 3-component vector helpers.
struct BoneVecStable { float x, y, z; };
inline BoneVecStable operator+(BoneVecStable a, BoneVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecStable operator-(BoneVecStable a, BoneVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecStable operator*(BoneVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecStable a, BoneVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecStable cross(BoneVecStable a, BoneVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecStable a) { return std::sqrt(dot(a, a)); }
inline BoneVecStable normalize(BoneVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecStable{0, 0, 0}; }
inline BoneVecStable lerp(BoneVecStable a, BoneVecStable b, float t) { return a + (b - a) * t; }

// CursorGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbCursorGrid { float min[3]; float max[3]; uint32_t id; };
class CursorGrid {
public:
    explicit CursorGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGrid* b) {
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
    struct Item { uint64_t k; const AabbCursorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGrid& a, const AabbCursorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionGridLite: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbRegionGridLite { float min[3]; float max[3]; uint32_t id; };
class RegionGridLite {
public:
    explicit RegionGridLite(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGridLite* b) {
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
    struct Item { uint64_t k; const AabbRegionGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGridLite& a, const AabbRegionGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// ChunkGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// HandleTable: reflected CRC table for polynomial 0x8A1F9B6D.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x076CBD80u, 0x0ED97B00u, 0x09B5C680u, 0x1DB2F600u, 0x1ADE4B80u,
    0x136B8D00u, 0x14073080u, 0x3B65EC00u, 0x3C095180u, 0x35BC9700u, 0x32D02A80u,
    0x26D71A00u, 0x21BBA780u, 0x280E6100u, 0x2F62DC80u, 0x76CBD800u, 0x71A76580u,
    0x7812A300u, 0x7F7E1E80u, 0x6B792E00u, 0x6C159380u, 0x65A05500u, 0x62CCE880u,
    0x4DAE3400u, 0x4AC28980u, 0x43774F00u, 0x441BF280u, 0x501CC200u, 0x57707F80u,
    0x5EC5B900u, 0x59A90480u, 0xED97B000u, 0xEAFB0D80u, 0xE34ECB00u, 0xE4227680u,
    0xF0254600u, 0xF749FB80u, 0xFEFC3D00u, 0xF9908080u, 0xD6F25C00u, 0xD19EE180u,
    0xD82B2700u, 0xDF479A80u, 0xCB40AA00u, 0xCC2C1780u, 0xC599D100u, 0xC2F56C80u,
    0x9B5C6800u, 0x9C30D580u, 0x95851300u, 0x92E9AE80u, 0x86EE9E00u, 0x81822380u,
    0x8837E500u, 0x8F5B5880u, 0xA0398400u, 0xA7553980u, 0xAEE0FF00u, 0xA98C4280u,
    0xBD8B7200u, 0xBAE7CF80u, 0xB3520900u, 0xB43EB480u, 0xCF1056DBu, 0xC87CEB5Bu,
    0xC1C92DDBu, 0xC6A5905Bu, 0xD2A2A0DBu, 0xD5CE1D5Bu, 0xDC7BDBDBu, 0xDB17665Bu,
    0xF475BADBu, 0xF319075Bu, 0xFAACC1DBu, 0xFDC07C5Bu, 0xE9C74CDBu, 0xEEABF15Bu,
    0xE71E37DBu, 0xE0728A5Bu, 0xB9DB8EDBu, 0xBEB7335Bu, 0xB702F5DBu, 0xB06E485Bu,
    0xA46978DBu, 0xA305C55Bu, 0xAAB003DBu, 0xADDCBE5Bu, 0x82BE62DBu, 0x85D2DF5Bu,
    0x8C6719DBu, 0x8B0BA45Bu, 0x9F0C94DBu, 0x9860295Bu, 0x91D5EFDBu, 0x96B9525Bu,
    0x2287E6DBu, 0x25EB5B5Bu, 0x2C5E9DDBu, 0x2B32205Bu, 0x3F3510DBu, 0x3859AD5Bu,
    0x31EC6BDBu, 0x3680D65Bu, 0x19E20ADBu, 0x1E8EB75Bu, 0x173B71DBu, 0x1057CC5Bu,
    0x0450FCDBu, 0x033C415Bu, 0x0A8987DBu, 0x0DE53A5Bu, 0x544C3EDBu, 0x5320835Bu,
    0x5A9545DBu, 0x5DF9F85Bu, 0x49FEC8DBu, 0x4E92755Bu, 0x4727B3DBu, 0x404B0E5Bu,
    0x6F29D2DBu, 0x68456F5Bu, 0x61F0A9DBu, 0x669C145Bu, 0x729B24DBu, 0x75F7995Bu,
    0x7C425FDBu, 0x7B2EE25Bu, 0x8A1F9B6Du, 0x8D7326EDu, 0x84C6E06Du, 0x83AA5DEDu,
    0x97AD6D6Du, 0x90C1D0EDu, 0x9974166Du, 0x9E18ABEDu, 0xB17A776Du, 0xB616CAEDu,
    0xBFA30C6Du, 0xB8CFB1EDu, 0xACC8816Du, 0xABA43CEDu, 0xA211FA6Du, 0xA57D47EDu,
    0xFCD4436Du, 0xFBB8FEEDu, 0xF20D386Du, 0xF56185EDu, 0xE166B56Du, 0xE60A08EDu,
    0xEFBFCE6Du, 0xE8D373EDu, 0xC7B1AF6Du, 0xC0DD12EDu, 0xC968D46Du, 0xCE0469EDu,
    0xDA03596Du, 0xDD6FE4EDu, 0xD4DA226Du, 0xD3B69FEDu, 0x67882B6Du, 0x60E496EDu,
    0x6951506Du, 0x6E3DEDEDu, 0x7A3ADD6Du, 0x7D5660EDu, 0x74E3A66Du, 0x738F1BEDu,
    0x5CEDC76Du, 0x5B817AEDu, 0x5234BC6Du, 0x555801EDu, 0x415F316Du, 0x46338CEDu,
    0x4F864A6Du, 0x48EAF7EDu, 0x1143F36Du, 0x162F4EEDu, 0x1F9A886Du, 0x18F635EDu,
    0x0CF1056Du, 0x0B9DB8EDu, 0x02287E6Du, 0x0544C3EDu, 0x2A261F6Du, 0x2D4AA2EDu,
    0x24FF646Du, 0x2393D9EDu, 0x3794E96Du, 0x30F854EDu, 0x394D926Du, 0x3E212FEDu,
    0x450FCDB6u, 0x42637036u, 0x4BD6B6B6u, 0x4CBA0B36u, 0x58BD3BB6u, 0x5FD18636u,
    0x566440B6u, 0x5108FD36u, 0x7E6A21B6u, 0x79069C36u, 0x70B35AB6u, 0x77DFE736u,
    0x63D8D7B6u, 0x64B46A36u, 0x6D01ACB6u, 0x6A6D1136u, 0x33C415B6u, 0x34A8A836u,
    0x3D1D6EB6u, 0x3A71D336u, 0x2E76E3B6u, 0x291A5E36u, 0x20AF98B6u, 0x27C32536u,
    0x08A1F9B6u, 0x0FCD4436u, 0x067882B6u, 0x01143F36u, 0x15130FB6u, 0x127FB236u,
    0x1BCA74B6u, 0x1CA6C936u, 0xA8987DB6u, 0xAFF4C036u, 0xA64106B6u, 0xA12DBB36u,
    0xB52A8BB6u, 0xB2463636u, 0xBBF3F0B6u, 0xBC9F4D36u, 0x93FD91B6u, 0x94912C36u,
    0x9D24EAB6u, 0x9A485736u, 0x8E4F67B6u, 0x8923DA36u, 0x80961CB6u, 0x87FAA136u,
    0xDE53A5B6u, 0xD93F1836u, 0xD08ADEB6u, 0xD7E66336u, 0xC3E153B6u, 0xC48DEE36u,
    0xCD3828B6u, 0xCA549536u, 0xE53649B6u, 0xE25AF436u, 0xEBEF32B6u, 0xEC838F36u,
    0xF884BFB6u, 0xFFE80236u, 0xF65DC4B6u, 0xF1317936u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchGridPacked: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBatchGridPacked { float min[3]; float max[3]; uint32_t id; };
class BatchGridPacked {
public:
    explicit BatchGridPacked(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGridPacked* b) {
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
    struct Item { uint64_t k; const AabbBatchGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGridPacked& a, const AabbBatchGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeGridStable: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbProbeGridStable { float min[3]; float max[3]; uint32_t id; };
class ProbeGridStable {
public:
    explicit ProbeGridStable(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridStable* b) {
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
    struct Item { uint64_t k; const AabbProbeGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridStable& a, const AabbProbeGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CursorGridOrdered: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbCursorGridOrdered { float min[3]; float max[3]; uint32_t id; };
class CursorGridOrdered {
public:
    explicit CursorGridOrdered(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbCursorGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridOrdered& a, const AabbCursorGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorVecOrdered: 3-component vector helpers.
struct AnchorVecOrdered { float x, y, z; };
inline AnchorVecOrdered operator+(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecOrdered operator-(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecOrdered operator*(AnchorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecOrdered a, AnchorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecOrdered cross(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline AnchorVecOrdered normalize(AnchorVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVecOrdered{0, 0, 0}; }
inline AnchorVecOrdered lerp(AnchorVecOrdered a, AnchorVecOrdered b, float t) { return a + (b - a) * t; }

// CursorSinkLinear: ring of formatted log records; oldest overwritten when full.
class CursorSinkLinear {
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

// SlotGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbSlotGrid { float min[3]; float max[3]; uint32_t id; };
class SlotGrid {
public:
    explicit SlotGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSlotGrid* b) {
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
    struct Item { uint64_t k; const AabbSlotGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSlotGrid& a, const AabbSlotGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashAnchorMixOrdered(const void* data, size_t n, uint32_t seed = 0x4C607F7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x78C946B1u; k = (k << 17) | (k >> 15); k *= 0xB7E44797u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3636D654u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x78C946B1u; t = (t << 17) | (t >> 15); t *= 0xB7E44797u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeGridFast: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbNodeGridFast { float min[3]; float max[3]; uint32_t id; };
class NodeGridFast {
public:
    explicit NodeGridFast(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbNodeGridFast* b) {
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
    struct Item { uint64_t k; const AabbNodeGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbNodeGridFast& a, const AabbNodeGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// HandleGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbHandleGrid { float min[3]; float max[3]; uint32_t id; };
class HandleGrid {
public:
    explicit HandleGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbHandleGrid* b) {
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
    struct Item { uint64_t k; const AabbHandleGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbHandleGrid& a, const AabbHandleGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CellVecOrdered: 3-component vector helpers.
struct CellVecOrdered { float x, y, z; };
inline CellVecOrdered operator+(CellVecOrdered a, CellVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecOrdered operator-(CellVecOrdered a, CellVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecOrdered operator*(CellVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecOrdered a, CellVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecOrdered cross(CellVecOrdered a, CellVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CellVecOrdered normalize(CellVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecOrdered{0, 0, 0}; }
inline CellVecOrdered lerp(CellVecOrdered a, CellVecOrdered b, float t) { return a + (b - a) * t; }

// HandleVecOrdered: 3-component vector helpers.
struct HandleVecOrdered { float x, y, z; };
inline HandleVecOrdered operator+(HandleVecOrdered a, HandleVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecOrdered operator-(HandleVecOrdered a, HandleVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecOrdered operator*(HandleVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecOrdered a, HandleVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecOrdered cross(HandleVecOrdered a, HandleVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecOrdered a) { return std::sqrt(dot(a, a)); }
inline HandleVecOrdered normalize(HandleVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecOrdered{0, 0, 0}; }
inline HandleVecOrdered lerp(HandleVecOrdered a, HandleVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
