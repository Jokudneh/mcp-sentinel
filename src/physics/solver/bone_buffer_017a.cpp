// src/physics/solver/bone_buffer_017a.cpp
// ath engine 41.30-beta -- physics/solver
#include <utility>
#include <cstdint>
#include <thread>
#include <new>
#include <array>
#include <cstddef>
#include <atomic>
#include <condition_variable>
#include "ath/net/replica_allocator_0e2f.h"
#include "ath/core/epoch_mixer_0300.h"

namespace ath::physics {

static constexpr const char* kBuild_017a = "41.30-beta";

// IslandGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbIslandGrid { float min[3]; float max[3]; uint32_t id; };
class IslandGrid {
public:
    explicit IslandGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// BatchGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbBatchGrid { float min[3]; float max[3]; uint32_t id; };
class BatchGrid {
public:
    explicit BatchGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGrid* b) {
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
    struct Item { uint64_t k; const AabbBatchGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGrid& a, const AabbBatchGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashSocketMixLinear(const void* data, size_t n, uint32_t seed = 0xD3C23243u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xABFFCF21u; k = (k << 15) | (k >> 17); k *= 0x04CCBE59u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6D6FBF1Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xABFFCF21u; t = (t << 15) | (t >> 17); t *= 0x04CCBE59u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTable: reflected CRC table for polynomial 0x69CFF129.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x43FDD54Au, 0x546448C7u, 0x17999D8Du, 0x7B5773DDu, 0x38AAA697u,
    0x2F333B1Au, 0x6CCEEE50u, 0x253105E9u, 0x66CCD0A3u, 0x71554D2Eu, 0x32A89864u,
    0x5E667634u, 0x1D9BA37Eu, 0x0A023EF3u, 0x49FFEBB9u, 0x4A620BD2u, 0x099FDE98u,
    0x1E064315u, 0x5DFB965Fu, 0x3135780Fu, 0x72C8AD45u, 0x655130C8u, 0x26ACE582u,
    0x6F530E3Bu, 0x2CAEDB71u, 0x3B3746FCu, 0x78CA93B6u, 0x14047DE6u, 0x57F9A8ACu,
    0x40603521u, 0x039DE06Bu, 0x475BF5F7u, 0x04A620BDu, 0x133FBD30u, 0x50C2687Au,
    0x3C0C862Au, 0x7FF15360u, 0x6868CEEDu, 0x2B951BA7u, 0x626AF01Eu, 0x21972554u,
    0x360EB8D9u, 0x75F36D93u, 0x193D83C3u, 0x5AC05689u, 0x4D59CB04u, 0x0EA41E4Eu,
    0x0D39FE25u, 0x4EC42B6Fu, 0x595DB6E2u, 0x1AA063A8u, 0x766E8DF8u, 0x359358B2u,
    0x220AC53Fu, 0x61F71075u, 0x2808FBCCu, 0x6BF52E86u, 0x7C6CB30Bu, 0x3F916641u,
    0x535F8811u, 0x10A25D5Bu, 0x073BC0D6u, 0x44C6159Cu, 0x5D2809BDu, 0x1ED5DCF7u,
    0x094C417Au, 0x4AB19430u, 0x267F7A60u, 0x6582AF2Au, 0x721B32A7u, 0x31E6E7EDu,
    0x78190C54u, 0x3BE4D91Eu, 0x2C7D4493u, 0x6F8091D9u, 0x034E7F89u, 0x40B3AAC3u,
    0x572A374Eu, 0x14D7E204u, 0x174A026Fu, 0x54B7D725u, 0x432E4AA8u, 0x00D39FE2u,
    0x6C1D71B2u, 0x2FE0A4F8u, 0x38793975u, 0x7B84EC3Fu, 0x327B0786u, 0x7186D2CCu,
    0x661F4F41u, 0x25E29A0Bu, 0x492C745Bu, 0x0AD1A111u, 0x1D483C9Cu, 0x5EB5E9D6u,
    0x1A73FC4Au, 0x598E2900u, 0x4E17B48Du, 0x0DEA61C7u, 0x61248F97u, 0x22D95ADDu,
    0x3540C750u, 0x76BD121Au, 0x3F42F9A3u, 0x7CBF2CE9u, 0x6B26B164u, 0x28DB642Eu,
    0x44158A7Eu, 0x07E85F34u, 0x1071C2B9u, 0x538C17F3u, 0x5011F798u, 0x13EC22D2u,
    0x0475BF5Fu, 0x47886A15u, 0x2B468445u, 0x68BB510Fu, 0x7F22CC82u, 0x3CDF19C8u,
    0x7520F271u, 0x36DD273Bu, 0x2144BAB6u, 0x62B96FFCu, 0x0E7781ACu, 0x4D8A54E6u,
    0x5A13C96Bu, 0x19EE1C21u, 0x69CFF129u, 0x2A322463u, 0x3DABB9EEu, 0x7E566CA4u,
    0x129882F4u, 0x516557BEu, 0x46FCCA33u, 0x05011F79u, 0x4CFEF4C0u, 0x0F03218Au,
    0x189ABC07u, 0x5B67694Du, 0x37A9871Du, 0x74545257u, 0x63CDCFDAu, 0x20301A90u,
    0x23ADFAFBu, 0x60502FB1u, 0x77C9B23Cu, 0x34346776u, 0x58FA8926u, 0x1B075C6Cu,
    0x0C9EC1E1u, 0x4F6314ABu, 0x069CFF12u, 0x45612A58u, 0x52F8B7D5u, 0x1105629Fu,
    0x7DCB8CCFu, 0x3E365985u, 0x29AFC408u, 0x6A521142u, 0x2E9404DEu, 0x6D69D194u,
    0x7AF04C19u, 0x390D9953u, 0x55C37703u, 0x163EA249u, 0x01A73FC4u, 0x425AEA8Eu,
    0x0BA50137u, 0x4858D47Du, 0x5FC149F0u, 0x1C3C9CBAu, 0x70F272EAu, 0x330FA7A0u,
    0x24963A2Du, 0x676BEF67u, 0x64F60F0Cu, 0x270BDA46u, 0x309247CBu, 0x736F9281u,
    0x1FA17CD1u, 0x5C5CA99Bu, 0x4BC53416u, 0x0838E15Cu, 0x41C70AE5u, 0x023ADFAFu,
    0x15A34222u, 0x565E9768u, 0x3A907938u, 0x796DAC72u, 0x6EF431FFu, 0x2D09E4B5u,
    0x34E7F894u, 0x771A2DDEu, 0x6083B053u, 0x237E6519u, 0x4FB08B49u, 0x0C4D5E03u,
    0x1BD4C38Eu, 0x582916C4u, 0x11D6FD7Du, 0x522B2837u, 0x45B2B5BAu, 0x064F60F0u,
    0x6A818EA0u, 0x297C5BEAu, 0x3EE5C667u, 0x7D18132Du, 0x7E85F346u, 0x3D78260Cu,
    0x2AE1BB81u, 0x691C6ECBu, 0x05D2809Bu, 0x462F55D1u, 0x51B6C85Cu, 0x124B1D16u,
    0x5BB4F6AFu, 0x184923E5u, 0x0FD0BE68u, 0x4C2D6B22u, 0x20E38572u, 0x631E5038u,
    0x7487CDB5u, 0x377A18FFu, 0x73BC0D63u, 0x3041D829u, 0x27D845A4u, 0x642590EEu,
    0x08EB7EBEu, 0x4B16ABF4u, 0x5C8F3679u, 0x1F72E333u, 0x568D088Au, 0x1570DDC0u,
    0x02E9404Du, 0x41149507u, 0x2DDA7B57u, 0x6E27AE1Du, 0x79BE3390u, 0x3A43E6DAu,
    0x39DE06B1u, 0x7A23D3FBu, 0x6DBA4E76u, 0x2E479B3Cu, 0x4289756Cu, 0x0174A026u,
    0x16ED3DABu, 0x5510E8E1u, 0x1CEF0358u, 0x5F12D612u, 0x488B4B9Fu, 0x0B769ED5u,
    0x67B87085u, 0x2445A5CFu, 0x33DC3842u, 0x7021ED08u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketTableShared: reflected CRC table for polynomial 0x22A541BF.
static const uint32_t kPacketTableShared[256] = {
    0x00000000u, 0x226A9E3Au, 0x019FBF0Bu, 0x23F52131u, 0x033F7E16u, 0x2155E02Cu,
    0x02A0C11Du, 0x20CA5F27u, 0x067EFC2Cu, 0x24146216u, 0x07E14327u, 0x258BDD1Du,
    0x0541823Au, 0x272B1C00u, 0x04DE3D31u, 0x26B4A30Bu, 0x0CFDF858u, 0x2E976662u,
    0x0D624753u, 0x2F08D969u, 0x0FC2864Eu, 0x2DA81874u, 0x0E5D3945u, 0x2C37A77Fu,
    0x0A830474u, 0x28E99A4Eu, 0x0B1CBB7Fu, 0x29762545u, 0x09BC7A62u, 0x2BD6E458u,
    0x0823C569u, 0x2A495B53u, 0x19FBF0B0u, 0x3B916E8Au, 0x18644FBBu, 0x3A0ED181u,
    0x1AC48EA6u, 0x38AE109Cu, 0x1B5B31ADu, 0x3931AF97u, 0x1F850C9Cu, 0x3DEF92A6u,
    0x1E1AB397u, 0x3C702DADu, 0x1CBA728Au, 0x3ED0ECB0u, 0x1D25CD81u, 0x3F4F53BBu,
    0x150608E8u, 0x376C96D2u, 0x1499B7E3u, 0x36F329D9u, 0x163976FEu, 0x3453E8C4u,
    0x17A6C9F5u, 0x35CC57CFu, 0x1378F4C4u, 0x31126AFEu, 0x12E74BCFu, 0x308DD5F5u,
    0x10478AD2u, 0x322D14E8u, 0x11D835D9u, 0x33B2ABE3u, 0x33F7E160u, 0x119D7F5Au,
    0x32685E6Bu, 0x1002C051u, 0x30C89F76u, 0x12A2014Cu, 0x3157207Du, 0x133DBE47u,
    0x35891D4Cu, 0x17E38376u, 0x3416A247u, 0x167C3C7Du, 0x36B6635Au, 0x14DCFD60u,
    0x3729DC51u, 0x1543426Bu, 0x3F0A1938u, 0x1D608702u, 0x3E95A633u, 0x1CFF3809u,
    0x3C35672Eu, 0x1E5FF914u, 0x3DAAD825u, 0x1FC0461Fu, 0x3974E514u, 0x1B1E7B2Eu,
    0x38EB5A1Fu, 0x1A81C425u, 0x3A4B9B02u, 0x18210538u, 0x3BD42409u, 0x19BEBA33u,
    0x2A0C11D0u, 0x08668FEAu, 0x2B93AEDBu, 0x09F930E1u, 0x29336FC6u, 0x0B59F1FCu,
    0x28ACD0CDu, 0x0AC64EF7u, 0x2C72EDFCu, 0x0E1873C6u, 0x2DED52F7u, 0x0F87CCCDu,
    0x2F4D93EAu, 0x0D270DD0u, 0x2ED22CE1u, 0x0CB8B2DBu, 0x26F1E988u, 0x049B77B2u,
    0x276E5683u, 0x0504C8B9u, 0x25CE979Eu, 0x07A409A4u, 0x24512895u, 0x063BB6AFu,
    0x208F15A4u, 0x02E58B9Eu, 0x2110AAAFu, 0x037A3495u, 0x23B06BB2u, 0x01DAF588u,
    0x222FD4B9u, 0x00454A83u, 0x22A541BFu, 0x00CFDF85u, 0x233AFEB4u, 0x0150608Eu,
    0x219A3FA9u, 0x03F0A193u, 0x200580A2u, 0x026F1E98u, 0x24DBBD93u, 0x06B123A9u,
    0x25440298u, 0x072E9CA2u, 0x27E4C385u, 0x058E5DBFu, 0x267B7C8Eu, 0x0411E2B4u,
    0x2E58B9E7u, 0x0C3227DDu, 0x2FC706ECu, 0x0DAD98D6u, 0x2D67C7F1u, 0x0F0D59CBu,
    0x2CF878FAu, 0x0E92E6C0u, 0x282645CBu, 0x0A4CDBF1u, 0x29B9FAC0u, 0x0BD364FAu,
    0x2B193BDDu, 0x0973A5E7u, 0x2A8684D6u, 0x08EC1AECu, 0x3B5EB10Fu, 0x19342F35u,
    0x3AC10E04u, 0x18AB903Eu, 0x3861CF19u, 0x1A0B5123u, 0x39FE7012u, 0x1B94EE28u,
    0x3D204D23u, 0x1F4AD319u, 0x3CBFF228u, 0x1ED56C12u, 0x3E1F3335u, 0x1C75AD0Fu,
    0x3F808C3Eu, 0x1DEA1204u, 0x37A34957u, 0x15C9D76Du, 0x363CF65Cu, 0x14566866u,
    0x349C3741u, 0x16F6A97Bu, 0x3503884Au, 0x17691670u, 0x31DDB57Bu, 0x13B72B41u,
    0x30420A70u, 0x1228944Au, 0x32E2CB6Du, 0x10885557u, 0x337D7466u, 0x1117EA5Cu,
    0x1152A0DFu, 0x33383EE5u, 0x10CD1FD4u, 0x32A781EEu, 0x126DDEC9u, 0x300740F3u,
    0x13F261C2u, 0x3198FFF8u, 0x172C5CF3u, 0x3546C2C9u, 0x16B3E3F8u, 0x34D97DC2u,
    0x141322E5u, 0x3679BCDFu, 0x158C9DEEu, 0x37E603D4u, 0x1DAF5887u, 0x3FC5C6BDu,
    0x1C30E78Cu, 0x3E5A79B6u, 0x1E902691u, 0x3CFAB8ABu, 0x1F0F999Au, 0x3D6507A0u,
    0x1BD1A4ABu, 0x39BB3A91u, 0x1A4E1BA0u, 0x3824859Au, 0x18EEDABDu, 0x3A844487u,
    0x197165B6u, 0x3B1BFB8Cu, 0x08A9506Fu, 0x2AC3CE55u, 0x0936EF64u, 0x2B5C715Eu,
    0x0B962E79u, 0x29FCB043u, 0x0A099172u, 0x28630F48u, 0x0ED7AC43u, 0x2CBD3279u,
    0x0F481348u, 0x2D228D72u, 0x0DE8D255u, 0x2F824C6Fu, 0x0C776D5Eu, 0x2E1DF364u,
    0x0454A837u, 0x263E360Du, 0x05CB173Cu, 0x27A18906u, 0x076BD621u, 0x2501481Bu,
    0x06F4692Au, 0x249EF710u, 0x022A541Bu, 0x2040CA21u, 0x03B5EB10u, 0x21DF752Au,
    0x01152A0Du, 0x237FB437u, 0x008A9506u, 0x22E00B3Cu,
};
inline uint32_t crcPacketTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

enum class SlotKindLocal : uint16_t {
    Visible = 0,
    Awake = 4,
    Draining = 5,
    Authoritative = 12,
    Ready = 8,
    Resolved = 20,
    Ordered = 24,
    Resident = 28,
    Looping = 16,
    Static = 9,
    None = 21,
    Lost = 44,
    Dynamic = 25,
    Shared = 13,
    Queued = 14,
    Active = 15,
    Closed = 32,
    Idle = 17,
    Duplicate = 18,
    Streaming = 19,
    Locked = 80,
    Predicted = 42,
    Clean = 22,
    Occluded = 92,
    Muted = 48,
    Sequenced = 26,
    Staged = 52,
    Unreliable = 108,
    Pending = 56,
    Stalled = 116,
    OneShot = 30,
    Kinematic = 31,
    Late = 33,
    Open = 132,
    Corrected = 136,
    Unique = 35
};
inline const char* toString(SlotKindLocal v) {
    switch (v) {
        case SlotKindLocal::Visible: return "Visible";
        case SlotKindLocal::Awake: return "Awake";
        case SlotKindLocal::Draining: return "Draining";
        case SlotKindLocal::Authoritative: return "Authoritative";
        case SlotKindLocal::Ready: return "Ready";
        case SlotKindLocal::Resolved: return "Resolved";
        case SlotKindLocal::Ordered: return "Ordered";
        case SlotKindLocal::Resident: return "Resident";
        case SlotKindLocal::Looping: return "Looping";
        case SlotKindLocal::Static: return "Static";
        case SlotKindLocal::None: return "None";
        case SlotKindLocal::Lost: return "Lost";
        case SlotKindLocal::Dynamic: return "Dynamic";
        case SlotKindLocal::Shared: return "Shared";
        case SlotKindLocal::Queued: return "Queued";
        case SlotKindLocal::Active: return "Active";
        case SlotKindLocal::Closed: return "Closed";
        case SlotKindLocal::Idle: return "Idle";
        case SlotKindLocal::Duplicate: return "Duplicate";
        case SlotKindLocal::Streaming: return "Streaming";
        case SlotKindLocal::Locked: return "Locked";
        case SlotKindLocal::Predicted: return "Predicted";
        case SlotKindLocal::Clean: return "Clean";
        case SlotKindLocal::Occluded: return "Occluded";
        case SlotKindLocal::Muted: return "Muted";
        case SlotKindLocal::Sequenced: return "Sequenced";
        case SlotKindLocal::Staged: return "Staged";
        case SlotKindLocal::Unreliable: return "Unreliable";
        case SlotKindLocal::Pending: return "Pending";
        case SlotKindLocal::Stalled: return "Stalled";
        case SlotKindLocal::OneShot: return "OneShot";
        case SlotKindLocal::Kinematic: return "Kinematic";
        case SlotKindLocal::Late: return "Late";
        case SlotKindLocal::Open: return "Open";
        case SlotKindLocal::Corrected: return "Corrected";
        case SlotKindLocal::Unique: return "Unique";
    }
    return "?";
}

// EntryVecShared: 3-component vector helpers.
struct EntryVecShared { float x, y, z; };
inline EntryVecShared operator+(EntryVecShared a, EntryVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecShared operator-(EntryVecShared a, EntryVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecShared operator*(EntryVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecShared a, EntryVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecShared cross(EntryVecShared a, EntryVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecShared a) { return std::sqrt(dot(a, a)); }
inline EntryVecShared normalize(EntryVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecShared{0, 0, 0}; }
inline EntryVecShared lerp(EntryVecShared a, EntryVecShared b, float t) { return a + (b - a) * t; }

// VoiceGridMt: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbVoiceGridMt { float min[3]; float max[3]; uint32_t id; };
class VoiceGridMt {
public:
    explicit VoiceGridMt(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridMt* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridMt& a, const AabbVoiceGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ContactVecLocal: 3-component vector helpers.
struct ContactVecLocal { float x, y, z; };
inline ContactVecLocal operator+(ContactVecLocal a, ContactVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecLocal operator-(ContactVecLocal a, ContactVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecLocal operator*(ContactVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecLocal a, ContactVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecLocal cross(ContactVecLocal a, ContactVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecLocal a) { return std::sqrt(dot(a, a)); }
inline ContactVecLocal normalize(ContactVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecLocal{0, 0, 0}; }
inline ContactVecLocal lerp(ContactVecLocal a, ContactVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashCellMixShared(const void* data, size_t n, uint32_t seed = 0xBCFDDFB6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x391E4AF5u; k = (k << 13) | (k >> 19); k *= 0x7F51415Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x15B221EFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x391E4AF5u; t = (t << 13) | (t >> 19); t *= 0x7F51415Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableFast: reflected CRC table for polynomial 0xE2AD50BB.
static const uint32_t kSpanTableFast[256] = {
    0x00000000u, 0x4598C69Bu, 0x8B318D36u, 0xCEA94BADu, 0xD339BB1Bu, 0x96A17D80u,
    0x5808362Du, 0x1D90F0B6u, 0x6329D741u, 0x26B111DAu, 0xE8185A77u, 0xAD809CECu,
    0xB0106C5Au, 0xF588AAC1u, 0x3B21E16Cu, 0x7EB927F7u, 0xC653AE82u, 0x83CB6819u,
    0x4D6223B4u, 0x08FAE52Fu, 0x156A1599u, 0x50F2D302u, 0x9E5B98AFu, 0xDBC35E34u,
    0xA57A79C3u, 0xE0E2BF58u, 0x2E4BF4F5u, 0x6BD3326Eu, 0x7643C2D8u, 0x33DB0443u,
    0xFD724FEEu, 0xB8EA8975u, 0x49FDFC73u, 0x0C653AE8u, 0xC2CC7145u, 0x8754B7DEu,
    0x9AC44768u, 0xDF5C81F3u, 0x11F5CA5Eu, 0x546D0CC5u, 0x2AD42B32u, 0x6F4CEDA9u,
    0xA1E5A604u, 0xE47D609Fu, 0xF9ED9029u, 0xBC7556B2u, 0x72DC1D1Fu, 0x3744DB84u,
    0x8FAE52F1u, 0xCA36946Au, 0x049FDFC7u, 0x4107195Cu, 0x5C97E9EAu, 0x190F2F71u,
    0xD7A664DCu, 0x923EA247u, 0xEC8785B0u, 0xA91F432Bu, 0x67B60886u, 0x222ECE1Du,
    0x3FBE3EABu, 0x7A26F830u, 0xB48FB39Du, 0xF1177506u, 0x93FBF8E6u, 0xD6633E7Du,
    0x18CA75D0u, 0x5D52B34Bu, 0x40C243FDu, 0x055A8566u, 0xCBF3CECBu, 0x8E6B0850u,
    0xF0D22FA7u, 0xB54AE93Cu, 0x7BE3A291u, 0x3E7B640Au, 0x23EB94BCu, 0x66735227u,
    0xA8DA198Au, 0xED42DF11u, 0x55A85664u, 0x103090FFu, 0xDE99DB52u, 0x9B011DC9u,
    0x8691ED7Fu, 0xC3092BE4u, 0x0DA06049u, 0x4838A6D2u, 0x36818125u, 0x731947BEu,
    0xBDB00C13u, 0xF828CA88u, 0xE5B83A3Eu, 0xA020FCA5u, 0x6E89B708u, 0x2B117193u,
    0xDA060495u, 0x9F9EC20Eu, 0x513789A3u, 0x14AF4F38u, 0x093FBF8Eu, 0x4CA77915u,
    0x820E32B8u, 0xC796F423u, 0xB92FD3D4u, 0xFCB7154Fu, 0x321E5EE2u, 0x77869879u,
    0x6A1668CFu, 0x2F8EAE54u, 0xE127E5F9u, 0xA4BF2362u, 0x1C55AA17u, 0x59CD6C8Cu,
    0x97642721u, 0xD2FCE1BAu, 0xCF6C110Cu, 0x8AF4D797u, 0x445D9C3Au, 0x01C55AA1u,
    0x7F7C7D56u, 0x3AE4BBCDu, 0xF44DF060u, 0xB1D536FBu, 0xAC45C64Du, 0xE9DD00D6u,
    0x27744B7Bu, 0x62EC8DE0u, 0xE2AD50BBu, 0xA7359620u, 0x699CDD8Du, 0x2C041B16u,
    0x3194EBA0u, 0x740C2D3Bu, 0xBAA56696u, 0xFF3DA00Du, 0x818487FAu, 0xC41C4161u,
    0x0AB50ACCu, 0x4F2DCC57u, 0x52BD3CE1u, 0x1725FA7Au, 0xD98CB1D7u, 0x9C14774Cu,
    0x24FEFE39u, 0x616638A2u, 0xAFCF730Fu, 0xEA57B594u, 0xF7C74522u, 0xB25F83B9u,
    0x7CF6C814u, 0x396E0E8Fu, 0x47D72978u, 0x024FEFE3u, 0xCCE6A44Eu, 0x897E62D5u,
    0x94EE9263u, 0xD17654F8u, 0x1FDF1F55u, 0x5A47D9CEu, 0xAB50ACC8u, 0xEEC86A53u,
    0x206121FEu, 0x65F9E765u, 0x786917D3u, 0x3DF1D148u, 0xF3589AE5u, 0xB6C05C7Eu,
    0xC8797B89u, 0x8DE1BD12u, 0x4348F6BFu, 0x06D03024u, 0x1B40C092u, 0x5ED80609u,
    0x90714DA4u, 0xD5E98B3Fu, 0x6D03024Au, 0x289BC4D1u, 0xE6328F7Cu, 0xA3AA49E7u,
    0xBE3AB951u, 0xFBA27FCAu, 0x350B3467u, 0x7093F2FCu, 0x0E2AD50Bu, 0x4BB21390u,
    0x851B583Du, 0xC0839EA6u, 0xDD136E10u, 0x988BA88Bu, 0x5622E326u, 0x13BA25BDu,
    0x7156A85Du, 0x34CE6EC6u, 0xFA67256Bu, 0xBFFFE3F0u, 0xA26F1346u, 0xE7F7D5DDu,
    0x295E9E70u, 0x6CC658EBu, 0x127F7F1Cu, 0x57E7B987u, 0x994EF22Au, 0xDCD634B1u,
    0xC146C407u, 0x84DE029Cu, 0x4A774931u, 0x0FEF8FAAu, 0xB70506DFu, 0xF29DC044u,
    0x3C348BE9u, 0x79AC4D72u, 0x643CBDC4u, 0x21A47B5Fu, 0xEF0D30F2u, 0xAA95F669u,
    0xD42CD19Eu, 0x91B41705u, 0x5F1D5CA8u, 0x1A859A33u, 0x07156A85u, 0x428DAC1Eu,
    0x8C24E7B3u, 0xC9BC2128u, 0x38AB542Eu, 0x7D3392B5u, 0xB39AD918u, 0xF6021F83u,
    0xEB92EF35u, 0xAE0A29AEu, 0x60A36203u, 0x253BA498u, 0x5B82836Fu, 0x1E1A45F4u,
    0xD0B30E59u, 0x952BC8C2u, 0x88BB3874u, 0xCD23FEEFu, 0x038AB542u, 0x461273D9u,
    0xFEF8FAACu, 0xBB603C37u, 0x75C9779Au, 0x3051B101u, 0x2DC141B7u, 0x6859872Cu,
    0xA6F0CC81u, 0xE3680A1Au, 0x9DD12DEDu, 0xD849EB76u, 0x16E0A0DBu, 0x53786640u,
    0x4EE896F6u, 0x0B70506Du, 0xC5D91BC0u, 0x8041DD5Bu,
};
inline uint32_t crcSpanTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
