// src/net/schema/handle_arena_01ab.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <array>
#include <cstring>
#include <memory>
#include <thread>
#include <cmath>
#include "ath/audio/contact_window_0a2f.h"

namespace ath::net {

static constexpr const char* kBuild_01ab = "41.30-beta";

// SpanTable: reflected CRC table for polynomial 0xE3719AB9.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x7ADF7D7Du, 0xF5BEFAFAu, 0x8F618787u, 0x2D9EC087u, 0x5741BDFAu,
    0xD8203A7Du, 0xA2FF4700u, 0x5B3D810Eu, 0x21E2FC73u, 0xAE837BF4u, 0xD45C0689u,
    0x76A34189u, 0x0C7C3CF4u, 0x831DBB73u, 0xF9C2C60Eu, 0xB67B021Cu, 0xCCA47F61u,
    0x43C5F8E6u, 0x391A859Bu, 0x9BE5C29Bu, 0xE13ABFE6u, 0x6E5B3861u, 0x1484451Cu,
    0xED468312u, 0x9799FE6Fu, 0x18F879E8u, 0x62270495u, 0xC0D84395u, 0xBA073EE8u,
    0x3566B96Fu, 0x4FB9C412u, 0xAA15314Bu, 0xD0CA4C36u, 0x5FABCBB1u, 0x2574B6CCu,
    0x878BF1CCu, 0xFD548CB1u, 0x72350B36u, 0x08EA764Bu, 0xF128B045u, 0x8BF7CD38u,
    0x04964ABFu, 0x7E4937C2u, 0xDCB670C2u, 0xA6690DBFu, 0x29088A38u, 0x53D7F745u,
    0x1C6E3357u, 0x66B14E2Au, 0xE9D0C9ADu, 0x930FB4D0u, 0x31F0F3D0u, 0x4B2F8EADu,
    0xC44E092Au, 0xBE917457u, 0x4753B259u, 0x3D8CCF24u, 0xB2ED48A3u, 0xC83235DEu,
    0x6ACD72DEu, 0x10120FA3u, 0x9F738824u, 0xE5ACF559u, 0x92C957E5u, 0xE8162A98u,
    0x6777AD1Fu, 0x1DA8D062u, 0xBF579762u, 0xC588EA1Fu, 0x4AE96D98u, 0x303610E5u,
    0xC9F4D6EBu, 0xB32BAB96u, 0x3C4A2C11u, 0x4695516Cu, 0xE46A166Cu, 0x9EB56B11u,
    0x11D4EC96u, 0x6B0B91EBu, 0x24B255F9u, 0x5E6D2884u, 0xD10CAF03u, 0xABD3D27Eu,
    0x092C957Eu, 0x73F3E803u, 0xFC926F84u, 0x864D12F9u, 0x7F8FD4F7u, 0x0550A98Au,
    0x8A312E0Du, 0xF0EE5370u, 0x52111470u, 0x28CE690Du, 0xA7AFEE8Au, 0xDD7093F7u,
    0x38DC66AEu, 0x42031BD3u, 0xCD629C54u, 0xB7BDE129u, 0x1542A629u, 0x6F9DDB54u,
    0xE0FC5CD3u, 0x9A2321AEu, 0x63E1E7A0u, 0x193E9ADDu, 0x965F1D5Au, 0xEC806027u,
    0x4E7F2727u, 0x34A05A5Au, 0xBBC1DDDDu, 0xC11EA0A0u, 0x8EA764B2u, 0xF47819CFu,
    0x7B199E48u, 0x01C6E335u, 0xA339A435u, 0xD9E6D948u, 0x56875ECFu, 0x2C5823B2u,
    0xD59AE5BCu, 0xAF4598C1u, 0x20241F46u, 0x5AFB623Bu, 0xF804253Bu, 0x82DB5846u,
    0x0DBADFC1u, 0x7765A2BCu, 0xE3719AB9u, 0x99AEE7C4u, 0x16CF6043u, 0x6C101D3Eu,
    0xCEEF5A3Eu, 0xB4302743u, 0x3B51A0C4u, 0x418EDDB9u, 0xB84C1BB7u, 0xC29366CAu,
    0x4DF2E14Du, 0x372D9C30u, 0x95D2DB30u, 0xEF0DA64Du, 0x606C21CAu, 0x1AB35CB7u,
    0x550A98A5u, 0x2FD5E5D8u, 0xA0B4625Fu, 0xDA6B1F22u, 0x78945822u, 0x024B255Fu,
    0x8D2AA2D8u, 0xF7F5DFA5u, 0x0E3719ABu, 0x74E864D6u, 0xFB89E351u, 0x81569E2Cu,
    0x23A9D92Cu, 0x5976A451u, 0xD61723D6u, 0xACC85EABu, 0x4964ABF2u, 0x33BBD68Fu,
    0xBCDA5108u, 0xC6052C75u, 0x64FA6B75u, 0x1E251608u, 0x9144918Fu, 0xEB9BECF2u,
    0x12592AFCu, 0x68865781u, 0xE7E7D006u, 0x9D38AD7Bu, 0x3FC7EA7Bu, 0x45189706u,
    0xCA791081u, 0xB0A66DFCu, 0xFF1FA9EEu, 0x85C0D493u, 0x0AA15314u, 0x707E2E69u,
    0xD2816969u, 0xA85E1414u, 0x273F9393u, 0x5DE0EEEEu, 0xA42228E0u, 0xDEFD559Du,
    0x519CD21Au, 0x2B43AF67u, 0x89BCE867u, 0xF363951Au, 0x7C02129Du, 0x06DD6FE0u,
    0x71B8CD5Cu, 0x0B67B021u, 0x840637A6u, 0xFED94ADBu, 0x5C260DDBu, 0x26F970A6u,
    0xA998F721u, 0xD3478A5Cu, 0x2A854C52u, 0x505A312Fu, 0xDF3BB6A8u, 0xA5E4CBD5u,
    0x071B8CD5u, 0x7DC4F1A8u, 0xF2A5762Fu, 0x887A0B52u, 0xC7C3CF40u, 0xBD1CB23Du,
    0x327D35BAu, 0x48A248C7u, 0xEA5D0FC7u, 0x908272BAu, 0x1FE3F53Du, 0x653C8840u,
    0x9CFE4E4Eu, 0xE6213333u, 0x6940B4B4u, 0x139FC9C9u, 0xB1608EC9u, 0xCBBFF3B4u,
    0x44DE7433u, 0x3E01094Eu, 0xDBADFC17u, 0xA172816Au, 0x2E1306EDu, 0x54CC7B90u,
    0xF6333C90u, 0x8CEC41EDu, 0x038DC66Au, 0x7952BB17u, 0x80907D19u, 0xFA4F0064u,
    0x752E87E3u, 0x0FF1FA9Eu, 0xAD0EBD9Eu, 0xD7D1C0E3u, 0x58B04764u, 0x226F3A19u,
    0x6DD6FE0Bu, 0x17098376u, 0x986804F1u, 0xE2B7798Cu, 0x40483E8Cu, 0x3A9743F1u,
    0xB5F6C476u, 0xCF29B90Bu, 0x36EB7F05u, 0x4C340278u, 0xC35585FFu, 0xB98AF882u,
    0x1B75BF82u, 0x61AAC2FFu, 0xEECB4578u, 0x94143805u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class CellStateLinear : uint16_t {
    Static = 0,
    Sequenced = 4,
    Shared = 2,
    Queued = 6,
    Closed = 5,
    Unique = 7,
    Kinematic = 8,
    Pending = 28,
    Acked = 9,
    Ducked = 10,
    Culled = 11,
    Late = 12,
    Ready = 13,
    Corrected = 14,
    OneShot = 15,
    Occluded = 60,
    Idle = 32,
    Dirty = 68,
    Open = 36,
    Sleeping = 76,
    Resident = 20,
    Duplicate = 42,
    Draining = 22,
    Sensor = 46,
    Authoritative = 96,
    Active = 25,
    Staged = 104,
    Evicted = 27,
    Lost = 29,
    Interpolated = 116,
    Retired = 120,
    Locked = 62,
    None = 128,
    Awake = 66,
    Trigger = 69
};
inline const char* toString(CellStateLinear v) {
    switch (v) {
        case CellStateLinear::Static: return "Static";
        case CellStateLinear::Sequenced: return "Sequenced";
        case CellStateLinear::Shared: return "Shared";
        case CellStateLinear::Queued: return "Queued";
        case CellStateLinear::Closed: return "Closed";
        case CellStateLinear::Unique: return "Unique";
        case CellStateLinear::Kinematic: return "Kinematic";
        case CellStateLinear::Pending: return "Pending";
        case CellStateLinear::Acked: return "Acked";
        case CellStateLinear::Ducked: return "Ducked";
        case CellStateLinear::Culled: return "Culled";
        case CellStateLinear::Late: return "Late";
        case CellStateLinear::Ready: return "Ready";
        case CellStateLinear::Corrected: return "Corrected";
        case CellStateLinear::OneShot: return "OneShot";
        case CellStateLinear::Occluded: return "Occluded";
        case CellStateLinear::Idle: return "Idle";
        case CellStateLinear::Dirty: return "Dirty";
        case CellStateLinear::Open: return "Open";
        case CellStateLinear::Sleeping: return "Sleeping";
        case CellStateLinear::Resident: return "Resident";
        case CellStateLinear::Duplicate: return "Duplicate";
        case CellStateLinear::Draining: return "Draining";
        case CellStateLinear::Sensor: return "Sensor";
        case CellStateLinear::Authoritative: return "Authoritative";
        case CellStateLinear::Active: return "Active";
        case CellStateLinear::Staged: return "Staged";
        case CellStateLinear::Evicted: return "Evicted";
        case CellStateLinear::Lost: return "Lost";
        case CellStateLinear::Interpolated: return "Interpolated";
        case CellStateLinear::Retired: return "Retired";
        case CellStateLinear::Locked: return "Locked";
        case CellStateLinear::None: return "None";
        case CellStateLinear::Awake: return "Awake";
        case CellStateLinear::Trigger: return "Trigger";
    }
    return "?";
}

class ContactWriter {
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
class EntryReader {
public:
    EntryReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleRecord {
    float velZ{};
    float velX{};
    float posX{};
    int32_t score{};
    float posY{};
};
inline void write(ContactWriter& w, const HandleRecord& s) {
    w.writeVarint(0x33CB);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
}
inline bool read(EntryReader& r, HandleRecord& s) {
    if (r.readVarint() != 0x33CBu) return false;
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.score = static_cast<int32_t>(r.readBits(16));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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

// EpochTable: reflected CRC table for polynomial 0x6255EFB7.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x5E7859FBu, 0x785B6C99u, 0x26233562u, 0x341D065Du, 0x6A655FA6u,
    0x4C466AC4u, 0x123E333Fu, 0x683A0CBAu, 0x36425541u, 0x10616023u, 0x4E1939D8u,
    0x5C270AE7u, 0x025F531Cu, 0x247C667Eu, 0x7A043F85u, 0x14DFC61Bu, 0x4AA79FE0u,
    0x6C84AA82u, 0x32FCF379u, 0x20C2C046u, 0x7EBA99BDu, 0x5899ACDFu, 0x06E1F524u,
    0x7CE5CAA1u, 0x229D935Au, 0x04BEA638u, 0x5AC6FFC3u, 0x48F8CCFCu, 0x16809507u,
    0x30A3A065u, 0x6EDBF99Eu, 0x29BF8C36u, 0x77C7D5CDu, 0x51E4E0AFu, 0x0F9CB954u,
    0x1DA28A6Bu, 0x43DAD390u, 0x65F9E6F2u, 0x3B81BF09u, 0x4185808Cu, 0x1FFDD977u,
    0x39DEEC15u, 0x67A6B5EEu, 0x759886D1u, 0x2BE0DF2Au, 0x0DC3EA48u, 0x53BBB3B3u,
    0x3D604A2Du, 0x631813D6u, 0x453B26B4u, 0x1B437F4Fu, 0x097D4C70u, 0x5705158Bu,
    0x712620E9u, 0x2F5E7912u, 0x555A4697u, 0x0B221F6Cu, 0x2D012A0Eu, 0x737973F5u,
    0x614740CAu, 0x3F3F1931u, 0x191C2C53u, 0x476475A8u, 0x537F186Cu, 0x0D074197u,
    0x2B2474F5u, 0x755C2D0Eu, 0x67621E31u, 0x391A47CAu, 0x1F3972A8u, 0x41412B53u,
    0x3B4514D6u, 0x653D4D2Du, 0x431E784Fu, 0x1D6621B4u, 0x0F58128Bu, 0x51204B70u,
    0x77037E12u, 0x297B27E9u, 0x47A0DE77u, 0x19D8878Cu, 0x3FFBB2EEu, 0x6183EB15u,
    0x73BDD82Au, 0x2DC581D1u, 0x0BE6B4B3u, 0x559EED48u, 0x2F9AD2CDu, 0x71E28B36u,
    0x57C1BE54u, 0x09B9E7AFu, 0x1B87D490u, 0x45FF8D6Bu, 0x63DCB809u, 0x3DA4E1F2u,
    0x7AC0945Au, 0x24B8CDA1u, 0x029BF8C3u, 0x5CE3A138u, 0x4EDD9207u, 0x10A5CBFCu,
    0x3686FE9Eu, 0x68FEA765u, 0x12FA98E0u, 0x4C82C11Bu, 0x6AA1F479u, 0x34D9AD82u,
    0x26E79EBDu, 0x789FC746u, 0x5EBCF224u, 0x00C4ABDFu, 0x6E1F5241u, 0x30670BBAu,
    0x16443ED8u, 0x483C6723u, 0x5A02541Cu, 0x047A0DE7u, 0x22593885u, 0x7C21617Eu,
    0x06255EFBu, 0x585D0700u, 0x7E7E3262u, 0x20066B99u, 0x323858A6u, 0x6C40015Du,
    0x4A63343Fu, 0x141B6DC4u, 0x6255EFB7u, 0x3C2DB64Cu, 0x1A0E832Eu, 0x4476DAD5u,
    0x5648E9EAu, 0x0830B011u, 0x2E138573u, 0x706BDC88u, 0x0A6FE30Du, 0x5417BAF6u,
    0x72348F94u, 0x2C4CD66Fu, 0x3E72E550u, 0x600ABCABu, 0x462989C9u, 0x1851D032u,
    0x768A29ACu, 0x28F27057u, 0x0ED14535u, 0x50A91CCEu, 0x42972FF1u, 0x1CEF760Au,
    0x3ACC4368u, 0x64B41A93u, 0x1EB02516u, 0x40C87CEDu, 0x66EB498Fu, 0x38931074u,
    0x2AAD234Bu, 0x74D57AB0u, 0x52F64FD2u, 0x0C8E1629u, 0x4BEA6381u, 0x15923A7Au,
    0x33B10F18u, 0x6DC956E3u, 0x7FF765DCu, 0x218F3C27u, 0x07AC0945u, 0x59D450BEu,
    0x23D06F3Bu, 0x7DA836C0u, 0x5B8B03A2u, 0x05F35A59u, 0x17CD6966u, 0x49B5309Du,
    0x6F9605FFu, 0x31EE5C04u, 0x5F35A59Au, 0x014DFC61u, 0x276EC903u, 0x791690F8u,
    0x6B28A3C7u, 0x3550FA3Cu, 0x1373CF5Eu, 0x4D0B96A5u, 0x370FA920u, 0x6977F0DBu,
    0x4F54C5B9u, 0x112C9C42u, 0x0312AF7Du, 0x5D6AF686u, 0x7B49C3E4u, 0x25319A1Fu,
    0x312AF7DBu, 0x6F52AE20u, 0x49719B42u, 0x1709C2B9u, 0x0537F186u, 0x5B4FA87Du,
    0x7D6C9D1Fu, 0x2314C4E4u, 0x5910FB61u, 0x0768A29Au, 0x214B97F8u, 0x7F33CE03u,
    0x6D0DFD3Cu, 0x3375A4C7u, 0x155691A5u, 0x4B2EC85Eu, 0x25F531C0u, 0x7B8D683Bu,
    0x5DAE5D59u, 0x03D604A2u, 0x11E8379Du, 0x4F906E66u, 0x69B35B04u, 0x37CB02FFu,
    0x4DCF3D7Au, 0x13B76481u, 0x359451E3u, 0x6BEC0818u, 0x79D23B27u, 0x27AA62DCu,
    0x018957BEu, 0x5FF10E45u, 0x18957BEDu, 0x46ED2216u, 0x60CE1774u, 0x3EB64E8Fu,
    0x2C887DB0u, 0x72F0244Bu, 0x54D31129u, 0x0AAB48D2u, 0x70AF7757u, 0x2ED72EACu,
    0x08F41BCEu, 0x568C4235u, 0x44B2710Au, 0x1ACA28F1u, 0x3CE91D93u, 0x62914468u,
    0x0C4ABDF6u, 0x5232E40Du, 0x7411D16Fu, 0x2A698894u, 0x3857BBABu, 0x662FE250u,
    0x400CD732u, 0x1E748EC9u, 0x6470B14Cu, 0x3A08E8B7u, 0x1C2BDDD5u, 0x4253842Eu,
    0x506DB711u, 0x0E15EEEAu, 0x2836DB88u, 0x764E8273u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketTable: reflected CRC table for polynomial 0x73306399.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x0580246Cu, 0x0B0048D8u, 0x0E806CB4u, 0x160091B0u, 0x1380B5DCu,
    0x1D00D968u, 0x1880FD04u, 0x2C012360u, 0x2981070Cu, 0x27016BB8u, 0x22814FD4u,
    0x3A01B2D0u, 0x3F8196BCu, 0x3101FA08u, 0x3481DE64u, 0x580246C0u, 0x5D8262ACu,
    0x53020E18u, 0x56822A74u, 0x4E02D770u, 0x4B82F31Cu, 0x45029FA8u, 0x4082BBC4u,
    0x740365A0u, 0x718341CCu, 0x7F032D78u, 0x7A830914u, 0x6203F410u, 0x6783D07Cu,
    0x6903BCC8u, 0x6C8398A4u, 0x56644AB3u, 0x53E46EDFu, 0x5D64026Bu, 0x58E42607u,
    0x4064DB03u, 0x45E4FF6Fu, 0x4B6493DBu, 0x4EE4B7B7u, 0x7A6569D3u, 0x7FE54DBFu,
    0x7165210Bu, 0x74E50567u, 0x6C65F863u, 0x69E5DC0Fu, 0x6765B0BBu, 0x62E594D7u,
    0x0E660C73u, 0x0BE6281Fu, 0x056644ABu, 0x00E660C7u, 0x18669DC3u, 0x1DE6B9AFu,
    0x1366D51Bu, 0x16E6F177u, 0x22672F13u, 0x27E70B7Fu, 0x296767CBu, 0x2CE743A7u,
    0x3467BEA3u, 0x31E79ACFu, 0x3F67F67Bu, 0x3AE7D217u, 0x4AA85255u, 0x4F287639u,
    0x41A81A8Du, 0x44283EE1u, 0x5CA8C3E5u, 0x5928E789u, 0x57A88B3Du, 0x5228AF51u,
    0x66A97135u, 0x63295559u, 0x6DA939EDu, 0x68291D81u, 0x70A9E085u, 0x7529C4E9u,
    0x7BA9A85Du, 0x7E298C31u, 0x12AA1495u, 0x172A30F9u, 0x19AA5C4Du, 0x1C2A7821u,
    0x04AA8525u, 0x012AA149u, 0x0FAACDFDu, 0x0A2AE991u, 0x3EAB37F5u, 0x3B2B1399u,
    0x35AB7F2Du, 0x302B5B41u, 0x28ABA645u, 0x2D2B8229u, 0x23ABEE9Du, 0x262BCAF1u,
    0x1CCC18E6u, 0x194C3C8Au, 0x17CC503Eu, 0x124C7452u, 0x0ACC8956u, 0x0F4CAD3Au,
    0x01CCC18Eu, 0x044CE5E2u, 0x30CD3B86u, 0x354D1FEAu, 0x3BCD735Eu, 0x3E4D5732u,
    0x26CDAA36u, 0x234D8E5Au, 0x2DCDE2EEu, 0x284DC682u, 0x44CE5E26u, 0x414E7A4Au,
    0x4FCE16FEu, 0x4A4E3292u, 0x52CECF96u, 0x574EEBFAu, 0x59CE874Eu, 0x5C4EA322u,
    0x68CF7D46u, 0x6D4F592Au, 0x63CF359Eu, 0x664F11F2u, 0x7ECFECF6u, 0x7B4FC89Au,
    0x75CFA42Eu, 0x704F8042u, 0x73306399u, 0x76B047F5u, 0x78302B41u, 0x7DB00F2Du,
    0x6530F229u, 0x60B0D645u, 0x6E30BAF1u, 0x6BB09E9Du, 0x5F3140F9u, 0x5AB16495u,
    0x54310821u, 0x51B12C4Du, 0x4931D149u, 0x4CB1F525u, 0x42319991u, 0x47B1BDFDu,
    0x2B322559u, 0x2EB20135u, 0x20326D81u, 0x25B249EDu, 0x3D32B4E9u, 0x38B29085u,
    0x3632FC31u, 0x33B2D85Du, 0x07330639u, 0x02B32255u, 0x0C334EE1u, 0x09B36A8Du,
    0x11339789u, 0x14B3B3E5u, 0x1A33DF51u, 0x1FB3FB3Du, 0x2554292Au, 0x20D40D46u,
    0x2E5461F2u, 0x2BD4459Eu, 0x3354B89Au, 0x36D49CF6u, 0x3854F042u, 0x3DD4D42Eu,
    0x09550A4Au, 0x0CD52E26u, 0x02554292u, 0x07D566FEu, 0x1F559BFAu, 0x1AD5BF96u,
    0x1455D322u, 0x11D5F74Eu, 0x7D566FEAu, 0x78D64B86u, 0x76562732u, 0x73D6035Eu,
    0x6B56FE5Au, 0x6ED6DA36u, 0x6056B682u, 0x65D692EEu, 0x51574C8Au, 0x54D768E6u,
    0x5A570452u, 0x5FD7203Eu, 0x4757DD3Au, 0x42D7F956u, 0x4C5795E2u, 0x49D7B18Eu,
    0x399831CCu, 0x3C1815A0u, 0x32987914u, 0x37185D78u, 0x2F98A07Cu, 0x2A188410u,
    0x2498E8A4u, 0x2118CCC8u, 0x159912ACu, 0x101936C0u, 0x1E995A74u, 0x1B197E18u,
    0x0399831Cu, 0x0619A770u, 0x0899CBC4u, 0x0D19EFA8u, 0x619A770Cu, 0x641A5360u,
    0x6A9A3FD4u, 0x6F1A1BB8u, 0x779AE6BCu, 0x721AC2D0u, 0x7C9AAE64u, 0x791A8A08u,
    0x4D9B546Cu, 0x481B7000u, 0x469B1CB4u, 0x431B38D8u, 0x5B9BC5DCu, 0x5E1BE1B0u,
    0x509B8D04u, 0x551BA968u, 0x6FFC7B7Fu, 0x6A7C5F13u, 0x64FC33A7u, 0x617C17CBu,
    0x79FCEACFu, 0x7C7CCEA3u, 0x72FCA217u, 0x777C867Bu, 0x43FD581Fu, 0x467D7C73u,
    0x48FD10C7u, 0x4D7D34ABu, 0x55FDC9AFu, 0x507DEDC3u, 0x5EFD8177u, 0x5B7DA51Bu,
    0x37FE3DBFu, 0x327E19D3u, 0x3CFE7567u, 0x397E510Bu, 0x21FEAC0Fu, 0x247E8863u,
    0x2AFEE4D7u, 0x2F7EC0BBu, 0x1BFF1EDFu, 0x1E7F3AB3u, 0x10FF5607u, 0x157F726Bu,
    0x0DFF8F6Fu, 0x087FAB03u, 0x06FFC7B7u, 0x037FE3DBu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotTable: reflected CRC table for polynomial 0x5D7E13F5.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x6C15A87Bu, 0x62D7771Du, 0x0EC2DF66u, 0x7F52C9D1u, 0x134761AAu,
    0x1D85BECCu, 0x719016B7u, 0x4459B449u, 0x284C1C32u, 0x268EC354u, 0x4A9B6B2Fu,
    0x3B0B7D98u, 0x571ED5E3u, 0x59DC0A85u, 0x35C9A2FEu, 0x324F4F79u, 0x5E5AE702u,
    0x50983864u, 0x3C8D901Fu, 0x4D1D86A8u, 0x21082ED3u, 0x2FCAF1B5u, 0x43DF59CEu,
    0x7616FB30u, 0x1A03534Bu, 0x14C18C2Du, 0x78D42456u, 0x094432E1u, 0x65519A9Au,
    0x6B9345FCu, 0x0786ED87u, 0x649E9EF2u, 0x088B3689u, 0x0649E9EFu, 0x6A5C4194u,
    0x1BCC5723u, 0x77D9FF58u, 0x791B203Eu, 0x150E8845u, 0x20C72ABBu, 0x4CD282C0u,
    0x42105DA6u, 0x2E05F5DDu, 0x5F95E36Au, 0x33804B11u, 0x3D429477u, 0x51573C0Cu,
    0x56D1D18Bu, 0x3AC479F0u, 0x3406A696u, 0x58130EEDu, 0x2983185Au, 0x4596B021u,
    0x4B546F47u, 0x2741C73Cu, 0x128865C2u, 0x7E9DCDB9u, 0x705F12DFu, 0x1C4ABAA4u,
    0x6DDAAC13u, 0x01CF0468u, 0x0F0DDB0Eu, 0x63187375u, 0x73C11A0Fu, 0x1FD4B274u,
    0x11166D12u, 0x7D03C569u, 0x0C93D3DEu, 0x60867BA5u, 0x6E44A4C3u, 0x02510CB8u,
    0x3798AE46u, 0x5B8D063Du, 0x554FD95Bu, 0x395A7120u, 0x48CA6797u, 0x24DFCFECu,
    0x2A1D108Au, 0x4608B8F1u, 0x418E5576u, 0x2D9BFD0Du, 0x2359226Bu, 0x4F4C8A10u,
    0x3EDC9CA7u, 0x52C934DCu, 0x5C0BEBBAu, 0x301E43C1u, 0x05D7E13Fu, 0x69C24944u,
    0x67009622u, 0x0B153E59u, 0x7A8528EEu, 0x16908095u, 0x18525FF3u, 0x7447F788u,
    0x175F84FDu, 0x7B4A2C86u, 0x7588F3E0u, 0x199D5B9Bu, 0x680D4D2Cu, 0x0418E557u,
    0x0ADA3A31u, 0x66CF924Au, 0x530630B4u, 0x3F1398CFu, 0x31D147A9u, 0x5DC4EFD2u,
    0x2C54F965u, 0x4041511Eu, 0x4E838E78u, 0x22962603u, 0x2510CB84u, 0x490563FFu,
    0x47C7BC99u, 0x2BD214E2u, 0x5A420255u, 0x3657AA2Eu, 0x38957548u, 0x5480DD33u,
    0x61497FCDu, 0x0D5CD7B6u, 0x039E08D0u, 0x6F8BA0ABu, 0x1E1BB61Cu, 0x720E1E67u,
    0x7CCCC101u, 0x10D9697Au, 0x5D7E13F5u, 0x316BBB8Eu, 0x3FA964E8u, 0x53BCCC93u,
    0x222CDA24u, 0x4E39725Fu, 0x40FBAD39u, 0x2CEE0542u, 0x1927A7BCu, 0x75320FC7u,
    0x7BF0D0A1u, 0x17E578DAu, 0x66756E6Du, 0x0A60C616u, 0x04A21970u, 0x68B7B10Bu,
    0x6F315C8Cu, 0x0324F4F7u, 0x0DE62B91u, 0x61F383EAu, 0x1063955Du, 0x7C763D26u,
    0x72B4E240u, 0x1EA14A3Bu, 0x2B68E8C5u, 0x477D40BEu, 0x49BF9FD8u, 0x25AA37A3u,
    0x543A2114u, 0x382F896Fu, 0x36ED5609u, 0x5AF8FE72u, 0x39E08D07u, 0x55F5257Cu,
    0x5B37FA1Au, 0x37225261u, 0x46B244D6u, 0x2AA7ECADu, 0x246533CBu, 0x48709BB0u,
    0x7DB9394Eu, 0x11AC9135u, 0x1F6E4E53u, 0x737BE628u, 0x02EBF09Fu, 0x6EFE58E4u,
    0x603C8782u, 0x0C292FF9u, 0x0BAFC27Eu, 0x67BA6A05u, 0x6978B563u, 0x056D1D18u,
    0x74FD0BAFu, 0x18E8A3D4u, 0x162A7CB2u, 0x7A3FD4C9u, 0x4FF67637u, 0x23E3DE4Cu,
    0x2D21012Au, 0x4134A951u, 0x30A4BFE6u, 0x5CB1179Du, 0x5273C8FBu, 0x3E666080u,
    0x2EBF09FAu, 0x42AAA181u, 0x4C687EE7u, 0x207DD69Cu, 0x51EDC02Bu, 0x3DF86850u,
    0x333AB736u, 0x5F2F1F4Du, 0x6AE6BDB3u, 0x06F315C8u, 0x0831CAAEu, 0x642462D5u,
    0x15B47462u, 0x79A1DC19u, 0x7763037Fu, 0x1B76AB04u, 0x1CF04683u, 0x70E5EEF8u,
    0x7E27319Eu, 0x123299E5u, 0x63A28F52u, 0x0FB72729u, 0x0175F84Fu, 0x6D605034u,
    0x58A9F2CAu, 0x34BC5AB1u, 0x3A7E85D7u, 0x566B2DACu, 0x27FB3B1Bu, 0x4BEE9360u,
    0x452C4C06u, 0x2939E47Du, 0x4A219708u, 0x26343F73u, 0x28F6E015u, 0x44E3486Eu,
    0x35735ED9u, 0x5966F6A2u, 0x57A429C4u, 0x3BB181BFu, 0x0E782341u, 0x626D8B3Au,
    0x6CAF545Cu, 0x00BAFC27u, 0x712AEA90u, 0x1D3F42EBu, 0x13FD9D8Du, 0x7FE835F6u,
    0x786ED871u, 0x147B700Au, 0x1AB9AF6Cu, 0x76AC0717u, 0x073C11A0u, 0x6B29B9DBu,
    0x65EB66BDu, 0x09FECEC6u, 0x3C376C38u, 0x5022C443u, 0x5EE01B25u, 0x32F5B35Eu,
    0x4365A5E9u, 0x2F700D92u, 0x21B2D2F4u, 0x4DA77A8Fu,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class SlotWriterLinear {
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
class PixelReader {
public:
    PixelReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileRecord {
    float posZ{};
    int32_t flags{};
    int32_t score{};
    uint32_t ping{};
    float velZ{};
    float yaw{};
    uint8_t stance{};
};
inline void write(SlotWriterLinear& w, const TileRecord& s) {
    w.writeVarint(0x1B27);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
}
inline bool read(PixelReader& r, TileRecord& s) {
    if (r.readVarint() != 0x1B27u) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.score = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

class FrameWriter {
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
class BatchReaderOrdered {
public:
    BatchReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TokenRecord {
    int32_t score{};
    int32_t state{};
    uint32_t health{};
    uint16_t lod{};
    uint32_t flags{};
    float yaw{};
    float velX{};
};
inline void write(FrameWriter& w, const TokenRecord& s) {
    w.writeVarint(0x612C);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
}
inline bool read(BatchReaderOrdered& r, TokenRecord& s) {
    if (r.readVarint() != 0x612Cu) return false;
    s.score = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<int32_t>(r.readBits(32));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

enum class HandleKind : uint16_t {
    Muted = 0,
    Culled = 1,
    Streaming = 4,
    Idle = 6,
    Faded = 8,
    Occluded = 5,
    Queued = 12,
    Resolved = 28,
    Duplicate = 16,
    Visible = 9,
    Sensor = 20,
    Ready = 11,
    Staged = 24,
    Sleeping = 52,
    Lost = 14,
    None = 15,
    Clean = 17,
    Dynamic = 18,
    Evicted = 72,
    OneShot = 76,
    Resident = 40,
    Pending = 21,
    Ordered = 22,
    Kinematic = 46,
    Closed = 25,
    Trigger = 50,
    Stalled = 26
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Muted: return "Muted";
        case HandleKind::Culled: return "Culled";
        case HandleKind::Streaming: return "Streaming";
        case HandleKind::Idle: return "Idle";
        case HandleKind::Faded: return "Faded";
        case HandleKind::Occluded: return "Occluded";
        case HandleKind::Queued: return "Queued";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Duplicate: return "Duplicate";
        case HandleKind::Visible: return "Visible";
        case HandleKind::Sensor: return "Sensor";
        case HandleKind::Ready: return "Ready";
        case HandleKind::Staged: return "Staged";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Lost: return "Lost";
        case HandleKind::None: return "None";
        case HandleKind::Clean: return "Clean";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Evicted: return "Evicted";
        case HandleKind::OneShot: return "OneShot";
        case HandleKind::Resident: return "Resident";
        case HandleKind::Pending: return "Pending";
        case HandleKind::Ordered: return "Ordered";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Trigger: return "Trigger";
        case HandleKind::Stalled: return "Stalled";
    }
    return "?";
}

class ChunkWriter {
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
class ShardReader {
public:
    ShardReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryRecordPacked {
    float posY{};
    uint8_t ammo{};
    uint16_t state{};
    float pitch{};
    float yaw{};
};
inline void write(ChunkWriter& w, const EntryRecordPacked& s) {
    w.writeVarint(0x8C62);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
}
inline bool read(ShardReader& r, EntryRecordPacked& s) {
    if (r.readVarint() != 0x8C62u) return false;
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

class BoneWriterShared {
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
class TileReaderStable {
public:
    TileReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateShared {
    uint8_t ammo{};
    int32_t armor{};
    int32_t seq{};
    int32_t anim{};
    uint16_t tick{};
    float velZ{};
    uint64_t state{};
    uint32_t weapon{};
    uint16_t score{};
};
inline void write(BoneWriterShared& w, const FrameStateShared& s) {
    w.writeVarint(0x48A1);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
}
inline bool read(TileReaderStable& r, FrameStateShared& s) {
    if (r.readVarint() != 0x48A1u) return false;
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.armor = static_cast<int32_t>(r.readBits(16));
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    s.score = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

class BoneWriter {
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
class SlotReaderLocal {
public:
    SlotReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanMsg {
    float velX{};
    uint16_t stance{};
    uint8_t entityId{};
    float velZ{};
    uint32_t ammo{};
    uint32_t seq{};
    uint32_t weapon{};
    uint32_t state{};
};
inline void write(BoneWriter& w, const SpanMsg& s) {
    w.writeVarint(0x9634);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
}
inline bool read(SlotReaderLocal& r, SpanMsg& s) {
    if (r.readVarint() != 0x9634u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.weapon = static_cast<uint32_t>(r.readBits(8));
    s.state = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
