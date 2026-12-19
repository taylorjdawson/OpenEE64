// C:\EEX\Empire Earth\Physics Thread\EEPMAirplane.cpp (file name inferred: no __FILE__; RTTI EEPMAirplane; one unit per
// physics-model class, alphabetical link order). Range 0x15726c..0x1587c7; split out of a single EEPMLand.cpp
// (each unit ends with its own inline-COMDAT cluster).
#include <windows.h>
#include <vector>
#include <math.h>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/U2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSFileSpec.h"

#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEPhysics.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEEffectManager.h"
#include "ee/EEAircraftEffects.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE

// NEAR: scale-by-height factored by VC6 to (a+1)*0.5 (original keeps a*0.5+0.5), frame slots
// FUNCTION: EXE 0x55726c
// Flies the airplane toward its next waypoint at its height (straight on without one), following its
// carrier while docked; a descending plane stays above the ground; shrinks carrier aircraft below cruise altitude
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x54aa2b)
// port: theScale, theGround, theRollOffset are doubles: the original keeps them on the x87 stack, unrounded
void EEPMAirplane::Step0(EEComplexUnit* inUnit)
{
    GEPhysicalModel& theModel = inUnit->mPhysicalModel;
    GETransformation theTransformation(theModel.GetLocation());
    GE3DPoint theLocation;
    EEUnitClass* theClass = inUnit->mUnitClass;
    GE3DPoint theTarget;
    GEVector theForward;
    GEVector theMove;
    long theCommand = inUnit->mCommand ? inUnit->mCommand->mType : 0;
    float theStep = gPhysics->mTickSeconds;
    if (this->IsDocked(inUnit) == true) {
        this->FollowCarrier(inUnit);
        theTransformation = theModel.GetLocation();
    }
    theLocation.SetX(theTransformation.GetX());
    theLocation.SetY(theTransformation.GetY());
    theLocation.SetZ(theTransformation.GetZ());
    // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
    if (theClass->mAirTrafficType == 2 || theClass->mAirTrafficType == 4) {
        if (theLocation.GetZ() >= theClass->GetCruiseAltitude())
            theModel.SetScale(inUnit->mStats->GetScale());
        else if (theLocation.GetZ() >= 0.0f) {
            double theScale = theLocation.GetZ() / theClass->GetCruiseAltitude() * 0.5f;
            theScale += 0.5f;
            theScale *= inUnit->mStats->GetScale();
            theModel.SetScale(theScale);
        } else
            theModel.SetScale(inUnit->mStats->GetScale() * 0.5f);
    }
    theTransformation.SetOrientationYPR(inUnit->mOrientation.GetYaw(), inUnit->mOrientation.GetPitch(), inUnit->mOrientation.GetRoll());
    inUnit->mPhysicalModel.SetLocation(theTransformation);
    float theDistance;
    if ((long) inUnit->mWaypoints.size() > 0) {
        inUnit->GetNextWaypointPoint(theTarget);
        theTarget.SetZ(inUnit->mHeight);
        // port: the distance is compared on the x87 stack, unrounded, and used from its float afterwards
        double theLength = theLocation.DistanceTo(theTarget);
        theDistance = theLength;
        if (theLength < 0.05f) {
            theDistance = 0.0f;
            theLocation = theTarget;
        }
    } else {
        theForward.mY = 1.0f;
        theTransformation.Apply(theForward, theMove);
        theTarget = theLocation;
        theTarget += theMove;
        theTarget.SetZ(inUnit->mHeight);
        theDistance = theLocation.DistanceTo(theTarget);
    }
    float thePitch;
    float theTurn;
    float theYawRate;
    float theYaw;
    float thePitchRate;
    this->TurnToward(inUnit, theLocation, theTarget, &theTurn, &theYawRate, &theYaw, false);
    this->PitchTowardSlope(inUnit, theLocation, theTarget, theDistance, &thePitchRate, &thePitch);
    GEOrientation& theAngularVelocity = inUnit->mAngularVelocity;
    inUnit->mAngularVelocity.SetPitch(thePitchRate);
    theAngularVelocity.mRoll = 0.0f;
    theAngularVelocity.mYaw = theYawRate;
    // DEVIATION (AoC as a mod): the unit's roll (Art of Conquest's member, 0 in the base game); the original's 0
    inUnit->mOrientation = GEOrientation(theYaw, thePitch, inUnit->mRoll);
    theTransformation.SetOrientationYPR(theYaw, thePitch, 0.0f);
    float theSpeed = this->Accelerate(inUnit, theDistance, theTurn);
    inUnit->SetVelocity(theSpeed);
    theForward.mY = theSpeed * theStep;
    theTransformation.Apply(theForward, theMove);
    theLocation += theMove;
    if (theCommand == kActionDescend || theCommand == kActionContinueToDescend) {
        unsigned long theY = UMFloorUnsigned(theLocation.GetY());
        unsigned long theX = UMFloorUnsigned(theLocation.GetX());
        double theGround;
        if (::gWorld.GetMap()->mTerrainMesh.GetIsValidTile(theX, theY))
            theGround = ::gWorld.GetMap()->mTerrainMesh.GetMeshZ(theLocation.GetX(), theLocation.GetY());
        else
            theGround = 0.0f;
        if (theLocation.GetZ() < theGround)
            theLocation.SetZ(theGround);
    }
    theTransformation.SetPosition(theLocation.GetX(), theLocation.GetY(), theLocation.GetZ());
    float theBank = this->ComputePitch(inUnit, thePitch);
    double theRollOffset = this->ComputeRoll(inUnit, theYawRate);
    // DEVIATION (AoC as a mod): the unit's roll (Art of Conquest's member, 0 in the base game) under the bank's; the
    // original rolled by the bank alone
    theTransformation.SetOrientationYPR(theYaw, theBank, inUnit->GetRoll() + theRollOffset);
    long theTileX;
    long theTileY;
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
    bool theFlag = theClass->HasArrived(inUnit, theDistance);
    if (inUnit->mHasArrived != theFlag)
        inUnit->mHasArrived = theFlag;
}

