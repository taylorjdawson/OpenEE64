// C:\EEX\Empire Earth\Scenario Editor\EEUIFScenarioEditor.cpp (file name inferred: no __FILE__; RTTI class
// EEUIFScenarioEditor). The scenario editor's main form, first part: 0x19cc39..0x19e2d2 (the form's own events'
// handlers, the ctor, the event ??_Gs it emits). The unit continues with the parts once kept as EEUIEGrabScroll.cpp
// (0x19e2d2) and EEUIEOpenCivBuilder.cpp (0x19eba9): EEUIFScenarioEditor.h places the unit at ~0x19cc39..0x1a0315
// (one file). After EESEUnit.cpp. Unit flags: the exe module set.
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
#include "lle/UIAnchor.h"   // DEVIATION: the mapped form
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
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE
#include "ee/EEModEvents.h"     // DEVIATION: ours (the editor events, the mods' means on the editor)
#include "ee/EEModManager.h"
#include "ee/EEModUI.h"
#include "ee/EEUIFSEPaint.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EESEAPaint.h"
#include "ee/EEUIFSEMap.h"
#include "ee/EEUIFSEElevation.h"
#include "ee/EEUIFSETerrain.h"
extern char gEmptyString[];                 // 0x4e5b98 (pooled "")
extern unsigned long& gTexturePixelDepth;    // 0x5308b4
extern GEFont* gU531930;                    // 0x531930 (Empire Earth.cpp's fonts)
extern GEFont* gU531934;                    // 0x531934
extern GEFont* gU531938;                    // 0x531938

// FUNCTION: EXE 0x59cc39
// Refreshes the unit tab's unit types and the players tab's tech lists when another player is picked
long EEUIENewPlayer::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    EEUIFScenarioEditor* theEditor = static_cast<EEUIFScenarioEditor*>(inForm);
    theEditor->GetUnitScreen()->ReselectUnitType();
    theEditor->GetPlayerScreen()->FillTechLists();
    return kErrorOK;
}

// FUNCTION: EXE 0x59cc5e
// Turns the camera back to the editor's home rotation (45 degree yaw, 35 degree downward pitch) (Home key)
EE_OVERRIDABLE(presentation)
long EEUIEReturnToHomeRotation::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    GETransformation theTransformation;
    theTransformation.MakeIdentity();
    gWorld.mCameraControl.SetViewTurn(theTransformation, false);
    theTransformation.SetOrientationYPR(0.7853982f, -0.61086524f, 0.0f);
    gWorld.mCameraControl.SetOffsetTurn(theTransformation, false);
    return kErrorOK;
}

// FUNCTION: EXE 0x59ccc0
// Saves the scenario triggers to ScenarioTriggers.scn and writes a ScenarioTriggers.txt report of every trigger,
// the unused effects, conditions, objects and areas and slow looping triggers (Ctrl+S); returns the open result
long EEUIESaveScenarioTriggersOnly::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    FSFileSpec theFile;
    EEScenarioManager* theManager = gWorld.mScenarioManager;
    UString thePath(260);
    theFile.SetVolume(gStartupVolume);
    theFile.SetDirectory(gStartupDirectory);
    theFile.SetFile("ScenarioTriggers.scn");
    theFile.Create();
    long theResult = theFile.Open(kFileAccessWrite);
    if (theResult == kErrorOK)
        theManager->Save(kSaveGameMajorVersion, kSaveGameMinorVersion, theFile);
    theFile.Close();
    thePath = gStartupVolume + gStartupDirectory + "ScenarioTriggers.txt";
    if (theResult == kErrorOK) {
        FILE* theText = PlatFOpen(thePath, "w");
        if (theText) {
            unsigned long i;
            for (i = 0; i < theManager->mTriggers.size(); i++) {
                EESMTrigger* theTrigger = theManager->GetTrigger(i);
                fprintf(theText, "%s\n", (const char*)theTrigger->mName);
                if (theTrigger->mText.GetLength() > 0)
                    fprintf(theText, "Description:\n\"%s\"\n", (const char*)theTrigger->mText);
                if (!theTrigger->mIsOn)
                    fprintf(theText, "\tTrigger starts OFF\n");
                if (theTrigger->mConditionDuration)
                    fprintf(theText, "\tConditions True for %ld\n", theTrigger->mConditionDuration);
                if (theTrigger->mIsLooping)
                    fprintf(theText, "\tLooping\n");
                fprintf(theText, "\tIf ");
                unsigned long j; for (j = 0; j < theTrigger->GetConditionCount(); j++) {
                    EESMTConditionWrapper* theWrapper = theTrigger->GetCondition(j);
                    if (theWrapper->mIsNot)
                        fprintf(theText, " NOT");
                    EESMCondition* theCondition = theManager->GetCondition(theWrapper->mValue);
                    if (theCondition)
                        fprintf(theText, " (%s) ", (const char*)theCondition->mName);
                    else
                        fprintf(theText, " (BAD CONDITION) ");
                    if (theWrapper->mOperator == kSMTriggerOperatorAnd)
                        fprintf(theText, " AND");
                    else if (theWrapper->mOperator == kSMTriggerOperatorOr)
                        fprintf(theText, " OR");
                }
                fprintf(theText, "\n\tThen ");
                for (j = 0; j < theTrigger->mEffects.size(); j++) {
                    EESMTEffectWrapper* theWrapper = theTrigger->GetEffect(j);
                    if (theWrapper->mDelay)
                        fprintf(theText, " (Delay %ld sec) ", theWrapper->mDelay);
                    EESMEffect* theEffect = theManager->GetEffect(theWrapper->mEffectIndex);
                    if (theEffect)
                        fprintf(theText, " (%s) ", (const char*)theEffect->mName);
                    else
                        fprintf(theText, " (BAD EFFECT) ");
                    if (theWrapper->mOperator == kSMTriggerOperatorAnd)
                        fprintf(theText, " AND");
                    else if (theWrapper->mOperator == kSMTriggerOperatorOr)
                        fprintf(theText, " OR");
                }
                fprintf(theText, "\n\n");
            }

            for (i = 1; i < theManager->mEffects.size(); i++) {
                bool theUnused = true;
                EESMEffect* theEffect = theManager->GetEffect(i);
                if (theEffect->mType == kSMEffectNone)
                    theUnused = false;
                for (unsigned long j = 0; theUnused && j < theManager->GetNumTriggers(); j++) {
                    EESMTrigger* theTrigger = theManager->GetTrigger(j);
                    for (unsigned long k = 0; theUnused && k < theTrigger->mEffects.size(); k++) {
                        if (theTrigger->GetEffect(k)->mEffectIndex == i)
                            theUnused = false;
                    }
                }
                if (theUnused)
                    fprintf(theText, "Effect: (%s) is not used in any trigger\n", (const char*)theManager->GetEffect(i)->mName);
            }

            for (i = 1; i < theManager->GetNumConditions(); i++) {
                bool theUnused = true;
                EESMCondition* theCondition = theManager->GetCondition(i);
                if (theCondition->mType < kSMConditionPlayerAttribute)
                    theUnused = false;
                for (unsigned long j = 0; theUnused && j < theManager->mTriggers.size(); j++) {
                    EESMTrigger* theTrigger = theManager->GetTrigger(j);
                    for (unsigned long k = 0; theUnused && k < theTrigger->mConditions.size(); k++) {
                        if (theTrigger->GetCondition(k)->mValue == i)
                            theUnused = false;
                    }
                }
                if (theUnused)
                    fprintf(theText, "Condition: (%s) is not used in any trigger\n", (const char*)theManager->GetCondition(i)->mName);
            }

            for (i = 1; i < theManager->mObjects.size(); i++) {
                bool theUnused = true;
                unsigned long j; for (j = 1; theUnused && j < theManager->mEffects.size(); j++) {
                    EESMEffect* theEffect = theManager->GetEffect(j);
                    for (unsigned long k = 0; theUnused && k < theEffect->mObjects.size(); k++) {
                        if (theEffect->mObjects[k] == i)
                            theUnused = false;
                    }
                    if (theUnused && (theEffect->mTargetObject == i || theEffect->mPlaceObject == i ||
                        theEffect->mTextObject == i || theEffect->mObject == i ||
                        theEffect->mTaskObject == i || theEffect->mLocationObject == i))
                        theUnused = false;
                }
                for (j = 1; theUnused && j < theManager->mConditions.size(); j++) {
                    EESMCondition* theCondition = theManager->GetCondition(j);
                    if (theCondition->mType != kSMConditionObject || theCondition->mObjectIndex != i)
                        continue;
                    for (unsigned long k = 0; theUnused && k < theManager->mTriggers.size(); k++) {
                        EESMTrigger* theTrigger = theManager->GetTrigger(k);
                        for (unsigned long n = 0; theUnused && n < theTrigger->mConditions.size(); n++) {
                            if (theTrigger->GetCondition(n)->mValue == j)
                                theUnused = false;
                        }
                    }
                }
                for (j = 1; theUnused && j < theManager->mObjects.size(); j++) {
                    EESMObject* theObject = theManager->GetScenarioObject(j);
                    if (theObject->mParent == i || theObject->mNearObject == i)
                        theUnused = false;
                }
                if (theUnused)
                    fprintf(theText, "Object: (%s) is not used in any condition, effect or other object\n", (const char*)theManager->GetScenarioObject(i)->mName);
            }

            for (i = 2; i < theManager->mAreas.size(); i++) {
                bool theUnused = true;
                unsigned long j; for (j = 1; theUnused && j < theManager->GetNumEffects(); j++) {
                    EESMEffect* theEffect = theManager->GetEffect(j);
                    if (theEffect->mTargetArea == i || theEffect->mPlaceArea == i ||
                        theEffect->mTaskArea == i || theEffect->mLocationArea == i)
                        theUnused = false;
                }
                for (j = 1; theUnused && j < theManager->GetNumObjects(); j++) {
                    if (theManager->GetScenarioObject(j)->mArea == i)
                        theUnused = false;
                }
                if (theUnused)
                    fprintf(theText, "Area: (%s) is not used in any condition, effect or Object\n", (const char*)theManager->GetArea(i)->mName);
            }

            for (i = 0; i < theManager->mTriggers.size(); i++) {
                EESMTrigger* theTrigger = theManager->GetTrigger(i);
                if (!theTrigger->mIsLooping)
                    continue;
                for (unsigned long j = 0; j < theTrigger->mEffects.size(); j++) {
                    EESMEffect* theEffect = theManager->GetEffect(theTrigger->GetEffect(j)->mEffectIndex);
                    // A missing effect is listed as BAD EFFECT above; skip it here instead of dereferencing NULL.
                    if (theEffect == NULL)
                        continue;
                    if ((theEffect->mType == kSMEffectObject && (theEffect->mObjectAction == kSMObjectActionClassName || theEffect->mObjectAction == kSMObjectActionClassAttribute)) ||
                        (theEffect->mType == kSMEffectPlayer && theEffect->mPlayerAction == kSMPlayerActionModifyTechTree))
                        fprintf(theText, "WARNING: Potential performance issue with looping Trigger (%s) calling effect (%s) which repeatedly sets the objects name, class attribute or player tech\n", (const char*)theTrigger->mName, (const char*)theEffect->mName);
                }
            }
            fclose(theText);
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x59d582
// Loads the scenario triggers back from ScenarioTriggers.scn in the startup directory (Ctrl+L); always returns OK
long EEUIELoadScenarioTriggersOnly::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    FSFileSpec theFile;
    theFile.SetVolume(gStartupVolume);
    theFile.SetDirectory(gStartupDirectory);
    theFile.SetFile("ScenarioTriggers.scn");
    if (theFile.Open(kFileAccessRead) == kErrorOK)
        gWorld.mScenarioManager->Load(kSaveGameMajorVersion, kSaveGameMinorVersion, theFile);
    theFile.Close();
    return kErrorOK;
}


#ifndef EE_AOC   // Art of Conquest: Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp
// NO MARK (AoC as a mod): nothing to carry: the scenario editor is the game's own under a mod, laid out as the
//   game lays it out (the owner's rule: no editor layout of an expansion's)
// FUNCTION: EE 0x58d3e1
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
    // DEVIATION: the form covers the window and is a mapped form of the size its layout is written in: each control
    // keeps the design's pixels and is mapped to the window by its own anchor, centred unless set (lle/UIAnchor.h,
    // the mapped form; was the form's rectangle 0, 0, 799, 599, drawn in the window's top left corner)
    this->SetRectangle(GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth() - 1.0f,
                                   (float)gGameWindow->GetHeight() - 1.0f));
    this->SetMappedDesign(800, 600);
    this->mButtonTexture = gRasterizer->GetTextureManager(this->GetManager()->GetScreen())->LoadTexture("textures\\SE Buttons",
                                                                                  theDescription);
    this->mButtonTexture->Reference();
    // DEVIATION: the buttons' texture is smoothed, as the menus' are (the editor set no filter and drew it 1 : 1; the
    // game's own controls table loads the same texture for a button of the game's and smooths it there, so the
    // editor's buttons, now drawn at the UI scale, changed their look after a test game)
    this->mButtonTexture->SetStageMinFilterMode(kMinFilterLinear, -1);
    this->mButtonTexture->SetStageMagFilterMode(kMagFilterLinear, -1);
    this->mEdgeScroll = new EEAScroll;
    this->mPoll = new TMPoll(500, 0, false);
    this->mPoll->Start();
    this->mIsEntityGroupEnabled = false;
    this->mB2B1 = false;
    this->mCurrentEntityGroup = 0;
    this->mB2B2 = false;
    this->mLoadThread = NULL;
    this->CreateBackground();

    // the mini map (134 square, in the bottom right corner)
    this->mMiniMap = new EEUIMiniMap(GERectangle(GE2DPoint(662.0f, 454.0f), 134.0f, 134.0f), this,
                            theIndex, 8, 3);
    theIndex++;
    this->AddControl(this->mMiniMap, 0);
    this->mMiniMap->SetMapAnchor(kAnchorRight | kAnchorBottom);   // DEVIATION: the editor's anchors (SetMapAnchors)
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
    this->mLoadTextLabel->SetMapAnchor(kAnchorRight | kAnchorTop);   // DEVIATION: the editor's anchors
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
    unsigned long theFirstButton = theIndex;   // DEVIATION: the editor's anchors (SetMapAnchors)
    this->CreateTabButtons(theIndex);
    this->SetMapAnchors(theFirstButton, theIndex, kAnchorLeft | kAnchorBottom);
    theFirstButton = theIndex;
    this->CreateToolbarButtons(theIndex);
    this->SetMapAnchors(theFirstButton, theIndex, kAnchorRight | kAnchorBottom);

    // the hide-UI check box
    this->mHideUICheckBox = new UICheckBox(kScenarioEditorHideUICheckBox, UWideString(gEmptyString), gU531934,
                           GERectangle(GE2DPoint(625.0f, 580.0f), 20.0f, 20.0f), this, theIndex, 0, false);
    this->mHideUICheckBox->SetStringTableID(IDS_HIDE_UI);
    this->mHideUICheckBox->SetChecked(true);
    EESEEHideUI* theHideUI = new EESEEHideUI;
    this->mHideUICheckBox->SetTriggerEvent(kControlTriggerChecked, theHideUI);
    this->mHideUICheckBox->SetTriggerEvent(kControlTriggerUnchecked, theHideUI);
    theHideUI->Dereference();
    this->AddControl(this->mHideUICheckBox, 0);
    this->mHideUICheckBox->SetMapAnchor(kAnchorRight | kAnchorBottom);   // DEVIATION: the editor's anchors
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
    // (the mods' made moments, after every control of the editor's own: those keep their indices, anchors and order)
    const bool theDeclared = EEModUIHasEditorDeclarations();
    EEUIFScenarioEditor::sModMoment = kSEModMomentTabs;
    // DEVIATION: the hook editor_map_made (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorMapMade] != NULL || theDeclared)
        EEModAnnounceEditorMapMade(static_cast<EEUIFSEMap*>(this->mTabGroups[kEditorTabMap]), this, theIndex);
    // DEVIATION: the hook editor_elevation_made (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorElevationMade] != NULL || theDeclared)
        EEModAnnounceEditorElevationMade(static_cast<EEUIFSEElevation*>(this->mTabGroups[kEditorTabElevation]), this,
                                         theIndex);
    // DEVIATION: the hook editor_terrain_made (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorTerrainMade] != NULL || theDeclared)
        EEModAnnounceEditorTerrainMade(static_cast<EEUIFSETerrain*>(this->mTabGroups[kEditorTabTerrain]), this,
                                       theIndex);
    // DEVIATION: the hook editor_units_made (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorUnitsMade] != NULL || theDeclared)
        EEModAnnounceEditorUnitsMade(this->GetUnitScreen(), this, theIndex);
    EEUIFScenarioEditor::sModMoment = kSEModMomentKeys;
    // DEVIATION: the hook editor_made (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorMade] != NULL || theDeclared)
        EEModAnnounceEditorMade(this, theIndex);
    EEUIFScenarioEditor::sModMoment = kSEModMomentNone;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x59e17a
