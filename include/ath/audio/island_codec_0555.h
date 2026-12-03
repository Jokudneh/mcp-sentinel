// include/ath/audio/island_codec_0555.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <atomic>
#include <array>
#include <new>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include "ath/audio/input_queue_051e.h"
#include "ath/audio/socket_ring_0f43.h"

namespace ath::audio {

static constexpr const char* kBuild_0555 = "41.30-beta";

// TileTableLinear: reflected CRC table for polynomial 0x508145CB.
static const uint32_t kTileTableLinear[256] = {
    0x00000000u, 0x04EB13C0u, 0x09D62780u, 0x0D3D3440u, 0x13AC4F00u, 0x17475CC0u,
    0x1A7A6880u, 0x1E917B40u, 0x27589E00u, 0x23B38DC0u, 0x2E8EB980u, 0x2A65AA40u,
    0x34F4D100u, 0x301FC2C0u, 0x3D22F680u, 0x39C9E540u, 0x4EB13C00u, 0x4A5A2FC0u,
    0x47671B80u, 0x438C0840u, 0x5D1D7300u, 0x59F660C0u, 0x54CB5480u, 0x50204740u,
    0x69E9A200u, 0x6D02B1C0u, 0x603F8580u, 0x64D49640u, 0x7A45ED00u, 0x7EAEFEC0u,
    0x7393CA80u, 0x7778D940u, 0x3C60F397u, 0x388BE057u, 0x35B6D417u, 0x315DC7D7u,
    0x2FCCBC97u, 0x2B27AF57u, 0x261A9B17u, 0x22F188D7u, 0x1B386D97u, 0x1FD37E57u,
    0x12EE4A17u, 0x160559D7u, 0x08942297u, 0x0C7F3157u, 0x01420517u, 0x05A916D7u,
    0x72D1CF97u, 0x763ADC57u, 0x7B07E817u, 0x7FECFBD7u, 0x617D8097u, 0x65969357u,
    0x68ABA717u, 0x6C40B4D7u, 0x55895197u, 0x51624257u, 0x5C5F7617u, 0x58B465D7u,
    0x46251E97u, 0x42CE0D57u, 0x4FF33917u, 0x4B182AD7u, 0x78C1E72Eu, 0x7C2AF4EEu,
    0x7117C0AEu, 0x75FCD36Eu, 0x6B6DA82Eu, 0x6F86BBEEu, 0x62BB8FAEu, 0x66509C6Eu,
    0x5F99792Eu, 0x5B726AEEu, 0x564F5EAEu, 0x52A44D6Eu, 0x4C35362Eu, 0x48DE25EEu,
    0x45E311AEu, 0x4108026Eu, 0x3670DB2Eu, 0x329BC8EEu, 0x3FA6FCAEu, 0x3B4DEF6Eu,
    0x25DC942Eu, 0x213787EEu, 0x2C0AB3AEu, 0x28E1A06Eu, 0x1128452Eu, 0x15C356EEu,
    0x18FE62AEu, 0x1C15716Eu, 0x02840A2Eu, 0x066F19EEu, 0x0B522DAEu, 0x0FB93E6Eu,
    0x44A114B9u, 0x404A0779u, 0x4D773339u, 0x499C20F9u, 0x570D5BB9u, 0x53E64879u,
    0x5EDB7C39u, 0x5A306FF9u, 0x63F98AB9u, 0x67129979u, 0x6A2FAD39u, 0x6EC4BEF9u,
    0x7055C5B9u, 0x74BED679u, 0x7983E239u, 0x7D68F1F9u, 0x0A1028B9u, 0x0EFB3B79u,
    0x03C60F39u, 0x072D1CF9u, 0x19BC67B9u, 0x1D577479u, 0x106A4039u, 0x148153F9u,
    0x2D48B6B9u, 0x29A3A579u, 0x249E9139u, 0x207582F9u, 0x3EE4F9B9u, 0x3A0FEA79u,
    0x3732DE39u, 0x33D9CDF9u, 0x508145CBu, 0x546A560Bu, 0x5957624Bu, 0x5DBC718Bu,
    0x432D0ACBu, 0x47C6190Bu, 0x4AFB2D4Bu, 0x4E103E8Bu, 0x77D9DBCBu, 0x7332C80Bu,
    0x7E0FFC4Bu, 0x7AE4EF8Bu, 0x647594CBu, 0x609E870Bu, 0x6DA3B34Bu, 0x6948A08Bu,
    0x1E3079CBu, 0x1ADB6A0Bu, 0x17E65E4Bu, 0x130D4D8Bu, 0x0D9C36CBu, 0x0977250Bu,
    0x044A114Bu, 0x00A1028Bu, 0x3968E7CBu, 0x3D83F40Bu, 0x30BEC04Bu, 0x3455D38Bu,
    0x2AC4A8CBu, 0x2E2FBB0Bu, 0x23128F4Bu, 0x27F99C8Bu, 0x6CE1B65Cu, 0x680AA59Cu,
    0x653791DCu, 0x61DC821Cu, 0x7F4DF95Cu, 0x7BA6EA9Cu, 0x769BDEDCu, 0x7270CD1Cu,
    0x4BB9285Cu, 0x4F523B9Cu, 0x426F0FDCu, 0x46841C1Cu, 0x5815675Cu, 0x5CFE749Cu,
    0x51C340DCu, 0x5528531Cu, 0x22508A5Cu, 0x26BB999Cu, 0x2B86ADDCu, 0x2F6DBE1Cu,
    0x31FCC55Cu, 0x3517D69Cu, 0x382AE2DCu, 0x3CC1F11Cu, 0x0508145Cu, 0x01E3079Cu,
    0x0CDE33DCu, 0x0835201Cu, 0x16A45B5Cu, 0x124F489Cu, 0x1F727CDCu, 0x1B996F1Cu,
    0x2840A2E5u, 0x2CABB125u, 0x21968565u, 0x257D96A5u, 0x3BECEDE5u, 0x3F07FE25u,
    0x323ACA65u, 0x36D1D9A5u, 0x0F183CE5u, 0x0BF32F25u, 0x06CE1B65u, 0x022508A5u,
    0x1CB473E5u, 0x185F6025u, 0x15625465u, 0x118947A5u, 0x66F19EE5u, 0x621A8D25u,
    0x6F27B965u, 0x6BCCAAA5u, 0x755DD1E5u, 0x71B6C225u, 0x7C8BF665u, 0x7860E5A5u,
    0x41A900E5u, 0x45421325u, 0x487F2765u, 0x4C9434A5u, 0x52054FE5u, 0x56EE5C25u,
    0x5BD36865u, 0x5F387BA5u, 0x14205172u, 0x10CB42B2u, 0x1DF676F2u, 0x191D6532u,
    0x078C1E72u, 0x03670DB2u, 0x0E5A39F2u, 0x0AB12A32u, 0x3378CF72u, 0x3793DCB2u,
    0x3AAEE8F2u, 0x3E45FB32u, 0x20D48072u, 0x243F93B2u, 0x2902A7F2u, 0x2DE9B432u,
    0x5A916D72u, 0x5E7A7EB2u, 0x53474AF2u, 0x57AC5932u, 0x493D2272u, 0x4DD631B2u,
    0x40EB05F2u, 0x44001632u, 0x7DC9F372u, 0x7922E0B2u, 0x741FD4F2u, 0x70F4C732u,
    0x6E65BC72u, 0x6A8EAFB2u, 0x67B39BF2u, 0x63588832u,
};
inline uint32_t crcTileTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactTable: reflected CRC table for polynomial 0x3F73FC43.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x1B239664u, 0x36472CC8u, 0x2D64BAACu, 0x1269A117u, 0x094A3773u,
    0x242E8DDFu, 0x3F0D1BBBu, 0x24D3422Eu, 0x3FF0D44Au, 0x12946EE6u, 0x09B7F882u,
    0x36BAE339u, 0x2D99755Du, 0x00FDCFF1u, 0x1BDE5995u, 0x37417CDBu, 0x2C62EABFu,
    0x01065013u, 0x1A25C677u, 0x2528DDCCu, 0x3E0B4BA8u, 0x136FF104u, 0x084C6760u,
    0x13923EF5u, 0x08B1A891u, 0x25D5123Du, 0x3EF68459u, 0x01FB9FE2u, 0x1AD80986u,
    0x37BCB32Au, 0x2C9F254Eu, 0x10650131u, 0x0B469755u, 0x26222DF9u, 0x3D01BB9Du,
    0x020CA026u, 0x192F3642u, 0x344B8CEEu, 0x2F681A8Au, 0x34B6431Fu, 0x2F95D57Bu,
    0x02F16FD7u, 0x19D2F9B3u, 0x26DFE208u, 0x3DFC746Cu, 0x1098CEC0u, 0x0BBB58A4u,
    0x27247DEAu, 0x3C07EB8Eu, 0x11635122u, 0x0A40C746u, 0x354DDCFDu, 0x2E6E4A99u,
    0x030AF035u, 0x18296651u, 0x03F73FC4u, 0x18D4A9A0u, 0x35B0130Cu, 0x2E938568u,
    0x119E9ED3u, 0x0ABD08B7u, 0x27D9B21Bu, 0x3CFA247Fu, 0x20CA0262u, 0x3BE99406u,
    0x168D2EAAu, 0x0DAEB8CEu, 0x32A3A375u, 0x29803511u, 0x04E48FBDu, 0x1FC719D9u,
    0x0419404Cu, 0x1F3AD628u, 0x325E6C84u, 0x297DFAE0u, 0x1670E15Bu, 0x0D53773Fu,
    0x2037CD93u, 0x3B145BF7u, 0x178B7EB9u, 0x0CA8E8DDu, 0x21CC5271u, 0x3AEFC415u,
    0x05E2DFAEu, 0x1EC149CAu, 0x33A5F366u, 0x28866502u, 0x33583C97u, 0x287BAAF3u,
    0x051F105Fu, 0x1E3C863Bu, 0x21319D80u, 0x3A120BE4u, 0x1776B148u, 0x0C55272Cu,
    0x30AF0353u, 0x2B8C9537u, 0x06E82F9Bu, 0x1DCBB9FFu, 0x22C6A244u, 0x39E53420u,
    0x14818E8Cu, 0x0FA218E8u, 0x147C417Du, 0x0F5FD719u, 0x223B6DB5u, 0x3918FBD1u,
    0x0615E06Au, 0x1D36760Eu, 0x3052CCA2u, 0x2B715AC6u, 0x07EE7F88u, 0x1CCDE9ECu,
    0x31A95340u, 0x2A8AC524u, 0x1587DE9Fu, 0x0EA448FBu, 0x23C0F257u, 0x38E36433u,
    0x233D3DA6u, 0x381EABC2u, 0x157A116Eu, 0x0E59870Au, 0x31549CB1u, 0x2A770AD5u,
    0x0713B079u, 0x1C30261Du, 0x3F73FC43u, 0x24506A27u, 0x0934D08Bu, 0x121746EFu,
    0x2D1A5D54u, 0x3639CB30u, 0x1B5D719Cu, 0x007EE7F8u, 0x1BA0BE6Du, 0x00832809u,
    0x2DE792A5u, 0x36C404C1u, 0x09C91F7Au, 0x12EA891Eu, 0x3F8E33B2u, 0x24ADA5D6u,
    0x08328098u, 0x131116FCu, 0x3E75AC50u, 0x25563A34u, 0x1A5B218Fu, 0x0178B7EBu,
    0x2C1C0D47u, 0x373F9B23u, 0x2CE1C2B6u, 0x37C254D2u, 0x1AA6EE7Eu, 0x0185781Au,
    0x3E8863A1u, 0x25ABF5C5u, 0x08CF4F69u, 0x13ECD90Du, 0x2F16FD72u, 0x34356B16u,
    0x1951D1BAu, 0x027247DEu, 0x3D7F5C65u, 0x265CCA01u, 0x0B3870ADu, 0x101BE6C9u,
    0x0BC5BF5Cu, 0x10E62938u, 0x3D829394u, 0x26A105F0u, 0x19AC1E4Bu, 0x028F882Fu,
    0x2FEB3283u, 0x34C8A4E7u, 0x185781A9u, 0x037417CDu, 0x2E10AD61u, 0x35333B05u,
    0x0A3E20BEu, 0x111DB6DAu, 0x3C790C76u, 0x275A9A12u, 0x3C84C387u, 0x27A755E3u,
    0x0AC3EF4Fu, 0x11E0792Bu, 0x2EED6290u, 0x35CEF4F4u, 0x18AA4E58u, 0x0389D83Cu,
    0x1FB9FE21u, 0x049A6845u, 0x29FED2E9u, 0x32DD448Du, 0x0DD05F36u, 0x16F3C952u,
    0x3B9773FEu, 0x20B4E59Au, 0x3B6ABC0Fu, 0x20492A6Bu, 0x0D2D90C7u, 0x160E06A3u,
    0x29031D18u, 0x32208B7Cu, 0x1F4431D0u, 0x0467A7B4u, 0x28F882FAu, 0x33DB149Eu,
    0x1EBFAE32u, 0x059C3856u, 0x3A9123EDu, 0x21B2B589u, 0x0CD60F25u, 0x17F59941u,
    0x0C2BC0D4u, 0x170856B0u, 0x3A6CEC1Cu, 0x214F7A78u, 0x1E4261C3u, 0x0561F7A7u,
    0x28054D0Bu, 0x3326DB6Fu, 0x0FDCFF10u, 0x14FF6974u, 0x399BD3D8u, 0x22B845BCu,
    0x1DB55E07u, 0x0696C863u, 0x2BF272CFu, 0x30D1E4ABu, 0x2B0FBD3Eu, 0x302C2B5Au,
    0x1D4891F6u, 0x066B0792u, 0x39661C29u, 0x22458A4Du, 0x0F2130E1u, 0x1402A685u,
    0x389D83CBu, 0x23BE15AFu, 0x0EDAAF03u, 0x15F93967u, 0x2AF422DCu, 0x31D7B4B8u,
    0x1CB30E14u, 0x07909870u, 0x1C4EC1E5u, 0x076D5781u, 0x2A09ED2Du, 0x312A7B49u,
    0x0E2760F2u, 0x1504F696u, 0x38604C3Au, 0x2343DA5Eu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelTableShared: reflected CRC table for polynomial 0x345CAB97.
static const uint32_t kPixelTableShared[256] = {
    0x00000000u, 0x326EF51Cu, 0x0C64BD17u, 0x3E0A480Bu, 0x18C97A2Eu, 0x2AA78F32u,
    0x14ADC739u, 0x26C33225u, 0x3192F45Cu, 0x03FC0140u, 0x3DF6494Bu, 0x0F98BC57u,
    0x295B8E72u, 0x1B357B6Eu, 0x253F3365u, 0x1751C679u, 0x0B9CBF97u, 0x39F24A8Bu,
    0x07F80280u, 0x3596F79Cu, 0x1355C5B9u, 0x213B30A5u, 0x1F3178AEu, 0x2D5F8DB2u,
    0x3A0E4BCBu, 0x0860BED7u, 0x366AF6DCu, 0x040403C0u, 0x22C731E5u, 0x10A9C4F9u,
    0x2EA38CF2u, 0x1CCD79EEu, 0x17397F2Eu, 0x25578A32u, 0x1B5DC239u, 0x29333725u,
    0x0FF00500u, 0x3D9EF01Cu, 0x0394B817u, 0x31FA4D0Bu, 0x26AB8B72u, 0x14C57E6Eu,
    0x2ACF3665u, 0x18A1C379u, 0x3E62F15Cu, 0x0C0C0440u, 0x32064C4Bu, 0x0068B957u,
    0x1CA5C0B9u, 0x2ECB35A5u, 0x10C17DAEu, 0x22AF88B2u, 0x046CBA97u, 0x36024F8Bu,
    0x08080780u, 0x3A66F29Cu, 0x2D3734E5u, 0x1F59C1F9u, 0x215389F2u, 0x133D7CEEu,
    0x35FE4ECBu, 0x0790BBD7u, 0x399AF3DCu, 0x0BF406C0u, 0x2E72FE5Cu, 0x1C1C0B40u,
    0x2216434Bu, 0x1078B657u, 0x36BB8472u, 0x04D5716Eu, 0x3ADF3965u, 0x08B1CC79u,
    0x1FE00A00u, 0x2D8EFF1Cu, 0x1384B717u, 0x21EA420Bu, 0x0729702Eu, 0x35478532u,
    0x0B4DCD39u, 0x39233825u, 0x25EE41CBu, 0x1780B4D7u, 0x298AFCDCu, 0x1BE409C0u,
    0x3D273BE5u, 0x0F49CEF9u, 0x314386F2u, 0x032D73EEu, 0x147CB597u, 0x2612408Bu,
    0x18180880u, 0x2A76FD9Cu, 0x0CB5CFB9u, 0x3EDB3AA5u, 0x00D172AEu, 0x32BF87B2u,
    0x394B8172u, 0x0B25746Eu, 0x352F3C65u, 0x0741C979u, 0x2182FB5Cu, 0x13EC0E40u,
    0x2DE6464Bu, 0x1F88B357u, 0x08D9752Eu, 0x3AB78032u, 0x04BDC839u, 0x36D33D25u,
    0x10100F00u, 0x227EFA1Cu, 0x1C74B217u, 0x2E1A470Bu, 0x32D73EE5u, 0x00B9CBF9u,
    0x3EB383F2u, 0x0CDD76EEu, 0x2A1E44CBu, 0x1870B1D7u, 0x267AF9DCu, 0x14140CC0u,
    0x0345CAB9u, 0x312B3FA5u, 0x0F2177AEu, 0x3D4F82B2u, 0x1B8CB097u, 0x29E2458Bu,
    0x17E80D80u, 0x2586F89Cu, 0x345CAB97u, 0x06325E8Bu, 0x38381680u, 0x0A56E39Cu,
    0x2C95D1B9u, 0x1EFB24A5u, 0x20F16CAEu, 0x129F99B2u, 0x05CE5FCBu, 0x37A0AAD7u,
    0x09AAE2DCu, 0x3BC417C0u, 0x1D0725E5u, 0x2F69D0F9u, 0x116398F2u, 0x230D6DEEu,
    0x3FC01400u, 0x0DAEE11Cu, 0x33A4A917u, 0x01CA5C0Bu, 0x27096E2Eu, 0x15679B32u,
    0x2B6DD339u, 0x19032625u, 0x0E52E05Cu, 0x3C3C1540u, 0x02365D4Bu, 0x3058A857u,
    0x169B9A72u, 0x24F56F6Eu, 0x1AFF2765u, 0x2891D279u, 0x2365D4B9u, 0x110B21A5u,
    0x2F0169AEu, 0x1D6F9CB2u, 0x3BACAE97u, 0x09C25B8Bu, 0x37C81380u, 0x05A6E69Cu,
    0x12F720E5u, 0x2099D5F9u, 0x1E939DF2u, 0x2CFD68EEu, 0x0A3E5ACBu, 0x3850AFD7u,
    0x065AE7DCu, 0x343412C0u, 0x28F96B2Eu, 0x1A979E32u, 0x249DD639u, 0x16F32325u,
    0x30301100u, 0x025EE41Cu, 0x3C54AC17u, 0x0E3A590Bu, 0x196B9F72u, 0x2B056A6Eu,
    0x150F2265u, 0x2761D779u, 0x01A2E55Cu, 0x33CC1040u, 0x0DC6584Bu, 0x3FA8AD57u,
    0x1A2E55CBu, 0x2840A0D7u, 0x164AE8DCu, 0x24241DC0u, 0x02E72FE5u, 0x3089DAF9u,
    0x0E8392F2u, 0x3CED67EEu, 0x2BBCA197u, 0x19D2548Bu, 0x27D81C80u, 0x15B6E99Cu,
    0x3375DBB9u, 0x011B2EA5u, 0x3F1166AEu, 0x0D7F93B2u, 0x11B2EA5Cu, 0x23DC1F40u,
    0x1DD6574Bu, 0x2FB8A257u, 0x097B9072u, 0x3B15656Eu, 0x051F2D65u, 0x3771D879u,
    0x20201E00u, 0x124EEB1Cu, 0x2C44A317u, 0x1E2A560Bu, 0x38E9642Eu, 0x0A879132u,
    0x348DD939u, 0x06E32C25u, 0x0D172AE5u, 0x3F79DFF9u, 0x017397F2u, 0x331D62EEu,
    0x15DE50CBu, 0x27B0A5D7u, 0x19BAEDDCu, 0x2BD418C0u, 0x3C85DEB9u, 0x0EEB2BA5u,
    0x30E163AEu, 0x028F96B2u, 0x244CA497u, 0x1622518Bu, 0x28281980u, 0x1A46EC9Cu,
    0x068B9572u, 0x34E5606Eu, 0x0AEF2865u, 0x3881DD79u, 0x1E42EF5Cu, 0x2C2C1A40u,
    0x1226524Bu, 0x2048A757u, 0x3719612Eu, 0x05779432u, 0x3B7DDC39u, 0x09132925u,
    0x2FD01B00u, 0x1DBEEE1Cu, 0x23B4A617u, 0x11DA530Bu,
};
inline uint32_t crcPixelTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMixerLite: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceInputMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixerLite {
public:
    void add(const VoiceInputMixerLite& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixerLite> voices_;
};

// ReplicaTableLocal: reflected CRC table for polynomial 0xCEA6CEEF.
static const uint32_t kReplicaTableLocal[256] = {
    0x00000000u, 0xFFA8ABF2u, 0x621CCA3Bu, 0x9DB461C9u, 0xC4399476u, 0x3B913F84u,
    0xA6255E4Du, 0x598DF5BFu, 0x153EB533u, 0xEA961EC1u, 0x77227F08u, 0x888AD4FAu,
    0xD1072145u, 0x2EAF8AB7u, 0xB31BEB7Eu, 0x4CB3408Cu, 0x2A7D6A66u, 0xD5D5C194u,
    0x4861A05Du, 0xB7C90BAFu, 0xEE44FE10u, 0x11EC55E2u, 0x8C58342Bu, 0x73F09FD9u,
    0x3F43DF55u, 0xC0EB74A7u, 0x5D5F156Eu, 0xA2F7BE9Cu, 0xFB7A4B23u, 0x04D2E0D1u,
    0x99668118u, 0x66CE2AEAu, 0x54FAD4CCu, 0xAB527F3Eu, 0x36E61EF7u, 0xC94EB505u,
    0x90C340BAu, 0x6F6BEB48u, 0xF2DF8A81u, 0x0D772173u, 0x41C461FFu, 0xBE6CCA0Du,
    0x23D8ABC4u, 0xDC700036u, 0x85FDF589u, 0x7A555E7Bu, 0xE7E13FB2u, 0x18499440u,
    0x7E87BEAAu, 0x812F1558u, 0x1C9B7491u, 0xE333DF63u, 0xBABE2ADCu, 0x4516812Eu,
    0xD8A2E0E7u, 0x270A4B15u, 0x6BB90B99u, 0x9411A06Bu, 0x09A5C1A2u, 0xF60D6A50u,
    0xAF809FEFu, 0x5028341Du, 0xCD9C55D4u, 0x3234FE26u, 0xA9F5A998u, 0x565D026Au,
    0xCBE963A3u, 0x3441C851u, 0x6DCC3DEEu, 0x9264961Cu, 0x0FD0F7D5u, 0xF0785C27u,
    0xBCCB1CABu, 0x4363B759u, 0xDED7D690u, 0x217F7D62u, 0x78F288DDu, 0x875A232Fu,
    0x1AEE42E6u, 0xE546E914u, 0x8388C3FEu, 0x7C20680Cu, 0xE19409C5u, 0x1E3CA237u,
    0x47B15788u, 0xB819FC7Au, 0x25AD9DB3u, 0xDA053641u, 0x96B676CDu, 0x691EDD3Fu,
    0xF4AABCF6u, 0x0B021704u, 0x528FE2BBu, 0xAD274949u, 0x30932880u, 0xCF3B8372u,
    0xFD0F7D54u, 0x02A7D6A6u, 0x9F13B76Fu, 0x60BB1C9Du, 0x3936E922u, 0xC69E42D0u,
    0x5B2A2319u, 0xA48288EBu, 0xE831C867u, 0x17996395u, 0x8A2D025Cu, 0x7585A9AEu,
    0x2C085C11u, 0xD3A0F7E3u, 0x4E14962Au, 0xB1BC3DD8u, 0xD7721732u, 0x28DABCC0u,
    0xB56EDD09u, 0x4AC676FBu, 0x134B8344u, 0xECE328B6u, 0x7157497Fu, 0x8EFFE28Du,
    0xC24CA201u, 0x3DE409F3u, 0xA050683Au, 0x5FF8C3C8u, 0x06753677u, 0xF9DD9D85u,
    0x6469FC4Cu, 0x9BC157BEu, 0xCEA6CEEFu, 0x310E651Du, 0xACBA04D4u, 0x5312AF26u,
    0x0A9F5A99u, 0xF537F16Bu, 0x688390A2u, 0x972B3B50u, 0xDB987BDCu, 0x2430D02Eu,
    0xB984B1E7u, 0x462C1A15u, 0x1FA1EFAAu, 0xE0094458u, 0x7DBD2591u, 0x82158E63u,
    0xE4DBA489u, 0x1B730F7Bu, 0x86C76EB2u, 0x796FC540u, 0x20E230FFu, 0xDF4A9B0Du,
    0x42FEFAC4u, 0xBD565136u, 0xF1E511BAu, 0x0E4DBA48u, 0x93F9DB81u, 0x6C517073u,
    0x35DC85CCu, 0xCA742E3Eu, 0x57C04FF7u, 0xA868E405u, 0x9A5C1A23u, 0x65F4B1D1u,
    0xF840D018u, 0x07E87BEAu, 0x5E658E55u, 0xA1CD25A7u, 0x3C79446Eu, 0xC3D1EF9Cu,
    0x8F62AF10u, 0x70CA04E2u, 0xED7E652Bu, 0x12D6CED9u, 0x4B5B3B66u, 0xB4F39094u,
    0x2947F15Du, 0xD6EF5AAFu, 0xB0217045u, 0x4F89DBB7u, 0xD23DBA7Eu, 0x2D95118Cu,
    0x7418E433u, 0x8BB04FC1u, 0x16042E08u, 0xE9AC85FAu, 0xA51FC576u, 0x5AB76E84u,
    0xC7030F4Du, 0x38ABA4BFu, 0x61265100u, 0x9E8EFAF2u, 0x033A9B3Bu, 0xFC9230C9u,
    0x67536777u, 0x98FBCC85u, 0x054FAD4Cu, 0xFAE706BEu, 0xA36AF301u, 0x5CC258F3u,
    0xC176393Au, 0x3EDE92C8u, 0x726DD244u, 0x8DC579B6u, 0x1071187Fu, 0xEFD9B38Du,
    0xB6544632u, 0x49FCEDC0u, 0xD4488C09u, 0x2BE027FBu, 0x4D2E0D11u, 0xB286A6E3u,
    0x2F32C72Au, 0xD09A6CD8u, 0x89179967u, 0x76BF3295u, 0xEB0B535Cu, 0x14A3F8AEu,
    0x5810B822u, 0xA7B813D0u, 0x3A0C7219u, 0xC5A4D9EBu, 0x9C292C54u, 0x638187A6u,
    0xFE35E66Fu, 0x019D4D9Du, 0x33A9B3BBu, 0xCC011849u, 0x51B57980u, 0xAE1DD272u,
    0xF79027CDu, 0x08388C3Fu, 0x958CEDF6u, 0x6A244604u, 0x26970688u, 0xD93FAD7Au,
    0x448BCCB3u, 0xBB236741u, 0xE2AE92FEu, 0x1D06390Cu, 0x80B258C5u, 0x7F1AF337u,
    0x19D4D9DDu, 0xE67C722Fu, 0x7BC813E6u, 0x8460B814u, 0xDDED4DABu, 0x2245E659u,
    0xBFF18790u, 0x40592C62u, 0x0CEA6CEEu, 0xF342C71Cu, 0x6EF6A6D5u, 0x915E0D27u,
    0xC8D3F898u, 0x377B536Au, 0xAACF32A3u, 0x55679951u,
};
inline uint32_t crcReplicaTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// VoiceTable: reflected CRC table for polynomial 0x5C86E3A7.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x33390307u, 0x6672060Eu, 0x554B0509u, 0x75E9CB53u, 0x46D0C854u,
    0x139BCD5Du, 0x20A2CE5Au, 0x52DE51E9u, 0x61E752EEu, 0x34AC57E7u, 0x079554E0u,
    0x27379ABAu, 0x140E99BDu, 0x41459CB4u, 0x727C9FB3u, 0x1CB1649Du, 0x2F88679Au,
    0x7AC36293u, 0x49FA6194u, 0x6958AFCEu, 0x5A61ACC9u, 0x0F2AA9C0u, 0x3C13AAC7u,
    0x4E6F3574u, 0x7D563673u, 0x281D337Au, 0x1B24307Du, 0x3B86FE27u, 0x08BFFD20u,
    0x5DF4F829u, 0x6ECDFB2Eu, 0x3962C93Au, 0x0A5BCA3Du, 0x5F10CF34u, 0x6C29CC33u,
    0x4C8B0269u, 0x7FB2016Eu, 0x2AF90467u, 0x19C00760u, 0x6BBC98D3u, 0x58859BD4u,
    0x0DCE9EDDu, 0x3EF79DDAu, 0x1E555380u, 0x2D6C5087u, 0x7827558Eu, 0x4B1E5689u,
    0x25D3ADA7u, 0x16EAAEA0u, 0x43A1ABA9u, 0x7098A8AEu, 0x503A66F4u, 0x630365F3u,
    0x364860FAu, 0x057163FDu, 0x770DFC4Eu, 0x4434FF49u, 0x117FFA40u, 0x2246F947u,
    0x02E4371Du, 0x31DD341Au, 0x64963113u, 0x57AF3214u, 0x72C59274u, 0x41FC9173u,
    0x14B7947Au, 0x278E977Du, 0x072C5927u, 0x34155A20u, 0x615E5F29u, 0x52675C2Eu,
    0x201BC39Du, 0x1322C09Au, 0x4669C593u, 0x7550C694u, 0x55F208CEu, 0x66CB0BC9u,
    0x33800EC0u, 0x00B90DC7u, 0x6E74F6E9u, 0x5D4DF5EEu, 0x0806F0E7u, 0x3B3FF3E0u,
    0x1B9D3DBAu, 0x28A43EBDu, 0x7DEF3BB4u, 0x4ED638B3u, 0x3CAAA700u, 0x0F93A407u,
    0x5AD8A10Eu, 0x69E1A209u, 0x49436C53u, 0x7A7A6F54u, 0x2F316A5Du, 0x1C08695Au,
    0x4BA75B4Eu, 0x789E5849u, 0x2DD55D40u, 0x1EEC5E47u, 0x3E4E901Du, 0x0D77931Au,
    0x583C9613u, 0x6B059514u, 0x19790AA7u, 0x2A4009A0u, 0x7F0B0CA9u, 0x4C320FAEu,
    0x6C90C1F4u, 0x5FA9C2F3u, 0x0AE2C7FAu, 0x39DBC4FDu, 0x57163FD3u, 0x642F3CD4u,
    0x316439DDu, 0x025D3ADAu, 0x22FFF480u, 0x11C6F787u, 0x448DF28Eu, 0x77B4F189u,
    0x05C86E3Au, 0x36F16D3Du, 0x63BA6834u, 0x50836B33u, 0x7021A569u, 0x4318A66Eu,
    0x1653A367u, 0x256AA060u, 0x5C86E3A7u, 0x6FBFE0A0u, 0x3AF4E5A9u, 0x09CDE6AEu,
    0x296F28F4u, 0x1A562BF3u, 0x4F1D2EFAu, 0x7C242DFDu, 0x0E58B24Eu, 0x3D61B149u,
    0x682AB440u, 0x5B13B747u, 0x7BB1791Du, 0x48887A1Au, 0x1DC37F13u, 0x2EFA7C14u,
    0x4037873Au, 0x730E843Du, 0x26458134u, 0x157C8233u, 0x35DE4C69u, 0x06E74F6Eu,
    0x53AC4A67u, 0x60954960u, 0x12E9D6D3u, 0x21D0D5D4u, 0x749BD0DDu, 0x47A2D3DAu,
    0x67001D80u, 0x54391E87u, 0x01721B8Eu, 0x324B1889u, 0x65E42A9Du, 0x56DD299Au,
    0x03962C93u, 0x30AF2F94u, 0x100DE1CEu, 0x2334E2C9u, 0x767FE7C0u, 0x4546E4C7u,
    0x373A7B74u, 0x04037873u, 0x51487D7Au, 0x62717E7Du, 0x42D3B027u, 0x71EAB320u,
    0x24A1B629u, 0x1798B52Eu, 0x79554E00u, 0x4A6C4D07u, 0x1F27480Eu, 0x2C1E4B09u,
    0x0CBC8553u, 0x3F858654u, 0x6ACE835Du, 0x59F7805Au, 0x2B8B1FE9u, 0x18B21CEEu,
    0x4DF919E7u, 0x7EC01AE0u, 0x5E62D4BAu, 0x6D5BD7BDu, 0x3810D2B4u, 0x0B29D1B3u,
    0x2E4371D3u, 0x1D7A72D4u, 0x483177DDu, 0x7B0874DAu, 0x5BAABA80u, 0x6893B987u,
    0x3DD8BC8Eu, 0x0EE1BF89u, 0x7C9D203Au, 0x4FA4233Du, 0x1AEF2634u, 0x29D62533u,
    0x0974EB69u, 0x3A4DE86Eu, 0x6F06ED67u, 0x5C3FEE60u, 0x32F2154Eu, 0x01CB1649u,
    0x54801340u, 0x67B91047u, 0x471BDE1Du, 0x7422DD1Au, 0x2169D813u, 0x1250DB14u,
    0x602C44A7u, 0x531547A0u, 0x065E42A9u, 0x356741AEu, 0x15C58FF4u, 0x26FC8CF3u,
    0x73B789FAu, 0x408E8AFDu, 0x1721B8E9u, 0x2418BBEEu, 0x7153BEE7u, 0x426ABDE0u,
    0x62C873BAu, 0x51F170BDu, 0x04BA75B4u, 0x378376B3u, 0x45FFE900u, 0x76C6EA07u,
    0x238DEF0Eu, 0x10B4EC09u, 0x30162253u, 0x032F2154u, 0x5664245Du, 0x655D275Au,
    0x0B90DC74u, 0x38A9DF73u, 0x6DE2DA7Au, 0x5EDBD97Du, 0x7E791727u, 0x4D401420u,
    0x180B1129u, 0x2B32122Eu, 0x594E8D9Du, 0x6A778E9Au, 0x3F3C8B93u, 0x0C058894u,
    0x2CA746CEu, 0x1F9E45C9u, 0x4AD540C0u, 0x79EC43C7u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class FenceKindDense : uint16_t {
    Sequenced = 0,
    Occluded = 4,
    Muted = 8,
    Culled = 3,
    None = 5,
    Looping = 6,
    Authoritative = 7,
    Resolved = 9,
    Reliable = 32,
    Awake = 36,
    Evicted = 10,
    Pending = 11,
    Unreliable = 12,
    Sleeping = 13,
    Duplicate = 14,
    Stalled = 60,
    Streaming = 33,
    Static = 17,
    Resident = 18,
    Dirty = 19,
    Sensor = 80,
    Draining = 84,
    Active = 88,
    Open = 46,
    Predicted = 24,
    Clean = 50,
    Acked = 26,
    Interpolated = 54,
    Kinematic = 28,
    OneShot = 58
};
inline const char* toString(FenceKindDense v) {
    switch (v) {
        case FenceKindDense::Sequenced: return "Sequenced";
        case FenceKindDense::Occluded: return "Occluded";
        case FenceKindDense::Muted: return "Muted";
        case FenceKindDense::Culled: return "Culled";
        case FenceKindDense::None: return "None";
        case FenceKindDense::Looping: return "Looping";
        case FenceKindDense::Authoritative: return "Authoritative";
        case FenceKindDense::Resolved: return "Resolved";
        case FenceKindDense::Reliable: return "Reliable";
        case FenceKindDense::Awake: return "Awake";
        case FenceKindDense::Evicted: return "Evicted";
        case FenceKindDense::Pending: return "Pending";
        case FenceKindDense::Unreliable: return "Unreliable";
        case FenceKindDense::Sleeping: return "Sleeping";
        case FenceKindDense::Duplicate: return "Duplicate";
        case FenceKindDense::Stalled: return "Stalled";
        case FenceKindDense::Streaming: return "Streaming";
        case FenceKindDense::Static: return "Static";
        case FenceKindDense::Resident: return "Resident";
        case FenceKindDense::Dirty: return "Dirty";
        case FenceKindDense::Sensor: return "Sensor";
        case FenceKindDense::Draining: return "Draining";
        case FenceKindDense::Active: return "Active";
        case FenceKindDense::Open: return "Open";
        case FenceKindDense::Predicted: return "Predicted";
        case FenceKindDense::Clean: return "Clean";
        case FenceKindDense::Acked: return "Acked";
        case FenceKindDense::Interpolated: return "Interpolated";
        case FenceKindDense::Kinematic: return "Kinematic";
        case FenceKindDense::OneShot: return "OneShot";
    }
    return "?";
}

// ShardVecStable: 3-component vector helpers.
struct ShardVecStable { float x, y, z; };
inline ShardVecStable operator+(ShardVecStable a, ShardVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecStable operator-(ShardVecStable a, ShardVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecStable operator*(ShardVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecStable a, ShardVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecStable cross(ShardVecStable a, ShardVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecStable a) { return std::sqrt(dot(a, a)); }
inline ShardVecStable normalize(ShardVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecStable{0, 0, 0}; }
inline ShardVecStable lerp(ShardVecStable a, ShardVecStable b, float t) { return a + (b - a) * t; }

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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

// IslandTable: reflected CRC table for polynomial 0x7164C0CF.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x54A8CA19u, 0x4B9815ADu, 0x1F30DFB4u, 0x75F9AAC5u, 0x215160DCu,
    0x3E61BF68u, 0x6AC97571u, 0x093AD415u, 0x5D921E0Cu, 0x42A2C1B8u, 0x160A0BA1u,
    0x7CC37ED0u, 0x286BB4C9u, 0x375B6B7Du, 0x63F3A164u, 0x1275A82Au, 0x46DD6233u,
    0x59EDBD87u, 0x0D45779Eu, 0x678C02EFu, 0x3324C8F6u, 0x2C141742u, 0x78BCDD5Bu,
    0x1B4F7C3Fu, 0x4FE7B626u, 0x50D76992u, 0x047FA38Bu, 0x6EB6D6FAu, 0x3A1E1CE3u,
    0x252EC357u, 0x7186094Eu, 0x24EB5054u, 0x70439A4Du, 0x6F7345F9u, 0x3BDB8FE0u,
    0x5112FA91u, 0x05BA3088u, 0x1A8AEF3Cu, 0x4E222525u, 0x2DD18441u, 0x79794E58u,
    0x664991ECu, 0x32E15BF5u, 0x58282E84u, 0x0C80E49Du, 0x13B03B29u, 0x4718F130u,
    0x369EF87Eu, 0x62363267u, 0x7D06EDD3u, 0x29AE27CAu, 0x436752BBu, 0x17CF98A2u,
    0x08FF4716u, 0x5C578D0Fu, 0x3FA42C6Bu, 0x6B0CE672u, 0x743C39C6u, 0x2094F3DFu,
    0x4A5D86AEu, 0x1EF54CB7u, 0x01C59303u, 0x556D591Au, 0x49D6A0A8u, 0x1D7E6AB1u,
    0x024EB505u, 0x56E67F1Cu, 0x3C2F0A6Du, 0x6887C074u, 0x77B71FC0u, 0x231FD5D9u,
    0x40EC74BDu, 0x1444BEA4u, 0x0B746110u, 0x5FDCAB09u, 0x3515DE78u, 0x61BD1461u,
    0x7E8DCBD5u, 0x2A2501CCu, 0x5BA30882u, 0x0F0BC29Bu, 0x103B1D2Fu, 0x4493D736u,
    0x2E5AA247u, 0x7AF2685Eu, 0x65C2B7EAu, 0x316A7DF3u, 0x5299DC97u, 0x0631168Eu,
    0x1901C93Au, 0x4DA90323u, 0x27607652u, 0x73C8BC4Bu, 0x6CF863FFu, 0x3850A9E6u,
    0x6D3DF0FCu, 0x39953AE5u, 0x26A5E551u, 0x720D2F48u, 0x18C45A39u, 0x4C6C9020u,
    0x535C4F94u, 0x07F4858Du, 0x640724E9u, 0x30AFEEF0u, 0x2F9F3144u, 0x7B37FB5Du,
    0x11FE8E2Cu, 0x45564435u, 0x5A669B81u, 0x0ECE5198u, 0x7F4858D6u, 0x2BE092CFu,
    0x34D04D7Bu, 0x60788762u, 0x0AB1F213u, 0x5E19380Au, 0x4129E7BEu, 0x15812DA7u,
    0x76728CC3u, 0x22DA46DAu, 0x3DEA996Eu, 0x69425377u, 0x038B2606u, 0x5723EC1Fu,
    0x481333ABu, 0x1CBBF9B2u, 0x7164C0CFu, 0x25CC0AD6u, 0x3AFCD562u, 0x6E541F7Bu,
    0x049D6A0Au, 0x5035A013u, 0x4F057FA7u, 0x1BADB5BEu, 0x785E14DAu, 0x2CF6DEC3u,
    0x33C60177u, 0x676ECB6Eu, 0x0DA7BE1Fu, 0x590F7406u, 0x463FABB2u, 0x129761ABu,
    0x631168E5u, 0x37B9A2FCu, 0x28897D48u, 0x7C21B751u, 0x16E8C220u, 0x42400839u,
    0x5D70D78Du, 0x09D81D94u, 0x6A2BBCF0u, 0x3E8376E9u, 0x21B3A95Du, 0x751B6344u,
    0x1FD21635u, 0x4B7ADC2Cu, 0x544A0398u, 0x00E2C981u, 0x558F909Bu, 0x01275A82u,
    0x1E178536u, 0x4ABF4F2Fu, 0x20763A5Eu, 0x74DEF047u, 0x6BEE2FF3u, 0x3F46E5EAu,
    0x5CB5448Eu, 0x081D8E97u, 0x172D5123u, 0x43859B3Au, 0x294CEE4Bu, 0x7DE42452u,
    0x62D4FBE6u, 0x367C31FFu, 0x47FA38B1u, 0x1352F2A8u, 0x0C622D1Cu, 0x58CAE705u,
    0x32039274u, 0x66AB586Du, 0x799B87D9u, 0x2D334DC0u, 0x4EC0ECA4u, 0x1A6826BDu,
    0x0558F909u, 0x51F03310u, 0x3B394661u, 0x6F918C78u, 0x70A153CCu, 0x240999D5u,
    0x38B26067u, 0x6C1AAA7Eu, 0x732A75CAu, 0x2782BFD3u, 0x4D4BCAA2u, 0x19E300BBu,
    0x06D3DF0Fu, 0x527B1516u, 0x3188B472u, 0x65207E6Bu, 0x7A10A1DFu, 0x2EB86BC6u,
    0x44711EB7u, 0x10D9D4AEu, 0x0FE90B1Au, 0x5B41C103u, 0x2AC7C84Du, 0x7E6F0254u,
    0x615FDDE0u, 0x35F717F9u, 0x5F3E6288u, 0x0B96A891u, 0x14A67725u, 0x400EBD3Cu,
    0x23FD1C58u, 0x7755D641u, 0x686509F5u, 0x3CCDC3ECu, 0x5604B69Du, 0x02AC7C84u,
    0x1D9CA330u, 0x49346929u, 0x1C593033u, 0x48F1FA2Au, 0x57C1259Eu, 0x0369EF87u,
    0x69A09AF6u, 0x3D0850EFu, 0x22388F5Bu, 0x76904542u, 0x1563E426u, 0x41CB2E3Fu,
    0x5EFBF18Bu, 0x0A533B92u, 0x609A4EE3u, 0x343284FAu, 0x2B025B4Eu, 0x7FAA9157u,
    0x0E2C9819u, 0x5A845200u, 0x45B48DB4u, 0x111C47ADu, 0x7BD532DCu, 0x2F7DF8C5u,
    0x304D2771u, 0x64E5ED68u, 0x07164C0Cu, 0x53BE8615u, 0x4C8E59A1u, 0x182693B8u,
    0x72EFE6C9u, 0x26472CD0u, 0x3977F364u, 0x6DDF397Du,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceShardMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixer {
public:
    void add(const VoiceShardMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixer> voices_;
};

enum class InputKind : uint16_t {
    None = 0,
    Acked = 1,
    Retired = 8,
    Dirty = 3,
    Ready = 4,
    Visible = 5,
    Interpolated = 12,
    Closed = 14,
    Faded = 9,
    Sequenced = 36,
    Stalled = 10,
    Awake = 11,
    Pending = 13,
    Predicted = 52,
    Open = 56,
    Evicted = 15,
    Authoritative = 16,
    Dynamic = 34,
    Muted = 37,
    Sleeping = 76,
    Sensor = 20,
    Looping = 42,
    Trigger = 44,
    Resolved = 23,
    Shared = 24,
    Ducked = 50,
    OneShot = 26,
    Kinematic = 27,
    Unique = 28,
    Occluded = 29,
    Resident = 120,
    Late = 62,
    Unreliable = 32,
    Draining = 132,
    Static = 136,
    Culled = 35,
    Reliable = 38
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::None: return "None";
        case InputKind::Acked: return "Acked";
        case InputKind::Retired: return "Retired";
        case InputKind::Dirty: return "Dirty";
        case InputKind::Ready: return "Ready";
        case InputKind::Visible: return "Visible";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Closed: return "Closed";
        case InputKind::Faded: return "Faded";
        case InputKind::Sequenced: return "Sequenced";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Awake: return "Awake";
        case InputKind::Pending: return "Pending";
        case InputKind::Predicted: return "Predicted";
        case InputKind::Open: return "Open";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Authoritative: return "Authoritative";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Muted: return "Muted";
        case InputKind::Sleeping: return "Sleeping";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Looping: return "Looping";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Resolved: return "Resolved";
        case InputKind::Shared: return "Shared";
        case InputKind::Ducked: return "Ducked";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Kinematic: return "Kinematic";
        case InputKind::Unique: return "Unique";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Resident: return "Resident";
        case InputKind::Late: return "Late";
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Draining: return "Draining";
        case InputKind::Static: return "Static";
        case InputKind::Culled: return "Culled";
        case InputKind::Reliable: return "Reliable";
    }
    return "?";
}

// GlyphSetSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class GlyphSetSparse {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// FrameMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixer {
public:
    void add(const VoiceFrameMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixer> voices_;
};

// NodeTableEx: reflected CRC table for polynomial 0xF6EEB12D.
static const uint32_t kNodeTableEx[256] = {
    0x00000000u, 0xF36FA302u, 0x0B02245Fu, 0xF86D875Du, 0x160448BEu, 0xE56BEBBCu,
    0x1D066CE1u, 0xEE69CFE3u, 0x2C08917Cu, 0xDF67327Eu, 0x270AB523u, 0xD4651621u,
    0x3A0CD9C2u, 0xC9637AC0u, 0x310EFD9Du, 0xC2615E9Fu, 0x581122F8u, 0xAB7E81FAu,
    0x531306A7u, 0xA07CA5A5u, 0x4E156A46u, 0xBD7AC944u, 0x45174E19u, 0xB678ED1Bu,
    0x7419B384u, 0x87761086u, 0x7F1B97DBu, 0x8C7434D9u, 0x621DFB3Au, 0x91725838u,
    0x691FDF65u, 0x9A707C67u, 0xB02245F0u, 0x434DE6F2u, 0xBB2061AFu, 0x484FC2ADu,
    0xA6260D4Eu, 0x5549AE4Cu, 0xAD242911u, 0x5E4B8A13u, 0x9C2AD48Cu, 0x6F45778Eu,
    0x9728F0D3u, 0x644753D1u, 0x8A2E9C32u, 0x79413F30u, 0x812CB86Du, 0x72431B6Fu,
    0xE8336708u, 0x1B5CC40Au, 0xE3314357u, 0x105EE055u, 0xFE372FB6u, 0x0D588CB4u,
    0xF5350BE9u, 0x065AA8EBu, 0xC43BF674u, 0x37545576u, 0xCF39D22Bu, 0x3C567129u,
    0xD23FBECAu, 0x21501DC8u, 0xD93D9A95u, 0x2A523997u, 0x8D99E9BBu, 0x7EF64AB9u,
    0x869BCDE4u, 0x75F46EE6u, 0x9B9DA105u, 0x68F20207u, 0x909F855Au, 0x63F02658u,
    0xA19178C7u, 0x52FEDBC5u, 0xAA935C98u, 0x59FCFF9Au, 0xB7953079u, 0x44FA937Bu,
    0xBC971426u, 0x4FF8B724u, 0xD588CB43u, 0x26E76841u, 0xDE8AEF1Cu, 0x2DE54C1Eu,
    0xC38C83FDu, 0x30E320FFu, 0xC88EA7A2u, 0x3BE104A0u, 0xF9805A3Fu, 0x0AEFF93Du,
    0xF2827E60u, 0x01EDDD62u, 0xEF841281u, 0x1CEBB183u, 0xE48636DEu, 0x17E995DCu,
    0x3DBBAC4Bu, 0xCED40F49u, 0x36B98814u, 0xC5D62B16u, 0x2BBFE4F5u, 0xD8D047F7u,
    0x20BDC0AAu, 0xD3D263A8u, 0x11B33D37u, 0xE2DC9E35u, 0x1AB11968u, 0xE9DEBA6Au,
    0x07B77589u, 0xF4D8D68Bu, 0x0CB551D6u, 0xFFDAF2D4u, 0x65AA8EB3u, 0x96C52DB1u,
    0x6EA8AAECu, 0x9DC709EEu, 0x73AEC60Du, 0x80C1650Fu, 0x78ACE252u, 0x8BC34150u,
    0x49A21FCFu, 0xBACDBCCDu, 0x42A03B90u, 0xB1CF9892u, 0x5FA65771u, 0xACC9F473u,
    0x54A4732Eu, 0xA7CBD02Cu, 0xF6EEB12Du, 0x0581122Fu, 0xFDEC9572u, 0x0E833670u,
    0xE0EAF993u, 0x13855A91u, 0xEBE8DDCCu, 0x18877ECEu, 0xDAE62051u, 0x29898353u,
    0xD1E4040Eu, 0x228BA70Cu, 0xCCE268EFu, 0x3F8DCBEDu, 0xC7E04CB0u, 0x348FEFB2u,
    0xAEFF93D5u, 0x5D9030D7u, 0xA5FDB78Au, 0x56921488u, 0xB8FBDB6Bu, 0x4B947869u,
    0xB3F9FF34u, 0x40965C36u, 0x82F702A9u, 0x7198A1ABu, 0x89F526F6u, 0x7A9A85F4u,
    0x94F34A17u, 0x679CE915u, 0x9FF16E48u, 0x6C9ECD4Au, 0x46CCF4DDu, 0xB5A357DFu,
    0x4DCED082u, 0xBEA17380u, 0x50C8BC63u, 0xA3A71F61u, 0x5BCA983Cu, 0xA8A53B3Eu,
    0x6AC465A1u, 0x99ABC6A3u, 0x61C641FEu, 0x92A9E2FCu, 0x7CC02D1Fu, 0x8FAF8E1Du,
    0x77C20940u, 0x84ADAA42u, 0x1EDDD625u, 0xEDB27527u, 0x15DFF27Au, 0xE6B05178u,
    0x08D99E9Bu, 0xFBB63D99u, 0x03DBBAC4u, 0xF0B419C6u, 0x32D54759u, 0xC1BAE45Bu,
    0x39D76306u, 0xCAB8C004u, 0x24D10FE7u, 0xD7BEACE5u, 0x2FD32BB8u, 0xDCBC88BAu,
    0x7B775896u, 0x8818FB94u, 0x70757CC9u, 0x831ADFCBu, 0x6D731028u, 0x9E1CB32Au,
    0x66713477u, 0x951E9775u, 0x577FC9EAu, 0xA4106AE8u, 0x5C7DEDB5u, 0xAF124EB7u,
    0x417B8154u, 0xB2142256u, 0x4A79A50Bu, 0xB9160609u, 0x23667A6Eu, 0xD009D96Cu,
    0x28645E31u, 0xDB0BFD33u, 0x356232D0u, 0xC60D91D2u, 0x3E60168Fu, 0xCD0FB58Du,
    0x0F6EEB12u, 0xFC014810u, 0x046CCF4Du, 0xF7036C4Fu, 0x196AA3ACu, 0xEA0500AEu,
    0x126887F3u, 0xE10724F1u, 0xCB551D66u, 0x383ABE64u, 0xC0573939u, 0x33389A3Bu,
    0xDD5155D8u, 0x2E3EF6DAu, 0xD6537187u, 0x253CD285u, 0xE75D8C1Au, 0x14322F18u,
    0xEC5FA845u, 0x1F300B47u, 0xF159C4A4u, 0x023667A6u, 0xFA5BE0FBu, 0x093443F9u,
    0x93443F9Eu, 0x602B9C9Cu, 0x98461BC1u, 0x6B29B8C3u, 0x85407720u, 0x762FD422u,
    0x8E42537Fu, 0x7D2DF07Du, 0xBF4CAEE2u, 0x4C230DE0u, 0xB44E8ABDu, 0x472129BFu,
    0xA948E65Cu, 0x5A27455Eu, 0xA24AC203u, 0x51256101u,
};
inline uint32_t crcNodeTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
