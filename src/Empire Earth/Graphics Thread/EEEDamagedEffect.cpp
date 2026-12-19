// C:\EEX\Empire Earth\Graphics Thread\EEEDamagedEffect.cpp (no __FILE__; name from the RTTI class and its key
// "EEEDamagedEffect-Data"). 0x101fce..0x10251d: the key chain, both ctors, the dtor, Virtual24, Load, Save, Virtual4C.
// Unit flags: the exe's module set.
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
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE

// SYNTHETIC: EXE 0x501fce
// SYNTHETIC: EXE 0x501fd8
// SYNTHETIC: EXE 0x501fe9
// SYNTHETIC: EXE 0x501ff5
const UString EEEDamagedEffect::sData("EEEDamagedEffect-Data");

// FUNCTION: EXE 0x502011
// Creates the damage controller effect for a unit, not yet finished
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x4f7e3a)
EEEDamagedEffect::EEEDamagedEffect(EEUnit* inUnit, EEGraphicEffect* inGraphicEffect)
    : EEEffect2D(inUnit, inGraphicEffect, gEffect2DModel, kEffectDamaged, false)
{
    this->mIsFinished = false;   // DEVIATION (AoC as a mod): AoC's member, unused by the base game
}

// SYNTHETIC: EXE 0x50205b
// (the scalar deleting destructor, emitted with the vtable)

// FUNCTION: EXE 0x502077
// Creates an empty damage controller effect for loading from a saved game
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x4f7e9c)
EEEDamagedEffect::EEEDamagedEffect()
    : EEEffect2D(gEffect2DModel, kEffectDamaged, false)
{
    this->mIsFinished = false;   // DEVIATION (AoC as a mod): AoC's member, unused by the base game
}

// FUNCTION: EXE 0x5020ba
// Destroys the damage controller (members only; the child effects are not destroyed here)
EEEDamagedEffect::~EEEDamagedEffect()
{
}

long EEEDamagedEffect::DrawPass2()
{
    return 0;
}

long EEEDamagedEffect::DrawPass4()
{
    return 0;
}

long EEEDamagedEffect::DrawPass5()
{
    return 0;
}

long EEEDamagedEffect::DrawPass6()
{
    return 0;
}

// FUNCTION: EXE 0x5020dc
// Queues nothing: the controller draws nothing itself and returns 10
long EEEDamagedEffect::Queue(EEEffectQueue* inQueues)
{
    return 10;
}

// the empty Virtual2C: ICF-folded into 0xe123d
void EEEDamagedEffect::PrepareQueue()
{
}

long EEEDamagedEffect::SetUp()
{
    return 0;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Graphics Thread/EEEDamagedEffect.cpp
// FUNCTION: EE 0x4f7f03
// Reads the handles of the child damage effects (and their secondary partners when saved); returns the first
// read error (the base class result is ignored)
// DEVIATION (AoC as a mod): opened for override: an expansion reads its own saved damage effect (save layout; Art of
// Conquest: whether it is finished, from save version 0.249)
EE_OVERRIDABLE(simulation)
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
        }
    }
    return theResult;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Graphics Thread/EEEDamagedEffect.cpp
// FUNCTION: EE 0x4f7f9d
// Writes whether a secondary effect is linked and the child effect handles (paired with their secondaries);
// returns the first write error (the base class result is ignored)
// DEVIATION (AoC as a mod): opened for override: an expansion writes its own saved damage effect (save layout; Art of
// Conquest: whether it is finished)
EE_OVERRIDABLE(simulation)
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
    return theResult;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Graphics Thread/EEEDamagedEffect.cpp
// FUNCTION: EE 0x4f8048
// Keeps one child damage effect (plus its secondary) per damage tag point, more as the unit's health drops
// DEVIATION (AoC as a mod): opened for override: an expansion steps its damage effects its own way (Art of Conquest: a
// finished effect ends, hidden on a cloaked enemy)
EE_OVERRIDABLE(presentation)
long EEEDamagedEffect::Step()
{
    EEUnit* theUnit = this->mUnit;
    EETagPointList* theList;
    unsigned long theCount;
    unsigned long theWanted;
    long theDelta;
    long i;
    EEEffectHandle theHandle;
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
    theDelta = theWanted - this->mPrimaryEffects.size();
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
#endif   // EE_AOC