// Destroys and frees the mouse wheel zoom event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e1a5
// Destroys and frees the dump-loaded-media hot key event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e1d0
// Destroys and frees the show-hidden-units toggle event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e1fb
// Destroys and frees the zoom hot key event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e226
// Destroys and frees the disable-mouse-move event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e251
// Destroys and frees the enable-mouse-move event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e27c
// Destroys and frees the revolve-camera event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e2a7
// Destroys and frees the rotate-camera event (scalar deleting destructor, emitted with its vtable)

// ---- 0x19e2d2..0x19eba9 (formerly EEUIEGrabScroll.cpp; one TU with the form) ----
// The grab scroll, the form's events' deleting destructors and the form's own members (once kept as
// C:\EEX\Empire Earth\Scenario Editor\EEUIEGrabScroll.cpp; file name inferred: no __FILE__).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/ESChecksum.h"
#include "lle/FSFile.h"
#include "lle/FSBasicFile.h"
#include "lle/FSFileSpec.h"
#include "lle/FSMemoryFile.h"
#include "lle/GE2DPoint.h"
#include "lle/GEColor.h"
#include "lle/GE3DLine.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVertexArray.h"
#include "lle/GEOrientation.h"
#include "lle/GERectangle.h"
#include "lle/GERhombus.h"
#include "lle/GETransformation.h"
#include "lle/GEVector.h"
#include "lle/ISEntity.h"
#include "lle/PIMModule.h"
#include "lle/NEProtocolConfiguration.h"
#include "lle/TSCriticalSection.h"
#include "lle/SEConductor.h"
#include "lle/SEMixer.h"
#include "lle/SESample.h"
#include "lle/TSEvent.h"
#include "lle/TSReadWriteLock.h"
#include "lle/TSThread.h"
#include "lle/TSScheduler.h"
#include "lle/UILayoutUtility.h"
#include "lle/UIEntity.h"
#include "lle/UIControl.h"
#include "lle/UIForm.h"
#include "lle/UIEvent.h"
#include "lle/UMFastMath.h"
#include "lle/URandom.h"
#include "lle/UString.h"
#include "lle/UWideString.h"
#include "ee/EEUIEGrabScroll.h"
#include "ee/EECivilization.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EEUnit.h"
#include "ee/EESEUnit.h"
#include "lle/TMPoll.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/GELine.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/UIManager.h"
#include "lle/UIScrollBar.h"
#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "ee/EEAction.h"
#include "lle/GEBitmap.h"
#include "lle/UIButton.h"
#include "lle/UICheckBox.h"
#include "lle/UIEditBox.h"
#include "lle/UIComboBox.h"
#include "lle/UITextLabel.h"
#include "lle/UIFullBackground.h"
#include "ee/EEAScroll.h"
#include "ee/EEUIMiniMap.h"
#include "ee/EEUIFSEMainButton.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EEUIFSEUndo.h"
#include "ee/EEUIFSERedo.h"
#include "ee/EESEEditorTab.h"
#include "ee/EEMouse.h"

void EEPreviewEditorPlacement(const GE2DPoint& inLocation);

// FUNCTION: EXE 0x59e2d2
// Creates the middle-button grab-scroll event, not grabbing and with no saved mouse-move event
EEUIEGrabScroll::EEUIEGrabScroll()
{
    this->mSavedMouseMoveEvent = NULL;
    this->mIsGrabbing = false;
}

// SYNTHETIC: EXE 0x59e2ed
// (the scalar deleting destructor, emitted with the vtable; slot EEUIEGrabScroll+0x0)

// FUNCTION: EXE 0x59e309
// Destroys the grab-scroll event, releasing the mouse-move event it saved
EEUIEGrabScroll::~EEUIEGrabScroll()
{
    if (this->mSavedMouseMoveEvent != NULL) {
        this->mSavedMouseMoveEvent->Dereference();
    }
}

// FUNCTION: EXE 0x59e32f
// Destroys and frees the new-player event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e35a
// Destroys and frees the home-rotation event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e385
// Destroys and frees the trigger-only save event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59e3b0
// Destroys and frees the trigger-only load event (scalar deleting destructor, emitted with its vtable)

// SYNTHETIC: EXE 0x59e3db
// (the scalar deleting destructor, emitted with the vtable; slot EEUIFScenarioEditor+0x0)

// FUNCTION: EXE 0x59e3f7
// Destroys the editor form, releasing its events, textures and edge scroll and deleting its tabs and controls
EEUIFScenarioEditor::~EEUIFScenarioEditor()
{
    // (the mods' closed moments, before anything of the editor's is let go: units first, so that a mod's control beside
    // another mod's goes first)
    const bool theDeclared = EEModUIHasEditorDeclarations();
    // DEVIATION: the hook editor_units_closed (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorUnitsClosed] != NULL || theDeclared)
        EEModAnnounceEditorUnitsClosed(this->GetUnitScreen(), this);
    // DEVIATION: the hook editor_terrain_closed (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorTerrainClosed] != NULL || theDeclared)
        EEModAnnounceEditorTerrainClosed(static_cast<EEUIFSETerrain*>(this->mTabGroups[kEditorTabTerrain]), this);
    // DEVIATION: the hook editor_elevation_closed (ee/EEModEvents.h)
    if (gModHandlers[kModEventEditorElevationClosed] != NULL || theDeclared)
        EEModAnnounceEditorElevationClosed(static_cast<EEUIFSEElevation*>(this->mTabGroups[kEditorTabElevation]),
                                           this);
    // DEVIATION: the hook editor_map_closed (ee/EEModEvents.h); it lets go a Create Map a mod holds back too
    if (gModHandlers[kModEventEditorMapClosed] != NULL || gModHandlers[kModEventEditorCreateMap] != NULL || theDeclared)
        EEModAnnounceEditorMapClosed(static_cast<EEUIFSEMap*>(this->mTabGroups[kEditorTabMap]), this);
    this->mWheelZoomEvent->Dereference();
    this->mRevolveCameraEvent->Dereference();
    this->mRotateCameraEvent->Dereference();
    this->mEnableMouseMoveEvent->Dereference();
    this->mDisableMouseMoveEvent->Dereference();
    this->mEdgeScroll->Dereference();
    this->mNewPlayerEvent->Dereference();
    this->mPanelBackground->Dereference();
    for (long i = 0; i < 7; i++) {
        delete this->mTabButtons[i];
        delete this->mTabGroups[i];
    }
    this->mButtonTexture->Dereference();
    delete[] this->mTabButtons;
    delete this->mMiniMap;
    delete this->mPoll;
    delete this->mUndoButton;
    delete this->mRedoButton;
    delete this->mBrushGroup;
    delete this->mFullBackground;
    delete this->mLoadTextLabel;
    delete this->mLoadButton;
    delete this->mTestButton;
    delete this->mSaveButton;
    delete this->mExitButton;
    delete this->mQuickSaveButton;
    delete this->mQuickLoadButton;
    delete this->mCivBuilderButton;
    delete this->mHideUICheckBox;
    delete this->mPlayerComboBox;
    delete this->mHelpLabel;
    this->mZoomInEvent->Dereference();
    this->mZoomOutEvent->Dereference();
    this->mGrabScroll->Dereference();
}

// FUNCTION: EXE 0x59e606
// Adds a unit to the editor selection, showing the cargo panel for a placed carrier and the status of a lone unit
void EEUIFScenarioEditor::SelectUnit(EEUnit* inUnit)
{
    inUnit->Reference();
    this->mSelectedUnits.push_back(inUnit);
    inUnit->mIsEditorSelected = true;
    if (inUnit->mTileNode != NULL &&
        (inUnit->mComplexUnit->mCargoRoom > 0 || inUnit->mComplexUnit->GetNumCargoUnits() > 0)) {
        this->mNumCargoUnits++;
        this->GetUnitScreen()->ShowCargo(true);
    }
    if (this->mSelectedUnits.size() == 1)
        this->GetUnitScreen()->ShowUnitStatus(inUnit);
}

#include "lle/UIFullBackground.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEGraphics.h"
#include "ee/EEMouse.h"
#include "ee/EEGamePreferences.h"
#include "GEWindow.h"
extern RTSRenderObject* gU56534C;

// FUNCTION: EXE 0x59e68a
// Closes the editor form, restoring the game camera mode, the game render list and the full-window mouse bounds
void EEUIFScenarioEditor::Close()
{
    gFreeCamera = false;
    ::gWorld.mCameraControl.SetMode(gGamePreferences.mSettings.mZoomStyle);
    ::gWorld.mCameraControl.SetChanged();
    this->mFullBackground->UnloadBackground();
    gGraphics->PostClearRenderObjects();
    gGraphics->PostPushRenderObject(gU56534C);
    gMouse->SetBounds(GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth(), (float)gGameWindow->GetHeight()));
    gB529065 = false;
    UIForm::Close();
}


