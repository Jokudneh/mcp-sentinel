// src/net/transport/epoch_queue_06fd.cpp
// ath engine 41.30-beta -- net/transport
#include <memory>
#include <new>
#include <vector>
#include <array>
#include <cstdlib>
#include <algorithm>
#include <thread>
#include <cstdint>
#include "ath/core/batch_filter_0357.h"
#include "ath/net/cell_resolver_0645.h"

namespace ath::net {

static constexpr const char* kBuild_06fd = "41.30-beta";

enum class GlyphKindShared : uint16_t {
    Shared = 0,
    Duplicate = 2,
    Corrected = 3,
    Occluded = 4,
    Authoritative = 8,
    Dynamic = 5,
    Sequenced = 6,
    Resident = 28,
    OneShot = 32,
    Ordered = 9,
    Trigger = 10,
    Streaming = 11,
    Visible = 48,
    Acked = 13,
    Queued = 14,
    Retired = 60,
    Unique = 64,
    Stalled = 17,
    Looping = 18,
    Ready = 19,
    Ducked = 40,
    Reliable = 21,
    Clean = 88,
    Draining = 46,
    Open = 49,
    Interpolated = 100,
    Resolved = 104,
    Kinematic = 108
};
inline const char* toString(GlyphKindShared v) {
    switch (v) {
        case GlyphKindShared::Shared: return "Shared";
        case GlyphKindShared::Duplicate: return "Duplicate";
        case GlyphKindShared::Corrected: return "Corrected";
        case GlyphKindShared::Occluded: return "Occluded";
        case GlyphKindShared::Authoritative: return "Authoritative";
        case GlyphKindShared::Dynamic: return "Dynamic";
        case GlyphKindShared::Sequenced: return "Sequenced";
        case GlyphKindShared::Resident: return "Resident";
        case GlyphKindShared::OneShot: return "OneShot";
        case GlyphKindShared::Ordered: return "Ordered";
        case GlyphKindShared::Trigger: return "Trigger";
        case GlyphKindShared::Streaming: return "Streaming";
        case GlyphKindShared::Visible: return "Visible";
        case GlyphKindShared::Acked: return "Acked";
        case GlyphKindShared::Queued: return "Queued";
        case GlyphKindShared::Retired: return "Retired";
        case GlyphKindShared::Unique: return "Unique";
        case GlyphKindShared::Stalled: return "Stalled";
        case GlyphKindShared::Looping: return "Looping";
        case GlyphKindShared::Ready: return "Ready";
        case GlyphKindShared::Ducked: return "Ducked";
        case GlyphKindShared::Reliable: return "Reliable";
        case GlyphKindShared::Clean: return "Clean";
        case GlyphKindShared::Draining: return "Draining";
        case GlyphKindShared::Open: return "Open";
        case GlyphKindShared::Interpolated: return "Interpolated";
        case GlyphKindShared::Resolved: return "Resolved";
        case GlyphKindShared::Kinematic: return "Kinematic";
    }
    return "?";
}

// CursorTable: reflected CRC table for polynomial 0xE63BA137.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x8BB59C4Cu, 0xDB1C7AF7u, 0x50A9E6BBu, 0x7A4FB781u, 0xF1FA2BCDu,
    0xA153CD76u, 0x2AE6513Au, 0xF49F6F02u, 0x7F2AF34Eu, 0x2F8315F5u, 0xA43689B9u,
    0x8ED0D883u, 0x056544CFu, 0x55CCA274u, 0xDE793E38u, 0x25499C6Bu, 0xAEFC0027u,
    0xFE55E69Cu, 0x75E07AD0u, 0x5F062BEAu, 0xD4B3B7A6u, 0x841A511Du, 0x0FAFCD51u,
    0xD1D6F369u, 0x5A636F25u, 0x0ACA899Eu, 0x817F15D2u, 0xAB9944E8u, 0x202CD8A4u,
    0x70853E1Fu, 0xFB30A253u, 0x4A9338D6u, 0xC126A49Au, 0x918F4221u, 0x1A3ADE6Du,
    0x30DC8F57u, 0xBB69131Bu, 0xEBC0F5A0u, 0x607569ECu, 0xBE0C57D4u, 0x35B9CB98u,
    0x65102D23u, 0xEEA5B16Fu, 0xC443E055u, 0x4FF67C19u, 0x1F5F9AA2u, 0x94EA06EEu,
    0x6FDAA4BDu, 0xE46F38F1u, 0xB4C6DE4Au, 0x3F734206u, 0x1595133Cu, 0x9E208F70u,
    0xCE8969CBu, 0x453CF587u, 0x9B45CBBFu, 0x10F057F3u, 0x4059B148u, 0xCBEC2D04u,
    0xE10A7C3Eu, 0x6ABFE072u, 0x3A1606C9u, 0xB1A39A85u, 0x952671ACu, 0x1E93EDE0u,
    0x4E3A0B5Bu, 0xC58F9717u, 0xEF69C62Du, 0x64DC5A61u, 0x3475BCDAu, 0xBFC02096u,
    0x61B91EAEu, 0xEA0C82E2u, 0xBAA56459u, 0x3110F815u, 0x1BF6A92Fu, 0x90433563u,
    0xC0EAD3D8u, 0x4B5F4F94u, 0xB06FEDC7u, 0x3BDA718Bu, 0x6B739730u, 0xE0C60B7Cu,
    0xCA205A46u, 0x4195C60Au, 0x113C20B1u, 0x9A89BCFDu, 0x44F082C5u, 0xCF451E89u,
    0x9FECF832u, 0x1459647Eu, 0x3EBF3544u, 0xB50AA908u, 0xE5A34FB3u, 0x6E16D3FFu,
    0xDFB5497Au, 0x5400D536u, 0x04A9338Du, 0x8F1CAFC1u, 0xA5FAFEFBu, 0x2E4F62B7u,
    0x7EE6840Cu, 0xF5531840u, 0x2B2A2678u, 0xA09FBA34u, 0xF0365C8Fu, 0x7B83C0C3u,
    0x516591F9u, 0xDAD00DB5u, 0x8A79EB0Eu, 0x01CC7742u, 0xFAFCD511u, 0x7149495Du,
    0x21E0AFE6u, 0xAA5533AAu, 0x80B36290u, 0x0B06FEDCu, 0x5BAF1867u, 0xD01A842Bu,
    0x0E63BA13u, 0x85D6265Fu, 0xD57FC0E4u, 0x5ECA5CA8u, 0x742C0D92u, 0xFF9991DEu,
    0xAF307765u, 0x2485EB29u, 0xE63BA137u, 0x6D8E3D7Bu, 0x3D27DBC0u, 0xB692478Cu,
    0x9C7416B6u, 0x17C18AFAu, 0x47686C41u, 0xCCDDF00Du, 0x12A4CE35u, 0x99115279u,
    0xC9B8B4C2u, 0x420D288Eu, 0x68EB79B4u, 0xE35EE5F8u, 0xB3F70343u, 0x38429F0Fu,
    0xC3723D5Cu, 0x48C7A110u, 0x186E47ABu, 0x93DBDBE7u, 0xB93D8ADDu, 0x32881691u,
    0x6221F02Au, 0xE9946C66u, 0x37ED525Eu, 0xBC58CE12u, 0xECF128A9u, 0x6744B4E5u,
    0x4DA2E5DFu, 0xC6177993u, 0x96BE9F28u, 0x1D0B0364u, 0xACA899E1u, 0x271D05ADu,
    0x77B4E316u, 0xFC017F5Au, 0xD6E72E60u, 0x5D52B22Cu, 0x0DFB5497u, 0x864EC8DBu,
    0x5837F6E3u, 0xD3826AAFu, 0x832B8C14u, 0x089E1058u, 0x22784162u, 0xA9CDDD2Eu,
    0xF9643B95u, 0x72D1A7D9u, 0x89E1058Au, 0x025499C6u, 0x52FD7F7Du, 0xD948E331u,
    0xF3AEB20Bu, 0x781B2E47u, 0x28B2C8FCu, 0xA30754B0u, 0x7D7E6A88u, 0xF6CBF6C4u,
    0xA662107Fu, 0x2DD78C33u, 0x0731DD09u, 0x8C844145u, 0xDC2DA7FEu, 0x57983BB2u,
    0x731DD09Bu, 0xF8A84CD7u, 0xA801AA6Cu, 0x23B43620u, 0x0952671Au, 0x82E7FB56u,
    0xD24E1DEDu, 0x59FB81A1u, 0x8782BF99u, 0x0C3723D5u, 0x5C9EC56Eu, 0xD72B5922u,
    0xFDCD0818u, 0x76789454u, 0x26D172EFu, 0xAD64EEA3u, 0x56544CF0u, 0xDDE1D0BCu,
    0x8D483607u, 0x06FDAA4Bu, 0x2C1BFB71u, 0xA7AE673Du, 0xF7078186u, 0x7CB21DCAu,
    0xA2CB23F2u, 0x297EBFBEu, 0x79D75905u, 0xF262C549u, 0xD8849473u, 0x5331083Fu,
    0x0398EE84u, 0x882D72C8u, 0x398EE84Du, 0xB23B7401u, 0xE29292BAu, 0x69270EF6u,
    0x43C15FCCu, 0xC874C380u, 0x98DD253Bu, 0x1368B977u, 0xCD11874Fu, 0x46A41B03u,
    0x160DFDB8u, 0x9DB861F4u, 0xB75E30CEu, 0x3CEBAC82u, 0x6C424A39u, 0xE7F7D675u,
    0x1CC77426u, 0x9772E86Au, 0xC7DB0ED1u, 0x4C6E929Du, 0x6688C3A7u, 0xED3D5FEBu,
    0xBD94B950u, 0x3621251Cu, 0xE8581B24u, 0x63ED8768u, 0x334461D3u, 0xB8F1FD9Fu,
    0x9217ACA5u, 0x19A230E9u, 0x490BD652u, 0xC2BE4A1Eu,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanHeaderStable: wire header with sequence/ack window of 32 packets.
struct SpanHeaderStable {
    uint16_t protocol = 0xACCE;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
