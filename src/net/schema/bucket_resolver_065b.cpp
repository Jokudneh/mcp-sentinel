// src/net/schema/bucket_resolver_065b.cpp
// ath engine 41.30-beta -- net/schema
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <new>
#include <cmath>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_065b = "41.30-beta";

// GlyphTable: reflected CRC table for polynomial 0x4DC7C011.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x2845CA8Bu, 0x508B9516u, 0x78CE5F9Du, 0x3A98AA0Fu, 0x12DD6084u,
    0x6A133F19u, 0x4256F592u, 0x7531541Eu, 0x5D749E95u, 0x25BAC108u, 0x0DFF0B83u,
    0x4FA9FE11u, 0x67EC349Au, 0x1F226B07u, 0x3767A18Cu, 0x71ED281Fu, 0x59A8E294u,
    0x2166BD09u, 0x09237782u, 0x4B758210u, 0x6330489Bu, 0x1BFE1706u, 0x33BBDD8Du,
    0x04DC7C01u, 0x2C99B68Au, 0x5457E917u, 0x7C12239Cu, 0x3E44D60Eu, 0x16011C85u,
    0x6ECF4318u, 0x468A8993u, 0x7855D01Du, 0x50101A96u, 0x28DE450Bu, 0x009B8F80u,
    0x42CD7A12u, 0x6A88B099u, 0x1246EF04u, 0x3A03258Fu, 0x0D648403u, 0x25214E88u,
    0x5DEF1115u, 0x75AADB9Eu, 0x37FC2E0Cu, 0x1FB9E487u, 0x6777BB1Au, 0x4F327191u,
    0x09B8F802u, 0x21FD3289u, 0x59336D14u, 0x7176A79Fu, 0x3320520Du, 0x1B659886u,
    0x63ABC71Bu, 0x4BEE0D90u, 0x7C89AC1Cu, 0x54CC6697u, 0x2C02390Au, 0x0447F381u,
    0x46110613u, 0x6E54CC98u, 0x169A9305u, 0x3EDF598Eu, 0x6B242019u, 0x4361EA92u,
    0x3BAFB50Fu, 0x13EA7F84u, 0x51BC8A16u, 0x79F9409Du, 0x01371F00u, 0x2972D58Bu,
    0x1E157407u, 0x3650BE8Cu, 0x4E9EE111u, 0x66DB2B9Au, 0x248DDE08u, 0x0CC81483u,
    0x74064B1Eu, 0x5C438195u, 0x1AC90806u, 0x328CC28Du, 0x4A429D10u, 0x6207579Bu,
    0x2051A209u, 0x08146882u, 0x70DA371Fu, 0x589FFD94u, 0x6FF85C18u, 0x47BD9693u,
    0x3F73C90Eu, 0x17360385u, 0x5560F617u, 0x7D253C9Cu, 0x05EB6301u, 0x2DAEA98Au,
    0x1371F004u, 0x3B343A8Fu, 0x43FA6512u, 0x6BBFAF99u, 0x29E95A0Bu, 0x01AC9080u,
    0x7962CF1Du, 0x51270596u, 0x6640A41Au, 0x4E056E91u, 0x36CB310Cu, 0x1E8EFB87u,
    0x5CD80E15u, 0x749DC49Eu, 0x0C539B03u, 0x24165188u, 0x629CD81Bu, 0x4AD91290u,
    0x32174D0Du, 0x1A528786u, 0x58047214u, 0x7041B89Fu, 0x088FE702u, 0x20CA2D89u,
    0x17AD8C05u, 0x3FE8468Eu, 0x47261913u, 0x6F63D398u, 0x2D35260Au, 0x0570EC81u,
    0x7DBEB31Cu, 0x55FB7997u, 0x4DC7C011u, 0x65820A9Au, 0x1D4C5507u, 0x35099F8Cu,
    0x775F6A1Eu, 0x5F1AA095u, 0x27D4FF08u, 0x0F913583u, 0x38F6940Fu, 0x10B35E84u,
    0x687D0119u, 0x4038CB92u, 0x026E3E00u, 0x2A2BF48Bu, 0x52E5AB16u, 0x7AA0619Du,
    0x3C2AE80Eu, 0x146F2285u, 0x6CA17D18u, 0x44E4B793u, 0x06B24201u, 0x2EF7888Au,
    0x5639D717u, 0x7E7C1D9Cu, 0x491BBC10u, 0x615E769Bu, 0x19902906u, 0x31D5E38Du,
    0x7383161Fu, 0x5BC6DC94u, 0x23088309u, 0x0B4D4982u, 0x3592100Cu, 0x1DD7DA87u,
    0x6519851Au, 0x4D5C4F91u, 0x0F0ABA03u, 0x274F7088u, 0x5F812F15u, 0x77C4E59Eu,
    0x40A34412u, 0x68E68E99u, 0x1028D104u, 0x386D1B8Fu, 0x7A3BEE1Du, 0x527E2496u,
    0x2AB07B0Bu, 0x02F5B180u, 0x447F3813u, 0x6C3AF298u, 0x14F4AD05u, 0x3CB1678Eu,
    0x7EE7921Cu, 0x56A25897u, 0x2E6C070Au, 0x0629CD81u, 0x314E6C0Du, 0x190BA686u,
    0x61C5F91Bu, 0x49803390u, 0x0BD6C602u, 0x23930C89u, 0x5B5D5314u, 0x7318999Fu,
    0x26E3E008u, 0x0EA62A83u, 0x7668751Eu, 0x5E2DBF95u, 0x1C7B4A07u, 0x343E808Cu,
    0x4CF0DF11u, 0x64B5159Au, 0x53D2B416u, 0x7B977E9Du, 0x03592100u, 0x2B1CEB8Bu,
    0x694A1E19u, 0x410FD492u, 0x39C18B0Fu, 0x11844184u, 0x570EC817u, 0x7F4B029Cu,
    0x07855D01u, 0x2FC0978Au, 0x6D966218u, 0x45D3A893u, 0x3D1DF70Eu, 0x15583D85u,
    0x223F9C09u, 0x0A7A5682u, 0x72B4091Fu, 0x5AF1C394u, 0x18A73606u, 0x30E2FC8Du,
    0x482CA310u, 0x6069699Bu, 0x5EB63015u, 0x76F3FA9Eu, 0x0E3DA503u, 0x26786F88u,
    0x642E9A1Au, 0x4C6B5091u, 0x34A50F0Cu, 0x1CE0C587u, 0x2B87640Bu, 0x03C2AE80u,
    0x7B0CF11Du, 0x53493B96u, 0x111FCE04u, 0x395A048Fu, 0x41945B12u, 0x69D19199u,
    0x2F5B180Au, 0x071ED281u, 0x7FD08D1Cu, 0x57954797u, 0x15C3B205u, 0x3D86788Eu,
    0x45482713u, 0x6D0DED98u, 0x5A6A4C14u, 0x722F869Fu, 0x0AE1D902u, 0x22A41389u,
    0x60F2E61Bu, 0x48B72C90u, 0x3079730Du, 0x183CB986u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class VoiceWriterEx {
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
class BucketReader {
public:
    BucketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelRecord {
    uint16_t team{};
    float posX{};
    float posZ{};
    uint64_t state{};
    int32_t score{};
    uint8_t tick{};
};
inline void write(VoiceWriterEx& w, const PixelRecord& s) {
    w.writeVarint(0x8B34);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(BucketReader& r, PixelRecord& s) {
    if (r.readVarint() != 0x8B34u) return false;
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

enum class LayerKindLocal : uint16_t {
    Visible = 0,
    Acked = 1,
    Stalled = 4,
    Open = 6,
    Pending = 16,
    Shared = 5,
    Occluded = 12,
    Lost = 14,
    Reliable = 32,
    Awake = 36,
    Queued = 40,
    Streaming = 22,
    Clean = 48,
    Closed = 13,
    Sensor = 15,
    Ready = 17,
    OneShot = 64,
    Draining = 18,
    Sequenced = 72,
    Corrected = 19,
    None = 20,
    Kinematic = 84,
    Ordered = 88,
    Duplicate = 23,
    Late = 49,
    Trigger = 25,
    Authoritative = 104,
    Idle = 27,
    Dynamic = 28,
    Muted = 58,
    Ducked = 60,
    Staged = 62,
    Dirty = 33,
    Static = 132,
    Unreliable = 34,
    Sleeping = 70,
    Looping = 37,
    Culled = 74
};
inline const char* toString(LayerKindLocal v) {
    switch (v) {
        case LayerKindLocal::Visible: return "Visible";
        case LayerKindLocal::Acked: return "Acked";
        case LayerKindLocal::Stalled: return "Stalled";
        case LayerKindLocal::Open: return "Open";
        case LayerKindLocal::Pending: return "Pending";
        case LayerKindLocal::Shared: return "Shared";
        case LayerKindLocal::Occluded: return "Occluded";
        case LayerKindLocal::Lost: return "Lost";
        case LayerKindLocal::Reliable: return "Reliable";
        case LayerKindLocal::Awake: return "Awake";
        case LayerKindLocal::Queued: return "Queued";
        case LayerKindLocal::Streaming: return "Streaming";
        case LayerKindLocal::Clean: return "Clean";
        case LayerKindLocal::Closed: return "Closed";
        case LayerKindLocal::Sensor: return "Sensor";
        case LayerKindLocal::Ready: return "Ready";
        case LayerKindLocal::OneShot: return "OneShot";
        case LayerKindLocal::Draining: return "Draining";
        case LayerKindLocal::Sequenced: return "Sequenced";
        case LayerKindLocal::Corrected: return "Corrected";
        case LayerKindLocal::None: return "None";
        case LayerKindLocal::Kinematic: return "Kinematic";
        case LayerKindLocal::Ordered: return "Ordered";
        case LayerKindLocal::Duplicate: return "Duplicate";
        case LayerKindLocal::Late: return "Late";
        case LayerKindLocal::Trigger: return "Trigger";
        case LayerKindLocal::Authoritative: return "Authoritative";
        case LayerKindLocal::Idle: return "Idle";
        case LayerKindLocal::Dynamic: return "Dynamic";
        case LayerKindLocal::Muted: return "Muted";
        case LayerKindLocal::Ducked: return "Ducked";
        case LayerKindLocal::Staged: return "Staged";
        case LayerKindLocal::Dirty: return "Dirty";
        case LayerKindLocal::Static: return "Static";
        case LayerKindLocal::Unreliable: return "Unreliable";
        case LayerKindLocal::Sleeping: return "Sleeping";
        case LayerKindLocal::Looping: return "Looping";
        case LayerKindLocal::Culled: return "Culled";
    }
    return "?";
}

// NodeSinkLite: ring of formatted log records; oldest overwritten when full.
class NodeSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class BucketModeStable : uint16_t {
    Resolved = 0,
    Unreliable = 4,
    Faded = 2,
    Duplicate = 3,
    Reliable = 8,
    Authoritative = 5,
    Muted = 6,
    Open = 7,
    Sleeping = 9,
    Interpolated = 18,
    Looping = 10,
    Locked = 11,
    Evicted = 12,
    Sensor = 52,
    Streaming = 14,
    Awake = 60,
    Clean = 16,
    Ordered = 17,
    Trigger = 19,
    Late = 76,
    Static = 80,
    Idle = 84,
    Pending = 22,
    Queued = 92,
    Occluded = 48,
    Shared = 100,
    Unique = 26,
    Ducked = 54,
    Retired = 56,
    OneShot = 29,
    Ready = 120
};
inline const char* toString(BucketModeStable v) {
    switch (v) {
        case BucketModeStable::Resolved: return "Resolved";
        case BucketModeStable::Unreliable: return "Unreliable";
        case BucketModeStable::Faded: return "Faded";
        case BucketModeStable::Duplicate: return "Duplicate";
        case BucketModeStable::Reliable: return "Reliable";
        case BucketModeStable::Authoritative: return "Authoritative";
        case BucketModeStable::Muted: return "Muted";
        case BucketModeStable::Open: return "Open";
        case BucketModeStable::Sleeping: return "Sleeping";
        case BucketModeStable::Interpolated: return "Interpolated";
        case BucketModeStable::Looping: return "Looping";
        case BucketModeStable::Locked: return "Locked";
        case BucketModeStable::Evicted: return "Evicted";
        case BucketModeStable::Sensor: return "Sensor";
        case BucketModeStable::Streaming: return "Streaming";
        case BucketModeStable::Awake: return "Awake";
        case BucketModeStable::Clean: return "Clean";
        case BucketModeStable::Ordered: return "Ordered";
        case BucketModeStable::Trigger: return "Trigger";
        case BucketModeStable::Late: return "Late";
        case BucketModeStable::Static: return "Static";
        case BucketModeStable::Idle: return "Idle";
        case BucketModeStable::Pending: return "Pending";
        case BucketModeStable::Queued: return "Queued";
        case BucketModeStable::Occluded: return "Occluded";
        case BucketModeStable::Shared: return "Shared";
        case BucketModeStable::Unique: return "Unique";
        case BucketModeStable::Ducked: return "Ducked";
        case BucketModeStable::Retired: return "Retired";
        case BucketModeStable::OneShot: return "OneShot";
        case BucketModeStable::Ready: return "Ready";
    }
    return "?";
}

class RegionWriter {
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
class BucketReaderLite {
public:
    BucketReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsgLocal {
    uint16_t anim{};
    uint64_t score{};
    uint8_t mask{};
    uint32_t weapon{};
    uint16_t entityId{};
};
inline void write(RegionWriter& w, const ChunkMsgLocal& s) {
    w.writeVarint(0x9184);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
}
inline bool read(BucketReaderLite& r, ChunkMsgLocal& s) {
    if (r.readVarint() != 0x9184u) return false;
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    s.entityId = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

class SpanWriterLinear {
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
class HandleReader {
public:
    HandleReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketMsgMt {
    float velX{};
    uint64_t seq{};
    float posX{};
    int32_t entityId{};
    float yaw{};
    float velZ{};
    int32_t tick{};
    float velY{};
};
inline void write(SpanWriterLinear& w, const SocketMsgMt& s) {
    w.writeVarint(0x78AF);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
}
inline bool read(HandleReader& r, SocketMsgMt& s) {
    if (r.readVarint() != 0x78AFu) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// FrameTable: reflected CRC table for polynomial 0xA993CAF5.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0xC4B55285u, 0xDA4D30E1u, 0x1EF86264u, 0xE7BDF429u, 0x2308A6ACu,
    0x3DF0C4C8u, 0xF945964Du, 0x9C5C7DB9u, 0x58E92F3Cu, 0x46114D58u, 0x82A41FDDu,
    0x7BE18990u, 0xBF54DB15u, 0xA1ACB971u, 0x6519EBF4u, 0x6B9F6E99u, 0xAF2A3C1Cu,
    0xB1D25E78u, 0x75670CFDu, 0x8C229AB0u, 0x4897C835u, 0x566FAA51u, 0x92DAF8D4u,
    0xF7C31320u, 0x337641A5u, 0x2D8E23C1u, 0xE93B7144u, 0x107EE709u, 0xD4CBB58Cu,
    0xCA33D7E8u, 0x0E86856Du, 0xD73EDD32u, 0x138B8FB7u, 0x0D73EDD3u, 0xC9C6BF56u,
    0x3083291Bu, 0xF4367B9Eu, 0xEACE19FAu, 0x2E7B4B7Fu, 0x4B62A08Bu, 0x8FD7F20Eu,
    0x912F906Au, 0x559AC2EFu, 0xACDF54A2u, 0x686A0627u, 0x76926443u, 0xB22736C6u,
    0xBCA1B3ABu, 0x7814E12Eu, 0x66EC834Au, 0xA259D1CFu, 0x5B1C4782u, 0x9FA91507u,
    0x81517763u, 0x45E425E6u, 0x20FDCE12u, 0xE4489C97u, 0xFAB0FEF3u, 0x3E05AC76u,
    0xC7403A3Bu, 0x03F568BEu, 0x1D0D0ADAu, 0xD9B8585Fu, 0xFD5A2F8Fu, 0x39EF7D0Au,
    0x27171F6Eu, 0xE3A24DEBu, 0x1AE7DBA6u, 0xDE528923u, 0xC0AAEB47u, 0x041FB9C2u,
    0x61065236u, 0xA5B300B3u, 0xBB4B62D7u, 0x7FFE3052u, 0x86BBA61Fu, 0x420EF49Au,
    0x5CF696FEu, 0x9843C47Bu, 0x96C54116u, 0x52701393u, 0x4C8871F7u, 0x883D2372u,
    0x7178B53Fu, 0xB5CDE7BAu, 0xAB3585DEu, 0x6F80D75Bu, 0x0A993CAFu, 0xCE2C6E2Au,
    0xD0D40C4Eu, 0x14615ECBu, 0xED24C886u, 0x29919A03u, 0x3769F867u, 0xF3DCAAE2u,
    0x2A64F2BDu, 0xEED1A038u, 0xF029C25Cu, 0x349C90D9u, 0xCDD90694u, 0x096C5411u,
    0x17943675u, 0xD32164F0u, 0xB6388F04u, 0x728DDD81u, 0x6C75BFE5u, 0xA8C0ED60u,
    0x51857B2Du, 0x953029A8u, 0x8BC84BCCu, 0x4F7D1949u, 0x41FB9C24u, 0x854ECEA1u,
    0x9BB6ACC5u, 0x5F03FE40u, 0xA646680Du, 0x62F33A88u, 0x7C0B58ECu, 0xB8BE0A69u,
    0xDDA7E19Du, 0x1912B318u, 0x07EAD17Cu, 0xC35F83F9u, 0x3A1A15B4u, 0xFEAF4731u,
    0xE0572555u, 0x24E277D0u, 0xA993CAF5u, 0x6D269870u, 0x73DEFA14u, 0xB76BA891u,
    0x4E2E3EDCu, 0x8A9B6C59u, 0x94630E3Du, 0x50D65CB8u, 0x35CFB74Cu, 0xF17AE5C9u,
    0xEF8287ADu, 0x2B37D528u, 0xD2724365u, 0x16C711E0u, 0x083F7384u, 0xCC8A2101u,
    0xC20CA46Cu, 0x06B9F6E9u, 0x1841948Du, 0xDCF4C608u, 0x25B15045u, 0xE10402C0u,
    0xFFFC60A4u, 0x3B493221u, 0x5E50D9D5u, 0x9AE58B50u, 0x841DE934u, 0x40A8BBB1u,
    0xB9ED2DFCu, 0x7D587F79u, 0x63A01D1Du, 0xA7154F98u, 0x7EAD17C7u, 0xBA184542u,
    0xA4E02726u, 0x605575A3u, 0x9910E3EEu, 0x5DA5B16Bu, 0x435DD30Fu, 0x87E8818Au,
    0xE2F16A7Eu, 0x264438FBu, 0x38BC5A9Fu, 0xFC09081Au, 0x054C9E57u, 0xC1F9CCD2u,
    0xDF01AEB6u, 0x1BB4FC33u, 0x1532795Eu, 0xD1872BDBu, 0xCF7F49BFu, 0x0BCA1B3Au,
    0xF28F8D77u, 0x363ADFF2u, 0x28C2BD96u, 0xEC77EF13u, 0x896E04E7u, 0x4DDB5662u,
    0x53233406u, 0x97966683u, 0x6ED3F0CEu, 0xAA66A24Bu, 0xB49EC02Fu, 0x702B92AAu,
    0x54C9E57Au, 0x907CB7FFu, 0x8E84D59Bu, 0x4A31871Eu, 0xB3741153u, 0x77C143D6u,
    0x693921B2u, 0xAD8C7337u, 0xC89598C3u, 0x0C20CA46u, 0x12D8A822u, 0xD66DFAA7u,
    0x2F286CEAu, 0xEB9D3E6Fu, 0xF5655C0Bu, 0x31D00E8Eu, 0x3F568BE3u, 0xFBE3D966u,
    0xE51BBB02u, 0x21AEE987u, 0xD8EB7FCAu, 0x1C5E2D4Fu, 0x02A64F2Bu, 0xC6131DAEu,
    0xA30AF65Au, 0x67BFA4DFu, 0x7947C6BBu, 0xBDF2943Eu, 0x44B70273u, 0x800250F6u,
    0x9EFA3292u, 0x5A4F6017u, 0x83F73848u, 0x47426ACDu, 0x59BA08A9u, 0x9D0F5A2Cu,
    0x644ACC61u, 0xA0FF9EE4u, 0xBE07FC80u, 0x7AB2AE05u, 0x1FAB45F1u, 0xDB1E1774u,
    0xC5E67510u, 0x01532795u, 0xF816B1D8u, 0x3CA3E35Du, 0x225B8139u, 0xE6EED3BCu,
    0xE86856D1u, 0x2CDD0454u, 0x32256630u, 0xF69034B5u, 0x0FD5A2F8u, 0xCB60F07Du,
    0xD5989219u, 0x112DC09Cu, 0x74342B68u, 0xB08179EDu, 0xAE791B89u, 0x6ACC490Cu,
    0x9389DF41u, 0x573C8DC4u, 0x49C4EFA0u, 0x8D71BD25u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
