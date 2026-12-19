// C:\EEX\Empire Earth\UI Events\EEUIEScrollZoomEvents.cpp (file name inferred: no __FILE__; RTTI classes
// EEUIEGrabScroll, EEUIEKeyboardScroll, EEUIEHotKeyZoom). The camera's grab scroll, keyboard scroll and hot-key zoom
// events: 0x1d99ff..0x1d9d67. One unit, not three: their constants are one .rdata run right after the game settings
// unit's vtables (0x446480 0.05 keyboard, 0x446484 0.07 grab, 0x446488/0x44648c zoom), so the keyboard's constant
// precedes the grab's although the grab's code comes first (definition order in one object). Their ctors/??_G sit with
// their creators elsewhere. 0x1d9d67 (PlayerTypeFromMenu, called only by the lobby: 0x1db039, 0x1db068) is the first
// function of EEUIELobbyEvents.cpp, so this unit ends at 0x1d9d67. Unit flags: the exe module set.
#include <windows.h>
#include <mbstring.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>

#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"

#include "ee/EEModOverride.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EECameraControl.h"
#include "ee/EEWorld.h"
#include "ee/EEMouse.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEUIEGrabScroll.h"
#include <math.h>
#include "lle/GE3DPoint.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GE3DLine.h"
#include "lle/GEVector.h"
#include "ee/EEMap.h"   // DEVIATION: the grab scroll that holds the ground
#include "ee/EEGraphics.h"
#include "ee/EEUIEKeyboardScroll.h"
#include "ee/EEUIEHotKeyZoom.h"

static const float kKeyboardScrollFactor = 0.05f;
static const float kGrabScrollFactor = 0.07f;
static const float kZoomStepMinimum = 0.0035f;
static const float kZoomStepScale = 0.00649999967f;

// DEVIATION: not in the original. The grab scroll that holds the ground (config.ini's "Grab Scroll Holds Ground"):
// the ground point under the pointer when the button went down stays under the pointer, which is left free, while
// the button is held. The renderer scrolls the camera for it at each frame, before the frame reads its view
// (EEScrollGrabGround), by the pointer's place then, and the frame draws the game's own pointer at that place
// (RTSMouseDrawOwnPointer): the ground and the pointer of one frame are of one moment. (Scrolled at the mouse's
// moves under the system's pointer, the pointer was on the screen the frames waiting to be shown before the ground.)
// The view when the grab began is kept (sGrabView), with the point (sGrabGround): the camera only slides over the
// ground during a grab, so the ground a screen point shows is the ground it showed in that view, on the level of
// the held point, plus the way the camera has gone since (sGrabGone, summed from the camera's own focus at each
// scroll). A zoom or a mode change during the grab begins it anew at the pointer. sGrabLock: the interface thread
// begins and ends a grab, the graphics thread scrolls it.
static std::mutex sGrabLock;
static bool sGrabHoldsGround;
static GEViewport sGrabView;
static bool sGrabOrthographic;
static GE3DPoint sGrabGround;
static float sGrabGoneX;
static float sGrabGoneY;
static float sGrabZoom;
static long sGrabMode;

// The ground a screen point showed in the grab's view, on the level of inZ (EEMap::GetScreenLine's line, in that view)
static bool GetGrabViewGround(const GE2DPoint& inPoint, float inZ, GE3DPoint& outGround)
{
    GE3DPoint theNear;
    GE3DPoint theFar;
    GE3DLine theLine;
    float theT;
    double theScale = 1.0f / sGrabView.GetHalfWidth();
    GE3DPoint thePoint((inPoint.GetX() - sGrabView.GetXCenter()) * theScale,
                       -((inPoint.GetY() - sGrabView.GetYCenter()) * theScale), 0.0f);
    GE3DPoint theFarPoint(thePoint.GetX(), thePoint.GetY(), 1.0f);
    if (!sGrabOrthographic) {
        sGrabView.DenormalizePerspectivePoint(thePoint, sGrabView.GetFrontClippingDistance(), theNear);
        sGrabView.DenormalizePerspectivePoint(theFarPoint, sGrabView.GetRearClippingDistance(), theFar);
    } else {
        sGrabView.DenormalizeOrthographicPoint(thePoint, theNear);
        sGrabView.DenormalizeOrthographicPoint(theFarPoint, theFar);
    }
    theLine.Define(theNear, theFar);
    return theLine.SolveForZ(inZ, theT, outGround);
}

