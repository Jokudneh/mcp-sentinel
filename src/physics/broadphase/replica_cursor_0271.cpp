// src/physics/broadphase/replica_cursor_0271.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <memory>
#include <mutex>
#include <cstddef>
#include <functional>
#include <string>
#include <thread>
#include <condition_variable>
#include <cstring>
#include <atomic>

namespace ath::physics {

static constexpr const char* kBuild_0271 = "41.30-beta";

// FrameVecMt: 3-component vector helpers.
struct FrameVecMt { float x, y, z; };
inline FrameVecMt operator+(FrameVecMt a, FrameVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecMt operator-(FrameVecMt a, FrameVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecMt operator*(FrameVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecMt a, FrameVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecMt cross(FrameVecMt a, FrameVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecMt a) { return std::sqrt(dot(a, a)); }
inline FrameVecMt normalize(FrameVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecMt{0, 0, 0}; }
inline FrameVecMt lerp(FrameVecMt a, FrameVecMt b, float t) { return a + (b - a) * t; }

// PacketVecDense: 3-component vector helpers.
struct PacketVecDense { float x, y, z; };
inline PacketVecDense operator+(PacketVecDense a, PacketVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecDense operator-(PacketVecDense a, PacketVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecDense operator*(PacketVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecDense a, PacketVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecDense cross(PacketVecDense a, PacketVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecDense a) { return std::sqrt(dot(a, a)); }
inline PacketVecDense normalize(PacketVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecDense{0, 0, 0}; }
inline PacketVecDense lerp(PacketVecDense a, PacketVecDense b, float t) { return a + (b - a) * t; }

// AnchorGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGrid* b) {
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
    struct Item { uint64_t k; const AabbAnchorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGrid& a, const AabbAnchorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// IslandTableEx: reflected CRC table for polynomial 0xEBC51EBD.
static const uint32_t kIslandTableEx[256] = {
    0x00000000u, 0x3FD7F11Du, 0x7FAFE23Au, 0x40781327u, 0xFF5FC474u, 0xC0883569u,
    0x80F0264Eu, 0xBF27D753u, 0x2935B593u, 0x16E2448Eu, 0x569A57A9u, 0x694DA6B4u,
    0xD66A71E7u, 0xE9BD80FAu, 0xA9C593DDu, 0x961262C0u, 0x526B6B26u, 0x6DBC9A3Bu,
    0x2DC4891Cu, 0x12137801u, 0xAD34AF52u, 0x92E35E4Fu, 0xD29B4D68u, 0xED4CBC75u,
    0x7B5EDEB5u, 0x44892FA8u, 0x04F13C8Fu, 0x3B26CD92u, 0x84011AC1u, 0xBBD6EBDCu,
    0xFBAEF8FBu, 0xC47909E6u, 0xA4D6D64Cu, 0x9B012751u, 0xDB793476u, 0xE4AEC56Bu,
    0x5B891238u, 0x645EE325u, 0x2426F002u, 0x1BF1011Fu, 0x8DE363DFu, 0xB23492C2u,
    0xF24C81E5u, 0xCD9B70F8u, 0x72BCA7ABu, 0x4D6B56B6u, 0x0D134591u, 0x32C4B48Cu,
    0xF6BDBD6Au, 0xC96A4C77u, 0x89125F50u, 0xB6C5AE4Du, 0x09E2791Eu, 0x36358803u,
    0x764D9B24u, 0x499A6A39u, 0xDF8808F9u, 0xE05FF9E4u, 0xA027EAC3u, 0x9FF01BDEu,
    0x20D7CC8Du, 0x1F003D90u, 0x5F782EB7u, 0x60AFDFAAu, 0x9E2791E3u, 0xA1F060FEu,
    0xE18873D9u, 0xDE5F82C4u, 0x61785597u, 0x5EAFA48Au, 0x1ED7B7ADu, 0x210046B0u,
    0xB7122470u, 0x88C5D56Du, 0xC8BDC64Au, 0xF76A3757u, 0x484DE004u, 0x779A1119u,
    0x37E2023Eu, 0x0835F323u, 0xCC4CFAC5u, 0xF39B0BD8u, 0xB3E318FFu, 0x8C34E9E2u,
    0x33133EB1u, 0x0CC4CFACu, 0x4CBCDC8Bu, 0x736B2D96u, 0xE5794F56u, 0xDAAEBE4Bu,
    0x9AD6AD6Cu, 0xA5015C71u, 0x1A268B22u, 0x25F17A3Fu, 0x65896918u, 0x5A5E9805u,
    0x3AF147AFu, 0x0526B6B2u, 0x455EA595u, 0x7A895488u, 0xC5AE83DBu, 0xFA7972C6u,
    0xBA0161E1u, 0x85D690FCu, 0x13C4F23Cu, 0x2C130321u, 0x6C6B1006u, 0x53BCE11Bu,
    0xEC9B3648u, 0xD34CC755u, 0x9334D472u, 0xACE3256Fu, 0x689A2C89u, 0x574DDD94u,
    0x1735CEB3u, 0x28E23FAEu, 0x97C5E8FDu, 0xA81219E0u, 0xE86A0AC7u, 0xD7BDFBDAu,
    0x41AF991Au, 0x7E786807u, 0x3E007B20u, 0x01D78A3Du, 0xBEF05D6Eu, 0x8127AC73u,
    0xC15FBF54u, 0xFE884E49u, 0xEBC51EBDu, 0xD412EFA0u, 0x946AFC87u, 0xABBD0D9Au,
    0x149ADAC9u, 0x2B4D2BD4u, 0x6B3538F3u, 0x54E2C9EEu, 0xC2F0AB2Eu, 0xFD275A33u,
    0xBD5F4914u, 0x8288B809u, 0x3DAF6F5Au, 0x02789E47u, 0x42008D60u, 0x7DD77C7Du,
    0xB9AE759Bu, 0x86798486u, 0xC60197A1u, 0xF9D666BCu, 0x46F1B1EFu, 0x792640F2u,
    0x395E53D5u, 0x0689A2C8u, 0x909BC008u, 0xAF4C3115u, 0xEF342232u, 0xD0E3D32Fu,
    0x6FC4047Cu, 0x5013F561u, 0x106BE646u, 0x2FBC175Bu, 0x4F13C8F1u, 0x70C439ECu,
    0x30BC2ACBu, 0x0F6BDBD6u, 0xB04C0C85u, 0x8F9BFD98u, 0xCFE3EEBFu, 0xF0341FA2u,
    0x66267D62u, 0x59F18C7Fu, 0x19899F58u, 0x265E6E45u, 0x9979B916u, 0xA6AE480Bu,
    0xE6D65B2Cu, 0xD901AA31u, 0x1D78A3D7u, 0x22AF52CAu, 0x62D741EDu, 0x5D00B0F0u,
    0xE22767A3u, 0xDDF096BEu, 0x9D888599u, 0xA25F7484u, 0x344D1644u, 0x0B9AE759u,
    0x4BE2F47Eu, 0x74350563u, 0xCB12D230u, 0xF4C5232Du, 0xB4BD300Au, 0x8B6AC117u,
    0x75E28F5Eu, 0x4A357E43u, 0x0A4D6D64u, 0x359A9C79u, 0x8ABD4B2Au, 0xB56ABA37u,
    0xF512A910u, 0xCAC5580Du, 0x5CD73ACDu, 0x6300CBD0u, 0x2378D8F7u, 0x1CAF29EAu,
    0xA388FEB9u, 0x9C5F0FA4u, 0xDC271C83u, 0xE3F0ED9Eu, 0x2789E478u, 0x185E1565u,
    0x58260642u, 0x67F1F75Fu, 0xD8D6200Cu, 0xE701D111u, 0xA779C236u, 0x98AE332Bu,
    0x0EBC51EBu, 0x316BA0F6u, 0x7113B3D1u, 0x4EC442CCu, 0xF1E3959Fu, 0xCE346482u,
    0x8E4C77A5u, 0xB19B86B8u, 0xD1345912u, 0xEEE3A80Fu, 0xAE9BBB28u, 0x914C4A35u,
    0x2E6B9D66u, 0x11BC6C7Bu, 0x51C47F5Cu, 0x6E138E41u, 0xF801EC81u, 0xC7D61D9Cu,
    0x87AE0EBBu, 0xB879FFA6u, 0x075E28F5u, 0x3889D9E8u, 0x78F1CACFu, 0x47263BD2u,
    0x835F3234u, 0xBC88C329u, 0xFCF0D00Eu, 0xC3272113u, 0x7C00F640u, 0x43D7075Du,
    0x03AF147Au, 0x3C78E567u, 0xAA6A87A7u, 0x95BD76BAu, 0xD5C5659Du, 0xEA129480u,
    0x553543D3u, 0x6AE2B2CEu, 0x2A9AA1E9u, 0x154D50F4u,
};
inline uint32_t crcIslandTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
