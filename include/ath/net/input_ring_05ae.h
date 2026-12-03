// include/ath/net/input_ring_05ae.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <new>
#include <cstdlib>
#include <functional>
#include <vector>
#include <cmath>
#include <cstring>

namespace ath::net {

static constexpr const char* kBuild_05ae = "41.30-beta";

// PixelActorEx: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct PixelActorEx {
    int32_t ping{};
    uint16_t armor{};
    int32_t anim{};
    uint64_t stance{};
};
class BucketBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelActorEx(const PixelActorEx* base, const PixelActorEx* cur, size_t count, BucketBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
}

// BucketEntityDense: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct BucketEntityDense {
    uint32_t team{};
    uint8_t weapon{};
    uint8_t armor{};
};
class SocketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketEntityDense(const BucketEntityDense* base, const BucketEntityDense* cur, size_t count, SocketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
    }
    w.flush();
    return changed;
}

// FrameTableEx: reflected CRC table for polynomial 0xB25CB2C3.
static const uint32_t kFrameTableEx[256] = {
    0x00000000u, 0x47EDCFBBu, 0x8FDB9F76u, 0xC83650CDu, 0x7B0E5B6Bu, 0x3CE394D0u,
    0xF4D5C41Du, 0xB3380BA6u, 0xF61CB6D6u, 0xB1F1796Du, 0x79C729A0u, 0x3E2AE61Bu,
    0x8D12EDBDu, 0xCAFF2206u, 0x02C972CBu, 0x4524BD70u, 0x8880082Bu, 0xCF6DC790u,
    0x075B975Du, 0x40B658E6u, 0xF38E5340u, 0xB4639CFBu, 0x7C55CC36u, 0x3BB8038Du,
    0x7E9CBEFDu, 0x39717146u, 0xF147218Bu, 0xB6AAEE30u, 0x0592E596u, 0x427F2A2Du,
    0x8A497AE0u, 0xCDA4B55Bu, 0x75B975D1u, 0x3254BA6Au, 0xFA62EAA7u, 0xBD8F251Cu,
    0x0EB72EBAu, 0x495AE101u, 0x816CB1CCu, 0xC6817E77u, 0x83A5C307u, 0xC4480CBCu,
    0x0C7E5C71u, 0x4B9393CAu, 0xF8AB986Cu, 0xBF4657D7u, 0x7770071Au, 0x309DC8A1u,
    0xFD397DFAu, 0xBAD4B241u, 0x72E2E28Cu, 0x350F2D37u, 0x86372691u, 0xC1DAE92Au,
    0x09ECB9E7u, 0x4E01765Cu, 0x0B25CB2Cu, 0x4CC80497u, 0x84FE545Au, 0xC3139BE1u,
    0x702B9047u, 0x37C65FFCu, 0xFFF00F31u, 0xB81DC08Au, 0xEB72EBA2u, 0xAC9F2419u,
    0x64A974D4u, 0x2344BB6Fu, 0x907CB0C9u, 0xD7917F72u, 0x1FA72FBFu, 0x584AE004u,
    0x1D6E5D74u, 0x5A8392CFu, 0x92B5C202u, 0xD5580DB9u, 0x6660061Fu, 0x218DC9A4u,
    0xE9BB9969u, 0xAE5656D2u, 0x63F2E389u, 0x241F2C32u, 0xEC297CFFu, 0xABC4B344u,
    0x18FCB8E2u, 0x5F117759u, 0x97272794u, 0xD0CAE82Fu, 0x95EE555Fu, 0xD2039AE4u,
    0x1A35CA29u, 0x5DD80592u, 0xEEE00E34u, 0xA90DC18Fu, 0x613B9142u, 0x26D65EF9u,
    0x9ECB9E73u, 0xD92651C8u, 0x11100105u, 0x56FDCEBEu, 0xE5C5C518u, 0xA2280AA3u,
    0x6A1E5A6Eu, 0x2DF395D5u, 0x68D728A5u, 0x2F3AE71Eu, 0xE70CB7D3u, 0xA0E17868u,
    0x13D973CEu, 0x5434BC75u, 0x9C02ECB8u, 0xDBEF2303u, 0x164B9658u, 0x51A659E3u,
    0x9990092Eu, 0xDE7DC695u, 0x6D45CD33u, 0x2AA80288u, 0xE29E5245u, 0xA5739DFEu,
    0xE057208Eu, 0xA7BAEF35u, 0x6F8CBFF8u, 0x28617043u, 0x9B597BE5u, 0xDCB4B45Eu,
    0x1482E493u, 0x536F2B28u, 0xB25CB2C3u, 0xF5B17D78u, 0x3D872DB5u, 0x7A6AE20Eu,
    0xC952E9A8u, 0x8EBF2613u, 0x468976DEu, 0x0164B965u, 0x44400415u, 0x03ADCBAEu,
    0xCB9B9B63u, 0x8C7654D8u, 0x3F4E5F7Eu, 0x78A390C5u, 0xB095C008u, 0xF7780FB3u,
    0x3ADCBAE8u, 0x7D317553u, 0xB507259Eu, 0xF2EAEA25u, 0x41D2E183u, 0x063F2E38u,
    0xCE097EF5u, 0x89E4B14Eu, 0xCCC00C3Eu, 0x8B2DC385u, 0x431B9348u, 0x04F65CF3u,
    0xB7CE5755u, 0xF02398EEu, 0x3815C823u, 0x7FF80798u, 0xC7E5C712u, 0x800808A9u,
    0x483E5864u, 0x0FD397DFu, 0xBCEB9C79u, 0xFB0653C2u, 0x3330030Fu, 0x74DDCCB4u,
    0x31F971C4u, 0x7614BE7Fu, 0xBE22EEB2u, 0xF9CF2109u, 0x4AF72AAFu, 0x0D1AE514u,
    0xC52CB5D9u, 0x82C17A62u, 0x4F65CF39u, 0x08880082u, 0xC0BE504Fu, 0x87539FF4u,
    0x346B9452u, 0x73865BE9u, 0xBBB00B24u, 0xFC5DC49Fu, 0xB97979EFu, 0xFE94B654u,
    0x36A2E699u, 0x714F2922u, 0xC2772284u, 0x859AED3Fu, 0x4DACBDF2u, 0x0A417249u,
    0x592E5961u, 0x1EC396DAu, 0xD6F5C617u, 0x911809ACu, 0x2220020Au, 0x65CDCDB1u,
    0xADFB9D7Cu, 0xEA1652C7u, 0xAF32EFB7u, 0xE8DF200Cu, 0x20E970C1u, 0x6704BF7Au,
    0xD43CB4DCu, 0x93D17B67u, 0x5BE72BAAu, 0x1C0AE411u, 0xD1AE514Au, 0x96439EF1u,
    0x5E75CE3Cu, 0x19980187u, 0xAAA00A21u, 0xED4DC59Au, 0x257B9557u, 0x62965AECu,
    0x27B2E79Cu, 0x605F2827u, 0xA86978EAu, 0xEF84B751u, 0x5CBCBCF7u, 0x1B51734Cu,
    0xD3672381u, 0x948AEC3Au, 0x2C972CB0u, 0x6B7AE30Bu, 0xA34CB3C6u, 0xE4A17C7Du,
    0x579977DBu, 0x1074B860u, 0xD842E8ADu, 0x9FAF2716u, 0xDA8B9A66u, 0x9D6655DDu,
    0x55500510u, 0x12BDCAABu, 0xA185C10Du, 0xE6680EB6u, 0x2E5E5E7Bu, 0x69B391C0u,
    0xA417249Bu, 0xE3FAEB20u, 0x2BCCBBEDu, 0x6C217456u, 0xDF197FF0u, 0x98F4B04Bu,
    0x50C2E086u, 0x172F2F3Du, 0x520B924Du, 0x15E65DF6u, 0xDDD00D3Bu, 0x9A3DC280u,
    0x2905C926u, 0x6EE8069Du, 0xA6DE5650u, 0xE13399EBu,
};
inline uint32_t crcFrameTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class NodeModeLocal : uint16_t {
    Dynamic = 0,
    Predicted = 1,
    Authoritative = 2,
    Streaming = 3,
    Kinematic = 4,
    Dirty = 5,
    Late = 6,
    Resident = 7,
    Closed = 16,
    Unique = 9,
    Shared = 10,
    Acked = 11,
    Visible = 24
};
inline const char* toString(NodeModeLocal v) {
    switch (v) {
        case NodeModeLocal::Dynamic: return "Dynamic";
        case NodeModeLocal::Predicted: return "Predicted";
        case NodeModeLocal::Authoritative: return "Authoritative";
        case NodeModeLocal::Streaming: return "Streaming";
        case NodeModeLocal::Kinematic: return "Kinematic";
        case NodeModeLocal::Dirty: return "Dirty";
        case NodeModeLocal::Late: return "Late";
        case NodeModeLocal::Resident: return "Resident";
        case NodeModeLocal::Closed: return "Closed";
        case NodeModeLocal::Unique: return "Unique";
        case NodeModeLocal::Shared: return "Shared";
        case NodeModeLocal::Acked: return "Acked";
        case NodeModeLocal::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::net
