// src/physics/solver/frame_queue_015b.cpp
// ath engine 41.30-beta -- physics/solver
#include <cstddef>
#include <cmath>
#include <memory>
#include <cstdint>
#include <functional>
#include <string>
#include <mutex>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_015b = "41.30-beta";

// HandleGridFast: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbHandleGridFast { float min[3]; float max[3]; uint32_t id; };
class HandleGridFast {
public:
    explicit HandleGridFast(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbHandleGridFast* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbHandleGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbHandleGridFast& a, const AabbHandleGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TokenVecLocal: 3-component vector helpers.
struct TokenVecLocal { float x, y, z; };
inline TokenVecLocal operator+(TokenVecLocal a, TokenVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLocal operator-(TokenVecLocal a, TokenVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLocal operator*(TokenVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLocal a, TokenVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLocal cross(TokenVecLocal a, TokenVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLocal a) { return std::sqrt(dot(a, a)); }
inline TokenVecLocal normalize(TokenVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecLocal{0, 0, 0}; }
inline TokenVecLocal lerp(TokenVecLocal a, TokenVecLocal b, float t) { return a + (b - a) * t; }

// GlyphVecSparse: 3-component vector helpers.
struct GlyphVecSparse { float x, y, z; };
inline GlyphVecSparse operator+(GlyphVecSparse a, GlyphVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecSparse operator-(GlyphVecSparse a, GlyphVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecSparse operator*(GlyphVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecSparse a, GlyphVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecSparse cross(GlyphVecSparse a, GlyphVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecSparse a) { return std::sqrt(dot(a, a)); }
inline GlyphVecSparse normalize(GlyphVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecSparse{0, 0, 0}; }
inline GlyphVecSparse lerp(GlyphVecSparse a, GlyphVecSparse b, float t) { return a + (b - a) * t; }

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

// VoiceGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbVoiceGridLinear { float min[3]; float max[3]; uint32_t id; };
class VoiceGridLinear {
public:
    explicit VoiceGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridLinear* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbVoiceGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridLinear& a, const AabbVoiceGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// PacketGridMt: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbPacketGridMt { float min[3]; float max[3]; uint32_t id; };
class PacketGridMt {
public:
    explicit PacketGridMt(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGridMt* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbPacketGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGridMt& a, const AabbPacketGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneVecMt: 3-component vector helpers.
struct BoneVecMt { float x, y, z; };
inline BoneVecMt operator+(BoneVecMt a, BoneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecMt operator-(BoneVecMt a, BoneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecMt operator*(BoneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecMt a, BoneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecMt cross(BoneVecMt a, BoneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecMt a) { return std::sqrt(dot(a, a)); }
inline BoneVecMt normalize(BoneVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecMt{0, 0, 0}; }
inline BoneVecMt lerp(BoneVecMt a, BoneVecMt b, float t) { return a + (b - a) * t; }

// BoneVecPacked: 3-component vector helpers.
struct BoneVecPacked { float x, y, z; };
inline BoneVecPacked operator+(BoneVecPacked a, BoneVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecPacked operator-(BoneVecPacked a, BoneVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecPacked operator*(BoneVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecPacked a, BoneVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecPacked cross(BoneVecPacked a, BoneVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecPacked a) { return std::sqrt(dot(a, a)); }
inline BoneVecPacked normalize(BoneVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecPacked{0, 0, 0}; }
inline BoneVecPacked lerp(BoneVecPacked a, BoneVecPacked b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// InputSinkEx: ring of formatted log records; oldest overwritten when full.
class InputSinkEx {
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

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class SpanModeShared : uint16_t {
    Corrected = 0,
    Closed = 1,
    Dirty = 4,
    Stalled = 12,
    Draining = 5,
    Streaming = 6,
    Unique = 7,
    Ready = 14,
    Reliable = 32,
    Visible = 18,
    Ducked = 40,
    Sleeping = 44,
    Resident = 48,
    Sequenced = 13,
    Duplicate = 15,
    Kinematic = 60,
    Ordered = 64,
    Open = 17,
    Lost = 19,
    Awake = 38,
    Shared = 20,
    Sensor = 21,
    Clean = 88
};
inline const char* toString(SpanModeShared v) {
    switch (v) {
        case SpanModeShared::Corrected: return "Corrected";
        case SpanModeShared::Closed: return "Closed";
        case SpanModeShared::Dirty: return "Dirty";
        case SpanModeShared::Stalled: return "Stalled";
        case SpanModeShared::Draining: return "Draining";
        case SpanModeShared::Streaming: return "Streaming";
        case SpanModeShared::Unique: return "Unique";
        case SpanModeShared::Ready: return "Ready";
        case SpanModeShared::Reliable: return "Reliable";
        case SpanModeShared::Visible: return "Visible";
        case SpanModeShared::Ducked: return "Ducked";
        case SpanModeShared::Sleeping: return "Sleeping";
        case SpanModeShared::Resident: return "Resident";
        case SpanModeShared::Sequenced: return "Sequenced";
        case SpanModeShared::Duplicate: return "Duplicate";
        case SpanModeShared::Kinematic: return "Kinematic";
        case SpanModeShared::Ordered: return "Ordered";
        case SpanModeShared::Open: return "Open";
        case SpanModeShared::Lost: return "Lost";
        case SpanModeShared::Awake: return "Awake";
        case SpanModeShared::Shared: return "Shared";
        case SpanModeShared::Sensor: return "Sensor";
        case SpanModeShared::Clean: return "Clean";
    }
    return "?";
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

enum class TileKindSparse : uint16_t {
    Idle = 0,
    Interpolated = 2,
    Static = 4,
    Trigger = 6,
    Dirty = 5,
    Pending = 7,
    Unique = 8,
    Late = 9,
    Kinematic = 16,
    Unreliable = 10,
    Corrected = 11,
    Ready = 22,
    Retired = 12,
    Closed = 52,
    Queued = 28
};
inline const char* toString(TileKindSparse v) {
    switch (v) {
        case TileKindSparse::Idle: return "Idle";
        case TileKindSparse::Interpolated: return "Interpolated";
        case TileKindSparse::Static: return "Static";
        case TileKindSparse::Trigger: return "Trigger";
        case TileKindSparse::Dirty: return "Dirty";
        case TileKindSparse::Pending: return "Pending";
        case TileKindSparse::Unique: return "Unique";
        case TileKindSparse::Late: return "Late";
        case TileKindSparse::Kinematic: return "Kinematic";
        case TileKindSparse::Unreliable: return "Unreliable";
        case TileKindSparse::Corrected: return "Corrected";
        case TileKindSparse::Ready: return "Ready";
        case TileKindSparse::Retired: return "Retired";
        case TileKindSparse::Closed: return "Closed";
        case TileKindSparse::Queued: return "Queued";
    }
    return "?";
}

// LaneVecLinear: 3-component vector helpers.
struct LaneVecLinear { float x, y, z; };
inline LaneVecLinear operator+(LaneVecLinear a, LaneVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecLinear operator-(LaneVecLinear a, LaneVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecLinear operator*(LaneVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecLinear a, LaneVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecLinear cross(LaneVecLinear a, LaneVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecLinear a) { return std::sqrt(dot(a, a)); }
inline LaneVecLinear normalize(LaneVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecLinear{0, 0, 0}; }
inline LaneVecLinear lerp(LaneVecLinear a, LaneVecLinear b, float t) { return a + (b - a) * t; }

// RegionVecLocal: 3-component vector helpers.
struct RegionVecLocal { float x, y, z; };
inline RegionVecLocal operator+(RegionVecLocal a, RegionVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLocal operator-(RegionVecLocal a, RegionVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLocal operator*(RegionVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLocal a, RegionVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLocal cross(RegionVecLocal a, RegionVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLocal a) { return std::sqrt(dot(a, a)); }
inline RegionVecLocal normalize(RegionVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecLocal{0, 0, 0}; }
inline RegionVecLocal lerp(RegionVecLocal a, RegionVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
