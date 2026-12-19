// C:\EEX\Empire Earth\UI Events\EEUIEGameSettingsEvents.cpp (file name inferred: no __FILE__; class prefix
// EEUIEGSE).
// The game settings form's events (form 5: audio, interface and video tabs): 0x1d6b94..0x1d99ff. The unit starts with
// the init chain of sMusicFileName (the FormationChange unit ends at 0x1d6b94) and ends with the template COMDATs of
// the video-mode sort and the never-inlined EEGamePreferences::GetSettings COMDAT (0x1d99fb); the generic camera
// events that follow (EEUIEGrabScroll 0x1d99ff, ...) are another class family. The ProcessEvents are in alphabetical
// class order, then the two AoC additions (GraphicsQuality, AdvancedGraphicsSettingsChanged); the file-static helpers
// follow in address order (forward-declared). Unit flags: the exe module set.
#include <windows.h>
#include <mbstring.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>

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
#include "lle/PIMModule.h"
#include "lle/SEConductor.h"
#include "lle/SEMixer.h"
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
#include "lle/UICheckBox.h"
#include "lle/UIRadioButton.h"
#include "lle/UISlider.h"
#include "lle/UIAnchor.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UITextLabel.h"
#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "lle/UIEditBox.h"
#include "lle/UIComboBox.h"
#include "lle/UIESliderChange.h"
#include "lle/NEMessage.h"
#include "lle/NEProtocol.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/UIFormManager.h"
#include "lle/UResourceFile.h"

#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EECameraControl.h"
#include "ee/EEWorld.h"
#include "ee/EEMouse.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/RTSGraphics.h"
#include "ee/EEMusicManager.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EECommunications.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEDisplayDevices.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIEGameSettingsEvents.h"
#include "../Mods/EEModSettingsPage.h"   // DEVIATION: the Mods page
#include "gx/GX.h"   // DEVIATION: the adapter that draws (the Video page's card)
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE
extern unsigned long& gGameWindowWidth;     // Empire Earth.cpp: the game's size now
extern unsigned long& gGameWindowHeight;
static UWideString sMusicFileName;          // 0x562f78 (init chain 0x1d6b94): the form's music while it is open
static bool sInGame;                        // 0x562f8c: opened from the game (InGameOpen), not the main screen

// the game view rectangle the settings reset (0x4463c0..: separate .rdata words, so named constants)
static const float kGameViewLeft = 0.0f;
static const float kGameViewRight = 1600.0f;
static const float kGameViewTop = 35.0f;
static const float kGameViewBottom = 1085.0f;
static const float kMinimumMouseSensitivity = 0.01f;
// the graphics quality presets (0..4): the radio groups (0x4463d4, 0x4463e8) and the check boxes 82..88, 105
static const long kQualityRadios1[5] = { 0, 1, 1, 2, 2 };
static const long kQualityRadios2[5] = { 0, 1, 1, 2, 2 };
static const bool kQualityCheck82[5] = { false, false, false, false, true };
static const bool kQualityCheck83[5] = { false, false, false, true, true };
static const bool kQualityCheck84[5] = { false, false, false, true, true };
static const bool kQualityCheck85[5] = { true, true, true, true, true };
static const bool kQualityCheck86[5] = { false, false, true, true, true };
static const bool kQualityCheck87[5] = { false, false, true, true, true };
static const bool kQualityCheck88[5] = { false, false, false, false, false };
static const bool kQualityCheck105[5] = { false, false, false, false, false };

// the modes of a screen, largest first (the sort's predicate; its operator() is the COMDAT 0x1d9554)
struct EEVideoModeGreater {
    bool operator()(const GEVideoMode& inA, const GEVideoMode& inB) const
    {
        bool theResult;
        if (inA.mWidth > inB.mWidth)
            theResult = true;
        else if (inA.mWidth < inB.mWidth)
            theResult = false;
        else if (inA.mHeight > inB.mHeight)
            theResult = true;
        else if (inA.mHeight < inB.mHeight)
            theResult = false;
        else if (inA.mBitCount > inB.mBitCount)
            theResult = true;
        else if (inA.mBitCount < inB.mBitCount)
            theResult = false;
        else
            theResult = inA.mRefreshRate > inB.mRefreshRate;
        return theResult;
    }
};

static bool UIScaleChanged();
static void MusicOff();
static void MusicOn();
void FillModes(unsigned long inRasterizer, unsigned long inScreen, std::vector<GEVideoMode>& outModes);

// DEVIATION: the settings' order of the modes (DEVIATIONS.md, "One colour depth"): by shape, the display's own shape
// first, then from the widest shape to the narrowest (from the tallest to the flattest on a display that is taller
// than wide); within a shape largest first. Shapes are compared exactly (width x height products).
struct EEVideoModeByShape {
    unsigned long mDisplayWidth;
    unsigned long mDisplayHeight;
    EEVideoModeByShape(unsigned long inWidth, unsigned long inHeight) : mDisplayWidth(inWidth), mDisplayHeight(inHeight) {}
    bool IsDisplayShape(const GEVideoMode& inMode) const
    {
        return (unsigned long long)inMode.mWidth * this->mDisplayHeight == (unsigned long long)inMode.mHeight * this->mDisplayWidth;
    }
    bool operator()(const GEVideoMode& inA, const GEVideoMode& inB) const
    {
        bool theOwnA = this->IsDisplayShape(inA);
        bool theOwnB = this->IsDisplayShape(inB);
        if (theOwnA != theOwnB)
            return theOwnA;
        unsigned long long theA = (unsigned long long)inA.mWidth * inB.mHeight;
        unsigned long long theB = (unsigned long long)inB.mWidth * inA.mHeight;
        if (theA != theB)
            return this->mDisplayHeight > this->mDisplayWidth ? theA < theB : theA > theB;
        return EEVideoModeGreater()(inA, inB);
    }
};
unsigned long GetGraphicsQuality(UIForm* inForm);
void SetGraphicsQuality(UIForm* inForm, unsigned long inQuality);
long ApplySettings(UIForm* inForm, unsigned long& outModeIndex);
static void OnRestoreDefault(UIForm* inForm);
static void OpenSettingsForm(UIForm* inForm);
static void ShowVideo(UIForm* inForm, EEGameSettings inSettings);
static void ShowAudio(UIForm* inForm, EEGameSettings inSettings);
static void ShowInterface(UIForm* inForm, EEGameSettings inSettings);
static void ShowScreens(UIForm* inForm, EEGameSettings inSettings);
static void ShowResolutions(UIForm* inForm, EEGameSettings inSettings);
static void ShowRasterizers(UIForm* inForm, EEGameSettings inSettings);
void ShowGraphics(UIForm* inForm, EEGameSettings inSettings);

// FUNCTION: EXE 0x5d6bc0
// Shows the audio tab of the settings form
long EEUIEGSEAudioTab::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    inForm->GetEntityGroup(1)->Disable();
    inForm->GetEntityGroup(3)->Disable();
    EEModSettingsHide(inForm);   // DEVIATION: the Mods page
    inForm->GetEntityGroup(2)->Enable();
    inForm->GetBackgroundByID(0x8c)->SetVisibility(false);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d6c0f
// Undoes the live music, sound and mouse changes from the saved preferences, closes the form and restores its music
long EEUIEGSECancel::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    float theVolume = gGamePreferences.mSettings.mMusicVolume;
    gConductor->GetConductor().SetVolume(theVolume);
    gUIManager->SetMusicVolume(theVolume);
    gSoundManager->SetMasterVolume(gGamePreferences.mSettings.mSoundVolume);
    gConductor->GetConductor().SetReverb(gGamePreferences.mSettings.mReverbEnabled);
    if (gGamePreferences.mSettings.mMusicEnabled)
        MusicOn();
    else
        MusicOff();
    gMouse->SetSensitivity(gGamePreferences.mSettings.mMouseSensitivity);
    UIManager::SetMouseLeftHanded(!gGamePreferences.mSettings.mRightHandMouseOrientation);
    EEModSettingsCancel();   // DEVIATION: the Mods page's list goes back to what the file has
    gUserInterface->CloseForm(NULL);
    inForm->SetMusicFileName(sMusicFileName);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d6cca
