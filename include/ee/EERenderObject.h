// EERenderObject.h (RECONSTRUCTION from RTTI/vtables/ctors; one header per class; provisional names). Classes:
// EERenderObject.
// Names, argument/return types and member types inferred (signatures from `ret N` and the bodies, ctor
// arguments from their stores, members from layout.py); PLACEHOLDER members cover objects not decoded yet.
// Requires the engine declarations of: -.
#ifndef EE_EERENDEROBJECT_H
#define EE_EERENDEROBJECT_H

#include <set>                          // IsUnitDrawn's std::set
#include "ee/RTSGraphics.h"
#include "ee/EEModData.h"   // DEVIATION (AoC as a mod): EE_DATA, for the variables a native mod reads

class RTSRenderObject;
class GE3DPoint;
class GETransformation;
class EEUnit;
class EETile;
class EEDoppelganger;
class EEGhostUnit;
class EEMap;
class EEPlayer;
class GERectangle;

#ifdef EE_EERENDERLISTS_H
// Presentation-only borrow for WalkVisibleTiles. The caller holds the picker
// lock, owns both sets and consumes the updated frame and count after the walk.
struct EEVisibleWalk {
    EEMap* mMap;
    EEPlayer* mPlayer;
    EERenderFrameInfo& mInfo;
    float& mCount;
    std::set<EEUnit*>& mUnits;
    std::set<EEDoppelganger*>& mDoppelgangers;
    unsigned long mSwayClock;
};
#endif

// free functions of the render units (cdecl; provisional names; types inferred)
void SetWhiteLighting();                    // 0x10f7c8: ambient colour 1, 1, 1 and intensity (the effects' Virtual18)
void GetFogFactor(const GE3DPoint& inLocation, unsigned long inFog, float& outValue);  // 0x11a130
void SetPrelitLighting();                   // 0x10f71c: the effects' lighting set-up (EEE3DLinearProjectile::DrawPass5)
void SetTerrainLighting();                  // 0x10f833: the effects' lighting set-up (EEE3DEarthquake::DrawPass2)
void SetUnitLighting();                     // 0x10fa01: the effects' lighting set-up before a model draw (EEE3DDisease::DrawPass5)
void SetLightingOff();                      // 0x10f6de: lighting set-up (EEROWater::RenderScene)
void SetSceneFog();                         // 0x10f60f: lighting set-up (EEROWater::RenderScene)
void SetCloudLighting();                    // 0x10f772: lighting set-up (EEROTerrain::RenderScene's clouds)
void SetFogOff();                           // 0x10f6c7 (EEROUnits::DrawPlacement)
void SetMapObjectLighting();                // 0x10f8de (EEROUnits::DrawObjectModels)
void RestoreUnitLighting();                 // 0x10fae8 (EEROUnits::DrawObjectModels)
void DimUnitLighting();                     // 0x10fb74 (EEROUnits::DrawObjectModels)


// EEEffect.cpp's batch functions (declared here for the render objects)
class GETexture;
void BeginEffectBatches(GETexture* inTexture);  // 0x102724: starts both effect batches with inTexture
void EndEffectBatches();                    // 0x102f20: drops BeginEffectBatches's references
void FlushEffectBatches();                  // 0x103f64: draws what the batches hold
// the camera plane the fog distance is measured from (0x4e9008; declared in EEEffect.cpp, read by GetFogFactor)
// (provisional name)
class GEQuaternion;
extern long& gHiddenUnitsMode;
extern unsigned char& gShadowQuality;        // 0x5308d4 (DEVIATION: was bool& gDrawGroundShadows, the ground shadows
                                             // are drawn; mShadowQuality)
// DEVIATION: not in the original. Whether the rasterizer draws the sun's shadows in the ground shadows' place
bool EEDrawsSunShadows();

                       // 0x5308c8 (EEUnitPicker::Reset copies it; provisional name; types inferred)

// vtable 0x441378; bases EERenderObject > RTSRenderObject; sizeof ?; ctor ?; ??_G 0x10ae51; dtor 0x10ae6d
class EERenderObject : public RTSRenderObject {
public:
    EERenderObject();                       // inline
    // implicit dtor: ??_G 0x10ae51 and EEROEffects's dtor call ~RTSRenderObject 0x10ae6d (it stores RTSRenderObject's vptr 0x441390)
    void QueueEffects();                    // 0x10bdd2 (EEROEffects::FrameStarting tail-calls it; provisional name)
    void Fn10C036();                        // 0x10c036 (EEROGroundShadows::FrameStarting; provisional name)
    void FillGhostRecords();                // 0x10c952 (FillRenderLists: the ghost units)
    void FillRenderLists();                 // 0x10eabe (EEROGroundShadows::FrameStarting; provisional name)
    void Fn10E8D1();                        // 0x10e8d1 (EEROTerrain::FrameStarting; provisional name)
    // FillRenderLists's per-unit helpers (thiscall, `this` unused; provisional names; types inferred)
    // 0x10b3b3: the unit is drawn this frame (DEVIATION: inViewTest)
    bool IsUnitDrawn(EEUnit* inUnit, EETile* inTile, std::set<EEUnit*>& ioDrawn, bool inViewTest = true);
    void DrawGroundCircle(const GETransformation& inLocation, float inRadius, long inMode);  // 0x10bba4: a ground circle (Art of Conquest's; in both games for the role shows_range_circle)
#ifdef EE_EERENDERLISTS_H
    // Presentation only. The host owns pool lifetime and the ghost's media reference.
    void PrepareRecordPools(bool inUnitsFull, bool inShadowsFull);
    void FillGhostRecord(EEGhostUnit* inGhost, EERenderUnitRecord& outRecord);
    void PrepareFrameTerrain();
    void PickFrameUnits(const GERectangle& inRectangle, EEPlayer* inPlayer);
    EEUnit* PickFrameUnit();
    void WalkVisibleTiles(EEVisibleWalk& ioWalk);
    void FillObject(EEUnit* inUnit, EERenderShadow* outObject, EERenderShadowMap& ioMap, EERenderFrameInfo& ioInfo);
    void FillDoppelgangerObject(EEDoppelganger* inDoppelganger, EERenderShadow* outObject, unsigned long& ioCount,
                  EERenderShadowMap& ioMap, unsigned long inMaximum, long inX, long inY, EERenderFrameInfo& ioInfo);
    void FillUnit(EEUnit* inUnit, EERenderUnit* outUnit, EERenderUnitMap& ioMap, EERenderFrameInfo& ioInfo);
    void FillDoppelgangerUnit(EEDoppelganger* inDoppelganger, EERenderUnit* outUnit, unsigned long& ioCount,
                  EERenderUnitMap& ioMap, unsigned long inMaximum, long inX, long inY, EERenderFrameInfo& ioInfo);
    bool GetUnitOpacity(EEUnit* inUnit, float& outOpacity);  // 0x10f412: the unit's opacity this frame
    void FillShadowCasters(const EERenderFrameInfo& inInfo);  // DEVIATION: not in the original (FillRenderLists)
#endif
};

// the effects' render queues, one map per pass (0x4e9418, EERenderObject.cpp's init chain 0x10ac30; [4] holds the water
// effects: EEROWater::RenderScene) (provisional name); declared where ee/EEEffect.h (the typedef) came first
#ifdef EE_EEEFFECT_H
extern EE_DATA EEEffectQueue gEffectQueues[5];
#endif

#endif

