// src/render/resources/glyph_stream_068b.inl
// ath engine 41.30-beta -- render/resources
#include <functional>
#include <thread>
#include <memory>
#include <algorithm>
#include <cstring>
#include <string>
#include <cstddef>
#include <mutex>
#include <vector>
#include <condition_variable>
#include "ath/render/glyph_stream_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_068b = "41.30-beta";

enum class SpanKindLocal : uint16_t {
    Late = 0,
    Sensor = 2,
    Authoritative = 4,
    Evicted = 3,
    Faded = 16,
    Ordered = 10,
    Pending = 6,
    Idle = 14,
    Acked = 8,
    Clean = 9,
    Active = 11,
    Interpolated = 12,
    Occluded = 13,
    Open = 26,
    Reliable = 15,
    None = 60,
    Shared = 17,
    Closed = 34,
    Corrected = 18,
    Locked = 19,
    Sequenced = 40,
    Resolved = 21,
    Muted = 22,
    Duplicate = 46,
    Dirty = 24,
    Kinematic = 100,
    Streaming = 104,
    Ducked = 27,
    Draining = 112
};
inline const char* toString(SpanKindLocal v) {
    switch (v) {
        case SpanKindLocal::Late: return "Late";
        case SpanKindLocal::Sensor: return "Sensor";
        case SpanKindLocal::Authoritative: return "Authoritative";
        case SpanKindLocal::Evicted: return "Evicted";
        case SpanKindLocal::Faded: return "Faded";
        case SpanKindLocal::Ordered: return "Ordered";
        case SpanKindLocal::Pending: return "Pending";
        case SpanKindLocal::Idle: return "Idle";
        case SpanKindLocal::Acked: return "Acked";
        case SpanKindLocal::Clean: return "Clean";
        case SpanKindLocal::Active: return "Active";
        case SpanKindLocal::Interpolated: return "Interpolated";
        case SpanKindLocal::Occluded: return "Occluded";
        case SpanKindLocal::Open: return "Open";
        case SpanKindLocal::Reliable: return "Reliable";
        case SpanKindLocal::None: return "None";
        case SpanKindLocal::Shared: return "Shared";
        case SpanKindLocal::Closed: return "Closed";
        case SpanKindLocal::Corrected: return "Corrected";
        case SpanKindLocal::Locked: return "Locked";
        case SpanKindLocal::Sequenced: return "Sequenced";
        case SpanKindLocal::Resolved: return "Resolved";
        case SpanKindLocal::Muted: return "Muted";
        case SpanKindLocal::Duplicate: return "Duplicate";
        case SpanKindLocal::Dirty: return "Dirty";
        case SpanKindLocal::Kinematic: return "Kinematic";
        case SpanKindLocal::Streaming: return "Streaming";
        case SpanKindLocal::Ducked: return "Ducked";
        case SpanKindLocal::Draining: return "Draining";
    }
    return "?";
}

// BucketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BucketRegistry {
public:
    HandleBucketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x80DF083Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA2B46597u; k = (k << 16) | (k >> 16); k *= 0x13CAA8E5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6F495160u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA2B46597u; t = (t << 16) | (t >> 16); t *= 0x13CAA8E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardMode : uint16_t {
    Culled = 0,
    Trigger = 2,
    Unique = 3,
    Muted = 4,
    Lost = 16,
    Faded = 20,
    Retired = 6,
    Acked = 7,
    Corrected = 8,
    None = 18,
    Open = 40,
    Dynamic = 11,
    Ready = 48,
    Staged = 13,
    Sleeping = 14,
    Streaming = 15
};
inline const char* toString(ShardMode v) {
    switch (v) {
        case ShardMode::Culled: return "Culled";
        case ShardMode::Trigger: return "Trigger";
        case ShardMode::Unique: return "Unique";
        case ShardMode::Muted: return "Muted";
        case ShardMode::Lost: return "Lost";
        case ShardMode::Faded: return "Faded";
        case ShardMode::Retired: return "Retired";
        case ShardMode::Acked: return "Acked";
        case ShardMode::Corrected: return "Corrected";
        case ShardMode::None: return "None";
        case ShardMode::Open: return "Open";
        case ShardMode::Dynamic: return "Dynamic";
        case ShardMode::Ready: return "Ready";
        case ShardMode::Staged: return "Staged";
        case ShardMode::Sleeping: return "Sleeping";
        case ShardMode::Streaming: return "Streaming";
    }
    return "?";
}

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// IslandTable: reflected CRC table for polynomial 0xF048042B.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x85493664u, 0xEA02649Fu, 0x6F4B52FBu, 0x3494C169u, 0xB1DDF70Du,
    0xDE96A5F6u, 0x5BDF9392u, 0x692982D2u, 0xEC60B4B6u, 0x832BE64Du, 0x0662D029u,
    0x5DBD43BBu, 0xD8F475DFu, 0xB7BF2724u, 0x32F61140u, 0xD25305A4u, 0x571A33C0u,
    0x3851613Bu, 0xBD18575Fu, 0xE6C7C4CDu, 0x638EF2A9u, 0x0CC5A052u, 0x898C9636u,
    0xBB7A8776u, 0x3E33B112u, 0x5178E3E9u, 0xD431D58Du, 0x8FEE461Fu, 0x0AA7707Bu,
    0x65EC2280u, 0xE0A514E4u, 0x4436031Fu, 0xC17F357Bu, 0xAE346780u, 0x2B7D51E4u,
    0x70A2C276u, 0xF5EBF412u, 0x9AA0A6E9u, 0x1FE9908Du, 0x2D1F81CDu, 0xA856B7A9u,
    0xC71DE552u, 0x4254D336u, 0x198B40A4u, 0x9CC276C0u, 0xF389243Bu, 0x76C0125Fu,
    0x966506BBu, 0x132C30DFu, 0x7C676224u, 0xF92E5440u, 0xA2F1C7D2u, 0x27B8F1B6u,
    0x48F3A34Du, 0xCDBA9529u, 0xFF4C8469u, 0x7A05B20Du, 0x154EE0F6u, 0x9007D692u,
    0xCBD84500u, 0x4E917364u, 0x21DA219Fu, 0xA49317FBu, 0x886C063Eu, 0x0D25305Au,
    0x626E62A1u, 0xE72754C5u, 0xBCF8C757u, 0x39B1F133u, 0x56FAA3C8u, 0xD3B395ACu,
    0xE14584ECu, 0x640CB288u, 0x0B47E073u, 0x8E0ED617u, 0xD5D14585u, 0x509873E1u,
    0x3FD3211Au, 0xBA9A177Eu, 0x5A3F039Au, 0xDF7635FEu, 0xB03D6705u, 0x35745161u,
    0x6EABC2F3u, 0xEBE2F497u, 0x84A9A66Cu, 0x01E09008u, 0x33168148u, 0xB65FB72Cu,
    0xD914E5D7u, 0x5C5DD3B3u, 0x07824021u, 0x82CB7645u, 0xED8024BEu, 0x68C912DAu,
    0xCC5A0521u, 0x49133345u, 0x265861BEu, 0xA31157DAu, 0xF8CEC448u, 0x7D87F22Cu,
    0x12CCA0D7u, 0x978596B3u, 0xA57387F3u, 0x203AB197u, 0x4F71E36Cu, 0xCA38D508u,
    0x91E7469Au, 0x14AE70FEu, 0x7BE52205u, 0xFEAC1461u, 0x1E090085u, 0x9B4036E1u,
    0xF40B641Au, 0x7142527Eu, 0x2A9DC1ECu, 0xAFD4F788u, 0xC09FA573u, 0x45D69317u,
    0x77208257u, 0xF269B433u, 0x9D22E6C8u, 0x186BD0ACu, 0x43B4433Eu, 0xC6FD755Au,
    0xA9B627A1u, 0x2CFF11C5u, 0xF048042Bu, 0x7501324Fu, 0x1A4A60B4u, 0x9F0356D0u,
    0xC4DCC542u, 0x4195F326u, 0x2EDEA1DDu, 0xAB9797B9u, 0x996186F9u, 0x1C28B09Du,
    0x7363E266u, 0xF62AD402u, 0xADF54790u, 0x28BC71F4u, 0x47F7230Fu, 0xC2BE156Bu,
    0x221B018Fu, 0xA75237EBu, 0xC8196510u, 0x4D505374u, 0x168FC0E6u, 0x93C6F682u,
    0xFC8DA479u, 0x79C4921Du, 0x4B32835Du, 0xCE7BB539u, 0xA130E7C2u, 0x2479D1A6u,
    0x7FA64234u, 0xFAEF7450u, 0x95A426ABu, 0x10ED10CFu, 0xB47E0734u, 0x31373150u,
    0x5E7C63ABu, 0xDB3555CFu, 0x80EAC65Du, 0x05A3F039u, 0x6AE8A2C2u, 0xEFA194A6u,
    0xDD5785E6u, 0x581EB382u, 0x3755E179u, 0xB21CD71Du, 0xE9C3448Fu, 0x6C8A72EBu,
    0x03C12010u, 0x86881674u, 0x662D0290u, 0xE36434F4u, 0x8C2F660Fu, 0x0966506Bu,
    0x52B9C3F9u, 0xD7F0F59Du, 0xB8BBA766u, 0x3DF29102u, 0x0F048042u, 0x8A4DB626u,
    0xE506E4DDu, 0x604FD2B9u, 0x3B90412Bu, 0xBED9774Fu, 0xD19225B4u, 0x54DB13D0u,
    0x78240215u, 0xFD6D3471u, 0x9226668Au, 0x176F50EEu, 0x4CB0C37Cu, 0xC9F9F518u,
    0xA6B2A7E3u, 0x23FB9187u, 0x110D80C7u, 0x9444B6A3u, 0xFB0FE458u, 0x7E46D23Cu,
    0x259941AEu, 0xA0D077CAu, 0xCF9B2531u, 0x4AD21355u, 0xAA7707B1u, 0x2F3E31D5u,
    0x4075632Eu, 0xC53C554Au, 0x9EE3C6D8u, 0x1BAAF0BCu, 0x74E1A247u, 0xF1A89423u,
    0xC35E8563u, 0x4617B307u, 0x295CE1FCu, 0xAC15D798u, 0xF7CA440Au, 0x7283726Eu,
    0x1DC82095u, 0x988116F1u, 0x3C12010Au, 0xB95B376Eu, 0xD6106595u, 0x535953F1u,
    0x0886C063u, 0x8DCFF607u, 0xE284A4FCu, 0x67CD9298u, 0x553B83D8u, 0xD072B5BCu,
    0xBF39E747u, 0x3A70D123u, 0x61AF42B1u, 0xE4E674D5u, 0x8BAD262Eu, 0x0EE4104Au,
    0xEE4104AEu, 0x6B0832CAu, 0x04436031u, 0x810A5655u, 0xDAD5C5C7u, 0x5F9CF3A3u,
    0x30D7A158u, 0xB59E973Cu, 0x8768867Cu, 0x0221B018u, 0x6D6AE2E3u, 0xE823D487u,
    0xB3FC4715u, 0x36B57171u, 0x59FE238Au, 0xDCB715EEu,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryOrdered { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class HandleRegistryOrdered {
public:
    HandleHandleRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryOrdered h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class BatchStateStable : uint16_t {
    Resolved = 0,
    None = 1,
    Static = 2,
    Staged = 3,
    Unique = 16,
    Shared = 20,
    Reliable = 6,
    Sequenced = 7,
    Acked = 17,
    Occluded = 9,
    Active = 21,
    Culled = 11,
    Trigger = 12,
    Sleeping = 13,
    Ready = 56,
    Looping = 15,
    Visible = 18,
    Queued = 34,
    Duplicate = 72,
    Interpolated = 19,
    Open = 22
};
inline const char* toString(BatchStateStable v) {
    switch (v) {
        case BatchStateStable::Resolved: return "Resolved";
        case BatchStateStable::None: return "None";
        case BatchStateStable::Static: return "Static";
        case BatchStateStable::Staged: return "Staged";
        case BatchStateStable::Unique: return "Unique";
        case BatchStateStable::Shared: return "Shared";
        case BatchStateStable::Reliable: return "Reliable";
        case BatchStateStable::Sequenced: return "Sequenced";
        case BatchStateStable::Acked: return "Acked";
        case BatchStateStable::Occluded: return "Occluded";
        case BatchStateStable::Active: return "Active";
        case BatchStateStable::Culled: return "Culled";
        case BatchStateStable::Trigger: return "Trigger";
        case BatchStateStable::Sleeping: return "Sleeping";
        case BatchStateStable::Ready: return "Ready";
        case BatchStateStable::Looping: return "Looping";
        case BatchStateStable::Visible: return "Visible";
        case BatchStateStable::Queued: return "Queued";
        case BatchStateStable::Duplicate: return "Duplicate";
        case BatchStateStable::Interpolated: return "Interpolated";
        case BatchStateStable::Open: return "Open";
    }
    return "?";
}

// GlyphSinkSparse: ring of formatted log records; oldest overwritten when full.
class GlyphSinkSparse {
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

enum class TileMode : uint16_t {
    Active = 0,
    Occluded = 1,
    Resident = 2,
    Reliable = 6,
    Stalled = 16,
    Dirty = 5,
    Kinematic = 24,
    Authoritative = 7,
    Late = 8,
    Sequenced = 36,
    Culled = 40,
    Predicted = 44,
    Streaming = 25,
    Muted = 13,
    Dynamic = 14,
    Sleeping = 15,
    OneShot = 32,
    Draining = 68,
    Clean = 18,
    Unreliable = 38
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Active: return "Active";
        case TileMode::Occluded: return "Occluded";
        case TileMode::Resident: return "Resident";
        case TileMode::Reliable: return "Reliable";
        case TileMode::Stalled: return "Stalled";
        case TileMode::Dirty: return "Dirty";
        case TileMode::Kinematic: return "Kinematic";
        case TileMode::Authoritative: return "Authoritative";
        case TileMode::Late: return "Late";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Culled: return "Culled";
        case TileMode::Predicted: return "Predicted";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Muted: return "Muted";
        case TileMode::Dynamic: return "Dynamic";
        case TileMode::Sleeping: return "Sleeping";
        case TileMode::OneShot: return "OneShot";
        case TileMode::Draining: return "Draining";
        case TileMode::Clean: return "Clean";
        case TileMode::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashInputMixPacked(const void* data, size_t n, uint32_t seed = 0xD9E05FEBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60E6FD07u; k = (k << 11) | (k >> 21); k *= 0xC9FDE911u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAB051049u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60E6FD07u; t = (t << 11) | (t >> 21); t *= 0xC9FDE911u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// ReplicaVecSparse: 3-component vector helpers.
struct ReplicaVecSparse { float x, y, z; };
inline ReplicaVecSparse operator+(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecSparse operator-(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecSparse operator*(ReplicaVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecSparse a, ReplicaVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecSparse cross(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecSparse a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecSparse normalize(ReplicaVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecSparse{0, 0, 0}; }
inline ReplicaVecSparse lerp(ReplicaVecSparse a, ReplicaVecSparse b, float t) { return a + (b - a) * t; }

// ChunkTable: reflected CRC table for polynomial 0x412FBD7F.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x0186E18Fu, 0x030DC31Eu, 0x028B2291u, 0x061B863Cu, 0x079D67B3u,
    0x05164522u, 0x0490A4ADu, 0x0C370C78u, 0x0DB1EDF7u, 0x0F3ACF66u, 0x0EBC2EE9u,
    0x0A2C8A44u, 0x0BAA6BCBu, 0x0921495Au, 0x08A7A8D5u, 0x186E18F0u, 0x19E8F97Fu,
    0x1B63DBEEu, 0x1AE53A61u, 0x1E759ECCu, 0x1FF37F43u, 0x1D785DD2u, 0x1CFEBC5Du,
    0x14591488u, 0x15DFF507u, 0x1754D796u, 0x16D23619u, 0x124292B4u, 0x13C4733Bu,
    0x114F51AAu, 0x10C9B025u, 0x30DC31E0u, 0x315AD06Fu, 0x33D1F2FEu, 0x32571371u,
    0x36C7B7DCu, 0x37415653u, 0x35CA74C2u, 0x344C954Du, 0x3CEB3D98u, 0x3D6DDC17u,
    0x3FE6FE86u, 0x3E601F09u, 0x3AF0BBA4u, 0x3B765A2Bu, 0x39FD78BAu, 0x387B9935u,
    0x28B22910u, 0x2934C89Fu, 0x2BBFEA0Eu, 0x2A390B81u, 0x2EA9AF2Cu, 0x2F2F4EA3u,
    0x2DA46C32u, 0x2C228DBDu, 0x24852568u, 0x2503C4E7u, 0x2788E676u, 0x260E07F9u,
    0x229EA354u, 0x231842DBu, 0x2193604Au, 0x201581C5u, 0x61B863C0u, 0x603E824Fu,
    0x62B5A0DEu, 0x63334151u, 0x67A3E5FCu, 0x66250473u, 0x64AE26E2u, 0x6528C76Du,
    0x6D8F6FB8u, 0x6C098E37u, 0x6E82ACA6u, 0x6F044D29u, 0x6B94E984u, 0x6A12080Bu,
    0x68992A9Au, 0x691FCB15u, 0x79D67B30u, 0x78509ABFu, 0x7ADBB82Eu, 0x7B5D59A1u,
    0x7FCDFD0Cu, 0x7E4B1C83u, 0x7CC03E12u, 0x7D46DF9Du, 0x75E17748u, 0x746796C7u,
    0x76ECB456u, 0x776A55D9u, 0x73FAF174u, 0x727C10FBu, 0x70F7326Au, 0x7171D3E5u,
    0x51645220u, 0x50E2B3AFu, 0x5269913Eu, 0x53EF70B1u, 0x577FD41Cu, 0x56F93593u,
    0x54721702u, 0x55F4F68Du, 0x5D535E58u, 0x5CD5BFD7u, 0x5E5E9D46u, 0x5FD87CC9u,
    0x5B48D864u, 0x5ACE39EBu, 0x58451B7Au, 0x59C3FAF5u, 0x490A4AD0u, 0x488CAB5Fu,
    0x4A0789CEu, 0x4B816841u, 0x4F11CCECu, 0x4E972D63u, 0x4C1C0FF2u, 0x4D9AEE7Du,
    0x453D46A8u, 0x44BBA727u, 0x463085B6u, 0x47B66439u, 0x4326C094u, 0x42A0211Bu,
    0x402B038Au, 0x41ADE205u, 0x412FBD7Fu, 0x40A95CF0u, 0x42227E61u, 0x43A49FEEu,
    0x47343B43u, 0x46B2DACCu, 0x4439F85Du, 0x45BF19D2u, 0x4D18B107u, 0x4C9E5088u,
    0x4E157219u, 0x4F939396u, 0x4B03373Bu, 0x4A85D6B4u, 0x480EF425u, 0x498815AAu,
    0x5941A58Fu, 0x58C74400u, 0x5A4C6691u, 0x5BCA871Eu, 0x5F5A23B3u, 0x5EDCC23Cu,
    0x5C57E0ADu, 0x5DD10122u, 0x5576A9F7u, 0x54F04878u, 0x567B6AE9u, 0x57FD8B66u,
    0x536D2FCBu, 0x52EBCE44u, 0x5060ECD5u, 0x51E60D5Au, 0x71F38C9Fu, 0x70756D10u,
    0x72FE4F81u, 0x7378AE0Eu, 0x77E80AA3u, 0x766EEB2Cu, 0x74E5C9BDu, 0x75632832u,
    0x7DC480E7u, 0x7C426168u, 0x7EC943F9u, 0x7F4FA276u, 0x7BDF06DBu, 0x7A59E754u,
    0x78D2C5C5u, 0x7954244Au, 0x699D946Fu, 0x681B75E0u, 0x6A905771u, 0x6B16B6FEu,
    0x6F861253u, 0x6E00F3DCu, 0x6C8BD14Du, 0x6D0D30C2u, 0x65AA9817u, 0x642C7998u,
    0x66A75B09u, 0x6721BA86u, 0x63B11E2Bu, 0x6237FFA4u, 0x60BCDD35u, 0x613A3CBAu,
    0x2097DEBFu, 0x21113F30u, 0x239A1DA1u, 0x221CFC2Eu, 0x268C5883u, 0x270AB90Cu,
    0x25819B9Du, 0x24077A12u, 0x2CA0D2C7u, 0x2D263348u, 0x2FAD11D9u, 0x2E2BF056u,
    0x2ABB54FBu, 0x2B3DB574u, 0x29B697E5u, 0x2830766Au, 0x38F9C64Fu, 0x397F27C0u,
    0x3BF40551u, 0x3A72E4DEu, 0x3EE24073u, 0x3F64A1FCu, 0x3DEF836Du, 0x3C6962E2u,
    0x34CECA37u, 0x35482BB8u, 0x37C30929u, 0x3645E8A6u, 0x32D54C0Bu, 0x3353AD84u,
    0x31D88F15u, 0x305E6E9Au, 0x104BEF5Fu, 0x11CD0ED0u, 0x13462C41u, 0x12C0CDCEu,
    0x16506963u, 0x17D688ECu, 0x155DAA7Du, 0x14DB4BF2u, 0x1C7CE327u, 0x1DFA02A8u,
    0x1F712039u, 0x1EF7C1B6u, 0x1A67651Bu, 0x1BE18494u, 0x196AA605u, 0x18EC478Au,
    0x0825F7AFu, 0x09A31620u, 0x0B2834B1u, 0x0AAED53Eu, 0x0E3E7193u, 0x0FB8901Cu,
    0x0D33B28Du, 0x0CB55302u, 0x0412FBD7u, 0x05941A58u, 0x071F38C9u, 0x0699D946u,
    0x02097DEBu, 0x038F9C64u, 0x0104BEF5u, 0x00825F7Au,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ProbeModeLinear : uint16_t {
    Corrected = 0,
    Idle = 1,
    Occluded = 8,
    Queued = 3,
    Streaming = 16,
    Ducked = 10,
    Sequenced = 6,
    Pending = 7,
    Sleeping = 9,
    Open = 11,
    Shared = 12,
    Ordered = 13,
    Dynamic = 14,
    Unique = 15,
    Clean = 56,
    Resident = 30,
    Trigger = 17,
    Muted = 68,
    Unreliable = 18,
    Interpolated = 38,
    Lost = 20,
    OneShot = 84,
    Looping = 44,
    Kinematic = 23,
    Ready = 24,
    Draining = 25,
    Dirty = 26,
    Faded = 54,
    Active = 28,
    Staged = 58,
    Predicted = 31,
    Duplicate = 32,
    Reliable = 33,
    Awake = 66
};
inline const char* toString(ProbeModeLinear v) {
    switch (v) {
        case ProbeModeLinear::Corrected: return "Corrected";
        case ProbeModeLinear::Idle: return "Idle";
        case ProbeModeLinear::Occluded: return "Occluded";
        case ProbeModeLinear::Queued: return "Queued";
        case ProbeModeLinear::Streaming: return "Streaming";
        case ProbeModeLinear::Ducked: return "Ducked";
        case ProbeModeLinear::Sequenced: return "Sequenced";
        case ProbeModeLinear::Pending: return "Pending";
        case ProbeModeLinear::Sleeping: return "Sleeping";
        case ProbeModeLinear::Open: return "Open";
        case ProbeModeLinear::Shared: return "Shared";
        case ProbeModeLinear::Ordered: return "Ordered";
        case ProbeModeLinear::Dynamic: return "Dynamic";
        case ProbeModeLinear::Unique: return "Unique";
        case ProbeModeLinear::Clean: return "Clean";
        case ProbeModeLinear::Resident: return "Resident";
        case ProbeModeLinear::Trigger: return "Trigger";
        case ProbeModeLinear::Muted: return "Muted";
        case ProbeModeLinear::Unreliable: return "Unreliable";
        case ProbeModeLinear::Interpolated: return "Interpolated";
        case ProbeModeLinear::Lost: return "Lost";
        case ProbeModeLinear::OneShot: return "OneShot";
        case ProbeModeLinear::Looping: return "Looping";
        case ProbeModeLinear::Kinematic: return "Kinematic";
        case ProbeModeLinear::Ready: return "Ready";
        case ProbeModeLinear::Draining: return "Draining";
        case ProbeModeLinear::Dirty: return "Dirty";
        case ProbeModeLinear::Faded: return "Faded";
        case ProbeModeLinear::Active: return "Active";
        case ProbeModeLinear::Staged: return "Staged";
        case ProbeModeLinear::Predicted: return "Predicted";
        case ProbeModeLinear::Duplicate: return "Duplicate";
        case ProbeModeLinear::Reliable: return "Reliable";
        case ProbeModeLinear::Awake: return "Awake";
    }
    return "?";
}

} // namespace ath::render
