// src/render/passes/fence_cache_06e3.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <mutex>
#include <memory>
#include <cstdlib>
#include <string>
#include <vector>
#include <utility>
#include <array>
#include <cstddef>
#include <new>
#include "ath/render/region_tracker_0adc.h"

namespace ath::render {

static constexpr const char* kBuild_06e3 = "41.30-beta";

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x7B4B2A4Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA7479197u; k = (k << 13) | (k >> 19); k *= 0xBDA54B23u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5AE16052u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA7479197u; t = (t << 13) | (t >> 19); t *= 0xBDA54B23u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorKind : uint16_t {
    Visible = 0,
    Active = 2,
    Unique = 4,
    Streaming = 6,
    Resident = 8,
    Interpolated = 5,
    Evicted = 24,
    Shared = 28,
    Looping = 32,
    Faded = 36,
    Unreliable = 10,
    Pending = 11,
    Ducked = 12
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Visible: return "Visible";
        case CursorKind::Active: return "Active";
        case CursorKind::Unique: return "Unique";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Interpolated: return "Interpolated";
        case CursorKind::Evicted: return "Evicted";
        case CursorKind::Shared: return "Shared";
        case CursorKind::Looping: return "Looping";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Unreliable: return "Unreliable";
        case CursorKind::Pending: return "Pending";
        case CursorKind::Ducked: return "Ducked";
    }
    return "?";
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// BatchRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BatchRegistryFast {
public:
    HandleBatchRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryFast h) {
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

// HandleTable: reflected CRC table for polynomial 0x7B573EDB.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x632C7006u, 0x30F69DBBu, 0x53DAEDBDu, 0x61ED3B76u, 0x02C14B70u,
    0x511BA6CDu, 0x3237D6CBu, 0x35740B5Bu, 0x56587B5Du, 0x058296E0u, 0x66AEE6E6u,
    0x5499302Du, 0x37B5402Bu, 0x646FAD96u, 0x0743DD90u, 0x6AE816B6u, 0x09C466B0u,
    0x5A1E8B0Du, 0x3932FB0Bu, 0x0B052DC0u, 0x68295DC6u, 0x3BF3B07Bu, 0x58DFC07Du,
    0x5F9C1DEDu, 0x3CB06DEBu, 0x6F6A8056u, 0x0C46F050u, 0x3E71269Bu, 0x5D5D569Du,
    0x0E87BB20u, 0x6DABCB26u, 0x237E50DBu, 0x405220DDu, 0x1388CD60u, 0x70A4BD66u,
    0x42936BADu, 0x21BF1BABu, 0x7265F616u, 0x11498610u, 0x160A5B80u, 0x75262B86u,
    0x26FCC63Bu, 0x45D0B63Du, 0x77E760F6u, 0x14CB10F0u, 0x4711FD4Du, 0x243D8D4Bu,
    0x4996466Du, 0x2ABA366Bu, 0x7960DBD6u, 0x1A4CABD0u, 0x287B7D1Bu, 0x4B570D1Du,
    0x188DE0A0u, 0x7BA190A6u, 0x7CE24D36u, 0x1FCE3D30u, 0x4C14D08Du, 0x2F38A08Bu,
    0x1D0F7640u, 0x7E230646u, 0x2DF9EBFBu, 0x4ED59BFDu, 0x46FCA1B6u, 0x25D0D1B0u,
    0x760A3C0Du, 0x15264C0Bu, 0x27119AC0u, 0x443DEAC6u, 0x17E7077Bu, 0x74CB777Du,
    0x7388AAEDu, 0x10A4DAEBu, 0x437E3756u, 0x20524750u, 0x1265919Bu, 0x7149E19Du,
    0x22930C20u, 0x41BF7C26u, 0x2C14B700u, 0x4F38C706u, 0x1CE22ABBu, 0x7FCE5ABDu,
    0x4DF98C76u, 0x2ED5FC70u, 0x7D0F11CDu, 0x1E2361CBu, 0x1960BC5Bu, 0x7A4CCC5Du,
    0x299621E0u, 0x4ABA51E6u, 0x788D872Du, 0x1BA1F72Bu, 0x487B1A96u, 0x2B576A90u,
    0x6582F16Du, 0x06AE816Bu, 0x55746CD6u, 0x36581CD0u, 0x046FCA1Bu, 0x6743BA1Du,
    0x349957A0u, 0x57B527A6u, 0x50F6FA36u, 0x33DA8A30u, 0x6000678Du, 0x032C178Bu,
    0x311BC140u, 0x5237B146u, 0x01ED5CFBu, 0x62C12CFDu, 0x0F6AE7DBu, 0x6C4697DDu,
    0x3F9C7A60u, 0x5CB00A66u, 0x6E87DCADu, 0x0DABACABu, 0x5E714116u, 0x3D5D3110u,
    0x3A1EEC80u, 0x59329C86u, 0x0AE8713Bu, 0x69C4013Du, 0x5BF3D7F6u, 0x38DFA7F0u,
    0x6B054A4Du, 0x08293A4Bu, 0x7B573EDBu, 0x187B4EDDu, 0x4BA1A360u, 0x288DD366u,
    0x1ABA05ADu, 0x799675ABu, 0x2A4C9816u, 0x4960E810u, 0x4E233580u, 0x2D0F4586u,
    0x7ED5A83Bu, 0x1DF9D83Du, 0x2FCE0EF6u, 0x4CE27EF0u, 0x1F38934Du, 0x7C14E34Bu,
    0x11BF286Du, 0x7293586Bu, 0x2149B5D6u, 0x4265C5D0u, 0x7052131Bu, 0x137E631Du,
    0x40A48EA0u, 0x2388FEA6u, 0x24CB2336u, 0x47E75330u, 0x143DBE8Du, 0x7711CE8Bu,
    0x45261840u, 0x260A6846u, 0x75D085FBu, 0x16FCF5FDu, 0x58296E00u, 0x3B051E06u,
    0x68DFF3BBu, 0x0BF383BDu, 0x39C45576u, 0x5AE82570u, 0x0932C8CDu, 0x6A1EB8CBu,
    0x6D5D655Bu, 0x0E71155Du, 0x5DABF8E0u, 0x3E8788E6u, 0x0CB05E2Du, 0x6F9C2E2Bu,
    0x3C46C396u, 0x5F6AB390u, 0x32C178B6u, 0x51ED08B0u, 0x0237E50Du, 0x611B950Bu,
    0x532C43C0u, 0x300033C6u, 0x63DADE7Bu, 0x00F6AE7Du, 0x07B573EDu, 0x649903EBu,
    0x3743EE56u, 0x546F9E50u, 0x6658489Bu, 0x0574389Du, 0x56AED520u, 0x3582A526u,
    0x3DAB9F6Du, 0x5E87EF6Bu, 0x0D5D02D6u, 0x6E7172D0u, 0x5C46A41Bu, 0x3F6AD41Du,
    0x6CB039A0u, 0x0F9C49A6u, 0x08DF9436u, 0x6BF3E430u, 0x3829098Du, 0x5B05798Bu,
    0x6932AF40u, 0x0A1EDF46u, 0x59C432FBu, 0x3AE842FDu, 0x574389DBu, 0x346FF9DDu,
    0x67B51460u, 0x04996466u, 0x36AEB2ADu, 0x5582C2ABu, 0x06582F16u, 0x65745F10u,
    0x62378280u, 0x011BF286u, 0x52C11F3Bu, 0x31ED6F3Du, 0x03DAB9F6u, 0x60F6C9F0u,
    0x332C244Du, 0x5000544Bu, 0x1ED5CFB6u, 0x7DF9BFB0u, 0x2E23520Du, 0x4D0F220Bu,
    0x7F38F4C0u, 0x1C1484C6u, 0x4FCE697Bu, 0x2CE2197Du, 0x2BA1C4EDu, 0x488DB4EBu,
    0x1B575956u, 0x787B2950u, 0x4A4CFF9Bu, 0x29608F9Du, 0x7ABA6220u, 0x19961226u,
    0x743DD900u, 0x1711A906u, 0x44CB44BBu, 0x27E734BDu, 0x15D0E276u, 0x76FC9270u,
    0x25267FCDu, 0x460A0FCBu, 0x4149D25Bu, 0x2265A25Du, 0x71BF4FE0u, 0x12933FE6u,
    0x20A4E92Du, 0x4388992Bu, 0x10527496u, 0x737E0490u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
