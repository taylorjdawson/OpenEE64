// Art of Conquest's functions of Empire Earth/Graphics Thread/EERenderObject.cpp (tools/game_switch.py): The render
// lists as Art of Conquest has them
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
#include "lle/GEPolygonArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"

#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderLists.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEMusicManager.h"
#include "ee/EEPhysics.h"
#include "ee/EEMouse.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEWheel.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEUnitGoal.h"
static const float kEERenderObject_F441334 = 0.0f;
static const float kEERenderObject_F441338 = 1600.0f;
static const float kEERenderObject_F44133C = 35.0f;
static const float kEERenderObject_F441340 = 1085.0f;
static const float kEERenderObject_F441348 = 0.8f;
static const float kEERenderObject_F441360 = 0.42553192f;
static const float kEERenderObject_F4413B0 = 0.333333f;
static const float kEERenderObject_F4413B4 = 0.9375f;
static const float kEERenderObject_F4413B8 = 0.5625f;
static const float kEERenderObject_F4413C0 = 1200.0f;
static const float kEERenderObject_F4413C4 = 5.0e-05f;
static const float kEERenderObject_F441344 = 0.017453292f;   // 0x441344 (degrees to radians)
static const float kEERenderObject_F441354 = 0.025f;         // 0x441354
static const float kEERenderObject_F441358 = 0.6f;    // 0x441358 (the second light set's ambient scale)
static const float kEERenderObject_F44135C = 10.0f;   // 0x44135c (its light's z scale)
static const float kEERenderObject_F441364 = 4.0f;    // 0x441364 (the fog band)
static const float kEERenderObject_F441368 = 4.0f;    // 0x441368

// the base unit's globals the functions here use (provisional names)
extern UWideString gU529030;
extern EERenderUnit* gU529044;              // 0x529044 (the picked enemy's render unit)
extern long sL52906C;
extern std::vector<unsigned long> gU4E9230;

// the unit's named consts the functions here use (provisional names)
static const float kEERenderObject_F441350 = 0.35f;   // 0x441350 (the see-through opacity)
static const float kEERenderObject_F44136C = 0.5f;    // 0x44136c

// the space-cliff and cliff-edge texture names (0x4be37c; .data, the literals follow it) (provisional name)
static const char* sCliffTextures[13] = {
    "textures\\spacecliff_1", "textures\\spacecliff_2", "textures\\spacecliff_3", "textures\\spacecliff_4",
    "textures\\spacecliff_5", "textures\\spacecliff_6", "textures\\spacecliff_7", "textures\\spacecliff_8",
    "textures\\cliffedge_1", "textures\\cliffedge_2", "textures\\cliffedge_3", "textures\\cliffedge_4",
    "textures\\cliffedge_5"
};

// the space-cliff textures (0x4e8ef0; loaded once by EEPrepareSpaceCliffTextures, handed to the terrain mesh) (provisional name):
// defined in the base game's unit of this path, in both games
extern EE_DATA std::vector<GETexture*> gU4E8EF0;

// SYNTHETIC: EXE 0x50e899   (wrapper)
// SYNTHETIC: EXE 0x50e8a3   (ctor)
// SYNTHETIC: EXE 0x50e8bb   (registrar)
// SYNTHETIC: EXE 0x50e8c7   (dtor)

void EEPrepareSpaceCliffTextures(GETerrainMesh& inMesh);

// FUNCTION: EXE 0x50e8d1
// Sets up the terrain pass: frame state, space-cliff textures, the visible terrain and its lighting, then
// the camera transform (at most every 100 ms while the camera follows a unit)
void EERenderObject::Fn10E8D1()
{
    static unsigned long sLastTime = TMGetTime();
    GEViewport& theViewport = gRasterizer->GetViewport(gScreenIndex);
    EEMap* theMap = gWorld.mMap;
    unsigned long theNow = TMGetTime();
    unsigned long theElapsed = theNow - sLastTime;
    // DEVIATION: the visible terrain (and with it the rows of units and trees drawn) is remade as well when the mesh's
    // GetPolygonsWanted changed since it was made: a renderer that keeps the terrain says so at its first draw, after
    // the first rows were cut to the point arrays' span, and zoomed far out the units and trees past it went undrawn
    // until the camera next moved
    static bool sMadeWanted = true;
    bool theChanged = !gCameraFollowing || theMap->mTerrainMesh.GetPolygonsWanted() != sMadeWanted;
    if (theChanged) {
        sMadeWanted = theMap->mTerrainMesh.GetPolygonsWanted();
        this->Fn10C036();
        EEPrepareSpaceCliffTextures(theMap->mTerrainMesh);
        theMap->mTerrainMesh.UpdateVisibleTerrain(gWorld.mTransformation, theViewport, 2, 1, 3, gOrthographicView);
        SetTerrainLighting();
        gRasterizer->Light(theMap->mTerrainMesh, gScreenIndex);
    }
    if (theChanged || theElapsed >= 100) {
        gRasterizer->TransformToCamera(theMap->mTerrainMesh, theViewport, theElapsed / 1000.0f, gCameraFollowing,
                                       gOrthographicView);
        sLastTime = theNow;
    }
    gCameraFollowing = true;
}