#ifndef EE_AOC   // Art of Conquest: Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp
// NO MARK (AoC as a mod): nothing to carry: the scenario editor is the game's own under a mod, laid out as the
//   game lays it out (the owner's rule: no editor layout of an expansion's)
// FUNCTION: EE 0x58e30d
// Prepares the frame: dirties the game view (unless full view) and, on its poll, the mini map, moves the placement ghost,
// updates the current tab group and the edge scroll (unless full view or a control holds the mouse)
long EEUIFScenarioEditor::CopyData()
{
    GERectangle theRectangle = gViewport.GetViewRectangle();
    if (!sEditorTabs[this->mCurrentTab].mFullView) {
        theRectangle.SetRight(theRectangle.GetRight() - 1.0f);
        theRectangle.SetBottom(theRectangle.GetBottom() - 1.0f);
        this->GetManager()->AddDirtyRectangle(theRectangle, this);
    }
    if (this->mPoll->Poll())
        this->mMiniMap->SetDirty(true);
    this->mWasUIHidden = this->mIsUIHidden;
    EEPreviewEditorPlacement(gMouse->mPosition);
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Update();
    if (!sEditorTabs[this->mCurrentTab].mFullView
        && (!this->GetIsMouseCaptured() || sEditorTabs[this->mCurrentTab].mGroup == 1 || sEditorTabs[this->mCurrentTab].mGroup == 2))
        this->mEdgeScroll->Update(gMouse->mPosition);
    return UIForm::CopyData();
}
#endif   // EE_AOC

#include "ee/EESEEditorTab.h"
#include "ee/EEAction.h"
#include "lle/GEBitmap.h"
#include "lle/UIButton.h"
#include "lle/UResourceFile.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EEUIFSEUndo.h"
#include "ee/EEUIFSERedo.h"
#include "lle/GEText.h"
#include "lle/GEViewport.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GERasterizer.h"
#include "lle/UIFullBackground.h"
#include "ee/EmpireEarth.h"
extern GEFont* gU531930;

// FUNCTION: EXE 0x59e80f
// Loads the bottom panel texture (scenpart) and the full-screen tab background (Scenfull)
// NEAR:  at the start makes this bind_only, but LostDebug.h would have to be included before the
// unit's later headers (that reorders its .rdata$r RTTI COMDATs), so it is not applied. The texture manager goes
// through a local: the original loads it before the name temporary.
void EEUIFScenarioEditor::CreateBackground()
{
    GETextureDescription theDescription;
    theDescription.mPixelDepth = 16;
    theDescription.mNumMipLevelsToDrop = 0;
    theDescription.mSurfaceVolatility = 1;
    theDescription.mFrameFormat = 0;
    theDescription.mIs3DRenderable = false;
    theDescription.mIsTransparencyEnabled = false;
    theDescription.mHasAlpha = false;
    theDescription.mCreateMIPMaps = true;
    GERasterizer* theRasterizer = GERasterizer::GetActiveRasterizer();
    GEScreen* theScreen = NULL;
    for (unsigned long i = 0; i < theRasterizer->GetScreenCount(); i++) {
        if (theRasterizer->GetIsScreenActivated(i)) {
            theScreen = theRasterizer->GetScreen(i);
            break;
        }
    }
    GETextureManager* theManager = theScreen->GetTextureManager();
    GETexture* theTexture = theManager->LoadTexture("textures\\scenpart", theDescription);
    theTexture->SetFrame(0);
    theTexture->SetStageAlphaMode(kStageOpTexture, -1);
    theTexture->SetStageColorMode(kStageOpTexture, -1);
    theTexture->SetStageMinFilterMode(0, -1);
    theTexture->SetStageMagFilterMode(0, -1);
    theTexture->SetStageMipFilterMode(kMipFilterNone, -1);
    theTexture->SetStageMipMapBias(-1.0f, -1);
    theTexture->SetStageTextureAddressingMode(kAddressingWrap, -1);
    this->mPanelBackground = new GEBitmap;
    this->mPanelBackground->SetTexture(theTexture, gScreenIndex);
    this->mR1F0 = GERectangle(0.0f, EE_AOC_VALUE(438.0f, 606.0f), EE_AOC_VALUE(799.0f, 1023.0f), EE_AOC_VALUE(599.0f, 767.0f));
    this->mFullBackground = new UIFullBackground("textures\\Scenfull", 4, 3, this, 800, 600);   // DEVIATION: the backdrop sized for the 800 x 600 its 4 x 3 tiles of 200 hold, so it covers the window at every size (was 1024, 768: 0.78 of the window)
}

// SYNTHETIC: EXE 0x59e9de
// (the scalar deleting destructor, emitted with the vtable; slot UIFullBackground+0x0)

// FUNCTION: EXE 0x59e9fb
// Creates the brush group, the undo and redo buttons and the seven tab groups
void EEUIFScenarioEditor::CreatePanels(unsigned long& ioIndex)
{
    UWideString theText;
    GEText* theGEText;
    GE2DPoint theLocation(5.0f, EE_AOC_VALUE(448.0f, 616.0f));
    unsigned long theFirst = ioIndex;   // DEVIATION: the editor's anchors (SetMapAnchors)
    this->mBrushGroup = new EEUIFSEBrushGroup(ioIndex, theLocation, this, gU531930);
    theLocation.SetXY(5.0f, EE_AOC_VALUE(550.0f, 718.0f));
    this->mUndoButton = new EEUIFSEUndo(0, 0, 0, 0, theLocation, 65, 25, this, ioIndex);
    ioIndex++;
    gResource->GetString(IDS_UNDO, theText);
    this->mUndoButton->SetText(theText, gU531930);
    theGEText = this->mUndoButton->GetGEText();
    theGEText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    theGEText->SetIsTransparent(true);
    theLocation.SetXY(75.0f, EE_AOC_VALUE(550.0f, 718.0f));
    this->mRedoButton = new EEUIFSERedo(1, 0, 0, 0, theLocation, 65, 25, this, ioIndex);
    ioIndex++;
    gResource->GetString(IDS_REDO, theText);
    this->mRedoButton->SetText(theText, gU531930);
    theGEText = this->mRedoButton->GetGEText();
    theGEText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    theGEText->SetIsTransparent(true);
    this->mTabGroups.resize(7, static_cast<EEUIFSEMainGroup*>(0));
    this->SetMapAnchors(theFirst, ioIndex, kAnchorLeft | kAnchorBottom);
    for (unsigned long i = 0; i < 7; i++) {
        long theGroup = sEditorTabs[i].mGroup;
        theFirst = ioIndex;
        this->mTabGroups[theGroup] = this->CreateTabGroup(theGroup, ioIndex);
        // DEVIATION: the tabs that work on the map hold their controls to the window's bottom left, the trigger tab
        // to the bottom in the middle; the full-view tabs stay in the middle
        if (!sEditorTabs[i].mFullView)
            this->SetMapAnchors(theFirst, ioIndex, theGroup == kEditorTabTriggers ? kAnchorCenter | kAnchorBottom
                                                                                  : kAnchorLeft | kAnchorBottom);
    }
}

// DEVIATION: not in the original. Gives the form's controls of these indices an anchor (lle/UIAnchor.h, the mapped
// form): where each is held in the window when the window is wider or taller than the 800 x 600 design at the UI
// scale. A control that was given an anchor of its own when it was made keeps it (the unit tab's rotation button,
// bottom right; what lies in the window's own pixels). The editor's anchors: the bottom panel's tab buttons and the
// map tabs' controls bottom left, the unit tab's pane left, the mini map, the tool bar and the rotation button
// bottom right, the trigger tab's controls bottom middle, the full-view tabs' controls in the middle
void EEUIFScenarioEditor::SetMapAnchors(unsigned long inFirst, unsigned long inEnd, unsigned long inAnchor)
{
    for (unsigned long i = inFirst; i < inEnd && i < this->GetControlCount(); i++) {
        UIControl* theControl = this->GetControl(i);
        if (theControl != NULL && theControl->GetMapAnchor() == kAnchorCenter)
            theControl->SetMapAnchor(inAnchor);
    }
}

// DEVIATION: not in the original. Draws the panel texture over a panel's rows of the design from the window's left
// edge to its right edge: the texture's 256 pixel tiles, as the original lays them over the design's 800, laid on
// across a wider window. Held bottom left, as the panels' controls are; the mapping in use is put back
void EEUIFScenarioEditor::DrawPanel(const GERectangle& inPanel)
{
    if (!this->GetIsMapped()) {
        UIForm::DrawBackground(this->mPanelBackground, inPanel, GERectangle(0.0f, 0.0f, 256.0f, 256.0f), inPanel);
        return;
    }
    float theOldScale, theOldX, theOldY, theScale, theX, theY;
    UIAnchor::GetDrawMapping(theOldScale, theOldX, theOldY);
    UIAnchor::BeginMapping(this, kAnchorLeft | kAnchorBottom);
    UIAnchor::GetDrawMapping(theScale, theX, theY);
    GERectangle theWide(0.0f, inPanel.GetTop(), (float)UMFloor((float)gGameWindow->GetWidth() / theScale) + 1.0f,
                        inPanel.GetBottom());
    UIForm::DrawBackground(this->mPanelBackground, theWide, GERectangle(0.0f, 0.0f, 256.0f, 256.0f), theWide);
    UIAnchor::SetDrawMapping(theOldScale, theOldX, theOldY);
}

// ---- 0x19eba9..0x1a0315 (formerly the head of EEUIEOpenCivBuilder.cpp) ----
// The tab and tool bar buttons, the form's remaining members and the quick load/save events (once kept as
// C:\EEX\Empire Earth\Scenario Editor\EEUIEOpenCivBuilder.cpp, EESEEQuickLoad.cpp and EESEEQuickSave.cpp;
// file names inferred: no __FILE__).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/ESChecksum.h"
#include "lle/FSFile.h"
#include "lle/FSBasicFile.h"
#include "lle/FSFileSpec.h"
#include "lle/FSMemoryFile.h"
#include "lle/GE2DPoint.h"
#include "lle/GEColor.h"
#include "lle/GE3DLine.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVertexArray.h"
#include "lle/GEOrientation.h"
#include "lle/GERectangle.h"
#include "lle/GERhombus.h"
#include "lle/GETransformation.h"
#include "lle/GEVector.h"
#include "lle/ISEntity.h"
#include "lle/PIMModule.h"
#include "lle/NEProtocolConfiguration.h"
#include "lle/TSCriticalSection.h"
#include "lle/SEConductor.h"
#include "lle/SEMixer.h"
#include "lle/SESample.h"
#include "lle/TSEvent.h"
#include "lle/TSReadWriteLock.h"
#include "lle/TSThread.h"
#include "lle/TSScheduler.h"
#include "lle/UILayoutUtility.h"
#include "lle/UIEntity.h"
#include "lle/UIControl.h"
#include "lle/UIForm.h"
#include "lle/UIEvent.h"
#include "lle/UMFastMath.h"
#include "lle/URandom.h"
#include "lle/UString.h"
#include "lle/UWideString.h"
#include "lle/GEFont.h"
#include "lle/GEBitmap.h"
#include "lle/GEText.h"
#include "lle/UIButton.h"
#include "lle/UIRadioButton.h"
#include "ee/EmpireEarth.h"
#include "lle/UResourceFile.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EEUIFSERBBrush.h"
#include "ee/EESEEQuickLoad.h"
#include "ee/EESEEQuickSave.h"
#include <algorithm>
#include "lle/UITextLabel.h"
#include "ee/EECivilization.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EEUnit.h"
#include "ee/EESEUnit.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GERasterizer.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFSEMainButton.h"
#include "ee/EEAction.h"
#include "ee/EEUserInterface.h"
#include "ee/EESEAChangeLoadText.h"
#include "ee/EESELoadThread.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"

#include "lle/UIEntityGroup.h"
#include "lle/UISlider.h"
#include "ee/EEUIFSEElevation.h"
#include "lle/GELine.h"
#include "ee/EEUIMiniMap.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"

// The render-list API and object (defined in EERenderObject.cpp)
void EEPostGraphicsAll();
extern RTSRenderObject* gU56534C;

// EEUIEOpenCivBuilder (RTTI 0x445100): the original news 0xc bytes and its ctor initializes only the UIEvent base

