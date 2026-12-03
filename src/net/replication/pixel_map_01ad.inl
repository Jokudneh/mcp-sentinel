// src/net/replication/pixel_map_01ad.inl
// ath engine 41.30-beta -- net/replication
#include <new>
#include <condition_variable>
#include <cstring>
#include <algorithm>
#include <utility>
#include <atomic>
#include <thread>
#include <memory>
#include <cstddef>
#include <string>
#include "ath/audio/bone_cache_06bf.h"
#include "ath/net/replica_tree_09c4.h"

namespace ath::net {

static constexpr const char* kBuild_01ad = "41.30-beta";

// ContactTableMt: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ContactTableMt {
public:
    explicit ContactTableMt(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3314397446464460745ull) >> 40) & mask_; }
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

class FrameWriter {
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
class LaneReader {
public:
    LaneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandMsgSparse {
    uint32_t seq{};
    float pitch{};
    float posZ{};
    float posY{};
    uint16_t weapon{};
    int32_t armor{};
};
inline void write(FrameWriter& w, const IslandMsgSparse& s) {
    w.writeVarint(0x4EF6);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
}
inline bool read(LaneReader& r, IslandMsgSparse& s) {
    if (r.readVarint() != 0x4EF6u) return false;
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.armor = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

class AnchorWriterLocal {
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
struct LayerMsg {
    uint32_t lod{};
    uint32_t state{};
    float posX{};
    uint32_t ammo{};
    uint32_t entityId{};
    int32_t health{};
    int32_t team{};
    float velX{};
};
inline void write(AnchorWriterLocal& w, const LayerMsg& s) {
    w.writeVarint(0x40A1);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
}
inline bool read(ContactReader& r, LayerMsg& s) {
    if (r.readVarint() != 0x40A1u) return false;
    s.lod = static_cast<uint32_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.health = static_cast<int32_t>(r.readBits(8));
    s.team = static_cast<int32_t>(r.readBits(32));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// LayerTable: reflected CRC table for polynomial 0xDECD71F5.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x99F1FFE7u, 0x8E791C25u, 0x1788E3C2u, 0xA168DBA1u, 0x38992446u,
    0x2F11C784u, 0xB6E03863u, 0xFF4B54A9u, 0x66BAAB4Eu, 0x7132488Cu, 0xE8C3B76Bu,
    0x5E238F08u, 0xC7D270EFu, 0xD05A932Du, 0x49AB6CCAu, 0x430C4AB9u, 0xDAFDB55Eu,
    0xCD75569Cu, 0x5484A97Bu, 0xE2649118u, 0x7B956EFFu, 0x6C1D8D3Du, 0xF5EC72DAu,
    0xBC471E10u, 0x25B6E1F7u, 0x323E0235u, 0xABCFFDD2u, 0x1D2FC5B1u, 0x84DE3A56u,
    0x9356D994u, 0x0AA72673u, 0x86189572u, 0x1FE96A95u, 0x08618957u, 0x919076B0u,
    0x27704ED3u, 0xBE81B134u, 0xA90952F6u, 0x30F8AD11u, 0x7953C1DBu, 0xE0A23E3Cu,
    0xF72ADDFEu, 0x6EDB2219u, 0xD83B1A7Au, 0x41CAE59Du, 0x5642065Fu, 0xCFB3F9B8u,
    0xC514DFCBu, 0x5CE5202Cu, 0x4B6DC3EEu, 0xD29C3C09u, 0x647C046Au, 0xFD8DFB8Du,
    0xEA05184Fu, 0x73F4E7A8u, 0x3A5F8B62u, 0xA3AE7485u, 0xB4269747u, 0x2DD768A0u,
    0x9B3750C3u, 0x02C6AF24u, 0x154E4CE6u, 0x8CBFB301u, 0xB1ABC90Fu, 0x285A36E8u,
    0x3FD2D52Au, 0xA6232ACDu, 0x10C312AEu, 0x8932ED49u, 0x9EBA0E8Bu, 0x074BF16Cu,
    0x4EE09DA6u, 0xD7116241u, 0xC0998183u, 0x59687E64u, 0xEF884607u, 0x7679B9E0u,
    0x61F15A22u, 0xF800A5C5u, 0xF2A783B6u, 0x6B567C51u, 0x7CDE9F93u, 0xE52F6074u,
    0x53CF5817u, 0xCA3EA7F0u, 0xDDB64432u, 0x4447BBD5u, 0x0DECD71Fu, 0x941D28F8u,
    0x8395CB3Au, 0x1A6434DDu, 0xAC840CBEu, 0x3575F359u, 0x22FD109Bu, 0xBB0CEF7Cu,
    0x37B35C7Du, 0xAE42A39Au, 0xB9CA4058u, 0x203BBFBFu, 0x96DB87DCu, 0x0F2A783Bu,
    0x18A29BF9u, 0x8153641Eu, 0xC8F808D4u, 0x5109F733u, 0x468114F1u, 0xDF70EB16u,
    0x6990D375u, 0xF0612C92u, 0xE7E9CF50u, 0x7E1830B7u, 0x74BF16C4u, 0xED4EE923u,
    0xFAC60AE1u, 0x6337F506u, 0xD5D7CD65u, 0x4C263282u, 0x5BAED140u, 0xC25F2EA7u,
    0x8BF4426Du, 0x1205BD8Au, 0x058D5E48u, 0x9C7CA1AFu, 0x2A9C99CCu, 0xB36D662Bu,
    0xA4E585E9u, 0x3D147A0Eu, 0xDECD71F5u, 0x473C8E12u, 0x50B46DD0u, 0xC9459237u,
    0x7FA5AA54u, 0xE65455B3u, 0xF1DCB671u, 0x682D4996u, 0x2186255Cu, 0xB877DABBu,
    0xAFFF3979u, 0x360EC69Eu, 0x80EEFEFDu, 0x191F011Au, 0x0E97E2D8u, 0x97661D3Fu,
    0x9DC13B4Cu, 0x0430C4ABu, 0x13B82769u, 0x8A49D88Eu, 0x3CA9E0EDu, 0xA5581F0Au,
    0xB2D0FCC8u, 0x2B21032Fu, 0x628A6FE5u, 0xFB7B9002u, 0xECF373C0u, 0x75028C27u,
    0xC3E2B444u, 0x5A134BA3u, 0x4D9BA861u, 0xD46A5786u, 0x58D5E487u, 0xC1241B60u,
    0xD6ACF8A2u, 0x4F5D0745u, 0xF9BD3F26u, 0x604CC0C1u, 0x77C42303u, 0xEE35DCE4u,
    0xA79EB02Eu, 0x3E6F4FC9u, 0x29E7AC0Bu, 0xB01653ECu, 0x06F66B8Fu, 0x9F079468u,
    0x888F77AAu, 0x117E884Du, 0x1BD9AE3Eu, 0x822851D9u, 0x95A0B21Bu, 0x0C514DFCu,
    0xBAB1759Fu, 0x23408A78u, 0x34C869BAu, 0xAD39965Du, 0xE492FA97u, 0x7D630570u,
    0x6AEBE6B2u, 0xF31A1955u, 0x45FA2136u, 0xDC0BDED1u, 0xCB833D13u, 0x5272C2F4u,
    0x6F66B8FAu, 0xF697471Du, 0xE11FA4DFu, 0x78EE5B38u, 0xCE0E635Bu, 0x57FF9CBCu,
    0x40777F7Eu, 0xD9868099u, 0x902DEC53u, 0x09DC13B4u, 0x1E54F076u, 0x87A50F91u,
    0x314537F2u, 0xA8B4C815u, 0xBF3C2BD7u, 0x26CDD430u, 0x2C6AF243u, 0xB59B0DA4u,
    0xA213EE66u, 0x3BE21181u, 0x8D0229E2u, 0x14F3D605u, 0x037B35C7u, 0x9A8ACA20u,
    0xD321A6EAu, 0x4AD0590Du, 0x5D58BACFu, 0xC4A94528u, 0x72497D4Bu, 0xEBB882ACu,
    0xFC30616Eu, 0x65C19E89u, 0xE97E2D88u, 0x708FD26Fu, 0x670731ADu, 0xFEF6CE4Au,
    0x4816F629u, 0xD1E709CEu, 0xC66FEA0Cu, 0x5F9E15EBu, 0x16357921u, 0x8FC486C6u,
    0x984C6504u, 0x01BD9AE3u, 0xB75DA280u, 0x2EAC5D67u, 0x3924BEA5u, 0xA0D54142u,
    0xAA726731u, 0x338398D6u, 0x240B7B14u, 0xBDFA84F3u, 0x0B1ABC90u, 0x92EB4377u,
    0x8563A0B5u, 0x1C925F52u, 0x55393398u, 0xCCC8CC7Fu, 0xDB402FBDu, 0x42B1D05Au,
    0xF451E839u, 0x6DA017DEu, 0x7A28F41Cu, 0xE3D90BFBu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMixLite(const void* data, size_t n, uint32_t seed = 0x7AEBEBD6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x01C19A4Du; k = (k << 13) | (k >> 19); k *= 0x2E589125u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xADD289AEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x01C19A4Du; t = (t << 13) | (t >> 19); t *= 0x2E589125u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorResolverMt: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CursorResolverMt {
public:
    explicit CursorResolverMt(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8806760687320432261ull) >> 31) & mask_; }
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

} // namespace ath::net
