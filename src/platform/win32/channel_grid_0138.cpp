// src/platform/win32/channel_grid_0138.cpp
// ath engine 41.30-beta -- platform/win32
#include <mutex>
#include <algorithm>
#include <memory>
#include <cstring>
#include <atomic>
#include <string>
#include <new>
#include <functional>
#include <utility>
#include "ath/net/node_table_0132.h"

namespace ath::platform {

static constexpr const char* kBuild_0138 = "41.30-beta";

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x883EBA0Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7198502Du; k = (k << 12) | (k >> 20); k *= 0x0768583Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0FFCD09Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7198502Du; t = (t << 12) | (t >> 20); t *= 0x0768583Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class SocketMappingOrdered {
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
    uint32_t pageSize() const { return 16384; }
    ~SocketMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class RegionModeOrdered : uint16_t {
    Resident = 0,
    Kinematic = 2,
    Sequenced = 4,
    Authoritative = 3,
    Trigger = 8,
    Stalled = 20,
    Faded = 6,
    Streaming = 28,
    Unique = 9,
    Dirty = 36,
    Late = 21,
    Looping = 11,
    Idle = 48,
    Staged = 13,
    Acked = 14,
    Shared = 15,
    Interpolated = 32,
    Pending = 68,
    Dynamic = 18,
    Clean = 19,
    Reliable = 22,
    Muted = 84,
    Open = 23,
    Unreliable = 24,
    Closed = 25,
    OneShot = 50,
    Lost = 104,
    Ducked = 54,
    Predicted = 112,
    Occluded = 29,
    Sensor = 120,
    Duplicate = 31,
    Ready = 33,
    None = 34,
    Static = 69,
    Active = 35,
    Visible = 72,
    Draining = 37,
    Queued = 38
};
inline const char* toString(RegionModeOrdered v) {
    switch (v) {
        case RegionModeOrdered::Resident: return "Resident";
        case RegionModeOrdered::Kinematic: return "Kinematic";
        case RegionModeOrdered::Sequenced: return "Sequenced";
        case RegionModeOrdered::Authoritative: return "Authoritative";
        case RegionModeOrdered::Trigger: return "Trigger";
        case RegionModeOrdered::Stalled: return "Stalled";
        case RegionModeOrdered::Faded: return "Faded";
        case RegionModeOrdered::Streaming: return "Streaming";
        case RegionModeOrdered::Unique: return "Unique";
        case RegionModeOrdered::Dirty: return "Dirty";
        case RegionModeOrdered::Late: return "Late";
        case RegionModeOrdered::Looping: return "Looping";
        case RegionModeOrdered::Idle: return "Idle";
        case RegionModeOrdered::Staged: return "Staged";
        case RegionModeOrdered::Acked: return "Acked";
        case RegionModeOrdered::Shared: return "Shared";
        case RegionModeOrdered::Interpolated: return "Interpolated";
        case RegionModeOrdered::Pending: return "Pending";
        case RegionModeOrdered::Dynamic: return "Dynamic";
        case RegionModeOrdered::Clean: return "Clean";
        case RegionModeOrdered::Reliable: return "Reliable";
        case RegionModeOrdered::Muted: return "Muted";
        case RegionModeOrdered::Open: return "Open";
        case RegionModeOrdered::Unreliable: return "Unreliable";
        case RegionModeOrdered::Closed: return "Closed";
        case RegionModeOrdered::OneShot: return "OneShot";
        case RegionModeOrdered::Lost: return "Lost";
        case RegionModeOrdered::Ducked: return "Ducked";
        case RegionModeOrdered::Predicted: return "Predicted";
        case RegionModeOrdered::Occluded: return "Occluded";
        case RegionModeOrdered::Sensor: return "Sensor";
        case RegionModeOrdered::Duplicate: return "Duplicate";
        case RegionModeOrdered::Ready: return "Ready";
        case RegionModeOrdered::None: return "None";
        case RegionModeOrdered::Static: return "Static";
        case RegionModeOrdered::Active: return "Active";
        case RegionModeOrdered::Visible: return "Visible";
        case RegionModeOrdered::Draining: return "Draining";
        case RegionModeOrdered::Queued: return "Queued";
    }
    return "?";
}

inline uint32_t hashSlotMixEx(const void* data, size_t n, uint32_t seed = 0x938425F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6939A437u; k = (k << 13) | (k >> 19); k *= 0x0BE91501u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE34A4078u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6939A437u; t = (t << 13) | (t >> 19); t *= 0x0BE91501u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVecDense: 3-component vector helpers.
struct ChannelVecDense { float x, y, z; };
inline ChannelVecDense operator+(ChannelVecDense a, ChannelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecDense operator-(ChannelVecDense a, ChannelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecDense operator*(ChannelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecDense a, ChannelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecDense cross(ChannelVecDense a, ChannelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecDense a) { return std::sqrt(dot(a, a)); }
inline ChannelVecDense normalize(ChannelVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecDense{0, 0, 0}; }
inline ChannelVecDense lerp(ChannelVecDense a, ChannelVecDense b, float t) { return a + (b - a) * t; }

// SocketMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class SocketMappingStable {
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
    ~SocketMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ChannelMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingOrdered {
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
    uint32_t pageSize() const { return 16384; }
    ~ChannelMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TicketSinkMt: ring of formatted log records; oldest overwritten when full.
class TicketSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBoneMixDense(const void* data, size_t n, uint32_t seed = 0xF2B1E2F5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x67CEDAAFu; k = (k << 14) | (k >> 18); k *= 0x0324FC87u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE88E44D9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x67CEDAAFu; t = (t << 14) | (t >> 18); t *= 0x0324FC87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class FrameMappingOrdered {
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
    uint32_t pageSize() const { return 16384; }
    ~FrameMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ShardSinkDense: ring of formatted log records; oldest overwritten when full.
class ShardSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashReplicaMixStable(const void* data, size_t n, uint32_t seed = 0x6A0A466Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93974777u; k = (k << 17) | (k >> 15); k *= 0x74948375u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1D0305E9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93974777u; t = (t << 17) | (t >> 15); t *= 0x74948375u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xBAA1BB73u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0B31CF97u; k = (k << 13) | (k >> 19); k *= 0x161E4329u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8712ECEEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0B31CF97u; t = (t << 13) | (t >> 19); t *= 0x161E4329u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMixShared(const void* data, size_t n, uint32_t seed = 0x87628863u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x23F2F43Fu; k = (k << 11) | (k >> 21); k *= 0x390FBC45u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x70F64854u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x23F2F43Fu; t = (t << 11) | (t >> 21); t *= 0x390FBC45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSinkMt: ring of formatted log records; oldest overwritten when full.
class InputSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashContactMixLocal(const void* data, size_t n, uint32_t seed = 0x5AD76CFDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FC4F7A5u; k = (k << 13) | (k >> 19); k *= 0xFCF5DFAFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7787ACBEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FC4F7A5u; t = (t << 13) | (t >> 19); t *= 0xFCF5DFAFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x0E86D606u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE1D5E08Fu; k = (k << 14) | (k >> 18); k *= 0x6316AFE9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6F970B31u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE1D5E08Fu; t = (t << 14) | (t >> 18); t *= 0x6316AFE9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelTable: reflected CRC table for polynomial 0x36CD3D59.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x34A129E9u, 0x04D82961u, 0x30790088u, 0x09B052C2u, 0x3D117B2Bu,
    0x0D687BA3u, 0x39C9524Au, 0x1360A584u, 0x27C18C6Du, 0x17B88CE5u, 0x2319A50Cu,
    0x1AD0F746u, 0x2E71DEAFu, 0x1E08DE27u, 0x2AA9F7CEu, 0x26C14B08u, 0x126062E1u,
    0x22196269u, 0x16B84B80u, 0x2F7119CAu, 0x1BD03023u, 0x2BA930ABu, 0x1F081942u,
    0x35A1EE8Cu, 0x0100C765u, 0x3179C7EDu, 0x05D8EE04u, 0x3C11BC4Eu, 0x08B095A7u,
    0x38C9952Fu, 0x0C68BCC6u, 0x2018ECA3u, 0x14B9C54Au, 0x24C0C5C2u, 0x1061EC2Bu,
    0x29A8BE61u, 0x1D099788u, 0x2D709700u, 0x19D1BEE9u, 0x33784927u, 0x07D960CEu,
    0x37A06046u, 0x030149AFu, 0x3AC81BE5u, 0x0E69320Cu, 0x3E103284u, 0x0AB11B6Du,
    0x06D9A7ABu, 0x32788E42u, 0x02018ECAu, 0x36A0A723u, 0x0F69F569u, 0x3BC8DC80u,
    0x0BB1DC08u, 0x3F10F5E1u, 0x15B9022Fu, 0x21182BC6u, 0x11612B4Eu, 0x25C002A7u,
    0x1C0950EDu, 0x28A87904u, 0x18D1798Cu, 0x2C705065u, 0x2DABA3F5u, 0x190A8A1Cu,
    0x29738A94u, 0x1DD2A37Du, 0x241BF137u, 0x10BAD8DEu, 0x20C3D856u, 0x1462F1BFu,
    0x3ECB0671u, 0x0A6A2F98u, 0x3A132F10u, 0x0EB206F9u, 0x377B54B3u, 0x03DA7D5Au,
    0x33A37DD2u, 0x0702543Bu, 0x0B6AE8FDu, 0x3FCBC114u, 0x0FB2C19Cu, 0x3B13E875u,
    0x02DABA3Fu, 0x367B93D6u, 0x0602935Eu, 0x32A3BAB7u, 0x180A4D79u, 0x2CAB6490u,
    0x1CD26418u, 0x28734DF1u, 0x11BA1FBBu, 0x251B3652u, 0x156236DAu, 0x21C31F33u,
    0x0DB34F56u, 0x391266BFu, 0x096B6637u, 0x3DCA4FDEu, 0x04031D94u, 0x30A2347Du,
    0x00DB34F5u, 0x347A1D1Cu, 0x1ED3EAD2u, 0x2A72C33Bu, 0x1A0BC3B3u, 0x2EAAEA5Au,
    0x1763B810u, 0x23C291F9u, 0x13BB9171u, 0x271AB898u, 0x2B72045Eu, 0x1FD32DB7u,
    0x2FAA2D3Fu, 0x1B0B04D6u, 0x22C2569Cu, 0x16637F75u, 0x261A7FFDu, 0x12BB5614u,
    0x3812A1DAu, 0x0CB38833u, 0x3CCA88BBu, 0x086BA152u, 0x31A2F318u, 0x0503DAF1u,
    0x357ADA79u, 0x01DBF390u, 0x36CD3D59u, 0x026C14B0u, 0x32151438u, 0x06B43DD1u,
    0x3F7D6F9Bu, 0x0BDC4672u, 0x3BA546FAu, 0x0F046F13u, 0x25AD98DDu, 0x110CB134u,
    0x2175B1BCu, 0x15D49855u, 0x2C1DCA1Fu, 0x18BCE3F6u, 0x28C5E37Eu, 0x1C64CA97u,
    0x100C7651u, 0x24AD5FB8u, 0x14D45F30u, 0x207576D9u, 0x19BC2493u, 0x2D1D0D7Au,
    0x1D640DF2u, 0x29C5241Bu, 0x036CD3D5u, 0x37CDFA3Cu, 0x07B4FAB4u, 0x3315D35Du,
    0x0ADC8117u, 0x3E7DA8FEu, 0x0E04A876u, 0x3AA5819Fu, 0x16D5D1FAu, 0x2274F813u,
    0x120DF89Bu, 0x26ACD172u, 0x1F658338u, 0x2BC4AAD1u, 0x1BBDAA59u, 0x2F1C83B0u,
    0x05B5747Eu, 0x31145D97u, 0x016D5D1Fu, 0x35CC74F6u, 0x0C0526BCu, 0x38A40F55u,
    0x08DD0FDDu, 0x3C7C2634u, 0x30149AF2u, 0x04B5B31Bu, 0x34CCB393u, 0x006D9A7Au,
    0x39A4C830u, 0x0D05E1D9u, 0x3D7CE151u, 0x09DDC8B8u, 0x23743F76u, 0x17D5169Fu,
    0x27AC1617u, 0x130D3FFEu, 0x2AC46DB4u, 0x1E65445Du, 0x2E1C44D5u, 0x1ABD6D3Cu,
    0x1B669EACu, 0x2FC7B745u, 0x1FBEB7CDu, 0x2B1F9E24u, 0x12D6CC6Eu, 0x2677E587u,
    0x160EE50Fu, 0x22AFCCE6u, 0x08063B28u, 0x3CA712C1u, 0x0CDE1249u, 0x387F3BA0u,
    0x01B669EAu, 0x35174003u, 0x056E408Bu, 0x31CF6962u, 0x3DA7D5A4u, 0x0906FC4Du,
    0x397FFCC5u, 0x0DDED52Cu, 0x34178766u, 0x00B6AE8Fu, 0x30CFAE07u, 0x046E87EEu,
    0x2EC77020u, 0x1A6659C9u, 0x2A1F5941u, 0x1EBE70A8u, 0x277722E2u, 0x13D60B0Bu,
    0x23AF0B83u, 0x170E226Au, 0x3B7E720Fu, 0x0FDF5BE6u, 0x3FA65B6Eu, 0x0B077287u,
    0x32CE20CDu, 0x066F0924u, 0x361609ACu, 0x02B72045u, 0x281ED78Bu, 0x1CBFFE62u,
    0x2CC6FEEAu, 0x1867D703u, 0x21AE8549u, 0x150FACA0u, 0x2576AC28u, 0x11D785C1u,
    0x1DBF3907u, 0x291E10EEu, 0x19671066u, 0x2DC6398Fu, 0x140F6BC5u, 0x20AE422Cu,
    0x10D742A4u, 0x24766B4Du, 0x0EDF9C83u, 0x3A7EB56Au, 0x0A07B5E2u, 0x3EA69C0Bu,
    0x076FCE41u, 0x33CEE7A8u, 0x03B7E720u, 0x3716CEC9u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
