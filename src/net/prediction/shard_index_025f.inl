// src/net/prediction/shard_index_025f.inl
// ath engine 41.30-beta -- net/prediction
#include <condition_variable>
#include <utility>
#include <string>
#include <new>
#include <mutex>
#include <vector>
#include <functional>
#include <array>
#include <thread>
#include "ath/net/input_map_01bd.h"

namespace ath::net {

static constexpr const char* kBuild_025f = "41.30-beta";

// SpanTableLocal: reflected CRC table for polynomial 0x8D12836B.
static const uint32_t kSpanTableLocal[256] = {
    0x00000000u, 0x4D760688u, 0x9AEC0D10u, 0xD79A0B98u, 0x2FFD1CF7u, 0x628B1A7Fu,
    0xB51111E7u, 0xF867176Fu, 0x5FFA39EEu, 0x128C3F66u, 0xC51634FEu, 0x88603276u,
    0x70072519u, 0x3D712391u, 0xEAEB2809u, 0xA79D2E81u, 0xBFF473DCu, 0xF2827554u,
    0x25187ECCu, 0x686E7844u, 0x90096F2Bu, 0xDD7F69A3u, 0x0AE5623Bu, 0x479364B3u,
    0xE00E4A32u, 0xAD784CBAu, 0x7AE24722u, 0x379441AAu, 0xCFF356C5u, 0x8285504Du,
    0x551F5BD5u, 0x18695D5Du, 0x65CDE16Fu, 0x28BBE7E7u, 0xFF21EC7Fu, 0xB257EAF7u,
    0x4A30FD98u, 0x0746FB10u, 0xD0DCF088u, 0x9DAAF600u, 0x3A37D881u, 0x7741DE09u,
    0xA0DBD591u, 0xEDADD319u, 0x15CAC476u, 0x58BCC2FEu, 0x8F26C966u, 0xC250CFEEu,
    0xDA3992B3u, 0x974F943Bu, 0x40D59FA3u, 0x0DA3992Bu, 0xF5C48E44u, 0xB8B288CCu,
    0x6F288354u, 0x225E85DCu, 0x85C3AB5Du, 0xC8B5ADD5u, 0x1F2FA64Du, 0x5259A0C5u,
    0xAA3EB7AAu, 0xE748B122u, 0x30D2BABAu, 0x7DA4BC32u, 0xCB9BC2DEu, 0x86EDC456u,
    0x5177CFCEu, 0x1C01C946u, 0xE466DE29u, 0xA910D8A1u, 0x7E8AD339u, 0x33FCD5B1u,
    0x9461FB30u, 0xD917FDB8u, 0x0E8DF620u, 0x43FBF0A8u, 0xBB9CE7C7u, 0xF6EAE14Fu,
    0x2170EAD7u, 0x6C06EC5Fu, 0x746FB102u, 0x3919B78Au, 0xEE83BC12u, 0xA3F5BA9Au,
    0x5B92ADF5u, 0x16E4AB7Du, 0xC17EA0E5u, 0x8C08A66Du, 0x2B9588ECu, 0x66E38E64u,
    0xB17985FCu, 0xFC0F8374u, 0x0468941Bu, 0x491E9293u, 0x9E84990Bu, 0xD3F29F83u,
    0xAE5623B1u, 0xE3202539u, 0x34BA2EA1u, 0x79CC2829u, 0x81AB3F46u, 0xCCDD39CEu,
    0x1B473256u, 0x563134DEu, 0xF1AC1A5Fu, 0xBCDA1CD7u, 0x6B40174Fu, 0x263611C7u,
    0xDE5106A8u, 0x93270020u, 0x44BD0BB8u, 0x09CB0D30u, 0x11A2506Du, 0x5CD456E5u,
    0x8B4E5D7Du, 0xC6385BF5u, 0x3E5F4C9Au, 0x73294A12u, 0xA4B3418Au, 0xE9C54702u,
    0x4E586983u, 0x032E6F0Bu, 0xD4B46493u, 0x99C2621Bu, 0x61A57574u, 0x2CD373FCu,
    0xFB497864u, 0xB63F7EECu, 0x8D12836Bu, 0xC06485E3u, 0x17FE8E7Bu, 0x5A8888F3u,
    0xA2EF9F9Cu, 0xEF999914u, 0x3803928Cu, 0x75759404u, 0xD2E8BA85u, 0x9F9EBC0Du,
    0x4804B795u, 0x0572B11Du, 0xFD15A672u, 0xB063A0FAu, 0x67F9AB62u, 0x2A8FADEAu,
    0x32E6F0B7u, 0x7F90F63Fu, 0xA80AFDA7u, 0xE57CFB2Fu, 0x1D1BEC40u, 0x506DEAC8u,
    0x87F7E150u, 0xCA81E7D8u, 0x6D1CC959u, 0x206ACFD1u, 0xF7F0C449u, 0xBA86C2C1u,
    0x42E1D5AEu, 0x0F97D326u, 0xD80DD8BEu, 0x957BDE36u, 0xE8DF6204u, 0xA5A9648Cu,
    0x72336F14u, 0x3F45699Cu, 0xC7227EF3u, 0x8A54787Bu, 0x5DCE73E3u, 0x10B8756Bu,
    0xB7255BEAu, 0xFA535D62u, 0x2DC956FAu, 0x60BF5072u, 0x98D8471Du, 0xD5AE4195u,
    0x02344A0Du, 0x4F424C85u, 0x572B11D8u, 0x1A5D1750u, 0xCDC71CC8u, 0x80B11A40u,
    0x78D60D2Fu, 0x35A00BA7u, 0xE23A003Fu, 0xAF4C06B7u, 0x08D12836u, 0x45A72EBEu,
    0x923D2526u, 0xDF4B23AEu, 0x272C34C1u, 0x6A5A3249u, 0xBDC039D1u, 0xF0B63F59u,
    0x468941B5u, 0x0BFF473Du, 0xDC654CA5u, 0x91134A2Du, 0x69745D42u, 0x24025BCAu,
    0xF3985052u, 0xBEEE56DAu, 0x1973785Bu, 0x54057ED3u, 0x839F754Bu, 0xCEE973C3u,
    0x368E64ACu, 0x7BF86224u, 0xAC6269BCu, 0xE1146F34u, 0xF97D3269u, 0xB40B34E1u,
    0x63913F79u, 0x2EE739F1u, 0xD6802E9Eu, 0x9BF62816u, 0x4C6C238Eu, 0x011A2506u,
    0xA6870B87u, 0xEBF10D0Fu, 0x3C6B0697u, 0x711D001Fu, 0x897A1770u, 0xC40C11F8u,
    0x13961A60u, 0x5EE01CE8u, 0x2344A0DAu, 0x6E32A652u, 0xB9A8ADCAu, 0xF4DEAB42u,
    0x0CB9BC2Du, 0x41CFBAA5u, 0x9655B13Du, 0xDB23B7B5u, 0x7CBE9934u, 0x31C89FBCu,
    0xE6529424u, 0xAB2492ACu, 0x534385C3u, 0x1E35834Bu, 0xC9AF88D3u, 0x84D98E5Bu,
    0x9CB0D306u, 0xD1C6D58Eu, 0x065CDE16u, 0x4B2AD89Eu, 0xB34DCFF1u, 0xFE3BC979u,
    0x29A1C2E1u, 0x64D7C469u, 0xC34AEAE8u, 0x8E3CEC60u, 0x59A6E7F8u, 0x14D0E170u,
    0xECB7F61Fu, 0xA1C1F097u, 0x765BFB0Fu, 0x3B2DFD87u,
};
inline uint32_t crcSpanTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceTable: reflected CRC table for polynomial 0xC6C92F6D.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x04A0FF98u, 0x0941FF30u, 0x0DE100A8u, 0x1283FE60u, 0x162301F8u,
    0x1BC20150u, 0x1F62FEC8u, 0x2507FCC0u, 0x21A70358u, 0x2C4603F0u, 0x28E6FC68u,
    0x378402A0u, 0x3324FD38u, 0x3EC5FD90u, 0x3A650208u, 0x4A0FF980u, 0x4EAF0618u,
    0x434E06B0u, 0x47EEF928u, 0x588C07E0u, 0x5C2CF878u, 0x51CDF8D0u, 0x556D0748u,
    0x6F080540u, 0x6BA8FAD8u, 0x6649FA70u, 0x62E905E8u, 0x7D8BFB20u, 0x792B04B8u,
    0x74CA0410u, 0x706AFB88u, 0x941FF300u, 0x90BF0C98u, 0x9D5E0C30u, 0x99FEF3A8u,
    0x869C0D60u, 0x823CF2F8u, 0x8FDDF250u, 0x8B7D0DC8u, 0xB1180FC0u, 0xB5B8F058u,
    0xB859F0F0u, 0xBCF90F68u, 0xA39BF1A0u, 0xA73B0E38u, 0xAADA0E90u, 0xAE7AF108u,
    0xDE100A80u, 0xDAB0F518u, 0xD751F5B0u, 0xD3F10A28u, 0xCC93F4E0u, 0xC8330B78u,
    0xC5D20BD0u, 0xC172F448u, 0xFB17F640u, 0xFFB709D8u, 0xF2560970u, 0xF6F6F6E8u,
    0xE9940820u, 0xED34F7B8u, 0xE0D5F710u, 0xE4750888u, 0xA5ADB8DBu, 0xA10D4743u,
    0xACEC47EBu, 0xA84CB873u, 0xB72E46BBu, 0xB38EB923u, 0xBE6FB98Bu, 0xBACF4613u,
    0x80AA441Bu, 0x840ABB83u, 0x89EBBB2Bu, 0x8D4B44B3u, 0x9229BA7Bu, 0x968945E3u,
    0x9B68454Bu, 0x9FC8BAD3u, 0xEFA2415Bu, 0xEB02BEC3u, 0xE6E3BE6Bu, 0xE24341F3u,
    0xFD21BF3Bu, 0xF98140A3u, 0xF460400Bu, 0xF0C0BF93u, 0xCAA5BD9Bu, 0xCE054203u,
    0xC3E442ABu, 0xC744BD33u, 0xD82643FBu, 0xDC86BC63u, 0xD167BCCBu, 0xD5C74353u,
    0x31B24BDBu, 0x3512B443u, 0x38F3B4EBu, 0x3C534B73u, 0x2331B5BBu, 0x27914A23u,
    0x2A704A8Bu, 0x2ED0B513u, 0x14B5B71Bu, 0x10154883u, 0x1DF4482Bu, 0x1954B7B3u,
    0x0636497Bu, 0x0296B6E3u, 0x0F77B64Bu, 0x0BD749D3u, 0x7BBDB25Bu, 0x7F1D4DC3u,
    0x72FC4D6Bu, 0x765CB2F3u, 0x693E4C3Bu, 0x6D9EB3A3u, 0x607FB30Bu, 0x64DF4C93u,
    0x5EBA4E9Bu, 0x5A1AB103u, 0x57FBB1ABu, 0x535B4E33u, 0x4C39B0FBu, 0x48994F63u,
    0x45784FCBu, 0x41D8B053u, 0xC6C92F6Du, 0xC269D0F5u, 0xCF88D05Du, 0xCB282FC5u,
    0xD44AD10Du, 0xD0EA2E95u, 0xDD0B2E3Du, 0xD9ABD1A5u, 0xE3CED3ADu, 0xE76E2C35u,
    0xEA8F2C9Du, 0xEE2FD305u, 0xF14D2DCDu, 0xF5EDD255u, 0xF80CD2FDu, 0xFCAC2D65u,
    0x8CC6D6EDu, 0x88662975u, 0x858729DDu, 0x8127D645u, 0x9E45288Du, 0x9AE5D715u,
    0x9704D7BDu, 0x93A42825u, 0xA9C12A2Du, 0xAD61D5B5u, 0xA080D51Du, 0xA4202A85u,
    0xBB42D44Du, 0xBFE22BD5u, 0xB2032B7Du, 0xB6A3D4E5u, 0x52D6DC6Du, 0x567623F5u,
    0x5B97235Du, 0x5F37DCC5u, 0x4055220Du, 0x44F5DD95u, 0x4914DD3Du, 0x4DB422A5u,
    0x77D120ADu, 0x7371DF35u, 0x7E90DF9Du, 0x7A302005u, 0x6552DECDu, 0x61F22155u,
    0x6C1321FDu, 0x68B3DE65u, 0x18D925EDu, 0x1C79DA75u, 0x1198DADDu, 0x15382545u,
    0x0A5ADB8Du, 0x0EFA2415u, 0x031B24BDu, 0x07BBDB25u, 0x3DDED92Du, 0x397E26B5u,
    0x349F261Du, 0x303FD985u, 0x2F5D274Du, 0x2BFDD8D5u, 0x261CD87Du, 0x22BC27E5u,
    0x636497B6u, 0x67C4682Eu, 0x6A256886u, 0x6E85971Eu, 0x71E769D6u, 0x7547964Eu,
    0x78A696E6u, 0x7C06697Eu, 0x46636B76u, 0x42C394EEu, 0x4F229446u, 0x4B826BDEu,
    0x54E09516u, 0x50406A8Eu, 0x5DA16A26u, 0x590195BEu, 0x296B6E36u, 0x2DCB91AEu,
    0x202A9106u, 0x248A6E9Eu, 0x3BE89056u, 0x3F486FCEu, 0x32A96F66u, 0x360990FEu,
    0x0C6C92F6u, 0x08CC6D6Eu, 0x052D6DC6u, 0x018D925Eu, 0x1EEF6C96u, 0x1A4F930Eu,
    0x17AE93A6u, 0x130E6C3Eu, 0xF77B64B6u, 0xF3DB9B2Eu, 0xFE3A9B86u, 0xFA9A641Eu,
    0xE5F89AD6u, 0xE158654Eu, 0xECB965E6u, 0xE8199A7Eu, 0xD27C9876u, 0xD6DC67EEu,
    0xDB3D6746u, 0xDF9D98DEu, 0xC0FF6616u, 0xC45F998Eu, 0xC9BE9926u, 0xCD1E66BEu,
    0xBD749D36u, 0xB9D462AEu, 0xB4356206u, 0xB0959D9Eu, 0xAFF76356u, 0xAB579CCEu,
    0xA6B69C66u, 0xA21663FEu, 0x987361F6u, 0x9CD39E6Eu, 0x91329EC6u, 0x9592615Eu,
    0x8AF09F96u, 0x8E50600Eu, 0x83B160A6u, 0x87119F3Eu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeActorPacked: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct NodeActorPacked {
    int32_t stance{};
    int32_t health{};
    uint64_t tick{};
    uint16_t score{};
};
class LayerBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeActorPacked(const NodeActorPacked* base, const NodeActorPacked* cur, size_t count, LayerBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 8);
    }
    w.flush();
    return changed;
}

// ProbeTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ProbeTable {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTableLinear: reflected CRC table for polynomial 0xB8C18C75.
static const uint32_t kEntryTableLinear[256] = {
    0x00000000u, 0xDBDD9196u, 0xC6383BC7u, 0x1DE5AA51u, 0xFDF36F65u, 0x262EFEF3u,
    0x3BCB54A2u, 0xE016C534u, 0x8A65C621u, 0x51B857B7u, 0x4C5DFDE6u, 0x97806C70u,
    0x7796A944u, 0xAC4B38D2u, 0xB1AE9283u, 0x6A730315u, 0x654894A9u, 0xBE95053Fu,
    0xA370AF6Eu, 0x78AD3EF8u, 0x98BBFBCCu, 0x43666A5Au, 0x5E83C00Bu, 0x855E519Du,
    0xEF2D5288u, 0x34F0C31Eu, 0x2915694Fu, 0xF2C8F8D9u, 0x12DE3DEDu, 0xC903AC7Bu,
    0xD4E6062Au, 0x0F3B97BCu, 0xCA912952u, 0x114CB8C4u, 0x0CA91295u, 0xD7748303u,
    0x37624637u, 0xECBFD7A1u, 0xF15A7DF0u, 0x2A87EC66u, 0x40F4EF73u, 0x9B297EE5u,
    0x86CCD4B4u, 0x5D114522u, 0xBD078016u, 0x66DA1180u, 0x7B3FBBD1u, 0xA0E22A47u,
    0xAFD9BDFBu, 0x74042C6Du, 0x69E1863Cu, 0xB23C17AAu, 0x522AD29Eu, 0x89F74308u,
    0x9412E959u, 0x4FCF78CFu, 0x25BC7BDAu, 0xFE61EA4Cu, 0xE384401Du, 0x3859D18Bu,
    0xD84F14BFu, 0x03928529u, 0x1E772F78u, 0xC5AABEEEu, 0xE4A14A4Fu, 0x3F7CDBD9u,
    0x22997188u, 0xF944E01Eu, 0x1952252Au, 0xC28FB4BCu, 0xDF6A1EEDu, 0x04B78F7Bu,
    0x6EC48C6Eu, 0xB5191DF8u, 0xA8FCB7A9u, 0x7321263Fu, 0x9337E30Bu, 0x48EA729Du,
    0x550FD8CCu, 0x8ED2495Au, 0x81E9DEE6u, 0x5A344F70u, 0x47D1E521u, 0x9C0C74B7u,
    0x7C1AB183u, 0xA7C72015u, 0xBA228A44u, 0x61FF1BD2u, 0x0B8C18C7u, 0xD0518951u,
    0xCDB42300u, 0x1669B296u, 0xF67F77A2u, 0x2DA2E634u, 0x30474C65u, 0xEB9ADDF3u,
    0x2E30631Du, 0xF5EDF28Bu, 0xE80858DAu, 0x33D5C94Cu, 0xD3C30C78u, 0x081E9DEEu,
    0x15FB37BFu, 0xCE26A629u, 0xA455A53Cu, 0x7F8834AAu, 0x626D9EFBu, 0xB9B00F6Du,
    0x59A6CA59u, 0x827B5BCFu, 0x9F9EF19Eu, 0x44436008u, 0x4B78F7B4u, 0x90A56622u,
    0x8D40CC73u, 0x569D5DE5u, 0xB68B98D1u, 0x6D560947u, 0x70B3A316u, 0xAB6E3280u,
    0xC11D3195u, 0x1AC0A003u, 0x07250A52u, 0xDCF89BC4u, 0x3CEE5EF0u, 0xE733CF66u,
    0xFAD66537u, 0x210BF4A1u, 0xB8C18C75u, 0x631C1DE3u, 0x7EF9B7B2u, 0xA5242624u,
    0x4532E310u, 0x9EEF7286u, 0x830AD8D7u, 0x58D74941u, 0x32A44A54u, 0xE979DBC2u,
    0xF49C7193u, 0x2F41E005u, 0xCF572531u, 0x148AB4A7u, 0x096F1EF6u, 0xD2B28F60u,
    0xDD8918DCu, 0x0654894Au, 0x1BB1231Bu, 0xC06CB28Du, 0x207A77B9u, 0xFBA7E62Fu,
    0xE6424C7Eu, 0x3D9FDDE8u, 0x57ECDEFDu, 0x8C314F6Bu, 0x91D4E53Au, 0x4A0974ACu,
    0xAA1FB198u, 0x71C2200Eu, 0x6C278A5Fu, 0xB7FA1BC9u, 0x7250A527u, 0xA98D34B1u,
    0xB4689EE0u, 0x6FB50F76u, 0x8FA3CA42u, 0x547E5BD4u, 0x499BF185u, 0x92466013u,
    0xF8356306u, 0x23E8F290u, 0x3E0D58C1u, 0xE5D0C957u, 0x05C60C63u, 0xDE1B9DF5u,
    0xC3FE37A4u, 0x1823A632u, 0x1718318Eu, 0xCCC5A018u, 0xD1200A49u, 0x0AFD9BDFu,
    0xEAEB5EEBu, 0x3136CF7Du, 0x2CD3652Cu, 0xF70EF4BAu, 0x9D7DF7AFu, 0x46A06639u,
    0x5B45CC68u, 0x80985DFEu, 0x608E98CAu, 0xBB53095Cu, 0xA6B6A30Du, 0x7D6B329Bu,
    0x5C60C63Au, 0x87BD57ACu, 0x9A58FDFDu, 0x41856C6Bu, 0xA193A95Fu, 0x7A4E38C9u,
    0x67AB9298u, 0xBC76030Eu, 0xD605001Bu, 0x0DD8918Du, 0x103D3BDCu, 0xCBE0AA4Au,
    0x2BF66F7Eu, 0xF02BFEE8u, 0xEDCE54B9u, 0x3613C52Fu, 0x39285293u, 0xE2F5C305u,
    0xFF106954u, 0x24CDF8C2u, 0xC4DB3DF6u, 0x1F06AC60u, 0x02E30631u, 0xD93E97A7u,
    0xB34D94B2u, 0x68900524u, 0x7575AF75u, 0xAEA83EE3u, 0x4EBEFBD7u, 0x95636A41u,
    0x8886C010u, 0x535B5186u, 0x96F1EF68u, 0x4D2C7EFEu, 0x50C9D4AFu, 0x8B144539u,
    0x6B02800Du, 0xB0DF119Bu, 0xAD3ABBCAu, 0x76E72A5Cu, 0x1C942949u, 0xC749B8DFu,
    0xDAAC128Eu, 0x01718318u, 0xE167462Cu, 0x3ABAD7BAu, 0x275F7DEBu, 0xFC82EC7Du,
    0xF3B97BC1u, 0x2864EA57u, 0x35814006u, 0xEE5CD190u, 0x0E4A14A4u, 0xD5978532u,
    0xC8722F63u, 0x13AFBEF5u, 0x79DCBDE0u, 0xA2012C76u, 0xBFE48627u, 0x643917B1u,
    0x842FD285u, 0x5FF24313u, 0x4217E942u, 0x99CA78D4u,
};
inline uint32_t crcEntryTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchVecEx: 3-component vector helpers.
struct BatchVecEx { float x, y, z; };
inline BatchVecEx operator+(BatchVecEx a, BatchVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecEx operator-(BatchVecEx a, BatchVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecEx operator*(BatchVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecEx a, BatchVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecEx cross(BatchVecEx a, BatchVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecEx a) { return std::sqrt(dot(a, a)); }
inline BatchVecEx normalize(BatchVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecEx{0, 0, 0}; }
inline BatchVecEx lerp(BatchVecEx a, BatchVecEx b, float t) { return a + (b - a) * t; }

// ContactActorOrdered: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ContactActorOrdered {
    uint32_t armor{};
    uint64_t flags{};
    uint32_t team{};
    uint8_t lod{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactActorOrdered(const ContactActorOrdered* base, const ContactActorOrdered* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
    }
    w.flush();
    return changed;
}

// FrameActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct FrameActor {
    uint32_t mask{};
    uint8_t team{};
    uint32_t entityId{};
    uint64_t seq{};
    uint16_t flags{};
    uint16_t ammo{};
};
class PacketBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActor(const FrameActor* base, const FrameActor* cur, size_t count, PacketBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
    }
    w.flush();
    return changed;
}

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// AnchorEntityPacked: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct AnchorEntityPacked {
    int32_t state{};
    uint32_t health{};
    uint32_t ammo{};
    uint8_t seq{};
    uint8_t flags{};
    uint64_t team{};
};
class LayerBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaAnchorEntityPacked(const AnchorEntityPacked* base, const AnchorEntityPacked* cur, size_t count, LayerBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].team != base[i].team) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

// SocketEntityPacked: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SocketEntityPacked {
    uint16_t lod{};
    uint8_t health{};
    uint64_t flags{};
    uint64_t entityId{};
    int32_t weapon{};
};
class RegionBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntityPacked(const SocketEntityPacked* base, const SocketEntityPacked* cur, size_t count, RegionBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
    }
    w.flush();
    return changed;
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// CursorVecSparse: 3-component vector helpers.
struct CursorVecSparse { float x, y, z; };
inline CursorVecSparse operator+(CursorVecSparse a, CursorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecSparse operator-(CursorVecSparse a, CursorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecSparse operator*(CursorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecSparse a, CursorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecSparse cross(CursorVecSparse a, CursorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecSparse a) { return std::sqrt(dot(a, a)); }
inline CursorVecSparse normalize(CursorVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecSparse{0, 0, 0}; }
inline CursorVecSparse lerp(CursorVecSparse a, CursorVecSparse b, float t) { return a + (b - a) * t; }

} // namespace ath::net
