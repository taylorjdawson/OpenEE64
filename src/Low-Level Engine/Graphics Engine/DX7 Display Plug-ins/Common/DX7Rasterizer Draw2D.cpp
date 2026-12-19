// C:\EEX\Low-Level Engine\Graphics Engine\DX7 Display Plug-ins\Common\DX7Rasterizer Draw2D.cpp (file name
// inferred: the second of the four DX7Rasterizer units in link order; it holds the 2D draws)
// Unit flags (hypothesis, docs/CALIBRATION.md "dx7hr"): -O1 -G6 -MD -GR
//
// 0x10002b04..0x1000383a: the U2D key init chains, DX7Rasterizer::Draw for bitmaps, lines, points, rhombi and text
// (export order), the vector<GESurface*> iterator operator+ COMDAT, then the template-static init chain head and
// its atexit registrars.
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <string>
#include <algorithm>
#include <vector>
#include "gx/GX.h"
#include "platform/PlatFont.h"

#include "dx7/DX7Rasterizer.h"
#include "lle/UIPaneClip.h"
#include "lle/UIAnchor.h"   // DEVIATION: the mapped form
#include <math.h>
#include "dx7/DX7PolygonArray.h"
#include "dx7/DX7StandardVertexArray.h"
#include "dx7/DX7Surface.h"
#include "dx7/DX7Screen.h"
#include "lle/GEBitmap.h"
#include "lle/GEFont.h"
#include "lle/GEFontBitmap.h"
#include "lle/GELine.h"
#include "lle/GEPoint.h"
#include "lle/GERhombus.h"
#include "lle/GEText.h"

// The U2D key init chains:
// SYNTHETIC: DX7HR 0x10002b04
// SYNTHETIC: DX7HR 0x10002b0e
// SYNTHETIC: DX7HR 0x10002b1f
// SYNTHETIC: DX7HR 0x10002b2b
// SYNTHETIC: DX7HR 0x10002b36
// SYNTHETIC: DX7HR 0x10002b40
// SYNTHETIC: DX7HR 0x10002b51
// SYNTHETIC: DX7HR 0x10002b5d
// SYNTHETIC: DX7HR 0x10002b68
// SYNTHETIC: DX7HR 0x10002b72
// SYNTHETIC: DX7HR 0x10002b83
// SYNTHETIC: DX7HR 0x10002b8f
// SYNTHETIC: DX7HR 0x10002b9a
// SYNTHETIC: DX7HR 0x10002ba4
// SYNTHETIC: DX7HR 0x10002bb5
// SYNTHETIC: DX7HR 0x10002bc1
// SYNTHETIC: DX7HR 0x10002bcc
// SYNTHETIC: DX7HR 0x10002bd6
// SYNTHETIC: DX7HR 0x10002be7
// SYNTHETIC: DX7HR 0x10002bf3
// SYNTHETIC: DX7HR 0x10002bfe
// SYNTHETIC: DX7HR 0x10002c08
// SYNTHETIC: DX7HR 0x10002c19
// SYNTHETIC: DX7HR 0x10002c25
// SYNTHETIC: DX7HR 0x10002c30
// SYNTHETIC: DX7HR 0x10002c3a
// SYNTHETIC: DX7HR 0x10002c4b
// SYNTHETIC: DX7HR 0x10002c57

// DEVIATION: not in the original. Sets the lowest and highest texture coordinates a sample of stage 0 may be taken at
// (GXTSS_SAMPLEMINU .. GXTSS_SAMPLEMAXV take floats)
static void SetSampleLimits(GXDevice* inDevice, float inMinU, float inMinV, float inMaxU, float inMaxV)
{
    const float theValues[4] = {inMinU, inMinV, inMaxU, inMaxV};
    for (unsigned long i = 0; i < 4; i++) {
        unsigned long theBits = 0;
        memcpy(&theBits, &theValues[i], sizeof(float));
        inDevice->SetTextureStageState(0, (GXTEXTURESTAGESTATETYPE)(GXTSS_SAMPLEMINU + i), theBits);
    }
}

// DEVIATION: not in the original. How a bitmap's texture is drawn beyond its colour (GEBitmap::SetSaturation,
// SetIsRound): its saturation, 1 for a round picture, and the round picture's ellipse in texture coordinates
// (GXTSS_SATURATION .. GXTSS_ROUNDMAXV take floats). kPlainTone: as the original draws every bitmap
static const float kPlainTone[6] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f};
static void SetTone(GXDevice* inDevice, const float* inTone)
{
    for (unsigned long i = 0; i < 6; i++) {
        unsigned long theBits = 0;
        memcpy(&theBits, &inTone[i], sizeof(float));
        inDevice->SetTextureStageState(0, (GXTEXTURESTAGESTATETYPE)(GXTSS_SATURATION + i), theBits);
    }
}

