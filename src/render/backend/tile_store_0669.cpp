// src/render/backend/tile_store_0669.cpp
// ath engine 41.30-beta -- render/backend
#include <cstring>
#include <array>
#include <memory>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <string>
#include "ath/audio/cell_index_03bc.h"

namespace ath::render {

static constexpr const char* kBuild_0669 = "41.30-beta";

// SocketRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryPacked { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class SocketRegistryPacked {
public:
    HandleSocketRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryPacked h) {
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

inline uint32_t hashTileMixMt(const void* data, size_t n, uint32_t seed = 0x5D37A8AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAFE5F121u; k = (k << 13) | (k >> 19); k *= 0x909FE02Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x70A4B7A5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAFE5F121u; t = (t << 13) | (t >> 19); t *= 0x909FE02Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryLocal { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class IslandRegistryLocal {
public:
    HandleIslandRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryLocal h) {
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

enum class NodeKind : uint16_t {
    Ordered = 0,
    Queued = 1,
    Interpolated = 2,
    Sensor = 3,
    Occluded = 4,
    Static = 20,
    Open = 12,
    Looping = 28,
    Shared = 32,
    Faded = 18,
    Idle = 21,
    Authoritative = 22,
    Closed = 24,
    Staged = 26,
    Unreliable = 56
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Ordered: return "Ordered";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Sensor: return "Sensor";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Static: return "Static";
        case NodeKind::Open: return "Open";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Shared: return "Shared";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Idle: return "Idle";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Closed: return "Closed";
        case NodeKind::Staged: return "Staged";
        case NodeKind::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class TicketMode : uint16_t {
    Active = 0,
    Idle = 2,
    Kinematic = 3,
    Draining = 6,
    Predicted = 4,
    Sequenced = 5,
    Culled = 24,
    Ready = 28,
    Visible = 16,
    Sensor = 18,
    Retired = 10,
    Clean = 11,
    Sleeping = 48,
    Dynamic = 13
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Active: return "Active";
        case TicketMode::Idle: return "Idle";
        case TicketMode::Kinematic: return "Kinematic";
        case TicketMode::Draining: return "Draining";
        case TicketMode::Predicted: return "Predicted";
        case TicketMode::Sequenced: return "Sequenced";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Visible: return "Visible";
        case TicketMode::Sensor: return "Sensor";
        case TicketMode::Retired: return "Retired";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Sleeping: return "Sleeping";
        case TicketMode::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class VoiceState : uint16_t {
    Resident = 0,
    Visible = 1,
    Resolved = 2,
    Authoritative = 3,
    Idle = 16,
    Closed = 20,
    Predicted = 24,
    Pending = 14,
    Queued = 17,
    Shared = 36,
    Staged = 21,
    Sequenced = 44,
    Trigger = 12,
    Dirty = 52,
    Unreliable = 56,
    Retired = 30,
    Kinematic = 18,
    Acked = 34,
    Ordered = 37,
    Faded = 76,
    Occluded = 22,
    Evicted = 23,
    Interpolated = 45,
    Clean = 25,
    Streaming = 26,
    None = 100,
    Stalled = 27,
    Culled = 28,
    Draining = 29,
    Reliable = 116,
    Sleeping = 31,
    Duplicate = 124,
    Sensor = 32,
    OneShot = 33
};
inline const char* toString(VoiceState v) {
    switch (v) {
        case VoiceState::Resident: return "Resident";
        case VoiceState::Visible: return "Visible";
        case VoiceState::Resolved: return "Resolved";
        case VoiceState::Authoritative: return "Authoritative";
        case VoiceState::Idle: return "Idle";
        case VoiceState::Closed: return "Closed";
        case VoiceState::Predicted: return "Predicted";
        case VoiceState::Pending: return "Pending";
        case VoiceState::Queued: return "Queued";
        case VoiceState::Shared: return "Shared";
        case VoiceState::Staged: return "Staged";
        case VoiceState::Sequenced: return "Sequenced";
        case VoiceState::Trigger: return "Trigger";
        case VoiceState::Dirty: return "Dirty";
        case VoiceState::Unreliable: return "Unreliable";
        case VoiceState::Retired: return "Retired";
        case VoiceState::Kinematic: return "Kinematic";
        case VoiceState::Acked: return "Acked";
        case VoiceState::Ordered: return "Ordered";
        case VoiceState::Faded: return "Faded";
        case VoiceState::Occluded: return "Occluded";
        case VoiceState::Evicted: return "Evicted";
        case VoiceState::Interpolated: return "Interpolated";
        case VoiceState::Clean: return "Clean";
        case VoiceState::Streaming: return "Streaming";
        case VoiceState::None: return "None";
        case VoiceState::Stalled: return "Stalled";
        case VoiceState::Culled: return "Culled";
        case VoiceState::Draining: return "Draining";
        case VoiceState::Reliable: return "Reliable";
        case VoiceState::Sleeping: return "Sleeping";
        case VoiceState::Duplicate: return "Duplicate";
        case VoiceState::Sensor: return "Sensor";
        case VoiceState::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashPacketMixSparse(const void* data, size_t n, uint32_t seed = 0x87D7CFCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7473CA73u; k = (k << 13) | (k >> 19); k *= 0xDC80A88Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x41D76694u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7473CA73u; t = (t << 13) | (t >> 19); t *= 0xDC80A88Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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

// BoneRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryShared { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BoneRegistryShared {
public:
    HandleBoneRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryShared h) {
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

// PacketTableShared: reflected CRC table for polynomial 0x33892B89.
static const uint32_t kPacketTableShared[256] = {
    0x00000000u, 0x3D668C76u, 0x1DDF4FFFu, 0x20B9C389u, 0x3BBE9FFEu, 0x06D81388u,
    0x2661D001u, 0x1B075C77u, 0x106F68EFu, 0x2D09E499u, 0x0DB02710u, 0x30D6AB66u,
    0x2BD1F711u, 0x16B77B67u, 0x360EB8EEu, 0x0B683498u, 0x20DED1DEu, 0x1DB85DA8u,
    0x3D019E21u, 0x00671257u, 0x1B604E20u, 0x2606C256u, 0x06BF01DFu, 0x3BD98DA9u,
    0x30B1B931u, 0x0DD73547u, 0x2D6EF6CEu, 0x10087AB8u, 0x0B0F26CFu, 0x3669AAB9u,
    0x16D06930u, 0x2BB6E546u, 0x26AFF4AFu, 0x1BC978D9u, 0x3B70BB50u, 0x06163726u,
    0x1D116B51u, 0x2077E727u, 0x00CE24AEu, 0x3DA8A8D8u, 0x36C09C40u, 0x0BA61036u,
    0x2B1FD3BFu, 0x16795FC9u, 0x0D7E03BEu, 0x30188FC8u, 0x10A14C41u, 0x2DC7C037u,
    0x06712571u, 0x3B17A907u, 0x1BAE6A8Eu, 0x26C8E6F8u, 0x3DCFBA8Fu, 0x00A936F9u,
    0x2010F570u, 0x1D767906u, 0x161E4D9Eu, 0x2B78C1E8u, 0x0BC10261u, 0x36A78E17u,
    0x2DA0D260u, 0x10C65E16u, 0x307F9D9Fu, 0x0D1911E9u, 0x2A4DBE4Du, 0x172B323Bu,
    0x3792F1B2u, 0x0AF47DC4u, 0x11F321B3u, 0x2C95ADC5u, 0x0C2C6E4Cu, 0x314AE23Au,
    0x3A22D6A2u, 0x07445AD4u, 0x27FD995Du, 0x1A9B152Bu, 0x019C495Cu, 0x3CFAC52Au,
    0x1C4306A3u, 0x21258AD5u, 0x0A936F93u, 0x37F5E3E5u, 0x174C206Cu, 0x2A2AAC1Au,
    0x312DF06Du, 0x0C4B7C1Bu, 0x2CF2BF92u, 0x119433E4u, 0x1AFC077Cu, 0x279A8B0Au,
    0x07234883u, 0x3A45C4F5u, 0x21429882u, 0x1C2414F4u, 0x3C9DD77Du, 0x01FB5B0Bu,
    0x0CE24AE2u, 0x3184C694u, 0x113D051Du, 0x2C5B896Bu, 0x375CD51Cu, 0x0A3A596Au,
    0x2A839AE3u, 0x17E51695u, 0x1C8D220Du, 0x21EBAE7Bu, 0x01526DF2u, 0x3C34E184u,
    0x2733BDF3u, 0x1A553185u, 0x3AECF20Cu, 0x078A7E7Au, 0x2C3C9B3Cu, 0x115A174Au,
    0x31E3D4C3u, 0x0C8558B5u, 0x178204C2u, 0x2AE488B4u, 0x0A5D4B3Du, 0x373BC74Bu,
    0x3C53F3D3u, 0x01357FA5u, 0x218CBC2Cu, 0x1CEA305Au, 0x07ED6C2Du, 0x3A8BE05Bu,
    0x1A3223D2u, 0x2754AFA4u, 0x33892B89u, 0x0EEFA7FFu, 0x2E566476u, 0x1330E800u,
    0x0837B477u, 0x35513801u, 0x15E8FB88u, 0x288E77FEu, 0x23E64366u, 0x1E80CF10u,
    0x3E390C99u, 0x035F80EFu, 0x1858DC98u, 0x253E50EEu, 0x05879367u, 0x38E11F11u,
    0x1357FA57u, 0x2E317621u, 0x0E88B5A8u, 0x33EE39DEu, 0x28E965A9u, 0x158FE9DFu,
    0x35362A56u, 0x0850A620u, 0x033892B8u, 0x3E5E1ECEu, 0x1EE7DD47u, 0x23815131u,
    0x38860D46u, 0x05E08130u, 0x255942B9u, 0x183FCECFu, 0x1526DF26u, 0x28405350u,
    0x08F990D9u, 0x359F1CAFu, 0x2E9840D8u, 0x13FECCAEu, 0x33470F27u, 0x0E218351u,
    0x0549B7C9u, 0x382F3BBFu, 0x1896F836u, 0x25F07440u, 0x3EF72837u, 0x0391A441u,
    0x232867C8u, 0x1E4EEBBEu, 0x35F80EF8u, 0x089E828Eu, 0x28274107u, 0x1541CD71u,
    0x0E469106u, 0x33201D70u, 0x1399DEF9u, 0x2EFF528Fu, 0x25976617u, 0x18F1EA61u,
    0x384829E8u, 0x052EA59Eu, 0x1E29F9E9u, 0x234F759Fu, 0x03F6B616u, 0x3E903A60u,
    0x19C495C4u, 0x24A219B2u, 0x041BDA3Bu, 0x397D564Du, 0x227A0A3Au, 0x1F1C864Cu,
    0x3FA545C5u, 0x02C3C9B3u, 0x09ABFD2Bu, 0x34CD715Du, 0x1474B2D4u, 0x29123EA2u,
    0x321562D5u, 0x0F73EEA3u, 0x2FCA2D2Au, 0x12ACA15Cu, 0x391A441Au, 0x047CC86Cu,
    0x24C50BE5u, 0x19A38793u, 0x02A4DBE4u, 0x3FC25792u, 0x1F7B941Bu, 0x221D186Du,
    0x29752CF5u, 0x1413A083u, 0x34AA630Au, 0x09CCEF7Cu, 0x12CBB30Bu, 0x2FAD3F7Du,
    0x0F14FCF4u, 0x32727082u, 0x3F6B616Bu, 0x020DED1Du, 0x22B42E94u, 0x1FD2A2E2u,
    0x04D5FE95u, 0x39B372E3u, 0x190AB16Au, 0x246C3D1Cu, 0x2F040984u, 0x126285F2u,
    0x32DB467Bu, 0x0FBDCA0Du, 0x14BA967Au, 0x29DC1A0Cu, 0x0965D985u, 0x340355F3u,
    0x1FB5B0B5u, 0x22D33CC3u, 0x026AFF4Au, 0x3F0C733Cu, 0x240B2F4Bu, 0x196DA33Du,
    0x39D460B4u, 0x04B2ECC2u, 0x0FDAD85Au, 0x32BC542Cu, 0x120597A5u, 0x2F631BD3u,
    0x346447A4u, 0x0902CBD2u, 0x29BB085Bu, 0x14DD842Du,
};
inline uint32_t crcPacketTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
