// src/physics/solver/token_window_00a2.cpp
// ath engine 41.30-beta -- physics/solver
#include <cmath>
#include <string>
#include <memory>
#include <cstring>
#include <atomic>
#include <utility>

namespace ath::physics {

static constexpr const char* kBuild_00a2 = "41.30-beta";

// BatchGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBatchGrid { float min[3]; float max[3]; uint32_t id; };
class BatchGrid {
public:
    explicit BatchGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

// BoneGridPacked: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBoneGridPacked { float min[3]; float max[3]; uint32_t id; };
class BoneGridPacked {
public:
    explicit BoneGridPacked(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBoneGridPacked* b) {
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
    struct Item { uint64_t k; const AabbBoneGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBoneGridPacked& a, const AabbBoneGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TileGridMt: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbTileGridMt { float min[3]; float max[3]; uint32_t id; };
class TileGridMt {
public:
    explicit TileGridMt(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGridMt* b) {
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
    struct Item { uint64_t k; const AabbTileGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGridMt& a, const AabbTileGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchTablePacked: reflected CRC table for polynomial 0xFBD5BAE9.
static const uint32_t kBatchTablePacked[256] = {
    0x00000000u, 0x4964B829u, 0x92C97052u, 0xDBADC87Bu, 0xD2399577u, 0x9B5D2D5Eu,
    0x40F0E525u, 0x09945D0Cu, 0x53D85F3Du, 0x1ABCE714u, 0xC1112F6Fu, 0x88759746u,
    0x81E1CA4Au, 0xC8857263u, 0x1328BA18u, 0x5A4C0231u, 0xA7B0BE7Au, 0xEED40653u,
    0x3579CE28u, 0x7C1D7601u, 0x75892B0Du, 0x3CED9324u, 0xE7405B5Fu, 0xAE24E376u,
    0xF468E147u, 0xBD0C596Eu, 0x66A19115u, 0x2FC5293Cu, 0x26517430u, 0x6F35CC19u,
    0xB4980462u, 0xFDFCBC4Bu, 0xB8CA0927u, 0xF1AEB10Eu, 0x2A037975u, 0x6367C15Cu,
    0x6AF39C50u, 0x23972479u, 0xF83AEC02u, 0xB15E542Bu, 0xEB12561Au, 0xA276EE33u,
    0x79DB2648u, 0x30BF9E61u, 0x392BC36Du, 0x704F7B44u, 0xABE2B33Fu, 0xE2860B16u,
    0x1F7AB75Du, 0x561E0F74u, 0x8DB3C70Fu, 0xC4D77F26u, 0xCD43222Au, 0x84279A03u,
    0x5F8A5278u, 0x16EEEA51u, 0x4CA2E860u, 0x05C65049u, 0xDE6B9832u, 0x970F201Bu,
    0x9E9B7D17u, 0xD7FFC53Eu, 0x0C520D45u, 0x4536B56Cu, 0x863F679Du, 0xCF5BDFB4u,
    0x14F617CFu, 0x5D92AFE6u, 0x5406F2EAu, 0x1D624AC3u, 0xC6CF82B8u, 0x8FAB3A91u,
    0xD5E738A0u, 0x9C838089u, 0x472E48F2u, 0x0E4AF0DBu, 0x07DEADD7u, 0x4EBA15FEu,
    0x9517DD85u, 0xDC7365ACu, 0x218FD9E7u, 0x68EB61CEu, 0xB346A9B5u, 0xFA22119Cu,
    0xF3B64C90u, 0xBAD2F4B9u, 0x617F3CC2u, 0x281B84EBu, 0x725786DAu, 0x3B333EF3u,
    0xE09EF688u, 0xA9FA4EA1u, 0xA06E13ADu, 0xE90AAB84u, 0x32A763FFu, 0x7BC3DBD6u,
    0x3EF56EBAu, 0x7791D693u, 0xAC3C1EE8u, 0xE558A6C1u, 0xECCCFBCDu, 0xA5A843E4u,
    0x7E058B9Fu, 0x376133B6u, 0x6D2D3187u, 0x244989AEu, 0xFFE441D5u, 0xB680F9FCu,
    0xBF14A4F0u, 0xF6701CD9u, 0x2DDDD4A2u, 0x64B96C8Bu, 0x9945D0C0u, 0xD02168E9u,
    0x0B8CA092u, 0x42E818BBu, 0x4B7C45B7u, 0x0218FD9Eu, 0xD9B535E5u, 0x90D18DCCu,
    0xCA9D8FFDu, 0x83F937D4u, 0x5854FFAFu, 0x11304786u, 0x18A41A8Au, 0x51C0A2A3u,
    0x8A6D6AD8u, 0xC309D2F1u, 0xFBD5BAE9u, 0xB2B102C0u, 0x691CCABBu, 0x20787292u,
    0x29EC2F9Eu, 0x608897B7u, 0xBB255FCCu, 0xF241E7E5u, 0xA80DE5D4u, 0xE1695DFDu,
    0x3AC49586u, 0x73A02DAFu, 0x7A3470A3u, 0x3350C88Au, 0xE8FD00F1u, 0xA199B8D8u,
    0x5C650493u, 0x1501BCBAu, 0xCEAC74C1u, 0x87C8CCE8u, 0x8E5C91E4u, 0xC73829CDu,
    0x1C95E1B6u, 0x55F1599Fu, 0x0FBD5BAEu, 0x46D9E387u, 0x9D742BFCu, 0xD41093D5u,
    0xDD84CED9u, 0x94E076F0u, 0x4F4DBE8Bu, 0x062906A2u, 0x431FB3CEu, 0x0A7B0BE7u,
    0xD1D6C39Cu, 0x98B27BB5u, 0x912626B9u, 0xD8429E90u, 0x03EF56EBu, 0x4A8BEEC2u,
    0x10C7ECF3u, 0x59A354DAu, 0x820E9CA1u, 0xCB6A2488u, 0xC2FE7984u, 0x8B9AC1ADu,
    0x503709D6u, 0x1953B1FFu, 0xE4AF0DB4u, 0xADCBB59Du, 0x76667DE6u, 0x3F02C5CFu,
    0x369698C3u, 0x7FF220EAu, 0xA45FE891u, 0xED3B50B8u, 0xB7775289u, 0xFE13EAA0u,
    0x25BE22DBu, 0x6CDA9AF2u, 0x654EC7FEu, 0x2C2A7FD7u, 0xF787B7ACu, 0xBEE30F85u,
    0x7DEADD74u, 0x348E655Du, 0xEF23AD26u, 0xA647150Fu, 0xAFD34803u, 0xE6B7F02Au,
    0x3D1A3851u, 0x747E8078u, 0x2E328249u, 0x67563A60u, 0xBCFBF21Bu, 0xF59F4A32u,
    0xFC0B173Eu, 0xB56FAF17u, 0x6EC2676Cu, 0x27A6DF45u, 0xDA5A630Eu, 0x933EDB27u,
    0x4893135Cu, 0x01F7AB75u, 0x0863F679u, 0x41074E50u, 0x9AAA862Bu, 0xD3CE3E02u,
    0x89823C33u, 0xC0E6841Au, 0x1B4B4C61u, 0x522FF448u, 0x5BBBA944u, 0x12DF116Du,
    0xC972D916u, 0x8016613Fu, 0xC520D453u, 0x8C446C7Au, 0x57E9A401u, 0x1E8D1C28u,
    0x17194124u, 0x5E7DF90Du, 0x85D03176u, 0xCCB4895Fu, 0x96F88B6Eu, 0xDF9C3347u,
    0x0431FB3Cu, 0x4D554315u, 0x44C11E19u, 0x0DA5A630u, 0xD6086E4Bu, 0x9F6CD662u,
    0x62906A29u, 0x2BF4D200u, 0xF0591A7Bu, 0xB93DA252u, 0xB0A9FF5Eu, 0xF9CD4777u,
    0x22608F0Cu, 0x6B043725u, 0x31483514u, 0x782C8D3Du, 0xA3814546u, 0xEAE5FD6Fu,
    0xE371A063u, 0xAA15184Au, 0x71B8D031u, 0x38DC6818u,
};
inline uint32_t crcBatchTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactVecOrdered: 3-component vector helpers.
struct ContactVecOrdered { float x, y, z; };
inline ContactVecOrdered operator+(ContactVecOrdered a, ContactVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecOrdered operator-(ContactVecOrdered a, ContactVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecOrdered operator*(ContactVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecOrdered a, ContactVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecOrdered cross(ContactVecOrdered a, ContactVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ContactVecOrdered normalize(ContactVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecOrdered{0, 0, 0}; }
inline ContactVecOrdered lerp(ContactVecOrdered a, ContactVecOrdered b, float t) { return a + (b - a) * t; }

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// ReplicaVecFast: 3-component vector helpers.
struct ReplicaVecFast { float x, y, z; };
inline ReplicaVecFast operator+(ReplicaVecFast a, ReplicaVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecFast operator-(ReplicaVecFast a, ReplicaVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecFast operator*(ReplicaVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecFast a, ReplicaVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecFast cross(ReplicaVecFast a, ReplicaVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecFast a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecFast normalize(ReplicaVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecFast{0, 0, 0}; }
inline ReplicaVecFast lerp(ReplicaVecFast a, ReplicaVecFast b, float t) { return a + (b - a) * t; }

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

// PixelGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPixelGridLinear { float min[3]; float max[3]; uint32_t id; };
class PixelGridLinear {
public:
    explicit PixelGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGridLinear* b) {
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
    struct Item { uint64_t k; const AabbPixelGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGridLinear& a, const AabbPixelGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceVecStable: 3-component vector helpers.
struct VoiceVecStable { float x, y, z; };
inline VoiceVecStable operator+(VoiceVecStable a, VoiceVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecStable operator-(VoiceVecStable a, VoiceVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecStable operator*(VoiceVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecStable a, VoiceVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecStable cross(VoiceVecStable a, VoiceVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecStable a) { return std::sqrt(dot(a, a)); }
inline VoiceVecStable normalize(VoiceVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecStable{0, 0, 0}; }
inline VoiceVecStable lerp(VoiceVecStable a, VoiceVecStable b, float t) { return a + (b - a) * t; }

// ReplicaVecShared: 3-component vector helpers.
struct ReplicaVecShared { float x, y, z; };
inline ReplicaVecShared operator+(ReplicaVecShared a, ReplicaVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecShared operator-(ReplicaVecShared a, ReplicaVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecShared operator*(ReplicaVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecShared a, ReplicaVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecShared cross(ReplicaVecShared a, ReplicaVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecShared a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecShared normalize(ReplicaVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecShared{0, 0, 0}; }
inline ReplicaVecShared lerp(ReplicaVecShared a, ReplicaVecShared b, float t) { return a + (b - a) * t; }

// PixelVecLite: 3-component vector helpers.
struct PixelVecLite { float x, y, z; };
inline PixelVecLite operator+(PixelVecLite a, PixelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLite operator-(PixelVecLite a, PixelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLite operator*(PixelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLite a, PixelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLite cross(PixelVecLite a, PixelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLite a) { return std::sqrt(dot(a, a)); }
inline PixelVecLite normalize(PixelVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecLite{0, 0, 0}; }
inline PixelVecLite lerp(PixelVecLite a, PixelVecLite b, float t) { return a + (b - a) * t; }

// PixelGridStable: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbPixelGridStable { float min[3]; float max[3]; uint32_t id; };
class PixelGridStable {
public:
    explicit PixelGridStable(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGridStable* b) {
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
    struct Item { uint64_t k; const AabbPixelGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGridStable& a, const AabbPixelGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerTableFast: reflected CRC table for polynomial 0x00C113B9.
static const uint32_t kLayerTableFast[256] = {
    0x00000000u, 0x00681613u, 0x00D02C26u, 0x00B83A35u, 0x00227F3Fu, 0x004A692Cu,
    0x00F25319u, 0x009A450Au, 0x0044FE7Eu, 0x002CE86Du, 0x0094D258u, 0x00FCC44Bu,
    0x00668141u, 0x000E9752u, 0x00B6AD67u, 0x00DEBB74u, 0x0089FCFCu, 0x00E1EAEFu,
    0x0059D0DAu, 0x0031C6C9u, 0x00AB83C3u, 0x00C395D0u, 0x007BAFE5u, 0x0013B9F6u,
    0x00CD0282u, 0x00A51491u, 0x001D2EA4u, 0x007538B7u, 0x00EF7DBDu, 0x00876BAEu,
    0x003F519Bu, 0x00574788u, 0x0091DE8Bu, 0x00F9C898u, 0x0041F2ADu, 0x0029E4BEu,
    0x00B3A1B4u, 0x00DBB7A7u, 0x00638D92u, 0x000B9B81u, 0x00D520F5u, 0x00BD36E6u,
    0x00050CD3u, 0x006D1AC0u, 0x00F75FCAu, 0x009F49D9u, 0x002773ECu, 0x004F65FFu,
    0x00182277u, 0x00703464u, 0x00C80E51u, 0x00A01842u, 0x003A5D48u, 0x00524B5Bu,
    0x00EA716Eu, 0x0082677Du, 0x005CDC09u, 0x0034CA1Au, 0x008CF02Fu, 0x00E4E63Cu,
    0x007EA336u, 0x0016B525u, 0x00AE8F10u, 0x00C69903u, 0x00A19A65u, 0x00C98C76u,
    0x0071B643u, 0x0019A050u, 0x0083E55Au, 0x00EBF349u, 0x0053C97Cu, 0x003BDF6Fu,
    0x00E5641Bu, 0x008D7208u, 0x0035483Du, 0x005D5E2Eu, 0x00C71B24u, 0x00AF0D37u,
    0x00173702u, 0x007F2111u, 0x00286699u, 0x0040708Au, 0x00F84ABFu, 0x00905CACu,
    0x000A19A6u, 0x00620FB5u, 0x00DA3580u, 0x00B22393u, 0x006C98E7u, 0x00048EF4u,
    0x00BCB4C1u, 0x00D4A2D2u, 0x004EE7D8u, 0x0026F1CBu, 0x009ECBFEu, 0x00F6DDEDu,
    0x003044EEu, 0x005852FDu, 0x00E068C8u, 0x00887EDBu, 0x00123BD1u, 0x007A2DC2u,
    0x00C217F7u, 0x00AA01E4u, 0x0074BA90u, 0x001CAC83u, 0x00A496B6u, 0x00CC80A5u,
    0x0056C5AFu, 0x003ED3BCu, 0x0086E989u, 0x00EEFF9Au, 0x00B9B812u, 0x00D1AE01u,
    0x00699434u, 0x00018227u, 0x009BC72Du, 0x00F3D13Eu, 0x004BEB0Bu, 0x0023FD18u,
    0x00FD466Cu, 0x0095507Fu, 0x002D6A4Au, 0x00457C59u, 0x00DF3953u, 0x00B72F40u,
    0x000F1575u, 0x00670366u, 0x00C113B9u, 0x00A905AAu, 0x00113F9Fu, 0x0079298Cu,
    0x00E36C86u, 0x008B7A95u, 0x003340A0u, 0x005B56B3u, 0x0085EDC7u, 0x00EDFBD4u,
    0x0055C1E1u, 0x003DD7F2u, 0x00A792F8u, 0x00CF84EBu, 0x0077BEDEu, 0x001FA8CDu,
    0x0048EF45u, 0x0020F956u, 0x0098C363u, 0x00F0D570u, 0x006A907Au, 0x00028669u,
    0x00BABC5Cu, 0x00D2AA4Fu, 0x000C113Bu, 0x00640728u, 0x00DC3D1Du, 0x00B42B0Eu,
    0x002E6E04u, 0x00467817u, 0x00FE4222u, 0x00965431u, 0x0050CD32u, 0x0038DB21u,
    0x0080E114u, 0x00E8F707u, 0x0072B20Du, 0x001AA41Eu, 0x00A29E2Bu, 0x00CA8838u,
    0x0014334Cu, 0x007C255Fu, 0x00C41F6Au, 0x00AC0979u, 0x00364C73u, 0x005E5A60u,
    0x00E66055u, 0x008E7646u, 0x00D931CEu, 0x00B127DDu, 0x00091DE8u, 0x00610BFBu,
    0x00FB4EF1u, 0x009358E2u, 0x002B62D7u, 0x004374C4u, 0x009DCFB0u, 0x00F5D9A3u,
    0x004DE396u, 0x0025F585u, 0x00BFB08Fu, 0x00D7A69Cu, 0x006F9CA9u, 0x00078ABAu,
    0x006089DCu, 0x00089FCFu, 0x00B0A5FAu, 0x00D8B3E9u, 0x0042F6E3u, 0x002AE0F0u,
    0x0092DAC5u, 0x00FACCD6u, 0x002477A2u, 0x004C61B1u, 0x00F45B84u, 0x009C4D97u,
    0x0006089Du, 0x006E1E8Eu, 0x00D624BBu, 0x00BE32A8u, 0x00E97520u, 0x00816333u,
    0x00395906u, 0x00514F15u, 0x00CB0A1Fu, 0x00A31C0Cu, 0x001B2639u, 0x0073302Au,
    0x00AD8B5Eu, 0x00C59D4Du, 0x007DA778u, 0x0015B16Bu, 0x008FF461u, 0x00E7E272u,
    0x005FD847u, 0x0037CE54u, 0x00F15757u, 0x00994144u, 0x00217B71u, 0x00496D62u,
    0x00D32868u, 0x00BB3E7Bu, 0x0003044Eu, 0x006B125Du, 0x00B5A929u, 0x00DDBF3Au,
    0x0065850Fu, 0x000D931Cu, 0x0097D616u, 0x00FFC005u, 0x0047FA30u, 0x002FEC23u,
    0x0078ABABu, 0x0010BDB8u, 0x00A8878Du, 0x00C0919Eu, 0x005AD494u, 0x0032C287u,
    0x008AF8B2u, 0x00E2EEA1u, 0x003C55D5u, 0x005443C6u, 0x00EC79F3u, 0x00846FE0u,
    0x001E2AEAu, 0x00763CF9u, 0x00CE06CCu, 0x00A610DFu,
};
inline uint32_t crcLayerTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneVecOrdered: 3-component vector helpers.
struct LaneVecOrdered { float x, y, z; };
inline LaneVecOrdered operator+(LaneVecOrdered a, LaneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecOrdered operator-(LaneVecOrdered a, LaneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecOrdered operator*(LaneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecOrdered a, LaneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecOrdered cross(LaneVecOrdered a, LaneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LaneVecOrdered normalize(LaneVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecOrdered{0, 0, 0}; }
inline LaneVecOrdered lerp(LaneVecOrdered a, LaneVecOrdered b, float t) { return a + (b - a) * t; }

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// EpochVecFast: 3-component vector helpers.
struct EpochVecFast { float x, y, z; };
inline EpochVecFast operator+(EpochVecFast a, EpochVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecFast operator-(EpochVecFast a, EpochVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecFast operator*(EpochVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecFast a, EpochVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecFast cross(EpochVecFast a, EpochVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecFast a) { return std::sqrt(dot(a, a)); }
inline EpochVecFast normalize(EpochVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecFast{0, 0, 0}; }
inline EpochVecFast lerp(EpochVecFast a, EpochVecFast b, float t) { return a + (b - a) * t; }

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

// PacketGridMt: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPacketGridMt { float min[3]; float max[3]; uint32_t id; };
class PacketGridMt {
public:
    explicit PacketGridMt(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGridMt* b) {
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
    struct Item { uint64_t k; const AabbPacketGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGridMt& a, const AabbPacketGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PacketGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGrid* b) {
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
    struct Item { uint64_t k; const AabbPacketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGrid& a, const AabbPacketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
