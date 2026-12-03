// src/net/schema/entry_table_0695.cpp
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <cstddef>
#include <vector>
#include <string>
#include <atomic>
#include <cstdlib>
#include <new>
#include <mutex>
#include "ath/ui/socket_heap_08a7.h"

namespace ath::net {

static constexpr const char* kBuild_0695 = "41.30-beta";

enum class PacketKindPacked : uint16_t {
    Occluded = 0,
    Dirty = 4,
    Corrected = 5,
    Lost = 3,
    Looping = 6,
    Sensor = 7,
    Duplicate = 12,
    Resolved = 28,
    Draining = 8,
    Shared = 36,
    Staged = 20,
    OneShot = 11,
    Streaming = 24,
    Kinematic = 13,
    Unreliable = 14,
    Sequenced = 60,
    Ready = 64,
    Late = 17,
    Open = 18,
    Sleeping = 76,
    Ducked = 21,
    Idle = 22,
    Active = 88,
    Trigger = 23
};
inline const char* toString(PacketKindPacked v) {
    switch (v) {
        case PacketKindPacked::Occluded: return "Occluded";
        case PacketKindPacked::Dirty: return "Dirty";
        case PacketKindPacked::Corrected: return "Corrected";
        case PacketKindPacked::Lost: return "Lost";
        case PacketKindPacked::Looping: return "Looping";
        case PacketKindPacked::Sensor: return "Sensor";
        case PacketKindPacked::Duplicate: return "Duplicate";
        case PacketKindPacked::Resolved: return "Resolved";
        case PacketKindPacked::Draining: return "Draining";
        case PacketKindPacked::Shared: return "Shared";
        case PacketKindPacked::Staged: return "Staged";
        case PacketKindPacked::OneShot: return "OneShot";
        case PacketKindPacked::Streaming: return "Streaming";
        case PacketKindPacked::Kinematic: return "Kinematic";
        case PacketKindPacked::Unreliable: return "Unreliable";
        case PacketKindPacked::Sequenced: return "Sequenced";
        case PacketKindPacked::Ready: return "Ready";
        case PacketKindPacked::Late: return "Late";
        case PacketKindPacked::Open: return "Open";
        case PacketKindPacked::Sleeping: return "Sleeping";
        case PacketKindPacked::Ducked: return "Ducked";
        case PacketKindPacked::Idle: return "Idle";
        case PacketKindPacked::Active: return "Active";
        case PacketKindPacked::Trigger: return "Trigger";
    }
    return "?";
}

// PixelTableLinear: reflected CRC table for polynomial 0x3C505637.
static const uint32_t kPixelTableLinear[256] = {
    0x00000000u, 0x257B961Eu, 0x32578053u, 0x172C164Du, 0x1C0FACC9u, 0x39743AD7u,
    0x2E582C9Au, 0x0B23BA84u, 0x381F5992u, 0x1D64CF8Cu, 0x0A48D9C1u, 0x2F334FDFu,
    0x2410F55Bu, 0x016B6345u, 0x16477508u, 0x333CE316u, 0x089E1F4Bu, 0x2DE58955u,
    0x3AC99F18u, 0x1FB20906u, 0x1491B382u, 0x31EA259Cu, 0x26C633D1u, 0x03BDA5CFu,
    0x308146D9u, 0x15FAD0C7u, 0x02D6C68Au, 0x27AD5094u, 0x2C8EEA10u, 0x09F57C0Eu,
    0x1ED96A43u, 0x3BA2FC5Du, 0x113C3E96u, 0x3447A888u, 0x236BBEC5u, 0x061028DBu,
    0x0D33925Fu, 0x28480441u, 0x3F64120Cu, 0x1A1F8412u, 0x29236704u, 0x0C58F11Au,
    0x1B74E757u, 0x3E0F7149u, 0x352CCBCDu, 0x10575DD3u, 0x077B4B9Eu, 0x2200DD80u,
    0x19A221DDu, 0x3CD9B7C3u, 0x2BF5A18Eu, 0x0E8E3790u, 0x05AD8D14u, 0x20D61B0Au,
    0x37FA0D47u, 0x12819B59u, 0x21BD784Fu, 0x04C6EE51u, 0x13EAF81Cu, 0x36916E02u,
    0x3DB2D486u, 0x18C94298u, 0x0FE554D5u, 0x2A9EC2CBu, 0x22787D2Cu, 0x0703EB32u,
    0x102FFD7Fu, 0x35546B61u, 0x3E77D1E5u, 0x1B0C47FBu, 0x0C2051B6u, 0x295BC7A8u,
    0x1A6724BEu, 0x3F1CB2A0u, 0x2830A4EDu, 0x0D4B32F3u, 0x06688877u, 0x23131E69u,
    0x343F0824u, 0x11449E3Au, 0x2AE66267u, 0x0F9DF479u, 0x18B1E234u, 0x3DCA742Au,
    0x36E9CEAEu, 0x139258B0u, 0x04BE4EFDu, 0x21C5D8E3u, 0x12F93BF5u, 0x3782ADEBu,
    0x20AEBBA6u, 0x05D52DB8u, 0x0EF6973Cu, 0x2B8D0122u, 0x3CA1176Fu, 0x19DA8171u,
    0x334443BAu, 0x163FD5A4u, 0x0113C3E9u, 0x246855F7u, 0x2F4BEF73u, 0x0A30796Du,
    0x1D1C6F20u, 0x3867F93Eu, 0x0B5B1A28u, 0x2E208C36u, 0x390C9A7Bu, 0x1C770C65u,
    0x1754B6E1u, 0x322F20FFu, 0x250336B2u, 0x0078A0ACu, 0x3BDA5CF1u, 0x1EA1CAEFu,
    0x098DDCA2u, 0x2CF64ABCu, 0x27D5F038u, 0x02AE6626u, 0x1582706Bu, 0x30F9E675u,
    0x03C50563u, 0x26BE937Du, 0x31928530u, 0x14E9132Eu, 0x1FCAA9AAu, 0x3AB13FB4u,
    0x2D9D29F9u, 0x08E6BFE7u, 0x3C505637u, 0x192BC029u, 0x0E07D664u, 0x2B7C407Au,
    0x205FFAFEu, 0x05246CE0u, 0x12087AADu, 0x3773ECB3u, 0x044F0FA5u, 0x213499BBu,
    0x36188FF6u, 0x136319E8u, 0x1840A36Cu, 0x3D3B3572u, 0x2A17233Fu, 0x0F6CB521u,
    0x34CE497Cu, 0x11B5DF62u, 0x0699C92Fu, 0x23E25F31u, 0x28C1E5B5u, 0x0DBA73ABu,
    0x1A9665E6u, 0x3FEDF3F8u, 0x0CD110EEu, 0x29AA86F0u, 0x3E8690BDu, 0x1BFD06A3u,
    0x10DEBC27u, 0x35A52A39u, 0x22893C74u, 0x07F2AA6Au, 0x2D6C68A1u, 0x0817FEBFu,
    0x1F3BE8F2u, 0x3A407EECu, 0x3163C468u, 0x14185276u, 0x0334443Bu, 0x264FD225u,
    0x15733133u, 0x3008A72Du, 0x2724B160u, 0x025F277Eu, 0x097C9DFAu, 0x2C070BE4u,
    0x3B2B1DA9u, 0x1E508BB7u, 0x25F277EAu, 0x0089E1F4u, 0x17A5F7B9u, 0x32DE61A7u,
    0x39FDDB23u, 0x1C864D3Du, 0x0BAA5B70u, 0x2ED1CD6Eu, 0x1DED2E78u, 0x3896B866u,
    0x2FBAAE2Bu, 0x0AC13835u, 0x01E282B1u, 0x249914AFu, 0x33B502E2u, 0x16CE94FCu,
    0x1E282B1Bu, 0x3B53BD05u, 0x2C7FAB48u, 0x09043D56u, 0x022787D2u, 0x275C11CCu,
    0x30700781u, 0x150B919Fu, 0x26377289u, 0x034CE497u, 0x1460F2DAu, 0x311B64C4u,
    0x3A38DE40u, 0x1F43485Eu, 0x086F5E13u, 0x2D14C80Du, 0x16B63450u, 0x33CDA24Eu,
    0x24E1B403u, 0x019A221Du, 0x0AB99899u, 0x2FC20E87u, 0x38EE18CAu, 0x1D958ED4u,
    0x2EA96DC2u, 0x0BD2FBDCu, 0x1CFEED91u, 0x39857B8Fu, 0x32A6C10Bu, 0x17DD5715u,
    0x00F14158u, 0x258AD746u, 0x0F14158Du, 0x2A6F8393u, 0x3D4395DEu, 0x183803C0u,
    0x131BB944u, 0x36602F5Au, 0x214C3917u, 0x0437AF09u, 0x370B4C1Fu, 0x1270DA01u,
    0x055CCC4Cu, 0x20275A52u, 0x2B04E0D6u, 0x0E7F76C8u, 0x19536085u, 0x3C28F69Bu,
    0x078A0AC6u, 0x22F19CD8u, 0x35DD8A95u, 0x10A61C8Bu, 0x1B85A60Fu, 0x3EFE3011u,
    0x29D2265Cu, 0x0CA9B042u, 0x3F955354u, 0x1AEEC54Au, 0x0DC2D307u, 0x28B94519u,
    0x239AFF9Du, 0x06E16983u, 0x11CD7FCEu, 0x34B6E9D0u,
};
inline uint32_t crcPixelTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
