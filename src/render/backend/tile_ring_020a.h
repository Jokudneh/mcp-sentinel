// src/render/backend/tile_ring_020a.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <atomic>
#include <new>
#include <algorithm>
#include <cstdlib>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <cstring>

namespace ath::render {

static constexpr const char* kBuild_020a = "41.30-beta";

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

// GlyphTable: reflected CRC table for polynomial 0x5F0DE94D.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x2CBCB79Bu, 0x59796F36u, 0x75C5D8ADu, 0x0CE90CF7u, 0x2055BB6Cu,
    0x559063C1u, 0x792CD45Au, 0x19D219EEu, 0x356EAE75u, 0x40AB76D8u, 0x6C17C143u,
    0x153B1519u, 0x3987A282u, 0x4C427A2Fu, 0x60FECDB4u, 0x33A433DCu, 0x1F188447u,
    0x6ADD5CEAu, 0x4661EB71u, 0x3F4D3F2Bu, 0x13F188B0u, 0x6634501Du, 0x4A88E786u,
    0x2A762A32u, 0x06CA9DA9u, 0x730F4504u, 0x5FB3F29Fu, 0x269F26C5u, 0x0A23915Eu,
    0x7FE649F3u, 0x535AFE68u, 0x674867B8u, 0x4BF4D023u, 0x3E31088Eu, 0x128DBF15u,
    0x6BA16B4Fu, 0x471DDCD4u, 0x32D80479u, 0x1E64B3E2u, 0x7E9A7E56u, 0x5226C9CDu,
    0x27E31160u, 0x0B5FA6FBu, 0x727372A1u, 0x5ECFC53Au, 0x2B0A1D97u, 0x07B6AA0Cu,
    0x54EC5464u, 0x7850E3FFu, 0x0D953B52u, 0x21298CC9u, 0x58055893u, 0x74B9EF08u,
    0x017C37A5u, 0x2DC0803Eu, 0x4D3E4D8Au, 0x6182FA11u, 0x144722BCu, 0x38FB9527u,
    0x41D7417Du, 0x6D6BF6E6u, 0x18AE2E4Bu, 0x341299D0u, 0x708B1DEBu, 0x5C37AA70u,
    0x29F272DDu, 0x054EC546u, 0x7C62111Cu, 0x50DEA687u, 0x251B7E2Au, 0x09A7C9B1u,
    0x69590405u, 0x45E5B39Eu, 0x30206B33u, 0x1C9CDCA8u, 0x65B008F2u, 0x490CBF69u,
    0x3CC967C4u, 0x1075D05Fu, 0x432F2E37u, 0x6F9399ACu, 0x1A564101u, 0x36EAF69Au,
    0x4FC622C0u, 0x637A955Bu, 0x16BF4DF6u, 0x3A03FA6Du, 0x5AFD37D9u, 0x76418042u,
    0x038458EFu, 0x2F38EF74u, 0x56143B2Eu, 0x7AA88CB5u, 0x0F6D5418u, 0x23D1E383u,
    0x17C37A53u, 0x3B7FCDC8u, 0x4EBA1565u, 0x6206A2FEu, 0x1B2A76A4u, 0x3796C13Fu,
    0x42531992u, 0x6EEFAE09u, 0x0E1163BDu, 0x22ADD426u, 0x57680C8Bu, 0x7BD4BB10u,
    0x02F86F4Au, 0x2E44D8D1u, 0x5B81007Cu, 0x773DB7E7u, 0x2467498Fu, 0x08DBFE14u,
    0x7D1E26B9u, 0x51A29122u, 0x288E4578u, 0x0432F2E3u, 0x71F72A4Eu, 0x5D4B9DD5u,
    0x3DB55061u, 0x1109E7FAu, 0x64CC3F57u, 0x487088CCu, 0x315C5C96u, 0x1DE0EB0Du,
    0x682533A0u, 0x4499843Bu, 0x5F0DE94Du, 0x73B15ED6u, 0x0674867Bu, 0x2AC831E0u,
    0x53E4E5BAu, 0x7F585221u, 0x0A9D8A8Cu, 0x26213D17u, 0x46DFF0A3u, 0x6A634738u,
    0x1FA69F95u, 0x331A280Eu, 0x4A36FC54u, 0x668A4BCFu, 0x134F9362u, 0x3FF324F9u,
    0x6CA9DA91u, 0x40156D0Au, 0x35D0B5A7u, 0x196C023Cu, 0x6040D666u, 0x4CFC61FDu,
    0x3939B950u, 0x15850ECBu, 0x757BC37Fu, 0x59C774E4u, 0x2C02AC49u, 0x00BE1BD2u,
    0x7992CF88u, 0x552E7813u, 0x20EBA0BEu, 0x0C571725u, 0x38458EF5u, 0x14F9396Eu,
    0x613CE1C3u, 0x4D805658u, 0x34AC8202u, 0x18103599u, 0x6DD5ED34u, 0x41695AAFu,
    0x2197971Bu, 0x0D2B2080u, 0x78EEF82Du, 0x54524FB6u, 0x2D7E9BECu, 0x01C22C77u,
    0x7407F4DAu, 0x58BB4341u, 0x0BE1BD29u, 0x275D0AB2u, 0x5298D21Fu, 0x7E246584u,
    0x0708B1DEu, 0x2BB40645u, 0x5E71DEE8u, 0x72CD6973u, 0x1233A4C7u, 0x3E8F135Cu,
    0x4B4ACBF1u, 0x67F67C6Au, 0x1EDAA830u, 0x32661FABu, 0x47A3C706u, 0x6B1F709Du,
    0x2F86F4A6u, 0x033A433Du, 0x76FF9B90u, 0x5A432C0Bu, 0x236FF851u, 0x0FD34FCAu,
    0x7A169767u, 0x56AA20FCu, 0x3654ED48u, 0x1AE85AD3u, 0x6F2D827Eu, 0x439135E5u,
    0x3ABDE1BFu, 0x16015624u, 0x63C48E89u, 0x4F783912u, 0x1C22C77Au, 0x309E70E1u,
    0x455BA84Cu, 0x69E71FD7u, 0x10CBCB8Du, 0x3C777C16u, 0x49B2A4BBu, 0x650E1320u,
    0x05F0DE94u, 0x294C690Fu, 0x5C89B1A2u, 0x70350639u, 0x0919D263u, 0x25A565F8u,
    0x5060BD55u, 0x7CDC0ACEu, 0x48CE931Eu, 0x64722485u, 0x11B7FC28u, 0x3D0B4BB3u,
    0x44279FE9u, 0x689B2872u, 0x1D5EF0DFu, 0x31E24744u, 0x511C8AF0u, 0x7DA03D6Bu,
    0x0865E5C6u, 0x24D9525Du, 0x5DF58607u, 0x7149319Cu, 0x048CE931u, 0x28305EAAu,
    0x7B6AA0C2u, 0x57D61759u, 0x2213CFF4u, 0x0EAF786Fu, 0x7783AC35u, 0x5B3F1BAEu,
    0x2EFAC303u, 0x02467498u, 0x62B8B92Cu, 0x4E040EB7u, 0x3BC1D61Au, 0x177D6181u,
    0x6E51B5DBu, 0x42ED0240u, 0x3728DAEDu, 0x1B946D76u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x3C5EF13Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3A7B8625u; k = (k << 14) | (k >> 18); k *= 0x37BA4A0Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD9FFEB14u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3A7B8625u; t = (t << 14) | (t >> 18); t *= 0x37BA4A0Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryLocal { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SlotRegistryLocal {
public:
    HandleSlotRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryLocal h) {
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

// PacketVecDense: 3-component vector helpers.
struct PacketVecDense { float x, y, z; };
inline PacketVecDense operator+(PacketVecDense a, PacketVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecDense operator-(PacketVecDense a, PacketVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecDense operator*(PacketVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecDense a, PacketVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecDense cross(PacketVecDense a, PacketVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecDense a) { return std::sqrt(dot(a, a)); }
inline PacketVecDense normalize(PacketVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecDense{0, 0, 0}; }
inline PacketVecDense lerp(PacketVecDense a, PacketVecDense b, float t) { return a + (b - a) * t; }

// CellVecOrdered: 3-component vector helpers.
struct CellVecOrdered { float x, y, z; };
inline CellVecOrdered operator+(CellVecOrdered a, CellVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecOrdered operator-(CellVecOrdered a, CellVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecOrdered operator*(CellVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecOrdered a, CellVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecOrdered cross(CellVecOrdered a, CellVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CellVecOrdered normalize(CellVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecOrdered{0, 0, 0}; }
inline CellVecOrdered lerp(CellVecOrdered a, CellVecOrdered b, float t) { return a + (b - a) * t; }

// PacketVecShared: 3-component vector helpers.
struct PacketVecShared { float x, y, z; };
inline PacketVecShared operator+(PacketVecShared a, PacketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecShared operator-(PacketVecShared a, PacketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecShared operator*(PacketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecShared a, PacketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecShared cross(PacketVecShared a, PacketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecShared a) { return std::sqrt(dot(a, a)); }
inline PacketVecShared normalize(PacketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecShared{0, 0, 0}; }
inline PacketVecShared lerp(PacketVecShared a, PacketVecShared b, float t) { return a + (b - a) * t; }

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

enum class NodeKind : uint16_t {
    Open = 0,
    Resident = 4,
    Reliable = 5,
    Authoritative = 12,
    Retired = 6,
    Static = 20,
    Sleeping = 24,
    None = 28,
    Streaming = 32,
    Lost = 9,
    Pending = 10,
    Sequenced = 22,
    Faded = 48,
    Ducked = 52,
    Occluded = 56,
    Predicted = 30,
    Visible = 16,
    Sensor = 17
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Open: return "Open";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Reliable: return "Reliable";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Retired: return "Retired";
        case NodeKind::Static: return "Static";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::None: return "None";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Lost: return "Lost";
        case NodeKind::Pending: return "Pending";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Ducked: return "Ducked";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Predicted: return "Predicted";
        case NodeKind::Visible: return "Visible";
        case NodeKind::Sensor: return "Sensor";
    }
    return "?";
}

} // namespace ath::render
