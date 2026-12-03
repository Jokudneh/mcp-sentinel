// src/physics/solver/epoch_arena_040c.inl
// ath engine 41.30-beta -- physics/solver
#include <memory>
#include <cstdlib>
#include <thread>
#include <condition_variable>
#include <utility>
#include <string>
#include <vector>
#include <cstddef>
#include <mutex>
#include <cstring>
#include "ath/net/voice_sampler_037b.h"

namespace ath::physics {

static constexpr const char* kBuild_040c = "41.30-beta";

// CellGridLite: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbCellGridLite { float min[3]; float max[3]; uint32_t id; };
class CellGridLite {
public:
    explicit CellGridLite(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGridLite* b) {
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
    struct Item { uint64_t k; const AabbCellGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGridLite& a, const AabbCellGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneTable: reflected CRC table for polynomial 0xDF068813.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x4C9048BEu, 0x9920917Cu, 0xD5B0D9C2u, 0x8C4C32DFu, 0xC0DC7A61u,
    0x156CA3A3u, 0x59FCEB1Du, 0xA6957599u, 0xEA053D27u, 0x3FB5E4E5u, 0x7325AC5Bu,
    0x2AD94746u, 0x66490FF8u, 0xB3F9D63Au, 0xFF699E84u, 0xF327FB15u, 0xBFB7B3ABu,
    0x6A076A69u, 0x269722D7u, 0x7F6BC9CAu, 0x33FB8174u, 0xE64B58B6u, 0xAADB1008u,
    0x55B28E8Cu, 0x1922C632u, 0xCC921FF0u, 0x8002574Eu, 0xD9FEBC53u, 0x956EF4EDu,
    0x40DE2D2Fu, 0x0C4E6591u, 0x5842E60Du, 0x14D2AEB3u, 0xC1627771u, 0x8DF23FCFu,
    0xD40ED4D2u, 0x989E9C6Cu, 0x4D2E45AEu, 0x01BE0D10u, 0xFED79394u, 0xB247DB2Au,
    0x67F702E8u, 0x2B674A56u, 0x729BA14Bu, 0x3E0BE9F5u, 0xEBBB3037u, 0xA72B7889u,
    0xAB651D18u, 0xE7F555A6u, 0x32458C64u, 0x7ED5C4DAu, 0x27292FC7u, 0x6BB96779u,
    0xBE09BEBBu, 0xF299F605u, 0x0DF06881u, 0x4160203Fu, 0x94D0F9FDu, 0xD840B143u,
    0x81BC5A5Eu, 0xCD2C12E0u, 0x189CCB22u, 0x540C839Cu, 0xB085CC1Au, 0xFC1584A4u,
    0x29A55D66u, 0x653515D8u, 0x3CC9FEC5u, 0x7059B67Bu, 0xA5E96FB9u, 0xE9792707u,
    0x1610B983u, 0x5A80F13Du, 0x8F3028FFu, 0xC3A06041u, 0x9A5C8B5Cu, 0xD6CCC3E2u,
    0x037C1A20u, 0x4FEC529Eu, 0x43A2370Fu, 0x0F327FB1u, 0xDA82A673u, 0x9612EECDu,
    0xCFEE05D0u, 0x837E4D6Eu, 0x56CE94ACu, 0x1A5EDC12u, 0xE5374296u, 0xA9A70A28u,
    0x7C17D3EAu, 0x30879B54u, 0x697B7049u, 0x25EB38F7u, 0xF05BE135u, 0xBCCBA98Bu,
    0xE8C72A17u, 0xA45762A9u, 0x71E7BB6Bu, 0x3D77F3D5u, 0x648B18C8u, 0x281B5076u,
    0xFDAB89B4u, 0xB13BC10Au, 0x4E525F8Eu, 0x02C21730u, 0xD772CEF2u, 0x9BE2864Cu,
    0xC21E6D51u, 0x8E8E25EFu, 0x5B3EFC2Du, 0x17AEB493u, 0x1BE0D102u, 0x577099BCu,
    0x82C0407Eu, 0xCE5008C0u, 0x97ACE3DDu, 0xDB3CAB63u, 0x0E8C72A1u, 0x421C3A1Fu,
    0xBD75A49Bu, 0xF1E5EC25u, 0x245535E7u, 0x68C57D59u, 0x31399644u, 0x7DA9DEFAu,
    0xA8190738u, 0xE4894F86u, 0xDF068813u, 0x9396C0ADu, 0x4626196Fu, 0x0AB651D1u,
    0x534ABACCu, 0x1FDAF272u, 0xCA6A2BB0u, 0x86FA630Eu, 0x7993FD8Au, 0x3503B534u,
    0xE0B36CF6u, 0xAC232448u, 0xF5DFCF55u, 0xB94F87EBu, 0x6CFF5E29u, 0x206F1697u,
    0x2C217306u, 0x60B13BB8u, 0xB501E27Au, 0xF991AAC4u, 0xA06D41D9u, 0xECFD0967u,
    0x394DD0A5u, 0x75DD981Bu, 0x8AB4069Fu, 0xC6244E21u, 0x139497E3u, 0x5F04DF5Du,
    0x06F83440u, 0x4A687CFEu, 0x9FD8A53Cu, 0xD348ED82u, 0x87446E1Eu, 0xCBD426A0u,
    0x1E64FF62u, 0x52F4B7DCu, 0x0B085CC1u, 0x4798147Fu, 0x9228CDBDu, 0xDEB88503u,
    0x21D11B87u, 0x6D415339u, 0xB8F18AFBu, 0xF461C245u, 0xAD9D2958u, 0xE10D61E6u,
    0x34BDB824u, 0x782DF09Au, 0x7463950Bu, 0x38F3DDB5u, 0xED430477u, 0xA1D34CC9u,
    0xF82FA7D4u, 0xB4BFEF6Au, 0x610F36A8u, 0x2D9F7E16u, 0xD2F6E092u, 0x9E66A82Cu,
    0x4BD671EEu, 0x07463950u, 0x5EBAD24Du, 0x122A9AF3u, 0xC79A4331u, 0x8B0A0B8Fu,
    0x6F834409u, 0x23130CB7u, 0xF6A3D575u, 0xBA339DCBu, 0xE3CF76D6u, 0xAF5F3E68u,
    0x7AEFE7AAu, 0x367FAF14u, 0xC9163190u, 0x8586792Eu, 0x5036A0ECu, 0x1CA6E852u,
    0x455A034Fu, 0x09CA4BF1u, 0xDC7A9233u, 0x90EADA8Du, 0x9CA4BF1Cu, 0xD034F7A2u,
    0x05842E60u, 0x491466DEu, 0x10E88DC3u, 0x5C78C57Du, 0x89C81CBFu, 0xC5585401u,
    0x3A31CA85u, 0x76A1823Bu, 0xA3115BF9u, 0xEF811347u, 0xB67DF85Au, 0xFAEDB0E4u,
    0x2F5D6926u, 0x63CD2198u, 0x37C1A204u, 0x7B51EABAu, 0xAEE13378u, 0xE2717BC6u,
    0xBB8D90DBu, 0xF71DD865u, 0x22AD01A7u, 0x6E3D4919u, 0x9154D79Du, 0xDDC49F23u,
    0x087446E1u, 0x44E40E5Fu, 0x1D18E542u, 0x5188ADFCu, 0x8438743Eu, 0xC8A83C80u,
    0xC4E65911u, 0x887611AFu, 0x5DC6C86Du, 0x115680D3u, 0x48AA6BCEu, 0x043A2370u,
    0xD18AFAB2u, 0x9D1AB20Cu, 0x62732C88u, 0x2EE36436u, 0xFB53BDF4u, 0xB7C3F54Au,
    0xEE3F1E57u, 0xA2AF56E9u, 0x771F8F2Bu, 0x3B8FC795u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
