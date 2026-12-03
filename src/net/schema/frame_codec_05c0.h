// src/net/schema/frame_codec_05c0.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <cstring>
#include <memory>
#include <array>
#include "ath/net/fence_store_0505.h"

namespace ath::net {

static constexpr const char* kBuild_05c0 = "41.30-beta";

enum class TicketState : uint16_t {
    Culled = 0,
    Kinematic = 4,
    Draining = 2,
    Clean = 3,
    Resolved = 5,
    Awake = 10,
    Ready = 24,
    Locked = 7,
    Sequenced = 8,
    Acked = 9,
    OneShot = 11,
    Staged = 44,
    Unique = 25,
    Dynamic = 13,
    Dirty = 14,
    Queued = 60,
    Corrected = 64,
    Open = 34,
    Looping = 18,
    Retired = 19,
    Sleeping = 20,
    Resident = 84,
    Pending = 45,
    Static = 23
};
inline const char* toString(TicketState v) {
    switch (v) {
        case TicketState::Culled: return "Culled";
        case TicketState::Kinematic: return "Kinematic";
        case TicketState::Draining: return "Draining";
        case TicketState::Clean: return "Clean";
        case TicketState::Resolved: return "Resolved";
        case TicketState::Awake: return "Awake";
        case TicketState::Ready: return "Ready";
        case TicketState::Locked: return "Locked";
        case TicketState::Sequenced: return "Sequenced";
        case TicketState::Acked: return "Acked";
        case TicketState::OneShot: return "OneShot";
        case TicketState::Staged: return "Staged";
        case TicketState::Unique: return "Unique";
        case TicketState::Dynamic: return "Dynamic";
        case TicketState::Dirty: return "Dirty";
        case TicketState::Queued: return "Queued";
        case TicketState::Corrected: return "Corrected";
        case TicketState::Open: return "Open";
        case TicketState::Looping: return "Looping";
        case TicketState::Retired: return "Retired";
        case TicketState::Sleeping: return "Sleeping";
        case TicketState::Resident: return "Resident";
        case TicketState::Pending: return "Pending";
        case TicketState::Static: return "Static";
    }
    return "?";
}

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

enum class SpanStateLinear : uint16_t {
    Retired = 0,
    Reliable = 2,
    Corrected = 3,
    Resolved = 4,
    Faded = 5,
    Culled = 6,
    Pending = 7,
    Open = 28,
    Sleeping = 32,
    Shared = 9,
    Ducked = 10,
    Lost = 22,
    Awake = 12,
    Trigger = 52,
    Locked = 29,
    Static = 30,
    Streaming = 33,
    Clean = 34,
    Dynamic = 36
};
inline const char* toString(SpanStateLinear v) {
    switch (v) {
        case SpanStateLinear::Retired: return "Retired";
        case SpanStateLinear::Reliable: return "Reliable";
        case SpanStateLinear::Corrected: return "Corrected";
        case SpanStateLinear::Resolved: return "Resolved";
        case SpanStateLinear::Faded: return "Faded";
        case SpanStateLinear::Culled: return "Culled";
        case SpanStateLinear::Pending: return "Pending";
        case SpanStateLinear::Open: return "Open";
        case SpanStateLinear::Sleeping: return "Sleeping";
        case SpanStateLinear::Shared: return "Shared";
        case SpanStateLinear::Ducked: return "Ducked";
        case SpanStateLinear::Lost: return "Lost";
        case SpanStateLinear::Awake: return "Awake";
        case SpanStateLinear::Trigger: return "Trigger";
        case SpanStateLinear::Locked: return "Locked";
        case SpanStateLinear::Static: return "Static";
        case SpanStateLinear::Streaming: return "Streaming";
        case SpanStateLinear::Clean: return "Clean";
        case SpanStateLinear::Dynamic: return "Dynamic";
    }
    return "?";
}

class FrameWriterPacked {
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
class SocketReaderMt {
public:
    SocketReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct RegionState {
    uint8_t tick{};
    uint32_t health{};
    uint64_t flags{};
    uint64_t score{};
    uint8_t mask{};
};
inline void write(FrameWriterPacked& w, const RegionState& s) {
    w.writeVarint(0x3CED);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
}
inline bool read(SocketReaderMt& r, RegionState& s) {
    if (r.readVarint() != 0x3CEDu) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// PacketTableLinear: reflected CRC table for polynomial 0x8AAB4E33.
static const uint32_t kPacketTableLinear[256] = {
    0x00000000u, 0x386AF50Du, 0x70D5EA1Au, 0x48BF1F17u, 0xE1ABD434u, 0xD9C12139u,
    0x917E3E2Eu, 0xA914CB23u, 0xD601340Fu, 0xEE6BC102u, 0xA6D4DE15u, 0x9EBE2B18u,
    0x37AAE03Bu, 0x0FC01536u, 0x477F0A21u, 0x7F15FF2Cu, 0xB954F479u, 0x813E0174u,
    0xC9811E63u, 0xF1EBEB6Eu, 0x58FF204Du, 0x6095D540u, 0x282ACA57u, 0x10403F5Au,
    0x6F55C076u, 0x573F357Bu, 0x1F802A6Cu, 0x27EADF61u, 0x8EFE1442u, 0xB694E14Fu,
    0xFE2BFE58u, 0xC6410B55u, 0x67FF7495u, 0x5F958198u, 0x172A9E8Fu, 0x2F406B82u,
    0x8654A0A1u, 0xBE3E55ACu, 0xF6814ABBu, 0xCEEBBFB6u, 0xB1FE409Au, 0x8994B597u,
    0xC12BAA80u, 0xF9415F8Du, 0x505594AEu, 0x683F61A3u, 0x20807EB4u, 0x18EA8BB9u,
    0xDEAB80ECu, 0xE6C175E1u, 0xAE7E6AF6u, 0x96149FFBu, 0x3F0054D8u, 0x076AA1D5u,
    0x4FD5BEC2u, 0x77BF4BCFu, 0x08AAB4E3u, 0x30C041EEu, 0x787F5EF9u, 0x4015ABF4u,
    0xE90160D7u, 0xD16B95DAu, 0x99D48ACDu, 0xA1BE7FC0u, 0xCFFEE92Au, 0xF7941C27u,
    0xBF2B0330u, 0x8741F63Du, 0x2E553D1Eu, 0x163FC813u, 0x5E80D704u, 0x66EA2209u,
    0x19FFDD25u, 0x21952828u, 0x692A373Fu, 0x5140C232u, 0xF8540911u, 0xC03EFC1Cu,
    0x8881E30Bu, 0xB0EB1606u, 0x76AA1D53u, 0x4EC0E85Eu, 0x067FF749u, 0x3E150244u,
    0x9701C967u, 0xAF6B3C6Au, 0xE7D4237Du, 0xDFBED670u, 0xA0AB295Cu, 0x98C1DC51u,
    0xD07EC346u, 0xE814364Bu, 0x4100FD68u, 0x796A0865u, 0x31D51772u, 0x09BFE27Fu,
    0xA8019DBFu, 0x906B68B2u, 0xD8D477A5u, 0xE0BE82A8u, 0x49AA498Bu, 0x71C0BC86u,
    0x397FA391u, 0x0115569Cu, 0x7E00A9B0u, 0x466A5CBDu, 0x0ED543AAu, 0x36BFB6A7u,
    0x9FAB7D84u, 0xA7C18889u, 0xEF7E979Eu, 0xD7146293u, 0x115569C6u, 0x293F9CCBu,
    0x618083DCu, 0x59EA76D1u, 0xF0FEBDF2u, 0xC89448FFu, 0x802B57E8u, 0xB841A2E5u,
    0xC7545DC9u, 0xFF3EA8C4u, 0xB781B7D3u, 0x8FEB42DEu, 0x26FF89FDu, 0x1E957CF0u,
    0x562A63E7u, 0x6E4096EAu, 0x8AAB4E33u, 0xB2C1BB3Eu, 0xFA7EA429u, 0xC2145124u,
    0x6B009A07u, 0x536A6F0Au, 0x1BD5701Du, 0x23BF8510u, 0x5CAA7A3Cu, 0x64C08F31u,
    0x2C7F9026u, 0x1415652Bu, 0xBD01AE08u, 0x856B5B05u, 0xCDD44412u, 0xF5BEB11Fu,
    0x33FFBA4Au, 0x0B954F47u, 0x432A5050u, 0x7B40A55Du, 0xD2546E7Eu, 0xEA3E9B73u,
    0xA2818464u, 0x9AEB7169u, 0xE5FE8E45u, 0xDD947B48u, 0x952B645Fu, 0xAD419152u,
    0x04555A71u, 0x3C3FAF7Cu, 0x7480B06Bu, 0x4CEA4566u, 0xED543AA6u, 0xD53ECFABu,
    0x9D81D0BCu, 0xA5EB25B1u, 0x0CFFEE92u, 0x34951B9Fu, 0x7C2A0488u, 0x4440F185u,
    0x3B550EA9u, 0x033FFBA4u, 0x4B80E4B3u, 0x73EA11BEu, 0xDAFEDA9Du, 0xE2942F90u,
    0xAA2B3087u, 0x9241C58Au, 0x5400CEDFu, 0x6C6A3BD2u, 0x24D524C5u, 0x1CBFD1C8u,
    0xB5AB1AEBu, 0x8DC1EFE6u, 0xC57EF0F1u, 0xFD1405FCu, 0x8201FAD0u, 0xBA6B0FDDu,
    0xF2D410CAu, 0xCABEE5C7u, 0x63AA2EE4u, 0x5BC0DBE9u, 0x137FC4FEu, 0x2B1531F3u,
    0x4555A719u, 0x7D3F5214u, 0x35804D03u, 0x0DEAB80Eu, 0xA4FE732Du, 0x9C948620u,
    0xD42B9937u, 0xEC416C3Au, 0x93549316u, 0xAB3E661Bu, 0xE381790Cu, 0xDBEB8C01u,
    0x72FF4722u, 0x4A95B22Fu, 0x022AAD38u, 0x3A405835u, 0xFC015360u, 0xC46BA66Du,
    0x8CD4B97Au, 0xB4BE4C77u, 0x1DAA8754u, 0x25C07259u, 0x6D7F6D4Eu, 0x55159843u,
    0x2A00676Fu, 0x126A9262u, 0x5AD58D75u, 0x62BF7878u, 0xCBABB35Bu, 0xF3C14656u,
    0xBB7E5941u, 0x8314AC4Cu, 0x22AAD38Cu, 0x1AC02681u, 0x527F3996u, 0x6A15CC9Bu,
    0xC30107B8u, 0xFB6BF2B5u, 0xB3D4EDA2u, 0x8BBE18AFu, 0xF4ABE783u, 0xCCC1128Eu,
    0x847E0D99u, 0xBC14F894u, 0x150033B7u, 0x2D6AC6BAu, 0x65D5D9ADu, 0x5DBF2CA0u,
    0x9BFE27F5u, 0xA394D2F8u, 0xEB2BCDEFu, 0xD34138E2u, 0x7A55F3C1u, 0x423F06CCu,
    0x0A8019DBu, 0x32EAECD6u, 0x4DFF13FAu, 0x7595E6F7u, 0x3D2AF9E0u, 0x05400CEDu,
    0xAC54C7CEu, 0x943E32C3u, 0xDC812DD4u, 0xE4EBD8D9u,
};
inline uint32_t crcPacketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0xA466EE49.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x25A5B461u, 0x4B4B68C2u, 0x6EEEDCA3u, 0x9696D184u, 0xB33365E5u,
    0xDDDDB946u, 0xF8780D27u, 0x65E07F9Bu, 0x4045CBFAu, 0x2EAB1759u, 0x0B0EA338u,
    0xF376AE1Fu, 0xD6D31A7Eu, 0xB83DC6DDu, 0x9D9872BCu, 0xCBC0FF36u, 0xEE654B57u,
    0x808B97F4u, 0xA52E2395u, 0x5D562EB2u, 0x78F39AD3u, 0x161D4670u, 0x33B8F211u,
    0xAE2080ADu, 0x8B8534CCu, 0xE56BE86Fu, 0xC0CE5C0Eu, 0x38B65129u, 0x1D13E548u,
    0x73FD39EBu, 0x56588D8Au, 0xDF4C22FFu, 0xFAE9969Eu, 0x94074A3Du, 0xB1A2FE5Cu,
    0x49DAF37Bu, 0x6C7F471Au, 0x02919BB9u, 0x27342FD8u, 0xBAAC5D64u, 0x9F09E905u,
    0xF1E735A6u, 0xD44281C7u, 0x2C3A8CE0u, 0x099F3881u, 0x6771E422u, 0x42D45043u,
    0x148CDDC9u, 0x312969A8u, 0x5FC7B50Bu, 0x7A62016Au, 0x821A0C4Du, 0xA7BFB82Cu,
    0xC951648Fu, 0xECF4D0EEu, 0x716CA252u, 0x54C91633u, 0x3A27CA90u, 0x1F827EF1u,
    0xE7FA73D6u, 0xC25FC7B7u, 0xACB11B14u, 0x8914AF75u, 0xF655996Du, 0xD3F02D0Cu,
    0xBD1EF1AFu, 0x98BB45CEu, 0x60C348E9u, 0x4566FC88u, 0x2B88202Bu, 0x0E2D944Au,
    0x93B5E6F6u, 0xB6105297u, 0xD8FE8E34u, 0xFD5B3A55u, 0x05233772u, 0x20868313u,
    0x4E685FB0u, 0x6BCDEBD1u, 0x3D95665Bu, 0x1830D23Au, 0x76DE0E99u, 0x537BBAF8u,
    0xAB03B7DFu, 0x8EA603BEu, 0xE048DF1Du, 0xC5ED6B7Cu, 0x587519C0u, 0x7DD0ADA1u,
    0x133E7102u, 0x369BC563u, 0xCEE3C844u, 0xEB467C25u, 0x85A8A086u, 0xA00D14E7u,
    0x2919BB92u, 0x0CBC0FF3u, 0x6252D350u, 0x47F76731u, 0xBF8F6A16u, 0x9A2ADE77u,
    0xF4C402D4u, 0xD161B6B5u, 0x4CF9C409u, 0x695C7068u, 0x07B2ACCBu, 0x221718AAu,
    0xDA6F158Du, 0xFFCAA1ECu, 0x91247D4Fu, 0xB481C92Eu, 0xE2D944A4u, 0xC77CF0C5u,
    0xA9922C66u, 0x8C379807u, 0x744F9520u, 0x51EA2141u, 0x3F04FDE2u, 0x1AA14983u,
    0x87393B3Fu, 0xA29C8F5Eu, 0xCC7253FDu, 0xE9D7E79Cu, 0x11AFEABBu, 0x340A5EDAu,
    0x5AE48279u, 0x7F413618u, 0xA466EE49u, 0x81C35A28u, 0xEF2D868Bu, 0xCA8832EAu,
    0x32F03FCDu, 0x17558BACu, 0x79BB570Fu, 0x5C1EE36Eu, 0xC18691D2u, 0xE42325B3u,
    0x8ACDF910u, 0xAF684D71u, 0x57104056u, 0x72B5F437u, 0x1C5B2894u, 0x39FE9CF5u,
    0x6FA6117Fu, 0x4A03A51Eu, 0x24ED79BDu, 0x0148CDDCu, 0xF930C0FBu, 0xDC95749Au,
    0xB27BA839u, 0x97DE1C58u, 0x0A466EE4u, 0x2FE3DA85u, 0x410D0626u, 0x64A8B247u,
    0x9CD0BF60u, 0xB9750B01u, 0xD79BD7A2u, 0xF23E63C3u, 0x7B2ACCB6u, 0x5E8F78D7u,
    0x3061A474u, 0x15C41015u, 0xEDBC1D32u, 0xC819A953u, 0xA6F775F0u, 0x8352C191u,
    0x1ECAB32Du, 0x3B6F074Cu, 0x5581DBEFu, 0x70246F8Eu, 0x885C62A9u, 0xADF9D6C8u,
    0xC3170A6Bu, 0xE6B2BE0Au, 0xB0EA3380u, 0x954F87E1u, 0xFBA15B42u, 0xDE04EF23u,
    0x267CE204u, 0x03D95665u, 0x6D378AC6u, 0x48923EA7u, 0xD50A4C1Bu, 0xF0AFF87Au,
    0x9E4124D9u, 0xBBE490B8u, 0x439C9D9Fu, 0x663929FEu, 0x08D7F55Du, 0x2D72413Cu,
    0x52337724u, 0x7796C345u, 0x19781FE6u, 0x3CDDAB87u, 0xC4A5A6A0u, 0xE10012C1u,
    0x8FEECE62u, 0xAA4B7A03u, 0x37D308BFu, 0x1276BCDEu, 0x7C98607Du, 0x593DD41Cu,
    0xA145D93Bu, 0x84E06D5Au, 0xEA0EB1F9u, 0xCFAB0598u, 0x99F38812u, 0xBC563C73u,
    0xD2B8E0D0u, 0xF71D54B1u, 0x0F655996u, 0x2AC0EDF7u, 0x442E3154u, 0x618B8535u,
    0xFC13F789u, 0xD9B643E8u, 0xB7589F4Bu, 0x92FD2B2Au, 0x6A85260Du, 0x4F20926Cu,
    0x21CE4ECFu, 0x046BFAAEu, 0x8D7F55DBu, 0xA8DAE1BAu, 0xC6343D19u, 0xE3918978u,
    0x1BE9845Fu, 0x3E4C303Eu, 0x50A2EC9Du, 0x750758FCu, 0xE89F2A40u, 0xCD3A9E21u,
    0xA3D44282u, 0x8671F6E3u, 0x7E09FBC4u, 0x5BAC4FA5u, 0x35429306u, 0x10E72767u,
    0x46BFAAEDu, 0x631A1E8Cu, 0x0DF4C22Fu, 0x2851764Eu, 0xD0297B69u, 0xF58CCF08u,
    0x9B6213ABu, 0xBEC7A7CAu, 0x235FD576u, 0x06FA6117u, 0x6814BDB4u, 0x4DB109D5u,
    0xB5C904F2u, 0x906CB093u, 0xFE826C30u, 0xDB27D851u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTable: reflected CRC table for polynomial 0xADD59553.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0xCCC12C2Eu, 0xC22972FBu, 0x0EE85ED5u, 0xDFF9CF51u, 0x1338E37Fu,
    0x1DD0BDAAu, 0xD1119184u, 0xE458B405u, 0x2899982Bu, 0x2671C6FEu, 0xEAB0EAD0u,
    0x3BA17B54u, 0xF760577Au, 0xF98809AFu, 0x35492581u, 0x931A42ADu, 0x5FDB6E83u,
    0x51333056u, 0x9DF21C78u, 0x4CE38DFCu, 0x8022A1D2u, 0x8ECAFF07u, 0x420BD329u,
    0x7742F6A8u, 0xBB83DA86u, 0xB56B8453u, 0x79AAA87Du, 0xA8BB39F9u, 0x647A15D7u,
    0x6A924B02u, 0xA653672Cu, 0x7D9FAFFDu, 0xB15E83D3u, 0xBFB6DD06u, 0x7377F128u,
    0xA26660ACu, 0x6EA74C82u, 0x604F1257u, 0xAC8E3E79u, 0x99C71BF8u, 0x550637D6u,
    0x5BEE6903u, 0x972F452Du, 0x463ED4A9u, 0x8AFFF887u, 0x8417A652u, 0x48D68A7Cu,
    0xEE85ED50u, 0x2244C17Eu, 0x2CAC9FABu, 0xE06DB385u, 0x317C2201u, 0xFDBD0E2Fu,
    0xF35550FAu, 0x3F947CD4u, 0x0ADD5955u, 0xC61C757Bu, 0xC8F42BAEu, 0x04350780u,
    0xD5249604u, 0x19E5BA2Au, 0x170DE4FFu, 0xDBCCC8D1u, 0xFB3F5FFAu, 0x37FE73D4u,
    0x39162D01u, 0xF5D7012Fu, 0x24C690ABu, 0xE807BC85u, 0xE6EFE250u, 0x2A2ECE7Eu,
    0x1F67EBFFu, 0xD3A6C7D1u, 0xDD4E9904u, 0x118FB52Au, 0xC09E24AEu, 0x0C5F0880u,
    0x02B75655u, 0xCE767A7Bu, 0x68251D57u, 0xA4E43179u, 0xAA0C6FACu, 0x66CD4382u,
    0xB7DCD206u, 0x7B1DFE28u, 0x75F5A0FDu, 0xB9348CD3u, 0x8C7DA952u, 0x40BC857Cu,
    0x4E54DBA9u, 0x8295F787u, 0x53846603u, 0x9F454A2Du, 0x91AD14F8u, 0x5D6C38D6u,
    0x86A0F007u, 0x4A61DC29u, 0x448982FCu, 0x8848AED2u, 0x59593F56u, 0x95981378u,
    0x9B704DADu, 0x57B16183u, 0x62F84402u, 0xAE39682Cu, 0xA0D136F9u, 0x6C101AD7u,
    0xBD018B53u, 0x71C0A77Du, 0x7F28F9A8u, 0xB3E9D586u, 0x15BAB2AAu, 0xD97B9E84u,
    0xD793C051u, 0x1B52EC7Fu, 0xCA437DFBu, 0x068251D5u, 0x086A0F00u, 0xC4AB232Eu,
    0xF1E206AFu, 0x3D232A81u, 0x33CB7454u, 0xFF0A587Au, 0x2E1BC9FEu, 0xE2DAE5D0u,
    0xEC32BB05u, 0x20F3972Bu, 0xADD59553u, 0x6114B97Du, 0x6FFCE7A8u, 0xA33DCB86u,
    0x722C5A02u, 0xBEED762Cu, 0xB00528F9u, 0x7CC404D7u, 0x498D2156u, 0x854C0D78u,
    0x8BA453ADu, 0x47657F83u, 0x9674EE07u, 0x5AB5C229u, 0x545D9CFCu, 0x989CB0D2u,
    0x3ECFD7FEu, 0xF20EFBD0u, 0xFCE6A505u, 0x3027892Bu, 0xE13618AFu, 0x2DF73481u,
    0x231F6A54u, 0xEFDE467Au, 0xDA9763FBu, 0x16564FD5u, 0x18BE1100u, 0xD47F3D2Eu,
    0x056EACAAu, 0xC9AF8084u, 0xC747DE51u, 0x0B86F27Fu, 0xD04A3AAEu, 0x1C8B1680u,
    0x12634855u, 0xDEA2647Bu, 0x0FB3F5FFu, 0xC372D9D1u, 0xCD9A8704u, 0x015BAB2Au,
    0x34128EABu, 0xF8D3A285u, 0xF63BFC50u, 0x3AFAD07Eu, 0xEBEB41FAu, 0x272A6DD4u,
    0x29C23301u, 0xE5031F2Fu, 0x43507803u, 0x8F91542Du, 0x81790AF8u, 0x4DB826D6u,
    0x9CA9B752u, 0x50689B7Cu, 0x5E80C5A9u, 0x9241E987u, 0xA708CC06u, 0x6BC9E028u,
    0x6521BEFDu, 0xA9E092D3u, 0x78F10357u, 0xB4302F79u, 0xBAD871ACu, 0x76195D82u,
    0x56EACAA9u, 0x9A2BE687u, 0x94C3B852u, 0x5802947Cu, 0x891305F8u, 0x45D229D6u,
    0x4B3A7703u, 0x87FB5B2Du, 0xB2B27EACu, 0x7E735282u, 0x709B0C57u, 0xBC5A2079u,
    0x6D4BB1FDu, 0xA18A9DD3u, 0xAF62C306u, 0x63A3EF28u, 0xC5F08804u, 0x0931A42Au,
    0x07D9FAFFu, 0xCB18D6D1u, 0x1A094755u, 0xD6C86B7Bu, 0xD82035AEu, 0x14E11980u,
    0x21A83C01u, 0xED69102Fu, 0xE3814EFAu, 0x2F4062D4u, 0xFE51F350u, 0x3290DF7Eu,
    0x3C7881ABu, 0xF0B9AD85u, 0x2B756554u, 0xE7B4497Au, 0xE95C17AFu, 0x259D3B81u,
    0xF48CAA05u, 0x384D862Bu, 0x36A5D8FEu, 0xFA64F4D0u, 0xCF2DD151u, 0x03ECFD7Fu,
    0x0D04A3AAu, 0xC1C58F84u, 0x10D41E00u, 0xDC15322Eu, 0xD2FD6CFBu, 0x1E3C40D5u,
    0xB86F27F9u, 0x74AE0BD7u, 0x7A465502u, 0xB687792Cu, 0x6796E8A8u, 0xAB57C486u,
    0xA5BF9A53u, 0x697EB67Du, 0x5C3793FCu, 0x90F6BFD2u, 0x9E1EE107u, 0x52DFCD29u,
    0x83CE5CADu, 0x4F0F7083u, 0x41E72E56u, 0x8D260278u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