// The seven editor tabs, original VA 0x8c46d0, stride 0x20 (provisional names).
// 0x19eba9 reads order/help/normal+pressed cells/flag while constructing the buttons;
// 0x19ef5a dispatches group numbers; 0x19f615 reads full-view and brush flags.
// Fundamental fields keep the original static payload (no point-constructor init chain).
#include "ee/EESEEditorTab.h"
EESEEditorTab sEditorTabs[7] = {
    {0, 0, 0x213a,   0.0f, 50.0f,  32.0f, 50.0f,  1, false, false},
    {1, 1, 0x213b, 128.0f, 50.0f, 160.0f, 50.0f,  2, false, true},
    {2, 2, 0x213c,  64.0f, 50.0f,  96.0f, 50.0f,  3, false, true},
    {3, 3, 0x213d,   0.0f, 82.0f,  32.0f, 82.0f,  6, false, false},
    {4, 4, 0x213e, 192.0f, 50.0f, 224.0f, 50.0f, 14, false, false},
    {5, 5, 0x1b61,  64.0f, 82.0f,  96.0f, 82.0f,  4, true,  false},
    {6, 6, 0x2143, 128.0f, 82.0f, 160.0f, 82.0f,  7, true,  false}
};

// The tool bar buttons (0x4c47b0, right after sEditorTabs; CreateToolbarButtons walks the six of them): the control id, the
// 32x32 destination, the normal and pressed source corners in mButtonTexture, the help string (provisional names)
struct EESEToolbarButton {
    unsigned long mID;
    unsigned long mX;
    unsigned long mY;
    unsigned long mNormalX;
    unsigned long mNormalY;
    unsigned long mPressedX;
    unsigned long mPressedY;
    unsigned long mHelp;
};
EESEToolbarButton sToolbarButtons[6] = {
    {0xc, EE_AOC_VALUE(415, 0x287), EE_AOC_VALUE(567, 0x2e0), 0x80, 0x72, 0xa0, 0x72, 0x2140},
    {0xd, EE_AOC_VALUE(450, 0x2aa), EE_AOC_VALUE(567, 0x2e0), 0x00, 0xc4, 0x20, 0xc4, 0x2141},
    {0xb, EE_AOC_VALUE(485, 0x2cd), EE_AOC_VALUE(567, 0x2e0), 0x40, 0x72, 0x60, 0x72, 0x1b59},
    {0xa, EE_AOC_VALUE(520, 0x2f0), EE_AOC_VALUE(567, 0x2e0), 0x00, 0x72, 0x20, 0x72, 0x1b58},
    {0xe, EE_AOC_VALUE(555, 0x313), EE_AOC_VALUE(567, 0x2e0), 0x40, 0xc4, 0x60, 0xc4, 0x2142},
    {0xf, EE_AOC_VALUE(590, 0x336), EE_AOC_VALUE(567, 0x2e0), 0x80, 0xc4, 0xa0, 0xc4, 0x213f}
};

#include "ee/EESEEditorEvents.h"

#include "lle/UIFullBackground.h"

#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "ee/EERenderObject.h"
#include "ee/EEROTerrain.h"

#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "lle/UIEditBox.h"
#include "lle/UIComboBox.h"
#include "ee/EESEPlayerScreen.h"
extern RTSRenderObject* gU56535C; // the terrain render object (an EEROTerrain newed in Empire Earth.cpp)

#include "lle/GELine.h"
#include "ee/EEUIMiniMap.h"
#include "ee/EEMiniMap.h"
#include "lle/TMPoll.h"
#include "ee/EEAScroll.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEMusicManager.h"
#include "ee/EEScenarioManager.h"
#include "ee/EESEAExitScenario.h"
#include "lle/GEText.h"
#include "ee/EEUIFSEPaint.h"
#include "ee/EEAQuickSaveLoad.h"
#include "ee/EEUIFSEMap.h"
#include "ee/EEUIFSETerrain.h"
#include "lle/UICheckBox.h"
#include "ee/EESETSBaseObject.h"
extern GEFont* gU531930;                    // 0x531930 (Empire Earth.cpp's fonts)
extern GEFont* gU531938;                    // 0x531938
#include "ee/EESETriggerScreen.h"
#include "ee/EESEInstructions.h"
#include "ee/EESEAQuickSaveLoad.h"
#include "lle/UIAnchor.h"
extern unsigned long& gTexturePixelDepth; // 0x5308b4 (Empire Earth.cpp)
extern bool gSightUpdatesEnabled;
extern GEViewport gViewport;

// FUNCTION: EXE 0x59eba9
// Creates the seven tab buttons from sEditorTabs along the bottom and the civilization builder button after them
void EEUIFScenarioEditor::CreateTabButtons(unsigned long& ioIndex)
{
    GERectangle theDestination, theSource;
    float theX;
    GERasterizer* theRasterizer = GERasterizer::GetActiveRasterizer();
    unsigned long i; for (i = 0; i < theRasterizer->GetScreenCount(); i++) {
        if (theRasterizer->GetIsScreenActivated(i)) {
            theRasterizer->GetScreen(i);
            break;
        }
    }
    this->mTabButtons = new EEUIFSEMainButton*[7];
    for (i = 0; i < 7; i++) {
        const EESEEditorTab& theTab = sEditorTabs[i];
        this->mTabButtons[i] = new EEUIFSEMainButton(220 + i, theTab.mFlag, this->mButtonTexture,
            GE2DPoint(theTab.mNormalX, theTab.mNormalY), GE2DPoint(theTab.mPressedX, theTab.mPressedY),
            GE2DPoint((float)theTab.mOrder * 44.0f, EE_AOC_VALUE(567.0f, 735.0f)), this, i, ioIndex, i == 0);
        this->mTabButtons[i]->SetStringTableID(theTab.mHelp);
        ioIndex++;
        this->AddControl(this->mTabButtons[i], 0);
    }
    this->mCurrentEntityGroup = sEditorTabs[0].mFlag;
    this->mCurrentTab = this->mTabButtons[kEditorTabMap]->mTab;
    GEBitmap* theNormal = new GEBitmap;
    GEBitmap* thePressed = new GEBitmap;
    theNormal->SetTexture(this->mButtonTexture, this->GetManager()->GetScreen());
    thePressed->SetTexture(this->mButtonTexture, this->GetManager()->GetScreen());
    theSource = GERectangle(192.0f, 116.0f, 224.0f, 148.0f);
    theX = this->mTabButtons[6]->GetRectangle().GetRight() + 12.0f;
    theDestination.SetTop(EE_AOC_VALUE(567.0f, 735.0f));
    theDestination.SetLeft(theX);
    theDestination.SetBottom(EE_AOC_VALUE(567.0f, 735.0f) + 32.0f - 1.0f);
    theDestination.SetRight(theX + 32.0f - 1.0f);
    theNormal->ComputeStretchedCoordsAndScale(theDestination, theDestination, theSource, this->GetManager()->GetScreen());
    theSource = GERectangle(224.0f, 116.0f, 256.0f, 148.0f);
    thePressed->ComputeStretchedCoordsAndScale(theDestination, theDestination, theSource, this->GetManager()->GetScreen());
    this->mCivBuilderButton = new UIButton(17, theNormal, NULL, thePressed, theDestination, this, ioIndex, 0);
    theNormal->Dereference();
    thePressed->Dereference();
    this->mCivBuilderButton->SetStringTableID(IDS_CIVILIZATION_BUILDER_TOOL);
    UIEvent* theEvent = new EEUIEOpenCivBuilder;
    this->mCivBuilderButton->SetTriggerEvent(kControlTriggerButtonUp, theEvent);
    theEvent->Dereference();
    this->AddControl(this->mCivBuilderButton, 0);
    ioIndex++;
}

// FUNCTION: EXE 0x59ef15
// Opens the civilization builder on the scenario's custom civilization
long EEUIEOpenCivBuilder::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    return gUserInterface->OpenCivilizationBuilder(&static_cast<EEUIFScenarioEditor*>(inForm)->mC1A0, true);
}

// FUNCTION: EXE 0x59ef2f
// Destroys and frees the open-civilization-builder event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x59ef5a
// Creates the panel group of a tab (map, elevation, terrain, units, triggers, players, instructions); NULL otherwise
EEUIFSEMainGroup* EEUIFScenarioEditor::CreateTabGroup(long inGroup, unsigned long& ioIndex)
{
    switch (inGroup) {
    case kEditorTabMap:
        return new EEUIFSEMap(ioIndex, this, gU531930);
    case kEditorTabElevation:
        return new EEUIFSEElevation(this->mEdgeScroll, this->mBrushGroup, ioIndex, this, gU531930);
    case kEditorTabTerrain:
        return new EEUIFSETerrain(this->mEdgeScroll, this->mBrushGroup, ioIndex, this, gU531930);
    case kEditorTabUnits:
        return new EESEUnit(ioIndex, this, gU531938, this->mPlayerComboBox);
    case kEditorTabTriggers:
        return new EESETriggerScreen(ioIndex, this, gU531938);
    case kEditorTabPlayers:
        return new EESEPlayerScreen(ioIndex, this, gU531938, this->mPlayerComboBox);
    case kEditorTabInstructions:
        return new EESEInstructions(ioIndex, this, gU531938);
    }
    return NULL;
}

// FUNCTION: EXE 0x59f0b1
// Creates the six tool bar buttons from sToolbarButtons (quick load, quick save, save, load, test, exit) and their
// events; the two quick buttons share one quick save/load action
void EEUIFScenarioEditor::CreateToolbarButtons(unsigned long& ioIndex)
{
    GERectangle theDestination;
    GERectangle theSource;
    unsigned long theScreen = this->GetManager()->GetScreen();
    EESEAQuickSaveLoad* theQuickSaveLoad = new EESEAQuickSaveLoad(gScenarioExtension);
    for (long i = 0; i < 6; i++) {
        const EESEToolbarButton& theButton = sToolbarButtons[i];
        GEBitmap* theNormal = new GEBitmap;
        GEBitmap* thePressed = new GEBitmap;
        theNormal->SetTexture(this->mButtonTexture, theScreen);
        thePressed->SetTexture(this->mButtonTexture, theScreen);
        theDestination.SetLeft((float)theButton.mX);
        theDestination.SetRight((float)(theButton.mX + 31));
        theDestination.SetTop((float)theButton.mY);
        theDestination.SetBottom((float)(theButton.mY + 31));
        theSource.SetLeft((float)theButton.mNormalX);
        theSource.SetRight((float)(theButton.mNormalX + 32));
        theSource.SetTop((float)theButton.mNormalY);
        theSource.SetBottom((float)(theButton.mNormalY + 32));
        theNormal->ComputeStretchedCoordsAndScale(theDestination, theDestination, theSource, theScreen);
        theSource.SetLeft((float)theButton.mPressedX);
        theSource.SetRight((float)(theButton.mPressedX + 32));
        theSource.SetTop((float)theButton.mPressedY);
        theSource.SetBottom((float)(theButton.mPressedY + 32));
        thePressed->ComputeStretchedCoordsAndScale(theDestination, theDestination, theSource, theScreen);
        UIButton* theControl = new UIButton(theButton.mID, theNormal, NULL, thePressed,
                                            GERectangle(GE2DPoint(theDestination.GetLeft(), theDestination.GetTop()),
                                                        32.0f, 32.0f),
                                            this, ioIndex, 0);
        theControl->SetStringTableID(theButton.mHelp);
        ioIndex++;
        this->AddControl(theControl, 0);
        UIEvent* theEvent;
        switch (theButton.mID) {
        case kToolbarButtonLoad:
            theEvent = new EESEELoadScenario;
            this->mLoadButton = theControl;
            break;
        case kToolbarButtonSave:
            theEvent = new EESEESaveScenario;
            this->mSaveButton = theControl;
            break;
        case kToolbarButtonQuickLoad:
            this->mQuickLoadButton = theControl;
            theEvent = new EESEEQuickLoad(theQuickSaveLoad);
            break;
        case kToolbarButtonQuickSave:
            theEvent = new EESEEQuickSave(theQuickSaveLoad);
            this->mQuickSaveButton = theControl;
            break;
        case kToolbarButtonTest:
            theEvent = new EESEETestScenario;
            this->mTestButton = theControl;
            break;
        case kToolbarButtonExit:
            theEvent = new EESEEExitScenario;
            this->mExitButton = theControl;
            break;
        default:
            theEvent = NULL;
            break;
        }
        theControl->SetTriggerEvent(kControlTriggerButtonUp, theEvent);
        theEvent->Dereference();
        theNormal->Dereference();
        thePressed->Dereference();
    }
    theQuickSaveLoad->Dereference();
}

// FUNCTION: EXE 0x59f4df
// Destroys and frees the quick save/load action (scalar deleting destructor, emitted with its vtable)

// DEVIATION: not in the original. Returns the game view's rectangle in the editor: the whole window, on every tab
// (the owner's ruling, 2026-11-24). The original shrinks the view to the part the tab's panels leave free: 800 x 438
// above the bottom panel, from 225 across on the unit tab, 800 x 279 on the trigger tab. Here the panels are drawn
// over the view instead, so the view does not change size with the tab
GERectangle EEUIFScenarioEditor::GetWindowViewRectangle() const
{
    return GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth(), (float)gGameWindow->GetHeight());
}

