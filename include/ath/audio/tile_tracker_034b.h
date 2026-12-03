// include/ath/audio/tile_tracker_034b.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <array>
#include <vector>
#include <functional>
#include <utility>
#include <cstring>
#include <atomic>
#include <condition_variable>

namespace ath::audio {

static constexpr const char* kBuild_034b = "41.30-beta";

// IslandTable: reflected CRC table for polynomial 0x77773DD7.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x0FDDD536u, 0x1FBBAA6Cu, 0x10667F5Au, 0x3F7754D8u, 0x30AA81EEu,
    0x20CCFEB4u, 0x2F112B82u, 0x7EEEA9B0u, 0x71337C86u, 0x615503DCu, 0x6E88D6EAu,
    0x4199FD68u, 0x4E44285Eu, 0x5E225704u, 0x51FF8232u, 0x133328CFu, 0x1CEEFDF9u,
    0x0C8882A3u, 0x03555795u, 0x2C447C17u, 0x2399A921u, 0x33FFD67Bu, 0x3C22034Du,
    0x6DDD817Fu, 0x62005449u, 0x72662B13u, 0x7DBBFE25u, 0x52AAD5A7u, 0x5D770091u,
    0x4D117FCBu, 0x42CCAAFDu, 0x2666519Eu, 0x29BB84A8u, 0x39DDFBF2u, 0x36002EC4u,
    0x19110546u, 0x16CCD070u, 0x06AAAF2Au, 0x09777A1Cu, 0x5888F82Eu, 0x57552D18u,
    0x47335242u, 0x48EE8774u, 0x67FFACF6u, 0x682279C0u, 0x7844069Au, 0x7799D3ACu,
    0x35557951u, 0x3A88AC67u, 0x2AEED33Du, 0x2533060Bu, 0x0A222D89u, 0x05FFF8BFu,
    0x159987E5u, 0x1A4452D3u, 0x4BBBD0E1u, 0x446605D7u, 0x54007A8Du, 0x5BDDAFBBu,
    0x74CC8439u, 0x7B11510Fu, 0x6B772E55u, 0x64AAFB63u, 0x4CCCA33Cu, 0x4311760Au,
    0x53770950u, 0x5CAADC66u, 0x73BBF7E4u, 0x7C6622D2u, 0x6C005D88u, 0x63DD88BEu,
    0x32220A8Cu, 0x3DFFDFBAu, 0x2D99A0E0u, 0x224475D6u, 0x0D555E54u, 0x02888B62u,
    0x12EEF438u, 0x1D33210Eu, 0x5FFF8BF3u, 0x50225EC5u, 0x4044219Fu, 0x4F99F4A9u,
    0x6088DF2Bu, 0x6F550A1Du, 0x7F337547u, 0x70EEA071u, 0x21112243u, 0x2ECCF775u,
    0x3EAA882Fu, 0x31775D19u, 0x1E66769Bu, 0x11BBA3ADu, 0x01DDDCF7u, 0x0E0009C1u,
    0x6AAAF2A2u, 0x65772794u, 0x751158CEu, 0x7ACC8DF8u, 0x55DDA67Au, 0x5A00734Cu,
    0x4A660C16u, 0x45BBD920u, 0x14445B12u, 0x1B998E24u, 0x0BFFF17Eu, 0x04222448u,
    0x2B330FCAu, 0x24EEDAFCu, 0x3488A5A6u, 0x3B557090u, 0x7999DA6Du, 0x76440F5Bu,
    0x66227001u, 0x69FFA537u, 0x46EE8EB5u, 0x49335B83u, 0x595524D9u, 0x5688F1EFu,
    0x077773DDu, 0x08AAA6EBu, 0x18CCD9B1u, 0x17110C87u, 0x38002705u, 0x37DDF233u,
    0x27BB8D69u, 0x2866585Fu, 0x77773DD7u, 0x78AAE8E1u, 0x68CC97BBu, 0x6711428Du,
    0x4800690Fu, 0x47DDBC39u, 0x57BBC363u, 0x58661655u, 0x09999467u, 0x06444151u,
    0x16223E0Bu, 0x19FFEB3Du, 0x36EEC0BFu, 0x39331589u, 0x29556AD3u, 0x2688BFE5u,
    0x64441518u, 0x6B99C02Eu, 0x7BFFBF74u, 0x74226A42u, 0x5B3341C0u, 0x54EE94F6u,
    0x4488EBACu, 0x4B553E9Au, 0x1AAABCA8u, 0x1577699Eu, 0x051116C4u, 0x0ACCC3F2u,
    0x25DDE870u, 0x2A003D46u, 0x3A66421Cu, 0x35BB972Au, 0x51116C49u, 0x5ECCB97Fu,
    0x4EAAC625u, 0x41771313u, 0x6E663891u, 0x61BBEDA7u, 0x71DD92FDu, 0x7E0047CBu,
    0x2FFFC5F9u, 0x202210CFu, 0x30446F95u, 0x3F99BAA3u, 0x10889121u, 0x1F554417u,
    0x0F333B4Du, 0x00EEEE7Bu, 0x42224486u, 0x4DFF91B0u, 0x5D99EEEAu, 0x52443BDCu,
    0x7D55105Eu, 0x7288C568u, 0x62EEBA32u, 0x6D336F04u, 0x3CCCED36u, 0x33113800u,
    0x2377475Au, 0x2CAA926Cu, 0x03BBB9EEu, 0x0C666CD8u, 0x1C001382u, 0x13DDC6B4u,
    0x3BBB9EEBu, 0x34664BDDu, 0x24003487u, 0x2BDDE1B1u, 0x04CCCA33u, 0x0B111F05u,
    0x1B77605Fu, 0x14AAB569u, 0x4555375Bu, 0x4A88E26Du, 0x5AEE9D37u, 0x55334801u,
    0x7A226383u, 0x75FFB6B5u, 0x6599C9EFu, 0x6A441CD9u, 0x2888B624u, 0x27556312u,
    0x37331C48u, 0x38EEC97Eu, 0x17FFE2FCu, 0x182237CAu, 0x08444890u, 0x07999DA6u,
    0x56661F94u, 0x59BBCAA2u, 0x49DDB5F8u, 0x460060CEu, 0x69114B4Cu, 0x66CC9E7Au,
    0x76AAE120u, 0x79773416u, 0x1DDDCF75u, 0x12001A43u, 0x02666519u, 0x0DBBB02Fu,
    0x22AA9BADu, 0x2D774E9Bu, 0x3D1131C1u, 0x32CCE4F7u, 0x633366C5u, 0x6CEEB3F3u,
    0x7C88CCA9u, 0x7355199Fu, 0x5C44321Du, 0x5399E72Bu, 0x43FF9871u, 0x4C224D47u,
    0x0EEEE7BAu, 0x0133328Cu, 0x11554DD6u, 0x1E8898E0u, 0x3199B362u, 0x3E446654u,
    0x2E22190Eu, 0x21FFCC38u, 0x70004E0Au, 0x7FDD9B3Cu, 0x6FBBE466u, 0x60663150u,
    0x4F771AD2u, 0x40AACFE4u, 0x50CCB0BEu, 0x5F116588u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardTable: reflected CRC table for polynomial 0x81F2E84B.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x0B1B00F5u, 0x163601EAu, 0x1D2D011Fu, 0x2C6C03D4u, 0x27770321u,
    0x3A5A023Eu, 0x314102CBu, 0x58D807A8u, 0x53C3075Du, 0x4EEE0642u, 0x45F506B7u,
    0x74B4047Cu, 0x7FAF0489u, 0x62820596u, 0x69990563u, 0xB1B00F50u, 0xBAAB0FA5u,
    0xA7860EBAu, 0xAC9D0E4Fu, 0x9DDC0C84u, 0x96C70C71u, 0x8BEA0D6Eu, 0x80F10D9Bu,
    0xE96808F8u, 0xE273080Du, 0xFF5E0912u, 0xF44509E7u, 0xC5040B2Cu, 0xCE1F0BD9u,
    0xD3320AC6u, 0xD8290A33u, 0x6085CE37u, 0x6B9ECEC2u, 0x76B3CFDDu, 0x7DA8CF28u,
    0x4CE9CDE3u, 0x47F2CD16u, 0x5ADFCC09u, 0x51C4CCFCu, 0x385DC99Fu, 0x3346C96Au,
    0x2E6BC875u, 0x2570C880u, 0x1431CA4Bu, 0x1F2ACABEu, 0x0207CBA1u, 0x091CCB54u,
    0xD135C167u, 0xDA2EC192u, 0xC703C08Du, 0xCC18C078u, 0xFD59C2B3u, 0xF642C246u,
    0xEB6FC359u, 0xE074C3ACu, 0x89EDC6CFu, 0x82F6C63Au, 0x9FDBC725u, 0x94C0C7D0u,
    0xA581C51Bu, 0xAE9AC5EEu, 0xB3B7C4F1u, 0xB8ACC404u, 0xC10B9C6Eu, 0xCA109C9Bu,
    0xD73D9D84u, 0xDC269D71u, 0xED679FBAu, 0xE67C9F4Fu, 0xFB519E50u, 0xF04A9EA5u,
    0x99D39BC6u, 0x92C89B33u, 0x8FE59A2Cu, 0x84FE9AD9u, 0xB5BF9812u, 0xBEA498E7u,
    0xA38999F8u, 0xA892990Du, 0x70BB933Eu, 0x7BA093CBu, 0x668D92D4u, 0x6D969221u,
    0x5CD790EAu, 0x57CC901Fu, 0x4AE19100u, 0x41FA91F5u, 0x28639496u, 0x23789463u,
    0x3E55957Cu, 0x354E9589u, 0x040F9742u, 0x0F1497B7u, 0x123996A8u, 0x1922965Du,
    0xA18E5259u, 0xAA9552ACu, 0xB7B853B3u, 0xBCA35346u, 0x8DE2518Du, 0x86F95178u,
    0x9BD45067u, 0x90CF5092u, 0xF95655F1u, 0xF24D5504u, 0xEF60541Bu, 0xE47B54EEu,
    0xD53A5625u, 0xDE2156D0u, 0xC30C57CFu, 0xC817573Au, 0x103E5D09u, 0x1B255DFCu,
    0x06085CE3u, 0x0D135C16u, 0x3C525EDDu, 0x37495E28u, 0x2A645F37u, 0x217F5FC2u,
    0x48E65AA1u, 0x43FD5A54u, 0x5ED05B4Bu, 0x55CB5BBEu, 0x648A5975u, 0x6F915980u,
    0x72BC589Fu, 0x79A7586Au, 0x81F2E84Bu, 0x8AE9E8BEu, 0x97C4E9A1u, 0x9CDFE954u,
    0xAD9EEB9Fu, 0xA685EB6Au, 0xBBA8EA75u, 0xB0B3EA80u, 0xD92AEFE3u, 0xD231EF16u,
    0xCF1CEE09u, 0xC407EEFCu, 0xF546EC37u, 0xFE5DECC2u, 0xE370EDDDu, 0xE86BED28u,
    0x3042E71Bu, 0x3B59E7EEu, 0x2674E6F1u, 0x2D6FE604u, 0x1C2EE4CFu, 0x1735E43Au,
    0x0A18E525u, 0x0103E5D0u, 0x689AE0B3u, 0x6381E046u, 0x7EACE159u, 0x75B7E1ACu,
    0x44F6E367u, 0x4FEDE392u, 0x52C0E28Du, 0x59DBE278u, 0xE177267Cu, 0xEA6C2689u,
    0xF7412796u, 0xFC5A2763u, 0xCD1B25A8u, 0xC600255Du, 0xDB2D2442u, 0xD03624B7u,
    0xB9AF21D4u, 0xB2B42121u, 0xAF99203Eu, 0xA48220CBu, 0x95C32200u, 0x9ED822F5u,
    0x83F523EAu, 0x88EE231Fu, 0x50C7292Cu, 0x5BDC29D9u, 0x46F128C6u, 0x4DEA2833u,
    0x7CAB2AF8u, 0x77B02A0Du, 0x6A9D2B12u, 0x61862BE7u, 0x081F2E84u, 0x03042E71u,
    0x1E292F6Eu, 0x15322F9Bu, 0x24732D50u, 0x2F682DA5u, 0x32452CBAu, 0x395E2C4Fu,
    0x40F97425u, 0x4BE274D0u, 0x56CF75CFu, 0x5DD4753Au, 0x6C9577F1u, 0x678E7704u,
    0x7AA3761Bu, 0x71B876EEu, 0x1821738Du, 0x133A7378u, 0x0E177267u, 0x050C7292u,
    0x344D7059u, 0x3F5670ACu, 0x227B71B3u, 0x29607146u, 0xF1497B75u, 0xFA527B80u,
    0xE77F7A9Fu, 0xEC647A6Au, 0xDD2578A1u, 0xD63E7854u, 0xCB13794Bu, 0xC00879BEu,
    0xA9917CDDu, 0xA28A7C28u, 0xBFA77D37u, 0xB4BC7DC2u, 0x85FD7F09u, 0x8EE67FFCu,
    0x93CB7EE3u, 0x98D07E16u, 0x207CBA12u, 0x2B67BAE7u, 0x364ABBF8u, 0x3D51BB0Du,
    0x0C10B9C6u, 0x070BB933u, 0x1A26B82Cu, 0x113DB8D9u, 0x78A4BDBAu, 0x73BFBD4Fu,
    0x6E92BC50u, 0x6589BCA5u, 0x54C8BE6Eu, 0x5FD3BE9Bu, 0x42FEBF84u, 0x49E5BF71u,
    0x91CCB542u, 0x9AD7B5B7u, 0x87FAB4A8u, 0x8CE1B45Du, 0xBDA0B696u, 0xB6BBB663u,
    0xAB96B77Cu, 0xA08DB789u, 0xC914B2EAu, 0xC20FB21Fu, 0xDF22B300u, 0xD439B3F5u,
    0xE578B13Eu, 0xEE63B1CBu, 0xF34EB0D4u, 0xF855B021u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTableOrdered: reflected CRC table for polynomial 0xC532C111.
static const uint32_t kNodeTableOrdered[256] = {
    0x00000000u, 0x72DB2C35u, 0xE5B6586Au, 0x976D745Fu, 0x410932F7u, 0x33D21EC2u,
    0xA4BF6A9Du, 0xD66446A8u, 0x821265EEu, 0xF0C949DBu, 0x67A43D84u, 0x157F11B1u,
    0xC31B5719u, 0xB1C07B2Cu, 0x26AD0F73u, 0x54762346u, 0x8E4149FFu, 0xFC9A65CAu,
    0x6BF71195u, 0x192C3DA0u, 0xCF487B08u, 0xBD93573Du, 0x2AFE2362u, 0x58250F57u,
    0x0C532C11u, 0x7E880024u, 0xE9E5747Bu, 0x9B3E584Eu, 0x4D5A1EE6u, 0x3F8132D3u,
    0xA8EC468Cu, 0xDA376AB9u, 0x96E711DDu, 0xE43C3DE8u, 0x735149B7u, 0x018A6582u,
    0xD7EE232Au, 0xA5350F1Fu, 0x32587B40u, 0x40835775u, 0x14F57433u, 0x662E5806u,
    0xF1432C59u, 0x8398006Cu, 0x55FC46C4u, 0x27276AF1u, 0xB04A1EAEu, 0xC291329Bu,
    0x18A65822u, 0x6A7D7417u, 0xFD100048u, 0x8FCB2C7Du, 0x59AF6AD5u, 0x2B7446E0u,
    0xBC1932BFu, 0xCEC21E8Au, 0x9AB43DCCu, 0xE86F11F9u, 0x7F0265A6u, 0x0DD94993u,
    0xDBBD0F3Bu, 0xA966230Eu, 0x3E0B5751u, 0x4CD07B64u, 0xA7ABA199u, 0xD5708DACu,
    0x421DF9F3u, 0x30C6D5C6u, 0xE6A2936Eu, 0x9479BF5Bu, 0x0314CB04u, 0x71CFE731u,
    0x25B9C477u, 0x5762E842u, 0xC00F9C1Du, 0xB2D4B028u, 0x64B0F680u, 0x166BDAB5u,
    0x8106AEEAu, 0xF3DD82DFu, 0x29EAE866u, 0x5B31C453u, 0xCC5CB00Cu, 0xBE879C39u,
    0x68E3DA91u, 0x1A38F6A4u, 0x8D5582FBu, 0xFF8EAECEu, 0xABF88D88u, 0xD923A1BDu,
    0x4E4ED5E2u, 0x3C95F9D7u, 0xEAF1BF7Fu, 0x982A934Au, 0x0F47E715u, 0x7D9CCB20u,
    0x314CB044u, 0x43979C71u, 0xD4FAE82Eu, 0xA621C41Bu, 0x704582B3u, 0x029EAE86u,
    0x95F3DAD9u, 0xE728F6ECu, 0xB35ED5AAu, 0xC185F99Fu, 0x56E88DC0u, 0x2433A1F5u,
    0xF257E75Du, 0x808CCB68u, 0x17E1BF37u, 0x653A9302u, 0xBF0DF9BBu, 0xCDD6D58Eu,
    0x5ABBA1D1u, 0x28608DE4u, 0xFE04CB4Cu, 0x8CDFE779u, 0x1BB29326u, 0x6969BF13u,
    0x3D1F9C55u, 0x4FC4B060u, 0xD8A9C43Fu, 0xAA72E80Au, 0x7C16AEA2u, 0x0ECD8297u,
    0x99A0F6C8u, 0xEB7BDAFDu, 0xC532C111u, 0xB7E9ED24u, 0x2084997Bu, 0x525FB54Eu,
    0x843BF3E6u, 0xF6E0DFD3u, 0x618DAB8Cu, 0x135687B9u, 0x4720A4FFu, 0x35FB88CAu,
    0xA296FC95u, 0xD04DD0A0u, 0x06299608u, 0x74F2BA3Du, 0xE39FCE62u, 0x9144E257u,
    0x4B7388EEu, 0x39A8A4DBu, 0xAEC5D084u, 0xDC1EFCB1u, 0x0A7ABA19u, 0x78A1962Cu,
    0xEFCCE273u, 0x9D17CE46u, 0xC961ED00u, 0xBBBAC135u, 0x2CD7B56Au, 0x5E0C995Fu,
    0x8868DFF7u, 0xFAB3F3C2u, 0x6DDE879Du, 0x1F05ABA8u, 0x53D5D0CCu, 0x210EFCF9u,
    0xB66388A6u, 0xC4B8A493u, 0x12DCE23Bu, 0x6007CE0Eu, 0xF76ABA51u, 0x85B19664u,
    0xD1C7B522u, 0xA31C9917u, 0x3471ED48u, 0x46AAC17Du, 0x90CE87D5u, 0xE215ABE0u,
    0x7578DFBFu, 0x07A3F38Au, 0xDD949933u, 0xAF4FB506u, 0x3822C159u, 0x4AF9ED6Cu,
    0x9C9DABC4u, 0xEE4687F1u, 0x792BF3AEu, 0x0BF0DF9Bu, 0x5F86FCDDu, 0x2D5DD0E8u,
    0xBA30A4B7u, 0xC8EB8882u, 0x1E8FCE2Au, 0x6C54E21Fu, 0xFB399640u, 0x89E2BA75u,
    0x62996088u, 0x10424CBDu, 0x872F38E2u, 0xF5F414D7u, 0x2390527Fu, 0x514B7E4Au,
    0xC6260A15u, 0xB4FD2620u, 0xE08B0566u, 0x92502953u, 0x053D5D0Cu, 0x77E67139u,
    0xA1823791u, 0xD3591BA4u, 0x44346FFBu, 0x36EF43CEu, 0xECD82977u, 0x9E030542u,
    0x096E711Du, 0x7BB55D28u, 0xADD11B80u, 0xDF0A37B5u, 0x486743EAu, 0x3ABC6FDFu,
    0x6ECA4C99u, 0x1C1160ACu, 0x8B7C14F3u, 0xF9A738C6u, 0x2FC37E6Eu, 0x5D18525Bu,
    0xCA752604u, 0xB8AE0A31u, 0xF47E7155u, 0x86A55D60u, 0x11C8293Fu, 0x6313050Au,
    0xB57743A2u, 0xC7AC6F97u, 0x50C11BC8u, 0x221A37FDu, 0x766C14BBu, 0x04B7388Eu,
    0x93DA4CD1u, 0xE10160E4u, 0x3765264Cu, 0x45BE0A79u, 0xD2D37E26u, 0xA0085213u,
    0x7A3F38AAu, 0x08E4149Fu, 0x9F8960C0u, 0xED524CF5u, 0x3B360A5Du, 0x49ED2668u,
    0xDE805237u, 0xAC5B7E02u, 0xF82D5D44u, 0x8AF67171u, 0x1D9B052Eu, 0x6F40291Bu,
    0xB9246FB3u, 0xCBFF4386u, 0x5C9237D9u, 0x2E491BECu,
};
inline uint32_t crcNodeTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandPlannerSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandPlannerSparse {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceRegionMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixer {
public:
    void add(const VoiceRegionMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixer> voices_;
};

enum class SpanModeLocal : uint16_t {
    Active = 0,
    Idle = 1,
    Unique = 2,
    Draining = 12,
    Reliable = 16,
    Open = 5,
    Unreliable = 13,
    Staged = 7,
    Ducked = 8,
    Pending = 9,
    Resident = 20,
    Sleeping = 11,
    Occluded = 48,
    Retired = 14,
    Visible = 56,
    Authoritative = 15,
    Streaming = 17,
    Closed = 18,
    Stalled = 72,
    Faded = 76,
    Clean = 21,
    Duplicate = 42,
    Shared = 88,
    Sensor = 92,
    Corrected = 24,
    Evicted = 100,
    Queued = 104,
    Kinematic = 27,
    Ready = 28
};
inline const char* toString(SpanModeLocal v) {
    switch (v) {
        case SpanModeLocal::Active: return "Active";
        case SpanModeLocal::Idle: return "Idle";
        case SpanModeLocal::Unique: return "Unique";
        case SpanModeLocal::Draining: return "Draining";
        case SpanModeLocal::Reliable: return "Reliable";
        case SpanModeLocal::Open: return "Open";
        case SpanModeLocal::Unreliable: return "Unreliable";
        case SpanModeLocal::Staged: return "Staged";
        case SpanModeLocal::Ducked: return "Ducked";
        case SpanModeLocal::Pending: return "Pending";
        case SpanModeLocal::Resident: return "Resident";
        case SpanModeLocal::Sleeping: return "Sleeping";
        case SpanModeLocal::Occluded: return "Occluded";
        case SpanModeLocal::Retired: return "Retired";
        case SpanModeLocal::Visible: return "Visible";
        case SpanModeLocal::Authoritative: return "Authoritative";
        case SpanModeLocal::Streaming: return "Streaming";
        case SpanModeLocal::Closed: return "Closed";
        case SpanModeLocal::Stalled: return "Stalled";
        case SpanModeLocal::Faded: return "Faded";
        case SpanModeLocal::Clean: return "Clean";
        case SpanModeLocal::Duplicate: return "Duplicate";
        case SpanModeLocal::Shared: return "Shared";
        case SpanModeLocal::Sensor: return "Sensor";
        case SpanModeLocal::Corrected: return "Corrected";
        case SpanModeLocal::Evicted: return "Evicted";
        case SpanModeLocal::Queued: return "Queued";
        case SpanModeLocal::Kinematic: return "Kinematic";
        case SpanModeLocal::Ready: return "Ready";
    }
    return "?";
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// ChunkTableOrdered: reflected CRC table for polynomial 0xC22173C1.
static const uint32_t kChunkTableOrdered[256] = {
    0x00000000u, 0x416310E2u, 0x82C621C4u, 0xC3A53126u, 0x81CEA40Bu, 0xC0ADB4E9u,
    0x030885CFu, 0x426B952Du, 0x87DFAF95u, 0xC6BCBF77u, 0x05198E51u, 0x447A9EB3u,
    0x06110B9Eu, 0x47721B7Cu, 0x84D72A5Au, 0xC5B43AB8u, 0x8BFDB8A9u, 0xCA9EA84Bu,
    0x093B996Du, 0x4858898Fu, 0x0A331CA2u, 0x4B500C40u, 0x88F53D66u, 0xC9962D84u,
    0x0C22173Cu, 0x4D4107DEu, 0x8EE436F8u, 0xCF87261Au, 0x8DECB337u, 0xCC8FA3D5u,
    0x0F2A92F3u, 0x4E498211u, 0x93B996D1u, 0xD2DA8633u, 0x117FB715u, 0x501CA7F7u,
    0x127732DAu, 0x53142238u, 0x90B1131Eu, 0xD1D203FCu, 0x14663944u, 0x550529A6u,
    0x96A01880u, 0xD7C30862u, 0x95A89D4Fu, 0xD4CB8DADu, 0x176EBC8Bu, 0x560DAC69u,
    0x18442E78u, 0x59273E9Au, 0x9A820FBCu, 0xDBE11F5Eu, 0x998A8A73u, 0xD8E99A91u,
    0x1B4CABB7u, 0x5A2FBB55u, 0x9F9B81EDu, 0xDEF8910Fu, 0x1D5DA029u, 0x5C3EB0CBu,
    0x1E5525E6u, 0x5F363504u, 0x9C930422u, 0xDDF014C0u, 0xA331CA21u, 0xE252DAC3u,
    0x21F7EBE5u, 0x6094FB07u, 0x22FF6E2Au, 0x639C7EC8u, 0xA0394FEEu, 0xE15A5F0Cu,
    0x24EE65B4u, 0x658D7556u, 0xA6284470u, 0xE74B5492u, 0xA520C1BFu, 0xE443D15Du,
    0x27E6E07Bu, 0x6685F099u, 0x28CC7288u, 0x69AF626Au, 0xAA0A534Cu, 0xEB6943AEu,
    0xA902D683u, 0xE861C661u, 0x2BC4F747u, 0x6AA7E7A5u, 0xAF13DD1Du, 0xEE70CDFFu,
    0x2DD5FCD9u, 0x6CB6EC3Bu, 0x2EDD7916u, 0x6FBE69F4u, 0xAC1B58D2u, 0xED784830u,
    0x30885CF0u, 0x71EB4C12u, 0xB24E7D34u, 0xF32D6DD6u, 0xB146F8FBu, 0xF025E819u,
    0x3380D93Fu, 0x72E3C9DDu, 0xB757F365u, 0xF634E387u, 0x3591D2A1u, 0x74F2C243u,
    0x3699576Eu, 0x77FA478Cu, 0xB45F76AAu, 0xF53C6648u, 0xBB75E459u, 0xFA16F4BBu,
    0x39B3C59Du, 0x78D0D57Fu, 0x3ABB4052u, 0x7BD850B0u, 0xB87D6196u, 0xF91E7174u,
    0x3CAA4BCCu, 0x7DC95B2Eu, 0xBE6C6A08u, 0xFF0F7AEAu, 0xBD64EFC7u, 0xFC07FF25u,
    0x3FA2CE03u, 0x7EC1DEE1u, 0xC22173C1u, 0x83426323u, 0x40E75205u, 0x018442E7u,
    0x43EFD7CAu, 0x028CC728u, 0xC129F60Eu, 0x804AE6ECu, 0x45FEDC54u, 0x049DCCB6u,
    0xC738FD90u, 0x865BED72u, 0xC430785Fu, 0x855368BDu, 0x46F6599Bu, 0x07954979u,
    0x49DCCB68u, 0x08BFDB8Au, 0xCB1AEAACu, 0x8A79FA4Eu, 0xC8126F63u, 0x89717F81u,
    0x4AD44EA7u, 0x0BB75E45u, 0xCE0364FDu, 0x8F60741Fu, 0x4CC54539u, 0x0DA655DBu,
    0x4FCDC0F6u, 0x0EAED014u, 0xCD0BE132u, 0x8C68F1D0u, 0x5198E510u, 0x10FBF5F2u,
    0xD35EC4D4u, 0x923DD436u, 0xD056411Bu, 0x913551F9u, 0x529060DFu, 0x13F3703Du,
    0xD6474A85u, 0x97245A67u, 0x54816B41u, 0x15E27BA3u, 0x5789EE8Eu, 0x16EAFE6Cu,
    0xD54FCF4Au, 0x942CDFA8u, 0xDA655DB9u, 0x9B064D5Bu, 0x58A37C7Du, 0x19C06C9Fu,
    0x5BABF9B2u, 0x1AC8E950u, 0xD96DD876u, 0x980EC894u, 0x5DBAF22Cu, 0x1CD9E2CEu,
    0xDF7CD3E8u, 0x9E1FC30Au, 0xDC745627u, 0x9D1746C5u, 0x5EB277E3u, 0x1FD16701u,
    0x6110B9E0u, 0x2073A902u, 0xE3D69824u, 0xA2B588C6u, 0xE0DE1DEBu, 0xA1BD0D09u,
    0x62183C2Fu, 0x237B2CCDu, 0xE6CF1675u, 0xA7AC0697u, 0x640937B1u, 0x256A2753u,
    0x6701B27Eu, 0x2662A29Cu, 0xE5C793BAu, 0xA4A48358u, 0xEAED0149u, 0xAB8E11ABu,
    0x682B208Du, 0x2948306Fu, 0x6B23A542u, 0x2A40B5A0u, 0xE9E58486u, 0xA8869464u,
    0x6D32AEDCu, 0x2C51BE3Eu, 0xEFF48F18u, 0xAE979FFAu, 0xECFC0AD7u, 0xAD9F1A35u,
    0x6E3A2B13u, 0x2F593BF1u, 0xF2A92F31u, 0xB3CA3FD3u, 0x706F0EF5u, 0x310C1E17u,
    0x73678B3Au, 0x32049BD8u, 0xF1A1AAFEu, 0xB0C2BA1Cu, 0x757680A4u, 0x34159046u,
    0xF7B0A160u, 0xB6D3B182u, 0xF4B824AFu, 0xB5DB344Du, 0x767E056Bu, 0x371D1589u,
    0x79549798u, 0x3837877Au, 0xFB92B65Cu, 0xBAF1A6BEu, 0xF89A3393u, 0xB9F92371u,
    0x7A5C1257u, 0x3B3F02B5u, 0xFE8B380Du, 0xBFE828EFu, 0x7C4D19C9u, 0x3D2E092Bu,
    0x7F459C06u, 0x3E268CE4u, 0xFD83BDC2u, 0xBCE0AD20u,
};
inline uint32_t crcChunkTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandAllocatorShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class IslandAllocatorShared {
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
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileTracker {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTileMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixerSparse {
public:
    void add(const VoiceTileMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixerSparse> voices_;
};

// NodeMixerOrdered: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerOrdered {
public:
    void add(const VoiceNodeMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerOrdered> voices_;
};

// LayerStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class LayerStore {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionSinkPacked: ring of formatted log records; oldest overwritten when full.
class RegionSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSlotMixFast(const void* data, size_t n, uint32_t seed = 0x9D681C7Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x420FF831u; k = (k << 15) | (k >> 17); k *= 0x316C7C4Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1DFF3603u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x420FF831u; t = (t << 15) | (t >> 17); t *= 0x316C7C4Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeTableMt: reflected CRC table for polynomial 0xD0C14DD7.
static const uint32_t kNodeTableMt[256] = {
    0x00000000u, 0x18FAAE16u, 0x31F55C2Cu, 0x290FF23Au, 0x63EAB858u, 0x7B10164Eu,
    0x521FE474u, 0x4AE54A62u, 0xC7D570B0u, 0xDF2FDEA6u, 0xF6202C9Cu, 0xEEDA828Au,
    0xA43FC8E8u, 0xBCC566FEu, 0x95CA94C4u, 0x8D303AD2u, 0x2E287ACFu, 0x36D2D4D9u,
    0x1FDD26E3u, 0x072788F5u, 0x4DC2C297u, 0x55386C81u, 0x7C379EBBu, 0x64CD30ADu,
    0xE9FD0A7Fu, 0xF107A469u, 0xD8085653u, 0xC0F2F845u, 0x8A17B227u, 0x92ED1C31u,
    0xBBE2EE0Bu, 0xA318401Du, 0x5C50F59Eu, 0x44AA5B88u, 0x6DA5A9B2u, 0x755F07A4u,
    0x3FBA4DC6u, 0x2740E3D0u, 0x0E4F11EAu, 0x16B5BFFCu, 0x9B85852Eu, 0x837F2B38u,
    0xAA70D902u, 0xB28A7714u, 0xF86F3D76u, 0xE0959360u, 0xC99A615Au, 0xD160CF4Cu,
    0x72788F51u, 0x6A822147u, 0x438DD37Du, 0x5B777D6Bu, 0x11923709u, 0x0968991Fu,
    0x20676B25u, 0x389DC533u, 0xB5ADFFE1u, 0xAD5751F7u, 0x8458A3CDu, 0x9CA20DDBu,
    0xD64747B9u, 0xCEBDE9AFu, 0xE7B21B95u, 0xFF48B583u, 0xB8A1EB3Cu, 0xA05B452Au,
    0x8954B710u, 0x91AE1906u, 0xDB4B5364u, 0xC3B1FD72u, 0xEABE0F48u, 0xF244A15Eu,
    0x7F749B8Cu, 0x678E359Au, 0x4E81C7A0u, 0x567B69B6u, 0x1C9E23D4u, 0x04648DC2u,
    0x2D6B7FF8u, 0x3591D1EEu, 0x968991F3u, 0x8E733FE5u, 0xA77CCDDFu, 0xBF8663C9u,
    0xF56329ABu, 0xED9987BDu, 0xC4967587u, 0xDC6CDB91u, 0x515CE143u, 0x49A64F55u,
    0x60A9BD6Fu, 0x78531379u, 0x32B6591Bu, 0x2A4CF70Du, 0x03430537u, 0x1BB9AB21u,
    0xE4F11EA2u, 0xFC0BB0B4u, 0xD504428Eu, 0xCDFEEC98u, 0x871BA6FAu, 0x9FE108ECu,
    0xB6EEFAD6u, 0xAE1454C0u, 0x23246E12u, 0x3BDEC004u, 0x12D1323Eu, 0x0A2B9C28u,
    0x40CED64Au, 0x5834785Cu, 0x713B8A66u, 0x69C12470u, 0xCAD9646Du, 0xD223CA7Bu,
    0xFB2C3841u, 0xE3D69657u, 0xA933DC35u, 0xB1C97223u, 0x98C68019u, 0x803C2E0Fu,
    0x0D0C14DDu, 0x15F6BACBu, 0x3CF948F1u, 0x2403E6E7u, 0x6EE6AC85u, 0x761C0293u,
    0x5F13F0A9u, 0x47E95EBFu, 0xD0C14DD7u, 0xC83BE3C1u, 0xE13411FBu, 0xF9CEBFEDu,
    0xB32BF58Fu, 0xABD15B99u, 0x82DEA9A3u, 0x9A2407B5u, 0x17143D67u, 0x0FEE9371u,
    0x26E1614Bu, 0x3E1BCF5Du, 0x74FE853Fu, 0x6C042B29u, 0x450BD913u, 0x5DF17705u,
    0xFEE93718u, 0xE613990Eu, 0xCF1C6B34u, 0xD7E6C522u, 0x9D038F40u, 0x85F92156u,
    0xACF6D36Cu, 0xB40C7D7Au, 0x393C47A8u, 0x21C6E9BEu, 0x08C91B84u, 0x1033B592u,
    0x5AD6FFF0u, 0x422C51E6u, 0x6B23A3DCu, 0x73D90DCAu, 0x8C91B849u, 0x946B165Fu,
    0xBD64E465u, 0xA59E4A73u, 0xEF7B0011u, 0xF781AE07u, 0xDE8E5C3Du, 0xC674F22Bu,
    0x4B44C8F9u, 0x53BE66EFu, 0x7AB194D5u, 0x624B3AC3u, 0x28AE70A1u, 0x3054DEB7u,
    0x195B2C8Du, 0x01A1829Bu, 0xA2B9C286u, 0xBA436C90u, 0x934C9EAAu, 0x8BB630BCu,
    0xC1537ADEu, 0xD9A9D4C8u, 0xF0A626F2u, 0xE85C88E4u, 0x656CB236u, 0x7D961C20u,
    0x5499EE1Au, 0x4C63400Cu, 0x06860A6Eu, 0x1E7CA478u, 0x37735642u, 0x2F89F854u,
    0x6860A6EBu, 0x709A08FDu, 0x5995FAC7u, 0x416F54D1u, 0x0B8A1EB3u, 0x1370B0A5u,
    0x3A7F429Fu, 0x2285EC89u, 0xAFB5D65Bu, 0xB74F784Du, 0x9E408A77u, 0x86BA2461u,
    0xCC5F6E03u, 0xD4A5C015u, 0xFDAA322Fu, 0xE5509C39u, 0x4648DC24u, 0x5EB27232u,
    0x77BD8008u, 0x6F472E1Eu, 0x25A2647Cu, 0x3D58CA6Au, 0x14573850u, 0x0CAD9646u,
    0x819DAC94u, 0x99670282u, 0xB068F0B8u, 0xA8925EAEu, 0xE27714CCu, 0xFA8DBADAu,
    0xD38248E0u, 0xCB78E6F6u, 0x34305375u, 0x2CCAFD63u, 0x05C50F59u, 0x1D3FA14Fu,
    0x57DAEB2Du, 0x4F20453Bu, 0x662FB701u, 0x7ED51917u, 0xF3E523C5u, 0xEB1F8DD3u,
    0xC2107FE9u, 0xDAEAD1FFu, 0x900F9B9Du, 0x88F5358Bu, 0xA1FAC7B1u, 0xB90069A7u,
    0x1A1829BAu, 0x02E287ACu, 0x2BED7596u, 0x3317DB80u, 0x79F291E2u, 0x61083FF4u,
    0x4807CDCEu, 0x50FD63D8u, 0xDDCD590Au, 0xC537F71Cu, 0xEC380526u, 0xF4C2AB30u,
    0xBE27E152u, 0xA6DD4F44u, 0x8FD2BD7Eu, 0x97281368u,
};
inline uint32_t crcNodeTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphTrackerLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphTrackerLinear {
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
    bool empty() const noexcept { return size() == 0; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandMixerShared: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceIslandMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixerShared {
public:
    void add(const VoiceIslandMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixerShared> voices_;
};

enum class BoneState : uint16_t {
    Draining = 0,
    Resolved = 1,
    Late = 2,
    Locked = 12,
    Ordered = 16,
    Static = 10,
    Evicted = 6,
    Interpolated = 28,
    Sequenced = 17,
    Pending = 18,
    Dirty = 40,
    Ducked = 22,
    Idle = 13,
    Sensor = 14,
    Retired = 29,
    Resident = 60,
    Dynamic = 19,
    Open = 68,
    Acked = 36,
    Streaming = 76,
    None = 80,
    Clean = 21,
    Unique = 23,
    Queued = 92,
    Sleeping = 48,
    Shared = 100,
    Muted = 26,
    Kinematic = 27,
    Unreliable = 56,
    Trigger = 58,
    Duplicate = 120
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Draining: return "Draining";
        case BoneState::Resolved: return "Resolved";
        case BoneState::Late: return "Late";
        case BoneState::Locked: return "Locked";
        case BoneState::Ordered: return "Ordered";
        case BoneState::Static: return "Static";
        case BoneState::Evicted: return "Evicted";
        case BoneState::Interpolated: return "Interpolated";
        case BoneState::Sequenced: return "Sequenced";
        case BoneState::Pending: return "Pending";
        case BoneState::Dirty: return "Dirty";
        case BoneState::Ducked: return "Ducked";
        case BoneState::Idle: return "Idle";
        case BoneState::Sensor: return "Sensor";
        case BoneState::Retired: return "Retired";
        case BoneState::Resident: return "Resident";
        case BoneState::Dynamic: return "Dynamic";
        case BoneState::Open: return "Open";
        case BoneState::Acked: return "Acked";
        case BoneState::Streaming: return "Streaming";
        case BoneState::None: return "None";
        case BoneState::Clean: return "Clean";
        case BoneState::Unique: return "Unique";
        case BoneState::Queued: return "Queued";
        case BoneState::Sleeping: return "Sleeping";
        case BoneState::Shared: return "Shared";
        case BoneState::Muted: return "Muted";
        case BoneState::Kinematic: return "Kinematic";
        case BoneState::Unreliable: return "Unreliable";
        case BoneState::Trigger: return "Trigger";
        case BoneState::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::audio
