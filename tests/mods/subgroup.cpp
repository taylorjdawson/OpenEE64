#include <cassert>
#include <cstdio>
#include <vector>

static int freed;
struct EEComplexUnit {
    int refs;
    int area;
    int sight;
    bool mUnitClass;
    int GetReferenceCount() const { return refs; }
    int GetLineOfSight() const { return sight; }
    void Dereference() { if (--refs == 0) { ++freed; delete this; } }
};
bool EECPMayDraft(bool type) { return type; }
struct Combat {
    void ReleaseFromAreaGroups(EEComplexUnit* unit) {
        if (unit->area) {
            unit->area = 0;
            unit->Dereference();
        }
    }
};
struct EEPlayer { Combat* mCombatManager; };
struct Personnel {
    EEPlayer* mPlayer;
    int released = 0;
    void ReleaseRequest(int id) { assert(id == 7); ++released; }
};
struct EECPPersonnelRequest {
    struct Slot { EEComplexUnit* mUnit; };
    Personnel* mPersonnel;
    std::vector<Slot> mUnits;
    int mID = 7;
    int releases = 0;
    void Dereference() { ++releases; }
    bool IsEmpty() const { return mUnits.empty(); }
    void PopSlot();
    EEComplexUnit* PopSurvivingUnit();
};
struct EECPIntelligencePlayerFile {
    std::vector<int> seen;
    double GetScanRange(int n) { seen.push_back(n); return n; }
};
struct EECPIntelligence {
    EECPIntelligencePlayerFile file;
    EECPIntelligencePlayerFile* GetFile(EEPlayer*) { return &file; }
};
struct Commander { EECPIntelligence* mIntelligence; Personnel* mPersonnel; };
struct Group { struct { EEPlayer* mPlayer; } mTask; Commander* mCommander; };
struct EECPAttackSubGroupUnit {
    EEComplexUnit* unit;
    bool active = false;
    void Virtual48() { active = true; }
    ~EECPAttackSubGroupUnit() { unit->Dereference(); }
};
struct EECPAttackSubGroup {
    Group* mGroup;
    EECPPersonnelRequest* mRequest;
    std::vector<EECPAttackSubGroupUnit*> mUnits;
    float mScanRange = 4;
    int ranked = 0, refreshed = 0;
    void RankUnits() { ++ranked; }
    bool RegroupHere() { return true; }
    void RefreshUnits() { ++refreshed; }
    bool TakeRequestedUnits();
};
struct EECPASGAir : EECPAttackSubGroup { bool TakeRequestedUnits(); };
EECPAttackSubGroupUnit* EECPCreateSubGroupUnit(EEComplexUnit* unit, EECPAttackSubGroup*, bool) {
    ++unit->refs;
    return new EECPAttackSubGroupUnit{unit};
}
#include "methods.inc"

template<class T> void exercise(bool includeLast)
{
    freed = 0;
    Combat combat;
    EEPlayer player{&combat};
    Personnel personnel{&player};
    EECPIntelligence intel;
    Commander commander{&intel, &personnel};
    Group group{{&player}, &commander};
    EECPPersonnelRequest request{&personnel};
    T subgroup{};
    subgroup.mGroup = &group;
    subgroup.mRequest = &request;
    auto* held = new EEComplexUnit{3, 1, 12, true}; // slot, area and one other owner
    auto* cargo = new EEComplexUnit{2, 0, 8, false}; // slot and transport
    request.mUnits = {{held}, {nullptr}, {cargo}};
    if (includeLast) {
        request.mUnits.push_back({new EEComplexUnit{2, 1, 50, true}});
        request.mUnits.push_back({new EEComplexUnit{1, 0, 60, false}});
    }
    assert(subgroup.TakeRequestedUnits());
    assert(freed == (includeLast ? 2 : 0));
    assert(request.IsEmpty() && !subgroup.mRequest && personnel.released == 1 && request.releases == 1);
    assert(subgroup.ranked == 1 && subgroup.refreshed == 1);
    assert((intel.file.seen == std::vector<int>{8, 12}));
    assert(subgroup.mUnits.size() == 2 && subgroup.mUnits[0]->unit == cargo && subgroup.mUnits[1]->unit == held);
    assert(held->refs == 2 && cargo->refs == 2 && !held->area);
    std::printf("%g %d %d\n", subgroup.mScanRange, held->refs, cargo->refs);
    for (auto* entry : subgroup.mUnits) {
        assert(entry->active);
        delete entry;
    }
    held->Dereference();
    cargo->Dereference();
    const int old = freed;
    request.mUnits.push_back({new EEComplexUnit{1, 0, 0, false}});
    request.PopSlot();
    assert(request.IsEmpty() && freed == old + 1);
}

int main(int argc, char**)
{
    exercise<EECPAttackSubGroup>(argc > 1);
    exercise<EECPASGAir>(argc > 1);
}
