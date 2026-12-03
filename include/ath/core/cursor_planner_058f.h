// include/ath/core/cursor_planner_058f.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstring>
#include <memory>
#include <cstdint>
#include <string>
#include <array>
#include <utility>
#include <cmath>
#include <functional>
#include <vector>

namespace ath::core {

static constexpr const char* kBuild_058f = "41.30-beta";

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x171557F7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60D272ABu; k = (k << 15) | (k >> 17); k *= 0x7C18DA07u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3AB18BCBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60D272ABu; t = (t << 15) | (t >> 17); t *= 0x7C18DA07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketTableMt: reflected CRC table for polynomial 0x5C500F57.
static const uint32_t kTicketTableMt[256] = {
    0x00000000u, 0x0A43E1C9u, 0x1487C392u, 0x1EC4225Bu, 0x290F8724u, 0x234C66EDu,
    0x3D8844B6u, 0x37CBA57Fu, 0x521F0E48u, 0x585CEF81u, 0x4698CDDAu, 0x4CDB2C13u,
    0x7B10896Cu, 0x715368A5u, 0x6F974AFEu, 0x65D4AB37u, 0x1C9E023Fu, 0x16DDE3F6u,
    0x0819C1ADu, 0x025A2064u, 0x3591851Bu, 0x3FD264D2u, 0x21164689u, 0x2B55A740u,
    0x4E810C77u, 0x44C2EDBEu, 0x5A06CFE5u, 0x50452E2Cu, 0x678E8B53u, 0x6DCD6A9Au,
    0x730948C1u, 0x794AA908u, 0x393C047Eu, 0x337FE5B7u, 0x2DBBC7ECu, 0x27F82625u,
    0x1033835Au, 0x1A706293u, 0x04B440C8u, 0x0EF7A101u, 0x6B230A36u, 0x6160EBFFu,
    0x7FA4C9A4u, 0x75E7286Du, 0x422C8D12u, 0x486F6CDBu, 0x56AB4E80u, 0x5CE8AF49u,
    0x25A20641u, 0x2FE1E788u, 0x3125C5D3u, 0x3B66241Au, 0x0CAD8165u, 0x06EE60ACu,
    0x182A42F7u, 0x1269A33Eu, 0x77BD0809u, 0x7DFEE9C0u, 0x633ACB9Bu, 0x69792A52u,
    0x5EB28F2Du, 0x54F16EE4u, 0x4A354CBFu, 0x4076AD76u, 0x727808FCu, 0x783BE935u,
    0x66FFCB6Eu, 0x6CBC2AA7u, 0x5B778FD8u, 0x51346E11u, 0x4FF04C4Au, 0x45B3AD83u,
    0x206706B4u, 0x2A24E77Du, 0x34E0C526u, 0x3EA324EFu, 0x09688190u, 0x032B6059u,
    0x1DEF4202u, 0x17ACA3CBu, 0x6EE60AC3u, 0x64A5EB0Au, 0x7A61C951u, 0x70222898u,
    0x47E98DE7u, 0x4DAA6C2Eu, 0x536E4E75u, 0x592DAFBCu, 0x3CF9048Bu, 0x36BAE542u,
    0x287EC719u, 0x223D26D0u, 0x15F683AFu, 0x1FB56266u, 0x0171403Du, 0x0B32A1F4u,
    0x4B440C82u, 0x4107ED4Bu, 0x5FC3CF10u, 0x55802ED9u, 0x624B8BA6u, 0x68086A6Fu,
    0x76CC4834u, 0x7C8FA9FDu, 0x195B02CAu, 0x1318E303u, 0x0DDCC158u, 0x079F2091u,
    0x305485EEu, 0x3A176427u, 0x24D3467Cu, 0x2E90A7B5u, 0x57DA0EBDu, 0x5D99EF74u,
    0x435DCD2Fu, 0x491E2CE6u, 0x7ED58999u, 0x74966850u, 0x6A524A0Bu, 0x6011ABC2u,
    0x05C500F5u, 0x0F86E13Cu, 0x1142C367u, 0x1B0122AEu, 0x2CCA87D1u, 0x26896618u,
    0x384D4443u, 0x320EA58Au, 0x5C500F57u, 0x5613EE9Eu, 0x48D7CCC5u, 0x42942D0Cu,
    0x755F8873u, 0x7F1C69BAu, 0x61D84BE1u, 0x6B9BAA28u, 0x0E4F011Fu, 0x040CE0D6u,
    0x1AC8C28Du, 0x108B2344u, 0x2740863Bu, 0x2D0367F2u, 0x33C745A9u, 0x3984A460u,
    0x40CE0D68u, 0x4A8DECA1u, 0x5449CEFAu, 0x5E0A2F33u, 0x69C18A4Cu, 0x63826B85u,
    0x7D4649DEu, 0x7705A817u, 0x12D10320u, 0x1892E2E9u, 0x0656C0B2u, 0x0C15217Bu,
    0x3BDE8404u, 0x319D65CDu, 0x2F594796u, 0x251AA65Fu, 0x656C0B29u, 0x6F2FEAE0u,
    0x71EBC8BBu, 0x7BA82972u, 0x4C638C0Du, 0x46206DC4u, 0x58E44F9Fu, 0x52A7AE56u,
    0x37730561u, 0x3D30E4A8u, 0x23F4C6F3u, 0x29B7273Au, 0x1E7C8245u, 0x143F638Cu,
    0x0AFB41D7u, 0x00B8A01Eu, 0x79F20916u, 0x73B1E8DFu, 0x6D75CA84u, 0x67362B4Du,
    0x50FD8E32u, 0x5ABE6FFBu, 0x447A4DA0u, 0x4E39AC69u, 0x2BED075Eu, 0x21AEE697u,
    0x3F6AC4CCu, 0x35292505u, 0x02E2807Au, 0x08A161B3u, 0x166543E8u, 0x1C26A221u,
    0x2E2807ABu, 0x246BE662u, 0x3AAFC439u, 0x30EC25F0u, 0x0727808Fu, 0x0D646146u,
    0x13A0431Du, 0x19E3A2D4u, 0x7C3709E3u, 0x7674E82Au, 0x68B0CA71u, 0x62F32BB8u,
    0x55388EC7u, 0x5F7B6F0Eu, 0x41BF4D55u, 0x4BFCAC9Cu, 0x32B60594u, 0x38F5E45Du,
    0x2631C606u, 0x2C7227CFu, 0x1BB982B0u, 0x11FA6379u, 0x0F3E4122u, 0x057DA0EBu,
    0x60A90BDCu, 0x6AEAEA15u, 0x742EC84Eu, 0x7E6D2987u, 0x49A68CF8u, 0x43E56D31u,
    0x5D214F6Au, 0x5762AEA3u, 0x171403D5u, 0x1D57E21Cu, 0x0393C047u, 0x09D0218Eu,
    0x3E1B84F1u, 0x34586538u, 0x2A9C4763u, 0x20DFA6AAu, 0x450B0D9Du, 0x4F48EC54u,
    0x518CCE0Fu, 0x5BCF2FC6u, 0x6C048AB9u, 0x66476B70u, 0x7883492Bu, 0x72C0A8E2u,
    0x0B8A01EAu, 0x01C9E023u, 0x1F0DC278u, 0x154E23B1u, 0x228586CEu, 0x28C66707u,
    0x3602455Cu, 0x3C41A495u, 0x59950FA2u, 0x53D6EE6Bu, 0x4D12CC30u, 0x47512DF9u,
    0x709A8886u, 0x7AD9694Fu, 0x641D4B14u, 0x6E5EAADDu,
};
inline uint32_t crcTicketTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class AnchorKindLinear : uint16_t {
    Draining = 0,
    Looping = 1,
    Resident = 4,
    Visible = 6,
    Pending = 16,
    Shared = 20,
    Locked = 7,
    Lost = 8,
    Sequenced = 9,
    Streaming = 10,
    Sleeping = 40,
    Awake = 11,
    Resolved = 24
};
inline const char* toString(AnchorKindLinear v) {
    switch (v) {
        case AnchorKindLinear::Draining: return "Draining";
        case AnchorKindLinear::Looping: return "Looping";
        case AnchorKindLinear::Resident: return "Resident";
        case AnchorKindLinear::Visible: return "Visible";
        case AnchorKindLinear::Pending: return "Pending";
        case AnchorKindLinear::Shared: return "Shared";
        case AnchorKindLinear::Locked: return "Locked";
        case AnchorKindLinear::Lost: return "Lost";
        case AnchorKindLinear::Sequenced: return "Sequenced";
        case AnchorKindLinear::Streaming: return "Streaming";
        case AnchorKindLinear::Sleeping: return "Sleeping";
        case AnchorKindLinear::Awake: return "Awake";
        case AnchorKindLinear::Resolved: return "Resolved";
    }
    return "?";
}

// TokenArena: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TokenArena {
public:
    explicit TokenArena(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4259912599301080741ull) >> 24) & mask_; }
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

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

} // namespace ath::core
