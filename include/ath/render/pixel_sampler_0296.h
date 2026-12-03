// include/ath/render/pixel_sampler_0296.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <thread>
#include <functional>
#include <array>
#include <memory>
#include <algorithm>
#include "ath/core/voice_pool_0223.h"
#include "ath/ui/ticket_heap_01bc.h"

namespace ath::render {

static constexpr const char* kBuild_0296 = "41.30-beta";

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelVecDense: 3-component vector helpers.
struct ChannelVecDense { float x, y, z; };
inline ChannelVecDense operator+(ChannelVecDense a, ChannelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecDense operator-(ChannelVecDense a, ChannelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecDense operator*(ChannelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecDense a, ChannelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecDense cross(ChannelVecDense a, ChannelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecDense a) { return std::sqrt(dot(a, a)); }
inline ChannelVecDense normalize(ChannelVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecDense{0, 0, 0}; }
inline ChannelVecDense lerp(ChannelVecDense a, ChannelVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMixLite(const void* data, size_t n, uint32_t seed = 0x2EC5E3B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x518A0605u; k = (k << 14) | (k >> 18); k *= 0x1C47E15Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4FA798B0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x518A0605u; t = (t << 14) | (t >> 18); t *= 0x1C47E15Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketTable: reflected CRC table for polynomial 0xC98E6E81.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x8E7ABF4Au, 0x8FE9A397u, 0x01931CDDu, 0x8CCF9A2Du, 0x02B52567u,
    0x032639BAu, 0x8D5C86F0u, 0x8A83E959u, 0x04F95613u, 0x056A4ACEu, 0x8B10F584u,
    0x064C7374u, 0x8836CC3Eu, 0x89A5D0E3u, 0x07DF6FA9u, 0x861B0FB1u, 0x0861B0FBu,
    0x09F2AC26u, 0x8788136Cu, 0x0AD4959Cu, 0x84AE2AD6u, 0x853D360Bu, 0x0B478941u,
    0x0C98E6E8u, 0x82E259A2u, 0x8371457Fu, 0x0D0BFA35u, 0x80577CC5u, 0x0E2DC38Fu,
    0x0FBEDF52u, 0x81C46018u, 0x9F2AC261u, 0x11507D2Bu, 0x10C361F6u, 0x9EB9DEBCu,
    0x13E5584Cu, 0x9D9FE706u, 0x9C0CFBDBu, 0x12764491u, 0x15A92B38u, 0x9BD39472u,
    0x9A4088AFu, 0x143A37E5u, 0x9966B115u, 0x171C0E5Fu, 0x168F1282u, 0x98F5ADC8u,
    0x1931CDD0u, 0x974B729Au, 0x96D86E47u, 0x18A2D10Du, 0x95FE57FDu, 0x1B84E8B7u,
    0x1A17F46Au, 0x946D4B20u, 0x93B22489u, 0x1DC89BC3u, 0x1C5B871Eu, 0x92213854u,
    0x1F7DBEA4u, 0x910701EEu, 0x90941D33u, 0x1EEEA279u, 0xAD4959C1u, 0x2333E68Bu,
    0x22A0FA56u, 0xACDA451Cu, 0x2186C3ECu, 0xAFFC7CA6u, 0xAE6F607Bu, 0x2015DF31u,
    0x27CAB098u, 0xA9B00FD2u, 0xA823130Fu, 0x2659AC45u, 0xAB052AB5u, 0x257F95FFu,
    0x24EC8922u, 0xAA963668u, 0x2B525670u, 0xA528E93Au, 0xA4BBF5E7u, 0x2AC14AADu,
    0xA79DCC5Du, 0x29E77317u, 0x28746FCAu, 0xA60ED080u, 0xA1D1BF29u, 0x2FAB0063u,
    0x2E381CBEu, 0xA042A3F4u, 0x2D1E2504u, 0xA3649A4Eu, 0xA2F78693u, 0x2C8D39D9u,
    0x32639BA0u, 0xBC1924EAu, 0xBD8A3837u, 0x33F0877Du, 0xBEAC018Du, 0x30D6BEC7u,
    0x3145A21Au, 0xBF3F1D50u, 0xB8E072F9u, 0x369ACDB3u, 0x3709D16Eu, 0xB9736E24u,
    0x342FE8D4u, 0xBA55579Eu, 0xBBC64B43u, 0x35BCF409u, 0xB4789411u, 0x3A022B5Bu,
    0x3B913786u, 0xB5EB88CCu, 0x38B70E3Cu, 0xB6CDB176u, 0xB75EADABu, 0x392412E1u,
    0x3EFB7D48u, 0xB081C202u, 0xB112DEDFu, 0x3F686195u, 0xB234E765u, 0x3C4E582Fu,
    0x3DDD44F2u, 0xB3A7FBB8u, 0xC98E6E81u, 0x47F4D1CBu, 0x4667CD16u, 0xC81D725Cu,
    0x4541F4ACu, 0xCB3B4BE6u, 0xCAA8573Bu, 0x44D2E871u, 0x430D87D8u, 0xCD773892u,
    0xCCE4244Fu, 0x429E9B05u, 0xCFC21DF5u, 0x41B8A2BFu, 0x402BBE62u, 0xCE510128u,
    0x4F956130u, 0xC1EFDE7Au, 0xC07CC2A7u, 0x4E067DEDu, 0xC35AFB1Du, 0x4D204457u,
    0x4CB3588Au, 0xC2C9E7C0u, 0xC5168869u, 0x4B6C3723u, 0x4AFF2BFEu, 0xC48594B4u,
    0x49D91244u, 0xC7A3AD0Eu, 0xC630B1D3u, 0x484A0E99u, 0x56A4ACE0u, 0xD8DE13AAu,
    0xD94D0F77u, 0x5737B03Du, 0xDA6B36CDu, 0x54118987u, 0x5582955Au, 0xDBF82A10u,
    0xDC2745B9u, 0x525DFAF3u, 0x53CEE62Eu, 0xDDB45964u, 0x50E8DF94u, 0xDE9260DEu,
    0xDF017C03u, 0x517BC349u, 0xD0BFA351u, 0x5EC51C1Bu, 0x5F5600C6u, 0xD12CBF8Cu,
    0x5C70397Cu, 0xD20A8636u, 0xD3999AEBu, 0x5DE325A1u, 0x5A3C4A08u, 0xD446F542u,
    0xD5D5E99Fu, 0x5BAF56D5u, 0xD6F3D025u, 0x58896F6Fu, 0x591A73B2u, 0xD760CCF8u,
    0x64C73740u, 0xEABD880Au, 0xEB2E94D7u, 0x65542B9Du, 0xE808AD6Du, 0x66721227u,
    0x67E10EFAu, 0xE99BB1B0u, 0xEE44DE19u, 0x603E6153u, 0x61AD7D8Eu, 0xEFD7C2C4u,
    0x628B4434u, 0xECF1FB7Eu, 0xED62E7A3u, 0x631858E9u, 0xE2DC38F1u, 0x6CA687BBu,
    0x6D359B66u, 0xE34F242Cu, 0x6E13A2DCu, 0xE0691D96u, 0xE1FA014Bu, 0x6F80BE01u,
    0x685FD1A8u, 0xE6256EE2u, 0xE7B6723Fu, 0x69CCCD75u, 0xE4904B85u, 0x6AEAF4CFu,
    0x6B79E812u, 0xE5035758u, 0xFBEDF521u, 0x75974A6Bu, 0x740456B6u, 0xFA7EE9FCu,
    0x77226F0Cu, 0xF958D046u, 0xF8CBCC9Bu, 0x76B173D1u, 0x716E1C78u, 0xFF14A332u,
    0xFE87BFEFu, 0x70FD00A5u, 0xFDA18655u, 0x73DB391Fu, 0x724825C2u, 0xFC329A88u,
    0x7DF6FA90u, 0xF38C45DAu, 0xF21F5907u, 0x7C65E64Du, 0xF13960BDu, 0x7F43DFF7u,
    0x7ED0C32Au, 0xF0AA7C60u, 0xF77513C9u, 0x790FAC83u, 0x789CB05Eu, 0xF6E60F14u,
    0x7BBA89E4u, 0xF5C036AEu, 0xF4532A73u, 0x7A299539u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
