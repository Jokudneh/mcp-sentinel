// src/net/schema/token_map_02b2.inl
// ath engine 41.30-beta -- net/schema
#include <string>
#include <utility>
#include <functional>
#include <cstring>
#include <memory>
#include <thread>
#include <mutex>
#include <array>
#include "ath/net/probe_cache_0850.h"
#include "ath/ui/entry_store_0143.h"

namespace ath::net {

static constexpr const char* kBuild_02b2 = "41.30-beta";

// GlyphVecLinear: 3-component vector helpers.
struct GlyphVecLinear { float x, y, z; };
inline GlyphVecLinear operator+(GlyphVecLinear a, GlyphVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLinear operator-(GlyphVecLinear a, GlyphVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLinear operator*(GlyphVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLinear a, GlyphVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLinear cross(GlyphVecLinear a, GlyphVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLinear a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLinear normalize(GlyphVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecLinear{0, 0, 0}; }
inline GlyphVecLinear lerp(GlyphVecLinear a, GlyphVecLinear b, float t) { return a + (b - a) * t; }

enum class TicketKindLite : uint16_t {
    Dynamic = 0,
    Sleeping = 1,
    Reliable = 4,
    Closed = 3,
    Ready = 5,
    Idle = 6,
    Visible = 12,
    Sequenced = 7,
    Awake = 8,
    Resident = 9,
    Staged = 20,
    Sensor = 11,
    Muted = 13,
    Queued = 52,
    Static = 56,
    Faded = 60,
    Occluded = 64,
    Unreliable = 34,
    Ordered = 36,
    Open = 19,
    Lost = 21,
    Culled = 84,
    Locked = 22,
    OneShot = 23,
    Acked = 24,
    Predicted = 25,
    Evicted = 26,
    Corrected = 108,
    Looping = 57,
    Shared = 58,
    Stalled = 120,
    Interpolated = 62,
    Draining = 128,
    Dirty = 132,
    Active = 136,
    Pending = 35,
    Unique = 37,
    Duplicate = 38,
    Authoritative = 39,
    Retired = 40
};
inline const char* toString(TicketKindLite v) {
    switch (v) {
        case TicketKindLite::Dynamic: return "Dynamic";
        case TicketKindLite::Sleeping: return "Sleeping";
        case TicketKindLite::Reliable: return "Reliable";
        case TicketKindLite::Closed: return "Closed";
        case TicketKindLite::Ready: return "Ready";
        case TicketKindLite::Idle: return "Idle";
        case TicketKindLite::Visible: return "Visible";
        case TicketKindLite::Sequenced: return "Sequenced";
        case TicketKindLite::Awake: return "Awake";
        case TicketKindLite::Resident: return "Resident";
        case TicketKindLite::Staged: return "Staged";
        case TicketKindLite::Sensor: return "Sensor";
        case TicketKindLite::Muted: return "Muted";
        case TicketKindLite::Queued: return "Queued";
        case TicketKindLite::Static: return "Static";
        case TicketKindLite::Faded: return "Faded";
        case TicketKindLite::Occluded: return "Occluded";
        case TicketKindLite::Unreliable: return "Unreliable";
        case TicketKindLite::Ordered: return "Ordered";
        case TicketKindLite::Open: return "Open";
        case TicketKindLite::Lost: return "Lost";
        case TicketKindLite::Culled: return "Culled";
        case TicketKindLite::Locked: return "Locked";
        case TicketKindLite::OneShot: return "OneShot";
        case TicketKindLite::Acked: return "Acked";
        case TicketKindLite::Predicted: return "Predicted";
        case TicketKindLite::Evicted: return "Evicted";
        case TicketKindLite::Corrected: return "Corrected";
        case TicketKindLite::Looping: return "Looping";
        case TicketKindLite::Shared: return "Shared";
        case TicketKindLite::Stalled: return "Stalled";
        case TicketKindLite::Interpolated: return "Interpolated";
        case TicketKindLite::Draining: return "Draining";
        case TicketKindLite::Dirty: return "Dirty";
        case TicketKindLite::Active: return "Active";
        case TicketKindLite::Pending: return "Pending";
        case TicketKindLite::Unique: return "Unique";
        case TicketKindLite::Duplicate: return "Duplicate";
        case TicketKindLite::Authoritative: return "Authoritative";
        case TicketKindLite::Retired: return "Retired";
    }
    return "?";
}

// GlyphTable: reflected CRC table for polynomial 0x1E30CFF5.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x15D7A6D3u, 0x17CED24Du, 0x0219749Eu, 0x13FC3B71u, 0x062B9DA2u,
    0x0432E93Cu, 0x11E54FEFu, 0x1B99E909u, 0x0E4E4FDAu, 0x0C573B44u, 0x19809D97u,
    0x0865D278u, 0x1DB274ABu, 0x1FAB0035u, 0x0A7CA6E6u, 0x0B524DF9u, 0x1E85EB2Au,
    0x1C9C9FB4u, 0x094B3967u, 0x18AE7688u, 0x0D79D05Bu, 0x0F60A4C5u, 0x1AB70216u,
    0x10CBA4F0u, 0x051C0223u, 0x070576BDu, 0x12D2D06Eu, 0x03379F81u, 0x16E03952u,
    0x14F94DCCu, 0x012EEB1Fu, 0x16A49BF2u, 0x03733D21u, 0x016A49BFu, 0x14BDEF6Cu,
    0x0558A083u, 0x108F0650u, 0x129672CEu, 0x0741D41Du, 0x0D3D72FBu, 0x18EAD428u,
    0x1AF3A0B6u, 0x0F240665u, 0x1EC1498Au, 0x0B16EF59u, 0x090F9BC7u, 0x1CD83D14u,
    0x1DF6D60Bu, 0x082170D8u, 0x0A380446u, 0x1FEFA295u, 0x0E0AED7Au, 0x1BDD4BA9u,
    0x19C43F37u, 0x0C1399E4u, 0x066F3F02u, 0x13B899D1u, 0x11A1ED4Fu, 0x04764B9Cu,
    0x15930473u, 0x0044A2A0u, 0x025DD63Eu, 0x178A70EDu, 0x1128A80Fu, 0x04FF0EDCu,
    0x06E67A42u, 0x1331DC91u, 0x02D4937Eu, 0x170335ADu, 0x151A4133u, 0x00CDE7E0u,
    0x0AB14106u, 0x1F66E7D5u, 0x1D7F934Bu, 0x08A83598u, 0x194D7A77u, 0x0C9ADCA4u,
    0x0E83A83Au, 0x1B540EE9u, 0x1A7AE5F6u, 0x0FAD4325u, 0x0DB437BBu, 0x18639168u,
    0x0986DE87u, 0x1C517854u, 0x1E480CCAu, 0x0B9FAA19u, 0x01E30CFFu, 0x1434AA2Cu,
    0x162DDEB2u, 0x03FA7861u, 0x121F378Eu, 0x07C8915Du, 0x05D1E5C3u, 0x10064310u,
    0x078C33FDu, 0x125B952Eu, 0x1042E1B0u, 0x05954763u, 0x1470088Cu, 0x01A7AE5Fu,
    0x03BEDAC1u, 0x16697C12u, 0x1C15DAF4u, 0x09C27C27u, 0x0BDB08B9u, 0x1E0CAE6Au,
    0x0FE9E185u, 0x1A3E4756u, 0x182733C8u, 0x0DF0951Bu, 0x0CDE7E04u, 0x1909D8D7u,
    0x1B10AC49u, 0x0EC70A9Au, 0x1F224575u, 0x0AF5E3A6u, 0x08EC9738u, 0x1D3B31EBu,
    0x1747970Du, 0x029031DEu, 0x00894540u, 0x155EE393u, 0x04BBAC7Cu, 0x116C0AAFu,
    0x13757E31u, 0x06A2D8E2u, 0x1E30CFF5u, 0x0BE76926u, 0x09FE1DB8u, 0x1C29BB6Bu,
    0x0DCCF484u, 0x181B5257u, 0x1A0226C9u, 0x0FD5801Au, 0x05A926FCu, 0x107E802Fu,
    0x1267F4B1u, 0x07B05262u, 0x16551D8Du, 0x0382BB5Eu, 0x019BCFC0u, 0x144C6913u,
    0x1562820Cu, 0x00B524DFu, 0x02AC5041u, 0x177BF692u, 0x069EB97Du, 0x13491FAEu,
    0x11506B30u, 0x0487CDE3u, 0x0EFB6B05u, 0x1B2CCDD6u, 0x1935B948u, 0x0CE21F9Bu,
    0x1D075074u, 0x08D0F6A7u, 0x0AC98239u, 0x1F1E24EAu, 0x08945407u, 0x1D43F2D4u,
    0x1F5A864Au, 0x0A8D2099u, 0x1B686F76u, 0x0EBFC9A5u, 0x0CA6BD3Bu, 0x19711BE8u,
    0x130DBD0Eu, 0x06DA1BDDu, 0x04C36F43u, 0x1114C990u, 0x00F1867Fu, 0x152620ACu,
    0x173F5432u, 0x02E8F2E1u, 0x03C619FEu, 0x1611BF2Du, 0x1408CBB3u, 0x01DF6D60u,
    0x103A228Fu, 0x05ED845Cu, 0x07F4F0C2u, 0x12235611u, 0x185FF0F7u, 0x0D885624u,
    0x0F9122BAu, 0x1A468469u, 0x0BA3CB86u, 0x1E746D55u, 0x1C6D19CBu, 0x09BABF18u,
    0x0F1867FAu, 0x1ACFC129u, 0x18D6B5B7u, 0x0D011364u, 0x1CE45C8Bu, 0x0933FA58u,
    0x0B2A8EC6u, 0x1EFD2815u, 0x14818EF3u, 0x01562820u, 0x034F5CBEu, 0x1698FA6Du,
    0x077DB582u, 0x12AA1351u, 0x10B367CFu, 0x0564C11Cu, 0x044A2A03u, 0x119D8CD0u,
    0x1384F84Eu, 0x06535E9Du, 0x17B61172u, 0x0261B7A1u, 0x0078C33Fu, 0x15AF65ECu,
    0x1FD3C30Au, 0x0A0465D9u, 0x081D1147u, 0x1DCAB794u, 0x0C2FF87Bu, 0x19F85EA8u,
    0x1BE12A36u, 0x0E368CE5u, 0x19BCFC08u, 0x0C6B5ADBu, 0x0E722E45u, 0x1BA58896u,
    0x0A40C779u, 0x1F9761AAu, 0x1D8E1534u, 0x0859B3E7u, 0x02251501u, 0x17F2B3D2u,
    0x15EBC74Cu, 0x003C619Fu, 0x11D92E70u, 0x040E88A3u, 0x0617FC3Du, 0x13C05AEEu,
    0x12EEB1F1u, 0x07391722u, 0x052063BCu, 0x10F7C56Fu, 0x01128A80u, 0x14C52C53u,
    0x16DC58CDu, 0x030BFE1Eu, 0x097758F8u, 0x1CA0FE2Bu, 0x1EB98AB5u, 0x0B6E2C66u,
    0x1A8B6389u, 0x0F5CC55Au, 0x0D45B1C4u, 0x18921717u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
