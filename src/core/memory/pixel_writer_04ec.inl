// src/core/memory/pixel_writer_04ec.inl
// ath engine 41.30-beta -- core/memory
#include <new>
#include <functional>
#include <string>
#include <memory>
#include <cmath>
#include <utility>
#include <cstddef>
#include "ath/ui/anchor_mixer_040f.h"
#include "ath/core/pixel_writer_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_04ec = "41.30-beta";

// TileSet: bump allocator, reset per frame; never frees individual allocations.
class TileSet {
public:
    explicit TileSet(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TileSet() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// RegionTable: reflected CRC table for polynomial 0x563399DB.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x4728EF64u, 0x2236ED7Fu, 0x651E021Bu, 0x446DDAFEu, 0x0345359Au,
    0x665B3781u, 0x2173D8E5u, 0x24BC864Bu, 0x6394692Fu, 0x068A6B34u, 0x41A28450u,
    0x60D15CB5u, 0x27F9B3D1u, 0x42E7B1CAu, 0x05CF5EAEu, 0x49790C96u, 0x0E51E3F2u,
    0x6B4FE1E9u, 0x2C670E8Du, 0x0D14D668u, 0x4A3C390Cu, 0x2F223B17u, 0x680AD473u,
    0x6DC58ADDu, 0x2AED65B9u, 0x4FF367A2u, 0x08DB88C6u, 0x29A85023u, 0x6E80BF47u,
    0x0B9EBD5Cu, 0x4CB65238u, 0x3E952A9Bu, 0x79BDC5FFu, 0x1CA3C7E4u, 0x5B8B2880u,
    0x7AF8F065u, 0x3DD01F01u, 0x58CE1D1Au, 0x1FE6F27Eu, 0x1A29ACD0u, 0x5D0143B4u,
    0x381F41AFu, 0x7F37AECBu, 0x5E44762Eu, 0x196C994Au, 0x7C729B51u, 0x3B5A7435u,
    0x77EC260Du, 0x30C4C969u, 0x55DACB72u, 0x12F22416u, 0x3381FCF3u, 0x74A91397u,
    0x11B7118Cu, 0x569FFEE8u, 0x5350A046u, 0x14784F22u, 0x71664D39u, 0x364EA25Du,
    0x173D7AB8u, 0x501595DCu, 0x350B97C7u, 0x722378A3u, 0x7D2A5536u, 0x3A02BA52u,
    0x5F1CB849u, 0x1834572Du, 0x39478FC8u, 0x7E6F60ACu, 0x1B7162B7u, 0x5C598DD3u,
    0x5996D37Du, 0x1EBE3C19u, 0x7BA03E02u, 0x3C88D166u, 0x1DFB0983u, 0x5AD3E6E7u,
    0x3FCDE4FCu, 0x78E50B98u, 0x345359A0u, 0x737BB6C4u, 0x1665B4DFu, 0x514D5BBBu,
    0x703E835Eu, 0x37166C3Au, 0x52086E21u, 0x15208145u, 0x10EFDFEBu, 0x57C7308Fu,
    0x32D93294u, 0x75F1DDF0u, 0x54820515u, 0x13AAEA71u, 0x76B4E86Au, 0x319C070Eu,
    0x43BF7FADu, 0x049790C9u, 0x618992D2u, 0x26A17DB6u, 0x07D2A553u, 0x40FA4A37u,
    0x25E4482Cu, 0x62CCA748u, 0x6703F9E6u, 0x202B1682u, 0x45351499u, 0x021DFBFDu,
    0x236E2318u, 0x6446CC7Cu, 0x0158CE67u, 0x46702103u, 0x0AC6733Bu, 0x4DEE9C5Fu,
    0x28F09E44u, 0x6FD87120u, 0x4EABA9C5u, 0x098346A1u, 0x6C9D44BAu, 0x2BB5ABDEu,
    0x2E7AF570u, 0x69521A14u, 0x0C4C180Fu, 0x4B64F76Bu, 0x6A172F8Eu, 0x2D3FC0EAu,
    0x4821C2F1u, 0x0F092D95u, 0x563399DBu, 0x111B76BFu, 0x740574A4u, 0x332D9BC0u,
    0x125E4325u, 0x5576AC41u, 0x3068AE5Au, 0x7740413Eu, 0x728F1F90u, 0x35A7F0F4u,
    0x50B9F2EFu, 0x17911D8Bu, 0x36E2C56Eu, 0x71CA2A0Au, 0x14D42811u, 0x53FCC775u,
    0x1F4A954Du, 0x58627A29u, 0x3D7C7832u, 0x7A549756u, 0x5B274FB3u, 0x1C0FA0D7u,
    0x7911A2CCu, 0x3E394DA8u, 0x3BF61306u, 0x7CDEFC62u, 0x19C0FE79u, 0x5EE8111Du,
    0x7F9BC9F8u, 0x38B3269Cu, 0x5DAD2487u, 0x1A85CBE3u, 0x68A6B340u, 0x2F8E5C24u,
    0x4A905E3Fu, 0x0DB8B15Bu, 0x2CCB69BEu, 0x6BE386DAu, 0x0EFD84C1u, 0x49D56BA5u,
    0x4C1A350Bu, 0x0B32DA6Fu, 0x6E2CD874u, 0x29043710u, 0x0877EFF5u, 0x4F5F0091u,
    0x2A41028Au, 0x6D69EDEEu, 0x21DFBFD6u, 0x66F750B2u, 0x03E952A9u, 0x44C1BDCDu,
    0x65B26528u, 0x229A8A4Cu, 0x47848857u, 0x00AC6733u, 0x0563399Du, 0x424BD6F9u,
    0x2755D4E2u, 0x607D3B86u, 0x410EE363u, 0x06260C07u, 0x63380E1Cu, 0x2410E178u,
    0x2B19CCEDu, 0x6C312389u, 0x092F2192u, 0x4E07CEF6u, 0x6F741613u, 0x285CF977u,
    0x4D42FB6Cu, 0x0A6A1408u, 0x0FA54AA6u, 0x488DA5C2u, 0x2D93A7D9u, 0x6ABB48BDu,
    0x4BC89058u, 0x0CE07F3Cu, 0x69FE7D27u, 0x2ED69243u, 0x6260C07Bu, 0x25482F1Fu,
    0x40562D04u, 0x077EC260u, 0x260D1A85u, 0x6125F5E1u, 0x043BF7FAu, 0x4313189Eu,
    0x46DC4630u, 0x01F4A954u, 0x64EAAB4Fu, 0x23C2442Bu, 0x02B19CCEu, 0x459973AAu,
    0x208771B1u, 0x67AF9ED5u, 0x158CE676u, 0x52A40912u, 0x37BA0B09u, 0x7092E46Du,
    0x51E13C88u, 0x16C9D3ECu, 0x73D7D1F7u, 0x34FF3E93u, 0x3130603Du, 0x76188F59u,
    0x13068D42u, 0x542E6226u, 0x755DBAC3u, 0x327555A7u, 0x576B57BCu, 0x1043B8D8u,
    0x5CF5EAE0u, 0x1BDD0584u, 0x7EC3079Fu, 0x39EBE8FBu, 0x1898301Eu, 0x5FB0DF7Au,
    0x3AAEDD61u, 0x7D863205u, 0x78496CABu, 0x3F6183CFu, 0x5A7F81D4u, 0x1D576EB0u,
    0x3C24B655u, 0x7B0C5931u, 0x1E125B2Au, 0x593AB44Eu,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeListStable: bump allocator, reset per frame; never frees individual allocations.
class ProbeListStable {
public:
    explicit ProbeListStable(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeListStable() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashPacketMixSparse(const void* data, size_t n, uint32_t seed = 0x230A2FB2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6AB26943u; k = (k << 14) | (k >> 18); k *= 0xBAF53BD5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB10C560Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6AB26943u; t = (t << 14) | (t >> 18); t *= 0xBAF53BD5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PacketState : uint16_t {
    Active = 0,
    Unreliable = 4,
    Faded = 5,
    Dirty = 6,
    Duplicate = 8,
    Sequenced = 20,
    Streaming = 24,
    Acked = 7,
    Staged = 9,
    Looping = 10,
    Ordered = 21,
    Reliable = 44
};
inline const char* toString(PacketState v) {
    switch (v) {
        case PacketState::Active: return "Active";
        case PacketState::Unreliable: return "Unreliable";
        case PacketState::Faded: return "Faded";
        case PacketState::Dirty: return "Dirty";
        case PacketState::Duplicate: return "Duplicate";
        case PacketState::Sequenced: return "Sequenced";
        case PacketState::Streaming: return "Streaming";
        case PacketState::Acked: return "Acked";
        case PacketState::Staged: return "Staged";
        case PacketState::Looping: return "Looping";
        case PacketState::Ordered: return "Ordered";
        case PacketState::Reliable: return "Reliable";
    }
    return "?";
}

inline uint32_t hashFenceMixFast(const void* data, size_t n, uint32_t seed = 0x83A8E606u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8A1B2A5Bu; k = (k << 13) | (k >> 19); k *= 0xC1EC0127u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x54EB8347u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8A1B2A5Bu; t = (t << 13) | (t >> 19); t *= 0xC1EC0127u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketHeapLocal: bump allocator, reset per frame; never frees individual allocations.
class BucketHeapLocal {
public:
    explicit BucketHeapLocal(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BucketHeapLocal() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// LaneSinkFast: ring of formatted log records; oldest overwritten when full.
class LaneSinkFast {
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

// VoiceTableLinear: reflected CRC table for polynomial 0x3023F291.
static const uint32_t kVoiceTableLinear[256] = {
    0x00000000u, 0x1C366F88u, 0x386CDF10u, 0x245AB098u, 0x109E5B03u, 0x0CA8348Bu,
    0x28F28413u, 0x34C4EB9Bu, 0x213CB606u, 0x3D0AD98Eu, 0x19506916u, 0x0566069Eu,
    0x31A2ED05u, 0x2D94828Du, 0x09CE3215u, 0x15F85D9Du, 0x223E892Fu, 0x3E08E6A7u,
    0x1A52563Fu, 0x066439B7u, 0x32A0D22Cu, 0x2E96BDA4u, 0x0ACC0D3Cu, 0x16FA62B4u,
    0x03023F29u, 0x1F3450A1u, 0x3B6EE039u, 0x27588FB1u, 0x139C642Au, 0x0FAA0BA2u,
    0x2BF0BB3Au, 0x37C6D4B2u, 0x243AF77Du, 0x380C98F5u, 0x1C56286Du, 0x006047E5u,
    0x34A4AC7Eu, 0x2892C3F6u, 0x0CC8736Eu, 0x10FE1CE6u, 0x0506417Bu, 0x19302EF3u,
    0x3D6A9E6Bu, 0x215CF1E3u, 0x15981A78u, 0x09AE75F0u, 0x2DF4C568u, 0x31C2AAE0u,
    0x06047E52u, 0x1A3211DAu, 0x3E68A142u, 0x225ECECAu, 0x169A2551u, 0x0AAC4AD9u,
    0x2EF6FA41u, 0x32C095C9u, 0x2738C854u, 0x3B0EA7DCu, 0x1F541744u, 0x036278CCu,
    0x37A69357u, 0x2B90FCDFu, 0x0FCA4C47u, 0x13FC23CFu, 0x28320BD9u, 0x34046451u,
    0x105ED4C9u, 0x0C68BB41u, 0x38AC50DAu, 0x249A3F52u, 0x00C08FCAu, 0x1CF6E042u,
    0x090EBDDFu, 0x1538D257u, 0x316262CFu, 0x2D540D47u, 0x1990E6DCu, 0x05A68954u,
    0x21FC39CCu, 0x3DCA5644u, 0x0A0C82F6u, 0x163AED7Eu, 0x32605DE6u, 0x2E56326Eu,
    0x1A92D9F5u, 0x06A4B67Du, 0x22FE06E5u, 0x3EC8696Du, 0x2B3034F0u, 0x37065B78u,
    0x135CEBE0u, 0x0F6A8468u, 0x3BAE6FF3u, 0x2798007Bu, 0x03C2B0E3u, 0x1FF4DF6Bu,
    0x0C08FCA4u, 0x103E932Cu, 0x346423B4u, 0x28524C3Cu, 0x1C96A7A7u, 0x00A0C82Fu,
    0x24FA78B7u, 0x38CC173Fu, 0x2D344AA2u, 0x3102252Au, 0x155895B2u, 0x096EFA3Au,
    0x3DAA11A1u, 0x219C7E29u, 0x05C6CEB1u, 0x19F0A139u, 0x2E36758Bu, 0x32001A03u,
    0x165AAA9Bu, 0x0A6CC513u, 0x3EA82E88u, 0x229E4100u, 0x06C4F198u, 0x1AF29E10u,
    0x0F0AC38Du, 0x133CAC05u, 0x37661C9Du, 0x2B507315u, 0x1F94988Eu, 0x03A2F706u,
    0x27F8479Eu, 0x3BCE2816u, 0x3023F291u, 0x2C159D19u, 0x084F2D81u, 0x14794209u,
    0x20BDA992u, 0x3C8BC61Au, 0x18D17682u, 0x04E7190Au, 0x111F4497u, 0x0D292B1Fu,
    0x29739B87u, 0x3545F40Fu, 0x01811F94u, 0x1DB7701Cu, 0x39EDC084u, 0x25DBAF0Cu,
    0x121D7BBEu, 0x0E2B1436u, 0x2A71A4AEu, 0x3647CB26u, 0x028320BDu, 0x1EB54F35u,
    0x3AEFFFADu, 0x26D99025u, 0x3321CDB8u, 0x2F17A230u, 0x0B4D12A8u, 0x177B7D20u,
    0x23BF96BBu, 0x3F89F933u, 0x1BD349ABu, 0x07E52623u, 0x141905ECu, 0x082F6A64u,
    0x2C75DAFCu, 0x3043B574u, 0x04875EEFu, 0x18B13167u, 0x3CEB81FFu, 0x20DDEE77u,
    0x3525B3EAu, 0x2913DC62u, 0x0D496CFAu, 0x117F0372u, 0x25BBE8E9u, 0x398D8761u,
    0x1DD737F9u, 0x01E15871u, 0x36278CC3u, 0x2A11E34Bu, 0x0E4B53D3u, 0x127D3C5Bu,
    0x26B9D7C0u, 0x3A8FB848u, 0x1ED508D0u, 0x02E36758u, 0x171B3AC5u, 0x0B2D554Du,
    0x2F77E5D5u, 0x33418A5Du, 0x078561C6u, 0x1BB30E4Eu, 0x3FE9BED6u, 0x23DFD15Eu,
    0x1811F948u, 0x042796C0u, 0x207D2658u, 0x3C4B49D0u, 0x088FA24Bu, 0x14B9CDC3u,
    0x30E37D5Bu, 0x2CD512D3u, 0x392D4F4Eu, 0x251B20C6u, 0x0141905Eu, 0x1D77FFD6u,
    0x29B3144Du, 0x35857BC5u, 0x11DFCB5Du, 0x0DE9A4D5u, 0x3A2F7067u, 0x26191FEFu,
    0x0243AF77u, 0x1E75C0FFu, 0x2AB12B64u, 0x368744ECu, 0x12DDF474u, 0x0EEB9BFCu,
    0x1B13C661u, 0x0725A9E9u, 0x237F1971u, 0x3F4976F9u, 0x0B8D9D62u, 0x17BBF2EAu,
    0x33E14272u, 0x2FD72DFAu, 0x3C2B0E35u, 0x201D61BDu, 0x0447D125u, 0x1871BEADu,
    0x2CB55536u, 0x30833ABEu, 0x14D98A26u, 0x08EFE5AEu, 0x1D17B833u, 0x0121D7BBu,
    0x257B6723u, 0x394D08ABu, 0x0D89E330u, 0x11BF8CB8u, 0x35E53C20u, 0x29D353A8u,
    0x1E15871Au, 0x0223E892u, 0x2679580Au, 0x3A4F3782u, 0x0E8BDC19u, 0x12BDB391u,
    0x36E70309u, 0x2AD16C81u, 0x3F29311Cu, 0x231F5E94u, 0x0745EE0Cu, 0x1B738184u,
    0x2FB76A1Fu, 0x33810597u, 0x17DBB50Fu, 0x0BEDDA87u,
};
inline uint32_t crcVoiceTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandSinkDense: ring of formatted log records; oldest overwritten when full.
class IslandSinkDense {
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

// SlotRegistry: bump allocator, reset per frame; never frees individual allocations.
class SlotRegistry {
public:
    explicit SlotRegistry(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotRegistry() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

enum class ChunkStatePacked : uint16_t {
    Closed = 0,
    Trigger = 4,
    Draining = 2,
    Idle = 3,
    Unique = 16,
    Unreliable = 10,
    Awake = 12,
    Pending = 7,
    None = 8,
    Lost = 36,
    Reliable = 11,
    Sequenced = 44
};
inline const char* toString(ChunkStatePacked v) {
    switch (v) {
        case ChunkStatePacked::Closed: return "Closed";
        case ChunkStatePacked::Trigger: return "Trigger";
        case ChunkStatePacked::Draining: return "Draining";
        case ChunkStatePacked::Idle: return "Idle";
        case ChunkStatePacked::Unique: return "Unique";
        case ChunkStatePacked::Unreliable: return "Unreliable";
        case ChunkStatePacked::Awake: return "Awake";
        case ChunkStatePacked::Pending: return "Pending";
        case ChunkStatePacked::None: return "None";
        case ChunkStatePacked::Lost: return "Lost";
        case ChunkStatePacked::Reliable: return "Reliable";
        case ChunkStatePacked::Sequenced: return "Sequenced";
    }
    return "?";
}

// FenceList: bump allocator, reset per frame; never frees individual allocations.
class FenceList {
public:
    explicit FenceList(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FenceList() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x8A774A52u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x43E0E8ABu; k = (k << 14) | (k >> 18); k *= 0x91452E3Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3371D3BEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x43E0E8ABu; t = (t << 14) | (t >> 18); t *= 0x91452E3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecSparse: 3-component vector helpers.
struct LaneVecSparse { float x, y, z; };
inline LaneVecSparse operator+(LaneVecSparse a, LaneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecSparse operator-(LaneVecSparse a, LaneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecSparse operator*(LaneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecSparse a, LaneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecSparse cross(LaneVecSparse a, LaneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecSparse a) { return std::sqrt(dot(a, a)); }
inline LaneVecSparse normalize(LaneVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecSparse{0, 0, 0}; }
inline LaneVecSparse lerp(LaneVecSparse a, LaneVecSparse b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xCA7B3B51u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x328E6B0Du; k = (k << 11) | (k >> 21); k *= 0x34219593u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA516D9C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x328E6B0Du; t = (t << 11) | (t >> 21); t *= 0x34219593u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BoneMode : uint16_t {
    Looping = 0,
    Reliable = 2,
    Idle = 3,
    Locked = 6,
    None = 4,
    Pending = 5,
    Unreliable = 12,
    Interpolated = 28,
    Ready = 16,
    Closed = 9,
    Resident = 20,
    Sleeping = 22,
    Occluded = 13,
    Streaming = 52,
    Unique = 14,
    Open = 60,
    Corrected = 17,
    Dynamic = 18,
    Visible = 36,
    Ordered = 76,
    Late = 80,
    Queued = 84,
    OneShot = 44,
    Muted = 92,
    Lost = 24,
    Resolved = 100,
    Evicted = 104,
    Authoritative = 27,
    Sequenced = 56,
    Static = 58,
    Awake = 30,
    Predicted = 31,
    Dirty = 32
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Looping: return "Looping";
        case BoneMode::Reliable: return "Reliable";
        case BoneMode::Idle: return "Idle";
        case BoneMode::Locked: return "Locked";
        case BoneMode::None: return "None";
        case BoneMode::Pending: return "Pending";
        case BoneMode::Unreliable: return "Unreliable";
        case BoneMode::Interpolated: return "Interpolated";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Closed: return "Closed";
        case BoneMode::Resident: return "Resident";
        case BoneMode::Sleeping: return "Sleeping";
        case BoneMode::Occluded: return "Occluded";
        case BoneMode::Streaming: return "Streaming";
        case BoneMode::Unique: return "Unique";
        case BoneMode::Open: return "Open";
        case BoneMode::Corrected: return "Corrected";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Late: return "Late";
        case BoneMode::Queued: return "Queued";
        case BoneMode::OneShot: return "OneShot";
        case BoneMode::Muted: return "Muted";
        case BoneMode::Lost: return "Lost";
        case BoneMode::Resolved: return "Resolved";
        case BoneMode::Evicted: return "Evicted";
        case BoneMode::Authoritative: return "Authoritative";
        case BoneMode::Sequenced: return "Sequenced";
        case BoneMode::Static: return "Static";
        case BoneMode::Awake: return "Awake";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Dirty: return "Dirty";
    }
    return "?";
}

// PacketList: bump allocator, reset per frame; never frees individual allocations.
class PacketList {
public:
    explicit PacketList(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PacketList() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashSpanMixLite(const void* data, size_t n, uint32_t seed = 0x51243D9Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1F83C9Fu; k = (k << 13) | (k >> 19); k *= 0x2C080D3Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x96551838u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1F83C9Fu; t = (t << 13) | (t >> 19); t *= 0x2C080D3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixOrdered(const void* data, size_t n, uint32_t seed = 0xB20675AEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0724CCC5u; k = (k << 16) | (k >> 16); k *= 0x73A183C1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2A60D42Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0724CCC5u; t = (t << 16) | (t >> 16); t *= 0x73A183C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xC558EDA0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5CFC5D63u; k = (k << 16) | (k >> 16); k *= 0xBD196AF5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0921A7A7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5CFC5D63u; t = (t << 16) | (t >> 16); t *= 0xBD196AF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketCursorOrdered: bump allocator, reset per frame; never frees individual allocations.
class SocketCursorOrdered {
public:
    explicit SocketCursorOrdered(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SocketCursorOrdered() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashLayerMixPacked(const void* data, size_t n, uint32_t seed = 0xBC47A025u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x08D3F0DDu; k = (k << 16) | (k >> 16); k *= 0x6A948E97u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x258084E4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x08D3F0DDu; t = (t << 16) | (t >> 16); t *= 0x6A948E97u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableLinear: reflected CRC table for polynomial 0xF25ED1E3.
static const uint32_t kSpanTableLinear[256] = {
    0x00000000u, 0x1343F1C6u, 0x2687E38Cu, 0x35C4124Au, 0x4D0FC718u, 0x5E4C36DEu,
    0x6B882494u, 0x78CBD552u, 0x9A1F8E30u, 0x895C7FF6u, 0xBC986DBCu, 0xAFDB9C7Au,
    0xD7104928u, 0xC453B8EEu, 0xF197AAA4u, 0xE2D45B62u, 0xD082BFA7u, 0xC3C14E61u,
    0xF6055C2Bu, 0xE546ADEDu, 0x9D8D78BFu, 0x8ECE8979u, 0xBB0A9B33u, 0xA8496AF5u,
    0x4A9D3197u, 0x59DEC051u, 0x6C1AD21Bu, 0x7F5923DDu, 0x0792F68Fu, 0x14D10749u,
    0x21151503u, 0x3256E4C5u, 0x45B8DC89u, 0x56FB2D4Fu, 0x633F3F05u, 0x707CCEC3u,
    0x08B71B91u, 0x1BF4EA57u, 0x2E30F81Du, 0x3D7309DBu, 0xDFA752B9u, 0xCCE4A37Fu,
    0xF920B135u, 0xEA6340F3u, 0x92A895A1u, 0x81EB6467u, 0xB42F762Du, 0xA76C87EBu,
    0x953A632Eu, 0x867992E8u, 0xB3BD80A2u, 0xA0FE7164u, 0xD835A436u, 0xCB7655F0u,
    0xFEB247BAu, 0xEDF1B67Cu, 0x0F25ED1Eu, 0x1C661CD8u, 0x29A20E92u, 0x3AE1FF54u,
    0x422A2A06u, 0x5169DBC0u, 0x64ADC98Au, 0x77EE384Cu, 0x8B71B912u, 0x983248D4u,
    0xADF65A9Eu, 0xBEB5AB58u, 0xC67E7E0Au, 0xD53D8FCCu, 0xE0F99D86u, 0xF3BA6C40u,
    0x116E3722u, 0x022DC6E4u, 0x37E9D4AEu, 0x24AA2568u, 0x5C61F03Au, 0x4F2201FCu,
    0x7AE613B6u, 0x69A5E270u, 0x5BF306B5u, 0x48B0F773u, 0x7D74E539u, 0x6E3714FFu,
    0x16FCC1ADu, 0x05BF306Bu, 0x307B2221u, 0x2338D3E7u, 0xC1EC8885u, 0xD2AF7943u,
    0xE76B6B09u, 0xF4289ACFu, 0x8CE34F9Du, 0x9FA0BE5Bu, 0xAA64AC11u, 0xB9275DD7u,
    0xCEC9659Bu, 0xDD8A945Du, 0xE84E8617u, 0xFB0D77D1u, 0x83C6A283u, 0x90855345u,
    0xA541410Fu, 0xB602B0C9u, 0x54D6EBABu, 0x47951A6Du, 0x72510827u, 0x6112F9E1u,
    0x19D92CB3u, 0x0A9ADD75u, 0x3F5ECF3Fu, 0x2C1D3EF9u, 0x1E4BDA3Cu, 0x0D082BFAu,
    0x38CC39B0u, 0x2B8FC876u, 0x53441D24u, 0x4007ECE2u, 0x75C3FEA8u, 0x66800F6Eu,
    0x8454540Cu, 0x9717A5CAu, 0xA2D3B780u, 0xB1904646u, 0xC95B9314u, 0xDA1862D2u,
    0xEFDC7098u, 0xFC9F815Eu, 0xF25ED1E3u, 0xE11D2025u, 0xD4D9326Fu, 0xC79AC3A9u,
    0xBF5116FBu, 0xAC12E73Du, 0x99D6F577u, 0x8A9504B1u, 0x68415FD3u, 0x7B02AE15u,
    0x4EC6BC5Fu, 0x5D854D99u, 0x254E98CBu, 0x360D690Du, 0x03C97B47u, 0x108A8A81u,
    0x22DC6E44u, 0x319F9F82u, 0x045B8DC8u, 0x17187C0Eu, 0x6FD3A95Cu, 0x7C90589Au,
    0x49544AD0u, 0x5A17BB16u, 0xB8C3E074u, 0xAB8011B2u, 0x9E4403F8u, 0x8D07F23Eu,
    0xF5CC276Cu, 0xE68FD6AAu, 0xD34BC4E0u, 0xC0083526u, 0xB7E60D6Au, 0xA4A5FCACu,
    0x9161EEE6u, 0x82221F20u, 0xFAE9CA72u, 0xE9AA3BB4u, 0xDC6E29FEu, 0xCF2DD838u,
    0x2DF9835Au, 0x3EBA729Cu, 0x0B7E60D6u, 0x183D9110u, 0x60F64442u, 0x73B5B584u,
    0x4671A7CEu, 0x55325608u, 0x6764B2CDu, 0x7427430Bu, 0x41E35141u, 0x52A0A087u,
    0x2A6B75D5u, 0x39288413u, 0x0CEC9659u, 0x1FAF679Fu, 0xFD7B3CFDu, 0xEE38CD3Bu,
    0xDBFCDF71u, 0xC8BF2EB7u, 0xB074FBE5u, 0xA3370A23u, 0x96F31869u, 0x85B0E9AFu,
    0x792F68F1u, 0x6A6C9937u, 0x5FA88B7Du, 0x4CEB7ABBu, 0x3420AFE9u, 0x27635E2Fu,
    0x12A74C65u, 0x01E4BDA3u, 0xE330E6C1u, 0xF0731707u, 0xC5B7054Du, 0xD6F4F48Bu,
    0xAE3F21D9u, 0xBD7CD01Fu, 0x88B8C255u, 0x9BFB3393u, 0xA9ADD756u, 0xBAEE2690u,
    0x8F2A34DAu, 0x9C69C51Cu, 0xE4A2104Eu, 0xF7E1E188u, 0xC225F3C2u, 0xD1660204u,
    0x33B25966u, 0x20F1A8A0u, 0x1535BAEAu, 0x06764B2Cu, 0x7EBD9E7Eu, 0x6DFE6FB8u,
    0x583A7DF2u, 0x4B798C34u, 0x3C97B478u, 0x2FD445BEu, 0x1A1057F4u, 0x0953A632u,
    0x71987360u, 0x62DB82A6u, 0x571F90ECu, 0x445C612Au, 0xA6883A48u, 0xB5CBCB8Eu,
    0x800FD9C4u, 0x934C2802u, 0xEB87FD50u, 0xF8C40C96u, 0xCD001EDCu, 0xDE43EF1Au,
    0xEC150BDFu, 0xFF56FA19u, 0xCA92E853u, 0xD9D11995u, 0xA11ACCC7u, 0xB2593D01u,
    0x879D2F4Bu, 0x94DEDE8Du, 0x760A85EFu, 0x65497429u, 0x508D6663u, 0x43CE97A5u,
    0x3B0542F7u, 0x2846B331u, 0x1D82A17Bu, 0x0EC150BDu,
};
inline uint32_t crcSpanTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionFilter: bump allocator, reset per frame; never frees individual allocations.
class RegionFilter {
public:
    explicit RegionFilter(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionFilter() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// PacketFilterLite: bump allocator, reset per frame; never frees individual allocations.
class PacketFilterLite {
public:
    explicit PacketFilterLite(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PacketFilterLite() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x0B5334AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2D53F97u; k = (k << 15) | (k >> 17); k *= 0x8D9A0337u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB1F51D5Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2D53F97u; t = (t << 15) | (t >> 17); t *= 0x8D9A0337u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceAllocator: fixed-size block pool with an intrusive free list.
class FenceAllocator {
public:
    explicit FenceAllocator(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceAllocator() { for (void* c : chunks_) std::free(c); }
    FenceAllocator(const FenceAllocator&) = delete;
    FenceAllocator& operator=(const FenceAllocator&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

inline uint32_t hashIslandMixLinear(const void* data, size_t n, uint32_t seed = 0xAB3334A5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D6E4D37u; k = (k << 16) | (k >> 16); k *= 0x2B92F19Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA1F8D780u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D6E4D37u; t = (t << 16) | (t >> 16); t *= 0x2B92F19Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorPool: fixed-size block pool with an intrusive free list.
class AnchorPool {
public:
    explicit AnchorPool(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorPool() { for (void* c : chunks_) std::free(c); }
    AnchorPool(const AnchorPool&) = delete;
    AnchorPool& operator=(const AnchorPool&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

} // namespace ath::core
