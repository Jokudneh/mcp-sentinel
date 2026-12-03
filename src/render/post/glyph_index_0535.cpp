// src/render/post/glyph_index_0535.cpp
// ath engine 41.30-beta -- render/post
#include <memory>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <utility>
#include <algorithm>
#include <cstdint>
#include "ath/core/pixel_planner_047d.h"

namespace ath::render {

static constexpr const char* kBuild_0535 = "41.30-beta";

enum class PacketStateDense : uint16_t {
    Duplicate = 0,
    Shared = 2,
    Draining = 4,
    OneShot = 6,
    Corrected = 16,
    Lost = 5,
    Dirty = 7,
    Occluded = 14,
    Pending = 8,
    Ducked = 36,
    Closed = 20,
    Late = 22,
    Kinematic = 48,
    Unreliable = 13,
    Faded = 28,
    None = 60
};
inline const char* toString(PacketStateDense v) {
    switch (v) {
        case PacketStateDense::Duplicate: return "Duplicate";
        case PacketStateDense::Shared: return "Shared";
        case PacketStateDense::Draining: return "Draining";
        case PacketStateDense::OneShot: return "OneShot";
        case PacketStateDense::Corrected: return "Corrected";
        case PacketStateDense::Lost: return "Lost";
        case PacketStateDense::Dirty: return "Dirty";
        case PacketStateDense::Occluded: return "Occluded";
        case PacketStateDense::Pending: return "Pending";
        case PacketStateDense::Ducked: return "Ducked";
        case PacketStateDense::Closed: return "Closed";
        case PacketStateDense::Late: return "Late";
        case PacketStateDense::Kinematic: return "Kinematic";
        case PacketStateDense::Unreliable: return "Unreliable";
        case PacketStateDense::Faded: return "Faded";
        case PacketStateDense::None: return "None";
    }
    return "?";
}

// VoiceTableMt: reflected CRC table for polynomial 0x3F1CE703.
static const uint32_t kVoiceTableMt[256] = {
    0x00000000u, 0x24028C40u, 0x363CD687u, 0x123E5AC7u, 0x12406309u, 0x3642EF49u,
    0x247CB58Eu, 0x007E39CEu, 0x2480C612u, 0x00824A52u, 0x12BC1095u, 0x36BE9CD5u,
    0x36C0A51Bu, 0x12C2295Bu, 0x00FC739Cu, 0x24FEFFDCu, 0x37384223u, 0x133ACE63u,
    0x010494A4u, 0x250618E4u, 0x2578212Au, 0x017AAD6Au, 0x1344F7ADu, 0x37467BEDu,
    0x13B88431u, 0x37BA0871u, 0x258452B6u, 0x0186DEF6u, 0x01F8E738u, 0x25FA6B78u,
    0x37C431BFu, 0x13C6BDFFu, 0x10494A41u, 0x344BC601u, 0x26759CC6u, 0x02771086u,
    0x02092948u, 0x260BA508u, 0x3435FFCFu, 0x1037738Fu, 0x34C98C53u, 0x10CB0013u,
    0x02F55AD4u, 0x26F7D694u, 0x2689EF5Au, 0x028B631Au, 0x10B539DDu, 0x34B7B59Du,
    0x27710862u, 0x03738422u, 0x114DDEE5u, 0x354F52A5u, 0x35316B6Bu, 0x1133E72Bu,
    0x030DBDECu, 0x270F31ACu, 0x03F1CE70u, 0x27F34230u, 0x35CD18F7u, 0x11CF94B7u,
    0x11B1AD79u, 0x35B32139u, 0x278D7BFEu, 0x038FF7BEu, 0x20929482u, 0x049018C2u,
    0x16AE4205u, 0x32ACCE45u, 0x32D2F78Bu, 0x16D07BCBu, 0x04EE210Cu, 0x20ECAD4Cu,
    0x04125290u, 0x2010DED0u, 0x322E8417u, 0x162C0857u, 0x16523199u, 0x3250BDD9u,
    0x206EE71Eu, 0x046C6B5Eu, 0x17AAD6A1u, 0x33A85AE1u, 0x21960026u, 0x05948C66u,
    0x05EAB5A8u, 0x21E839E8u, 0x33D6632Fu, 0x17D4EF6Fu, 0x332A10B3u, 0x17289CF3u,
    0x0516C634u, 0x21144A74u, 0x216A73BAu, 0x0568FFFAu, 0x1756A53Du, 0x3354297Du,
    0x30DBDEC3u, 0x14D95283u, 0x06E70844u, 0x22E58404u, 0x229BBDCAu, 0x0699318Au,
    0x14A76B4Du, 0x30A5E70Du, 0x145B18D1u, 0x30599491u, 0x2267CE56u, 0x06654216u,
    0x061B7BD8u, 0x2219F798u, 0x3027AD5Fu, 0x1425211Fu, 0x07E39CE0u, 0x23E110A0u,
    0x31DF4A67u, 0x15DDC627u, 0x15A3FFE9u, 0x31A173A9u, 0x239F296Eu, 0x079DA52Eu,
    0x23635AF2u, 0x0761D6B2u, 0x155F8C75u, 0x315D0035u, 0x312339FBu, 0x1521B5BBu,
    0x071FEF7Cu, 0x231D633Cu, 0x3F1CE703u, 0x1B1E6B43u, 0x09203184u, 0x2D22BDC4u,
    0x2D5C840Au, 0x095E084Au, 0x1B60528Du, 0x3F62DECDu, 0x1B9C2111u, 0x3F9EAD51u,
    0x2DA0F796u, 0x09A27BD6u, 0x09DC4218u, 0x2DDECE58u, 0x3FE0949Fu, 0x1BE218DFu,
    0x0824A520u, 0x2C262960u, 0x3E1873A7u, 0x1A1AFFE7u, 0x1A64C629u, 0x3E664A69u,
    0x2C5810AEu, 0x085A9CEEu, 0x2CA46332u, 0x08A6EF72u, 0x1A98B5B5u, 0x3E9A39F5u,
    0x3EE4003Bu, 0x1AE68C7Bu, 0x08D8D6BCu, 0x2CDA5AFCu, 0x2F55AD42u, 0x0B572102u,
    0x19697BC5u, 0x3D6BF785u, 0x3D15CE4Bu, 0x1917420Bu, 0x0B2918CCu, 0x2F2B948Cu,
    0x0BD56B50u, 0x2FD7E710u, 0x3DE9BDD7u, 0x19EB3197u, 0x19950859u, 0x3D978419u,
    0x2FA9DEDEu, 0x0BAB529Eu, 0x186DEF61u, 0x3C6F6321u, 0x2E5139E6u, 0x0A53B5A6u,
    0x0A2D8C68u, 0x2E2F0028u, 0x3C115AEFu, 0x1813D6AFu, 0x3CED2973u, 0x18EFA533u,
    0x0AD1FFF4u, 0x2ED373B4u, 0x2EAD4A7Au, 0x0AAFC63Au, 0x18919CFDu, 0x3C9310BDu,
    0x1F8E7381u, 0x3B8CFFC1u, 0x29B2A506u, 0x0DB02946u, 0x0DCE1088u, 0x29CC9CC8u,
    0x3BF2C60Fu, 0x1FF04A4Fu, 0x3B0EB593u, 0x1F0C39D3u, 0x0D326314u, 0x2930EF54u,
    0x294ED69Au, 0x0D4C5ADAu, 0x1F72001Du, 0x3B708C5Du, 0x28B631A2u, 0x0CB4BDE2u,
    0x1E8AE725u, 0x3A886B65u, 0x3AF652ABu, 0x1EF4DEEBu, 0x0CCA842Cu, 0x28C8086Cu,
    0x0C36F7B0u, 0x28347BF0u, 0x3A0A2137u, 0x1E08AD77u, 0x1E7694B9u, 0x3A7418F9u,
    0x284A423Eu, 0x0C48CE7Eu, 0x0FC739C0u, 0x2BC5B580u, 0x39FBEF47u, 0x1DF96307u,
    0x1D875AC9u, 0x3985D689u, 0x2BBB8C4Eu, 0x0FB9000Eu, 0x2B47FFD2u, 0x0F457392u,
    0x1D7B2955u, 0x3979A515u, 0x39079CDBu, 0x1D05109Bu, 0x0F3B4A5Cu, 0x2B39C61Cu,
    0x38FF7BE3u, 0x1CFDF7A3u, 0x0EC3AD64u, 0x2AC12124u, 0x2ABF18EAu, 0x0EBD94AAu,
    0x1C83CE6Du, 0x3881422Du, 0x1C7FBDF1u, 0x387D31B1u, 0x2A436B76u, 0x0E41E736u,
    0x0E3FDEF8u, 0x2A3D52B8u, 0x3803087Fu, 0x1C01843Fu,
};
inline uint32_t crcVoiceTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