// SYNTHETIC: EXE 0x50ea27
// The native module can carry RenderScene and GetTilePasses without the legacy visibility pass.
// Both paths prepare the mesh on the graphics thread. EEGraphicsShutdown owns the cache's references.
void EEPrepareSpaceCliffTextures(GETerrainMesh& inMesh)
{
    if (!inMesh.GetIsSpaceMap() || inMesh.NumSpaceCliffTextures() == 13)
        return;
    if (gU4E8EF0.size() == 13) {
        inMesh.SetSpaceCliffTextures(gU4E8EF0);
        return;
    }
    // Missing assets must not cause repeated disk reads every frame. Keep the ordinary ground texture.
    static bool sLoadFailed = false;
    if (sLoadFailed || gTextureManager == NULL)
        return;
    std::vector<GETexture*> theLoaded;
    theLoaded.reserve(13);
    GETextureDescription theDescription;
    theDescription.mPixelDepth = 16;
    theDescription.mNumMipLevelsToDrop = 0;
    theDescription.mSurfaceVolatility = 1;
    theDescription.mFrameFormat = 0;
    theDescription.mIs3DRenderable = false;
    theDescription.mIsTransparencyEnabled = false;
    theDescription.mHasAlpha = true;
    theDescription.mCreateMIPMaps = true;
    for (long i = 0; i < 13; i++) {
        GETexture* theTexture = gTextureManager->LoadTexture(sCliffTextures[i], theDescription);
        if (theTexture == NULL) {
            for (GETexture* thePrevious : theLoaded)
                thePrevious->Dereference();
            sLoadFailed = true;
            return;
        }
        theTexture->SetStageAlphaMode(kStageOpModulate, -1);
        theTexture->SetStageColorMode(kStageOpModulate, -1);
        theTexture->Reference();
        theLoaded.push_back(theTexture);
    }
    gU4E8EF0.swap(theLoaded);
    inMesh.SetSpaceCliffTextures(gU4E8EF0);
}

// FUNCTION: EXE 0x50f412
// Computes a unit's opacity this frame (see-through modes, its own fade, and buildings fading in front of
// the near clipping plane); returns whether it is drawn translucent
bool EERenderObject::GetUnitOpacity(EEUnit* inUnit, float& outOpacity)
{
    EEComplexUnit* theComplexUnit = inUnit->mComplexUnit;
    bool theResult = false;
    outOpacity = 1.0f;
    if (gRenderEnvironment.mShowHiddenUnits == 1) {
        if (inUnit->mUnitClass->mIsObstacle || (inUnit->mHiddenFlags & kHiddenFlagMoved) == kHiddenFlagMoved) {
            // only when the bool Virtual40 returns is set (0x10f452 `test al, al`)
            if (inUnit->UpdateHidden()) {
                theResult = true;
                outOpacity = kEERenderObject_F441350;
            }
        }
    } else if (gRenderEnvironment.mShowHiddenUnits == 2) {
        if (inUnit->mUnitClass->mIsObstacle) {
            theResult = true;
            outOpacity = kEERenderObject_F441350;
        }
    }
    if (theComplexUnit != NULL)
        theResult = Fn23CEE2(theComplexUnit, theResult, outOpacity);
    if (inUnit->mUnitClass->IsLandBuilding() && !gWorld.mInCinematic && !gOrthographicView) {
        GE3DPoint theCenter;
        GE3DPoint theView;
        float theScale;
        unsigned long theFrame;
        GEModel* theModel;
        float theRange = 1.0f / (gViewport.GetRearClippingDistance() - gViewport.GetFrontClippingDistance());
        float theLimit = kEERenderObject_F44136C * theRange;
        if (theComplexUnit != NULL) {
            theModel = inUnit->GetModel()->mModels[theComplexUnit->GetAnimation()];
            theScale = theComplexUnit->mPhysicalModel.GetScale();
            theFrame = theComplexUnit->mPhysicalModel.GetFrame();
            theComplexUnit->mPhysicalModel.GetLocation().Apply(theModel->GetCenterPoint(), theCenter);
        } else {
            GETransformation theLocation;
            theLocation.SetX(inUnit->mTileX + 0.5f);
            theLocation.SetY(inUnit->GetTileY() + 0.5f);
            theLocation.SetZ(gWorld.mMap->mTerrainMesh.GetMeshZ(theLocation.GetX(), theLocation.GetY()));
            theModel = inUnit->GetModel()->mModels[0];
            theFrame = 0;
            theScale = inUnit->mStats->GetScale();
            theLocation.Apply(theModel->GetCenterPoint(), theCenter);
        }
        gViewport.GetCameraInverse().Apply(theCenter, theView);
        float theDepth = (theView.GetY() - theModel->GetBoundingRadius(theFrame) * theScale
                          - gViewport.GetFrontClippingDistance()) * theRange;
        if (theDepth < theLimit) {
            theDepth /= theLimit;
            theResult = true;
            if (theDepth < 0.0f)
                theDepth = 0.0f;
            if (theDepth < outOpacity)
                outOpacity = theDepth;
        }
    }
    return theResult;
}