// DEVIATION: not in the original. The mapping of a mapped form's control (lle/UIAnchor.h: BeginMapping), applied to the
// vertices of what is drawn in 2D as they are copied to the vertex buffer: a scale of the design's pixels and where
// the design's corner lies. The original's 2D coordinates have a pixel's centre at a whole number, and a quad over
// the pixels l..r goes from l - 0.5 to r + 0.5 (a rhombus's rectangle as the controls give it; a bitmap's location
// less 0.5, GEBitmap). Each corner is mapped to the edge of a whole pixel of the window, so what lay edge to edge
// still does and nothing lies between pixels; a line or a point keeps its pixel's middle. (1, 0, 0), every form
// that is not mapped, changes nothing
enum DX7MapKind { kDX7MapBlock, kDX7MapEdge, kDX7MapCentre };
static void DX7MapVertices(GXVERTEX_STD_COLOR* ioVertices, unsigned long inCount, DX7MapKind inKind)
{
    float theScale, theX, theY;
    UIAnchor::GetDrawMapping(theScale, theX, theY);
    if (theScale == 1.0f && theX == 0.0f && theY == 0.0f)
        return;
    for (unsigned long i = 0; i < inCount; i++) {
        if (inKind == kDX7MapBlock) {
            ioVertices[i].x = floorf(ioVertices[i].x * theScale + theX + 0.5f);
            ioVertices[i].y = floorf(ioVertices[i].y * theScale + theY + 0.5f);
        } else if (inKind == kDX7MapEdge) {
            ioVertices[i].x = floorf((ioVertices[i].x + 0.5f) * theScale + theX + 0.5f) - 0.5f;
            ioVertices[i].y = floorf((ioVertices[i].y + 0.5f) * theScale + theY + 0.5f) - 0.5f;
        } else {
            ioVertices[i].x = (ioVertices[i].x + 0.5f) * theScale + theX - 0.5f;
            ioVertices[i].y = (ioVertices[i].y + 0.5f) * theScale + theY - 0.5f;
        }
    }
}

static void DX7MapQuad(GXVERTEX_STD_COLOR* vertices, bool textured)
{
    DX7MapVertices(vertices, 4, kDX7MapEdge);
    if (const UIPaneClip* clip = UIGetPaneClip())
        clip->CropQuad(vertices, textured);
}

// DEVIATION: not in the original (GERasterizer::Begin2DBatch). The quads that wait to be drawn together: a run of
// bitmaps or rhombi given one after another for one screen, with one texture (none: rhombi) and one pair of sample
// limits. Their vertices are kept as they would have gone into the vertex buffer (mapped). A quad that does not
// continue the run, a line, a point, the run's 128th quad and End2DBatch draw the run: one indexed draw, the quads
// in the order they came
static const unsigned long kBatchQuads = 128;
static struct {
    bool mIsOpen;
    unsigned long mScreen;
    GETexture* mTexture;
    bool mIsLimited;
    float mLimits[4];
    bool mIsToned;          // its quads' tone is not kPlainTone
    float mTone[6];
    std::vector<GXVERTEX_STD_COLOR> mVertices;
} sBatch;

void DX7Rasterizer::Begin2DBatch(unsigned long inScreen)
{
    this->mDrawingAccess->Enter();
    this->Flush2DBatch();
    sBatch.mIsOpen = true;
    sBatch.mScreen = inScreen;
    this->mDrawingAccess->Leave();
}

void DX7Rasterizer::End2DBatch(unsigned long inScreen)
{
    this->mDrawingAccess->Enter();
    this->Flush2DBatch();
    sBatch.mIsOpen = false;
    this->mDrawingAccess->Leave();
}

// Takes a quad (four vertices, not yet mapped) into the run, drawing the run that waits first when the quad does not
// continue it. inLimits: the sample limits it is drawn with, NULL for none. False when no batch is open for the
// screen: the caller draws the quad itself
bool DX7Rasterizer::Add2DBatch(unsigned long inScreen, GETexture* inTexture, const float* inLimits,
                               const GXVERTEX_STD_COLOR* inVertices, const float* inTone)
{
    if (!sBatch.mIsOpen || sBatch.mScreen != inScreen)
        return false;
    if (!sBatch.mVertices.empty() &&
        (sBatch.mTexture != inTexture || sBatch.mIsLimited != (inLimits != NULL) ||
         (inLimits != NULL && memcmp(sBatch.mLimits, inLimits, sizeof(sBatch.mLimits)) != 0) ||
         sBatch.mIsToned != (inTone != NULL) ||
         (inTone != NULL && memcmp(sBatch.mTone, inTone, sizeof(sBatch.mTone)) != 0) ||
         sBatch.mVertices.size() >= kBatchQuads * 4))
        this->Flush2DBatch();
    if (sBatch.mVertices.empty()) {
        sBatch.mTexture = inTexture;
        sBatch.mIsLimited = inLimits != NULL;
        if (inLimits != NULL)
            memcpy(sBatch.mLimits, inLimits, sizeof(sBatch.mLimits));
        sBatch.mIsToned = inTone != NULL;
        if (inTone != NULL)
            memcpy(sBatch.mTone, inTone, sizeof(sBatch.mTone));
    }
    size_t theFirst = sBatch.mVertices.size();
    sBatch.mVertices.insert(sBatch.mVertices.end(), inVertices, inVertices + 4);
    DX7MapQuad(&sBatch.mVertices[theFirst], inTexture != NULL);
    return true;
}

