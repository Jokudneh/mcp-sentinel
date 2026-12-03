// src/net/schema/pixel_cache_06f4.cpp
// ath engine 41.30-beta -- net/schema
#include <cstring>
#include <functional>
#include <cmath>
#include <atomic>
#include <new>
#include <utility>
#include <condition_variable>
#include <string>
#include <cstdint>
#include "ath/net/epoch_grid_0662.h"

namespace ath::net {

static constexpr const char* kBuild_06f4 = "41.30-beta";

enum class TokenMode : uint16_t {
    Locked = 0,
    Streaming = 1,
    Pending = 8,
    Visible = 12,
    Predicted = 4,
    Active = 5,
    Sleeping = 6,
    Kinematic = 14,
    Trigger = 9,
    Queued = 36,
    Retired = 40,
    Interpolated = 44,
    Unique = 24,
    Late = 13,
    Reliable = 56,
    Draining = 30,
    Lost = 16,
    Ordered = 17,
    Authoritative = 37
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Locked: return "Locked";
        case TokenMode::Streaming: return "Streaming";
        case TokenMode::Pending: return "Pending";
        case TokenMode::Visible: return "Visible";
        case TokenMode::Predicted: return "Predicted";
        case TokenMode::Active: return "Active";
        case TokenMode::Sleeping: return "Sleeping";
        case TokenMode::Kinematic: return "Kinematic";
        case TokenMode::Trigger: return "Trigger";
        case TokenMode::Queued: return "Queued";
        case TokenMode::Retired: return "Retired";
        case TokenMode::Interpolated: return "Interpolated";
        case TokenMode::Unique: return "Unique";
        case TokenMode::Late: return "Late";
        case TokenMode::Reliable: return "Reliable";
        case TokenMode::Draining: return "Draining";
        case TokenMode::Lost: return "Lost";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Authoritative: return "Authoritative";
    }
    return "?";
}