// The grab begun at inPointer: false when it is not over the map (the grab is the original's then). Under sGrabLock
static bool BeginGrabGround(const GE2DPoint& inPointer)
{
    EEMap* theMap = gWorld.mMap;
    GE3DLine theLine;
    sGrabHoldsGround = false;
    if (theMap == NULL || gWorld.mCameraControl.mLocked)
        return false;
    theMap->GetScreenLine(inPointer, theLine);
    if (theMap->GetLocationOnLine(theLine, sGrabGround, true) == NULL)
        return false;
    sGrabView = gViewport;
    sGrabOrthographic = gOrthographicView;
    sGrabGoneX = 0.0f;
    sGrabGoneY = 0.0f;
    sGrabZoom = gWorld.mCameraControl.GetZoom();
    sGrabMode = gWorld.mCameraControl.mMode;
    sGrabHoldsGround = true;
    return true;
}

// The camera scrolled so that the held ground is under inPointer (under sGrabLock). EECameraControl::Scroll moves the
// focus over the ground by its arguments' length, along the ground direction its view gives them, so they are that
// direction's screen delta with the ground way's length
static void ScrollGrabGround(const GE2DPoint& inPointer)
{
    EECameraControl& theCamera = gWorld.mCameraControl;
    GE3DPoint theShown;
    GEVector theAcross;
    GEVector theUp;
    // (a zoom or another mode: another view; the grab goes on from what the pointer is over now)
    if (theCamera.GetZoom() != sGrabZoom || theCamera.mMode != sGrabMode ||
        (theCamera.mFraction < 1.0f && theCamera.mStartOffset.DistanceTo(theCamera.mEndOffset) > 0.001f)) {
        BeginGrabGround(inPointer);
        return;
    }
    if (!GetGrabViewGround(inPointer, sGrabGround.GetZ(), theShown))
        return;
    // the way the camera has yet to go: the held ground, less what the pointer shows now
    float theGroundX = sGrabGround.GetX() - (theShown.GetX() + sGrabGoneX);
    float theGroundY = sGrabGround.GetY() - (theShown.GetY() + sGrabGoneY);
    float theLength = (float)sqrt(theGroundX * theGroundX + theGroundY * theGroundY);
    theCamera.mView.Apply(GEVector(1.0f, 0.0f, 0.0f), theAcross);
    theCamera.mView.Apply(GEVector(0.0f, 1.0f, 0.0f), theUp);
    float theDeterminant = theAcross.GetX() * theUp.GetY() - theUp.GetX() * theAcross.GetY();
    if (theDeterminant > -0.000001f && theDeterminant < 0.000001f)
        return;
    float theX = (theGroundX * theUp.GetY() - theUp.GetX() * theGroundY) / theDeterminant;
    float theY = (theAcross.GetX() * theGroundY - theGroundX * theAcross.GetY()) / theDeterminant;
    float theScreenLength = (float)sqrt(theX * theX + theY * theY);
    if (theScreenLength <= 0.0f || theLength <= 0.0f)
        return;
    float theWasX = theCamera.mEndFocus.GetX();
    float theWasY = theCamera.mEndFocus.GetY();
    theCamera.Scroll(theX / theScreenLength * theLength, theY / theScreenLength * theLength);
    // (what the camera did go: the map's edges stop it)
    sGrabGoneX += theCamera.mEndFocus.GetX() - theWasX;
    sGrabGoneY += theCamera.mEndFocus.GetY() - theWasY;
}

// DEVIATION: not in the original. Whether a grab scroll that holds the ground is going on: the pointer is free
// then, and the screen's edges do not scroll (EEAScroll::Update)
bool EEGrabScrollHoldsGround()
{
    ISEntity* theButton = NULL;
    if (!sGrabHoldsGround || gISMouse == NULL)
        return false;
    gISMouse->GetEntity(kMouseMiddleButton, theButton);
    return theButton != NULL && theButton->GetValue() != 0;
}

// DEVIATION: not in the original. The grab scroll that holds the ground, by the renderer at each frame before the
// frame reads its view (EEGraphics::FrameStarting): the camera scrolled by the pointer's place now, and that place
// given to the frame's own pointer.
// The frames take the pointer over from the system at the first move of the mouse after the button went down, and
// give it back at the first move after the button was let go: the two pointers reach the screen by different ways,
// so for a frame or two of a change both or neither draw the picture's half-clear edge, which shows on a pointer
// at rest and not on one that moves. A pointer at rest is never changed.
void EEScrollGrabGround()
{
    static bool sDrawsPointer = false;   // (the graphics thread's, as the two below)
    static bool sWasRead = false;
    static float sWasX = 0.0f, sWasY = 0.0f;
    bool theGrabbing = EEGrabScrollHoldsGround();
    if (!theGrabbing && !sDrawsPointer) {
        sWasRead = false;
        return;
    }
    // the pointer's place now, read from the system for this frame (the interface's is a pass old)
    float theX, theY;
    float theWidth = (float)gGameWindow->GetWidth();
    float theHeight = (float)gGameWindow->GetHeight();
    if (!gISMouse->GetPointer(theX, theY)) {
        theX = theWidth > 0.0f ? gMouse->mPosition.GetX() / theWidth : 0.0f;
        theY = theHeight > 0.0f ? gMouse->mPosition.GetY() / theHeight : 0.0f;
    }
    bool theMoved = sWasRead && (theX != sWasX || theY != sWasY);
    sWasRead = true;
    sWasX = theX;
    sWasY = theY;
    {
        std::lock_guard<std::mutex> theLock(sGrabLock);
        theGrabbing = theGrabbing && sGrabHoldsGround;
        if (theGrabbing)
            ScrollGrabGround(GE2DPoint(theWidth * theX, theHeight * theY));
    }
    if (theMoved)
        sDrawsPointer = theGrabbing;
    RTSMouseDrawOwnPointer(sDrawsPointer, theX, theY);
}

