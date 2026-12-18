// Compile with paratrooper_regression.py. It extracts the complete ReleaseUnit body
// from the supplied source without rewriting it. Only its collaborators are mocked.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <memory>
#include <vector>

enum { kUnitTypeParatrooperPlane, kUnitTypeNavyYard, kUnitCategoryAirplane,
       kUnitCategoryNavalBuilding, kUnitCategorySpaceBuilding, kUnitCategoryPlanetSpaceship,
       kUnitFamilyAircraft, kUnitFamilySpaceFighter, kUnitFamilyBomber, kActionTakeoff };
bool UIsNone32(unsigned long id) { return uint32_t(id) == UINT32_MAX; }
unsigned long UMFloorUnsigned(float n) { return std::floor(n); }
float UMCos(float n) { return std::cos(n); }
struct GE2DPoint {
    float x, y;
    GE2DPoint(float x, float y) : x(x), y(y) {}
    float GetX() const { return x; }
    float GetY() const { return y; }
    void SetX(float n) { x = n; }
    void SetY(float n) { y = n; }
};
struct GE3DPoint : GE2DPoint {
    float z;
    GE3DPoint(float x=0, float y=0, float z=0) : GE2DPoint(x,y), z(z) {}
    float GetZ() const { return z; }
    void SetZ(float n) { z = n; }
};
struct GEOrientation : GE3DPoint {
    using GE3DPoint::GE3DPoint;
    float GetYaw() { return x; }
};
struct GETransformation {
    void SetPosition(float, float, float) {}
    void SetOrientationYPR(float, float, float) {}
    void ConvertToOrientation(GEOrientation&) { assert(false); }
};
struct EETagPointList {
    struct Point { void GetPoint(int, GETransformation&, GE3DPoint&) { assert(false); } };
    std::vector<Point*> mPoints;
    void Scale(GETransformation&, float) { assert(false); }
};

struct EEComplexUnit;
struct EEUnitGoal {
    GE3DPoint point;
    bool suits;
    EEUnitGoal(float x, float y, bool suits=true) : point(x,y), suits(suits) {}
    virtual ~EEUnitGoal() = default;
    virtual EEUnitGoal* Clone() { return new EEUnitGoal(*this); }
    bool Suits(EEComplexUnit*) { return suits; }
    void GetGoalLocation(GE3DPoint& p) { p = point; }
};
struct EEUGLocation : EEUnitGoal {
    EEUGLocation(GE3DPoint* p, bool, bool, bool, float, bool, bool) : EEUnitGoal(p->x,p->y) {}
    EEUGLocation(GE2DPoint p, bool, bool, bool, float, bool, bool) : EEUnitGoal(p.x,p.y) {}
};
struct EEUGUnloadTransport : EEUnitGoal {
    EEUGUnloadTransport(EEComplexUnit*, long x, long y, bool) : EEUnitGoal(x,y) {}
};
struct EEUGAttackUnit : EEUnitGoal {
    using EEUnitGoal::EEUnitGoal;
    EEComplexUnit* mTarget = nullptr;
    EEUnitGoal* Clone() override { return new EEUGAttackUnit(*this); }
};
struct UnitClass {
    int mCategory = kUnitCategoryAirplane, mAirTrafficType = 1, mFamily = kUnitFamilyBomber;
    int mUnitType = kUnitTypeParatrooperPlane, changes = 0;
    bool mIsParatrooperBomber = true;
    float GetCruiseAltitude() { return 1; }
    void ActionChanged(EEComplexUnit*) { ++changes; }
};
struct EEUCBuilding : UnitClass {
    long mTileSize = 4;
    void ReleaseUnit(EEComplexUnit*);
};
struct Player {
    bool human = false;
    bool IsHuman() { return human; }
    struct Traffic {
        int removed = 0;
        void RemoveFromTakeoffQueues(EEComplexUnit*) { ++removed; }
    } traffic;
    Traffic* mAirTraffic[1] = { &traffic };
};
struct EEComplexUnit {
    struct Tile { float mHeight = 0; } tile, *mTile = &tile;
    struct Model {
        EETagPointList* mTagPoints[1] = {};
        GETransformation GetLocation() { return {}; }
        void SetScale(float) {}
        float GetScale() { return 1; }
        int GetFrame() { return 0; }
    } mPhysicalModel, *mStats = &mPhysicalModel;
    Model* GetModel() { return &mPhysicalModel; }
    int GetAnimation() { return 0; }
    GEOrientation mOrientation;
    int mFacing = 0, mPlanetID = 0, mHitPoints = 10;
    long GetTileX() { return 7; }
    long GetTileY() { return 11; }
    bool mIsDetachedFromAI = false, reloaded = false;
    UnitClass* mUnitClass = nullptr;
    Player* mPlayer = nullptr;
    EEComplexUnit *passenger = nullptr, *base = nullptr;
    unsigned long mExitingUnitID = 42;
    int launches = 0;
    EEComplexUnit* FindPassenger(unsigned long) { return passenger; }
    EEComplexUnit* UnloadCargoByID(unsigned long, GETransformation&) { return passenger; }
    void LoadCargo(EEComplexUnit* u, bool, int) { assert(u == passenger); reloaded = true; }
    void SetExitingUnitID(unsigned long id) { mExitingUnitID = id; }
    void SetHomeBase(EEComplexUnit* b) { base = b; }
    void StartAction(int action) { assert(action == kActionTakeoff); ++launches; }
    struct Queue { std::deque<EEUnitGoal*> mGoals; };
    std::vector<Queue> mGoalQueues = std::vector<Queue>(5);
    std::vector<std::unique_ptr<EEUnitGoal>> issued;
    EEUnitGoal* current = nullptr;
    EEUnitGoal* GetGoal() { return current; }
    auto& GetQueueGoals(unsigned long n) { return mGoalQueues.at(n).mGoals; }
    EEUnitGoal* GetQueuedGoal(unsigned long n) {
        return n < mGoalQueues.size() && !GetQueueGoals(n).empty() ? GetQueueGoals(n).front() : nullptr;
    }
    void ClearGoalQueue(int n) { GetQueueGoals(n).clear(); }
    void QueueGoal(EEUnitGoal* g, long n) {
        assert(g && n == 0);
        issued.emplace_back(g);
        GetQueueGoals(n).push_back(g);
    }
    bool freeTile = true;
    std::vector<GE2DPoint> checks;
};
int EEGetLandContinentOf(EEComplexUnit*) { return 1; }
bool EEIsTileFree(EEComplexUnit* u, unsigned long x, unsigned long y) {
    u->checks.emplace_back(x,y);
    return u->freeTile;
}

