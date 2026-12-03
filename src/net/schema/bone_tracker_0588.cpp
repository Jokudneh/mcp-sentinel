// src/net/schema/bone_tracker_0588.cpp
// ath engine 41.30-beta -- net/schema
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <condition_variable>
#include <string>
#include <functional>
#include "ath/render/chunk_arena_0bc9.h"

namespace ath::net {

static constexpr const char* kBuild_0588 = "41.30-beta";

enum class GlyphStateMt : uint16_t {
    Static = 0,
    Ready = 1,
    Closed = 4,
    Faded = 12,
    Interpolated = 5,
    Ordered = 6,
    Sequenced = 24,
    Predicted = 28,
    Open = 8,
    Stalled = 18,
    Streaming = 20,
    Occluded = 22,
    Culled = 13,
    Unique = 14,
    Awake = 29,
    Active = 15,
    Staged = 16,
    Retired = 34,
    Sleeping = 19,
    Draining = 21,
    Reliable = 80,
    Muted = 84,
    Clean = 23,
    Dirty = 46,
    Duplicate = 48,
    Unreliable = 100,
    Queued = 26,
    Ducked = 27,
    Looping = 30,
    Idle = 116,
    Evicted = 31,
    Pending = 32,
    Acked = 64
};
inline const char* toString(GlyphStateMt v) {
    switch (v) {
        case GlyphStateMt::Static: return "Static";
        case GlyphStateMt::Ready: return "Ready";
        case GlyphStateMt::Closed: return "Closed";
        case GlyphStateMt::Faded: return "Faded";
        case GlyphStateMt::Interpolated: return "Interpolated";
        case GlyphStateMt::Ordered: return "Ordered";
        case GlyphStateMt::Sequenced: return "Sequenced";
        case GlyphStateMt::Predicted: return "Predicted";
        case GlyphStateMt::Open: return "Open";
        case GlyphStateMt::Stalled: return "Stalled";
        case GlyphStateMt::Streaming: return "Streaming";
        case GlyphStateMt::Occluded: return "Occluded";
        case GlyphStateMt::Culled: return "Culled";
        case GlyphStateMt::Unique: return "Unique";
        case GlyphStateMt::Awake: return "Awake";
        case GlyphStateMt::Active: return "Active";
        case GlyphStateMt::Staged: return "Staged";
        case GlyphStateMt::Retired: return "Retired";
        case GlyphStateMt::Sleeping: return "Sleeping";
        case GlyphStateMt::Draining: return "Draining";
        case GlyphStateMt::Reliable: return "Reliable";
        case GlyphStateMt::Muted: return "Muted";
        case GlyphStateMt::Clean: return "Clean";
        case GlyphStateMt::Dirty: return "Dirty";
        case GlyphStateMt::Duplicate: return "Duplicate";
        case GlyphStateMt::Unreliable: return "Unreliable";
        case GlyphStateMt::Queued: return "Queued";
        case GlyphStateMt::Ducked: return "Ducked";
        case GlyphStateMt::Looping: return "Looping";
        case GlyphStateMt::Idle: return "Idle";
        case GlyphStateMt::Evicted: return "Evicted";
        case GlyphStateMt::Pending: return "Pending";
        case GlyphStateMt::Acked: return "Acked";
    }
    return "?";
}

enum class EpochModeMt : uint16_t {
    Dynamic = 0,
    Queued = 4,
    Sequenced = 2,
    Culled = 6,
    Shared = 8,
    Idle = 5,
    Evicted = 7,
    Draining = 28,
    Dirty = 16,
    Reliable = 36,
    Lost = 10,
    Unreliable = 44,
    Looping = 12,
    Staged = 13,
    Authoritative = 14,
    Duplicate = 60,
    OneShot = 64,
    Sleeping = 34,
    Retired = 18,
    Interpolated = 76,
    Streaming = 20,
    Ducked = 21,
    Late = 45,
    Unique = 92,
    Resident = 96,
    Locked = 50,
    Active = 26,
    Predicted = 108,
    Stalled = 29,
    Clean = 30,
    Closed = 31,
    Kinematic = 32,
    Ready = 33,
    None = 35,
    Sensor = 136,
    Static = 37,
    Acked = 38
};
inline const char* toString(EpochModeMt v) {
    switch (v) {
        case EpochModeMt::Dynamic: return "Dynamic";
        case EpochModeMt::Queued: return "Queued";
        case EpochModeMt::Sequenced: return "Sequenced";
        case EpochModeMt::Culled: return "Culled";
        case EpochModeMt::Shared: return "Shared";
        case EpochModeMt::Idle: return "Idle";
        case EpochModeMt::Evicted: return "Evicted";
        case EpochModeMt::Draining: return "Draining";
        case EpochModeMt::Dirty: return "Dirty";
        case EpochModeMt::Reliable: return "Reliable";
        case EpochModeMt::Lost: return "Lost";
        case EpochModeMt::Unreliable: return "Unreliable";
        case EpochModeMt::Looping: return "Looping";
        case EpochModeMt::Staged: return "Staged";
        case EpochModeMt::Authoritative: return "Authoritative";
        case EpochModeMt::Duplicate: return "Duplicate";
        case EpochModeMt::OneShot: return "OneShot";
        case EpochModeMt::Sleeping: return "Sleeping";
        case EpochModeMt::Retired: return "Retired";
        case EpochModeMt::Interpolated: return "Interpolated";
        case EpochModeMt::Streaming: return "Streaming";
        case EpochModeMt::Ducked: return "Ducked";
        case EpochModeMt::Late: return "Late";
        case EpochModeMt::Unique: return "Unique";
        case EpochModeMt::Resident: return "Resident";
        case EpochModeMt::Locked: return "Locked";
        case EpochModeMt::Active: return "Active";
        case EpochModeMt::Predicted: return "Predicted";
        case EpochModeMt::Stalled: return "Stalled";
        case EpochModeMt::Clean: return "Clean";
        case EpochModeMt::Closed: return "Closed";
        case EpochModeMt::Kinematic: return "Kinematic";
        case EpochModeMt::Ready: return "Ready";
        case EpochModeMt::None: return "None";
        case EpochModeMt::Sensor: return "Sensor";
        case EpochModeMt::Static: return "Static";
        case EpochModeMt::Acked: return "Acked";
    }
    return "?";
}

class HandleWriterFast {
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
class InputReaderSparse {
public:
    InputReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeState {
    float pitch{};
    int32_t flags{};
    uint32_t entityId{};
    float velX{};
    float velZ{};
    int32_t weapon{};
    uint8_t team{};
    float posZ{};
};
inline void write(HandleWriterFast& w, const ProbeState& s) {
    w.writeVarint(0x9CB6);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
}
inline bool read(InputReaderSparse& r, ProbeState& s) {
    if (r.readVarint() != 0x9CB6u) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// PixelTable: reflected CRC table for polynomial 0xE8EFB03B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x42B0AEB0u, 0x85615D60u, 0xC7D1F3D0u, 0xDB1DDAB7u, 0x99AD7407u,
    0x5E7C87D7u, 0x1CCC2967u, 0x67E4D519u, 0x25547BA9u, 0xE2858879u, 0xA03526C9u,
    0xBCF90FAEu, 0xFE49A11Eu, 0x399852CEu, 0x7B28FC7Eu, 0xCFC9AA32u, 0x8D790482u,
    0x4AA8F752u, 0x081859E2u, 0x14D47085u, 0x5664DE35u, 0x91B52DE5u, 0xD3058355u,
    0xA82D7F2Bu, 0xEA9DD19Bu, 0x2D4C224Bu, 0x6FFC8CFBu, 0x7330A59Cu, 0x31800B2Cu,
    0xF651F8FCu, 0xB4E1564Cu, 0x4E4C3413u, 0x0CFC9AA3u, 0xCB2D6973u, 0x899DC7C3u,
    0x9551EEA4u, 0xD7E14014u, 0x1030B3C4u, 0x52801D74u, 0x29A8E10Au, 0x6B184FBAu,
    0xACC9BC6Au, 0xEE7912DAu, 0xF2B53BBDu, 0xB005950Du, 0x77D466DDu, 0x3564C86Du,
    0x81859E21u, 0xC3353091u, 0x04E4C341u, 0x46546DF1u, 0x5A984496u, 0x1828EA26u,
    0xDFF919F6u, 0x9D49B746u, 0xE6614B38u, 0xA4D1E588u, 0x63001658u, 0x21B0B8E8u,
    0x3D7C918Fu, 0x7FCC3F3Fu, 0xB81DCCEFu, 0xFAAD625Fu, 0x9C986826u, 0xDE28C696u,
    0x19F93546u, 0x5B499BF6u, 0x4785B291u, 0x05351C21u, 0xC2E4EFF1u, 0x80544141u,
    0xFB7CBD3Fu, 0xB9CC138Fu, 0x7E1DE05Fu, 0x3CAD4EEFu, 0x20616788u, 0x62D1C938u,
    0xA5003AE8u, 0xE7B09458u, 0x5351C214u, 0x11E16CA4u, 0xD6309F74u, 0x948031C4u,
    0x884C18A3u, 0xCAFCB613u, 0x0D2D45C3u, 0x4F9DEB73u, 0x34B5170Du, 0x7605B9BDu,
    0xB1D44A6Du, 0xF364E4DDu, 0xEFA8CDBAu, 0xAD18630Au, 0x6AC990DAu, 0x28793E6Au,
    0xD2D45C35u, 0x9064F285u, 0x57B50155u, 0x1505AFE5u, 0x09C98682u, 0x4B792832u,
    0x8CA8DBE2u, 0xCE187552u, 0xB530892Cu, 0xF780279Cu, 0x3051D44Cu, 0x72E17AFCu,
    0x6E2D539Bu, 0x2C9DFD2Bu, 0xEB4C0EFBu, 0xA9FCA04Bu, 0x1D1DF607u, 0x5FAD58B7u,
    0x987CAB67u, 0xDACC05D7u, 0xC6002CB0u, 0x84B08200u, 0x436171D0u, 0x01D1DF60u,
    0x7AF9231Eu, 0x38498DAEu, 0xFF987E7Eu, 0xBD28D0CEu, 0xA1E4F9A9u, 0xE3545719u,
    0x2485A4C9u, 0x66350A79u, 0xE8EFB03Bu, 0xAA5F1E8Bu, 0x6D8EED5Bu, 0x2F3E43EBu,
    0x33F26A8Cu, 0x7142C43Cu, 0xB69337ECu, 0xF423995Cu, 0x8F0B6522u, 0xCDBBCB92u,
    0x0A6A3842u, 0x48DA96F2u, 0x5416BF95u, 0x16A61125u, 0xD177E2F5u, 0x93C74C45u,
    0x27261A09u, 0x6596B4B9u, 0xA2474769u, 0xE0F7E9D9u, 0xFC3BC0BEu, 0xBE8B6E0Eu,
    0x795A9DDEu, 0x3BEA336Eu, 0x40C2CF10u, 0x027261A0u, 0xC5A39270u, 0x87133CC0u,
    0x9BDF15A7u, 0xD96FBB17u, 0x1EBE48C7u, 0x5C0EE677u, 0xA6A38428u, 0xE4132A98u,
    0x23C2D948u, 0x617277F8u, 0x7DBE5E9Fu, 0x3F0EF02Fu, 0xF8DF03FFu, 0xBA6FAD4Fu,
    0xC1475131u, 0x83F7FF81u, 0x44260C51u, 0x0696A2E1u, 0x1A5A8B86u, 0x58EA2536u,
    0x9F3BD6E6u, 0xDD8B7856u, 0x696A2E1Au, 0x2BDA80AAu, 0xEC0B737Au, 0xAEBBDDCAu,
    0xB277F4ADu, 0xF0C75A1Du, 0x3716A9CDu, 0x75A6077Du, 0x0E8EFB03u, 0x4C3E55B3u,
    0x8BEFA663u, 0xC95F08D3u, 0xD59321B4u, 0x97238F04u, 0x50F27CD4u, 0x1242D264u,
    0x7477D81Du, 0x36C776ADu, 0xF116857Du, 0xB3A62BCDu, 0xAF6A02AAu, 0xEDDAAC1Au,
    0x2A0B5FCAu, 0x68BBF17Au, 0x13930D04u, 0x5123A3B4u, 0x96F25064u, 0xD442FED4u,
    0xC88ED7B3u, 0x8A3E7903u, 0x4DEF8AD3u, 0x0F5F2463u, 0xBBBE722Fu, 0xF90EDC9Fu,
    0x3EDF2F4Fu, 0x7C6F81FFu, 0x60A3A898u, 0x22130628u, 0xE5C2F5F8u, 0xA7725B48u,
    0xDC5AA736u, 0x9EEA0986u, 0x593BFA56u, 0x1B8B54E6u, 0x07477D81u, 0x45F7D331u,
    0x822620E1u, 0xC0968E51u, 0x3A3BEC0Eu, 0x788B42BEu, 0xBF5AB16Eu, 0xFDEA1FDEu,
    0xE12636B9u, 0xA3969809u, 0x64476BD9u, 0x26F7C569u, 0x5DDF3917u, 0x1F6F97A7u,
    0xD8BE6477u, 0x9A0ECAC7u, 0x86C2E3A0u, 0xC4724D10u, 0x03A3BEC0u, 0x41131070u,
    0xF5F2463Cu, 0xB742E88Cu, 0x70931B5Cu, 0x3223B5ECu, 0x2EEF9C8Bu, 0x6C5F323Bu,
    0xAB8EC1EBu, 0xE93E6F5Bu, 0x92169325u, 0xD0A63D95u, 0x1777CE45u, 0x55C760F5u,
    0x490B4992u, 0x0BBBE722u, 0xCC6A14F2u, 0x8EDABA42u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
