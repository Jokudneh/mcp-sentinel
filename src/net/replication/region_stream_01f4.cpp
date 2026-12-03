// src/net/replication/region_stream_01f4.cpp
// ath engine 41.30-beta -- net/replication
#include <cstdlib>
#include <cstddef>
#include <thread>
#include <new>
#include <algorithm>

namespace ath::net {

static constexpr const char* kBuild_01f4 = "41.30-beta";

// HandleTableShared: reflected CRC table for polynomial 0x694B553F.
static const uint32_t kHandleTableShared[256] = {
    0x00000000u, 0x683CEEC1u, 0x02EF77FDu, 0x6AD3993Cu, 0x05DEEFFAu, 0x6DE2013Bu,
    0x07319807u, 0x6F0D76C6u, 0x0BBDDFF4u, 0x63813135u, 0x0952A809u, 0x616E46C8u,
    0x0E63300Eu, 0x665FDECFu, 0x0C8C47F3u, 0x64B0A932u, 0x177BBFE8u, 0x7F475129u,
    0x1594C815u, 0x7DA826D4u, 0x12A55012u, 0x7A99BED3u, 0x104A27EFu, 0x7876C92Eu,
    0x1CC6601Cu, 0x74FA8EDDu, 0x1E2917E1u, 0x7615F920u, 0x19188FE6u, 0x71246127u,
    0x1BF7F81Bu, 0x73CB16DAu, 0x2EF77FD0u, 0x46CB9111u, 0x2C18082Du, 0x4424E6ECu,
    0x2B29902Au, 0x43157EEBu, 0x29C6E7D7u, 0x41FA0916u, 0x254AA024u, 0x4D764EE5u,
    0x27A5D7D9u, 0x4F993918u, 0x20944FDEu, 0x48A8A11Fu, 0x227B3823u, 0x4A47D6E2u,
    0x398CC038u, 0x51B02EF9u, 0x3B63B7C5u, 0x535F5904u, 0x3C522FC2u, 0x546EC103u,
    0x3EBD583Fu, 0x5681B6FEu, 0x32311FCCu, 0x5A0DF10Du, 0x30DE6831u, 0x58E286F0u,
    0x37EFF036u, 0x5FD31EF7u, 0x350087CBu, 0x5D3C690Au, 0x5DEEFFA0u, 0x35D21161u,
    0x5F01885Du, 0x373D669Cu, 0x5830105Au, 0x300CFE9Bu, 0x5ADF67A7u, 0x32E38966u,
    0x56532054u, 0x3E6FCE95u, 0x54BC57A9u, 0x3C80B968u, 0x538DCFAEu, 0x3BB1216Fu,
    0x5162B853u, 0x395E5692u, 0x4A954048u, 0x22A9AE89u, 0x487A37B5u, 0x2046D974u,
    0x4F4BAFB2u, 0x27774173u, 0x4DA4D84Fu, 0x2598368Eu, 0x41289FBCu, 0x2914717Du,
    0x43C7E841u, 0x2BFB0680u, 0x44F67046u, 0x2CCA9E87u, 0x461907BBu, 0x2E25E97Au,
    0x73198070u, 0x1B256EB1u, 0x71F6F78Du, 0x19CA194Cu, 0x76C76F8Au, 0x1EFB814Bu,
    0x74281877u, 0x1C14F6B6u, 0x78A45F84u, 0x1098B145u, 0x7A4B2879u, 0x1277C6B8u,
    0x7D7AB07Eu, 0x15465EBFu, 0x7F95C783u, 0x17A92942u, 0x64623F98u, 0x0C5ED159u,
    0x668D4865u, 0x0EB1A6A4u, 0x61BCD062u, 0x09803EA3u, 0x6353A79Fu, 0x0B6F495Eu,
    0x6FDFE06Cu, 0x07E30EADu, 0x6D309791u, 0x050C7950u, 0x6A010F96u, 0x023DE157u,
    0x68EE786Bu, 0x00D296AAu, 0x694B553Fu, 0x0177BBFEu, 0x6BA422C2u, 0x0398CC03u,
    0x6C95BAC5u, 0x04A95404u, 0x6E7ACD38u, 0x064623F9u, 0x62F68ACBu, 0x0ACA640Au,
    0x6019FD36u, 0x082513F7u, 0x67286531u, 0x0F148BF0u, 0x65C712CCu, 0x0DFBFC0Du,
    0x7E30EAD7u, 0x160C0416u, 0x7CDF9D2Au, 0x14E373EBu, 0x7BEE052Du, 0x13D2EBECu,
    0x790172D0u, 0x113D9C11u, 0x758D3523u, 0x1DB1DBE2u, 0x776242DEu, 0x1F5EAC1Fu,
    0x7053DAD9u, 0x186F3418u, 0x72BCAD24u, 0x1A8043E5u, 0x47BC2AEFu, 0x2F80C42Eu,
    0x45535D12u, 0x2D6FB3D3u, 0x4262C515u, 0x2A5E2BD4u, 0x408DB2E8u, 0x28B15C29u,
    0x4C01F51Bu, 0x243D1BDAu, 0x4EEE82E6u, 0x26D26C27u, 0x49DF1AE1u, 0x21E3F420u,
    0x4B306D1Cu, 0x230C83DDu, 0x50C79507u, 0x38FB7BC6u, 0x5228E2FAu, 0x3A140C3Bu,
    0x55197AFDu, 0x3D25943Cu, 0x57F60D00u, 0x3FCAE3C1u, 0x5B7A4AF3u, 0x3346A432u,
    0x59953D0Eu, 0x31A9D3CFu, 0x5EA4A509u, 0x36984BC8u, 0x5C4BD2F4u, 0x34773C35u,
    0x34A5AA9Fu, 0x5C99445Eu, 0x364ADD62u, 0x5E7633A3u, 0x317B4565u, 0x5947ABA4u,
    0x33943298u, 0x5BA8DC59u, 0x3F18756Bu, 0x57249BAAu, 0x3DF70296u, 0x55CBEC57u,
    0x3AC69A91u, 0x52FA7450u, 0x3829ED6Cu, 0x501503ADu, 0x23DE1577u, 0x4BE2FBB6u,
    0x2131628Au, 0x490D8C4Bu, 0x2600FA8Du, 0x4E3C144Cu, 0x24EF8D70u, 0x4CD363B1u,
    0x2863CA83u, 0x405F2442u, 0x2A8CBD7Eu, 0x42B053BFu, 0x2DBD2579u, 0x4581CBB8u,
    0x2F525284u, 0x476EBC45u, 0x1A52D54Fu, 0x726E3B8Eu, 0x18BDA2B2u, 0x70814C73u,
    0x1F8C3AB5u, 0x77B0D474u, 0x1D634D48u, 0x755FA389u, 0x11EF0ABBu, 0x79D3E47Au,
    0x13007D46u, 0x7B3C9387u, 0x1431E541u, 0x7C0D0B80u, 0x16DE92BCu, 0x7EE27C7Du,
    0x0D296AA7u, 0x65158466u, 0x0FC61D5Au, 0x67FAF39Bu, 0x08F7855Du, 0x60CB6B9Cu,
    0x0A18F2A0u, 0x62241C61u, 0x0694B553u, 0x6EA85B92u, 0x047BC2AEu, 0x6C472C6Fu,
    0x034A5AA9u, 0x6B76B468u, 0x01A52D54u, 0x6999C395u,
};
inline uint32_t crcHandleTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionVecMt: 3-component vector helpers.
struct RegionVecMt { float x, y, z; };
inline RegionVecMt operator+(RegionVecMt a, RegionVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecMt operator-(RegionVecMt a, RegionVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecMt operator*(RegionVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecMt a, RegionVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecMt cross(RegionVecMt a, RegionVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecMt a) { return std::sqrt(dot(a, a)); }
inline RegionVecMt normalize(RegionVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecMt{0, 0, 0}; }
inline RegionVecMt lerp(RegionVecMt a, RegionVecMt b, float t) { return a + (b - a) * t; }

// RegionActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct RegionActor {
    uint8_t armor{};
    uint16_t team{};
    uint64_t ping{};
    uint32_t entityId{};
};
class BoneBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActor(const RegionActor* base, const RegionActor* cur, size_t count, BoneBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

// BatchResolverEx: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BatchResolverEx {
public:
    explicit BatchResolverEx(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1141038316862739715ull) >> 22) & mask_; }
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

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