// Draws the run that waits, if any, as Draw(GEBitmap*) and Draw(GERhombus*) draw one quad
long DX7Rasterizer::Flush2DBatch()
{
    static std::vector<unsigned short> sIndices;
    long theResult = kErrorOK;
    unsigned long theCount = (unsigned long)sBatch.mVertices.size();
    if (theCount == 0)
        return theResult;
    unsigned long theScreen = sBatch.mScreen;
    if (sIndices.empty())
        for (unsigned long i = 0; i < kBatchQuads; i++) {
            static const unsigned short kQuad[6] = {0, 1, 2, 2, 1, 3};
            for (unsigned long j = 0; j < 6; j++)
                sIndices.push_back((unsigned short)(i * 4 + kQuad[j]));
        }
    this->Set2DMode(theScreen);
    this->SetTexture(sBatch.mTexture, theScreen);
    if (sBatch.mIsLimited)
        SetSampleLimits(this->mDX7ScreenStates[theScreen]->GetDevice(), sBatch.mLimits[0], sBatch.mLimits[1],
                        sBatch.mLimits[2], sBatch.mLimits[3]);
    if (sBatch.mIsToned)
        SetTone(this->mDX7ScreenStates[theScreen]->GetDevice(), sBatch.mTone);
    GXVERTEX_STD_COLOR* theBuffer;
    this->LockVB(theCount, theScreen, theBuffer);
    memcpy(theBuffer + this->mDX7ScreenStates[theScreen]->mVertexBufferPosition, &sBatch.mVertices[0],
           theCount * sizeof(GXVERTEX_STD_COLOR));
    theResult = this->UnlockVB(theScreen);
    while (true) {
        if (this->mDX7ScreenStates[theScreen]->mDevice->DrawIndexedPrimitiveVB(GXPT_TRIANGLELIST,
                this->mDX7ScreenStates[theScreen]->mVertexBuffer, this->mDX7ScreenStates[theScreen]->mVertexBufferPosition,
                theCount, &sIndices[0], theCount / 4 * 6, 0) != GXERR_WASSTILLDRAWING)
            break;
        PlatSleep(0);
    }
    this->mDX7ScreenStates[theScreen]->mVertexBufferPosition += theCount;
    if (sBatch.mIsLimited)
        SetSampleLimits(this->mDX7ScreenStates[theScreen]->GetDevice(), -1e30f, -1e30f, 1e30f, 1e30f);   // no limit
    if (sBatch.mIsToned)
        SetTone(this->mDX7ScreenStates[theScreen]->GetDevice(), kPlainTone);
    sBatch.mVertices.clear();
    return theResult;
}