// NEAR: 0.5 CSE/scale, frame slots
// FUNCTION: EXE 0x5576a9
// Flies the airplane toward the unit it attacks (or 5 tiles straight on without a target), turning
// with its facing offset; shrinks carrier aircraft below cruise altitude
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x54ae53)
// port: theScale is a double: the original keeps it on the x87 stack, unrounded
void EEPMAirplane::Step1(EEComplexUnit* inUnit)
{
    GETransformation theTransformation(inUnit->mPhysicalModel.GetLocation());
    GE3DPoint theLocation(theTransformation.GetX(), theTransformation.GetY(), theTransformation.GetZ());
    EEUnitClass* theClass = inUnit->mUnitClass;
    GE3DPoint theTarget;
    GEVector theForward;
    GEVector theMove;
    EEUGAttackUnit* theGoal = dynamic_cast<EEUGAttackUnit*>(inUnit->GetGoal());
    float theStep = gPhysics->mTickSeconds;
    // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
    if (theClass->mAirTrafficType == 2 || theClass->mAirTrafficType == 4) {
        if (theLocation.GetZ() >= theClass->GetCruiseAltitude())
            inUnit->mPhysicalModel.SetScale(inUnit->mStats->GetScale());
        else if (theLocation.GetZ() >= 0.0f) {
            double theScale = theLocation.GetZ() / theClass->GetCruiseAltitude() * 0.5f;
            theScale += 0.5f;
            inUnit->mPhysicalModel.SetScale(theScale * inUnit->mStats->GetScale());
        } else
            inUnit->mPhysicalModel.SetScale(inUnit->mStats->GetScale() * 0.5f);
    }
    if (theGoal) {
        EEUnit* theTargetUnit = theGoal->mTarget;
        if (theTargetUnit->mComplexUnit) {
            theTarget.SetX(theTargetUnit->mComplexUnit->mPhysicalModel.GetLocation().GetX());
            theTarget.SetY(theTargetUnit->mComplexUnit->mPhysicalModel.GetLocation().GetY());
        } else {
            theTarget.SetX((float) theTargetUnit->GetTileX() + 0.5f);
            theTarget.SetY((float) theTargetUnit->GetTileY() + 0.5f);
        }
        theTarget.SetZ(inUnit->mHeight);
    } else {
        theForward.mY = 5.0f;
        theTransformation.Apply(theForward, theMove);
        theMove.mZ = 0.0f;
        theTarget.SetZ(theLocation.GetZ());
        theTarget.SetX(theMove.mX + theLocation.GetX());
        theTarget.SetY(theMove.mY + theLocation.GetY());
    }
    float theDistance = theLocation.DistanceTo(theTarget);
    float thePitch;
    float theTurn;
    float theYawRate;
    float theYaw;
    float thePitchRate;
    this->TurnToward(inUnit, theLocation, theTarget, &theTurn, &theYawRate, &theYaw, true);
    this->PitchTowardSlope(inUnit, theLocation, theTarget, theDistance, &thePitchRate, &thePitch);
    GEOrientation& theAngularVelocity = inUnit->mAngularVelocity;
    inUnit->mAngularVelocity.SetPitch(thePitchRate);
    theAngularVelocity.mRoll = 0.0f;
    theAngularVelocity.mYaw = theYawRate;
    inUnit->mOrientation = GEOrientation(theYaw, thePitch, 0.0f);
    theTransformation.SetOrientationYPR(theYaw, thePitch, 0.0f);
    theDistance = this->Accelerate(inUnit, theDistance, theTurn);
    inUnit->SetVelocity(theDistance);
    theForward.mY = theDistance * theStep;
    theTransformation.Apply(theForward, theMove);
    theLocation += theMove;
    theTransformation.SetPosition(theLocation.GetX(), theLocation.GetY(), theLocation.GetZ());
    float theBank = this->ComputePitch(inUnit, thePitch);
    // DEVIATION (AoC as a mod): the unit's roll (Art of Conquest's member, 0 in the base game) under the bank's; the
    // original rolled by the bank alone
    theTransformation.SetOrientationYPR(theYaw, theBank, inUnit->GetRoll() + this->ComputeRoll(inUnit, theYawRate));
    long theTileX;
    long theTileY;
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
}

