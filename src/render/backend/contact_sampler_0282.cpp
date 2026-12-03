// src/render/backend/contact_sampler_0282.cpp
// ath engine 41.30-beta -- render/backend
#include <cstddef>
#include <string>
#include <vector>
#include <cstring>
#include <cmath>
#include <utility>
#include <new>
#include "ath/ui/slot_tree_02c4.h"

namespace ath::render {

static constexpr const char* kBuild_0282 = "41.30-beta";

// BatchRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryShared { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class BatchRegistryShared {
public:
    HandleBatchRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryShared h) {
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

enum class BucketStateStable : uint16_t {
    Stalled = 0,
    Idle = 4,
    Shared = 5,
    Streaming = 6,
    Unique = 7,
    Dirty = 8,
    Dynamic = 12,
    Lost = 9,
    Duplicate = 10,
    Late = 11,
    Draining = 40,
    Acked = 13
};
inline const char* toString(BucketStateStable v) {
    switch (v) {
        case BucketStateStable::Stalled: return "Stalled";
        case BucketStateStable::Idle: return "Idle";
        case BucketStateStable::Shared: return "Shared";
        case BucketStateStable::Streaming: return "Streaming";
        case BucketStateStable::Unique: return "Unique";
        case BucketStateStable::Dirty: return "Dirty";
        case BucketStateStable::Dynamic: return "Dynamic";
        case BucketStateStable::Lost: return "Lost";
        case BucketStateStable::Duplicate: return "Duplicate";
        case BucketStateStable::Late: return "Late";
        case BucketStateStable::Draining: return "Draining";
        case BucketStateStable::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x32B9E94Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5393D11u; k = (k << 17) | (k >> 15); k *= 0xDA43B4F5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x211929B9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5393D11u; t = (t << 17) | (t >> 15); t *= 0xDA43B4F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVecLite: 3-component vector helpers.
struct VoiceVecLite { float x, y, z; };
inline VoiceVecLite operator+(VoiceVecLite a, VoiceVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecLite operator-(VoiceVecLite a, VoiceVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecLite operator*(VoiceVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecLite a, VoiceVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecLite cross(VoiceVecLite a, VoiceVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecLite a) { return std::sqrt(dot(a, a)); }
inline VoiceVecLite normalize(VoiceVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecLite{0, 0, 0}; }
inline VoiceVecLite lerp(VoiceVecLite a, VoiceVecLite b, float t) { return a + (b - a) * t; }

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneTablePacked: reflected CRC table for polynomial 0x80E9D7B7.
static const uint32_t kLaneTablePacked[256] = {
    0x00000000u, 0xD382726Bu, 0xA6D74BB9u, 0x755539D2u, 0x4C7D381Du, 0x9FFF4A76u,
    0xEAAA73A4u, 0x392801CFu, 0x98FA703Au, 0x4B780251u, 0x3E2D3B83u, 0xEDAF49E8u,
    0xD4874827u, 0x07053A4Cu, 0x7250039Eu, 0xA1D271F5u, 0x30274F1Bu, 0xE3A53D70u,
    0x96F004A2u, 0x457276C9u, 0x7C5A7706u, 0xAFD8056Du, 0xDA8D3CBFu, 0x090F4ED4u,
    0xA8DD3F21u, 0x7B5F4D4Au, 0x0E0A7498u, 0xDD8806F3u, 0xE4A0073Cu, 0x37227557u,
    0x42774C85u, 0x91F53EEEu, 0x604E9E36u, 0xB3CCEC5Du, 0xC699D58Fu, 0x151BA7E4u,
    0x2C33A62Bu, 0xFFB1D440u, 0x8AE4ED92u, 0x59669FF9u, 0xF8B4EE0Cu, 0x2B369C67u,
    0x5E63A5B5u, 0x8DE1D7DEu, 0xB4C9D611u, 0x674BA47Au, 0x121E9DA8u, 0xC19CEFC3u,
    0x5069D12Du, 0x83EBA346u, 0xF6BE9A94u, 0x253CE8FFu, 0x1C14E930u, 0xCF969B5Bu,
    0xBAC3A289u, 0x6941D0E2u, 0xC893A117u, 0x1B11D37Cu, 0x6E44EAAEu, 0xBDC698C5u,
    0x84EE990Au, 0x576CEB61u, 0x2239D2B3u, 0xF1BBA0D8u, 0xC09D3C6Cu, 0x131F4E07u,
    0x664A77D5u, 0xB5C805BEu, 0x8CE00471u, 0x5F62761Au, 0x2A374FC8u, 0xF9B53DA3u,
    0x58674C56u, 0x8BE53E3Du, 0xFEB007EFu, 0x2D327584u, 0x141A744Bu, 0xC7980620u,
    0xB2CD3FF2u, 0x614F4D99u, 0xF0BA7377u, 0x2338011Cu, 0x566D38CEu, 0x85EF4AA5u,
    0xBCC74B6Au, 0x6F453901u, 0x1A1000D3u, 0xC99272B8u, 0x6840034Du, 0xBBC27126u,
    0xCE9748F4u, 0x1D153A9Fu, 0x243D3B50u, 0xF7BF493Bu, 0x82EA70E9u, 0x51680282u,
    0xA0D3A25Au, 0x7351D031u, 0x0604E9E3u, 0xD5869B88u, 0xECAE9A47u, 0x3F2CE82Cu,
    0x4A79D1FEu, 0x99FBA395u, 0x3829D260u, 0xEBABA00Bu, 0x9EFE99D9u, 0x4D7CEBB2u,
    0x7454EA7Du, 0xA7D69816u, 0xD283A1C4u, 0x0101D3AFu, 0x90F4ED41u, 0x43769F2Au,
    0x3623A6F8u, 0xE5A1D493u, 0xDC89D55Cu, 0x0F0BA737u, 0x7A5E9EE5u, 0xA9DCEC8Eu,
    0x080E9D7Bu, 0xDB8CEF10u, 0xAED9D6C2u, 0x7D5BA4A9u, 0x4473A566u, 0x97F1D70Du,
    0xE2A4EEDFu, 0x31269CB4u, 0x80E9D7B7u, 0x536BA5DCu, 0x263E9C0Eu, 0xF5BCEE65u,
    0xCC94EFAAu, 0x1F169DC1u, 0x6A43A413u, 0xB9C1D678u, 0x1813A78Du, 0xCB91D5E6u,
    0xBEC4EC34u, 0x6D469E5Fu, 0x546E9F90u, 0x87ECEDFBu, 0xF2B9D429u, 0x213BA642u,
    0xB0CE98ACu, 0x634CEAC7u, 0x1619D315u, 0xC59BA17Eu, 0xFCB3A0B1u, 0x2F31D2DAu,
    0x5A64EB08u, 0x89E69963u, 0x2834E896u, 0xFBB69AFDu, 0x8EE3A32Fu, 0x5D61D144u,
    0x6449D08Bu, 0xB7CBA2E0u, 0xC29E9B32u, 0x111CE959u, 0xE0A74981u, 0x33253BEAu,
    0x46700238u, 0x95F27053u, 0xACDA719Cu, 0x7F5803F7u, 0x0A0D3A25u, 0xD98F484Eu,
    0x785D39BBu, 0xABDF4BD0u, 0xDE8A7202u, 0x0D080069u, 0x342001A6u, 0xE7A273CDu,
    0x92F74A1Fu, 0x41753874u, 0xD080069Au, 0x030274F1u, 0x76574D23u, 0xA5D53F48u,
    0x9CFD3E87u, 0x4F7F4CECu, 0x3A2A753Eu, 0xE9A80755u, 0x487A76A0u, 0x9BF804CBu,
    0xEEAD3D19u, 0x3D2F4F72u, 0x04074EBDu, 0xD7853CD6u, 0xA2D00504u, 0x7152776Fu,
    0x4074EBDBu, 0x93F699B0u, 0xE6A3A062u, 0x3521D209u, 0x0C09D3C6u, 0xDF8BA1ADu,
    0xAADE987Fu, 0x795CEA14u, 0xD88E9BE1u, 0x0B0CE98Au, 0x7E59D058u, 0xADDBA233u,
    0x94F3A3FCu, 0x4771D197u, 0x3224E845u, 0xE1A69A2Eu, 0x7053A4C0u, 0xA3D1D6ABu,
    0xD684EF79u, 0x05069D12u, 0x3C2E9CDDu, 0xEFACEEB6u, 0x9AF9D764u, 0x497BA50Fu,
    0xE8A9D4FAu, 0x3B2BA691u, 0x4E7E9F43u, 0x9DFCED28u, 0xA4D4ECE7u, 0x77569E8Cu,
    0x0203A75Eu, 0xD181D535u, 0x203A75EDu, 0xF3B80786u, 0x86ED3E54u, 0x556F4C3Fu,
    0x6C474DF0u, 0xBFC53F9Bu, 0xCA900649u, 0x19127422u, 0xB8C005D7u, 0x6B4277BCu,
    0x1E174E6Eu, 0xCD953C05u, 0xF4BD3DCAu, 0x273F4FA1u, 0x526A7673u, 0x81E80418u,
    0x101D3AF6u, 0xC39F489Du, 0xB6CA714Fu, 0x65480324u, 0x5C6002EBu, 0x8FE27080u,
    0xFAB74952u, 0x29353B39u, 0x88E74ACCu, 0x5B6538A7u, 0x2E300175u, 0xFDB2731Eu,
    0xC49A72D1u, 0x171800BAu, 0x624D3968u, 0xB1CF4B03u,
};
inline uint32_t crcLaneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFrameMixShared(const void* data, size_t n, uint32_t seed = 0xA97DAB08u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4B8E7C09u; k = (k << 14) | (k >> 18); k *= 0x7B24F50Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEE1F4995u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4B8E7C09u; t = (t << 14) | (t >> 18); t *= 0x7B24F50Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xCA2F2D5Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF3D500D5u; k = (k << 16) | (k >> 16); k *= 0x8D541BD1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x47D69636u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF3D500D5u; t = (t << 16) | (t >> 16); t *= 0x8D541BD1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// GlyphTable: reflected CRC table for polynomial 0x01E34055.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x01ACA9C9u, 0x009FD339u, 0x01337AF0u, 0x013FA672u, 0x00930FBBu,
    0x01A0754Bu, 0x000CDC82u, 0x01B9CC4Fu, 0x00156586u, 0x01261F76u, 0x008AB6BFu,
    0x00866A3Du, 0x012AC3F4u, 0x0019B904u, 0x01B510CDu, 0x00B51835u, 0x0119B1FCu,
    0x002ACB0Cu, 0x018662C5u, 0x018ABE47u, 0x0026178Eu, 0x01156D7Eu, 0x00B9C4B7u,
    0x010CD47Au, 0x00A07DB3u, 0x01930743u, 0x003FAE8Au, 0x00337208u, 0x019FDBC1u,
    0x00ACA131u, 0x010008F8u, 0x016A306Au, 0x00C699A3u, 0x01F5E353u, 0x00594A9Au,
    0x00559618u, 0x01F93FD1u, 0x00CA4521u, 0x0166ECE8u, 0x00D3FC25u, 0x017F55ECu,
    0x004C2F1Cu, 0x01E086D5u, 0x01EC5A57u, 0x0040F39Eu, 0x0173896Eu, 0x00DF20A7u,
    0x01DF285Fu, 0x00738196u, 0x0140FB66u, 0x00EC52AFu, 0x00E08E2Du, 0x014C27E4u,
    0x007F5D14u, 0x01D3F4DDu, 0x0066E410u, 0x01CA4DD9u, 0x00F93729u, 0x01559EE0u,
    0x01594262u, 0x00F5EBABu, 0x01C6915Bu, 0x006A3892u, 0x0112E07Fu, 0x00BE49B6u,
    0x018D3346u, 0x00219A8Fu, 0x002D460Du, 0x0181EFC4u, 0x00B29534u, 0x011E3CFDu,
    0x00AB2C30u, 0x010785F9u, 0x0034FF09u, 0x019856C0u, 0x01948A42u, 0x0038238Bu,
    0x010B597Bu, 0x00A7F0B2u, 0x01A7F84Au, 0x000B5183u, 0x01382B73u, 0x009482BAu,
    0x00985E38u, 0x0134F7F1u, 0x00078D01u, 0x01AB24C8u, 0x001E3405u, 0x01B29DCCu,
    0x0081E73Cu, 0x012D4EF5u, 0x01219277u, 0x008D3BBEu, 0x01BE414Eu, 0x0012E887u,
    0x0078D015u, 0x01D479DCu, 0x00E7032Cu, 0x014BAAE5u, 0x01477667u, 0x00EBDFAEu,
    0x01D8A55Eu, 0x00740C97u, 0x01C11C5Au, 0x006DB593u, 0x015ECF63u, 0x00F266AAu,
    0x00FEBA28u, 0x015213E1u, 0x00616911u, 0x01CDC0D8u, 0x00CDC820u, 0x016161E9u,
    0x00521B19u, 0x01FEB2D0u, 0x01F26E52u, 0x005EC79Bu, 0x016DBD6Bu, 0x00C114A2u,
    0x0174046Fu, 0x00D8ADA6u, 0x01EBD756u, 0x00477E9Fu, 0x004BA21Du, 0x01E70BD4u,
    0x00D47124u, 0x0178D8EDu, 0x01E34055u, 0x004FE99Cu, 0x017C936Cu, 0x00D03AA5u,
    0x00DCE627u, 0x01704FEEu, 0x0043351Eu, 0x01EF9CD7u, 0x005A8C1Au, 0x01F625D3u,
    0x00C55F23u, 0x0169F6EAu, 0x01652A68u, 0x00C983A1u, 0x01FAF951u, 0x00565098u,
    0x01565860u, 0x00FAF1A9u, 0x01C98B59u, 0x00652290u, 0x0069FE12u, 0x01C557DBu,
    0x00F62D2Bu, 0x015A84E2u, 0x00EF942Fu, 0x01433DE6u, 0x00704716u, 0x01DCEEDFu,
    0x01D0325Du, 0x007C9B94u, 0x014FE164u, 0x00E348ADu, 0x0089703Fu, 0x0125D9F6u,
    0x0016A306u, 0x01BA0ACFu, 0x01B6D64Du, 0x001A7F84u, 0x01290574u, 0x0085ACBDu,
    0x0130BC70u, 0x009C15B9u, 0x01AF6F49u, 0x0003C680u, 0x000F1A02u, 0x01A3B3CBu,
    0x0090C93Bu, 0x013C60F2u, 0x003C680Au, 0x0190C1C3u, 0x00A3BB33u, 0x010F12FAu,
    0x0103CE78u, 0x00AF67B1u, 0x019C1D41u, 0x0030B488u, 0x0185A445u, 0x00290D8Cu,
    0x011A777Cu, 0x00B6DEB5u, 0x00BA0237u, 0x0116ABFEu, 0x0025D10Eu, 0x018978C7u,
    0x00F1A02Au, 0x015D09E3u, 0x006E7313u, 0x01C2DADAu, 0x01CE0658u, 0x0062AF91u,
    0x0151D561u, 0x00FD7CA8u, 0x01486C65u, 0x00E4C5ACu, 0x01D7BF5Cu, 0x007B1695u,
    0x0077CA17u, 0x01DB63DEu, 0x00E8192Eu, 0x0144B0E7u, 0x0044B81Fu, 0x01E811D6u,
    0x00DB6B26u, 0x0177C2EFu, 0x017B1E6Du, 0x00D7B7A4u, 0x01E4CD54u, 0x0048649Du,
    0x01FD7450u, 0x0051DD99u, 0x0162A769u, 0x00CE0EA0u, 0x00C2D222u, 0x016E7BEBu,
    0x005D011Bu, 0x01F1A8D2u, 0x019B9040u, 0x00373989u, 0x01044379u, 0x00A8EAB0u,
    0x00A43632u, 0x01089FFBu, 0x003BE50Bu, 0x01974CC2u, 0x00225C0Fu, 0x018EF5C6u,
    0x00BD8F36u, 0x011126FFu, 0x011DFA7Du, 0x00B153B4u, 0x01822944u, 0x002E808Du,
    0x012E8875u, 0x008221BCu, 0x01B15B4Cu, 0x001DF285u, 0x00112E07u, 0x01BD87CEu,
    0x008EFD3Eu, 0x012254F7u, 0x0097443Au, 0x013BEDF3u, 0x00089703u, 0x01A43ECAu,
    0x01A8E248u, 0x00044B81u, 0x01373171u, 0x009B98B8u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x2C4FD7BCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8EA4D987u; k = (k << 17) | (k >> 15); k *= 0x0C336313u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE786DC1Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8EA4D987u; t = (t << 17) | (t >> 15); t *= 0x0C336313u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketKind : uint16_t {
    Duplicate = 0,
    Predicted = 1,
    Streaming = 2,
    Ordered = 12,
    Acked = 16,
    Closed = 5,
    Unique = 13,
    Locked = 28,
    Draining = 8,
    Visible = 9,
    Muted = 20,
    Static = 11,
    Sequenced = 14,
    Ducked = 26,
    Evicted = 29,
    Late = 15,
    Interpolated = 32,
    Sensor = 17,
    Sleeping = 18,
    Awake = 38,
    Idle = 21,
    Corrected = 84,
    Authoritative = 22,
    Open = 23,
    None = 96,
    Pending = 25,
    Clean = 104,
    Dirty = 27,
    Active = 56,
    Faded = 30
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Predicted: return "Predicted";
        case BucketKind::Streaming: return "Streaming";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Acked: return "Acked";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Locked: return "Locked";
        case BucketKind::Draining: return "Draining";
        case BucketKind::Visible: return "Visible";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Static: return "Static";
        case BucketKind::Sequenced: return "Sequenced";
        case BucketKind::Ducked: return "Ducked";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Late: return "Late";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Awake: return "Awake";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Corrected: return "Corrected";
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Open: return "Open";
        case BucketKind::None: return "None";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Dirty: return "Dirty";
        case BucketKind::Active: return "Active";
        case BucketKind::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashHandleMixLite(const void* data, size_t n, uint32_t seed = 0x846E9893u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE999367u; k = (k << 14) | (k >> 18); k *= 0x0945969Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x25E9B51Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE999367u; t = (t << 14) | (t >> 18); t *= 0x0945969Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotStateLocal : uint16_t {
    Pending = 0,
    OneShot = 4,
    Active = 5,
    Sensor = 12,
    Unreliable = 8,
    Stalled = 10,
    Late = 6,
    Closed = 28,
    Ducked = 16,
    Idle = 36,
    Evicted = 11,
    Retired = 13,
    Corrected = 24,
    Ready = 14,
    Sleeping = 15,
    Predicted = 30,
    Faded = 64,
    Resident = 17,
    Trigger = 72,
    Awake = 76,
    Authoritative = 40,
    Acked = 21,
    Dirty = 22,
    Duplicate = 46,
    Shared = 25,
    Visible = 26,
    Static = 27,
    Locked = 29,
    Unique = 31,
    Draining = 116,
    Kinematic = 120,
    Sequenced = 32
};
inline const char* toString(SlotStateLocal v) {
    switch (v) {
        case SlotStateLocal::Pending: return "Pending";
        case SlotStateLocal::OneShot: return "OneShot";
        case SlotStateLocal::Active: return "Active";
        case SlotStateLocal::Sensor: return "Sensor";
        case SlotStateLocal::Unreliable: return "Unreliable";
        case SlotStateLocal::Stalled: return "Stalled";
        case SlotStateLocal::Late: return "Late";
        case SlotStateLocal::Closed: return "Closed";
        case SlotStateLocal::Ducked: return "Ducked";
        case SlotStateLocal::Idle: return "Idle";
        case SlotStateLocal::Evicted: return "Evicted";
        case SlotStateLocal::Retired: return "Retired";
        case SlotStateLocal::Corrected: return "Corrected";
        case SlotStateLocal::Ready: return "Ready";
        case SlotStateLocal::Sleeping: return "Sleeping";
        case SlotStateLocal::Predicted: return "Predicted";
        case SlotStateLocal::Faded: return "Faded";
        case SlotStateLocal::Resident: return "Resident";
        case SlotStateLocal::Trigger: return "Trigger";
        case SlotStateLocal::Awake: return "Awake";
        case SlotStateLocal::Authoritative: return "Authoritative";
        case SlotStateLocal::Acked: return "Acked";
        case SlotStateLocal::Dirty: return "Dirty";
        case SlotStateLocal::Duplicate: return "Duplicate";
        case SlotStateLocal::Shared: return "Shared";
        case SlotStateLocal::Visible: return "Visible";
        case SlotStateLocal::Static: return "Static";
        case SlotStateLocal::Locked: return "Locked";
        case SlotStateLocal::Unique: return "Unique";
        case SlotStateLocal::Draining: return "Draining";
        case SlotStateLocal::Kinematic: return "Kinematic";
        case SlotStateLocal::Sequenced: return "Sequenced";
    }
    return "?";
}

// LaneTable: reflected CRC table for polynomial 0xEB11E143.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x6421B6DAu, 0xC8436DB4u, 0xAC62DB6Eu, 0x46A519EFu, 0x2284AF35u,
    0x8EE6745Bu, 0xEAC7C281u, 0x8D4A33DEu, 0xE96B8504u, 0x45095E6Au, 0x2128E8B0u,
    0xCBEF2A31u, 0xAFCE9CEBu, 0x03AC4785u, 0x678DF15Fu, 0xCCB7A53Bu, 0xA89613E1u,
    0x04F4C88Fu, 0x60D57E55u, 0x8A12BCD4u, 0xEE330A0Eu, 0x4251D160u, 0x267067BAu,
    0x41FD96E5u, 0x25DC203Fu, 0x89BEFB51u, 0xED9F4D8Bu, 0x07588F0Au, 0x637939D0u,
    0xCF1BE2BEu, 0xAB3A5464u, 0x4F4C88F1u, 0x2B6D3E2Bu, 0x870FE545u, 0xE32E539Fu,
    0x09E9911Eu, 0x6DC827C4u, 0xC1AAFCAAu, 0xA58B4A70u, 0xC206BB2Fu, 0xA6270DF5u,
    0x0A45D69Bu, 0x6E646041u, 0x84A3A2C0u, 0xE082141Au, 0x4CE0CF74u, 0x28C179AEu,
    0x83FB2DCAu, 0xE7DA9B10u, 0x4BB8407Eu, 0x2F99F6A4u, 0xC55E3425u, 0xA17F82FFu,
    0x0D1D5991u, 0x693CEF4Bu, 0x0EB11E14u, 0x6A90A8CEu, 0xC6F273A0u, 0xA2D3C57Au,
    0x481407FBu, 0x2C35B121u, 0x80576A4Fu, 0xE476DC95u, 0x9E9911E2u, 0xFAB8A738u,
    0x56DA7C56u, 0x32FBCA8Cu, 0xD83C080Du, 0xBC1DBED7u, 0x107F65B9u, 0x745ED363u,
    0x13D3223Cu, 0x77F294E6u, 0xDB904F88u, 0xBFB1F952u, 0x55763BD3u, 0x31578D09u,
    0x9D355667u, 0xF914E0BDu, 0x522EB4D9u, 0x360F0203u, 0x9A6DD96Du, 0xFE4C6FB7u,
    0x148BAD36u, 0x70AA1BECu, 0xDCC8C082u, 0xB8E97658u, 0xDF648707u, 0xBB4531DDu,
    0x1727EAB3u, 0x73065C69u, 0x99C19EE8u, 0xFDE02832u, 0x5182F35Cu, 0x35A34586u,
    0xD1D59913u, 0xB5F42FC9u, 0x1996F4A7u, 0x7DB7427Du, 0x977080FCu, 0xF3513626u,
    0x5F33ED48u, 0x3B125B92u, 0x5C9FAACDu, 0x38BE1C17u, 0x94DCC779u, 0xF0FD71A3u,
    0x1A3AB322u, 0x7E1B05F8u, 0xD279DE96u, 0xB658684Cu, 0x1D623C28u, 0x79438AF2u,
    0xD521519Cu, 0xB100E746u, 0x5BC725C7u, 0x3FE6931Du, 0x93844873u, 0xF7A5FEA9u,
    0x90280FF6u, 0xF409B92Cu, 0x586B6242u, 0x3C4AD498u, 0xD68D1619u, 0xB2ACA0C3u,
    0x1ECE7BADu, 0x7AEFCD77u, 0xEB11E143u, 0x8F305799u, 0x23528CF7u, 0x47733A2Du,
    0xADB4F8ACu, 0xC9954E76u, 0x65F79518u, 0x01D623C2u, 0x665BD29Du, 0x027A6447u,
    0xAE18BF29u, 0xCA3909F3u, 0x20FECB72u, 0x44DF7DA8u, 0xE8BDA6C6u, 0x8C9C101Cu,
    0x27A64478u, 0x4387F2A2u, 0xEFE529CCu, 0x8BC49F16u, 0x61035D97u, 0x0522EB4Du,
    0xA9403023u, 0xCD6186F9u, 0xAAEC77A6u, 0xCECDC17Cu, 0x62AF1A12u, 0x068EACC8u,
    0xEC496E49u, 0x8868D893u, 0x240A03FDu, 0x402BB527u, 0xA45D69B2u, 0xC07CDF68u,
    0x6C1E0406u, 0x083FB2DCu, 0xE2F8705Du, 0x86D9C687u, 0x2ABB1DE9u, 0x4E9AAB33u,
    0x29175A6Cu, 0x4D36ECB6u, 0xE15437D8u, 0x85758102u, 0x6FB24383u, 0x0B93F559u,
    0xA7F12E37u, 0xC3D098EDu, 0x68EACC89u, 0x0CCB7A53u, 0xA0A9A13Du, 0xC48817E7u,
    0x2E4FD566u, 0x4A6E63BCu, 0xE60CB8D2u, 0x822D0E08u, 0xE5A0FF57u, 0x8181498Du,
    0x2DE392E3u, 0x49C22439u, 0xA305E6B8u, 0xC7245062u, 0x6B468B0Cu, 0x0F673DD6u,
    0x7588F0A1u, 0x11A9467Bu, 0xBDCB9D15u, 0xD9EA2BCFu, 0x332DE94Eu, 0x570C5F94u,
    0xFB6E84FAu, 0x9F4F3220u, 0xF8C2C37Fu, 0x9CE375A5u, 0x3081AECBu, 0x54A01811u,
    0xBE67DA90u, 0xDA466C4Au, 0x7624B724u, 0x120501FEu, 0xB93F559Au, 0xDD1EE340u,
    0x717C382Eu, 0x155D8EF4u, 0xFF9A4C75u, 0x9BBBFAAFu, 0x37D921C1u, 0x53F8971Bu,
    0x34756644u, 0x5054D09Eu, 0xFC360BF0u, 0x9817BD2Au, 0x72D07FABu, 0x16F1C971u,
    0xBA93121Fu, 0xDEB2A4C5u, 0x3AC47850u, 0x5EE5CE8Au, 0xF28715E4u, 0x96A6A33Eu,
    0x7C6161BFu, 0x1840D765u, 0xB4220C0Bu, 0xD003BAD1u, 0xB78E4B8Eu, 0xD3AFFD54u,
    0x7FCD263Au, 0x1BEC90E0u, 0xF12B5261u, 0x950AE4BBu, 0x39683FD5u, 0x5D49890Fu,
    0xF673DD6Bu, 0x92526BB1u, 0x3E30B0DFu, 0x5A110605u, 0xB0D6C484u, 0xD4F7725Eu,
    0x7895A930u, 0x1CB41FEAu, 0x7B39EEB5u, 0x1F18586Fu, 0xB37A8301u, 0xD75B35DBu,
    0x3D9CF75Au, 0x59BD4180u, 0xF5DF9AEEu, 0x91FE2C34u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputSinkStable: ring of formatted log records; oldest overwritten when full.
class InputSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketVecShared: 3-component vector helpers.
struct PacketVecShared { float x, y, z; };
inline PacketVecShared operator+(PacketVecShared a, PacketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecShared operator-(PacketVecShared a, PacketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecShared operator*(PacketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecShared a, PacketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecShared cross(PacketVecShared a, PacketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecShared a) { return std::sqrt(dot(a, a)); }
inline PacketVecShared normalize(PacketVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecShared{0, 0, 0}; }
inline PacketVecShared lerp(PacketVecShared a, PacketVecShared b, float t) { return a + (b - a) * t; }

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

enum class EpochKindStable : uint16_t {
    Idle = 0,
    Shared = 1,
    Looping = 2,
    Dynamic = 6,
    Corrected = 16,
    Predicted = 20,
    Kinematic = 24,
    Occluded = 7,
    Locked = 32,
    None = 9,
    Staged = 21,
    Unique = 11,
    Late = 48,
    Sleeping = 52,
    Active = 14,
    Reliable = 30,
    Duplicate = 17,
    Unreliable = 18,
    Evicted = 19,
    Acked = 76,
    Resident = 22,
    Muted = 23,
    Draining = 25,
    Clean = 92,
    Visible = 26,
    Sequenced = 50,
    Ordered = 104,
    Retired = 27,
    OneShot = 28,
    Closed = 29,
    Ducked = 60,
    Authoritative = 31,
    Culled = 33
};
inline const char* toString(EpochKindStable v) {
    switch (v) {
        case EpochKindStable::Idle: return "Idle";
        case EpochKindStable::Shared: return "Shared";
        case EpochKindStable::Looping: return "Looping";
        case EpochKindStable::Dynamic: return "Dynamic";
        case EpochKindStable::Corrected: return "Corrected";
        case EpochKindStable::Predicted: return "Predicted";
        case EpochKindStable::Kinematic: return "Kinematic";
        case EpochKindStable::Occluded: return "Occluded";
        case EpochKindStable::Locked: return "Locked";
        case EpochKindStable::None: return "None";
        case EpochKindStable::Staged: return "Staged";
        case EpochKindStable::Unique: return "Unique";
        case EpochKindStable::Late: return "Late";
        case EpochKindStable::Sleeping: return "Sleeping";
        case EpochKindStable::Active: return "Active";
        case EpochKindStable::Reliable: return "Reliable";
        case EpochKindStable::Duplicate: return "Duplicate";
        case EpochKindStable::Unreliable: return "Unreliable";
        case EpochKindStable::Evicted: return "Evicted";
        case EpochKindStable::Acked: return "Acked";
        case EpochKindStable::Resident: return "Resident";
        case EpochKindStable::Muted: return "Muted";
        case EpochKindStable::Draining: return "Draining";
        case EpochKindStable::Clean: return "Clean";
        case EpochKindStable::Visible: return "Visible";
        case EpochKindStable::Sequenced: return "Sequenced";
        case EpochKindStable::Ordered: return "Ordered";
        case EpochKindStable::Retired: return "Retired";
        case EpochKindStable::OneShot: return "OneShot";
        case EpochKindStable::Closed: return "Closed";
        case EpochKindStable::Ducked: return "Ducked";
        case EpochKindStable::Authoritative: return "Authoritative";
        case EpochKindStable::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashReplicaMixEx(const void* data, size_t n, uint32_t seed = 0xE001251Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7CFD7079u; k = (k << 16) | (k >> 16); k *= 0x00CD443Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4893E1D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7CFD7079u; t = (t << 16) | (t >> 16); t *= 0x00CD443Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
