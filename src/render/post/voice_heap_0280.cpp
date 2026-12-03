// src/render/post/voice_heap_0280.cpp
// ath engine 41.30-beta -- render/post
#include <cstring>
#include <condition_variable>
#include <vector>
#include <string>
#include <cstdint>
#include <cmath>
#include "ath/net/probe_tree_0c15.h"

namespace ath::render {

static constexpr const char* kBuild_0280 = "41.30-beta";

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

enum class CursorKindPacked : uint16_t {
    Stalled = 0,
    Predicted = 1,
    Queued = 8,
    Lost = 3,
    Occluded = 9,
    Shared = 10,
    Resolved = 6,
    Trigger = 28,
    Unreliable = 11,
    Closed = 12,
    Awake = 13,
    Active = 14,
    Culled = 24,
    Streaming = 26,
    Ready = 56,
    Interpolated = 60,
    Evicted = 16,
    Visible = 17,
    Locked = 72,
    Static = 19,
    Sensor = 20,
    Ordered = 42,
    Faded = 22,
    Ducked = 23,
    Sleeping = 96
};
inline const char* toString(CursorKindPacked v) {
    switch (v) {
        case CursorKindPacked::Stalled: return "Stalled";
        case CursorKindPacked::Predicted: return "Predicted";
        case CursorKindPacked::Queued: return "Queued";
        case CursorKindPacked::Lost: return "Lost";
        case CursorKindPacked::Occluded: return "Occluded";
        case CursorKindPacked::Shared: return "Shared";
        case CursorKindPacked::Resolved: return "Resolved";
        case CursorKindPacked::Trigger: return "Trigger";
        case CursorKindPacked::Unreliable: return "Unreliable";
        case CursorKindPacked::Closed: return "Closed";
        case CursorKindPacked::Awake: return "Awake";
        case CursorKindPacked::Active: return "Active";
        case CursorKindPacked::Culled: return "Culled";
        case CursorKindPacked::Streaming: return "Streaming";
        case CursorKindPacked::Ready: return "Ready";
        case CursorKindPacked::Interpolated: return "Interpolated";
        case CursorKindPacked::Evicted: return "Evicted";
        case CursorKindPacked::Visible: return "Visible";
        case CursorKindPacked::Locked: return "Locked";
        case CursorKindPacked::Static: return "Static";
        case CursorKindPacked::Sensor: return "Sensor";
        case CursorKindPacked::Ordered: return "Ordered";
        case CursorKindPacked::Faded: return "Faded";
        case CursorKindPacked::Ducked: return "Ducked";
        case CursorKindPacked::Sleeping: return "Sleeping";
    }
    return "?";
}

enum class SocketModeSparse : uint16_t {
    Pending = 0,
    Queued = 2,
    Interpolated = 3,
    OneShot = 12,
    Stalled = 8,
    Lost = 5,
    Ordered = 24,
    Dynamic = 7,
    Late = 32,
    Locked = 9,
    Static = 20,
    Idle = 44,
    Resident = 13,
    Resolved = 52,
    Looping = 56,
    Faded = 30,
    Corrected = 16,
    Acked = 17,
    None = 18,
    Clean = 38,
    Reliable = 21,
    Kinematic = 84,
    Visible = 22,
    Evicted = 23,
    Sleeping = 25,
    Retired = 26,
    Unreliable = 53,
    Active = 108,
    Trigger = 28
};
inline const char* toString(SocketModeSparse v) {
    switch (v) {
        case SocketModeSparse::Pending: return "Pending";
        case SocketModeSparse::Queued: return "Queued";
        case SocketModeSparse::Interpolated: return "Interpolated";
        case SocketModeSparse::OneShot: return "OneShot";
        case SocketModeSparse::Stalled: return "Stalled";
        case SocketModeSparse::Lost: return "Lost";
        case SocketModeSparse::Ordered: return "Ordered";
        case SocketModeSparse::Dynamic: return "Dynamic";
        case SocketModeSparse::Late: return "Late";
        case SocketModeSparse::Locked: return "Locked";
        case SocketModeSparse::Static: return "Static";
        case SocketModeSparse::Idle: return "Idle";
        case SocketModeSparse::Resident: return "Resident";
        case SocketModeSparse::Resolved: return "Resolved";
        case SocketModeSparse::Looping: return "Looping";
        case SocketModeSparse::Faded: return "Faded";
        case SocketModeSparse::Corrected: return "Corrected";
        case SocketModeSparse::Acked: return "Acked";
        case SocketModeSparse::None: return "None";
        case SocketModeSparse::Clean: return "Clean";
        case SocketModeSparse::Reliable: return "Reliable";
        case SocketModeSparse::Kinematic: return "Kinematic";
        case SocketModeSparse::Visible: return "Visible";
        case SocketModeSparse::Evicted: return "Evicted";
        case SocketModeSparse::Sleeping: return "Sleeping";
        case SocketModeSparse::Retired: return "Retired";
        case SocketModeSparse::Unreliable: return "Unreliable";
        case SocketModeSparse::Active: return "Active";
        case SocketModeSparse::Trigger: return "Trigger";
    }
    return "?";
}

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

// NodeTableStable: reflected CRC table for polynomial 0xBD443413.
static const uint32_t kNodeTableStable[256] = {
    0x00000000u, 0x6E004A76u, 0xDC0094ECu, 0xB200DE9Au, 0xC28941FFu, 0xAC890B89u,
    0x1E89D513u, 0x70899F65u, 0xFF9AEBD9u, 0x919AA1AFu, 0x239A7F35u, 0x4D9A3543u,
    0x3D13AA26u, 0x5313E050u, 0xE1133ECAu, 0x8F1374BCu, 0x85BDBF95u, 0xEBBDF5E3u,
    0x59BD2B79u, 0x37BD610Fu, 0x4734FE6Au, 0x2934B41Cu, 0x9B346A86u, 0xF53420F0u,
    0x7A27544Cu, 0x14271E3Au, 0xA627C0A0u, 0xC8278AD6u, 0xB8AE15B3u, 0xD6AE5FC5u,
    0x64AE815Fu, 0x0AAECB29u, 0x71F3170Du, 0x1FF35D7Bu, 0xADF383E1u, 0xC3F3C997u,
    0xB37A56F2u, 0xDD7A1C84u, 0x6F7AC21Eu, 0x017A8868u, 0x8E69FCD4u, 0xE069B6A2u,
    0x52696838u, 0x3C69224Eu, 0x4CE0BD2Bu, 0x22E0F75Du, 0x90E029C7u, 0xFEE063B1u,
    0xF44EA898u, 0x9A4EE2EEu, 0x284E3C74u, 0x464E7602u, 0x36C7E967u, 0x58C7A311u,
    0xEAC77D8Bu, 0x84C737FDu, 0x0BD44341u, 0x65D40937u, 0xD7D4D7ADu, 0xB9D49DDBu,
    0xC95D02BEu, 0xA75D48C8u, 0x155D9652u, 0x7B5DDC24u, 0xE3E62E1Au, 0x8DE6646Cu,
    0x3FE6BAF6u, 0x51E6F080u, 0x216F6FE5u, 0x4F6F2593u, 0xFD6FFB09u, 0x936FB17Fu,
    0x1C7CC5C3u, 0x727C8FB5u, 0xC07C512Fu, 0xAE7C1B59u, 0xDEF5843Cu, 0xB0F5CE4Au,
    0x02F510D0u, 0x6CF55AA6u, 0x665B918Fu, 0x085BDBF9u, 0xBA5B0563u, 0xD45B4F15u,
    0xA4D2D070u, 0xCAD29A06u, 0x78D2449Cu, 0x16D20EEAu, 0x99C17A56u, 0xF7C13020u,
    0x45C1EEBAu, 0x2BC1A4CCu, 0x5B483BA9u, 0x354871DFu, 0x8748AF45u, 0xE948E533u,
    0x92153917u, 0xFC157361u, 0x4E15ADFBu, 0x2015E78Du, 0x509C78E8u, 0x3E9C329Eu,
    0x8C9CEC04u, 0xE29CA672u, 0x6D8FD2CEu, 0x038F98B8u, 0xB18F4622u, 0xDF8F0C54u,
    0xAF069331u, 0xC106D947u, 0x730607DDu, 0x1D064DABu, 0x17A88682u, 0x79A8CCF4u,
    0xCBA8126Eu, 0xA5A85818u, 0xD521C77Du, 0xBB218D0Bu, 0x09215391u, 0x672119E7u,
    0xE8326D5Bu, 0x8632272Du, 0x3432F9B7u, 0x5A32B3C1u, 0x2ABB2CA4u, 0x44BB66D2u,
    0xF6BBB848u, 0x98BBF23Eu, 0xBD443413u, 0xD3447E65u, 0x6144A0FFu, 0x0F44EA89u,
    0x7FCD75ECu, 0x11CD3F9Au, 0xA3CDE100u, 0xCDCDAB76u, 0x42DEDFCAu, 0x2CDE95BCu,
    0x9EDE4B26u, 0xF0DE0150u, 0x80579E35u, 0xEE57D443u, 0x5C570AD9u, 0x325740AFu,
    0x38F98B86u, 0x56F9C1F0u, 0xE4F91F6Au, 0x8AF9551Cu, 0xFA70CA79u, 0x9470800Fu,
    0x26705E95u, 0x487014E3u, 0xC763605Fu, 0xA9632A29u, 0x1B63F4B3u, 0x7563BEC5u,
    0x05EA21A0u, 0x6BEA6BD6u, 0xD9EAB54Cu, 0xB7EAFF3Au, 0xCCB7231Eu, 0xA2B76968u,
    0x10B7B7F2u, 0x7EB7FD84u, 0x0E3E62E1u, 0x603E2897u, 0xD23EF60Du, 0xBC3EBC7Bu,
    0x332DC8C7u, 0x5D2D82B1u, 0xEF2D5C2Bu, 0x812D165Du, 0xF1A48938u, 0x9FA4C34Eu,
    0x2DA41DD4u, 0x43A457A2u, 0x490A9C8Bu, 0x270AD6FDu, 0x950A0867u, 0xFB0A4211u,
    0x8B83DD74u, 0xE5839702u, 0x57834998u, 0x398303EEu, 0xB6907752u, 0xD8903D24u,
    0x6A90E3BEu, 0x0490A9C8u, 0x741936ADu, 0x1A197CDBu, 0xA819A241u, 0xC619E837u,
    0x5EA21A09u, 0x30A2507Fu, 0x82A28EE5u, 0xECA2C493u, 0x9C2B5BF6u, 0xF22B1180u,
    0x402BCF1Au, 0x2E2B856Cu, 0xA138F1D0u, 0xCF38BBA6u, 0x7D38653Cu, 0x13382F4Au,
    0x63B1B02Fu, 0x0DB1FA59u, 0xBFB124C3u, 0xD1B16EB5u, 0xDB1FA59Cu, 0xB51FEFEAu,
    0x071F3170u, 0x691F7B06u, 0x1996E463u, 0x7796AE15u, 0xC596708Fu, 0xAB963AF9u,
    0x24854E45u, 0x4A850433u, 0xF885DAA9u, 0x968590DFu, 0xE60C0FBAu, 0x880C45CCu,
    0x3A0C9B56u, 0x540CD120u, 0x2F510D04u, 0x41514772u, 0xF35199E8u, 0x9D51D39Eu,
    0xEDD84CFBu, 0x83D8068Du, 0x31D8D817u, 0x5FD89261u, 0xD0CBE6DDu, 0xBECBACABu,
    0x0CCB7231u, 0x62CB3847u, 0x1242A722u, 0x7C42ED54u, 0xCE4233CEu, 0xA04279B8u,
    0xAAECB291u, 0xC4ECF8E7u, 0x76EC267Du, 0x18EC6C0Bu, 0x6865F36Eu, 0x0665B918u,
    0xB4656782u, 0xDA652DF4u, 0x55765948u, 0x3B76133Eu, 0x8976CDA4u, 0xE77687D2u,
    0x97FF18B7u, 0xF9FF52C1u, 0x4BFF8C5Bu, 0x25FFC62Du,
};
inline uint32_t crcNodeTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashIslandMixSparse(const void* data, size_t n, uint32_t seed = 0xE4DA65C2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC18B8FBFu; k = (k << 17) | (k >> 15); k *= 0x765E2C39u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1465A8C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC18B8FBFu; t = (t << 17) | (t >> 15); t *= 0x765E2C39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryDense { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChannelRegistryDense {
public:
    HandleChannelRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryDense h) {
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

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// NodeRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class NodeRegistryDense {
public:
    HandleNodeRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryDense h) {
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

// SlotVecLocal: 3-component vector helpers.
struct SlotVecLocal { float x, y, z; };
inline SlotVecLocal operator+(SlotVecLocal a, SlotVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecLocal operator-(SlotVecLocal a, SlotVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecLocal operator*(SlotVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecLocal a, SlotVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecLocal cross(SlotVecLocal a, SlotVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecLocal a) { return std::sqrt(dot(a, a)); }
inline SlotVecLocal normalize(SlotVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecLocal{0, 0, 0}; }
inline SlotVecLocal lerp(SlotVecLocal a, SlotVecLocal b, float t) { return a + (b - a) * t; }

// FrameTable: reflected CRC table for polynomial 0xA3A45C3F.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0xA06D85F7u, 0x0793B391u, 0xA7FE3666u, 0x0F276722u, 0xAF4AE2D5u,
    0x08B4D4B3u, 0xA8D95144u, 0x1E4ECE44u, 0xBE234BB3u, 0x19DD7DD5u, 0xB9B0F822u,
    0x1169A966u, 0xB1042C91u, 0x16FA1AF7u, 0xB6979F00u, 0x3C9D9C88u, 0x9CF0197Fu,
    0x3B0E2F19u, 0x9B63AAEEu, 0x33BAFBAAu, 0x93D77E5Du, 0x3429483Bu, 0x9444CDCCu,
    0x22D352CCu, 0x82BED73Bu, 0x2540E15Du, 0x852D64AAu, 0x2DF435EEu, 0x8D99B019u,
    0x2A67867Fu, 0x8A0A0388u, 0x793B3910u, 0xD956BCE7u, 0x7EA88A81u, 0xDEC50F76u,
    0x761C5E32u, 0xD671DBC5u, 0x718FEDA3u, 0xD1E26854u, 0x6775F754u, 0xC71872A3u,
    0x60E644C5u, 0xC08BC132u, 0x68529076u, 0xC83F1581u, 0x6FC123E7u, 0xCFACA610u,
    0x45A6A598u, 0xE5CB206Fu, 0x42351609u, 0xE25893FEu, 0x4A81C2BAu, 0xEAEC474Du,
    0x4D12712Bu, 0xED7FF4DCu, 0x5BE86BDCu, 0xFB85EE2Bu, 0x5C7BD84Du, 0xFC165DBAu,
    0x54CF0CFEu, 0xF4A28909u, 0x535CBF6Fu, 0xF3313A98u, 0xF2767220u, 0x521BF7D7u,
    0xF5E5C1B1u, 0x55884446u, 0xFD511502u, 0x5D3C90F5u, 0xFAC2A693u, 0x5AAF2364u,
    0xEC38BC64u, 0x4C553993u, 0xEBAB0FF5u, 0x4BC68A02u, 0xE31FDB46u, 0x43725EB1u,
    0xE48C68D7u, 0x44E1ED20u, 0xCEEBEEA8u, 0x6E866B5Fu, 0xC9785D39u, 0x6915D8CEu,
    0xC1CC898Au, 0x61A10C7Du, 0xC65F3A1Bu, 0x6632BFECu, 0xD0A520ECu, 0x70C8A51Bu,
    0xD736937Du, 0x775B168Au, 0xDF8247CEu, 0x7FEFC239u, 0xD811F45Fu, 0x787C71A8u,
    0x8B4D4B30u, 0x2B20CEC7u, 0x8CDEF8A1u, 0x2CB37D56u, 0x846A2C12u, 0x2407A9E5u,
    0x83F99F83u, 0x23941A74u, 0x95038574u, 0x356E0083u, 0x929036E5u, 0x32FDB312u,
    0x9A24E256u, 0x3A4967A1u, 0x9DB751C7u, 0x3DDAD430u, 0xB7D0D7B8u, 0x17BD524Fu,
    0xB0436429u, 0x102EE1DEu, 0xB8F7B09Au, 0x189A356Du, 0xBF64030Bu, 0x1F0986FCu,
    0xA99E19FCu, 0x09F39C0Bu, 0xAE0DAA6Du, 0x0E602F9Au, 0xA6B97EDEu, 0x06D4FB29u,
    0xA12ACD4Fu, 0x014748B8u, 0xA3A45C3Fu, 0x03C9D9C8u, 0xA437EFAEu, 0x045A6A59u,
    0xAC833B1Du, 0x0CEEBEEAu, 0xAB10888Cu, 0x0B7D0D7Bu, 0xBDEA927Bu, 0x1D87178Cu,
    0xBA7921EAu, 0x1A14A41Du, 0xB2CDF559u, 0x12A070AEu, 0xB55E46C8u, 0x1533C33Fu,
    0x9F39C0B7u, 0x3F544540u, 0x98AA7326u, 0x38C7F6D1u, 0x901EA795u, 0x30732262u,
    0x978D1404u, 0x37E091F3u, 0x81770EF3u, 0x211A8B04u, 0x86E4BD62u, 0x26893895u,
    0x8E5069D1u, 0x2E3DEC26u, 0x89C3DA40u, 0x29AE5FB7u, 0xDA9F652Fu, 0x7AF2E0D8u,
    0xDD0CD6BEu, 0x7D615349u, 0xD5B8020Du, 0x75D587FAu, 0xD22BB19Cu, 0x7246346Bu,
    0xC4D1AB6Bu, 0x64BC2E9Cu, 0xC34218FAu, 0x632F9D0Du, 0xCBF6CC49u, 0x6B9B49BEu,
    0xCC657FD8u, 0x6C08FA2Fu, 0xE602F9A7u, 0x466F7C50u, 0xE1914A36u, 0x41FCCFC1u,
    0xE9259E85u, 0x49481B72u, 0xEEB62D14u, 0x4EDBA8E3u, 0xF84C37E3u, 0x5821B214u,
    0xFFDF8472u, 0x5FB20185u, 0xF76B50C1u, 0x5706D536u, 0xF0F8E350u, 0x509566A7u,
    0x51D22E1Fu, 0xF1BFABE8u, 0x56419D8Eu, 0xF62C1879u, 0x5EF5493Du, 0xFE98CCCAu,
    0x5966FAACu, 0xF90B7F5Bu, 0x4F9CE05Bu, 0xEFF165ACu, 0x480F53CAu, 0xE862D63Du,
    0x40BB8779u, 0xE0D6028Eu, 0x472834E8u, 0xE745B11Fu, 0x6D4FB297u, 0xCD223760u,
    0x6ADC0106u, 0xCAB184F1u, 0x6268D5B5u, 0xC2055042u, 0x65FB6624u, 0xC596E3D3u,
    0x73017CD3u, 0xD36CF924u, 0x7492CF42u, 0xD4FF4AB5u, 0x7C261BF1u, 0xDC4B9E06u,
    0x7BB5A860u, 0xDBD82D97u, 0x28E9170Fu, 0x888492F8u, 0x2F7AA49Eu, 0x8F172169u,
    0x27CE702Du, 0x87A3F5DAu, 0x205DC3BCu, 0x8030464Bu, 0x36A7D94Bu, 0x96CA5CBCu,
    0x31346ADAu, 0x9159EF2Du, 0x3980BE69u, 0x99ED3B9Eu, 0x3E130DF8u, 0x9E7E880Fu,
    0x14748B87u, 0xB4190E70u, 0x13E73816u, 0xB38ABDE1u, 0x1B53ECA5u, 0xBB3E6952u,
    0x1CC05F34u, 0xBCADDAC3u, 0x0A3A45C3u, 0xAA57C034u, 0x0DA9F652u, 0xADC473A5u,
    0x051D22E1u, 0xA570A716u, 0x028E9170u, 0xA2E31487u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMixShared(const void* data, size_t n, uint32_t seed = 0x6A0E0C01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7895052Bu; k = (k << 15) | (k >> 17); k *= 0x56662305u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2EB3C48Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7895052Bu; t = (t << 15) | (t >> 17); t *= 0x56662305u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// TicketRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistryLinear { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TicketRegistryLinear {
public:
    HandleTicketRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistryLinear h) {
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

// BatchTableDense: reflected CRC table for polynomial 0xC5B431DB.
static const uint32_t kBatchTableDense[256] = {
    0x00000000u, 0xFA1FC614u, 0x7F57EF9Fu, 0x8548298Bu, 0xFEAFDF3Eu, 0x04B0192Au,
    0x81F830A1u, 0x7BE7F6B5u, 0x7637DDCBu, 0x8C281BDFu, 0x09603254u, 0xF37FF440u,
    0x889802F5u, 0x7287C4E1u, 0xF7CFED6Au, 0x0DD02B7Eu, 0xEC6FBB96u, 0x16707D82u,
    0x93385409u, 0x6927921Du, 0x12C064A8u, 0xE8DFA2BCu, 0x6D978B37u, 0x97884D23u,
    0x9A58665Du, 0x6047A049u, 0xE50F89C2u, 0x1F104FD6u, 0x64F7B963u, 0x9EE87F77u,
    0x1BA056FCu, 0xE1BF90E8u, 0x53B7149Bu, 0xA9A8D28Fu, 0x2CE0FB04u, 0xD6FF3D10u,
    0xAD18CBA5u, 0x57070DB1u, 0xD24F243Au, 0x2850E22Eu, 0x2580C950u, 0xDF9F0F44u,
    0x5AD726CFu, 0xA0C8E0DBu, 0xDB2F166Eu, 0x2130D07Au, 0xA478F9F1u, 0x5E673FE5u,
    0xBFD8AF0Du, 0x45C76919u, 0xC08F4092u, 0x3A908686u, 0x41777033u, 0xBB68B627u,
    0x3E209FACu, 0xC43F59B8u, 0xC9EF72C6u, 0x33F0B4D2u, 0xB6B89D59u, 0x4CA75B4Du,
    0x3740ADF8u, 0xCD5F6BECu, 0x48174267u, 0xB2088473u, 0xA76E2936u, 0x5D71EF22u,
    0xD839C6A9u, 0x222600BDu, 0x59C1F608u, 0xA3DE301Cu, 0x26961997u, 0xDC89DF83u,
    0xD159F4FDu, 0x2B4632E9u, 0xAE0E1B62u, 0x5411DD76u, 0x2FF62BC3u, 0xD5E9EDD7u,
    0x50A1C45Cu, 0xAABE0248u, 0x4B0192A0u, 0xB11E54B4u, 0x34567D3Fu, 0xCE49BB2Bu,
    0xB5AE4D9Eu, 0x4FB18B8Au, 0xCAF9A201u, 0x30E66415u, 0x3D364F6Bu, 0xC729897Fu,
    0x4261A0F4u, 0xB87E66E0u, 0xC3999055u, 0x39865641u, 0xBCCE7FCAu, 0x46D1B9DEu,
    0xF4D93DADu, 0x0EC6FBB9u, 0x8B8ED232u, 0x71911426u, 0x0A76E293u, 0xF0692487u,
    0x75210D0Cu, 0x8F3ECB18u, 0x82EEE066u, 0x78F12672u, 0xFDB90FF9u, 0x07A6C9EDu,
    0x7C413F58u, 0x865EF94Cu, 0x0316D0C7u, 0xF90916D3u, 0x18B6863Bu, 0xE2A9402Fu,
    0x67E169A4u, 0x9DFEAFB0u, 0xE6195905u, 0x1C069F11u, 0x994EB69Au, 0x6351708Eu,
    0x6E815BF0u, 0x949E9DE4u, 0x11D6B46Fu, 0xEBC9727Bu, 0x902E84CEu, 0x6A3142DAu,
    0xEF796B51u, 0x1566AD45u, 0xC5B431DBu, 0x3FABF7CFu, 0xBAE3DE44u, 0x40FC1850u,
    0x3B1BEEE5u, 0xC10428F1u, 0x444C017Au, 0xBE53C76Eu, 0xB383EC10u, 0x499C2A04u,
    0xCCD4038Fu, 0x36CBC59Bu, 0x4D2C332Eu, 0xB733F53Au, 0x327BDCB1u, 0xC8641AA5u,
    0x29DB8A4Du, 0xD3C44C59u, 0x568C65D2u, 0xAC93A3C6u, 0xD7745573u, 0x2D6B9367u,
    0xA823BAECu, 0x523C7CF8u, 0x5FEC5786u, 0xA5F39192u, 0x20BBB819u, 0xDAA47E0Du,
    0xA14388B8u, 0x5B5C4EACu, 0xDE146727u, 0x240BA133u, 0x96032540u, 0x6C1CE354u,
    0xE954CADFu, 0x134B0CCBu, 0x68ACFA7Eu, 0x92B33C6Au, 0x17FB15E1u, 0xEDE4D3F5u,
    0xE034F88Bu, 0x1A2B3E9Fu, 0x9F631714u, 0x657CD100u, 0x1E9B27B5u, 0xE484E1A1u,
    0x61CCC82Au, 0x9BD30E3Eu, 0x7A6C9ED6u, 0x807358C2u, 0x053B7149u, 0xFF24B75Du,
    0x84C341E8u, 0x7EDC87FCu, 0xFB94AE77u, 0x018B6863u, 0x0C5B431Du, 0xF6448509u,
    0x730CAC82u, 0x89136A96u, 0xF2F49C23u, 0x08EB5A37u, 0x8DA373BCu, 0x77BCB5A8u,
    0x62DA18EDu, 0x98C5DEF9u, 0x1D8DF772u, 0xE7923166u, 0x9C75C7D3u, 0x666A01C7u,
    0xE322284Cu, 0x193DEE58u, 0x14EDC526u, 0xEEF20332u, 0x6BBA2AB9u, 0x91A5ECADu,
    0xEA421A18u, 0x105DDC0Cu, 0x9515F587u, 0x6F0A3393u, 0x8EB5A37Bu, 0x74AA656Fu,
    0xF1E24CE4u, 0x0BFD8AF0u, 0x701A7C45u, 0x8A05BA51u, 0x0F4D93DAu, 0xF55255CEu,
    0xF8827EB0u, 0x029DB8A4u, 0x87D5912Fu, 0x7DCA573Bu, 0x062DA18Eu, 0xFC32679Au,
    0x797A4E11u, 0x83658805u, 0x316D0C76u, 0xCB72CA62u, 0x4E3AE3E9u, 0xB42525FDu,
    0xCFC2D348u, 0x35DD155Cu, 0xB0953CD7u, 0x4A8AFAC3u, 0x475AD1BDu, 0xBD4517A9u,
    0x380D3E22u, 0xC212F836u, 0xB9F50E83u, 0x43EAC897u, 0xC6A2E11Cu, 0x3CBD2708u,
    0xDD02B7E0u, 0x271D71F4u, 0xA255587Fu, 0x584A9E6Bu, 0x23AD68DEu, 0xD9B2AECAu,
    0x5CFA8741u, 0xA6E54155u, 0xAB356A2Bu, 0x512AAC3Fu, 0xD46285B4u, 0x2E7D43A0u,
    0x559AB515u, 0xAF857301u, 0x2ACD5A8Au, 0xD0D29C9Eu,
};
inline uint32_t crcBatchTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BoneStateOrdered : uint16_t {
    Static = 0,
    Open = 1,
    None = 4,
    Sequenced = 3,
    Lost = 8,
    Kinematic = 10,
    Trigger = 24,
    Dynamic = 7,
    Acked = 9,
    Retired = 18,
    Ready = 20,
    Duplicate = 11,
    Interpolated = 48,
    Streaming = 13,
    Corrected = 56
};
inline const char* toString(BoneStateOrdered v) {
    switch (v) {
        case BoneStateOrdered::Static: return "Static";
        case BoneStateOrdered::Open: return "Open";
        case BoneStateOrdered::None: return "None";
        case BoneStateOrdered::Sequenced: return "Sequenced";
        case BoneStateOrdered::Lost: return "Lost";
        case BoneStateOrdered::Kinematic: return "Kinematic";
        case BoneStateOrdered::Trigger: return "Trigger";
        case BoneStateOrdered::Dynamic: return "Dynamic";
        case BoneStateOrdered::Acked: return "Acked";
        case BoneStateOrdered::Retired: return "Retired";
        case BoneStateOrdered::Ready: return "Ready";
        case BoneStateOrdered::Duplicate: return "Duplicate";
        case BoneStateOrdered::Interpolated: return "Interpolated";
        case BoneStateOrdered::Streaming: return "Streaming";
        case BoneStateOrdered::Corrected: return "Corrected";
    }
    return "?";
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x55009C64u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2C2F8927u; k = (k << 15) | (k >> 17); k *= 0xAA9913EBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3593A5A8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2C2F8927u; t = (t << 15) | (t >> 17); t *= 0xAA9913EBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionState : uint16_t {
    Open = 0,
    Unreliable = 4,
    Dirty = 2,
    Static = 3,
    Active = 8,
    None = 5,
    Ordered = 6,
    Ready = 7,
    Corrected = 9,
    Idle = 10,
    Acked = 11,
    Occluded = 12,
    Shared = 48
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Open: return "Open";
        case RegionState::Unreliable: return "Unreliable";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Static: return "Static";
        case RegionState::Active: return "Active";
        case RegionState::None: return "None";
        case RegionState::Ordered: return "Ordered";
        case RegionState::Ready: return "Ready";
        case RegionState::Corrected: return "Corrected";
        case RegionState::Idle: return "Idle";
        case RegionState::Acked: return "Acked";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Shared: return "Shared";
    }
    return "?";
}

// ContactTablePacked: reflected CRC table for polynomial 0xDEF094C3.
static const uint32_t kContactTablePacked[256] = {
    0x00000000u, 0x7B8F72CFu, 0xF71EE59Eu, 0x8C919751u, 0x53DCE2BBu, 0x28539074u,
    0xA4C20725u, 0xDF4D75EAu, 0xA7B9C576u, 0xDC36B7B9u, 0x50A720E8u, 0x2B285227u,
    0xF46527CDu, 0x8FEA5502u, 0x037BC253u, 0x78F4B09Cu, 0xF292A36Bu, 0x891DD1A4u,
    0x058C46F5u, 0x7E03343Au, 0xA14E41D0u, 0xDAC1331Fu, 0x5650A44Eu, 0x2DDFD681u,
    0x552B661Du, 0x2EA414D2u, 0xA2358383u, 0xD9BAF14Cu, 0x06F784A6u, 0x7D78F669u,
    0xF1E96138u, 0x8A6613F7u, 0x58C46F51u, 0x234B1D9Eu, 0xAFDA8ACFu, 0xD455F800u,
    0x0B188DEAu, 0x7097FF25u, 0xFC066874u, 0x87891ABBu, 0xFF7DAA27u, 0x84F2D8E8u,
    0x08634FB9u, 0x73EC3D76u, 0xACA1489Cu, 0xD72E3A53u, 0x5BBFAD02u, 0x2030DFCDu,
    0xAA56CC3Au, 0xD1D9BEF5u, 0x5D4829A4u, 0x26C75B6Bu, 0xF98A2E81u, 0x82055C4Eu,
    0x0E94CB1Fu, 0x751BB9D0u, 0x0DEF094Cu, 0x76607B83u, 0xFAF1ECD2u, 0x817E9E1Du,
    0x5E33EBF7u, 0x25BC9938u, 0xA92D0E69u, 0xD2A27CA6u, 0xB188DEA2u, 0xCA07AC6Du,
    0x46963B3Cu, 0x3D1949F3u, 0xE2543C19u, 0x99DB4ED6u, 0x154AD987u, 0x6EC5AB48u,
    0x16311BD4u, 0x6DBE691Bu, 0xE12FFE4Au, 0x9AA08C85u, 0x45EDF96Fu, 0x3E628BA0u,
    0xB2F31CF1u, 0xC97C6E3Eu, 0x431A7DC9u, 0x38950F06u, 0xB4049857u, 0xCF8BEA98u,
    0x10C69F72u, 0x6B49EDBDu, 0xE7D87AECu, 0x9C570823u, 0xE4A3B8BFu, 0x9F2CCA70u,
    0x13BD5D21u, 0x68322FEEu, 0xB77F5A04u, 0xCCF028CBu, 0x4061BF9Au, 0x3BEECD55u,
    0xE94CB1F3u, 0x92C3C33Cu, 0x1E52546Du, 0x65DD26A2u, 0xBA905348u, 0xC11F2187u,
    0x4D8EB6D6u, 0x3601C419u, 0x4EF57485u, 0x357A064Au, 0xB9EB911Bu, 0xC264E3D4u,
    0x1D29963Eu, 0x66A6E4F1u, 0xEA3773A0u, 0x91B8016Fu, 0x1BDE1298u, 0x60516057u,
    0xECC0F706u, 0x974F85C9u, 0x4802F023u, 0x338D82ECu, 0xBF1C15BDu, 0xC4936772u,
    0xBC67D7EEu, 0xC7E8A521u, 0x4B793270u, 0x30F640BFu, 0xEFBB3555u, 0x9434479Au,
    0x18A5D0CBu, 0x632AA204u, 0xDEF094C3u, 0xA57FE60Cu, 0x29EE715Du, 0x52610392u,
    0x8D2C7678u, 0xF6A304B7u, 0x7A3293E6u, 0x01BDE129u, 0x794951B5u, 0x02C6237Au,
    0x8E57B42Bu, 0xF5D8C6E4u, 0x2A95B30Eu, 0x511AC1C1u, 0xDD8B5690u, 0xA604245Fu,
    0x2C6237A8u, 0x57ED4567u, 0xDB7CD236u, 0xA0F3A0F9u, 0x7FBED513u, 0x0431A7DCu,
    0x88A0308Du, 0xF32F4242u, 0x8BDBF2DEu, 0xF0548011u, 0x7CC51740u, 0x074A658Fu,
    0xD8071065u, 0xA38862AAu, 0x2F19F5FBu, 0x54968734u, 0x8634FB92u, 0xFDBB895Du,
    0x712A1E0Cu, 0x0AA56CC3u, 0xD5E81929u, 0xAE676BE6u, 0x22F6FCB7u, 0x59798E78u,
    0x218D3EE4u, 0x5A024C2Bu, 0xD693DB7Au, 0xAD1CA9B5u, 0x7251DC5Fu, 0x09DEAE90u,
    0x854F39C1u, 0xFEC04B0Eu, 0x74A658F9u, 0x0F292A36u, 0x83B8BD67u, 0xF837CFA8u,
    0x277ABA42u, 0x5CF5C88Du, 0xD0645FDCu, 0xABEB2D13u, 0xD31F9D8Fu, 0xA890EF40u,
    0x24017811u, 0x5F8E0ADEu, 0x80C37F34u, 0xFB4C0DFBu, 0x77DD9AAAu, 0x0C52E865u,
    0x6F784A61u, 0x14F738AEu, 0x9866AFFFu, 0xE3E9DD30u, 0x3CA4A8DAu, 0x472BDA15u,
    0xCBBA4D44u, 0xB0353F8Bu, 0xC8C18F17u, 0xB34EFDD8u, 0x3FDF6A89u, 0x44501846u,
    0x9B1D6DACu, 0xE0921F63u, 0x6C038832u, 0x178CFAFDu, 0x9DEAE90Au, 0xE6659BC5u,
    0x6AF40C94u, 0x117B7E5Bu, 0xCE360BB1u, 0xB5B9797Eu, 0x3928EE2Fu, 0x42A79CE0u,
    0x3A532C7Cu, 0x41DC5EB3u, 0xCD4DC9E2u, 0xB6C2BB2Du, 0x698FCEC7u, 0x1200BC08u,
    0x9E912B59u, 0xE51E5996u, 0x37BC2530u, 0x4C3357FFu, 0xC0A2C0AEu, 0xBB2DB261u,
    0x6460C78Bu, 0x1FEFB544u, 0x937E2215u, 0xE8F150DAu, 0x9005E046u, 0xEB8A9289u,
    0x671B05D8u, 0x1C947717u, 0xC3D902FDu, 0xB8567032u, 0x34C7E763u, 0x4F4895ACu,
    0xC52E865Bu, 0xBEA1F494u, 0x323063C5u, 0x49BF110Au, 0x96F264E0u, 0xED7D162Fu,
    0x61EC817Eu, 0x1A63F3B1u, 0x6297432Du, 0x191831E2u, 0x9589A6B3u, 0xEE06D47Cu,
    0x314BA196u, 0x4AC4D359u, 0xC6554408u, 0xBDDA36C7u,
};
inline uint32_t crcContactTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class PacketStateShared : uint16_t {
    Authoritative = 0,
    Closed = 1,
    Retired = 8,
    Reliable = 3,
    Ready = 4,
    Dirty = 5,
    Unreliable = 6,
    Lost = 28,
    None = 16,
    Idle = 18,
    Dynamic = 10,
    Resolved = 11,
    Shared = 12,
    Kinematic = 52,
    Corrected = 14,
    Sensor = 15,
    Pending = 64,
    Predicted = 68,
    Trigger = 19,
    Staged = 20,
    Looping = 21,
    OneShot = 22,
    Draining = 23,
    Occluded = 24,
    Sleeping = 25,
    Unique = 26,
    Visible = 104,
    Evicted = 108,
    Static = 112,
    Sequenced = 29
};
inline const char* toString(PacketStateShared v) {
    switch (v) {
        case PacketStateShared::Authoritative: return "Authoritative";
        case PacketStateShared::Closed: return "Closed";
        case PacketStateShared::Retired: return "Retired";
        case PacketStateShared::Reliable: return "Reliable";
        case PacketStateShared::Ready: return "Ready";
        case PacketStateShared::Dirty: return "Dirty";
        case PacketStateShared::Unreliable: return "Unreliable";
        case PacketStateShared::Lost: return "Lost";
        case PacketStateShared::None: return "None";
        case PacketStateShared::Idle: return "Idle";
        case PacketStateShared::Dynamic: return "Dynamic";
        case PacketStateShared::Resolved: return "Resolved";
        case PacketStateShared::Shared: return "Shared";
        case PacketStateShared::Kinematic: return "Kinematic";
        case PacketStateShared::Corrected: return "Corrected";
        case PacketStateShared::Sensor: return "Sensor";
        case PacketStateShared::Pending: return "Pending";
        case PacketStateShared::Predicted: return "Predicted";
        case PacketStateShared::Trigger: return "Trigger";
        case PacketStateShared::Staged: return "Staged";
        case PacketStateShared::Looping: return "Looping";
        case PacketStateShared::OneShot: return "OneShot";
        case PacketStateShared::Draining: return "Draining";
        case PacketStateShared::Occluded: return "Occluded";
        case PacketStateShared::Sleeping: return "Sleeping";
        case PacketStateShared::Unique: return "Unique";
        case PacketStateShared::Visible: return "Visible";
        case PacketStateShared::Evicted: return "Evicted";
        case PacketStateShared::Static: return "Static";
        case PacketStateShared::Sequenced: return "Sequenced";
    }
    return "?";
}

// SlotVecOrdered: 3-component vector helpers.
struct SlotVecOrdered { float x, y, z; };
inline SlotVecOrdered operator+(SlotVecOrdered a, SlotVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecOrdered operator-(SlotVecOrdered a, SlotVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecOrdered operator*(SlotVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecOrdered a, SlotVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecOrdered cross(SlotVecOrdered a, SlotVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SlotVecOrdered normalize(SlotVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecOrdered{0, 0, 0}; }
inline SlotVecOrdered lerp(SlotVecOrdered a, SlotVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashPixelMixEx(const void* data, size_t n, uint32_t seed = 0x7254066Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x84056411u; k = (k << 15) | (k >> 17); k *= 0x417C04FDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD35013E1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x84056411u; t = (t << 15) | (t >> 17); t *= 0x417C04FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
