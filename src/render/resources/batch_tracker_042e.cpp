// src/render/resources/batch_tracker_042e.cpp
// ath engine 41.30-beta -- render/resources
#include <array>
#include <utility>
#include <condition_variable>
#include <memory>
#include <new>
#include "ath/core/glyph_resolver_040d.h"
#include "ath/ui/bucket_map_0419.h"
#include "ath/ui/voice_tracker_03b5.h"
#include "ath/render/batch_tracker_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_042e = "41.30-beta";

// CursorVecDense: 3-component vector helpers.
struct CursorVecDense { float x, y, z; };
inline CursorVecDense operator+(CursorVecDense a, CursorVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecDense operator-(CursorVecDense a, CursorVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecDense operator*(CursorVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecDense a, CursorVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecDense cross(CursorVecDense a, CursorVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecDense a) { return std::sqrt(dot(a, a)); }
inline CursorVecDense normalize(CursorVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecDense{0, 0, 0}; }
inline CursorVecDense lerp(CursorVecDense a, CursorVecDense b, float t) { return a + (b - a) * t; }

enum class SocketState : uint16_t {
    Dynamic = 0,
    Faded = 1,
    Resolved = 4,
    Stalled = 3,
    Open = 16,
    Sensor = 10,
    Clean = 6,
    Late = 28,
    Shared = 32,
    Sleeping = 36,
    Evicted = 11,
    Muted = 12,
    Resident = 24,
    Sequenced = 13,
    Acked = 14,
    Reliable = 15,
    Ducked = 17,
    Closed = 18,
    None = 37,
    Visible = 19,
    Occluded = 20,
    Corrected = 21,
    Locked = 22,
    Predicted = 46,
    Staged = 96,
    Idle = 100,
    Draining = 26
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Dynamic: return "Dynamic";
        case SocketState::Faded: return "Faded";
        case SocketState::Resolved: return "Resolved";
        case SocketState::Stalled: return "Stalled";
        case SocketState::Open: return "Open";
        case SocketState::Sensor: return "Sensor";
        case SocketState::Clean: return "Clean";
        case SocketState::Late: return "Late";
        case SocketState::Shared: return "Shared";
        case SocketState::Sleeping: return "Sleeping";
        case SocketState::Evicted: return "Evicted";
        case SocketState::Muted: return "Muted";
        case SocketState::Resident: return "Resident";
        case SocketState::Sequenced: return "Sequenced";
        case SocketState::Acked: return "Acked";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Ducked: return "Ducked";
        case SocketState::Closed: return "Closed";
        case SocketState::None: return "None";
        case SocketState::Visible: return "Visible";
        case SocketState::Occluded: return "Occluded";
        case SocketState::Corrected: return "Corrected";
        case SocketState::Locked: return "Locked";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Staged: return "Staged";
        case SocketState::Idle: return "Idle";
        case SocketState::Draining: return "Draining";
    }
    return "?";
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

// ProbeSinkLinear: ring of formatted log records; oldest overwritten when full.
class ProbeSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// GlyphSinkLinear: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLinear {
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

enum class InputStateFast : uint16_t {
    Trigger = 0,
    Authoritative = 2,
    Lost = 3,
    Streaming = 4,
    Closed = 5,
    Clean = 6,
    Retired = 7,
    Culled = 28,
    Dynamic = 32,
    Ducked = 9,
    Unique = 20,
    Queued = 11,
    Pending = 24,
    Corrected = 26,
    Visible = 14,
    Muted = 15,
    None = 16,
    Kinematic = 34,
    Static = 18,
    Idle = 76,
    Awake = 21,
    Unreliable = 42,
    Predicted = 22,
    Resident = 46,
    Interpolated = 96,
    Looping = 100
};
inline const char* toString(InputStateFast v) {
    switch (v) {
        case InputStateFast::Trigger: return "Trigger";
        case InputStateFast::Authoritative: return "Authoritative";
        case InputStateFast::Lost: return "Lost";
        case InputStateFast::Streaming: return "Streaming";
        case InputStateFast::Closed: return "Closed";
        case InputStateFast::Clean: return "Clean";
        case InputStateFast::Retired: return "Retired";
        case InputStateFast::Culled: return "Culled";
        case InputStateFast::Dynamic: return "Dynamic";
        case InputStateFast::Ducked: return "Ducked";
        case InputStateFast::Unique: return "Unique";
        case InputStateFast::Queued: return "Queued";
        case InputStateFast::Pending: return "Pending";
        case InputStateFast::Corrected: return "Corrected";
        case InputStateFast::Visible: return "Visible";
        case InputStateFast::Muted: return "Muted";
        case InputStateFast::None: return "None";
        case InputStateFast::Kinematic: return "Kinematic";
        case InputStateFast::Static: return "Static";
        case InputStateFast::Idle: return "Idle";
        case InputStateFast::Awake: return "Awake";
        case InputStateFast::Unreliable: return "Unreliable";
        case InputStateFast::Predicted: return "Predicted";
        case InputStateFast::Resident: return "Resident";
        case InputStateFast::Interpolated: return "Interpolated";
        case InputStateFast::Looping: return "Looping";
    }
    return "?";
}

enum class BatchState : uint16_t {
    Ordered = 0,
    Trigger = 4,
    Ducked = 2,
    Corrected = 3,
    Staged = 16,
    Clean = 10,
    Sensor = 6,
    Draining = 7,
    Active = 8,
    Ready = 18,
    Sequenced = 11,
    Unreliable = 22,
    Culled = 12,
    Duplicate = 52,
    Acked = 14,
    Pending = 60,
    Idle = 64,
    Muted = 17,
    Shared = 36,
    Authoritative = 19
};
inline const char* toString(BatchState v) {
    switch (v) {
        case BatchState::Ordered: return "Ordered";
        case BatchState::Trigger: return "Trigger";
        case BatchState::Ducked: return "Ducked";
        case BatchState::Corrected: return "Corrected";
        case BatchState::Staged: return "Staged";
        case BatchState::Clean: return "Clean";
        case BatchState::Sensor: return "Sensor";
        case BatchState::Draining: return "Draining";
        case BatchState::Active: return "Active";
        case BatchState::Ready: return "Ready";
        case BatchState::Sequenced: return "Sequenced";
        case BatchState::Unreliable: return "Unreliable";
        case BatchState::Culled: return "Culled";
        case BatchState::Duplicate: return "Duplicate";
        case BatchState::Acked: return "Acked";
        case BatchState::Pending: return "Pending";
        case BatchState::Idle: return "Idle";
        case BatchState::Muted: return "Muted";
        case BatchState::Shared: return "Shared";
        case BatchState::Authoritative: return "Authoritative";
    }
    return "?";
}

// CursorVecStable: 3-component vector helpers.
struct CursorVecStable { float x, y, z; };
inline CursorVecStable operator+(CursorVecStable a, CursorVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecStable operator-(CursorVecStable a, CursorVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecStable operator*(CursorVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecStable a, CursorVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecStable cross(CursorVecStable a, CursorVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecStable a) { return std::sqrt(dot(a, a)); }
inline CursorVecStable normalize(CursorVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecStable{0, 0, 0}; }
inline CursorVecStable lerp(CursorVecStable a, CursorVecStable b, float t) { return a + (b - a) * t; }

// LayerVecEx: 3-component vector helpers.
struct LayerVecEx { float x, y, z; };
inline LayerVecEx operator+(LayerVecEx a, LayerVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecEx operator-(LayerVecEx a, LayerVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecEx operator*(LayerVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecEx a, LayerVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecEx cross(LayerVecEx a, LayerVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecEx a) { return std::sqrt(dot(a, a)); }
inline LayerVecEx normalize(LayerVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVecEx{0, 0, 0}; }
inline LayerVecEx lerp(LayerVecEx a, LayerVecEx b, float t) { return a + (b - a) * t; }

// ShardRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryLite { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ShardRegistryLite {
public:
    HandleShardRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryLite h) {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// ShardTableEx: reflected CRC table for polynomial 0xA55D2203.
static const uint32_t kShardTableEx[256] = {
    0x00000000u, 0xEAD20BAEu, 0x9F1E535Bu, 0x75CC58F5u, 0x7486E2B1u, 0x9E54E91Fu,
    0xEB98B1EAu, 0x014ABA44u, 0xE90DC562u, 0x03DFCECCu, 0x76139639u, 0x9CC19D97u,
    0x9D8B27D3u, 0x77592C7Du, 0x02957488u, 0xE8477F26u, 0x98A1CEC3u, 0x7273C56Du,
    0x07BF9D98u, 0xED6D9636u, 0xEC272C72u, 0x06F527DCu, 0x73397F29u, 0x99EB7487u,
    0x71AC0BA1u, 0x9B7E000Fu, 0xEEB258FAu, 0x04605354u, 0x052AE910u, 0xEFF8E2BEu,
    0x9A34BA4Bu, 0x70E6B1E5u, 0x7BF9D981u, 0x912BD22Fu, 0xE4E78ADAu, 0x0E358174u,
    0x0F7F3B30u, 0xE5AD309Eu, 0x9061686Bu, 0x7AB363C5u, 0x92F41CE3u, 0x7826174Du,
    0x0DEA4FB8u, 0xE7384416u, 0xE672FE52u, 0x0CA0F5FCu, 0x796CAD09u, 0x93BEA6A7u,
    0xE3581742u, 0x098A1CECu, 0x7C464419u, 0x96944FB7u, 0x97DEF5F3u, 0x7D0CFE5Du,
    0x08C0A6A8u, 0xE212AD06u, 0x0A55D220u, 0xE087D98Eu, 0x954B817Bu, 0x7F998AD5u,
    0x7ED33091u, 0x94013B3Fu, 0xE1CD63CAu, 0x0B1F6864u, 0xF7F3B302u, 0x1D21B8ACu,
    0x68EDE059u, 0x823FEBF7u, 0x837551B3u, 0x69A75A1Du, 0x1C6B02E8u, 0xF6B90946u,
    0x1EFE7660u, 0xF42C7DCEu, 0x81E0253Bu, 0x6B322E95u, 0x6A7894D1u, 0x80AA9F7Fu,
    0xF566C78Au, 0x1FB4CC24u, 0x6F527DC1u, 0x8580766Fu, 0xF04C2E9Au, 0x1A9E2534u,
    0x1BD49F70u, 0xF10694DEu, 0x84CACC2Bu, 0x6E18C785u, 0x865FB8A3u, 0x6C8DB30Du,
    0x1941EBF8u, 0xF393E056u, 0xF2D95A12u, 0x180B51BCu, 0x6DC70949u, 0x871502E7u,
    0x8C0A6A83u, 0x66D8612Du, 0x131439D8u, 0xF9C63276u, 0xF88C8832u, 0x125E839Cu,
    0x6792DB69u, 0x8D40D0C7u, 0x6507AFE1u, 0x8FD5A44Fu, 0xFA19FCBAu, 0x10CBF714u,
    0x11814D50u, 0xFB5346FEu, 0x8E9F1E0Bu, 0x644D15A5u, 0x14ABA440u, 0xFE79AFEEu,
    0x8BB5F71Bu, 0x6167FCB5u, 0x602D46F1u, 0x8AFF4D5Fu, 0xFF3315AAu, 0x15E11E04u,
    0xFDA66122u, 0x17746A8Cu, 0x62B83279u, 0x886A39D7u, 0x89208393u, 0x63F2883Du,
    0x163ED0C8u, 0xFCECDB66u, 0xA55D2203u, 0x4F8F29ADu, 0x3A437158u, 0xD0917AF6u,
    0xD1DBC0B2u, 0x3B09CB1Cu, 0x4EC593E9u, 0xA4179847u, 0x4C50E761u, 0xA682ECCFu,
    0xD34EB43Au, 0x399CBF94u, 0x38D605D0u, 0xD2040E7Eu, 0xA7C8568Bu, 0x4D1A5D25u,
    0x3DFCECC0u, 0xD72EE76Eu, 0xA2E2BF9Bu, 0x4830B435u, 0x497A0E71u, 0xA3A805DFu,
    0xD6645D2Au, 0x3CB65684u, 0xD4F129A2u, 0x3E23220Cu, 0x4BEF7AF9u, 0xA13D7157u,
    0xA077CB13u, 0x4AA5C0BDu, 0x3F699848u, 0xD5BB93E6u, 0xDEA4FB82u, 0x3476F02Cu,
    0x41BAA8D9u, 0xAB68A377u, 0xAA221933u, 0x40F0129Du, 0x353C4A68u, 0xDFEE41C6u,
    0x37A93EE0u, 0xDD7B354Eu, 0xA8B76DBBu, 0x42656615u, 0x432FDC51u, 0xA9FDD7FFu,
    0xDC318F0Au, 0x36E384A4u, 0x46053541u, 0xACD73EEFu, 0xD91B661Au, 0x33C96DB4u,
    0x3283D7F0u, 0xD851DC5Eu, 0xAD9D84ABu, 0x474F8F05u, 0xAF08F023u, 0x45DAFB8Du,
    0x3016A378u, 0xDAC4A8D6u, 0xDB8E1292u, 0x315C193Cu, 0x449041C9u, 0xAE424A67u,
    0x52AE9101u, 0xB87C9AAFu, 0xCDB0C25Au, 0x2762C9F4u, 0x262873B0u, 0xCCFA781Eu,
    0xB93620EBu, 0x53E42B45u, 0xBBA35463u, 0x51715FCDu, 0x24BD0738u, 0xCE6F0C96u,
    0xCF25B6D2u, 0x25F7BD7Cu, 0x503BE589u, 0xBAE9EE27u, 0xCA0F5FC2u, 0x20DD546Cu,
    0x55110C99u, 0xBFC30737u, 0xBE89BD73u, 0x545BB6DDu, 0x2197EE28u, 0xCB45E586u,
    0x23029AA0u, 0xC9D0910Eu, 0xBC1CC9FBu, 0x56CEC255u, 0x57847811u, 0xBD5673BFu,
    0xC89A2B4Au, 0x224820E4u, 0x29574880u, 0xC385432Eu, 0xB6491BDBu, 0x5C9B1075u,
    0x5DD1AA31u, 0xB703A19Fu, 0xC2CFF96Au, 0x281DF2C4u, 0xC05A8DE2u, 0x2A88864Cu,
    0x5F44DEB9u, 0xB596D517u, 0xB4DC6F53u, 0x5E0E64FDu, 0x2BC23C08u, 0xC11037A6u,
    0xB1F68643u, 0x5B248DEDu, 0x2EE8D518u, 0xC43ADEB6u, 0xC57064F2u, 0x2FA26F5Cu,
    0x5A6E37A9u, 0xB0BC3C07u, 0x58FB4321u, 0xB229488Fu, 0xC7E5107Au, 0x2D371BD4u,
    0x2C7DA190u, 0xC6AFAA3Eu, 0xB363F2CBu, 0x59B1F965u,
};
inline uint32_t crcShardTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
