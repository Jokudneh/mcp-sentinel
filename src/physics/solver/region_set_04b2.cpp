// src/physics/solver/region_set_04b2.cpp
// ath engine 41.30-beta -- physics/solver
#include <thread>
#include <algorithm>
#include <utility>
#include <vector>
#include <mutex>
#include <cstddef>
#include <new>
#include <condition_variable>
#include <string>

namespace ath::physics {

static constexpr const char* kBuild_04b2 = "41.30-beta";

// ContactSinkFast: ring of formatted log records; oldest overwritten when full.
class ContactSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ChunkKindPacked : uint16_t {
    Pending = 0,
    Faded = 2,
    Occluded = 8,
    Static = 12,
    Locked = 4,
    Kinematic = 10,
    Resident = 13,
    Idle = 7,
    Looping = 16,
    Streaming = 18,
    Reliable = 11,
    Active = 14,
    Corrected = 15,
    Lost = 52,
    Shared = 17,
    Draining = 30,
    Visible = 19,
    Open = 68,
    Ordered = 72,
    Ducked = 76,
    Sequenced = 40,
    Authoritative = 42,
    Culled = 22,
    Evicted = 46,
    Duplicate = 96,
    None = 25,
    Resolved = 26,
    Dirty = 108,
    Acked = 28,
    Predicted = 116,
    Staged = 60,
    Interpolated = 62,
    Late = 32
};
inline const char* toString(ChunkKindPacked v) {
    switch (v) {
        case ChunkKindPacked::Pending: return "Pending";
        case ChunkKindPacked::Faded: return "Faded";
        case ChunkKindPacked::Occluded: return "Occluded";
        case ChunkKindPacked::Static: return "Static";
        case ChunkKindPacked::Locked: return "Locked";
        case ChunkKindPacked::Kinematic: return "Kinematic";
        case ChunkKindPacked::Resident: return "Resident";
        case ChunkKindPacked::Idle: return "Idle";
        case ChunkKindPacked::Looping: return "Looping";
        case ChunkKindPacked::Streaming: return "Streaming";
        case ChunkKindPacked::Reliable: return "Reliable";
        case ChunkKindPacked::Active: return "Active";
        case ChunkKindPacked::Corrected: return "Corrected";
        case ChunkKindPacked::Lost: return "Lost";
        case ChunkKindPacked::Shared: return "Shared";
        case ChunkKindPacked::Draining: return "Draining";
        case ChunkKindPacked::Visible: return "Visible";
        case ChunkKindPacked::Open: return "Open";
        case ChunkKindPacked::Ordered: return "Ordered";
        case ChunkKindPacked::Ducked: return "Ducked";
        case ChunkKindPacked::Sequenced: return "Sequenced";
        case ChunkKindPacked::Authoritative: return "Authoritative";
        case ChunkKindPacked::Culled: return "Culled";
        case ChunkKindPacked::Evicted: return "Evicted";
        case ChunkKindPacked::Duplicate: return "Duplicate";
        case ChunkKindPacked::None: return "None";
        case ChunkKindPacked::Resolved: return "Resolved";
        case ChunkKindPacked::Dirty: return "Dirty";
        case ChunkKindPacked::Acked: return "Acked";
        case ChunkKindPacked::Predicted: return "Predicted";
        case ChunkKindPacked::Staged: return "Staged";
        case ChunkKindPacked::Interpolated: return "Interpolated";
        case ChunkKindPacked::Late: return "Late";
    }
    return "?";
}

// SpanVecFast: 3-component vector helpers.
struct SpanVecFast { float x, y, z; };
inline SpanVecFast operator+(SpanVecFast a, SpanVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecFast operator-(SpanVecFast a, SpanVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecFast operator*(SpanVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecFast a, SpanVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecFast cross(SpanVecFast a, SpanVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecFast a) { return std::sqrt(dot(a, a)); }
inline SpanVecFast normalize(SpanVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecFast{0, 0, 0}; }
inline SpanVecFast lerp(SpanVecFast a, SpanVecFast b, float t) { return a + (b - a) * t; }

// SpanGridShared: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbSpanGridShared { float min[3]; float max[3]; uint32_t id; };
class SpanGridShared {
public:
    explicit SpanGridShared(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridShared* b) {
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
    struct Item { uint64_t k; const AabbSpanGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridShared& a, const AabbSpanGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanGridLite: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSpanGridLite { float min[3]; float max[3]; uint32_t id; };
class SpanGridLite {
public:
    explicit SpanGridLite(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridLite* b) {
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
    struct Item { uint64_t k; const AabbSpanGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridLite& a, const AabbSpanGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SlotTableShared: reflected CRC table for polynomial 0x31037847.
static const uint32_t kSlotTableShared[256] = {
    0x00000000u, 0x3BC5C24Fu, 0x158D7411u, 0x2E48B65Eu, 0x2B1AE822u, 0x10DF2A6Du,
    0x3E979C33u, 0x05525E7Cu, 0x343320CBu, 0x0FF6E284u, 0x21BE54DAu, 0x1A7B9695u,
    0x1F29C8E9u, 0x24EC0AA6u, 0x0AA4BCF8u, 0x31617EB7u, 0x0A60B119u, 0x31A57356u,
    0x1FEDC508u, 0x24280747u, 0x217A593Bu, 0x1ABF9B74u, 0x34F72D2Au, 0x0F32EF65u,
    0x3E5391D2u, 0x0596539Du, 0x2BDEE5C3u, 0x101B278Cu, 0x154979F0u, 0x2E8CBBBFu,
    0x00C40DE1u, 0x3B01CFAEu, 0x14C16232u, 0x2F04A07Du, 0x014C1623u, 0x3A89D46Cu,
    0x3FDB8A10u, 0x041E485Fu, 0x2A56FE01u, 0x11933C4Eu, 0x20F242F9u, 0x1B3780B6u,
    0x357F36E8u, 0x0EBAF4A7u, 0x0BE8AADBu, 0x302D6894u, 0x1E65DECAu, 0x25A01C85u,
    0x1EA1D32Bu, 0x25641164u, 0x0B2CA73Au, 0x30E96575u, 0x35BB3B09u, 0x0E7EF946u,
    0x20364F18u, 0x1BF38D57u, 0x2A92F3E0u, 0x115731AFu, 0x3F1F87F1u, 0x04DA45BEu,
    0x01881BC2u, 0x3A4DD98Du, 0x14056FD3u, 0x2FC0AD9Cu, 0x2982C464u, 0x1247062Bu,
    0x3C0FB075u, 0x07CA723Au, 0x02982C46u, 0x395DEE09u, 0x17155857u, 0x2CD09A18u,
    0x1DB1E4AFu, 0x267426E0u, 0x083C90BEu, 0x33F952F1u, 0x36AB0C8Du, 0x0D6ECEC2u,
    0x2326789Cu, 0x18E3BAD3u, 0x23E2757Du, 0x1827B732u, 0x366F016Cu, 0x0DAAC323u,
    0x08F89D5Fu, 0x333D5F10u, 0x1D75E94Eu, 0x26B02B01u, 0x17D155B6u, 0x2C1497F9u,
    0x025C21A7u, 0x3999E3E8u, 0x3CCBBD94u, 0x070E7FDBu, 0x2946C985u, 0x12830BCAu,
    0x3D43A656u, 0x06866419u, 0x28CED247u, 0x130B1008u, 0x16594E74u, 0x2D9C8C3Bu,
    0x03D43A65u, 0x3811F82Au, 0x0970869Du, 0x32B544D2u, 0x1CFDF28Cu, 0x273830C3u,
    0x226A6EBFu, 0x19AFACF0u, 0x37E71AAEu, 0x0C22D8E1u, 0x3723174Fu, 0x0CE6D500u,
    0x22AE635Eu, 0x196BA111u, 0x1C39FF6Du, 0x27FC3D22u, 0x09B48B7Cu, 0x32714933u,
    0x03103784u, 0x38D5F5CBu, 0x169D4395u, 0x2D5881DAu, 0x280ADFA6u, 0x13CF1DE9u,
    0x3D87ABB7u, 0x064269F8u, 0x31037847u, 0x0AC6BA08u, 0x248E0C56u, 0x1F4BCE19u,
    0x1A199065u, 0x21DC522Au, 0x0F94E474u, 0x3451263Bu, 0x0530588Cu, 0x3EF59AC3u,
    0x10BD2C9Du, 0x2B78EED2u, 0x2E2AB0AEu, 0x15EF72E1u, 0x3BA7C4BFu, 0x006206F0u,
    0x3B63C95Eu, 0x00A60B11u, 0x2EEEBD4Fu, 0x152B7F00u, 0x1079217Cu, 0x2BBCE333u,
    0x05F4556Du, 0x3E319722u, 0x0F50E995u, 0x34952BDAu, 0x1ADD9D84u, 0x21185FCBu,
    0x244A01B7u, 0x1F8FC3F8u, 0x31C775A6u, 0x0A02B7E9u, 0x25C21A75u, 0x1E07D83Au,
    0x304F6E64u, 0x0B8AAC2Bu, 0x0ED8F257u, 0x351D3018u, 0x1B558646u, 0x20904409u,
    0x11F13ABEu, 0x2A34F8F1u, 0x047C4EAFu, 0x3FB98CE0u, 0x3AEBD29Cu, 0x012E10D3u,
    0x2F66A68Du, 0x14A364C2u, 0x2FA2AB6Cu, 0x14676923u, 0x3A2FDF7Du, 0x01EA1D32u,
    0x04B8434Eu, 0x3F7D8101u, 0x1135375Fu, 0x2AF0F510u, 0x1B918BA7u, 0x205449E8u,
    0x0E1CFFB6u, 0x35D93DF9u, 0x308B6385u, 0x0B4EA1CAu, 0x25061794u, 0x1EC3D5DBu,
    0x1881BC23u, 0x23447E6Cu, 0x0D0CC832u, 0x36C90A7Du, 0x339B5401u, 0x085E964Eu,
    0x26162010u, 0x1DD3E25Fu, 0x2CB29CE8u, 0x17775EA7u, 0x393FE8F9u, 0x02FA2AB6u,
    0x07A874CAu, 0x3C6DB685u, 0x122500DBu, 0x29E0C294u, 0x12E10D3Au, 0x2924CF75u,
    0x076C792Bu, 0x3CA9BB64u, 0x39FBE518u, 0x023E2757u, 0x2C769109u, 0x17B35346u,
    0x26D22DF1u, 0x1D17EFBEu, 0x335F59E0u, 0x089A9BAFu, 0x0DC8C5D3u, 0x360D079Cu,
    0x1845B1C2u, 0x2380738Du, 0x0C40DE11u, 0x37851C5Eu, 0x19CDAA00u, 0x2208684Fu,
    0x275A3633u, 0x1C9FF47Cu, 0x32D74222u, 0x0912806Du, 0x3873FEDAu, 0x03B63C95u,
    0x2DFE8ACBu, 0x163B4884u, 0x136916F8u, 0x28ACD4B7u, 0x06E462E9u, 0x3D21A0A6u,
    0x06206F08u, 0x3DE5AD47u, 0x13AD1B19u, 0x2868D956u, 0x2D3A872Au, 0x16FF4565u,
    0x38B7F33Bu, 0x03723174u, 0x32134FC3u, 0x09D68D8Cu, 0x279E3BD2u, 0x1C5BF99Du,
    0x1909A7E1u, 0x22CC65AEu, 0x0C84D3F0u, 0x374111BFu,
};
inline uint32_t crcSlotTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// SlotTableLite: reflected CRC table for polynomial 0x81EA1755.
static const uint32_t kSlotTableLite[256] = {
    0x00000000u, 0xB6A6FCA3u, 0x6E99D7EDu, 0xD83F2B4Eu, 0xDD33AFDAu, 0x6B955379u,
    0xB3AA7837u, 0x050C8494u, 0xB9B3711Fu, 0x0F158DBCu, 0xD72AA6F2u, 0x618C5A51u,
    0x6480DEC5u, 0xD2262266u, 0x0A190928u, 0xBCBFF58Bu, 0x70B2CC95u, 0xC6143036u,
    0x1E2B1B78u, 0xA88DE7DBu, 0xAD81634Fu, 0x1B279FECu, 0xC318B4A2u, 0x75BE4801u,
    0xC901BD8Au, 0x7FA74129u, 0xA7986A67u, 0x113E96C4u, 0x14321250u, 0xA294EEF3u,
    0x7AABC5BDu, 0xCC0D391Eu, 0xE165992Au, 0x57C36589u, 0x8FFC4EC7u, 0x395AB264u,
    0x3C5636F0u, 0x8AF0CA53u, 0x52CFE11Du, 0xE4691DBEu, 0x58D6E835u, 0xEE701496u,
    0x364F3FD8u, 0x80E9C37Bu, 0x85E547EFu, 0x3343BB4Cu, 0xEB7C9002u, 0x5DDA6CA1u,
    0x91D755BFu, 0x2771A91Cu, 0xFF4E8252u, 0x49E87EF1u, 0x4CE4FA65u, 0xFA4206C6u,
    0x227D2D88u, 0x94DBD12Bu, 0x286424A0u, 0x9EC2D803u, 0x46FDF34Du, 0xF05B0FEEu,
    0xF5578B7Au, 0x43F177D9u, 0x9BCE5C97u, 0x2D68A034u, 0xC11F1CFFu, 0x77B9E05Cu,
    0xAF86CB12u, 0x192037B1u, 0x1C2CB325u, 0xAA8A4F86u, 0x72B564C8u, 0xC413986Bu,
    0x78AC6DE0u, 0xCE0A9143u, 0x1635BA0Du, 0xA09346AEu, 0xA59FC23Au, 0x13393E99u,
    0xCB0615D7u, 0x7DA0E974u, 0xB1ADD06Au, 0x070B2CC9u, 0xDF340787u, 0x6992FB24u,
    0x6C9E7FB0u, 0xDA388313u, 0x0207A85Du, 0xB4A154FEu, 0x081EA175u, 0xBEB85DD6u,
    0x66877698u, 0xD0218A3Bu, 0xD52D0EAFu, 0x638BF20Cu, 0xBBB4D942u, 0x0D1225E1u,
    0x207A85D5u, 0x96DC7976u, 0x4EE35238u, 0xF845AE9Bu, 0xFD492A0Fu, 0x4BEFD6ACu,
    0x93D0FDE2u, 0x25760141u, 0x99C9F4CAu, 0x2F6F0869u, 0xF7502327u, 0x41F6DF84u,
    0x44FA5B10u, 0xF25CA7B3u, 0x2A638CFDu, 0x9CC5705Eu, 0x50C84940u, 0xE66EB5E3u,
    0x3E519EADu, 0x88F7620Eu, 0x8DFBE69Au, 0x3B5D1A39u, 0xE3623177u, 0x55C4CDD4u,
    0xE97B385Fu, 0x5FDDC4FCu, 0x87E2EFB2u, 0x31441311u, 0x34489785u, 0x82EE6B26u,
    0x5AD14068u, 0xEC77BCCBu, 0x81EA1755u, 0x374CEBF6u, 0xEF73C0B8u, 0x59D53C1Bu,
    0x5CD9B88Fu, 0xEA7F442Cu, 0x32406F62u, 0x84E693C1u, 0x3859664Au, 0x8EFF9AE9u,
    0x56C0B1A7u, 0xE0664D04u, 0xE56AC990u, 0x53CC3533u, 0x8BF31E7Du, 0x3D55E2DEu,
    0xF158DBC0u, 0x47FE2763u, 0x9FC10C2Du, 0x2967F08Eu, 0x2C6B741Au, 0x9ACD88B9u,
    0x42F2A3F7u, 0xF4545F54u, 0x48EBAADFu, 0xFE4D567Cu, 0x26727D32u, 0x90D48191u,
    0x95D80505u, 0x237EF9A6u, 0xFB41D2E8u, 0x4DE72E4Bu, 0x608F8E7Fu, 0xD62972DCu,
    0x0E165992u, 0xB8B0A531u, 0xBDBC21A5u, 0x0B1ADD06u, 0xD325F648u, 0x65830AEBu,
    0xD93CFF60u, 0x6F9A03C3u, 0xB7A5288Du, 0x0103D42Eu, 0x040F50BAu, 0xB2A9AC19u,
    0x6A968757u, 0xDC307BF4u, 0x103D42EAu, 0xA69BBE49u, 0x7EA49507u, 0xC80269A4u,
    0xCD0EED30u, 0x7BA81193u, 0xA3973ADDu, 0x1531C67Eu, 0xA98E33F5u, 0x1F28CF56u,
    0xC717E418u, 0x71B118BBu, 0x74BD9C2Fu, 0xC21B608Cu, 0x1A244BC2u, 0xAC82B761u,
    0x40F50BAAu, 0xF653F709u, 0x2E6CDC47u, 0x98CA20E4u, 0x9DC6A470u, 0x2B6058D3u,
    0xF35F739Du, 0x45F98F3Eu, 0xF9467AB5u, 0x4FE08616u, 0x97DFAD58u, 0x217951FBu,
    0x2475D56Fu, 0x92D329CCu, 0x4AEC0282u, 0xFC4AFE21u, 0x3047C73Fu, 0x86E13B9Cu,
    0x5EDE10D2u, 0xE878EC71u, 0xED7468E5u, 0x5BD29446u, 0x83EDBF08u, 0x354B43ABu,
    0x89F4B620u, 0x3F524A83u, 0xE76D61CDu, 0x51CB9D6Eu, 0x54C719FAu, 0xE261E559u,
    0x3A5ECE17u, 0x8CF832B4u, 0xA1909280u, 0x17366E23u, 0xCF09456Du, 0x79AFB9CEu,
    0x7CA33D5Au, 0xCA05C1F9u, 0x123AEAB7u, 0xA49C1614u, 0x1823E39Fu, 0xAE851F3Cu,
    0x76BA3472u, 0xC01CC8D1u, 0xC5104C45u, 0x73B6B0E6u, 0xAB899BA8u, 0x1D2F670Bu,
    0xD1225E15u, 0x6784A2B6u, 0xBFBB89F8u, 0x091D755Bu, 0x0C11F1CFu, 0xBAB70D6Cu,
    0x62882622u, 0xD42EDA81u, 0x68912F0Au, 0xDE37D3A9u, 0x0608F8E7u, 0xB0AE0444u,
    0xB5A280D0u, 0x03047C73u, 0xDB3B573Du, 0x6D9DAB9Eu,
};
inline uint32_t crcSlotTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
