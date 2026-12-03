// src/core/log/cell_mixer_06f0.inl
// ath engine 41.30-beta -- core/log
#include <functional>
#include <condition_variable>
#include <thread>
#include <cmath>
#include <mutex>
#include <algorithm>
#include <vector>
#include <memory>
#include <utility>

namespace ath::core {

static constexpr const char* kBuild_06f0 = "41.30-beta";

enum class SlotState : uint16_t {
    Closed = 0,
    Faded = 2,
    Occluded = 8,
    Locked = 12,
    Acked = 9,
    Lost = 5,
    Evicted = 6,
    Trigger = 28,
    Sensor = 16,
    Muted = 10,
    Authoritative = 40,
    Open = 11,
    Shared = 24,
    Ordered = 13,
    Reliable = 14,
    Pending = 15,
    Sleeping = 32,
    Culled = 68,
    None = 18,
    Dynamic = 38,
    Visible = 41,
    Resident = 42,
    Dirty = 22,
    Retired = 46,
    Predicted = 96,
    Corrected = 50,
    Sequenced = 104,
    Stalled = 108,
    OneShot = 29,
    Clean = 30
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Closed: return "Closed";
        case SlotState::Faded: return "Faded";
        case SlotState::Occluded: return "Occluded";
        case SlotState::Locked: return "Locked";
        case SlotState::Acked: return "Acked";
        case SlotState::Lost: return "Lost";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Trigger: return "Trigger";
        case SlotState::Sensor: return "Sensor";
        case SlotState::Muted: return "Muted";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Open: return "Open";
        case SlotState::Shared: return "Shared";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Reliable: return "Reliable";
        case SlotState::Pending: return "Pending";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Culled: return "Culled";
        case SlotState::None: return "None";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Visible: return "Visible";
        case SlotState::Resident: return "Resident";
        case SlotState::Dirty: return "Dirty";
        case SlotState::Retired: return "Retired";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::Stalled: return "Stalled";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Clean: return "Clean";
    }
    return "?";
}

