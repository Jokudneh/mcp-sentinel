// include/ath/audio/socket_reader_0049.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <utility>
#include <cstddef>
#include <cmath>
#include <condition_variable>
#include "ath/net/tile_queue_0c30.h"
#include "ath/ui/ticket_list_0704.h"

namespace ath::audio {

static constexpr const char* kBuild_0049 = "41.30-beta";

// TokenMixerShared: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerShared {
public:
    void add(const VoiceTokenMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerShared> voices_;
};

// PacketMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoicePacketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixer {
public:
    void add(const VoicePacketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

enum class LaneMode : uint16_t {
    Unreliable = 0,
    Duplicate = 2,
    Draining = 3,
    Ducked = 4,
    Active = 5,
    Muted = 10,
    None = 12,
    Staged = 14,
    Awake = 8,
    Dynamic = 36,
    Pending = 20,
    Faded = 44,
    Authoritative = 13,
    Visible = 15,
    Late = 28,
    Lost = 16,
    Idle = 32,
    Reliable = 17,
    Sensor = 72,
    Shared = 19,
    Occluded = 40
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Unreliable: return "Unreliable";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Draining: return "Draining";
        case LaneMode::Ducked: return "Ducked";
        case LaneMode::Active: return "Active";
        case LaneMode::Muted: return "Muted";
        case LaneMode::None: return "None";
        case LaneMode::Staged: return "Staged";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Dynamic: return "Dynamic";
        case LaneMode::Pending: return "Pending";
        case LaneMode::Faded: return "Faded";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Visible: return "Visible";
        case LaneMode::Late: return "Late";
        case LaneMode::Lost: return "Lost";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Shared: return "Shared";
        case LaneMode::Occluded: return "Occluded";
    }
    return "?";
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FrameWindow {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceVecLocal: 3-component vector helpers.
struct FenceVecLocal { float x, y, z; };
inline FenceVecLocal operator+(FenceVecLocal a, FenceVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecLocal operator-(FenceVecLocal a, FenceVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecLocal operator*(FenceVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecLocal a, FenceVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecLocal cross(FenceVecLocal a, FenceVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecLocal a) { return std::sqrt(dot(a, a)); }
inline FenceVecLocal normalize(FenceVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecLocal{0, 0, 0}; }
inline FenceVecLocal lerp(FenceVecLocal a, FenceVecLocal b, float t) { return a + (b - a) * t; }

// CursorMixerDense: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceCursorMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixerDense {
public:
    void add(const VoiceCursorMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixerDense> voices_;
};

// TicketMixerDense: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTicketMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TicketMixerDense {
public:
    void add(const VoiceTicketMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTicketMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixerDense> voices_;
};

// CellTable: reflected CRC table for polynomial 0x22998083.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x3560BDD9u, 0x2FF27AB5u, 0x1A92C76Cu, 0x1AD7F46Du, 0x2FB749B4u,
    0x35258ED8u, 0x00453301u, 0x35AFE8DAu, 0x00CF5503u, 0x1A5D926Fu, 0x2F3D2FB6u,
    0x2F781CB7u, 0x1A18A16Eu, 0x008A6602u, 0x35EADBDBu, 0x2E6CD0B3u, 0x1B0C6D6Au,
    0x019EAA06u, 0x34FE17DFu, 0x34BB24DEu, 0x01DB9907u, 0x1B495E6Bu, 0x2E29E3B2u,
    0x1BC33869u, 0x2EA385B0u, 0x343142DCu, 0x0151FF05u, 0x0114CC04u, 0x347471DDu,
    0x2EE6B6B1u, 0x1B860B68u, 0x19EAA061u, 0x2C8A1DB8u, 0x3618DAD4u, 0x0378670Du,
    0x033D540Cu, 0x365DE9D5u, 0x2CCF2EB9u, 0x19AF9360u, 0x2C4548BBu, 0x1925F562u,
    0x03B7320Eu, 0x36D78FD7u, 0x3692BCD6u, 0x03F2010Fu, 0x1960C663u, 0x2C007BBAu,
    0x378670D2u, 0x02E6CD0Bu, 0x18740A67u, 0x2D14B7BEu, 0x2D5184BFu, 0x18313966u,
    0x02A3FE0Au, 0x37C343D3u, 0x02299808u, 0x374925D1u, 0x2DDBE2BDu, 0x18BB5F64u,
    0x18FE6C65u, 0x2D9ED1BCu, 0x370C16D0u, 0x026CAB09u, 0x33D540C2u, 0x06B5FD1Bu,
    0x1C273A77u, 0x294787AEu, 0x2902B4AFu, 0x1C620976u, 0x06F0CE1Au, 0x339073C3u,
    0x067AA818u, 0x331A15C1u, 0x2988D2ADu, 0x1CE86F74u, 0x1CAD5C75u, 0x29CDE1ACu,
    0x335F26C0u, 0x063F9B19u, 0x1DB99071u, 0x28D92DA8u, 0x324BEAC4u, 0x072B571Du,
    0x076E641Cu, 0x320ED9C5u, 0x289C1EA9u, 0x1DFCA370u, 0x281678ABu, 0x1D76C572u,
    0x07E4021Eu, 0x3284BFC7u, 0x32C18CC6u, 0x07A1311Fu, 0x1D33F673u, 0x28534BAAu,
    0x2A3FE0A3u, 0x1F5F5D7Au, 0x05CD9A16u, 0x30AD27CFu, 0x30E814CEu, 0x0588A917u,
    0x1F1A6E7Bu, 0x2A7AD3A2u, 0x1F900879u, 0x2AF0B5A0u, 0x306272CCu, 0x0502CF15u,
    0x0547FC14u, 0x302741CDu, 0x2AB586A1u, 0x1FD53B78u, 0x04533010u, 0x31338DC9u,
    0x2BA14AA5u, 0x1EC1F77Cu, 0x1E84C47Du, 0x2BE479A4u, 0x3176BEC8u, 0x04160311u,
    0x31FCD8CAu, 0x049C6513u, 0x1E0EA27Fu, 0x2B6E1FA6u, 0x2B2B2CA7u, 0x1E4B917Eu,
    0x04D95612u, 0x31B9EBCBu, 0x22998083u, 0x17F93D5Au, 0x0D6BFA36u, 0x380B47EFu,
    0x384E74EEu, 0x0D2EC937u, 0x17BC0E5Bu, 0x22DCB382u, 0x17366859u, 0x2256D580u,
    0x38C412ECu, 0x0DA4AF35u, 0x0DE19C34u, 0x388121EDu, 0x2213E681u, 0x17735B58u,
    0x0CF55030u, 0x3995EDE9u, 0x23072A85u, 0x1667975Cu, 0x1622A45Du, 0x23421984u,
    0x39D0DEE8u, 0x0CB06331u, 0x395AB8EAu, 0x0C3A0533u, 0x16A8C25Fu, 0x23C87F86u,
    0x238D4C87u, 0x16EDF15Eu, 0x0C7F3632u, 0x391F8BEBu, 0x3B7320E2u, 0x0E139D3Bu,
    0x14815A57u, 0x21E1E78Eu, 0x21A4D48Fu, 0x14C46956u, 0x0E56AE3Au, 0x3B3613E3u,
    0x0EDCC838u, 0x3BBC75E1u, 0x212EB28Du, 0x144E0F54u, 0x140B3C55u, 0x216B818Cu,
    0x3BF946E0u, 0x0E99FB39u, 0x151FF051u, 0x207F4D88u, 0x3AED8AE4u, 0x0F8D373Du,
    0x0FC8043Cu, 0x3AA8B9E5u, 0x203A7E89u, 0x155AC350u, 0x20B0188Bu, 0x15D0A552u,
    0x0F42623Eu, 0x3A22DFE7u, 0x3A67ECE6u, 0x0F07513Fu, 0x15959653u, 0x20F52B8Au,
    0x114CC041u, 0x242C7D98u, 0x3EBEBAF4u, 0x0BDE072Du, 0x0B9B342Cu, 0x3EFB89F5u,
    0x24694E99u, 0x1109F340u, 0x24E3289Bu, 0x11839542u, 0x0B11522Eu, 0x3E71EFF7u,
    0x3E34DCF6u, 0x0B54612Fu, 0x11C6A643u, 0x24A61B9Au, 0x3F2010F2u, 0x0A40AD2Bu,
    0x10D26A47u, 0x25B2D79Eu, 0x25F7E49Fu, 0x10975946u, 0x0A059E2Au, 0x3F6523F3u,
    0x0A8FF828u, 0x3FEF45F1u, 0x257D829Du, 0x101D3F44u, 0x10580C45u, 0x2538B19Cu,
    0x3FAA76F0u, 0x0ACACB29u, 0x08A66020u, 0x3DC6DDF9u, 0x27541A95u, 0x1234A74Cu,
    0x1271944Du, 0x27112994u, 0x3D83EEF8u, 0x08E35321u, 0x3D0988FAu, 0x08693523u,
    0x12FBF24Fu, 0x279B4F96u, 0x27DE7C97u, 0x12BEC14Eu, 0x082C0622u, 0x3D4CBBFBu,
    0x26CAB093u, 0x13AA0D4Au, 0x0938CA26u, 0x3C5877FFu, 0x3C1D44FEu, 0x097DF927u,
    0x13EF3E4Bu, 0x268F8392u, 0x13655849u, 0x2605E590u, 0x3C9722FCu, 0x09F79F25u,
    0x09B2AC24u, 0x3CD211FDu, 0x2640D691u, 0x13206B48u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class NodeState : uint16_t {
    Unique = 0,
    Resident = 1,
    Kinematic = 2,
    Stalled = 6,
    Evicted = 4,
    Active = 5,
    Looping = 7,
    Staged = 8,
    Clean = 9,
    Trigger = 10,
    Predicted = 20,
    OneShot = 11,
    Locked = 48,
    Acked = 52,
    Static = 14,
    Open = 15,
    Authoritative = 16,
    Closed = 17
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Unique: return "Unique";
        case NodeState::Resident: return "Resident";
        case NodeState::Kinematic: return "Kinematic";
        case NodeState::Stalled: return "Stalled";
        case NodeState::Evicted: return "Evicted";
        case NodeState::Active: return "Active";
        case NodeState::Looping: return "Looping";
        case NodeState::Staged: return "Staged";
        case NodeState::Clean: return "Clean";
        case NodeState::Trigger: return "Trigger";
        case NodeState::Predicted: return "Predicted";
        case NodeState::OneShot: return "OneShot";
        case NodeState::Locked: return "Locked";
        case NodeState::Acked: return "Acked";
        case NodeState::Static: return "Static";
        case NodeState::Open: return "Open";
        case NodeState::Authoritative: return "Authoritative";
        case NodeState::Closed: return "Closed";
    }
    return "?";
}

// FenceMixerLocal: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerLocal {
public:
    void add(const VoiceFenceMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerLocal> voices_;
};

// ChannelTableDense: reflected CRC table for polynomial 0x0B615F91.
static const uint32_t kChannelTableDense[256] = {
    0x00000000u, 0x040ADCFEu, 0x0815B9FCu, 0x0C1F6502u, 0x06E9CCDBu, 0x02E31025u,
    0x0EFC7527u, 0x0AF6A9D9u, 0x0DD399B6u, 0x09D94548u, 0x05C6204Au, 0x01CCFCB4u,
    0x0B3A556Du, 0x0F308993u, 0x032FEC91u, 0x0725306Fu, 0x0D658C4Fu, 0x096F50B1u,
    0x057035B3u, 0x017AE94Du, 0x0B8C4094u, 0x0F869C6Au, 0x0399F968u, 0x07932596u,
    0x00B615F9u, 0x04BCC907u, 0x08A3AC05u, 0x0CA970FBu, 0x065FD922u, 0x025505DCu,
    0x0E4A60DEu, 0x0A40BC20u, 0x0C09A7BDu, 0x08037B43u, 0x041C1E41u, 0x0016C2BFu,
    0x0AE06B66u, 0x0EEAB798u, 0x02F5D29Au, 0x06FF0E64u, 0x01DA3E0Bu, 0x05D0E2F5u,
    0x09CF87F7u, 0x0DC55B09u, 0x0733F2D0u, 0x03392E2Eu, 0x0F264B2Cu, 0x0B2C97D2u,
    0x016C2BF2u, 0x0566F70Cu, 0x0979920Eu, 0x0D734EF0u, 0x0785E729u, 0x038F3BD7u,
    0x0F905ED5u, 0x0B9A822Bu, 0x0CBFB244u, 0x08B56EBAu, 0x04AA0BB8u, 0x00A0D746u,
    0x0A567E9Fu, 0x0E5CA261u, 0x0243C763u, 0x06491B9Du, 0x0ED1F059u, 0x0ADB2CA7u,
    0x06C449A5u, 0x02CE955Bu, 0x08383C82u, 0x0C32E07Cu, 0x002D857Eu, 0x04275980u,
    0x030269EFu, 0x0708B511u, 0x0B17D013u, 0x0F1D0CEDu, 0x05EBA534u, 0x01E179CAu,
    0x0DFE1CC8u, 0x09F4C036u, 0x03B47C16u, 0x07BEA0E8u, 0x0BA1C5EAu, 0x0FAB1914u,
    0x055DB0CDu, 0x01576C33u, 0x0D480931u, 0x0942D5CFu, 0x0E67E5A0u, 0x0A6D395Eu,
    0x06725C5Cu, 0x027880A2u, 0x088E297Bu, 0x0C84F585u, 0x009B9087u, 0x04914C79u,
    0x02D857E4u, 0x06D28B1Au, 0x0ACDEE18u, 0x0EC732E6u, 0x04319B3Fu, 0x003B47C1u,
    0x0C2422C3u, 0x082EFE3Du, 0x0F0BCE52u, 0x0B0112ACu, 0x071E77AEu, 0x0314AB50u,
    0x09E20289u, 0x0DE8DE77u, 0x01F7BB75u, 0x05FD678Bu, 0x0FBDDBABu, 0x0BB70755u,
    0x07A86257u, 0x03A2BEA9u, 0x09541770u, 0x0D5ECB8Eu, 0x0141AE8Cu, 0x054B7272u,
    0x026E421Du, 0x06649EE3u, 0x0A7BFBE1u, 0x0E71271Fu, 0x04878EC6u, 0x008D5238u,
    0x0C92373Au, 0x0898EBC4u, 0x0B615F91u, 0x0F6B836Fu, 0x0374E66Du, 0x077E3A93u,
    0x0D88934Au, 0x09824FB4u, 0x059D2AB6u, 0x0197F648u, 0x06B2C627u, 0x02B81AD9u,
    0x0EA77FDBu, 0x0AADA325u, 0x005B0AFCu, 0x0451D602u, 0x084EB300u, 0x0C446FFEu,
    0x0604D3DEu, 0x020E0F20u, 0x0E116A22u, 0x0A1BB6DCu, 0x00ED1F05u, 0x04E7C3FBu,
    0x08F8A6F9u, 0x0CF27A07u, 0x0BD74A68u, 0x0FDD9696u, 0x03C2F394u, 0x07C82F6Au,
    0x0D3E86B3u, 0x09345A4Du, 0x052B3F4Fu, 0x0121E3B1u, 0x0768F82Cu, 0x036224D2u,
    0x0F7D41D0u, 0x0B779D2Eu, 0x018134F7u, 0x058BE809u, 0x09948D0Bu, 0x0D9E51F5u,
    0x0ABB619Au, 0x0EB1BD64u, 0x02AED866u, 0x06A40498u, 0x0C52AD41u, 0x085871BFu,
    0x044714BDu, 0x004DC843u, 0x0A0D7463u, 0x0E07A89Du, 0x0218CD9Fu, 0x06121161u,
    0x0CE4B8B8u, 0x08EE6446u, 0x04F10144u, 0x00FBDDBAu, 0x07DEEDD5u, 0x03D4312Bu,
    0x0FCB5429u, 0x0BC188D7u, 0x0137210Eu, 0x053DFDF0u, 0x092298F2u, 0x0D28440Cu,
    0x05B0AFC8u, 0x01BA7336u, 0x0DA51634u, 0x09AFCACAu, 0x03596313u, 0x0753BFEDu,
    0x0B4CDAEFu, 0x0F460611u, 0x0863367Eu, 0x0C69EA80u, 0x00768F82u, 0x047C537Cu,
    0x0E8AFAA5u, 0x0A80265Bu, 0x069F4359u, 0x02959FA7u, 0x08D52387u, 0x0CDFFF79u,
    0x00C09A7Bu, 0x04CA4685u, 0x0E3CEF5Cu, 0x0A3633A2u, 0x062956A0u, 0x02238A5Eu,
    0x0506BA31u, 0x010C66CFu, 0x0D1303CDu, 0x0919DF33u, 0x03EF76EAu, 0x07E5AA14u,
    0x0BFACF16u, 0x0FF013E8u, 0x09B90875u, 0x0DB3D48Bu, 0x01ACB189u, 0x05A66D77u,
    0x0F50C4AEu, 0x0B5A1850u, 0x07457D52u, 0x034FA1ACu, 0x046A91C3u, 0x00604D3Du,
    0x0C7F283Fu, 0x0875F4C1u, 0x02835D18u, 0x068981E6u, 0x0A96E4E4u, 0x0E9C381Au,
    0x04DC843Au, 0x00D658C4u, 0x0CC93DC6u, 0x08C3E138u, 0x023548E1u, 0x063F941Fu,
    0x0A20F11Du, 0x0E2A2DE3u, 0x090F1D8Cu, 0x0D05C172u, 0x011AA470u, 0x0510788Eu,
    0x0FE6D157u, 0x0BEC0DA9u, 0x07F368ABu, 0x03F9B455u,
};
inline uint32_t crcChannelTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerLite {
public:
    void add(const VoiceTokenMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerLite> voices_;
};

// AnchorCodecDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class AnchorCodecDense {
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

// ContactSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ContactSet {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketTable: reflected CRC table for polynomial 0x26B16057.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x04018B4Bu, 0x08031696u, 0x0C029DDDu, 0x10062D2Cu, 0x1407A667u,
    0x18053BBAu, 0x1C04B0F1u, 0x200C5A58u, 0x240DD113u, 0x280F4CCEu, 0x2C0EC785u,
    0x300A7774u, 0x340BFC3Fu, 0x380961E2u, 0x3C08EAA9u, 0x0D7A741Fu, 0x097BFF54u,
    0x05796289u, 0x0178E9C2u, 0x1D7C5933u, 0x197DD278u, 0x157F4FA5u, 0x117EC4EEu,
    0x2D762E47u, 0x2977A50Cu, 0x257538D1u, 0x2174B39Au, 0x3D70036Bu, 0x39718820u,
    0x357315FDu, 0x31729EB6u, 0x1AF4E83Eu, 0x1EF56375u, 0x12F7FEA8u, 0x16F675E3u,
    0x0AF2C512u, 0x0EF34E59u, 0x02F1D384u, 0x06F058CFu, 0x3AF8B266u, 0x3EF9392Du,
    0x32FBA4F0u, 0x36FA2FBBu, 0x2AFE9F4Au, 0x2EFF1401u, 0x22FD89DCu, 0x26FC0297u,
    0x178E9C21u, 0x138F176Au, 0x1F8D8AB7u, 0x1B8C01FCu, 0x0788B10Du, 0x03893A46u,
    0x0F8BA79Bu, 0x0B8A2CD0u, 0x3782C679u, 0x33834D32u, 0x3F81D0EFu, 0x3B805BA4u,
    0x2784EB55u, 0x2385601Eu, 0x2F87FDC3u, 0x2B867688u, 0x35E9D07Cu, 0x31E85B37u,
    0x3DEAC6EAu, 0x39EB4DA1u, 0x25EFFD50u, 0x21EE761Bu, 0x2DECEBC6u, 0x29ED608Du,
    0x15E58A24u, 0x11E4016Fu, 0x1DE69CB2u, 0x19E717F9u, 0x05E3A708u, 0x01E22C43u,
    0x0DE0B19Eu, 0x09E13AD5u, 0x3893A463u, 0x3C922F28u, 0x3090B2F5u, 0x349139BEu,
    0x2895894Fu, 0x2C940204u, 0x20969FD9u, 0x24971492u, 0x189FFE3Bu, 0x1C9E7570u,
    0x109CE8ADu, 0x149D63E6u, 0x0899D317u, 0x0C98585Cu, 0x009AC581u, 0x049B4ECAu,
    0x2F1D3842u, 0x2B1CB309u, 0x271E2ED4u, 0x231FA59Fu, 0x3F1B156Eu, 0x3B1A9E25u,
    0x371803F8u, 0x331988B3u, 0x0F11621Au, 0x0B10E951u, 0x0712748Cu, 0x0313FFC7u,
    0x1F174F36u, 0x1B16C47Du, 0x171459A0u, 0x1315D2EBu, 0x22674C5Du, 0x2666C716u,
    0x2A645ACBu, 0x2E65D180u, 0x32616171u, 0x3660EA3Au, 0x3A6277E7u, 0x3E63FCACu,
    0x026B1605u, 0x066A9D4Eu, 0x0A680093u, 0x0E698BD8u, 0x126D3B29u, 0x166CB062u,
    0x1A6E2DBFu, 0x1E6FA6F4u, 0x26B16057u, 0x22B0EB1Cu, 0x2EB276C1u, 0x2AB3FD8Au,
    0x36B74D7Bu, 0x32B6C630u, 0x3EB45BEDu, 0x3AB5D0A6u, 0x06BD3A0Fu, 0x02BCB144u,
    0x0EBE2C99u, 0x0ABFA7D2u, 0x16BB1723u, 0x12BA9C68u, 0x1EB801B5u, 0x1AB98AFEu,
    0x2BCB1448u, 0x2FCA9F03u, 0x23C802DEu, 0x27C98995u, 0x3BCD3964u, 0x3FCCB22Fu,
    0x33CE2FF2u, 0x37CFA4B9u, 0x0BC74E10u, 0x0FC6C55Bu, 0x03C45886u, 0x07C5D3CDu,
    0x1BC1633Cu, 0x1FC0E877u, 0x13C275AAu, 0x17C3FEE1u, 0x3C458869u, 0x38440322u,
    0x34469EFFu, 0x304715B4u, 0x2C43A545u, 0x28422E0Eu, 0x2440B3D3u, 0x20413898u,
    0x1C49D231u, 0x1848597Au, 0x144AC4A7u, 0x104B4FECu, 0x0C4FFF1Du, 0x084E7456u,
    0x044CE98Bu, 0x004D62C0u, 0x313FFC76u, 0x353E773Du, 0x393CEAE0u, 0x3D3D61ABu,
    0x2139D15Au, 0x25385A11u, 0x293AC7CCu, 0x2D3B4C87u, 0x1133A62Eu, 0x15322D65u,
    0x1930B0B8u, 0x1D313BF3u, 0x01358B02u, 0x05340049u, 0x09369D94u, 0x0D3716DFu,
    0x1358B02Bu, 0x17593B60u, 0x1B5BA6BDu, 0x1F5A2DF6u, 0x035E9D07u, 0x075F164Cu,
    0x0B5D8B91u, 0x0F5C00DAu, 0x3354EA73u, 0x37556138u, 0x3B57FCE5u, 0x3F5677AEu,
    0x2352C75Fu, 0x27534C14u, 0x2B51D1C9u, 0x2F505A82u, 0x1E22C434u, 0x1A234F7Fu,
    0x1621D2A2u, 0x122059E9u, 0x0E24E918u, 0x0A256253u, 0x0627FF8Eu, 0x022674C5u,
    0x3E2E9E6Cu, 0x3A2F1527u, 0x362D88FAu, 0x322C03B1u, 0x2E28B340u, 0x2A29380Bu,
    0x262BA5D6u, 0x222A2E9Du, 0x09AC5815u, 0x0DADD35Eu, 0x01AF4E83u, 0x05AEC5C8u,
    0x19AA7539u, 0x1DABFE72u, 0x11A963AFu, 0x15A8E8E4u, 0x29A0024Du, 0x2DA18906u,
    0x21A314DBu, 0x25A29F90u, 0x39A62F61u, 0x3DA7A42Au, 0x31A539F7u, 0x35A4B2BCu,
    0x04D62C0Au, 0x00D7A741u, 0x0CD53A9Cu, 0x08D4B1D7u, 0x14D00126u, 0x10D18A6Du,
    0x1CD317B0u, 0x18D29CFBu, 0x24DA7652u, 0x20DBFD19u, 0x2CD960C4u, 0x28D8EB8Fu,
    0x34DC5B7Eu, 0x30DDD035u, 0x3CDF4DE8u, 0x38DEC6A3u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphTableOrdered: reflected CRC table for polynomial 0xE83702CD.
static const uint32_t kGlyphTableOrdered[256] = {
    0x00000000u, 0x712A8B7Eu, 0xE25516FCu, 0x937F9D82u, 0x14C42863u, 0x65EEA31Du,
    0xF6913E9Fu, 0x87BBB5E1u, 0x298850C6u, 0x58A2DBB8u, 0xCBDD463Au, 0xBAF7CD44u,
    0x3D4C78A5u, 0x4C66F3DBu, 0xDF196E59u, 0xAE33E527u, 0x5310A18Cu, 0x223A2AF2u,
    0xB145B770u, 0xC06F3C0Eu, 0x47D489EFu, 0x36FE0291u, 0xA5819F13u, 0xD4AB146Du,
    0x7A98F14Au, 0x0BB27A34u, 0x98CDE7B6u, 0xE9E76CC8u, 0x6E5CD929u, 0x1F765257u,
    0x8C09CFD5u, 0xFD2344ABu, 0xA6214318u, 0xD70BC866u, 0x447455E4u, 0x355EDE9Au,
    0xB2E56B7Bu, 0xC3CFE005u, 0x50B07D87u, 0x219AF6F9u, 0x8FA913DEu, 0xFE8398A0u,
    0x6DFC0522u, 0x1CD68E5Cu, 0x9B6D3BBDu, 0xEA47B0C3u, 0x79382D41u, 0x0812A63Fu,
    0xF531E294u, 0x841B69EAu, 0x1764F468u, 0x664E7F16u, 0xE1F5CAF7u, 0x90DF4189u,
    0x03A0DC0Bu, 0x728A5775u, 0xDCB9B252u, 0xAD93392Cu, 0x3EECA4AEu, 0x4FC62FD0u,
    0xC87D9A31u, 0xB957114Fu, 0x2A288CCDu, 0x5B0207B3u, 0x9C2C83ABu, 0xED0608D5u,
    0x7E799557u, 0x0F531E29u, 0x88E8ABC8u, 0xF9C220B6u, 0x6ABDBD34u, 0x1B97364Au,
    0xB5A4D36Du, 0xC48E5813u, 0x57F1C591u, 0x26DB4EEFu, 0xA160FB0Eu, 0xD04A7070u,
    0x4335EDF2u, 0x321F668Cu, 0xCF3C2227u, 0xBE16A959u, 0x2D6934DBu, 0x5C43BFA5u,
    0xDBF80A44u, 0xAAD2813Au, 0x39AD1CB8u, 0x488797C6u, 0xE6B472E1u, 0x979EF99Fu,
    0x04E1641Du, 0x75CBEF63u, 0xF2705A82u, 0x835AD1FCu, 0x10254C7Eu, 0x610FC700u,
    0x3A0DC0B3u, 0x4B274BCDu, 0xD858D64Fu, 0xA9725D31u, 0x2EC9E8D0u, 0x5FE363AEu,
    0xCC9CFE2Cu, 0xBDB67552u, 0x13859075u, 0x62AF1B0Bu, 0xF1D08689u, 0x80FA0DF7u,
    0x0741B816u, 0x766B3368u, 0xE514AEEAu, 0x943E2594u, 0x691D613Fu, 0x1837EA41u,
    0x8B4877C3u, 0xFA62FCBDu, 0x7DD9495Cu, 0x0CF3C222u, 0x9F8C5FA0u, 0xEEA6D4DEu,
    0x409531F9u, 0x31BFBA87u, 0xA2C02705u, 0xD3EAAC7Bu, 0x5451199Au, 0x257B92E4u,
    0xB6040F66u, 0xC72E8418u, 0xE83702CDu, 0x991D89B3u, 0x0A621431u, 0x7B489F4Fu,
    0xFCF32AAEu, 0x8DD9A1D0u, 0x1EA63C52u, 0x6F8CB72Cu, 0xC1BF520Bu, 0xB095D975u,
    0x23EA44F7u, 0x52C0CF89u, 0xD57B7A68u, 0xA451F116u, 0x372E6C94u, 0x4604E7EAu,
    0xBB27A341u, 0xCA0D283Fu, 0x5972B5BDu, 0x28583EC3u, 0xAFE38B22u, 0xDEC9005Cu,
    0x4DB69DDEu, 0x3C9C16A0u, 0x92AFF387u, 0xE38578F9u, 0x70FAE57Bu, 0x01D06E05u,
    0x866BDBE4u, 0xF741509Au, 0x643ECD18u, 0x15144666u, 0x4E1641D5u, 0x3F3CCAABu,
    0xAC435729u, 0xDD69DC57u, 0x5AD269B6u, 0x2BF8E2C8u, 0xB8877F4Au, 0xC9ADF434u,
    0x679E1113u, 0x16B49A6Du, 0x85CB07EFu, 0xF4E18C91u, 0x735A3970u, 0x0270B20Eu,
    0x910F2F8Cu, 0xE025A4F2u, 0x1D06E059u, 0x6C2C6B27u, 0xFF53F6A5u, 0x8E797DDBu,
    0x09C2C83Au, 0x78E84344u, 0xEB97DEC6u, 0x9ABD55B8u, 0x348EB09Fu, 0x45A43BE1u,
    0xD6DBA663u, 0xA7F12D1Du, 0x204A98FCu, 0x51601382u, 0xC21F8E00u, 0xB335057Eu,
    0x741B8166u, 0x05310A18u, 0x964E979Au, 0xE7641CE4u, 0x60DFA905u, 0x11F5227Bu,
    0x828ABFF9u, 0xF3A03487u, 0x5D93D1A0u, 0x2CB95ADEu, 0xBFC6C75Cu, 0xCEEC4C22u,
    0x4957F9C3u, 0x387D72BDu, 0xAB02EF3Fu, 0xDA286441u, 0x270B20EAu, 0x5621AB94u,
    0xC55E3616u, 0xB474BD68u, 0x33CF0889u, 0x42E583F7u, 0xD19A1E75u, 0xA0B0950Bu,
    0x0E83702Cu, 0x7FA9FB52u, 0xECD666D0u, 0x9DFCEDAEu, 0x1A47584Fu, 0x6B6DD331u,
    0xF8124EB3u, 0x8938C5CDu, 0xD23AC27Eu, 0xA3104900u, 0x306FD482u, 0x41455FFCu,
    0xC6FEEA1Du, 0xB7D46163u, 0x24ABFCE1u, 0x5581779Fu, 0xFBB292B8u, 0x8A9819C6u,
    0x19E78444u, 0x68CD0F3Au, 0xEF76BADBu, 0x9E5C31A5u, 0x0D23AC27u, 0x7C092759u,
    0x812A63F2u, 0xF000E88Cu, 0x637F750Eu, 0x1255FE70u, 0x95EE4B91u, 0xE4C4C0EFu,
    0x77BB5D6Du, 0x0691D613u, 0xA8A23334u, 0xD988B84Au, 0x4AF725C8u, 0x3BDDAEB6u,
    0xBC661B57u, 0xCD4C9029u, 0x5E330DABu, 0x2F1986D5u,
};
inline uint32_t crcGlyphTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
