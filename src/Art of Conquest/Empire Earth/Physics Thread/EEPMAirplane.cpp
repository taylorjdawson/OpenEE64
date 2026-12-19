// Art of Conquest's functions of Empire Earth/Physics Thread/EEPMAirplane.cpp (tools/game_switch.py): the airplane
// model's functions that know of space carriers, the stored roll and space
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

// NEAR: register/slot allocation (class pointer in ebx), store order
// FUNCTION: EXE 0x557c83
// Crashes the shot-down plane: pitches it down and rolls it, accelerating, splashes on reaching water
// and stops it with its death effect and impact decal on hitting the ground
// port: theRollRate, theScale, thePitch, theNewPitch are doubles: the original keeps them on the x87 stack, unrounded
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
    bool theLanding = (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionFadingOutInSpace;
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
    RTSTile* theTile = inUnit->mTile;
    theTransformation.Apply(theForward, theResult);
    float theHeading = UMArcTan2(-theResult.mX, theResult.mY);
    double thePitch = UMArcCos(-theResult.mZ) - 1.5707964f;
    float theRoll = inUnit->mF220;
    if (theAirborne || theLanding) {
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
        if (theAirborne && !theAbove && !theLanding) {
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
    if (theNew.GetZ() < theTile->GetHeight() && theTile->mTerrainType != kTerrainSpace) {
        inUnit->SetVelocity(0.0f);
        if (theTile->GetHeight() >= 0.0f) {
            if (inUnit->mUnitClass->mDeathEffect)
                EEAirplaneCrashEffect(gEffectManager, inUnit, inUnit->mUnitClass->mDeathEffect);
            if (inUnit->mUnitClass->mShellHoleEffect)
                EEPlaceImpactDecal(inUnit, theNew);
        }
    }
    long theTileX;
    long theTileY;
    EEUpdateUnitTile(&theTransformation, inUnit, &theTileX, &theTileY);
}

// NEAR: bool theFree lives in memory; the original keeps it in cl and the y floor in the dead ioLocation slot
// FUNCTION: EXE 0x5586d2
// Undoes the move onto a tile the plane cannot enter or a map edge tile (returns false), else clips
// it to the map edges
bool EEPMAirplane::ClipStep(EEComplexUnit* inUnit, const GEVector& inMove, GE3DPoint& ioLocation, float* outDistance)
{
    float theDistance;
    EEMap* theMap = ::gWorld.mMap;
    long theX = UMFloor(ioLocation.GetX());
    long theY = UMFloor(ioLocation.GetY());
    theDistance = 0.0f;
    EETile* theTile = theMap->GetTile(theX, theY);
    bool theFree = theTile != NULL;
    if (theTile && theTile != inUnit->mTile
        && (!inUnit->mUnitClass->CanMoveOnTerrain(inUnit, theTile->mTerrainType) || theMap->IsEdgeTile(theX, theY)))
        theFree = false;
    if (theFree)
        return EEPhysicsModel::ClipStep(inUnit, inMove, ioLocation, &theDistance);
    ioLocation.SetX(ioLocation.GetX() - inMove.GetX());
    ioLocation.SetY(ioLocation.GetY() - inMove.GetY());
    return false;
}