// FUNCTION: EXE 0x59f501
// Draws the full-view background or the bottom panel, then the current tab group; returns the full view's result
EE_OVERRIDABLE(presentation)
long EEUIFScenarioEditor::DrawBackground(const GERectangle& inRectangle)
{
    GERectangle theClip;
    long theResult = 0;
    // DEVIATION: the form is a mapped form, drawn whole at every frame (inRectangle is the window): the bottom panel
    // runs across the window (DrawPanel) and the tab group's own drawing is the design's, held bottom left as its
    // controls are (the unit tab's pane; the trigger tab draws its panel with DrawPanel), over the game view
    GERectangle theDesign(0.0f, 0.0f, EE_AOC_VALUE(799.0f, 1023.0f), EE_AOC_VALUE(599.0f, 767.0f));
    if (sEditorTabs[this->mCurrentTab].mFullView) {
        theResult = this->mFullBackground->DrawBackground(inRectangle);
    } else {
        // DEVIATION: the mods' band: the bottom panel grows up by the current tab's (GetPanelRectangle)
        const GERectangle thePanel = this->GetPanelRectangle();
        if (theDesign.And(thePanel, theClip))
            this->DrawPanel(thePanel);
    }
    UIAnchor::BeginMapping(this, kAnchorLeft | kAnchorBottom);
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Draw(theDesign);
    UIAnchor::EndMapping();
    return theResult;
}

// FUNCTION: EXE 0x59f5b3
// Draws the form's polygons (no editor additions)
long EEUIFScenarioEditor::DrawPolygons()
{
    return UIForm::DrawPolygons();
}

// FUNCTION: EXE 0x59f5b9
// Leaves the current tab: hides the brush highlight, leaves its group (unless switching), disables its controls
void EEUIFScenarioEditor::LeaveTab()
{
    this->mBrushGroup->mIsHighlightShown = false;
    if (!this->mIsSwitching)
        this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Leave();
    if (this->mIsEntityGroupEnabled) {
        this->mIsEntityGroupEnabled = false;
        this->GetEntityGroup(this->mCurrentEntityGroup)->Disable();
    }
}

// FUNCTION: EXE 0x59f615
// Switches to a tab: enters or leaves full view as needed, enables its controls, enters and loads its group
void EEUIFScenarioEditor::SelectTab(unsigned char inFlag, long inTab)
{
    if (sEditorTabs[this->mCurrentTab].mFullView && !sEditorTabs[inTab].mFullView)
        this->LeaveFullView();
    else if (!sEditorTabs[this->mCurrentTab].mFullView && sEditorTabs[inTab].mFullView)
        this->EnterFullView();
    this->LeaveTab();
    this->mCurrentTab = inTab;
    // DEVIATION: the player combo box is the unit tab's and the player tab's: it is held as the tab's controls are
    // (the unit tab's pane top left, EESEUnit::LayOutPane)
    this->mPlayerComboBox->SetMapAnchor(sEditorTabs[inTab].mFullView ? kAnchorCenter
                                        : inTab == kEditorTabUnits ? kAnchorLeft | kAnchorTop : kAnchorLeft | kAnchorBottom);
    this->GetEntityGroup(inFlag)->Enable();
    this->mIsEntityGroupEnabled = true;
    this->mCurrentEntityGroup = inFlag;
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Enter();
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Load();
    if (sEditorTabs[this->mCurrentTab].mBrush)
        this->mBrushGroup->mIsHighlightShown = true;
}

// FUNCTION: EXE 0x59f6e9
// Leaves the editor through the load thread, to test the scenario or to quit, back on the map tab; suspends the form
void EEUIFScenarioEditor::ExitEditor(bool inTestScenario)
{
    this->mTabButtons[kEditorTabMap]->CheckDirect();
    this->mIsSwitching = true;
    if (inTestScenario) {
        gWorld.RebuildActiveUnits();
        if (gUIManager->mInScenarioEditor == true)
            this->mLoadThread->Post404();
        else
            this->mLoadThread->Post405();
    } else
        this->mLoadThread->Post401();
    this->mLoadThread = NULL;
    this->mIsSwitching = false;
    this->mIsSuspended = true;
}

// FUNCTION: EXE 0x59f757
// Resumes the editor after a load and reloads the current tab group
void EEUIFScenarioEditor::ResumeCurrentGroup()
{
    this->mIsSuspended = false;
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Load();
}

// FUNCTION: EXE 0x59f77b
// Suspends the editor and passes an event to the load thread, which posts it to the user interface
void EEUIFScenarioEditor::PostLoadEvent(UReferenceCounter* inObject)
{
    this->mIsSuspended = true;
    this->mLoadThread->Post40B(inObject);
}

// DEVIATION: a native module may choose the initial view without changing the editor's fog rules.
long EEEditorOpeningMode();

// FUNCTION: EXE 0x59f794
// Opens the editor: editor camera, backgrounds, paused music and ambient sound, editor game view and mini map,
// enters the current tab; posts the exit action if a save asked to exit afterwards
EE_OVERRIDABLE(simulation)
void EEUIFScenarioEditor::Open()
{
    GETransformation theTransformation;
    GETextureDescription theDescription;
    theDescription.mPixelDepth = gTexturePixelDepth;
    theDescription.mNumMipLevelsToDrop = 0;
    theDescription.mSurfaceVolatility = 1;
    theDescription.mFrameFormat = 0;
    theDescription.mIs3DRenderable = false;
    theDescription.mIsTransparencyEnabled = false;
    theDescription.mHasAlpha = true;
    theDescription.mCreateMIPMaps = true;
    this->mIsSwitching = true;
    this->mIsSuspended = false;
    gWorld.mCameraControl.SetMode(EEEditorOpeningMode());
    gWorld.RefreshUnits();
    gSightUpdatesEnabled = false;
    theTransformation.SetOrientationYPR(0.7853981852531433f, -0.6108652353286743f, 0.0f);
    gWorld.mCameraControl.SetOffsetTurn(theTransformation, false);
    gWorld.mCameraControl.SetChanged();
    if (this->mLoadThread == NULL) this->mLoadThread = new EESELoadThread(this, 0);
    this->mFullBackground->LoadBackground(theDescription);
    if (sEditorTabs[this->mCurrentTab].mFullView) this->EnterFullView();
    else this->LeaveFullView();
    gGraphics->PostFadeIn(0);
    this->GetPlayerScreen()->Refresh();
    gMusicManager->Pause();
    gAmbientSoundManager.StopSounds();
    gAmbientSoundManager.Pause();
    this->mEdgeScroll->mEdges = GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth() - 1.0f,
                                (float)gGameWindow->GetHeight() - 1.0f);
    gFreeCamera = true;
    gB529065 = true;
    this->mR1E0 = gViewport.GetViewRectangle();
    EESetGameViewRectangle(this->GetWindowViewRectangle());   // DEVIATION: the whole window (was 800 x 438)
    gB529066 = false;
    gCameraFollowing = false;
    gB529068 = false;
    if (gMiniMap != NULL) gMiniMap->RefreshView();
    EEUIMiniMap::Update(gMiniMap);
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Enter();
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Load();
    gWorld.mScenarioManager->mIsMovingCamera = false;
    gMiniMap->Redraw();
    UIForm::Open();
    this->mHelpLabel->SetDisplayMode(kDisplayModeHidden);
    this->SetHelpTextLabel(this->mHelpLabel);
    this->mIsSwitching = false;
    if (this->mExitAfterSave != true)
        return;
    EESEAExitScenario* theAction = new EESEAExitScenario;
    gUserInterface->PostAction(theAction);
    theAction->Dereference();
    this->mExitAfterSave = false;
}

// FUNCTION: EXE 0x59fa3b
// Suspends the editor and passes a loaded object to the load thread to show
void EEUIFScenarioEditor::PostShowLoadedObject(UReferenceCounter* inObject)
{
    this->mIsSuspended = true;
    this->mLoadThread->Post40C(inObject);
}

// FUNCTION: EXE 0x59fa54
// Deselects every selected unit and hides the cargo panel and the unit status
void EEUIFScenarioEditor::ClearSelection()
{
    while (this->mSelectedUnits.size() != 0) {
        EEUnit* theUnit = this->mSelectedUnits.back();
        theUnit->mIsEditorSelected = false;
        theUnit->Dereference();
        this->mSelectedUnits.pop_back();
    }
    this->mNumCargoUnits = 0;
    this->GetUnitScreen()->ShowCargo(false);
    this->GetUnitScreen()->ShowUnitStatus(NULL);
}

// FUNCTION: EXE 0x59fab9
// Removes the first unit from the editor selection, updating the cargo panel and the unit status
void EEUIFScenarioEditor::DeselectFirstUnit()
{
    if (this->mSelectedUnits.size() == 0)
        return;
    EEUnit* theUnit = this->mSelectedUnits.front();
    theUnit->mIsEditorSelected = false;
    this->mSelectedUnits.erase(this->mSelectedUnits.begin());
    if (theUnit->mTileNode != NULL &&
        (theUnit->mComplexUnit->mCargoRoom > 0 || theUnit->mComplexUnit->GetNumCargoUnits() > 0)) {
        this->mNumCargoUnits--;
        if (this->mNumCargoUnits == 0)
            this->GetUnitScreen()->ShowCargo(false);
    }
    theUnit->Dereference();
    this->GetUnitScreen()->ShowUnitStatus(this->GetFirstSelectedUnit());
}


// FUNCTION: EXE 0x59fb84
// Removes a unit from the editor selection, updating the cargo panel, and the unit status if it was first
void EEUIFScenarioEditor::DeselectUnit(EEUnit* inUnit)
{
    bool theFirst = false;
    std::vector<EEUnit*>::iterator theFound;
    theFound = std::find(this->mSelectedUnits.begin(), this->mSelectedUnits.end(), inUnit);
    if (theFound == this->mSelectedUnits.end())
        return;
    EEUnit* theUnit = *theFound;
    theUnit->mIsEditorSelected = false;
    if (theUnit == this->mSelectedUnits[0])
        theFirst = true;
    if (theUnit->GetTileNode() != NULL &&
        (theUnit->GetComplexUnit()->mCargoRoom > 0 || theUnit->GetComplexUnit()->GetNumCargoUnits() > 0)) {
        this->mNumCargoUnits--;
        if (this->mNumCargoUnits == 0)
            this->GetUnitScreen()->ShowCargo(false);
    }
    this->mSelectedUnits.erase(theFound);
    theUnit->Dereference();
    if (theFirst == true)
        this->GetUnitScreen()->ShowUnitStatus(this->GetFirstSelectedUnit());
}


// FUNCTION: EXE 0x59fc97
// Makes the current tab group store its settings
void EEUIFScenarioEditor::RefreshCurrentGroup()
{
    this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Store();
}

// FUNCTION: EXE 0x59fcb4
// Sets the editor's game view rectangle and disables the current tab group while the UI is hidden
void EEUIFScenarioEditor::SetGameView(const GERectangle& inRectangle, bool inIsUIHidden)
{
    EESetGameViewRectangle(this->GetWindowViewRectangle());   // DEVIATION: the whole window (was inRectangle)
    this->mIsUIHidden = inIsUIHidden;
    if (inIsUIHidden == true)
        this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Disable();
    else
        this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->Enable();
}

// FUNCTION: EXE 0x59fd09
// Shows the given loading text in the top label, or hides the label for an empty text
void EEUIFScenarioEditor::SetLoadText(const UWideString& inText)
{
    if (inText.GetLength() > 0) {
        this->mLoadTextLabel->SetDisplayMode(kDisplayModeShown);
        this->mLoadTextLabel->SetText(inText);
    } else
        this->mLoadTextLabel->SetDisplayMode(kDisplayModeHidden);
}


// FUNCTION: EXE 0x59fd43
// Enters full view: resets the game render list to its base object, hides the mini map and redraws all controls
void EEUIFScenarioEditor::EnterFullView()
{
    gGraphics->PostClearRenderObjects();
    gGraphics->PostPushRenderObject(gU56534C);
    this->mMiniMap->SetDisplayMode(kDisplayModeHidden);
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
}

// FUNCTION: EXE 0x59fd91
// Leaves full view: restores the full game render list, shows the mini map and redraws all controls
void EEUIFScenarioEditor::LeaveFullView()
{
    EEPostGraphicsAll();
    this->mMiniMap->SetDisplayMode(kDisplayModeShown);
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
}

