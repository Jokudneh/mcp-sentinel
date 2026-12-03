// src/platform/win32/entry_buffer_04bb.h
// ath engine 41.30-beta -- platform/win32
#pragma once
#include <string>
#include <algorithm>
#include <vector>
#include <functional>
#include <array>
#include <cmath>
#include <atomic>
#include <cstddef>
#include <thread>
#include <cstdint>
#include "ath/core/fence_grid_0406.h"

namespace ath::platform {

static constexpr const char* kBuild_04bb = "41.30-beta";

enum class SlotState : uint16_t {
    Stalled = 0,
    Faded = 1,
    Streaming = 2,
    Acked = 3,
    Ducked = 4,
    OneShot = 20,
    Retired = 24,
    Shared = 7,
    Predicted = 8,
    Late = 9,
    Static = 10,
    Sleeping = 44,
    Ordered = 12,
    Pending = 26,
    Open = 28,
    Clean = 15,
    Draining = 16,
    Unique = 68,
    Occluded = 36,
    Trigger = 38
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Stalled: return "Stalled";
        case SlotState::Faded: return "Faded";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Acked: return "Acked";
        case SlotState::Ducked: return "Ducked";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Retired: return "Retired";
        case SlotState::Shared: return "Shared";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Late: return "Late";
        case SlotState::Static: return "Static";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Pending: return "Pending";
        case SlotState::Open: return "Open";
        case SlotState::Clean: return "Clean";
        case SlotState::Draining: return "Draining";
        case SlotState::Unique: return "Unique";
        case SlotState::Occluded: return "Occluded";
        case SlotState::Trigger: return "Trigger";
    }
    return "?";
}

