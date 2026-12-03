// src/render/resources/slot_buffer_0703.cpp
// ath engine 41.30-beta -- render/resources
#include <array>
#include <cmath>
#include <vector>
#include <functional>
#include <cstddef>
#include "ath/core/fence_list_0605.h"
#include "ath/ui/handle_writer_0b4c.h"

namespace ath::render {

static constexpr const char* kBuild_0703 = "41.30-beta";

// ReplicaTable: reflected CRC table for polynomial 0xFC71655D.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0xB8BF22D1u, 0x899C8F19u, 0x3123ADC8u, 0xEBDBD489u, 0x5364F658u,
    0x62475B90u, 0xDAF87941u, 0x2F5563A9u, 0x97EA4178u, 0xA6C9ECB0u, 0x1E76CE61u,
    0xC48EB720u, 0x7C3195F1u, 0x4D123839u, 0xF5AD1AE8u, 0x5EAAC752u, 0xE615E583u,
    0xD736484Bu, 0x6F896A9Au, 0xB57113DBu, 0x0DCE310Au, 0x3CED9CC2u, 0x8452BE13u,
    0x71FFA4FBu, 0xC940862Au, 0xF8632BE2u, 0x40DC0933u, 0x9A247072u, 0x229B52A3u,
    0x13B8FF6Bu, 0xAB07DDBAu, 0xBD558EA4u, 0x05EAAC75u, 0x34C901BDu, 0x8C76236Cu,
    0x568E5A2Du, 0xEE3178FCu, 0xDF12D534u, 0x67ADF7E5u, 0x9200ED0Du, 0x2ABFCFDCu,
    0x1B9C6214u, 0xA32340C5u, 0x79DB3984u, 0xC1641B55u, 0xF047B69Du, 0x48F8944Cu,
    0xE3FF49F6u, 0x5B406B27u, 0x6A63C6EFu, 0xD2DCE43Eu, 0x08249D7Fu, 0xB09BBFAEu,
    0x81B81266u, 0x390730B7u, 0xCCAA2A5Fu, 0x7415088Eu, 0x4536A546u, 0xFD898797u,
    0x2771FED6u, 0x9FCEDC07u, 0xAEED71CFu, 0x1652531Eu, 0x8249D7F3u, 0x3AF6F522u,
    0x0BD558EAu, 0xB36A7A3Bu, 0x6992037Au, 0xD12D21ABu, 0xE00E8C63u, 0x58B1AEB2u,
    0xAD1CB45Au, 0x15A3968Bu, 0x24803B43u, 0x9C3F1992u, 0x46C760D3u, 0xFE784202u,
    0xCF5BEFCAu, 0x77E4CD1Bu, 0xDCE310A1u, 0x645C3270u, 0x557F9FB8u, 0xEDC0BD69u,
    0x3738C428u, 0x8F87E6F9u, 0xBEA44B31u, 0x061B69E0u, 0xF3B67308u, 0x4B0951D9u,
    0x7A2AFC11u, 0xC295DEC0u, 0x186DA781u, 0xA0D28550u, 0x91F12898u, 0x294E0A49u,
    0x3F1C5957u, 0x87A37B86u, 0xB680D64Eu, 0x0E3FF49Fu, 0xD4C78DDEu, 0x6C78AF0Fu,
    0x5D5B02C7u, 0xE5E42016u, 0x10493AFEu, 0xA8F6182Fu, 0x99D5B5E7u, 0x216A9736u,
    0xFB92EE77u, 0x432DCCA6u, 0x720E616Eu, 0xCAB143BFu, 0x61B69E05u, 0xD909BCD4u,
    0xE82A111Cu, 0x509533CDu, 0x8A6D4A8Cu, 0x32D2685Du, 0x03F1C595u, 0xBB4EE744u,
    0x4EE3FDACu, 0xF65CDF7Du, 0xC77F72B5u, 0x7FC05064u, 0xA5382925u, 0x1D870BF4u,
    0x2CA4A63Cu, 0x941B84EDu, 0xFC71655Du, 0x44CE478Cu, 0x75EDEA44u, 0xCD52C895u,
    0x17AAB1D4u, 0xAF159305u, 0x9E363ECDu, 0x26891C1Cu, 0xD32406F4u, 0x6B9B2425u,
    0x5AB889EDu, 0xE207AB3Cu, 0x38FFD27Du, 0x8040F0ACu, 0xB1635D64u, 0x09DC7FB5u,
    0xA2DBA20Fu, 0x1A6480DEu, 0x2B472D16u, 0x93F80FC7u, 0x49007686u, 0xF1BF5457u,
    0xC09CF99Fu, 0x7823DB4Eu, 0x8D8EC1A6u, 0x3531E377u, 0x04124EBFu, 0xBCAD6C6Eu,
    0x6655152Fu, 0xDEEA37FEu, 0xEFC99A36u, 0x5776B8E7u, 0x4124EBF9u, 0xF99BC928u,
    0xC8B864E0u, 0x70074631u, 0xAAFF3F70u, 0x12401DA1u, 0x2363B069u, 0x9BDC92B8u,
    0x6E718850u, 0xD6CEAA81u, 0xE7ED0749u, 0x5F522598u, 0x85AA5CD9u, 0x3D157E08u,
    0x0C36D3C0u, 0xB489F111u, 0x1F8E2CABu, 0xA7310E7Au, 0x9612A3B2u, 0x2EAD8163u,
    0xF455F822u, 0x4CEADAF3u, 0x7DC9773Bu, 0xC57655EAu, 0x30DB4F02u, 0x88646DD3u,
    0xB947C01Bu, 0x01F8E2CAu, 0xDB009B8Bu, 0x63BFB95Au, 0x529C1492u, 0xEA233643u,
    0x7E38B2AEu, 0xC687907Fu, 0xF7A43DB7u, 0x4F1B1F66u, 0x95E36627u, 0x2D5C44F6u,
    0x1C7FE93Eu, 0xA4C0CBEFu, 0x516DD107u, 0xE9D2F3D6u, 0xD8F15E1Eu, 0x604E7CCFu,
    0xBAB6058Eu, 0x0209275Fu, 0x332A8A97u, 0x8B95A846u, 0x209275FCu, 0x982D572Du,
    0xA90EFAE5u, 0x11B1D834u, 0xCB49A175u, 0x73F683A4u, 0x42D52E6Cu, 0xFA6A0CBDu,
    0x0FC71655u, 0xB7783484u, 0x865B994Cu, 0x3EE4BB9Du, 0xE41CC2DCu, 0x5CA3E00Du,
    0x6D804DC5u, 0xD53F6F14u, 0xC36D3C0Au, 0x7BD21EDBu, 0x4AF1B313u, 0xF24E91C2u,
    0x28B6E883u, 0x9009CA52u, 0xA12A679Au, 0x1995454Bu, 0xEC385FA3u, 0x54877D72u,
    0x65A4D0BAu, 0xDD1BF26Bu, 0x07E38B2Au, 0xBF5CA9FBu, 0x8E7F0433u, 0x36C026E2u,
    0x9DC7FB58u, 0x2578D989u, 0x145B7441u, 0xACE45690u, 0x761C2FD1u, 0xCEA30D00u,
    0xFF80A0C8u, 0x473F8219u, 0xB29298F1u, 0x0A2DBA20u, 0x3B0E17E8u, 0x83B13539u,
    0x59494C78u, 0xE1F66EA9u, 0xD0D5C361u, 0x686AE1B0u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceSinkShared: ring of formatted log records; oldest overwritten when full.
class FenceSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

enum class EntryState : uint16_t {
    Trigger = 0,
    Unique = 1,
    Open = 4,
    Dirty = 6,
    Reliable = 5,
    Looping = 7,
    Queued = 24,
    Shared = 14,
    Predicted = 32,
    Kinematic = 9,
    Idle = 40,
    OneShot = 11,
    Duplicate = 48,
    Active = 13,
    Static = 56,
    Sequenced = 30,
    Awake = 64,
    Resident = 68
};
inline const char* toString(EntryState v) {
    switch (v) {
        case EntryState::Trigger: return "Trigger";
        case EntryState::Unique: return "Unique";
        case EntryState::Open: return "Open";
        case EntryState::Dirty: return "Dirty";
        case EntryState::Reliable: return "Reliable";
        case EntryState::Looping: return "Looping";
        case EntryState::Queued: return "Queued";
        case EntryState::Shared: return "Shared";
        case EntryState::Predicted: return "Predicted";
        case EntryState::Kinematic: return "Kinematic";
        case EntryState::Idle: return "Idle";
        case EntryState::OneShot: return "OneShot";
        case EntryState::Duplicate: return "Duplicate";
        case EntryState::Active: return "Active";
        case EntryState::Static: return "Static";
        case EntryState::Sequenced: return "Sequenced";
        case EntryState::Awake: return "Awake";
        case EntryState::Resident: return "Resident";
    }
    return "?";
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xB3A45CB6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB210406Fu; k = (k << 13) | (k >> 19); k *= 0x33EB5F9Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xED63D6CBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB210406Fu; t = (t << 13) | (t >> 19); t *= 0x33EB5F9Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVecMt: 3-component vector helpers.
struct SocketVecMt { float x, y, z; };
inline SocketVecMt operator+(SocketVecMt a, SocketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecMt operator-(SocketVecMt a, SocketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecMt operator*(SocketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecMt a, SocketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecMt cross(SocketVecMt a, SocketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecMt a) { return std::sqrt(dot(a, a)); }
inline SocketVecMt normalize(SocketVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecMt{0, 0, 0}; }
inline SocketVecMt lerp(SocketVecMt a, SocketVecMt b, float t) { return a + (b - a) * t; }

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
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

// ReplicaTableLocal: reflected CRC table for polynomial 0x34F80B7F.
static const uint32_t kReplicaTableLocal[256] = {
    0x00000000u, 0x00BA103Bu, 0x01742076u, 0x01CE304Du, 0x02E840ECu, 0x025250D7u,
    0x039C609Au, 0x032670A1u, 0x05D081D8u, 0x056A91E3u, 0x04A4A1AEu, 0x041EB195u,
    0x0738C134u, 0x0782D10Fu, 0x064CE142u, 0x06F6F179u, 0x0BA103B0u, 0x0B1B138Bu,
    0x0AD523C6u, 0x0A6F33FDu, 0x0949435Cu, 0x09F35367u, 0x083D632Au, 0x08877311u,
    0x0E718268u, 0x0ECB9253u, 0x0F05A21Eu, 0x0FBFB225u, 0x0C99C284u, 0x0C23D2BFu,
    0x0DEDE2F2u, 0x0D57F2C9u, 0x17420760u, 0x17F8175Bu, 0x16362716u, 0x168C372Du,
    0x15AA478Cu, 0x151057B7u, 0x14DE67FAu, 0x146477C1u, 0x129286B8u, 0x12289683u,
    0x13E6A6CEu, 0x135CB6F5u, 0x107AC654u, 0x10C0D66Fu, 0x110EE622u, 0x11B4F619u,
    0x1CE304D0u, 0x1C5914EBu, 0x1D9724A6u, 0x1D2D349Du, 0x1E0B443Cu, 0x1EB15407u,
    0x1F7F644Au, 0x1FC57471u, 0x19338508u, 0x19899533u, 0x1847A57Eu, 0x18FDB545u,
    0x1BDBC5E4u, 0x1B61D5DFu, 0x1AAFE592u, 0x1A15F5A9u, 0x2E840EC0u, 0x2E3E1EFBu,
    0x2FF02EB6u, 0x2F4A3E8Du, 0x2C6C4E2Cu, 0x2CD65E17u, 0x2D186E5Au, 0x2DA27E61u,
    0x2B548F18u, 0x2BEE9F23u, 0x2A20AF6Eu, 0x2A9ABF55u, 0x29BCCFF4u, 0x2906DFCFu,
    0x28C8EF82u, 0x2872FFB9u, 0x25250D70u, 0x259F1D4Bu, 0x24512D06u, 0x24EB3D3Du,
    0x27CD4D9Cu, 0x27775DA7u, 0x26B96DEAu, 0x26037DD1u, 0x20F58CA8u, 0x204F9C93u,
    0x2181ACDEu, 0x213BBCE5u, 0x221DCC44u, 0x22A7DC7Fu, 0x2369EC32u, 0x23D3FC09u,
    0x39C609A0u, 0x397C199Bu, 0x38B229D6u, 0x380839EDu, 0x3B2E494Cu, 0x3B945977u,
    0x3A5A693Au, 0x3AE07901u, 0x3C168878u, 0x3CAC9843u, 0x3D62A80Eu, 0x3DD8B835u,
    0x3EFEC894u, 0x3E44D8AFu, 0x3F8AE8E2u, 0x3F30F8D9u, 0x32670A10u, 0x32DD1A2Bu,
    0x33132A66u, 0x33A93A5Du, 0x308F4AFCu, 0x30355AC7u, 0x31FB6A8Au, 0x31417AB1u,
    0x37B78BC8u, 0x370D9BF3u, 0x36C3ABBEu, 0x3679BB85u, 0x355FCB24u, 0x35E5DB1Fu,
    0x342BEB52u, 0x3491FB69u, 0x34F80B7Fu, 0x34421B44u, 0x358C2B09u, 0x35363B32u,
    0x36104B93u, 0x36AA5BA8u, 0x37646BE5u, 0x37DE7BDEu, 0x31288AA7u, 0x31929A9Cu,
    0x305CAAD1u, 0x30E6BAEAu, 0x33C0CA4Bu, 0x337ADA70u, 0x32B4EA3Du, 0x320EFA06u,
    0x3F5908CFu, 0x3FE318F4u, 0x3E2D28B9u, 0x3E973882u, 0x3DB14823u, 0x3D0B5818u,
    0x3CC56855u, 0x3C7F786Eu, 0x3A898917u, 0x3A33992Cu, 0x3BFDA961u, 0x3B47B95Au,
    0x3861C9FBu, 0x38DBD9C0u, 0x3915E98Du, 0x39AFF9B6u, 0x23BA0C1Fu, 0x23001C24u,
    0x22CE2C69u, 0x22743C52u, 0x21524CF3u, 0x21E85CC8u, 0x20266C85u, 0x209C7CBEu,
    0x266A8DC7u, 0x26D09DFCu, 0x271EADB1u, 0x27A4BD8Au, 0x2482CD2Bu, 0x2438DD10u,
    0x25F6ED5Du, 0x254CFD66u, 0x281B0FAFu, 0x28A11F94u, 0x296F2FD9u, 0x29D53FE2u,
    0x2AF34F43u, 0x2A495F78u, 0x2B876F35u, 0x2B3D7F0Eu, 0x2DCB8E77u, 0x2D719E4Cu,
    0x2CBFAE01u, 0x2C05BE3Au, 0x2F23CE9Bu, 0x2F99DEA0u, 0x2E57EEEDu, 0x2EEDFED6u,
    0x1A7C05BFu, 0x1AC61584u, 0x1B0825C9u, 0x1BB235F2u, 0x18944553u, 0x182E5568u,
    0x19E06525u, 0x195A751Eu, 0x1FAC8467u, 0x1F16945Cu, 0x1ED8A411u, 0x1E62B42Au,
    0x1D44C48Bu, 0x1DFED4B0u, 0x1C30E4FDu, 0x1C8AF4C6u, 0x11DD060Fu, 0x11671634u,
    0x10A92679u, 0x10133642u, 0x133546E3u, 0x138F56D8u, 0x12416695u, 0x12FB76AEu,
    0x140D87D7u, 0x14B797ECu, 0x1579A7A1u, 0x15C3B79Au, 0x16E5C73Bu, 0x165FD700u,
    0x1791E74Du, 0x172BF776u, 0x0D3E02DFu, 0x0D8412E4u, 0x0C4A22A9u, 0x0CF03292u,
    0x0FD64233u, 0x0F6C5208u, 0x0EA26245u, 0x0E18727Eu, 0x08EE8307u, 0x0854933Cu,
    0x099AA371u, 0x0920B34Au, 0x0A06C3EBu, 0x0ABCD3D0u, 0x0B72E39Du, 0x0BC8F3A6u,
    0x069F016Fu, 0x06251154u, 0x07EB2119u, 0x07513122u, 0x04774183u, 0x04CD51B8u,
    0x050361F5u, 0x05B971CEu, 0x034F80B7u, 0x03F5908Cu, 0x023BA0C1u, 0x0281B0FAu,
    0x01A7C05Bu, 0x011DD060u, 0x00D3E02Du, 0x0069F016u,
};
inline uint32_t crcReplicaTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x151C20B9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE47F8BD9u; k = (k << 15) | (k >> 17); k *= 0x9EBE3491u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x198BE4C5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE47F8BD9u; t = (t << 15) | (t >> 17); t *= 0x9EBE3491u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryPacked { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class GlyphRegistryPacked {
public:
    HandleGlyphRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryPacked h) {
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

enum class InputModeFast : uint16_t {
    Sensor = 0,
    Active = 2,
    Visible = 8,
    Unique = 3,
    Awake = 9,
    Open = 5,
    Ordered = 12,
    Reliable = 7,
    Unreliable = 32,
    OneShot = 10,
    Streaming = 40,
    Sleeping = 44,
    Clean = 48,
    Resolved = 26,
    Dirty = 14,
    Acked = 15,
    Idle = 16,
    Trigger = 34,
    Corrected = 72,
    Lost = 76,
    Sequenced = 20,
    Dynamic = 84,
    Resident = 22,
    Retired = 46,
    Shared = 24
};
inline const char* toString(InputModeFast v) {
    switch (v) {
        case InputModeFast::Sensor: return "Sensor";
        case InputModeFast::Active: return "Active";
        case InputModeFast::Visible: return "Visible";
        case InputModeFast::Unique: return "Unique";
        case InputModeFast::Awake: return "Awake";
        case InputModeFast::Open: return "Open";
        case InputModeFast::Ordered: return "Ordered";
        case InputModeFast::Reliable: return "Reliable";
        case InputModeFast::Unreliable: return "Unreliable";
        case InputModeFast::OneShot: return "OneShot";
        case InputModeFast::Streaming: return "Streaming";
        case InputModeFast::Sleeping: return "Sleeping";
        case InputModeFast::Clean: return "Clean";
        case InputModeFast::Resolved: return "Resolved";
        case InputModeFast::Dirty: return "Dirty";
        case InputModeFast::Acked: return "Acked";
        case InputModeFast::Idle: return "Idle";
        case InputModeFast::Trigger: return "Trigger";
        case InputModeFast::Corrected: return "Corrected";
        case InputModeFast::Lost: return "Lost";
        case InputModeFast::Sequenced: return "Sequenced";
        case InputModeFast::Dynamic: return "Dynamic";
        case InputModeFast::Resident: return "Resident";
        case InputModeFast::Retired: return "Retired";
        case InputModeFast::Shared: return "Shared";
    }
    return "?";
}

enum class FrameMode : uint16_t {
    Ordered = 0,
    Authoritative = 2,
    Lost = 8,
    Locked = 3,
    Visible = 16,
    Interpolated = 20,
    Kinematic = 6,
    Dirty = 14,
    Idle = 9,
    Muted = 10,
    Clean = 11,
    Faded = 12,
    Dynamic = 24,
    Ducked = 52,
    Looping = 56,
    Streaming = 15,
    Sensor = 17,
    Active = 34,
    Retired = 18,
    Trigger = 19,
    Draining = 40
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Ordered: return "Ordered";
        case FrameMode::Authoritative: return "Authoritative";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Dirty: return "Dirty";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Active: return "Active";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Draining: return "Draining";
    }
    return "?";
}

// EpochRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryMt { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class EpochRegistryMt {
public:
    HandleEpochRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryMt h) {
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
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

enum class AnchorKindLinear : uint16_t {
    Dynamic = 0,
    Occluded = 1,
    Ordered = 8,
    None = 3,
    Reliable = 4,
    Pending = 5,
    Corrected = 24,
    Locked = 7,
    Staged = 9,
    Shared = 10,
    Open = 11,
    OneShot = 44,
    Clean = 25,
    Visible = 13,
    Streaming = 56,
    Looping = 15,
    Draining = 32,
    Evicted = 17
};
inline const char* toString(AnchorKindLinear v) {
    switch (v) {
        case AnchorKindLinear::Dynamic: return "Dynamic";
        case AnchorKindLinear::Occluded: return "Occluded";
        case AnchorKindLinear::Ordered: return "Ordered";
        case AnchorKindLinear::None: return "None";
        case AnchorKindLinear::Reliable: return "Reliable";
        case AnchorKindLinear::Pending: return "Pending";
        case AnchorKindLinear::Corrected: return "Corrected";
        case AnchorKindLinear::Locked: return "Locked";
        case AnchorKindLinear::Staged: return "Staged";
        case AnchorKindLinear::Shared: return "Shared";
        case AnchorKindLinear::Open: return "Open";
        case AnchorKindLinear::OneShot: return "OneShot";
        case AnchorKindLinear::Clean: return "Clean";
        case AnchorKindLinear::Visible: return "Visible";
        case AnchorKindLinear::Streaming: return "Streaming";
        case AnchorKindLinear::Looping: return "Looping";
        case AnchorKindLinear::Draining: return "Draining";
        case AnchorKindLinear::Evicted: return "Evicted";
    }
    return "?";
}

// IslandRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryMt { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class IslandRegistryMt {
public:
    HandleIslandRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryMt h) {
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

} // namespace ath::render
