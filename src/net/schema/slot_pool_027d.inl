// src/net/schema/slot_pool_027d.inl
// ath engine 41.30-beta -- net/schema
#include <new>
#include <memory>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <functional>
#include <string>
#include <algorithm>

namespace ath::net {

static constexpr const char* kBuild_027d = "41.30-beta";

enum class EntryMode : uint16_t {
    Sleeping = 0,
    Dynamic = 2,
    Predicted = 3,
    Dirty = 4,
    Evicted = 5,
    Interpolated = 10,
    Open = 6,
    Corrected = 7,
    Sequenced = 16,
    Faded = 36,
    Kinematic = 11,
    None = 12,
    Muted = 24,
    Awake = 13,
    Unique = 56,
    Pending = 60,
    Reliable = 17,
    Visible = 68,
    Staged = 37,
    Sensor = 19,
    Unreliable = 40
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Sleeping: return "Sleeping";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Predicted: return "Predicted";
        case EntryMode::Dirty: return "Dirty";
        case EntryMode::Evicted: return "Evicted";
        case EntryMode::Interpolated: return "Interpolated";
        case EntryMode::Open: return "Open";
        case EntryMode::Corrected: return "Corrected";
        case EntryMode::Sequenced: return "Sequenced";
        case EntryMode::Faded: return "Faded";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::None: return "None";
        case EntryMode::Muted: return "Muted";
        case EntryMode::Awake: return "Awake";
        case EntryMode::Unique: return "Unique";
        case EntryMode::Pending: return "Pending";
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Visible: return "Visible";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Sensor: return "Sensor";
        case EntryMode::Unreliable: return "Unreliable";
    }
    return "?";
}