// FUNCTION: DX7HR 0x10002c62
// Draws a bitmap as a textured quad, rewriting its vertex UVs in place into the texture's frame; 9 without texture
// DEVIATION: inside Begin2DBatch .. End2DBatch the quad joins the run that waits (Add2DBatch) and is drawn with it
long DX7Rasterizer::Draw(GEBitmap* inBitmap, unsigned long inScreen)
{
    unsigned short theIndices[6] = {0, 1, 2, 2, 1, 3};
    long theResult;
    GETextureCoordinate theTopLeft;
    GETextureCoordinate theTopRight;
    GETextureCoordinate theBottomRight;
    GETextureCoordinate theBottomLeft;
    this->mDrawingAccess->Enter();
    bool theIsBatched = sBatch.mIsOpen && sBatch.mScreen == inScreen;   // DEVIATION: Begin2DBatch
    if (!theIsBatched)
        this->Set2DMode(inScreen);
    GETexture* theTexture = inBitmap->GetTexture(inScreen);
    if (theTexture != NULL) {
        GEVertexArray* theVertices = inBitmap->GetVertexArray();
        float theUVSize = theTexture->GetFrameUVSize();
        if (theUVSize != 1.0f) {
            GETextureCoordinate theCorner = theTexture->GetFrameTopLeftCorner();
            theVertices->GetTextureCoordinate(theTopLeft, 0);
            theVertices->GetTextureCoordinate(theTopRight, 1);
            theVertices->GetTextureCoordinate(theBottomRight, 2);
            theVertices->GetTextureCoordinate(theBottomLeft, 3);
            theTopLeft.SetU(theTopLeft.GetU() * theUVSize + theCorner.GetU());
            theTopLeft.SetV(theTopLeft.GetV() * theUVSize + theCorner.GetV());
            theTopRight.SetU(theTopRight.GetU() * theUVSize + theCorner.GetU());
            theTopRight.SetV(theTopRight.GetV() * theUVSize + theCorner.GetV());
            theBottomRight.SetU(theBottomRight.GetU() * theUVSize + theCorner.GetU());
            theBottomRight.SetV(theBottomRight.GetV() * theUVSize + theCorner.GetV());
            theBottomLeft.SetU(theBottomLeft.GetU() * theUVSize + theCorner.GetU());
            theBottomLeft.SetV(theBottomLeft.GetV() * theUVSize + theCorner.GetV());
            theVertices->SetTextureCoordinate(theTopLeft, 0);
            theVertices->SetTextureCoordinate(theTopRight, 1);
            theVertices->SetTextureCoordinate(theBottomRight, 2);
            theVertices->SetTextureCoordinate(theBottomLeft, 3);
        }
        if (!theIsBatched)
            this->SetTexture(theTexture, inScreen);
        // DEVIATION: a picture cut from a sheet and drawn larger than its source took a little of what lies next to it
        // in the sheet along its edges (smooth sampling reaches half a texel past the cut). Its samples are kept on
        // its own texels; a picture that repeats its texture (coordinates outside 0..1) is left alone
        theVertices->GetTextureCoordinate(theTopLeft, 0);
        theVertices->GetTextureCoordinate(theTopRight, 1);
        theVertices->GetTextureCoordinate(theBottomRight, 2);
        theVertices->GetTextureCoordinate(theBottomLeft, 3);
        float theLimits[4];
        theLimits[0] = (std::min)((std::min)(theTopLeft.GetU(), theTopRight.GetU()), (std::min)(theBottomRight.GetU(), theBottomLeft.GetU()));
        theLimits[1] = (std::min)((std::min)(theTopLeft.GetV(), theTopRight.GetV()), (std::min)(theBottomRight.GetV(), theBottomLeft.GetV()));
        theLimits[2] = (std::max)((std::max)(theTopLeft.GetU(), theTopRight.GetU()), (std::max)(theBottomRight.GetU(), theBottomLeft.GetU()));
        theLimits[3] = (std::max)((std::max)(theTopLeft.GetV(), theTopRight.GetV()), (std::max)(theBottomRight.GetV(), theBottomLeft.GetV()));
        bool theLimited = theLimits[0] >= 0.0f && theLimits[1] >= 0.0f && theLimits[2] <= 1.0f && theLimits[3] <= 1.0f;
        float theBounds[4];   // DEVIATION: (the tone's below)
        memcpy(theBounds, theLimits, sizeof(theBounds));
        if (theLimited) {
            float theHalfU = 0.5f / theTexture->GetWidth();
            float theHalfV = 0.5f / theTexture->GetHeight();
            const float theSampleLimits[4] = {
                (std::min)(theLimits[0] + theHalfU, theLimits[2] - theHalfU), (std::min)(theLimits[1] + theHalfV, theLimits[3] - theHalfV),
                (std::max)(theLimits[0] + theHalfU, theLimits[2] - theHalfU), (std::max)(theLimits[1] + theHalfV, theLimits[3] - theHalfV)};
            memcpy(theLimits, theSampleLimits, sizeof(theLimits));
            if (!theIsBatched)
                SetSampleLimits(this->mDX7ScreenStates[inScreen]->GetDevice(), theLimits[0], theLimits[1], theLimits[2],
                                theLimits[3]);
        }
        // DEVIATION: the bitmap's tone (GEBitmap::SetSaturation, SetIsRound), its ellipse the whole of its coordinates
        // or the bounds it was given (in the texture's frame as its coordinates are)
        if (const float* theRound = inBitmap->GetRoundBounds()) {
            GETextureCoordinate theCorner = theUVSize != 1.0f ? theTexture->GetFrameTopLeftCorner() : GETextureCoordinate();
            float theShift[2] = {theUVSize != 1.0f ? theCorner.GetU() : 0.0f, theUVSize != 1.0f ? theCorner.GetV() : 0.0f};
            for (int i = 0; i < 4; i++)
                theBounds[i] = theRound[i] * theUVSize + theShift[i & 1];
        }
        float theTone[6] = {inBitmap->GetSaturation(), inBitmap->GetIsRound() ? 1.0f : 0.0f, theBounds[0], theBounds[1],
                            theBounds[2], theBounds[3]};
        bool theToned = theTone[0] != 1.0f || theTone[1] != 0.0f;
        if (theIsBatched) {
            this->Add2DBatch(inScreen, theTexture, theLimited ? theLimits : NULL,
                             static_cast<DX7StdColorVertexArray*>(theVertices)->mVertices, theToned ? theTone : NULL);
            this->mDrawingAccess->Leave();
            return kErrorOK;
        }
        if (theToned)
            SetTone(this->mDX7ScreenStates[inScreen]->GetDevice(), theTone);
        GXVERTEX_STD_COLOR* theBuffer;
        this->LockVB(4, inScreen, theBuffer);
        memcpy(theBuffer + this->mDX7ScreenStates[inScreen]->mVertexBufferPosition,
               static_cast<DX7StdColorVertexArray*>(theVertices)->mVertices, 4 * sizeof(GXVERTEX_STD_COLOR));
        DX7MapQuad(theBuffer + this->mDX7ScreenStates[inScreen]->mVertexBufferPosition, true);
        theResult = this->UnlockVB(inScreen);
        while (true) {
            if (this->mDX7ScreenStates[inScreen]->mDevice->DrawIndexedPrimitiveVB(GXPT_TRIANGLELIST,
                    this->mDX7ScreenStates[inScreen]->mVertexBuffer, this->mDX7ScreenStates[inScreen]->mVertexBufferPosition, 4,
                    theIndices, 6, 0) != GXERR_WASSTILLDRAWING)
                break;
            PlatSleep(0);
        }
        this->mDX7ScreenStates[inScreen]->mVertexBufferPosition += 4;
        if (theLimited)
            SetSampleLimits(this->mDX7ScreenStates[inScreen]->GetDevice(), -1e30f, -1e30f, 1e30f, 1e30f);   // no limit
        if (theToned)
            SetTone(this->mDX7ScreenStates[inScreen]->GetDevice(), kPlainTone);
    } else
        theResult = 9;
    this->mDrawingAccess->Leave();
    return theResult;
}

