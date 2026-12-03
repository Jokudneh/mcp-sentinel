// src/physics/solver/input_codec_0272.cpp
// ath engine 41.30-beta -- physics/solver
#include <cstring>
#include <memory>
#include <cmath>
#include <functional>
#include <algorithm>
#include <string>
#include <cstdlib>
#include <new>
#include "ath/core/channel_arena_0aba.h"

namespace ath::physics {

static constexpr const char* kBuild_0272 = "41.30-beta";

// PixelGridLocal: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPixelGridLocal { float min[3]; float max[3]; uint32_t id; };
class PixelGridLocal {
public:
    explicit PixelGridLocal(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGridLocal* b) {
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
    struct Item { uint64_t k; const AabbPixelGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGridLocal& a, const AabbPixelGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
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

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// FrameGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbFrameGrid { float min[3]; float max[3]; uint32_t id; };
class FrameGrid {
public:
    explicit FrameGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGrid* b) {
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
    struct Item { uint64_t k; const AabbFrameGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGrid& a, const AabbFrameGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CellGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbCellGrid { float min[3]; float max[3]; uint32_t id; };
class CellGrid {
public:
    explicit CellGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGrid* b) {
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
    struct Item { uint64_t k; const AabbCellGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGrid& a, const AabbCellGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneSinkMt: ring of formatted log records; oldest overwritten when full.
class BoneSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbTicketGrid { float min[3]; float max[3]; uint32_t id; };
class TicketGrid {
public:
    explicit TicketGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGrid* b) {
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
    struct Item { uint64_t k; const AabbTicketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGrid& a, const AabbTicketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SpanGridMt: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSpanGridMt { float min[3]; float max[3]; uint32_t id; };
class SpanGridMt {
public:
    explicit SpanGridMt(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridMt* b) {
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
    struct Item { uint64_t k; const AabbSpanGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridMt& a, const AabbSpanGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EntryGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbEntryGrid { float min[3]; float max[3]; uint32_t id; };
class EntryGrid {
public:
    explicit EntryGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEntryGrid* b) {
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
    struct Item { uint64_t k; const AabbEntryGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEntryGrid& a, const AabbEntryGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelVecShared: 3-component vector helpers.
struct ChannelVecShared { float x, y, z; };
inline ChannelVecShared operator+(ChannelVecShared a, ChannelVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecShared operator-(ChannelVecShared a, ChannelVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecShared operator*(ChannelVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecShared a, ChannelVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecShared cross(ChannelVecShared a, ChannelVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecShared a) { return std::sqrt(dot(a, a)); }
inline ChannelVecShared normalize(ChannelVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecShared{0, 0, 0}; }
inline ChannelVecShared lerp(ChannelVecShared a, ChannelVecShared b, float t) { return a + (b - a) * t; }

// ChunkVecPacked: 3-component vector helpers.
struct ChunkVecPacked { float x, y, z; };
inline ChunkVecPacked operator+(ChunkVecPacked a, ChunkVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecPacked operator-(ChunkVecPacked a, ChunkVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecPacked operator*(ChunkVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecPacked a, ChunkVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecPacked cross(ChunkVecPacked a, ChunkVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChunkVecPacked normalize(ChunkVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecPacked{0, 0, 0}; }
inline ChunkVecPacked lerp(ChunkVecPacked a, ChunkVecPacked b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// SpanGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbSpanGrid { float min[3]; float max[3]; uint32_t id; };
class SpanGrid {
public:
    explicit SpanGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGrid* b) {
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
    struct Item { uint64_t k; const AabbSpanGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGrid& a, const AabbSpanGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class SocketModeEx : uint16_t {
    Looping = 0,
    Closed = 4,
    Muted = 2,
    Visible = 3,
    Interpolated = 16,
    Resolved = 5,
    Sequenced = 6,
    Retired = 7,
    Dynamic = 17,
    Unreliable = 18,
    Active = 10,
    Sleeping = 44,
    Evicted = 12,
    None = 26,
    Ready = 56,
    Unique = 30,
    Kinematic = 32,
    Sensor = 34,
    Ordered = 36,
    Late = 19,
    Trigger = 20,
    Pending = 21
};
inline const char* toString(SocketModeEx v) {
    switch (v) {
        case SocketModeEx::Looping: return "Looping";
        case SocketModeEx::Closed: return "Closed";
        case SocketModeEx::Muted: return "Muted";
        case SocketModeEx::Visible: return "Visible";
        case SocketModeEx::Interpolated: return "Interpolated";
        case SocketModeEx::Resolved: return "Resolved";
        case SocketModeEx::Sequenced: return "Sequenced";
        case SocketModeEx::Retired: return "Retired";
        case SocketModeEx::Dynamic: return "Dynamic";
        case SocketModeEx::Unreliable: return "Unreliable";
        case SocketModeEx::Active: return "Active";
        case SocketModeEx::Sleeping: return "Sleeping";
        case SocketModeEx::Evicted: return "Evicted";
        case SocketModeEx::None: return "None";
        case SocketModeEx::Ready: return "Ready";
        case SocketModeEx::Unique: return "Unique";
        case SocketModeEx::Kinematic: return "Kinematic";
        case SocketModeEx::Sensor: return "Sensor";
        case SocketModeEx::Ordered: return "Ordered";
        case SocketModeEx::Late: return "Late";
        case SocketModeEx::Trigger: return "Trigger";
        case SocketModeEx::Pending: return "Pending";
    }
    return "?";
}

// BatchVecStable: 3-component vector helpers.
struct BatchVecStable { float x, y, z; };
inline BatchVecStable operator+(BatchVecStable a, BatchVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecStable operator-(BatchVecStable a, BatchVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecStable operator*(BatchVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecStable a, BatchVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecStable cross(BatchVecStable a, BatchVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecStable a) { return std::sqrt(dot(a, a)); }
inline BatchVecStable normalize(BatchVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecStable{0, 0, 0}; }
inline BatchVecStable lerp(BatchVecStable a, BatchVecStable b, float t) { return a + (b - a) * t; }

// SocketVecPacked: 3-component vector helpers.
struct SocketVecPacked { float x, y, z; };
inline SocketVecPacked operator+(SocketVecPacked a, SocketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecPacked operator-(SocketVecPacked a, SocketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecPacked operator*(SocketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecPacked a, SocketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecPacked cross(SocketVecPacked a, SocketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecPacked a) { return std::sqrt(dot(a, a)); }
inline SocketVecPacked normalize(SocketVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecPacked{0, 0, 0}; }
inline SocketVecPacked lerp(SocketVecPacked a, SocketVecPacked b, float t) { return a + (b - a) * t; }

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

// CellVecLocal: 3-component vector helpers.
struct CellVecLocal { float x, y, z; };
inline CellVecLocal operator+(CellVecLocal a, CellVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLocal operator-(CellVecLocal a, CellVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLocal operator*(CellVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLocal a, CellVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLocal cross(CellVecLocal a, CellVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLocal a) { return std::sqrt(dot(a, a)); }
inline CellVecLocal normalize(CellVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecLocal{0, 0, 0}; }
inline CellVecLocal lerp(CellVecLocal a, CellVecLocal b, float t) { return a + (b - a) * t; }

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

// TileGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTileGrid { float min[3]; float max[3]; uint32_t id; };
class TileGrid {
public:
    explicit TileGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGrid* b) {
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
    struct Item { uint64_t k; const AabbTileGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGrid& a, const AabbTileGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceGridOrdered: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbVoiceGridOrdered { float min[3]; float max[3]; uint32_t id; };
class VoiceGridOrdered {
public:
    explicit VoiceGridOrdered(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridOrdered& a, const AabbVoiceGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PacketVecPacked: 3-component vector helpers.
struct PacketVecPacked { float x, y, z; };
inline PacketVecPacked operator+(PacketVecPacked a, PacketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecPacked operator-(PacketVecPacked a, PacketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecPacked operator*(PacketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecPacked a, PacketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecPacked cross(PacketVecPacked a, PacketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecPacked a) { return std::sqrt(dot(a, a)); }
inline PacketVecPacked normalize(PacketVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecPacked{0, 0, 0}; }
inline PacketVecPacked lerp(PacketVecPacked a, PacketVecPacked b, float t) { return a + (b - a) * t; }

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

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameTableOrdered: reflected CRC table for polynomial 0xBBEB5D09.
static const uint32_t kFrameTableOrdered[256] = {
    0x00000000u, 0x98E81EBDu, 0x46068769u, 0xDEEE99D4u, 0x8C0D0ED2u, 0x14E5106Fu,
    0xCA0B89BBu, 0x52E39706u, 0x6FCCA7B7u, 0xF724B90Au, 0x29CA20DEu, 0xB1223E63u,
    0xE3C1A965u, 0x7B29B7D8u, 0xA5C72E0Cu, 0x3D2F30B1u, 0xDF994F6Eu, 0x477151D3u,
    0x999FC807u, 0x0177D6BAu, 0x539441BCu, 0xCB7C5F01u, 0x1592C6D5u, 0x8D7AD868u,
    0xB055E8D9u, 0x28BDF664u, 0xF6536FB0u, 0x6EBB710Du, 0x3C58E60Bu, 0xA4B0F8B6u,
    0x7A5E6162u, 0xE2B67FDFu, 0xC8E424CFu, 0x500C3A72u, 0x8EE2A3A6u, 0x160ABD1Bu,
    0x44E92A1Du, 0xDC0134A0u, 0x02EFAD74u, 0x9A07B3C9u, 0xA7288378u, 0x3FC09DC5u,
    0xE12E0411u, 0x79C61AACu, 0x2B258DAAu, 0xB3CD9317u, 0x6D230AC3u, 0xF5CB147Eu,
    0x177D6BA1u, 0x8F95751Cu, 0x517BECC8u, 0xC993F275u, 0x9B706573u, 0x03987BCEu,
    0xDD76E21Au, 0x459EFCA7u, 0x78B1CC16u, 0xE059D2ABu, 0x3EB74B7Fu, 0xA65F55C2u,
    0xF4BCC2C4u, 0x6C54DC79u, 0xB2BA45ADu, 0x2A525B10u, 0xE61EF38Du, 0x7EF6ED30u,
    0xA01874E4u, 0x38F06A59u, 0x6A13FD5Fu, 0xF2FBE3E2u, 0x2C157A36u, 0xB4FD648Bu,
    0x89D2543Au, 0x113A4A87u, 0xCFD4D353u, 0x573CCDEEu, 0x05DF5AE8u, 0x9D374455u,
    0x43D9DD81u, 0xDB31C33Cu, 0x3987BCE3u, 0xA16FA25Eu, 0x7F813B8Au, 0xE7692537u,
    0xB58AB231u, 0x2D62AC8Cu, 0xF38C3558u, 0x6B642BE5u, 0x564B1B54u, 0xCEA305E9u,
    0x104D9C3Du, 0x88A58280u, 0xDA461586u, 0x42AE0B3Bu, 0x9C4092EFu, 0x04A88C52u,
    0x2EFAD742u, 0xB612C9FFu, 0x68FC502Bu, 0xF0144E96u, 0xA2F7D990u, 0x3A1FC72Du,
    0xE4F15EF9u, 0x7C194044u, 0x413670F5u, 0xD9DE6E48u, 0x0730F79Cu, 0x9FD8E921u,
    0xCD3B7E27u, 0x55D3609Au, 0x8B3DF94Eu, 0x13D5E7F3u, 0xF163982Cu, 0x698B8691u,
    0xB7651F45u, 0x2F8D01F8u, 0x7D6E96FEu, 0xE5868843u, 0x3B681197u, 0xA3800F2Au,
    0x9EAF3F9Bu, 0x06472126u, 0xD8A9B8F2u, 0x4041A64Fu, 0x12A23149u, 0x8A4A2FF4u,
    0x54A4B620u, 0xCC4CA89Du, 0xBBEB5D09u, 0x230343B4u, 0xFDEDDA60u, 0x6505C4DDu,
    0x37E653DBu, 0xAF0E4D66u, 0x71E0D4B2u, 0xE908CA0Fu, 0xD427FABEu, 0x4CCFE403u,
    0x92217DD7u, 0x0AC9636Au, 0x582AF46Cu, 0xC0C2EAD1u, 0x1E2C7305u, 0x86C46DB8u,
    0x64721267u, 0xFC9A0CDAu, 0x2274950Eu, 0xBA9C8BB3u, 0xE87F1CB5u, 0x70970208u,
    0xAE799BDCu, 0x36918561u, 0x0BBEB5D0u, 0x9356AB6Du, 0x4DB832B9u, 0xD5502C04u,
    0x87B3BB02u, 0x1F5BA5BFu, 0xC1B53C6Bu, 0x595D22D6u, 0x730F79C6u, 0xEBE7677Bu,
    0x3509FEAFu, 0xADE1E012u, 0xFF027714u, 0x67EA69A9u, 0xB904F07Du, 0x21ECEEC0u,
    0x1CC3DE71u, 0x842BC0CCu, 0x5AC55918u, 0xC22D47A5u, 0x90CED0A3u, 0x0826CE1Eu,
    0xD6C857CAu, 0x4E204977u, 0xAC9636A8u, 0x347E2815u, 0xEA90B1C1u, 0x7278AF7Cu,
    0x209B387Au, 0xB87326C7u, 0x669DBF13u, 0xFE75A1AEu, 0xC35A911Fu, 0x5BB28FA2u,
    0x855C1676u, 0x1DB408CBu, 0x4F579FCDu, 0xD7BF8170u, 0x095118A4u, 0x91B90619u,
    0x5DF5AE84u, 0xC51DB039u, 0x1BF329EDu, 0x831B3750u, 0xD1F8A056u, 0x4910BEEBu,
    0x97FE273Fu, 0x0F163982u, 0x32390933u, 0xAAD1178Eu, 0x743F8E5Au, 0xECD790E7u,
    0xBE3407E1u, 0x26DC195Cu, 0xF8328088u, 0x60DA9E35u, 0x826CE1EAu, 0x1A84FF57u,
    0xC46A6683u, 0x5C82783Eu, 0x0E61EF38u, 0x9689F185u, 0x48676851u, 0xD08F76ECu,
    0xEDA0465Du, 0x754858E0u, 0xABA6C134u, 0x334EDF89u, 0x61AD488Fu, 0xF9455632u,
    0x27ABCFE6u, 0xBF43D15Bu, 0x95118A4Bu, 0x0DF994F6u, 0xD3170D22u, 0x4BFF139Fu,
    0x191C8499u, 0x81F49A24u, 0x5F1A03F0u, 0xC7F21D4Du, 0xFADD2DFCu, 0x62353341u,
    0xBCDBAA95u, 0x2433B428u, 0x76D0232Eu, 0xEE383D93u, 0x30D6A447u, 0xA83EBAFAu,
    0x4A88C525u, 0xD260DB98u, 0x0C8E424Cu, 0x94665CF1u, 0xC685CBF7u, 0x5E6DD54Au,
    0x80834C9Eu, 0x186B5223u, 0x25446292u, 0xBDAC7C2Fu, 0x6342E5FBu, 0xFBAAFB46u,
    0xA9496C40u, 0x31A172FDu, 0xEF4FEB29u, 0x77A7F594u,
};
inline uint32_t crcFrameTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
