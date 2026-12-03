// src/physics/solver/epoch_registry_00ef.inl
// ath engine 41.30-beta -- physics/solver
#include <string>
#include <cmath>
#include <thread>
#include <cstdint>
#include <mutex>
#include <memory>

namespace ath::physics {

static constexpr const char* kBuild_00ef = "41.30-beta";

// RegionVecPacked: 3-component vector helpers.
struct RegionVecPacked { float x, y, z; };
inline RegionVecPacked operator+(RegionVecPacked a, RegionVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecPacked operator-(RegionVecPacked a, RegionVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecPacked operator*(RegionVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecPacked a, RegionVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecPacked cross(RegionVecPacked a, RegionVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecPacked a) { return std::sqrt(dot(a, a)); }
inline RegionVecPacked normalize(RegionVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecPacked{0, 0, 0}; }
inline RegionVecPacked lerp(RegionVecPacked a, RegionVecPacked b, float t) { return a + (b - a) * t; }

// TicketTableFast: reflected CRC table for polynomial 0x0259B2A9.
static const uint32_t kTicketTableFast[256] = {
    0x00000000u, 0x03D98447u, 0x03006DDDu, 0x00D9E99Au, 0x02B3BEE9u, 0x016A3AAEu,
    0x01B3D334u, 0x026A5773u, 0x01D41881u, 0x020D9CC6u, 0x02D4755Cu, 0x010DF11Bu,
    0x0367A668u, 0x00BE222Fu, 0x0067CBB5u, 0x03BE4FF2u, 0x03A83102u, 0x0071B545u,
    0x00A85CDFu, 0x0371D898u, 0x011B8FEBu, 0x02C20BACu, 0x021BE236u, 0x01C26671u,
    0x027C2983u, 0x01A5ADC4u, 0x017C445Eu, 0x02A5C019u, 0x00CF976Au, 0x0316132Du,
    0x03CFFAB7u, 0x00167EF0u, 0x03E30757u, 0x003A8310u, 0x00E36A8Au, 0x033AEECDu,
    0x0150B9BEu, 0x02893DF9u, 0x0250D463u, 0x01895024u, 0x02371FD6u, 0x01EE9B91u,
    0x0137720Bu, 0x02EEF64Cu, 0x0084A13Fu, 0x035D2578u, 0x0384CCE2u, 0x005D48A5u,
    0x004B3655u, 0x0392B212u, 0x034B5B88u, 0x0092DFCFu, 0x02F888BCu, 0x01210CFBu,
    0x01F8E561u, 0x02216126u, 0x019F2ED4u, 0x0246AA93u, 0x029F4309u, 0x0146C74Eu,
    0x032C903Du, 0x00F5147Au, 0x002CFDE0u, 0x03F579A7u, 0x03756BFDu, 0x00ACEFBAu,
    0x00750620u, 0x03AC8267u, 0x01C6D514u, 0x021F5153u, 0x02C6B8C9u, 0x011F3C8Eu,
    0x02A1737Cu, 0x0178F73Bu, 0x01A11EA1u, 0x02789AE6u, 0x0012CD95u, 0x03CB49D2u,
    0x0312A048u, 0x00CB240Fu, 0x00DD5AFFu, 0x0304DEB8u, 0x03DD3722u, 0x0004B365u,
    0x026EE416u, 0x01B76051u, 0x016E89CBu, 0x02B70D8Cu, 0x0109427Eu, 0x02D0C639u,
    0x02092FA3u, 0x01D0ABE4u, 0x03BAFC97u, 0x006378D0u, 0x00BA914Au, 0x0363150Du,
    0x00966CAAu, 0x034FE8EDu, 0x03960177u, 0x004F8530u, 0x0225D243u, 0x01FC5604u,
    0x0125BF9Eu, 0x02FC3BD9u, 0x0142742Bu, 0x029BF06Cu, 0x024219F6u, 0x019B9DB1u,
    0x03F1CAC2u, 0x00284E85u, 0x00F1A71Fu, 0x03282358u, 0x033E5DA8u, 0x00E7D9EFu,
    0x003E3075u, 0x03E7B432u, 0x018DE341u, 0x02546706u, 0x028D8E9Cu, 0x01540ADBu,
    0x02EA4529u, 0x0133C16Eu, 0x01EA28F4u, 0x0233ACB3u, 0x0059FBC0u, 0x03807F87u,
    0x0359961Du, 0x0080125Au, 0x0259B2A9u, 0x018036EEu, 0x0159DF74u, 0x02805B33u,
    0x00EA0C40u, 0x03338807u, 0x03EA619Du, 0x0033E5DAu, 0x038DAA28u, 0x00542E6Fu,
    0x008DC7F5u, 0x035443B2u, 0x013E14C1u, 0x02E79086u, 0x023E791Cu, 0x01E7FD5Bu,
    0x01F183ABu, 0x022807ECu, 0x02F1EE76u, 0x01286A31u, 0x03423D42u, 0x009BB905u,
    0x0042509Fu, 0x039BD4D8u, 0x00259B2Au, 0x03FC1F6Du, 0x0325F6F7u, 0x00FC72B0u,
    0x029625C3u, 0x014FA184u, 0x0196481Eu, 0x024FCC59u, 0x01BAB5FEu, 0x026331B9u,
    0x02BAD823u, 0x01635C64u, 0x03090B17u, 0x00D08F50u, 0x000966CAu, 0x03D0E28Du,
    0x006EAD7Fu, 0x03B72938u, 0x036EC0A2u, 0x00B744E5u, 0x02DD1396u, 0x010497D1u,
    0x01DD7E4Bu, 0x0204FA0Cu, 0x021284FCu, 0x01CB00BBu, 0x0112E921u, 0x02CB6D66u,
    0x00A13A15u, 0x0378BE52u, 0x03A157C8u, 0x0078D38Fu, 0x03C69C7Du, 0x001F183Au,
    0x00C6F1A0u, 0x031F75E7u, 0x01752294u, 0x02ACA6D3u, 0x02754F49u, 0x01ACCB0Eu,
    0x012CD954u, 0x02F55D13u, 0x022CB489u, 0x01F530CEu, 0x039F67BDu, 0x0046E3FAu,
    0x009F0A60u, 0x03468E27u, 0x00F8C1D5u, 0x03214592u, 0x03F8AC08u, 0x0021284Fu,
    0x024B7F3Cu, 0x0192FB7Bu, 0x014B12E1u, 0x029296A6u, 0x0284E856u, 0x015D6C11u,
    0x0184858Bu, 0x025D01CCu, 0x003756BFu, 0x03EED2F8u, 0x03373B62u, 0x00EEBF25u,
    0x0350F0D7u, 0x00897490u, 0x00509D0Au, 0x0389194Du, 0x01E34E3Eu, 0x023ACA79u,
    0x02E323E3u, 0x013AA7A4u, 0x02CFDE03u, 0x01165A44u, 0x01CFB3DEu, 0x02163799u,
    0x007C60EAu, 0x03A5E4ADu, 0x037C0D37u, 0x00A58970u, 0x031BC682u, 0x00C242C5u,
    0x001BAB5Fu, 0x03C22F18u, 0x01A8786Bu, 0x0271FC2Cu, 0x02A815B6u, 0x017191F1u,
    0x0167EF01u, 0x02BE6B46u, 0x026782DCu, 0x01BE069Bu, 0x03D451E8u, 0x000DD5AFu,
    0x00D43C35u, 0x030DB872u, 0x00B3F780u, 0x036A73C7u, 0x03B39A5Du, 0x006A1E1Au,
    0x02004969u, 0x01D9CD2Eu, 0x010024B4u, 0x02D9A0F3u,
};
inline uint32_t crcTicketTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchVecFast: 3-component vector helpers.
struct BatchVecFast { float x, y, z; };
inline BatchVecFast operator+(BatchVecFast a, BatchVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecFast operator-(BatchVecFast a, BatchVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecFast operator*(BatchVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecFast a, BatchVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecFast cross(BatchVecFast a, BatchVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecFast a) { return std::sqrt(dot(a, a)); }
inline BatchVecFast normalize(BatchVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecFast{0, 0, 0}; }
inline BatchVecFast lerp(BatchVecFast a, BatchVecFast b, float t) { return a + (b - a) * t; }

// ShardVecFast: 3-component vector helpers.
struct ShardVecFast { float x, y, z; };
inline ShardVecFast operator+(ShardVecFast a, ShardVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecFast operator-(ShardVecFast a, ShardVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecFast operator*(ShardVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecFast a, ShardVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecFast cross(ShardVecFast a, ShardVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecFast a) { return std::sqrt(dot(a, a)); }
inline ShardVecFast normalize(ShardVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecFast{0, 0, 0}; }
inline ShardVecFast lerp(ShardVecFast a, ShardVecFast b, float t) { return a + (b - a) * t; }

// SocketGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSocketGrid { float min[3]; float max[3]; uint32_t id; };
class SocketGrid {
public:
    explicit SocketGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSocketGrid* b) {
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
    struct Item { uint64_t k; const AabbSocketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSocketGrid& a, const AabbSocketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbLayerGrid { float min[3]; float max[3]; uint32_t id; };
class LayerGrid {
public:
    explicit LayerGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGrid* b) {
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
    struct Item { uint64_t k; const AabbLayerGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGrid& a, const AabbLayerGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchGridLinear: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBatchGridLinear { float min[3]; float max[3]; uint32_t id; };
class BatchGridLinear {
public:
    explicit BatchGridLinear(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGridLinear* b) {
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
    struct Item { uint64_t k; const AabbBatchGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGridLinear& a, const AabbBatchGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TokenGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbTokenGrid { float min[3]; float max[3]; uint32_t id; };
class TokenGrid {
public:
    explicit TokenGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// LaneVecDense: 3-component vector helpers.
struct LaneVecDense { float x, y, z; };
inline LaneVecDense operator+(LaneVecDense a, LaneVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecDense operator-(LaneVecDense a, LaneVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecDense operator*(LaneVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecDense a, LaneVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecDense cross(LaneVecDense a, LaneVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecDense a) { return std::sqrt(dot(a, a)); }
inline LaneVecDense normalize(LaneVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecDense{0, 0, 0}; }
inline LaneVecDense lerp(LaneVecDense a, LaneVecDense b, float t) { return a + (b - a) * t; }

// PixelGridMt: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbPixelGridMt { float min[3]; float max[3]; uint32_t id; };
class PixelGridMt {
public:
    explicit PixelGridMt(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGridMt* b) {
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
    struct Item { uint64_t k; const AabbPixelGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGridMt& a, const AabbPixelGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ReplicaGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbReplicaGrid { float min[3]; float max[3]; uint32_t id; };
class ReplicaGrid {
public:
    explicit ReplicaGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbReplicaGrid* b) {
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
    struct Item { uint64_t k; const AabbReplicaGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbReplicaGrid& a, const AabbReplicaGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PixelTable: reflected CRC table for polynomial 0x88B1121B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x2994F3CBu, 0x5329E796u, 0x7ABD145Du, 0xA653CF2Cu, 0x8FC73CE7u,
    0xF57A28BAu, 0xDCEEDB71u, 0x5DC5BA6Fu, 0x745149A4u, 0x0EEC5DF9u, 0x2778AE32u,
    0xFB967543u, 0xD2028688u, 0xA8BF92D5u, 0x812B611Eu, 0xBB8B74DEu, 0x921F8715u,
    0xE8A29348u, 0xC1366083u, 0x1DD8BBF2u, 0x344C4839u, 0x4EF15C64u, 0x6765AFAFu,
    0xE64ECEB1u, 0xCFDA3D7Au, 0xB5672927u, 0x9CF3DAECu, 0x401D019Du, 0x6989F256u,
    0x1334E60Bu, 0x3AA015C0u, 0x6674CD8Bu, 0x4FE03E40u, 0x355D2A1Du, 0x1CC9D9D6u,
    0xC02702A7u, 0xE9B3F16Cu, 0x930EE531u, 0xBA9A16FAu, 0x3BB177E4u, 0x1225842Fu,
    0x68989072u, 0x410C63B9u, 0x9DE2B8C8u, 0xB4764B03u, 0xCECB5F5Eu, 0xE75FAC95u,
    0xDDFFB955u, 0xF46B4A9Eu, 0x8ED65EC3u, 0xA742AD08u, 0x7BAC7679u, 0x523885B2u,
    0x288591EFu, 0x01116224u, 0x803A033Au, 0xA9AEF0F1u, 0xD313E4ACu, 0xFA871767u,
    0x2669CC16u, 0x0FFD3FDDu, 0x75402B80u, 0x5CD4D84Bu, 0xCCE99B16u, 0xE57D68DDu,
    0x9FC07C80u, 0xB6548F4Bu, 0x6ABA543Au, 0x432EA7F1u, 0x3993B3ACu, 0x10074067u,
    0x912C2179u, 0xB8B8D2B2u, 0xC205C6EFu, 0xEB913524u, 0x377FEE55u, 0x1EEB1D9Eu,
    0x645609C3u, 0x4DC2FA08u, 0x7762EFC8u, 0x5EF61C03u, 0x244B085Eu, 0x0DDFFB95u,
    0xD13120E4u, 0xF8A5D32Fu, 0x8218C772u, 0xAB8C34B9u, 0x2AA755A7u, 0x0333A66Cu,
    0x798EB231u, 0x501A41FAu, 0x8CF49A8Bu, 0xA5606940u, 0xDFDD7D1Du, 0xF6498ED6u,
    0xAA9D569Du, 0x8309A556u, 0xF9B4B10Bu, 0xD02042C0u, 0x0CCE99B1u, 0x255A6A7Au,
    0x5FE77E27u, 0x76738DECu, 0xF758ECF2u, 0xDECC1F39u, 0xA4710B64u, 0x8DE5F8AFu,
    0x510B23DEu, 0x789FD015u, 0x0222C448u, 0x2BB63783u, 0x11162243u, 0x3882D188u,
    0x423FC5D5u, 0x6BAB361Eu, 0xB745ED6Fu, 0x9ED11EA4u, 0xE46C0AF9u, 0xCDF8F932u,
    0x4CD3982Cu, 0x65476BE7u, 0x1FFA7FBAu, 0x366E8C71u, 0xEA805700u, 0xC314A4CBu,
    0xB9A9B096u, 0x903D435Du, 0x88B1121Bu, 0xA125E1D0u, 0xDB98F58Du, 0xF20C0646u,
    0x2EE2DD37u, 0x07762EFCu, 0x7DCB3AA1u, 0x545FC96Au, 0xD574A874u, 0xFCE05BBFu,
    0x865D4FE2u, 0xAFC9BC29u, 0x73276758u, 0x5AB39493u, 0x200E80CEu, 0x099A7305u,
    0x333A66C5u, 0x1AAE950Eu, 0x60138153u, 0x49877298u, 0x9569A9E9u, 0xBCFD5A22u,
    0xC6404E7Fu, 0xEFD4BDB4u, 0x6EFFDCAAu, 0x476B2F61u, 0x3DD63B3Cu, 0x1442C8F7u,
    0xC8AC1386u, 0xE138E04Du, 0x9B85F410u, 0xB21107DBu, 0xEEC5DF90u, 0xC7512C5Bu,
    0xBDEC3806u, 0x9478CBCDu, 0x489610BCu, 0x6102E377u, 0x1BBFF72Au, 0x322B04E1u,
    0xB30065FFu, 0x9A949634u, 0xE0298269u, 0xC9BD71A2u, 0x1553AAD3u, 0x3CC75918u,
    0x467A4D45u, 0x6FEEBE8Eu, 0x554EAB4Eu, 0x7CDA5885u, 0x06674CD8u, 0x2FF3BF13u,
    0xF31D6462u, 0xDA8997A9u, 0xA03483F4u, 0x89A0703Fu, 0x088B1121u, 0x211FE2EAu,
    0x5BA2F6B7u, 0x7236057Cu, 0xAED8DE0Du, 0x874C2DC6u, 0xFDF1399Bu, 0xD465CA50u,
    0x4458890Du, 0x6DCC7AC6u, 0x17716E9Bu, 0x3EE59D50u, 0xE20B4621u, 0xCB9FB5EAu,
    0xB122A1B7u, 0x98B6527Cu, 0x199D3362u, 0x3009C0A9u, 0x4AB4D4F4u, 0x6320273Fu,
    0xBFCEFC4Eu, 0x965A0F85u, 0xECE71BD8u, 0xC573E813u, 0xFFD3FDD3u, 0xD6470E18u,
    0xACFA1A45u, 0x856EE98Eu, 0x598032FFu, 0x7014C134u, 0x0AA9D569u, 0x233D26A2u,
    0xA21647BCu, 0x8B82B477u, 0xF13FA02Au, 0xD8AB53E1u, 0x04458890u, 0x2DD17B5Bu,
    0x576C6F06u, 0x7EF89CCDu, 0x222C4486u, 0x0BB8B74Du, 0x7105A310u, 0x589150DBu,
    0x847F8BAAu, 0xADEB7861u, 0xD7566C3Cu, 0xFEC29FF7u, 0x7FE9FEE9u, 0x567D0D22u,
    0x2CC0197Fu, 0x0554EAB4u, 0xD9BA31C5u, 0xF02EC20Eu, 0x8A93D653u, 0xA3072598u,
    0x99A73058u, 0xB033C393u, 0xCA8ED7CEu, 0xE31A2405u, 0x3FF4FF74u, 0x16600CBFu,
    0x6CDD18E2u, 0x4549EB29u, 0xC4628A37u, 0xEDF679FCu, 0x974B6DA1u, 0xBEDF9E6Au,
    0x6231451Bu, 0x4BA5B6D0u, 0x3118A28Du, 0x188C5146u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
