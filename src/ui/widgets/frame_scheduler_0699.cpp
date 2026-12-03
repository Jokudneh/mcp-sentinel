// src/ui/widgets/frame_scheduler_0699.cpp
// ath engine 41.30-beta -- ui/widgets
#include <functional>
#include <thread>
#include <array>
#include <cstdint>
#include <string>
#include <cmath>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "ath/net/handle_tracker_007c.h"

namespace ath::ui {

static constexpr const char* kBuild_0699 = "41.30-beta";

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 2.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// EntryTablePacked: reflected CRC table for polynomial 0xE2FCCE87.
static const uint32_t kEntryTablePacked[256] = {
    0x00000000u, 0x26AEA0D6u, 0x4D5D41ACu, 0x6BF3E17Au, 0x9ABA8358u, 0xBC14238Eu,
    0xD7E7C2F4u, 0xF1496222u, 0xF08C9BBFu, 0xD6223B69u, 0xBDD1DA13u, 0x9B7F7AC5u,
    0x6A3618E7u, 0x4C98B831u, 0x276B594Bu, 0x01C5F99Du, 0x24E0AA71u, 0x024E0AA7u,
    0x69BDEBDDu, 0x4F134B0Bu, 0xBE5A2929u, 0x98F489FFu, 0xF3076885u, 0xD5A9C853u,
    0xD46C31CEu, 0xF2C29118u, 0x99317062u, 0xBF9FD0B4u, 0x4ED6B296u, 0x68781240u,
    0x038BF33Au, 0x252553ECu, 0x49C154E2u, 0x6F6FF434u, 0x049C154Eu, 0x2232B598u,
    0xD37BD7BAu, 0xF5D5776Cu, 0x9E269616u, 0xB88836C0u, 0xB94DCF5Du, 0x9FE36F8Bu,
    0xF4108EF1u, 0xD2BE2E27u, 0x23F74C05u, 0x0559ECD3u, 0x6EAA0DA9u, 0x4804AD7Fu,
    0x6D21FE93u, 0x4B8F5E45u, 0x207CBF3Fu, 0x06D21FE9u, 0xF79B7DCBu, 0xD135DD1Du,
    0xBAC63C67u, 0x9C689CB1u, 0x9DAD652Cu, 0xBB03C5FAu, 0xD0F02480u, 0xF65E8456u,
    0x0717E674u, 0x21B946A2u, 0x4A4AA7D8u, 0x6CE4070Eu, 0x9382A9C4u, 0xB52C0912u,
    0xDEDFE868u, 0xF87148BEu, 0x09382A9Cu, 0x2F968A4Au, 0x44656B30u, 0x62CBCBE6u,
    0x630E327Bu, 0x45A092ADu, 0x2E5373D7u, 0x08FDD301u, 0xF9B4B123u, 0xDF1A11F5u,
    0xB4E9F08Fu, 0x92475059u, 0xB76203B5u, 0x91CCA363u, 0xFA3F4219u, 0xDC91E2CFu,
    0x2DD880EDu, 0x0B76203Bu, 0x6085C141u, 0x462B6197u, 0x47EE980Au, 0x614038DCu,
    0x0AB3D9A6u, 0x2C1D7970u, 0xDD541B52u, 0xFBFABB84u, 0x90095AFEu, 0xB6A7FA28u,
    0xDA43FD26u, 0xFCED5DF0u, 0x971EBC8Au, 0xB1B01C5Cu, 0x40F97E7Eu, 0x6657DEA8u,
    0x0DA43FD2u, 0x2B0A9F04u, 0x2ACF6699u, 0x0C61C64Fu, 0x67922735u, 0x413C87E3u,
    0xB075E5C1u, 0x96DB4517u, 0xFD28A46Du, 0xDB8604BBu, 0xFEA35757u, 0xD80DF781u,
    0xB3FE16FBu, 0x9550B62Du, 0x6419D40Fu, 0x42B774D9u, 0x294495A3u, 0x0FEA3575u,
    0x0E2FCCE8u, 0x28816C3Eu, 0x43728D44u, 0x65DC2D92u, 0x94954FB0u, 0xB23BEF66u,
    0xD9C80E1Cu, 0xFF66AECAu, 0xE2FCCE87u, 0xC4526E51u, 0xAFA18F2Bu, 0x890F2FFDu,
    0x78464DDFu, 0x5EE8ED09u, 0x351B0C73u, 0x13B5ACA5u, 0x12705538u, 0x34DEF5EEu,
    0x5F2D1494u, 0x7983B442u, 0x88CAD660u, 0xAE6476B6u, 0xC59797CCu, 0xE339371Au,
    0xC61C64F6u, 0xE0B2C420u, 0x8B41255Au, 0xADEF858Cu, 0x5CA6E7AEu, 0x7A084778u,
    0x11FBA602u, 0x375506D4u, 0x3690FF49u, 0x103E5F9Fu, 0x7BCDBEE5u, 0x5D631E33u,
    0xAC2A7C11u, 0x8A84DCC7u, 0xE1773DBDu, 0xC7D99D6Bu, 0xAB3D9A65u, 0x8D933AB3u,
    0xE660DBC9u, 0xC0CE7B1Fu, 0x3187193Du, 0x1729B9EBu, 0x7CDA5891u, 0x5A74F847u,
    0x5BB101DAu, 0x7D1FA10Cu, 0x16EC4076u, 0x3042E0A0u, 0xC10B8282u, 0xE7A52254u,
    0x8C56C32Eu, 0xAAF863F8u, 0x8FDD3014u, 0xA97390C2u, 0xC28071B8u, 0xE42ED16Eu,
    0x1567B34Cu, 0x33C9139Au, 0x583AF2E0u, 0x7E945236u, 0x7F51ABABu, 0x59FF0B7Du,
    0x320CEA07u, 0x14A24AD1u, 0xE5EB28F3u, 0xC3458825u, 0xA8B6695Fu, 0x8E18C989u,
    0x717E6743u, 0x57D0C795u, 0x3C2326EFu, 0x1A8D8639u, 0xEBC4E41Bu, 0xCD6A44CDu,
    0xA699A5B7u, 0x80370561u, 0x81F2FCFCu, 0xA75C5C2Au, 0xCCAFBD50u, 0xEA011D86u,
    0x1B487FA4u, 0x3DE6DF72u, 0x56153E08u, 0x70BB9EDEu, 0x559ECD32u, 0x73306DE4u,
    0x18C38C9Eu, 0x3E6D2C48u, 0xCF244E6Au, 0xE98AEEBCu, 0x82790FC6u, 0xA4D7AF10u,
    0xA512568Du, 0x83BCF65Bu, 0xE84F1721u, 0xCEE1B7F7u, 0x3FA8D5D5u, 0x19067503u,
    0x72F59479u, 0x545B34AFu, 0x38BF33A1u, 0x1E119377u, 0x75E2720Du, 0x534CD2DBu,
    0xA205B0F9u, 0x84AB102Fu, 0xEF58F155u, 0xC9F65183u, 0xC833A81Eu, 0xEE9D08C8u,
    0x856EE9B2u, 0xA3C04964u, 0x52892B46u, 0x74278B90u, 0x1FD46AEAu, 0x397ACA3Cu,
    0x1C5F99D0u, 0x3AF13906u, 0x5102D87Cu, 0x77AC78AAu, 0x86E51A88u, 0xA04BBA5Eu,
    0xCBB85B24u, 0xED16FBF2u, 0xECD3026Fu, 0xCA7DA2B9u, 0xA18E43C3u, 0x8720E315u,
    0x76698137u, 0x50C721E1u, 0x3B34C09Bu, 0x1D9A604Du,
};
inline uint32_t crcEntryTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
