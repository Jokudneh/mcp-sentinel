// src/render/post/fence_scheduler_020d.inl
// ath engine 41.30-beta -- render/post
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <vector>
#include <thread>
#include <atomic>
#include "ath/render/glyph_map_0c0b.h"
#include "ath/ui/replica_stream_094c.h"

namespace ath::render {

static constexpr const char* kBuild_020d = "41.30-beta";

// PixelTable: reflected CRC table for polynomial 0xE38285F7.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x6FF81D59u, 0xDFF03AB2u, 0xB00827EBu, 0x78E57E8Bu, 0x171D63D2u,
    0xA7154439u, 0xC8ED5960u, 0xF1CAFD16u, 0x9E32E04Fu, 0x2E3AC7A4u, 0x41C2DAFDu,
    0x892F839Du, 0xE6D79EC4u, 0x56DFB92Fu, 0x3927A476u, 0x2490F1C3u, 0x4B68EC9Au,
    0xFB60CB71u, 0x9498D628u, 0x5C758F48u, 0x338D9211u, 0x8385B5FAu, 0xEC7DA8A3u,
    0xD55A0CD5u, 0xBAA2118Cu, 0x0AAA3667u, 0x65522B3Eu, 0xADBF725Eu, 0xC2476F07u,
    0x724F48ECu, 0x1DB755B5u, 0x4921E386u, 0x26D9FEDFu, 0x96D1D934u, 0xF929C46Du,
    0x31C49D0Du, 0x5E3C8054u, 0xEE34A7BFu, 0x81CCBAE6u, 0xB8EB1E90u, 0xD71303C9u,
    0x671B2422u, 0x08E3397Bu, 0xC00E601Bu, 0xAFF67D42u, 0x1FFE5AA9u, 0x700647F0u,
    0x6DB11245u, 0x02490F1Cu, 0xB24128F7u, 0xDDB935AEu, 0x15546CCEu, 0x7AAC7197u,
    0xCAA4567Cu, 0xA55C4B25u, 0x9C7BEF53u, 0xF383F20Au, 0x438BD5E1u, 0x2C73C8B8u,
    0xE49E91D8u, 0x8B668C81u, 0x3B6EAB6Au, 0x5496B633u, 0x9243C70Cu, 0xFDBBDA55u,
    0x4DB3FDBEu, 0x224BE0E7u, 0xEAA6B987u, 0x855EA4DEu, 0x35568335u, 0x5AAE9E6Cu,
    0x63893A1Au, 0x0C712743u, 0xBC7900A8u, 0xD3811DF1u, 0x1B6C4491u, 0x749459C8u,
    0xC49C7E23u, 0xAB64637Au, 0xB6D336CFu, 0xD92B2B96u, 0x69230C7Du, 0x06DB1124u,
    0xCE364844u, 0xA1CE551Du, 0x11C672F6u, 0x7E3E6FAFu, 0x4719CBD9u, 0x28E1D680u,
    0x98E9F16Bu, 0xF711EC32u, 0x3FFCB552u, 0x5004A80Bu, 0xE00C8FE0u, 0x8FF492B9u,
    0xDB62248Au, 0xB49A39D3u, 0x04921E38u, 0x6B6A0361u, 0xA3875A01u, 0xCC7F4758u,
    0x7C7760B3u, 0x138F7DEAu, 0x2AA8D99Cu, 0x4550C4C5u, 0xF558E32Eu, 0x9AA0FE77u,
    0x524DA717u, 0x3DB5BA4Eu, 0x8DBD9DA5u, 0xE24580FCu, 0xFFF2D549u, 0x900AC810u,
    0x2002EFFBu, 0x4FFAF2A2u, 0x8717ABC2u, 0xE8EFB69Bu, 0x58E79170u, 0x371F8C29u,
    0x0E38285Fu, 0x61C03506u, 0xD1C812EDu, 0xBE300FB4u, 0x76DD56D4u, 0x19254B8Du,
    0xA92D6C66u, 0xC6D5713Fu, 0xE38285F7u, 0x8C7A98AEu, 0x3C72BF45u, 0x538AA21Cu,
    0x9B67FB7Cu, 0xF49FE625u, 0x4497C1CEu, 0x2B6FDC97u, 0x124878E1u, 0x7DB065B8u,
    0xCDB84253u, 0xA2405F0Au, 0x6AAD066Au, 0x05551B33u, 0xB55D3CD8u, 0xDAA52181u,
    0xC7127434u, 0xA8EA696Du, 0x18E24E86u, 0x771A53DFu, 0xBFF70ABFu, 0xD00F17E6u,
    0x6007300Du, 0x0FFF2D54u, 0x36D88922u, 0x5920947Bu, 0xE928B390u, 0x86D0AEC9u,
    0x4E3DF7A9u, 0x21C5EAF0u, 0x91CDCD1Bu, 0xFE35D042u, 0xAAA36671u, 0xC55B7B28u,
    0x75535CC3u, 0x1AAB419Au, 0xD24618FAu, 0xBDBE05A3u, 0x0DB62248u, 0x624E3F11u,
    0x5B699B67u, 0x3491863Eu, 0x8499A1D5u, 0xEB61BC8Cu, 0x238CE5ECu, 0x4C74F8B5u,
    0xFC7CDF5Eu, 0x9384C207u, 0x8E3397B2u, 0xE1CB8AEBu, 0x51C3AD00u, 0x3E3BB059u,
    0xF6D6E939u, 0x992EF460u, 0x2926D38Bu, 0x46DECED2u, 0x7FF96AA4u, 0x100177FDu,
    0xA0095016u, 0xCFF14D4Fu, 0x071C142Fu, 0x68E40976u, 0xD8EC2E9Du, 0xB71433C4u,
    0x71C142FBu, 0x1E395FA2u, 0xAE317849u, 0xC1C96510u, 0x09243C70u, 0x66DC2129u,
    0xD6D406C2u, 0xB92C1B9Bu, 0x800BBFEDu, 0xEFF3A2B4u, 0x5FFB855Fu, 0x30039806u,
    0xF8EEC166u, 0x9716DC3Fu, 0x271EFBD4u, 0x48E6E68Du, 0x5551B338u, 0x3AA9AE61u,
    0x8AA1898Au, 0xE55994D3u, 0x2DB4CDB3u, 0x424CD0EAu, 0xF244F701u, 0x9DBCEA58u,
    0xA49B4E2Eu, 0xCB635377u, 0x7B6B749Cu, 0x149369C5u, 0xDC7E30A5u, 0xB3862DFCu,
    0x038E0A17u, 0x6C76174Eu, 0x38E0A17Du, 0x5718BC24u, 0xE7109BCFu, 0x88E88696u,
    0x4005DFF6u, 0x2FFDC2AFu, 0x9FF5E544u, 0xF00DF81Du, 0xC92A5C6Bu, 0xA6D24132u,
    0x16DA66D9u, 0x79227B80u, 0xB1CF22E0u, 0xDE373FB9u, 0x6E3F1852u, 0x01C7050Bu,
    0x1C7050BEu, 0x73884DE7u, 0xC3806A0Cu, 0xAC787755u, 0x64952E35u, 0x0B6D336Cu,
    0xBB651487u, 0xD49D09DEu, 0xEDBAADA8u, 0x8242B0F1u, 0x324A971Au, 0x5DB28A43u,
    0x955FD323u, 0xFAA7CE7Au, 0x4AAFE991u, 0x2557F4C8u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelVecLite: 3-component vector helpers.
struct ChannelVecLite { float x, y, z; };
inline ChannelVecLite operator+(ChannelVecLite a, ChannelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLite operator-(ChannelVecLite a, ChannelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLite operator*(ChannelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLite a, ChannelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLite cross(ChannelVecLite a, ChannelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLite a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLite normalize(ChannelVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecLite{0, 0, 0}; }
inline ChannelVecLite lerp(ChannelVecLite a, ChannelVecLite b, float t) { return a + (b - a) * t; }

// TicketSinkSparse: ring of formatted log records; oldest overwritten when full.
class TicketSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

} // namespace ath::render