// Applies and saves the settings in game; closes the form, or asks for a display change when the rasterizer, screen,
// mode or anti-aliasing changed; returns the save result
long EEUIEGSEInGameOk::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    std::vector<GEVideoMode> theModes;
    UIComboBox* theScreenBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsVideoCardComboBox));
    UILBString* theRasterizerList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    GEScreen* theScreen = gRasterizer->GetScreen(gGamePreferences.mSettings.mScreenID);
    unsigned long theOldRasterizer = 0;
    unsigned long theIndex = 0;
    bool theOldB5DD = gGamePreferences.mSettings.mAntiAliasing;
    for (theIndex = 0; theIndex < GERasterizer::GetRasterizerCount(); theIndex++) {
        if (GERasterizer::GetRasterizer(theIndex) == gRasterizer) {
            theOldRasterizer = theIndex;
            break;
        }
    }
    unsigned long theOldScreen = gGamePreferences.mSettings.mScreenID;
    unsigned long theModeIndex;
    long theResult = ApplySettings(inForm, theModeIndex);
    unsigned long theRasterizer;
    if (theRasterizerList->GetCurrentSelection(theRasterizer) == kErrorNotSupported)
        theRasterizer = 0;
    unsigned long theScreenIndex;
    if (theScreenBox->GetCurrentSelection(theScreenIndex) != kErrorOK)
        theScreenIndex = 0;
    FillModes(theRasterizer, theScreenIndex, theModes);
    GEVideoMode theOldMode = theScreen->GetCurrentMode();
    GEVideoMode theNewMode = theModes[theModeIndex];
    // DEVIATION: a window is not at the screen's mode, and a resolution cannot be chosen in a game: for a window
    // the mode is not compared (windowed mode)
    if (!gGamePreferences.mSettings.GetFullScreen())
        theOldMode = theNewMode;
    if (theOldRasterizer == theRasterizer && theOldScreen == theScreenIndex
        && theOldMode.mBitCount == theNewMode.mBitCount && theOldMode.mHeight == theNewMode.mHeight
        && theOldMode.mWidth == theNewMode.mWidth && theOldB5DD == gGamePreferences.mSettings.mAntiAliasing
        && !UIScaleChanged())   // DEVIATION: a changed UI scale is applied as a changed display is
        gUserInterface->CloseForm(NULL);
    else
        gUserInterface->PostDisplayChanged(false);
    EEModSettingsApply();   // DEVIATION: the Mods page's list is written (it applies when the game next starts)
    inForm->SetMusicFileName(sMusicFileName);
    return theResult;
}

// FUNCTION: EXE 0x5d6e34
// Opens the settings form in game: silences its music, pauses (host only), hides the display choices behind
// the can't-change-resolution warning
long EEUIEGSEInGameOpen::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    sMusicFileName = inForm->GetMusicFileName();
    inForm->SetMusicFileName("");
    if (gCommunications->IsServer() == true)
        gWorld.PauseGame();
    OpenSettingsForm(inForm);
    UIEvent* theEvent = new EEUIEGSEInGameOk;
    inForm->GetControl(kGameSettingsOKButton)->SetTriggerEvent(kControlTriggerButtonUp, theEvent);
    theEvent->Dereference();
    inForm->GetControl(kGameSettingsVideoCardComboBox)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettingsVideoCardLabel)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettingsRenderingSysListBox)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettings3DRenderingSysLabel)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettingsScreenResListBox)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettingsScreenResLabel)->SetDisplayMode(kDisplayModeHidden);
    inForm->GetControl(kGameSettingsCantChangeResInGameWarning)->SetDisplayMode(kDisplayModeShown);
    sInGame = true;
    EEModSettingsSetInGame(true);   // DEVIATION: the Mods page does not restart a game in play
    return kErrorOK;
}

// FUNCTION: EXE 0x5d6f51
// Destroys the in-game OK event and frees it when asked (scalar deleting destructor)
// (EEUIEGSEInGameOk's ??_G, after its first user)

// FUNCTION: EXE 0x5d6f7c
// Shows the interface tab of the settings form
long EEUIEGSEInterfaceTab::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    inForm->GetEntityGroup(1)->Disable();
    inForm->GetEntityGroup(2)->Disable();
    EEModSettingsHide(inForm);   // DEVIATION: the Mods page
    inForm->GetEntityGroup(3)->Enable();
    inForm->GetBackgroundByID(0x8c)->SetVisibility(false);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d6fcb
// Applies the music on/off and music quality (reverb) radio choices at once
long EEUIEGSEMusicQualityRadio::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UIRadioButton* theReverbOn = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualHighRadio));
    UIRadioButton* theReverbOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualLowRadio));
    UIRadioButton* theMusicOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicOffRadioButton));
    if (theMusicOff->GetIsChecked())
        MusicOff();
    else
        MusicOn();
    if (theReverbOn->GetIsChecked())
        gConductor->GetConductor().SetReverb(1);
    else if (theReverbOff->GetIsChecked())
        gConductor->GetConductor().SetReverb(0);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d7020
// Sets the music volume from its slider (also the UI's music volume while music plays); returns the conductor's result
long EEUIEGSEMusicVolumeSlider::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    unsigned long theValue = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMusicVolumeSlider))->GetCurrentRangeValue();
    float theVolume = theValue * 0.01f;
    long theResult = gConductor->GetConductor().SetVolume(theVolume);
    if (gConductor->GetConductor().GetConductorState() == 1)
        gUIManager->SetMusicVolume(theVolume);
    return theResult;
}

// FUNCTION: EXE 0x5d7082
// Applies and saves the settings from the main menu and closes the form; returns the save result
long EEUIEGSEOutOfGameOk::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    unsigned long theModeIndex;
    unsigned long theWidth = gGamePreferences.GetSettings().mGameWindowWidth;
    unsigned long theHeight = gGamePreferences.GetSettings().mGameWindowHeight;
    long theResult = ApplySettings(inForm, theModeIndex);
    inForm->GetManager()->Pop();
    // DEVIATION: a newly chosen resolution is applied at once (message 0x4e0, ours), and a changed UI scale. The
    // resolution waited for the next change of screen: the menus ran at 1024x768 whatever was chosen. The game's
    // size takes the resolution only when another one was chosen, so a window the player sized keeps its size
    bool theChosen = gGamePreferences.GetSettings().mGameWindowWidth != theWidth
                     || gGamePreferences.GetSettings().mGameWindowHeight != theHeight;
    if (theChosen) {
        gGameWindowWidth = gGamePreferences.GetSettings().mGameWindowWidth;
        gGameWindowHeight = gGamePreferences.GetSettings().mGameWindowHeight;
    }
    if (theChosen || UIScaleChanged())
        gUserInterface->mThread->Post(0x4e0, NULL, NULL, true);
    // DEVIATION: the Mods page's list is written; a list that runs other mods starts the game again, and so does
    // another video card than the one that draws (gx/GX.h: an adapter is chosen as the program starts)
    bool theRestart = EEModSettingsApply();
    if (theRestart || gGamePreferences.GetSettings().mScreenID != GXGetActiveAdapter())
        EEModRestartGame();
    return theResult;
}

// FUNCTION: EXE 0x5d70ac
// Opens the settings form from the main menu, remembering its music
long EEUIEGSEOutOfGameOpen::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    sMusicFileName = inForm->GetMusicFileName();
    OpenSettingsForm(inForm);
    UIEvent* theEvent = new EEUIEGSEOutOfGameOk;
    inForm->GetControl(kGameSettingsOKButton)->SetTriggerEvent(kControlTriggerButtonUp, theEvent);
    theEvent->Dereference();
    sInGame = false;
    EEModSettingsSetInGame(false);   // DEVIATION: the Mods page
    return kErrorOK;
}

// FUNCTION: EXE 0x5d7119
// Destroys the out-of-game OK event and frees it when asked (scalar deleting destructor)
// (EEUIEGSEOutOfGameOk's ??_G, after its first user)

// FUNCTION: EXE 0x5d7144
// Refills the screen list when another rendering system is selected
long EEUIEGSERenderingSystemListBox::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UWideString theName;
    static UWideString sLastRasterizer;
    UILBString* theList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    unsigned long theSelection;
    theList->GetCurrentSelection(theSelection);
    theName = theList->GetData(theSelection);
    if (sLastRasterizer != theName)
        ShowScreens(inForm, gGamePreferences.GetSettings());
    sLastRasterizer = theName;
    return kErrorOK;
}

