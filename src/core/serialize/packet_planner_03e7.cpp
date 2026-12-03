// src/core/serialize/packet_planner_03e7.cpp
// ath engine 41.30-beta -- core/serialize
#include <utility>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <mutex>
#include "ath/render/lane_resolver_02e7.h"
#include "ath/core/token_set_08b8.h"
#include "ath/render/cursor_map_06eb.h"

namespace ath::core {

static constexpr const char* kBuild_03e7 = "41.30-beta";

// CellTableMt: reflected CRC table for polynomial 0x3885DC2D.
static const uint32_t kCellTableMt[256] = {
    0x00000000u, 0x39D2EE04u, 0x02AE6453u, 0x3B7C8A57u, 0x055CC8A6u, 0x3C8E26A2u,
    0x07F2ACF5u, 0x3E2042F1u, 0x0AB9914Cu, 0x336B7F48u, 0x0817F51Fu, 0x31C51B1Bu,
    0x0FE559EAu, 0x3637B7EEu, 0x0D4B3DB9u, 0x3499D3BDu, 0x15732298u, 0x2CA1CC9Cu,
    0x17DD46CBu, 0x2E0FA8CFu, 0x102FEA3Eu, 0x29FD043Au, 0x12818E6Du, 0x2B536069u,
    0x1FCAB3D4u, 0x26185DD0u, 0x1D64D787u, 0x24B63983u, 0x1A967B72u, 0x23449576u,
    0x18381F21u, 0x21EAF125u, 0x2AE64530u, 0x1334AB34u, 0x28482163u, 0x119ACF67u,
    0x2FBA8D96u, 0x16686392u, 0x2D14E9C5u, 0x14C607C1u, 0x205FD47Cu, 0x198D3A78u,
    0x22F1B02Fu, 0x1B235E2Bu, 0x25031CDAu, 0x1CD1F2DEu, 0x27AD7889u, 0x1E7F968Du,
    0x3F9567A8u, 0x064789ACu, 0x3D3B03FBu, 0x04E9EDFFu, 0x3AC9AF0Eu, 0x031B410Au,
    0x3867CB5Du, 0x01B52559u, 0x352CF6E4u, 0x0CFE18E0u, 0x378292B7u, 0x0E507CB3u,
    0x30703E42u, 0x09A2D046u, 0x32DE5A11u, 0x0B0CB415u, 0x24C7323Bu, 0x1D15DC3Fu,
    0x26695668u, 0x1FBBB86Cu, 0x219BFA9Du, 0x18491499u, 0x23359ECEu, 0x1AE770CAu,
    0x2E7EA377u, 0x17AC4D73u, 0x2CD0C724u, 0x15022920u, 0x2B226BD1u, 0x12F085D5u,
    0x298C0F82u, 0x105EE186u, 0x31B410A3u, 0x0866FEA7u, 0x331A74F0u, 0x0AC89AF4u,
    0x34E8D805u, 0x0D3A3601u, 0x3646BC56u, 0x0F945252u, 0x3B0D81EFu, 0x02DF6FEBu,
    0x39A3E5BCu, 0x00710BB8u, 0x3E514949u, 0x0783A74Du, 0x3CFF2D1Au, 0x052DC31Eu,
    0x0E21770Bu, 0x37F3990Fu, 0x0C8F1358u, 0x355DFD5Cu, 0x0B7DBFADu, 0x32AF51A9u,
    0x09D3DBFEu, 0x300135FAu, 0x0498E647u, 0x3D4A0843u, 0x06368214u, 0x3FE46C10u,
    0x01C42EE1u, 0x3816C0E5u, 0x036A4AB2u, 0x3AB8A4B6u, 0x1B525593u, 0x2280BB97u,
    0x19FC31C0u, 0x202EDFC4u, 0x1E0E9D35u, 0x27DC7331u, 0x1CA0F966u, 0x25721762u,
    0x11EBC4DFu, 0x28392ADBu, 0x1345A08Cu, 0x2A974E88u, 0x14B70C79u, 0x2D65E27Du,
    0x1619682Au, 0x2FCB862Eu, 0x3885DC2Du, 0x01573229u, 0x3A2BB87Eu, 0x03F9567Au,
    0x3DD9148Bu, 0x040BFA8Fu, 0x3F7770D8u, 0x06A59EDCu, 0x323C4D61u, 0x0BEEA365u,
    0x30922932u, 0x0940C736u, 0x376085C7u, 0x0EB26BC3u, 0x35CEE194u, 0x0C1C0F90u,
    0x2DF6FEB5u, 0x142410B1u, 0x2F589AE6u, 0x168A74E2u, 0x28AA3613u, 0x1178D817u,
    0x2A045240u, 0x13D6BC44u, 0x274F6FF9u, 0x1E9D81FDu, 0x25E10BAAu, 0x1C33E5AEu,
    0x2213A75Fu, 0x1BC1495Bu, 0x20BDC30Cu, 0x196F2D08u, 0x1263991Du, 0x2BB17719u,
    0x10CDFD4Eu, 0x291F134Au, 0x173F51BBu, 0x2EEDBFBFu, 0x159135E8u, 0x2C43DBECu,
    0x18DA0851u, 0x2108E655u, 0x1A746C02u, 0x23A68206u, 0x1D86C0F7u, 0x24542EF3u,
    0x1F28A4A4u, 0x26FA4AA0u, 0x0710BB85u, 0x3EC25581u, 0x05BEDFD6u, 0x3C6C31D2u,
    0x024C7323u, 0x3B9E9D27u, 0x00E21770u, 0x3930F974u, 0x0DA92AC9u, 0x347BC4CDu,
    0x0F074E9Au, 0x36D5A09Eu, 0x08F5E26Fu, 0x31270C6Bu, 0x0A5B863Cu, 0x33896838u,
    0x1C42EE16u, 0x25900012u, 0x1EEC8A45u, 0x273E6441u, 0x191E26B0u, 0x20CCC8B4u,
    0x1BB042E3u, 0x2262ACE7u, 0x16FB7F5Au, 0x2F29915Eu, 0x14551B09u, 0x2D87F50Du,
    0x13A7B7FCu, 0x2A7559F8u, 0x1109D3AFu, 0x28DB3DABu, 0x0931CC8Eu, 0x30E3228Au,
    0x0B9FA8DDu, 0x324D46D9u, 0x0C6D0428u, 0x35BFEA2Cu, 0x0EC3607Bu, 0x37118E7Fu,
    0x03885DC2u, 0x3A5AB3C6u, 0x01263991u, 0x38F4D795u, 0x06D49564u, 0x3F067B60u,
    0x047AF137u, 0x3DA81F33u, 0x36A4AB26u, 0x0F764522u, 0x340ACF75u, 0x0DD82171u,
    0x33F86380u, 0x0A2A8D84u, 0x315607D3u, 0x0884E9D7u, 0x3C1D3A6Au, 0x05CFD46Eu,
    0x3EB35E39u, 0x0761B03Du, 0x3941F2CCu, 0x00931CC8u, 0x3BEF969Fu, 0x023D789Bu,
    0x23D789BEu, 0x1A0567BAu, 0x2179EDEDu, 0x18AB03E9u, 0x268B4118u, 0x1F59AF1Cu,
    0x2425254Bu, 0x1DF7CB4Fu, 0x296E18F2u, 0x10BCF6F6u, 0x2BC07CA1u, 0x121292A5u,
    0x2C32D054u, 0x15E03E50u, 0x2E9CB407u, 0x174E5A03u,
};
inline uint32_t crcCellTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ReplicaStateOrdered : uint16_t {
    Ducked = 0,
    Ordered = 4,
    Dynamic = 8,
    Resident = 3,
    Reliable = 16,
    Closed = 10,
    Clean = 12,
    Authoritative = 14,
    Unique = 9,
    Idle = 36,
    Locked = 11,
    Culled = 22,
    Streaming = 48,
    Staged = 13,
    Pending = 15,
    Acked = 17,
    Faded = 32,
    Retired = 34,
    Duplicate = 72,
    Unreliable = 38,
    Ready = 20,
    Occluded = 84,
    Static = 23,
    Corrected = 46,
    Awake = 24,
    Muted = 50,
    Predicted = 26,
    Trigger = 54,
    Stalled = 56,
    None = 29,
    Lost = 30,
    Visible = 62,
    Sleeping = 33,
    Active = 66,
    Late = 35,
    Draining = 37,
    Interpolated = 39,
    Sequenced = 40,
    Open = 76
};
inline const char* toString(ReplicaStateOrdered v) {
    switch (v) {
        case ReplicaStateOrdered::Ducked: return "Ducked";
        case ReplicaStateOrdered::Ordered: return "Ordered";
        case ReplicaStateOrdered::Dynamic: return "Dynamic";
        case ReplicaStateOrdered::Resident: return "Resident";
        case ReplicaStateOrdered::Reliable: return "Reliable";
        case ReplicaStateOrdered::Closed: return "Closed";
        case ReplicaStateOrdered::Clean: return "Clean";
        case ReplicaStateOrdered::Authoritative: return "Authoritative";
        case ReplicaStateOrdered::Unique: return "Unique";
        case ReplicaStateOrdered::Idle: return "Idle";
        case ReplicaStateOrdered::Locked: return "Locked";
        case ReplicaStateOrdered::Culled: return "Culled";
        case ReplicaStateOrdered::Streaming: return "Streaming";
        case ReplicaStateOrdered::Staged: return "Staged";
        case ReplicaStateOrdered::Pending: return "Pending";
        case ReplicaStateOrdered::Acked: return "Acked";
        case ReplicaStateOrdered::Faded: return "Faded";
        case ReplicaStateOrdered::Retired: return "Retired";
        case ReplicaStateOrdered::Duplicate: return "Duplicate";
        case ReplicaStateOrdered::Unreliable: return "Unreliable";
        case ReplicaStateOrdered::Ready: return "Ready";
        case ReplicaStateOrdered::Occluded: return "Occluded";
        case ReplicaStateOrdered::Static: return "Static";
        case ReplicaStateOrdered::Corrected: return "Corrected";
        case ReplicaStateOrdered::Awake: return "Awake";
        case ReplicaStateOrdered::Muted: return "Muted";
        case ReplicaStateOrdered::Predicted: return "Predicted";
        case ReplicaStateOrdered::Trigger: return "Trigger";
        case ReplicaStateOrdered::Stalled: return "Stalled";
        case ReplicaStateOrdered::None: return "None";
        case ReplicaStateOrdered::Lost: return "Lost";
        case ReplicaStateOrdered::Visible: return "Visible";
        case ReplicaStateOrdered::Sleeping: return "Sleeping";
        case ReplicaStateOrdered::Active: return "Active";
        case ReplicaStateOrdered::Late: return "Late";
        case ReplicaStateOrdered::Draining: return "Draining";
        case ReplicaStateOrdered::Interpolated: return "Interpolated";
        case ReplicaStateOrdered::Sequenced: return "Sequenced";
        case ReplicaStateOrdered::Open: return "Open";
    }
    return "?";
}

// ContactTableFast: reflected CRC table for polynomial 0xE21403E7.
static const uint32_t kContactTableFast[256] = {
    0x00000000u, 0xB595FA99u, 0xAF03F2FDu, 0x1A960864u, 0x9A2FE235u, 0x2FBA18ACu,
    0x352C10C8u, 0x80B9EA51u, 0xF077C3A5u, 0x45E2393Cu, 0x5F743158u, 0xEAE1CBC1u,
    0x6A582190u, 0xDFCDDB09u, 0xC55BD36Du, 0x70CE29F4u, 0x24C78085u, 0x91527A1Cu,
    0x8BC47278u, 0x3E5188E1u, 0xBEE862B0u, 0x0B7D9829u, 0x11EB904Du, 0xA47E6AD4u,
    0xD4B04320u, 0x6125B9B9u, 0x7BB3B1DDu, 0xCE264B44u, 0x4E9FA115u, 0xFB0A5B8Cu,
    0xE19C53E8u, 0x5409A971u, 0x498F010Au, 0xFC1AFB93u, 0xE68CF3F7u, 0x5319096Eu,
    0xD3A0E33Fu, 0x663519A6u, 0x7CA311C2u, 0xC936EB5Bu, 0xB9F8C2AFu, 0x0C6D3836u,
    0x16FB3052u, 0xA36ECACBu, 0x23D7209Au, 0x9642DA03u, 0x8CD4D267u, 0x394128FEu,
    0x6D48818Fu, 0xD8DD7B16u, 0xC24B7372u, 0x77DE89EBu, 0xF76763BAu, 0x42F29923u,
    0x58649147u, 0xEDF16BDEu, 0x9D3F422Au, 0x28AAB8B3u, 0x323CB0D7u, 0x87A94A4Eu,
    0x0710A01Fu, 0xB2855A86u, 0xA81352E2u, 0x1D86A87Bu, 0x931E0214u, 0x268BF88Du,
    0x3C1DF0E9u, 0x89880A70u, 0x0931E021u, 0xBCA41AB8u, 0xA63212DCu, 0x13A7E845u,
    0x6369C1B1u, 0xD6FC3B28u, 0xCC6A334Cu, 0x79FFC9D5u, 0xF9462384u, 0x4CD3D91Du,
    0x5645D179u, 0xE3D02BE0u, 0xB7D98291u, 0x024C7808u, 0x18DA706Cu, 0xAD4F8AF5u,
    0x2DF660A4u, 0x98639A3Du, 0x82F59259u, 0x376068C0u, 0x47AE4134u, 0xF23BBBADu,
    0xE8ADB3C9u, 0x5D384950u, 0xDD81A301u, 0x68145998u, 0x728251FCu, 0xC717AB65u,
    0xDA91031Eu, 0x6F04F987u, 0x7592F1E3u, 0xC0070B7Au, 0x40BEE12Bu, 0xF52B1BB2u,
    0xEFBD13D6u, 0x5A28E94Fu, 0x2AE6C0BBu, 0x9F733A22u, 0x85E53246u, 0x3070C8DFu,
    0xB0C9228Eu, 0x055CD817u, 0x1FCAD073u, 0xAA5F2AEAu, 0xFE56839Bu, 0x4BC37902u,
    0x51557166u, 0xE4C08BFFu, 0x647961AEu, 0xD1EC9B37u, 0xCB7A9353u, 0x7EEF69CAu,
    0x0E21403Eu, 0xBBB4BAA7u, 0xA122B2C3u, 0x14B7485Au, 0x940EA20Bu, 0x219B5892u,
    0x3B0D50F6u, 0x8E98AA6Fu, 0xE21403E7u, 0x5781F97Eu, 0x4D17F11Au, 0xF8820B83u,
    0x783BE1D2u, 0xCDAE1B4Bu, 0xD738132Fu, 0x62ADE9B6u, 0x1263C042u, 0xA7F63ADBu,
    0xBD6032BFu, 0x08F5C826u, 0x884C2277u, 0x3DD9D8EEu, 0x274FD08Au, 0x92DA2A13u,
    0xC6D38362u, 0x734679FBu, 0x69D0719Fu, 0xDC458B06u, 0x5CFC6157u, 0xE9699BCEu,
    0xF3FF93AAu, 0x466A6933u, 0x36A440C7u, 0x8331BA5Eu, 0x99A7B23Au, 0x2C3248A3u,
    0xAC8BA2F2u, 0x191E586Bu, 0x0388500Fu, 0xB61DAA96u, 0xAB9B02EDu, 0x1E0EF874u,
    0x0498F010u, 0xB10D0A89u, 0x31B4E0D8u, 0x84211A41u, 0x9EB71225u, 0x2B22E8BCu,
    0x5BECC148u, 0xEE793BD1u, 0xF4EF33B5u, 0x417AC92Cu, 0xC1C3237Du, 0x7456D9E4u,
    0x6EC0D180u, 0xDB552B19u, 0x8F5C8268u, 0x3AC978F1u, 0x205F7095u, 0x95CA8A0Cu,
    0x1573605Du, 0xA0E69AC4u, 0xBA7092A0u, 0x0FE56839u, 0x7F2B41CDu, 0xCABEBB54u,
    0xD028B330u, 0x65BD49A9u, 0xE504A3F8u, 0x50915961u, 0x4A075105u, 0xFF92AB9Cu,
    0x710A01F3u, 0xC49FFB6Au, 0xDE09F30Eu, 0x6B9C0997u, 0xEB25E3C6u, 0x5EB0195Fu,
    0x4426113Bu, 0xF1B3EBA2u, 0x817DC256u, 0x34E838CFu, 0x2E7E30ABu, 0x9BEBCA32u,
    0x1B522063u, 0xAEC7DAFAu, 0xB451D29Eu, 0x01C42807u, 0x55CD8176u, 0xE0587BEFu,
    0xFACE738Bu, 0x4F5B8912u, 0xCFE26343u, 0x7A7799DAu, 0x60E191BEu, 0xD5746B27u,
    0xA5BA42D3u, 0x102FB84Au, 0x0AB9B02Eu, 0xBF2C4AB7u, 0x3F95A0E6u, 0x8A005A7Fu,
    0x9096521Bu, 0x2503A882u, 0x388500F9u, 0x8D10FA60u, 0x9786F204u, 0x2213089Du,
    0xA2AAE2CCu, 0x173F1855u, 0x0DA91031u, 0xB83CEAA8u, 0xC8F2C35Cu, 0x7D6739C5u,
    0x67F131A1u, 0xD264CB38u, 0x52DD2169u, 0xE748DBF0u, 0xFDDED394u, 0x484B290Du,
    0x1C42807Cu, 0xA9D77AE5u, 0xB3417281u, 0x06D48818u, 0x866D6249u, 0x33F898D0u,
    0x296E90B4u, 0x9CFB6A2Du, 0xEC3543D9u, 0x59A0B940u, 0x4336B124u, 0xF6A34BBDu,
    0x761AA1ECu, 0xC38F5B75u, 0xD9195311u, 0x6C8CA988u,
};
inline uint32_t crcContactTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class NodeWriter {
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
class BatchReader {
public:
    BatchReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsgPacked {
    float pitch{};
    float posY{};
    uint16_t weapon{};
    int32_t mask{};
    uint32_t score{};
    uint64_t flags{};
    uint16_t tick{};
};
inline void write(NodeWriter& w, const ChunkMsgPacked& s) {
    w.writeVarint(0xC4BC);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(BatchReader& r, ChunkMsgPacked& s) {
    if (r.readVarint() != 0xC4BCu) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<int32_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x2DFB7704u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD95BC3CDu; k = (k << 11) | (k >> 21); k *= 0xA0B33077u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x55C7A3D4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD95BC3CDu; t = (t << 11) | (t >> 21); t *= 0xA0B33077u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class IslandWriterFast {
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
class SpanReaderLinear {
public:
    SpanReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorStateOrdered {
    uint8_t tick{};
    int32_t weapon{};
    uint8_t mask{};
    uint32_t state{};
    float yaw{};
    float posX{};
    uint64_t health{};
};
inline void write(IslandWriterFast& w, const CursorStateOrdered& s) {
    w.writeVarint(0xF94A);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(SpanReaderLinear& r, CursorStateOrdered& s) {
    if (r.readVarint() != 0xF94Au) return false;
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.mask = static_cast<uint8_t>(r.readBits(8));
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.health = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x25488161u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33DE77B5u; k = (k << 16) | (k >> 16); k *= 0xB8C29C4Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC60146FBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33DE77B5u; t = (t << 16) | (t >> 16); t *= 0xB8C29C4Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputTableDense: reflected CRC table for polynomial 0x60CB7637.
static const uint32_t kInputTableDense[256] = {
    0x00000000u, 0x5DF518DEu, 0x7A7CDDD3u, 0x2789C50Du, 0x356F57C9u, 0x689A4F17u,
    0x4F138A1Au, 0x12E692C4u, 0x6ADEAF92u, 0x372BB74Cu, 0x10A27241u, 0x4D576A9Fu,
    0x5FB1F85Bu, 0x0244E085u, 0x25CD2588u, 0x78383D56u, 0x142BB34Bu, 0x49DEAB95u,
    0x6E576E98u, 0x33A27646u, 0x2144E482u, 0x7CB1FC5Cu, 0x5B383951u, 0x06CD218Fu,
    0x7EF51CD9u, 0x23000407u, 0x0489C10Au, 0x597CD9D4u, 0x4B9A4B10u, 0x166F53CEu,
    0x31E696C3u, 0x6C138E1Du, 0x28576696u, 0x75A27E48u, 0x522BBB45u, 0x0FDEA39Bu,
    0x1D38315Fu, 0x40CD2981u, 0x6744EC8Cu, 0x3AB1F452u, 0x4289C904u, 0x1F7CD1DAu,
    0x38F514D7u, 0x65000C09u, 0x77E69ECDu, 0x2A138613u, 0x0D9A431Eu, 0x506F5BC0u,
    0x3C7CD5DDu, 0x6189CD03u, 0x4600080Eu, 0x1BF510D0u, 0x09138214u, 0x54E69ACAu,
    0x736F5FC7u, 0x2E9A4719u, 0x56A27A4Fu, 0x0B576291u, 0x2CDEA79Cu, 0x712BBF42u,
    0x63CD2D86u, 0x3E383558u, 0x19B1F055u, 0x4444E88Bu, 0x50AECD2Cu, 0x0D5BD5F2u,
    0x2AD210FFu, 0x77270821u, 0x65C19AE5u, 0x3834823Bu, 0x1FBD4736u, 0x42485FE8u,
    0x3A7062BEu, 0x67857A60u, 0x400CBF6Du, 0x1DF9A7B3u, 0x0F1F3577u, 0x52EA2DA9u,
    0x7563E8A4u, 0x2896F07Au, 0x44857E67u, 0x197066B9u, 0x3EF9A3B4u, 0x630CBB6Au,
    0x71EA29AEu, 0x2C1F3170u, 0x0B96F47Du, 0x5663ECA3u, 0x2E5BD1F5u, 0x73AEC92Bu,
    0x54270C26u, 0x09D214F8u, 0x1B34863Cu, 0x46C19EE2u, 0x61485BEFu, 0x3CBD4331u,
    0x78F9ABBAu, 0x250CB364u, 0x02857669u, 0x5F706EB7u, 0x4D96FC73u, 0x1063E4ADu,
    0x37EA21A0u, 0x6A1F397Eu, 0x12270428u, 0x4FD21CF6u, 0x685BD9FBu, 0x35AEC125u,
    0x274853E1u, 0x7ABD4B3Fu, 0x5D348E32u, 0x00C196ECu, 0x6CD218F1u, 0x3127002Fu,
    0x16AEC522u, 0x4B5BDDFCu, 0x59BD4F38u, 0x044857E6u, 0x23C192EBu, 0x7E348A35u,
    0x060CB763u, 0x5BF9AFBDu, 0x7C706AB0u, 0x2185726Eu, 0x3363E0AAu, 0x6E96F874u,
    0x491F3D79u, 0x14EA25A7u, 0x60CB7637u, 0x3D3E6EE9u, 0x1AB7ABE4u, 0x4742B33Au,
    0x55A421FEu, 0x08513920u, 0x2FD8FC2Du, 0x722DE4F3u, 0x0A15D9A5u, 0x57E0C17Bu,
    0x70690476u, 0x2D9C1CA8u, 0x3F7A8E6Cu, 0x628F96B2u, 0x450653BFu, 0x18F34B61u,
    0x74E0C57Cu, 0x2915DDA2u, 0x0E9C18AFu, 0x53690071u, 0x418F92B5u, 0x1C7A8A6Bu,
    0x3BF34F66u, 0x660657B8u, 0x1E3E6AEEu, 0x43CB7230u, 0x6442B73Du, 0x39B7AFE3u,
    0x2B513D27u, 0x76A425F9u, 0x512DE0F4u, 0x0CD8F82Au, 0x489C10A1u, 0x1569087Fu,
    0x32E0CD72u, 0x6F15D5ACu, 0x7DF34768u, 0x20065FB6u, 0x078F9ABBu, 0x5A7A8265u,
    0x2242BF33u, 0x7FB7A7EDu, 0x583E62E0u, 0x05CB7A3Eu, 0x172DE8FAu, 0x4AD8F024u,
    0x6D513529u, 0x30A42DF7u, 0x5CB7A3EAu, 0x0142BB34u, 0x26CB7E39u, 0x7B3E66E7u,
    0x69D8F423u, 0x342DECFDu, 0x13A429F0u, 0x4E51312Eu, 0x36690C78u, 0x6B9C14A6u,
    0x4C15D1ABu, 0x11E0C975u, 0x03065BB1u, 0x5EF3436Fu, 0x797A8662u, 0x248F9EBCu,
    0x3065BB1Bu, 0x6D90A3C5u, 0x4A1966C8u, 0x17EC7E16u, 0x050AECD2u, 0x58FFF40Cu,
    0x7F763101u, 0x228329DFu, 0x5ABB1489u, 0x074E0C57u, 0x20C7C95Au, 0x7D32D184u,
    0x6FD44340u, 0x32215B9Eu, 0x15A89E93u, 0x485D864Du, 0x244E0850u, 0x79BB108Eu,
    0x5E32D583u, 0x03C7CD5Du, 0x11215F99u, 0x4CD44747u, 0x6B5D824Au, 0x36A89A94u,
    0x4E90A7C2u, 0x1365BF1Cu, 0x34EC7A11u, 0x691962CFu, 0x7BFFF00Bu, 0x260AE8D5u,
    0x01832DD8u, 0x5C763506u, 0x1832DD8Du, 0x45C7C553u, 0x624E005Eu, 0x3FBB1880u,
    0x2D5D8A44u, 0x70A8929Au, 0x57215797u, 0x0AD44F49u, 0x72EC721Fu, 0x2F196AC1u,
    0x0890AFCCu, 0x5565B712u, 0x478325D6u, 0x1A763D08u, 0x3DFFF805u, 0x600AE0DBu,
    0x0C196EC6u, 0x51EC7618u, 0x7665B315u, 0x2B90ABCBu, 0x3976390Fu, 0x648321D1u,
    0x430AE4DCu, 0x1EFFFC02u, 0x66C7C154u, 0x3B32D98Au, 0x1CBB1C87u, 0x414E0459u,
    0x53A8969Du, 0x0E5D8E43u, 0x29D44B4Eu, 0x74215390u,
};
inline uint32_t crcInputTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTableStable: reflected CRC table for polynomial 0x84DFAE0D.
static const uint32_t kProbeTableStable[256] = {
    0x00000000u, 0xC18C459Fu, 0x8AA7D725u, 0x4B2B92BAu, 0x1CF0F251u, 0xDD7CB7CEu,
    0x96572574u, 0x57DB60EBu, 0x39E1E4A2u, 0xF86DA13Du, 0xB3463387u, 0x72CA7618u,
    0x251116F3u, 0xE49D536Cu, 0xAFB6C1D6u, 0x6E3A8449u, 0x73C3C944u, 0xB24F8CDBu,
    0xF9641E61u, 0x38E85BFEu, 0x6F333B15u, 0xAEBF7E8Au, 0xE594EC30u, 0x2418A9AFu,
    0x4A222DE6u, 0x8BAE6879u, 0xC085FAC3u, 0x0109BF5Cu, 0x56D2DFB7u, 0x975E9A28u,
    0xDC750892u, 0x1DF94D0Du, 0xE7879288u, 0x260BD717u, 0x6D2045ADu, 0xACAC0032u,
    0xFB7760D9u, 0x3AFB2546u, 0x71D0B7FCu, 0xB05CF263u, 0xDE66762Au, 0x1FEA33B5u,
    0x54C1A10Fu, 0x954DE490u, 0xC296847Bu, 0x031AC1E4u, 0x4831535Eu, 0x89BD16C1u,
    0x94445BCCu, 0x55C81E53u, 0x1EE38CE9u, 0xDF6FC976u, 0x88B4A99Du, 0x4938EC02u,
    0x02137EB8u, 0xC39F3B27u, 0xADA5BF6Eu, 0x6C29FAF1u, 0x2702684Bu, 0xE68E2DD4u,
    0xB1554D3Fu, 0x70D908A0u, 0x3BF29A1Au, 0xFA7EDF85u, 0xC6B0790Bu, 0x073C3C94u,
    0x4C17AE2Eu, 0x8D9BEBB1u, 0xDA408B5Au, 0x1BCCCEC5u, 0x50E75C7Fu, 0x916B19E0u,
    0xFF519DA9u, 0x3EDDD836u, 0x75F64A8Cu, 0xB47A0F13u, 0xE3A16FF8u, 0x222D2A67u,
    0x6906B8DDu, 0xA88AFD42u, 0xB573B04Fu, 0x74FFF5D0u, 0x3FD4676Au, 0xFE5822F5u,
    0xA983421Eu, 0x680F0781u, 0x2324953Bu, 0xE2A8D0A4u, 0x8C9254EDu, 0x4D1E1172u,
    0x063583C8u, 0xC7B9C657u, 0x9062A6BCu, 0x51EEE323u, 0x1AC57199u, 0xDB493406u,
    0x2137EB83u, 0xE0BBAE1Cu, 0xAB903CA6u, 0x6A1C7939u, 0x3DC719D2u, 0xFC4B5C4Du,
    0xB760CEF7u, 0x76EC8B68u, 0x18D60F21u, 0xD95A4ABEu, 0x9271D804u, 0x53FD9D9Bu,
    0x0426FD70u, 0xC5AAB8EFu, 0x8E812A55u, 0x4F0D6FCAu, 0x52F422C7u, 0x93786758u,
    0xD853F5E2u, 0x19DFB07Du, 0x4E04D096u, 0x8F889509u, 0xC4A307B3u, 0x052F422Cu,
    0x6B15C665u, 0xAA9983FAu, 0xE1B21140u, 0x203E54DFu, 0x77E53434u, 0xB66971ABu,
    0xFD42E311u, 0x3CCEA68Eu, 0x84DFAE0Du, 0x4553EB92u, 0x0E787928u, 0xCFF43CB7u,
    0x982F5C5Cu, 0x59A319C3u, 0x12888B79u, 0xD304CEE6u, 0xBD3E4AAFu, 0x7CB20F30u,
    0x37999D8Au, 0xF615D815u, 0xA1CEB8FEu, 0x6042FD61u, 0x2B696FDBu, 0xEAE52A44u,
    0xF71C6749u, 0x369022D6u, 0x7DBBB06Cu, 0xBC37F5F3u, 0xEBEC9518u, 0x2A60D087u,
    0x614B423Du, 0xA0C707A2u, 0xCEFD83EBu, 0x0F71C674u, 0x445A54CEu, 0x85D61151u,
    0xD20D71BAu, 0x13813425u, 0x58AAA69Fu, 0x9926E300u, 0x63583C85u, 0xA2D4791Au,
    0xE9FFEBA0u, 0x2873AE3Fu, 0x7FA8CED4u, 0xBE248B4Bu, 0xF50F19F1u, 0x34835C6Eu,
    0x5AB9D827u, 0x9B359DB8u, 0xD01E0F02u, 0x11924A9Du, 0x46492A76u, 0x87C56FE9u,
    0xCCEEFD53u, 0x0D62B8CCu, 0x109BF5C1u, 0xD117B05Eu, 0x9A3C22E4u, 0x5BB0677Bu,
    0x0C6B0790u, 0xCDE7420Fu, 0x86CCD0B5u, 0x4740952Au, 0x297A1163u, 0xE8F654FCu,
    0xA3DDC646u, 0x625183D9u, 0x358AE332u, 0xF406A6ADu, 0xBF2D3417u, 0x7EA17188u,
    0x426FD706u, 0x83E39299u, 0xC8C80023u, 0x094445BCu, 0x5E9F2557u, 0x9F1360C8u,
    0xD438F272u, 0x15B4B7EDu, 0x7B8E33A4u, 0xBA02763Bu, 0xF129E481u, 0x30A5A11Eu,
    0x677EC1F5u, 0xA6F2846Au, 0xEDD916D0u, 0x2C55534Fu, 0x31AC1E42u, 0xF0205BDDu,
    0xBB0BC967u, 0x7A878CF8u, 0x2D5CEC13u, 0xECD0A98Cu, 0xA7FB3B36u, 0x66777EA9u,
    0x084DFAE0u, 0xC9C1BF7Fu, 0x82EA2DC5u, 0x4366685Au, 0x14BD08B1u, 0xD5314D2Eu,
    0x9E1ADF94u, 0x5F969A0Bu, 0xA5E8458Eu, 0x64640011u, 0x2F4F92ABu, 0xEEC3D734u,
    0xB918B7DFu, 0x7894F240u, 0x33BF60FAu, 0xF2332565u, 0x9C09A12Cu, 0x5D85E4B3u,
    0x16AE7609u, 0xD7223396u, 0x80F9537Du, 0x417516E2u, 0x0A5E8458u, 0xCBD2C1C7u,
    0xD62B8CCAu, 0x17A7C955u, 0x5C8C5BEFu, 0x9D001E70u, 0xCADB7E9Bu, 0x0B573B04u,
    0x407CA9BEu, 0x81F0EC21u, 0xEFCA6868u, 0x2E462DF7u, 0x656DBF4Du, 0xA4E1FAD2u,
    0xF33A9A39u, 0x32B6DFA6u, 0x799D4D1Cu, 0xB8110883u,
};
inline uint32_t crcProbeTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellTableEx: reflected CRC table for polynomial 0x99F1615B.
static const uint32_t kCellTableEx[256] = {
    0x00000000u, 0xB546085Fu, 0x596ED209u, 0xEC28DA56u, 0xB2DDA412u, 0x079BAC4Du,
    0xEBB3761Bu, 0x5EF57E44u, 0x56598A93u, 0xE31F82CCu, 0x0F37589Au, 0xBA7150C5u,
    0xE4842E81u, 0x51C226DEu, 0xBDEAFC88u, 0x08ACF4D7u, 0xACB31526u, 0x19F51D79u,
    0xF5DDC72Fu, 0x409BCF70u, 0x1E6EB134u, 0xAB28B96Bu, 0x4700633Du, 0xF2466B62u,
    0xFAEA9FB5u, 0x4FAC97EAu, 0xA3844DBCu, 0x16C245E3u, 0x48373BA7u, 0xFD7133F8u,
    0x1159E9AEu, 0xA41FE1F1u, 0x6A84E8FBu, 0xDFC2E0A4u, 0x33EA3AF2u, 0x86AC32ADu,
    0xD8594CE9u, 0x6D1F44B6u, 0x81379EE0u, 0x347196BFu, 0x3CDD6268u, 0x899B6A37u,
    0x65B3B061u, 0xD0F5B83Eu, 0x8E00C67Au, 0x3B46CE25u, 0xD76E1473u, 0x62281C2Cu,
    0xC637FDDDu, 0x7371F582u, 0x9F592FD4u, 0x2A1F278Bu, 0x74EA59CFu, 0xC1AC5190u,
    0x2D848BC6u, 0x98C28399u, 0x906E774Eu, 0x25287F11u, 0xC900A547u, 0x7C46AD18u,
    0x22B3D35Cu, 0x97F5DB03u, 0x7BDD0155u, 0xCE9B090Au, 0xD509D1F6u, 0x604FD9A9u,
    0x8C6703FFu, 0x39210BA0u, 0x67D475E4u, 0xD2927DBBu, 0x3EBAA7EDu, 0x8BFCAFB2u,
    0x83505B65u, 0x3616533Au, 0xDA3E896Cu, 0x6F788133u, 0x318DFF77u, 0x84CBF728u,
    0x68E32D7Eu, 0xDDA52521u, 0x79BAC4D0u, 0xCCFCCC8Fu, 0x20D416D9u, 0x95921E86u,
    0xCB6760C2u, 0x7E21689Du, 0x9209B2CBu, 0x274FBA94u, 0x2FE34E43u, 0x9AA5461Cu,
    0x768D9C4Au, 0xC3CB9415u, 0x9D3EEA51u, 0x2878E20Eu, 0xC4503858u, 0x71163007u,
    0xBF8D390Du, 0x0ACB3152u, 0xE6E3EB04u, 0x53A5E35Bu, 0x0D509D1Fu, 0xB8169540u,
    0x543E4F16u, 0xE1784749u, 0xE9D4B39Eu, 0x5C92BBC1u, 0xB0BA6197u, 0x05FC69C8u,
    0x5B09178Cu, 0xEE4F1FD3u, 0x0267C585u, 0xB721CDDAu, 0x133E2C2Bu, 0xA6782474u,
    0x4A50FE22u, 0xFF16F67Du, 0xA1E38839u, 0x14A58066u, 0xF88D5A30u, 0x4DCB526Fu,
    0x4567A6B8u, 0xF021AEE7u, 0x1C0974B1u, 0xA94F7CEEu, 0xF7BA02AAu, 0x42FC0AF5u,
    0xAED4D0A3u, 0x1B92D8FCu, 0x99F1615Bu, 0x2CB76904u, 0xC09FB352u, 0x75D9BB0Du,
    0x2B2CC549u, 0x9E6ACD16u, 0x72421740u, 0xC7041F1Fu, 0xCFA8EBC8u, 0x7AEEE397u,
    0x96C639C1u, 0x2380319Eu, 0x7D754FDAu, 0xC8334785u, 0x241B9DD3u, 0x915D958Cu,
    0x3542747Du, 0x80047C22u, 0x6C2CA674u, 0xD96AAE2Bu, 0x879FD06Fu, 0x32D9D830u,
    0xDEF10266u, 0x6BB70A39u, 0x631BFEEEu, 0xD65DF6B1u, 0x3A752CE7u, 0x8F3324B8u,
    0xD1C65AFCu, 0x648052A3u, 0x88A888F5u, 0x3DEE80AAu, 0xF37589A0u, 0x463381FFu,
    0xAA1B5BA9u, 0x1F5D53F6u, 0x41A82DB2u, 0xF4EE25EDu, 0x18C6FFBBu, 0xAD80F7E4u,
    0xA52C0333u, 0x106A0B6Cu, 0xFC42D13Au, 0x4904D965u, 0x17F1A721u, 0xA2B7AF7Eu,
    0x4E9F7528u, 0xFBD97D77u, 0x5FC69C86u, 0xEA8094D9u, 0x06A84E8Fu, 0xB3EE46D0u,
    0xED1B3894u, 0x585D30CBu, 0xB475EA9Du, 0x0133E2C2u, 0x099F1615u, 0xBCD91E4Au,
    0x50F1C41Cu, 0xE5B7CC43u, 0xBB42B207u, 0x0E04BA58u, 0xE22C600Eu, 0x576A6851u,
    0x4CF8B0ADu, 0xF9BEB8F2u, 0x159662A4u, 0xA0D06AFBu, 0xFE2514BFu, 0x4B631CE0u,
    0xA74BC6B6u, 0x120DCEE9u, 0x1AA13A3Eu, 0xAFE73261u, 0x43CFE837u, 0xF689E068u,
    0xA87C9E2Cu, 0x1D3A9673u, 0xF1124C25u, 0x4454447Au, 0xE04BA58Bu, 0x550DADD4u,
    0xB9257782u, 0x0C637FDDu, 0x52960199u, 0xE7D009C6u, 0x0BF8D390u, 0xBEBEDBCFu,
    0xB6122F18u, 0x03542747u, 0xEF7CFD11u, 0x5A3AF54Eu, 0x04CF8B0Au, 0xB1898355u,
    0x5DA15903u, 0xE8E7515Cu, 0x267C5856u, 0x933A5009u, 0x7F128A5Fu, 0xCA548200u,
    0x94A1FC44u, 0x21E7F41Bu, 0xCDCF2E4Du, 0x78892612u, 0x7025D2C5u, 0xC563DA9Au,
    0x294B00CCu, 0x9C0D0893u, 0xC2F876D7u, 0x77BE7E88u, 0x9B96A4DEu, 0x2ED0AC81u,
    0x8ACF4D70u, 0x3F89452Fu, 0xD3A19F79u, 0x66E79726u, 0x3812E962u, 0x8D54E13Du,
    0x617C3B6Bu, 0xD43A3334u, 0xDC96C7E3u, 0x69D0CFBCu, 0x85F815EAu, 0x30BE1DB5u,
    0x6E4B63F1u, 0xDB0D6BAEu, 0x3725B1F8u, 0x8263B9A7u,
};
inline uint32_t crcCellTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMixShared(const void* data, size_t n, uint32_t seed = 0xF495A4DFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x16EB41CDu; k = (k << 14) | (k >> 18); k *= 0xCF471659u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9BEF434Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x16EB41CDu; t = (t << 14) | (t >> 18); t *= 0xCF471659u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileTableOrdered: reflected CRC table for polynomial 0x434EDCC1.
static const uint32_t kTileTableOrdered[256] = {
    0x00000000u, 0x3EB83F28u, 0x7D707E50u, 0x43C84178u, 0x7C7D4523u, 0x42C57A0Bu,
    0x010D3B73u, 0x3FB5045Bu, 0x7E6733C5u, 0x40DF0CEDu, 0x03174D95u, 0x3DAF72BDu,
    0x021A76E6u, 0x3CA249CEu, 0x7F6A08B6u, 0x41D2379Eu, 0x7A53DE09u, 0x44EBE121u,
    0x0723A059u, 0x399B9F71u, 0x062E9B2Au, 0x3896A402u, 0x7B5EE57Au, 0x45E6DA52u,
    0x0434EDCCu, 0x3A8CD2E4u, 0x7944939Cu, 0x47FCACB4u, 0x7849A8EFu, 0x46F197C7u,
    0x0539D6BFu, 0x3B81E997u, 0x723A0591u, 0x4C823AB9u, 0x0F4A7BC1u, 0x31F244E9u,
    0x0E4740B2u, 0x30FF7F9Au, 0x73373EE2u, 0x4D8F01CAu, 0x0C5D3654u, 0x32E5097Cu,
    0x712D4804u, 0x4F95772Cu, 0x70207377u, 0x4E984C5Fu, 0x0D500D27u, 0x33E8320Fu,
    0x0869DB98u, 0x36D1E4B0u, 0x7519A5C8u, 0x4BA19AE0u, 0x74149EBBu, 0x4AACA193u,
    0x0964E0EBu, 0x37DCDFC3u, 0x760EE85Du, 0x48B6D775u, 0x0B7E960Du, 0x35C6A925u,
    0x0A73AD7Eu, 0x34CB9256u, 0x7703D32Eu, 0x49BBEC06u, 0x62E9B2A1u, 0x5C518D89u,
    0x1F99CCF1u, 0x2121F3D9u, 0x1E94F782u, 0x202CC8AAu, 0x63E489D2u, 0x5D5CB6FAu,
    0x1C8E8164u, 0x2236BE4Cu, 0x61FEFF34u, 0x5F46C01Cu, 0x60F3C447u, 0x5E4BFB6Fu,
    0x1D83BA17u, 0x233B853Fu, 0x18BA6CA8u, 0x26025380u, 0x65CA12F8u, 0x5B722DD0u,
    0x64C7298Bu, 0x5A7F16A3u, 0x19B757DBu, 0x270F68F3u, 0x66DD5F6Du, 0x58656045u,
    0x1BAD213Du, 0x25151E15u, 0x1AA01A4Eu, 0x24182566u, 0x67D0641Eu, 0x59685B36u,
    0x10D3B730u, 0x2E6B8818u, 0x6DA3C960u, 0x531BF648u, 0x6CAEF213u, 0x5216CD3Bu,
    0x11DE8C43u, 0x2F66B36Bu, 0x6EB484F5u, 0x500CBBDDu, 0x13C4FAA5u, 0x2D7CC58Du,
    0x12C9C1D6u, 0x2C71FEFEu, 0x6FB9BF86u, 0x510180AEu, 0x6A806939u, 0x54385611u,
    0x17F01769u, 0x29482841u, 0x16FD2C1Au, 0x28451332u, 0x6B8D524Au, 0x55356D62u,
    0x14E75AFCu, 0x2A5F65D4u, 0x699724ACu, 0x572F1B84u, 0x689A1FDFu, 0x562220F7u,
    0x15EA618Fu, 0x2B525EA7u, 0x434EDCC1u, 0x7DF6E3E9u, 0x3E3EA291u, 0x00869DB9u,
    0x3F3399E2u, 0x018BA6CAu, 0x4243E7B2u, 0x7CFBD89Au, 0x3D29EF04u, 0x0391D02Cu,
    0x40599154u, 0x7EE1AE7Cu, 0x4154AA27u, 0x7FEC950Fu, 0x3C24D477u, 0x029CEB5Fu,
    0x391D02C8u, 0x07A53DE0u, 0x446D7C98u, 0x7AD543B0u, 0x456047EBu, 0x7BD878C3u,
    0x381039BBu, 0x06A80693u, 0x477A310Du, 0x79C20E25u, 0x3A0A4F5Du, 0x04B27075u,
    0x3B07742Eu, 0x05BF4B06u, 0x46770A7Eu, 0x78CF3556u, 0x3174D950u, 0x0FCCE678u,
    0x4C04A700u, 0x72BC9828u, 0x4D099C73u, 0x73B1A35Bu, 0x3079E223u, 0x0EC1DD0Bu,
    0x4F13EA95u, 0x71ABD5BDu, 0x326394C5u, 0x0CDBABEDu, 0x336EAFB6u, 0x0DD6909Eu,
    0x4E1ED1E6u, 0x70A6EECEu, 0x4B270759u, 0x759F3871u, 0x36577909u, 0x08EF4621u,
    0x375A427Au, 0x09E27D52u, 0x4A2A3C2Au, 0x74920302u, 0x3540349Cu, 0x0BF80BB4u,
    0x48304ACCu, 0x768875E4u, 0x493D71BFu, 0x77854E97u, 0x344D0FEFu, 0x0AF530C7u,
    0x21A76E60u, 0x1F1F5148u, 0x5CD71030u, 0x626F2F18u, 0x5DDA2B43u, 0x6362146Bu,
    0x20AA5513u, 0x1E126A3Bu, 0x5FC05DA5u, 0x6178628Du, 0x22B023F5u, 0x1C081CDDu,
    0x23BD1886u, 0x1D0527AEu, 0x5ECD66D6u, 0x607559FEu, 0x5BF4B069u, 0x654C8F41u,
    0x2684CE39u, 0x183CF111u, 0x2789F54Au, 0x1931CA62u, 0x5AF98B1Au, 0x6441B432u,
    0x259383ACu, 0x1B2BBC84u, 0x58E3FDFCu, 0x665BC2D4u, 0x59EEC68Fu, 0x6756F9A7u,
    0x249EB8DFu, 0x1A2687F7u, 0x539D6BF1u, 0x6D2554D9u, 0x2EED15A1u, 0x10552A89u,
    0x2FE02ED2u, 0x115811FAu, 0x52905082u, 0x6C286FAAu, 0x2DFA5834u, 0x1342671Cu,
    0x508A2664u, 0x6E32194Cu, 0x51871D17u, 0x6F3F223Fu, 0x2CF76347u, 0x124F5C6Fu,
    0x29CEB5F8u, 0x17768AD0u, 0x54BECBA8u, 0x6A06F480u, 0x55B3F0DBu, 0x6B0BCFF3u,
    0x28C38E8Bu, 0x167BB1A3u, 0x57A9863Du, 0x6911B915u, 0x2AD9F86Du, 0x1461C745u,
    0x2BD4C31Eu, 0x156CFC36u, 0x56A4BD4Eu, 0x681C8266u,
};
inline uint32_t crcTileTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleTableLocal: reflected CRC table for polynomial 0x128C584B.
static const uint32_t kHandleTableLocal[256] = {
    0x00000000u, 0x0147EC55u, 0x028FD8AAu, 0x03C834FFu, 0x051FB154u, 0x04585D01u,
    0x079069FEu, 0x06D785ABu, 0x0A3F62A8u, 0x0B788EFDu, 0x08B0BA02u, 0x09F75657u,
    0x0F20D3FCu, 0x0E673FA9u, 0x0DAF0B56u, 0x0CE8E703u, 0x147EC550u, 0x15392905u,
    0x16F11DFAu, 0x17B6F1AFu, 0x11617404u, 0x10269851u, 0x13EEACAEu, 0x12A940FBu,
    0x1E41A7F8u, 0x1F064BADu, 0x1CCE7F52u, 0x1D899307u, 0x1B5E16ACu, 0x1A19FAF9u,
    0x19D1CE06u, 0x18962253u, 0x0DE53A37u, 0x0CA2D662u, 0x0F6AE29Du, 0x0E2D0EC8u,
    0x08FA8B63u, 0x09BD6736u, 0x0A7553C9u, 0x0B32BF9Cu, 0x07DA589Fu, 0x069DB4CAu,
    0x05558035u, 0x04126C60u, 0x02C5E9CBu, 0x0382059Eu, 0x004A3161u, 0x010DDD34u,
    0x199BFF67u, 0x18DC1332u, 0x1B1427CDu, 0x1A53CB98u, 0x1C844E33u, 0x1DC3A266u,
    0x1E0B9699u, 0x1F4C7ACCu, 0x13A49DCFu, 0x12E3719Au, 0x112B4565u, 0x106CA930u,
    0x16BB2C9Bu, 0x17FCC0CEu, 0x1434F431u, 0x15731864u, 0x1BCA746Eu, 0x1A8D983Bu,
    0x1945ACC4u, 0x18024091u, 0x1ED5C53Au, 0x1F92296Fu, 0x1C5A1D90u, 0x1D1DF1C5u,
    0x11F516C6u, 0x10B2FA93u, 0x137ACE6Cu, 0x123D2239u, 0x14EAA792u, 0x15AD4BC7u,
    0x16657F38u, 0x1722936Du, 0x0FB4B13Eu, 0x0EF35D6Bu, 0x0D3B6994u, 0x0C7C85C1u,
    0x0AAB006Au, 0x0BECEC3Fu, 0x0824D8C0u, 0x09633495u, 0x058BD396u, 0x04CC3FC3u,
    0x07040B3Cu, 0x0643E769u, 0x009462C2u, 0x01D38E97u, 0x021BBA68u, 0x035C563Du,
    0x162F4E59u, 0x1768A20Cu, 0x14A096F3u, 0x15E77AA6u, 0x1330FF0Du, 0x12771358u,
    0x11BF27A7u, 0x10F8CBF2u, 0x1C102CF1u, 0x1D57C0A4u, 0x1E9FF45Bu, 0x1FD8180Eu,
    0x190F9DA5u, 0x184871F0u, 0x1B80450Fu, 0x1AC7A95Au, 0x02518B09u, 0x0316675Cu,
    0x00DE53A3u, 0x0199BFF6u, 0x074E3A5Du, 0x0609D608u, 0x05C1E2F7u, 0x04860EA2u,
    0x086EE9A1u, 0x092905F4u, 0x0AE1310Bu, 0x0BA6DD5Eu, 0x0D7158F5u, 0x0C36B4A0u,
    0x0FFE805Fu, 0x0EB96C0Au, 0x128C584Bu, 0x13CBB41Eu, 0x100380E1u, 0x11446CB4u,
    0x1793E91Fu, 0x16D4054Au, 0x151C31B5u, 0x145BDDE0u, 0x18B33AE3u, 0x19F4D6B6u,
    0x1A3CE249u, 0x1B7B0E1Cu, 0x1DAC8BB7u, 0x1CEB67E2u, 0x1F23531Du, 0x1E64BF48u,
    0x06F29D1Bu, 0x07B5714Eu, 0x047D45B1u, 0x053AA9E4u, 0x03ED2C4Fu, 0x02AAC01Au,
    0x0162F4E5u, 0x002518B0u, 0x0CCDFFB3u, 0x0D8A13E6u, 0x0E422719u, 0x0F05CB4Cu,
    0x09D24EE7u, 0x0895A2B2u, 0x0B5D964Du, 0x0A1A7A18u, 0x1F69627Cu, 0x1E2E8E29u,
    0x1DE6BAD6u, 0x1CA15683u, 0x1A76D328u, 0x1B313F7Du, 0x18F90B82u, 0x19BEE7D7u,
    0x155600D4u, 0x1411EC81u, 0x17D9D87Eu, 0x169E342Bu, 0x1049B180u, 0x110E5DD5u,
    0x12C6692Au, 0x1381857Fu, 0x0B17A72Cu, 0x0A504B79u, 0x09987F86u, 0x08DF93D3u,
    0x0E081678u, 0x0F4FFA2Du, 0x0C87CED2u, 0x0DC02287u, 0x0128C584u, 0x006F29D1u,
    0x03A71D2Eu, 0x02E0F17Bu, 0x043774D0u, 0x05709885u, 0x06B8AC7Au, 0x07FF402Fu,
    0x09462C25u, 0x0801C070u, 0x0BC9F48Fu, 0x0A8E18DAu, 0x0C599D71u, 0x0D1E7124u,
    0x0ED645DBu, 0x0F91A98Eu, 0x03794E8Du, 0x023EA2D8u, 0x01F69627u, 0x00B17A72u,
    0x0666FFD9u, 0x0721138Cu, 0x04E92773u, 0x05AECB26u, 0x1D38E975u, 0x1C7F0520u,
    0x1FB731DFu, 0x1EF0DD8Au, 0x18275821u, 0x1960B474u, 0x1AA8808Bu, 0x1BEF6CDEu,
    0x17078BDDu, 0x16406788u, 0x15885377u, 0x14CFBF22u, 0x12183A89u, 0x135FD6DCu,
    0x1097E223u, 0x11D00E76u, 0x04A31612u, 0x05E4FA47u, 0x062CCEB8u, 0x076B22EDu,
    0x01BCA746u, 0x00FB4B13u, 0x03337FECu, 0x027493B9u, 0x0E9C74BAu, 0x0FDB98EFu,
    0x0C13AC10u, 0x0D544045u, 0x0B83C5EEu, 0x0AC429BBu, 0x090C1D44u, 0x084BF111u,
    0x10DDD342u, 0x119A3F17u, 0x12520BE8u, 0x1315E7BDu, 0x15C26216u, 0x14858E43u,
    0x174DBABCu, 0x160A56E9u, 0x1AE2B1EAu, 0x1BA55DBFu, 0x186D6940u, 0x192A8515u,
    0x1FFD00BEu, 0x1EBAECEBu, 0x1D72D814u, 0x1C353441u,
};
inline uint32_t crcHandleTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
