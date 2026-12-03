// src/net/replication/ticket_reader_0448.cpp
// ath engine 41.30-beta -- net/replication
#include <cstring>
#include <utility>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <thread>
#include <mutex>
#include <functional>
#include <cstddef>
#include <vector>
#include "ath/audio/tile_grid_0bf2.h"

namespace ath::net {

static constexpr const char* kBuild_0448 = "41.30-beta";

inline uint32_t hashNodeMixPacked(const void* data, size_t n, uint32_t seed = 0x3B667FE6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A54240Fu; k = (k << 15) | (k >> 17); k *= 0x17904699u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x592EB4EBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A54240Fu; t = (t << 15) | (t >> 17); t *= 0x17904699u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorActorShared: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct CursorActorShared {
    uint8_t weapon{};
    uint16_t state{};
    uint8_t seq{};
    uint64_t entityId{};
    uint16_t lod{};
};
class GlyphBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCursorActorShared(const CursorActorShared* base, const CursorActorShared* cur, size_t count, GlyphBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
    }
    w.flush();
    return changed;
}

// CursorTableSparse: reflected CRC table for polynomial 0x6545AC47.
static const uint32_t kCursorTableSparse[256] = {
    0x00000000u, 0x71E3EF37u, 0x294C86E1u, 0x58AF69D6u, 0x52990DC2u, 0x237AE2F5u,
    0x7BD58B23u, 0x0A366414u, 0x6FB9430Bu, 0x1E5AAC3Cu, 0x46F5C5EAu, 0x37162ADDu,
    0x3D204EC9u, 0x4CC3A1FEu, 0x146CC828u, 0x658F271Fu, 0x15F9DE99u, 0x641A31AEu,
    0x3CB55878u, 0x4D56B74Fu, 0x4760D35Bu, 0x36833C6Cu, 0x6E2C55BAu, 0x1FCFBA8Du,
    0x7A409D92u, 0x0BA372A5u, 0x530C1B73u, 0x22EFF444u, 0x28D99050u, 0x593A7F67u,
    0x019516B1u, 0x7076F986u, 0x2BF3BD32u, 0x5A105205u, 0x02BF3BD3u, 0x735CD4E4u,
    0x796AB0F0u, 0x08895FC7u, 0x50263611u, 0x21C5D926u, 0x444AFE39u, 0x35A9110Eu,
    0x6D0678D8u, 0x1CE597EFu, 0x16D3F3FBu, 0x67301CCCu, 0x3F9F751Au, 0x4E7C9A2Du,
    0x3E0A63ABu, 0x4FE98C9Cu, 0x1746E54Au, 0x66A50A7Du, 0x6C936E69u, 0x1D70815Eu,
    0x45DFE888u, 0x343C07BFu, 0x51B320A0u, 0x2050CF97u, 0x78FFA641u, 0x091C4976u,
    0x032A2D62u, 0x72C9C255u, 0x2A66AB83u, 0x5B8544B4u, 0x57E77A64u, 0x26049553u,
    0x7EABFC85u, 0x0F4813B2u, 0x057E77A6u, 0x749D9891u, 0x2C32F147u, 0x5DD11E70u,
    0x385E396Fu, 0x49BDD658u, 0x1112BF8Eu, 0x60F150B9u, 0x6AC734ADu, 0x1B24DB9Au,
    0x438BB24Cu, 0x32685D7Bu, 0x421EA4FDu, 0x33FD4BCAu, 0x6B52221Cu, 0x1AB1CD2Bu,
    0x1087A93Fu, 0x61644608u, 0x39CB2FDEu, 0x4828C0E9u, 0x2DA7E7F6u, 0x5C4408C1u,
    0x04EB6117u, 0x75088E20u, 0x7F3EEA34u, 0x0EDD0503u, 0x56726CD5u, 0x279183E2u,
    0x7C14C756u, 0x0DF72861u, 0x555841B7u, 0x24BBAE80u, 0x2E8DCA94u, 0x5F6E25A3u,
    0x07C14C75u, 0x7622A342u, 0x13AD845Du, 0x624E6B6Au, 0x3AE102BCu, 0x4B02ED8Bu,
    0x4134899Fu, 0x30D766A8u, 0x68780F7Eu, 0x199BE049u, 0x69ED19CFu, 0x180EF6F8u,
    0x40A19F2Eu, 0x31427019u, 0x3B74140Du, 0x4A97FB3Au, 0x123892ECu, 0x63DB7DDBu,
    0x06545AC4u, 0x77B7B5F3u, 0x2F18DC25u, 0x5EFB3312u, 0x54CD5706u, 0x252EB831u,
    0x7D81D1E7u, 0x0C623ED0u, 0x6545AC47u, 0x14A64370u, 0x4C092AA6u, 0x3DEAC591u,
    0x37DCA185u, 0x463F4EB2u, 0x1E902764u, 0x6F73C853u, 0x0AFCEF4Cu, 0x7B1F007Bu,
    0x23B069ADu, 0x5253869Au, 0x5865E28Eu, 0x29860DB9u, 0x7129646Fu, 0x00CA8B58u,
    0x70BC72DEu, 0x015F9DE9u, 0x59F0F43Fu, 0x28131B08u, 0x22257F1Cu, 0x53C6902Bu,
    0x0B69F9FDu, 0x7A8A16CAu, 0x1F0531D5u, 0x6EE6DEE2u, 0x3649B734u, 0x47AA5803u,
    0x4D9C3C17u, 0x3C7FD320u, 0x64D0BAF6u, 0x153355C1u, 0x4EB61175u, 0x3F55FE42u,
    0x67FA9794u, 0x161978A3u, 0x1C2F1CB7u, 0x6DCCF380u, 0x35639A56u, 0x44807561u,
    0x210F527Eu, 0x50ECBD49u, 0x0843D49Fu, 0x79A03BA8u, 0x73965FBCu, 0x0275B08Bu,
    0x5ADAD95Du, 0x2B39366Au, 0x5B4FCFECu, 0x2AAC20DBu, 0x7203490Du, 0x03E0A63Au,
    0x09D6C22Eu, 0x78352D19u, 0x209A44CFu, 0x5179ABF8u, 0x34F68CE7u, 0x451563D0u,
    0x1DBA0A06u, 0x6C59E531u, 0x666F8125u, 0x178C6E12u, 0x4F2307C4u, 0x3EC0E8F3u,
    0x32A2D623u, 0x43413914u, 0x1BEE50C2u, 0x6A0DBFF5u, 0x603BDBE1u, 0x11D834D6u,
    0x49775D00u, 0x3894B237u, 0x5D1B9528u, 0x2CF87A1Fu, 0x745713C9u, 0x05B4FCFEu,
    0x0F8298EAu, 0x7E6177DDu, 0x26CE1E0Bu, 0x572DF13Cu, 0x275B08BAu, 0x56B8E78Du,
    0x0E178E5Bu, 0x7FF4616Cu, 0x75C20578u, 0x0421EA4Fu, 0x5C8E8399u, 0x2D6D6CAEu,
    0x48E24BB1u, 0x3901A486u, 0x61AECD50u, 0x104D2267u, 0x1A7B4673u, 0x6B98A944u,
    0x3337C092u, 0x42D42FA5u, 0x19516B11u, 0x68B28426u, 0x301DEDF0u, 0x41FE02C7u,
    0x4BC866D3u, 0x3A2B89E4u, 0x6284E032u, 0x13670F05u, 0x76E8281Au, 0x070BC72Du,
    0x5FA4AEFBu, 0x2E4741CCu, 0x247125D8u, 0x5592CAEFu, 0x0D3DA339u, 0x7CDE4C0Eu,
    0x0CA8B588u, 0x7D4B5ABFu, 0x25E43369u, 0x5407DC5Eu, 0x5E31B84Au, 0x2FD2577Du,
    0x777D3EABu, 0x069ED19Cu, 0x6311F683u, 0x12F219B4u, 0x4A5D7062u, 0x3BBE9F55u,
    0x3188FB41u, 0x406B1476u, 0x18C47DA0u, 0x69279297u,
};
inline uint32_t crcCursorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkMixerShared: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ChunkMixerShared {
public:
    explicit ChunkMixerShared(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7076895828143138079ull) >> 27) & mask_; }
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

// InputRegistryStable: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class InputRegistryStable {
public:
    explicit InputRegistryStable(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7844378838198246411ull) >> 40) & mask_; }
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

// ReplicaActorMt: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaActorMt {
    uint16_t team{};
    uint32_t armor{};
    uint32_t mask{};
    uint32_t score{};
    uint32_t seq{};
};
class TicketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaActorMt(const ReplicaActorMt* base, const ReplicaActorMt* cur, size_t count, TicketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
