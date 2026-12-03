// src/net/schema/packet_store_01dd.cpp
// ath engine 41.30-beta -- net/schema
#include <condition_variable>
#include <utility>
#include <memory>
#include <string>
#include <algorithm>
#include <new>
#include <vector>
#include <cmath>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_01dd = "41.30-beta";

enum class ContactKind : uint16_t {
    Active = 0,
    Open = 1,
    Evicted = 2,
    Ordered = 12,
    Occluded = 4,
    Faded = 20,
    Static = 13,
    Clean = 14,
    Kinematic = 8,
    Closed = 36,
    Lost = 10,
    Acked = 11,
    Corrected = 48,
    Pending = 52,
    Staged = 15,
    Queued = 16,
    Unreliable = 64,
    Duplicate = 68,
    Resident = 18,
    Dirty = 19,
    Visible = 80,
    Reliable = 84,
    None = 22,
    Sequenced = 23,
    Muted = 24,
    Trigger = 50,
    Culled = 26,
    Shared = 54,
    Looping = 112,
    Draining = 29,
    Dynamic = 30,
    Authoritative = 31,
    Ducked = 65,
    Sleeping = 132,
    OneShot = 34,
    Idle = 140,
    Interpolated = 37,
    Ready = 74,
    Stalled = 38,
    Unique = 156
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::Active: return "Active";
        case ContactKind::Open: return "Open";
        case ContactKind::Evicted: return "Evicted";
        case ContactKind::Ordered: return "Ordered";
        case ContactKind::Occluded: return "Occluded";
        case ContactKind::Faded: return "Faded";
        case ContactKind::Static: return "Static";
        case ContactKind::Clean: return "Clean";
        case ContactKind::Kinematic: return "Kinematic";
        case ContactKind::Closed: return "Closed";
        case ContactKind::Lost: return "Lost";
        case ContactKind::Acked: return "Acked";
        case ContactKind::Corrected: return "Corrected";
        case ContactKind::Pending: return "Pending";
        case ContactKind::Staged: return "Staged";
        case ContactKind::Queued: return "Queued";
        case ContactKind::Unreliable: return "Unreliable";
        case ContactKind::Duplicate: return "Duplicate";
        case ContactKind::Resident: return "Resident";
        case ContactKind::Dirty: return "Dirty";
        case ContactKind::Visible: return "Visible";
        case ContactKind::Reliable: return "Reliable";
        case ContactKind::None: return "None";
        case ContactKind::Sequenced: return "Sequenced";
        case ContactKind::Muted: return "Muted";
        case ContactKind::Trigger: return "Trigger";
        case ContactKind::Culled: return "Culled";
        case ContactKind::Shared: return "Shared";
        case ContactKind::Looping: return "Looping";
        case ContactKind::Draining: return "Draining";
        case ContactKind::Dynamic: return "Dynamic";
        case ContactKind::Authoritative: return "Authoritative";
        case ContactKind::Ducked: return "Ducked";
        case ContactKind::Sleeping: return "Sleeping";
        case ContactKind::OneShot: return "OneShot";
        case ContactKind::Idle: return "Idle";
        case ContactKind::Interpolated: return "Interpolated";
        case ContactKind::Ready: return "Ready";
        case ContactKind::Stalled: return "Stalled";
        case ContactKind::Unique: return "Unique";
    }
    return "?";
}

