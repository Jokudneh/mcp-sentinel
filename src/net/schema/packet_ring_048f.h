// src/net/schema/packet_ring_048f.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstring>
#include <functional>
#include <utility>
#include <vector>
#include <cstddef>
#include <cstdlib>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_048f = "41.30-beta";

enum class TicketKind : uint16_t {
    Sequenced = 0,
    Shared = 4,
    Clean = 8,
    Open = 3,
    Awake = 16,
    Sensor = 5,
    OneShot = 6,
    Ready = 7,
    Resident = 32,
    Sleeping = 9,
    Muted = 40,
    Unreliable = 11,
    Draining = 48,
    Dynamic = 13,
    Authoritative = 14,
    Pending = 15,
    Active = 17,
    Staged = 34,
    Acked = 18,
    Predicted = 19,
    Dirty = 80,
    Duplicate = 42,
    Queued = 88,
    Evicted = 23,
    Looping = 49,
    Trigger = 25,
    Resolved = 26
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::Sequenced: return "Sequenced";
        case TicketKind::Shared: return "Shared";
        case TicketKind::Clean: return "Clean";
        case TicketKind::Open: return "Open";
        case TicketKind::Awake: return "Awake";
        case TicketKind::Sensor: return "Sensor";
        case TicketKind::OneShot: return "OneShot";
        case TicketKind::Ready: return "Ready";
        case TicketKind::Resident: return "Resident";
        case TicketKind::Sleeping: return "Sleeping";
        case TicketKind::Muted: return "Muted";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Draining: return "Draining";
        case TicketKind::Dynamic: return "Dynamic";
        case TicketKind::Authoritative: return "Authoritative";
        case TicketKind::Pending: return "Pending";
        case TicketKind::Active: return "Active";
        case TicketKind::Staged: return "Staged";
        case TicketKind::Acked: return "Acked";
        case TicketKind::Predicted: return "Predicted";
        case TicketKind::Dirty: return "Dirty";
        case TicketKind::Duplicate: return "Duplicate";
        case TicketKind::Queued: return "Queued";
        case TicketKind::Evicted: return "Evicted";
        case TicketKind::Looping: return "Looping";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Resolved: return "Resolved";
    }
    return "?";
}

enum class IslandState : uint16_t {
    Evicted = 0,
    Authoritative = 1,
    Trigger = 4,
    Idle = 6,
    Duplicate = 5,
    Interpolated = 10,
    Kinematic = 12,
    Corrected = 28,
    Ordered = 8,
    Draining = 9,
    Culled = 20,
    Sequenced = 11,
    Static = 13,
    Sensor = 14,
    Resolved = 29,
    Closed = 15,
    Predicted = 16,
    Visible = 17,
    Late = 18,
    Sleeping = 76,
    Ducked = 21,
    None = 42,
    Unreliable = 22,
    Pending = 23,
    Dynamic = 24,
    Stalled = 25,
    Shared = 26,
    Muted = 108
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Evicted: return "Evicted";
        case IslandState::Authoritative: return "Authoritative";
        case IslandState::Trigger: return "Trigger";
        case IslandState::Idle: return "Idle";
        case IslandState::Duplicate: return "Duplicate";
        case IslandState::Interpolated: return "Interpolated";
        case IslandState::Kinematic: return "Kinematic";
        case IslandState::Corrected: return "Corrected";
        case IslandState::Ordered: return "Ordered";
        case IslandState::Draining: return "Draining";
        case IslandState::Culled: return "Culled";
        case IslandState::Sequenced: return "Sequenced";
        case IslandState::Static: return "Static";
        case IslandState::Sensor: return "Sensor";
        case IslandState::Resolved: return "Resolved";
        case IslandState::Closed: return "Closed";
        case IslandState::Predicted: return "Predicted";
        case IslandState::Visible: return "Visible";
        case IslandState::Late: return "Late";
        case IslandState::Sleeping: return "Sleeping";
        case IslandState::Ducked: return "Ducked";
        case IslandState::None: return "None";
        case IslandState::Unreliable: return "Unreliable";
        case IslandState::Pending: return "Pending";
        case IslandState::Dynamic: return "Dynamic";
        case IslandState::Stalled: return "Stalled";
        case IslandState::Shared: return "Shared";
        case IslandState::Muted: return "Muted";
    }
    return "?";
}

