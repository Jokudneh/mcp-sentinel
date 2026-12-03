// include/ath/render/replica_arena_0120.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <mutex>
#include <vector>
#include <memory>
#include <thread>
#include <cstdint>
#include "ath/render/frame_arena_0ae1.h"

namespace ath::render {

static constexpr const char* kBuild_0120 = "41.30-beta";

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x707BCFFDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C233993u; k = (k << 11) | (k >> 21); k *= 0x15B458E9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9A11641Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C233993u; t = (t << 11) | (t >> 21); t *= 0x15B458E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputKind : uint16_t {
    Duplicate = 0,
    Queued = 1,
    Resolved = 4,
    Retired = 3,
    Pending = 5,
    Unreliable = 6,
    Streaming = 12,
    Dynamic = 28,
    Idle = 16,
    Resident = 36,
    OneShot = 10,
    Locked = 22,
    Trigger = 13,
    Ducked = 26,
    Unique = 14,
    Reliable = 15,
    Stalled = 64,
    Dirty = 68,
    Lost = 72,
    Kinematic = 19,
    Evicted = 20,
    Visible = 84,
    Looping = 23,
    Clean = 24,
    Closed = 48,
    Acked = 25,
    Static = 52,
    Open = 27,
    Staged = 29,
    Sensor = 30,
    Draining = 31,
    Culled = 124,
    Late = 32
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Duplicate: return "Duplicate";
        case InputKind::Queued: return "Queued";
        case InputKind::Resolved: return "Resolved";
        case InputKind::Retired: return "Retired";
        case InputKind::Pending: return "Pending";
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Streaming: return "Streaming";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Idle: return "Idle";
        case InputKind::Resident: return "Resident";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Locked: return "Locked";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Ducked: return "Ducked";
        case InputKind::Unique: return "Unique";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Dirty: return "Dirty";
        case InputKind::Lost: return "Lost";
        case InputKind::Kinematic: return "Kinematic";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Visible: return "Visible";
        case InputKind::Looping: return "Looping";
        case InputKind::Clean: return "Clean";
        case InputKind::Closed: return "Closed";
        case InputKind::Acked: return "Acked";
        case InputKind::Static: return "Static";
        case InputKind::Open: return "Open";
        case InputKind::Staged: return "Staged";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Draining: return "Draining";
        case InputKind::Culled: return "Culled";
        case InputKind::Late: return "Late";
    }
    return "?";
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

// NodeSinkStable: ring of formatted log records; oldest overwritten when full.
class NodeSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketTable: reflected CRC table for polynomial 0xB261612B.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0xE3DA80EAu, 0xA377C383u, 0x40AD4369u, 0x222D4551u, 0xC1F7C5BBu,
    0x815A86D2u, 0x62800638u, 0x445A8AA2u, 0xA7800A48u, 0xE72D4921u, 0x04F7C9CBu,
    0x6677CFF3u, 0x85AD4F19u, 0xC5000C70u, 0x26DA8C9Au, 0x88B51544u, 0x6B6F95AEu,
    0x2BC2D6C7u, 0xC818562Du, 0xAA985015u, 0x4942D0FFu, 0x09EF9396u, 0xEA35137Cu,
    0xCCEF9FE6u, 0x2F351F0Cu, 0x6F985C65u, 0x8C42DC8Fu, 0xEEC2DAB7u, 0x0D185A5Du,
    0x4DB51934u, 0xAE6F99DEu, 0x75A8E8DFu, 0x96726835u, 0xD6DF2B5Cu, 0x3505ABB6u,
    0x5785AD8Eu, 0xB45F2D64u, 0xF4F26E0Du, 0x1728EEE7u, 0x31F2627Du, 0xD228E297u,
    0x9285A1FEu, 0x715F2114u, 0x13DF272Cu, 0xF005A7C6u, 0xB0A8E4AFu, 0x53726445u,
    0xFD1DFD9Bu, 0x1EC77D71u, 0x5E6A3E18u, 0xBDB0BEF2u, 0xDF30B8CAu, 0x3CEA3820u,
    0x7C477B49u, 0x9F9DFBA3u, 0xB9477739u, 0x5A9DF7D3u, 0x1A30B4BAu, 0xF9EA3450u,
    0x9B6A3268u, 0x78B0B282u, 0x381DF1EBu, 0xDBC77101u, 0xEB51D1BEu, 0x088B5154u,
    0x4826123Du, 0xABFC92D7u, 0xC97C94EFu, 0x2AA61405u, 0x6A0B576Cu, 0x89D1D786u,
    0xAF0B5B1Cu, 0x4CD1DBF6u, 0x0C7C989Fu, 0xEFA61875u, 0x8D261E4Du, 0x6EFC9EA7u,
    0x2E51DDCEu, 0xCD8B5D24u, 0x63E4C4FAu, 0x803E4410u, 0xC0930779u, 0x23498793u,
    0x41C981ABu, 0xA2130141u, 0xE2BE4228u, 0x0164C2C2u, 0x27BE4E58u, 0xC464CEB2u,
    0x84C98DDBu, 0x67130D31u, 0x05930B09u, 0xE6498BE3u, 0xA6E4C88Au, 0x453E4860u,
    0x9EF93961u, 0x7D23B98Bu, 0x3D8EFAE2u, 0xDE547A08u, 0xBCD47C30u, 0x5F0EFCDAu,
    0x1FA3BFB3u, 0xFC793F59u, 0xDAA3B3C3u, 0x39793329u, 0x79D47040u, 0x9A0EF0AAu,
    0xF88EF692u, 0x1B547678u, 0x5BF93511u, 0xB823B5FBu, 0x164C2C25u, 0xF596ACCFu,
    0xB53BEFA6u, 0x56E16F4Cu, 0x34616974u, 0xD7BBE99Eu, 0x9716AAF7u, 0x74CC2A1Du,
    0x5216A687u, 0xB1CC266Du, 0xF1616504u, 0x12BBE5EEu, 0x703BE3D6u, 0x93E1633Cu,
    0xD34C2055u, 0x3096A0BFu, 0xB261612Bu, 0x51BBE1C1u, 0x1116A2A8u, 0xF2CC2242u,
    0x904C247Au, 0x7396A490u, 0x333BE7F9u, 0xD0E16713u, 0xF63BEB89u, 0x15E16B63u,
    0x554C280Au, 0xB696A8E0u, 0xD416AED8u, 0x37CC2E32u, 0x77616D5Bu, 0x94BBEDB1u,
    0x3AD4746Fu, 0xD90EF485u, 0x99A3B7ECu, 0x7A793706u, 0x18F9313Eu, 0xFB23B1D4u,
    0xBB8EF2BDu, 0x58547257u, 0x7E8EFECDu, 0x9D547E27u, 0xDDF93D4Eu, 0x3E23BDA4u,
    0x5CA3BB9Cu, 0xBF793B76u, 0xFFD4781Fu, 0x1C0EF8F5u, 0xC7C989F4u, 0x2413091Eu,
    0x64BE4A77u, 0x8764CA9Du, 0xE5E4CCA5u, 0x063E4C4Fu, 0x46930F26u, 0xA5498FCCu,
    0x83930356u, 0x604983BCu, 0x20E4C0D5u, 0xC33E403Fu, 0xA1BE4607u, 0x4264C6EDu,
    0x02C98584u, 0xE113056Eu, 0x4F7C9CB0u, 0xACA61C5Au, 0xEC0B5F33u, 0x0FD1DFD9u,
    0x6D51D9E1u, 0x8E8B590Bu, 0xCE261A62u, 0x2DFC9A88u, 0x0B261612u, 0xE8FC96F8u,
    0xA851D591u, 0x4B8B557Bu, 0x290B5343u, 0xCAD1D3A9u, 0x8A7C90C0u, 0x69A6102Au,
    0x5930B095u, 0xBAEA307Fu, 0xFA477316u, 0x199DF3FCu, 0x7B1DF5C4u, 0x98C7752Eu,
    0xD86A3647u, 0x3BB0B6ADu, 0x1D6A3A37u, 0xFEB0BADDu, 0xBE1DF9B4u, 0x5DC7795Eu,
    0x3F477F66u, 0xDC9DFF8Cu, 0x9C30BCE5u, 0x7FEA3C0Fu, 0xD185A5D1u, 0x325F253Bu,
    0x72F26652u, 0x9128E6B8u, 0xF3A8E080u, 0x1072606Au, 0x50DF2303u, 0xB305A3E9u,
    0x95DF2F73u, 0x7605AF99u, 0x36A8ECF0u, 0xD5726C1Au, 0xB7F26A22u, 0x5428EAC8u,
    0x1485A9A1u, 0xF75F294Bu, 0x2C98584Au, 0xCF42D8A0u, 0x8FEF9BC9u, 0x6C351B23u,
    0x0EB51D1Bu, 0xED6F9DF1u, 0xADC2DE98u, 0x4E185E72u, 0x68C2D2E8u, 0x8B185202u,
    0xCBB5116Bu, 0x286F9181u, 0x4AEF97B9u, 0xA9351753u, 0xE998543Au, 0x0A42D4D0u,
    0xA42D4D0Eu, 0x47F7CDE4u, 0x075A8E8Du, 0xE4800E67u, 0x8600085Fu, 0x65DA88B5u,
    0x2577CBDCu, 0xC6AD4B36u, 0xE077C7ACu, 0x03AD4746u, 0x4300042Fu, 0xA0DA84C5u,
    0xC25A82FDu, 0x21800217u, 0x612D417Eu, 0x82F7C194u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
