// Synthetic state only. The Python test supplies the actual test writer and shift handlers.
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "ee/EETestSync.h"
#include "lle/NEMessageID.h"
#include "ee/EEMessageID.h"

using U = unsigned long;
struct Options {
    bool mIsMultiplayer = false, mIsScenarioGame = false, mCheatCodes = false;
    U mLoadType = 0, mMapType = 7;
    struct { U mType = 3, mTeam = 0, mColor = 1; } mPlayers[16];
    long GetMapSize() const { return 1; }
    long GetEpochStart() const { return 2; }
    long GetEpochEnd() const { return 14; }
    long GetGameSpeed() const { return 3; }
    long GetVariant() const { return 0; }
    long GetResources() const { return 0; }
    long GetUnitLimit() const { return 50; }
    long GetDifficulty() const { return 0; }
    bool GetLockSpeed() const { return false; }
    bool GetRevealMap() const { return false; }
    bool GetRecordGames() const { return false; }
    bool GetAllowCustomCivs() const { return true; }
    bool GetB407() const { return true; }
};
struct EEPlayer {
    bool mObserverMode = false, mShiftMode = false, human = false;
    long mMaxStartingCitizens = 5;
    bool IsHuman() { return human; }
    U GetSlot() { return kSlotServer; }
} players[4];
struct RTSUnit;
struct Node { RTSUnit* mNext; };
struct RTSUnit { Node* mTileNode; };
struct Map {
    U mChecksumCursor = 0;
    U ComputeChecksum() { return 1; }
    long GetSize() { return 128; }
} terrain;
struct WorldStub {
    Options mGameOptions;
    Map* mMap = &terrain;
    struct { RTSUnit* mFirst; } mUnits;
    long mCurrentPlayer = 1, mNumberOfWondersToWin = 3;
    bool mVictoryEnabled = true, mTeamsLocked = false, mCheatsEnabled = false;
    bool mUsingCarbon = true, mUnitImprovementsAllowed = true;
    float speed = 1.0f;
    U GetNumPlayers() { return 4; }
    EEPlayer* GetPlayer(U i) { return &players[i]; }
    EEPlayer* GetCurrentPlayer() { return GetPlayer(1); }
    EEPlayer* GetPlayerBySlot(U) { return GetCurrentPlayer(); }
    float GetGameSpeed() { return speed; }
} gWorld;
struct NESynchronousServer {
    bool IsServer() { return true; }
    bool GetIsMultiplayerSession() { return false; }
    U GetCurrentPhysicsTick() { return 5; }
} server, *gCommunications = &server;
struct {
    std::string mID = "unearthed.aoc", mNative = "aoc";
    bool mIsSimulation = true;
    std::vector<int> mSync, mOptions, mLayers;
} mod;
struct {
    U GetActiveCount() { return 1; }
    const auto& GetActive(U) { return mod; }
} gModManager;
int base, layer;
void* active = &layer;
const U gEEModOverridableCount = 1;
struct { void** mSlot; void* mBase; const char* mName; long mKind; }
    gEEModOverridables[] = {{&active, &base, "_synthetic", 0}};
int EERMFindGenerator(U id, U& index) { index = id; return 0; }
const char* EERMGetGeneratorDisplayName(U) { return "Continental"; }
struct EEPhysics {
    U mNumTicksDone = 0, mCurrentTick = 1, mTicksToProcess = 1;
    struct { U GetSeed() { return 106; } } mRandom;
    U GetOutOfSynchChecksum(bool, U) { return 3; }
} physics, *gPhysics = &physics;
long gU531CF0 = 0;
U gContinentManagerChecksum = 4;
void EETestFixturePinnedSave() {}
struct { bool mShiftMode; } mouse, *gMouse = &mouse;
struct EEMEnterShiftMode {
    U GetType() { return kMessageEnterShiftMode; }
    U GetOriginatingSlot() { return kSlotServer; }
    void Execute();
};
struct EEMExitShiftMode {
    U GetType() { return kMessageExitShiftMode; }
    U GetOriginatingSlot() { return kSlotServer; }
    void Execute();
};
#include "EETestSync.inl"
#include "handlers.inc"

template <typename Message>
void Deliver(Message& message, const std::string& mode)
{
    EE_SYNC_TEST(EETestSync::Dispatch, message.GetType(), kSlotServer, 0, &message);
    if (mode != "skipped")
        message.Execute();
    if (mode == "twice")
        message.Execute();
    EE_SYNC_TEST(EETestSync::Returned, 0, 0, 0, &message);
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 1;
    std::string mode = argv[1];
    players[1].human = true;
    auto& o = gWorld.mGameOptions;
    o.mPlayers[0].mType = 1;
    o.mPlayers[1].mType = o.mPlayers[2].mType = 0;
    if (mode == "mod") mod.mID = "other";
    if (mode == "slot") players[2].human = true;
    if (mode == "rules") gWorld.mTeamsLocked = true;
    if (mode == "override") active = &base;
    EE_SYNC_TEST(EETestSync::Seed, 106, mode == "seed" ? 105 : 106, 1);
    EE_SYNC_TEST(EETestSync::Generated, 7, 106, mode != "disconnected");
    EE_SYNC_TEST(EETestSync::World, 106, mode == "load", 0);
    if (mode == "immediate")
        EE_SYNC_TEST(EETestSync::Unsupported, kMessageUnselectAllUnits);
    bool shift = mode == "shift" || mode == "skipped" || mode == "twice";
    EE_SYNC_TEST(EETestSync::Turn, 20, 2, shift ? 2 : mode == "missing" ? 1 : 0);
    if (shift) {
        EEMEnterShiftMode enter;
        EEMExitShiftMode exitShift;
        Deliver(enter, mode);
        Deliver(exitShift, mode);
    }
    const U end = mode == "opening" ? 18 : 5;
    for (U pt = 0; pt < end; ++pt) {
        if (pt == 2)
            EE_SYNC_TEST(EETestSync::Turn, mode == "rate" ? 21 : 20, end - 2, 0);
        if (pt == 1 && mode == "speed") gWorld.speed = 2;
        physics.mNumTicksDone = pt;
        physics.mCurrentTick = pt < 2 ? 2 : end;
        physics.mTicksToProcess = physics.mCurrentTick - pt;
        EETestFixtureTick();
    }
}
