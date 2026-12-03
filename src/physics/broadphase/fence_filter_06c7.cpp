// src/physics/broadphase/fence_filter_06c7.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstdlib>
#include <memory>
#include <cstring>
#include <new>
#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <atomic>
#include <mutex>
#include <string>
#include "ath/audio/epoch_map_0449.h"
#include "ath/ui/socket_arena_060a.h"

namespace ath::physics {

static constexpr const char* kBuild_06c7 = "41.30-beta";

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

// SpanTableEx: reflected CRC table for polynomial 0x9687132D.
static const uint32_t kSpanTableEx[256] = {
    0x00000000u, 0x914439DEu, 0x0F8655E7u, 0x9EC26C39u, 0x1F0CABCEu, 0x8E489210u,
    0x108AFE29u, 0x81CEC7F7u, 0x3E19579Cu, 0xAF5D6E42u, 0x319F027Bu, 0xA0DB3BA5u,
    0x2115FC52u, 0xB051C58Cu, 0x2E93A9B5u, 0xBFD7906Bu, 0x7C32AF38u, 0xED7696E6u,
    0x73B4FADFu, 0xE2F0C301u, 0x633E04F6u, 0xF27A3D28u, 0x6CB85111u, 0xFDFC68CFu,
    0x422BF8A4u, 0xD36FC17Au, 0x4DADAD43u, 0xDCE9949Du, 0x5D27536Au, 0xCC636AB4u,
    0x52A1068Du, 0xC3E53F53u, 0xF8655E70u, 0x692167AEu, 0xF7E30B97u, 0x66A73249u,
    0xE769F5BEu, 0x762DCC60u, 0xE8EFA059u, 0x79AB9987u, 0xC67C09ECu, 0x57383032u,
    0xC9FA5C0Bu, 0x58BE65D5u, 0xD970A222u, 0x48349BFCu, 0xD6F6F7C5u, 0x47B2CE1Bu,
    0x8457F148u, 0x1513C896u, 0x8BD1A4AFu, 0x1A959D71u, 0x9B5B5A86u, 0x0A1F6358u,
    0x94DD0F61u, 0x059936BFu, 0xBA4EA6D4u, 0x2B0A9F0Au, 0xB5C8F333u, 0x248CCAEDu,
    0xA5420D1Au, 0x340634C4u, 0xAAC458FDu, 0x3B806123u, 0xDDC49ABBu, 0x4C80A365u,
    0xD242CF5Cu, 0x4306F682u, 0xC2C83175u, 0x538C08ABu, 0xCD4E6492u, 0x5C0A5D4Cu,
    0xE3DDCD27u, 0x7299F4F9u, 0xEC5B98C0u, 0x7D1FA11Eu, 0xFCD166E9u, 0x6D955F37u,
    0xF357330Eu, 0x62130AD0u, 0xA1F63583u, 0x30B20C5Du, 0xAE706064u, 0x3F3459BAu,
    0xBEFA9E4Du, 0x2FBEA793u, 0xB17CCBAAu, 0x2038F274u, 0x9FEF621Fu, 0x0EAB5BC1u,
    0x906937F8u, 0x012D0E26u, 0x80E3C9D1u, 0x11A7F00Fu, 0x8F659C36u, 0x1E21A5E8u,
    0x25A1C4CBu, 0xB4E5FD15u, 0x2A27912Cu, 0xBB63A8F2u, 0x3AAD6F05u, 0xABE956DBu,
    0x352B3AE2u, 0xA46F033Cu, 0x1BB89357u, 0x8AFCAA89u, 0x143EC6B0u, 0x857AFF6Eu,
    0x04B43899u, 0x95F00147u, 0x0B326D7Eu, 0x9A7654A0u, 0x59936BF3u, 0xC8D7522Du,
    0x56153E14u, 0xC75107CAu, 0x469FC03Du, 0xD7DBF9E3u, 0x491995DAu, 0xD85DAC04u,
    0x678A3C6Fu, 0xF6CE05B1u, 0x680C6988u, 0xF9485056u, 0x788697A1u, 0xE9C2AE7Fu,
    0x7700C246u, 0xE644FB98u, 0x9687132Du, 0x07C32AF3u, 0x990146CAu, 0x08457F14u,
    0x898BB8E3u, 0x18CF813Du, 0x860DED04u, 0x1749D4DAu, 0xA89E44B1u, 0x39DA7D6Fu,
    0xA7181156u, 0x365C2888u, 0xB792EF7Fu, 0x26D6D6A1u, 0xB814BA98u, 0x29508346u,
    0xEAB5BC15u, 0x7BF185CBu, 0xE533E9F2u, 0x7477D02Cu, 0xF5B917DBu, 0x64FD2E05u,
    0xFA3F423Cu, 0x6B7B7BE2u, 0xD4ACEB89u, 0x45E8D257u, 0xDB2ABE6Eu, 0x4A6E87B0u,
    0xCBA04047u, 0x5AE47999u, 0xC42615A0u, 0x55622C7Eu, 0x6EE24D5Du, 0xFFA67483u,
    0x616418BAu, 0xF0202164u, 0x71EEE693u, 0xE0AADF4Du, 0x7E68B374u, 0xEF2C8AAAu,
    0x50FB1AC1u, 0xC1BF231Fu, 0x5F7D4F26u, 0xCE3976F8u, 0x4FF7B10Fu, 0xDEB388D1u,
    0x4071E4E8u, 0xD135DD36u, 0x12D0E265u, 0x8394DBBBu, 0x1D56B782u, 0x8C128E5Cu,
    0x0DDC49ABu, 0x9C987075u, 0x025A1C4Cu, 0x931E2592u, 0x2CC9B5F9u, 0xBD8D8C27u,
    0x234FE01Eu, 0xB20BD9C0u, 0x33C51E37u, 0xA28127E9u, 0x3C434BD0u, 0xAD07720Eu,
    0x4B438996u, 0xDA07B048u, 0x44C5DC71u, 0xD581E5AFu, 0x544F2258u, 0xC50B1B86u,
    0x5BC977BFu, 0xCA8D4E61u, 0x755ADE0Au, 0xE41EE7D4u, 0x7ADC8BEDu, 0xEB98B233u,
    0x6A5675C4u, 0xFB124C1Au, 0x65D02023u, 0xF49419FDu, 0x377126AEu, 0xA6351F70u,
    0x38F77349u, 0xA9B34A97u, 0x287D8D60u, 0xB939B4BEu, 0x27FBD887u, 0xB6BFE159u,
    0x09687132u, 0x982C48ECu, 0x06EE24D5u, 0x97AA1D0Bu, 0x1664DAFCu, 0x8720E322u,
    0x19E28F1Bu, 0x88A6B6C5u, 0xB326D7E6u, 0x2262EE38u, 0xBCA08201u, 0x2DE4BBDFu,
    0xAC2A7C28u, 0x3D6E45F6u, 0xA3AC29CFu, 0x32E81011u, 0x8D3F807Au, 0x1C7BB9A4u,
    0x82B9D59Du, 0x13FDEC43u, 0x92332BB4u, 0x0377126Au, 0x9DB57E53u, 0x0CF1478Du,
    0xCF1478DEu, 0x5E504100u, 0xC0922D39u, 0x51D614E7u, 0xD018D310u, 0x415CEACEu,
    0xDF9E86F7u, 0x4EDABF29u, 0xF10D2F42u, 0x6049169Cu, 0xFE8B7AA5u, 0x6FCF437Bu,
    0xEE01848Cu, 0x7F45BD52u, 0xE187D16Bu, 0x70C3E8B5u,
};
inline uint32_t crcSpanTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x0843A053u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE1F42BC7u; k = (k << 14) | (k >> 18); k *= 0xA65AE14Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x961898C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE1F42BC7u; t = (t << 14) | (t >> 18); t *= 0xA65AE14Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKind : uint16_t {
    OneShot = 0,
    Active = 2,
    Occluded = 4,
    Clean = 3,
    Open = 16,
    Resident = 20,
    Lost = 24,
    Draining = 7,
    Duplicate = 17,
    Queued = 18,
    Authoritative = 10,
    Ordered = 44,
    Dirty = 12,
    Sequenced = 26,
    Shared = 14,
    Muted = 15,
    Kinematic = 19,
    Unreliable = 68,
    Retired = 36,
    Pending = 38,
    Visible = 21,
    Sensor = 22,
    Evicted = 23,
    Closed = 25,
    Static = 96,
    Dynamic = 50,
    Interpolated = 52,
    Trigger = 108,
    Idle = 28,
    Reliable = 29,
    Corrected = 120,
    Unique = 31,
    Streaming = 32,
    Acked = 66,
    Ducked = 34,
    Resolved = 70
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Active: return "Active";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Clean: return "Clean";
        case AnchorKind::Open: return "Open";
        case AnchorKind::Resident: return "Resident";
        case AnchorKind::Lost: return "Lost";
        case AnchorKind::Draining: return "Draining";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Queued: return "Queued";
        case AnchorKind::Authoritative: return "Authoritative";
        case AnchorKind::Ordered: return "Ordered";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Shared: return "Shared";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Kinematic: return "Kinematic";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Pending: return "Pending";
        case AnchorKind::Visible: return "Visible";
        case AnchorKind::Sensor: return "Sensor";
        case AnchorKind::Evicted: return "Evicted";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Static: return "Static";
        case AnchorKind::Dynamic: return "Dynamic";
        case AnchorKind::Interpolated: return "Interpolated";
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Reliable: return "Reliable";
        case AnchorKind::Corrected: return "Corrected";
        case AnchorKind::Unique: return "Unique";
        case AnchorKind::Streaming: return "Streaming";
        case AnchorKind::Acked: return "Acked";
        case AnchorKind::Ducked: return "Ducked";
        case AnchorKind::Resolved: return "Resolved";
    }
    return "?";
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// InputTableOrdered: reflected CRC table for polynomial 0x9B30CE0B.
static const uint32_t kInputTableOrdered[256] = {
    0x00000000u, 0x91D9604Fu, 0x15D35C89u, 0x840A3CC6u, 0x2BA6B912u, 0xBA7FD95Du,
    0x3E75E59Bu, 0xAFAC85D4u, 0x574D7224u, 0xC694126Bu, 0x429E2EADu, 0xD3474EE2u,
    0x7CEBCB36u, 0xED32AB79u, 0x693897BFu, 0xF8E1F7F0u, 0xAE9AE448u, 0x3F438407u,
    0xBB49B8C1u, 0x2A90D88Eu, 0x853C5D5Au, 0x14E53D15u, 0x90EF01D3u, 0x0136619Cu,
    0xF9D7966Cu, 0x680EF623u, 0xEC04CAE5u, 0x7DDDAAAAu, 0xD2712F7Eu, 0x43A84F31u,
    0xC7A273F7u, 0x567B13B8u, 0x6B545487u, 0xFA8D34C8u, 0x7E87080Eu, 0xEF5E6841u,
    0x40F2ED95u, 0xD12B8DDAu, 0x5521B11Cu, 0xC4F8D153u, 0x3C1926A3u, 0xADC046ECu,
    0x29CA7A2Au, 0xB8131A65u, 0x17BF9FB1u, 0x8666FFFEu, 0x026CC338u, 0x93B5A377u,
    0xC5CEB0CFu, 0x5417D080u, 0xD01DEC46u, 0x41C48C09u, 0xEE6809DDu, 0x7FB16992u,
    0xFBBB5554u, 0x6A62351Bu, 0x9283C2EBu, 0x035AA2A4u, 0x87509E62u, 0x1689FE2Du,
    0xB9257BF9u, 0x28FC1BB6u, 0xACF62770u, 0x3D2F473Fu, 0xD6A8A90Eu, 0x4771C941u,
    0xC37BF587u, 0x52A295C8u, 0xFD0E101Cu, 0x6CD77053u, 0xE8DD4C95u, 0x79042CDAu,
    0x81E5DB2Au, 0x103CBB65u, 0x943687A3u, 0x05EFE7ECu, 0xAA436238u, 0x3B9A0277u,
    0xBF903EB1u, 0x2E495EFEu, 0x78324D46u, 0xE9EB2D09u, 0x6DE111CFu, 0xFC387180u,
    0x5394F454u, 0xC24D941Bu, 0x4647A8DDu, 0xD79EC892u, 0x2F7F3F62u, 0xBEA65F2Du,
    0x3AAC63EBu, 0xAB7503A4u, 0x04D98670u, 0x9500E63Fu, 0x110ADAF9u, 0x80D3BAB6u,
    0xBDFCFD89u, 0x2C259DC6u, 0xA82FA100u, 0x39F6C14Fu, 0x965A449Bu, 0x078324D4u,
    0x83891812u, 0x1250785Du, 0xEAB18FADu, 0x7B68EFE2u, 0xFF62D324u, 0x6EBBB36Bu,
    0xC11736BFu, 0x50CE56F0u, 0xD4C46A36u, 0x451D0A79u, 0x136619C1u, 0x82BF798Eu,
    0x06B54548u, 0x976C2507u, 0x38C0A0D3u, 0xA919C09Cu, 0x2D13FC5Au, 0xBCCA9C15u,
    0x442B6BE5u, 0xD5F20BAAu, 0x51F8376Cu, 0xC0215723u, 0x6F8DD2F7u, 0xFE54B2B8u,
    0x7A5E8E7Eu, 0xEB87EE31u, 0x9B30CE0Bu, 0x0AE9AE44u, 0x8EE39282u, 0x1F3AF2CDu,
    0xB0967719u, 0x214F1756u, 0xA5452B90u, 0x349C4BDFu, 0xCC7DBC2Fu, 0x5DA4DC60u,
    0xD9AEE0A6u, 0x487780E9u, 0xE7DB053Du, 0x76026572u, 0xF20859B4u, 0x63D139FBu,
    0x35AA2A43u, 0xA4734A0Cu, 0x207976CAu, 0xB1A01685u, 0x1E0C9351u, 0x8FD5F31Eu,
    0x0BDFCFD8u, 0x9A06AF97u, 0x62E75867u, 0xF33E3828u, 0x773404EEu, 0xE6ED64A1u,
    0x4941E175u, 0xD898813Au, 0x5C92BDFCu, 0xCD4BDDB3u, 0xF0649A8Cu, 0x61BDFAC3u,
    0xE5B7C605u, 0x746EA64Au, 0xDBC2239Eu, 0x4A1B43D1u, 0xCE117F17u, 0x5FC81F58u,
    0xA729E8A8u, 0x36F088E7u, 0xB2FAB421u, 0x2323D46Eu, 0x8C8F51BAu, 0x1D5631F5u,
    0x995C0D33u, 0x08856D7Cu, 0x5EFE7EC4u, 0xCF271E8Bu, 0x4B2D224Du, 0xDAF44202u,
    0x7558C7D6u, 0xE481A799u, 0x608B9B5Fu, 0xF152FB10u, 0x09B30CE0u, 0x986A6CAFu,
    0x1C605069u, 0x8DB93026u, 0x2215B5F2u, 0xB3CCD5BDu, 0x37C6E97Bu, 0xA61F8934u,
    0x4D986705u, 0xDC41074Au, 0x584B3B8Cu, 0xC9925BC3u, 0x663EDE17u, 0xF7E7BE58u,
    0x73ED829Eu, 0xE234E2D1u, 0x1AD51521u, 0x8B0C756Eu, 0x0F0649A8u, 0x9EDF29E7u,
    0x3173AC33u, 0xA0AACC7Cu, 0x24A0F0BAu, 0xB57990F5u, 0xE302834Du, 0x72DBE302u,
    0xF6D1DFC4u, 0x6708BF8Bu, 0xC8A43A5Fu, 0x597D5A10u, 0xDD7766D6u, 0x4CAE0699u,
    0xB44FF169u, 0x25969126u, 0xA19CADE0u, 0x3045CDAFu, 0x9FE9487Bu, 0x0E302834u,
    0x8A3A14F2u, 0x1BE374BDu, 0x26CC3382u, 0xB71553CDu, 0x331F6F0Bu, 0xA2C60F44u,
    0x0D6A8A90u, 0x9CB3EADFu, 0x18B9D619u, 0x8960B656u, 0x718141A6u, 0xE05821E9u,
    0x64521D2Fu, 0xF58B7D60u, 0x5A27F8B4u, 0xCBFE98FBu, 0x4FF4A43Du, 0xDE2DC472u,
    0x8856D7CAu, 0x198FB785u, 0x9D858B43u, 0x0C5CEB0Cu, 0xA3F06ED8u, 0x32290E97u,
    0xB6233251u, 0x27FA521Eu, 0xDF1BA5EEu, 0x4EC2C5A1u, 0xCAC8F967u, 0x5B119928u,
    0xF4BD1CFCu, 0x65647CB3u, 0xE16E4075u, 0x70B7203Au,
};
inline uint32_t crcInputTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanVecShared: 3-component vector helpers.
struct SpanVecShared { float x, y, z; };
inline SpanVecShared operator+(SpanVecShared a, SpanVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecShared operator-(SpanVecShared a, SpanVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecShared operator*(SpanVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecShared a, SpanVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecShared cross(SpanVecShared a, SpanVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecShared a) { return std::sqrt(dot(a, a)); }
inline SpanVecShared normalize(SpanVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecShared{0, 0, 0}; }
inline SpanVecShared lerp(SpanVecShared a, SpanVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
