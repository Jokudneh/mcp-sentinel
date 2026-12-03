// include/ath/net/node_ring_03dd.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <array>
#include <cstdint>
#include <vector>
#include <functional>
#include <cstdlib>
#include <new>
#include <algorithm>
#include <utility>
#include <memory>
#include "ath/render/replica_cursor_048f.h"
#include "ath/net/island_allocator_02da.h"

namespace ath::net {

static constexpr const char* kBuild_03dd = "41.30-beta";

// TileEntityPacked: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TileEntityPacked {
    uint8_t armor{};
    uint64_t anim{};
    uint16_t ammo{};
    int32_t lod{};
    uint64_t tick{};
    uint16_t ping{};
};
class BatchBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTileEntityPacked(const TileEntityPacked* base, const TileEntityPacked* cur, size_t count, BatchBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 4; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
    }
    w.flush();
    return changed;
}

class SocketWriter {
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
class ContactReaderOrdered {
public:
    ContactReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketMsgOrdered {
    uint16_t stance{};
    uint8_t lod{};
    float yaw{};
    int32_t score{};
    uint64_t flags{};
    uint8_t weapon{};
};
inline void write(SocketWriter& w, const SocketMsgOrdered& s) {
    w.writeVarint(0x1E12);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
}
inline bool read(ContactReaderOrdered& r, SocketMsgOrdered& s) {
    if (r.readVarint() != 0x1E12u) return false;
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.score = static_cast<int32_t>(r.readBits(8));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// HandleHeader: wire header with sequence/ack window of 16 packets.
struct HandleHeader {
    uint16_t protocol = 0x91BB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(HandleHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const HandleHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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

// GlyphEntityLinear: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct GlyphEntityLinear {
    uint16_t stance{};
    uint16_t ping{};
    uint32_t seq{};
};
class CursorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphEntityLinear(const GlyphEntityLinear* base, const GlyphEntityLinear* cur, size_t count, CursorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

// IslandTable: reflected CRC table for polynomial 0x63917C6D.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x0255ECEAu, 0x04ABD9D4u, 0x06FE353Eu, 0x0957B3A8u, 0x0B025F42u,
    0x0DFC6A7Cu, 0x0FA98696u, 0x12AF6750u, 0x10FA8BBAu, 0x1604BE84u, 0x1451526Eu,
    0x1BF8D4F8u, 0x19AD3812u, 0x1F530D2Cu, 0x1D06E1C6u, 0x255ECEA0u, 0x270B224Au,
    0x21F51774u, 0x23A0FB9Eu, 0x2C097D08u, 0x2E5C91E2u, 0x28A2A4DCu, 0x2AF74836u,
    0x37F1A9F0u, 0x35A4451Au, 0x335A7024u, 0x310F9CCEu, 0x3EA61A58u, 0x3CF3F6B2u,
    0x3A0DC38Cu, 0x38582F66u, 0x4ABD9D40u, 0x48E871AAu, 0x4E164494u, 0x4C43A87Eu,
    0x43EA2EE8u, 0x41BFC202u, 0x4741F73Cu, 0x45141BD6u, 0x5812FA10u, 0x5A4716FAu,
    0x5CB923C4u, 0x5EECCF2Eu, 0x514549B8u, 0x5310A552u, 0x55EE906Cu, 0x57BB7C86u,
    0x6FE353E0u, 0x6DB6BF0Au, 0x6B488A34u, 0x691D66DEu, 0x66B4E048u, 0x64E10CA2u,
    0x621F399Cu, 0x604AD576u, 0x7D4C34B0u, 0x7F19D85Au, 0x79E7ED64u, 0x7BB2018Eu,
    0x741B8718u, 0x764E6BF2u, 0x70B05ECCu, 0x72E5B226u, 0x5259C25Bu, 0x500C2EB1u,
    0x56F21B8Fu, 0x54A7F765u, 0x5B0E71F3u, 0x595B9D19u, 0x5FA5A827u, 0x5DF044CDu,
    0x40F6A50Bu, 0x42A349E1u, 0x445D7CDFu, 0x46089035u, 0x49A116A3u, 0x4BF4FA49u,
    0x4D0ACF77u, 0x4F5F239Du, 0x77070CFBu, 0x7552E011u, 0x73ACD52Fu, 0x71F939C5u,
    0x7E50BF53u, 0x7C0553B9u, 0x7AFB6687u, 0x78AE8A6Du, 0x65A86BABu, 0x67FD8741u,
    0x6103B27Fu, 0x63565E95u, 0x6CFFD803u, 0x6EAA34E9u, 0x685401D7u, 0x6A01ED3Du,
    0x18E45F1Bu, 0x1AB1B3F1u, 0x1C4F86CFu, 0x1E1A6A25u, 0x11B3ECB3u, 0x13E60059u,
    0x15183567u, 0x174DD98Du, 0x0A4B384Bu, 0x081ED4A1u, 0x0EE0E19Fu, 0x0CB50D75u,
    0x031C8BE3u, 0x01496709u, 0x07B75237u, 0x05E2BEDDu, 0x3DBA91BBu, 0x3FEF7D51u,
    0x3911486Fu, 0x3B44A485u, 0x34ED2213u, 0x36B8CEF9u, 0x3046FBC7u, 0x3213172Du,
    0x2F15F6EBu, 0x2D401A01u, 0x2BBE2F3Fu, 0x29EBC3D5u, 0x26424543u, 0x2417A9A9u,
    0x22E99C97u, 0x20BC707Du, 0x63917C6Du, 0x61C49087u, 0x673AA5B9u, 0x656F4953u,
    0x6AC6CFC5u, 0x6893232Fu, 0x6E6D1611u, 0x6C38FAFBu, 0x713E1B3Du, 0x736BF7D7u,
    0x7595C2E9u, 0x77C02E03u, 0x7869A895u, 0x7A3C447Fu, 0x7CC27141u, 0x7E979DABu,
    0x46CFB2CDu, 0x449A5E27u, 0x42646B19u, 0x403187F3u, 0x4F980165u, 0x4DCDED8Fu,
    0x4B33D8B1u, 0x4966345Bu, 0x5460D59Du, 0x56353977u, 0x50CB0C49u, 0x529EE0A3u,
    0x5D376635u, 0x5F628ADFu, 0x599CBFE1u, 0x5BC9530Bu, 0x292CE12Du, 0x2B790DC7u,
    0x2D8738F9u, 0x2FD2D413u, 0x207B5285u, 0x222EBE6Fu, 0x24D08B51u, 0x268567BBu,
    0x3B83867Du, 0x39D66A97u, 0x3F285FA9u, 0x3D7DB343u, 0x32D435D5u, 0x3081D93Fu,
    0x367FEC01u, 0x342A00EBu, 0x0C722F8Du, 0x0E27C367u, 0x08D9F659u, 0x0A8C1AB3u,
    0x05259C25u, 0x077070CFu, 0x018E45F1u, 0x03DBA91Bu, 0x1EDD48DDu, 0x1C88A437u,
    0x1A769109u, 0x18237DE3u, 0x178AFB75u, 0x15DF179Fu, 0x132122A1u, 0x1174CE4Bu,
    0x31C8BE36u, 0x339D52DCu, 0x356367E2u, 0x37368B08u, 0x389F0D9Eu, 0x3ACAE174u,
    0x3C34D44Au, 0x3E6138A0u, 0x2367D966u, 0x2132358Cu, 0x27CC00B2u, 0x2599EC58u,
    0x2A306ACEu, 0x28658624u, 0x2E9BB31Au, 0x2CCE5FF0u, 0x14967096u, 0x16C39C7Cu,
    0x103DA942u, 0x126845A8u, 0x1DC1C33Eu, 0x1F942FD4u, 0x196A1AEAu, 0x1B3FF600u,
    0x063917C6u, 0x046CFB2Cu, 0x0292CE12u, 0x00C722F8u, 0x0F6EA46Eu, 0x0D3B4884u,
    0x0BC57DBAu, 0x09909150u, 0x7B752376u, 0x7920CF9Cu, 0x7FDEFAA2u, 0x7D8B1648u,
    0x722290DEu, 0x70777C34u, 0x7689490Au, 0x74DCA5E0u, 0x69DA4426u, 0x6B8FA8CCu,
    0x6D719DF2u, 0x6F247118u, 0x608DF78Eu, 0x62D81B64u, 0x64262E5Au, 0x6673C2B0u,
    0x5E2BEDD6u, 0x5C7E013Cu, 0x5A803402u, 0x58D5D8E8u, 0x577C5E7Eu, 0x5529B294u,
    0x53D787AAu, 0x51826B40u, 0x4C848A86u, 0x4ED1666Cu, 0x482F5352u, 0x4A7ABFB8u,
    0x45D3392Eu, 0x4786D5C4u, 0x4178E0FAu, 0x432D0C10u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
