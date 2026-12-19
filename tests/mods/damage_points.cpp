// Synthetic graphics and effect handles for the real EE and AoC damage steps.
#include <cassert>
#include <climits>
#include <cmath>
#include <map>
#include <vector>
#include "ee/EEModOverride.h"

struct GEModel {};
static int released;
struct EETagPointList {
    unsigned long count;
    unsigned long GetNumTagPoints() { return count; }
    void Clear() { count = 0; }
    ~EETagPointList() { assert(!count); ++released; }
};
using Lists = std::map<const GEModel*, EETagPointList*>;
struct EEGraphicObject {
    GEModel* mModels[14]{};
    std::map<long, Lists*> mTagPointMaps;
    EETagPointList* GetTagPoints(unsigned long, long);
    void release() {
        decltype(mTagPointMaps)::iterator theKind;
        Lists::iterator theModel;
#include "cleanup.inc"
    }
};
#include "graphic.inc"

using EEEffectHandle = int;
long UMFloatToLong(float v) { return lrintf(v); }
struct EEPlayer { bool IsAlly(EEPlayer*) { return false; } } player;
struct EEUnit {
    EEGraphicObject* model;
    EEUnit *mComplexUnit = this, *mPreviousPart = nullptr;
    bool mTileNode = true, cloaked = false;
    int hp = 1;
    EEGraphicObject* GetModel() { return model; }
    EEUnit* GetComplexUnit() { return this; }
    EEPlayer* GetPlayer() { return &player; }
    bool GetTileNode() { return mTileNode; }
    bool GetIsCloaked() { return cloaked; }
    unsigned long GetAnimation() { return 13; }
    int GetHitPoints() { return hp; }
    EEUnit* GetStats() { return this; }
    float GetMaxHitPoints() { return 100; }
};
using EEComplexUnit = EEUnit;
struct World {
    int live = 0;
    EEPlayer* GetCurrentPlayer() { return &player; }
    World* GetEffectManager() { return this; }
    void CreateUnitEffect(EEUnit*, void*, int* out, int, size_t, int) { *out = ++live; }
    void DestroyEffect(int) { assert(live > 0); --live; }
} gWorld;
constexpr long tag = (1L << 34) + 5;
struct EEEDamagedEffect {
    EEUnit* mUnit;
    bool mIsFinished = false;
    long mTagPointKind = tag;
    std::vector<int> mPrimaryEffects, mSecondaryEffects;
    EEUnit* GetUnit() { return mUnit; }
    EEEDamagedEffect* GetGraphicEffect() { return this; }
    EEEDamagedEffect* GetLinkedEffect1() { return this; }
    EEEDamagedEffect* GetLinkedEffect2() { return this; }
    float GetParam2() { return 0.5f; }
    long Step();
    long StepAoC();
};
#include "steps.inc"

int main()
{
    for (bool aoc : {false, true}) {
        GEModel first, last, empty;
        EEGraphicObject graphic;
        graphic.mModels[0] = &first;
        graphic.mModels[13] = &last;
        graphic.mModels[2] = &empty;
        auto* lists = new Lists{{&first, new EETagPointList{2}}, {&last, new EETagPointList{4}}, {&empty, nullptr}};
        graphic.mTagPointMaps[tag] = lists;
        graphic.mTagPointMaps[7] = nullptr;
        assert(EEGetDamageTagPoints(&graphic, 13, tag) == lists->at(&last));
        assert(!EEGetDamageTagPoints(nullptr, 0, tag));
        for (unsigned long i : {1UL, 2UL, 14UL, ULONG_MAX})
            assert(!EEGetDamageTagPoints(&graphic, i, tag));
        assert(!EEGetDamageTagPoints(&graphic, 0, 5) && !EEGetDamageTagPoints(&graphic, 0, 7));
        EEUnit unit{&graphic}, child{nullptr};
        child.mPreviousPart = &unit;
        EEEDamagedEffect effect{&child};
        auto step = [&] { return aoc ? effect.StepAoC() : effect.Step(); };
        assert(step() == 0 && gWorld.live == 8);
        effect.mUnit = &unit;
        unit.mTileNode = false;
        assert(step() == 0 && gWorld.live == 4);
        effect.mTagPointKind = 7;
        assert(step() == 0 && gWorld.live == 2);
        unit.mTileNode = true;
        unit.cloaked = true;
        assert(step() == 0 && gWorld.live == (aoc ? 0 : 2));
        unit.cloaked = false;
        assert(step() == 0 && gWorld.live == 2);
        unit.hp = 100;
        assert(step() == 0 && !gWorld.live && effect.mIsFinished == aoc);
        assert(step() == (aoc ? 7 : 0));
        assert(graphic.mTagPointMaps.size() == 2 && lists->size() == 3);
        graphic.release();
        assert(graphic.mTagPointMaps.empty() && !EEGetDamageTagPoints(&graphic, 13, tag));
    }
    assert(released == 4);
    return 0;
}