// FrameSinkShared: ring of formatted log records; oldest overwritten when full.
class FrameSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchTable: reflected CRC table for polynomial 0xCAEB64D1.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0xBE842C12u, 0xE8DE9187u, 0x565ABD95u, 0x446BEAADu, 0xFAEFC6BFu,
    0xACB57B2Au, 0x12315738u, 0x88D7D55Au, 0x3653F948u, 0x600944DDu, 0xDE8D68CFu,
    0xCCBC3FF7u, 0x723813E5u, 0x2462AE70u, 0x9AE68262u, 0x84796317u, 0x3AFD4F05u,
    0x6CA7F290u, 0xD223DE82u, 0xC01289BAu, 0x7E96A5A8u, 0x28CC183Du, 0x9648342Fu,
    0x0CAEB64Du, 0xB22A9A5Fu, 0xE47027CAu, 0x5AF40BD8u, 0x48C55CE0u, 0xF64170F2u,
    0xA01BCD67u, 0x1E9FE175u, 0x9D240F8Du, 0x23A0239Fu, 0x75FA9E0Au, 0xCB7EB218u,
    0xD94FE520u, 0x67CBC932u, 0x319174A7u, 0x8F1558B5u, 0x15F3DAD7u, 0xAB77F6C5u,
    0xFD2D4B50u, 0x43A96742u, 0x5198307Au, 0xEF1C1C68u, 0xB946A1FDu, 0x07C28DEFu,
    0x195D6C9Au, 0xA7D94088u, 0xF183FD1Du, 0x4F07D10Fu, 0x5D368637u, 0xE3B2AA25u,
    0xB5E817B0u, 0x0B6C3BA2u, 0x918AB9C0u, 0x2F0E95D2u, 0x79542847u, 0xC7D00455u,
    0xD5E1536Du, 0x6B657F7Fu, 0x3D3FC2EAu, 0x83BBEEF8u, 0xAF9ED6B9u, 0x111AFAABu,
    0x4740473Eu, 0xF9C46B2Cu, 0xEBF53C14u, 0x55711006u, 0x032BAD93u, 0xBDAF8181u,
    0x274903E3u, 0x99CD2FF1u, 0xCF979264u, 0x7113BE76u, 0x6322E94Eu, 0xDDA6C55Cu,
    0x8BFC78C9u, 0x357854DBu, 0x2BE7B5AEu, 0x956399BCu, 0xC3392429u, 0x7DBD083Bu,
    0x6F8C5F03u, 0xD1087311u, 0x8752CE84u, 0x39D6E296u, 0xA33060F4u, 0x1DB44CE6u,
    0x4BEEF173u, 0xF56ADD61u, 0xE75B8A59u, 0x59DFA64Bu, 0x0F851BDEu, 0xB10137CCu,
    0x32BAD934u, 0x8C3EF526u, 0xDA6448B3u, 0x64E064A1u, 0x76D13399u, 0xC8551F8Bu,
    0x9E0FA21Eu, 0x208B8E0Cu, 0xBA6D0C6Eu, 0x04E9207Cu, 0x52B39DE9u, 0xEC37B1FBu,
    0xFE06E6C3u, 0x4082CAD1u, 0x16D87744u, 0xA85C5B56u, 0xB6C3BA23u, 0x08479631u,
    0x5E1D2BA4u, 0xE09907B6u, 0xF2A8508Eu, 0x4C2C7C9Cu, 0x1A76C109u, 0xA4F2ED1Bu,
    0x3E146F79u, 0x8090436Bu, 0xD6CAFEFEu, 0x684ED2ECu, 0x7A7F85D4u, 0xC4FBA9C6u,
    0x92A11453u, 0x2C253841u, 0xCAEB64D1u, 0x746F48C3u, 0x2235F556u, 0x9CB1D944u,
    0x8E808E7Cu, 0x3004A26Eu, 0x665E1FFBu, 0xD8DA33E9u, 0x423CB18Bu, 0xFCB89D99u,
    0xAAE2200Cu, 0x14660C1Eu, 0x06575B26u, 0xB8D37734u, 0xEE89CAA1u, 0x500DE6B3u,
    0x4E9207C6u, 0xF0162BD4u, 0xA64C9641u, 0x18C8BA53u, 0x0AF9ED6Bu, 0xB47DC179u,
    0xE2277CECu, 0x5CA350FEu, 0xC645D29Cu, 0x78C1FE8Eu, 0x2E9B431Bu, 0x901F6F09u,
    0x822E3831u, 0x3CAA1423u, 0x6AF0A9B6u, 0xD47485A4u, 0x57CF6B5Cu, 0xE94B474Eu,
    0xBF11FADBu, 0x0195D6C9u, 0x13A481F1u, 0xAD20ADE3u, 0xFB7A1076u, 0x45FE3C64u,
    0xDF18BE06u, 0x619C9214u, 0x37C62F81u, 0x89420393u, 0x9B7354ABu, 0x25F778B9u,
    0x73ADC52Cu, 0xCD29E93Eu, 0xD3B6084Bu, 0x6D322459u, 0x3B6899CCu, 0x85ECB5DEu,
    0x97DDE2E6u, 0x2959CEF4u, 0x7F037361u, 0xC1875F73u, 0x5B61DD11u, 0xE5E5F103u,
    0xB3BF4C96u, 0x0D3B6084u, 0x1F0A37BCu, 0xA18E1BAEu, 0xF7D4A63Bu, 0x49508A29u,
    0x6575B268u, 0xDBF19E7Au, 0x8DAB23EFu, 0x332F0FFDu, 0x211E58C5u, 0x9F9A74D7u,
    0xC9C0C942u, 0x7744E550u, 0xEDA26732u, 0x53264B20u, 0x057CF6B5u, 0xBBF8DAA7u,
    0xA9C98D9Fu, 0x174DA18Du, 0x41171C18u, 0xFF93300Au, 0xE10CD17Fu, 0x5F88FD6Du,
    0x09D240F8u, 0xB7566CEAu, 0xA5673BD2u, 0x1BE317C0u, 0x4DB9AA55u, 0xF33D8647u,
    0x69DB0425u, 0xD75F2837u, 0x810595A2u, 0x3F81B9B0u, 0x2DB0EE88u, 0x9334C29Au,
    0xC56E7F0Fu, 0x7BEA531Du, 0xF851BDE5u, 0x46D591F7u, 0x108F2C62u, 0xAE0B0070u,
    0xBC3A5748u, 0x02BE7B5Au, 0x54E4C6CFu, 0xEA60EADDu, 0x708668BFu, 0xCE0244ADu,
    0x9858F938u, 0x26DCD52Au, 0x34ED8212u, 0x8A69AE00u, 0xDC331395u, 0x62B73F87u,
    0x7C28DEF2u, 0xC2ACF2E0u, 0x94F64F75u, 0x2A726367u, 0x3843345Fu, 0x86C7184Du,
    0xD09DA5D8u, 0x6E1989CAu, 0xF4FF0BA8u, 0x4A7B27BAu, 0x1C219A2Fu, 0xA2A5B63Du,
    0xB094E105u, 0x0E10CD17u, 0x584A7082u, 0xE6CE5C90u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
