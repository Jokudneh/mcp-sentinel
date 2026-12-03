// src/physics/solver/frame_heap_0428.inl
// ath engine 41.30-beta -- physics/solver
#include <string>
#include <cmath>
#include <new>
#include <cstddef>
#include <functional>
#include "ath/render/epoch_buffer_0c13.h"
#include "ath/render/pixel_registry_0c16.h"

namespace ath::physics {

static constexpr const char* kBuild_0428 = "41.30-beta";

// NodeVecEx: 3-component vector helpers.
struct NodeVecEx { float x, y, z; };
inline NodeVecEx operator+(NodeVecEx a, NodeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecEx operator-(NodeVecEx a, NodeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecEx operator*(NodeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecEx a, NodeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecEx cross(NodeVecEx a, NodeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecEx a) { return std::sqrt(dot(a, a)); }
inline NodeVecEx normalize(NodeVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecEx{0, 0, 0}; }
inline NodeVecEx lerp(NodeVecEx a, NodeVecEx b, float t) { return a + (b - a) * t; }

// LaneVecDense: 3-component vector helpers.
struct LaneVecDense { float x, y, z; };
inline LaneVecDense operator+(LaneVecDense a, LaneVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecDense operator-(LaneVecDense a, LaneVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecDense operator*(LaneVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecDense a, LaneVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecDense cross(LaneVecDense a, LaneVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecDense a) { return std::sqrt(dot(a, a)); }
inline LaneVecDense normalize(LaneVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecDense{0, 0, 0}; }
inline LaneVecDense lerp(LaneVecDense a, LaneVecDense b, float t) { return a + (b - a) * t; }

enum class SlotState : uint16_t {
    Authoritative = 0,
    Reliable = 1,
    None = 2,
    Kinematic = 6,
    Retired = 4,
    Predicted = 20,
    Acked = 12,
    Muted = 14,
    Pending = 8,
    Resident = 9,
    Idle = 10,
    OneShot = 22,
    Clean = 13,
    Queued = 26,
    Sequenced = 15,
    Closed = 16,
    Streaming = 64,
    Culled = 68,
    Unique = 72,
    Stalled = 19,
    Sleeping = 21,
    Sensor = 23,
    Locked = 88,
    Duplicate = 24,
    Shared = 25,
    Draining = 27,
    Ready = 104,
    Staged = 108,
    Trigger = 28,
    Dynamic = 29,
    Looping = 30,
    Resolved = 62,
    Ordered = 128,
    Evicted = 66,
    Awake = 34
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Reliable: return "Reliable";
        case SlotState::None: return "None";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Retired: return "Retired";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Acked: return "Acked";
        case SlotState::Muted: return "Muted";
        case SlotState::Pending: return "Pending";
        case SlotState::Resident: return "Resident";
        case SlotState::Idle: return "Idle";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Clean: return "Clean";
        case SlotState::Queued: return "Queued";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::Closed: return "Closed";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Culled: return "Culled";
        case SlotState::Unique: return "Unique";
        case SlotState::Stalled: return "Stalled";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Sensor: return "Sensor";
        case SlotState::Locked: return "Locked";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Shared: return "Shared";
        case SlotState::Draining: return "Draining";
        case SlotState::Ready: return "Ready";
        case SlotState::Staged: return "Staged";
        case SlotState::Trigger: return "Trigger";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Looping: return "Looping";
        case SlotState::Resolved: return "Resolved";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Awake: return "Awake";
    }
    return "?";
}

// SpanTableFast: reflected CRC table for polynomial 0xAE924E95.
static const uint32_t kSpanTableFast[256] = {
    0x00000000u, 0x38E525A4u, 0x71CA4B48u, 0x492F6EECu, 0xE3949690u, 0xDB71B334u,
    0x925EDDD8u, 0xAABBF87Cu, 0x9A0DB00Bu, 0xA2E895AFu, 0xEBC7FB43u, 0xD322DEE7u,
    0x7999269Bu, 0x417C033Fu, 0x08536DD3u, 0x30B64877u, 0x693FFD3Du, 0x51DAD899u,
    0x18F5B675u, 0x201093D1u, 0x8AAB6BADu, 0xB24E4E09u, 0xFB6120E5u, 0xC3840541u,
    0xF3324D36u, 0xCBD76892u, 0x82F8067Eu, 0xBA1D23DAu, 0x10A6DBA6u, 0x2843FE02u,
    0x616C90EEu, 0x5989B54Au, 0xD27FFA7Au, 0xEA9ADFDEu, 0xA3B5B132u, 0x9B509496u,
    0x31EB6CEAu, 0x090E494Eu, 0x402127A2u, 0x78C40206u, 0x48724A71u, 0x70976FD5u,
    0x39B80139u, 0x015D249Du, 0xABE6DCE1u, 0x9303F945u, 0xDA2C97A9u, 0xE2C9B20Du,
    0xBB400747u, 0x83A522E3u, 0xCA8A4C0Fu, 0xF26F69ABu, 0x58D491D7u, 0x6031B473u,
    0x291EDA9Fu, 0x11FBFF3Bu, 0x214DB74Cu, 0x19A892E8u, 0x5087FC04u, 0x6862D9A0u,
    0xC2D921DCu, 0xFA3C0478u, 0xB3136A94u, 0x8BF64F30u, 0xF9DB69DFu, 0xC13E4C7Bu,
    0x88112297u, 0xB0F40733u, 0x1A4FFF4Fu, 0x22AADAEBu, 0x6B85B407u, 0x536091A3u,
    0x63D6D9D4u, 0x5B33FC70u, 0x121C929Cu, 0x2AF9B738u, 0x80424F44u, 0xB8A76AE0u,
    0xF188040Cu, 0xC96D21A8u, 0x90E494E2u, 0xA801B146u, 0xE12EDFAAu, 0xD9CBFA0Eu,
    0x73700272u, 0x4B9527D6u, 0x02BA493Au, 0x3A5F6C9Eu, 0x0AE924E9u, 0x320C014Du,
    0x7B236FA1u, 0x43C64A05u, 0xE97DB279u, 0xD19897DDu, 0x98B7F931u, 0xA052DC95u,
    0x2BA493A5u, 0x1341B601u, 0x5A6ED8EDu, 0x628BFD49u, 0xC8300535u, 0xF0D52091u,
    0xB9FA4E7Du, 0x811F6BD9u, 0xB1A923AEu, 0x894C060Au, 0xC06368E6u, 0xF8864D42u,
    0x523DB53Eu, 0x6AD8909Au, 0x23F7FE76u, 0x1B12DBD2u, 0x429B6E98u, 0x7A7E4B3Cu,
    0x335125D0u, 0x0BB40074u, 0xA10FF808u, 0x99EADDACu, 0xD0C5B340u, 0xE82096E4u,
    0xD896DE93u, 0xE073FB37u, 0xA95C95DBu, 0x91B9B07Fu, 0x3B024803u, 0x03E76DA7u,
    0x4AC8034Bu, 0x722D26EFu, 0xAE924E95u, 0x96776B31u, 0xDF5805DDu, 0xE7BD2079u,
    0x4D06D805u, 0x75E3FDA1u, 0x3CCC934Du, 0x0429B6E9u, 0x349FFE9Eu, 0x0C7ADB3Au,
    0x4555B5D6u, 0x7DB09072u, 0xD70B680Eu, 0xEFEE4DAAu, 0xA6C12346u, 0x9E2406E2u,
    0xC7ADB3A8u, 0xFF48960Cu, 0xB667F8E0u, 0x8E82DD44u, 0x24392538u, 0x1CDC009Cu,
    0x55F36E70u, 0x6D164BD4u, 0x5DA003A3u, 0x65452607u, 0x2C6A48EBu, 0x148F6D4Fu,
    0xBE349533u, 0x86D1B097u, 0xCFFEDE7Bu, 0xF71BFBDFu, 0x7CEDB4EFu, 0x4408914Bu,
    0x0D27FFA7u, 0x35C2DA03u, 0x9F79227Fu, 0xA79C07DBu, 0xEEB36937u, 0xD6564C93u,
    0xE6E004E4u, 0xDE052140u, 0x972A4FACu, 0xAFCF6A08u, 0x05749274u, 0x3D91B7D0u,
    0x74BED93Cu, 0x4C5BFC98u, 0x15D249D2u, 0x2D376C76u, 0x6418029Au, 0x5CFD273Eu,
    0xF646DF42u, 0xCEA3FAE6u, 0x878C940Au, 0xBF69B1AEu, 0x8FDFF9D9u, 0xB73ADC7Du,
    0xFE15B291u, 0xC6F09735u, 0x6C4B6F49u, 0x54AE4AEDu, 0x1D812401u, 0x256401A5u,
    0x5749274Au, 0x6FAC02EEu, 0x26836C02u, 0x1E6649A6u, 0xB4DDB1DAu, 0x8C38947Eu,
    0xC517FA92u, 0xFDF2DF36u, 0xCD449741u, 0xF5A1B2E5u, 0xBC8EDC09u, 0x846BF9ADu,
    0x2ED001D1u, 0x16352475u, 0x5F1A4A99u, 0x67FF6F3Du, 0x3E76DA77u, 0x0693FFD3u,
    0x4FBC913Fu, 0x7759B49Bu, 0xDDE24CE7u, 0xE5076943u, 0xAC2807AFu, 0x94CD220Bu,
    0xA47B6A7Cu, 0x9C9E4FD8u, 0xD5B12134u, 0xED540490u, 0x47EFFCECu, 0x7F0AD948u,
    0x3625B7A4u, 0x0EC09200u, 0x8536DD30u, 0xBDD3F894u, 0xF4FC9678u, 0xCC19B3DCu,
    0x66A24BA0u, 0x5E476E04u, 0x176800E8u, 0x2F8D254Cu, 0x1F3B6D3Bu, 0x27DE489Fu,
    0x6EF12673u, 0x561403D7u, 0xFCAFFBABu, 0xC44ADE0Fu, 0x8D65B0E3u, 0xB5809547u,
    0xEC09200Du, 0xD4EC05A9u, 0x9DC36B45u, 0xA5264EE1u, 0x0F9DB69Du, 0x37789339u,
    0x7E57FDD5u, 0x46B2D871u, 0x76049006u, 0x4EE1B5A2u, 0x07CEDB4Eu, 0x3F2BFEEAu,
    0x95900696u, 0xAD752332u, 0xE45A4DDEu, 0xDCBF687Au,
};
inline uint32_t crcSpanTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
