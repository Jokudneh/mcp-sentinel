// include/ath/render/cursor_heap_023d.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <atomic>
#include <cmath>
#include <vector>
#include <new>
#include <array>
#include <string>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_023d = "41.30-beta";

// RegionSinkSparse: ring of formatted log records; oldest overwritten when full.
class RegionSinkSparse {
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

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

// LayerVecEx: 3-component vector helpers.
struct LayerVecEx { float x, y, z; };
inline LayerVecEx operator+(LayerVecEx a, LayerVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecEx operator-(LayerVecEx a, LayerVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecEx operator*(LayerVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecEx a, LayerVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecEx cross(LayerVecEx a, LayerVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecEx a) { return std::sqrt(dot(a, a)); }
inline LayerVecEx normalize(LayerVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecEx{0, 0, 0}; }
inline LayerVecEx lerp(LayerVecEx a, LayerVecEx b, float t) { return a + (b - a) * t; }

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 8; };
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

} // namespace ath::render
