// src/net/schema/socket_window_049d.inl
// ath engine 41.30-beta -- net/schema
#include <utility>
#include <memory>
#include <vector>
#include <atomic>
#include <string>
#include "ath/render/bone_filter_03c2.h"

namespace ath::net {

static constexpr const char* kBuild_049d = "41.30-beta";

// ChannelVecDense: 3-component vector helpers.
struct ChannelVecDense { float x, y, z; };
inline ChannelVecDense operator+(ChannelVecDense a, ChannelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecDense operator-(ChannelVecDense a, ChannelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecDense operator*(ChannelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecDense a, ChannelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecDense cross(ChannelVecDense a, ChannelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecDense a) { return std::sqrt(dot(a, a)); }
inline ChannelVecDense normalize(ChannelVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecDense{0, 0, 0}; }
inline ChannelVecDense lerp(ChannelVecDense a, ChannelVecDense b, float t) { return a + (b - a) * t; }

class ProbeWriter {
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
class PixelReaderSparse {
public:
    PixelReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeState {
    float pitch{};
    float yaw{};
    uint64_t seq{};
    uint16_t tick{};
    float posX{};
    int32_t anim{};
};
inline void write(ProbeWriter& w, const ProbeState& s) {
    w.writeVarint(0x0076);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(PixelReaderSparse& r, ProbeState& s) {
    if (r.readVarint() != 0x0076u) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.anim = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// EntryTableOrdered: reflected CRC table for polynomial 0x1F7B0D95.
static const uint32_t kEntryTableOrdered[256] = {
    0x00000000u, 0x04896096u, 0x0912C12Cu, 0x0D9BA1BAu, 0x12258258u, 0x16ACE2CEu,
    0x1B374374u, 0x1FBE23E2u, 0x1ABD1F9Bu, 0x1E347F0Du, 0x13AFDEB7u, 0x1726BE21u,
    0x08989DC3u, 0x0C11FD55u, 0x018A5CEFu, 0x05033C79u, 0x0B8C241Du, 0x0F05448Bu,
    0x029EE531u, 0x061785A7u, 0x19A9A645u, 0x1D20C6D3u, 0x10BB6769u, 0x143207FFu,
    0x11313B86u, 0x15B85B10u, 0x1823FAAAu, 0x1CAA9A3Cu, 0x0314B9DEu, 0x079DD948u,
    0x0A0678F2u, 0x0E8F1864u, 0x1718483Au, 0x139128ACu, 0x1E0A8916u, 0x1A83E980u,
    0x053DCA62u, 0x01B4AAF4u, 0x0C2F0B4Eu, 0x08A66BD8u, 0x0DA557A1u, 0x092C3737u,
    0x04B7968Du, 0x003EF61Bu, 0x1F80D5F9u, 0x1B09B56Fu, 0x169214D5u, 0x121B7443u,
    0x1C946C27u, 0x181D0CB1u, 0x1586AD0Bu, 0x110FCD9Du, 0x0EB1EE7Fu, 0x0A388EE9u,
    0x07A32F53u, 0x032A4FC5u, 0x062973BCu, 0x02A0132Au, 0x0F3BB290u, 0x0BB2D206u,
    0x140CF1E4u, 0x10859172u, 0x1D1E30C8u, 0x1997505Eu, 0x10C68B5Fu, 0x144FEBC9u,
    0x19D44A73u, 0x1D5D2AE5u, 0x02E30907u, 0x066A6991u, 0x0BF1C82Bu, 0x0F78A8BDu,
    0x0A7B94C4u, 0x0EF2F452u, 0x036955E8u, 0x07E0357Eu, 0x185E169Cu, 0x1CD7760Au,
    0x114CD7B0u, 0x15C5B726u, 0x1B4AAF42u, 0x1FC3CFD4u, 0x12586E6Eu, 0x16D10EF8u,
    0x096F2D1Au, 0x0DE64D8Cu, 0x007DEC36u, 0x04F48CA0u, 0x01F7B0D9u, 0x057ED04Fu,
    0x08E571F5u, 0x0C6C1163u, 0x13D23281u, 0x175B5217u, 0x1AC0F3ADu, 0x1E49933Bu,
    0x07DEC365u, 0x0357A3F3u, 0x0ECC0249u, 0x0A4562DFu, 0x15FB413Du, 0x117221ABu,
    0x1CE98011u, 0x1860E087u, 0x1D63DCFEu, 0x19EABC68u, 0x14711DD2u, 0x10F87D44u,
    0x0F465EA6u, 0x0BCF3E30u, 0x06549F8Au, 0x02DDFF1Cu, 0x0C52E778u, 0x08DB87EEu,
    0x05402654u, 0x01C946C2u, 0x1E776520u, 0x1AFE05B6u, 0x1765A40Cu, 0x13ECC49Au,
    0x16EFF8E3u, 0x12669875u, 0x1FFD39CFu, 0x1B745959u, 0x04CA7ABBu, 0x00431A2Du,
    0x0DD8BB97u, 0x0951DB01u, 0x1F7B0D95u, 0x1BF26D03u, 0x1669CCB9u, 0x12E0AC2Fu,
    0x0D5E8FCDu, 0x09D7EF5Bu, 0x044C4EE1u, 0x00C52E77u, 0x05C6120Eu, 0x014F7298u,
    0x0CD4D322u, 0x085DB3B4u, 0x17E39056u, 0x136AF0C0u, 0x1EF1517Au, 0x1A7831ECu,
    0x14F72988u, 0x107E491Eu, 0x1DE5E8A4u, 0x196C8832u, 0x06D2ABD0u, 0x025BCB46u,
    0x0FC06AFCu, 0x0B490A6Au, 0x0E4A3613u, 0x0AC35685u, 0x0758F73Fu, 0x03D197A9u,
    0x1C6FB44Bu, 0x18E6D4DDu, 0x157D7567u, 0x11F415F1u, 0x086345AFu, 0x0CEA2539u,
    0x01718483u, 0x05F8E415u, 0x1A46C7F7u, 0x1ECFA761u, 0x135406DBu, 0x17DD664Du,
    0x12DE5A34u, 0x16573AA2u, 0x1BCC9B18u, 0x1F45FB8Eu, 0x00FBD86Cu, 0x0472B8FAu,
    0x09E91940u, 0x0D6079D6u, 0x03EF61B2u, 0x07660124u, 0x0AFDA09Eu, 0x0E74C008u,
    0x11CAE3EAu, 0x1543837Cu, 0x18D822C6u, 0x1C514250u, 0x19527E29u, 0x1DDB1EBFu,
    0x1040BF05u, 0x14C9DF93u, 0x0B77FC71u, 0x0FFE9CE7u, 0x02653D5Du, 0x06EC5DCBu,
    0x0FBD86CAu, 0x0B34E65Cu, 0x06AF47E6u, 0x02262770u, 0x1D980492u, 0x19116404u,
    0x148AC5BEu, 0x1003A528u, 0x15009951u, 0x1189F9C7u, 0x1C12587Du, 0x189B38EBu,
    0x07251B09u, 0x03AC7B9Fu, 0x0E37DA25u, 0x0ABEBAB3u, 0x0431A2D7u, 0x00B8C241u,
    0x0D2363FBu, 0x09AA036Du, 0x1614208Fu, 0x129D4019u, 0x1F06E1A3u, 0x1B8F8135u,
    0x1E8CBD4Cu, 0x1A05DDDAu, 0x179E7C60u, 0x13171CF6u, 0x0CA93F14u, 0x08205F82u,
    0x05BBFE38u, 0x01329EAEu, 0x18A5CEF0u, 0x1C2CAE66u, 0x11B70FDCu, 0x153E6F4Au,
    0x0A804CA8u, 0x0E092C3Eu, 0x03928D84u, 0x071BED12u, 0x0218D16Bu, 0x0691B1FDu,
    0x0B0A1047u, 0x0F8370D1u, 0x103D5333u, 0x14B433A5u, 0x192F921Fu, 0x1DA6F289u,
    0x1329EAEDu, 0x17A08A7Bu, 0x1A3B2BC1u, 0x1EB24B57u, 0x010C68B5u, 0x05850823u,
    0x081EA999u, 0x0C97C90Fu, 0x0994F576u, 0x0D1D95E0u, 0x0086345Au, 0x040F54CCu,
    0x1BB1772Eu, 0x1F3817B8u, 0x12A3B602u, 0x162AD694u,
};
inline uint32_t crcEntryTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EpochStateLocal : uint16_t {
    Static = 0,
    Staged = 4,
    Locked = 8,
    Muted = 12,
    Awake = 16,
    Looping = 5,
    Predicted = 24,
    Pending = 7,
    Retired = 9,
    Trigger = 18,
    Duplicate = 20,
    Active = 22,
    Sensor = 25,
    Streaming = 26,
    Unreliable = 14,
    Dynamic = 15,
    Lost = 17,
    Resident = 34,
    Late = 72,
    Visible = 19,
    Acked = 21,
    Resolved = 23,
    Ordered = 44,
    Evicted = 46
};
inline const char* toString(EpochStateLocal v) {
    switch (v) {
        case EpochStateLocal::Static: return "Static";
        case EpochStateLocal::Staged: return "Staged";
        case EpochStateLocal::Locked: return "Locked";
        case EpochStateLocal::Muted: return "Muted";
        case EpochStateLocal::Awake: return "Awake";
        case EpochStateLocal::Looping: return "Looping";
        case EpochStateLocal::Predicted: return "Predicted";
        case EpochStateLocal::Pending: return "Pending";
        case EpochStateLocal::Retired: return "Retired";
        case EpochStateLocal::Trigger: return "Trigger";
        case EpochStateLocal::Duplicate: return "Duplicate";
        case EpochStateLocal::Active: return "Active";
        case EpochStateLocal::Sensor: return "Sensor";
        case EpochStateLocal::Streaming: return "Streaming";
        case EpochStateLocal::Unreliable: return "Unreliable";
        case EpochStateLocal::Dynamic: return "Dynamic";
        case EpochStateLocal::Lost: return "Lost";
        case EpochStateLocal::Resident: return "Resident";
        case EpochStateLocal::Late: return "Late";
        case EpochStateLocal::Visible: return "Visible";
        case EpochStateLocal::Acked: return "Acked";
        case EpochStateLocal::Resolved: return "Resolved";
        case EpochStateLocal::Ordered: return "Ordered";
        case EpochStateLocal::Evicted: return "Evicted";
    }
    return "?";
}

// TileTableLinear: reflected CRC table for polynomial 0xCE337C6F.
static const uint32_t kTileTableLinear[256] = {
    0x00000000u, 0xFF1B087Du, 0x6250E825u, 0x9D4BE058u, 0xC4A1D04Au, 0x3BBAD837u,
    0xA6F1386Fu, 0x59EA3012u, 0x1525584Bu, 0xEA3E5036u, 0x7775B06Eu, 0x886EB813u,
    0xD1848801u, 0x2E9F807Cu, 0xB3D46024u, 0x4CCF6859u, 0x2A4AB096u, 0xD551B8EBu,
    0x481A58B3u, 0xB70150CEu, 0xEEEB60DCu, 0x11F068A1u, 0x8CBB88F9u, 0x73A08084u,
    0x3F6FE8DDu, 0xC074E0A0u, 0x5D3F00F8u, 0xA2240885u, 0xFBCE3897u, 0x04D530EAu,
    0x999ED0B2u, 0x6685D8CFu, 0x5495612Cu, 0xAB8E6951u, 0x36C58909u, 0xC9DE8174u,
    0x9034B166u, 0x6F2FB91Bu, 0xF2645943u, 0x0D7F513Eu, 0x41B03967u, 0xBEAB311Au,
    0x23E0D142u, 0xDCFBD93Fu, 0x8511E92Du, 0x7A0AE150u, 0xE7410108u, 0x185A0975u,
    0x7EDFD1BAu, 0x81C4D9C7u, 0x1C8F399Fu, 0xE39431E2u, 0xBA7E01F0u, 0x4565098Du,
    0xD82EE9D5u, 0x2735E1A8u, 0x6BFA89F1u, 0x94E1818Cu, 0x09AA61D4u, 0xF6B169A9u,
    0xAF5B59BBu, 0x504051C6u, 0xCD0BB19Eu, 0x3210B9E3u, 0xA92AC258u, 0x5631CA25u,
    0xCB7A2A7Du, 0x34612200u, 0x6D8B1212u, 0x92901A6Fu, 0x0FDBFA37u, 0xF0C0F24Au,
    0xBC0F9A13u, 0x4314926Eu, 0xDE5F7236u, 0x21447A4Bu, 0x78AE4A59u, 0x87B54224u,
    0x1AFEA27Cu, 0xE5E5AA01u, 0x836072CEu, 0x7C7B7AB3u, 0xE1309AEBu, 0x1E2B9296u,
    0x47C1A284u, 0xB8DAAAF9u, 0x25914AA1u, 0xDA8A42DCu, 0x96452A85u, 0x695E22F8u,
    0xF415C2A0u, 0x0B0ECADDu, 0x52E4FACFu, 0xADFFF2B2u, 0x30B412EAu, 0xCFAF1A97u,
    0xFDBFA374u, 0x02A4AB09u, 0x9FEF4B51u, 0x60F4432Cu, 0x391E733Eu, 0xC6057B43u,
    0x5B4E9B1Bu, 0xA4559366u, 0xE89AFB3Fu, 0x1781F342u, 0x8ACA131Au, 0x75D11B67u,
    0x2C3B2B75u, 0xD3202308u, 0x4E6BC350u, 0xB170CB2Du, 0xD7F513E2u, 0x28EE1B9Fu,
    0xB5A5FBC7u, 0x4ABEF3BAu, 0x1354C3A8u, 0xEC4FCBD5u, 0x71042B8Du, 0x8E1F23F0u,
    0xC2D04BA9u, 0x3DCB43D4u, 0xA080A38Cu, 0x5F9BABF1u, 0x06719BE3u, 0xF96A939Eu,
    0x642173C6u, 0x9B3A7BBBu, 0xCE337C6Fu, 0x31287412u, 0xAC63944Au, 0x53789C37u,
    0x0A92AC25u, 0xF589A458u, 0x68C24400u, 0x97D94C7Du, 0xDB162424u, 0x240D2C59u,
    0xB946CC01u, 0x465DC47Cu, 0x1FB7F46Eu, 0xE0ACFC13u, 0x7DE71C4Bu, 0x82FC1436u,
    0xE479CCF9u, 0x1B62C484u, 0x862924DCu, 0x79322CA1u, 0x20D81CB3u, 0xDFC314CEu,
    0x4288F496u, 0xBD93FCEBu, 0xF15C94B2u, 0x0E479CCFu, 0x930C7C97u, 0x6C1774EAu,
    0x35FD44F8u, 0xCAE64C85u, 0x57ADACDDu, 0xA8B6A4A0u, 0x9AA61D43u, 0x65BD153Eu,
    0xF8F6F566u, 0x07EDFD1Bu, 0x5E07CD09u, 0xA11CC574u, 0x3C57252Cu, 0xC34C2D51u,
    0x8F834508u, 0x70984D75u, 0xEDD3AD2Du, 0x12C8A550u, 0x4B229542u, 0xB4399D3Fu,
    0x29727D67u, 0xD669751Au, 0xB0ECADD5u, 0x4FF7A5A8u, 0xD2BC45F0u, 0x2DA74D8Du,
    0x744D7D9Fu, 0x8B5675E2u, 0x161D95BAu, 0xE9069DC7u, 0xA5C9F59Eu, 0x5AD2FDE3u,
    0xC7991DBBu, 0x388215C6u, 0x616825D4u, 0x9E732DA9u, 0x0338CDF1u, 0xFC23C58Cu,
    0x6719BE37u, 0x9802B64Au, 0x05495612u, 0xFA525E6Fu, 0xA3B86E7Du, 0x5CA36600u,
    0xC1E88658u, 0x3EF38E25u, 0x723CE67Cu, 0x8D27EE01u, 0x106C0E59u, 0xEF770624u,
    0xB69D3636u, 0x49863E4Bu, 0xD4CDDE13u, 0x2BD6D66Eu, 0x4D530EA1u, 0xB24806DCu,
    0x2F03E684u, 0xD018EEF9u, 0x89F2DEEBu, 0x76E9D696u, 0xEBA236CEu, 0x14B93EB3u,
    0x587656EAu, 0xA76D5E97u, 0x3A26BECFu, 0xC53DB6B2u, 0x9CD786A0u, 0x63CC8EDDu,
    0xFE876E85u, 0x019C66F8u, 0x338CDF1Bu, 0xCC97D766u, 0x51DC373Eu, 0xAEC73F43u,
    0xF72D0F51u, 0x0836072Cu, 0x957DE774u, 0x6A66EF09u, 0x26A98750u, 0xD9B28F2Du,
    0x44F96F75u, 0xBBE26708u, 0xE208571Au, 0x1D135F67u, 0x8058BF3Fu, 0x7F43B742u,
    0x19C66F8Du, 0xE6DD67F0u, 0x7B9687A8u, 0x848D8FD5u, 0xDD67BFC7u, 0x227CB7BAu,
    0xBF3757E2u, 0x402C5F9Fu, 0x0CE337C6u, 0xF3F83FBBu, 0x6EB3DFE3u, 0x91A8D79Eu,
    0xC842E78Cu, 0x3759EFF1u, 0xAA120FA9u, 0x550907D4u,
};
inline uint32_t crcTileTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