// FUNCTION: EXE 0x5d7202
// Destroys the remembered rendering system name at exit
// (sLastRasterizer's atexit dtor)

// FUNCTION: EXE 0x5d720d
// Copies the game settings
// (EEGameSettings' implicit copy ctor, after its first user)

// FUNCTION: EXE 0x5d7689
// Asks whether to restore the default settings, showing them if the player agrees
long EEUIEGSERestoreDefault::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UWideString theQuestion;
    // DEVIATION: on the Mods page the button puts the chosen mod's settings back to their defaults
    if (EEModSettingsReset(inForm))
        return kErrorOK;
    gResource->GetString(IDS_ARE_YOU_SURE_YOU_WANT_TO_RESTORE, theQuestion);
    gUIManager->DisplayQuestion(theQuestion, true, inForm, OnRestoreDefault, 0);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d76d7
// Sets the master sound volume from its slider
long EEUIEGSESoundVolumeSlider::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    unsigned long theValue = static_cast<UISlider*>(inEntity)->GetCurrentRangeValue();
    return gSoundManager->SetMasterVolume(theValue * 0.01f);
}

// FUNCTION: EXE 0x5d7709
// Plays one of four sample sounds at random at the current volume
long EEUIEGSETestSoundVolume::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    unsigned long theSounds[4] = { 0x34, 0x47, 0xa0, 0x17a };
    EESoundObject* theSound = EESoundObject::Get(theSounds[rand() % 4]);
    if (theSound) {
        theSound->LoadMedia();
        gSoundManager->Play(theSound->GetSampleID(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
    return kErrorOK;
}

// FUNCTION: EXE 0x5d777b
// Refills the resolution list when another video card is selected
long EEUIEGSEVideoCardComboBox::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UWideString theName;
    static UWideString sLastScreen;
    UIComboBox* theBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsVideoCardComboBox));
    unsigned long theSelection;
    theBox->GetCurrentSelection(theSelection);
    theName = theBox->GetListBox()->GetData(theSelection);
    if (sLastScreen != theName)
        ShowResolutions(inForm, gGamePreferences.GetSettings());
    sLastScreen = theName;
    // DEVIATION: another video card than the one that draws takes a new start: OK says so (EEModSettingsPage.h)
    EEModSettingsSetOtherRestart(theSelection != GXGetActiveAdapter());
    return kErrorOK;
}

// FUNCTION: EXE 0x5d7836
// Destroys the remembered video card name at exit
// (sLastScreen's atexit dtor)

// FUNCTION: EXE 0x5d7841
// Shows the video tab of the settings form
long EEUIEGSEVideoTab::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UIForm* theForm = gUIManager->GetFormByID(kFormGameSettings);
    theForm->GetEntityGroup(2)->Disable();
    theForm->GetEntityGroup(3)->Disable();
    EEModSettingsHide(theForm);   // DEVIATION: the Mods page
    theForm->GetEntityGroup(1)->Enable();
    theForm->GetBackgroundByID(0x8c)->SetVisibility(true);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d789c
// Applies the graphics quality preset of the clicked quality radio button
long EEUIEGSEGraphicsQuality::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!inEntity)
        return kErrorOK;
    unsigned long theQuality;
    unsigned long theID = static_cast<UIControl*>(inEntity)->GetId();
    if (theID == inForm->GetControl(kGameSettingsGQRadio1Lowest)->GetId())
        theQuality = 0;
    else if (theID == inForm->GetControl(kGameSettingsGQRadio2)->GetId())
        theQuality = 1;
    else if (theID == inForm->GetControl(kGameSettingsGQRadio3Middle)->GetId())
        theQuality = 2;
    else if (theID == inForm->GetControl(kGameSettingsGQRadio4)->GetId())
        theQuality = 3;
    else if (theID == inForm->GetControl(kGameSettingsGQRadio5Highest)->GetId())
        theQuality = 4;
    else
        return kErrorOK;
    SetGraphicsQuality(inForm, theQuality);
    return kErrorOK;
}

// FUNCTION: EXE 0x5d791d
// Checks the quality radio that matches the advanced graphics choices, or shows and checks Custom
long EEUIEGSEAdvancedGraphicsSettingsChanged::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UIRadioButton* theQuality3 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio4));
    UIRadioButton* theQuality1 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio2));
    UIRadioButton* theCustom = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio6Custom));
    UIRadioButton* theQuality0 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio1Lowest));
    UIRadioButton* theQuality4 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio5Highest));
    UIRadioButton* theQuality2 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio3Middle));
    unsigned long theQuality = GetGraphicsQuality(inForm);
    theCustom->SetDisplayMode(kDisplayModeHidden);
    switch (theQuality) {
    default:
        theCustom->SetDisplayMode(kDisplayModeShown);
        if (!theCustom->GetIsChecked())
            theCustom->Check();
        break;
    case 4:
        if (!theQuality4->GetIsChecked())
            theQuality4->Check();
        break;
    case 3:
        if (!theQuality3->GetIsChecked())
            theQuality3->Check();
        break;
    case 2:
        if (!theQuality2->GetIsChecked())
            theQuality2->Check();
        break;
    case 1:
        if (!theQuality1->GetIsChecked())
            theQuality1->Check();
        break;
    case 0:
        if (!theQuality0->GetIsChecked())
            theQuality0->Check();
        break;
    }
    return kErrorOK;
}

// FUNCTION: EXE 0x5d79ee
// Turns the music off
// TEMPORARY: the UI scale's test sliders, to be removed when the settings screen gets its own scale controls (their
// design is not decided yet). Three sliders made in code on the interface tab, "Menu UI Scale", "HUD UI Scale" and
// "Cursor Scale" (the mouse pointer's size, gMouseScale): 50 to 200 percent in steps of 5, and Fit at the lowest position. On unless config.ini says "UI Scale Test = 0"
// in its [Game] section. A fourth under them, "Max Zoom" (how much farther the camera zooms out, EECameraControl.cpp):
// Classic (0: the original's camera), then 10 to 100 percent in steps of 10, to 500 in steps of 50 and to 1000 in steps of 100
// (MaxZoomPercent).
// To remove: everything from here to "TEMPORARY: end", and the two lines marked TEMPORARY in OpenSettingsForm and
// ApplySettings.
static UIControl* sScaleTestControls[12];   // a name, a slider and its number, four times

// The Max Zoom slider's positions: 0 to 10 are 0 to 100 percent, 11 to 18 are 150 to 500, 19 to 23 are 600 to 1000
static const long kMaxZoomPositions = 23;

static unsigned long MaxZoomPercent(long inPosition)
{
    if (inPosition <= 10)
        return inPosition * 10;
    if (inPosition <= 18)
        return 100 + (inPosition - 10) * 50;
    return 500 + (inPosition - 18) * 100;
}

static long MaxZoomPosition(unsigned long inPercent)
{
    long thePosition = inPercent <= 100 ? inPercent / 10 : inPercent <= 500 ? 10 + (inPercent - 100) / 50
                                                                           : 18 + (inPercent - 500) / 100;
    return thePosition > kMaxZoomPositions ? kMaxZoomPositions : thePosition;
}

static bool ScaleTestEnabled()
{
    int32_t theValue = 0;
    return PlatConfigGetInt("Game", "UI Scale Test", &theValue) == 0 || theValue != 0;
}

static GERectangle GetScaleTestRectangle(UIForm* inForm, float inLeft, float inTop, float inRight, float inBottom)
{
    UILayoutUtility theLayout;
    GERectangle theScreen;
    GERectangle theRectangle;
    float theOffset = inForm->GetUseExclusiveCoords() ? 0.0f : 1.0f;
    theScreen.SetLeft(0.0f);
    theScreen.SetTop(0.0f);
    theScreen.SetRight((float)gGameWindow->GetWidth() - theOffset);
    theScreen.SetBottom((float)gGameWindow->GetHeight() - theOffset);
    theLayout.SetLeft(kLayoutAnchorCenter, inLeft / 1024.0f);
    theLayout.SetRight(kLayoutAnchorCenter, inRight / 1024.0f);
    theLayout.SetTop(kLayoutProportional, inTop / 768.0f);
    theLayout.SetBottom(kLayoutProportional, inBottom / 768.0f);
    UIAnchor::CalculateRectangle(theLayout, inForm, theScreen, theRectangle, inForm->GetUseExclusiveCoords());
    return theRectangle;
}

