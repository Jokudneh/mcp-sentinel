// src/physics/broadphase/packet_ring_05e6.h
// ath engine 41.30-beta -- physics/broadphase
#pragma once
#include <condition_variable>
#include <utility>
#include <mutex>
#include <cstring>
#include <array>
#include <algorithm>
#include <string>
#include <thread>
#include <cstddef>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_05e6 = "41.30-beta";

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

// ChunkTable: reflected CRC table for polynomial 0xC256FDA3.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0xD4B4BBC0u, 0x2DC48CC7u, 0xF9703707u, 0x5B89198Eu, 0x8F3DA24Eu,
    0x764D9549u, 0xA2F92E89u, 0xB712331Cu, 0x63A688DCu, 0x9AD6BFDBu, 0x4E62041Bu,
    0xEC9B2A92u, 0x382F9152u, 0xC15FA655u, 0x15EB1D95u, 0xEA899D7Fu, 0x3E3D26BFu,
    0xC74D11B8u, 0x13F9AA78u, 0xB10084F1u, 0x65B43F31u, 0x9CC40836u, 0x4870B3F6u,
    0x5D9BAE63u, 0x892F15A3u, 0x705F22A4u, 0xA4EB9964u, 0x0612B7EDu, 0xD2A60C2Du,
    0x2BD63B2Au, 0xFF6280EAu, 0x51BEC1B9u, 0x850A7A79u, 0x7C7A4D7Eu, 0xA8CEF6BEu,
    0x0A37D837u, 0xDE8363F7u, 0x27F354F0u, 0xF347EF30u, 0xE6ACF2A5u, 0x32184965u,
    0xCB687E62u, 0x1FDCC5A2u, 0xBD25EB2Bu, 0x699150EBu, 0x90E167ECu, 0x4455DC2Cu,
    0xBB375CC6u, 0x6F83E706u, 0x96F3D001u, 0x42476BC1u, 0xE0BE4548u, 0x340AFE88u,
    0xCD7AC98Fu, 0x19CE724Fu, 0x0C256FDAu, 0xD891D41Au, 0x21E1E31Du, 0xF55558DDu,
    0x57AC7654u, 0x8318CD94u, 0x7A68FA93u, 0xAEDC4153u, 0xA37D8372u, 0x77C938B2u,
    0x8EB90FB5u, 0x5A0DB475u, 0xF8F49AFCu, 0x2C40213Cu, 0xD530163Bu, 0x0184ADFBu,
    0x146FB06Eu, 0xC0DB0BAEu, 0x39AB3CA9u, 0xED1F8769u, 0x4FE6A9E0u, 0x9B521220u,
    0x62222527u, 0xB6969EE7u, 0x49F41E0Du, 0x9D40A5CDu, 0x643092CAu, 0xB084290Au,
    0x127D0783u, 0xC6C9BC43u, 0x3FB98B44u, 0xEB0D3084u, 0xFEE62D11u, 0x2A5296D1u,
    0xD322A1D6u, 0x07961A16u, 0xA56F349Fu, 0x71DB8F5Fu, 0x88ABB858u, 0x5C1F0398u,
    0xF2C342CBu, 0x2677F90Bu, 0xDF07CE0Cu, 0x0BB375CCu, 0xA94A5B45u, 0x7DFEE085u,
    0x848ED782u, 0x503A6C42u, 0x45D171D7u, 0x9165CA17u, 0x6815FD10u, 0xBCA146D0u,
    0x1E586859u, 0xCAECD399u, 0x339CE49Eu, 0xE7285F5Eu, 0x184ADFB4u, 0xCCFE6474u,
    0x358E5373u, 0xE13AE8B3u, 0x43C3C63Au, 0x97777DFAu, 0x6E074AFDu, 0xBAB3F13Du,
    0xAF58ECA8u, 0x7BEC5768u, 0x829C606Fu, 0x5628DBAFu, 0xF4D1F526u, 0x20654EE6u,
    0xD91579E1u, 0x0DA1C221u, 0xC256FDA3u, 0x16E24663u, 0xEF927164u, 0x3B26CAA4u,
    0x99DFE42Du, 0x4D6B5FEDu, 0xB41B68EAu, 0x60AFD32Au, 0x7544CEBFu, 0xA1F0757Fu,
    0x58804278u, 0x8C34F9B8u, 0x2ECDD731u, 0xFA796CF1u, 0x03095BF6u, 0xD7BDE036u,
    0x28DF60DCu, 0xFC6BDB1Cu, 0x051BEC1Bu, 0xD1AF57DBu, 0x73567952u, 0xA7E2C292u,
    0x5E92F595u, 0x8A264E55u, 0x9FCD53C0u, 0x4B79E800u, 0xB209DF07u, 0x66BD64C7u,
    0xC4444A4Eu, 0x10F0F18Eu, 0xE980C689u, 0x3D347D49u, 0x93E83C1Au, 0x475C87DAu,
    0xBE2CB0DDu, 0x6A980B1Du, 0xC8612594u, 0x1CD59E54u, 0xE5A5A953u, 0x31111293u,
    0x24FA0F06u, 0xF04EB4C6u, 0x093E83C1u, 0xDD8A3801u, 0x7F731688u, 0xABC7AD48u,
    0x52B79A4Fu, 0x8603218Fu, 0x7961A165u, 0xADD51AA5u, 0x54A52DA2u, 0x80119662u,
    0x22E8B8EBu, 0xF65C032Bu, 0x0F2C342Cu, 0xDB988FECu, 0xCE739279u, 0x1AC729B9u,
    0xE3B71EBEu, 0x3703A57Eu, 0x95FA8BF7u, 0x414E3037u, 0xB83E0730u, 0x6C8ABCF0u,
    0x612B7ED1u, 0xB59FC511u, 0x4CEFF216u, 0x985B49D6u, 0x3AA2675Fu, 0xEE16DC9Fu,
    0x1766EB98u, 0xC3D25058u, 0xD6394DCDu, 0x028DF60Du, 0xFBFDC10Au, 0x2F497ACAu,
    0x8DB05443u, 0x5904EF83u, 0xA074D884u, 0x74C06344u, 0x8BA2E3AEu, 0x5F16586Eu,
    0xA6666F69u, 0x72D2D4A9u, 0xD02BFA20u, 0x049F41E0u, 0xFDEF76E7u, 0x295BCD27u,
    0x3CB0D0B2u, 0xE8046B72u, 0x11745C75u, 0xC5C0E7B5u, 0x6739C93Cu, 0xB38D72FCu,
    0x4AFD45FBu, 0x9E49FE3Bu, 0x3095BF68u, 0xE42104A8u, 0x1D5133AFu, 0xC9E5886Fu,
    0x6B1CA6E6u, 0xBFA81D26u, 0x46D82A21u, 0x926C91E1u, 0x87878C74u, 0x533337B4u,
    0xAA4300B3u, 0x7EF7BB73u, 0xDC0E95FAu, 0x08BA2E3Au, 0xF1CA193Du, 0x257EA2FDu,
    0xDA1C2217u, 0x0EA899D7u, 0xF7D8AED0u, 0x236C1510u, 0x81953B99u, 0x55218059u,
    0xAC51B75Eu, 0x78E50C9Eu, 0x6D0E110Bu, 0xB9BAAACBu, 0x40CA9DCCu, 0x947E260Cu,
    0x36870885u, 0xE233B345u, 0x1B438442u, 0xCFF73F82u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbShardGrid { float min[3]; float max[3]; uint32_t id; };
class ShardGrid {
public:
    explicit ShardGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGrid* b) {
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
    struct Item { uint64_t k; const AabbShardGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGrid& a, const AabbShardGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbProbeGrid { float min[3]; float max[3]; uint32_t id; };
class ProbeGrid {
public:
    explicit ProbeGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGrid* b) {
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
    struct Item { uint64_t k; const AabbProbeGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGrid& a, const AabbProbeGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// BucketGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBucketGrid { float min[3]; float max[3]; uint32_t id; };
class BucketGrid {
public:
    explicit BucketGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGrid* b) {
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
    struct Item { uint64_t k; const AabbBucketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGrid& a, const AabbBucketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
