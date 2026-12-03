// src/core/log/bucket_grid_03d1.cpp
// ath engine 41.30-beta -- core/log
#include <cstdint>
#include <thread>
#include <functional>
#include <utility>
#include <array>
#include <cmath>
#include <algorithm>
#include "ath/core/island_tree_0e10.h"
#include "ath/render/replica_heap_0833.h"

namespace ath::core {

static constexpr const char* kBuild_03d1 = "41.30-beta";

// ProbeSinkShared: ring of formatted log records; oldest overwritten when full.
class ProbeSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileSinkFast: ring of formatted log records; oldest overwritten when full.
class TileSinkFast {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerTable: reflected CRC table for polynomial 0x95BCA5A7.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x7E7B64D3u, 0xFCF6C9A6u, 0x828DAD75u, 0xD294D803u, 0xACEFBCD0u,
    0x2E6211A5u, 0x50197576u, 0x8E50FB49u, 0xF02B9F9Au, 0x72A632EFu, 0x0CDD563Cu,
    0x5CC4234Au, 0x22BF4799u, 0xA032EAECu, 0xDE498E3Fu, 0x37D8BDDDu, 0x49A3D90Eu,
    0xCB2E747Bu, 0xB55510A8u, 0xE54C65DEu, 0x9B37010Du, 0x19BAAC78u, 0x67C1C8ABu,
    0xB9884694u, 0xC7F32247u, 0x457E8F32u, 0x3B05EBE1u, 0x6B1C9E97u, 0x1567FA44u,
    0x97EA5731u, 0xE99133E2u, 0x6FB17BBAu, 0x11CA1F69u, 0x9347B21Cu, 0xED3CD6CFu,
    0xBD25A3B9u, 0xC35EC76Au, 0x41D36A1Fu, 0x3FA80ECCu, 0xE1E180F3u, 0x9F9AE420u,
    0x1D174955u, 0x636C2D86u, 0x337558F0u, 0x4D0E3C23u, 0xCF839156u, 0xB1F8F585u,
    0x5869C667u, 0x2612A2B4u, 0xA49F0FC1u, 0xDAE46B12u, 0x8AFD1E64u, 0xF4867AB7u,
    0x760BD7C2u, 0x0870B311u, 0xD6393D2Eu, 0xA84259FDu, 0x2ACFF488u, 0x54B4905Bu,
    0x04ADE52Du, 0x7AD681FEu, 0xF85B2C8Bu, 0x86204858u, 0xDF62F774u, 0xA11993A7u,
    0x23943ED2u, 0x5DEF5A01u, 0x0DF62F77u, 0x738D4BA4u, 0xF100E6D1u, 0x8F7B8202u,
    0x51320C3Du, 0x2F4968EEu, 0xADC4C59Bu, 0xD3BFA148u, 0x83A6D43Eu, 0xFDDDB0EDu,
    0x7F501D98u, 0x012B794Bu, 0xE8BA4AA9u, 0x96C12E7Au, 0x144C830Fu, 0x6A37E7DCu,
    0x3A2E92AAu, 0x4455F679u, 0xC6D85B0Cu, 0xB8A33FDFu, 0x66EAB1E0u, 0x1891D533u,
    0x9A1C7846u, 0xE4671C95u, 0xB47E69E3u, 0xCA050D30u, 0x4888A045u, 0x36F3C496u,
    0xB0D38CCEu, 0xCEA8E81Du, 0x4C254568u, 0x325E21BBu, 0x624754CDu, 0x1C3C301Eu,
    0x9EB19D6Bu, 0xE0CAF9B8u, 0x3E837787u, 0x40F81354u, 0xC275BE21u, 0xBC0EDAF2u,
    0xEC17AF84u, 0x926CCB57u, 0x10E16622u, 0x6E9A02F1u, 0x870B3113u, 0xF97055C0u,
    0x7BFDF8B5u, 0x05869C66u, 0x559FE910u, 0x2BE48DC3u, 0xA96920B6u, 0xD7124465u,
    0x095BCA5Au, 0x7720AE89u, 0xF5AD03FCu, 0x8BD6672Fu, 0xDBCF1259u, 0xA5B4768Au,
    0x2739DBFFu, 0x5942BF2Cu, 0x95BCA5A7u, 0xEBC7C174u, 0x694A6C01u, 0x173108D2u,
    0x47287DA4u, 0x39531977u, 0xBBDEB402u, 0xC5A5D0D1u, 0x1BEC5EEEu, 0x65973A3Du,
    0xE71A9748u, 0x9961F39Bu, 0xC97886EDu, 0xB703E23Eu, 0x358E4F4Bu, 0x4BF52B98u,
    0xA264187Au, 0xDC1F7CA9u, 0x5E92D1DCu, 0x20E9B50Fu, 0x70F0C079u, 0x0E8BA4AAu,
    0x8C0609DFu, 0xF27D6D0Cu, 0x2C34E333u, 0x524F87E0u, 0xD0C22A95u, 0xAEB94E46u,
    0xFEA03B30u, 0x80DB5FE3u, 0x0256F296u, 0x7C2D9645u, 0xFA0DDE1Du, 0x8476BACEu,
    0x06FB17BBu, 0x78807368u, 0x2899061Eu, 0x56E262CDu, 0xD46FCFB8u, 0xAA14AB6Bu,
    0x745D2554u, 0x0A264187u, 0x88ABECF2u, 0xF6D08821u, 0xA6C9FD57u, 0xD8B29984u,
    0x5A3F34F1u, 0x24445022u, 0xCDD563C0u, 0xB3AE0713u, 0x3123AA66u, 0x4F58CEB5u,
    0x1F41BBC3u, 0x613ADF10u, 0xE3B77265u, 0x9DCC16B6u, 0x43859889u, 0x3DFEFC5Au,
    0xBF73512Fu, 0xC10835FCu, 0x9111408Au, 0xEF6A2459u, 0x6DE7892Cu, 0x139CEDFFu,
    0x4ADE52D3u, 0x34A53600u, 0xB6289B75u, 0xC853FFA6u, 0x984A8AD0u, 0xE631EE03u,
    0x64BC4376u, 0x1AC727A5u, 0xC48EA99Au, 0xBAF5CD49u, 0x3878603Cu, 0x460304EFu,
    0x161A7199u, 0x6861154Au, 0xEAECB83Fu, 0x9497DCECu, 0x7D06EF0Eu, 0x037D8BDDu,
    0x81F026A8u, 0xFF8B427Bu, 0xAF92370Du, 0xD1E953DEu, 0x5364FEABu, 0x2D1F9A78u,
    0xF3561447u, 0x8D2D7094u, 0x0FA0DDE1u, 0x71DBB932u, 0x21C2CC44u, 0x5FB9A897u,
    0xDD3405E2u, 0xA34F6131u, 0x256F2969u, 0x5B144DBAu, 0xD999E0CFu, 0xA7E2841Cu,
    0xF7FBF16Au, 0x898095B9u, 0x0B0D38CCu, 0x75765C1Fu, 0xAB3FD220u, 0xD544B6F3u,
    0x57C91B86u, 0x29B27F55u, 0x79AB0A23u, 0x07D06EF0u, 0x855DC385u, 0xFB26A756u,
    0x12B794B4u, 0x6CCCF067u, 0xEE415D12u, 0x903A39C1u, 0xC0234CB7u, 0xBE582864u,
    0x3CD58511u, 0x42AEE1C2u, 0x9CE76FFDu, 0xE29C0B2Eu, 0x6011A65Bu, 0x1E6AC288u,
    0x4E73B7FEu, 0x3008D32Du, 0xB2857E58u, 0xCCFE1A8Bu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
