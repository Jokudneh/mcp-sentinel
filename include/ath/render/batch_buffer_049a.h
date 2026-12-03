// include/ath/render/batch_buffer_049a.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <mutex>
#include <vector>
#include <new>
#include <atomic>
#include <cmath>
#include <memory>
#include <functional>
#include <cstdint>
#include <cstddef>
#include "ath/core/anchor_pool_0b45.h"

namespace ath::render {

static constexpr const char* kBuild_049a = "41.30-beta";

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// ContactRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistrySparse { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ContactRegistrySparse {
public:
    HandleContactRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistrySparse h) {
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

// AnchorRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryShared { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class AnchorRegistryShared {
public:
    HandleAnchorRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryShared h) {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xF68FD53Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x781EF819u; k = (k << 17) | (k >> 15); k *= 0x46835A3Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2E84F8BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x781EF819u; t = (t << 17) | (t >> 15); t *= 0x46835A3Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleModeLinear : uint16_t {
    Ready = 0,
    Ordered = 2,
    Stalled = 3,
    Ducked = 6,
    Interpolated = 16,
    Static = 5,
    Duplicate = 24,
    Closed = 7,
    Acked = 8,
    Sensor = 9,
    Visible = 10,
    Retired = 11,
    Staged = 12,
    Resolved = 52,
    Evicted = 56,
    Sleeping = 30,
    Authoritative = 32,
    Pending = 34,
    OneShot = 36,
    Sequenced = 19,
    Occluded = 20,
    Idle = 42,
    Corrected = 22,
    None = 46,
    Awake = 48,
    Shared = 25,
    Lost = 104,
    Unreliable = 27,
    Draining = 28,
    Predicted = 116,
    Dynamic = 120,
    Dirty = 31,
    Clean = 64,
    Queued = 33,
    Kinematic = 35,
    Late = 140
};
inline const char* toString(HandleModeLinear v) {
    switch (v) {
        case HandleModeLinear::Ready: return "Ready";
        case HandleModeLinear::Ordered: return "Ordered";
        case HandleModeLinear::Stalled: return "Stalled";
        case HandleModeLinear::Ducked: return "Ducked";
        case HandleModeLinear::Interpolated: return "Interpolated";
        case HandleModeLinear::Static: return "Static";
        case HandleModeLinear::Duplicate: return "Duplicate";
        case HandleModeLinear::Closed: return "Closed";
        case HandleModeLinear::Acked: return "Acked";
        case HandleModeLinear::Sensor: return "Sensor";
        case HandleModeLinear::Visible: return "Visible";
        case HandleModeLinear::Retired: return "Retired";
        case HandleModeLinear::Staged: return "Staged";
        case HandleModeLinear::Resolved: return "Resolved";
        case HandleModeLinear::Evicted: return "Evicted";
        case HandleModeLinear::Sleeping: return "Sleeping";
        case HandleModeLinear::Authoritative: return "Authoritative";
        case HandleModeLinear::Pending: return "Pending";
        case HandleModeLinear::OneShot: return "OneShot";
        case HandleModeLinear::Sequenced: return "Sequenced";
        case HandleModeLinear::Occluded: return "Occluded";
        case HandleModeLinear::Idle: return "Idle";
        case HandleModeLinear::Corrected: return "Corrected";
        case HandleModeLinear::None: return "None";
        case HandleModeLinear::Awake: return "Awake";
        case HandleModeLinear::Shared: return "Shared";
        case HandleModeLinear::Lost: return "Lost";
        case HandleModeLinear::Unreliable: return "Unreliable";
        case HandleModeLinear::Draining: return "Draining";
        case HandleModeLinear::Predicted: return "Predicted";
        case HandleModeLinear::Dynamic: return "Dynamic";
        case HandleModeLinear::Dirty: return "Dirty";
        case HandleModeLinear::Clean: return "Clean";
        case HandleModeLinear::Queued: return "Queued";
        case HandleModeLinear::Kinematic: return "Kinematic";
        case HandleModeLinear::Late: return "Late";
    }
    return "?";
}

enum class HandleModeEx : uint16_t {
    Occluded = 0,
    Faded = 4,
    Idle = 2,
    Ordered = 12,
    Predicted = 8,
    Draining = 5,
    Streaming = 6,
    Unreliable = 7,
    Closed = 9,
    Duplicate = 10,
    Resident = 11,
    Sequenced = 44,
    Pending = 24,
    Visible = 52,
    Queued = 56,
    Muted = 15
};
inline const char* toString(HandleModeEx v) {
    switch (v) {
        case HandleModeEx::Occluded: return "Occluded";
        case HandleModeEx::Faded: return "Faded";
        case HandleModeEx::Idle: return "Idle";
        case HandleModeEx::Ordered: return "Ordered";
        case HandleModeEx::Predicted: return "Predicted";
        case HandleModeEx::Draining: return "Draining";
        case HandleModeEx::Streaming: return "Streaming";
        case HandleModeEx::Unreliable: return "Unreliable";
        case HandleModeEx::Closed: return "Closed";
        case HandleModeEx::Duplicate: return "Duplicate";
        case HandleModeEx::Resident: return "Resident";
        case HandleModeEx::Sequenced: return "Sequenced";
        case HandleModeEx::Pending: return "Pending";
        case HandleModeEx::Visible: return "Visible";
        case HandleModeEx::Queued: return "Queued";
        case HandleModeEx::Muted: return "Muted";
    }
    return "?";
}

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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// LayerTableEx: reflected CRC table for polynomial 0xED8C9303.
static const uint32_t kLayerTableEx[256] = {
    0x00000000u, 0x8A4EAAB8u, 0xCF847377u, 0x45CAD9CFu, 0x4411C0E9u, 0xCE5F6A51u,
    0x8B95B39Eu, 0x01DB1926u, 0x882381D2u, 0x026D2B6Au, 0x47A7F2A5u, 0xCDE9581Du,
    0xCC32413Bu, 0x467CEB83u, 0x03B6324Cu, 0x89F898F4u, 0xCB5E25A3u, 0x41108F1Bu,
    0x04DA56D4u, 0x8E94FC6Cu, 0x8F4FE54Au, 0x05014FF2u, 0x40CB963Du, 0xCA853C85u,
    0x437DA471u, 0xC9330EC9u, 0x8CF9D706u, 0x06B77DBEu, 0x076C6498u, 0x8D22CE20u,
    0xC8E817EFu, 0x42A6BD57u, 0x4DA56D41u, 0xC7EBC7F9u, 0x82211E36u, 0x086FB48Eu,
    0x09B4ADA8u, 0x83FA0710u, 0xC630DEDFu, 0x4C7E7467u, 0xC586EC93u, 0x4FC8462Bu,
    0x0A029FE4u, 0x804C355Cu, 0x81972C7Au, 0x0BD986C2u, 0x4E135F0Du, 0xC45DF5B5u,
    0x86FB48E2u, 0x0CB5E25Au, 0x497F3B95u, 0xC331912Du, 0xC2EA880Bu, 0x48A422B3u,
    0x0D6EFB7Cu, 0x872051C4u, 0x0ED8C930u, 0x84966388u, 0xC15CBA47u, 0x4B1210FFu,
    0x4AC909D9u, 0xC087A361u, 0x854D7AAEu, 0x0F03D016u, 0x9B4ADA82u, 0x1104703Au,
    0x54CEA9F5u, 0xDE80034Du, 0xDF5B1A6Bu, 0x5515B0D3u, 0x10DF691Cu, 0x9A91C3A4u,
    0x13695B50u, 0x9927F1E8u, 0xDCED2827u, 0x56A3829Fu, 0x57789BB9u, 0xDD363101u,
    0x98FCE8CEu, 0x12B24276u, 0x5014FF21u, 0xDA5A5599u, 0x9F908C56u, 0x15DE26EEu,
    0x14053FC8u, 0x9E4B9570u, 0xDB814CBFu, 0x51CFE607u, 0xD8377EF3u, 0x5279D44Bu,
    0x17B30D84u, 0x9DFDA73Cu, 0x9C26BE1Au, 0x166814A2u, 0x53A2CD6Du, 0xD9EC67D5u,
    0xD6EFB7C3u, 0x5CA11D7Bu, 0x196BC4B4u, 0x93256E0Cu, 0x92FE772Au, 0x18B0DD92u,
    0x5D7A045Du, 0xD734AEE5u, 0x5ECC3611u, 0xD4829CA9u, 0x91484566u, 0x1B06EFDEu,
    0x1ADDF6F8u, 0x90935C40u, 0xD559858Fu, 0x5F172F37u, 0x1DB19260u, 0x97FF38D8u,
    0xD235E117u, 0x587B4BAFu, 0x59A05289u, 0xD3EEF831u, 0x962421FEu, 0x1C6A8B46u,
    0x959213B2u, 0x1FDCB90Au, 0x5A1660C5u, 0xD058CA7Du, 0xD183D35Bu, 0x5BCD79E3u,
    0x1E07A02Cu, 0x94490A94u, 0xED8C9303u, 0x67C239BBu, 0x2208E074u, 0xA8464ACCu,
    0xA99D53EAu, 0x23D3F952u, 0x6619209Du, 0xEC578A25u, 0x65AF12D1u, 0xEFE1B869u,
    0xAA2B61A6u, 0x2065CB1Eu, 0x21BED238u, 0xABF07880u, 0xEE3AA14Fu, 0x64740BF7u,
    0x26D2B6A0u, 0xAC9C1C18u, 0xE956C5D7u, 0x63186F6Fu, 0x62C37649u, 0xE88DDCF1u,
    0xAD47053Eu, 0x2709AF86u, 0xAEF13772u, 0x24BF9DCAu, 0x61754405u, 0xEB3BEEBDu,
    0xEAE0F79Bu, 0x60AE5D23u, 0x256484ECu, 0xAF2A2E54u, 0xA029FE42u, 0x2A6754FAu,
    0x6FAD8D35u, 0xE5E3278Du, 0xE4383EABu, 0x6E769413u, 0x2BBC4DDCu, 0xA1F2E764u,
    0x280A7F90u, 0xA244D528u, 0xE78E0CE7u, 0x6DC0A65Fu, 0x6C1BBF79u, 0xE65515C1u,
    0xA39FCC0Eu, 0x29D166B6u, 0x6B77DBE1u, 0xE1397159u, 0xA4F3A896u, 0x2EBD022Eu,
    0x2F661B08u, 0xA528B1B0u, 0xE0E2687Fu, 0x6AACC2C7u, 0xE3545A33u, 0x691AF08Bu,
    0x2CD02944u, 0xA69E83FCu, 0xA7459ADAu, 0x2D0B3062u, 0x68C1E9ADu, 0xE28F4315u,
    0x76C64981u, 0xFC88E339u, 0xB9423AF6u, 0x330C904Eu, 0x32D78968u, 0xB89923D0u,
    0xFD53FA1Fu, 0x771D50A7u, 0xFEE5C853u, 0x74AB62EBu, 0x3161BB24u, 0xBB2F119Cu,
    0xBAF408BAu, 0x30BAA202u, 0x75707BCDu, 0xFF3ED175u, 0xBD986C22u, 0x37D6C69Au,
    0x721C1F55u, 0xF852B5EDu, 0xF989ACCBu, 0x73C70673u, 0x360DDFBCu, 0xBC437504u,
    0x35BBEDF0u, 0xBFF54748u, 0xFA3F9E87u, 0x7071343Fu, 0x71AA2D19u, 0xFBE487A1u,
    0xBE2E5E6Eu, 0x3460F4D6u, 0x3B6324C0u, 0xB12D8E78u, 0xF4E757B7u, 0x7EA9FD0Fu,
    0x7F72E429u, 0xF53C4E91u, 0xB0F6975Eu, 0x3AB83DE6u, 0xB340A512u, 0x390E0FAAu,
    0x7CC4D665u, 0xF68A7CDDu, 0xF75165FBu, 0x7D1FCF43u, 0x38D5168Cu, 0xB29BBC34u,
    0xF03D0163u, 0x7A73ABDBu, 0x3FB97214u, 0xB5F7D8ACu, 0xB42CC18Au, 0x3E626B32u,
    0x7BA8B2FDu, 0xF1E61845u, 0x781E80B1u, 0xF2502A09u, 0xB79AF3C6u, 0x3DD4597Eu,
    0x3C0F4058u, 0xB641EAE0u, 0xF38B332Fu, 0x79C59997u,
};
inline uint32_t crcLayerTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneSinkOrdered: ring of formatted log records; oldest overwritten when full.
class LaneSinkOrdered {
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

inline uint32_t hashInputMixLinear(const void* data, size_t n, uint32_t seed = 0xC5347BE9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x820D0561u; k = (k << 13) | (k >> 19); k *= 0xE2D95695u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x03E8A407u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x820D0561u; t = (t << 13) | (t >> 19); t *= 0xE2D95695u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecMt: 3-component vector helpers.
struct LaneVecMt { float x, y, z; };
inline LaneVecMt operator+(LaneVecMt a, LaneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecMt operator-(LaneVecMt a, LaneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecMt operator*(LaneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecMt a, LaneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecMt cross(LaneVecMt a, LaneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecMt a) { return std::sqrt(dot(a, a)); }
inline LaneVecMt normalize(LaneVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecMt{0, 0, 0}; }
inline LaneVecMt lerp(LaneVecMt a, LaneVecMt b, float t) { return a + (b - a) * t; }

enum class SlotState : uint16_t {
    Locked = 0,
    Open = 1,
    Ordered = 4,
    Corrected = 3,
    Dynamic = 5,
    Interpolated = 6,
    Closed = 7,
    Static = 14,
    Unique = 16,
    Sleeping = 18,
    Pending = 10,
    Lost = 44,
    Streaming = 48,
    Resolved = 52,
    Dirty = 15,
    Evicted = 30,
    Idle = 17,
    Shared = 19,
    Draining = 20,
    Muted = 21,
    Clean = 22,
    Faded = 23,
    Retired = 24
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Locked: return "Locked";
        case SlotState::Open: return "Open";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Interpolated: return "Interpolated";
        case SlotState::Closed: return "Closed";
        case SlotState::Static: return "Static";
        case SlotState::Unique: return "Unique";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Pending: return "Pending";
        case SlotState::Lost: return "Lost";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Resolved: return "Resolved";
        case SlotState::Dirty: return "Dirty";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Idle: return "Idle";
        case SlotState::Shared: return "Shared";
        case SlotState::Draining: return "Draining";
        case SlotState::Muted: return "Muted";
        case SlotState::Clean: return "Clean";
        case SlotState::Faded: return "Faded";
        case SlotState::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::render
