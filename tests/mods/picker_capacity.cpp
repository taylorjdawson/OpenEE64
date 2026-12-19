#include <cassert>
#include <unordered_set>
#include <vector>

static bool gFreeCamera, gOrthographicView, gHiddenUnitsMode;
static int gU4E8F08;
constexpr int kMinPickPixelSize = 1, kUnitTypePathPoint = 2, kUnitCategoryAmbient = 3, kUnitRolePlayerMissile = 4;
struct GETransformation {};
struct GEPhysicalModel {
    void SetLocation(const GETransformation&) {}
    void SetFrame(int) {}
    void SetScale(float) {}
    void SetModel(void *) {}
};
struct EEUnitClass {
    int mUnitType{}, mCategory{};
    bool mIsProjectile{};
    bool HasRole(int) { return false; }
};
struct EEUnitClassUpgrade { float mScale = 1; };
struct EEComplexUnit;
struct EEUnit {
    int refs{};
    EEUnitClass type, *mUnitClass = &type;
    EEUnitClassUpgrade stats, *mStats = &stats;
    EEComplexUnit *unit{};
    void *mModels[1]{};
    EEUnit *GetModel() { return this; }
    EEComplexUnit *GetComplexUnit() { return unit; }
    void Reference() { ++refs; }
    void Dereference() { assert(refs > 0); --refs; }
};
struct EEComplexUnit : EEUnit {
    GEPhysicalModel mPhysicalModel;
    EEComplexUnit *mPreviousPart{}, *mNextPart{};
};
struct EEUnitPickerEntry : GEPhysicalModel { EEUnit *mUnit{}; };
struct EEUnitPicker {
    EEUnitPickerEntry *mEntries{};
    unsigned long mCount{}, mCapacity{};
    int mViewport{};
    bool mOrthographic{}, mShowHiddenUnits{};
    std::unordered_set<EEUnit *> mUnits;
    std::vector<EEComplexUnit *> mCarriers;
    void AddUnit(EEUnit *, const GETransformation&, float);
    void ReferenceCarriers(EEComplexUnit *);
    bool Contains(EEUnit *);
    void Clear();
    void Reset();
};
#include "picker.inc"

int main() {
    EEUnitPicker picker;
    EEComplexUnit unit, rider;
    EEUnit other;
    unit.unit = &unit;
    unit.mNextPart = &rider;
    picker.AddUnit(&unit, {}, 2);   // no storage
    assert(!unit.refs && !rider.refs);
    picker.mCapacity = 1;
    picker.mEntries = new EEUnitPickerEntry[1];
    picker.AddUnit(&unit, {}, 0);
    assert(!unit.refs && !picker.Contains(&unit));
    picker.AddUnit(&unit, {}, 2);
    picker.AddUnit(&other, {}, 2);   // full
    assert(picker.Contains(&unit) && !picker.Contains(&other));
    assert(unit.refs == 1 && rider.refs == 1 && !other.refs);
    picker.Reset();
    assert(!unit.refs && !rider.refs && !picker.Contains(&unit) && picker.mCapacity == 2);
    picker.AddUnit(&other, {}, 2);
    assert(other.refs == 1 && picker.Contains(&other));
    picker.Clear();
    assert(!other.refs && !picker.Contains(&other));
    delete[] picker.mEntries;
}
