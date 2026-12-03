// src/render/passes/replica_index_020b.cpp
// ath engine 41.30-beta -- render/passes
#include <thread>
#include <condition_variable>
#include <memory>
#include <cstdint>
#include <atomic>
#include "ath/audio/replica_mixer_0cc0.h"
#include "ath/core/entry_sampler_000a.h"
#include "ath/core/bucket_list_019f.h"
#include "ath/render/replica_index_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_020b = "41.30-beta";

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0x3E6B9816u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x50C8CC27u; k = (k << 15) | (k >> 17); k *= 0x2CB68F2Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8B6A1EBAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x50C8CC27u; t = (t << 15) | (t >> 17); t *= 0x2CB68F2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xCA11A4BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x39B23105u; k = (k << 16) | (k >> 16); k *= 0x992EFB81u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1A0890E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x39B23105u; t = (t << 16) | (t >> 16); t *= 0x992EFB81u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerStateEx : uint16_t {
    Resolved = 0,
    Sequenced = 1,
    Locked = 2,
    Pending = 6,
    Awake = 16,
    Sleeping = 20,
    Closed = 7,
    Staged = 14,
    Dynamic = 32,
    Draining = 9,
    Shared = 10,
    Trigger = 22,
    Culled = 24,
    Unique = 26,
    Active = 15,
    Ducked = 17,
    Faded = 18,
    Ready = 68,
    Looping = 19,
    Muted = 76,
    Visible = 80,
    Late = 21
};
inline const char* toString(LayerStateEx v) {
    switch (v) {
        case LayerStateEx::Resolved: return "Resolved";
        case LayerStateEx::Sequenced: return "Sequenced";
        case LayerStateEx::Locked: return "Locked";
        case LayerStateEx::Pending: return "Pending";
        case LayerStateEx::Awake: return "Awake";
        case LayerStateEx::Sleeping: return "Sleeping";
        case LayerStateEx::Closed: return "Closed";
        case LayerStateEx::Staged: return "Staged";
        case LayerStateEx::Dynamic: return "Dynamic";
        case LayerStateEx::Draining: return "Draining";
        case LayerStateEx::Shared: return "Shared";
        case LayerStateEx::Trigger: return "Trigger";
        case LayerStateEx::Culled: return "Culled";
        case LayerStateEx::Unique: return "Unique";
        case LayerStateEx::Active: return "Active";
        case LayerStateEx::Ducked: return "Ducked";
        case LayerStateEx::Faded: return "Faded";
        case LayerStateEx::Ready: return "Ready";
        case LayerStateEx::Looping: return "Looping";
        case LayerStateEx::Muted: return "Muted";
        case LayerStateEx::Visible: return "Visible";
        case LayerStateEx::Late: return "Late";
    }
    return "?";
}

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xE4BEC4DFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2B8F07F7u; k = (k << 17) | (k >> 15); k *= 0xC33CC749u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x398470AAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2B8F07F7u; t = (t << 17) | (t >> 15); t *= 0xC33CC749u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMixStable(const void* data, size_t n, uint32_t seed = 0xCCFC478Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F160241u; k = (k << 16) | (k >> 16); k *= 0x87E7EE69u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDE0D6178u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F160241u; t = (t << 16) | (t >> 16); t *= 0x87E7EE69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: reflected CRC table for polynomial 0xC14E563B.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x5E67FE04u, 0xBCCFFC08u, 0xE2A8020Cu, 0xFB035467u, 0xA564AA63u,
    0x47CCA86Fu, 0x19AB566Bu, 0x749A04B9u, 0x2AFDFABDu, 0xC855F8B1u, 0x963206B5u,
    0x8F9950DEu, 0xD1FEAEDAu, 0x3356ACD6u, 0x6D3152D2u, 0xE9340972u, 0xB753F776u,
    0x55FBF57Au, 0x0B9C0B7Eu, 0x12375D15u, 0x4C50A311u, 0xAEF8A11Du, 0xF09F5F19u,
    0x9DAE0DCBu, 0xC3C9F3CFu, 0x2161F1C3u, 0x7F060FC7u, 0x66AD59ACu, 0x38CAA7A8u,
    0xDA62A5A4u, 0x84055BA0u, 0x50F4BE93u, 0x0E934097u, 0xEC3B429Bu, 0xB25CBC9Fu,
    0xABF7EAF4u, 0xF59014F0u, 0x173816FCu, 0x495FE8F8u, 0x246EBA2Au, 0x7A09442Eu,
    0x98A14622u, 0xC6C6B826u, 0xDF6DEE4Du, 0x810A1049u, 0x63A21245u, 0x3DC5EC41u,
    0xB9C0B7E1u, 0xE7A749E5u, 0x050F4BE9u, 0x5B68B5EDu, 0x42C3E386u, 0x1CA41D82u,
    0xFE0C1F8Eu, 0xA06BE18Au, 0xCD5AB358u, 0x933D4D5Cu, 0x71954F50u, 0x2FF2B154u,
    0x3659E73Fu, 0x683E193Bu, 0x8A961B37u, 0xD4F1E533u, 0xA1E97D26u, 0xFF8E8322u,
    0x1D26812Eu, 0x43417F2Au, 0x5AEA2941u, 0x048DD745u, 0xE625D549u, 0xB8422B4Du,
    0xD573799Fu, 0x8B14879Bu, 0x69BC8597u, 0x37DB7B93u, 0x2E702DF8u, 0x7017D3FCu,
    0x92BFD1F0u, 0xCCD82FF4u, 0x48DD7454u, 0x16BA8A50u, 0xF412885Cu, 0xAA757658u,
    0xB3DE2033u, 0xEDB9DE37u, 0x0F11DC3Bu, 0x5176223Fu, 0x3C4770EDu, 0x62208EE9u,
    0x80888CE5u, 0xDEEF72E1u, 0xC744248Au, 0x9923DA8Eu, 0x7B8BD882u, 0x25EC2686u,
    0xF11DC3B5u, 0xAF7A3DB1u, 0x4DD23FBDu, 0x13B5C1B9u, 0x0A1E97D2u, 0x547969D6u,
    0xB6D16BDAu, 0xE8B695DEu, 0x8587C70Cu, 0xDBE03908u, 0x39483B04u, 0x672FC500u,
    0x7E84936Bu, 0x20E36D6Fu, 0xC24B6F63u, 0x9C2C9167u, 0x1829CAC7u, 0x464E34C3u,
    0xA4E636CFu, 0xFA81C8CBu, 0xE32A9EA0u, 0xBD4D60A4u, 0x5FE562A8u, 0x01829CACu,
    0x6CB3CE7Eu, 0x32D4307Au, 0xD07C3276u, 0x8E1BCC72u, 0x97B09A19u, 0xC9D7641Du,
    0x2B7F6611u, 0x75189815u, 0xC14E563Bu, 0x9F29A83Fu, 0x7D81AA33u, 0x23E65437u,
    0x3A4D025Cu, 0x642AFC58u, 0x8682FE54u, 0xD8E50050u, 0xB5D45282u, 0xEBB3AC86u,
    0x091BAE8Au, 0x577C508Eu, 0x4ED706E5u, 0x10B0F8E1u, 0xF218FAEDu, 0xAC7F04E9u,
    0x287A5F49u, 0x761DA14Du, 0x94B5A341u, 0xCAD25D45u, 0xD3790B2Eu, 0x8D1EF52Au,
    0x6FB6F726u, 0x31D10922u, 0x5CE05BF0u, 0x0287A5F4u, 0xE02FA7F8u, 0xBE4859FCu,
    0xA7E30F97u, 0xF984F193u, 0x1B2CF39Fu, 0x454B0D9Bu, 0x91BAE8A8u, 0xCFDD16ACu,
    0x2D7514A0u, 0x7312EAA4u, 0x6AB9BCCFu, 0x34DE42CBu, 0xD67640C7u, 0x8811BEC3u,
    0xE520EC11u, 0xBB471215u, 0x59EF1019u, 0x0788EE1Du, 0x1E23B876u, 0x40444672u,
    0xA2EC447Eu, 0xFC8BBA7Au, 0x788EE1DAu, 0x26E91FDEu, 0xC4411DD2u, 0x9A26E3D6u,
    0x838DB5BDu, 0xDDEA4BB9u, 0x3F4249B5u, 0x6125B7B1u, 0x0C14E563u, 0x52731B67u,
    0xB0DB196Bu, 0xEEBCE76Fu, 0xF717B104u, 0xA9704F00u, 0x4BD84D0Cu, 0x15BFB308u,
    0x60A72B1Du, 0x3EC0D519u, 0xDC68D715u, 0x820F2911u, 0x9BA47F7Au, 0xC5C3817Eu,
    0x276B8372u, 0x790C7D76u, 0x143D2FA4u, 0x4A5AD1A0u, 0xA8F2D3ACu, 0xF6952DA8u,
    0xEF3E7BC3u, 0xB15985C7u, 0x53F187CBu, 0x0D9679CFu, 0x8993226Fu, 0xD7F4DC6Bu,
    0x355CDE67u, 0x6B3B2063u, 0x72907608u, 0x2CF7880Cu, 0xCE5F8A00u, 0x90387404u,
    0xFD0926D6u, 0xA36ED8D2u, 0x41C6DADEu, 0x1FA124DAu, 0x060A72B1u, 0x586D8CB5u,
    0xBAC58EB9u, 0xE4A270BDu, 0x3053958Eu, 0x6E346B8Au, 0x8C9C6986u, 0xD2FB9782u,
    0xCB50C1E9u, 0x95373FEDu, 0x779F3DE1u, 0x29F8C3E5u, 0x44C99137u, 0x1AAE6F33u,
    0xF8066D3Fu, 0xA661933Bu, 0xBFCAC550u, 0xE1AD3B54u, 0x03053958u, 0x5D62C75Cu,
    0xD9679CFCu, 0x870062F8u, 0x65A860F4u, 0x3BCF9EF0u, 0x2264C89Bu, 0x7C03369Fu,
    0x9EAB3493u, 0xC0CCCA97u, 0xADFD9845u, 0xF39A6641u, 0x1132644Du, 0x4F559A49u,
    0x56FECC22u, 0x08993226u, 0xEA31302Au, 0xB456CE2Eu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeVecEx: 3-component vector helpers.
struct NodeVecEx { float x, y, z; };
inline NodeVecEx operator+(NodeVecEx a, NodeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecEx operator-(NodeVecEx a, NodeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecEx operator*(NodeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecEx a, NodeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecEx cross(NodeVecEx a, NodeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecEx a) { return std::sqrt(dot(a, a)); }
inline NodeVecEx normalize(NodeVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecEx{0, 0, 0}; }
inline NodeVecEx lerp(NodeVecEx a, NodeVecEx b, float t) { return a + (b - a) * t; }

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

// IslandRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistrySparse { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class IslandRegistrySparse {
public:
    HandleIslandRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistrySparse h) {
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

enum class SpanStateEx : uint16_t {
    Idle = 0,
    Acked = 1,
    Interpolated = 4,
    Reliable = 6,
    Evicted = 5,
    Resolved = 7,
    Ducked = 8,
    Sequenced = 9,
    Static = 10,
    Faded = 11,
    Locked = 40,
    Lost = 12,
    Unreliable = 13,
    Sleeping = 26,
    Late = 14,
    Trigger = 60,
    Resident = 16,
    Staged = 68,
    Dirty = 18
};
inline const char* toString(SpanStateEx v) {
    switch (v) {
        case SpanStateEx::Idle: return "Idle";
        case SpanStateEx::Acked: return "Acked";
        case SpanStateEx::Interpolated: return "Interpolated";
        case SpanStateEx::Reliable: return "Reliable";
        case SpanStateEx::Evicted: return "Evicted";
        case SpanStateEx::Resolved: return "Resolved";
        case SpanStateEx::Ducked: return "Ducked";
        case SpanStateEx::Sequenced: return "Sequenced";
        case SpanStateEx::Static: return "Static";
        case SpanStateEx::Faded: return "Faded";
        case SpanStateEx::Locked: return "Locked";
        case SpanStateEx::Lost: return "Lost";
        case SpanStateEx::Unreliable: return "Unreliable";
        case SpanStateEx::Sleeping: return "Sleeping";
        case SpanStateEx::Late: return "Late";
        case SpanStateEx::Trigger: return "Trigger";
        case SpanStateEx::Resident: return "Resident";
        case SpanStateEx::Staged: return "Staged";
        case SpanStateEx::Dirty: return "Dirty";
    }
    return "?";
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xF35FD811u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC3E747EFu; k = (k << 14) | (k >> 18); k *= 0xFA6A443Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3DCD0FE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC3E747EFu; t = (t << 14) | (t >> 18); t *= 0xFA6A443Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
