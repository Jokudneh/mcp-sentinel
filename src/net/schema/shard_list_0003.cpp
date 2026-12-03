// src/net/schema/shard_list_0003.cpp
// ath engine 41.30-beta -- net/schema
#include <cstddef>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "ath/core/frame_allocator_077c.h"

namespace ath::net {

static constexpr const char* kBuild_0003 = "41.30-beta";

// ChannelVecMt: 3-component vector helpers.
struct ChannelVecMt { float x, y, z; };
inline ChannelVecMt operator+(ChannelVecMt a, ChannelVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecMt operator-(ChannelVecMt a, ChannelVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecMt operator*(ChannelVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecMt a, ChannelVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecMt cross(ChannelVecMt a, ChannelVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecMt a) { return std::sqrt(dot(a, a)); }
inline ChannelVecMt normalize(ChannelVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecMt{0, 0, 0}; }
inline ChannelVecMt lerp(ChannelVecMt a, ChannelVecMt b, float t) { return a + (b - a) * t; }

// ChannelTableLinear: reflected CRC table for polynomial 0xF8183289.
static const uint32_t kChannelTableLinear[256] = {
    0x00000000u, 0xCC4F2C38u, 0x68AE3D63u, 0xA4E1115Bu, 0xD15C7AC6u, 0x1D1356FEu,
    0xB9F247A5u, 0x75BD6B9Du, 0x5288909Fu, 0x9EC7BCA7u, 0x3A26ADFCu, 0xF66981C4u,
    0x83D4EA59u, 0x4F9BC661u, 0xEB7AD73Au, 0x2735FB02u, 0xA511213Eu, 0x695E0D06u,
    0xCDBF1C5Du, 0x01F03065u, 0x744D5BF8u, 0xB80277C0u, 0x1CE3669Bu, 0xD0AC4AA3u,
    0xF799B1A1u, 0x3BD69D99u, 0x9F378CC2u, 0x5378A0FAu, 0x26C5CB67u, 0xEA8AE75Fu,
    0x4E6BF604u, 0x8224DA3Cu, 0xBA12276Fu, 0x765D0B57u, 0xD2BC1A0Cu, 0x1EF33634u,
    0x6B4E5DA9u, 0xA7017191u, 0x03E060CAu, 0xCFAF4CF2u, 0xE89AB7F0u, 0x24D59BC8u,
    0x80348A93u, 0x4C7BA6ABu, 0x39C6CD36u, 0xF589E10Eu, 0x5168F055u, 0x9D27DC6Du,
    0x1F030651u, 0xD34C2A69u, 0x77AD3B32u, 0xBBE2170Au, 0xCE5F7C97u, 0x021050AFu,
    0xA6F141F4u, 0x6ABE6DCCu, 0x4D8B96CEu, 0x81C4BAF6u, 0x2525ABADu, 0xE96A8795u,
    0x9CD7EC08u, 0x5098C030u, 0xF479D16Bu, 0x3836FD53u, 0x84142BCDu, 0x485B07F5u,
    0xECBA16AEu, 0x20F53A96u, 0x5548510Bu, 0x99077D33u, 0x3DE66C68u, 0xF1A94050u,
    0xD69CBB52u, 0x1AD3976Au, 0xBE328631u, 0x727DAA09u, 0x07C0C194u, 0xCB8FEDACu,
    0x6F6EFCF7u, 0xA321D0CFu, 0x21050AF3u, 0xED4A26CBu, 0x49AB3790u, 0x85E41BA8u,
    0xF0597035u, 0x3C165C0Du, 0x98F74D56u, 0x54B8616Eu, 0x738D9A6Cu, 0xBFC2B654u,
    0x1B23A70Fu, 0xD76C8B37u, 0xA2D1E0AAu, 0x6E9ECC92u, 0xCA7FDDC9u, 0x0630F1F1u,
    0x3E060CA2u, 0xF249209Au, 0x56A831C1u, 0x9AE71DF9u, 0xEF5A7664u, 0x23155A5Cu,
    0x87F44B07u, 0x4BBB673Fu, 0x6C8E9C3Du, 0xA0C1B005u, 0x0420A15Eu, 0xC86F8D66u,
    0xBDD2E6FBu, 0x719DCAC3u, 0xD57CDB98u, 0x1933F7A0u, 0x9B172D9Cu, 0x575801A4u,
    0xF3B910FFu, 0x3FF63CC7u, 0x4A4B575Au, 0x86047B62u, 0x22E56A39u, 0xEEAA4601u,
    0xC99FBD03u, 0x05D0913Bu, 0xA1318060u, 0x6D7EAC58u, 0x18C3C7C5u, 0xD48CEBFDu,
    0x706DFAA6u, 0xBC22D69Eu, 0xF8183289u, 0x34571EB1u, 0x90B60FEAu, 0x5CF923D2u,
    0x2944484Fu, 0xE50B6477u, 0x41EA752Cu, 0x8DA55914u, 0xAA90A216u, 0x66DF8E2Eu,
    0xC23E9F75u, 0x0E71B34Du, 0x7BCCD8D0u, 0xB783F4E8u, 0x1362E5B3u, 0xDF2DC98Bu,
    0x5D0913B7u, 0x91463F8Fu, 0x35A72ED4u, 0xF9E802ECu, 0x8C556971u, 0x401A4549u,
    0xE4FB5412u, 0x28B4782Au, 0x0F818328u, 0xC3CEAF10u, 0x672FBE4Bu, 0xAB609273u,
    0xDEDDF9EEu, 0x1292D5D6u, 0xB673C48Du, 0x7A3CE8B5u, 0x420A15E6u, 0x8E4539DEu,
    0x2AA42885u, 0xE6EB04BDu, 0x93566F20u, 0x5F194318u, 0xFBF85243u, 0x37B77E7Bu,
    0x10828579u, 0xDCCDA941u, 0x782CB81Au, 0xB4639422u, 0xC1DEFFBFu, 0x0D91D387u,
    0xA970C2DCu, 0x653FEEE4u, 0xE71B34D8u, 0x2B5418E0u, 0x8FB509BBu, 0x43FA2583u,
    0x36474E1Eu, 0xFA086226u, 0x5EE9737Du, 0x92A65F45u, 0xB593A447u, 0x79DC887Fu,
    0xDD3D9924u, 0x1172B51Cu, 0x64CFDE81u, 0xA880F2B9u, 0x0C61E3E2u, 0xC02ECFDAu,
    0x7C0C1944u, 0xB043357Cu, 0x14A22427u, 0xD8ED081Fu, 0xAD506382u, 0x611F4FBAu,
    0xC5FE5EE1u, 0x09B172D9u, 0x2E8489DBu, 0xE2CBA5E3u, 0x462AB4B8u, 0x8A659880u,
    0xFFD8F31Du, 0x3397DF25u, 0x9776CE7Eu, 0x5B39E246u, 0xD91D387Au, 0x15521442u,
    0xB1B30519u, 0x7DFC2921u, 0x084142BCu, 0xC40E6E84u, 0x60EF7FDFu, 0xACA053E7u,
    0x8B95A8E5u, 0x47DA84DDu, 0xE33B9586u, 0x2F74B9BEu, 0x5AC9D223u, 0x9686FE1Bu,
    0x3267EF40u, 0xFE28C378u, 0xC61E3E2Bu, 0x0A511213u, 0xAEB00348u, 0x62FF2F70u,
    0x174244EDu, 0xDB0D68D5u, 0x7FEC798Eu, 0xB3A355B6u, 0x9496AEB4u, 0x58D9828Cu,
    0xFC3893D7u, 0x3077BFEFu, 0x45CAD472u, 0x8985F84Au, 0x2D64E911u, 0xE12BC529u,
    0x630F1F15u, 0xAF40332Du, 0x0BA12276u, 0xC7EE0E4Eu, 0xB25365D3u, 0x7E1C49EBu,
    0xDAFD58B0u, 0x16B27488u, 0x31878F8Au, 0xFDC8A3B2u, 0x5929B2E9u, 0x95669ED1u,
    0xE0DBF54Cu, 0x2C94D974u, 0x8875C82Fu, 0x443AE417u,
};
inline uint32_t crcChannelTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class VoiceModeEx : uint16_t {
    Retired = 0,
    Occluded = 1,
    Faded = 2,
    Locked = 12,
    Interpolated = 8,
    Resident = 10,
    Sleeping = 6,
    Lost = 28,
    Stalled = 16,
    Visible = 18,
    Authoritative = 20,
    Dynamic = 11,
    Staged = 13,
    Idle = 26,
    Duplicate = 14,
    Unreliable = 15,
    Sequenced = 17,
    Reliable = 34,
    Awake = 19,
    Clean = 21,
    Dirty = 40,
    Culled = 42,
    Evicted = 22,
    Unique = 46,
    Resolved = 96,
    Acked = 25,
    Active = 27,
    OneShot = 108,
    Kinematic = 29,
    Muted = 30,
    Queued = 31,
    Trigger = 32,
    Ready = 33,
    Pending = 66,
    Looping = 35,
    Ducked = 36,
    Streaming = 37,
    Late = 38,
    None = 39
};
inline const char* toString(VoiceModeEx v) {
    switch (v) {
        case VoiceModeEx::Retired: return "Retired";
        case VoiceModeEx::Occluded: return "Occluded";
        case VoiceModeEx::Faded: return "Faded";
        case VoiceModeEx::Locked: return "Locked";
        case VoiceModeEx::Interpolated: return "Interpolated";
        case VoiceModeEx::Resident: return "Resident";
        case VoiceModeEx::Sleeping: return "Sleeping";
        case VoiceModeEx::Lost: return "Lost";
        case VoiceModeEx::Stalled: return "Stalled";
        case VoiceModeEx::Visible: return "Visible";
        case VoiceModeEx::Authoritative: return "Authoritative";
        case VoiceModeEx::Dynamic: return "Dynamic";
        case VoiceModeEx::Staged: return "Staged";
        case VoiceModeEx::Idle: return "Idle";
        case VoiceModeEx::Duplicate: return "Duplicate";
        case VoiceModeEx::Unreliable: return "Unreliable";
        case VoiceModeEx::Sequenced: return "Sequenced";
        case VoiceModeEx::Reliable: return "Reliable";
        case VoiceModeEx::Awake: return "Awake";
        case VoiceModeEx::Clean: return "Clean";
        case VoiceModeEx::Dirty: return "Dirty";
        case VoiceModeEx::Culled: return "Culled";
        case VoiceModeEx::Evicted: return "Evicted";
        case VoiceModeEx::Unique: return "Unique";
        case VoiceModeEx::Resolved: return "Resolved";
        case VoiceModeEx::Acked: return "Acked";
        case VoiceModeEx::Active: return "Active";
        case VoiceModeEx::OneShot: return "OneShot";
        case VoiceModeEx::Kinematic: return "Kinematic";
        case VoiceModeEx::Muted: return "Muted";
        case VoiceModeEx::Queued: return "Queued";
        case VoiceModeEx::Trigger: return "Trigger";
        case VoiceModeEx::Ready: return "Ready";
        case VoiceModeEx::Pending: return "Pending";
        case VoiceModeEx::Looping: return "Looping";
        case VoiceModeEx::Ducked: return "Ducked";
        case VoiceModeEx::Streaming: return "Streaming";
        case VoiceModeEx::Late: return "Late";
        case VoiceModeEx::None: return "None";
    }
    return "?";
}

enum class ChunkKind : uint16_t {
    Sensor = 0,
    Muted = 1,
    Dirty = 8,
    Pending = 6,
    Idle = 9,
    Open = 10,
    Unique = 24,
    Kinematic = 14,
    Interpolated = 16,
    Resolved = 36,
    Static = 20,
    Authoritative = 44,
    Sleeping = 12,
    Active = 13,
    Retired = 15,
    Acked = 30,
    Stalled = 17
};
inline const char* toString(ChunkKind v) {
    switch (v) {
        case ChunkKind::Sensor: return "Sensor";
        case ChunkKind::Muted: return "Muted";
        case ChunkKind::Dirty: return "Dirty";
        case ChunkKind::Pending: return "Pending";
        case ChunkKind::Idle: return "Idle";
        case ChunkKind::Open: return "Open";
        case ChunkKind::Unique: return "Unique";
        case ChunkKind::Kinematic: return "Kinematic";
        case ChunkKind::Interpolated: return "Interpolated";
        case ChunkKind::Resolved: return "Resolved";
        case ChunkKind::Static: return "Static";
        case ChunkKind::Authoritative: return "Authoritative";
        case ChunkKind::Sleeping: return "Sleeping";
        case ChunkKind::Active: return "Active";
        case ChunkKind::Retired: return "Retired";
        case ChunkKind::Acked: return "Acked";
        case ChunkKind::Stalled: return "Stalled";
    }
    return "?";
}

enum class ShardState : uint16_t {
    Stalled = 0,
    Kinematic = 2,
    Sleeping = 3,
    Looping = 6,
    Open = 4,
    Queued = 20,
    Unreliable = 7,
    Muted = 8,
    Acked = 9,
    Faded = 10,
    Lost = 11,
    Static = 44,
    Predicted = 24,
    Ducked = 13,
    OneShot = 28,
    Resolved = 15,
    Dynamic = 16
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Stalled: return "Stalled";
        case ShardState::Kinematic: return "Kinematic";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Looping: return "Looping";
        case ShardState::Open: return "Open";
        case ShardState::Queued: return "Queued";
        case ShardState::Unreliable: return "Unreliable";
        case ShardState::Muted: return "Muted";
        case ShardState::Acked: return "Acked";
        case ShardState::Faded: return "Faded";
        case ShardState::Lost: return "Lost";
        case ShardState::Static: return "Static";
        case ShardState::Predicted: return "Predicted";
        case ShardState::Ducked: return "Ducked";
        case ShardState::OneShot: return "OneShot";
        case ShardState::Resolved: return "Resolved";
        case ShardState::Dynamic: return "Dynamic";
    }
    return "?";
}

class PacketWriterLocal {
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
class InputReaderLite {
public:
    InputReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketMsg {
    int32_t team{};
    uint8_t seq{};
    uint8_t score{};
    uint8_t health{};
    float velZ{};
    uint16_t weapon{};
};
inline void write(PacketWriterLocal& w, const PacketMsg& s) {
    w.writeVarint(0xE888);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
}
inline bool read(InputReaderLite& r, PacketMsg& s) {
    if (r.readVarint() != 0xE888u) return false;
    s.team = static_cast<int32_t>(r.readBits(8));
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

enum class HandleState : uint16_t {
    Resident = 0,
    Looping = 4,
    Active = 8,
    Duplicate = 12,
    Retired = 16,
    Awake = 10,
    Evicted = 6,
    Late = 14,
    OneShot = 17,
    Visible = 9,
    Open = 40,
    Reliable = 22,
    Dirty = 13,
    Sequenced = 15,
    Shared = 56,
    Occluded = 18,
    Acked = 19,
    Interpolated = 68,
    Clean = 36,
    Trigger = 20,
    Corrected = 80,
    Faded = 42,
    Kinematic = 44,
    Draining = 46,
    Sleeping = 48,
    Queued = 25,
    Stalled = 26,
    Ready = 27,
    Resolved = 28,
    Lost = 29,
    Static = 30,
    Staged = 62,
    Culled = 128
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Resident: return "Resident";
        case HandleState::Looping: return "Looping";
        case HandleState::Active: return "Active";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Retired: return "Retired";
        case HandleState::Awake: return "Awake";
        case HandleState::Evicted: return "Evicted";
        case HandleState::Late: return "Late";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Visible: return "Visible";
        case HandleState::Open: return "Open";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Sequenced: return "Sequenced";
        case HandleState::Shared: return "Shared";
        case HandleState::Occluded: return "Occluded";
        case HandleState::Acked: return "Acked";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Clean: return "Clean";
        case HandleState::Trigger: return "Trigger";
        case HandleState::Corrected: return "Corrected";
        case HandleState::Faded: return "Faded";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Draining: return "Draining";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Queued: return "Queued";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Ready: return "Ready";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Lost: return "Lost";
        case HandleState::Static: return "Static";
        case HandleState::Staged: return "Staged";
        case HandleState::Culled: return "Culled";
    }
    return "?";
}

class TokenWriterShared {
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
class GlyphReaderLocal {
public:
    GlyphReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphRecord {
    float posX{};
    int32_t entityId{};
    float yaw{};
    int32_t seq{};
    int32_t tick{};
    uint32_t mask{};
    float pitch{};
};
inline void write(TokenWriterShared& w, const GlyphRecord& s) {
    w.writeVarint(0x690B);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
}
inline bool read(GlyphReaderLocal& r, GlyphRecord& s) {
    if (r.readVarint() != 0x690Bu) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<int32_t>(r.readBits(8));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// SlotTableEx: reflected CRC table for polynomial 0x0D9812FD.
static const uint32_t kSlotTableEx[256] = {
    0x00000000u, 0x0EBF86BBu, 0x064F288Du, 0x08F0AE36u, 0x0C9E511Au, 0x0221D7A1u,
    0x0AD17997u, 0x046EFF2Cu, 0x020C87CFu, 0x0CB30174u, 0x0443AF42u, 0x0AFC29F9u,
    0x0E92D6D5u, 0x002D506Eu, 0x08DDFE58u, 0x066278E3u, 0x04190F9Eu, 0x0AA68925u,
    0x02562713u, 0x0CE9A1A8u, 0x08875E84u, 0x0638D83Fu, 0x0EC87609u, 0x0077F0B2u,
    0x06158851u, 0x08AA0EEAu, 0x005AA0DCu, 0x0EE52667u, 0x0A8BD94Bu, 0x04345FF0u,
    0x0CC4F1C6u, 0x027B777Du, 0x08321F3Cu, 0x068D9987u, 0x0E7D37B1u, 0x00C2B10Au,
    0x04AC4E26u, 0x0A13C89Du, 0x02E366ABu, 0x0C5CE010u, 0x0A3E98F3u, 0x04811E48u,
    0x0C71B07Eu, 0x02CE36C5u, 0x06A0C9E9u, 0x081F4F52u, 0x00EFE164u, 0x0E5067DFu,
    0x0C2B10A2u, 0x02949619u, 0x0A64382Fu, 0x04DBBE94u, 0x00B541B8u, 0x0E0AC703u,
    0x06FA6935u, 0x0845EF8Eu, 0x0E27976Du, 0x009811D6u, 0x0868BFE0u, 0x06D7395Bu,
    0x02B9C677u, 0x0C0640CCu, 0x04F6EEFAu, 0x0A496841u, 0x0B541B83u, 0x05EB9D38u,
    0x0D1B330Eu, 0x03A4B5B5u, 0x07CA4A99u, 0x0975CC22u, 0x01856214u, 0x0F3AE4AFu,
    0x09589C4Cu, 0x07E71AF7u, 0x0F17B4C1u, 0x01A8327Au, 0x05C6CD56u, 0x0B794BEDu,
    0x0389E5DBu, 0x0D366360u, 0x0F4D141Du, 0x01F292A6u, 0x09023C90u, 0x07BDBA2Bu,
    0x03D34507u, 0x0D6CC3BCu, 0x059C6D8Au, 0x0B23EB31u, 0x0D4193D2u, 0x03FE1569u,
    0x0B0EBB5Fu, 0x05B13DE4u, 0x01DFC2C8u, 0x0F604473u, 0x0790EA45u, 0x092F6CFEu,
    0x036604BFu, 0x0DD98204u, 0x05292C32u, 0x0B96AA89u, 0x0FF855A5u, 0x0147D31Eu,
    0x09B77D28u, 0x0708FB93u, 0x016A8370u, 0x0FD505CBu, 0x0725ABFDu, 0x099A2D46u,
    0x0DF4D26Au, 0x034B54D1u, 0x0BBBFAE7u, 0x05047C5Cu, 0x077F0B21u, 0x09C08D9Au,
    0x013023ACu, 0x0F8FA517u, 0x0BE15A3Bu, 0x055EDC80u, 0x0DAE72B6u, 0x0311F40Du,
    0x05738CEEu, 0x0BCC0A55u, 0x033CA463u, 0x0D8322D8u, 0x09EDDDF4u, 0x07525B4Fu,
    0x0FA2F579u, 0x011D73C2u, 0x0D9812FDu, 0x03279446u, 0x0BD73A70u, 0x0568BCCBu,
    0x010643E7u, 0x0FB9C55Cu, 0x07496B6Au, 0x09F6EDD1u, 0x0F949532u, 0x012B1389u,
    0x09DBBDBFu, 0x07643B04u, 0x030AC428u, 0x0DB54293u, 0x0545ECA5u, 0x0BFA6A1Eu,
    0x09811D63u, 0x073E9BD8u, 0x0FCE35EEu, 0x0171B355u, 0x051F4C79u, 0x0BA0CAC2u,
    0x035064F4u, 0x0DEFE24Fu, 0x0B8D9AACu, 0x05321C17u, 0x0DC2B221u, 0x037D349Au,
    0x0713CBB6u, 0x09AC4D0Du, 0x015CE33Bu, 0x0FE36580u, 0x05AA0DC1u, 0x0B158B7Au,
    0x03E5254Cu, 0x0D5AA3F7u, 0x09345CDBu, 0x078BDA60u, 0x0F7B7456u, 0x01C4F2EDu,
    0x07A68A0Eu, 0x09190CB5u, 0x01E9A283u, 0x0F562438u, 0x0B38DB14u, 0x05875DAFu,
    0x0D77F399u, 0x03C87522u, 0x01B3025Fu, 0x0F0C84E4u, 0x07FC2AD2u, 0x0943AC69u,
    0x0D2D5345u, 0x0392D5FEu, 0x0B627BC8u, 0x05DDFD73u, 0x03BF8590u, 0x0D00032Bu,
    0x05F0AD1Du, 0x0B4F2BA6u, 0x0F21D48Au, 0x019E5231u, 0x096EFC07u, 0x07D17ABCu,
    0x06CC097Eu, 0x08738FC5u, 0x008321F3u, 0x0E3CA748u, 0x0A525864u, 0x04EDDEDFu,
    0x0C1D70E9u, 0x02A2F652u, 0x04C08EB1u, 0x0A7F080Au, 0x028FA63Cu, 0x0C302087u,
    0x085EDFABu, 0x06E15910u, 0x0E11F726u, 0x00AE719Du, 0x02D506E0u, 0x0C6A805Bu,
    0x049A2E6Du, 0x0A25A8D6u, 0x0E4B57FAu, 0x00F4D141u, 0x08047F77u, 0x06BBF9CCu,
    0x00D9812Fu, 0x0E660794u, 0x0696A9A2u, 0x08292F19u, 0x0C47D035u, 0x02F8568Eu,
    0x0A08F8B8u, 0x04B77E03u, 0x0EFE1642u, 0x004190F9u, 0x08B13ECFu, 0x060EB874u,
    0x02604758u, 0x0CDFC1E3u, 0x042F6FD5u, 0x0A90E96Eu, 0x0CF2918Du, 0x024D1736u,
    0x0ABDB900u, 0x04023FBBu, 0x006CC097u, 0x0ED3462Cu, 0x0623E81Au, 0x089C6EA1u,
    0x0AE719DCu, 0x04589F67u, 0x0CA83151u, 0x0217B7EAu, 0x067948C6u, 0x08C6CE7Du,
    0x0036604Bu, 0x0E89E6F0u, 0x08EB9E13u, 0x065418A8u, 0x0EA4B69Eu, 0x001B3025u,
    0x0475CF09u, 0x0ACA49B2u, 0x023AE784u, 0x0C85613Fu,
};
inline uint32_t crcSlotTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0x76F1640F.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x27F2CC5Cu, 0x4FE598B8u, 0x681754E4u, 0x7229F96Fu, 0x55DB3533u,
    0x3DCC61D7u, 0x1A3EAD8Bu, 0x09B13AC1u, 0x2E43F69Du, 0x4654A279u, 0x61A66E25u,
    0x7B98C3AEu, 0x5C6A0FF2u, 0x347D5B16u, 0x138F974Au, 0x13627582u, 0x3490B9DEu,
    0x5C87ED3Au, 0x7B752166u, 0x614B8CEDu, 0x46B940B1u, 0x2EAE1455u, 0x095CD809u,
    0x1AD34F43u, 0x3D21831Fu, 0x5536D7FBu, 0x72C41BA7u, 0x68FAB62Cu, 0x4F087A70u,
    0x271F2E94u, 0x00EDE2C8u, 0x26C4EB04u, 0x01362758u, 0x692173BCu, 0x4ED3BFE0u,
    0x54ED126Bu, 0x731FDE37u, 0x1B088AD3u, 0x3CFA468Fu, 0x2F75D1C5u, 0x08871D99u,
    0x6090497Du, 0x47628521u, 0x5D5C28AAu, 0x7AAEE4F6u, 0x12B9B012u, 0x354B7C4Eu,
    0x35A69E86u, 0x125452DAu, 0x7A43063Eu, 0x5DB1CA62u, 0x478F67E9u, 0x607DABB5u,
    0x086AFF51u, 0x2F98330Du, 0x3C17A447u, 0x1BE5681Bu, 0x73F23CFFu, 0x5400F0A3u,
    0x4E3E5D28u, 0x69CC9174u, 0x01DBC590u, 0x262909CCu, 0x4D89D608u, 0x6A7B1A54u,
    0x026C4EB0u, 0x259E82ECu, 0x3FA02F67u, 0x1852E33Bu, 0x7045B7DFu, 0x57B77B83u,
    0x4438ECC9u, 0x63CA2095u, 0x0BDD7471u, 0x2C2FB82Du, 0x361115A6u, 0x11E3D9FAu,
    0x79F48D1Eu, 0x5E064142u, 0x5EEBA38Au, 0x79196FD6u, 0x110E3B32u, 0x36FCF76Eu,
    0x2CC25AE5u, 0x0B3096B9u, 0x6327C25Du, 0x44D50E01u, 0x575A994Bu, 0x70A85517u,
    0x18BF01F3u, 0x3F4DCDAFu, 0x25736024u, 0x0281AC78u, 0x6A96F89Cu, 0x4D6434C0u,
    0x6B4D3D0Cu, 0x4CBFF150u, 0x24A8A5B4u, 0x035A69E8u, 0x1964C463u, 0x3E96083Fu,
    0x56815CDBu, 0x71739087u, 0x62FC07CDu, 0x450ECB91u, 0x2D199F75u, 0x0AEB5329u,
    0x10D5FEA2u, 0x372732FEu, 0x5F30661Au, 0x78C2AA46u, 0x782F488Eu, 0x5FDD84D2u,
    0x37CAD036u, 0x10381C6Au, 0x0A06B1E1u, 0x2DF47DBDu, 0x45E32959u, 0x6211E505u,
    0x719E724Fu, 0x566CBE13u, 0x3E7BEAF7u, 0x198926ABu, 0x03B78B20u, 0x2445477Cu,
    0x4C521398u, 0x6BA0DFC4u, 0x76F1640Fu, 0x5103A853u, 0x3914FCB7u, 0x1EE630EBu,
    0x04D89D60u, 0x232A513Cu, 0x4B3D05D8u, 0x6CCFC984u, 0x7F405ECEu, 0x58B29292u,
    0x30A5C676u, 0x17570A2Au, 0x0D69A7A1u, 0x2A9B6BFDu, 0x428C3F19u, 0x657EF345u,
    0x6593118Du, 0x4261DDD1u, 0x2A768935u, 0x0D844569u, 0x17BAE8E2u, 0x304824BEu,
    0x585F705Au, 0x7FADBC06u, 0x6C222B4Cu, 0x4BD0E710u, 0x23C7B3F4u, 0x04357FA8u,
    0x1E0BD223u, 0x39F91E7Fu, 0x51EE4A9Bu, 0x761C86C7u, 0x50358F0Bu, 0x77C74357u,
    0x1FD017B3u, 0x3822DBEFu, 0x221C7664u, 0x05EEBA38u, 0x6DF9EEDCu, 0x4A0B2280u,
    0x5984B5CAu, 0x7E767996u, 0x16612D72u, 0x3193E12Eu, 0x2BAD4CA5u, 0x0C5F80F9u,
    0x6448D41Du, 0x43BA1841u, 0x4357FA89u, 0x64A536D5u, 0x0CB26231u, 0x2B40AE6Du,
    0x317E03E6u, 0x168CCFBAu, 0x7E9B9B5Eu, 0x59695702u, 0x4AE6C048u, 0x6D140C14u,
    0x050358F0u, 0x22F194ACu, 0x38CF3927u, 0x1F3DF57Bu, 0x772AA19Fu, 0x50D86DC3u,
    0x3B78B207u, 0x1C8A7E5Bu, 0x749D2ABFu, 0x536FE6E3u, 0x49514B68u, 0x6EA38734u,
    0x06B4D3D0u, 0x21461F8Cu, 0x32C988C6u, 0x153B449Au, 0x7D2C107Eu, 0x5ADEDC22u,
    0x40E071A9u, 0x6712BDF5u, 0x0F05E911u, 0x28F7254Du, 0x281AC785u, 0x0FE80BD9u,
    0x67FF5F3Du, 0x400D9361u, 0x5A333EEAu, 0x7DC1F2B6u, 0x15D6A652u, 0x32246A0Eu,
    0x21ABFD44u, 0x06593118u, 0x6E4E65FCu, 0x49BCA9A0u, 0x5382042Bu, 0x7470C877u,
    0x1C679C93u, 0x3B9550CFu, 0x1DBC5903u, 0x3A4E955Fu, 0x5259C1BBu, 0x75AB0DE7u,
    0x6F95A06Cu, 0x48676C30u, 0x207038D4u, 0x0782F488u, 0x140D63C2u, 0x33FFAF9Eu,
    0x5BE8FB7Au, 0x7C1A3726u, 0x66249AADu, 0x41D656F1u, 0x29C10215u, 0x0E33CE49u,
    0x0EDE2C81u, 0x292CE0DDu, 0x413BB439u, 0x66C97865u, 0x7CF7D5EEu, 0x5B0519B2u,
    0x33124D56u, 0x14E0810Au, 0x076F1640u, 0x209DDA1Cu, 0x488A8EF8u, 0x6F7842A4u,
    0x7546EF2Fu, 0x52B42373u, 0x3AA37797u, 0x1D51BBCBu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