// The half-pixel-ish nudge applied to line end points (a named constant: the original reloads it for every add).
// (provisional name)
static const float kLineOffset = 0.001f;

// FUNCTION: DX7HR 0x10002e88
// Draws lines as one line list, nudging both ends by 0.001; remaps only each first vertex's UV into the texture frame
long DX7Rasterizer::Draw(GELine* inLine, unsigned long inCount, unsigned long inScreen)
{
    GETextureCoordinate theCoordinate;
    unsigned long theVertexCount = inCount * 2;
    long theResult;
    this->mDrawingAccess->Enter();
    this->Flush2DBatch();   // DEVIATION: Begin2DBatch
    this->Set2DMode(inScreen);
    GETexture* theTexture = inLine->GetTexture(inScreen);
    bool theHasTexture = theTexture != NULL;
    this->SetTexture(theTexture, inScreen);
    GXVERTEX_STD_COLOR* theBuffer;
    this->LockVB(theVertexCount, inScreen, theBuffer);
    theBuffer += this->mDX7ScreenStates[inScreen]->mVertexBufferPosition;
    GELine* theLine = inLine;
    for (unsigned long i = 0; i < inCount; i++, theLine++) {
        GEVertexArray* theVertices = theLine->GetVertexArray();
        if (theHasTexture) {
            float theUVSize = theTexture->GetFrameUVSize();
            if (theUVSize != 1.0f) {
                GETextureCoordinate theCorner = theTexture->GetFrameTopLeftCorner();
                theVertices->GetTextureCoordinate(theCoordinate, 0);
                theCoordinate.SetU(theCoordinate.GetU() * theUVSize + theCorner.GetU());
                theCoordinate.SetV(theCoordinate.GetV() * theUVSize + theCorner.GetV());
                theVertices->SetTextureCoordinate(theCoordinate, 0);
            }
        }
        memcpy(theBuffer, static_cast<DX7StdColorVertexArray*>(theVertices)->mVertices, 2 * sizeof(GXVERTEX_STD_COLOR));
        DX7MapVertices(theBuffer, 2, kDX7MapCentre);
        theBuffer[0].x += kLineOffset;
        theBuffer[0].y += kLineOffset;
        theBuffer[1].x += kLineOffset;
        theBuffer[1].y += kLineOffset;
        theBuffer += 2;
    }
    theResult = this->UnlockVB(inScreen);
    while (true) {
        if (this->mDX7ScreenStates[inScreen]->mDevice->DrawPrimitiveVB(GXPT_LINELIST,
                this->mDX7ScreenStates[inScreen]->mVertexBuffer, this->mDX7ScreenStates[inScreen]->mVertexBufferPosition,
                theVertexCount, 0) != GXERR_WASSTILLDRAWING)
            break;
        PlatSleep(0);
    }
    this->mDX7ScreenStates[inScreen]->mVertexBufferPosition += theVertexCount;
    this->mDrawingAccess->Leave();
    return theResult;
}

// FUNCTION: DX7HR 0x10003042
// Draws points as one point list, remapping each point's UV in place into the texture frame
long DX7Rasterizer::Draw(GEPoint* inPoint, unsigned long inCount, unsigned long inScreen)
{
    GETextureCoordinate theCoordinate;
    long theResult;
    this->mDrawingAccess->Enter();
    this->Flush2DBatch();   // DEVIATION: Begin2DBatch
    this->Set2DMode(inScreen);
    GETexture* theTexture = inPoint->GetTexture(inScreen);
    bool theHasTexture = theTexture != NULL;
    this->SetTexture(theTexture, inScreen);
    GXVERTEX_STD_COLOR* theBuffer;
    this->LockVB(inCount, inScreen, theBuffer);
    theBuffer += this->mDX7ScreenStates[inScreen]->mVertexBufferPosition;
    GEPoint* thePoint = inPoint;
    for (unsigned long i = 0; i < inCount; i++, thePoint++) {
        GEVertexArray* theVertices = thePoint->GetVertexArray();
        if (theHasTexture) {
            float theUVSize = theTexture->GetFrameUVSize();
            if (theUVSize != 1.0f) {
                GETextureCoordinate theCorner = theTexture->GetFrameTopLeftCorner();
                theVertices->GetTextureCoordinate(theCoordinate, 0);
                theCoordinate.SetU(theCoordinate.GetU() * theUVSize + theCorner.GetU());
                theCoordinate.SetV(theCoordinate.GetV() * theUVSize + theCorner.GetV());
                theVertices->SetTextureCoordinate(theCoordinate, 0);
            }
        }
        memcpy(theBuffer, static_cast<DX7StdColorVertexArray*>(theVertices)->mVertices, sizeof(GXVERTEX_STD_COLOR));
        DX7MapVertices(theBuffer, 1, kDX7MapCentre);
        theBuffer++;
    }
    theResult = this->UnlockVB(inScreen);
    while (true) {
        if (this->mDX7ScreenStates[inScreen]->mDevice->DrawPrimitiveVB(GXPT_POINTLIST,
                   this->mDX7ScreenStates[inScreen]->mVertexBuffer, this->mDX7ScreenStates[inScreen]->mVertexBufferPosition,
                   inCount, 0) != GXERR_WASSTILLDRAWING)
            break;
        PlatSleep(0);
    }
    this->mDX7ScreenStates[inScreen]->mVertexBufferPosition += inCount;
    this->mDrawingAccess->Leave();
    return theResult;
}

