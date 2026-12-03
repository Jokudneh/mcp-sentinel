// src/render/shaders/epoch_tree_03ac.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstdlib>
#include <new>
#include <array>
#include <atomic>
#include <functional>
#include <cstdint>
#include <vector>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_03ac = "41.30-beta";

// LaneTable: reflected CRC table for polynomial 0x91C45615.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x31A32403u, 0x63464806u, 0x52E56C05u, 0xC68C900Cu, 0xF72FB40Fu,
    0xA5CAD80Au, 0x9469FC09u, 0xAE918C33u, 0x9F32A830u, 0xCDD7C435u, 0xFC74E036u,
    0x681D1C3Fu, 0x59BE383Cu, 0x0B5B5439u, 0x3AF8703Au, 0x7EABB44Du, 0x4F08904Eu,
    0x1DEDFC4Bu, 0x2C4ED848u, 0xB8272441u, 0x89840042u, 0xDB616C47u, 0xEAC24844u,
    0xD03A387Eu, 0xE1991C7Du, 0xB37C7078u, 0x82DF547Bu, 0x16B6A872u, 0x27158C71u,
    0x75F0E074u, 0x4453C477u, 0xFD57689Au, 0xCCF44C99u, 0x9E11209Cu, 0xAFB2049Fu,
    0x3BDBF896u, 0x0A78DC95u, 0x589DB090u, 0x693E9493u, 0x53C6E4A9u, 0x6265C0AAu,
    0x3080ACAFu, 0x012388ACu, 0x954A74A5u, 0xA4E950A6u, 0xF60C3CA3u, 0xC7AF18A0u,
    0x83FCDCD7u, 0xB25FF8D4u, 0xE0BA94D1u, 0xD119B0D2u, 0x45704CDBu, 0x74D368D8u,
    0x263604DDu, 0x179520DEu, 0x2D6D50E4u, 0x1CCE74E7u, 0x4E2B18E2u, 0x7F883CE1u,
    0xEBE1C0E8u, 0xDA42E4EBu, 0x88A788EEu, 0xB904ACEDu, 0xD9267D1Fu, 0xE885591Cu,
    0xBA603519u, 0x8BC3111Au, 0x1FAAED13u, 0x2E09C910u, 0x7CECA515u, 0x4D4F8116u,
    0x77B7F12Cu, 0x4614D52Fu, 0x14F1B92Au, 0x25529D29u, 0xB13B6120u, 0x80984523u,
    0xD27D2926u, 0xE3DE0D25u, 0xA78DC952u, 0x962EED51u, 0xC4CB8154u, 0xF568A557u,
    0x6101595Eu, 0x50A27D5Du, 0x02471158u, 0x33E4355Bu, 0x091C4561u, 0x38BF6162u,
    0x6A5A0D67u, 0x5BF92964u, 0xCF90D56Du, 0xFE33F16Eu, 0xACD69D6Bu, 0x9D75B968u,
    0x24711585u, 0x15D23186u, 0x47375D83u, 0x76947980u, 0xE2FD8589u, 0xD35EA18Au,
    0x81BBCD8Fu, 0xB018E98Cu, 0x8AE099B6u, 0xBB43BDB5u, 0xE9A6D1B0u, 0xD805F5B3u,
    0x4C6C09BAu, 0x7DCF2DB9u, 0x2F2A41BCu, 0x1E8965BFu, 0x5ADAA1C8u, 0x6B7985CBu,
    0x399CE9CEu, 0x083FCDCDu, 0x9C5631C4u, 0xADF515C7u, 0xFF1079C2u, 0xCEB35DC1u,
    0xF44B2DFBu, 0xC5E809F8u, 0x970D65FDu, 0xA6AE41FEu, 0x32C7BDF7u, 0x036499F4u,
    0x5181F5F1u, 0x6022D1F2u, 0x91C45615u, 0xA0677216u, 0xF2821E13u, 0xC3213A10u,
    0x5748C619u, 0x66EBE21Au, 0x340E8E1Fu, 0x05ADAA1Cu, 0x3F55DA26u, 0x0EF6FE25u,
    0x5C139220u, 0x6DB0B623u, 0xF9D94A2Au, 0xC87A6E29u, 0x9A9F022Cu, 0xAB3C262Fu,
    0xEF6FE258u, 0xDECCC65Bu, 0x8C29AA5Eu, 0xBD8A8E5Du, 0x29E37254u, 0x18405657u,
    0x4AA53A52u, 0x7B061E51u, 0x41FE6E6Bu, 0x705D4A68u, 0x22B8266Du, 0x131B026Eu,
    0x8772FE67u, 0xB6D1DA64u, 0xE434B661u, 0xD5979262u, 0x6C933E8Fu, 0x5D301A8Cu,
    0x0FD57689u, 0x3E76528Au, 0xAA1FAE83u, 0x9BBC8A80u, 0xC959E685u, 0xF8FAC286u,
    0xC202B2BCu, 0xF3A196BFu, 0xA144FABAu, 0x90E7DEB9u, 0x048E22B0u, 0x352D06B3u,
    0x67C86AB6u, 0x566B4EB5u, 0x12388AC2u, 0x239BAEC1u, 0x717EC2C4u, 0x40DDE6C7u,
    0xD4B41ACEu, 0xE5173ECDu, 0xB7F252C8u, 0x865176CBu, 0xBCA906F1u, 0x8D0A22F2u,
    0xDFEF4EF7u, 0xEE4C6AF4u, 0x7A2596FDu, 0x4B86B2FEu, 0x1963DEFBu, 0x28C0FAF8u,
    0x48E22B0Au, 0x79410F09u, 0x2BA4630Cu, 0x1A07470Fu, 0x8E6EBB06u, 0xBFCD9F05u,
    0xED28F300u, 0xDC8BD703u, 0xE673A739u, 0xD7D0833Au, 0x8535EF3Fu, 0xB496CB3Cu,
    0x20FF3735u, 0x115C1336u, 0x43B97F33u, 0x721A5B30u, 0x36499F47u, 0x07EABB44u,
    0x550FD741u, 0x64ACF342u, 0xF0C50F4Bu, 0xC1662B48u, 0x9383474Du, 0xA220634Eu,
    0x98D81374u, 0xA97B3777u, 0xFB9E5B72u, 0xCA3D7F71u, 0x5E548378u, 0x6FF7A77Bu,
    0x3D12CB7Eu, 0x0CB1EF7Du, 0xB5B54390u, 0x84166793u, 0xD6F30B96u, 0xE7502F95u,
    0x7339D39Cu, 0x429AF79Fu, 0x107F9B9Au, 0x21DCBF99u, 0x1B24CFA3u, 0x2A87EBA0u,
    0x786287A5u, 0x49C1A3A6u, 0xDDA85FAFu, 0xEC0B7BACu, 0xBEEE17A9u, 0x8F4D33AAu,
    0xCB1EF7DDu, 0xFABDD3DEu, 0xA858BFDBu, 0x99FB9BD8u, 0x0D9267D1u, 0x3C3143D2u,
    0x6ED42FD7u, 0x5F770BD4u, 0x658F7BEEu, 0x542C5FEDu, 0x06C933E8u, 0x376A17EBu,
    0xA303EBE2u, 0x92A0CFE1u, 0xC045A3E4u, 0xF1E687E7u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TileModeEx : uint16_t {
    Ducked = 0,
    Interpolated = 1,
    Kinematic = 4,
    Resident = 12,
    Muted = 8,
    Locked = 10,
    Ordered = 6,
    Evicted = 7,
    Queued = 16,
    Static = 9,
    Staged = 40,
    OneShot = 11,
    Predicted = 48,
    Faded = 26,
    Looping = 14,
    Sequenced = 30,
    Unreliable = 32,
    Draining = 17,
    Idle = 18,
    Awake = 19,
    Occluded = 80,
    Clean = 21,
    None = 88,
    Trigger = 92,
    Corrected = 49,
    Sensor = 50,
    Visible = 104,
    Dirty = 108,
    Dynamic = 112,
    Lost = 29,
    Streaming = 120,
    Culled = 62,
    Ready = 64
};
inline const char* toString(TileModeEx v) {
    switch (v) {
        case TileModeEx::Ducked: return "Ducked";
        case TileModeEx::Interpolated: return "Interpolated";
        case TileModeEx::Kinematic: return "Kinematic";
        case TileModeEx::Resident: return "Resident";
        case TileModeEx::Muted: return "Muted";
        case TileModeEx::Locked: return "Locked";
        case TileModeEx::Ordered: return "Ordered";
        case TileModeEx::Evicted: return "Evicted";
        case TileModeEx::Queued: return "Queued";
        case TileModeEx::Static: return "Static";
        case TileModeEx::Staged: return "Staged";
        case TileModeEx::OneShot: return "OneShot";
        case TileModeEx::Predicted: return "Predicted";
        case TileModeEx::Faded: return "Faded";
        case TileModeEx::Looping: return "Looping";
        case TileModeEx::Sequenced: return "Sequenced";
        case TileModeEx::Unreliable: return "Unreliable";
        case TileModeEx::Draining: return "Draining";
        case TileModeEx::Idle: return "Idle";
        case TileModeEx::Awake: return "Awake";
        case TileModeEx::Occluded: return "Occluded";
        case TileModeEx::Clean: return "Clean";
        case TileModeEx::None: return "None";
        case TileModeEx::Trigger: return "Trigger";
        case TileModeEx::Corrected: return "Corrected";
        case TileModeEx::Sensor: return "Sensor";
        case TileModeEx::Visible: return "Visible";
        case TileModeEx::Dirty: return "Dirty";
        case TileModeEx::Dynamic: return "Dynamic";
        case TileModeEx::Lost: return "Lost";
        case TileModeEx::Streaming: return "Streaming";
        case TileModeEx::Culled: return "Culled";
        case TileModeEx::Ready: return "Ready";
    }
    return "?";
}

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

