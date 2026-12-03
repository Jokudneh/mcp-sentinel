// src/audio/mixer/packet_arena_024e.cpp
// ath engine 41.30-beta -- audio/mixer
#include <new>
#include <utility>
#include <string>
#include <atomic>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <algorithm>
#include "ath/render/batch_writer_0370.h"
#include "ath/audio/fence_stream_0c05.h"
#include "ath/core/socket_map_09fb.h"

namespace ath::audio {

static constexpr const char* kBuild_024e = "41.30-beta";

// SpanTableStable: reflected CRC table for polynomial 0x0714AA79.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0x04C56B4Cu, 0x07A3826Bu, 0x0366E927u, 0x016E5025u, 0x05AB3B69u,
    0x06CDD24Eu, 0x0208B902u, 0x02DCA04Au, 0x0619CB06u, 0x057F2221u, 0x01BA496Du,
    0x03B2F06Fu, 0x07779B23u, 0x04117204u, 0x00D41948u, 0x05B94094u, 0x017C2BD8u,
    0x021AC2FFu, 0x06DFA9B3u, 0x04D710B1u, 0x00127BFDu, 0x037492DAu, 0x07B1F996u,
    0x0765E0DEu, 0x03A08B92u, 0x00C662B5u, 0x040309F9u, 0x060BB0FBu, 0x02CEDBB7u,
    0x01A83290u, 0x056D59DCu, 0x055BD5DBu, 0x019EBE97u, 0x02F857B0u, 0x063D3CFCu,
    0x043585FEu, 0x00F0EEB2u, 0x03960795u, 0x07536CD9u, 0x07877591u, 0x03421EDDu,
    0x0024F7FAu, 0x04E19CB6u, 0x06E925B4u, 0x022C4EF8u, 0x014AA7DFu, 0x058FCC93u,
    0x00E2954Fu, 0x0427FE03u, 0x07411724u, 0x03847C68u, 0x018CC56Au, 0x0549AE26u,
    0x062F4701u, 0x02EA2C4Du, 0x023E3505u, 0x06FB5E49u, 0x059DB76Eu, 0x0158DC22u,
    0x03506520u, 0x07950E6Cu, 0x04F3E74Bu, 0x00368C07u, 0x049EFF45u, 0x005B9409u,
    0x033D7D2Eu, 0x07F81662u, 0x05F0AF60u, 0x0135C42Cu, 0x02532D0Bu, 0x06964647u,
    0x06425F0Fu, 0x02873443u, 0x01E1DD64u, 0x0524B628u, 0x072C0F2Au, 0x03E96466u,
    0x008F8D41u, 0x044AE60Du, 0x0127BFD1u, 0x05E2D49Du, 0x06843DBAu, 0x024156F6u,
    0x0049EFF4u, 0x048C84B8u, 0x07EA6D9Fu, 0x032F06D3u, 0x03FB1F9Bu, 0x073E74D7u,
    0x04589DF0u, 0x009DF6BCu, 0x02954FBEu, 0x065024F2u, 0x0536CDD5u, 0x01F3A699u,
    0x01C52A9Eu, 0x050041D2u, 0x0666A8F5u, 0x02A3C3B9u, 0x00AB7ABBu, 0x046E11F7u,
    0x0708F8D0u, 0x03CD939Cu, 0x03198AD4u, 0x07DCE198u, 0x04BA08BFu, 0x007F63F3u,
    0x0277DAF1u, 0x06B2B1BDu, 0x05D4589Au, 0x011133D6u, 0x047C6A0Au, 0x00B90146u,
    0x03DFE861u, 0x071A832Du, 0x05123A2Fu, 0x01D75163u, 0x02B1B844u, 0x0674D308u,
    0x06A0CA40u, 0x0265A10Cu, 0x0103482Bu, 0x05C62367u, 0x07CE9A65u, 0x030BF129u,
    0x006D180Eu, 0x04A87342u, 0x0714AA79u, 0x03D1C135u, 0x00B72812u, 0x0472435Eu,
    0x067AFA5Cu, 0x02BF9110u, 0x01D97837u, 0x051C137Bu, 0x05C80A33u, 0x010D617Fu,
    0x026B8858u, 0x06AEE314u, 0x04A65A16u, 0x0063315Au, 0x0305D87Du, 0x07C0B331u,
    0x02ADEAEDu, 0x066881A1u, 0x050E6886u, 0x01CB03CAu, 0x03C3BAC8u, 0x0706D184u,
    0x046038A3u, 0x00A553EFu, 0x00714AA7u, 0x04B421EBu, 0x07D2C8CCu, 0x0317A380u,
    0x011F1A82u, 0x05DA71CEu, 0x06BC98E9u, 0x0279F3A5u, 0x024F7FA2u, 0x068A14EEu,
    0x05ECFDC9u, 0x01299685u, 0x03212F87u, 0x07E444CBu, 0x0482ADECu, 0x0047C6A0u,
    0x0093DFE8u, 0x0456B4A4u, 0x07305D83u, 0x03F536CFu, 0x01FD8FCDu, 0x0538E481u,
    0x065E0DA6u, 0x029B66EAu, 0x07F63F36u, 0x0333547Au, 0x0055BD5Du, 0x0490D611u,
    0x06986F13u, 0x025D045Fu, 0x013BED78u, 0x05FE8634u, 0x052A9F7Cu, 0x01EFF430u,
    0x02891D17u, 0x064C765Bu, 0x0444CF59u, 0x0081A415u, 0x03E74D32u, 0x0722267Eu,
    0x038A553Cu, 0x074F3E70u, 0x0429D757u, 0x00ECBC1Bu, 0x02E40519u, 0x06216E55u,
    0x05478772u, 0x0182EC3Eu, 0x0156F576u, 0x05939E3Au, 0x06F5771Du, 0x02301C51u,
    0x0038A553u, 0x04FDCE1Fu, 0x079B2738u, 0x035E4C74u, 0x063315A8u, 0x02F67EE4u,
    0x019097C3u, 0x0555FC8Fu, 0x075D458Du, 0x03982EC1u, 0x00FEC7E6u, 0x043BACAAu,
    0x04EFB5E2u, 0x002ADEAEu, 0x034C3789u, 0x07895CC5u, 0x0581E5C7u, 0x01448E8Bu,
    0x022267ACu, 0x06E70CE0u, 0x06D180E7u, 0x0214EBABu, 0x0172028Cu, 0x05B769C0u,
    0x07BFD0C2u, 0x037ABB8Eu, 0x001C52A9u, 0x04D939E5u, 0x040D20ADu, 0x00C84BE1u,
    0x03AEA2C6u, 0x076BC98Au, 0x05637088u, 0x01A61BC4u, 0x02C0F2E3u, 0x060599AFu,
    0x0368C073u, 0x07ADAB3Fu, 0x04CB4218u, 0x000E2954u, 0x02069056u, 0x06C3FB1Au,
    0x05A5123Du, 0x01607971u, 0x01B46039u, 0x05710B75u, 0x0617E252u, 0x02D2891Eu,
    0x00DA301Cu, 0x041F5B50u, 0x0779B277u, 0x03BCD93Bu,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class IslandReader {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenArena {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkTableLinear: reflected CRC table for polynomial 0xF232E48B.
static const uint32_t kChunkTableLinear[256] = {
    0x00000000u, 0xFF3D6498u, 0x1A1F0027u, 0xE52264BFu, 0x343E004Eu, 0xCB0364D6u,
    0x2E210069u, 0xD11C64F1u, 0x687C009Cu, 0x97416404u, 0x726300BBu, 0x8D5E6423u,
    0x5C4200D2u, 0xA37F644Au, 0x465D00F5u, 0xB960646Du, 0xD0F80138u, 0x2FC565A0u,
    0xCAE7011Fu, 0x35DA6587u, 0xE4C60176u, 0x1BFB65EEu, 0xFED90151u, 0x01E465C9u,
    0xB88401A4u, 0x47B9653Cu, 0xA29B0183u, 0x5DA6651Bu, 0x8CBA01EAu, 0x73876572u,
    0x96A501CDu, 0x69986555u, 0x4595CB67u, 0xBAA8AFFFu, 0x5F8ACB40u, 0xA0B7AFD8u,
    0x71ABCB29u, 0x8E96AFB1u, 0x6BB4CB0Eu, 0x9489AF96u, 0x2DE9CBFBu, 0xD2D4AF63u,
    0x37F6CBDCu, 0xC8CBAF44u, 0x19D7CBB5u, 0xE6EAAF2Du, 0x03C8CB92u, 0xFCF5AF0Au,
    0x956DCA5Fu, 0x6A50AEC7u, 0x8F72CA78u, 0x704FAEE0u, 0xA153CA11u, 0x5E6EAE89u,
    0xBB4CCA36u, 0x4471AEAEu, 0xFD11CAC3u, 0x022CAE5Bu, 0xE70ECAE4u, 0x1833AE7Cu,
    0xC92FCA8Du, 0x3612AE15u, 0xD330CAAAu, 0x2C0DAE32u, 0x8B2B96CEu, 0x7416F256u,
    0x913496E9u, 0x6E09F271u, 0xBF159680u, 0x4028F218u, 0xA50A96A7u, 0x5A37F23Fu,
    0xE3579652u, 0x1C6AF2CAu, 0xF9489675u, 0x0675F2EDu, 0xD769961Cu, 0x2854F284u,
    0xCD76963Bu, 0x324BF2A3u, 0x5BD397F6u, 0xA4EEF36Eu, 0x41CC97D1u, 0xBEF1F349u,
    0x6FED97B8u, 0x90D0F320u, 0x75F2979Fu, 0x8ACFF307u, 0x33AF976Au, 0xCC92F3F2u,
    0x29B0974Du, 0xD68DF3D5u, 0x07919724u, 0xF8ACF3BCu, 0x1D8E9703u, 0xE2B3F39Bu,
    0xCEBE5DA9u, 0x31833931u, 0xD4A15D8Eu, 0x2B9C3916u, 0xFA805DE7u, 0x05BD397Fu,
    0xE09F5DC0u, 0x1FA23958u, 0xA6C25D35u, 0x59FF39ADu, 0xBCDD5D12u, 0x43E0398Au,
    0x92FC5D7Bu, 0x6DC139E3u, 0x88E35D5Cu, 0x77DE39C4u, 0x1E465C91u, 0xE17B3809u,
    0x04595CB6u, 0xFB64382Eu, 0x2A785CDFu, 0xD5453847u, 0x30675CF8u, 0xCF5A3860u,
    0x763A5C0Du, 0x89073895u, 0x6C255C2Au, 0x931838B2u, 0x42045C43u, 0xBD3938DBu,
    0x581B5C64u, 0xA72638FCu, 0xF232E48Bu, 0x0D0F8013u, 0xE82DE4ACu, 0x17108034u,
    0xC60CE4C5u, 0x3931805Du, 0xDC13E4E2u, 0x232E807Au, 0x9A4EE417u, 0x6573808Fu,
    0x8051E430u, 0x7F6C80A8u, 0xAE70E459u, 0x514D80C1u, 0xB46FE47Eu, 0x4B5280E6u,
    0x22CAE5B3u, 0xDDF7812Bu, 0x38D5E594u, 0xC7E8810Cu, 0x16F4E5FDu, 0xE9C98165u,
    0x0CEBE5DAu, 0xF3D68142u, 0x4AB6E52Fu, 0xB58B81B7u, 0x50A9E508u, 0xAF948190u,
    0x7E88E561u, 0x81B581F9u, 0x6497E546u, 0x9BAA81DEu, 0xB7A72FECu, 0x489A4B74u,
    0xADB82FCBu, 0x52854B53u, 0x83992FA2u, 0x7CA44B3Au, 0x99862F85u, 0x66BB4B1Du,
    0xDFDB2F70u, 0x20E64BE8u, 0xC5C42F57u, 0x3AF94BCFu, 0xEBE52F3Eu, 0x14D84BA6u,
    0xF1FA2F19u, 0x0EC74B81u, 0x675F2ED4u, 0x98624A4Cu, 0x7D402EF3u, 0x827D4A6Bu,
    0x53612E9Au, 0xAC5C4A02u, 0x497E2EBDu, 0xB6434A25u, 0x0F232E48u, 0xF01E4AD0u,
    0x153C2E6Fu, 0xEA014AF7u, 0x3B1D2E06u, 0xC4204A9Eu, 0x21022E21u, 0xDE3F4AB9u,
    0x79197245u, 0x862416DDu, 0x63067262u, 0x9C3B16FAu, 0x4D27720Bu, 0xB21A1693u,
    0x5738722Cu, 0xA80516B4u, 0x116572D9u, 0xEE581641u, 0x0B7A72FEu, 0xF4471666u,
    0x255B7297u, 0xDA66160Fu, 0x3F4472B0u, 0xC0791628u, 0xA9E1737Du, 0x56DC17E5u,
    0xB3FE735Au, 0x4CC317C2u, 0x9DDF7333u, 0x62E217ABu, 0x87C07314u, 0x78FD178Cu,
    0xC19D73E1u, 0x3EA01779u, 0xDB8273C6u, 0x24BF175Eu, 0xF5A373AFu, 0x0A9E1737u,
    0xEFBC7388u, 0x10811710u, 0x3C8CB922u, 0xC3B1DDBAu, 0x2693B905u, 0xD9AEDD9Du,
    0x08B2B96Cu, 0xF78FDDF4u, 0x12ADB94Bu, 0xED90DDD3u, 0x54F0B9BEu, 0xABCDDD26u,
    0x4EEFB999u, 0xB1D2DD01u, 0x60CEB9F0u, 0x9FF3DD68u, 0x7AD1B9D7u, 0x85ECDD4Fu,
    0xEC74B81Au, 0x1349DC82u, 0xF66BB83Du, 0x0956DCA5u, 0xD84AB854u, 0x2777DCCCu,
    0xC255B873u, 0x3D68DCEBu, 0x8408B886u, 0x7B35DC1Eu, 0x9E17B8A1u, 0x612ADC39u,
    0xB036B8C8u, 0x4F0BDC50u, 0xAA29B8EFu, 0x5514DC77u,
};
inline uint32_t crcChunkTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
