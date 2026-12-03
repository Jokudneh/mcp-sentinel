// src/core/serialize/region_heap_0207.h
// ath engine 41.30-beta -- core/serialize
#pragma once
#include <thread>
#include <utility>
#include <cstring>
#include <array>
#include <cmath>
#include <algorithm>
#include <memory>
#include <vector>
#include "ath/render/entry_table_07ea.h"

namespace ath::core {

static constexpr const char* kBuild_0207 = "41.30-beta";

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x2998912Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9E297969u; k = (k << 14) | (k >> 18); k *= 0x9F7D736Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1D293BC4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9E297969u; t = (t << 14) | (t >> 18); t *= 0x9F7D736Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x71677991u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x35B575CDu; k = (k << 15) | (k >> 17); k *= 0xDA9D3DE9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3F3D418Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x35B575CDu; t = (t << 15) | (t >> 17); t *= 0xDA9D3DE9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TicketWriterShared {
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
struct BucketMsg {
    uint32_t score{};
    float pitch{};
    uint64_t lod{};
    float yaw{};
    uint32_t entityId{};
    float posZ{};
};
inline void write(TicketWriterShared& w, const BucketMsg& s) {
    w.writeVarint(0xD9E9);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
}
inline bool read(CursorReader& r, BucketMsg& s) {
    if (r.readVarint() != 0xD9E9u) return false;
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x0535A6E4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6D04841u; k = (k << 16) | (k >> 16); k *= 0xD1DB8D7Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB79376DBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6D04841u; t = (t << 16) | (t >> 16); t *= 0xD1DB8D7Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMixOrdered(const void* data, size_t n, uint32_t seed = 0xD6E63633u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6F23BE0Fu; k = (k << 12) | (k >> 20); k *= 0x8FFF4EEBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3003EA37u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6F23BE0Fu; t = (t << 12) | (t >> 20); t *= 0x8FFF4EEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x52EBBD48u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x581B2F49u; k = (k << 16) | (k >> 16); k *= 0xFA589FB5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x021EF7BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x581B2F49u; t = (t << 16) | (t >> 16); t *= 0xFA589FB5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xD56D2BCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x68EAE58Fu; k = (k << 11) | (k >> 21); k *= 0xF5F4AC91u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x43FCE600u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x68EAE58Fu; t = (t << 11) | (t >> 21); t *= 0xF5F4AC91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSinkPacked: ring of formatted log records; oldest overwritten when full.
class IslandSinkPacked {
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

// BoneTableSparse: reflected CRC table for polynomial 0xD56EB6C3.
static const uint32_t kBoneTableSparse[256] = {
    0x00000000u, 0x7FB30163u, 0xFF6602C6u, 0x80D503A5u, 0x5411680Bu, 0x2BA26968u,
    0xAB776ACDu, 0xD4C46BAEu, 0xA822D016u, 0xD791D175u, 0x5744D2D0u, 0x28F7D3B3u,
    0xFC33B81Du, 0x8380B97Eu, 0x0355BADBu, 0x7CE6BBB8u, 0xFA98CDABu, 0x852BCCC8u,
    0x05FECF6Du, 0x7A4DCE0Eu, 0xAE89A5A0u, 0xD13AA4C3u, 0x51EFA766u, 0x2E5CA605u,
    0x52BA1DBDu, 0x2D091CDEu, 0xADDC1F7Bu, 0xD26F1E18u, 0x06AB75B6u, 0x791874D5u,
    0xF9CD7770u, 0x867E7613u, 0x5FECF6D1u, 0x205FF7B2u, 0xA08AF417u, 0xDF39F574u,
    0x0BFD9EDAu, 0x744E9FB9u, 0xF49B9C1Cu, 0x8B289D7Fu, 0xF7CE26C7u, 0x887D27A4u,
    0x08A82401u, 0x771B2562u, 0xA3DF4ECCu, 0xDC6C4FAFu, 0x5CB94C0Au, 0x230A4D69u,
    0xA5743B7Au, 0xDAC73A19u, 0x5A1239BCu, 0x25A138DFu, 0xF1655371u, 0x8ED65212u,
    0x0E0351B7u, 0x71B050D4u, 0x0D56EB6Cu, 0x72E5EA0Fu, 0xF230E9AAu, 0x8D83E8C9u,
    0x59478367u, 0x26F48204u, 0xA62181A1u, 0xD99280C2u, 0xBFD9EDA2u, 0xC06AECC1u,
    0x40BFEF64u, 0x3F0CEE07u, 0xEBC885A9u, 0x947B84CAu, 0x14AE876Fu, 0x6B1D860Cu,
    0x17FB3DB4u, 0x68483CD7u, 0xE89D3F72u, 0x972E3E11u, 0x43EA55BFu, 0x3C5954DCu,
    0xBC8C5779u, 0xC33F561Au, 0x45412009u, 0x3AF2216Au, 0xBA2722CFu, 0xC59423ACu,
    0x11504802u, 0x6EE34961u, 0xEE364AC4u, 0x91854BA7u, 0xED63F01Fu, 0x92D0F17Cu,
    0x1205F2D9u, 0x6DB6F3BAu, 0xB9729814u, 0xC6C19977u, 0x46149AD2u, 0x39A79BB1u,
    0xE0351B73u, 0x9F861A10u, 0x1F5319B5u, 0x60E018D6u, 0xB4247378u, 0xCB97721Bu,
    0x4B4271BEu, 0x34F170DDu, 0x4817CB65u, 0x37A4CA06u, 0xB771C9A3u, 0xC8C2C8C0u,
    0x1C06A36Eu, 0x63B5A20Du, 0xE360A1A8u, 0x9CD3A0CBu, 0x1AADD6D8u, 0x651ED7BBu,
    0xE5CBD41Eu, 0x9A78D57Du, 0x4EBCBED3u, 0x310FBFB0u, 0xB1DABC15u, 0xCE69BD76u,
    0xB28F06CEu, 0xCD3C07ADu, 0x4DE90408u, 0x325A056Bu, 0xE69E6EC5u, 0x992D6FA6u,
    0x19F86C03u, 0x664B6D60u, 0xD56EB6C3u, 0xAADDB7A0u, 0x2A08B405u, 0x55BBB566u,
    0x817FDEC8u, 0xFECCDFABu, 0x7E19DC0Eu, 0x01AADD6Du, 0x7D4C66D5u, 0x02FF67B6u,
    0x822A6413u, 0xFD996570u, 0x295D0EDEu, 0x56EE0FBDu, 0xD63B0C18u, 0xA9880D7Bu,
    0x2FF67B68u, 0x50457A0Bu, 0xD09079AEu, 0xAF2378CDu, 0x7BE71363u, 0x04541200u,
    0x848111A5u, 0xFB3210C6u, 0x87D4AB7Eu, 0xF867AA1Du, 0x78B2A9B8u, 0x0701A8DBu,
    0xD3C5C375u, 0xAC76C216u, 0x2CA3C1B3u, 0x5310C0D0u, 0x8A824012u, 0xF5314171u,
    0x75E442D4u, 0x0A5743B7u, 0xDE932819u, 0xA120297Au, 0x21F52ADFu, 0x5E462BBCu,
    0x22A09004u, 0x5D139167u, 0xDDC692C2u, 0xA27593A1u, 0x76B1F80Fu, 0x0902F96Cu,
    0x89D7FAC9u, 0xF664FBAAu, 0x701A8DB9u, 0x0FA98CDAu, 0x8F7C8F7Fu, 0xF0CF8E1Cu,
    0x240BE5B2u, 0x5BB8E4D1u, 0xDB6DE774u, 0xA4DEE617u, 0xD8385DAFu, 0xA78B5CCCu,
    0x275E5F69u, 0x58ED5E0Au, 0x8C2935A4u, 0xF39A34C7u, 0x734F3762u, 0x0CFC3601u,
    0x6AB75B61u, 0x15045A02u, 0x95D159A7u, 0xEA6258C4u, 0x3EA6336Au, 0x41153209u,
    0xC1C031ACu, 0xBE7330CFu, 0xC2958B77u, 0xBD268A14u, 0x3DF389B1u, 0x424088D2u,
    0x9684E37Cu, 0xE937E21Fu, 0x69E2E1BAu, 0x1651E0D9u, 0x902F96CAu, 0xEF9C97A9u,
    0x6F49940Cu, 0x10FA956Fu, 0xC43EFEC1u, 0xBB8DFFA2u, 0x3B58FC07u, 0x44EBFD64u,
    0x380D46DCu, 0x47BE47BFu, 0xC76B441Au, 0xB8D84579u, 0x6C1C2ED7u, 0x13AF2FB4u,
    0x937A2C11u, 0xECC92D72u, 0x355BADB0u, 0x4AE8ACD3u, 0xCA3DAF76u, 0xB58EAE15u,
    0x614AC5BBu, 0x1EF9C4D8u, 0x9E2CC77Du, 0xE19FC61Eu, 0x9D797DA6u, 0xE2CA7CC5u,
    0x621F7F60u, 0x1DAC7E03u, 0xC96815ADu, 0xB6DB14CEu, 0x360E176Bu, 0x49BD1608u,
    0xCFC3601Bu, 0xB0706178u, 0x30A562DDu, 0x4F1663BEu, 0x9BD20810u, 0xE4610973u,
    0x64B40AD6u, 0x1B070BB5u, 0x67E1B00Du, 0x1852B16Eu, 0x9887B2CBu, 0xE734B3A8u,
    0x33F0D806u, 0x4C43D965u, 0xCC96DAC0u, 0xB325DBA3u,
};
inline uint32_t crcBoneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTableSparse: reflected CRC table for polynomial 0x78091697.
static const uint32_t kInputTableSparse[256] = {
    0x00000000u, 0x76180232u, 0x1C22294Bu, 0x6A3A2B79u, 0x38445296u, 0x4E5C50A4u,
    0x24667BDDu, 0x527E79EFu, 0x7088A52Cu, 0x0690A71Eu, 0x6CAA8C67u, 0x1AB28E55u,
    0x48CCF7BAu, 0x3ED4F588u, 0x54EEDEF1u, 0x22F6DCC3u, 0x11036777u, 0x671B6545u,
    0x0D214E3Cu, 0x7B394C0Eu, 0x294735E1u, 0x5F5F37D3u, 0x35651CAAu, 0x437D1E98u,
    0x618BC25Bu, 0x1793C069u, 0x7DA9EB10u, 0x0BB1E922u, 0x59CF90CDu, 0x2FD792FFu,
    0x45EDB986u, 0x33F5BBB4u, 0x2206CEEEu, 0x541ECCDCu, 0x3E24E7A5u, 0x483CE597u,
    0x1A429C78u, 0x6C5A9E4Au, 0x0660B533u, 0x7078B701u, 0x528E6BC2u, 0x249669F0u,
    0x4EAC4289u, 0x38B440BBu, 0x6ACA3954u, 0x1CD23B66u, 0x76E8101Fu, 0x00F0122Du,
    0x3305A999u, 0x451DABABu, 0x2F2780D2u, 0x593F82E0u, 0x0B41FB0Fu, 0x7D59F93Du,
    0x1763D244u, 0x617BD076u, 0x438D0CB5u, 0x35950E87u, 0x5FAF25FEu, 0x29B727CCu,
    0x7BC95E23u, 0x0DD15C11u, 0x67EB7768u, 0x11F3755Au, 0x440D9DDCu, 0x32159FEEu,
    0x582FB497u, 0x2E37B6A5u, 0x7C49CF4Au, 0x0A51CD78u, 0x606BE601u, 0x1673E433u,
    0x348538F0u, 0x429D3AC2u, 0x28A711BBu, 0x5EBF1389u, 0x0CC16A66u, 0x7AD96854u,
    0x10E3432Du, 0x66FB411Fu, 0x550EFAABu, 0x2316F899u, 0x492CD3E0u, 0x3F34D1D2u,
    0x6D4AA83Du, 0x1B52AA0Fu, 0x71688176u, 0x07708344u, 0x25865F87u, 0x539E5DB5u,
    0x39A476CCu, 0x4FBC74FEu, 0x1DC20D11u, 0x6BDA0F23u, 0x01E0245Au, 0x77F82668u,
    0x660B5332u, 0x10135100u, 0x7A297A79u, 0x0C31784Bu, 0x5E4F01A4u, 0x28570396u,
    0x426D28EFu, 0x34752ADDu, 0x1683F61Eu, 0x609BF42Cu, 0x0AA1DF55u, 0x7CB9DD67u,
    0x2EC7A488u, 0x58DFA6BAu, 0x32E58DC3u, 0x44FD8FF1u, 0x77083445u, 0x01103677u,
    0x6B2A1D0Eu, 0x1D321F3Cu, 0x4F4C66D3u, 0x395464E1u, 0x536E4F98u, 0x25764DAAu,
    0x07809169u, 0x7198935Bu, 0x1BA2B822u, 0x6DBABA10u, 0x3FC4C3FFu, 0x49DCC1CDu,
    0x23E6EAB4u, 0x55FEE886u, 0x78091697u, 0x0E1114A5u, 0x642B3FDCu, 0x12333DEEu,
    0x404D4401u, 0x36554633u, 0x5C6F6D4Au, 0x2A776F78u, 0x0881B3BBu, 0x7E99B189u,
    0x14A39AF0u, 0x62BB98C2u, 0x30C5E12Du, 0x46DDE31Fu, 0x2CE7C866u, 0x5AFFCA54u,
    0x690A71E0u, 0x1F1273D2u, 0x752858ABu, 0x03305A99u, 0x514E2376u, 0x27562144u,
    0x4D6C0A3Du, 0x3B74080Fu, 0x1982D4CCu, 0x6F9AD6FEu, 0x05A0FD87u, 0x73B8FFB5u,
    0x21C6865Au, 0x57DE8468u, 0x3DE4AF11u, 0x4BFCAD23u, 0x5A0FD879u, 0x2C17DA4Bu,
    0x462DF132u, 0x3035F300u, 0x624B8AEFu, 0x145388DDu, 0x7E69A3A4u, 0x0871A196u,
    0x2A877D55u, 0x5C9F7F67u, 0x36A5541Eu, 0x40BD562Cu, 0x12C32FC3u, 0x64DB2DF1u,
    0x0EE10688u, 0x78F904BAu, 0x4B0CBF0Eu, 0x3D14BD3Cu, 0x572E9645u, 0x21369477u,
    0x7348ED98u, 0x0550EFAAu, 0x6F6AC4D3u, 0x1972C6E1u, 0x3B841A22u, 0x4D9C1810u,
    0x27A63369u, 0x51BE315Bu, 0x03C048B4u, 0x75D84A86u, 0x1FE261FFu, 0x69FA63CDu,
    0x3C048B4Bu, 0x4A1C8979u, 0x2026A200u, 0x563EA032u, 0x0440D9DDu, 0x7258DBEFu,
    0x1862F096u, 0x6E7AF2A4u, 0x4C8C2E67u, 0x3A942C55u, 0x50AE072Cu, 0x26B6051Eu,
    0x74C87CF1u, 0x02D07EC3u, 0x68EA55BAu, 0x1EF25788u, 0x2D07EC3Cu, 0x5B1FEE0Eu,
    0x3125C577u, 0x473DC745u, 0x1543BEAAu, 0x635BBC98u, 0x096197E1u, 0x7F7995D3u,
    0x5D8F4910u, 0x2B974B22u, 0x41AD605Bu, 0x37B56269u, 0x65CB1B86u, 0x13D319B4u,
    0x79E932CDu, 0x0FF130FFu, 0x1E0245A5u, 0x681A4797u, 0x02206CEEu, 0x74386EDCu,
    0x26461733u, 0x505E1501u, 0x3A643E78u, 0x4C7C3C4Au, 0x6E8AE089u, 0x1892E2BBu,
    0x72A8C9C2u, 0x04B0CBF0u, 0x56CEB21Fu, 0x20D6B02Du, 0x4AEC9B54u, 0x3CF49966u,
    0x0F0122D2u, 0x791920E0u, 0x13230B99u, 0x653B09ABu, 0x37457044u, 0x415D7276u,
    0x2B67590Fu, 0x5D7F5B3Du, 0x7F8987FEu, 0x099185CCu, 0x63ABAEB5u, 0x15B3AC87u,
    0x47CDD568u, 0x31D5D75Au, 0x5BEFFC23u, 0x2DF7FE11u,
};
inline uint32_t crcInputTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x4F28A0AFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4C6376A1u; k = (k << 12) | (k >> 20); k *= 0x7FA264A9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1B4E6E7Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4C6376A1u; t = (t << 12) | (t >> 20); t *= 0x7FA264A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixEx(const void* data, size_t n, uint32_t seed = 0x417911B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x890F6AD7u; k = (k << 14) | (k >> 18); k *= 0x150295A1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x372F6C06u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x890F6AD7u; t = (t << 14) | (t >> 18); t *= 0x150295A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTableLite: reflected CRC table for polynomial 0xEC2E2B91.
static const uint32_t kSocketTableLite[256] = {
    0x00000000u, 0x6059A7A6u, 0xC0B34F4Cu, 0xA0EAE8EAu, 0x593AC9BBu, 0x39636E1Du,
    0x998986F7u, 0xF9D02151u, 0xB2759376u, 0xD22C34D0u, 0x72C6DC3Au, 0x129F7B9Cu,
    0xEB4F5ACDu, 0x8B16FD6Bu, 0x2BFC1581u, 0x4BA5B227u, 0xBCB771CFu, 0xDCEED669u,
    0x7C043E83u, 0x1C5D9925u, 0xE58DB874u, 0x85D41FD2u, 0x253EF738u, 0x4567509Eu,
    0x0EC2E2B9u, 0x6E9B451Fu, 0xCE71ADF5u, 0xAE280A53u, 0x57F82B02u, 0x37A18CA4u,
    0x974B644Eu, 0xF712C3E8u, 0xA132B4BDu, 0xC16B131Bu, 0x6181FBF1u, 0x01D85C57u,
    0xF8087D06u, 0x9851DAA0u, 0x38BB324Au, 0x58E295ECu, 0x134727CBu, 0x731E806Du,
    0xD3F46887u, 0xB3ADCF21u, 0x4A7DEE70u, 0x2A2449D6u, 0x8ACEA13Cu, 0xEA97069Au,
    0x1D85C572u, 0x7DDC62D4u, 0xDD368A3Eu, 0xBD6F2D98u, 0x44BF0CC9u, 0x24E6AB6Fu,
    0x840C4385u, 0xE455E423u, 0xAFF05604u, 0xCFA9F1A2u, 0x6F431948u, 0x0F1ABEEEu,
    0xF6CA9FBFu, 0x96933819u, 0x3679D0F3u, 0x56207755u, 0x9A393E59u, 0xFA6099FFu,
    0x5A8A7115u, 0x3AD3D6B3u, 0xC303F7E2u, 0xA35A5044u, 0x03B0B8AEu, 0x63E91F08u,
    0x284CAD2Fu, 0x48150A89u, 0xE8FFE263u, 0x88A645C5u, 0x71766494u, 0x112FC332u,
    0xB1C52BD8u, 0xD19C8C7Eu, 0x268E4F96u, 0x46D7E830u, 0xE63D00DAu, 0x8664A77Cu,
    0x7FB4862Du, 0x1FED218Bu, 0xBF07C961u, 0xDF5E6EC7u, 0x94FBDCE0u, 0xF4A27B46u,
    0x544893ACu, 0x3411340Au, 0xCDC1155Bu, 0xAD98B2FDu, 0x0D725A17u, 0x6D2BFDB1u,
    0x3B0B8AE4u, 0x5B522D42u, 0xFBB8C5A8u, 0x9BE1620Eu, 0x6231435Fu, 0x0268E4F9u,
    0xA2820C13u, 0xC2DBABB5u, 0x897E1992u, 0xE927BE34u, 0x49CD56DEu, 0x2994F178u,
    0xD044D029u, 0xB01D778Fu, 0x10F79F65u, 0x70AE38C3u, 0x87BCFB2Bu, 0xE7E55C8Du,
    0x470FB467u, 0x275613C1u, 0xDE863290u, 0xBEDF9536u, 0x1E357DDCu, 0x7E6CDA7Au,
    0x35C9685Du, 0x5590CFFBu, 0xF57A2711u, 0x952380B7u, 0x6CF3A1E6u, 0x0CAA0640u,
    0xAC40EEAAu, 0xCC19490Cu, 0xEC2E2B91u, 0x8C778C37u, 0x2C9D64DDu, 0x4CC4C37Bu,
    0xB514E22Au, 0xD54D458Cu, 0x75A7AD66u, 0x15FE0AC0u, 0x5E5BB8E7u, 0x3E021F41u,
    0x9EE8F7ABu, 0xFEB1500Du, 0x0761715Cu, 0x6738D6FAu, 0xC7D23E10u, 0xA78B99B6u,
    0x50995A5Eu, 0x30C0FDF8u, 0x902A1512u, 0xF073B2B4u, 0x09A393E5u, 0x69FA3443u,
    0xC910DCA9u, 0xA9497B0Fu, 0xE2ECC928u, 0x82B56E8Eu, 0x225F8664u, 0x420621C2u,
    0xBBD60093u, 0xDB8FA735u, 0x7B654FDFu, 0x1B3CE879u, 0x4D1C9F2Cu, 0x2D45388Au,
    0x8DAFD060u, 0xEDF677C6u, 0x14265697u, 0x747FF131u, 0xD49519DBu, 0xB4CCBE7Du,
    0xFF690C5Au, 0x9F30ABFCu, 0x3FDA4316u, 0x5F83E4B0u, 0xA653C5E1u, 0xC60A6247u,
    0x66E08AADu, 0x06B92D0Bu, 0xF1ABEEE3u, 0x91F24945u, 0x3118A1AFu, 0x51410609u,
    0xA8912758u, 0xC8C880FEu, 0x68226814u, 0x087BCFB2u, 0x43DE7D95u, 0x2387DA33u,
    0x836D32D9u, 0xE334957Fu, 0x1AE4B42Eu, 0x7ABD1388u, 0xDA57FB62u, 0xBA0E5CC4u,
    0x761715C8u, 0x164EB26Eu, 0xB6A45A84u, 0xD6FDFD22u, 0x2F2DDC73u, 0x4F747BD5u,
    0xEF9E933Fu, 0x8FC73499u, 0xC46286BEu, 0xA43B2118u, 0x04D1C9F2u, 0x64886E54u,
    0x9D584F05u, 0xFD01E8A3u, 0x5DEB0049u, 0x3DB2A7EFu, 0xCAA06407u, 0xAAF9C3A1u,
    0x0A132B4Bu, 0x6A4A8CEDu, 0x939AADBCu, 0xF3C30A1Au, 0x5329E2F0u, 0x33704556u,
    0x78D5F771u, 0x188C50D7u, 0xB866B83Du, 0xD83F1F9Bu, 0x21EF3ECAu, 0x41B6996Cu,
    0xE15C7186u, 0x8105D620u, 0xD725A175u, 0xB77C06D3u, 0x1796EE39u, 0x77CF499Fu,
    0x8E1F68CEu, 0xEE46CF68u, 0x4EAC2782u, 0x2EF58024u, 0x65503203u, 0x050995A5u,
    0xA5E37D4Fu, 0xC5BADAE9u, 0x3C6AFBB8u, 0x5C335C1Eu, 0xFCD9B4F4u, 0x9C801352u,
    0x6B92D0BAu, 0x0BCB771Cu, 0xAB219FF6u, 0xCB783850u, 0x32A81901u, 0x52F1BEA7u,
    0xF21B564Du, 0x9242F1EBu, 0xD9E743CCu, 0xB9BEE46Au, 0x19540C80u, 0x790DAB26u,
    0x80DD8A77u, 0xE0842DD1u, 0x406EC53Bu, 0x2037629Du,
};
inline uint32_t crcSocketTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class AnchorWriterOrdered {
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
class BucketReaderEx {
public:
    BucketReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceRecord {
    uint16_t tick{};
    uint16_t ping{};
    float yaw{};
    uint16_t health{};
    uint8_t armor{};
    uint32_t stance{};
    float posX{};
    uint64_t state{};
};
inline void write(AnchorWriterOrdered& w, const FenceRecord& s) {
    w.writeVarint(0x85AD);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
}
inline bool read(BucketReaderEx& r, FenceRecord& s) {
    if (r.readVarint() != 0x85ADu) return false;
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.ping = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.health = static_cast<uint16_t>(r.readBits(16));
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.state = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// TicketTable: reflected CRC table for polynomial 0x35412E6D.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x01158F96u, 0x022B1F2Cu, 0x033E90BAu, 0x04563E58u, 0x0543B1CEu,
    0x067D2174u, 0x0768AEE2u, 0x08AC7CB0u, 0x09B9F326u, 0x0A87639Cu, 0x0B92EC0Au,
    0x0CFA42E8u, 0x0DEFCD7Eu, 0x0ED15DC4u, 0x0FC4D252u, 0x1158F960u, 0x104D76F6u,
    0x1373E64Cu, 0x126669DAu, 0x150EC738u, 0x141B48AEu, 0x1725D814u, 0x16305782u,
    0x19F485D0u, 0x18E10A46u, 0x1BDF9AFCu, 0x1ACA156Au, 0x1DA2BB88u, 0x1CB7341Eu,
    0x1F89A4A4u, 0x1E9C2B32u, 0x22B1F2C0u, 0x23A47D56u, 0x209AEDECu, 0x218F627Au,
    0x26E7CC98u, 0x27F2430Eu, 0x24CCD3B4u, 0x25D95C22u, 0x2A1D8E70u, 0x2B0801E6u,
    0x2836915Cu, 0x29231ECAu, 0x2E4BB028u, 0x2F5E3FBEu, 0x2C60AF04u, 0x2D752092u,
    0x33E90BA0u, 0x32FC8436u, 0x31C2148Cu, 0x30D79B1Au, 0x37BF35F8u, 0x36AABA6Eu,
    0x35942AD4u, 0x3481A542u, 0x3B457710u, 0x3A50F886u, 0x396E683Cu, 0x387BE7AAu,
    0x3F134948u, 0x3E06C6DEu, 0x3D385664u, 0x3C2DD9F2u, 0x2FE1B95Bu, 0x2EF436CDu,
    0x2DCAA677u, 0x2CDF29E1u, 0x2BB78703u, 0x2AA20895u, 0x299C982Fu, 0x288917B9u,
    0x274DC5EBu, 0x26584A7Du, 0x2566DAC7u, 0x24735551u, 0x231BFBB3u, 0x220E7425u,
    0x2130E49Fu, 0x20256B09u, 0x3EB9403Bu, 0x3FACCFADu, 0x3C925F17u, 0x3D87D081u,
    0x3AEF7E63u, 0x3BFAF1F5u, 0x38C4614Fu, 0x39D1EED9u, 0x36153C8Bu, 0x3700B31Du,
    0x343E23A7u, 0x352BAC31u, 0x324302D3u, 0x33568D45u, 0x30681DFFu, 0x317D9269u,
    0x0D504B9Bu, 0x0C45C40Du, 0x0F7B54B7u, 0x0E6EDB21u, 0x090675C3u, 0x0813FA55u,
    0x0B2D6AEFu, 0x0A38E579u, 0x05FC372Bu, 0x04E9B8BDu, 0x07D72807u, 0x06C2A791u,
    0x01AA0973u, 0x00BF86E5u, 0x0381165Fu, 0x029499C9u, 0x1C08B2FBu, 0x1D1D3D6Du,
    0x1E23ADD7u, 0x1F362241u, 0x185E8CA3u, 0x194B0335u, 0x1A75938Fu, 0x1B601C19u,
    0x14A4CE4Bu, 0x15B141DDu, 0x168FD167u, 0x179A5EF1u, 0x10F2F013u, 0x11E77F85u,
    0x12D9EF3Fu, 0x13CC60A9u, 0x35412E6Du, 0x3454A1FBu, 0x376A3141u, 0x367FBED7u,
    0x31171035u, 0x30029FA3u, 0x333C0F19u, 0x3229808Fu, 0x3DED52DDu, 0x3CF8DD4Bu,
    0x3FC64DF1u, 0x3ED3C267u, 0x39BB6C85u, 0x38AEE313u, 0x3B9073A9u, 0x3A85FC3Fu,
    0x2419D70Du, 0x250C589Bu, 0x2632C821u, 0x272747B7u, 0x204FE955u, 0x215A66C3u,
    0x2264F679u, 0x237179EFu, 0x2CB5ABBDu, 0x2DA0242Bu, 0x2E9EB491u, 0x2F8B3B07u,
    0x28E395E5u, 0x29F61A73u, 0x2AC88AC9u, 0x2BDD055Fu, 0x17F0DCADu, 0x16E5533Bu,
    0x15DBC381u, 0x14CE4C17u, 0x13A6E2F5u, 0x12B36D63u, 0x118DFDD9u, 0x1098724Fu,
    0x1F5CA01Du, 0x1E492F8Bu, 0x1D77BF31u, 0x1C6230A7u, 0x1B0A9E45u, 0x1A1F11D3u,
    0x19218169u, 0x18340EFFu, 0x06A825CDu, 0x07BDAA5Bu, 0x04833AE1u, 0x0596B577u,
    0x02FE1B95u, 0x03EB9403u, 0x00D504B9u, 0x01C08B2Fu, 0x0E04597Du, 0x0F11D6EBu,
    0x0C2F4651u, 0x0D3AC9C7u, 0x0A526725u, 0x0B47E8B3u, 0x08797809u, 0x096CF79Fu,
    0x1AA09736u, 0x1BB518A0u, 0x188B881Au, 0x199E078Cu, 0x1EF6A96Eu, 0x1FE326F8u,
    0x1CDDB642u, 0x1DC839D4u, 0x120CEB86u, 0x13196410u, 0x1027F4AAu, 0x11327B3Cu,
    0x165AD5DEu, 0x174F5A48u, 0x1471CAF2u, 0x15644564u, 0x0BF86E56u, 0x0AEDE1C0u,
    0x09D3717Au, 0x08C6FEECu, 0x0FAE500Eu, 0x0EBBDF98u, 0x0D854F22u, 0x0C90C0B4u,
    0x035412E6u, 0x02419D70u, 0x017F0DCAu, 0x006A825Cu, 0x07022CBEu, 0x0617A328u,
    0x05293392u, 0x043CBC04u, 0x381165F6u, 0x3904EA60u, 0x3A3A7ADAu, 0x3B2FF54Cu,
    0x3C475BAEu, 0x3D52D438u, 0x3E6C4482u, 0x3F79CB14u, 0x30BD1946u, 0x31A896D0u,
    0x3296066Au, 0x338389FCu, 0x34EB271Eu, 0x35FEA888u, 0x36C03832u, 0x37D5B7A4u,
    0x29499C96u, 0x285C1300u, 0x2B6283BAu, 0x2A770C2Cu, 0x2D1FA2CEu, 0x2C0A2D58u,
    0x2F34BDE2u, 0x2E213274u, 0x21E5E026u, 0x20F06FB0u, 0x23CEFF0Au, 0x22DB709Cu,
    0x25B3DE7Eu, 0x24A651E8u, 0x2798C152u, 0x268D4EC4u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTableEx: reflected CRC table for polynomial 0x7C20BC9B.
static const uint32_t kEntryTableEx[256] = {
    0x00000000u, 0x19C2E764u, 0x3385CEC8u, 0x2A4729ACu, 0x670B9D90u, 0x7EC97AF4u,
    0x548E5358u, 0x4D4CB43Cu, 0x36564217u, 0x2F94A573u, 0x05D38CDFu, 0x1C116BBBu,
    0x515DDF87u, 0x489F38E3u, 0x62D8114Fu, 0x7B1AF62Bu, 0x6CAC842Eu, 0x756E634Au,
    0x5F294AE6u, 0x46EBAD82u, 0x0BA719BEu, 0x1265FEDAu, 0x3822D776u, 0x21E03012u,
    0x5AFAC639u, 0x4338215Du, 0x697F08F1u, 0x70BDEF95u, 0x3DF15BA9u, 0x2433BCCDu,
    0x0E749561u, 0x17B67205u, 0x2118716Bu, 0x38DA960Fu, 0x129DBFA3u, 0x0B5F58C7u,
    0x4613ECFBu, 0x5FD10B9Fu, 0x75962233u, 0x6C54C557u, 0x174E337Cu, 0x0E8CD418u,
    0x24CBFDB4u, 0x3D091AD0u, 0x7045AEECu, 0x69874988u, 0x43C06024u, 0x5A028740u,
    0x4DB4F545u, 0x54761221u, 0x7E313B8Du, 0x67F3DCE9u, 0x2ABF68D5u, 0x337D8FB1u,
    0x193AA61Du, 0x00F84179u, 0x7BE2B752u, 0x62205036u, 0x4867799Au, 0x51A59EFEu,
    0x1CE92AC2u, 0x052BCDA6u, 0x2F6CE40Au, 0x36AE036Eu, 0x4230E2D6u, 0x5BF205B2u,
    0x71B52C1Eu, 0x6877CB7Au, 0x253B7F46u, 0x3CF99822u, 0x16BEB18Eu, 0x0F7C56EAu,
    0x7466A0C1u, 0x6DA447A5u, 0x47E36E09u, 0x5E21896Du, 0x136D3D51u, 0x0AAFDA35u,
    0x20E8F399u, 0x392A14FDu, 0x2E9C66F8u, 0x375E819Cu, 0x1D19A830u, 0x04DB4F54u,
    0x4997FB68u, 0x50551C0Cu, 0x7A1235A0u, 0x63D0D2C4u, 0x18CA24EFu, 0x0108C38Bu,
    0x2B4FEA27u, 0x328D0D43u, 0x7FC1B97Fu, 0x66035E1Bu, 0x4C4477B7u, 0x558690D3u,
    0x632893BDu, 0x7AEA74D9u, 0x50AD5D75u, 0x496FBA11u, 0x04230E2Du, 0x1DE1E949u,
    0x37A6C0E5u, 0x2E642781u, 0x557ED1AAu, 0x4CBC36CEu, 0x66FB1F62u, 0x7F39F806u,
    0x32754C3Au, 0x2BB7AB5Eu, 0x01F082F2u, 0x18326596u, 0x0F841793u, 0x1646F0F7u,
    0x3C01D95Bu, 0x25C33E3Fu, 0x688F8A03u, 0x714D6D67u, 0x5B0A44CBu, 0x42C8A3AFu,
    0x39D25584u, 0x2010B2E0u, 0x0A579B4Cu, 0x13957C28u, 0x5ED9C814u, 0x471B2F70u,
    0x6D5C06DCu, 0x749EE1B8u, 0x7C20BC9Bu, 0x65E25BFFu, 0x4FA57253u, 0x56679537u,
    0x1B2B210Bu, 0x02E9C66Fu, 0x28AEEFC3u, 0x316C08A7u, 0x4A76FE8Cu, 0x53B419E8u,
    0x79F33044u, 0x6031D720u, 0x2D7D631Cu, 0x34BF8478u, 0x1EF8ADD4u, 0x073A4AB0u,
    0x108C38B5u, 0x094EDFD1u, 0x2309F67Du, 0x3ACB1119u, 0x7787A525u, 0x6E454241u,
    0x44026BEDu, 0x5DC08C89u, 0x26DA7AA2u, 0x3F189DC6u, 0x155FB46Au, 0x0C9D530Eu,
    0x41D1E732u, 0x58130056u, 0x725429FAu, 0x6B96CE9Eu, 0x5D38CDF0u, 0x44FA2A94u,
    0x6EBD0338u, 0x777FE45Cu, 0x3A335060u, 0x23F1B704u, 0x09B69EA8u, 0x107479CCu,
    0x6B6E8FE7u, 0x72AC6883u, 0x58EB412Fu, 0x4129A64Bu, 0x0C651277u, 0x15A7F513u,
    0x3FE0DCBFu, 0x26223BDBu, 0x319449DEu, 0x2856AEBAu, 0x02118716u, 0x1BD36072u,
    0x569FD44Eu, 0x4F5D332Au, 0x651A1A86u, 0x7CD8FDE2u, 0x07C20BC9u, 0x1E00ECADu,
    0x3447C501u, 0x2D852265u, 0x60C99659u, 0x790B713Du, 0x534C5891u, 0x4A8EBFF5u,
    0x3E105E4Du, 0x27D2B929u, 0x0D959085u, 0x145777E1u, 0x591BC3DDu, 0x40D924B9u,
    0x6A9E0D15u, 0x735CEA71u, 0x08461C5Au, 0x1184FB3Eu, 0x3BC3D292u, 0x220135F6u,
    0x6F4D81CAu, 0x768F66AEu, 0x5CC84F02u, 0x450AA866u, 0x52BCDA63u, 0x4B7E3D07u,
    0x613914ABu, 0x78FBF3CFu, 0x35B747F3u, 0x2C75A097u, 0x0632893Bu, 0x1FF06E5Fu,
    0x64EA9874u, 0x7D287F10u, 0x576F56BCu, 0x4EADB1D8u, 0x03E105E4u, 0x1A23E280u,
    0x3064CB2Cu, 0x29A62C48u, 0x1F082F26u, 0x06CAC842u, 0x2C8DE1EEu, 0x354F068Au,
    0x7803B2B6u, 0x61C155D2u, 0x4B867C7Eu, 0x52449B1Au, 0x295E6D31u, 0x309C8A55u,
    0x1ADBA3F9u, 0x0319449Du, 0x4E55F0A1u, 0x579717C5u, 0x7DD03E69u, 0x6412D90Du,
    0x73A4AB08u, 0x6A664C6Cu, 0x402165C0u, 0x59E382A4u, 0x14AF3698u, 0x0D6DD1FCu,
    0x272AF850u, 0x3EE81F34u, 0x45F2E91Fu, 0x5C300E7Bu, 0x767727D7u, 0x6FB5C0B3u,
    0x22F9748Fu, 0x3B3B93EBu, 0x117CBA47u, 0x08BE5D23u,
};
inline uint32_t crcEntryTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
