// src/net/schema/contact_tree_064f.cpp
// ath engine 41.30-beta -- net/schema
#include <new>
#include <memory>
#include <thread>
#include <condition_variable>
#include <vector>
#include <string>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_064f = "41.30-beta";

class ReplicaWriter {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotState {
    uint32_t state{};
    uint32_t mask{};
    float posY{};
    uint16_t health{};
    float velY{};
    uint8_t seq{};
};
inline void write(ReplicaWriter& w, const SlotState& s) {
    w.writeVarint(0x2F05);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
}
inline bool read(IslandReader& r, SlotState& s) {
    if (r.readVarint() != 0x2F05u) return false;
    s.state = static_cast<uint32_t>(r.readBits(8));
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.health = static_cast<uint16_t>(r.readBits(4));
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.seq = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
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
class ChunkReaderLinear {
public:
    ChunkReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketStatePacked {
    uint32_t ammo{};
    int32_t state{};
    int32_t mask{};
    uint64_t flags{};
    float posZ{};
};
inline void write(ProbeWriter& w, const BucketStatePacked& s) {
    w.writeVarint(0x6B0E);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
}
inline bool read(ChunkReaderLinear& r, BucketStatePacked& s) {
    if (r.readVarint() != 0x6B0Eu) return false;
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.state = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// FrameTable: reflected CRC table for polynomial 0xE59124AD.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0xE0E0CB53u, 0x0AE3DFFDu, 0xEA0314AEu, 0x15C7BFFAu, 0xF52774A9u,
    0x1F246007u, 0xFFC4AB54u, 0x2B8F7FF4u, 0xCB6FB4A7u, 0x216CA009u, 0xC18C6B5Au,
    0x3E48C00Eu, 0xDEA80B5Du, 0x34AB1FF3u, 0xD44BD4A0u, 0x571EFFE8u, 0xB7FE34BBu,
    0x5DFD2015u, 0xBD1DEB46u, 0x42D94012u, 0xA2398B41u, 0x483A9FEFu, 0xA8DA54BCu,
    0x7C91801Cu, 0x9C714B4Fu, 0x76725FE1u, 0x969294B2u, 0x69563FE6u, 0x89B6F4B5u,
    0x63B5E01Bu, 0x83552B48u, 0xAE3DFFD0u, 0x4EDD3483u, 0xA4DE202Du, 0x443EEB7Eu,
    0xBBFA402Au, 0x5B1A8B79u, 0xB1199FD7u, 0x51F95484u, 0x85B28024u, 0x65524B77u,
    0x8F515FD9u, 0x6FB1948Au, 0x90753FDEu, 0x7095F48Du, 0x9A96E023u, 0x7A762B70u,
    0xF9230038u, 0x19C3CB6Bu, 0xF3C0DFC5u, 0x13201496u, 0xECE4BFC2u, 0x0C047491u,
    0xE607603Fu, 0x06E7AB6Cu, 0xD2AC7FCCu, 0x324CB49Fu, 0xD84FA031u, 0x38AF6B62u,
    0xC76BC036u, 0x278B0B65u, 0xCD881FCBu, 0x2D68D498u, 0x9759B6FBu, 0x77B97DA8u,
    0x9DBA6906u, 0x7D5AA255u, 0x829E0901u, 0x627EC252u, 0x887DD6FCu, 0x689D1DAFu,
    0xBCD6C90Fu, 0x5C36025Cu, 0xB63516F2u, 0x56D5DDA1u, 0xA91176F5u, 0x49F1BDA6u,
    0xA3F2A908u, 0x4312625Bu, 0xC0474913u, 0x20A78240u, 0xCAA496EEu, 0x2A445DBDu,
    0xD580F6E9u, 0x35603DBAu, 0xDF632914u, 0x3F83E247u, 0xEBC836E7u, 0x0B28FDB4u,
    0xE12BE91Au, 0x01CB2249u, 0xFE0F891Du, 0x1EEF424Eu, 0xF4EC56E0u, 0x140C9DB3u,
    0x3964492Bu, 0xD9848278u, 0x338796D6u, 0xD3675D85u, 0x2CA3F6D1u, 0xCC433D82u,
    0x2640292Cu, 0xC6A0E27Fu, 0x12EB36DFu, 0xF20BFD8Cu, 0x1808E922u, 0xF8E82271u,
    0x072C8925u, 0xE7CC4276u, 0x0DCF56D8u, 0xED2F9D8Bu, 0x6E7AB6C3u, 0x8E9A7D90u,
    0x6499693Eu, 0x8479A26Du, 0x7BBD0939u, 0x9B5DC26Au, 0x715ED6C4u, 0x91BE1D97u,
    0x45F5C937u, 0xA5150264u, 0x4F1616CAu, 0xAFF6DD99u, 0x503276CDu, 0xB0D2BD9Eu,
    0x5AD1A930u, 0xBA316263u, 0xE59124ADu, 0x0571EFFEu, 0xEF72FB50u, 0x0F923003u,
    0xF0569B57u, 0x10B65004u, 0xFAB544AAu, 0x1A558FF9u, 0xCE1E5B59u, 0x2EFE900Au,
    0xC4FD84A4u, 0x241D4FF7u, 0xDBD9E4A3u, 0x3B392FF0u, 0xD13A3B5Eu, 0x31DAF00Du,
    0xB28FDB45u, 0x526F1016u, 0xB86C04B8u, 0x588CCFEBu, 0xA74864BFu, 0x47A8AFECu,
    0xADABBB42u, 0x4D4B7011u, 0x9900A4B1u, 0x79E06FE2u, 0x93E37B4Cu, 0x7303B01Fu,
    0x8CC71B4Bu, 0x6C27D018u, 0x8624C4B6u, 0x66C40FE5u, 0x4BACDB7Du, 0xAB4C102Eu,
    0x414F0480u, 0xA1AFCFD3u, 0x5E6B6487u, 0xBE8BAFD4u, 0x5488BB7Au, 0xB4687029u,
    0x6023A489u, 0x80C36FDAu, 0x6AC07B74u, 0x8A20B027u, 0x75E41B73u, 0x9504D020u,
    0x7F07C48Eu, 0x9FE70FDDu, 0x1CB22495u, 0xFC52EFC6u, 0x1651FB68u, 0xF6B1303Bu,
    0x09759B6Fu, 0xE995503Cu, 0x03964492u, 0xE3768FC1u, 0x373D5B61u, 0xD7DD9032u,
    0x3DDE849Cu, 0xDD3E4FCFu, 0x22FAE49Bu, 0xC21A2FC8u, 0x28193B66u, 0xC8F9F035u,
    0x72C89256u, 0x92285905u, 0x782B4DABu, 0x98CB86F8u, 0x670F2DACu, 0x87EFE6FFu,
    0x6DECF251u, 0x8D0C3902u, 0x5947EDA2u, 0xB9A726F1u, 0x53A4325Fu, 0xB344F90Cu,
    0x4C805258u, 0xAC60990Bu, 0x46638DA5u, 0xA68346F6u, 0x25D66DBEu, 0xC536A6EDu,
    0x2F35B243u, 0xCFD57910u, 0x3011D244u, 0xD0F11917u, 0x3AF20DB9u, 0xDA12C6EAu,
    0x0E59124Au, 0xEEB9D919u, 0x04BACDB7u, 0xE45A06E4u, 0x1B9EADB0u, 0xFB7E66E3u,
    0x117D724Du, 0xF19DB91Eu, 0xDCF56D86u, 0x3C15A6D5u, 0xD616B27Bu, 0x36F67928u,
    0xC932D27Cu, 0x29D2192Fu, 0xC3D10D81u, 0x2331C6D2u, 0xF77A1272u, 0x179AD921u,
    0xFD99CD8Fu, 0x1D7906DCu, 0xE2BDAD88u, 0x025D66DBu, 0xE85E7275u, 0x08BEB926u,
    0x8BEB926Eu, 0x6B0B593Du, 0x81084D93u, 0x61E886C0u, 0x9E2C2D94u, 0x7ECCE6C7u,
    0x94CFF269u, 0x742F393Au, 0xA064ED9Au, 0x408426C9u, 0xAA873267u, 0x4A67F934u,
    0xB5A35260u, 0x55439933u, 0xBF408D9Du, 0x5FA046CEu,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SpanMode : uint16_t {
    Closed = 0,
    Idle = 4,
    Resident = 2,
    Faded = 6,
    Unique = 8,
    Duplicate = 5,
    Queued = 7,
    Lost = 9,
    Pending = 10,
    Streaming = 36,
    Trigger = 11,
    OneShot = 12,
    Looping = 48,
    Sensor = 52,
    Corrected = 14,
    Occluded = 15,
    Muted = 16,
    None = 17,
    Clean = 72
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Closed: return "Closed";
        case SpanMode::Idle: return "Idle";
        case SpanMode::Resident: return "Resident";
        case SpanMode::Faded: return "Faded";
        case SpanMode::Unique: return "Unique";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Queued: return "Queued";
        case SpanMode::Lost: return "Lost";
        case SpanMode::Pending: return "Pending";
        case SpanMode::Streaming: return "Streaming";
        case SpanMode::Trigger: return "Trigger";
        case SpanMode::OneShot: return "OneShot";
        case SpanMode::Looping: return "Looping";
        case SpanMode::Sensor: return "Sensor";
        case SpanMode::Corrected: return "Corrected";
        case SpanMode::Occluded: return "Occluded";
        case SpanMode::Muted: return "Muted";
        case SpanMode::None: return "None";
        case SpanMode::Clean: return "Clean";
    }
    return "?";
}

} // namespace ath::net
