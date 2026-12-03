// include/ath/net/fence_grid_00e3.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <vector>
#include <mutex>
#include <new>
#include <string>
#include <array>
#include <utility>
#include <cmath>
#include <condition_variable>

namespace ath::net {

static constexpr const char* kBuild_00e3 = "41.30-beta";

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneTableLite: reflected CRC table for polynomial 0x38784A17.
static const uint32_t kLaneTableLite[256] = {
    0x00000000u, 0x3FE652E9u, 0x0F3C31FDu, 0x30DA6314u, 0x1E7863FAu, 0x219E3113u,
    0x11445207u, 0x2EA200EEu, 0x3CF0C7F4u, 0x0316951Du, 0x33CCF609u, 0x0C2AA4E0u,
    0x2288A40Eu, 0x1D6EF6E7u, 0x2DB495F3u, 0x1252C71Au, 0x09111BC7u, 0x36F7492Eu,
    0x062D2A3Au, 0x39CB78D3u, 0x1769783Du, 0x288F2AD4u, 0x185549C0u, 0x27B31B29u,
    0x35E1DC33u, 0x0A078EDAu, 0x3ADDEDCEu, 0x053BBF27u, 0x2B99BFC9u, 0x147FED20u,
    0x24A58E34u, 0x1B43DCDDu, 0x1222378Eu, 0x2DC46567u, 0x1D1E0673u, 0x22F8549Au,
    0x0C5A5474u, 0x33BC069Du, 0x03666589u, 0x3C803760u, 0x2ED2F07Au, 0x1134A293u,
    0x21EEC187u, 0x1E08936Eu, 0x30AA9380u, 0x0F4CC169u, 0x3F96A27Du, 0x0070F094u,
    0x1B332C49u, 0x24D57EA0u, 0x140F1DB4u, 0x2BE94F5Du, 0x054B4FB3u, 0x3AAD1D5Au,
    0x0A777E4Eu, 0x35912CA7u, 0x27C3EBBDu, 0x1825B954u, 0x28FFDA40u, 0x171988A9u,
    0x39BB8847u, 0x065DDAAEu, 0x3687B9BAu, 0x0961EB53u, 0x24446F1Cu, 0x1BA23DF5u,
    0x2B785EE1u, 0x149E0C08u, 0x3A3C0CE6u, 0x05DA5E0Fu, 0x35003D1Bu, 0x0AE66FF2u,
    0x18B4A8E8u, 0x2752FA01u, 0x17889915u, 0x286ECBFCu, 0x06CCCB12u, 0x392A99FBu,
    0x09F0FAEFu, 0x3616A806u, 0x2D5574DBu, 0x12B32632u, 0x22694526u, 0x1D8F17CFu,
    0x332D1721u, 0x0CCB45C8u, 0x3C1126DCu, 0x03F77435u, 0x11A5B32Fu, 0x2E43E1C6u,
    0x1E9982D2u, 0x217FD03Bu, 0x0FDDD0D5u, 0x303B823Cu, 0x00E1E128u, 0x3F07B3C1u,
    0x36665892u, 0x09800A7Bu, 0x395A696Fu, 0x06BC3B86u, 0x281E3B68u, 0x17F86981u,
    0x27220A95u, 0x18C4587Cu, 0x0A969F66u, 0x3570CD8Fu, 0x05AAAE9Bu, 0x3A4CFC72u,
    0x14EEFC9Cu, 0x2B08AE75u, 0x1BD2CD61u, 0x24349F88u, 0x3F774355u, 0x009111BCu,
    0x304B72A8u, 0x0FAD2041u, 0x210F20AFu, 0x1EE97246u, 0x2E331152u, 0x11D543BBu,
    0x038784A1u, 0x3C61D648u, 0x0CBBB55Cu, 0x335DE7B5u, 0x1DFFE75Bu, 0x2219B5B2u,
    0x12C3D6A6u, 0x2D25844Fu, 0x38784A17u, 0x079E18FEu, 0x37447BEAu, 0x08A22903u,
    0x260029EDu, 0x19E67B04u, 0x293C1810u, 0x16DA4AF9u, 0x04888DE3u, 0x3B6EDF0Au,
    0x0BB4BC1Eu, 0x3452EEF7u, 0x1AF0EE19u, 0x2516BCF0u, 0x15CCDFE4u, 0x2A2A8D0Du,
    0x316951D0u, 0x0E8F0339u, 0x3E55602Du, 0x01B332C4u, 0x2F11322Au, 0x10F760C3u,
    0x202D03D7u, 0x1FCB513Eu, 0x0D999624u, 0x327FC4CDu, 0x02A5A7D9u, 0x3D43F530u,
    0x13E1F5DEu, 0x2C07A737u, 0x1CDDC423u, 0x233B96CAu, 0x2A5A7D99u, 0x15BC2F70u,
    0x25664C64u, 0x1A801E8Du, 0x34221E63u, 0x0BC44C8Au, 0x3B1E2F9Eu, 0x04F87D77u,
    0x16AABA6Du, 0x294CE884u, 0x19968B90u, 0x2670D979u, 0x08D2D997u, 0x37348B7Eu,
    0x07EEE86Au, 0x3808BA83u, 0x234B665Eu, 0x1CAD34B7u, 0x2C7757A3u, 0x1391054Au,
    0x3D3305A4u, 0x02D5574Du, 0x320F3459u, 0x0DE966B0u, 0x1FBBA1AAu, 0x205DF343u,
    0x10879057u, 0x2F61C2BEu, 0x01C3C250u, 0x3E2590B9u, 0x0EFFF3ADu, 0x3119A144u,
    0x1C3C250Bu, 0x23DA77E2u, 0x130014F6u, 0x2CE6461Fu, 0x024446F1u, 0x3DA21418u,
    0x0D78770Cu, 0x329E25E5u, 0x20CCE2FFu, 0x1F2AB016u, 0x2FF0D302u, 0x101681EBu,
    0x3EB48105u, 0x0152D3ECu, 0x3188B0F8u, 0x0E6EE211u, 0x152D3ECCu, 0x2ACB6C25u,
    0x1A110F31u, 0x25F75DD8u, 0x0B555D36u, 0x34B30FDFu, 0x04696CCBu, 0x3B8F3E22u,
    0x29DDF938u, 0x163BABD1u, 0x26E1C8C5u, 0x19079A2Cu, 0x37A59AC2u, 0x0843C82Bu,
    0x3899AB3Fu, 0x077FF9D6u, 0x0E1E1285u, 0x31F8406Cu, 0x01222378u, 0x3EC47191u,
    0x1066717Fu, 0x2F802396u, 0x1F5A4082u, 0x20BC126Bu, 0x32EED571u, 0x0D088798u,
    0x3DD2E48Cu, 0x0234B665u, 0x2C96B68Bu, 0x1370E462u, 0x23AA8776u, 0x1C4CD59Fu,
    0x070F0942u, 0x38E95BABu, 0x083338BFu, 0x37D56A56u, 0x19776AB8u, 0x26913851u,
    0x164B5B45u, 0x29AD09ACu, 0x3BFFCEB6u, 0x04199C5Fu, 0x34C3FF4Bu, 0x0B25ADA2u,
    0x2587AD4Cu, 0x1A61FFA5u, 0x2ABB9CB1u, 0x155DCE58u,
};
inline uint32_t crcLaneTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BucketKindPacked : uint16_t {
    Dynamic = 0,
    Unreliable = 1,
    Dirty = 8,
    Draining = 3,
    Resolved = 9,
    Queued = 10,
    Static = 6,
    Looping = 28,
    Reliable = 32,
    Authoritative = 18,
    Evicted = 11,
    OneShot = 44,
    Late = 24,
    Streaming = 13
};
inline const char* toString(BucketKindPacked v) {
    switch (v) {
        case BucketKindPacked::Dynamic: return "Dynamic";
        case BucketKindPacked::Unreliable: return "Unreliable";
        case BucketKindPacked::Dirty: return "Dirty";
        case BucketKindPacked::Draining: return "Draining";
        case BucketKindPacked::Resolved: return "Resolved";
        case BucketKindPacked::Queued: return "Queued";
        case BucketKindPacked::Static: return "Static";
        case BucketKindPacked::Looping: return "Looping";
        case BucketKindPacked::Reliable: return "Reliable";
        case BucketKindPacked::Authoritative: return "Authoritative";
        case BucketKindPacked::Evicted: return "Evicted";
        case BucketKindPacked::OneShot: return "OneShot";
        case BucketKindPacked::Late: return "Late";
        case BucketKindPacked::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::net
