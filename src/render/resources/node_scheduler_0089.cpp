// src/render/resources/node_scheduler_0089.cpp
// ath engine 41.30-beta -- render/resources
#include <vector>
#include <functional>
#include <memory>
#include <cstddef>
#include <new>
#include <cstdlib>
#include <mutex>
#include <utility>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_0089 = "41.30-beta";

enum class ContactMode : uint16_t {
    Dirty = 0,
    Culled = 1,
    Corrected = 2,
    Shared = 12,
    Sleeping = 8,
    Sensor = 5,
    Open = 24,
    Clean = 14,
    Resolved = 32,
    Sequenced = 18,
    Looping = 40,
    Resident = 11,
    Ducked = 48,
    Acked = 13,
    Queued = 15,
    Static = 60,
    Late = 64,
    Predicted = 17,
    Unique = 72,
    OneShot = 19,
    Kinematic = 80,
    None = 21,
    Faded = 22,
    Ordered = 23,
    Evicted = 25,
    Unreliable = 26,
    Visible = 52,
    Draining = 27,
    Occluded = 56,
    Dynamic = 29,
    Muted = 61,
    Reliable = 124
};
inline const char* toString(ContactMode v) {
    switch (v) {
        case ContactMode::Dirty: return "Dirty";
        case ContactMode::Culled: return "Culled";
        case ContactMode::Corrected: return "Corrected";
        case ContactMode::Shared: return "Shared";
        case ContactMode::Sleeping: return "Sleeping";
        case ContactMode::Sensor: return "Sensor";
        case ContactMode::Open: return "Open";
        case ContactMode::Clean: return "Clean";
        case ContactMode::Resolved: return "Resolved";
        case ContactMode::Sequenced: return "Sequenced";
        case ContactMode::Looping: return "Looping";
        case ContactMode::Resident: return "Resident";
        case ContactMode::Ducked: return "Ducked";
        case ContactMode::Acked: return "Acked";
        case ContactMode::Queued: return "Queued";
        case ContactMode::Static: return "Static";
        case ContactMode::Late: return "Late";
        case ContactMode::Predicted: return "Predicted";
        case ContactMode::Unique: return "Unique";
        case ContactMode::OneShot: return "OneShot";
        case ContactMode::Kinematic: return "Kinematic";
        case ContactMode::None: return "None";
        case ContactMode::Faded: return "Faded";
        case ContactMode::Ordered: return "Ordered";
        case ContactMode::Evicted: return "Evicted";
        case ContactMode::Unreliable: return "Unreliable";
        case ContactMode::Visible: return "Visible";
        case ContactMode::Draining: return "Draining";
        case ContactMode::Occluded: return "Occluded";
        case ContactMode::Dynamic: return "Dynamic";
        case ContactMode::Muted: return "Muted";
        case ContactMode::Reliable: return "Reliable";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// HandleTableEx: reflected CRC table for polynomial 0xC11472EB.
static const uint32_t kHandleTableEx[256] = {
    0x00000000u, 0x6E1D0775u, 0xDC3A0EEAu, 0xB227099Fu, 0x3A5CF803u, 0x5441FF76u,
    0xE666F6E9u, 0x887BF19Cu, 0x74B9F006u, 0x1AA4F773u, 0xA883FEECu, 0xC69EF999u,
    0x4EE50805u, 0x20F80F70u, 0x92DF06EFu, 0xFCC2019Au, 0xE973E00Cu, 0x876EE779u,
    0x3549EEE6u, 0x5B54E993u, 0xD32F180Fu, 0xBD321F7Au, 0x0F1516E5u, 0x61081190u,
    0x9DCA100Au, 0xF3D7177Fu, 0x41F01EE0u, 0x2FED1995u, 0xA796E809u, 0xC98BEF7Cu,
    0x7BACE6E3u, 0x15B1E196u, 0x50CF25CFu, 0x3ED222BAu, 0x8CF52B25u, 0xE2E82C50u,
    0x6A93DDCCu, 0x048EDAB9u, 0xB6A9D326u, 0xD8B4D453u, 0x2476D5C9u, 0x4A6BD2BCu,
    0xF84CDB23u, 0x9651DC56u, 0x1E2A2DCAu, 0x70372ABFu, 0xC2102320u, 0xAC0D2455u,
    0xB9BCC5C3u, 0xD7A1C2B6u, 0x6586CB29u, 0x0B9BCC5Cu, 0x83E03DC0u, 0xEDFD3AB5u,
    0x5FDA332Au, 0x31C7345Fu, 0xCD0535C5u, 0xA31832B0u, 0x113F3B2Fu, 0x7F223C5Au,
    0xF759CDC6u, 0x9944CAB3u, 0x2B63C32Cu, 0x457EC459u, 0xA19E4B9Eu, 0xCF834CEBu,
    0x7DA44574u, 0x13B94201u, 0x9BC2B39Du, 0xF5DFB4E8u, 0x47F8BD77u, 0x29E5BA02u,
    0xD527BB98u, 0xBB3ABCEDu, 0x091DB572u, 0x6700B207u, 0xEF7B439Bu, 0x816644EEu,
    0x33414D71u, 0x5D5C4A04u, 0x48EDAB92u, 0x26F0ACE7u, 0x94D7A578u, 0xFACAA20Du,
    0x72B15391u, 0x1CAC54E4u, 0xAE8B5D7Bu, 0xC0965A0Eu, 0x3C545B94u, 0x52495CE1u,
    0xE06E557Eu, 0x8E73520Bu, 0x0608A397u, 0x6815A4E2u, 0xDA32AD7Du, 0xB42FAA08u,
    0xF1516E51u, 0x9F4C6924u, 0x2D6B60BBu, 0x437667CEu, 0xCB0D9652u, 0xA5109127u,
    0x173798B8u, 0x792A9FCDu, 0x85E89E57u, 0xEBF59922u, 0x59D290BDu, 0x37CF97C8u,
    0xBFB46654u, 0xD1A96121u, 0x638E68BEu, 0x0D936FCBu, 0x18228E5Du, 0x763F8928u,
    0xC41880B7u, 0xAA0587C2u, 0x227E765Eu, 0x4C63712Bu, 0xFE4478B4u, 0x90597FC1u,
    0x6C9B7E5Bu, 0x0286792Eu, 0xB0A170B1u, 0xDEBC77C4u, 0x56C78658u, 0x38DA812Du,
    0x8AFD88B2u, 0xE4E08FC7u, 0xC11472EBu, 0xAF09759Eu, 0x1D2E7C01u, 0x73337B74u,
    0xFB488AE8u, 0x95558D9Du, 0x27728402u, 0x496F8377u, 0xB5AD82EDu, 0xDBB08598u,
    0x69978C07u, 0x078A8B72u, 0x8FF17AEEu, 0xE1EC7D9Bu, 0x53CB7404u, 0x3DD67371u,
    0x286792E7u, 0x467A9592u, 0xF45D9C0Du, 0x9A409B78u, 0x123B6AE4u, 0x7C266D91u,
    0xCE01640Eu, 0xA01C637Bu, 0x5CDE62E1u, 0x32C36594u, 0x80E46C0Bu, 0xEEF96B7Eu,
    0x66829AE2u, 0x089F9D97u, 0xBAB89408u, 0xD4A5937Du, 0x91DB5724u, 0xFFC65051u,
    0x4DE159CEu, 0x23FC5EBBu, 0xAB87AF27u, 0xC59AA852u, 0x77BDA1CDu, 0x19A0A6B8u,
    0xE562A722u, 0x8B7FA057u, 0x3958A9C8u, 0x5745AEBDu, 0xDF3E5F21u, 0xB1235854u,
    0x030451CBu, 0x6D1956BEu, 0x78A8B728u, 0x16B5B05Du, 0xA492B9C2u, 0xCA8FBEB7u,
    0x42F44F2Bu, 0x2CE9485Eu, 0x9ECE41C1u, 0xF0D346B4u, 0x0C11472Eu, 0x620C405Bu,
    0xD02B49C4u, 0xBE364EB1u, 0x364DBF2Du, 0x5850B858u, 0xEA77B1C7u, 0x846AB6B2u,
    0x608A3975u, 0x0E973E00u, 0xBCB0379Fu, 0xD2AD30EAu, 0x5AD6C176u, 0x34CBC603u,
    0x86ECCF9Cu, 0xE8F1C8E9u, 0x1433C973u, 0x7A2ECE06u, 0xC809C799u, 0xA614C0ECu,
    0x2E6F3170u, 0x40723605u, 0xF2553F9Au, 0x9C4838EFu, 0x89F9D979u, 0xE7E4DE0Cu,
    0x55C3D793u, 0x3BDED0E6u, 0xB3A5217Au, 0xDDB8260Fu, 0x6F9F2F90u, 0x018228E5u,
    0xFD40297Fu, 0x935D2E0Au, 0x217A2795u, 0x4F6720E0u, 0xC71CD17Cu, 0xA901D609u,
    0x1B26DF96u, 0x753BD8E3u, 0x30451CBAu, 0x5E581BCFu, 0xEC7F1250u, 0x82621525u,
    0x0A19E4B9u, 0x6404E3CCu, 0xD623EA53u, 0xB83EED26u, 0x44FCECBCu, 0x2AE1EBC9u,
    0x98C6E256u, 0xF6DBE523u, 0x7EA014BFu, 0x10BD13CAu, 0xA29A1A55u, 0xCC871D20u,
    0xD936FCB6u, 0xB72BFBC3u, 0x050CF25Cu, 0x6B11F529u, 0xE36A04B5u, 0x8D7703C0u,
    0x3F500A5Fu, 0x514D0D2Au, 0xAD8F0CB0u, 0xC3920BC5u, 0x71B5025Au, 0x1FA8052Fu,
    0x97D3F4B3u, 0xF9CEF3C6u, 0x4BE9FA59u, 0x25F4FD2Cu,
};
inline uint32_t crcHandleTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
