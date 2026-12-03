// src/core/memory/input_queue_02ef.cpp
// ath engine 41.30-beta -- core/memory
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <mutex>
#include <thread>
#include <functional>
#include <atomic>
#include "ath/audio/epoch_store_02d3.h"

namespace ath::core {

static constexpr const char* kBuild_02ef = "41.30-beta";

// HandleSinkLite: ring of formatted log records; oldest overwritten when full.
class HandleSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x7380B097u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4BFB8A83u; k = (k << 13) | (k >> 19); k *= 0xF243E5F3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9CE7EA60u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4BFB8A83u; t = (t << 13) | (t >> 19); t *= 0xF243E5F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTable: reflected CRC table for polynomial 0x5DA94591.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x239BA392u, 0x47374724u, 0x64ACE4B6u, 0x353C056Bu, 0x16A7A6F9u,
    0x720B424Fu, 0x5190E1DDu, 0x6A780AD6u, 0x49E3A944u, 0x2D4F4DF2u, 0x0ED4EE60u,
    0x5F440FBDu, 0x7CDFAC2Fu, 0x18734899u, 0x3BE8EB0Bu, 0x6FA29E8Fu, 0x4C393D1Du,
    0x2895D9ABu, 0x0B0E7A39u, 0x5A9E9BE4u, 0x79053876u, 0x1DA9DCC0u, 0x3E327F52u,
    0x05DA9459u, 0x264137CBu, 0x42EDD37Du, 0x617670EFu, 0x30E69132u, 0x137D32A0u,
    0x77D1D616u, 0x544A7584u, 0x6417B63Du, 0x478C15AFu, 0x2320F119u, 0x00BB528Bu,
    0x512BB356u, 0x72B010C4u, 0x161CF472u, 0x358757E0u, 0x0E6FBCEBu, 0x2DF41F79u,
    0x4958FBCFu, 0x6AC3585Du, 0x3B53B980u, 0x18C81A12u, 0x7C64FEA4u, 0x5FFF5D36u,
    0x0BB528B2u, 0x282E8B20u, 0x4C826F96u, 0x6F19CC04u, 0x3E892DD9u, 0x1D128E4Bu,
    0x79BE6AFDu, 0x5A25C96Fu, 0x61CD2264u, 0x425681F6u, 0x26FA6540u, 0x0561C6D2u,
    0x54F1270Fu, 0x776A849Du, 0x13C6602Bu, 0x305DC3B9u, 0x737DE759u, 0x50E644CBu,
    0x344AA07Du, 0x17D103EFu, 0x4641E232u, 0x65DA41A0u, 0x0176A516u, 0x22ED0684u,
    0x1905ED8Fu, 0x3A9E4E1Du, 0x5E32AAABu, 0x7DA90939u, 0x2C39E8E4u, 0x0FA24B76u,
    0x6B0EAFC0u, 0x48950C52u, 0x1CDF79D6u, 0x3F44DA44u, 0x5BE83EF2u, 0x78739D60u,
    0x29E37CBDu, 0x0A78DF2Fu, 0x6ED43B99u, 0x4D4F980Bu, 0x76A77300u, 0x553CD092u,
    0x31903424u, 0x120B97B6u, 0x439B766Bu, 0x6000D5F9u, 0x04AC314Fu, 0x273792DDu,
    0x176A5164u, 0x34F1F2F6u, 0x505D1640u, 0x73C6B5D2u, 0x2256540Fu, 0x01CDF79Du,
    0x6561132Bu, 0x46FAB0B9u, 0x7D125BB2u, 0x5E89F820u, 0x3A251C96u, 0x19BEBF04u,
    0x482E5ED9u, 0x6BB5FD4Bu, 0x0F1919FDu, 0x2C82BA6Fu, 0x78C8CFEBu, 0x5B536C79u,
    0x3FFF88CFu, 0x1C642B5Du, 0x4DF4CA80u, 0x6E6F6912u, 0x0AC38DA4u, 0x29582E36u,
    0x12B0C53Du, 0x312B66AFu, 0x55878219u, 0x761C218Bu, 0x278CC056u, 0x041763C4u,
    0x60BB8772u, 0x432024E0u, 0x5DA94591u, 0x7E32E603u, 0x1A9E02B5u, 0x3905A127u,
    0x689540FAu, 0x4B0EE368u, 0x2FA207DEu, 0x0C39A44Cu, 0x37D14F47u, 0x144AECD5u,
    0x70E60863u, 0x537DABF1u, 0x02ED4A2Cu, 0x2176E9BEu, 0x45DA0D08u, 0x6641AE9Au,
    0x320BDB1Eu, 0x1190788Cu, 0x753C9C3Au, 0x56A73FA8u, 0x0737DE75u, 0x24AC7DE7u,
    0x40009951u, 0x639B3AC3u, 0x5873D1C8u, 0x7BE8725Au, 0x1F4496ECu, 0x3CDF357Eu,
    0x6D4FD4A3u, 0x4ED47731u, 0x2A789387u, 0x09E33015u, 0x39BEF3ACu, 0x1A25503Eu,
    0x7E89B488u, 0x5D12171Au, 0x0C82F6C7u, 0x2F195555u, 0x4BB5B1E3u, 0x682E1271u,
    0x53C6F97Au, 0x705D5AE8u, 0x14F1BE5Eu, 0x376A1DCCu, 0x66FAFC11u, 0x45615F83u,
    0x21CDBB35u, 0x025618A7u, 0x561C6D23u, 0x7587CEB1u, 0x112B2A07u, 0x32B08995u,
    0x63206848u, 0x40BBCBDAu, 0x24172F6Cu, 0x078C8CFEu, 0x3C6467F5u, 0x1FFFC467u,
    0x7B5320D1u, 0x58C88343u, 0x0958629Eu, 0x2AC3C10Cu, 0x4E6F25BAu, 0x6DF48628u,
    0x2ED4A2C8u, 0x0D4F015Au, 0x69E3E5ECu, 0x4A78467Eu, 0x1BE8A7A3u, 0x38730431u,
    0x5CDFE087u, 0x7F444315u, 0x44ACA81Eu, 0x67370B8Cu, 0x039BEF3Au, 0x20004CA8u,
    0x7190AD75u, 0x520B0EE7u, 0x36A7EA51u, 0x153C49C3u, 0x41763C47u, 0x62ED9FD5u,
    0x06417B63u, 0x25DAD8F1u, 0x744A392Cu, 0x57D19ABEu, 0x337D7E08u, 0x10E6DD9Au,
    0x2B0E3691u, 0x08959503u, 0x6C3971B5u, 0x4FA2D227u, 0x1E3233FAu, 0x3DA99068u,
    0x590574DEu, 0x7A9ED74Cu, 0x4AC314F5u, 0x6958B767u, 0x0DF453D1u, 0x2E6FF043u,
    0x7FFF119Eu, 0x5C64B20Cu, 0x38C856BAu, 0x1B53F528u, 0x20BB1E23u, 0x0320BDB1u,
    0x678C5907u, 0x4417FA95u, 0x15871B48u, 0x361CB8DAu, 0x52B05C6Cu, 0x712BFFFEu,
    0x25618A7Au, 0x06FA29E8u, 0x6256CD5Eu, 0x41CD6ECCu, 0x105D8F11u, 0x33C62C83u,
    0x576AC835u, 0x74F16BA7u, 0x4F1980ACu, 0x6C82233Eu, 0x082EC788u, 0x2BB5641Au,
    0x7A2585C7u, 0x59BE2655u, 0x3D12C2E3u, 0x1E896171u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class CellStateEx : uint16_t {
    Resolved = 0,
    Locked = 2,
    Shared = 4,
    Kinematic = 3,
    Sleeping = 16,
    Late = 10,
    Culled = 6,
    Draining = 28,
    Awake = 32,
    Unreliable = 36,
    Closed = 40,
    Faded = 44,
    Acked = 12,
    Static = 52,
    Corrected = 56,
    Duplicate = 15,
    Looping = 33,
    Sensor = 34,
    Predicted = 18,
    Lost = 76,
    Pending = 20,
    Trigger = 42,
    Visible = 22
};
inline const char* toString(CellStateEx v) {
    switch (v) {
        case CellStateEx::Resolved: return "Resolved";
        case CellStateEx::Locked: return "Locked";
        case CellStateEx::Shared: return "Shared";
        case CellStateEx::Kinematic: return "Kinematic";
        case CellStateEx::Sleeping: return "Sleeping";
        case CellStateEx::Late: return "Late";
        case CellStateEx::Culled: return "Culled";
        case CellStateEx::Draining: return "Draining";
        case CellStateEx::Awake: return "Awake";
        case CellStateEx::Unreliable: return "Unreliable";
        case CellStateEx::Closed: return "Closed";
        case CellStateEx::Faded: return "Faded";
        case CellStateEx::Acked: return "Acked";
        case CellStateEx::Static: return "Static";
        case CellStateEx::Corrected: return "Corrected";
        case CellStateEx::Duplicate: return "Duplicate";
        case CellStateEx::Looping: return "Looping";
        case CellStateEx::Sensor: return "Sensor";
        case CellStateEx::Predicted: return "Predicted";
        case CellStateEx::Lost: return "Lost";
        case CellStateEx::Pending: return "Pending";
        case CellStateEx::Trigger: return "Trigger";
        case CellStateEx::Visible: return "Visible";
    }
    return "?";
}

// SocketTable: reflected CRC table for polynomial 0xF1DBD25F.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x7AC931C2u, 0xF5926384u, 0x8F5B5246u, 0x089363B7u, 0x725A5275u,
    0xFD010033u, 0x87C831F1u, 0x1126C76Eu, 0x6BEFF6ACu, 0xE4B4A4EAu, 0x9E7D9528u,
    0x19B5A4D9u, 0x637C951Bu, 0xEC27C75Du, 0x96EEF69Fu, 0x224D8EDCu, 0x5884BF1Eu,
    0xD7DFED58u, 0xAD16DC9Au, 0x2ADEED6Bu, 0x5017DCA9u, 0xDF4C8EEFu, 0xA585BF2Du,
    0x336B49B2u, 0x49A27870u, 0xC6F92A36u, 0xBC301BF4u, 0x3BF82A05u, 0x41311BC7u,
    0xCE6A4981u, 0xB4A37843u, 0x449B1DB8u, 0x3E522C7Au, 0xB1097E3Cu, 0xCBC04FFEu,
    0x4C087E0Fu, 0x36C14FCDu, 0xB99A1D8Bu, 0xC3532C49u, 0x55BDDAD6u, 0x2F74EB14u,
    0xA02FB952u, 0xDAE68890u, 0x5D2EB961u, 0x27E788A3u, 0xA8BCDAE5u, 0xD275EB27u,
    0x66D69364u, 0x1C1FA2A6u, 0x9344F0E0u, 0xE98DC122u, 0x6E45F0D3u, 0x148CC111u,
    0x9BD79357u, 0xE11EA295u, 0x77F0540Au, 0x0D3965C8u, 0x8262378Eu, 0xF8AB064Cu,
    0x7F6337BDu, 0x05AA067Fu, 0x8AF15439u, 0xF03865FBu, 0x89363B70u, 0xF3FF0AB2u,
    0x7CA458F4u, 0x066D6936u, 0x81A558C7u, 0xFB6C6905u, 0x74373B43u, 0x0EFE0A81u,
    0x9810FC1Eu, 0xE2D9CDDCu, 0x6D829F9Au, 0x174BAE58u, 0x90839FA9u, 0xEA4AAE6Bu,
    0x6511FC2Du, 0x1FD8CDEFu, 0xAB7BB5ACu, 0xD1B2846Eu, 0x5EE9D628u, 0x2420E7EAu,
    0xA3E8D61Bu, 0xD921E7D9u, 0x567AB59Fu, 0x2CB3845Du, 0xBA5D72C2u, 0xC0944300u,
    0x4FCF1146u, 0x35062084u, 0xB2CE1175u, 0xC80720B7u, 0x475C72F1u, 0x3D954333u,
    0xCDAD26C8u, 0xB764170Au, 0x383F454Cu, 0x42F6748Eu, 0xC53E457Fu, 0xBFF774BDu,
    0x30AC26FBu, 0x4A651739u, 0xDC8BE1A6u, 0xA642D064u, 0x29198222u, 0x53D0B3E0u,
    0xD4188211u, 0xAED1B3D3u, 0x218AE195u, 0x5B43D057u, 0xEFE0A814u, 0x952999D6u,
    0x1A72CB90u, 0x60BBFA52u, 0xE773CBA3u, 0x9DBAFA61u, 0x12E1A827u, 0x682899E5u,
    0xFEC66F7Au, 0x840F5EB8u, 0x0B540CFEu, 0x719D3D3Cu, 0xF6550CCDu, 0x8C9C3D0Fu,
    0x03C76F49u, 0x790E5E8Bu, 0xF1DBD25Fu, 0x8B12E39Du, 0x0449B1DBu, 0x7E808019u,
    0xF948B1E8u, 0x8381802Au, 0x0CDAD26Cu, 0x7613E3AEu, 0xE0FD1531u, 0x9A3424F3u,
    0x156F76B5u, 0x6FA64777u, 0xE86E7686u, 0x92A74744u, 0x1DFC1502u, 0x673524C0u,
    0xD3965C83u, 0xA95F6D41u, 0x26043F07u, 0x5CCD0EC5u, 0xDB053F34u, 0xA1CC0EF6u,
    0x2E975CB0u, 0x545E6D72u, 0xC2B09BEDu, 0xB879AA2Fu, 0x3722F869u, 0x4DEBC9ABu,
    0xCA23F85Au, 0xB0EAC998u, 0x3FB19BDEu, 0x4578AA1Cu, 0xB540CFE7u, 0xCF89FE25u,
    0x40D2AC63u, 0x3A1B9DA1u, 0xBDD3AC50u, 0xC71A9D92u, 0x4841CFD4u, 0x3288FE16u,
    0xA4660889u, 0xDEAF394Bu, 0x51F46B0Du, 0x2B3D5ACFu, 0xACF56B3Eu, 0xD63C5AFCu,
    0x596708BAu, 0x23AE3978u, 0x970D413Bu, 0xEDC470F9u, 0x629F22BFu, 0x1856137Du,
    0x9F9E228Cu, 0xE557134Eu, 0x6A0C4108u, 0x10C570CAu, 0x862B8655u, 0xFCE2B797u,
    0x73B9E5D1u, 0x0970D413u, 0x8EB8E5E2u, 0xF471D420u, 0x7B2A8666u, 0x01E3B7A4u,
    0x78EDE92Fu, 0x0224D8EDu, 0x8D7F8AABu, 0xF7B6BB69u, 0x707E8A98u, 0x0AB7BB5Au,
    0x85ECE91Cu, 0xFF25D8DEu, 0x69CB2E41u, 0x13021F83u, 0x9C594DC5u, 0xE6907C07u,
    0x61584DF6u, 0x1B917C34u, 0x94CA2E72u, 0xEE031FB0u, 0x5AA067F3u, 0x20695631u,
    0xAF320477u, 0xD5FB35B5u, 0x52330444u, 0x28FA3586u, 0xA7A167C0u, 0xDD685602u,
    0x4B86A09Du, 0x314F915Fu, 0xBE14C319u, 0xC4DDF2DBu, 0x4315C32Au, 0x39DCF2E8u,
    0xB687A0AEu, 0xCC4E916Cu, 0x3C76F497u, 0x46BFC555u, 0xC9E49713u, 0xB32DA6D1u,
    0x34E59720u, 0x4E2CA6E2u, 0xC177F4A4u, 0xBBBEC566u, 0x2D5033F9u, 0x5799023Bu,
    0xD8C2507Du, 0xA20B61BFu, 0x25C3504Eu, 0x5F0A618Cu, 0xD05133CAu, 0xAA980208u,
    0x1E3B7A4Bu, 0x64F24B89u, 0xEBA919CFu, 0x9160280Du, 0x16A819FCu, 0x6C61283Eu,
    0xE33A7A78u, 0x99F34BBAu, 0x0F1DBD25u, 0x75D48CE7u, 0xFA8FDEA1u, 0x8046EF63u,
    0x078EDE92u, 0x7D47EF50u, 0xF21CBD16u, 0x88D58CD4u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
