// src/core/memory/slot_registry_0299.cpp
// ath engine 41.30-beta -- core/memory
#include <atomic>
#include <cstdlib>
#include <cstddef>
#include <mutex>
#include <new>
#include "ath/core/probe_registry_0cd8.h"

namespace ath::core {

static constexpr const char* kBuild_0299 = "41.30-beta";

// HandleResolver: fixed-size block pool with an intrusive free list.
class HandleResolver {
public:
    explicit HandleResolver(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleResolver() { for (void* c : chunks_) std::free(c); }
    HandleResolver(const HandleResolver&) = delete;
    HandleResolver& operator=(const HandleResolver&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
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

enum class ContactKindLinear : uint16_t {
    Evicted = 0,
    Closed = 1,
    Unique = 2,
    Staged = 6,
    Ready = 4,
    Shared = 20,
    Kinematic = 7,
    Dynamic = 28,
    Sensor = 8,
    Resolved = 18,
    Clean = 40,
    Culled = 11,
    Idle = 12,
    Acked = 13,
    Static = 56,
    Predicted = 15,
    Retired = 64,
    OneShot = 68,
    Trigger = 72,
    Authoritative = 38,
    Resident = 21,
    Looping = 22,
    Ordered = 23,
    Streaming = 92,
    Unreliable = 48,
    Stalled = 25,
    Interpolated = 104,
    Queued = 27,
    Active = 57,
    Late = 116,
    Lost = 30,
    Visible = 31,
    Awake = 32,
    Locked = 66
};
inline const char* toString(ContactKindLinear v) {
    switch (v) {
        case ContactKindLinear::Evicted: return "Evicted";
        case ContactKindLinear::Closed: return "Closed";
        case ContactKindLinear::Unique: return "Unique";
        case ContactKindLinear::Staged: return "Staged";
        case ContactKindLinear::Ready: return "Ready";
        case ContactKindLinear::Shared: return "Shared";
        case ContactKindLinear::Kinematic: return "Kinematic";
        case ContactKindLinear::Dynamic: return "Dynamic";
        case ContactKindLinear::Sensor: return "Sensor";
        case ContactKindLinear::Resolved: return "Resolved";
        case ContactKindLinear::Clean: return "Clean";
        case ContactKindLinear::Culled: return "Culled";
        case ContactKindLinear::Idle: return "Idle";
        case ContactKindLinear::Acked: return "Acked";
        case ContactKindLinear::Static: return "Static";
        case ContactKindLinear::Predicted: return "Predicted";
        case ContactKindLinear::Retired: return "Retired";
        case ContactKindLinear::OneShot: return "OneShot";
        case ContactKindLinear::Trigger: return "Trigger";
        case ContactKindLinear::Authoritative: return "Authoritative";
        case ContactKindLinear::Resident: return "Resident";
        case ContactKindLinear::Looping: return "Looping";
        case ContactKindLinear::Ordered: return "Ordered";
        case ContactKindLinear::Streaming: return "Streaming";
        case ContactKindLinear::Unreliable: return "Unreliable";
        case ContactKindLinear::Stalled: return "Stalled";
        case ContactKindLinear::Interpolated: return "Interpolated";
        case ContactKindLinear::Queued: return "Queued";
        case ContactKindLinear::Active: return "Active";
        case ContactKindLinear::Late: return "Late";
        case ContactKindLinear::Lost: return "Lost";
        case ContactKindLinear::Visible: return "Visible";
        case ContactKindLinear::Awake: return "Awake";
        case ContactKindLinear::Locked: return "Locked";
    }
    return "?";
}

// IslandSetLite: bump allocator, reset per frame; never frees individual allocations.
class IslandSetLite {
public:
    explicit IslandSetLite(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~IslandSetLite() { std::free(base_); }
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

// ChannelSchedulerLocal: bump allocator, reset per frame; never frees individual allocations.
class ChannelSchedulerLocal {
public:
    explicit ChannelSchedulerLocal(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelSchedulerLocal() { std::free(base_); }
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

// ContactHeapPacked: bump allocator, reset per frame; never frees individual allocations.
class ContactHeapPacked {
public:
    explicit ContactHeapPacked(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ContactHeapPacked() { std::free(base_); }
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

// VoiceTable: reflected CRC table for polynomial 0x7B64C085.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x76C82412u, 0x1B59C92Fu, 0x6D91ED3Du, 0x36B3925Eu, 0x407BB64Cu,
    0x2DEA5B71u, 0x5B227F63u, 0x6D6724BCu, 0x1BAF00AEu, 0x763EED93u, 0x00F6C981u,
    0x5BD4B6E2u, 0x2D1C92F0u, 0x408D7FCDu, 0x36455BDFu, 0x2C07C873u, 0x5ACFEC61u,
    0x375E015Cu, 0x4196254Eu, 0x1AB45A2Du, 0x6C7C7E3Fu, 0x01ED9302u, 0x7725B710u,
    0x4160ECCFu, 0x37A8C8DDu, 0x5A3925E0u, 0x2CF101F2u, 0x77D37E91u, 0x011B5A83u,
    0x6C8AB7BEu, 0x1A4293ACu, 0x580F90E6u, 0x2EC7B4F4u, 0x435659C9u, 0x359E7DDBu,
    0x6EBC02B8u, 0x187426AAu, 0x75E5CB97u, 0x032DEF85u, 0x3568B45Au, 0x43A09048u,
    0x2E317D75u, 0x58F95967u, 0x03DB2604u, 0x75130216u, 0x1882EF2Bu, 0x6E4ACB39u,
    0x74085895u, 0x02C07C87u, 0x6F5191BAu, 0x1999B5A8u, 0x42BBCACBu, 0x3473EED9u,
    0x59E203E4u, 0x2F2A27F6u, 0x196F7C29u, 0x6FA7583Bu, 0x0236B506u, 0x74FE9114u,
    0x2FDCEE77u, 0x5914CA65u, 0x34852758u, 0x424D034Au, 0x46D6A0C7u, 0x301E84D5u,
    0x5D8F69E8u, 0x2B474DFAu, 0x70653299u, 0x06AD168Bu, 0x6B3CFBB6u, 0x1DF4DFA4u,
    0x2BB1847Bu, 0x5D79A069u, 0x30E84D54u, 0x46206946u, 0x1D021625u, 0x6BCA3237u,
    0x065BDF0Au, 0x7093FB18u, 0x6AD168B4u, 0x1C194CA6u, 0x7188A19Bu, 0x07408589u,
    0x5C62FAEAu, 0x2AAADEF8u, 0x473B33C5u, 0x31F317D7u, 0x07B64C08u, 0x717E681Au,
    0x1CEF8527u, 0x6A27A135u, 0x3105DE56u, 0x47CDFA44u, 0x2A5C1779u, 0x5C94336Bu,
    0x1ED93021u, 0x68111433u, 0x0580F90Eu, 0x7348DD1Cu, 0x286AA27Fu, 0x5EA2866Du,
    0x33336B50u, 0x45FB4F42u, 0x73BE149Du, 0x0576308Fu, 0x68E7DDB2u, 0x1E2FF9A0u,
    0x450D86C3u, 0x33C5A2D1u, 0x5E544FECu, 0x289C6BFEu, 0x32DEF852u, 0x4416DC40u,
    0x2987317Du, 0x5F4F156Fu, 0x046D6A0Cu, 0x72A54E1Eu, 0x1F34A323u, 0x69FC8731u,
    0x5FB9DCEEu, 0x2971F8FCu, 0x44E015C1u, 0x322831D3u, 0x690A4EB0u, 0x1FC26AA2u,
    0x7253879Fu, 0x049BA38Du, 0x7B64C085u, 0x0DACE497u, 0x603D09AAu, 0x16F52DB8u,
    0x4DD752DBu, 0x3B1F76C9u, 0x568E9BF4u, 0x2046BFE6u, 0x1603E439u, 0x60CBC02Bu,
    0x0D5A2D16u, 0x7B920904u, 0x20B07667u, 0x56785275u, 0x3BE9BF48u, 0x4D219B5Au,
    0x576308F6u, 0x21AB2CE4u, 0x4C3AC1D9u, 0x3AF2E5CBu, 0x61D09AA8u, 0x1718BEBAu,
    0x7A895387u, 0x0C417795u, 0x3A042C4Au, 0x4CCC0858u, 0x215DE565u, 0x5795C177u,
    0x0CB7BE14u, 0x7A7F9A06u, 0x17EE773Bu, 0x61265329u, 0x236B5063u, 0x55A37471u,
    0x3832994Cu, 0x4EFABD5Eu, 0x15D8C23Du, 0x6310E62Fu, 0x0E810B12u, 0x78492F00u,
    0x4E0C74DFu, 0x38C450CDu, 0x5555BDF0u, 0x239D99E2u, 0x78BFE681u, 0x0E77C293u,
    0x63E62FAEu, 0x152E0BBCu, 0x0F6C9810u, 0x79A4BC02u, 0x1435513Fu, 0x62FD752Du,
    0x39DF0A4Eu, 0x4F172E5Cu, 0x2286C361u, 0x544EE773u, 0x620BBCACu, 0x14C398BEu,
    0x79527583u, 0x0F9A5191u, 0x54B82EF2u, 0x22700AE0u, 0x4FE1E7DDu, 0x3929C3CFu,
    0x3DB26042u, 0x4B7A4450u, 0x26EBA96Du, 0x50238D7Fu, 0x0B01F21Cu, 0x7DC9D60Eu,
    0x10583B33u, 0x66901F21u, 0x50D544FEu, 0x261D60ECu, 0x4B8C8DD1u, 0x3D44A9C3u,
    0x6666D6A0u, 0x10AEF2B2u, 0x7D3F1F8Fu, 0x0BF73B9Du, 0x11B5A831u, 0x677D8C23u,
    0x0AEC611Eu, 0x7C24450Cu, 0x27063A6Fu, 0x51CE1E7Du, 0x3C5FF340u, 0x4A97D752u,
    0x7CD28C8Du, 0x0A1AA89Fu, 0x678B45A2u, 0x114361B0u, 0x4A611ED3u, 0x3CA93AC1u,
    0x5138D7FCu, 0x27F0F3EEu, 0x65BDF0A4u, 0x1375D4B6u, 0x7EE4398Bu, 0x082C1D99u,
    0x530E62FAu, 0x25C646E8u, 0x4857ABD5u, 0x3E9F8FC7u, 0x08DAD418u, 0x7E12F00Au,
    0x13831D37u, 0x654B3925u, 0x3E694646u, 0x48A16254u, 0x25308F69u, 0x53F8AB7Bu,
    0x49BA38D7u, 0x3F721CC5u, 0x52E3F1F8u, 0x242BD5EAu, 0x7F09AA89u, 0x09C18E9Bu,
    0x645063A6u, 0x129847B4u, 0x24DD1C6Bu, 0x52153879u, 0x3F84D544u, 0x494CF156u,
    0x126E8E35u, 0x64A6AA27u, 0x0937471Au, 0x7FFF6308u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0xD097F50B.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0xDF7DFA65u, 0x1FD41EDDu, 0xC0A9E4B8u, 0x3FA83DBAu, 0xE0D5C7DFu,
    0x207C2367u, 0xFF01D902u, 0x7F507B74u, 0xA02D8111u, 0x608465A9u, 0xBFF99FCCu,
    0x40F846CEu, 0x9F85BCABu, 0x5F2C5813u, 0x8051A276u, 0xFEA0F6E8u, 0x21DD0C8Du,
    0xE174E835u, 0x3E091250u, 0xC108CB52u, 0x1E753137u, 0xDEDCD58Fu, 0x01A12FEAu,
    0x81F08D9Cu, 0x5E8D77F9u, 0x9E249341u, 0x41596924u, 0xBE58B026u, 0x61254A43u,
    0xA18CAEFBu, 0x7EF1549Eu, 0x5C6E07C7u, 0x8313FDA2u, 0x43BA191Au, 0x9CC7E37Fu,
    0x63C63A7Du, 0xBCBBC018u, 0x7C1224A0u, 0xA36FDEC5u, 0x233E7CB3u, 0xFC4386D6u,
    0x3CEA626Eu, 0xE397980Bu, 0x1C964109u, 0xC3EBBB6Cu, 0x03425FD4u, 0xDC3FA5B1u,
    0xA2CEF12Fu, 0x7DB30B4Au, 0xBD1AEFF2u, 0x62671597u, 0x9D66CC95u, 0x421B36F0u,
    0x82B2D248u, 0x5DCF282Du, 0xDD9E8A5Bu, 0x02E3703Eu, 0xC24A9486u, 0x1D376EE3u,
    0xE236B7E1u, 0x3D4B4D84u, 0xFDE2A93Cu, 0x229F5359u, 0xB8DC0F8Eu, 0x67A1F5EBu,
    0xA7081153u, 0x7875EB36u, 0x87743234u, 0x5809C851u, 0x98A02CE9u, 0x47DDD68Cu,
    0xC78C74FAu, 0x18F18E9Fu, 0xD8586A27u, 0x07259042u, 0xF8244940u, 0x2759B325u,
    0xE7F0579Du, 0x388DADF8u, 0x467CF966u, 0x99010303u, 0x59A8E7BBu, 0x86D51DDEu,
    0x79D4C4DCu, 0xA6A93EB9u, 0x6600DA01u, 0xB97D2064u, 0x392C8212u, 0xE6517877u,
    0x26F89CCFu, 0xF98566AAu, 0x0684BFA8u, 0xD9F945CDu, 0x1950A175u, 0xC62D5B10u,
    0xE4B20849u, 0x3BCFF22Cu, 0xFB661694u, 0x241BECF1u, 0xDB1A35F3u, 0x0467CF96u,
    0xC4CE2B2Eu, 0x1BB3D14Bu, 0x9BE2733Du, 0x449F8958u, 0x84366DE0u, 0x5B4B9785u,
    0xA44A4E87u, 0x7B37B4E2u, 0xBB9E505Au, 0x64E3AA3Fu, 0x1A12FEA1u, 0xC56F04C4u,
    0x05C6E07Cu, 0xDABB1A19u, 0x25BAC31Bu, 0xFAC7397Eu, 0x3A6EDDC6u, 0xE51327A3u,
    0x654285D5u, 0xBA3F7FB0u, 0x7A969B08u, 0xA5EB616Du, 0x5AEAB86Fu, 0x8597420Au,
    0x453EA6B2u, 0x9A435CD7u, 0xD097F50Bu, 0x0FEA0F6Eu, 0xCF43EBD6u, 0x103E11B3u,
    0xEF3FC8B1u, 0x304232D4u, 0xF0EBD66Cu, 0x2F962C09u, 0xAFC78E7Fu, 0x70BA741Au,
    0xB01390A2u, 0x6F6E6AC7u, 0x906FB3C5u, 0x4F1249A0u, 0x8FBBAD18u, 0x50C6577Du,
    0x2E3703E3u, 0xF14AF986u, 0x31E31D3Eu, 0xEE9EE75Bu, 0x119F3E59u, 0xCEE2C43Cu,
    0x0E4B2084u, 0xD136DAE1u, 0x51677897u, 0x8E1A82F2u, 0x4EB3664Au, 0x91CE9C2Fu,
    0x6ECF452Du, 0xB1B2BF48u, 0x711B5BF0u, 0xAE66A195u, 0x8CF9F2CCu, 0x538408A9u,
    0x932DEC11u, 0x4C501674u, 0xB351CF76u, 0x6C2C3513u, 0xAC85D1ABu, 0x73F82BCEu,
    0xF3A989B8u, 0x2CD473DDu, 0xEC7D9765u, 0x33006D00u, 0xCC01B402u, 0x137C4E67u,
    0xD3D5AADFu, 0x0CA850BAu, 0x72590424u, 0xAD24FE41u, 0x6D8D1AF9u, 0xB2F0E09Cu,
    0x4DF1399Eu, 0x928CC3FBu, 0x52252743u, 0x8D58DD26u, 0x0D097F50u, 0xD2748535u,
    0x12DD618Du, 0xCDA09BE8u, 0x32A142EAu, 0xEDDCB88Fu, 0x2D755C37u, 0xF208A652u,
    0x684BFA85u, 0xB73600E0u, 0x779FE458u, 0xA8E21E3Du, 0x57E3C73Fu, 0x889E3D5Au,
    0x4837D9E2u, 0x974A2387u, 0x171B81F1u, 0xC8667B94u, 0x08CF9F2Cu, 0xD7B26549u,
    0x28B3BC4Bu, 0xF7CE462Eu, 0x3767A296u, 0xE81A58F3u, 0x96EB0C6Du, 0x4996F608u,
    0x893F12B0u, 0x5642E8D5u, 0xA94331D7u, 0x763ECBB2u, 0xB6972F0Au, 0x69EAD56Fu,
    0xE9BB7719u, 0x36C68D7Cu, 0xF66F69C4u, 0x291293A1u, 0xD6134AA3u, 0x096EB0C6u,
    0xC9C7547Eu, 0x16BAAE1Bu, 0x3425FD42u, 0xEB580727u, 0x2BF1E39Fu, 0xF48C19FAu,
    0x0B8DC0F8u, 0xD4F03A9Du, 0x1459DE25u, 0xCB242440u, 0x4B758636u, 0x94087C53u,
    0x54A198EBu, 0x8BDC628Eu, 0x74DDBB8Cu, 0xABA041E9u, 0x6B09A551u, 0xB4745F34u,
    0xCA850BAAu, 0x15F8F1CFu, 0xD5511577u, 0x0A2CEF12u, 0xF52D3610u, 0x2A50CC75u,
    0xEAF928CDu, 0x3584D2A8u, 0xB5D570DEu, 0x6AA88ABBu, 0xAA016E03u, 0x757C9466u,
    0x8A7D4D64u, 0x5500B701u, 0x95A953B9u, 0x4AD4A9DCu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorStorePacked: fixed-size block pool with an intrusive free list.
class AnchorStorePacked {
public:
    explicit AnchorStorePacked(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorStorePacked() { for (void* c : chunks_) std::free(c); }
    AnchorStorePacked(const AnchorStorePacked&) = delete;
    AnchorStorePacked& operator=(const AnchorStorePacked&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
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

// RegionResolverLite: fixed-size block pool with an intrusive free list.
class RegionResolverLite {
public:
    explicit RegionResolverLite(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionResolverLite() { for (void* c : chunks_) std::free(c); }
    RegionResolverLite(const RegionResolverLite&) = delete;
    RegionResolverLite& operator=(const RegionResolverLite&) = delete;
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
    size_t blockSize() const noexcept { return blockSize_; }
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

inline uint32_t hashNodeMixStable(const void* data, size_t n, uint32_t seed = 0xC5CE44C0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2AF479A7u; k = (k << 13) | (k >> 19); k *= 0x1BCD4F69u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD188ACA3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2AF479A7u; t = (t << 13) | (t >> 19); t *= 0x1BCD4F69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ProbeKind : uint16_t {
    Duplicate = 0,
    Active = 1,
    Locked = 8,
    Resolved = 12,
    OneShot = 16,
    Reliable = 5,
    Unreliable = 6,
    Static = 7,
    Corrected = 9,
    Kinematic = 10,
    Faded = 11,
    Evicted = 13,
    Trigger = 14,
    Dirty = 15,
    Authoritative = 17,
    Staged = 30,
    Sleeping = 18,
    Culled = 19,
    Muted = 36,
    Looping = 20,
    Open = 80,
    Queued = 84,
    Awake = 22,
    Pending = 23,
    Draining = 96,
    Dynamic = 50,
    Predicted = 52,
    Acked = 54,
    Ordered = 28,
    Occluded = 116,
    Ready = 31,
    Sequenced = 62,
    Resident = 32,
    Retired = 33,
    Lost = 136,
    Idle = 140,
    Late = 144
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Active: return "Active";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Resolved: return "Resolved";
        case ProbeKind::OneShot: return "OneShot";
        case ProbeKind::Reliable: return "Reliable";
        case ProbeKind::Unreliable: return "Unreliable";
        case ProbeKind::Static: return "Static";
        case ProbeKind::Corrected: return "Corrected";
        case ProbeKind::Kinematic: return "Kinematic";
        case ProbeKind::Faded: return "Faded";
        case ProbeKind::Evicted: return "Evicted";
        case ProbeKind::Trigger: return "Trigger";
        case ProbeKind::Dirty: return "Dirty";
        case ProbeKind::Authoritative: return "Authoritative";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Sleeping: return "Sleeping";
        case ProbeKind::Culled: return "Culled";
        case ProbeKind::Muted: return "Muted";
        case ProbeKind::Looping: return "Looping";
        case ProbeKind::Open: return "Open";
        case ProbeKind::Queued: return "Queued";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Pending: return "Pending";
        case ProbeKind::Draining: return "Draining";
        case ProbeKind::Dynamic: return "Dynamic";
        case ProbeKind::Predicted: return "Predicted";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Ordered: return "Ordered";
        case ProbeKind::Occluded: return "Occluded";
        case ProbeKind::Ready: return "Ready";
        case ProbeKind::Sequenced: return "Sequenced";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Retired: return "Retired";
        case ProbeKind::Lost: return "Lost";
        case ProbeKind::Idle: return "Idle";
        case ProbeKind::Late: return "Late";
    }
    return "?";
}

// ShardIndex: bump allocator, reset per frame; never frees individual allocations.
class ShardIndex {
public:
    explicit ShardIndex(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ShardIndex() { std::free(base_); }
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

// VoiceResolver: bump allocator, reset per frame; never frees individual allocations.
class VoiceResolver {
public:
    explicit VoiceResolver(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~VoiceResolver() { std::free(base_); }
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

// ChunkAllocatorLocal: bump allocator, reset per frame; never frees individual allocations.
class ChunkAllocatorLocal {
public:
    explicit ChunkAllocatorLocal(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkAllocatorLocal() { std::free(base_); }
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

// ChannelArena: bump allocator, reset per frame; never frees individual allocations.
class ChannelArena {
public:
    explicit ChannelArena(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelArena() { std::free(base_); }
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

} // namespace ath::core