// AnchorTable: reflected CRC table for polynomial 0x1E947B3F.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x1ED30225u, 0x008EF235u, 0x1E5DF010u, 0x011DE46Au, 0x1FCEE64Fu,
    0x0193165Fu, 0x1F40147Au, 0x023BC8D4u, 0x1CE8CAF1u, 0x02B53AE1u, 0x1C6638C4u,
    0x03262CBEu, 0x1DF52E9Bu, 0x03A8DE8Bu, 0x1D7BDCAEu, 0x047791A8u, 0x1AA4938Du,
    0x04F9639Du, 0x1A2A61B8u, 0x056A75C2u, 0x1BB977E7u, 0x05E487F7u, 0x1B3785D2u,
    0x064C597Cu, 0x189F5B59u, 0x06C2AB49u, 0x1811A96Cu, 0x0751BD16u, 0x1982BF33u,
    0x07DF4F23u, 0x190C4D06u, 0x08EF2350u, 0x163C2175u, 0x0861D165u, 0x16B2D340u,
    0x09F2C73Au, 0x1721C51Fu, 0x097C350Fu, 0x17AF372Au, 0x0AD4EB84u, 0x1407E9A1u,
    0x0A5A19B1u, 0x14891B94u, 0x0BC90FEEu, 0x151A0DCBu, 0x0B47FDDBu, 0x1594FFFEu,
    0x0C98B2F8u, 0x124BB0DDu, 0x0C1640CDu, 0x12C542E8u, 0x0D855692u, 0x135654B7u,
    0x0D0BA4A7u, 0x13D8A682u, 0x0EA37A2Cu, 0x10707809u, 0x0E2D8819u, 0x10FE8A3Cu,
    0x0FBE9E46u, 0x116D9C63u, 0x0F306C73u, 0x11E36E56u, 0x11DE46A0u, 0x0F0D4485u,
    0x1150B495u, 0x0F83B6B0u, 0x10C3A2CAu, 0x0E10A0EFu, 0x104D50FFu, 0x0E9E52DAu,
    0x13E58E74u, 0x0D368C51u, 0x136B7C41u, 0x0DB87E64u, 0x12F86A1Eu, 0x0C2B683Bu,
    0x1276982Bu, 0x0CA59A0Eu, 0x15A9D708u, 0x0B7AD52Du, 0x1527253Du, 0x0BF42718u,
    0x14B43362u, 0x0A673147u, 0x143AC157u, 0x0AE9C372u, 0x17921FDCu, 0x09411DF9u,
    0x171CEDE9u, 0x09CFEFCCu, 0x168FFBB6u, 0x085CF993u, 0x16010983u, 0x08D20BA6u,
    0x193165F0u, 0x07E267D5u, 0x19BF97C5u, 0x076C95E0u, 0x182C819Au, 0x06FF83BFu,
    0x18A273AFu, 0x0671718Au, 0x1B0AAD24u, 0x05D9AF01u, 0x1B845F11u, 0x05575D34u,
    0x1A17494Eu, 0x04C44B6Bu, 0x1A99BB7Bu, 0x044AB95Eu, 0x1D46F458u, 0x0395F67Du,
    0x1DC8066Du, 0x031B0448u, 0x1C5B1032u, 0x02881217u, 0x1CD5E207u, 0x0206E022u,
    0x1F7D3C8Cu, 0x01AE3EA9u, 0x1FF3CEB9u, 0x0120CC9Cu, 0x1E60D8E6u, 0x00B3DAC3u,
    0x1EEE2AD3u, 0x003D28F6u, 0x1E947B3Fu, 0x0047791Au, 0x1E1A890Au, 0x00C98B2Fu,
    0x1F899F55u, 0x015A9D70u, 0x1F076D60u, 0x01D46F45u, 0x1CAFB3EBu, 0x027CB1CEu,
    0x1C2141DEu, 0x02F243FBu, 0x1DB25781u, 0x036155A4u, 0x1D3CA5B4u, 0x03EFA791u,
    0x1AE3EA97u, 0x0430E8B2u, 0x1A6D18A2u, 0x04BE1A87u, 0x1BFE0EFDu, 0x052D0CD8u,
    0x1B70FCC8u, 0x05A3FEEDu, 0x18D82243u, 0x060B2066u, 0x1856D076u, 0x0685D253u,
    0x19C5C629u, 0x0716C40Cu, 0x194B341Cu, 0x07983639u, 0x167B586Fu, 0x08A85A4Au,
    0x16F5AA5Au, 0x0826A87Fu, 0x1766BC05u, 0x09B5BE20u, 0x17E84E30u, 0x093B4C15u,
    0x144090BBu, 0x0A93929Eu, 0x14CE628Eu, 0x0A1D60ABu, 0x155D74D1u, 0x0B8E76F4u,
    0x15D386E4u, 0x0B0084C1u, 0x120CC9C7u, 0x0CDFCBE2u, 0x12823BF2u, 0x0C5139D7u,
    0x13112DADu, 0x0DC22F88u, 0x139FDF98u, 0x0D4CDDBDu, 0x10370113u, 0x0EE40336u,
    0x10B9F326u, 0x0E6AF103u, 0x112AE579u, 0x0FF9E75Cu, 0x11A4174Cu, 0x0F771569u,
    0x0F4A3D9Fu, 0x11993FBAu, 0x0FC4CFAAu, 0x1117CD8Fu, 0x0E57D9F5u, 0x1084DBD0u,
    0x0ED92BC0u, 0x100A29E5u, 0x0D71F54Bu, 0x13A2F76Eu, 0x0DFF077Eu, 0x132C055Bu,
    0x0C6C1121u, 0x12BF1304u, 0x0CE2E314u, 0x1231E131u, 0x0B3DAC37u, 0x15EEAE12u,
    0x0BB35E02u, 0x15605C27u, 0x0A20485Du, 0x14F34A78u, 0x0AAEBA68u, 0x147DB84Du,
    0x090664E3u, 0x17D566C6u, 0x098896D6u, 0x175B94F3u, 0x081B8089u, 0x16C882ACu,
    0x089572BCu, 0x16467099u, 0x07A51ECFu, 0x19761CEAu, 0x072BECFAu, 0x19F8EEDFu,
    0x06B8FAA5u, 0x186BF880u, 0x06360890u, 0x18E50AB5u, 0x059ED61Bu, 0x1B4DD43Eu,
    0x0510242Eu, 0x1BC3260Bu, 0x04833271u, 0x1A503054u, 0x040DC044u, 0x1ADEC261u,
    0x03D28F67u, 0x1D018D42u, 0x035C7D52u, 0x1D8F7F77u, 0x02CF6B0Du, 0x1C1C6928u,
    0x02419938u, 0x1C929B1Du, 0x01E947B3u, 0x1F3A4596u, 0x0167B586u, 0x1FB4B7A3u,
    0x00F4A3D9u, 0x1E27A1FCu, 0x007A51ECu, 0x1EA953C9u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EntryModeShared : uint16_t {
    Ducked = 0,
    Muted = 1,
    Draining = 4,
    Resident = 3,
    Clean = 5,
    Sleeping = 6,
    Visible = 7,
    Pending = 8,
    Static = 32,
    Authoritative = 18,
    Ready = 10,
    Sequenced = 44,
    Occluded = 48,
    Dynamic = 52,
    Closed = 28,
    Looping = 60,
    Trigger = 16,
    Unreliable = 17,
    Interpolated = 19,
    Predicted = 20,
    Faded = 40,
    Active = 84,
    Stalled = 45,
    Evicted = 23,
    Sensor = 24,
    Reliable = 25,
    Retired = 104,
    Locked = 27,
    Shared = 56,
    Lost = 29,
    Open = 30,
    Unique = 31,
    Queued = 33,
    Awake = 66,
    Idle = 34,
    OneShot = 70,
    Dirty = 144
};
inline const char* toString(EntryModeShared v) {
    switch (v) {
        case EntryModeShared::Ducked: return "Ducked";
        case EntryModeShared::Muted: return "Muted";
        case EntryModeShared::Draining: return "Draining";
        case EntryModeShared::Resident: return "Resident";
        case EntryModeShared::Clean: return "Clean";
        case EntryModeShared::Sleeping: return "Sleeping";
        case EntryModeShared::Visible: return "Visible";
        case EntryModeShared::Pending: return "Pending";
        case EntryModeShared::Static: return "Static";
        case EntryModeShared::Authoritative: return "Authoritative";
        case EntryModeShared::Ready: return "Ready";
        case EntryModeShared::Sequenced: return "Sequenced";
        case EntryModeShared::Occluded: return "Occluded";
        case EntryModeShared::Dynamic: return "Dynamic";
        case EntryModeShared::Closed: return "Closed";
        case EntryModeShared::Looping: return "Looping";
        case EntryModeShared::Trigger: return "Trigger";
        case EntryModeShared::Unreliable: return "Unreliable";
        case EntryModeShared::Interpolated: return "Interpolated";
        case EntryModeShared::Predicted: return "Predicted";
        case EntryModeShared::Faded: return "Faded";
        case EntryModeShared::Active: return "Active";
        case EntryModeShared::Stalled: return "Stalled";
        case EntryModeShared::Evicted: return "Evicted";
        case EntryModeShared::Sensor: return "Sensor";
        case EntryModeShared::Reliable: return "Reliable";
        case EntryModeShared::Retired: return "Retired";
        case EntryModeShared::Locked: return "Locked";
        case EntryModeShared::Shared: return "Shared";
        case EntryModeShared::Lost: return "Lost";
        case EntryModeShared::Open: return "Open";
        case EntryModeShared::Unique: return "Unique";
        case EntryModeShared::Queued: return "Queued";
        case EntryModeShared::Awake: return "Awake";
        case EntryModeShared::Idle: return "Idle";
        case EntryModeShared::OneShot: return "OneShot";
        case EntryModeShared::Dirty: return "Dirty";
    }
    return "?";
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenTableSparse: reflected CRC table for polynomial 0x35333E73.
static const uint32_t kTokenTableSparse[256] = {
    0x00000000u, 0x3D340F43u, 0x100E6261u, 0x2D3A6D22u, 0x201CC4C2u, 0x1D28CB81u,
    0x3012A6A3u, 0x0D26A9E0u, 0x2A5FF563u, 0x176BFA20u, 0x3A519702u, 0x07659841u,
    0x0A4331A1u, 0x37773EE2u, 0x1A4D53C0u, 0x27795C83u, 0x3ED99621u, 0x03ED9962u,
    0x2ED7F440u, 0x13E3FB03u, 0x1EC552E3u, 0x23F15DA0u, 0x0ECB3082u, 0x33FF3FC1u,
    0x14866342u, 0x29B26C01u, 0x04880123u, 0x39BC0E60u, 0x349AA780u, 0x09AEA8C3u,
    0x2494C5E1u, 0x19A0CAA2u, 0x17D550A5u, 0x2AE15FE6u, 0x07DB32C4u, 0x3AEF3D87u,
    0x37C99467u, 0x0AFD9B24u, 0x27C7F606u, 0x1AF3F945u, 0x3D8AA5C6u, 0x00BEAA85u,
    0x2D84C7A7u, 0x10B0C8E4u, 0x1D966104u, 0x20A26E47u, 0x0D980365u, 0x30AC0C26u,
    0x290CC684u, 0x1438C9C7u, 0x3902A4E5u, 0x0436ABA6u, 0x09100246u, 0x34240D05u,
    0x191E6027u, 0x242A6F64u, 0x035333E7u, 0x3E673CA4u, 0x135D5186u, 0x2E695EC5u,
    0x234FF725u, 0x1E7BF866u, 0x33419544u, 0x0E759A07u, 0x2FAAA14Au, 0x129EAE09u,
    0x3FA4C32Bu, 0x0290CC68u, 0x0FB66588u, 0x32826ACBu, 0x1FB807E9u, 0x228C08AAu,
    0x05F55429u, 0x38C15B6Au, 0x15FB3648u, 0x28CF390Bu, 0x25E990EBu, 0x18DD9FA8u,
    0x35E7F28Au, 0x08D3FDC9u, 0x1173376Bu, 0x2C473828u, 0x017D550Au, 0x3C495A49u,
    0x316FF3A9u, 0x0C5BFCEAu, 0x216191C8u, 0x1C559E8Bu, 0x3B2CC208u, 0x0618CD4Bu,
    0x2B22A069u, 0x1616AF2Au, 0x1B3006CAu, 0x26040989u, 0x0B3E64ABu, 0x360A6BE8u,
    0x387FF1EFu, 0x054BFEACu, 0x2871938Eu, 0x15459CCDu, 0x1863352Du, 0x25573A6Eu,
    0x086D574Cu, 0x3559580Fu, 0x1220048Cu, 0x2F140BCFu, 0x022E66EDu, 0x3F1A69AEu,
    0x323CC04Eu, 0x0F08CF0Du, 0x2232A22Fu, 0x1F06AD6Cu, 0x06A667CEu, 0x3B92688Du,
    0x16A805AFu, 0x2B9C0AECu, 0x26BAA30Cu, 0x1B8EAC4Fu, 0x36B4C16Du, 0x0B80CE2Eu,
    0x2CF992ADu, 0x11CD9DEEu, 0x3CF7F0CCu, 0x01C3FF8Fu, 0x0CE5566Fu, 0x31D1592Cu,
    0x1CEB340Eu, 0x21DF3B4Du, 0x35333E73u, 0x08073130u, 0x253D5C12u, 0x18095351u,
    0x152FFAB1u, 0x281BF5F2u, 0x052198D0u, 0x38159793u, 0x1F6CCB10u, 0x2258C453u,
    0x0F62A971u, 0x3256A632u, 0x3F700FD2u, 0x02440091u, 0x2F7E6DB3u, 0x124A62F0u,
    0x0BEAA852u, 0x36DEA711u, 0x1BE4CA33u, 0x26D0C570u, 0x2BF66C90u, 0x16C263D3u,
    0x3BF80EF1u, 0x06CC01B2u, 0x21B55D31u, 0x1C815272u, 0x31BB3F50u, 0x0C8F3013u,
    0x01A999F3u, 0x3C9D96B0u, 0x11A7FB92u, 0x2C93F4D1u, 0x22E66ED6u, 0x1FD26195u,
    0x32E80CB7u, 0x0FDC03F4u, 0x02FAAA14u, 0x3FCEA557u, 0x12F4C875u, 0x2FC0C736u,
    0x08B99BB5u, 0x358D94F6u, 0x18B7F9D4u, 0x2583F697u, 0x28A55F77u, 0x15915034u,
    0x38AB3D16u, 0x059F3255u, 0x1C3FF8F7u, 0x210BF7B4u, 0x0C319A96u, 0x310595D5u,
    0x3C233C35u, 0x01173376u, 0x2C2D5E54u, 0x11195117u, 0x36600D94u, 0x0B5402D7u,
    0x266E6FF5u, 0x1B5A60B6u, 0x167CC956u, 0x2B48C615u, 0x0672AB37u, 0x3B46A474u,
    0x1A999F39u, 0x27AD907Au, 0x0A97FD58u, 0x37A3F21Bu, 0x3A855BFBu, 0x07B154B8u,
    0x2A8B399Au, 0x17BF36D9u, 0x30C66A5Au, 0x0DF26519u, 0x20C8083Bu, 0x1DFC0778u,
    0x10DAAE98u, 0x2DEEA1DBu, 0x00D4CCF9u, 0x3DE0C3BAu, 0x24400918u, 0x1974065Bu,
    0x344E6B79u, 0x097A643Au, 0x045CCDDAu, 0x3968C299u, 0x1452AFBBu, 0x2966A0F8u,
    0x0E1FFC7Bu, 0x332BF338u, 0x1E119E1Au, 0x23259159u, 0x2E0338B9u, 0x133737FAu,
    0x3E0D5AD8u, 0x0339559Bu, 0x0D4CCF9Cu, 0x3078C0DFu, 0x1D42ADFDu, 0x2076A2BEu,
    0x2D500B5Eu, 0x1064041Du, 0x3D5E693Fu, 0x006A667Cu, 0x27133AFFu, 0x1A2735BCu,
    0x371D589Eu, 0x0A2957DDu, 0x070FFE3Du, 0x3A3BF17Eu, 0x17019C5Cu, 0x2A35931Fu,
    0x339559BDu, 0x0EA156FEu, 0x239B3BDCu, 0x1EAF349Fu, 0x13899D7Fu, 0x2EBD923Cu,
    0x0387FF1Eu, 0x3EB3F05Du, 0x19CAACDEu, 0x24FEA39Du, 0x09C4CEBFu, 0x34F0C1FCu,
    0x39D6681Cu, 0x04E2675Fu, 0x29D80A7Du, 0x14EC053Eu,
};
inline uint32_t crcTokenTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaSinkMt: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkMt {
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

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x4C9D4324u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6AD97F6Fu; k = (k << 15) | (k >> 17); k *= 0x14DCE70Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA89A98C0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6AD97F6Fu; t = (t << 15) | (t >> 17); t *= 0x14DCE70Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerKind : uint16_t {
    Queued = 0,
    Interpolated = 1,
    Lost = 8,
    Authoritative = 3,
    Kinematic = 9,
    Ordered = 10,
    Looping = 6,
    Shared = 7,
    Reliable = 11,
    None = 18,
    Predicted = 40,
    Visible = 12,
    Late = 48,
    Occluded = 52,
    Idle = 28,
    Resident = 60
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Queued: return "Queued";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Looping: return "Looping";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::None: return "None";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Late: return "Late";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Resident: return "Resident";
    }
    return "?";
}

enum class VoiceModeFast : uint16_t {
    Unique = 0,
    None = 4,
    Reliable = 2,
    Looping = 12,
    Ordered = 8,
    Late = 5,
    Acked = 13,
    Interpolated = 14,
    Active = 32,
    Open = 18,
    Retired = 20,
    Occluded = 11,
    Corrected = 48,
    Lost = 15,
    Predicted = 16,
    Evicted = 17,
    Staged = 64,
    Dynamic = 34,
    Dirty = 36,
    Awake = 76,
    Shared = 21,
    Sleeping = 84,
    Static = 22,
    Pending = 46,
    Unreliable = 96,
    Resolved = 25,
    Queued = 26,
    Sequenced = 27,
    Locked = 112,
    Culled = 29,
    Ready = 30,
    Draining = 31,
    Ducked = 33,
    Faded = 35,
    Clean = 37,
    Closed = 140,
    Idle = 144,
    Authoritative = 38,
    Trigger = 39
};
inline const char* toString(VoiceModeFast v) {
    switch (v) {
        case VoiceModeFast::Unique: return "Unique";
        case VoiceModeFast::None: return "None";
        case VoiceModeFast::Reliable: return "Reliable";
        case VoiceModeFast::Looping: return "Looping";
        case VoiceModeFast::Ordered: return "Ordered";
        case VoiceModeFast::Late: return "Late";
        case VoiceModeFast::Acked: return "Acked";
        case VoiceModeFast::Interpolated: return "Interpolated";
        case VoiceModeFast::Active: return "Active";
        case VoiceModeFast::Open: return "Open";
        case VoiceModeFast::Retired: return "Retired";
        case VoiceModeFast::Occluded: return "Occluded";
        case VoiceModeFast::Corrected: return "Corrected";
        case VoiceModeFast::Lost: return "Lost";
        case VoiceModeFast::Predicted: return "Predicted";
        case VoiceModeFast::Evicted: return "Evicted";
        case VoiceModeFast::Staged: return "Staged";
        case VoiceModeFast::Dynamic: return "Dynamic";
        case VoiceModeFast::Dirty: return "Dirty";
        case VoiceModeFast::Awake: return "Awake";
        case VoiceModeFast::Shared: return "Shared";
        case VoiceModeFast::Sleeping: return "Sleeping";
        case VoiceModeFast::Static: return "Static";
        case VoiceModeFast::Pending: return "Pending";
        case VoiceModeFast::Unreliable: return "Unreliable";
        case VoiceModeFast::Resolved: return "Resolved";
        case VoiceModeFast::Queued: return "Queued";
        case VoiceModeFast::Sequenced: return "Sequenced";
        case VoiceModeFast::Locked: return "Locked";
        case VoiceModeFast::Culled: return "Culled";
        case VoiceModeFast::Ready: return "Ready";
        case VoiceModeFast::Draining: return "Draining";
        case VoiceModeFast::Ducked: return "Ducked";
        case VoiceModeFast::Faded: return "Faded";
        case VoiceModeFast::Clean: return "Clean";
        case VoiceModeFast::Closed: return "Closed";
        case VoiceModeFast::Idle: return "Idle";
        case VoiceModeFast::Authoritative: return "Authoritative";
        case VoiceModeFast::Trigger: return "Trigger";
    }
    return "?";
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

class ChunkWriterMt {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class EpochReader {
public:
    EpochReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct CursorMsg {
    float pitch{};
    uint8_t lod{};
    float yaw{};
    uint32_t flags{};
    uint8_t anim{};
    int32_t state{};
    float posX{};
    uint32_t seq{};
};
inline void write(ChunkWriterMt& w, const CursorMsg& s) {
    w.writeVarint(0x1CB6);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
}
inline bool read(EpochReader& r, CursorMsg& s) {
    if (r.readVarint() != 0x1CB6u) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 14);
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<int32_t>(r.readBits(8));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.seq = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class FrameWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class SpanReaderLite {
public:
    SpanReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct HandleStateStable {
    uint64_t ping{};
    float velZ{};
    float posY{};
    uint64_t tick{};
    float yaw{};
};
inline void write(FrameWriter& w, const HandleStateStable& s) {
    w.writeVarint(0x44CE);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
}
inline bool read(SpanReaderLite& r, HandleStateStable& s) {
    if (r.readVarint() != 0x44CEu) return false;
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// EntryTable: reflected CRC table for polynomial 0xC906FABB.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x58E4BA47u, 0xB1C9748Eu, 0xE92DCEC9u, 0xF19F1C6Bu, 0xA97BA62Cu,
    0x405668E5u, 0x18B2D2A2u, 0x7133CDA1u, 0x29D777E6u, 0xC0FAB92Fu, 0x981E0368u,
    0x80ACD1CAu, 0xD8486B8Du, 0x3165A544u, 0x69811F03u, 0xE2679B42u, 0xBA832105u,
    0x53AEEFCCu, 0x0B4A558Bu, 0x13F88729u, 0x4B1C3D6Eu, 0xA231F3A7u, 0xFAD549E0u,
    0x935456E3u, 0xCBB0ECA4u, 0x229D226Du, 0x7A79982Au, 0x62CB4A88u, 0x3A2FF0CFu,
    0xD3023E06u, 0x8BE68441u, 0x56C2C3F3u, 0x0E2679B4u, 0xE70BB77Du, 0xBFEF0D3Au,
    0xA75DDF98u, 0xFFB965DFu, 0x1694AB16u, 0x4E701151u, 0x27F10E52u, 0x7F15B415u,
    0x96387ADCu, 0xCEDCC09Bu, 0xD66E1239u, 0x8E8AA87Eu, 0x67A766B7u, 0x3F43DCF0u,
    0xB4A558B1u, 0xEC41E2F6u, 0x056C2C3Fu, 0x5D889678u, 0x453A44DAu, 0x1DDEFE9Du,
    0xF4F33054u, 0xAC178A13u, 0xC5969510u, 0x9D722F57u, 0x745FE19Eu, 0x2CBB5BD9u,
    0x3409897Bu, 0x6CED333Cu, 0x85C0FDF5u, 0xDD2447B2u, 0xAD8587E6u, 0xF5613DA1u,
    0x1C4CF368u, 0x44A8492Fu, 0x5C1A9B8Du, 0x04FE21CAu, 0xEDD3EF03u, 0xB5375544u,
    0xDCB64A47u, 0x8452F000u, 0x6D7F3EC9u, 0x359B848Eu, 0x2D29562Cu, 0x75CDEC6Bu,
    0x9CE022A2u, 0xC40498E5u, 0x4FE21CA4u, 0x1706A6E3u, 0xFE2B682Au, 0xA6CFD26Du,
    0xBE7D00CFu, 0xE699BA88u, 0x0FB47441u, 0x5750CE06u, 0x3ED1D105u, 0x66356B42u,
    0x8F18A58Bu, 0xD7FC1FCCu, 0xCF4ECD6Eu, 0x97AA7729u, 0x7E87B9E0u, 0x266303A7u,
    0xFB474415u, 0xA3A3FE52u, 0x4A8E309Bu, 0x126A8ADCu, 0x0AD8587Eu, 0x523CE239u,
    0xBB112CF0u, 0xE3F596B7u, 0x8A7489B4u, 0xD29033F3u, 0x3BBDFD3Au, 0x6359477Du,
    0x7BEB95DFu, 0x230F2F98u, 0xCA22E151u, 0x92C65B16u, 0x1920DF57u, 0x41C46510u,
    0xA8E9ABD9u, 0xF00D119Eu, 0xE8BFC33Cu, 0xB05B797Bu, 0x5976B7B2u, 0x01920DF5u,
    0x681312F6u, 0x30F7A8B1u, 0xD9DA6678u, 0x813EDC3Fu, 0x998C0E9Du, 0xC168B4DAu,
    0x28457A13u, 0x70A1C054u, 0xC906FABBu, 0x91E240FCu, 0x78CF8E35u, 0x202B3472u,
    0x3899E6D0u, 0x607D5C97u, 0x8950925Eu, 0xD1B42819u, 0xB835371Au, 0xE0D18D5Du,
    0x09FC4394u, 0x5118F9D3u, 0x49AA2B71u, 0x114E9136u, 0xF8635FFFu, 0xA087E5B8u,
    0x2B6161F9u, 0x7385DBBEu, 0x9AA81577u, 0xC24CAF30u, 0xDAFE7D92u, 0x821AC7D5u,
    0x6B37091Cu, 0x33D3B35Bu, 0x5A52AC58u, 0x02B6161Fu, 0xEB9BD8D6u, 0xB37F6291u,
    0xABCDB033u, 0xF3290A74u, 0x1A04C4BDu, 0x42E07EFAu, 0x9FC43948u, 0xC720830Fu,
    0x2E0D4DC6u, 0x76E9F781u, 0x6E5B2523u, 0x36BF9F64u, 0xDF9251ADu, 0x8776EBEAu,
    0xEEF7F4E9u, 0xB6134EAEu, 0x5F3E8067u, 0x07DA3A20u, 0x1F68E882u, 0x478C52C5u,
    0xAEA19C0Cu, 0xF645264Bu, 0x7DA3A20Au, 0x2547184Du, 0xCC6AD684u, 0x948E6CC3u,
    0x8C3CBE61u, 0xD4D80426u, 0x3DF5CAEFu, 0x651170A8u, 0x0C906FABu, 0x5474D5ECu,
    0xBD591B25u, 0xE5BDA162u, 0xFD0F73C0u, 0xA5EBC987u, 0x4CC6074Eu, 0x1422BD09u,
    0x64837D5Du, 0x3C67C71Au, 0xD54A09D3u, 0x8DAEB394u, 0x951C6136u, 0xCDF8DB71u,
    0x24D515B8u, 0x7C31AFFFu, 0x15B0B0FCu, 0x4D540ABBu, 0xA479C472u, 0xFC9D7E35u,
    0xE42FAC97u, 0xBCCB16D0u, 0x55E6D819u, 0x0D02625Eu, 0x86E4E61Fu, 0xDE005C58u,
    0x372D9291u, 0x6FC928D6u, 0x777BFA74u, 0x2F9F4033u, 0xC6B28EFAu, 0x9E5634BDu,
    0xF7D72BBEu, 0xAF3391F9u, 0x461E5F30u, 0x1EFAE577u, 0x064837D5u, 0x5EAC8D92u,
    0xB781435Bu, 0xEF65F91Cu, 0x3241BEAEu, 0x6AA504E9u, 0x8388CA20u, 0xDB6C7067u,
    0xC3DEA2C5u, 0x9B3A1882u, 0x7217D64Bu, 0x2AF36C0Cu, 0x4372730Fu, 0x1B96C948u,
    0xF2BB0781u, 0xAA5FBDC6u, 0xB2ED6F64u, 0xEA09D523u, 0x03241BEAu, 0x5BC0A1ADu,
    0xD02625ECu, 0x88C29FABu, 0x61EF5162u, 0x390BEB25u, 0x21B93987u, 0x795D83C0u,
    0x90704D09u, 0xC894F74Eu, 0xA115E84Du, 0xF9F1520Au, 0x10DC9CC3u, 0x48382684u,
    0x508AF426u, 0x086E4E61u, 0xE14380A8u, 0xB9A73AEFu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceTable: reflected CRC table for polynomial 0x070DE7BD.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x01E93A83u, 0x03D27506u, 0x023B4F85u, 0x07A4EA0Cu, 0x064DD08Fu,
    0x04769F0Au, 0x059FA589u, 0x01521B63u, 0x00BB21E0u, 0x02806E65u, 0x036954E6u,
    0x06F6F16Fu, 0x071FCBECu, 0x05248469u, 0x04CDBEEAu, 0x02A436C6u, 0x034D0C45u,
    0x017643C0u, 0x009F7943u, 0x0500DCCAu, 0x04E9E649u, 0x06D2A9CCu, 0x073B934Fu,
    0x03F62DA5u, 0x021F1726u, 0x002458A3u, 0x01CD6220u, 0x0452C7A9u, 0x05BBFD2Au,
    0x0780B2AFu, 0x0669882Cu, 0x05486D8Cu, 0x04A1570Fu, 0x069A188Au, 0x07732209u,
    0x02EC8780u, 0x0305BD03u, 0x013EF286u, 0x00D7C805u, 0x041A76EFu, 0x05F34C6Cu,
    0x07C803E9u, 0x0621396Au, 0x03BE9CE3u, 0x0257A660u, 0x006CE9E5u, 0x0185D366u,
    0x07EC5B4Au, 0x060561C9u, 0x043E2E4Cu, 0x05D714CFu, 0x0048B146u, 0x01A18BC5u,
    0x039AC440u, 0x0273FEC3u, 0x06BE4029u, 0x07577AAAu, 0x056C352Fu, 0x04850FACu,
    0x011AAA25u, 0x00F390A6u, 0x02C8DF23u, 0x0321E5A0u, 0x048B1463u, 0x05622EE0u,
    0x07596165u, 0x06B05BE6u, 0x032FFE6Fu, 0x02C6C4ECu, 0x00FD8B69u, 0x0114B1EAu,
    0x05D90F00u, 0x04303583u, 0x060B7A06u, 0x07E24085u, 0x027DE50Cu, 0x0394DF8Fu,
    0x01AF900Au, 0x0046AA89u, 0x062F22A5u, 0x07C61826u, 0x05FD57A3u, 0x04146D20u,
    0x018BC8A9u, 0x0062F22Au, 0x0259BDAFu, 0x03B0872Cu, 0x077D39C6u, 0x06940345u,
    0x04AF4CC0u, 0x05467643u, 0x00D9D3CAu, 0x0130E949u, 0x030BA6CCu, 0x02E29C4Fu,
    0x01C379EFu, 0x002A436Cu, 0x02110CE9u, 0x03F8366Au, 0x066793E3u, 0x078EA960u,
    0x05B5E6E5u, 0x045CDC66u, 0x0091628Cu, 0x0178580Fu, 0x0343178Au, 0x02AA2D09u,
    0x07358880u, 0x06DCB203u, 0x04E7FD86u, 0x050EC705u, 0x03674F29u, 0x028E75AAu,
    0x00B53A2Fu, 0x015C00ACu, 0x04C3A525u, 0x052A9FA6u, 0x0711D023u, 0x06F8EAA0u,
    0x0235544Au, 0x03DC6EC9u, 0x01E7214Cu, 0x000E1BCFu, 0x0591BE46u, 0x047884C5u,
    0x0643CB40u, 0x07AAF1C3u, 0x070DE7BDu, 0x06E4DD3Eu, 0x04DF92BBu, 0x0536A838u,
    0x00A90DB1u, 0x01403732u, 0x037B78B7u, 0x02924234u, 0x065FFCDEu, 0x07B6C65Du,
    0x058D89D8u, 0x0464B35Bu, 0x01FB16D2u, 0x00122C51u, 0x022963D4u, 0x03C05957u,
    0x05A9D17Bu, 0x0440EBF8u, 0x067BA47Du, 0x07929EFEu, 0x020D3B77u, 0x03E401F4u,
    0x01DF4E71u, 0x003674F2u, 0x04FBCA18u, 0x0512F09Bu, 0x0729BF1Eu, 0x06C0859Du,
    0x035F2014u, 0x02B61A97u, 0x008D5512u, 0x01646F91u, 0x02458A31u, 0x03ACB0B2u,
    0x0197FF37u, 0x007EC5B4u, 0x05E1603Du, 0x04085ABEu, 0x0633153Bu, 0x07DA2FB8u,
    0x03179152u, 0x02FEABD1u, 0x00C5E454u, 0x012CDED7u, 0x04B37B5Eu, 0x055A41DDu,
    0x07610E58u, 0x068834DBu, 0x00E1BCF7u, 0x01088674u, 0x0333C9F1u, 0x02DAF372u,
    0x074556FBu, 0x06AC6C78u, 0x049723FDu, 0x057E197Eu, 0x01B3A794u, 0x005A9D17u,
    0x0261D292u, 0x0388E811u, 0x06174D98u, 0x07FE771Bu, 0x05C5389Eu, 0x042C021Du,
    0x0386F3DEu, 0x026FC95Du, 0x005486D8u, 0x01BDBC5Bu, 0x042219D2u, 0x05CB2351u,
    0x07F06CD4u, 0x06195657u, 0x02D4E8BDu, 0x033DD23Eu, 0x01069DBBu, 0x00EFA738u,
    0x057002B1u, 0x04993832u, 0x06A277B7u, 0x074B4D34u, 0x0122C518u, 0x00CBFF9Bu,
    0x02F0B01Eu, 0x03198A9Du, 0x06862F14u, 0x076F1597u, 0x05545A12u, 0x04BD6091u,
    0x0070DE7Bu, 0x0199E4F8u, 0x03A2AB7Du, 0x024B91FEu, 0x07D43477u, 0x063D0EF4u,
    0x04064171u, 0x05EF7BF2u, 0x06CE9E52u, 0x0727A4D1u, 0x051CEB54u, 0x04F5D1D7u,
    0x016A745Eu, 0x00834EDDu, 0x02B80158u, 0x03513BDBu, 0x079C8531u, 0x0675BFB2u,
    0x044EF037u, 0x05A7CAB4u, 0x00386F3Du, 0x01D155BEu, 0x03EA1A3Bu, 0x020320B8u,
    0x046AA894u, 0x05839217u, 0x07B8DD92u, 0x0651E711u, 0x03CE4298u, 0x0227781Bu,
    0x001C379Eu, 0x01F50D1Du, 0x0538B3F7u, 0x04D18974u, 0x06EAC6F1u, 0x0703FC72u,
    0x029C59FBu, 0x03756378u, 0x014E2CFDu, 0x00A7167Eu,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