static void OpenScaleTest(UIForm* inForm)
{
    UITextLabel* theModel = static_cast<UITextLabel*>(inForm->GetControl(kGameSettingsAutosaveFreqNumberLabel));
    unsigned long theScales[3] = { gGamePreferences.GetSettings().mMenuUIScale, gGamePreferences.GetSettings().mHUDUIScale,
                                   gGamePreferences.GetSettings().mCursorScale };
    unsigned long theMaxZoom = gGamePreferences.GetSettings().mMaxZoom;
    unsigned long theIndex = 0;
    unsigned long i;
    if (!ScaleTestEnabled())
        return;
    for (i = 0; i < 12; i++)
        if (sScaleTestControls[i]) {
            inForm->RemoveControl(sScaleTestControls[i], 3);
            delete sScaleTestControls[i];
            sScaleTestControls[i] = NULL;
        }
    for (i = 0; i < 12; i++) {
        while (theIndex < inForm->GetControlCount() && inForm->GetControl(theIndex))
            theIndex++;
        if (theIndex == inForm->GetControlCount())
            return;
        float theTop = 340.0f + (i / 3) * 61.0f;
        if (i % 3 == 1) {
            UISlider* theSlider = new UISlider(0x7f00 + i, GetScaleTestRectangle(inForm, 60.0f, theTop + 20.0f, 280.0f, theTop + 39.0f),
                                               0, inForm, theIndex, 2);
            theSlider->SetBgOpacity(0.4f);
            theSlider->SetPageSize(1);
            if (i / 3 < 3) {
                unsigned long theScale = theScales[i / 3];
                theSlider->SetRange(9, 40);
                theSlider->SetCurrentRangeValue(theScale == 0 ? 9 : theScale < 50 ? 10 : theScale > 200 ? 40 : theScale / 5);
            } else {
                theSlider->SetRange(0, kMaxZoomPositions);
                theSlider->SetCurrentRangeValue(MaxZoomPosition(theMaxZoom));
            }
            sScaleTestControls[i] = theSlider;
        } else {
            GERectangle theRectangle = i % 3 == 0 ? GetScaleTestRectangle(inForm, 60.0f, theTop, 280.0f, theTop + 19.0f)
                                                  : GetScaleTestRectangle(inForm, 284.0f, theTop + 20.0f, 340.0f, theTop + 39.0f);
            UITextLabel* theLabel = new UITextLabel(UWideString(i == 0 ? "Menu UI Scale" : i == 3 ? "HUD UI Scale" : i == 6 ? "Cursor Scale" : i == 9 ? "Max Zoom" : ""),
                                                    theModel->GetGEText()->GetFont(), 0x7f00 + i, theRectangle, inForm, 0,
                                                    theIndex, 0);
            theLabel->GetGEText()->SetIsTransparent(true);
            theLabel->GetGEText()->SetFgColor(theModel->GetGEText()->GetFgColor());
            sScaleTestControls[i] = theLabel;
        }
        inForm->AddControl(sScaleTestControls[i], 3);
    }
    for (i = 1; i < 12; i += 3) {
        bool theZoom = i == 10;
        UIESliderChange* theEvent = new UIESliderChange(static_cast<UITextLabel*>(sScaleTestControls[i + 1]), theZoom ? 1.0f : 5.0f, 0);
        theEvent->AddString(theZoom ? 0.0f : 45.0f, UWideString(theZoom ? "Classic" : "Fit"));
        for (long thePosition = 1; theZoom && thePosition <= kMaxZoomPositions; thePosition++) {
            char theText[16];
            sprintf(theText, "%lu", MaxZoomPercent(thePosition));
            theEvent->AddString((float)thePosition, UWideString(theText));   // the slider's position shows its percent
        }
        sScaleTestControls[i]->SetTriggerEvent(kControlTriggerRangeChanged, theEvent);
        theEvent->ProcessEvent(inForm, sScaleTestControls[i]);
        theEvent->Dereference();
    }
}

void ApplyScaleTest()
{
    if (!sScaleTestControls[1] || !sScaleTestControls[4] || !sScaleTestControls[7])
        return;
    long theMenu = static_cast<UISlider*>(sScaleTestControls[1])->GetCurrentRangeValue();
    long theHUD = static_cast<UISlider*>(sScaleTestControls[4])->GetCurrentRangeValue();
    long theCursor = static_cast<UISlider*>(sScaleTestControls[7])->GetCurrentRangeValue();
    gGamePreferences.GetSettings().mMenuUIScale = theMenu <= 9 ? 0 : theMenu * 5;
    gGamePreferences.GetSettings().mHUDUIScale = theHUD <= 9 ? 0 : theHUD * 5;
    gGamePreferences.GetSettings().mCursorScale = theCursor <= 9 ? 0 : theCursor * 5;
    gMouseScale = gGamePreferences.GetSettings().mCursorScale;   // the pointer's next frame is drawn at it
    if (sScaleTestControls[10]) {
        unsigned long theMaxZoom = MaxZoomPercent(static_cast<UISlider*>(sScaleTestControls[10])->GetCurrentRangeValue());
        bool theChanged = theMaxZoom != gGamePreferences.GetSettings().mMaxZoom;
        gGamePreferences.GetSettings().mMaxZoom = theMaxZoom;
        if (theChanged && sInGame)
            gWorld.mCameraControl.SetZoom(gWorld.mCameraControl.GetZoom());   // the camera moves to the new distance
    }
}
// TEMPORARY: end

// DEVIATION: not in the original. Returns whether the settings' UI scale is not the one in use (lle/UIAnchor.h)
static bool UIScaleChanged()
{
    return !UIAnchor::GetIsScale(gGamePreferences.GetSettings().mMenuUIScale * 0.01f,
                                 gGamePreferences.GetSettings().mHUDUIScale * 0.01f);
}

static void MusicOff()
{
    gConductor->GetConductor().SetConductorState(0);
    gUIManager->SetMusicVolume(0.0f);
    gMusicManager->Stop();
}

// FUNCTION: EXE 0x5d7a19
// Turns the music on, starting the game music when the form was opened in game
static void MusicOn()
{
    gConductor->GetConductor().SetConductorState(1);
    if (sInGame == true)
        gMusicManager->Start();
    gUIManager->SetMusicVolume(gConductor->GetConductor().GetVolume());
}

