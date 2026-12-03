// include/ath/net/glyph_window_0194.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <thread>
#include <memory>
#include <cstdlib>
#include <cstddef>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_0194 = "41.30-beta";

enum class FenceKind : uint16_t {
    Resident = 0,
    Unreliable = 1,
    Predicted = 2,
    Culled = 6,
    Locked = 16,
    Awake = 5,
    Sleeping = 24,
    Pending = 7,
    Ready = 17,
    Duplicate = 36,
    Authoritative = 10,
    Static = 44,
    Dynamic = 48,
    Closed = 52,
    Clean = 56,
    Staged = 60,
    Ducked = 64
};
inline const char* toString(FenceKind v) {
    switch (v) {
        case FenceKind::Resident: return "Resident";
        case FenceKind::Unreliable: return "Unreliable";
        case FenceKind::Predicted: return "Predicted";
        case FenceKind::Culled: return "Culled";
        case FenceKind::Locked: return "Locked";
        case FenceKind::Awake: return "Awake";
        case FenceKind::Sleeping: return "Sleeping";
        case FenceKind::Pending: return "Pending";
        case FenceKind::Ready: return "Ready";
        case FenceKind::Duplicate: return "Duplicate";
        case FenceKind::Authoritative: return "Authoritative";
        case FenceKind::Static: return "Static";
        case FenceKind::Dynamic: return "Dynamic";
        case FenceKind::Closed: return "Closed";
        case FenceKind::Clean: return "Clean";
        case FenceKind::Staged: return "Staged";
        case FenceKind::Ducked: return "Ducked";
    }
    return "?";
}

class SocketWriter {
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
class EntryReader {
public:
    EntryReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandRecordStable {
    float velX{};
    float posY{};
    int32_t ping{};
    int32_t stance{};
    float yaw{};
};
inline void write(SocketWriter& w, const IslandRecordStable& s) {
    w.writeVarint(0xBA13);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
}
inline bool read(EntryReader& r, IslandRecordStable& s) {
    if (r.readVarint() != 0xBA13u) return false;
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// LayerActorFast: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct LayerActorFast {
    int32_t anim{};
    uint64_t flags{};
    uint8_t state{};
    uint16_t mask{};
};
class EpochBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerActorFast(const LayerActorFast* base, const LayerActorFast* cur, size_t count, EpochBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
    }
    w.flush();
    return changed;
}

// TicketEntityShared: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TicketEntityShared {
    uint16_t flags{};
    uint16_t ping{};
    uint16_t seq{};
    uint32_t anim{};
    int32_t weapon{};
};
class ProbeBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntityShared(const TicketEntityShared* base, const TicketEntityShared* cur, size_t count, ProbeBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
    }
    w.flush();
    return changed;
}

// ShardActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ShardActor {
    uint8_t mask{};
    uint16_t score{};
    int32_t tick{};
    uint16_t armor{};
};
class BatchBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardActor(const ShardActor* base, const ShardActor* cur, size_t count, BatchBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
    }
    w.flush();
    return changed;
}

