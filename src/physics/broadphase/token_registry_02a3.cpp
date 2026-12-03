// src/physics/broadphase/token_registry_02a3.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <atomic>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_02a3 = "41.30-beta";

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// BucketGridDense: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBucketGridDense { float min[3]; float max[3]; uint32_t id; };
class BucketGridDense {
public:
    explicit BucketGridDense(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGridDense* b) {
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
    struct Item { uint64_t k; const AabbBucketGridDense* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGridDense& a, const AabbBucketGridDense& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x652F17FDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3379C4E1u; k = (k << 12) | (k >> 20); k *= 0xC2200589u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2458E34Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3379C4E1u; t = (t << 12) | (t >> 20); t *= 0xC2200589u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorGridFast: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbAnchorGridFast { float min[3]; float max[3]; uint32_t id; };
class AnchorGridFast {
public:
    explicit AnchorGridFast(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGridFast* b) {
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
    struct Item { uint64_t k; const AabbAnchorGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGridFast& a, const AabbAnchorGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// InputTableOrdered: reflected CRC table for polynomial 0x5046FBB7.
static const uint32_t kInputTableOrdered[256] = {
    0x00000000u, 0x738CCF03u, 0x47946969u, 0x3418A66Au, 0x2FA525BDu, 0x5C29EABEu,
    0x68314CD4u, 0x1BBD83D7u, 0x5F4A4B7Au, 0x2CC68479u, 0x18DE2213u, 0x6B52ED10u,
    0x70EF6EC7u, 0x0363A1C4u, 0x377B07AEu, 0x44F7C8ADu, 0x1E19619Bu, 0x6D95AE98u,
    0x598D08F2u, 0x2A01C7F1u, 0x31BC4426u, 0x42308B25u, 0x76282D4Fu, 0x05A4E24Cu,
    0x41532AE1u, 0x32DFE5E2u, 0x06C74388u, 0x754B8C8Bu, 0x6EF60F5Cu, 0x1D7AC05Fu,
    0x29626635u, 0x5AEEA936u, 0x3C32C336u, 0x4FBE0C35u, 0x7BA6AA5Fu, 0x082A655Cu,
    0x1397E68Bu, 0x601B2988u, 0x54038FE2u, 0x278F40E1u, 0x6378884Cu, 0x10F4474Fu,
    0x24ECE125u, 0x57602E26u, 0x4CDDADF1u, 0x3F5162F2u, 0x0B49C498u, 0x78C50B9Bu,
    0x222BA2ADu, 0x51A76DAEu, 0x65BFCBC4u, 0x163304C7u, 0x0D8E8710u, 0x7E024813u,
    0x4A1AEE79u, 0x3996217Au, 0x7D61E9D7u, 0x0EED26D4u, 0x3AF580BEu, 0x49794FBDu,
    0x52C4CC6Au, 0x21480369u, 0x1550A503u, 0x66DC6A00u, 0x7865866Cu, 0x0BE9496Fu,
    0x3FF1EF05u, 0x4C7D2006u, 0x57C0A3D1u, 0x244C6CD2u, 0x1054CAB8u, 0x63D805BBu,
    0x272FCD16u, 0x54A30215u, 0x60BBA47Fu, 0x13376B7Cu, 0x088AE8ABu, 0x7B0627A8u,
    0x4F1E81C2u, 0x3C924EC1u, 0x667CE7F7u, 0x15F028F4u, 0x21E88E9Eu, 0x5264419Du,
    0x49D9C24Au, 0x3A550D49u, 0x0E4DAB23u, 0x7DC16420u, 0x3936AC8Du, 0x4ABA638Eu,
    0x7EA2C5E4u, 0x0D2E0AE7u, 0x16938930u, 0x651F4633u, 0x5107E059u, 0x228B2F5Au,
    0x4457455Au, 0x37DB8A59u, 0x03C32C33u, 0x704FE330u, 0x6BF260E7u, 0x187EAFE4u,
    0x2C66098Eu, 0x5FEAC68Du, 0x1B1D0E20u, 0x6891C123u, 0x5C896749u, 0x2F05A84Au,
    0x34B82B9Du, 0x4734E49Eu, 0x732C42F4u, 0x00A08DF7u, 0x5A4E24C1u, 0x29C2EBC2u,
    0x1DDA4DA8u, 0x6E5682ABu, 0x75EB017Cu, 0x0667CE7Fu, 0x327F6815u, 0x41F3A716u,
    0x05046FBBu, 0x7688A0B8u, 0x429006D2u, 0x311CC9D1u, 0x2AA14A06u, 0x592D8505u,
    0x6D35236Fu, 0x1EB9EC6Cu, 0x5046FBB7u, 0x23CA34B4u, 0x17D292DEu, 0x645E5DDDu,
    0x7FE3DE0Au, 0x0C6F1109u, 0x3877B763u, 0x4BFB7860u, 0x0F0CB0CDu, 0x7C807FCEu,
    0x4898D9A4u, 0x3B1416A7u, 0x20A99570u, 0x53255A73u, 0x673DFC19u, 0x14B1331Au,
    0x4E5F9A2Cu, 0x3DD3552Fu, 0x09CBF345u, 0x7A473C46u, 0x61FABF91u, 0x12767092u,
    0x266ED6F8u, 0x55E219FBu, 0x1115D156u, 0x62991E55u, 0x5681B83Fu, 0x250D773Cu,
    0x3EB0F4EBu, 0x4D3C3BE8u, 0x79249D82u, 0x0AA85281u, 0x6C743881u, 0x1FF8F782u,
    0x2BE051E8u, 0x586C9EEBu, 0x43D11D3Cu, 0x305DD23Fu, 0x04457455u, 0x77C9BB56u,
    0x333E73FBu, 0x40B2BCF8u, 0x74AA1A92u, 0x0726D591u, 0x1C9B5646u, 0x6F179945u,
    0x5B0F3F2Fu, 0x2883F02Cu, 0x726D591Au, 0x01E19619u, 0x35F93073u, 0x4675FF70u,
    0x5DC87CA7u, 0x2E44B3A4u, 0x1A5C15CEu, 0x69D0DACDu, 0x2D271260u, 0x5EABDD63u,
    0x6AB37B09u, 0x193FB40Au, 0x028237DDu, 0x710EF8DEu, 0x45165EB4u, 0x369A91B7u,
    0x28237DDBu, 0x5BAFB2D8u, 0x6FB714B2u, 0x1C3BDBB1u, 0x07865866u, 0x740A9765u,
    0x4012310Fu, 0x339EFE0Cu, 0x776936A1u, 0x04E5F9A2u, 0x30FD5FC8u, 0x437190CBu,
    0x58CC131Cu, 0x2B40DC1Fu, 0x1F587A75u, 0x6CD4B576u, 0x363A1C40u, 0x45B6D343u,
    0x71AE7529u, 0x0222BA2Au, 0x199F39FDu, 0x6A13F6FEu, 0x5E0B5094u, 0x2D879F97u,
    0x6970573Au, 0x1AFC9839u, 0x2EE43E53u, 0x5D68F150u, 0x46D57287u, 0x3559BD84u,
    0x01411BEEu, 0x72CDD4EDu, 0x1411BEEDu, 0x679D71EEu, 0x5385D784u, 0x20091887u,
    0x3BB49B50u, 0x48385453u, 0x7C20F239u, 0x0FAC3D3Au, 0x4B5BF597u, 0x38D73A94u,
    0x0CCF9CFEu, 0x7F4353FDu, 0x64FED02Au, 0x17721F29u, 0x236AB943u, 0x50E67640u,
    0x0A08DF76u, 0x79841075u, 0x4D9CB61Fu, 0x3E10791Cu, 0x25ADFACBu, 0x562135C8u,
    0x623993A2u, 0x11B55CA1u, 0x5542940Cu, 0x26CE5B0Fu, 0x12D6FD65u, 0x615A3266u,
    0x7AE7B1B1u, 0x096B7EB2u, 0x3D73D8D8u, 0x4EFF17DBu,
};
inline uint32_t crcInputTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
