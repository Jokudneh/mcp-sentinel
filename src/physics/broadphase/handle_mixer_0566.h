// src/physics/broadphase/handle_mixer_0566.h
// ath engine 41.30-beta -- physics/broadphase
#pragma once
#include <condition_variable>
#include <array>
#include <functional>
#include <cstring>
#include <cstddef>
#include <vector>
#include <new>
#include <cmath>
#include <atomic>
#include <mutex>

namespace ath::physics {

static constexpr const char* kBuild_0566 = "41.30-beta";

// ShardVecEx: 3-component vector helpers.
struct ShardVecEx { float x, y, z; };
inline ShardVecEx operator+(ShardVecEx a, ShardVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecEx operator-(ShardVecEx a, ShardVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecEx operator*(ShardVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecEx a, ShardVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecEx cross(ShardVecEx a, ShardVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecEx a) { return std::sqrt(dot(a, a)); }
inline ShardVecEx normalize(ShardVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecEx{0, 0, 0}; }
inline ShardVecEx lerp(ShardVecEx a, ShardVecEx b, float t) { return a + (b - a) * t; }

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

// ChunkGridLinear: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbChunkGridLinear { float min[3]; float max[3]; uint32_t id; };
class ChunkGridLinear {
public:
    explicit ChunkGridLinear(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridLinear* b) {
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
    struct Item { uint64_t k; const AabbChunkGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridLinear& a, const AabbChunkGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FenceSinkFast: ring of formatted log records; oldest overwritten when full.
class FenceSinkFast {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

// ProbeVecDense: 3-component vector helpers.
struct ProbeVecDense { float x, y, z; };
inline ProbeVecDense operator+(ProbeVecDense a, ProbeVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecDense operator-(ProbeVecDense a, ProbeVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecDense operator*(ProbeVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecDense a, ProbeVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecDense cross(ProbeVecDense a, ProbeVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecDense a) { return std::sqrt(dot(a, a)); }
inline ProbeVecDense normalize(ProbeVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecDense{0, 0, 0}; }
inline ProbeVecDense lerp(ProbeVecDense a, ProbeVecDense b, float t) { return a + (b - a) * t; }

// EntryGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbEntryGrid { float min[3]; float max[3]; uint32_t id; };
class EntryGrid {
public:
    explicit EntryGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEntryGrid* b) {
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
    struct Item { uint64_t k; const AabbEntryGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEntryGrid& a, const AabbEntryGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// GlyphGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbGlyphGrid { float min[3]; float max[3]; uint32_t id; };
class GlyphGrid {
public:
    explicit GlyphGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbGlyphGrid* b) {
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
    struct Item { uint64_t k; const AabbGlyphGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbGlyphGrid& a, const AabbGlyphGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PacketVecStable: 3-component vector helpers.
struct PacketVecStable { float x, y, z; };
inline PacketVecStable operator+(PacketVecStable a, PacketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecStable operator-(PacketVecStable a, PacketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecStable operator*(PacketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecStable a, PacketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecStable cross(PacketVecStable a, PacketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecStable a) { return std::sqrt(dot(a, a)); }
inline PacketVecStable normalize(PacketVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecStable{0, 0, 0}; }
inline PacketVecStable lerp(PacketVecStable a, PacketVecStable b, float t) { return a + (b - a) * t; }

// ShardTable: reflected CRC table for polynomial 0x3968B6EF.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x37A5E8E2u, 0x1D9ABC1Bu, 0x2A3F54F9u, 0x3B357836u, 0x0C9090D4u,
    0x26AFC42Du, 0x110A2CCFu, 0x04BB9DB3u, 0x331E7551u, 0x192121A8u, 0x2E84C94Au,
    0x3F8EE585u, 0x082B0D67u, 0x2214599Eu, 0x15B1B17Cu, 0x09773B66u, 0x3ED2D384u,
    0x14ED877Du, 0x23486F9Fu, 0x32424350u, 0x05E7ABB2u, 0x2FD8FF4Bu, 0x187D17A9u,
    0x0DCCA6D5u, 0x3A694E37u, 0x10561ACEu, 0x27F3F22Cu, 0x36F9DEE3u, 0x015C3601u,
    0x2B6362F8u, 0x1CC68A1Au, 0x12EE76CCu, 0x254B9E2Eu, 0x0F74CAD7u, 0x38D12235u,
    0x29DB0EFAu, 0x1E7EE618u, 0x3441B2E1u, 0x03E45A03u, 0x1655EB7Fu, 0x21F0039Du,
    0x0BCF5764u, 0x3C6ABF86u, 0x2D609349u, 0x1AC57BABu, 0x30FA2F52u, 0x075FC7B0u,
    0x1B994DAAu, 0x2C3CA548u, 0x0603F1B1u, 0x31A61953u, 0x20AC359Cu, 0x1709DD7Eu,
    0x3D368987u, 0x0A936165u, 0x1F22D019u, 0x288738FBu, 0x02B86C02u, 0x351D84E0u,
    0x2417A82Fu, 0x13B240CDu, 0x398D1434u, 0x0E28FCD6u, 0x25DCED98u, 0x1279057Au,
    0x38465183u, 0x0FE3B961u, 0x1EE995AEu, 0x294C7D4Cu, 0x037329B5u, 0x34D6C157u,
    0x2167702Bu, 0x16C298C9u, 0x3CFDCC30u, 0x0B5824D2u, 0x1A52081Du, 0x2DF7E0FFu,
    0x07C8B406u, 0x306D5CE4u, 0x2CABD6FEu, 0x1B0E3E1Cu, 0x31316AE5u, 0x06948207u,
    0x179EAEC8u, 0x203B462Au, 0x0A0412D3u, 0x3DA1FA31u, 0x28104B4Du, 0x1FB5A3AFu,
    0x358AF756u, 0x022F1FB4u, 0x1325337Bu, 0x2480DB99u, 0x0EBF8F60u, 0x391A6782u,
    0x37329B54u, 0x009773B6u, 0x2AA8274Fu, 0x1D0DCFADu, 0x0C07E362u, 0x3BA20B80u,
    0x119D5F79u, 0x2638B79Bu, 0x338906E7u, 0x042CEE05u, 0x2E13BAFCu, 0x19B6521Eu,
    0x08BC7ED1u, 0x3F199633u, 0x1526C2CAu, 0x22832A28u, 0x3E45A032u, 0x09E048D0u,
    0x23DF1C29u, 0x147AF4CBu, 0x0570D804u, 0x32D530E6u, 0x18EA641Fu, 0x2F4F8CFDu,
    0x3AFE3D81u, 0x0D5BD563u, 0x2764819Au, 0x10C16978u, 0x01CB45B7u, 0x366EAD55u,
    0x1C51F9ACu, 0x2BF4114Eu, 0x3968B6EFu, 0x0ECD5E0Du, 0x24F20AF4u, 0x1357E216u,
    0x025DCED9u, 0x35F8263Bu, 0x1FC772C2u, 0x28629A20u, 0x3DD32B5Cu, 0x0A76C3BEu,
    0x20499747u, 0x17EC7FA5u, 0x06E6536Au, 0x3143BB88u, 0x1B7CEF71u, 0x2CD90793u,
    0x301F8D89u, 0x07BA656Bu, 0x2D853192u, 0x1A20D970u, 0x0B2AF5BFu, 0x3C8F1D5Du,
    0x16B049A4u, 0x2115A146u, 0x34A4103Au, 0x0301F8D8u, 0x293EAC21u, 0x1E9B44C3u,
    0x0F91680Cu, 0x383480EEu, 0x120BD417u, 0x25AE3CF5u, 0x2B86C023u, 0x1C2328C1u,
    0x361C7C38u, 0x01B994DAu, 0x10B3B815u, 0x271650F7u, 0x0D29040Eu, 0x3A8CECECu,
    0x2F3D5D90u, 0x1898B572u, 0x32A7E18Bu, 0x05020969u, 0x140825A6u, 0x23ADCD44u,
    0x099299BDu, 0x3E37715Fu, 0x22F1FB45u, 0x155413A7u, 0x3F6B475Eu, 0x08CEAFBCu,
    0x19C48373u, 0x2E616B91u, 0x045E3F68u, 0x33FBD78Au, 0x264A66F6u, 0x11EF8E14u,
    0x3BD0DAEDu, 0x0C75320Fu, 0x1D7F1EC0u, 0x2ADAF622u, 0x00E5A2DBu, 0x37404A39u,
    0x1CB45B77u, 0x2B11B395u, 0x012EE76Cu, 0x368B0F8Eu, 0x27812341u, 0x1024CBA3u,
    0x3A1B9F5Au, 0x0DBE77B8u, 0x180FC6C4u, 0x2FAA2E26u, 0x05957ADFu, 0x3230923Du,
    0x233ABEF2u, 0x149F5610u, 0x3EA002E9u, 0x0905EA0Bu, 0x15C36011u, 0x226688F3u,
    0x0859DC0Au, 0x3FFC34E8u, 0x2EF61827u, 0x1953F0C5u, 0x336CA43Cu, 0x04C94CDEu,
    0x1178FDA2u, 0x26DD1540u, 0x0CE241B9u, 0x3B47A95Bu, 0x2A4D8594u, 0x1DE86D76u,
    0x37D7398Fu, 0x0072D16Du, 0x0E5A2DBBu, 0x39FFC559u, 0x13C091A0u, 0x24657942u,
    0x356F558Du, 0x02CABD6Fu, 0x28F5E996u, 0x1F500174u, 0x0AE1B008u, 0x3D4458EAu,
    0x177B0C13u, 0x20DEE4F1u, 0x31D4C83Eu, 0x067120DCu, 0x2C4E7425u, 0x1BEB9CC7u,
    0x072D16DDu, 0x3088FE3Fu, 0x1AB7AAC6u, 0x2D124224u, 0x3C186EEBu, 0x0BBD8609u,
    0x2182D2F0u, 0x16273A12u, 0x03968B6Eu, 0x3433638Cu, 0x1E0C3775u, 0x29A9DF97u,
    0x38A3F358u, 0x0F061BBAu, 0x25394F43u, 0x129CA7A1u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionVecLocal: 3-component vector helpers.
struct RegionVecLocal { float x, y, z; };
inline RegionVecLocal operator+(RegionVecLocal a, RegionVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLocal operator-(RegionVecLocal a, RegionVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLocal operator*(RegionVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLocal a, RegionVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLocal cross(RegionVecLocal a, RegionVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLocal a) { return std::sqrt(dot(a, a)); }
inline RegionVecLocal normalize(RegionVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecLocal{0, 0, 0}; }
inline RegionVecLocal lerp(RegionVecLocal a, RegionVecLocal b, float t) { return a + (b - a) * t; }

// TicketGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbTicketGrid { float min[3]; float max[3]; uint32_t id; };
class TicketGrid {
public:
    explicit TicketGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

// NodeGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbNodeGrid { float min[3]; float max[3]; uint32_t id; };
class NodeGrid {
public:
    explicit NodeGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbNodeGrid* b) {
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
    struct Item { uint64_t k; const AabbNodeGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbNodeGrid& a, const AabbNodeGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ContactVecMt: 3-component vector helpers.
struct ContactVecMt { float x, y, z; };
inline ContactVecMt operator+(ContactVecMt a, ContactVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecMt operator-(ContactVecMt a, ContactVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecMt operator*(ContactVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecMt a, ContactVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecMt cross(ContactVecMt a, ContactVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecMt a) { return std::sqrt(dot(a, a)); }
inline ContactVecMt normalize(ContactVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecMt{0, 0, 0}; }
inline ContactVecMt lerp(ContactVecMt a, ContactVecMt b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x95B6E2DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8DA899DDu; k = (k << 16) | (k >> 16); k *= 0xFBDB944Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x030C415Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8DA899DDu; t = (t << 16) | (t >> 16); t *= 0xFBDB944Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

} // namespace ath::physics
