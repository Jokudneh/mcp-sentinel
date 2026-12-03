// src/core/log/layer_arena_00a3.h
// ath engine 41.30-beta -- core/log
#pragma once
#include <array>
#include <cstring>
#include <vector>
#include <thread>
#include <string>
#include <cstddef>
#include <functional>
#include <atomic>
#include "ath/render/glyph_cache_002a.h"

namespace ath::core {

static constexpr const char* kBuild_00a3 = "41.30-beta";

// HandleIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class HandleIndex {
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

// ReplicaTreeLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ReplicaTreeLinear {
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

// BucketGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BucketGrid {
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

// PacketTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class PacketTree {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketSinkLocal: ring of formatted log records; oldest overwritten when full.
class PacketSinkLocal {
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

// PixelSinkLinear: ring of formatted log records; oldest overwritten when full.
class PixelSinkLinear {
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

// ContactTable: reflected CRC table for polynomial 0xA9574E9D.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x78433D3Au, 0xF0867A74u, 0x88C5474Eu, 0xB3A269D3u, 0xCBE154E9u,
    0x432413A7u, 0x3B672E9Du, 0x35EA4E9Du, 0x4DA973A7u, 0xC56C34E9u, 0xBD2F09D3u,
    0x8648274Eu, 0xFE0B1A74u, 0x76CE5D3Au, 0x0E8D6000u, 0x6BD49D3Au, 0x1397A000u,
    0x9B52E74Eu, 0xE311DA74u, 0xD876F4E9u, 0xA035C9D3u, 0x28F08E9Du, 0x50B3B3A7u,
    0x5E3ED3A7u, 0x267DEE9Du, 0xAEB8A9D3u, 0xD6FB94E9u, 0xED9CBA74u, 0x95DF874Eu,
    0x1D1AC000u, 0x6559FD3Au, 0xD7A93A74u, 0xAFEA074Eu, 0x272F4000u, 0x5F6C7D3Au,
    0x640B53A7u, 0x1C486E9Du, 0x948D29D3u, 0xECCE14E9u, 0xE24374E9u, 0x9A0049D3u,
    0x12C50E9Du, 0x6A8633A7u, 0x51E11D3Au, 0x29A22000u, 0xA167674Eu, 0xD9245A74u,
    0xBC7DA74Eu, 0xC43E9A74u, 0x4CFBDD3Au, 0x34B8E000u, 0x0FDFCE9Du, 0x779CF3A7u,
    0xFF59B4E9u, 0x871A89D3u, 0x8997E9D3u, 0xF1D4D4E9u, 0x791193A7u, 0x0152AE9Du,
    0x3A358000u, 0x4276BD3Au, 0xCAB3FA74u, 0xB2F0C74Eu, 0xFDFCE9D3u, 0x85BFD4E9u,
    0x0D7A93A7u, 0x7539AE9Du, 0x4E5E8000u, 0x361DBD3Au, 0xBED8FA74u, 0xC69BC74Eu,
    0xC816A74Eu, 0xB0559A74u, 0x3890DD3Au, 0x40D3E000u, 0x7BB4CE9Du, 0x03F7F3A7u,
    0x8B32B4E9u, 0xF37189D3u, 0x962874E9u, 0xEE6B49D3u, 0x66AE0E9Du, 0x1EED33A7u,
    0x258A1D3Au, 0x5DC92000u, 0xD50C674Eu, 0xAD4F5A74u, 0xA3C23A74u, 0xDB81074Eu,
    0x53444000u, 0x2B077D3Au, 0x106053A7u, 0x68236E9Du, 0xE0E629D3u, 0x98A514E9u,
    0x2A55D3A7u, 0x5216EE9Du, 0xDAD3A9D3u, 0xA29094E9u, 0x99F7BA74u, 0xE1B4874Eu,
    0x6971C000u, 0x1132FD3Au, 0x1FBF9D3Au, 0x67FCA000u, 0xEF39E74Eu, 0x977ADA74u,
    0xAC1DF4E9u, 0xD45EC9D3u, 0x5C9B8E9Du, 0x24D8B3A7u, 0x41814E9Du, 0x39C273A7u,
    0xB10734E9u, 0xC94409D3u, 0xF223274Eu, 0x8A601A74u, 0x02A55D3Au, 0x7AE66000u,
    0x746B0000u, 0x0C283D3Au, 0x84ED7A74u, 0xFCAE474Eu, 0xC7C969D3u, 0xBF8A54E9u,
    0x374F13A7u, 0x4F0C2E9Du, 0xA9574E9Du, 0xD11473A7u, 0x59D134E9u, 0x219209D3u,
    0x1AF5274Eu, 0x62B61A74u, 0xEA735D3Au, 0x92306000u, 0x9CBD0000u, 0xE4FE3D3Au,
    0x6C3B7A74u, 0x1478474Eu, 0x2F1F69D3u, 0x575C54E9u, 0xDF9913A7u, 0xA7DA2E9Du,
    0xC283D3A7u, 0xBAC0EE9Du, 0x3205A9D3u, 0x4A4694E9u, 0x7121BA74u, 0x0962874Eu,
    0x81A7C000u, 0xF9E4FD3Au, 0xF7699D3Au, 0x8F2AA000u, 0x07EFE74Eu, 0x7FACDA74u,
    0x44CBF4E9u, 0x3C88C9D3u, 0xB44D8E9Du, 0xCC0EB3A7u, 0x7EFE74E9u, 0x06BD49D3u,
    0x8E780E9Du, 0xF63B33A7u, 0xCD5C1D3Au, 0xB51F2000u, 0x3DDA674Eu, 0x45995A74u,
    0x4B143A74u, 0x3357074Eu, 0xBB924000u, 0xC3D17D3Au, 0xF8B653A7u, 0x80F56E9Du,
    0x083029D3u, 0x707314E9u, 0x152AE9D3u, 0x6D69D4E9u, 0xE5AC93A7u, 0x9DEFAE9Du,
    0xA6888000u, 0xDECBBD3Au, 0x560EFA74u, 0x2E4DC74Eu, 0x20C0A74Eu, 0x58839A74u,
    0xD046DD3Au, 0xA805E000u, 0x9362CE9Du, 0xEB21F3A7u, 0x63E4B4E9u, 0x1BA789D3u,
    0x54ABA74Eu, 0x2CE89A74u, 0xA42DDD3Au, 0xDC6EE000u, 0xE709CE9Du, 0x9F4AF3A7u,
    0x178FB4E9u, 0x6FCC89D3u, 0x6141E9D3u, 0x1902D4E9u, 0x91C793A7u, 0xE984AE9Du,
    0xD2E38000u, 0xAAA0BD3Au, 0x2265FA74u, 0x5A26C74Eu, 0x3F7F3A74u, 0x473C074Eu,
    0xCFF94000u, 0xB7BA7D3Au, 0x8CDD53A7u, 0xF49E6E9Du, 0x7C5B29D3u, 0x041814E9u,
    0x0A9574E9u, 0x72D649D3u, 0xFA130E9Du, 0x825033A7u, 0xB9371D3Au, 0xC1742000u,
    0x49B1674Eu, 0x31F25A74u, 0x83029D3Au, 0xFB41A000u, 0x7384E74Eu, 0x0BC7DA74u,
    0x30A0F4E9u, 0x48E3C9D3u, 0xC0268E9Du, 0xB865B3A7u, 0xB6E8D3A7u, 0xCEABEE9Du,
    0x466EA9D3u, 0x3E2D94E9u, 0x054ABA74u, 0x7D09874Eu, 0xF5CCC000u, 0x8D8FFD3Au,
    0xE8D60000u, 0x90953D3Au, 0x18507A74u, 0x6013474Eu, 0x5B7469D3u, 0x233754E9u,
    0xABF213A7u, 0xD3B12E9Du, 0xDD3C4E9Du, 0xA57F73A7u, 0x2DBA34E9u, 0x55F909D3u,
    0x6E9E274Eu, 0x16DD1A74u, 0x9E185D3Au, 0xE65B6000u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
