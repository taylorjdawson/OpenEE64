// Base executable only. Native overrides reach the same recorder via shared engine calls.
#pragma once
#if defined(__APPLE__)
#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <cstdint>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>

namespace EETrace {
enum Kind : uint32_t {
    Tick = 1, LocalChecksum, PeerChecksum, Connect, ConnectResult, Disconnect, DisconnectResult,
    WaitTimeout, LoadBegin, LoadEnd, SaveBegin, SaveEnd, BadLink,
    Reset = 32, Invalidate, FreeNode, OwnerInsert, OwnerRemove, TileLink, TileUnlink, Resort
};

// Little-endian v1. Keep rare events separate from high-volume mutation traffic.
struct Record {
    uint64_t sequence, monotonicNs, wallNs;
    uint32_t magic, kind, tick, dropped, a, b, c, d, e, hash;
};
static_assert(sizeof(Record) == 64);
constexpr unsigned capacity = 65536;

inline uint64_t now(clockid_t clock)
{
    timespec t = {};
    clock_gettime(clock, &t);
    return uint64_t(t.tv_sec) * 1000000000 + t.tv_nsec;
}

struct Recorder {
    // One process-lifetime descriptor. Never close it during static teardown.
    int fd = -1;
    bool detail = false;
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    std::atomic<uint32_t> dropped{0}, missingSummary{0};
    uint64_t sequence = 0;
    unsigned cursor[2] = {};
    uint32_t tick = UINT32_MAX;
    unsigned budget = 64, faults = 8;

    Recorder()
    {
        const int saved = errno;
        const char* path = std::getenv("EE_RUNTIME_TRACE");
        if (path && *path == '/') {
            fd = open(path, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
            const char* mode = std::getenv("EE_TRACE_LINKS");
            detail = fd >= 0 && mode && mode[0] == '1' && !mode[1];
        }
        errno = saved;
    }

    void emit(Kind kind, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0,
              uint32_t d = 0, uint32_t e = 0, const void* object = nullptr)
    {
        const unsigned lane = kind >= Reset;
        if (busy.test_and_set(std::memory_order_acquire)) {
            ++dropped;
            if (!lane)
                ++missingSummary;
            return;
        }
        // Direct-mapped, process-local lifetime tags. Never serialize an address.
        // A collision evicts the previous tag, so unknown is always zero.
        if (object) {
            struct Tag { const void* address; uint32_t generation; };
            static Tag tags[16384] = {};
            static uint32_t generation = 0;
            uintptr_t key = reinterpret_cast<uintptr_t>(object);
            Tag& tag = tags[((key >> 4) ^ (key >> 18)) % 16384];
            if (kind == Reset)
                tag = {object, ++generation};
            c = tag.address == object ? tag.generation : 0;
        }
        if (kind == Tick) {
            tick = a;
            budget = 64;
            faults = 8;
        }
        if ((lane && !budget) || (kind == BadLink && !faults)) {
            ++dropped;
        } else {
            if (lane)
                --budget;
            if (kind == BadLink)
                --faults;
            const int saved = errno;
            Record r = {++sequence, now(CLOCK_MONOTONIC), now(CLOCK_REALTIME),
                        0x31544545, kind, tick, (dropped.load() & 0x7fffffffu) |
                        (missingSummary.load() ? 0x80000000u : 0u), a, b, c, d, e, 2166136261u};
            // Reject torn writes offline, including partially overwritten old slots.
            const auto* bytes = reinterpret_cast<const unsigned char*>(&r);
            for (unsigned i = 0; i < sizeof(r) - 4; ++i)
                r.hash = (r.hash ^ bytes[i]) * 16777619u;
            unsigned slot = lane * capacity + cursor[lane]++ % capacity;
            if (pwrite(fd, &r, sizeof(r), slot * sizeof(r)) != sizeof(r)) {
                ++dropped;
                if (!lane)
                    ++missingSummary;
            }
            errno = saved;
        }
        busy.clear(std::memory_order_release);
    }
};

inline Recorder& recorder()
{
    static Recorder state;
    return state;
}

inline void unit(Kind kind, const void* object, uint32_t id, uint32_t flag = 0)
{
    recorder().emit(kind, id, flag, 0, 0, 0, object);
}

// Only count draws of the generator bound on this physics thread. No extra draws.
struct Interval {
    const void* generator = nullptr;
    uint32_t draws = 0, inputs = 0, digest = 2166136261u;
};
inline thread_local Interval interval;

inline void input(unsigned type, unsigned slot)
{
    ++interval.inputs;
    interval.digest = (interval.digest ^ (type | (slot << 8))) * 16777619u;
}

inline void boundary(uint32_t tick, const void* generator, uint32_t seed)
{
    recorder().emit(Tick, tick, seed, interval.draws, interval.inputs, interval.digest);
    interval = {generator};
}

struct Phase {
    Kind end;
    Phase(Kind begin, Kind finish) : end(finish)
    {
        if (recorder().fd >= 0)
            recorder().emit(begin);
    }
    ~Phase()
    {
        if (recorder().fd >= 0)
            recorder().emit(end);
    }
};
}
#define EE_TRACE(...) do { if (EETrace::recorder().fd >= 0) { __VA_ARGS__; } } while (0)
#define EE_LINK_TRACE(...) do { if (EETrace::recorder().detail) { __VA_ARGS__; } } while (0)
#define EE_DRAW() do { if (EETrace::interval.generator == this) ++EETrace::interval.draws; } while (0)
#define EE_PHASE(name) EETrace::Phase tracePhase(EETrace::name##Begin, EETrace::name##End)
#else
#define EE_TRACE(...) ((void)0)
#define EE_LINK_TRACE(...) ((void)0)
#define EE_DRAW() ((void)0)
#define EE_PHASE(name) ((void)0)
#endif

// Only inspect relationships at the same addresses the mutation itself accesses.
#define EE_CHECK_LINK(invalid, flag) \
    EE_LINK_TRACE(if (invalid) EETrace::unit(EETrace::BadLink, this, this->mUnitID, flag))
