// include/ath/audio/contact_stream_0436.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <memory>
#include <cstddef>
#include <algorithm>
#include <utility>
#include <vector>
#include <new>
#include "ath/render/slot_store_00ed.h"

namespace ath::audio {

static constexpr const char* kBuild_0436 = "41.30-beta";

// SlotMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// ChunkPlannerMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChunkPlannerMt {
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

// HandleTableStable: reflected CRC table for polynomial 0x8C0A4B75.
static const uint32_t kHandleTableStable[256] = {
    0x00000000u, 0xFFC4DA9Cu, 0xE79D23D3u, 0x1859F94Fu, 0xD72ED14Du, 0x28EA0BD1u,
    0x30B3F29Eu, 0xCF772802u, 0xB6493471u, 0x498DEEEDu, 0x51D417A2u, 0xAE10CD3Eu,
    0x6167E53Cu, 0x9EA33FA0u, 0x86FAC6EFu, 0x793E1C73u, 0x7486FE09u, 0x8B422495u,
    0x931BDDDAu, 0x6CDF0746u, 0xA3A82F44u, 0x5C6CF5D8u, 0x44350C97u, 0xBBF1D60Bu,
    0xC2CFCA78u, 0x3D0B10E4u, 0x2552E9ABu, 0xDA963337u, 0x15E11B35u, 0xEA25C1A9u,
    0xF27C38E6u, 0x0DB8E27Au, 0xE90DFC12u, 0x16C9268Eu, 0x0E90DFC1u, 0xF154055Du,
    0x3E232D5Fu, 0xC1E7F7C3u, 0xD9BE0E8Cu, 0x267AD410u, 0x5F44C863u, 0xA08012FFu,
    0xB8D9EBB0u, 0x471D312Cu, 0x886A192Eu, 0x77AEC3B2u, 0x6FF73AFDu, 0x9033E061u,
    0x9D8B021Bu, 0x624FD887u, 0x7A1621C8u, 0x85D2FB54u, 0x4AA5D356u, 0xB56109CAu,
    0xAD38F085u, 0x52FC2A19u, 0x2BC2366Au, 0xD406ECF6u, 0xCC5F15B9u, 0x339BCF25u,
    0xFCECE727u, 0x03283DBBu, 0x1B71C4F4u, 0xE4B51E68u, 0xCA0F6ECFu, 0x35CBB453u,
    0x2D924D1Cu, 0xD2569780u, 0x1D21BF82u, 0xE2E5651Eu, 0xFABC9C51u, 0x057846CDu,
    0x7C465ABEu, 0x83828022u, 0x9BDB796Du, 0x641FA3F1u, 0xAB688BF3u, 0x54AC516Fu,
    0x4CF5A820u, 0xB33172BCu, 0xBE8990C6u, 0x414D4A5Au, 0x5914B315u, 0xA6D06989u,
    0x69A7418Bu, 0x96639B17u, 0x8E3A6258u, 0x71FEB8C4u, 0x08C0A4B7u, 0xF7047E2Bu,
    0xEF5D8764u, 0x10995DF8u, 0xDFEE75FAu, 0x202AAF66u, 0x38735629u, 0xC7B78CB5u,
    0x230292DDu, 0xDCC64841u, 0xC49FB10Eu, 0x3B5B6B92u, 0xF42C4390u, 0x0BE8990Cu,
    0x13B16043u, 0xEC75BADFu, 0x954BA6ACu, 0x6A8F7C30u, 0x72D6857Fu, 0x8D125FE3u,
    0x426577E1u, 0xBDA1AD7Du, 0xA5F85432u, 0x5A3C8EAEu, 0x57846CD4u, 0xA840B648u,
    0xB0194F07u, 0x4FDD959Bu, 0x80AABD99u, 0x7F6E6705u, 0x67379E4Au, 0x98F344D6u,
    0xE1CD58A5u, 0x1E098239u, 0x06507B76u, 0xF994A1EAu, 0x36E389E8u, 0xC9275374u,
    0xD17EAA3Bu, 0x2EBA70A7u, 0x8C0A4B75u, 0x73CE91E9u, 0x6B9768A6u, 0x9453B23Au,
    0x5B249A38u, 0xA4E040A4u, 0xBCB9B9EBu, 0x437D6377u, 0x3A437F04u, 0xC587A598u,
    0xDDDE5CD7u, 0x221A864Bu, 0xED6DAE49u, 0x12A974D5u, 0x0AF08D9Au, 0xF5345706u,
    0xF88CB57Cu, 0x07486FE0u, 0x1F1196AFu, 0xE0D54C33u, 0x2FA26431u, 0xD066BEADu,
    0xC83F47E2u, 0x37FB9D7Eu, 0x4EC5810Du, 0xB1015B91u, 0xA958A2DEu, 0x569C7842u,
    0x99EB5040u, 0x662F8ADCu, 0x7E767393u, 0x81B2A90Fu, 0x6507B767u, 0x9AC36DFBu,
    0x829A94B4u, 0x7D5E4E28u, 0xB229662Au, 0x4DEDBCB6u, 0x55B445F9u, 0xAA709F65u,
    0xD34E8316u, 0x2C8A598Au, 0x34D3A0C5u, 0xCB177A59u, 0x0460525Bu, 0xFBA488C7u,
    0xE3FD7188u, 0x1C39AB14u, 0x1181496Eu, 0xEE4593F2u, 0xF61C6ABDu, 0x09D8B021u,
    0xC6AF9823u, 0x396B42BFu, 0x2132BBF0u, 0xDEF6616Cu, 0xA7C87D1Fu, 0x580CA783u,
    0x40555ECCu, 0xBF918450u, 0x70E6AC52u, 0x8F2276CEu, 0x977B8F81u, 0x68BF551Du,
    0x460525BAu, 0xB9C1FF26u, 0xA1980669u, 0x5E5CDCF5u, 0x912BF4F7u, 0x6EEF2E6Bu,
    0x76B6D724u, 0x89720DB8u, 0xF04C11CBu, 0x0F88CB57u, 0x17D13218u, 0xE815E884u,
    0x2762C086u, 0xD8A61A1Au, 0xC0FFE355u, 0x3F3B39C9u, 0x3283DBB3u, 0xCD47012Fu,
    0xD51EF860u, 0x2ADA22FCu, 0xE5AD0AFEu, 0x1A69D062u, 0x0230292Du, 0xFDF4F3B1u,
    0x84CAEFC2u, 0x7B0E355Eu, 0x6357CC11u, 0x9C93168Du, 0x53E43E8Fu, 0xAC20E413u,
    0xB4791D5Cu, 0x4BBDC7C0u, 0xAF08D9A8u, 0x50CC0334u, 0x4895FA7Bu, 0xB75120E7u,
    0x782608E5u, 0x87E2D279u, 0x9FBB2B36u, 0x607FF1AAu, 0x1941EDD9u, 0xE6853745u,
    0xFEDCCE0Au, 0x01181496u, 0xCE6F3C94u, 0x31ABE608u, 0x29F21F47u, 0xD636C5DBu,
    0xDB8E27A1u, 0x244AFD3Du, 0x3C130472u, 0xC3D7DEEEu, 0x0CA0F6ECu, 0xF3642C70u,
    0xEB3DD53Fu, 0x14F90FA3u, 0x6DC713D0u, 0x9203C94Cu, 0x8A5A3003u, 0x759EEA9Fu,
    0xBAE9C29Du, 0x452D1801u, 0x5D74E14Eu, 0xA2B03BD2u,
};
inline uint32_t crcHandleTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanVecSparse: 3-component vector helpers.
struct SpanVecSparse { float x, y, z; };
inline SpanVecSparse operator+(SpanVecSparse a, SpanVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecSparse operator-(SpanVecSparse a, SpanVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecSparse operator*(SpanVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecSparse a, SpanVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecSparse cross(SpanVecSparse a, SpanVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecSparse a) { return std::sqrt(dot(a, a)); }
inline SpanVecSparse normalize(SpanVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecSparse{0, 0, 0}; }
inline SpanVecSparse lerp(SpanVecSparse a, SpanVecSparse b, float t) { return a + (b - a) * t; }

// HandleMixerDense: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerDense {
public:
    void add(const VoiceHandleMixerDense& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerDense> voices_;
};

// LaneTableOrdered: reflected CRC table for polynomial 0xAB637373.
static const uint32_t kLaneTableOrdered[256] = {
    0x00000000u, 0x9D9ABDDDu, 0x6DF39D5Du, 0xF0692080u, 0xDBE73ABAu, 0x467D8767u,
    0xB614A7E7u, 0x2B8E1A3Au, 0xE1089393u, 0x7C922E4Eu, 0x8CFB0ECEu, 0x1161B313u,
    0x3AEFA929u, 0xA77514F4u, 0x571C3474u, 0xCA8689A9u, 0x94D7C1C1u, 0x094D7C1Cu,
    0xF9245C9Cu, 0x64BEE141u, 0x4F30FB7Bu, 0xD2AA46A6u, 0x22C36626u, 0xBF59DBFBu,
    0x75DF5252u, 0xE845EF8Fu, 0x182CCF0Fu, 0x85B672D2u, 0xAE3868E8u, 0x33A2D535u,
    0xC3CBF5B5u, 0x5E514868u, 0x7F696565u, 0xE2F3D8B8u, 0x129AF838u, 0x8F0045E5u,
    0xA48E5FDFu, 0x3914E202u, 0xC97DC282u, 0x54E77F5Fu, 0x9E61F6F6u, 0x03FB4B2Bu,
    0xF3926BABu, 0x6E08D676u, 0x4586CC4Cu, 0xD81C7191u, 0x28755111u, 0xB5EFECCCu,
    0xEBBEA4A4u, 0x76241979u, 0x864D39F9u, 0x1BD78424u, 0x30599E1Eu, 0xADC323C3u,
    0x5DAA0343u, 0xC030BE9Eu, 0x0AB63737u, 0x972C8AEAu, 0x6745AA6Au, 0xFADF17B7u,
    0xD1510D8Du, 0x4CCBB050u, 0xBCA290D0u, 0x21382D0Du, 0xFED2CACAu, 0x63487717u,
    0x93215797u, 0x0EBBEA4Au, 0x2535F070u, 0xB8AF4DADu, 0x48C66D2Du, 0xD55CD0F0u,
    0x1FDA5959u, 0x8240E484u, 0x7229C404u, 0xEFB379D9u, 0xC43D63E3u, 0x59A7DE3Eu,
    0xA9CEFEBEu, 0x34544363u, 0x6A050B0Bu, 0xF79FB6D6u, 0x07F69656u, 0x9A6C2B8Bu,
    0xB1E231B1u, 0x2C788C6Cu, 0xDC11ACECu, 0x418B1131u, 0x8B0D9898u, 0x16972545u,
    0xE6FE05C5u, 0x7B64B818u, 0x50EAA222u, 0xCD701FFFu, 0x3D193F7Fu, 0xA08382A2u,
    0x81BBAFAFu, 0x1C211272u, 0xEC4832F2u, 0x71D28F2Fu, 0x5A5C9515u, 0xC7C628C8u,
    0x37AF0848u, 0xAA35B595u, 0x60B33C3Cu, 0xFD2981E1u, 0x0D40A161u, 0x90DA1CBCu,
    0xBB540686u, 0x26CEBB5Bu, 0xD6A79BDBu, 0x4B3D2606u, 0x156C6E6Eu, 0x88F6D3B3u,
    0x789FF333u, 0xE5054EEEu, 0xCE8B54D4u, 0x5311E909u, 0xA378C989u, 0x3EE27454u,
    0xF464FDFDu, 0x69FE4020u, 0x999760A0u, 0x040DDD7Du, 0x2F83C747u, 0xB2197A9Au,
    0x42705A1Au, 0xDFEAE7C7u, 0xAB637373u, 0x36F9CEAEu, 0xC690EE2Eu, 0x5B0A53F3u,
    0x708449C9u, 0xED1EF414u, 0x1D77D494u, 0x80ED6949u, 0x4A6BE0E0u, 0xD7F15D3Du,
    0x27987DBDu, 0xBA02C060u, 0x918CDA5Au, 0x0C166787u, 0xFC7F4707u, 0x61E5FADAu,
    0x3FB4B2B2u, 0xA22E0F6Fu, 0x52472FEFu, 0xCFDD9232u, 0xE4538808u, 0x79C935D5u,
    0x89A01555u, 0x143AA888u, 0xDEBC2121u, 0x43269CFCu, 0xB34FBC7Cu, 0x2ED501A1u,
    0x055B1B9Bu, 0x98C1A646u, 0x68A886C6u, 0xF5323B1Bu, 0xD40A1616u, 0x4990ABCBu,
    0xB9F98B4Bu, 0x24633696u, 0x0FED2CACu, 0x92779171u, 0x621EB1F1u, 0xFF840C2Cu,
    0x35028585u, 0xA8983858u, 0x58F118D8u, 0xC56BA505u, 0xEEE5BF3Fu, 0x737F02E2u,
    0x83162262u, 0x1E8C9FBFu, 0x40DDD7D7u, 0xDD476A0Au, 0x2D2E4A8Au, 0xB0B4F757u,
    0x9B3AED6Du, 0x06A050B0u, 0xF6C97030u, 0x6B53CDEDu, 0xA1D54444u, 0x3C4FF999u,
    0xCC26D919u, 0x51BC64C4u, 0x7A327EFEu, 0xE7A8C323u, 0x17C1E3A3u, 0x8A5B5E7Eu,
    0x55B1B9B9u, 0xC82B0464u, 0x384224E4u, 0xA5D89939u, 0x8E568303u, 0x13CC3EDEu,
    0xE3A51E5Eu, 0x7E3FA383u, 0xB4B92A2Au, 0x292397F7u, 0xD94AB777u, 0x44D00AAAu,
    0x6F5E1090u, 0xF2C4AD4Du, 0x02AD8DCDu, 0x9F373010u, 0xC1667878u, 0x5CFCC5A5u,
    0xAC95E525u, 0x310F58F8u, 0x1A8142C2u, 0x871BFF1Fu, 0x7772DF9Fu, 0xEAE86242u,
    0x206EEBEBu, 0xBDF45636u, 0x4D9D76B6u, 0xD007CB6Bu, 0xFB89D151u, 0x66136C8Cu,
    0x967A4C0Cu, 0x0BE0F1D1u, 0x2AD8DCDCu, 0xB7426101u, 0x472B4181u, 0xDAB1FC5Cu,
    0xF13FE666u, 0x6CA55BBBu, 0x9CCC7B3Bu, 0x0156C6E6u, 0xCBD04F4Fu, 0x564AF292u,
    0xA623D212u, 0x3BB96FCFu, 0x103775F5u, 0x8DADC828u, 0x7DC4E8A8u, 0xE05E5575u,
    0xBE0F1D1Du, 0x2395A0C0u, 0xD3FC8040u, 0x4E663D9Du, 0x65E827A7u, 0xF8729A7Au,
    0x081BBAFAu, 0x95810727u, 0x5F078E8Eu, 0xC29D3353u, 0x32F413D3u, 0xAF6EAE0Eu,
    0x84E0B434u, 0x197A09E9u, 0xE9132969u, 0x748994B4u,
};
inline uint32_t crcLaneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneTableSparse: reflected CRC table for polynomial 0xBF138DDF.
static const uint32_t kLaneTableSparse[256] = {
    0x00000000u, 0x5C0BAFC3u, 0xB8175F86u, 0xE41CF045u, 0x0E09A4B3u, 0x52020B70u,
    0xB61EFB35u, 0xEA1554F6u, 0x1C134966u, 0x4018E6A5u, 0xA40416E0u, 0xF80FB923u,
    0x121AEDD5u, 0x4E114216u, 0xAA0DB253u, 0xF6061D90u, 0x382692CCu, 0x642D3D0Fu,
    0x8031CD4Au, 0xDC3A6289u, 0x362F367Fu, 0x6A2499BCu, 0x8E3869F9u, 0xD233C63Au,
    0x2435DBAAu, 0x783E7469u, 0x9C22842Cu, 0xC0292BEFu, 0x2A3C7F19u, 0x7637D0DAu,
    0x922B209Fu, 0xCE208F5Cu, 0x704D2598u, 0x2C468A5Bu, 0xC85A7A1Eu, 0x9451D5DDu,
    0x7E44812Bu, 0x224F2EE8u, 0xC653DEADu, 0x9A58716Eu, 0x6C5E6CFEu, 0x3055C33Du,
    0xD4493378u, 0x88429CBBu, 0x6257C84Du, 0x3E5C678Eu, 0xDA4097CBu, 0x864B3808u,
    0x486BB754u, 0x14601897u, 0xF07CE8D2u, 0xAC774711u, 0x466213E7u, 0x1A69BC24u,
    0xFE754C61u, 0xA27EE3A2u, 0x5478FE32u, 0x087351F1u, 0xEC6FA1B4u, 0xB0640E77u,
    0x5A715A81u, 0x067AF542u, 0xE2660507u, 0xBE6DAAC4u, 0xE09A4B30u, 0xBC91E4F3u,
    0x588D14B6u, 0x0486BB75u, 0xEE93EF83u, 0xB2984040u, 0x5684B005u, 0x0A8F1FC6u,
    0xFC890256u, 0xA082AD95u, 0x449E5DD0u, 0x1895F213u, 0xF280A6E5u, 0xAE8B0926u,
    0x4A97F963u, 0x169C56A0u, 0xD8BCD9FCu, 0x84B7763Fu, 0x60AB867Au, 0x3CA029B9u,
    0xD6B57D4Fu, 0x8ABED28Cu, 0x6EA222C9u, 0x32A98D0Au, 0xC4AF909Au, 0x98A43F59u,
    0x7CB8CF1Cu, 0x20B360DFu, 0xCAA63429u, 0x96AD9BEAu, 0x72B16BAFu, 0x2EBAC46Cu,
    0x90D76EA8u, 0xCCDCC16Bu, 0x28C0312Eu, 0x74CB9EEDu, 0x9EDECA1Bu, 0xC2D565D8u,
    0x26C9959Du, 0x7AC23A5Eu, 0x8CC427CEu, 0xD0CF880Du, 0x34D37848u, 0x68D8D78Bu,
    0x82CD837Du, 0xDEC62CBEu, 0x3ADADCFBu, 0x66D17338u, 0xA8F1FC64u, 0xF4FA53A7u,
    0x10E6A3E2u, 0x4CED0C21u, 0xA6F858D7u, 0xFAF3F714u, 0x1EEF0751u, 0x42E4A892u,
    0xB4E2B502u, 0xE8E91AC1u, 0x0CF5EA84u, 0x50FE4547u, 0xBAEB11B1u, 0xE6E0BE72u,
    0x02FC4E37u, 0x5EF7E1F4u, 0xBF138DDFu, 0xE318221Cu, 0x0704D259u, 0x5B0F7D9Au,
    0xB11A296Cu, 0xED1186AFu, 0x090D76EAu, 0x5506D929u, 0xA300C4B9u, 0xFF0B6B7Au,
    0x1B179B3Fu, 0x471C34FCu, 0xAD09600Au, 0xF102CFC9u, 0x151E3F8Cu, 0x4915904Fu,
    0x87351F13u, 0xDB3EB0D0u, 0x3F224095u, 0x6329EF56u, 0x893CBBA0u, 0xD5371463u,
    0x312BE426u, 0x6D204BE5u, 0x9B265675u, 0xC72DF9B6u, 0x233109F3u, 0x7F3AA630u,
    0x952FF2C6u, 0xC9245D05u, 0x2D38AD40u, 0x71330283u, 0xCF5EA847u, 0x93550784u,
    0x7749F7C1u, 0x2B425802u, 0xC1570CF4u, 0x9D5CA337u, 0x79405372u, 0x254BFCB1u,
    0xD34DE121u, 0x8F464EE2u, 0x6B5ABEA7u, 0x37511164u, 0xDD444592u, 0x814FEA51u,
    0x65531A14u, 0x3958B5D7u, 0xF7783A8Bu, 0xAB739548u, 0x4F6F650Du, 0x1364CACEu,
    0xF9719E38u, 0xA57A31FBu, 0x4166C1BEu, 0x1D6D6E7Du, 0xEB6B73EDu, 0xB760DC2Eu,
    0x537C2C6Bu, 0x0F7783A8u, 0xE562D75Eu, 0xB969789Du, 0x5D7588D8u, 0x017E271Bu,
    0x5F89C6EFu, 0x0382692Cu, 0xE79E9969u, 0xBB9536AAu, 0x5180625Cu, 0x0D8BCD9Fu,
    0xE9973DDAu, 0xB59C9219u, 0x439A8F89u, 0x1F91204Au, 0xFB8DD00Fu, 0xA7867FCCu,
    0x4D932B3Au, 0x119884F9u, 0xF58474BCu, 0xA98FDB7Fu, 0x67AF5423u, 0x3BA4FBE0u,
    0xDFB80BA5u, 0x83B3A466u, 0x69A6F090u, 0x35AD5F53u, 0xD1B1AF16u, 0x8DBA00D5u,
    0x7BBC1D45u, 0x27B7B286u, 0xC3AB42C3u, 0x9FA0ED00u, 0x75B5B9F6u, 0x29BE1635u,
    0xCDA2E670u, 0x91A949B3u, 0x2FC4E377u, 0x73CF4CB4u, 0x97D3BCF1u, 0xCBD81332u,
    0x21CD47C4u, 0x7DC6E807u, 0x99DA1842u, 0xC5D1B781u, 0x33D7AA11u, 0x6FDC05D2u,
    0x8BC0F597u, 0xD7CB5A54u, 0x3DDE0EA2u, 0x61D5A161u, 0x85C95124u, 0xD9C2FEE7u,
    0x17E271BBu, 0x4BE9DE78u, 0xAFF52E3Du, 0xF3FE81FEu, 0x19EBD508u, 0x45E07ACBu,
    0xA1FC8A8Eu, 0xFDF7254Du, 0x0BF138DDu, 0x57FA971Eu, 0xB3E6675Bu, 0xEFEDC898u,
    0x05F89C6Eu, 0x59F333ADu, 0xBDEFC3E8u, 0xE1E46C2Bu,
};
inline uint32_t crcLaneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChunkCodec {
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

// SlotTable: reflected CRC table for polynomial 0x2A36F299.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x030E6E92u, 0x061CDD24u, 0x0512B3B6u, 0x0C39BA48u, 0x0F37D4DAu,
    0x0A25676Cu, 0x092B09FEu, 0x18737490u, 0x1B7D1A02u, 0x1E6FA9B4u, 0x1D61C726u,
    0x144ACED8u, 0x1744A04Au, 0x125613FCu, 0x11587D6Eu, 0x30E6E920u, 0x33E887B2u,
    0x36FA3404u, 0x35F45A96u, 0x3CDF5368u, 0x3FD13DFAu, 0x3AC38E4Cu, 0x39CDE0DEu,
    0x28959DB0u, 0x2B9BF322u, 0x2E894094u, 0x2D872E06u, 0x24AC27F8u, 0x27A2496Au,
    0x22B0FADCu, 0x21BE944Eu, 0x35A03773u, 0x36AE59E1u, 0x33BCEA57u, 0x30B284C5u,
    0x39998D3Bu, 0x3A97E3A9u, 0x3F85501Fu, 0x3C8B3E8Du, 0x2DD343E3u, 0x2EDD2D71u,
    0x2BCF9EC7u, 0x28C1F055u, 0x21EAF9ABu, 0x22E49739u, 0x27F6248Fu, 0x24F84A1Du,
    0x0546DE53u, 0x0648B0C1u, 0x035A0377u, 0x00546DE5u, 0x097F641Bu, 0x0A710A89u,
    0x0F63B93Fu, 0x0C6DD7ADu, 0x1D35AAC3u, 0x1E3BC451u, 0x1B2977E7u, 0x18271975u,
    0x110C108Bu, 0x12027E19u, 0x1710CDAFu, 0x141EA33Du, 0x3F2D8BD5u, 0x3C23E547u,
    0x393156F1u, 0x3A3F3863u, 0x3314319Du, 0x301A5F0Fu, 0x3508ECB9u, 0x3606822Bu,
    0x275EFF45u, 0x245091D7u, 0x21422261u, 0x224C4CF3u, 0x2B67450Du, 0x28692B9Fu,
    0x2D7B9829u, 0x2E75F6BBu, 0x0FCB62F5u, 0x0CC50C67u, 0x09D7BFD1u, 0x0AD9D143u,
    0x03F2D8BDu, 0x00FCB62Fu, 0x05EE0599u, 0x06E06B0Bu, 0x17B81665u, 0x14B678F7u,
    0x11A4CB41u, 0x12AAA5D3u, 0x1B81AC2Du, 0x188FC2BFu, 0x1D9D7109u, 0x1E931F9Bu,
    0x0A8DBCA6u, 0x0983D234u, 0x0C916182u, 0x0F9F0F10u, 0x06B406EEu, 0x05BA687Cu,
    0x00A8DBCAu, 0x03A6B558u, 0x12FEC836u, 0x11F0A6A4u, 0x14E21512u, 0x17EC7B80u,
    0x1EC7727Eu, 0x1DC91CECu, 0x18DBAF5Au, 0x1BD5C1C8u, 0x3A6B5586u, 0x39653B14u,
    0x3C7788A2u, 0x3F79E630u, 0x3652EFCEu, 0x355C815Cu, 0x304E32EAu, 0x33405C78u,
    0x22182116u, 0x21164F84u, 0x2404FC32u, 0x270A92A0u, 0x2E219B5Eu, 0x2D2FF5CCu,
    0x283D467Au, 0x2B3328E8u, 0x2A36F299u, 0x29389C0Bu, 0x2C2A2FBDu, 0x2F24412Fu,
    0x260F48D1u, 0x25012643u, 0x201395F5u, 0x231DFB67u, 0x32458609u, 0x314BE89Bu,
    0x34595B2Du, 0x375735BFu, 0x3E7C3C41u, 0x3D7252D3u, 0x3860E165u, 0x3B6E8FF7u,
    0x1AD01BB9u, 0x19DE752Bu, 0x1CCCC69Du, 0x1FC2A80Fu, 0x16E9A1F1u, 0x15E7CF63u,
    0x10F57CD5u, 0x13FB1247u, 0x02A36F29u, 0x01AD01BBu, 0x04BFB20Du, 0x07B1DC9Fu,
    0x0E9AD561u, 0x0D94BBF3u, 0x08860845u, 0x0B8866D7u, 0x1F96C5EAu, 0x1C98AB78u,
    0x198A18CEu, 0x1A84765Cu, 0x13AF7FA2u, 0x10A11130u, 0x15B3A286u, 0x16BDCC14u,
    0x07E5B17Au, 0x04EBDFE8u, 0x01F96C5Eu, 0x02F702CCu, 0x0BDC0B32u, 0x08D265A0u,
    0x0DC0D616u, 0x0ECEB884u, 0x2F702CCAu, 0x2C7E4258u, 0x296CF1EEu, 0x2A629F7Cu,
    0x23499682u, 0x2047F810u, 0x25554BA6u, 0x265B2534u, 0x3703585Au, 0x340D36C8u,
    0x311F857Eu, 0x3211EBECu, 0x3B3AE212u, 0x38348C80u, 0x3D263F36u, 0x3E2851A4u,
    0x151B794Cu, 0x161517DEu, 0x1307A468u, 0x1009CAFAu, 0x1922C304u, 0x1A2CAD96u,
    0x1F3E1E20u, 0x1C3070B2u, 0x0D680DDCu, 0x0E66634Eu, 0x0B74D0F8u, 0x087ABE6Au,
    0x0151B794u, 0x025FD906u, 0x074D6AB0u, 0x04430422u, 0x25FD906Cu, 0x26F3FEFEu,
    0x23E14D48u, 0x20EF23DAu, 0x29C42A24u, 0x2ACA44B6u, 0x2FD8F700u, 0x2CD69992u,
    0x3D8EE4FCu, 0x3E808A6Eu, 0x3B9239D8u, 0x389C574Au, 0x31B75EB4u, 0x32B93026u,
    0x37AB8390u, 0x34A5ED02u, 0x20BB4E3Fu, 0x23B520ADu, 0x26A7931Bu, 0x25A9FD89u,
    0x2C82F477u, 0x2F8C9AE5u, 0x2A9E2953u, 0x299047C1u, 0x38C83AAFu, 0x3BC6543Du,
    0x3ED4E78Bu, 0x3DDA8919u, 0x34F180E7u, 0x37FFEE75u, 0x32ED5DC3u, 0x31E33351u,
    0x105DA71Fu, 0x1353C98Du, 0x16417A3Bu, 0x154F14A9u, 0x1C641D57u, 0x1F6A73C5u,
    0x1A78C073u, 0x1976AEE1u, 0x082ED38Fu, 0x0B20BD1Du, 0x0E320EABu, 0x0D3C6039u,
    0x041769C7u, 0x07190755u, 0x020BB4E3u, 0x0105DA71u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
