// src/net/schema/ticket_tree_05e7.cpp
// ath engine 41.30-beta -- net/schema
#include <utility>
#include <cmath>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <memory>
#include <vector>
#include <new>
#include <atomic>
#include "ath/core/anchor_allocator_068a.h"
#include "ath/render/slot_window_0b6e.h"

namespace ath::net {

static constexpr const char* kBuild_05e7 = "41.30-beta";

// TileTableLocal: reflected CRC table for polynomial 0x6B8F93ED.
static const uint32_t kTileTableLocal[256] = {
    0x00000000u, 0x02255DF7u, 0x044ABBEEu, 0x066FE619u, 0x089577DCu, 0x0AB02A2Bu,
    0x0CDFCC32u, 0x0EFA91C5u, 0x112AEFB8u, 0x130FB24Fu, 0x15605456u, 0x174509A1u,
    0x19BF9864u, 0x1B9AC593u, 0x1DF5238Au, 0x1FD07E7Du, 0x2255DF70u, 0x20708287u,
    0x261F649Eu, 0x243A3969u, 0x2AC0A8ACu, 0x28E5F55Bu, 0x2E8A1342u, 0x2CAF4EB5u,
    0x337F30C8u, 0x315A6D3Fu, 0x37358B26u, 0x3510D6D1u, 0x3BEA4714u, 0x39CF1AE3u,
    0x3FA0FCFAu, 0x3D85A10Du, 0x44ABBEE0u, 0x468EE317u, 0x40E1050Eu, 0x42C458F9u,
    0x4C3EC93Cu, 0x4E1B94CBu, 0x487472D2u, 0x4A512F25u, 0x55815158u, 0x57A40CAFu,
    0x51CBEAB6u, 0x53EEB741u, 0x5D142684u, 0x5F317B73u, 0x595E9D6Au, 0x5B7BC09Du,
    0x66FE6190u, 0x64DB3C67u, 0x62B4DA7Eu, 0x60918789u, 0x6E6B164Cu, 0x6C4E4BBBu,
    0x6A21ADA2u, 0x6804F055u, 0x77D48E28u, 0x75F1D3DFu, 0x739E35C6u, 0x71BB6831u,
    0x7F41F9F4u, 0x7D64A403u, 0x7B0B421Au, 0x792E1FEDu, 0x5E485A1Bu, 0x5C6D07ECu,
    0x5A02E1F5u, 0x5827BC02u, 0x56DD2DC7u, 0x54F87030u, 0x52979629u, 0x50B2CBDEu,
    0x4F62B5A3u, 0x4D47E854u, 0x4B280E4Du, 0x490D53BAu, 0x47F7C27Fu, 0x45D29F88u,
    0x43BD7991u, 0x41982466u, 0x7C1D856Bu, 0x7E38D89Cu, 0x78573E85u, 0x7A726372u,
    0x7488F2B7u, 0x76ADAF40u, 0x70C24959u, 0x72E714AEu, 0x6D376AD3u, 0x6F123724u,
    0x697DD13Du, 0x6B588CCAu, 0x65A21D0Fu, 0x678740F8u, 0x61E8A6E1u, 0x63CDFB16u,
    0x1AE3E4FBu, 0x18C6B90Cu, 0x1EA95F15u, 0x1C8C02E2u, 0x12769327u, 0x1053CED0u,
    0x163C28C9u, 0x1419753Eu, 0x0BC90B43u, 0x09EC56B4u, 0x0F83B0ADu, 0x0DA6ED5Au,
    0x035C7C9Fu, 0x01792168u, 0x0716C771u, 0x05339A86u, 0x38B63B8Bu, 0x3A93667Cu,
    0x3CFC8065u, 0x3ED9DD92u, 0x30234C57u, 0x320611A0u, 0x3469F7B9u, 0x364CAA4Eu,
    0x299CD433u, 0x2BB989C4u, 0x2DD66FDDu, 0x2FF3322Au, 0x2109A3EFu, 0x232CFE18u,
    0x25431801u, 0x276645F6u, 0x6B8F93EDu, 0x69AACE1Au, 0x6FC52803u, 0x6DE075F4u,
    0x631AE431u, 0x613FB9C6u, 0x67505FDFu, 0x65750228u, 0x7AA57C55u, 0x788021A2u,
    0x7EEFC7BBu, 0x7CCA9A4Cu, 0x72300B89u, 0x7015567Eu, 0x767AB067u, 0x745FED90u,
    0x49DA4C9Du, 0x4BFF116Au, 0x4D90F773u, 0x4FB5AA84u, 0x414F3B41u, 0x436A66B6u,
    0x450580AFu, 0x4720DD58u, 0x58F0A325u, 0x5AD5FED2u, 0x5CBA18CBu, 0x5E9F453Cu,
    0x5065D4F9u, 0x5240890Eu, 0x542F6F17u, 0x560A32E0u, 0x2F242D0Du, 0x2D0170FAu,
    0x2B6E96E3u, 0x294BCB14u, 0x27B15AD1u, 0x25940726u, 0x23FBE13Fu, 0x21DEBCC8u,
    0x3E0EC2B5u, 0x3C2B9F42u, 0x3A44795Bu, 0x386124ACu, 0x369BB569u, 0x34BEE89Eu,
    0x32D10E87u, 0x30F45370u, 0x0D71F27Du, 0x0F54AF8Au, 0x093B4993u, 0x0B1E1464u,
    0x05E485A1u, 0x07C1D856u, 0x01AE3E4Fu, 0x038B63B8u, 0x1C5B1DC5u, 0x1E7E4032u,
    0x1811A62Bu, 0x1A34FBDCu, 0x14CE6A19u, 0x16EB37EEu, 0x1084D1F7u, 0x12A18C00u,
    0x35C7C9F6u, 0x37E29401u, 0x318D7218u, 0x33A82FEFu, 0x3D52BE2Au, 0x3F77E3DDu,
    0x391805C4u, 0x3B3D5833u, 0x24ED264Eu, 0x26C87BB9u, 0x20A79DA0u, 0x2282C057u,
    0x2C785192u, 0x2E5D0C65u, 0x2832EA7Cu, 0x2A17B78Bu, 0x17921686u, 0x15B74B71u,
    0x13D8AD68u, 0x11FDF09Fu, 0x1F07615Au, 0x1D223CADu, 0x1B4DDAB4u, 0x19688743u,
    0x06B8F93Eu, 0x049DA4C9u, 0x02F242D0u, 0x00D71F27u, 0x0E2D8EE2u, 0x0C08D315u,
    0x0A67350Cu, 0x084268FBu, 0x716C7716u, 0x73492AE1u, 0x7526CCF8u, 0x7703910Fu,
    0x79F900CAu, 0x7BDC5D3Du, 0x7DB3BB24u, 0x7F96E6D3u, 0x604698AEu, 0x6263C559u,
    0x640C2340u, 0x66297EB7u, 0x68D3EF72u, 0x6AF6B285u, 0x6C99549Cu, 0x6EBC096Bu,
    0x5339A866u, 0x511CF591u, 0x57731388u, 0x55564E7Fu, 0x5BACDFBAu, 0x5989824Du,
    0x5FE66454u, 0x5DC339A3u, 0x421347DEu, 0x40361A29u, 0x4659FC30u, 0x447CA1C7u,
    0x4A863002u, 0x48A36DF5u, 0x4ECC8BECu, 0x4CE9D61Bu,
};
inline uint32_t crcTileTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class ChunkWriterEx {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct TileMsgPacked {
    int32_t armor{};
    uint64_t health{};
    uint16_t lod{};
    int32_t flags{};
    uint64_t ping{};
    uint64_t stance{};
};
inline void write(ChunkWriterEx& w, const TileMsgPacked& s) {
    w.writeVarint(0xA5F4);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
}
inline bool read(GlyphReader& r, TileMsgPacked& s) {
    if (r.readVarint() != 0xA5F4u) return false;
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// PacketTable: reflected CRC table for polynomial 0x2D1C880D.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x3A14637Bu, 0x2E11D6EDu, 0x1405B596u, 0x061ABDC1u, 0x3C0EDEBAu,
    0x280B6B2Cu, 0x121F0857u, 0x0C357B82u, 0x362118F9u, 0x2224AD6Fu, 0x1830CE14u,
    0x0A2FC643u, 0x303BA538u, 0x243E10AEu, 0x1E2A73D5u, 0x186AF704u, 0x227E947Fu,
    0x367B21E9u, 0x0C6F4292u, 0x1E704AC5u, 0x246429BEu, 0x30619C28u, 0x0A75FF53u,
    0x145F8C86u, 0x2E4BEFFDu, 0x3A4E5A6Bu, 0x005A3910u, 0x12453147u, 0x2851523Cu,
    0x3C54E7AAu, 0x064084D1u, 0x30D5EE08u, 0x0AC18D73u, 0x1EC438E5u, 0x24D05B9Eu,
    0x36CF53C9u, 0x0CDB30B2u, 0x18DE8524u, 0x22CAE65Fu, 0x3CE0958Au, 0x06F4F6F1u,
    0x12F14367u, 0x28E5201Cu, 0x3AFA284Bu, 0x00EE4B30u, 0x14EBFEA6u, 0x2EFF9DDDu,
    0x28BF190Cu, 0x12AB7A77u, 0x06AECFE1u, 0x3CBAAC9Au, 0x2EA5A4CDu, 0x14B1C7B6u,
    0x00B47220u, 0x3AA0115Bu, 0x248A628Eu, 0x1E9E01F5u, 0x0A9BB463u, 0x308FD718u,
    0x2290DF4Fu, 0x1884BC34u, 0x0C8109A2u, 0x36956AD9u, 0x3B92CC0Bu, 0x0186AF70u,
    0x15831AE6u, 0x2F97799Du, 0x3D8871CAu, 0x079C12B1u, 0x1399A727u, 0x298DC45Cu,
    0x37A7B789u, 0x0DB3D4F2u, 0x19B66164u, 0x23A2021Fu, 0x31BD0A48u, 0x0BA96933u,
    0x1FACDCA5u, 0x25B8BFDEu, 0x23F83B0Fu, 0x19EC5874u, 0x0DE9EDE2u, 0x37FD8E99u,
    0x25E286CEu, 0x1FF6E5B5u, 0x0BF35023u, 0x31E73358u, 0x2FCD408Du, 0x15D923F6u,
    0x01DC9660u, 0x3BC8F51Bu, 0x29D7FD4Cu, 0x13C39E37u, 0x07C62BA1u, 0x3DD248DAu,
    0x0B472203u, 0x31534178u, 0x2556F4EEu, 0x1F429795u, 0x0D5D9FC2u, 0x3749FCB9u,
    0x234C492Fu, 0x19582A54u, 0x07725981u, 0x3D663AFAu, 0x29638F6Cu, 0x1377EC17u,
    0x0168E440u, 0x3B7C873Bu, 0x2F7932ADu, 0x156D51D6u, 0x132DD507u, 0x2939B67Cu,
    0x3D3C03EAu, 0x07286091u, 0x153768C6u, 0x2F230BBDu, 0x3B26BE2Bu, 0x0132DD50u,
    0x1F18AE85u, 0x250CCDFEu, 0x31097868u, 0x0B1D1B13u, 0x19021344u, 0x2316703Fu,
    0x3713C5A9u, 0x0D07A6D2u, 0x2D1C880Du, 0x1708EB76u, 0x030D5EE0u, 0x39193D9Bu,
    0x2B0635CCu, 0x111256B7u, 0x0517E321u, 0x3F03805Au, 0x2129F38Fu, 0x1B3D90F4u,
    0x0F382562u, 0x352C4619u, 0x27334E4Eu, 0x1D272D35u, 0x092298A3u, 0x3336FBD8u,
    0x35767F09u, 0x0F621C72u, 0x1B67A9E4u, 0x2173CA9Fu, 0x336CC2C8u, 0x0978A1B3u,
    0x1D7D1425u, 0x2769775Eu, 0x3943048Bu, 0x035767F0u, 0x1752D266u, 0x2D46B11Du,
    0x3F59B94Au, 0x054DDA31u, 0x11486FA7u, 0x2B5C0CDCu, 0x1DC96605u, 0x27DD057Eu,
    0x33D8B0E8u, 0x09CCD393u, 0x1BD3DBC4u, 0x21C7B8BFu, 0x35C20D29u, 0x0FD66E52u,
    0x11FC1D87u, 0x2BE87EFCu, 0x3FEDCB6Au, 0x05F9A811u, 0x17E6A046u, 0x2DF2C33Du,
    0x39F776ABu, 0x03E315D0u, 0x05A39101u, 0x3FB7F27Au, 0x2BB247ECu, 0x11A62497u,
    0x03B92CC0u, 0x39AD4FBBu, 0x2DA8FA2Du, 0x17BC9956u, 0x0996EA83u, 0x338289F8u,
    0x27873C6Eu, 0x1D935F15u, 0x0F8C5742u, 0x35983439u, 0x219D81AFu, 0x1B89E2D4u,
    0x168E4406u, 0x2C9A277Du, 0x389F92EBu, 0x028BF190u, 0x1094F9C7u, 0x2A809ABCu,
    0x3E852F2Au, 0x04914C51u, 0x1ABB3F84u, 0x20AF5CFFu, 0x34AAE969u, 0x0EBE8A12u,
    0x1CA18245u, 0x26B5E13Eu, 0x32B054A8u, 0x08A437D3u, 0x0EE4B302u, 0x34F0D079u,
    0x20F565EFu, 0x1AE10694u, 0x08FE0EC3u, 0x32EA6DB8u, 0x26EFD82Eu, 0x1CFBBB55u,
    0x02D1C880u, 0x38C5ABFBu, 0x2CC01E6Du, 0x16D47D16u, 0x04CB7541u, 0x3EDF163Au,
    0x2ADAA3ACu, 0x10CEC0D7u, 0x265BAA0Eu, 0x1C4FC975u, 0x084A7CE3u, 0x325E1F98u,
    0x204117CFu, 0x1A5574B4u, 0x0E50C122u, 0x3444A259u, 0x2A6ED18Cu, 0x107AB2F7u,
    0x047F0761u, 0x3E6B641Au, 0x2C746C4Du, 0x16600F36u, 0x0265BAA0u, 0x3871D9DBu,
    0x3E315D0Au, 0x04253E71u, 0x10208BE7u, 0x2A34E89Cu, 0x382BE0CBu, 0x023F83B0u,
    0x163A3626u, 0x2C2E555Du, 0x32042688u, 0x081045F3u, 0x1C15F065u, 0x2601931Eu,
    0x341E9B49u, 0x0E0AF832u, 0x1A0F4DA4u, 0x201B2EDFu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SlotState : uint16_t {
    Dynamic = 0,
    Ducked = 4,
    Kinematic = 2,
    Reliable = 6,
    Trigger = 5,
    None = 10,
    Culled = 24,
    Sequenced = 7,
    Active = 16,
    Unique = 36,
    Sensor = 11,
    Pending = 22,
    Static = 48,
    Looping = 13,
    Muted = 14,
    Faded = 30,
    Occluded = 32,
    Corrected = 17,
    Evicted = 18,
    Dirty = 19,
    Authoritative = 20,
    Queued = 42,
    Ordered = 44,
    Late = 23,
    Closed = 96,
    Streaming = 50,
    Stalled = 26,
    Lost = 27,
    Idle = 112,
    Locked = 116,
    Ready = 60
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Ducked: return "Ducked";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Reliable: return "Reliable";
        case SlotState::Trigger: return "Trigger";
        case SlotState::None: return "None";
        case SlotState::Culled: return "Culled";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::Active: return "Active";
        case SlotState::Unique: return "Unique";
        case SlotState::Sensor: return "Sensor";
        case SlotState::Pending: return "Pending";
        case SlotState::Static: return "Static";
        case SlotState::Looping: return "Looping";
        case SlotState::Muted: return "Muted";
        case SlotState::Faded: return "Faded";
        case SlotState::Occluded: return "Occluded";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Dirty: return "Dirty";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Queued: return "Queued";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Late: return "Late";
        case SlotState::Closed: return "Closed";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Stalled: return "Stalled";
        case SlotState::Lost: return "Lost";
        case SlotState::Idle: return "Idle";
        case SlotState::Locked: return "Locked";
        case SlotState::Ready: return "Ready";
    }
    return "?";
}

// ContactTable: reflected CRC table for polynomial 0x0C48330F.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x051FA5EEu, 0x0A3F4BDCu, 0x0F20EE32u, 0x0CEEF1A7u, 0x09F15449u,
    0x06D1BA7Bu, 0x03CE1F95u, 0x014D8551u, 0x045220BFu, 0x0B72CE8Du, 0x0E6D6B63u,
    0x0DA374F6u, 0x08BCD118u, 0x079C3F2Au, 0x02839AC4u, 0x029B0AA2u, 0x0784AF4Cu,
    0x08A4417Eu, 0x0DBBE490u, 0x0E75FB05u, 0x0B6A5EEBu, 0x044AB0D9u, 0x01551537u,
    0x03D68FF3u, 0x06C92A1Du, 0x09E9C42Fu, 0x0CF661C1u, 0x0F387E54u, 0x0A27DBBAu,
    0x05073588u, 0x00189066u, 0x05361544u, 0x0029B0AAu, 0x0F095E98u, 0x0A16FB76u,
    0x09D8E4E3u, 0x0CC7410Du, 0x03E7AF3Fu, 0x06F80AD1u, 0x047B9015u, 0x016435FBu,
    0x0E44DBC9u, 0x0B5B7E27u, 0x089561B2u, 0x0D8AC45Cu, 0x02AA2A6Eu, 0x07B58F80u,
    0x07AD1FE6u, 0x02B2BA08u, 0x0D92543Au, 0x088DF1D4u, 0x0B43EE41u, 0x0E5C4BAFu,
    0x017CA59Du, 0x04630073u, 0x06E09AB7u, 0x03FF3F59u, 0x0CDFD16Bu, 0x09C07485u,
    0x0A0E6B10u, 0x0F11CEFEu, 0x003120CCu, 0x052E8522u, 0x0A6C2A88u, 0x0F738F66u,
    0x00536154u, 0x054CC4BAu, 0x0682DB2Fu, 0x039D7EC1u, 0x0CBD90F3u, 0x09A2351Du,
    0x0B21AFD9u, 0x0E3E0A37u, 0x011EE405u, 0x040141EBu, 0x07CF5E7Eu, 0x02D0FB90u,
    0x0DF015A2u, 0x08EFB04Cu, 0x08F7202Au, 0x0DE885C4u, 0x02C86BF6u, 0x07D7CE18u,
    0x0419D18Du, 0x01067463u, 0x0E269A51u, 0x0B393FBFu, 0x09BAA57Bu, 0x0CA50095u,
    0x0385EEA7u, 0x069A4B49u, 0x055454DCu, 0x004BF132u, 0x0F6B1F00u, 0x0A74BAEEu,
    0x0F5A3FCCu, 0x0A459A22u, 0x05657410u, 0x007AD1FEu, 0x03B4CE6Bu, 0x06AB6B85u,
    0x098B85B7u, 0x0C942059u, 0x0E17BA9Du, 0x0B081F73u, 0x0428F141u, 0x013754AFu,
    0x02F94B3Au, 0x07E6EED4u, 0x08C600E6u, 0x0DD9A508u, 0x0DC1356Eu, 0x08DE9080u,
    0x07FE7EB2u, 0x02E1DB5Cu, 0x012FC4C9u, 0x04306127u, 0x0B108F15u, 0x0E0F2AFBu,
    0x0C8CB03Fu, 0x099315D1u, 0x06B3FBE3u, 0x03AC5E0Du, 0x00624198u, 0x057DE476u,
    0x0A5D0A44u, 0x0F42AFAAu, 0x0C48330Fu, 0x095796E1u, 0x067778D3u, 0x0368DD3Du,
    0x00A6C2A8u, 0x05B96746u, 0x0A998974u, 0x0F862C9Au, 0x0D05B65Eu, 0x081A13B0u,
    0x073AFD82u, 0x0225586Cu, 0x01EB47F9u, 0x04F4E217u, 0x0BD40C25u, 0x0ECBA9CBu,
    0x0ED339ADu, 0x0BCC9C43u, 0x04EC7271u, 0x01F3D79Fu, 0x023DC80Au, 0x07226DE4u,
    0x080283D6u, 0x0D1D2638u, 0x0F9EBCFCu, 0x0A811912u, 0x05A1F720u, 0x00BE52CEu,
    0x03704D5Bu, 0x066FE8B5u, 0x094F0687u, 0x0C50A369u, 0x097E264Bu, 0x0C6183A5u,
    0x03416D97u, 0x065EC879u, 0x0590D7ECu, 0x008F7202u, 0x0FAF9C30u, 0x0AB039DEu,
    0x0833A31Au, 0x0D2C06F4u, 0x020CE8C6u, 0x07134D28u, 0x04DD52BDu, 0x01C2F753u,
    0x0EE21961u, 0x0BFDBC8Fu, 0x0BE52CE9u, 0x0EFA8907u, 0x01DA6735u, 0x04C5C2DBu,
    0x070BDD4Eu, 0x021478A0u, 0x0D349692u, 0x082B337Cu, 0x0AA8A9B8u, 0x0FB70C56u,
    0x0097E264u, 0x0588478Au, 0x0646581Fu, 0x0359FDF1u, 0x0C7913C3u, 0x0966B62Du,
    0x06241987u, 0x033BBC69u, 0x0C1B525Bu, 0x0904F7B5u, 0x0ACAE820u, 0x0FD54DCEu,
    0x00F5A3FCu, 0x05EA0612u, 0x07699CD6u, 0x02763938u, 0x0D56D70Au, 0x084972E4u,
    0x0B876D71u, 0x0E98C89Fu, 0x01B826ADu, 0x04A78343u, 0x04BF1325u, 0x01A0B6CBu,
    0x0E8058F9u, 0x0B9FFD17u, 0x0851E282u, 0x0D4E476Cu, 0x026EA95Eu, 0x07710CB0u,
    0x05F29674u, 0x00ED339Au, 0x0FCDDDA8u, 0x0AD27846u, 0x091C67D3u, 0x0C03C23Du,
    0x03232C0Fu, 0x063C89E1u, 0x03120CC3u, 0x060DA92Du, 0x092D471Fu, 0x0C32E2F1u,
    0x0FFCFD64u, 0x0AE3588Au, 0x05C3B6B8u, 0x00DC1356u, 0x025F8992u, 0x07402C7Cu,
    0x0860C24Eu, 0x0D7F67A0u, 0x0EB17835u, 0x0BAEDDDBu, 0x048E33E9u, 0x01919607u,
    0x01890661u, 0x0496A38Fu, 0x0BB64DBDu, 0x0EA9E853u, 0x0D67F7C6u, 0x08785228u,
    0x0758BC1Au, 0x024719F4u, 0x00C48330u, 0x05DB26DEu, 0x0AFBC8ECu, 0x0FE46D02u,
    0x0C2A7297u, 0x0935D779u, 0x0615394Bu, 0x030A9CA5u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class PixelWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class ProbeReaderPacked {
public:
    ProbeReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct InputStateStable {
    uint8_t state{};
    float posX{};
    float yaw{};
    uint32_t team{};
    uint64_t armor{};
    int32_t stance{};
    float posZ{};
};
inline void write(PixelWriter& w, const InputStateStable& s) {
    w.writeVarint(0x6B51);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
}
inline bool read(ProbeReaderPacked& r, InputStateStable& s) {
    if (r.readVarint() != 0x6B51u) return false;
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.team = static_cast<uint32_t>(r.readBits(16));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// RegionTable: reflected CRC table for polynomial 0xD7B68FDD.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x8DCC689Au, 0xB4F5CE8Fu, 0x3939A615u, 0xC68682A5u, 0x4B4AEA3Fu,
    0x72734C2Au, 0xFFBF24B0u, 0x22601AF1u, 0xAFAC726Bu, 0x9695D47Eu, 0x1B59BCE4u,
    0xE4E69854u, 0x692AF0CEu, 0x501356DBu, 0xDDDF3E41u, 0x44C035E2u, 0xC90C5D78u,
    0xF035FB6Du, 0x7DF993F7u, 0x8246B747u, 0x0F8ADFDDu, 0x36B379C8u, 0xBB7F1152u,
    0x66A02F13u, 0xEB6C4789u, 0xD255E19Cu, 0x5F998906u, 0xA026ADB6u, 0x2DEAC52Cu,
    0x14D36339u, 0x991F0BA3u, 0x89806BC4u, 0x044C035Eu, 0x3D75A54Bu, 0xB0B9CDD1u,
    0x4F06E961u, 0xC2CA81FBu, 0xFBF327EEu, 0x763F4F74u, 0xABE07135u, 0x262C19AFu,
    0x1F15BFBAu, 0x92D9D720u, 0x6D66F390u, 0xE0AA9B0Au, 0xD9933D1Fu, 0x545F5585u,
    0xCD405E26u, 0x408C36BCu, 0x79B590A9u, 0xF479F833u, 0x0BC6DC83u, 0x860AB419u,
    0xBF33120Cu, 0x32FF7A96u, 0xEF2044D7u, 0x62EC2C4Du, 0x5BD58A58u, 0xD619E2C2u,
    0x29A6C672u, 0xA46AAEE8u, 0x9D5308FDu, 0x109F6067u, 0xBC6DC833u, 0x31A1A0A9u,
    0x089806BCu, 0x85546E26u, 0x7AEB4A96u, 0xF727220Cu, 0xCE1E8419u, 0x43D2EC83u,
    0x9E0DD2C2u, 0x13C1BA58u, 0x2AF81C4Du, 0xA73474D7u, 0x588B5067u, 0xD54738FDu,
    0xEC7E9EE8u, 0x61B2F672u, 0xF8ADFDD1u, 0x7561954Bu, 0x4C58335Eu, 0xC1945BC4u,
    0x3E2B7F74u, 0xB3E717EEu, 0x8ADEB1FBu, 0x0712D961u, 0xDACDE720u, 0x57018FBAu,
    0x6E3829AFu, 0xE3F44135u, 0x1C4B6585u, 0x91870D1Fu, 0xA8BEAB0Au, 0x2572C390u,
    0x35EDA3F7u, 0xB821CB6Du, 0x81186D78u, 0x0CD405E2u, 0xF36B2152u, 0x7EA749C8u,
    0x479EEFDDu, 0xCA528747u, 0x178DB906u, 0x9A41D19Cu, 0xA3787789u, 0x2EB41F13u,
    0xD10B3BA3u, 0x5CC75339u, 0x65FEF52Cu, 0xE8329DB6u, 0x712D9615u, 0xFCE1FE8Fu,
    0xC5D8589Au, 0x48143000u, 0xB7AB14B0u, 0x3A677C2Au, 0x035EDA3Fu, 0x8E92B2A5u,
    0x534D8CE4u, 0xDE81E47Eu, 0xE7B8426Bu, 0x6A742AF1u, 0x95CB0E41u, 0x180766DBu,
    0x213EC0CEu, 0xACF2A854u, 0xD7B68FDDu, 0x5A7AE747u, 0x63434152u, 0xEE8F29C8u,
    0x11300D78u, 0x9CFC65E2u, 0xA5C5C3F7u, 0x2809AB6Du, 0xF5D6952Cu, 0x781AFDB6u,
    0x41235BA3u, 0xCCEF3339u, 0x33501789u, 0xBE9C7F13u, 0x87A5D906u, 0x0A69B19Cu,
    0x9376BA3Fu, 0x1EBAD2A5u, 0x278374B0u, 0xAA4F1C2Au, 0x55F0389Au, 0xD83C5000u,
    0xE105F615u, 0x6CC99E8Fu, 0xB116A0CEu, 0x3CDAC854u, 0x05E36E41u, 0x882F06DBu,
    0x7790226Bu, 0xFA5C4AF1u, 0xC365ECE4u, 0x4EA9847Eu, 0x5E36E419u, 0xD3FA8C83u,
    0xEAC32A96u, 0x670F420Cu, 0x98B066BCu, 0x157C0E26u, 0x2C45A833u, 0xA189C0A9u,
    0x7C56FEE8u, 0xF19A9672u, 0xC8A33067u, 0x456F58FDu, 0xBAD07C4Du, 0x371C14D7u,
    0x0E25B2C2u, 0x83E9DA58u, 0x1AF6D1FBu, 0x973AB961u, 0xAE031F74u, 0x23CF77EEu,
    0xDC70535Eu, 0x51BC3BC4u, 0x68859DD1u, 0xE549F54Bu, 0x3896CB0Au, 0xB55AA390u,
    0x8C630585u, 0x01AF6D1Fu, 0xFE1049AFu, 0x73DC2135u, 0x4AE58720u, 0xC729EFBAu,
    0x6BDB47EEu, 0xE6172F74u, 0xDF2E8961u, 0x52E2E1FBu, 0xAD5DC54Bu, 0x2091ADD1u,
    0x19A80BC4u, 0x9464635Eu, 0x49BB5D1Fu, 0xC4773585u, 0xFD4E9390u, 0x7082FB0Au,
    0x8F3DDFBAu, 0x02F1B720u, 0x3BC81135u, 0xB60479AFu, 0x2F1B720Cu, 0xA2D71A96u,
    0x9BEEBC83u, 0x1622D419u, 0xE99DF0A9u, 0x64519833u, 0x5D683E26u, 0xD0A456BCu,
    0x0D7B68FDu, 0x80B70067u, 0xB98EA672u, 0x3442CEE8u, 0xCBFDEA58u, 0x463182C2u,
    0x7F0824D7u, 0xF2C44C4Du, 0xE25B2C2Au, 0x6F9744B0u, 0x56AEE2A5u, 0xDB628A3Fu,
    0x24DDAE8Fu, 0xA911C615u, 0x90286000u, 0x1DE4089Au, 0xC03B36DBu, 0x4DF75E41u,
    0x74CEF854u, 0xF90290CEu, 0x06BDB47Eu, 0x8B71DCE4u, 0xB2487AF1u, 0x3F84126Bu,
    0xA69B19C8u, 0x2B577152u, 0x126ED747u, 0x9FA2BFDDu, 0x601D9B6Du, 0xEDD1F3F7u,
    0xD4E855E2u, 0x59243D78u, 0x84FB0339u, 0x09376BA3u, 0x300ECDB6u, 0xBDC2A52Cu,
    0x427D819Cu, 0xCFB1E906u, 0xF6884F13u, 0x7B442789u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