// FUNCTION: EXE 0x5d7a54
// Collects the video modes of a rasterizer's screen, sorted largest first
void FillModes(unsigned long inRasterizer, unsigned long inScreen, std::vector<GEVideoMode>& outModes)
{
    bool theFound = false;
    for (std::vector<EEDisplayRasterizer>::iterator theRasterizer = gDisplayRasterizers.begin();
         theRasterizer != gDisplayRasterizers.end() && !theFound; theRasterizer++) {
        if (theRasterizer->mIndex != inRasterizer)
            continue;
        for (std::vector<EEDisplayScreen>::iterator theScreen = theRasterizer->mScreens.begin();
             theScreen != theRasterizer->mScreens.end() && !theFound; theScreen++) {
            if (theScreen->mIndex != inScreen)
                continue;
            // DEVIATION: the 32-bit modes only (DEVIATIONS.md, "One colour depth")
            for (std::vector<EEDisplayMode>::iterator theMode = theScreen->mModes.begin();
                 theMode != theScreen->mModes.end(); theMode++)
                if (theMode->mMode.mBitCount == 32)
                    outModes.push_back(theMode->mMode);
            theFound = true;
        }
    }
    int32_t theWidth = 0, theHeight = 0;
    PlatWindowGetDisplaySize(NULL, &theWidth, &theHeight);
    USort(outModes.begin(), outModes.end(), EEVideoModeByShape(theWidth, theHeight));
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp
// FUNCTION: EE 0x5c7338
// Returns the graphics quality preset (0..4) the advanced check boxes and detail radios match, else 5 (custom)
// DEVIATION (AoC as a mod): opened for override: an expansion's graphics presets match its own check boxes (Art of
// Conquest: battlefield ambients)
EE_OVERRIDABLE(presentation)
unsigned long GetGraphicsQuality(UIForm* inForm)
{
    long theQuality;
    UICheckBox* theCheck82 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResFilterCheckbox));
    UICheckBox* theCheck83 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResLightingCheckbox));
    UICheckBox* theCheck84 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResTexturesCheckbox));
    UICheckBox* theCheck85 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsVsyncCheckbox));
    UICheckBox* theCheck86 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShadowsCheckbox));
    UICheckBox* theCheck87 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsCloudsCheckbox));
    UICheckBox* theCheck88 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsWeatherEffectsCheckbox));
    UICheckBox* theCheck105 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsFullscreenAntialiasCheckbox));
    UIRadioButton* theRadio75 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioHigh));
    UIRadioButton* theRadio76 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioMed));
    UIRadioButton* theRadio77 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioLow));
    UIRadioButton* theRadio79 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailHigh));
    UIRadioButton* theRadio80 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailMed));
    UIRadioButton* theRadio81 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailLow));
    for (theQuality = 0; 5 > theQuality; theQuality++) {
        if (theCheck82->GetIsChecked() == kQualityCheck82[theQuality]
            && theCheck83->GetIsChecked() == kQualityCheck83[theQuality]
            && theCheck84->GetIsChecked() == kQualityCheck84[theQuality]
            && theCheck85->GetIsChecked() == kQualityCheck85[theQuality]
            && theCheck86->GetIsChecked() == kQualityCheck86[theQuality]
            && theCheck87->GetIsChecked() == kQualityCheck87[theQuality]
            && theCheck88->GetIsChecked() == kQualityCheck88[theQuality]
            && theCheck105->GetIsChecked() == kQualityCheck105[theQuality]
            && (!theRadio75->GetIsChecked() || kQualityRadios1[theQuality] == 2)
            && (!theRadio76->GetIsChecked() || kQualityRadios1[theQuality] == 1)
            && (!theRadio77->GetIsChecked() || kQualityRadios1[theQuality] == 0)
            && (!theRadio79->GetIsChecked() || kQualityRadios2[theQuality] == 2)
            && (!theRadio80->GetIsChecked() || kQualityRadios2[theQuality] == 1)
            && (!theRadio81->GetIsChecked() || kQualityRadios2[theQuality] == 0))
            return theQuality;
    }
    return 5;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp
