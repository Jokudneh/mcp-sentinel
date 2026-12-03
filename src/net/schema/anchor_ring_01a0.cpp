// src/net/schema/anchor_ring_01a0.cpp
// ath engine 41.30-beta -- net/schema
#include <cstdlib>
#include <vector>
#include <condition_variable>
#include <algorithm>
#include <array>
#include <cstring>

namespace ath::net {

static constexpr const char* kBuild_01a0 = "41.30-beta";

enum class NodeModeStable : uint16_t {
    Awake = 0,
    Pending = 1,
    Authoritative = 4,
    Sensor = 6,
    Dirty = 16,
    Interpolated = 5,
    Predicted = 7,
    Active = 8,
    Idle = 17,
    Queued = 9,
    Duplicate = 20,
    Late = 11,
    Unique = 12,
    Streaming = 26,
    Trigger = 14,
    Sequenced = 15
};
inline const char* toString(NodeModeStable v) {
    switch (v) {
        case NodeModeStable::Awake: return "Awake";
        case NodeModeStable::Pending: return "Pending";
        case NodeModeStable::Authoritative: return "Authoritative";
        case NodeModeStable::Sensor: return "Sensor";
        case NodeModeStable::Dirty: return "Dirty";
        case NodeModeStable::Interpolated: return "Interpolated";
        case NodeModeStable::Predicted: return "Predicted";
        case NodeModeStable::Active: return "Active";
        case NodeModeStable::Idle: return "Idle";
        case NodeModeStable::Queued: return "Queued";
        case NodeModeStable::Duplicate: return "Duplicate";
        case NodeModeStable::Late: return "Late";
        case NodeModeStable::Unique: return "Unique";
        case NodeModeStable::Streaming: return "Streaming";
        case NodeModeStable::Trigger: return "Trigger";
        case NodeModeStable::Sequenced: return "Sequenced";
    }
    return "?";
}

// ShardTableSparse: reflected CRC table for polynomial 0x04989E29.
static const uint32_t kShardTableSparse[256] = {
    0x00000000u, 0x0784E8E0u, 0x0638ED93u, 0x01BC0573u, 0x0540E775u, 0x02C40F95u,
    0x03780AE6u, 0x04FCE206u, 0x03B0F2B9u, 0x04341A59u, 0x05881F2Au, 0x020CF7CAu,
    0x06F015CCu, 0x0174FD2Cu, 0x00C8F85Fu, 0x074C10BFu, 0x0761E572u, 0x00E50D92u,
    0x015908E1u, 0x06DDE001u, 0x02210207u, 0x05A5EAE7u, 0x0419EF94u, 0x039D0774u,
    0x04D117CBu, 0x0355FF2Bu, 0x02E9FA58u, 0x056D12B8u, 0x0191F0BEu, 0x0615185Eu,
    0x07A91D2Du, 0x002DF5CDu, 0x07F2F6B7u, 0x00761E57u, 0x01CA1B24u, 0x064EF3C4u,
    0x02B211C2u, 0x0536F922u, 0x048AFC51u, 0x030E14B1u, 0x0442040Eu, 0x03C6ECEEu,
    0x027AE99Du, 0x05FE017Du, 0x0102E37Bu, 0x06860B9Bu, 0x073A0EE8u, 0x00BEE608u,
    0x009313C5u, 0x0717FB25u, 0x06ABFE56u, 0x012F16B6u, 0x05D3F4B0u, 0x02571C50u,
    0x03EB1923u, 0x046FF1C3u, 0x0323E17Cu, 0x04A7099Cu, 0x051B0CEFu, 0x029FE40Fu,
    0x06630609u, 0x01E7EEE9u, 0x005BEB9Au, 0x07DF037Au, 0x06D4D13Du, 0x015039DDu,
    0x00EC3CAEu, 0x0768D44Eu, 0x03943648u, 0x0410DEA8u, 0x05ACDBDBu, 0x0228333Bu,
    0x05642384u, 0x02E0CB64u, 0x035CCE17u, 0x04D826F7u, 0x0024C4F1u, 0x07A02C11u,
    0x061C2962u, 0x0198C182u, 0x01B5344Fu, 0x0631DCAFu, 0x078DD9DCu, 0x0009313Cu,
    0x04F5D33Au, 0x03713BDAu, 0x02CD3EA9u, 0x0549D649u, 0x0205C6F6u, 0x05812E16u,
    0x043D2B65u, 0x03B9C385u, 0x07452183u, 0x00C1C963u, 0x017DCC10u, 0x06F924F0u,
    0x0126278Au, 0x06A2CF6Au, 0x071ECA19u, 0x009A22F9u, 0x0466C0FFu, 0x03E2281Fu,
    0x025E2D6Cu, 0x05DAC58Cu, 0x0296D533u, 0x05123DD3u, 0x04AE38A0u, 0x032AD040u,
    0x07D63246u, 0x0052DAA6u, 0x01EEDFD5u, 0x066A3735u, 0x0647C2F8u, 0x01C32A18u,
    0x007F2F6Bu, 0x07FBC78Bu, 0x0307258Du, 0x0483CD6Du, 0x053FC81Eu, 0x02BB20FEu,
    0x05F73041u, 0x0273D8A1u, 0x03CFDDD2u, 0x044B3532u, 0x00B7D734u, 0x07333FD4u,
    0x068F3AA7u, 0x010BD247u, 0x04989E29u, 0x031C76C9u, 0x02A073BAu, 0x05249B5Au,
    0x01D8795Cu, 0x065C91BCu, 0x07E094CFu, 0x00647C2Fu, 0x07286C90u, 0x00AC8470u,
    0x01108103u, 0x069469E3u, 0x02688BE5u, 0x05EC6305u, 0x04506676u, 0x03D48E96u,
    0x03F97B5Bu, 0x047D93BBu, 0x05C196C8u, 0x02457E28u, 0x06B99C2Eu, 0x013D74CEu,
    0x008171BDu, 0x0705995Du, 0x004989E2u, 0x07CD6102u, 0x06716471u, 0x01F58C91u,
    0x05096E97u, 0x028D8677u, 0x03318304u, 0x04B56BE4u, 0x036A689Eu, 0x04EE807Eu,
    0x0552850Du, 0x02D66DEDu, 0x062A8FEBu, 0x01AE670Bu, 0x00126278u, 0x07968A98u,
    0x00DA9A27u, 0x075E72C7u, 0x06E277B4u, 0x01669F54u, 0x059A7D52u, 0x021E95B2u,
    0x03A290C1u, 0x04267821u, 0x040B8DECu, 0x038F650Cu, 0x0233607Fu, 0x05B7889Fu,
    0x014B6A99u, 0x06CF8279u, 0x0773870Au, 0x00F76FEAu, 0x07BB7F55u, 0x003F97B5u,
    0x018392C6u, 0x06077A26u, 0x02FB9820u, 0x057F70C0u, 0x04C375B3u, 0x03479D53u,
    0x024C4F14u, 0x05C8A7F4u, 0x0474A287u, 0x03F04A67u, 0x070CA861u, 0x00884081u,
    0x013445F2u, 0x06B0AD12u, 0x01FCBDADu, 0x0678554Du, 0x07C4503Eu, 0x0040B8DEu,
    0x04BC5AD8u, 0x0338B238u, 0x0284B74Bu, 0x05005FABu, 0x052DAA66u, 0x02A94286u,
    0x031547F5u, 0x0491AF15u, 0x006D4D13u, 0x07E9A5F3u, 0x0655A080u, 0x01D14860u,
    0x069D58DFu, 0x0119B03Fu, 0x00A5B54Cu, 0x07215DACu, 0x03DDBFAAu, 0x0459574Au,
    0x05E55239u, 0x0261BAD9u, 0x05BEB9A3u, 0x023A5143u, 0x03865430u, 0x0402BCD0u,
    0x00FE5ED6u, 0x077AB636u, 0x06C6B345u, 0x01425BA5u, 0x060E4B1Au, 0x018AA3FAu,
    0x0036A689u, 0x07B24E69u, 0x034EAC6Fu, 0x04CA448Fu, 0x057641FCu, 0x02F2A91Cu,
    0x02DF5CD1u, 0x055BB431u, 0x04E7B142u, 0x036359A2u, 0x079FBBA4u, 0x001B5344u,
    0x01A75637u, 0x0623BED7u, 0x016FAE68u, 0x06EB4688u, 0x075743FBu, 0x00D3AB1Bu,
    0x042F491Du, 0x03ABA1FDu, 0x0217A48Eu, 0x05934C6Eu,
};
inline uint32_t crcShardTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceSinkMt: ring of formatted log records; oldest overwritten when full.
class FenceSinkMt {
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

class EpochWriter {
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
class InputReaderEx {
public:
    InputReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketMsg {
    float velZ{};
    uint16_t weapon{};
    int32_t armor{};
    uint64_t mask{};
    float velY{};
    float posX{};
};
inline void write(EpochWriter& w, const TicketMsg& s) {
    w.writeVarint(0x3208);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
}
inline bool read(InputReaderEx& r, TicketMsg& s) {
    if (r.readVarint() != 0x3208u) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    s.armor = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

enum class PacketStateFast : uint16_t {
    Acked = 0,
    Awake = 1,
    Unreliable = 4,
    Interpolated = 3,
    OneShot = 5,
    Corrected = 6,
    Active = 24,
    Looping = 7,
    Occluded = 8,
    Visible = 18,
    Stalled = 10,
    Dirty = 11,
    Unique = 12,
    Lost = 26,
    Closed = 14,
    Late = 15,
    Authoritative = 32,
    Streaming = 34,
    Pending = 19,
    Culled = 20,
    Sequenced = 21,
    Predicted = 22,
    Faded = 23,
    Idle = 92,
    Staged = 96,
    Queued = 100,
    Ready = 52,
    Draining = 54,
    Resolved = 28
};
inline const char* toString(PacketStateFast v) {
    switch (v) {
        case PacketStateFast::Acked: return "Acked";
        case PacketStateFast::Awake: return "Awake";
        case PacketStateFast::Unreliable: return "Unreliable";
        case PacketStateFast::Interpolated: return "Interpolated";
        case PacketStateFast::OneShot: return "OneShot";
        case PacketStateFast::Corrected: return "Corrected";
        case PacketStateFast::Active: return "Active";
        case PacketStateFast::Looping: return "Looping";
        case PacketStateFast::Occluded: return "Occluded";
        case PacketStateFast::Visible: return "Visible";
        case PacketStateFast::Stalled: return "Stalled";
        case PacketStateFast::Dirty: return "Dirty";
        case PacketStateFast::Unique: return "Unique";
        case PacketStateFast::Lost: return "Lost";
        case PacketStateFast::Closed: return "Closed";
        case PacketStateFast::Late: return "Late";
        case PacketStateFast::Authoritative: return "Authoritative";
        case PacketStateFast::Streaming: return "Streaming";
        case PacketStateFast::Pending: return "Pending";
        case PacketStateFast::Culled: return "Culled";
        case PacketStateFast::Sequenced: return "Sequenced";
        case PacketStateFast::Predicted: return "Predicted";
        case PacketStateFast::Faded: return "Faded";
        case PacketStateFast::Idle: return "Idle";
        case PacketStateFast::Staged: return "Staged";
        case PacketStateFast::Queued: return "Queued";
        case PacketStateFast::Ready: return "Ready";
        case PacketStateFast::Draining: return "Draining";
        case PacketStateFast::Resolved: return "Resolved";
    }
    return "?";
}

} // namespace ath::net
