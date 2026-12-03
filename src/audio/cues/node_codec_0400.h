// src/audio/cues/node_codec_0400.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <cstddef>
#include <condition_variable>
#include <vector>
#include <array>
#include <algorithm>
#include <cstring>
#include "ath/ui/replica_filter_05e5.h"

namespace ath::audio {

static constexpr const char* kBuild_0400 = "41.30-beta";

// PacketPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class PacketPlanner {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileTableDense: reflected CRC table for polynomial 0x3F8292D1.
static const uint32_t kTileTableDense[256] = {
    0x00000000u, 0x2536BB36u, 0x356853CFu, 0x105EE8F9u, 0x15D5823Du, 0x30E3390Bu,
    0x20BDD1F2u, 0x058B6AC4u, 0x2BAB047Au, 0x0E9DBF4Cu, 0x1EC357B5u, 0x3BF5EC83u,
    0x3E7E8647u, 0x1B483D71u, 0x0B16D588u, 0x2E206EBEu, 0x28532D57u, 0x0D659661u,
    0x1D3B7E98u, 0x380DC5AEu, 0x3D86AF6Au, 0x18B0145Cu, 0x08EEFCA5u, 0x2DD84793u,
    0x03F8292Du, 0x26CE921Bu, 0x36907AE2u, 0x13A6C1D4u, 0x162DAB10u, 0x331B1026u,
    0x2345F8DFu, 0x067343E9u, 0x2FA37F0Du, 0x0A95C43Bu, 0x1ACB2CC2u, 0x3FFD97F4u,
    0x3A76FD30u, 0x1F404606u, 0x0F1EAEFFu, 0x2A2815C9u, 0x04087B77u, 0x213EC041u,
    0x316028B8u, 0x1456938Eu, 0x11DDF94Au, 0x34EB427Cu, 0x24B5AA85u, 0x018311B3u,
    0x07F0525Au, 0x22C6E96Cu, 0x32980195u, 0x17AEBAA3u, 0x1225D067u, 0x37136B51u,
    0x274D83A8u, 0x027B389Eu, 0x2C5B5620u, 0x096DED16u, 0x193305EFu, 0x3C05BED9u,
    0x398ED41Du, 0x1CB86F2Bu, 0x0CE687D2u, 0x29D03CE4u, 0x2043DBB9u, 0x0575608Fu,
    0x152B8876u, 0x301D3340u, 0x35965984u, 0x10A0E2B2u, 0x00FE0A4Bu, 0x25C8B17Du,
    0x0BE8DFC3u, 0x2EDE64F5u, 0x3E808C0Cu, 0x1BB6373Au, 0x1E3D5DFEu, 0x3B0BE6C8u,
    0x2B550E31u, 0x0E63B507u, 0x0810F6EEu, 0x2D264DD8u, 0x3D78A521u, 0x184E1E17u,
    0x1DC574D3u, 0x38F3CFE5u, 0x28AD271Cu, 0x0D9B9C2Au, 0x23BBF294u, 0x068D49A2u,
    0x16D3A15Bu, 0x33E51A6Du, 0x366E70A9u, 0x1358CB9Fu, 0x03062366u, 0x26309850u,
    0x0FE0A4B4u, 0x2AD61F82u, 0x3A88F77Bu, 0x1FBE4C4Du, 0x1A352689u, 0x3F039DBFu,
    0x2F5D7546u, 0x0A6BCE70u, 0x244BA0CEu, 0x017D1BF8u, 0x1123F301u, 0x34154837u,
    0x319E22F3u, 0x14A899C5u, 0x04F6713Cu, 0x21C0CA0Au, 0x27B389E3u, 0x028532D5u,
    0x12DBDA2Cu, 0x37ED611Au, 0x32660BDEu, 0x1750B0E8u, 0x070E5811u, 0x2238E327u,
    0x0C188D99u, 0x292E36AFu, 0x3970DE56u, 0x1C466560u, 0x19CD0FA4u, 0x3CFBB492u,
    0x2CA55C6Bu, 0x0993E75Du, 0x3F8292D1u, 0x1AB429E7u, 0x0AEAC11Eu, 0x2FDC7A28u,
    0x2A5710ECu, 0x0F61ABDAu, 0x1F3F4323u, 0x3A09F815u, 0x142996ABu, 0x311F2D9Du,
    0x2141C564u, 0x04777E52u, 0x01FC1496u, 0x24CAAFA0u, 0x34944759u, 0x11A2FC6Fu,
    0x17D1BF86u, 0x32E704B0u, 0x22B9EC49u, 0x078F577Fu, 0x02043DBBu, 0x2732868Du,
    0x376C6E74u, 0x125AD542u, 0x3C7ABBFCu, 0x194C00CAu, 0x0912E833u, 0x2C245305u,
    0x29AF39C1u, 0x0C9982F7u, 0x1CC76A0Eu, 0x39F1D138u, 0x1021EDDCu, 0x351756EAu,
    0x2549BE13u, 0x007F0525u, 0x05F46FE1u, 0x20C2D4D7u, 0x309C3C2Eu, 0x15AA8718u,
    0x3B8AE9A6u, 0x1EBC5290u, 0x0EE2BA69u, 0x2BD4015Fu, 0x2E5F6B9Bu, 0x0B69D0ADu,
    0x1B373854u, 0x3E018362u, 0x3872C08Bu, 0x1D447BBDu, 0x0D1A9344u, 0x282C2872u,
    0x2DA742B6u, 0x0891F980u, 0x18CF1179u, 0x3DF9AA4Fu, 0x13D9C4F1u, 0x36EF7FC7u,
    0x26B1973Eu, 0x03872C08u, 0x060C46CCu, 0x233AFDFAu, 0x33641503u, 0x1652AE35u,
    0x1FC14968u, 0x3AF7F25Eu, 0x2AA91AA7u, 0x0F9FA191u, 0x0A14CB55u, 0x2F227063u,
    0x3F7C989Au, 0x1A4A23ACu, 0x346A4D12u, 0x115CF624u, 0x01021EDDu, 0x2434A5EBu,
    0x21BFCF2Fu, 0x04897419u, 0x14D79CE0u, 0x31E127D6u, 0x3792643Fu, 0x12A4DF09u,
    0x02FA37F0u, 0x27CC8CC6u, 0x2247E602u, 0x07715D34u, 0x172FB5CDu, 0x32190EFBu,
    0x1C396045u, 0x390FDB73u, 0x2951338Au, 0x0C6788BCu, 0x09ECE278u, 0x2CDA594Eu,
    0x3C84B1B7u, 0x19B20A81u, 0x30623665u, 0x15548D53u, 0x050A65AAu, 0x203CDE9Cu,
    0x25B7B458u, 0x00810F6Eu, 0x10DFE797u, 0x35E95CA1u, 0x1BC9321Fu, 0x3EFF8929u,
    0x2EA161D0u, 0x0B97DAE6u, 0x0E1CB022u, 0x2B2A0B14u, 0x3B74E3EDu, 0x1E4258DBu,
    0x18311B32u, 0x3D07A004u, 0x2D5948FDu, 0x086FF3CBu, 0x0DE4990Fu, 0x28D22239u,
    0x388CCAC0u, 0x1DBA71F6u, 0x339A1F48u, 0x16ACA47Eu, 0x06F24C87u, 0x23C4F7B1u,
    0x264F9D75u, 0x03792643u, 0x1327CEBAu, 0x3611758Cu,
};
inline uint32_t crcTileTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BoneWriter {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphSinkLinear: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellTableOrdered: reflected CRC table for polynomial 0xAC91D50F.
static const uint32_t kCellTableOrdered[256] = {
    0x00000000u, 0x7E87FB3Au, 0xFD0FF674u, 0x83880D4Eu, 0xA33C46F7u, 0xDDBBBDCDu,
    0x5E33B083u, 0x20B44BB9u, 0x1F5B27F1u, 0x61DCDCCBu, 0xE254D185u, 0x9CD32ABFu,
    0xBC676106u, 0xC2E09A3Cu, 0x41689772u, 0x3FEF6C48u, 0x3EB64FE2u, 0x4031B4D8u,
    0xC3B9B996u, 0xBD3E42ACu, 0x9D8A0915u, 0xE30DF22Fu, 0x6085FF61u, 0x1E02045Bu,
    0x21ED6813u, 0x5F6A9329u, 0xDCE29E67u, 0xA265655Du, 0x82D12EE4u, 0xFC56D5DEu,
    0x7FDED890u, 0x015923AAu, 0x7D6C9FC4u, 0x03EB64FEu, 0x806369B0u, 0xFEE4928Au,
    0xDE50D933u, 0xA0D72209u, 0x235F2F47u, 0x5DD8D47Du, 0x6237B835u, 0x1CB0430Fu,
    0x9F384E41u, 0xE1BFB57Bu, 0xC10BFEC2u, 0xBF8C05F8u, 0x3C0408B6u, 0x4283F38Cu,
    0x43DAD026u, 0x3D5D2B1Cu, 0xBED52652u, 0xC052DD68u, 0xE0E696D1u, 0x9E616DEBu,
    0x1DE960A5u, 0x636E9B9Fu, 0x5C81F7D7u, 0x22060CEDu, 0xA18E01A3u, 0xDF09FA99u,
    0xFFBDB120u, 0x813A4A1Au, 0x02B24754u, 0x7C35BC6Eu, 0xFAD93F88u, 0x845EC4B2u,
    0x07D6C9FCu, 0x795132C6u, 0x59E5797Fu, 0x27628245u, 0xA4EA8F0Bu, 0xDA6D7431u,
    0xE5821879u, 0x9B05E343u, 0x188DEE0Du, 0x660A1537u, 0x46BE5E8Eu, 0x3839A5B4u,
    0xBBB1A8FAu, 0xC53653C0u, 0xC46F706Au, 0xBAE88B50u, 0x3960861Eu, 0x47E77D24u,
    0x6753369Du, 0x19D4CDA7u, 0x9A5CC0E9u, 0xE4DB3BD3u, 0xDB34579Bu, 0xA5B3ACA1u,
    0x263BA1EFu, 0x58BC5AD5u, 0x7808116Cu, 0x068FEA56u, 0x8507E718u, 0xFB801C22u,
    0x87B5A04Cu, 0xF9325B76u, 0x7ABA5638u, 0x043DAD02u, 0x2489E6BBu, 0x5A0E1D81u,
    0xD98610CFu, 0xA701EBF5u, 0x98EE87BDu, 0xE6697C87u, 0x65E171C9u, 0x1B668AF3u,
    0x3BD2C14Au, 0x45553A70u, 0xC6DD373Eu, 0xB85ACC04u, 0xB903EFAEu, 0xC7841494u,
    0x440C19DAu, 0x3A8BE2E0u, 0x1A3FA959u, 0x64B85263u, 0xE7305F2Du, 0x99B7A417u,
    0xA658C85Fu, 0xD8DF3365u, 0x5B573E2Bu, 0x25D0C511u, 0x05648EA8u, 0x7BE37592u,
    0xF86B78DCu, 0x86EC83E6u, 0xAC91D50Fu, 0xD2162E35u, 0x519E237Bu, 0x2F19D841u,
    0x0FAD93F8u, 0x712A68C2u, 0xF2A2658Cu, 0x8C259EB6u, 0xB3CAF2FEu, 0xCD4D09C4u,
    0x4EC5048Au, 0x3042FFB0u, 0x10F6B409u, 0x6E714F33u, 0xEDF9427Du, 0x937EB947u,
    0x92279AEDu, 0xECA061D7u, 0x6F286C99u, 0x11AF97A3u, 0x311BDC1Au, 0x4F9C2720u,
    0xCC142A6Eu, 0xB293D154u, 0x8D7CBD1Cu, 0xF3FB4626u, 0x70734B68u, 0x0EF4B052u,
    0x2E40FBEBu, 0x50C700D1u, 0xD34F0D9Fu, 0xADC8F6A5u, 0xD1FD4ACBu, 0xAF7AB1F1u,
    0x2CF2BCBFu, 0x52754785u, 0x72C10C3Cu, 0x0C46F706u, 0x8FCEFA48u, 0xF1490172u,
    0xCEA66D3Au, 0xB0219600u, 0x33A99B4Eu, 0x4D2E6074u, 0x6D9A2BCDu, 0x131DD0F7u,
    0x9095DDB9u, 0xEE122683u, 0xEF4B0529u, 0x91CCFE13u, 0x1244F35Du, 0x6CC30867u,
    0x4C7743DEu, 0x32F0B8E4u, 0xB178B5AAu, 0xCFFF4E90u, 0xF01022D8u, 0x8E97D9E2u,
    0x0D1FD4ACu, 0x73982F96u, 0x532C642Fu, 0x2DAB9F15u, 0xAE23925Bu, 0xD0A46961u,
    0x5648EA87u, 0x28CF11BDu, 0xAB471CF3u, 0xD5C0E7C9u, 0xF574AC70u, 0x8BF3574Au,
    0x087B5A04u, 0x76FCA13Eu, 0x4913CD76u, 0x3794364Cu, 0xB41C3B02u, 0xCA9BC038u,
    0xEA2F8B81u, 0x94A870BBu, 0x17207DF5u, 0x69A786CFu, 0x68FEA565u, 0x16795E5Fu,
    0x95F15311u, 0xEB76A82Bu, 0xCBC2E392u, 0xB54518A8u, 0x36CD15E6u, 0x484AEEDCu,
    0x77A58294u, 0x092279AEu, 0x8AAA74E0u, 0xF42D8FDAu, 0xD499C463u, 0xAA1E3F59u,
    0x29963217u, 0x5711C92Du, 0x2B247543u, 0x55A38E79u, 0xD62B8337u, 0xA8AC780Du,
    0x881833B4u, 0xF69FC88Eu, 0x7517C5C0u, 0x0B903EFAu, 0x347F52B2u, 0x4AF8A988u,
    0xC970A4C6u, 0xB7F75FFCu, 0x97431445u, 0xE9C4EF7Fu, 0x6A4CE231u, 0x14CB190Bu,
    0x15923AA1u, 0x6B15C19Bu, 0xE89DCCD5u, 0x961A37EFu, 0xB6AE7C56u, 0xC829876Cu,
    0x4BA18A22u, 0x35267118u, 0x0AC91D50u, 0x744EE66Au, 0xF7C6EB24u, 0x8941101Eu,
    0xA9F55BA7u, 0xD772A09Du, 0x54FAADD3u, 0x2A7D56E9u,
};
inline uint32_t crcCellTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
