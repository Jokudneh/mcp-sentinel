// src/core/serialize/token_list_00ed.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstdlib>
#include <functional>
#include <cstring>
#include <mutex>
#include <new>
#include <cstddef>
#include <algorithm>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_00ed = "41.30-beta";

class BatchWriterLocal {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct SocketRecordStable {
    uint8_t ping{};
    uint64_t seq{};
    int32_t score{};
    float posX{};
    int32_t flags{};
    uint32_t mask{};
};
inline void write(BatchWriterLocal& w, const SocketRecordStable& s) {
    w.writeVarint(0x49BF);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
}
inline bool read(IslandReader& r, SocketRecordStable& s) {
    if (r.readVarint() != 0x49BFu) return false;
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// SpanTable: reflected CRC table for polynomial 0x2A19993B.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x1DD76616u, 0x3BAECC2Cu, 0x2679AA3Au, 0x236EAA2Fu, 0x3EB9CC39u,
    0x18C06603u, 0x05170015u, 0x12EE6629u, 0x0F39003Fu, 0x2940AA05u, 0x3497CC13u,
    0x3180CC06u, 0x2C57AA10u, 0x0A2E002Au, 0x17F9663Cu, 0x25DCCC52u, 0x380BAA44u,
    0x1E72007Eu, 0x03A56668u, 0x06B2667Du, 0x1B65006Bu, 0x3D1CAA51u, 0x20CBCC47u,
    0x3732AA7Bu, 0x2AE5CC6Du, 0x0C9C6657u, 0x114B0041u, 0x145C0054u, 0x098B6642u,
    0x2FF2CC78u, 0x3225AA6Eu, 0x1F8AAAD3u, 0x025DCCC5u, 0x242466FFu, 0x39F300E9u,
    0x3CE400FCu, 0x213366EAu, 0x074ACCD0u, 0x1A9DAAC6u, 0x0D64CCFAu, 0x10B3AAECu,
    0x36CA00D6u, 0x2B1D66C0u, 0x2E0A66D5u, 0x33DD00C3u, 0x15A4AAF9u, 0x0873CCEFu,
    0x3A566681u, 0x27810097u, 0x01F8AAADu, 0x1C2FCCBBu, 0x1938CCAEu, 0x04EFAAB8u,
    0x22960082u, 0x3F416694u, 0x28B800A8u, 0x356F66BEu, 0x1316CC84u, 0x0EC1AA92u,
    0x0BD6AA87u, 0x1601CC91u, 0x307866ABu, 0x2DAF00BDu, 0x3F1555A6u, 0x22C233B0u,
    0x04BB998Au, 0x196CFF9Cu, 0x1C7BFF89u, 0x01AC999Fu, 0x27D533A5u, 0x3A0255B3u,
    0x2DFB338Fu, 0x302C5599u, 0x1655FFA3u, 0x0B8299B5u, 0x0E9599A0u, 0x1342FFB6u,
    0x353B558Cu, 0x28EC339Au, 0x1AC999F4u, 0x071EFFE2u, 0x216755D8u, 0x3CB033CEu,
    0x39A733DBu, 0x247055CDu, 0x0209FFF7u, 0x1FDE99E1u, 0x0827FFDDu, 0x15F099CBu,
    0x338933F1u, 0x2E5E55E7u, 0x2B4955F2u, 0x369E33E4u, 0x10E799DEu, 0x0D30FFC8u,
    0x209FFF75u, 0x3D489963u, 0x1B313359u, 0x06E6554Fu, 0x03F1555Au, 0x1E26334Cu,
    0x385F9976u, 0x2588FF60u, 0x3271995Cu, 0x2FA6FF4Au, 0x09DF5570u, 0x14083366u,
    0x111F3373u, 0x0CC85565u, 0x2AB1FF5Fu, 0x37669949u, 0x05433327u, 0x18945531u,
    0x3EEDFF0Bu, 0x233A991Du, 0x262D9908u, 0x3BFAFF1Eu, 0x1D835524u, 0x00543332u,
    0x17AD550Eu, 0x0A7A3318u, 0x2C039922u, 0x31D4FF34u, 0x34C3FF21u, 0x29149937u,
    0x0F6D330Du, 0x12BA551Bu, 0x2A19993Bu, 0x37CEFF2Du, 0x11B75517u, 0x0C603301u,
    0x09773314u, 0x14A05502u, 0x32D9FF38u, 0x2F0E992Eu, 0x38F7FF12u, 0x25209904u,
    0x0359333Eu, 0x1E8E5528u, 0x1B99553Du, 0x064E332Bu, 0x20379911u, 0x3DE0FF07u,
    0x0FC55569u, 0x1212337Fu, 0x346B9945u, 0x29BCFF53u, 0x2CABFF46u, 0x317C9950u,
    0x1705336Au, 0x0AD2557Cu, 0x1D2B3340u, 0x00FC5556u, 0x2685FF6Cu, 0x3B52997Au,
    0x3E45996Fu, 0x2392FF79u, 0x05EB5543u, 0x183C3355u, 0x359333E8u, 0x284455FEu,
    0x0E3DFFC4u, 0x13EA99D2u, 0x16FD99C7u, 0x0B2AFFD1u, 0x2D5355EBu, 0x308433FDu,
    0x277D55C1u, 0x3AAA33D7u, 0x1CD399EDu, 0x0104FFFBu, 0x0413FFEEu, 0x19C499F8u,
    0x3FBD33C2u, 0x226A55D4u, 0x104FFFBAu, 0x0D9899ACu, 0x2BE13396u, 0x36365580u,
    0x33215595u, 0x2EF63383u, 0x088F99B9u, 0x1558FFAFu, 0x02A19993u, 0x1F76FF85u,
    0x390F55BFu, 0x24D833A9u, 0x21CF33BCu, 0x3C1855AAu, 0x1A61FF90u, 0x07B69986u,
    0x150CCC9Du, 0x08DBAA8Bu, 0x2EA200B1u, 0x337566A7u, 0x366266B2u, 0x2BB500A4u,
    0x0DCCAA9Eu, 0x101BCC88u, 0x07E2AAB4u, 0x1A35CCA2u, 0x3C4C6698u, 0x219B008Eu,
    0x248C009Bu, 0x395B668Du, 0x1F22CCB7u, 0x02F5AAA1u, 0x30D000CFu, 0x2D0766D9u,
    0x0B7ECCE3u, 0x16A9AAF5u, 0x13BEAAE0u, 0x0E69CCF6u, 0x281066CCu, 0x35C700DAu,
    0x223E66E6u, 0x3FE900F0u, 0x1990AACAu, 0x0447CCDCu, 0x0150CCC9u, 0x1C87AADFu,
    0x3AFE00E5u, 0x272966F3u, 0x0A86664Eu, 0x17510058u, 0x3128AA62u, 0x2CFFCC74u,
    0x29E8CC61u, 0x343FAA77u, 0x1246004Du, 0x0F91665Bu, 0x18680067u, 0x05BF6671u,
    0x23C6CC4Bu, 0x3E11AA5Du, 0x3B06AA48u, 0x26D1CC5Eu, 0x00A86664u, 0x1D7F0072u,
    0x2F5AAA1Cu, 0x328DCC0Au, 0x14F46630u, 0x09230026u, 0x0C340033u, 0x11E36625u,
    0x379ACC1Fu, 0x2A4DAA09u, 0x3DB4CC35u, 0x2063AA23u, 0x061A0019u, 0x1BCD660Fu,
    0x1EDA661Au, 0x030D000Cu, 0x2574AA36u, 0x38A3CC20u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0xB9AE3A2D.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0xBFF6AF60u, 0x0CB12A9Bu, 0xB34785FBu, 0x19625536u, 0xA694FA56u,
    0x15D37FADu, 0xAA25D0CDu, 0x32C4AA6Cu, 0x8D32050Cu, 0x3E7580F7u, 0x81832F97u,
    0x2BA6FF5Au, 0x9450503Au, 0x2717D5C1u, 0x98E17AA1u, 0x658954D8u, 0xDA7FFBB8u,
    0x69387E43u, 0xD6CED123u, 0x7CEB01EEu, 0xC31DAE8Eu, 0x705A2B75u, 0xCFAC8415u,
    0x574DFEB4u, 0xE8BB51D4u, 0x5BFCD42Fu, 0xE40A7B4Fu, 0x4E2FAB82u, 0xF1D904E2u,
    0x429E8119u, 0xFD682E79u, 0xCB12A9B0u, 0x74E406D0u, 0xC7A3832Bu, 0x78552C4Bu,
    0xD270FC86u, 0x6D8653E6u, 0xDEC1D61Du, 0x6137797Du, 0xF9D603DCu, 0x4620ACBCu,
    0xF5672947u, 0x4A918627u, 0xE0B456EAu, 0x5F42F98Au, 0xEC057C71u, 0x53F3D311u,
    0xAE9BFD68u, 0x116D5208u, 0xA22AD7F3u, 0x1DDC7893u, 0xB7F9A85Eu, 0x080F073Eu,
    0xBB4882C5u, 0x04BE2DA5u, 0x9C5F5704u, 0x23A9F864u, 0x90EE7D9Fu, 0x2F18D2FFu,
    0x853D0232u, 0x3ACBAD52u, 0x898C28A9u, 0x367A87C9u, 0xE579273Bu, 0x5A8F885Bu,
    0xE9C80DA0u, 0x563EA2C0u, 0xFC1B720Du, 0x43EDDD6Du, 0xF0AA5896u, 0x4F5CF7F6u,
    0xD7BD8D57u, 0x684B2237u, 0xDB0CA7CCu, 0x64FA08ACu, 0xCEDFD861u, 0x71297701u,
    0xC26EF2FAu, 0x7D985D9Au, 0x80F073E3u, 0x3F06DC83u, 0x8C415978u, 0x33B7F618u,
    0x999226D5u, 0x266489B5u, 0x95230C4Eu, 0x2AD5A32Eu, 0xB234D98Fu, 0x0DC276EFu,
    0xBE85F314u, 0x01735C74u, 0xAB568CB9u, 0x14A023D9u, 0xA7E7A622u, 0x18110942u,
    0x2E6B8E8Bu, 0x919D21EBu, 0x22DAA410u, 0x9D2C0B70u, 0x3709DBBDu, 0x88FF74DDu,
    0x3BB8F126u, 0x844E5E46u, 0x1CAF24E7u, 0xA3598B87u, 0x101E0E7Cu, 0xAFE8A11Cu,
    0x05CD71D1u, 0xBA3BDEB1u, 0x097C5B4Au, 0xB68AF42Au, 0x4BE2DA53u, 0xF4147533u,
    0x4753F0C8u, 0xF8A55FA8u, 0x52808F65u, 0xED762005u, 0x5E31A5FEu, 0xE1C70A9Eu,
    0x7926703Fu, 0xC6D0DF5Fu, 0x75975AA4u, 0xCA61F5C4u, 0x60442509u, 0xDFB28A69u,
    0x6CF50F92u, 0xD303A0F2u, 0xB9AE3A2Du, 0x0658954Du, 0xB51F10B6u, 0x0AE9BFD6u,
    0xA0CC6F1Bu, 0x1F3AC07Bu, 0xAC7D4580u, 0x138BEAE0u, 0x8B6A9041u, 0x349C3F21u,
    0x87DBBADAu, 0x382D15BAu, 0x9208C577u, 0x2DFE6A17u, 0x9EB9EFECu, 0x214F408Cu,
    0xDC276EF5u, 0x63D1C195u, 0xD096446Eu, 0x6F60EB0Eu, 0xC5453BC3u, 0x7AB394A3u,
    0xC9F41158u, 0x7602BE38u, 0xEEE3C499u, 0x51156BF9u, 0xE252EE02u, 0x5DA44162u,
    0xF78191AFu, 0x48773ECFu, 0xFB30BB34u, 0x44C61454u, 0x72BC939Du, 0xCD4A3CFDu,
    0x7E0DB906u, 0xC1FB1666u, 0x6BDEC6ABu, 0xD42869CBu, 0x676FEC30u, 0xD8994350u,
    0x407839F1u, 0xFF8E9691u, 0x4CC9136Au, 0xF33FBC0Au, 0x591A6CC7u, 0xE6ECC3A7u,
    0x55AB465Cu, 0xEA5DE93Cu, 0x1735C745u, 0xA8C36825u, 0x1B84EDDEu, 0xA47242BEu,
    0x0E579273u, 0xB1A13D13u, 0x02E6B8E8u, 0xBD101788u, 0x25F16D29u, 0x9A07C249u,
    0x294047B2u, 0x96B6E8D2u, 0x3C93381Fu, 0x8365977Fu, 0x30221284u, 0x8FD4BDE4u,
    0x5CD71D16u, 0xE321B276u, 0x5066378Du, 0xEF9098EDu, 0x45B54820u, 0xFA43E740u,
    0x490462BBu, 0xF6F2CDDBu, 0x6E13B77Au, 0xD1E5181Au, 0x62A29DE1u, 0xDD543281u,
    0x7771E24Cu, 0xC8874D2Cu, 0x7BC0C8D7u, 0xC43667B7u, 0x395E49CEu, 0x86A8E6AEu,
    0x35EF6355u, 0x8A19CC35u, 0x203C1CF8u, 0x9FCAB398u, 0x2C8D3663u, 0x937B9903u,
    0x0B9AE3A2u, 0xB46C4CC2u, 0x072BC939u, 0xB8DD6659u, 0x12F8B694u, 0xAD0E19F4u,
    0x1E499C0Fu, 0xA1BF336Fu, 0x97C5B4A6u, 0x28331BC6u, 0x9B749E3Du, 0x2482315Du,
    0x8EA7E190u, 0x31514EF0u, 0x8216CB0Bu, 0x3DE0646Bu, 0xA5011ECAu, 0x1AF7B1AAu,
    0xA9B03451u, 0x16469B31u, 0xBC634BFCu, 0x0395E49Cu, 0xB0D26167u, 0x0F24CE07u,
    0xF24CE07Eu, 0x4DBA4F1Eu, 0xFEFDCAE5u, 0x410B6585u, 0xEB2EB548u, 0x54D81A28u,
    0xE79F9FD3u, 0x586930B3u, 0xC0884A12u, 0x7F7EE572u, 0xCC396089u, 0x73CFCFE9u,
    0xD9EA1F24u, 0x661CB044u, 0xD55B35BFu, 0x6AAD9ADFu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenTableLocal: reflected CRC table for polynomial 0x857CD679.
static const uint32_t kTokenTableLocal[256] = {
    0x00000000u, 0xC8A19C64u, 0x9BBA943Bu, 0x531B085Fu, 0x3D8C8485u, 0xF52D18E1u,
    0xA63610BEu, 0x6E978CDAu, 0x7B19090Au, 0xB3B8956Eu, 0xE0A39D31u, 0x28020155u,
    0x46958D8Fu, 0x8E3411EBu, 0xDD2F19B4u, 0x158E85D0u, 0xF6321214u, 0x3E938E70u,
    0x6D88862Fu, 0xA5291A4Bu, 0xCBBE9691u, 0x031F0AF5u, 0x500402AAu, 0x98A59ECEu,
    0x8D2B1B1Eu, 0x458A877Au, 0x16918F25u, 0xDE301341u, 0xB0A79F9Bu, 0x780603FFu,
    0x2B1D0BA0u, 0xE3BC97C4u, 0xE69D88DBu, 0x2E3C14BFu, 0x7D271CE0u, 0xB5868084u,
    0xDB110C5Eu, 0x13B0903Au, 0x40AB9865u, 0x880A0401u, 0x9D8481D1u, 0x55251DB5u,
    0x063E15EAu, 0xCE9F898Eu, 0xA0080554u, 0x68A99930u, 0x3BB2916Fu, 0xF3130D0Bu,
    0x10AF9ACFu, 0xD80E06ABu, 0x8B150EF4u, 0x43B49290u, 0x2D231E4Au, 0xE582822Eu,
    0xB6998A71u, 0x7E381615u, 0x6BB693C5u, 0xA3170FA1u, 0xF00C07FEu, 0x38AD9B9Au,
    0x563A1740u, 0x9E9B8B24u, 0xCD80837Bu, 0x05211F1Fu, 0xC7C2BD45u, 0x0F632121u,
    0x5C78297Eu, 0x94D9B51Au, 0xFA4E39C0u, 0x32EFA5A4u, 0x61F4ADFBu, 0xA955319Fu,
    0xBCDBB44Fu, 0x747A282Bu, 0x27612074u, 0xEFC0BC10u, 0x815730CAu, 0x49F6ACAEu,
    0x1AEDA4F1u, 0xD24C3895u, 0x31F0AF51u, 0xF9513335u, 0xAA4A3B6Au, 0x62EBA70Eu,
    0x0C7C2BD4u, 0xC4DDB7B0u, 0x97C6BFEFu, 0x5F67238Bu, 0x4AE9A65Bu, 0x82483A3Fu,
    0xD1533260u, 0x19F2AE04u, 0x776522DEu, 0xBFC4BEBAu, 0xECDFB6E5u, 0x247E2A81u,
    0x215F359Eu, 0xE9FEA9FAu, 0xBAE5A1A5u, 0x72443DC1u, 0x1CD3B11Bu, 0xD4722D7Fu,
    0x87692520u, 0x4FC8B944u, 0x5A463C94u, 0x92E7A0F0u, 0xC1FCA8AFu, 0x095D34CBu,
    0x67CAB811u, 0xAF6B2475u, 0xFC702C2Au, 0x34D1B04Eu, 0xD76D278Au, 0x1FCCBBEEu,
    0x4CD7B3B1u, 0x84762FD5u, 0xEAE1A30Fu, 0x22403F6Bu, 0x715B3734u, 0xB9FAAB50u,
    0xAC742E80u, 0x64D5B2E4u, 0x37CEBABBu, 0xFF6F26DFu, 0x91F8AA05u, 0x59593661u,
    0x0A423E3Eu, 0xC2E3A25Au, 0x857CD679u, 0x4DDD4A1Du, 0x1EC64242u, 0xD667DE26u,
    0xB8F052FCu, 0x7051CE98u, 0x234AC6C7u, 0xEBEB5AA3u, 0xFE65DF73u, 0x36C44317u,
    0x65DF4B48u, 0xAD7ED72Cu, 0xC3E95BF6u, 0x0B48C792u, 0x5853CFCDu, 0x90F253A9u,
    0x734EC46Du, 0xBBEF5809u, 0xE8F45056u, 0x2055CC32u, 0x4EC240E8u, 0x8663DC8Cu,
    0xD578D4D3u, 0x1DD948B7u, 0x0857CD67u, 0xC0F65103u, 0x93ED595Cu, 0x5B4CC538u,
    0x35DB49E2u, 0xFD7AD586u, 0xAE61DDD9u, 0x66C041BDu, 0x63E15EA2u, 0xAB40C2C6u,
    0xF85BCA99u, 0x30FA56FDu, 0x5E6DDA27u, 0x96CC4643u, 0xC5D74E1Cu, 0x0D76D278u,
    0x18F857A8u, 0xD059CBCCu, 0x8342C393u, 0x4BE35FF7u, 0x2574D32Du, 0xEDD54F49u,
    0xBECE4716u, 0x766FDB72u, 0x95D34CB6u, 0x5D72D0D2u, 0x0E69D88Du, 0xC6C844E9u,
    0xA85FC833u, 0x60FE5457u, 0x33E55C08u, 0xFB44C06Cu, 0xEECA45BCu, 0x266BD9D8u,
    0x7570D187u, 0xBDD14DE3u, 0xD346C139u, 0x1BE75D5Du, 0x48FC5502u, 0x805DC966u,
    0x42BE6B3Cu, 0x8A1FF758u, 0xD904FF07u, 0x11A56363u, 0x7F32EFB9u, 0xB79373DDu,
    0xE4887B82u, 0x2C29E7E6u, 0x39A76236u, 0xF106FE52u, 0xA21DF60Du, 0x6ABC6A69u,
    0x042BE6B3u, 0xCC8A7AD7u, 0x9F917288u, 0x5730EEECu, 0xB48C7928u, 0x7C2DE54Cu,
    0x2F36ED13u, 0xE7977177u, 0x8900FDADu, 0x41A161C9u, 0x12BA6996u, 0xDA1BF5F2u,
    0xCF957022u, 0x0734EC46u, 0x542FE419u, 0x9C8E787Du, 0xF219F4A7u, 0x3AB868C3u,
    0x69A3609Cu, 0xA102FCF8u, 0xA423E3E7u, 0x6C827F83u, 0x3F9977DCu, 0xF738EBB8u,
    0x99AF6762u, 0x510EFB06u, 0x0215F359u, 0xCAB46F3Du, 0xDF3AEAEDu, 0x179B7689u,
    0x44807ED6u, 0x8C21E2B2u, 0xE2B66E68u, 0x2A17F20Cu, 0x790CFA53u, 0xB1AD6637u,
    0x5211F1F3u, 0x9AB06D97u, 0xC9AB65C8u, 0x010AF9ACu, 0x6F9D7576u, 0xA73CE912u,
    0xF427E14Du, 0x3C867D29u, 0x2908F8F9u, 0xE1A9649Du, 0xB2B26CC2u, 0x7A13F0A6u,
    0x14847C7Cu, 0xDC25E018u, 0x8F3EE847u, 0x479F7423u,
};
inline uint32_t crcTokenTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class CellModeLinear : uint16_t {
    Evicted = 0,
    Faded = 1,
    Ordered = 2,
    Visible = 12,
    Draining = 16,
    Retired = 10,
    Reliable = 13,
    Culled = 7,
    Lost = 17,
    Active = 9,
    Shared = 11,
    Looping = 44,
    Stalled = 24,
    Resident = 26,
    Trigger = 14,
    Unreliable = 60,
    Kinematic = 18,
    Queued = 19,
    Resolved = 72,
    Interpolated = 76,
    Streaming = 80,
    Open = 21,
    Late = 88,
    Clean = 46,
    None = 48,
    Locked = 100,
    Authoritative = 27,
    Sleeping = 54,
    Sensor = 28,
    Predicted = 58,
    Awake = 61,
    Sequenced = 62,
    OneShot = 64,
    Idle = 132
};
inline const char* toString(CellModeLinear v) {
    switch (v) {
        case CellModeLinear::Evicted: return "Evicted";
        case CellModeLinear::Faded: return "Faded";
        case CellModeLinear::Ordered: return "Ordered";
        case CellModeLinear::Visible: return "Visible";
        case CellModeLinear::Draining: return "Draining";
        case CellModeLinear::Retired: return "Retired";
        case CellModeLinear::Reliable: return "Reliable";
        case CellModeLinear::Culled: return "Culled";
        case CellModeLinear::Lost: return "Lost";
        case CellModeLinear::Active: return "Active";
        case CellModeLinear::Shared: return "Shared";
        case CellModeLinear::Looping: return "Looping";
        case CellModeLinear::Stalled: return "Stalled";
        case CellModeLinear::Resident: return "Resident";
        case CellModeLinear::Trigger: return "Trigger";
        case CellModeLinear::Unreliable: return "Unreliable";
        case CellModeLinear::Kinematic: return "Kinematic";
        case CellModeLinear::Queued: return "Queued";
        case CellModeLinear::Resolved: return "Resolved";
        case CellModeLinear::Interpolated: return "Interpolated";
        case CellModeLinear::Streaming: return "Streaming";
        case CellModeLinear::Open: return "Open";
        case CellModeLinear::Late: return "Late";
        case CellModeLinear::Clean: return "Clean";
        case CellModeLinear::None: return "None";
        case CellModeLinear::Locked: return "Locked";
        case CellModeLinear::Authoritative: return "Authoritative";
        case CellModeLinear::Sleeping: return "Sleeping";
        case CellModeLinear::Sensor: return "Sensor";
        case CellModeLinear::Predicted: return "Predicted";
        case CellModeLinear::Awake: return "Awake";
        case CellModeLinear::Sequenced: return "Sequenced";
        case CellModeLinear::OneShot: return "OneShot";
        case CellModeLinear::Idle: return "Idle";
    }
    return "?";
}

// ShardTable: reflected CRC table for polynomial 0x483401D3.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x7216796Du, 0x7444F17Du, 0x06528810u, 0x78E1E15Du, 0x0AF79830u,
    0x0CA51020u, 0x7EB3694Du, 0x61ABC11Du, 0x13BDB870u, 0x15EF3060u, 0x67F9490Du,
    0x194A2040u, 0x6B5C592Du, 0x6D0ED13Du, 0x1F18A850u, 0x533F819Du, 0x2129F8F0u,
    0x277B70E0u, 0x556D098Du, 0x2BDE60C0u, 0x59C819ADu, 0x5F9A91BDu, 0x2D8CE8D0u,
    0x32944080u, 0x408239EDu, 0x46D0B1FDu, 0x34C6C890u, 0x4A75A1DDu, 0x3863D8B0u,
    0x3E3150A0u, 0x4C2729CDu, 0x3617009Du, 0x440179F0u, 0x4253F1E0u, 0x3045888Du,
    0x4EF6E1C0u, 0x3CE098ADu, 0x3AB210BDu, 0x48A469D0u, 0x57BCC180u, 0x25AAB8EDu,
    0x23F830FDu, 0x51EE4990u, 0x2F5D20DDu, 0x5D4B59B0u, 0x5B19D1A0u, 0x290FA8CDu,
    0x65288100u, 0x173EF86Du, 0x116C707Du, 0x637A0910u, 0x1DC9605Du, 0x6FDF1930u,
    0x698D9120u, 0x1B9BE84Du, 0x0483401Du, 0x76953970u, 0x70C7B160u, 0x02D1C80Du,
    0x7C62A140u, 0x0E74D82Du, 0x0826503Du, 0x7A302950u, 0x6C2E013Au, 0x1E387857u,
    0x186AF047u, 0x6A7C892Au, 0x14CFE067u, 0x66D9990Au, 0x608B111Au, 0x129D6877u,
    0x0D85C027u, 0x7F93B94Au, 0x79C1315Au, 0x0BD74837u, 0x7564217Au, 0x07725817u,
    0x0120D007u, 0x7336A96Au, 0x3F1180A7u, 0x4D07F9CAu, 0x4B5571DAu, 0x394308B7u,
    0x47F061FAu, 0x35E61897u, 0x33B49087u, 0x41A2E9EAu, 0x5EBA41BAu, 0x2CAC38D7u,
    0x2AFEB0C7u, 0x58E8C9AAu, 0x265BA0E7u, 0x544DD98Au, 0x521F519Au, 0x200928F7u,
    0x5A3901A7u, 0x282F78CAu, 0x2E7DF0DAu, 0x5C6B89B7u, 0x22D8E0FAu, 0x50CE9997u,
    0x569C1187u, 0x248A68EAu, 0x3B92C0BAu, 0x4984B9D7u, 0x4FD631C7u, 0x3DC048AAu,
    0x437321E7u, 0x3165588Au, 0x3737D09Au, 0x4521A9F7u, 0x0906803Au, 0x7B10F957u,
    0x7D427147u, 0x0F54082Au, 0x71E76167u, 0x03F1180Au, 0x05A3901Au, 0x77B5E977u,
    0x68AD4127u, 0x1ABB384Au, 0x1CE9B05Au, 0x6EFFC937u, 0x104CA07Au, 0x625AD917u,
    0x64085107u, 0x161E286Au, 0x483401D3u, 0x3A2278BEu, 0x3C70F0AEu, 0x4E6689C3u,
    0x30D5E08Eu, 0x42C399E3u, 0x449111F3u, 0x3687689Eu, 0x299FC0CEu, 0x5B89B9A3u,
    0x5DDB31B3u, 0x2FCD48DEu, 0x517E2193u, 0x236858FEu, 0x253AD0EEu, 0x572CA983u,
    0x1B0B804Eu, 0x691DF923u, 0x6F4F7133u, 0x1D59085Eu, 0x63EA6113u, 0x11FC187Eu,
    0x17AE906Eu, 0x65B8E903u, 0x7AA04153u, 0x08B6383Eu, 0x0EE4B02Eu, 0x7CF2C943u,
    0x0241A00Eu, 0x7057D963u, 0x76055173u, 0x0413281Eu, 0x7E23014Eu, 0x0C357823u,
    0x0A67F033u, 0x7871895Eu, 0x06C2E013u, 0x74D4997Eu, 0x7286116Eu, 0x00906803u,
    0x1F88C053u, 0x6D9EB93Eu, 0x6BCC312Eu, 0x19DA4843u, 0x6769210Eu, 0x157F5863u,
    0x132DD073u, 0x613BA91Eu, 0x2D1C80D3u, 0x5F0AF9BEu, 0x595871AEu, 0x2B4E08C3u,
    0x55FD618Eu, 0x27EB18E3u, 0x21B990F3u, 0x53AFE99Eu, 0x4CB741CEu, 0x3EA138A3u,
    0x38F3B0B3u, 0x4AE5C9DEu, 0x3456A093u, 0x4640D9FEu, 0x401251EEu, 0x32042883u,
    0x241A00E9u, 0x560C7984u, 0x505EF194u, 0x224888F9u, 0x5CFBE1B4u, 0x2EED98D9u,
    0x28BF10C9u, 0x5AA969A4u, 0x45B1C1F4u, 0x37A7B899u, 0x31F53089u, 0x43E349E4u,
    0x3D5020A9u, 0x4F4659C4u, 0x4914D1D4u, 0x3B02A8B9u, 0x77258174u, 0x0533F819u,
    0x03617009u, 0x71770964u, 0x0FC46029u, 0x7DD21944u, 0x7B809154u, 0x0996E839u,
    0x168E4069u, 0x64983904u, 0x62CAB114u, 0x10DCC879u, 0x6E6FA134u, 0x1C79D859u,
    0x1A2B5049u, 0x683D2924u, 0x120D0074u, 0x601B7919u, 0x6649F109u, 0x145F8864u,
    0x6AECE129u, 0x18FA9844u, 0x1EA81054u, 0x6CBE6939u, 0x73A6C169u, 0x01B0B804u,
    0x07E23014u, 0x75F44979u, 0x0B472034u, 0x79515959u, 0x7F03D149u, 0x0D15A824u,
    0x413281E9u, 0x3324F884u, 0x35767094u, 0x476009F9u, 0x39D360B4u, 0x4BC519D9u,
    0x4D9791C9u, 0x3F81E8A4u, 0x209940F4u, 0x528F3999u, 0x54DDB189u, 0x26CBC8E4u,
    0x5878A1A9u, 0x2A6ED8C4u, 0x2C3C50D4u, 0x5E2A29B9u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorVecOrdered: 3-component vector helpers.
struct AnchorVecOrdered { float x, y, z; };
inline AnchorVecOrdered operator+(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecOrdered operator-(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecOrdered operator*(AnchorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecOrdered a, AnchorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecOrdered cross(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline AnchorVecOrdered normalize(AnchorVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVecOrdered{0, 0, 0}; }
inline AnchorVecOrdered lerp(AnchorVecOrdered a, AnchorVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashEntryMixLinear(const void* data, size_t n, uint32_t seed = 0x6D77499Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x21CAD4EFu; k = (k << 12) | (k >> 20); k *= 0xEAA1792Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7CB07509u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x21CAD4EFu; t = (t << 12) | (t >> 20); t *= 0xEAA1792Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTable: reflected CRC table for polynomial 0x2328C965.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x1422C962u, 0x284592C4u, 0x3C675BA6u, 0x16DAB743u, 0x02F87E21u,
    0x3E9F2587u, 0x2ABDECE5u, 0x2DB56E86u, 0x3997A7E4u, 0x05F0FC42u, 0x11D23520u,
    0x3B6FD9C5u, 0x2F4D10A7u, 0x132A4B01u, 0x07088263u, 0x1D3B4FC7u, 0x091986A5u,
    0x357EDD03u, 0x215C1461u, 0x0BE1F884u, 0x1FC331E6u, 0x23A46A40u, 0x3786A322u,
    0x308E2141u, 0x24ACE823u, 0x18CBB385u, 0x0CE97AE7u, 0x26549602u, 0x32765F60u,
    0x0E1104C6u, 0x1A33CDA4u, 0x3A769F8Eu, 0x2E5456ECu, 0x12330D4Au, 0x0611C428u,
    0x2CAC28CDu, 0x388EE1AFu, 0x04E9BA09u, 0x10CB736Bu, 0x17C3F108u, 0x03E1386Au,
    0x3F8663CCu, 0x2BA4AAAEu, 0x0119464Bu, 0x153B8F29u, 0x295CD48Fu, 0x3D7E1DEDu,
    0x274DD049u, 0x336F192Bu, 0x0F08428Du, 0x1B2A8BEFu, 0x3197670Au, 0x25B5AE68u,
    0x19D2F5CEu, 0x0DF03CACu, 0x0AF8BECFu, 0x1EDA77ADu, 0x22BD2C0Bu, 0x369FE569u,
    0x1C22098Cu, 0x0800C0EEu, 0x34679B48u, 0x2045522Au, 0x32BCADD7u, 0x269E64B5u,
    0x1AF93F13u, 0x0EDBF671u, 0x24661A94u, 0x3044D3F6u, 0x0C238850u, 0x18014132u,
    0x1F09C351u, 0x0B2B0A33u, 0x374C5195u, 0x236E98F7u, 0x09D37412u, 0x1DF1BD70u,
    0x2196E6D6u, 0x35B42FB4u, 0x2F87E210u, 0x3BA52B72u, 0x07C270D4u, 0x13E0B9B6u,
    0x395D5553u, 0x2D7F9C31u, 0x1118C797u, 0x053A0EF5u, 0x02328C96u, 0x161045F4u,
    0x2A771E52u, 0x3E55D730u, 0x14E83BD5u, 0x00CAF2B7u, 0x3CADA911u, 0x288F6073u,
    0x08CA3259u, 0x1CE8FB3Bu, 0x208FA09Du, 0x34AD69FFu, 0x1E10851Au, 0x0A324C78u,
    0x365517DEu, 0x2277DEBCu, 0x257F5CDFu, 0x315D95BDu, 0x0D3ACE1Bu, 0x19180779u,
    0x33A5EB9Cu, 0x278722FEu, 0x1BE07958u, 0x0FC2B03Au, 0x15F17D9Eu, 0x01D3B4FCu,
    0x3DB4EF5Au, 0x29962638u, 0x032BCADDu, 0x170903BFu, 0x2B6E5819u, 0x3F4C917Bu,
    0x38441318u, 0x2C66DA7Au, 0x100181DCu, 0x042348BEu, 0x2E9EA45Bu, 0x3ABC6D39u,
    0x06DB369Fu, 0x12F9FFFDu, 0x2328C965u, 0x370A0007u, 0x0B6D5BA1u, 0x1F4F92C3u,
    0x35F27E26u, 0x21D0B744u, 0x1DB7ECE2u, 0x09952580u, 0x0E9DA7E3u, 0x1ABF6E81u,
    0x26D83527u, 0x32FAFC45u, 0x184710A0u, 0x0C65D9C2u, 0x30028264u, 0x24204B06u,
    0x3E1386A2u, 0x2A314FC0u, 0x16561466u, 0x0274DD04u, 0x28C931E1u, 0x3CEBF883u,
    0x008CA325u, 0x14AE6A47u, 0x13A6E824u, 0x07842146u, 0x3BE37AE0u, 0x2FC1B382u,
    0x057C5F67u, 0x115E9605u, 0x2D39CDA3u, 0x391B04C1u, 0x195E56EBu, 0x0D7C9F89u,
    0x311BC42Fu, 0x25390D4Du, 0x0F84E1A8u, 0x1BA628CAu, 0x27C1736Cu, 0x33E3BA0Eu,
    0x34EB386Du, 0x20C9F10Fu, 0x1CAEAAA9u, 0x088C63CBu, 0x22318F2Eu, 0x3613464Cu,
    0x0A741DEAu, 0x1E56D488u, 0x0465192Cu, 0x1047D04Eu, 0x2C208BE8u, 0x3802428Au,
    0x12BFAE6Fu, 0x069D670Du, 0x3AFA3CABu, 0x2ED8F5C9u, 0x29D077AAu, 0x3DF2BEC8u,
    0x0195E56Eu, 0x15B72C0Cu, 0x3F0AC0E9u, 0x2B28098Bu, 0x174F522Du, 0x036D9B4Fu,
    0x119464B2u, 0x05B6ADD0u, 0x39D1F676u, 0x2DF33F14u, 0x074ED3F1u, 0x136C1A93u,
    0x2F0B4135u, 0x3B298857u, 0x3C210A34u, 0x2803C356u, 0x146498F0u, 0x00465192u,
    0x2AFBBD77u, 0x3ED97415u, 0x02BE2FB3u, 0x169CE6D1u, 0x0CAF2B75u, 0x188DE217u,
    0x24EAB9B1u, 0x30C870D3u, 0x1A759C36u, 0x0E575554u, 0x32300EF2u, 0x2612C790u,
    0x211A45F3u, 0x35388C91u, 0x095FD737u, 0x1D7D1E55u, 0x37C0F2B0u, 0x23E23BD2u,
    0x1F856074u, 0x0BA7A916u, 0x2BE2FB3Cu, 0x3FC0325Eu, 0x03A769F8u, 0x1785A09Au,
    0x3D384C7Fu, 0x291A851Du, 0x157DDEBBu, 0x015F17D9u, 0x065795BAu, 0x12755CD8u,
    0x2E12077Eu, 0x3A30CE1Cu, 0x108D22F9u, 0x04AFEB9Bu, 0x38C8B03Du, 0x2CEA795Fu,
    0x36D9B4FBu, 0x22FB7D99u, 0x1E9C263Fu, 0x0ABEEF5Du, 0x200303B8u, 0x3421CADAu,
    0x0846917Cu, 0x1C64581Eu, 0x1B6CDA7Du, 0x0F4E131Fu, 0x332948B9u, 0x270B81DBu,
    0x0DB66D3Eu, 0x1994A45Cu, 0x25F3FFFAu, 0x31D13698u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class NodeWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class PacketReader {
public:
    PacketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct CursorState {
    float yaw{};
    int32_t armor{};
    uint16_t flags{};
    float velX{};
    uint32_t seq{};
    float pitch{};
    uint8_t score{};
};
inline void write(NodeWriter& w, const CursorState& s) {
    w.writeVarint(0x1798);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
}
inline bool read(PacketReader& r, CursorState& s) {
    if (r.readVarint() != 0x1798u) return false;
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.flags = static_cast<uint16_t>(r.readBits(16));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.score = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// TicketTable: reflected CRC table for polynomial 0x4B6EAFDD.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x7FE2415Au, 0x6919DD0Fu, 0x16FB9C55u, 0x44EEE5A5u, 0x3B0CA4FFu,
    0x2DF738AAu, 0x521579F0u, 0x1F0094F1u, 0x60E2D5ABu, 0x761949FEu, 0x09FB08A4u,
    0x5BEE7154u, 0x240C300Eu, 0x32F7AC5Bu, 0x4D15ED01u, 0x3E0129E2u, 0x41E368B8u,
    0x5718F4EDu, 0x28FAB5B7u, 0x7AEFCC47u, 0x050D8D1Du, 0x13F61148u, 0x6C145012u,
    0x2101BD13u, 0x5EE3FC49u, 0x4818601Cu, 0x37FA2146u, 0x65EF58B6u, 0x1A0D19ECu,
    0x0CF685B9u, 0x7314C4E3u, 0x7C0253C4u, 0x03E0129Eu, 0x151B8ECBu, 0x6AF9CF91u,
    0x38ECB661u, 0x470EF73Bu, 0x51F56B6Eu, 0x2E172A34u, 0x6302C735u, 0x1CE0866Fu,
    0x0A1B1A3Au, 0x75F95B60u, 0x27EC2290u, 0x580E63CAu, 0x4EF5FF9Fu, 0x3117BEC5u,
    0x42037A26u, 0x3DE13B7Cu, 0x2B1AA729u, 0x54F8E673u, 0x06ED9F83u, 0x790FDED9u,
    0x6FF4428Cu, 0x101603D6u, 0x5D03EED7u, 0x22E1AF8Du, 0x341A33D8u, 0x4BF87282u,
    0x19ED0B72u, 0x660F4A28u, 0x70F4D67Du, 0x0F169727u, 0x6ED9F833u, 0x113BB969u,
    0x07C0253Cu, 0x78226466u, 0x2A371D96u, 0x55D55CCCu, 0x432EC099u, 0x3CCC81C3u,
    0x71D96CC2u, 0x0E3B2D98u, 0x18C0B1CDu, 0x6722F097u, 0x35378967u, 0x4AD5C83Du,
    0x5C2E5468u, 0x23CC1532u, 0x50D8D1D1u, 0x2F3A908Bu, 0x39C10CDEu, 0x46234D84u,
    0x14363474u, 0x6BD4752Eu, 0x7D2FE97Bu, 0x02CDA821u, 0x4FD84520u, 0x303A047Au,
    0x26C1982Fu, 0x5923D975u, 0x0B36A085u, 0x74D4E1DFu, 0x622F7D8Au, 0x1DCD3CD0u,
    0x12DBABF7u, 0x6D39EAADu, 0x7BC276F8u, 0x042037A2u, 0x56354E52u, 0x29D70F08u,
    0x3F2C935Du, 0x40CED207u, 0x0DDB3F06u, 0x72397E5Cu, 0x64C2E209u, 0x1B20A353u,
    0x4935DAA3u, 0x36D79BF9u, 0x202C07ACu, 0x5FCE46F6u, 0x2CDA8215u, 0x5338C34Fu,
    0x45C35F1Au, 0x3A211E40u, 0x683467B0u, 0x17D626EAu, 0x012DBABFu, 0x7ECFFBE5u,
    0x33DA16E4u, 0x4C3857BEu, 0x5AC3CBEBu, 0x25218AB1u, 0x7734F341u, 0x08D6B21Bu,
    0x1E2D2E4Eu, 0x61CF6F14u, 0x4B6EAFDDu, 0x348CEE87u, 0x227772D2u, 0x5D953388u,
    0x0F804A78u, 0x70620B22u, 0x66999777u, 0x197BD62Du, 0x546E3B2Cu, 0x2B8C7A76u,
    0x3D77E623u, 0x4295A779u, 0x1080DE89u, 0x6F629FD3u, 0x79990386u, 0x067B42DCu,
    0x756F863Fu, 0x0A8DC765u, 0x1C765B30u, 0x63941A6Au, 0x3181639Au, 0x4E6322C0u,
    0x5898BE95u, 0x277AFFCFu, 0x6A6F12CEu, 0x158D5394u, 0x0376CFC1u, 0x7C948E9Bu,
    0x2E81F76Bu, 0x5163B631u, 0x47982A64u, 0x387A6B3Eu, 0x376CFC19u, 0x488EBD43u,
    0x5E752116u, 0x2197604Cu, 0x738219BCu, 0x0C6058E6u, 0x1A9BC4B3u, 0x657985E9u,
    0x286C68E8u, 0x578E29B2u, 0x4175B5E7u, 0x3E97F4BDu, 0x6C828D4Du, 0x1360CC17u,
    0x059B5042u, 0x7A791118u, 0x096DD5FBu, 0x768F94A1u, 0x607408F4u, 0x1F9649AEu,
    0x4D83305Eu, 0x32617104u, 0x249AED51u, 0x5B78AC0Bu, 0x166D410Au, 0x698F0050u,
    0x7F749C05u, 0x0096DD5Fu, 0x5283A4AFu, 0x2D61E5F5u, 0x3B9A79A0u, 0x447838FAu,
    0x25B757EEu, 0x5A5516B4u, 0x4CAE8AE1u, 0x334CCBBBu, 0x6159B24Bu, 0x1EBBF311u,
    0x08406F44u, 0x77A22E1Eu, 0x3AB7C31Fu, 0x45558245u, 0x53AE1E10u, 0x2C4C5F4Au,
    0x7E5926BAu, 0x01BB67E0u, 0x1740FBB5u, 0x68A2BAEFu, 0x1BB67E0Cu, 0x64543F56u,
    0x72AFA303u, 0x0D4DE259u, 0x5F589BA9u, 0x20BADAF3u, 0x364146A6u, 0x49A307FCu,
    0x04B6EAFDu, 0x7B54ABA7u, 0x6DAF37F2u, 0x124D76A8u, 0x40580F58u, 0x3FBA4E02u,
    0x2941D257u, 0x56A3930Du, 0x59B5042Au, 0x26574570u, 0x30ACD925u, 0x4F4E987Fu,
    0x1D5BE18Fu, 0x62B9A0D5u, 0x74423C80u, 0x0BA07DDAu, 0x46B590DBu, 0x3957D181u,
    0x2FAC4DD4u, 0x504E0C8Eu, 0x025B757Eu, 0x7DB93424u, 0x6B42A871u, 0x14A0E92Bu,
    0x67B42DC8u, 0x18566C92u, 0x0EADF0C7u, 0x714FB19Du, 0x235AC86Du, 0x5CB88937u,
    0x4A431562u, 0x35A15438u, 0x78B4B939u, 0x0756F863u, 0x11AD6436u, 0x6E4F256Cu,
    0x3C5A5C9Cu, 0x43B81DC6u, 0x55438193u, 0x2AA1C0C9u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
