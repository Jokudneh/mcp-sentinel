// src/audio/cues/batch_reader_064e.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <functional>
#include <array>
#include <thread>
#include <cstring>
#include <utility>

namespace ath::audio {

static constexpr const char* kBuild_064e = "41.30-beta";

enum class SlotModeLite : uint16_t {
    Sensor = 0,
    Muted = 1,
    Reliable = 4,
    Pending = 3,
    Closed = 5,
    Predicted = 6,
    Unreliable = 12,
    Duplicate = 7,
    Corrected = 32,
    Stalled = 9,
    Resolved = 20,
    Clean = 11,
    Unique = 13,
    Sleeping = 14,
    Queued = 15,
    Faded = 30,
    Active = 33,
    Interpolated = 17,
    OneShot = 18,
    Late = 19,
    Ordered = 80,
    Idle = 21
};
inline const char* toString(SlotModeLite v) {
    switch (v) {
        case SlotModeLite::Sensor: return "Sensor";
        case SlotModeLite::Muted: return "Muted";
        case SlotModeLite::Reliable: return "Reliable";
        case SlotModeLite::Pending: return "Pending";
        case SlotModeLite::Closed: return "Closed";
        case SlotModeLite::Predicted: return "Predicted";
        case SlotModeLite::Unreliable: return "Unreliable";
        case SlotModeLite::Duplicate: return "Duplicate";
        case SlotModeLite::Corrected: return "Corrected";
        case SlotModeLite::Stalled: return "Stalled";
        case SlotModeLite::Resolved: return "Resolved";
        case SlotModeLite::Clean: return "Clean";
        case SlotModeLite::Unique: return "Unique";
        case SlotModeLite::Sleeping: return "Sleeping";
        case SlotModeLite::Queued: return "Queued";
        case SlotModeLite::Faded: return "Faded";
        case SlotModeLite::Active: return "Active";
        case SlotModeLite::Interpolated: return "Interpolated";
        case SlotModeLite::OneShot: return "OneShot";
        case SlotModeLite::Late: return "Late";
        case SlotModeLite::Ordered: return "Ordered";
        case SlotModeLite::Idle: return "Idle";
    }
    return "?";
}

// EntrySinkMt: ring of formatted log records; oldest overwritten when full.
class EntrySinkMt {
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

// AnchorTableMt: reflected CRC table for polynomial 0x7270375B.
static const uint32_t kAnchorTableMt[256] = {
    0x00000000u, 0x68E6194Bu, 0x352C5C21u, 0x5DCA456Au, 0x6A58B842u, 0x02BEA109u,
    0x5F74E463u, 0x3792FD28u, 0x30511E33u, 0x58B70778u, 0x057D4212u, 0x6D9B5B59u,
    0x5A09A671u, 0x32EFBF3Au, 0x6F25FA50u, 0x07C3E31Bu, 0x60A23C66u, 0x0844252Du,
    0x558E6047u, 0x3D68790Cu, 0x0AFA8424u, 0x621C9D6Fu, 0x3FD6D805u, 0x5730C14Eu,
    0x50F32255u, 0x38153B1Eu, 0x65DF7E74u, 0x0D39673Fu, 0x3AAB9A17u, 0x524D835Cu,
    0x0F87C636u, 0x6761DF7Du, 0x25A4167Bu, 0x4D420F30u, 0x10884A5Au, 0x786E5311u,
    0x4FFCAE39u, 0x271AB772u, 0x7AD0F218u, 0x1236EB53u, 0x15F50848u, 0x7D131103u,
    0x20D95469u, 0x483F4D22u, 0x7FADB00Au, 0x174BA941u, 0x4A81EC2Bu, 0x2267F560u,
    0x45062A1Du, 0x2DE03356u, 0x702A763Cu, 0x18CC6F77u, 0x2F5E925Fu, 0x47B88B14u,
    0x1A72CE7Eu, 0x7294D735u, 0x7557342Eu, 0x1DB12D65u, 0x407B680Fu, 0x289D7144u,
    0x1F0F8C6Cu, 0x77E99527u, 0x2A23D04Du, 0x42C5C906u, 0x4B482CF6u, 0x23AE35BDu,
    0x7E6470D7u, 0x1682699Cu, 0x211094B4u, 0x49F68DFFu, 0x143CC895u, 0x7CDAD1DEu,
    0x7B1932C5u, 0x13FF2B8Eu, 0x4E356EE4u, 0x26D377AFu, 0x11418A87u, 0x79A793CCu,
    0x246DD6A6u, 0x4C8BCFEDu, 0x2BEA1090u, 0x430C09DBu, 0x1EC64CB1u, 0x762055FAu,
    0x41B2A8D2u, 0x2954B199u, 0x749EF4F3u, 0x1C78EDB8u, 0x1BBB0EA3u, 0x735D17E8u,
    0x2E975282u, 0x46714BC9u, 0x71E3B6E1u, 0x1905AFAAu, 0x44CFEAC0u, 0x2C29F38Bu,
    0x6EEC3A8Du, 0x060A23C6u, 0x5BC066ACu, 0x33267FE7u, 0x04B482CFu, 0x6C529B84u,
    0x3198DEEEu, 0x597EC7A5u, 0x5EBD24BEu, 0x365B3DF5u, 0x6B91789Fu, 0x037761D4u,
    0x34E59CFCu, 0x5C0385B7u, 0x01C9C0DDu, 0x692FD996u, 0x0E4E06EBu, 0x66A81FA0u,
    0x3B625ACAu, 0x53844381u, 0x6416BEA9u, 0x0CF0A7E2u, 0x513AE288u, 0x39DCFBC3u,
    0x3E1F18D8u, 0x56F90193u, 0x0B3344F9u, 0x63D55DB2u, 0x5447A09Au, 0x3CA1B9D1u,
    0x616BFCBBu, 0x098DE5F0u, 0x7270375Bu, 0x1A962E10u, 0x475C6B7Au, 0x2FBA7231u,
    0x18288F19u, 0x70CE9652u, 0x2D04D338u, 0x45E2CA73u, 0x42212968u, 0x2AC73023u,
    0x770D7549u, 0x1FEB6C02u, 0x2879912Au, 0x409F8861u, 0x1D55CD0Bu, 0x75B3D440u,
    0x12D20B3Du, 0x7A341276u, 0x27FE571Cu, 0x4F184E57u, 0x788AB37Fu, 0x106CAA34u,
    0x4DA6EF5Eu, 0x2540F615u, 0x2283150Eu, 0x4A650C45u, 0x17AF492Fu, 0x7F495064u,
    0x48DBAD4Cu, 0x203DB407u, 0x7DF7F16Du, 0x1511E826u, 0x57D42120u, 0x3F32386Bu,
    0x62F87D01u, 0x0A1E644Au, 0x3D8C9962u, 0x556A8029u, 0x08A0C543u, 0x6046DC08u,
    0x67853F13u, 0x0F632658u, 0x52A96332u, 0x3A4F7A79u, 0x0DDD8751u, 0x653B9E1Au,
    0x38F1DB70u, 0x5017C23Bu, 0x37761D46u, 0x5F90040Du, 0x025A4167u, 0x6ABC582Cu,
    0x5D2EA504u, 0x35C8BC4Fu, 0x6802F925u, 0x00E4E06Eu, 0x07270375u, 0x6FC11A3Eu,
    0x320B5F54u, 0x5AED461Fu, 0x6D7FBB37u, 0x0599A27Cu, 0x5853E716u, 0x30B5FE5Du,
    0x39381BADu, 0x51DE02E6u, 0x0C14478Cu, 0x64F25EC7u, 0x5360A3EFu, 0x3B86BAA4u,
    0x664CFFCEu, 0x0EAAE685u, 0x0969059Eu, 0x618F1CD5u, 0x3C4559BFu, 0x54A340F4u,
    0x6331BDDCu, 0x0BD7A497u, 0x561DE1FDu, 0x3EFBF8B6u, 0x599A27CBu, 0x317C3E80u,
    0x6CB67BEAu, 0x045062A1u, 0x33C29F89u, 0x5B2486C2u, 0x06EEC3A8u, 0x6E08DAE3u,
    0x69CB39F8u, 0x012D20B3u, 0x5CE765D9u, 0x34017C92u, 0x039381BAu, 0x6B7598F1u,
    0x36BFDD9Bu, 0x5E59C4D0u, 0x1C9C0DD6u, 0x747A149Du, 0x29B051F7u, 0x415648BCu,
    0x76C4B594u, 0x1E22ACDFu, 0x43E8E9B5u, 0x2B0EF0FEu, 0x2CCD13E5u, 0x442B0AAEu,
    0x19E14FC4u, 0x7107568Fu, 0x4695ABA7u, 0x2E73B2ECu, 0x73B9F786u, 0x1B5FEECDu,
    0x7C3E31B0u, 0x14D828FBu, 0x49126D91u, 0x21F474DAu, 0x166689F2u, 0x7E8090B9u,
    0x234AD5D3u, 0x4BACCC98u, 0x4C6F2F83u, 0x248936C8u, 0x794373A2u, 0x11A56AE9u,
    0x263797C1u, 0x4ED18E8Au, 0x131BCBE0u, 0x7BFDD2ABu,
};
inline uint32_t crcAnchorTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketTableStable: reflected CRC table for polynomial 0x1C20A54D.
static const uint32_t kTicketTableStable[256] = {
    0x00000000u, 0x0EB99453u, 0x1D7328A6u, 0x13CABCF5u, 0x02A71BD7u, 0x0C1E8F84u,
    0x1FD43371u, 0x116DA722u, 0x054E37AEu, 0x0BF7A3FDu, 0x183D1F08u, 0x16848B5Bu,
    0x07E92C79u, 0x0950B82Au, 0x1A9A04DFu, 0x1423908Cu, 0x0A9C6F5Cu, 0x0425FB0Fu,
    0x17EF47FAu, 0x1956D3A9u, 0x083B748Bu, 0x0682E0D8u, 0x15485C2Du, 0x1BF1C87Eu,
    0x0FD258F2u, 0x016BCCA1u, 0x12A17054u, 0x1C18E407u, 0x0D754325u, 0x03CCD776u,
    0x10066B83u, 0x1EBFFFD0u, 0x1538DEB8u, 0x1B814AEBu, 0x084BF61Eu, 0x06F2624Du,
    0x179FC56Fu, 0x1926513Cu, 0x0AECEDC9u, 0x0455799Au, 0x1076E916u, 0x1ECF7D45u,
    0x0D05C1B0u, 0x03BC55E3u, 0x12D1F2C1u, 0x1C686692u, 0x0FA2DA67u, 0x011B4E34u,
    0x1FA4B1E4u, 0x111D25B7u, 0x02D79942u, 0x0C6E0D11u, 0x1D03AA33u, 0x13BA3E60u,
    0x00708295u, 0x0EC916C6u, 0x1AEA864Au, 0x14531219u, 0x0799AEECu, 0x09203ABFu,
    0x184D9D9Du, 0x16F409CEu, 0x053EB53Bu, 0x0B872168u, 0x1230F7EBu, 0x1C8963B8u,
    0x0F43DF4Du, 0x01FA4B1Eu, 0x1097EC3Cu, 0x1E2E786Fu, 0x0DE4C49Au, 0x035D50C9u,
    0x177EC045u, 0x19C75416u, 0x0A0DE8E3u, 0x04B47CB0u, 0x15D9DB92u, 0x1B604FC1u,
    0x08AAF334u, 0x06136767u, 0x18AC98B7u, 0x16150CE4u, 0x05DFB011u, 0x0B662442u,
    0x1A0B8360u, 0x14B21733u, 0x0778ABC6u, 0x09C13F95u, 0x1DE2AF19u, 0x135B3B4Au,
    0x009187BFu, 0x0E2813ECu, 0x1F45B4CEu, 0x11FC209Du, 0x02369C68u, 0x0C8F083Bu,
    0x07082953u, 0x09B1BD00u, 0x1A7B01F5u, 0x14C295A6u, 0x05AF3284u, 0x0B16A6D7u,
    0x18DC1A22u, 0x16658E71u, 0x02461EFDu, 0x0CFF8AAEu, 0x1F35365Bu, 0x118CA208u,
    0x00E1052Au, 0x0E589179u, 0x1D922D8Cu, 0x132BB9DFu, 0x0D94460Fu, 0x032DD25Cu,
    0x10E76EA9u, 0x1E5EFAFAu, 0x0F335DD8u, 0x018AC98Bu, 0x1240757Eu, 0x1CF9E12Du,
    0x08DA71A1u, 0x0663E5F2u, 0x15A95907u, 0x1B10CD54u, 0x0A7D6A76u, 0x04C4FE25u,
    0x170E42D0u, 0x19B7D683u, 0x1C20A54Du, 0x1299311Eu, 0x01538DEBu, 0x0FEA19B8u,
    0x1E87BE9Au, 0x103E2AC9u, 0x03F4963Cu, 0x0D4D026Fu, 0x196E92E3u, 0x17D706B0u,
    0x041DBA45u, 0x0AA42E16u, 0x1BC98934u, 0x15701D67u, 0x06BAA192u, 0x080335C1u,
    0x16BCCA11u, 0x18055E42u, 0x0BCFE2B7u, 0x057676E4u, 0x141BD1C6u, 0x1AA24595u,
    0x0968F960u, 0x07D16D33u, 0x13F2FDBFu, 0x1D4B69ECu, 0x0E81D519u, 0x0038414Au,
    0x1155E668u, 0x1FEC723Bu, 0x0C26CECEu, 0x029F5A9Du, 0x09187BF5u, 0x07A1EFA6u,
    0x146B5353u, 0x1AD2C700u, 0x0BBF6022u, 0x0506F471u, 0x16CC4884u, 0x1875DCD7u,
    0x0C564C5Bu, 0x02EFD808u, 0x112564FDu, 0x1F9CF0AEu, 0x0EF1578Cu, 0x0048C3DFu,
    0x13827F2Au, 0x1D3BEB79u, 0x038414A9u, 0x0D3D80FAu, 0x1EF73C0Fu, 0x104EA85Cu,
    0x01230F7Eu, 0x0F9A9B2Du, 0x1C5027D8u, 0x12E9B38Bu, 0x06CA2307u, 0x0873B754u,
    0x1BB90BA1u, 0x15009FF2u, 0x046D38D0u, 0x0AD4AC83u, 0x191E1076u, 0x17A78425u,
    0x0E1052A6u, 0x00A9C6F5u, 0x13637A00u, 0x1DDAEE53u, 0x0CB74971u, 0x020EDD22u,
    0x11C461D7u, 0x1F7DF584u, 0x0B5E6508u, 0x05E7F15Bu, 0x162D4DAEu, 0x1894D9FDu,
    0x09F97EDFu, 0x0740EA8Cu, 0x148A5679u, 0x1A33C22Au, 0x048C3DFAu, 0x0A35A9A9u,
    0x19FF155Cu, 0x1746810Fu, 0x062B262Du, 0x0892B27Eu, 0x1B580E8Bu, 0x15E19AD8u,
    0x01C20A54u, 0x0F7B9E07u, 0x1CB122F2u, 0x1208B6A1u, 0x03651183u, 0x0DDC85D0u,
    0x1E163925u, 0x10AFAD76u, 0x1B288C1Eu, 0x1591184Du, 0x065BA4B8u, 0x08E230EBu,
    0x198F97C9u, 0x1736039Au, 0x04FCBF6Fu, 0x0A452B3Cu, 0x1E66BBB0u, 0x10DF2FE3u,
    0x03159316u, 0x0DAC0745u, 0x1CC1A067u, 0x12783434u, 0x01B288C1u, 0x0F0B1C92u,
    0x11B4E342u, 0x1F0D7711u, 0x0CC7CBE4u, 0x027E5FB7u, 0x1313F895u, 0x1DAA6CC6u,
    0x0E60D033u, 0x00D94460u, 0x14FAD4ECu, 0x1A4340BFu, 0x0989FC4Au, 0x07306819u,
    0x165DCF3Bu, 0x18E45B68u, 0x0B2EE79Du, 0x059773CEu,
};
inline uint32_t crcTicketTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
