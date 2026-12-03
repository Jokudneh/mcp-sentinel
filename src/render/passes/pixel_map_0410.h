// src/render/passes/pixel_map_0410.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <utility>
#include <new>
#include <string>
#include <cstring>
#include <array>
#include <condition_variable>
#include <memory>
#include <thread>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_0410 = "41.30-beta";

// PacketVecEx: 3-component vector helpers.
struct PacketVecEx { float x, y, z; };
inline PacketVecEx operator+(PacketVecEx a, PacketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecEx operator-(PacketVecEx a, PacketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecEx operator*(PacketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecEx a, PacketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecEx cross(PacketVecEx a, PacketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecEx a) { return std::sqrt(dot(a, a)); }
inline PacketVecEx normalize(PacketVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecEx{0, 0, 0}; }
inline PacketVecEx lerp(PacketVecEx a, PacketVecEx b, float t) { return a + (b - a) * t; }

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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

enum class ReplicaModeDense : uint16_t {
    Ordered = 0,
    Kinematic = 2,
    Predicted = 4,
    Sequenced = 6,
    Culled = 8,
    Unreliable = 20,
    Retired = 12,
    Ducked = 7,
    Pending = 32,
    Visible = 9,
    Open = 10,
    Draining = 44
};
inline const char* toString(ReplicaModeDense v) {
    switch (v) {
        case ReplicaModeDense::Ordered: return "Ordered";
        case ReplicaModeDense::Kinematic: return "Kinematic";
        case ReplicaModeDense::Predicted: return "Predicted";
        case ReplicaModeDense::Sequenced: return "Sequenced";
        case ReplicaModeDense::Culled: return "Culled";
        case ReplicaModeDense::Unreliable: return "Unreliable";
        case ReplicaModeDense::Retired: return "Retired";
        case ReplicaModeDense::Ducked: return "Ducked";
        case ReplicaModeDense::Pending: return "Pending";
        case ReplicaModeDense::Visible: return "Visible";
        case ReplicaModeDense::Open: return "Open";
        case ReplicaModeDense::Draining: return "Draining";
    }
    return "?";
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xD8034049u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDACAE11Bu; k = (k << 14) | (k >> 18); k *= 0xEAE8B6E5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE3EE5F27u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDACAE11Bu; t = (t << 14) | (t >> 18); t *= 0xEAE8B6E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchTableFast: reflected CRC table for polynomial 0xA237D143.
static const uint32_t kBatchTableFast[256] = {
    0x00000000u, 0x4CB2DF7Au, 0x9965BEF4u, 0xD5D7618Eu, 0x76A4DF6Fu, 0x3A160015u,
    0xEFC1619Bu, 0xA373BEE1u, 0xED49BEDEu, 0xA1FB61A4u, 0x742C002Au, 0x389EDF50u,
    0x9BED61B1u, 0xD75FBECBu, 0x0288DF45u, 0x4E3A003Fu, 0x9EFCDF3Bu, 0xD24E0041u,
    0x079961CFu, 0x4B2BBEB5u, 0xE8580054u, 0xA4EADF2Eu, 0x713DBEA0u, 0x3D8F61DAu,
    0x73B561E5u, 0x3F07BE9Fu, 0xEAD0DF11u, 0xA662006Bu, 0x0511BE8Au, 0x49A361F0u,
    0x9C74007Eu, 0xD0C6DF04u, 0x79961CF1u, 0x3524C38Bu, 0xE0F3A205u, 0xAC417D7Fu,
    0x0F32C39Eu, 0x43801CE4u, 0x96577D6Au, 0xDAE5A210u, 0x94DFA22Fu, 0xD86D7D55u,
    0x0DBA1CDBu, 0x4108C3A1u, 0xE27B7D40u, 0xAEC9A23Au, 0x7B1EC3B4u, 0x37AC1CCEu,
    0xE76AC3CAu, 0xABD81CB0u, 0x7E0F7D3Eu, 0x32BDA244u, 0x91CE1CA5u, 0xDD7CC3DFu,
    0x08ABA251u, 0x44197D2Bu, 0x0A237D14u, 0x4691A26Eu, 0x9346C3E0u, 0xDFF41C9Au,
    0x7C87A27Bu, 0x30357D01u, 0xE5E21C8Fu, 0xA950C3F5u, 0xF32C39E2u, 0xBF9EE698u,
    0x6A498716u, 0x26FB586Cu, 0x8588E68Du, 0xC93A39F7u, 0x1CED5879u, 0x505F8703u,
    0x1E65873Cu, 0x52D75846u, 0x870039C8u, 0xCBB2E6B2u, 0x68C15853u, 0x24738729u,
    0xF1A4E6A7u, 0xBD1639DDu, 0x6DD0E6D9u, 0x216239A3u, 0xF4B5582Du, 0xB8078757u,
    0x1B7439B6u, 0x57C6E6CCu, 0x82118742u, 0xCEA35838u, 0x80995807u, 0xCC2B877Du,
    0x19FCE6F3u, 0x554E3989u, 0xF63D8768u, 0xBA8F5812u, 0x6F58399Cu, 0x23EAE6E6u,
    0x8ABA2513u, 0xC608FA69u, 0x13DF9BE7u, 0x5F6D449Du, 0xFC1EFA7Cu, 0xB0AC2506u,
    0x657B4488u, 0x29C99BF2u, 0x67F39BCDu, 0x2B4144B7u, 0xFE962539u, 0xB224FA43u,
    0x115744A2u, 0x5DE59BD8u, 0x8832FA56u, 0xC480252Cu, 0x1446FA28u, 0x58F42552u,
    0x8D2344DCu, 0xC1919BA6u, 0x62E22547u, 0x2E50FA3Du, 0xFB879BB3u, 0xB73544C9u,
    0xF90F44F6u, 0xB5BD9B8Cu, 0x606AFA02u, 0x2CD82578u, 0x8FAB9B99u, 0xC31944E3u,
    0x16CE256Du, 0x5A7CFA17u, 0xA237D143u, 0xEE850E39u, 0x3B526FB7u, 0x77E0B0CDu,
    0xD4930E2Cu, 0x9821D156u, 0x4DF6B0D8u, 0x01446FA2u, 0x4F7E6F9Du, 0x03CCB0E7u,
    0xD61BD169u, 0x9AA90E13u, 0x39DAB0F2u, 0x75686F88u, 0xA0BF0E06u, 0xEC0DD17Cu,
    0x3CCB0E78u, 0x7079D102u, 0xA5AEB08Cu, 0xE91C6FF6u, 0x4A6FD117u, 0x06DD0E6Du,
    0xD30A6FE3u, 0x9FB8B099u, 0xD182B0A6u, 0x9D306FDCu, 0x48E70E52u, 0x0455D128u,
    0xA7266FC9u, 0xEB94B0B3u, 0x3E43D13Du, 0x72F10E47u, 0xDBA1CDB2u, 0x971312C8u,
    0x42C47346u, 0x0E76AC3Cu, 0xAD0512DDu, 0xE1B7CDA7u, 0x3460AC29u, 0x78D27353u,
    0x36E8736Cu, 0x7A5AAC16u, 0xAF8DCD98u, 0xE33F12E2u, 0x404CAC03u, 0x0CFE7379u,
    0xD92912F7u, 0x959BCD8Du, 0x455D1289u, 0x09EFCDF3u, 0xDC38AC7Du, 0x908A7307u,
    0x33F9CDE6u, 0x7F4B129Cu, 0xAA9C7312u, 0xE62EAC68u, 0xA814AC57u, 0xE4A6732Du,
    0x317112A3u, 0x7DC3CDD9u, 0xDEB07338u, 0x9202AC42u, 0x47D5CDCCu, 0x0B6712B6u,
    0x511BE8A1u, 0x1DA937DBu, 0xC87E5655u, 0x84CC892Fu, 0x27BF37CEu, 0x6B0DE8B4u,
    0xBEDA893Au, 0xF2685640u, 0xBC52567Fu, 0xF0E08905u, 0x2537E88Bu, 0x698537F1u,
    0xCAF68910u, 0x8644566Au, 0x539337E4u, 0x1F21E89Eu, 0xCFE7379Au, 0x8355E8E0u,
    0x5682896Eu, 0x1A305614u, 0xB943E8F5u, 0xF5F1378Fu, 0x20265601u, 0x6C94897Bu,
    0x22AE8944u, 0x6E1C563Eu, 0xBBCB37B0u, 0xF779E8CAu, 0x540A562Bu, 0x18B88951u,
    0xCD6FE8DFu, 0x81DD37A5u, 0x288DF450u, 0x643F2B2Au, 0xB1E84AA4u, 0xFD5A95DEu,
    0x5E292B3Fu, 0x129BF445u, 0xC74C95CBu, 0x8BFE4AB1u, 0xC5C44A8Eu, 0x897695F4u,
    0x5CA1F47Au, 0x10132B00u, 0xB36095E1u, 0xFFD24A9Bu, 0x2A052B15u, 0x66B7F46Fu,
    0xB6712B6Bu, 0xFAC3F411u, 0x2F14959Fu, 0x63A64AE5u, 0xC0D5F404u, 0x8C672B7Eu,
    0x59B04AF0u, 0x1502958Au, 0x5B3895B5u, 0x178A4ACFu, 0xC25D2B41u, 0x8EEFF43Bu,
    0x2D9C4ADAu, 0x612E95A0u, 0xB4F9F42Eu, 0xF84B2B54u,
};
inline uint32_t crcBatchTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTablePacked: reflected CRC table for polynomial 0x78C8AC1B.
static const uint32_t kProbeTablePacked[256] = {
    0x00000000u, 0x18AC122Fu, 0x3158245Eu, 0x29F43671u, 0x62B048BCu, 0x7A1C5A93u,
    0x53E86CE2u, 0x4B447ECDu, 0x34F1C94Fu, 0x2C5DDB60u, 0x05A9ED11u, 0x1D05FF3Eu,
    0x564181F3u, 0x4EED93DCu, 0x6719A5ADu, 0x7FB5B782u, 0x69E3929Eu, 0x714F80B1u,
    0x58BBB6C0u, 0x4017A4EFu, 0x0B53DA22u, 0x13FFC80Du, 0x3A0BFE7Cu, 0x22A7EC53u,
    0x5D125BD1u, 0x45BE49FEu, 0x6C4A7F8Fu, 0x74E66DA0u, 0x3FA2136Du, 0x270E0142u,
    0x0EFA3733u, 0x1656251Cu, 0x22567D0Bu, 0x3AFA6F24u, 0x130E5955u, 0x0BA24B7Au,
    0x40E635B7u, 0x584A2798u, 0x71BE11E9u, 0x691203C6u, 0x16A7B444u, 0x0E0BA66Bu,
    0x27FF901Au, 0x3F538235u, 0x7417FCF8u, 0x6CBBEED7u, 0x454FD8A6u, 0x5DE3CA89u,
    0x4BB5EF95u, 0x5319FDBAu, 0x7AEDCBCBu, 0x6241D9E4u, 0x2905A729u, 0x31A9B506u,
    0x185D8377u, 0x00F19158u, 0x7F4426DAu, 0x67E834F5u, 0x4E1C0284u, 0x56B010ABu,
    0x1DF46E66u, 0x05587C49u, 0x2CAC4A38u, 0x34005817u, 0x44ACFA16u, 0x5C00E839u,
    0x75F4DE48u, 0x6D58CC67u, 0x261CB2AAu, 0x3EB0A085u, 0x174496F4u, 0x0FE884DBu,
    0x705D3359u, 0x68F12176u, 0x41051707u, 0x59A90528u, 0x12ED7BE5u, 0x0A4169CAu,
    0x23B55FBBu, 0x3B194D94u, 0x2D4F6888u, 0x35E37AA7u, 0x1C174CD6u, 0x04BB5EF9u,
    0x4FFF2034u, 0x5753321Bu, 0x7EA7046Au, 0x660B1645u, 0x19BEA1C7u, 0x0112B3E8u,
    0x28E68599u, 0x304A97B6u, 0x7B0EE97Bu, 0x63A2FB54u, 0x4A56CD25u, 0x52FADF0Au,
    0x66FA871Du, 0x7E569532u, 0x57A2A343u, 0x4F0EB16Cu, 0x044ACFA1u, 0x1CE6DD8Eu,
    0x3512EBFFu, 0x2DBEF9D0u, 0x520B4E52u, 0x4AA75C7Du, 0x63536A0Cu, 0x7BFF7823u,
    0x30BB06EEu, 0x281714C1u, 0x01E322B0u, 0x194F309Fu, 0x0F191583u, 0x17B507ACu,
    0x3E4131DDu, 0x26ED23F2u, 0x6DA95D3Fu, 0x75054F10u, 0x5CF17961u, 0x445D6B4Eu,
    0x3BE8DCCCu, 0x2344CEE3u, 0x0AB0F892u, 0x121CEABDu, 0x59589470u, 0x41F4865Fu,
    0x6800B02Eu, 0x70ACA201u, 0x78C8AC1Bu, 0x6064BE34u, 0x49908845u, 0x513C9A6Au,
    0x1A78E4A7u, 0x02D4F688u, 0x2B20C0F9u, 0x338CD2D6u, 0x4C396554u, 0x5495777Bu,
    0x7D61410Au, 0x65CD5325u, 0x2E892DE8u, 0x36253FC7u, 0x1FD109B6u, 0x077D1B99u,
    0x112B3E85u, 0x09872CAAu, 0x20731ADBu, 0x38DF08F4u, 0x739B7639u, 0x6B376416u,
    0x42C35267u, 0x5A6F4048u, 0x25DAF7CAu, 0x3D76E5E5u, 0x1482D394u, 0x0C2EC1BBu,
    0x476ABF76u, 0x5FC6AD59u, 0x76329B28u, 0x6E9E8907u, 0x5A9ED110u, 0x4232C33Fu,
    0x6BC6F54Eu, 0x736AE761u, 0x382E99ACu, 0x20828B83u, 0x0976BDF2u, 0x11DAAFDDu,
    0x6E6F185Fu, 0x76C30A70u, 0x5F373C01u, 0x479B2E2Eu, 0x0CDF50E3u, 0x147342CCu,
    0x3D8774BDu, 0x252B6692u, 0x337D438Eu, 0x2BD151A1u, 0x022567D0u, 0x1A8975FFu,
    0x51CD0B32u, 0x4961191Du, 0x60952F6Cu, 0x78393D43u, 0x078C8AC1u, 0x1F2098EEu,
    0x36D4AE9Fu, 0x2E78BCB0u, 0x653CC27Du, 0x7D90D052u, 0x5464E623u, 0x4CC8F40Cu,
    0x3C64560Du, 0x24C84422u, 0x0D3C7253u, 0x1590607Cu, 0x5ED41EB1u, 0x46780C9Eu,
    0x6F8C3AEFu, 0x772028C0u, 0x08959F42u, 0x10398D6Du, 0x39CDBB1Cu, 0x2161A933u,
    0x6A25D7FEu, 0x7289C5D1u, 0x5B7DF3A0u, 0x43D1E18Fu, 0x5587C493u, 0x4D2BD6BCu,
    0x64DFE0CDu, 0x7C73F2E2u, 0x37378C2Fu, 0x2F9B9E00u, 0x066FA871u, 0x1EC3BA5Eu,
    0x61760DDCu, 0x79DA1FF3u, 0x502E2982u, 0x48823BADu, 0x03C64560u, 0x1B6A574Fu,
    0x329E613Eu, 0x2A327311u, 0x1E322B06u, 0x069E3929u, 0x2F6A0F58u, 0x37C61D77u,
    0x7C8263BAu, 0x642E7195u, 0x4DDA47E4u, 0x557655CBu, 0x2AC3E249u, 0x326FF066u,
    0x1B9BC617u, 0x0337D438u, 0x4873AAF5u, 0x50DFB8DAu, 0x792B8EABu, 0x61879C84u,
    0x77D1B998u, 0x6F7DABB7u, 0x46899DC6u, 0x5E258FE9u, 0x1561F124u, 0x0DCDE30Bu,
    0x2439D57Au, 0x3C95C755u, 0x432070D7u, 0x5B8C62F8u, 0x72785489u, 0x6AD446A6u,
    0x2190386Bu, 0x393C2A44u, 0x10C81C35u, 0x08640E1Au,
};
inline uint32_t crcProbeTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelKind : uint16_t {
    Sleeping = 0,
    Static = 2,
    Faded = 3,
    Reliable = 4,
    Predicted = 16,
    Looping = 5,
    Dirty = 12,
    Evicted = 7,
    Visible = 17,
    Awake = 9,
    Queued = 10,
    Muted = 44,
    Clean = 13,
    Streaming = 14,
    Retired = 15,
    Kinematic = 60,
    Locked = 64,
    Pending = 34,
    Interpolated = 72,
    Corrected = 19,
    Unique = 40,
    Culled = 84,
    Shared = 45,
    Sequenced = 23,
    Duplicate = 24,
    Resolved = 100,
    OneShot = 104,
    None = 27,
    Unreliable = 112,
    Active = 58,
    Acked = 30,
    Occluded = 31,
    Ready = 32,
    Sensor = 33,
    Trigger = 35,
    Idle = 70,
    Late = 36,
    Ducked = 37,
    Open = 152
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Sleeping: return "Sleeping";
        case ChannelKind::Static: return "Static";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Predicted: return "Predicted";
        case ChannelKind::Looping: return "Looping";
        case ChannelKind::Dirty: return "Dirty";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Visible: return "Visible";
        case ChannelKind::Awake: return "Awake";
        case ChannelKind::Queued: return "Queued";
        case ChannelKind::Muted: return "Muted";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Streaming: return "Streaming";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Locked: return "Locked";
        case ChannelKind::Pending: return "Pending";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Corrected: return "Corrected";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Shared: return "Shared";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::OneShot: return "OneShot";
        case ChannelKind::None: return "None";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Active: return "Active";
        case ChannelKind::Acked: return "Acked";
        case ChannelKind::Occluded: return "Occluded";
        case ChannelKind::Ready: return "Ready";
        case ChannelKind::Sensor: return "Sensor";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Ducked: return "Ducked";
        case ChannelKind::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x6E3C2C17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3B0253CBu; k = (k << 13) | (k >> 19); k *= 0x0CCC4907u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC0FEFC4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3B0253CBu; t = (t << 13) | (t >> 19); t *= 0x0CCC4907u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EntryKindFast : uint16_t {
    Staged = 0,
    Stalled = 4,
    None = 2,
    Duplicate = 6,
    Interpolated = 8,
    Evicted = 5,
    Resolved = 7,
    Sensor = 9,
    Culled = 16,
    Predicted = 36,
    Active = 10,
    Idle = 11,
    Acked = 48,
    Looping = 52,
    Pending = 14,
    Unreliable = 60,
    Muted = 17,
    OneShot = 68,
    Streaming = 37,
    Faded = 38,
    Dirty = 20,
    Sequenced = 21,
    Occluded = 44,
    Trigger = 23,
    Visible = 24,
    Ducked = 50,
    Draining = 26,
    Dynamic = 27,
    Kinematic = 28,
    Reliable = 58,
    Retired = 61,
    Sleeping = 124,
    Ordered = 64,
    Lost = 33,
    Queued = 34,
    Corrected = 35,
    Locked = 72,
    Late = 39
};
inline const char* toString(EntryKindFast v) {
    switch (v) {
        case EntryKindFast::Staged: return "Staged";
        case EntryKindFast::Stalled: return "Stalled";
        case EntryKindFast::None: return "None";
        case EntryKindFast::Duplicate: return "Duplicate";
        case EntryKindFast::Interpolated: return "Interpolated";
        case EntryKindFast::Evicted: return "Evicted";
        case EntryKindFast::Resolved: return "Resolved";
        case EntryKindFast::Sensor: return "Sensor";
        case EntryKindFast::Culled: return "Culled";
        case EntryKindFast::Predicted: return "Predicted";
        case EntryKindFast::Active: return "Active";
        case EntryKindFast::Idle: return "Idle";
        case EntryKindFast::Acked: return "Acked";
        case EntryKindFast::Looping: return "Looping";
        case EntryKindFast::Pending: return "Pending";
        case EntryKindFast::Unreliable: return "Unreliable";
        case EntryKindFast::Muted: return "Muted";
        case EntryKindFast::OneShot: return "OneShot";
        case EntryKindFast::Streaming: return "Streaming";
        case EntryKindFast::Faded: return "Faded";
        case EntryKindFast::Dirty: return "Dirty";
        case EntryKindFast::Sequenced: return "Sequenced";
        case EntryKindFast::Occluded: return "Occluded";
        case EntryKindFast::Trigger: return "Trigger";
        case EntryKindFast::Visible: return "Visible";
        case EntryKindFast::Ducked: return "Ducked";
        case EntryKindFast::Draining: return "Draining";
        case EntryKindFast::Dynamic: return "Dynamic";
        case EntryKindFast::Kinematic: return "Kinematic";
        case EntryKindFast::Reliable: return "Reliable";
        case EntryKindFast::Retired: return "Retired";
        case EntryKindFast::Sleeping: return "Sleeping";
        case EntryKindFast::Ordered: return "Ordered";
        case EntryKindFast::Lost: return "Lost";
        case EntryKindFast::Queued: return "Queued";
        case EntryKindFast::Corrected: return "Corrected";
        case EntryKindFast::Locked: return "Locked";
        case EntryKindFast::Late: return "Late";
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
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

enum class EpochState : uint16_t {
    Idle = 0,
    Unreliable = 1,
    Reliable = 8,
    Authoritative = 12,
    Shared = 4,
    Visible = 5,
    Occluded = 6,
    Muted = 7,
    Active = 16,
    Ducked = 9,
    Duplicate = 20,
    Ready = 11,
    Open = 13,
    Locked = 26,
    Lost = 28,
    Evicted = 15,
    Culled = 17,
    Sleeping = 68,
    Draining = 72
};
inline const char* toString(EpochState v) {
    switch (v) {
        case EpochState::Idle: return "Idle";
        case EpochState::Unreliable: return "Unreliable";
        case EpochState::Reliable: return "Reliable";
        case EpochState::Authoritative: return "Authoritative";
        case EpochState::Shared: return "Shared";
        case EpochState::Visible: return "Visible";
        case EpochState::Occluded: return "Occluded";
        case EpochState::Muted: return "Muted";
        case EpochState::Active: return "Active";
        case EpochState::Ducked: return "Ducked";
        case EpochState::Duplicate: return "Duplicate";
        case EpochState::Ready: return "Ready";
        case EpochState::Open: return "Open";
        case EpochState::Locked: return "Locked";
        case EpochState::Lost: return "Lost";
        case EpochState::Evicted: return "Evicted";
        case EpochState::Culled: return "Culled";
        case EpochState::Sleeping: return "Sleeping";
        case EpochState::Draining: return "Draining";
    }
    return "?";
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xDC752CCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x97A74881u; k = (k << 13) | (k >> 19); k *= 0x3463CB9Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6DEE2823u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x97A74881u; t = (t << 13) | (t >> 19); t *= 0x3463CB9Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneSinkFast: ring of formatted log records; oldest overwritten when full.
class BoneSinkFast {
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

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xDDEBE75Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBC56F18Du; k = (k << 15) | (k >> 17); k *= 0x1BA47293u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA3840C8Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBC56F18Du; t = (t << 15) | (t >> 17); t *= 0x1BA47293u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 22; uint32_t gen : 12; };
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x2F9C5161u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x909FB915u; k = (k << 17) | (k >> 15); k *= 0x89067085u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8175181Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x909FB915u; t = (t << 17) | (t >> 15); t *= 0x89067085u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneMode : uint16_t {
    Kinematic = 0,
    Stalled = 1,
    Acked = 2,
    Sleeping = 3,
    Ready = 4,
    Unique = 5,
    Muted = 24,
    Streaming = 7,
    Queued = 8,
    Culled = 9,
    Retired = 20,
    Sensor = 22,
    Open = 25,
    Clean = 26,
    Corrected = 14,
    Staged = 60,
    Ordered = 16,
    Occluded = 17,
    Authoritative = 36,
    Predicted = 19,
    Unreliable = 21,
    Active = 23,
    Interpolated = 88,
    Looping = 46,
    Faded = 48,
    Duplicate = 27,
    Pending = 28,
    Visible = 29,
    Evicted = 56,
    OneShot = 30,
    Locked = 31,
    Idle = 32,
    Reliable = 33,
    Closed = 66
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Kinematic: return "Kinematic";
        case LaneMode::Stalled: return "Stalled";
        case LaneMode::Acked: return "Acked";
        case LaneMode::Sleeping: return "Sleeping";
        case LaneMode::Ready: return "Ready";
        case LaneMode::Unique: return "Unique";
        case LaneMode::Muted: return "Muted";
        case LaneMode::Streaming: return "Streaming";
        case LaneMode::Queued: return "Queued";
        case LaneMode::Culled: return "Culled";
        case LaneMode::Retired: return "Retired";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Open: return "Open";
        case LaneMode::Clean: return "Clean";
        case LaneMode::Corrected: return "Corrected";
        case LaneMode::Staged: return "Staged";
        case LaneMode::Ordered: return "Ordered";
        case LaneMode::Occluded: return "Occluded";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Predicted: return "Predicted";
        case LaneMode::Unreliable: return "Unreliable";
        case LaneMode::Active: return "Active";
        case LaneMode::Interpolated: return "Interpolated";
        case LaneMode::Looping: return "Looping";
        case LaneMode::Faded: return "Faded";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Pending: return "Pending";
        case LaneMode::Visible: return "Visible";
        case LaneMode::Evicted: return "Evicted";
        case LaneMode::OneShot: return "OneShot";
        case LaneMode::Locked: return "Locked";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashChannelMixLinear(const void* data, size_t n, uint32_t seed = 0x1F313228u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x06D307B3u; k = (k << 15) | (k >> 17); k *= 0x1339AD2Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4250DB79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x06D307B3u; t = (t << 15) | (t >> 17); t *= 0x1339AD2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixMt(const void* data, size_t n, uint32_t seed = 0x888E8555u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A442DFBu; k = (k << 11) | (k >> 21); k *= 0x8D0E85B5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8315BD81u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A442DFBu; t = (t << 11) | (t >> 21); t *= 0x8D0E85B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleModeMt : uint16_t {
    Authoritative = 0,
    OneShot = 2,
    Active = 4,
    Unique = 6,
    Occluded = 16,
    Reliable = 5,
    Streaming = 7,
    Sensor = 8,
    Static = 9,
    Late = 18,
    Resolved = 20,
    Faded = 11
};
inline const char* toString(HandleModeMt v) {
    switch (v) {
        case HandleModeMt::Authoritative: return "Authoritative";
        case HandleModeMt::OneShot: return "OneShot";
        case HandleModeMt::Active: return "Active";
        case HandleModeMt::Unique: return "Unique";
        case HandleModeMt::Occluded: return "Occluded";
        case HandleModeMt::Reliable: return "Reliable";
        case HandleModeMt::Streaming: return "Streaming";
        case HandleModeMt::Sensor: return "Sensor";
        case HandleModeMt::Static: return "Static";
        case HandleModeMt::Late: return "Late";
        case HandleModeMt::Resolved: return "Resolved";
        case HandleModeMt::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashTokenMixLinear(const void* data, size_t n, uint32_t seed = 0x2A1EAF18u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9EDD619u; k = (k << 17) | (k >> 15); k *= 0x586AA1B7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7168F305u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9EDD619u; t = (t << 17) | (t >> 15); t *= 0x586AA1B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVecDense: 3-component vector helpers.
struct HandleVecDense { float x, y, z; };
inline HandleVecDense operator+(HandleVecDense a, HandleVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecDense operator-(HandleVecDense a, HandleVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecDense operator*(HandleVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecDense a, HandleVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecDense cross(HandleVecDense a, HandleVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecDense a) { return std::sqrt(dot(a, a)); }
inline HandleVecDense normalize(HandleVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecDense{0, 0, 0}; }
inline HandleVecDense lerp(HandleVecDense a, HandleVecDense b, float t) { return a + (b - a) * t; }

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

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// FenceRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryFast { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class FenceRegistryFast {
public:
    HandleFenceRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryFast h) {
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

enum class ReplicaModeLinear : uint16_t {
    Unreliable = 0,
    Lost = 4,
    Trigger = 5,
    OneShot = 6,
    Faded = 8,
    Stalled = 20,
    Ready = 24,
    Late = 28,
    Sleeping = 16,
    Corrected = 9,
    Shared = 40,
    Culled = 44,
    Duplicate = 48,
    Sensor = 52,
    Visible = 14,
    Staged = 30,
    Authoritative = 64,
    Dynamic = 68
};
inline const char* toString(ReplicaModeLinear v) {
    switch (v) {
        case ReplicaModeLinear::Unreliable: return "Unreliable";
        case ReplicaModeLinear::Lost: return "Lost";
        case ReplicaModeLinear::Trigger: return "Trigger";
        case ReplicaModeLinear::OneShot: return "OneShot";
        case ReplicaModeLinear::Faded: return "Faded";
        case ReplicaModeLinear::Stalled: return "Stalled";
        case ReplicaModeLinear::Ready: return "Ready";
        case ReplicaModeLinear::Late: return "Late";
        case ReplicaModeLinear::Sleeping: return "Sleeping";
        case ReplicaModeLinear::Corrected: return "Corrected";
        case ReplicaModeLinear::Shared: return "Shared";
        case ReplicaModeLinear::Culled: return "Culled";
        case ReplicaModeLinear::Duplicate: return "Duplicate";
        case ReplicaModeLinear::Sensor: return "Sensor";
        case ReplicaModeLinear::Visible: return "Visible";
        case ReplicaModeLinear::Staged: return "Staged";
        case ReplicaModeLinear::Authoritative: return "Authoritative";
        case ReplicaModeLinear::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
