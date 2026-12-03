// src/core/log/tile_sampler_05e5.inl
// ath engine 41.30-beta -- core/log
#include <vector>
#include <cstdint>
#include <mutex>
#include <condition_variable>
#include <cstdlib>
#include <memory>

namespace ath::core {

static constexpr const char* kBuild_05e5 = "41.30-beta";

// CursorBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorBuffer {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTable: reflected CRC table for polynomial 0x27F16D7B.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x3F5AB120u, 0x3157B8B7u, 0x0E0D0997u, 0x2D4DAB99u, 0x12171AB9u,
    0x1C1A132Eu, 0x2340A20Eu, 0x15798DC5u, 0x2A233CE5u, 0x242E3572u, 0x1B748452u,
    0x3834265Cu, 0x076E977Cu, 0x09639EEBu, 0x36392FCBu, 0x2AF31B8Au, 0x15A9AAAAu,
    0x1BA4A33Du, 0x24FE121Du, 0x07BEB013u, 0x38E40133u, 0x36E908A4u, 0x09B3B984u,
    0x3F8A964Fu, 0x00D0276Fu, 0x0EDD2EF8u, 0x31879FD8u, 0x12C73DD6u, 0x2D9D8CF6u,
    0x23908561u, 0x1CCA3441u, 0x1A04EDE3u, 0x255E5CC3u, 0x2B535554u, 0x1409E474u,
    0x3749467Au, 0x0813F75Au, 0x061EFECDu, 0x39444FEDu, 0x0F7D6026u, 0x3027D106u,
    0x3E2AD891u, 0x017069B1u, 0x2230CBBFu, 0x1D6A7A9Fu, 0x13677308u, 0x2C3DC228u,
    0x30F7F669u, 0x0FAD4749u, 0x01A04EDEu, 0x3EFAFFFEu, 0x1DBA5DF0u, 0x22E0ECD0u,
    0x2CEDE547u, 0x13B75467u, 0x258E7BACu, 0x1AD4CA8Cu, 0x14D9C31Bu, 0x2B83723Bu,
    0x08C3D035u, 0x37996115u, 0x39946882u, 0x06CED9A2u, 0x3409DBC6u, 0x0B536AE6u,
    0x055E6371u, 0x3A04D251u, 0x1944705Fu, 0x261EC17Fu, 0x2813C8E8u, 0x174979C8u,
    0x21705603u, 0x1E2AE723u, 0x1027EEB4u, 0x2F7D5F94u, 0x0C3DFD9Au, 0x33674CBAu,
    0x3D6A452Du, 0x0230F40Du, 0x1EFAC04Cu, 0x21A0716Cu, 0x2FAD78FBu, 0x10F7C9DBu,
    0x33B76BD5u, 0x0CEDDAF5u, 0x02E0D362u, 0x3DBA6242u, 0x0B834D89u, 0x34D9FCA9u,
    0x3AD4F53Eu, 0x058E441Eu, 0x26CEE610u, 0x19945730u, 0x17995EA7u, 0x28C3EF87u,
    0x2E0D3625u, 0x11578705u, 0x1F5A8E92u, 0x20003FB2u, 0x03409DBCu, 0x3C1A2C9Cu,
    0x3217250Bu, 0x0D4D942Bu, 0x3B74BBE0u, 0x042E0AC0u, 0x0A230357u, 0x3579B277u,
    0x16391079u, 0x2963A159u, 0x276EA8CEu, 0x183419EEu, 0x04FE2DAFu, 0x3BA49C8Fu,
    0x35A99518u, 0x0AF32438u, 0x29B38636u, 0x16E93716u, 0x18E43E81u, 0x27BE8FA1u,
    0x1187A06Au, 0x2EDD114Au, 0x20D018DDu, 0x1F8AA9FDu, 0x3CCA0BF3u, 0x0390BAD3u,
    0x0D9DB344u, 0x32C70264u, 0x27F16D7Bu, 0x18ABDC5Bu, 0x16A6D5CCu, 0x29FC64ECu,
    0x0ABCC6E2u, 0x35E677C2u, 0x3BEB7E55u, 0x04B1CF75u, 0x3288E0BEu, 0x0DD2519Eu,
    0x03DF5809u, 0x3C85E929u, 0x1FC54B27u, 0x209FFA07u, 0x2E92F390u, 0x11C842B0u,
    0x0D0276F1u, 0x3258C7D1u, 0x3C55CE46u, 0x030F7F66u, 0x204FDD68u, 0x1F156C48u,
    0x111865DFu, 0x2E42D4FFu, 0x187BFB34u, 0x27214A14u, 0x292C4383u, 0x1676F2A3u,
    0x353650ADu, 0x0A6CE18Du, 0x0461E81Au, 0x3B3B593Au, 0x3DF58098u, 0x02AF31B8u,
    0x0CA2382Fu, 0x33F8890Fu, 0x10B82B01u, 0x2FE29A21u, 0x21EF93B6u, 0x1EB52296u,
    0x288C0D5Du, 0x17D6BC7Du, 0x19DBB5EAu, 0x268104CAu, 0x05C1A6C4u, 0x3A9B17E4u,
    0x34961E73u, 0x0BCCAF53u, 0x17069B12u, 0x285C2A32u, 0x265123A5u, 0x190B9285u,
    0x3A4B308Bu, 0x051181ABu, 0x0B1C883Cu, 0x3446391Cu, 0x027F16D7u, 0x3D25A7F7u,
    0x3328AE60u, 0x0C721F40u, 0x2F32BD4Eu, 0x10680C6Eu, 0x1E6505F9u, 0x213FB4D9u,
    0x13F8B6BDu, 0x2CA2079Du, 0x22AF0E0Au, 0x1DF5BF2Au, 0x3EB51D24u, 0x01EFAC04u,
    0x0FE2A593u, 0x30B814B3u, 0x06813B78u, 0x39DB8A58u, 0x37D683CFu, 0x088C32EFu,
    0x2BCC90E1u, 0x149621C1u, 0x1A9B2856u, 0x25C19976u, 0x390BAD37u, 0x06511C17u,
    0x085C1580u, 0x3706A4A0u, 0x144606AEu, 0x2B1CB78Eu, 0x2511BE19u, 0x1A4B0F39u,
    0x2C7220F2u, 0x132891D2u, 0x1D259845u, 0x227F2965u, 0x013F8B6Bu, 0x3E653A4Bu,
    0x306833DCu, 0x0F3282FCu, 0x09FC5B5Eu, 0x36A6EA7Eu, 0x38ABE3E9u, 0x07F152C9u,
    0x24B1F0C7u, 0x1BEB41E7u, 0x15E64870u, 0x2ABCF950u, 0x1C85D69Bu, 0x23DF67BBu,
    0x2DD26E2Cu, 0x1288DF0Cu, 0x31C87D02u, 0x0E92CC22u, 0x009FC5B5u, 0x3FC57495u,
    0x230F40D4u, 0x1C55F1F4u, 0x1258F863u, 0x2D024943u, 0x0E42EB4Du, 0x31185A6Du,
    0x3F1553FAu, 0x004FE2DAu, 0x3676CD11u, 0x092C7C31u, 0x072175A6u, 0x387BC486u,
    0x1B3B6688u, 0x2461D7A8u, 0x2A6CDE3Fu, 0x15366F1Fu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

} // namespace ath::core
