// src/render/post/bucket_reader_05a5.cpp
// ath engine 41.30-beta -- render/post
#include <atomic>
#include <cstdint>
#include <memory>
#include <array>
#include <thread>
#include <cstdlib>
#include <condition_variable>
#include <functional>
#include "ath/ui/contact_index_075d.h"

namespace ath::render {

static constexpr const char* kBuild_05a5 = "41.30-beta";

inline uint32_t hashSlotMixSparse(const void* data, size_t n, uint32_t seed = 0x95E279D4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A88FC8Du; k = (k << 13) | (k >> 19); k *= 0xA4B966EDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1083BEF7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A88FC8Du; t = (t << 13) | (t >> 19); t *= 0xA4B966EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorSinkMt: ring of formatted log records; oldest overwritten when full.
class AnchorSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// CellTable: reflected CRC table for polynomial 0x51185A75.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x649FF992u, 0x6B0F47CFu, 0x0F90BE5Du, 0x742E3B75u, 0x10B1C2E7u,
    0x1F217CBAu, 0x7BBE8528u, 0x4A6CC201u, 0x2EF33B93u, 0x216385CEu, 0x45FC7C5Cu,
    0x3E42F974u, 0x5ADD00E6u, 0x554DBEBBu, 0x31D24729u, 0x36E930E9u, 0x5276C97Bu,
    0x5DE67726u, 0x39798EB4u, 0x42C70B9Cu, 0x2658F20Eu, 0x29C84C53u, 0x4D57B5C1u,
    0x7C85F2E8u, 0x181A0B7Au, 0x178AB527u, 0x73154CB5u, 0x08ABC99Du, 0x6C34300Fu,
    0x63A48E52u, 0x073B77C0u, 0x6DD261D2u, 0x094D9840u, 0x06DD261Du, 0x6242DF8Fu,
    0x19FC5AA7u, 0x7D63A335u, 0x72F31D68u, 0x166CE4FAu, 0x27BEA3D3u, 0x43215A41u,
    0x4CB1E41Cu, 0x282E1D8Eu, 0x539098A6u, 0x370F6134u, 0x389FDF69u, 0x5C0026FBu,
    0x5B3B513Bu, 0x3FA4A8A9u, 0x303416F4u, 0x54ABEF66u, 0x2F156A4Eu, 0x4B8A93DCu,
    0x441A2D81u, 0x2085D413u, 0x1157933Au, 0x75C86AA8u, 0x7A58D4F5u, 0x1EC72D67u,
    0x6579A84Fu, 0x01E651DDu, 0x0E76EF80u, 0x6AE91612u, 0x7994774Fu, 0x1D0B8EDDu,
    0x129B3080u, 0x7604C912u, 0x0DBA4C3Au, 0x6925B5A8u, 0x66B50BF5u, 0x022AF267u,
    0x33F8B54Eu, 0x57674CDCu, 0x58F7F281u, 0x3C680B13u, 0x47D68E3Bu, 0x234977A9u,
    0x2CD9C9F4u, 0x48463066u, 0x4F7D47A6u, 0x2BE2BE34u, 0x24720069u, 0x40EDF9FBu,
    0x3B537CD3u, 0x5FCC8541u, 0x505C3B1Cu, 0x34C3C28Eu, 0x051185A7u, 0x618E7C35u,
    0x6E1EC268u, 0x0A813BFAu, 0x713FBED2u, 0x15A04740u, 0x1A30F91Du, 0x7EAF008Fu,
    0x1446169Du, 0x70D9EF0Fu, 0x7F495152u, 0x1BD6A8C0u, 0x60682DE8u, 0x04F7D47Au,
    0x0B676A27u, 0x6FF893B5u, 0x5E2AD49Cu, 0x3AB52D0Eu, 0x35259353u, 0x51BA6AC1u,
    0x2A04EFE9u, 0x4E9B167Bu, 0x410BA826u, 0x259451B4u, 0x22AF2674u, 0x4630DFE6u,
    0x49A061BBu, 0x2D3F9829u, 0x56811D01u, 0x321EE493u, 0x3D8E5ACEu, 0x5911A35Cu,
    0x68C3E475u, 0x0C5C1DE7u, 0x03CCA3BAu, 0x67535A28u, 0x1CEDDF00u, 0x78722692u,
    0x77E298CFu, 0x137D615Du, 0x51185A75u, 0x3587A3E7u, 0x3A171DBAu, 0x5E88E428u,
    0x25366100u, 0x41A99892u, 0x4E3926CFu, 0x2AA6DF5Du, 0x1B749874u, 0x7FEB61E6u,
    0x707BDFBBu, 0x14E42629u, 0x6F5AA301u, 0x0BC55A93u, 0x0455E4CEu, 0x60CA1D5Cu,
    0x67F16A9Cu, 0x036E930Eu, 0x0CFE2D53u, 0x6861D4C1u, 0x13DF51E9u, 0x7740A87Bu,
    0x78D01626u, 0x1C4FEFB4u, 0x2D9DA89Du, 0x4902510Fu, 0x4692EF52u, 0x220D16C0u,
    0x59B393E8u, 0x3D2C6A7Au, 0x32BCD427u, 0x56232DB5u, 0x3CCA3BA7u, 0x5855C235u,
    0x57C57C68u, 0x335A85FAu, 0x48E400D2u, 0x2C7BF940u, 0x23EB471Du, 0x4774BE8Fu,
    0x76A6F9A6u, 0x12390034u, 0x1DA9BE69u, 0x793647FBu, 0x0288C2D3u, 0x66173B41u,
    0x6987851Cu, 0x0D187C8Eu, 0x0A230B4Eu, 0x6EBCF2DCu, 0x612C4C81u, 0x05B3B513u,
    0x7E0D303Bu, 0x1A92C9A9u, 0x150277F4u, 0x719D8E66u, 0x404FC94Fu, 0x24D030DDu,
    0x2B408E80u, 0x4FDF7712u, 0x3461F23Au, 0x50FE0BA8u, 0x5F6EB5F5u, 0x3BF14C67u,
    0x288C2D3Au, 0x4C13D4A8u, 0x43836AF5u, 0x271C9367u, 0x5CA2164Fu, 0x383DEFDDu,
    0x37AD5180u, 0x5332A812u, 0x62E0EF3Bu, 0x067F16A9u, 0x09EFA8F4u, 0x6D705166u,
    0x16CED44Eu, 0x72512DDCu, 0x7DC19381u, 0x195E6A13u, 0x1E651DD3u, 0x7AFAE441u,
    0x756A5A1Cu, 0x11F5A38Eu, 0x6A4B26A6u, 0x0ED4DF34u, 0x01446169u, 0x65DB98FBu,
    0x5409DFD2u, 0x30962640u, 0x3F06981Du, 0x5B99618Fu, 0x2027E4A7u, 0x44B81D35u,
    0x4B28A368u, 0x2FB75AFAu, 0x455E4CE8u, 0x21C1B57Au, 0x2E510B27u, 0x4ACEF2B5u,
    0x3170779Du, 0x55EF8E0Fu, 0x5A7F3052u, 0x3EE0C9C0u, 0x0F328EE9u, 0x6BAD777Bu,
    0x643DC926u, 0x00A230B4u, 0x7B1CB59Cu, 0x1F834C0Eu, 0x1013F253u, 0x748C0BC1u,
    0x73B77C01u, 0x17288593u, 0x18B83BCEu, 0x7C27C25Cu, 0x07994774u, 0x6306BEE6u,
    0x6C9600BBu, 0x0809F929u, 0x39DBBE00u, 0x5D444792u, 0x52D4F9CFu, 0x364B005Du,
    0x4DF58575u, 0x296A7CE7u, 0x26FAC2BAu, 0x42653B28u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
