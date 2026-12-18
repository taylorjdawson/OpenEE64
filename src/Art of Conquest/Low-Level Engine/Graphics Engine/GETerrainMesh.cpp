// Art of Conquest's functions of Low-Level Engine/Graphics Engine/GETerrainMesh.cpp (tools/game_switch.py): The
// terrain mesh as Art of Conquest has it: space tiles
#include <windows.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include "lle/LowLevelEngineCore.h"
#include "lle/UString.h"
#include "lle/URandom.h"
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPoint.h"
#include "lle/GE3DLine.h"
#include "lle/GE3DPlane.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/UReferenceCounter.h"
#include "lle/FSFile.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DPolygon.h"
#include "lle/U2DFractal.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GETextureSet.h"
#include "lle/GEViewport.h"
#include "lle/GETerrainMesh.h"

// The eight neighbours of a tile and the shoreline bits a non-water (non-space) neighbour sets (0x10097b98)
// (provisional names).
struct GETMNeighbour {
    long mDX;
    long mDY;
    unsigned long mShoreline;
};

static const GETMNeighbour sNeighbours[8] = {
    { -1, 1, 4 }, { 1, 1, 8 }, { -1, -1, 2 }, { 1, -1, 16 }, { 0, 1, 12 }, { 1, 0, 24 }, { 0, -1, 18 }, { -1, 0, 6 }
};

// Returns how many water materials are drawn this frame
// (an inline member)
unsigned long GETerrainMesh::GetWaterMaterialCount() const
{
    return this->mWaterMaterialList.size();
}

// Returns the water materials drawn this frame
// (an inline member)
std::vector<GETerrainMesh::GETMMaterial>& GETerrainMesh::GetWaterMaterialList()
{
    return this->mWaterMaterialList;
}

static unsigned long sWaterElapsedTime;   // 0x1010fed0
static unsigned long sWaterLastTime;      // 0x1010fed4

// FUNCTION: LLE 0x1002b83f
// Advances the water animation by the whole periods elapsed since the last step and points every water material at
// its new frame
void GETerrainMesh::UpdateWaterAnimation()
{
    unsigned long theFrameCount = this->mWaterAnimationMaterialList.size();
    GETextureSet* theTextureSet = this->mRegisteredTextureSets[this->mGlobalWaterSetID];
    unsigned long theFrames;
    unsigned long i;
    GETexture* theTexture;
    sWaterElapsedTime = TMGetTime() - sWaterLastTime;
    if (!(sWaterElapsedTime >= this->mWaterAnimationPeriod))
        return;
    theFrames = sWaterElapsedTime / this->mWaterAnimationPeriod;
    this->mWaterAnimationFrame = (this->mWaterAnimationFrame + theFrames) % theFrameCount;
    sWaterLastTime += this->mWaterAnimationPeriod * theFrames;
    for (i = 0; i < theFrameCount; i++) {
        theTexture = theTextureSet->GetTexture((this->mWaterAnimationFrame + i) % theFrameCount, 1);
        this->mWaterMaterialList[i].mTexture = theTexture;
        this->mWaterAnimationMaterialList[i].mTexture = theTexture;
    }
}


// FUNCTION: LLE 0x1002bf5c
// Adds a tile's water triangles with a water material: one on the left or right map edge, else two, minus the one cut
// by the top or bottom map edge
void GETerrainMesh::AddWaterPolys(int inX, int inY, GETMQuad& inQuad, GETMPolygon*& ioPolygon, unsigned long inMaterial)
{
    if (this->GetIsRightEdgeTile(inX, inY)) {
        ioPolygon->mVertices[0] = inQuad.mVertices[2];
        ioPolygon->mVertices[1] = inQuad.mVertices[1];
        ioPolygon->mVertices[2] = inQuad.mVertices[3];
        ioPolygon->mUV[0] = inQuad.mUV[2];
        ioPolygon->mUV[1] = inQuad.mUV[1];
        ioPolygon->mUV[2] = inQuad.mUV[3];
        ioPolygon->mAlpha[0] = inQuad.mAlpha[2];
        ioPolygon->mAlpha[1] = inQuad.mAlpha[1];
        ioPolygon->mAlpha[2] = inQuad.mAlpha[3];
        this->mWaterMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
        ioPolygon++;
        this->mVisiblePolyCount++;
    } else if (this->GetIsLeftEdgeTile(inX, inY)) {
        ioPolygon->mVertices[0] = inQuad.mVertices[1];
        ioPolygon->mVertices[1] = inQuad.mVertices[0];
        ioPolygon->mVertices[2] = inQuad.mVertices[3];
        ioPolygon->mUV[0] = inQuad.mUV[1];
        ioPolygon->mUV[1] = inQuad.mUV[0];
        ioPolygon->mUV[2] = inQuad.mUV[3];
        ioPolygon->mAlpha[0] = inQuad.mAlpha[1];
        ioPolygon->mAlpha[1] = inQuad.mAlpha[0];
        ioPolygon->mAlpha[2] = inQuad.mAlpha[3];
        this->mWaterMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
        ioPolygon++;
        this->mVisiblePolyCount++;
    } else {
        if (!this->GetIsTopEdgeTile(inX, inY)) {
            ioPolygon->mVertices[0] = inQuad.mVertices[2];
            ioPolygon->mVertices[1] = inQuad.mVertices[1];
            ioPolygon->mVertices[2] = inQuad.mVertices[0];
            ioPolygon->mUV[0] = inQuad.mUV[2];
            ioPolygon->mUV[1] = inQuad.mUV[1];
            ioPolygon->mUV[2] = inQuad.mUV[0];
            ioPolygon->mAlpha[0] = inQuad.mAlpha[2];
            ioPolygon->mAlpha[1] = inQuad.mAlpha[1];
            ioPolygon->mAlpha[2] = inQuad.mAlpha[0];
            this->mWaterMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
            ioPolygon++;
            this->mVisiblePolyCount++;
        }
        if (this->GetIsBottomEdgeTile(inX, inY))
            return;
        ioPolygon->mVertices[0] = inQuad.mVertices[2];
        ioPolygon->mVertices[1] = inQuad.mVertices[0];
        ioPolygon->mVertices[2] = inQuad.mVertices[3];
        ioPolygon->mUV[0] = inQuad.mUV[2];
        ioPolygon->mUV[1] = inQuad.mUV[0];
        ioPolygon->mUV[2] = inQuad.mUV[3];
        ioPolygon->mAlpha[0] = inQuad.mAlpha[2];
        ioPolygon->mAlpha[1] = inQuad.mAlpha[0];
        ioPolygon->mAlpha[2] = inQuad.mAlpha[3];
        this->mWaterMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
        ioPolygon++;
        this->mVisiblePolyCount++;
    }
}

// (NumSpaceCliffTextures 0x10012996 and SetSpaceCliffTextures 0x100129af: inline members, lle/GETerrainMesh.h)