// ChannelTable: reflected CRC table for polynomial 0x1AE7C8DB.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x1DAE16D2u, 0x0E93BC13u, 0x133DAAC1u, 0x1D277826u, 0x00896EF4u,
    0x13B4C435u, 0x0E1AD2E7u, 0x0F8161FBu, 0x122F7729u, 0x0112DDE8u, 0x1CBCCB3Au,
    0x12A619DDu, 0x0F080F0Fu, 0x1C35A5CEu, 0x019BB31Cu, 0x1F02C3F6u, 0x02ACD524u,
    0x11917FE5u, 0x0C3F6937u, 0x0225BBD0u, 0x1F8BAD02u, 0x0CB607C3u, 0x11181111u,
    0x1083A20Du, 0x0D2DB4DFu, 0x1E101E1Eu, 0x03BE08CCu, 0x0DA4DA2Bu, 0x100ACCF9u,
    0x03376638u, 0x1E9970EAu, 0x0BCA165Bu, 0x16640089u, 0x0559AA48u, 0x18F7BC9Au,
    0x16ED6E7Du, 0x0B4378AFu, 0x187ED26Eu, 0x05D0C4BCu, 0x044B77A0u, 0x19E56172u,
    0x0AD8CBB3u, 0x1776DD61u, 0x196C0F86u, 0x04C21954u, 0x17FFB395u, 0x0A51A547u,
    0x14C8D5ADu, 0x0966C37Fu, 0x1A5B69BEu, 0x07F57F6Cu, 0x09EFAD8Bu, 0x1441BB59u,
    0x077C1198u, 0x1AD2074Au, 0x1B49B456u, 0x06E7A284u, 0x15DA0845u, 0x08741E97u,
    0x066ECC70u, 0x1BC0DAA2u, 0x08FD7063u, 0x155366B1u, 0x17942CB6u, 0x0A3A3A64u,
    0x190790A5u, 0x04A98677u, 0x0AB35490u, 0x171D4242u, 0x0420E883u, 0x198EFE51u,
    0x18154D4Du, 0x05BB5B9Fu, 0x1686F15Eu, 0x0B28E78Cu, 0x0532356Bu, 0x189C23B9u,
    0x0BA18978u, 0x160F9FAAu, 0x0896EF40u, 0x1538F992u, 0x06055353u, 0x1BAB4581u,
    0x15B19766u, 0x081F81B4u, 0x1B222B75u, 0x068C3DA7u, 0x07178EBBu, 0x1AB99869u,
    0x098432A8u, 0x142A247Au, 0x1A30F69Du, 0x079EE04Fu, 0x14A34A8Eu, 0x090D5C5Cu,
    0x1C5E3AEDu, 0x01F02C3Fu, 0x12CD86FEu, 0x0F63902Cu, 0x017942CBu, 0x1CD75419u,
    0x0FEAFED8u, 0x1244E80Au, 0x13DF5B16u, 0x0E714DC4u, 0x1D4CE705u, 0x00E2F1D7u,
    0x0EF82330u, 0x135635E2u, 0x006B9F23u, 0x1DC589F1u, 0x035CF91Bu, 0x1EF2EFC9u,
    0x0DCF4508u, 0x106153DAu, 0x1E7B813Du, 0x03D597EFu, 0x10E83D2Eu, 0x0D462BFCu,
    0x0CDD98E0u, 0x11738E32u, 0x024E24F3u, 0x1FE03221u, 0x11FAE0C6u, 0x0C54F614u,
    0x1F695CD5u, 0x02C74A07u, 0x1AE7C8DBu, 0x0749DE09u, 0x147474C8u, 0x09DA621Au,
    0x07C0B0FDu, 0x1A6EA62Fu, 0x09530CEEu, 0x14FD1A3Cu, 0x1566A920u, 0x08C8BFF2u,
    0x1BF51533u, 0x065B03E1u, 0x0841D106u, 0x15EFC7D4u, 0x06D26D15u, 0x1B7C7BC7u,
    0x05E50B2Du, 0x184B1DFFu, 0x0B76B73Eu, 0x16D8A1ECu, 0x18C2730Bu, 0x056C65D9u,
    0x1651CF18u, 0x0BFFD9CAu, 0x0A646AD6u, 0x17CA7C04u, 0x04F7D6C5u, 0x1959C017u,
    0x174312F0u, 0x0AED0422u, 0x19D0AEE3u, 0x047EB831u, 0x112DDE80u, 0x0C83C852u,
    0x1FBE6293u, 0x02107441u, 0x0C0AA6A6u, 0x11A4B074u, 0x02991AB5u, 0x1F370C67u,
    0x1EACBF7Bu, 0x0302A9A9u, 0x103F0368u, 0x0D9115BAu, 0x038BC75Du, 0x1E25D18Fu,
    0x0D187B4Eu, 0x10B66D9Cu, 0x0E2F1D76u, 0x13810BA4u, 0x00BCA165u, 0x1D12B7B7u,
    0x13086550u, 0x0EA67382u, 0x1D9BD943u, 0x0035CF91u, 0x01AE7C8Du, 0x1C006A5Fu,
    0x0F3DC09Eu, 0x1293D64Cu, 0x1C8904ABu, 0x01271279u, 0x121AB8B8u, 0x0FB4AE6Au,
    0x0D73E46Du, 0x10DDF2BFu, 0x03E0587Eu, 0x1E4E4EACu, 0x10549C4Bu, 0x0DFA8A99u,
    0x1EC72058u, 0x0369368Au, 0x02F28596u, 0x1F5C9344u, 0x0C613985u, 0x11CF2F57u,
    0x1FD5FDB0u, 0x027BEB62u, 0x114641A3u, 0x0CE85771u, 0x1271279Bu, 0x0FDF3149u,
    0x1CE29B88u, 0x014C8D5Au, 0x0F565FBDu, 0x12F8496Fu, 0x01C5E3AEu, 0x1C6BF57Cu,
    0x1DF04660u, 0x005E50B2u, 0x1363FA73u, 0x0ECDECA1u, 0x00D73E46u, 0x1D792894u,
    0x0E448255u, 0x13EA9487u, 0x06B9F236u, 0x1B17E4E4u, 0x082A4E25u, 0x158458F7u,
    0x1B9E8A10u, 0x06309CC2u, 0x150D3603u, 0x08A320D1u, 0x093893CDu, 0x1496851Fu,
    0x07AB2FDEu, 0x1A05390Cu, 0x141FEBEBu, 0x09B1FD39u, 0x1A8C57F8u, 0x0722412Au,
    0x19BB31C0u, 0x04152712u, 0x17288DD3u, 0x0A869B01u, 0x049C49E6u, 0x19325F34u,
    0x0A0FF5F5u, 0x17A1E327u, 0x163A503Bu, 0x0B9446E9u, 0x18A9EC28u, 0x0507FAFAu,
    0x0B1D281Du, 0x16B33ECFu, 0x058E940Eu, 0x182082DCu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkLite: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLite {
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

// SpanVecLinear: 3-component vector helpers.
struct SpanVecLinear { float x, y, z; };
inline SpanVecLinear operator+(SpanVecLinear a, SpanVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecLinear operator-(SpanVecLinear a, SpanVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecLinear operator*(SpanVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecLinear a, SpanVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecLinear cross(SpanVecLinear a, SpanVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecLinear a) { return std::sqrt(dot(a, a)); }
inline SpanVecLinear normalize(SpanVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecLinear{0, 0, 0}; }
inline SpanVecLinear lerp(SpanVecLinear a, SpanVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x0711A1EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x24ED2F1Du; k = (k << 12) | (k >> 20); k *= 0x09CDDA57u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7EC30D78u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x24ED2F1Du; t = (t << 12) | (t >> 20); t *= 0x09CDDA57u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

// PacketMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class PacketMappingShared {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~PacketMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

// AnchorMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~AnchorMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaTableShared: reflected CRC table for polynomial 0xBBCDD1CB.
static const uint32_t kReplicaTableShared[256] = {
    0x00000000u, 0x082471F8u, 0x1048E3F0u, 0x186C9208u, 0x2091C7E0u, 0x28B5B618u,
    0x30D92410u, 0x38FD55E8u, 0x41238FC0u, 0x4907FE38u, 0x516B6C30u, 0x594F1DC8u,
    0x61B24820u, 0x699639D8u, 0x71FAABD0u, 0x79DEDA28u, 0x82471F80u, 0x8A636E78u,
    0x920FFC70u, 0x9A2B8D88u, 0xA2D6D860u, 0xAAF2A998u, 0xB29E3B90u, 0xBABA4A68u,
    0xC3649040u, 0xCB40E1B8u, 0xD32C73B0u, 0xDB080248u, 0xE3F557A0u, 0xEBD12658u,
    0xF3BDB450u, 0xFB99C5A8u, 0x73159C97u, 0x7B31ED6Fu, 0x635D7F67u, 0x6B790E9Fu,
    0x53845B77u, 0x5BA02A8Fu, 0x43CCB887u, 0x4BE8C97Fu, 0x32361357u, 0x3A1262AFu,
    0x227EF0A7u, 0x2A5A815Fu, 0x12A7D4B7u, 0x1A83A54Fu, 0x02EF3747u, 0x0ACB46BFu,
    0xF1528317u, 0xF976F2EFu, 0xE11A60E7u, 0xE93E111Fu, 0xD1C344F7u, 0xD9E7350Fu,
    0xC18BA707u, 0xC9AFD6FFu, 0xB0710CD7u, 0xB8557D2Fu, 0xA039EF27u, 0xA81D9EDFu,
    0x90E0CB37u, 0x98C4BACFu, 0x80A828C7u, 0x888C593Fu, 0xE62B392Eu, 0xEE0F48D6u,
    0xF663DADEu, 0xFE47AB26u, 0xC6BAFECEu, 0xCE9E8F36u, 0xD6F21D3Eu, 0xDED66CC6u,
    0xA708B6EEu, 0xAF2CC716u, 0xB740551Eu, 0xBF6424E6u, 0x8799710Eu, 0x8FBD00F6u,
    0x97D192FEu, 0x9FF5E306u, 0x646C26AEu, 0x6C485756u, 0x7424C55Eu, 0x7C00B4A6u,
    0x44FDE14Eu, 0x4CD990B6u, 0x54B502BEu, 0x5C917346u, 0x254FA96Eu, 0x2D6BD896u,
    0x35074A9Eu, 0x3D233B66u, 0x05DE6E8Eu, 0x0DFA1F76u, 0x15968D7Eu, 0x1DB2FC86u,
    0x953EA5B9u, 0x9D1AD441u, 0x85764649u, 0x8D5237B1u, 0xB5AF6259u, 0xBD8B13A1u,
    0xA5E781A9u, 0xADC3F051u, 0xD41D2A79u, 0xDC395B81u, 0xC455C989u, 0xCC71B871u,
    0xF48CED99u, 0xFCA89C61u, 0xE4C40E69u, 0xECE07F91u, 0x1779BA39u, 0x1F5DCBC1u,
    0x073159C9u, 0x0F152831u, 0x37E87DD9u, 0x3FCC0C21u, 0x27A09E29u, 0x2F84EFD1u,
    0x565A35F9u, 0x5E7E4401u, 0x4612D609u, 0x4E36A7F1u, 0x76CBF219u, 0x7EEF83E1u,
    0x668311E9u, 0x6EA76011u, 0xBBCDD1CBu, 0xB3E9A033u, 0xAB85323Bu, 0xA3A143C3u,
    0x9B5C162Bu, 0x937867D3u, 0x8B14F5DBu, 0x83308423u, 0xFAEE5E0Bu, 0xF2CA2FF3u,
    0xEAA6BDFBu, 0xE282CC03u, 0xDA7F99EBu, 0xD25BE813u, 0xCA377A1Bu, 0xC2130BE3u,
    0x398ACE4Bu, 0x31AEBFB3u, 0x29C22DBBu, 0x21E65C43u, 0x191B09ABu, 0x113F7853u,
    0x0953EA5Bu, 0x01779BA3u, 0x78A9418Bu, 0x708D3073u, 0x68E1A27Bu, 0x60C5D383u,
    0x5838866Bu, 0x501CF793u, 0x4870659Bu, 0x40541463u, 0xC8D84D5Cu, 0xC0FC3CA4u,
    0xD890AEACu, 0xD0B4DF54u, 0xE8498ABCu, 0xE06DFB44u, 0xF801694Cu, 0xF02518B4u,
    0x89FBC29Cu, 0x81DFB364u, 0x99B3216Cu, 0x91975094u, 0xA96A057Cu, 0xA14E7484u,
    0xB922E68Cu, 0xB1069774u, 0x4A9F52DCu, 0x42BB2324u, 0x5AD7B12Cu, 0x52F3C0D4u,
    0x6A0E953Cu, 0x622AE4C4u, 0x7A4676CCu, 0x72620734u, 0x0BBCDD1Cu, 0x0398ACE4u,
    0x1BF43EECu, 0x13D04F14u, 0x2B2D1AFCu, 0x23096B04u, 0x3B65F90Cu, 0x334188F4u,
    0x5DE6E8E5u, 0x55C2991Du, 0x4DAE0B15u, 0x458A7AEDu, 0x7D772F05u, 0x75535EFDu,
    0x6D3FCCF5u, 0x651BBD0Du, 0x1CC56725u, 0x14E116DDu, 0x0C8D84D5u, 0x04A9F52Du,
    0x3C54A0C5u, 0x3470D13Du, 0x2C1C4335u, 0x243832CDu, 0xDFA1F765u, 0xD785869Du,
    0xCFE91495u, 0xC7CD656Du, 0xFF303085u, 0xF714417Du, 0xEF78D375u, 0xE75CA28Du,
    0x9E8278A5u, 0x96A6095Du, 0x8ECA9B55u, 0x86EEEAADu, 0xBE13BF45u, 0xB637CEBDu,
    0xAE5B5CB5u, 0xA67F2D4Du, 0x2EF37472u, 0x26D7058Au, 0x3EBB9782u, 0x369FE67Au,
    0x0E62B392u, 0x0646C26Au, 0x1E2A5062u, 0x160E219Au, 0x6FD0FBB2u, 0x67F48A4Au,
    0x7F981842u, 0x77BC69BAu, 0x4F413C52u, 0x47654DAAu, 0x5F09DFA2u, 0x572DAE5Au,
    0xACB46BF2u, 0xA4901A0Au, 0xBCFC8802u, 0xB4D8F9FAu, 0x8C25AC12u, 0x8401DDEAu,
    0x9C6D4FE2u, 0x94493E1Au, 0xED97E432u, 0xE5B395CAu, 0xFDDF07C2u, 0xF5FB763Au,
    0xCD0623D2u, 0xC522522Au, 0xDD4EC022u, 0xD56AB1DAu,
};
inline uint32_t crcReplicaTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x2494BD1Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2D01C8B1u; k = (k << 15) | (k >> 17); k *= 0xFF8AB303u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC37795DCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2D01C8B1u; t = (t << 15) | (t >> 17); t *= 0xFF8AB303u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenSinkStable: ring of formatted log records; oldest overwritten when full.
class TokenSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::platform
