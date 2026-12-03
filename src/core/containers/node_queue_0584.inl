// src/core/containers/node_queue_0584.inl
// ath engine 41.30-beta -- core/containers
#include <cstddef>
#include <vector>
#include <cmath>
#include <new>
#include <condition_variable>
#include <algorithm>
#include <memory>
#include <mutex>
#include <cstdlib>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_0584 = "41.30-beta";

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// LaneArenaPacked: fixed-size block pool with an intrusive free list.
class LaneArenaPacked {
public:
    explicit LaneArenaPacked(size_t blockSize = 48, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~LaneArenaPacked() { for (void* c : chunks_) std::free(c); }
    LaneArenaPacked(const LaneArenaPacked&) = delete;
    LaneArenaPacked& operator=(const LaneArenaPacked&) = delete;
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

// FenceWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FenceWindow {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneList: vector with 8 inline slots before it touches the heap.
template <typename T>
class BoneList {
public:
    BoneList() : data_(inline_()), size_(0), cap_(8) {}
    ~BoneList() { clear(); if (data_ != inline_()) std::free(data_); }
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

// CellTableFast: reflected CRC table for polynomial 0xC1F9CCA9.
static const uint32_t kCellTableFast[256] = {
    0x00000000u, 0x99EF1FD3u, 0xB02DA6F5u, 0x29C2B926u, 0xE3A8D4B9u, 0x7A47CB6Au,
    0x5385724Cu, 0xCA6A6D9Fu, 0x44A23021u, 0xDD4D2FF2u, 0xF48F96D4u, 0x6D608907u,
    0xA70AE498u, 0x3EE5FB4Bu, 0x1727426Du, 0x8EC85DBEu, 0x89446042u, 0x10AB7F91u,
    0x3969C6B7u, 0xA086D964u, 0x6AECB4FBu, 0xF303AB28u, 0xDAC1120Eu, 0x432E0DDDu,
    0xCDE65063u, 0x54094FB0u, 0x7DCBF696u, 0xE424E945u, 0x2E4E84DAu, 0xB7A19B09u,
    0x9E63222Fu, 0x078C3DFCu, 0x917B59D7u, 0x08944604u, 0x2156FF22u, 0xB8B9E0F1u,
    0x72D38D6Eu, 0xEB3C92BDu, 0xC2FE2B9Bu, 0x5B113448u, 0xD5D969F6u, 0x4C367625u,
    0x65F4CF03u, 0xFC1BD0D0u, 0x3671BD4Fu, 0xAF9EA29Cu, 0x865C1BBAu, 0x1FB30469u,
    0x183F3995u, 0x81D02646u, 0xA8129F60u, 0x31FD80B3u, 0xFB97ED2Cu, 0x6278F2FFu,
    0x4BBA4BD9u, 0xD255540Au, 0x5C9D09B4u, 0xC5721667u, 0xECB0AF41u, 0x755FB092u,
    0xBF35DD0Du, 0x26DAC2DEu, 0x0F187BF8u, 0x96F7642Bu, 0xA1052AFDu, 0x38EA352Eu,
    0x11288C08u, 0x88C793DBu, 0x42ADFE44u, 0xDB42E197u, 0xF28058B1u, 0x6B6F4762u,
    0xE5A71ADCu, 0x7C48050Fu, 0x558ABC29u, 0xCC65A3FAu, 0x060FCE65u, 0x9FE0D1B6u,
    0xB6226890u, 0x2FCD7743u, 0x28414ABFu, 0xB1AE556Cu, 0x986CEC4Au, 0x0183F399u,
    0xCBE99E06u, 0x520681D5u, 0x7BC438F3u, 0xE22B2720u, 0x6CE37A9Eu, 0xF50C654Du,
    0xDCCEDC6Bu, 0x4521C3B8u, 0x8F4BAE27u, 0x16A4B1F4u, 0x3F6608D2u, 0xA6891701u,
    0x307E732Au, 0xA9916CF9u, 0x8053D5DFu, 0x19BCCA0Cu, 0xD3D6A793u, 0x4A39B840u,
    0x63FB0166u, 0xFA141EB5u, 0x74DC430Bu, 0xED335CD8u, 0xC4F1E5FEu, 0x5D1EFA2Du,
    0x977497B2u, 0x0E9B8861u, 0x27593147u, 0xBEB62E94u, 0xB93A1368u, 0x20D50CBBu,
    0x0917B59Du, 0x90F8AA4Eu, 0x5A92C7D1u, 0xC37DD802u, 0xEABF6124u, 0x73507EF7u,
    0xFD982349u, 0x64773C9Au, 0x4DB585BCu, 0xD45A9A6Fu, 0x1E30F7F0u, 0x87DFE823u,
    0xAE1D5105u, 0x37F24ED6u, 0xC1F9CCA9u, 0x5816D37Au, 0x71D46A5Cu, 0xE83B758Fu,
    0x22511810u, 0xBBBE07C3u, 0x927CBEE5u, 0x0B93A136u, 0x855BFC88u, 0x1CB4E35Bu,
    0x35765A7Du, 0xAC9945AEu, 0x66F32831u, 0xFF1C37E2u, 0xD6DE8EC4u, 0x4F319117u,
    0x48BDACEBu, 0xD152B338u, 0xF8900A1Eu, 0x617F15CDu, 0xAB157852u, 0x32FA6781u,
    0x1B38DEA7u, 0x82D7C174u, 0x0C1F9CCAu, 0x95F08319u, 0xBC323A3Fu, 0x25DD25ECu,
    0xEFB74873u, 0x765857A0u, 0x5F9AEE86u, 0xC675F155u, 0x5082957Eu, 0xC96D8AADu,
    0xE0AF338Bu, 0x79402C58u, 0xB32A41C7u, 0x2AC55E14u, 0x0307E732u, 0x9AE8F8E1u,
    0x1420A55Fu, 0x8DCFBA8Cu, 0xA40D03AAu, 0x3DE21C79u, 0xF78871E6u, 0x6E676E35u,
    0x47A5D713u, 0xDE4AC8C0u, 0xD9C6F53Cu, 0x4029EAEFu, 0x69EB53C9u, 0xF0044C1Au,
    0x3A6E2185u, 0xA3813E56u, 0x8A438770u, 0x13AC98A3u, 0x9D64C51Du, 0x048BDACEu,
    0x2D4963E8u, 0xB4A67C3Bu, 0x7ECC11A4u, 0xE7230E77u, 0xCEE1B751u, 0x570EA882u,
    0x60FCE654u, 0xF913F987u, 0xD0D140A1u, 0x493E5F72u, 0x835432EDu, 0x1ABB2D3Eu,
    0x33799418u, 0xAA968BCBu, 0x245ED675u, 0xBDB1C9A6u, 0x94737080u, 0x0D9C6F53u,
    0xC7F602CCu, 0x5E191D1Fu, 0x77DBA439u, 0xEE34BBEAu, 0xE9B88616u, 0x705799C5u,
    0x599520E3u, 0xC07A3F30u, 0x0A1052AFu, 0x93FF4D7Cu, 0xBA3DF45Au, 0x23D2EB89u,
    0xAD1AB637u, 0x34F5A9E4u, 0x1D3710C2u, 0x84D80F11u, 0x4EB2628Eu, 0xD75D7D5Du,
    0xFE9FC47Bu, 0x6770DBA8u, 0xF187BF83u, 0x6868A050u, 0x41AA1976u, 0xD84506A5u,
    0x122F6B3Au, 0x8BC074E9u, 0xA202CDCFu, 0x3BEDD21Cu, 0xB5258FA2u, 0x2CCA9071u,
    0x05082957u, 0x9CE73684u, 0x568D5B1Bu, 0xCF6244C8u, 0xE6A0FDEEu, 0x7F4FE23Du,
    0x78C3DFC1u, 0xE12CC012u, 0xC8EE7934u, 0x510166E7u, 0x9B6B0B78u, 0x028414ABu,
    0x2B46AD8Du, 0xB2A9B25Eu, 0x3C61EFE0u, 0xA58EF033u, 0x8C4C4915u, 0x15A356C6u,
    0xDFC93B59u, 0x4626248Au, 0x6FE49DACu, 0xF60B827Fu,
};
inline uint32_t crcCellTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
