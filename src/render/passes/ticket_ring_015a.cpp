// src/render/passes/ticket_ring_015a.cpp
// ath engine 41.30-beta -- render/passes
#include <cstddef>
#include <condition_variable>
#include <mutex>
#include <array>
#include <thread>
#include <atomic>
#include <cstring>
#include <string>
#include "ath/render/ticket_ring_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_015a = "41.30-beta";

// CursorTable: reflected CRC table for polynomial 0x27D8F579.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x37A71506u, 0x20FFC0FFu, 0x1758D5F9u, 0x0E4E6B0Du, 0x39E97E0Bu,
    0x2EB1ABF2u, 0x1916BEF4u, 0x1C9CD61Au, 0x2B3BC31Cu, 0x3C6316E5u, 0x0BC403E3u,
    0x12D2BD17u, 0x2575A811u, 0x322D7DE8u, 0x058A68EEu, 0x3939AC34u, 0x0E9EB932u,
    0x19C66CCBu, 0x2E6179CDu, 0x3777C739u, 0x00D0D23Fu, 0x178807C6u, 0x202F12C0u,
    0x25A57A2Eu, 0x12026F28u, 0x055ABAD1u, 0x32FDAFD7u, 0x2BEB1123u, 0x1C4C0425u,
    0x0B14D1DCu, 0x3CB3C4DAu, 0x3DC2B29Bu, 0x0A65A79Du, 0x1D3D7264u, 0x2A9A6762u,
    0x338CD996u, 0x042BCC90u, 0x13731969u, 0x24D40C6Fu, 0x215E6481u, 0x16F97187u,
    0x01A1A47Eu, 0x3606B178u, 0x2F100F8Cu, 0x18B71A8Au, 0x0FEFCF73u, 0x3848DA75u,
    0x04FB1EAFu, 0x335C0BA9u, 0x2404DE50u, 0x13A3CB56u, 0x0AB575A2u, 0x3D1260A4u,
    0x2A4AB55Du, 0x1DEDA05Bu, 0x1867C8B5u, 0x2FC0DDB3u, 0x3898084Au, 0x0F3F1D4Cu,
    0x1629A3B8u, 0x218EB6BEu, 0x36D66347u, 0x01717641u, 0x34348FC5u, 0x03939AC3u,
    0x14CB4F3Au, 0x236C5A3Cu, 0x3A7AE4C8u, 0x0DDDF1CEu, 0x1A852437u, 0x2D223131u,
    0x28A859DFu, 0x1F0F4CD9u, 0x08579920u, 0x3FF08C26u, 0x26E632D2u, 0x114127D4u,
    0x0619F22Du, 0x31BEE72Bu, 0x0D0D23F1u, 0x3AAA36F7u, 0x2DF2E30Eu, 0x1A55F608u,
    0x034348FCu, 0x34E45DFAu, 0x23BC8803u, 0x141B9D05u, 0x1191F5EBu, 0x2636E0EDu,
    0x316E3514u, 0x06C92012u, 0x1FDF9EE6u, 0x28788BE0u, 0x3F205E19u, 0x08874B1Fu,
    0x09F63D5Eu, 0x3E512858u, 0x2909FDA1u, 0x1EAEE8A7u, 0x07B85653u, 0x301F4355u,
    0x274796ACu, 0x10E083AAu, 0x156AEB44u, 0x22CDFE42u, 0x35952BBBu, 0x02323EBDu,
    0x1B248049u, 0x2C83954Fu, 0x3BDB40B6u, 0x0C7C55B0u, 0x30CF916Au, 0x0768846Cu,
    0x10305195u, 0x27974493u, 0x3E81FA67u, 0x0926EF61u, 0x1E7E3A98u, 0x29D92F9Eu,
    0x2C534770u, 0x1BF45276u, 0x0CAC878Fu, 0x3B0B9289u, 0x221D2C7Du, 0x15BA397Bu,
    0x02E2EC82u, 0x3545F984u, 0x27D8F579u, 0x107FE07Fu, 0x07273586u, 0x30802080u,
    0x29969E74u, 0x1E318B72u, 0x09695E8Bu, 0x3ECE4B8Du, 0x3B442363u, 0x0CE33665u,
    0x1BBBE39Cu, 0x2C1CF69Au, 0x350A486Eu, 0x02AD5D68u, 0x15F58891u, 0x22529D97u,
    0x1EE1594Du, 0x29464C4Bu, 0x3E1E99B2u, 0x09B98CB4u, 0x10AF3240u, 0x27082746u,
    0x3050F2BFu, 0x07F7E7B9u, 0x027D8F57u, 0x35DA9A51u, 0x22824FA8u, 0x15255AAEu,
    0x0C33E45Au, 0x3B94F15Cu, 0x2CCC24A5u, 0x1B6B31A3u, 0x1A1A47E2u, 0x2DBD52E4u,
    0x3AE5871Du, 0x0D42921Bu, 0x14542CEFu, 0x23F339E9u, 0x34ABEC10u, 0x030CF916u,
    0x068691F8u, 0x312184FEu, 0x26795107u, 0x11DE4401u, 0x08C8FAF5u, 0x3F6FEFF3u,
    0x28373A0Au, 0x1F902F0Cu, 0x2323EBD6u, 0x1484FED0u, 0x03DC2B29u, 0x347B3E2Fu,
    0x2D6D80DBu, 0x1ACA95DDu, 0x0D924024u, 0x3A355522u, 0x3FBF3DCCu, 0x081828CAu,
    0x1F40FD33u, 0x28E7E835u, 0x31F156C1u, 0x065643C7u, 0x110E963Eu, 0x26A98338u,
    0x13EC7ABCu, 0x244B6FBAu, 0x3313BA43u, 0x04B4AF45u, 0x1DA211B1u, 0x2A0504B7u,
    0x3D5DD14Eu, 0x0AFAC448u, 0x0F70ACA6u, 0x38D7B9A0u, 0x2F8F6C59u, 0x1828795Fu,
    0x013EC7ABu, 0x3699D2ADu, 0x21C10754u, 0x16661252u, 0x2AD5D688u, 0x1D72C38Eu,
    0x0A2A1677u, 0x3D8D0371u, 0x249BBD85u, 0x133CA883u, 0x04647D7Au, 0x33C3687Cu,
    0x36490092u, 0x01EE1594u, 0x16B6C06Du, 0x2111D56Bu, 0x38076B9Fu, 0x0FA07E99u,
    0x18F8AB60u, 0x2F5FBE66u, 0x2E2EC827u, 0x1989DD21u, 0x0ED108D8u, 0x39761DDEu,
    0x2060A32Au, 0x17C7B62Cu, 0x009F63D5u, 0x373876D3u, 0x32B21E3Du, 0x05150B3Bu,
    0x124DDEC2u, 0x25EACBC4u, 0x3CFC7530u, 0x0B5B6036u, 0x1C03B5CFu, 0x2BA4A0C9u,
    0x17176413u, 0x20B07115u, 0x37E8A4ECu, 0x004FB1EAu, 0x19590F1Eu, 0x2EFE1A18u,
    0x39A6CFE1u, 0x0E01DAE7u, 0x0B8BB209u, 0x3C2CA70Fu, 0x2B7472F6u, 0x1CD367F0u,
    0x05C5D904u, 0x3262CC02u, 0x253A19FBu, 0x129D0CFDu,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkVecDense: 3-component vector helpers.
