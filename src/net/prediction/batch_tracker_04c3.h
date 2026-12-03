// src/net/prediction/batch_tracker_04c3.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <memory>
#include <vector>
#include <functional>
#include <mutex>
#include <array>

namespace ath::net {

static constexpr const char* kBuild_04c3 = "41.30-beta";

// FenceActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct FenceActor {
    uint8_t entityId{};
    uint64_t weapon{};
    uint64_t armor{};
    uint8_t tick{};
    int32_t health{};
};
class NodeBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, NodeBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

// InputEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct InputEntity {
    int32_t health{};
    int32_t anim{};
    int32_t weapon{};
    int32_t stance{};
};
class SocketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaInputEntity(const InputEntity* base, const InputEntity* cur, size_t count, SocketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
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

// VoiceVecLocal: 3-component vector helpers.
struct VoiceVecLocal { float x, y, z; };
inline VoiceVecLocal operator+(VoiceVecLocal a, VoiceVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecLocal operator-(VoiceVecLocal a, VoiceVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecLocal operator*(VoiceVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecLocal a, VoiceVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecLocal cross(VoiceVecLocal a, VoiceVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecLocal a) { return std::sqrt(dot(a, a)); }
inline VoiceVecLocal normalize(VoiceVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecLocal{0, 0, 0}; }
inline VoiceVecLocal lerp(VoiceVecLocal a, VoiceVecLocal b, float t) { return a + (b - a) * t; }

// LayerVecShared: 3-component vector helpers.
struct LayerVecShared { float x, y, z; };
inline LayerVecShared operator+(LayerVecShared a, LayerVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecShared operator-(LayerVecShared a, LayerVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecShared operator*(LayerVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecShared a, LayerVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecShared cross(LayerVecShared a, LayerVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecShared a) { return std::sqrt(dot(a, a)); }
inline LayerVecShared normalize(LayerVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecShared{0, 0, 0}; }
inline LayerVecShared lerp(LayerVecShared a, LayerVecShared b, float t) { return a + (b - a) * t; }

// LayerHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LayerHeap {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ShardEntity {
    uint16_t stance{};
    uint16_t seq{};
    uint32_t ammo{};
    uint64_t team{};
};
class GlyphBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntity(const ShardEntity* base, const ShardEntity* cur, size_t count, GlyphBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

enum class RegionState : uint16_t {
    None = 0,
    Trigger = 1,
    Reliable = 2,
    Predicted = 6,
    Stalled = 4,
    Dirty = 5,
    Retired = 7,
    Muted = 8,
    Sensor = 9,
    Corrected = 10,
    Ducked = 40,
    Ready = 22,
    Resident = 12,
    Dynamic = 52,
    Unique = 14,
    Culled = 15,
    Faded = 16
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::None: return "None";
        case RegionState::Trigger: return "Trigger";
        case RegionState::Reliable: return "Reliable";
        case RegionState::Predicted: return "Predicted";
        case RegionState::Stalled: return "Stalled";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Retired: return "Retired";
        case RegionState::Muted: return "Muted";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Corrected: return "Corrected";
        case RegionState::Ducked: return "Ducked";
        case RegionState::Ready: return "Ready";
        case RegionState::Resident: return "Resident";
        case RegionState::Dynamic: return "Dynamic";
        case RegionState::Unique: return "Unique";
        case RegionState::Culled: return "Culled";
        case RegionState::Faded: return "Faded";
    }
    return "?";
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// GlyphTable: reflected CRC table for polynomial 0x6BEBB5DD.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x46C3A656u, 0x5A502717u, 0x1C938141u, 0x63772595u, 0x25B483C3u,
    0x39270282u, 0x7FE4A4D4u, 0x11392091u, 0x57FA86C7u, 0x4B690786u, 0x0DAAA1D0u,
    0x724E0504u, 0x348DA352u, 0x281E2213u, 0x6EDD8445u, 0x22724122u, 0x64B1E774u,
    0x78226635u, 0x3EE1C063u, 0x410564B7u, 0x07C6C2E1u, 0x1B5543A0u, 0x5D96E5F6u,
    0x334B61B3u, 0x7588C7E5u, 0x691B46A4u, 0x2FD8E0F2u, 0x503C4426u, 0x16FFE270u,
    0x0A6C6331u, 0x4CAFC567u, 0x44E48244u, 0x02272412u, 0x1EB4A553u, 0x58770305u,
    0x2793A7D1u, 0x61500187u, 0x7DC380C6u, 0x3B002690u, 0x55DDA2D5u, 0x131E0483u,
    0x0F8D85C2u, 0x494E2394u, 0x36AA8740u, 0x70692116u, 0x6CFAA057u, 0x2A390601u,
    0x6696C366u, 0x20556530u, 0x3CC6E471u, 0x7A054227u, 0x05E1E6F3u, 0x432240A5u,
    0x5FB1C1E4u, 0x197267B2u, 0x77AFE3F7u, 0x316C45A1u, 0x2DFFC4E0u, 0x6B3C62B6u,
    0x14D8C662u, 0x521B6034u, 0x4E88E175u, 0x084B4723u, 0x5E1E6F33u, 0x18DDC965u,
    0x044E4824u, 0x428DEE72u, 0x3D694AA6u, 0x7BAAECF0u, 0x67396DB1u, 0x21FACBE7u,
    0x4F274FA2u, 0x09E4E9F4u, 0x157768B5u, 0x53B4CEE3u, 0x2C506A37u, 0x6A93CC61u,
    0x76004D20u, 0x30C3EB76u, 0x7C6C2E11u, 0x3AAF8847u, 0x263C0906u, 0x60FFAF50u,
    0x1F1B0B84u, 0x59D8ADD2u, 0x454B2C93u, 0x03888AC5u, 0x6D550E80u, 0x2B96A8D6u,
    0x37052997u, 0x71C68FC1u, 0x0E222B15u, 0x48E18D43u, 0x54720C02u, 0x12B1AA54u,
    0x1AFAED77u, 0x5C394B21u, 0x40AACA60u, 0x06696C36u, 0x798DC8E2u, 0x3F4E6EB4u,
    0x23DDEFF5u, 0x651E49A3u, 0x0BC3CDE6u, 0x4D006BB0u, 0x5193EAF1u, 0x17504CA7u,
    0x68B4E873u, 0x2E774E25u, 0x32E4CF64u, 0x74276932u, 0x3888AC55u, 0x7E4B0A03u,
    0x62D88B42u, 0x241B2D14u, 0x5BFF89C0u, 0x1D3C2F96u, 0x01AFAED7u, 0x476C0881u,
    0x29B18CC4u, 0x6F722A92u, 0x73E1ABD3u, 0x35220D85u, 0x4AC6A951u, 0x0C050F07u,
    0x10968E46u, 0x56552810u, 0x6BEBB5DDu, 0x2D28138Bu, 0x31BB92CAu, 0x7778349Cu,
    0x089C9048u, 0x4E5F361Eu, 0x52CCB75Fu, 0x140F1109u, 0x7AD2954Cu, 0x3C11331Au,
    0x2082B25Bu, 0x6641140Du, 0x19A5B0D9u, 0x5F66168Fu, 0x43F597CEu, 0x05363198u,
    0x4999F4FFu, 0x0F5A52A9u, 0x13C9D3E8u, 0x550A75BEu, 0x2AEED16Au, 0x6C2D773Cu,
    0x70BEF67Du, 0x367D502Bu, 0x58A0D46Eu, 0x1E637238u, 0x02F0F379u, 0x4433552Fu,
    0x3BD7F1FBu, 0x7D1457ADu, 0x6187D6ECu, 0x274470BAu, 0x2F0F3799u, 0x69CC91CFu,
    0x755F108Eu, 0x339CB6D8u, 0x4C78120Cu, 0x0ABBB45Au, 0x1628351Bu, 0x50EB934Du,
    0x3E361708u, 0x78F5B15Eu, 0x6466301Fu, 0x22A59649u, 0x5D41329Du, 0x1B8294CBu,
    0x0711158Au, 0x41D2B3DCu, 0x0D7D76BBu, 0x4BBED0EDu, 0x572D51ACu, 0x11EEF7FAu,
    0x6E0A532Eu, 0x28C9F578u, 0x345A7439u, 0x7299D26Fu, 0x1C44562Au, 0x5A87F07Cu,
    0x4614713Du, 0x00D7D76Bu, 0x7F3373BFu, 0x39F0D5E9u, 0x256354A8u, 0x63A0F2FEu,
    0x35F5DAEEu, 0x73367CB8u, 0x6FA5FDF9u, 0x29665BAFu, 0x5682FF7Bu, 0x1041592Du,
    0x0CD2D86Cu, 0x4A117E3Au, 0x24CCFA7Fu, 0x620F5C29u, 0x7E9CDD68u, 0x385F7B3Eu,
    0x47BBDFEAu, 0x017879BCu, 0x1DEBF8FDu, 0x5B285EABu, 0x17879BCCu, 0x51443D9Au,
    0x4DD7BCDBu, 0x0B141A8Du, 0x74F0BE59u, 0x3233180Fu, 0x2EA0994Eu, 0x68633F18u,
    0x06BEBB5Du, 0x407D1D0Bu, 0x5CEE9C4Au, 0x1A2D3A1Cu, 0x65C99EC8u, 0x230A389Eu,
    0x3F99B9DFu, 0x795A1F89u, 0x711158AAu, 0x37D2FEFCu, 0x2B417FBDu, 0x6D82D9EBu,
    0x12667D3Fu, 0x54A5DB69u, 0x48365A28u, 0x0EF5FC7Eu, 0x6028783Bu, 0x26EBDE6Du,
    0x3A785F2Cu, 0x7CBBF97Au, 0x035F5DAEu, 0x459CFBF8u, 0x590F7AB9u, 0x1FCCDCEFu,
    0x53631988u, 0x15A0BFDEu, 0x09333E9Fu, 0x4FF098C9u, 0x30143C1Du, 0x76D79A4Bu,
    0x6A441B0Au, 0x2C87BD5Cu, 0x425A3919u, 0x04999F4Fu, 0x180A1E0Eu, 0x5EC9B858u,
    0x212D1C8Cu, 0x67EEBADAu, 0x7B7D3B9Bu, 0x3DBE9DCDu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
