// src/physics/solver/input_store_06a6.cpp
// ath engine 41.30-beta -- physics/solver
#include <mutex>
#include <thread>
#include <memory>
#include <atomic>
#include <cstdlib>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <vector>

namespace ath::physics {

static constexpr const char* kBuild_06a6 = "41.30-beta";

// PacketGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGrid* b) {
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
    struct Item { uint64_t k; const AabbPacketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGrid& a, const AabbPacketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashCellMixMt(const void* data, size_t n, uint32_t seed = 0x7563D838u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F2DA959u; k = (k << 14) | (k >> 18); k *= 0x7F29C8BFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB89CAD9Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F2DA959u; t = (t << 14) | (t >> 18); t *= 0x7F29C8BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenKindLite : uint16_t {
    Streaming = 0,
    Shared = 4,
    Predicted = 2,
    Interpolated = 3,
    Queued = 5,
    Locked = 10,
    Draining = 6,
    Kinematic = 7,
    Idle = 16,
    Ordered = 36,
    Dirty = 40,
    Dynamic = 11,
    Evicted = 24,
    Staged = 52,
    Active = 14,
    Ready = 30,
    Late = 32,
    Pending = 17,
    Stalled = 18,
    Corrected = 19,
    Ducked = 20,
    Lost = 21,
    Authoritative = 22,
    OneShot = 23,
    Culled = 48,
    Sequenced = 100,
    Retired = 26,
    Static = 108,
    Sleeping = 28,
    Visible = 29,
    Resolved = 120,
    None = 62,
    Trigger = 64,
    Sensor = 132,
    Duplicate = 136,
    Faded = 70
};
inline const char* toString(TokenKindLite v) {
    switch (v) {
        case TokenKindLite::Streaming: return "Streaming";
        case TokenKindLite::Shared: return "Shared";
        case TokenKindLite::Predicted: return "Predicted";
        case TokenKindLite::Interpolated: return "Interpolated";
        case TokenKindLite::Queued: return "Queued";
        case TokenKindLite::Locked: return "Locked";
        case TokenKindLite::Draining: return "Draining";
        case TokenKindLite::Kinematic: return "Kinematic";
        case TokenKindLite::Idle: return "Idle";
        case TokenKindLite::Ordered: return "Ordered";
        case TokenKindLite::Dirty: return "Dirty";
        case TokenKindLite::Dynamic: return "Dynamic";
        case TokenKindLite::Evicted: return "Evicted";
        case TokenKindLite::Staged: return "Staged";
        case TokenKindLite::Active: return "Active";
        case TokenKindLite::Ready: return "Ready";
        case TokenKindLite::Late: return "Late";
        case TokenKindLite::Pending: return "Pending";
        case TokenKindLite::Stalled: return "Stalled";
        case TokenKindLite::Corrected: return "Corrected";
        case TokenKindLite::Ducked: return "Ducked";
        case TokenKindLite::Lost: return "Lost";
        case TokenKindLite::Authoritative: return "Authoritative";
        case TokenKindLite::OneShot: return "OneShot";
        case TokenKindLite::Culled: return "Culled";
        case TokenKindLite::Sequenced: return "Sequenced";
        case TokenKindLite::Retired: return "Retired";
        case TokenKindLite::Static: return "Static";
        case TokenKindLite::Sleeping: return "Sleeping";
        case TokenKindLite::Visible: return "Visible";
        case TokenKindLite::Resolved: return "Resolved";
        case TokenKindLite::None: return "None";
        case TokenKindLite::Trigger: return "Trigger";
        case TokenKindLite::Sensor: return "Sensor";
        case TokenKindLite::Duplicate: return "Duplicate";
        case TokenKindLite::Faded: return "Faded";
    }
    return "?";
}

enum class InputModeFast : uint16_t {
    Ducked = 0,
    Ready = 1,
    Locked = 8,
    Sequenced = 3,
    Visible = 16,
    Authoritative = 5,
    Retired = 12,
    Dirty = 14,
    Corrected = 17,
    Streaming = 9,
    Faded = 10,
    Duplicate = 22,
    Looping = 24,
    Resolved = 13,
    None = 15,
    Reliable = 60,
    Late = 18,
    Dynamic = 19,
    Unreliable = 20
};
inline const char* toString(InputModeFast v) {
    switch (v) {
        case InputModeFast::Ducked: return "Ducked";
        case InputModeFast::Ready: return "Ready";
        case InputModeFast::Locked: return "Locked";
        case InputModeFast::Sequenced: return "Sequenced";
        case InputModeFast::Visible: return "Visible";
        case InputModeFast::Authoritative: return "Authoritative";
        case InputModeFast::Retired: return "Retired";
        case InputModeFast::Dirty: return "Dirty";
        case InputModeFast::Corrected: return "Corrected";
        case InputModeFast::Streaming: return "Streaming";
        case InputModeFast::Faded: return "Faded";
        case InputModeFast::Duplicate: return "Duplicate";
        case InputModeFast::Looping: return "Looping";
        case InputModeFast::Resolved: return "Resolved";
        case InputModeFast::None: return "None";
        case InputModeFast::Reliable: return "Reliable";
        case InputModeFast::Late: return "Late";
        case InputModeFast::Dynamic: return "Dynamic";
        case InputModeFast::Unreliable: return "Unreliable";
    }
    return "?";
}

// InputGridShared: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbInputGridShared { float min[3]; float max[3]; uint32_t id; };
class InputGridShared {
public:
    explicit InputGridShared(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGridShared* b) {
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
    struct Item { uint64_t k; const AabbInputGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGridShared& a, const AabbInputGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSpanGrid { float min[3]; float max[3]; uint32_t id; };
class SpanGrid {
public:
    explicit SpanGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGrid* b) {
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
    struct Item { uint64_t k; const AabbSpanGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGrid& a, const AabbSpanGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x3AB84DEDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC30C84A9u; k = (k << 13) | (k >> 19); k *= 0x6BD7F7E9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7283CD5Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC30C84A9u; t = (t << 13) | (t >> 19); t *= 0x6BD7F7E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameTable: reflected CRC table for polynomial 0x1B2A0515.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x052C6DD1u, 0x0A58DBA2u, 0x0F74B673u, 0x14B1B744u, 0x119DDA95u,
    0x1EE96CE6u, 0x1BC50137u, 0x1F3764A3u, 0x1A1B0972u, 0x156FBF01u, 0x1043D2D0u,
    0x0B86D3E7u, 0x0EAABE36u, 0x01DE0845u, 0x04F26594u, 0x083AC36Du, 0x0D16AEBCu,
    0x026218CFu, 0x074E751Eu, 0x1C8B7429u, 0x19A719F8u, 0x16D3AF8Bu, 0x13FFC25Au,
    0x170DA7CEu, 0x1221CA1Fu, 0x1D557C6Cu, 0x187911BDu, 0x03BC108Au, 0x06907D5Bu,
    0x09E4CB28u, 0x0CC8A6F9u, 0x107586DAu, 0x1559EB0Bu, 0x1A2D5D78u, 0x1F0130A9u,
    0x04C4319Eu, 0x01E85C4Fu, 0x0E9CEA3Cu, 0x0BB087EDu, 0x0F42E279u, 0x0A6E8FA8u,
    0x051A39DBu, 0x0036540Au, 0x1BF3553Du, 0x1EDF38ECu, 0x11AB8E9Fu, 0x1487E34Eu,
    0x184F45B7u, 0x1D632866u, 0x12179E15u, 0x173BF3C4u, 0x0CFEF2F3u, 0x09D29F22u,
    0x06A62951u, 0x038A4480u, 0x07782114u, 0x02544CC5u, 0x0D20FAB6u, 0x080C9767u,
    0x13C99650u, 0x16E5FB81u, 0x19914DF2u, 0x1CBD2023u, 0x16BF079Fu, 0x13936A4Eu,
    0x1CE7DC3Du, 0x19CBB1ECu, 0x020EB0DBu, 0x0722DD0Au, 0x08566B79u, 0x0D7A06A8u,
    0x0988633Cu, 0x0CA40EEDu, 0x03D0B89Eu, 0x06FCD54Fu, 0x1D39D478u, 0x1815B9A9u,
    0x17610FDAu, 0x124D620Bu, 0x1E85C4F2u, 0x1BA9A923u, 0x14DD1F50u, 0x11F17281u,
    0x0A3473B6u, 0x0F181E67u, 0x006CA814u, 0x0540C5C5u, 0x01B2A051u, 0x049ECD80u,
    0x0BEA7BF3u, 0x0EC61622u, 0x15031715u, 0x102F7AC4u, 0x1F5BCCB7u, 0x1A77A166u,
    0x06CA8145u, 0x03E6EC94u, 0x0C925AE7u, 0x09BE3736u, 0x127B3601u, 0x17575BD0u,
    0x1823EDA3u, 0x1D0F8072u, 0x19FDE5E6u, 0x1CD18837u, 0x13A53E44u, 0x16895395u,
    0x0D4C52A2u, 0x08603F73u, 0x07148900u, 0x0238E4D1u, 0x0EF04228u, 0x0BDC2FF9u,
    0x04A8998Au, 0x0184F45Bu, 0x1A41F56Cu, 0x1F6D98BDu, 0x10192ECEu, 0x1535431Fu,
    0x11C7268Bu, 0x14EB4B5Au, 0x1B9FFD29u, 0x1EB390F8u, 0x057691CFu, 0x005AFC1Eu,
    0x0F2E4A6Du, 0x0A0227BCu, 0x1B2A0515u, 0x1E0668C4u, 0x1172DEB7u, 0x145EB366u,
    0x0F9BB251u, 0x0AB7DF80u, 0x05C369F3u, 0x00EF0422u, 0x041D61B6u, 0x01310C67u,
    0x0E45BA14u, 0x0B69D7C5u, 0x10ACD6F2u, 0x1580BB23u, 0x1AF40D50u, 0x1FD86081u,
    0x1310C678u, 0x163CABA9u, 0x19481DDAu, 0x1C64700Bu, 0x07A1713Cu, 0x028D1CEDu,
    0x0DF9AA9Eu, 0x08D5C74Fu, 0x0C27A2DBu, 0x090BCF0Au, 0x067F7979u, 0x035314A8u,
    0x1896159Fu, 0x1DBA784Eu, 0x12CECE3Du, 0x17E2A3ECu, 0x0B5F83CFu, 0x0E73EE1Eu,
    0x0107586Du, 0x042B35BCu, 0x1FEE348Bu, 0x1AC2595Au, 0x15B6EF29u, 0x109A82F8u,
    0x1468E76Cu, 0x11448ABDu, 0x1E303CCEu, 0x1B1C511Fu, 0x00D95028u, 0x05F53DF9u,
    0x0A818B8Au, 0x0FADE65Bu, 0x036540A2u, 0x06492D73u, 0x093D9B00u, 0x0C11F6D1u,
    0x17D4F7E6u, 0x12F89A37u, 0x1D8C2C44u, 0x18A04195u, 0x1C522401u, 0x197E49D0u,
    0x160AFFA3u, 0x13269272u, 0x08E39345u, 0x0DCFFE94u, 0x02BB48E7u, 0x07972536u,
    0x0D95028Au, 0x08B96F5Bu, 0x07CDD928u, 0x02E1B4F9u, 0x1924B5CEu, 0x1C08D81Fu,
    0x137C6E6Cu, 0x165003BDu, 0x12A26629u, 0x178E0BF8u, 0x18FABD8Bu, 0x1DD6D05Au,
    0x0613D16Du, 0x033FBCBCu, 0x0C4B0ACFu, 0x0967671Eu, 0x05AFC1E7u, 0x0083AC36u,
    0x0FF71A45u, 0x0ADB7794u, 0x111E76A3u, 0x14321B72u, 0x1B46AD01u, 0x1E6AC0D0u,
    0x1A98A544u, 0x1FB4C895u, 0x10C07EE6u, 0x15EC1337u, 0x0E291200u, 0x0B057FD1u,
    0x0471C9A2u, 0x015DA473u, 0x1DE08450u, 0x18CCE981u, 0x17B85FF2u, 0x12943223u,
    0x09513314u, 0x0C7D5EC5u, 0x0309E8B6u, 0x06258567u, 0x02D7E0F3u, 0x07FB8D22u,
    0x088F3B51u, 0x0DA35680u, 0x166657B7u, 0x134A3A66u, 0x1C3E8C15u, 0x1912E1C4u,
    0x15DA473Du, 0x10F62AECu, 0x1F829C9Fu, 0x1AAEF14Eu, 0x016BF079u, 0x04479DA8u,
    0x0B332BDBu, 0x0E1F460Au, 0x0AED239Eu, 0x0FC14E4Fu, 0x00B5F83Cu, 0x059995EDu,
    0x1E5C94DAu, 0x1B70F90Bu, 0x14044F78u, 0x112822A9u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
