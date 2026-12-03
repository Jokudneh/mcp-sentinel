// src/script/vm/batch_filter_044c.inl
// ath engine 41.30-beta -- script/vm
#include <cmath>
#include <atomic>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <thread>
#include <cstdlib>
#include <memory>
#include <new>
#include "ath/render/cell_planner_0413.h"

namespace ath::script {

static constexpr const char* kBuild_044c = "41.30-beta";

// TicketTableLinear: reflected CRC table for polynomial 0xD3A66455.
static const uint32_t kTicketTableLinear[256] = {
    0x00000000u, 0xF94FD7B1u, 0x55D367C9u, 0xAC9CB078u, 0xABA6CF92u, 0x52E91823u,
    0xFE75A85Bu, 0x073A7FEAu, 0xF001578Fu, 0x094E803Eu, 0xA5D23046u, 0x5C9DE7F7u,
    0x5BA7981Du, 0xA2E84FACu, 0x0E74FFD4u, 0xF73B2865u, 0x474E67B5u, 0xBE01B004u,
    0x129D007Cu, 0xEBD2D7CDu, 0xECE8A827u, 0x15A77F96u, 0xB93BCFEEu, 0x4074185Fu,
    0xB74F303Au, 0x4E00E78Bu, 0xE29C57F3u, 0x1BD38042u, 0x1CE9FFA8u, 0xE5A62819u,
    0x493A9861u, 0xB0754FD0u, 0x8E9CCF6Au, 0x77D318DBu, 0xDB4FA8A3u, 0x22007F12u,
    0x253A00F8u, 0xDC75D749u, 0x70E96731u, 0x89A6B080u, 0x7E9D98E5u, 0x87D24F54u,
    0x2B4EFF2Cu, 0xD201289Du, 0xD53B5777u, 0x2C7480C6u, 0x80E830BEu, 0x79A7E70Fu,
    0xC9D2A8DFu, 0x309D7F6Eu, 0x9C01CF16u, 0x654E18A7u, 0x6274674Du, 0x9B3BB0FCu,
    0x37A70084u, 0xCEE8D735u, 0x39D3FF50u, 0xC09C28E1u, 0x6C009899u, 0x954F4F28u,
    0x927530C2u, 0x6B3AE773u, 0xC7A6570Bu, 0x3EE980BAu, 0xBA75567Fu, 0x433A81CEu,
    0xEFA631B6u, 0x16E9E607u, 0x11D399EDu, 0xE89C4E5Cu, 0x4400FE24u, 0xBD4F2995u,
    0x4A7401F0u, 0xB33BD641u, 0x1FA76639u, 0xE6E8B188u, 0xE1D2CE62u, 0x189D19D3u,
    0xB401A9ABu, 0x4D4E7E1Au, 0xFD3B31CAu, 0x0474E67Bu, 0xA8E85603u, 0x51A781B2u,
    0x569DFE58u, 0xAFD229E9u, 0x034E9991u, 0xFA014E20u, 0x0D3A6645u, 0xF475B1F4u,
    0x58E9018Cu, 0xA1A6D63Du, 0xA69CA9D7u, 0x5FD37E66u, 0xF34FCE1Eu, 0x0A0019AFu,
    0x34E99915u, 0xCDA64EA4u, 0x613AFEDCu, 0x9875296Du, 0x9F4F5687u, 0x66008136u,
    0xCA9C314Eu, 0x33D3E6FFu, 0xC4E8CE9Au, 0x3DA7192Bu, 0x913BA953u, 0x68747EE2u,
    0x6F4E0108u, 0x9601D6B9u, 0x3A9D66C1u, 0xC3D2B170u, 0x73A7FEA0u, 0x8AE82911u,
    0x26749969u, 0xDF3B4ED8u, 0xD8013132u, 0x214EE683u, 0x8DD256FBu, 0x749D814Au,
    0x83A6A92Fu, 0x7AE97E9Eu, 0xD675CEE6u, 0x2F3A1957u, 0x280066BDu, 0xD14FB10Cu,
    0x7DD30174u, 0x849CD6C5u, 0xD3A66455u, 0x2AE9B3E4u, 0x8675039Cu, 0x7F3AD42Du,
    0x7800ABC7u, 0x814F7C76u, 0x2DD3CC0Eu, 0xD49C1BBFu, 0x23A733DAu, 0xDAE8E46Bu,
    0x76745413u, 0x8F3B83A2u, 0x8801FC48u, 0x714E2BF9u, 0xDDD29B81u, 0x249D4C30u,
    0x94E803E0u, 0x6DA7D451u, 0xC13B6429u, 0x3874B398u, 0x3F4ECC72u, 0xC6011BC3u,
    0x6A9DABBBu, 0x93D27C0Au, 0x64E9546Fu, 0x9DA683DEu, 0x313A33A6u, 0xC875E417u,
    0xCF4F9BFDu, 0x36004C4Cu, 0x9A9CFC34u, 0x63D32B85u, 0x5D3AAB3Fu, 0xA4757C8Eu,
    0x08E9CCF6u, 0xF1A61B47u, 0xF69C64ADu, 0x0FD3B31Cu, 0xA34F0364u, 0x5A00D4D5u,
    0xAD3BFCB0u, 0x54742B01u, 0xF8E89B79u, 0x01A74CC8u, 0x069D3322u, 0xFFD2E493u,
    0x534E54EBu, 0xAA01835Au, 0x1A74CC8Au, 0xE33B1B3Bu, 0x4FA7AB43u, 0xB6E87CF2u,
    0xB1D20318u, 0x489DD4A9u, 0xE40164D1u, 0x1D4EB360u, 0xEA759B05u, 0x133A4CB4u,
    0xBFA6FCCCu, 0x46E92B7Du, 0x41D35497u, 0xB89C8326u, 0x1400335Eu, 0xED4FE4EFu,
    0x69D3322Au, 0x909CE59Bu, 0x3C0055E3u, 0xC54F8252u, 0xC275FDB8u, 0x3B3A2A09u,
    0x97A69A71u, 0x6EE94DC0u, 0x99D265A5u, 0x609DB214u, 0xCC01026Cu, 0x354ED5DDu,
    0x3274AA37u, 0xCB3B7D86u, 0x67A7CDFEu, 0x9EE81A4Fu, 0x2E9D559Fu, 0xD7D2822Eu,
    0x7B4E3256u, 0x8201E5E7u, 0x853B9A0Du, 0x7C744DBCu, 0xD0E8FDC4u, 0x29A72A75u,
    0xDE9C0210u, 0x27D3D5A1u, 0x8B4F65D9u, 0x7200B268u, 0x753ACD82u, 0x8C751A33u,
    0x20E9AA4Bu, 0xD9A67DFAu, 0xE74FFD40u, 0x1E002AF1u, 0xB29C9A89u, 0x4BD34D38u,
    0x4CE932D2u, 0xB5A6E563u, 0x193A551Bu, 0xE07582AAu, 0x174EAACFu, 0xEE017D7Eu,
    0x429DCD06u, 0xBBD21AB7u, 0xBCE8655Du, 0x45A7B2ECu, 0xE93B0294u, 0x1074D525u,
    0xA0019AF5u, 0x594E4D44u, 0xF5D2FD3Cu, 0x0C9D2A8Du, 0x0BA75567u, 0xF2E882D6u,
    0x5E7432AEu, 0xA73BE51Fu, 0x5000CD7Au, 0xA94F1ACBu, 0x05D3AAB3u, 0xFC9C7D02u,
    0xFBA602E8u, 0x02E9D559u, 0xAE756521u, 0x573AB290u,
};
inline uint32_t crcTicketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMixerDense: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class TokenMixerDense {
public:
    explicit TokenMixerDense(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5061590520944587855ull) >> 23) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// ShardTableFast: reflected CRC table for polynomial 0x482CDDF1.
static const uint32_t kShardTableFast[256] = {
    0x00000000u, 0x465A07B3u, 0x1CEDB485u, 0x5AB7B336u, 0x39DB690Au, 0x7F816EB9u,
    0x2536DD8Fu, 0x636CDA3Cu, 0x73B6D214u, 0x35ECD5A7u, 0x6F5B6691u, 0x29016122u,
    0x4A6DBB1Eu, 0x0C37BCADu, 0x56800F9Bu, 0x10DA0828u, 0x77341FCBu, 0x316E1878u,
    0x6BD9AB4Eu, 0x2D83ACFDu, 0x4EEF76C1u, 0x08B57172u, 0x5202C244u, 0x1458C5F7u,
    0x0482CDDFu, 0x42D8CA6Cu, 0x186F795Au, 0x5E357EE9u, 0x3D59A4D5u, 0x7B03A366u,
    0x21B41050u, 0x67EE17E3u, 0x7E318475u, 0x386B83C6u, 0x62DC30F0u, 0x24863743u,
    0x47EAED7Fu, 0x01B0EACCu, 0x5B0759FAu, 0x1D5D5E49u, 0x0D875661u, 0x4BDD51D2u,
    0x116AE2E4u, 0x5730E557u, 0x345C3F6Bu, 0x720638D8u, 0x28B18BEEu, 0x6EEB8C5Du,
    0x09059BBEu, 0x4F5F9C0Du, 0x15E82F3Bu, 0x53B22888u, 0x30DEF2B4u, 0x7684F507u,
    0x2C334631u, 0x6A694182u, 0x7AB349AAu, 0x3CE94E19u, 0x665EFD2Fu, 0x2004FA9Cu,
    0x436820A0u, 0x05322713u, 0x5F859425u, 0x19DF9396u, 0x6C3AB309u, 0x2A60B4BAu,
    0x70D7078Cu, 0x368D003Fu, 0x55E1DA03u, 0x13BBDDB0u, 0x490C6E86u, 0x0F566935u,
    0x1F8C611Du, 0x59D666AEu, 0x0361D598u, 0x453BD22Bu, 0x26570817u, 0x600D0FA4u,
    0x3ABABC92u, 0x7CE0BB21u, 0x1B0EACC2u, 0x5D54AB71u, 0x07E31847u, 0x41B91FF4u,
    0x22D5C5C8u, 0x648FC27Bu, 0x3E38714Du, 0x786276FEu, 0x68B87ED6u, 0x2EE27965u,
    0x7455CA53u, 0x320FCDE0u, 0x516317DCu, 0x1739106Fu, 0x4D8EA359u, 0x0BD4A4EAu,
    0x120B377Cu, 0x545130CFu, 0x0EE683F9u, 0x48BC844Au, 0x2BD05E76u, 0x6D8A59C5u,
    0x373DEAF3u, 0x7167ED40u, 0x61BDE568u, 0x27E7E2DBu, 0x7D5051EDu, 0x3B0A565Eu,
    0x58668C62u, 0x1E3C8BD1u, 0x448B38E7u, 0x02D13F54u, 0x653F28B7u, 0x23652F04u,
    0x79D29C32u, 0x3F889B81u, 0x5CE441BDu, 0x1ABE460Eu, 0x4009F538u, 0x0653F28Bu,
    0x1689FAA3u, 0x50D3FD10u, 0x0A644E26u, 0x4C3E4995u, 0x2F5293A9u, 0x6908941Au,
    0x33BF272Cu, 0x75E5209Fu, 0x482CDDF1u, 0x0E76DA42u, 0x54C16974u, 0x129B6EC7u,
    0x71F7B4FBu, 0x37ADB348u, 0x6D1A007Eu, 0x2B4007CDu, 0x3B9A0FE5u, 0x7DC00856u,
    0x2777BB60u, 0x612DBCD3u, 0x024166EFu, 0x441B615Cu, 0x1EACD26Au, 0x58F6D5D9u,
    0x3F18C23Au, 0x7942C589u, 0x23F576BFu, 0x65AF710Cu, 0x06C3AB30u, 0x4099AC83u,
    0x1A2E1FB5u, 0x5C741806u, 0x4CAE102Eu, 0x0AF4179Du, 0x5043A4ABu, 0x1619A318u,
    0x75757924u, 0x332F7E97u, 0x6998CDA1u, 0x2FC2CA12u, 0x361D5984u, 0x70475E37u,
    0x2AF0ED01u, 0x6CAAEAB2u, 0x0FC6308Eu, 0x499C373Du, 0x132B840Bu, 0x557183B8u,
    0x45AB8B90u, 0x03F18C23u, 0x59463F15u, 0x1F1C38A6u, 0x7C70E29Au, 0x3A2AE529u,
    0x609D561Fu, 0x26C751ACu, 0x4129464Fu, 0x077341FCu, 0x5DC4F2CAu, 0x1B9EF579u,
    0x78F22F45u, 0x3EA828F6u, 0x641F9BC0u, 0x22459C73u, 0x329F945Bu, 0x74C593E8u,
    0x2E7220DEu, 0x6828276Du, 0x0B44FD51u, 0x4D1EFAE2u, 0x17A949D4u, 0x51F34E67u,
    0x24166EF8u, 0x624C694Bu, 0x38FBDA7Du, 0x7EA1DDCEu, 0x1DCD07F2u, 0x5B970041u,
    0x0120B377u, 0x477AB4C4u, 0x57A0BCECu, 0x11FABB5Fu, 0x4B4D0869u, 0x0D170FDAu,
    0x6E7BD5E6u, 0x2821D255u, 0x72966163u, 0x34CC66D0u, 0x53227133u, 0x15787680u,
    0x4FCFC5B6u, 0x0995C205u, 0x6AF91839u, 0x2CA31F8Au, 0x7614ACBCu, 0x304EAB0Fu,
    0x2094A327u, 0x66CEA494u, 0x3C7917A2u, 0x7A231011u, 0x194FCA2Du, 0x5F15CD9Eu,
    0x05A27EA8u, 0x43F8791Bu, 0x5A27EA8Du, 0x1C7DED3Eu, 0x46CA5E08u, 0x009059BBu,
    0x63FC8387u, 0x25A68434u, 0x7F113702u, 0x394B30B1u, 0x29913899u, 0x6FCB3F2Au,
    0x357C8C1Cu, 0x73268BAFu, 0x104A5193u, 0x56105620u, 0x0CA7E516u, 0x4AFDE2A5u,
    0x2D13F546u, 0x6B49F2F5u, 0x31FE41C3u, 0x77A44670u, 0x14C89C4Cu, 0x52929BFFu,
    0x082528C9u, 0x4E7F2F7Au, 0x5EA52752u, 0x18FF20E1u, 0x424893D7u, 0x04129464u,
    0x677E4E58u, 0x212449EBu, 0x7B93FADDu, 0x3DC9FD6Eu,
};
inline uint32_t crcShardTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanAllocator: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SpanAllocator {
public:
    explicit SpanAllocator(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3852831403676437033ull) >> 24) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

} // namespace ath::script
