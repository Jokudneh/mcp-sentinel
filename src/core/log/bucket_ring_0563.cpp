// src/core/log/bucket_ring_0563.cpp
// ath engine 41.30-beta -- core/log
#include <thread>
#include <algorithm>
#include <condition_variable>
#include <utility>
#include <atomic>
#include <string>
#include "ath/core/bucket_ring_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_0563 = "41.30-beta";

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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

// VoiceWindowPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class VoiceWindowPacked {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardSinkLite: ring of formatted log records; oldest overwritten when full.
class ShardSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceTableEx: reflected CRC table for polynomial 0x60698CD9.
static const uint32_t kVoiceTableEx[256] = {
    0x00000000u, 0x642D2D58u, 0x08894303u, 0x6CA46E5Bu, 0x11128606u, 0x753FAB5Eu,
    0x199BC505u, 0x7DB6E85Du, 0x22250C0Cu, 0x46082154u, 0x2AAC4F0Fu, 0x4E816257u,
    0x33378A0Au, 0x571AA752u, 0x3BBEC909u, 0x5F93E451u, 0x444A1818u, 0x20673540u,
    0x4CC35B1Bu, 0x28EE7643u, 0x55589E1Eu, 0x3175B346u, 0x5DD1DD1Du, 0x39FCF045u,
    0x666F1414u, 0x0242394Cu, 0x6EE65717u, 0x0ACB7A4Fu, 0x777D9212u, 0x1350BF4Au,
    0x7FF4D111u, 0x1BD9FC49u, 0x48472983u, 0x2C6A04DBu, 0x40CE6A80u, 0x24E347D8u,
    0x5955AF85u, 0x3D7882DDu, 0x51DCEC86u, 0x35F1C1DEu, 0x6A62258Fu, 0x0E4F08D7u,
    0x62EB668Cu, 0x06C64BD4u, 0x7B70A389u, 0x1F5D8ED1u, 0x73F9E08Au, 0x17D4CDD2u,
    0x0C0D319Bu, 0x68201CC3u, 0x04847298u, 0x60A95FC0u, 0x1D1FB79Du, 0x79329AC5u,
    0x1596F49Eu, 0x71BBD9C6u, 0x2E283D97u, 0x4A0510CFu, 0x26A17E94u, 0x428C53CCu,
    0x3F3ABB91u, 0x5B1796C9u, 0x37B3F892u, 0x539ED5CAu, 0x505D4AB5u, 0x347067EDu,
    0x58D409B6u, 0x3CF924EEu, 0x414FCCB3u, 0x2562E1EBu, 0x49C68FB0u, 0x2DEBA2E8u,
    0x727846B9u, 0x16556BE1u, 0x7AF105BAu, 0x1EDC28E2u, 0x636AC0BFu, 0x0747EDE7u,
    0x6BE383BCu, 0x0FCEAEE4u, 0x141752ADu, 0x703A7FF5u, 0x1C9E11AEu, 0x78B33CF6u,
    0x0505D4ABu, 0x6128F9F3u, 0x0D8C97A8u, 0x69A1BAF0u, 0x36325EA1u, 0x521F73F9u,
    0x3EBB1DA2u, 0x5A9630FAu, 0x2720D8A7u, 0x430DF5FFu, 0x2FA99BA4u, 0x4B84B6FCu,
    0x181A6336u, 0x7C374E6Eu, 0x10932035u, 0x74BE0D6Du, 0x0908E530u, 0x6D25C868u,
    0x0181A633u, 0x65AC8B6Bu, 0x3A3F6F3Au, 0x5E124262u, 0x32B62C39u, 0x569B0161u,
    0x2B2DE93Cu, 0x4F00C464u, 0x23A4AA3Fu, 0x47898767u, 0x5C507B2Eu, 0x387D5676u,
    0x54D9382Du, 0x30F41575u, 0x4D42FD28u, 0x296FD070u, 0x45CBBE2Bu, 0x21E69373u,
    0x7E757722u, 0x1A585A7Au, 0x76FC3421u, 0x12D11979u, 0x6F67F124u, 0x0B4ADC7Cu,
    0x67EEB227u, 0x03C39F7Fu, 0x60698CD9u, 0x0444A181u, 0x68E0CFDAu, 0x0CCDE282u,
    0x717B0ADFu, 0x15562787u, 0x79F249DCu, 0x1DDF6484u, 0x424C80D5u, 0x2661AD8Du,
    0x4AC5C3D6u, 0x2EE8EE8Eu, 0x535E06D3u, 0x37732B8Bu, 0x5BD745D0u, 0x3FFA6888u,
    0x242394C1u, 0x400EB999u, 0x2CAAD7C2u, 0x4887FA9Au, 0x353112C7u, 0x511C3F9Fu,
    0x3DB851C4u, 0x59957C9Cu, 0x060698CDu, 0x622BB595u, 0x0E8FDBCEu, 0x6AA2F696u,
    0x17141ECBu, 0x73393393u, 0x1F9D5DC8u, 0x7BB07090u, 0x282EA55Au, 0x4C038802u,
    0x20A7E659u, 0x448ACB01u, 0x393C235Cu, 0x5D110E04u, 0x31B5605Fu, 0x55984D07u,
    0x0A0BA956u, 0x6E26840Eu, 0x0282EA55u, 0x66AFC70Du, 0x1B192F50u, 0x7F340208u,
    0x13906C53u, 0x77BD410Bu, 0x6C64BD42u, 0x0849901Au, 0x64EDFE41u, 0x00C0D319u,
    0x7D763B44u, 0x195B161Cu, 0x75FF7847u, 0x11D2551Fu, 0x4E41B14Eu, 0x2A6C9C16u,
    0x46C8F24Du, 0x22E5DF15u, 0x5F533748u, 0x3B7E1A10u, 0x57DA744Bu, 0x33F75913u,
    0x3034C66Cu, 0x5419EB34u, 0x38BD856Fu, 0x5C90A837u, 0x2126406Au, 0x450B6D32u,
    0x29AF0369u, 0x4D822E31u, 0x1211CA60u, 0x763CE738u, 0x1A988963u, 0x7EB5A43Bu,
    0x03034C66u, 0x672E613Eu, 0x0B8A0F65u, 0x6FA7223Du, 0x747EDE74u, 0x1053F32Cu,
    0x7CF79D77u, 0x18DAB02Fu, 0x656C5872u, 0x0141752Au, 0x6DE51B71u, 0x09C83629u,
    0x565BD278u, 0x3276FF20u, 0x5ED2917Bu, 0x3AFFBC23u, 0x4749547Eu, 0x23647926u,
    0x4FC0177Du, 0x2BED3A25u, 0x7873EFEFu, 0x1C5EC2B7u, 0x70FAACECu, 0x14D781B4u,
    0x696169E9u, 0x0D4C44B1u, 0x61E82AEAu, 0x05C507B2u, 0x5A56E3E3u, 0x3E7BCEBBu,
    0x52DFA0E0u, 0x36F28DB8u, 0x4B4465E5u, 0x2F6948BDu, 0x43CD26E6u, 0x27E00BBEu,
    0x3C39F7F7u, 0x5814DAAFu, 0x34B0B4F4u, 0x509D99ACu, 0x2D2B71F1u, 0x49065CA9u,
    0x25A232F2u, 0x418F1FAAu, 0x1E1CFBFBu, 0x7A31D6A3u, 0x1695B8F8u, 0x72B895A0u,
    0x0F0E7DFDu, 0x6B2350A5u, 0x07873EFEu, 0x63AA13A6u,
};
inline uint32_t crcVoiceTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

// EntryPlannerFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class EntryPlannerFast {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ProbeSinkOrdered {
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

// CursorCodecPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class CursorCodecPacked {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileTableDense: reflected CRC table for polynomial 0x5C9D8C05.
static const uint32_t kTileTableDense[256] = {
    0x00000000u, 0x54219CCDu, 0x11782191u, 0x4559BD5Cu, 0x22F04322u, 0x76D1DFEFu,
    0x338862B3u, 0x67A9FE7Eu, 0x45E08644u, 0x11C11A89u, 0x5498A7D5u, 0x00B93B18u,
    0x6710C566u, 0x333159ABu, 0x7668E4F7u, 0x2249783Au, 0x32FA1483u, 0x66DB884Eu,
    0x23823512u, 0x77A3A9DFu, 0x100A57A1u, 0x442BCB6Cu, 0x01727630u, 0x5553EAFDu,
    0x771A92C7u, 0x233B0E0Au, 0x6662B356u, 0x32432F9Bu, 0x55EAD1E5u, 0x01CB4D28u,
    0x4492F074u, 0x10B36CB9u, 0x65F42906u, 0x31D5B5CBu, 0x748C0897u, 0x20AD945Au,
    0x47046A24u, 0x1325F6E9u, 0x567C4BB5u, 0x025DD778u, 0x2014AF42u, 0x7435338Fu,
    0x316C8ED3u, 0x654D121Eu, 0x02E4EC60u, 0x56C570ADu, 0x139CCDF1u, 0x47BD513Cu,
    0x570E3D85u, 0x032FA148u, 0x46761C14u, 0x125780D9u, 0x75FE7EA7u, 0x21DFE26Au,
    0x64865F36u, 0x30A7C3FBu, 0x12EEBBC1u, 0x46CF270Cu, 0x03969A50u, 0x57B7069Du,
    0x301EF8E3u, 0x643F642Eu, 0x2166D972u, 0x754745BFu, 0x72D34A07u, 0x26F2D6CAu,
    0x63AB6B96u, 0x378AF75Bu, 0x50230925u, 0x040295E8u, 0x415B28B4u, 0x157AB479u,
    0x3733CC43u, 0x6312508Eu, 0x264BEDD2u, 0x726A711Fu, 0x15C38F61u, 0x41E213ACu,
    0x04BBAEF0u, 0x509A323Du, 0x40295E84u, 0x1408C249u, 0x51517F15u, 0x0570E3D8u,
    0x62D91DA6u, 0x36F8816Bu, 0x73A13C37u, 0x2780A0FAu, 0x05C9D8C0u, 0x51E8440Du,
    0x14B1F951u, 0x4090659Cu, 0x27399BE2u, 0x7318072Fu, 0x3641BA73u, 0x626026BEu,
    0x17276301u, 0x4306FFCCu, 0x065F4290u, 0x527EDE5Du, 0x35D72023u, 0x61F6BCEEu,
    0x24AF01B2u, 0x708E9D7Fu, 0x52C7E545u, 0x06E67988u, 0x43BFC4D4u, 0x179E5819u,
    0x7037A667u, 0x24163AAAu, 0x614F87F6u, 0x356E1B3Bu, 0x25DD7782u, 0x71FCEB4Fu,
    0x34A55613u, 0x6084CADEu, 0x072D34A0u, 0x530CA86Du, 0x16551531u, 0x427489FCu,
    0x603DF1C6u, 0x341C6D0Bu, 0x7145D057u, 0x25644C9Au, 0x42CDB2E4u, 0x16EC2E29u,
    0x53B59375u, 0x07940FB8u, 0x5C9D8C05u, 0x08BC10C8u, 0x4DE5AD94u, 0x19C43159u,
    0x7E6DCF27u, 0x2A4C53EAu, 0x6F15EEB6u, 0x3B34727Bu, 0x197D0A41u, 0x4D5C968Cu,
    0x08052BD0u, 0x5C24B71Du, 0x3B8D4963u, 0x6FACD5AEu, 0x2AF568F2u, 0x7ED4F43Fu,
    0x6E679886u, 0x3A46044Bu, 0x7F1FB917u, 0x2B3E25DAu, 0x4C97DBA4u, 0x18B64769u,
    0x5DEFFA35u, 0x09CE66F8u, 0x2B871EC2u, 0x7FA6820Fu, 0x3AFF3F53u, 0x6EDEA39Eu,
    0x09775DE0u, 0x5D56C12Du, 0x180F7C71u, 0x4C2EE0BCu, 0x3969A503u, 0x6D4839CEu,
    0x28118492u, 0x7C30185Fu, 0x1B99E621u, 0x4FB87AECu, 0x0AE1C7B0u, 0x5EC05B7Du,
    0x7C892347u, 0x28A8BF8Au, 0x6DF102D6u, 0x39D09E1Bu, 0x5E796065u, 0x0A58FCA8u,
    0x4F0141F4u, 0x1B20DD39u, 0x0B93B180u, 0x5FB22D4Du, 0x1AEB9011u, 0x4ECA0CDCu,
    0x2963F2A2u, 0x7D426E6Fu, 0x381BD333u, 0x6C3A4FFEu, 0x4E7337C4u, 0x1A52AB09u,
    0x5F0B1655u, 0x0B2A8A98u, 0x6C8374E6u, 0x38A2E82Bu, 0x7DFB5577u, 0x29DAC9BAu,
    0x2E4EC602u, 0x7A6F5ACFu, 0x3F36E793u, 0x6B177B5Eu, 0x0CBE8520u, 0x589F19EDu,
    0x1DC6A4B1u, 0x49E7387Cu, 0x6BAE4046u, 0x3F8FDC8Bu, 0x7AD661D7u, 0x2EF7FD1Au,
    0x495E0364u, 0x1D7F9FA9u, 0x582622F5u, 0x0C07BE38u, 0x1CB4D281u, 0x48954E4Cu,
    0x0DCCF310u, 0x59ED6FDDu, 0x3E4491A3u, 0x6A650D6Eu, 0x2F3CB032u, 0x7B1D2CFFu,
    0x595454C5u, 0x0D75C808u, 0x482C7554u, 0x1C0DE999u, 0x7BA417E7u, 0x2F858B2Au,
    0x6ADC3676u, 0x3EFDAABBu, 0x4BBAEF04u, 0x1F9B73C9u, 0x5AC2CE95u, 0x0EE35258u,
    0x694AAC26u, 0x3D6B30EBu, 0x78328DB7u, 0x2C13117Au, 0x0E5A6940u, 0x5A7BF58Du,
    0x1F2248D1u, 0x4B03D41Cu, 0x2CAA2A62u, 0x788BB6AFu, 0x3DD20BF3u, 0x69F3973Eu,
    0x7940FB87u, 0x2D61674Au, 0x6838DA16u, 0x3C1946DBu, 0x5BB0B8A5u, 0x0F912468u,
    0x4AC89934u, 0x1EE905F9u, 0x3CA07DC3u, 0x6881E10Eu, 0x2DD85C52u, 0x79F9C09Fu,
    0x1E503EE1u, 0x4A71A22Cu, 0x0F281F70u, 0x5B0983BDu,
};
inline uint32_t crcTileTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class PixelRing {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashHandleMixDense(const void* data, size_t n, uint32_t seed = 0xDD8AB118u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC5A59A4Du; k = (k << 11) | (k >> 21); k *= 0xB26C2167u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x40DFCD4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC5A59A4Du; t = (t << 11) | (t >> 21); t *= 0xB26C2167u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
