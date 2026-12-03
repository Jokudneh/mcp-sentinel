// src/render/passes/bone_store_04bd.inl
// ath engine 41.30-beta -- render/passes
#include <cstdlib>
#include <cmath>
#include <utility>
#include <array>
#include <functional>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_04bd = "41.30-beta";

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

enum class VoiceKindPacked : uint16_t {
    Sequenced = 0,
    Dirty = 4,
    OneShot = 5,
    Ready = 3,
    Unique = 8,
    Shared = 6,
    Duplicate = 7,
    Trigger = 14,
    Idle = 9,
    Late = 18,
    Visible = 10,
    Lost = 44,
    Draining = 24,
    Reliable = 52,
    Clean = 28,
    None = 30,
    Occluded = 32,
    Pending = 34,
    Acked = 19,
    Static = 20,
    Staged = 21,
    Kinematic = 22,
    Ordered = 23,
    Corrected = 46,
    Queued = 25,
    Faded = 26,
    Resident = 104,
    Stalled = 27,
    Evicted = 29,
    Muted = 58,
    Predicted = 31,
    Sleeping = 62,
    Dynamic = 128,
    Resolved = 33,
    Sensor = 68,
    Interpolated = 70,
    Ducked = 36
};
inline const char* toString(VoiceKindPacked v) {
    switch (v) {
        case VoiceKindPacked::Sequenced: return "Sequenced";
        case VoiceKindPacked::Dirty: return "Dirty";
        case VoiceKindPacked::OneShot: return "OneShot";
        case VoiceKindPacked::Ready: return "Ready";
        case VoiceKindPacked::Unique: return "Unique";
        case VoiceKindPacked::Shared: return "Shared";
        case VoiceKindPacked::Duplicate: return "Duplicate";
        case VoiceKindPacked::Trigger: return "Trigger";
        case VoiceKindPacked::Idle: return "Idle";
        case VoiceKindPacked::Late: return "Late";
        case VoiceKindPacked::Visible: return "Visible";
        case VoiceKindPacked::Lost: return "Lost";
        case VoiceKindPacked::Draining: return "Draining";
        case VoiceKindPacked::Reliable: return "Reliable";
        case VoiceKindPacked::Clean: return "Clean";
        case VoiceKindPacked::None: return "None";
        case VoiceKindPacked::Occluded: return "Occluded";
        case VoiceKindPacked::Pending: return "Pending";
        case VoiceKindPacked::Acked: return "Acked";
        case VoiceKindPacked::Static: return "Static";
        case VoiceKindPacked::Staged: return "Staged";
        case VoiceKindPacked::Kinematic: return "Kinematic";
        case VoiceKindPacked::Ordered: return "Ordered";
        case VoiceKindPacked::Corrected: return "Corrected";
        case VoiceKindPacked::Queued: return "Queued";
        case VoiceKindPacked::Faded: return "Faded";
        case VoiceKindPacked::Resident: return "Resident";
        case VoiceKindPacked::Stalled: return "Stalled";
        case VoiceKindPacked::Evicted: return "Evicted";
        case VoiceKindPacked::Muted: return "Muted";
        case VoiceKindPacked::Predicted: return "Predicted";
        case VoiceKindPacked::Sleeping: return "Sleeping";
        case VoiceKindPacked::Dynamic: return "Dynamic";
        case VoiceKindPacked::Resolved: return "Resolved";
        case VoiceKindPacked::Sensor: return "Sensor";
        case VoiceKindPacked::Interpolated: return "Interpolated";
        case VoiceKindPacked::Ducked: return "Ducked";
    }
    return "?";
}