// Per-cell height jitter of the cliff skirts' lower edge (0x100d9760) (provisional name).
static float sCliffNoise[16][16] = {
    { -0.997f, 0.127f, -0.613f, 0.617f, 0.17f, -0.04f, -0.299f, 0.792f, 0.646f, 0.493f, -0.652f, 0.718f, 0.421f, 0.027f, -0.392f, -0.97f },
    { -0.817f, -0.271f, -0.705f, -0.668f, 0.977f, -0.109f, -0.762f, -0.991f, -0.982f, -0.244f, 0.063f, 0.142f, 0.204f, 0.214f, -0.668f, 0.326f },
    { -0.098f, -0.296f, -0.886f, 0.215f, 0.567f, 0.605f, 0.04f, -0.396f, 0.752f, 0.453f, 0.912f, 0.851f, 0.079f, -0.715f, -0.076f, -0.529f },
    { 0.724f, -0.581f, 0.559f, 0.687f, 0.994f, 0.999f, 0.223f, -0.215f, -0.468f, -0.405f, 0.68f, -0.953f, -0.248f, -0.815f, 0.354f, -0.888f },
    { -0.982f, 0.838f, -0.448f, -0.454f, 0.176f, 0.382f, 0.675f, 0.453f, -0.03f, -0.589f, 0.487f, -0.063f, -0.084f, 0.898f, 0.489f, -0.783f },
    { 0.198f, -0.23f, 0.47f, 0.218f, 0.145f, -0.277f, -0.697f, -0.55f, -0.15f, 0.606f, 0.034f, 0.98f, 0.503f, -0.309f, -0.662f, 0.315f },
    { -0.016f, -0.873f, 0.4f, 0.01f, -0.705f, 0.899f, -0.717f, 0.81f, 0.386f, -0.394f, -0.147f, -0.859f, 0.933f, 0.366f, -0.694f, 0.755f },
    { 0.643f, 0.164f, -0.617f, -0.644f, 0.634f, -0.049f, -0.689f, 0.008f, 0.464f, -0.189f, -0.441f, 0.137f, 0.364f, 0.512f, 0.444f, -0.049f },
    { -0.754f, -0.264f, 0.669f, -0.93f, 0.034f, 0.326f, -0.148f, -0.791f, 0.899f, 0.843f, 0.099f, -0.308f, -0.057f, -0.25f, 0.694f, -0.366f },
    { -0.088f, -0.456f, 0.966f, -0.404f, 0.478f, 0.135f, -0.608f, 0.523f, 0.679f, -0.205f, 0.002f, 0.78f, -0.945f, 0.989f, 0.145f, -0.899f },
    { 0.063f, -0.612f, 0.686f, 0.254f, 0.315f, -0.604f, 0.684f, -0.753f, -0.78f, 0.486f, -0.372f, 0.882f, -0.428f, -0.327f, -0.719f, 0.466f },
    { 0.669f, 0.416f, 0.2f, 0.494f, -0.495f, -0.711f, -0.997f, -0.878f, 0.612f, 0.705f, -0.579f, -0.769f, 0.106f, -0.971f, -0.772f, -0.091f },
    { 0.504f, 0.372f, 0.087f, -0.852f, -0.127f, -0.596f, 0.392f, -0.419f, -0.127f, -0.535f, 0.156f, 0.065f, 0.257f, -0.68f, 0.008f, 0.926f },
    { 0.392f, 0.85f, -0.62f, -0.328f, -0.643f, 0.99f, -0.085f, 0.996f, -0.805f, 0.25f, -0.811f, -0.125f, 0.863f, -0.903f, 0.789f, -0.42f },
    { -0.545f, 0.538f, -0.179f, -0.596f, 0.256f, 0.208f, -0.097f, -0.067f, 0.196f, 0.269f, 0.71f, 0.658f, 0.25f, 0.442f, 0.132f, -0.25f },
    { -0.631f, 0.476f, 0.11f, 0.81f, -0.514f, -0.622f, 0.209f, 0.397f, 0.169f, -0.297f, -0.011f, -0.839f, 0.481f, 0.224f, 0.241f, 0.382f },
};

// FUNCTION: LLE 0x1002b8e8
// Adds a two-triangle cliff wall 8 units deep (noisy lower edge) along a space tile's shoreline, between the end points
// in inOffsets, with visibility linked to those points; nothing on the left or right map edge
// port: theY, theAX are doubles: the original keeps them on the x87 stack, unrounded
void GETerrainMesh::AddCliffPolys(GETMPolygon*& ioPolygon, int inX, int inY, const float* inOffsets,
                                  unsigned long inMaterial)
{
    float theX;
    double theY;
    double theAX;
    float theAY;
    float theBX;
    float theBY;
    long theAPointX;
    long theAPointY;
    long theBPointX;
    long theBPointY;
    float* theAVisibility;
    float* theBVisibility;
    float theZ;
    GETMRenderVertex* theATop;
    GETMRenderVertex* theABottom;
    GETMRenderVertex* theBTop;
    GETMRenderVertex* theBBottom;
    if (inX + inY != this->mLeftEdge && inX + inY != this->mRightEdge) {
        this->mVisiblePolyCount += 2;
        theX = (float)inX;
        theAX = theX + inOffsets[0];
        theY = (float)inY;
        theAY = theY + inOffsets[1];
        theBX = theX + inOffsets[2];
        theBY = theY + inOffsets[3];
        theAPointX = (long)(theAX + 0.5f);
        theAPointY = (long)(theAY + 0.5f);
        theBPointX = (long)(theBX + 0.5f);
        theBPointY = (long)(theBY + 0.5f);
        theAVisibility = &this->mTerrainRenderVertices[theAPointX - this->mVisibleBottomLeftX][theAPointY - this->mVisibleBottomLeftY].mVisibility;
        theBVisibility = &this->mTerrainRenderVertices[theBPointX - this->mVisibleBottomLeftX][theBPointY - this->mVisibleBottomLeftY].mVisibility;
        theZ = this->GetZ(theAPointX, theAPointY) - 0.02f;
        GE3DPoint thePoint(theAX, theAY, theZ);
        this->mCliffWorldPoints.push_back(thePoint);
        theATop = new GETMRenderVertex;
        theATop->mVisibility = -1.0f;
        theATop->mLinkedVisibility = theAVisibility;
        theATop->mClipFlags = 0x3f;
        this->mCliffRenderVertices.push_back(theATop);
        thePoint.SetZ(theZ - 8.0f + sCliffNoise[theAPointX % 16][theAPointY % 16] * 0.5f);
        this->mCliffWorldPoints.push_back(thePoint);
        theABottom = new GETMRenderVertex;
        theABottom->mVisibility = -1.0f;
        theABottom->mLinkedVisibility = theAVisibility;
        theABottom->mClipFlags = 0x3f;
        this->mCliffRenderVertices.push_back(theABottom);
        if (this->GetIsValidPoint(theBPointX, theBPointY))
            theZ = this->GetZ(theBPointX, theBPointY) - 0.05f;
        thePoint.SetX(theBX);
        thePoint.SetY(theBY);
        thePoint.SetZ(theZ);
        this->mCliffWorldPoints.push_back(thePoint);
        theBTop = new GETMRenderVertex;
        theBTop->mVisibility = -1.0f;
        theBTop->mLinkedVisibility = theBVisibility;
        theBTop->mClipFlags = 0x3f;
        this->mCliffRenderVertices.push_back(theBTop);
        thePoint.SetZ(theZ - 8.0f + sCliffNoise[theBPointX % 16][theBPointY % 16] * 0.5f);
        this->mCliffWorldPoints.push_back(thePoint);
        theBBottom = new GETMRenderVertex;
        theBBottom->mVisibility = -1.0f;
        theBBottom->mLinkedVisibility = theBVisibility;
        theBBottom->mClipFlags = 0x3f;
        this->mCliffRenderVertices.push_back(theBBottom);
        ioPolygon->mVertices[0] = theATop;
        ioPolygon->mVertices[1] = theBTop;
        ioPolygon->mVertices[2] = theABottom;
        ioPolygon->mUV[0] = GETextureCoordinate(0.0f, 0.0f);
        ioPolygon->mUV[1] = GETextureCoordinate(1.0f, 0.0f);
        ioPolygon->mUV[2] = GETextureCoordinate(0.0f, 1.0f);
        ioPolygon->mAlpha[0] = 1.0f;
        ioPolygon->mAlpha[1] = 1.0f;
        ioPolygon->mAlpha[2] = 1.0f;
        this->mTerrainMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
        ioPolygon++;
        ioPolygon->mVertices[0] = theABottom;
        ioPolygon->mVertices[1] = theBTop;
        ioPolygon->mVertices[2] = theBBottom;
        ioPolygon->mUV[0] = GETextureCoordinate(0.0f, 1.0f);
        ioPolygon->mUV[1] = GETextureCoordinate(1.0f, 0.0f);
        ioPolygon->mUV[2] = GETextureCoordinate(1.0f, 1.0f);
        ioPolygon->mAlpha[0] = 1.0f;
        ioPolygon->mAlpha[1] = 1.0f;
        ioPolygon->mAlpha[2] = 1.0f;
        this->mTerrainMaterialList[inMaterial].mPolygons.push_back(ioPolygon);
        ioPolygon++;
    }
}

