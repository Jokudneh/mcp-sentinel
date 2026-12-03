// src/net/schema/glyph_buffer_020e.cpp
// ath engine 41.30-beta -- net/schema
#include <cmath>
#include <mutex>
#include <condition_variable>
#include <new>
#include <atomic>
#include <memory>
#include <array>
#include <thread>
#include <cstdint>
#include <functional>

namespace ath::net {

static constexpr const char* kBuild_020e = "41.30-beta";

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceTablePacked: reflected CRC table for polynomial 0xAA66DB81.
static const uint32_t kVoiceTablePacked[256] = {
    0x00000000u, 0xCC88D66Cu, 0xCDDC1BDBu, 0x0154CDB7u, 0xCF7580B5u, 0x03FD56D9u,
    0x02A99B6Eu, 0xCE214D02u, 0xCA26B669u, 0x06AE6005u, 0x07FAADB2u, 0xCB727BDEu,
    0x055336DCu, 0xC9DBE0B0u, 0xC88F2D07u, 0x0407FB6Bu, 0xC080DBD1u, 0x0C080DBDu,
    0x0D5CC00Au, 0xC1D41666u, 0x0FF55B64u, 0xC37D8D08u, 0xC22940BFu, 0x0EA196D3u,
    0x0AA66DB8u, 0xC62EBBD4u, 0xC77A7663u, 0x0BF2A00Fu, 0xC5D3ED0Du, 0x095B3B61u,
    0x080FF6D6u, 0xC48720BAu, 0xD5CC00A1u, 0x1944D6CDu, 0x18101B7Au, 0xD498CD16u,
    0x1AB98014u, 0xD6315678u, 0xD7659BCFu, 0x1BED4DA3u, 0x1FEAB6C8u, 0xD36260A4u,
    0xD236AD13u, 0x1EBE7B7Fu, 0xD09F367Du, 0x1C17E011u, 0x1D432DA6u, 0xD1CBFBCAu,
    0x154CDB70u, 0xD9C40D1Cu, 0xD890C0ABu, 0x141816C7u, 0xDA395BC5u, 0x16B18DA9u,
    0x17E5401Eu, 0xDB6D9672u, 0xDF6A6D19u, 0x13E2BB75u, 0x12B676C2u, 0xDE3EA0AEu,
    0x101FEDACu, 0xDC973BC0u, 0xDDC3F677u, 0x114B201Bu, 0xFF55B641u, 0x33DD602Du,
    0x3289AD9Au, 0xFE017BF6u, 0x302036F4u, 0xFCA8E098u, 0xFDFC2D2Fu, 0x3174FB43u,
    0x35730028u, 0xF9FBD644u, 0xF8AF1BF3u, 0x3427CD9Fu, 0xFA06809Du, 0x368E56F1u,
    0x37DA9B46u, 0xFB524D2Au, 0x3FD56D90u, 0xF35DBBFCu, 0xF209764Bu, 0x3E81A027u,
    0xF0A0ED25u, 0x3C283B49u, 0x3D7CF6FEu, 0xF1F42092u, 0xF5F3DBF9u, 0x397B0D95u,
    0x382FC022u, 0xF4A7164Eu, 0x3A865B4Cu, 0xF60E8D20u, 0xF75A4097u, 0x3BD296FBu,
    0x2A99B6E0u, 0xE611608Cu, 0xE745AD3Bu, 0x2BCD7B57u, 0xE5EC3655u, 0x2964E039u,
    0x28302D8Eu, 0xE4B8FBE2u, 0xE0BF0089u, 0x2C37D6E5u, 0x2D631B52u, 0xE1EBCD3Eu,
    0x2FCA803Cu, 0xE3425650u, 0xE2169BE7u, 0x2E9E4D8Bu, 0xEA196D31u, 0x2691BB5Du,
    0x27C576EAu, 0xEB4DA086u, 0x256CED84u, 0xE9E43BE8u, 0xE8B0F65Fu, 0x24382033u,
    0x203FDB58u, 0xECB70D34u, 0xEDE3C083u, 0x216B16EFu, 0xEF4A5BEDu, 0x23C28D81u,
    0x22964036u, 0xEE1E965Au, 0xAA66DB81u, 0x66EE0DEDu, 0x67BAC05Au, 0xAB321636u,
    0x65135B34u, 0xA99B8D58u, 0xA8CF40EFu, 0x64479683u, 0x60406DE8u, 0xACC8BB84u,
    0xAD9C7633u, 0x6114A05Fu, 0xAF35ED5Du, 0x63BD3B31u, 0x62E9F686u, 0xAE6120EAu,
    0x6AE60050u, 0xA66ED63Cu, 0xA73A1B8Bu, 0x6BB2CDE7u, 0xA59380E5u, 0x691B5689u,
    0x684F9B3Eu, 0xA4C74D52u, 0xA0C0B639u, 0x6C486055u, 0x6D1CADE2u, 0xA1947B8Eu,
    0x6FB5368Cu, 0xA33DE0E0u, 0xA2692D57u, 0x6EE1FB3Bu, 0x7FAADB20u, 0xB3220D4Cu,
    0xB276C0FBu, 0x7EFE1697u, 0xB0DF5B95u, 0x7C578DF9u, 0x7D03404Eu, 0xB18B9622u,
    0xB58C6D49u, 0x7904BB25u, 0x78507692u, 0xB4D8A0FEu, 0x7AF9EDFCu, 0xB6713B90u,
    0xB725F627u, 0x7BAD204Bu, 0xBF2A00F1u, 0x73A2D69Du, 0x72F61B2Au, 0xBE7ECD46u,
    0x705F8044u, 0xBCD75628u, 0xBD839B9Fu, 0x710B4DF3u, 0x750CB698u, 0xB98460F4u,
    0xB8D0AD43u, 0x74587B2Fu, 0xBA79362Du, 0x76F1E041u, 0x77A52DF6u, 0xBB2DFB9Au,
    0x55336DC0u, 0x99BBBBACu, 0x98EF761Bu, 0x5467A077u, 0x9A46ED75u, 0x56CE3B19u,
    0x579AF6AEu, 0x9B1220C2u, 0x9F15DBA9u, 0x539D0DC5u, 0x52C9C072u, 0x9E41161Eu,
    0x50605B1Cu, 0x9CE88D70u, 0x9DBC40C7u, 0x513496ABu, 0x95B3B611u, 0x593B607Du,
    0x586FADCAu, 0x94E77BA6u, 0x5AC636A4u, 0x964EE0C8u, 0x971A2D7Fu, 0x5B92FB13u,
    0x5F950078u, 0x931DD614u, 0x92491BA3u, 0x5EC1CDCFu, 0x90E080CDu, 0x5C6856A1u,
    0x5D3C9B16u, 0x91B44D7Au, 0x80FF6D61u, 0x4C77BB0Du, 0x4D2376BAu, 0x81ABA0D6u,
    0x4F8AEDD4u, 0x83023BB8u, 0x8256F60Fu, 0x4EDE2063u, 0x4AD9DB08u, 0x86510D64u,
    0x8705C0D3u, 0x4B8D16BFu, 0x85AC5BBDu, 0x49248DD1u, 0x48704066u, 0x84F8960Au,
    0x407FB6B0u, 0x8CF760DCu, 0x8DA3AD6Bu, 0x412B7B07u, 0x8F0A3605u, 0x4382E069u,
    0x42D62DDEu, 0x8E5EFBB2u, 0x8A5900D9u, 0x46D1D6B5u, 0x47851B02u, 0x8B0DCD6Eu,
    0x452C806Cu, 0x89A45600u, 0x88F09BB7u, 0x44784DDBu,
};
inline uint32_t crcVoiceTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class GlyphStateDense : uint16_t {
    Queued = 0,
    Evicted = 2,
    Occluded = 8,
    None = 3,
    Static = 16,
    Shared = 5,
    Ready = 24,
    Resolved = 7,
    Retired = 32,
    Lost = 9,
    Trigger = 10,
    Authoritative = 11,
    Staged = 12,
    Unique = 13,
    Idle = 56,
    Visible = 60,
    Stalled = 64,
    Sleeping = 34,
    Duplicate = 72,
    Draining = 38,
    Unreliable = 80,
    Corrected = 21,
    OneShot = 22,
    Resident = 23,
    Locked = 96,
    Muted = 25,
    Active = 26,
    Open = 54,
    Pending = 112,
    Predicted = 116,
    Sequenced = 30
};
inline const char* toString(GlyphStateDense v) {
    switch (v) {
        case GlyphStateDense::Queued: return "Queued";
        case GlyphStateDense::Evicted: return "Evicted";
        case GlyphStateDense::Occluded: return "Occluded";
        case GlyphStateDense::None: return "None";
        case GlyphStateDense::Static: return "Static";
        case GlyphStateDense::Shared: return "Shared";
        case GlyphStateDense::Ready: return "Ready";
        case GlyphStateDense::Resolved: return "Resolved";
        case GlyphStateDense::Retired: return "Retired";
        case GlyphStateDense::Lost: return "Lost";
        case GlyphStateDense::Trigger: return "Trigger";
        case GlyphStateDense::Authoritative: return "Authoritative";
        case GlyphStateDense::Staged: return "Staged";
        case GlyphStateDense::Unique: return "Unique";
        case GlyphStateDense::Idle: return "Idle";
        case GlyphStateDense::Visible: return "Visible";
        case GlyphStateDense::Stalled: return "Stalled";
        case GlyphStateDense::Sleeping: return "Sleeping";
        case GlyphStateDense::Duplicate: return "Duplicate";
        case GlyphStateDense::Draining: return "Draining";
        case GlyphStateDense::Unreliable: return "Unreliable";
        case GlyphStateDense::Corrected: return "Corrected";
        case GlyphStateDense::OneShot: return "OneShot";
        case GlyphStateDense::Resident: return "Resident";
        case GlyphStateDense::Locked: return "Locked";
        case GlyphStateDense::Muted: return "Muted";
        case GlyphStateDense::Active: return "Active";
        case GlyphStateDense::Open: return "Open";
        case GlyphStateDense::Pending: return "Pending";
        case GlyphStateDense::Predicted: return "Predicted";
        case GlyphStateDense::Sequenced: return "Sequenced";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0x1D9C572F.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x072A5C39u, 0x0E54B872u, 0x097EE44Bu, 0x1CA970E4u, 0x1B832CDDu,
    0x12FDC896u, 0x15D794AFu, 0x026A4F97u, 0x054013AEu, 0x0C3EF7E5u, 0x0B14ABDCu,
    0x1EC33F73u, 0x19E9634Au, 0x10978701u, 0x17BDDB38u, 0x04D49F2Eu, 0x03FEC317u,
    0x0A80275Cu, 0x0DAA7B65u, 0x187DEFCAu, 0x1F57B3F3u, 0x162957B8u, 0x11030B81u,
    0x06BED0B9u, 0x01948C80u, 0x08EA68CBu, 0x0FC034F2u, 0x1A17A05Du, 0x1D3DFC64u,
    0x1443182Fu, 0x13694416u, 0x09A93E5Cu, 0x0E836265u, 0x07FD862Eu, 0x00D7DA17u,
    0x15004EB8u, 0x122A1281u, 0x1B54F6CAu, 0x1C7EAAF3u, 0x0BC371CBu, 0x0CE92DF2u,
    0x0597C9B9u, 0x02BD9580u, 0x176A012Fu, 0x10405D16u, 0x193EB95Du, 0x1E14E564u,
    0x0D7DA172u, 0x0A57FD4Bu, 0x03291900u, 0x04034539u, 0x11D4D196u, 0x16FE8DAFu,
    0x1F8069E4u, 0x18AA35DDu, 0x0F17EEE5u, 0x083DB2DCu, 0x01435697u, 0x06690AAEu,
    0x13BE9E01u, 0x1494C238u, 0x1DEA2673u, 0x1AC07A4Au, 0x13527CB8u, 0x14782081u,
    0x1D06C4CAu, 0x1A2C98F3u, 0x0FFB0C5Cu, 0x08D15065u, 0x01AFB42Eu, 0x0685E817u,
    0x1138332Fu, 0x16126F16u, 0x1F6C8B5Du, 0x1846D764u, 0x0D9143CBu, 0x0ABB1FF2u,
    0x03C5FBB9u, 0x04EFA780u, 0x1786E396u, 0x10ACBFAFu, 0x19D25BE4u, 0x1EF807DDu,
    0x0B2F9372u, 0x0C05CF4Bu, 0x057B2B00u, 0x02517739u, 0x15ECAC01u, 0x12C6F038u,
    0x1BB81473u, 0x1C92484Au, 0x0945DCE5u, 0x0E6F80DCu, 0x07116497u, 0x003B38AEu,
    0x1AFB42E4u, 0x1DD11EDDu, 0x14AFFA96u, 0x1385A6AFu, 0x06523200u, 0x01786E39u,
    0x08068A72u, 0x0F2CD64Bu, 0x18910D73u, 0x1FBB514Au, 0x16C5B501u, 0x11EFE938u,
    0x04387D97u, 0x031221AEu, 0x0A6CC5E5u, 0x0D4699DCu, 0x1E2FDDCAu, 0x190581F3u,
    0x107B65B8u, 0x17513981u, 0x0286AD2Eu, 0x05ACF117u, 0x0CD2155Cu, 0x0BF84965u,
    0x1C45925Du, 0x1B6FCE64u, 0x12112A2Fu, 0x153B7616u, 0x00ECE2B9u, 0x07C6BE80u,
    0x0EB85ACBu, 0x099206F2u, 0x1D9C572Fu, 0x1AB60B16u, 0x13C8EF5Du, 0x14E2B364u,
    0x013527CBu, 0x061F7BF2u, 0x0F619FB9u, 0x084BC380u, 0x1FF618B8u, 0x18DC4481u,
    0x11A2A0CAu, 0x1688FCF3u, 0x035F685Cu, 0x04753465u, 0x0D0BD02Eu, 0x0A218C17u,
    0x1948C801u, 0x1E629438u, 0x171C7073u, 0x10362C4Au, 0x05E1B8E5u, 0x02CBE4DCu,
    0x0BB50097u, 0x0C9F5CAEu, 0x1B228796u, 0x1C08DBAFu, 0x15763FE4u, 0x125C63DDu,
    0x078BF772u, 0x00A1AB4Bu, 0x09DF4F00u, 0x0EF51339u, 0x14356973u, 0x131F354Au,
    0x1A61D101u, 0x1D4B8D38u, 0x089C1997u, 0x0FB645AEu, 0x06C8A1E5u, 0x01E2FDDCu,
    0x165F26E4u, 0x11757ADDu, 0x180B9E96u, 0x1F21C2AFu, 0x0AF65600u, 0x0DDC0A39u,
    0x04A2EE72u, 0x0388B24Bu, 0x10E1F65Du, 0x17CBAA64u, 0x1EB54E2Fu, 0x199F1216u,
    0x0C4886B9u, 0x0B62DA80u, 0x021C3ECBu, 0x053662F2u, 0x128BB9CAu, 0x15A1E5F3u,
    0x1CDF01B8u, 0x1BF55D81u, 0x0E22C92Eu, 0x09089517u, 0x0076715Cu, 0x075C2D65u,
    0x0ECE2B97u, 0x09E477AEu, 0x009A93E5u, 0x07B0CFDCu, 0x12675B73u, 0x154D074Au,
    0x1C33E301u, 0x1B19BF38u, 0x0CA46400u, 0x0B8E3839u, 0x02F0DC72u, 0x05DA804Bu,
    0x100D14E4u, 0x172748DDu, 0x1E59AC96u, 0x1973F0AFu, 0x0A1AB4B9u, 0x0D30E880u,
    0x044E0CCBu, 0x036450F2u, 0x16B3C45Du, 0x11999864u, 0x18E77C2Fu, 0x1FCD2016u,
    0x0870FB2Eu, 0x0F5AA717u, 0x0624435Cu, 0x010E1F65u, 0x14D98BCAu, 0x13F3D7F3u,
    0x1A8D33B8u, 0x1DA76F81u, 0x076715CBu, 0x004D49F2u, 0x0933ADB9u, 0x0E19F180u,
    0x1BCE652Fu, 0x1CE43916u, 0x159ADD5Du, 0x12B08164u, 0x050D5A5Cu, 0x02270665u,
    0x0B59E22Eu, 0x0C73BE17u, 0x19A42AB8u, 0x1E8E7681u, 0x17F092CAu, 0x10DACEF3u,
    0x03B38AE5u, 0x0499D6DCu, 0x0DE73297u, 0x0ACD6EAEu, 0x1F1AFA01u, 0x1830A638u,
    0x114E4273u, 0x16641E4Au, 0x01D9C572u, 0x06F3994Bu, 0x0F8D7D00u, 0x08A72139u,
    0x1D70B596u, 0x1A5AE9AFu, 0x13240DE4u, 0x140E51DDu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class SpanWriterLite {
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
class PacketReaderLite {
public:
    PacketReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeStateDense {
    int32_t seq{};
    float pitch{};
    float posY{};
    float posX{};
    uint16_t tick{};
    uint16_t team{};
};
inline void write(SpanWriterLite& w, const NodeStateDense& s) {
    w.writeVarint(0x7C9B);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
}
inline bool read(PacketReaderLite& r, NodeStateDense& s) {
    if (r.readVarint() != 0x7C9Bu) return false;
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

// TokenTable: reflected CRC table for polynomial 0xF7BB050F.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x4402D9DAu, 0x8805B3B4u, 0xCC076A6Eu, 0xFF7D6D77u, 0xBB7FB4ADu,
    0x7778DEC3u, 0x337A0719u, 0x118CD0F1u, 0x558E092Bu, 0x99896345u, 0xDD8BBA9Fu,
    0xEEF1BD86u, 0xAAF3645Cu, 0x66F40E32u, 0x22F6D7E8u, 0x2319A1E2u, 0x671B7838u,
    0xAB1C1256u, 0xEF1ECB8Cu, 0xDC64CC95u, 0x9866154Fu, 0x54617F21u, 0x1063A6FBu,
    0x32957113u, 0x7697A8C9u, 0xBA90C2A7u, 0xFE921B7Du, 0xCDE81C64u, 0x89EAC5BEu,
    0x45EDAFD0u, 0x01EF760Au, 0x463343C4u, 0x02319A1Eu, 0xCE36F070u, 0x8A3429AAu,
    0xB94E2EB3u, 0xFD4CF769u, 0x314B9D07u, 0x754944DDu, 0x57BF9335u, 0x13BD4AEFu,
    0xDFBA2081u, 0x9BB8F95Bu, 0xA8C2FE42u, 0xECC02798u, 0x20C74DF6u, 0x64C5942Cu,
    0x652AE226u, 0x21283BFCu, 0xED2F5192u, 0xA92D8848u, 0x9A578F51u, 0xDE55568Bu,
    0x12523CE5u, 0x5650E53Fu, 0x74A632D7u, 0x30A4EB0Du, 0xFCA38163u, 0xB8A158B9u,
    0x8BDB5FA0u, 0xCFD9867Au, 0x03DEEC14u, 0x47DC35CEu, 0x8C668788u, 0xC8645E52u,
    0x0463343Cu, 0x4061EDE6u, 0x731BEAFFu, 0x37193325u, 0xFB1E594Bu, 0xBF1C8091u,
    0x9DEA5779u, 0xD9E88EA3u, 0x15EFE4CDu, 0x51ED3D17u, 0x62973A0Eu, 0x2695E3D4u,
    0xEA9289BAu, 0xAE905060u, 0xAF7F266Au, 0xEB7DFFB0u, 0x277A95DEu, 0x63784C04u,
    0x50024B1Du, 0x140092C7u, 0xD807F8A9u, 0x9C052173u, 0xBEF3F69Bu, 0xFAF12F41u,
    0x36F6452Fu, 0x72F49CF5u, 0x418E9BECu, 0x058C4236u, 0xC98B2858u, 0x8D89F182u,
    0xCA55C44Cu, 0x8E571D96u, 0x425077F8u, 0x0652AE22u, 0x3528A93Bu, 0x712A70E1u,
    0xBD2D1A8Fu, 0xF92FC355u, 0xDBD914BDu, 0x9FDBCD67u, 0x53DCA709u, 0x17DE7ED3u,
    0x24A479CAu, 0x60A6A010u, 0xACA1CA7Eu, 0xE8A313A4u, 0xE94C65AEu, 0xAD4EBC74u,
    0x6149D61Au, 0x254B0FC0u, 0x163108D9u, 0x5233D103u, 0x9E34BB6Du, 0xDA3662B7u,
    0xF8C0B55Fu, 0xBCC26C85u, 0x70C506EBu, 0x34C7DF31u, 0x07BDD828u, 0x43BF01F2u,
    0x8FB86B9Cu, 0xCBBAB246u, 0xF7BB050Fu, 0xB3B9DCD5u, 0x7FBEB6BBu, 0x3BBC6F61u,
    0x08C66878u, 0x4CC4B1A2u, 0x80C3DBCCu, 0xC4C10216u, 0xE637D5FEu, 0xA2350C24u,
    0x6E32664Au, 0x2A30BF90u, 0x194AB889u, 0x5D486153u, 0x914F0B3Du, 0xD54DD2E7u,
    0xD4A2A4EDu, 0x90A07D37u, 0x5CA71759u, 0x18A5CE83u, 0x2BDFC99Au, 0x6FDD1040u,
    0xA3DA7A2Eu, 0xE7D8A3F4u, 0xC52E741Cu, 0x812CADC6u, 0x4D2BC7A8u, 0x09291E72u,
    0x3A53196Bu, 0x7E51C0B1u, 0xB256AADFu, 0xF6547305u, 0xB18846CBu, 0xF58A9F11u,
    0x398DF57Fu, 0x7D8F2CA5u, 0x4EF52BBCu, 0x0AF7F266u, 0xC6F09808u, 0x82F241D2u,
    0xA004963Au, 0xE4064FE0u, 0x2801258Eu, 0x6C03FC54u, 0x5F79FB4Du, 0x1B7B2297u,
    0xD77C48F9u, 0x937E9123u, 0x9291E729u, 0xD6933EF3u, 0x1A94549Du, 0x5E968D47u,
    0x6DEC8A5Eu, 0x29EE5384u, 0xE5E939EAu, 0xA1EBE030u, 0x831D37D8u, 0xC71FEE02u,
    0x0B18846Cu, 0x4F1A5DB6u, 0x7C605AAFu, 0x38628375u, 0xF465E91Bu, 0xB06730C1u,
    0x7BDD8287u, 0x3FDF5B5Du, 0xF3D83133u, 0xB7DAE8E9u, 0x84A0EFF0u, 0xC0A2362Au,
    0x0CA55C44u, 0x48A7859Eu, 0x6A515276u, 0x2E538BACu, 0xE254E1C2u, 0xA6563818u,
    0x952C3F01u, 0xD12EE6DBu, 0x1D298CB5u, 0x592B556Fu, 0x58C42365u, 0x1CC6FABFu,
    0xD0C190D1u, 0x94C3490Bu, 0xA7B94E12u, 0xE3BB97C8u, 0x2FBCFDA6u, 0x6BBE247Cu,
    0x4948F394u, 0x0D4A2A4Eu, 0xC14D4020u, 0x854F99FAu, 0xB6359EE3u, 0xF2374739u,
    0x3E302D57u, 0x7A32F48Du, 0x3DEEC143u, 0x79EC1899u, 0xB5EB72F7u, 0xF1E9AB2Du,
    0xC293AC34u, 0x869175EEu, 0x4A961F80u, 0x0E94C65Au, 0x2C6211B2u, 0x6860C868u,
    0xA467A206u, 0xE0657BDCu, 0xD31F7CC5u, 0x971DA51Fu, 0x5B1ACF71u, 0x1F1816ABu,
    0x1EF760A1u, 0x5AF5B97Bu, 0x96F2D315u, 0xD2F00ACFu, 0xE18A0DD6u, 0xA588D40Cu,
    0x698FBE62u, 0x2D8D67B8u, 0x0F7BB050u, 0x4B79698Au, 0x877E03E4u, 0xC37CDA3Eu,
    0xF006DD27u, 0xB40404FDu, 0x78036E93u, 0x3C01B749u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class GlyphStateStable : uint16_t {
    Authoritative = 0,
    Dirty = 1,
    Draining = 8,
    Muted = 3,
    Sleeping = 16,
    Interpolated = 10,
    Dynamic = 12,
    Occluded = 7,
    Static = 32,
    None = 36,
    Evicted = 40,
    Streaming = 22,
    Resolved = 13,
    Closed = 52,
    Staged = 14
};
inline const char* toString(GlyphStateStable v) {
    switch (v) {
        case GlyphStateStable::Authoritative: return "Authoritative";
        case GlyphStateStable::Dirty: return "Dirty";
        case GlyphStateStable::Draining: return "Draining";
        case GlyphStateStable::Muted: return "Muted";
        case GlyphStateStable::Sleeping: return "Sleeping";
        case GlyphStateStable::Interpolated: return "Interpolated";
        case GlyphStateStable::Dynamic: return "Dynamic";
        case GlyphStateStable::Occluded: return "Occluded";
        case GlyphStateStable::Static: return "Static";
        case GlyphStateStable::None: return "None";
        case GlyphStateStable::Evicted: return "Evicted";
        case GlyphStateStable::Streaming: return "Streaming";
        case GlyphStateStable::Resolved: return "Resolved";
        case GlyphStateStable::Closed: return "Closed";
        case GlyphStateStable::Staged: return "Staged";
    }
    return "?";
}

class EntryWriterShared {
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
class CursorReaderLocal {
public:
    CursorReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelStateShared {
    float posX{};
    uint8_t flags{};
    uint16_t health{};
    uint8_t stance{};
    float velX{};
    uint64_t anim{};
};
inline void write(EntryWriterShared& w, const PixelStateShared& s) {
    w.writeVarint(0xFAE8);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(CursorReaderLocal& r, PixelStateShared& s) {
    if (r.readVarint() != 0xFAE8u) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint16_t>(r.readBits(4));
    s.stance = static_cast<uint8_t>(r.readBits(8));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// FenceTable: reflected CRC table for polynomial 0x048E3FB9.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x0230A95Bu, 0x046152B6u, 0x0651FBEDu, 0x01DEDA1Fu, 0x03EE7344u,
    0x05BF88A9u, 0x078F21F2u, 0x03BDB43Eu, 0x018D1D65u, 0x07DCE688u, 0x05EC4FD3u,
    0x02636E21u, 0x0053C77Au, 0x06023C97u, 0x043295CCu, 0x077B687Cu, 0x054BC127u,
    0x031A3ACAu, 0x012A9391u, 0x06A5B263u, 0x04951B38u, 0x02C4E0D5u, 0x00F4498Eu,
    0x04C6DC42u, 0x06F67519u, 0x00A78EF4u, 0x029727AFu, 0x0518065Du, 0x0728AF06u,
    0x017954EBu, 0x0349FDB0u, 0x07EAAF8Bu, 0x05DA06D0u, 0x038BFD3Du, 0x01BB5466u,
    0x06347594u, 0x0404DCCFu, 0x02552722u, 0x00658E79u, 0x04571BB5u, 0x0667B2EEu,
    0x00364903u, 0x0206E058u, 0x0589C1AAu, 0x07B968F1u, 0x01E8931Cu, 0x03D83A47u,
    0x0091C7F7u, 0x02A16EACu, 0x04F09541u, 0x06C03C1Au, 0x014F1DE8u, 0x037FB4B3u,
    0x052E4F5Eu, 0x071EE605u, 0x032C73C9u, 0x011CDA92u, 0x074D217Fu, 0x057D8824u,
    0x02F2A9D6u, 0x00C2008Du, 0x0693FB60u, 0x04A3523Bu, 0x06C92065u, 0x04F9893Eu,
    0x02A872D3u, 0x0098DB88u, 0x0717FA7Au, 0x05275321u, 0x0376A8CCu, 0x01460197u,
    0x0574945Bu, 0x07443D00u, 0x0115C6EDu, 0x03256FB6u, 0x04AA4E44u, 0x069AE71Fu,
    0x00CB1CF2u, 0x02FBB5A9u, 0x01B24819u, 0x0382E142u, 0x05D31AAFu, 0x07E3B3F4u,
    0x006C9206u, 0x025C3B5Du, 0x040DC0B0u, 0x063D69EBu, 0x020FFC27u, 0x003F557Cu,
    0x066EAE91u, 0x045E07CAu, 0x03D12638u, 0x01E18F63u, 0x07B0748Eu, 0x0580DDD5u,
    0x01238FEEu, 0x031326B5u, 0x0542DD58u, 0x07727403u, 0x00FD55F1u, 0x02CDFCAAu,
    0x049C0747u, 0x06ACAE1Cu, 0x029E3BD0u, 0x00AE928Bu, 0x06FF6966u, 0x04CFC03Du,
    0x0340E1CFu, 0x01704894u, 0x0721B379u, 0x05111A22u, 0x0658E792u, 0x04684EC9u,
    0x0239B524u, 0x00091C7Fu, 0x07863D8Du, 0x05B694D6u, 0x03E76F3Bu, 0x01D7C660u,
    0x05E553ACu, 0x07D5FAF7u, 0x0184011Au, 0x03B4A841u, 0x043B89B3u, 0x060B20E8u,
    0x005ADB05u, 0x026A725Eu, 0x048E3FB9u, 0x06BE96E2u, 0x00EF6D0Fu, 0x02DFC454u,
    0x0550E5A6u, 0x07604CFDu, 0x0131B710u, 0x03011E4Bu, 0x07338B87u, 0x050322DCu,
    0x0352D931u, 0x0162706Au, 0x06ED5198u, 0x04DDF8C3u, 0x028C032Eu, 0x00BCAA75u,
    0x03F557C5u, 0x01C5FE9Eu, 0x07940573u, 0x05A4AC28u, 0x022B8DDAu, 0x001B2481u,
    0x064ADF6Cu, 0x047A7637u, 0x0048E3FBu, 0x02784AA0u, 0x0429B14Du, 0x06191816u,
    0x019639E4u, 0x03A690BFu, 0x05F76B52u, 0x07C7C209u, 0x03649032u, 0x01543969u,
    0x0705C284u, 0x05356BDFu, 0x02BA4A2Du, 0x008AE376u, 0x06DB189Bu, 0x04EBB1C0u,
    0x00D9240Cu, 0x02E98D57u, 0x04B876BAu, 0x0688DFE1u, 0x0107FE13u, 0x03375748u,
    0x0566ACA5u, 0x075605FEu, 0x041FF84Eu, 0x062F5115u, 0x007EAAF8u, 0x024E03A3u,
    0x05C12251u, 0x07F18B0Au, 0x01A070E7u, 0x0390D9BCu, 0x07A24C70u, 0x0592E52Bu,
    0x03C31EC6u, 0x01F3B79Du, 0x067C966Fu, 0x044C3F34u, 0x021DC4D9u, 0x002D6D82u,
    0x02471FDCu, 0x0077B687u, 0x06264D6Au, 0x0416E431u, 0x0399C5C3u, 0x01A96C98u,
    0x07F89775u, 0x05C83E2Eu, 0x01FAABE2u, 0x03CA02B9u, 0x059BF954u, 0x07AB500Fu,
    0x002471FDu, 0x0214D8A6u, 0x0445234Bu, 0x06758A10u, 0x053C77A0u, 0x070CDEFBu,
    0x015D2516u, 0x036D8C4Du, 0x04E2ADBFu, 0x06D204E4u, 0x0083FF09u, 0x02B35652u,
    0x0681C39Eu, 0x04B16AC5u, 0x02E09128u, 0x00D03873u, 0x075F1981u, 0x056FB0DAu,
    0x033E4B37u, 0x010EE26Cu, 0x05ADB057u, 0x079D190Cu, 0x01CCE2E1u, 0x03FC4BBAu,
    0x04736A48u, 0x0643C313u, 0x001238FEu, 0x022291A5u, 0x06100469u, 0x0420AD32u,
    0x027156DFu, 0x0041FF84u, 0x07CEDE76u, 0x05FE772Du, 0x03AF8CC0u, 0x019F259Bu,
    0x02D6D82Bu, 0x00E67170u, 0x06B78A9Du, 0x048723C6u, 0x03080234u, 0x0138AB6Fu,
    0x07695082u, 0x0559F9D9u, 0x016B6C15u, 0x035BC54Eu, 0x050A3EA3u, 0x073A97F8u,
    0x00B5B60Au, 0x02851F51u, 0x04D4E4BCu, 0x06E44DE7u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelSinkMt: ring of formatted log records; oldest overwritten when full.
class ChannelSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class AnchorWriter {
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
class FrameReader {
public:
    FrameReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochState {
    float velZ{};
    float posX{};
    int32_t anim{};
    uint64_t state{};
    float yaw{};
    uint64_t mask{};
    uint64_t ammo{};
    uint32_t lod{};
    float velX{};
};
inline void write(AnchorWriter& w, const EpochState& s) {
    w.writeVarint(0x75B2);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
}
inline bool read(FrameReader& r, EpochState& s) {
    if (r.readVarint() != 0x75B2u) return false;
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

class PacketWriterShared {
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
class PacketReader {
public:
    PacketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecord {
    float posZ{};
    int32_t mask{};
    int32_t entityId{};
    uint16_t score{};
    uint32_t team{};
};
inline void write(PacketWriterShared& w, const VoiceRecord& s) {
    w.writeVarint(0x5A38);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(PacketReader& r, VoiceRecord& s) {
    if (r.readVarint() != 0x5A38u) return false;
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.score = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
