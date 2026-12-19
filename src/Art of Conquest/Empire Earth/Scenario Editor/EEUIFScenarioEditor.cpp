// Art of Conquest's functions of Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp (tools/game_switch.py): the
// scenario editor form's mini map dirtied on every frame
#include <windows.h>
#include "platform/PlatFile.h"
#include <mbstring.h>
#include <algorithm>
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
#include "lle/GELine.h"
#include "lle/UITextLabel.h"
#include "lle/UIEditBox.h"
#include "lle/UIListBox.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UILBString.h"
#include "lle/UIComboBox.h"
#include "lle/UIFileComboBox.h"
#include "lle/UIFormManager.h"
#include "lle/UResourceFile.h"
#include "lle/UISlider.h"
#include "lle/UICheckBox.h"

#include "lle/UIRadioButton.h"
#include "lle/UITriStateCheckBox.h"
#include <vector>
#include <deque>

#include "ee/EmpireEarth.h"
#include "ee/EEAction.h"
#include "ee/EEUIManager.h"
#include "ee/EEUserInterface.h"
#include "ee/EECivilization.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EESMEffect.h"
#include "ee/EESETSBaseObject.h"
#include "ee/EESETriggerScreen.h"
#include "ee/EESEEChangeEffectAction.h"
#include "ee/EESEEGCPlace.h"
#include "ee/EESEEPlace.h"
#include "ee/EESEEvents.h"
#include "lle/USingleton.h"
#include "ee/EECalamityClass.h"
#include "ee/EECalamityManager.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEScenarioManager.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EESETSEScenarioComboBox.h"
#include "ee/EESETSUICBPlayer.h"
#include "ee/EESETSEffectControls.h"
#include "ee/EESETSEffectType.h"
#include "lle/GE3DPoint.h"
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "ee/EEMap.h"
#include "ee/EEMouse.h"
#include "ee/EEGraphics.h"
#include "ee/EEAScroll.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EESMArea.h"
#include "ee/EEUnit.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EESMObject.h"
#include "ee/EESEPlayerScreen.h"
#include "ee/EEMessage.h"
#include "ee/EESETSConditionControls.h"
#include "ee/EEALasso.h"
#include "ee/EEAMouseClick.h"
#include "ee/EESEALasso.h"
#include "ee/EESEAMouseClick.h"
#include "ee/EESETSAMouseClick.h"
#include "ee/EESETSALasso.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EESETSOUnitList.h"
#include "ee/EESETSAComboBox.h"
#include "ee/EESETSAEditBox.h"
#include "ee/EESETSObject.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEUIFScenarioEditorEvents.h"
#include "ee/EESMTrigger.h"
#include "ee/EESMCondition.h"
#include <stdio.h>
#include "ee/EEUIMiniMap.h"
#include "ee/EEUIEWheelZoom.h"
#include "ee/EEUIEHotKeyZoom.h"
#include "ee/EEUIECameraEvents.h"
#include "ee/EEUIEGrabScroll.h"
#include "ee/EEUIEMainGameEvents.h"
#include "ee/EEUIFSEMainButton.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EESEEHideUI.h"
#include "ee/EEStringIDs.h"
extern EE_DATA char gEmptyString[];                 // 0x4e5b98 (pooled "")
extern EE_DATA unsigned long& gTexturePixelDepth;    // 0x5308b4
extern EE_DATA GEFont* gU531930;                    // 0x531930 (Empire Earth.cpp's fonts)
extern EE_DATA GEFont* gU531934;                    // 0x531934
extern EE_DATA GEFont* gU531938;                    // 0x531938

#include "ee/EESEEditorTab.h"
#include "ee/EEMouse.h"
#include "ee/EEModData.h"   // DEVIATION (AoC as a mod): EE_DATA, for the variables a native mod reads

void EEPreviewEditorPlacement(const GE2DPoint& inLocation);

// The mini map's size and the screen height: plain (non-folded) .rdata floats in the original (0x444f88, 0x44507c),
// read by the ctor only (provisional names)
static const float kSEMiniMapSize = 169.84f;
static const float kSEScreenHeight = 768.0f;

