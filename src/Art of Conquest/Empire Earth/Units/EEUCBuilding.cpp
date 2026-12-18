// Art of Conquest's functions of Empire Earth/Units/EEUCBuilding.cpp (tools/game_switch.py): the dock and navy yard
// facings, the facing quarter as a free function, space buildings, disabled and camouflaged buildings, the robotic
// farm
#include <windows.h>
#include <stdio.h>
#include <typeinfo>
#include <algorithm>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/USingleton.h"
#include "lle/U2DPoint.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPhysics.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEAIContinentManager.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EELocationCalamityClass.h"
#include "ee/EECCVolcano.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGExplore.h"
#include "ee/EEGhostUnit.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEGameVariant.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUCFortress.h"

static const float kBuildingSunk = -2.0f;       // 0x446ff4 (VirtualA0 6000: below it the building is gone)
// 0x446dc0: the yaw of each map quarter (Fn20EBDA's 0..3) (provisional name)
static const float kQuarterYaws[4] = { 0.0f, 3.1415927f, -1.5707964f, 1.5707964f };
// 0x4c8ef8/0x4c8f08: the quarter for each side, and the steps along the four sides (Fn20EA89) (provisional names)
static long sSideQuarters[4] = { 0, 2, 1, 3 };
static long sSideSteps[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };

// FUNCTION: EXE 0x60ea01
// Counts the tiles of a terrain that follow a tile in steps of (inDX, inDY), up to inLength; returns whether all did
static bool CountTerrainRun(unsigned long inX, unsigned long inY, long inDX, long inDY, long inLength, long inTerrain,
                     long* outCount)
{
    EEMap* theMap = ::gWorld.mMap;
    long i;
    unsigned long theX = inX;
    for (i = 0; i < inLength; i++) {
        theX += inDX;
        inY += inDY;
        EEMapTile* theTile = theMap->GetTile(theX, inY);
        if (theTile == NULL || theTile->mTerrainType != inTerrain)
            break;
    }
    *outCount = i;
    return i >= inLength;
}

