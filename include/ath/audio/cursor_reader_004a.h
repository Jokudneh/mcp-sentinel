// include/ath/audio/cursor_reader_004a.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdlib>
#include <thread>
#include <vector>
#include <functional>
#include <algorithm>
#include <cmath>
#include "ath/audio/contact_scheduler_024d.h"
#include "ath/render/ticket_resolver_0399.h"

namespace ath::audio {

static constexpr const char* kBuild_004a = "41.30-beta";

// SpanMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceSpanMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixer {
public:
    void add(const VoiceSpanMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixer> voices_;
};

// FrameSinkStable: ring of formatted log records; oldest overwritten when full.
class FrameSinkStable {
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

// InputGridFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class InputGridFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketPool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketPool {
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

// VoiceTableStable: reflected CRC table for polynomial 0x82E7EF93.
static const uint32_t kVoiceTableStable[256] = {
    0x00000000u, 0x7AB6DF47u, 0xF56DBE8Eu, 0x8FDB61C9u, 0xEF14A23Bu, 0x95A27D7Cu,
    0x1A791CB5u, 0x60CFC3F2u, 0xDBE69B51u, 0xA1504416u, 0x2E8B25DFu, 0x543DFA98u,
    0x34F2396Au, 0x4E44E62Du, 0xC19F87E4u, 0xBB2958A3u, 0xB202E985u, 0xC8B436C2u,
    0x476F570Bu, 0x3DD9884Cu, 0x5D164BBEu, 0x27A094F9u, 0xA87BF530u, 0xD2CD2A77u,
    0x69E472D4u, 0x1352AD93u, 0x9C89CC5Au, 0xE63F131Du, 0x86F0D0EFu, 0xFC460FA8u,
    0x739D6E61u, 0x092BB126u, 0x61CA0C2Du, 0x1B7CD36Au, 0x94A7B2A3u, 0xEE116DE4u,
    0x8EDEAE16u, 0xF4687151u, 0x7BB31098u, 0x0105CFDFu, 0xBA2C977Cu, 0xC09A483Bu,
    0x4F4129F2u, 0x35F7F6B5u, 0x55383547u, 0x2F8EEA00u, 0xA0558BC9u, 0xDAE3548Eu,
    0xD3C8E5A8u, 0xA97E3AEFu, 0x26A55B26u, 0x5C138461u, 0x3CDC4793u, 0x466A98D4u,
    0xC9B1F91Du, 0xB307265Au, 0x082E7EF9u, 0x7298A1BEu, 0xFD43C077u, 0x87F51F30u,
    0xE73ADCC2u, 0x9D8C0385u, 0x1257624Cu, 0x68E1BD0Bu, 0xC394185Au, 0xB922C71Du,
    0x36F9A6D4u, 0x4C4F7993u, 0x2C80BA61u, 0x56366526u, 0xD9ED04EFu, 0xA35BDBA8u,
    0x1872830Bu, 0x62C45C4Cu, 0xED1F3D85u, 0x97A9E2C2u, 0xF7662130u, 0x8DD0FE77u,
    0x020B9FBEu, 0x78BD40F9u, 0x7196F1DFu, 0x0B202E98u, 0x84FB4F51u, 0xFE4D9016u,
    0x9E8253E4u, 0xE4348CA3u, 0x6BEFED6Au, 0x1159322Du, 0xAA706A8Eu, 0xD0C6B5C9u,
    0x5F1DD400u, 0x25AB0B47u, 0x4564C8B5u, 0x3FD217F2u, 0xB009763Bu, 0xCABFA97Cu,
    0xA25E1477u, 0xD8E8CB30u, 0x5733AAF9u, 0x2D8575BEu, 0x4D4AB64Cu, 0x37FC690Bu,
    0xB82708C2u, 0xC291D785u, 0x79B88F26u, 0x030E5061u, 0x8CD531A8u, 0xF663EEEFu,
    0x96AC2D1Du, 0xEC1AF25Au, 0x63C19393u, 0x19774CD4u, 0x105CFDF2u, 0x6AEA22B5u,
    0xE531437Cu, 0x9F879C3Bu, 0xFF485FC9u, 0x85FE808Eu, 0x0A25E147u, 0x70933E00u,
    0xCBBA66A3u, 0xB10CB9E4u, 0x3ED7D82Du, 0x4461076Au, 0x24AEC498u, 0x5E181BDFu,
    0xD1C37A16u, 0xAB75A551u, 0x82E7EF93u, 0xF85130D4u, 0x778A511Du, 0x0D3C8E5Au,
    0x6DF34DA8u, 0x174592EFu, 0x989EF326u, 0xE2282C61u, 0x590174C2u, 0x23B7AB85u,
    0xAC6CCA4Cu, 0xD6DA150Bu, 0xB615D6F9u, 0xCCA309BEu, 0x43786877u, 0x39CEB730u,
    0x30E50616u, 0x4A53D951u, 0xC588B898u, 0xBF3E67DFu, 0xDFF1A42Du, 0xA5477B6Au,
    0x2A9C1AA3u, 0x502AC5E4u, 0xEB039D47u, 0x91B54200u, 0x1E6E23C9u, 0x64D8FC8Eu,
    0x04173F7Cu, 0x7EA1E03Bu, 0xF17A81F2u, 0x8BCC5EB5u, 0xE32DE3BEu, 0x999B3CF9u,
    0x16405D30u, 0x6CF68277u, 0x0C394185u, 0x768F9EC2u, 0xF954FF0Bu, 0x83E2204Cu,
    0x38CB78EFu, 0x427DA7A8u, 0xCDA6C661u, 0xB7101926u, 0xD7DFDAD4u, 0xAD690593u,
    0x22B2645Au, 0x5804BB1Du, 0x512F0A3Bu, 0x2B99D57Cu, 0xA442B4B5u, 0xDEF46BF2u,
    0xBE3BA800u, 0xC48D7747u, 0x4B56168Eu, 0x31E0C9C9u, 0x8AC9916Au, 0xF07F4E2Du,
    0x7FA42FE4u, 0x0512F0A3u, 0x65DD3351u, 0x1F6BEC16u, 0x90B08DDFu, 0xEA065298u,
    0x4173F7C9u, 0x3BC5288Eu, 0xB41E4947u, 0xCEA89600u, 0xAE6755F2u, 0xD4D18AB5u,
    0x5B0AEB7Cu, 0x21BC343Bu, 0x9A956C98u, 0xE023B3DFu, 0x6FF8D216u, 0x154E0D51u,
    0x7581CEA3u, 0x0F3711E4u, 0x80EC702Du, 0xFA5AAF6Au, 0xF3711E4Cu, 0x89C7C10Bu,
    0x061CA0C2u, 0x7CAA7F85u, 0x1C65BC77u, 0x66D36330u, 0xE90802F9u, 0x93BEDDBEu,
    0x2897851Du, 0x52215A5Au, 0xDDFA3B93u, 0xA74CE4D4u, 0xC7832726u, 0xBD35F861u,
    0x32EE99A8u, 0x485846EFu, 0x20B9FBE4u, 0x5A0F24A3u, 0xD5D4456Au, 0xAF629A2Du,
    0xCFAD59DFu, 0xB51B8698u, 0x3AC0E751u, 0x40763816u, 0xFB5F60B5u, 0x81E9BFF2u,
    0x0E32DE3Bu, 0x7484017Cu, 0x144BC28Eu, 0x6EFD1DC9u, 0xE1267C00u, 0x9B90A347u,
    0x92BB1261u, 0xE80DCD26u, 0x67D6ACEFu, 0x1D6073A8u, 0x7DAFB05Au, 0x07196F1Du,
    0x88C20ED4u, 0xF274D193u, 0x495D8930u, 0x33EB5677u, 0xBC3037BEu, 0xC686E8F9u,
    0xA6492B0Bu, 0xDCFFF44Cu, 0x53249585u, 0x29924AC2u,
};
inline uint32_t crcVoiceTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceMixerStable: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixerStable {
public:
    void add(const VoiceVoiceMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixerStable> voices_;
};

// TicketTableLocal: reflected CRC table for polynomial 0x8936B9B1.
static const uint32_t kTicketTableLocal[256] = {
    0x00000000u, 0x1ECABEF5u, 0x3D957DEAu, 0x235FC31Fu, 0x7B2AFBD4u, 0x65E04521u,
    0x46BF863Eu, 0x587538CBu, 0xF655F7A8u, 0xE89F495Du, 0xCBC08A42u, 0xD50A34B7u,
    0x8D7F0C7Cu, 0x93B5B289u, 0xB0EA7196u, 0xAE20CF63u, 0xFEC69C33u, 0xE00C22C6u,
    0xC353E1D9u, 0xDD995F2Cu, 0x85EC67E7u, 0x9B26D912u, 0xB8791A0Du, 0xA6B3A4F8u,
    0x08936B9Bu, 0x1659D56Eu, 0x35061671u, 0x2BCCA884u, 0x73B9904Fu, 0x6D732EBAu,
    0x4E2CEDA5u, 0x50E65350u, 0xEFE04B05u, 0xF12AF5F0u, 0xD27536EFu, 0xCCBF881Au,
    0x94CAB0D1u, 0x8A000E24u, 0xA95FCD3Bu, 0xB79573CEu, 0x19B5BCADu, 0x077F0258u,
    0x2420C147u, 0x3AEA7FB2u, 0x629F4779u, 0x7C55F98Cu, 0x5F0A3A93u, 0x41C08466u,
    0x1126D736u, 0x0FEC69C3u, 0x2CB3AADCu, 0x32791429u, 0x6A0C2CE2u, 0x74C69217u,
    0x57995108u, 0x4953EFFDu, 0xE773209Eu, 0xF9B99E6Bu, 0xDAE65D74u, 0xC42CE381u,
    0x9C59DB4Au, 0x829365BFu, 0xA1CCA6A0u, 0xBF061855u, 0xCDADE569u, 0xD3675B9Cu,
    0xF0389883u, 0xEEF22676u, 0xB6871EBDu, 0xA84DA048u, 0x8B126357u, 0x95D8DDA2u,
    0x3BF812C1u, 0x2532AC34u, 0x066D6F2Bu, 0x18A7D1DEu, 0x40D2E915u, 0x5E1857E0u,
    0x7D4794FFu, 0x638D2A0Au, 0x336B795Au, 0x2DA1C7AFu, 0x0EFE04B0u, 0x1034BA45u,
    0x4841828Eu, 0x568B3C7Bu, 0x75D4FF64u, 0x6B1E4191u, 0xC53E8EF2u, 0xDBF43007u,
    0xF8ABF318u, 0xE6614DEDu, 0xBE147526u, 0xA0DECBD3u, 0x838108CCu, 0x9D4BB639u,
    0x224DAE6Cu, 0x3C871099u, 0x1FD8D386u, 0x01126D73u, 0x596755B8u, 0x47ADEB4Du,
    0x64F22852u, 0x7A3896A7u, 0xD41859C4u, 0xCAD2E731u, 0xE98D242Eu, 0xF7479ADBu,
    0xAF32A210u, 0xB1F81CE5u, 0x92A7DFFAu, 0x8C6D610Fu, 0xDC8B325Fu, 0xC2418CAAu,
    0xE11E4FB5u, 0xFFD4F140u, 0xA7A1C98Bu, 0xB96B777Eu, 0x9A34B461u, 0x84FE0A94u,
    0x2ADEC5F7u, 0x34147B02u, 0x174BB81Du, 0x098106E8u, 0x51F43E23u, 0x4F3E80D6u,
    0x6C6143C9u, 0x72ABFD3Cu, 0x8936B9B1u, 0x97FC0744u, 0xB4A3C45Bu, 0xAA697AAEu,
    0xF21C4265u, 0xECD6FC90u, 0xCF893F8Fu, 0xD143817Au, 0x7F634E19u, 0x61A9F0ECu,
    0x42F633F3u, 0x5C3C8D06u, 0x0449B5CDu, 0x1A830B38u, 0x39DCC827u, 0x271676D2u,
    0x77F02582u, 0x693A9B77u, 0x4A655868u, 0x54AFE69Du, 0x0CDADE56u, 0x121060A3u,
    0x314FA3BCu, 0x2F851D49u, 0x81A5D22Au, 0x9F6F6CDFu, 0xBC30AFC0u, 0xA2FA1135u,
    0xFA8F29FEu, 0xE445970Bu, 0xC71A5414u, 0xD9D0EAE1u, 0x66D6F2B4u, 0x781C4C41u,
    0x5B438F5Eu, 0x458931ABu, 0x1DFC0960u, 0x0336B795u, 0x2069748Au, 0x3EA3CA7Fu,
    0x9083051Cu, 0x8E49BBE9u, 0xAD1678F6u, 0xB3DCC603u, 0xEBA9FEC8u, 0xF563403Du,
    0xD63C8322u, 0xC8F63DD7u, 0x98106E87u, 0x86DAD072u, 0xA585136Du, 0xBB4FAD98u,
    0xE33A9553u, 0xFDF02BA6u, 0xDEAFE8B9u, 0xC065564Cu, 0x6E45992Fu, 0x708F27DAu,
    0x53D0E4C5u, 0x4D1A5A30u, 0x156F62FBu, 0x0BA5DC0Eu, 0x28FA1F11u, 0x3630A1E4u,
    0x449B5CD8u, 0x5A51E22Du, 0x790E2132u, 0x67C49FC7u, 0x3FB1A70Cu, 0x217B19F9u,
    0x0224DAE6u, 0x1CEE6413u, 0xB2CEAB70u, 0xAC041585u, 0x8F5BD69Au, 0x9191686Fu,
    0xC9E450A4u, 0xD72EEE51u, 0xF4712D4Eu, 0xEABB93BBu, 0xBA5DC0EBu, 0xA4977E1Eu,
    0x87C8BD01u, 0x990203F4u, 0xC1773B3Fu, 0xDFBD85CAu, 0xFCE246D5u, 0xE228F820u,
    0x4C083743u, 0x52C289B6u, 0x719D4AA9u, 0x6F57F45Cu, 0x3722CC97u, 0x29E87262u,
    0x0AB7B17Du, 0x147D0F88u, 0xAB7B17DDu, 0xB5B1A928u, 0x96EE6A37u, 0x8824D4C2u,
    0xD051EC09u, 0xCE9B52FCu, 0xEDC491E3u, 0xF30E2F16u, 0x5D2EE075u, 0x43E45E80u,
    0x60BB9D9Fu, 0x7E71236Au, 0x26041BA1u, 0x38CEA554u, 0x1B91664Bu, 0x055BD8BEu,
    0x55BD8BEEu, 0x4B77351Bu, 0x6828F604u, 0x76E248F1u, 0x2E97703Au, 0x305DCECFu,
    0x13020DD0u, 0x0DC8B325u, 0xA3E87C46u, 0xBD22C2B3u, 0x9E7D01ACu, 0x80B7BF59u,
    0xD8C28792u, 0xC6083967u, 0xE557FA78u, 0xFB9D448Du,
};
inline uint32_t crcTicketTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTableDense: reflected CRC table for polynomial 0x1CF0EAF1.
static const uint32_t kProbeTableDense[256] = {
    0x00000000u, 0x1E0C5C29u, 0x05F96DB1u, 0x1BF53198u, 0x0BF2DB62u, 0x15FE874Bu,
    0x0E0BB6D3u, 0x1007EAFAu, 0x17E5B6C4u, 0x09E9EAEDu, 0x121CDB75u, 0x0C10875Cu,
    0x1C176DA6u, 0x021B318Fu, 0x19EE0017u, 0x07E25C3Eu, 0x162AB86Bu, 0x0826E442u,
    0x13D3D5DAu, 0x0DDF89F3u, 0x1DD86309u, 0x03D43F20u, 0x18210EB8u, 0x062D5291u,
    0x01CF0EAFu, 0x1FC35286u, 0x0436631Eu, 0x1A3A3F37u, 0x0A3DD5CDu, 0x143189E4u,
    0x0FC4B87Cu, 0x11C8E455u, 0x15B4A535u, 0x0BB8F91Cu, 0x104DC884u, 0x0E4194ADu,
    0x1E467E57u, 0x004A227Eu, 0x1BBF13E6u, 0x05B34FCFu, 0x025113F1u, 0x1C5D4FD8u,
    0x07A87E40u, 0x19A42269u, 0x09A3C893u, 0x17AF94BAu, 0x0C5AA522u, 0x1256F90Bu,
    0x039E1D5Eu, 0x1D924177u, 0x066770EFu, 0x186B2CC6u, 0x086CC63Cu, 0x16609A15u,
    0x0D95AB8Du, 0x1399F7A4u, 0x147BAB9Au, 0x0A77F7B3u, 0x1182C62Bu, 0x0F8E9A02u,
    0x1F8970F8u, 0x01852CD1u, 0x1A701D49u, 0x047C4160u, 0x12889F89u, 0x0C84C3A0u,
    0x1771F238u, 0x097DAE11u, 0x197A44EBu, 0x077618C2u, 0x1C83295Au, 0x028F7573u,
    0x056D294Du, 0x1B617564u, 0x009444FCu, 0x1E9818D5u, 0x0E9FF22Fu, 0x1093AE06u,
    0x0B669F9Eu, 0x156AC3B7u, 0x04A227E2u, 0x1AAE7BCBu, 0x015B4A53u, 0x1F57167Au,
    0x0F50FC80u, 0x115CA0A9u, 0x0AA99131u, 0x14A5CD18u, 0x13479126u, 0x0D4BCD0Fu,
    0x16BEFC97u, 0x08B2A0BEu, 0x18B54A44u, 0x06B9166Du, 0x1D4C27F5u, 0x03407BDCu,
    0x073C3ABCu, 0x19306695u, 0x02C5570Du, 0x1CC90B24u, 0x0CCEE1DEu, 0x12C2BDF7u,
    0x09378C6Fu, 0x173BD046u, 0x10D98C78u, 0x0ED5D051u, 0x1520E1C9u, 0x0B2CBDE0u,
    0x1B2B571Au, 0x05270B33u, 0x1ED23AABu, 0x00DE6682u, 0x111682D7u, 0x0F1ADEFEu,
    0x14EFEF66u, 0x0AE3B34Fu, 0x1AE459B5u, 0x04E8059Cu, 0x1F1D3404u, 0x0111682Du,
    0x06F33413u, 0x18FF683Au, 0x030A59A2u, 0x1D06058Bu, 0x0D01EF71u, 0x130DB358u,
    0x08F882C0u, 0x16F4DEE9u, 0x1CF0EAF1u, 0x02FCB6D8u, 0x19098740u, 0x0705DB69u,
    0x17023193u, 0x090E6DBAu, 0x12FB5C22u, 0x0CF7000Bu, 0x0B155C35u, 0x1519001Cu,
    0x0EEC3184u, 0x10E06DADu, 0x00E78757u, 0x1EEBDB7Eu, 0x051EEAE6u, 0x1B12B6CFu,
    0x0ADA529Au, 0x14D60EB3u, 0x0F233F2Bu, 0x112F6302u, 0x012889F8u, 0x1F24D5D1u,
    0x04D1E449u, 0x1ADDB860u, 0x1D3FE45Eu, 0x0333B877u, 0x18C689EFu, 0x06CAD5C6u,
    0x16CD3F3Cu, 0x08C16315u, 0x1334528Du, 0x0D380EA4u, 0x09444FC4u, 0x174813EDu,
    0x0CBD2275u, 0x12B17E5Cu, 0x02B694A6u, 0x1CBAC88Fu, 0x074FF917u, 0x1943A53Eu,
    0x1EA1F900u, 0x00ADA529u, 0x1B5894B1u, 0x0554C898u, 0x15532262u, 0x0B5F7E4Bu,
    0x10AA4FD3u, 0x0EA613FAu, 0x1F6EF7AFu, 0x0162AB86u, 0x1A979A1Eu, 0x049BC637u,
    0x149C2CCDu, 0x0A9070E4u, 0x1165417Cu, 0x0F691D55u, 0x088B416Bu, 0x16871D42u,
    0x0D722CDAu, 0x137E70F3u, 0x03799A09u, 0x1D75C620u, 0x0680F7B8u, 0x188CAB91u,
    0x0E787578u, 0x10742951u, 0x0B8118C9u, 0x158D44E0u, 0x058AAE1Au, 0x1B86F233u,
    0x0073C3ABu, 0x1E7F9F82u, 0x199DC3BCu, 0x07919F95u, 0x1C64AE0Du, 0x0268F224u,
    0x126F18DEu, 0x0C6344F7u, 0x1796756Fu, 0x099A2946u, 0x1852CD13u, 0x065E913Au,
    0x1DABA0A2u, 0x03A7FC8Bu, 0x13A01671u, 0x0DAC4A58u, 0x16597BC0u, 0x085527E9u,
    0x0FB77BD7u, 0x11BB27FEu, 0x0A4E1666u, 0x14424A4Fu, 0x0445A0B5u, 0x1A49FC9Cu,
    0x01BCCD04u, 0x1FB0912Du, 0x1BCCD04Du, 0x05C08C64u, 0x1E35BDFCu, 0x0039E1D5u,
    0x103E0B2Fu, 0x0E325706u, 0x15C7669Eu, 0x0BCB3AB7u, 0x0C296689u, 0x12253AA0u,
    0x09D00B38u, 0x17DC5711u, 0x07DBBDEBu, 0x19D7E1C2u, 0x0222D05Au, 0x1C2E8C73u,
    0x0DE66826u, 0x13EA340Fu, 0x081F0597u, 0x161359BEu, 0x0614B344u, 0x1818EF6Du,
    0x03EDDEF5u, 0x1DE182DCu, 0x1A03DEE2u, 0x040F82CBu, 0x1FFAB353u, 0x01F6EF7Au,
    0x11F10580u, 0x0FFD59A9u, 0x14086831u, 0x0A043418u,
};
inline uint32_t crcProbeTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaTableDense: reflected CRC table for polynomial 0x670A6FC1.
static const uint32_t kReplicaTableDense[256] = {
    0x00000000u, 0x22BC290Au, 0x45785214u, 0x67C47B1Eu, 0x44E47BABu, 0x665852A1u,
    0x019C29BFu, 0x232000B5u, 0x47DC28D5u, 0x656001DFu, 0x02A47AC1u, 0x201853CBu,
    0x0338537Eu, 0x21847A74u, 0x4640016Au, 0x64FC2860u, 0x41AC8E29u, 0x6310A723u,
    0x04D4DC3Du, 0x2668F537u, 0x0548F582u, 0x27F4DC88u, 0x4030A796u, 0x628C8E9Cu,
    0x0670A6FCu, 0x24CC8FF6u, 0x4308F4E8u, 0x61B4DDE2u, 0x4294DD57u, 0x6028F45Du,
    0x07EC8F43u, 0x2550A649u, 0x4D4DC3D1u, 0x6FF1EADBu, 0x083591C5u, 0x2A89B8CFu,
    0x09A9B87Au, 0x2B159170u, 0x4CD1EA6Eu, 0x6E6DC364u, 0x0A91EB04u, 0x282DC20Eu,
    0x4FE9B910u, 0x6D55901Au, 0x4E7590AFu, 0x6CC9B9A5u, 0x0B0DC2BBu, 0x29B1EBB1u,
    0x0CE14DF8u, 0x2E5D64F2u, 0x49991FECu, 0x6B2536E6u, 0x48053653u, 0x6AB91F59u,
    0x0D7D6447u, 0x2FC14D4Du, 0x4B3D652Du, 0x69814C27u, 0x0E453739u, 0x2CF91E33u,
    0x0FD91E86u, 0x2D65378Cu, 0x4AA14C92u, 0x681D6598u, 0x548F5821u, 0x7633712Bu,
    0x11F70A35u, 0x334B233Fu, 0x106B238Au, 0x32D70A80u, 0x5513719Eu, 0x77AF5894u,
    0x135370F4u, 0x31EF59FEu, 0x562B22E0u, 0x74970BEAu, 0x57B70B5Fu, 0x750B2255u,
    0x12CF594Bu, 0x30737041u, 0x1523D608u, 0x379FFF02u, 0x505B841Cu, 0x72E7AD16u,
    0x51C7ADA3u, 0x737B84A9u, 0x14BFFFB7u, 0x3603D6BDu, 0x52FFFEDDu, 0x7043D7D7u,
    0x1787ACC9u, 0x353B85C3u, 0x161B8576u, 0x34A7AC7Cu, 0x5363D762u, 0x71DFFE68u,
    0x19C29BF0u, 0x3B7EB2FAu, 0x5CBAC9E4u, 0x7E06E0EEu, 0x5D26E05Bu, 0x7F9AC951u,
    0x185EB24Fu, 0x3AE29B45u, 0x5E1EB325u, 0x7CA29A2Fu, 0x1B66E131u, 0x39DAC83Bu,
    0x1AFAC88Eu, 0x3846E184u, 0x5F829A9Au, 0x7D3EB390u, 0x586E15D9u, 0x7AD23CD3u,
    0x1D1647CDu, 0x3FAA6EC7u, 0x1C8A6E72u, 0x3E364778u, 0x59F23C66u, 0x7B4E156Cu,
    0x1FB23D0Cu, 0x3D0E1406u, 0x5ACA6F18u, 0x78764612u, 0x5B5646A7u, 0x79EA6FADu,
    0x1E2E14B3u, 0x3C923DB9u, 0x670A6FC1u, 0x45B646CBu, 0x22723DD5u, 0x00CE14DFu,
    0x23EE146Au, 0x01523D60u, 0x6696467Eu, 0x442A6F74u, 0x20D64714u, 0x026A6E1Eu,
    0x65AE1500u, 0x47123C0Au, 0x64323CBFu, 0x468E15B5u, 0x214A6EABu, 0x03F647A1u,
    0x26A6E1E8u, 0x041AC8E2u, 0x63DEB3FCu, 0x41629AF6u, 0x62429A43u, 0x40FEB349u,
    0x273AC857u, 0x0586E15Du, 0x617AC93Du, 0x43C6E037u, 0x24029B29u, 0x06BEB223u,
    0x259EB296u, 0x07229B9Cu, 0x60E6E082u, 0x425AC988u, 0x2A47AC10u, 0x08FB851Au,
    0x6F3FFE04u, 0x4D83D70Eu, 0x6EA3D7BBu, 0x4C1FFEB1u, 0x2BDB85AFu, 0x0967ACA5u,
    0x6D9B84C5u, 0x4F27ADCFu, 0x28E3D6D1u, 0x0A5FFFDBu, 0x297FFF6Eu, 0x0BC3D664u,
    0x6C07AD7Au, 0x4EBB8470u, 0x6BEB2239u, 0x49570B33u, 0x2E93702Du, 0x0C2F5927u,
    0x2F0F5992u, 0x0DB37098u, 0x6A770B86u, 0x48CB228Cu, 0x2C370AECu, 0x0E8B23E6u,
    0x694F58F8u, 0x4BF371F2u, 0x68D37147u, 0x4A6F584Du, 0x2DAB2353u, 0x0F170A59u,
    0x338537E0u, 0x11391EEAu, 0x76FD65F4u, 0x54414CFEu, 0x77614C4Bu, 0x55DD6541u,
    0x32191E5Fu, 0x10A53755u, 0x74591F35u, 0x56E5363Fu, 0x31214D21u, 0x139D642Bu,
    0x30BD649Eu, 0x12014D94u, 0x75C5368Au, 0x57791F80u, 0x7229B9C9u, 0x509590C3u,
    0x3751EBDDu, 0x15EDC2D7u, 0x36CDC262u, 0x1471EB68u, 0x73B59076u, 0x5109B97Cu,
    0x35F5911Cu, 0x1749B816u, 0x708DC308u, 0x5231EA02u, 0x7111EAB7u, 0x53ADC3BDu,
    0x3469B8A3u, 0x16D591A9u, 0x7EC8F431u, 0x5C74DD3Bu, 0x3BB0A625u, 0x190C8F2Fu,
    0x3A2C8F9Au, 0x1890A690u, 0x7F54DD8Eu, 0x5DE8F484u, 0x3914DCE4u, 0x1BA8F5EEu,
    0x7C6C8EF0u, 0x5ED0A7FAu, 0x7DF0A74Fu, 0x5F4C8E45u, 0x3888F55Bu, 0x1A34DC51u,
    0x3F647A18u, 0x1DD85312u, 0x7A1C280Cu, 0x58A00106u, 0x7B8001B3u, 0x593C28B9u,
    0x3EF853A7u, 0x1C447AADu, 0x78B852CDu, 0x5A047BC7u, 0x3DC000D9u, 0x1F7C29D3u,
    0x3C5C2966u, 0x1EE0006Cu, 0x79247B72u, 0x5B985278u,
};
inline uint32_t crcReplicaTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketCacheFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TicketCacheFast {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class TokenState : uint16_t {
    Lost = 0,
    Reliable = 2,
    Acked = 3,
    Visible = 4,
    Kinematic = 8,
    Dirty = 10,
    Static = 6,
    Corrected = 7,
    Sleeping = 16,
    Draining = 9,
    Looping = 11,
    Retired = 12,
    Ready = 13,
    Ducked = 52,
    Shared = 56,
    Pending = 15,
    OneShot = 17,
    Evicted = 18,
    Occluded = 19,
    Clean = 38,
    Predicted = 20,
    Sequenced = 42,
    Active = 88,
    Duplicate = 23,
    Closed = 24,
    Culled = 25,
    Dynamic = 26,
    Resolved = 27,
    Interpolated = 57,
    Unique = 116,
    Open = 120
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Lost: return "Lost";
        case TokenState::Reliable: return "Reliable";
        case TokenState::Acked: return "Acked";
        case TokenState::Visible: return "Visible";
        case TokenState::Kinematic: return "Kinematic";
        case TokenState::Dirty: return "Dirty";
        case TokenState::Static: return "Static";
        case TokenState::Corrected: return "Corrected";
        case TokenState::Sleeping: return "Sleeping";
        case TokenState::Draining: return "Draining";
        case TokenState::Looping: return "Looping";
        case TokenState::Retired: return "Retired";
        case TokenState::Ready: return "Ready";
        case TokenState::Ducked: return "Ducked";
        case TokenState::Shared: return "Shared";
        case TokenState::Pending: return "Pending";
        case TokenState::OneShot: return "OneShot";
        case TokenState::Evicted: return "Evicted";
        case TokenState::Occluded: return "Occluded";
        case TokenState::Clean: return "Clean";
        case TokenState::Predicted: return "Predicted";
        case TokenState::Sequenced: return "Sequenced";
        case TokenState::Active: return "Active";
        case TokenState::Duplicate: return "Duplicate";
        case TokenState::Closed: return "Closed";
        case TokenState::Culled: return "Culled";
        case TokenState::Dynamic: return "Dynamic";
        case TokenState::Resolved: return "Resolved";
        case TokenState::Interpolated: return "Interpolated";
        case TokenState::Unique: return "Unique";
        case TokenState::Open: return "Open";
    }
    return "?";
}

// BucketTable: reflected CRC table for polynomial 0x6E2FEF7F.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x0164E063u, 0x02C9C0C6u, 0x03AD20A5u, 0x0593818Cu, 0x04F761EFu,
    0x075A414Au, 0x063EA129u, 0x0B270318u, 0x0A43E37Bu, 0x09EEC3DEu, 0x088A23BDu,
    0x0EB48294u, 0x0FD062F7u, 0x0C7D4252u, 0x0D19A231u, 0x164E0630u, 0x172AE653u,
    0x1487C6F6u, 0x15E32695u, 0x13DD87BCu, 0x12B967DFu, 0x1114477Au, 0x1070A719u,
    0x1D690528u, 0x1C0DE54Bu, 0x1FA0C5EEu, 0x1EC4258Du, 0x18FA84A4u, 0x199E64C7u,
    0x1A334462u, 0x1B57A401u, 0x2C9C0C60u, 0x2DF8EC03u, 0x2E55CCA6u, 0x2F312CC5u,
    0x290F8DECu, 0x286B6D8Fu, 0x2BC64D2Au, 0x2AA2AD49u, 0x27BB0F78u, 0x26DFEF1Bu,
    0x2572CFBEu, 0x24162FDDu, 0x22288EF4u, 0x234C6E97u, 0x20E14E32u, 0x2185AE51u,
    0x3AD20A50u, 0x3BB6EA33u, 0x381BCA96u, 0x397F2AF5u, 0x3F418BDCu, 0x3E256BBFu,
    0x3D884B1Au, 0x3CECAB79u, 0x31F50948u, 0x3091E92Bu, 0x333CC98Eu, 0x325829EDu,
    0x346688C4u, 0x350268A7u, 0x36AF4802u, 0x37CBA861u, 0x593818C0u, 0x585CF8A3u,
    0x5BF1D806u, 0x5A953865u, 0x5CAB994Cu, 0x5DCF792Fu, 0x5E62598Au, 0x5F06B9E9u,
    0x521F1BD8u, 0x537BFBBBu, 0x50D6DB1Eu, 0x51B23B7Du, 0x578C9A54u, 0x56E87A37u,
    0x55455A92u, 0x5421BAF1u, 0x4F761EF0u, 0x4E12FE93u, 0x4DBFDE36u, 0x4CDB3E55u,
    0x4AE59F7Cu, 0x4B817F1Fu, 0x482C5FBAu, 0x4948BFD9u, 0x44511DE8u, 0x4535FD8Bu,
    0x4698DD2Eu, 0x47FC3D4Du, 0x41C29C64u, 0x40A67C07u, 0x430B5CA2u, 0x426FBCC1u,
    0x75A414A0u, 0x74C0F4C3u, 0x776DD466u, 0x76093405u, 0x7037952Cu, 0x7153754Fu,
    0x72FE55EAu, 0x739AB589u, 0x7E8317B8u, 0x7FE7F7DBu, 0x7C4AD77Eu, 0x7D2E371Du,
    0x7B109634u, 0x7A747657u, 0x79D956F2u, 0x78BDB691u, 0x63EA1290u, 0x628EF2F3u,
    0x6123D256u, 0x60473235u, 0x6679931Cu, 0x671D737Fu, 0x64B053DAu, 0x65D4B3B9u,
    0x68CD1188u, 0x69A9F1EBu, 0x6A04D14Eu, 0x6B60312Du, 0x6D5E9004u, 0x6C3A7067u,
    0x6F9750C2u, 0x6EF3B0A1u, 0x6E2FEF7Fu, 0x6F4B0F1Cu, 0x6CE62FB9u, 0x6D82CFDAu,
    0x6BBC6EF3u, 0x6AD88E90u, 0x6975AE35u, 0x68114E56u, 0x6508EC67u, 0x646C0C04u,
    0x67C12CA1u, 0x66A5CCC2u, 0x609B6DEBu, 0x61FF8D88u, 0x6252AD2Du, 0x63364D4Eu,
    0x7861E94Fu, 0x7905092Cu, 0x7AA82989u, 0x7BCCC9EAu, 0x7DF268C3u, 0x7C9688A0u,
    0x7F3BA805u, 0x7E5F4866u, 0x7346EA57u, 0x72220A34u, 0x718F2A91u, 0x70EBCAF2u,
    0x76D56BDBu, 0x77B18BB8u, 0x741CAB1Du, 0x75784B7Eu, 0x42B3E31Fu, 0x43D7037Cu,
    0x407A23D9u, 0x411EC3BAu, 0x47206293u, 0x464482F0u, 0x45E9A255u, 0x448D4236u,
    0x4994E007u, 0x48F00064u, 0x4B5D20C1u, 0x4A39C0A2u, 0x4C07618Bu, 0x4D6381E8u,
    0x4ECEA14Du, 0x4FAA412Eu, 0x54FDE52Fu, 0x5599054Cu, 0x563425E9u, 0x5750C58Au,
    0x516E64A3u, 0x500A84C0u, 0x53A7A465u, 0x52C34406u, 0x5FDAE637u, 0x5EBE0654u,
    0x5D1326F1u, 0x5C77C692u, 0x5A4967BBu, 0x5B2D87D8u, 0x5880A77Du, 0x59E4471Eu,
    0x3717F7BFu, 0x367317DCu, 0x35DE3779u, 0x34BAD71Au, 0x32847633u, 0x33E09650u,
    0x304DB6F5u, 0x31295696u, 0x3C30F4A7u, 0x3D5414C4u, 0x3EF93461u, 0x3F9DD402u,
    0x39A3752Bu, 0x38C79548u, 0x3B6AB5EDu, 0x3A0E558Eu, 0x2159F18Fu, 0x203D11ECu,
    0x23903149u, 0x22F4D12Au, 0x24CA7003u, 0x25AE9060u, 0x2603B0C5u, 0x276750A6u,
    0x2A7EF297u, 0x2B1A12F4u, 0x28B73251u, 0x29D3D232u, 0x2FED731Bu, 0x2E899378u,
    0x2D24B3DDu, 0x2C4053BEu, 0x1B8BFBDFu, 0x1AEF1BBCu, 0x19423B19u, 0x1826DB7Au,
    0x1E187A53u, 0x1F7C9A30u, 0x1CD1BA95u, 0x1DB55AF6u, 0x10ACF8C7u, 0x11C818A4u,
    0x12653801u, 0x1301D862u, 0x153F794Bu, 0x145B9928u, 0x17F6B98Du, 0x169259EEu,
    0x0DC5FDEFu, 0x0CA11D8Cu, 0x0F0C3D29u, 0x0E68DD4Au, 0x08567C63u, 0x09329C00u,
    0x0A9FBCA5u, 0x0BFB5CC6u, 0x06E2FEF7u, 0x07861E94u, 0x042B3E31u, 0x054FDE52u,
    0x03717F7Bu, 0x02159F18u, 0x01B8BFBDu, 0x00DC5FDEu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