class SpanWriter {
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
class RegionReaderLinear {
public:
    RegionReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameRecord {
    uint16_t armor{};
    float pitch{};
    uint8_t health{};
    uint8_t entityId{};
    uint64_t stance{};
    uint64_t weapon{};
    float velY{};
    uint8_t ping{};
};
inline void write(SpanWriter& w, const FrameRecord& s) {
    w.writeVarint(0x58C9);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
}
inline bool read(RegionReaderLinear& r, FrameRecord& s) {
    if (r.readVarint() != 0x58C9u) return false;
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.ping = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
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
class RegionReaderEx {
public:
    RegionReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TokenState {
    float velZ{};
    uint32_t tick{};
    uint32_t mask{};
    float velX{};
    int32_t state{};
    uint32_t team{};
    uint32_t entityId{};
    int32_t stance{};
    int32_t anim{};
};
inline void write(SpanWriterLite& w, const TokenState& s) {
    w.writeVarint(0x5A72);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(RegionReaderEx& r, TokenState& s) {
    if (r.readVarint() != 0x5A72u) return false;
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<int32_t>(r.readBits(16));
    s.team = static_cast<uint32_t>(r.readBits(32));
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.anim = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

enum class PixelState : uint16_t {
    Sleeping = 0,
    Unreliable = 2,
    Interpolated = 3,
    Resident = 6,
    Staged = 16,
    Lost = 10,
    Looping = 24,
    Draining = 7,
    Streaming = 32,
    Shared = 9,
    Open = 11,
    Stalled = 22,
    Retired = 12,
    Predicted = 13,
    Queued = 56,
    None = 15,
    Awake = 64,
    Dirty = 17,
    Idle = 36,
    Muted = 19,
    Sequenced = 80,
    OneShot = 42,
    Faded = 44,
    Static = 23,
    Ordered = 25,
    Resolved = 26,
    Ducked = 52,
    Ready = 108,
    Late = 28,
    Kinematic = 58,
    Locked = 30,
    Dynamic = 31,
    Clean = 128,
    Closed = 66,
    Active = 34,
    Visible = 35,
    Culled = 72,
    Authoritative = 74,
    Unique = 38
};
inline const char* toString(PixelState v) {
    switch (v) {
        case PixelState::Sleeping: return "Sleeping";
        case PixelState::Unreliable: return "Unreliable";
        case PixelState::Interpolated: return "Interpolated";
        case PixelState::Resident: return "Resident";
        case PixelState::Staged: return "Staged";
        case PixelState::Lost: return "Lost";
        case PixelState::Looping: return "Looping";
        case PixelState::Draining: return "Draining";
        case PixelState::Streaming: return "Streaming";
        case PixelState::Shared: return "Shared";
        case PixelState::Open: return "Open";
        case PixelState::Stalled: return "Stalled";
        case PixelState::Retired: return "Retired";
        case PixelState::Predicted: return "Predicted";
        case PixelState::Queued: return "Queued";
        case PixelState::None: return "None";
        case PixelState::Awake: return "Awake";
        case PixelState::Dirty: return "Dirty";
        case PixelState::Idle: return "Idle";
        case PixelState::Muted: return "Muted";
        case PixelState::Sequenced: return "Sequenced";
        case PixelState::OneShot: return "OneShot";
        case PixelState::Faded: return "Faded";
        case PixelState::Static: return "Static";
        case PixelState::Ordered: return "Ordered";
        case PixelState::Resolved: return "Resolved";
        case PixelState::Ducked: return "Ducked";
        case PixelState::Ready: return "Ready";
        case PixelState::Late: return "Late";
        case PixelState::Kinematic: return "Kinematic";
        case PixelState::Locked: return "Locked";
        case PixelState::Dynamic: return "Dynamic";
        case PixelState::Clean: return "Clean";
        case PixelState::Closed: return "Closed";
        case PixelState::Active: return "Active";
        case PixelState::Visible: return "Visible";
        case PixelState::Culled: return "Culled";
        case PixelState::Authoritative: return "Authoritative";
        case PixelState::Unique: return "Unique";
    }
    return "?";
}

// VoiceVecEx: 3-component vector helpers.
struct VoiceVecEx { float x, y, z; };
inline VoiceVecEx operator+(VoiceVecEx a, VoiceVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecEx operator-(VoiceVecEx a, VoiceVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecEx operator*(VoiceVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecEx a, VoiceVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecEx cross(VoiceVecEx a, VoiceVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecEx a) { return std::sqrt(dot(a, a)); }
inline VoiceVecEx normalize(VoiceVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecEx{0, 0, 0}; }
inline VoiceVecEx lerp(VoiceVecEx a, VoiceVecEx b, float t) { return a + (b - a) * t; }

// EpochTableEx: reflected CRC table for polynomial 0x13A2D5BD.
static const uint32_t kEpochTableEx[256] = {
    0x00000000u, 0x041C6D3Fu, 0x0838DA7Eu, 0x0C24B741u, 0x1071B4FCu, 0x146DD9C3u,
    0x18496E82u, 0x1C5503BDu, 0x07A6C283u, 0x03BAAFBCu, 0x0F9E18FDu, 0x0B8275C2u,
    0x17D7767Fu, 0x13CB1B40u, 0x1FEFAC01u, 0x1BF3C13Eu, 0x0F4D8506u, 0x0B51E839u,
    0x07755F78u, 0x03693247u, 0x1F3C31FAu, 0x1B205CC5u, 0x1704EB84u, 0x131886BBu,
    0x08EB4785u, 0x0CF72ABAu, 0x00D39DFBu, 0x04CFF0C4u, 0x189AF379u, 0x1C869E46u,
    0x10A22907u, 0x14BE4438u, 0x1E9B0A0Cu, 0x1A876733u, 0x16A3D072u, 0x12BFBD4Du,
    0x0EEABEF0u, 0x0AF6D3CFu, 0x06D2648Eu, 0x02CE09B1u, 0x193DC88Fu, 0x1D21A5B0u,
    0x110512F1u, 0x15197FCEu, 0x094C7C73u, 0x0D50114Cu, 0x0174A60Du, 0x0568CB32u,
    0x11D68F0Au, 0x15CAE235u, 0x19EE5574u, 0x1DF2384Bu, 0x01A73BF6u, 0x05BB56C9u,
    0x099FE188u, 0x0D838CB7u, 0x16704D89u, 0x126C20B6u, 0x1E4897F7u, 0x1A54FAC8u,
    0x0601F975u, 0x021D944Au, 0x0E39230Bu, 0x0A254E34u, 0x1A73BF63u, 0x1E6FD25Cu,
    0x124B651Du, 0x16570822u, 0x0A020B9Fu, 0x0E1E66A0u, 0x023AD1E1u, 0x0626BCDEu,
    0x1DD57DE0u, 0x19C910DFu, 0x15EDA79Eu, 0x11F1CAA1u, 0x0DA4C91Cu, 0x09B8A423u,
    0x059C1362u, 0x01807E5Du, 0x153E3A65u, 0x1122575Au, 0x1D06E01Bu, 0x191A8D24u,
    0x054F8E99u, 0x0153E3A6u, 0x0D7754E7u, 0x096B39D8u, 0x1298F8E6u, 0x168495D9u,
    0x1AA02298u, 0x1EBC4FA7u, 0x02E94C1Au, 0x06F52125u, 0x0AD19664u, 0x0ECDFB5Bu,
    0x04E8B56Fu, 0x00F4D850u, 0x0CD06F11u, 0x08CC022Eu, 0x14990193u, 0x10856CACu,
    0x1CA1DBEDu, 0x18BDB6D2u, 0x034E77ECu, 0x07521AD3u, 0x0B76AD92u, 0x0F6AC0ADu,
    0x133FC310u, 0x1723AE2Fu, 0x1B07196Eu, 0x1F1B7451u, 0x0BA53069u, 0x0FB95D56u,
    0x039DEA17u, 0x07818728u, 0x1BD48495u, 0x1FC8E9AAu, 0x13EC5EEBu, 0x17F033D4u,
    0x0C03F2EAu, 0x081F9FD5u, 0x043B2894u, 0x002745ABu, 0x1C724616u, 0x186E2B29u,
    0x144A9C68u, 0x1056F157u, 0x13A2D5BDu, 0x17BEB882u, 0x1B9A0FC3u, 0x1F8662FCu,
    0x03D36141u, 0x07CF0C7Eu, 0x0BEBBB3Fu, 0x0FF7D600u, 0x1404173Eu, 0x10187A01u,
    0x1C3CCD40u, 0x1820A07Fu, 0x0475A3C2u, 0x0069CEFDu, 0x0C4D79BCu, 0x08511483u,
    0x1CEF50BBu, 0x18F33D84u, 0x14D78AC5u, 0x10CBE7FAu, 0x0C9EE447u, 0x08828978u,
    0x04A63E39u, 0x00BA5306u, 0x1B499238u, 0x1F55FF07u, 0x13714846u, 0x176D2579u,
    0x0B3826C4u, 0x0F244BFBu, 0x0300FCBAu, 0x071C9185u, 0x0D39DFB1u, 0x0925B28Eu,
    0x050105CFu, 0x011D68F0u, 0x1D486B4Du, 0x19540672u, 0x1570B133u, 0x116CDC0Cu,
    0x0A9F1D32u, 0x0E83700Du, 0x02A7C74Cu, 0x06BBAA73u, 0x1AEEA9CEu, 0x1EF2C4F1u,
    0x12D673B0u, 0x16CA1E8Fu, 0x02745AB7u, 0x06683788u, 0x0A4C80C9u, 0x0E50EDF6u,
    0x1205EE4Bu, 0x16198374u, 0x1A3D3435u, 0x1E21590Au, 0x05D29834u, 0x01CEF50Bu,
    0x0DEA424Au, 0x09F62F75u, 0x15A32CC8u, 0x11BF41F7u, 0x1D9BF6B6u, 0x19879B89u,
    0x09D16ADEu, 0x0DCD07E1u, 0x01E9B0A0u, 0x05F5DD9Fu, 0x19A0DE22u, 0x1DBCB31Du,
    0x1198045Cu, 0x15846963u, 0x0E77A85Du, 0x0A6BC562u, 0x064F7223u, 0x02531F1Cu,
    0x1E061CA1u, 0x1A1A719Eu, 0x163EC6DFu, 0x1222ABE0u, 0x069CEFD8u, 0x028082E7u,
    0x0EA435A6u, 0x0AB85899u, 0x16ED5B24u, 0x12F1361Bu, 0x1ED5815Au, 0x1AC9EC65u,
    0x013A2D5Bu, 0x05264064u, 0x0902F725u, 0x0D1E9A1Au, 0x114B99A7u, 0x1557F498u,
    0x197343D9u, 0x1D6F2EE6u, 0x174A60D2u, 0x13560DEDu, 0x1F72BAACu, 0x1B6ED793u,
    0x073BD42Eu, 0x0327B911u, 0x0F030E50u, 0x0B1F636Fu, 0x10ECA251u, 0x14F0CF6Eu,
    0x18D4782Fu, 0x1CC81510u, 0x009D16ADu, 0x04817B92u, 0x08A5CCD3u, 0x0CB9A1ECu,
    0x1807E5D4u, 0x1C1B88EBu, 0x103F3FAAu, 0x14235295u, 0x08765128u, 0x0C6A3C17u,
    0x004E8B56u, 0x0452E669u, 0x1FA12757u, 0x1BBD4A68u, 0x1799FD29u, 0x13859016u,
    0x0FD093ABu, 0x0BCCFE94u, 0x07E849D5u, 0x03F424EAu,
};
inline uint32_t crcEpochTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceTableLite: reflected CRC table for polynomial 0xD38BA397.
static const uint32_t kFenceTableLite[256] = {
    0x00000000u, 0xCB13EE2Cu, 0x31309B77u, 0xFA23755Bu, 0x626136EEu, 0xA972D8C2u,
    0x5351AD99u, 0x984243B5u, 0xC4C26DDCu, 0x0FD183F0u, 0xF5F2F6ABu, 0x3EE11887u,
    0xA6A35B32u, 0x6DB0B51Eu, 0x9793C045u, 0x5C802E69u, 0x2E939C97u, 0xE58072BBu,
    0x1FA307E0u, 0xD4B0E9CCu, 0x4CF2AA79u, 0x87E14455u, 0x7DC2310Eu, 0xB6D1DF22u,
    0xEA51F14Bu, 0x21421F67u, 0xDB616A3Cu, 0x10728410u, 0x8830C7A5u, 0x43232989u,
    0xB9005CD2u, 0x7213B2FEu, 0x5D27392Eu, 0x9634D702u, 0x6C17A259u, 0xA7044C75u,
    0x3F460FC0u, 0xF455E1ECu, 0x0E7694B7u, 0xC5657A9Bu, 0x99E554F2u, 0x52F6BADEu,
    0xA8D5CF85u, 0x63C621A9u, 0xFB84621Cu, 0x30978C30u, 0xCAB4F96Bu, 0x01A71747u,
    0x73B4A5B9u, 0xB8A74B95u, 0x42843ECEu, 0x8997D0E2u, 0x11D59357u, 0xDAC67D7Bu,
    0x20E50820u, 0xEBF6E60Cu, 0xB776C865u, 0x7C652649u, 0x86465312u, 0x4D55BD3Eu,
    0xD517FE8Bu, 0x1E0410A7u, 0xE42765FCu, 0x2F348BD0u, 0xBA4E725Cu, 0x715D9C70u,
    0x8B7EE92Bu, 0x406D0707u, 0xD82F44B2u, 0x133CAA9Eu, 0xE91FDFC5u, 0x220C31E9u,
    0x7E8C1F80u, 0xB59FF1ACu, 0x4FBC84F7u, 0x84AF6ADBu, 0x1CED296Eu, 0xD7FEC742u,
    0x2DDDB219u, 0xE6CE5C35u, 0x94DDEECBu, 0x5FCE00E7u, 0xA5ED75BCu, 0x6EFE9B90u,
    0xF6BCD825u, 0x3DAF3609u, 0xC78C4352u, 0x0C9FAD7Eu, 0x501F8317u, 0x9B0C6D3Bu,
    0x612F1860u, 0xAA3CF64Cu, 0x327EB5F9u, 0xF96D5BD5u, 0x034E2E8Eu, 0xC85DC0A2u,
    0xE7694B72u, 0x2C7AA55Eu, 0xD659D005u, 0x1D4A3E29u, 0x85087D9Cu, 0x4E1B93B0u,
    0xB438E6EBu, 0x7F2B08C7u, 0x23AB26AEu, 0xE8B8C882u, 0x129BBDD9u, 0xD98853F5u,
    0x41CA1040u, 0x8AD9FE6Cu, 0x70FA8B37u, 0xBBE9651Bu, 0xC9FAD7E5u, 0x02E939C9u,
    0xF8CA4C92u, 0x33D9A2BEu, 0xAB9BE10Bu, 0x60880F27u, 0x9AAB7A7Cu, 0x51B89450u,
    0x0D38BA39u, 0xC62B5415u, 0x3C08214Eu, 0xF71BCF62u, 0x6F598CD7u, 0xA44A62FBu,
    0x5E6917A0u, 0x957AF98Cu, 0xD38BA397u, 0x18984DBBu, 0xE2BB38E0u, 0x29A8D6CCu,
    0xB1EA9579u, 0x7AF97B55u, 0x80DA0E0Eu, 0x4BC9E022u, 0x1749CE4Bu, 0xDC5A2067u,
    0x2679553Cu, 0xED6ABB10u, 0x7528F8A5u, 0xBE3B1689u, 0x441863D2u, 0x8F0B8DFEu,
    0xFD183F00u, 0x360BD12Cu, 0xCC28A477u, 0x073B4A5Bu, 0x9F7909EEu, 0x546AE7C2u,
    0xAE499299u, 0x655A7CB5u, 0x39DA52DCu, 0xF2C9BCF0u, 0x08EAC9ABu, 0xC3F92787u,
    0x5BBB6432u, 0x90A88A1Eu, 0x6A8BFF45u, 0xA1981169u, 0x8EAC9AB9u, 0x45BF7495u,
    0xBF9C01CEu, 0x748FEFE2u, 0xECCDAC57u, 0x27DE427Bu, 0xDDFD3720u, 0x16EED90Cu,
    0x4A6EF765u, 0x817D1949u, 0x7B5E6C12u, 0xB04D823Eu, 0x280FC18Bu, 0xE31C2FA7u,
    0x193F5AFCu, 0xD22CB4D0u, 0xA03F062Eu, 0x6B2CE802u, 0x910F9D59u, 0x5A1C7375u,
    0xC25E30C0u, 0x094DDEECu, 0xF36EABB7u, 0x387D459Bu, 0x64FD6BF2u, 0xAFEE85DEu,
    0x55CDF085u, 0x9EDE1EA9u, 0x069C5D1Cu, 0xCD8FB330u, 0x37ACC66Bu, 0xFCBF2847u,
    0x69C5D1CBu, 0xA2D63FE7u, 0x58F54ABCu, 0x93E6A490u, 0x0BA4E725u, 0xC0B70909u,
    0x3A947C52u, 0xF187927Eu, 0xAD07BC17u, 0x6614523Bu, 0x9C372760u, 0x5724C94Cu,
    0xCF668AF9u, 0x047564D5u, 0xFE56118Eu, 0x3545FFA2u, 0x47564D5Cu, 0x8C45A370u,
    0x7666D62Bu, 0xBD753807u, 0x25377BB2u, 0xEE24959Eu, 0x1407E0C5u, 0xDF140EE9u,
    0x83942080u, 0x4887CEACu, 0xB2A4BBF7u, 0x79B755DBu, 0xE1F5166Eu, 0x2AE6F842u,
    0xD0C58D19u, 0x1BD66335u, 0x34E2E8E5u, 0xFFF106C9u, 0x05D27392u, 0xCEC19DBEu,
    0x5683DE0Bu, 0x9D903027u, 0x67B3457Cu, 0xACA0AB50u, 0xF0208539u, 0x3B336B15u,
    0xC1101E4Eu, 0x0A03F062u, 0x9241B3D7u, 0x59525DFBu, 0xA37128A0u, 0x6862C68Cu,
    0x1A717472u, 0xD1629A5Eu, 0x2B41EF05u, 0xE0520129u, 0x7810429Cu, 0xB303ACB0u,
    0x4920D9EBu, 0x823337C7u, 0xDEB319AEu, 0x15A0F782u, 0xEF8382D9u, 0x24906CF5u,
    0xBCD22F40u, 0x77C1C16Cu, 0x8DE2B437u, 0x46F15A1Bu,
};
inline uint32_t crcFenceTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchTable: reflected CRC table for polynomial 0xCB1FB47D.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0xFD3AE578u, 0x6C4AA20Bu, 0x91704773u, 0xD8954416u, 0x25AFA16Eu,
    0xB4DFE61Du, 0x49E50365u, 0x2715E0D7u, 0xDA2F05AFu, 0x4B5F42DCu, 0xB665A7A4u,
    0xFF80A4C1u, 0x02BA41B9u, 0x93CA06CAu, 0x6EF0E3B2u, 0x4E2BC1AEu, 0xB31124D6u,
    0x226163A5u, 0xDF5B86DDu, 0x96BE85B8u, 0x6B8460C0u, 0xFAF427B3u, 0x07CEC2CBu,
    0x693E2179u, 0x9404C401u, 0x05748372u, 0xF84E660Au, 0xB1AB656Fu, 0x4C918017u,
    0xDDE1C764u, 0x20DB221Cu, 0x9C57835Cu, 0x616D6624u, 0xF01D2157u, 0x0D27C42Fu,
    0x44C2C74Au, 0xB9F82232u, 0x28886541u, 0xD5B28039u, 0xBB42638Bu, 0x467886F3u,
    0xD708C180u, 0x2A3224F8u, 0x63D7279Du, 0x9EEDC2E5u, 0x0F9D8596u, 0xF2A760EEu,
    0xD27C42F2u, 0x2F46A78Au, 0xBE36E0F9u, 0x430C0581u, 0x0AE906E4u, 0xF7D3E39Cu,
    0x66A3A4EFu, 0x9B994197u, 0xF569A225u, 0x0853475Du, 0x9923002Eu, 0x6419E556u,
    0x2DFCE633u, 0xD0C6034Bu, 0x41B64438u, 0xBC8CA140u, 0xAE906E43u, 0x53AA8B3Bu,
    0xC2DACC48u, 0x3FE02930u, 0x76052A55u, 0x8B3FCF2Du, 0x1A4F885Eu, 0xE7756D26u,
    0x89858E94u, 0x74BF6BECu, 0xE5CF2C9Fu, 0x18F5C9E7u, 0x5110CA82u, 0xAC2A2FFAu,
    0x3D5A6889u, 0xC0608DF1u, 0xE0BBAFEDu, 0x1D814A95u, 0x8CF10DE6u, 0x71CBE89Eu,
    0x382EEBFBu, 0xC5140E83u, 0x546449F0u, 0xA95EAC88u, 0xC7AE4F3Au, 0x3A94AA42u,
    0xABE4ED31u, 0x56DE0849u, 0x1F3B0B2Cu, 0xE201EE54u, 0x7371A927u, 0x8E4B4C5Fu,
    0x32C7ED1Fu, 0xCFFD0867u, 0x5E8D4F14u, 0xA3B7AA6Cu, 0xEA52A909u, 0x17684C71u,
    0x86180B02u, 0x7B22EE7Au, 0x15D20DC8u, 0xE8E8E8B0u, 0x7998AFC3u, 0x84A24ABBu,
    0xCD4749DEu, 0x307DACA6u, 0xA10DEBD5u, 0x5C370EADu, 0x7CEC2CB1u, 0x81D6C9C9u,
    0x10A68EBAu, 0xED9C6BC2u, 0xA47968A7u, 0x59438DDFu, 0xC833CAACu, 0x35092FD4u,
    0x5BF9CC66u, 0xA6C3291Eu, 0x37B36E6Du, 0xCA898B15u, 0x836C8870u, 0x7E566D08u,
    0xEF262A7Bu, 0x121CCF03u, 0xCB1FB47Du, 0x36255105u, 0xA7551676u, 0x5A6FF30Eu,
    0x138AF06Bu, 0xEEB01513u, 0x7FC05260u, 0x82FAB718u, 0xEC0A54AAu, 0x1130B1D2u,
    0x8040F6A1u, 0x7D7A13D9u, 0x349F10BCu, 0xC9A5F5C4u, 0x58D5B2B7u, 0xA5EF57CFu,
    0x853475D3u, 0x780E90ABu, 0xE97ED7D8u, 0x144432A0u, 0x5DA131C5u, 0xA09BD4BDu,
    0x31EB93CEu, 0xCCD176B6u, 0xA2219504u, 0x5F1B707Cu, 0xCE6B370Fu, 0x3351D277u,
    0x7AB4D112u, 0x878E346Au, 0x16FE7319u, 0xEBC49661u, 0x57483721u, 0xAA72D259u,
    0x3B02952Au, 0xC6387052u, 0x8FDD7337u, 0x72E7964Fu, 0xE397D13Cu, 0x1EAD3444u,
    0x705DD7F6u, 0x8D67328Eu, 0x1C1775FDu, 0xE12D9085u, 0xA8C893E0u, 0x55F27698u,
    0xC48231EBu, 0x39B8D493u, 0x1963F68Fu, 0xE45913F7u, 0x75295484u, 0x8813B1FCu,
    0xC1F6B299u, 0x3CCC57E1u, 0xADBC1092u, 0x5086F5EAu, 0x3E761658u, 0xC34CF320u,
    0x523CB453u, 0xAF06512Bu, 0xE6E3524Eu, 0x1BD9B736u, 0x8AA9F045u, 0x7793153Du,
    0x658FDA3Eu, 0x98B53F46u, 0x09C57835u, 0xF4FF9D4Du, 0xBD1A9E28u, 0x40207B50u,
    0xD1503C23u, 0x2C6AD95Bu, 0x429A3AE9u, 0xBFA0DF91u, 0x2ED098E2u, 0xD3EA7D9Au,
    0x9A0F7EFFu, 0x67359B87u, 0xF645DCF4u, 0x0B7F398Cu, 0x2BA41B90u, 0xD69EFEE8u,
    0x47EEB99Bu, 0xBAD45CE3u, 0xF3315F86u, 0x0E0BBAFEu, 0x9F7BFD8Du, 0x624118F5u,
    0x0CB1FB47u, 0xF18B1E3Fu, 0x60FB594Cu, 0x9DC1BC34u, 0xD424BF51u, 0x291E5A29u,
    0xB86E1D5Au, 0x4554F822u, 0xF9D85962u, 0x04E2BC1Au, 0x9592FB69u, 0x68A81E11u,
    0x214D1D74u, 0xDC77F80Cu, 0x4D07BF7Fu, 0xB03D5A07u, 0xDECDB9B5u, 0x23F75CCDu,
    0xB2871BBEu, 0x4FBDFEC6u, 0x0658FDA3u, 0xFB6218DBu, 0x6A125FA8u, 0x9728BAD0u,
    0xB7F398CCu, 0x4AC97DB4u, 0xDBB93AC7u, 0x2683DFBFu, 0x6F66DCDAu, 0x925C39A2u,
    0x032C7ED1u, 0xFE169BA9u, 0x90E6781Bu, 0x6DDC9D63u, 0xFCACDA10u, 0x01963F68u,
    0x48733C0Du, 0xB549D975u, 0x24399E06u, 0xD9037B7Eu,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class FenceKindEx : uint16_t {
    Muted = 0,
    Locked = 1,
    Occluded = 2,
    Resident = 6,
    Awake = 4,
    Shared = 20,
    Predicted = 12,
    Sensor = 7,
    Looping = 32,
    Trigger = 18,
    Sleeping = 40,
    Kinematic = 11,
    Retired = 13,
    Stalled = 14,
    Authoritative = 56,
    Late = 15,
    Unique = 16,
    Reliable = 17
};
inline const char* toString(FenceKindEx v) {
    switch (v) {
        case FenceKindEx::Muted: return "Muted";
        case FenceKindEx::Locked: return "Locked";
        case FenceKindEx::Occluded: return "Occluded";
        case FenceKindEx::Resident: return "Resident";
        case FenceKindEx::Awake: return "Awake";
        case FenceKindEx::Shared: return "Shared";
        case FenceKindEx::Predicted: return "Predicted";
        case FenceKindEx::Sensor: return "Sensor";
        case FenceKindEx::Looping: return "Looping";
        case FenceKindEx::Trigger: return "Trigger";
        case FenceKindEx::Sleeping: return "Sleeping";
        case FenceKindEx::Kinematic: return "Kinematic";
        case FenceKindEx::Retired: return "Retired";
        case FenceKindEx::Stalled: return "Stalled";
        case FenceKindEx::Authoritative: return "Authoritative";
        case FenceKindEx::Late: return "Late";
        case FenceKindEx::Unique: return "Unique";
        case FenceKindEx::Reliable: return "Reliable";
    }
    return "?";
}

// AnchorTableStable: reflected CRC table for polynomial 0xDDAFC547.
static const uint32_t kAnchorTableStable[256] = {
    0x00000000u, 0xF3BC2C21u, 0x5C27D2CDu, 0xAF9BFEECu, 0xB84FA59Au, 0x4BF389BBu,
    0xE4687757u, 0x17D45B76u, 0xCBC0C1BBu, 0x387CED9Au, 0x97E71376u, 0x645B3F57u,
    0x738F6421u, 0x80334800u, 0x2FA8B6ECu, 0xDC149ACDu, 0x2CDE09F9u, 0xDF6225D8u,
    0x70F9DB34u, 0x8345F715u, 0x9491AC63u, 0x672D8042u, 0xC8B67EAEu, 0x3B0A528Fu,
    0xE71EC842u, 0x14A2E463u, 0xBB391A8Fu, 0x488536AEu, 0x5F516DD8u, 0xACED41F9u,
    0x0376BF15u, 0xF0CA9334u, 0x59BC13F2u, 0xAA003FD3u, 0x059BC13Fu, 0xF627ED1Eu,
    0xE1F3B668u, 0x124F9A49u, 0xBDD464A5u, 0x4E684884u, 0x927CD249u, 0x61C0FE68u,
    0xCE5B0084u, 0x3DE72CA5u, 0x2A3377D3u, 0xD98F5BF2u, 0x7614A51Eu, 0x85A8893Fu,
    0x75621A0Bu, 0x86DE362Au, 0x2945C8C6u, 0xDAF9E4E7u, 0xCD2DBF91u, 0x3E9193B0u,
    0x910A6D5Cu, 0x62B6417Du, 0xBEA2DBB0u, 0x4D1EF791u, 0xE285097Du, 0x1139255Cu,
    0x06ED7E2Au, 0xF551520Bu, 0x5ACAACE7u, 0xA97680C6u, 0xB37827E4u, 0x40C40BC5u,
    0xEF5FF529u, 0x1CE3D908u, 0x0B37827Eu, 0xF88BAE5Fu, 0x571050B3u, 0xA4AC7C92u,
    0x78B8E65Fu, 0x8B04CA7Eu, 0x249F3492u, 0xD72318B3u, 0xC0F743C5u, 0x334B6FE4u,
    0x9CD09108u, 0x6F6CBD29u, 0x9FA62E1Du, 0x6C1A023Cu, 0xC381FCD0u, 0x303DD0F1u,
    0x27E98B87u, 0xD455A7A6u, 0x7BCE594Au, 0x8872756Bu, 0x5466EFA6u, 0xA7DAC387u,
    0x08413D6Bu, 0xFBFD114Au, 0xEC294A3Cu, 0x1F95661Du, 0xB00E98F1u, 0x43B2B4D0u,
    0xEAC43416u, 0x19781837u, 0xB6E3E6DBu, 0x455FCAFAu, 0x528B918Cu, 0xA137BDADu,
    0x0EAC4341u, 0xFD106F60u, 0x2104F5ADu, 0xD2B8D98Cu, 0x7D232760u, 0x8E9F0B41u,
    0x994B5037u, 0x6AF77C16u, 0xC56C82FAu, 0x36D0AEDBu, 0xC61A3DEFu, 0x35A611CEu,
    0x9A3DEF22u, 0x6981C303u, 0x7E559875u, 0x8DE9B454u, 0x22724AB8u, 0xD1CE6699u,
    0x0DDAFC54u, 0xFE66D075u, 0x51FD2E99u, 0xA24102B8u, 0xB59559CEu, 0x462975EFu,
    0xE9B28B03u, 0x1A0EA722u, 0xDDAFC547u, 0x2E13E966u, 0x8188178Au, 0x72343BABu,
    0x65E060DDu, 0x965C4CFCu, 0x39C7B210u, 0xCA7B9E31u, 0x166F04FCu, 0xE5D328DDu,
    0x4A48D631u, 0xB9F4FA10u, 0xAE20A166u, 0x5D9C8D47u, 0xF20773ABu, 0x01BB5F8Au,
    0xF171CCBEu, 0x02CDE09Fu, 0xAD561E73u, 0x5EEA3252u, 0x493E6924u, 0xBA824505u,
    0x1519BBE9u, 0xE6A597C8u, 0x3AB10D05u, 0xC90D2124u, 0x6696DFC8u, 0x952AF3E9u,
    0x82FEA89Fu, 0x714284BEu, 0xDED97A52u, 0x2D655673u, 0x8413D6B5u, 0x77AFFA94u,
    0xD8340478u, 0x2B882859u, 0x3C5C732Fu, 0xCFE05F0Eu, 0x607BA1E2u, 0x93C78DC3u,
    0x4FD3170Eu, 0xBC6F3B2Fu, 0x13F4C5C3u, 0xE048E9E2u, 0xF79CB294u, 0x04209EB5u,
    0xABBB6059u, 0x58074C78u, 0xA8CDDF4Cu, 0x5B71F36Du, 0xF4EA0D81u, 0x075621A0u,
    0x10827AD6u, 0xE33E56F7u, 0x4CA5A81Bu, 0xBF19843Au, 0x630D1EF7u, 0x90B132D6u,
    0x3F2ACC3Au, 0xCC96E01Bu, 0xDB42BB6Du, 0x28FE974Cu, 0x876569A0u, 0x74D94581u,
    0x6ED7E2A3u, 0x9D6BCE82u, 0x32F0306Eu, 0xC14C1C4Fu, 0xD6984739u, 0x25246B18u,
    0x8ABF95F4u, 0x7903B9D5u, 0xA5172318u, 0x56AB0F39u, 0xF930F1D5u, 0x0A8CDDF4u,
    0x1D588682u, 0xEEE4AAA3u, 0x417F544Fu, 0xB2C3786Eu, 0x4209EB5Au, 0xB1B5C77Bu,
    0x1E2E3997u, 0xED9215B6u, 0xFA464EC0u, 0x09FA62E1u, 0xA6619C0Du, 0x55DDB02Cu,
    0x89C92AE1u, 0x7A7506C0u, 0xD5EEF82Cu, 0x2652D40Du, 0x31868F7Bu, 0xC23AA35Au,
    0x6DA15DB6u, 0x9E1D7197u, 0x376BF151u, 0xC4D7DD70u, 0x6B4C239Cu, 0x98F00FBDu,
    0x8F2454CBu, 0x7C9878EAu, 0xD3038606u, 0x20BFAA27u, 0xFCAB30EAu, 0x0F171CCBu,
    0xA08CE227u, 0x5330CE06u, 0x44E49570u, 0xB758B951u, 0x18C347BDu, 0xEB7F6B9Cu,
    0x1BB5F8A8u, 0xE809D489u, 0x47922A65u, 0xB42E0644u, 0xA3FA5D32u, 0x50467113u,
    0xFFDD8FFFu, 0x0C61A3DEu, 0xD0753913u, 0x23C91532u, 0x8C52EBDEu, 0x7FEEC7FFu,
    0x683A9C89u, 0x9B86B0A8u, 0x341D4E44u, 0xC7A16265u,
};
inline uint32_t crcAnchorTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