struct ChunkVecDense { float x, y, z; };
inline ChunkVecDense operator+(ChunkVecDense a, ChunkVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecDense operator-(ChunkVecDense a, ChunkVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecDense operator*(ChunkVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecDense a, ChunkVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecDense cross(ChunkVecDense a, ChunkVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecDense a) { return std::sqrt(dot(a, a)); }
inline ChunkVecDense normalize(ChunkVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecDense{0, 0, 0}; }
inline ChunkVecDense lerp(ChunkVecDense a, ChunkVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMixPacked(const void* data, size_t n, uint32_t seed = 0xAE750DB0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x57C2581Bu; k = (k << 12) | (k >> 20); k *= 0x07236FF7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2EF7A564u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x57C2581Bu; t = (t << 12) | (t >> 20); t *= 0x07236FF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryStable { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class ContactRegistryStable {
public:
    HandleContactRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryStable h) {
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

inline uint32_t hashBucketMixLocal(const void* data, size_t n, uint32_t seed = 0x3DF93570u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB37A58FDu; k = (k << 13) | (k >> 19); k *= 0xF80C2B7Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0E1A8B92u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB37A58FDu; t = (t << 13) | (t >> 19); t *= 0xF80C2B7Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionStateMt : uint16_t {
    Predicted = 0,
    Resolved = 2,
    Streaming = 4,
    Ducked = 3,
    Trigger = 8,
    Sleeping = 10,
    Resident = 6,
    Clean = 7,
    Culled = 16,
    Queued = 9,
    OneShot = 11,
    Late = 22,
    Kinematic = 12,
    Authoritative = 52,
    Occluded = 56,
    Dirty = 15,
    Ordered = 17,
    Looping = 18,
    Stalled = 72,
    Idle = 19,
    Awake = 20,
    Muted = 21,
    Pending = 23,
    Shared = 46,
    Acked = 24,
    Staged = 100,
    Locked = 53,
    Open = 27,
    None = 112,
    Reliable = 29,
    Active = 30
};
inline const char* toString(RegionStateMt v) {
    switch (v) {
        case RegionStateMt::Predicted: return "Predicted";
        case RegionStateMt::Resolved: return "Resolved";
        case RegionStateMt::Streaming: return "Streaming";
        case RegionStateMt::Ducked: return "Ducked";
        case RegionStateMt::Trigger: return "Trigger";
        case RegionStateMt::Sleeping: return "Sleeping";
        case RegionStateMt::Resident: return "Resident";
        case RegionStateMt::Clean: return "Clean";
        case RegionStateMt::Culled: return "Culled";
        case RegionStateMt::Queued: return "Queued";
        case RegionStateMt::OneShot: return "OneShot";
        case RegionStateMt::Late: return "Late";
        case RegionStateMt::Kinematic: return "Kinematic";
        case RegionStateMt::Authoritative: return "Authoritative";
        case RegionStateMt::Occluded: return "Occluded";
        case RegionStateMt::Dirty: return "Dirty";
        case RegionStateMt::Ordered: return "Ordered";
        case RegionStateMt::Looping: return "Looping";
        case RegionStateMt::Stalled: return "Stalled";
        case RegionStateMt::Idle: return "Idle";
        case RegionStateMt::Awake: return "Awake";
        case RegionStateMt::Muted: return "Muted";
        case RegionStateMt::Pending: return "Pending";
        case RegionStateMt::Shared: return "Shared";
        case RegionStateMt::Acked: return "Acked";
        case RegionStateMt::Staged: return "Staged";
        case RegionStateMt::Locked: return "Locked";
        case RegionStateMt::Open: return "Open";
        case RegionStateMt::None: return "None";
        case RegionStateMt::Reliable: return "Reliable";
        case RegionStateMt::Active: return "Active";
    }
    return "?";
}

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

enum class RegionStateEx : uint16_t {
    Active = 0,
    Duplicate = 4,
    Muted = 2,
    Dirty = 3,
    Shared = 5,
    Staged = 6,
    Sequenced = 7,
    Late = 8,
    Acked = 16,
    Resolved = 18,
    Draining = 10,
    Locked = 11,
    Resident = 12,
    Awake = 52,
    Unique = 14,
    Queued = 15,
    Authoritative = 64,
    OneShot = 17,
    Open = 72,
    Culled = 19,
    Kinematic = 80,
    Unreliable = 42,
    Static = 22,
    Occluded = 46
};
inline const char* toString(RegionStateEx v) {
    switch (v) {
        case RegionStateEx::Active: return "Active";
        case RegionStateEx::Duplicate: return "Duplicate";
        case RegionStateEx::Muted: return "Muted";
        case RegionStateEx::Dirty: return "Dirty";
        case RegionStateEx::Shared: return "Shared";
        case RegionStateEx::Staged: return "Staged";
        case RegionStateEx::Sequenced: return "Sequenced";
        case RegionStateEx::Late: return "Late";
        case RegionStateEx::Acked: return "Acked";
        case RegionStateEx::Resolved: return "Resolved";
        case RegionStateEx::Draining: return "Draining";
        case RegionStateEx::Locked: return "Locked";
        case RegionStateEx::Resident: return "Resident";
        case RegionStateEx::Awake: return "Awake";
        case RegionStateEx::Unique: return "Unique";
        case RegionStateEx::Queued: return "Queued";
        case RegionStateEx::Authoritative: return "Authoritative";
        case RegionStateEx::OneShot: return "OneShot";
        case RegionStateEx::Open: return "Open";
        case RegionStateEx::Culled: return "Culled";
        case RegionStateEx::Kinematic: return "Kinematic";
        case RegionStateEx::Unreliable: return "Unreliable";
        case RegionStateEx::Static: return "Static";
        case RegionStateEx::Occluded: return "Occluded";
    }
    return "?";
}

} // namespace ath::render