// FUNCTION: DX7HR 0x100031b6
// Draws a rhombus as an untextured quad
// DEVIATION: inside Begin2DBatch .. End2DBatch the quad joins the run that waits (Add2DBatch) and is drawn with it
long DX7Rasterizer::Draw(GERhombus* inRhombus, unsigned long inScreen)
{
    unsigned short theIndices[6] = {0, 1, 2, 2, 1, 3};
    long theResult;
    this->mDrawingAccess->Enter();
    if (this->Add2DBatch(inScreen, NULL, NULL,
                         static_cast<DX7StdColorVertexArray*>(inRhombus->GetVertexArray())->mVertices)) {
        this->mDrawingAccess->Leave();
        return kErrorOK;
    }
    this->Set2DMode(inScreen);
    this->SetTexture(NULL, inScreen);
    GEVertexArray* theVertices = inRhombus->GetVertexArray();
    GXVERTEX_STD_COLOR* theBuffer;
    this->LockVB(4, inScreen, theBuffer);
    memcpy(theBuffer + this->mDX7ScreenStates[inScreen]->mVertexBufferPosition,
           static_cast<DX7StdColorVertexArray*>(theVertices)->mVertices, 4 * sizeof(GXVERTEX_STD_COLOR));
    DX7MapQuad(theBuffer + this->mDX7ScreenStates[inScreen]->mVertexBufferPosition, false);
    theResult = this->UnlockVB(inScreen);
    while (true) {
        if (this->mDX7ScreenStates[inScreen]->mDevice->DrawIndexedPrimitiveVB(GXPT_TRIANGLELIST,
                   this->mDX7ScreenStates[inScreen]->mVertexBuffer, this->mDX7ScreenStates[inScreen]->mVertexBufferPosition, 4,
                   theIndices, 6, 0) != GXERR_WASSTILLDRAWING)
            break;
        PlatSleep(0);
    }
    this->mDX7ScreenStates[inScreen]->mVertexBufferPosition += 4;
    this->mDrawingAccess->Leave();
    return theResult;
}

// One text draw (platform/PlatFont.h; GDI in the original, with the same steps): background mode and colours, the
// font, alignment by the text extent, the shadow 1 pixel down-right for shadow fonts, then the text; clipped to inClip
// when given. A GXSurface::DrawText callback: the target covers the surface from (inOriginX, inOriginY).
struct DX7TextJob {
    GEText* mText;
    const RECT* mClip;
    long mResult;
};

static uint32_t DX7TextColor(const GEColor& inColor)
{
    return ((uint32_t)(BYTE)(inColor.GetRed() * 255.0f) << 16) | ((uint32_t)(BYTE)(inColor.GetGreen() * 255.0f) << 8) |
           (uint32_t)(BYTE)(inColor.GetBlue() * 255.0f);
}

// The bytes of a text's string (UWideString::GetLength counts its characters, which a double-byte code page's take two
// bytes each: platform/PlatString.h), as the font measures and draws them
static uint32_t DX7TextBytes(GEText* inText)
{
    return (uint32_t)strlen((const char*)inText->GetText());
}

static bool DX7DrawTextPlat(const PlatFontTarget& inTarget, long inOriginX, long inOriginY, void* inJob)
{
    DX7TextJob* theJob = static_cast<DX7TextJob*>(inJob);
    GEText* inText = theJob->mText;
    GEFont* theFont = inText->GetFont();
    theFont->Reference();
    PlatFont* thePlatFont = theFont->GetOSFont();
    if (thePlatFont == NULL) {
        theFont->Dereference();
        theJob->mResult = kErrorNativeError;
        return true;
    }
    const char* theString = inText->GetText();
    uint32_t theLength = DX7TextBytes(inText);
    PlatFontRect theClip = {0, 0, inTarget.mWidth, inTarget.mHeight};
    if (theJob->mClip) {   // ETO_CLIPPED
        theClip.mLeft = theJob->mClip->left - inOriginX;
        theClip.mTop = theJob->mClip->top - inOriginY;
        theClip.mRight = theJob->mClip->right - inOriginX;
        theClip.mBottom = theJob->mClip->bottom - inOriginY;
    }
    GE2DPoint theLocation = inText->GetLocation();
    int32_t theWidth = PlatFontMeasure(thePlatFont, theString, theLength);
    if (inText->GetAlignment() == kTextAlignCenter)
        theLocation.SetX(theLocation.GetX() - theWidth / 2);
    else if (inText->GetAlignment() == kTextAlignRight)
        theLocation.SetX(theLocation.GetX() - theWidth);
    int theOpaque = inText->GetIsTransparent() ? 0 : 1;
    uint32_t theBackground = DX7TextColor(inText->GetBgColor());
    if (theFont->GetFontStyle() & kFontStyleShadow) {
        uint32_t theShade = inText->GetFgColor().GetRed() + inText->GetFgColor().GetGreen() +
                            inText->GetFgColor().GetBlue() > 0.1f ? 0 : 0xffffff;
        PlatFontDraw(thePlatFont, theString, theLength, (long)theLocation.GetX() + 1 - inOriginX,
                     (long)theLocation.GetY() + 1 - inOriginY, theShade, theOpaque, theBackground, &theClip, &inTarget);
    }
    PlatFontDraw(thePlatFont, theString, theLength, (long)theLocation.GetX() - inOriginX,
                 (long)theLocation.GetY() - inOriginY, DX7TextColor(inText->GetFgColor()), theOpaque, theBackground,
                 &theClip, &inTarget);
    theFont->Dereference();
    return true;
}

