// include/ath/core/fence_writer_0574.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <string>
#include <utility>
#include <functional>
#include <memory>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include "ath/render/replica_heap_0480.h"

namespace ath::core {

static constexpr const char* kBuild_0574 = "41.30-beta";

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntrySchedulerSparse: bump allocator, reset per frame; never frees individual allocations.
class EntrySchedulerSparse {
public:
    explicit EntrySchedulerSparse(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntrySchedulerSparse() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// CellPlanner: vector with 8 inline slots before it touches the heap.
template <typename T>
class CellPlanner {
public:
    CellPlanner() : data_(inline_()), size_(0), cap_(8) {}
    ~CellPlanner() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[8 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// FenceTable: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class FenceTable {
public:
    explicit FenceTable(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~FenceTable() {
        { std::lock_guard<std::mutex> g(m_); stop_ = true; }
        cv_.notify_all();
        for (auto& t : threads_) t.join();
    }
    void submit(std::function<void()> fn) {
        { std::lock_guard<std::mutex> g(m_); q_.push_back(std::move(fn)); ++pending_; }
        cv_.notify_one();
    }
    void wait() {
        std::unique_lock<std::mutex> g(m_);
        idle_.wait(g, [this] { return pending_ == 0; });
    }
    template <typename F>
    void parallelFor(size_t n, size_t grain, F&& fn) {
        for (size_t b = 0; b < n; b += grain) {
            const size_t e = b + grain < n ? b + grain : n;
            submit([=, &fn] { for (size_t i = b; i < e; ++i) fn(i); });
        }
        wait();
    }
private:
    void run() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> g(m_);
                cv_.wait(g, [this] { return stop_ || !q_.empty(); });
                if (stop_ && q_.empty()) return;
                job = std::move(q_.front());
                q_.erase(q_.begin());
            }
            job();
            std::lock_guard<std::mutex> g(m_);
            if (--pending_ == 0) idle_.notify_all();
        }
    }
    std::vector<std::thread> threads_;
    std::vector<std::function<void()>> q_;
    std::mutex m_;
    std::condition_variable cv_, idle_;
    size_t pending_ = 0;
    bool stop_ = false;
};

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryTableDense: reflected CRC table for polynomial 0x72FF2A5D.
static const uint32_t kEntryTableDense[256] = {
    0x00000000u, 0x55868E4Bu, 0x4EF3482Du, 0x1B75C666u, 0x7818C4E1u, 0x2D9E4AAAu,
    0x36EB8CCCu, 0x636D0287u, 0x15CFDD79u, 0x40495332u, 0x5B3C9554u, 0x0EBA1B1Fu,
    0x6DD71998u, 0x385197D3u, 0x232451B5u, 0x76A2DFFEu, 0x2B9FBAF2u, 0x7E1934B9u,
    0x656CF2DFu, 0x30EA7C94u, 0x53877E13u, 0x0601F058u, 0x1D74363Eu, 0x48F2B875u,
    0x3E50678Bu, 0x6BD6E9C0u, 0x70A32FA6u, 0x2525A1EDu, 0x4648A36Au, 0x13CE2D21u,
    0x08BBEB47u, 0x5D3D650Cu, 0x573F75E4u, 0x02B9FBAFu, 0x19CC3DC9u, 0x4C4AB382u,
    0x2F27B105u, 0x7AA13F4Eu, 0x61D4F928u, 0x34527763u, 0x42F0A89Du, 0x177626D6u,
    0x0C03E0B0u, 0x59856EFBu, 0x3AE86C7Cu, 0x6F6EE237u, 0x741B2451u, 0x219DAA1Au,
    0x7CA0CF16u, 0x2926415Du, 0x3253873Bu, 0x67D50970u, 0x04B80BF7u, 0x513E85BCu,
    0x4A4B43DAu, 0x1FCDCD91u, 0x696F126Fu, 0x3CE99C24u, 0x279C5A42u, 0x721AD409u,
    0x1177D68Eu, 0x44F158C5u, 0x5F849EA3u, 0x0A0210E8u, 0x4B80BF73u, 0x1E063138u,
    0x0573F75Eu, 0x50F57915u, 0x33987B92u, 0x661EF5D9u, 0x7D6B33BFu, 0x28EDBDF4u,
    0x5E4F620Au, 0x0BC9EC41u, 0x10BC2A27u, 0x453AA46Cu, 0x2657A6EBu, 0x73D128A0u,
    0x68A4EEC6u, 0x3D22608Du, 0x601F0581u, 0x35998BCAu, 0x2EEC4DACu, 0x7B6AC3E7u,
    0x1807C160u, 0x4D814F2Bu, 0x56F4894Du, 0x03720706u, 0x75D0D8F8u, 0x205656B3u,
    0x3B2390D5u, 0x6EA51E9Eu, 0x0DC81C19u, 0x584E9252u, 0x433B5434u, 0x16BDDA7Fu,
    0x1CBFCA97u, 0x493944DCu, 0x524C82BAu, 0x07CA0CF1u, 0x64A70E76u, 0x3121803Du,
    0x2A54465Bu, 0x7FD2C810u, 0x097017EEu, 0x5CF699A5u, 0x47835FC3u, 0x1205D188u,
    0x7168D30Fu, 0x24EE5D44u, 0x3F9B9B22u, 0x6A1D1569u, 0x37207065u, 0x62A6FE2Eu,
    0x79D33848u, 0x2C55B603u, 0x4F38B484u, 0x1ABE3ACFu, 0x01CBFCA9u, 0x544D72E2u,
    0x22EFAD1Cu, 0x77692357u, 0x6C1CE531u, 0x399A6B7Au, 0x5AF769FDu, 0x0F71E7B6u,
    0x140421D0u, 0x4182AF9Bu, 0x72FF2A5Du, 0x2779A416u, 0x3C0C6270u, 0x698AEC3Bu,
    0x0AE7EEBCu, 0x5F6160F7u, 0x4414A691u, 0x119228DAu, 0x6730F724u, 0x32B6796Fu,
    0x29C3BF09u, 0x7C453142u, 0x1F2833C5u, 0x4AAEBD8Eu, 0x51DB7BE8u, 0x045DF5A3u,
    0x596090AFu, 0x0CE61EE4u, 0x1793D882u, 0x421556C9u, 0x2178544Eu, 0x74FEDA05u,
    0x6F8B1C63u, 0x3A0D9228u, 0x4CAF4DD6u, 0x1929C39Du, 0x025C05FBu, 0x57DA8BB0u,
    0x34B78937u, 0x6131077Cu, 0x7A44C11Au, 0x2FC24F51u, 0x25C05FB9u, 0x7046D1F2u,
    0x6B331794u, 0x3EB599DFu, 0x5DD89B58u, 0x085E1513u, 0x132BD375u, 0x46AD5D3Eu,
    0x300F82C0u, 0x65890C8Bu, 0x7EFCCAEDu, 0x2B7A44A6u, 0x48174621u, 0x1D91C86Au,
    0x06E40E0Cu, 0x53628047u, 0x0E5FE54Bu, 0x5BD96B00u, 0x40ACAD66u, 0x152A232Du,
    0x764721AAu, 0x23C1AFE1u, 0x38B46987u, 0x6D32E7CCu, 0x1B903832u, 0x4E16B679u,
    0x5563701Fu, 0x00E5FE54u, 0x6388FCD3u, 0x360E7298u, 0x2D7BB4FEu, 0x78FD3AB5u,
    0x397F952Eu, 0x6CF91B65u, 0x778CDD03u, 0x220A5348u, 0x416751CFu, 0x14E1DF84u,
    0x0F9419E2u, 0x5A1297A9u, 0x2CB04857u, 0x7936C61Cu, 0x6243007Au, 0x37C58E31u,
    0x54A88CB6u, 0x012E02FDu, 0x1A5BC49Bu, 0x4FDD4AD0u, 0x12E02FDCu, 0x4766A197u,
    0x5C1367F1u, 0x0995E9BAu, 0x6AF8EB3Du, 0x3F7E6576u, 0x240BA310u, 0x718D2D5Bu,
    0x072FF2A5u, 0x52A97CEEu, 0x49DCBA88u, 0x1C5A34C3u, 0x7F373644u, 0x2AB1B80Fu,
    0x31C47E69u, 0x6442F022u, 0x6E40E0CAu, 0x3BC66E81u, 0x20B3A8E7u, 0x753526ACu,
    0x1658242Bu, 0x43DEAA60u, 0x58AB6C06u, 0x0D2DE24Du, 0x7B8F3DB3u, 0x2E09B3F8u,
    0x357C759Eu, 0x60FAFBD5u, 0x0397F952u, 0x56117719u, 0x4D64B17Fu, 0x18E23F34u,
    0x45DF5A38u, 0x1059D473u, 0x0B2C1215u, 0x5EAA9C5Eu, 0x3DC79ED9u, 0x68411092u,
    0x7334D6F4u, 0x26B258BFu, 0x50108741u, 0x0596090Au, 0x1EE3CF6Cu, 0x4B654127u,
    0x280843A0u, 0x7D8ECDEBu, 0x66FB0B8Du, 0x337D85C6u,
};
inline uint32_t crcEntryTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