// The map-edge strips UpdateVisibleTerrain found visible this frame ([0] first, [1] last tile) and whether each
// edge was seen at all (0x1010fdd8.., 0x1010fed8..) (provisional names).
// The four arrays' init chains (0x1002c1b0..0x1002c264; U2DPoint's ctor zero-fills, its empty dtor leaves a bare
// atexit stub):
// SYNTHETIC: LLE 0x1002c1b0
// SYNTHETIC: LLE 0x1002c1ba
// SYNTHETIC: LLE 0x1002c1d0
// SYNTHETIC: LLE 0x1002c1dc
// SYNTHETIC: LLE 0x1002c1dd
// SYNTHETIC: LLE 0x1002c1e7
// SYNTHETIC: LLE 0x1002c1fd
// SYNTHETIC: LLE 0x1002c209
// SYNTHETIC: LLE 0x1002c20a
// SYNTHETIC: LLE 0x1002c214
// SYNTHETIC: LLE 0x1002c22a
// SYNTHETIC: LLE 0x1002c236
// SYNTHETIC: LLE 0x1002c237
// SYNTHETIC: LLE 0x1002c241
// SYNTHETIC: LLE 0x1002c257
// SYNTHETIC: LLE 0x1002c263
static U2DPoint<long> sFrontEdge[2];
static U2DPoint<long> sBackEdge[2];
static U2DPoint<long> sLeftEdge[2];
static U2DPoint<long> sRightEdge[2];
static bool sHasFrontEdge;
static bool sHasBackEdge;
static bool sHasLeftEdge;
static bool sHasRightEdge;

// A space tile's shoreline drawing, per shoreline code (0x10097bf8): the cliff material offset, the shore texture's
// corner UVs, the cliff orientation and the cliff end points (provisional names).
struct GETMShoreline {
    long mMaterialOffset;
    float mUV[4][2];
    long mCliffType;
    float mCliffOffsets[4];
};