// The pixels a text draw can touch: its aligned extent with the shadow and a margin for overhangs, within inClip
static RECT DX7TextBounds(GEText* inText, const RECT* inClip)
{
    RECT theBounds = {0, 0, 0, 0};
    PlatFont* theFont = inText->GetFont()->GetOSFont();
    long theWidth = 0, theHeight = 0;
    if (theFont != NULL) {
        PlatFontMetrics theMetrics;
        PlatFontGetMetrics(theFont, &theMetrics);
        theWidth = PlatFontMeasure(theFont, inText->GetText(), DX7TextBytes(inText));
        theHeight = theMetrics.mHeight;
    }
    GE2DPoint theLocation = inText->GetLocation();
    if (inText->GetAlignment() == kTextAlignCenter)
        theLocation.SetX(theLocation.GetX() - theWidth / 2);
    else if (inText->GetAlignment() == kTextAlignRight)
        theLocation.SetX(theLocation.GetX() - theWidth);
    long theMargin = theHeight / 2 + 2;
    theBounds.left = (long)theLocation.GetX() - theMargin;
    theBounds.top = (long)theLocation.GetY() - 2;
    theBounds.right = (long)theLocation.GetX() + theWidth + theMargin;
    theBounds.bottom = (long)theLocation.GetY() + theHeight + 3;
    if (inClip) {
        theBounds.left = max(theBounds.left, inClip->left);
        theBounds.top = max(theBounds.top, inClip->top);
        theBounds.right = min(theBounds.right, inClip->right);
        theBounds.bottom = min(theBounds.bottom, inClip->bottom);
    }
    return theBounds;
}

// The key of a text draw's pixels in its bounds (GXSurface::DrawText keeps the drawn text by it): what DX7DrawTextPlat
// draws with, its place in the bounds and the clip's, then the string
static std::string DX7TextKey(GEText* inText, const RECT* inClip, const RECT& inBounds)
{
    std::string theKey;
    GEFont* theFont = inText->GetFont();
    PlatFont* thePlatFont = theFont->GetOSFont();
    if (thePlatFont == NULL)
        return theKey;
    GE2DPoint theLocation = inText->GetLocation();
    int32_t theWidth = PlatFontMeasure(thePlatFont, inText->GetText(), DX7TextBytes(inText));
    if (inText->GetAlignment() == kTextAlignCenter)
        theLocation.SetX(theLocation.GetX() - theWidth / 2);
    else if (inText->GetAlignment() == kTextAlignRight)
        theLocation.SetX(theLocation.GetX() - theWidth);
    char theHead[192];
    int theLength = snprintf(theHead, sizeof(theHead), "%p %lx %lx %lx %d %lx %ld %ld|", (void*)thePlatFont,
                             (unsigned long)DX7TextColor(inText->GetFgColor()),
                             (unsigned long)DX7TextColor(inText->GetBgColor()),
                             (unsigned long)(inText->GetFgColor().GetRed() + inText->GetFgColor().GetGreen() +
                                             inText->GetFgColor().GetBlue() > 0.1f),
                             inText->GetIsTransparent() ? 0 : 1, (unsigned long)theFont->GetFontStyle(),
                             (long)theLocation.GetX() - inBounds.left, (long)theLocation.GetY() - inBounds.top);
    theKey.assign(theHead, theLength);
    if (inClip) {
        theLength = snprintf(theHead, sizeof(theHead), "%ld %ld %ld %ld|", inClip->left - inBounds.left,
                             inClip->top - inBounds.top, inClip->right - inBounds.left, inClip->bottom - inBounds.top);
        theKey.append(theHead, theLength);
    }
    theKey.append((const char*)inText->GetText(), DX7TextBytes(inText));
    return theKey;
}

