// include/ath/audio/bucket_cache_06fe.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <algorithm>
#include <memory>
#include <thread>
#include <condition_variable>
#include <utility>
#include <atomic>
#include <cstdlib>
#include "ath/core/socket_writer_02cb.h"
#include "ath/audio/bucket_cache_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_06fe = "41.30-beta";

// HandleTable: reflected CRC table for polynomial 0x7CE8370D.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x40711D81u, 0x79325519u, 0x39434898u, 0x0BB4C429u, 0x4BC5D9A8u,
    0x72869130u, 0x32F78CB1u, 0x17698852u, 0x571895D3u, 0x6E5BDD4Bu, 0x2E2AC0CAu,
    0x1CDD4C7Bu, 0x5CAC51FAu, 0x65EF1962u, 0x259E04E3u, 0x2ED310A4u, 0x6EA20D25u,
    0x57E145BDu, 0x1790583Cu, 0x2567D48Du, 0x6516C90Cu, 0x5C558194u, 0x1C249C15u,
    0x39BA98F6u, 0x79CB8577u, 0x4088CDEFu, 0x00F9D06Eu, 0x320E5CDFu, 0x727F415Eu,
    0x4B3C09C6u, 0x0B4D1447u, 0x5DA62148u, 0x1DD73CC9u, 0x24947451u, 0x64E569D0u,
    0x5612E561u, 0x1663F8E0u, 0x2F20B078u, 0x6F51ADF9u, 0x4ACFA91Au, 0x0ABEB49Bu,
    0x33FDFC03u, 0x738CE182u, 0x417B6D33u, 0x010A70B2u, 0x3849382Au, 0x783825ABu,
    0x737531ECu, 0x33042C6Du, 0x0A4764F5u, 0x4A367974u, 0x78C1F5C5u, 0x38B0E844u,
    0x01F3A0DCu, 0x4182BD5Du, 0x641CB9BEu, 0x246DA43Fu, 0x1D2EECA7u, 0x5D5FF126u,
    0x6FA87D97u, 0x2FD96016u, 0x169A288Eu, 0x56EB350Fu, 0x429C2C8Bu, 0x02ED310Au,
    0x3BAE7992u, 0x7BDF6413u, 0x4928E8A2u, 0x0959F523u, 0x301ABDBBu, 0x706BA03Au,
    0x55F5A4D9u, 0x1584B958u, 0x2CC7F1C0u, 0x6CB6EC41u, 0x5E4160F0u, 0x1E307D71u,
    0x277335E9u, 0x67022868u, 0x6C4F3C2Fu, 0x2C3E21AEu, 0x157D6936u, 0x550C74B7u,
    0x67FBF806u, 0x278AE587u, 0x1EC9AD1Fu, 0x5EB8B09Eu, 0x7B26B47Du, 0x3B57A9FCu,
    0x0214E164u, 0x4265FCE5u, 0x70927054u, 0x30E36DD5u, 0x09A0254Du, 0x49D138CCu,
    0x1F3A0DC3u, 0x5F4B1042u, 0x660858DAu, 0x2679455Bu, 0x148EC9EAu, 0x54FFD46Bu,
    0x6DBC9CF3u, 0x2DCD8172u, 0x08538591u, 0x48229810u, 0x7161D088u, 0x3110CD09u,
    0x03E741B8u, 0x43965C39u, 0x7AD514A1u, 0x3AA40920u, 0x31E91D67u, 0x719800E6u,
    0x48DB487Eu, 0x08AA55FFu, 0x3A5DD94Eu, 0x7A2CC4CFu, 0x436F8C57u, 0x031E91D6u,
    0x26809535u, 0x66F188B4u, 0x5FB2C02Cu, 0x1FC3DDADu, 0x2D34511Cu, 0x6D454C9Du,
    0x54060405u, 0x14771984u, 0x7CE8370Du, 0x3C992A8Cu, 0x05DA6214u, 0x45AB7F95u,
    0x775CF324u, 0x372DEEA5u, 0x0E6EA63Du, 0x4E1FBBBCu, 0x6B81BF5Fu, 0x2BF0A2DEu,
    0x12B3EA46u, 0x52C2F7C7u, 0x60357B76u, 0x204466F7u, 0x19072E6Fu, 0x597633EEu,
    0x523B27A9u, 0x124A3A28u, 0x2B0972B0u, 0x6B786F31u, 0x598FE380u, 0x19FEFE01u,
    0x20BDB699u, 0x60CCAB18u, 0x4552AFFBu, 0x0523B27Au, 0x3C60FAE2u, 0x7C11E763u,
    0x4EE66BD2u, 0x0E977653u, 0x37D43ECBu, 0x77A5234Au, 0x214E1645u, 0x613F0BC4u,
    0x587C435Cu, 0x180D5EDDu, 0x2AFAD26Cu, 0x6A8BCFEDu, 0x53C88775u, 0x13B99AF4u,
    0x36279E17u, 0x76568396u, 0x4F15CB0Eu, 0x0F64D68Fu, 0x3D935A3Eu, 0x7DE247BFu,
    0x44A10F27u, 0x04D012A6u, 0x0F9D06E1u, 0x4FEC1B60u, 0x76AF53F8u, 0x36DE4E79u,
    0x0429C2C8u, 0x4458DF49u, 0x7D1B97D1u, 0x3D6A8A50u, 0x18F48EB3u, 0x58859332u,
    0x61C6DBAAu, 0x21B7C62Bu, 0x13404A9Au, 0x5331571Bu, 0x6A721F83u, 0x2A030202u,
    0x3E741B86u, 0x7E050607u, 0x47464E9Fu, 0x0737531Eu, 0x35C0DFAFu, 0x75B1C22Eu,
    0x4CF28AB6u, 0x0C839737u, 0x291D93D4u, 0x696C8E55u, 0x502FC6CDu, 0x105EDB4Cu,
    0x22A957FDu, 0x62D84A7Cu, 0x5B9B02E4u, 0x1BEA1F65u, 0x10A70B22u, 0x50D616A3u,
    0x69955E3Bu, 0x29E443BAu, 0x1B13CF0Bu, 0x5B62D28Au, 0x62219A12u, 0x22508793u,
    0x07CE8370u, 0x47BF9EF1u, 0x7EFCD669u, 0x3E8DCBE8u, 0x0C7A4759u, 0x4C0B5AD8u,
    0x75481240u, 0x35390FC1u, 0x63D23ACEu, 0x23A3274Fu, 0x1AE06FD7u, 0x5A917256u,
    0x6866FEE7u, 0x2817E366u, 0x1154ABFEu, 0x5125B67Fu, 0x74BBB29Cu, 0x34CAAF1Du,
    0x0D89E785u, 0x4DF8FA04u, 0x7F0F76B5u, 0x3F7E6B34u, 0x063D23ACu, 0x464C3E2Du,
    0x4D012A6Au, 0x0D7037EBu, 0x34337F73u, 0x744262F2u, 0x46B5EE43u, 0x06C4F3C2u,
    0x3F87BB5Au, 0x7FF6A6DBu, 0x5A68A238u, 0x1A19BFB9u, 0x235AF721u, 0x632BEAA0u,
    0x51DC6611u, 0x11AD7B90u, 0x28EE3308u, 0x689F2E89u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandRegistryStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandRegistryStable {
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

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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

} // namespace ath::audio
