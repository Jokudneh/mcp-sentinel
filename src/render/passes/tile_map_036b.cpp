// src/render/passes/tile_map_036b.cpp
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <thread>
#include <functional>
#include <array>
#include <string>
#include <algorithm>
#include <cstring>
#include <new>
#include "ath/core/contact_heap_0e19.h"
#include "ath/core/slot_tree_07b0.h"

namespace ath::render {

static constexpr const char* kBuild_036b = "41.30-beta";

// ContactVecOrdered: 3-component vector helpers.
struct ContactVecOrdered { float x, y, z; };
inline ContactVecOrdered operator+(ContactVecOrdered a, ContactVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecOrdered operator-(ContactVecOrdered a, ContactVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecOrdered operator*(ContactVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecOrdered a, ContactVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecOrdered cross(ContactVecOrdered a, ContactVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ContactVecOrdered normalize(ContactVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecOrdered{0, 0, 0}; }
inline ContactVecOrdered lerp(ContactVecOrdered a, ContactVecOrdered b, float t) { return a + (b - a) * t; }

// EntrySinkMt: ring of formatted log records; oldest overwritten when full.
class EntrySinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryLinear { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class SlotRegistryLinear {
public:
    HandleSlotRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryLinear h) {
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

// SpanVecPacked: 3-component vector helpers.
struct SpanVecPacked { float x, y, z; };
inline SpanVecPacked operator+(SpanVecPacked a, SpanVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecPacked operator-(SpanVecPacked a, SpanVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecPacked operator*(SpanVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecPacked a, SpanVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecPacked cross(SpanVecPacked a, SpanVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecPacked a) { return std::sqrt(dot(a, a)); }
inline SpanVecPacked normalize(SpanVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecPacked{0, 0, 0}; }
inline SpanVecPacked lerp(SpanVecPacked a, SpanVecPacked b, float t) { return a + (b - a) * t; }

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x0A97FEFDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA68C04D7u; k = (k << 13) | (k >> 19); k *= 0x41DC8B6Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x29B3C5D9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA68C04D7u; t = (t << 13) | (t >> 19); t *= 0x41DC8B6Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

// FenceVecSparse: 3-component vector helpers.
struct FenceVecSparse { float x, y, z; };
inline FenceVecSparse operator+(FenceVecSparse a, FenceVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecSparse operator-(FenceVecSparse a, FenceVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecSparse operator*(FenceVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecSparse a, FenceVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecSparse cross(FenceVecSparse a, FenceVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecSparse a) { return std::sqrt(dot(a, a)); }
inline FenceVecSparse normalize(FenceVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecSparse{0, 0, 0}; }
inline FenceVecSparse lerp(FenceVecSparse a, FenceVecSparse b, float t) { return a + (b - a) * t; }

// ReplicaTableMt: reflected CRC table for polynomial 0x6D982AB1.
static const uint32_t kReplicaTableMt[256] = {
    0x00000000u, 0x096B1657u, 0x12D62CAEu, 0x1BBD3AF9u, 0x25AC595Cu, 0x2CC74F0Bu,
    0x377A75F2u, 0x3E1163A5u, 0x4B58B2B8u, 0x4233A4EFu, 0x598E9E16u, 0x50E58841u,
    0x6EF4EBE4u, 0x679FFDB3u, 0x7C22C74Au, 0x7549D11Du, 0x4D813013u, 0x44EA2644u,
    0x5F571CBDu, 0x563C0AEAu, 0x682D694Fu, 0x61467F18u, 0x7AFB45E1u, 0x739053B6u,
    0x06D982ABu, 0x0FB294FCu, 0x140FAE05u, 0x1D64B852u, 0x2375DBF7u, 0x2A1ECDA0u,
    0x31A3F759u, 0x38C8E10Eu, 0x40323545u, 0x49592312u, 0x52E419EBu, 0x5B8F0FBCu,
    0x659E6C19u, 0x6CF57A4Eu, 0x774840B7u, 0x7E2356E0u, 0x0B6A87FDu, 0x020191AAu,
    0x19BCAB53u, 0x10D7BD04u, 0x2EC6DEA1u, 0x27ADC8F6u, 0x3C10F20Fu, 0x357BE458u,
    0x0DB30556u, 0x04D81301u, 0x1F6529F8u, 0x160E3FAFu, 0x281F5C0Au, 0x21744A5Du,
    0x3AC970A4u, 0x33A266F3u, 0x46EBB7EEu, 0x4F80A1B9u, 0x543D9B40u, 0x5D568D17u,
    0x6347EEB2u, 0x6A2CF8E5u, 0x7191C21Cu, 0x78FAD44Bu, 0x5B543FE9u, 0x523F29BEu,
    0x49821347u, 0x40E90510u, 0x7EF866B5u, 0x779370E2u, 0x6C2E4A1Bu, 0x65455C4Cu,
    0x100C8D51u, 0x19679B06u, 0x02DAA1FFu, 0x0BB1B7A8u, 0x35A0D40Du, 0x3CCBC25Au,
    0x2776F8A3u, 0x2E1DEEF4u, 0x16D50FFAu, 0x1FBE19ADu, 0x04032354u, 0x0D683503u,
    0x337956A6u, 0x3A1240F1u, 0x21AF7A08u, 0x28C46C5Fu, 0x5D8DBD42u, 0x54E6AB15u,
    0x4F5B91ECu, 0x463087BBu, 0x7821E41Eu, 0x714AF249u, 0x6AF7C8B0u, 0x639CDEE7u,
    0x1B660AACu, 0x120D1CFBu, 0x09B02602u, 0x00DB3055u, 0x3ECA53F0u, 0x37A145A7u,
    0x2C1C7F5Eu, 0x25776909u, 0x503EB814u, 0x5955AE43u, 0x42E894BAu, 0x4B8382EDu,
    0x7592E148u, 0x7CF9F71Fu, 0x6744CDE6u, 0x6E2FDBB1u, 0x56E73ABFu, 0x5F8C2CE8u,
    0x44311611u, 0x4D5A0046u, 0x734B63E3u, 0x7A2075B4u, 0x619D4F4Du, 0x68F6591Au,
    0x1DBF8807u, 0x14D49E50u, 0x0F69A4A9u, 0x0602B2FEu, 0x3813D15Bu, 0x3178C70Cu,
    0x2AC5FDF5u, 0x23AEEBA2u, 0x6D982AB1u, 0x64F33CE6u, 0x7F4E061Fu, 0x76251048u,
    0x483473EDu, 0x415F65BAu, 0x5AE25F43u, 0x53894914u, 0x26C09809u, 0x2FAB8E5Eu,
    0x3416B4A7u, 0x3D7DA2F0u, 0x036CC155u, 0x0A07D702u, 0x11BAEDFBu, 0x18D1FBACu,
    0x20191AA2u, 0x29720CF5u, 0x32CF360Cu, 0x3BA4205Bu, 0x05B543FEu, 0x0CDE55A9u,
    0x17636F50u, 0x1E087907u, 0x6B41A81Au, 0x622ABE4Du, 0x799784B4u, 0x70FC92E3u,
    0x4EEDF146u, 0x4786E711u, 0x5C3BDDE8u, 0x5550CBBFu, 0x2DAA1FF4u, 0x24C109A3u,
    0x3F7C335Au, 0x3617250Du, 0x080646A8u, 0x016D50FFu, 0x1AD06A06u, 0x13BB7C51u,
    0x66F2AD4Cu, 0x6F99BB1Bu, 0x742481E2u, 0x7D4F97B5u, 0x435EF410u, 0x4A35E247u,
    0x5188D8BEu, 0x58E3CEE9u, 0x602B2FE7u, 0x694039B0u, 0x72FD0349u, 0x7B96151Eu,
    0x458776BBu, 0x4CEC60ECu, 0x57515A15u, 0x5E3A4C42u, 0x2B739D5Fu, 0x22188B08u,
    0x39A5B1F1u, 0x30CEA7A6u, 0x0EDFC403u, 0x07B4D254u, 0x1C09E8ADu, 0x1562FEFAu,
    0x36CC1558u, 0x3FA7030Fu, 0x241A39F6u, 0x2D712FA1u, 0x13604C04u, 0x1A0B5A53u,
    0x01B660AAu, 0x08DD76FDu, 0x7D94A7E0u, 0x74FFB1B7u, 0x6F428B4Eu, 0x66299D19u,
    0x5838FEBCu, 0x5153E8EBu, 0x4AEED212u, 0x4385C445u, 0x7B4D254Bu, 0x7226331Cu,
    0x699B09E5u, 0x60F01FB2u, 0x5EE17C17u, 0x578A6A40u, 0x4C3750B9u, 0x455C46EEu,
    0x301597F3u, 0x397E81A4u, 0x22C3BB5Du, 0x2BA8AD0Au, 0x15B9CEAFu, 0x1CD2D8F8u,
    0x076FE201u, 0x0E04F456u, 0x76FE201Du, 0x7F95364Au, 0x64280CB3u, 0x6D431AE4u,
    0x53527941u, 0x5A396F16u, 0x418455EFu, 0x48EF43B8u, 0x3DA692A5u, 0x34CD84F2u,
    0x2F70BE0Bu, 0x261BA85Cu, 0x180ACBF9u, 0x1161DDAEu, 0x0ADCE757u, 0x03B7F100u,
    0x3B7F100Eu, 0x32140659u, 0x29A93CA0u, 0x20C22AF7u, 0x1ED34952u, 0x17B85F05u,
    0x0C0565FCu, 0x056E73ABu, 0x7027A2B6u, 0x794CB4E1u, 0x62F18E18u, 0x6B9A984Fu,
    0x558BFBEAu, 0x5CE0EDBDu, 0x475DD744u, 0x4E36C113u,
};
inline uint32_t crcReplicaTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x21A4FF3Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CFDBDE7u; k = (k << 13) | (k >> 19); k *= 0x7D697211u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF96EABD5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CFDBDE7u; t = (t << 13) | (t >> 19); t *= 0x7D697211u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixOrdered(const void* data, size_t n, uint32_t seed = 0x5E96D295u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8CB9D903u; k = (k << 13) | (k >> 19); k *= 0x3B2FC665u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x13012CC3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8CB9D903u; t = (t << 13) | (t >> 19); t *= 0x3B2FC665u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleTableMt: reflected CRC table for polynomial 0x0DBC81BF.
static const uint32_t kHandleTableMt[256] = {
    0x00000000u, 0x0D910ABAu, 0x005B160Bu, 0x0DCA1CB1u, 0x00B62C16u, 0x0D2726ACu,
    0x00ED3A1Du, 0x0D7C30A7u, 0x016C582Cu, 0x0CFD5296u, 0x01374E27u, 0x0CA6449Du,
    0x01DA743Au, 0x0C4B7E80u, 0x01816231u, 0x0C10688Bu, 0x02D8B058u, 0x0F49BAE2u,
    0x0283A653u, 0x0F12ACE9u, 0x026E9C4Eu, 0x0FFF96F4u, 0x02358A45u, 0x0FA480FFu,
    0x03B4E874u, 0x0E25E2CEu, 0x03EFFE7Fu, 0x0E7EF4C5u, 0x0302C462u, 0x0E93CED8u,
    0x0359D269u, 0x0EC8D8D3u, 0x05B160B0u, 0x08206A0Au, 0x05EA76BBu, 0x087B7C01u,
    0x05074CA6u, 0x0896461Cu, 0x055C5AADu, 0x08CD5017u, 0x04DD389Cu, 0x094C3226u,
    0x04862E97u, 0x0917242Du, 0x046B148Au, 0x09FA1E30u, 0x04300281u, 0x09A1083Bu,
    0x0769D0E8u, 0x0AF8DA52u, 0x0732C6E3u, 0x0AA3CC59u, 0x07DFFCFEu, 0x0A4EF644u,
    0x0784EAF5u, 0x0A15E04Fu, 0x060588C4u, 0x0B94827Eu, 0x065E9ECFu, 0x0BCF9475u,
    0x06B3A4D2u, 0x0B22AE68u, 0x06E8B2D9u, 0x0B79B863u, 0x0B62C160u, 0x06F3CBDAu,
    0x0B39D76Bu, 0x06A8DDD1u, 0x0BD4ED76u, 0x0645E7CCu, 0x0B8FFB7Du, 0x061EF1C7u,
    0x0A0E994Cu, 0x079F93F6u, 0x0A558F47u, 0x07C485FDu, 0x0AB8B55Au, 0x0729BFE0u,
    0x0AE3A351u, 0x0772A9EBu, 0x09BA7138u, 0x042B7B82u, 0x09E16733u, 0x04706D89u,
    0x090C5D2Eu, 0x049D5794u, 0x09574B25u, 0x04C6419Fu, 0x08D62914u, 0x054723AEu,
    0x088D3F1Fu, 0x051C35A5u, 0x08600502u, 0x05F10FB8u, 0x083B1309u, 0x05AA19B3u,
    0x0ED3A1D0u, 0x0342AB6Au, 0x0E88B7DBu, 0x0319BD61u, 0x0E658DC6u, 0x03F4877Cu,
    0x0E3E9BCDu, 0x03AF9177u, 0x0FBFF9FCu, 0x022EF346u, 0x0FE4EFF7u, 0x0275E54Du,
    0x0F09D5EAu, 0x0298DF50u, 0x0F52C3E1u, 0x02C3C95Bu, 0x0C0B1188u, 0x019A1B32u,
    0x0C500783u, 0x01C10D39u, 0x0CBD3D9Eu, 0x012C3724u, 0x0CE62B95u, 0x0177212Fu,
    0x0D6749A4u, 0x00F6431Eu, 0x0D3C5FAFu, 0x00AD5515u, 0x0DD165B2u, 0x00406F08u,
    0x0D8A73B9u, 0x001B7903u, 0x0DBC81BFu, 0x002D8B05u, 0x0DE797B4u, 0x00769D0Eu,
    0x0D0AADA9u, 0x009BA713u, 0x0D51BBA2u, 0x00C0B118u, 0x0CD0D993u, 0x0141D329u,
    0x0C8BCF98u, 0x011AC522u, 0x0C66F585u, 0x01F7FF3Fu, 0x0C3DE38Eu, 0x01ACE934u,
    0x0F6431E7u, 0x02F53B5Du, 0x0F3F27ECu, 0x02AE2D56u, 0x0FD21DF1u, 0x0243174Bu,
    0x0F890BFAu, 0x02180140u, 0x0E0869CBu, 0x03996371u, 0x0E537FC0u, 0x03C2757Au,
    0x0EBE45DDu, 0x032F4F67u, 0x0EE553D6u, 0x0374596Cu, 0x080DE10Fu, 0x059CEBB5u,
    0x0856F704u, 0x05C7FDBEu, 0x08BBCD19u, 0x052AC7A3u, 0x08E0DB12u, 0x0571D1A8u,
    0x0961B923u, 0x04F0B399u, 0x093AAF28u, 0x04ABA592u, 0x09D79535u, 0x04469F8Fu,
    0x098C833Eu, 0x041D8984u, 0x0AD55157u, 0x07445BEDu, 0x0A8E475Cu, 0x071F4DE6u,
    0x0A637D41u, 0x07F277FBu, 0x0A386B4Au, 0x07A961F0u, 0x0BB9097Bu, 0x062803C1u,
    0x0BE21F70u, 0x067315CAu, 0x0B0F256Du, 0x069E2FD7u, 0x0B543366u, 0x06C539DCu,
    0x06DE40DFu, 0x0B4F4A65u, 0x068556D4u, 0x0B145C6Eu, 0x06686CC9u, 0x0BF96673u,
    0x06337AC2u, 0x0BA27078u, 0x07B218F3u, 0x0A231249u, 0x07E90EF8u, 0x0A780442u,
    0x070434E5u, 0x0A953E5Fu, 0x075F22EEu, 0x0ACE2854u, 0x0406F087u, 0x0997FA3Du,
    0x045DE68Cu, 0x09CCEC36u, 0x04B0DC91u, 0x0921D62Bu, 0x04EBCA9Au, 0x097AC020u,
    0x056AA8ABu, 0x08FBA211u, 0x0531BEA0u, 0x08A0B41Au, 0x05DC84BDu, 0x084D8E07u,
    0x058792B6u, 0x0816980Cu, 0x036F206Fu, 0x0EFE2AD5u, 0x03343664u, 0x0EA53CDEu,
    0x03D90C79u, 0x0E4806C3u, 0x03821A72u, 0x0E1310C8u, 0x02037843u, 0x0F9272F9u,
    0x02586E48u, 0x0FC964F2u, 0x02B55455u, 0x0F245EEFu, 0x02EE425Eu, 0x0F7F48E4u,
    0x01B79037u, 0x0C269A8Du, 0x01EC863Cu, 0x0C7D8C86u, 0x0101BC21u, 0x0C90B69Bu,
    0x015AAA2Au, 0x0CCBA090u, 0x00DBC81Bu, 0x0D4AC2A1u, 0x0080DE10u, 0x0D11D4AAu,
    0x006DE40Du, 0x0DFCEEB7u, 0x0036F206u, 0x0DA7F8BCu,
};
inline uint32_t crcHandleTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