// FUNCTION: EE 0x5c74f4
// Sets the advanced check boxes and detail radios to a graphics quality preset (0..4)
// DEVIATION (AoC as a mod): opened for override: an expansion's graphics presets set its own options too (Art of
// Conquest: the battlefield ambient sounds)
EE_OVERRIDABLE(presentation)
void SetGraphicsQuality(UIForm* inForm, unsigned long inQuality)
{
    UICheckBox* theCheck82 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResFilterCheckbox));
    UICheckBox* theCheck85 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsVsyncCheckbox));
    UICheckBox* theCheck86 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShadowsCheckbox));
    UICheckBox* theCheck87 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsCloudsCheckbox));
    UICheckBox* theCheck88 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsWeatherEffectsCheckbox));
    UICheckBox* theCheck105 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsFullscreenAntialiasCheckbox));
    UIRadioButton* theRadio75 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioHigh));
    UIRadioButton* theRadio76 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioMed));
    UIRadioButton* theRadio77 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioLow));
    UICheckBox* theCheck84 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResTexturesCheckbox));
    UIRadioButton* theRadio79 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailHigh));
    UICheckBox* theCheck83 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResLightingCheckbox));
    UIRadioButton* theRadio80 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailMed));
    UIRadioButton* theRadio81 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailLow));
    if (inQuality >= 5)
        return;
    if (kQualityCheck82[inQuality])
        theCheck82->SetChecked(true);
    else
        theCheck82->SetChecked(false);
    if (kQualityCheck83[inQuality])
        theCheck83->SetChecked(true);
    else
        theCheck83->SetChecked(false);
    if (kQualityCheck84[inQuality])
        theCheck84->SetChecked(true);
    else
        theCheck84->SetChecked(false);
    if (kQualityCheck85[inQuality])
        theCheck85->SetChecked(true);
    else
        theCheck85->SetChecked(false);
    if (kQualityCheck86[inQuality])
        theCheck86->SetChecked(true);
    else
        theCheck86->SetChecked(false);
    if (kQualityCheck87[inQuality])
        theCheck87->SetChecked(true);
    else
        theCheck87->SetChecked(false);
    if (kQualityCheck88[inQuality])
        theCheck88->SetChecked(true);
    else
        theCheck88->SetChecked(false);
    if (kQualityCheck105[inQuality])
        theCheck105->SetChecked(true);
    else
        theCheck105->SetChecked(false);
    if (kQualityRadios1[inQuality] == 2)
        theRadio75->Check();
    else if (kQualityRadios1[inQuality] == 1)
        theRadio76->Check();
    else if (kQualityRadios1[inQuality] == 0)
        theRadio77->Check();
    if (kQualityRadios2[inQuality] == 2)
        theRadio79->Check();
    else if (kQualityRadios2[inQuality] == 1)
        theRadio80->Check();
    else if (kQualityRadios2[inQuality] == 0)
        theRadio81->Check();
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp
// FUNCTION: EE 0x5c76a2
// Stores the form's choices (rasterizer, mode, graphics, sound, mouse, autosave) in the preferences and saves them;
// always turns full-screen anti-aliasing off (its check box is never read); returns the save result
// DEVIATION (AoC as a mod): opened for override: an expansion stores its own graphics settings (Art of Conquest:
// battlefield ambients)
EE_OVERRIDABLE(presentation)
long ApplySettings(UIForm* inForm, unsigned long& outModeIndex)
{
    UString theName;
    GERectangle theViewRectangle;
    std::vector<GEVideoMode> theModes;
    UILBString* theResolutionList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsScreenResListBox));
    UICheckBox* theCheck82 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResFilterCheckbox));
    UIRadioButton* theRadio75 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioHigh));
    UIRadioButton* theRadio76 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioMed));
    UIRadioButton* theRadio77 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioLow));
    UIRadioButton* theRadio79 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailHigh));
    UIRadioButton* theRadio80 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailMed));
    UICheckBox* theCheck83 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResLightingCheckbox));
    UIRadioButton* theRadio81 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailLow));
    UIComboBox* theScreenBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsVideoCardComboBox));
    UIComboBox* theAdapterBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsAdaptorSeletionComboBox));
    UICheckBox* theCheck84 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResTexturesCheckbox));
    UIRadioButton* theReverbOn = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualHighRadio));
    UICheckBox* theCheck86 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShadowsCheckbox));
    UIRadioButton* theReverbOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualLowRadio));
    UICheckBox* theCheck87 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsCloudsCheckbox));
    UIRadioButton* theMusicOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicOffRadioButton));
    UIRadioButton* theRightHanded = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsRightHandMouseRadio));
    UICheckBox* theCheck88 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsWeatherEffectsCheckbox));
    UISlider* theVoiceVolume = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMaxNumSoundsSlider));
    UICheckBox* theAmbientSounds = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsAmbientSoundsCheckBox));
    UISlider* theMouseSensitivity = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMouseSensitivitySlider));
    UICheckBox* theCheck13 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShowBloodCheckBox));
    UISlider* theSideScrollSpeed = static_cast<UISlider*>(inForm->GetControl(kGameSettingsSideScrollSpeedSlider));
    UICheckBox* theWaitForVSync = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsVsyncCheckbox));
    UISlider* theGrabScrollSpeed = static_cast<UISlider*>(inForm->GetControl(kGameSettingsGrabScrollSpeedSlider));
    UILBString* theRasterizerList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    UISlider* theAutoSaveTime = static_cast<UISlider*>(inForm->GetControl(kGameSettingsAutosaveFreqSlider));
    UISlider* theAutoSaveCount = static_cast<UISlider*>(inForm->GetControl(kGameSettingsAutosavesToKeepSlider));
    unsigned long theRasterizer = 0;
    gGamePreferences.GetSettings().mAntiAliasing = false;
    if (theRasterizerList->GetCurrentSelection(theRasterizer) == kErrorNotSupported)
        theRasterizer = 0;
    unsigned long theScreen;
    if (theScreenBox->GetCurrentSelection(theScreen) != kErrorOK)
        theScreen = 0;
    unsigned long theAdapter;
    theAdapterBox->GetCurrentSelection(theAdapter);
    gGamePreferences.GetSettings().mNetworkAdapter = theAdapter;
    if (gGamePreferences.GetSettings().mRasterizerName != GERasterizer::GetRasterizer(theRasterizer)->GetName()
        || gGamePreferences.GetSettings().mScreenID != theScreen) {
        gUserInterface->PostChangeRasterizer(theRasterizer, theScreen);
        theName = GERasterizer::GetRasterizer(theRasterizer)->GetName();
        gGamePreferences.GetSettings().mRasterizerName = theName;
        gGamePreferences.GetSettings().mScreenID = theScreen;
    }
    theResolutionList->GetCurrentSelection(outModeIndex);
    FillModes(theRasterizer, theScreen, theModes);
    GEVideoMode theMode = theModes[outModeIndex];
    gGamePreferences.GetSettings().mGameWindowWidth = theMode.mWidth;
    gGamePreferences.GetSettings().mGameWindowHeight = theMode.mHeight;
    gGamePreferences.GetSettings().mGameBitDepth = theMode.mBitCount;
    gGamePreferences.GetSettings().mTextureBitDepth = theMode.mBitCount;
    theViewRectangle.SetBottom(kGameViewBottom);
    theViewRectangle.SetLeft(kGameViewLeft);
    theViewRectangle.SetRight(kGameViewRight);
    theViewRectangle.SetTop(kGameViewTop);
    EESetGameViewRectangle(theViewRectangle);
    gGamePreferences.GetSettings().mShowBlood = theCheck13->GetIsChecked();
    gGamePreferences.GetSettings().mZoomEnabled = true;
    gGamePreferences.GetSettings().mTrilinearFilter = theCheck82->GetIsChecked();
    if (theCheck82->GetIsChecked())
        gTextureManager->UpdateMIPFilterMode(kMipFilterLinear);
    else
        gTextureManager->UpdateMIPFilterMode(kMipFilterPoint);
    gGamePreferences.GetSettings().mUnitLighting = theCheck83->GetIsChecked();
    if (theCheck84->GetIsChecked()) {
        gGamePreferences.GetSettings().mMIPLevelsToDrop = 0;
        gGamePreferences.GetSettings().mTerrainMIPLevelsToDrop = 0;
    } else {
        gGamePreferences.GetSettings().mMIPLevelsToDrop = 1;
        gGamePreferences.GetSettings().mTerrainMIPLevelsToDrop = 1;
    }
    // DEVIATION: the shadows box sets the shadow quality: off 0, on 1, a quality already on (2 or 3) is kept
    if (!theCheck86->GetIsChecked())
        gGamePreferences.GetSettings().mShadowQuality = 0;
    else if (gGamePreferences.GetSettings().mShadowQuality == 0)
        gGamePreferences.GetSettings().mShadowQuality = 1;
    gGamePreferences.GetSettings().mDisplayClouds = theCheck87->GetIsChecked();
    gGamePreferences.GetSettings().mDisplayWeatherEffects = theCheck88->GetIsChecked();
    if (theRadio77->GetIsChecked())
        gGamePreferences.GetSettings().mModelDetail = 0;
    else if (theRadio76->GetIsChecked())
        gGamePreferences.GetSettings().mModelDetail = 1;
    else if (theRadio75->GetIsChecked())
        gGamePreferences.GetSettings().mModelDetail = 2;
    if (theRadio81->GetIsChecked())
        gGamePreferences.GetSettings().mEffectDetail = 0;
    else if (theRadio80->GetIsChecked())
        gGamePreferences.GetSettings().mEffectDetail = 1;
    else if (theRadio79->GetIsChecked())
        gGamePreferences.GetSettings().mEffectDetail = 2;
    gGamePreferences.GetSettings().mAmbientSounds = theAmbientSounds->GetIsChecked();
    gAmbientSoundManager.SetEnabled(theAmbientSounds->GetIsChecked());
    gGamePreferences.GetSettings().mSoundVolume = gSoundManager->GetMasterVolume();
    float theVoiceFactor = gGamePreferences.GetSettings().mMaxNumberOfSounds = theVoiceVolume->GetCurrentRangeValue() * 0.01f;
    unsigned long theChannels = (unsigned long)(gSoundManager->GetMaxChannels() * theVoiceFactor);
    if (theChannels < 8)
        theChannels = 8;
    gSoundManager->SetMaxChannels(theChannels);
    gGamePreferences.GetSettings().mMusicEnabled = theMusicOff->GetIsChecked() == false;
    if (theReverbOn->GetIsChecked())
        gGamePreferences.GetSettings().mReverbEnabled = true;
    else if (theReverbOff->GetIsChecked())
        gGamePreferences.GetSettings().mReverbEnabled = false;
    gGamePreferences.GetSettings().mMusicVolume = gConductor->GetConductor().GetVolume();
    float theSensitivity = theMouseSensitivity->GetCurrentRangeValue() * 0.01f;
    if (theSensitivity < kMinimumMouseSensitivity)
        theSensitivity = kMinimumMouseSensitivity;
    gMouse->SetSensitivity(theSensitivity);
    gGamePreferences.GetSettings().mMouseSensitivity = theSensitivity;
    gGamePreferences.GetSettings().mSideScrollSpeed = theSideScrollSpeed->GetCurrentRangeValue() * 0.01f;
    gGamePreferences.GetSettings().mGrabScrollSpeed = theGrabScrollSpeed->GetCurrentRangeValue() * 0.01f;
    bool theRight = theRightHanded->GetIsChecked();
    UIManager::SetMouseLeftHanded(theRight == false);
    gGamePreferences.GetSettings().mRightHandMouseOrientation = theRight;
    gGamePreferences.GetSettings().mAutoSaveInMilliseconds = theAutoSaveTime->GetCurrentRangeValue() * 60000;
    gGamePreferences.GetSettings().mNumberOfAutoSaves = theAutoSaveCount->GetCurrentRangeValue();
    gGamePreferences.GetSettings().mWaitForVSync = theWaitForVSync->GetIsChecked();
    ApplyScaleTest();   // TEMPORARY: the UI scale's test sliders
    long theResult = gGamePreferences.Save();
    return theResult;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x5d83da
// Shows the default settings on every tab
static void OnRestoreDefault(UIForm* inForm)
{
    EEGameSettings theSettings(EEGamePreferences::sDefaultSettings);
    ShowAudio(inForm, theSettings);
    ShowInterface(inForm, theSettings);
    ShowVideo(inForm, theSettings);
}

// FUNCTION: EXE 0x5d8450
// Prepares the settings form: autosave slider labels, every tab filled from the preferences, the video tab shown
static void OpenSettingsForm(UIForm* inForm)
{
    UWideString theString;
    inForm->GetEntityGroup(1)->Disable();
    inForm->GetEntityGroup(2)->Disable();
    inForm->GetEntityGroup(3)->Disable();
    UIESliderChange* theEvent = new UIESliderChange(static_cast<UITextLabel*>(inForm->GetControl(kGameSettingsAutosaveFreqNumberLabel)), 1.0f, 0);
    inForm->GetControl(kGameSettingsAutosaveFreqSlider)->SetTriggerEvent(kControlTriggerRangeChanged, theEvent);
    gResource->GetString(IDS_LOBBY_OFF, theString);
    theEvent->AddString(0.0f, theString);
    theEvent->Dereference();
    theEvent = new UIESliderChange(static_cast<UITextLabel*>(inForm->GetControl(kGameSettingsAutosavesToKeepNumberLabel)), 1.0f, 0);
    inForm->GetControl(kGameSettingsAutosavesToKeepSlider)->SetTriggerEvent(kControlTriggerRangeChanged, theEvent);
    theEvent->Dereference();
    ShowAudio(inForm, gGamePreferences.GetSettings());
    ShowInterface(inForm, gGamePreferences.GetSettings());
    ShowVideo(inForm, gGamePreferences.GetSettings());
    OpenScaleTest(inForm);   // TEMPORARY: the UI scale's test sliders
    EEModSettingsOpen(inForm);   // DEVIATION: the Mods page, when the Mods folder holds a mod
    UIEvent* theVideoTab = new EEUIEGSEVideoTab;
    EESeedGameRandom(TMGetTime());
    theVideoTab->ProcessEvent(inForm, NULL);
    theVideoTab->Dereference();
}

