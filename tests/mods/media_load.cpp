// Actual manager functions with synthetic storage and a checked manager lock.
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
using UString = std::string;
using Frames = std::map<unsigned long, long>;
static void sprintf(UString& to, const char *format, unsigned long index) {
    char buf[80];
    std::snprintf(buf, sizeof buf, format, index);
    to = buf;
}
static constexpr int kErrorOK = 0, kFileAccessRead = 1;
static int files, opens, loads, failures, alive;
struct Lock {
    bool held{};
    void Enter() { assert(!held); held = true; }
    void Leave() { assert(held); held = false; }
};
static Lock lock;
struct TSScheduler { static int GetCurrentThreadIndex() { return 0; } };
struct FSFileSpec {
    FSFileSpec() { ++files; }
    ~FSFileSpec() { --files; }
    int Open(int mode) { assert(mode == kFileAccessRead && lock.held); ++opens; return 0; }
    int Close() { return 0; }
    int GetVolume() { return 0; }
    int GetDirectory() { return 0; }
    int GetFile() { return 0; }
};
static int GEFindModelFile(void *, const UString& name, FSFileSpec *&file) {
    assert(lock.held);
    if (name == "absent.cem") return 1;
    file = new FSFileSpec;
    return 0;
}
static void GEReportModelFile(int, int, int) {}
struct UReferenceCounter {
    int mReferenceCount = 1;
    virtual ~UReferenceCounter() = default;
    void Reference() { ++mReferenceCount; }
    void Dereference() { if (!--mReferenceCount) delete this; }
};
struct GEModelManager;
struct GEModel : UReferenceCounter {
    GEModelManager *mManager;
    explicit GEModel(GEModelManager *manager) : mManager(manager) { ++alive; }
    ~GEModel() { --alive; }
    int size = 4;
    int SizeOf() { return size; }
    int Load(FSFileSpec&, Frames& frames, bool) {
        assert(lock.held && frames.at(1) == 7);
        ++loads;
        if (!failures) return 0;
        --failures;
        frames.clear();
        return 9;
    }
    void Dereference();
};
struct GEModelManager {
    Lock *mCriticalSection = &lock;
    std::map<UString, GEModel *> mModels;
    int mMemoryFootprint{};
    void *mPath{};
    GEModel *Stock(const UString&, Frames&);
    GEModel *LoadModel(const UString&, Frames&);
    GEModel *LoadModelInternal(const UString&, Frames&, bool, bool (*)(GEModel *, void *), void *);
    GEModel *AcquireModel(const UString&, Frames&, bool (*)(GEModel *, void *), void *);
    long RemoveModel(GEModel *);
};
#include "manager.inc"

static bool prepare(GEModel *m, void *ctx) {
    assert(lock.held && m->mReferenceCount == 1);
    for (const auto& pair : m->mManager->mModels) assert(pair.second != m);
    m->size += 3;
    return ctx != nullptr;
}
int main() {
    for (bool old : {true, false}) {
        GEModelManager manager;
        Frames frames{{1,7}};
        auto acquire = [&](const char *name) {
            if (!old) return manager.AcquireModel(name, frames, nullptr, nullptr);
            auto *m = manager.Stock(name, frames);
            if (m) m->Reference();
            return m;
        };
        assert(!acquire("absent"));
        auto *first = acquire("piece");
        auto *repeat = acquire("piece");
        assert(first == repeat && first->mReferenceCount == 3 && manager.mMemoryFootprint == 4);
        repeat->Dereference();
        first->Dereference();
        assert(!lock.held && !alive && !files && !manager.mMemoryFootprint && manager.mModels.empty());
    }
    GEModelManager manager;
    Frames frames{{1,7}};
    auto *ordinary = manager.AcquireModel("piece", frames, nullptr, nullptr);
    auto *one = manager.AcquireModel("piece", frames, prepare, &manager);
    auto *two = manager.AcquireModel("piece", frames, prepare, &manager);
    assert(one != ordinary && two != one && two != ordinary && ordinary->size == 4);
    assert(manager.mMemoryFootprint == 18 && manager.mModels.size() == 3);
    one->Dereference();
    auto *three = manager.AcquireModel("piece", frames, prepare, &manager);
    assert(three != two && manager.mModels.size() == 3 && manager.mMemoryFootprint == 18);
    auto *declined = manager.AcquireModel("piece", frames, prepare, nullptr);
    assert(declined == ordinary && alive == 3 && ordinary->size == 4);
    failures = 1;
    auto *fallback = manager.AcquireModel("piece", frames, prepare, &manager);
    assert(fallback == ordinary && frames.at(1) == 7 && alive == 3);
    fallback->Dereference();
    declined->Dereference();
    ordinary->Dereference();
    two->Dereference();
    three->Dereference();
    assert(!alive && !files && manager.mMemoryFootprint == 0 && manager.mModels.empty());
    failures = 1;
    auto *retry = manager.AcquireModel("fresh", frames, prepare, &manager);
    assert(retry && retry->size == 4 && retry->mReferenceCount == 2);
    retry->Dereference();
    assert(!alive && !files && opens == loads && !lock.held);
}
