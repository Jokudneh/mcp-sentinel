// src/render/shaders/anchor_mixer_020f.cpp
// ath engine 41.30-beta -- render/shaders
#include <new>
#include <cstring>
#include <atomic>
#include <cstdlib>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_020f = "41.30-beta";

// EntrySinkSparse: ring of formatted log records; oldest overwritten when full.
class EntrySinkSparse {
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

enum class AnchorState : uint16_t {
    Trigger = 0,
    Kinematic = 1,
    Awake = 4,
    Duplicate = 3,
    Reliable = 8,
    Dirty = 5,
    Stalled = 6,
    Looping = 28,
    Dynamic = 32,
    Lost = 18,
    Sequenced = 40,
    Draining = 22,
    Streaming = 48,
    Authoritative = 52,
    Pending = 29,
    Resident = 30,
    Open = 64,
    Staged = 34
};
inline const char* toString(AnchorState v) {
    switch (v) {
        case AnchorState::Trigger: return "Trigger";
        case AnchorState::Kinematic: return "Kinematic";
        case AnchorState::Awake: return "Awake";
        case AnchorState::Duplicate: return "Duplicate";
        case AnchorState::Reliable: return "Reliable";
        case AnchorState::Dirty: return "Dirty";
        case AnchorState::Stalled: return "Stalled";
        case AnchorState::Looping: return "Looping";
        case AnchorState::Dynamic: return "Dynamic";
        case AnchorState::Lost: return "Lost";
        case AnchorState::Sequenced: return "Sequenced";
        case AnchorState::Draining: return "Draining";
        case AnchorState::Streaming: return "Streaming";
        case AnchorState::Authoritative: return "Authoritative";
        case AnchorState::Pending: return "Pending";
        case AnchorState::Resident: return "Resident";
        case AnchorState::Open: return "Open";
        case AnchorState::Staged: return "Staged";
    }
    return "?";
}

inline uint32_t hashSpanMixLinear(const void* data, size_t n, uint32_t seed = 0x1D68A231u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE6D9FA3u; k = (k << 12) | (k >> 20); k *= 0x19714051u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x53E70057u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE6D9FA3u; t = (t << 12) | (t >> 20); t *= 0x19714051u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
