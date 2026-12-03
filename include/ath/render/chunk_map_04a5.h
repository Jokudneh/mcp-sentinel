// include/ath/render/chunk_map_04a5.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <memory>
#include <cstdint>
#include <array>
#include <cstring>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_04a5 = "41.30-beta";

enum class TokenModePacked : uint16_t {
    Active = 0,
    Ordered = 4,
    Streaming = 2,
    Closed = 12,
    Visible = 8,
    Faded = 20,
    None = 6,
    Predicted = 7,
    Kinematic = 9,
    Resident = 10,
    Corrected = 40,
    Sequenced = 44,
    Retired = 48,
    OneShot = 52,
    Acked = 14,
    Lost = 15,
    Staged = 16,
    Clean = 17,
    Resolved = 18,
    Interpolated = 76,
    Locked = 21,
    Duplicate = 84,
    Authoritative = 45,
    Stalled = 92,
    Open = 24,
    Dirty = 25,
    Awake = 26,
    Idle = 54,
    Looping = 56,
    Culled = 58,
    Sleeping = 60,
    Pending = 124,
    Unreliable = 128
};
inline const char* toString(TokenModePacked v) {
    switch (v) {
        case TokenModePacked::Active: return "Active";
        case TokenModePacked::Ordered: return "Ordered";
        case TokenModePacked::Streaming: return "Streaming";
        case TokenModePacked::Closed: return "Closed";
        case TokenModePacked::Visible: return "Visible";
        case TokenModePacked::Faded: return "Faded";
        case TokenModePacked::None: return "None";
        case TokenModePacked::Predicted: return "Predicted";
        case TokenModePacked::Kinematic: return "Kinematic";
        case TokenModePacked::Resident: return "Resident";
        case TokenModePacked::Corrected: return "Corrected";
        case TokenModePacked::Sequenced: return "Sequenced";
        case TokenModePacked::Retired: return "Retired";
        case TokenModePacked::OneShot: return "OneShot";
        case TokenModePacked::Acked: return "Acked";
        case TokenModePacked::Lost: return "Lost";
        case TokenModePacked::Staged: return "Staged";
        case TokenModePacked::Clean: return "Clean";
        case TokenModePacked::Resolved: return "Resolved";
        case TokenModePacked::Interpolated: return "Interpolated";
        case TokenModePacked::Locked: return "Locked";
        case TokenModePacked::Duplicate: return "Duplicate";
        case TokenModePacked::Authoritative: return "Authoritative";
        case TokenModePacked::Stalled: return "Stalled";
        case TokenModePacked::Open: return "Open";
        case TokenModePacked::Dirty: return "Dirty";
        case TokenModePacked::Awake: return "Awake";
        case TokenModePacked::Idle: return "Idle";
        case TokenModePacked::Looping: return "Looping";
        case TokenModePacked::Culled: return "Culled";
        case TokenModePacked::Sleeping: return "Sleeping";
        case TokenModePacked::Pending: return "Pending";
        case TokenModePacked::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class SocketStateShared : uint16_t {
    Closed = 0,
    Shared = 2,
    OneShot = 3,
    Locked = 12,
    Resolved = 4,
    Ready = 20,
    Lost = 13,
    Idle = 28,
    Static = 16,
    Dynamic = 36,
    Visible = 10,
    Clean = 11,
    Unreliable = 48,
    Draining = 52,
    Reliable = 14,
    Queued = 15,
    Interpolated = 17,
    Kinematic = 68,
    Stalled = 18,
    Pending = 19,
    Unique = 40,
    Faded = 21,
    Active = 22,
    Corrected = 23,
    Late = 24,
    Sensor = 25
};
inline const char* toString(SocketStateShared v) {
    switch (v) {
        case SocketStateShared::Closed: return "Closed";
        case SocketStateShared::Shared: return "Shared";
        case SocketStateShared::OneShot: return "OneShot";
        case SocketStateShared::Locked: return "Locked";
        case SocketStateShared::Resolved: return "Resolved";
        case SocketStateShared::Ready: return "Ready";
        case SocketStateShared::Lost: return "Lost";
        case SocketStateShared::Idle: return "Idle";
        case SocketStateShared::Static: return "Static";
        case SocketStateShared::Dynamic: return "Dynamic";
        case SocketStateShared::Visible: return "Visible";
        case SocketStateShared::Clean: return "Clean";
        case SocketStateShared::Unreliable: return "Unreliable";
        case SocketStateShared::Draining: return "Draining";
        case SocketStateShared::Reliable: return "Reliable";
        case SocketStateShared::Queued: return "Queued";
        case SocketStateShared::Interpolated: return "Interpolated";
        case SocketStateShared::Kinematic: return "Kinematic";
        case SocketStateShared::Stalled: return "Stalled";
        case SocketStateShared::Pending: return "Pending";
        case SocketStateShared::Unique: return "Unique";
        case SocketStateShared::Faded: return "Faded";
        case SocketStateShared::Active: return "Active";
        case SocketStateShared::Corrected: return "Corrected";
        case SocketStateShared::Late: return "Late";
        case SocketStateShared::Sensor: return "Sensor";
    }
    return "?";
}

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class AnchorRegistry {
public:
    HandleAnchorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistry h) {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x7F07C561u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x326C3889u; k = (k << 15) | (k >> 17); k *= 0x8ECB63E9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF9E694A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x326C3889u; t = (t << 15) | (t >> 17); t *= 0x8ECB63E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableOrdered: reflected CRC table for polynomial 0xE6154259.
static const uint32_t kSpanTableOrdered[256] = {
    0x00000000u, 0xED10C3E3u, 0x160B0375u, 0xFB1BC096u, 0x2C1606EAu, 0xC106C509u,
    0x3A1D059Fu, 0xD70DC67Cu, 0x582C0DD4u, 0xB53CCE37u, 0x4E270EA1u, 0xA337CD42u,
    0x743A0B3Eu, 0x992AC8DDu, 0x6231084Bu, 0x8F21CBA8u, 0xB0581BA8u, 0x5D48D84Bu,
    0xA65318DDu, 0x4B43DB3Eu, 0x9C4E1D42u, 0x715EDEA1u, 0x8A451E37u, 0x6755DDD4u,
    0xE874167Cu, 0x0564D59Fu, 0xFE7F1509u, 0x136FD6EAu, 0xC4621096u, 0x2972D375u,
    0xD26913E3u, 0x3F79D000u, 0xAC9AB3E3u, 0x418A7000u, 0xBA91B096u, 0x57817375u,
    0x808CB509u, 0x6D9C76EAu, 0x9687B67Cu, 0x7B97759Fu, 0xF4B6BE37u, 0x19A67DD4u,
    0xE2BDBD42u, 0x0FAD7EA1u, 0xD8A0B8DDu, 0x35B07B3Eu, 0xCEABBBA8u, 0x23BB784Bu,
    0x1CC2A84Bu, 0xF1D26BA8u, 0x0AC9AB3Eu, 0xE7D968DDu, 0x30D4AEA1u, 0xDDC46D42u,
    0x26DFADD4u, 0xCBCF6E37u, 0x44EEA59Fu, 0xA9FE667Cu, 0x52E5A6EAu, 0xBFF56509u,
    0x68F8A375u, 0x85E86096u, 0x7EF3A000u, 0x93E363E3u, 0x951FE375u, 0x780F2096u,
    0x8314E000u, 0x6E0423E3u, 0xB909E59Fu, 0x5419267Cu, 0xAF02E6EAu, 0x42122509u,
    0xCD33EEA1u, 0x20232D42u, 0xDB38EDD4u, 0x36282E37u, 0xE125E84Bu, 0x0C352BA8u,
    0xF72EEB3Eu, 0x1A3E28DDu, 0x2547F8DDu, 0xC8573B3Eu, 0x334CFBA8u, 0xDE5C384Bu,
    0x0951FE37u, 0xE4413DD4u, 0x1F5AFD42u, 0xF24A3EA1u, 0x7D6BF509u, 0x907B36EAu,
    0x6B60F67Cu, 0x8670359Fu, 0x517DF3E3u, 0xBC6D3000u, 0x4776F096u, 0xAA663375u,
    0x39855096u, 0xD4959375u, 0x2F8E53E3u, 0xC29E9000u, 0x1593567Cu, 0xF883959Fu,
    0x03985509u, 0xEE8896EAu, 0x61A95D42u, 0x8CB99EA1u, 0x77A25E37u, 0x9AB29DD4u,
    0x4DBF5BA8u, 0xA0AF984Bu, 0x5BB458DDu, 0xB6A49B3Eu, 0x89DD4B3Eu, 0x64CD88DDu,
    0x9FD6484Bu, 0x72C68BA8u, 0xA5CB4DD4u, 0x48DB8E37u, 0xB3C04EA1u, 0x5ED08D42u,
    0xD1F146EAu, 0x3CE18509u, 0xC7FA459Fu, 0x2AEA867Cu, 0xFDE74000u, 0x10F783E3u,
    0xEBEC4375u, 0x06FC8096u, 0xE6154259u, 0x0B0581BAu, 0xF01E412Cu, 0x1D0E82CFu,
    0xCA0344B3u, 0x27138750u, 0xDC0847C6u, 0x31188425u, 0xBE394F8Du, 0x53298C6Eu,
    0xA8324CF8u, 0x45228F1Bu, 0x922F4967u, 0x7F3F8A84u, 0x84244A12u, 0x693489F1u,
    0x564D59F1u, 0xBB5D9A12u, 0x40465A84u, 0xAD569967u, 0x7A5B5F1Bu, 0x974B9CF8u,
    0x6C505C6Eu, 0x81409F8Du, 0x0E615425u, 0xE37197C6u, 0x186A5750u, 0xF57A94B3u,
    0x227752CFu, 0xCF67912Cu, 0x347C51BAu, 0xD96C9259u, 0x4A8FF1BAu, 0xA79F3259u,
    0x5C84F2CFu, 0xB194312Cu, 0x6699F750u, 0x8B8934B3u, 0x7092F425u, 0x9D8237C6u,
    0x12A3FC6Eu, 0xFFB33F8Du, 0x04A8FF1Bu, 0xE9B83CF8u, 0x3EB5FA84u, 0xD3A53967u,
    0x28BEF9F1u, 0xC5AE3A12u, 0xFAD7EA12u, 0x17C729F1u, 0xECDCE967u, 0x01CC2A84u,
    0xD6C1ECF8u, 0x3BD12F1Bu, 0xC0CAEF8Du, 0x2DDA2C6Eu, 0xA2FBE7C6u, 0x4FEB2425u,
    0xB4F0E4B3u, 0x59E02750u, 0x8EEDE12Cu, 0x63FD22CFu, 0x98E6E259u, 0x75F621BAu,
    0x730AA12Cu, 0x9E1A62CFu, 0x6501A259u, 0x881161BAu, 0x5F1CA7C6u, 0xB20C6425u,
    0x4917A4B3u, 0xA4076750u, 0x2B26ACF8u, 0xC6366F1Bu, 0x3D2DAF8Du, 0xD03D6C6Eu,
    0x0730AA12u, 0xEA2069F1u, 0x113BA967u, 0xFC2B6A84u, 0xC352BA84u, 0x2E427967u,
    0xD559B9F1u, 0x38497A12u, 0xEF44BC6Eu, 0x02547F8Du, 0xF94FBF1Bu, 0x145F7CF8u,
    0x9B7EB750u, 0x766E74B3u, 0x8D75B425u, 0x606577C6u, 0xB768B1BAu, 0x5A787259u,
    0xA163B2CFu, 0x4C73712Cu, 0xDF9012CFu, 0x3280D12Cu, 0xC99B11BAu, 0x248BD259u,
    0xF3861425u, 0x1E96D7C6u, 0xE58D1750u, 0x089DD4B3u, 0x87BC1F1Bu, 0x6AACDCF8u,
    0x91B71C6Eu, 0x7CA7DF8Du, 0xABAA19F1u, 0x46BADA12u, 0xBDA11A84u, 0x50B1D967u,
    0x6FC80967u, 0x82D8CA84u, 0x79C30A12u, 0x94D3C9F1u, 0x43DE0F8Du, 0xAECECC6Eu,
    0x55D50CF8u, 0xB8C5CF1Bu, 0x37E404B3u, 0xDAF4C750u, 0x21EF07C6u, 0xCCFFC425u,
    0x1BF20259u, 0xF6E2C1BAu, 0x0DF9012Cu, 0xE0E9C2CFu,
};
inline uint32_t crcSpanTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xE35455C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0F804EAFu; k = (k << 16) | (k >> 16); k *= 0x0CB96E5Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x62FE5C68u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0F804EAFu; t = (t << 16) | (t >> 16); t *= 0x0CB96E5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