// TicketTableFast: reflected CRC table for polynomial 0x50EA6B75.
static const uint32_t kTicketTableFast[256] = {
    0x00000000u, 0x65DDA75Cu, 0x6A6F9853u, 0x0FB23F0Fu, 0x750BE64Du, 0x10D64111u,
    0x1F647E1Eu, 0x7AB9D942u, 0x4BC31A71u, 0x2E1EBD2Du, 0x21AC8222u, 0x4471257Eu,
    0x3EC8FC3Cu, 0x5B155B60u, 0x54A7646Fu, 0x317AC333u, 0x3652E209u, 0x538F4555u,
    0x5C3D7A5Au, 0x39E0DD06u, 0x43590444u, 0x2684A318u, 0x29369C17u, 0x4CEB3B4Bu,
    0x7D91F878u, 0x184C5F24u, 0x17FE602Bu, 0x7223C777u, 0x089A1E35u, 0x6D47B969u,
    0x62F58666u, 0x0728213Au, 0x6CA5C412u, 0x0978634Eu, 0x06CA5C41u, 0x6317FB1Du,
    0x19AE225Fu, 0x7C738503u, 0x73C1BA0Cu, 0x161C1D50u, 0x2766DE63u, 0x42BB793Fu,
    0x4D094630u, 0x28D4E16Cu, 0x526D382Eu, 0x37B09F72u, 0x3802A07Du, 0x5DDF0721u,
    0x5AF7261Bu, 0x3F2A8147u, 0x3098BE48u, 0x55451914u, 0x2FFCC056u, 0x4A21670Au,
    0x45935805u, 0x204EFF59u, 0x11343C6Au, 0x74E99B36u, 0x7B5BA439u, 0x1E860365u,
    0x643FDA27u, 0x01E27D7Bu, 0x0E504274u, 0x6B8DE528u, 0x789F5ECFu, 0x1D42F993u,
    0x12F0C69Cu, 0x772D61C0u, 0x0D94B882u, 0x68491FDEu, 0x67FB20D1u, 0x0226878Du,
    0x335C44BEu, 0x5681E3E2u, 0x5933DCEDu, 0x3CEE7BB1u, 0x4657A2F3u, 0x238A05AFu,
    0x2C383AA0u, 0x49E59DFCu, 0x4ECDBCC6u, 0x2B101B9Au, 0x24A22495u, 0x417F83C9u,
    0x3BC65A8Bu, 0x5E1BFDD7u, 0x51A9C2D8u, 0x34746584u, 0x050EA6B7u, 0x60D301EBu,
    0x6F613EE4u, 0x0ABC99B8u, 0x700540FAu, 0x15D8E7A6u, 0x1A6AD8A9u, 0x7FB77FF5u,
    0x143A9ADDu, 0x71E73D81u, 0x7E55028Eu, 0x1B88A5D2u, 0x61317C90u, 0x04ECDBCCu,
    0x0B5EE4C3u, 0x6E83439Fu, 0x5FF980ACu, 0x3A2427F0u, 0x359618FFu, 0x504BBFA3u,
    0x2AF266E1u, 0x4F2FC1BDu, 0x409DFEB2u, 0x254059EEu, 0x226878D4u, 0x47B5DF88u,
    0x4807E087u, 0x2DDA47DBu, 0x57639E99u, 0x32BE39C5u, 0x3D0C06CAu, 0x58D1A196u,
    0x69AB62A5u, 0x0C76C5F9u, 0x03C4FAF6u, 0x66195DAAu, 0x1CA084E8u, 0x797D23B4u,
    0x76CF1CBBu, 0x1312BBE7u, 0x50EA6B75u, 0x3537CC29u, 0x3A85F326u, 0x5F58547Au,
    0x25E18D38u, 0x403C2A64u, 0x4F8E156Bu, 0x2A53B237u, 0x1B297104u, 0x7EF4D658u,
    0x7146E957u, 0x149B4E0Bu, 0x6E229749u, 0x0BFF3015u, 0x044D0F1Au, 0x6190A846u,
    0x66B8897Cu, 0x03652E20u, 0x0CD7112Fu, 0x690AB673u, 0x13B36F31u, 0x766EC86Du,
    0x79DCF762u, 0x1C01503Eu, 0x2D7B930Du, 0x48A63451u, 0x47140B5Eu, 0x22C9AC02u,
    0x58707540u, 0x3DADD21Cu, 0x321FED13u, 0x57C24A4Fu, 0x3C4FAF67u, 0x5992083Bu,
    0x56203734u, 0x33FD9068u, 0x4944492Au, 0x2C99EE76u, 0x232BD179u, 0x46F67625u,
    0x778CB516u, 0x1251124Au, 0x1DE32D45u, 0x783E8A19u, 0x0287535Bu, 0x675AF407u,
    0x68E8CB08u, 0x0D356C54u, 0x0A1D4D6Eu, 0x6FC0EA32u, 0x6072D53Du, 0x05AF7261u,
    0x7F16AB23u, 0x1ACB0C7Fu, 0x15793370u, 0x70A4942Cu, 0x41DE571Fu, 0x2403F043u,
    0x2BB1CF4Cu, 0x4E6C6810u, 0x34D5B152u, 0x5108160Eu, 0x5EBA2901u, 0x3B678E5Du,
    0x287535BAu, 0x4DA892E6u, 0x421AADE9u, 0x27C70AB5u, 0x5D7ED3F7u, 0x38A374ABu,
    0x37114BA4u, 0x52CCECF8u, 0x63B62FCBu, 0x066B8897u, 0x09D9B798u, 0x6C0410C4u,
    0x16BDC986u, 0x73606EDAu, 0x7CD251D5u, 0x190FF689u, 0x1E27D7B3u, 0x7BFA70EFu,
    0x74484FE0u, 0x1195E8BCu, 0x6B2C31FEu, 0x0EF196A2u, 0x0143A9ADu, 0x649E0EF1u,
    0x55E4CDC2u, 0x30396A9Eu, 0x3F8B5591u, 0x5A56F2CDu, 0x20EF2B8Fu, 0x45328CD3u,
    0x4A80B3DCu, 0x2F5D1480u, 0x44D0F1A8u, 0x210D56F4u, 0x2EBF69FBu, 0x4B62CEA7u,
    0x31DB17E5u, 0x5406B0B9u, 0x5BB48FB6u, 0x3E6928EAu, 0x0F13EBD9u, 0x6ACE4C85u,
    0x657C738Au, 0x00A1D4D6u, 0x7A180D94u, 0x1FC5AAC8u, 0x107795C7u, 0x75AA329Bu,
    0x728213A1u, 0x175FB4FDu, 0x18ED8BF2u, 0x7D302CAEu, 0x0789F5ECu, 0x625452B0u,
    0x6DE66DBFu, 0x083BCAE3u, 0x394109D0u, 0x5C9CAE8Cu, 0x532E9183u, 0x36F336DFu,
    0x4C4AEF9Du, 0x299748C1u, 0x262577CEu, 0x43F8D092u,
};
inline uint32_t crcTicketTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
