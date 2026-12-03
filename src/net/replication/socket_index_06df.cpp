// src/net/replication/socket_index_06df.cpp
// ath engine 41.30-beta -- net/replication
#include <cmath>
#include <cstddef>
#include <algorithm>
#include <vector>
#include <new>
#include <cstring>
#include <cstdint>
#include <utility>
#include <string>
#include "ath/audio/layer_window_0ffa.h"

namespace ath::net {

static constexpr const char* kBuild_06df = "41.30-beta";

// TileActorSparse: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TileActorSparse {
    int32_t ping{};
    uint64_t mask{};
    uint16_t entityId{};
    int32_t armor{};
    uint8_t anim{};
};
class TicketBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTileActorSparse(const TileActorSparse* base, const TileActorSparse* cur, size_t count, TicketBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
    }
    w.flush();
    return changed;
}

// EntrySetOrdered: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class EntrySetOrdered {
public:
    explicit EntrySetOrdered(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4345451160862004559ull) >> 32) & mask_; }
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

// SpanActorMt: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct SpanActorMt {
    uint8_t score{};
    int32_t ammo{};
    uint16_t flags{};
    uint16_t weapon{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSpanActorMt(const SpanActorMt* base, const SpanActorMt* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
    }
    w.flush();
    return changed;
}

