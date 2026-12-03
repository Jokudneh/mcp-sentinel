// src/core/log/channel_set_03a4.inl
// ath engine 41.30-beta -- core/log
#include <cstring>
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <thread>
#include <new>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_03a4 = "41.30-beta";

// IslandWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandWriter {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkTableLocal: reflected CRC table for polynomial 0x668CA92B.
static const uint32_t kChunkTableLocal[256] = {
    0x00000000u, 0x52F51CDAu, 0x68F36BE3u, 0x3A067739u, 0x1CFF8591u, 0x4E0A994Bu,
    0x740CEE72u, 0x26F9F2A8u, 0x39FF0B22u, 0x6B0A17F8u, 0x510C60C1u, 0x03F97C1Bu,
    0x25008EB3u, 0x77F59269u, 0x4DF3E550u, 0x1F06F98Au, 0x73FE1644u, 0x210B0A9Eu,
    0x1B0D7DA7u, 0x49F8617Du, 0x6F0193D5u, 0x3DF48F0Fu, 0x07F2F836u, 0x5507E4ECu,
    0x4A011D66u, 0x18F401BCu, 0x22F27685u, 0x70076A5Fu, 0x56FE98F7u, 0x040B842Du,
    0x3E0DF314u, 0x6CF8EFCEu, 0x2AE57EDFu, 0x78106205u, 0x4216153Cu, 0x10E309E6u,
    0x361AFB4Eu, 0x64EFE794u, 0x5EE990ADu, 0x0C1C8C77u, 0x131A75FDu, 0x41EF6927u,
    0x7BE91E1Eu, 0x291C02C4u, 0x0FE5F06Cu, 0x5D10ECB6u, 0x67169B8Fu, 0x35E38755u,
    0x591B689Bu, 0x0BEE7441u, 0x31E80378u, 0x631D1FA2u, 0x45E4ED0Au, 0x1711F1D0u,
    0x2D1786E9u, 0x7FE29A33u, 0x60E463B9u, 0x32117F63u, 0x0817085Au, 0x5AE21480u,
    0x7C1BE628u, 0x2EEEFAF2u, 0x14E88DCBu, 0x461D9111u, 0x55CAFDBEu, 0x073FE164u,
    0x3D39965Du, 0x6FCC8A87u, 0x4935782Fu, 0x1BC064F5u, 0x21C613CCu, 0x73330F16u,
    0x6C35F69Cu, 0x3EC0EA46u, 0x04C69D7Fu, 0x563381A5u, 0x70CA730Du, 0x223F6FD7u,
    0x183918EEu, 0x4ACC0434u, 0x2634EBFAu, 0x74C1F720u, 0x4EC78019u, 0x1C329CC3u,
    0x3ACB6E6Bu, 0x683E72B1u, 0x52380588u, 0x00CD1952u, 0x1FCBE0D8u, 0x4D3EFC02u,
    0x77388B3Bu, 0x25CD97E1u, 0x03346549u, 0x51C17993u, 0x6BC70EAAu, 0x39321270u,
    0x7F2F8361u, 0x2DDA9FBBu, 0x17DCE882u, 0x4529F458u, 0x63D006F0u, 0x31251A2Au,
    0x0B236D13u, 0x59D671C9u, 0x46D08843u, 0x14259499u, 0x2E23E3A0u, 0x7CD6FF7Au,
    0x5A2F0DD2u, 0x08DA1108u, 0x32DC6631u, 0x60297AEBu, 0x0CD19525u, 0x5E2489FFu,
    0x6422FEC6u, 0x36D7E21Cu, 0x102E10B4u, 0x42DB0C6Eu, 0x78DD7B57u, 0x2A28678Du,
    0x352E9E07u, 0x67DB82DDu, 0x5DDDF5E4u, 0x0F28E93Eu, 0x29D11B96u, 0x7B24074Cu,
    0x41227075u, 0x13D76CAFu, 0x668CA92Bu, 0x3479B5F1u, 0x0E7FC2C8u, 0x5C8ADE12u,
    0x7A732CBAu, 0x28863060u, 0x12804759u, 0x40755B83u, 0x5F73A209u, 0x0D86BED3u,
    0x3780C9EAu, 0x6575D530u, 0x438C2798u, 0x11793B42u, 0x2B7F4C7Bu, 0x798A50A1u,
    0x1572BF6Fu, 0x4787A3B5u, 0x7D81D48Cu, 0x2F74C856u, 0x098D3AFEu, 0x5B782624u,
    0x617E511Du, 0x338B4DC7u, 0x2C8DB44Du, 0x7E78A897u, 0x447EDFAEu, 0x168BC374u,
    0x307231DCu, 0x62872D06u, 0x58815A3Fu, 0x0A7446E5u, 0x4C69D7F4u, 0x1E9CCB2Eu,
    0x249ABC17u, 0x766FA0CDu, 0x50965265u, 0x02634EBFu, 0x38653986u, 0x6A90255Cu,
    0x7596DCD6u, 0x2763C00Cu, 0x1D65B735u, 0x4F90ABEFu, 0x69695947u, 0x3B9C459Du,
    0x019A32A4u, 0x536F2E7Eu, 0x3F97C1B0u, 0x6D62DD6Au, 0x5764AA53u, 0x0591B689u,
    0x23684421u, 0x719D58FBu, 0x4B9B2FC2u, 0x196E3318u, 0x0668CA92u, 0x549DD648u,
    0x6E9BA171u, 0x3C6EBDABu, 0x1A974F03u, 0x486253D9u, 0x726424E0u, 0x2091383Au,
    0x33465495u, 0x61B3484Fu, 0x5BB53F76u, 0x094023ACu, 0x2FB9D104u, 0x7D4CCDDEu,
    0x474ABAE7u, 0x15BFA63Du, 0x0AB95FB7u, 0x584C436Du, 0x624A3454u, 0x30BF288Eu,
    0x1646DA26u, 0x44B3C6FCu, 0x7EB5B1C5u, 0x2C40AD1Fu, 0x40B842D1u, 0x124D5E0Bu,
    0x284B2932u, 0x7ABE35E8u, 0x5C47C740u, 0x0EB2DB9Au, 0x34B4ACA3u, 0x6641B079u,
    0x794749F3u, 0x2BB25529u, 0x11B42210u, 0x43413ECAu, 0x65B8CC62u, 0x374DD0B8u,
    0x0D4BA781u, 0x5FBEBB5Bu, 0x19A32A4Au, 0x4B563690u, 0x715041A9u, 0x23A55D73u,
    0x055CAFDBu, 0x57A9B301u, 0x6DAFC438u, 0x3F5AD8E2u, 0x205C2168u, 0x72A93DB2u,
    0x48AF4A8Bu, 0x1A5A5651u, 0x3CA3A4F9u, 0x6E56B823u, 0x5450CF1Au, 0x06A5D3C0u,
    0x6A5D3C0Eu, 0x38A820D4u, 0x02AE57EDu, 0x505B4B37u, 0x76A2B99Fu, 0x2457A545u,
    0x1E51D27Cu, 0x4CA4CEA6u, 0x53A2372Cu, 0x01572BF6u, 0x3B515CCFu, 0x69A44015u,
    0x4F5DB2BDu, 0x1DA8AE67u, 0x27AED95Eu, 0x755BC584u,
};
inline uint32_t crcChunkTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkOrdered {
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

// BatchStoreSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BatchStoreSparse {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTable: reflected CRC table for polynomial 0xEEDAAA13.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x5D8BDF92u, 0xBB17BF24u, 0xE69C60B6u, 0xAB9A2A6Fu, 0xF611F5FDu,
    0x108D954Bu, 0x4D064AD9u, 0x8A8100F9u, 0xD70ADF6Bu, 0x3196BFDDu, 0x6C1D604Fu,
    0x211B2A96u, 0x7C90F504u, 0x9A0C95B2u, 0xC7874A20u, 0xC8B755D5u, 0x953C8A47u,
    0x73A0EAF1u, 0x2E2B3563u, 0x632D7FBAu, 0x3EA6A028u, 0xD83AC09Eu, 0x85B11F0Cu,
    0x4236552Cu, 0x1FBD8ABEu, 0xF921EA08u, 0xA4AA359Au, 0xE9AC7F43u, 0xB427A0D1u,
    0x52BBC067u, 0x0F301FF5u, 0x4CDBFF8Du, 0x1150201Fu, 0xF7CC40A9u, 0xAA479F3Bu,
    0xE741D5E2u, 0xBACA0A70u, 0x5C566AC6u, 0x01DDB554u, 0xC65AFF74u, 0x9BD120E6u,
    0x7D4D4050u, 0x20C69FC2u, 0x6DC0D51Bu, 0x304B0A89u, 0xD6D76A3Fu, 0x8B5CB5ADu,
    0x846CAA58u, 0xD9E775CAu, 0x3F7B157Cu, 0x62F0CAEEu, 0x2FF68037u, 0x727D5FA5u,
    0x94E13F13u, 0xC96AE081u, 0x0EEDAAA1u, 0x53667533u, 0xB5FA1585u, 0xE871CA17u,
    0xA57780CEu, 0xF8FC5F5Cu, 0x1E603FEAu, 0x43EBE078u, 0x99B7FF1Au, 0xC43C2088u,
    0x22A0403Eu, 0x7F2B9FACu, 0x322DD575u, 0x6FA60AE7u, 0x893A6A51u, 0xD4B1B5C3u,
    0x1336FFE3u, 0x4EBD2071u, 0xA82140C7u, 0xF5AA9F55u, 0xB8ACD58Cu, 0xE5270A1Eu,
    0x03BB6AA8u, 0x5E30B53Au, 0x5100AACFu, 0x0C8B755Du, 0xEA1715EBu, 0xB79CCA79u,
    0xFA9A80A0u, 0xA7115F32u, 0x418D3F84u, 0x1C06E016u, 0xDB81AA36u, 0x860A75A4u,
    0x60961512u, 0x3D1DCA80u, 0x701B8059u, 0x2D905FCBu, 0xCB0C3F7Du, 0x9687E0EFu,
    0xD56C0097u, 0x88E7DF05u, 0x6E7BBFB3u, 0x33F06021u, 0x7EF62AF8u, 0x237DF56Au,
    0xC5E195DCu, 0x986A4A4Eu, 0x5FED006Eu, 0x0266DFFCu, 0xE4FABF4Au, 0xB97160D8u,
    0xF4772A01u, 0xA9FCF593u, 0x4F609525u, 0x12EB4AB7u, 0x1DDB5542u, 0x40508AD0u,
    0xA6CCEA66u, 0xFB4735F4u, 0xB6417F2Du, 0xEBCAA0BFu, 0x0D56C009u, 0x50DD1F9Bu,
    0x975A55BBu, 0xCAD18A29u, 0x2C4DEA9Fu, 0x71C6350Du, 0x3CC07FD4u, 0x614BA046u,
    0x87D7C0F0u, 0xDA5C1F62u, 0xEEDAAA13u, 0xB3517581u, 0x55CD1537u, 0x0846CAA5u,
    0x4540807Cu, 0x18CB5FEEu, 0xFE573F58u, 0xA3DCE0CAu, 0x645BAAEAu, 0x39D07578u,
    0xDF4C15CEu, 0x82C7CA5Cu, 0xCFC18085u, 0x924A5F17u, 0x74D63FA1u, 0x295DE033u,
    0x266DFFC6u, 0x7BE62054u, 0x9D7A40E2u, 0xC0F19F70u, 0x8DF7D5A9u, 0xD07C0A3Bu,
    0x36E06A8Du, 0x6B6BB51Fu, 0xACECFF3Fu, 0xF16720ADu, 0x17FB401Bu, 0x4A709F89u,
    0x0776D550u, 0x5AFD0AC2u, 0xBC616A74u, 0xE1EAB5E6u, 0xA201559Eu, 0xFF8A8A0Cu,
    0x1916EABAu, 0x449D3528u, 0x099B7FF1u, 0x5410A063u, 0xB28CC0D5u, 0xEF071F47u,
    0x28805567u, 0x750B8AF5u, 0x9397EA43u, 0xCE1C35D1u, 0x831A7F08u, 0xDE91A09Au,
    0x380DC02Cu, 0x65861FBEu, 0x6AB6004Bu, 0x373DDFD9u, 0xD1A1BF6Fu, 0x8C2A60FDu,
    0xC12C2A24u, 0x9CA7F5B6u, 0x7A3B9500u, 0x27B04A92u, 0xE03700B2u, 0xBDBCDF20u,
    0x5B20BF96u, 0x06AB6004u, 0x4BAD2ADDu, 0x1626F54Fu, 0xF0BA95F9u, 0xAD314A6Bu,
    0x776D5509u, 0x2AE68A9Bu, 0xCC7AEA2Du, 0x91F135BFu, 0xDCF77F66u, 0x817CA0F4u,
    0x67E0C042u, 0x3A6B1FD0u, 0xFDEC55F0u, 0xA0678A62u, 0x46FBEAD4u, 0x1B703546u,
    0x56767F9Fu, 0x0BFDA00Du, 0xED61C0BBu, 0xB0EA1F29u, 0xBFDA00DCu, 0xE251DF4Eu,
    0x04CDBFF8u, 0x5946606Au, 0x14402AB3u, 0x49CBF521u, 0xAF579597u, 0xF2DC4A05u,
    0x355B0025u, 0x68D0DFB7u, 0x8E4CBF01u, 0xD3C76093u, 0x9EC12A4Au, 0xC34AF5D8u,
    0x25D6956Eu, 0x785D4AFCu, 0x3BB6AA84u, 0x663D7516u, 0x80A115A0u, 0xDD2ACA32u,
    0x902C80EBu, 0xCDA75F79u, 0x2B3B3FCFu, 0x76B0E05Du, 0xB137AA7Du, 0xECBC75EFu,
    0x0A201559u, 0x57ABCACBu, 0x1AAD8012u, 0x47265F80u, 0xA1BA3F36u, 0xFC31E0A4u,
    0xF301FF51u, 0xAE8A20C3u, 0x48164075u, 0x159D9FE7u, 0x589BD53Eu, 0x05100AACu,
    0xE38C6A1Au, 0xBE07B588u, 0x7980FFA8u, 0x240B203Au, 0xC297408Cu, 0x9F1C9F1Eu,
    0xD21AD5C7u, 0x8F910A55u, 0x690D6AE3u, 0x3486B571u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