// NEAR: frame slot assignment (the original keeps theIndex in the dead inUnit slot); vector<EETagPoint*>::begin binds to 0x22eb7, the original calls the ICF copy 0x17a952
// FUNCTION: EXE 0x557999
// Keeps a docked plane on its carrier's deck between the deck tag points, at its path distance
// port: theScale is a double: the original keeps it on the x87 stack, unrounded
void EEPMAirplane::FollowCarrier(EEComplexUnit* inUnit)
{
    GE3DPoint thePosition;
    GE3DPoint theNext;
    GE3DPoint theStart;
    EEComplexUnit* theCarrier = inUnit->mHomeBase;
    GETransformation theTransformation(inUnit->mHomeBase->mPhysicalModel.GetLocation());
    EEUnitClassUpgrade* theStats = theCarrier->mStats;
    EETagPointList* theTags = theCarrier->GetModel()->mTagPoints[theCarrier->mAnimation];
    double theScale = theStats->GetScale();
    if (!theTags || theTags->mPoints.size() == 0)
        return;
    float theIndex;
    inUnit->GetPathStart(theNext, theIndex);
    inUnit->mPhysicalModel.GetLocation().GetPosition(thePosition);
    float theDistance = thePosition.DistanceTo(theNext);
    EETagPointList::Scale(theTransformation, theScale);
    theTags->mPoints[2]->GetPoint(theCarrier->mPhysicalModel.GetFrame(), theTransformation, theNext);
    theTags->mPoints[0]->GetPoint(theCarrier->mPhysicalModel.GetFrame(), theTransformation, theStart);
    theDistance = theStart.DistanceTo(theNext) - theDistance;
    this->OrientOnCarrier(theCarrier->mPhysicalModel.GetLocation(), theStart, inUnit, theDistance);
}

