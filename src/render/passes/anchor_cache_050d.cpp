// src/render/passes/anchor_cache_050d.cpp
// ath engine 41.30-beta -- render/passes
#include <condition_variable>
#include <algorithm>
#include <mutex>
#include <utility>
#include <memory>
#include <cstring>
#include <cstdint>
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include "ath/ui/fence_stream_07a1.h"
#include "ath/audio/node_registry_0a2e.h"

namespace ath::render {

static constexpr const char* kBuild_050d = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xEC17BC17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6FB4B981u; k = (k << 14) | (k >> 18); k *= 0x5B3F553Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x09CE5C79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6FB4B981u; t = (t << 14) | (t >> 18); t *= 0x5B3F553Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenTable: reflected CRC table for polynomial 0x7D31EF5F.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x3F9653CCu, 0x7F2CA798u, 0x40BAF454u, 0x043A918Fu, 0x3BACC243u,
    0x7B163617u, 0x448065DBu, 0x0875231Eu, 0x37E370D2u, 0x77598486u, 0x48CFD74Au,
    0x0C4FB291u, 0x33D9E15Du, 0x73631509u, 0x4CF546C5u, 0x10EA463Cu, 0x2F7C15F0u,
    0x6FC6E1A4u, 0x5050B268u, 0x14D0D7B3u, 0x2B46847Fu, 0x6BFC702Bu, 0x546A23E7u,
    0x189F6522u, 0x270936EEu, 0x67B3C2BAu, 0x58259176u, 0x1CA5F4ADu, 0x2333A761u,
    0x63895335u, 0x5C1F00F9u, 0x21D48C78u, 0x1E42DFB4u, 0x5EF82BE0u, 0x616E782Cu,
    0x25EE1DF7u, 0x1A784E3Bu, 0x5AC2BA6Fu, 0x6554E9A3u, 0x29A1AF66u, 0x1637FCAAu,
    0x568D08FEu, 0x691B5B32u, 0x2D9B3EE9u, 0x120D6D25u, 0x52B79971u, 0x6D21CABDu,
    0x313ECA44u, 0x0EA89988u, 0x4E126DDCu, 0x71843E10u, 0x35045BCBu, 0x0A920807u,
    0x4A28FC53u, 0x75BEAF9Fu, 0x394BE95Au, 0x06DDBA96u, 0x46674EC2u, 0x79F11D0Eu,
    0x3D7178D5u, 0x02E72B19u, 0x425DDF4Du, 0x7DCB8C81u, 0x43A918F0u, 0x7C3F4B3Cu,
    0x3C85BF68u, 0x0313ECA4u, 0x4793897Fu, 0x7805DAB3u, 0x38BF2EE7u, 0x07297D2Bu,
    0x4BDC3BEEu, 0x744A6822u, 0x34F09C76u, 0x0B66CFBAu, 0x4FE6AA61u, 0x7070F9ADu,
    0x30CA0DF9u, 0x0F5C5E35u, 0x53435ECCu, 0x6CD50D00u, 0x2C6FF954u, 0x13F9AA98u,
    0x5779CF43u, 0x68EF9C8Fu, 0x285568DBu, 0x17C33B17u, 0x5B367DD2u, 0x64A02E1Eu,
    0x241ADA4Au, 0x1B8C8986u, 0x5F0CEC5Du, 0x609ABF91u, 0x20204BC5u, 0x1FB61809u,
    0x627D9488u, 0x5DEBC744u, 0x1D513310u, 0x22C760DCu, 0x66470507u, 0x59D156CBu,
    0x196BA29Fu, 0x26FDF153u, 0x6A08B796u, 0x559EE45Au, 0x1524100Eu, 0x2AB243C2u,
    0x6E322619u, 0x51A475D5u, 0x111E8181u, 0x2E88D24Du, 0x7297D2B4u, 0x4D018178u,
    0x0DBB752Cu, 0x322D26E0u, 0x76AD433Bu, 0x493B10F7u, 0x0981E4A3u, 0x3617B76Fu,
    0x7AE2F1AAu, 0x4574A266u, 0x05CE5632u, 0x3A5805FEu, 0x7ED86025u, 0x414E33E9u,
    0x01F4C7BDu, 0x3E629471u, 0x7D31EF5Fu, 0x42A7BC93u, 0x021D48C7u, 0x3D8B1B0Bu,
    0x790B7ED0u, 0x469D2D1Cu, 0x0627D948u, 0x39B18A84u, 0x7544CC41u, 0x4AD29F8Du,
    0x0A686BD9u, 0x35FE3815u, 0x717E5DCEu, 0x4EE80E02u, 0x0E52FA56u, 0x31C4A99Au,
    0x6DDBA963u, 0x524DFAAFu, 0x12F70EFBu, 0x2D615D37u, 0x69E138ECu, 0x56776B20u,
    0x16CD9F74u, 0x295BCCB8u, 0x65AE8A7Du, 0x5A38D9B1u, 0x1A822DE5u, 0x25147E29u,
    0x61941BF2u, 0x5E02483Eu, 0x1EB8BC6Au, 0x212EEFA6u, 0x5CE56327u, 0x637330EBu,
    0x23C9C4BFu, 0x1C5F9773u, 0x58DFF2A8u, 0x6749A164u, 0x27F35530u, 0x186506FCu,
    0x54904039u, 0x6B0613F5u, 0x2BBCE7A1u, 0x142AB46Du, 0x50AAD1B6u, 0x6F3C827Au,
    0x2F86762Eu, 0x101025E2u, 0x4C0F251Bu, 0x739976D7u, 0x33238283u, 0x0CB5D14Fu,
    0x4835B494u, 0x77A3E758u, 0x3719130Cu, 0x088F40C0u, 0x447A0605u, 0x7BEC55C9u,
    0x3B56A19Du, 0x04C0F251u, 0x4040978Au, 0x7FD6C446u, 0x3F6C3012u, 0x00FA63DEu,
    0x3E98F7AFu, 0x010EA463u, 0x41B45037u, 0x7E2203FBu, 0x3AA26620u, 0x053435ECu,
    0x458EC1B8u, 0x7A189274u, 0x36EDD4B1u, 0x097B877Du, 0x49C17329u, 0x765720E5u,
    0x32D7453Eu, 0x0D4116F2u, 0x4DFBE2A6u, 0x726DB16Au, 0x2E72B193u, 0x11E4E25Fu,
    0x515E160Bu, 0x6EC845C7u, 0x2A48201Cu, 0x15DE73D0u, 0x55648784u, 0x6AF2D448u,
    0x2607928Du, 0x1991C141u, 0x592B3515u, 0x66BD66D9u, 0x223D0302u, 0x1DAB50CEu,
    0x5D11A49Au, 0x6287F756u, 0x1F4C7BD7u, 0x20DA281Bu, 0x6060DC4Fu, 0x5FF68F83u,
    0x1B76EA58u, 0x24E0B994u, 0x645A4DC0u, 0x5BCC1E0Cu, 0x173958C9u, 0x28AF0B05u,
    0x6815FF51u, 0x5783AC9Du, 0x1303C946u, 0x2C959A8Au, 0x6C2F6EDEu, 0x53B93D12u,
    0x0FA63DEBu, 0x30306E27u, 0x708A9A73u, 0x4F1CC9BFu, 0x0B9CAC64u, 0x340AFFA8u,
    0x74B00BFCu, 0x4B265830u, 0x07D31EF5u, 0x38454D39u, 0x78FFB96Du, 0x4769EAA1u,
    0x03E98F7Au, 0x3C7FDCB6u, 0x7CC528E2u, 0x43537B2Eu,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenVecLite: 3-component vector helpers.
struct TokenVecLite { float x, y, z; };
inline TokenVecLite operator+(TokenVecLite a, TokenVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLite operator-(TokenVecLite a, TokenVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLite operator*(TokenVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLite a, TokenVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLite cross(TokenVecLite a, TokenVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLite a) { return std::sqrt(dot(a, a)); }
inline TokenVecLite normalize(TokenVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVecLite{0, 0, 0}; }
inline TokenVecLite lerp(TokenVecLite a, TokenVecLite b, float t) { return a + (b - a) * t; }

// FenceTable: reflected CRC table for polynomial 0xDDCBF337.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0xAA5BCCE0u, 0xEF207FAFu, 0x457BB34Fu, 0x65D71931u, 0xCF8CD5D1u,
    0x8AF7669Eu, 0x20ACAA7Eu, 0xCBAE3262u, 0x61F5FE82u, 0x248E4DCDu, 0x8ED5812Du,
    0xAE792B53u, 0x0422E7B3u, 0x415954FCu, 0xEB02981Cu, 0x2CCB82ABu, 0x86904E4Bu,
    0xC3EBFD04u, 0x69B031E4u, 0x491C9B9Au, 0xE347577Au, 0xA63CE435u, 0x0C6728D5u,
    0xE765B0C9u, 0x4D3E7C29u, 0x0845CF66u, 0xA21E0386u, 0x82B2A9F8u, 0x28E96518u,
    0x6D92D657u, 0xC7C91AB7u, 0x59970556u, 0xF3CCC9B6u, 0xB6B77AF9u, 0x1CECB619u,
    0x3C401C67u, 0x961BD087u, 0xD36063C8u, 0x793BAF28u, 0x92393734u, 0x3862FBD4u,
    0x7D19489Bu, 0xD742847Bu, 0xF7EE2E05u, 0x5DB5E2E5u, 0x18CE51AAu, 0xB2959D4Au,
    0x755C87FDu, 0xDF074B1Du, 0x9A7CF852u, 0x302734B2u, 0x108B9ECCu, 0xBAD0522Cu,
    0xFFABE163u, 0x55F02D83u, 0xBEF2B59Fu, 0x14A9797Fu, 0x51D2CA30u, 0xFB8906D0u,
    0xDB25ACAEu, 0x717E604Eu, 0x3405D301u, 0x9E5E1FE1u, 0xB32E0AACu, 0x1975C64Cu,
    0x5C0E7503u, 0xF655B9E3u, 0xD6F9139Du, 0x7CA2DF7Du, 0x39D96C32u, 0x9382A0D2u,
    0x788038CEu, 0xD2DBF42Eu, 0x97A04761u, 0x3DFB8B81u, 0x1D5721FFu, 0xB70CED1Fu,
    0xF2775E50u, 0x582C92B0u, 0x9FE58807u, 0x35BE44E7u, 0x70C5F7A8u, 0xDA9E3B48u,
    0xFA329136u, 0x50695DD6u, 0x1512EE99u, 0xBF492279u, 0x544BBA65u, 0xFE107685u,
    0xBB6BC5CAu, 0x1130092Au, 0x319CA354u, 0x9BC76FB4u, 0xDEBCDCFBu, 0x74E7101Bu,
    0xEAB90FFAu, 0x40E2C31Au, 0x05997055u, 0xAFC2BCB5u, 0x8F6E16CBu, 0x2535DA2Bu,
    0x604E6964u, 0xCA15A584u, 0x21173D98u, 0x8B4CF178u, 0xCE374237u, 0x646C8ED7u,
    0x44C024A9u, 0xEE9BE849u, 0xABE05B06u, 0x01BB97E6u, 0xC6728D51u, 0x6C2941B1u,
    0x2952F2FEu, 0x83093E1Eu, 0xA3A59460u, 0x09FE5880u, 0x4C85EBCFu, 0xE6DE272Fu,
    0x0DDCBF33u, 0xA78773D3u, 0xE2FCC09Cu, 0x48A70C7Cu, 0x680BA602u, 0xC2506AE2u,
    0x872BD9ADu, 0x2D70154Du, 0xDDCBF337u, 0x77903FD7u, 0x32EB8C98u, 0x98B04078u,
    0xB81CEA06u, 0x124726E6u, 0x573C95A9u, 0xFD675949u, 0x1665C155u, 0xBC3E0DB5u,
    0xF945BEFAu, 0x531E721Au, 0x73B2D864u, 0xD9E91484u, 0x9C92A7CBu, 0x36C96B2Bu,
    0xF100719Cu, 0x5B5BBD7Cu, 0x1E200E33u, 0xB47BC2D3u, 0x94D768ADu, 0x3E8CA44Du,
    0x7BF71702u, 0xD1ACDBE2u, 0x3AAE43FEu, 0x90F58F1Eu, 0xD58E3C51u, 0x7FD5F0B1u,
    0x5F795ACFu, 0xF522962Fu, 0xB0592560u, 0x1A02E980u, 0x845CF661u, 0x2E073A81u,
    0x6B7C89CEu, 0xC127452Eu, 0xE18BEF50u, 0x4BD023B0u, 0x0EAB90FFu, 0xA4F05C1Fu,
    0x4FF2C403u, 0xE5A908E3u, 0xA0D2BBACu, 0x0A89774Cu, 0x2A25DD32u, 0x807E11D2u,
    0xC505A29Du, 0x6F5E6E7Du, 0xA89774CAu, 0x02CCB82Au, 0x47B70B65u, 0xEDECC785u,
    0xCD406DFBu, 0x671BA11Bu, 0x22601254u, 0x883BDEB4u, 0x633946A8u, 0xC9628A48u,
    0x8C193907u, 0x2642F5E7u, 0x06EE5F99u, 0xACB59379u, 0xE9CE2036u, 0x4395ECD6u,
    0x6EE5F99Bu, 0xC4BE357Bu, 0x81C58634u, 0x2B9E4AD4u, 0x0B32E0AAu, 0xA1692C4Au,
    0xE4129F05u, 0x4E4953E5u, 0xA54BCBF9u, 0x0F100719u, 0x4A6BB456u, 0xE03078B6u,
    0xC09CD2C8u, 0x6AC71E28u, 0x2FBCAD67u, 0x85E76187u, 0x422E7B30u, 0xE875B7D0u,
    0xAD0E049Fu, 0x0755C87Fu, 0x27F96201u, 0x8DA2AEE1u, 0xC8D91DAEu, 0x6282D14Eu,
    0x89804952u, 0x23DB85B2u, 0x66A036FDu, 0xCCFBFA1Du, 0xEC575063u, 0x460C9C83u,
    0x03772FCCu, 0xA92CE32Cu, 0x3772FCCDu, 0x9D29302Du, 0xD8528362u, 0x72094F82u,
    0x52A5E5FCu, 0xF8FE291Cu, 0xBD859A53u, 0x17DE56B3u, 0xFCDCCEAFu, 0x5687024Fu,
    0x13FCB100u, 0xB9A77DE0u, 0x990BD79Eu, 0x33501B7Eu, 0x762BA831u, 0xDC7064D1u,
    0x1BB97E66u, 0xB1E2B286u, 0xF49901C9u, 0x5EC2CD29u, 0x7E6E6757u, 0xD435ABB7u,
    0x914E18F8u, 0x3B15D418u, 0xD0174C04u, 0x7A4C80E4u, 0x3F3733ABu, 0x956CFF4Bu,
    0xB5C05535u, 0x1F9B99D5u, 0x5AE02A9Au, 0xF0BBE67Au,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// BatchVecOrdered: 3-component vector helpers.
struct BatchVecOrdered { float x, y, z; };
inline BatchVecOrdered operator+(BatchVecOrdered a, BatchVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecOrdered operator-(BatchVecOrdered a, BatchVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecOrdered operator*(BatchVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecOrdered a, BatchVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecOrdered cross(BatchVecOrdered a, BatchVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BatchVecOrdered normalize(BatchVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecOrdered{0, 0, 0}; }
inline BatchVecOrdered lerp(BatchVecOrdered a, BatchVecOrdered b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x4B3244A8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A463D31u; k = (k << 15) | (k >> 17); k *= 0xB458DC75u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1DEABFA5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A463D31u; t = (t << 15) | (t >> 17); t *= 0xB458DC75u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
