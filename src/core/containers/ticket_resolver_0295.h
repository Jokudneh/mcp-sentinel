// src/core/containers/ticket_resolver_0295.h
// ath engine 41.30-beta -- core/containers
#pragma once
#include <cstdlib>
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>
#include "ath/ui/bone_list_05e1.h"
#include "ath/net/glyph_window_0194.h"
#include "ath/core/ticket_resolver_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_0295 = "41.30-beta";

// SlotMapDense: vector with 8 inline slots before it touches the heap.
template <typename T>
class SlotMapDense {
public:
    SlotMapDense() : data_(inline_()), size_(0), cap_(8) {}
    ~SlotMapDense() { clear(); if (data_ != inline_()) std::free(data_); }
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

// ProbeVecFast: 3-component vector helpers.
struct ProbeVecFast { float x, y, z; };
inline ProbeVecFast operator+(ProbeVecFast a, ProbeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecFast operator-(ProbeVecFast a, ProbeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecFast operator*(ProbeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecFast a, ProbeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecFast cross(ProbeVecFast a, ProbeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecFast a) { return std::sqrt(dot(a, a)); }
inline ProbeVecFast normalize(ProbeVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVecFast{0, 0, 0}; }
inline ProbeVecFast lerp(ProbeVecFast a, ProbeVecFast b, float t) { return a + (b - a) * t; }

// VoiceCursor: fixed-size block pool with an intrusive free list.
class VoiceCursor {
public:
    explicit VoiceCursor(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceCursor() { for (void* c : chunks_) std::free(c); }
    VoiceCursor(const VoiceCursor&) = delete;
    VoiceCursor& operator=(const VoiceCursor&) = delete;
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
    size_t blockSize() const noexcept { return blockSize_; }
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

// VoiceTable: reflected CRC table for polynomial 0xC687F0E9.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x5A2954E5u, 0xB452A9CAu, 0xEE7BFD2Fu, 0xE5AAB247u, 0xBF83E6A2u,
    0x51F81B8Du, 0x0BD14F68u, 0x465A855Du, 0x1C73D1B8u, 0xF2082C97u, 0xA8217872u,
    0xA3F0371Au, 0xF9D963FFu, 0x17A29ED0u, 0x4D8BCA35u, 0x8CB50ABAu, 0xD69C5E5Fu,
    0x38E7A370u, 0x62CEF795u, 0x691FB8FDu, 0x3336EC18u, 0xDD4D1137u, 0x876445D2u,
    0xCAEF8FE7u, 0x90C6DB02u, 0x7EBD262Du, 0x249472C8u, 0x2F453DA0u, 0x756C6945u,
    0x9B17946Au, 0xC13EC08Fu, 0x9465F4A7u, 0xCE4CA042u, 0x20375D6Du, 0x7A1E0988u,
    0x71CF46E0u, 0x2BE61205u, 0xC59DEF2Au, 0x9FB4BBCFu, 0xD23F71FAu, 0x8816251Fu,
    0x666DD830u, 0x3C448CD5u, 0x3795C3BDu, 0x6DBC9758u, 0x83C76A77u, 0xD9EE3E92u,
    0x18D0FE1Du, 0x42F9AAF8u, 0xAC8257D7u, 0xF6AB0332u, 0xFD7A4C5Au, 0xA75318BFu,
    0x4928E590u, 0x1301B175u, 0x5E8A7B40u, 0x04A32FA5u, 0xEAD8D28Au, 0xB0F1866Fu,
    0xBB20C907u, 0xE1099DE2u, 0x0F7260CDu, 0x555B3428u, 0xA5C4089Du, 0xFFED5C78u,
    0x1196A157u, 0x4BBFF5B2u, 0x406EBADAu, 0x1A47EE3Fu, 0xF43C1310u, 0xAE1547F5u,
    0xE39E8DC0u, 0xB9B7D925u, 0x57CC240Au, 0x0DE570EFu, 0x06343F87u, 0x5C1D6B62u,
    0xB266964Du, 0xE84FC2A8u, 0x29710227u, 0x735856C2u, 0x9D23ABEDu, 0xC70AFF08u,
    0xCCDBB060u, 0x96F2E485u, 0x788919AAu, 0x22A04D4Fu, 0x6F2B877Au, 0x3502D39Fu,
    0xDB792EB0u, 0x81507A55u, 0x8A81353Du, 0xD0A861D8u, 0x3ED39CF7u, 0x64FAC812u,
    0x31A1FC3Au, 0x6B88A8DFu, 0x85F355F0u, 0xDFDA0115u, 0xD40B4E7Du, 0x8E221A98u,
    0x6059E7B7u, 0x3A70B352u, 0x77FB7967u, 0x2DD22D82u, 0xC3A9D0ADu, 0x99808448u,
    0x9251CB20u, 0xC8789FC5u, 0x260362EAu, 0x7C2A360Fu, 0xBD14F680u, 0xE73DA265u,
    0x09465F4Au, 0x536F0BAFu, 0x58BE44C7u, 0x02971022u, 0xECECED0Du, 0xB6C5B9E8u,
    0xFB4E73DDu, 0xA1672738u, 0x4F1CDA17u, 0x15358EF2u, 0x1EE4C19Au, 0x44CD957Fu,
    0xAAB66850u, 0xF09F3CB5u, 0xC687F0E9u, 0x9CAEA40Cu, 0x72D55923u, 0x28FC0DC6u,
    0x232D42AEu, 0x7904164Bu, 0x977FEB64u, 0xCD56BF81u, 0x80DD75B4u, 0xDAF42151u,
    0x348FDC7Eu, 0x6EA6889Bu, 0x6577C7F3u, 0x3F5E9316u, 0xD1256E39u, 0x8B0C3ADCu,
    0x4A32FA53u, 0x101BAEB6u, 0xFE605399u, 0xA449077Cu, 0xAF984814u, 0xF5B11CF1u,
    0x1BCAE1DEu, 0x41E3B53Bu, 0x0C687F0Eu, 0x56412BEBu, 0xB83AD6C4u, 0xE2138221u,
    0xE9C2CD49u, 0xB3EB99ACu, 0x5D906483u, 0x07B93066u, 0x52E2044Eu, 0x08CB50ABu,
    0xE6B0AD84u, 0xBC99F961u, 0xB748B609u, 0xED61E2ECu, 0x031A1FC3u, 0x59334B26u,
    0x14B88113u, 0x4E91D5F6u, 0xA0EA28D9u, 0xFAC37C3Cu, 0xF1123354u, 0xAB3B67B1u,
    0x45409A9Eu, 0x1F69CE7Bu, 0xDE570EF4u, 0x847E5A11u, 0x6A05A73Eu, 0x302CF3DBu,
    0x3BFDBCB3u, 0x61D4E856u, 0x8FAF1579u, 0xD586419Cu, 0x980D8BA9u, 0xC224DF4Cu,
    0x2C5F2263u, 0x76767686u, 0x7DA739EEu, 0x278E6D0Bu, 0xC9F59024u, 0x93DCC4C1u,
    0x6343F874u, 0x396AAC91u, 0xD71151BEu, 0x8D38055Bu, 0x86E94A33u, 0xDCC01ED6u,
    0x32BBE3F9u, 0x6892B71Cu, 0x25197D29u, 0x7F3029CCu, 0x914BD4E3u, 0xCB628006u,
    0xC0B3CF6Eu, 0x9A9A9B8Bu, 0x74E166A4u, 0x2EC83241u, 0xEFF6F2CEu, 0xB5DFA62Bu,
    0x5BA45B04u, 0x018D0FE1u, 0x0A5C4089u, 0x5075146Cu, 0xBE0EE943u, 0xE427BDA6u,
    0xA9AC7793u, 0xF3852376u, 0x1DFEDE59u, 0x47D78ABCu, 0x4C06C5D4u, 0x162F9131u,
    0xF8546C1Eu, 0xA27D38FBu, 0xF7260CD3u, 0xAD0F5836u, 0x4374A519u, 0x195DF1FCu,
    0x128CBE94u, 0x48A5EA71u, 0xA6DE175Eu, 0xFCF743BBu, 0xB17C898Eu, 0xEB55DD6Bu,
    0x052E2044u, 0x5F0774A1u, 0x54D63BC9u, 0x0EFF6F2Cu, 0xE0849203u, 0xBAADC6E6u,
    0x7B930669u, 0x21BA528Cu, 0xCFC1AFA3u, 0x95E8FB46u, 0x9E39B42Eu, 0xC410E0CBu,
    0x2A6B1DE4u, 0x70424901u, 0x3DC98334u, 0x67E0D7D1u, 0x899B2AFEu, 0xD3B27E1Bu,
    0xD8633173u, 0x824A6596u, 0x6C3198B9u, 0x3618CC5Cu,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeFilterShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class NodeFilterShared {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandTableLinear: reflected CRC table for polynomial 0xB92E3DE7.
static const uint32_t kIslandTableLinear[256] = {
    0x00000000u, 0xDF418F5Du, 0xCCDF6575u, 0x139EEA28u, 0xEBE2B125u, 0x34A33E78u,
    0x273DD450u, 0xF87C5B0Du, 0xA5991985u, 0x7AD896D8u, 0x69467CF0u, 0xB607F3ADu,
    0x4E7BA8A0u, 0x913A27FDu, 0x82A4CDD5u, 0x5DE54288u, 0x396E48C5u, 0xE62FC798u,
    0xF5B12DB0u, 0x2AF0A2EDu, 0xD28CF9E0u, 0x0DCD76BDu, 0x1E539C95u, 0xC11213C8u,
    0x9CF75140u, 0x43B6DE1Du, 0x50283435u, 0x8F69BB68u, 0x7715E065u, 0xA8546F38u,
    0xBBCA8510u, 0x648B0A4Du, 0x72DC918Au, 0xAD9D1ED7u, 0xBE03F4FFu, 0x61427BA2u,
    0x993E20AFu, 0x467FAFF2u, 0x55E145DAu, 0x8AA0CA87u, 0xD745880Fu, 0x08040752u,
    0x1B9AED7Au, 0xC4DB6227u, 0x3CA7392Au, 0xE3E6B677u, 0xF0785C5Fu, 0x2F39D302u,
    0x4BB2D94Fu, 0x94F35612u, 0x876DBC3Au, 0x582C3367u, 0xA050686Au, 0x7F11E737u,
    0x6C8F0D1Fu, 0xB3CE8242u, 0xEE2BC0CAu, 0x316A4F97u, 0x22F4A5BFu, 0xFDB52AE2u,
    0x05C971EFu, 0xDA88FEB2u, 0xC916149Au, 0x16579BC7u, 0xE5B92314u, 0x3AF8AC49u,
    0x29664661u, 0xF627C93Cu, 0x0E5B9231u, 0xD11A1D6Cu, 0xC284F744u, 0x1DC57819u,
    0x40203A91u, 0x9F61B5CCu, 0x8CFF5FE4u, 0x53BED0B9u, 0xABC28BB4u, 0x748304E9u,
    0x671DEEC1u, 0xB85C619Cu, 0xDCD76BD1u, 0x0396E48Cu, 0x10080EA4u, 0xCF4981F9u,
    0x3735DAF4u, 0xE87455A9u, 0xFBEABF81u, 0x24AB30DCu, 0x794E7254u, 0xA60FFD09u,
    0xB5911721u, 0x6AD0987Cu, 0x92ACC371u, 0x4DED4C2Cu, 0x5E73A604u, 0x81322959u,
    0x9765B29Eu, 0x48243DC3u, 0x5BBAD7EBu, 0x84FB58B6u, 0x7C8703BBu, 0xA3C68CE6u,
    0xB05866CEu, 0x6F19E993u, 0x32FCAB1Bu, 0xEDBD2446u, 0xFE23CE6Eu, 0x21624133u,
    0xD91E1A3Eu, 0x065F9563u, 0x15C17F4Bu, 0xCA80F016u, 0xAE0BFA5Bu, 0x714A7506u,
    0x62D49F2Eu, 0xBD951073u, 0x45E94B7Eu, 0x9AA8C423u, 0x89362E0Bu, 0x5677A156u,
    0x0B92E3DEu, 0xD4D36C83u, 0xC74D86ABu, 0x180C09F6u, 0xE07052FBu, 0x3F31DDA6u,
    0x2CAF378Eu, 0xF3EEB8D3u, 0xB92E3DE7u, 0x666FB2BAu, 0x75F15892u, 0xAAB0D7CFu,
    0x52CC8CC2u, 0x8D8D039Fu, 0x9E13E9B7u, 0x415266EAu, 0x1CB72462u, 0xC3F6AB3Fu,
    0xD0684117u, 0x0F29CE4Au, 0xF7559547u, 0x28141A1Au, 0x3B8AF032u, 0xE4CB7F6Fu,
    0x80407522u, 0x5F01FA7Fu, 0x4C9F1057u, 0x93DE9F0Au, 0x6BA2C407u, 0xB4E34B5Au,
    0xA77DA172u, 0x783C2E2Fu, 0x25D96CA7u, 0xFA98E3FAu, 0xE90609D2u, 0x3647868Fu,
    0xCE3BDD82u, 0x117A52DFu, 0x02E4B8F7u, 0xDDA537AAu, 0xCBF2AC6Du, 0x14B32330u,
    0x072DC918u, 0xD86C4645u, 0x20101D48u, 0xFF519215u, 0xECCF783Du, 0x338EF760u,
    0x6E6BB5E8u, 0xB12A3AB5u, 0xA2B4D09Du, 0x7DF55FC0u, 0x858904CDu, 0x5AC88B90u,
    0x495661B8u, 0x9617EEE5u, 0xF29CE4A8u, 0x2DDD6BF5u, 0x3E4381DDu, 0xE1020E80u,
    0x197E558Du, 0xC63FDAD0u, 0xD5A130F8u, 0x0AE0BFA5u, 0x5705FD2Du, 0x88447270u,
    0x9BDA9858u, 0x449B1705u, 0xBCE74C08u, 0x63A6C355u, 0x7038297Du, 0xAF79A620u,
    0x5C971EF3u, 0x83D691AEu, 0x90487B86u, 0x4F09F4DBu, 0xB775AFD6u, 0x6834208Bu,
    0x7BAACAA3u, 0xA4EB45FEu, 0xF90E0776u, 0x264F882Bu, 0x35D16203u, 0xEA90ED5Eu,
    0x12ECB653u, 0xCDAD390Eu, 0xDE33D326u, 0x01725C7Bu, 0x65F95636u, 0xBAB8D96Bu,
    0xA9263343u, 0x7667BC1Eu, 0x8E1BE713u, 0x515A684Eu, 0x42C48266u, 0x9D850D3Bu,
    0xC0604FB3u, 0x1F21C0EEu, 0x0CBF2AC6u, 0xD3FEA59Bu, 0x2B82FE96u, 0xF4C371CBu,
    0xE75D9BE3u, 0x381C14BEu, 0x2E4B8F79u, 0xF10A0024u, 0xE294EA0Cu, 0x3DD56551u,
    0xC5A93E5Cu, 0x1AE8B101u, 0x09765B29u, 0xD637D474u, 0x8BD296FCu, 0x549319A1u,
    0x470DF389u, 0x984C7CD4u, 0x603027D9u, 0xBF71A884u, 0xACEF42ACu, 0x73AECDF1u,
    0x1725C7BCu, 0xC86448E1u, 0xDBFAA2C9u, 0x04BB2D94u, 0xFCC77699u, 0x2386F9C4u,
    0x301813ECu, 0xEF599CB1u, 0xB2BCDE39u, 0x6DFD5164u, 0x7E63BB4Cu, 0xA1223411u,
    0x595E6F1Cu, 0x861FE041u, 0x95810A69u, 0x4AC08534u,
};
inline uint32_t crcIslandTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0xD3A3EEB7.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0xA2EFAC5Du, 0xE29885D5u, 0x40772988u, 0x6276D6C5u, 0xC0997A98u,
    0x80EE5310u, 0x2201FF4Du, 0xC4EDAD8Au, 0x660201D7u, 0x2675285Fu, 0x849A8402u,
    0xA69B7B4Fu, 0x0474D712u, 0x4403FE9Au, 0xE6EC52C7u, 0x2E9C867Bu, 0x8C732A26u,
    0xCC0403AEu, 0x6EEBAFF3u, 0x4CEA50BEu, 0xEE05FCE3u, 0xAE72D56Bu, 0x0C9D7936u,
    0xEA712BF1u, 0x489E87ACu, 0x08E9AE24u, 0xAA060279u, 0x8807FD34u, 0x2AE85169u,
    0x6A9F78E1u, 0xC870D4BCu, 0x5D390CF6u, 0xFFD6A0ABu, 0xBFA18923u, 0x1D4E257Eu,
    0x3F4FDA33u, 0x9DA0766Eu, 0xDDD75FE6u, 0x7F38F3BBu, 0x99D4A17Cu, 0x3B3B0D21u,
    0x7B4C24A9u, 0xD9A388F4u, 0xFBA277B9u, 0x594DDBE4u, 0x193AF26Cu, 0xBBD55E31u,
    0x73A58A8Du, 0xD14A26D0u, 0x913D0F58u, 0x33D2A305u, 0x11D35C48u, 0xB33CF015u,
    0xF34BD99Du, 0x51A475C0u, 0xB7482707u, 0x15A78B5Au, 0x55D0A2D2u, 0xF73F0E8Fu,
    0xD53EF1C2u, 0x77D15D9Fu, 0x37A67417u, 0x9549D84Au, 0xBA7219ECu, 0x189DB5B1u,
    0x58EA9C39u, 0xFA053064u, 0xD804CF29u, 0x7AEB6374u, 0x3A9C4AFCu, 0x9873E6A1u,
    0x7E9FB466u, 0xDC70183Bu, 0x9C0731B3u, 0x3EE89DEEu, 0x1CE962A3u, 0xBE06CEFEu,
    0xFE71E776u, 0x5C9E4B2Bu, 0x94EE9F97u, 0x360133CAu, 0x76761A42u, 0xD499B61Fu,
    0xF6984952u, 0x5477E50Fu, 0x1400CC87u, 0xB6EF60DAu, 0x5003321Du, 0xF2EC9E40u,
    0xB29BB7C8u, 0x10741B95u, 0x3275E4D8u, 0x909A4885u, 0xD0ED610Du, 0x7202CD50u,
    0xE74B151Au, 0x45A4B947u, 0x05D390CFu, 0xA73C3C92u, 0x853DC3DFu, 0x27D26F82u,
    0x67A5460Au, 0xC54AEA57u, 0x23A6B890u, 0x814914CDu, 0xC13E3D45u, 0x63D19118u,
    0x41D06E55u, 0xE33FC208u, 0xA348EB80u, 0x01A747DDu, 0xC9D79361u, 0x6B383F3Cu,
    0x2B4F16B4u, 0x89A0BAE9u, 0xABA145A4u, 0x094EE9F9u, 0x4939C071u, 0xEBD66C2Cu,
    0x0D3A3EEBu, 0xAFD592B6u, 0xEFA2BB3Eu, 0x4D4D1763u, 0x6F4CE82Eu, 0xCDA34473u,
    0x8DD46DFBu, 0x2F3BC1A6u, 0xD3A3EEB7u, 0x714C42EAu, 0x313B6B62u, 0x93D4C73Fu,
    0xB1D53872u, 0x133A942Fu, 0x534DBDA7u, 0xF1A211FAu, 0x174E433Du, 0xB5A1EF60u,
    0xF5D6C6E8u, 0x57396AB5u, 0x753895F8u, 0xD7D739A5u, 0x97A0102Du, 0x354FBC70u,
    0xFD3F68CCu, 0x5FD0C491u, 0x1FA7ED19u, 0xBD484144u, 0x9F49BE09u, 0x3DA61254u,
    0x7DD13BDCu, 0xDF3E9781u, 0x39D2C546u, 0x9B3D691Bu, 0xDB4A4093u, 0x79A5ECCEu,
    0x5BA41383u, 0xF94BBFDEu, 0xB93C9656u, 0x1BD33A0Bu, 0x8E9AE241u, 0x2C754E1Cu,
    0x6C026794u, 0xCEEDCBC9u, 0xECEC3484u, 0x4E0398D9u, 0x0E74B151u, 0xAC9B1D0Cu,
    0x4A774FCBu, 0xE898E396u, 0xA8EFCA1Eu, 0x0A006643u, 0x2801990Eu, 0x8AEE3553u,
    0xCA991CDBu, 0x6876B086u, 0xA006643Au, 0x02E9C867u, 0x429EE1EFu, 0xE0714DB2u,
    0xC270B2FFu, 0x609F1EA2u, 0x20E8372Au, 0x82079B77u, 0x64EBC9B0u, 0xC60465EDu,
    0x86734C65u, 0x249CE038u, 0x069D1F75u, 0xA472B328u, 0xE4059AA0u, 0x46EA36FDu,
    0x69D1F75Bu, 0xCB3E5B06u, 0x8B49728Eu, 0x29A6DED3u, 0x0BA7219Eu, 0xA9488DC3u,
    0xE93FA44Bu, 0x4BD00816u, 0xAD3C5AD1u, 0x0FD3F68Cu, 0x4FA4DF04u, 0xED4B7359u,
    0xCF4A8C14u, 0x6DA52049u, 0x2DD209C1u, 0x8F3DA59Cu, 0x474D7120u, 0xE5A2DD7Du,
    0xA5D5F4F5u, 0x073A58A8u, 0x253BA7E5u, 0x87D40BB8u, 0xC7A32230u, 0x654C8E6Du,
    0x83A0DCAAu, 0x214F70F7u, 0x6138597Fu, 0xC3D7F522u, 0xE1D60A6Fu, 0x4339A632u,
    0x034E8FBAu, 0xA1A123E7u, 0x34E8FBADu, 0x960757F0u, 0xD6707E78u, 0x749FD225u,
    0x569E2D68u, 0xF4718135u, 0xB406A8BDu, 0x16E904E0u, 0xF0055627u, 0x52EAFA7Au,
    0x129DD3F2u, 0xB0727FAFu, 0x927380E2u, 0x309C2CBFu, 0x70EB0537u, 0xD204A96Au,
    0x1A747DD6u, 0xB89BD18Bu, 0xF8ECF803u, 0x5A03545Eu, 0x7802AB13u, 0xDAED074Eu,
    0x9A9A2EC6u, 0x3875829Bu, 0xDE99D05Cu, 0x7C767C01u, 0x3C015589u, 0x9EEEF9D4u,
    0xBCEF0699u, 0x1E00AAC4u, 0x5E77834Cu, 0xFC982F11u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchSinkMt: ring of formatted log records; oldest overwritten when full.
class BatchSinkMt {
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

// CursorMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CursorMap {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
