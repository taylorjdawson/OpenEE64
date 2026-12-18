// Offline dependencies for gather_credit.py. Preserve the virtual credit and the gross statistics.
#include "platform/wintypes.h"
#include <cassert>
#include <cmath>
#include "ee/EEResourceType.h"

struct Groups {
    long food = 0;
    void Reset(int group, long n) { assert(group == 7); food += n; }
};
struct EEPlayer {
    Groups mSavedGroups;
    long stock[7]{};
    virtual void AddResource(long i, long amount) { stock[i] += amount; }
    void AddGatheredResource(long, long);
};
struct Accounting {
    long spent[7]{};
    void Spend(long i, long amount) { spent[i] += amount; }
};
struct Civilization { Accounting* mResourceManager; };
struct EEComputerPlayer : EEPlayer {
    Civilization* mCivilizationManager;
    void AddResource(long, long) override;
};

enum { kUnitTypeSettlement, kUnitTypeTownCenter, kUnitTypeCapitol, kUnitTypeFarm,
       kUnitTypeGranaryImproved, kUnitTypeGranary, kActionGatherResource, kGraphicEffectDisbandUnitEmitter };
struct Class {
    long mUnitType = kUnitTypeFarm;
    long mGarrisonCapacity = 4;
    double mGarrisonBonus = 0.25;
    long mGatherTimes[3] = {0, 0, 11};
} *gUnitClassTable[6];
struct EEUnit {
    Class* mUnitClass = nullptr;
    long mResourceType = kResourceIron;
    int count = 3;
    void DepleteResource(int n) { count -= n; }
};
struct Command { int mType = kActionGatherResource; };
struct EEComplexUnit : EEUnit {
    EEPlayer* mPlayer = nullptr;
    long mResourceAmount = 0, mGarrisonCount = 0, mWorkTimer = 0;
    EEUnit *mLastResource = nullptr, *mMine = nullptr;
    Class* mStats = nullptr;
    Command* mCommand = nullptr;
    void CanTake(EEComplexUnit*, long) {}
    int DistanceSquaredToUnit(EEUnit*) { return 0; }
    void SetWorkTimer(long n) { mWorkTimer = n; }
};
struct EEEffectHandle {};
struct EEGraphicEffect { static int Get(int i) { return i; } };
struct Effects { void CreateUnitEffect(EEComplexUnit*, int, EEEffectHandle*, int, int, int) {} } effects;
struct World {
    Effects* mEffectManager = &effects;
    float mDepositFactor = 1.5f;
    World* GetGameVariant() { return this; }
} gWorld;
constexpr int kUUDropDistance = 10;
long UMFloatToLong(float n) { return lrintf(n); }
struct Physics { unsigned long mTickTimeMs = 2; } physics, *gPhysics = &physics;
struct EEUCBuilding { void Update(EEComplexUnit*) {} };
struct EEUCMiningBuilding : EEUCBuilding { void Update(EEComplexUnit*); };

#include "gather_bodies.inc"

static void exercise(EEPlayer& owner)
{
    Class farm, granary;
    granary.mUnitType = kUnitTypeGranary;
    gUnitClassTable[kUnitTypeGranary] = &granary;
    gUnitClassTable[kUnitTypeGranaryImproved] = &granary;
    EEUnit source, mine;
    source.mUnitClass = &farm;
    EEComplexUnit carrier, depot;
    carrier.mResourceType = kResourceFood;
    carrier.mResourceAmount = 8;
    carrier.mLastResource = &source;
    depot.mUnitClass = &granary;
    depot.mGarrisonCount = 1;
    depot.mPlayer = &owner;
    EEDepositLoad(&carrier, &depot);
    assert(owner.stock[kResourceFood] == 15 && owner.mSavedGroups.food == 15 && !carrier.mResourceAmount);

    EEUCMiningBuilding building;
    Command command;
    depot.mStats = &granary;
    depot.mCommand = &command;
    depot.mMine = &mine;
    depot.mWorkTimer = 2;
    building.Update(&depot);
    assert(!depot.mWorkTimer && mine.count == 3 && !owner.stock[kResourceIron]);
    building.Update(&depot);
    assert(depot.mWorkTimer == 11 && mine.count == 2 && owner.stock[kResourceIron] == 1);
}

int main()
{
    EEPlayer human;
    exercise(human);
    EEComputerPlayer computer;
    Accounting account;
    Civilization civ{&account};
    computer.mCivilizationManager = &civ;
    exercise(computer);
    assert(account.spent[kResourceFood] == 15 && account.spent[kResourceIron] == 1);
}
