// Art of Conquest's functions of Empire Earth/Graphics Thread/EEEDamagedEffect.cpp (tools/game_switch.py): The damage
// controller effect as Art of Conquest has it: it finishes, and hides on a cloaked enemy
#include <windows.h>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"

#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPhysics.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEEffect2D.h"
#include "ee/EEWorld.h"
#include "ee/EEEffectManager.h"
#include "ee/EEEDamagedEffect.h"
#include "ee/EEEffectKindIDs.h"

// FUNCTION: EXE 0x5020e2
// Reads the handles of the child damage effects (and their secondary partners when saved) and, from save
// version 0.249 on, the finished flag; returns the first read error (the base class result is ignored)
long EEEDamagedEffect::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    bool theHasSecond;
    unsigned long theCount;
    unsigned long i;
    EEEffectHandle theHandle;
    EEEffect2D::Load(inMajorVersion, inMinorVersion, inFile);
    long theResult = inFile.Read(theHasSecond);
    if (theResult == kErrorOK) {
        theResult = inFile.Read(theCount);
        if (theResult == kErrorOK) {
            for (i = 0; i < theCount && theResult == kErrorOK; i++) {
                theResult = inFile.Read(theHandle.mValue);
                if (theResult != kErrorOK)
                    continue;
                this->mPrimaryEffects.push_back(theHandle);
                if (!theHasSecond)
                    continue;
                theResult = inFile.Read(theHandle.mValue);
                if (theResult == kErrorOK)
                    this->mSecondaryEffects.push_back(theHandle);
            }
            if (theResult == kErrorOK && (inMajorVersion > 0 || inMinorVersion >= 0xf9))
                theResult = inFile.Read(this->mIsFinished);
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x5021a2
// Writes whether a secondary effect is linked, the child effect handles (paired with their secondaries) and
// the finished flag; returns the first write error (the base class result is ignored)
long EEEDamagedEffect::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    EEEffect2D::Save(inMajorVersion, inMinorVersion, outFile);
    long theResult = outFile.Write(this->mGraphicEffect->mLinkedEffect2 != NULL);
    if (theResult != 0)
        return theResult;
    theResult = outFile.Write((unsigned long)this->mPrimaryEffects.size());
    if (theResult != 0)
        return theResult;
    for (unsigned long i = 0; i < this->mPrimaryEffects.size(); i++) {
        theResult = outFile.Write(this->mPrimaryEffects[i].mValue);
        if (theResult != 0)
            break;
        if (!this->mGraphicEffect->mLinkedEffect2)
            continue;
        theResult = outFile.Write(this->mSecondaryEffects[i].mValue);
        if (theResult != 0)
            break;
    }
    if (theResult == 0)
        theResult = outFile.Write(this->mIsFinished);
    return theResult;
}

// FUNCTION: EXE 0x50225c
// Keeps one child damage effect (plus its secondary) per damage tag point, more as the unit's health drops;
// hides them all on a cloaked enemy unit, and once finished destroys them and returns 7 (remove)
long EEEDamagedEffect::Step()
{
    EEUnit* theUnit = this->mUnit;
    EETagPointList* theList;
    unsigned long theCount;
    unsigned long theWanted;
    long theDelta;
    long i;
    EEEffectHandle theHandle;
    if (this->mIsFinished) {
        for (i = this->mPrimaryEffects.size(); i > 0; i--) {
            gWorld.GetEffectManager()->DestroyEffect(this->mPrimaryEffects.back());
            this->mPrimaryEffects.pop_back();
            if (this->GetGraphicEffect()->GetLinkedEffect2()) {
                gWorld.GetEffectManager()->DestroyEffect(this->mSecondaryEffects.back());
                this->mSecondaryEffects.pop_back();
            }
        }
        return 7;
    }
    if (!theUnit)
        return 0;
    if (theUnit->mTileNode) {
        while (theUnit->mComplexUnit->mPreviousPart)
            theUnit = theUnit->mComplexUnit->mPreviousPart;
    }
    if (theUnit->mTileNode) {
        long theTag = this->GetGraphicEffect()->GetLinkedEffect1()->mTagPointKind;
        theList = EEGetDamageTagPoints(theUnit->GetModel(), theUnit->mComplexUnit->GetAnimation(), theTag);
    } else
        theList = EEGetDamageTagPoints(theUnit->GetModel(), 0, this->GetGraphicEffect()->GetLinkedEffect1()->mTagPointKind);
    if (theList)
        theCount = theList->GetNumTagPoints();
    else
        theCount = 1;
    float theRatio = (float)theUnit->GetHitPoints() / theUnit->GetStats()->GetMaxHitPoints();
    if (theRatio <= this->GetGraphicEffect()->GetParam2() && theUnit->GetHitPoints() > 0) {
        float theAmount = (1.0f - theRatio * (1.0f / this->GetGraphicEffect()->GetParam2())) * theCount;
        theWanted = UMFloatToLong(theAmount);
        if (theWanted < theAmount)
            theWanted++;
    } else
        theWanted = 0;
    if (theWanted == 0 && this->GetGraphicEffect()->GetParam2() < 1.0f)
        this->mIsFinished = true;
    theDelta = theWanted - this->mPrimaryEffects.size();
    if (theUnit->GetTileNode()) {
        EEComplexUnit* theComplexUnit = theUnit->GetComplexUnit();
        bool theHidden = theComplexUnit->GetIsCloaked();
        if (theHidden) {
            EEPlayer* thePlayer = theComplexUnit->GetPlayer();
            if (!gWorld.GetCurrentPlayer()->IsAlly(thePlayer))
                theDelta = -(long)this->mPrimaryEffects.size();
        }
    }
    if (theDelta == 0)
        return 0;
    if (theDelta > 0) {
        do {
            gWorld.GetEffectManager()->CreateUnitEffect(this->GetUnit(), this->GetGraphicEffect()->GetLinkedEffect1(), &theHandle, 0, this->mPrimaryEffects.size(), 0);
            this->mPrimaryEffects.push_back(theHandle);
            if (this->GetGraphicEffect()->GetLinkedEffect2()) {
                gWorld.GetEffectManager()->CreateUnitEffect(this->GetUnit(), this->GetGraphicEffect()->GetLinkedEffect2(), &theHandle, 0, this->mSecondaryEffects.size(), 0);
                this->mSecondaryEffects.push_back(theHandle);
            }
            theDelta--;
        } while (theDelta > 0);
    } else {
        do {
            gWorld.GetEffectManager()->DestroyEffect(this->mPrimaryEffects.back());
            this->mPrimaryEffects.pop_back();
            if (this->GetGraphicEffect()->GetLinkedEffect2()) {
                gWorld.GetEffectManager()->DestroyEffect(this->mSecondaryEffects.back());
                this->mSecondaryEffects.pop_back();
            }
            theDelta++;
        } while (theDelta < 0);
    }
    return 0;
}
