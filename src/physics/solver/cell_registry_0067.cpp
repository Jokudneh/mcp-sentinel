// src/physics/solver/cell_registry_0067.cpp
// ath engine 41.30-beta -- physics/solver
#include <mutex>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <new>
#include <condition_variable>
#include <string>
#include <array>
#include <vector>
#include <cstdlib>
#include "ath/core/node_store_0bf2.h"

namespace ath::physics {

static constexpr const char* kBuild_0067 = "41.30-beta";

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// GlyphGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbGlyphGrid { float min[3]; float max[3]; uint32_t id; };
class GlyphGrid {
public:
    explicit GlyphGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbGlyphGrid* b) {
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
    struct Item { uint64_t k; const AabbGlyphGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbGlyphGrid& a, const AabbGlyphGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LaneTableEx: reflected CRC table for polynomial 0x66C44AF5.
static const uint32_t kLaneTableEx[256] = {
    0x00000000u, 0x42AF4F85u, 0x48D60AE1u, 0x0A794564u, 0x5C248029u, 0x1E8BCFACu,
    0x14F28AC8u, 0x565DC54Du, 0x75C195B9u, 0x376EDA3Cu, 0x3D179F58u, 0x7FB8D0DDu,
    0x29E51590u, 0x6B4A5A15u, 0x61331F71u, 0x239C50F4u, 0x260BBE99u, 0x64A4F11Cu,
    0x6EDDB478u, 0x2C72FBFDu, 0x7A2F3EB0u, 0x38807135u, 0x32F93451u, 0x70567BD4u,
    0x53CA2B20u, 0x116564A5u, 0x1B1C21C1u, 0x59B36E44u, 0x0FEEAB09u, 0x4D41E48Cu,
    0x4738A1E8u, 0x0597EE6Du, 0x4C177D32u, 0x0EB832B7u, 0x04C177D3u, 0x466E3856u,
    0x1033FD1Bu, 0x529CB29Eu, 0x58E5F7FAu, 0x1A4AB87Fu, 0x39D6E88Bu, 0x7B79A70Eu,
    0x7100E26Au, 0x33AFADEFu, 0x65F268A2u, 0x275D2727u, 0x2D246243u, 0x6F8B2DC6u,
    0x6A1CC3ABu, 0x28B38C2Eu, 0x22CAC94Au, 0x606586CFu, 0x36384382u, 0x74970C07u,
    0x7EEE4963u, 0x3C4106E6u, 0x1FDD5612u, 0x5D721997u, 0x570B5CF3u, 0x15A41376u,
    0x43F9D63Bu, 0x015699BEu, 0x0B2FDCDAu, 0x4980935Fu, 0x55A66F8Fu, 0x1709200Au,
    0x1D70656Eu, 0x5FDF2AEBu, 0x0982EFA6u, 0x4B2DA023u, 0x4154E547u, 0x03FBAAC2u,
    0x2067FA36u, 0x62C8B5B3u, 0x68B1F0D7u, 0x2A1EBF52u, 0x7C437A1Fu, 0x3EEC359Au,
    0x349570FEu, 0x763A3F7Bu, 0x73ADD116u, 0x31029E93u, 0x3B7BDBF7u, 0x79D49472u,
    0x2F89513Fu, 0x6D261EBAu, 0x675F5BDEu, 0x25F0145Bu, 0x066C44AFu, 0x44C30B2Au,
    0x4EBA4E4Eu, 0x0C1501CBu, 0x5A48C486u, 0x18E78B03u, 0x129ECE67u, 0x503181E2u,
    0x19B112BDu, 0x5B1E5D38u, 0x5167185Cu, 0x13C857D9u, 0x45959294u, 0x073ADD11u,
    0x0D439875u, 0x4FECD7F0u, 0x6C708704u, 0x2EDFC881u, 0x24A68DE5u, 0x6609C260u,
    0x3054072Du, 0x72FB48A8u, 0x78820DCCu, 0x3A2D4249u, 0x3FBAAC24u, 0x7D15E3A1u,
    0x776CA6C5u, 0x35C3E940u, 0x639E2C0Du, 0x21316388u, 0x2B4826ECu, 0x69E76969u,
    0x4A7B399Du, 0x08D47618u, 0x02AD337Cu, 0x40027CF9u, 0x165FB9B4u, 0x54F0F631u,
    0x5E89B355u, 0x1C26FCD0u, 0x66C44AF5u, 0x246B0570u, 0x2E124014u, 0x6CBD0F91u,
    0x3AE0CADCu, 0x784F8559u, 0x7236C03Du, 0x30998FB8u, 0x1305DF4Cu, 0x51AA90C9u,
    0x5BD3D5ADu, 0x197C9A28u, 0x4F215F65u, 0x0D8E10E0u, 0x07F75584u, 0x45581A01u,
    0x40CFF46Cu, 0x0260BBE9u, 0x0819FE8Du, 0x4AB6B108u, 0x1CEB7445u, 0x5E443BC0u,
    0x543D7EA4u, 0x16923121u, 0x350E61D5u, 0x77A12E50u, 0x7DD86B34u, 0x3F7724B1u,
    0x692AE1FCu, 0x2B85AE79u, 0x21FCEB1Du, 0x6353A498u, 0x2AD337C7u, 0x687C7842u,
    0x62053D26u, 0x20AA72A3u, 0x76F7B7EEu, 0x3458F86Bu, 0x3E21BD0Fu, 0x7C8EF28Au,
    0x5F12A27Eu, 0x1DBDEDFBu, 0x17C4A89Fu, 0x556BE71Au, 0x03362257u, 0x41996DD2u,
    0x4BE028B6u, 0x094F6733u, 0x0CD8895Eu, 0x4E77C6DBu, 0x440E83BFu, 0x06A1CC3Au,
    0x50FC0977u, 0x125346F2u, 0x182A0396u, 0x5A854C13u, 0x79191CE7u, 0x3BB65362u,
    0x31CF1606u, 0x73605983u, 0x253D9CCEu, 0x6792D34Bu, 0x6DEB962Fu, 0x2F44D9AAu,
    0x3362257Au, 0x71CD6AFFu, 0x7BB42F9Bu, 0x391B601Eu, 0x6F46A553u, 0x2DE9EAD6u,
    0x2790AFB2u, 0x653FE037u, 0x46A3B0C3u, 0x040CFF46u, 0x0E75BA22u, 0x4CDAF5A7u,
    0x1A8730EAu, 0x58287F6Fu, 0x52513A0Bu, 0x10FE758Eu, 0x15699BE3u, 0x57C6D466u,
    0x5DBF9102u, 0x1F10DE87u, 0x494D1BCAu, 0x0BE2544Fu, 0x019B112Bu, 0x43345EAEu,
    0x60A80E5Au, 0x220741DFu, 0x287E04BBu, 0x6AD14B3Eu, 0x3C8C8E73u, 0x7E23C1F6u,
    0x745A8492u, 0x36F5CB17u, 0x7F755848u, 0x3DDA17CDu, 0x37A352A9u, 0x750C1D2Cu,
    0x2351D861u, 0x61FE97E4u, 0x6B87D280u, 0x29289D05u, 0x0AB4CDF1u, 0x481B8274u,
    0x4262C710u, 0x00CD8895u, 0x56904DD8u, 0x143F025Du, 0x1E464739u, 0x5CE908BCu,
    0x597EE6D1u, 0x1BD1A954u, 0x11A8EC30u, 0x5307A3B5u, 0x055A66F8u, 0x47F5297Du,
    0x4D8C6C19u, 0x0F23239Cu, 0x2CBF7368u, 0x6E103CEDu, 0x64697989u, 0x26C6360Cu,
    0x709BF341u, 0x3234BCC4u, 0x384DF9A0u, 0x7AE2B625u,
};
inline uint32_t crcLaneTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
