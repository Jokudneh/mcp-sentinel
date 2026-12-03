// src/platform/win32/cursor_buffer_0550.cpp
// ath engine 41.30-beta -- platform/win32
#include <memory>
#include <functional>
#include <string>
#include <algorithm>
#include <cstring>
#include <condition_variable>
#include <thread>
#include <cstdlib>
#include <cstdint>
#include "ath/render/slot_scheduler_054c.h"

namespace ath::platform {

static constexpr const char* kBuild_0550 = "41.30-beta";

// BucketSinkLite: ring of formatted log records; oldest overwritten when full.
class BucketSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellTableSparse: reflected CRC table for polynomial 0x5581EF2F.
static const uint32_t kCellTableSparse[256] = {
    0x00000000u, 0x149D7FA9u, 0x293AFF52u, 0x3DA780FBu, 0x5275FEA4u, 0x46E8810Du,
    0x7B4F01F6u, 0x6FD27E5Fu, 0x0FE82317u, 0x1B755CBEu, 0x26D2DC45u, 0x324FA3ECu,
    0x5D9DDDB3u, 0x4900A21Au, 0x74A722E1u, 0x603A5D48u, 0x1FD0462Eu, 0x0B4D3987u,
    0x36EAB97Cu, 0x2277C6D5u, 0x4DA5B88Au, 0x5938C723u, 0x649F47D8u, 0x70023871u,
    0x10386539u, 0x04A51A90u, 0x39029A6Bu, 0x2D9FE5C2u, 0x424D9B9Du, 0x56D0E434u,
    0x6B7764CFu, 0x7FEA1B66u, 0x3FA08C5Cu, 0x2B3DF3F5u, 0x169A730Eu, 0x02070CA7u,
    0x6DD572F8u, 0x79480D51u, 0x44EF8DAAu, 0x5072F203u, 0x3048AF4Bu, 0x24D5D0E2u,
    0x19725019u, 0x0DEF2FB0u, 0x623D51EFu, 0x76A02E46u, 0x4B07AEBDu, 0x5F9AD114u,
    0x2070CA72u, 0x34EDB5DBu, 0x094A3520u, 0x1DD74A89u, 0x720534D6u, 0x66984B7Fu,
    0x5B3FCB84u, 0x4FA2B42Du, 0x2F98E965u, 0x3B0596CCu, 0x06A21637u, 0x123F699Eu,
    0x7DED17C1u, 0x69706868u, 0x54D7E893u, 0x404A973Au, 0x7F4118B8u, 0x6BDC6711u,
    0x567BE7EAu, 0x42E69843u, 0x2D34E61Cu, 0x39A999B5u, 0x040E194Eu, 0x109366E7u,
    0x70A93BAFu, 0x64344406u, 0x5993C4FDu, 0x4D0EBB54u, 0x22DCC50Bu, 0x3641BAA2u,
    0x0BE63A59u, 0x1F7B45F0u, 0x60915E96u, 0x740C213Fu, 0x49ABA1C4u, 0x5D36DE6Du,
    0x32E4A032u, 0x2679DF9Bu, 0x1BDE5F60u, 0x0F4320C9u, 0x6F797D81u, 0x7BE40228u,
    0x464382D3u, 0x52DEFD7Au, 0x3D0C8325u, 0x2991FC8Cu, 0x14367C77u, 0x00AB03DEu,
    0x40E194E4u, 0x547CEB4Du, 0x69DB6BB6u, 0x7D46141Fu, 0x12946A40u, 0x060915E9u,
    0x3BAE9512u, 0x2F33EABBu, 0x4F09B7F3u, 0x5B94C85Au, 0x663348A1u, 0x72AE3708u,
    0x1D7C4957u, 0x09E136FEu, 0x3446B605u, 0x20DBC9ACu, 0x5F31D2CAu, 0x4BACAD63u,
    0x760B2D98u, 0x62965231u, 0x0D442C6Eu, 0x19D953C7u, 0x247ED33Cu, 0x30E3AC95u,
    0x50D9F1DDu, 0x44448E74u, 0x79E30E8Fu, 0x6D7E7126u, 0x02AC0F79u, 0x163170D0u,
    0x2B96F02Bu, 0x3F0B8F82u, 0x5581EF2Fu, 0x411C9086u, 0x7CBB107Du, 0x68266FD4u,
    0x07F4118Bu, 0x13696E22u, 0x2ECEEED9u, 0x3A539170u, 0x5A69CC38u, 0x4EF4B391u,
    0x7353336Au, 0x67CE4CC3u, 0x081C329Cu, 0x1C814D35u, 0x2126CDCEu, 0x35BBB267u,
    0x4A51A901u, 0x5ECCD6A8u, 0x636B5653u, 0x77F629FAu, 0x182457A5u, 0x0CB9280Cu,
    0x311EA8F7u, 0x2583D75Eu, 0x45B98A16u, 0x5124F5BFu, 0x6C837544u, 0x781E0AEDu,
    0x17CC74B2u, 0x03510B1Bu, 0x3EF68BE0u, 0x2A6BF449u, 0x6A216373u, 0x7EBC1CDAu,
    0x431B9C21u, 0x5786E388u, 0x38549DD7u, 0x2CC9E27Eu, 0x116E6285u, 0x05F31D2Cu,
    0x65C94064u, 0x71543FCDu, 0x4CF3BF36u, 0x586EC09Fu, 0x37BCBEC0u, 0x2321C169u,
    0x1E864192u, 0x0A1B3E3Bu, 0x75F1255Du, 0x616C5AF4u, 0x5CCBDA0Fu, 0x4856A5A6u,
    0x2784DBF9u, 0x3319A450u, 0x0EBE24ABu, 0x1A235B02u, 0x7A19064Au, 0x6E8479E3u,
    0x5323F918u, 0x47BE86B1u, 0x286CF8EEu, 0x3CF18747u, 0x015607BCu, 0x15CB7815u,
    0x2AC0F797u, 0x3E5D883Eu, 0x03FA08C5u, 0x1767776Cu, 0x78B50933u, 0x6C28769Au,
    0x518FF661u, 0x451289C8u, 0x2528D480u, 0x31B5AB29u, 0x0C122BD2u, 0x188F547Bu,
    0x775D2A24u, 0x63C0558Du, 0x5E67D576u, 0x4AFAAADFu, 0x3510B1B9u, 0x218DCE10u,
    0x1C2A4EEBu, 0x08B73142u, 0x67654F1Du, 0x73F830B4u, 0x4E5FB04Fu, 0x5AC2CFE6u,
    0x3AF892AEu, 0x2E65ED07u, 0x13C26DFCu, 0x075F1255u, 0x688D6C0Au, 0x7C1013A3u,
    0x41B79358u, 0x552AECF1u, 0x15607BCBu, 0x01FD0462u, 0x3C5A8499u, 0x28C7FB30u,
    0x4715856Fu, 0x5388FAC6u, 0x6E2F7A3Du, 0x7AB20594u, 0x1A8858DCu, 0x0E152775u,
    0x33B2A78Eu, 0x272FD827u, 0x48FDA678u, 0x5C60D9D1u, 0x61C7592Au, 0x755A2683u,
    0x0AB03DE5u, 0x1E2D424Cu, 0x238AC2B7u, 0x3717BD1Eu, 0x58C5C341u, 0x4C58BCE8u,
    0x71FF3C13u, 0x656243BAu, 0x05581EF2u, 0x11C5615Bu, 0x2C62E1A0u, 0x38FF9E09u,
    0x572DE056u, 0x43B09FFFu, 0x7E171F04u, 0x6A8A60ADu,
};
inline uint32_t crcCellTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LayerStateSparse : uint16_t {
    Open = 0,
    Sequenced = 1,
    OneShot = 8,
    Clean = 12,
    Trigger = 16,
    Predicted = 10,
    Resolved = 6,
    Reliable = 28,
    Resident = 9,
    Ducked = 11,
    Dirty = 40,
    Sleeping = 22,
    Active = 24,
    Pending = 26,
    Occluded = 14,
    Evicted = 60,
    Kinematic = 64,
    Authoritative = 17,
    Sensor = 18,
    Unique = 38,
    Shared = 20,
    Acked = 42,
    Muted = 44,
    Ready = 23,
    None = 96,
    Streaming = 25,
    Ordered = 52,
    Retired = 108,
    Static = 29,
    Late = 30,
    Queued = 61,
    Dynamic = 62,
    Corrected = 128
};
inline const char* toString(LayerStateSparse v) {
    switch (v) {
        case LayerStateSparse::Open: return "Open";
        case LayerStateSparse::Sequenced: return "Sequenced";
        case LayerStateSparse::OneShot: return "OneShot";
        case LayerStateSparse::Clean: return "Clean";
        case LayerStateSparse::Trigger: return "Trigger";
        case LayerStateSparse::Predicted: return "Predicted";
        case LayerStateSparse::Resolved: return "Resolved";
        case LayerStateSparse::Reliable: return "Reliable";
        case LayerStateSparse::Resident: return "Resident";
        case LayerStateSparse::Ducked: return "Ducked";
        case LayerStateSparse::Dirty: return "Dirty";
        case LayerStateSparse::Sleeping: return "Sleeping";
        case LayerStateSparse::Active: return "Active";
        case LayerStateSparse::Pending: return "Pending";
        case LayerStateSparse::Occluded: return "Occluded";
        case LayerStateSparse::Evicted: return "Evicted";
        case LayerStateSparse::Kinematic: return "Kinematic";
        case LayerStateSparse::Authoritative: return "Authoritative";
        case LayerStateSparse::Sensor: return "Sensor";
        case LayerStateSparse::Unique: return "Unique";
        case LayerStateSparse::Shared: return "Shared";
        case LayerStateSparse::Acked: return "Acked";
        case LayerStateSparse::Muted: return "Muted";
        case LayerStateSparse::Ready: return "Ready";
        case LayerStateSparse::None: return "None";
        case LayerStateSparse::Streaming: return "Streaming";
        case LayerStateSparse::Ordered: return "Ordered";
        case LayerStateSparse::Retired: return "Retired";
        case LayerStateSparse::Static: return "Static";
        case LayerStateSparse::Late: return "Late";
        case LayerStateSparse::Queued: return "Queued";
        case LayerStateSparse::Dynamic: return "Dynamic";
        case LayerStateSparse::Corrected: return "Corrected";
    }
    return "?";
}

enum class AnchorKind : uint16_t {
    Draining = 0,
    Interpolated = 1,
    Stalled = 4,
    Open = 3,
    Shared = 5,
    Retired = 10,
    Duplicate = 6,
    Predicted = 28,
    Staged = 16,
    Corrected = 36,
    Muted = 11,
    Unique = 12,
    OneShot = 13
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Draining: return "Draining";
        case AnchorKind::Interpolated: return "Interpolated";
        case AnchorKind::Stalled: return "Stalled";
        case AnchorKind::Open: return "Open";
        case AnchorKind::Shared: return "Shared";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Predicted: return "Predicted";
        case AnchorKind::Staged: return "Staged";
        case AnchorKind::Corrected: return "Corrected";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Unique: return "Unique";
        case AnchorKind::OneShot: return "OneShot";
    }
    return "?";
}

// TokenMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMapping {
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
    uint32_t pageSize() const { return 4096; }
    ~TokenMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashIslandMixShared(const void* data, size_t n, uint32_t seed = 0x74EEB5E1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCF3DCCB1u; k = (k << 12) | (k >> 20); k *= 0x524A04BFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6C2B3073u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCF3DCCB1u; t = (t << 12) | (t >> 20); t *= 0x524A04BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchTable: reflected CRC table for polynomial 0x79274093.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x2B7A3FF5u, 0x56F47FEAu, 0x7D8E401Fu, 0x5FA67EF3u, 0x74DC4106u,
    0x09520119u, 0x22283EECu, 0x4D027CC1u, 0x66784334u, 0x1BF6032Bu, 0x308C3CDEu,
    0x12A40232u, 0x39DE3DC7u, 0x44507DD8u, 0x6F2A422Du, 0x684A78A5u, 0x43304750u,
    0x3EBE074Fu, 0x15C438BAu, 0x37EC0656u, 0x1C9639A3u, 0x611879BCu, 0x4A624649u,
    0x25480464u, 0x0E323B91u, 0x73BC7B8Eu, 0x58C6447Bu, 0x7AEE7A97u, 0x51944562u,
    0x2C1A057Du, 0x07603A88u, 0x22DA706Du, 0x09A04F98u, 0x742E0F87u, 0x5F543072u,
    0x7D7C0E9Eu, 0x5606316Bu, 0x2B887174u, 0x00F24E81u, 0x6FD80CACu, 0x44A23359u,
    0x392C7346u, 0x12564CB3u, 0x307E725Fu, 0x1B044DAAu, 0x668A0DB5u, 0x4DF03240u,
    0x4A9008C8u, 0x61EA373Du, 0x1C647722u, 0x371E48D7u, 0x1536763Bu, 0x3E4C49CEu,
    0x43C209D1u, 0x68B83624u, 0x07927409u, 0x2CE84BFCu, 0x51660BE3u, 0x7A1C3416u,
    0x58340AFAu, 0x734E350Fu, 0x0EC07510u, 0x25BA4AE5u, 0x45B4E0DAu, 0x6ECEDF2Fu,
    0x13409F30u, 0x383AA0C5u, 0x1A129E29u, 0x3168A1DCu, 0x4CE6E1C3u, 0x679CDE36u,
    0x08B69C1Bu, 0x23CCA3EEu, 0x5E42E3F1u, 0x7538DC04u, 0x5710E2E8u, 0x7C6ADD1Du,
    0x01E49D02u, 0x2A9EA2F7u, 0x2DFE987Fu, 0x0684A78Au, 0x7B0AE795u, 0x5070D860u,
    0x7258E68Cu, 0x5922D979u, 0x24AC9966u, 0x0FD6A693u, 0x60FCE4BEu, 0x4B86DB4Bu,
    0x36089B54u, 0x1D72A4A1u, 0x3F5A9A4Du, 0x1420A5B8u, 0x69AEE5A7u, 0x42D4DA52u,
    0x676E90B7u, 0x4C14AF42u, 0x319AEF5Du, 0x1AE0D0A8u, 0x38C8EE44u, 0x13B2D1B1u,
    0x6E3C91AEu, 0x4546AE5Bu, 0x2A6CEC76u, 0x0116D383u, 0x7C98939Cu, 0x57E2AC69u,
    0x75CA9285u, 0x5EB0AD70u, 0x233EED6Fu, 0x0844D29Au, 0x0F24E812u, 0x245ED7E7u,
    0x59D097F8u, 0x72AAA80Du, 0x508296E1u, 0x7BF8A914u, 0x0676E90Bu, 0x2D0CD6FEu,
    0x422694D3u, 0x695CAB26u, 0x14D2EB39u, 0x3FA8D4CCu, 0x1D80EA20u, 0x36FAD5D5u,
    0x4B7495CAu, 0x600EAA3Fu, 0x79274093u, 0x525D7F66u, 0x2FD33F79u, 0x04A9008Cu,
    0x26813E60u, 0x0DFB0195u, 0x7075418Au, 0x5B0F7E7Fu, 0x34253C52u, 0x1F5F03A7u,
    0x62D143B8u, 0x49AB7C4Du, 0x6B8342A1u, 0x40F97D54u, 0x3D773D4Bu, 0x160D02BEu,
    0x116D3836u, 0x3A1707C3u, 0x479947DCu, 0x6CE37829u, 0x4ECB46C5u, 0x65B17930u,
    0x183F392Fu, 0x334506DAu, 0x5C6F44F7u, 0x77157B02u, 0x0A9B3B1Du, 0x21E104E8u,
    0x03C93A04u, 0x28B305F1u, 0x553D45EEu, 0x7E477A1Bu, 0x5BFD30FEu, 0x70870F0Bu,
    0x0D094F14u, 0x267370E1u, 0x045B4E0Du, 0x2F2171F8u, 0x52AF31E7u, 0x79D50E12u,
    0x16FF4C3Fu, 0x3D8573CAu, 0x400B33D5u, 0x6B710C20u, 0x495932CCu, 0x62230D39u,
    0x1FAD4D26u, 0x34D772D3u, 0x33B7485Bu, 0x18CD77AEu, 0x654337B1u, 0x4E390844u,
    0x6C1136A8u, 0x476B095Du, 0x3AE54942u, 0x119F76B7u, 0x7EB5349Au, 0x55CF0B6Fu,
    0x28414B70u, 0x033B7485u, 0x21134A69u, 0x0A69759Cu, 0x77E73583u, 0x5C9D0A76u,
    0x3C93A049u, 0x17E99FBCu, 0x6A67DFA3u, 0x411DE056u, 0x6335DEBAu, 0x484FE14Fu,
    0x35C1A150u, 0x1EBB9EA5u, 0x7191DC88u, 0x5AEBE37Du, 0x2765A362u, 0x0C1F9C97u,
    0x2E37A27Bu, 0x054D9D8Eu, 0x78C3DD91u, 0x53B9E264u, 0x54D9D8ECu, 0x7FA3E719u,
    0x022DA706u, 0x295798F3u, 0x0B7FA61Fu, 0x200599EAu, 0x5D8BD9F5u, 0x76F1E600u,
    0x19DBA42Du, 0x32A19BD8u, 0x4F2FDBC7u, 0x6455E432u, 0x467DDADEu, 0x6D07E52Bu,
    0x1089A534u, 0x3BF39AC1u, 0x1E49D024u, 0x3533EFD1u, 0x48BDAFCEu, 0x63C7903Bu,
    0x41EFAED7u, 0x6A959122u, 0x171BD13Du, 0x3C61EEC8u, 0x534BACE5u, 0x78319310u,
    0x05BFD30Fu, 0x2EC5ECFAu, 0x0CEDD216u, 0x2797EDE3u, 0x5A19ADFCu, 0x71639209u,
    0x7603A881u, 0x5D799774u, 0x20F7D76Bu, 0x0B8DE89Eu, 0x29A5D672u, 0x02DFE987u,
    0x7F51A998u, 0x542B966Du, 0x3B01D440u, 0x107BEBB5u, 0x6DF5ABAAu, 0x468F945Fu,
    0x64A7AAB3u, 0x4FDD9546u, 0x3253D559u, 0x1929EAACu,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class LaneMappingLite {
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
    uint32_t pageSize() const { return 4096; }
    ~LaneMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceSinkMt: ring of formatted log records; oldest overwritten when full.
class FenceSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMappingLinear {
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
    uint32_t pageSize() const { return 4096; }
    ~EntryMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// NodeSinkShared: ring of formatted log records; oldest overwritten when full.
class NodeSinkShared {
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

} // namespace ath::platform