// Draws a text on the target: onto the GPU copy of a GPU-resident target (no read-back), else onto its CPU copy (a
// text-locked surface: the glyph atlases). On the GPU copy the text is drawn whole and kept by a key with no clip, and
// only what of it is inside the clip is put on the target: a text a clip cuts at a new place each frame (a list or a
// tree scrolled) is drawn once, not once for each place
static long DX7DrawText(GEText* inText, const RECT* inClip, GESurface* inTarget)
{
    GXSurface* theSurface = *static_cast<DX7Surface*>(inTarget);
    const bool theIsGPU = theSurface->IsGPUResident();
    DX7TextJob theJob = {inText, theIsGPU ? NULL : inClip, kErrorOK};
    RECT theBounds = DX7TextBounds(inText, theIsGPU ? NULL : inClip);
    std::string theKey = theIsGPU ? DX7TextKey(inText, NULL, theBounds) : std::string();
    if (theSurface->DrawText(theBounds, DX7DrawTextPlat, &theJob, theKey.empty() ? NULL : theKey.c_str(),
                             theKey.size(), theIsGPU ? inClip : NULL) != GX_OK && theJob.mResult == kErrorOK)
        theJob.mResult = kErrorNativeError;
    return theJob.mResult;
}

// FUNCTION: DX7HR 0x100032a9
// Draws a text with GDI on the target, aligned; shadow fonts get a black or white shadow 1 pixel down-right
long DX7Rasterizer::Draw(GEText* inText, GESurface* inTarget)
{
    return DX7DrawText(inText, NULL, inTarget);
}

// FUNCTION: DX7HR 0x100034e8
// Draws a text clipped to a rectangle: with the font's bitmap font when it has one, else with GDI (aligned, shadowed)
long DX7Rasterizer::Draw(GEText* inText, const GERectangle& inRectangle, GESurface* inTarget)
{
    if (inText->GetFont()->GetFontBitmap() != NULL)
        return inText->GetFont()->GetFontBitmap()->Draw(inText, inRectangle, this, 0);
    RECT theClip;
    theClip.top = UMFloor(inRectangle.GetTop());
    theClip.left = UMFloor(inRectangle.GetLeft());
    theClip.right = UMFloor(inRectangle.GetRight());
    theClip.bottom = UMFloor(inRectangle.GetBottom());
    return DX7DrawText(inText, &theClip, inTarget);
}

// COMDATs this unit is the first (link order) to instantiate, then the template-static init chain head and atexit
// registrars (GELOD x3, then U2DSparseArray):
// TEMPLATE: DX7HR 0x100037d0
// SYNTHETIC: DX7HR 0x100037e2
// SYNTHETIC: DX7HR 0x1000380a
// SYNTHETIC: DX7HR 0x10003816
// SYNTHETIC: DX7HR 0x10003822
// SYNTHETIC: DX7HR 0x1000382e

// DX7HRTnLDisplay.dll (the T&L twin builds this unit unchanged): the same functions at their twin addresses.
// SYNTHETIC: DX7HRTNL 0x10002b83
// SYNTHETIC: DX7HRTNL 0x10002b8d
// SYNTHETIC: DX7HRTNL 0x10002b9e
// SYNTHETIC: DX7HRTNL 0x10002baa
// SYNTHETIC: DX7HRTNL 0x10002bb5
// SYNTHETIC: DX7HRTNL 0x10002bbf
// SYNTHETIC: DX7HRTNL 0x10002bd0
// SYNTHETIC: DX7HRTNL 0x10002bdc
// SYNTHETIC: DX7HRTNL 0x10002be7
// SYNTHETIC: DX7HRTNL 0x10002bf1
// SYNTHETIC: DX7HRTNL 0x10002c02
// SYNTHETIC: DX7HRTNL 0x10002c0e
// SYNTHETIC: DX7HRTNL 0x10002c19
// SYNTHETIC: DX7HRTNL 0x10002c23
// SYNTHETIC: DX7HRTNL 0x10002c34
// SYNTHETIC: DX7HRTNL 0x10002c40
// SYNTHETIC: DX7HRTNL 0x10002c4b
// SYNTHETIC: DX7HRTNL 0x10002c55
// SYNTHETIC: DX7HRTNL 0x10002c66
// SYNTHETIC: DX7HRTNL 0x10002c72
// SYNTHETIC: DX7HRTNL 0x10002c7d
// SYNTHETIC: DX7HRTNL 0x10002c87
// SYNTHETIC: DX7HRTNL 0x10002c98
// SYNTHETIC: DX7HRTNL 0x10002ca4
// SYNTHETIC: DX7HRTNL 0x10002caf
// SYNTHETIC: DX7HRTNL 0x10002cb9
// SYNTHETIC: DX7HRTNL 0x10002cca
// SYNTHETIC: DX7HRTNL 0x10002cd6
// FUNCTION: DX7HRTNL 0x10002ce1
// FUNCTION: DX7HRTNL 0x10002f07
// FUNCTION: DX7HRTNL 0x100030c1
// FUNCTION: DX7HRTNL 0x10003235
// FUNCTION: DX7HRTNL 0x10003328
// FUNCTION: DX7HRTNL 0x10003567
// SYNTHETIC: DX7HRTNL 0x1000384f
// SYNTHETIC: DX7HRTNL 0x10003877
// SYNTHETIC: DX7HRTNL 0x10003883
// SYNTHETIC: DX7HRTNL 0x1000388f
// SYNTHETIC: DX7HRTNL 0x1000389b
