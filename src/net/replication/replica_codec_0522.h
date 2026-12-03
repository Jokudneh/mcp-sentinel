// src/net/replication/replica_codec_0522.h
// ath engine 41.30-beta -- net/replication
#pragma once
#include <cmath>
#include <thread>
#include <cstdint>
#include <memory>
#include <condition_variable>
#include <algorithm>
#include <cstring>
#include <cstddef>
#include <vector>
#include <string>
#include "ath/core/entry_planner_043e.h"

namespace ath::net {

static constexpr const char* kBuild_0522 = "41.30-beta";

// NodeIndexFast: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class NodeIndexFast {
public:
    explicit NodeIndexFast(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6894265261580013589ull) >> 30) & mask_; }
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

// CellMapLocal: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CellMapLocal {
public:
    explicit CellMapLocal(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8783430525198267359ull) >> 37) & mask_; }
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

// ChunkActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ChunkActor {
    uint32_t anim{};
    int32_t entityId{};
    uint64_t tick{};
    int32_t ammo{};
};
class BucketBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActor(const ChunkActor* base, const ChunkActor* cur, size_t count, BucketBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
    }
    w.flush();
    return changed;
}

// TokenSinkLocal: ring of formatted log records; oldest overwritten when full.
class TokenSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerTable: reflected CRC table for polynomial 0x0BF7A857.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x0146C4FBu, 0x028D89F6u, 0x03CB4D0Du, 0x051B13ECu, 0x045DD717u,
    0x07969A1Au, 0x06D05EE1u, 0x0A3627D8u, 0x0B70E323u, 0x08BBAE2Eu, 0x09FD6AD5u,
    0x0F2D3434u, 0x0E6BF0CFu, 0x0DA0BDC2u, 0x0CE67939u, 0x03831F1Fu, 0x02C5DBE4u,
    0x010E96E9u, 0x00485212u, 0x06980CF3u, 0x07DEC808u, 0x04158505u, 0x055341FEu,
    0x09B538C7u, 0x08F3FC3Cu, 0x0B38B131u, 0x0A7E75CAu, 0x0CAE2B2Bu, 0x0DE8EFD0u,
    0x0E23A2DDu, 0x0F656626u, 0x07063E3Eu, 0x0640FAC5u, 0x058BB7C8u, 0x04CD7333u,
    0x021D2DD2u, 0x035BE929u, 0x0090A424u, 0x01D660DFu, 0x0D3019E6u, 0x0C76DD1Du,
    0x0FBD9010u, 0x0EFB54EBu, 0x082B0A0Au, 0x096DCEF1u, 0x0AA683FCu, 0x0BE04707u,
    0x04852121u, 0x05C3E5DAu, 0x0608A8D7u, 0x074E6C2Cu, 0x019E32CDu, 0x00D8F636u,
    0x0313BB3Bu, 0x02557FC0u, 0x0EB306F9u, 0x0FF5C202u, 0x0C3E8F0Fu, 0x0D784BF4u,
    0x0BA81515u, 0x0AEED1EEu, 0x09259CE3u, 0x08635818u, 0x0E0C7C7Cu, 0x0F4AB887u,
    0x0C81F58Au, 0x0DC73171u, 0x0B176F90u, 0x0A51AB6Bu, 0x099AE666u, 0x08DC229Du,
    0x043A5BA4u, 0x057C9F5Fu, 0x06B7D252u, 0x07F116A9u, 0x01214848u, 0x00678CB3u,
    0x03ACC1BEu, 0x02EA0545u, 0x0D8F6363u, 0x0CC9A798u, 0x0F02EA95u, 0x0E442E6Eu,
    0x0894708Fu, 0x09D2B474u, 0x0A19F979u, 0x0B5F3D82u, 0x07B944BBu, 0x06FF8040u,
    0x0534CD4Du, 0x047209B6u, 0x02A25757u, 0x03E493ACu, 0x002FDEA1u, 0x01691A5Au,
    0x090A4242u, 0x084C86B9u, 0x0B87CBB4u, 0x0AC10F4Fu, 0x0C1151AEu, 0x0D579555u,
    0x0E9CD858u, 0x0FDA1CA3u, 0x033C659Au, 0x027AA161u, 0x01B1EC6Cu, 0x00F72897u,
    0x06277676u, 0x0761B28Du, 0x04AAFF80u, 0x05EC3B7Bu, 0x0A895D5Du, 0x0BCF99A6u,
    0x0804D4ABu, 0x09421050u, 0x0F924EB1u, 0x0ED48A4Au, 0x0D1FC747u, 0x0C5903BCu,
    0x00BF7A85u, 0x01F9BE7Eu, 0x0232F373u, 0x03743788u, 0x05A46969u, 0x04E2AD92u,
    0x0729E09Fu, 0x066F2464u, 0x0BF7A857u, 0x0AB16CACu, 0x097A21A1u, 0x083CE55Au,
    0x0EECBBBBu, 0x0FAA7F40u, 0x0C61324Du, 0x0D27F6B6u, 0x01C18F8Fu, 0x00874B74u,
    0x034C0679u, 0x020AC282u, 0x04DA9C63u, 0x059C5898u, 0x06571595u, 0x0711D16Eu,
    0x0874B748u, 0x093273B3u, 0x0AF93EBEu, 0x0BBFFA45u, 0x0D6FA4A4u, 0x0C29605Fu,
    0x0FE22D52u, 0x0EA4E9A9u, 0x02429090u, 0x0304546Bu, 0x00CF1966u, 0x0189DD9Du,
    0x0759837Cu, 0x061F4787u, 0x05D40A8Au, 0x0492CE71u, 0x0CF19669u, 0x0DB75292u,
    0x0E7C1F9Fu, 0x0F3ADB64u, 0x09EA8585u, 0x08AC417Eu, 0x0B670C73u, 0x0A21C888u,
    0x06C7B1B1u, 0x0781754Au, 0x044A3847u, 0x050CFCBCu, 0x03DCA25Du, 0x029A66A6u,
    0x01512BABu, 0x0017EF50u, 0x0F728976u, 0x0E344D8Du, 0x0DFF0080u, 0x0CB9C47Bu,
    0x0A699A9Au, 0x0B2F5E61u, 0x08E4136Cu, 0x09A2D797u, 0x0544AEAEu, 0x04026A55u,
    0x07C92758u, 0x068FE3A3u, 0x005FBD42u, 0x011979B9u, 0x02D234B4u, 0x0394F04Fu,
    0x05FBD42Bu, 0x04BD10D0u, 0x07765DDDu, 0x06309926u, 0x00E0C7C7u, 0x01A6033Cu,
    0x026D4E31u, 0x032B8ACAu, 0x0FCDF3F3u, 0x0E8B3708u, 0x0D407A05u, 0x0C06BEFEu,
    0x0AD6E01Fu, 0x0B9024E4u, 0x085B69E9u, 0x091DAD12u, 0x0678CB34u, 0x073E0FCFu,
    0x04F542C2u, 0x05B38639u, 0x0363D8D8u, 0x02251C23u, 0x01EE512Eu, 0x00A895D5u,
    0x0C4EECECu, 0x0D082817u, 0x0EC3651Au, 0x0F85A1E1u, 0x0955FF00u, 0x08133BFBu,
    0x0BD876F6u, 0x0A9EB20Du, 0x02FDEA15u, 0x03BB2EEEu, 0x007063E3u, 0x0136A718u,
    0x07E6F9F9u, 0x06A03D02u, 0x056B700Fu, 0x042DB4F4u, 0x08CBCDCDu, 0x098D0936u,
    0x0A46443Bu, 0x0B0080C0u, 0x0DD0DE21u, 0x0C961ADAu, 0x0F5D57D7u, 0x0E1B932Cu,
    0x017EF50Au, 0x003831F1u, 0x03F37CFCu, 0x02B5B807u, 0x0465E6E6u, 0x0523221Du,
    0x06E86F10u, 0x07AEABEBu, 0x0B48D2D2u, 0x0A0E1629u, 0x09C55B24u, 0x08839FDFu,
    0x0E53C13Eu, 0x0F1505C5u, 0x0CDE48C8u, 0x0D988C33u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class HandleWriterLocal {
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
struct ChannelMsg {
    uint64_t state{};
    int32_t flags{};
    float posX{};
    float pitch{};
    uint16_t seq{};
    float velZ{};
    int32_t health{};
    float posY{};
    uint8_t lod{};
};
inline void write(HandleWriterLocal& w, const ChannelMsg& s) {
    w.writeVarint(0xF09A);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(InputReaderLite& r, ChannelMsg& s) {
    if (r.readVarint() != 0xF09Au) return false;
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<int32_t>(r.readBits(16));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

class FenceWriterDense {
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
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochMsg {
    uint16_t weapon{};
    int32_t mask{};
    float velX{};
    float velY{};
    uint16_t health{};
};
inline void write(FenceWriterDense& w, const EpochMsg& s) {
    w.writeVarint(0xB924);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(CursorReader& r, EpochMsg& s) {
    if (r.readVarint() != 0xB924u) return false;
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

class ChannelWriter {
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
class HandleReader {
public:
    HandleReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellStateLinear {
    uint16_t anim{};
    uint64_t weapon{};
    uint32_t seq{};
    float posX{};
    float velZ{};
};
inline void write(ChannelWriter& w, const CellStateLinear& s) {
    w.writeVarint(0xE52A);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
}
inline bool read(HandleReader& r, CellStateLinear& s) {
    if (r.readVarint() != 0xE52Au) return false;
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.seq = static_cast<uint32_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelTable: reflected CRC table for polynomial 0xA4E2A9AD.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0xA21FF315u, 0x0DFAB571u, 0xAFE54664u, 0x1BF56AE2u, 0xB9EA99F7u,
    0x160FDF93u, 0xB4102C86u, 0x37EAD5C4u, 0x95F526D1u, 0x3A1060B5u, 0x980F93A0u,
    0x2C1FBF26u, 0x8E004C33u, 0x21E50A57u, 0x83FAF942u, 0x6FD5AB88u, 0xCDCA589Du,
    0x622F1EF9u, 0xC030EDECu, 0x7420C16Au, 0xD63F327Fu, 0x79DA741Bu, 0xDBC5870Eu,
    0x583F7E4Cu, 0xFA208D59u, 0x55C5CB3Du, 0xF7DA3828u, 0x43CA14AEu, 0xE1D5E7BBu,
    0x4E30A1DFu, 0xEC2F52CAu, 0xDFAB5710u, 0x7DB4A405u, 0xD251E261u, 0x704E1174u,
    0xC45E3DF2u, 0x6641CEE7u, 0xC9A48883u, 0x6BBB7B96u, 0xE84182D4u, 0x4A5E71C1u,
    0xE5BB37A5u, 0x47A4C4B0u, 0xF3B4E836u, 0x51AB1B23u, 0xFE4E5D47u, 0x5C51AE52u,
    0xB07EFC98u, 0x12610F8Du, 0xBD8449E9u, 0x1F9BBAFCu, 0xAB8B967Au, 0x0994656Fu,
    0xA671230Bu, 0x046ED01Eu, 0x8794295Cu, 0x258BDA49u, 0x8A6E9C2Du, 0x28716F38u,
    0x9C6143BEu, 0x3E7EB0ABu, 0x919BF6CFu, 0x338405DAu, 0xF693FD7Bu, 0x548C0E6Eu,
    0xFB69480Au, 0x5976BB1Fu, 0xED669799u, 0x4F79648Cu, 0xE09C22E8u, 0x4283D1FDu,
    0xC17928BFu, 0x6366DBAAu, 0xCC839DCEu, 0x6E9C6EDBu, 0xDA8C425Du, 0x7893B148u,
    0xD776F72Cu, 0x75690439u, 0x994656F3u, 0x3B59A5E6u, 0x94BCE382u, 0x36A31097u,
    0x82B33C11u, 0x20ACCF04u, 0x8F498960u, 0x2D567A75u, 0xAEAC8337u, 0x0CB37022u,
    0xA3563646u, 0x0149C553u, 0xB559E9D5u, 0x17461AC0u, 0xB8A35CA4u, 0x1ABCAFB1u,
    0x2938AA6Bu, 0x8B27597Eu, 0x24C21F1Au, 0x86DDEC0Fu, 0x32CDC089u, 0x90D2339Cu,
    0x3F3775F8u, 0x9D2886EDu, 0x1ED27FAFu, 0xBCCD8CBAu, 0x1328CADEu, 0xB13739CBu,
    0x0527154Du, 0xA738E658u, 0x08DDA03Cu, 0xAAC25329u, 0x46ED01E3u, 0xE4F2F2F6u,
    0x4B17B492u, 0xE9084787u, 0x5D186B01u, 0xFF079814u, 0x50E2DE70u, 0xF2FD2D65u,
    0x7107D427u, 0xD3182732u, 0x7CFD6156u, 0xDEE29243u, 0x6AF2BEC5u, 0xC8ED4DD0u,
    0x67080BB4u, 0xC517F8A1u, 0xA4E2A9ADu, 0x06FD5AB8u, 0xA9181CDCu, 0x0B07EFC9u,
    0xBF17C34Fu, 0x1D08305Au, 0xB2ED763Eu, 0x10F2852Bu, 0x93087C69u, 0x31178F7Cu,
    0x9EF2C918u, 0x3CED3A0Du, 0x88FD168Bu, 0x2AE2E59Eu, 0x8507A3FAu, 0x271850EFu,
    0xCB370225u, 0x6928F130u, 0xC6CDB754u, 0x64D24441u, 0xD0C268C7u, 0x72DD9BD2u,
    0xDD38DDB6u, 0x7F272EA3u, 0xFCDDD7E1u, 0x5EC224F4u, 0xF1276290u, 0x53389185u,
    0xE728BD03u, 0x45374E16u, 0xEAD20872u, 0x48CDFB67u, 0x7B49FEBDu, 0xD9560DA8u,
    0x76B34BCCu, 0xD4ACB8D9u, 0x60BC945Fu, 0xC2A3674Au, 0x6D46212Eu, 0xCF59D23Bu,
    0x4CA32B79u, 0xEEBCD86Cu, 0x41599E08u, 0xE3466D1Du, 0x5756419Bu, 0xF549B28Eu,
    0x5AACF4EAu, 0xF8B307FFu, 0x149C5535u, 0xB683A620u, 0x1966E044u, 0xBB791351u,
    0x0F693FD7u, 0xAD76CCC2u, 0x02938AA6u, 0xA08C79B3u, 0x237680F1u, 0x816973E4u,
    0x2E8C3580u, 0x8C93C695u, 0x3883EA13u, 0x9A9C1906u, 0x35795F62u, 0x9766AC77u,
    0x527154D6u, 0xF06EA7C3u, 0x5F8BE1A7u, 0xFD9412B2u, 0x49843E34u, 0xEB9BCD21u,
    0x447E8B45u, 0xE6617850u, 0x659B8112u, 0xC7847207u, 0x68613463u, 0xCA7EC776u,
    0x7E6EEBF0u, 0xDC7118E5u, 0x73945E81u, 0xD18BAD94u, 0x3DA4FF5Eu, 0x9FBB0C4Bu,
    0x305E4A2Fu, 0x9241B93Au, 0x265195BCu, 0x844E66A9u, 0x2BAB20CDu, 0x89B4D3D8u,
    0x0A4E2A9Au, 0xA851D98Fu, 0x07B49FEBu, 0xA5AB6CFEu, 0x11BB4078u, 0xB3A4B36Du,
    0x1C41F509u, 0xBE5E061Cu, 0x8DDA03C6u, 0x2FC5F0D3u, 0x8020B6B7u, 0x223F45A2u,
    0x962F6924u, 0x34309A31u, 0x9BD5DC55u, 0x39CA2F40u, 0xBA30D602u, 0x182F2517u,
    0xB7CA6373u, 0x15D59066u, 0xA1C5BCE0u, 0x03DA4FF5u, 0xAC3F0991u, 0x0E20FA84u,
    0xE20FA84Eu, 0x40105B5Bu, 0xEFF51D3Fu, 0x4DEAEE2Au, 0xF9FAC2ACu, 0x5BE531B9u,
    0xF40077DDu, 0x561F84C8u, 0xD5E57D8Au, 0x77FA8E9Fu, 0xD81FC8FBu, 0x7A003BEEu,
    0xCE101768u, 0x6C0FE47Du, 0xC3EAA219u, 0x61F5510Cu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceTable: reflected CRC table for polynomial 0x7A3E829B.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x1830CF80u, 0x30619F00u, 0x28515080u, 0x60C33E00u, 0x78F3F180u,
    0x50A2A100u, 0x48926E80u, 0x35FB7937u, 0x2DCBB6B7u, 0x059AE637u, 0x1DAA29B7u,
    0x55384737u, 0x4D0888B7u, 0x6559D837u, 0x7D6917B7u, 0x6BF6F26Eu, 0x73C63DEEu,
    0x5B976D6Eu, 0x43A7A2EEu, 0x0B35CC6Eu, 0x130503EEu, 0x3B54536Eu, 0x23649CEEu,
    0x5E0D8B59u, 0x463D44D9u, 0x6E6C1459u, 0x765CDBD9u, 0x3ECEB559u, 0x26FE7AD9u,
    0x0EAF2A59u, 0x169FE5D9u, 0x2390E1EBu, 0x3BA02E6Bu, 0x13F17EEBu, 0x0BC1B16Bu,
    0x4353DFEBu, 0x5B63106Bu, 0x733240EBu, 0x6B028F6Bu, 0x166B98DCu, 0x0E5B575Cu,
    0x260A07DCu, 0x3E3AC85Cu, 0x76A8A6DCu, 0x6E98695Cu, 0x46C939DCu, 0x5EF9F65Cu,
    0x48661385u, 0x5056DC05u, 0x78078C85u, 0x60374305u, 0x28A52D85u, 0x3095E205u,
    0x18C4B285u, 0x00F47D05u, 0x7D9D6AB2u, 0x65ADA532u, 0x4DFCF5B2u, 0x55CC3A32u,
    0x1D5E54B2u, 0x056E9B32u, 0x2D3FCBB2u, 0x350F0432u, 0x4721C3D6u, 0x5F110C56u,
    0x77405CD6u, 0x6F709356u, 0x27E2FDD6u, 0x3FD23256u, 0x178362D6u, 0x0FB3AD56u,
    0x72DABAE1u, 0x6AEA7561u, 0x42BB25E1u, 0x5A8BEA61u, 0x121984E1u, 0x0A294B61u,
    0x22781BE1u, 0x3A48D461u, 0x2CD731B8u, 0x34E7FE38u, 0x1CB6AEB8u, 0x04866138u,
    0x4C140FB8u, 0x5424C038u, 0x7C7590B8u, 0x64455F38u, 0x192C488Fu, 0x011C870Fu,
    0x294DD78Fu, 0x317D180Fu, 0x79EF768Fu, 0x61DFB90Fu, 0x498EE98Fu, 0x51BE260Fu,
    0x64B1223Du, 0x7C81EDBDu, 0x54D0BD3Du, 0x4CE072BDu, 0x04721C3Du, 0x1C42D3BDu,
    0x3413833Du, 0x2C234CBDu, 0x514A5B0Au, 0x497A948Au, 0x612BC40Au, 0x791B0B8Au,
    0x3189650Au, 0x29B9AA8Au, 0x01E8FA0Au, 0x19D8358Au, 0x0F47D053u, 0x17771FD3u,
    0x3F264F53u, 0x271680D3u, 0x6F84EE53u, 0x77B421D3u, 0x5FE57153u, 0x47D5BED3u,
    0x3ABCA964u, 0x228C66E4u, 0x0ADD3664u, 0x12EDF9E4u, 0x5A7F9764u, 0x424F58E4u,
    0x6A1E0864u, 0x722EC7E4u, 0x7A3E829Bu, 0x620E4D1Bu, 0x4A5F1D9Bu, 0x526FD21Bu,
    0x1AFDBC9Bu, 0x02CD731Bu, 0x2A9C239Bu, 0x32ACEC1Bu, 0x4FC5FBACu, 0x57F5342Cu,
    0x7FA464ACu, 0x6794AB2Cu, 0x2F06C5ACu, 0x37360A2Cu, 0x1F675AACu, 0x0757952Cu,
    0x11C870F5u, 0x09F8BF75u, 0x21A9EFF5u, 0x39992075u, 0x710B4EF5u, 0x693B8175u,
    0x416AD1F5u, 0x595A1E75u, 0x243309C2u, 0x3C03C642u, 0x145296C2u, 0x0C625942u,
    0x44F037C2u, 0x5CC0F842u, 0x7491A8C2u, 0x6CA16742u, 0x59AE6370u, 0x419EACF0u,
    0x69CFFC70u, 0x71FF33F0u, 0x396D5D70u, 0x215D92F0u, 0x090CC270u, 0x113C0DF0u,
    0x6C551A47u, 0x7465D5C7u, 0x5C348547u, 0x44044AC7u, 0x0C962447u, 0x14A6EBC7u,
    0x3CF7BB47u, 0x24C774C7u, 0x3258911Eu, 0x2A685E9Eu, 0x02390E1Eu, 0x1A09C19Eu,
    0x529BAF1Eu, 0x4AAB609Eu, 0x62FA301Eu, 0x7ACAFF9Eu, 0x07A3E829u, 0x1F9327A9u,
    0x37C27729u, 0x2FF2B8A9u, 0x6760D629u, 0x7F5019A9u, 0x57014929u, 0x4F3186A9u,
    0x3D1F414Du, 0x252F8ECDu, 0x0D7EDE4Du, 0x154E11CDu, 0x5DDC7F4Du, 0x45ECB0CDu,
    0x6DBDE04Du, 0x758D2FCDu, 0x08E4387Au, 0x10D4F7FAu, 0x3885A77Au, 0x20B568FAu,
    0x6827067Au, 0x7017C9FAu, 0x5846997Au, 0x407656FAu, 0x56E9B323u, 0x4ED97CA3u,
    0x66882C23u, 0x7EB8E3A3u, 0x362A8D23u, 0x2E1A42A3u, 0x064B1223u, 0x1E7BDDA3u,
    0x6312CA14u, 0x7B220594u, 0x53735514u, 0x4B439A94u, 0x03D1F414u, 0x1BE13B94u,
    0x33B06B14u, 0x2B80A494u, 0x1E8FA0A6u, 0x06BF6F26u, 0x2EEE3FA6u, 0x36DEF026u,
    0x7E4C9EA6u, 0x667C5126u, 0x4E2D01A6u, 0x561DCE26u, 0x2B74D991u, 0x33441611u,
    0x1B154691u, 0x03258911u, 0x4BB7E791u, 0x53872811u, 0x7BD67891u, 0x63E6B711u,
    0x757952C8u, 0x6D499D48u, 0x4518CDC8u, 0x5D280248u, 0x15BA6CC8u, 0x0D8AA348u,
    0x25DBF3C8u, 0x3DEB3C48u, 0x40822BFFu, 0x58B2E47Fu, 0x70E3B4FFu, 0x68D37B7Fu,
    0x204115FFu, 0x3871DA7Fu, 0x10208AFFu, 0x0810457Fu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorStoreDense: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CursorStoreDense {
public:
    explicit CursorStoreDense(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1714729568789822857ull) >> 33) & mask_; }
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
class ChannelReaderPacked {
public:
    ChannelReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketState {
    float velZ{};
    float velY{};
    uint32_t flags{};
    uint32_t stance{};
    float yaw{};
    int32_t seq{};
    float velX{};
    uint64_t armor{};
    uint32_t score{};
};
inline void write(SpanWriter& w, const PacketState& s) {
    w.writeVarint(0x3B1A);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
}
inline bool read(ChannelReaderPacked& r, PacketState& s) {
    if (r.readVarint() != 0x3B1Au) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.flags = static_cast<uint32_t>(r.readBits(32));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