// FUNCTION: EXE 0x5d865a
// Destroys the video tab event and frees it when asked (scalar deleting destructor)
// (EEUIEGSEVideoTab's ??_G, after its first user)

// FUNCTION: EXE 0x5d8685
// Fills the video tab: rendering systems, screens, resolutions, the blood check box (shown outside Korea) and graphics
static void ShowVideo(UIForm* inForm, EEGameSettings inSettings)
{
    UICheckBox* theCheck13 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShowBloodCheckBox));
    ShowRasterizers(inForm, inSettings);
    ShowScreens(inForm, inSettings);
    ShowResolutions(inForm, inSettings);
    theCheck13->SetChecked(inSettings.mShowBlood);
    theCheck13->SetDisplayMode(gGamePreferences.IsNotKorean() ? 1 : 0);
    ShowGraphics(inForm, inSettings);
}

// FUNCTION: EXE 0x5d8728
// Fills the audio tab; applies the music and sound volumes only when they equal the defaults (restoring defaults)
static void ShowAudio(UIForm* inForm, EEGameSettings inSettings)
{
    UICheckBox* theAmbientSounds = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsAmbientSoundsCheckBox));
    UISlider* theVoiceVolume = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMaxNumSoundsSlider));
    UIRadioButton* theReverbOn = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualHighRadio));
    UISlider* theMusicVolume = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMusicVolumeSlider));
    UISlider* theSoundVolume = static_cast<UISlider*>(inForm->GetControl(kGameSettingsSoundVolumeSlider));
    UIRadioButton* theReverbOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicQualLowRadio));
    UIRadioButton* theMusicOff = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsMusicOffRadioButton));
    if (inSettings.mMusicVolume == EEGamePreferences::sDefaultSettings.mMusicVolume) {
        gConductor->GetConductor().SetVolume(inSettings.mMusicVolume);
        gUIManager->SetMusicVolume(inSettings.mMusicVolume);
    }
    theMusicVolume->SetCurrentRangeValue((long)(gConductor->GetConductor().GetVolume() * 100.0f));
    if (inSettings.mSoundVolume == EEGamePreferences::sDefaultSettings.mSoundVolume)
        gSoundManager->SetMasterVolume(inSettings.mSoundVolume);
    theSoundVolume->SetCurrentRangeValue((long)(gSoundManager->GetMasterVolume() * 100.0f));
    theVoiceVolume->SetCurrentRangeValue((long)(inSettings.mMaxNumberOfSounds * 100.0f));
    if (inSettings.mReverbEnabled)
        theReverbOn->Check();
    else
        theReverbOff->Check();
    if (!inSettings.mMusicEnabled)
        theMusicOff->Check();
    theAmbientSounds->SetChecked(inSettings.mAmbientSounds);
}

// FUNCTION: EXE 0x5d8861
// Fills the interface tab: mouse sensitivity and hand, scroll speeds, network adapters (Default first) and autosave
static void ShowInterface(UIForm* inForm, EEGameSettings inSettings)
{
    UIRadioButton* theRightHanded = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsRightHandMouseRadio));
    UIRadioButton* theLeftHanded = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsLeftHandMouseRadio));
    UISlider* theSideScrollSpeed = static_cast<UISlider*>(inForm->GetControl(kGameSettingsSideScrollSpeedSlider));
    UISlider* theGrabScrollSpeed = static_cast<UISlider*>(inForm->GetControl(kGameSettingsGrabScrollSpeedSlider));
    UISlider* theAutoSaveTime = static_cast<UISlider*>(inForm->GetControl(kGameSettingsAutosaveFreqSlider));
    UISlider* theMouseSensitivity = static_cast<UISlider*>(inForm->GetControl(kGameSettingsMouseSensitivitySlider));
    UISlider* theAutoSaveCount = static_cast<UISlider*>(inForm->GetControl(kGameSettingsAutosavesToKeepSlider));
    UIComboBox* theAdapterBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsAdaptorSeletionComboBox));
    NEProtocol* theProtocol = NULL;
    std::vector<UWideString> theAdapters;
    UWideString theText;
    theMouseSensitivity->SetCurrentRangeValue((long)(inSettings.mMouseSensitivity * 100.0f));
    gMouse->SetSensitivity(inSettings.mMouseSensitivity);
    theSideScrollSpeed->SetCurrentRangeValue((long)(inSettings.mSideScrollSpeed * 100.0f));
    theGrabScrollSpeed->SetCurrentRangeValue((long)(inSettings.mGrabScrollSpeed * 100.0f));
    NEProtocol::GetProtocol(0, theProtocol);
    unsigned long theCount = theProtocol->EnumerateNetworkAdapters(theAdapters);
    unsigned long theAdapter = inSettings.mNetworkAdapter;
    theAdapterBox->DeleteAllEntries();
    gResource->GetString(IDS_CIV_POWER_DEFAULT, theText);
    theAdapterBox->AppendLine(theText);
    for (unsigned long i = 0; i < theCount; i++)
        theAdapterBox->AppendLine(theAdapters[i]);
    if (theAdapter > theCount)
        theAdapter = 0;
    theAdapterBox->SetCurrentSelection(theAdapter);
    bool theRight = inSettings.mRightHandMouseOrientation;
    UIManager::SetMouseLeftHanded(theRight == false);
    if (theRight)
        theRightHanded->Check();
    else
        theLeftHanded->Check();
    theAutoSaveTime->SetCurrentRangeValue(inSettings.mAutoSaveInMilliseconds / 60000);
    theAutoSaveCount->SetCurrentRangeValue(inSettings.mNumberOfAutoSaves);
    static_cast<UITextLabel*>(inForm->GetControl(kGameSettingsAutosaveFreqNumberLabel))->SetText((long)(inSettings.mAutoSaveInMilliseconds / 60000));
    static_cast<UITextLabel*>(inForm->GetControl(kGameSettingsAutosavesToKeepNumberLabel))->SetText(inSettings.mNumberOfAutoSaves);
}

// FUNCTION: EXE 0x5d8a51
// Lists the selected rendering system's screens, selecting the settings' screen
static void ShowScreens(UIForm* inForm, EEGameSettings inSettings)
{
    UIComboBox* theScreenBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsVideoCardComboBox));
    UILBString* theRasterizerList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    unsigned long theIndex = 0;
    unsigned long theRasterizer = 0;
    theScreenBox->ReleaseCapturedMouse();
    theScreenBox->DeleteAllEntries();
    theRasterizerList->GetCurrentSelection(theRasterizer);
    unsigned long theScreenID = inSettings.mScreenID;
    for (std::vector<EEDisplayScreen>::iterator theScreen = gDisplayRasterizers[theRasterizer].mScreens.begin();
         theScreen != gDisplayRasterizers[theRasterizer].mScreens.end(); theScreen++) {
        theScreenBox->AppendLine(theScreen->mName);
        if (theScreenID == theIndex)
            theScreenBox->SetCurrentSelection(theIndex);
        theIndex++;
    }
}

