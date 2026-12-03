// src/net/schema/cell_queue_0446.cpp
// ath engine 41.30-beta -- net/schema
#include <mutex>
#include <vector>
#include <memory>
#include <cstddef>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include "ath/net/fence_store_0280.h"

namespace ath::net {

static constexpr const char* kBuild_0446 = "41.30-beta";

enum class ChannelMode : uint16_t {
    Open = 0,
    Dynamic = 1,
    Static = 4,
    Culled = 12,
    Idle = 5,
    Staged = 10,
    Shared = 6,
    Duplicate = 14,
    Trigger = 8,
    Authoritative = 9,
    Faded = 11,
    Resolved = 13,
    Looping = 15,
    Streaming = 16,
    Ordered = 56
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Open: return "Open";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Streaming: return "Streaming";
        case ChannelMode::Ordered: return "Ordered";
    }
    return "?";
}

// ChannelSinkLite: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameTable: reflected CRC table for polynomial 0x779E24E1.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x16E01A17u, 0x2DC0342Eu, 0x3B202E39u, 0x5B80685Cu, 0x4D60724Bu,
    0x76405C72u, 0x60A04665u, 0x583C997Bu, 0x4EDC836Cu, 0x75FCAD55u, 0x631CB742u,
    0x03BCF127u, 0x155CEB30u, 0x2E7CC509u, 0x389CDF1Eu, 0x5F457B35u, 0x49A56122u,
    0x72854F1Bu, 0x6465550Cu, 0x04C51369u, 0x1225097Eu, 0x29052747u, 0x3FE53D50u,
    0x0779E24Eu, 0x1199F859u, 0x2AB9D660u, 0x3C59CC77u, 0x5CF98A12u, 0x4A199005u,
    0x7139BE3Cu, 0x67D9A42Bu, 0x51B6BFA9u, 0x4756A5BEu, 0x7C768B87u, 0x6A969190u,
    0x0A36D7F5u, 0x1CD6CDE2u, 0x27F6E3DBu, 0x3116F9CCu, 0x098A26D2u, 0x1F6A3CC5u,
    0x244A12FCu, 0x32AA08EBu, 0x520A4E8Eu, 0x44EA5499u, 0x7FCA7AA0u, 0x692A60B7u,
    0x0EF3C49Cu, 0x1813DE8Bu, 0x2333F0B2u, 0x35D3EAA5u, 0x5573ACC0u, 0x4393B6D7u,
    0x78B398EEu, 0x6E5382F9u, 0x56CF5DE7u, 0x402F47F0u, 0x7B0F69C9u, 0x6DEF73DEu,
    0x0D4F35BBu, 0x1BAF2FACu, 0x208F0195u, 0x366F1B82u, 0x4C513691u, 0x5AB12C86u,
    0x619102BFu, 0x777118A8u, 0x17D15ECDu, 0x013144DAu, 0x3A116AE3u, 0x2CF170F4u,
    0x146DAFEAu, 0x028DB5FDu, 0x39AD9BC4u, 0x2F4D81D3u, 0x4FEDC7B6u, 0x590DDDA1u,
    0x622DF398u, 0x74CDE98Fu, 0x13144DA4u, 0x05F457B3u, 0x3ED4798Au, 0x2834639Du,
    0x489425F8u, 0x5E743FEFu, 0x655411D6u, 0x73B40BC1u, 0x4B28D4DFu, 0x5DC8CEC8u,
    0x66E8E0F1u, 0x7008FAE6u, 0x10A8BC83u, 0x0648A694u, 0x3D6888ADu, 0x2B8892BAu,
    0x1DE78938u, 0x0B07932Fu, 0x3027BD16u, 0x26C7A701u, 0x4667E164u, 0x5087FB73u,
    0x6BA7D54Au, 0x7D47CF5Du, 0x45DB1043u, 0x533B0A54u, 0x681B246Du, 0x7EFB3E7Au,
    0x1E5B781Fu, 0x08BB6208u, 0x339B4C31u, 0x257B5626u, 0x42A2F20Du, 0x5442E81Au,
    0x6F62C623u, 0x7982DC34u, 0x19229A51u, 0x0FC28046u, 0x34E2AE7Fu, 0x2202B468u,
    0x1A9E6B76u, 0x0C7E7161u, 0x375E5F58u, 0x21BE454Fu, 0x411E032Au, 0x57FE193Du,
    0x6CDE3704u, 0x7A3E2D13u, 0x779E24E1u, 0x617E3EF6u, 0x5A5E10CFu, 0x4CBE0AD8u,
    0x2C1E4CBDu, 0x3AFE56AAu, 0x01DE7893u, 0x173E6284u, 0x2FA2BD9Au, 0x3942A78Du,
    0x026289B4u, 0x148293A3u, 0x7422D5C6u, 0x62C2CFD1u, 0x59E2E1E8u, 0x4F02FBFFu,
    0x28DB5FD4u, 0x3E3B45C3u, 0x051B6BFAu, 0x13FB71EDu, 0x735B3788u, 0x65BB2D9Fu,
    0x5E9B03A6u, 0x487B19B1u, 0x70E7C6AFu, 0x6607DCB8u, 0x5D27F281u, 0x4BC7E896u,
    0x2B67AEF3u, 0x3D87B4E4u, 0x06A79ADDu, 0x104780CAu, 0x26289B48u, 0x30C8815Fu,
    0x0BE8AF66u, 0x1D08B571u, 0x7DA8F314u, 0x6B48E903u, 0x5068C73Au, 0x4688DD2Du,
    0x7E140233u, 0x68F41824u, 0x53D4361Du, 0x45342C0Au, 0x25946A6Fu, 0x33747078u,
    0x08545E41u, 0x1EB44456u, 0x796DE07Du, 0x6F8DFA6Au, 0x54ADD453u, 0x424DCE44u,
    0x22ED8821u, 0x340D9236u, 0x0F2DBC0Fu, 0x19CDA618u, 0x21517906u, 0x37B16311u,
    0x0C914D28u, 0x1A71573Fu, 0x7AD1115Au, 0x6C310B4Du, 0x57112574u, 0x41F13F63u,
    0x3BCF1270u, 0x2D2F0867u, 0x160F265Eu, 0x00EF3C49u, 0x604F7A2Cu, 0x76AF603Bu,
    0x4D8F4E02u, 0x5B6F5415u, 0x63F38B0Bu, 0x7513911Cu, 0x4E33BF25u, 0x58D3A532u,
    0x3873E357u, 0x2E93F940u, 0x15B3D779u, 0x0353CD6Eu, 0x648A6945u, 0x726A7352u,
    0x494A5D6Bu, 0x5FAA477Cu, 0x3F0A0119u, 0x29EA1B0Eu, 0x12CA3537u, 0x042A2F20u,
    0x3CB6F03Eu, 0x2A56EA29u, 0x1176C410u, 0x0796DE07u, 0x67369862u, 0x71D68275u,
    0x4AF6AC4Cu, 0x5C16B65Bu, 0x6A79ADD9u, 0x7C99B7CEu, 0x47B999F7u, 0x515983E0u,
    0x31F9C585u, 0x2719DF92u, 0x1C39F1ABu, 0x0AD9EBBCu, 0x324534A2u, 0x24A52EB5u,
    0x1F85008Cu, 0x09651A9Bu, 0x69C55CFEu, 0x7F2546E9u, 0x440568D0u, 0x52E572C7u,
    0x353CD6ECu, 0x23DCCCFBu, 0x18FCE2C2u, 0x0E1CF8D5u, 0x6EBCBEB0u, 0x785CA4A7u,
    0x437C8A9Eu, 0x559C9089u, 0x6D004F97u, 0x7BE05580u, 0x40C07BB9u, 0x562061AEu,
    0x368027CBu, 0x20603DDCu, 0x1B4013E5u, 0x0DA009F2u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ContactModeLocal : uint16_t {
    Muted = 0,
    Queued = 1,
    Draining = 4,
    Shared = 3,
    Interpolated = 5,
    Sleeping = 20,
    Evicted = 24,
    Occluded = 7,
    Closed = 8,
    Kinematic = 18,
    Active = 21,
    Unique = 11,
    Duplicate = 12,
    Sequenced = 52,
    Predicted = 28,
    Authoritative = 15,
    Late = 16,
    Dirty = 34,
    Locked = 19,
    Pending = 22,
    Acked = 40,
    Idle = 23,
    Open = 25,
    Corrected = 46,
    None = 96,
    Dynamic = 26,
    Trigger = 27,
    Awake = 29,
    Resident = 56,
    Sensor = 116,
    Visible = 120,
    OneShot = 31
};
inline const char* toString(ContactModeLocal v) {
    switch (v) {
        case ContactModeLocal::Muted: return "Muted";
        case ContactModeLocal::Queued: return "Queued";
        case ContactModeLocal::Draining: return "Draining";
        case ContactModeLocal::Shared: return "Shared";
        case ContactModeLocal::Interpolated: return "Interpolated";
        case ContactModeLocal::Sleeping: return "Sleeping";
        case ContactModeLocal::Evicted: return "Evicted";
        case ContactModeLocal::Occluded: return "Occluded";
        case ContactModeLocal::Closed: return "Closed";
        case ContactModeLocal::Kinematic: return "Kinematic";
        case ContactModeLocal::Active: return "Active";
        case ContactModeLocal::Unique: return "Unique";
        case ContactModeLocal::Duplicate: return "Duplicate";
        case ContactModeLocal::Sequenced: return "Sequenced";
        case ContactModeLocal::Predicted: return "Predicted";
        case ContactModeLocal::Authoritative: return "Authoritative";
        case ContactModeLocal::Late: return "Late";
        case ContactModeLocal::Dirty: return "Dirty";
        case ContactModeLocal::Locked: return "Locked";
        case ContactModeLocal::Pending: return "Pending";
        case ContactModeLocal::Acked: return "Acked";
        case ContactModeLocal::Idle: return "Idle";
        case ContactModeLocal::Open: return "Open";
        case ContactModeLocal::Corrected: return "Corrected";
        case ContactModeLocal::None: return "None";
        case ContactModeLocal::Dynamic: return "Dynamic";
        case ContactModeLocal::Trigger: return "Trigger";
        case ContactModeLocal::Awake: return "Awake";
        case ContactModeLocal::Resident: return "Resident";
        case ContactModeLocal::Sensor: return "Sensor";
        case ContactModeLocal::Visible: return "Visible";
        case ContactModeLocal::OneShot: return "OneShot";
    }
    return "?";
}