// FUNCTION: EXE 0x5d99ff
// Middle-button grab scroll: while held, scrolls the camera by the mouse motion (scaled by zoom and grab speed)
// and takes over mouse-move events with the cursor frozen; release restores them
// DEVIATION: with config.ini's "Grab Scroll Holds Ground" the ground under the pointer when the button goes down
// stays under the pointer, which is left free (ScrollGrabGround). Without it, the default, the scroll is the
// original's: the pointer stands still and the camera goes the mouse's way, by the mouse's motion times the zoom and
// the "Grab Scroll Speed" setting
// DEVIATION (native mods): preserve both the form and the triggering entity.
EE_OVERRIDABLE(presentation)
long EEUIEGrabScroll::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    ISEntity* theX;
    ISEntity* theY;
    ISEntity* theButton;
    gISMouse->GetEntity(kMouseXAxis, theX);
    gISMouse->GetEntity(kMouseYAxis, theY);
    gISMouse->GetEntity(kMouseMiddleButton, theButton);
    if (!theButton)
        return kErrorOK;
    if (this->mIsGrabbing) {
        float theSpeed = gGamePreferences.mSettings.GetGrabScrollSpeed();
        float theZoom = gWorld.mCameraControl.GetZoom();
        float theDX = theX->GetValue() * (theZoom + 0.5f) * (theSpeed + 0.5f) * kGrabScrollFactor;
        float theDY = -(theY->GetValue() * (gGamePreferences.mSettings.GetGrabScrollSpeed() + 0.5f)
                        * (gWorld.mCameraControl.GetZoom() + 0.5f) * kGrabScrollFactor);
        // DEVIATION: not while the ground is held under the pointer (the renderer scrolls: EEScrollGrabGround)
        if (!sGrabHoldsGround && (theDX != 0.0f || theDY != 0.0f))
            gWorld.mCameraControl.Scroll(theDX, theDY);
        if (theButton->GetValue() == 0) {
            this->mIsGrabbing = false;
            inForm->SetMouseMoveEvent(this->mSavedMouseMoveEvent);
            if (this->mSavedMouseMoveEvent) {
                this->mSavedMouseMoveEvent->Dereference();
                this->mSavedMouseMoveEvent = NULL;
            }
            gMouse->mIsFrozen = false;
            {
                std::lock_guard<std::mutex> theLock(sGrabLock);   // DEVIATION: the held ground let go
                sGrabHoldsGround = false;
            }
        }
    } else if (theButton->GetValue() == 1) {
        this->mIsGrabbing = true;
        this->mSavedMouseMoveEvent = inForm->GetMouseMoveEvent();
        if (this->mSavedMouseMoveEvent)
            this->mSavedMouseMoveEvent->Reference();
        inForm->SetMouseMoveEvent(this);
        // DEVIATION: the pointer is left free where the grab holds the ground (was always frozen)
        {
            std::lock_guard<std::mutex> theLock(sGrabLock);
            gMouse->mIsFrozen =
                !(gGamePreferences.mSettings.mGrabScrollHoldsGround != 0 && BeginGrabGround(gMouse->mPosition));
        }
    }
    return kErrorOK;
}

// DEVIATION: not in the original. The held arrow keys: the direction's key and when the hotkey last fired it
// (EEUIEKeyboardScroll::ProcessEvent), for EEScrollHeldKeys. The original scrolled one step a pass of the interface
// thread, so its speed was the passes' rate (about 470 a second) and the view moved by the passes each frame saw; the
// renderer scrolls one step for each kKeyboardScrollPass seconds, the speed it had at that rate
static const double kKeyboardScrollPass = 1.0 / 470.0;
// a direction is held while its key is down and the hotkey fired it within this (a chat line or a menu over the game
// takes the keys from it)
static const long long kKeyboardScrollHeld = 100000;   // microseconds
static ISEntity* volatile sHeldKeys[4];
static std::atomic<long long> sHeldSince[4];
// DEVIATION: ours. When a mod last held each direction (EEHoldScrollDirection), held as a key is
static std::atomic<long long> sModHeldSince[4];

