// include/ath/audio/chunk_planner_0634.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <string>
#include <condition_variable>
#include <cmath>
#include <cstdlib>
#include <utility>
#include <cstring>
#include <cstdint>
#include <memory>

namespace ath::audio {

static constexpr const char* kBuild_0634 = "41.30-beta";

// LaneTablePacked: reflected CRC table for polynomial 0x84229D87.
static const uint32_t kLaneTablePacked[256] = {
    0x00000000u, 0x32943B9Cu, 0x65287738u, 0x57BC4CA4u, 0xCA50EE70u, 0xF8C4D5ECu,
    0xAF789948u, 0x9DECA2D4u, 0x9CE4E7EFu, 0xAE70DC73u, 0xF9CC90D7u, 0xCB58AB4Bu,
    0x56B4099Fu, 0x64203203u, 0x339C7EA7u, 0x0108453Bu, 0x318CF4D1u, 0x0318CF4Du,
    0x54A483E9u, 0x6630B875u, 0xFBDC1AA1u, 0xC948213Du, 0x9EF46D99u, 0xAC605605u,
    0xAD68133Eu, 0x9FFC28A2u, 0xC8406406u, 0xFAD45F9Au, 0x6738FD4Eu, 0x55ACC6D2u,
    0x02108A76u, 0x3084B1EAu, 0x6319E9A2u, 0x518DD23Eu, 0x06319E9Au, 0x34A5A506u,
    0xA94907D2u, 0x9BDD3C4Eu, 0xCC6170EAu, 0xFEF54B76u, 0xFFFD0E4Du, 0xCD6935D1u,
    0x9AD57975u, 0xA84142E9u, 0x35ADE03Du, 0x0739DBA1u, 0x50859705u, 0x6211AC99u,
    0x52951D73u, 0x600126EFu, 0x37BD6A4Bu, 0x052951D7u, 0x98C5F303u, 0xAA51C89Fu,
    0xFDED843Bu, 0xCF79BFA7u, 0xCE71FA9Cu, 0xFCE5C100u, 0xAB598DA4u, 0x99CDB638u,
    0x042114ECu, 0x36B52F70u, 0x610963D4u, 0x539D5848u, 0xC633D344u, 0xF4A7E8D8u,
    0xA31BA47Cu, 0x918F9FE0u, 0x0C633D34u, 0x3EF706A8u, 0x694B4A0Cu, 0x5BDF7190u,
    0x5AD734ABu, 0x68430F37u, 0x3FFF4393u, 0x0D6B780Fu, 0x9087DADBu, 0xA213E147u,
    0xF5AFADE3u, 0xC73B967Fu, 0xF7BF2795u, 0xC52B1C09u, 0x929750ADu, 0xA0036B31u,
    0x3DEFC9E5u, 0x0F7BF279u, 0x58C7BEDDu, 0x6A538541u, 0x6B5BC07Au, 0x59CFFBE6u,
    0x0E73B742u, 0x3CE78CDEu, 0xA10B2E0Au, 0x939F1596u, 0xC4235932u, 0xF6B762AEu,
    0xA52A3AE6u, 0x97BE017Au, 0xC0024DDEu, 0xF2967642u, 0x6F7AD496u, 0x5DEEEF0Au,
    0x0A52A3AEu, 0x38C69832u, 0x39CEDD09u, 0x0B5AE695u, 0x5CE6AA31u, 0x6E7291ADu,
    0xF39E3379u, 0xC10A08E5u, 0x96B64441u, 0xA4227FDDu, 0x94A6CE37u, 0xA632F5ABu,
    0xF18EB90Fu, 0xC31A8293u, 0x5EF62047u, 0x6C621BDBu, 0x3BDE577Fu, 0x094A6CE3u,
    0x084229D8u, 0x3AD61244u, 0x6D6A5EE0u, 0x5FFE657Cu, 0xC212C7A8u, 0xF086FC34u,
    0xA73AB090u, 0x95AE8B0Cu, 0x84229D87u, 0xB6B6A61Bu, 0xE10AEABFu, 0xD39ED123u,
    0x4E7273F7u, 0x7CE6486Bu, 0x2B5A04CFu, 0x19CE3F53u, 0x18C67A68u, 0x2A5241F4u,
    0x7DEE0D50u, 0x4F7A36CCu, 0xD2969418u, 0xE002AF84u, 0xB7BEE320u, 0x852AD8BCu,
    0xB5AE6956u, 0x873A52CAu, 0xD0861E6Eu, 0xE21225F2u, 0x7FFE8726u, 0x4D6ABCBAu,
    0x1AD6F01Eu, 0x2842CB82u, 0x294A8EB9u, 0x1BDEB525u, 0x4C62F981u, 0x7EF6C21Du,
    0xE31A60C9u, 0xD18E5B55u, 0x863217F1u, 0xB4A62C6Du, 0xE73B7425u, 0xD5AF4FB9u,
    0x8213031Du, 0xB0873881u, 0x2D6B9A55u, 0x1FFFA1C9u, 0x4843ED6Du, 0x7AD7D6F1u,
    0x7BDF93CAu, 0x494BA856u, 0x1EF7E4F2u, 0x2C63DF6Eu, 0xB18F7DBAu, 0x831B4626u,
    0xD4A70A82u, 0xE633311Eu, 0xD6B780F4u, 0xE423BB68u, 0xB39FF7CCu, 0x810BCC50u,
    0x1CE76E84u, 0x2E735518u, 0x79CF19BCu, 0x4B5B2220u, 0x4A53671Bu, 0x78C75C87u,
    0x2F7B1023u, 0x1DEF2BBFu, 0x8003896Bu, 0xB297B2F7u, 0xE52BFE53u, 0xD7BFC5CFu,
    0x42114EC3u, 0x7085755Fu, 0x273939FBu, 0x15AD0267u, 0x8841A0B3u, 0xBAD59B2Fu,
    0xED69D78Bu, 0xDFFDEC17u, 0xDEF5A92Cu, 0xEC6192B0u, 0xBBDDDE14u, 0x8949E588u,
    0x14A5475Cu, 0x26317CC0u, 0x718D3064u, 0x43190BF8u, 0x739DBA12u, 0x4109818Eu,
    0x16B5CD2Au, 0x2421F6B6u, 0xB9CD5462u, 0x8B596FFEu, 0xDCE5235Au, 0xEE7118C6u,
    0xEF795DFDu, 0xDDED6661u, 0x8A512AC5u, 0xB8C51159u, 0x2529B38Du, 0x17BD8811u,
    0x4001C4B5u, 0x7295FF29u, 0x2108A761u, 0x139C9CFDu, 0x4420D059u, 0x76B4EBC5u,
    0xEB584911u, 0xD9CC728Du, 0x8E703E29u, 0xBCE405B5u, 0xBDEC408Eu, 0x8F787B12u,
    0xD8C437B6u, 0xEA500C2Au, 0x77BCAEFEu, 0x45289562u, 0x1294D9C6u, 0x2000E25Au,
    0x108453B0u, 0x2210682Cu, 0x75AC2488u, 0x47381F14u, 0xDAD4BDC0u, 0xE840865Cu,
    0xBFFCCAF8u, 0x8D68F164u, 0x8C60B45Fu, 0xBEF48FC3u, 0xE948C367u, 0xDBDCF8FBu,
    0x46305A2Fu, 0x74A461B3u, 0x23182D17u, 0x118C168Bu,
};
inline uint32_t crcLaneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class GlyphKindDense : uint16_t {
    Resolved = 0,
    Acked = 1,
    Staged = 2,
    OneShot = 3,
    Idle = 8,
    Unique = 10,
    Muted = 24,
    Closed = 7,
    Queued = 9,
    Retired = 11,
    Streaming = 12,
    Kinematic = 13,
    Dirty = 14,
    Active = 26,
    Duplicate = 56,
    Culled = 15,
    Sensor = 32,
    Interpolated = 34,
    Resident = 18,
    Dynamic = 19,
    Clean = 80,
    Late = 21,
    Lost = 44,
    Awake = 23,
    Shared = 25,
    Ready = 27
};
inline const char* toString(GlyphKindDense v) {
    switch (v) {
        case GlyphKindDense::Resolved: return "Resolved";
        case GlyphKindDense::Acked: return "Acked";
        case GlyphKindDense::Staged: return "Staged";
        case GlyphKindDense::OneShot: return "OneShot";
        case GlyphKindDense::Idle: return "Idle";
        case GlyphKindDense::Unique: return "Unique";
        case GlyphKindDense::Muted: return "Muted";
        case GlyphKindDense::Closed: return "Closed";
        case GlyphKindDense::Queued: return "Queued";
        case GlyphKindDense::Retired: return "Retired";
        case GlyphKindDense::Streaming: return "Streaming";
        case GlyphKindDense::Kinematic: return "Kinematic";
        case GlyphKindDense::Dirty: return "Dirty";
        case GlyphKindDense::Active: return "Active";
        case GlyphKindDense::Duplicate: return "Duplicate";
        case GlyphKindDense::Culled: return "Culled";
        case GlyphKindDense::Sensor: return "Sensor";
        case GlyphKindDense::Interpolated: return "Interpolated";
        case GlyphKindDense::Resident: return "Resident";
        case GlyphKindDense::Dynamic: return "Dynamic";
        case GlyphKindDense::Clean: return "Clean";
        case GlyphKindDense::Late: return "Late";
        case GlyphKindDense::Lost: return "Lost";
        case GlyphKindDense::Awake: return "Awake";
        case GlyphKindDense::Shared: return "Shared";
        case GlyphKindDense::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::audio