class SlotWriterPacked {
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
class ReplicaReader {
public:
    ReplicaReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphMsgEx {
    uint64_t stance{};
    uint64_t tick{};
    float posX{};
    uint32_t seq{};
    uint8_t ping{};
    float yaw{};
    float velX{};
    uint64_t anim{};
    float velY{};
};
inline void write(SlotWriterPacked& w, const GlyphMsgEx& s) {
    w.writeVarint(0x87D7);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
}
inline bool read(ReplicaReader& r, GlyphMsgEx& s) {
    if (r.readVarint() != 0x87D7u) return false;
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.seq = static_cast<uint32_t>(r.readBits(16));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

enum class SocketState : uint16_t {
    Draining = 0,
    Closed = 2,
    Sleeping = 4,
    Streaming = 3,
    Sensor = 5,
    Staged = 10,
    Ordered = 24,
    OneShot = 28,
    Retired = 32,
    Corrected = 36,
    Looping = 11,
    Static = 22,
    Visible = 25,
    Active = 52,
    Idle = 56,
    Awake = 15,
    Culled = 16,
    Lost = 68,
    Stalled = 18,
    Faded = 19,
    Occluded = 20,
    Resolved = 21,
    Unreliable = 23,
    Clean = 26,
    None = 27,
    Locked = 50,
    Unique = 53,
    Shared = 54,
    Authoritative = 112,
    Interpolated = 29,
    Open = 30,
    Kinematic = 124,
    Evicted = 64,
    Predicted = 132,
    Pending = 34,
    Reliable = 140,
    Dynamic = 37,
    Ready = 38,
    Dirty = 152,
    Queued = 39
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Draining: return "Draining";
        case SocketState::Closed: return "Closed";
        case SocketState::Sleeping: return "Sleeping";
        case SocketState::Streaming: return "Streaming";
        case SocketState::Sensor: return "Sensor";
        case SocketState::Staged: return "Staged";
        case SocketState::Ordered: return "Ordered";
        case SocketState::OneShot: return "OneShot";
        case SocketState::Retired: return "Retired";
        case SocketState::Corrected: return "Corrected";
        case SocketState::Looping: return "Looping";
        case SocketState::Static: return "Static";
        case SocketState::Visible: return "Visible";
        case SocketState::Active: return "Active";
        case SocketState::Idle: return "Idle";
        case SocketState::Awake: return "Awake";
        case SocketState::Culled: return "Culled";
        case SocketState::Lost: return "Lost";
        case SocketState::Stalled: return "Stalled";
        case SocketState::Faded: return "Faded";
        case SocketState::Occluded: return "Occluded";
        case SocketState::Resolved: return "Resolved";
        case SocketState::Unreliable: return "Unreliable";
        case SocketState::Clean: return "Clean";
        case SocketState::None: return "None";
        case SocketState::Locked: return "Locked";
        case SocketState::Unique: return "Unique";
        case SocketState::Shared: return "Shared";
        case SocketState::Authoritative: return "Authoritative";
        case SocketState::Interpolated: return "Interpolated";
        case SocketState::Open: return "Open";
        case SocketState::Kinematic: return "Kinematic";
        case SocketState::Evicted: return "Evicted";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Pending: return "Pending";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Dynamic: return "Dynamic";
        case SocketState::Ready: return "Ready";
        case SocketState::Dirty: return "Dirty";
        case SocketState::Queued: return "Queued";
    }
    return "?";
}

// SpanTableStable: reflected CRC table for polynomial 0x701AA729.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0x51B07DEEu, 0x4355B58Fu, 0x12E5C861u, 0x669E254Du, 0x372E58A3u,
    0x25CB90C2u, 0x747BED2Cu, 0x2D0904C9u, 0x7CB97927u, 0x6E5CB146u, 0x3FECCCA8u,
    0x4B972184u, 0x1A275C6Au, 0x08C2940Bu, 0x5972E9E5u, 0x5A120992u, 0x0BA2747Cu,
    0x1947BC1Du, 0x48F7C1F3u, 0x3C8C2CDFu, 0x6D3C5131u, 0x7FD99950u, 0x2E69E4BEu,
    0x771B0D5Bu, 0x26AB70B5u, 0x344EB8D4u, 0x65FEC53Au, 0x11852816u, 0x403555F8u,
    0x52D09D99u, 0x0360E077u, 0x54115D77u, 0x05A12099u, 0x1744E8F8u, 0x46F49516u,
    0x328F783Au, 0x633F05D4u, 0x71DACDB5u, 0x206AB05Bu, 0x791859BEu, 0x28A82450u,
    0x3A4DEC31u, 0x6BFD91DFu, 0x1F867CF3u, 0x4E36011Du, 0x5CD3C97Cu, 0x0D63B492u,
    0x0E0354E5u, 0x5FB3290Bu, 0x4D56E16Au, 0x1CE69C84u, 0x689D71A8u, 0x392D0C46u,
    0x2BC8C427u, 0x7A78B9C9u, 0x230A502Cu, 0x72BA2DC2u, 0x605FE5A3u, 0x31EF984Du,
    0x45947561u, 0x1424088Fu, 0x06C1C0EEu, 0x5771BD00u, 0x4817F4BDu, 0x19A78953u,
    0x0B424132u, 0x5AF23CDCu, 0x2E89D1F0u, 0x7F39AC1Eu, 0x6DDC647Fu, 0x3C6C1991u,
    0x651EF074u, 0x34AE8D9Au, 0x264B45FBu, 0x77FB3815u, 0x0380D539u, 0x5230A8D7u,
    0x40D560B6u, 0x11651D58u, 0x1205FD2Fu, 0x43B580C1u, 0x515048A0u, 0x00E0354Eu,
    0x749BD862u, 0x252BA58Cu, 0x37CE6DEDu, 0x667E1003u, 0x3F0CF9E6u, 0x6EBC8408u,
    0x7C594C69u, 0x2DE93187u, 0x5992DCABu, 0x0822A145u, 0x1AC76924u, 0x4B7714CAu,
    0x1C06A9CAu, 0x4DB6D424u, 0x5F531C45u, 0x0EE361ABu, 0x7A988C87u, 0x2B28F169u,
    0x39CD3908u, 0x687D44E6u, 0x310FAD03u, 0x60BFD0EDu, 0x725A188Cu, 0x23EA6562u,
    0x5791884Eu, 0x0621F5A0u, 0x14C43DC1u, 0x4574402Fu, 0x4614A058u, 0x17A4DDB6u,
    0x054115D7u, 0x54F16839u, 0x208A8515u, 0x713AF8FBu, 0x63DF309Au, 0x326F4D74u,
    0x6B1DA491u, 0x3AADD97Fu, 0x2848111Eu, 0x79F86CF0u, 0x0D8381DCu, 0x5C33FC32u,
    0x4ED63453u, 0x1F6649BDu, 0x701AA729u, 0x21AADAC7u, 0x334F12A6u, 0x62FF6F48u,
    0x16848264u, 0x4734FF8Au, 0x55D137EBu, 0x04614A05u, 0x5D13A3E0u, 0x0CA3DE0Eu,
    0x1E46166Fu, 0x4FF66B81u, 0x3B8D86ADu, 0x6A3DFB43u, 0x78D83322u, 0x29684ECCu,
    0x2A08AEBBu, 0x7BB8D355u, 0x695D1B34u, 0x38ED66DAu, 0x4C968BF6u, 0x1D26F618u,
    0x0FC33E79u, 0x5E734397u, 0x0701AA72u, 0x56B1D79Cu, 0x44541FFDu, 0x15E46213u,
    0x619F8F3Fu, 0x302FF2D1u, 0x22CA3AB0u, 0x737A475Eu, 0x240BFA5Eu, 0x75BB87B0u,
    0x675E4FD1u, 0x36EE323Fu, 0x4295DF13u, 0x1325A2FDu, 0x01C06A9Cu, 0x50701772u,
    0x0902FE97u, 0x58B28379u, 0x4A574B18u, 0x1BE736F6u, 0x6F9CDBDAu, 0x3E2CA634u,
    0x2CC96E55u, 0x7D7913BBu, 0x7E19F3CCu, 0x2FA98E22u, 0x3D4C4643u, 0x6CFC3BADu,
    0x1887D681u, 0x4937AB6Fu, 0x5BD2630Eu, 0x0A621EE0u, 0x5310F705u, 0x02A08AEBu,
    0x1045428Au, 0x41F53F64u, 0x358ED248u, 0x643EAFA6u, 0x76DB67C7u, 0x276B1A29u,
    0x380D5394u, 0x69BD2E7Au, 0x7B58E61Bu, 0x2AE89BF5u, 0x5E9376D9u, 0x0F230B37u,
    0x1DC6C356u, 0x4C76BEB8u, 0x1504575Du, 0x44B42AB3u, 0x5651E2D2u, 0x07E19F3Cu,
    0x739A7210u, 0x222A0FFEu, 0x30CFC79Fu, 0x617FBA71u, 0x621F5A06u, 0x33AF27E8u,
    0x214AEF89u, 0x70FA9267u, 0x04817F4Bu, 0x553102A5u, 0x47D4CAC4u, 0x1664B72Au,
    0x4F165ECFu, 0x1EA62321u, 0x0C43EB40u, 0x5DF396AEu, 0x29887B82u, 0x7838066Cu,
    0x6ADDCE0Du, 0x3B6DB3E3u, 0x6C1C0EE3u, 0x3DAC730Du, 0x2F49BB6Cu, 0x7EF9C682u,
    0x0A822BAEu, 0x5B325640u, 0x49D79E21u, 0x1867E3CFu, 0x41150A2Au, 0x10A577C4u,
    0x0240BFA5u, 0x53F0C24Bu, 0x278B2F67u, 0x763B5289u, 0x64DE9AE8u, 0x356EE706u,
    0x360E0771u, 0x67BE7A9Fu, 0x755BB2FEu, 0x24EBCF10u, 0x5090223Cu, 0x01205FD2u,
    0x13C597B3u, 0x4275EA5Du, 0x1B0703B8u, 0x4AB77E56u, 0x5852B637u, 0x09E2CBD9u,
    0x7D9926F5u, 0x2C295B1Bu, 0x3ECC937Au, 0x6F7CEE94u,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochTableLinear: reflected CRC table for polynomial 0x664C065D.
static const uint32_t kEpochTableLinear[256] = {
    0x00000000u, 0x4E9ECCC3u, 0x51A5953Du, 0x1F3B59FEu, 0x6FD326C1u, 0x214DEA02u,
    0x3E76B3FCu, 0x70E87F3Fu, 0x133E4139u, 0x5DA08DFAu, 0x429BD404u, 0x0C0518C7u,
    0x7CED67F8u, 0x3273AB3Bu, 0x2D48F2C5u, 0x63D63E06u, 0x267C8272u, 0x68E24EB1u,
    0x77D9174Fu, 0x3947DB8Cu, 0x49AFA4B3u, 0x07316870u, 0x180A318Eu, 0x5694FD4Du,
    0x3542C34Bu, 0x7BDC0F88u, 0x64E75676u, 0x2A799AB5u, 0x5A91E58Au, 0x140F2949u,
    0x0B3470B7u, 0x45AABC74u, 0x4CF904E4u, 0x0267C827u, 0x1D5C91D9u, 0x53C25D1Au,
    0x232A2225u, 0x6DB4EEE6u, 0x728FB718u, 0x3C117BDBu, 0x5FC745DDu, 0x1159891Eu,
    0x0E62D0E0u, 0x40FC1C23u, 0x3014631Cu, 0x7E8AAFDFu, 0x61B1F621u, 0x2F2F3AE2u,
    0x6A858696u, 0x241B4A55u, 0x3B2013ABu, 0x75BEDF68u, 0x0556A057u, 0x4BC86C94u,
    0x54F3356Au, 0x1A6DF9A9u, 0x79BBC7AFu, 0x37250B6Cu, 0x281E5292u, 0x66809E51u,
    0x1668E16Eu, 0x58F62DADu, 0x47CD7453u, 0x0953B890u, 0x556A0573u, 0x1BF4C9B0u,
    0x04CF904Eu, 0x4A515C8Du, 0x3AB923B2u, 0x7427EF71u, 0x6B1CB68Fu, 0x25827A4Cu,
    0x4654444Au, 0x08CA8889u, 0x17F1D177u, 0x596F1DB4u, 0x2987628Bu, 0x6719AE48u,
    0x7822F7B6u, 0x36BC3B75u, 0x73168701u, 0x3D884BC2u, 0x22B3123Cu, 0x6C2DDEFFu,
    0x1CC5A1C0u, 0x525B6D03u, 0x4D6034FDu, 0x03FEF83Eu, 0x6028C638u, 0x2EB60AFBu,
    0x318D5305u, 0x7F139FC6u, 0x0FFBE0F9u, 0x41652C3Au, 0x5E5E75C4u, 0x10C0B907u,
    0x19930197u, 0x570DCD54u, 0x483694AAu, 0x06A85869u, 0x76402756u, 0x38DEEB95u,
    0x27E5B26Bu, 0x697B7EA8u, 0x0AAD40AEu, 0x44338C6Du, 0x5B08D593u, 0x15961950u,
    0x657E666Fu, 0x2BE0AAACu, 0x34DBF352u, 0x7A453F91u, 0x3FEF83E5u, 0x71714F26u,
    0x6E4A16D8u, 0x20D4DA1Bu, 0x503CA524u, 0x1EA269E7u, 0x01993019u, 0x4F07FCDAu,
    0x2CD1C2DCu, 0x624F0E1Fu, 0x7D7457E1u, 0x33EA9B22u, 0x4302E41Du, 0x0D9C28DEu,
    0x12A77120u, 0x5C39BDE3u, 0x664C065Du, 0x28D2CA9Eu, 0x37E99360u, 0x79775FA3u,
    0x099F209Cu, 0x4701EC5Fu, 0x583AB5A1u, 0x16A47962u, 0x75724764u, 0x3BEC8BA7u,
    0x24D7D259u, 0x6A491E9Au, 0x1AA161A5u, 0x543FAD66u, 0x4B04F498u, 0x059A385Bu,
    0x4030842Fu, 0x0EAE48ECu, 0x11951112u, 0x5F0BDDD1u, 0x2FE3A2EEu, 0x617D6E2Du,
    0x7E4637D3u, 0x30D8FB10u, 0x530EC516u, 0x1D9009D5u, 0x02AB502Bu, 0x4C359CE8u,
    0x3CDDE3D7u, 0x72432F14u, 0x6D7876EAu, 0x23E6BA29u, 0x2AB502B9u, 0x642BCE7Au,
    0x7B109784u, 0x358E5B47u, 0x45662478u, 0x0BF8E8BBu, 0x14C3B145u, 0x5A5D7D86u,
    0x398B4380u, 0x77158F43u, 0x682ED6BDu, 0x26B01A7Eu, 0x56586541u, 0x18C6A982u,
    0x07FDF07Cu, 0x49633CBFu, 0x0CC980CBu, 0x42574C08u, 0x5D6C15F6u, 0x13F2D935u,
    0x631AA60Au, 0x2D846AC9u, 0x32BF3337u, 0x7C21FFF4u, 0x1FF7C1F2u, 0x51690D31u,
    0x4E5254CFu, 0x00CC980Cu, 0x7024E733u, 0x3EBA2BF0u, 0x2181720Eu, 0x6F1FBECDu,
    0x3326032Eu, 0x7DB8CFEDu, 0x62839613u, 0x2C1D5AD0u, 0x5CF525EFu, 0x126BE92Cu,
    0x0D50B0D2u, 0x43CE7C11u, 0x20184217u, 0x6E868ED4u, 0x71BDD72Au, 0x3F231BE9u,
    0x4FCB64D6u, 0x0155A815u, 0x1E6EF1EBu, 0x50F03D28u, 0x155A815Cu, 0x5BC44D9Fu,
    0x44FF1461u, 0x0A61D8A2u, 0x7A89A79Du, 0x34176B5Eu, 0x2B2C32A0u, 0x65B2FE63u,
    0x0664C065u, 0x48FA0CA6u, 0x57C15558u, 0x195F999Bu, 0x69B7E6A4u, 0x27292A67u,
    0x38127399u, 0x768CBF5Au, 0x7FDF07CAu, 0x3141CB09u, 0x2E7A92F7u, 0x60E45E34u,
    0x100C210Bu, 0x5E92EDC8u, 0x41A9B436u, 0x0F3778F5u, 0x6CE146F3u, 0x227F8A30u,
    0x3D44D3CEu, 0x73DA1F0Du, 0x03326032u, 0x4DACACF1u, 0x5297F50Fu, 0x1C0939CCu,
    0x59A385B8u, 0x173D497Bu, 0x08061085u, 0x4698DC46u, 0x3670A379u, 0x78EE6FBAu,
    0x67D53644u, 0x294BFA87u, 0x4A9DC481u, 0x04030842u, 0x1B3851BCu, 0x55A69D7Fu,
    0x254EE240u, 0x6BD02E83u, 0x74EB777Du, 0x3A75BBBEu,
};
inline uint32_t crcEpochTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphTable: reflected CRC table for polynomial 0x96F49847.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0xA2E1160Fu, 0x682B1C91u, 0xCACA0A9Eu, 0xD0563922u, 0x72B72F2Du,
    0xB87D25B3u, 0x1A9C33BCu, 0x8D4542CBu, 0x2FA454C4u, 0xE56E5E5Au, 0x478F4855u,
    0x5D137BE9u, 0xFFF26DE6u, 0x35386778u, 0x97D97177u, 0x3763B519u, 0x9582A316u,
    0x5F48A988u, 0xFDA9BF87u, 0xE7358C3Bu, 0x45D49A34u, 0x8F1E90AAu, 0x2DFF86A5u,
    0xBA26F7D2u, 0x18C7E1DDu, 0xD20DEB43u, 0x70ECFD4Cu, 0x6A70CEF0u, 0xC891D8FFu,
    0x025BD261u, 0xA0BAC46Eu, 0x6EC76A32u, 0xCC267C3Du, 0x06EC76A3u, 0xA40D60ACu,
    0xBE915310u, 0x1C70451Fu, 0xD6BA4F81u, 0x745B598Eu, 0xE38228F9u, 0x41633EF6u,
    0x8BA93468u, 0x29482267u, 0x33D411DBu, 0x913507D4u, 0x5BFF0D4Au, 0xF91E1B45u,
    0x59A4DF2Bu, 0xFB45C924u, 0x318FC3BAu, 0x936ED5B5u, 0x89F2E609u, 0x2B13F006u,
    0xE1D9FA98u, 0x4338EC97u, 0xD4E19DE0u, 0x76008BEFu, 0xBCCA8171u, 0x1E2B977Eu,
    0x04B7A4C2u, 0xA656B2CDu, 0x6C9CB853u, 0xCE7DAE5Cu, 0xDD8ED464u, 0x7F6FC26Bu,
    0xB5A5C8F5u, 0x1744DEFAu, 0x0DD8ED46u, 0xAF39FB49u, 0x65F3F1D7u, 0xC712E7D8u,
    0x50CB96AFu, 0xF22A80A0u, 0x38E08A3Eu, 0x9A019C31u, 0x809DAF8Du, 0x227CB982u,
    0xE8B6B31Cu, 0x4A57A513u, 0xEAED617Du, 0x480C7772u, 0x82C67DECu, 0x20276BE3u,
    0x3ABB585Fu, 0x985A4E50u, 0x529044CEu, 0xF07152C1u, 0x67A823B6u, 0xC54935B9u,
    0x0F833F27u, 0xAD622928u, 0xB7FE1A94u, 0x151F0C9Bu, 0xDFD50605u, 0x7D34100Au,
    0xB349BE56u, 0x11A8A859u, 0xDB62A2C7u, 0x7983B4C8u, 0x631F8774u, 0xC1FE917Bu,
    0x0B349BE5u, 0xA9D58DEAu, 0x3E0CFC9Du, 0x9CEDEA92u, 0x5627E00Cu, 0xF4C6F603u,
    0xEE5AC5BFu, 0x4CBBD3B0u, 0x8671D92Eu, 0x2490CF21u, 0x842A0B4Fu, 0x26CB1D40u,
    0xEC0117DEu, 0x4EE001D1u, 0x547C326Du, 0xF69D2462u, 0x3C572EFCu, 0x9EB638F3u,
    0x096F4984u, 0xAB8E5F8Bu, 0x61445515u, 0xC3A5431Au, 0xD93970A6u, 0x7BD866A9u,
    0xB1126C37u, 0x13F37A38u, 0x96F49847u, 0x34158E48u, 0xFEDF84D6u, 0x5C3E92D9u,
    0x46A2A165u, 0xE443B76Au, 0x2E89BDF4u, 0x8C68ABFBu, 0x1BB1DA8Cu, 0xB950CC83u,
    0x739AC61Du, 0xD17BD012u, 0xCBE7E3AEu, 0x6906F5A1u, 0xA3CCFF3Fu, 0x012DE930u,
    0xA1972D5Eu, 0x03763B51u, 0xC9BC31CFu, 0x6B5D27C0u, 0x71C1147Cu, 0xD3200273u,
    0x19EA08EDu, 0xBB0B1EE2u, 0x2CD26F95u, 0x8E33799Au, 0x44F97304u, 0xE618650Bu,
    0xFC8456B7u, 0x5E6540B8u, 0x94AF4A26u, 0x364E5C29u, 0xF833F275u, 0x5AD2E47Au,
    0x9018EEE4u, 0x32F9F8EBu, 0x2865CB57u, 0x8A84DD58u, 0x404ED7C6u, 0xE2AFC1C9u,
    0x7576B0BEu, 0xD797A6B1u, 0x1D5DAC2Fu, 0xBFBCBA20u, 0xA520899Cu, 0x07C19F93u,
    0xCD0B950Du, 0x6FEA8302u, 0xCF50476Cu, 0x6DB15163u, 0xA77B5BFDu, 0x059A4DF2u,
    0x1F067E4Eu, 0xBDE76841u, 0x772D62DFu, 0xD5CC74D0u, 0x421505A7u, 0xE0F413A8u,
    0x2A3E1936u, 0x88DF0F39u, 0x92433C85u, 0x30A22A8Au, 0xFA682014u, 0x5889361Bu,
    0x4B7A4C23u, 0xE99B5A2Cu, 0x235150B2u, 0x81B046BDu, 0x9B2C7501u, 0x39CD630Eu,
    0xF3076990u, 0x51E67F9Fu, 0xC63F0EE8u, 0x64DE18E7u, 0xAE141279u, 0x0CF50476u,
    0x166937CAu, 0xB48821C5u, 0x7E422B5Bu, 0xDCA33D54u, 0x7C19F93Au, 0xDEF8EF35u,
    0x1432E5ABu, 0xB6D3F3A4u, 0xAC4FC018u, 0x0EAED617u, 0xC464DC89u, 0x6685CA86u,
    0xF15CBBF1u, 0x53BDADFEu, 0x9977A760u, 0x3B96B16Fu, 0x210A82D3u, 0x83EB94DCu,
    0x49219E42u, 0xEBC0884Du, 0x25BD2611u, 0x875C301Eu, 0x4D963A80u, 0xEF772C8Fu,
    0xF5EB1F33u, 0x570A093Cu, 0x9DC003A2u, 0x3F2115ADu, 0xA8F864DAu, 0x0A1972D5u,
    0xC0D3784Bu, 0x62326E44u, 0x78AE5DF8u, 0xDA4F4BF7u, 0x10854169u, 0xB2645766u,
    0x12DE9308u, 0xB03F8507u, 0x7AF58F99u, 0xD8149996u, 0xC288AA2Au, 0x6069BC25u,
    0xAAA3B6BBu, 0x0842A0B4u, 0x9F9BD1C3u, 0x3D7AC7CCu, 0xF7B0CD52u, 0x5551DB5Du,
    0x4FCDE8E1u, 0xED2CFEEEu, 0x27E6F470u, 0x8507E27Fu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChunkMode : uint16_t {
    Corrected = 0,
    Stalled = 4,
    OneShot = 2,
    Resolved = 3,
    Streaming = 5,
    Resident = 20,
    Draining = 12,
    Authoritative = 7,
    None = 8,
    Pending = 9,
    Reliable = 10,
    Duplicate = 11,
    Looping = 13,
    Ordered = 14,
    Queued = 56,
    Lost = 15,
    Unique = 16,
    Occluded = 34,
    Closed = 18,
    Unreliable = 38,
    Dirty = 21,
    Retired = 84,
    Sequenced = 44,
    Dynamic = 46,
    Clean = 24,
    Active = 100,
    Kinematic = 26,
    Trigger = 108,
    Sensor = 28,
    Culled = 58,
    Shared = 120,
    Muted = 31,
    Static = 32,
    Staged = 33,
    Awake = 136,
    Evicted = 140
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Corrected: return "Corrected";
        case ChunkMode::Stalled: return "Stalled";
        case ChunkMode::OneShot: return "OneShot";
        case ChunkMode::Resolved: return "Resolved";
        case ChunkMode::Streaming: return "Streaming";
        case ChunkMode::Resident: return "Resident";
        case ChunkMode::Draining: return "Draining";
        case ChunkMode::Authoritative: return "Authoritative";
        case ChunkMode::None: return "None";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Reliable: return "Reliable";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Ordered: return "Ordered";
        case ChunkMode::Queued: return "Queued";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Unique: return "Unique";
        case ChunkMode::Occluded: return "Occluded";
        case ChunkMode::Closed: return "Closed";
        case ChunkMode::Unreliable: return "Unreliable";
        case ChunkMode::Dirty: return "Dirty";
        case ChunkMode::Retired: return "Retired";
        case ChunkMode::Sequenced: return "Sequenced";
        case ChunkMode::Dynamic: return "Dynamic";
        case ChunkMode::Clean: return "Clean";
        case ChunkMode::Active: return "Active";
        case ChunkMode::Kinematic: return "Kinematic";
        case ChunkMode::Trigger: return "Trigger";
        case ChunkMode::Sensor: return "Sensor";
        case ChunkMode::Culled: return "Culled";
        case ChunkMode::Shared: return "Shared";
        case ChunkMode::Muted: return "Muted";
        case ChunkMode::Static: return "Static";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Awake: return "Awake";
        case ChunkMode::Evicted: return "Evicted";
    }
    return "?";
}

enum class NodeStateLite : uint16_t {
    Closed = 0,
    Visible = 2,
    Interpolated = 3,
    Looping = 6,
    Duplicate = 16,
    Trigger = 20,
    Queued = 7,
    OneShot = 8,
    Dynamic = 32,
    Late = 9,
    Clean = 40,
    Unique = 22,
    Culled = 48,
    Reliable = 13,
    Ordered = 56,
    Stalled = 60,
    Corrected = 64,
    Kinematic = 17,
    None = 18,
    Active = 38,
    Resolved = 80
};
inline const char* toString(NodeStateLite v) {
    switch (v) {
        case NodeStateLite::Closed: return "Closed";
        case NodeStateLite::Visible: return "Visible";
        case NodeStateLite::Interpolated: return "Interpolated";
        case NodeStateLite::Looping: return "Looping";
        case NodeStateLite::Duplicate: return "Duplicate";
        case NodeStateLite::Trigger: return "Trigger";
        case NodeStateLite::Queued: return "Queued";
        case NodeStateLite::OneShot: return "OneShot";
        case NodeStateLite::Dynamic: return "Dynamic";
        case NodeStateLite::Late: return "Late";
        case NodeStateLite::Clean: return "Clean";
        case NodeStateLite::Unique: return "Unique";
        case NodeStateLite::Culled: return "Culled";
        case NodeStateLite::Reliable: return "Reliable";
        case NodeStateLite::Ordered: return "Ordered";
        case NodeStateLite::Stalled: return "Stalled";
        case NodeStateLite::Corrected: return "Corrected";
        case NodeStateLite::Kinematic: return "Kinematic";
        case NodeStateLite::None: return "None";
        case NodeStateLite::Active: return "Active";
        case NodeStateLite::Resolved: return "Resolved";
    }
    return "?";
}

enum class NodeMode : uint16_t {
    Ducked = 0,
    Queued = 1,
    Reliable = 2,
    Trigger = 6,
    Dirty = 16,
    Faded = 5,
    Awake = 7,
    Resident = 14,
    Shared = 17,
    Staged = 9,
    Open = 10,
    Sensor = 11,
    Occluded = 12,
    Acked = 26,
    Culled = 15,
    Late = 60,
    Interpolated = 18
};
inline const char* toString(NodeMode v) {
    switch (v) {
        case NodeMode::Ducked: return "Ducked";
        case NodeMode::Queued: return "Queued";
        case NodeMode::Reliable: return "Reliable";
        case NodeMode::Trigger: return "Trigger";
        case NodeMode::Dirty: return "Dirty";
        case NodeMode::Faded: return "Faded";
        case NodeMode::Awake: return "Awake";
        case NodeMode::Resident: return "Resident";
        case NodeMode::Shared: return "Shared";
        case NodeMode::Staged: return "Staged";
        case NodeMode::Open: return "Open";
        case NodeMode::Sensor: return "Sensor";
        case NodeMode::Occluded: return "Occluded";
        case NodeMode::Acked: return "Acked";
        case NodeMode::Culled: return "Culled";
        case NodeMode::Late: return "Late";
        case NodeMode::Interpolated: return "Interpolated";
    }
    return "?";
}

class CursorWriter {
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
class PixelReaderLocal {
public:
    PixelReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneStatePacked {
    int32_t lod{};
    int32_t stance{};
    uint8_t ping{};
    int32_t armor{};
    uint32_t weapon{};
    uint16_t health{};
    float pitch{};
};
inline void write(CursorWriter& w, const LaneStatePacked& s) {
    w.writeVarint(0x4A38);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
}
inline bool read(PixelReaderLocal& r, LaneStatePacked& s) {
    if (r.readVarint() != 0x4A38u) return false;
    s.lod = static_cast<int32_t>(r.readBits(8));
    s.stance = static_cast<int32_t>(r.readBits(32));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.armor = static_cast<int32_t>(r.readBits(16));
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint16_t>(r.readBits(4));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// AnchorSinkLocal: ring of formatted log records; oldest overwritten when full.
class AnchorSinkLocal {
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

enum class SlotStateEx : uint16_t {
    Interpolated = 0,
    Duplicate = 2,
    Dynamic = 4,
    Resolved = 3,
    Trigger = 5,
    Open = 6,
    Clean = 12,
    Dirty = 7,
    Predicted = 8,
    Idle = 36,
    Sensor = 20,
    Occluded = 11,
    Ducked = 13,
    Unique = 14
};
inline const char* toString(SlotStateEx v) {
    switch (v) {
        case SlotStateEx::Interpolated: return "Interpolated";
        case SlotStateEx::Duplicate: return "Duplicate";
        case SlotStateEx::Dynamic: return "Dynamic";
        case SlotStateEx::Resolved: return "Resolved";
        case SlotStateEx::Trigger: return "Trigger";
        case SlotStateEx::Open: return "Open";
        case SlotStateEx::Clean: return "Clean";
        case SlotStateEx::Dirty: return "Dirty";
        case SlotStateEx::Predicted: return "Predicted";
        case SlotStateEx::Idle: return "Idle";
        case SlotStateEx::Sensor: return "Sensor";
        case SlotStateEx::Occluded: return "Occluded";
        case SlotStateEx::Ducked: return "Ducked";
        case SlotStateEx::Unique: return "Unique";
    }
    return "?";
}

enum class IslandModeStable : uint16_t {
    Streaming = 0,
    Idle = 2,
    Draining = 3,
    Ready = 12,
    Stalled = 16,
    Reliable = 5,
    Closed = 13,
    Culled = 28,
    Late = 32,
    Resident = 9,
    Dynamic = 10,
    Sequenced = 44,
    Queued = 48,
    Staged = 26,
    Unique = 14,
    Ordered = 15,
    Sleeping = 64,
    Locked = 34,
    Unreliable = 72,
    Muted = 19,
    Retired = 20,
    None = 21,
    Clean = 22,
    Visible = 23,
    Evicted = 96,
    Dirty = 25,
    Open = 104,
    Lost = 54,
    Faded = 29,
    Sensor = 58,
    Active = 120
};
inline const char* toString(IslandModeStable v) {
    switch (v) {
        case IslandModeStable::Streaming: return "Streaming";
        case IslandModeStable::Idle: return "Idle";
        case IslandModeStable::Draining: return "Draining";
        case IslandModeStable::Ready: return "Ready";
        case IslandModeStable::Stalled: return "Stalled";
        case IslandModeStable::Reliable: return "Reliable";
        case IslandModeStable::Closed: return "Closed";
        case IslandModeStable::Culled: return "Culled";
        case IslandModeStable::Late: return "Late";
        case IslandModeStable::Resident: return "Resident";
        case IslandModeStable::Dynamic: return "Dynamic";
        case IslandModeStable::Sequenced: return "Sequenced";
        case IslandModeStable::Queued: return "Queued";
        case IslandModeStable::Staged: return "Staged";
        case IslandModeStable::Unique: return "Unique";
        case IslandModeStable::Ordered: return "Ordered";
        case IslandModeStable::Sleeping: return "Sleeping";
        case IslandModeStable::Locked: return "Locked";
        case IslandModeStable::Unreliable: return "Unreliable";
        case IslandModeStable::Muted: return "Muted";
        case IslandModeStable::Retired: return "Retired";
        case IslandModeStable::None: return "None";
        case IslandModeStable::Clean: return "Clean";
        case IslandModeStable::Visible: return "Visible";
        case IslandModeStable::Evicted: return "Evicted";
        case IslandModeStable::Dirty: return "Dirty";
        case IslandModeStable::Open: return "Open";
        case IslandModeStable::Lost: return "Lost";
        case IslandModeStable::Faded: return "Faded";
        case IslandModeStable::Sensor: return "Sensor";
        case IslandModeStable::Active: return "Active";
    }
    return "?";
}

enum class SocketKind : uint16_t {
    Late = 0,
    Static = 1,
    Locked = 2,
    Duplicate = 12,
    Awake = 4,
    Staged = 5,
    Active = 6,
    Trigger = 28,
    Faded = 8,
    Muted = 36,
    OneShot = 10,
    Clean = 22,
    Pending = 24,
    Predicted = 13,
    Unreliable = 29,
    Kinematic = 15,
    Culled = 64,
    Occluded = 34,
    Lost = 72,
    Ready = 19,
    Shared = 80,
    Streaming = 42,
    Unique = 44,
    Dynamic = 46,
    None = 96,
    Resident = 25,
    Evicted = 26,
    Dirty = 108,
    Draining = 56,
    Closed = 116,
    Authoritative = 60,
    Queued = 124,
    Retired = 65,
    Corrected = 66,
    Stalled = 136
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Late: return "Late";
        case SocketKind::Static: return "Static";
        case SocketKind::Locked: return "Locked";
        case SocketKind::Duplicate: return "Duplicate";
        case SocketKind::Awake: return "Awake";
        case SocketKind::Staged: return "Staged";
        case SocketKind::Active: return "Active";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Muted: return "Muted";
        case SocketKind::OneShot: return "OneShot";
        case SocketKind::Clean: return "Clean";
        case SocketKind::Pending: return "Pending";
        case SocketKind::Predicted: return "Predicted";
        case SocketKind::Unreliable: return "Unreliable";
        case SocketKind::Kinematic: return "Kinematic";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Lost: return "Lost";
        case SocketKind::Ready: return "Ready";
        case SocketKind::Shared: return "Shared";
        case SocketKind::Streaming: return "Streaming";
        case SocketKind::Unique: return "Unique";
        case SocketKind::Dynamic: return "Dynamic";
        case SocketKind::None: return "None";
        case SocketKind::Resident: return "Resident";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Dirty: return "Dirty";
        case SocketKind::Draining: return "Draining";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Authoritative: return "Authoritative";
        case SocketKind::Queued: return "Queued";
        case SocketKind::Retired: return "Retired";
        case SocketKind::Corrected: return "Corrected";
        case SocketKind::Stalled: return "Stalled";
    }
    return "?";
}

} // namespace ath::net
