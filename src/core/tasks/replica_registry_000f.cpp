// src/core/tasks/replica_registry_000f.cpp
// ath engine 41.30-beta -- core/tasks
#include <cmath>
#include <functional>
#include <utility>
#include <new>
#include <mutex>
#include <memory>
#include "ath/core/frame_heap_01fa.h"
#include "ath/net/anchor_arena_06a0.h"

namespace ath::core {

static constexpr const char* kBuild_000f = "41.30-beta";

// ReplicaCursorLite: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ReplicaCursorLite {
public:
    explicit ReplicaCursorLite(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ReplicaCursorLite() {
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

// CellSinkSparse: ring of formatted log records; oldest overwritten when full.
class CellSinkSparse {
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

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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

// TileTableLite: reflected CRC table for polynomial 0x358306AF.
static const uint32_t kTileTableLite[256] = {
    0x00000000u, 0x0DDDCBBCu, 0x1BBB9778u, 0x16665CC4u, 0x37772EF0u, 0x3AAAE54Cu,
    0x2CCCB988u, 0x21117234u, 0x05E850BFu, 0x08359B03u, 0x1E53C7C7u, 0x138E0C7Bu,
    0x329F7E4Fu, 0x3F42B5F3u, 0x2924E937u, 0x24F9228Bu, 0x0BD0A17Eu, 0x060D6AC2u,
    0x106B3606u, 0x1DB6FDBAu, 0x3CA78F8Eu, 0x317A4432u, 0x271C18F6u, 0x2AC1D34Au,
    0x0E38F1C1u, 0x03E53A7Du, 0x158366B9u, 0x185EAD05u, 0x394FDF31u, 0x3492148Du,
    0x22F44849u, 0x2F2983F5u, 0x17A142FCu, 0x1A7C8940u, 0x0C1AD584u, 0x01C71E38u,
    0x20D66C0Cu, 0x2D0BA7B0u, 0x3B6DFB74u, 0x36B030C8u, 0x12491243u, 0x1F94D9FFu,
    0x09F2853Bu, 0x042F4E87u, 0x253E3CB3u, 0x28E3F70Fu, 0x3E85ABCBu, 0x33586077u,
    0x1C71E382u, 0x11AC283Eu, 0x07CA74FAu, 0x0A17BF46u, 0x2B06CD72u, 0x26DB06CEu,
    0x30BD5A0Au, 0x3D6091B6u, 0x1999B33Du, 0x14447881u, 0x02222445u, 0x0FFFEFF9u,
    0x2EEE9DCDu, 0x23335671u, 0x35550AB5u, 0x3888C109u, 0x2F4285F8u, 0x229F4E44u,
    0x34F91280u, 0x3924D93Cu, 0x1835AB08u, 0x15E860B4u, 0x038E3C70u, 0x0E53F7CCu,
    0x2AAAD547u, 0x27771EFBu, 0x3111423Fu, 0x3CCC8983u, 0x1DDDFBB7u, 0x1000300Bu,
    0x06666CCFu, 0x0BBBA773u, 0x24922486u, 0x294FEF3Au, 0x3F29B3FEu, 0x32F47842u,
    0x13E50A76u, 0x1E38C1CAu, 0x085E9D0Eu, 0x058356B2u, 0x217A7439u, 0x2CA7BF85u,
    0x3AC1E341u, 0x371C28FDu, 0x160D5AC9u, 0x1BD09175u, 0x0DB6CDB1u, 0x006B060Du,
    0x38E3C704u, 0x353E0CB8u, 0x2358507Cu, 0x2E859BC0u, 0x0F94E9F4u, 0x02492248u,
    0x142F7E8Cu, 0x19F2B530u, 0x3D0B97BBu, 0x30D65C07u, 0x26B000C3u, 0x2B6DCB7Fu,
    0x0A7CB94Bu, 0x07A172F7u, 0x11C72E33u, 0x1C1AE58Fu, 0x3333667Au, 0x3EEEADC6u,
    0x2888F102u, 0x25553ABEu, 0x0444488Au, 0x09998336u, 0x1FFFDFF2u, 0x1222144Eu,
    0x36DB36C5u, 0x3B06FD79u, 0x2D60A1BDu, 0x20BD6A01u, 0x01AC1835u, 0x0C71D389u,
    0x1A178F4Du, 0x17CA44F1u, 0x358306AFu, 0x385ECD13u, 0x2E3891D7u, 0x23E55A6Bu,
    0x02F4285Fu, 0x0F29E3E3u, 0x194FBF27u, 0x1492749Bu, 0x306B5610u, 0x3DB69DACu,
    0x2BD0C168u, 0x260D0AD4u, 0x071C78E0u, 0x0AC1B35Cu, 0x1CA7EF98u, 0x117A2424u,
    0x3E53A7D1u, 0x338E6C6Du, 0x25E830A9u, 0x2835FB15u, 0x09248921u, 0x04F9429Du,
    0x129F1E59u, 0x1F42D5E5u, 0x3BBBF76Eu, 0x36663CD2u, 0x20006016u, 0x2DDDABAAu,
    0x0CCCD99Eu, 0x01111222u, 0x17774EE6u, 0x1AAA855Au, 0x22224453u, 0x2FFF8FEFu,
    0x3999D32Bu, 0x34441897u, 0x15556AA3u, 0x1888A11Fu, 0x0EEEFDDBu, 0x03333667u,
    0x27CA14ECu, 0x2A17DF50u, 0x3C718394u, 0x31AC4828u, 0x10BD3A1Cu, 0x1D60F1A0u,
    0x0B06AD64u, 0x06DB66D8u, 0x29F2E52Du, 0x242F2E91u, 0x32497255u, 0x3F94B9E9u,
    0x1E85CBDDu, 0x13580061u, 0x053E5CA5u, 0x08E39719u, 0x2C1AB592u, 0x21C77E2Eu,
    0x37A122EAu, 0x3A7CE956u, 0x1B6D9B62u, 0x16B050DEu, 0x00D60C1Au, 0x0D0BC7A6u,
    0x1AC18357u, 0x171C48EBu, 0x017A142Fu, 0x0CA7DF93u, 0x2DB6ADA7u, 0x206B661Bu,
    0x360D3ADFu, 0x3BD0F163u, 0x1F29D3E8u, 0x12F41854u, 0x04924490u, 0x094F8F2Cu,
    0x285EFD18u, 0x258336A4u, 0x33E56A60u, 0x3E38A1DCu, 0x11112229u, 0x1CCCE995u,
    0x0AAAB551u, 0x07777EEDu, 0x26660CD9u, 0x2BBBC765u, 0x3DDD9BA1u, 0x3000501Du,
    0x14F97296u, 0x1924B92Au, 0x0F42E5EEu, 0x029F2E52u, 0x238E5C66u, 0x2E5397DAu,
    0x3835CB1Eu, 0x35E800A2u, 0x0D60C1ABu, 0x00BD0A17u, 0x16DB56D3u, 0x1B069D6Fu,
    0x3A17EF5Bu, 0x37CA24E7u, 0x21AC7823u, 0x2C71B39Fu, 0x08889114u, 0x05555AA8u,
    0x1333066Cu, 0x1EEECDD0u, 0x3FFFBFE4u, 0x32227458u, 0x2444289Cu, 0x2999E320u,
    0x06B060D5u, 0x0B6DAB69u, 0x1D0BF7ADu, 0x10D63C11u, 0x31C74E25u, 0x3C1A8599u,
    0x2A7CD95Du, 0x27A112E1u, 0x0358306Au, 0x0E85FBD6u, 0x18E3A712u, 0x153E6CAEu,
    0x342F1E9Au, 0x39F2D526u, 0x2F9489E2u, 0x2249425Eu,
};
inline uint32_t crcTileTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenSetDense: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TokenSetDense {
public:
    explicit TokenSetDense(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TokenSetDense() {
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

// VoiceRing: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class VoiceRing {
public:
    explicit VoiceRing(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~VoiceRing() {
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

// SpanSinkMt: ring of formatted log records; oldest overwritten when full.
class SpanSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchCursorOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class BatchCursorOrdered {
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

// LaneBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LaneBuffer {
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

// SocketTable: reflected CRC table for polynomial 0x04CDDAC5.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x00A57950u, 0x014AF2A0u, 0x01EF8BF0u, 0x0295E540u, 0x02309C10u,
    0x03DF17E0u, 0x037A6EB0u, 0x052BCA80u, 0x058EB3D0u, 0x04613820u, 0x04C44170u,
    0x07BE2FC0u, 0x071B5690u, 0x06F4DD60u, 0x0651A430u, 0x03CC208Bu, 0x036959DBu,
    0x0286D22Bu, 0x0223AB7Bu, 0x0159C5CBu, 0x01FCBC9Bu, 0x0013376Bu, 0x00B64E3Bu,
    0x06E7EA0Bu, 0x0642935Bu, 0x07AD18ABu, 0x070861FBu, 0x04720F4Bu, 0x04D7761Bu,
    0x0538FDEBu, 0x059D84BBu, 0x07984116u, 0x073D3846u, 0x06D2B3B6u, 0x0677CAE6u,
    0x050DA456u, 0x05A8DD06u, 0x044756F6u, 0x04E22FA6u, 0x02B38B96u, 0x0216F2C6u,
    0x03F97936u, 0x035C0066u, 0x00266ED6u, 0x00831786u, 0x016C9C76u, 0x01C9E526u,
    0x0454619Du, 0x04F118CDu, 0x051E933Du, 0x05BBEA6Du, 0x06C184DDu, 0x0664FD8Du,
    0x078B767Du, 0x072E0F2Du, 0x017FAB1Du, 0x01DAD24Du, 0x003559BDu, 0x009020EDu,
    0x03EA4E5Du, 0x034F370Du, 0x02A0BCFDu, 0x0205C5ADu, 0x06AB37A7u, 0x060E4EF7u,
    0x07E1C507u, 0x0744BC57u, 0x043ED2E7u, 0x049BABB7u, 0x05742047u, 0x05D15917u,
    0x0380FD27u, 0x03258477u, 0x02CA0F87u, 0x026F76D7u, 0x01151867u, 0x01B06137u,
    0x005FEAC7u, 0x00FA9397u, 0x0567172Cu, 0x05C26E7Cu, 0x042DE58Cu, 0x04889CDCu,
    0x07F2F26Cu, 0x07578B3Cu, 0x06B800CCu, 0x061D799Cu, 0x004CDDACu, 0x00E9A4FCu,
    0x01062F0Cu, 0x01A3565Cu, 0x02D938ECu, 0x027C41BCu, 0x0393CA4Cu, 0x0336B31Cu,
    0x013376B1u, 0x01960FE1u, 0x00798411u, 0x00DCFD41u, 0x03A693F1u, 0x0303EAA1u,
    0x02EC6151u, 0x02491801u, 0x0418BC31u, 0x04BDC561u, 0x05524E91u, 0x05F737C1u,
    0x068D5971u, 0x06282021u, 0x07C7ABD1u, 0x0762D281u, 0x02FF563Au, 0x025A2F6Au,
    0x03B5A49Au, 0x0310DDCAu, 0x006AB37Au, 0x00CFCA2Au, 0x012041DAu, 0x0185388Au,
    0x07D49CBAu, 0x0771E5EAu, 0x069E6E1Au, 0x063B174Au, 0x054179FAu, 0x05E400AAu,
    0x040B8B5Au, 0x04AEF20Au, 0x04CDDAC5u, 0x0468A395u, 0x05872865u, 0x05225135u,
    0x06583F85u, 0x06FD46D5u, 0x0712CD25u, 0x07B7B475u, 0x01E61045u, 0x01436915u,
    0x00ACE2E5u, 0x00099BB5u, 0x0373F505u, 0x03D68C55u, 0x023907A5u, 0x029C7EF5u,
    0x0701FA4Eu, 0x07A4831Eu, 0x064B08EEu, 0x06EE71BEu, 0x05941F0Eu, 0x0531665Eu,
    0x04DEEDAEu, 0x047B94FEu, 0x022A30CEu, 0x028F499Eu, 0x0360C26Eu, 0x03C5BB3Eu,
    0x00BFD58Eu, 0x001AACDEu, 0x01F5272Eu, 0x01505E7Eu, 0x03559BD3u, 0x03F0E283u,
    0x021F6973u, 0x02BA1023u, 0x01C07E93u, 0x016507C3u, 0x008A8C33u, 0x002FF563u,
    0x067E5153u, 0x06DB2803u, 0x0734A3F3u, 0x0791DAA3u, 0x04EBB413u, 0x044ECD43u,
    0x05A146B3u, 0x05043FE3u, 0x0099BB58u, 0x003CC208u, 0x01D349F8u, 0x017630A8u,
    0x020C5E18u, 0x02A92748u, 0x0346ACB8u, 0x03E3D5E8u, 0x05B271D8u, 0x05170888u,
    0x04F88378u, 0x045DFA28u, 0x07279498u, 0x0782EDC8u, 0x066D6638u, 0x06C81F68u,
    0x0266ED62u, 0x02C39432u, 0x032C1FC2u, 0x03896692u, 0x00F30822u, 0x00567172u,
    0x01B9FA82u, 0x011C83D2u, 0x074D27E2u, 0x07E85EB2u, 0x0607D542u, 0x06A2AC12u,
    0x05D8C2A2u, 0x057DBBF2u, 0x04923002u, 0x04374952u, 0x01AACDE9u, 0x010FB4B9u,
    0x00E03F49u, 0x00454619u, 0x033F28A9u, 0x039A51F9u, 0x0275DA09u, 0x02D0A359u,
    0x04810769u, 0x04247E39u, 0x05CBF5C9u, 0x056E8C99u, 0x0614E229u, 0x06B19B79u,
    0x075E1089u, 0x07FB69D9u, 0x05FEAC74u, 0x055BD524u, 0x04B45ED4u, 0x04112784u,
    0x076B4934u, 0x07CE3064u, 0x0621BB94u, 0x0684C2C4u, 0x00D566F4u, 0x00701FA4u,
    0x019F9454u, 0x013AED04u, 0x024083B4u, 0x02E5FAE4u, 0x030A7114u, 0x03AF0844u,
    0x06328CFFu, 0x0697F5AFu, 0x07787E5Fu, 0x07DD070Fu, 0x04A769BFu, 0x040210EFu,
    0x05ED9B1Fu, 0x0548E24Fu, 0x0319467Fu, 0x03BC3F2Fu, 0x0253B4DFu, 0x02F6CD8Fu,
    0x018CA33Fu, 0x0129DA6Fu, 0x00C6519Fu, 0x006328CFu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketListLinear: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketListLinear {
public:
    explicit TicketListLinear(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketListLinear() {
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

// NodeTableLocal: reflected CRC table for polynomial 0x98B0E515.
static const uint32_t kNodeTableLocal[256] = {
    0x00000000u, 0x32AC0091u, 0x65580122u, 0x57F401B3u, 0xCAB00244u, 0xF81C02D5u,
    0xAFE80366u, 0x9D4403F7u, 0xA401CEA3u, 0x96ADCE32u, 0xC159CF81u, 0xF3F5CF10u,
    0x6EB1CCE7u, 0x5C1DCC76u, 0x0BE9CDC5u, 0x3945CD54u, 0x7962576Du, 0x4BCE57FCu,
    0x1C3A564Fu, 0x2E9656DEu, 0xB3D25529u, 0x817E55B8u, 0xD68A540Bu, 0xE426549Au,
    0xDD6399CEu, 0xEFCF995Fu, 0xB83B98ECu, 0x8A97987Du, 0x17D39B8Au, 0x257F9B1Bu,
    0x728B9AA8u, 0x40279A39u, 0xF2C4AEDAu, 0xC068AE4Bu, 0x979CAFF8u, 0xA530AF69u,
    0x3874AC9Eu, 0x0AD8AC0Fu, 0x5D2CADBCu, 0x6F80AD2Du, 0x56C56079u, 0x646960E8u,
    0x339D615Bu, 0x013161CAu, 0x9C75623Du, 0xAED962ACu, 0xF92D631Fu, 0xCB81638Eu,
    0x8BA6F9B7u, 0xB90AF926u, 0xEEFEF895u, 0xDC52F804u, 0x4116FBF3u, 0x73BAFB62u,
    0x244EFAD1u, 0x16E2FA40u, 0x2FA73714u, 0x1D0B3785u, 0x4AFF3636u, 0x785336A7u,
    0xE5173550u, 0xD7BB35C1u, 0x804F3472u, 0xB2E334E3u, 0xD4E8979Fu, 0xE644970Eu,
    0xB1B096BDu, 0x831C962Cu, 0x1E5895DBu, 0x2CF4954Au, 0x7B0094F9u, 0x49AC9468u,
    0x70E9593Cu, 0x424559ADu, 0x15B1581Eu, 0x271D588Fu, 0xBA595B78u, 0x88F55BE9u,
    0xDF015A5Au, 0xEDAD5ACBu, 0xAD8AC0F2u, 0x9F26C063u, 0xC8D2C1D0u, 0xFA7EC141u,
    0x673AC2B6u, 0x5596C227u, 0x0262C394u, 0x30CEC305u, 0x098B0E51u, 0x3B270EC0u,
    0x6CD30F73u, 0x5E7F0FE2u, 0xC33B0C15u, 0xF1970C84u, 0xA6630D37u, 0x94CF0DA6u,
    0x262C3945u, 0x148039D4u, 0x43743867u, 0x71D838F6u, 0xEC9C3B01u, 0xDE303B90u,
    0x89C43A23u, 0xBB683AB2u, 0x822DF7E6u, 0xB081F777u, 0xE775F6C4u, 0xD5D9F655u,
    0x489DF5A2u, 0x7A31F533u, 0x2DC5F480u, 0x1F69F411u, 0x5F4E6E28u, 0x6DE26EB9u,
    0x3A166F0Au, 0x08BA6F9Bu, 0x95FE6C6Cu, 0xA7526CFDu, 0xF0A66D4Eu, 0xC20A6DDFu,
    0xFB4FA08Bu, 0xC9E3A01Au, 0x9E17A1A9u, 0xACBBA138u, 0x31FFA2CFu, 0x0353A25Eu,
    0x54A7A3EDu, 0x660BA37Cu, 0x98B0E515u, 0xAA1CE584u, 0xFDE8E437u, 0xCF44E4A6u,
    0x5200E751u, 0x60ACE7C0u, 0x3758E673u, 0x05F4E6E2u, 0x3CB12BB6u, 0x0E1D2B27u,
    0x59E92A94u, 0x6B452A05u, 0xF60129F2u, 0xC4AD2963u, 0x935928D0u, 0xA1F52841u,
    0xE1D2B278u, 0xD37EB2E9u, 0x848AB35Au, 0xB626B3CBu, 0x2B62B03Cu, 0x19CEB0ADu,
    0x4E3AB11Eu, 0x7C96B18Fu, 0x45D37CDBu, 0x777F7C4Au, 0x208B7DF9u, 0x12277D68u,
    0x8F637E9Fu, 0xBDCF7E0Eu, 0xEA3B7FBDu, 0xD8977F2Cu, 0x6A744BCFu, 0x58D84B5Eu,
    0x0F2C4AEDu, 0x3D804A7Cu, 0xA0C4498Bu, 0x9268491Au, 0xC59C48A9u, 0xF7304838u,
    0xCE75856Cu, 0xFCD985FDu, 0xAB2D844Eu, 0x998184DFu, 0x04C58728u, 0x366987B9u,
    0x619D860Au, 0x5331869Bu, 0x13161CA2u, 0x21BA1C33u, 0x764E1D80u, 0x44E21D11u,
    0xD9A61EE6u, 0xEB0A1E77u, 0xBCFE1FC4u, 0x8E521F55u, 0xB717D201u, 0x85BBD290u,
    0xD24FD323u, 0xE0E3D3B2u, 0x7DA7D045u, 0x4F0BD0D4u, 0x18FFD167u, 0x2A53D1F6u,
    0x4C58728Au, 0x7EF4721Bu, 0x290073A8u, 0x1BAC7339u, 0x86E870CEu, 0xB444705Fu,
    0xE3B071ECu, 0xD11C717Du, 0xE859BC29u, 0xDAF5BCB8u, 0x8D01BD0Bu, 0xBFADBD9Au,
    0x22E9BE6Du, 0x1045BEFCu, 0x47B1BF4Fu, 0x751DBFDEu, 0x353A25E7u, 0x07962576u,
    0x506224C5u, 0x62CE2454u, 0xFF8A27A3u, 0xCD262732u, 0x9AD22681u, 0xA87E2610u,
    0x913BEB44u, 0xA397EBD5u, 0xF463EA66u, 0xC6CFEAF7u, 0x5B8BE900u, 0x6927E991u,
    0x3ED3E822u, 0x0C7FE8B3u, 0xBE9CDC50u, 0x8C30DCC1u, 0xDBC4DD72u, 0xE968DDE3u,
    0x742CDE14u, 0x4680DE85u, 0x1174DF36u, 0x23D8DFA7u, 0x1A9D12F3u, 0x28311262u,
    0x7FC513D1u, 0x4D691340u, 0xD02D10B7u, 0xE2811026u, 0xB5751195u, 0x87D91104u,
    0xC7FE8B3Du, 0xF5528BACu, 0xA2A68A1Fu, 0x900A8A8Eu, 0x0D4E8979u, 0x3FE289E8u,
    0x6816885Bu, 0x5ABA88CAu, 0x63FF459Eu, 0x5153450Fu, 0x06A744BCu, 0x340B442Du,
    0xA94F47DAu, 0x9BE3474Bu, 0xCC1746F8u, 0xFEBB4669u,
};
inline uint32_t crcNodeTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeGridOrdered: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class NodeGridOrdered {
public:
    explicit NodeGridOrdered(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~NodeGridOrdered() {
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

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// ChannelTracker: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ChannelTracker {
public:
    explicit ChannelTracker(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ChannelTracker() {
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

// EpochTableLocal: reflected CRC table for polynomial 0x834672C5.
static const uint32_t kEpochTableLocal[256] = {
    0x00000000u, 0x177968E0u, 0x2EF2D1C0u, 0x398BB920u, 0x5DE5A380u, 0x4A9CCB60u,
    0x73177240u, 0x646E1AA0u, 0xBBCB4700u, 0xACB22FE0u, 0x953996C0u, 0x8240FE20u,
    0xE62EE480u, 0xF1578C60u, 0xC8DC3540u, 0xDFA55DA0u, 0x711A6B8Bu, 0x6663036Bu,
    0x5FE8BA4Bu, 0x4891D2ABu, 0x2CFFC80Bu, 0x3B86A0EBu, 0x020D19CBu, 0x1574712Bu,
    0xCAD12C8Bu, 0xDDA8446Bu, 0xE423FD4Bu, 0xF35A95ABu, 0x97348F0Bu, 0x804DE7EBu,
    0xB9C65ECBu, 0xAEBF362Bu, 0xE234D716u, 0xF54DBFF6u, 0xCCC606D6u, 0xDBBF6E36u,
    0xBFD17496u, 0xA8A81C76u, 0x9123A556u, 0x865ACDB6u, 0x59FF9016u, 0x4E86F8F6u,
    0x770D41D6u, 0x60742936u, 0x041A3396u, 0x13635B76u, 0x2AE8E256u, 0x3D918AB6u,
    0x932EBC9Du, 0x8457D47Du, 0xBDDC6D5Du, 0xAAA505BDu, 0xCECB1F1Du, 0xD9B277FDu,
    0xE039CEDDu, 0xF740A63Du, 0x28E5FB9Du, 0x3F9C937Du, 0x06172A5Du, 0x116E42BDu,
    0x7500581Du, 0x627930FDu, 0x5BF289DDu, 0x4C8BE13Du, 0xC2E54BA7u, 0xD59C2347u,
    0xEC179A67u, 0xFB6EF287u, 0x9F00E827u, 0x887980C7u, 0xB1F239E7u, 0xA68B5107u,
    0x792E0CA7u, 0x6E576447u, 0x57DCDD67u, 0x40A5B587u, 0x24CBAF27u, 0x33B2C7C7u,
    0x0A397EE7u, 0x1D401607u, 0xB3FF202Cu, 0xA48648CCu, 0x9D0DF1ECu, 0x8A74990Cu,
    0xEE1A83ACu, 0xF963EB4Cu, 0xC0E8526Cu, 0xD7913A8Cu, 0x0834672Cu, 0x1F4D0FCCu,
    0x26C6B6ECu, 0x31BFDE0Cu, 0x55D1C4ACu, 0x42A8AC4Cu, 0x7B23156Cu, 0x6C5A7D8Cu,
    0x20D19CB1u, 0x37A8F451u, 0x0E234D71u, 0x195A2591u, 0x7D343F31u, 0x6A4D57D1u,
    0x53C6EEF1u, 0x44BF8611u, 0x9B1ADBB1u, 0x8C63B351u, 0xB5E80A71u, 0xA2916291u,
    0xC6FF7831u, 0xD18610D1u, 0xE80DA9F1u, 0xFF74C111u, 0x51CBF73Au, 0x46B29FDAu,
    0x7F3926FAu, 0x68404E1Au, 0x0C2E54BAu, 0x1B573C5Au, 0x22DC857Au, 0x35A5ED9Au,
    0xEA00B03Au, 0xFD79D8DAu, 0xC4F261FAu, 0xD38B091Au, 0xB7E513BAu, 0xA09C7B5Au,
    0x9917C27Au, 0x8E6EAA9Au, 0x834672C5u, 0x943F1A25u, 0xADB4A305u, 0xBACDCBE5u,
    0xDEA3D145u, 0xC9DAB9A5u, 0xF0510085u, 0xE7286865u, 0x388D35C5u, 0x2FF45D25u,
    0x167FE405u, 0x01068CE5u, 0x65689645u, 0x7211FEA5u, 0x4B9A4785u, 0x5CE32F65u,
    0xF25C194Eu, 0xE52571AEu, 0xDCAEC88Eu, 0xCBD7A06Eu, 0xAFB9BACEu, 0xB8C0D22Eu,
    0x814B6B0Eu, 0x963203EEu, 0x49975E4Eu, 0x5EEE36AEu, 0x67658F8Eu, 0x701CE76Eu,
    0x1472FDCEu, 0x030B952Eu, 0x3A802C0Eu, 0x2DF944EEu, 0x6172A5D3u, 0x760BCD33u,
    0x4F807413u, 0x58F91CF3u, 0x3C970653u, 0x2BEE6EB3u, 0x1265D793u, 0x051CBF73u,
    0xDAB9E2D3u, 0xCDC08A33u, 0xF44B3313u, 0xE3325BF3u, 0x875C4153u, 0x902529B3u,
    0xA9AE9093u, 0xBED7F873u, 0x1068CE58u, 0x0711A6B8u, 0x3E9A1F98u, 0x29E37778u,
    0x4D8D6DD8u, 0x5AF40538u, 0x637FBC18u, 0x7406D4F8u, 0xABA38958u, 0xBCDAE1B8u,
    0x85515898u, 0x92283078u, 0xF6462AD8u, 0xE13F4238u, 0xD8B4FB18u, 0xCFCD93F8u,
    0x41A33962u, 0x56DA5182u, 0x6F51E8A2u, 0x78288042u, 0x1C469AE2u, 0x0B3FF202u,
    0x32B44B22u, 0x25CD23C2u, 0xFA687E62u, 0xED111682u, 0xD49AAFA2u, 0xC3E3C742u,
    0xA78DDDE2u, 0xB0F4B502u, 0x897F0C22u, 0x9E0664C2u, 0x30B952E9u, 0x27C03A09u,
    0x1E4B8329u, 0x0932EBC9u, 0x6D5CF169u, 0x7A259989u, 0x43AE20A9u, 0x54D74849u,
    0x8B7215E9u, 0x9C0B7D09u, 0xA580C429u, 0xB2F9ACC9u, 0xD697B669u, 0xC1EEDE89u,
    0xF86567A9u, 0xEF1C0F49u, 0xA397EE74u, 0xB4EE8694u, 0x8D653FB4u, 0x9A1C5754u,
    0xFE724DF4u, 0xE90B2514u, 0xD0809C34u, 0xC7F9F4D4u, 0x185CA974u, 0x0F25C194u,
    0x36AE78B4u, 0x21D71054u, 0x45B90AF4u, 0x52C06214u, 0x6B4BDB34u, 0x7C32B3D4u,
    0xD28D85FFu, 0xC5F4ED1Fu, 0xFC7F543Fu, 0xEB063CDFu, 0x8F68267Fu, 0x98114E9Fu,
    0xA19AF7BFu, 0xB6E39F5Fu, 0x6946C2FFu, 0x7E3FAA1Fu, 0x47B4133Fu, 0x50CD7BDFu,
    0x34A3617Fu, 0x23DA099Fu, 0x1A51B0BFu, 0x0D28D85Fu,
};
inline uint32_t crcEpochTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleWriterLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandleWriterLocal {
public:
    explicit HandleWriterLocal(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandleWriterLocal() {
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

// SocketIndex: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SocketIndex {
public:
    explicit SocketIndex(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SocketIndex() {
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

// HandleHeapLite: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandleHeapLite {
public:
    explicit HandleHeapLite(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandleHeapLite() {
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

// ChannelSamplerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ChannelSamplerEx {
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
