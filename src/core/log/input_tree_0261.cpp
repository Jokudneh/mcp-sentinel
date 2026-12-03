// src/core/log/input_tree_0261.cpp
// ath engine 41.30-beta -- core/log
#include <vector>
#include <cstdint>
#include <utility>
#include <cstddef>
#include <new>
#include <cstring>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_0261 = "41.30-beta";

// ContactTableMt: reflected CRC table for polynomial 0x81C6750D.
static const uint32_t kContactTableMt[256] = {
    0x00000000u, 0xC62FE91Du, 0x8FD33821u, 0x49FCD13Cu, 0x1C2A9A59u, 0xDA057344u,
    0x93F9A278u, 0x55D64B65u, 0x385534B2u, 0xFE7ADDAFu, 0xB7860C93u, 0x71A9E58Eu,
    0x247FAEEBu, 0xE25047F6u, 0xABAC96CAu, 0x6D837FD7u, 0x70AA6964u, 0xB6858079u,
    0xFF795145u, 0x3956B858u, 0x6C80F33Du, 0xAAAF1A20u, 0xE353CB1Cu, 0x257C2201u,
    0x48FF5DD6u, 0x8ED0B4CBu, 0xC72C65F7u, 0x01038CEAu, 0x54D5C78Fu, 0x92FA2E92u,
    0xDB06FFAEu, 0x1D2916B3u, 0xE154D2C8u, 0x277B3BD5u, 0x6E87EAE9u, 0xA8A803F4u,
    0xFD7E4891u, 0x3B51A18Cu, 0x72AD70B0u, 0xB48299ADu, 0xD901E67Au, 0x1F2E0F67u,
    0x56D2DE5Bu, 0x90FD3746u, 0xC52B7C23u, 0x0304953Eu, 0x4AF84402u, 0x8CD7AD1Fu,
    0x91FEBBACu, 0x57D152B1u, 0x1E2D838Du, 0xD8026A90u, 0x8DD421F5u, 0x4BFBC8E8u,
    0x020719D4u, 0xC428F0C9u, 0xA9AB8F1Eu, 0x6F846603u, 0x2678B73Fu, 0xE0575E22u,
    0xB5811547u, 0x73AEFC5Au, 0x3A522D66u, 0xFC7DC47Bu, 0xC1254F8Bu, 0x070AA696u,
    0x4EF677AAu, 0x88D99EB7u, 0xDD0FD5D2u, 0x1B203CCFu, 0x52DCEDF3u, 0x94F304EEu,
    0xF9707B39u, 0x3F5F9224u, 0x76A34318u, 0xB08CAA05u, 0xE55AE160u, 0x2375087Du,
    0x6A89D941u, 0xACA6305Cu, 0xB18F26EFu, 0x77A0CFF2u, 0x3E5C1ECEu, 0xF873F7D3u,
    0xADA5BCB6u, 0x6B8A55ABu, 0x22768497u, 0xE4596D8Au, 0x89DA125Du, 0x4FF5FB40u,
    0x06092A7Cu, 0xC026C361u, 0x95F08804u, 0x53DF6119u, 0x1A23B025u, 0xDC0C5938u,
    0x20719D43u, 0xE65E745Eu, 0xAFA2A562u, 0x698D4C7Fu, 0x3C5B071Au, 0xFA74EE07u,
    0xB3883F3Bu, 0x75A7D626u, 0x1824A9F1u, 0xDE0B40ECu, 0x97F791D0u, 0x51D878CDu,
    0x040E33A8u, 0xC221DAB5u, 0x8BDD0B89u, 0x4DF2E294u, 0x50DBF427u, 0x96F41D3Au,
    0xDF08CC06u, 0x1927251Bu, 0x4CF16E7Eu, 0x8ADE8763u, 0xC322565Fu, 0x050DBF42u,
    0x688EC095u, 0xAEA12988u, 0xE75DF8B4u, 0x217211A9u, 0x74A45ACCu, 0xB28BB3D1u,
    0xFB7762EDu, 0x3D588BF0u, 0x81C6750Du, 0x47E99C10u, 0x0E154D2Cu, 0xC83AA431u,
    0x9DECEF54u, 0x5BC30649u, 0x123FD775u, 0xD4103E68u, 0xB99341BFu, 0x7FBCA8A2u,
    0x3640799Eu, 0xF06F9083u, 0xA5B9DBE6u, 0x639632FBu, 0x2A6AE3C7u, 0xEC450ADAu,
    0xF16C1C69u, 0x3743F574u, 0x7EBF2448u, 0xB890CD55u, 0xED468630u, 0x2B696F2Du,
    0x6295BE11u, 0xA4BA570Cu, 0xC93928DBu, 0x0F16C1C6u, 0x46EA10FAu, 0x80C5F9E7u,
    0xD513B282u, 0x133C5B9Fu, 0x5AC08AA3u, 0x9CEF63BEu, 0x6092A7C5u, 0xA6BD4ED8u,
    0xEF419FE4u, 0x296E76F9u, 0x7CB83D9Cu, 0xBA97D481u, 0xF36B05BDu, 0x3544ECA0u,
    0x58C79377u, 0x9EE87A6Au, 0xD714AB56u, 0x113B424Bu, 0x44ED092Eu, 0x82C2E033u,
    0xCB3E310Fu, 0x0D11D812u, 0x1038CEA1u, 0xD61727BCu, 0x9FEBF680u, 0x59C41F9Du,
    0x0C1254F8u, 0xCA3DBDE5u, 0x83C16CD9u, 0x45EE85C4u, 0x286DFA13u, 0xEE42130Eu,
    0xA7BEC232u, 0x61912B2Fu, 0x3447604Au, 0xF2688957u, 0xBB94586Bu, 0x7DBBB176u,
    0x40E33A86u, 0x86CCD39Bu, 0xCF3002A7u, 0x091FEBBAu, 0x5CC9A0DFu, 0x9AE649C2u,
    0xD31A98FEu, 0x153571E3u, 0x78B60E34u, 0xBE99E729u, 0xF7653615u, 0x314ADF08u,
    0x649C946Du, 0xA2B37D70u, 0xEB4FAC4Cu, 0x2D604551u, 0x304953E2u, 0xF666BAFFu,
    0xBF9A6BC3u, 0x79B582DEu, 0x2C63C9BBu, 0xEA4C20A6u, 0xA3B0F19Au, 0x659F1887u,
    0x081C6750u, 0xCE338E4Du, 0x87CF5F71u, 0x41E0B66Cu, 0x1436FD09u, 0xD2191414u,
    0x9BE5C528u, 0x5DCA2C35u, 0xA1B7E84Eu, 0x67980153u, 0x2E64D06Fu, 0xE84B3972u,
    0xBD9D7217u, 0x7BB29B0Au, 0x324E4A36u, 0xF461A32Bu, 0x99E2DCFCu, 0x5FCD35E1u,
    0x1631E4DDu, 0xD01E0DC0u, 0x85C846A5u, 0x43E7AFB8u, 0x0A1B7E84u, 0xCC349799u,
    0xD11D812Au, 0x17326837u, 0x5ECEB90Bu, 0x98E15016u, 0xCD371B73u, 0x0B18F26Eu,
    0x42E42352u, 0x84CBCA4Fu, 0xE948B598u, 0x2F675C85u, 0x669B8DB9u, 0xA0B464A4u,
    0xF5622FC1u, 0x334DC6DCu, 0x7AB117E0u, 0xBC9EFEFDu,
};
inline uint32_t crcContactTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionTable: reflected CRC table for polynomial 0x9453E73D.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x22CF8EA4u, 0x459F1D48u, 0x675093ECu, 0x8B3E3A90u, 0xA9F1B434u,
    0xCEA127D8u, 0xEC6EA97Cu, 0x3EDBBB5Bu, 0x1C1435FFu, 0x7B44A613u, 0x598B28B7u,
    0xB5E581CBu, 0x972A0F6Fu, 0xF07A9C83u, 0xD2B51227u, 0x7DB776B6u, 0x5F78F812u,
    0x38286BFEu, 0x1AE7E55Au, 0xF6894C26u, 0xD446C282u, 0xB316516Eu, 0x91D9DFCAu,
    0x436CCDEDu, 0x61A34349u, 0x06F3D0A5u, 0x243C5E01u, 0xC852F77Du, 0xEA9D79D9u,
    0x8DCDEA35u, 0xAF026491u, 0xFB6EED6Cu, 0xD9A163C8u, 0xBEF1F024u, 0x9C3E7E80u,
    0x7050D7FCu, 0x529F5958u, 0x35CFCAB4u, 0x17004410u, 0xC5B55637u, 0xE77AD893u,
    0x802A4B7Fu, 0xA2E5C5DBu, 0x4E8B6CA7u, 0x6C44E203u, 0x0B1471EFu, 0x29DBFF4Bu,
    0x86D99BDAu, 0xA416157Eu, 0xC3468692u, 0xE1890836u, 0x0DE7A14Au, 0x2F282FEEu,
    0x4878BC02u, 0x6AB732A6u, 0xB8022081u, 0x9ACDAE25u, 0xFD9D3DC9u, 0xDF52B36Du,
    0x333C1A11u, 0x11F394B5u, 0x76A30759u, 0x546C89FDu, 0xDE7A14A3u, 0xFCB59A07u,
    0x9BE509EBu, 0xB92A874Fu, 0x55442E33u, 0x778BA097u, 0x10DB337Bu, 0x3214BDDFu,
    0xE0A1AFF8u, 0xC26E215Cu, 0xA53EB2B0u, 0x87F13C14u, 0x6B9F9568u, 0x49501BCCu,
    0x2E008820u, 0x0CCF0684u, 0xA3CD6215u, 0x8102ECB1u, 0xE6527F5Du, 0xC49DF1F9u,
    0x28F35885u, 0x0A3CD621u, 0x6D6C45CDu, 0x4FA3CB69u, 0x9D16D94Eu, 0xBFD957EAu,
    0xD889C406u, 0xFA464AA2u, 0x1628E3DEu, 0x34E76D7Au, 0x53B7FE96u, 0x71787032u,
    0x2514F9CFu, 0x07DB776Bu, 0x608BE487u, 0x42446A23u, 0xAE2AC35Fu, 0x8CE54DFBu,
    0xEBB5DE17u, 0xC97A50B3u, 0x1BCF4294u, 0x3900CC30u, 0x5E505FDCu, 0x7C9FD178u,
    0x90F17804u, 0xB23EF6A0u, 0xD56E654Cu, 0xF7A1EBE8u, 0x58A38F79u, 0x7A6C01DDu,
    0x1D3C9231u, 0x3FF31C95u, 0xD39DB5E9u, 0xF1523B4Du, 0x9602A8A1u, 0xB4CD2605u,
    0x66783422u, 0x44B7BA86u, 0x23E7296Au, 0x0128A7CEu, 0xED460EB2u, 0xCF898016u,
    0xA8D913FAu, 0x8A169D5Eu, 0x9453E73Du, 0xB69C6999u, 0xD1CCFA75u, 0xF30374D1u,
    0x1F6DDDADu, 0x3DA25309u, 0x5AF2C0E5u, 0x783D4E41u, 0xAA885C66u, 0x8847D2C2u,
    0xEF17412Eu, 0xCDD8CF8Au, 0x21B666F6u, 0x0379E852u, 0x64297BBEu, 0x46E6F51Au,
    0xE9E4918Bu, 0xCB2B1F2Fu, 0xAC7B8CC3u, 0x8EB40267u, 0x62DAAB1Bu, 0x401525BFu,
    0x2745B653u, 0x058A38F7u, 0xD73F2AD0u, 0xF5F0A474u, 0x92A03798u, 0xB06FB93Cu,
    0x5C011040u, 0x7ECE9EE4u, 0x199E0D08u, 0x3B5183ACu, 0x6F3D0A51u, 0x4DF284F5u,
    0x2AA21719u, 0x086D99BDu, 0xE40330C1u, 0xC6CCBE65u, 0xA19C2D89u, 0x8353A32Du,
    0x51E6B10Au, 0x73293FAEu, 0x1479AC42u, 0x36B622E6u, 0xDAD88B9Au, 0xF817053Eu,
    0x9F4796D2u, 0xBD881876u, 0x128A7CE7u, 0x3045F243u, 0x571561AFu, 0x75DAEF0Bu,
    0x99B44677u, 0xBB7BC8D3u, 0xDC2B5B3Fu, 0xFEE4D59Bu, 0x2C51C7BCu, 0x0E9E4918u,
    0x69CEDAF4u, 0x4B015450u, 0xA76FFD2Cu, 0x85A07388u, 0xE2F0E064u, 0xC03F6EC0u,
    0x4A29F39Eu, 0x68E67D3Au, 0x0FB6EED6u, 0x2D796072u, 0xC117C90Eu, 0xE3D847AAu,
    0x8488D446u, 0xA6475AE2u, 0x74F248C5u, 0x563DC661u, 0x316D558Du, 0x13A2DB29u,
    0xFFCC7255u, 0xDD03FCF1u, 0xBA536F1Du, 0x989CE1B9u, 0x379E8528u, 0x15510B8Cu,
    0x72019860u, 0x50CE16C4u, 0xBCA0BFB8u, 0x9E6F311Cu, 0xF93FA2F0u, 0xDBF02C54u,
    0x09453E73u, 0x2B8AB0D7u, 0x4CDA233Bu, 0x6E15AD9Fu, 0x827B04E3u, 0xA0B48A47u,
    0xC7E419ABu, 0xE52B970Fu, 0xB1471EF2u, 0x93889056u, 0xF4D803BAu, 0xD6178D1Eu,
    0x3A792462u, 0x18B6AAC6u, 0x7FE6392Au, 0x5D29B78Eu, 0x8F9CA5A9u, 0xAD532B0Du,
    0xCA03B8E1u, 0xE8CC3645u, 0x04A29F39u, 0x266D119Du, 0x413D8271u, 0x63F20CD5u,
    0xCCF06844u, 0xEE3FE6E0u, 0x896F750Cu, 0xABA0FBA8u, 0x47CE52D4u, 0x6501DC70u,
    0x02514F9Cu, 0x209EC138u, 0xF22BD31Fu, 0xD0E45DBBu, 0xB7B4CE57u, 0x957B40F3u,
    0x7915E98Fu, 0x5BDA672Bu, 0x3C8AF4C7u, 0x1E457A63u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelSinkLite: ring of formatted log records; oldest overwritten when full.
class PixelSinkLite {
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

// ChunkQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkQueue {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BoneSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileVecDense: 3-component vector helpers.
struct TileVecDense { float x, y, z; };
inline TileVecDense operator+(TileVecDense a, TileVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecDense operator-(TileVecDense a, TileVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecDense operator*(TileVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecDense a, TileVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecDense cross(TileVecDense a, TileVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecDense a) { return std::sqrt(dot(a, a)); }
inline TileVecDense normalize(TileVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVecDense{0, 0, 0}; }
inline TileVecDense lerp(TileVecDense a, TileVecDense b, float t) { return a + (b - a) * t; }

// ChannelSinkShared: ring of formatted log records; oldest overwritten when full.
class ChannelSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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

inline uint32_t hashPixelMixMt(const void* data, size_t n, uint32_t seed = 0x7F56D5ECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCA93B7A1u; k = (k << 11) | (k >> 21); k *= 0x87BEB24Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC83B5449u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCA93B7A1u; t = (t << 11) | (t >> 21); t *= 0x87BEB24Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSinkDense: ring of formatted log records; oldest overwritten when full.
class ChunkSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
