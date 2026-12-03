// src/physics/broadphase/glyph_set_0416.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <new>
#include <cstdlib>
#include <thread>
#include <cstddef>
#include <array>
#include <string>
#include <mutex>
#include <functional>
#include "ath/core/cursor_index_0ab1.h"

namespace ath::physics {

static constexpr const char* kBuild_0416 = "41.30-beta";

// VoiceGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbVoiceGrid { float min[3]; float max[3]; uint32_t id; };
class VoiceGrid {
public:
    explicit VoiceGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGrid* b) {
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
    struct Item { uint64_t k; const AabbVoiceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGrid& a, const AabbVoiceGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbChannelGrid { float min[3]; float max[3]; uint32_t id; };
class ChannelGrid {
public:
    explicit ChannelGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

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

// InputTable: reflected CRC table for polynomial 0x310E2CD3.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x205DB233u, 0x22A73DC1u, 0x02FA8FF2u, 0x27522225u, 0x070F9016u,
    0x05F51FE4u, 0x25A8ADD7u, 0x2CB81DEDu, 0x0CE5AFDEu, 0x0E1F202Cu, 0x2E42921Fu,
    0x0BEA3FC8u, 0x2BB78DFBu, 0x294D0209u, 0x0910B03Au, 0x3B6C627Du, 0x1B31D04Eu,
    0x19CB5FBCu, 0x3996ED8Fu, 0x1C3E4058u, 0x3C63F26Bu, 0x3E997D99u, 0x1EC4CFAAu,
    0x17D47F90u, 0x3789CDA3u, 0x35734251u, 0x152EF062u, 0x30865DB5u, 0x10DBEF86u,
    0x12216074u, 0x327CD247u, 0x14C49D5Du, 0x34992F6Eu, 0x3663A09Cu, 0x163E12AFu,
    0x3396BF78u, 0x13CB0D4Bu, 0x113182B9u, 0x316C308Au, 0x387C80B0u, 0x18213283u,
    0x1ADBBD71u, 0x3A860F42u, 0x1F2EA295u, 0x3F7310A6u, 0x3D899F54u, 0x1DD42D67u,
    0x2FA8FF20u, 0x0FF54D13u, 0x0D0FC2E1u, 0x2D5270D2u, 0x08FADD05u, 0x28A76F36u,
    0x2A5DE0C4u, 0x0A0052F7u, 0x0310E2CDu, 0x234D50FEu, 0x21B7DF0Cu, 0x01EA6D3Fu,
    0x2442C0E8u, 0x041F72DBu, 0x06E5FD29u, 0x26B84F1Au, 0x29893ABAu, 0x09D48889u,
    0x0B2E077Bu, 0x2B73B548u, 0x0EDB189Fu, 0x2E86AAACu, 0x2C7C255Eu, 0x0C21976Du,
    0x05312757u, 0x256C9564u, 0x27961A96u, 0x07CBA8A5u, 0x22630572u, 0x023EB741u,
    0x00C438B3u, 0x20998A80u, 0x12E558C7u, 0x32B8EAF4u, 0x30426506u, 0x101FD735u,
    0x35B77AE2u, 0x15EAC8D1u, 0x17104723u, 0x374DF510u, 0x3E5D452Au, 0x1E00F719u,
    0x1CFA78EBu, 0x3CA7CAD8u, 0x190F670Fu, 0x3952D53Cu, 0x3BA85ACEu, 0x1BF5E8FDu,
    0x3D4DA7E7u, 0x1D1015D4u, 0x1FEA9A26u, 0x3FB72815u, 0x1A1F85C2u, 0x3A4237F1u,
    0x38B8B803u, 0x18E50A30u, 0x11F5BA0Au, 0x31A80839u, 0x335287CBu, 0x130F35F8u,
    0x36A7982Fu, 0x16FA2A1Cu, 0x1400A5EEu, 0x345D17DDu, 0x0621C59Au, 0x267C77A9u,
    0x2486F85Bu, 0x04DB4A68u, 0x2173E7BFu, 0x012E558Cu, 0x03D4DA7Eu, 0x2389684Du,
    0x2A99D877u, 0x0AC46A44u, 0x083EE5B6u, 0x28635785u, 0x0DCBFA52u, 0x2D964861u,
    0x2F6CC793u, 0x0F3175A0u, 0x310E2CD3u, 0x11539EE0u, 0x13A91112u, 0x33F4A321u,
    0x165C0EF6u, 0x3601BCC5u, 0x34FB3337u, 0x14A68104u, 0x1DB6313Eu, 0x3DEB830Du,
    0x3F110CFFu, 0x1F4CBECCu, 0x3AE4131Bu, 0x1AB9A128u, 0x18432EDAu, 0x381E9CE9u,
    0x0A624EAEu, 0x2A3FFC9Du, 0x28C5736Fu, 0x0898C15Cu, 0x2D306C8Bu, 0x0D6DDEB8u,
    0x0F97514Au, 0x2FCAE379u, 0x26DA5343u, 0x0687E170u, 0x047D6E82u, 0x2420DCB1u,
    0x01887166u, 0x21D5C355u, 0x232F4CA7u, 0x0372FE94u, 0x25CAB18Eu, 0x059703BDu,
    0x076D8C4Fu, 0x27303E7Cu, 0x029893ABu, 0x22C52198u, 0x203FAE6Au, 0x00621C59u,
    0x0972AC63u, 0x292F1E50u, 0x2BD591A2u, 0x0B882391u, 0x2E208E46u, 0x0E7D3C75u,
    0x0C87B387u, 0x2CDA01B4u, 0x1EA6D3F3u, 0x3EFB61C0u, 0x3C01EE32u, 0x1C5C5C01u,
    0x39F4F1D6u, 0x19A943E5u, 0x1B53CC17u, 0x3B0E7E24u, 0x321ECE1Eu, 0x12437C2Du,
    0x10B9F3DFu, 0x30E441ECu, 0x154CEC3Bu, 0x35115E08u, 0x37EBD1FAu, 0x17B663C9u,
    0x18871669u, 0x38DAA45Au, 0x3A202BA8u, 0x1A7D999Bu, 0x3FD5344Cu, 0x1F88867Fu,
    0x1D72098Du, 0x3D2FBBBEu, 0x343F0B84u, 0x1462B9B7u, 0x16983645u, 0x36C58476u,
    0x136D29A1u, 0x33309B92u, 0x31CA1460u, 0x1197A653u, 0x23EB7414u, 0x03B6C627u,
    0x014C49D5u, 0x2111FBE6u, 0x04B95631u, 0x24E4E402u, 0x261E6BF0u, 0x0643D9C3u,
    0x0F5369F9u, 0x2F0EDBCAu, 0x2DF45438u, 0x0DA9E60Bu, 0x28014BDCu, 0x085CF9EFu,
    0x0AA6761Du, 0x2AFBC42Eu, 0x0C438B34u, 0x2C1E3907u, 0x2EE4B6F5u, 0x0EB904C6u,
    0x2B11A911u, 0x0B4C1B22u, 0x09B694D0u, 0x29EB26E3u, 0x20FB96D9u, 0x00A624EAu,
    0x025CAB18u, 0x2201192Bu, 0x07A9B4FCu, 0x27F406CFu, 0x250E893Du, 0x05533B0Eu,
    0x372FE949u, 0x17725B7Au, 0x1588D488u, 0x35D566BBu, 0x107DCB6Cu, 0x3020795Fu,
    0x32DAF6ADu, 0x1287449Eu, 0x1B97F4A4u, 0x3BCA4697u, 0x3930C965u, 0x196D7B56u,
    0x3CC5D681u, 0x1C9864B2u, 0x1E62EB40u, 0x3E3F5973u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryVecOrdered: 3-component vector helpers.
struct EntryVecOrdered { float x, y, z; };
inline EntryVecOrdered operator+(EntryVecOrdered a, EntryVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecOrdered operator-(EntryVecOrdered a, EntryVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecOrdered operator*(EntryVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecOrdered a, EntryVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecOrdered cross(EntryVecOrdered a, EntryVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EntryVecOrdered normalize(EntryVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecOrdered{0, 0, 0}; }
inline EntryVecOrdered lerp(EntryVecOrdered a, EntryVecOrdered b, float t) { return a + (b - a) * t; }

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// TokenGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbTokenGrid { float min[3]; float max[3]; uint32_t id; };
class TokenGrid {
public:
    explicit TokenGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTokenGrid* b) {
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
    struct Item { uint64_t k; const AabbTokenGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTokenGrid& a, const AabbTokenGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanGridEx: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSpanGridEx { float min[3]; float max[3]; uint32_t id; };
class SpanGridEx {
public:
    explicit SpanGridEx(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridEx* b) {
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
    struct Item { uint64_t k; const AabbSpanGridEx* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridEx& a, const AabbSpanGridEx& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// IslandGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbIslandGrid { float min[3]; float max[3]; uint32_t id; };
class IslandGrid {
public:
    explicit IslandGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbIslandGrid* b) {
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
    struct Item { uint64_t k; const AabbIslandGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbIslandGrid& a, const AabbIslandGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchGridShared: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBatchGridShared { float min[3]; float max[3]; uint32_t id; };
class BatchGridShared {
public:
    explicit BatchGridShared(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGridShared* b) {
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
    struct Item { uint64_t k; const AabbBatchGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGridShared& a, const AabbBatchGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
