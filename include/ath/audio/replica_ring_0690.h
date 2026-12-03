// include/ath/audio/replica_ring_0690.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstddef>
#include <atomic>
#include <cstdlib>
#include <thread>
#include <string>
#include <functional>
#include <new>
#include "ath/audio/channel_registry_0326.h"
#include "ath/render/span_registry_022c.h"

namespace ath::audio {

static constexpr const char* kBuild_0690 = "41.30-beta";

// InputMixerLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class InputMixerLite {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceTable: reflected CRC table for polynomial 0xFD39DD29.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0xB6DF8302u, 0x97CCBC57u, 0x21133F55u, 0xD5EAC2FDu, 0x633541FFu,
    0x42267EAAu, 0xF4F9FDA8u, 0x51A63FA9u, 0xE779BCABu, 0xC66A83FEu, 0x70B500FCu,
    0x844CFD54u, 0x32937E56u, 0x13804103u, 0xA55FC201u, 0xA34C7F52u, 0x1593FC50u,
    0x3480C305u, 0x825F4007u, 0x76A6BDAFu, 0xC0793EADu, 0xE16A01F8u, 0x57B582FAu,
    0xF2EA40FBu, 0x4435C3F9u, 0x6526FCACu, 0xD3F97FAEu, 0x27008206u, 0x91DF0104u,
    0xB0CC3E51u, 0x0613BD53u, 0xBCEB44F7u, 0x0A34C7F5u, 0x2B27F8A0u, 0x9DF87BA2u,
    0x6901860Au, 0xDFDE0508u, 0xFECD3A5Du, 0x4812B95Fu, 0xED4D7B5Eu, 0x5B92F85Cu,
    0x7A81C709u, 0xCC5E440Bu, 0x38A7B9A3u, 0x8E783AA1u, 0xAF6B05F4u, 0x19B486F6u,
    0x1FA73BA5u, 0xA978B8A7u, 0x886B87F2u, 0x3EB404F0u, 0xCA4DF958u, 0x7C927A5Au,
    0x5D81450Fu, 0xEB5EC60Du, 0x4E01040Cu, 0xF8DE870Eu, 0xD9CDB85Bu, 0x6F123B59u,
    0x9BEBC6F1u, 0x2D3445F3u, 0x0C277AA6u, 0xBAF8F9A4u, 0x83A533BDu, 0x357AB0BFu,
    0x14698FEAu, 0xA2B60CE8u, 0x564FF140u, 0xE0907242u, 0xC1834D17u, 0x775CCE15u,
    0xD2030C14u, 0x64DC8F16u, 0x45CFB043u, 0xF3103341u, 0x07E9CEE9u, 0xB1364DEBu,
    0x902572BEu, 0x26FAF1BCu, 0x20E94CEFu, 0x9636CFEDu, 0xB725F0B8u, 0x01FA73BAu,
    0xF5038E12u, 0x43DC0D10u, 0x62CF3245u, 0xD410B147u, 0x714F7346u, 0xC790F044u,
    0xE683CF11u, 0x505C4C13u, 0xA4A5B1BBu, 0x127A32B9u, 0x33690DECu, 0x85B68EEEu,
    0x3F4E774Au, 0x8991F448u, 0xA882CB1Du, 0x1E5D481Fu, 0xEAA4B5B7u, 0x5C7B36B5u,
    0x7D6809E0u, 0xCBB78AE2u, 0x6EE848E3u, 0xD837CBE1u, 0xF924F4B4u, 0x4FFB77B6u,
    0xBB028A1Eu, 0x0DDD091Cu, 0x2CCE3649u, 0x9A11B54Bu, 0x9C020818u, 0x2ADD8B1Au,
    0x0BCEB44Fu, 0xBD11374Du, 0x49E8CAE5u, 0xFF3749E7u, 0xDE2476B2u, 0x68FBF5B0u,
    0xCDA437B1u, 0x7B7BB4B3u, 0x5A688BE6u, 0xECB708E4u, 0x184EF54Cu, 0xAE91764Eu,
    0x8F82491Bu, 0x395DCA19u, 0xFD39DD29u, 0x4BE65E2Bu, 0x6AF5617Eu, 0xDC2AE27Cu,
    0x28D31FD4u, 0x9E0C9CD6u, 0xBF1FA383u, 0x09C02081u, 0xAC9FE280u, 0x1A406182u,
    0x3B535ED7u, 0x8D8CDDD5u, 0x7975207Du, 0xCFAAA37Fu, 0xEEB99C2Au, 0x58661F28u,
    0x5E75A27Bu, 0xE8AA2179u, 0xC9B91E2Cu, 0x7F669D2Eu, 0x8B9F6086u, 0x3D40E384u,
    0x1C53DCD1u, 0xAA8C5FD3u, 0x0FD39DD2u, 0xB90C1ED0u, 0x981F2185u, 0x2EC0A287u,
    0xDA395F2Fu, 0x6CE6DC2Du, 0x4DF5E378u, 0xFB2A607Au, 0x41D299DEu, 0xF70D1ADCu,
    0xD61E2589u, 0x60C1A68Bu, 0x94385B23u, 0x22E7D821u, 0x03F4E774u, 0xB52B6476u,
    0x1074A677u, 0xA6AB2575u, 0x87B81A20u, 0x31679922u, 0xC59E648Au, 0x7341E788u,
    0x5252D8DDu, 0xE48D5BDFu, 0xE29EE68Cu, 0x5441658Eu, 0x75525ADBu, 0xC38DD9D9u,
    0x37742471u, 0x81ABA773u, 0xA0B89826u, 0x16671B24u, 0xB338D925u, 0x05E75A27u,
    0x24F46572u, 0x922BE670u, 0x66D21BD8u, 0xD00D98DAu, 0xF11EA78Fu, 0x47C1248Du,
    0x7E9CEE94u, 0xC8436D96u, 0xE95052C3u, 0x5F8FD1C1u, 0xAB762C69u, 0x1DA9AF6Bu,
    0x3CBA903Eu, 0x8A65133Cu, 0x2F3AD13Du, 0x99E5523Fu, 0xB8F66D6Au, 0x0E29EE68u,
    0xFAD013C0u, 0x4C0F90C2u, 0x6D1CAF97u, 0xDBC32C95u, 0xDDD091C6u, 0x6B0F12C4u,
    0x4A1C2D91u, 0xFCC3AE93u, 0x083A533Bu, 0xBEE5D039u, 0x9FF6EF6Cu, 0x29296C6Eu,
    0x8C76AE6Fu, 0x3AA92D6Du, 0x1BBA1238u, 0xAD65913Au, 0x599C6C92u, 0xEF43EF90u,
    0xCE50D0C5u, 0x788F53C7u, 0xC277AA63u, 0x74A82961u, 0x55BB1634u, 0xE3649536u,
    0x179D689Eu, 0xA142EB9Cu, 0x8051D4C9u, 0x368E57CBu, 0x93D195CAu, 0x250E16C8u,
    0x041D299Du, 0xB2C2AA9Fu, 0x463B5737u, 0xF0E4D435u, 0xD1F7EB60u, 0x67286862u,
    0x613BD531u, 0xD7E45633u, 0xF6F76966u, 0x4028EA64u, 0xB4D117CCu, 0x020E94CEu,
    0x231DAB9Bu, 0x95C22899u, 0x309DEA98u, 0x8642699Au, 0xA75156CFu, 0x118ED5CDu,
    0xE5772865u, 0x53A8AB67u, 0x72BB9432u, 0xC4641730u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameVecMt: 3-component vector helpers.
struct FrameVecMt { float x, y, z; };
inline FrameVecMt operator+(FrameVecMt a, FrameVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecMt operator-(FrameVecMt a, FrameVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecMt operator*(FrameVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecMt a, FrameVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecMt cross(FrameVecMt a, FrameVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecMt a) { return std::sqrt(dot(a, a)); }
inline FrameVecMt normalize(FrameVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecMt{0, 0, 0}; }
inline FrameVecMt lerp(FrameVecMt a, FrameVecMt b, float t) { return a + (b - a) * t; }

// ChunkTable: reflected CRC table for polynomial 0xE4312C87.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x27D2C85Au, 0x4FA590B4u, 0x687758EEu, 0x9F4B2168u, 0xB899E932u,
    0xD0EEB1DCu, 0xF73C7986u, 0xF6F41BDFu, 0xD126D385u, 0xB9518B6Bu, 0x9E834331u,
    0x69BF3AB7u, 0x4E6DF2EDu, 0x261AAA03u, 0x01C86259u, 0x258A6EB1u, 0x0258A6EBu,
    0x6A2FFE05u, 0x4DFD365Fu, 0xBAC14FD9u, 0x9D138783u, 0xF564DF6Du, 0xD2B61737u,
    0xD37E756Eu, 0xF4ACBD34u, 0x9CDBE5DAu, 0xBB092D80u, 0x4C355406u, 0x6BE79C5Cu,
    0x0390C4B2u, 0x24420CE8u, 0x4B14DD62u, 0x6CC61538u, 0x04B14DD6u, 0x2363858Cu,
    0xD45FFC0Au, 0xF38D3450u, 0x9BFA6CBEu, 0xBC28A4E4u, 0xBDE0C6BDu, 0x9A320EE7u,
    0xF2455609u, 0xD5979E53u, 0x22ABE7D5u, 0x05792F8Fu, 0x6D0E7761u, 0x4ADCBF3Bu,
    0x6E9EB3D3u, 0x494C7B89u, 0x213B2367u, 0x06E9EB3Du, 0xF1D592BBu, 0xD6075AE1u,
    0xBE70020Fu, 0x99A2CA55u, 0x986AA80Cu, 0xBFB86056u, 0xD7CF38B8u, 0xF01DF0E2u,
    0x07218964u, 0x20F3413Eu, 0x488419D0u, 0x6F56D18Au, 0x9629BAC4u, 0xB1FB729Eu,
    0xD98C2A70u, 0xFE5EE22Au, 0x09629BACu, 0x2EB053F6u, 0x46C70B18u, 0x6115C342u,
    0x60DDA11Bu, 0x470F6941u, 0x2F7831AFu, 0x08AAF9F5u, 0xFF968073u, 0xD8444829u,
    0xB03310C7u, 0x97E1D89Du, 0xB3A3D475u, 0x94711C2Fu, 0xFC0644C1u, 0xDBD48C9Bu,
    0x2CE8F51Du, 0x0B3A3D47u, 0x634D65A9u, 0x449FADF3u, 0x4557CFAAu, 0x628507F0u,
    0x0AF25F1Eu, 0x2D209744u, 0xDA1CEEC2u, 0xFDCE2698u, 0x95B97E76u, 0xB26BB62Cu,
    0xDD3D67A6u, 0xFAEFAFFCu, 0x9298F712u, 0xB54A3F48u, 0x427646CEu, 0x65A48E94u,
    0x0DD3D67Au, 0x2A011E20u, 0x2BC97C79u, 0x0C1BB423u, 0x646CECCDu, 0x43BE2497u,
    0xB4825D11u, 0x9350954Bu, 0xFB27CDA5u, 0xDCF505FFu, 0xF8B70917u, 0xDF65C14Du,
    0xB71299A3u, 0x90C051F9u, 0x67FC287Fu, 0x402EE025u, 0x2859B8CBu, 0x0F8B7091u,
    0x0E4312C8u, 0x2991DA92u, 0x41E6827Cu, 0x66344A26u, 0x910833A0u, 0xB6DAFBFAu,
    0xDEADA314u, 0xF97F6B4Eu, 0xE4312C87u, 0xC3E3E4DDu, 0xAB94BC33u, 0x8C467469u,
    0x7B7A0DEFu, 0x5CA8C5B5u, 0x34DF9D5Bu, 0x130D5501u, 0x12C53758u, 0x3517FF02u,
    0x5D60A7ECu, 0x7AB26FB6u, 0x8D8E1630u, 0xAA5CDE6Au, 0xC22B8684u, 0xE5F94EDEu,
    0xC1BB4236u, 0xE6698A6Cu, 0x8E1ED282u, 0xA9CC1AD8u, 0x5EF0635Eu, 0x7922AB04u,
    0x1155F3EAu, 0x36873BB0u, 0x374F59E9u, 0x109D91B3u, 0x78EAC95Du, 0x5F380107u,
    0xA8047881u, 0x8FD6B0DBu, 0xE7A1E835u, 0xC073206Fu, 0xAF25F1E5u, 0x88F739BFu,
    0xE0806151u, 0xC752A90Bu, 0x306ED08Du, 0x17BC18D7u, 0x7FCB4039u, 0x58198863u,
    0x59D1EA3Au, 0x7E032260u, 0x16747A8Eu, 0x31A6B2D4u, 0xC69ACB52u, 0xE1480308u,
    0x893F5BE6u, 0xAEED93BCu, 0x8AAF9F54u, 0xAD7D570Eu, 0xC50A0FE0u, 0xE2D8C7BAu,
    0x15E4BE3Cu, 0x32367666u, 0x5A412E88u, 0x7D93E6D2u, 0x7C5B848Bu, 0x5B894CD1u,
    0x33FE143Fu, 0x142CDC65u, 0xE310A5E3u, 0xC4C26DB9u, 0xACB53557u, 0x8B67FD0Du,
    0x72189643u, 0x55CA5E19u, 0x3DBD06F7u, 0x1A6FCEADu, 0xED53B72Bu, 0xCA817F71u,
    0xA2F6279Fu, 0x8524EFC5u, 0x84EC8D9Cu, 0xA33E45C6u, 0xCB491D28u, 0xEC9BD572u,
    0x1BA7ACF4u, 0x3C7564AEu, 0x54023C40u, 0x73D0F41Au, 0x5792F8F2u, 0x704030A8u,
    0x18376846u, 0x3FE5A01Cu, 0xC8D9D99Au, 0xEF0B11C0u, 0x877C492Eu, 0xA0AE8174u,
    0xA166E32Du, 0x86B42B77u, 0xEEC37399u, 0xC911BBC3u, 0x3E2DC245u, 0x19FF0A1Fu,
    0x718852F1u, 0x565A9AABu, 0x390C4B21u, 0x1EDE837Bu, 0x76A9DB95u, 0x517B13CFu,
    0xA6476A49u, 0x8195A213u, 0xE9E2FAFDu, 0xCE3032A7u, 0xCFF850FEu, 0xE82A98A4u,
    0x805DC04Au, 0xA78F0810u, 0x50B37196u, 0x7761B9CCu, 0x1F16E122u, 0x38C42978u,
    0x1C862590u, 0x3B54EDCAu, 0x5323B524u, 0x74F17D7Eu, 0x83CD04F8u, 0xA41FCCA2u,
    0xCC68944Cu, 0xEBBA5C16u, 0xEA723E4Fu, 0xCDA0F615u, 0xA5D7AEFBu, 0x820566A1u,
    0x75391F27u, 0x52EBD77Du, 0x3A9C8F93u, 0x1D4E47C9u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