// FUNCTION: EXE 0x59d615
// Creates the editor form (id 1000, 15 control groups): button texture, edge scroll, mini map, player combo box,
// labels, tab groups, tool bar, hide-UI check box, camera and trigger save/load and debug hot keys; map tab on
EEUIFScenarioEditor::EEUIFScenarioEditor(UIManager* inManager)
    : UIForm(1000, 0xf, inManager, -1, true)
{
    UWideString theText;
    UIHotKey theHotKey;
    GETextureDescription theDescription;
    GEText* theGEText;
    theDescription.mPixelDepth = gTexturePixelDepth;
    theDescription.mNumMipLevelsToDrop = 0;
    theDescription.mSurfaceVolatility = 1;
    theDescription.mFrameFormat = 0;
    theDescription.mIs3DRenderable = false;
    theDescription.mIsTransparencyEnabled = false;
    theDescription.mHasAlpha = true;
    theDescription.mCreateMIPMaps = true;
    unsigned long theIndex = 0;
    this->SetRectangle(GERectangle(0.0f, 0.0f, 1023.0f, 767.0f));
    this->mButtonTexture = gRasterizer->GetTextureManager(this->GetManager()->GetScreen())->LoadTexture("textures\\SE Buttons",
                                                                                  theDescription);
    this->mButtonTexture->Reference();
    this->mEdgeScroll = new EEAScroll;
    this->mPoll = new TMPoll(500, 0, false);
    this->mPoll->Start();
    this->mIsEntityGroupEnabled = false;
    this->mB2B1 = false;
    this->mCurrentEntityGroup = 0;
    this->mB2B2 = false;
    this->mLoadThread = NULL;
    this->CreateBackground();

    // the mini map (169.84 square, in the bottom right corner)
    this->mMiniMap = new EEUIMiniMap(GERectangle(GE2DPoint(1024.0f - kSEMiniMapSize, kSEScreenHeight - kSEMiniMapSize), kSEMiniMapSize,
                                        kSEMiniMapSize), this,
                            theIndex, 8, 3);
    theIndex++;
    this->AddControl(this->mMiniMap, 0);
    this->mMiniMap->SetDisplayMode(kDisplayModeHidden);

    // the player combo box
    this->mPlayerComboBox = new UIComboBox(0x149, 1, std::vector<UWideString>(), gU531938, GERectangle(GE2DPoint(0.0f, 0.0f), 140.0f,
                           20.0f), 400, this, theIndex, 0, 2);
    this->mPlayerComboBox->SetTextBoxBgOpacity(0.4f);
    theGEText = this->mPlayerComboBox->GetGEText();
    theGEText->SetFgColor(GEColor(0.99607843f, 0.96862745f, 0.1254902f));
    theGEText->SetIsTransparent(true);
    this->mPlayerComboBox->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    this->mPlayerComboBox->SetBgOpacity(1.0f);
    this->AddControl(this->mPlayerComboBox, 0);
    this->mPlayerComboBox->SetDisplayMode(kDisplayModeHidden);
    theIndex++;
    this->mNewPlayerEvent = new EEUIENewPlayer;
    this->mPlayerComboBox->SetTriggerEvent(kControlTriggerSelectionChanged, this->mNewPlayerEvent);

    // the top text label
    this->mLoadTextLabel = new UITextLabel(UWideString(gEmptyString), gU531930, 9,
                            GERectangle(GE2DPoint(500.0f, 0.0f), 300.0f, (float)gU531930->GetHeight()), this, 0,
                            theIndex, 0);
    this->mLoadTextLabel->SetAlignment(kTextAlignRight);
    this->mLoadTextLabel->SetBgOpacity(0.4f);
    theGEText = this->mLoadTextLabel->GetGEText();
    theGEText->SetFgColor(GEColor(0.99607843f, 0.96862745f, 0.1254902f));
    theGEText->SetIsTransparent(true);
    this->AddControl(this->mLoadTextLabel, 0);
    theIndex++;
    this->mLoadTextLabel->SetDisplayMode(kDisplayModeHidden);
    this->mLoadTextLabel->SetAlwaysDirty(true);
    this->mLoadTextLabel->SetFitRectToText(true);

    // the loading text label
    this->mHelpLabel = new UITextLabel(UWideString(gEmptyString), gU531934, 0x10, GERectangle(GE2DPoint(0.0f, 0.0f), 400.0f, 400.0f),
                            this, 1, theIndex, 0);
    this->mHelpLabel->SetAlignment(kTextAlignLeft);
    this->mHelpLabel->SetBgOpacity(1.0f);
    this->mHelpLabel->SetBgColor(GEColor());
    this->SetUseToolTips(true);
    this->SetHelpTextTimeDelay(600);
    theGEText = this->mHelpLabel->GetGEText();
    theGEText->SetFgColor(GEColor(0.0f, 0.0f, 0.0f));
    theGEText->SetIsTransparent(true);
    this->AddControl(this->mHelpLabel, 0);
    theIndex++;
    this->mHelpLabel->SetDisplayMode(kDisplayModeHidden);
    this->mHelpLabel->SetAlwaysDirty(true);
    this->mHelpLabel->SetFitRectToText(true);

    this->CreatePanels(theIndex);
    this->CreateTabButtons(theIndex);
    this->CreateToolbarButtons(theIndex);

    // the hide-UI check box
    this->mHideUICheckBox = new UICheckBox(kScenarioEditorHideUICheckBox, UWideString(gEmptyString), gU531934,
                           GERectangle(GE2DPoint(849.0f, 718.0f), 20.0f, 20.0f), this, theIndex, 0, false);
    this->mHideUICheckBox->SetStringTableID(IDS_HIDE_UI);
    this->mHideUICheckBox->SetChecked(true);
    EESEEHideUI* theHideUI = new EESEEHideUI;
    this->mHideUICheckBox->SetTriggerEvent(kControlTriggerChecked, theHideUI);
    this->mHideUICheckBox->SetTriggerEvent(kControlTriggerUnchecked, theHideUI);
    theHideUI->Dereference();
    this->AddControl(this->mHideUICheckBox, 0);
    theIndex++;
    this->mHideUICheckBox->SetDisplayMode(kDisplayModeHidden);
    this->GetEntityGroup(0)->Enable();

    // the camera
    this->mWheelZoomEvent = new EEUIEWheelZoom;
    this->SetMouseWheelMoveEvent(this->mWheelZoomEvent);
    this->mZoomInEvent = new EEUIEHotKeyZoom(0);
    theHotKey.SetKey(kKeyRBracket);
    theHotKey.SetPressedEvent(this->mZoomInEvent);
    this->AddHotKey(theHotKey, 0);
    this->mZoomOutEvent = new EEUIEHotKeyZoom(1);
    theHotKey.SetKey(kKeyLBracket);
    theHotKey.SetPressedEvent(this->mZoomOutEvent);
    this->AddHotKey(theHotKey, 0);
    this->mDisableMouseMoveEvent = new EEUIEDisableMouseMove;
    this->mEnableMouseMoveEvent = new EEUIEEnableMouseMove;
    this->mRevolveCameraEvent = new EEUIERevolveCamera;
    this->mRotateCameraEvent = new EEUIERotateCamera;
    theHotKey.SetKey(kKeyGrave);
    theHotKey.SetJustPressedEvent(this->mDisableMouseMoveEvent);
    theHotKey.SetPressedEvent(this->mRotateCameraEvent);
    theHotKey.SetJustUnpressedEvent(this->mEnableMouseMoveEvent);
    this->AddHotKey(theHotKey, 0);
    EEUIEReturnToHomeRotation* theHome = new EEUIEReturnToHomeRotation;
    theHotKey.SetKey(kKeyHome);
    theHotKey.SetJustPressedEvent(theHome);
    theHotKey.SetPressedEvent(NULL);
    theHotKey.SetJustUnpressedEvent(NULL);
    this->AddHotKey(theHotKey, 0);
    theHome->Dereference();

    // the trigger-only save and load, the grab scroll, the debug hot keys
    this->AddHotKey(kKeyS, kKeyControl, kKeyNone, kKeyNone, NULL, NULL, new EEUIESaveScenarioTriggersOnly, NULL, 0, false);
    this->AddHotKey(kKeyL, kKeyControl, kKeyNone, kKeyNone, NULL, NULL, new EEUIELoadScenarioTriggersOnly, NULL, 0, false);
    this->mGrabScroll = new EEUIEGrabScroll;
    this->SetMouseMiddleButtonPressedEvent(this->mGrabScroll);
    this->SetMouseMiddleButtonUnpressedEvent(this->mGrabScroll);
    this->AddHotKey(kKeyTab, kKeyNone, kKeyNone, kKeyNone, new EEUIEMGToggleShowHiddenUnits, NULL, NULL, NULL, 0, false);
    this->AddHotKey(kKeyD, kKeyControl, kKeyNone, kKeyNone, NULL, NULL, new EEUIEMGDumpLoadedMedia(false, false), NULL, 1, false);
    this->AddHotKey(kKeyD, kKeyControl, kKeyShift, kKeyNone, NULL, NULL, new EEUIEMGDumpLoadedMedia(true, false), NULL, 1, false);
    this->mIsSwitching = false;
    this->mIsSuspended = false;
    this->mIsUIHidden = false;
    this->mNumCargoUnits = 0;
    this->mExitAfterSave = false;
    this->mTabButtons[kEditorTabMap]->Check();
    this->mC1A0.SetPointsAndMax(gWorldTable.GetLongValue(76));
    gResource->GetString(IDS_SE_MAP_NONE, theText);
    this->SetMusicFileName(theText);
}

// FUNCTION: EXE 0x59e72c
// Prepares the frame: dirties the game view (unless full view) and mini map, moves the placement ghost,
// updates the current tab group and the edge scroll (unless full view or a control holds the mouse)
long EEUIFScenarioEditor::CopyData()
{
    GERectangle theRectangle = gViewport.GetViewRectangle();
    if (!sEditorTabs[this->mCurrentTab].mFullView) {
        theRectangle.SetRight(theRectangle.GetRight() - 1.0f);
        theRectangle.SetBottom(theRectangle.GetBottom() - 1.0f);
        this->GetManager()->AddDirtyRectangle(theRectangle, this);
    }
    this->mMiniMap->SetDirty(true);
    this->mWasUIHidden = this->mIsUIHidden;
    EEPreviewEditorPlacement(gMouse->mPosition);
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Update();
    if (!sEditorTabs[this->mCurrentTab].mFullView
        && (!this->GetIsMouseCaptured() || sEditorTabs[this->mCurrentTab].mGroup == 1 || sEditorTabs[this->mCurrentTab].mGroup == 2))
        this->mEdgeScroll->Update(gMouse->mPosition);
    return UIForm::CopyData();
}
