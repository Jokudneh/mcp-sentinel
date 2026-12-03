// src/physics/broadphase/input_queue_04c8.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cmath>
#include <string>
#include <cstddef>
#include <functional>
#include <memory>
#include <thread>
#include <vector>
#include <condition_variable>
#include "ath/core/packet_list_08e8.h"

namespace ath::physics {

static constexpr const char* kBuild_04c8 = "41.30-beta";

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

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

// ShardTableDense: reflected CRC table for polynomial 0xEC952CCB.
static const uint32_t kShardTableDense[256] = {
    0x00000000u, 0x0CA22C26u, 0x1944584Cu, 0x15E6746Au, 0x3288B098u, 0x3E2A9CBEu,
    0x2BCCE8D4u, 0x276EC4F2u, 0x65116130u, 0x69B34D16u, 0x7C55397Cu, 0x70F7155Au,
    0x5799D1A8u, 0x5B3BFD8Eu, 0x4EDD89E4u, 0x427FA5C2u, 0xCA22C260u, 0xC680EE46u,
    0xD3669A2Cu, 0xDFC4B60Au, 0xF8AA72F8u, 0xF4085EDEu, 0xE1EE2AB4u, 0xED4C0692u,
    0xAF33A350u, 0xA3918F76u, 0xB677FB1Cu, 0xBAD5D73Au, 0x9DBB13C8u, 0x91193FEEu,
    0x84FF4B84u, 0x885D67A2u, 0x4D6FDD57u, 0x41CDF171u, 0x542B851Bu, 0x5889A93Du,
    0x7FE76DCFu, 0x734541E9u, 0x66A33583u, 0x6A0119A5u, 0x287EBC67u, 0x24DC9041u,
    0x313AE42Bu, 0x3D98C80Du, 0x1AF60CFFu, 0x165420D9u, 0x03B254B3u, 0x0F107895u,
    0x874D1F37u, 0x8BEF3311u, 0x9E09477Bu, 0x92AB6B5Du, 0xB5C5AFAFu, 0xB9678389u,
    0xAC81F7E3u, 0xA023DBC5u, 0xE25C7E07u, 0xEEFE5221u, 0xFB18264Bu, 0xF7BA0A6Du,
    0xD0D4CE9Fu, 0xDC76E2B9u, 0xC99096D3u, 0xC532BAF5u, 0x9ADFBAAEu, 0x967D9688u,
    0x839BE2E2u, 0x8F39CEC4u, 0xA8570A36u, 0xA4F52610u, 0xB113527Au, 0xBDB17E5Cu,
    0xFFCEDB9Eu, 0xF36CF7B8u, 0xE68A83D2u, 0xEA28AFF4u, 0xCD466B06u, 0xC1E44720u,
    0xD402334Au, 0xD8A01F6Cu, 0x50FD78CEu, 0x5C5F54E8u, 0x49B92082u, 0x451B0CA4u,
    0x6275C856u, 0x6ED7E470u, 0x7B31901Au, 0x7793BC3Cu, 0x35EC19FEu, 0x394E35D8u,
    0x2CA841B2u, 0x200A6D94u, 0x0764A966u, 0x0BC68540u, 0x1E20F12Au, 0x1282DD0Cu,
    0xD7B067F9u, 0xDB124BDFu, 0xCEF43FB5u, 0xC2561393u, 0xE538D761u, 0xE99AFB47u,
    0xFC7C8F2Du, 0xF0DEA30Bu, 0xB2A106C9u, 0xBE032AEFu, 0xABE55E85u, 0xA74772A3u,
    0x8029B651u, 0x8C8B9A77u, 0x996DEE1Du, 0x95CFC23Bu, 0x1D92A599u, 0x113089BFu,
    0x04D6FDD5u, 0x0874D1F3u, 0x2F1A1501u, 0x23B83927u, 0x365E4D4Du, 0x3AFC616Bu,
    0x7883C4A9u, 0x7421E88Fu, 0x61C79CE5u, 0x6D65B0C3u, 0x4A0B7431u, 0x46A95817u,
    0x534F2C7Du, 0x5FED005Bu, 0xEC952CCBu, 0xE03700EDu, 0xF5D17487u, 0xF97358A1u,
    0xDE1D9C53u, 0xD2BFB075u, 0xC759C41Fu, 0xCBFBE839u, 0x89844DFBu, 0x852661DDu,
    0x90C015B7u, 0x9C623991u, 0xBB0CFD63u, 0xB7AED145u, 0xA248A52Fu, 0xAEEA8909u,
    0x26B7EEABu, 0x2A15C28Du, 0x3FF3B6E7u, 0x33519AC1u, 0x143F5E33u, 0x189D7215u,
    0x0D7B067Fu, 0x01D92A59u, 0x43A68F9Bu, 0x4F04A3BDu, 0x5AE2D7D7u, 0x5640FBF1u,
    0x712E3F03u, 0x7D8C1325u, 0x686A674Fu, 0x64C84B69u, 0xA1FAF19Cu, 0xAD58DDBAu,
    0xB8BEA9D0u, 0xB41C85F6u, 0x93724104u, 0x9FD06D22u, 0x8A361948u, 0x8694356Eu,
    0xC4EB90ACu, 0xC849BC8Au, 0xDDAFC8E0u, 0xD10DE4C6u, 0xF6632034u, 0xFAC10C12u,
    0xEF277878u, 0xE385545Eu, 0x6BD833FCu, 0x677A1FDAu, 0x729C6BB0u, 0x7E3E4796u,
    0x59508364u, 0x55F2AF42u, 0x4014DB28u, 0x4CB6F70Eu, 0x0EC952CCu, 0x026B7EEAu,
    0x178D0A80u, 0x1B2F26A6u, 0x3C41E254u, 0x30E3CE72u, 0x2505BA18u, 0x29A7963Eu,
    0x764A9665u, 0x7AE8BA43u, 0x6F0ECE29u, 0x63ACE20Fu, 0x44C226FDu, 0x48600ADBu,
    0x5D867EB1u, 0x51245297u, 0x135BF755u, 0x1FF9DB73u, 0x0A1FAF19u, 0x06BD833Fu,
    0x21D347CDu, 0x2D716BEBu, 0x38971F81u, 0x343533A7u, 0xBC685405u, 0xB0CA7823u,
    0xA52C0C49u, 0xA98E206Fu, 0x8EE0E49Du, 0x8242C8BBu, 0x97A4BCD1u, 0x9B0690F7u,
    0xD9793535u, 0xD5DB1913u, 0xC03D6D79u, 0xCC9F415Fu, 0xEBF185ADu, 0xE753A98Bu,
    0xF2B5DDE1u, 0xFE17F1C7u, 0x3B254B32u, 0x37876714u, 0x2261137Eu, 0x2EC33F58u,
    0x09ADFBAAu, 0x050FD78Cu, 0x10E9A3E6u, 0x1C4B8FC0u, 0x5E342A02u, 0x52960624u,
    0x4770724Eu, 0x4BD25E68u, 0x6CBC9A9Au, 0x601EB6BCu, 0x75F8C2D6u, 0x795AEEF0u,
    0xF1078952u, 0xFDA5A574u, 0xE843D11Eu, 0xE4E1FD38u, 0xC38F39CAu, 0xCF2D15ECu,
    0xDACB6186u, 0xD6694DA0u, 0x9416E862u, 0x98B4C444u, 0x8D52B02Eu, 0x81F09C08u,
    0xA69E58FAu, 0xAA3C74DCu, 0xBFDA00B6u, 0xB3782C90u,
};
inline uint32_t crcShardTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbContactGrid { float min[3]; float max[3]; uint32_t id; };
class ContactGrid {
public:
    explicit ContactGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbContactGrid* b) {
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
    struct Item { uint64_t k; const AabbContactGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbContactGrid& a, const AabbContactGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SlotGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSlotGrid { float min[3]; float max[3]; uint32_t id; };
class SlotGrid {
public:
    explicit SlotGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

} // namespace ath::physics
