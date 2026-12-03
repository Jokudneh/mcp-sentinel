// src/physics/solver/span_codec_04d8.inl
// ath engine 41.30-beta -- physics/solver
#include <cstring>
#include <atomic>
#include <cstdint>
#include <vector>
#include <cstddef>
#include <new>
#include <condition_variable>
#include <algorithm>
#include <cstdlib>
#include <thread>
#include "ath/render/bone_filter_03c2.h"

namespace ath::physics {

static constexpr const char* kBuild_04d8 = "41.30-beta";

// PacketVecEx: 3-component vector helpers.
struct PacketVecEx { float x, y, z; };
inline PacketVecEx operator+(PacketVecEx a, PacketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecEx operator-(PacketVecEx a, PacketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecEx operator*(PacketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecEx a, PacketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecEx cross(PacketVecEx a, PacketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecEx a) { return std::sqrt(dot(a, a)); }
inline PacketVecEx normalize(PacketVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecEx{0, 0, 0}; }
inline PacketVecEx lerp(PacketVecEx a, PacketVecEx b, float t) { return a + (b - a) * t; }

// RegionGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbRegionGrid { float min[3]; float max[3]; uint32_t id; };
class RegionGrid {
public:
    explicit RegionGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGrid* b) {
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
    struct Item { uint64_t k; const AabbRegionGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGrid& a, const AabbRegionGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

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

// ShardTable: reflected CRC table for polynomial 0x1DAAEFDF.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x0E98898Fu, 0x1D31131Eu, 0x13A99A91u, 0x0137F983u, 0x0FAF700Cu,
    0x1C06EA9Du, 0x129E6312u, 0x026FF306u, 0x0CF77A89u, 0x1F5EE018u, 0x11C66997u,
    0x03580A85u, 0x0DC0830Au, 0x1E69199Bu, 0x10F19014u, 0x04DFE60Cu, 0x0A476F83u,
    0x19EEF512u, 0x17767C9Du, 0x05E81F8Fu, 0x0B709600u, 0x18D90C91u, 0x1641851Eu,
    0x06B0150Au, 0x08289C85u, 0x1B810614u, 0x15198F9Bu, 0x0787EC89u, 0x091F6506u,
    0x1AB6FF97u, 0x142E7618u, 0x09BFCC18u, 0x07274597u, 0x148EDF06u, 0x1A165689u,
    0x0888359Bu, 0x0610BC14u, 0x15B92685u, 0x1B21AF0Au, 0x0BD03F1Eu, 0x0548B691u,
    0x16E12C00u, 0x1879A58Fu, 0x0AE7C69Du, 0x047F4F12u, 0x17D6D583u, 0x194E5C0Cu,
    0x0D602A14u, 0x03F8A39Bu, 0x1051390Au, 0x1EC9B085u, 0x0C57D397u, 0x02CF5A18u,
    0x1166C089u, 0x1FFE4906u, 0x0F0FD912u, 0x0197509Du, 0x123ECA0Cu, 0x1CA64383u,
    0x0E382091u, 0x00A0A91Eu, 0x1309338Fu, 0x1D91BA00u, 0x137F9830u, 0x1DE711BFu,
    0x0E4E8B2Eu, 0x00D602A1u, 0x124861B3u, 0x1CD0E83Cu, 0x0F7972ADu, 0x01E1FB22u,
    0x11106B36u, 0x1F88E2B9u, 0x0C217828u, 0x02B9F1A7u, 0x102792B5u, 0x1EBF1B3Au,
    0x0D1681ABu, 0x038E0824u, 0x17A07E3Cu, 0x1938F7B3u, 0x0A916D22u, 0x0409E4ADu,
    0x169787BFu, 0x180F0E30u, 0x0BA694A1u, 0x053E1D2Eu, 0x15CF8D3Au, 0x1B5704B5u,
    0x08FE9E24u, 0x066617ABu, 0x14F874B9u, 0x1A60FD36u, 0x09C967A7u, 0x0751EE28u,
    0x1AC05428u, 0x1458DDA7u, 0x07F14736u, 0x0969CEB9u, 0x1BF7ADABu, 0x156F2424u,
    0x06C6BEB5u, 0x085E373Au, 0x18AFA72Eu, 0x16372EA1u, 0x059EB430u, 0x0B063DBFu,
    0x19985EADu, 0x1700D722u, 0x04A94DB3u, 0x0A31C43Cu, 0x1E1FB224u, 0x10873BABu,
    0x032EA13Au, 0x0DB628B5u, 0x1F284BA7u, 0x11B0C228u, 0x021958B9u, 0x0C81D136u,
    0x1C704122u, 0x12E8C8ADu, 0x0141523Cu, 0x0FD9DBB3u, 0x1D47B8A1u, 0x13DF312Eu,
    0x0076ABBFu, 0x0EEE2230u, 0x1DAAEFDFu, 0x13326650u, 0x009BFCC1u, 0x0E03754Eu,
    0x1C9D165Cu, 0x12059FD3u, 0x01AC0542u, 0x0F348CCDu, 0x1FC51CD9u, 0x115D9556u,
    0x02F40FC7u, 0x0C6C8648u, 0x1EF2E55Au, 0x106A6CD5u, 0x03C3F644u, 0x0D5B7FCBu,
    0x197509D3u, 0x17ED805Cu, 0x04441ACDu, 0x0ADC9342u, 0x1842F050u, 0x16DA79DFu,
    0x0573E34Eu, 0x0BEB6AC1u, 0x1B1AFAD5u, 0x1582735Au, 0x062BE9CBu, 0x08B36044u,
    0x1A2D0356u, 0x14B58AD9u, 0x071C1048u, 0x098499C7u, 0x141523C7u, 0x1A8DAA48u,
    0x092430D9u, 0x07BCB956u, 0x1522DA44u, 0x1BBA53CBu, 0x0813C95Au, 0x068B40D5u,
    0x167AD0C1u, 0x18E2594Eu, 0x0B4BC3DFu, 0x05D34A50u, 0x174D2942u, 0x19D5A0CDu,
    0x0A7C3A5Cu, 0x04E4B3D3u, 0x10CAC5CBu, 0x1E524C44u, 0x0DFBD6D5u, 0x03635F5Au,
    0x11FD3C48u, 0x1F65B5C7u, 0x0CCC2F56u, 0x0254A6D9u, 0x12A536CDu, 0x1C3DBF42u,
    0x0F9425D3u, 0x010CAC5Cu, 0x1392CF4Eu, 0x1D0A46C1u, 0x0EA3DC50u, 0x003B55DFu,
    0x0ED577EFu, 0x004DFE60u, 0x13E464F1u, 0x1D7CED7Eu, 0x0FE28E6Cu, 0x017A07E3u,
    0x12D39D72u, 0x1C4B14FDu, 0x0CBA84E9u, 0x02220D66u, 0x118B97F7u, 0x1F131E78u,
    0x0D8D7D6Au, 0x0315F4E5u, 0x10BC6E74u, 0x1E24E7FBu, 0x0A0A91E3u, 0x0492186Cu,
    0x173B82FDu, 0x19A30B72u, 0x0B3D6860u, 0x05A5E1EFu, 0x160C7B7Eu, 0x1894F2F1u,
    0x086562E5u, 0x06FDEB6Au, 0x155471FBu, 0x1BCCF874u, 0x09529B66u, 0x07CA12E9u,
    0x14638878u, 0x1AFB01F7u, 0x076ABBF7u, 0x09F23278u, 0x1A5BA8E9u, 0x14C32166u,
    0x065D4274u, 0x08C5CBFBu, 0x1B6C516Au, 0x15F4D8E5u, 0x050548F1u, 0x0B9DC17Eu,
    0x18345BEFu, 0x16ACD260u, 0x0432B172u, 0x0AAA38FDu, 0x1903A26Cu, 0x179B2BE3u,
    0x03B55DFBu, 0x0D2DD474u, 0x1E844EE5u, 0x101CC76Au, 0x0282A478u, 0x0C1A2DF7u,
    0x1FB3B766u, 0x112B3EE9u, 0x01DAAEFDu, 0x0F422772u, 0x1CEBBDE3u, 0x1273346Cu,
    0x00ED577Eu, 0x0E75DEF1u, 0x1DDC4460u, 0x1344CDEFu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

enum class ShardKind : uint16_t {
    Ready = 0,
    Interpolated = 1,
    Idle = 2,
    Queued = 6,
    Lost = 8,
    Faded = 20,
    Corrected = 7,
    Late = 28,
    Dynamic = 16,
    Ducked = 9,
    Draining = 21,
    Retired = 44,
    Shared = 24,
    Locked = 52,
    Open = 56,
    Resident = 30
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Ready: return "Ready";
        case ShardKind::Interpolated: return "Interpolated";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::Late: return "Late";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Open: return "Open";
        case ShardKind::Resident: return "Resident";
    }
    return "?";
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// AnchorTableDense: reflected CRC table for polynomial 0xE59D6093.
static const uint32_t kAnchorTableDense[256] = {
    0x00000000u, 0x5B1EDD35u, 0xB63DBA6Au, 0xED23675Fu, 0xA741B5F3u, 0xFC5F68C6u,
    0x117C0F99u, 0x4A62D2ACu, 0x85B9AAC1u, 0xDEA777F4u, 0x338410ABu, 0x689ACD9Eu,
    0x22F81F32u, 0x79E6C207u, 0x94C5A558u, 0xCFDB786Du, 0xC04994A5u, 0x9B574990u,
    0x76742ECFu, 0x2D6AF3FAu, 0x67082156u, 0x3C16FC63u, 0xD1359B3Cu, 0x8A2B4609u,
    0x45F03E64u, 0x1EEEE351u, 0xF3CD840Eu, 0xA8D3593Bu, 0xE2B18B97u, 0xB9AF56A2u,
    0x548C31FDu, 0x0F92ECC8u, 0x4BA9E86Du, 0x10B73558u, 0xFD945207u, 0xA68A8F32u,
    0xECE85D9Eu, 0xB7F680ABu, 0x5AD5E7F4u, 0x01CB3AC1u, 0xCE1042ACu, 0x950E9F99u,
    0x782DF8C6u, 0x233325F3u, 0x6951F75Fu, 0x324F2A6Au, 0xDF6C4D35u, 0x84729000u,
    0x8BE07CC8u, 0xD0FEA1FDu, 0x3DDDC6A2u, 0x66C31B97u, 0x2CA1C93Bu, 0x77BF140Eu,
    0x9A9C7351u, 0xC182AE64u, 0x0E59D609u, 0x55470B3Cu, 0xB8646C63u, 0xE37AB156u,
    0xA91863FAu, 0xF206BECFu, 0x1F25D990u, 0x443B04A5u, 0x9753D0DAu, 0xCC4D0DEFu,
    0x216E6AB0u, 0x7A70B785u, 0x30126529u, 0x6B0CB81Cu, 0x862FDF43u, 0xDD310276u,
    0x12EA7A1Bu, 0x49F4A72Eu, 0xA4D7C071u, 0xFFC91D44u, 0xB5ABCFE8u, 0xEEB512DDu,
    0x03967582u, 0x5888A8B7u, 0x571A447Fu, 0x0C04994Au, 0xE127FE15u, 0xBA392320u,
    0xF05BF18Cu, 0xAB452CB9u, 0x46664BE6u, 0x1D7896D3u, 0xD2A3EEBEu, 0x89BD338Bu,
    0x649E54D4u, 0x3F8089E1u, 0x75E25B4Du, 0x2EFC8678u, 0xC3DFE127u, 0x98C13C12u,
    0xDCFA38B7u, 0x87E4E582u, 0x6AC782DDu, 0x31D95FE8u, 0x7BBB8D44u, 0x20A55071u,
    0xCD86372Eu, 0x9698EA1Bu, 0x59439276u, 0x025D4F43u, 0xEF7E281Cu, 0xB460F529u,
    0xFE022785u, 0xA51CFAB0u, 0x483F9DEFu, 0x132140DAu, 0x1CB3AC12u, 0x47AD7127u,
    0xAA8E1678u, 0xF190CB4Du, 0xBBF219E1u, 0xE0ECC4D4u, 0x0DCFA38Bu, 0x56D17EBEu,
    0x990A06D3u, 0xC214DBE6u, 0x2F37BCB9u, 0x7429618Cu, 0x3E4BB320u, 0x65556E15u,
    0x8876094Au, 0xD368D47Fu, 0xE59D6093u, 0xBE83BDA6u, 0x53A0DAF9u, 0x08BE07CCu,
    0x42DCD560u, 0x19C20855u, 0xF4E16F0Au, 0xAFFFB23Fu, 0x6024CA52u, 0x3B3A1767u,
    0xD6197038u, 0x8D07AD0Du, 0xC7657FA1u, 0x9C7BA294u, 0x7158C5CBu, 0x2A4618FEu,
    0x25D4F436u, 0x7ECA2903u, 0x93E94E5Cu, 0xC8F79369u, 0x829541C5u, 0xD98B9CF0u,
    0x34A8FBAFu, 0x6FB6269Au, 0xA06D5EF7u, 0xFB7383C2u, 0x1650E49Du, 0x4D4E39A8u,
    0x072CEB04u, 0x5C323631u, 0xB111516Eu, 0xEA0F8C5Bu, 0xAE3488FEu, 0xF52A55CBu,
    0x18093294u, 0x4317EFA1u, 0x09753D0Du, 0x526BE038u, 0xBF488767u, 0xE4565A52u,
    0x2B8D223Fu, 0x7093FF0Au, 0x9DB09855u, 0xC6AE4560u, 0x8CCC97CCu, 0xD7D24AF9u,
    0x3AF12DA6u, 0x61EFF093u, 0x6E7D1C5Bu, 0x3563C16Eu, 0xD840A631u, 0x835E7B04u,
    0xC93CA9A8u, 0x9222749Du, 0x7F0113C2u, 0x241FCEF7u, 0xEBC4B69Au, 0xB0DA6BAFu,
    0x5DF90CF0u, 0x06E7D1C5u, 0x4C850369u, 0x179BDE5Cu, 0xFAB8B903u, 0xA1A66436u,
    0x72CEB049u, 0x29D06D7Cu, 0xC4F30A23u, 0x9FEDD716u, 0xD58F05BAu, 0x8E91D88Fu,
    0x63B2BFD0u, 0x38AC62E5u, 0xF7771A88u, 0xAC69C7BDu, 0x414AA0E2u, 0x1A547DD7u,
    0x5036AF7Bu, 0x0B28724Eu, 0xE60B1511u, 0xBD15C824u, 0xB28724ECu, 0xE999F9D9u,
    0x04BA9E86u, 0x5FA443B3u, 0x15C6911Fu, 0x4ED84C2Au, 0xA3FB2B75u, 0xF8E5F640u,
    0x373E8E2Du, 0x6C205318u, 0x81033447u, 0xDA1DE972u, 0x907F3BDEu, 0xCB61E6EBu,
    0x264281B4u, 0x7D5C5C81u, 0x39675824u, 0x62798511u, 0x8F5AE24Eu, 0xD4443F7Bu,
    0x9E26EDD7u, 0xC53830E2u, 0x281B57BDu, 0x73058A88u, 0xBCDEF2E5u, 0xE7C02FD0u,
    0x0AE3488Fu, 0x51FD95BAu, 0x1B9F4716u, 0x40819A23u, 0xADA2FD7Cu, 0xF6BC2049u,
    0xF92ECC81u, 0xA23011B4u, 0x4F1376EBu, 0x140DABDEu, 0x5E6F7972u, 0x0571A447u,
    0xE852C318u, 0xB34C1E2Du, 0x7C976640u, 0x2789BB75u, 0xCAAADC2Au, 0x91B4011Fu,
    0xDBD6D3B3u, 0x80C80E86u, 0x6DEB69D9u, 0x36F5B4ECu,
};
inline uint32_t crcAnchorTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
