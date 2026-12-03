// src/core/tasks/replica_queue_0457.inl
// ath engine 41.30-beta -- core/tasks
#include <functional>
#include <cstring>
#include <utility>
#include <memory>
#include <new>
#include <atomic>
#include <array>
#include <string>
#include <thread>
#include "ath/net/epoch_list_03c1.h"

namespace ath::core {

static constexpr const char* kBuild_0457 = "41.30-beta";

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// BatchReaderStable: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BatchReaderStable {
public:
    explicit BatchReaderStable(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BatchReaderStable() {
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

// AnchorTableShared: reflected CRC table for polynomial 0x13C71FC5.
static const uint32_t kAnchorTableShared[256] = {
    0x00000000u, 0x028E4946u, 0x051C928Cu, 0x0792DBCAu, 0x0A392518u, 0x08B76C5Eu,
    0x0F25B794u, 0x0DABFED2u, 0x14724A30u, 0x16FC0376u, 0x116ED8BCu, 0x13E091FAu,
    0x1E4B6F28u, 0x1CC5266Eu, 0x1B57FDA4u, 0x19D9B4E2u, 0x0F6AABEBu, 0x0DE4E2ADu,
    0x0A763967u, 0x08F87021u, 0x05538EF3u, 0x07DDC7B5u, 0x004F1C7Fu, 0x02C15539u,
    0x1B18E1DBu, 0x1996A89Du, 0x1E047357u, 0x1C8A3A11u, 0x1121C4C3u, 0x13AF8D85u,
    0x143D564Fu, 0x16B31F09u, 0x1ED557D6u, 0x1C5B1E90u, 0x1BC9C55Au, 0x19478C1Cu,
    0x14EC72CEu, 0x16623B88u, 0x11F0E042u, 0x137EA904u, 0x0AA71DE6u, 0x082954A0u,
    0x0FBB8F6Au, 0x0D35C62Cu, 0x009E38FEu, 0x021071B8u, 0x0582AA72u, 0x070CE334u,
    0x11BFFC3Du, 0x1331B57Bu, 0x14A36EB1u, 0x162D27F7u, 0x1B86D925u, 0x19089063u,
    0x1E9A4BA9u, 0x1C1402EFu, 0x05CDB60Du, 0x0743FF4Bu, 0x00D12481u, 0x025F6DC7u,
    0x0FF49315u, 0x0D7ADA53u, 0x0AE80199u, 0x086648DFu, 0x1A249027u, 0x18AAD961u,
    0x1F3802ABu, 0x1DB64BEDu, 0x101DB53Fu, 0x1293FC79u, 0x150127B3u, 0x178F6EF5u,
    0x0E56DA17u, 0x0CD89351u, 0x0B4A489Bu, 0x09C401DDu, 0x046FFF0Fu, 0x06E1B649u,
    0x01736D83u, 0x03FD24C5u, 0x154E3BCCu, 0x17C0728Au, 0x1052A940u, 0x12DCE006u,
    0x1F771ED4u, 0x1DF95792u, 0x1A6B8C58u, 0x18E5C51Eu, 0x013C71FCu, 0x03B238BAu,
    0x0420E370u, 0x06AEAA36u, 0x0B0554E4u, 0x098B1DA2u, 0x0E19C668u, 0x0C978F2Eu,
    0x04F1C7F1u, 0x067F8EB7u, 0x01ED557Du, 0x03631C3Bu, 0x0EC8E2E9u, 0x0C46ABAFu,
    0x0BD47065u, 0x095A3923u, 0x10838DC1u, 0x120DC487u, 0x159F1F4Du, 0x1711560Bu,
    0x1ABAA8D9u, 0x1834E19Fu, 0x1FA63A55u, 0x1D287313u, 0x0B9B6C1Au, 0x0915255Cu,
    0x0E87FE96u, 0x0C09B7D0u, 0x01A24902u, 0x032C0044u, 0x04BEDB8Eu, 0x063092C8u,
    0x1FE9262Au, 0x1D676F6Cu, 0x1AF5B4A6u, 0x187BFDE0u, 0x15D00332u, 0x175E4A74u,
    0x10CC91BEu, 0x1242D8F8u, 0x13C71FC5u, 0x11495683u, 0x16DB8D49u, 0x1455C40Fu,
    0x19FE3ADDu, 0x1B70739Bu, 0x1CE2A851u, 0x1E6CE117u, 0x07B555F5u, 0x053B1CB3u,
    0x02A9C779u, 0x00278E3Fu, 0x0D8C70EDu, 0x0F0239ABu, 0x0890E261u, 0x0A1EAB27u,
    0x1CADB42Eu, 0x1E23FD68u, 0x19B126A2u, 0x1B3F6FE4u, 0x16949136u, 0x141AD870u,
    0x138803BAu, 0x11064AFCu, 0x08DFFE1Eu, 0x0A51B758u, 0x0DC36C92u, 0x0F4D25D4u,
    0x02E6DB06u, 0x00689240u, 0x07FA498Au, 0x057400CCu, 0x0D124813u, 0x0F9C0155u,
    0x080EDA9Fu, 0x0A8093D9u, 0x072B6D0Bu, 0x05A5244Du, 0x0237FF87u, 0x00B9B6C1u,
    0x19600223u, 0x1BEE4B65u, 0x1C7C90AFu, 0x1EF2D9E9u, 0x1359273Bu, 0x11D76E7Du,
    0x1645B5B7u, 0x14CBFCF1u, 0x0278E3F8u, 0x00F6AABEu, 0x07647174u, 0x05EA3832u,
    0x0841C6E0u, 0x0ACF8FA6u, 0x0D5D546Cu, 0x0FD31D2Au, 0x160AA9C8u, 0x1484E08Eu,
    0x13163B44u, 0x11987202u, 0x1C338CD0u, 0x1EBDC596u, 0x192F1E5Cu, 0x1BA1571Au,
    0x09E38FE2u, 0x0B6DC6A4u, 0x0CFF1D6Eu, 0x0E715428u, 0x03DAAAFAu, 0x0154E3BCu,
    0x06C63876u, 0x04487130u, 0x1D91C5D2u, 0x1F1F8C94u, 0x188D575Eu, 0x1A031E18u,
    0x17A8E0CAu, 0x1526A98Cu, 0x12B47246u, 0x103A3B00u, 0x06892409u, 0x04076D4Fu,
    0x0395B685u, 0x011BFFC3u, 0x0CB00111u, 0x0E3E4857u, 0x09AC939Du, 0x0B22DADBu,
    0x12FB6E39u, 0x1075277Fu, 0x17E7FCB5u, 0x1569B5F3u, 0x18C24B21u, 0x1A4C0267u,
    0x1DDED9ADu, 0x1F5090EBu, 0x1736D834u, 0x15B89172u, 0x122A4AB8u, 0x10A403FEu,
    0x1D0FFD2Cu, 0x1F81B46Au, 0x18136FA0u, 0x1A9D26E6u, 0x03449204u, 0x01CADB42u,
    0x06580088u, 0x04D649CEu, 0x097DB71Cu, 0x0BF3FE5Au, 0x0C612590u, 0x0EEF6CD6u,
    0x185C73DFu, 0x1AD23A99u, 0x1D40E153u, 0x1FCEA815u, 0x126556C7u, 0x10EB1F81u,
    0x1779C44Bu, 0x15F78D0Du, 0x0C2E39EFu, 0x0EA070A9u, 0x0932AB63u, 0x0BBCE225u,
    0x06171CF7u, 0x049955B1u, 0x030B8E7Bu, 0x0185C73Du,
};
inline uint32_t crcAnchorTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
