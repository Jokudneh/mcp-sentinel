// src/net/schema/cell_pool_02a2.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <string>
#include <utility>
#include <atomic>
#include <mutex>
#include <vector>
#include <new>
#include <condition_variable>
#include <cmath>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_02a2 = "41.30-beta";

inline uint32_t hashFrameMixLite(const void* data, size_t n, uint32_t seed = 0xAE2D4BC7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3C7E0D1Bu; k = (k << 11) | (k >> 21); k *= 0x6F3896F7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x235472F8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3C7E0D1Bu; t = (t << 11) | (t >> 21); t *= 0x6F3896F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ShardState : uint16_t {
    Trigger = 0,
    Sleeping = 1,
    Static = 2,
    Authoritative = 3,
    Resident = 16,
    Streaming = 5,
    Clean = 24,
    Sensor = 28,
    Locked = 32,
    Lost = 18,
    Unique = 40,
    Stalled = 44,
    Ducked = 25,
    Dirty = 13,
    Corrected = 14,
    Kinematic = 30,
    Evicted = 17,
    Acked = 19,
    Late = 72,
    OneShot = 38,
    Ready = 20,
    Sequenced = 42,
    Predicted = 45,
    Shared = 92,
    Muted = 26,
    Draining = 27,
    Looping = 52,
    Visible = 54,
    Staged = 56,
    Closed = 58,
    Dynamic = 31,
    Idle = 124
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Trigger: return "Trigger";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Static: return "Static";
        case ShardState::Authoritative: return "Authoritative";
        case ShardState::Resident: return "Resident";
        case ShardState::Streaming: return "Streaming";
        case ShardState::Clean: return "Clean";
        case ShardState::Sensor: return "Sensor";
        case ShardState::Locked: return "Locked";
        case ShardState::Lost: return "Lost";
        case ShardState::Unique: return "Unique";
        case ShardState::Stalled: return "Stalled";
        case ShardState::Ducked: return "Ducked";
        case ShardState::Dirty: return "Dirty";
        case ShardState::Corrected: return "Corrected";
        case ShardState::Kinematic: return "Kinematic";
        case ShardState::Evicted: return "Evicted";
        case ShardState::Acked: return "Acked";
        case ShardState::Late: return "Late";
        case ShardState::OneShot: return "OneShot";
        case ShardState::Ready: return "Ready";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Predicted: return "Predicted";
        case ShardState::Shared: return "Shared";
        case ShardState::Muted: return "Muted";
        case ShardState::Draining: return "Draining";
        case ShardState::Looping: return "Looping";
        case ShardState::Visible: return "Visible";
        case ShardState::Staged: return "Staged";
        case ShardState::Closed: return "Closed";
        case ShardState::Dynamic: return "Dynamic";
        case ShardState::Idle: return "Idle";
    }
    return "?";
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
class TileReaderSparse {
public:
    TileReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeMsgEx {
    uint16_t entityId{};
    uint32_t tick{};
    uint16_t score{};
    float velY{};
    int32_t team{};
    int32_t flags{};
    uint32_t weapon{};
};
inline void write(PixelWriter& w, const ProbeMsgEx& s) {
    w.writeVarint(0x44A5);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
}
inline bool read(TileReaderSparse& r, ProbeMsgEx& s) {
    if (r.readVarint() != 0x44A5u) return false;
    s.entityId = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<uint32_t>(r.readBits(16));
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.team = static_cast<int32_t>(r.readBits(8));
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// VoiceTableMt: reflected CRC table for polynomial 0x6BB06551.
static const uint32_t kVoiceTableMt[256] = {
    0x00000000u, 0x57817F73u, 0x78623445u, 0x2FE34B36u, 0x27A4A229u, 0x7025DD5Au,
    0x5FC6966Cu, 0x0847E91Fu, 0x4F494452u, 0x18C83B21u, 0x372B7017u, 0x60AA0F64u,
    0x68EDE67Bu, 0x3F6C9908u, 0x108FD23Eu, 0x470EAD4Du, 0x49F24207u, 0x1E733D74u,
    0x31907642u, 0x66110931u, 0x6E56E02Eu, 0x39D79F5Du, 0x1634D46Bu, 0x41B5AB18u,
    0x06BB0655u, 0x513A7926u, 0x7ED93210u, 0x29584D63u, 0x211FA47Cu, 0x769EDB0Fu,
    0x597D9039u, 0x0EFCEF4Au, 0x44844EADu, 0x130531DEu, 0x3CE67AE8u, 0x6B67059Bu,
    0x6320EC84u, 0x34A193F7u, 0x1B42D8C1u, 0x4CC3A7B2u, 0x0BCD0AFFu, 0x5C4C758Cu,
    0x73AF3EBAu, 0x242E41C9u, 0x2C69A8D6u, 0x7BE8D7A5u, 0x540B9C93u, 0x038AE3E0u,
    0x0D760CAAu, 0x5AF773D9u, 0x751438EFu, 0x2295479Cu, 0x2AD2AE83u, 0x7D53D1F0u,
    0x52B09AC6u, 0x0531E5B5u, 0x423F48F8u, 0x15BE378Bu, 0x3A5D7CBDu, 0x6DDC03CEu,
    0x659BEAD1u, 0x321A95A2u, 0x1DF9DE94u, 0x4A78A1E7u, 0x5E6857F9u, 0x09E9288Au,
    0x260A63BCu, 0x718B1CCFu, 0x79CCF5D0u, 0x2E4D8AA3u, 0x01AEC195u, 0x562FBEE6u,
    0x112113ABu, 0x46A06CD8u, 0x694327EEu, 0x3EC2589Du, 0x3685B182u, 0x6104CEF1u,
    0x4EE785C7u, 0x1966FAB4u, 0x179A15FEu, 0x401B6A8Du, 0x6FF821BBu, 0x38795EC8u,
    0x303EB7D7u, 0x67BFC8A4u, 0x485C8392u, 0x1FDDFCE1u, 0x58D351ACu, 0x0F522EDFu,
    0x20B165E9u, 0x77301A9Au, 0x7F77F385u, 0x28F68CF6u, 0x0715C7C0u, 0x5094B8B3u,
    0x1AEC1954u, 0x4D6D6627u, 0x628E2D11u, 0x350F5262u, 0x3D48BB7Du, 0x6AC9C40Eu,
    0x452A8F38u, 0x12ABF04Bu, 0x55A55D06u, 0x02242275u, 0x2DC76943u, 0x7A461630u,
    0x7201FF2Fu, 0x2580805Cu, 0x0A63CB6Au, 0x5DE2B419u, 0x531E5B53u, 0x049F2420u,
    0x2B7C6F16u, 0x7CFD1065u, 0x74BAF97Au, 0x233B8609u, 0x0CD8CD3Fu, 0x5B59B24Cu,
    0x1C571F01u, 0x4BD66072u, 0x64352B44u, 0x33B45437u, 0x3BF3BD28u, 0x6C72C25Bu,
    0x4391896Du, 0x1410F61Eu, 0x6BB06551u, 0x3C311A22u, 0x13D25114u, 0x44532E67u,
    0x4C14C778u, 0x1B95B80Bu, 0x3476F33Du, 0x63F78C4Eu, 0x24F92103u, 0x73785E70u,
    0x5C9B1546u, 0x0B1A6A35u, 0x035D832Au, 0x54DCFC59u, 0x7B3FB76Fu, 0x2CBEC81Cu,
    0x22422756u, 0x75C35825u, 0x5A201313u, 0x0DA16C60u, 0x05E6857Fu, 0x5267FA0Cu,
    0x7D84B13Au, 0x2A05CE49u, 0x6D0B6304u, 0x3A8A1C77u, 0x15695741u, 0x42E82832u,
    0x4AAFC12Du, 0x1D2EBE5Eu, 0x32CDF568u, 0x654C8A1Bu, 0x2F342BFCu, 0x78B5548Fu,
    0x57561FB9u, 0x00D760CAu, 0x089089D5u, 0x5F11F6A6u, 0x70F2BD90u, 0x2773C2E3u,
    0x607D6FAEu, 0x37FC10DDu, 0x181F5BEBu, 0x4F9E2498u, 0x47D9CD87u, 0x1058B2F4u,
    0x3FBBF9C2u, 0x683A86B1u, 0x66C669FBu, 0x31471688u, 0x1EA45DBEu, 0x492522CDu,
    0x4162CBD2u, 0x16E3B4A1u, 0x3900FF97u, 0x6E8180E4u, 0x298F2DA9u, 0x7E0E52DAu,
    0x51ED19ECu, 0x066C669Fu, 0x0E2B8F80u, 0x59AAF0F3u, 0x7649BBC5u, 0x21C8C4B6u,
    0x35D832A8u, 0x62594DDBu, 0x4DBA06EDu, 0x1A3B799Eu, 0x127C9081u, 0x45FDEFF2u,
    0x6A1EA4C4u, 0x3D9FDBB7u, 0x7A9176FAu, 0x2D100989u, 0x02F342BFu, 0x55723DCCu,
    0x5D35D4D3u, 0x0AB4ABA0u, 0x2557E096u, 0x72D69FE5u, 0x7C2A70AFu, 0x2BAB0FDCu,
    0x044844EAu, 0x53C93B99u, 0x5B8ED286u, 0x0C0FADF5u, 0x23ECE6C3u, 0x746D99B0u,
    0x336334FDu, 0x64E24B8Eu, 0x4B0100B8u, 0x1C807FCBu, 0x14C796D4u, 0x4346E9A7u,
    0x6CA5A291u, 0x3B24DDE2u, 0x715C7C05u, 0x26DD0376u, 0x093E4840u, 0x5EBF3733u,
    0x56F8DE2Cu, 0x0179A15Fu, 0x2E9AEA69u, 0x791B951Au, 0x3E153857u, 0x69944724u,
    0x46770C12u, 0x11F67361u, 0x19B19A7Eu, 0x4E30E50Du, 0x61D3AE3Bu, 0x3652D148u,
    0x38AE3E02u, 0x6F2F4171u, 0x40CC0A47u, 0x174D7534u, 0x1F0A9C2Bu, 0x488BE358u,
    0x6768A86Eu, 0x30E9D71Du, 0x77E77A50u, 0x20660523u, 0x0F854E15u, 0x58043166u,
    0x5043D879u, 0x07C2A70Au, 0x2821EC3Cu, 0x7FA0934Fu,
};
inline uint32_t crcVoiceTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
