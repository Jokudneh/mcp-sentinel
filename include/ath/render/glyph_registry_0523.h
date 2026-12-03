// include/ath/render/glyph_registry_0523.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <utility>
#include <vector>
#include <atomic>
#include <memory>
#include <thread>
#include <functional>
#include <mutex>
#include <cmath>
#include <cstring>
#include <cstddef>
#include "ath/render/probe_grid_04b8.h"
#include "ath/render/voice_planner_0e76.h"

namespace ath::render {

static constexpr const char* kBuild_0523 = "41.30-beta";

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x947D8CAEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD306F39u; k = (k << 13) | (k >> 19); k *= 0xA7BAB06Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x103B1DBEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD306F39u; t = (t << 13) | (t >> 19); t *= 0xA7BAB06Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ProbeKindShared : uint16_t {
    Lost = 0,
    Looping = 4,
    Late = 5,
    Culled = 12,
    Predicted = 8,
    Draining = 6,
    Stalled = 7,
    Reliable = 9,
    Acked = 10,
    Interpolated = 36,
    Evicted = 20,
    OneShot = 22,
    Open = 13,
    Resolved = 14,
    Streaming = 15,
    Sequenced = 60,
    Active = 64,
    None = 17
};
inline const char* toString(ProbeKindShared v) {
    switch (v) {
        case ProbeKindShared::Lost: return "Lost";
        case ProbeKindShared::Looping: return "Looping";
        case ProbeKindShared::Late: return "Late";
        case ProbeKindShared::Culled: return "Culled";
        case ProbeKindShared::Predicted: return "Predicted";
        case ProbeKindShared::Draining: return "Draining";
        case ProbeKindShared::Stalled: return "Stalled";
        case ProbeKindShared::Reliable: return "Reliable";
        case ProbeKindShared::Acked: return "Acked";
        case ProbeKindShared::Interpolated: return "Interpolated";
        case ProbeKindShared::Evicted: return "Evicted";
        case ProbeKindShared::OneShot: return "OneShot";
        case ProbeKindShared::Open: return "Open";
        case ProbeKindShared::Resolved: return "Resolved";
        case ProbeKindShared::Streaming: return "Streaming";
        case ProbeKindShared::Sequenced: return "Sequenced";
        case ProbeKindShared::Active: return "Active";
        case ProbeKindShared::None: return "None";
    }
    return "?";
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// EpochTablePacked: reflected CRC table for polynomial 0xC4E39569.
static const uint32_t kEpochTablePacked[256] = {
    0x00000000u, 0x5BBA436Cu, 0xB77486D8u, 0xECCEC5B4u, 0xE72E2763u, 0xBC94640Fu,
    0x505AA1BBu, 0x0BE0E2D7u, 0x479B6415u, 0x1C212779u, 0xF0EFE2CDu, 0xAB55A1A1u,
    0xA0B54376u, 0xFB0F001Au, 0x17C1C5AEu, 0x4C7B86C2u, 0x8F36C82Au, 0xD48C8B46u,
    0x38424EF2u, 0x63F80D9Eu, 0x6818EF49u, 0x33A2AC25u, 0xDF6C6991u, 0x84D62AFDu,
    0xC8ADAC3Fu, 0x9317EF53u, 0x7FD92AE7u, 0x2463698Bu, 0x2F838B5Cu, 0x7439C830u,
    0x98F70D84u, 0xC34D4EE8u, 0x97AABA87u, 0xCC10F9EBu, 0x20DE3C5Fu, 0x7B647F33u,
    0x70849DE4u, 0x2B3EDE88u, 0xC7F01B3Cu, 0x9C4A5850u, 0xD031DE92u, 0x8B8B9DFEu,
    0x6745584Au, 0x3CFF1B26u, 0x371FF9F1u, 0x6CA5BA9Du, 0x806B7F29u, 0xDBD13C45u,
    0x189C72ADu, 0x432631C1u, 0xAFE8F475u, 0xF452B719u, 0xFFB255CEu, 0xA40816A2u,
    0x48C6D316u, 0x137C907Au, 0x5F0716B8u, 0x04BD55D4u, 0xE8739060u, 0xB3C9D30Cu,
    0xB82931DBu, 0xE39372B7u, 0x0F5DB703u, 0x54E7F46Fu, 0xA6925FDDu, 0xFD281CB1u,
    0x11E6D905u, 0x4A5C9A69u, 0x41BC78BEu, 0x1A063BD2u, 0xF6C8FE66u, 0xAD72BD0Au,
    0xE1093BC8u, 0xBAB378A4u, 0x567DBD10u, 0x0DC7FE7Cu, 0x06271CABu, 0x5D9D5FC7u,
    0xB1539A73u, 0xEAE9D91Fu, 0x29A497F7u, 0x721ED49Bu, 0x9ED0112Fu, 0xC56A5243u,
    0xCE8AB094u, 0x9530F3F8u, 0x79FE364Cu, 0x22447520u, 0x6E3FF3E2u, 0x3585B08Eu,
    0xD94B753Au, 0x82F13656u, 0x8911D481u, 0xD2AB97EDu, 0x3E655259u, 0x65DF1135u,
    0x3138E55Au, 0x6A82A636u, 0x864C6382u, 0xDDF620EEu, 0xD616C239u, 0x8DAC8155u,
    0x616244E1u, 0x3AD8078Du, 0x76A3814Fu, 0x2D19C223u, 0xC1D70797u, 0x9A6D44FBu,
    0x918DA62Cu, 0xCA37E540u, 0x26F920F4u, 0x7D436398u, 0xBE0E2D70u, 0xE5B46E1Cu,
    0x097AABA8u, 0x52C0E8C4u, 0x59200A13u, 0x029A497Fu, 0xEE548CCBu, 0xB5EECFA7u,
    0xF9954965u, 0xA22F0A09u, 0x4EE1CFBDu, 0x155B8CD1u, 0x1EBB6E06u, 0x45012D6Au,
    0xA9CFE8DEu, 0xF275ABB2u, 0xC4E39569u, 0x9F59D605u, 0x739713B1u, 0x282D50DDu,
    0x23CDB20Au, 0x7877F166u, 0x94B934D2u, 0xCF0377BEu, 0x8378F17Cu, 0xD8C2B210u,
    0x340C77A4u, 0x6FB634C8u, 0x6456D61Fu, 0x3FEC9573u, 0xD32250C7u, 0x889813ABu,
    0x4BD55D43u, 0x106F1E2Fu, 0xFCA1DB9Bu, 0xA71B98F7u, 0xACFB7A20u, 0xF741394Cu,
    0x1B8FFCF8u, 0x4035BF94u, 0x0C4E3956u, 0x57F47A3Au, 0xBB3ABF8Eu, 0xE080FCE2u,
    0xEB601E35u, 0xB0DA5D59u, 0x5C1498EDu, 0x07AEDB81u, 0x53492FEEu, 0x08F36C82u,
    0xE43DA936u, 0xBF87EA5Au, 0xB467088Du, 0xEFDD4BE1u, 0x03138E55u, 0x58A9CD39u,
    0x14D24BFBu, 0x4F680897u, 0xA3A6CD23u, 0xF81C8E4Fu, 0xF3FC6C98u, 0xA8462FF4u,
    0x4488EA40u, 0x1F32A92Cu, 0xDC7FE7C4u, 0x87C5A4A8u, 0x6B0B611Cu, 0x30B12270u,
    0x3B51C0A7u, 0x60EB83CBu, 0x8C25467Fu, 0xD79F0513u, 0x9BE483D1u, 0xC05EC0BDu,
    0x2C900509u, 0x772A4665u, 0x7CCAA4B2u, 0x2770E7DEu, 0xCBBE226Au, 0x90046106u,
    0x6271CAB4u, 0x39CB89D8u, 0xD5054C6Cu, 0x8EBF0F00u, 0x855FEDD7u, 0xDEE5AEBBu,
    0x322B6B0Fu, 0x69912863u, 0x25EAAEA1u, 0x7E50EDCDu, 0x929E2879u, 0xC9246B15u,
    0xC2C489C2u, 0x997ECAAEu, 0x75B00F1Au, 0x2E0A4C76u, 0xED47029Eu, 0xB6FD41F2u,
    0x5A338446u, 0x0189C72Au, 0x0A6925FDu, 0x51D36691u, 0xBD1DA325u, 0xE6A7E049u,
    0xAADC668Bu, 0xF16625E7u, 0x1DA8E053u, 0x4612A33Fu, 0x4DF241E8u, 0x16480284u,
    0xFA86C730u, 0xA13C845Cu, 0xF5DB7033u, 0xAE61335Fu, 0x42AFF6EBu, 0x1915B587u,
    0x12F55750u, 0x494F143Cu, 0xA581D188u, 0xFE3B92E4u, 0xB2401426u, 0xE9FA574Au,
    0x053492FEu, 0x5E8ED192u, 0x556E3345u, 0x0ED47029u, 0xE21AB59Du, 0xB9A0F6F1u,
    0x7AEDB819u, 0x2157FB75u, 0xCD993EC1u, 0x96237DADu, 0x9DC39F7Au, 0xC679DC16u,
    0x2AB719A2u, 0x710D5ACEu, 0x3D76DC0Cu, 0x66CC9F60u, 0x8A025AD4u, 0xD1B819B8u,
    0xDA58FB6Fu, 0x81E2B803u, 0x6D2C7DB7u, 0x36963EDBu,
};
inline uint32_t crcEpochTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

enum class PixelMode : uint16_t {
    Muted = 0,
    Authoritative = 4,
    Faded = 2,
    Sleeping = 12,
    Active = 5,
    Culled = 6,
    Dirty = 7,
    Duplicate = 14,
    Occluded = 8,
    OneShot = 9,
    Sequenced = 10,
    Streaming = 22
};
inline const char* toString(PixelMode v) {
    switch (v) {
        case PixelMode::Muted: return "Muted";
        case PixelMode::Authoritative: return "Authoritative";
        case PixelMode::Faded: return "Faded";
        case PixelMode::Sleeping: return "Sleeping";
        case PixelMode::Active: return "Active";
        case PixelMode::Culled: return "Culled";
        case PixelMode::Dirty: return "Dirty";
        case PixelMode::Duplicate: return "Duplicate";
        case PixelMode::Occluded: return "Occluded";
        case PixelMode::OneShot: return "OneShot";
        case PixelMode::Sequenced: return "Sequenced";
        case PixelMode::Streaming: return "Streaming";
    }
    return "?";
}

// GlyphTable: reflected CRC table for polynomial 0xAD420D5D.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0xD63614E1u, 0xF6E83379u, 0x20DE2798u, 0xB7547C49u, 0x616268A8u,
    0x41BC4F30u, 0x978A5BD1u, 0x342CE229u, 0xE21AF6C8u, 0xC2C4D150u, 0x14F2C5B1u,
    0x83789E60u, 0x554E8A81u, 0x7590AD19u, 0xA3A6B9F8u, 0x6859C452u, 0xBE6FD0B3u,
    0x9EB1F72Bu, 0x4887E3CAu, 0xDF0DB81Bu, 0x093BACFAu, 0x29E58B62u, 0xFFD39F83u,
    0x5C75267Bu, 0x8A43329Au, 0xAA9D1502u, 0x7CAB01E3u, 0xEB215A32u, 0x3D174ED3u,
    0x1DC9694Bu, 0xCBFF7DAAu, 0xD0B388A4u, 0x06859C45u, 0x265BBBDDu, 0xF06DAF3Cu,
    0x67E7F4EDu, 0xB1D1E00Cu, 0x910FC794u, 0x4739D375u, 0xE49F6A8Du, 0x32A97E6Cu,
    0x127759F4u, 0xC4414D15u, 0x53CB16C4u, 0x85FD0225u, 0xA52325BDu, 0x7315315Cu,
    0xB8EA4CF6u, 0x6EDC5817u, 0x4E027F8Fu, 0x98346B6Eu, 0x0FBE30BFu, 0xD988245Eu,
    0xF95603C6u, 0x2F601727u, 0x8CC6AEDFu, 0x5AF0BA3Eu, 0x7A2E9DA6u, 0xAC188947u,
    0x3B92D296u, 0xEDA4C677u, 0xCD7AE1EFu, 0x1B4CF50Eu, 0xFBE30BF3u, 0x2DD51F12u,
    0x0D0B388Au, 0xDB3D2C6Bu, 0x4CB777BAu, 0x9A81635Bu, 0xBA5F44C3u, 0x6C695022u,
    0xCFCFE9DAu, 0x19F9FD3Bu, 0x3927DAA3u, 0xEF11CE42u, 0x789B9593u, 0xAEAD8172u,
    0x8E73A6EAu, 0x5845B20Bu, 0x93BACFA1u, 0x458CDB40u, 0x6552FCD8u, 0xB364E839u,
    0x24EEB3E8u, 0xF2D8A709u, 0xD2068091u, 0x04309470u, 0xA7962D88u, 0x71A03969u,
    0x517E1EF1u, 0x87480A10u, 0x10C251C1u, 0xC6F44520u, 0xE62A62B8u, 0x301C7659u,
    0x2B508357u, 0xFD6697B6u, 0xDDB8B02Eu, 0x0B8EA4CFu, 0x9C04FF1Eu, 0x4A32EBFFu,
    0x6AECCC67u, 0xBCDAD886u, 0x1F7C617Eu, 0xC94A759Fu, 0xE9945207u, 0x3FA246E6u,
    0xA8281D37u, 0x7E1E09D6u, 0x5EC02E4Eu, 0x88F63AAFu, 0x43094705u, 0x953F53E4u,
    0xB5E1747Cu, 0x63D7609Du, 0xF45D3B4Cu, 0x226B2FADu, 0x02B50835u, 0xD4831CD4u,
    0x7725A52Cu, 0xA113B1CDu, 0x81CD9655u, 0x57FB82B4u, 0xC071D965u, 0x1647CD84u,
    0x3699EA1Cu, 0xE0AFFEFDu, 0xAD420D5Du, 0x7B7419BCu, 0x5BAA3E24u, 0x8D9C2AC5u,
    0x1A167114u, 0xCC2065F5u, 0xECFE426Du, 0x3AC8568Cu, 0x996EEF74u, 0x4F58FB95u,
    0x6F86DC0Du, 0xB9B0C8ECu, 0x2E3A933Du, 0xF80C87DCu, 0xD8D2A044u, 0x0EE4B4A5u,
    0xC51BC90Fu, 0x132DDDEEu, 0x33F3FA76u, 0xE5C5EE97u, 0x724FB546u, 0xA479A1A7u,
    0x84A7863Fu, 0x529192DEu, 0xF1372B26u, 0x27013FC7u, 0x07DF185Fu, 0xD1E90CBEu,
    0x4663576Fu, 0x9055438Eu, 0xB08B6416u, 0x66BD70F7u, 0x7DF185F9u, 0xABC79118u,
    0x8B19B680u, 0x5D2FA261u, 0xCAA5F9B0u, 0x1C93ED51u, 0x3C4DCAC9u, 0xEA7BDE28u,
    0x49DD67D0u, 0x9FEB7331u, 0xBF3554A9u, 0x69034048u, 0xFE891B99u, 0x28BF0F78u,
    0x086128E0u, 0xDE573C01u, 0x15A841ABu, 0xC39E554Au, 0xE34072D2u, 0x35766633u,
    0xA2FC3DE2u, 0x74CA2903u, 0x54140E9Bu, 0x82221A7Au, 0x2184A382u, 0xF7B2B763u,
    0xD76C90FBu, 0x015A841Au, 0x96D0DFCBu, 0x40E6CB2Au, 0x6038ECB2u, 0xB60EF853u,
    0x56A106AEu, 0x8097124Fu, 0xA04935D7u, 0x767F2136u, 0xE1F57AE7u, 0x37C36E06u,
    0x171D499Eu, 0xC12B5D7Fu, 0x628DE487u, 0xB4BBF066u, 0x9465D7FEu, 0x4253C31Fu,
    0xD5D998CEu, 0x03EF8C2Fu, 0x2331ABB7u, 0xF507BF56u, 0x3EF8C2FCu, 0xE8CED61Du,
    0xC810F185u, 0x1E26E564u, 0x89ACBEB5u, 0x5F9AAA54u, 0x7F448DCCu, 0xA972992Du,
    0x0AD420D5u, 0xDCE23434u, 0xFC3C13ACu, 0x2A0A074Du, 0xBD805C9Cu, 0x6BB6487Du,
    0x4B686FE5u, 0x9D5E7B04u, 0x86128E0Au, 0x50249AEBu, 0x70FABD73u, 0xA6CCA992u,
    0x3146F243u, 0xE770E6A2u, 0xC7AEC13Au, 0x1198D5DBu, 0xB23E6C23u, 0x640878C2u,
    0x44D65F5Au, 0x92E04BBBu, 0x056A106Au, 0xD35C048Bu, 0xF3822313u, 0x25B437F2u,
    0xEE4B4A58u, 0x387D5EB9u, 0x18A37921u, 0xCE956DC0u, 0x591F3611u, 0x8F2922F0u,
    0xAFF70568u, 0x79C11189u, 0xDA67A871u, 0x0C51BC90u, 0x2C8F9B08u, 0xFAB98FE9u,
    0x6D33D438u, 0xBB05C0D9u, 0x9BDBE741u, 0x4DEDF3A0u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
