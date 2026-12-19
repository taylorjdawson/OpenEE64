// C:\EEX\Empire Earth\Graphics Thread\EEEffectManager.cpp (no __FILE__; name from the RTTI class and its key
// "EEEffectManager-Data"). 0x1054ec..0x107616: the key chain, the ctor, the dtor, the effect factories (with the inline
// ctors/??_G of EEE2DImpactBlood and EEE3DShells), the list/map upkeep, Load/Save, then the map template COMDATs.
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
#include "lle/SESoundManager.h"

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
#include "ee/EEGameSound.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEEffect2D.h"
#include "ee/EEEffect3D.h"
#include <vector>
#include "lle/GE3DLine.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEWorld.h"
#include "ee/EEEffectManager.h"
#include "ee/EEE2DExplosion.h"
#include "ee/EEE2DFire.h"
#include "ee/EEE2DMuzzleFlash.h"
#include "ee/EEE2DImpact.h"
#include "ee/EEE2DImpactBlood.h"
#include "ee/EEE2DShockwave.h"
#include "ee/EEE2DExhaustTrail.h"
#include "ee/EEE2DFireTrail.h"
#include "ee/EEE2DPlasmaPulse.h"
#include "ee/EEE2DLightGlow.h"
#include "ee/EEE2DLightning.h"
#include "ee/EEE2DMarchingIcons.h"
#include "ee/EEE2DCircularMarchingIcons.h"
#include "ee/EEE2DSquareMarchingIcons.h"
#include "ee/EEE2DParticle.h"
#include "ee/EEE2DPulseWave.h"
#include "ee/EEE2DSmokePlume.h"
#include "ee/EEE2DSmokeMuzzleBlast.h"
#include "ee/EEE2DWinterBreath.h"
#include "ee/EEE2DLinearProjectile.h"
#include "ee/EEE2DWaterRipple.h"
#include "ee/EEE2DVortex.h"
#include "ee/EEE2DVelocityParticle.h"
#include "ee/EEE3DIcon.h"
#include "ee/EEE3DBlastWave.h"
#include "ee/EEE3DNuclearExplosion.h"
#include "ee/EEE3DAdditivePass.h"
#include "ee/EEE3DHurricane.h"
#include "ee/EEE3DDisease.h"
#include "ee/EEE3DSmokeGenerator.h"
#include "ee/EEE3DDestructionSmoke.h"
#include "ee/EEE3DFarm.h"
#include "ee/EEE3DDamageSmoke.h"
#include "ee/EEE3DParticleEmitter.h"
#include "ee/EEE3DMultiEffect.h"
#include "ee/EEEDamagedEffect.h"
#include "ee/EEE3DTeleport.h"
#include "ee/EEE3DCommandConfirmation.h"
#include "ee/EEE3DVirus.h"
#include "ee/EEE3DTimeWarp.h"
#include "ee/EEE3DShield.h"
#include "ee/EEE3DTracerBeam.h"
#include "ee/EEE3DTracers.h"
#include "ee/EEE3DLinearProjectile.h"
#include "ee/EEE3DEarthquake.h"
#include "ee/EEE3DMarchingLine.h"
#include "ee/EEE3DVolcano.h"
#include "ee/EEE3DWaterSplash.h"
#include "ee/EEE3DGoal.h"
#include "ee/EEE3DStorm.h"
#include "ee/EEE3DSnow.h"
#include "ee/EEE3DRain.h"
#include "ee/EEE3DPulseCannonBall.h"
#include "ee/EEE3DParticle.h"
#include "ee/EEModOverride.h"   // DEVIATION (Age of AI, 2026-12-05): the mark EE_OVERRIDABLE

// SYNTHETIC: EXE 0x5054ec
// SYNTHETIC: EXE 0x5054f6
// SYNTHETIC: EXE 0x505507
// SYNTHETIC: EXE 0x505513
// the guarded atexit dtor says a class static
const UString EEEffectManager::sData("EEEffectManager-Data");

// the last handle given out (0x4e8e48; saved first by Save). A unit global, not a class static: as a second one in the
// header it flips the count canary 0x5e964a. External linkage: AddEffect 0x5055d0 increments
// it in memory and reloads it (inc [g]; mov esi, [g]), which VC6 emits only for a global it cannot keep in a register
unsigned long sEffectManagerHandle;

// DEVIATION (AoC as a mod): the effects the manager makes by kind, one registry for each way it makes one
// (ee/EEEffectManager.h; EERegisterEffectClasses below registers the game's own)
EEClassRegistryOf<EEUnitEffectFunction> gUnitEffectClasses;
EEClassRegistryOf<EEBetweenUnitsEffectFunction> gBetweenUnitsEffectClasses;
EEClassRegistryOf<EEPointEffectFunction> gPointEffectClasses;
EEClassRegistryOf<EEPlacedEffectFunction> gPlacedEffectClasses;
EEClassRegistryOf<EETransformationEffectFunction> gTransformationEffectClasses;
EEClassRegistryOf<EESavedEffectFunction> gSavedEffectClasses;

// FUNCTION: EXE 0x50552f
// Creates an effect manager with no effects and no queued destructions
EEEffectManager::EEEffectManager()
{
    this->mEffectsByHandle.clear();
    this->mDestroyedHandles.clear();
    this->mEffects = NULL;
}

// SYNTHETIC: EXE 0x50558c
// (the scalar deleting destructor, emitted with the vtable)

// FUNCTION: EXE 0x5055a8
// Destroys the manager, releasing every effect
EEEffectManager::~EEEffectManager()
{
    this->ClearEffects();
}

// FUNCTION: EXE 0x5055d0
// Links an effect at the head of the effect list and indexes it by handle (a new handle when asked, else its own),
// taking a reference
void EEEffectManager::AddEffect(EEEffect* inEffect, bool inNewHandle)
{
    unsigned long theHandle;
    if (inNewHandle) {
        sEffectManagerHandle++;
        theHandle = sEffectManagerHandle;
        inEffect->mHandle.mValue = theHandle;
    } else
        theHandle = inEffect->mHandle.mValue;
    inEffect->mNext = this->mEffects;
    inEffect->mPrevious = NULL;
    if (this->mEffects)
        this->mEffects->mPrevious = inEffect;
    this->mEffects = inEffect;
    inEffect->Reference();
    this->mEffectsByHandle.insert(std::map<unsigned long, EEEffect*>::value_type(theHandle, inEffect));
}

