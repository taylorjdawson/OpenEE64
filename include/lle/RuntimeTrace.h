// macOS host only. Keep one writer for calls from the game and native overrides.
#pragma once
#if defined(__APPLE__) && !defined(EE_MOD_NATIVE) && !defined(EE_NO_RUNTIME_TRACE)
#include <atomic>
#include <cstdint>

namespace EETrace {
enum Kind : uint32_t {
    Header, Plan, Before, After, Batch, LocalChecksum, Input, PeerChecksum,
    Connect, ConnectResult, Disconnect, DisconnectResult, WaitTimeout,
    SaveBegin, SaveEnd, LoadBegin, LoadEnd, NoProgress, Footer
};

inline std::atomic<bool> active{false};
void emit(Kind kind, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0,
          uint32_t d = 0, uint32_t e = 0, uint32_t pt = UINT32_MAX);

// Only count advances of the bound generator on the simulation thread.
struct Interval {
    const void* generator = nullptr;
    uint32_t draws = 0, inputs = 0;
};
inline thread_local Interval interval;

inline void input(uint32_t type, uint32_t slot, uint32_t pt)
{
    emit(Input, type, slot, ++interval.inputs, 0, 0, pt);
}

inline void boundary(Kind phase, uint32_t pt, const void* generator, uint32_t seed)
{
    emit(phase, seed, interval.draws, interval.inputs, 0, 0, pt);
    interval = {generator};
}
}
// Without a cold branch Apple Clang can resolve interval's thread-local
// address on every RNG draw, even when the recording flag is clear.
#define EE_TRACE(...) do { \
    if (__builtin_expect(EETrace::active.load(std::memory_order_relaxed), false)) { __VA_ARGS__; } \
} while (0)
#define EE_DRAW() EE_TRACE(if (EETrace::interval.generator == this) ++EETrace::interval.draws)
#else
#define EE_TRACE(...) ((void)0)
#define EE_DRAW() ((void)0)
#endif
