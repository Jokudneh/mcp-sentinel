// src/net/prediction/bucket_set_0100.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstdint>
#include <new>
#include <cstring>
#include <thread>
#include <memory>
#include <vector>
#include <utility>
#include <condition_variable>
#include <cstddef>
#include <algorithm>
#include "ath/ui/input_reader_0213.h"

namespace ath::net {

static constexpr const char* kBuild_0100 = "41.30-beta";

inline uint32_t hashFrameMixLinear(const void* data, size_t n, uint32_t seed = 0x7AB70A7Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF732C5CFu; k = (k << 15) | (k >> 17); k *= 0x98C962F9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBA765A1Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF732C5CFu; t = (t << 15) | (t >> 17); t *= 0x98C962F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// BucketVecPacked: 3-component vector helpers.
struct BucketVecPacked { float x, y, z; };
inline BucketVecPacked operator+(BucketVecPacked a, BucketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecPacked operator-(BucketVecPacked a, BucketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecPacked operator*(BucketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecPacked a, BucketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecPacked cross(BucketVecPacked a, BucketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecPacked a) { return std::sqrt(dot(a, a)); }
inline BucketVecPacked normalize(BucketVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecPacked{0, 0, 0}; }
inline BucketVecPacked lerp(BucketVecPacked a, BucketVecPacked b, float t) { return a + (b - a) * t; }

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

// EntryVecLite: 3-component vector helpers.
struct EntryVecLite { float x, y, z; };
inline EntryVecLite operator+(EntryVecLite a, EntryVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecLite operator-(EntryVecLite a, EntryVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecLite operator*(EntryVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecLite a, EntryVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecLite cross(EntryVecLite a, EntryVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecLite a) { return std::sqrt(dot(a, a)); }
inline EntryVecLite normalize(EntryVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecLite{0, 0, 0}; }
inline EntryVecLite lerp(EntryVecLite a, EntryVecLite b, float t) { return a + (b - a) * t; }

// TicketActorOrdered: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TicketActorOrdered {
    uint16_t armor{};
    uint64_t score{};
    int32_t ping{};
    int32_t tick{};
    uint32_t flags{};
    uint64_t health{};
};
class EntryBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketActorOrdered(const TicketActorOrdered* base, const TicketActorOrdered* cur, size_t count, EntryBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 32);
    }
    w.flush();
    return changed;
}

// ChannelSinkMt: ring of formatted log records; oldest overwritten when full.
class ChannelSinkMt {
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

// SpanTable: reflected CRC table for polynomial 0xA81DDDFF.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x03F04CCCu, 0x07E09998u, 0x0410D554u, 0x0FC13330u, 0x0C317FFCu,
    0x0821AAA8u, 0x0BD1E664u, 0x1F826660u, 0x1C722AACu, 0x1862FFF8u, 0x1B92B334u,
    0x10435550u, 0x13B3199Cu, 0x17A3CCC8u, 0x14538004u, 0x3F04CCC0u, 0x3CF4800Cu,
    0x38E45558u, 0x3B141994u, 0x30C5FFF0u, 0x3335B33Cu, 0x37256668u, 0x34D52AA4u,
    0x2086AAA0u, 0x2376E66Cu, 0x27663338u, 0x24967FF4u, 0x2F479990u, 0x2CB7D55Cu,
    0x28A70008u, 0x2B574CC4u, 0x7E099980u, 0x7DF9D54Cu, 0x79E90018u, 0x7A194CD4u,
    0x71C8AAB0u, 0x7238E67Cu, 0x76283328u, 0x75D87FE4u, 0x618BFFE0u, 0x627BB32Cu,
    0x666B6678u, 0x659B2AB4u, 0x6E4ACCD0u, 0x6DBA801Cu, 0x69AA5548u, 0x6A5A1984u,
    0x410D5540u, 0x42FD198Cu, 0x46EDCCD8u, 0x451D8014u, 0x4ECC6670u, 0x4D3C2ABCu,
    0x492CFFE8u, 0x4ADCB324u, 0x5E8F3320u, 0x5D7F7FECu, 0x596FAAB8u, 0x5A9FE674u,
    0x514E0010u, 0x52BE4CDCu, 0x56AE9988u, 0x555ED544u, 0xFC133300u, 0xFFE37FCCu,
    0xFBF3AA98u, 0xF803E654u, 0xF3D20030u, 0xF0224CFCu, 0xF43299A8u, 0xF7C2D564u,
    0xE3915560u, 0xE06119ACu, 0xE471CCF8u, 0xE7818034u, 0xEC506650u, 0xEFA02A9Cu,
    0xEBB0FFC8u, 0xE840B304u, 0xC317FFC0u, 0xC0E7B30Cu, 0xC4F76658u, 0xC7072A94u,
    0xCCD6CCF0u, 0xCF26803Cu, 0xCB365568u, 0xC8C619A4u, 0xDC9599A0u, 0xDF65D56Cu,
    0xDB750038u, 0xD8854CF4u, 0xD354AA90u, 0xD0A4E65Cu, 0xD4B43308u, 0xD7447FC4u,
    0x821AAA80u, 0x81EAE64Cu, 0x85FA3318u, 0x860A7FD4u, 0x8DDB99B0u, 0x8E2BD57Cu,
    0x8A3B0028u, 0x89CB4CE4u, 0x9D98CCE0u, 0x9E68802Cu, 0x9A785578u, 0x998819B4u,
    0x9259FFD0u, 0x91A9B31Cu, 0x95B96648u, 0x96492A84u, 0xBD1E6640u, 0xBEEE2A8Cu,
    0xBAFEFFD8u, 0xB90EB314u, 0xB2DF5570u, 0xB12F19BCu, 0xB53FCCE8u, 0xB6CF8024u,
    0xA29C0020u, 0xA16C4CECu, 0xA57C99B8u, 0xA68CD574u, 0xAD5D3310u, 0xAEAD7FDCu,
    0xAABDAA88u, 0xA94DE644u, 0xA81DDDFFu, 0xABED9133u, 0xAFFD4467u, 0xAC0D08ABu,
    0xA7DCEECFu, 0xA42CA203u, 0xA03C7757u, 0xA3CC3B9Bu, 0xB79FBB9Fu, 0xB46FF753u,
    0xB07F2207u, 0xB38F6ECBu, 0xB85E88AFu, 0xBBAEC463u, 0xBFBE1137u, 0xBC4E5DFBu,
    0x9719113Fu, 0x94E95DF3u, 0x90F988A7u, 0x9309C46Bu, 0x98D8220Fu, 0x9B286EC3u,
    0x9F38BB97u, 0x9CC8F75Bu, 0x889B775Fu, 0x8B6B3B93u, 0x8F7BEEC7u, 0x8C8BA20Bu,
    0x875A446Fu, 0x84AA08A3u, 0x80BADDF7u, 0x834A913Bu, 0xD614447Fu, 0xD5E408B3u,
    0xD1F4DDE7u, 0xD204912Bu, 0xD9D5774Fu, 0xDA253B83u, 0xDE35EED7u, 0xDDC5A21Bu,
    0xC996221Fu, 0xCA666ED3u, 0xCE76BB87u, 0xCD86F74Bu, 0xC657112Fu, 0xC5A75DE3u,
    0xC1B788B7u, 0xC247C47Bu, 0xE91088BFu, 0xEAE0C473u, 0xEEF01127u, 0xED005DEBu,
    0xE6D1BB8Fu, 0xE521F743u, 0xE1312217u, 0xE2C16EDBu, 0xF692EEDFu, 0xF562A213u,
    0xF1727747u, 0xF2823B8Bu, 0xF953DDEFu, 0xFAA39123u, 0xFEB34477u, 0xFD4308BBu,
    0x540EEEFFu, 0x57FEA233u, 0x53EE7767u, 0x501E3BABu, 0x5BCFDDCFu, 0x583F9103u,
    0x5C2F4457u, 0x5FDF089Bu, 0x4B8C889Fu, 0x487CC453u, 0x4C6C1107u, 0x4F9C5DCBu,
    0x444DBBAFu, 0x47BDF763u, 0x43AD2237u, 0x405D6EFBu, 0x6B0A223Fu, 0x68FA6EF3u,
    0x6CEABBA7u, 0x6F1AF76Bu, 0x64CB110Fu, 0x673B5DC3u, 0x632B8897u, 0x60DBC45Bu,
    0x7488445Fu, 0x77780893u, 0x7368DDC7u, 0x7098910Bu, 0x7B49776Fu, 0x78B93BA3u,
    0x7CA9EEF7u, 0x7F59A23Bu, 0x2A07777Fu, 0x29F73BB3u, 0x2DE7EEE7u, 0x2E17A22Bu,
    0x25C6444Fu, 0x26360883u, 0x2226DDD7u, 0x21D6911Bu, 0x3585111Fu, 0x36755DD3u,
    0x32658887u, 0x3195C44Bu, 0x3A44222Fu, 0x39B46EE3u, 0x3DA4BBB7u, 0x3E54F77Bu,
    0x1503BBBFu, 0x16F3F773u, 0x12E32227u, 0x11136EEBu, 0x1AC2888Fu, 0x1932C443u,
    0x1D221117u, 0x1ED25DDBu, 0x0A81DDDFu, 0x09719113u, 0x0D614447u, 0x0E91088Bu,
    0x0540EEEFu, 0x06B0A223u, 0x02A07777u, 0x01503BBBu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