// FUNCTION: EXE 0x557b1e
// Returns the speed mode: on the last waypoints of a descent or brake, slowing (4) above 3/4 of top
// speed plus the carrier's; the base mode when taxiing (land planes); else cruising (3)
long EEPMAirplane::SpeedMode(EEComplexUnit* inUnit, float inDistance, float inTurn)
{
    float theLimit = inUnit->mStats->GetMaxVelocity() * 0.75f + (inUnit->mHomeBase ? inUnit->mHomeBase->GetVelocity() : 0.0f);
    bool theCarried = inUnit->mUnitClass->mAirTrafficType == 2 || inUnit->mUnitClass->mAirTrafficType == 4;   // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
    if (((!theCarried && (long) inUnit->mWaypoints.size() <= 6) || (theCarried && (long) inUnit->mWaypoints.size() <= 3))
        && ((inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionDescend
            || (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionContinueToDescend
            || (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionBrake
            || (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionContinueToBrake)) {
        EEPhysicsModel::SpeedMode(inUnit, inDistance, inTurn);
        if (inUnit->GetVelocity() > theLimit)
            return 4;
        return 3;
    }
    if ((inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionTaxi && !theCarried)
        return EEPhysicsModel::SpeedMode(inUnit, inDistance, inTurn);
    return 3;
}

// FUNCTION: EXE 0x557c2d
// Returns the displayed pitch: a descending plane's dive is shown nose up, capped at 15 degrees
double EEPMAirplane::ComputePitch(EEComplexUnit* inUnit, float inValue)
{
    if (!(inValue < 0.0f))
        return inValue;
    if ((inUnit->mCommand ? inUnit->mCommand->mType : 0) != kActionDescend
        && (inUnit->mCommand ? inUnit->mCommand->mType : 0) != kActionContinueToDescend)
        return inValue;
    if (-inValue > 0.2617994f)
        return 0.2617994f;
    return -inValue;
    return inValue;
}

// DEVIATION (Age of AI): allow another producer to supply these effects. Creating one assigns a handle.
EE_OVERRIDABLE(simulation)
long EEAirplaneCrashEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect)
{
    return inManager->CreateUnitEffect(inUnit, inEffect, NULL, 0, 0, 0);
}

EE_OVERRIDABLE(simulation)
long EEAirplaneCrashSplash(EEEffectManager* inManager, GE3DPoint& inPoint, EEGraphicEffect* inEffect)
{
    return inManager->CreatePlacedEffect(inPoint, inEffect, NULL);
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Physics Thread/EEPMAirplane.cpp
// NEAR: register/slot allocation (class pointer in ebx), store order
// FUNCTION: EE 0x54b540
// Crashes the shot-down plane: pitches it down and rolls it, accelerating, splashes on reaching water
// and stops it with its death effect on hitting the ground
// port: theRollRate, theScale, thePitch, theNewPitch are doubles: the original keeps them on the x87 stack, unrounded
// DEVIATION (AoC as a mod): opened for override: an expansion crashes a shot-down plane by its own rule
// (Art of Conquest: an impact decal where it hits the ground)
EE_OVERRIDABLE(simulation)
void EEPMAirplane::Step2(EEComplexUnit* inUnit)
{
    GETransformation theTransformation(inUnit->mPhysicalModel.GetLocation());
    GE3DPoint theLocation(theTransformation.GetX(), theTransformation.GetY(), theTransformation.GetZ());
    EEMap* theMap = ::gWorld.mMap;
    EEUnitClass* theClass = inUnit->mUnitClass;
    GE3DPoint theNew;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theResult;
    float theStep = gPhysics->mTickSeconds;
    float theMaxRate = inUnit->mStats->mMaxAngularVelocity;
    float theAccel = inUnit->mStats->mAngularAcceleration;
    float theBrake = inUnit->GetAcceleration();
    float theSpeed = inUnit->GetVelocity();
    double theRollRate = inUnit->mAngularVelocity.mRoll;
    float thePitchRate = inUnit->mAngularVelocity.mPitch;
    float theYawRate = inUnit->mAngularVelocity.mYaw;
    bool theAirborne = theLocation.GetZ() > 0.0f;
    if (theClass->mAirTrafficType == 2 || theClass->mAirTrafficType == 4) {   // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
        if (theLocation.GetZ() >= theClass->GetCruiseAltitude())
            inUnit->mPhysicalModel.SetScale(inUnit->mStats->GetScale());
        else if (theLocation.GetZ() >= 0.0f) {
            double theScale = theLocation.GetZ() / theClass->GetCruiseAltitude() * 0.5f;
            theScale += 0.5f;
            inUnit->mPhysicalModel.SetScale(theScale * inUnit->mStats->GetScale());
        } else
            inUnit->mPhysicalModel.SetScale(inUnit->mStats->GetScale() * 0.5f);
    }
    RTSTile* theTile = inUnit->mTile;
    theTransformation.Apply(theForward, theResult);
    float theHeading = UMArcTan2(-theResult.mX, theResult.mY);
    double thePitch = UMArcCos(-theResult.mZ) - 1.5707964f;
    float theRoll = inUnit->mF220;
    if (theAirborne) {
        thePitchRate = thePitchRate - theAccel * theStep;
        if (thePitchRate < -theMaxRate)
            thePitchRate = -theMaxRate;
        double theNewPitch = thePitchRate * theStep + thePitch;
        if (theNewPitch < -1.2566371f)
            theNewPitch = -1.2566371f;
        // the roll acceleration first, then times the step (0x157eeb..0x157f09, unrounded): a single
        // `theAccel * 4.0f * theStep` let VC6 reuse the pitch's theAccel * theStep, rounded to a float, times 4
        theAccel = theAccel * 4.0f;
        theMaxRate = theMaxRate * 4.0f;
        if (theYawRate < 0.0f) {
            theRollRate = theRollRate - theAccel * theStep;
            theAccel = -theMaxRate;
            if (theRollRate < theAccel)
                theRollRate = theAccel;
        } else {
            theRollRate = theAccel * theStep + theRollRate;
            if (theRollRate > theMaxRate)
                theRollRate = theMaxRate;
        }
        theRoll = theRollRate * theStep + theRoll;
        inUnit->mAngularVelocity = GEOrientation(theYawRate, thePitchRate, theRollRate);
        theTransformation.SetOrientationYPR(theHeading, theNewPitch, theRoll);
        if (inUnit->mF220 != theRoll)
            inUnit->mF220 = theRoll;
        theSpeed = theBrake * theStep + theSpeed;
        if (inUnit->mStats->GetMaxVelocity() < theSpeed)
            theSpeed = inUnit->mStats->GetMaxVelocity();
        inUnit->SetVelocity(theSpeed);
        theForward.mX = 0.0f;
        theForward.mY = theSpeed * theStep;
        theTransformation.Apply(theForward, theResult);
        theNew = theLocation;
        theNew += theResult;
        long theY = UMFloor(theNew.GetY());
        long theX = UMFloor(theNew.GetX());
        RTSTile* theNewTile = theMap->GetTile(theX, theY);
        if (theNewTile) {
            theTile = theNewTile;
        } else {
            theNew.SetY(theLocation.GetY());
            theNew.SetX(theLocation.GetX());
        }
        theTransformation.SetPosition(theNew.GetX(), theNew.GetY(), theNew.GetZ());
        bool theAbove = theNew.GetZ() > 0.0f;
        if (theAirborne && !theAbove) {
            inUnit->SetAnimation(5, -1, 0);
            if (theTile->GetHeight() < 0.0f && inUnit->mUnitClass->mSplashEffect) {
                GE3DPoint theSplash(theNew.GetX(), theNew.GetY(), 0.0f);
                EEAirplaneCrashSplash(gEffectManager, theSplash, inUnit->mUnitClass->mSplashEffect);
            }
        }
    } else {
        theTransformation.SetOrientationYPR(0.0f, -1.5707964f, 0.0f);
        theNew.SetX(theLocation.GetX());
        theNew.SetY(theLocation.GetY());
        theNew.SetZ(theLocation.GetZ() - theStep * 0.5f);
        theTransformation.SetPosition(theNew.GetX(), theNew.GetY(), theNew.GetZ());
    }
    if (theNew.GetZ() < theTile->GetHeight()) {
        inUnit->SetVelocity(0.0f);
        if (theTile->GetHeight() >= 0.0f && inUnit->mUnitClass->mDeathEffect)
            EEAirplaneCrashEffect(gEffectManager, inUnit, inUnit->mUnitClass->mDeathEffect);
    }
    long theTileX;
    long theTileY;
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
}
#endif   // EE_AOC

// NEAR: 98: the original loads mPoints[2] (ebx reused) before pushing GetPoint's arguments
// FUNCTION: EXE 0x5581a0
// Returns whether a carrier plane taxiing or braking with clearance on its carrier has not yet reached
// the deck tag point
bool EEPMAirplane::IsDocked(EEComplexUnit* inUnit)
{
    GETransformation theTransformation(false);
    float theIndex;
    GE3DPoint theDeck;
    GE3DPoint theNext;
    EEComplexUnit* theCarrier = inUnit->mHomeBase;
    bool theResult = false;
    if ((inUnit->mUnitClass->mAirTrafficType == 2 || inUnit->mUnitClass->mAirTrafficType == 4) && theCarrier   // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
        && ((inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionTaxi
            || (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionBrake)
        && inUnit->mIsClearanceGranted == true) {
        theTransformation = theCarrier->mPhysicalModel.GetLocation();
        EETagPointList* theTags = theCarrier->GetModel()->mTagPoints[theCarrier->GetAnimation()];
        inUnit->GetPathStart(theNext, theIndex);
        if (theTags) {
            theTags->Scale(theTransformation, theCarrier->mStats->mScale);
            const std::vector<EETagPoint*>& thePoints = theTags->mPoints;
            thePoints[2]->GetPoint(theCarrier->mPhysicalModel.GetFrame(), theTransformation, theDeck);
        } else {
            theDeck.mX = theTransformation.GetX();
            theDeck.mY = theTransformation.GetY();
            theDeck.mZ = 1.0f;
        }
        if (theNext != theDeck)
            theResult = true;
    }
    return theResult;
}

// FUNCTION: EXE 0x5582d6
// Puts the plane at an offset along the carrier from a deck point, facing as the carrier, and routes it on
void EEPMAirplane::OrientOnCarrier(const GETransformation& inCarrier, const GE3DPoint& inPoint, EEComplexUnit* inUnit, float inOffset)
{
    GEOrientation theOrientation;
    GETransformation theTransformation(inCarrier);
    GE3DPoint theResult;
    GE3DPoint theOffset(0.0f, inOffset, 0.0f);
    theTransformation.SetPosition(inPoint.GetX(), inPoint.GetY(), inPoint.GetZ());
    theTransformation.Apply(theOffset, theResult);
    theTransformation = inUnit->mHomeBase->mPhysicalModel.GetLocation();
    theTransformation.SetPosition(theResult.GetX(), theResult.GetY(), theResult.GetZ());
    long theTileX;
    long theTileY;
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
    theTransformation.ConvertToOrientation(theOrientation);
    inUnit->mOrientation = theOrientation;
    inUnit->mUnitClass->RouteDockWaypoint(inUnit);
}

// NEAR: second transformation (-0x7c) layout, slots
// FUNCTION: EXE 0x5583ad
// Slows the plane's speed and turn rate to a stop; the turned, moved position it computes is dropped
// (the tile update gets the unmoved transformation, as in the original)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x54bc24)
// port: theScale, theHeading, theRollOffset are doubles: the original keeps them on the x87 stack, unrounded
void EEPMAirplane::Step4(EEComplexUnit* inUnit)
{
    GEPhysicalModel& theModel = inUnit->mPhysicalModel;
    GETransformation theTransformation(theModel.GetLocation());
    GE3DPoint theLocation;
    EEUnitClass* theClass = inUnit->mUnitClass;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theResult;
    float theStep = gPhysics->mTickSeconds;
    float theYawRate = inUnit->mAngularVelocity.mYaw;
    if (this->IsDocked(inUnit) == true) {
        this->FollowCarrier(inUnit);
        theTransformation = theModel.GetLocation();
    }
    theLocation.SetX(theTransformation.GetX());
    theLocation.SetY(theTransformation.GetY());
    theLocation.SetZ(theTransformation.GetZ());
    // DEVIATION (AoC as a mod): also the air traffic kind 4 (Art of Conquest's space carrier)
    if (theClass->mAirTrafficType == 2 || theClass->mAirTrafficType == 4) {
        if (theLocation.GetZ() >= theClass->GetCruiseAltitude())
            theModel.SetScale(inUnit->mStats->GetScale());
        else if (theLocation.GetZ() >= 0.0f) {
            double theScale = theLocation.GetZ() / theClass->GetCruiseAltitude() * 0.5f;
            theScale += 0.5f;
            theScale *= inUnit->mStats->GetScale();
            theModel.SetScale(theScale);
        } else
            theModel.SetScale(inUnit->mStats->GetScale() * 0.5f);
    }
    theTransformation.Apply(theForward, theResult);
    double theHeading = UMArcTan2(-theResult.mX, theResult.mY);
    // port: the new yaw rate is a double (theNewRate) down to the heading: the original stores it (theYawRate) and
    // keeps it on the x87 stack, unrounded, for the test and the step
    double theNewRate;
    if (theYawRate < 0.0f) {
        theNewRate = inUnit->mStats->GetAngularAcceleration() * theStep + theYawRate;
        if (theNewRate > 0.0f)
            theNewRate = 0.0f;
    } else if (theYawRate > 0.0f) {
        theNewRate = theYawRate - inUnit->mStats->GetAngularAcceleration() * theStep;
        if (theNewRate < 0.0f)
            theNewRate = 0.0f;
    } else {
        theNewRate = 0.0f;
    }
    theYawRate = theNewRate;
    GEOrientation& theAngularVelocity = inUnit->mAngularVelocity;
    theAngularVelocity.mYaw = theYawRate;
    theAngularVelocity.mPitch = 0.0f;
    theAngularVelocity.mRoll = 0.0f;
    float theNewHeading = theNewRate * theStep + theHeading;
    GETransformation theRotation(false);
    long theTileX;
    long theTileY;
    // DEVIATION (AoC as a mod): the unit's roll (Art of Conquest's member, 0 in the base game); the original's 0
    theRotation.SetOrientationYPR(theNewHeading, 0.0f, inUnit->mRoll);
    theRotation.SetPosition(0.0f, 0.0f, 0.0f);
    theRotation.SetElement(3, 0, 0.0f);
    theRotation.SetElement(3, 1, 0.0f);
    theRotation.SetElement(3, 2, 0.0f);
    theRotation.SetElement(3, 3, 1.0f);
    float theSpeed;
    if (inUnit->GetVelocity() > 0.0f) {
        theSpeed = inUnit->GetVelocity() - inUnit->GetAcceleration() * theStep;
        if (theSpeed < 0.0f)
            theSpeed = 0.0f;
        if (inUnit->GetMaxVelocity() < theSpeed)
            theSpeed = inUnit->GetMaxVelocity();
    } else {
        theSpeed = 0.0f;
    }
    inUnit->SetVelocity(theSpeed);
    if (theYawRate == 0.0f && theSpeed == 0.0f)
        return;
    theForward.mY = theSpeed * theStep;
    theRotation.Apply(theForward, theResult);
    theLocation += theResult;
    theRotation.SetPosition(theLocation.GetX(), theLocation.GetY(), theLocation.GetZ());
    float theBank = this->ComputePitch(inUnit, 0.0f);
    double theRollOffset = this->ComputeRoll(inUnit, theYawRate);
    // DEVIATION (AoC as a mod): the unit's roll (Art of Conquest's member, 0 in the base game) under the bank's; the
    // original rolled by the bank alone
    theRotation.SetOrientationYPR(theNewHeading, theBank, inUnit->GetRoll() + theRollOffset);
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
}

// Returns the displayed bank for the turn rate, up to the class's maximum roll
// ICF copy: LINK kept EEPMSeaAnimal's identical body at 0x55da2c (EEPMSeaAnimal.cpp)
// port: theRatio is a double: the original keeps it on the x87 stack, unrounded
double EEPMAirplane::ComputeRoll(EEComplexUnit* inUnit, float inValue)
{
    double theRatio = inValue / inUnit->mStats->mMaxAngularVelocity;
    if (inValue < 0.0f) {
        theRatio = theRatio + 0.100000024f;
        if (theRatio > 0.0f)
            theRatio = 0.0f;
    } else {
        theRatio = theRatio - 0.100000024f;
        if (theRatio < 0.0f)
            theRatio = 0.0f;
    }
    return theRatio * 1.1111112f * inUnit->mUnitClass->mMaxRoll;
}

// FUNCTION: EE 0x54b132 (its own body, the steady turn inline)
// Turns toward the target point in physics order 5, else turns at a steady rate
// ICF copy (Art of Conquest's exe): LINK kept EEPMSpaceship's identical body at 0x55e718 (EEPMSpaceship.cpp)
void EEPMAirplane::TurnToward(EEComplexUnit* inUnit, const GE3DPoint& inFrom, const GE3DPoint& inTo, float* outA, float* outB, float* outC, bool inUseFacingOffset)
{
    // DEVIATION (AoC as a mod): Art of Conquest's text, the steady turn is EEPhysicsModel::SteadyTurn
    if (inUnit->mCurrentPhysicsOrder == 5)
        EEPhysicsModel::TurnToward(inUnit, inFrom, inTo, outA, outB, outC, inUseFacingOffset);
    else
        this->SteadyTurn(inUnit, outA, outB, outC);
}