// FUNCTION: EXE 0x59fdc8
// Handles the editor keys (; quick save, / quick load, T / Shift+T grid mode, 1-8 and Alt+1-8 pick a player),
// else the tab group's and the form's keys; nothing while suspended
long EEUIFScenarioEditor::UpdateKeyboard()
{
    FSFileSpec theUnusedFile;
    UString theUnusedString;
    bool theHandled = false;
    if (this->mIsSuspended)
        return 0;
    if (!this->GetIsKeyboardCaptured()) {
        ISEntity* theKey;
        gISKeyboard->GetEntity(kKeySemicolon, theKey);
        if (theKey->JustPressed()) {
            UIControl* theControl = this->GetControlById(13);
            if (theControl != NULL) theControl->FireTriggerEvent(kControlTriggerButtonUp);
            theHandled = true;
        }
        gISKeyboard->GetEntity(kKeySlash, theKey);
        if (theKey->JustPressed()) {
            UIControl* theControl = this->GetControlById(12);
            if (theControl != NULL) theControl->FireTriggerEvent(kControlTriggerButtonUp);
            theHandled = true;
        }
        gISKeyboard->GetEntity(kKeyT, theKey);
        if (theKey->JustPressed()) {
            gISKeyboard->GetEntity(kKeyShift, theKey);
            if (theKey->GetValue() != 0)
                static_cast<EEROTerrain*>(gU56535C)->StepGridMode(true);
            else
                static_cast<EEROTerrain*>(gU56535C)->StepGridMode(false);
            theHandled = true;
        }
        if (this->mPlayerComboBox->GetDisplayMode() == kDisplayModeShown) {
            EESEPlayerScreen* thePlayers = static_cast<EESEPlayerScreen*>(this->mTabGroups[kEditorTabPlayers]);
            ISEntity* theModifier;
            unsigned long thePlayer = 0;
            gISKeyboard->GetEntity(kKeyAlt, theModifier);
            gISKeyboard->GetEntity(kKey1, theKey);
            if (theKey->JustPressed()) thePlayer = 1;
            gISKeyboard->GetEntity(kKey2, theKey);
            if (theKey->JustPressed()) thePlayer = 2;
            gISKeyboard->GetEntity(kKey3, theKey);
            if (theKey->JustPressed()) thePlayer = 3;
            gISKeyboard->GetEntity(kKey4, theKey);
            if (theKey->JustPressed()) thePlayer = 4;
            gISKeyboard->GetEntity(kKey5, theKey);
            if (theKey->JustPressed()) thePlayer = 5;
            gISKeyboard->GetEntity(kKey6, theKey);
            if (theKey->JustPressed()) thePlayer = 6;
            gISKeyboard->GetEntity(kKey7, theKey);
            if (theKey->JustPressed()) thePlayer = 7;
            gISKeyboard->GetEntity(kKey8, theKey);
            if (theKey->JustPressed()) thePlayer = 8;
            if (thePlayer > 0) {
                if (theModifier->GetValue() != 0) thePlayer += 8;
                if (thePlayer <= thePlayers->GetPlayerCount())
                    this->mPlayerComboBox->SetCurrentSelection(thePlayer - 1);
                theHandled = true;
            }
        }
    }
    if (!theHandled) {
        if (!this->GetIsKeyboardCaptured())
            this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->UpdateKeys();
        return UIForm::UpdateKeyboard();
    }
    return 0;
}

// DEVIATION: not in the original. Returns whether a point of the window is over one of the editor's panels or their
// controls and not over the game view behind them: a mapped control under the mouse, a full-view tab, the bottom
// panel, the unit tab's list panel or the trigger tab's panel (the parts of the 800 x 600 design the original's game
// view stopped at; lle/UIAnchor.h)
bool EEUIFScenarioEditor::GetIsOverPanel(const GE2DPoint& inLocation) const
{
    if (sEditorTabs[this->mCurrentTab].mFullView)
        return true;
    if (this->GetMouseOverControl() != NULL && this->GetMouseOverControl()->GetMapAnchor() != kAnchorNone)
        return true;
    // the panels are held bottom left; the bottom panel and the trigger tab's run across the window (DrawPanel)
    GE2DPoint thePoint = UIAnchor::MapToDesign(this, kAnchorLeft | kAnchorBottom, inLocation);
    // (the mods' band is the panel's: GetPanelRectangle)
    if (thePoint.GetY() >= this->GetPanelRectangle().GetTop() && thePoint.GetY() <= this->mR1F0.GetBottom())
        return true;
    if (this->mCurrentTab == kEditorTabUnits)   // the unit tab's pane: from the window's top down to the bottom panel
        return thePoint.GetX() <= 224.0f;
    if (this->mCurrentTab == kEditorTabTriggers)
        return thePoint.GetY() >= EE_AOC_VALUE(280.0f, 448.0f) && thePoint.GetY() <= EE_AOC_VALUE(438.0f, 606.0f);
    return false;
}

// FUNCTION: EXE 0x5a0083
// Passes the mouse to the current tab group unless a control captured it; does nothing while suspended
long EEUIFScenarioEditor::UpdateMouse()
{
    long theResult = 0;
    if (!this->mIsSuspended) {
        // DEVIATION: the game view is the whole window, so "the mouse is in the view" no longer says it is off the
        // panels: over a panel or one of its controls the tab group is given a point outside the view, which is what
        // it was given there when the view ended at the panels
        if (!this->GetIsMouseCaptured())
            this->mTabGroups[sEditorTabs[this->mCurrentTab].mGroup]->MouseMove(
                this->GetIsOverPanel(this->GetMouseLocation()) ? GE2DPoint(-1.0f, -1.0f) : this->GetMouseLocation());
        theResult = UIForm::UpdateMouse();
    }
    return theResult;
}

// FUNCTION: EXE 0x5a00c6
// Creates the quick save/load action (EEAQuickSaveLoad's inline ctor, out of line after its first user
// CreateToolbarButtons)

// FUNCTION: EXE 0x5a0102
// Destroys the quick save/load action (EEAQuickSaveLoad's inline dtor, out of line: EESEAQuickSaveLoad's ??_G
// 0x19f4df and its own ??_G call it)

// FUNCTION: EXE 0x5a013e
// Destroys and frees the base quick save/load action (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x5a015a
// Creates the hide-UI check box event (EESEEHideUI ctor)

// FUNCTION: EXE 0x5a0196
// Destroys and frees the hide-UI check box event (scalar deleting destructor, emitted with its vtable)

// FUNCTION: EXE 0x5a01c1
// Creates the quick load button event, referencing the shared quick save/load action
EESEEQuickLoad::EESEEQuickLoad(UReferenceCounter* inOwner) : mOwner(inOwner)
{
    inOwner->Reference();
}

// SYNTHETIC: EXE 0x5a01e1
// (the scalar deleting destructor, emitted with the vtable; slot EESEEQuickLoad+0x0, stores EESEEQuickLoad vtable)
// the dtor was inline (expanded into ??_G); out of line here: it is the class's key function, and the Itanium ABI
// (Linux, macOS) emits the vtable with it
EESEEQuickLoad::~EESEEQuickLoad()
{
    this->mOwner->Dereference();
}

// FUNCTION: EXE 0x5a0215
// Creates the quick save button event, referencing the shared quick save/load action
EESEEQuickSave::EESEEQuickSave(EEAQuickSaveLoad* inOwner) : mOwner(inOwner)
{
    inOwner->Reference();
}

// SYNTHETIC: EXE 0x5a0235
// (the scalar deleting destructor, emitted with the vtable; slot EESEEQuickSave+0x0, stores EESEEQuickSave vtable)
// likewise inline (expanded into ??_G)
EESEEQuickSave::~EESEEQuickSave()
{
    this->mOwner->Dereference();
}

// FUNCTION: EXE 0x5a0269
// Destroys and frees the load scenario button event
// (scalar deleting destructor, emitted with its vtable: CreateToolbarButtons news it)

// FUNCTION: EXE 0x5a0294
// Destroys and frees the save scenario button event
// (scalar deleting destructor, emitted with its vtable: CreateToolbarButtons news it)

// FUNCTION: EXE 0x5a02bf
// Destroys and frees the test scenario button event
// (scalar deleting destructor, emitted with its vtable: CreateToolbarButtons news it)

// FUNCTION: EXE 0x5a02ea
// Destroys and frees the exit editor button event
// (scalar deleting destructor, emitted with its vtable: CreateToolbarButtons news it)

// ICF-FOLDED: EXE 0x4e123d
// (no address of its own: folded into the shared `ret` body of EEE2DMarchingIcons::PrepareQueue)
void EEUIFScenarioEditor::FnE123D()
{
}

// ---- DEVIATION: not in the original. The mods' means on the scenario editor (EEUIFScenarioEditor.h: the band, a mod's
// controls and names, places beside a control, keys and control events; ee/EEModEvents.h, the editor events)

#include <string.h>
#include "platform/PlatString.h"
#include "ee/EEUIFSEESElevation.h"
#include "ee/EEUIFileComboBox.h"
#include "ee/EEUIFSEUndo.h"
#include "ee/EEUIFSERedo.h"
#include "lle/UIBitmap.h"

long EEUIFScenarioEditor::sModMoment = kSEModMomentNone;

// The tabs' words, by kEditorTab* (the three without the bottom panel have none: they take no mod controls)
static const char* const kSETabWords[kEditorBandTabCount] = {"map", "elevation", "terrain", "units"};

// The editor's own controls a mod may name, by role (the names mods use, not the members': a member renamed changes
// the line, never the name). The unit tab's are its own (EESEUnit::GetRoleControl: its classes are its unit's)
struct EESERoleControl {
    const char* mName;
    UIControl* (*mFind)(const EEUIFScenarioEditor* inEditor);
};

static EEUIFSEMap* EESEMapTab(const EEUIFScenarioEditor* inEditor)
{
    return static_cast<EEUIFSEMap*>(inEditor->mTabGroups[kEditorTabMap]);
}

static EEUIFSEElevation* EESEElevationTab(const EEUIFScenarioEditor* inEditor)
{
    return static_cast<EEUIFSEElevation*>(inEditor->mTabGroups[kEditorTabElevation]);
}

static EEUIFSETerrain* EESETerrainTab(const EEUIFScenarioEditor* inEditor)
{
    return static_cast<EEUIFSETerrain*>(inEditor->mTabGroups[kEditorTabTerrain]);
}

#define EESE_ROLE(name, expression) \
    {name, [](const EEUIFScenarioEditor* inEditor) -> UIControl* { return expression; }}