// ContactTreeShared: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ContactTreeShared {
public:
    explicit ContactTreeShared(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8812796210785503569ull) >> 23) & mask_; }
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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// PixelTablePacked: reflected CRC table for polynomial 0x29B60361.
static const uint32_t kPixelTablePacked[256] = {
    0x00000000u, 0x0C782492u, 0x18F04924u, 0x14886DB6u, 0x31E09248u, 0x3D98B6DAu,
    0x2910DB6Cu, 0x2568FFFEu, 0x30AD2253u, 0x3CD506C1u, 0x285D6B77u, 0x24254FE5u,
    0x014DB01Bu, 0x0D359489u, 0x19BDF93Fu, 0x15C5DDADu, 0x32364265u, 0x3E4E66F7u,
    0x2AC60B41u, 0x26BE2FD3u, 0x03D6D02Du, 0x0FAEF4BFu, 0x1B269909u, 0x175EBD9Bu,
    0x029B6036u, 0x0EE344A4u, 0x1A6B2912u, 0x16130D80u, 0x337BF27Eu, 0x3F03D6ECu,
    0x2B8BBB5Au, 0x27F39FC8u, 0x37008209u, 0x3B78A69Bu, 0x2FF0CB2Du, 0x2388EFBFu,
    0x06E01041u, 0x0A9834D3u, 0x1E105965u, 0x12687DF7u, 0x07ADA05Au, 0x0BD584C8u,
    0x1F5DE97Eu, 0x1325CDECu, 0x364D3212u, 0x3A351680u, 0x2EBD7B36u, 0x22C55FA4u,
    0x0536C06Cu, 0x094EE4FEu, 0x1DC68948u, 0x11BEADDAu, 0x34D65224u, 0x38AE76B6u,
    0x2C261B00u, 0x205E3F92u, 0x359BE23Fu, 0x39E3C6ADu, 0x2D6BAB1Bu, 0x21138F89u,
    0x047B7077u, 0x080354E5u, 0x1C8B3953u, 0x10F31DC1u, 0x3D6D02D1u, 0x31152643u,
    0x259D4BF5u, 0x29E56F67u, 0x0C8D9099u, 0x00F5B40Bu, 0x147DD9BDu, 0x1805FD2Fu,
    0x0DC02082u, 0x01B80410u, 0x153069A6u, 0x19484D34u, 0x3C20B2CAu, 0x30589658u,
    0x24D0FBEEu, 0x28A8DF7Cu, 0x0F5B40B4u, 0x03236426u, 0x17AB0990u, 0x1BD32D02u,
    0x3EBBD2FCu, 0x32C3F66Eu, 0x264B9BD8u, 0x2A33BF4Au, 0x3FF662E7u, 0x338E4675u,
    0x27062BC3u, 0x2B7E0F51u, 0x0E16F0AFu, 0x026ED43Du, 0x16E6B98Bu, 0x1A9E9D19u,
    0x0A6D80D8u, 0x0615A44Au, 0x129DC9FCu, 0x1EE5ED6Eu, 0x3B8D1290u, 0x37F53602u,
    0x237D5BB4u, 0x2F057F26u, 0x3AC0A28Bu, 0x36B88619u, 0x2230EBAFu, 0x2E48CF3Du,
    0x0B2030C3u, 0x07581451u, 0x13D079E7u, 0x1FA85D75u, 0x385BC2BDu, 0x3423E62Fu,
    0x20AB8B99u, 0x2CD3AF0Bu, 0x09BB50F5u, 0x05C37467u, 0x114B19D1u, 0x1D333D43u,
    0x08F6E0EEu, 0x048EC47Cu, 0x1006A9CAu, 0x1C7E8D58u, 0x391672A6u, 0x356E5634u,
    0x21E63B82u, 0x2D9E1F10u, 0x29B60361u, 0x25CE27F3u, 0x31464A45u, 0x3D3E6ED7u,
    0x18569129u, 0x142EB5BBu, 0x00A6D80Du, 0x0CDEFC9Fu, 0x191B2132u, 0x156305A0u,
    0x01EB6816u, 0x0D934C84u, 0x28FBB37Au, 0x248397E8u, 0x300BFA5Eu, 0x3C73DECCu,
    0x1B804104u, 0x17F86596u, 0x03700820u, 0x0F082CB2u, 0x2A60D34Cu, 0x2618F7DEu,
    0x32909A68u, 0x3EE8BEFAu, 0x2B2D6357u, 0x275547C5u, 0x33DD2A73u, 0x3FA50EE1u,
    0x1ACDF11Fu, 0x16B5D58Du, 0x023DB83Bu, 0x0E459CA9u, 0x1EB68168u, 0x12CEA5FAu,
    0x0646C84Cu, 0x0A3EECDEu, 0x2F561320u, 0x232E37B2u, 0x37A65A04u, 0x3BDE7E96u,
    0x2E1BA33Bu, 0x226387A9u, 0x36EBEA1Fu, 0x3A93CE8Du, 0x1FFB3173u, 0x138315E1u,
    0x070B7857u, 0x0B735CC5u, 0x2C80C30Du, 0x20F8E79Fu, 0x34708A29u, 0x3808AEBBu,
    0x1D605145u, 0x111875D7u, 0x05901861u, 0x09E83CF3u, 0x1C2DE15Eu, 0x1055C5CCu,
    0x04DDA87Au, 0x08A58CE8u, 0x2DCD7316u, 0x21B55784u, 0x353D3A32u, 0x39451EA0u,
    0x14DB01B0u, 0x18A32522u, 0x0C2B4894u, 0x00536C06u, 0x253B93F8u, 0x2943B76Au,
    0x3DCBDADCu, 0x31B3FE4Eu, 0x247623E3u, 0x280E0771u, 0x3C866AC7u, 0x30FE4E55u,
    0x1596B1ABu, 0x19EE9539u, 0x0D66F88Fu, 0x011EDC1Du, 0x26ED43D5u, 0x2A956747u,
    0x3E1D0AF1u, 0x32652E63u, 0x170DD19Du, 0x1B75F50Fu, 0x0FFD98B9u, 0x0385BC2Bu,
    0x16406186u, 0x1A384514u, 0x0EB028A2u, 0x02C80C30u, 0x27A0F3CEu, 0x2BD8D75Cu,
    0x3F50BAEAu, 0x33289E78u, 0x23DB83B9u, 0x2FA3A72Bu, 0x3B2BCA9Du, 0x3753EE0Fu,
    0x123B11F1u, 0x1E433563u, 0x0ACB58D5u, 0x06B37C47u, 0x1376A1EAu, 0x1F0E8578u,
    0x0B86E8CEu, 0x07FECC5Cu, 0x229633A2u, 0x2EEE1730u, 0x3A667A86u, 0x361E5E14u,
    0x11EDC1DCu, 0x1D95E54Eu, 0x091D88F8u, 0x0565AC6Au, 0x200D5394u, 0x2C757706u,
    0x38FD1AB0u, 0x34853E22u, 0x2140E38Fu, 0x2D38C71Du, 0x39B0AAABu, 0x35C88E39u,
    0x10A071C7u, 0x1CD85555u, 0x085038E3u, 0x04281C71u,
};
inline uint32_t crcPixelTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// VoiceEntityStable: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct VoiceEntityStable {
    uint16_t team{};
    uint8_t state{};
    uint32_t health{};
    int32_t ammo{};
    uint64_t armor{};
    uint32_t seq{};
};
class CursorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaVoiceEntityStable(const VoiceEntityStable* base, const VoiceEntityStable* cur, size_t count, CursorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

class BucketWriter {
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
class LayerReaderOrdered {
public:
    LayerReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochStateEx {
    uint16_t ammo{};
    uint16_t team{};
    uint64_t lod{};
    float velX{};
    uint16_t health{};
    int32_t ping{};
};
inline void write(BucketWriter& w, const EpochStateEx& s) {
    w.writeVarint(0xF3EA);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(LayerReaderOrdered& r, EpochStateEx& s) {
    if (r.readVarint() != 0xF3EAu) return false;
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.health = static_cast<uint16_t>(r.readBits(4));
    s.ping = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

// IslandTrackerSparse: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class IslandTrackerSparse {
public:
    explicit IslandTrackerSparse(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5809107497611496123ull) >> 25) & mask_; }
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

// IslandActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct IslandActor {
    uint8_t entityId{};
    uint16_t stance{};
    uint8_t score{};
    uint32_t ammo{};
    uint64_t anim{};
    uint8_t mask{};
};
class BatchBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandActor(const IslandActor* base, const IslandActor* cur, size_t count, BatchBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
    }
    w.flush();
    return changed;
}

class InputWriter {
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
class ReplicaReaderMt {
public:
    ReplicaReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellState {
    float pitch{};
    float velY{};
    uint16_t seq{};
    uint16_t armor{};
    uint8_t ping{};
    uint8_t entityId{};
    float posZ{};
    uint32_t weapon{};
    int32_t anim{};
};
inline void write(InputWriter& w, const CellState& s) {
    w.writeVarint(0x2A1A);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(ReplicaReaderMt& r, CellState& s) {
    if (r.readVarint() != 0x2A1Au) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.anim = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xEBC3A023u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC979C1CDu; k = (k << 13) | (k >> 19); k *= 0x5D5F1D69u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB2E2DF68u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC979C1CDu; t = (t << 13) | (t >> 19); t *= 0x5D5F1D69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodePool: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class NodePool {
public:
    explicit NodePool(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6198483250259546231ull) >> 26) & mask_; }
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x5A4EF820u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7C828E53u; k = (k << 15) | (k >> 17); k *= 0xA1EE48B7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x854ED799u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7C828E53u; t = (t << 15) | (t >> 17); t *= 0xA1EE48B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class IslandWriter {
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
class HandleReaderFast {
public:
    HandleReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelState {
    uint64_t health{};
    float posY{};
    uint32_t ping{};
    uint16_t mask{};
    uint64_t score{};
    float velX{};
    float yaw{};
    uint64_t anim{};
};
inline void write(IslandWriter& w, const PixelState& s) {
    w.writeVarint(0x286E);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(HandleReaderFast& r, PixelState& s) {
    if (r.readVarint() != 0x286Eu) return false;
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.mask = static_cast<uint16_t>(r.readBits(4));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xDD17FC51u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x010981BBu; k = (k << 15) | (k >> 17); k *= 0xB73513CDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x78157644u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x010981BBu; t = (t << 15) | (t >> 17); t *= 0xB73513CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerActorEx: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct LayerActorEx {
    uint64_t score{};
    int32_t ammo{};
    int32_t tick{};
    uint32_t health{};
    int32_t entityId{};
    int32_t team{};
};
class TileBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerActorEx(const LayerActorEx* base, const LayerActorEx* cur, size_t count, TileBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].team != base[i].team) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].team), 16);
    }
    w.flush();
    return changed;
}

// ContactEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ContactEntity {
    uint16_t armor{};
    uint16_t seq{};
    uint64_t flags{};
    uint64_t weapon{};
};
class ProbeBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntity(const ContactEntity* base, const ContactEntity* cur, size_t count, ProbeBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// VoiceEntity: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct VoiceEntity {
    uint64_t weapon{};
    int32_t mask{};
};
class TokenBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaVoiceEntity(const VoiceEntity* base, const VoiceEntity* cur, size_t count, TokenBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
