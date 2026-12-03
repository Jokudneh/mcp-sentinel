// src/platform/win32/island_cursor_05df.cpp
// ath engine 41.30-beta -- platform/win32
#include <condition_variable>
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <algorithm>

namespace ath::platform {

static constexpr const char* kBuild_05df = "41.30-beta";

// TicketMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingOrdered {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~TicketMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class FenceMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~FenceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMappingPacked {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~ReplicaMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TicketSinkSparse: ring of formatted log records; oldest overwritten when full.
class TicketSinkSparse {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xB3B5AEB2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x35EB09BDu; k = (k << 11) | (k >> 21); k *= 0x58A8C409u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x958C9F77u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x35EB09BDu; t = (t << 11) | (t >> 21); t *= 0x58A8C409u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelTable: reflected CRC table for polynomial 0x0EF02749.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x0302AA4Fu, 0x0605549Eu, 0x0507FED1u, 0x0C0AA93Cu, 0x0F080373u,
    0x0A0FFDA2u, 0x090D57EDu, 0x05F51CEBu, 0x06F7B6A4u, 0x03F04875u, 0x00F2E23Au,
    0x09FFB5D7u, 0x0AFD1F98u, 0x0FFAE149u, 0x0CF84B06u, 0x0BEA39D6u, 0x08E89399u,
    0x0DEF6D48u, 0x0EEDC707u, 0x07E090EAu, 0x04E23AA5u, 0x01E5C474u, 0x02E76E3Bu,
    0x0E1F253Du, 0x0D1D8F72u, 0x081A71A3u, 0x0B18DBECu, 0x02158C01u, 0x0117264Eu,
    0x0410D89Fu, 0x071272D0u, 0x0A343D3Fu, 0x09369770u, 0x0C3169A1u, 0x0F33C3EEu,
    0x063E9403u, 0x053C3E4Cu, 0x003BC09Du, 0x03396AD2u, 0x0FC121D4u, 0x0CC38B9Bu,
    0x09C4754Au, 0x0AC6DF05u, 0x03CB88E8u, 0x00C922A7u, 0x05CEDC76u, 0x06CC7639u,
    0x01DE04E9u, 0x02DCAEA6u, 0x07DB5077u, 0x04D9FA38u, 0x0DD4ADD5u, 0x0ED6079Au,
    0x0BD1F94Bu, 0x08D35304u, 0x042B1802u, 0x0729B24Du, 0x022E4C9Cu, 0x012CE6D3u,
    0x0821B13Eu, 0x0B231B71u, 0x0E24E5A0u, 0x0D264FEFu, 0x098834EDu, 0x0A8A9EA2u,
    0x0F8D6073u, 0x0C8FCA3Cu, 0x05829DD1u, 0x0680379Eu, 0x0387C94Fu, 0x00856300u,
    0x0C7D2806u, 0x0F7F8249u, 0x0A787C98u, 0x097AD6D7u, 0x0077813Au, 0x03752B75u,
    0x0672D5A4u, 0x05707FEBu, 0x02620D3Bu, 0x0160A774u, 0x046759A5u, 0x0765F3EAu,
    0x0E68A407u, 0x0D6A0E48u, 0x086DF099u, 0x0B6F5AD6u, 0x079711D0u, 0x0495BB9Fu,
    0x0192454Eu, 0x0290EF01u, 0x0B9DB8ECu, 0x089F12A3u, 0x0D98EC72u, 0x0E9A463Du,
    0x03BC09D2u, 0x00BEA39Du, 0x05B95D4Cu, 0x06BBF703u, 0x0FB6A0EEu, 0x0CB40AA1u,
    0x09B3F470u, 0x0AB15E3Fu, 0x06491539u, 0x054BBF76u, 0x004C41A7u, 0x034EEBE8u,
    0x0A43BC05u, 0x0941164Au, 0x0C46E89Bu, 0x0F4442D4u, 0x08563004u, 0x0B549A4Bu,
    0x0E53649Au, 0x0D51CED5u, 0x045C9938u, 0x075E3377u, 0x0259CDA6u, 0x015B67E9u,
    0x0DA32CEFu, 0x0EA186A0u, 0x0BA67871u, 0x08A4D23Eu, 0x01A985D3u, 0x02AB2F9Cu,
    0x07ACD14Du, 0x04AE7B02u, 0x0EF02749u, 0x0DF28D06u, 0x08F573D7u, 0x0BF7D998u,
    0x02FA8E75u, 0x01F8243Au, 0x04FFDAEBu, 0x07FD70A4u, 0x0B053BA2u, 0x080791EDu,
    0x0D006F3Cu, 0x0E02C573u, 0x070F929Eu, 0x040D38D1u, 0x010AC600u, 0x02086C4Fu,
    0x051A1E9Fu, 0x0618B4D0u, 0x031F4A01u, 0x001DE04Eu, 0x0910B7A3u, 0x0A121DECu,
    0x0F15E33Du, 0x0C174972u, 0x00EF0274u, 0x03EDA83Bu, 0x06EA56EAu, 0x05E8FCA5u,
    0x0CE5AB48u, 0x0FE70107u, 0x0AE0FFD6u, 0x09E25599u, 0x04C41A76u, 0x07C6B039u,
    0x02C14EE8u, 0x01C3E4A7u, 0x08CEB34Au, 0x0BCC1905u, 0x0ECBE7D4u, 0x0DC94D9Bu,
    0x0131069Du, 0x0233ACD2u, 0x07345203u, 0x0436F84Cu, 0x0D3BAFA1u, 0x0E3905EEu,
    0x0B3EFB3Fu, 0x083C5170u, 0x0F2E23A0u, 0x0C2C89EFu, 0x092B773Eu, 0x0A29DD71u,
    0x03248A9Cu, 0x002620D3u, 0x0521DE02u, 0x0623744Du, 0x0ADB3F4Bu, 0x09D99504u,
    0x0CDE6BD5u, 0x0FDCC19Au, 0x06D19677u, 0x05D33C38u, 0x00D4C2E9u, 0x03D668A6u,
    0x077813A4u, 0x047AB9EBu, 0x017D473Au, 0x027FED75u, 0x0B72BA98u, 0x087010D7u,
    0x0D77EE06u, 0x0E754449u, 0x028D0F4Fu, 0x018FA500u, 0x04885BD1u, 0x078AF19Eu,
    0x0E87A673u, 0x0D850C3Cu, 0x0882F2EDu, 0x0B8058A2u, 0x0C922A72u, 0x0F90803Du,
    0x0A977EECu, 0x0995D4A3u, 0x0098834Eu, 0x039A2901u, 0x069DD7D0u, 0x059F7D9Fu,
    0x09673699u, 0x0A659CD6u, 0x0F626207u, 0x0C60C848u, 0x056D9FA5u, 0x066F35EAu,
    0x0368CB3Bu, 0x006A6174u, 0x0D4C2E9Bu, 0x0E4E84D4u, 0x0B497A05u, 0x084BD04Au,
    0x014687A7u, 0x02442DE8u, 0x0743D339u, 0x04417976u, 0x08B93270u, 0x0BBB983Fu,
    0x0EBC66EEu, 0x0DBECCA1u, 0x04B39B4Cu, 0x07B13103u, 0x02B6CFD2u, 0x01B4659Du,
    0x06A6174Du, 0x05A4BD02u, 0x00A343D3u, 0x03A1E99Cu, 0x0AACBE71u, 0x09AE143Eu,
    0x0CA9EAEFu, 0x0FAB40A0u, 0x03530BA6u, 0x0051A1E9u, 0x05565F38u, 0x0654F577u,
    0x0F59A29Au, 0x0C5B08D5u, 0x095CF604u, 0x0A5E5C4Bu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x83447971u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4951992Fu; k = (k << 11) | (k >> 21); k *= 0xCF10915Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x47F13821u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4951992Fu; t = (t << 11) | (t >> 21); t *= 0xCF10915Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class PacketMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~PacketMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashHandleMixFast(const void* data, size_t n, uint32_t seed = 0x80D129EFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAE961C4Fu; k = (k << 13) | (k >> 19); k *= 0x79224D9Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0C5E83F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAE961C4Fu; t = (t << 13) | (t >> 19); t *= 0x79224D9Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceSinkLite: ring of formatted log records; oldest overwritten when full.
class VoiceSinkLite {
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

enum class VoiceKind : uint16_t {
    Idle = 0,
    Lost = 1,
    Closed = 2,
    Ordered = 3,
    Staged = 8,
    Reliable = 5,
    Unreliable = 6,
    Evicted = 28,
    Trigger = 32,
    Stalled = 36,
    Queued = 40,
    Active = 11,
    Clean = 24,
    OneShot = 52,
    Ducked = 14,
    Unique = 30,
    Occluded = 16,
    Late = 17,
    Faded = 72
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Idle: return "Idle";
        case VoiceKind::Lost: return "Lost";
        case VoiceKind::Closed: return "Closed";
        case VoiceKind::Ordered: return "Ordered";
        case VoiceKind::Staged: return "Staged";
        case VoiceKind::Reliable: return "Reliable";
        case VoiceKind::Unreliable: return "Unreliable";
        case VoiceKind::Evicted: return "Evicted";
        case VoiceKind::Trigger: return "Trigger";
        case VoiceKind::Stalled: return "Stalled";
        case VoiceKind::Queued: return "Queued";
        case VoiceKind::Active: return "Active";
        case VoiceKind::Clean: return "Clean";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Ducked: return "Ducked";
        case VoiceKind::Unique: return "Unique";
        case VoiceKind::Occluded: return "Occluded";
        case VoiceKind::Late: return "Late";
        case VoiceKind::Faded: return "Faded";
    }
    return "?";
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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

// SpanMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class SpanMappingFast {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~SpanMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class LayerMode : uint16_t {
    Resident = 0,
    Unique = 1,
    Late = 4,
    Shared = 3,
    Dirty = 5,
    Resolved = 6,
    Stalled = 7,
    Retired = 8,
    Open = 9,
    Interpolated = 36,
    Locked = 10,
    Awake = 11,
    Pending = 24,
    Sensor = 13,
    Kinematic = 14,
    Visible = 30,
    Predicted = 64,
    OneShot = 17,
    Occluded = 18,
    Evicted = 38
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Resident: return "Resident";
        case LayerMode::Unique: return "Unique";
        case LayerMode::Late: return "Late";
        case LayerMode::Shared: return "Shared";
        case LayerMode::Dirty: return "Dirty";
        case LayerMode::Resolved: return "Resolved";
        case LayerMode::Stalled: return "Stalled";
        case LayerMode::Retired: return "Retired";
        case LayerMode::Open: return "Open";
        case LayerMode::Interpolated: return "Interpolated";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Awake: return "Awake";
        case LayerMode::Pending: return "Pending";
        case LayerMode::Sensor: return "Sensor";
        case LayerMode::Kinematic: return "Kinematic";
        case LayerMode::Visible: return "Visible";
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::OneShot: return "OneShot";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Evicted: return "Evicted";
    }
    return "?";
}

enum class RegionMode : uint16_t {
    Static = 0,
    Stalled = 4,
    Looping = 5,
    Resident = 12,
    Faded = 16,
    Unreliable = 10,
    Corrected = 6,
    Ducked = 28,
    Culled = 17,
    Staged = 36,
    OneShot = 20,
    Streaming = 44,
    Lost = 13,
    Sensor = 14,
    Closed = 15,
    None = 18,
    Predicted = 19,
    Trigger = 21,
    Open = 72,
    Awake = 22,
    Resolved = 80,
    Occluded = 42,
    Interpolated = 23,
    Sequenced = 92
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Static: return "Static";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Resident: return "Resident";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Unreliable: return "Unreliable";
        case RegionMode::Corrected: return "Corrected";
        case RegionMode::Ducked: return "Ducked";
        case RegionMode::Culled: return "Culled";
        case RegionMode::Staged: return "Staged";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Sensor: return "Sensor";
        case RegionMode::Closed: return "Closed";
        case RegionMode::None: return "None";
        case RegionMode::Predicted: return "Predicted";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Open: return "Open";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Occluded: return "Occluded";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Sequenced: return "Sequenced";
    }
    return "?";
}

inline uint32_t hashBoneMixMt(const void* data, size_t n, uint32_t seed = 0xBF9DF73Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3289D70Fu; k = (k << 11) | (k >> 21); k *= 0x840E7179u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x57431E9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3289D70Fu; t = (t << 11) | (t >> 21); t *= 0x840E7179u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xA631AB07u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC8AA0E3Fu; k = (k << 14) | (k >> 18); k *= 0x9A78B0D1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5A642819u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC8AA0E3Fu; t = (t << 14) | (t >> 18); t *= 0x9A78B0D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x8AE1ABDFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDDE8FF99u; k = (k << 11) | (k >> 21); k *= 0xC67288F7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEDFC1929u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDDE8FF99u; t = (t << 11) | (t >> 21); t *= 0xC67288F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::platform
