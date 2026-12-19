#ifndef EE_AIRCRAFTEFFECTS_H
#define EE_AIRCRAFTEFFECTS_H

class EEEffectManager;
class EEGraphicEffect;
class EEUnit;
class GE3DPoint;

// DEVIATION (Age of AI): only the four impact calls, shared by the two editions.
// The physics model owns the impact tests, animation and any terrain decal.
long EEAirplaneCrashEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect);
long EEAirplaneCrashSplash(EEEffectManager* inManager, GE3DPoint& inPoint, EEGraphicEffect* inEffect);
long EEHelicopterCrashEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect);
long EEHelicopterCrashSplash(EEEffectManager* inManager, GE3DPoint& inPoint, EEGraphicEffect* inEffect);

#endif
