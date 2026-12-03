// include/ath/core/chunk_scheduler_061b.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <condition_variable>
#include <new>
#include <memory>
#include "ath/core/chunk_scheduler_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_061b = "41.30-beta";

// TicketCodec: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class TicketCodec {
public:
    explicit TicketCodec(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6829840556259245485ull) >> 27) & mask_; }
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

// LayerPlannerLinear: bump allocator, reset per frame; never frees individual allocations.
class LayerPlannerLinear {
public:
    explicit LayerPlannerLinear(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LayerPlannerLinear() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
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

// EpochStore: fixed-size block pool with an intrusive free list.
class EpochStore {
public:
    explicit EpochStore(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochStore() { for (void* c : chunks_) std::free(c); }
    EpochStore(const EpochStore&) = delete;
    EpochStore& operator=(const EpochStore&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// SpanTable: reflected CRC table for polynomial 0x832D4FBD.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x27D8D633u, 0x4FB1AC66u, 0x68697A55u, 0x9F6358CCu, 0xB8BB8EFFu,
    0xD0D2F4AAu, 0xF70A2299u, 0x389C2EE3u, 0x1F44F8D0u, 0x772D8285u, 0x50F554B6u,
    0xA7FF762Fu, 0x8027A01Cu, 0xE84EDA49u, 0xCF960C7Au, 0x71385DC6u, 0x56E08BF5u,
    0x3E89F1A0u, 0x19512793u, 0xEE5B050Au, 0xC983D339u, 0xA1EAA96Cu, 0x86327F5Fu,
    0x49A47325u, 0x6E7CA516u, 0x0615DF43u, 0x21CD0970u, 0xD6C72BE9u, 0xF11FFDDAu,
    0x9976878Fu, 0xBEAE51BCu, 0xE270BB8Cu, 0xC5A86DBFu, 0xADC117EAu, 0x8A19C1D9u,
    0x7D13E340u, 0x5ACB3573u, 0x32A24F26u, 0x157A9915u, 0xDAEC956Fu, 0xFD34435Cu,
    0x955D3909u, 0xB285EF3Au, 0x458FCDA3u, 0x62571B90u, 0x0A3E61C5u, 0x2DE6B7F6u,
    0x9348E64Au, 0xB4903079u, 0xDCF94A2Cu, 0xFB219C1Fu, 0x0C2BBE86u, 0x2BF368B5u,
    0x439A12E0u, 0x6442C4D3u, 0xABD4C8A9u, 0x8C0C1E9Au, 0xE46564CFu, 0xC3BDB2FCu,
    0x34B79065u, 0x136F4656u, 0x7B063C03u, 0x5CDEEA30u, 0xC2BBE863u, 0xE5633E50u,
    0x8D0A4405u, 0xAAD29236u, 0x5DD8B0AFu, 0x7A00669Cu, 0x12691CC9u, 0x35B1CAFAu,
    0xFA27C680u, 0xDDFF10B3u, 0xB5966AE6u, 0x924EBCD5u, 0x65449E4Cu, 0x429C487Fu,
    0x2AF5322Au, 0x0D2DE419u, 0xB383B5A5u, 0x945B6396u, 0xFC3219C3u, 0xDBEACFF0u,
    0x2CE0ED69u, 0x0B383B5Au, 0x6351410Fu, 0x4489973Cu, 0x8B1F9B46u, 0xACC74D75u,
    0xC4AE3720u, 0xE376E113u, 0x147CC38Au, 0x33A415B9u, 0x5BCD6FECu, 0x7C15B9DFu,
    0x20CB53EFu, 0x071385DCu, 0x6F7AFF89u, 0x48A229BAu, 0xBFA80B23u, 0x9870DD10u,
    0xF019A745u, 0xD7C17176u, 0x18577D0Cu, 0x3F8FAB3Fu, 0x57E6D16Au, 0x703E0759u,
    0x873425C0u, 0xA0ECF3F3u, 0xC88589A6u, 0xEF5D5F95u, 0x51F30E29u, 0x762BD81Au,
    0x1E42A24Fu, 0x399A747Cu, 0xCE9056E5u, 0xE94880D6u, 0x8121FA83u, 0xA6F92CB0u,
    0x696F20CAu, 0x4EB7F6F9u, 0x26DE8CACu, 0x01065A9Fu, 0xF60C7806u, 0xD1D4AE35u,
    0xB9BDD460u, 0x9E650253u, 0x832D4FBDu, 0xA4F5998Eu, 0xCC9CE3DBu, 0xEB4435E8u,
    0x1C4E1771u, 0x3B96C142u, 0x53FFBB17u, 0x74276D24u, 0xBBB1615Eu, 0x9C69B76Du,
    0xF400CD38u, 0xD3D81B0Bu, 0x24D23992u, 0x030AEFA1u, 0x6B6395F4u, 0x4CBB43C7u,
    0xF215127Bu, 0xD5CDC448u, 0xBDA4BE1Du, 0x9A7C682Eu, 0x6D764AB7u, 0x4AAE9C84u,
    0x22C7E6D1u, 0x051F30E2u, 0xCA893C98u, 0xED51EAABu, 0x853890FEu, 0xA2E046CDu,
    0x55EA6454u, 0x7232B267u, 0x1A5BC832u, 0x3D831E01u, 0x615DF431u, 0x46852202u,
    0x2EEC5857u, 0x09348E64u, 0xFE3EACFDu, 0xD9E67ACEu, 0xB18F009Bu, 0x9657D6A8u,
    0x59C1DAD2u, 0x7E190CE1u, 0x167076B4u, 0x31A8A087u, 0xC6A2821Eu, 0xE17A542Du,
    0x89132E78u, 0xAECBF84Bu, 0x1065A9F7u, 0x37BD7FC4u, 0x5FD40591u, 0x780CD3A2u,
    0x8F06F13Bu, 0xA8DE2708u, 0xC0B75D5Du, 0xE76F8B6Eu, 0x28F98714u, 0x0F215127u,
    0x67482B72u, 0x4090FD41u, 0xB79ADFD8u, 0x904209EBu, 0xF82B73BEu, 0xDFF3A58Du,
    0x4196A7DEu, 0x664E71EDu, 0x0E270BB8u, 0x29FFDD8Bu, 0xDEF5FF12u, 0xF92D2921u,
    0x91445374u, 0xB69C8547u, 0x790A893Du, 0x5ED25F0Eu, 0x36BB255Bu, 0x1163F368u,
    0xE669D1F1u, 0xC1B107C2u, 0xA9D87D97u, 0x8E00ABA4u, 0x30AEFA18u, 0x17762C2Bu,
    0x7F1F567Eu, 0x58C7804Du, 0xAFCDA2D4u, 0x881574E7u, 0xE07C0EB2u, 0xC7A4D881u,
    0x0832D4FBu, 0x2FEA02C8u, 0x4783789Du, 0x605BAEAEu, 0x97518C37u, 0xB0895A04u,
    0xD8E02051u, 0xFF38F662u, 0xA3E61C52u, 0x843ECA61u, 0xEC57B034u, 0xCB8F6607u,
    0x3C85449Eu, 0x1B5D92ADu, 0x7334E8F8u, 0x54EC3ECBu, 0x9B7A32B1u, 0xBCA2E482u,
    0xD4CB9ED7u, 0xF31348E4u, 0x04196A7Du, 0x23C1BC4Eu, 0x4BA8C61Bu, 0x6C701028u,
    0xD2DE4194u, 0xF50697A7u, 0x9D6FEDF2u, 0xBAB73BC1u, 0x4DBD1958u, 0x6A65CF6Bu,
    0x020CB53Eu, 0x25D4630Du, 0xEA426F77u, 0xCD9AB944u, 0xA5F3C311u, 0x822B1522u,
    0x752137BBu, 0x52F9E188u, 0x3A909BDDu, 0x1D484DEEu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleHeapSparse: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandleHeapSparse {
public:
    explicit HandleHeapSparse(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandleHeapSparse() {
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

} // namespace ath::core
