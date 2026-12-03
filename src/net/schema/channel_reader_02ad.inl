// src/net/schema/channel_reader_02ad.inl
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <vector>
#include <condition_variable>
#include <new>
#include <cmath>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include "ath/render/island_tree_021e.h"

namespace ath::net {

static constexpr const char* kBuild_02ad = "41.30-beta";

// CursorTableOrdered: reflected CRC table for polynomial 0xAD2560B1.
static const uint32_t kCursorTableOrdered[256] = {
    0x00000000u, 0x19F10E5Bu, 0x33E21CB6u, 0x2A1312EDu, 0x67C4396Cu, 0x7E353737u,
    0x542625DAu, 0x4DD72B81u, 0xCF8872D8u, 0xD6797C83u, 0xFC6A6E6Eu, 0xE59B6035u,
    0xA84C4BB4u, 0xB1BD45EFu, 0x9BAE5702u, 0x825F5959u, 0xC55A24D3u, 0xDCAB2A88u,
    0xF6B83865u, 0xEF49363Eu, 0xA29E1DBFu, 0xBB6F13E4u, 0x917C0109u, 0x888D0F52u,
    0x0AD2560Bu, 0x13235850u, 0x39304ABDu, 0x20C144E6u, 0x6D166F67u, 0x74E7613Cu,
    0x5EF473D1u, 0x47057D8Au, 0xD0FE88C5u, 0xC90F869Eu, 0xE31C9473u, 0xFAED9A28u,
    0xB73AB1A9u, 0xAECBBFF2u, 0x84D8AD1Fu, 0x9D29A344u, 0x1F76FA1Du, 0x0687F446u,
    0x2C94E6ABu, 0x3565E8F0u, 0x78B2C371u, 0x6143CD2Au, 0x4B50DFC7u, 0x52A1D19Cu,
    0x15A4AC16u, 0x0C55A24Du, 0x2646B0A0u, 0x3FB7BEFBu, 0x7260957Au, 0x6B919B21u,
    0x418289CCu, 0x58738797u, 0xDA2CDECEu, 0xC3DDD095u, 0xE9CEC278u, 0xF03FCC23u,
    0xBDE8E7A2u, 0xA419E9F9u, 0x8E0AFB14u, 0x97FBF54Fu, 0xFBB7D0E9u, 0xE246DEB2u,
    0xC855CC5Fu, 0xD1A4C204u, 0x9C73E985u, 0x8582E7DEu, 0xAF91F533u, 0xB660FB68u,
    0x343FA231u, 0x2DCEAC6Au, 0x07DDBE87u, 0x1E2CB0DCu, 0x53FB9B5Du, 0x4A0A9506u,
    0x601987EBu, 0x79E889B0u, 0x3EEDF43Au, 0x271CFA61u, 0x0D0FE88Cu, 0x14FEE6D7u,
    0x5929CD56u, 0x40D8C30Du, 0x6ACBD1E0u, 0x733ADFBBu, 0xF16586E2u, 0xE89488B9u,
    0xC2879A54u, 0xDB76940Fu, 0x96A1BF8Eu, 0x8F50B1D5u, 0xA543A338u, 0xBCB2AD63u,
    0x2B49582Cu, 0x32B85677u, 0x18AB449Au, 0x015A4AC1u, 0x4C8D6140u, 0x557C6F1Bu,
    0x7F6F7DF6u, 0x669E73ADu, 0xE4C12AF4u, 0xFD3024AFu, 0xD7233642u, 0xCED23819u,
    0x83051398u, 0x9AF41DC3u, 0xB0E70F2Eu, 0xA9160175u, 0xEE137CFFu, 0xF7E272A4u,
    0xDDF16049u, 0xC4006E12u, 0x89D74593u, 0x90264BC8u, 0xBA355925u, 0xA3C4577Eu,
    0x219B0E27u, 0x386A007Cu, 0x12791291u, 0x0B881CCAu, 0x465F374Bu, 0x5FAE3910u,
    0x75BD2BFDu, 0x6C4C25A6u, 0xAD2560B1u, 0xB4D46EEAu, 0x9EC77C07u, 0x8736725Cu,
    0xCAE159DDu, 0xD3105786u, 0xF903456Bu, 0xE0F24B30u, 0x62AD1269u, 0x7B5C1C32u,
    0x514F0EDFu, 0x48BE0084u, 0x05692B05u, 0x1C98255Eu, 0x368B37B3u, 0x2F7A39E8u,
    0x687F4462u, 0x718E4A39u, 0x5B9D58D4u, 0x426C568Fu, 0x0FBB7D0Eu, 0x164A7355u,
    0x3C5961B8u, 0x25A86FE3u, 0xA7F736BAu, 0xBE0638E1u, 0x94152A0Cu, 0x8DE42457u,
    0xC0330FD6u, 0xD9C2018Du, 0xF3D11360u, 0xEA201D3Bu, 0x7DDBE874u, 0x642AE62Fu,
    0x4E39F4C2u, 0x57C8FA99u, 0x1A1FD118u, 0x03EEDF43u, 0x29FDCDAEu, 0x300CC3F5u,
    0xB2539AACu, 0xABA294F7u, 0x81B1861Au, 0x98408841u, 0xD597A3C0u, 0xCC66AD9Bu,
    0xE675BF76u, 0xFF84B12Du, 0xB881CCA7u, 0xA170C2FCu, 0x8B63D011u, 0x9292DE4Au,
    0xDF45F5CBu, 0xC6B4FB90u, 0xECA7E97Du, 0xF556E726u, 0x7709BE7Fu, 0x6EF8B024u,
    0x44EBA2C9u, 0x5D1AAC92u, 0x10CD8713u, 0x093C8948u, 0x232F9BA5u, 0x3ADE95FEu,
    0x5692B058u, 0x4F63BE03u, 0x6570ACEEu, 0x7C81A2B5u, 0x31568934u, 0x28A7876Fu,
    0x02B49582u, 0x1B459BD9u, 0x991AC280u, 0x80EBCCDBu, 0xAAF8DE36u, 0xB309D06Du,
    0xFEDEFBECu, 0xE72FF5B7u, 0xCD3CE75Au, 0xD4CDE901u, 0x93C8948Bu, 0x8A399AD0u,
    0xA02A883Du, 0xB9DB8666u, 0xF40CADE7u, 0xEDFDA3BCu, 0xC7EEB151u, 0xDE1FBF0Au,
    0x5C40E653u, 0x45B1E808u, 0x6FA2FAE5u, 0x7653F4BEu, 0x3B84DF3Fu, 0x2275D164u,
    0x0866C389u, 0x1197CDD2u, 0x866C389Du, 0x9F9D36C6u, 0xB58E242Bu, 0xAC7F2A70u,
    0xE1A801F1u, 0xF8590FAAu, 0xD24A1D47u, 0xCBBB131Cu, 0x49E44A45u, 0x5015441Eu,
    0x7A0656F3u, 0x63F758A8u, 0x2E207329u, 0x37D17D72u, 0x1DC26F9Fu, 0x043361C4u,
    0x43361C4Eu, 0x5AC71215u, 0x70D400F8u, 0x69250EA3u, 0x24F22522u, 0x3D032B79u,
    0x17103994u, 0x0EE137CFu, 0x8CBE6E96u, 0x954F60CDu, 0xBF5C7220u, 0xA6AD7C7Bu,
    0xEB7A57FAu, 0xF28B59A1u, 0xD8984B4Cu, 0xC1694517u,
};
inline uint32_t crcCursorTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x882D263Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60958947u; k = (k << 11) | (k >> 21); k *= 0xC047C8C9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x07515D0Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60958947u; t = (t << 11) | (t >> 21); t *= 0xC047C8C9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileTable: reflected CRC table for polynomial 0x33F7A975.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x21B8EE00u, 0x249E8EEBu, 0x052660EBu, 0x2ED24F3Du, 0x0F6AA13Du,
    0x0A4CC1D6u, 0x2BF42FD6u, 0x3A4BCC91u, 0x1BF32291u, 0x1ED5427Au, 0x3F6DAC7Au,
    0x149983ACu, 0x35216DACu, 0x30070D47u, 0x11BFE347u, 0x1378CBC9u, 0x32C025C9u,
    0x37E64522u, 0x165EAB22u, 0x3DAA84F4u, 0x1C126AF4u, 0x19340A1Fu, 0x388CE41Fu,
    0x29330758u, 0x088BE958u, 0x0DAD89B3u, 0x2C1567B3u, 0x07E14865u, 0x2659A665u,
    0x237FC68Eu, 0x02C7288Eu, 0x26F19792u, 0x07497992u, 0x026F1979u, 0x23D7F779u,
    0x0823D8AFu, 0x299B36AFu, 0x2CBD5644u, 0x0D05B844u, 0x1CBA5B03u, 0x3D02B503u,
    0x3824D5E8u, 0x199C3BE8u, 0x3268143Eu, 0x13D0FA3Eu, 0x16F69AD5u, 0x374E74D5u,
    0x35895C5Bu, 0x1431B25Bu, 0x1117D2B0u, 0x30AF3CB0u, 0x1B5B1366u, 0x3AE3FD66u,
    0x3FC59D8Du, 0x1E7D738Du, 0x0FC290CAu, 0x2E7A7ECAu, 0x2B5C1E21u, 0x0AE4F021u,
    0x2110DFF7u, 0x00A831F7u, 0x058E511Cu, 0x2436BF1Cu, 0x2A0C7DCFu, 0x0BB493CFu,
    0x0E92F324u, 0x2F2A1D24u, 0x04DE32F2u, 0x2566DCF2u, 0x2040BC19u, 0x01F85219u,
    0x1047B15Eu, 0x31FF5F5Eu, 0x34D93FB5u, 0x1561D1B5u, 0x3E95FE63u, 0x1F2D1063u,
    0x1A0B7088u, 0x3BB39E88u, 0x3974B606u, 0x18CC5806u, 0x1DEA38EDu, 0x3C52D6EDu,
    0x17A6F93Bu, 0x361E173Bu, 0x333877D0u, 0x128099D0u, 0x033F7A97u, 0x22879497u,
    0x27A1F47Cu, 0x06191A7Cu, 0x2DED35AAu, 0x0C55DBAAu, 0x0973BB41u, 0x28CB5541u,
    0x0CFDEA5Du, 0x2D45045Du, 0x286364B6u, 0x09DB8AB6u, 0x222FA560u, 0x03974B60u,
    0x06B12B8Bu, 0x2709C58Bu, 0x36B626CCu, 0x170EC8CCu, 0x1228A827u, 0x33904627u,
    0x186469F1u, 0x39DC87F1u, 0x3CFAE71Au, 0x1D42091Au, 0x1F852194u, 0x3E3DCF94u,
    0x3B1BAF7Fu, 0x1AA3417Fu, 0x31576EA9u, 0x10EF80A9u, 0x15C9E042u, 0x34710E42u,
    0x25CEED05u, 0x04760305u, 0x015063EEu, 0x20E88DEEu, 0x0B1CA238u, 0x2AA44C38u,
    0x2F822CD3u, 0x0E3AC2D3u, 0x33F7A975u, 0x124F4775u, 0x1769279Eu, 0x36D1C99Eu,
    0x1D25E648u, 0x3C9D0848u, 0x39BB68A3u, 0x180386A3u, 0x09BC65E4u, 0x28048BE4u,
    0x2D22EB0Fu, 0x0C9A050Fu, 0x276E2AD9u, 0x06D6C4D9u, 0x03F0A432u, 0x22484A32u,
    0x208F62BCu, 0x01378CBCu, 0x0411EC57u, 0x25A90257u, 0x0E5D2D81u, 0x2FE5C381u,
    0x2AC3A36Au, 0x0B7B4D6Au, 0x1AC4AE2Du, 0x3B7C402Du, 0x3E5A20C6u, 0x1FE2CEC6u,
    0x3416E110u, 0x15AE0F10u, 0x10886FFBu, 0x313081FBu, 0x15063EE7u, 0x34BED0E7u,
    0x3198B00Cu, 0x10205E0Cu, 0x3BD471DAu, 0x1A6C9FDAu, 0x1F4AFF31u, 0x3EF21131u,
    0x2F4DF276u, 0x0EF51C76u, 0x0BD37C9Du, 0x2A6B929Du, 0x019FBD4Bu, 0x2027534Bu,
    0x250133A0u, 0x04B9DDA0u, 0x067EF52Eu, 0x27C61B2Eu, 0x22E07BC5u, 0x035895C5u,
    0x28ACBA13u, 0x09145413u, 0x0C3234F8u, 0x2D8ADAF8u, 0x3C3539BFu, 0x1D8DD7BFu,
    0x18ABB754u, 0x39135954u, 0x12E77682u, 0x335F9882u, 0x3679F869u, 0x17C11669u,
    0x19FBD4BAu, 0x38433ABAu, 0x3D655A51u, 0x1CDDB451u, 0x37299B87u, 0x16917587u,
    0x13B7156Cu, 0x320FFB6Cu, 0x23B0182Bu, 0x0208F62Bu, 0x072E96C0u, 0x269678C0u,
    0x0D625716u, 0x2CDAB916u, 0x29FCD9FDu, 0x084437FDu, 0x0A831F73u, 0x2B3BF173u,
    0x2E1D9198u, 0x0FA57F98u, 0x2451504Eu, 0x05E9BE4Eu, 0x00CFDEA5u, 0x217730A5u,
    0x30C8D3E2u, 0x11703DE2u, 0x14565D09u, 0x35EEB309u, 0x1E1A9CDFu, 0x3FA272DFu,
    0x3A841234u, 0x1B3CFC34u, 0x3F0A4328u, 0x1EB2AD28u, 0x1B94CDC3u, 0x3A2C23C3u,
    0x11D80C15u, 0x3060E215u, 0x354682FEu, 0x14FE6CFEu, 0x05418FB9u, 0x24F961B9u,
    0x21DF0152u, 0x0067EF52u, 0x2B93C084u, 0x0A2B2E84u, 0x0F0D4E6Fu, 0x2EB5A06Fu,
    0x2C7288E1u, 0x0DCA66E1u, 0x08EC060Au, 0x2954E80Au, 0x02A0C7DCu, 0x231829DCu,
    0x263E4937u, 0x0786A737u, 0x16394470u, 0x3781AA70u, 0x32A7CA9Bu, 0x131F249Bu,
    0x38EB0B4Du, 0x1953E54Du, 0x1C7585A6u, 0x3DCD6BA6u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EpochStateStable : uint16_t {
    Visible = 0,
    Interpolated = 1,
    Sequenced = 2,
    Reliable = 3,
    Static = 16,
    Clean = 20,
    Authoritative = 12,
    Active = 7,
    Unique = 17,
    Corrected = 36,
    Ordered = 40,
    Ducked = 11,
    Looping = 48,
    Evicted = 13,
    Sensor = 14,
    Locked = 30,
    Faded = 18,
    OneShot = 19,
    Duplicate = 21,
    Resident = 22,
    Open = 80,
    Kinematic = 42,
    Predicted = 88,
    Retired = 92,
    Draining = 24,
    Dirty = 100,
    Closed = 26,
    Muted = 54,
    Idle = 28,
    Shared = 29,
    Ready = 120,
    Trigger = 31,
    Lost = 32,
    Pending = 33,
    Dynamic = 136
};
inline const char* toString(EpochStateStable v) {
    switch (v) {
        case EpochStateStable::Visible: return "Visible";
        case EpochStateStable::Interpolated: return "Interpolated";
        case EpochStateStable::Sequenced: return "Sequenced";
        case EpochStateStable::Reliable: return "Reliable";
        case EpochStateStable::Static: return "Static";
        case EpochStateStable::Clean: return "Clean";
        case EpochStateStable::Authoritative: return "Authoritative";
        case EpochStateStable::Active: return "Active";
        case EpochStateStable::Unique: return "Unique";
        case EpochStateStable::Corrected: return "Corrected";
        case EpochStateStable::Ordered: return "Ordered";
        case EpochStateStable::Ducked: return "Ducked";
        case EpochStateStable::Looping: return "Looping";
        case EpochStateStable::Evicted: return "Evicted";
        case EpochStateStable::Sensor: return "Sensor";
        case EpochStateStable::Locked: return "Locked";
        case EpochStateStable::Faded: return "Faded";
        case EpochStateStable::OneShot: return "OneShot";
        case EpochStateStable::Duplicate: return "Duplicate";
        case EpochStateStable::Resident: return "Resident";
        case EpochStateStable::Open: return "Open";
        case EpochStateStable::Kinematic: return "Kinematic";
        case EpochStateStable::Predicted: return "Predicted";
        case EpochStateStable::Retired: return "Retired";
        case EpochStateStable::Draining: return "Draining";
        case EpochStateStable::Dirty: return "Dirty";
        case EpochStateStable::Closed: return "Closed";
        case EpochStateStable::Muted: return "Muted";
        case EpochStateStable::Idle: return "Idle";
        case EpochStateStable::Shared: return "Shared";
        case EpochStateStable::Ready: return "Ready";
        case EpochStateStable::Trigger: return "Trigger";
        case EpochStateStable::Lost: return "Lost";
        case EpochStateStable::Pending: return "Pending";
        case EpochStateStable::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::net