// DEVIATION (AoC as a mod): the game's own effects of CreateUnitEffect's kinds, as its switch made them
static EEEffect* EEMakeUnit2DExplosion(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    return new EEE2DExplosion(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DFire(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                  long inGoalIndex, long& ioResult)
{
    return new EEE2DFire(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DMuzzleFlash(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DMuzzleFlash(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DImpact(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                    long inGoalIndex, long& ioResult)
{
    return new EEE2DImpact(inUnit, inEffect, 6);
}

static EEEffect* EEMakeUnit2DImpactBlood(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    return new EEE2DImpactBlood(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DShockwave(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DShockwave(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DExhaustTrail(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                          long inTagPoint, long inGoalIndex, long& ioResult)
{
    return new EEE2DExhaustTrail(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DFireTrail(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    return new EEE2DFireTrail(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DPlasmaPulse(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DPlasmaPulse(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DLightGlow(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    return new EEE2DLightGlow(inUnit, inEffect, inKeepsUnit);
}

static EEEffect* EEMakeUnit2DLightning(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    return new EEE2DLightning(inUnit, inEffect);
}

static EEEffect* EEMakeUnit2DCircularMarchingIcons(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                                   long inTagPoint, long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DCircularMarchingIcons(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DSquareMarchingIcons(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                                 long inTagPoint, long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DSquareMarchingIcons(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DIcon(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                  long inGoalIndex, long& ioResult)
{
    return new EEE3DIcon(inUnit, inEffect, 0, 2);
}

static EEEffect* EEMakeUnit3DBlastWave(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DBlastWave(inUnit, inEffect, 0x18);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DNuclearExplosion(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                              long inTagPoint, long inGoalIndex, long& ioResult)
{
    return new EEE3DNuclearExplosion(inUnit, inEffect);
}

static EEEffect* EEMakeUnit3DAdditivePass(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                          long inTagPoint, long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DAdditivePass(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DHurricane(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DHurricane(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DDisease(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                     long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DDisease(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DDestructionSmoke(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                              long inTagPoint, long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DDestructionSmoke(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DFarm(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                  long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DFarm(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DPulseWave(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                       long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DPulseWave(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit2DParticle(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                      long inGoalIndex, long& ioResult)
{
    return EEE2DParticle::Create(inUnit, inEffect);
}

static EEEffect* EEMakeUnit3DDamageSmoke(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DDamageSmoke(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DSmokeGenerator(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                            long inTagPoint, long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DSmokeGenerator(inUnit, inEffect, 0x2b);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DCommandConfirmation(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                                 long inTagPoint, long inGoalIndex, long& ioResult)
{
    return new EEE3DCommandConfirmation(inUnit, inEffect, inGoalIndex, 0x41);
}

static EEEffect* EEMakeUnit3DTeleport(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                      long inGoalIndex, long& ioResult)
{
    return new EEE3DTeleport(inUnit, inEffect, 0x3f);
}

static EEEffect* EEMakeUnitDamagedEffect(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    return new EEEDamagedEffect(inUnit, inEffect);
}

static EEEffect* EEMakeUnit3DMultiEffect(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                         long inGoalIndex, long& ioResult)
{
    EEEffect* theEffect = new EEE3DMultiEffect(inUnit, inEffect, 0x3b);
    theEffect->mIsSaved = false;
    return theEffect;
}

static EEEffect* EEMakeUnit3DParticleEmitter(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit,
                                             long inTagPoint, long inGoalIndex, long& ioResult)
{
    return new EEE3DParticleEmitter(inUnit, inEffect, 0x3a, inTagPoint);
}

static EEEffect* EEMakeUnit3DVirus(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                   long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DVirus(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DShield(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                    long inGoalIndex, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DShield(inUnit, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeUnit3DTimeWarp(EEUnit* inUnit, EEGraphicEffect* inEffect, bool inKeepsUnit, long inTagPoint,
                                      long inGoalIndex, long& ioResult)
{
    return new EEE3DTimeWarp(inUnit, inEffect, 0x44);
}

// FUNCTION: EXE 0x50562c
// Creates, sets up and registers the effect of the graphic effect's kind on a unit (kinds that need a living unit
// return 10 without one); returns 10 for other kinds, else SetUp's result (added even when SetUp fails)
// DEVIATION (AoC as a mod): one text, in both games (Empire Earth.exe 0x4fae07)
long EEEffectManager::CreateUnitEffect(EEUnit* inUnit, EEGraphicEffect* inEffect, EEEffectHandle* outHandle, bool inKeepsUnit,
                                       long inTagPoint, long inGoalIndex)
{
    EEEffect* theEffect = NULL;
    long theResult = 0;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
        // game's own, as this switch made them; a kind with none gives 10, as the switch's default)
        EEUnitEffectFunction theFunction = gUnitEffectClasses.Find(inEffect->mKind);
        if (theFunction != NULL)
            theEffect = theFunction(inUnit, inEffect, inKeepsUnit, inTagPoint, inGoalIndex, theResult);
        else
            theResult = 10;
        if (theEffect && theResult == 0) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// SYNTHETIC: EXE 0x505dff
// (EEE2DImpactBlood's scalar deleting destructor, emitted with its vtable)

// DEVIATION (AoC as a mod): the game's own effects of CreateEffectBetweenUnits' kinds, as its switch made them
static EEEffect* EEMakeBetweenUnits2DSmokeMuzzleBlast(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect,
                                                      long& ioResult)
{
    if (inFrom && inFrom->mComplexUnit && inTo && inTo->mComplexUnit)
        return new EEE2DSmokeMuzzleBlast(inFrom, inTo, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeBetweenUnits2DWinterBreath(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect,
                                                  long& ioResult)
{
    if (inFrom && inFrom->mComplexUnit)
        return new EEE2DWinterBreath(inFrom, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeBetweenUnits3DTracers(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect, long& ioResult)
{
    if (inFrom && inFrom->mComplexUnit && inTo && inTo->mComplexUnit)
        return new EEE3DTracers(inFrom, inTo, inEffect, 0x21);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeBetweenUnits3DShells(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect, long& ioResult)
{
    return new EEE3DShells(inFrom, inTo, inEffect, 0x26);
}

static EEEffect* EEMakeBetweenUnits2DLinearProjectile(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect,
                                                      long& ioResult)
{
    if (inFrom && inFrom->mComplexUnit && inTo && inTo->mComplexUnit)
        return new EEE2DLinearProjectile(inFrom, inTo, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakeBetweenUnits3DTracerBeam(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect,
                                                long& ioResult)
{
    if (inFrom && inFrom->mComplexUnit && inTo && inTo->mComplexUnit)
        return new EEE3DTracerBeam(inFrom, inTo, inEffect, 0x40);
    ioResult = 10;
    return NULL;
}

// FUNCTION: EXE 0x505e21
// Creates, sets up and registers a two-unit effect (muzzle blast, winter breath, tracers, shells, projectile,
// tracer beam); returns 10 for other kinds or missing units, else SetUp's result
long EEEffectManager::CreateEffectBetweenUnits(EEUnit* inFrom, EEUnit* inTo, EEGraphicEffect* inEffect,
                                               EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
        // game's own, as this switch made them; a kind with none gives 10, as the switch's default)
        EEBetweenUnitsEffectFunction theFunction = gBetweenUnitsEffectClasses.Find(inEffect->mKind);
        if (theFunction != NULL)
            theEffect = theFunction(inFrom, inTo, inEffect, theResult);
        else
            theResult = 10;
        if (theEffect && theResult == 0) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// SYNTHETIC: EXE 0x506016
// (EEE3DShells's scalar deleting destructor, emitted with its vtable)

// DEVIATION (AoC as a mod): the game's own effects of CreateEffect's kinds, as its switch made them
static EEEffect* EEMakePoint2DSmokeMuzzleBlast(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                               long inUnknown, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DSmokeMuzzleBlast(inUnit, inLocation, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakePoint2DLinearProjectile(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                               long inUnknown, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE2DLinearProjectile(inUnit, inLocation, inEffect);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakePoint3DTracerBeam(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                         long inUnknown, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DTracerBeam(inUnit, inLocation, inEffect, 0x40);
    ioResult = 10;
    return NULL;
}

static EEEffect* EEMakePoint3DCommandConfirmation(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                                  long inUnknown, long& ioResult)
{
    return new EEE3DCommandConfirmation(inUnit, inLocation, inEffect, inUnknown, 0x41);
}

static EEEffect* EEMakePoint3DPulseCannonBall(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                              long inUnknown, long& ioResult)
{
    if (inUnit && inUnit->mComplexUnit)
        return new EEE3DPulseCannonBall(inUnit, inLocation, inEffect, 0x43, true);
    ioResult = 10;
    return NULL;
}

// FUNCTION: EXE 0x506038
// Creates, sets up and registers a unit-to-point effect (muzzle blast, projectile, tracer beam,
// command confirmation, pulse cannon ball); returns 10 for other kinds or a missing unit, else SetUp's result
// DEVIATION (AoC as a mod): one text, in both games (Empire Earth.exe 0x4fb6d4)
// DEVIATION (Age of AI, 2026-12-05): opened for override: a mod sees or replaces a unit-to-point effect as it is
// made (Age of AI: notes the command confirmation effect of a click, to show its own circles per transport instead)
EE_OVERRIDABLE(simulation)
long EEEffectManager::CreateEffect(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect,
                                   EEEffectHandle* outHandle, long inUnknown)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
        // game's own, as this switch made them; a kind with none gives 10, as the switch's default)
        EEPointEffectFunction theFunction = gPointEffectClasses.Find(inEffect->mKind);
        if (theFunction != NULL)
            theEffect = theFunction(inUnit, inLocation, inEffect, inUnknown, theResult);
        else
            theResult = 10;
        if (theEffect && theResult == 0) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// DEVIATION (AoC as a mod): the game's own effects of CreatePlacedEffect's kinds, as its switch made them
static EEEffect* EEMakePlaced3DIcon(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DIcon(0, inEffect, &inLocation, 2);
}

static EEEffect* EEMakePlaced2DImpact(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DImpact(inLocation, inEffect, 6);
}

static EEEffect* EEMakePlaced2DLightning(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DLightning(inLocation, inEffect);
}

static EEEffect* EEMakePlaced2DSmokePlume(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DSmokePlume(inLocation, inEffect, 0xb);
}

static EEEffect* EEMakePlaced2DShockwave(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DShockwave(inLocation, inEffect);
}

static EEEffect* EEMakePlaced3DBlastWave(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DBlastWave(inLocation, inEffect, 0x18);
}

static EEEffect* EEMakePlaced3DWaterSplash(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DWaterSplash(inLocation, inEffect);
}

static EEEffect* EEMakePlaced3DVolcano(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DVolcano(inLocation, inEffect);
}

static EEEffect* EEMakePlaced2DWaterRipple(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DWaterRipple(inLocation, inEffect);
}

static EEEffect* EEMakePlaced3DSmokeGenerator(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DSmokeGenerator(inLocation, inEffect, 0x2b);
}

static EEEffect* EEMakePlaced2DParticle(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return EEE2DParticle::Create(inLocation, inEffect);
}

static EEEffect* EEMakePlaced2DVortex(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE2DVortex(inLocation, inEffect);
}

static EEEffect* EEMakePlaced3DParticle(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return EEE3DParticle::Create(inLocation, inEffect);
}

static EEEffect* EEMakePlaced3DParticleEmitter(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DParticleEmitter(inLocation, inEffect, 0x3a);
}

static EEEffect* EEMakePlaced3DMultiEffect(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    EEEffect* theEffect = new EEE3DMultiEffect(inLocation, inEffect, 0x3b);
    theEffect->mIsSaved = false;
    return theEffect;
}

static EEEffect* EEMakePlaced3DGoal(GE3DPoint& inLocation, EEGraphicEffect* inEffect)
{
    return new EEE3DGoal(0, inEffect, &inLocation);
}

// FUNCTION: EXE 0x5061e9
// Creates, sets up and registers an effect of the graphic effect's kind at a map point; returns 10 for kinds
// without a point version, else SetUp's result
// DEVIATION (AoC as a mod): one text, in both games (Empire Earth.exe 0x4fb842)
long EEEffectManager::CreatePlacedEffect(GE3DPoint& inLocation, EEGraphicEffect* inEffect, EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
        // game's own, as this switch made them; a kind with none gives 10, as the switch's default)
        EEPlacedEffectFunction theFunction = gPlacedEffectClasses.Find(inEffect->mKind);
        if (theFunction != NULL)
            theEffect = theFunction(inLocation, inEffect);
        else
            theResult = 10;
        if (theEffect) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// DEVIATION (AoC as a mod): the game's own effects of CreateTransformationEffect's kinds, as its switch made them
static EEEffect* EEMakeTransformation2DWaterRipple(const GETransformation& inTransformation, EEGraphicEffect* inEffect)
{
    return new EEE2DWaterRipple(inTransformation, inEffect);
}

// FUNCTION: EXE 0x5064e6
// Creates, sets up and registers a water ripple at a transformation; returns 10 for other
// kinds, else SetUp's result
// DEVIATION (AoC as a mod): one text, in both games (Empire Earth.exe 0x4fbb11)
long EEEffectManager::CreateTransformationEffect(const GETransformation& inTransformation, EEGraphicEffect* inEffect,
                                                 EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
        // game's own, as this switch made them; a kind with none gives 10, as the switch's default)
        EETransformationEffectFunction theFunction = gTransformationEffectClasses.Find(inEffect->mKind);
        if (theFunction != NULL)
            theEffect = theFunction(inTransformation, inEffect);
        else
            theResult = 10;
        if (theEffect) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x506596
// Creates, sets up and registers a particle, particle emitter or multi-effect along a line; returns 10 for other
// kinds, else SetUp's result
long EEEffectManager::CreateLineEffect(GE3DLine& inLine, EEGraphicEffect* inEffect, EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        switch (inEffect->mKind) {
        case kEffect2DVelocityParticle:
            theEffect = new EEE2DVelocityParticle(inLine, inEffect);
            break;
        case kEffect2DParticle:
            theEffect = EEE2DParticle::Create(inLine, inEffect);
            break;
        case kEffect3DParticle:
            theEffect = EEE3DParticle::Create(inLine, inEffect);
            break;
        case kEffect3DParticleEmitter:
            theEffect = new EEE3DParticleEmitter(inLine, inEffect, 0x3a);
            break;
        case kEffect3DMultiEffect:
            theEffect = new EEE3DMultiEffect(inLine, inEffect, 0x3b);
            theEffect->mIsSaved = false;
            break;
        default:
            theResult = 10;
            break;
        }
        if (theEffect) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x50667c
// Creates, sets up and registers an earthquake, 3D projectile or marching line between two points; other kinds
// create nothing and return 0
long EEEffectManager::CreateEffectBetween(GE3DPoint& inFrom, GE3DPoint& inTo, EEGraphicEffect* inEffect,
                                          EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        switch (inEffect->mKind) {
        case kEffect3DEarthquake:
            theEffect = new EEE3DEarthquake(inFrom, inTo, inEffect);
            break;
        case kEffect3DLinearProjectile:
            theEffect = new EEE3DLinearProjectile(inFrom, inTo, inEffect);
            break;
        case kEffect3DMarchingLine:
            theEffect = new EEE3DMarchingLine(inFrom, inTo, inEffect);
            break;
        default:
            break;
        }
        if (theEffect) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x50673e
// Creates, sets up and registers rain or snow over a set of tiles; other kinds create nothing and return 0
long EEEffectManager::CreateWeatherEffect(const std::vector<EETileCoordinate>& inTiles, EEGraphicEffect* inEffect,
                                          EEEffectHandle* outHandle)
{
    long theResult = 0;
    EEEffect* theEffect = NULL;
    if (inEffect->mDetailLevel <= gEffectDetail) {
        switch (inEffect->mKind) {
        case kEffect3DRain:
            theEffect = new EEE3DRain(inTiles, inEffect);
            break;
        case kEffect3DSnow:
            theEffect = new EEE3DSnow(inTiles, inEffect);
            break;
        default:
            break;
        }
        if (theEffect) {
            theResult = theEffect->SetUp();
            this->AddEffect(theEffect, true);
            if (outHandle)
                *outHandle = theEffect->mHandle;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x5067ce
// Destroys every queued effect that still exists and unqueues it; handles of effects already gone stay queued;
// returns 3 or 9 for the last handle looked at (9: no handle)
long EEEffectManager::DestroyQueued()
{
    long theResult = 0;
    std::vector<unsigned long>::iterator it = this->mDestroyedHandles.begin();
    while (it != this->mDestroyedHandles.end()) {
        theResult = 9;
        if (*it != kNoEffectHandle.mValue) {
            theResult = 3;
            std::map<unsigned long, EEEffect*>::iterator theFound = this->mEffectsByHandle.find(*it);
            if (theFound != this->mEffectsByHandle.end()) {
                theFound->second->Release();
                this->RemoveEffect(theFound->second);
                this->mEffectsByHandle.erase(theFound);
                it = this->mDestroyedHandles.erase(it);
                continue;
            }
        }
        it++;
    }
    return theResult;
}

// FUNCTION: EXE 0x506852
// Returns the effect with the given handle, or null
EEEffect* EEEffectManager::GetEffect(EEEffectHandle inHandle)
{
    EEEffect* theEffect = NULL;
    if (inHandle != kNoEffectHandle) {
        std::map<unsigned long, EEEffect*>::iterator it = this->mEffectsByHandle.find(inHandle.mValue);
        if (it != this->mEffectsByHandle.end())
            theEffect = it->second;
    }
    return theEffect;
}

// FUNCTION: EXE 0x506889
// Unlinks and releases every effect and empties the handle index
void EEEffectManager::ClearEffects()
{
    std::map<unsigned long, EEEffect*>::iterator it = this->mEffectsByHandle.begin();
    while (it != this->mEffectsByHandle.end()) {
        it->second->Release();
        this->RemoveEffect(it->second);
        it = this->mEffectsByHandle.erase(it);
    }
}

// FUNCTION: EXE 0x5068c6
// Queues an effect for destruction at the next update; returns 0
long EEEffectManager::DestroyEffect(EEEffectHandle inHandle)
{
    this->mDestroyedHandles.push_back(inHandle.mValue);
    return 0;
}

// FUNCTION: EXE 0x5068d8
// After a load, repairs every effect's pointers, dropping effects whose unit is gone or that are above the
// detail setting, then the goal markers'; returns the first other error
long EEEffectManager::RepairPointers(unsigned long inFirst, unsigned long inSecond)
{
    std::map<unsigned long, EEEffect*>::iterator it;
    long theResult = 0;
    for (it = this->mEffectsByHandle.begin(); it != this->mEffectsByHandle.end() && theResult == 0; ) {
        theResult = it->second->RepairPointers();
        if (theResult == 7 || it->second->mGraphicEffect->mDetailLevel > gEffectDetail) {
            it->second->Release();
            this->RemoveEffect(it->second);
            it = this->mEffectsByHandle.erase(it);
            theResult = 0;
        } else
            it++;
    }
    if (theResult == 0)
        theResult = this->mGoals.RepairPointers(inFirst, inSecond);
    return theResult;
}

// DEVIATION (AoC as a mod): the game's own effects of Load's kinds, as its switch made them
static EEEffect* EEMakeSavedDamagedEffect()
{
    return new EEEDamagedEffect();
}

static EEEffect* EEMakeSaved3DParticle()
{
    return EEE3DParticle::Create();
}

static EEEffect* EEMakeSaved3DParticleEmitter()
{
    return new EEE3DParticleEmitter(0x3a);
}

static EEEffect* EEMakeSaved2DParticle()
{
    return EEE2DParticle::Create();
}

static EEEffect* EEMakeSaved3DDestructionSmoke()
{
    return new EEE3DDestructionSmoke();
}

static EEEffect* EEMakeSaved2DVelocityParticle()
{
    return new EEE2DVelocityParticle();
}

static EEEffect* EEMakeSaved3DWaterSplash()
{
    return new EEE3DWaterSplash();
}

static EEEffect* EEMakeSaved3DDamageSmoke()
{
    return new EEE3DDamageSmoke();
}

static EEEffect* EEMakeSaved3DSmokeGenerator()
{
    return new EEE3DSmokeGenerator(0x2b);
}

static EEEffect* EEMakeSaved2DExplosion()
{
    return new EEE2DExplosion();
}

static EEEffect* EEMakeSaved2DSmokePlume()
{
    return new EEE2DSmokePlume(0xb);
}

static EEEffect* EEMakeSaved2DShockwave()
{
    return new EEE2DShockwave();
}

static EEEffect* EEMakeSaved2DFire()
{
    return new EEE2DFire();
}

static EEEffect* EEMakeSaved2DMuzzleFlash()
{
    return new EEE2DMuzzleFlash();
}

static EEEffect* EEMakeSaved2DImpact()
{
    return new EEE2DImpact(6);
}

static EEEffect* EEMakeSaved2DImpactBlood()
{
    return new EEE2DImpactBlood();
}

static EEEffect* EEMakeSaved2DExhaustTrail()
{
    return new EEE2DExhaustTrail();
}

static EEEffect* EEMakeSaved2DPlasmaPulse()
{
    return new EEE2DPlasmaPulse();
}

static EEEffect* EEMakeSaved2DLightGlow()
{
    return new EEE2DLightGlow();
}

static EEEffect* EEMakeSaved2DLightning()
{
    return new EEE2DLightning();
}

static EEEffect* EEMakeSaved2DFireTrail()
{
    return new EEE2DFireTrail();
}

static EEEffect* EEMakeSaved2DSquareMarchingIcons()
{
    return new EEE2DSquareMarchingIcons();
}

static EEEffect* EEMakeSaved2DCircularMarchingIcons()
{
    return new EEE2DCircularMarchingIcons();
}

static EEEffect* EEMakeSaved2DPulseWave()
{
    return new EEE2DPulseWave();
}

static EEEffect* EEMakeSaved2DSmokeMuzzleBlast()
{
    return new EEE2DSmokeMuzzleBlast();
}

static EEEffect* EEMakeSaved2DWinterBreath()
{
    return new EEE2DWinterBreath();
}

static EEEffect* EEMakeSaved2DLinearProjectile()
{
    return new EEE2DLinearProjectile();
}

static EEEffect* EEMakeSaved2DWaterRipple()
{
    return new EEE2DWaterRipple();
}

static EEEffect* EEMakeSaved3DEarthquake()
{
    return new EEE3DEarthquake();
}

static EEEffect* EEMakeSaved3DTracers()
{
    return new EEE3DTracers(0x21);
}

static EEEffect* EEMakeSaved3DVolcano()
{
    return new EEE3DVolcano();
}

static EEEffect* EEMakeSaved3DDisease()
{
    return new EEE3DDisease();
}

static EEEffect* EEMakeSaved3DFarm()
{
    return new EEE3DFarm();
}

static EEEffect* EEMakeSaved3DHurricane()
{
    return new EEE3DHurricane();
}

static EEEffect* EEMakeSaved3DLinearProjectile()
{
    return new EEE3DLinearProjectile();
}

static EEEffect* EEMakeSaved3DRain()
{
    return new EEE3DRain();
}

static EEEffect* EEMakeSaved3DSnow()
{
    return new EEE3DSnow();
}

static EEEffect* EEMakeSaved3DShells()
{
    return new EEE3DShells(0x26);
}

static EEEffect* EEMakeSaved3DAdditivePass()
{
    return new EEE3DAdditivePass();
}

static EEEffect* EEMakeSaved3DNuclearExplosion()
{
    return new EEE3DNuclearExplosion();
}

static EEEffect* EEMakeSaved3DIcon()
{
    return new EEE3DIcon(2);
}

static EEEffect* EEMakeSaved3DMarchingLine()
{
    return new EEE3DMarchingLine();
}

static EEEffect* EEMakeSaved3DGoal()
{
    return new EEE3DGoal();
}

static EEEffect* EEMakeSaved3DTeleport()
{
    return new EEE3DTeleport(0x3f);
}

static EEEffect* EEMakeSaved3DTimeWarp()
{
    return new EEE3DTimeWarp(0x44);
}

static EEEffect* EEMakeSaved3DTracerBeam()
{
    return new EEE3DTracerBeam(0x40);
}

static EEEffect* EEMakeSaved3DPulseCannonBall()
{
    return new EEE3DPulseCannonBall(0x43);
}

static EEEffect* EEMakeSaved3DShield()
{
    return new EEE3DShield();
}

static EEEffect* EEMakeSaved2DVortex()
{
    return new EEE2DVortex();
}

static EEEffect* EEMakeSaved3DBlastWave()
{
    return new EEE3DBlastWave(0x18);
}

static EEEffect* EEMakeSaved3DVirus()
{
    return new EEE3DVirus();
}

// FUNCTION: EXE 0x506978
// Reads the handle counter, then each effect by kind (old saves give handles anew when needed), the goal markers
// and the destruction queue; returns the first read error (unknown kinds are not skipped)
// DEVIATION (AoC as a mod): one text, in both games (Empire Earth.exe 0x4fbf64)
long EEEffectManager::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    long theCount;
    unsigned long theKind;
    unsigned long theLastHandle;
    unsigned long theHandleCount;
    unsigned long theHandle;
    EEEffect* theEffect = NULL;
    long theResult = inFile.Read(sEffectManagerHandle);
    theLastHandle = sEffectManagerHandle;
    if (theResult == kErrorOK) {
        theResult = inFile.Read(theCount);
        if (theResult == kErrorOK) {
            for (long i = 0; i < theCount; i++) {
                if (theResult != kErrorOK)
                    return theResult;
                theResult = inFile.Read(theKind);
                if (theResult != kErrorOK)
                    return theResult;
                // DEVIATION (AoC as a mod): the kind's registered function makes it (EERegisterEffectClasses: the
                // game's own, as this switch made them)
                EESavedEffectFunction theFunction = gSavedEffectClasses.Find(theKind);
                if (theFunction != NULL)
                    theEffect = theFunction();
                if (theEffect) {
                    theResult = theEffect->Load(inMajorVersion, inMinorVersion, inFile);
                    this->AddEffect(theEffect, inMajorVersion == 0 && inMinorVersion <= 0xc8
                                         && (theEffect->mHandle == kNoEffectHandle
                                             || theEffect->mHandle.mValue > theLastHandle));
                }
                theEffect = NULL;
            }
            if (theResult == kErrorOK) {
                theResult = this->mGoals.Load(inMajorVersion, inMinorVersion, inFile);
                if (theResult == kErrorOK) {
                    theResult = inFile.Read(theHandleCount);
                    for (unsigned long j = 0; j < theHandleCount && theResult == kErrorOK; j++) {
                        theResult = inFile.Read(theHandle);
                        if (theResult == kErrorOK && theHandle != kNoEffectHandle.mValue)
                            this->mDestroyedHandles.push_back(theHandle);
                    }
                }
            }
        }
    }
    return theResult;
}

// DEVIATION (AoC as a mod): the game's own effects registered, by kind, for each way the manager makes one, where
// its switches made them (ee/EEEffectManager.h)
void EERegisterEffectClasses()
{
    gUnitEffectClasses.RegisterOwn(4, EEMakeUnit2DExplosion);
    gUnitEffectClasses.RegisterOwn(5, EEMakeUnit2DFire);
    gUnitEffectClasses.RegisterOwn(9, EEMakeUnit2DMuzzleFlash);
    gUnitEffectClasses.RegisterOwn(6, EEMakeUnit2DImpact);
    gUnitEffectClasses.RegisterOwn(7, EEMakeUnit2DImpactBlood);
    gUnitEffectClasses.RegisterOwn(18, EEMakeUnit2DShockwave);
    gUnitEffectClasses.RegisterOwn(3, EEMakeUnit2DExhaustTrail);
    gUnitEffectClasses.RegisterOwn(14, EEMakeUnit2DFireTrail);
    gUnitEffectClasses.RegisterOwn(10, EEMakeUnit2DPlasmaPulse);
    gUnitEffectClasses.RegisterOwn(13, EEMakeUnit2DLightGlow);
    gUnitEffectClasses.RegisterOwn(8, EEMakeUnit2DLightning);
    gUnitEffectClasses.RegisterOwn(16, EEMakeUnit2DCircularMarchingIcons);
    gUnitEffectClasses.RegisterOwn(15, EEMakeUnit2DSquareMarchingIcons);
    gUnitEffectClasses.RegisterOwn(2, EEMakeUnit3DIcon);
    gUnitEffectClasses.RegisterOwn(0x18, EEMakeUnit3DBlastWave);
    gUnitEffectClasses.RegisterOwn(0x28, EEMakeUnit3DNuclearExplosion);
    gUnitEffectClasses.RegisterOwn(0x27, EEMakeUnit3DAdditivePass);
    gUnitEffectClasses.RegisterOwn(0x24, EEMakeUnit3DHurricane);
    gUnitEffectClasses.RegisterOwn(0x23, EEMakeUnit3DDisease);
    gUnitEffectClasses.RegisterOwn(0x1e, EEMakeUnit3DDestructionSmoke);
    gUnitEffectClasses.RegisterOwn(0x29, EEMakeUnit3DFarm);
    gUnitEffectClasses.RegisterOwn(0x2f, EEMakeUnit2DPulseWave);
    gUnitEffectClasses.RegisterOwn(0x2e, EEMakeUnit2DParticle);
    gUnitEffectClasses.RegisterOwn(0x2c, EEMakeUnit3DDamageSmoke);
    gUnitEffectClasses.RegisterOwn(0x2b, EEMakeUnit3DSmokeGenerator);
    gUnitEffectClasses.RegisterOwn(0x41, EEMakeUnit3DCommandConfirmation);
    gUnitEffectClasses.RegisterOwn(0x3f, EEMakeUnit3DTeleport);
    gUnitEffectClasses.RegisterOwn(0x3e, EEMakeUnitDamagedEffect);
    gUnitEffectClasses.RegisterOwn(0x3b, EEMakeUnit3DMultiEffect);
    gUnitEffectClasses.RegisterOwn(0x3a, EEMakeUnit3DParticleEmitter);
    gUnitEffectClasses.RegisterOwn(0x42, EEMakeUnit3DVirus);
    gUnitEffectClasses.RegisterOwn(0x45, EEMakeUnit3DShield);
    gUnitEffectClasses.RegisterOwn(0x44, EEMakeUnit3DTimeWarp);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect2DSmokeMuzzleBlast, EEMakeBetweenUnits2DSmokeMuzzleBlast);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect2DWinterBreath, EEMakeBetweenUnits2DWinterBreath);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect3DTracers, EEMakeBetweenUnits3DTracers);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect3DShells, EEMakeBetweenUnits3DShells);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect2DLinearProjectile, EEMakeBetweenUnits2DLinearProjectile);
    gBetweenUnitsEffectClasses.RegisterOwn(kEffect3DTracerBeam, EEMakeBetweenUnits3DTracerBeam);
    gPointEffectClasses.RegisterOwn(kEffect2DSmokeMuzzleBlast, EEMakePoint2DSmokeMuzzleBlast);
    gPointEffectClasses.RegisterOwn(kEffect2DLinearProjectile, EEMakePoint2DLinearProjectile);
    gPointEffectClasses.RegisterOwn(kEffect3DTracerBeam, EEMakePoint3DTracerBeam);
    gPointEffectClasses.RegisterOwn(kEffect3DCommandConfirmation, EEMakePoint3DCommandConfirmation);
    gPointEffectClasses.RegisterOwn(kEffect3DPulseCannonBall, EEMakePoint3DPulseCannonBall);
    gPlacedEffectClasses.RegisterOwn(2, EEMakePlaced3DIcon);
    gPlacedEffectClasses.RegisterOwn(6, EEMakePlaced2DImpact);
    gPlacedEffectClasses.RegisterOwn(8, EEMakePlaced2DLightning);
    gPlacedEffectClasses.RegisterOwn(0xb, EEMakePlaced2DSmokePlume);
    gPlacedEffectClasses.RegisterOwn(0x12, EEMakePlaced2DShockwave);
    gPlacedEffectClasses.RegisterOwn(0x18, EEMakePlaced3DBlastWave);
    gPlacedEffectClasses.RegisterOwn(0x1b, EEMakePlaced3DWaterSplash);
    gPlacedEffectClasses.RegisterOwn(0x20, EEMakePlaced3DVolcano);
    gPlacedEffectClasses.RegisterOwn(0x22, EEMakePlaced2DWaterRipple);
    gPlacedEffectClasses.RegisterOwn(0x2b, EEMakePlaced3DSmokeGenerator);
    gPlacedEffectClasses.RegisterOwn(0x2e, EEMakePlaced2DParticle);
    gPlacedEffectClasses.RegisterOwn(0x31, EEMakePlaced2DVortex);
    gPlacedEffectClasses.RegisterOwn(0x39, EEMakePlaced3DParticle);
    gPlacedEffectClasses.RegisterOwn(0x3a, EEMakePlaced3DParticleEmitter);
    gPlacedEffectClasses.RegisterOwn(0x3b, EEMakePlaced3DMultiEffect);
    gPlacedEffectClasses.RegisterOwn(0x3c, EEMakePlaced3DGoal);
    gTransformationEffectClasses.RegisterOwn(kEffect2DWaterRipple, EEMakeTransformation2DWaterRipple);
    gSavedEffectClasses.RegisterOwn(kEffectDamaged, EEMakeSavedDamagedEffect);
    gSavedEffectClasses.RegisterOwn(kEffect3DParticle, EEMakeSaved3DParticle);
    gSavedEffectClasses.RegisterOwn(kEffect3DParticleEmitter, EEMakeSaved3DParticleEmitter);
    gSavedEffectClasses.RegisterOwn(kEffect2DParticle, EEMakeSaved2DParticle);
    gSavedEffectClasses.RegisterOwn(kEffect3DDestructionSmoke, EEMakeSaved3DDestructionSmoke);
    gSavedEffectClasses.RegisterOwn(kEffect2DVelocityParticle, EEMakeSaved2DVelocityParticle);
    gSavedEffectClasses.RegisterOwn(kEffect3DWaterSplash, EEMakeSaved3DWaterSplash);
    gSavedEffectClasses.RegisterOwn(kEffect3DDamageSmoke, EEMakeSaved3DDamageSmoke);
    gSavedEffectClasses.RegisterOwn(kEffect3DSmokeGenerator, EEMakeSaved3DSmokeGenerator);
    gSavedEffectClasses.RegisterOwn(kEffect2DExplosion, EEMakeSaved2DExplosion);
    gSavedEffectClasses.RegisterOwn(kEffect2DSmokePlume, EEMakeSaved2DSmokePlume);
    gSavedEffectClasses.RegisterOwn(kEffect2DShockwave, EEMakeSaved2DShockwave);
    gSavedEffectClasses.RegisterOwn(kEffect2DFire, EEMakeSaved2DFire);
    gSavedEffectClasses.RegisterOwn(kEffect2DMuzzleFlash, EEMakeSaved2DMuzzleFlash);
    gSavedEffectClasses.RegisterOwn(kEffect2DImpact, EEMakeSaved2DImpact);
    gSavedEffectClasses.RegisterOwn(kEffect2DImpactBlood, EEMakeSaved2DImpactBlood);
    gSavedEffectClasses.RegisterOwn(kEffect2DExhaustTrail, EEMakeSaved2DExhaustTrail);
    gSavedEffectClasses.RegisterOwn(kEffect2DPlasmaPulse, EEMakeSaved2DPlasmaPulse);
    gSavedEffectClasses.RegisterOwn(kEffect2DLightGlow, EEMakeSaved2DLightGlow);
    gSavedEffectClasses.RegisterOwn(kEffect2DLightning, EEMakeSaved2DLightning);
    gSavedEffectClasses.RegisterOwn(kEffect2DFireTrail, EEMakeSaved2DFireTrail);
    gSavedEffectClasses.RegisterOwn(kEffect2DSquareMarchingIcons, EEMakeSaved2DSquareMarchingIcons);
    gSavedEffectClasses.RegisterOwn(kEffect2DCircularMarchingIcons, EEMakeSaved2DCircularMarchingIcons);
    gSavedEffectClasses.RegisterOwn(kEffect2DPulseWave, EEMakeSaved2DPulseWave);
    gSavedEffectClasses.RegisterOwn(kEffect2DSmokeMuzzleBlast, EEMakeSaved2DSmokeMuzzleBlast);
    gSavedEffectClasses.RegisterOwn(kEffect2DWinterBreath, EEMakeSaved2DWinterBreath);
    gSavedEffectClasses.RegisterOwn(kEffect2DLinearProjectile, EEMakeSaved2DLinearProjectile);
    gSavedEffectClasses.RegisterOwn(kEffect2DWaterRipple, EEMakeSaved2DWaterRipple);
    gSavedEffectClasses.RegisterOwn(kEffect3DEarthquake, EEMakeSaved3DEarthquake);
    gSavedEffectClasses.RegisterOwn(kEffect3DTracers, EEMakeSaved3DTracers);
    gSavedEffectClasses.RegisterOwn(kEffect3DVolcano, EEMakeSaved3DVolcano);
    gSavedEffectClasses.RegisterOwn(kEffect3DDisease, EEMakeSaved3DDisease);
    gSavedEffectClasses.RegisterOwn(kEffect3DFarm, EEMakeSaved3DFarm);
    gSavedEffectClasses.RegisterOwn(kEffect3DHurricane, EEMakeSaved3DHurricane);
    gSavedEffectClasses.RegisterOwn(kEffect3DLinearProjectile, EEMakeSaved3DLinearProjectile);
    gSavedEffectClasses.RegisterOwn(kEffect3DRain, EEMakeSaved3DRain);
    gSavedEffectClasses.RegisterOwn(kEffect3DSnow, EEMakeSaved3DSnow);
    gSavedEffectClasses.RegisterOwn(kEffect3DShells, EEMakeSaved3DShells);
    gSavedEffectClasses.RegisterOwn(kEffect3DAdditivePass, EEMakeSaved3DAdditivePass);
    gSavedEffectClasses.RegisterOwn(kEffect3DNuclearExplosion, EEMakeSaved3DNuclearExplosion);
    gSavedEffectClasses.RegisterOwn(kEffect3DIcon, EEMakeSaved3DIcon);
    gSavedEffectClasses.RegisterOwn(kEffect3DMarchingLine, EEMakeSaved3DMarchingLine);
    gSavedEffectClasses.RegisterOwn(kEffect3DGoal, EEMakeSaved3DGoal);
    gSavedEffectClasses.RegisterOwn(kEffect3DTeleport, EEMakeSaved3DTeleport);
    gSavedEffectClasses.RegisterOwn(kEffect3DTimeWarp, EEMakeSaved3DTimeWarp);
    gSavedEffectClasses.RegisterOwn(kEffect3DTracerBeam, EEMakeSaved3DTracerBeam);
    gSavedEffectClasses.RegisterOwn(kEffect3DPulseCannonBall, EEMakeSaved3DPulseCannonBall);
    gSavedEffectClasses.RegisterOwn(kEffect3DShield, EEMakeSaved3DShield);
    gSavedEffectClasses.RegisterOwn(kEffect2DVortex, EEMakeSaved2DVortex);
    gSavedEffectClasses.RegisterOwn(kEffect3DBlastWave, EEMakeSaved3DBlastWave);
    gSavedEffectClasses.RegisterOwn(kEffect3DVirus, EEMakeSaved3DVirus);
}

// FUNCTION: EXE 0x5072a8
// Creates an empty velocity particle for loading (EEE2DVelocityParticle's inline default ctor, emitted out of line)

// FUNCTION: EXE 0x5072d0
// Unlinks an effect from the effect list and releases it
void EEEffectManager::RemoveEffect(EEEffect* inEffect)
{
    if (inEffect->mPrevious)
        inEffect->mPrevious->mNext = inEffect->mNext;
    if (inEffect->mNext)
        inEffect->mNext->mPrevious = inEffect->mPrevious;
    if (this->mEffects == inEffect)
        this->mEffects = inEffect->mNext;
    inEffect->Release();
}

// FUNCTION: EXE 0x507305
// Writes the handle counter, the saved effects (kind, then data), and the destruction queue; an effect's write
// error can be overwritten by the next effect's result
long EEEffectManager::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    std::map<unsigned long, EEEffect*>::iterator it;
    unsigned long theHandleCount = 0;
    long theCount = 0;
    unsigned long theKind;
    long theResult = outFile.Write(sEffectManagerHandle);
    if (theResult == 0) {
        for (it = this->mEffectsByHandle.begin(); it != this->mEffectsByHandle.end(); it++)
            if (it->second->mIsSaved)
                theCount++;
        theResult = outFile.Write(theCount);
        if (theResult == 0) {
            for (it = this->mEffectsByHandle.begin(); it != this->mEffectsByHandle.end(); it++) {
                if (!it->second->mIsSaved)
                    continue;
                theKind = it->second->mKind;
                theResult = outFile.Write(theKind);
                if (theResult == 0)
                    theResult = it->second->Save(inMajorVersion, inMinorVersion, outFile);
            }
            if (theResult == 0) {
                theHandleCount = this->mDestroyedHandles.size();
                theResult = outFile.Write(theHandleCount);
                for (unsigned long i = 0; i < theHandleCount && theResult == 0; i++)
                    theResult = outFile.Write(this->mDestroyedHandles[i]);
            }
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x507430
// Moves every effect on the old unit to the new one
void EEEffectManager::ReplaceUnit(EEUnit* inOld, EEUnit* inNew)
{
    for (EEEffect* theEffect = this->mEffects; theEffect; theEffect = theEffect->mNext)
        theEffect->ReplaceUnit(inOld, inNew);
}

// FUNCTION: EXE 0x507450
// Updates the goal markers, destroys the queued effects, then steps every effect, removing those that finish
// (Step returns 7)
EE_OVERRIDABLE(simulation)
void EEEffectManager::Update()
{
    this->mGoals.Update();
    this->DestroyQueued();
    EEEffect* theEffect = this->mEffects;
    while (theEffect) {
        EEEffect* theNext = theEffect->mNext;
        if (theEffect->Step() == 7) {
            EEEffectHandle theHandle = theEffect->mHandle;
            std::map<unsigned long, EEEffect*>::iterator it = this->mEffectsByHandle.find(theHandle.mValue);
            if (it != this->mEffectsByHandle.end())
                this->mEffectsByHandle.erase(it);
            this->RemoveEffect(theEffect);
            theEffect->Release();
        }
        theEffect = theNext;
    }
}

// FUNCTION: EXE 0x5074c9
// Tells every effect that the terrain height changed in a tile rectangle
void EEEffectManager::ElevationChanged(long inLeft, long inTop, long inRight, long inBottom)
{
    EEEffect* theEffect = this->mEffects;
    while (theEffect) {
        EEEffect* theNext = theEffect->mNext;
        theEffect->ElevationChanged(inLeft, inTop, inRight, inBottom);
        theEffect = theNext;
    }
}

// FUNCTION: EXE 0x5074f3
// Destroys a handle index (map<unsigned long, EEEffect*>'s destructor)

// FUNCTION: EXE 0x50751e
// Empties a handle index (map<unsigned long, EEEffect*>::clear)

// FUNCTION: EXE 0x507532
// Erases a range of a handle index (map<unsigned long, EEEffect*>::erase(first, last))

// FUNCTION: EXE 0x5075a3
// Frees a subtree of a handle index (map<unsigned long, EEEffect*>'s _Erase)

// FUNCTION: EXE 0x5075d5
// Steps a handle-index iterator back (map<unsigned long, EEEffect*>::const_iterator::_Dec)