static const EESERoleControl kSERoleControls[] = {
    EESE_ROLE("editor.mini_map", inEditor->mMiniMap),
    EESE_ROLE("editor.player_list", inEditor->mPlayerComboBox),
    EESE_ROLE("editor.undo_button", inEditor->mUndoButton),
    EESE_ROLE("editor.redo_button", inEditor->mRedoButton),
    EESE_ROLE("editor.load_button", inEditor->mLoadButton),
    EESE_ROLE("editor.test_button", inEditor->mTestButton),
    EESE_ROLE("editor.save_button", inEditor->mSaveButton),
    EESE_ROLE("editor.exit_button", inEditor->mExitButton),
    EESE_ROLE("editor.quick_save_button", inEditor->mQuickSaveButton),
    EESE_ROLE("editor.quick_load_button", inEditor->mQuickLoadButton),
    EESE_ROLE("editor.civ_builder_button", inEditor->mCivBuilderButton),
    EESE_ROLE("editor.map_tab", inEditor->mTabButtons[kEditorTabMap]),
    EESE_ROLE("editor.elevation_tab", inEditor->mTabButtons[kEditorTabElevation]),
    EESE_ROLE("editor.terrain_tab", inEditor->mTabButtons[kEditorTabTerrain]),
    EESE_ROLE("editor.units_tab", inEditor->mTabButtons[kEditorTabUnits]),
    EESE_ROLE("editor.triggers_tab", inEditor->mTabButtons[kEditorTabTriggers]),
    EESE_ROLE("editor.players_tab", inEditor->mTabButtons[kEditorTabPlayers]),
    EESE_ROLE("editor.instructions_tab", inEditor->mTabButtons[kEditorTabInstructions]),
    EESE_ROLE("map.create_map_button", EESEMapTab(inEditor)->mCreateMap),
    EESE_ROLE("map.blank_map", EESEMapTab(inEditor)->mMap[0]),
    EESE_ROLE("map.random_map", EESEMapTab(inEditor)->mMap[1]),
    EESE_ROLE("map.seeded_map", EESEMapTab(inEditor)->mMap[2]),
    EESE_ROLE("map.width", EESEMapTab(inEditor)->mWidth),
    EESE_ROLE("map.width_label", EESEMapTab(inEditor)->mWidthLabel),
    EESE_ROLE("map.height", EESEMapTab(inEditor)->mHeight),
    EESE_ROLE("map.height_label", EESEMapTab(inEditor)->mHeightLabel),
    EESE_ROLE("map.default_terrain", EESEMapTab(inEditor)->mDefaultTerrain),
    EESE_ROLE("map.default_terrain_label", EESEMapTab(inEditor)->mDefaultTerrainLabel),
    EESE_ROLE("map.map_size", EESEMapTab(inEditor)->mRandomMapSize),
    EESE_ROLE("map.map_size_label", EESEMapTab(inEditor)->mRandomMapSizeLabel),
    EESE_ROLE("map.map_style", EESEMapTab(inEditor)->mMapStyle),
    EESE_ROLE("map.map_style_label", EESEMapTab(inEditor)->mMapStyleLabel),
    EESE_ROLE("map.seed", EESEMapTab(inEditor)->mSeedEditBox),
    EESE_ROLE("map.seed_label", EESEMapTab(inEditor)->mSeedLabel),
    EESE_ROLE("map.elevation_file", EESEMapTab(inEditor)->mElevationFile),
    EESE_ROLE("map.elevation_file_label", EESEMapTab(inEditor)->mElevationFileLabel),
    EESE_ROLE("map.land_height", EESEMapTab(inEditor)->mLandHeight),
    EESE_ROLE("map.land_height_label", EESEMapTab(inEditor)->mLandHeightLabel),
    EESE_ROLE("map.water_cutoff", EESEMapTab(inEditor)->mWaterCutoff),
    EESE_ROLE("map.water_cutoff_label", EESEMapTab(inEditor)->mWaterCutoffLabel),
    EESE_ROLE("map.land_cutoff", EESEMapTab(inEditor)->mLandCutoff),
    EESE_ROLE("map.land_cutoff_label", EESEMapTab(inEditor)->mLandCutoffLabel),
    EESE_ROLE("map.water_depth", EESEMapTab(inEditor)->mWaterDepth),
    EESE_ROLE("map.water_depth_label", EESEMapTab(inEditor)->mWaterDepthLabel),
    EESE_ROLE("elevation.raise_button", EESEElevationTab(inEditor)->mRaiseButton),
    EESE_ROLE("elevation.lower_button", EESEElevationTab(inEditor)->mLowerButton),
    EESE_ROLE("elevation.level_button", EESEElevationTab(inEditor)->mLevelButton),
    EESE_ROLE("elevation.elevation_title", EESEElevationTab(inEditor)->mElevationTitle),
    EESE_ROLE("elevation.strength_title", EESEElevationTab(inEditor)->mStrengthTitle),
    EESE_ROLE("elevation.strength_label", EESEElevationTab(inEditor)->mStrengthLabel),
    EESE_ROLE("elevation.elevation_slider", EESEElevationTab(inEditor)->mElevationSlider),
    EESE_ROLE("elevation.strength_slider", EESEElevationTab(inEditor)->mStrengthSlider),
    EESE_ROLE("terrain.terrain_button", EESETerrainTab(inEditor)->mTerrainButton),
    EESE_ROLE("terrain.mountains_button", EESETerrainTab(inEditor)->mMountainsButton),
    EESE_ROLE("terrain.type_list", EESETerrainTab(inEditor)->mTerrainType),
    EESE_ROLE("terrain.type_label", EESETerrainTab(inEditor)->mTerrainTypeLabel),
    EESE_ROLE("terrain.color_list", EESETerrainTab(inEditor)->mTerrainColorType),
    EESE_ROLE("terrain.color_label", EESETerrainTab(inEditor)->mTerrainColorTypeLabel),
    EESE_ROLE("terrain.bitmap", EESETerrainTab(inEditor)->mBitmap),
};

#undef EESE_ROLE

UIControl* EEUIFScenarioEditor::GetRoleControl(const char* inName, bool* outMovesBottom) const
{
    if (outMovesBottom != NULL)
        *outMovesBottom = false;
    if (inName == NULL)
        return NULL;
    if (strncmp(inName, "units.", 6) == 0)
        return this->GetUnitScreen() != NULL ? this->GetUnitScreen()->GetRoleControl(inName + 6, outMovesBottom)
                                             : NULL;
    for (size_t i = 0; i < sizeof(kSERoleControls) / sizeof(kSERoleControls[0]); i++)
        if (strcmp(inName, kSERoleControls[i].mName) == 0) {
            // (the tab groups exist from the constructor's CreatePanels on: before it there is no editor to ask)
            if (strncmp(inName, "editor.", 7) != 0 && this->mTabGroups.size() < (size_t)kEditorTabCount)
                return NULL;
            return kSERoleControls[i].mFind(this);
        }
    return NULL;
}

bool EEUIFScenarioEditor::GetIsRoleName(const char* inName)
{
    if (inName == NULL)
        return false;
    if (strncmp(inName, "units.", 6) == 0)
        return EESEUnit::GetIsRoleName(inName + 6);
    for (size_t i = 0; i < sizeof(kSERoleControls) / sizeof(kSERoleControls[0]); i++)
        if (strcmp(inName, kSERoleControls[i].mName) == 0)
            return true;
    return false;
}

long EEUIFScenarioEditor::GetTabByName(const char* inName)
{
    if (inName != NULL)
        for (long i = 0; i < kEditorBandTabCount; i++)
            if (strcmp(inName, kSETabWords[i]) == 0)
                return i;
    return -1;
}

long EEUIFScenarioEditor::GetTabEntityGroup(long inTab) const
{
    return inTab >= 0 && inTab < kEditorTabCount ? sEditorTabs[inTab].mFlag : 0;
}

GEFont* EEUIFScenarioEditor::GetTabFont(long inTab) const
{
    // (as CreateTabGroup gives the tabs theirs)
    return inTab == kEditorTabMap || inTab == kEditorTabElevation || inTab == kEditorTabTerrain ? gU531930 : gU531938;
}

unsigned long EEUIFScenarioEditor::NewControlID()
{
    if (this->mNextModControlID >= kSEModControlIDEnd) {
        gModManager.Log("the scenario editor: the mods' control ids (%#x to %#x) are spent", kSEModControlIDFirst,
                        kSEModControlIDEnd);
        return kSEModControlIDEnd;
    }
    return this->mNextModControlID++;
}

// Whether the editor gives rows, places and controls now (the tabs' made moments), logging why not
static bool EESEIsTabsMoment(long inMoment, const char* inWhat)
{
    if (inMoment == kSEModMomentTabs)
        return true;
    gModManager.Log("the scenario editor: %s refused: only in the tabs' made events (editor_map_made .. "
                    "editor_units_made)", inWhat);
    return false;
}

// Whether inName is a name a mod may give: not empty, no ':' (that names another mod's)
static bool EESEIsModName(const char* inName)
{
    return inName != NULL && inName[0] != '\0' && strchr(inName, ':') == NULL;
}

// The registry's line of a mod's name -> -1 for none. inRows: rows (of the tab inTab), else controls
static long EESEFindName(const std::vector<EESEModName>& inNames, const std::string& inModID, const std::string& inName,
                         bool inRows, long inTab)
{
    for (size_t i = 0; i < inNames.size(); i++) {
        const EESEModName& theName = inNames[i];
        if (PlatStrICmp(theName.mModID.c_str(), inModID.c_str()) != 0 || theName.mName != inName)
            continue;
        if (inRows ? (theName.mControl == NULL && theName.mTab == inTab) : theName.mControl != NULL)
            return (long)i;
    }
    return -1;
}

// Whether a name is the mod's already (a row's or a control's: one name space)
static bool EESEIsNameTaken(const std::vector<EESEModName>& inNames, const EEMod& inMod, const char* inName)
{
    for (size_t i = 0; i < inNames.size(); i++)
        if (PlatStrICmp(inNames[i].mModID.c_str(), inMod.mID.c_str()) == 0 && inNames[i].mName == inName)
            return true;
    return false;
}

// A name as a mod writes it -> the mod it is of ("modid:Name": a mod loaded before inMod; else inMod) and the name
static bool EESESplitName(const EEMod& inMod, const char* inName, std::string& outModID, std::string& outName)
{
    if (inName == NULL)
        return false;
    const char* theColon = strchr(inName, ':');
    if (theColon == NULL) {
        outModID = inMod.mID;
        outName = inName;
        return true;
    }
    outModID.assign(inName, theColon - inName);
    outName = theColon + 1;
    // (another mod's things exist by inMod's turn only when it is loaded before)
    return PlatStrICmp(outModID.c_str(), inMod.mID.c_str()) == 0 || gModManager.IsActiveBefore(outModID, inMod);
}

bool EEUIFScenarioEditor::AddModControl(const EEMod& inMod, const char* inName, UIControl* inControl, long inTab,
                                        bool inIsDeletedByEditor)
{
    if (!EESEIsTabsMoment(EEUIFScenarioEditor::sModMoment, "a control"))
        return false;
    if (inControl == NULL || inTab < 0 || inTab >= kEditorBandTabCount) {
        gModManager.Log("%s: the scenario editor: a control refused: none, or a tab without the bottom panel (%ld)",
                        inMod.mID.c_str(), inTab);
        return false;
    }
    if (!EESEIsModName(inName) || EESEIsNameTaken(this->mModNames, inMod, inName)) {
        gModManager.Log("%s: the scenario editor: the control \"%s\" refused: a name of the mod's already, or no name "
                        "(none empty, none with ':')", inMod.mID.c_str(), inName != NULL ? inName : "");
        return false;
    }
    // (UIForm::AddControl writes the control's slot unchecked)
    if (inControl->GetIndex() >= this->GetControlCount()) {
        gModManager.Log("%s: the scenario editor: the control \"%s\" refused: its index %lu is past the form's %lu "
                        "slots", inMod.mID.c_str(), inName, inControl->GetIndex(), this->GetControlCount());
        return false;
    }
    this->AddControl(inControl, this->GetTabEntityGroup(inTab));
    // (held bottom left as the tab's controls are, unless it was placed already: beside a control, it holds the
    // reference's anchor)
    if (inControl->GetMapAnchor() == kAnchorCenter)
        inControl->SetMapAnchor(kAnchorLeft | kAnchorBottom);
    EESEModName theName;
    theName.mModID = inMod.mID;
    theName.mName = inName;
    theName.mTab = inTab;
    theName.mRow = kSENoBandRow;
    theName.mControl = inControl;
    theName.mIsDeletedByEditor = inIsDeletedByEditor;
    this->mModNames.push_back(theName);
    return true;
}

UIControl* EEUIFScenarioEditor::FindModControl(const EEMod& inMod, const char* inName) const
{
    std::string theModID, theName;
    if (!EESESplitName(inMod, inName, theModID, theName))
        return NULL;
    long theLine = EESEFindName(this->mModNames, theModID, theName, false, -1);
    if (theLine >= 0)
        return this->mModNames[theLine].mControl;
    return strchr(inName, ':') == NULL ? this->GetRoleControl(inName) : NULL;
}

unsigned long EEUIFScenarioEditor::AddBandRow(const EEMod& inMod, const char* inName, long inTab, float inHeight,
                                              float inGap)
{
    if (!EESEIsTabsMoment(EEUIFScenarioEditor::sModMoment, "a row"))
        return kSENoBandRow;
    if (inTab < 0 || inTab >= kEditorBandTabCount || !(inHeight > 0.0f) || inGap < 0.0f || !EESEIsModName(inName)
        || EESEIsNameTaken(this->mModNames, inMod, inName)) {
        gModManager.Log("%s: the scenario editor: the row \"%s\" refused: a tab without the bottom panel (%ld), a "
                        "height not above 0 (%g), a gap below 0 (%g), or a name of the mod's already or none",
                        inMod.mID.c_str(), inName != NULL ? inName : "", inTab, inHeight, inGap);
        return kSENoBandRow;
    }
    EESEModName theName;
    theName.mModID = inMod.mID;
    theName.mName = inName;
    theName.mTab = inTab;
    theName.mRow = this->mPanelBands[inTab].AddRow(inHeight, inGap);
    theName.mControl = NULL;
    theName.mIsDeletedByEditor = false;
    this->mModNames.push_back(theName);
    return theName.mRow;
}

unsigned long EEUIFScenarioEditor::FindBandRow(const EEMod& inMod, const char* inName, long inTab) const
{
    std::string theModID, theName;
    if (!EESESplitName(inMod, inName, theModID, theName))
        return kSENoBandRow;
    long theLine = EESEFindName(this->mModNames, theModID, theName, true, inTab);
    return theLine >= 0 ? this->mModNames[theLine].mRow : kSENoBandRow;
}

GERectangle EEUIFScenarioEditor::GetBandRow(long inTab, unsigned long inRow) const
{
    float theTop = 0.0f;
    float theBottom = 0.0f;
    if (inTab >= 0 && inTab < kEditorBandTabCount && inRow < this->mPanelBands[inTab].GetRowCount())
        this->mPanelBands[inTab].GetRow(inRow, this->mR1F0.GetTop(), theTop, theBottom);
    return GERectangle(this->mR1F0.GetLeft() + 5.0f, theTop, this->mR1F0.GetRight() - 4.0f, theBottom);
}