// FUNCTION: EXE 0x60ea89
// Returns the map quarter facing the most space terrain within 6 tiles of a tile (half weight to the neighbouring
// sides)
long EEGetDockFacing(unsigned long inX, unsigned long inY)
{
    long theResult = 0;
    long theCounts[4];
    long theScores[4];
    long i;
    for (i = 0; i < 4; i++)
        CountTerrainRun(inX, inY, sSideSteps[i][0], sSideSteps[i][1], 6, 0xc, &theCounts[i]);
    for (i = 0; i < 4; i++)
        theScores[i] = (theCounts[(i + 3) & 3] >> 1) + (theCounts[(i + 1) & 3] >> 1) + theCounts[i];
    long theBest = -1;
    for (i = 0; i < 4; i++) {
        if (theScores[i] > theBest) {
            theBest = theScores[i];
            theResult = sSideQuarters[i];
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x60eb1c
// Returns a navy yard's facing at a tile: its map quarter if 5 deep-water tiles follow that way, else the next side
// that has them, else the side with the longest run
static long GetNavyYardFacing(unsigned long inX, unsigned long inY)
{
    long theResult = EEGetFacingQuarter(inX, inY);
    long theBest = 0;
    long theQuarters[4] = { 0, 2, 1, 3 };
    long theSteps[8] = { 0, 1, 1, 0, 0, -1, -1, 0 };
    long theCount;
    long theSide;
    for (theSide = 0; theSide < 4; theSide++) {
        if (theQuarters[theSide] == theResult)
            break;
    }
    long theTries;
    for (theTries = 0; theTries < 4; theTries++) {
        if (CountTerrainRun(inX, inY, theSteps[theSide * 2], theSteps[theSide * 2 + 1], 5, 1, &theCount))
            break;
        if (theCount > theBest) {
            theBest = theCount;
            theResult = theQuarters[theSide];
        }
        theSide++;
        if (theSide >= 4)
            theSide = 0;
    }
    if (theTries < 4)
        theResult = theQuarters[theSide];
    return theResult;
}

// FUNCTION: EXE 0x60ed25
// Returns the model part for a wall piece kind (0..8); outFlag is set for the corner kinds 0, 2, 6 and 8
// (inferred meaning)
long EEGetWallPiecePart(long inIndex, bool* outFlag)
{
    long theResult;
    *outFlag = inIndex == 0 || inIndex == 2 || inIndex == 6 || inIndex == 8;
    switch (inIndex) {
    case 0:
    case 3:
        theResult = 3;
        break;
    case 1:
    case 2:
        theResult = 0;
        break;
    case 5:
    case 8:
        theResult = 2;
        break;
    default:
        theResult = 1;
        break;
    }
    return theResult;
}

// FUNCTION: EXE 0x60f17f
// Sets up a new building (built, its resource stock, regeneration); an airport turns to its map quarter, a navy yard
// picks its facing and a space dock its yaw
void EEUCBuilding::UnitCreated(EEComplexUnit* inUnit)
{
    inUnit->SetBuilt(0, 1, 1);
    EEUnitClass::UnitCreated(inUnit);
    inUnit->SetResourceType(this->mResourceType);
    if (inUnit->mResourceType != kResourceNone)
        inUnit->SetResourceAmount(this->mResourceAmount);
    inUnit->SetRegenerationTimer(1000);
    if (this->mUnitType == kUnitTypeAirport) {
        GETransformation theTransformation(inUnit->mPhysicalModel.GetLocation());
        long theQuarter = EEGetUnitFacingQuarter(inUnit);
        inUnit->SetFacing(theQuarter);
        float theYaw = kQuarterYaws[theQuarter];
        theTransformation.SetOrientationYPR(theYaw, 0.0f, 0.0f);
        inUnit->mPhysicalModel.SetLocation(theTransformation);
    } else if (this->mUnitType == kUnitTypeNavyYard)
        inUnit->SetFacing(GetNavyYardFacing(inUnit->GetTileX(), inUnit->GetTileY()));
    else if (this->mUnitType == kUnitTypeSpaceDock) {
        GETransformation theTransformation(inUnit->mPhysicalModel.GetLocation());
        theTransformation.SetOrientationYPR(
            EEGetSpaceDockYaw(inUnit->GetTileX() + 1, inUnit->GetTileY() + 1, inUnit->mUnitClass->GetTileSize()), 0.0f, 0.0f);
        inUnit->mPhysicalModel.SetLocation(theTransformation);
    }
}

// FUNCTION: EXE 0x60f2bb
// Launches the exiting unit: places it at the exit (runway, water or tag point), gives it the building's rally
// goals or its own (else loads it back) and starts its takeoff from this home base
void EEUCBuilding::ReleaseUnit(EEComplexUnit* inUnit)
{
    GEOrientation theOrientation;
    GE3DPoint thePosition(0.0f, 0.0f, 0.0f);
    GETransformation theTransformation(inUnit->mPhysicalModel.GetLocation());
    long theQueue = 0;
    unsigned long theCargoID = inUnit->mExitingUnitID;
    if (UIsNone32(theCargoID))
        return;
    bool theWaterExit = inUnit->mUnitClass->mAirTrafficType == 3;
    thePosition.SetX((float)inUnit->GetTileX() + (float)this->mTileSize * 0.5f);
    thePosition.SetY((float)inUnit->GetTileY() + (float)this->mTileSize * 0.5f);
    thePosition.SetZ(theWaterExit ? 0.0f : inUnit->mTile->mHeight);
    float theYaw;
    if (inUnit->mUnitClass->mAirTrafficType == 1 || theWaterExit) {
        switch (inUnit->mFacing) {
        case 0: theYaw = 0.0f; break;
        case 1: theYaw = 3.1415927f; break;
        case 2: theYaw = -1.5707964f; break;
        default: theYaw = 1.5707964f; break;
        }
        if (theWaterExit) {
            thePosition.SetX(thePosition.GetX() - 2.0f * UMCos(1.5707964f - theYaw));
            thePosition.SetY(thePosition.GetY() + 2.0f * UMCos(theYaw));
        }
    } else {
        inUnit->mPhysicalModel.GetLocation().ConvertToOrientation(theOrientation);
        theYaw = theOrientation.GetYaw();
        EETagPointList* thePoints = inUnit->GetModel()->mTagPoints[inUnit->GetAnimation()];
        EEComplexUnit* theCargo = inUnit->FindPassenger(theCargoID);
        if (theCargo != NULL) {
            if (thePoints != NULL && !thePoints->mPoints.empty()) {
                thePoints->Scale(theTransformation, inUnit->mStats->GetScale());
                thePoints->mPoints[0]->GetPoint(theCargo->mPhysicalModel.GetFrame(), theTransformation, thePosition);
            }
            theCargo->mPhysicalModel.SetScale(theCargo->mStats->GetScale()
                * ((thePosition.GetZ() * 0.5f) / theCargo->mUnitClass->GetCruiseAltitude() + 0.5f));
        }
    }
    theTransformation.SetPosition(thePosition.GetX(), thePosition.GetY(), thePosition.GetZ());
    theTransformation.SetOrientationYPR(theYaw, 0.0f, 0.0f);
    EEComplexUnit* theCargo = inUnit->UnloadCargoByID(theCargoID, theTransformation);
    if (theCargo == NULL) {
        inUnit->SetExitingUnitID(-1);
        return;
    }
    theCargo->mOrientation = GEOrientation(theYaw, 0.0f, 0.0f);
    theCargo->mPlanetID = EEGetLandContinentOf(theCargo);
    bool theCarrier = (inUnit->mUnitClass->mCategory == kUnitCategoryNavalBuilding || inUnit->mUnitClass->mCategory == kUnitCategorySpaceBuilding)
        && inUnit->mUnitClass->mAirTrafficType != 0;
    EEUnitGoal* theGoal = NULL;
    if (theCargo->mGoalQueues.size() > 1 && !theCargo->mGoalQueues[1].mGoals.empty()) {
        for (auto theIterator = theCargo->GetQueueGoals(1).begin(); theIterator != theCargo->GetQueueGoals(1).end(); ++theIterator) {
            if (*theIterator == NULL)
                continue;
            EEUGAttackUnit* theAttack = dynamic_cast<EEUGAttackUnit*>(*theIterator);
            EEUnitGoal* theCopy;
            if (theAttack != NULL && theAttack->mTarget != NULL) {
                if (theAttack->Suits(theCargo) && theAttack->mTarget->mHitPoints > 0)
                    theCopy = theAttack->Clone();
                else {
                    GE2DPoint theTarget((float)theAttack->mTarget->GetTileX(), (float)theAttack->mTarget->GetTileY());
                    theCopy = new EEUGLocation(theTarget, false, true, false, 0.0f, false, false);
                }
            } else if (theAttack == NULL && (*theIterator)->Suits(theCargo))
                theCopy = (*theIterator)->Clone();
            else {
                (*theIterator)->GetGoalLocation(thePosition);
                theCopy = new EEUGLocation(&thePosition, false, true, false, 0.0f, false, false);
            }
            theCargo->QueueGoal(theCopy, 0);
        }
    } else {
        if (theCarrier)
            theQueue = 1;
        else if (inUnit->mUnitClass->mUnitType == kUnitTypeNavyYard)
            theQueue = 2;
        else if (theCargo->mUnitClass->mCategory == kUnitCategoryAirplane || theCargo->mUnitClass->mCategory == kUnitCategoryPlanetSpaceship) {
            unsigned long theKind = theCargo->mUnitClass->mFamily;
            if (theKind == kUnitFamilyAircraft || theKind == kUnitFamilySpaceFighter)
                theQueue = 1;
            else if (theKind == kUnitFamilyBomber)
                theQueue = theCargo->mUnitClass->mIsParatrooperBomber ? 4 : 2;
            else
                theQueue = 3;
        }
        if (theQueue != 0)
            theGoal = inUnit->GetQueuedGoal(theQueue);
        if (!theCargo->mPlayer->IsHuman() || theGoal == NULL) {
            if (theCargo->GetGoal() != NULL)
                theGoal = theCargo->GetGoal();
            if (theGoal == NULL) {
                inUnit->LoadCargo(theCargo, false, 0);
                if (theCargo == NULL)
                    return;
                theCargo->mPlayer->mAirTraffic[theCargo->mUnitClass->mAirTrafficType - 1]->RemoveFromTakeoffQueues(theCargo);
                inUnit->SetExitingUnitID(-1);
                return;
            }
        }
        if (!theCargo->mIsDetachedFromAI && (theCargo->mPlayer->IsHuman() || theCargo->GetGoal() == NULL)) {
            theCargo->ClearGoalQueue(0);
            if ((unsigned long)theQueue < inUnit->mGoalQueues.size()) {
                const auto& theGoals = inUnit->mGoalQueues[theQueue].mGoals;
                for (auto theIterator = theGoals.begin(); theIterator != theGoals.end(); ++theIterator) {
                    EEUnitGoal* theRally = *theIterator;
                    if (theRally == NULL)
                        continue;
                    if (theQueue == 4) {
                        GE3DPoint theTarget(0.0f, 0.0f, 0.0f);
                        bool theLast = theIterator + 1 == theGoals.end();
                        theRally->GetGoalLocation(theTarget);
                        if (theLast && EEIsTileFree(theCargo, UMFloorUnsigned(theTarget.GetX()),
                                                  UMFloorUnsigned(theTarget.GetY())))
                            theGoal = new EEUGUnloadTransport(theCargo, (long)theTarget.GetX(), (long)theTarget.GetY(), false);
                        else
                            theGoal = new EEUGLocation(&theTarget, false, true, false, 0.0f, false, false);
                    } else {
                        // Each rally point supplies its own orders, independent of the previous copy.
                        EEUGAttackUnit* theAttack = dynamic_cast<EEUGAttackUnit*>(theRally);
                        if (theAttack != NULL && theAttack->mTarget != NULL) {
                            if (theAttack->Suits(theCargo) && theAttack->mTarget->mHitPoints > 0)
                                theGoal = theAttack->Clone();
                            else {
                                GE2DPoint theTarget((float)theAttack->mTarget->GetTileX(), (float)theAttack->mTarget->GetTileY());
                                theGoal = new EEUGLocation(theTarget, false, true, false, 0.0f, false, false);
                            }
                        } else if (theAttack == NULL && theRally->Suits(theCargo))
                            theGoal = theRally->Clone();
                        else {
                            theRally->GetGoalLocation(thePosition);
                            theGoal = new EEUGLocation(&thePosition, false, true, false, 0.0f, false, false);
                        }
                    }
                    theCargo->QueueGoal(theGoal, 0);
                }
            }
        } else if (!theCargo->mPlayer->IsHuman() && theCargo->mUnitClass->mUnitType == kUnitTypeParatrooperPlane
                   && theCargo->GetGoal() != NULL) {
            // The AI plane has its own destination. The airport need not have any rally points.
            GE3DPoint theTarget(0.0f, 0.0f, 0.0f);
            theCargo->GetGoal()->GetGoalLocation(theTarget);
            EEUnitGoal* theCopy;
            if (EEIsTileFree(theCargo, UMFloorUnsigned(theTarget.GetX()), UMFloorUnsigned(theTarget.GetY())))
                theCopy = new EEUGUnloadTransport(theCargo, (long)theTarget.GetX(), (long)theTarget.GetY(), false);
            else
                theCopy = new EEUGLocation(&theTarget, false, true, false, 0.0f, false, false);
            theCargo->QueueGoal(theCopy, 0);
        }
    }
    theCargo->SetHomeBase(inUnit);
    theCargo->StartAction(kActionTakeoff);
    theCargo->mUnitClass->ActionChanged(theCargo);
    inUnit->SetExitingUnitID(-1);
}

// FUNCTION: EXE 0x60fb85
// Answers the building triggers (fall finished, enemy spotted when built, plane to launch, volcano target, secondary
// target, capitol, launch requests, takeoff clearance); others go to the common unit class
long EEUCBuilding::EvaluateCondition(EEComplexUnit* inUnit, unsigned long inEvent)
{
    long theResult = 0;
    bool theFlag = false;
    switch (inEvent) {
    case kTriggerDyingAnimationFinished:
        // DEVIATION (AoC as a mod): the role sinks_on_death (the original named the unit types without it)
        if (!inUnit->mUnitClass->HasRole(kUnitRoleSinksOnDeath) || inUnit->mPhysicalModel.GetLocation().GetZ() < kBuildingSunk)
            theResult = 1;
        break;
    case kTriggerEnemyUnitSpotted:
        if (inUnit->mIsBuilt)
            theResult = EEUnitClass::EvaluateCondition(inUnit, inEvent);
        break;
    case kTriggerAirplaneAvailableToLaunch:
        theFlag = this->SelectUnitToRelease(inUnit);
        break;
    case kTriggerChooseRandomVolcanoTarget:
        theFlag = this->EruptVolcano(inUnit);
        break;
    case kTriggerSecondaryTargetFound: {
        EEUGAttackUnit* theGoal = dynamic_cast<EEUGAttackUnit*>(inUnit->GetGoal());
        theFlag = theGoal != NULL && theGoal->mTarget->mHitPoints > 0;
        break;
    }
    default:
        theResult = EEUnitClass::EvaluateCondition(inUnit, inEvent);
        break;
    case kTriggerCalamityTargetStillValid:
        theFlag = this->mUnitType == kUnitTypeCapitol;
        break;
    case kTriggerNoLaunchRequests:
        if (inUnit->mPlayer->mAirTraffic[inUnit->mUnitClass->mAirTrafficType - 1]->GetQueueLength(inUnit) == 0 ||
            inUnit->mExitingUnitID == -1)
            theResult = 1;
        break;
    case kTriggerTakeoffClearanceGranted: {
        long theID = inUnit->mExitingUnitID;
        if (theID != -1) {
            EEComplexUnit* theCargo = inUnit->FindPassenger(theID);
            if (theCargo != NULL)
                theFlag = theCargo->mIsClearanceGranted;
            else {
                inUnit->SetExitingUnitID(-1);
                EEUnit* theUnit = ::gWorld.GetUnit(theID);
                if (theUnit != NULL && theUnit->mComplexUnit != NULL)
                    inUnit->mPlayer->mAirTraffic[inUnit->mUnitClass->mAirTrafficType - 1]->RemovePlane(inUnit,
                                                                                         theUnit->mComplexUnit);
            }
        }
        break;
    }
    case kTriggerLaunchedAirplane:
        theResult = 1;
        break;
    }
    if (theFlag)
        theResult = 1;
    return theResult;
}

// FUNCTION: EXE 0x60fd9d
// Runs a building's tick: walls and houses only camouflage (calamity 0x17); unarmed ones update as buildings, armed
// ones fight; a built robotic farm adds 1 food each gather interval
// port: theScale is a double: the original keeps it on the x87 stack, unrounded
void EEUCBuilding::Update(EEComplexUnit* inUnit)
{
    if ((inUnit->mUnitClass->mFamily == kUnitFamilyWalls || inUnit->mUnitClass->mUnitType == kUnitTypeHouse) && inUnit->mHitPoints > 0) {
        if (USingleton<EECalamityManager>::GetInstance()->IsCalamityActive(0x17))
            this->UpdateCamouflageTimer(inUnit);
        return;
    }
    if ((this->mAttack == 0.0f && !this->IsPriest()) || this->mUnitType == kUnitTypeCpMissileBase) {
        if (inUnit->mCurrentPhysicsAction == 2 && this->mPhysicsModel != NULL && inUnit->GetTileX() != -10000)
            this->mPhysicsModel->Step(inUnit);
        if (this->mUnitType == kUnitTypeCapitol && inUnit->mStats->mPower > 0) {
            this->Fn157269(inUnit);
            this->RegeneratePower(inUnit);
        }
        this->UpdateBuilding(inUnit);
    } else
        this->UpdateArmed(inUnit);
    if (inUnit->mUnitClass->mUnitType != kUnitTypeRoboticFarm || !((unsigned long)gPhysics->mGameTime >= inUnit->mGrazeTime) || !inUnit->mIsBuilt)
        return;
    inUnit->mPlayer->AddResource(kResourceFood, 1);
    inUnit->mPlayer->mSavedGroups.Reset(7, 1);
    long theTime = gPhysics->mGameTime;
    long theDelay = inUnit->mStats->mGatherTimes[6];
    double theScale = ::gWorld.GetGameVariant()->mWorkTimeFactor;
    inUnit->SetGrazeTime(theTime + UMFloatToLong(theScale * theDelay));
}

// FUNCTION: EXE 0x60fef9
// Runs an armed building's tick (physics, turrets, timers, animation, sound) and fires on its attack frame; skips
// disabled ones and standing foundations
void EEUCBuilding::UpdateArmed(EEComplexUnit* inUnit)
{
    long theFrame = inUnit->mPhysicalModel.GetFrame();
    if (inUnit->mIsDisabled && inUnit->mHitPoints > 0)
        return;
    if (inUnit->IsFoundation() && inUnit->mHitPoints > 0 && inUnit->mCurrentPhysicsAction != 2)
        return;
    if (this->mPhysicsModel != NULL && inUnit->GetTileX() != -10000) {
        this->mPhysicsModel->Step(inUnit);
        inUnit->UpdateTurrets();
    }
    inUnit->UpdateOrbitals();
    this->UpdateCamouflageTimer(inUnit);
    inUnit->UpdateReloadTimer();
    inUnit->UpdateTargetSearchTimer();
    long theAttack = this->Animate(inUnit);
    this->RefreshSound(inUnit);
    switch (inUnit->mCommand ? inUnit->mCommand->mType : 0) {
    case kActionAttackEnemyUnit:
    case kActionAttackLocation:
    case kActionTrackEnemyUnit:
    case kActionWaitForReload:
        this->FireOnAttackFrame(inUnit, theAttack, theFrame);
        break;
    case kActionUnitRotting: {
        long theTime = inUnit->mRottingAwayTime - gPhysics->mTickTimeMs;
        if (theTime < 0)
            theTime = 0;
        inUnit->SetRottingAwayTime(theTime);
        break;
    }
    }
}
