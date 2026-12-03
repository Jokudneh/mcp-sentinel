// src/net/replication/replica_index_01ce.cpp
// ath engine 41.30-beta -- net/replication
#include <functional>
#include <array>
#include <algorithm>
#include <mutex>
#include <new>
#include <condition_variable>
#include "ath/ui/slot_pool_0172.h"

namespace ath::net {

static constexpr const char* kBuild_01ce = "41.30-beta";

// SocketActorMt: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct SocketActorMt {
    uint8_t team{};
    int32_t score{};
    int32_t flags{};
};
class FenceBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketActorMt(const SocketActorMt* base, const SocketActorMt* cur, size_t count, FenceBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
    }
    w.flush();
    return changed;
}

// CellTableMt: reflected CRC table for polynomial 0x686B0121.
static const uint32_t kCellTableMt[256] = {
    0x00000000u, 0x7BC83350u, 0x274664E3u, 0x5C8E57B3u, 0x4E8CC9C6u, 0x3544FA96u,
    0x69CAAD25u, 0x12029E75u, 0x4DCF91CFu, 0x3607A29Fu, 0x6A89F52Cu, 0x1141C67Cu,
    0x03435809u, 0x788B6B59u, 0x24053CEAu, 0x5FCD0FBAu, 0x4B4921DDu, 0x3081128Du,
    0x6C0F453Eu, 0x17C7766Eu, 0x05C5E81Bu, 0x7E0DDB4Bu, 0x22838CF8u, 0x594BBFA8u,
    0x0686B012u, 0x7D4E8342u, 0x21C0D4F1u, 0x5A08E7A1u, 0x480A79D4u, 0x33C24A84u,
    0x6F4C1D37u, 0x14842E67u, 0x464441F9u, 0x3D8C72A9u, 0x6102251Au, 0x1ACA164Au,
    0x08C8883Fu, 0x7300BB6Fu, 0x2F8EECDCu, 0x5446DF8Cu, 0x0B8BD036u, 0x7043E366u,
    0x2CCDB4D5u, 0x57058785u, 0x450719F0u, 0x3ECF2AA0u, 0x62417D13u, 0x19894E43u,
    0x0D0D6024u, 0x76C55374u, 0x2A4B04C7u, 0x51833797u, 0x4381A9E2u, 0x38499AB2u,
    0x64C7CD01u, 0x1F0FFE51u, 0x40C2F1EBu, 0x3B0AC2BBu, 0x67849508u, 0x1C4CA658u,
    0x0E4E382Du, 0x75860B7Du, 0x29085CCEu, 0x52C06F9Eu, 0x5C5E81B1u, 0x2796B2E1u,
    0x7B18E552u, 0x00D0D602u, 0x12D24877u, 0x691A7B27u, 0x35942C94u, 0x4E5C1FC4u,
    0x1191107Eu, 0x6A59232Eu, 0x36D7749Du, 0x4D1F47CDu, 0x5F1DD9B8u, 0x24D5EAE8u,
    0x785BBD5Bu, 0x03938E0Bu, 0x1717A06Cu, 0x6CDF933Cu, 0x3051C48Fu, 0x4B99F7DFu,
    0x599B69AAu, 0x22535AFAu, 0x7EDD0D49u, 0x05153E19u, 0x5AD831A3u, 0x211002F3u,
    0x7D9E5540u, 0x06566610u, 0x1454F865u, 0x6F9CCB35u, 0x33129C86u, 0x48DAAFD6u,
    0x1A1AC048u, 0x61D2F318u, 0x3D5CA4ABu, 0x469497FBu, 0x5496098Eu, 0x2F5E3ADEu,
    0x73D06D6Du, 0x08185E3Du, 0x57D55187u, 0x2C1D62D7u, 0x70933564u, 0x0B5B0634u,
    0x19599841u, 0x6291AB11u, 0x3E1FFCA2u, 0x45D7CFF2u, 0x5153E195u, 0x2A9BD2C5u,
    0x76158576u, 0x0DDDB626u, 0x1FDF2853u, 0x64171B03u, 0x38994CB0u, 0x43517FE0u,
    0x1C9C705Au, 0x6754430Au, 0x3BDA14B9u, 0x401227E9u, 0x5210B99Cu, 0x29D88ACCu,
    0x7556DD7Fu, 0x0E9EEE2Fu, 0x686B0121u, 0x13A33271u, 0x4F2D65C2u, 0x34E55692u,
    0x26E7C8E7u, 0x5D2FFBB7u, 0x01A1AC04u, 0x7A699F54u, 0x25A490EEu, 0x5E6CA3BEu,
    0x02E2F40Du, 0x792AC75Du, 0x6B285928u, 0x10E06A78u, 0x4C6E3DCBu, 0x37A60E9Bu,
    0x232220FCu, 0x58EA13ACu, 0x0464441Fu, 0x7FAC774Fu, 0x6DAEE93Au, 0x1666DA6Au,
    0x4AE88DD9u, 0x3120BE89u, 0x6EEDB133u, 0x15258263u, 0x49ABD5D0u, 0x3263E680u,
    0x206178F5u, 0x5BA94BA5u, 0x07271C16u, 0x7CEF2F46u, 0x2E2F40D8u, 0x55E77388u,
    0x0969243Bu, 0x72A1176Bu, 0x60A3891Eu, 0x1B6BBA4Eu, 0x47E5EDFDu, 0x3C2DDEADu,
    0x63E0D117u, 0x1828E247u, 0x44A6B5F4u, 0x3F6E86A4u, 0x2D6C18D1u, 0x56A42B81u,
    0x0A2A7C32u, 0x71E24F62u, 0x65666105u, 0x1EAE5255u, 0x422005E6u, 0x39E836B6u,
    0x2BEAA8C3u, 0x50229B93u, 0x0CACCC20u, 0x7764FF70u, 0x28A9F0CAu, 0x5361C39Au,
    0x0FEF9429u, 0x7427A779u, 0x6625390Cu, 0x1DED0A5Cu, 0x41635DEFu, 0x3AAB6EBFu,
    0x34358090u, 0x4FFDB3C0u, 0x1373E473u, 0x68BBD723u, 0x7AB94956u, 0x01717A06u,
    0x5DFF2DB5u, 0x26371EE5u, 0x79FA115Fu, 0x0232220Fu, 0x5EBC75BCu, 0x257446ECu,
    0x3776D899u, 0x4CBEEBC9u, 0x1030BC7Au, 0x6BF88F2Au, 0x7F7CA14Du, 0x04B4921Du,
    0x583AC5AEu, 0x23F2F6FEu, 0x31F0688Bu, 0x4A385BDBu, 0x16B60C68u, 0x6D7E3F38u,
    0x32B33082u, 0x497B03D2u, 0x15F55461u, 0x6E3D6731u, 0x7C3FF944u, 0x07F7CA14u,
    0x5B799DA7u, 0x20B1AEF7u, 0x7271C169u, 0x09B9F239u, 0x5537A58Au, 0x2EFF96DAu,
    0x3CFD08AFu, 0x47353BFFu, 0x1BBB6C4Cu, 0x60735F1Cu, 0x3FBE50A6u, 0x447663F6u,
    0x18F83445u, 0x63300715u, 0x71329960u, 0x0AFAAA30u, 0x5674FD83u, 0x2DBCCED3u,
    0x3938E0B4u, 0x42F0D3E4u, 0x1E7E8457u, 0x65B6B707u, 0x77B42972u, 0x0C7C1A22u,
    0x50F24D91u, 0x2B3A7EC1u, 0x74F7717Bu, 0x0F3F422Bu, 0x53B11598u, 0x287926C8u,
    0x3A7BB8BDu, 0x41B38BEDu, 0x1D3DDC5Eu, 0x66F5EF0Eu,
};
inline uint32_t crcCellTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SlotStatePacked : uint16_t {
    Ordered = 0,
    Kinematic = 1,
    None = 2,
    Unique = 12,
    Ready = 8,
    Sequenced = 10,
    Awake = 6,
    OneShot = 28,
    Locked = 9,
    Open = 36,
    Occluded = 11,
    Static = 44,
    Sensor = 24,
    Sleeping = 13,
    Resolved = 14,
    Visible = 15,
    Draining = 16,
    Staged = 17,
    Lost = 37,
    Dirty = 19,
    Queued = 20
};
inline const char* toString(SlotStatePacked v) {
    switch (v) {
        case SlotStatePacked::Ordered: return "Ordered";
        case SlotStatePacked::Kinematic: return "Kinematic";
        case SlotStatePacked::None: return "None";
        case SlotStatePacked::Unique: return "Unique";
        case SlotStatePacked::Ready: return "Ready";
        case SlotStatePacked::Sequenced: return "Sequenced";
        case SlotStatePacked::Awake: return "Awake";
        case SlotStatePacked::OneShot: return "OneShot";
        case SlotStatePacked::Locked: return "Locked";
        case SlotStatePacked::Open: return "Open";
        case SlotStatePacked::Occluded: return "Occluded";
        case SlotStatePacked::Static: return "Static";
        case SlotStatePacked::Sensor: return "Sensor";
        case SlotStatePacked::Sleeping: return "Sleeping";
        case SlotStatePacked::Resolved: return "Resolved";
        case SlotStatePacked::Visible: return "Visible";
        case SlotStatePacked::Draining: return "Draining";
        case SlotStatePacked::Staged: return "Staged";
        case SlotStatePacked::Lost: return "Lost";
        case SlotStatePacked::Dirty: return "Dirty";
        case SlotStatePacked::Queued: return "Queued";
    }
    return "?";
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeReader: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ProbeReader {
public:
    explicit ProbeReader(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7759051945847269025ull) >> 25) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// PacketActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct PacketActor {
    uint8_t tick{};
    int32_t stance{};
    uint16_t seq{};
    uint64_t anim{};
    uint64_t state{};
    uint8_t ammo{};
};
class ShardBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketActor(const PacketActor* base, const PacketActor* cur, size_t count, ShardBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
    }
    w.flush();
    return changed;
}