// FUNCTION: EXE 0x5d8ae7
// Lists the selected screen's video modes, selecting the settings' mode, else the default mode, else the first
static void ShowResolutions(UIForm* inForm, EEGameSettings inSettings)
{
    UWideString theText;
    std::vector<GEVideoMode> theModes;
    UILBString* theRasterizerList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    UIComboBox* theScreenBox = static_cast<UIComboBox*>(inForm->GetControl(kGameSettingsVideoCardComboBox));
    UILBString* theResolutionList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsScreenResListBox));
    EEGameSettings theDefaults(EEGamePreferences::sDefaultSettings);
    unsigned long theSelection = 0;
    bool theFound = false;
    unsigned long theRasterizer;
    theRasterizerList->GetCurrentSelection(theRasterizer);
    GERasterizer* theRasterizerObject = GERasterizer::GetRasterizer(theRasterizer);
    unsigned long theScreen;
    theScreenBox->GetCurrentSelection(theScreen);
    GEScreen* theGEScreen = theRasterizerObject->GetScreen(theScreen);
    unsigned long theIndex = 0;
    FillModes(theRasterizer, theScreen, theModes);
    GEVideoMode theCurrentMode;
    theCurrentMode.mBitCount = inSettings.mGameBitDepth;
    theCurrentMode.mHeight = inSettings.mGameWindowHeight;
    theCurrentMode.mWidth = inSettings.mGameWindowWidth;
    theResolutionList->DeleteAllEntries();
    for (std::vector<GEVideoMode>::iterator it = theModes.begin(); it != theModes.end(); it++) {
        GEVideoMode theMode = *it;
        // DEVIATION: no " x 32 Bit" (one depth); the size's shape in its lowest terms (8:5 by its usual name, 16:10)
        unsigned long theAcross = theMode.mWidth, theDown = theMode.mHeight;
        for (unsigned long a = theAcross, b = theDown; b != 0; ) {
            unsigned long theRest = a % b;
            a = b;
            b = theRest;
            if (b == 0) {
                theAcross /= a;
                theDown /= a;
            }
        }
        if (theAcross == 8 && theDown == 5) {
            theAcross = 16;
            theDown = 10;
        }
        sprintf(theText, "%lu x %lu (%lu:%lu)", theMode.mWidth, theMode.mHeight, theAcross, theDown);
        theResolutionList->AppendLine(theText);
        if (theMode.mBitCount == theCurrentMode.mBitCount && theMode.mHeight == theCurrentMode.mHeight
            && theMode.mWidth == theCurrentMode.mWidth) {
            theSelection = theIndex;
            theFound = true;
        }
        if (!theFound && theMode.mBitCount == theDefaults.mGameBitDepth
            && theMode.mHeight == theDefaults.mGameWindowHeight && theMode.mWidth == theDefaults.mGameWindowWidth) {
            theSelection = theIndex;
            theFound = true;
        }
        theIndex++;
    }
    theResolutionList->ChangeSelectionIndex(theSelection, false, true);
}

// FUNCTION: EXE 0x5d8c79
// Lists the rendering systems, selecting the settings' one
static void ShowRasterizers(UIForm* inForm, EEGameSettings inSettings)
{
    UWideString theName;
    UILBString* theList = static_cast<UILBString*>(inForm->GetControl(kGameSettingsRenderingSysListBox));
    std::vector<EEDisplayRasterizer>::iterator it = gDisplayRasterizers.begin();
    unsigned long theIndex = 0;
    theList->DeleteAllEntries();
    theName = inSettings.mRasterizerName;
    for (; it != gDisplayRasterizers.end(); it++) {
        theList->AppendLine(it->mName);
        if (it->mName == theName)
            theList->ChangeSelectionIndex(theIndex, false, true);
        theIndex++;
    }
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp
// FUNCTION: EE 0x5c84cc
// Fills the graphics check boxes and detail radios from the settings and checks the matching quality preset (or Custom)
// DEVIATION (AoC as a mod): opened for override: an expansion's graphics settings have check boxes of their own (Art of
// Conquest: battlefield ambients)
EE_OVERRIDABLE(presentation)
void ShowGraphics(UIForm* inForm, EEGameSettings inSettings)
{
    UICheckBox* theCheck82 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResFilterCheckbox));
    UICheckBox* theCheck86 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsShadowsCheckbox));
    UICheckBox* theCheck87 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsCloudsCheckbox));
    UICheckBox* theCheck88 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsWeatherEffectsCheckbox));
    UICheckBox* theWaitForVSync = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsVsyncCheckbox));
    UICheckBox* theCheck105 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsFullscreenAntialiasCheckbox));
    UIRadioButton* theQuality0 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio1Lowest));
    UIRadioButton* theQuality1 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio2));
    UIRadioButton* theQuality2 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio3Middle));
    UIRadioButton* theQuality3 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio4));
    UIRadioButton* theQuality4 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio5Highest));
    UIRadioButton* theCustom = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsGQRadio6Custom));
    UIRadioButton* theRadio75 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioHigh));
    UIRadioButton* theRadio76 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioMed));
    UIRadioButton* theRadio77 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsModelDetailRadioLow));
    UICheckBox* theCheck84 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResTexturesCheckbox));
    UIRadioButton* theRadio79 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailHigh));
    UICheckBox* theCheck83 = static_cast<UICheckBox*>(inForm->GetControl(kGameSettingsHiResLightingCheckbox));
    UIRadioButton* theRadio80 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailMed));
    UIRadioButton* theRadio81 = static_cast<UIRadioButton*>(inForm->GetControl(kGameSettingsEffectsDetailLow));
    if (inSettings.mTrilinearFilter)
        theCheck82->SetChecked(true);
    else
        theCheck82->SetChecked(false);
    if (inSettings.mUnitLighting)
        theCheck83->SetChecked(true);
    else
        theCheck83->SetChecked(false);
    if (inSettings.mMIPLevelsToDrop == 0 && inSettings.mTerrainMIPLevelsToDrop == 0)
        theCheck84->SetChecked(true);
    else
        theCheck84->SetChecked(false);
    if (inSettings.mShadowQuality != 0)   // DEVIATION: mShadowQuality (was mDisplayShadows)
        theCheck86->SetChecked(true);
    else
        theCheck86->SetChecked(false);
    if (inSettings.mDisplayClouds)
        theCheck87->SetChecked(true);
    else
        theCheck87->SetChecked(false);
    if (inSettings.mDisplayWeatherEffects)
        theCheck88->SetChecked(true);
    else
        theCheck88->SetChecked(false);
    if (inSettings.mAntiAliasing)
        theCheck105->SetChecked(true);
    else
        theCheck105->SetChecked(false);
    switch (inSettings.mModelDetail) {
    default:
        theRadio75->Check();
        break;
    case 1:
        theRadio76->Check();
        break;
    case 0:
        theRadio77->Check();
        break;
    }
    switch (inSettings.mEffectDetail) {
    default:
        theRadio79->Check();
        break;
    case 1:
        theRadio80->Check();
        break;
    case 0:
        theRadio81->Check();
        break;
    }
    theWaitForVSync->SetChecked(inSettings.mWaitForVSync);
    unsigned long theQuality = GetGraphicsQuality(inForm);
    theCustom->SetDisplayMode(kDisplayModeHidden);
    switch (theQuality) {
    default:
        theCustom->Check();
        theCustom->SetDisplayMode(kDisplayModeShown);
        break;
    case 4:
        theQuality4->Check();
        break;
    case 3:
        theQuality3->Check();
        break;
    case 2:
        theQuality2->Check();
        break;
    case 1:
        theQuality1->Check();
        break;
    case 0:
        theQuality0->Check();
        break;
    }
}
#endif   // EE_AOC

// SYNTHETIC: EXE 0x5d6b94
// SYNTHETIC: EXE 0x5d6b9e
// SYNTHETIC: EXE 0x5d6ba9
// SYNTHETIC: EXE 0x5d6bb5

// the template COMDATs of the video-mode vector and its sort (first-reference order; the vector's begin/end/_Buy/
// _Tidy/_Ucopy/fill/_Construct/operator+/operator- are ICF-folded into other units' twins)
// TEMPLATE: EXE 0x5d8f29
// TEMPLATE: EXE 0x5d8f55
// TEMPLATE: EXE 0x5d8faf
// TEMPLATE: EXE 0x5d9277
// TEMPLATE: EXE 0x5d9332
// TEMPLATE: EXE 0x5d9361
// TEMPLATE: EXE 0x5d938a
// TEMPLATE: EXE 0x5d9463
// TEMPLATE: EXE 0x5d94a0
// TEMPLATE: EXE 0x5d9554
// TEMPLATE: EXE 0x5d9594
// TEMPLATE: EXE 0x5d959a
// TEMPLATE: EXE 0x5d95d7
// TEMPLATE: EXE 0x5d9616
// TEMPLATE: EXE 0x5d9734
// TEMPLATE: EXE 0x5d9769
// TEMPLATE: EXE 0x5d97d0
// TEMPLATE: EXE 0x5d97f9
// TEMPLATE: EXE 0x5d981e
// TEMPLATE: EXE 0x5d98bf
// TEMPLATE: EXE 0x5d9920
// TEMPLATE: EXE 0x5d994d
// TEMPLATE: EXE 0x5d99b4

// FUNCTION: EXE 0x5d99fb
// Returns the game preferences' current settings
// (EEGamePreferences::GetSettings, the inline accessor no caller expands; the ICF representative of its twins)
