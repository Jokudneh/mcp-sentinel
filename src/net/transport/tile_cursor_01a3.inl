// src/net/transport/tile_cursor_01a3.inl
// ath engine 41.30-beta -- net/transport
#include <new>
#include <utility>
#include <atomic>
#include <thread>
#include <memory>
#include <functional>
#include <cstdlib>
#include <condition_variable>
#include <cstring>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_01a3 = "41.30-beta";

class CellWriterFast {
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
class PacketReaderOrdered {
public:
    PacketReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelState {
    uint16_t armor{};
    uint32_t score{};
    float velZ{};
    uint8_t mask{};
    int32_t team{};
    float posX{};
    uint8_t state{};
    uint8_t ammo{};
};
inline void write(CellWriterFast& w, const ChannelState& s) {
    w.writeVarint(0x781B);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
}
inline bool read(PacketReaderOrdered& r, ChannelState& s) {
    if (r.readVarint() != 0x781Bu) return false;
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.mask = static_cast<uint8_t>(r.readBits(8));
    s.team = static_cast<int32_t>(r.readBits(32));
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

class SlotWriter {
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
class NodeReaderMt {
public:
    NodeReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanState {
    float velX{};
    uint32_t score{};
    uint8_t health{};
    int32_t tick{};
    int32_t anim{};
    float posZ{};
};
inline void write(SlotWriter& w, const SpanState& s) {
    w.writeVarint(0x106D);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
}
inline bool read(NodeReaderMt& r, SpanState& s) {
    if (r.readVarint() != 0x106Du) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// LaneTable: reflected CRC table for polynomial 0x55CA0731.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x0CB70CBEu, 0x196E197Cu, 0x15D915C2u, 0x32DC32F8u, 0x3E6B3E46u,
    0x2BB22B84u, 0x2705273Au, 0x65B865F0u, 0x690F694Eu, 0x7CD67C8Cu, 0x70617032u,
    0x57645708u, 0x5BD35BB6u, 0x4E0A4E74u, 0x42BD42CAu, 0x60E4C583u, 0x6C53C93Du,
    0x798ADCFFu, 0x753DD041u, 0x5238F77Bu, 0x5E8FFBC5u, 0x4B56EE07u, 0x47E1E2B9u,
    0x055CA073u, 0x09EBACCDu, 0x1C32B90Fu, 0x1085B5B1u, 0x3780928Bu, 0x3B379E35u,
    0x2EEE8BF7u, 0x22598749u, 0x6A5D8565u, 0x66EA89DBu, 0x73339C19u, 0x7F8490A7u,
    0x5881B79Du, 0x5436BB23u, 0x41EFAEE1u, 0x4D58A25Fu, 0x0FE5E095u, 0x0352EC2Bu,
    0x168BF9E9u, 0x1A3CF557u, 0x3D39D26Du, 0x318EDED3u, 0x2457CB11u, 0x28E0C7AFu,
    0x0AB940E6u, 0x060E4C58u, 0x13D7599Au, 0x1F605524u, 0x3865721Eu, 0x34D27EA0u,
    0x210B6B62u, 0x2DBC67DCu, 0x6F012516u, 0x63B629A8u, 0x766F3C6Au, 0x7AD830D4u,
    0x5DDD17EEu, 0x516A1B50u, 0x44B30E92u, 0x4804022Cu, 0x7F2F04A9u, 0x73980817u,
    0x66411DD5u, 0x6AF6116Bu, 0x4DF33651u, 0x41443AEFu, 0x549D2F2Du, 0x582A2393u,
    0x1A976159u, 0x16206DE7u, 0x03F97825u, 0x0F4E749Bu, 0x284B53A1u, 0x24FC5F1Fu,
    0x31254ADDu, 0x3D924663u, 0x1FCBC12Au, 0x137CCD94u, 0x06A5D856u, 0x0A12D4E8u,
    0x2D17F3D2u, 0x21A0FF6Cu, 0x3479EAAEu, 0x38CEE610u, 0x7A73A4DAu, 0x76C4A864u,
    0x631DBDA6u, 0x6FAAB118u, 0x48AF9622u, 0x44189A9Cu, 0x51C18F5Eu, 0x5D7683E0u,
    0x157281CCu, 0x19C58D72u, 0x0C1C98B0u, 0x00AB940Eu, 0x27AEB334u, 0x2B19BF8Au,
    0x3EC0AA48u, 0x3277A6F6u, 0x70CAE43Cu, 0x7C7DE882u, 0x69A4FD40u, 0x6513F1FEu,
    0x4216D6C4u, 0x4EA1DA7Au, 0x5B78CFB8u, 0x57CFC306u, 0x7596444Fu, 0x792148F1u,
    0x6CF85D33u, 0x604F518Du, 0x474A76B7u, 0x4BFD7A09u, 0x5E246FCBu, 0x52936375u,
    0x102E21BFu, 0x1C992D01u, 0x094038C3u, 0x05F7347Du, 0x22F21347u, 0x2E451FF9u,
    0x3B9C0A3Bu, 0x372B0685u, 0x55CA0731u, 0x597D0B8Fu, 0x4CA41E4Du, 0x401312F3u,
    0x671635C9u, 0x6BA13977u, 0x7E782CB5u, 0x72CF200Bu, 0x307262C1u, 0x3CC56E7Fu,
    0x291C7BBDu, 0x25AB7703u, 0x02AE5039u, 0x0E195C87u, 0x1BC04945u, 0x177745FBu,
    0x352EC2B2u, 0x3999CE0Cu, 0x2C40DBCEu, 0x20F7D770u, 0x07F2F04Au, 0x0B45FCF4u,
    0x1E9CE936u, 0x122BE588u, 0x5096A742u, 0x5C21ABFCu, 0x49F8BE3Eu, 0x454FB280u,
    0x624A95BAu, 0x6EFD9904u, 0x7B248CC6u, 0x77938078u, 0x3F978254u, 0x33208EEAu,
    0x26F99B28u, 0x2A4E9796u, 0x0D4BB0ACu, 0x01FCBC12u, 0x1425A9D0u, 0x1892A56Eu,
    0x5A2FE7A4u, 0x5698EB1Au, 0x4341FED8u, 0x4FF6F266u, 0x68F3D55Cu, 0x6444D9E2u,
    0x719DCC20u, 0x7D2AC09Eu, 0x5F7347D7u, 0x53C44B69u, 0x461D5EABu, 0x4AAA5215u,
    0x6DAF752Fu, 0x61187991u, 0x74C16C53u, 0x787660EDu, 0x3ACB2227u, 0x367C2E99u,
    0x23A53B5Bu, 0x2F1237E5u, 0x081710DFu, 0x04A01C61u, 0x117909A3u, 0x1DCE051Du,
    0x2AE50398u, 0x26520F26u, 0x338B1AE4u, 0x3F3C165Au, 0x18393160u, 0x148E3DDEu,
    0x0157281Cu, 0x0DE024A2u, 0x4F5D6668u, 0x43EA6AD6u, 0x56337F14u, 0x5A8473AAu,
    0x7D815490u, 0x7136582Eu, 0x64EF4DECu, 0x68584152u, 0x4A01C61Bu, 0x46B6CAA5u,
    0x536FDF67u, 0x5FD8D3D9u, 0x78DDF4E3u, 0x746AF85Du, 0x61B3ED9Fu, 0x6D04E121u,
    0x2FB9A3EBu, 0x230EAF55u, 0x36D7BA97u, 0x3A60B629u, 0x1D659113u, 0x11D29DADu,
    0x040B886Fu, 0x08BC84D1u, 0x40B886FDu, 0x4C0F8A43u, 0x59D69F81u, 0x5561933Fu,
    0x7264B405u, 0x7ED3B8BBu, 0x6B0AAD79u, 0x67BDA1C7u, 0x2500E30Du, 0x29B7EFB3u,
    0x3C6EFA71u, 0x30D9F6CFu, 0x17DCD1F5u, 0x1B6BDD4Bu, 0x0EB2C889u, 0x0205C437u,
    0x205C437Eu, 0x2CEB4FC0u, 0x39325A02u, 0x358556BCu, 0x12807186u, 0x1E377D38u,
    0x0BEE68FAu, 0x07596444u, 0x45E4268Eu, 0x49532A30u, 0x5C8A3FF2u, 0x503D334Cu,
    0x77381476u, 0x7B8F18C8u, 0x6E560D0Au, 0x62E101B4u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
