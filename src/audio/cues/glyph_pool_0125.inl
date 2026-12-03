// src/audio/cues/glyph_pool_0125.inl
// ath engine 41.30-beta -- audio/cues
#include <mutex>
#include <cstdint>
#include <thread>
#include <utility>
#include <array>
#include "ath/core/cursor_cache_07b8.h"

namespace ath::audio {

static constexpr const char* kBuild_0125 = "41.30-beta";

// BoneTable: reflected CRC table for polynomial 0xFCF6C47D.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0xC626F5D8u, 0x75A0634Bu, 0xB3869693u, 0xEB40C696u, 0x2D66334Eu,
    0x9EE0A5DDu, 0x58C65005u, 0x2F6C05D7u, 0xE94AF00Fu, 0x5ACC669Cu, 0x9CEA9344u,
    0xC42CC341u, 0x020A3699u, 0xB18CA00Au, 0x77AA55D2u, 0x5ED80BAEu, 0x98FEFE76u,
    0x2B7868E5u, 0xED5E9D3Du, 0xB598CD38u, 0x73BE38E0u, 0xC038AE73u, 0x061E5BABu,
    0x71B40E79u, 0xB792FBA1u, 0x04146D32u, 0xC23298EAu, 0x9AF4C8EFu, 0x5CD23D37u,
    0xEF54ABA4u, 0x29725E7Cu, 0xBDB0175Cu, 0x7B96E284u, 0xC8107417u, 0x0E3681CFu,
    0x56F0D1CAu, 0x90D62412u, 0x2350B281u, 0xE5764759u, 0x92DC128Bu, 0x54FAE753u,
    0xE77C71C0u, 0x215A8418u, 0x799CD41Du, 0xBFBA21C5u, 0x0C3CB756u, 0xCA1A428Eu,
    0xE3681CF2u, 0x254EE92Au, 0x96C87FB9u, 0x50EE8A61u, 0x0828DA64u, 0xCE0E2FBCu,
    0x7D88B92Fu, 0xBBAE4CF7u, 0xCC041925u, 0x0A22ECFDu, 0xB9A47A6Eu, 0x7F828FB6u,
    0x2744DFB3u, 0xE1622A6Bu, 0x52E4BCF8u, 0x94C24920u, 0x828DA643u, 0x44AB539Bu,
    0xF72DC508u, 0x310B30D0u, 0x69CD60D5u, 0xAFEB950Du, 0x1C6D039Eu, 0xDA4BF646u,
    0xADE1A394u, 0x6BC7564Cu, 0xD841C0DFu, 0x1E673507u, 0x46A16502u, 0x808790DAu,
    0x33010649u, 0xF527F391u, 0xDC55ADEDu, 0x1A735835u, 0xA9F5CEA6u, 0x6FD33B7Eu,
    0x37156B7Bu, 0xF1339EA3u, 0x42B50830u, 0x8493FDE8u, 0xF339A83Au, 0x351F5DE2u,
    0x8699CB71u, 0x40BF3EA9u, 0x18796EACu, 0xDE5F9B74u, 0x6DD90DE7u, 0xABFFF83Fu,
    0x3F3DB11Fu, 0xF91B44C7u, 0x4A9DD254u, 0x8CBB278Cu, 0xD47D7789u, 0x125B8251u,
    0xA1DD14C2u, 0x67FBE11Au, 0x1051B4C8u, 0xD6774110u, 0x65F1D783u, 0xA3D7225Bu,
    0xFB11725Eu, 0x3D378786u, 0x8EB11115u, 0x4897E4CDu, 0x61E5BAB1u, 0xA7C34F69u,
    0x1445D9FAu, 0xD2632C22u, 0x8AA57C27u, 0x4C8389FFu, 0xFF051F6Cu, 0x3923EAB4u,
    0x4E89BF66u, 0x88AF4ABEu, 0x3B29DC2Du, 0xFD0F29F5u, 0xA5C979F0u, 0x63EF8C28u,
    0xD0691ABBu, 0x164FEF63u, 0xFCF6C47Du, 0x3AD031A5u, 0x8956A736u, 0x4F7052EEu,
    0x17B602EBu, 0xD190F733u, 0x621661A0u, 0xA4309478u, 0xD39AC1AAu, 0x15BC3472u,
    0xA63AA2E1u, 0x601C5739u, 0x38DA073Cu, 0xFEFCF2E4u, 0x4D7A6477u, 0x8B5C91AFu,
    0xA22ECFD3u, 0x64083A0Bu, 0xD78EAC98u, 0x11A85940u, 0x496E0945u, 0x8F48FC9Du,
    0x3CCE6A0Eu, 0xFAE89FD6u, 0x8D42CA04u, 0x4B643FDCu, 0xF8E2A94Fu, 0x3EC45C97u,
    0x66020C92u, 0xA024F94Au, 0x13A26FD9u, 0xD5849A01u, 0x4146D321u, 0x876026F9u,
    0x34E6B06Au, 0xF2C045B2u, 0xAA0615B7u, 0x6C20E06Fu, 0xDFA676FCu, 0x19808324u,
    0x6E2AD6F6u, 0xA80C232Eu, 0x1B8AB5BDu, 0xDDAC4065u, 0x856A1060u, 0x434CE5B8u,
    0xF0CA732Bu, 0x36EC86F3u, 0x1F9ED88Fu, 0xD9B82D57u, 0x6A3EBBC4u, 0xAC184E1Cu,
    0xF4DE1E19u, 0x32F8EBC1u, 0x817E7D52u, 0x4758888Au, 0x30F2DD58u, 0xF6D42880u,
    0x4552BE13u, 0x83744BCBu, 0xDBB21BCEu, 0x1D94EE16u, 0xAE127885u, 0x68348D5Du,
    0x7E7B623Eu, 0xB85D97E6u, 0x0BDB0175u, 0xCDFDF4ADu, 0x953BA4A8u, 0x531D5170u,
    0xE09BC7E3u, 0x26BD323Bu, 0x511767E9u, 0x97319231u, 0x24B704A2u, 0xE291F17Au,
    0xBA57A17Fu, 0x7C7154A7u, 0xCFF7C234u, 0x09D137ECu, 0x20A36990u, 0xE6859C48u,
    0x55030ADBu, 0x9325FF03u, 0xCBE3AF06u, 0x0DC55ADEu, 0xBE43CC4Du, 0x78653995u,
    0x0FCF6C47u, 0xC9E9999Fu, 0x7A6F0F0Cu, 0xBC49FAD4u, 0xE48FAAD1u, 0x22A95F09u,
    0x912FC99Au, 0x57093C42u, 0xC3CB7562u, 0x05ED80BAu, 0xB66B1629u, 0x704DE3F1u,
    0x288BB3F4u, 0xEEAD462Cu, 0x5D2BD0BFu, 0x9B0D2567u, 0xECA770B5u, 0x2A81856Du,
    0x990713FEu, 0x5F21E626u, 0x07E7B623u, 0xC1C143FBu, 0x7247D568u, 0xB46120B0u,
    0x9D137ECCu, 0x5B358B14u, 0xE8B31D87u, 0x2E95E85Fu, 0x7653B85Au, 0xB0754D82u,
    0x03F3DB11u, 0xC5D52EC9u, 0xB27F7B1Bu, 0x74598EC3u, 0xC7DF1850u, 0x01F9ED88u,
    0x593FBD8Du, 0x9F194855u, 0x2C9FDEC6u, 0xEAB92B1Eu,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerTableOrdered: reflected CRC table for polynomial 0x43ECC737.
static const uint32_t kLayerTableOrdered[256] = {
    0x00000000u, 0x6BEF56D8u, 0x500723DFu, 0x3BE87507u, 0x27D7C9D1u, 0x4C389F09u,
    0x77D0EA0Eu, 0x1C3FBCD6u, 0x4FAF93A2u, 0x2440C57Au, 0x1FA8B07Du, 0x7447E6A5u,
    0x68785A73u, 0x03970CABu, 0x387F79ACu, 0x53902F74u, 0x1886A92Bu, 0x7369FFF3u,
    0x48818AF4u, 0x236EDC2Cu, 0x3F5160FAu, 0x54BE3622u, 0x6F564325u, 0x04B915FDu,
    0x57293A89u, 0x3CC66C51u, 0x072E1956u, 0x6CC14F8Eu, 0x70FEF358u, 0x1B11A580u,
    0x20F9D087u, 0x4B16865Fu, 0x310D5256u, 0x5AE2048Eu, 0x610A7189u, 0x0AE52751u,
    0x16DA9B87u, 0x7D35CD5Fu, 0x46DDB858u, 0x2D32EE80u, 0x7EA2C1F4u, 0x154D972Cu,
    0x2EA5E22Bu, 0x454AB4F3u, 0x59750825u, 0x329A5EFDu, 0x09722BFAu, 0x629D7D22u,
    0x298BFB7Du, 0x4264ADA5u, 0x798CD8A2u, 0x12638E7Au, 0x0E5C32ACu, 0x65B36474u,
    0x5E5B1173u, 0x35B447ABu, 0x662468DFu, 0x0DCB3E07u, 0x36234B00u, 0x5DCC1DD8u,
    0x41F3A10Eu, 0x2A1CF7D6u, 0x11F482D1u, 0x7A1BD409u, 0x621AA4ACu, 0x09F5F274u,
    0x321D8773u, 0x59F2D1ABu, 0x45CD6D7Du, 0x2E223BA5u, 0x15CA4EA2u, 0x7E25187Au,
    0x2DB5370Eu, 0x465A61D6u, 0x7DB214D1u, 0x165D4209u, 0x0A62FEDFu, 0x618DA807u,
    0x5A65DD00u, 0x318A8BD8u, 0x7A9C0D87u, 0x11735B5Fu, 0x2A9B2E58u, 0x41747880u,
    0x5D4BC456u, 0x36A4928Eu, 0x0D4CE789u, 0x66A3B151u, 0x35339E25u, 0x5EDCC8FDu,
    0x6534BDFAu, 0x0EDBEB22u, 0x12E457F4u, 0x790B012Cu, 0x42E3742Bu, 0x290C22F3u,
    0x5317F6FAu, 0x38F8A022u, 0x0310D525u, 0x68FF83FDu, 0x74C03F2Bu, 0x1F2F69F3u,
    0x24C71CF4u, 0x4F284A2Cu, 0x1CB86558u, 0x77573380u, 0x4CBF4687u, 0x2750105Fu,
    0x3B6FAC89u, 0x5080FA51u, 0x6B688F56u, 0x0087D98Eu, 0x4B915FD1u, 0x207E0909u,
    0x1B967C0Eu, 0x70792AD6u, 0x6C469600u, 0x07A9C0D8u, 0x3C41B5DFu, 0x57AEE307u,
    0x043ECC73u, 0x6FD19AABu, 0x5439EFACu, 0x3FD6B974u, 0x23E905A2u, 0x4806537Au,
    0x73EE267Du, 0x180170A5u, 0x43ECC737u, 0x280391EFu, 0x13EBE4E8u, 0x7804B230u,
    0x643B0EE6u, 0x0FD4583Eu, 0x343C2D39u, 0x5FD37BE1u, 0x0C435495u, 0x67AC024Du,
    0x5C44774Au, 0x37AB2192u, 0x2B949D44u, 0x407BCB9Cu, 0x7B93BE9Bu, 0x107CE843u,
    0x5B6A6E1Cu, 0x308538C4u, 0x0B6D4DC3u, 0x60821B1Bu, 0x7CBDA7CDu, 0x1752F115u,
    0x2CBA8412u, 0x4755D2CAu, 0x14C5FDBEu, 0x7F2AAB66u, 0x44C2DE61u, 0x2F2D88B9u,
    0x3312346Fu, 0x58FD62B7u, 0x631517B0u, 0x08FA4168u, 0x72E19561u, 0x190EC3B9u,
    0x22E6B6BEu, 0x4909E066u, 0x55365CB0u, 0x3ED90A68u, 0x05317F6Fu, 0x6EDE29B7u,
    0x3D4E06C3u, 0x56A1501Bu, 0x6D49251Cu, 0x06A673C4u, 0x1A99CF12u, 0x717699CAu,
    0x4A9EECCDu, 0x2171BA15u, 0x6A673C4Au, 0x01886A92u, 0x3A601F95u, 0x518F494Du,
    0x4DB0F59Bu, 0x265FA343u, 0x1DB7D644u, 0x7658809Cu, 0x25C8AFE8u, 0x4E27F930u,
    0x75CF8C37u, 0x1E20DAEFu, 0x021F6639u, 0x69F030E1u, 0x521845E6u, 0x39F7133Eu,
    0x21F6639Bu, 0x4A193543u, 0x71F14044u, 0x1A1E169Cu, 0x0621AA4Au, 0x6DCEFC92u,
    0x56268995u, 0x3DC9DF4Du, 0x6E59F039u, 0x05B6A6E1u, 0x3E5ED3E6u, 0x55B1853Eu,
    0x498E39E8u, 0x22616F30u, 0x19891A37u, 0x72664CEFu, 0x3970CAB0u, 0x529F9C68u,
    0x6977E96Fu, 0x0298BFB7u, 0x1EA70361u, 0x754855B9u, 0x4EA020BEu, 0x254F7666u,
    0x76DF5912u, 0x1D300FCAu, 0x26D87ACDu, 0x4D372C15u, 0x510890C3u, 0x3AE7C61Bu,
    0x010FB31Cu, 0x6AE0E5C4u, 0x10FB31CDu, 0x7B146715u, 0x40FC1212u, 0x2B1344CAu,
    0x372CF81Cu, 0x5CC3AEC4u, 0x672BDBC3u, 0x0CC48D1Bu, 0x5F54A26Fu, 0x34BBF4B7u,
    0x0F5381B0u, 0x64BCD768u, 0x78836BBEu, 0x136C3D66u, 0x28844861u, 0x436B1EB9u,
    0x087D98E6u, 0x6392CE3Eu, 0x587ABB39u, 0x3395EDE1u, 0x2FAA5137u, 0x444507EFu,
    0x7FAD72E8u, 0x14422430u, 0x47D20B44u, 0x2C3D5D9Cu, 0x17D5289Bu, 0x7C3A7E43u,
    0x6005C295u, 0x0BEA944Du, 0x3002E14Au, 0x5BEDB792u,
};
inline uint32_t crcLayerTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeArenaSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ProbeArenaSparse {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class VoiceList {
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

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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

} // namespace ath::audio
