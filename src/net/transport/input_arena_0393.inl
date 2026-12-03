// src/net/transport/input_arena_0393.inl
// ath engine 41.30-beta -- net/transport
#include <new>
#include <condition_variable>
#include <cstring>
#include <atomic>
#include <string>
#include <array>

namespace ath::net {

static constexpr const char* kBuild_0393 = "41.30-beta";

// EpochHeaderLite: wire header with sequence/ack window of 16 packets.
struct EpochHeaderLite {
    uint16_t protocol = 0xD808;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphTable: reflected CRC table for polynomial 0x17C63231.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x034A0058u, 0x069400B0u, 0x05DE00E8u, 0x0D280160u, 0x0E620138u,
    0x0BBC01D0u, 0x08F60188u, 0x1A5002C0u, 0x191A0298u, 0x1CC40270u, 0x1F8E0228u,
    0x177803A0u, 0x143203F8u, 0x11EC0310u, 0x12A60348u, 0x1B2C61E3u, 0x186661BBu,
    0x1DB86153u, 0x1EF2610Bu, 0x16046083u, 0x154E60DBu, 0x10906033u, 0x13DA606Bu,
    0x017C6323u, 0x0236637Bu, 0x07E86393u, 0x04A263CBu, 0x0C546243u, 0x0F1E621Bu,
    0x0AC062F3u, 0x098A62ABu, 0x19D4A7A5u, 0x1A9EA7FDu, 0x1F40A715u, 0x1C0AA74Du,
    0x14FCA6C5u, 0x17B6A69Du, 0x1268A675u, 0x1122A62Du, 0x0384A565u, 0x00CEA53Du,
    0x0510A5D5u, 0x065AA58Du, 0x0EACA405u, 0x0DE6A45Du, 0x0838A4B5u, 0x0B72A4EDu,
    0x02F8C646u, 0x01B2C61Eu, 0x046CC6F6u, 0x0726C6AEu, 0x0FD0C726u, 0x0C9AC77Eu,
    0x0944C796u, 0x0A0EC7CEu, 0x18A8C486u, 0x1BE2C4DEu, 0x1E3CC436u, 0x1D76C46Eu,
    0x1580C5E6u, 0x16CAC5BEu, 0x1314C556u, 0x105EC50Eu, 0x1C252B29u, 0x1F6F2B71u,
    0x1AB12B99u, 0x19FB2BC1u, 0x110D2A49u, 0x12472A11u, 0x17992AF9u, 0x14D32AA1u,
    0x067529E9u, 0x053F29B1u, 0x00E12959u, 0x03AB2901u, 0x0B5D2889u, 0x081728D1u,
    0x0DC92839u, 0x0E832861u, 0x07094ACAu, 0x04434A92u, 0x019D4A7Au, 0x02D74A22u,
    0x0A214BAAu, 0x096B4BF2u, 0x0CB54B1Au, 0x0FFF4B42u, 0x1D59480Au, 0x1E134852u,
    0x1BCD48BAu, 0x188748E2u, 0x1071496Au, 0x133B4932u, 0x16E549DAu, 0x15AF4982u,
    0x05F18C8Cu, 0x06BB8CD4u, 0x03658C3Cu, 0x002F8C64u, 0x08D98DECu, 0x0B938DB4u,
    0x0E4D8D5Cu, 0x0D078D04u, 0x1FA18E4Cu, 0x1CEB8E14u, 0x19358EFCu, 0x1A7F8EA4u,
    0x12898F2Cu, 0x11C38F74u, 0x141D8F9Cu, 0x17578FC4u, 0x1EDDED6Fu, 0x1D97ED37u,
    0x1849EDDFu, 0x1B03ED87u, 0x13F5EC0Fu, 0x10BFEC57u, 0x1561ECBFu, 0x162BECE7u,
    0x048DEFAFu, 0x07C7EFF7u, 0x0219EF1Fu, 0x0153EF47u, 0x09A5EECFu, 0x0AEFEE97u,
    0x0F31EE7Fu, 0x0C7BEE27u, 0x17C63231u, 0x148C3269u, 0x11523281u, 0x121832D9u,
    0x1AEE3351u, 0x19A43309u, 0x1C7A33E1u, 0x1F3033B9u, 0x0D9630F1u, 0x0EDC30A9u,
    0x0B023041u, 0x08483019u, 0x00BE3191u, 0x03F431C9u, 0x062A3121u, 0x05603179u,
    0x0CEA53D2u, 0x0FA0538Au, 0x0A7E5362u, 0x0934533Au, 0x01C252B2u, 0x028852EAu,
    0x07565202u, 0x041C525Au, 0x16BA5112u, 0x15F0514Au, 0x102E51A2u, 0x136451FAu,
    0x1B925072u, 0x18D8502Au, 0x1D0650C2u, 0x1E4C509Au, 0x0E129594u, 0x0D5895CCu,
    0x08869524u, 0x0BCC957Cu, 0x033A94F4u, 0x007094ACu, 0x05AE9444u, 0x06E4941Cu,
    0x14429754u, 0x1708970Cu, 0x12D697E4u, 0x119C97BCu, 0x196A9634u, 0x1A20966Cu,
    0x1FFE9684u, 0x1CB496DCu, 0x153EF477u, 0x1674F42Fu, 0x13AAF4C7u, 0x10E0F49Fu,
    0x1816F517u, 0x1B5CF54Fu, 0x1E82F5A7u, 0x1DC8F5FFu, 0x0F6EF6B7u, 0x0C24F6EFu,
    0x09FAF607u, 0x0AB0F65Fu, 0x0246F7D7u, 0x010CF78Fu, 0x04D2F767u, 0x0798F73Fu,
    0x0BE31918u, 0x08A91940u, 0x0D7719A8u, 0x0E3D19F0u, 0x06CB1878u, 0x05811820u,
    0x005F18C8u, 0x03151890u, 0x11B31BD8u, 0x12F91B80u, 0x17271B68u, 0x146D1B30u,
    0x1C9B1AB8u, 0x1FD11AE0u, 0x1A0F1A08u, 0x19451A50u, 0x10CF78FBu, 0x138578A3u,
    0x165B784Bu, 0x15117813u, 0x1DE7799Bu, 0x1EAD79C3u, 0x1B73792Bu, 0x18397973u,
    0x0A9F7A3Bu, 0x09D57A63u, 0x0C0B7A8Bu, 0x0F417AD3u, 0x07B77B5Bu, 0x04FD7B03u,
    0x01237BEBu, 0x02697BB3u, 0x1237BEBDu, 0x117DBEE5u, 0x14A3BE0Du, 0x17E9BE55u,
    0x1F1FBFDDu, 0x1C55BF85u, 0x198BBF6Du, 0x1AC1BF35u, 0x0867BC7Du, 0x0B2DBC25u,
    0x0EF3BCCDu, 0x0DB9BC95u, 0x054FBD1Du, 0x0605BD45u, 0x03DBBDADu, 0x0091BDF5u,
    0x091BDF5Eu, 0x0A51DF06u, 0x0F8FDFEEu, 0x0CC5DFB6u, 0x0433DE3Eu, 0x0779DE66u,
    0x02A7DE8Eu, 0x01EDDED6u, 0x134BDD9Eu, 0x1001DDC6u, 0x15DFDD2Eu, 0x1695DD76u,
    0x1E63DCFEu, 0x1D29DCA6u, 0x18F7DC4Eu, 0x1BBDDC16u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaFilterLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ReplicaFilterLite {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class LaneKindMt : uint16_t {
    Trigger = 0,
    Reliable = 1,
    Retired = 2,
    Dirty = 3,
    Awake = 4,
    Culled = 5,
    Authoritative = 6,
    Shared = 7,
    Late = 32,
    Ordered = 18,
    Clean = 40,
    Staged = 22,
    Sequenced = 12
};
inline const char* toString(LaneKindMt v) {
    switch (v) {
        case LaneKindMt::Trigger: return "Trigger";
        case LaneKindMt::Reliable: return "Reliable";
        case LaneKindMt::Retired: return "Retired";
        case LaneKindMt::Dirty: return "Dirty";
        case LaneKindMt::Awake: return "Awake";
        case LaneKindMt::Culled: return "Culled";
        case LaneKindMt::Authoritative: return "Authoritative";
        case LaneKindMt::Shared: return "Shared";
        case LaneKindMt::Late: return "Late";
        case LaneKindMt::Ordered: return "Ordered";
        case LaneKindMt::Clean: return "Clean";
        case LaneKindMt::Staged: return "Staged";
        case LaneKindMt::Sequenced: return "Sequenced";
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
class ContactReader {
public:
    ContactReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ReplicaRecord {
    float pitch{};
    float posY{};
    float posZ{};
    uint16_t stance{};
    int32_t score{};
    float velY{};
    uint32_t tick{};
};
inline void write(RegionWriter& w, const ReplicaRecord& s) {
    w.writeVarint(0x3CC6);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
}
inline bool read(ContactReader& r, ReplicaRecord& s) {
    if (r.readVarint() != 0x3CC6u) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.score = static_cast<int32_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

// TicketResolverFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TicketResolverFast {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandHeader: wire header with sequence/ack window of 16 packets.
struct IslandHeader {
    uint16_t protocol = 0x4E11;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(IslandHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const IslandHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BatchWriterMt {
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
class LayerReader {
public:
    LayerReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeRecord {
    uint8_t weapon{};
    float velX{};
    float posY{};
    uint8_t state{};
    uint64_t lod{};
};
inline void write(BatchWriterMt& w, const ProbeRecord& s) {
    w.writeVarint(0x60D8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
}
inline bool read(LayerReader& r, ProbeRecord& s) {
    if (r.readVarint() != 0x60D8u) return false;
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class CellWriter {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BatchMsgShared {
    uint32_t health{};
    uint64_t state{};
    uint64_t score{};
    int32_t ammo{};
    uint16_t stance{};
    uint16_t lod{};
    int32_t mask{};
    float posY{};
};
inline void write(CellWriter& w, const BatchMsgShared& s) {
    w.writeVarint(0xEE43);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
}
inline bool read(SlotReader& r, BatchMsgShared& s) {
    if (r.readVarint() != 0xEE43u) return false;
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(16));
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.mask = static_cast<int32_t>(r.readBits(8));
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

} // namespace ath::net
