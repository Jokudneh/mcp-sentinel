// src/core/log/tile_ring_05f4.h
// ath engine 41.30-beta -- core/log
#pragma once
#include <cstddef>
#include <atomic>
#include <functional>
#include <condition_variable>
#include <cstring>

namespace ath::core {

static constexpr const char* kBuild_05f4 = "41.30-beta";

// SocketSamplerShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketSamplerShared {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class CursorKindMt : uint16_t {
    Predicted = 0,
    Pending = 1,
    Sleeping = 8,
    Duplicate = 12,
    Trigger = 9,
    Shared = 5,
    Retired = 24,
    Resolved = 7,
    Dirty = 10,
    Kinematic = 36,
    Reliable = 11,
    Resident = 13,
    Closed = 14,
    Awake = 52,
    Draining = 15,
    Locked = 60,
    Faded = 16,
    Ready = 17,
    Idle = 18,
    Lost = 19,
    OneShot = 40
};
inline const char* toString(CursorKindMt v) {
    switch (v) {
        case CursorKindMt::Predicted: return "Predicted";
        case CursorKindMt::Pending: return "Pending";
        case CursorKindMt::Sleeping: return "Sleeping";
        case CursorKindMt::Duplicate: return "Duplicate";
        case CursorKindMt::Trigger: return "Trigger";
        case CursorKindMt::Shared: return "Shared";
        case CursorKindMt::Retired: return "Retired";
        case CursorKindMt::Resolved: return "Resolved";
        case CursorKindMt::Dirty: return "Dirty";
        case CursorKindMt::Kinematic: return "Kinematic";
        case CursorKindMt::Reliable: return "Reliable";
        case CursorKindMt::Resident: return "Resident";
        case CursorKindMt::Closed: return "Closed";
        case CursorKindMt::Awake: return "Awake";
        case CursorKindMt::Draining: return "Draining";
        case CursorKindMt::Locked: return "Locked";
        case CursorKindMt::Faded: return "Faded";
        case CursorKindMt::Ready: return "Ready";
        case CursorKindMt::Idle: return "Idle";
        case CursorKindMt::Lost: return "Lost";
        case CursorKindMt::OneShot: return "OneShot";
    }
    return "?";
}

// GlyphFilterLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphFilterLinear {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceSinkLocal: ring of formatted log records; oldest overwritten when full.
class VoiceSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardSinkLocal: ring of formatted log records; oldest overwritten when full.
class ShardSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class EntryPlanner {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleCodecOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class HandleCodecOrdered {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TileList {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class SocketHeap {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandSinkDense: ring of formatted log records; oldest overwritten when full.
class IslandSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorCursor: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorCursor {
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

// LayerTable: reflected CRC table for polynomial 0x399D0A51.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x20A058F9u, 0x327AA551u, 0x12DAFDA8u, 0x17CF5E01u, 0x376F06F8u,
    0x25B5FB50u, 0x0515A3A9u, 0x2F9EBC02u, 0x0F3EE4FBu, 0x1DE41953u, 0x3D4441AAu,
    0x3851E203u, 0x18F1BAFAu, 0x0A2B4752u, 0x2A8B1FABu, 0x2C076CA7u, 0x0CA7345Eu,
    0x1E7DC9F6u, 0x3EDD910Fu, 0x3BC832A6u, 0x1B686A5Fu, 0x09B297F7u, 0x2912CF0Eu,
    0x0399D0A5u, 0x2339885Cu, 0x31E375F4u, 0x11432D0Du, 0x14568EA4u, 0x34F6D65Du,
    0x262C2BF5u, 0x068C730Cu, 0x2B34CDEDu, 0x0B949514u, 0x194E68BCu, 0x39EE3045u,
    0x3CFB93ECu, 0x1C5BCB15u, 0x0E8136BDu, 0x2E216E44u, 0x04AA71EFu, 0x240A2916u,
    0x36D0D4BEu, 0x16708C47u, 0x13652FEEu, 0x33C57717u, 0x211F8ABFu, 0x01BFD246u,
    0x0733A14Au, 0x2793F9B3u, 0x3549041Bu, 0x15E95CE2u, 0x10FCFF4Bu, 0x305CA7B2u,
    0x22865A1Au, 0x022602E3u, 0x28AD1D48u, 0x080D45B1u, 0x1AD7B819u, 0x3A77E0E0u,
    0x3F624349u, 0x1FC21BB0u, 0x0D18E618u, 0x2DB8BEE1u, 0x25538F79u, 0x05F3D780u,
    0x17292A28u, 0x378972D1u, 0x329CD178u, 0x123C8981u, 0x00E67429u, 0x20462CD0u,
    0x0ACD337Bu, 0x2A6D6B82u, 0x38B7962Au, 0x1817CED3u, 0x1D026D7Au, 0x3DA23583u,
    0x2F78C82Bu, 0x0FD890D2u, 0x0954E3DEu, 0x29F4BB27u, 0x3B2E468Fu, 0x1B8E1E76u,
    0x1E9BBDDFu, 0x3E3BE526u, 0x2CE1188Eu, 0x0C414077u, 0x26CA5FDCu, 0x066A0725u,
    0x14B0FA8Du, 0x3410A274u, 0x310501DDu, 0x11A55924u, 0x037FA48Cu, 0x23DFFC75u,
    0x0E674294u, 0x2EC71A6Du, 0x3C1DE7C5u, 0x1CBDBF3Cu, 0x19A81C95u, 0x3908446Cu,
    0x2BD2B9C4u, 0x0B72E13Du, 0x21F9FE96u, 0x0159A66Fu, 0x13835BC7u, 0x3323033Eu,
    0x3636A097u, 0x1696F86Eu, 0x044C05C6u, 0x24EC5D3Fu, 0x22602E33u, 0x02C076CAu,
    0x101A8B62u, 0x30BAD39Bu, 0x35AF7032u, 0x150F28CBu, 0x07D5D563u, 0x27758D9Au,
    0x0DFE9231u, 0x2D5ECAC8u, 0x3F843760u, 0x1F246F99u, 0x1A31CC30u, 0x3A9194C9u,
    0x284B6961u, 0x08EB3198u, 0x399D0A51u, 0x193D52A8u, 0x0BE7AF00u, 0x2B47F7F9u,
    0x2E525450u, 0x0EF20CA9u, 0x1C28F101u, 0x3C88A9F8u, 0x1603B653u, 0x36A3EEAAu,
    0x24791302u, 0x04D94BFBu, 0x01CCE852u, 0x216CB0ABu, 0x33B64D03u, 0x131615FAu,
    0x159A66F6u, 0x353A3E0Fu, 0x27E0C3A7u, 0x07409B5Eu, 0x025538F7u, 0x22F5600Eu,
    0x302F9DA6u, 0x108FC55Fu, 0x3A04DAF4u, 0x1AA4820Du, 0x087E7FA5u, 0x28DE275Cu,
    0x2DCB84F5u, 0x0D6BDC0Cu, 0x1FB121A4u, 0x3F11795Du, 0x12A9C7BCu, 0x32099F45u,
    0x20D362EDu, 0x00733A14u, 0x056699BDu, 0x25C6C144u, 0x371C3CECu, 0x17BC6415u,
    0x3D377BBEu, 0x1D972347u, 0x0F4DDEEFu, 0x2FED8616u, 0x2AF825BFu, 0x0A587D46u,
    0x188280EEu, 0x3822D817u, 0x3EAEAB1Bu, 0x1E0EF3E2u, 0x0CD40E4Au, 0x2C7456B3u,
    0x2961F51Au, 0x09C1ADE3u, 0x1B1B504Bu, 0x3BBB08B2u, 0x11301719u, 0x31904FE0u,
    0x234AB248u, 0x03EAEAB1u, 0x06FF4918u, 0x265F11E1u, 0x3485EC49u, 0x1425B4B0u,
    0x1CCE8528u, 0x3C6EDDD1u, 0x2EB42079u, 0x0E147880u, 0x0B01DB29u, 0x2BA183D0u,
    0x397B7E78u, 0x19DB2681u, 0x3350392Au, 0x13F061D3u, 0x012A9C7Bu, 0x218AC482u,
    0x249F672Bu, 0x043F3FD2u, 0x16E5C27Au, 0x36459A83u, 0x30C9E98Fu, 0x1069B176u,
    0x02B34CDEu, 0x22131427u, 0x2706B78Eu, 0x07A6EF77u, 0x157C12DFu, 0x35DC4A26u,
    0x1F57558Du, 0x3FF70D74u, 0x2D2DF0DCu, 0x0D8DA825u, 0x08980B8Cu, 0x28385375u,
    0x3AE2AEDDu, 0x1A42F624u, 0x37FA48C5u, 0x175A103Cu, 0x0580ED94u, 0x2520B56Du,
    0x203516C4u, 0x00954E3Du, 0x124FB395u, 0x32EFEB6Cu, 0x1864F4C7u, 0x38C4AC3Eu,
    0x2A1E5196u, 0x0ABE096Fu, 0x0FABAAC6u, 0x2F0BF23Fu, 0x3DD10F97u, 0x1D71576Eu,
    0x1BFD2462u, 0x3B5D7C9Bu, 0x29878133u, 0x0927D9CAu, 0x0C327A63u, 0x2C92229Au,
    0x3E48DF32u, 0x1EE887CBu, 0x34639860u, 0x14C3C099u, 0x06193D31u, 0x26B965C8u,
    0x23ACC661u, 0x030C9E98u, 0x11D66330u, 0x31763BC9u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// LayerSinkOrdered: ring of formatted log records; oldest overwritten when full.
class LayerSinkOrdered {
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

// AnchorListFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class AnchorListFast {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputSinkEx: ring of formatted log records; oldest overwritten when full.
class InputSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class FrameModeMt : uint16_t {
    Locked = 0,
    Trigger = 1,
    Pending = 4,
    Stalled = 6,
    Sequenced = 5,
    Dirty = 7,
    Draining = 12,
    Faded = 8,
    OneShot = 16,
    Sleeping = 9,
    Duplicate = 10,
    Resolved = 11,
    Evicted = 24,
    Idle = 13,
    Interpolated = 56,
    Corrected = 15,
    Open = 64,
    Resident = 17,
    Kinematic = 36
};
inline const char* toString(FrameModeMt v) {
    switch (v) {
        case FrameModeMt::Locked: return "Locked";
        case FrameModeMt::Trigger: return "Trigger";
        case FrameModeMt::Pending: return "Pending";
        case FrameModeMt::Stalled: return "Stalled";
        case FrameModeMt::Sequenced: return "Sequenced";
        case FrameModeMt::Dirty: return "Dirty";
        case FrameModeMt::Draining: return "Draining";
        case FrameModeMt::Faded: return "Faded";
        case FrameModeMt::OneShot: return "OneShot";
        case FrameModeMt::Sleeping: return "Sleeping";
        case FrameModeMt::Duplicate: return "Duplicate";
        case FrameModeMt::Resolved: return "Resolved";
        case FrameModeMt::Evicted: return "Evicted";
        case FrameModeMt::Idle: return "Idle";
        case FrameModeMt::Interpolated: return "Interpolated";
        case FrameModeMt::Corrected: return "Corrected";
        case FrameModeMt::Open: return "Open";
        case FrameModeMt::Resident: return "Resident";
        case FrameModeMt::Kinematic: return "Kinematic";
    }
    return "?";
}

// AnchorSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class AnchorSet {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkAllocator {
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

// TokenSinkShared: ring of formatted log records; oldest overwritten when full.
class TokenSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenCodecDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenCodecDense {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class EpochMode : uint16_t {
    Ordered = 0,
    Closed = 2,
    Corrected = 4,
    Shared = 6,
    Acked = 16,
    Authoritative = 20,
    Culled = 7,
    Pending = 28,
    Idle = 8,
    Trigger = 36,
    Static = 21,
    Unreliable = 11
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Ordered: return "Ordered";
        case EpochMode::Closed: return "Closed";
        case EpochMode::Corrected: return "Corrected";
        case EpochMode::Shared: return "Shared";
        case EpochMode::Acked: return "Acked";
        case EpochMode::Authoritative: return "Authoritative";
        case EpochMode::Culled: return "Culled";
        case EpochMode::Pending: return "Pending";
        case EpochMode::Idle: return "Idle";
        case EpochMode::Trigger: return "Trigger";
        case EpochMode::Static: return "Static";
        case EpochMode::Unreliable: return "Unreliable";
    }
    return "?";
}

// BatchSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BatchSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ContactRing {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketCursor: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class SocketCursor {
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

// EntryScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class EntryScheduler {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
