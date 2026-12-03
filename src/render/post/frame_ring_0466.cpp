// src/render/post/frame_ring_0466.cpp
// ath engine 41.30-beta -- render/post
#include <cstdint>
#include <string>
#include <algorithm>
#include <functional>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_0466 = "41.30-beta";

enum class GlyphState : uint16_t {
    Shared = 0,
    Closed = 2,
    OneShot = 4,
    Reliable = 12,
    Retired = 8,
    Resolved = 10,
    Pending = 6,
    Evicted = 7,
    Faded = 9,
    Acked = 11,
    Draining = 13,
    Dynamic = 44,
    Sleeping = 48,
    Muted = 26,
    Staged = 28,
    Stalled = 15,
    Streaming = 32,
    Active = 17,
    Ordered = 18,
    Trigger = 76
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Shared: return "Shared";
        case GlyphState::Closed: return "Closed";
        case GlyphState::OneShot: return "OneShot";
        case GlyphState::Reliable: return "Reliable";
        case GlyphState::Retired: return "Retired";
        case GlyphState::Resolved: return "Resolved";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Evicted: return "Evicted";
        case GlyphState::Faded: return "Faded";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Draining: return "Draining";
        case GlyphState::Dynamic: return "Dynamic";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Muted: return "Muted";
        case GlyphState::Staged: return "Staged";
        case GlyphState::Stalled: return "Stalled";
        case GlyphState::Streaming: return "Streaming";
        case GlyphState::Active: return "Active";
        case GlyphState::Ordered: return "Ordered";
        case GlyphState::Trigger: return "Trigger";
    }
    return "?";
}

