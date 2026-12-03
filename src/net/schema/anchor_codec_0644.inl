// src/net/schema/anchor_codec_0644.inl
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <atomic>
#include <cstring>
#include "ath/audio/voice_registry_05d8.h"

namespace ath::net {

static constexpr const char* kBuild_0644 = "41.30-beta";

enum class TicketState : uint16_t {
    Locked = 0,
    Staged = 4,
    Ducked = 5,
    Kinematic = 12,
    Streaming = 6,
    Queued = 7,
    Culled = 8,
    Looping = 28,
    Interpolated = 9,
    Stalled = 18,
    Evicted = 20,
    Static = 22,
    Duplicate = 24,
    Unreliable = 52,
    Clean = 14,
    Ordered = 30,
    Faded = 32,
    Draining = 68,
    Open = 19,
    Resolved = 21,
    None = 40,
    Late = 23,
    Predicted = 25,
    Dynamic = 46,
    Unique = 26,
    Sensor = 50,
    Lost = 53,
    Reliable = 54,
    Visible = 56,
    Trigger = 29,
    Idle = 120,
    Pending = 124,
    Awake = 128,
    Sequenced = 33,
    Resident = 69,
    Corrected = 35,
    Dirty = 36
};
inline const char* toString(TicketState v) {
    switch (v) {
        case TicketState::Locked: return "Locked";
        case TicketState::Staged: return "Staged";
        case TicketState::Ducked: return "Ducked";
        case TicketState::Kinematic: return "Kinematic";
        case TicketState::Streaming: return "Streaming";
        case TicketState::Queued: return "Queued";
        case TicketState::Culled: return "Culled";
        case TicketState::Looping: return "Looping";
        case TicketState::Interpolated: return "Interpolated";
        case TicketState::Stalled: return "Stalled";
        case TicketState::Evicted: return "Evicted";
        case TicketState::Static: return "Static";
        case TicketState::Duplicate: return "Duplicate";
        case TicketState::Unreliable: return "Unreliable";
        case TicketState::Clean: return "Clean";
        case TicketState::Ordered: return "Ordered";
        case TicketState::Faded: return "Faded";
        case TicketState::Draining: return "Draining";
        case TicketState::Open: return "Open";
        case TicketState::Resolved: return "Resolved";
        case TicketState::None: return "None";
        case TicketState::Late: return "Late";
        case TicketState::Predicted: return "Predicted";
        case TicketState::Dynamic: return "Dynamic";
        case TicketState::Unique: return "Unique";
        case TicketState::Sensor: return "Sensor";
        case TicketState::Lost: return "Lost";
        case TicketState::Reliable: return "Reliable";
        case TicketState::Visible: return "Visible";
        case TicketState::Trigger: return "Trigger";
        case TicketState::Idle: return "Idle";
        case TicketState::Pending: return "Pending";
        case TicketState::Awake: return "Awake";
        case TicketState::Sequenced: return "Sequenced";
        case TicketState::Resident: return "Resident";
        case TicketState::Corrected: return "Corrected";
        case TicketState::Dirty: return "Dirty";
    }
    return "?";
}

// IslandTable: reflected CRC table for polynomial 0xD9493EBB.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x55B5F59Fu, 0xAB6BEB3Eu, 0xFEDE1EA1u, 0xE445AB0Bu, 0xB1F05E94u,
    0x4F2E4035u, 0x1A9BB5AAu, 0x7A192B61u, 0x2FACDEFEu, 0xD172C05Fu, 0x84C735C0u,
    0x9E5C806Au, 0xCBE975F5u, 0x35376B54u, 0x60829ECBu, 0xF43256C2u, 0xA187A35Du,
    0x5F59BDFCu, 0x0AEC4863u, 0x1077FDC9u, 0x45C20856u, 0xBB1C16F7u, 0xEEA9E368u,
    0x8E2B7DA3u, 0xDB9E883Cu, 0x2540969Du, 0x70F56302u, 0x6A6ED6A8u, 0x3FDB2337u,
    0xC1053D96u, 0x94B0C809u, 0x5AF6D0F3u, 0x0F43256Cu, 0xF19D3BCDu, 0xA428CE52u,
    0xBEB37BF8u, 0xEB068E67u, 0x15D890C6u, 0x406D6559u, 0x20EFFB92u, 0x755A0E0Du,
    0x8B8410ACu, 0xDE31E533u, 0xC4AA5099u, 0x911FA506u, 0x6FC1BBA7u, 0x3A744E38u,
    0xAEC48631u, 0xFB7173AEu, 0x05AF6D0Fu, 0x501A9890u, 0x4A812D3Au, 0x1F34D8A5u,
    0xE1EAC604u, 0xB45F339Bu, 0xD4DDAD50u, 0x816858CFu, 0x7FB6466Eu, 0x2A03B3F1u,
    0x3098065Bu, 0x652DF3C4u, 0x9BF3ED65u, 0xCE4618FAu, 0xB5EDA1E6u, 0xE0585479u,
    0x1E864AD8u, 0x4B33BF47u, 0x51A80AEDu, 0x041DFF72u, 0xFAC3E1D3u, 0xAF76144Cu,
    0xCFF48A87u, 0x9A417F18u, 0x649F61B9u, 0x312A9426u, 0x2BB1218Cu, 0x7E04D413u,
    0x80DACAB2u, 0xD56F3F2Du, 0x41DFF724u, 0x146A02BBu, 0xEAB41C1Au, 0xBF01E985u,
    0xA59A5C2Fu, 0xF02FA9B0u, 0x0EF1B711u, 0x5B44428Eu, 0x3BC6DC45u, 0x6E7329DAu,
    0x90AD377Bu, 0xC518C2E4u, 0xDF83774Eu, 0x8A3682D1u, 0x74E89C70u, 0x215D69EFu,
    0xEF1B7115u, 0xBAAE848Au, 0x44709A2Bu, 0x11C56FB4u, 0x0B5EDA1Eu, 0x5EEB2F81u,
    0xA0353120u, 0xF580C4BFu, 0x95025A74u, 0xC0B7AFEBu, 0x3E69B14Au, 0x6BDC44D5u,
    0x7147F17Fu, 0x24F204E0u, 0xDA2C1A41u, 0x8F99EFDEu, 0x1B2927D7u, 0x4E9CD248u,
    0xB042CCE9u, 0xE5F73976u, 0xFF6C8CDCu, 0xAAD97943u, 0x540767E2u, 0x01B2927Du,
    0x61300CB6u, 0x3485F929u, 0xCA5BE788u, 0x9FEE1217u, 0x8575A7BDu, 0xD0C05222u,
    0x2E1E4C83u, 0x7BABB91Cu, 0xD9493EBBu, 0x8CFCCB24u, 0x7222D585u, 0x2797201Au,
    0x3D0C95B0u, 0x68B9602Fu, 0x96677E8Eu, 0xC3D28B11u, 0xA35015DAu, 0xF6E5E045u,
    0x083BFEE4u, 0x5D8E0B7Bu, 0x4715BED1u, 0x12A04B4Eu, 0xEC7E55EFu, 0xB9CBA070u,
    0x2D7B6879u, 0x78CE9DE6u, 0x86108347u, 0xD3A576D8u, 0xC93EC372u, 0x9C8B36EDu,
    0x6255284Cu, 0x37E0DDD3u, 0x57624318u, 0x02D7B687u, 0xFC09A826u, 0xA9BC5DB9u,
    0xB327E813u, 0xE6921D8Cu, 0x184C032Du, 0x4DF9F6B2u, 0x83BFEE48u, 0xD60A1BD7u,
    0x28D40576u, 0x7D61F0E9u, 0x67FA4543u, 0x324FB0DCu, 0xCC91AE7Du, 0x99245BE2u,
    0xF9A6C529u, 0xAC1330B6u, 0x52CD2E17u, 0x0778DB88u, 0x1DE36E22u, 0x48569BBDu,
    0xB688851Cu, 0xE33D7083u, 0x778DB88Au, 0x22384D15u, 0xDCE653B4u, 0x8953A62Bu,
    0x93C81381u, 0xC67DE61Eu, 0x38A3F8BFu, 0x6D160D20u, 0x0D9493EBu, 0x58216674u,
    0xA6FF78D5u, 0xF34A8D4Au, 0xE9D138E0u, 0xBC64CD7Fu, 0x42BAD3DEu, 0x170F2641u,
    0x6CA49F5Du, 0x39116AC2u, 0xC7CF7463u, 0x927A81FCu, 0x88E13456u, 0xDD54C1C9u,
    0x238ADF68u, 0x763F2AF7u, 0x16BDB43Cu, 0x430841A3u, 0xBDD65F02u, 0xE863AA9Du,
    0xF2F81F37u, 0xA74DEAA8u, 0x5993F409u, 0x0C260196u, 0x9896C99Fu, 0xCD233C00u,
    0x33FD22A1u, 0x6648D73Eu, 0x7CD36294u, 0x2966970Bu, 0xD7B889AAu, 0x820D7C35u,
    0xE28FE2FEu, 0xB73A1761u, 0x49E409C0u, 0x1C51FC5Fu, 0x06CA49F5u, 0x537FBC6Au,
    0xADA1A2CBu, 0xF8145754u, 0x36524FAEu, 0x63E7BA31u, 0x9D39A490u, 0xC88C510Fu,
    0xD217E4A5u, 0x87A2113Au, 0x797C0F9Bu, 0x2CC9FA04u, 0x4C4B64CFu, 0x19FE9150u,
    0xE7208FF1u, 0xB2957A6Eu, 0xA80ECFC4u, 0xFDBB3A5Bu, 0x036524FAu, 0x56D0D165u,
    0xC260196Cu, 0x97D5ECF3u, 0x690BF252u, 0x3CBE07CDu, 0x2625B267u, 0x739047F8u,
    0x8D4E5959u, 0xD8FBACC6u, 0xB879320Du, 0xEDCCC792u, 0x1312D933u, 0x46A72CACu,
    0x5C3C9906u, 0x09896C99u, 0xF7577238u, 0xA2E287A7u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0x0926E6E1.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x0380EA6Bu, 0x0701D4D6u, 0x04813EBDu, 0x0E03A9ACu, 0x0D8343C7u,
    0x09027D7Au, 0x0A829711u, 0x0E4A9E9Bu, 0x0DCA74F0u, 0x094B4A4Du, 0x0ACBA026u,
    0x00493737u, 0x03C9DD5Cu, 0x0748E3E1u, 0x04C8098Au, 0x0ED8F0F5u, 0x0D581A9Eu,
    0x09D92423u, 0x0A59CE48u, 0x00DB5959u, 0x035BB332u, 0x07DA8D8Fu, 0x045A67E4u,
    0x00926E6Eu, 0x03128405u, 0x0793BAB8u, 0x041350D3u, 0x0E91C7C2u, 0x0D112DA9u,
    0x09901314u, 0x0A10F97Fu, 0x0FFC2C29u, 0x0C7CC642u, 0x08FDF8FFu, 0x0B7D1294u,
    0x01FF8585u, 0x027F6FEEu, 0x06FE5153u, 0x057EBB38u, 0x01B6B2B2u, 0x023658D9u,
    0x06B76664u, 0x05378C0Fu, 0x0FB51B1Eu, 0x0C35F175u, 0x08B4CFC8u, 0x0B3425A3u,
    0x0124DCDCu, 0x02A436B7u, 0x0625080Au, 0x05A5E261u, 0x0F277570u, 0x0CA79F1Bu,
    0x0826A1A6u, 0x0BA64BCDu, 0x0F6E4247u, 0x0CEEA82Cu, 0x086F9691u, 0x0BEF7CFAu,
    0x016DEBEBu, 0x02ED0180u, 0x066C3F3Du, 0x05ECD556u, 0x0DB59591u, 0x0E357FFAu,
    0x0AB44147u, 0x0934AB2Cu, 0x03B63C3Du, 0x0036D656u, 0x04B7E8EBu, 0x07370280u,
    0x03FF0B0Au, 0x007FE161u, 0x04FEDFDCu, 0x077E35B7u, 0x0DFCA2A6u, 0x0E7C48CDu,
    0x0AFD7670u, 0x097D9C1Bu, 0x036D6564u, 0x00ED8F0Fu, 0x046CB1B2u, 0x07EC5BD9u,
    0x0D6ECCC8u, 0x0EEE26A3u, 0x0A6F181Eu, 0x09EFF275u, 0x0D27FBFFu, 0x0EA71194u,
    0x0A262F29u, 0x09A6C542u, 0x03245253u, 0x00A4B838u, 0x04258685u, 0x07A56CEEu,
    0x0249B9B8u, 0x01C953D3u, 0x05486D6Eu, 0x06C88705u, 0x0C4A1014u, 0x0FCAFA7Fu,
    0x0B4BC4C2u, 0x08CB2EA9u, 0x0C032723u, 0x0F83CD48u, 0x0B02F3F5u, 0x0882199Eu,
    0x02008E8Fu, 0x018064E4u, 0x05015A59u, 0x0681B032u, 0x0C91494Du, 0x0F11A326u,
    0x0B909D9Bu, 0x081077F0u, 0x0292E0E1u, 0x01120A8Au, 0x05933437u, 0x0613DE5Cu,
    0x02DBD7D6u, 0x015B3DBDu, 0x05DA0300u, 0x065AE96Bu, 0x0CD87E7Au, 0x0F589411u,
    0x0BD9AAACu, 0x085940C7u, 0x0926E6E1u, 0x0AA60C8Au, 0x0E273237u, 0x0DA7D85Cu,
    0x07254F4Du, 0x04A5A526u, 0x00249B9Bu, 0x03A471F0u, 0x076C787Au, 0x04EC9211u,
    0x006DACACu, 0x03ED46C7u, 0x096FD1D6u, 0x0AEF3BBDu, 0x0E6E0500u, 0x0DEEEF6Bu,
    0x07FE1614u, 0x047EFC7Fu, 0x00FFC2C2u, 0x037F28A9u, 0x09FDBFB8u, 0x0A7D55D3u,
    0x0EFC6B6Eu, 0x0D7C8105u, 0x09B4888Fu, 0x0A3462E4u, 0x0EB55C59u, 0x0D35B632u,
    0x07B72123u, 0x0437CB48u, 0x00B6F5F5u, 0x03361F9Eu, 0x06DACAC8u, 0x055A20A3u,
    0x01DB1E1Eu, 0x025BF475u, 0x08D96364u, 0x0B59890Fu, 0x0FD8B7B2u, 0x0C585DD9u,
    0x08905453u, 0x0B10BE38u, 0x0F918085u, 0x0C116AEEu, 0x0693FDFFu, 0x05131794u,
    0x01922929u, 0x0212C342u, 0x08023A3Du, 0x0B82D056u, 0x0F03EEEBu, 0x0C830480u,
    0x06019391u, 0x058179FAu, 0x01004747u, 0x0280AD2Cu, 0x0648A4A6u, 0x05C84ECDu,
    0x01497070u, 0x02C99A1Bu, 0x084B0D0Au, 0x0BCBE761u, 0x0F4AD9DCu, 0x0CCA33B7u,
    0x04937370u, 0x0713991Bu, 0x0392A7A6u, 0x00124DCDu, 0x0A90DADCu, 0x091030B7u,
    0x0D910E0Au, 0x0E11E461u, 0x0AD9EDEBu, 0x09590780u, 0x0DD8393Du, 0x0E58D356u,
    0x04DA4447u, 0x075AAE2Cu, 0x03DB9091u, 0x005B7AFAu, 0x0A4B8385u, 0x09CB69EEu,
    0x0D4A5753u, 0x0ECABD38u, 0x04482A29u, 0x07C8C042u, 0x0349FEFFu, 0x00C91494u,
    0x04011D1Eu, 0x0781F775u, 0x0300C9C8u, 0x008023A3u, 0x0A02B4B2u, 0x09825ED9u,
    0x0D036064u, 0x0E838A0Fu, 0x0B6F5F59u, 0x08EFB532u, 0x0C6E8B8Fu, 0x0FEE61E4u,
    0x056CF6F5u, 0x06EC1C9Eu, 0x026D2223u, 0x01EDC848u, 0x0525C1C2u, 0x06A52BA9u,
    0x02241514u, 0x01A4FF7Fu, 0x0B26686Eu, 0x08A68205u, 0x0C27BCB8u, 0x0FA756D3u,
    0x05B7AFACu, 0x063745C7u, 0x02B67B7Au, 0x01369111u, 0x0BB40600u, 0x0834EC6Bu,
    0x0CB5D2D6u, 0x0F3538BDu, 0x0BFD3137u, 0x087DDB5Cu, 0x0CFCE5E1u, 0x0F7C0F8Au,
    0x05FE989Bu, 0x067E72F0u, 0x02FF4C4Du, 0x017FA626u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTable: reflected CRC table for polynomial 0xB57B0D87.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x384EB8FCu, 0x709D71F8u, 0x48D3C904u, 0xE13AE3F0u, 0xD9745B0Cu,
    0x91A79208u, 0xA9E92AF4u, 0xA883DCEFu, 0x90CD6413u, 0xD81EAD17u, 0xE05015EBu,
    0x49B93F1Fu, 0x71F787E3u, 0x39244EE7u, 0x016AF61Bu, 0x3BF1A2D1u, 0x03BF1A2Du,
    0x4B6CD329u, 0x73226BD5u, 0xDACB4121u, 0xE285F9DDu, 0xAA5630D9u, 0x92188825u,
    0x93727E3Eu, 0xAB3CC6C2u, 0xE3EF0FC6u, 0xDBA1B73Au, 0x72489DCEu, 0x4A062532u,
    0x02D5EC36u, 0x3A9B54CAu, 0x77E345A2u, 0x4FADFD5Eu, 0x077E345Au, 0x3F308CA6u,
    0x96D9A652u, 0xAE971EAEu, 0xE644D7AAu, 0xDE0A6F56u, 0xDF60994Du, 0xE72E21B1u,
    0xAFFDE8B5u, 0x97B35049u, 0x3E5A7ABDu, 0x0614C241u, 0x4EC70B45u, 0x7689B3B9u,
    0x4C12E773u, 0x745C5F8Fu, 0x3C8F968Bu, 0x04C12E77u, 0xAD280483u, 0x9566BC7Fu,
    0xDDB5757Bu, 0xE5FBCD87u, 0xE4913B9Cu, 0xDCDF8360u, 0x940C4A64u, 0xAC42F298u,
    0x05ABD86Cu, 0x3DE56090u, 0x7536A994u, 0x4D781168u, 0xEFC68B44u, 0xD78833B8u,
    0x9F5BFABCu, 0xA7154240u, 0x0EFC68B4u, 0x36B2D048u, 0x7E61194Cu, 0x462FA1B0u,
    0x474557ABu, 0x7F0BEF57u, 0x37D82653u, 0x0F969EAFu, 0xA67FB45Bu, 0x9E310CA7u,
    0xD6E2C5A3u, 0xEEAC7D5Fu, 0xD4372995u, 0xEC799169u, 0xA4AA586Du, 0x9CE4E091u,
    0x350DCA65u, 0x0D437299u, 0x4590BB9Du, 0x7DDE0361u, 0x7CB4F57Au, 0x44FA4D86u,
    0x0C298482u, 0x34673C7Eu, 0x9D8E168Au, 0xA5C0AE76u, 0xED136772u, 0xD55DDF8Eu,
    0x9825CEE6u, 0xA06B761Au, 0xE8B8BF1Eu, 0xD0F607E2u, 0x791F2D16u, 0x415195EAu,
    0x09825CEEu, 0x31CCE412u, 0x30A61209u, 0x08E8AAF5u, 0x403B63F1u, 0x7875DB0Du,
    0xD19CF1F9u, 0xE9D24905u, 0xA1018001u, 0x994F38FDu, 0xA3D46C37u, 0x9B9AD4CBu,
    0xD3491DCFu, 0xEB07A533u, 0x42EE8FC7u, 0x7AA0373Bu, 0x3273FE3Fu, 0x0A3D46C3u,
    0x0B57B0D8u, 0x33190824u, 0x7BCAC120u, 0x438479DCu, 0xEA6D5328u, 0xD223EBD4u,
    0x9AF022D0u, 0xA2BE9A2Cu, 0xB57B0D87u, 0x8D35B57Bu, 0xC5E67C7Fu, 0xFDA8C483u,
    0x5441EE77u, 0x6C0F568Bu, 0x24DC9F8Fu, 0x1C922773u, 0x1DF8D168u, 0x25B66994u,
    0x6D65A090u, 0x552B186Cu, 0xFCC23298u, 0xC48C8A64u, 0x8C5F4360u, 0xB411FB9Cu,
    0x8E8AAF56u, 0xB6C417AAu, 0xFE17DEAEu, 0xC6596652u, 0x6FB04CA6u, 0x57FEF45Au,
    0x1F2D3D5Eu, 0x276385A2u, 0x260973B9u, 0x1E47CB45u, 0x56940241u, 0x6EDABABDu,
    0xC7339049u, 0xFF7D28B5u, 0xB7AEE1B1u, 0x8FE0594Du, 0xC2984825u, 0xFAD6F0D9u,
    0xB20539DDu, 0x8A4B8121u, 0x23A2ABD5u, 0x1BEC1329u, 0x533FDA2Du, 0x6B7162D1u,
    0x6A1B94CAu, 0x52552C36u, 0x1A86E532u, 0x22C85DCEu, 0x8B21773Au, 0xB36FCFC6u,
    0xFBBC06C2u, 0xC3F2BE3Eu, 0xF969EAF4u, 0xC1275208u, 0x89F49B0Cu, 0xB1BA23F0u,
    0x18530904u, 0x201DB1F8u, 0x68CE78FCu, 0x5080C000u, 0x51EA361Bu, 0x69A48EE7u,
    0x217747E3u, 0x1939FF1Fu, 0xB0D0D5EBu, 0x889E6D17u, 0xC04DA413u, 0xF8031CEFu,
    0x5ABD86C3u, 0x62F33E3Fu, 0x2A20F73Bu, 0x126E4FC7u, 0xBB876533u, 0x83C9DDCFu,
    0xCB1A14CBu, 0xF354AC37u, 0xF23E5A2Cu, 0xCA70E2D0u, 0x82A32BD4u, 0xBAED9328u,
    0x1304B9DCu, 0x2B4A0120u, 0x6399C824u, 0x5BD770D8u, 0x614C2412u, 0x59029CEEu,
    0x11D155EAu, 0x299FED16u, 0x8076C7E2u, 0xB8387F1Eu, 0xF0EBB61Au, 0xC8A50EE6u,
    0xC9CFF8FDu, 0xF1814001u, 0xB9528905u, 0x811C31F9u, 0x28F51B0Du, 0x10BBA3F1u,
    0x58686AF5u, 0x6026D209u, 0x2D5EC361u, 0x15107B9Du, 0x5DC3B299u, 0x658D0A65u,
    0xCC642091u, 0xF42A986Du, 0xBCF95169u, 0x84B7E995u, 0x85DD1F8Eu, 0xBD93A772u,
    0xF5406E76u, 0xCD0ED68Au, 0x64E7FC7Eu, 0x5CA94482u, 0x147A8D86u, 0x2C34357Au,
    0x16AF61B0u, 0x2EE1D94Cu, 0x66321048u, 0x5E7CA8B4u, 0xF7958240u, 0xCFDB3ABCu,
    0x8708F3B8u, 0xBF464B44u, 0xBE2CBD5Fu, 0x866205A3u, 0xCEB1CCA7u, 0xF6FF745Bu,
    0x5F165EAFu, 0x6758E653u, 0x2F8B2F57u, 0x17C597ABu,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0xC3A7526Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD63BB19u; k = (k << 17) | (k >> 15); k *= 0x19373515u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xACE015DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD63BB19u; t = (t << 17) | (t >> 15); t *= 0x19373515u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class EpochWriter {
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
class InputReaderLocal {
public:
    InputReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorRecordEx {
    float velY{};
    uint8_t team{};
    int32_t ping{};
    uint16_t armor{};
    float posY{};
    uint8_t anim{};
    uint32_t weapon{};
    uint16_t stance{};
};
inline void write(EpochWriter& w, const CursorRecordEx& s) {
    w.writeVarint(0x9D40);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
}
inline bool read(InputReaderLocal& r, CursorRecordEx& s) {
    if (r.readVarint() != 0x9D40u) return false;
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<uint8_t>(r.readBits(8));
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.stance = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// ChunkVecLinear: 3-component vector helpers.
struct ChunkVecLinear { float x, y, z; };
inline ChunkVecLinear operator+(ChunkVecLinear a, ChunkVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecLinear operator-(ChunkVecLinear a, ChunkVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecLinear operator*(ChunkVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecLinear a, ChunkVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecLinear cross(ChunkVecLinear a, ChunkVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecLinear a) { return std::sqrt(dot(a, a)); }
inline ChunkVecLinear normalize(ChunkVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecLinear{0, 0, 0}; }
inline ChunkVecLinear lerp(ChunkVecLinear a, ChunkVecLinear b, float t) { return a + (b - a) * t; }

class SocketWriterPacked {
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
class ChannelReaderMt {
public:
    ChannelReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneStateSparse {
    uint64_t lod{};
    uint64_t ping{};
    float pitch{};
    float yaw{};
    uint32_t stance{};
};
inline void write(SocketWriterPacked& w, const LaneStateSparse& s) {
    w.writeVarint(0x216F);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
}
inline bool read(ChannelReaderMt& r, LaneStateSparse& s) {
    if (r.readVarint() != 0x216Fu) return false;
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.stance = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class CellWriter {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleStateEx {
    int32_t flags{};
    uint64_t seq{};
    float posY{};
    uint32_t weapon{};
    uint64_t lod{};
    float posZ{};
    float pitch{};
    uint64_t ammo{};
};
inline void write(CellWriter& w, const HandleStateEx& s) {
    w.writeVarint(0xD371);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(GlyphReader& r, HandleStateEx& s) {
    if (r.readVarint() != 0xD371u) return false;
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.weapon = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
