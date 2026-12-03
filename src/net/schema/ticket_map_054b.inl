// src/net/schema/ticket_map_054b.inl
// ath engine 41.30-beta -- net/schema
#include <condition_variable>
#include <utility>
#include <thread>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <functional>
#include <memory>
#include "ath/ui/fence_arena_04c0.h"

namespace ath::net {

static constexpr const char* kBuild_054b = "41.30-beta";

enum class HandleStateLinear : uint16_t {
    Active = 0,
    Dynamic = 1,
    Predicted = 2,
    Closed = 12,
    Stalled = 16,
    Ready = 20,
    Trigger = 6,
    Faded = 7,
    Interpolated = 8,
    Draining = 36,
    Dirty = 10,
    Sequenced = 11,
    Authoritative = 13
};
inline const char* toString(HandleStateLinear v) {
    switch (v) {
        case HandleStateLinear::Active: return "Active";
        case HandleStateLinear::Dynamic: return "Dynamic";
        case HandleStateLinear::Predicted: return "Predicted";
        case HandleStateLinear::Closed: return "Closed";
        case HandleStateLinear::Stalled: return "Stalled";
        case HandleStateLinear::Ready: return "Ready";
        case HandleStateLinear::Trigger: return "Trigger";
        case HandleStateLinear::Faded: return "Faded";
        case HandleStateLinear::Interpolated: return "Interpolated";
        case HandleStateLinear::Draining: return "Draining";
        case HandleStateLinear::Dirty: return "Dirty";
        case HandleStateLinear::Sequenced: return "Sequenced";
        case HandleStateLinear::Authoritative: return "Authoritative";
    }
    return "?";
}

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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint32_t ping{};
    float pitch{};
    uint64_t tick{};
    float velY{};
    uint8_t flags{};
    int32_t seq{};
    float velZ{};
    uint32_t entityId{};
};
inline void write(ProbeWriter& w, const PixelRecord& s) {
    w.writeVarint(0xE40B);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
}
inline bool read(InputReader& r, PixelRecord& s) {
    if (r.readVarint() != 0xE40Bu) return false;
    s.ping = static_cast<uint32_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class HandleWriter {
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
class TokenReaderEx {
public:
    TokenReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkRecordStable {
    float velX{};
    uint16_t flags{};
    uint8_t team{};
    float yaw{};
    int32_t ping{};
    uint16_t tick{};
    float velZ{};
    int32_t weapon{};
};
inline void write(HandleWriter& w, const ChunkRecordStable& s) {
    w.writeVarint(0xF172);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
}
inline bool read(TokenReaderEx& r, ChunkRecordStable& s) {
    if (r.readVarint() != 0xF172u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.ping = static_cast<int32_t>(r.readBits(8));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.weapon = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

enum class LaneModeShared : uint16_t {
    Clean = 0,
    Predicted = 4,
    Dirty = 2,
    Streaming = 6,
    Late = 5,
    Retired = 10,
    OneShot = 12,
    Occluded = 7,
    Corrected = 8,
    Stalled = 36,
    Resident = 11,
    Ordered = 22,
    Open = 48,
    Unique = 13,
    Dynamic = 14,
    Lost = 15,
    Trigger = 32,
    Reliable = 17,
    Ready = 37,
    Looping = 19,
    Kinematic = 80,
    Visible = 42,
    Active = 44,
    Awake = 23,
    Unreliable = 49,
    Staged = 25
};
inline const char* toString(LaneModeShared v) {
    switch (v) {
        case LaneModeShared::Clean: return "Clean";
        case LaneModeShared::Predicted: return "Predicted";
        case LaneModeShared::Dirty: return "Dirty";
        case LaneModeShared::Streaming: return "Streaming";
        case LaneModeShared::Late: return "Late";
        case LaneModeShared::Retired: return "Retired";
        case LaneModeShared::OneShot: return "OneShot";
        case LaneModeShared::Occluded: return "Occluded";
        case LaneModeShared::Corrected: return "Corrected";
        case LaneModeShared::Stalled: return "Stalled";
        case LaneModeShared::Resident: return "Resident";
        case LaneModeShared::Ordered: return "Ordered";
        case LaneModeShared::Open: return "Open";
        case LaneModeShared::Unique: return "Unique";
        case LaneModeShared::Dynamic: return "Dynamic";
        case LaneModeShared::Lost: return "Lost";
        case LaneModeShared::Trigger: return "Trigger";
        case LaneModeShared::Reliable: return "Reliable";
        case LaneModeShared::Ready: return "Ready";
        case LaneModeShared::Looping: return "Looping";
        case LaneModeShared::Kinematic: return "Kinematic";
        case LaneModeShared::Visible: return "Visible";
        case LaneModeShared::Active: return "Active";
        case LaneModeShared::Awake: return "Awake";
        case LaneModeShared::Unreliable: return "Unreliable";
        case LaneModeShared::Staged: return "Staged";
    }
    return "?";
}

enum class ProbeStateLocal : uint16_t {
    Lost = 0,
    Sensor = 1,
    Muted = 4,
    Streaming = 3,
    Unreliable = 5,
    Awake = 6,
    Draining = 7,
    Ready = 8,
    Late = 16,
    Kinematic = 9,
    Shared = 40,
    Culled = 11,
    Evicted = 12,
    Pending = 13,
    Interpolated = 14,
    Acked = 15,
    Duplicate = 64,
    Sequenced = 34,
    Stalled = 72,
    OneShot = 38,
    Occluded = 20,
    Locked = 21,
    Active = 22,
    None = 23,
    Resident = 96,
    Open = 50,
    Reliable = 52
};
inline const char* toString(ProbeStateLocal v) {
    switch (v) {
        case ProbeStateLocal::Lost: return "Lost";
        case ProbeStateLocal::Sensor: return "Sensor";
        case ProbeStateLocal::Muted: return "Muted";
        case ProbeStateLocal::Streaming: return "Streaming";
        case ProbeStateLocal::Unreliable: return "Unreliable";
        case ProbeStateLocal::Awake: return "Awake";
        case ProbeStateLocal::Draining: return "Draining";
        case ProbeStateLocal::Ready: return "Ready";
        case ProbeStateLocal::Late: return "Late";
        case ProbeStateLocal::Kinematic: return "Kinematic";
        case ProbeStateLocal::Shared: return "Shared";
        case ProbeStateLocal::Culled: return "Culled";
        case ProbeStateLocal::Evicted: return "Evicted";
        case ProbeStateLocal::Pending: return "Pending";
        case ProbeStateLocal::Interpolated: return "Interpolated";
        case ProbeStateLocal::Acked: return "Acked";
        case ProbeStateLocal::Duplicate: return "Duplicate";
        case ProbeStateLocal::Sequenced: return "Sequenced";
        case ProbeStateLocal::Stalled: return "Stalled";
        case ProbeStateLocal::OneShot: return "OneShot";
        case ProbeStateLocal::Occluded: return "Occluded";
        case ProbeStateLocal::Locked: return "Locked";
        case ProbeStateLocal::Active: return "Active";
        case ProbeStateLocal::None: return "None";
        case ProbeStateLocal::Resident: return "Resident";
        case ProbeStateLocal::Open: return "Open";
        case ProbeStateLocal::Reliable: return "Reliable";
    }
    return "?";
}

// TokenTableShared: reflected CRC table for polynomial 0xC6A77987.
static const uint32_t kTokenTableShared[256] = {
    0x00000000u, 0x2BEAE244u, 0x57D5C488u, 0x7C3F26CCu, 0xAFAB8910u, 0x84416B54u,
    0xF87E4D98u, 0xD394AFDCu, 0xD219E12Fu, 0xF9F3036Bu, 0x85CC25A7u, 0xAE26C7E3u,
    0x7DB2683Fu, 0x56588A7Bu, 0x2A67ACB7u, 0x018D4EF3u, 0x297D3151u, 0x0297D315u,
    0x7EA8F5D9u, 0x5542179Du, 0x86D6B841u, 0xAD3C5A05u, 0xD1037CC9u, 0xFAE99E8Du,
    0xFB64D07Eu, 0xD08E323Au, 0xACB114F6u, 0x875BF6B2u, 0x54CF596Eu, 0x7F25BB2Au,
    0x031A9DE6u, 0x28F07FA2u, 0x52FA62A2u, 0x791080E6u, 0x052FA62Au, 0x2EC5446Eu,
    0xFD51EBB2u, 0xD6BB09F6u, 0xAA842F3Au, 0x816ECD7Eu, 0x80E3838Du, 0xAB0961C9u,
    0xD7364705u, 0xFCDCA541u, 0x2F480A9Du, 0x04A2E8D9u, 0x789DCE15u, 0x53772C51u,
    0x7B8753F3u, 0x506DB1B7u, 0x2C52977Bu, 0x07B8753Fu, 0xD42CDAE3u, 0xFFC638A7u,
    0x83F91E6Bu, 0xA813FC2Fu, 0xA99EB2DCu, 0x82745098u, 0xFE4B7654u, 0xD5A19410u,
    0x06353BCCu, 0x2DDFD988u, 0x51E0FF44u, 0x7A0A1D00u, 0xA5F4C544u, 0x8E1E2700u,
    0xF22101CCu, 0xD9CBE388u, 0x0A5F4C54u, 0x21B5AE10u, 0x5D8A88DCu, 0x76606A98u,
    0x77ED246Bu, 0x5C07C62Fu, 0x2038E0E3u, 0x0BD202A7u, 0xD846AD7Bu, 0xF3AC4F3Fu,
    0x8F9369F3u, 0xA4798BB7u, 0x8C89F415u, 0xA7631651u, 0xDB5C309Du, 0xF0B6D2D9u,
    0x23227D05u, 0x08C89F41u, 0x74F7B98Du, 0x5F1D5BC9u, 0x5E90153Au, 0x757AF77Eu,
    0x0945D1B2u, 0x22AF33F6u, 0xF13B9C2Au, 0xDAD17E6Eu, 0xA6EE58A2u, 0x8D04BAE6u,
    0xF70EA7E6u, 0xDCE445A2u, 0xA0DB636Eu, 0x8B31812Au, 0x58A52EF6u, 0x734FCCB2u,
    0x0F70EA7Eu, 0x249A083Au, 0x251746C9u, 0x0EFDA48Du, 0x72C28241u, 0x59286005u,
    0x8ABCCFD9u, 0xA1562D9Du, 0xDD690B51u, 0xF683E915u, 0xDE7396B7u, 0xF59974F3u,
    0x89A6523Fu, 0xA24CB07Bu, 0x71D81FA7u, 0x5A32FDE3u, 0x260DDB2Fu, 0x0DE7396Bu,
    0x0C6A7798u, 0x278095DCu, 0x5BBFB310u, 0x70555154u, 0xA3C1FE88u, 0x882B1CCCu,
    0xF4143A00u, 0xDFFED844u, 0xC6A77987u, 0xED4D9BC3u, 0x9172BD0Fu, 0xBA985F4Bu,
    0x690CF097u, 0x42E612D3u, 0x3ED9341Fu, 0x1533D65Bu, 0x14BE98A8u, 0x3F547AECu,
    0x436B5C20u, 0x6881BE64u, 0xBB1511B8u, 0x90FFF3FCu, 0xECC0D530u, 0xC72A3774u,
    0xEFDA48D6u, 0xC430AA92u, 0xB80F8C5Eu, 0x93E56E1Au, 0x4071C1C6u, 0x6B9B2382u,
    0x17A4054Eu, 0x3C4EE70Au, 0x3DC3A9F9u, 0x16294BBDu, 0x6A166D71u, 0x41FC8F35u,
    0x926820E9u, 0xB982C2ADu, 0xC5BDE461u, 0xEE570625u, 0x945D1B25u, 0xBFB7F961u,
    0xC388DFADu, 0xE8623DE9u, 0x3BF69235u, 0x101C7071u, 0x6C2356BDu, 0x47C9B4F9u,
    0x4644FA0Au, 0x6DAE184Eu, 0x11913E82u, 0x3A7BDCC6u, 0xE9EF731Au, 0xC205915Eu,
    0xBE3AB792u, 0x95D055D6u, 0xBD202A74u, 0x96CAC830u, 0xEAF5EEFCu, 0xC11F0CB8u,
    0x128BA364u, 0x39614120u, 0x455E67ECu, 0x6EB485A8u, 0x6F39CB5Bu, 0x44D3291Fu,
    0x38EC0FD3u, 0x1306ED97u, 0xC092424Bu, 0xEB78A00Fu, 0x974786C3u, 0xBCAD6487u,
    0x6353BCC3u, 0x48B95E87u, 0x3486784Bu, 0x1F6C9A0Fu, 0xCCF835D3u, 0xE712D797u,
    0x9B2DF15Bu, 0xB0C7131Fu, 0xB14A5DECu, 0x9AA0BFA8u, 0xE69F9964u, 0xCD757B20u,
    0x1EE1D4FCu, 0x350B36B8u, 0x49341074u, 0x62DEF230u, 0x4A2E8D92u, 0x61C46FD6u,
    0x1DFB491Au, 0x3611AB5Eu, 0xE5850482u, 0xCE6FE6C6u, 0xB250C00Au, 0x99BA224Eu,
    0x98376CBDu, 0xB3DD8EF9u, 0xCFE2A835u, 0xE4084A71u, 0x379CE5ADu, 0x1C7607E9u,
    0x60492125u, 0x4BA3C361u, 0x31A9DE61u, 0x1A433C25u, 0x667C1AE9u, 0x4D96F8ADu,
    0x9E025771u, 0xB5E8B535u, 0xC9D793F9u, 0xE23D71BDu, 0xE3B03F4Eu, 0xC85ADD0Au,
    0xB465FBC6u, 0x9F8F1982u, 0x4C1BB65Eu, 0x67F1541Au, 0x1BCE72D6u, 0x30249092u,
    0x18D4EF30u, 0x333E0D74u, 0x4F012BB8u, 0x64EBC9FCu, 0xB77F6620u, 0x9C958464u,
    0xE0AAA2A8u, 0xCB4040ECu, 0xCACD0E1Fu, 0xE127EC5Bu, 0x9D18CA97u, 0xB6F228D3u,
    0x6566870Fu, 0x4E8C654Bu, 0x32B34387u, 0x1959A1C3u,
};
inline uint32_t crcTokenTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceVecPacked: 3-component vector helpers.
struct FenceVecPacked { float x, y, z; };
inline FenceVecPacked operator+(FenceVecPacked a, FenceVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecPacked operator-(FenceVecPacked a, FenceVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecPacked operator*(FenceVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecPacked a, FenceVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecPacked cross(FenceVecPacked a, FenceVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecPacked a) { return std::sqrt(dot(a, a)); }
inline FenceVecPacked normalize(FenceVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecPacked{0, 0, 0}; }
inline FenceVecPacked lerp(FenceVecPacked a, FenceVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::net
