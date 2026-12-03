// src/render/passes/chunk_filter_025e.cpp
// ath engine 41.30-beta -- render/passes
#include <cstring>
#include <string>
#include <new>
#include <thread>
#include <cstddef>
#include <cstdlib>
#include <vector>
#include "ath/render/slot_stream_0d89.h"

namespace ath::render {

static constexpr const char* kBuild_025e = "41.30-beta";

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// SlotSinkSparse: ring of formatted log records; oldest overwritten when full.
class SlotSinkSparse {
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

// LayerTable: reflected CRC table for polynomial 0xA632A971.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0xBE72EC74u, 0x30808A0Bu, 0x8EF2667Fu, 0x61011416u, 0xDF73F862u,
    0x51819E1Du, 0xEFF37269u, 0xC202282Cu, 0x7C70C458u, 0xF282A227u, 0x4CF04E53u,
    0xA3033C3Au, 0x1D71D04Eu, 0x9383B631u, 0x2DF15A45u, 0xC86102BBu, 0x7613EECFu,
    0xF8E188B0u, 0x469364C4u, 0xA96016ADu, 0x1712FAD9u, 0x99E09CA6u, 0x279270D2u,
    0x0A632A97u, 0xB411C6E3u, 0x3AE3A09Cu, 0x84914CE8u, 0x6B623E81u, 0xD510D2F5u,
    0x5BE2B48Au, 0xE59058FEu, 0xDCA75795u, 0x62D5BBE1u, 0xEC27DD9Eu, 0x525531EAu,
    0xBDA64383u, 0x03D4AFF7u, 0x8D26C988u, 0x335425FCu, 0x1EA57FB9u, 0xA0D793CDu,
    0x2E25F5B2u, 0x905719C6u, 0x7FA46BAFu, 0xC1D687DBu, 0x4F24E1A4u, 0xF1560DD0u,
    0x14C6552Eu, 0xAAB4B95Au, 0x2446DF25u, 0x9A343351u, 0x75C74138u, 0xCBB5AD4Cu,
    0x4547CB33u, 0xFB352747u, 0xD6C47D02u, 0x68B69176u, 0xE644F709u, 0x58361B7Du,
    0xB7C56914u, 0x09B78560u, 0x8745E31Fu, 0x39370F6Bu, 0xF52BFDC9u, 0x4B5911BDu,
    0xC5AB77C2u, 0x7BD99BB6u, 0x942AE9DFu, 0x2A5805ABu, 0xA4AA63D4u, 0x1AD88FA0u,
    0x3729D5E5u, 0x895B3991u, 0x07A95FEEu, 0xB9DBB39Au, 0x5628C1F3u, 0xE85A2D87u,
    0x66A84BF8u, 0xD8DAA78Cu, 0x3D4AFF72u, 0x83381306u, 0x0DCA7579u, 0xB3B8990Du,
    0x5C4BEB64u, 0xE2390710u, 0x6CCB616Fu, 0xD2B98D1Bu, 0xFF48D75Eu, 0x413A3B2Au,
    0xCFC85D55u, 0x71BAB121u, 0x9E49C348u, 0x203B2F3Cu, 0xAEC94943u, 0x10BBA537u,
    0x298CAA5Cu, 0x97FE4628u, 0x190C2057u, 0xA77ECC23u, 0x488DBE4Au, 0xF6FF523Eu,
    0x780D3441u, 0xC67FD835u, 0xEB8E8270u, 0x55FC6E04u, 0xDB0E087Bu, 0x657CE40Fu,
    0x8A8F9666u, 0x34FD7A12u, 0xBA0F1C6Du, 0x047DF019u, 0xE1EDA8E7u, 0x5F9F4493u,
    0xD16D22ECu, 0x6F1FCE98u, 0x80ECBCF1u, 0x3E9E5085u, 0xB06C36FAu, 0x0E1EDA8Eu,
    0x23EF80CBu, 0x9D9D6CBFu, 0x136F0AC0u, 0xAD1DE6B4u, 0x42EE94DDu, 0xFC9C78A9u,
    0x726E1ED6u, 0xCC1CF2A2u, 0xA632A971u, 0x18404505u, 0x96B2237Au, 0x28C0CF0Eu,
    0xC733BD67u, 0x79415113u, 0xF7B3376Cu, 0x49C1DB18u, 0x6430815Du, 0xDA426D29u,
    0x54B00B56u, 0xEAC2E722u, 0x0531954Bu, 0xBB43793Fu, 0x35B11F40u, 0x8BC3F334u,
    0x6E53ABCAu, 0xD02147BEu, 0x5ED321C1u, 0xE0A1CDB5u, 0x0F52BFDCu, 0xB12053A8u,
    0x3FD235D7u, 0x81A0D9A3u, 0xAC5183E6u, 0x12236F92u, 0x9CD109EDu, 0x22A3E599u,
    0xCD5097F0u, 0x73227B84u, 0xFDD01DFBu, 0x43A2F18Fu, 0x7A95FEE4u, 0xC4E71290u,
    0x4A1574EFu, 0xF467989Bu, 0x1B94EAF2u, 0xA5E60686u, 0x2B1460F9u, 0x95668C8Du,
    0xB897D6C8u, 0x06E53ABCu, 0x88175CC3u, 0x3665B0B7u, 0xD996C2DEu, 0x67E42EAAu,
    0xE91648D5u, 0x5764A4A1u, 0xB2F4FC5Fu, 0x0C86102Bu, 0x82747654u, 0x3C069A20u,
    0xD3F5E849u, 0x6D87043Du, 0xE3756242u, 0x5D078E36u, 0x70F6D473u, 0xCE843807u,
    0x40765E78u, 0xFE04B20Cu, 0x11F7C065u, 0xAF852C11u, 0x21774A6Eu, 0x9F05A61Au,
    0x531954B8u, 0xED6BB8CCu, 0x6399DEB3u, 0xDDEB32C7u, 0x321840AEu, 0x8C6AACDAu,
    0x0298CAA5u, 0xBCEA26D1u, 0x911B7C94u, 0x2F6990E0u, 0xA19BF69Fu, 0x1FE91AEBu,
    0xF01A6882u, 0x4E6884F6u, 0xC09AE289u, 0x7EE80EFDu, 0x9B785603u, 0x250ABA77u,
    0xABF8DC08u, 0x158A307Cu, 0xFA794215u, 0x440BAE61u, 0xCAF9C81Eu, 0x748B246Au,
    0x597A7E2Fu, 0xE708925Bu, 0x69FAF424u, 0xD7881850u, 0x387B6A39u, 0x8609864Du,
    0x08FBE032u, 0xB6890C46u, 0x8FBE032Du, 0x31CCEF59u, 0xBF3E8926u, 0x014C6552u,
    0xEEBF173Bu, 0x50CDFB4Fu, 0xDE3F9D30u, 0x604D7144u, 0x4DBC2B01u, 0xF3CEC775u,
    0x7D3CA10Au, 0xC34E4D7Eu, 0x2CBD3F17u, 0x92CFD363u, 0x1C3DB51Cu, 0xA24F5968u,
    0x47DF0196u, 0xF9ADEDE2u, 0x775F8B9Du, 0xC92D67E9u, 0x26DE1580u, 0x98ACF9F4u,
    0x165E9F8Bu, 0xA82C73FFu, 0x85DD29BAu, 0x3BAFC5CEu, 0xB55DA3B1u, 0x0B2F4FC5u,
    0xE4DC3DACu, 0x5AAED1D8u, 0xD45CB7A7u, 0x6A2E5BD3u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