#include <ReleaseUnit.inc>

struct Airport {
    EEUCBuilding building;
    UnitClass aircraft;
    Player owner;
    EEComplexUnit airport, plane;
    EEUnitGoal target{21.75f, 42.25f}, first{2,3}, second{8,9,false};
    Airport() {
        building.mCategory = building.mUnitType = -1;
        airport.mUnitClass = &building;
        airport.passenger = &plane;
        plane.mUnitClass = &aircraft;
        plane.mPlayer = &owner;
        plane.current = &target;
    }
    void launch(size_t expected) {
        building.ReleaseUnit(&airport);
        assert(UIsNone32(airport.mExitingUnitID));
        assert(!airport.reloaded && plane.base == &airport && plane.launches == 1 && aircraft.changes == 1);
        assert(plane.GetQueueGoals(0).size() == expected);
        assert(plane.issued.size() == expected);
    }
    template<class T> void goal(size_t i, float x, float y) {
        auto* g = plane.GetQueueGoals(0).at(i);
        assert(typeid(*g) == typeid(T) && g->point.x == x && g->point.y == y);
    }
    void onlyCheck(float x, float y) {
        assert(plane.checks.size() == 1 && plane.checks[0].x == x && plane.checks[0].y == y);
    }
};

int main() {
    // The recorded failure had an AI paratrooper with its own goal and empty queue 4.
    for (int i = 0; i < 1024; i++) {
        Airport f;
        f.plane.freeTile = !(i & 1);
        if (i & 2) f.airport.GetQueueGoals(4) = {&f.first, &f.second};
        f.plane.mIsDetachedFromAI = i & 4;
        f.launch(1);
        f.onlyCheck(21,42);
        if (f.plane.freeTile) f.goal<EEUGUnloadTransport>(0,21,42);
        else f.goal<EEUGLocation>(0,21.75f,42.25f);
    }
    for (bool human : {true, false}) {
        for (bool free : {true,false}) {
            Airport f;
            f.owner.human = human;
            f.plane.current = nullptr;
            f.plane.freeTile = free;
            f.airport.GetQueueGoals(4) = {&f.first, &f.second};
            f.launch(2);
            f.onlyCheck(8,9);
            f.goal<EEUGLocation>(0,2,3);
            if (free) f.goal<EEUGUnloadTransport>(1,8,9);
            else f.goal<EEUGLocation>(1,8,9);
        }
    }
    {
        Airport f;
        f.aircraft.mUnitType = -1;
        f.aircraft.mIsParatrooperBomber = false;
        f.owner.human = true;
        f.airport.GetQueueGoals(2) = {&f.first, &f.second, &f.first};
        f.launch(3);
        f.goal<EEUnitGoal>(0,2,3);
        f.goal<EEUGLocation>(1,8,9);
        f.goal<EEUnitGoal>(2,2,3);
        assert(f.plane.checks.empty());
    }
    {
        Airport f;
        f.plane.current = nullptr;
        f.building.ReleaseUnit(&f.airport);
        assert(f.airport.reloaded && !f.plane.launches && UIsNone32(f.airport.mExitingUnitID));
        assert(f.owner.traffic.removed == 1 && f.plane.issued.empty());
    }
    {
        Airport f;
        f.plane.GetQueueGoals(1) = {&f.first, &f.second};
        f.launch(2);
        f.goal<EEUnitGoal>(0,2,3);
        f.goal<EEUGLocation>(1,8,9);
        assert(f.plane.checks.empty());
    }
    {
        Airport f;
        f.airport.passenger = nullptr;
        f.building.ReleaseUnit(&f.airport);
        assert(UIsNone32(f.airport.mExitingUnitID) && !f.plane.launches);
    }
    {
        Airport f;
        f.airport.mGoalQueues.resize(1);
        f.plane.mGoalQueues.resize(1);
        f.launch(1);
        f.goal<EEUGUnloadTransport>(0,21,42);
    }
    for (bool passenger : {false,true}) {
        Airport f;
        f.aircraft.mUnitType = -1;
        f.aircraft.mIsParatrooperBomber = false;
        f.owner.human = true;
        EEUGAttackUnit missing(19,23), dead(17,21), live(32,33);
        EEComplexUnit lost;
        lost.mHitPoints = 0;
        dead.mTarget = &lost;
        live.mTarget = &f.airport;
        auto& goals = passenger ? f.plane.GetQueueGoals(1) : f.airport.GetQueueGoals(2);
        goals = {&missing, nullptr, &dead, &live};
        f.launch(3);
        f.goal<EEUGLocation>(0,19,23);
        f.goal<EEUGLocation>(1,7,11);
        f.goal<EEUGAttackUnit>(2,32,33);
    }
    std::puts("PASS ReleaseUnit: 1024 AI paratrooper launches, rally sequences, no-goal reload, passenger orders");
}
