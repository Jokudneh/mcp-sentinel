// src/core/memory/layer_tracker_03b9.cpp
// ath engine 41.30-beta -- core/memory
#include <memory>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <thread>
#include <mutex>
#include <utility>
#include <condition_variable>
#include <cstring>
#include <new>

namespace ath::core {

static constexpr const char* kBuild_03b9 = "41.30-beta";

// LayerCursorShared: bump allocator, reset per frame; never frees individual allocations.
class LayerCursorShared {
public:
    explicit LayerCursorShared(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LayerCursorShared() { std::free(base_); }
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

// ShardSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ShardSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotCursorMt: bump allocator, reset per frame; never frees individual allocations.
class SlotCursorMt {
public:
    explicit SlotCursorMt(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotCursorMt() { std::free(base_); }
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

// IslandTableMt: reflected CRC table for polynomial 0xA4ADA281.
static const uint32_t kIslandTableMt[256] = {
    0x00000000u, 0xC7F1F5C2u, 0xC6B8AE87u, 0x01495B45u, 0xC42A180Du, 0x03DBEDCFu,
    0x0292B68Au, 0xC5634348u, 0xC10F7519u, 0x06FE80DBu, 0x07B7DB9Eu, 0xC0462E5Cu,
    0x05256D14u, 0xC2D498D6u, 0xC39DC393u, 0x046C3651u, 0xCB45AF31u, 0x0CB45AF3u,
    0x0DFD01B6u, 0xCA0CF474u, 0x0F6FB73Cu, 0xC89E42FEu, 0xC9D719BBu, 0x0E26EC79u,
    0x0A4ADA28u, 0xCDBB2FEAu, 0xCCF274AFu, 0x0B03816Du, 0xCE60C225u, 0x099137E7u,
    0x08D86CA2u, 0xCF299960u, 0xDFD01B61u, 0x1821EEA3u, 0x1968B5E6u, 0xDE994024u,
    0x1BFA036Cu, 0xDC0BF6AEu, 0xDD42ADEBu, 0x1AB35829u, 0x1EDF6E78u, 0xD92E9BBAu,
    0xD867C0FFu, 0x1F96353Du, 0xDAF57675u, 0x1D0483B7u, 0x1C4DD8F2u, 0xDBBC2D30u,
    0x1495B450u, 0xD3644192u, 0xD22D1AD7u, 0x15DCEF15u, 0xD0BFAC5Du, 0x174E599Fu,
    0x160702DAu, 0xD1F6F718u, 0xD59AC149u, 0x126B348Bu, 0x13226FCEu, 0xD4D39A0Cu,
    0x11B0D944u, 0xD6412C86u, 0xD70877C3u, 0x10F98201u, 0xF6FB73C1u, 0x310A8603u,
    0x3043DD46u, 0xF7B22884u, 0x32D16BCCu, 0xF5209E0Eu, 0xF469C54Bu, 0x33983089u,
    0x37F406D8u, 0xF005F31Au, 0xF14CA85Fu, 0x36BD5D9Du, 0xF3DE1ED5u, 0x342FEB17u,
    0x3566B052u, 0xF2974590u, 0x3DBEDCF0u, 0xFA4F2932u, 0xFB067277u, 0x3CF787B5u,
    0xF994C4FDu, 0x3E65313Fu, 0x3F2C6A7Au, 0xF8DD9FB8u, 0xFCB1A9E9u, 0x3B405C2Bu,
    0x3A09076Eu, 0xFDF8F2ACu, 0x389BB1E4u, 0xFF6A4426u, 0xFE231F63u, 0x39D2EAA1u,
    0x292B68A0u, 0xEEDA9D62u, 0xEF93C627u, 0x286233E5u, 0xED0170ADu, 0x2AF0856Fu,
    0x2BB9DE2Au, 0xEC482BE8u, 0xE8241DB9u, 0x2FD5E87Bu, 0x2E9CB33Eu, 0xE96D46FCu,
    0x2C0E05B4u, 0xEBFFF076u, 0xEAB6AB33u, 0x2D475EF1u, 0xE26EC791u, 0x259F3253u,
    0x24D66916u, 0xE3279CD4u, 0x2644DF9Cu, 0xE1B52A5Eu, 0xE0FC711Bu, 0x270D84D9u,
    0x2361B288u, 0xE490474Au, 0xE5D91C0Fu, 0x2228E9CDu, 0xE74BAA85u, 0x20BA5F47u,
    0x21F30402u, 0xE602F1C0u, 0xA4ADA281u, 0x635C5743u, 0x62150C06u, 0xA5E4F9C4u,
    0x6087BA8Cu, 0xA7764F4Eu, 0xA63F140Bu, 0x61CEE1C9u, 0x65A2D798u, 0xA253225Au,
    0xA31A791Fu, 0x64EB8CDDu, 0xA188CF95u, 0x66793A57u, 0x67306112u, 0xA0C194D0u,
    0x6FE80DB0u, 0xA819F872u, 0xA950A337u, 0x6EA156F5u, 0xABC215BDu, 0x6C33E07Fu,
    0x6D7ABB3Au, 0xAA8B4EF8u, 0xAEE778A9u, 0x69168D6Bu, 0x685FD62Eu, 0xAFAE23ECu,
    0x6ACD60A4u, 0xAD3C9566u, 0xAC75CE23u, 0x6B843BE1u, 0x7B7DB9E0u, 0xBC8C4C22u,
    0xBDC51767u, 0x7A34E2A5u, 0xBF57A1EDu, 0x78A6542Fu, 0x79EF0F6Au, 0xBE1EFAA8u,
    0xBA72CCF9u, 0x7D83393Bu, 0x7CCA627Eu, 0xBB3B97BCu, 0x7E58D4F4u, 0xB9A92136u,
    0xB8E07A73u, 0x7F118FB1u, 0xB03816D1u, 0x77C9E313u, 0x7680B856u, 0xB1714D94u,
    0x74120EDCu, 0xB3E3FB1Eu, 0xB2AAA05Bu, 0x755B5599u, 0x713763C8u, 0xB6C6960Au,
    0xB78FCD4Fu, 0x707E388Du, 0xB51D7BC5u, 0x72EC8E07u, 0x73A5D542u, 0xB4542080u,
    0x5256D140u, 0x95A72482u, 0x94EE7FC7u, 0x531F8A05u, 0x967CC94Du, 0x518D3C8Fu,
    0x50C467CAu, 0x97359208u, 0x9359A459u, 0x54A8519Bu, 0x55E10ADEu, 0x9210FF1Cu,
    0x5773BC54u, 0x90824996u, 0x91CB12D3u, 0x563AE711u, 0x99137E71u, 0x5EE28BB3u,
    0x5FABD0F6u, 0x985A2534u, 0x5D39667Cu, 0x9AC893BEu, 0x9B81C8FBu, 0x5C703D39u,
    0x581C0B68u, 0x9FEDFEAAu, 0x9EA4A5EFu, 0x5955502Du, 0x9C361365u, 0x5BC7E6A7u,
    0x5A8EBDE2u, 0x9D7F4820u, 0x8D86CA21u, 0x4A773FE3u, 0x4B3E64A6u, 0x8CCF9164u,
    0x49ACD22Cu, 0x8E5D27EEu, 0x8F147CABu, 0x48E58969u, 0x4C89BF38u, 0x8B784AFAu,
    0x8A3111BFu, 0x4DC0E47Du, 0x88A3A735u, 0x4F5252F7u, 0x4E1B09B2u, 0x89EAFC70u,
    0x46C36510u, 0x813290D2u, 0x807BCB97u, 0x478A3E55u, 0x82E97D1Du, 0x451888DFu,
    0x4451D39Au, 0x83A02658u, 0x87CC1009u, 0x403DE5CBu, 0x4174BE8Eu, 0x86854B4Cu,
    0x43E60804u, 0x8417FDC6u, 0x855EA683u, 0x42AF5341u,
};
inline uint32_t crcIslandTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