// RegionActorOrdered: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct RegionActorOrdered {
    uint16_t seq{};
    uint64_t state{};
    uint64_t tick{};
    int32_t weapon{};
};
class BatchBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorOrdered(const RegionActorOrdered* base, const RegionActorOrdered* cur, size_t count, BatchBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// RegionSinkMt: ring of formatted log records; oldest overwritten when full.
class RegionSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class LaneWriter {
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
class LaneReaderStable {
public:
    LaneReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TokenRecordEx {
    float velX{};
    int32_t score{};
    int32_t lod{};
    int32_t weapon{};
    int32_t ping{};
    float posZ{};
};
inline void write(LaneWriter& w, const TokenRecordEx& s) {
    w.writeVarint(0x3DA6);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
}
inline bool read(LaneReaderStable& r, TokenRecordEx& s) {
    if (r.readVarint() != 0x3DA6u) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.score = static_cast<int32_t>(r.readBits(16));
    s.lod = static_cast<int32_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// ReplicaTable: reflected CRC table for polynomial 0x25256001.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x39FF8641u, 0x39B5CC81u, 0x004A4AC0u, 0x39215901u, 0x00DEDF40u,
    0x00949580u, 0x396B13C1u, 0x38087201u, 0x01F7F440u, 0x01BDBE80u, 0x384238C1u,
    0x01292B00u, 0x38D6AD41u, 0x389CE781u, 0x016361C0u, 0x3A5A2401u, 0x03A5A240u,
    0x03EFE880u, 0x3A106EC1u, 0x037B7D00u, 0x3A84FB41u, 0x3ACEB181u, 0x033137C0u,
    0x02525600u, 0x3BADD041u, 0x3BE79A81u, 0x02181CC0u, 0x3B730F01u, 0x028C8940u,
    0x02C6C380u, 0x3B3945C1u, 0x3EFE8801u, 0x07010E40u, 0x074B4480u, 0x3EB4C2C1u,
    0x07DFD100u, 0x3E205741u, 0x3E6A1D81u, 0x07959BC0u, 0x06F6FA00u, 0x3F097C41u,
    0x3F433681u, 0x06BCB0C0u, 0x3FD7A301u, 0x06282540u, 0x06626F80u, 0x3F9DE9C1u,
    0x04A4AC00u, 0x3D5B2A41u, 0x3D116081u, 0x04EEE6C0u, 0x3D85F501u, 0x047A7340u,
    0x04303980u, 0x3DCFBFC1u, 0x3CACDE01u, 0x05535840u, 0x05191280u, 0x3CE694C1u,
    0x058D8700u, 0x3C720141u, 0x3C384B81u, 0x05C7CDC0u, 0x37B7D001u, 0x0E485640u,
    0x0E021C80u, 0x37FD9AC1u, 0x0E968900u, 0x37690F41u, 0x37234581u, 0x0EDCC3C0u,
    0x0FBFA200u, 0x36402441u, 0x360A6E81u, 0x0FF5E8C0u, 0x369EFB01u, 0x0F617D40u,
    0x0F2B3780u, 0x36D4B1C1u, 0x0DEDF400u, 0x34127241u, 0x34583881u, 0x0DA7BEC0u,
    0x34CCAD01u, 0x0D332B40u, 0x0D796180u, 0x3486E7C1u, 0x35E58601u, 0x0C1A0040u,
    0x0C504A80u, 0x35AFCCC1u, 0x0CC4DF00u, 0x353B5941u, 0x35711381u, 0x0C8E95C0u,
    0x09495800u, 0x30B6DE41u, 0x30FC9481u, 0x090312C0u, 0x30680101u, 0x09978740u,
    0x09DDCD80u, 0x30224BC1u, 0x31412A01u, 0x08BEAC40u, 0x08F4E680u, 0x310B60C1u,
    0x08607300u, 0x319FF541u, 0x31D5BF81u, 0x082A39C0u, 0x33137C01u, 0x0AECFA40u,
    0x0AA6B080u, 0x335936C1u, 0x0A322500u, 0x33CDA341u, 0x3387E981u, 0x0A786FC0u,
    0x0B1B0E00u, 0x32E48841u, 0x32AEC281u, 0x0B5144C0u, 0x323A5701u, 0x0BC5D140u,
    0x0B8F9B80u, 0x32701DC1u, 0x25256001u, 0x1CDAE640u, 0x1C90AC80u, 0x256F2AC1u,
    0x1C043900u, 0x25FBBF41u, 0x25B1F581u, 0x1C4E73C0u, 0x1D2D1200u, 0x24D29441u,
    0x2498DE81u, 0x1D6758C0u, 0x240C4B01u, 0x1DF3CD40u, 0x1DB98780u, 0x244601C1u,
    0x1F7F4400u, 0x2680C241u, 0x26CA8881u, 0x1F350EC0u, 0x265E1D01u, 0x1FA19B40u,
    0x1FEBD180u, 0x261457C1u, 0x27773601u, 0x1E88B040u, 0x1EC2FA80u, 0x273D7CC1u,
    0x1E566F00u, 0x27A9E941u, 0x27E3A381u, 0x1E1C25C0u, 0x1BDBE800u, 0x22246E41u,
    0x226E2481u, 0x1B91A2C0u, 0x22FAB101u, 0x1B053740u, 0x1B4F7D80u, 0x22B0FBC1u,
    0x23D39A01u, 0x1A2C1C40u, 0x1A665680u, 0x2399D0C1u, 0x1AF2C300u, 0x230D4541u,
    0x23470F81u, 0x1AB889C0u, 0x2181CC01u, 0x187E4A40u, 0x18340080u, 0x21CB86C1u,
    0x18A09500u, 0x215F1341u, 0x21155981u, 0x18EADFC0u, 0x1989BE00u, 0x20763841u,
    0x203C7281u, 0x19C3F4C0u, 0x20A8E701u, 0x19576140u, 0x191D2B80u, 0x20E2ADC1u,
    0x1292B000u, 0x2B6D3641u, 0x2B277C81u, 0x12D8FAC0u, 0x2BB3E901u, 0x124C6F40u,
    0x12062580u, 0x2BF9A3C1u, 0x2A9AC201u, 0x13654440u, 0x132F0E80u, 0x2AD088C1u,
    0x13BB9B00u, 0x2A441D41u, 0x2A0E5781u, 0x13F1D1C0u, 0x28C89401u, 0x11371240u,
    0x117D5880u, 0x2882DEC1u, 0x11E9CD00u, 0x28164B41u, 0x285C0181u, 0x11A387C0u,
    0x10C0E600u, 0x293F6041u, 0x29752A81u, 0x108AACC0u, 0x29E1BF01u, 0x101E3940u,
    0x10547380u, 0x29ABF5C1u, 0x2C6C3801u, 0x1593BE40u, 0x15D9F480u, 0x2C2672C1u,
    0x154D6100u, 0x2CB2E741u, 0x2CF8AD81u, 0x15072BC0u, 0x14644A00u, 0x2D9BCC41u,
    0x2DD18681u, 0x142E00C0u, 0x2D451301u, 0x14BA9540u, 0x14F0DF80u, 0x2D0F59C1u,
    0x16361C00u, 0x2FC99A41u, 0x2F83D081u, 0x167C56C0u, 0x2F174501u, 0x16E8C340u,
    0x16A28980u, 0x2F5D0FC1u, 0x2E3E6E01u, 0x17C1E840u, 0x178BA280u, 0x2E7424C1u,
    0x171F3700u, 0x2EE0B141u, 0x2EAAFB81u, 0x17557DC0u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkHeaderMt: wire header with sequence/ack window of 32 packets.
struct ChunkHeaderMt {
    uint16_t protocol = 0x1318;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChunkHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChunkHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// FenceHeaderFast: wire header with sequence/ack window of 32 packets.
struct FenceHeaderFast {
    uint16_t protocol = 0xD509;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeaderFast& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeaderFast& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class GlyphStateLinear : uint16_t {
    Resident = 0,
    Late = 1,
    Unreliable = 2,
    Sensor = 6,
    Open = 4,
    Ducked = 5,
    Queued = 24,
    Reliable = 28,
    Ready = 8,
    Evicted = 9,
    Faded = 10,
    Interpolated = 44,
    Streaming = 12,
    Duplicate = 13,
    Authoritative = 29,
    Resolved = 15,
    Closed = 64,
    Stalled = 68,
    Occluded = 18,
    Sequenced = 76,
    Awake = 20,
    Unique = 42,
    Dirty = 45,
    Lost = 92,
    Muted = 25
};
inline const char* toString(GlyphStateLinear v) {
    switch (v) {
        case GlyphStateLinear::Resident: return "Resident";
        case GlyphStateLinear::Late: return "Late";
        case GlyphStateLinear::Unreliable: return "Unreliable";
        case GlyphStateLinear::Sensor: return "Sensor";
        case GlyphStateLinear::Open: return "Open";
        case GlyphStateLinear::Ducked: return "Ducked";
        case GlyphStateLinear::Queued: return "Queued";
        case GlyphStateLinear::Reliable: return "Reliable";
        case GlyphStateLinear::Ready: return "Ready";
        case GlyphStateLinear::Evicted: return "Evicted";
        case GlyphStateLinear::Faded: return "Faded";
        case GlyphStateLinear::Interpolated: return "Interpolated";
        case GlyphStateLinear::Streaming: return "Streaming";
        case GlyphStateLinear::Duplicate: return "Duplicate";
        case GlyphStateLinear::Authoritative: return "Authoritative";
        case GlyphStateLinear::Resolved: return "Resolved";
        case GlyphStateLinear::Closed: return "Closed";
        case GlyphStateLinear::Stalled: return "Stalled";
        case GlyphStateLinear::Occluded: return "Occluded";
        case GlyphStateLinear::Sequenced: return "Sequenced";
        case GlyphStateLinear::Awake: return "Awake";
        case GlyphStateLinear::Unique: return "Unique";
        case GlyphStateLinear::Dirty: return "Dirty";
        case GlyphStateLinear::Lost: return "Lost";
        case GlyphStateLinear::Muted: return "Muted";
    }
    return "?";
}

class SocketWriterDense {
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
class ChannelReaderFast {
public:
    ChannelReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerMsgLinear {
    uint64_t lod{};
    uint64_t team{};
    int32_t ping{};
    int32_t flags{};
    uint8_t tick{};
};
inline void write(SocketWriterDense& w, const LayerMsgLinear& s) {
    w.writeVarint(0x3902);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(ChannelReaderFast& r, LayerMsgLinear& s) {
    if (r.readVarint() != 0x3902u) return false;
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
