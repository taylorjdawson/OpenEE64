// Included once by the host's main unit. No game headers, startup dependencies or signal handlers.
#pragma once
#include "lle/RuntimeTrace.h"
#if defined(__APPLE__) && !defined(EE_MOD_NATIVE) && !defined(EE_NO_RUNTIME_TRACE)
#include <CommonCrypto/CommonDigest.h>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <fcntl.h>
#include <new>
#include <poll.h>
#include <pthread.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace EETrace {
constexpr uint32_t Magic = 0x32544545;
constexpr unsigned Capacity = 65536, Limit = 524288;
struct Record {
    uint64_t sequence;
    uint32_t magic;
    Kind kind;
    uint32_t pt, data[10], hash;
};
static_assert(sizeof(Record) == 64);

// A write at the process file-size limit can deliver SIGXFSZ before
// returning an error. Check on the writer thread, never in a game hook.
static bool fits(int fd, size_t size)
{
    rlimit limit;
    if (getrlimit(RLIMIT_FSIZE, &limit) != 0)
        return false;
    if (limit.rlim_cur == RLIM_INFINITY)
        return true;
    struct stat info;
    return !fstat(fd, &info) && size <= limit.rlim_cur && info.st_size >= 0
        && uint64_t(info.st_size) <= limit.rlim_cur - size;
}

// A launcher's log pipe may be full or have lost its reader. Keep these
// optional status lines short and never install a process signal handler.
static int statusFD = -1;
static void status(const char* format, ...) __attribute__((format(printf, 1, 2)));
static void status(const char* format, ...)
{
    int fd = statusFD;
    if (fd < 0)
        return;
    char message[192];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    struct stat info;
    if (n <= 0 || size_t(n) >= sizeof(message) || fstat(fd, &info))
        return;
    if (S_ISREG(info.st_mode)) {
        if (fits(fd, n))
            write(fd, message, n);
    } else if (S_ISFIFO(info.st_mode) || S_ISSOCK(info.st_mode)) {
        pollfd ready{fd, POLLOUT, 0};
        if (poll(&ready, 1, 0) != 1 || ready.revents != POLLOUT)
            return;
        // macOS shares this flag across descriptor duplicates. Restore it
        // immediately after this one write, preserving any inherited setting.
        int previous = fcntl(fd, F_GETNOSIGPIPE);
        if (previous < 0 || (!previous && fcntl(fd, F_SETNOSIGPIPE, 1) < 0))
            return;
        write(fd, message, n);
        if (!previous)
            fcntl(fd, F_SETNOSIGPIPE, 0);
    } else if (S_ISCHR(info.st_mode)) {
        write(fd, message, n);
    }
}

static bool persist(int fd, Record* batch, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        auto bytes = reinterpret_cast<const unsigned char*>(&batch[i]);
        uint32_t hash = 2166136261u;
        for (unsigned j = 0; j < sizeof(Record) - 4; ++j)
            hash = (hash ^ bytes[j]) * 16777619u;
        batch[i].hash = hash;
    }
    // Never write a clean footer after a short write, even if storage recovers.
    size_t bytes = n * sizeof(Record);
    return fits(fd, bytes) && write(fd, batch, bytes) == ssize_t(bytes);
}

#include "RuntimeSummary.inl"

static bool configure(Record* start)
{
    const char* plan = getenv("EE_TRACE_PLAN");
    const char* digest = getenv("EE_TRACE_MANIFEST");
    if (!plan || !digest || strlen(digest) != 64)
        return false;
    Record& header = start[0];
    Record& ranges = start[1];
    header = {0, Magic, Header, 0, {}, 0};
    ranges = {1, Magic, Plan, 0, {}, 0};
    ranges.data[4] = 31; // pre/post, broadcast metadata, engine draws, CT, persistence
    uint32_t* fields[] = {&header.data[1], &header.pt, &header.data[0], &ranges.data[0],
                          &ranges.data[1], &ranges.data[2], &ranges.data[3]};
    // An impossible planned PT interval keeps observations inconclusive
    // even in readers that predate this option.
    bool observe = !strcmp(plan, "1:observe") || !strcmp(plan, "2:observe");
    if (observe) {
        header.data[1] = plan[0] - '0';
        for (unsigned i = 1; i < 7; ++i)
            *fields[i] = UINT32_MAX;
    } else {
        const char* end = plan + strlen(plan);
        for (unsigned i = 0; i < 7; ++i) {
            auto parsed = std::from_chars(plan, end, *fields[i]);
            if (parsed.ec != std::errc() || *parsed.ptr != (i == 6 ? '\0' : ':'))
                return false;
            plan = parsed.ptr + 1;
        }
    }
    bool any = false;
    for (unsigned i = 2; i < 10; ++i, digest += 8) {
        auto parsed = std::from_chars(digest, digest + 8, header.data[i], 16);
        if (parsed.ec != std::errc() || parsed.ptr != digest + 8)
            return false;
        any |= header.data[i] != 0;
    }
    if (observe)
        return any;
    return any && (header.data[1] == 1 || header.data[1] == 2) && header.pt <= header.data[0]
        && header.data[0] < UINT32_MAX && ranges.data[0] <= ranges.data[1];
}

