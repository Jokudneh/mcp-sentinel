// src/audio/cues/node_table_0696.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <cstdlib>
#include <mutex>
#include <array>
#include <cmath>
#include <functional>
#include <cstdint>
#include <algorithm>
#include <new>
#include <cstddef>
#include <vector>

namespace ath::audio {

static constexpr const char* kBuild_0696 = "41.30-beta";

// BucketTable: reflected CRC table for polynomial 0xC4BA577D.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0xF12A8DEAu, 0x6B21B52Fu, 0x9A0B38C5u, 0xD6436A5Eu, 0x2769E7B4u,
    0xBD62DF71u, 0x4C48529Bu, 0x25F27A47u, 0xD4D8F7ADu, 0x4ED3CF68u, 0xBFF94282u,
    0xF3B11019u, 0x029B9DF3u, 0x9890A536u, 0x69BA28DCu, 0x4BE4F48Eu, 0xBACE7964u,
    0x20C541A1u, 0xD1EFCC4Bu, 0x9DA79ED0u, 0x6C8D133Au, 0xF6862BFFu, 0x07ACA615u,
    0x6E168EC9u, 0x9F3C0323u, 0x05373BE6u, 0xF41DB60Cu, 0xB855E497u, 0x497F697Du,
    0xD37451B8u, 0x225EDC52u, 0x97C9E91Cu, 0x66E364F6u, 0xFCE85C33u, 0x0DC2D1D9u,
    0x418A8342u, 0xB0A00EA8u, 0x2AAB366Du, 0xDB81BB87u, 0xB23B935Bu, 0x43111EB1u,
    0xD91A2674u, 0x2830AB9Eu, 0x6478F905u, 0x955274EFu, 0x0F594C2Au, 0xFE73C1C0u,
    0xDC2D1D92u, 0x2D079078u, 0xB70CA8BDu, 0x46262557u, 0x0A6E77CCu, 0xFB44FA26u,
    0x614FC2E3u, 0x90654F09u, 0xF9DF67D5u, 0x08F5EA3Fu, 0x92FED2FAu, 0x63D45F10u,
    0x2F9C0D8Bu, 0xDEB68061u, 0x44BDB8A4u, 0xB597354Eu, 0xA6E77CC3u, 0x57CDF129u,
    0xCDC6C9ECu, 0x3CEC4406u, 0x70A4169Du, 0x818E9B77u, 0x1B85A3B2u, 0xEAAF2E58u,
    0x83150684u, 0x723F8B6Eu, 0xE834B3ABu, 0x191E3E41u, 0x55566CDAu, 0xA47CE130u,
    0x3E77D9F5u, 0xCF5D541Fu, 0xED03884Du, 0x1C2905A7u, 0x86223D62u, 0x7708B088u,
    0x3B40E213u, 0xCA6A6FF9u, 0x5061573Cu, 0xA14BDAD6u, 0xC8F1F20Au, 0x39DB7FE0u,
    0xA3D04725u, 0x52FACACFu, 0x1EB29854u, 0xEF9815BEu, 0x75932D7Bu, 0x84B9A091u,
    0x312E95DFu, 0xC0041835u, 0x5A0F20F0u, 0xAB25AD1Au, 0xE76DFF81u, 0x1647726Bu,
    0x8C4C4AAEu, 0x7D66C744u, 0x14DCEF98u, 0xE5F66272u, 0x7FFD5AB7u, 0x8ED7D75Du,
    0xC29F85C6u, 0x33B5082Cu, 0xA9BE30E9u, 0x5894BD03u, 0x7ACA6151u, 0x8BE0ECBBu,
    0x11EBD47Eu, 0xE0C15994u, 0xAC890B0Fu, 0x5DA386E5u, 0xC7A8BE20u, 0x368233CAu,
    0x5F381B16u, 0xAE1296FCu, 0x3419AE39u, 0xC53323D3u, 0x897B7148u, 0x7851FCA2u,
    0xE25AC467u, 0x1370498Du, 0xC4BA577Du, 0x3590DA97u, 0xAF9BE252u, 0x5EB16FB8u,
    0x12F93D23u, 0xE3D3B0C9u, 0x79D8880Cu, 0x88F205E6u, 0xE1482D3Au, 0x1062A0D0u,
    0x8A699815u, 0x7B4315FFu, 0x370B4764u, 0xC621CA8Eu, 0x5C2AF24Bu, 0xAD007FA1u,
    0x8F5EA3F3u, 0x7E742E19u, 0xE47F16DCu, 0x15559B36u, 0x591DC9ADu, 0xA8374447u,
    0x323C7C82u, 0xC316F168u, 0xAAACD9B4u, 0x5B86545Eu, 0xC18D6C9Bu, 0x30A7E171u,
    0x7CEFB3EAu, 0x8DC53E00u, 0x17CE06C5u, 0xE6E48B2Fu, 0x5373BE61u, 0xA259338Bu,
    0x38520B4Eu, 0xC97886A4u, 0x8530D43Fu, 0x741A59D5u, 0xEE116110u, 0x1F3BECFAu,
    0x7681C426u, 0x87AB49CCu, 0x1DA07109u, 0xEC8AFCE3u, 0xA0C2AE78u, 0x51E82392u,
    0xCBE31B57u, 0x3AC996BDu, 0x18974AEFu, 0xE9BDC705u, 0x73B6FFC0u, 0x829C722Au,
    0xCED420B1u, 0x3FFEAD5Bu, 0xA5F5959Eu, 0x54DF1874u, 0x3D6530A8u, 0xCC4FBD42u,
    0x56448587u, 0xA76E086Du, 0xEB265AF6u, 0x1A0CD71Cu, 0x8007EFD9u, 0x712D6233u,
    0x625D2BBEu, 0x9377A654u, 0x097C9E91u, 0xF856137Bu, 0xB41E41E0u, 0x4534CC0Au,
    0xDF3FF4CFu, 0x2E157925u, 0x47AF51F9u, 0xB685DC13u, 0x2C8EE4D6u, 0xDDA4693Cu,
    0x91EC3BA7u, 0x60C6B64Du, 0xFACD8E88u, 0x0BE70362u, 0x29B9DF30u, 0xD89352DAu,
    0x42986A1Fu, 0xB3B2E7F5u, 0xFFFAB56Eu, 0x0ED03884u, 0x94DB0041u, 0x65F18DABu,
    0x0C4BA577u, 0xFD61289Du, 0x676A1058u, 0x96409DB2u, 0xDA08CF29u, 0x2B2242C3u,
    0xB1297A06u, 0x4003F7ECu, 0xF594C2A2u, 0x04BE4F48u, 0x9EB5778Du, 0x6F9FFA67u,
    0x23D7A8FCu, 0xD2FD2516u, 0x48F61DD3u, 0xB9DC9039u, 0xD066B8E5u, 0x214C350Fu,
    0xBB470DCAu, 0x4A6D8020u, 0x0625D2BBu, 0xF70F5F51u, 0x6D046794u, 0x9C2EEA7Eu,
    0xBE70362Cu, 0x4F5ABBC6u, 0xD5518303u, 0x247B0EE9u, 0x68335C72u, 0x9919D198u,
    0x0312E95Du, 0xF23864B7u, 0x9B824C6Bu, 0x6AA8C181u, 0xF0A3F944u, 0x018974AEu,
    0x4DC12635u, 0xBCEBABDFu, 0x26E0931Au, 0xD7CA1EF0u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketTableSparse: reflected CRC table for polynomial 0xE509C053.
static const uint32_t kPacketTableSparse[256] = {
    0x00000000u, 0xBE60C0E0u, 0xB6D20167u, 0x08B2C187u, 0xA7B78269u, 0x19D74289u,
    0x1165830Eu, 0xAF0543EEu, 0x857C8475u, 0x3B1C4495u, 0x33AE8512u, 0x8DCE45F2u,
    0x22CB061Cu, 0x9CABC6FCu, 0x9419077Bu, 0x2A79C79Bu, 0xC0EA884Du, 0x7E8A48ADu,
    0x7638892Au, 0xC85849CAu, 0x675D0A24u, 0xD93DCAC4u, 0xD18F0B43u, 0x6FEFCBA3u,
    0x45960C38u, 0xFBF6CCD8u, 0xF3440D5Fu, 0x4D24CDBFu, 0xE2218E51u, 0x5C414EB1u,
    0x54F38F36u, 0xEA934FD6u, 0x4BC6903Du, 0xF5A650DDu, 0xFD14915Au, 0x437451BAu,
    0xEC711254u, 0x5211D2B4u, 0x5AA31333u, 0xE4C3D3D3u, 0xCEBA1448u, 0x70DAD4A8u,
    0x7868152Fu, 0xC608D5CFu, 0x690D9621u, 0xD76D56C1u, 0xDFDF9746u, 0x61BF57A6u,
    0x8B2C1870u, 0x354CD890u, 0x3DFE1917u, 0x839ED9F7u, 0x2C9B9A19u, 0x92FB5AF9u,
    0x9A499B7Eu, 0x24295B9Eu, 0x0E509C05u, 0xB0305CE5u, 0xB8829D62u, 0x06E25D82u,
    0xA9E71E6Cu, 0x1787DE8Cu, 0x1F351F0Bu, 0xA155DFEBu, 0x978D207Au, 0x29EDE09Au,
    0x215F211Du, 0x9F3FE1FDu, 0x303AA213u, 0x8E5A62F3u, 0x86E8A374u, 0x38886394u,
    0x12F1A40Fu, 0xAC9164EFu, 0xA423A568u, 0x1A436588u, 0xB5462666u, 0x0B26E686u,
    0x03942701u, 0xBDF4E7E1u, 0x5767A837u, 0xE90768D7u, 0xE1B5A950u, 0x5FD569B0u,
    0xF0D02A5Eu, 0x4EB0EABEu, 0x46022B39u, 0xF862EBD9u, 0xD21B2C42u, 0x6C7BECA2u,
    0x64C92D25u, 0xDAA9EDC5u, 0x75ACAE2Bu, 0xCBCC6ECBu, 0xC37EAF4Cu, 0x7D1E6FACu,
    0xDC4BB047u, 0x622B70A7u, 0x6A99B120u, 0xD4F971C0u, 0x7BFC322Eu, 0xC59CF2CEu,
    0xCD2E3349u, 0x734EF3A9u, 0x59373432u, 0xE757F4D2u, 0xEFE53555u, 0x5185F5B5u,
    0xFE80B65Bu, 0x40E076BBu, 0x4852B73Cu, 0xF63277DCu, 0x1CA1380Au, 0xA2C1F8EAu,
    0xAA73396Du, 0x1413F98Du, 0xBB16BA63u, 0x05767A83u, 0x0DC4BB04u, 0xB3A47BE4u,
    0x99DDBC7Fu, 0x27BD7C9Fu, 0x2F0FBD18u, 0x916F7DF8u, 0x3E6A3E16u, 0x800AFEF6u,
    0x88B83F71u, 0x36D8FF91u, 0xE509C053u, 0x5B6900B3u, 0x53DBC134u, 0xEDBB01D4u,
    0x42BE423Au, 0xFCDE82DAu, 0xF46C435Du, 0x4A0C83BDu, 0x60754426u, 0xDE1584C6u,
    0xD6A74541u, 0x68C785A1u, 0xC7C2C64Fu, 0x79A206AFu, 0x7110C728u, 0xCF7007C8u,
    0x25E3481Eu, 0x9B8388FEu, 0x93314979u, 0x2D518999u, 0x8254CA77u, 0x3C340A97u,
    0x3486CB10u, 0x8AE60BF0u, 0xA09FCC6Bu, 0x1EFF0C8Bu, 0x164DCD0Cu, 0xA82D0DECu,
    0x07284E02u, 0xB9488EE2u, 0xB1FA4F65u, 0x0F9A8F85u, 0xAECF506Eu, 0x10AF908Eu,
    0x181D5109u, 0xA67D91E9u, 0x0978D207u, 0xB71812E7u, 0xBFAAD360u, 0x01CA1380u,
    0x2BB3D41Bu, 0x95D314FBu, 0x9D61D57Cu, 0x2301159Cu, 0x8C045672u, 0x32649692u,
    0x3AD65715u, 0x84B697F5u, 0x6E25D823u, 0xD04518C3u, 0xD8F7D944u, 0x669719A4u,
    0xC9925A4Au, 0x77F29AAAu, 0x7F405B2Du, 0xC1209BCDu, 0xEB595C56u, 0x55399CB6u,
    0x5D8B5D31u, 0xE3EB9DD1u, 0x4CEEDE3Fu, 0xF28E1EDFu, 0xFA3CDF58u, 0x445C1FB8u,
    0x7284E029u, 0xCCE420C9u, 0xC456E14Eu, 0x7A3621AEu, 0xD5336240u, 0x6B53A2A0u,
    0x63E16327u, 0xDD81A3C7u, 0xF7F8645Cu, 0x4998A4BCu, 0x412A653Bu, 0xFF4AA5DBu,
    0x504FE635u, 0xEE2F26D5u, 0xE69DE752u, 0x58FD27B2u, 0xB26E6864u, 0x0C0EA884u,
    0x04BC6903u, 0xBADCA9E3u, 0x15D9EA0Du, 0xABB92AEDu, 0xA30BEB6Au, 0x1D6B2B8Au,
    0x3712EC11u, 0x89722CF1u, 0x81C0ED76u, 0x3FA02D96u, 0x90A56E78u, 0x2EC5AE98u,
    0x26776F1Fu, 0x9817AFFFu, 0x39427014u, 0x8722B0F4u, 0x8F907173u, 0x31F0B193u,
    0x9EF5F27Du, 0x2095329Du, 0x2827F31Au, 0x964733FAu, 0xBC3EF461u, 0x025E3481u,
    0x0AECF506u, 0xB48C35E6u, 0x1B897608u, 0xA5E9B6E8u, 0xAD5B776Fu, 0x133BB78Fu,
    0xF9A8F859u, 0x47C838B9u, 0x4F7AF93Eu, 0xF11A39DEu, 0x5E1F7A30u, 0xE07FBAD0u,
    0xE8CD7B57u, 0x56ADBBB7u, 0x7CD47C2Cu, 0xC2B4BCCCu, 0xCA067D4Bu, 0x7466BDABu,
    0xDB63FE45u, 0x65033EA5u, 0x6DB1FF22u, 0xD3D13FC2u,
};
inline uint32_t crcPacketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaTable: reflected CRC table for polynomial 0x03240345.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x00777879u, 0x00EEF0F2u, 0x0099888Bu, 0x01DDE1E4u, 0x01AA999Du,
    0x01331116u, 0x0144696Fu, 0x03BBC3C8u, 0x03CCBBB1u, 0x0355333Au, 0x03224B43u,
    0x0266222Cu, 0x02115A55u, 0x0288D2DEu, 0x02FFAAA7u, 0x013F811Bu, 0x0148F962u,
    0x01D171E9u, 0x01A60990u, 0x00E260FFu, 0x00951886u, 0x000C900Du, 0x007BE874u,
    0x028442D3u, 0x02F33AAAu, 0x026AB221u, 0x021DCA58u, 0x0359A337u, 0x032EDB4Eu,
    0x03B753C5u, 0x03C02BBCu, 0x027F0236u, 0x02087A4Fu, 0x0291F2C4u, 0x02E68ABDu,
    0x03A2E3D2u, 0x03D59BABu, 0x034C1320u, 0x033B6B59u, 0x01C4C1FEu, 0x01B3B987u,
    0x012A310Cu, 0x015D4975u, 0x0019201Au, 0x006E5863u, 0x00F7D0E8u, 0x0080A891u,
    0x0340832Du, 0x0337FB54u, 0x03AE73DFu, 0x03D90BA6u, 0x029D62C9u, 0x02EA1AB0u,
    0x0273923Bu, 0x0204EA42u, 0x00FB40E5u, 0x008C389Cu, 0x0015B017u, 0x0062C86Eu,
    0x0126A101u, 0x0151D978u, 0x01C851F3u, 0x01BF298Au, 0x02B602E7u, 0x02C17A9Eu,
    0x0258F215u, 0x022F8A6Cu, 0x036BE303u, 0x031C9B7Au, 0x038513F1u, 0x03F26B88u,
    0x010DC12Fu, 0x017AB956u, 0x01E331DDu, 0x019449A4u, 0x00D020CBu, 0x00A758B2u,
    0x003ED039u, 0x0049A840u, 0x038983FCu, 0x03FEFB85u, 0x0367730Eu, 0x03100B77u,
    0x02546218u, 0x02231A61u, 0x02BA92EAu, 0x02CDEA93u, 0x00324034u, 0x0045384Du,
    0x00DCB0C6u, 0x00ABC8BFu, 0x01EFA1D0u, 0x0198D9A9u, 0x01015122u, 0x0176295Bu,
    0x00C900D1u, 0x00BE78A8u, 0x0027F023u, 0x0050885Au, 0x0114E135u, 0x0163994Cu,
    0x01FA11C7u, 0x018D69BEu, 0x0372C319u, 0x0305BB60u, 0x039C33EBu, 0x03EB4B92u,
    0x02AF22FDu, 0x02D85A84u, 0x0241D20Fu, 0x0236AA76u, 0x01F681CAu, 0x0181F9B3u,
    0x01187138u, 0x016F0941u, 0x002B602Eu, 0x005C1857u, 0x00C590DCu, 0x00B2E8A5u,
    0x024D4202u, 0x023A3A7Bu, 0x02A3B2F0u, 0x02D4CA89u, 0x0390A3E6u, 0x03E7DB9Fu,
    0x037E5314u, 0x03092B6Du, 0x03240345u, 0x03537B3Cu, 0x03CAF3B7u, 0x03BD8BCEu,
    0x02F9E2A1u, 0x028E9AD8u, 0x02171253u, 0x02606A2Au, 0x009FC08Du, 0x00E8B8F4u,
    0x0071307Fu, 0x00064806u, 0x01422169u, 0x01355910u, 0x01ACD19Bu, 0x01DBA9E2u,
    0x021B825Eu, 0x026CFA27u, 0x02F572ACu, 0x02820AD5u, 0x03C663BAu, 0x03B11BC3u,
    0x03289348u, 0x035FEB31u, 0x01A04196u, 0x01D739EFu, 0x014EB164u, 0x0139C91Du,
    0x007DA072u, 0x000AD80Bu, 0x00935080u, 0x00E428F9u, 0x015B0173u, 0x012C790Au,
    0x01B5F181u, 0x01C289F8u, 0x0086E097u, 0x00F198EEu, 0x00681065u, 0x001F681Cu,
    0x02E0C2BBu, 0x0297BAC2u, 0x020E3249u, 0x02794A30u, 0x033D235Fu, 0x034A5B26u,
    0x03D3D3ADu, 0x03A4ABD4u, 0x00648068u, 0x0013F811u, 0x008A709Au, 0x00FD08E3u,
    0x01B9618Cu, 0x01CE19F5u, 0x0157917Eu, 0x0120E907u, 0x03DF43A0u, 0x03A83BD9u,
    0x0331B352u, 0x0346CB2Bu, 0x0202A244u, 0x0275DA3Du, 0x02EC52B6u, 0x029B2ACFu,
    0x019201A2u, 0x01E579DBu, 0x017CF150u, 0x010B8929u, 0x004FE046u, 0x0038983Fu,
    0x00A110B4u, 0x00D668CDu, 0x0229C26Au, 0x025EBA13u, 0x02C73298u, 0x02B04AE1u,
    0x03F4238Eu, 0x03835BF7u, 0x031AD37Cu, 0x036DAB05u, 0x00AD80B9u, 0x00DAF8C0u,
    0x0043704Bu, 0x00340832u, 0x0170615Du, 0x01071924u, 0x019E91AFu, 0x01E9E9D6u,
    0x03164371u, 0x03613B08u, 0x03F8B383u, 0x038FCBFAu, 0x02CBA295u, 0x02BCDAECu,
    0x02255267u, 0x02522A1Eu, 0x03ED0394u, 0x039A7BEDu, 0x0303F366u, 0x03748B1Fu,
    0x0230E270u, 0x02479A09u, 0x02DE1282u, 0x02A96AFBu, 0x0056C05Cu, 0x0021B825u,
    0x00B830AEu, 0x00CF48D7u, 0x018B21B8u, 0x01FC59C1u, 0x0165D14Au, 0x0112A933u,
    0x02D2828Fu, 0x02A5FAF6u, 0x023C727Du, 0x024B0A04u, 0x030F636Bu, 0x03781B12u,
    0x03E19399u, 0x0396EBE0u, 0x01694147u, 0x011E393Eu, 0x0187B1B5u, 0x01F0C9CCu,
    0x00B4A0A3u, 0x00C3D8DAu, 0x005A5051u, 0x002D2828u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceContactMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixer {
public:
    void add(const VoiceContactMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixer> voices_;
};

// HandleTableSparse: reflected CRC table for polynomial 0x66EE2685.
static const uint32_t kHandleTableSparse[256] = {
    0x00000000u, 0x6852F7B6u, 0x1D79A267u, 0x752B55D1u, 0x3AF344CEu, 0x52A1B378u,
    0x278AE6A9u, 0x4FD8111Fu, 0x75E6899Cu, 0x1DB47E2Au, 0x689F2BFBu, 0x00CDDC4Du,
    0x4F15CD52u, 0x27473AE4u, 0x526C6F35u, 0x3A3E9883u, 0x26115E33u, 0x4E43A985u,
    0x3B68FC54u, 0x533A0BE2u, 0x1CE21AFDu, 0x74B0ED4Bu, 0x019BB89Au, 0x69C94F2Cu,
    0x53F7D7AFu, 0x3BA52019u, 0x4E8E75C8u, 0x26DC827Eu, 0x69049361u, 0x015664D7u,
    0x747D3106u, 0x1C2FC6B0u, 0x4C22BC66u, 0x24704BD0u, 0x515B1E01u, 0x3909E9B7u,
    0x76D1F8A8u, 0x1E830F1Eu, 0x6BA85ACFu, 0x03FAAD79u, 0x39C435FAu, 0x5196C24Cu,
    0x24BD979Du, 0x4CEF602Bu, 0x03377134u, 0x6B658682u, 0x1E4ED353u, 0x761C24E5u,
    0x6A33E255u, 0x026115E3u, 0x774A4032u, 0x1F18B784u, 0x50C0A69Bu, 0x3892512Du,
    0x4DB904FCu, 0x25EBF34Au, 0x1FD56BC9u, 0x77879C7Fu, 0x02ACC9AEu, 0x6AFE3E18u,
    0x25262F07u, 0x4D74D8B1u, 0x385F8D60u, 0x500D7AD6u, 0x559935C7u, 0x3DCBC271u,
    0x48E097A0u, 0x20B26016u, 0x6F6A7109u, 0x073886BFu, 0x7213D36Eu, 0x1A4124D8u,
    0x207FBC5Bu, 0x482D4BEDu, 0x3D061E3Cu, 0x5554E98Au, 0x1A8CF895u, 0x72DE0F23u,
    0x07F55AF2u, 0x6FA7AD44u, 0x73886BF4u, 0x1BDA9C42u, 0x6EF1C993u, 0x06A33E25u,
    0x497B2F3Au, 0x2129D88Cu, 0x54028D5Du, 0x3C507AEBu, 0x066EE268u, 0x6E3C15DEu,
    0x1B17400Fu, 0x7345B7B9u, 0x3C9DA6A6u, 0x54CF5110u, 0x21E404C1u, 0x49B6F377u,
    0x19BB89A1u, 0x71E97E17u, 0x04C22BC6u, 0x6C90DC70u, 0x2348CD6Fu, 0x4B1A3AD9u,
    0x3E316F08u, 0x566398BEu, 0x6C5D003Du, 0x040FF78Bu, 0x7124A25Au, 0x197655ECu,
    0x56AE44F3u, 0x3EFCB345u, 0x4BD7E694u, 0x23851122u, 0x3FAAD792u, 0x57F82024u,
    0x22D375F5u, 0x4A818243u, 0x0559935Cu, 0x6D0B64EAu, 0x1820313Bu, 0x7072C68Du,
    0x4A4C5E0Eu, 0x221EA9B8u, 0x5735FC69u, 0x3F670BDFu, 0x70BF1AC0u, 0x18EDED76u,
    0x6DC6B8A7u, 0x05944F11u, 0x66EE2685u, 0x0EBCD133u, 0x7B9784E2u, 0x13C57354u,
    0x5C1D624Bu, 0x344F95FDu, 0x4164C02Cu, 0x2936379Au, 0x1308AF19u, 0x7B5A58AFu,
    0x0E710D7Eu, 0x6623FAC8u, 0x29FBEBD7u, 0x41A91C61u, 0x348249B0u, 0x5CD0BE06u,
    0x40FF78B6u, 0x28AD8F00u, 0x5D86DAD1u, 0x35D42D67u, 0x7A0C3C78u, 0x125ECBCEu,
    0x67759E1Fu, 0x0F2769A9u, 0x3519F12Au, 0x5D4B069Cu, 0x2860534Du, 0x4032A4FBu,
    0x0FEAB5E4u, 0x67B84252u, 0x12931783u, 0x7AC1E035u, 0x2ACC9AE3u, 0x429E6D55u,
    0x37B53884u, 0x5FE7CF32u, 0x103FDE2Du, 0x786D299Bu, 0x0D467C4Au, 0x65148BFCu,
    0x5F2A137Fu, 0x3778E4C9u, 0x4253B118u, 0x2A0146AEu, 0x65D957B1u, 0x0D8BA007u,
    0x78A0F5D6u, 0x10F20260u, 0x0CDDC4D0u, 0x648F3366u, 0x11A466B7u, 0x79F69101u,
    0x362E801Eu, 0x5E7C77A8u, 0x2B572279u, 0x4305D5CFu, 0x793B4D4Cu, 0x1169BAFAu,
    0x6442EF2Bu, 0x0C10189Du, 0x43C80982u, 0x2B9AFE34u, 0x5EB1ABE5u, 0x36E35C53u,
    0x33771342u, 0x5B25E4F4u, 0x2E0EB125u, 0x465C4693u, 0x0984578Cu, 0x61D6A03Au,
    0x14FDF5EBu, 0x7CAF025Du, 0x46919ADEu, 0x2EC36D68u, 0x5BE838B9u, 0x33BACF0Fu,
    0x7C62DE10u, 0x143029A6u, 0x611B7C77u, 0x09498BC1u, 0x15664D71u, 0x7D34BAC7u,
    0x081FEF16u, 0x604D18A0u, 0x2F9509BFu, 0x47C7FE09u, 0x32ECABD8u, 0x5ABE5C6Eu,
    0x6080C4EDu, 0x08D2335Bu, 0x7DF9668Au, 0x15AB913Cu, 0x5A738023u, 0x32217795u,
    0x470A2244u, 0x2F58D5F2u, 0x7F55AF24u, 0x17075892u, 0x622C0D43u, 0x0A7EFAF5u,
    0x45A6EBEAu, 0x2DF41C5Cu, 0x58DF498Du, 0x308DBE3Bu, 0x0AB326B8u, 0x62E1D10Eu,
    0x17CA84DFu, 0x7F987369u, 0x30406276u, 0x581295C0u, 0x2D39C011u, 0x456B37A7u,
    0x5944F117u, 0x311606A1u, 0x443D5370u, 0x2C6FA4C6u, 0x63B7B5D9u, 0x0BE5426Fu,
    0x7ECE17BEu, 0x169CE008u, 0x2CA2788Bu, 0x44F08F3Du, 0x31DBDAECu, 0x59892D5Au,
    0x16513C45u, 0x7E03CBF3u, 0x0B289E22u, 0x637A6994u,
};
inline uint32_t crcHandleTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotTable: reflected CRC table for polynomial 0x6C6A6C75.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x4EC2A2D6u, 0x45519D47u, 0x0B933F91u, 0x5277E265u, 0x1CB540B3u,
    0x17267F22u, 0x59E4DDF4u, 0x7C3B1C21u, 0x32F9BEF7u, 0x396A8166u, 0x77A823B0u,
    0x2E4CFE44u, 0x608E5C92u, 0x6B1D6303u, 0x25DFC1D5u, 0x20A2E0A9u, 0x6E60427Fu,
    0x65F37DEEu, 0x2B31DF38u, 0x72D502CCu, 0x3C17A01Au, 0x37849F8Bu, 0x79463D5Du,
    0x5C99FC88u, 0x125B5E5Eu, 0x19C861CFu, 0x570AC319u, 0x0EEE1EEDu, 0x402CBC3Bu,
    0x4BBF83AAu, 0x057D217Cu, 0x4145C152u, 0x0F876384u, 0x04145C15u, 0x4AD6FEC3u,
    0x13322337u, 0x5DF081E1u, 0x5663BE70u, 0x18A11CA6u, 0x3D7EDD73u, 0x73BC7FA5u,
    0x782F4034u, 0x36EDE2E2u, 0x6F093F16u, 0x21CB9DC0u, 0x2A58A251u, 0x649A0087u,
    0x61E721FBu, 0x2F25832Du, 0x24B6BCBCu, 0x6A741E6Au, 0x3390C39Eu, 0x7D526148u,
    0x76C15ED9u, 0x3803FC0Fu, 0x1DDC3DDAu, 0x531E9F0Cu, 0x588DA09Du, 0x164F024Bu,
    0x4FABDFBFu, 0x01697D69u, 0x0AFA42F8u, 0x4438E02Eu, 0x5A5F5A4Fu, 0x149DF899u,
    0x1F0EC708u, 0x51CC65DEu, 0x0828B82Au, 0x46EA1AFCu, 0x4D79256Du, 0x03BB87BBu,
    0x2664466Eu, 0x68A6E4B8u, 0x6335DB29u, 0x2DF779FFu, 0x7413A40Bu, 0x3AD106DDu,
    0x3142394Cu, 0x7F809B9Au, 0x7AFDBAE6u, 0x343F1830u, 0x3FAC27A1u, 0x716E8577u,
    0x288A5883u, 0x6648FA55u, 0x6DDBC5C4u, 0x23196712u, 0x06C6A6C7u, 0x48040411u,
    0x43973B80u, 0x0D559956u, 0x54B144A2u, 0x1A73E674u, 0x11E0D9E5u, 0x5F227B33u,
    0x1B1A9B1Du, 0x55D839CBu, 0x5E4B065Au, 0x1089A48Cu, 0x496D7978u, 0x07AFDBAEu,
    0x0C3CE43Fu, 0x42FE46E9u, 0x6721873Cu, 0x29E325EAu, 0x22701A7Bu, 0x6CB2B8ADu,
    0x35566559u, 0x7B94C78Fu, 0x7007F81Eu, 0x3EC55AC8u, 0x3BB87BB4u, 0x757AD962u,
    0x7EE9E6F3u, 0x302B4425u, 0x69CF99D1u, 0x270D3B07u, 0x2C9E0496u, 0x625CA640u,
    0x47836795u, 0x0941C543u, 0x02D2FAD2u, 0x4C105804u, 0x15F485F0u, 0x5B362726u,
    0x50A518B7u, 0x1E67BA61u, 0x6C6A6C75u, 0x22A8CEA3u, 0x293BF132u, 0x67F953E4u,
    0x3E1D8E10u, 0x70DF2CC6u, 0x7B4C1357u, 0x358EB181u, 0x10517054u, 0x5E93D282u,
    0x5500ED13u, 0x1BC24FC5u, 0x42269231u, 0x0CE430E7u, 0x07770F76u, 0x49B5ADA0u,
    0x4CC88CDCu, 0x020A2E0Au, 0x0999119Bu, 0x475BB34Du, 0x1EBF6EB9u, 0x507DCC6Fu,
    0x5BEEF3FEu, 0x152C5128u, 0x30F390FDu, 0x7E31322Bu, 0x75A20DBAu, 0x3B60AF6Cu,
    0x62847298u, 0x2C46D04Eu, 0x27D5EFDFu, 0x69174D09u, 0x2D2FAD27u, 0x63ED0FF1u,
    0x687E3060u, 0x26BC92B6u, 0x7F584F42u, 0x319AED94u, 0x3A09D205u, 0x74CB70D3u,
    0x5114B106u, 0x1FD613D0u, 0x14452C41u, 0x5A878E97u, 0x03635363u, 0x4DA1F1B5u,
    0x4632CE24u, 0x08F06CF2u, 0x0D8D4D8Eu, 0x434FEF58u, 0x48DCD0C9u, 0x061E721Fu,
    0x5FFAAFEBu, 0x11380D3Du, 0x1AAB32ACu, 0x5469907Au, 0x71B651AFu, 0x3F74F379u,
    0x34E7CCE8u, 0x7A256E3Eu, 0x23C1B3CAu, 0x6D03111Cu, 0x66902E8Du, 0x28528C5Bu,
    0x3635363Au, 0x78F794ECu, 0x7364AB7Du, 0x3DA609ABu, 0x6442D45Fu, 0x2A807689u,
    0x21134918u, 0x6FD1EBCEu, 0x4A0E2A1Bu, 0x04CC88CDu, 0x0F5FB75Cu, 0x419D158Au,
    0x1879C87Eu, 0x56BB6AA8u, 0x5D285539u, 0x13EAF7EFu, 0x1697D693u, 0x58557445u,
    0x53C64BD4u, 0x1D04E902u, 0x44E034F6u, 0x0A229620u, 0x01B1A9B1u, 0x4F730B67u,
    0x6AACCAB2u, 0x246E6864u, 0x2FFD57F5u, 0x613FF523u, 0x38DB28D7u, 0x76198A01u,
    0x7D8AB590u, 0x33481746u, 0x7770F768u, 0x39B255BEu, 0x32216A2Fu, 0x7CE3C8F9u,
    0x2507150Du, 0x6BC5B7DBu, 0x6056884Au, 0x2E942A9Cu, 0x0B4BEB49u, 0x4589499Fu,
    0x4E1A760Eu, 0x00D8D4D8u, 0x593C092Cu, 0x17FEABFAu, 0x1C6D946Bu, 0x52AF36BDu,
    0x57D217C1u, 0x1910B517u, 0x12838A86u, 0x5C412850u, 0x05A5F5A4u, 0x4B675772u,
    0x40F468E3u, 0x0E36CA35u, 0x2BE90BE0u, 0x652BA936u, 0x6EB896A7u, 0x207A3471u,
    0x799EE985u, 0x375C4B53u, 0x3CCF74C2u, 0x720DD614u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixer> voices_;
};

// LayerStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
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
    bool empty() const noexcept { return size() == 0; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorRingStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorRingStable {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenMixerFast: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerFast {
public:
    void add(const VoiceTokenMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerFast> voices_;
};

// PixelMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoicePixelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixer {
public:
    void add(const VoicePixelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixer> voices_;
};

// TicketMixerEx: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTicketMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TicketMixerEx {
public:
    void add(const VoiceTicketMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTicketMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixerEx> voices_;
};

// ProbeMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixerShared {
public:
    void add(const VoiceProbeMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixerShared> voices_;
};

// ShardReaderShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ShardReaderShared {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketQueueStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class BucketQueueStable {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTableOrdered: reflected CRC table for polynomial 0xDDB2F81B.
static const uint32_t kCellTableOrdered[256] = {
    0x00000000u, 0x387A3F97u, 0x70F47F2Eu, 0x488E40B9u, 0xE1E8FE5Cu, 0xD992C1CBu,
    0x911C8172u, 0xA966BEE5u, 0x78B40C8Fu, 0x40CE3318u, 0x084073A1u, 0x303A4C36u,
    0x995CF2D3u, 0xA126CD44u, 0xE9A88DFDu, 0xD1D2B26Au, 0xF168191Eu, 0xC9122689u,
    0x819C6630u, 0xB9E659A7u, 0x1080E742u, 0x28FAD8D5u, 0x6074986Cu, 0x580EA7FBu,
    0x89DC1591u, 0xB1A62A06u, 0xF9286ABFu, 0xC1525528u, 0x6834EBCDu, 0x504ED45Au,
    0x18C094E3u, 0x20BAAB74u, 0x59B5C20Bu, 0x61CFFD9Cu, 0x2941BD25u, 0x113B82B2u,
    0xB85D3C57u, 0x802703C0u, 0xC8A94379u, 0xF0D37CEEu, 0x2101CE84u, 0x197BF113u,
    0x51F5B1AAu, 0x698F8E3Du, 0xC0E930D8u, 0xF8930F4Fu, 0xB01D4FF6u, 0x88677061u,
    0xA8DDDB15u, 0x90A7E482u, 0xD829A43Bu, 0xE0539BACu, 0x49352549u, 0x714F1ADEu,
    0x39C15A67u, 0x01BB65F0u, 0xD069D79Au, 0xE813E80Du, 0xA09DA8B4u, 0x98E79723u,
    0x318129C6u, 0x09FB1651u, 0x417556E8u, 0x790F697Fu, 0xB36B8416u, 0x8B11BB81u,
    0xC39FFB38u, 0xFBE5C4AFu, 0x52837A4Au, 0x6AF945DDu, 0x22770564u, 0x1A0D3AF3u,
    0xCBDF8899u, 0xF3A5B70Eu, 0xBB2BF7B7u, 0x8351C820u, 0x2A3776C5u, 0x124D4952u,
    0x5AC309EBu, 0x62B9367Cu, 0x42039D08u, 0x7A79A29Fu, 0x32F7E226u, 0x0A8DDDB1u,
    0xA3EB6354u, 0x9B915CC3u, 0xD31F1C7Au, 0xEB6523EDu, 0x3AB79187u, 0x02CDAE10u,
    0x4A43EEA9u, 0x7239D13Eu, 0xDB5F6FDBu, 0xE325504Cu, 0xABAB10F5u, 0x93D12F62u,
    0xEADE461Du, 0xD2A4798Au, 0x9A2A3933u, 0xA25006A4u, 0x0B36B841u, 0x334C87D6u,
    0x7BC2C76Fu, 0x43B8F8F8u, 0x926A4A92u, 0xAA107505u, 0xE29E35BCu, 0xDAE40A2Bu,
    0x7382B4CEu, 0x4BF88B59u, 0x0376CBE0u, 0x3B0CF477u, 0x1BB65F03u, 0x23CC6094u,
    0x6B42202Du, 0x53381FBAu, 0xFA5EA15Fu, 0xC2249EC8u, 0x8AAADE71u, 0xB2D0E1E6u,
    0x6302538Cu, 0x5B786C1Bu, 0x13F62CA2u, 0x2B8C1335u, 0x82EAADD0u, 0xBA909247u,
    0xF21ED2FEu, 0xCA64ED69u, 0xDDB2F81Bu, 0xE5C8C78Cu, 0xAD468735u, 0x953CB8A2u,
    0x3C5A0647u, 0x042039D0u, 0x4CAE7969u, 0x74D446FEu, 0xA506F494u, 0x9D7CCB03u,
    0xD5F28BBAu, 0xED88B42Du, 0x44EE0AC8u, 0x7C94355Fu, 0x341A75E6u, 0x0C604A71u,
    0x2CDAE105u, 0x14A0DE92u, 0x5C2E9E2Bu, 0x6454A1BCu, 0xCD321F59u, 0xF54820CEu,
    0xBDC66077u, 0x85BC5FE0u, 0x546EED8Au, 0x6C14D21Du, 0x249A92A4u, 0x1CE0AD33u,
    0xB58613D6u, 0x8DFC2C41u, 0xC5726CF8u, 0xFD08536Fu, 0x84073A10u, 0xBC7D0587u,
    0xF4F3453Eu, 0xCC897AA9u, 0x65EFC44Cu, 0x5D95FBDBu, 0x151BBB62u, 0x2D6184F5u,
    0xFCB3369Fu, 0xC4C90908u, 0x8C4749B1u, 0xB43D7626u, 0x1D5BC8C3u, 0x2521F754u,
    0x6DAFB7EDu, 0x55D5887Au, 0x756F230Eu, 0x4D151C99u, 0x059B5C20u, 0x3DE163B7u,
    0x9487DD52u, 0xACFDE2C5u, 0xE473A27Cu, 0xDC099DEBu, 0x0DDB2F81u, 0x35A11016u,
    0x7D2F50AFu, 0x45556F38u, 0xEC33D1DDu, 0xD449EE4Au, 0x9CC7AEF3u, 0xA4BD9164u,
    0x6ED97C0Du, 0x56A3439Au, 0x1E2D0323u, 0x26573CB4u, 0x8F318251u, 0xB74BBDC6u,
    0xFFC5FD7Fu, 0xC7BFC2E8u, 0x166D7082u, 0x2E174F15u, 0x66990FACu, 0x5EE3303Bu,
    0xF7858EDEu, 0xCFFFB149u, 0x8771F1F0u, 0xBF0BCE67u, 0x9FB16513u, 0xA7CB5A84u,
    0xEF451A3Du, 0xD73F25AAu, 0x7E599B4Fu, 0x4623A4D8u, 0x0EADE461u, 0x36D7DBF6u,
    0xE705699Cu, 0xDF7F560Bu, 0x97F116B2u, 0xAF8B2925u, 0x06ED97C0u, 0x3E97A857u,
    0x7619E8EEu, 0x4E63D779u, 0x376CBE06u, 0x0F168191u, 0x4798C128u, 0x7FE2FEBFu,
    0xD684405Au, 0xEEFE7FCDu, 0xA6703F74u, 0x9E0A00E3u, 0x4FD8B289u, 0x77A28D1Eu,
    0x3F2CCDA7u, 0x0756F230u, 0xAE304CD5u, 0x964A7342u, 0xDEC433FBu, 0xE6BE0C6Cu,
    0xC604A718u, 0xFE7E988Fu, 0xB6F0D836u, 0x8E8AE7A1u, 0x27EC5944u, 0x1F9666D3u,
    0x5718266Au, 0x6F6219FDu, 0xBEB0AB97u, 0x86CA9400u, 0xCE44D4B9u, 0xF63EEB2Eu,
    0x5F5855CBu, 0x67226A5Cu, 0x2FAC2AE5u, 0x17D61572u,
};
inline uint32_t crcCellTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
