// src/physics/solver/entry_tree_00a8.cpp
// ath engine 41.30-beta -- physics/solver
#include <string>
#include <atomic>
#include <cmath>
#include <array>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <thread>
#include "ath/ui/island_planner_0094.h"
#include "ath/ui/channel_sampler_0527.h"

namespace ath::physics {

static constexpr const char* kBuild_00a8 = "41.30-beta";

// TokenTableLocal: reflected CRC table for polynomial 0x73603BAF.
static const uint32_t kTokenTableLocal[256] = {
    0x00000000u, 0x1DF34E72u, 0x3BE69CE4u, 0x2615D296u, 0x77CD39C8u, 0x6A3E77BAu,
    0x4C2BA52Cu, 0x51D8EB5Eu, 0x095A04CFu, 0x14A94ABDu, 0x32BC982Bu, 0x2F4FD659u,
    0x7E973D07u, 0x63647375u, 0x4571A1E3u, 0x5882EF91u, 0x12B4099Eu, 0x0F4747ECu,
    0x2952957Au, 0x34A1DB08u, 0x65793056u, 0x788A7E24u, 0x5E9FACB2u, 0x436CE2C0u,
    0x1BEE0D51u, 0x061D4323u, 0x200891B5u, 0x3DFBDFC7u, 0x6C233499u, 0x71D07AEBu,
    0x57C5A87Du, 0x4A36E60Fu, 0x2568133Cu, 0x389B5D4Eu, 0x1E8E8FD8u, 0x037DC1AAu,
    0x52A52AF4u, 0x4F566486u, 0x6943B610u, 0x74B0F862u, 0x2C3217F3u, 0x31C15981u,
    0x17D48B17u, 0x0A27C565u, 0x5BFF2E3Bu, 0x460C6049u, 0x6019B2DFu, 0x7DEAFCADu,
    0x37DC1AA2u, 0x2A2F54D0u, 0x0C3A8646u, 0x11C9C834u, 0x4011236Au, 0x5DE26D18u,
    0x7BF7BF8Eu, 0x6604F1FCu, 0x3E861E6Du, 0x2375501Fu, 0x05608289u, 0x1893CCFBu,
    0x494B27A5u, 0x54B869D7u, 0x72ADBB41u, 0x6F5EF533u, 0x4AD02678u, 0x5723680Au,
    0x7136BA9Cu, 0x6CC5F4EEu, 0x3D1D1FB0u, 0x20EE51C2u, 0x06FB8354u, 0x1B08CD26u,
    0x438A22B7u, 0x5E796CC5u, 0x786CBE53u, 0x659FF021u, 0x34471B7Fu, 0x29B4550Du,
    0x0FA1879Bu, 0x1252C9E9u, 0x58642FE6u, 0x45976194u, 0x6382B302u, 0x7E71FD70u,
    0x2FA9162Eu, 0x325A585Cu, 0x144F8ACAu, 0x09BCC4B8u, 0x513E2B29u, 0x4CCD655Bu,
    0x6AD8B7CDu, 0x772BF9BFu, 0x26F312E1u, 0x3B005C93u, 0x1D158E05u, 0x00E6C077u,
    0x6FB83544u, 0x724B7B36u, 0x545EA9A0u, 0x49ADE7D2u, 0x18750C8Cu, 0x058642FEu,
    0x23939068u, 0x3E60DE1Au, 0x66E2318Bu, 0x7B117FF9u, 0x5D04AD6Fu, 0x40F7E31Du,
    0x112F0843u, 0x0CDC4631u, 0x2AC994A7u, 0x373ADAD5u, 0x7D0C3CDAu, 0x60FF72A8u,
    0x46EAA03Eu, 0x5B19EE4Cu, 0x0AC10512u, 0x17324B60u, 0x312799F6u, 0x2CD4D784u,
    0x74563815u, 0x69A57667u, 0x4FB0A4F1u, 0x5243EA83u, 0x039B01DDu, 0x1E684FAFu,
    0x387D9D39u, 0x258ED34Bu, 0x73603BAFu, 0x6E9375DDu, 0x4886A74Bu, 0x5575E939u,
    0x04AD0267u, 0x195E4C15u, 0x3F4B9E83u, 0x22B8D0F1u, 0x7A3A3F60u, 0x67C97112u,
    0x41DCA384u, 0x5C2FEDF6u, 0x0DF706A8u, 0x100448DAu, 0x36119A4Cu, 0x2BE2D43Eu,
    0x61D43231u, 0x7C277C43u, 0x5A32AED5u, 0x47C1E0A7u, 0x16190BF9u, 0x0BEA458Bu,
    0x2DFF971Du, 0x300CD96Fu, 0x688E36FEu, 0x757D788Cu, 0x5368AA1Au, 0x4E9BE468u,
    0x1F430F36u, 0x02B04144u, 0x24A593D2u, 0x3956DDA0u, 0x56082893u, 0x4BFB66E1u,
    0x6DEEB477u, 0x701DFA05u, 0x21C5115Bu, 0x3C365F29u, 0x1A238DBFu, 0x07D0C3CDu,
    0x5F522C5Cu, 0x42A1622Eu, 0x64B4B0B8u, 0x7947FECAu, 0x289F1594u, 0x356C5BE6u,
    0x13798970u, 0x0E8AC702u, 0x44BC210Du, 0x594F6F7Fu, 0x7F5ABDE9u, 0x62A9F39Bu,
    0x337118C5u, 0x2E8256B7u, 0x08978421u, 0x1564CA53u, 0x4DE625C2u, 0x50156BB0u,
    0x7600B926u, 0x6BF3F754u, 0x3A2B1C0Au, 0x27D85278u, 0x01CD80EEu, 0x1C3ECE9Cu,
    0x39B01DD7u, 0x244353A5u, 0x02568133u, 0x1FA5CF41u, 0x4E7D241Fu, 0x538E6A6Du,
    0x759BB8FBu, 0x6868F689u, 0x30EA1918u, 0x2D19576Au, 0x0B0C85FCu, 0x16FFCB8Eu,
    0x472720D0u, 0x5AD46EA2u, 0x7CC1BC34u, 0x6132F246u, 0x2B041449u, 0x36F75A3Bu,
    0x10E288ADu, 0x0D11C6DFu, 0x5CC92D81u, 0x413A63F3u, 0x672FB165u, 0x7ADCFF17u,
    0x225E1086u, 0x3FAD5EF4u, 0x19B88C62u, 0x044BC210u, 0x5593294Eu, 0x4860673Cu,
    0x6E75B5AAu, 0x7386FBD8u, 0x1CD80EEBu, 0x012B4099u, 0x273E920Fu, 0x3ACDDC7Du,
    0x6B153723u, 0x76E67951u, 0x50F3ABC7u, 0x4D00E5B5u, 0x15820A24u, 0x08714456u,
    0x2E6496C0u, 0x3397D8B2u, 0x624F33ECu, 0x7FBC7D9Eu, 0x59A9AF08u, 0x445AE17Au,
    0x0E6C0775u, 0x139F4907u, 0x358A9B91u, 0x2879D5E3u, 0x79A13EBDu, 0x645270CFu,
    0x4247A259u, 0x5FB4EC2Bu, 0x073603BAu, 0x1AC54DC8u, 0x3CD09F5Eu, 0x2123D12Cu,
    0x70FB3A72u, 0x6D087400u, 0x4B1DA696u, 0x56EEE8E4u,
};
inline uint32_t crcTokenTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardGridLocal: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbShardGridLocal { float min[3]; float max[3]; uint32_t id; };
class ShardGridLocal {
public:
    explicit ShardGridLocal(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGridLocal* b) {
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
    struct Item { uint64_t k; const AabbShardGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGridLocal& a, const AabbShardGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGridStable: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChunkGridStable { float min[3]; float max[3]; uint32_t id; };
class ChunkGridStable {
public:
    explicit ChunkGridStable(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridStable* b) {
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
    struct Item { uint64_t k; const AabbChunkGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridStable& a, const AabbChunkGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