static long long HeldNow()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// DEVIATION: not in the original. A mod holds the direction (ee.ui.scroll_camera, ee/EEModUI.h)
void EEHoldScrollDirection(unsigned long inDirection)
{
    sModHeldSince[inDirection].store(HeldNow(), std::memory_order_relaxed);
}

// FUNCTION: EXE 0x5d9b6f
// Scrolls the camera one step up, down, left or right, scaled by zoom and the grab scroll speed setting
// DEVIATION: marks the direction as held instead: the renderer scrolls it at each frame (EEScrollHeldKeys)
// DEVIATION (native mods): preserve both the form and the triggering entity.
EE_OVERRIDABLE(presentation)
long EEUIEKeyboardScroll::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    unsigned long theDirection = this->mDirection & 3;
    // DEVIATION: nothing while an edit box has the keyboard: the arrows move its caret (the form runs its hot keys all
    // the same, and the original scrolled the camera as the player moved through the text)
    if (inForm != NULL && inForm->GetIsEditBoxKeyboardCaptured()) {
        sHeldKeys[theDirection] = NULL;
        return kErrorOK;
    }
    UIHotKey* theHotKey = dynamic_cast<UIHotKey*>(inEntity);
    sHeldKeys[theDirection] = theHotKey != NULL ? theHotKey->GetKey() : NULL;
    sHeldSince[theDirection].store(HeldNow(), std::memory_order_relaxed);
    return kErrorOK;
}

// DEVIATION: not in the original. The original's step of each held direction (EEUIEKeyboardScroll::ProcessEvent's) for
// the seconds given, at kKeyboardScrollPass seconds a step, in one scroll
void EEScrollHeldKeys(float inSeconds)
{
    long long theNow = HeldNow();
    float theDX = 0.0f;
    float theDY = 0.0f;
    float theSpeed = gGamePreferences.mSettings.GetGrabScrollSpeed() + 0.5f;
    float theZoom = gWorld.mCameraControl.GetZoom() + 0.5f;
    float theSteps = (float)(inSeconds / kKeyboardScrollPass);
    for (unsigned long theDirection = 0; theDirection < 4; theDirection++) {
        ISEntity* theKey = sHeldKeys[theDirection];
        // DEVIATION: a direction a mod holds (EEHoldScrollDirection) scrolls as a held key does
        if ((theKey == NULL ||
             theNow - sHeldSince[theDirection].load(std::memory_order_relaxed) > kKeyboardScrollHeld ||
             theKey->GetValue() == 0) &&
            theNow - sModHeldSince[theDirection].load(std::memory_order_relaxed) > kKeyboardScrollHeld)
            continue;
        switch (theDirection) {
        case 0:
            theDY += theSpeed * theZoom * kKeyboardScrollFactor * theSteps;
            break;
        case 1:
            theDY -= theZoom * (theSpeed * kKeyboardScrollFactor) * theSteps;
            break;
        case 2:
            theDX -= theZoom * (theSpeed * kKeyboardScrollFactor) * theSteps;
            break;
        case 3:
            theDX += theSpeed * theZoom * kKeyboardScrollFactor * theSteps;
            break;
        }
    }
    if (theDX != 0.0f || theDY != 0.0f)
        gWorld.mCameraControl.Scroll(theDX, theDY);
}

// FUNCTION: EXE 0x5d9c3b
// Zooms the camera one step in or out (step grows with zoom), clamped to 0..1; in camera mode 3 (outside a
// cinematic) returns to mode 0 at the default zoom instead; nothing when zooming is disabled
// DEVIATION (native mods): preserve both the form and the triggering entity.
EE_OVERRIDABLE(presentation)
long EEUIEHotKeyZoom::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    float theZoom = gWorld.mCameraControl.GetZoom();
    float theAngle = theZoom * 1.5707964f;
    float theStep = min(max(UMCos(1.5707964f - theAngle), 0.0f), 1.0f);
    if (gGamePreferences.mSettings.mZoomEnabled) {
        if (!gWorld.mInCinematic && gWorld.mCameraControl.mMode == 3) {
            gWorld.mCameraControl.SetMode(0);
            gWorld.mCameraControl.ResetZoom();
            gWorld.mCameraControl.SetChanged();
        } else {
            theStep = theStep * kZoomStepScale + kZoomStepMinimum;
            if (this->mDirection == 0)
                theZoom = theZoom - theStep;
            else
                theZoom = theZoom + theStep;
            theZoom = min(max(theZoom, 0.0f), 1.0f);
            gWorld.mCameraControl.SetZoom(theZoom);
        }
    }
    return kErrorOK;
}
