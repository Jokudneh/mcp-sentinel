// src/net/replication/handle_map_0267.cpp
// ath engine 41.30-beta -- net/replication
#include <atomic>
#include <cstring>
#include <new>
#include <condition_variable>
#include <array>
#include <cstdlib>
#include <functional>
#include <cstdint>
#include <vector>
#include <thread>
#include "ath/core/channel_heap_051c.h"

namespace ath::net {

static constexpr const char* kBuild_0267 = "41.30-beta";

// TicketEntitySparse: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TicketEntitySparse {
    uint8_t score{};
    uint16_t state{};
    uint16_t ping{};
    uint8_t tick{};
};
class SocketBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntitySparse(const TicketEntitySparse* base, const TicketEntitySparse* cur, size_t count, SocketBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
    }
    w.flush();
    return changed;
}

// GlyphTable: reflected CRC table for polynomial 0x73FBB77F.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x012819B3u, 0x02503366u, 0x03782AD5u, 0x04A066CCu, 0x05887F7Fu,
    0x06F055AAu, 0x07D84C19u, 0x0940CD98u, 0x0868D42Bu, 0x0B10FEFEu, 0x0A38E74Du,
    0x0DE0AB54u, 0x0CC8B2E7u, 0x0FB09832u, 0x0E988181u, 0x12819B30u, 0x13A98283u,
    0x10D1A856u, 0x11F9B1E5u, 0x1621FDFCu, 0x1709E44Fu, 0x1471CE9Au, 0x1559D729u,
    0x1BC156A8u, 0x1AE94F1Bu, 0x199165CEu, 0x18B97C7Du, 0x1F613064u, 0x1E4929D7u,
    0x1D310302u, 0x1C191AB1u, 0x25033660u, 0x242B2FD3u, 0x27530506u, 0x267B1CB5u,
    0x21A350ACu, 0x208B491Fu, 0x23F363CAu, 0x22DB7A79u, 0x2C43FBF8u, 0x2D6BE24Bu,
    0x2E13C89Eu, 0x2F3BD12Du, 0x28E39D34u, 0x29CB8487u, 0x2AB3AE52u, 0x2B9BB7E1u,
    0x3782AD50u, 0x36AAB4E3u, 0x35D29E36u, 0x34FA8785u, 0x3322CB9Cu, 0x320AD22Fu,
    0x3172F8FAu, 0x305AE149u, 0x3EC260C8u, 0x3FEA797Bu, 0x3C9253AEu, 0x3DBA4A1Du,
    0x3A620604u, 0x3B4A1FB7u, 0x38323562u, 0x391A2CD1u, 0x4A066CC0u, 0x4B2E7573u,
    0x48565FA6u, 0x497E4615u, 0x4EA60A0Cu, 0x4F8E13BFu, 0x4CF6396Au, 0x4DDE20D9u,
    0x4346A158u, 0x426EB8EBu, 0x4116923Eu, 0x403E8B8Du, 0x47E6C794u, 0x46CEDE27u,
    0x45B6F4F2u, 0x449EED41u, 0x5887F7F0u, 0x59AFEE43u, 0x5AD7C496u, 0x5BFFDD25u,
    0x5C27913Cu, 0x5D0F888Fu, 0x5E77A25Au, 0x5F5FBBE9u, 0x51C73A68u, 0x50EF23DBu,
    0x5397090Eu, 0x52BF10BDu, 0x55675CA4u, 0x544F4517u, 0x57376FC2u, 0x561F7671u,
    0x6F055AA0u, 0x6E2D4313u, 0x6D5569C6u, 0x6C7D7075u, 0x6BA53C6Cu, 0x6A8D25DFu,
    0x69F50F0Au, 0x68DD16B9u, 0x66459738u, 0x676D8E8Bu, 0x6415A45Eu, 0x653DBDEDu,
    0x62E5F1F4u, 0x63CDE847u, 0x60B5C292u, 0x619DDB21u, 0x7D84C190u, 0x7CACD823u,
    0x7FD4F2F6u, 0x7EFCEB45u, 0x7924A75Cu, 0x780CBEEFu, 0x7B74943Au, 0x7A5C8D89u,
    0x74C40C08u, 0x75EC15BBu, 0x76943F6Eu, 0x77BC26DDu, 0x70646AC4u, 0x714C7377u,
    0x723459A2u, 0x731C4011u, 0x73FBB77Fu, 0x72D3AECCu, 0x71AB8419u, 0x70839DAAu,
    0x775BD1B3u, 0x7673C800u, 0x750BE2D5u, 0x7423FB66u, 0x7ABB7AE7u, 0x7B936354u,
    0x78EB4981u, 0x79C35032u, 0x7E1B1C2Bu, 0x7F330598u, 0x7C4B2F4Du, 0x7D6336FEu,
    0x617A2C4Fu, 0x605235FCu, 0x632A1F29u, 0x6202069Au, 0x65DA4A83u, 0x64F25330u,
    0x678A79E5u, 0x66A26056u, 0x683AE1D7u, 0x6912F864u, 0x6A6AD2B1u, 0x6B42CB02u,
    0x6C9A871Bu, 0x6DB29EA8u, 0x6ECAB47Du, 0x6FE2ADCEu, 0x56F8811Fu, 0x57D098ACu,
    0x54A8B279u, 0x5580ABCAu, 0x5258E7D3u, 0x5370FE60u, 0x5008D4B5u, 0x5120CD06u,
    0x5FB84C87u, 0x5E905534u, 0x5DE87FE1u, 0x5CC06652u, 0x5B182A4Bu, 0x5A3033F8u,
    0x5948192Du, 0x5860009Eu, 0x44791A2Fu, 0x4551039Cu, 0x46292949u, 0x470130FAu,
    0x40D97CE3u, 0x41F16550u, 0x42894F85u, 0x43A15636u, 0x4D39D7B7u, 0x4C11CE04u,
    0x4F69E4D1u, 0x4E41FD62u, 0x4999B17Bu, 0x48B1A8C8u, 0x4BC9821Du, 0x4AE19BAEu,
    0x39FDDBBFu, 0x38D5C20Cu, 0x3BADE8D9u, 0x3A85F16Au, 0x3D5DBD73u, 0x3C75A4C0u,
    0x3F0D8E15u, 0x3E2597A6u, 0x30BD1627u, 0x31950F94u, 0x32ED2541u, 0x33C53CF2u,
    0x341D70EBu, 0x35356958u, 0x364D438Du, 0x37655A3Eu, 0x2B7C408Fu, 0x2A54593Cu,
    0x292C73E9u, 0x28046A5Au, 0x2FDC2643u, 0x2EF43FF0u, 0x2D8C1525u, 0x2CA40C96u,
    0x223C8D17u, 0x231494A4u, 0x206CBE71u, 0x2144A7C2u, 0x269CEBDBu, 0x27B4F268u,
    0x24CCD8BDu, 0x25E4C10Eu, 0x1CFEEDDFu, 0x1DD6F46Cu, 0x1EAEDEB9u, 0x1F86C70Au,
    0x185E8B13u, 0x197692A0u, 0x1A0EB875u, 0x1B26A1C6u, 0x15BE2047u, 0x149639F4u,
    0x17EE1321u, 0x16C60A92u, 0x111E468Bu, 0x10365F38u, 0x134E75EDu, 0x12666C5Eu,
    0x0E7F76EFu, 0x0F576F5Cu, 0x0C2F4589u, 0x0D075C3Au, 0x0ADF1023u, 0x0BF70990u,
    0x088F2345u, 0x09A73AF6u, 0x073FBB77u, 0x0617A2C4u, 0x056F8811u, 0x044791A2u,
    0x039FDDBBu, 0x02B7C408u, 0x01CFEEDDu, 0x00E7F76Eu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorMixerShared: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class CursorMixerShared {
public:
    explicit CursorMixerShared(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5349100106079988355ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// ReplicaActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaActor {
    uint8_t flags{};
    uint64_t armor{};
    uint64_t health{};
    uint16_t anim{};
    uint64_t team{};
};
class GlyphBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaActor(const ReplicaActor* base, const ReplicaActor* cur, size_t count, GlyphBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

class HandleWriterSparse {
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
class IslandReaderEx {
public:
    IslandReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    float yaw{};
    uint8_t team{};
    float velX{};
    float posX{};
    float velY{};
    uint64_t score{};
    float velZ{};
    uint32_t entityId{};
    float pitch{};
};
inline void write(HandleWriterSparse& w, const SpanState& s) {
    w.writeVarint(0xFFBF);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
}
inline bool read(IslandReaderEx& r, SpanState& s) {
    if (r.readVarint() != 0xFFBFu) return false;
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// ShardActorShared: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ShardActorShared {
    uint32_t tick{};
    uint32_t mask{};
    uint64_t entityId{};
    uint64_t seq{};
    uint32_t team{};
};
class ShardBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardActorShared(const ShardActorShared* base, const ShardActorShared* cur, size_t count, ShardBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 16);
    }
    w.flush();
    return changed;
}

class AnchorWriter {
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
class SocketReaderDense {
public:
    SocketReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardRecordMt {
    uint8_t ammo{};
    float posY{};
    uint8_t mask{};
    uint8_t ping{};
    uint32_t tick{};
};
inline void write(AnchorWriter& w, const ShardRecordMt& s) {
    w.writeVarint(0xC5EA);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
}
inline bool read(SocketReaderDense& r, ShardRecordMt& s) {
    if (r.readVarint() != 0xC5EAu) return false;
    s.ammo = static_cast<uint8_t>(r.readBits(8));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
