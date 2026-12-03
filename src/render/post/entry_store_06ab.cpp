// src/render/post/entry_store_06ab.cpp
// ath engine 41.30-beta -- render/post
#include <algorithm>
#include <utility>
#include <cmath>
#include <functional>
#include <memory>
#include <new>
#include <thread>
#include <cstddef>
#include <string>
#include <vector>
#include "ath/render/token_tracker_0629.h"
#include "ath/ui/glyph_list_0612.h"

namespace ath::render {

static constexpr const char* kBuild_06ab = "41.30-beta";

inline uint32_t hashRegionMixFast(const void* data, size_t n, uint32_t seed = 0x94F55818u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A4FB5DBu; k = (k << 16) | (k >> 16); k *= 0x03D2DD0Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF7D1293Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A4FB5DBu; t = (t << 16) | (t >> 16); t *= 0x03D2DD0Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// ShardRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryEx { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ShardRegistryEx {
public:
    HandleShardRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryEx h) {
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

inline uint32_t hashFrameMixMt(const void* data, size_t n, uint32_t seed = 0x77281DAFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4BE9875Du; k = (k << 13) | (k >> 19); k *= 0xE2F68805u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xADDCB639u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4BE9875Du; t = (t << 13) | (t >> 19); t *= 0xE2F68805u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// BoneRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryDense { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BoneRegistryDense {
public:
    HandleBoneRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryDense h) {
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

// ContactTable: reflected CRC table for polynomial 0xD0DD610B.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0xDF32785Du, 0x1FDE32ADu, 0xC0EC4AF0u, 0x3FBC655Au, 0xE08E1D07u,
    0x206257F7u, 0xFF502FAAu, 0x7F78CAB4u, 0xA04AB2E9u, 0x60A6F819u, 0xBF948044u,
    0x40C4AFEEu, 0x9FF6D7B3u, 0x5F1A9D43u, 0x8028E51Eu, 0xFEF19568u, 0x21C3ED35u,
    0xE12FA7C5u, 0x3E1DDF98u, 0xC14DF032u, 0x1E7F886Fu, 0xDE93C29Fu, 0x01A1BAC2u,
    0x81895FDCu, 0x5EBB2781u, 0x9E576D71u, 0x4165152Cu, 0xBE353A86u, 0x610742DBu,
    0xA1EB082Bu, 0x7ED97076u, 0x5C59E8C7u, 0x836B909Au, 0x4387DA6Au, 0x9CB5A237u,
    0x63E58D9Du, 0xBCD7F5C0u, 0x7C3BBF30u, 0xA309C76Du, 0x23212273u, 0xFC135A2Eu,
    0x3CFF10DEu, 0xE3CD6883u, 0x1C9D4729u, 0xC3AF3F74u, 0x03437584u, 0xDC710DD9u,
    0xA2A87DAFu, 0x7D9A05F2u, 0xBD764F02u, 0x6244375Fu, 0x9D1418F5u, 0x422660A8u,
    0x82CA2A58u, 0x5DF85205u, 0xDDD0B71Bu, 0x02E2CF46u, 0xC20E85B6u, 0x1D3CFDEBu,
    0xE26CD241u, 0x3D5EAA1Cu, 0xFDB2E0ECu, 0x228098B1u, 0xB8B3D18Eu, 0x6781A9D3u,
    0xA76DE323u, 0x785F9B7Eu, 0x870FB4D4u, 0x583DCC89u, 0x98D18679u, 0x47E3FE24u,
    0xC7CB1B3Au, 0x18F96367u, 0xD8152997u, 0x072751CAu, 0xF8777E60u, 0x2745063Du,
    0xE7A94CCDu, 0x389B3490u, 0x464244E6u, 0x99703CBBu, 0x599C764Bu, 0x86AE0E16u,
    0x79FE21BCu, 0xA6CC59E1u, 0x66201311u, 0xB9126B4Cu, 0x393A8E52u, 0xE608F60Fu,
    0x26E4BCFFu, 0xF9D6C4A2u, 0x0686EB08u, 0xD9B49355u, 0x1958D9A5u, 0xC66AA1F8u,
    0xE4EA3949u, 0x3BD84114u, 0xFB340BE4u, 0x240673B9u, 0xDB565C13u, 0x0464244Eu,
    0xC4886EBEu, 0x1BBA16E3u, 0x9B92F3FDu, 0x44A08BA0u, 0x844CC150u, 0x5B7EB90Du,
    0xA42E96A7u, 0x7B1CEEFAu, 0xBBF0A40Au, 0x64C2DC57u, 0x1A1BAC21u, 0xC529D47Cu,
    0x05C59E8Cu, 0xDAF7E6D1u, 0x25A7C97Bu, 0xFA95B126u, 0x3A79FBD6u, 0xE54B838Bu,
    0x65636695u, 0xBA511EC8u, 0x7ABD5438u, 0xA58F2C65u, 0x5ADF03CFu, 0x85ED7B92u,
    0x45013162u, 0x9A33493Fu, 0xD0DD610Bu, 0x0FEF1956u, 0xCF0353A6u, 0x10312BFBu,
    0xEF610451u, 0x30537C0Cu, 0xF0BF36FCu, 0x2F8D4EA1u, 0xAFA5ABBFu, 0x7097D3E2u,
    0xB07B9912u, 0x6F49E14Fu, 0x9019CEE5u, 0x4F2BB6B8u, 0x8FC7FC48u, 0x50F58415u,
    0x2E2CF463u, 0xF11E8C3Eu, 0x31F2C6CEu, 0xEEC0BE93u, 0x11909139u, 0xCEA2E964u,
    0x0E4EA394u, 0xD17CDBC9u, 0x51543ED7u, 0x8E66468Au, 0x4E8A0C7Au, 0x91B87427u,
    0x6EE85B8Du, 0xB1DA23D0u, 0x71366920u, 0xAE04117Du, 0x8C8489CCu, 0x53B6F191u,
    0x935ABB61u, 0x4C68C33Cu, 0xB338EC96u, 0x6C0A94CBu, 0xACE6DE3Bu, 0x73D4A666u,
    0xF3FC4378u, 0x2CCE3B25u, 0xEC2271D5u, 0x33100988u, 0xCC402622u, 0x13725E7Fu,
    0xD39E148Fu, 0x0CAC6CD2u, 0x72751CA4u, 0xAD4764F9u, 0x6DAB2E09u, 0xB2995654u,
    0x4DC979FEu, 0x92FB01A3u, 0x52174B53u, 0x8D25330Eu, 0x0D0DD610u, 0xD23FAE4Du,
    0x12D3E4BDu, 0xCDE19CE0u, 0x32B1B34Au, 0xED83CB17u, 0x2D6F81E7u, 0xF25DF9BAu,
    0x686EB085u, 0xB75CC8D8u, 0x77B08228u, 0xA882FA75u, 0x57D2D5DFu, 0x88E0AD82u,
    0x480CE772u, 0x973E9F2Fu, 0x17167A31u, 0xC824026Cu, 0x08C8489Cu, 0xD7FA30C1u,
    0x28AA1F6Bu, 0xF7986736u, 0x37742DC6u, 0xE846559Bu, 0x969F25EDu, 0x49AD5DB0u,
    0x89411740u, 0x56736F1Du, 0xA92340B7u, 0x761138EAu, 0xB6FD721Au, 0x69CF0A47u,
    0xE9E7EF59u, 0x36D59704u, 0xF639DDF4u, 0x290BA5A9u, 0xD65B8A03u, 0x0969F25Eu,
    0xC985B8AEu, 0x16B7C0F3u, 0x34375842u, 0xEB05201Fu, 0x2BE96AEFu, 0xF4DB12B2u,
    0x0B8B3D18u, 0xD4B94545u, 0x14550FB5u, 0xCB6777E8u, 0x4B4F92F6u, 0x947DEAABu,
    0x5491A05Bu, 0x8BA3D806u, 0x74F3F7ACu, 0xABC18FF1u, 0x6B2DC501u, 0xB41FBD5Cu,
    0xCAC6CD2Au, 0x15F4B577u, 0xD518FF87u, 0x0A2A87DAu, 0xF57AA870u, 0x2A48D02Du,
    0xEAA49ADDu, 0x3596E280u, 0xB5BE079Eu, 0x6A8C7FC3u, 0xAA603533u, 0x75524D6Eu,
    0x8A0262C4u, 0x55301A99u, 0x95DC5069u, 0x4AEE2834u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x5182A054u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4F8CA805u; k = (k << 13) | (k >> 19); k *= 0xA854FC53u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x652DD0CCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4F8CA805u; t = (t << 13) | (t >> 19); t *= 0xA854FC53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelModeMt : uint16_t {
    Duplicate = 0,
    Dirty = 2,
    Active = 3,
    Sleeping = 4,
    Static = 8,
    Predicted = 5,
    Resident = 6,
    Clean = 7,
    Retired = 16,
    Corrected = 36,
    Sequenced = 20,
    Shared = 22
};
inline const char* toString(ChannelModeMt v) {
    switch (v) {
        case ChannelModeMt::Duplicate: return "Duplicate";
        case ChannelModeMt::Dirty: return "Dirty";
        case ChannelModeMt::Active: return "Active";
        case ChannelModeMt::Sleeping: return "Sleeping";
        case ChannelModeMt::Static: return "Static";
        case ChannelModeMt::Predicted: return "Predicted";
        case ChannelModeMt::Resident: return "Resident";
        case ChannelModeMt::Clean: return "Clean";
        case ChannelModeMt::Retired: return "Retired";
        case ChannelModeMt::Corrected: return "Corrected";
        case ChannelModeMt::Sequenced: return "Sequenced";
        case ChannelModeMt::Shared: return "Shared";
    }
    return "?";
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x7DFC416Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD29406BFu; k = (k << 12) | (k >> 20); k *= 0xB575E33Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDEC394B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD29406BFu; t = (t << 12) | (t >> 20); t *= 0xB575E33Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixLite(const void* data, size_t n, uint32_t seed = 0x680E53ECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x67B9ECC1u; k = (k << 14) | (k >> 18); k *= 0x3C1DB129u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x830C6991u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x67B9ECC1u; t = (t << 14) | (t >> 18); t *= 0x3C1DB129u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryOrdered { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class LaneRegistryOrdered {
public:
    HandleLaneRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryOrdered h) {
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

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

enum class TicketKindOrdered : uint16_t {
    Active = 0,
    Faded = 1,
    Kinematic = 4,
    Predicted = 6,
    Sleeping = 16,
    Awake = 5,
    Queued = 24,
    Reliable = 14,
    Draining = 8,
    Corrected = 9,
    Authoritative = 20,
    Resolved = 22,
    Open = 25,
    Trigger = 52
};
inline const char* toString(TicketKindOrdered v) {
    switch (v) {
        case TicketKindOrdered::Active: return "Active";
        case TicketKindOrdered::Faded: return "Faded";
        case TicketKindOrdered::Kinematic: return "Kinematic";
        case TicketKindOrdered::Predicted: return "Predicted";
        case TicketKindOrdered::Sleeping: return "Sleeping";
        case TicketKindOrdered::Awake: return "Awake";
        case TicketKindOrdered::Queued: return "Queued";
        case TicketKindOrdered::Reliable: return "Reliable";
        case TicketKindOrdered::Draining: return "Draining";
        case TicketKindOrdered::Corrected: return "Corrected";
        case TicketKindOrdered::Authoritative: return "Authoritative";
        case TicketKindOrdered::Resolved: return "Resolved";
        case TicketKindOrdered::Open: return "Open";
        case TicketKindOrdered::Trigger: return "Trigger";
    }
    return "?";
}

enum class VoiceKind : uint16_t {
    Faded = 0,
    Late = 2,
    Muted = 3,
    Predicted = 12,
    Trigger = 16,
    None = 5,
    Open = 24,
    Resolved = 7,
    Pending = 17,
    Looping = 36,
    Authoritative = 10,
    Corrected = 44,
    Dirty = 25,
    Draining = 52,
    Visible = 56,
    Evicted = 15,
    OneShot = 18,
    Culled = 19,
    Queued = 72,
    Dynamic = 76
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Faded: return "Faded";
        case VoiceKind::Late: return "Late";
        case VoiceKind::Muted: return "Muted";
        case VoiceKind::Predicted: return "Predicted";
        case VoiceKind::Trigger: return "Trigger";
        case VoiceKind::None: return "None";
        case VoiceKind::Open: return "Open";
        case VoiceKind::Resolved: return "Resolved";
        case VoiceKind::Pending: return "Pending";
        case VoiceKind::Looping: return "Looping";
        case VoiceKind::Authoritative: return "Authoritative";
        case VoiceKind::Corrected: return "Corrected";
        case VoiceKind::Dirty: return "Dirty";
        case VoiceKind::Draining: return "Draining";
        case VoiceKind::Visible: return "Visible";
        case VoiceKind::Evicted: return "Evicted";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Culled: return "Culled";
        case VoiceKind::Queued: return "Queued";
        case VoiceKind::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class SocketMode : uint16_t {
    Faded = 0,
    Pending = 2,
    Shared = 4,
    Duplicate = 3,
    Retired = 8,
    Late = 10,
    Corrected = 6,
    Closed = 7,
    Queued = 32,
    Sensor = 9,
    Unique = 11,
    Resolved = 44,
    Active = 24,
    OneShot = 52,
    Authoritative = 56,
    Culled = 60,
    Open = 16,
    Draining = 68,
    None = 72,
    Evicted = 76,
    Idle = 80,
    Locked = 84,
    Streaming = 88,
    Visible = 92,
    Sequenced = 96,
    Acked = 50,
    Interpolated = 53,
    Ducked = 27,
    Dynamic = 57,
    Clean = 58,
    Looping = 61,
    Sleeping = 62,
    Muted = 128
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Faded: return "Faded";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Shared: return "Shared";
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Retired: return "Retired";
        case SocketMode::Late: return "Late";
        case SocketMode::Corrected: return "Corrected";
        case SocketMode::Closed: return "Closed";
        case SocketMode::Queued: return "Queued";
        case SocketMode::Sensor: return "Sensor";
        case SocketMode::Unique: return "Unique";
        case SocketMode::Resolved: return "Resolved";
        case SocketMode::Active: return "Active";
        case SocketMode::OneShot: return "OneShot";
        case SocketMode::Authoritative: return "Authoritative";
        case SocketMode::Culled: return "Culled";
        case SocketMode::Open: return "Open";
        case SocketMode::Draining: return "Draining";
        case SocketMode::None: return "None";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Idle: return "Idle";
        case SocketMode::Locked: return "Locked";
        case SocketMode::Streaming: return "Streaming";
        case SocketMode::Visible: return "Visible";
        case SocketMode::Sequenced: return "Sequenced";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Interpolated: return "Interpolated";
        case SocketMode::Ducked: return "Ducked";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Clean: return "Clean";
        case SocketMode::Looping: return "Looping";
        case SocketMode::Sleeping: return "Sleeping";
        case SocketMode::Muted: return "Muted";
    }
    return "?";
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x6ACDDC22u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED841993u; k = (k << 11) | (k >> 21); k *= 0x31E953B3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x13926A49u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED841993u; t = (t << 11) | (t >> 21); t *= 0x31E953B3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeKind : uint16_t {
    Lost = 0,
    Resolved = 1,
    Unique = 2,
    Interpolated = 6,
    Ducked = 8,
    Faded = 5,
    Dynamic = 7,
    Looping = 9,
    Static = 32,
    Draining = 10,
    Streaming = 40,
    Locked = 11,
    Ready = 24,
    Corrected = 26,
    Occluded = 28,
    Reliable = 30,
    Duplicate = 64,
    Clean = 34,
    Visible = 18,
    Ordered = 19,
    Sequenced = 80,
    Awake = 21,
    Staged = 88,
    Queued = 92,
    Late = 25,
    None = 50,
    Culled = 52,
    Kinematic = 108,
    Acked = 29,
    Resident = 31,
    Authoritative = 33,
    Trigger = 62
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Lost: return "Lost";
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Unique: return "Unique";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Ducked: return "Ducked";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Static: return "Static";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Locked: return "Locked";
        case NodeKind::Ready: return "Ready";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Reliable: return "Reliable";
        case NodeKind::Duplicate: return "Duplicate";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Visible: return "Visible";
        case NodeKind::Ordered: return "Ordered";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Staged: return "Staged";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Late: return "Late";
        case NodeKind::None: return "None";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::render