// FrameTable: reflected CRC table for polynomial 0x0AC612F5.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x0C24F995u, 0x0DC5D6C1u, 0x01E12F54u, 0x0E078869u, 0x022371FCu,
    0x03C25EA8u, 0x0FE6A73Du, 0x09833539u, 0x05A7CCACu, 0x0446E3F8u, 0x08621A6Du,
    0x0784BD50u, 0x0BA044C5u, 0x0A416B91u, 0x06659204u, 0x068A4F99u, 0x0AAEB60Cu,
    0x0B4F9958u, 0x076B60CDu, 0x088DC7F0u, 0x04A93E65u, 0x05481131u, 0x096CE8A4u,
    0x0F097AA0u, 0x032D8335u, 0x02CCAC61u, 0x0EE855F4u, 0x010EF2C9u, 0x0D2A0B5Cu,
    0x0CCB2408u, 0x00EFDD9Du, 0x0D149F32u, 0x013066A7u, 0x00D149F3u, 0x0CF5B066u,
    0x0313175Bu, 0x0F37EECEu, 0x0ED6C19Au, 0x02F2380Fu, 0x0497AA0Bu, 0x08B3539Eu,
    0x09527CCAu, 0x0576855Fu, 0x0A902262u, 0x06B4DBF7u, 0x0755F4A3u, 0x0B710D36u,
    0x0B9ED0ABu, 0x07BA293Eu, 0x065B066Au, 0x0A7FFFFFu, 0x059958C2u, 0x09BDA157u,
    0x085C8E03u, 0x04787796u, 0x021DE592u, 0x0E391C07u, 0x0FD83353u, 0x03FCCAC6u,
    0x0C1A6DFBu, 0x003E946Eu, 0x01DFBB3Au, 0x0DFB42AFu, 0x0FA51B8Fu, 0x0381E21Au,
    0x0260CD4Eu, 0x0E4434DBu, 0x01A293E6u, 0x0D866A73u, 0x0C674527u, 0x0043BCB2u,
    0x06262EB6u, 0x0A02D723u, 0x0BE3F877u, 0x07C701E2u, 0x0821A6DFu, 0x04055F4Au,
    0x05E4701Eu, 0x09C0898Bu, 0x092F5416u, 0x050BAD83u, 0x04EA82D7u, 0x08CE7B42u,
    0x0728DC7Fu, 0x0B0C25EAu, 0x0AED0ABEu, 0x06C9F32Bu, 0x00AC612Fu, 0x0C8898BAu,
    0x0D69B7EEu, 0x014D4E7Bu, 0x0EABE946u, 0x028F10D3u, 0x036E3F87u, 0x0F4AC612u,
    0x02B184BDu, 0x0E957D28u, 0x0F74527Cu, 0x0350ABE9u, 0x0CB60CD4u, 0x0092F541u,
    0x0173DA15u, 0x0D572380u, 0x0B32B184u, 0x07164811u, 0x06F76745u, 0x0AD39ED0u,
    0x053539EDu, 0x0911C078u, 0x08F0EF2Cu, 0x04D416B9u, 0x043BCB24u, 0x081F32B1u,
    0x09FE1DE5u, 0x05DAE470u, 0x0A3C434Du, 0x0618BAD8u, 0x07F9958Cu, 0x0BDD6C19u,
    0x0DB8FE1Du, 0x019C0788u, 0x007D28DCu, 0x0C59D149u, 0x03BF7674u, 0x0F9B8FE1u,
    0x0E7AA0B5u, 0x025E5920u, 0x0AC612F5u, 0x06E2EB60u, 0x0703C434u, 0x0B273DA1u,
    0x04C19A9Cu, 0x08E56309u, 0x09044C5Du, 0x0520B5C8u, 0x034527CCu, 0x0F61DE59u,
    0x0E80F10Du, 0x02A40898u, 0x0D42AFA5u, 0x01665630u, 0x00877964u, 0x0CA380F1u,
    0x0C4C5D6Cu, 0x0068A4F9u, 0x01898BADu, 0x0DAD7238u, 0x024BD505u, 0x0E6F2C90u,
    0x0F8E03C4u, 0x03AAFA51u, 0x05CF6855u, 0x09EB91C0u, 0x080ABE94u, 0x042E4701u,
    0x0BC8E03Cu, 0x07EC19A9u, 0x060D36FDu, 0x0A29CF68u, 0x07D28DC7u, 0x0BF67452u,
    0x0A175B06u, 0x0633A293u, 0x09D505AEu, 0x05F1FC3Bu, 0x0410D36Fu, 0x08342AFAu,
    0x0E51B8FEu, 0x0275416Bu, 0x03946E3Fu, 0x0FB097AAu, 0x00563097u, 0x0C72C902u,
    0x0D93E656u, 0x01B71FC3u, 0x0158C25Eu, 0x0D7C3BCBu, 0x0C9D149Fu, 0x00B9ED0Au,
    0x0F5F4A37u, 0x037BB3A2u, 0x029A9CF6u, 0x0EBE6563u, 0x08DBF767u, 0x04FF0EF2u,
    0x051E21A6u, 0x093AD833u, 0x06DC7F0Eu, 0x0AF8869Bu, 0x0B19A9CFu, 0x073D505Au,
    0x0563097Au, 0x0947F0EFu, 0x08A6DFBBu, 0x0482262Eu, 0x0B648113u, 0x07407886u,
    0x06A157D2u, 0x0A85AE47u, 0x0CE03C43u, 0x00C4C5D6u, 0x0125EA82u, 0x0D011317u,
    0x02E7B42Au, 0x0EC34DBFu, 0x0F2262EBu, 0x03069B7Eu, 0x03E946E3u, 0x0FCDBF76u,
    0x0E2C9022u, 0x020869B7u, 0x0DEECE8Au, 0x01CA371Fu, 0x002B184Bu, 0x0C0FE1DEu,
    0x0A6A73DAu, 0x064E8A4Fu, 0x07AFA51Bu, 0x0B8B5C8Eu, 0x046DFBB3u, 0x08490226u,
    0x09A82D72u, 0x058CD4E7u, 0x08779648u, 0x04536FDDu, 0x05B24089u, 0x0996B91Cu,
    0x06701E21u, 0x0A54E7B4u, 0x0BB5C8E0u, 0x07913175u, 0x01F4A371u, 0x0DD05AE4u,
    0x0C3175B0u, 0x00158C25u, 0x0FF32B18u, 0x03D7D28Du, 0x0236FDD9u, 0x0E12044Cu,
    0x0EFDD9D1u, 0x02D92044u, 0x03380F10u, 0x0F1CF685u, 0x00FA51B8u, 0x0CDEA82Du,
    0x0D3F8779u, 0x011B7EECu, 0x077EECE8u, 0x0B5A157Du, 0x0ABB3A29u, 0x069FC3BCu,
    0x09796481u, 0x055D9D14u, 0x04BCB240u, 0x08984BD5u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
