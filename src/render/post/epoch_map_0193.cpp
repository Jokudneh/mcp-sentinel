// src/render/post/epoch_map_0193.cpp
// ath engine 41.30-beta -- render/post
#include <algorithm>
#include <new>
#include <mutex>
#include <functional>
#include <atomic>
#include <cmath>
#include <array>
#include <cstdint>
#include <utility>
#include <memory>
#include "ath/audio/batch_store_0177.h"
#include "ath/audio/tile_tree_08b3.h"
#include "ath/core/packet_filter_0ee7.h"

namespace ath::render {

static constexpr const char* kBuild_0193 = "41.30-beta";

inline uint32_t hashSocketMixStable(const void* data, size_t n, uint32_t seed = 0x80570ED7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF0795E07u; k = (k << 16) | (k >> 16); k *= 0x7F5B0C83u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB5226EF6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF0795E07u; t = (t << 16) | (t >> 16); t *= 0x7F5B0C83u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochSinkDense: ring of formatted log records; oldest overwritten when full.
class EpochSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellVecFast: 3-component vector helpers.
struct CellVecFast { float x, y, z; };
inline CellVecFast operator+(CellVecFast a, CellVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecFast operator-(CellVecFast a, CellVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecFast operator*(CellVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecFast a, CellVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecFast cross(CellVecFast a, CellVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecFast a) { return std::sqrt(dot(a, a)); }
inline CellVecFast normalize(CellVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecFast{0, 0, 0}; }
inline CellVecFast lerp(CellVecFast a, CellVecFast b, float t) { return a + (b - a) * t; }

// ChunkRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryDense { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ChunkRegistryDense {
public:
    HandleChunkRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryDense h) {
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

// SlotVecSparse: 3-component vector helpers.
struct SlotVecSparse { float x, y, z; };
inline SlotVecSparse operator+(SlotVecSparse a, SlotVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecSparse operator-(SlotVecSparse a, SlotVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecSparse operator*(SlotVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecSparse a, SlotVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecSparse cross(SlotVecSparse a, SlotVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecSparse a) { return std::sqrt(dot(a, a)); }
inline SlotVecSparse normalize(SlotVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecSparse{0, 0, 0}; }
inline SlotVecSparse lerp(SlotVecSparse a, SlotVecSparse b, float t) { return a + (b - a) * t; }

enum class BoneMode : uint16_t {
    Corrected = 0,
    Sensor = 4,
    Reliable = 5,
    Shared = 3,
    Resolved = 8,
    Sleeping = 20,
    Ducked = 12,
    Sequenced = 7,
    None = 32,
    Ready = 9,
    Locked = 10,
    Trigger = 22,
    Static = 48,
    Looping = 13,
    Evicted = 28,
    Late = 15,
    Active = 33,
    Acked = 17,
    Queued = 72,
    Faded = 76,
    Draining = 21,
    Ordered = 42,
    Streaming = 44,
    Resident = 23,
    Dirty = 24,
    Duplicate = 50,
    Muted = 26,
    Clean = 108,
    Interpolated = 29,
    Stalled = 30,
    Predicted = 31,
    Authoritative = 124,
    Unreliable = 128,
    Visible = 66,
    Lost = 34
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Corrected: return "Corrected";
        case BoneMode::Sensor: return "Sensor";
        case BoneMode::Reliable: return "Reliable";
        case BoneMode::Shared: return "Shared";
        case BoneMode::Resolved: return "Resolved";
        case BoneMode::Sleeping: return "Sleeping";
        case BoneMode::Ducked: return "Ducked";
        case BoneMode::Sequenced: return "Sequenced";
        case BoneMode::None: return "None";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Locked: return "Locked";
        case BoneMode::Trigger: return "Trigger";
        case BoneMode::Static: return "Static";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Evicted: return "Evicted";
        case BoneMode::Late: return "Late";
        case BoneMode::Active: return "Active";
        case BoneMode::Acked: return "Acked";
        case BoneMode::Queued: return "Queued";
        case BoneMode::Faded: return "Faded";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Streaming: return "Streaming";
        case BoneMode::Resident: return "Resident";
        case BoneMode::Dirty: return "Dirty";
        case BoneMode::Duplicate: return "Duplicate";
        case BoneMode::Muted: return "Muted";
        case BoneMode::Clean: return "Clean";
        case BoneMode::Interpolated: return "Interpolated";
        case BoneMode::Stalled: return "Stalled";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Authoritative: return "Authoritative";
        case BoneMode::Unreliable: return "Unreliable";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Lost: return "Lost";
    }
    return "?";
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

enum class CellKindLocal : uint16_t {
    Evicted = 0,
    Kinematic = 1,
    Streaming = 2,
    Awake = 3,
    Closed = 16,
    Muted = 5,
    Authoritative = 6,
    Queued = 7,
    Sensor = 32,
    Corrected = 18,
    Looping = 20,
    Dirty = 22,
    Ready = 48,
    Dynamic = 13,
    Trigger = 14,
    Locked = 15,
    Acked = 17,
    Shared = 34,
    Occluded = 19,
    Active = 21
};
inline const char* toString(CellKindLocal v) {
    switch (v) {
        case CellKindLocal::Evicted: return "Evicted";
        case CellKindLocal::Kinematic: return "Kinematic";
        case CellKindLocal::Streaming: return "Streaming";
        case CellKindLocal::Awake: return "Awake";
        case CellKindLocal::Closed: return "Closed";
        case CellKindLocal::Muted: return "Muted";
        case CellKindLocal::Authoritative: return "Authoritative";
        case CellKindLocal::Queued: return "Queued";
        case CellKindLocal::Sensor: return "Sensor";
        case CellKindLocal::Corrected: return "Corrected";
        case CellKindLocal::Looping: return "Looping";
        case CellKindLocal::Dirty: return "Dirty";
        case CellKindLocal::Ready: return "Ready";
        case CellKindLocal::Dynamic: return "Dynamic";
        case CellKindLocal::Trigger: return "Trigger";
        case CellKindLocal::Locked: return "Locked";
        case CellKindLocal::Acked: return "Acked";
        case CellKindLocal::Shared: return "Shared";
        case CellKindLocal::Occluded: return "Occluded";
        case CellKindLocal::Active: return "Active";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// EpochTableDense: reflected CRC table for polynomial 0xDEC358C9.
static const uint32_t kEpochTableDense[256] = {
    0x00000000u, 0x3E6C72AAu, 0x7CD8E554u, 0x42B497FEu, 0xF9B1CAA8u, 0xC7DDB802u,
    0x85692FFCu, 0xBB055D56u, 0x4EE524C3u, 0x70895669u, 0x323DC197u, 0x0C51B33Du,
    0xB754EE6Bu, 0x89389CC1u, 0xCB8C0B3Fu, 0xF5E07995u, 0x9DCA4986u, 0xA3A63B2Cu,
    0xE112ACD2u, 0xDF7EDE78u, 0x647B832Eu, 0x5A17F184u, 0x18A3667Au, 0x26CF14D0u,
    0xD32F6D45u, 0xED431FEFu, 0xAFF78811u, 0x919BFABBu, 0x2A9EA7EDu, 0x14F2D547u,
    0x564642B9u, 0x682A3013u, 0x8612229Fu, 0xB87E5035u, 0xFACAC7CBu, 0xC4A6B561u,
    0x7FA3E837u, 0x41CF9A9Du, 0x037B0D63u, 0x3D177FC9u, 0xC8F7065Cu, 0xF69B74F6u,
    0xB42FE308u, 0x8A4391A2u, 0x3146CCF4u, 0x0F2ABE5Eu, 0x4D9E29A0u, 0x73F25B0Au,
    0x1BD86B19u, 0x25B419B3u, 0x67008E4Du, 0x596CFCE7u, 0xE269A1B1u, 0xDC05D31Bu,
    0x9EB144E5u, 0xA0DD364Fu, 0x553D4FDAu, 0x6B513D70u, 0x29E5AA8Eu, 0x1789D824u,
    0xAC8C8572u, 0x92E0F7D8u, 0xD0546026u, 0xEE38128Cu, 0xB1A2F4ADu, 0x8FCE8607u,
    0xCD7A11F9u, 0xF3166353u, 0x48133E05u, 0x767F4CAFu, 0x34CBDB51u, 0x0AA7A9FBu,
    0xFF47D06Eu, 0xC12BA2C4u, 0x839F353Au, 0xBDF34790u, 0x06F61AC6u, 0x389A686Cu,
    0x7A2EFF92u, 0x44428D38u, 0x2C68BD2Bu, 0x1204CF81u, 0x50B0587Fu, 0x6EDC2AD5u,
    0xD5D97783u, 0xEBB50529u, 0xA90192D7u, 0x976DE07Du, 0x628D99E8u, 0x5CE1EB42u,
    0x1E557CBCu, 0x20390E16u, 0x9B3C5340u, 0xA55021EAu, 0xE7E4B614u, 0xD988C4BEu,
    0x37B0D632u, 0x09DCA498u, 0x4B683366u, 0x750441CCu, 0xCE011C9Au, 0xF06D6E30u,
    0xB2D9F9CEu, 0x8CB58B64u, 0x7955F2F1u, 0x4739805Bu, 0x058D17A5u, 0x3BE1650Fu,
    0x80E43859u, 0xBE884AF3u, 0xFC3CDD0Du, 0xC250AFA7u, 0xAA7A9FB4u, 0x9416ED1Eu,
    0xD6A27AE0u, 0xE8CE084Au, 0x53CB551Cu, 0x6DA727B6u, 0x2F13B048u, 0x117FC2E2u,
    0xE49FBB77u, 0xDAF3C9DDu, 0x98475E23u, 0xA62B2C89u, 0x1D2E71DFu, 0x23420375u,
    0x61F6948Bu, 0x5F9AE621u, 0xDEC358C9u, 0xE0AF2A63u, 0xA21BBD9Du, 0x9C77CF37u,
    0x27729261u, 0x191EE0CBu, 0x5BAA7735u, 0x65C6059Fu, 0x90267C0Au, 0xAE4A0EA0u,
    0xECFE995Eu, 0xD292EBF4u, 0x6997B6A2u, 0x57FBC408u, 0x154F53F6u, 0x2B23215Cu,
    0x4309114Fu, 0x7D6563E5u, 0x3FD1F41Bu, 0x01BD86B1u, 0xBAB8DBE7u, 0x84D4A94Du,
    0xC6603EB3u, 0xF80C4C19u, 0x0DEC358Cu, 0x33804726u, 0x7134D0D8u, 0x4F58A272u,
    0xF45DFF24u, 0xCA318D8Eu, 0x88851A70u, 0xB6E968DAu, 0x58D17A56u, 0x66BD08FCu,
    0x24099F02u, 0x1A65EDA8u, 0xA160B0FEu, 0x9F0CC254u, 0xDDB855AAu, 0xE3D42700u,
    0x16345E95u, 0x28582C3Fu, 0x6AECBBC1u, 0x5480C96Bu, 0xEF85943Du, 0xD1E9E697u,
    0x935D7169u, 0xAD3103C3u, 0xC51B33D0u, 0xFB77417Au, 0xB9C3D684u, 0x87AFA42Eu,
    0x3CAAF978u, 0x02C68BD2u, 0x40721C2Cu, 0x7E1E6E86u, 0x8BFE1713u, 0xB59265B9u,
    0xF726F247u, 0xC94A80EDu, 0x724FDDBBu, 0x4C23AF11u, 0x0E9738EFu, 0x30FB4A45u,
    0x6F61AC64u, 0x510DDECEu, 0x13B94930u, 0x2DD53B9Au, 0x96D066CCu, 0xA8BC1466u,
    0xEA088398u, 0xD464F132u, 0x218488A7u, 0x1FE8FA0Du, 0x5D5C6DF3u, 0x63301F59u,
    0xD835420Fu, 0xE65930A5u, 0xA4EDA75Bu, 0x9A81D5F1u, 0xF2ABE5E2u, 0xCCC79748u,
    0x8E7300B6u, 0xB01F721Cu, 0x0B1A2F4Au, 0x35765DE0u, 0x77C2CA1Eu, 0x49AEB8B4u,
    0xBC4EC121u, 0x8222B38Bu, 0xC0962475u, 0xFEFA56DFu, 0x45FF0B89u, 0x7B937923u,
    0x3927EEDDu, 0x074B9C77u, 0xE9738EFBu, 0xD71FFC51u, 0x95AB6BAFu, 0xABC71905u,
    0x10C24453u, 0x2EAE36F9u, 0x6C1AA107u, 0x5276D3ADu, 0xA796AA38u, 0x99FAD892u,
    0xDB4E4F6Cu, 0xE5223DC6u, 0x5E276090u, 0x604B123Au, 0x22FF85C4u, 0x1C93F76Eu,
    0x74B9C77Du, 0x4AD5B5D7u, 0x08612229u, 0x360D5083u, 0x8D080DD5u, 0xB3647F7Fu,
    0xF1D0E881u, 0xCFBC9A2Bu, 0x3A5CE3BEu, 0x04309114u, 0x468406EAu, 0x78E87440u,
    0xC3ED2916u, 0xFD815BBCu, 0xBF35CC42u, 0x8159BEE8u,
};
inline uint32_t crcEpochTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

// EntryVecMt: 3-component vector helpers.
struct EntryVecMt { float x, y, z; };
inline EntryVecMt operator+(EntryVecMt a, EntryVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecMt operator-(EntryVecMt a, EntryVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecMt operator*(EntryVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecMt a, EntryVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecMt cross(EntryVecMt a, EntryVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecMt a) { return std::sqrt(dot(a, a)); }
inline EntryVecMt normalize(EntryVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecMt{0, 0, 0}; }
inline EntryVecMt lerp(EntryVecMt a, EntryVecMt b, float t) { return a + (b - a) * t; }

enum class LayerKind : uint16_t {
    Predicted = 0,
    Pending = 1,
    Evicted = 4,
    Dirty = 3,
    Authoritative = 16,
    Late = 5,
    Resolved = 12,
    Acked = 7,
    Interpolated = 8,
    Muted = 18,
    Shared = 40,
    Closed = 22,
    OneShot = 48,
    Lost = 52,
    Queued = 14,
    Corrected = 30,
    Looping = 64
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Late: return "Late";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Closed: return "Closed";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Looping: return "Looping";
    }
    return "?";
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

// CellTable: reflected CRC table for polynomial 0x9D09D86D.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x07A67A12u, 0x0F4CF424u, 0x08EA8E36u, 0x1E99E848u, 0x193F925Au,
    0x11D51C6Cu, 0x1673667Eu, 0x3D33D090u, 0x3A95AA82u, 0x327F24B4u, 0x35D95EA6u,
    0x23AA38D8u, 0x240C42CAu, 0x2CE6CCFCu, 0x2B40B6EEu, 0x7A67A120u, 0x7DC1DB32u,
    0x752B5504u, 0x728D2F16u, 0x64FE4968u, 0x6358337Au, 0x6BB2BD4Cu, 0x6C14C75Eu,
    0x475471B0u, 0x40F20BA2u, 0x48188594u, 0x4FBEFF86u, 0x59CD99F8u, 0x5E6BE3EAu,
    0x56816DDCu, 0x512717CEu, 0xF4CF4240u, 0xF3693852u, 0xFB83B664u, 0xFC25CC76u,
    0xEA56AA08u, 0xEDF0D01Au, 0xE51A5E2Cu, 0xE2BC243Eu, 0xC9FC92D0u, 0xCE5AE8C2u,
    0xC6B066F4u, 0xC1161CE6u, 0xD7657A98u, 0xD0C3008Au, 0xD8298EBCu, 0xDF8FF4AEu,
    0x8EA8E360u, 0x890E9972u, 0x81E41744u, 0x86426D56u, 0x90310B28u, 0x9797713Au,
    0x9F7DFF0Cu, 0x98DB851Eu, 0xB39B33F0u, 0xB43D49E2u, 0xBCD7C7D4u, 0xBB71BDC6u,
    0xAD02DBB8u, 0xAAA4A1AAu, 0xA24E2F9Cu, 0xA5E8558Eu, 0xD38D345Bu, 0xD42B4E49u,
    0xDCC1C07Fu, 0xDB67BA6Du, 0xCD14DC13u, 0xCAB2A601u, 0xC2582837u, 0xC5FE5225u,
    0xEEBEE4CBu, 0xE9189ED9u, 0xE1F210EFu, 0xE6546AFDu, 0xF0270C83u, 0xF7817691u,
    0xFF6BF8A7u, 0xF8CD82B5u, 0xA9EA957Bu, 0xAE4CEF69u, 0xA6A6615Fu, 0xA1001B4Du,
    0xB7737D33u, 0xB0D50721u, 0xB83F8917u, 0xBF99F305u, 0x94D945EBu, 0x937F3FF9u,
    0x9B95B1CFu, 0x9C33CBDDu, 0x8A40ADA3u, 0x8DE6D7B1u, 0x850C5987u, 0x82AA2395u,
    0x2742761Bu, 0x20E40C09u, 0x280E823Fu, 0x2FA8F82Du, 0x39DB9E53u, 0x3E7DE441u,
    0x36976A77u, 0x31311065u, 0x1A71A68Bu, 0x1DD7DC99u, 0x153D52AFu, 0x129B28BDu,
    0x04E84EC3u, 0x034E34D1u, 0x0BA4BAE7u, 0x0C02C0F5u, 0x5D25D73Bu, 0x5A83AD29u,
    0x5269231Fu, 0x55CF590Du, 0x43BC3F73u, 0x441A4561u, 0x4CF0CB57u, 0x4B56B145u,
    0x601607ABu, 0x67B07DB9u, 0x6F5AF38Fu, 0x68FC899Du, 0x7E8FEFE3u, 0x792995F1u,
    0x71C31BC7u, 0x766561D5u, 0x9D09D86Du, 0x9AAFA27Fu, 0x92452C49u, 0x95E3565Bu,
    0x83903025u, 0x84364A37u, 0x8CDCC401u, 0x8B7ABE13u, 0xA03A08FDu, 0xA79C72EFu,
    0xAF76FCD9u, 0xA8D086CBu, 0xBEA3E0B5u, 0xB9059AA7u, 0xB1EF1491u, 0xB6496E83u,
    0xE76E794Du, 0xE0C8035Fu, 0xE8228D69u, 0xEF84F77Bu, 0xF9F79105u, 0xFE51EB17u,
    0xF6BB6521u, 0xF11D1F33u, 0xDA5DA9DDu, 0xDDFBD3CFu, 0xD5115DF9u, 0xD2B727EBu,
    0xC4C44195u, 0xC3623B87u, 0xCB88B5B1u, 0xCC2ECFA3u, 0x69C69A2Du, 0x6E60E03Fu,
    0x668A6E09u, 0x612C141Bu, 0x775F7265u, 0x70F90877u, 0x78138641u, 0x7FB5FC53u,
    0x54F54ABDu, 0x535330AFu, 0x5BB9BE99u, 0x5C1FC48Bu, 0x4A6CA2F5u, 0x4DCAD8E7u,
    0x452056D1u, 0x42862CC3u, 0x13A13B0Du, 0x1407411Fu, 0x1CEDCF29u, 0x1B4BB53Bu,
    0x0D38D345u, 0x0A9EA957u, 0x02742761u, 0x05D25D73u, 0x2E92EB9Du, 0x2934918Fu,
    0x21DE1FB9u, 0x267865ABu, 0x300B03D5u, 0x37AD79C7u, 0x3F47F7F1u, 0x38E18DE3u,
    0x4E84EC36u, 0x49229624u, 0x41C81812u, 0x466E6200u, 0x501D047Eu, 0x57BB7E6Cu,
    0x5F51F05Au, 0x58F78A48u, 0x73B73CA6u, 0x741146B4u, 0x7CFBC882u, 0x7B5DB290u,
    0x6D2ED4EEu, 0x6A88AEFCu, 0x626220CAu, 0x65C45AD8u, 0x34E34D16u, 0x33453704u,
    0x3BAFB932u, 0x3C09C320u, 0x2A7AA55Eu, 0x2DDCDF4Cu, 0x2536517Au, 0x22902B68u,
    0x09D09D86u, 0x0E76E794u, 0x069C69A2u, 0x013A13B0u, 0x174975CEu, 0x10EF0FDCu,
    0x180581EAu, 0x1FA3FBF8u, 0xBA4BAE76u, 0xBDEDD464u, 0xB5075A52u, 0xB2A12040u,
    0xA4D2463Eu, 0xA3743C2Cu, 0xAB9EB21Au, 0xAC38C808u, 0x87787EE6u, 0x80DE04F4u,
    0x88348AC2u, 0x8F92F0D0u, 0x99E196AEu, 0x9E47ECBCu, 0x96AD628Au, 0x910B1898u,
    0xC02C0F56u, 0xC78A7544u, 0xCF60FB72u, 0xC8C68160u, 0xDEB5E71Eu, 0xD9139D0Cu,
    0xD1F9133Au, 0xD65F6928u, 0xFD1FDFC6u, 0xFAB9A5D4u, 0xF2532BE2u, 0xF5F551F0u,
    0xE386378Eu, 0xE4204D9Cu, 0xECCAC3AAu, 0xEB6CB9B8u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x822221ACu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9C6090FFu; k = (k << 16) | (k >> 16); k *= 0x8C639CA7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4139FC85u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9C6090FFu; t = (t << 16) | (t >> 16); t *= 0x8C639CA7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMixFast(const void* data, size_t n, uint32_t seed = 0x9352969Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xECEA6379u; k = (k << 14) | (k >> 18); k *= 0xD68CE5DBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x990D5B7Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xECEA6379u; t = (t << 14) | (t >> 18); t *= 0xD68CE5DBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

enum class ReplicaMode : uint16_t {
    Duplicate = 0,
    Visible = 1,
    Trigger = 4,
    Acked = 6,
    Ready = 5,
    Sequenced = 7,
    Reliable = 8,
    OneShot = 9,
    Locked = 10,
    Interpolated = 11,
    Dirty = 12,
    Staged = 44,
    Retired = 13,
    Authoritative = 26,
    Streaming = 14,
    Awake = 15,
    Active = 16,
    Resident = 17,
    Resolved = 72,
    Faded = 19,
    Sensor = 40,
    Open = 21,
    Culled = 22,
    Occluded = 92
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Duplicate: return "Duplicate";
        case ReplicaMode::Visible: return "Visible";
        case ReplicaMode::Trigger: return "Trigger";
        case ReplicaMode::Acked: return "Acked";
        case ReplicaMode::Ready: return "Ready";
        case ReplicaMode::Sequenced: return "Sequenced";
        case ReplicaMode::Reliable: return "Reliable";
        case ReplicaMode::OneShot: return "OneShot";
        case ReplicaMode::Locked: return "Locked";
        case ReplicaMode::Interpolated: return "Interpolated";
        case ReplicaMode::Dirty: return "Dirty";
        case ReplicaMode::Staged: return "Staged";
        case ReplicaMode::Retired: return "Retired";
        case ReplicaMode::Authoritative: return "Authoritative";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Resident: return "Resident";
        case ReplicaMode::Resolved: return "Resolved";
        case ReplicaMode::Faded: return "Faded";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Open: return "Open";
        case ReplicaMode::Culled: return "Culled";
        case ReplicaMode::Occluded: return "Occluded";
    }
    return "?";
}

// BatchRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BatchRegistryEx {
public:
    HandleBatchRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryEx h) {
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

inline uint32_t hashFrameMixOrdered(const void* data, size_t n, uint32_t seed = 0x7E64A86Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8819CFE1u; k = (k << 17) | (k >> 15); k *= 0x1C9D7177u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAFD46A7Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8819CFE1u; t = (t << 17) | (t >> 15); t *= 0x1C9D7177u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SlotRegistryFast {
public:
    HandleSlotRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryFast h) {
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

} // namespace ath::render
