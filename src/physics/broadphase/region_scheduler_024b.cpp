// src/physics/broadphase/region_scheduler_024b.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <array>
#include <cstdlib>
#include <thread>
#include <atomic>
#include <vector>
#include <functional>
#include <string>
#include <new>
#include "ath/render/contact_registry_0828.h"
#include "ath/core/pixel_reader_0225.h"

namespace ath::physics {

static constexpr const char* kBuild_024b = "41.30-beta";

// EntryVecLocal: 3-component vector helpers.
struct EntryVecLocal { float x, y, z; };
inline EntryVecLocal operator+(EntryVecLocal a, EntryVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecLocal operator-(EntryVecLocal a, EntryVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecLocal operator*(EntryVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecLocal a, EntryVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecLocal cross(EntryVecLocal a, EntryVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecLocal a) { return std::sqrt(dot(a, a)); }
inline EntryVecLocal normalize(EntryVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecLocal{0, 0, 0}; }
inline EntryVecLocal lerp(EntryVecLocal a, EntryVecLocal b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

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

enum class NodeKindOrdered : uint16_t {
    Locked = 0,
    Pending = 2,
    OneShot = 3,
    Late = 4,
    Culled = 5,
    Reliable = 10,
    Acked = 24,
    Sensor = 28,
    Visible = 32,
    Predicted = 9,
    Evicted = 11,
    Lost = 44,
    Draining = 12
};
inline const char* toString(NodeKindOrdered v) {
    switch (v) {
        case NodeKindOrdered::Locked: return "Locked";
        case NodeKindOrdered::Pending: return "Pending";
        case NodeKindOrdered::OneShot: return "OneShot";
        case NodeKindOrdered::Late: return "Late";
        case NodeKindOrdered::Culled: return "Culled";
        case NodeKindOrdered::Reliable: return "Reliable";
        case NodeKindOrdered::Acked: return "Acked";
        case NodeKindOrdered::Sensor: return "Sensor";
        case NodeKindOrdered::Visible: return "Visible";
        case NodeKindOrdered::Predicted: return "Predicted";
        case NodeKindOrdered::Evicted: return "Evicted";
        case NodeKindOrdered::Lost: return "Lost";
        case NodeKindOrdered::Draining: return "Draining";
    }
    return "?";
}

// ChunkVecLinear: 3-component vector helpers.
struct ChunkVecLinear { float x, y, z; };
inline ChunkVecLinear operator+(ChunkVecLinear a, ChunkVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecLinear operator-(ChunkVecLinear a, ChunkVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecLinear operator*(ChunkVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecLinear a, ChunkVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecLinear cross(ChunkVecLinear a, ChunkVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecLinear a) { return std::sqrt(dot(a, a)); }
inline ChunkVecLinear normalize(ChunkVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecLinear{0, 0, 0}; }
inline ChunkVecLinear lerp(ChunkVecLinear a, ChunkVecLinear b, float t) { return a + (b - a) * t; }

// LaneTable: reflected CRC table for polynomial 0xA9AB790D.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0xFBC66555u, 0xA4DA38B1u, 0x5F1C5DE4u, 0x1AE28379u, 0xE124E62Cu,
    0xBE38BBC8u, 0x45FEDE9Du, 0x35C506F2u, 0xCE0363A7u, 0x911F3E43u, 0x6AD95B16u,
    0x2F27858Bu, 0xD4E1E0DEu, 0x8BFDBD3Au, 0x703BD86Fu, 0x6B8A0DE4u, 0x904C68B1u,
    0xCF503555u, 0x34965000u, 0x71688E9Du, 0x8AAEEBC8u, 0xD5B2B62Cu, 0x2E74D379u,
    0x5E4F0B16u, 0xA5896E43u, 0xFA9533A7u, 0x015356F2u, 0x44AD886Fu, 0xBF6BED3Au,
    0xE077B0DEu, 0x1BB1D58Bu, 0xD7141BC8u, 0x2CD27E9Du, 0x73CE2379u, 0x8808462Cu,
    0xCDF698B1u, 0x3630FDE4u, 0x692CA000u, 0x92EAC555u, 0xE2D11D3Au, 0x1917786Fu,
    0x460B258Bu, 0xBDCD40DEu, 0xF8339E43u, 0x03F5FB16u, 0x5CE9A6F2u, 0xA72FC3A7u,
    0xBC9E162Cu, 0x47587379u, 0x18442E9Du, 0xE3824BC8u, 0xA67C9555u, 0x5DBAF000u,
    0x02A6ADE4u, 0xF960C8B1u, 0x895B10DEu, 0x729D758Bu, 0x2D81286Fu, 0xD6474D3Au,
    0x93B993A7u, 0x687FF6F2u, 0x3763AB16u, 0xCCA5CE43u, 0xFD7EC58Bu, 0x06B8A0DEu,
    0x59A4FD3Au, 0xA262986Fu, 0xE79C46F2u, 0x1C5A23A7u, 0x43467E43u, 0xB8801B16u,
    0xC8BBC379u, 0x337DA62Cu, 0x6C61FBC8u, 0x97A79E9Du, 0xD2594000u, 0x299F2555u,
    0x768378B1u, 0x8D451DE4u, 0x96F4C86Fu, 0x6D32AD3Au, 0x322EF0DEu, 0xC9E8958Bu,
    0x8C164B16u, 0x77D02E43u, 0x28CC73A7u, 0xD30A16F2u, 0xA331CE9Du, 0x58F7ABC8u,
    0x07EBF62Cu, 0xFC2D9379u, 0xB9D34DE4u, 0x421528B1u, 0x1D097555u, 0xE6CF1000u,
    0x2A6ADE43u, 0xD1ACBB16u, 0x8EB0E6F2u, 0x757683A7u, 0x30885D3Au, 0xCB4E386Fu,
    0x9452658Bu, 0x6F9400DEu, 0x1FAFD8B1u, 0xE469BDE4u, 0xBB75E000u, 0x40B38555u,
    0x054D5BC8u, 0xFE8B3E9Du, 0xA1976379u, 0x5A51062Cu, 0x41E0D3A7u, 0xBA26B6F2u,
    0xE53AEB16u, 0x1EFC8E43u, 0x5B0250DEu, 0xA0C4358Bu, 0xFFD8686Fu, 0x041E0D3Au,
    0x7425D555u, 0x8FE3B000u, 0xD0FFEDE4u, 0x2B3988B1u, 0x6EC7562Cu, 0x95013379u,
    0xCA1D6E9Du, 0x31DB0BC8u, 0xA9AB790Du, 0x526D1C58u, 0x0D7141BCu, 0xF6B724E9u,
    0xB349FA74u, 0x488F9F21u, 0x1793C2C5u, 0xEC55A790u, 0x9C6E7FFFu, 0x67A81AAAu,
    0x38B4474Eu, 0xC372221Bu, 0x868CFC86u, 0x7D4A99D3u, 0x2256C437u, 0xD990A162u,
    0xC22174E9u, 0x39E711BCu, 0x66FB4C58u, 0x9D3D290Du, 0xD8C3F790u, 0x230592C5u,
    0x7C19CF21u, 0x87DFAA74u, 0xF7E4721Bu, 0x0C22174Eu, 0x533E4AAAu, 0xA8F82FFFu,
    0xED06F162u, 0x16C09437u, 0x49DCC9D3u, 0xB21AAC86u, 0x7EBF62C5u, 0x85790790u,
    0xDA655A74u, 0x21A33F21u, 0x645DE1BCu, 0x9F9B84E9u, 0xC087D90Du, 0x3B41BC58u,
    0x4B7A6437u, 0xB0BC0162u, 0xEFA05C86u, 0x146639D3u, 0x5198E74Eu, 0xAA5E821Bu,
    0xF542DFFFu, 0x0E84BAAAu, 0x15356F21u, 0xEEF30A74u, 0xB1EF5790u, 0x4A2932C5u,
    0x0FD7EC58u, 0xF411890Du, 0xAB0DD4E9u, 0x50CBB1BCu, 0x20F069D3u, 0xDB360C86u,
    0x842A5162u, 0x7FEC3437u, 0x3A12EAAAu, 0xC1D48FFFu, 0x9EC8D21Bu, 0x650EB74Eu,
    0x54D5BC86u, 0xAF13D9D3u, 0xF00F8437u, 0x0BC9E162u, 0x4E373FFFu, 0xB5F15AAAu,
    0xEAED074Eu, 0x112B621Bu, 0x6110BA74u, 0x9AD6DF21u, 0xC5CA82C5u, 0x3E0CE790u,
    0x7BF2390Du, 0x80345C58u, 0xDF2801BCu, 0x24EE64E9u, 0x3F5FB162u, 0xC499D437u,
    0x9B8589D3u, 0x6043EC86u, 0x25BD321Bu, 0xDE7B574Eu, 0x81670AAAu, 0x7AA16FFFu,
    0x0A9AB790u, 0xF15CD2C5u, 0xAE408F21u, 0x5586EA74u, 0x107834E9u, 0xEBBE51BCu,
    0xB4A20C58u, 0x4F64690Du, 0x83C1A74Eu, 0x7807C21Bu, 0x271B9FFFu, 0xDCDDFAAAu,
    0x99232437u, 0x62E54162u, 0x3DF91C86u, 0xC63F79D3u, 0xB604A1BCu, 0x4DC2C4E9u,
    0x12DE990Du, 0xE918FC58u, 0xACE622C5u, 0x57204790u, 0x083C1A74u, 0xF3FA7F21u,
    0xE84BAAAAu, 0x138DCFFFu, 0x4C91921Bu, 0xB757F74Eu, 0xF2A929D3u, 0x096F4C86u,
    0x56731162u, 0xADB57437u, 0xDD8EAC58u, 0x2648C90Du, 0x795494E9u, 0x8292F1BCu,
    0xC76C2F21u, 0x3CAA4A74u, 0x63B61790u, 0x987072C5u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelVecSparse: 3-component vector helpers.
struct PixelVecSparse { float x, y, z; };
inline PixelVecSparse operator+(PixelVecSparse a, PixelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecSparse operator-(PixelVecSparse a, PixelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecSparse operator*(PixelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecSparse a, PixelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecSparse cross(PixelVecSparse a, PixelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecSparse a) { return std::sqrt(dot(a, a)); }
inline PixelVecSparse normalize(PixelVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecSparse{0, 0, 0}; }
inline PixelVecSparse lerp(PixelVecSparse a, PixelVecSparse b, float t) { return a + (b - a) * t; }

// FrameVecLocal: 3-component vector helpers.
struct FrameVecLocal { float x, y, z; };
inline FrameVecLocal operator+(FrameVecLocal a, FrameVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLocal operator-(FrameVecLocal a, FrameVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLocal operator*(FrameVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLocal a, FrameVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLocal cross(FrameVecLocal a, FrameVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLocal a) { return std::sqrt(dot(a, a)); }
inline FrameVecLocal normalize(FrameVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecLocal{0, 0, 0}; }
inline FrameVecLocal lerp(FrameVecLocal a, FrameVecLocal b, float t) { return a + (b - a) * t; }

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// CellGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbCellGrid { float min[3]; float max[3]; uint32_t id; };
class CellGrid {
public:
    explicit CellGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGrid* b) {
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
    struct Item { uint64_t k; const AabbCellGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGrid& a, const AabbCellGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ShardVecSparse: 3-component vector helpers.
struct ShardVecSparse { float x, y, z; };
inline ShardVecSparse operator+(ShardVecSparse a, ShardVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecSparse operator-(ShardVecSparse a, ShardVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecSparse operator*(ShardVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecSparse a, ShardVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecSparse cross(ShardVecSparse a, ShardVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecSparse a) { return std::sqrt(dot(a, a)); }
inline ShardVecSparse normalize(ShardVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecSparse{0, 0, 0}; }
inline ShardVecSparse lerp(ShardVecSparse a, ShardVecSparse b, float t) { return a + (b - a) * t; }

// ContactGridMt: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbContactGridMt { float min[3]; float max[3]; uint32_t id; };
class ContactGridMt {
public:
    explicit ContactGridMt(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbContactGridMt* b) {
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
    struct Item { uint64_t k; const AabbContactGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbContactGridMt& a, const AabbContactGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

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

// AnchorGridSparse: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbAnchorGridSparse { float min[3]; float max[3]; uint32_t id; };
class AnchorGridSparse {
public:
    explicit AnchorGridSparse(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGridSparse* b) {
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
    struct Item { uint64_t k; const AabbAnchorGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGridSparse& a, const AabbAnchorGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