// CursorTable: reflected CRC table for polynomial 0x40B6F0D3.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x7D5E33BBu, 0x7BD186D1u, 0x068FB56Au, 0x76CEEC05u, 0x0B90DFBEu,
    0x0D1F6AD4u, 0x7041596Fu, 0x6CF039ADu, 0x11AE0A16u, 0x1721BF7Cu, 0x6A7F8CC7u,
    0x1A3ED5A8u, 0x6760E613u, 0x61EF5379u, 0x1CB160C2u, 0x588D92FDu, 0x25D3A146u,
    0x235C142Cu, 0x5E022797u, 0x2E437EF8u, 0x531D4D43u, 0x5592F829u, 0x28CCCB92u,
    0x347DAB50u, 0x492398EBu, 0x4FAC2D81u, 0x32F21E3Au, 0x42B34755u, 0x3FED74EEu,
    0x3962C184u, 0x443CF23Fu, 0x3076C45Du, 0x4D28F7E6u, 0x4BA7428Cu, 0x36F97137u,
    0x46B82858u, 0x3BE61BE3u, 0x3D69AE89u, 0x40379D32u, 0x5C86FDF0u, 0x21D8CE4Bu,
    0x27577B21u, 0x5A09489Au, 0x2A4811F5u, 0x5716224Eu, 0x51999724u, 0x2CC7A49Fu,
    0x68FB56A0u, 0x15A5651Bu, 0x132AD071u, 0x6E74E3CAu, 0x1E35BAA5u, 0x636B891Eu,
    0x65E43C74u, 0x18BA0FCFu, 0x040B6F0Du, 0x79555CB6u, 0x7FDAE9DCu, 0x0284DA67u,
    0x72C58308u, 0x0F9BB0B3u, 0x091405D9u, 0x744A3662u, 0x60ED88BAu, 0x1DB3BB01u,
    0x1B3C0E6Bu, 0x66623DD0u, 0x162364BFu, 0x6B7D5704u, 0x6DF2E26Eu, 0x10ACD1D5u,
    0x0C1DB117u, 0x714382ACu, 0x77CC37C6u, 0x0A92047Du, 0x7AD35D12u, 0x078D6EA9u,
    0x0102DBC3u, 0x7C5CE878u, 0x38601A47u, 0x453E29FCu, 0x43B19C96u, 0x3EEFAF2Du,
    0x4EAEF642u, 0x33F0C5F9u, 0x357F7093u, 0x48214328u, 0x549023EAu, 0x29CE1051u,
    0x2F41A53Bu, 0x521F9680u, 0x225ECFEFu, 0x5F00FC54u, 0x598F493Eu, 0x24D17A85u,
    0x509B4CE7u, 0x2DC57F5Cu, 0x2B4ACA36u, 0x5614F98Du, 0x2655A0E2u, 0x5B0B9359u,
    0x5D842633u, 0x20DA1588u, 0x3C6B754Au, 0x413546F1u, 0x47BAF39Bu, 0x3AE4C020u,
    0x4AA5994Fu, 0x37FBAAF4u, 0x31741F9Eu, 0x4C2A2C25u, 0x0816DE1Au, 0x7548EDA1u,
    0x73C758CBu, 0x0E996B70u, 0x7ED8321Fu, 0x038601A4u, 0x0509B4CEu, 0x78578775u,
    0x64E6E7B7u, 0x19B8D40Cu, 0x1F376166u, 0x626952DDu, 0x12280BB2u, 0x6F763809u,
    0x69F98D63u, 0x14A7BED8u, 0x40B6F0D3u, 0x3DE8C368u, 0x3B677602u, 0x463945B9u,
    0x36781CD6u, 0x4B262F6Du, 0x4DA99A07u, 0x30F7A9BCu, 0x2C46C97Eu, 0x5118FAC5u,
    0x57974FAFu, 0x2AC97C14u, 0x5A88257Bu, 0x27D616C0u, 0x2159A3AAu, 0x5C079011u,
    0x183B622Eu, 0x65655195u, 0x63EAE4FFu, 0x1EB4D744u, 0x6EF58E2Bu, 0x13ABBD90u,
    0x152408FAu, 0x687A3B41u, 0x74CB5B83u, 0x09956838u, 0x0F1ADD52u, 0x7244EEE9u,
    0x0205B786u, 0x7F5B843Du, 0x79D43157u, 0x048A02ECu, 0x70C0348Eu, 0x0D9E0735u,
    0x0B11B25Fu, 0x764F81E4u, 0x060ED88Bu, 0x7B50EB30u, 0x7DDF5E5Au, 0x00816DE1u,
    0x1C300D23u, 0x616E3E98u, 0x67E18BF2u, 0x1ABFB849u, 0x6AFEE126u, 0x17A0D29Du,
    0x112F67F7u, 0x6C71544Cu, 0x284DA673u, 0x551395C8u, 0x539C20A2u, 0x2EC21319u,
    0x5E834A76u, 0x23DD79CDu, 0x2552CCA7u, 0x580CFF1Cu, 0x44BD9FDEu, 0x39E3AC65u,
    0x3F6C190Fu, 0x42322AB4u, 0x327373DBu, 0x4F2D4060u, 0x49A2F50Au, 0x34FCC6B1u,
    0x205B7869u, 0x5D054BD2u, 0x5B8AFEB8u, 0x26D4CD03u, 0x5695946Cu, 0x2BCBA7D7u,
    0x2D4412BDu, 0x501A2106u, 0x4CAB41C4u, 0x31F5727Fu, 0x377AC715u, 0x4A24F4AEu,
    0x3A65ADC1u, 0x473B9E7Au, 0x41B42B10u, 0x3CEA18ABu, 0x78D6EA94u, 0x0588D92Fu,
    0x03076C45u, 0x7E595FFEu, 0x0E180691u, 0x7346352Au, 0x75C98040u, 0x0897B3FBu,
    0x1426D339u, 0x6978E082u, 0x6FF755E8u, 0x12A96653u, 0x62E83F3Cu, 0x1FB60C87u,
    0x1939B9EDu, 0x64678A56u, 0x102DBC34u, 0x6D738F8Fu, 0x6BFC3AE5u, 0x16A2095Eu,
    0x66E35031u, 0x1BBD638Au, 0x1D32D6E0u, 0x606CE55Bu, 0x7CDD8599u, 0x0183B622u,
    0x070C0348u, 0x7A5230F3u, 0x0A13699Cu, 0x774D5A27u, 0x71C2EF4Du, 0x0C9CDCF6u,
    0x48A02EC9u, 0x35FE1D72u, 0x3371A818u, 0x4E2F9BA3u, 0x3E6EC2CCu, 0x4330F177u,
    0x45BF441Du, 0x38E177A6u, 0x24501764u, 0x590E24DFu, 0x5F8191B5u, 0x22DFA20Eu,
    0x529EFB61u, 0x2FC0C8DAu, 0x294F7DB0u, 0x54114E0Bu,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
