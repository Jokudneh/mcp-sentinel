// src/render/resources/region_heap_02b8.inl
// ath engine 41.30-beta -- render/resources
#include <vector>
#include <thread>
#include <memory>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <cstddef>
#include <array>
#include "ath/net/tile_resolver_0c19.h"

namespace ath::render {

static constexpr const char* kBuild_02b8 = "41.30-beta";

// FenceTable: reflected CRC table for polynomial 0xCAEC6AD3.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x8A6C6787u, 0x81001AA9u, 0x0B6C7D2Eu, 0x97D8E0F5u, 0x1DB48772u,
    0x16D8FA5Cu, 0x9CB49DDBu, 0xBA69144Du, 0x300573CAu, 0x3B690EE4u, 0xB1056963u,
    0x2DB1F4B8u, 0xA7DD933Fu, 0xACB1EE11u, 0x26DD8996u, 0xE10AFD3Du, 0x6B669ABAu,
    0x600AE794u, 0xEA668013u, 0x76D21DC8u, 0xFCBE7A4Fu, 0xF7D20761u, 0x7DBE60E6u,
    0x5B63E970u, 0xD10F8EF7u, 0xDA63F3D9u, 0x500F945Eu, 0xCCBB0985u, 0x46D76E02u,
    0x4DBB132Cu, 0xC7D774ABu, 0x57CD2FDDu, 0xDDA1485Au, 0xD6CD3574u, 0x5CA152F3u,
    0xC015CF28u, 0x4A79A8AFu, 0x4115D581u, 0xCB79B206u, 0xEDA43B90u, 0x67C85C17u,
    0x6CA42139u, 0xE6C846BEu, 0x7A7CDB65u, 0xF010BCE2u, 0xFB7CC1CCu, 0x7110A64Bu,
    0xB6C7D2E0u, 0x3CABB567u, 0x37C7C849u, 0xBDABAFCEu, 0x211F3215u, 0xAB735592u,
    0xA01F28BCu, 0x2A734F3Bu, 0x0CAEC6ADu, 0x86C2A12Au, 0x8DAEDC04u, 0x07C2BB83u,
    0x9B762658u, 0x111A41DFu, 0x1A763CF1u, 0x901A5B76u, 0xAF9A5FBAu, 0x25F6383Du,
    0x2E9A4513u, 0xA4F62294u, 0x3842BF4Fu, 0xB22ED8C8u, 0xB942A5E6u, 0x332EC261u,
    0x15F34BF7u, 0x9F9F2C70u, 0x94F3515Eu, 0x1E9F36D9u, 0x822BAB02u, 0x0847CC85u,
    0x032BB1ABu, 0x8947D62Cu, 0x4E90A287u, 0xC4FCC500u, 0xCF90B82Eu, 0x45FCDFA9u,
    0xD9484272u, 0x532425F5u, 0x584858DBu, 0xD2243F5Cu, 0xF4F9B6CAu, 0x7E95D14Du,
    0x75F9AC63u, 0xFF95CBE4u, 0x6321563Fu, 0xE94D31B8u, 0xE2214C96u, 0x684D2B11u,
    0xF8577067u, 0x723B17E0u, 0x79576ACEu, 0xF33B0D49u, 0x6F8F9092u, 0xE5E3F715u,
    0xEE8F8A3Bu, 0x64E3EDBCu, 0x423E642Au, 0xC85203ADu, 0xC33E7E83u, 0x49521904u,
    0xD5E684DFu, 0x5F8AE358u, 0x54E69E76u, 0xDE8AF9F1u, 0x195D8D5Au, 0x9331EADDu,
    0x985D97F3u, 0x1231F074u, 0x8E856DAFu, 0x04E90A28u, 0x0F857706u, 0x85E91081u,
    0xA3349917u, 0x2958FE90u, 0x223483BEu, 0xA858E439u, 0x34EC79E2u, 0xBE801E65u,
    0xB5EC634Bu, 0x3F8004CCu, 0xCAEC6AD3u, 0x40800D54u, 0x4BEC707Au, 0xC18017FDu,
    0x5D348A26u, 0xD758EDA1u, 0xDC34908Fu, 0x5658F708u, 0x70857E9Eu, 0xFAE91919u,
    0xF1856437u, 0x7BE903B0u, 0xE75D9E6Bu, 0x6D31F9ECu, 0x665D84C2u, 0xEC31E345u,
    0x2BE697EEu, 0xA18AF069u, 0xAAE68D47u, 0x208AEAC0u, 0xBC3E771Bu, 0x3652109Cu,
    0x3D3E6DB2u, 0xB7520A35u, 0x918F83A3u, 0x1BE3E424u, 0x108F990Au, 0x9AE3FE8Du,
    0x06576356u, 0x8C3B04D1u, 0x875779FFu, 0x0D3B1E78u, 0x9D21450Eu, 0x174D2289u,
    0x1C215FA7u, 0x964D3820u, 0x0AF9A5FBu, 0x8095C27Cu, 0x8BF9BF52u, 0x0195D8D5u,
    0x27485143u, 0xAD2436C4u, 0xA6484BEAu, 0x2C242C6Du, 0xB090B1B6u, 0x3AFCD631u,
    0x3190AB1Fu, 0xBBFCCC98u, 0x7C2BB833u, 0xF647DFB4u, 0xFD2BA29Au, 0x7747C51Du,
    0xEBF358C6u, 0x619F3F41u, 0x6AF3426Fu, 0xE09F25E8u, 0xC642AC7Eu, 0x4C2ECBF9u,
    0x4742B6D7u, 0xCD2ED150u, 0x519A4C8Bu, 0xDBF62B0Cu, 0xD09A5622u, 0x5AF631A5u,
    0x65763569u, 0xEF1A52EEu, 0xE4762FC0u, 0x6E1A4847u, 0xF2AED59Cu, 0x78C2B21Bu,
    0x73AECF35u, 0xF9C2A8B2u, 0xDF1F2124u, 0x557346A3u, 0x5E1F3B8Du, 0xD4735C0Au,
    0x48C7C1D1u, 0xC2ABA656u, 0xC9C7DB78u, 0x43ABBCFFu, 0x847CC854u, 0x0E10AFD3u,
    0x057CD2FDu, 0x8F10B57Au, 0x13A428A1u, 0x99C84F26u, 0x92A43208u, 0x18C8558Fu,
    0x3E15DC19u, 0xB479BB9Eu, 0xBF15C6B0u, 0x3579A137u, 0xA9CD3CECu, 0x23A15B6Bu,
    0x28CD2645u, 0xA2A141C2u, 0x32BB1AB4u, 0xB8D77D33u, 0xB3BB001Du, 0x39D7679Au,
    0xA563FA41u, 0x2F0F9DC6u, 0x2463E0E8u, 0xAE0F876Fu, 0x88D20EF9u, 0x02BE697Eu,
    0x09D21450u, 0x83BE73D7u, 0x1F0AEE0Cu, 0x9566898Bu, 0x9E0AF4A5u, 0x14669322u,
    0xD3B1E789u, 0x59DD800Eu, 0x52B1FD20u, 0xD8DD9AA7u, 0x4469077Cu, 0xCE0560FBu,
    0xC5691DD5u, 0x4F057A52u, 0x69D8F3C4u, 0xE3B49443u, 0xE8D8E96Du, 0x62B48EEAu,
    0xFE001331u, 0x746C74B6u, 0x7F000998u, 0xF56C6E1Fu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSocketMixStable(const void* data, size_t n, uint32_t seed = 0x7CFEFCA0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA67276A5u; k = (k << 13) | (k >> 19); k *= 0xA1E717F7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFCD4C746u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA67276A5u; t = (t << 13) | (t >> 19); t *= 0xA1E717F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellState : uint16_t {
    Predicted = 0,
    Sleeping = 1,
    Acked = 4,
    Duplicate = 3,
    Open = 16,
    Static = 5,
    Ordered = 6,
    Faded = 14,
    Dynamic = 8,
    Staged = 9,
    Visible = 10,
    OneShot = 44,
    Reliable = 48,
    Stalled = 13,
    Resolved = 56,
    Lost = 60,
    Resident = 17,
    Idle = 18,
    Ducked = 19,
    Sequenced = 20,
    None = 21,
    Sensor = 22,
    Draining = 23,
    Queued = 46,
    Closed = 49
};
inline const char* toString(CellState v) {
    switch (v) {
        case CellState::Predicted: return "Predicted";
        case CellState::Sleeping: return "Sleeping";
        case CellState::Acked: return "Acked";
        case CellState::Duplicate: return "Duplicate";
        case CellState::Open: return "Open";
        case CellState::Static: return "Static";
        case CellState::Ordered: return "Ordered";
        case CellState::Faded: return "Faded";
        case CellState::Dynamic: return "Dynamic";
        case CellState::Staged: return "Staged";
        case CellState::Visible: return "Visible";
        case CellState::OneShot: return "OneShot";
        case CellState::Reliable: return "Reliable";
        case CellState::Stalled: return "Stalled";
        case CellState::Resolved: return "Resolved";
        case CellState::Lost: return "Lost";
        case CellState::Resident: return "Resident";
        case CellState::Idle: return "Idle";
        case CellState::Ducked: return "Ducked";
        case CellState::Sequenced: return "Sequenced";
        case CellState::None: return "None";
        case CellState::Sensor: return "Sensor";
        case CellState::Draining: return "Draining";
        case CellState::Queued: return "Queued";
        case CellState::Closed: return "Closed";
    }
    return "?";
}

} // namespace ath::render
