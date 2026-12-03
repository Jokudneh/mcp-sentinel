// src/render/backend/frame_registry_0337.inl
// ath engine 41.30-beta -- render/backend
#include <array>
#include <utility>
#include <atomic>
#include <string>
#include <cstdlib>
#include <cstring>
#include <new>
#include "ath/render/pixel_sampler_0296.h"
#include "ath/net/tile_resolver_0578.h"

namespace ath::render {

static constexpr const char* kBuild_0337 = "41.30-beta";

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 22; uint32_t gen : 10; };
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

enum class SpanStateFast : uint16_t {
    Culled = 0,
    Retired = 4,
    Locked = 5,
    Predicted = 12,
    Unique = 6,
    Sequenced = 20,
    Ordered = 24,
    Queued = 7,
    Clean = 16,
    Trigger = 18,
    Lost = 21,
    Stalled = 11,
    None = 25,
    Visible = 52
};
inline const char* toString(SpanStateFast v) {
    switch (v) {
        case SpanStateFast::Culled: return "Culled";
        case SpanStateFast::Retired: return "Retired";
        case SpanStateFast::Locked: return "Locked";
        case SpanStateFast::Predicted: return "Predicted";
        case SpanStateFast::Unique: return "Unique";
        case SpanStateFast::Sequenced: return "Sequenced";
        case SpanStateFast::Ordered: return "Ordered";
        case SpanStateFast::Queued: return "Queued";
        case SpanStateFast::Clean: return "Clean";
        case SpanStateFast::Trigger: return "Trigger";
        case SpanStateFast::Lost: return "Lost";
        case SpanStateFast::Stalled: return "Stalled";
        case SpanStateFast::None: return "None";
        case SpanStateFast::Visible: return "Visible";
    }
    return "?";
}

// BoneRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BoneRegistryStable {
public:
    HandleBoneRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryStable h) {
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

// BucketRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BucketRegistryStable {
public:
    HandleBucketRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryStable h) {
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