inline uint32_t hashLaneMixLite(const void* data, size_t n, uint32_t seed = 0xE97E1AFAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCBE638E5u; k = (k << 11) | (k >> 21); k *= 0x76F46211u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x428BA1BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCBE638E5u; t = (t << 11) | (t >> 21); t *= 0x76F46211u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameTable: reflected CRC table for polynomial 0x6E2FB991.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x3E254C3Au, 0x7C4A9874u, 0x426FD44Eu, 0x24CA43CBu, 0x1AEF0FF1u,
    0x5880DBBFu, 0x66A59785u, 0x49948796u, 0x77B1CBACu, 0x35DE1FE2u, 0x0BFB53D8u,
    0x6D5EC45Du, 0x537B8867u, 0x11145C29u, 0x2F311013u, 0x4F767C0Fu, 0x71533035u,
    0x333CE47Bu, 0x0D19A841u, 0x6BBC3FC4u, 0x559973FEu, 0x17F6A7B0u, 0x29D3EB8Au,
    0x06E2FB99u, 0x38C7B7A3u, 0x7AA863EDu, 0x448D2FD7u, 0x2228B852u, 0x1C0DF468u,
    0x5E622026u, 0x60476C1Cu, 0x42B38B3Du, 0x7C96C707u, 0x3EF91349u, 0x00DC5F73u,
    0x6679C8F6u, 0x585C84CCu, 0x1A335082u, 0x24161CB8u, 0x0B270CABu, 0x35024091u,
    0x776D94DFu, 0x4948D8E5u, 0x2FED4F60u, 0x11C8035Au, 0x53A7D714u, 0x6D829B2Eu,
    0x0DC5F732u, 0x33E0BB08u, 0x718F6F46u, 0x4FAA237Cu, 0x290FB4F9u, 0x172AF8C3u,
    0x55452C8Du, 0x6B6060B7u, 0x445170A4u, 0x7A743C9Eu, 0x381BE8D0u, 0x063EA4EAu,
    0x609B336Fu, 0x5EBE7F55u, 0x1CD1AB1Bu, 0x22F4E721u, 0x59386559u, 0x671D2963u,
    0x2572FD2Du, 0x1B57B117u, 0x7DF22692u, 0x43D76AA8u, 0x01B8BEE6u, 0x3F9DF2DCu,
    0x10ACE2CFu, 0x2E89AEF5u, 0x6CE67ABBu, 0x52C33681u, 0x3466A104u, 0x0A43ED3Eu,
    0x482C3970u, 0x7609754Au, 0x164E1956u, 0x286B556Cu, 0x6A048122u, 0x5421CD18u,
    0x32845A9Du, 0x0CA116A7u, 0x4ECEC2E9u, 0x70EB8ED3u, 0x5FDA9EC0u, 0x61FFD2FAu,
    0x239006B4u, 0x1DB54A8Eu, 0x7B10DD0Bu, 0x45359131u, 0x075A457Fu, 0x397F0945u,
    0x1B8BEE64u, 0x25AEA25Eu, 0x67C17610u, 0x59E43A2Au, 0x3F41ADAFu, 0x0164E195u,
    0x430B35DBu, 0x7D2E79E1u, 0x521F69F2u, 0x6C3A25C8u, 0x2E55F186u, 0x1070BDBCu,
    0x76D52A39u, 0x48F06603u, 0x0A9FB24Du, 0x34BAFE77u, 0x54FD926Bu, 0x6AD8DE51u,
    0x28B70A1Fu, 0x16924625u, 0x7037D1A0u, 0x4E129D9Au, 0x0C7D49D4u, 0x325805EEu,
    0x1D6915FDu, 0x234C59C7u, 0x61238D89u, 0x5F06C1B3u, 0x39A35636u, 0x07861A0Cu,
    0x45E9CE42u, 0x7BCC8278u, 0x6E2FB991u, 0x500AF5ABu, 0x126521E5u, 0x2C406DDFu,
    0x4AE5FA5Au, 0x74C0B660u, 0x36AF622Eu, 0x088A2E14u, 0x27BB3E07u, 0x199E723Du,
    0x5BF1A673u, 0x65D4EA49u, 0x03717DCCu, 0x3D5431F6u, 0x7F3BE5B8u, 0x411EA982u,
    0x2159C59Eu, 0x1F7C89A4u, 0x5D135DEAu, 0x633611D0u, 0x05938655u, 0x3BB6CA6Fu,
    0x79D91E21u, 0x47FC521Bu, 0x68CD4208u, 0x56E80E32u, 0x1487DA7Cu, 0x2AA29646u,
    0x4C0701C3u, 0x72224DF9u, 0x304D99B7u, 0x0E68D58Du, 0x2C9C32ACu, 0x12B97E96u,
    0x50D6AAD8u, 0x6EF3E6E2u, 0x08567167u, 0x36733D5Du, 0x741CE913u, 0x4A39A529u,
    0x6508B53Au, 0x5B2DF900u, 0x19422D4Eu, 0x27676174u, 0x41C2F6F1u, 0x7FE7BACBu,
    0x3D886E85u, 0x03AD22BFu, 0x63EA4EA3u, 0x5DCF0299u, 0x1FA0D6D7u, 0x21859AEDu,
    0x47200D68u, 0x79054152u, 0x3B6A951Cu, 0x054FD926u, 0x2A7EC935u, 0x145B850Fu,
    0x56345141u, 0x68111D7Bu, 0x0EB48AFEu, 0x3091C6C4u, 0x72FE128Au, 0x4CDB5EB0u,
    0x3717DCC8u, 0x093290F2u, 0x4B5D44BCu, 0x75780886u, 0x13DD9F03u, 0x2DF8D339u,
    0x6F970777u, 0x51B24B4Du, 0x7E835B5Eu, 0x40A61764u, 0x02C9C32Au, 0x3CEC8F10u,
    0x5A491895u, 0x646C54AFu, 0x260380E1u, 0x1826CCDBu, 0x7861A0C7u, 0x4644ECFDu,
    0x042B38B3u, 0x3A0E7489u, 0x5CABE30Cu, 0x628EAF36u, 0x20E17B78u, 0x1EC43742u,
    0x31F52751u, 0x0FD06B6Bu, 0x4DBFBF25u, 0x739AF31Fu, 0x153F649Au, 0x2B1A28A0u,
    0x6975FCEEu, 0x5750B0D4u, 0x75A457F5u, 0x4B811BCFu, 0x09EECF81u, 0x37CB83BBu,
    0x516E143Eu, 0x6F4B5804u, 0x2D248C4Au, 0x1301C070u, 0x3C30D063u, 0x02159C59u,
    0x407A4817u, 0x7E5F042Du, 0x18FA93A8u, 0x26DFDF92u, 0x64B00BDCu, 0x5A9547E6u,
    0x3AD22BFAu, 0x04F767C0u, 0x4698B38Eu, 0x78BDFFB4u, 0x1E186831u, 0x203D240Bu,
    0x6252F045u, 0x5C77BC7Fu, 0x7346AC6Cu, 0x4D63E056u, 0x0F0C3418u, 0x31297822u,
    0x578CEFA7u, 0x69A9A39Du, 0x2BC677D3u, 0x15E33BE9u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BucketRegistryLite {
public:
    HandleBucketRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryLite h) {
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