bool EEUIFScenarioEditor::FlowInBandRow(long inTab, unsigned long inRow, UIControl* ioControl, float inGap)
{
    if (!EESEIsTabsMoment(EEUIFScenarioEditor::sModMoment, "a place in a row"))
        return false;
    if (ioControl == NULL || inTab < 0 || inTab >= kEditorBandTabCount) {
        gModManager.Log("the scenario editor: a place in a row refused: no control, or a tab without the bottom "
                        "panel (%ld)", inTab);
        return false;
    }
    const GERectangle theOwn = ioControl->GetRectangle();
    if (!(inGap >= 0.0f) || !(theOwn.GetWidth() > 0.0f)) {
        gModManager.Log("the scenario editor: a place in a row refused: a gap below 0 (%g), or a control not above 0 "
                        "wide (%g)", inGap, theOwn.GetWidth());
        return false;
    }
    const GERectangle theRow = this->GetBandRow(inTab, 0);
    float theLeft;
    unsigned long theTaken = this->mPanelBands[inTab].TakePlace(inRow, theOwn.GetWidth(), inGap, theRow.GetLeft(),
                                                                theRow.GetRight(), theLeft);
    if (theTaken == kSENoBandRow) {
        gModManager.Log("the scenario editor: a place in a row refused: no row %lu on the tab %ld, or a control "
                        "%g wide, wider than a row", inRow, inTab, theOwn.GetWidth());
        return false;
    }
    const GERectangle theIn = this->GetBandRow(inTab, theTaken);
    ioControl->SetLocation(GE2DPoint(theLeft, theIn.GetTop() + (theIn.GetHeight() - theOwn.GetHeight()) * 0.5f));
    ioControl->SetMapAnchor(kAnchorLeft | kAnchorBottom);
    return true;
}

float EEUIFScenarioEditor::GetBandHeight(long inTab) const
{
    return inTab >= 0 && inTab < kEditorBandTabCount ? this->mPanelBands[inTab].GetHeight() : 0.0f;
}

GERectangle EEUIFScenarioEditor::GetPanelRectangle() const
{
    return GERectangle(this->mR1F0.GetLeft(), this->mR1F0.GetTop() - this->GetBandHeight(this->mCurrentTab),
                       this->mR1F0.GetRight(), this->mR1F0.GetBottom());
}

bool EEUIFScenarioEditor::AddBeside(UIControl* ioControl, const UIControl* inReference, unsigned long inSide,
                                    float inGap, float inAlong)
{
    if (!EESEIsTabsMoment(EEUIFScenarioEditor::sModMoment, "a place beside a control"))
        return false;
    if (inReference == NULL || ioControl == NULL
        || (inSide != kAnchorLeft && inSide != kAnchorRight && inSide != kAnchorTop && inSide != kAnchorBottom)) {
        gModManager.Log("the scenario editor: a place beside a control refused: no control, no reference, or no "
                        "side (%lu)", inSide);
        return false;
    }
    // (a side the game moves: the unit list's bottom, EESEUnit::LayOutPane)
    bool theMovesBottom = false;
    if (inSide == kAnchorBottom && this->GetUnitScreen() != NULL
        && this->GetUnitScreen()->GetRoleControl("unit_list", &theMovesBottom) == inReference && theMovesBottom) {
        gModManager.Log("the scenario editor: a place below units.unit_list refused: the game moves that side");
        return false;
    }
    UIAnchor::PlaceBeside(ioControl, inReference, inSide, inGap, inAlong);
    // (past the controls placed beside the same side before: they stack outward)
    const GERectangle& theReference = inReference->GetRectangle();
    EESEBeside* theBeside = NULL;
    for (size_t i = 0; i < this->mBesides.size(); i++)
        if (this->mBesides[i].mReference == inReference && this->mBesides[i].mSide == inSide)
            theBeside = &this->mBesides[i];
    if (theBeside != NULL) {
        const GERectangle& theOwn = ioControl->GetRectangle();
        float theX = theOwn.GetLeft();
        float theY = theOwn.GetTop();
        if (inSide == kAnchorLeft)
            theX += theBeside->mEdge - theReference.GetLeft();
        else if (inSide == kAnchorRight)
            theX += theBeside->mEdge - theReference.GetRight();
        else if (inSide == kAnchorTop)
            theY += theBeside->mEdge - theReference.GetTop();
        else
            theY += theBeside->mEdge - theReference.GetBottom();
        ioControl->SetLocation(GE2DPoint(theX, theY));
    } else {
        EESEBeside theNew;
        theNew.mReference = inReference;
        theNew.mSide = inSide;
        theNew.mEdge = 0.0f;
        this->mBesides.push_back(theNew);
        theBeside = &this->mBesides.back();
    }
    const GERectangle& thePlaced = ioControl->GetRectangle();
    theBeside->mEdge = inSide == kAnchorLeft ? thePlaced.GetLeft()
                       : inSide == kAnchorRight ? thePlaced.GetRight()
                       : inSide == kAnchorTop ? thePlaced.GetTop()
                       : thePlaced.GetBottom();
    return true;
}

bool EEUIFScenarioEditor::AddTriggerEvent(UIControl* ioControl, unsigned long inTrigger, UIEvent* inEvent)
{
    if (inEvent == NULL)
        return false;
    if (EEUIFScenarioEditor::sModMoment != kSEModMomentKeys || ioControl == NULL) {
        gModManager.Log("the scenario editor: a control event refused: no control, or not in editor_made");
        inEvent->Dereference();
        return false;
    }
    UIEvent* theFirst = ioControl->GetTriggerEvent(inTrigger);
    if (theFirst != NULL)
        theFirst->Reference();
    UIEvent* theChain = new EESEEChain(theFirst, inEvent);
    ioControl->SetTriggerEvent(inTrigger, theChain);
    theChain->Dereference();
    return true;
}

bool EEUIFScenarioEditor::AddModHotKey(unsigned long inKey, unsigned long inModifier1, unsigned long inModifier2,
                                       unsigned long inModifier3, UIEvent* inJustPressed, UIEvent* inPressed,
                                       UIEvent* inJustUnpressed)
{
    UIEvent* const theEvents[3] = {inJustPressed, inPressed, inJustUnpressed};
    // (the modifiers in one order, kKeyNone last: one key and its modifiers is one binding whatever order they are
    // given in, as the form fires it)
    unsigned long theModifiers[3] = {inModifier1, inModifier2, inModifier3};
    std::sort(theModifiers, theModifiers + 3);
    bool theRefused = EEUIFScenarioEditor::sModMoment != kSEModMomentKeys || inKey >= kKeyNone
                      || (inJustPressed == NULL && inPressed == NULL && inJustUnpressed == NULL);
    if (theRefused)
        gModManager.Log("the scenario editor: a key refused: no key or no event, or not in editor_made");
    // (a key of a higher group fires first and keeps group 0 from running: the same key and modifiers there never
    // reach the mods' group 0)
    if (!theRefused && this->GetHasHotKey(1, inKey, inModifier1, inModifier2, inModifier3)) {
        gModManager.Log("the scenario editor: the key %lu (modifiers %lu %lu %lu) refused: the editor holds it in a "
                        "higher group, which keeps the mods' keys from running", inKey, inModifier1, inModifier2,
                        inModifier3);
        theRefused = true;
    }
    if (theRefused) {
        for (long i = 0; i < 3; i++)
            if (theEvents[i] != NULL)
                theEvents[i]->Dereference();
        return false;
    }
    EESEModHotKey* theKey = NULL;
    for (size_t i = 0; i < this->mModHotKeys.size(); i++)
        if (this->mModHotKeys[i].mKey == inKey && this->mModHotKeys[i].mModifiers[0] == theModifiers[0]
            && this->mModHotKeys[i].mModifiers[1] == theModifiers[1]
            && this->mModHotKeys[i].mModifiers[2] == theModifiers[2])
            theKey = &this->mModHotKeys[i];
    if (theKey == NULL) {
        // one hot key of the form's for each key and modifiers, always fired: the mods' events of it in a list keep
        // the order they were bound in (the form's sort says nothing of two equal keys' order)
        EESEModHotKey theNew;
        theNew.mKey = inKey;
        for (long i = 0; i < 3; i++) {
            theNew.mModifiers[i] = theModifiers[i];
            theNew.mEvents[i] = new EESEEModHotKey;   // (the form's hot key holds them: AddHotKey takes the reference)
        }
        this->AddHotKey(inKey, theModifiers[0], theModifiers[1], theModifiers[2], theNew.mEvents[0], theNew.mEvents[1],
                        theNew.mEvents[2], NULL, 0, true);
        this->mModHotKeys.push_back(theNew);
        theKey = &this->mModHotKeys.back();
    }
    for (long i = 0; i < 3; i++)
        if (theEvents[i] != NULL)
            theKey->mEvents[i]->Add(theEvents[i]);
    return true;
}

void EEUIFScenarioEditor::RemoveModControls(const EEMod& inMod, long inTab, bool inIsDeletedByEditor)
{
    for (size_t i = 0; i < this->mModNames.size(); i++) {
        EESEModName& theName = this->mModNames[i];
        if (theName.mControl == NULL || theName.mIsDeletedByEditor != inIsDeletedByEditor || theName.mTab != inTab
            || PlatStrICmp(theName.mModID.c_str(), inMod.mID.c_str()) != 0)
            continue;
        this->RemoveControl(theName.mControl, this->GetTabEntityGroup(inTab));
        if (inIsDeletedByEditor)
            delete theName.mControl;
        theName.mControl = NULL;
        theName.mName.clear();
    }
}

void EEUIFScenarioEditor::CreateMapAgain()
{
    static_cast<EEUIFSEMap*>(this->mTabGroups[kEditorTabMap])->CreateMap();
}

// The selection of a list box of the line type T -> false for none
template <class T> static bool EESEGetSelection(const UIListBox<T>* inList, unsigned long& outLine)
{
    return inList->GetCurrentSelection(outLine) == kErrorOK && outLine < inList->GetLineCount();
}

bool EEUIFScenarioEditor::GetListSelection(const UIControl* inControl, unsigned long& outLine)
{
    if (const UIComboBox* theCombo = dynamic_cast<const UIComboBox*>(inControl))
        return EESEGetSelection(theCombo->GetListBox(), outLine);
    if (const UILBString* theList = dynamic_cast<const UILBString*>(inControl))
        return EESEGetSelection(theList, outLine);
    if (const EESEUITerrainColorLB* theColors = dynamic_cast<const EESEUITerrainColorLB*>(inControl))
        return EESEGetSelection(theColors, outLine);
    if (const EESEUITerrainTypeLB* theTypes = dynamic_cast<const EESEUITerrainTypeLB*>(inControl))
        return EESEGetSelection(theTypes, outLine);
    return false;
}

EESEEChain::~EESEEChain()
{
    if (this->mFirst != NULL)
        this->mFirst->Dereference();
    this->mThen->Dereference();
}

long EESEEChain::InitializeEvent()
{
    if (this->mFirst != NULL)
        this->mFirst->Initialize();
    this->mThen->Initialize();
    return kErrorOK;
}

long EESEEChain::UninitializeEvent()
{
    if (this->mFirst != NULL)
        this->mFirst->Uninitialize();
    this->mThen->Uninitialize();
    return kErrorOK;
}

long EESEEChain::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    long theResult = kErrorOK;
    if (this->mFirst != NULL)
        theResult = this->mFirst->ProcessEvent(inForm, inEntity);
    this->mThen->ProcessEvent(inForm, inEntity);
    return theResult;
}

EESEEModHotKey::~EESEEModHotKey()
{
    for (size_t i = 0; i < this->mEvents.size(); i++)
        this->mEvents[i]->Dereference();
}

void EESEEModHotKey::Add(UIEvent* inEvent)
{
    this->mEvents.push_back(inEvent);
    if (this->GetIsInitialized())
        inEvent->Initialize();
}

long EESEEModHotKey::InitializeEvent()
{
    for (size_t i = 0; i < this->mEvents.size(); i++)
        this->mEvents[i]->Initialize();
    return kErrorOK;
}

long EESEEModHotKey::UninitializeEvent()
{
    for (size_t i = 0; i < this->mEvents.size(); i++)
        this->mEvents[i]->Uninitialize();
    return kErrorOK;
}

long EESEEModHotKey::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    // (a control that has the keyboard has the keys: an edit box's are its own)
    if (inForm != NULL && inForm->GetIsKeyboardCaptured())
        return kErrorOK;
    for (size_t i = 0; i < this->mEvents.size(); i++)
        this->mEvents[i]->ProcessEvent(inForm, inEntity);
    return kErrorOK;
}

EE_OVERRIDABLE(presentation)
long EEEditorOpeningMode()
{
    return 2;
}
