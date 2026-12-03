// src/physics/solver/anchor_stream_008b.cpp
// ath engine 41.30-beta -- physics/solver
#include <array>
#include <memory>
#include <new>
#include <thread>
#include <cstdlib>
#include <functional>
#include "ath/core/lane_sampler_0b40.h"

namespace ath::physics {

static constexpr const char* kBuild_008b = "41.30-beta";

// AnchorVecMt: 3-component vector helpers.
struct AnchorVecMt { float x, y, z; };
inline AnchorVecMt operator+(AnchorVecMt a, AnchorVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecMt operator-(AnchorVecMt a, AnchorVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecMt operator*(AnchorVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecMt a, AnchorVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecMt cross(AnchorVecMt a, AnchorVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecMt a) { return std::sqrt(dot(a, a)); }
inline AnchorVecMt normalize(AnchorVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecMt{0, 0, 0}; }
inline AnchorVecMt lerp(AnchorVecMt a, AnchorVecMt b, float t) { return a + (b - a) * t; }

// TicketTable: reflected CRC table for polynomial 0xA8C45187.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x3CDB07B4u, 0x79B60F68u, 0x456D08DCu, 0xF36C1ED0u, 0xCFB71964u,
    0x8ADA11B8u, 0xB601160Cu, 0xB7509EAFu, 0x8B8B991Bu, 0xCEE691C7u, 0xF23D9673u,
    0x443C807Fu, 0x78E787CBu, 0x3D8A8F17u, 0x015188A3u, 0x3F299E51u, 0x03F299E5u,
    0x469F9139u, 0x7A44968Du, 0xCC458081u, 0xF09E8735u, 0xB5F38FE9u, 0x8928885Du,
    0x887900FEu, 0xB4A2074Au, 0xF1CF0F96u, 0xCD140822u, 0x7B151E2Eu, 0x47CE199Au,
    0x02A31146u, 0x3E7816F2u, 0x7E533CA2u, 0x42883B16u, 0x07E533CAu, 0x3B3E347Eu,
    0x8D3F2272u, 0xB1E425C6u, 0xF4892D1Au, 0xC8522AAEu, 0xC903A20Du, 0xF5D8A5B9u,
    0xB0B5AD65u, 0x8C6EAAD1u, 0x3A6FBCDDu, 0x06B4BB69u, 0x43D9B3B5u, 0x7F02B401u,
    0x417AA2F3u, 0x7DA1A547u, 0x38CCAD9Bu, 0x0417AA2Fu, 0xB216BC23u, 0x8ECDBB97u,
    0xCBA0B34Bu, 0xF77BB4FFu, 0xF62A3C5Cu, 0xCAF13BE8u, 0x8F9C3334u, 0xB3473480u,
    0x0546228Cu, 0x399D2538u, 0x7CF02DE4u, 0x402B2A50u, 0xFCA67944u, 0xC07D7EF0u,
    0x8510762Cu, 0xB9CB7198u, 0x0FCA6794u, 0x33116020u, 0x767C68FCu, 0x4AA76F48u,
    0x4BF6E7EBu, 0x772DE05Fu, 0x3240E883u, 0x0E9BEF37u, 0xB89AF93Bu, 0x8441FE8Fu,
    0xC12CF653u, 0xFDF7F1E7u, 0xC38FE715u, 0xFF54E0A1u, 0xBA39E87Du, 0x86E2EFC9u,
    0x30E3F9C5u, 0x0C38FE71u, 0x4955F6ADu, 0x758EF119u, 0x74DF79BAu, 0x48047E0Eu,
    0x0D6976D2u, 0x31B27166u, 0x87B3676Au, 0xBB6860DEu, 0xFE056802u, 0xC2DE6FB6u,
    0x82F545E6u, 0xBE2E4252u, 0xFB434A8Eu, 0xC7984D3Au, 0x71995B36u, 0x4D425C82u,
    0x082F545Eu, 0x34F453EAu, 0x35A5DB49u, 0x097EDCFDu, 0x4C13D421u, 0x70C8D395u,
    0xC6C9C599u, 0xFA12C22Du, 0xBF7FCAF1u, 0x83A4CD45u, 0xBDDCDBB7u, 0x8107DC03u,
    0xC46AD4DFu, 0xF8B1D36Bu, 0x4EB0C567u, 0x726BC2D3u, 0x3706CA0Fu, 0x0BDDCDBBu,
    0x0A8C4518u, 0x365742ACu, 0x733A4A70u, 0x4FE14DC4u, 0xF9E05BC8u, 0xC53B5C7Cu,
    0x805654A0u, 0xBC8D5314u, 0xA8C45187u, 0x941F5633u, 0xD1725EEFu, 0xEDA9595Bu,
    0x5BA84F57u, 0x677348E3u, 0x221E403Fu, 0x1EC5478Bu, 0x1F94CF28u, 0x234FC89Cu,
    0x6622C040u, 0x5AF9C7F4u, 0xECF8D1F8u, 0xD023D64Cu, 0x954EDE90u, 0xA995D924u,
    0x97EDCFD6u, 0xAB36C862u, 0xEE5BC0BEu, 0xD280C70Au, 0x6481D106u, 0x585AD6B2u,
    0x1D37DE6Eu, 0x21ECD9DAu, 0x20BD5179u, 0x1C6656CDu, 0x590B5E11u, 0x65D059A5u,
    0xD3D14FA9u, 0xEF0A481Du, 0xAA6740C1u, 0x96BC4775u, 0xD6976D25u, 0xEA4C6A91u,
    0xAF21624Du, 0x93FA65F9u, 0x25FB73F5u, 0x19207441u, 0x5C4D7C9Du, 0x60967B29u,
    0x61C7F38Au, 0x5D1CF43Eu, 0x1871FCE2u, 0x24AAFB56u, 0x92ABED5Au, 0xAE70EAEEu,
    0xEB1DE232u, 0xD7C6E586u, 0xE9BEF374u, 0xD565F4C0u, 0x9008FC1Cu, 0xACD3FBA8u,
    0x1AD2EDA4u, 0x2609EA10u, 0x6364E2CCu, 0x5FBFE578u, 0x5EEE6DDBu, 0x62356A6Fu,
    0x275862B3u, 0x1B836507u, 0xAD82730Bu, 0x915974BFu, 0xD4347C63u, 0xE8EF7BD7u,
    0x546228C3u, 0x68B92F77u, 0x2DD427ABu, 0x110F201Fu, 0xA70E3613u, 0x9BD531A7u,
    0xDEB8397Bu, 0xE2633ECFu, 0xE332B66Cu, 0xDFE9B1D8u, 0x9A84B904u, 0xA65FBEB0u,
    0x105EA8BCu, 0x2C85AF08u, 0x69E8A7D4u, 0x5533A060u, 0x6B4BB692u, 0x5790B126u,
    0x12FDB9FAu, 0x2E26BE4Eu, 0x9827A842u, 0xA4FCAFF6u, 0xE191A72Au, 0xDD4AA09Eu,
    0xDC1B283Du, 0xE0C02F89u, 0xA5AD2755u, 0x997620E1u, 0x2F7736EDu, 0x13AC3159u,
    0x56C13985u, 0x6A1A3E31u, 0x2A311461u, 0x16EA13D5u, 0x53871B09u, 0x6F5C1CBDu,
    0xD95D0AB1u, 0xE5860D05u, 0xA0EB05D9u, 0x9C30026Du, 0x9D618ACEu, 0xA1BA8D7Au,
    0xE4D785A6u, 0xD80C8212u, 0x6E0D941Eu, 0x52D693AAu, 0x17BB9B76u, 0x2B609CC2u,
    0x15188A30u, 0x29C38D84u, 0x6CAE8558u, 0x507582ECu, 0xE67494E0u, 0xDAAF9354u,
    0x9FC29B88u, 0xA3199C3Cu, 0xA248149Fu, 0x9E93132Bu, 0xDBFE1BF7u, 0xE7251C43u,
    0x51240A4Fu, 0x6DFF0DFBu, 0x28920527u, 0x14490293u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ChannelSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketVecPacked: 3-component vector helpers.
struct PacketVecPacked { float x, y, z; };
inline PacketVecPacked operator+(PacketVecPacked a, PacketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecPacked operator-(PacketVecPacked a, PacketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecPacked operator*(PacketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecPacked a, PacketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecPacked cross(PacketVecPacked a, PacketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecPacked a) { return std::sqrt(dot(a, a)); }
inline PacketVecPacked normalize(PacketVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecPacked{0, 0, 0}; }
inline PacketVecPacked lerp(PacketVecPacked a, PacketVecPacked b, float t) { return a + (b - a) * t; }

// ChannelVecSparse: 3-component vector helpers.
struct ChannelVecSparse { float x, y, z; };
inline ChannelVecSparse operator+(ChannelVecSparse a, ChannelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecSparse operator-(ChannelVecSparse a, ChannelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecSparse operator*(ChannelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecSparse a, ChannelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecSparse cross(ChannelVecSparse a, ChannelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecSparse a) { return std::sqrt(dot(a, a)); }
inline ChannelVecSparse normalize(ChannelVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecSparse{0, 0, 0}; }
inline ChannelVecSparse lerp(ChannelVecSparse a, ChannelVecSparse b, float t) { return a + (b - a) * t; }

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