static const GETMShoreline sShorelines[16] = {
    { 0, { { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { 0, { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } }, 5, { 0.4f, 0.0f, 0.0f, 0.4f } },
    { 0, { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } }, 3, { 0.0f, 0.6f, 0.4f, 1.0f } },
    { 1, { { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f } }, 2, { 0.4f, 0.0f, 0.4f, 1.0f } },
    { 0, { { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f } }, 4, { 0.6f, 1.0f, 1.0f, 0.6f } },
    { 3, { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } }, 2, { 0.0f, 0.4f, 0.4f, 0.0f } },
    { 1, { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } }, 1, { 0.0f, 0.5f, 1.0f, 0.6f } },
    { 2, { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } }, 4, { 0.4f, 0.0f, 1.0f, 0.6f } },
    { 0, { { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { 1, { { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { 3, { { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f } }, 1, { 0.0f, 0.6f, 0.4f, 1.0f } },
    { 2, { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } }, 6, { 1.0f, 0.4f, 0.4f, 1.0f } },
    { 1, { { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { 2, { { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { 2, { { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f } }, 3, { 0.0f, 0.6f, 0.6f, 0.0f } },
    { 4, { { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 0, { 0.0f, 0.0f, 0.0f, 0.0f } }
};

// The four tiles around a map point (0x10097f78) and, per tile, the three tiles beyond it (0x10097f98)
// (provisional names).
static const long sCornerTiles[4][2] = { { 0, 0 }, { -1, 0 }, { -1, -1 }, { 0, -1 } };
static const long sCornerNeighbours[4][3][2] = {
    { { 0, 1 }, { 1, 1 }, { 1, 0 } },
    { { 0, 1 }, { -1, 1 }, { -1, 0 } },
    { { 0, -1 }, { -1, -1 }, { -1, 0 } },
    { { 0, -1 }, { 1, -1 }, { 1, 0 } }
};

// One texture layer of a tile in UpdateVisibleTerrain (GetTilePasses) (provisional name).
struct GETMTileLayer {
    bool mIsUsed;
    unsigned long mTextureSetID;
    GETexture* mTexture;
};

// DEVIATION: not in the original. The textures a tile is drawn with, Art of Conquest's rule that stood in
// UpdateVisibleTerrain (which calls it): the sets of the four tiles round the tile's point, each the whole texture on
// the tile (its coordinates turned as Empire Earth's when gAoCTerrainAsEmpireEarth), the lowest opaque and each other
// over it with the corners that have it; on a space map a layer beside a space shoreline is the shoreline's ground
// (space cliff texture 12). A space tile itself has none (its shoreline and cliffs: GetTileFaces). Returns the passes
// in the layers' order
unsigned long GETerrainMesh::GetTilePasses(long inX, long inY, GETMTilePass (&outPasses)[5])
{
    GETextureCoordinate theUV[4] = {GETextureCoordinate(1.0f, 0.0f), GETextureCoordinate(0.0f, 0.0f),
                                    GETextureCoordinate(0.0f, 1.0f), GETextureCoordinate(1.0f, 1.0f)};
    if (gAoCTerrainAsEmpireEarth) {
        theUV[0] = GETextureCoordinate(1.0f, 1.0f);
        theUV[1] = GETextureCoordinate(0.0f, 1.0f);
        theUV[2] = GETextureCoordinate(0.0f, 0.0f);
        theUV[3] = GETextureCoordinate(1.0f, 0.0f);
    }
    if (this->mSpaceTileCount != 0 && this->GetIsSpaceTile(inX, inY))
        return 0;
    // Keep the tile's own texture if its space shoreline has no usable ground layer.
    GETexture* theShoreGround = this->mSpaceTileCount != 0 && this->mSpaceCliffTextures.size() > 12
        ? this->mSpaceCliffTextures[12] : NULL;
    GETMTileLayer theLayers[4] = { false };
    long theBest = -1;
    long theLayer;
    long k;
    for (theLayer = 0; theLayer < 4; theLayer++) {
        if (this->GetIsValidTile(inX + sCornerTiles[theLayer][0], inY + sCornerTiles[theLayer][1])) {
            theLayers[theLayer].mTextureSetID =
                this->GetTile(inX + sCornerTiles[theLayer][0], inY + sCornerTiles[theLayer][1])->mTextureSetID;
            if (theShoreGround != NULL) {
                for (k = 0; k < 3; k++) {
                    if (UIsNone32(theLayers[theLayer].mTextureSetID))
                        break;
                    if (this->GetIsValidTile(inX + sCornerNeighbours[theLayer][k][0],
                                             inY + sCornerNeighbours[theLayer][k][1]) &&
                        (this->GetTile(inX + sCornerNeighbours[theLayer][k][0], inY + sCornerNeighbours[theLayer][k][1])
                             ->mWaterInfo & kWaterInfoShorelineMask) != 0) {
                        theLayers[theLayer].mTextureSetID = (unsigned long)-1;
                        theLayers[theLayer].mTexture = theShoreGround;
                    }
                }
            }
            if (theLayers[theLayer].mTextureSetID == theLayers[0].mTextureSetID && theLayer != 0) {
                theLayers[theLayer].mIsUsed = false;
                theLayers[theLayer].mTexture = theLayers[0].mTexture;
            } else {
                theLayers[theLayer].mIsUsed = true;
                if (!UIsNone32(theLayers[theLayer].mTextureSetID))
                    theLayers[theLayer].mTexture =
                        this->mRegisteredTextureSets[theLayers[theLayer].mTextureSetID]->GetTexture(inX, inY);
                if (theBest == -1 || theLayers[theLayer].mTexture < theLayers[theBest].mTexture)
                    theBest = theLayer;
            }
        } else
            theLayers[theLayer].mIsUsed = false;
    }
    unsigned long theCount = 0;
    for (theLayer = 0; theLayer < 4; theLayer++) {
        if (!theLayers[theLayer].mIsUsed)
            continue;
        GETMTilePass& thePass = outPasses[theCount++];
        thePass.mTexture = theLayers[theLayer].mTexture;
        for (k = 0; k < 4; k++)
            thePass.mUV[k] = theUV[k];
        if (theLayer == theBest) {
            for (k = 0; k < 4; k++)
                thePass.mAlpha[k] = 1.0f;
            for (k = 0; k < 4; k++) {
                if (theLayer < k && theLayers[k].mTexture == theLayers[theLayer].mTexture)
                    theLayers[k].mIsUsed = false;
            }
        } else {
            for (k = 0; k < theLayer; k++)
                thePass.mAlpha[k] = 0.0f;
            thePass.mAlpha[k] = 1.0f;
            for (k = theLayer + 1; k < 4; k++) {
                if (theLayers[k].mTexture == theLayers[theLayer].mTexture) {
                    theLayers[k].mIsUsed = false;
                    thePass.mAlpha[k] = 1.0f;
                } else
                    thePass.mAlpha[k] = 0.0f;
            }
        }
    }
    return theCount;
}

// port: a tile's corners in GETMQuad's order (far, left, near, right) and its triangles as AddTilePolys cuts them
// (GetTileFaces): one on the left or right map edge, else two, minus the one the top or bottom edge cuts
static const long sFaceCornerX[4] = {1, 0, 0, 1};
static const long sFaceCornerY[4] = {1, 1, 0, 0};

static unsigned long GetFaceTriangles(GETerrainMesh& inMesh, long inX, long inY, int (&outCorners)[6])
{
    static const int kRight[3] = {2, 1, 3}, kLeft[3] = {1, 0, 3}, kFar[3] = {2, 1, 0}, kNear[3] = {2, 0, 3};
    const int* theTriangles[2];
    unsigned long theCount = 0;
    if (inMesh.GetIsRightEdgeTile(inX, inY))
        theTriangles[theCount++] = kRight;
    else if (inMesh.GetIsLeftEdgeTile(inX, inY))
        theTriangles[theCount++] = kLeft;
    else {
        if (!inMesh.GetIsTopEdgeTile(inX, inY))
            theTriangles[theCount++] = kFar;
        if (!inMesh.GetIsBottomEdgeTile(inX, inY))
            theTriangles[theCount++] = kNear;
    }
    for (unsigned long i = 0; i < theCount; i++)
        for (int k = 0; k < 3; k++)
            outCorners[i * 3 + k] = theTriangles[i][k];
    return theCount;
}

// port: the height of the tile inX, inY at the point inPX, inPY on it, as its two triangles lie (split from x, y to
// x + 1, y + 1)
static float GetTileHeightAt(GETerrainMesh& inMesh, long inX, long inY, float inPX, float inPY)
{
    float theU = inPX - (float)inX;
    float theV = inPY - (float)inY;
    float theZ00 = inMesh.GetZ(inX, inY);
    float theZ01 = inMesh.GetZ(inX, inY + 1);
    float theZ10 = inMesh.GetZ(inX + 1, inY);
    float theZ11 = inMesh.GetZ(inX + 1, inY + 1);
    return theV >= theU ? theZ00 + theV * (theZ01 - theZ00) + theU * (theZ11 - theZ01)
                        : theZ00 + theU * (theZ10 - theZ00) + theV * (theZ11 - theZ10);
}

// port: which way a space tile's cliff face looks (GetTileFaces): across its line, away from those of the tile's
// corners that touch land (a tile round the corner on the map and not space), level; false when no corner does
static bool GetCliffFaceNormal(GETerrainMesh& inMesh, long inX, long inY, const GETMShoreline& inShoreline,
                               float& outX, float& outY)
{
    float theLandX = 0.0f, theLandY = 0.0f;
    int theLandCorners = 0;
    for (int c = 0; c < 4; c++) {
        long theCornerX = inX + (c & 1), theCornerY = inY + (c >> 1);
        for (int t = 0; t < 4; t++) {
            long theTileX = theCornerX - 1 + (t & 1), theTileY = theCornerY - 1 + (t >> 1);
            if (theTileX >= 0 && theTileY >= 0 && inMesh.GetIsValidTile(theTileX, theTileY) &&
                !inMesh.GetIsSpaceTile(theTileX, theTileY)) {
                theLandX += (float)theCornerX;
                theLandY += (float)theCornerY;
                theLandCorners++;
                break;
            }
        }
    }
    const float* theLine = inShoreline.mCliffOffsets;
    float theAlongX = theLine[2] - theLine[0], theAlongY = theLine[3] - theLine[1];
    float theLength = sqrtf(theAlongX * theAlongX + theAlongY * theAlongY);
    if (theLandCorners == 0 || theLength <= 0.0f)
        return false;
    outX = theAlongY / theLength;
    outY = -theAlongX / theLength;
    float theMiddleX = (float)inX + (theLine[0] + theLine[2]) * 0.5f;
    float theMiddleY = (float)inY + (theLine[1] + theLine[3]) * 0.5f;
    if (outX * (theLandX / theLandCorners - theMiddleX) + outY * (theLandY / theLandCorners - theMiddleY) > 0.0f) {
        outX = -outX;
        outY = -outY;
    }
    return true;
}

// port: a cliff face's normal at its end inEX, inEY (GetTileFaces): its own (inNX, inNY) and those of the faces of the
// tiles round it that end there too, together, so the light turns round a corner of the shore and does not change at
// once from one face to the next
static void GetCliffEndNormal(GETerrainMesh& inMesh, long inX, long inY, float inEX, float inEY, float inNX, float inNY,
                              float (&outNormal)[2])
{
    float theX = inNX, theY = inNY;
    for (long j = -1; j <= 1; j++)
        for (long i = -1; i <= 1; i++) {
            long theTileX = inX + i, theTileY = inY + j;
            if ((i == 0 && j == 0) || theTileX < 0 || theTileY < 0 || !inMesh.GetIsSpaceTile(theTileX, theTileY))
                continue;
            const GETMShoreline& theOther = sShorelines[(inMesh.GetWaterInfo(theTileX, theTileY) >> 1) & 0xf];
            float theOtherX, theOtherY;
            if (theOther.mCliffType == 0 ||
                !GetCliffFaceNormal(inMesh, theTileX, theTileY, theOther, theOtherX, theOtherY))
                continue;
            for (int k = 0; k < 4; k += 2)
                if (fabsf((float)theTileX + theOther.mCliffOffsets[k] - inEX) < 0.2f &&
                    fabsf((float)theTileY + theOther.mCliffOffsets[k + 1] - inEY) < 0.2f) {
                    theX += theOtherX;
                    theY += theOtherY;
                    break;
                }
        }
    float theLength = sqrtf(theX * theX + theY * theY);
    if (theLength < 1e-3f) {   // (faces back to back: its own)
        outNormal[0] = inNX;
        outNormal[1] = inNY;
        return;
    }
    outNormal[0] = theX / theLength;
    outNormal[1] = theY / theLength;
}

// DEVIATION: not in the original. A space tile's triangles as Art of Conquest's UpdateVisibleTerrain lays them in place
// (below): the fog of war's black over the tile (its quad of alpha -1); at the land's edge the shoreline's texture
// (space cliff texture 8 and on, sShorelines), and the cliff face 8 down under the shoreline's line (AddCliffPolys,
// texture 0 to 7 by the tile's place; none on the left and right map edges), drawn before the ground's textures. Two
// fixes of the face: its top lies on the ground there (the original took the height of the corner its end rounds to,
// less 0.02 or 0.05, and on a slope left gaps into space or stood above the ground), and it is lit by its own normal,
// level and out into space, turning with the faces next to it at its ends (the original drew it white, unlit)
unsigned long GETerrainMesh::GetTileFaces(long inX, long inY, GETMTileFace (&outFaces)[kMaximumTileFaces])
{
    if (this->mSpaceTileCount == 0 || !this->GetIsSpaceTile(inX, inY))
        return 0;
    unsigned long theCount = 0;
    int theCorners[6];
    unsigned long theTriangles = GetFaceTriangles(*this, inX, inY, theCorners);
    unsigned char theWaterInfo = this->GetTile(inX, inY)->mWaterInfo;
    const GETMShoreline& theShoreline = sShorelines[(theWaterInfo >> 1) & 0xf];
    // the fog of war over the tile, and its shoreline's texture: on the tile's own corners
    for (int thePiece = 0; thePiece < 2; thePiece++) {
        GETexture* theTexture = NULL;
        if (thePiece == 1) {
            if ((theWaterInfo & kWaterInfoShorelineMask) == 0 ||
                (unsigned long)(8 + theShoreline.mMaterialOffset) >= this->mSpaceCliffTextures.size())
                break;
            theTexture = this->mSpaceCliffTextures[8 + theShoreline.mMaterialOffset];
        }
        for (unsigned long t = 0; t < theTriangles; t++) {
            GETMTileFace& theFace = outFaces[theCount++];
            theFace.mTexture = theTexture;
            theFace.mKind = thePiece == 0 ? kFaceFog : kFaceGround;
            theFace.mDrawnFirst = false;
            for (int k = 0; k < 3; k++) {
                int c = theCorners[t * 3 + k];
                long theX = inX + sFaceCornerX[c], theY = inY + sFaceCornerY[c];
                const GEVector* theNormal = this->GetVertexNormal(theX, theY);
                theFace.mPoint[k][0] = (float)theX;
                theFace.mPoint[k][1] = (float)theY;
                theFace.mPoint[k][2] = this->GetZ(theX, theY);
                theFace.mNormal[k][0] = theNormal ? theNormal->GetX() : 0.0f;
                theFace.mNormal[k][1] = theNormal ? theNormal->GetY() : 0.0f;
                theFace.mNormal[k][2] = theNormal ? theNormal->GetZ() : 1.0f;
                theFace.mColor[k] = this->GetVertexColor(theX, theY);
                theFace.mAlpha[k] = 1.0f;
                theFace.mUV[k] = GETextureCoordinate(theShoreline.mUV[c][0], theShoreline.mUV[c][1]);
            }
        }
    }
    if ((theWaterInfo & kWaterInfoShorelineMask) == 0 || inX + inY == this->mLeftEdge || inX + inY == this->mRightEdge)
        return theCount;
    long theCliff;
    switch (theShoreline.mCliffType) {
    case 1: theCliff = inX; break;
    case 2: theCliff = inY; break;
    case 3: theCliff = inX * 2; break;
    case 4: theCliff = inX * 2 + 1; break;
    case 5: theCliff = inY * 2; break;
    case 6: theCliff = inY * 2 + 1; break;
    default: theCliff = -1; break;
    }
    if (theCliff % 8 < 0 || (unsigned long)(theCliff % 8) >= this->mSpaceCliffTextures.size())
        return theCount;
    // the face: from the line's end A to its end B, 8 down to a jagged lower edge by the points they round to
    const float* theLine = theShoreline.mCliffOffsets;
    float theEnds[2][2] = {{(float)inX + theLine[0], (float)inY + theLine[1]},
                           {(float)inX + theLine[2], (float)inY + theLine[3]}};
    float theTop[2];
    float theBottom[2];
    for (int e = 0; e < 2; e++) {
        long thePointX = (long)(theEnds[e][0] + 0.5f), thePointY = (long)(theEnds[e][1] + 0.5f);
        theTop[e] = GetTileHeightAt(*this, inX, inY, theEnds[e][0], theEnds[e][1]);
        theBottom[e] = theTop[e] - 8.0f + sCliffNoise[thePointX % 16][thePointY % 16] * 0.5f;
    }
    float theNormals[2][2] = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    float theOutX, theOutY;
    bool theIsLevel = GetCliffFaceNormal(*this, inX, inY, theShoreline, theOutX, theOutY);
    if (theIsLevel)
        for (int e = 0; e < 2; e++)
            GetCliffEndNormal(*this, inX, inY, theEnds[e][0], theEnds[e][1], theOutX, theOutY, theNormals[e]);
    // (A top, B top, A bottom) and (A bottom, B top, B bottom), the texture's top at the line
    static const int kEnd[2][3] = {{0, 1, 0}, {0, 1, 1}};
    static const bool kLow[2][3] = {{false, false, true}, {true, false, true}};
    static const float kUV[2][3][2] = {{{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}},
                                       {{0.0f, 1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}}};
    for (int t = 0; t < 2; t++) {
        GETMTileFace& theFace = outFaces[theCount++];
        theFace.mTexture = this->mSpaceCliffTextures[theCliff % 8];
        theFace.mKind = kFaceGround;
        theFace.mDrawnFirst = true;
        for (int k = 0; k < 3; k++) {
            int e = kEnd[t][k];
            theFace.mPoint[k][0] = theEnds[e][0];
            theFace.mPoint[k][1] = theEnds[e][1];
            theFace.mPoint[k][2] = kLow[t][k] ? theBottom[e] : theTop[e];
            theFace.mNormal[k][0] = theIsLevel ? theNormals[e][0] : 0.0f;
            theFace.mNormal[k][1] = theIsLevel ? theNormals[e][1] : 0.0f;
            theFace.mNormal[k][2] = theIsLevel ? 0.0f : 1.0f;
            theFace.mColor[k] = GEColor();
            theFace.mAlpha[k] = 1.0f;
            theFace.mUV[k] = GETextureCoordinate(kUV[t][k][0], kUV[t][k][1]);
        }
    }
    return theCount;
}

// Not inlined: the out-of-line copies follow UpdateVisibleTerrain (0x1002d082, 0x1002d222) (provisional names).
// FUNCTION: LLE 0x1002d082
// Grows the visible map-edge strip the tile (inX, inY) lies on (right, left, else front and/or back)
inline void TrackVisibleEdges(const GETerrainMesh& inMesh, long inX, long inY)
{
    if (inMesh.GetIsRightEdgeTile(inX, inY)) {
        if (sHasRightEdge) {
            if (inX < sRightEdge[0].mX) {
                sRightEdge[0].mX = inX;
                sRightEdge[0].mY = inY + 1;
            }
            if (inX + 1 > sRightEdge[1].mX) {
                sRightEdge[1].mX = inX + 1;
                sRightEdge[1].mY = inY;
            }
        } else {
            sRightEdge[0].mX = inX;
            sRightEdge[0].mY = inY + 1;
            sRightEdge[1].mX = inX + 1;
            sRightEdge[1].mY = inY;
            sHasRightEdge = true;
        }
    } else if (inMesh.GetIsLeftEdgeTile(inX, inY)) {
        if (sHasLeftEdge) {
            if (inX < sLeftEdge[0].mX) {
                sLeftEdge[0].mX = inX;
                sLeftEdge[0].mY = inY + 1;
            }
            if (inX + 1 > sLeftEdge[1].mX) {
                sLeftEdge[1].mX = inX + 1;
                sLeftEdge[1].mY = inY;
            }
        } else {
            sLeftEdge[0].mX = inX;
            sLeftEdge[0].mY = inY + 1;
            sLeftEdge[1].mX = inX + 1;
            sLeftEdge[1].mY = inY;
            sHasLeftEdge = true;
        }
    } else {
        if (inMesh.GetIsTopEdgeTile(inX, inY)) {
            if (sHasFrontEdge) {
                if (inX < sFrontEdge[0].mX) {
                    sFrontEdge[0].mX = inX;
                    sFrontEdge[0].mY = inY;
                }
                if (inX + 1 > sFrontEdge[1].mX) {
                    sFrontEdge[1].mX = inX + 1;
                    sFrontEdge[1].mY = inY + 1;
                }
            } else {
                sFrontEdge[1].mX = inX + 1;
                sFrontEdge[0].mX = inX;
                sFrontEdge[0].mY = inY;
                sFrontEdge[1].mY = inY + 1;
                sHasFrontEdge = true;
            }
        }
        if (inMesh.GetIsBottomEdgeTile(inX, inY)) {
            if (sHasBackEdge) {
                if (inX < sBackEdge[0].mX) {
                    sBackEdge[0].mX = inX;
                    sBackEdge[0].mY = inY;
                }
                if (inX + 1 > sBackEdge[1].mX) {
                    sBackEdge[1].mX = inX + 1;
                    sBackEdge[1].mY = inY + 1;
                }
            } else {
                sBackEdge[0].mX = inX;
                sBackEdge[1].mX = inX + 1;
                sBackEdge[0].mY = inY;
                sBackEdge[1].mY = inY + 1;
                sHasBackEdge = true;
            }
        }
    }
}

// FUNCTION: LLE 0x1002d222
// Grows the visible back edge strip when the tile (inX, inY) lies on the back edge (space maps)
inline void TrackVisibleSpaceEdges(const GETerrainMesh& inMesh, long inX, long inY)
{
    if (!inMesh.GetIsBottomEdgeTile(inX, inY))
        return;
    if (sHasBackEdge) {
        if (inX < sBackEdge[0].mX) {
            sBackEdge[0].mX = inX;
            sBackEdge[0].mY = inY;
        }
        if (inX + 1 > sBackEdge[1].mX) {
            sBackEdge[1].mX = inX + 1;
            sBackEdge[1].mY = inY + 1;
        }
    } else {
        sBackEdge[0].mX = inX;
        sBackEdge[1].mX = inX + 1;
        sBackEdge[0].mY = inY;
        sBackEdge[1].mY = inY + 1;
        sHasBackEdge = true;
    }
}

// FUNCTION: LLE 0x1002c299
// Rebuilds the visible terrain for the camera: finds the visible tiles, rebuilds the terrain and water materials,
// adds blended texture-layer, space shoreline, cliff and water polygons, then the map-edge skirts
void GETerrainMesh::UpdateVisibleTerrain(const GETransformation& inCamera, GEViewport& inViewport,
                                         unsigned long inWidth, unsigned long inHeight, unsigned long inScreen,
                                         bool inOrthographic)
{
    this->mVisibleSerial++;   // DEVIATION (speed): not in the original (UpdateFogOfWar)
    std::vector<GE3DPoint> theFrustumPoints;
    GETMMaterial theMaterial;
    GETMQuad theQuad;
    U2DPoint<long> theMinimum;
    U2DPoint<long> theMaximum;
    std::map<GETexture*, unsigned long>::iterator theIterator;
    unsigned long theVertexBase = 0;
    unsigned long i;
    unsigned long theRowCount;
    unsigned long theMaterialIndex;
    unsigned long theFirstCliffMaterial;
    long theX;
    long theY;
    long theCode;
    long theCliff;
    long k;
    GETMTilePass thePasses[5];   // DEVIATION: a tile's layers (GetTilePasses)
    unsigned long thePassCount;
    GETMPolygon* thePolygon;
    GETMPolygon* theWaterPolygon;
    unsigned char theWaterInfo;
    memset(this->mTerrainPointVisibility, 0, sizeof(this->mTerrainPointVisibility));
    memset(this->mWaterPointVisibility, 0, sizeof(this->mWaterPointVisibility));
    sHasFrontEdge = false;
    sHasBackEdge = false;
    sHasLeftEdge = false;
    sHasRightEdge = false;
    this->mVisiblePolyCount = 0;
    this->mNumVisibleTiles = 0;
    this->mVisibleTileRows.clear();
    inViewport.GetFrustrumWorldPoints(theFrustumPoints, inOrthographic);
    this->GetTileRowsInVolume(theFrustumPoints, this->mVisibleTileRows, theMinimum, theMaximum);
    // port: the visible tiles stay inside the point arrays (a tile uses its far corner's point too). DEVIATION: with
    // a renderer that keeps the terrain (GetPolygonsWanted false) the rows stay whole, so that the units and trees in
    // all of the view are drawn (EERenderObject::FillRenderLists walks them), and only the points in the arrays' span
    // are made (below)
    const long theSpan = GETM_VISIBLE_POINTS - 3;
    if (this->mPolygonsWanted && (theMaximum.mX - theMinimum.mX > theSpan || theMaximum.mY - theMinimum.mY > theSpan)) {
        std::vector<std::pair<long, std::pair<long, long> > > theKept;
        for (size_t r = 0; r < this->mVisibleTileRows.size(); r++) {
            std::pair<long, std::pair<long, long> > theRow = this->mVisibleTileRows[r];
            if (theRow.first - theMinimum.mY > theSpan || theRow.second.first - theMinimum.mX > theSpan)
                continue;
            if (theRow.second.second - theMinimum.mX > theSpan)
                theRow.second.second = theMinimum.mX + theSpan;
            theKept.push_back(theRow);
        }
        this->mVisibleTileRows.swap(theKept);
    }
    if (theMaximum.mX - theMinimum.mX > theSpan)
        theMaximum.mX = theMinimum.mX + theSpan;
    if (theMaximum.mY - theMinimum.mY > theSpan)
        theMaximum.mY = theMinimum.mY + theSpan;
    this->mVisibleBottomLeftX = theMinimum.mX;
    this->mVisibleBottomLeftY = theMinimum.mY;
    this->mVisibleTileWidth = theMaximum.mX - theMinimum.mX;
    this->mVisibleTileHeight = theMaximum.mY - theMinimum.mY;
    for (theIterator = this->mTerrainMaterialMap.begin(); theIterator != this->mTerrainMaterialMap.end(); theIterator++) {
        if (theIterator->first != NULL)
            theIterator->first->Dereference();
    }
    i = 0;
    for (theIterator = this->mWaterMaterialMap.begin(); theIterator != this->mWaterMaterialMap.end(); theIterator++, i++) {
        if (i >= this->mWaterAnimationMaterialList.size() && theIterator->first != NULL)
            theIterator->first->Dereference();
    }
    this->mTerrainMaterialMap.clear();
    this->mTerrainMaterialList.clear();
    this->mWaterMaterialMap.clear();
    this->mWaterMaterialList.clear();
    for (i = 0; i < this->mWaterAnimationMaterialList.size(); i++)
        this->mWaterMaterialList.push_back(this->mWaterAnimationMaterialList[i]);
    this->mEdgeWorldPoints.clear();
    for (i = 0; (long)i < (long)this->mEdgeRenderVertices.size(); i++)
        delete this->mEdgeRenderVertices[i];
    this->mEdgeRenderVertices.clear();
    this->mCliffWorldPoints.clear();
    for (i = 0; (long)i < (long)this->mCliffRenderVertices.size(); i++)
        delete this->mCliffRenderVertices[i];
    this->mCliffRenderVertices.clear();
    this->mTerrainMaterialMap.insert(std::pair<GETexture* const, unsigned long>(NULL, this->mTerrainMaterialList.size()));
    theMaterial.mTexture = NULL;
    this->mTerrainMaterialList.push_back(theMaterial);
    theFirstCliffMaterial = this->mTerrainMaterialList.size();
    if (this->mSpaceTileCount != 0) {
        for (i = 0; i < this->mSpaceCliffTextures.size(); i++) {
            theMaterial.mTexture = this->mSpaceCliffTextures[i];
            theMaterial.mTexture->Reference();
            this->mTerrainMaterialMap.insert(
                std::pair<GETexture* const, unsigned long>(theMaterial.mTexture, this->mTerrainMaterialList.size()));
            this->mTerrainMaterialList.push_back(theMaterial);
        }
    }
    theRowCount = this->mVisibleTileRows.size();
    thePolygon = this->mTerrainPolygons;
    theWaterPolygon = this->mWaterPolygons;
    for (i = 0; i < theRowCount; i++) {
        // port: the visible tiles stay inside the polygon arrays: the rows end before one the arrays have no room for
        // (a tile takes 8 terrain polygons at the most, two for each of its 4 texture layers, and 2 of water)
        const long theRowTiles = this->mVisibleTileRows[i].second.second - this->mVisibleTileRows[i].second.first + 1;
        // (only while the polygons are made: with a renderer that keeps the terrain none is, GetPolygonsWanted)
        if (this->mPolygonsWanted &&
            (thePolygon - this->mTerrainPolygons + theRowTiles * 8 > GETM_TERRAIN_POLYGONS ||
             theWaterPolygon - this->mWaterPolygons + theRowTiles * 2 > GETM_WATER_POLYGONS)) {
            this->mVisibleTileRows.resize(i);
            break;
        }
        theY = this->mVisibleTileRows[i].first;
        // DEVIATION: the row's tiles in the point arrays' span (all of them while the polygons are made: the rows were
        // cut to it above); the counted tiles are those
        long theRowEnd = this->mVisibleTileRows[i].second.second;
        if (theRowEnd - this->mVisibleBottomLeftX > theSpan)
            theRowEnd = this->mVisibleBottomLeftX + theSpan;
        if (theY - this->mVisibleBottomLeftY > theSpan || this->mVisibleTileRows[i].second.first > theRowEnd)
            continue;
        this->mNumVisibleTiles += theRowEnd - this->mVisibleTileRows[i].second.first + 1;
        for (theX = this->mVisibleTileRows[i].second.first; theX <= theRowEnd; theX++) {
            this->mTerrainPointVisibility[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY] = true;
            this->mTerrainPointVisibility[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY] = true;
            this->mTerrainPointVisibility[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY + 1] = true;
            this->mTerrainPointVisibility[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY + 1] = true;
            theQuad.mVertices[0] =
                &this->mTerrainRenderVertices[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY + 1];
            theQuad.mVertices[1] = &this->mTerrainRenderVertices[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY + 1];
            theQuad.mVertices[2] = &this->mTerrainRenderVertices[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY];
            theQuad.mVertices[3] = &this->mTerrainRenderVertices[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY];
            theQuad.mUV[0] = GETextureCoordinate(1.0f, 0.0f);
            theQuad.mUV[1] = GETextureCoordinate(0.0f, 0.0f);
            theQuad.mUV[2] = GETextureCoordinate(0.0f, 1.0f);
            theQuad.mUV[3] = GETextureCoordinate(1.0f, 1.0f);
            // DEVIATION: the mod's setting "terrain_as_empire_earth" (EEAoCMod.cpp): a tile's texture the other way
            // up, as Empire Earth lays the ground's textures (GETextureSet::GetTextureCoordinate: up the map, down
            // the texture). The shorelines' own coordinates, below, stay
            if (gAoCTerrainAsEmpireEarth) {
                theQuad.mUV[0] = GETextureCoordinate(1.0f, 1.0f);
                theQuad.mUV[1] = GETextureCoordinate(0.0f, 1.0f);
                theQuad.mUV[2] = GETextureCoordinate(0.0f, 0.0f);
                theQuad.mUV[3] = GETextureCoordinate(1.0f, 0.0f);
            }
            // DEVIATION: no space tile's polygons while a renderer keeps the terrain (GetPolygonsWanted; it draws them
            // from GetTileFaces)
            if (this->mPolygonsWanted && this->mSpaceTileCount != 0 && this->GetIsSpaceTile(theX, theY)) {
                theQuad.mAlpha[0] = -1.0f;
                theQuad.mAlpha[1] = -1.0f;
                theQuad.mAlpha[2] = -1.0f;
                theQuad.mAlpha[3] = -1.0f;
                this->AddTilePolys(theX, theY, theQuad, thePolygon, 0);
                theWaterInfo = this->GetTile(theX, theY)->mWaterInfo;
                if ((theWaterInfo & kWaterInfoShorelineMask) != 0 && this->mSpaceCliffTextures.size() >= 13) {
                    theCode = (theWaterInfo >> 1) & 0xf;
                    for (k = 0; k < 4; k++) {
                        theQuad.mUV[k].SetU(sShorelines[theCode].mUV[k][0]);
                        theQuad.mUV[k].SetV(sShorelines[theCode].mUV[k][1]);
                        theQuad.mAlpha[k] = 1.0f;
                    }
                    this->AddTilePolys(theX, theY, theQuad, thePolygon,
                                 theFirstCliffMaterial + 8 + sShorelines[theCode].mMaterialOffset);
                    switch (sShorelines[theCode].mCliffType) {
                    case 1:
                        theCliff = theX;
                        break;
                    case 2:
                        theCliff = theY;
                        break;
                    case 3:
                        theCliff = theX * 2;
                        break;
                    case 4:
                        theCliff = theX * 2 + 1;
                        break;
                    case 5:
                        theCliff = theY * 2;
                        break;
                    case 6:
                        theCliff = theY * 2 + 1;
                        break;
                    default:
                        theCliff = -1;
                        break;
                    }
                    if (theCliff % 8 >= 0)
                        this->AddCliffPolys(thePolygon, theX, theY, sShorelines[theCode].mCliffOffsets,
                                      theCliff % 8 + theFirstCliffMaterial);
                }
            }
            // DEVIATION: the tile's layers from GetTilePasses (the original's rule, moved there so that a terrain
            // kept on the GPU builds its tiles with it too)
            thePassCount = this->mPolygonsWanted ? this->GetTilePasses(theX, theY, thePasses) : 0;
            for (k = 0; k < (long)thePassCount; k++) {
                GETexture* theTexture = thePasses[k].mTexture;
                theIterator = this->mTerrainMaterialMap.find(theTexture);
                if (theIterator == this->mTerrainMaterialMap.end()) {
                    theMaterialIndex = this->mTerrainMaterialList.size();
                    this->mTerrainMaterialMap.insert(
                        std::pair<GETexture* const, unsigned long>(theTexture, this->mTerrainMaterialList.size()));
                    theMaterial.mTexture = theTexture;
                    this->mTerrainMaterialList.push_back(theMaterial);
                    theTexture->Reference();
                } else
                    theMaterialIndex = theIterator->second;
                for (int theCorner = 0; theCorner < 4; theCorner++) {
                    theQuad.mUV[theCorner] = thePasses[k].mUV[theCorner];
                    theQuad.mAlpha[theCorner] = thePasses[k].mAlpha[theCorner];
                }
                this->AddTilePolys(theX, theY, theQuad, thePolygon, theMaterialIndex);
            }
            if (this->mSpaceTileCount == 0)
                TrackVisibleEdges(*this, theX, theY);
            else
                TrackVisibleSpaceEdges(*this, theX, theY);
            if (this->mSpaceTileCount != 0 || !this->GetIsWaterTile(theX, theY))
                continue;
            theQuad.mVertices[2] = &this->mWaterRenderVertices[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY];
            theQuad.mVertices[1] =
                &this->mWaterRenderVertices[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY + 1];
            theQuad.mVertices[0] =
                &this->mWaterRenderVertices[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY + 1];
            theQuad.mVertices[3] =
                &this->mWaterRenderVertices[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY];
            this->mWaterPointVisibility[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY] = true;
            this->mWaterPointVisibility[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY] = true;
            this->mWaterPointVisibility[theX - this->mVisibleBottomLeftX][theY - this->mVisibleBottomLeftY + 1] = true;
            this->mWaterPointVisibility[theX - this->mVisibleBottomLeftX + 1][theY - this->mVisibleBottomLeftY + 1] = true;
            theQuad.mUV[2] = GETextureCoordinate(0.0f, 1.0f);
            theQuad.mUV[1] = GETextureCoordinate(0.0f, 0.0f);
            theQuad.mUV[3] = GETextureCoordinate(1.0f, 1.0f);
            theQuad.mUV[0] = GETextureCoordinate(1.0f, 0.0f);
            theWaterInfo = this->GetTile(theX, theY)->mWaterInfo;
            theQuad.mAlpha[2] = (theWaterInfo & 2) ? 0.0f : 0.5f;
            theQuad.mAlpha[1] = (theWaterInfo & 4) ? 0.0f : 0.5f;
            theQuad.mAlpha[0] = (theWaterInfo & 8) ? 0.0f : 0.5f;
            theQuad.mAlpha[3] = (theWaterInfo & 16) ? 0.0f : 0.5f;
            if (this->mPolygonsWanted)   // DEVIATION: not while a renderer keeps the terrain (GetPolygonsWanted)
                this->AddWaterPolys(theX, theY, theQuad, theWaterPolygon,
                                    this->mWaterTextureIndices[theX % 33][theY % 33]);
        }
    }
    if (!this->mPolygonsWanted)   // DEVIATION: no skirts while a renderer keeps the terrain (GetPolygonsWanted)
        sHasFrontEdge = sHasBackEdge = sHasLeftEdge = sHasRightEdge = false;
    if (this->mSpaceTileCount == 0) {
        if (sHasFrontEdge)
            this->GenerateFrontEdgePolygons(inViewport, sFrontEdge, thePolygon, theVertexBase);
        if (sHasBackEdge)
            this->GenerateBackEdgePolygons(inViewport, sBackEdge, thePolygon, theVertexBase);
        if (sHasLeftEdge)
            this->GenerateLeftEdgePolygons(inViewport, sLeftEdge, thePolygon, theVertexBase);
        if (sHasRightEdge)
            this->GenerateRightEdgePolygons(inViewport, sRightEdge, thePolygon, theVertexBase);
        this->GenerateCornerFrontLeftPolygons(inViewport, sFrontEdge, sHasFrontEdge, sLeftEdge, sHasLeftEdge, thePolygon,
                                        theVertexBase);
        this->GenerateCornerFrontRightPolygons(inViewport, sFrontEdge, sHasFrontEdge, sRightEdge, sHasRightEdge,
                                         thePolygon, theVertexBase);
        this->GenerateCornerBackLeftPolygons(inViewport, sBackEdge, sHasBackEdge, sLeftEdge, sHasLeftEdge, thePolygon,
                                       theVertexBase);
        this->GenerateCornerBackRightPolygons(inViewport, sBackEdge, sHasBackEdge, sRightEdge, sHasRightEdge, thePolygon,
                                        theVertexBase);
    } else {
        if (sHasBackEdge)
            this->GenerateBackEdgePolygons(inViewport, sBackEdge, thePolygon, theVertexBase);
        this->GenerateCornerBackLeftPolygons(inViewport, sBackEdge, sHasBackEdge, sLeftEdge, sHasLeftEdge, thePolygon,
                                       theVertexBase);
        this->GenerateCornerBackRightPolygons(inViewport, sBackEdge, sHasBackEdge, sRightEdge, sHasRightEdge, thePolygon,
                                        theVertexBase);
    }
    for (i = 0; i < this->mTerrainMaterialList.size(); i++) {
        this->mTerrainMaterialList[i].mStripIndices.resize(this->mTerrainMaterialList[i].mPolygons.size() + 2);
        this->mTerrainMaterialList[i].mIndices.resize(this->mTerrainMaterialList[i].mPolygons.size() + 2);
    }
    for (i = 0; i < this->mWaterMaterialList.size(); i++) {
        this->mWaterMaterialList[i].mStripIndices.resize(this->mWaterMaterialList[i].mPolygons.size() + 2);
        this->mWaterMaterialList[i].mIndices.resize(this->mWaterMaterialList[i].mPolygons.size() + 2);
    }
}
