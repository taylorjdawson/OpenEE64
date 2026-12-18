// Offline arm64 fixture, built by engine_chains.py. Exercise the real loader's table checks,
// installation and removal. No game startup, dynamic library, data or configuration.
#include <cassert>
#include <strings.h>
#include "EEModNative.cpp"

EEModManager gModManager;
EEModManager::EEModManager() = default;
const EEMod* EEModManager::FindActive(const std::string&) const { return nullptr; }
void EEModManager::Log(const char*, ...) {}
int PlatStrICmp(const char* a, const char* b) { return strcasecmp(a, b); }

// Minimal dependencies for the two production bodies. Observe both arguments across the ABI.
static std::string order;
static int visits;
static constexpr long player = (1L << 34) + 7;

struct EEGameOptions {
    unsigned long mMapSize;
    void GetMapDimensions(long&, long&);
};
bool EEModGetMapSizeDimensions(long size, long& w, long& h)
{
    if (size != 7)
        return false;
    w = 250;
    h = 300;
    return true;
}
struct EECivilizationManager {
    struct Category { long mUnitSet = 17; } mCategories[1];
    void SplitAttribute(unsigned short id, unsigned long* category, unsigned long* index) {
        *category = 0;
        *index = id;
    }
    bool LookupLevel(unsigned short id, float* value, void*) {
        *value = 1.5f;
        return id == 0x8001;
    }
    bool ApplyUpgrade(unsigned short, long);
};
struct EECBProcessUpgrade {
    EECBProcessUpgrade(long p, unsigned long category, unsigned long index, float value) {
        assert(p == player && !category && index == 0x8001 && value == 1.5f);
    }
};
struct UnitSets {
    void ForEach(long set, EECBProcessUpgrade*) {
        assert(set == 17);
        ++visits;
    }
} gUnitSetManager;

#include "chain_bodies.inc"

using Upgrade = bool (*)(EECivilizationManager*, unsigned short, long);
using Dimensions = void (*)(EEGameOptions*, long&, long&);

template<char ID> struct Provider {
    static inline void* nextUpgrade;
    static inline void* nextDimensions;
    static bool upgrade(EECivilizationManager* self, unsigned short id, long p) {
        order += ID;
        return reinterpret_cast<Upgrade>(nextUpgrade)(self, id, p);
    }
    static void dimensions(EEGameOptions* self, long& w, long& h) {
        order += ID;
        reinterpret_cast<Dimensions>(nextDimensions)(self, w, h);
    }
    static void install() {
        EEMod mod;
        mod.mID = ID;
        EEModOverride entries[] = {
            {upgradeName, reinterpret_cast<void*>(upgrade), &nextUpgrade},
            {dimensionsName, reinterpret_cast<void*>(dimensions), &nextDimensions},
        };
        EEModOverrideTable table = {2, entries};
        std::string why;
        mod.mIsSimulation = false;
        assert(!EEModCheckOverrides(mod, table, "fixture", why));
        mod.mIsSimulation = true;
        entries[1].mName = "unavailable";
        assert(!EEModCheckOverrides(mod, table, "fixture", why));
        assert(why.find("not a marked function") != std::string::npos);
        entries[1].mName = dimensionsName;
        assert(EEModCheckOverrides(mod, table, "fixture", why));
        EEModSetOverrides(mod, table);
    }
};

static void exercise(const std::string& expected)
{
    EECivilizationManager civ;
    visits = 0;
    order.clear();
    assert(!civ.ApplyUpgrade(1, player) && !visits && order == expected);
    order.clear();
    assert(civ.ApplyUpgrade(0x8001, player) && visits == 1 && order == expected);
    const long sides[] = {42, 58, 75, 105, 160, 220, 0, 250};
    for (unsigned long size = 0; size < 8; ++size) {
        EEGameOptions opts{size};
        long w = -1, h = -1;
        order.clear();
        opts.GetMapDimensions(w, h);
        assert(order == expected && w == sides[size] && h == (size == 7 ? 300 : w));
    }
}

int main()
{
    exercise("");
    if (!gEEModOverridableCount)
        return 0; // unmarked control
    Provider<'A'>::install();
    exercise("A");
    Provider<'B'>::install();
    exercise("BA");
    EEModDropOverrides("A");
    exercise("B");
    Provider<'A'>::install();
    exercise("AB");
    EEModDropOverrides("A");
    exercise("B");
    EEModDropOverrides("B");
    exercise("");
}
