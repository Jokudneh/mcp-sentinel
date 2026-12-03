// src/net/schema/channel_scheduler_0074.cpp
// ath engine 41.30-beta -- net/schema
#include <array>
#include <condition_variable>
#include <cstdint>
#include <string>
#include <cmath>
#include <atomic>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_0074 = "41.30-beta";

// BucketTable: reflected CRC table for polynomial 0xAA5CC3D5.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x932F47CCu, 0x72E70833u, 0xE1C84FFFu, 0xE5CE1066u, 0x76E157AAu,
    0x97291855u, 0x04065F99u, 0x9F25A767u, 0x0C0AE0ABu, 0xEDC2AF54u, 0x7EEDE898u,
    0x7AEBB701u, 0xE9C4F0CDu, 0x080CBF32u, 0x9B23F8FEu, 0x6AF2C965u, 0xF9DD8EA9u,
    0x1815C156u, 0x8B3A869Au, 0x8F3CD903u, 0x1C139ECFu, 0xFDDBD130u, 0x6EF496FCu,
    0xF5D76E02u, 0x66F829CEu, 0x87306631u, 0x141F21FDu, 0x10197E64u, 0x833639A8u,
    0x62FE7657u, 0xF1D1319Bu, 0xD5E592CAu, 0x46CAD506u, 0xA7029AF9u, 0x342DDD35u,
    0x302B82ACu, 0xA304C560u, 0x42CC8A9Fu, 0xD1E3CD53u, 0x4AC035ADu, 0xD9EF7261u,
    0x38273D9Eu, 0xAB087A52u, 0xAF0E25CBu, 0x3C216207u, 0xDDE92DF8u, 0x4EC66A34u,
    0xBF175BAFu, 0x2C381C63u, 0xCDF0539Cu, 0x5EDF1450u, 0x5AD94BC9u, 0xC9F60C05u,
    0x283E43FAu, 0xBB110436u, 0x2032FCC8u, 0xB31DBB04u, 0x52D5F4FBu, 0xC1FAB337u,
    0xC5FCECAEu, 0x56D3AB62u, 0xB71BE49Du, 0x2434A351u, 0xFF72A23Fu, 0x6C5DE5F3u,
    0x8D95AA0Cu, 0x1EBAEDC0u, 0x1ABCB259u, 0x8993F595u, 0x685BBA6Au, 0xFB74FDA6u,
    0x60570558u, 0xF3784294u, 0x12B00D6Bu, 0x819F4AA7u, 0x8599153Eu, 0x16B652F2u,
    0xF77E1D0Du, 0x64515AC1u, 0x95806B5Au, 0x06AF2C96u, 0xE7676369u, 0x744824A5u,
    0x704E7B3Cu, 0xE3613CF0u, 0x02A9730Fu, 0x918634C3u, 0x0AA5CC3Du, 0x998A8BF1u,
    0x7842C40Eu, 0xEB6D83C2u, 0xEF6BDC5Bu, 0x7C449B97u, 0x9D8CD468u, 0x0EA393A4u,
    0x2A9730F5u, 0xB9B87739u, 0x587038C6u, 0xCB5F7F0Au, 0xCF592093u, 0x5C76675Fu,
    0xBDBE28A0u, 0x2E916F6Cu, 0xB5B29792u, 0x269DD05Eu, 0xC7559FA1u, 0x547AD86Du,
    0x507C87F4u, 0xC353C038u, 0x229B8FC7u, 0xB1B4C80Bu, 0x4065F990u, 0xD34ABE5Cu,
    0x3282F1A3u, 0xA1ADB66Fu, 0xA5ABE9F6u, 0x3684AE3Au, 0xD74CE1C5u, 0x4463A609u,
    0xDF405EF7u, 0x4C6F193Bu, 0xADA756C4u, 0x3E881108u, 0x3A8E4E91u, 0xA9A1095Du,
    0x486946A2u, 0xDB46016Eu, 0xAA5CC3D5u, 0x39738419u, 0xD8BBCBE6u, 0x4B948C2Au,
    0x4F92D3B3u, 0xDCBD947Fu, 0x3D75DB80u, 0xAE5A9C4Cu, 0x357964B2u, 0xA656237Eu,
    0x479E6C81u, 0xD4B12B4Du, 0xD0B774D4u, 0x43983318u, 0xA2507CE7u, 0x317F3B2Bu,
    0xC0AE0AB0u, 0x53814D7Cu, 0xB2490283u, 0x2166454Fu, 0x25601AD6u, 0xB64F5D1Au,
    0x578712E5u, 0xC4A85529u, 0x5F8BADD7u, 0xCCA4EA1Bu, 0x2D6CA5E4u, 0xBE43E228u,
    0xBA45BDB1u, 0x296AFA7Du, 0xC8A2B582u, 0x5B8DF24Eu, 0x7FB9511Fu, 0xEC9616D3u,
    0x0D5E592Cu, 0x9E711EE0u, 0x9A774179u, 0x095806B5u, 0xE890494Au, 0x7BBF0E86u,
    0xE09CF678u, 0x73B3B1B4u, 0x927BFE4Bu, 0x0154B987u, 0x0552E61Eu, 0x967DA1D2u,
    0x77B5EE2Du, 0xE49AA9E1u, 0x154B987Au, 0x8664DFB6u, 0x67AC9049u, 0xF483D785u,
    0xF085881Cu, 0x63AACFD0u, 0x8262802Fu, 0x114DC7E3u, 0x8A6E3F1Du, 0x194178D1u,
    0xF889372Eu, 0x6BA670E2u, 0x6FA02F7Bu, 0xFC8F68B7u, 0x1D472748u, 0x8E686084u,
    0x552E61EAu, 0xC6012626u, 0x27C969D9u, 0xB4E62E15u, 0xB0E0718Cu, 0x23CF3640u,
    0xC20779BFu, 0x51283E73u, 0xCA0BC68Du, 0x59248141u, 0xB8ECCEBEu, 0x2BC38972u,
    0x2FC5D6EBu, 0xBCEA9127u, 0x5D22DED8u, 0xCE0D9914u, 0x3FDCA88Fu, 0xACF3EF43u,
    0x4D3BA0BCu, 0xDE14E770u, 0xDA12B8E9u, 0x493DFF25u, 0xA8F5B0DAu, 0x3BDAF716u,
    0xA0F90FE8u, 0x33D64824u, 0xD21E07DBu, 0x41314017u, 0x45371F8Eu, 0xD6185842u,
    0x37D017BDu, 0xA4FF5071u, 0x80CBF320u, 0x13E4B4ECu, 0xF22CFB13u, 0x6103BCDFu,
    0x6505E346u, 0xF62AA48Au, 0x17E2EB75u, 0x84CDACB9u, 0x1FEE5447u, 0x8CC1138Bu,
    0x6D095C74u, 0xFE261BB8u, 0xFA204421u, 0x690F03EDu, 0x88C74C12u, 0x1BE80BDEu,
    0xEA393A45u, 0x79167D89u, 0x98DE3276u, 0x0BF175BAu, 0x0FF72A23u, 0x9CD86DEFu,
    0x7D102210u, 0xEE3F65DCu, 0x751C9D22u, 0xE633DAEEu, 0x07FB9511u, 0x94D4D2DDu,
    0x90D28D44u, 0x03FDCA88u, 0xE2358577u, 0x711AC2BBu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class TicketWriterEx {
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
class ProbeReaderStable {
public:
    ProbeReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorState {
    uint8_t tick{};
    uint64_t health{};
    int32_t weapon{};
    float pitch{};
    float velZ{};
    float posY{};
};
inline void write(TicketWriterEx& w, const AnchorState& s) {
    w.writeVarint(0x5397);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
}
inline bool read(ProbeReaderStable& r, AnchorState& s) {
    if (r.readVarint() != 0x5397u) return false;
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

class LayerWriterLocal {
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
class ChunkReaderShared {
public:
    ChunkReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsg {
    uint32_t flags{};
    float velZ{};
    float yaw{};
    uint8_t weapon{};
    uint16_t lod{};
    uint8_t mask{};
    uint8_t health{};
    float velX{};
};
inline void write(LayerWriterLocal& w, const ChunkMsg& s) {
    w.writeVarint(0xEF78);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
}
inline bool read(ChunkReaderShared& r, ChunkMsg& s) {
    if (r.readVarint() != 0xEF78u) return false;
    s.flags = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

enum class BatchMode : uint16_t {
    Evicted = 0,
    Queued = 4,
    Pending = 2,
    Reliable = 3,
    Clean = 5,
    Interpolated = 10,
    Duplicate = 24,
    Closed = 14,
    Kinematic = 32,
    Locked = 36,
    Resolved = 40,
    Awake = 44,
    Acked = 12,
    Ready = 52,
    Ducked = 15,
    Shared = 30,
    Muted = 16,
    Corrected = 17,
    Retired = 18,
    Open = 76,
    Static = 80,
    Dynamic = 21,
    Draining = 88,
    Looping = 92,
    Sensor = 48,
    Faded = 100,
    Lost = 26,
    Visible = 27,
    OneShot = 28
};
inline const char* toString(BatchMode v) {
    switch (v) {
        case BatchMode::Evicted: return "Evicted";
        case BatchMode::Queued: return "Queued";
        case BatchMode::Pending: return "Pending";
        case BatchMode::Reliable: return "Reliable";
        case BatchMode::Clean: return "Clean";
        case BatchMode::Interpolated: return "Interpolated";
        case BatchMode::Duplicate: return "Duplicate";
        case BatchMode::Closed: return "Closed";
        case BatchMode::Kinematic: return "Kinematic";
        case BatchMode::Locked: return "Locked";
        case BatchMode::Resolved: return "Resolved";
        case BatchMode::Awake: return "Awake";
        case BatchMode::Acked: return "Acked";
        case BatchMode::Ready: return "Ready";
        case BatchMode::Ducked: return "Ducked";
        case BatchMode::Shared: return "Shared";
        case BatchMode::Muted: return "Muted";
        case BatchMode::Corrected: return "Corrected";
        case BatchMode::Retired: return "Retired";
        case BatchMode::Open: return "Open";
        case BatchMode::Static: return "Static";
        case BatchMode::Dynamic: return "Dynamic";
        case BatchMode::Draining: return "Draining";
        case BatchMode::Looping: return "Looping";
        case BatchMode::Sensor: return "Sensor";
        case BatchMode::Faded: return "Faded";
        case BatchMode::Lost: return "Lost";
        case BatchMode::Visible: return "Visible";
        case BatchMode::OneShot: return "OneShot";
    }
    return "?";
}

class InputWriterLinear {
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
class AnchorReaderEx {
public:
    AnchorReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketRecordSparse {
    uint16_t tick{};
    uint16_t armor{};
    int32_t team{};
    float pitch{};
    float velY{};
    float posX{};
    uint64_t state{};
    uint8_t weapon{};
    float posZ{};
};
inline void write(InputWriterLinear& w, const SocketRecordSparse& s) {
    w.writeVarint(0x2B6A);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
}
inline bool read(AnchorReaderEx& r, SocketRecordSparse& s) {
    if (r.readVarint() != 0x2B6Au) return false;
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<int32_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

enum class SocketMode : uint16_t {
    Duplicate = 0,
    Dirty = 2,
    Pending = 4,
    Lost = 3,
    Culled = 8,
    Evicted = 20,
    Draining = 6,
    Muted = 7,
    Sleeping = 32,
    Retired = 9,
    Visible = 10,
    Shared = 44,
    Predicted = 48,
    None = 13,
    Reliable = 14,
    Looping = 15,
    Open = 64,
    Kinematic = 34,
    Acked = 72,
    Static = 19,
    Resolved = 40
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Dirty: return "Dirty";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Lost: return "Lost";
        case SocketMode::Culled: return "Culled";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Draining: return "Draining";
        case SocketMode::Muted: return "Muted";
        case SocketMode::Sleeping: return "Sleeping";
        case SocketMode::Retired: return "Retired";
        case SocketMode::Visible: return "Visible";
        case SocketMode::Shared: return "Shared";
        case SocketMode::Predicted: return "Predicted";
        case SocketMode::None: return "None";
        case SocketMode::Reliable: return "Reliable";
        case SocketMode::Looping: return "Looping";
        case SocketMode::Open: return "Open";
        case SocketMode::Kinematic: return "Kinematic";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Static: return "Static";
        case SocketMode::Resolved: return "Resolved";
    }
    return "?";
}

// FrameTable: reflected CRC table for polynomial 0x14871457.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x02EBF0F3u, 0x05D7E1E6u, 0x073C1115u, 0x0BAFC3CCu, 0x0944333Fu,
    0x0E78222Au, 0x0C93D2D9u, 0x175F8798u, 0x15B4776Bu, 0x1288667Eu, 0x1063968Du,
    0x1CF04454u, 0x1E1BB4A7u, 0x1927A5B2u, 0x1BCC5541u, 0x07B1279Fu, 0x055AD76Cu,
    0x0266C679u, 0x008D368Au, 0x0C1EE453u, 0x0EF514A0u, 0x09C905B5u, 0x0B22F546u,
    0x10EEA007u, 0x120550F4u, 0x153941E1u, 0x17D2B112u, 0x1B4163CBu, 0x19AA9338u,
    0x1E96822Du, 0x1C7D72DEu, 0x0F624F3Eu, 0x0D89BFCDu, 0x0AB5AED8u, 0x085E5E2Bu,
    0x04CD8CF2u, 0x06267C01u, 0x011A6D14u, 0x03F19DE7u, 0x183DC8A6u, 0x1AD63855u,
    0x1DEA2940u, 0x1F01D9B3u, 0x13920B6Au, 0x1179FB99u, 0x1645EA8Cu, 0x14AE1A7Fu,
    0x08D368A1u, 0x0A389852u, 0x0D048947u, 0x0FEF79B4u, 0x037CAB6Du, 0x01975B9Eu,
    0x06AB4A8Bu, 0x0440BA78u, 0x1F8CEF39u, 0x1D671FCAu, 0x1A5B0EDFu, 0x18B0FE2Cu,
    0x14232CF5u, 0x16C8DC06u, 0x11F4CD13u, 0x131F3DE0u, 0x1EC49E7Cu, 0x1C2F6E8Fu,
    0x1B137F9Au, 0x19F88F69u, 0x156B5DB0u, 0x1780AD43u, 0x10BCBC56u, 0x12574CA5u,
    0x099B19E4u, 0x0B70E917u, 0x0C4CF802u, 0x0EA708F1u, 0x0234DA28u, 0x00DF2ADBu,
    0x07E33BCEu, 0x0508CB3Du, 0x1975B9E3u, 0x1B9E4910u, 0x1CA25805u, 0x1E49A8F6u,
    0x12DA7A2Fu, 0x10318ADCu, 0x170D9BC9u, 0x15E66B3Au, 0x0E2A3E7Bu, 0x0CC1CE88u,
    0x0BFDDF9Du, 0x09162F6Eu, 0x0585FDB7u, 0x076E0D44u, 0x00521C51u, 0x02B9ECA2u,
    0x11A6D142u, 0x134D21B1u, 0x147130A4u, 0x169AC057u, 0x1A09128Eu, 0x18E2E27Du,
    0x1FDEF368u, 0x1D35039Bu, 0x06F956DAu, 0x0412A629u, 0x032EB73Cu, 0x01C547CFu,
    0x0D569516u, 0x0FBD65E5u, 0x088174F0u, 0x0A6A8403u, 0x1617F6DDu, 0x14FC062Eu,
    0x13C0173Bu, 0x112BE7C8u, 0x1DB83511u, 0x1F53C5E2u, 0x186FD4F7u, 0x1A842404u,
    0x01487145u, 0x03A381B6u, 0x049F90A3u, 0x06746050u, 0x0AE7B289u, 0x080C427Au,
    0x0F30536Fu, 0x0DDBA39Cu, 0x14871457u, 0x166CE4A4u, 0x1150F5B1u, 0x13BB0542u,
    0x1F28D79Bu, 0x1DC32768u, 0x1AFF367Du, 0x1814C68Eu, 0x03D893CFu, 0x0133633Cu,
    0x060F7229u, 0x04E482DAu, 0x08775003u, 0x0A9CA0F0u, 0x0DA0B1E5u, 0x0F4B4116u,
    0x133633C8u, 0x11DDC33Bu, 0x16E1D22Eu, 0x140A22DDu, 0x1899F004u, 0x1A7200F7u,
    0x1D4E11E2u, 0x1FA5E111u, 0x0469B450u, 0x068244A3u, 0x01BE55B6u, 0x0355A545u,
    0x0FC6779Cu, 0x0D2D876Fu, 0x0A11967Au, 0x08FA6689u, 0x1BE55B69u, 0x190EAB9Au,
    0x1E32BA8Fu, 0x1CD94A7Cu, 0x104A98A5u, 0x12A16856u, 0x159D7943u, 0x177689B0u,
    0x0CBADCF1u, 0x0E512C02u, 0x096D3D17u, 0x0B86CDE4u, 0x07151F3Du, 0x05FEEFCEu,
    0x02C2FEDBu, 0x00290E28u, 0x1C547CF6u, 0x1EBF8C05u, 0x19839D10u, 0x1B686DE3u,
    0x17FBBF3Au, 0x15104FC9u, 0x122C5EDCu, 0x10C7AE2Fu, 0x0B0BFB6Eu, 0x09E00B9Du,
    0x0EDC1A88u, 0x0C37EA7Bu, 0x00A438A2u, 0x024FC851u, 0x0573D944u, 0x079829B7u,
    0x0A438A2Bu, 0x08A87AD8u, 0x0F946BCDu, 0x0D7F9B3Eu, 0x01EC49E7u, 0x0307B914u,
    0x043BA801u, 0x06D058F2u, 0x1D1C0DB3u, 0x1FF7FD40u, 0x18CBEC55u, 0x1A201CA6u,
    0x16B3CE7Fu, 0x14583E8Cu, 0x13642F99u, 0x118FDF6Au, 0x0DF2ADB4u, 0x0F195D47u,
    0x08254C52u, 0x0ACEBCA1u, 0x065D6E78u, 0x04B69E8Bu, 0x038A8F9Eu, 0x01617F6Du,
    0x1AAD2A2Cu, 0x1846DADFu, 0x1F7ACBCAu, 0x1D913B39u, 0x1102E9E0u, 0x13E91913u,
    0x14D50806u, 0x163EF8F5u, 0x0521C515u, 0x07CA35E6u, 0x00F624F3u, 0x021DD400u,
    0x0E8E06D9u, 0x0C65F62Au, 0x0B59E73Fu, 0x09B217CCu, 0x127E428Du, 0x1095B27Eu,
    0x17A9A36Bu, 0x15425398u, 0x19D18141u, 0x1B3A71B2u, 0x1C0660A7u, 0x1EED9054u,
    0x0290E28Au, 0x007B1279u, 0x0747036Cu, 0x05ACF39Fu, 0x093F2146u, 0x0BD4D1B5u,
    0x0CE8C0A0u, 0x0E033053u, 0x15CF6512u, 0x172495E1u, 0x101884F4u, 0x12F37407u,
    0x1E60A6DEu, 0x1C8B562Du, 0x1BB74738u, 0x195CB7CBu,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
