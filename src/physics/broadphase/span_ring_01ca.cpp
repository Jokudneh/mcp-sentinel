// src/physics/broadphase/span_ring_01ca.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstdlib>
#include <mutex>
#include <array>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <thread>

namespace ath::physics {

static constexpr const char* kBuild_01ca = "41.30-beta";

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// PixelVecEx: 3-component vector helpers.
struct PixelVecEx { float x, y, z; };
inline PixelVecEx operator+(PixelVecEx a, PixelVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecEx operator-(PixelVecEx a, PixelVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecEx operator*(PixelVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecEx a, PixelVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecEx cross(PixelVecEx a, PixelVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecEx a) { return std::sqrt(dot(a, a)); }
inline PixelVecEx normalize(PixelVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecEx{0, 0, 0}; }
inline PixelVecEx lerp(PixelVecEx a, PixelVecEx b, float t) { return a + (b - a) * t; }

// TokenTable: reflected CRC table for polynomial 0xEBEDED8D.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x9B3C184Au, 0xE1A3EB8Fu, 0x7A9FF3C5u, 0x149C0C05u, 0x8FA0144Fu,
    0xF53FE78Au, 0x6E03FFC0u, 0x2938180Au, 0xB2040040u, 0xC89BF385u, 0x53A7EBCFu,
    0x3DA4140Fu, 0xA6980C45u, 0xDC07FF80u, 0x473BE7CAu, 0x52703014u, 0xC94C285Eu,
    0xB3D3DB9Bu, 0x28EFC3D1u, 0x46EC3C11u, 0xDDD0245Bu, 0xA74FD79Eu, 0x3C73CFD4u,
    0x7B48281Eu, 0xE0743054u, 0x9AEBC391u, 0x01D7DBDBu, 0x6FD4241Bu, 0xF4E83C51u,
    0x8E77CF94u, 0x154BD7DEu, 0xA4E06028u, 0x3FDC7862u, 0x45438BA7u, 0xDE7F93EDu,
    0xB07C6C2Du, 0x2B407467u, 0x51DF87A2u, 0xCAE39FE8u, 0x8DD87822u, 0x16E46068u,
    0x6C7B93ADu, 0xF7478BE7u, 0x99447427u, 0x02786C6Du, 0x78E79FA8u, 0xE3DB87E2u,
    0xF690503Cu, 0x6DAC4876u, 0x1733BBB3u, 0x8C0FA3F9u, 0xE20C5C39u, 0x79304473u,
    0x03AFB7B6u, 0x9893AFFCu, 0xDFA84836u, 0x4494507Cu, 0x3E0BA3B9u, 0xA537BBF3u,
    0xCB344433u, 0x50085C79u, 0x2A97AFBCu, 0xB1ABB7F6u, 0x9E1B1B4Bu, 0x05270301u,
    0x7FB8F0C4u, 0xE484E88Eu, 0x8A87174Eu, 0x11BB0F04u, 0x6B24FCC1u, 0xF018E48Bu,
    0xB7230341u, 0x2C1F1B0Bu, 0x5680E8CEu, 0xCDBCF084u, 0xA3BF0F44u, 0x3883170Eu,
    0x421CE4CBu, 0xD920FC81u, 0xCC6B2B5Fu, 0x57573315u, 0x2DC8C0D0u, 0xB6F4D89Au,
    0xD8F7275Au, 0x43CB3F10u, 0x3954CCD5u, 0xA268D49Fu, 0xE5533355u, 0x7E6F2B1Fu,
    0x04F0D8DAu, 0x9FCCC090u, 0xF1CF3F50u, 0x6AF3271Au, 0x106CD4DFu, 0x8B50CC95u,
    0x3AFB7B63u, 0xA1C76329u, 0xDB5890ECu, 0x406488A6u, 0x2E677766u, 0xB55B6F2Cu,
    0xCFC49CE9u, 0x54F884A3u, 0x13C36369u, 0x88FF7B23u, 0xF26088E6u, 0x695C90ACu,
    0x075F6F6Cu, 0x9C637726u, 0xE6FC84E3u, 0x7DC09CA9u, 0x688B4B77u, 0xF3B7533Du,
    0x8928A0F8u, 0x1214B8B2u, 0x7C174772u, 0xE72B5F38u, 0x9DB4ACFDu, 0x0688B4B7u,
    0x41B3537Du, 0xDA8F4B37u, 0xA010B8F2u, 0x3B2CA0B8u, 0x552F5F78u, 0xCE134732u,
    0xB48CB4F7u, 0x2FB0ACBDu, 0xEBEDED8Du, 0x70D1F5C7u, 0x0A4E0602u, 0x91721E48u,
    0xFF71E188u, 0x644DF9C2u, 0x1ED20A07u, 0x85EE124Du, 0xC2D5F587u, 0x59E9EDCDu,
    0x23761E08u, 0xB84A0642u, 0xD649F982u, 0x4D75E1C8u, 0x37EA120Du, 0xACD60A47u,
    0xB99DDD99u, 0x22A1C5D3u, 0x583E3616u, 0xC3022E5Cu, 0xAD01D19Cu, 0x363DC9D6u,
    0x4CA23A13u, 0xD79E2259u, 0x90A5C593u, 0x0B99DDD9u, 0x71062E1Cu, 0xEA3A3656u,
    0x8439C996u, 0x1F05D1DCu, 0x659A2219u, 0xFEA63A53u, 0x4F0D8DA5u, 0xD43195EFu,
    0xAEAE662Au, 0x35927E60u, 0x5B9181A0u, 0xC0AD99EAu, 0xBA326A2Fu, 0x210E7265u,
    0x663595AFu, 0xFD098DE5u, 0x87967E20u, 0x1CAA666Au, 0x72A999AAu, 0xE99581E0u,
    0x930A7225u, 0x08366A6Fu, 0x1D7DBDB1u, 0x8641A5FBu, 0xFCDE563Eu, 0x67E24E74u,
    0x09E1B1B4u, 0x92DDA9FEu, 0xE8425A3Bu, 0x737E4271u, 0x3445A5BBu, 0xAF79BDF1u,
    0xD5E64E34u, 0x4EDA567Eu, 0x20D9A9BEu, 0xBBE5B1F4u, 0xC17A4231u, 0x5A465A7Bu,
    0x75F6F6C6u, 0xEECAEE8Cu, 0x94551D49u, 0x0F690503u, 0x616AFAC3u, 0xFA56E289u,
    0x80C9114Cu, 0x1BF50906u, 0x5CCEEECCu, 0xC7F2F686u, 0xBD6D0543u, 0x26511D09u,
    0x4852E2C9u, 0xD36EFA83u, 0xA9F10946u, 0x32CD110Cu, 0x2786C6D2u, 0xBCBADE98u,
    0xC6252D5Du, 0x5D193517u, 0x331ACAD7u, 0xA826D29Du, 0xD2B92158u, 0x49853912u,
    0x0EBEDED8u, 0x9582C692u, 0xEF1D3557u, 0x74212D1Du, 0x1A22D2DDu, 0x811ECA97u,
    0xFB813952u, 0x60BD2118u, 0xD11696EEu, 0x4A2A8EA4u, 0x30B57D61u, 0xAB89652Bu,
    0xC58A9AEBu, 0x5EB682A1u, 0x24297164u, 0xBF15692Eu, 0xF82E8EE4u, 0x631296AEu,
    0x198D656Bu, 0x82B17D21u, 0xECB282E1u, 0x778E9AABu, 0x0D11696Eu, 0x962D7124u,
    0x8366A6FAu, 0x185ABEB0u, 0x62C54D75u, 0xF9F9553Fu, 0x97FAAAFFu, 0x0CC6B2B5u,
    0x76594170u, 0xED65593Au, 0xAA5EBEF0u, 0x3162A6BAu, 0x4BFD557Fu, 0xD0C14D35u,
    0xBEC2B2F5u, 0x25FEAABFu, 0x5F61597Au, 0xC45D4130u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelMode : uint16_t {
    Reliable = 0,
    Shared = 1,
    Acked = 8,
    Late = 6,
    Sensor = 16,
    Idle = 5,
    OneShot = 24,
    Dynamic = 28,
    Unique = 17,
    Closed = 18,
    Visible = 40,
    Predicted = 11,
    Ready = 12,
    Corrected = 26,
    Culled = 14,
    Looping = 15,
    Draining = 32,
    Clean = 19,
    Duplicate = 36,
    Static = 20,
    Retired = 21,
    Authoritative = 22,
    None = 88,
    Interpolated = 92,
    Open = 25,
    Kinematic = 50,
    Awake = 27,
    Stalled = 54,
    Trigger = 112,
    Resident = 29,
    Staged = 120,
    Evicted = 62,
    Pending = 128,
    Queued = 33,
    Ducked = 34,
    Muted = 70,
    Ordered = 144,
    Resolved = 74,
    Sequenced = 76,
    Active = 39
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Reliable: return "Reliable";
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Visible: return "Visible";
        case ChannelMode::Predicted: return "Predicted";
        case ChannelMode::Ready: return "Ready";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Clean: return "Clean";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Retired: return "Retired";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::None: return "None";
        case ChannelMode::Interpolated: return "Interpolated";
        case ChannelMode::Open: return "Open";
        case ChannelMode::Kinematic: return "Kinematic";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Evicted: return "Evicted";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Queued: return "Queued";
        case ChannelMode::Ducked: return "Ducked";
        case ChannelMode::Muted: return "Muted";
        case ChannelMode::Ordered: return "Ordered";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Active: return "Active";
    }
    return "?";
}

// FenceGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGrid* b) {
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
    struct Item { uint64_t k; const AabbFenceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGrid& a, const AabbFenceGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchVecEx: 3-component vector helpers.
struct BatchVecEx { float x, y, z; };
inline BatchVecEx operator+(BatchVecEx a, BatchVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecEx operator-(BatchVecEx a, BatchVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecEx operator*(BatchVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecEx a, BatchVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecEx cross(BatchVecEx a, BatchVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecEx a) { return std::sqrt(dot(a, a)); }
inline BatchVecEx normalize(BatchVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecEx{0, 0, 0}; }
inline BatchVecEx lerp(BatchVecEx a, BatchVecEx b, float t) { return a + (b - a) * t; }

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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