// TokenTable: reflected CRC table for polynomial 0x598DFF57.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x0AE493E9u, 0x15C927D2u, 0x1F2DB43Bu, 0x2B924FA4u, 0x2176DC4Du,
    0x3E5B6876u, 0x34BFFB9Fu, 0x57249F48u, 0x5DC00CA1u, 0x42EDB89Au, 0x48092B73u,
    0x7CB6D0ECu, 0x76524305u, 0x697FF73Eu, 0x639B64D7u, 0x1D52C03Fu, 0x17B653D6u,
    0x089BE7EDu, 0x027F7404u, 0x36C08F9Bu, 0x3C241C72u, 0x2309A849u, 0x29ED3BA0u,
    0x4A765F77u, 0x4092CC9Eu, 0x5FBF78A5u, 0x555BEB4Cu, 0x61E410D3u, 0x6B00833Au,
    0x742D3701u, 0x7EC9A4E8u, 0x3AA5807Eu, 0x30411397u, 0x2F6CA7ACu, 0x25883445u,
    0x1137CFDAu, 0x1BD35C33u, 0x04FEE808u, 0x0E1A7BE1u, 0x6D811F36u, 0x67658CDFu,
    0x784838E4u, 0x72ACAB0Du, 0x46135092u, 0x4CF7C37Bu, 0x53DA7740u, 0x593EE4A9u,
    0x27F74041u, 0x2D13D3A8u, 0x323E6793u, 0x38DAF47Au, 0x0C650FE5u, 0x06819C0Cu,
    0x19AC2837u, 0x1348BBDEu, 0x70D3DF09u, 0x7A374CE0u, 0x651AF8DBu, 0x6FFE6B32u,
    0x5B4190ADu, 0x51A50344u, 0x4E88B77Fu, 0x446C2496u, 0x754B00FCu, 0x7FAF9315u,
    0x6082272Eu, 0x6A66B4C7u, 0x5ED94F58u, 0x543DDCB1u, 0x4B10688Au, 0x41F4FB63u,
    0x226F9FB4u, 0x288B0C5Du, 0x37A6B866u, 0x3D422B8Fu, 0x09FDD010u, 0x031943F9u,
    0x1C34F7C2u, 0x16D0642Bu, 0x6819C0C3u, 0x62FD532Au, 0x7DD0E711u, 0x773474F8u,
    0x438B8F67u, 0x496F1C8Eu, 0x5642A8B5u, 0x5CA63B5Cu, 0x3F3D5F8Bu, 0x35D9CC62u,
    0x2AF47859u, 0x2010EBB0u, 0x14AF102Fu, 0x1E4B83C6u, 0x016637FDu, 0x0B82A414u,
    0x4FEE8082u, 0x450A136Bu, 0x5A27A750u, 0x50C334B9u, 0x647CCF26u, 0x6E985CCFu,
    0x71B5E8F4u, 0x7B517B1Du, 0x18CA1FCAu, 0x122E8C23u, 0x0D033818u, 0x07E7ABF1u,
    0x3358506Eu, 0x39BCC387u, 0x269177BCu, 0x2C75E455u, 0x52BC40BDu, 0x5858D354u,
    0x4775676Fu, 0x4D91F486u, 0x792E0F19u, 0x73CA9CF0u, 0x6CE728CBu, 0x6603BB22u,
    0x0598DFF5u, 0x0F7C4C1Cu, 0x1051F827u, 0x1AB56BCEu, 0x2E0A9051u, 0x24EE03B8u,
    0x3BC3B783u, 0x3127246Au, 0x598DFF57u, 0x53696CBEu, 0x4C44D885u, 0x46A04B6Cu,
    0x721FB0F3u, 0x78FB231Au, 0x67D69721u, 0x6D3204C8u, 0x0EA9601Fu, 0x044DF3F6u,
    0x1B6047CDu, 0x1184D424u, 0x253B2FBBu, 0x2FDFBC52u, 0x30F20869u, 0x3A169B80u,
    0x44DF3F68u, 0x4E3BAC81u, 0x511618BAu, 0x5BF28B53u, 0x6F4D70CCu, 0x65A9E325u,
    0x7A84571Eu, 0x7060C4F7u, 0x13FBA020u, 0x191F33C9u, 0x063287F2u, 0x0CD6141Bu,
    0x3869EF84u, 0x328D7C6Du, 0x2DA0C856u, 0x27445BBFu, 0x63287F29u, 0x69CCECC0u,
    0x76E158FBu, 0x7C05CB12u, 0x48BA308Du, 0x425EA364u, 0x5D73175Fu, 0x579784B6u,
    0x340CE061u, 0x3EE87388u, 0x21C5C7B3u, 0x2B21545Au, 0x1F9EAFC5u, 0x157A3C2Cu,
    0x0A578817u, 0x00B31BFEu, 0x7E7ABF16u, 0x749E2CFFu, 0x6BB398C4u, 0x61570B2Du,
    0x55E8F0B2u, 0x5F0C635Bu, 0x4021D760u, 0x4AC54489u, 0x295E205Eu, 0x23BAB3B7u,
    0x3C97078Cu, 0x36739465u, 0x02CC6FFAu, 0x0828FC13u, 0x17054828u, 0x1DE1DBC1u,
    0x2CC6FFABu, 0x26226C42u, 0x390FD879u, 0x33EB4B90u, 0x0754B00Fu, 0x0DB023E6u,
    0x129D97DDu, 0x18790434u, 0x7BE260E3u, 0x7106F30Au, 0x6E2B4731u, 0x64CFD4D8u,
    0x50702F47u, 0x5A94BCAEu, 0x45B90895u, 0x4F5D9B7Cu, 0x31943F94u, 0x3B70AC7Du,
    0x245D1846u, 0x2EB98BAFu, 0x1A067030u, 0x10E2E3D9u, 0x0FCF57E2u, 0x052BC40Bu,
    0x66B0A0DCu, 0x6C543335u, 0x7379870Eu, 0x799D14E7u, 0x4D22EF78u, 0x47C67C91u,
    0x58EBC8AAu, 0x520F5B43u, 0x16637FD5u, 0x1C87EC3Cu, 0x03AA5807u, 0x094ECBEEu,
    0x3DF13071u, 0x3715A398u, 0x283817A3u, 0x22DC844Au, 0x4147E09Du, 0x4BA37374u,
    0x548EC74Fu, 0x5E6A54A6u, 0x6AD5AF39u, 0x60313CD0u, 0x7F1C88EBu, 0x75F81B02u,
    0x0B31BFEAu, 0x01D52C03u, 0x1EF89838u, 0x141C0BD1u, 0x20A3F04Eu, 0x2A4763A7u,
    0x356AD79Cu, 0x3F8E4475u, 0x5C1520A2u, 0x56F1B34Bu, 0x49DC0770u, 0x43389499u,
    0x77876F06u, 0x7D63FCEFu, 0x624E48D4u, 0x68AADB3Du,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketEntityPacked: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SocketEntityPacked {
    uint16_t team{};
    uint8_t lod{};
    uint16_t entityId{};
    uint64_t ammo{};
    int32_t score{};
};
class VoiceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntityPacked(const SocketEntityPacked* base, const SocketEntityPacked* cur, size_t count, VoiceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 8);
    }
    w.flush();
    return changed;
}

class LayerWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class ProbeReaderStable {
public:
    ProbeReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct SocketMsg {
    uint32_t entityId{};
    uint8_t ping{};
    uint32_t score{};
    float posZ{};
    uint16_t stance{};
    float posX{};
    float velZ{};
    int32_t lod{};
};
inline void write(LayerWriter& w, const SocketMsg& s) {
    w.writeVarint(0xB40F);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(ProbeReaderStable& r, SocketMsg& s) {
    if (r.readVarint() != 0xB40Fu) return false;
    s.entityId = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

// SocketEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct SocketEntity {
    int32_t tick{};
    int32_t ammo{};
    uint64_t mask{};
};
class TokenBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntity(const SocketEntity* base, const SocketEntity* cur, size_t count, TokenBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

// ChunkEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ChunkEntity {
    uint8_t seq{};
    uint8_t ping{};
    uint64_t entityId{};
    uint64_t weapon{};
    uint32_t stance{};
    uint32_t health{};
};
class BoneBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkEntity(const ChunkEntity* base, const ChunkEntity* cur, size_t count, BoneBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

class SpanWriterFast {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class SlotReaderOrdered {
public:
    SlotReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct BoneMsgLocal {
    float posX{};
    uint64_t entityId{};
    uint64_t score{};
    float posZ{};
    uint32_t mask{};
};
inline void write(SpanWriterFast& w, const BoneMsgLocal& s) {
    w.writeVarint(0xB2BB);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
}
inline bool read(SlotReaderOrdered& r, BoneMsgLocal& s) {
    if (r.readVarint() != 0xB2BBu) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.mask = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// AnchorTableLite: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class AnchorTableLite {
public:
    explicit AnchorTableLite(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2898848110631257567ull) >> 38) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// CellReaderShared: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CellReaderShared {
public:
    explicit CellReaderShared(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5209105796031878713ull) >> 36) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// ContactTable: reflected CRC table for polynomial 0xEB208115.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x228FF769u, 0x451FEED2u, 0x679019BBu, 0x8A3FDDA4u, 0xA8B02ACDu,
    0xCF203376u, 0xEDAFC41Fu, 0xC23EB963u, 0xE0B14E0Au, 0x872157B1u, 0xA5AEA0D8u,
    0x480164C7u, 0x6A8E93AEu, 0x0D1E8A15u, 0x2F917D7Cu, 0x523C70EDu, 0x70B38784u,
    0x17239E3Fu, 0x35AC6956u, 0xD803AD49u, 0xFA8C5A20u, 0x9D1C439Bu, 0xBF93B4F2u,
    0x9002C98Eu, 0xB28D3EE7u, 0xD51D275Cu, 0xF792D035u, 0x1A3D142Au, 0x38B2E343u,
    0x5F22FAF8u, 0x7DAD0D91u, 0xA478E1DAu, 0x86F716B3u, 0xE1670F08u, 0xC3E8F861u,
    0x2E473C7Eu, 0x0CC8CB17u, 0x6B58D2ACu, 0x49D725C5u, 0x664658B9u, 0x44C9AFD0u,
    0x2359B66Bu, 0x01D64102u, 0xEC79851Du, 0xCEF67274u, 0xA9666BCFu, 0x8BE99CA6u,
    0xF6449137u, 0xD4CB665Eu, 0xB35B7FE5u, 0x91D4888Cu, 0x7C7B4C93u, 0x5EF4BBFAu,
    0x3964A241u, 0x1BEB5528u, 0x347A2854u, 0x16F5DF3Du, 0x7165C686u, 0x53EA31EFu,
    0xBE45F5F0u, 0x9CCA0299u, 0xFB5A1B22u, 0xD9D5EC4Bu, 0x9EB0C19Fu, 0xBC3F36F6u,
    0xDBAF2F4Du, 0xF920D824u, 0x148F1C3Bu, 0x3600EB52u, 0x5190F2E9u, 0x731F0580u,
    0x5C8E78FCu, 0x7E018F95u, 0x1991962Eu, 0x3B1E6147u, 0xD6B1A558u, 0xF43E5231u,
    0x93AE4B8Au, 0xB121BCE3u, 0xCC8CB172u, 0xEE03461Bu, 0x89935FA0u, 0xAB1CA8C9u,
    0x46B36CD6u, 0x643C9BBFu, 0x03AC8204u, 0x2123756Du, 0x0EB20811u, 0x2C3DFF78u,
    0x4BADE6C3u, 0x692211AAu, 0x848DD5B5u, 0xA60222DCu, 0xC1923B67u, 0xE31DCC0Eu,
    0x3AC82045u, 0x1847D72Cu, 0x7FD7CE97u, 0x5D5839FEu, 0xB0F7FDE1u, 0x92780A88u,
    0xF5E81333u, 0xD767E45Au, 0xF8F69926u, 0xDA796E4Fu, 0xBDE977F4u, 0x9F66809Du,
    0x72C94482u, 0x5046B3EBu, 0x37D6AA50u, 0x15595D39u, 0x68F450A8u, 0x4A7BA7C1u,
    0x2DEBBE7Au, 0x0F644913u, 0xE2CB8D0Cu, 0xC0447A65u, 0xA7D463DEu, 0x855B94B7u,
    0xAACAE9CBu, 0x88451EA2u, 0xEFD50719u, 0xCD5AF070u, 0x20F5346Fu, 0x027AC306u,
    0x65EADABDu, 0x47652DD4u, 0xEB208115u, 0xC9AF767Cu, 0xAE3F6FC7u, 0x8CB098AEu,
    0x611F5CB1u, 0x4390ABD8u, 0x2400B263u, 0x068F450Au, 0x291E3876u, 0x0B91CF1Fu,
    0x6C01D6A4u, 0x4E8E21CDu, 0xA321E5D2u, 0x81AE12BBu, 0xE63E0B00u, 0xC4B1FC69u,
    0xB91CF1F8u, 0x9B930691u, 0xFC031F2Au, 0xDE8CE843u, 0x33232C5Cu, 0x11ACDB35u,
    0x763CC28Eu, 0x54B335E7u, 0x7B22489Bu, 0x59ADBFF2u, 0x3E3DA649u, 0x1CB25120u,
    0xF11D953Fu, 0xD3926256u, 0xB4027BEDu, 0x968D8C84u, 0x4F5860CFu, 0x6DD797A6u,
    0x0A478E1Du, 0x28C87974u, 0xC567BD6Bu, 0xE7E84A02u, 0x807853B9u, 0xA2F7A4D0u,
    0x8D66D9ACu, 0xAFE92EC5u, 0xC879377Eu, 0xEAF6C017u, 0x07590408u, 0x25D6F361u,
    0x4246EADAu, 0x60C91DB3u, 0x1D641022u, 0x3FEBE74Bu, 0x587BFEF0u, 0x7AF40999u,
    0x975BCD86u, 0xB5D43AEFu, 0xD2442354u, 0xF0CBD43Du, 0xDF5AA941u, 0xFDD55E28u,
    0x9A454793u, 0xB8CAB0FAu, 0x556574E5u, 0x77EA838Cu, 0x107A9A37u, 0x32F56D5Eu,
    0x7590408Au, 0x571FB7E3u, 0x308FAE58u, 0x12005931u, 0xFFAF9D2Eu, 0xDD206A47u,
    0xBAB073FCu, 0x983F8495u, 0xB7AEF9E9u, 0x95210E80u, 0xF2B1173Bu, 0xD03EE052u,
    0x3D91244Du, 0x1F1ED324u, 0x788ECA9Fu, 0x5A013DF6u, 0x27AC3067u, 0x0523C70Eu,
    0x62B3DEB5u, 0x403C29DCu, 0xAD93EDC3u, 0x8F1C1AAAu, 0xE88C0311u, 0xCA03F478u,
    0xE5928904u, 0xC71D7E6Du, 0xA08D67D6u, 0x820290BFu, 0x6FAD54A0u, 0x4D22A3C9u,
    0x2AB2BA72u, 0x083D4D1Bu, 0xD1E8A150u, 0xF3675639u, 0x94F74F82u, 0xB678B8EBu,
    0x5BD77CF4u, 0x79588B9Du, 0x1EC89226u, 0x3C47654Fu, 0x13D61833u, 0x3159EF5Au,
    0x56C9F6E1u, 0x74460188u, 0x99E9C597u, 0xBB6632FEu, 0xDCF62B45u, 0xFE79DC2Cu,
    0x83D4D1BDu, 0xA15B26D4u, 0xC6CB3F6Fu, 0xE444C806u, 0x09EB0C19u, 0x2B64FB70u,
    0x4CF4E2CBu, 0x6E7B15A2u, 0x41EA68DEu, 0x63659FB7u, 0x04F5860Cu, 0x267A7165u,
    0xCBD5B57Au, 0xE95A4213u, 0x8ECA5BA8u, 0xAC45ACC1u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

} // namespace ath::net
