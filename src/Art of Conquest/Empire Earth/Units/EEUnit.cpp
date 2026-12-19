// Art of Conquest's functions of Empire Earth/Units/EEUnit.cpp (tools/game_switch.py): the forest crossed by the
// stats' terrain mask, the protected disabled unit, the tracer hit without sparks, the planet spaceship, the ICBM's
// explosion
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"

#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEUserInterface.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EmpireEarth.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEEffectManager.h"
#include "lle/SESoundManager.h"
#include "ee/EEGameSound.h"
#include "ee/EECameraControl.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EESoundObject.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include <math.h>
#include <algorithm>
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIForest.h"
#include "ee/EEEffectKindIDs.h"

// FUNCTION: EXE 0x629de2
// Applies inDamage from inAttacker: area effects and morale adjust it and the attacker is remembered, then the unit
// loses hit points with damage and impact effects, an attack event and minimap ping, or dies
// port: theThreshold, theInverseHealth are doubles: the original keeps them on the x87 stack, unrounded
void EEUnit::TakeHit(EEUnit* inAttacker, long inDamage, unsigned long inPlayerNumber, long inMode)
{
    EEComplexUnit* theComplex = this->mComplexUnit;
    RTSPlayer* theBasePlayer = this->mPlayer;
    EEPlayer* thePlayer = dynamic_cast<EEPlayer*>(theBasePlayer);
    EETileLocation theAttackerTile;
    long theDamage = inDamage;
    long theAreaDamage = inDamage;
    bool theSuppressEffect = false;
    if (theComplex != NULL && theComplex->mPreviousPart != NULL) {
        theComplex->mPreviousPart->TakeHit(inAttacker, inDamage, inPlayerNumber, inMode);
        return;
    }
    if (::gWorld.mInCinematic || (theComplex != NULL && theComplex->mIsDisabled && !theComplex->IsProtected())) {
        if (this->mHitPoints > 0) {
            if (this->mUnitClass->mImpactSparksEffect != NULL)
                gEffectManager->CreateUnitEffect(this, this->mUnitClass->mImpactSparksEffect, NULL, false, 0, 0);
            else if (this->mUnitClass->mImpactBloodEffect != NULL)
                gEffectManager->CreateUnitEffect(this, this->mUnitClass->mImpactBloodEffect, NULL, false, 0, 0);
        }
        return;
    }
    long theHitPoints = this->mHitPoints;
    if (theHitPoints <= 0)
        return;
    if (theComplex != NULL) {
        if (inMode != 2) {
            long theInput = inDamage;
            theComplex->mAffectingAreaEffects.ApplyModifiers(1, theInput, theAreaDamage, theComplex);
            theComplex->ApplyMorale(theAreaDamage, theDamage);
        }
        if (inAttacker != NULL && inAttacker->mTileNode != NULL && inAttacker->mPlayer != this->mPlayer &&
            this->mPlayer->mEnemies[inAttacker->mPlayer->mPlayerID] != 0) {
            EEComplexUnit* theTarget = NULL;
            if (inAttacker->mComplexUnit->mOwner == NULL) {
                if (EEUUGetIsUnitClassTargetable(this, inAttacker->GetUnitClass()))
                    theTarget = inAttacker->mComplexUnit;
            } else if (EEUUGetIsUnitClassTargetable(this, inAttacker->mComplexUnit->mOwner->GetUnitClass()))
                theTarget = inAttacker->mComplexUnit->mOwner;
            if (theTarget != NULL) {
                theComplex->SetLastAttacker(theTarget);
                if (theComplex->mCommand != NULL && theComplex->mCommand->mType == kActionIdle &&
                    theComplex->mUnitClass->FindAction(kActionUnderAttack) != NULL) {
                    theComplex->StartAction(kActionUnderAttack);
                    theComplex->mUnitClass->ActionChanged(theComplex);
                }
                EEGraphicEffect* theEffect = theTarget->mUnitClass->mShotEffect;
                if (theEffect != NULL && theEffect->mKind == kEffect3DTracers)
                    theSuppressEffect = true;
            }
        }
    }
    double theThreshold = (float)this->mStats->mMaxHitPoints * 0.1f;
    if ((float)theHitPoints > theThreshold && (float)(theHitPoints - theDamage) <= theThreshold)
        this->mUnitClass->BadlyHurt(this);
    theHitPoints -= theDamage;
    if (theHitPoints < 0)
        theHitPoints = 0;
    thePlayer->DamageTaken(inPlayerNumber, theDamage, this);
    if (this->mTileX != -10000) {
        if (inAttacker != NULL) {
            if (inAttacker->mTileNode != NULL && inAttacker->mComplexUnit->mOwner != NULL) {
                if (inAttacker->mComplexUnit->mOwner->mContainer == NULL)
                    theAttackerTile = EETileLocation(inAttacker->mComplexUnit->mOwner->mTileX,
                                                     inAttacker->mComplexUnit->mOwner->mTileY);
                else
                    theAttackerTile = EETileLocation(inAttacker->mComplexUnit->mOwner->mContainer->mTileX,
                                                     inAttacker->mComplexUnit->mOwner->mContainer->mTileY);
            } else
                theAttackerTile = EETileLocation(inAttacker->mTileX, inAttacker->mTileY);
        }
        if (theAttackerTile.GetX() < 0 || theAttackerTile.GetY() < 0)
            theAttackerTile = EETileLocation(this->mTileX, this->mTileY);
        if (inAttacker != NULL)
            thePlayer->mEvents.AddPlayerEvent(EETileLocation(this->mTileX, this->mTileY),
                theAttackerTile, 1, thePlayer, -1, false);
        else
            thePlayer->mEvents.AddPlayerEvent(EETileLocation(this->mTileX, this->mTileY),
                EETileLocation(this->mTileX, this->mTileY), 1, thePlayer, -1, false);
    }
    if (theHitPoints > 0) {
        EEGraphicEffect* theDamageEffect = this->mUnitClass->mDamageEffect;
        if (theDamageEffect != NULL && (this->mTileNode == NULL || this->mComplexUnit->mIsBuilt)) {
            double theInverseHealth = 1.0f / (float)this->mStats->mMaxHitPoints;
            if ((float)this->mHitPoints * theInverseHealth >= theDamageEffect->GetParam2() &&
                theDamageEffect->mParam2 > (float)theHitPoints * theInverseHealth) {
                if (this->mUnitClass->mCategory != kUnitCategoryGate)
                    gEffectManager->CreateUnitEffect(this, theDamageEffect, NULL, false, 0, 0);
                else {
                    EEUCGate* theGate = dynamic_cast<EEUCGate*>(this->mUnitClass);
                    gEffectManager->CreateUnitEffect(theGate->GetLastLinked(this->mComplexUnit),
                        this->mUnitClass->mDamageEffect, NULL, false, 0, 0);
                    gEffectManager->CreateUnitEffect(theGate->GetLastLinkedCarrier(this->mComplexUnit),
                        this->mUnitClass->mDamageEffect, NULL, false, 0, 0);
                }
            }
        }
        if (this->mUnitClass->mImpactSparksEffect != NULL && !theSuppressEffect)
            gEffectManager->CreateUnitEffect(this, this->mUnitClass->mImpactSparksEffect, NULL, false, 0, 0);
        else if (this->mUnitClass->mImpactBloodEffect != NULL)
            gEffectManager->CreateUnitEffect(this, this->mUnitClass->mImpactBloodEffect, NULL, false, 0, 0);
        this->mHitPoints = theHitPoints;
        if (theComplex != NULL) {
            if (theComplex->mTargetSearchTimer != 0)
                theComplex->mTargetSearchTimer = 0;
            if (theComplex->mUnitClass->HasRole(kUnitRoleAirplane) && theComplex->mAmmunition > 0 &&   // DEVIATION (AoC as a mod): the role airplane (the original named the categories)
                theHitPoints == 1 && theComplex->mFlightTime != 0)
                theComplex->mFlightTime = 0;
        }
    } else {
        if (this->mUnitClass->mCategory == kUnitCategoryResource || this->mUnitClass->mCategory == kUnitCategoryAmbient)
            this->mHitPoints = 0;
        else {
            if (theComplex != NULL && this->mPlayer->mPlayerID != ::gWorld.mPlayers[0]->mPlayerID &&
                this->mPlayer->mPlayerID != inPlayerNumber) {
                long theCategory = theComplex->mUnitClass->mCategory;
                long theSeries = theCategory == kUnitCategoryBuilding || theCategory == kUnitCategoryBuilding19 || theCategory == kUnitCategoryGate ||
                    theCategory == kUnitCategoryMiningBuilding ? 2 : 3;
                ::gWorld.mPlayers[inPlayerNumber]->CreditKill(this, theSeries);
            }
            this->Kill(true, false, false);
            this->mHitPoints = theHitPoints;
            if (this->mUnitClass->mUnitType == kUnitTypeCpICBM && theHitPoints == 0)
                gEffectManager->CreateUnitEffect(this, EEGraphicEffect::Get(kGraphicEffectAircraftExplosion), NULL, false, 0, 0);
        }
    }
    if (this->mPlayer == ::gWorld.GetCurrentPlayer() && this->mUnitClass->mCategory != kUnitCategoryResource) {
        GE2DPoint thePoint((float)this->mTileX, (float)this->mTileY);
        gMiniMap->Ping(thePoint);
    }
    if (theComplex != NULL && this->mPlayer == ::gWorld.GetCurrentPlayer() &&
        this->mPlayer->mSelectedGroup->Contains(theComplex))
        gUserInterface->PostMessage424Once();
}
