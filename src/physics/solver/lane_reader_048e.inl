// src/physics/solver/lane_reader_048e.inl
// ath engine 41.30-beta -- physics/solver
#include <algorithm>
#include <functional>
#include <utility>
#include <cstdlib>
#include <condition_variable>
#include <vector>
#include <cstdint>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_048e = "41.30-beta";

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// BucketGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBucketGrid { float min[3]; float max[3]; uint32_t id; };
class BucketGrid {
public:
    explicit BucketGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// TokenGridSparse: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTokenGridSparse { float min[3]; float max[3]; uint32_t id; };
class TokenGridSparse {
public:
    explicit TokenGridSparse(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTokenGridSparse* b) {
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
    struct Item { uint64_t k; const AabbTokenGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTokenGridSparse& a, const AabbTokenGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorVecDense: 3-component vector helpers.
struct AnchorVecDense { float x, y, z; };
inline AnchorVecDense operator+(AnchorVecDense a, AnchorVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecDense operator-(AnchorVecDense a, AnchorVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecDense operator*(AnchorVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecDense a, AnchorVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecDense cross(AnchorVecDense a, AnchorVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecDense a) { return std::sqrt(dot(a, a)); }
inline AnchorVecDense normalize(AnchorVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVecDense{0, 0, 0}; }
inline AnchorVecDense lerp(AnchorVecDense a, AnchorVecDense b, float t) { return a + (b - a) * t; }

// InputGridSparse: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbInputGridSparse { float min[3]; float max[3]; uint32_t id; };
class InputGridSparse {
public:
    explicit InputGridSparse(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGridSparse* b) {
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
    struct Item { uint64_t k; const AabbInputGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGridSparse& a, const AabbInputGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelSinkLite: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLite {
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

// FrameTableMt: reflected CRC table for polynomial 0x99A2CECD.
static const uint32_t kFrameTableMt[256] = {
    0x00000000u, 0x4B49BFB6u, 0x96937F6Cu, 0xDDDAC0DAu, 0x1E636343u, 0x552ADCF5u,
    0x88F01C2Fu, 0xC3B9A399u, 0x3CC6C686u, 0x778F7930u, 0xAA55B9EAu, 0xE11C065Cu,
    0x22A5A5C5u, 0x69EC1A73u, 0xB436DAA9u, 0xFF7F651Fu, 0x798D8D0Cu, 0x32C432BAu,
    0xEF1EF260u, 0xA4574DD6u, 0x67EEEE4Fu, 0x2CA751F9u, 0xF17D9123u, 0xBA342E95u,
    0x454B4B8Au, 0x0E02F43Cu, 0xD3D834E6u, 0x98918B50u, 0x5B2828C9u, 0x1061977Fu,
    0xCDBB57A5u, 0x86F2E813u, 0xF31B1A18u, 0xB852A5AEu, 0x65886574u, 0x2EC1DAC2u,
    0xED78795Bu, 0xA631C6EDu, 0x7BEB0637u, 0x30A2B981u, 0xCFDDDC9Eu, 0x84946328u,
    0x594EA3F2u, 0x12071C44u, 0xD1BEBFDDu, 0x9AF7006Bu, 0x472DC0B1u, 0x0C647F07u,
    0x8A969714u, 0xC1DF28A2u, 0x1C05E878u, 0x574C57CEu, 0x94F5F457u, 0xDFBC4BE1u,
    0x02668B3Bu, 0x492F348Du, 0xB6505192u, 0xFD19EE24u, 0x20C32EFEu, 0x6B8A9148u,
    0xA83332D1u, 0xE37A8D67u, 0x3EA04DBDu, 0x75E9F20Bu, 0xD573A9ABu, 0x9E3A161Du,
    0x43E0D6C7u, 0x08A96971u, 0xCB10CAE8u, 0x8059755Eu, 0x5D83B584u, 0x16CA0A32u,
    0xE9B56F2Du, 0xA2FCD09Bu, 0x7F261041u, 0x346FAFF7u, 0xF7D60C6Eu, 0xBC9FB3D8u,
    0x61457302u, 0x2A0CCCB4u, 0xACFE24A7u, 0xE7B79B11u, 0x3A6D5BCBu, 0x7124E47Du,
    0xB29D47E4u, 0xF9D4F852u, 0x240E3888u, 0x6F47873Eu, 0x9038E221u, 0xDB715D97u,
    0x06AB9D4Du, 0x4DE222FBu, 0x8E5B8162u, 0xC5123ED4u, 0x18C8FE0Eu, 0x538141B8u,
    0x2668B3B3u, 0x6D210C05u, 0xB0FBCCDFu, 0xFBB27369u, 0x380BD0F0u, 0x73426F46u,
    0xAE98AF9Cu, 0xE5D1102Au, 0x1AAE7535u, 0x51E7CA83u, 0x8C3D0A59u, 0xC774B5EFu,
    0x04CD1676u, 0x4F84A9C0u, 0x925E691Au, 0xD917D6ACu, 0x5FE53EBFu, 0x14AC8109u,
    0xC97641D3u, 0x823FFE65u, 0x41865DFCu, 0x0ACFE24Au, 0xD7152290u, 0x9C5C9D26u,
    0x6323F839u, 0x286A478Fu, 0xF5B08755u, 0xBEF938E3u, 0x7D409B7Au, 0x360924CCu,
    0xEBD3E416u, 0xA09A5BA0u, 0x99A2CECDu, 0xD2EB717Bu, 0x0F31B1A1u, 0x44780E17u,
    0x87C1AD8Eu, 0xCC881238u, 0x1152D2E2u, 0x5A1B6D54u, 0xA564084Bu, 0xEE2DB7FDu,
    0x33F77727u, 0x78BEC891u, 0xBB076B08u, 0xF04ED4BEu, 0x2D941464u, 0x66DDABD2u,
    0xE02F43C1u, 0xAB66FC77u, 0x76BC3CADu, 0x3DF5831Bu, 0xFE4C2082u, 0xB5059F34u,
    0x68DF5FEEu, 0x2396E058u, 0xDCE98547u, 0x97A03AF1u, 0x4A7AFA2Bu, 0x0133459Du,
    0xC28AE604u, 0x89C359B2u, 0x54199968u, 0x1F5026DEu, 0x6AB9D4D5u, 0x21F06B63u,
    0xFC2AABB9u, 0xB763140Fu, 0x74DAB796u, 0x3F930820u, 0xE249C8FAu, 0xA900774Cu,
    0x567F1253u, 0x1D36ADE5u, 0xC0EC6D3Fu, 0x8BA5D289u, 0x481C7110u, 0x0355CEA6u,
    0xDE8F0E7Cu, 0x95C6B1CAu, 0x133459D9u, 0x587DE66Fu, 0x85A726B5u, 0xCEEE9903u,
    0x0D573A9Au, 0x461E852Cu, 0x9BC445F6u, 0xD08DFA40u, 0x2FF29F5Fu, 0x64BB20E9u,
    0xB961E033u, 0xF2285F85u, 0x3191FC1Cu, 0x7AD843AAu, 0xA7028370u, 0xEC4B3CC6u,
    0x4CD16766u, 0x0798D8D0u, 0xDA42180Au, 0x910BA7BCu, 0x52B20425u, 0x19FBBB93u,
    0xC4217B49u, 0x8F68C4FFu, 0x7017A1E0u, 0x3B5E1E56u, 0xE684DE8Cu, 0xADCD613Au,
    0x6E74C2A3u, 0x253D7D15u, 0xF8E7BDCFu, 0xB3AE0279u, 0x355CEA6Au, 0x7E1555DCu,
    0xA3CF9506u, 0xE8862AB0u, 0x2B3F8929u, 0x6076369Fu, 0xBDACF645u, 0xF6E549F3u,
    0x099A2CECu, 0x42D3935Au, 0x9F095380u, 0xD440EC36u, 0x17F94FAFu, 0x5CB0F019u,
    0x816A30C3u, 0xCA238F75u, 0xBFCA7D7Eu, 0xF483C2C8u, 0x29590212u, 0x6210BDA4u,
    0xA1A91E3Du, 0xEAE0A18Bu, 0x373A6151u, 0x7C73DEE7u, 0x830CBBF8u, 0xC845044Eu,
    0x159FC494u, 0x5ED67B22u, 0x9D6FD8BBu, 0xD626670Du, 0x0BFCA7D7u, 0x40B51861u,
    0xC647F072u, 0x8D0E4FC4u, 0x50D48F1Eu, 0x1B9D30A8u, 0xD8249331u, 0x936D2C87u,
    0x4EB7EC5Du, 0x05FE53EBu, 0xFA8136F4u, 0xB1C88942u, 0x6C124998u, 0x275BF62Eu,
    0xE4E255B7u, 0xAFABEA01u, 0x72712ADBu, 0x3938956Du,
};
inline uint32_t crcFrameTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaSinkDense: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkDense {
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

// InputTable: reflected CRC table for polynomial 0x997A6BD7.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x10785002u, 0x20F0A004u, 0x3088F006u, 0x41E14008u, 0x5199100Au,
    0x6111E00Cu, 0x7169B00Eu, 0x83C28010u, 0x93BAD012u, 0xA3322014u, 0xB34A7016u,
    0xC223C018u, 0xD25B901Au, 0xE2D3601Cu, 0xF2AB301Eu, 0x3571D78Fu, 0x2509878Du,
    0x1581778Bu, 0x05F92789u, 0x74909787u, 0x64E8C785u, 0x54603783u, 0x44186781u,
    0xB6B3579Fu, 0xA6CB079Du, 0x9643F79Bu, 0x863BA799u, 0xF7521797u, 0xE72A4795u,
    0xD7A2B793u, 0xC7DAE791u, 0x6AE3AF1Eu, 0x7A9BFF1Cu, 0x4A130F1Au, 0x5A6B5F18u,
    0x2B02EF16u, 0x3B7ABF14u, 0x0BF24F12u, 0x1B8A1F10u, 0xE9212F0Eu, 0xF9597F0Cu,
    0xC9D18F0Au, 0xD9A9DF08u, 0xA8C06F06u, 0xB8B83F04u, 0x8830CF02u, 0x98489F00u,
    0x5F927891u, 0x4FEA2893u, 0x7F62D895u, 0x6F1A8897u, 0x1E733899u, 0x0E0B689Bu,
    0x3E83989Du, 0x2EFBC89Fu, 0xDC50F881u, 0xCC28A883u, 0xFCA05885u, 0xECD80887u,
    0x9DB1B889u, 0x8DC9E88Bu, 0xBD41188Du, 0xAD39488Fu, 0xD5C75E3Cu, 0xC5BF0E3Eu,
    0xF537FE38u, 0xE54FAE3Au, 0x94261E34u, 0x845E4E36u, 0xB4D6BE30u, 0xA4AEEE32u,
    0x5605DE2Cu, 0x467D8E2Eu, 0x76F57E28u, 0x668D2E2Au, 0x17E49E24u, 0x079CCE26u,
    0x37143E20u, 0x276C6E22u, 0xE0B689B3u, 0xF0CED9B1u, 0xC04629B7u, 0xD03E79B5u,
    0xA157C9BBu, 0xB12F99B9u, 0x81A769BFu, 0x91DF39BDu, 0x637409A3u, 0x730C59A1u,
    0x4384A9A7u, 0x53FCF9A5u, 0x229549ABu, 0x32ED19A9u, 0x0265E9AFu, 0x121DB9ADu,
    0xBF24F122u, 0xAF5CA120u, 0x9FD45126u, 0x8FAC0124u, 0xFEC5B12Au, 0xEEBDE128u,
    0xDE35112Eu, 0xCE4D412Cu, 0x3CE67132u, 0x2C9E2130u, 0x1C16D136u, 0x0C6E8134u,
    0x7D07313Au, 0x6D7F6138u, 0x5DF7913Eu, 0x4D8FC13Cu, 0x8A5526ADu, 0x9A2D76AFu,
    0xAAA586A9u, 0xBADDD6ABu, 0xCBB466A5u, 0xDBCC36A7u, 0xEB44C6A1u, 0xFB3C96A3u,
    0x0997A6BDu, 0x19EFF6BFu, 0x296706B9u, 0x391F56BBu, 0x4876E6B5u, 0x580EB6B7u,
    0x688646B1u, 0x78FE16B3u, 0x997A6BD7u, 0x89023BD5u, 0xB98ACBD3u, 0xA9F29BD1u,
    0xD89B2BDFu, 0xC8E37BDDu, 0xF86B8BDBu, 0xE813DBD9u, 0x1AB8EBC7u, 0x0AC0BBC5u,
    0x3A484BC3u, 0x2A301BC1u, 0x5B59ABCFu, 0x4B21FBCDu, 0x7BA90BCBu, 0x6BD15BC9u,
    0xAC0BBC58u, 0xBC73EC5Au, 0x8CFB1C5Cu, 0x9C834C5Eu, 0xEDEAFC50u, 0xFD92AC52u,
    0xCD1A5C54u, 0xDD620C56u, 0x2FC93C48u, 0x3FB16C4Au, 0x0F399C4Cu, 0x1F41CC4Eu,
    0x6E287C40u, 0x7E502C42u, 0x4ED8DC44u, 0x5EA08C46u, 0xF399C4C9u, 0xE3E194CBu,
    0xD36964CDu, 0xC31134CFu, 0xB27884C1u, 0xA200D4C3u, 0x928824C5u, 0x82F074C7u,
    0x705B44D9u, 0x602314DBu, 0x50ABE4DDu, 0x40D3B4DFu, 0x31BA04D1u, 0x21C254D3u,
    0x114AA4D5u, 0x0132F4D7u, 0xC6E81346u, 0xD6904344u, 0xE618B342u, 0xF660E340u,
    0x8709534Eu, 0x9771034Cu, 0xA7F9F34Au, 0xB781A348u, 0x452A9356u, 0x5552C354u,
    0x65DA3352u, 0x75A26350u, 0x04CBD35Eu, 0x14B3835Cu, 0x243B735Au, 0x34432358u,
    0x4CBD35EBu, 0x5CC565E9u, 0x6C4D95EFu, 0x7C35C5EDu, 0x0D5C75E3u, 0x1D2425E1u,
    0x2DACD5E7u, 0x3DD485E5u, 0xCF7FB5FBu, 0xDF07E5F9u, 0xEF8F15FFu, 0xFFF745FDu,
    0x8E9EF5F3u, 0x9EE6A5F1u, 0xAE6E55F7u, 0xBE1605F5u, 0x79CCE264u, 0x69B4B266u,
    0x593C4260u, 0x49441262u, 0x382DA26Cu, 0x2855F26Eu, 0x18DD0268u, 0x08A5526Au,
    0xFA0E6274u, 0xEA763276u, 0xDAFEC270u, 0xCA869272u, 0xBBEF227Cu, 0xAB97727Eu,
    0x9B1F8278u, 0x8B67D27Au, 0x265E9AF5u, 0x3626CAF7u, 0x06AE3AF1u, 0x16D66AF3u,
    0x67BFDAFDu, 0x77C78AFFu, 0x474F7AF9u, 0x57372AFBu, 0xA59C1AE5u, 0xB5E44AE7u,
    0x856CBAE1u, 0x9514EAE3u, 0xE47D5AEDu, 0xF4050AEFu, 0xC48DFAE9u, 0xD4F5AAEBu,
    0x132F4D7Au, 0x03571D78u, 0x33DFED7Eu, 0x23A7BD7Cu, 0x52CE0D72u, 0x42B65D70u,
    0x723EAD76u, 0x6246FD74u, 0x90EDCD6Au, 0x80959D68u, 0xB01D6D6Eu, 0xA0653D6Cu,
    0xD10C8D62u, 0xC174DD60u, 0xF1FC2D66u, 0xE1847D64u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