enum class VoiceMode : uint16_t {
    Sequenced = 0,
    Evicted = 1,
    Authoritative = 2,
    Unique = 3,
    Resolved = 8,
    Acked = 5,
    Active = 6,
    Kinematic = 7,
    Trigger = 9,
    Pending = 36,
    Retired = 40,
    Unreliable = 22,
    Idle = 12,
    Corrected = 13,
    Open = 28,
    None = 30,
    Predicted = 32,
    Ready = 17,
    Late = 18,
    Queued = 76,
    Faded = 80,
    Clean = 84
};
inline const char* toString(VoiceMode v) {
    switch (v) {
        case VoiceMode::Sequenced: return "Sequenced";
        case VoiceMode::Evicted: return "Evicted";
        case VoiceMode::Authoritative: return "Authoritative";
        case VoiceMode::Unique: return "Unique";
        case VoiceMode::Resolved: return "Resolved";
        case VoiceMode::Acked: return "Acked";
        case VoiceMode::Active: return "Active";
        case VoiceMode::Kinematic: return "Kinematic";
        case VoiceMode::Trigger: return "Trigger";
        case VoiceMode::Pending: return "Pending";
        case VoiceMode::Retired: return "Retired";
        case VoiceMode::Unreliable: return "Unreliable";
        case VoiceMode::Idle: return "Idle";
        case VoiceMode::Corrected: return "Corrected";
        case VoiceMode::Open: return "Open";
        case VoiceMode::None: return "None";
        case VoiceMode::Predicted: return "Predicted";
        case VoiceMode::Ready: return "Ready";
        case VoiceMode::Late: return "Late";
        case VoiceMode::Queued: return "Queued";
        case VoiceMode::Faded: return "Faded";
        case VoiceMode::Clean: return "Clean";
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

// AnchorRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryDense { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class AnchorRegistryDense {
public:
    HandleAnchorRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryDense h) {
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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class HandleModeOrdered : uint16_t {
    Ready = 0,
    Acked = 1,
    Streaming = 8,
    Occluded = 12,
    Resident = 4,
    Shared = 10,
    None = 6,
    Faded = 28,
    Kinematic = 32,
    Corrected = 9,
    Retired = 40,
    Awake = 44,
    Stalled = 13,
    Open = 26
};
inline const char* toString(HandleModeOrdered v) {
    switch (v) {
        case HandleModeOrdered::Ready: return "Ready";
        case HandleModeOrdered::Acked: return "Acked";
        case HandleModeOrdered::Streaming: return "Streaming";
        case HandleModeOrdered::Occluded: return "Occluded";
        case HandleModeOrdered::Resident: return "Resident";
        case HandleModeOrdered::Shared: return "Shared";
        case HandleModeOrdered::None: return "None";
        case HandleModeOrdered::Faded: return "Faded";
        case HandleModeOrdered::Kinematic: return "Kinematic";
        case HandleModeOrdered::Corrected: return "Corrected";
        case HandleModeOrdered::Retired: return "Retired";
        case HandleModeOrdered::Awake: return "Awake";
        case HandleModeOrdered::Stalled: return "Stalled";
        case HandleModeOrdered::Open: return "Open";
    }
    return "?";
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// SocketTableOrdered: reflected CRC table for polynomial 0xB20A3B9D.
static const uint32_t kSocketTableOrdered[256] = {
    0x00000000u, 0x73BBFE6Cu, 0xE777FCD8u, 0x94CC02B4u, 0xAAFB8E8Bu, 0xD94070E7u,
    0x4D8C7253u, 0x3E378C3Fu, 0x31E36A2Du, 0x42589441u, 0xD69496F5u, 0xA52F6899u,
    0x9B18E4A6u, 0xE8A31ACAu, 0x7C6F187Eu, 0x0FD4E612u, 0x63C6D45Au, 0x107D2A36u,
    0x84B12882u, 0xF70AD6EEu, 0xC93D5AD1u, 0xBA86A4BDu, 0x2E4AA609u, 0x5DF15865u,
    0x5225BE77u, 0x219E401Bu, 0xB55242AFu, 0xC6E9BCC3u, 0xF8DE30FCu, 0x8B65CE90u,
    0x1FA9CC24u, 0x6C123248u, 0xC78DA8B4u, 0xB43656D8u, 0x20FA546Cu, 0x5341AA00u,
    0x6D76263Fu, 0x1ECDD853u, 0x8A01DAE7u, 0xF9BA248Bu, 0xF66EC299u, 0x85D53CF5u,
    0x11193E41u, 0x62A2C02Du, 0x5C954C12u, 0x2F2EB27Eu, 0xBBE2B0CAu, 0xC8594EA6u,
    0xA44B7CEEu, 0xD7F08282u, 0x433C8036u, 0x30877E5Au, 0x0EB0F265u, 0x7D0B0C09u,
    0xE9C70EBDu, 0x9A7CF0D1u, 0x95A816C3u, 0xE613E8AFu, 0x72DFEA1Bu, 0x01641477u,
    0x3F539848u, 0x4CE86624u, 0xD8246490u, 0xAB9F9AFCu, 0xEB0F2653u, 0x98B4D83Fu,
    0x0C78DA8Bu, 0x7FC324E7u, 0x41F4A8D8u, 0x324F56B4u, 0xA6835400u, 0xD538AA6Cu,
    0xDAEC4C7Eu, 0xA957B212u, 0x3D9BB0A6u, 0x4E204ECAu, 0x7017C2F5u, 0x03AC3C99u,
    0x97603E2Du, 0xE4DBC041u, 0x88C9F209u, 0xFB720C65u, 0x6FBE0ED1u, 0x1C05F0BDu,
    0x22327C82u, 0x518982EEu, 0xC545805Au, 0xB6FE7E36u, 0xB92A9824u, 0xCA916648u,
    0x5E5D64FCu, 0x2DE69A90u, 0x13D116AFu, 0x606AE8C3u, 0xF4A6EA77u, 0x871D141Bu,
    0x2C828EE7u, 0x5F39708Bu, 0xCBF5723Fu, 0xB84E8C53u, 0x8679006Cu, 0xF5C2FE00u,
    0x610EFCB4u, 0x12B502D8u, 0x1D61E4CAu, 0x6EDA1AA6u, 0xFA161812u, 0x89ADE67Eu,
    0xB79A6A41u, 0xC421942Du, 0x50ED9699u, 0x235668F5u, 0x4F445ABDu, 0x3CFFA4D1u,
    0xA833A665u, 0xDB885809u, 0xE5BFD436u, 0x96042A5Au, 0x02C828EEu, 0x7173D682u,
    0x7EA73090u, 0x0D1CCEFCu, 0x99D0CC48u, 0xEA6B3224u, 0xD45CBE1Bu, 0xA7E74077u,
    0x332B42C3u, 0x4090BCAFu, 0xB20A3B9Du, 0xC1B1C5F1u, 0x557DC745u, 0x26C63929u,
    0x18F1B516u, 0x6B4A4B7Au, 0xFF8649CEu, 0x8C3DB7A2u, 0x83E951B0u, 0xF052AFDCu,
    0x649EAD68u, 0x17255304u, 0x2912DF3Bu, 0x5AA92157u, 0xCE6523E3u, 0xBDDEDD8Fu,
    0xD1CCEFC7u, 0xA27711ABu, 0x36BB131Fu, 0x4500ED73u, 0x7B37614Cu, 0x088C9F20u,
    0x9C409D94u, 0xEFFB63F8u, 0xE02F85EAu, 0x93947B86u, 0x07587932u, 0x74E3875Eu,
    0x4AD40B61u, 0x396FF50Du, 0xADA3F7B9u, 0xDE1809D5u, 0x75879329u, 0x063C6D45u,
    0x92F06FF1u, 0xE14B919Du, 0xDF7C1DA2u, 0xACC7E3CEu, 0x380BE17Au, 0x4BB01F16u,
    0x4464F904u, 0x37DF0768u, 0xA31305DCu, 0xD0A8FBB0u, 0xEE9F778Fu, 0x9D2489E3u,
    0x09E88B57u, 0x7A53753Bu, 0x16414773u, 0x65FAB91Fu, 0xF136BBABu, 0x828D45C7u,
    0xBCBAC9F8u, 0xCF013794u, 0x5BCD3520u, 0x2876CB4Cu, 0x27A22D5Eu, 0x5419D332u,
    0xC0D5D186u, 0xB36E2FEAu, 0x8D59A3D5u, 0xFEE25DB9u, 0x6A2E5F0Du, 0x1995A161u,
    0x59051DCEu, 0x2ABEE3A2u, 0xBE72E116u, 0xCDC91F7Au, 0xF3FE9345u, 0x80456D29u,
    0x14896F9Du, 0x673291F1u, 0x68E677E3u, 0x1B5D898Fu, 0x8F918B3Bu, 0xFC2A7557u,
    0xC21DF968u, 0xB1A60704u, 0x256A05B0u, 0x56D1FBDCu, 0x3AC3C994u, 0x497837F8u,
    0xDDB4354Cu, 0xAE0FCB20u, 0x9038471Fu, 0xE383B973u, 0x774FBBC7u, 0x04F445ABu,
    0x0B20A3B9u, 0x789B5DD5u, 0xEC575F61u, 0x9FECA10Du, 0xA1DB2D32u, 0xD260D35Eu,
    0x46ACD1EAu, 0x35172F86u, 0x9E88B57Au, 0xED334B16u, 0x79FF49A2u, 0x0A44B7CEu,
    0x34733BF1u, 0x47C8C59Du, 0xD304C729u, 0xA0BF3945u, 0xAF6BDF57u, 0xDCD0213Bu,
    0x481C238Fu, 0x3BA7DDE3u, 0x059051DCu, 0x762BAFB0u, 0xE2E7AD04u, 0x915C5368u,
    0xFD4E6120u, 0x8EF59F4Cu, 0x1A399DF8u, 0x69826394u, 0x57B5EFABu, 0x240E11C7u,
    0xB0C21373u, 0xC379ED1Fu, 0xCCAD0B0Du, 0xBF16F561u, 0x2BDAF7D5u, 0x586109B9u,
    0x66568586u, 0x15ED7BEAu, 0x8121795Eu, 0xF29A8732u,
};
inline uint32_t crcSocketTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactVecOrdered: 3-component vector helpers.
struct ContactVecOrdered { float x, y, z; };
inline ContactVecOrdered operator+(ContactVecOrdered a, ContactVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecOrdered operator-(ContactVecOrdered a, ContactVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecOrdered operator*(ContactVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecOrdered a, ContactVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecOrdered cross(ContactVecOrdered a, ContactVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ContactVecOrdered normalize(ContactVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecOrdered{0, 0, 0}; }
inline ContactVecOrdered lerp(ContactVecOrdered a, ContactVecOrdered b, float t) { return a + (b - a) * t; }

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

// GlyphRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryDense { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class GlyphRegistryDense {
public:
    HandleGlyphRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryDense h) {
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

// ReplicaTable: reflected CRC table for polynomial 0xB6CB7433.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x33B1BFF1u, 0x67637FE2u, 0x54D2C013u, 0xCEC6FFC4u, 0xFD774035u,
    0xA9A58026u, 0x9A143FD7u, 0xF01B17EFu, 0xC3AAA81Eu, 0x9778680Du, 0xA4C9D7FCu,
    0x3EDDE82Bu, 0x0D6C57DAu, 0x59BE97C9u, 0x6A0F2838u, 0x8DA0C7B9u, 0xBE117848u,
    0xEAC3B85Bu, 0xD97207AAu, 0x4366387Du, 0x70D7878Cu, 0x2405479Fu, 0x17B4F86Eu,
    0x7DBBD056u, 0x4E0A6FA7u, 0x1AD8AFB4u, 0x29691045u, 0xB37D2F92u, 0x80CC9063u,
    0xD41E5070u, 0xE7AFEF81u, 0x76D76715u, 0x4566D8E4u, 0x11B418F7u, 0x2205A706u,
    0xB81198D1u, 0x8BA02720u, 0xDF72E733u, 0xECC358C2u, 0x86CC70FAu, 0xB57DCF0Bu,
    0xE1AF0F18u, 0xD21EB0E9u, 0x480A8F3Eu, 0x7BBB30CFu, 0x2F69F0DCu, 0x1CD84F2Du,
    0xFB77A0ACu, 0xC8C61F5Du, 0x9C14DF4Eu, 0xAFA560BFu, 0x35B15F68u, 0x0600E099u,
    0x52D2208Au, 0x61639F7Bu, 0x0B6CB743u, 0x38DD08B2u, 0x6C0FC8A1u, 0x5FBE7750u,
    0xC5AA4887u, 0xF61BF776u, 0xA2C93765u, 0x91788894u, 0xEDAECE2Au, 0xDE1F71DBu,
    0x8ACDB1C8u, 0xB97C0E39u, 0x236831EEu, 0x10D98E1Fu, 0x440B4E0Cu, 0x77BAF1FDu,
    0x1DB5D9C5u, 0x2E046634u, 0x7AD6A627u, 0x496719D6u, 0xD3732601u, 0xE0C299F0u,
    0xB41059E3u, 0x87A1E612u, 0x600E0993u, 0x53BFB662u, 0x076D7671u, 0x34DCC980u,
    0xAEC8F657u, 0x9D7949A6u, 0xC9AB89B5u, 0xFA1A3644u, 0x90151E7Cu, 0xA3A4A18Du,
    0xF776619Eu, 0xC4C7DE6Fu, 0x5ED3E1B8u, 0x6D625E49u, 0x39B09E5Au, 0x0A0121ABu,
    0x9B79A93Fu, 0xA8C816CEu, 0xFC1AD6DDu, 0xCFAB692Cu, 0x55BF56FBu, 0x660EE90Au,
    0x32DC2919u, 0x016D96E8u, 0x6B62BED0u, 0x58D30121u, 0x0C01C132u, 0x3FB07EC3u,
    0xA5A44114u, 0x9615FEE5u, 0xC2C73EF6u, 0xF1768107u, 0x16D96E86u, 0x2568D177u,
    0x71BA1164u, 0x420BAE95u, 0xD81F9142u, 0xEBAE2EB3u, 0xBF7CEEA0u, 0x8CCD5151u,
    0xE6C27969u, 0xD573C698u, 0x81A1068Bu, 0xB210B97Au, 0x280486ADu, 0x1BB5395Cu,
    0x4F67F94Fu, 0x7CD646BEu, 0xB6CB7433u, 0x857ACBC2u, 0xD1A80BD1u, 0xE219B420u,
    0x780D8BF7u, 0x4BBC3406u, 0x1F6EF415u, 0x2CDF4BE4u, 0x46D063DCu, 0x7561DC2Du,
    0x21B31C3Eu, 0x1202A3CFu, 0x88169C18u, 0xBBA723E9u, 0xEF75E3FAu, 0xDCC45C0Bu,
    0x3B6BB38Au, 0x08DA0C7Bu, 0x5C08CC68u, 0x6FB97399u, 0xF5AD4C4Eu, 0xC61CF3BFu,
    0x92CE33ACu, 0xA17F8C5Du, 0xCB70A465u, 0xF8C11B94u, 0xAC13DB87u, 0x9FA26476u,
    0x05B65BA1u, 0x3607E450u, 0x62D52443u, 0x51649BB2u, 0xC01C1326u, 0xF3ADACD7u,
    0xA77F6CC4u, 0x94CED335u, 0x0EDAECE2u, 0x3D6B5313u, 0x69B99300u, 0x5A082CF1u,
    0x300704C9u, 0x03B6BB38u, 0x57647B2Bu, 0x64D5C4DAu, 0xFEC1FB0Du, 0xCD7044FCu,
    0x99A284EFu, 0xAA133B1Eu, 0x4DBCD49Fu, 0x7E0D6B6Eu, 0x2ADFAB7Du, 0x196E148Cu,
    0x837A2B5Bu, 0xB0CB94AAu, 0xE41954B9u, 0xD7A8EB48u, 0xBDA7C370u, 0x8E167C81u,
    0xDAC4BC92u, 0xE9750363u, 0x73613CB4u, 0x40D08345u, 0x14024356u, 0x27B3FCA7u,
    0x5B65BA19u, 0x68D405E8u, 0x3C06C5FBu, 0x0FB77A0Au, 0x95A345DDu, 0xA612FA2Cu,
    0xF2C03A3Fu, 0xC17185CEu, 0xAB7EADF6u, 0x98CF1207u, 0xCC1DD214u, 0xFFAC6DE5u,
    0x65B85232u, 0x5609EDC3u, 0x02DB2DD0u, 0x316A9221u, 0xD6C57DA0u, 0xE574C251u,
    0xB1A60242u, 0x8217BDB3u, 0x18038264u, 0x2BB23D95u, 0x7F60FD86u, 0x4CD14277u,
    0x26DE6A4Fu, 0x156FD5BEu, 0x41BD15ADu, 0x720CAA5Cu, 0xE818958Bu, 0xDBA92A7Au,
    0x8F7BEA69u, 0xBCCA5598u, 0x2DB2DD0Cu, 0x1E0362FDu, 0x4AD1A2EEu, 0x79601D1Fu,
    0xE37422C8u, 0xD0C59D39u, 0x84175D2Au, 0xB7A6E2DBu, 0xDDA9CAE3u, 0xEE187512u,
    0xBACAB501u, 0x897B0AF0u, 0x136F3527u, 0x20DE8AD6u, 0x740C4AC5u, 0x47BDF534u,
    0xA0121AB5u, 0x93A3A544u, 0xC7716557u, 0xF4C0DAA6u, 0x6ED4E571u, 0x5D655A80u,
    0x09B79A93u, 0x3A062562u, 0x50090D5Au, 0x63B8B2ABu, 0x376A72B8u, 0x04DBCD49u,
    0x9ECFF29Eu, 0xAD7E4D6Fu, 0xF9AC8D7Cu, 0xCA1D328Du,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryFast { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ShardRegistryFast {
public:
    HandleShardRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryFast h) {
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

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x3B7D3B04u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEE29C3DFu; k = (k << 14) | (k >> 18); k *= 0x84BEA695u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD773249Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEE29C3DFu; t = (t << 14) | (t >> 18); t *= 0x84BEA695u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMixStable(const void* data, size_t n, uint32_t seed = 0x391770CEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6FAF4055u; k = (k << 11) | (k >> 21); k *= 0xE805169Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x00F31B33u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6FAF4055u; t = (t << 11) | (t >> 21); t *= 0xE805169Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class PacketSinkOrdered {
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

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x86D5BC87u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x05BB2501u; k = (k << 13) | (k >> 19); k *= 0x5B49CBB1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x2F18AB9Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x05BB2501u; t = (t << 13) | (t >> 19); t *= 0x5B49CBB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeTable: reflected CRC table for polynomial 0x0345E195.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x00A8771Eu, 0x0150EE3Cu, 0x01F89922u, 0x02A1DC78u, 0x0209AB66u,
    0x03F13244u, 0x0359455Au, 0x03C87BDBu, 0x03600CC5u, 0x029895E7u, 0x0230E2F9u,
    0x0169A7A3u, 0x01C1D0BDu, 0x0039499Fu, 0x00913E81u, 0x011B349Du, 0x01B34383u,
    0x004BDAA1u, 0x00E3ADBFu, 0x03BAE8E5u, 0x03129FFBu, 0x02EA06D9u, 0x024271C7u,
    0x02D34F46u, 0x027B3858u, 0x0383A17Au, 0x032BD664u, 0x0072933Eu, 0x00DAE420u,
    0x01227D02u, 0x018A0A1Cu, 0x0236693Au, 0x029E1E24u, 0x03668706u, 0x03CEF018u,
    0x0097B542u, 0x003FC25Cu, 0x01C75B7Eu, 0x016F2C60u, 0x01FE12E1u, 0x015665FFu,
    0x00AEFCDDu, 0x00068BC3u, 0x035FCE99u, 0x03F7B987u, 0x020F20A5u, 0x02A757BBu,
    0x032D5DA7u, 0x03852AB9u, 0x027DB39Bu, 0x02D5C485u, 0x018C81DFu, 0x0124F6C1u,
    0x00DC6FE3u, 0x007418FDu, 0x00E5267Cu, 0x004D5162u, 0x01B5C840u, 0x011DBF5Eu,
    0x0244FA04u, 0x02EC8D1Au, 0x03141438u, 0x03BC6326u, 0x02E7115Fu, 0x024F6641u,
    0x03B7FF63u, 0x031F887Du, 0x0046CD27u, 0x00EEBA39u, 0x0116231Bu, 0x01BE5405u,
    0x012F6A84u, 0x01871D9Au, 0x007F84B8u, 0x00D7F3A6u, 0x038EB6FCu, 0x0326C1E2u,
    0x02DE58C0u, 0x02762FDEu, 0x03FC25C2u, 0x035452DCu, 0x02ACCBFEu, 0x0204BCE0u,
    0x015DF9BAu, 0x01F58EA4u, 0x000D1786u, 0x00A56098u, 0x00345E19u, 0x009C2907u,
    0x0164B025u, 0x01CCC73Bu, 0x02958261u, 0x023DF57Fu, 0x03C56C5Du, 0x036D1B43u,
    0x00D17865u, 0x00790F7Bu, 0x01819659u, 0x0129E147u, 0x0270A41Du, 0x02D8D303u,
    0x03204A21u, 0x03883D3Fu, 0x031903BEu, 0x03B174A0u, 0x0249ED82u, 0x02E19A9Cu,
    0x01B8DFC6u, 0x0110A8D8u, 0x00E831FAu, 0x004046E4u, 0x01CA4CF8u, 0x01623BE6u,
    0x009AA2C4u, 0x0032D5DAu, 0x036B9080u, 0x03C3E79Eu, 0x023B7EBCu, 0x029309A2u,
    0x02023723u, 0x02AA403Du, 0x0352D91Fu, 0x03FAAE01u, 0x00A3EB5Bu, 0x000B9C45u,
    0x01F30567u, 0x015B7279u, 0x0345E195u, 0x03ED968Bu, 0x02150FA9u, 0x02BD78B7u,
    0x01E43DEDu, 0x014C4AF3u, 0x00B4D3D1u, 0x001CA4CFu, 0x008D9A4Eu, 0x0025ED50u,
    0x01DD7472u, 0x0175036Cu, 0x022C4636u, 0x02843128u, 0x037CA80Au, 0x03D4DF14u,
    0x025ED508u, 0x02F6A216u, 0x030E3B34u, 0x03A64C2Au, 0x00FF0970u, 0x00577E6Eu,
    0x01AFE74Cu, 0x01079052u, 0x0196AED3u, 0x013ED9CDu, 0x00C640EFu, 0x006E37F1u,
    0x033772ABu, 0x039F05B5u, 0x02679C97u, 0x02CFEB89u, 0x017388AFu, 0x01DBFFB1u,
    0x00236693u, 0x008B118Du, 0x03D254D7u, 0x037A23C9u, 0x0282BAEBu, 0x022ACDF5u,
    0x02BBF374u, 0x0213846Au, 0x03EB1D48u, 0x03436A56u, 0x001A2F0Cu, 0x00B25812u,
    0x014AC130u, 0x01E2B62Eu, 0x0068BC32u, 0x00C0CB2Cu, 0x0138520Eu, 0x01902510u,
    0x02C9604Au, 0x02611754u, 0x03998E76u, 0x0331F968u, 0x03A0C7E9u, 0x0308B0F7u,
    0x02F029D5u, 0x02585ECBu, 0x01011B91u, 0x01A96C8Fu, 0x0051F5ADu, 0x00F982B3u,
    0x01A2F0CAu, 0x010A87D4u, 0x00F21EF6u, 0x005A69E8u, 0x03032CB2u, 0x03AB5BACu,
    0x0253C28Eu, 0x02FBB590u, 0x026A8B11u, 0x02C2FC0Fu, 0x033A652Du, 0x03921233u,
    0x00CB5769u, 0x00632077u, 0x019BB955u, 0x0133CE4Bu, 0x00B9C457u, 0x0011B349u,
    0x01E92A6Bu, 0x01415D75u, 0x0218182Fu, 0x02B06F31u, 0x0348F613u, 0x03E0810Du,
    0x0371BF8Cu, 0x03D9C892u, 0x022151B0u, 0x028926AEu, 0x01D063F4u, 0x017814EAu,
    0x00808DC8u, 0x0028FAD6u, 0x039499F0u, 0x033CEEEEu, 0x02C477CCu, 0x026C00D2u,
    0x01354588u, 0x019D3296u, 0x0065ABB4u, 0x00CDDCAAu, 0x005CE22Bu, 0x00F49535u,
    0x010C0C17u, 0x01A47B09u, 0x02FD3E53u, 0x0255494Du, 0x03ADD06Fu, 0x0305A771u,
    0x028FAD6Du, 0x0227DA73u, 0x03DF4351u, 0x0377344Fu, 0x002E7115u, 0x0086060Bu,
    0x017E9F29u, 0x01D6E837u, 0x0147D6B6u, 0x01EFA1A8u, 0x0017388Au, 0x00BF4F94u,
    0x03E60ACEu, 0x034E7DD0u, 0x02B6E4F2u, 0x021E93ECu,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