static int createFile(const char* root)
{
    if (*root != '/' || root[strlen(root) - 1] == '/')
        return -1;
    int dir = open(root, O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dir < 0)
        return -1;
    struct stat info{};
    int fd = -1;
    if (!fstat(dir, &info) && info.st_uid == geteuid() && (info.st_mode & 0777) == 0700) {
        constexpr int flags = O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW;
        fd = openat(dir, "capture-1.eet", flags, 0600);
        if (fd < 0 && errno == EEXIST)
            fd = openat(dir, "capture-2.eet", flags, 0600);
    }
    close(dir);
    // GUI launches can have closed standard streams. Never leave the
    // private trace where unrelated stdout/stderr writes can enter it.
    if (fd >= 0 && fd <= STDERR_FILENO) {
        int moved = fcntl(fd, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
        close(fd);
        fd = moved;
    }
    return fd;
}

struct Recorder {
    Record queue[Capacity];
    int fd = -1;
    Summary* summary = nullptr;
    ~Recorder() { delete summary; }
    pthread_t thread{};
    // Many producers, one consumer. The writer never holds the producer gate.
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    std::atomic<uint64_t> lost{0};
    std::atomic<unsigned> head{0}, tail{0};
    std::atomic<bool> stopping{false}, capped{false};
    std::atomic<uint32_t> completed{UINT32_MAX};
    unsigned highWater = 0;

    void enqueue(Kind kind, uint32_t pt, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
    {
        if (busy.test_and_set(std::memory_order_acquire)) {
            ++lost;
            return;
        }
        unsigned next = head.load(std::memory_order_relaxed);
        unsigned used = next - tail.load(std::memory_order_acquire);
        if (next >= (summary ? SummaryLimit : Limit - 3)) {
            ++lost;
            capped = true;
            active = false;
        } else if (used == Capacity) {
            ++lost;
        } else {
            if (kind == After)
                completed = pt;
            if (pt == UINT32_MAX)
                pt = completed.load();
            queue[next % Capacity] = {next + 2, Magic, kind, pt, {a, b, c, d, e}, 0};
            if (highWater < used + 1)
                highWater = used + 1;
            head.store(next + 1, std::memory_order_release);
        }
        busy.clear(std::memory_order_release);
    }

    bool drain()
    {
        unsigned done = 0;
        uint32_t lastPT = UINT32_MAX, lastCT = UINT32_MAX, seen = UINT32_MAX;
        uint64_t reported = 0, since = 0;
        bool announced = false;
        for (;;) {
            bool stop = stopping.load();
            unsigned available = head.load(std::memory_order_acquire) - done;
            uint64_t dropped = lost.load();
            if (dropped && !reported) {
                status("Trace losing data, dropped=%llu\n", (unsigned long long)dropped);
                reported = dropped;
            }
            if (capped && !announced) {
                status("Trace stopped at size limit\n");
                announced = true;
            }
            if (available) {
                unsigned index = done % Capacity;
                unsigned count = available < Capacity - index ? available : Capacity - index;
                for (unsigned i = index; i < index + count; ++i) {
                    if (summary) {
                        summary->consume(queue[i]);
                        if (summary->stats.data[Summary::Steps] == BlockSteps && !summary->flush(fd, lost.load()))
                            return false;
                    }
                    if (queue[i].kind == After)
                        lastPT = queue[i].pt;
                    if (queue[i].kind == Batch)
                        lastCT = queue[i].data[0];
                    if (summary)
                        queue[i] = {};
                }
                if (!summary && !persist(fd, queue + index, count))
                    return false;
                done += count;
                tail.store(done, std::memory_order_release);
            } else if (stop) {
                break;
            } else {
                usleep(20000);
            }
            uint64_t now = clock_gettime_nsec_np(CLOCK_MONOTONIC);
            uint32_t current = completed.load();
            if (current != seen) {
                since = now;
                seen = current;
            } else if (seen != UINT32_MAX && now - since >= 10000000000ULL) {
                EE_TRACE(emit(NoProgress, 10));
                since = now;
            }
        }
        uint64_t missing = lost.load(), produced = done + missing;
        Record end = {done + 2, Magic, Footer, completed.load(),
                      {uint32_t(produced), uint32_t(produced >> 32), uint32_t(missing),
                       uint32_t(missing >> 32), highWater, lastPT, lastCT, 1}, 0};
        if (summary && !summary->finish(fd, missing, end))
            return false;
        return fsync(fd) == 0 && persist(fd, &end, 1);
    }

    static void* run(void* context)
    {
        auto* self = static_cast<Recorder*>(context);
        bool ok = self->drain();
        if (!ok)
            active = false;
        if (close(self->fd) != 0)
            ok = false;
        status("Trace %s %s=%u dropped=%llu\n", ok ? "closed" : "failed, tail unknown",
                self->summary ? "processed" : "persisted", self->tail.load(), (unsigned long long)self->lost.load());
        return nullptr;
    }
};

static Recorder* recorder;
static std::atomic<unsigned> producers{0};

void emit(Kind kind, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t pt)
{
    // A hook can race shutdown between the relaxed fast check and entry here.
    ++producers;
    if (active.load())
        recorder->enqueue(kind, pt, a, b, c, d, e);
    --producers;
}

struct Session {
    Session()
    {
        const char* root = getenv("EE_RUNTIME_TRACE");
        if (!root)
            return;
        int saved = errno;
        // Keep the original log destination even if the game reuses fd 2.
        statusFD = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
        Record start[2];
        const char* mode = getenv("EE_TRACE_MODE");
        bool compact = mode && !strcmp(mode, "summary");
        bool valid = !mode || compact || !strcmp(mode, "detail");
        int fd = valid && configure(start) ? createFile(root) : -1;
        if (compact && fd >= 0)
            start[0].magic = start[1].magic = SummaryMagic;
        // Never pass this opt-in to a child or automatic game restart.
        unsetenv("EE_RUNTIME_TRACE");
        unsetenv("EE_TRACE_MODE");
        unsetenv("EE_TRACE_PLAN");
        unsetenv("EE_TRACE_MANIFEST");
        if (fd >= 0 && persist(fd, start, 2))
            recorder = new (std::nothrow) Recorder;
        if (recorder)
            recorder->fd = fd;
        if (recorder && compact)
            recorder->summary = new (std::nothrow) Summary(start);
        if (recorder && (!compact || recorder->summary) && !pthread_create(&recorder->thread, nullptr, Recorder::run, recorder)) {
            active = true;
            if (start[0].pt == UINT32_MAX)
                status("Trace observation only, no planned comparison\n");
            status("Trace active, local %s only, event capacity=%u\n",
                    compact ? "summary" : "detail", compact ? SummaryLimit : Limit - 3);
        } else {
            if (fd >= 0)
                close(fd);
            delete recorder;
            recorder = nullptr;
            status("Trace failed to start, check plan, directory and retention limit\n");
            if (statusFD >= 0)
                close(statusFD);
            statusFD = -1;
        }
        errno = saved;
    }
    ~Session()
    {
        if (!recorder)
            return;
        active = false;
        while (producers.load())
            usleep(1000);
        recorder->stopping = true;
        pthread_join(recorder->thread, nullptr);
        if (statusFD >= 0)
            close(statusFD);
        statusFD = -1;
        delete recorder;
        recorder = nullptr;
    }
};
}
#define EE_TRACE_SESSION() EETrace::Session traceSession
#else
#define EE_TRACE_SESSION() ((void)0)
#endif
