// src/audio/stream/tile_cursor_0212.cpp
// ath engine 41.30-beta -- audio/stream
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <memory>
#include <array>
#include <vector>
#include <cstdlib>
#include <mutex>
#include <cstddef>
#include "ath/ui/layer_scheduler_01d5.h"
#include "ath/ui/region_set_0bd1.h"

namespace ath::audio {

static constexpr const char* kBuild_0212 = "41.30-beta";

// TileTableFast: reflected CRC table for polynomial 0xABCECF1B.
static const uint32_t kTileTableFast[256] = {
    0x00000000u, 0x23B7F995u, 0x476FF32Au, 0x64D80ABFu, 0x8EDFE654u, 0xAD681FC1u,
    0xC9B0157Eu, 0xEA07ECEBu, 0x4A22529Fu, 0x6995AB0Au, 0x0D4DA1B5u, 0x2EFA5820u,
    0xC4FDB4CBu, 0xE74A4D5Eu, 0x839247E1u, 0xA025BE74u, 0x9444A53Eu, 0xB7F35CABu,
    0xD32B5614u, 0xF09CAF81u, 0x1A9B436Au, 0x392CBAFFu, 0x5DF4B040u, 0x7E4349D5u,
    0xDE66F7A1u, 0xFDD10E34u, 0x9909048Bu, 0xBABEFD1Eu, 0x50B911F5u, 0x730EE860u,
    0x17D6E2DFu, 0x34611B4Au, 0x7F14D44Bu, 0x5CA32DDEu, 0x387B2761u, 0x1BCCDEF4u,
    0xF1CB321Fu, 0xD27CCB8Au, 0xB6A4C135u, 0x951338A0u, 0x353686D4u, 0x16817F41u,
    0x725975FEu, 0x51EE8C6Bu, 0xBBE96080u, 0x985E9915u, 0xFC8693AAu, 0xDF316A3Fu,
    0xEB507175u, 0xC8E788E0u, 0xAC3F825Fu, 0x8F887BCAu, 0x658F9721u, 0x46386EB4u,
    0x22E0640Bu, 0x01579D9Eu, 0xA17223EAu, 0x82C5DA7Fu, 0xE61DD0C0u, 0xC5AA2955u,
    0x2FADC5BEu, 0x0C1A3C2Bu, 0x68C23694u, 0x4B75CF01u, 0xFE29A896u, 0xDD9E5103u,
    0xB9465BBCu, 0x9AF1A229u, 0x70F64EC2u, 0x5341B757u, 0x3799BDE8u, 0x142E447Du,
    0xB40BFA09u, 0x97BC039Cu, 0xF3640923u, 0xD0D3F0B6u, 0x3AD41C5Du, 0x1963E5C8u,
    0x7DBBEF77u, 0x5E0C16E2u, 0x6A6D0DA8u, 0x49DAF43Du, 0x2D02FE82u, 0x0EB50717u,
    0xE4B2EBFCu, 0xC7051269u, 0xA3DD18D6u, 0x806AE143u, 0x204F5F37u, 0x03F8A6A2u,
    0x6720AC1Du, 0x44975588u, 0xAE90B963u, 0x8D2740F6u, 0xE9FF4A49u, 0xCA48B3DCu,
    0x813D7CDDu, 0xA28A8548u, 0xC6528FF7u, 0xE5E57662u, 0x0FE29A89u, 0x2C55631Cu,
    0x488D69A3u, 0x6B3A9036u, 0xCB1F2E42u, 0xE8A8D7D7u, 0x8C70DD68u, 0xAFC724FDu,
    0x45C0C816u, 0x66773183u, 0x02AF3B3Cu, 0x2118C2A9u, 0x1579D9E3u, 0x36CE2076u,
    0x52162AC9u, 0x71A1D35Cu, 0x9BA63FB7u, 0xB811C622u, 0xDCC9CC9Du, 0xFF7E3508u,
    0x5F5B8B7Cu, 0x7CEC72E9u, 0x18347856u, 0x3B8381C3u, 0xD1846D28u, 0xF23394BDu,
    0x96EB9E02u, 0xB55C6797u, 0xABCECF1Bu, 0x8879368Eu, 0xECA13C31u, 0xCF16C5A4u,
    0x2511294Fu, 0x06A6D0DAu, 0x627EDA65u, 0x41C923F0u, 0xE1EC9D84u, 0xC25B6411u,
    0xA6836EAEu, 0x8534973Bu, 0x6F337BD0u, 0x4C848245u, 0x285C88FAu, 0x0BEB716Fu,
    0x3F8A6A25u, 0x1C3D93B0u, 0x78E5990Fu, 0x5B52609Au, 0xB1558C71u, 0x92E275E4u,
    0xF63A7F5Bu, 0xD58D86CEu, 0x75A838BAu, 0x561FC12Fu, 0x32C7CB90u, 0x11703205u,
    0xFB77DEEEu, 0xD8C0277Bu, 0xBC182DC4u, 0x9FAFD451u, 0xD4DA1B50u, 0xF76DE2C5u,
    0x93B5E87Au, 0xB00211EFu, 0x5A05FD04u, 0x79B20491u, 0x1D6A0E2Eu, 0x3EDDF7BBu,
    0x9EF849CFu, 0xBD4FB05Au, 0xD997BAE5u, 0xFA204370u, 0x1027AF9Bu, 0x3390560Eu,
    0x57485CB1u, 0x74FFA524u, 0x409EBE6Eu, 0x632947FBu, 0x07F14D44u, 0x2446B4D1u,
    0xCE41583Au, 0xEDF6A1AFu, 0x892EAB10u, 0xAA995285u, 0x0ABCECF1u, 0x290B1564u,
    0x4DD31FDBu, 0x6E64E64Eu, 0x84630AA5u, 0xA7D4F330u, 0xC30CF98Fu, 0xE0BB001Au,
    0x55E7678Du, 0x76509E18u, 0x128894A7u, 0x313F6D32u, 0xDB3881D9u, 0xF88F784Cu,
    0x9C5772F3u, 0xBFE08B66u, 0x1FC53512u, 0x3C72CC87u, 0x58AAC638u, 0x7B1D3FADu,
    0x911AD346u, 0xB2AD2AD3u, 0xD675206Cu, 0xF5C2D9F9u, 0xC1A3C2B3u, 0xE2143B26u,
    0x86CC3199u, 0xA57BC80Cu, 0x4F7C24E7u, 0x6CCBDD72u, 0x0813D7CDu, 0x2BA42E58u,
    0x8B81902Cu, 0xA83669B9u, 0xCCEE6306u, 0xEF599A93u, 0x055E7678u, 0x26E98FEDu,
    0x42318552u, 0x61867CC7u, 0x2AF3B3C6u, 0x09444A53u, 0x6D9C40ECu, 0x4E2BB979u,
    0xA42C5592u, 0x879BAC07u, 0xE343A6B8u, 0xC0F45F2Du, 0x60D1E159u, 0x436618CCu,
    0x27BE1273u, 0x0409EBE6u, 0xEE0E070Du, 0xCDB9FE98u, 0xA961F427u, 0x8AD60DB2u,
    0xBEB716F8u, 0x9D00EF6Du, 0xF9D8E5D2u, 0xDA6F1C47u, 0x3068F0ACu, 0x13DF0939u,
    0x77070386u, 0x54B0FA13u, 0xF4954467u, 0xD722BDF2u, 0xB3FAB74Du, 0x904D4ED8u,
    0x7A4AA233u, 0x59FD5BA6u, 0x3D255119u, 0x1E92A88Cu,
};
inline uint32_t crcTileTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchTableEx: reflected CRC table for polynomial 0xF7781F15.
static const uint32_t kBatchTableEx[256] = {
    0x00000000u, 0x26B9D49Du, 0x4D73A93Au, 0x6BCA7DA7u, 0x9AE75274u, 0xBC5E86E9u,
    0xD794FB4Eu, 0xF12D2FD3u, 0xDB3E9AC3u, 0xFD874E5Eu, 0x964D33F9u, 0xB0F4E764u,
    0x41D9C8B7u, 0x67601C2Au, 0x0CAA618Du, 0x2A13B510u, 0x588D0BADu, 0x7E34DF30u,
    0x15FEA297u, 0x3347760Au, 0xC26A59D9u, 0xE4D38D44u, 0x8F19F0E3u, 0xA9A0247Eu,
    0x83B3916Eu, 0xA50A45F3u, 0xCEC03854u, 0xE879ECC9u, 0x1954C31Au, 0x3FED1787u,
    0x54276A20u, 0x729EBEBDu, 0xB11A175Au, 0x97A3C3C7u, 0xFC69BE60u, 0xDAD06AFDu,
    0x2BFD452Eu, 0x0D4491B3u, 0x668EEC14u, 0x40373889u, 0x6A248D99u, 0x4C9D5904u,
    0x275724A3u, 0x01EEF03Eu, 0xF0C3DFEDu, 0xD67A0B70u, 0xBDB076D7u, 0x9B09A24Au,
    0xE9971CF7u, 0xCF2EC86Au, 0xA4E4B5CDu, 0x825D6150u, 0x73704E83u, 0x55C99A1Eu,
    0x3E03E7B9u, 0x18BA3324u, 0x32A98634u, 0x141052A9u, 0x7FDA2F0Eu, 0x5963FB93u,
    0xA84ED440u, 0x8EF700DDu, 0xE53D7D7Au, 0xC384A9E7u, 0x8CC4109Fu, 0xAA7DC402u,
    0xC1B7B9A5u, 0xE70E6D38u, 0x162342EBu, 0x309A9676u, 0x5B50EBD1u, 0x7DE93F4Cu,
    0x57FA8A5Cu, 0x71435EC1u, 0x1A892366u, 0x3C30F7FBu, 0xCD1DD828u, 0xEBA40CB5u,
    0x806E7112u, 0xA6D7A58Fu, 0xD4491B32u, 0xF2F0CFAFu, 0x993AB208u, 0xBF836695u,
    0x4EAE4946u, 0x68179DDBu, 0x03DDE07Cu, 0x256434E1u, 0x0F7781F1u, 0x29CE556Cu,
    0x420428CBu, 0x64BDFC56u, 0x9590D385u, 0xB3290718u, 0xD8E37ABFu, 0xFE5AAE22u,
    0x3DDE07C5u, 0x1B67D358u, 0x70ADAEFFu, 0x56147A62u, 0xA73955B1u, 0x8180812Cu,
    0xEA4AFC8Bu, 0xCCF32816u, 0xE6E09D06u, 0xC059499Bu, 0xAB93343Cu, 0x8D2AE0A1u,
    0x7C07CF72u, 0x5ABE1BEFu, 0x31746648u, 0x17CDB2D5u, 0x65530C68u, 0x43EAD8F5u,
    0x2820A552u, 0x0E9971CFu, 0xFFB45E1Cu, 0xD90D8A81u, 0xB2C7F726u, 0x947E23BBu,
    0xBE6D96ABu, 0x98D44236u, 0xF31E3F91u, 0xD5A7EB0Cu, 0x248AC4DFu, 0x02331042u,
    0x69F96DE5u, 0x4F40B978u, 0xF7781F15u, 0xD1C1CB88u, 0xBA0BB62Fu, 0x9CB262B2u,
    0x6D9F4D61u, 0x4B2699FCu, 0x20ECE45Bu, 0x065530C6u, 0x2C4685D6u, 0x0AFF514Bu,
    0x61352CECu, 0x478CF871u, 0xB6A1D7A2u, 0x9018033Fu, 0xFBD27E98u, 0xDD6BAA05u,
    0xAFF514B8u, 0x894CC025u, 0xE286BD82u, 0xC43F691Fu, 0x351246CCu, 0x13AB9251u,
    0x7861EFF6u, 0x5ED83B6Bu, 0x74CB8E7Bu, 0x52725AE6u, 0x39B82741u, 0x1F01F3DCu,
    0xEE2CDC0Fu, 0xC8950892u, 0xA35F7535u, 0x85E6A1A8u, 0x4662084Fu, 0x60DBDCD2u,
    0x0B11A175u, 0x2DA875E8u, 0xDC855A3Bu, 0xFA3C8EA6u, 0x91F6F301u, 0xB74F279Cu,
    0x9D5C928Cu, 0xBBE54611u, 0xD02F3BB6u, 0xF696EF2Bu, 0x07BBC0F8u, 0x21021465u,
    0x4AC869C2u, 0x6C71BD5Fu, 0x1EEF03E2u, 0x3856D77Fu, 0x539CAAD8u, 0x75257E45u,
    0x84085196u, 0xA2B1850Bu, 0xC97BF8ACu, 0xEFC22C31u, 0xC5D19921u, 0xE3684DBCu,
    0x88A2301Bu, 0xAE1BE486u, 0x5F36CB55u, 0x798F1FC8u, 0x1245626Fu, 0x34FCB6F2u,
    0x7BBC0F8Au, 0x5D05DB17u, 0x36CFA6B0u, 0x1076722Du, 0xE15B5DFEu, 0xC7E28963u,
    0xAC28F4C4u, 0x8A912059u, 0xA0829549u, 0x863B41D4u, 0xEDF13C73u, 0xCB48E8EEu,
    0x3A65C73Du, 0x1CDC13A0u, 0x77166E07u, 0x51AFBA9Au, 0x23310427u, 0x0588D0BAu,
    0x6E42AD1Du, 0x48FB7980u, 0xB9D65653u, 0x9F6F82CEu, 0xF4A5FF69u, 0xD21C2BF4u,
    0xF80F9EE4u, 0xDEB64A79u, 0xB57C37DEu, 0x93C5E343u, 0x62E8CC90u, 0x4451180Du,
    0x2F9B65AAu, 0x0922B137u, 0xCAA618D0u, 0xEC1FCC4Du, 0x87D5B1EAu, 0xA16C6577u,
    0x50414AA4u, 0x76F89E39u, 0x1D32E39Eu, 0x3B8B3703u, 0x11988213u, 0x3721568Eu,
    0x5CEB2B29u, 0x7A52FFB4u, 0x8B7FD067u, 0xADC604FAu, 0xC60C795Du, 0xE0B5ADC0u,
    0x922B137Du, 0xB492C7E0u, 0xDF58BA47u, 0xF9E16EDAu, 0x08CC4109u, 0x2E759594u,
    0x45BFE833u, 0x63063CAEu, 0x491589BEu, 0x6FAC5D23u, 0x04662084u, 0x22DFF419u,
    0xD3F2DBCAu, 0xF54B0F57u, 0x9E8172F0u, 0xB838A66Du,
};
inline uint32_t crcBatchTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ShardTable: reflected CRC table for polynomial 0x24DE9683.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x30BD210Du, 0x28C76F1Du, 0x187A4E10u, 0x1833F33Du, 0x288ED230u,
    0x30F49C20u, 0x0049BD2Du, 0x3067E67Au, 0x00DAC777u, 0x18A08967u, 0x281DA86Au,
    0x28541547u, 0x18E9344Au, 0x00937A5Au, 0x302E5B57u, 0x2972E1F3u, 0x19CFC0FEu,
    0x01B58EEEu, 0x3108AFE3u, 0x314112CEu, 0x01FC33C3u, 0x19867DD3u, 0x293B5CDEu,
    0x19150789u, 0x29A82684u, 0x31D26894u, 0x016F4999u, 0x0126F4B4u, 0x319BD5B9u,
    0x29E19BA9u, 0x195CBAA4u, 0x1B58EEE1u, 0x2BE5CFECu, 0x339F81FCu, 0x0322A0F1u,
    0x036B1DDCu, 0x33D63CD1u, 0x2BAC72C1u, 0x1B1153CCu, 0x2B3F089Bu, 0x1B822996u,
    0x03F86786u, 0x3345468Bu, 0x330CFBA6u, 0x03B1DAABu, 0x1BCB94BBu, 0x2B76B5B6u,
    0x322A0F12u, 0x02972E1Fu, 0x1AED600Fu, 0x2A504102u, 0x2A19FC2Fu, 0x1AA4DD22u,
    0x02DE9332u, 0x3263B23Fu, 0x024DE968u, 0x32F0C865u, 0x2A8A8675u, 0x1A37A778u,
    0x1A7E1A55u, 0x2AC33B58u, 0x32B97548u, 0x02045445u, 0x36B1DDC2u, 0x060CFCCFu,
    0x1E76B2DFu, 0x2ECB93D2u, 0x2E822EFFu, 0x1E3F0FF2u, 0x064541E2u, 0x36F860EFu,
    0x06D63BB8u, 0x366B1AB5u, 0x2E1154A5u, 0x1EAC75A8u, 0x1EE5C885u, 0x2E58E988u,
    0x3622A798u, 0x069F8695u, 0x1FC33C31u, 0x2F7E1D3Cu, 0x3704532Cu, 0x07B97221u,
    0x07F0CF0Cu, 0x374DEE01u, 0x2F37A011u, 0x1F8A811Cu, 0x2FA4DA4Bu, 0x1F19FB46u,
    0x0763B556u, 0x37DE945Bu, 0x37972976u, 0x072A087Bu, 0x1F50466Bu, 0x2FED6766u,
    0x2DE93323u, 0x1D54122Eu, 0x052E5C3Eu, 0x35937D33u, 0x35DAC01Eu, 0x0567E113u,
    0x1D1DAF03u, 0x2DA08E0Eu, 0x1D8ED559u, 0x2D33F454u, 0x3549BA44u, 0x05F49B49u,
    0x05BD2664u, 0x35000769u, 0x2D7A4979u, 0x1DC76874u, 0x049BD2D0u, 0x3426F3DDu,
    0x2C5CBDCDu, 0x1CE19CC0u, 0x1CA821EDu, 0x2C1500E0u, 0x346F4EF0u, 0x04D26FFDu,
    0x34FC34AAu, 0x044115A7u, 0x1C3B5BB7u, 0x2C867ABAu, 0x2CCFC797u, 0x1C72E69Au,
    0x0408A88Au, 0x34B58987u, 0x24DE9683u, 0x1463B78Eu, 0x0C19F99Eu, 0x3CA4D893u,
    0x3CED65BEu, 0x0C5044B3u, 0x142A0AA3u, 0x24972BAEu, 0x14B970F9u, 0x240451F4u,
    0x3C7E1FE4u, 0x0CC33EE9u, 0x0C8A83C4u, 0x3C37A2C9u, 0x244DECD9u, 0x14F0CDD4u,
    0x0DAC7770u, 0x3D11567Du, 0x256B186Du, 0x15D63960u, 0x159F844Du, 0x2522A540u,
    0x3D58EB50u, 0x0DE5CA5Du, 0x3DCB910Au, 0x0D76B007u, 0x150CFE17u, 0x25B1DF1Au,
    0x25F86237u, 0x1545433Au, 0x0D3F0D2Au, 0x3D822C27u, 0x3F867862u, 0x0F3B596Fu,
    0x1741177Fu, 0x27FC3672u, 0x27B58B5Fu, 0x1708AA52u, 0x0F72E442u, 0x3FCFC54Fu,
    0x0FE19E18u, 0x3F5CBF15u, 0x2726F105u, 0x179BD008u, 0x17D26D25u, 0x276F4C28u,
    0x3F150238u, 0x0FA82335u, 0x16F49991u, 0x2649B89Cu, 0x3E33F68Cu, 0x0E8ED781u,
    0x0EC76AACu, 0x3E7A4BA1u, 0x260005B1u, 0x16BD24BCu, 0x26937FEBu, 0x162E5EE6u,
    0x0E5410F6u, 0x3EE931FBu, 0x3EA08CD6u, 0x0E1DADDBu, 0x1667E3CBu, 0x26DAC2C6u,
    0x126F4B41u, 0x22D26A4Cu, 0x3AA8245Cu, 0x0A150551u, 0x0A5CB87Cu, 0x3AE19971u,
    0x229BD761u, 0x1226F66Cu, 0x2208AD3Bu, 0x12B58C36u, 0x0ACFC226u, 0x3A72E32Bu,
    0x3A3B5E06u, 0x0A867F0Bu, 0x12FC311Bu, 0x22411016u, 0x3B1DAAB2u, 0x0BA08BBFu,
    0x13DAC5AFu, 0x2367E4A2u, 0x232E598Fu, 0x13937882u, 0x0BE93692u, 0x3B54179Fu,
    0x0B7A4CC8u, 0x3BC76DC5u, 0x23BD23D5u, 0x130002D8u, 0x1349BFF5u, 0x23F49EF8u,
    0x3B8ED0E8u, 0x0B33F1E5u, 0x0937A5A0u, 0x398A84ADu, 0x21F0CABDu, 0x114DEBB0u,
    0x1104569Du, 0x21B97790u, 0x39C33980u, 0x097E188Du, 0x395043DAu, 0x09ED62D7u,
    0x11972CC7u, 0x212A0DCAu, 0x2163B0E7u, 0x11DE91EAu, 0x09A4DFFAu, 0x3919FEF7u,
    0x20454453u, 0x10F8655Eu, 0x08822B4Eu, 0x383F0A43u, 0x3876B76Eu, 0x08CB9663u,
    0x10B1D873u, 0x200CF97Eu, 0x1022A229u, 0x209F8324u, 0x38E5CD34u, 0x0858EC39u,
    0x08115114u, 0x38AC7019u, 0x20D63E09u, 0x106B1F04u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenCodecStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenCodecStable {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LaneGrid {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactSampler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ContactSampler {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTableMt: reflected CRC table for polynomial 0x0E48922F.
static const uint32_t kAnchorTableMt[256] = {
    0x00000000u, 0x03B797E7u, 0x076F2FCEu, 0x04D8B829u, 0x0EDE5F9Cu, 0x0D69C87Bu,
    0x09B17052u, 0x0A06E7B5u, 0x012D9B67u, 0x029A0C80u, 0x0642B4A9u, 0x05F5234Eu,
    0x0FF3C4FBu, 0x0C44531Cu, 0x089CEB35u, 0x0B2B7CD2u, 0x025B36CEu, 0x01ECA129u,
    0x05341900u, 0x06838EE7u, 0x0C856952u, 0x0F32FEB5u, 0x0BEA469Cu, 0x085DD17Bu,
    0x0376ADA9u, 0x00C13A4Eu, 0x04198267u, 0x07AE1580u, 0x0DA8F235u, 0x0E1F65D2u,
    0x0AC7DDFBu, 0x09704A1Cu, 0x04B66D9Cu, 0x0701FA7Bu, 0x03D94252u, 0x006ED5B5u,
    0x0A683200u, 0x09DFA5E7u, 0x0D071DCEu, 0x0EB08A29u, 0x059BF6FBu, 0x062C611Cu,
    0x02F4D935u, 0x01434ED2u, 0x0B45A967u, 0x08F23E80u, 0x0C2A86A9u, 0x0F9D114Eu,
    0x06ED5B52u, 0x055ACCB5u, 0x0182749Cu, 0x0235E37Bu, 0x083304CEu, 0x0B849329u,
    0x0F5C2B00u, 0x0CEBBCE7u, 0x07C0C035u, 0x047757D2u, 0x00AFEFFBu, 0x0318781Cu,
    0x091E9FA9u, 0x0AA9084Eu, 0x0E71B067u, 0x0DC62780u, 0x096CDB38u, 0x0ADB4CDFu,
    0x0E03F4F6u, 0x0DB46311u, 0x07B284A4u, 0x04051343u, 0x00DDAB6Au, 0x036A3C8Du,
    0x0841405Fu, 0x0BF6D7B8u, 0x0F2E6F91u, 0x0C99F876u, 0x069F1FC3u, 0x05288824u,
    0x01F0300Du, 0x0247A7EAu, 0x0B37EDF6u, 0x08807A11u, 0x0C58C238u, 0x0FEF55DFu,
    0x05E9B26Au, 0x065E258Du, 0x02869DA4u, 0x01310A43u, 0x0A1A7691u, 0x09ADE176u,
    0x0D75595Fu, 0x0EC2CEB8u, 0x04C4290Du, 0x0773BEEAu, 0x03AB06C3u, 0x001C9124u,
    0x0DDAB6A4u, 0x0E6D2143u, 0x0AB5996Au, 0x09020E8Du, 0x0304E938u, 0x00B37EDFu,
    0x046BC6F6u, 0x07DC5111u, 0x0CF72DC3u, 0x0F40BA24u, 0x0B98020Du, 0x082F95EAu,
    0x0229725Fu, 0x019EE5B8u, 0x05465D91u, 0x06F1CA76u, 0x0F81806Au, 0x0C36178Du,
    0x08EEAFA4u, 0x0B593843u, 0x015FDFF6u, 0x02E84811u, 0x0630F038u, 0x058767DFu,
    0x0EAC1B0Du, 0x0D1B8CEAu, 0x09C334C3u, 0x0A74A324u, 0x00724491u, 0x03C5D376u,
    0x071D6B5Fu, 0x04AAFCB8u, 0x0E48922Fu, 0x0DFF05C8u, 0x0927BDE1u, 0x0A902A06u,
    0x0096CDB3u, 0x03215A54u, 0x07F9E27Du, 0x044E759Au, 0x0F650948u, 0x0CD29EAFu,
    0x080A2686u, 0x0BBDB161u, 0x01BB56D4u, 0x020CC133u, 0x06D4791Au, 0x0563EEFDu,
    0x0C13A4E1u, 0x0FA43306u, 0x0B7C8B2Fu, 0x08CB1CC8u, 0x02CDFB7Du, 0x017A6C9Au,
    0x05A2D4B3u, 0x06154354u, 0x0D3E3F86u, 0x0E89A861u, 0x0A511048u, 0x09E687AFu,
    0x03E0601Au, 0x0057F7FDu, 0x048F4FD4u, 0x0738D833u, 0x0AFEFFB3u, 0x09496854u,
    0x0D91D07Du, 0x0E26479Au, 0x0420A02Fu, 0x079737C8u, 0x034F8FE1u, 0x00F81806u,
    0x0BD364D4u, 0x0864F333u, 0x0CBC4B1Au, 0x0F0BDCFDu, 0x050D3B48u, 0x06BAACAFu,
    0x02621486u, 0x01D58361u, 0x08A5C97Du, 0x0B125E9Au, 0x0FCAE6B3u, 0x0C7D7154u,
    0x067B96E1u, 0x05CC0106u, 0x0114B92Fu, 0x02A32EC8u, 0x0988521Au, 0x0A3FC5FDu,
    0x0EE77DD4u, 0x0D50EA33u, 0x07560D86u, 0x04E19A61u, 0x00392248u, 0x038EB5AFu,
    0x07244917u, 0x0493DEF0u, 0x004B66D9u, 0x03FCF13Eu, 0x09FA168Bu, 0x0A4D816Cu,
    0x0E953945u, 0x0D22AEA2u, 0x0609D270u, 0x05BE4597u, 0x0166FDBEu, 0x02D16A59u,
    0x08D78DECu, 0x0B601A0Bu, 0x0FB8A222u, 0x0C0F35C5u, 0x057F7FD9u, 0x06C8E83Eu,
    0x02105017u, 0x01A7C7F0u, 0x0BA12045u, 0x0816B7A2u, 0x0CCE0F8Bu, 0x0F79986Cu,
    0x0452E4BEu, 0x07E57359u, 0x033DCB70u, 0x008A5C97u, 0x0A8CBB22u, 0x093B2CC5u,
    0x0DE394ECu, 0x0E54030Bu, 0x0392248Bu, 0x0025B36Cu, 0x04FD0B45u, 0x074A9CA2u,
    0x0D4C7B17u, 0x0EFBECF0u, 0x0A2354D9u, 0x0994C33Eu, 0x02BFBFECu, 0x0108280Bu,
    0x05D09022u, 0x066707C5u, 0x0C61E070u, 0x0FD67797u, 0x0B0ECFBEu, 0x08B95859u,
    0x01C91245u, 0x027E85A2u, 0x06A63D8Bu, 0x0511AA6Cu, 0x0F174DD9u, 0x0CA0DA3Eu,
    0x08786217u, 0x0BCFF5F0u, 0x00E48922u, 0x03531EC5u, 0x078BA6ECu, 0x043C310Bu,
    0x0E3AD6BEu, 0x0D8D4159u, 0x0955F970u, 0x0AE26E97u,
};
inline uint32_t crcAnchorTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBatchMixFast(const void* data, size_t n, uint32_t seed = 0x4E7F461Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x85F933B5u; k = (k << 16) | (k >> 16); k *= 0xC6BE1E77u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD77BE593u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x85F933B5u; t = (t << 16) | (t >> 16); t *= 0xC6BE1E77u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleState : uint16_t {
    Static = 0,
    Streaming = 4,
    OneShot = 2,
    Open = 3,
    Resident = 5,
    Late = 6,
    Resolved = 7,
    Faded = 8,
    Dynamic = 9,
    Locked = 36,
    Acked = 10,
    Stalled = 11,
    Closed = 48,
    Predicted = 13
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Static: return "Static";
        case HandleState::Streaming: return "Streaming";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Open: return "Open";
        case HandleState::Resident: return "Resident";
        case HandleState::Late: return "Late";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Faded: return "Faded";
        case HandleState::Dynamic: return "Dynamic";
        case HandleState::Locked: return "Locked";
        case HandleState::Acked: return "Acked";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Closed: return "Closed";
        case HandleState::Predicted: return "Predicted";
    }
    return "?";
}

enum class ShardKind : uint16_t {
    Pending = 0,
    None = 1,
    Looping = 4,
    Ducked = 12,
    OneShot = 5,
    Occluded = 10,
    Locked = 6,
    Draining = 7,
    Unique = 8,
    Duplicate = 9,
    Awake = 20,
    Active = 44,
    Lost = 24,
    Corrected = 13,
    Sensor = 56,
    Clean = 15,
    Idle = 16,
    Culled = 68,
    Predicted = 72,
    Visible = 38,
    Evicted = 40,
    Dirty = 21,
    Sequenced = 88,
    Ready = 92
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Pending: return "Pending";
        case ShardKind::None: return "None";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Active: return "Active";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Visible: return "Visible";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Ready: return "Ready";
    }
    return "?";
}

// NodeTable: reflected CRC table for polynomial 0xD225B019.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x095FAB21u, 0x12BF5642u, 0x1BE0FD63u, 0x257EAC84u, 0x2C2107A5u,
    0x37C1FAC6u, 0x3E9E51E7u, 0x4AFD5908u, 0x43A2F229u, 0x58420F4Au, 0x511DA46Bu,
    0x6F83F58Cu, 0x66DC5EADu, 0x7D3CA3CEu, 0x746308EFu, 0x95FAB210u, 0x9CA51931u,
    0x8745E452u, 0x8E1A4F73u, 0xB0841E94u, 0xB9DBB5B5u, 0xA23B48D6u, 0xAB64E3F7u,
    0xDF07EB18u, 0xD6584039u, 0xCDB8BD5Au, 0xC4E7167Bu, 0xFA79479Cu, 0xF326ECBDu,
    0xE8C611DEu, 0xE199BAFFu, 0x8FBE0413u, 0x86E1AF32u, 0x9D015251u, 0x945EF970u,
    0xAAC0A897u, 0xA39F03B6u, 0xB87FFED5u, 0xB12055F4u, 0xC5435D1Bu, 0xCC1CF63Au,
    0xD7FC0B59u, 0xDEA3A078u, 0xE03DF19Fu, 0xE9625ABEu, 0xF282A7DDu, 0xFBDD0CFCu,
    0x1A44B603u, 0x131B1D22u, 0x08FBE041u, 0x01A44B60u, 0x3F3A1A87u, 0x3665B1A6u,
    0x2D854CC5u, 0x24DAE7E4u, 0x50B9EF0Bu, 0x59E6442Au, 0x4206B949u, 0x4B591268u,
    0x75C7438Fu, 0x7C98E8AEu, 0x677815CDu, 0x6E27BEECu, 0xBB376815u, 0xB268C334u,
    0xA9883E57u, 0xA0D79576u, 0x9E49C491u, 0x97166FB0u, 0x8CF692D3u, 0x85A939F2u,
    0xF1CA311Du, 0xF8959A3Cu, 0xE375675Fu, 0xEA2ACC7Eu, 0xD4B49D99u, 0xDDEB36B8u,
    0xC60BCBDBu, 0xCF5460FAu, 0x2ECDDA05u, 0x27927124u, 0x3C728C47u, 0x352D2766u,
    0x0BB37681u, 0x02ECDDA0u, 0x190C20C3u, 0x10538BE2u, 0x6430830Du, 0x6D6F282Cu,
    0x768FD54Fu, 0x7FD07E6Eu, 0x414E2F89u, 0x481184A8u, 0x53F179CBu, 0x5AAED2EAu,
    0x34896C06u, 0x3DD6C727u, 0x26363A44u, 0x2F699165u, 0x11F7C082u, 0x18A86BA3u,
    0x034896C0u, 0x0A173DE1u, 0x7E74350Eu, 0x772B9E2Fu, 0x6CCB634Cu, 0x6594C86Du,
    0x5B0A998Au, 0x525532ABu, 0x49B5CFC8u, 0x40EA64E9u, 0xA173DE16u, 0xA82C7537u,
    0xB3CC8854u, 0xBA932375u, 0x840D7292u, 0x8D52D9B3u, 0x96B224D0u, 0x9FED8FF1u,
    0xEB8E871Eu, 0xE2D12C3Fu, 0xF931D15Cu, 0xF06E7A7Du, 0xCEF02B9Au, 0xC7AF80BBu,
    0xDC4F7DD8u, 0xD510D6F9u, 0xD225B019u, 0xDB7A1B38u, 0xC09AE65Bu, 0xC9C54D7Au,
    0xF75B1C9Du, 0xFE04B7BCu, 0xE5E44ADFu, 0xECBBE1FEu, 0x98D8E911u, 0x91874230u,
    0x8A67BF53u, 0x83381472u, 0xBDA64595u, 0xB4F9EEB4u, 0xAF1913D7u, 0xA646B8F6u,
    0x47DF0209u, 0x4E80A928u, 0x5560544Bu, 0x5C3FFF6Au, 0x62A1AE8Du, 0x6BFE05ACu,
    0x701EF8CFu, 0x794153EEu, 0x0D225B01u, 0x047DF020u, 0x1F9D0D43u, 0x16C2A662u,
    0x285CF785u, 0x21035CA4u, 0x3AE3A1C7u, 0x33BC0AE6u, 0x5D9BB40Au, 0x54C41F2Bu,
    0x4F24E248u, 0x467B4969u, 0x78E5188Eu, 0x71BAB3AFu, 0x6A5A4ECCu, 0x6305E5EDu,
    0x1766ED02u, 0x1E394623u, 0x05D9BB40u, 0x0C861061u, 0x32184186u, 0x3B47EAA7u,
    0x20A717C4u, 0x29F8BCE5u, 0xC861061Au, 0xC13EAD3Bu, 0xDADE5058u, 0xD381FB79u,
    0xED1FAA9Eu, 0xE44001BFu, 0xFFA0FCDCu, 0xF6FF57FDu, 0x829C5F12u, 0x8BC3F433u,
    0x90230950u, 0x997CA271u, 0xA7E2F396u, 0xAEBD58B7u, 0xB55DA5D4u, 0xBC020EF5u,
    0x6912D80Cu, 0x604D732Du, 0x7BAD8E4Eu, 0x72F2256Fu, 0x4C6C7488u, 0x4533DFA9u,
    0x5ED322CAu, 0x578C89EBu, 0x23EF8104u, 0x2AB02A25u, 0x3150D746u, 0x380F7C67u,
    0x06912D80u, 0x0FCE86A1u, 0x142E7BC2u, 0x1D71D0E3u, 0xFCE86A1Cu, 0xF5B7C13Du,
    0xEE573C5Eu, 0xE708977Fu, 0xD996C698u, 0xD0C96DB9u, 0xCB2990DAu, 0xC2763BFBu,
    0xB6153314u, 0xBF4A9835u, 0xA4AA6556u, 0xADF5CE77u, 0x936B9F90u, 0x9A3434B1u,
    0x81D4C9D2u, 0x888B62F3u, 0xE6ACDC1Fu, 0xEFF3773Eu, 0xF4138A5Du, 0xFD4C217Cu,
    0xC3D2709Bu, 0xCA8DDBBAu, 0xD16D26D9u, 0xD8328DF8u, 0xAC518517u, 0xA50E2E36u,
    0xBEEED355u, 0xB7B17874u, 0x892F2993u, 0x807082B2u, 0x9B907FD1u, 0x92CFD4F0u,
    0x73566E0Fu, 0x7A09C52Eu, 0x61E9384Du, 0x68B6936Cu, 0x5628C28Bu, 0x5F7769AAu,
    0x449794C9u, 0x4DC83FE8u, 0x39AB3707u, 0x30F49C26u, 0x2B146145u, 0x224BCA64u,
    0x1CD59B83u, 0x158A30A2u, 0x0E6ACDC1u, 0x073566E0u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileTable: reflected CRC table for polynomial 0x3DCC22E1.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x0A748713u, 0x14E90E26u, 0x1E9D8935u, 0x29D21C4Cu, 0x23A69B5Fu,
    0x3D3B126Au, 0x374F9579u, 0x283C7D5Bu, 0x2248FA48u, 0x3CD5737Du, 0x36A1F46Eu,
    0x01EE6117u, 0x0B9AE604u, 0x15076F31u, 0x1F73E822u, 0x2BE0BF75u, 0x21943866u,
    0x3F09B153u, 0x357D3640u, 0x0232A339u, 0x0846242Au, 0x16DBAD1Fu, 0x1CAF2A0Cu,
    0x03DCC22Eu, 0x09A8453Du, 0x1735CC08u, 0x1D414B1Bu, 0x2A0EDE62u, 0x207A5971u,
    0x3EE7D044u, 0x34935757u, 0x2C593B29u, 0x262DBC3Au, 0x38B0350Fu, 0x32C4B21Cu,
    0x058B2765u, 0x0FFFA076u, 0x11622943u, 0x1B16AE50u, 0x04654672u, 0x0E11C161u,
    0x108C4854u, 0x1AF8CF47u, 0x2DB75A3Eu, 0x27C3DD2Du, 0x395E5418u, 0x332AD30Bu,
    0x07B9845Cu, 0x0DCD034Fu, 0x13508A7Au, 0x19240D69u, 0x2E6B9810u, 0x241F1F03u,
    0x3A829636u, 0x30F61125u, 0x2F85F907u, 0x25F17E14u, 0x3B6CF721u, 0x31187032u,
    0x0657E54Bu, 0x0C236258u, 0x12BEEB6Du, 0x18CA6C7Eu, 0x232A3391u, 0x295EB482u,
    0x37C33DB7u, 0x3DB7BAA4u, 0x0AF82FDDu, 0x008CA8CEu, 0x1E1121FBu, 0x1465A6E8u,
    0x0B164ECAu, 0x0162C9D9u, 0x1FFF40ECu, 0x158BC7FFu, 0x22C45286u, 0x28B0D595u,
    0x362D5CA0u, 0x3C59DBB3u, 0x08CA8CE4u, 0x02BE0BF7u, 0x1C2382C2u, 0x165705D1u,
    0x211890A8u, 0x2B6C17BBu, 0x35F19E8Eu, 0x3F85199Du, 0x20F6F1BFu, 0x2A8276ACu,
    0x341FFF99u, 0x3E6B788Au, 0x0924EDF3u, 0x03506AE0u, 0x1DCDE3D5u, 0x17B964C6u,
    0x0F7308B8u, 0x05078FABu, 0x1B9A069Eu, 0x11EE818Du, 0x26A114F4u, 0x2CD593E7u,
    0x32481AD2u, 0x383C9DC1u, 0x274F75E3u, 0x2D3BF2F0u, 0x33A67BC5u, 0x39D2FCD6u,
    0x0E9D69AFu, 0x04E9EEBCu, 0x1A746789u, 0x1000E09Au, 0x2493B7CDu, 0x2EE730DEu,
    0x307AB9EBu, 0x3A0E3EF8u, 0x0D41AB81u, 0x07352C92u, 0x19A8A5A7u, 0x13DC22B4u,
    0x0CAFCA96u, 0x06DB4D85u, 0x1846C4B0u, 0x123243A3u, 0x257DD6DAu, 0x2F0951C9u,
    0x3194D8FCu, 0x3BE05FEFu, 0x3DCC22E1u, 0x37B8A5F2u, 0x29252CC7u, 0x2351ABD4u,
    0x141E3EADu, 0x1E6AB9BEu, 0x00F7308Bu, 0x0A83B798u, 0x15F05FBAu, 0x1F84D8A9u,
    0x0119519Cu, 0x0B6DD68Fu, 0x3C2243F6u, 0x3656C4E5u, 0x28CB4DD0u, 0x22BFCAC3u,
    0x162C9D94u, 0x1C581A87u, 0x02C593B2u, 0x08B114A1u, 0x3FFE81D8u, 0x358A06CBu,
    0x2B178FFEu, 0x216308EDu, 0x3E10E0CFu, 0x346467DCu, 0x2AF9EEE9u, 0x208D69FAu,
    0x17C2FC83u, 0x1DB67B90u, 0x032BF2A5u, 0x095F75B6u, 0x119519C8u, 0x1BE19EDBu,
    0x057C17EEu, 0x0F0890FDu, 0x38470584u, 0x32338297u, 0x2CAE0BA2u, 0x26DA8CB1u,
    0x39A96493u, 0x33DDE380u, 0x2D406AB5u, 0x2734EDA6u, 0x107B78DFu, 0x1A0FFFCCu,
    0x049276F9u, 0x0EE6F1EAu, 0x3A75A6BDu, 0x300121AEu, 0x2E9CA89Bu, 0x24E82F88u,
    0x13A7BAF1u, 0x19D33DE2u, 0x074EB4D7u, 0x0D3A33C4u, 0x1249DBE6u, 0x183D5CF5u,
    0x06A0D5C0u, 0x0CD452D3u, 0x3B9BC7AAu, 0x31EF40B9u, 0x2F72C98Cu, 0x25064E9Fu,
    0x1EE61170u, 0x14929663u, 0x0A0F1F56u, 0x007B9845u, 0x37340D3Cu, 0x3D408A2Fu,
    0x23DD031Au, 0x29A98409u, 0x36DA6C2Bu, 0x3CAEEB38u, 0x2233620Du, 0x2847E51Eu,
    0x1F087067u, 0x157CF774u, 0x0BE17E41u, 0x0195F952u, 0x3506AE05u, 0x3F722916u,
    0x21EFA023u, 0x2B9B2730u, 0x1CD4B249u, 0x16A0355Au, 0x083DBC6Fu, 0x02493B7Cu,
    0x1D3AD35Eu, 0x174E544Du, 0x09D3DD78u, 0x03A75A6Bu, 0x34E8CF12u, 0x3E9C4801u,
    0x2001C134u, 0x2A754627u, 0x32BF2A59u, 0x38CBAD4Au, 0x2656247Fu, 0x2C22A36Cu,
    0x1B6D3615u, 0x1119B106u, 0x0F843833u, 0x05F0BF20u, 0x1A835702u, 0x10F7D011u,
    0x0E6A5924u, 0x041EDE37u, 0x33514B4Eu, 0x3925CC5Du, 0x27B84568u, 0x2DCCC27Bu,
    0x195F952Cu, 0x132B123Fu, 0x0DB69B0Au, 0x07C21C19u, 0x308D8960u, 0x3AF90E73u,
    0x24648746u, 0x2E100055u, 0x3163E877u, 0x3B176F64u, 0x258AE651u, 0x2FFE6142u,
    0x18B1F43Bu, 0x12C57328u, 0x0C58FA1Du, 0x062C7D0Eu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceInputMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixer {
public:
    void add(const VoiceInputMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixer> voices_;
};

// ShardMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixer> voices_;
};

// ChannelTable: reflected CRC table for polynomial 0xC7A3317D.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0xF2E72E0Eu, 0x6A883EE7u, 0x986F10E9u, 0xD5107DCEu, 0x27F753C0u,
    0xBF984329u, 0x4D7F6D27u, 0x25669967u, 0xD781B769u, 0x4FEEA780u, 0xBD09898Eu,
    0xF076E4A9u, 0x0291CAA7u, 0x9AFEDA4Eu, 0x6819F440u, 0x4ACD32CEu, 0xB82A1CC0u,
    0x20450C29u, 0xD2A22227u, 0x9FDD4F00u, 0x6D3A610Eu, 0xF55571E7u, 0x07B25FE9u,
    0x6FABABA9u, 0x9D4C85A7u, 0x0523954Eu, 0xF7C4BB40u, 0xBABBD667u, 0x485CF869u,
    0xD033E880u, 0x22D4C68Eu, 0x959A659Cu, 0x677D4B92u, 0xFF125B7Bu, 0x0DF57575u,
    0x408A1852u, 0xB26D365Cu, 0x2A0226B5u, 0xD8E508BBu, 0xB0FCFCFBu, 0x421BD2F5u,
    0xDA74C21Cu, 0x2893EC12u, 0x65EC8135u, 0x970BAF3Bu, 0x0F64BFD2u, 0xFD8391DCu,
    0xDF575752u, 0x2DB0795Cu, 0xB5DF69B5u, 0x473847BBu, 0x0A472A9Cu, 0xF8A00492u,
    0x60CF147Bu, 0x92283A75u, 0xFA31CE35u, 0x08D6E03Bu, 0x90B9F0D2u, 0x625EDEDCu,
    0x2F21B3FBu, 0xDDC69DF5u, 0x45A98D1Cu, 0xB74EA312u, 0xA472A9C3u, 0x569587CDu,
    0xCEFA9724u, 0x3C1DB92Au, 0x7162D40Du, 0x8385FA03u, 0x1BEAEAEAu, 0xE90DC4E4u,
    0x811430A4u, 0x73F31EAAu, 0xEB9C0E43u, 0x197B204Du, 0x54044D6Au, 0xA6E36364u,
    0x3E8C738Du, 0xCC6B5D83u, 0xEEBF9B0Du, 0x1C58B503u, 0x8437A5EAu, 0x76D08BE4u,
    0x3BAFE6C3u, 0xC948C8CDu, 0x5127D824u, 0xA3C0F62Au, 0xCBD9026Au, 0x393E2C64u,
    0xA1513C8Du, 0x53B61283u, 0x1EC97FA4u, 0xEC2E51AAu, 0x74414143u, 0x86A66F4Du,
    0x31E8CC5Fu, 0xC30FE251u, 0x5B60F2B8u, 0xA987DCB6u, 0xE4F8B191u, 0x161F9F9Fu,
    0x8E708F76u, 0x7C97A178u, 0x148E5538u, 0xE6697B36u, 0x7E066BDFu, 0x8CE145D1u,
    0xC19E28F6u, 0x337906F8u, 0xAB161611u, 0x59F1381Fu, 0x7B25FE91u, 0x89C2D09Fu,
    0x11ADC076u, 0xE34AEE78u, 0xAE35835Fu, 0x5CD2AD51u, 0xC4BDBDB8u, 0x365A93B6u,
    0x5E4367F6u, 0xACA449F8u, 0x34CB5911u, 0xC62C771Fu, 0x8B531A38u, 0x79B43436u,
    0xE1DB24DFu, 0x133C0AD1u, 0xC7A3317Du, 0x35441F73u, 0xAD2B0F9Au, 0x5FCC2194u,
    0x12B34CB3u, 0xE05462BDu, 0x783B7254u, 0x8ADC5C5Au, 0xE2C5A81Au, 0x10228614u,
    0x884D96FDu, 0x7AAAB8F3u, 0x37D5D5D4u, 0xC532FBDAu, 0x5D5DEB33u, 0xAFBAC53Du,
    0x8D6E03B3u, 0x7F892DBDu, 0xE7E63D54u, 0x1501135Au, 0x587E7E7Du, 0xAA995073u,
    0x32F6409Au, 0xC0116E94u, 0xA8089AD4u, 0x5AEFB4DAu, 0xC280A433u, 0x30678A3Du,
    0x7D18E71Au, 0x8FFFC914u, 0x1790D9FDu, 0xE577F7F3u, 0x523954E1u, 0xA0DE7AEFu,
    0x38B16A06u, 0xCA564408u, 0x8729292Fu, 0x75CE0721u, 0xEDA117C8u, 0x1F4639C6u,
    0x775FCD86u, 0x85B8E388u, 0x1DD7F361u, 0xEF30DD6Fu, 0xA24FB048u, 0x50A89E46u,
    0xC8C78EAFu, 0x3A20A0A1u, 0x18F4662Fu, 0xEA134821u, 0x727C58C8u, 0x809B76C6u,
    0xCDE41BE1u, 0x3F0335EFu, 0xA76C2506u, 0x558B0B08u, 0x3D92FF48u, 0xCF75D146u,
    0x571AC1AFu, 0xA5FDEFA1u, 0xE8828286u, 0x1A65AC88u, 0x820ABC61u, 0x70ED926Fu,
    0x63D198BEu, 0x9136B6B0u, 0x0959A659u, 0xFBBE8857u, 0xB6C1E570u, 0x4426CB7Eu,
    0xDC49DB97u, 0x2EAEF599u, 0x46B701D9u, 0xB4502FD7u, 0x2C3F3F3Eu, 0xDED81130u,
    0x93A77C17u, 0x61405219u, 0xF92F42F0u, 0x0BC86CFEu, 0x291CAA70u, 0xDBFB847Eu,
    0x43949497u, 0xB173BA99u, 0xFC0CD7BEu, 0x0EEBF9B0u, 0x9684E959u, 0x6463C757u,
    0x0C7A3317u, 0xFE9D1D19u, 0x66F20DF0u, 0x941523FEu, 0xD96A4ED9u, 0x2B8D60D7u,
    0xB3E2703Eu, 0x41055E30u, 0xF64BFD22u, 0x04ACD32Cu, 0x9CC3C3C5u, 0x6E24EDCBu,
    0x235B80ECu, 0xD1BCAEE2u, 0x49D3BE0Bu, 0xBB349005u, 0xD32D6445u, 0x21CA4A4Bu,
    0xB9A55AA2u, 0x4B4274ACu, 0x063D198Bu, 0xF4DA3785u, 0x6CB5276Cu, 0x9E520962u,
    0xBC86CFECu, 0x4E61E1E2u, 0xD60EF10Bu, 0x24E9DF05u, 0x6996B222u, 0x9B719C2Cu,
    0x031E8CC5u, 0xF1F9A2CBu, 0x99E0568Bu, 0x6B077885u, 0xF368686Cu, 0x018F4662u,
    0x4CF02B45u, 0xBE17054Bu, 0x267815A2u, 0xD49F3BACu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
