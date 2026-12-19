// C:\EEX\Empire Earth\User Interface Thread\EEUIFMGMainGroup.cpp (__FILE__ 0x4cdc20, ESVERIFY lines 415/462). The
// main game form's main group (RTTI EEUIFMGMainGroup > EEUIFMGGroup; vtable 0x44ac84): 0x267ec8..0x2691b2 (ctor,
// Virtual10 (inline), ??_G, dtor, Virtual04, the selection members, EEUIEMGHotKeyStatusButton's ??_G after its first
// user, Virtual14, then the inline COMDATs EETechTreeNode::GetHotKey, EEComplexUnit::GetCitizenBuildTarget and
// EEButtonObject::GetHotKey). Unit flags: the exe module set.
#include <windows.h>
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
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "lle/UITextLabel.h"
#include "lle/UResourceFile.h"
#include "ee/EmpireEarth.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEUIManager.h"
#include "ee/EEButtonObject.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFormation.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEPhysics.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGStatusBox.h"
#include "ee/EEUIFMGStatusButton.h"
#include "ee/EEUIEMGHotKeyStatusButton.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE

bool EEIsSameResearch(long inFirst, long inSecond);   // 0x2414d2 (EEFOFindNewTargetNearOldTarget.cpp; Update's numbers)

// FUNCTION: EXE 0x667ec8
// Creates the main game form's main panel group with its status box, no unit shown
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x651678)
EEUIFMGMainGroup::EEUIFMGMainGroup(EEUIFMainGame* inOwner)
    : EEUIFMGGroup(inOwner)
{
    this->mReset = false;
    this->mUnitID = 0;
    this->mHasUnit = false;
    this->mHitPoints = 0;
    this->mL20 = 0;
    this->mPreviousID = 0;   // DEVIATION (AoC as a mod): AoC's member, unused by the base game
    this->mStatusBox = new EEUIFMGStatusBox(inOwner);
}

// FUNCTION: EXE 0x667f17
// Asks the panel to refill its unit on the next refresh
// (Virtual10, inline in ee/EEUIFMGMainGroup.h)

// SYNTHETIC: EXE 0x667f1c
// (the scalar deleting destructor, emitted with the vtable; slot EEUIFMGMainGroup+0x0)

// FUNCTION: EXE 0x667f38
// Destroys the main panel group and its status box
EEUIFMGMainGroup::~EEUIFMGMainGroup()
{
    delete this->mStatusBox;
}

// FUNCTION: EXE 0x667f61
// Refreshes the panel: the cancel-mode button, then shows a newly selected unit, clears a lost one or updates
// the current one
void EEUIFMGMainGroup::Refresh()
{
    EEUnit* theUnit = this->GetSelectedUnit();
    if (this->mOwner->mUIState != 0 && !gWorld.mInCinematic)
        this->mOwner->GetControl(kMainGameCancelUIMode)->SetDisplayMode(kDisplayModeShown);
    else
        this->mOwner->GetControl(kMainGameCancelUIMode)->SetDisplayMode(kDisplayModeHidden);
    if (this->mHasUnit) {
        if (theUnit == NULL) {
            this->mHasUnit = false;
            this->SetUnit(NULL);
            gUIManager->mMainGameForm->GetEntityGroup(9)->Disable();
            gUIManager->mMainGameForm->GetBackgroundByID(0x97)->SetVisibility(false);
            gUIManager->mMainGameForm->GetEntityGroup(8)->Disable();
            gUIManager->mMainGameForm->GetBackgroundByID(0x98)->SetVisibility(false);
        } else if (theUnit->mUnitID != this->mUnitID) {
            this->mUnitID = theUnit->mUnitID;
            this->SetUnit(theUnit);
            gUIManager->mMainGameForm->GetEntityGroup(9)->Disable();
            gUIManager->mMainGameForm->GetBackgroundByID(0x97)->SetVisibility(false);
            gUIManager->mMainGameForm->GetEntityGroup(8)->Disable();
            gUIManager->mMainGameForm->GetBackgroundByID(0x98)->SetVisibility(false);
        } else {
            if (this->mReset) {
                this->mReset = false;
                this->SetUnit(theUnit);
            }
            this->Update(theUnit);
        }
    } else if (theUnit) {
        this->mHasUnit = true;
        this->mUnitID = theUnit->mUnitID;
        this->SetUnit(theUnit);
    }
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp
// FUNCTION: EE 0x651818
// Shows a unit in the panel: command mode, hit points, status box, icon bar and command buttons
// DEVIATION (AoC as a mod): opened for override: an expansion shows its own panel for a selected unit (Art of Conquest:
// the cp market's mode with its cloak effect)
EE_OVERRIDABLE(presentation)
void EEUIFMGMainGroup::SetUnit(EEUnit* inUnit)
{
    if (inUnit && inUnit->mComplexUnit != NULL && inUnit->mPlayer == gWorld.GetCurrentPlayer()) {
        if (inUnit->mUnitClass->mCategory == kUnitCategoryLandCitizen)
            this->mMode = 3;
        else
            this->mMode = 3;
    } else
        this->mMode = 0;
    if (inUnit) {
        this->mHitPoints = inUnit->mHitPoints;
        this->mL20 = inUnit->mUnitClass->mL294;
    } else {
        this->mHitPoints = 0;
        this->mL20 = 0;
    }
    this->mStatusBox->Fill(inUnit);
    this->mL1C = 0;
    UIControl* theIconBar = this->mOwner->GetControl(kMainGameUnitIconBar);
    if (theIconBar)
        dynamic_cast<EEUICUnitIconBar*>(theIconBar)->Update();
    this->ShowCommands(inUnit);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x668162
// Returns the first living selected unit (else the first selected, else the viewed unit)
EEUnit* EEUIFMGMainGroup::GetSelectedUnit()
{
    EESelectedGroup* theGroup = gWorld.GetCurrentPlayer()->mSelectedGroup;
    unsigned long theCount = theGroup->GetNumUnits();
    EEUnit* theUnit = NULL;
    for (unsigned long i = 0; i < theCount; i++) {
        theUnit = theGroup->GetUnit(i);
        if (theUnit->mHitPoints != 0)
            break;
    }
    if (theUnit != NULL)
        return theUnit;
    if (theCount != 0)
        theUnit = theGroup->GetUnit(0);
    else
        theUnit = static_cast<EEUnit*>(gWorld.GetCurrentPlayer()->mSelectedViewedUnit);
    return theUnit;
}

// FUNCTION: EXE 0x6681c2
// Opens the panel: binds the status box to the form's controls and clears the group's hot keys
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x65191b): the base game's main
// game form has no control at the two status bars' indices (tools/adopt_facts.py), so both stay NULL, as the status
// box's ctor left them
void EEUIFMGMainGroup::Open(EEUIFMainGame* inForm)
{
    this->mStatusBox->HideBackgrounds();
    this->mStatusBox->mC8C = inForm->GetControl(kMainGameStatusBarPortrait);
    this->mStatusBox->mC94 = inForm->GetControl(kMainGameStatusBarCivName);
    this->mStatusBox->mC90 = inForm->GetControl(kMainGameStatusBarCivUnitName);
    this->mStatusBox->mC84 = inForm->GetControl(kMainGameStatusBarLeftStatus);
    this->mStatusBox->mC88 = inForm->GetControl(kMainGameStatusBarMiddleStatus);
    this->mStatusBox->mC98 = inForm->GetControl(kMainGameArmorDisplayTitle);
    this->mStatusBox->mCAC = inForm->GetControl(kMainGameSmallStatusBar);
    this->mStatusBox->mCA8 = inForm->GetControl(kMainGameMiddleStatusBar);
    long i;
    for (i = 0; i < 5; i++)
        this->mStatusBox->SetControls(i, inForm->GetControl(i + 0x45), inForm->GetControl(i + 0x20));
    for (i = 5; i < 9; i++)
        this->mStatusBox->SetControls(i, inForm->GetControl(i + 0x45), inForm->GetControl(i + 0x20));
    this->mOwner->RemoveAllHotKeysForAGroup(2);
    this->mHasUnit = false;
}

// FUNCTION: EXE 0x6682ea
// Shows one command button, with the current behaviour or formation icon and its hot keys (also with Shift
// for the market)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x651a19): its only caller,
// ShowCommands, calls it in the modes 1 and 3 in Empire Earth's text, and only Art of Conquest's SetUnit sets the
// mode 4 that the Shift hot keys ask; the two verification lines keep each game's own number
// NEAR: the original calls sTable's vector::operator[] out of line (inline budget) and keeps theComplex in ebp
void EEUIFMGMainGroup::ShowCommandButton(EEPlayer* inPlayer, EEUnit* inUnit, unsigned long inButton, unsigned long inControl)
{
    EEComplexUnit* theComplex = inUnit ? inUnit->GetComplexUnit() : NULL;
    EEButtonObject* theObject = EEButtonObject::Get(inButton);
    if (theObject == NULL)
        return;
    EEUIFMGStatusButton* theButton = static_cast<EEUIFMGStatusButton*>(this->GetOwner()->GetControl(inControl));
    theButton->SetCommandButton(inButton);
    if (inButton == 0x1d) {
        if (theComplex->GetBehavior() == EEUnitBehavior::Get(0)) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorScout))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorScout))->GetPressedBitmap());
        } else if (theComplex->GetBehavior() == EEUnitBehavior::Get(1)) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorStandGround))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorStandGround))->GetPressedBitmap());
        } else if (theComplex->GetBehavior() == EEUnitBehavior::Get(2)) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorGuard))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorGuard))->GetPressedBitmap());
        } else if (theComplex->GetBehavior() == EEUnitBehavior::Get(5)) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorAggressive))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameBehaviorAggressive))->GetPressedBitmap());
        } else
            ESVERIFY_AT(false, EE_AOC_VALUE(441, 415));
    } else if (inButton == 0x1e) {
        long theFormation = inPlayer->GetSelectedGroup()->GetFormation()->GetType();
        if (theFormation == 0) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationShortLine))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationShortLine))->GetPressedBitmap());
        } else if (theFormation == 1) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationLongLine))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationLongLine))->GetPressedBitmap());
        } else if (theFormation == 2) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationLooseLine))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationLooseLine))->GetPressedBitmap());
        } else if (theFormation == 3) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationStaggeredLine))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationStaggeredLine))->GetPressedBitmap());
        } else if (theFormation == 4) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationDeepWedge))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationDeepWedge))->GetPressedBitmap());
        } else if (theFormation == 5) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationShallowWedge))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationShallowWedge))->GetPressedBitmap());
        } else if (theFormation == 6) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationInwardCircle))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationInwardCircle))->GetPressedBitmap());
        } else if (theFormation == 7) {
            theButton->SetNormalBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationOutwardCircle))->GetNormalBitmap());
            theButton->SetPressedBitmap(static_cast<UIButton*>(this->GetOwner()->GetControl(kMainGameFormationOutwardCircle))->GetPressedBitmap());
        } else
            ESVERIFY_AT(false, EE_AOC_VALUE(488, 462));
    }
    theButton->SetDisplayMode(kDisplayModeShown);
    if (!theObject->GetHotKey())
        return;
    theObject->GetHotKey()->SetAlwaysFire(true);
    UIEvent* theEvent = new EEUIEMGHotKeyStatusButton(theButton, true);
    theObject->GetHotKey()->SetJustPressedEvent(theEvent);
    theEvent->Dereference();
    theEvent = new EEUIEMGHotKeyStatusButton(theButton, false);
    theObject->GetHotKey()->SetJustUnpressedEvent(theEvent);
    theEvent->Dereference();
    this->mOwner->AddHotKey(*theObject->GetHotKey(), 2);
    if (this->GetMode() != 4)
        return;
    UIHotKey theHotKey(this->mOwner, *theObject->GetHotKey());
    theHotKey.SetModifier(kKeyShift, 0);
    theEvent = new EEUIEMGHotKeyStatusButton(theButton, true);
    theHotKey.SetJustPressedEvent(theEvent);
    theEvent->Dereference();
    theEvent = new EEUIEMGHotKeyStatusButton(theButton, false);
    theHotKey.SetJustUnpressedEvent(theEvent);
    theEvent->Dereference();
    this->GetOwner()->AddHotKey(theHotKey, 2);
}

// DEVIATION: both editions ask here about command buttons. The simulation still asks IsHuman directly.
EE_OVERRIDABLE(presentation)
bool EECanShowCommands(EEPlayer* inPlayer)
{
    return inPlayer->IsHuman();
}

// FUNCTION: EXE 0x6687db
// Destroys a status-button hot key event (scalar deleting destructor)
// (emitted after its first user)

#ifndef EE_AOC   // Art of Conquest: Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp
// FUNCTION: EE 0x651a19
// Lays out the command and research buttons of the player's selected unit (the class's commands, airport
// timers, its available techs with hot keys); hides them all for others
// DEVIATION (AoC as a mod): opened for override: an expansion lays out a unit's command buttons its own way (Art of
// Conquest: power buttons, kind 3 research, a fourth page)
EE_OVERRIDABLE(presentation)
void EEUIFMGMainGroup::ShowCommands(EEUnit* inUnit)
{
    EEComplexUnit* theComplex = inUnit ? inUnit->mComplexUnit : NULL;
    this->mOwner->RemoveAllHotKeysForAGroup(2);
    unsigned long i; for (i = 0x6e; i < 0xce; i++) {
        this->mOwner->GetControl(i)->SetDisplayMode(kDisplayModeHidden);
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(i))->ReleaseButton();
    }
    for (i = 0x4e; i < 0x57; i++) {
        this->mOwner->GetControl(i)->SetDisplayMode(kDisplayModeHidden);
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(i))->ReleaseButton();
    }
    this->mOwner->GetControl(kMainGameTimedFighterRally)->SetDisplayMode(kDisplayModeHidden);
    this->mOwner->GetControl(kMainGameTimedBomberRally)->SetDisplayMode(kDisplayModeHidden);
    this->mOwner->GetControl(kMainGameTimedAtomicBomberRally)->SetDisplayMode(kDisplayModeHidden);
    EEPlayer* theLocalPlayer = gWorld.GetCurrentPlayer();
    EEPlayer* thePlayer = theLocalPlayer->mObserverMode ? NULL : theLocalPlayer;
    if (!inUnit || !theComplex || !theComplex->mIsBuilt || !inUnit->mHitPoints || !theComplex->mIsCommandable ||
        inUnit->mPlayer != thePlayer || this->mOwner->GetControl(kMainGameCancelUIMode)->GetDisplayMode() != kDisplayModeHidden || !thePlayer ||
        EECanShowCommands(thePlayer) != true)
        return;
    EEUnitClass* theClass = inUnit->mUnitClass;
    EETechTree* theTree = thePlayer->GetTechTree();
    if (this->mMode == 1 || this->mMode == 3) {
        for (unsigned long k = 0; k < 9; k++) {
            if (theClass->mCommands[k] >= 2 && theClass->mCommands[k] < 0x32)
                this->ShowCommandButton(thePlayer, inUnit, theClass->mCommands[k], k + 0x4e);
        }
    } else if (this->mMode == 2) {
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(kMainGameActionButton1))->SetCommandButton(3);
        this->mOwner->GetControl(kMainGameActionButton1)->SetDisplayMode(kDisplayModeShown);
    }
    if (theComplex->mUnitClass->mUnitType == kUnitTypeAirport)
        this->ShowSpecialButtons(inUnit);
    if (this->mMode == 2 || this->mMode == 3) {
        for (long m = 0; m < theClass->GetNumResearchTechnologies(); m++) {
            EETechTreeNode* theNode = theTree->Get(theClass->mResearchTechnologies[m]);
            EEButtonObject* theObject = theNode->mButton;
            if (!(theObject->mPosition >= 0) || !(theObject->mPosition < 10000) || !theNode->GetIsAvailable() ||
                (!theNode->mIsAllowed && !theComplex->IsResearchQueued(theNode->mData->mID)))
                continue;
            long theIndex = theObject->mPosition;
            if (theIndex < 0 || theIndex > 0x5f)
                theIndex = 0x5f;
            EEUIFMGStatusButton* theButton = static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(theIndex + 0x6e));
            theButton->SetTechButton(theClass->mResearchTechnologies[m], theClass->mUnitType, inUnit->mUnitID);
            this->mOwner->GetControl(theIndex + 0x6e)->SetDisplayMode(kDisplayModeShown);
            if (theNode->GetHotKey()) {
                theNode->GetHotKey()->SetAlwaysFire(true);
                UIEvent* theEvent = new EEUIEMGHotKeyStatusButton(theButton, true);
                theNode->GetHotKey()->SetJustPressedEvent(theEvent);
                theEvent->Dereference();
                theEvent = new EEUIEMGHotKeyStatusButton(theButton, false);
                theNode->GetHotKey()->SetJustUnpressedEvent(theEvent);
                theEvent->Dereference();
                UIHotKey theHotKey(this->mOwner, *theNode->GetHotKey());
                theHotKey.SetModifier(kKeyShift, 0);
                theEvent = new EEUIEMGHotKeyStatusButton(theButton, true);
                theHotKey.SetJustPressedEvent(theEvent);
                theEvent->Dereference();
                theEvent = new EEUIEMGHotKeyStatusButton(theButton, false);
                theHotKey.SetJustUnpressedEvent(theEvent);
                theEvent->Dereference();
                this->mOwner->AddHotKey(theHotKey, 2);
                this->mOwner->AddHotKey(*theNode->GetHotKey(), 2);
            }
        }
    }
    // DEVIATION (AoC as a mod): the hook command_buttons (ee/EEModEvents.h)
    if (gModHandlers[kModEventCommandButtons] != NULL)
        EEModAnnounceCommandButtons(this, inUnit);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x668dc6
// Returns the tech node's hot key, or NULL
UIHotKey* EETechTreeNode::GetHotKey()
{
    if (this->mData->mHotKey > 0 && this->mData->mHotKey < (long)UIHotKey::GetHotKeyCount())
        return UIHotKey::GetHotKey(this->mData->mHotKey);
    return NULL;
}

// FUNCTION: EXE 0x668dee
// Shows the airport's three timed rally countdowns, and hides command 0xc before the WW2 epoch
// NEAR: mGoalQueues[i] calls begin()/operator+ out of line in the original (inline budget; 8 more frame bytes); the second
// loop's induction base
void EEUIFMGMainGroup::ShowSpecialButtons(EEUnit* inUnit)
{
    UWideString theText;
    EEComplexUnit* theComplex = inUnit->mComplexUnit;
    if (!theComplex || theComplex->mUnitClass->mUnitType != kUnitTypeAirport)
        return;
    for (unsigned long i = 1; i < 4; i++) {
        UIButton* theButton = static_cast<UIButton*>(this->mOwner->GetControl(0xcf + i));
        unsigned long theTimeLeft = theComplex->mGoalQueues[i].GetTimeLeft();
        if (theTimeLeft > 0) {
            unsigned long theMinutes;
            unsigned long theSeconds;
            gPhysics->GetMinutesAndSeconds(&theMinutes, &theSeconds, theTimeLeft);
            sprintf(theText, "%ld:%.2ld", theMinutes, theSeconds);
            theButton->SetDisplayMode(kDisplayModeShown);
            theButton->SetText(theText, gU531930);
        } else
            theButton->SetDisplayMode(kDisplayModeHidden);
    }
    if (theComplex->mPlayer != gWorld.GetCurrentPlayer())
        return;
    for (unsigned long k = 0; k < 9; k++) {
        unsigned long theCommand = theComplex->mUnitClass->mCommands[k];
        if (!(theCommand >= 2) || !(theCommand < 0x32) || theCommand != 0xc)
            continue;
        EEButtonObject* theObject = EEButtonObject::Get(theCommand);
        if (theComplex->mPlayer->GetTechTree()->mCurrentEpoch < EEEpochFrom(kTechEpochAtomicWW2))
            this->mOwner->GetControl(k + 0x4e)->SetDisplayMode(kDisplayModeHidden);
    }
}

// FUNCTION: EXE 0x668f3f
// Updates the panel each tick: queued counts on the research buttons, airport timers, the status box's queue
// and the commands again when the unit just died
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x65241c)
// NEAR: mBuildQueue[k] calls _Ptrit::operator+ out of line in the original (inline budget); register choice follows
void EEUIFMGMainGroup::Update(EEUnit* inUnit)
{
    for (unsigned long i = 0x6e; i < 0xce; i++) {
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(i))->mCount = 0;
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(i))->mNumber = -1;   // DEVIATION: ours (below)
        this->mOwner->GetControl(i)->SetDirty(true);
    }
    if (inUnit->GetHitPoints() == 0 && this->mHitPoints != 0)
        this->ShowCommands(inUnit);
    else if (inUnit->GetTileNode() && inUnit->mPlayer == gWorld.GetCurrentPlayer()) {
        EEComplexUnit* theComplex = inUnit->GetComplexUnit();
        bool theIsWorker;
        if (theComplex->GetClass()->GetCategory() == kUnitCategoryLandCitizen || theComplex->GetClass()->GetCategory() == kUnitCategoryNavalCitizen)
            theIsWorker = true;
        else
            theIsWorker = false;
        bool theHasTimers = theComplex->GetClass()->GetUnitType() == kUnitTypeAirport;
        unsigned long theCount = theIsWorker ? theComplex->mCitizenBuildQueue.size() : theComplex->GetBuildQueueSize();
        for (unsigned long j = 0; j < theCount; j++) {
            long theRun = 1;
            long theKey;
            unsigned long k;
            if (theIsWorker) {
                theKey = theComplex->GetCitizenBuildTarget(j)->GetClass()->GetTechnology();
                for (k = j + 1; k < theCount; k++) {
                    if (theComplex->GetCitizenBuildTarget(k)->GetClass()->GetTechnology() != theKey)
                        break;
                    j++;
                    theRun++;
                }
            } else {
                theKey = theComplex->mBuildQueue[j].mTechnology;
                for (k = j + 1; k < theCount; k++) {
                    if (theComplex->mBuildQueue[k].mTechnology != theKey)
                        break;
                    j++;
                    theRun++;
                }
            }
            for (unsigned long n = 0; n < 0x60; n++) {
                EEUIFMGStatusButton* theButton = static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(n + 0x6e));
                if (!theButton->mIsCommand && theButton->mTechnology == theKey) {
                    static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(n + 0x6e))->mCount += theRun;
                    break;
                }
            }
        }
        // DEVIATION: each production button's number is its count, when not 0 (DEVIATIONS.md, "A production button
        // shows its number"), or the mods' answer
        for (unsigned long n = 0; n < 0x60; n++) {
            EEUIFMGStatusButton* theButton = static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(n + 0x6e));
            if (theButton->mIsCommand)
                continue;
            theButton->mNumber = theButton->mCount != 0 ? theButton->mCount : -1;
            // DEVIATION: the hook production_number (ee/EEModEvents.h)
            if (gModHandlers[kModEventProductionNumber] != NULL && theButton->GetDisplayMode() == kDisplayModeShown)
                theButton->mNumber = EEModAskProductionNumber(theComplex, theButton->mTechnology, theButton->mCount,
                                                              EEIsSameResearch(theComplex->mCurrentResearch,
                                                                               theButton->mTechnology),
                                                              theButton->mNumber);
        }
        if (theHasTimers)
            this->ShowSpecialButtons(inUnit);
        this->mStatusBox->UpdateQueuedCounts(theComplex,
                             theComplex->GetPlayer()->GetResearchedImprovement(theComplex->GetClass()->GetUnitType()));
    }
    this->mStatusBox->Refresh(inUnit);
}

// FUNCTION: EXE 0x669137
// Returns the citizen's queued build target at an index
EEUnit* EEComplexUnit::GetCitizenBuildTarget(unsigned long inIndex)
{
    return this->mCitizenBuildQueue[inIndex];
}

// FUNCTION: EXE 0x66915e
// Tells whether the selected unit changed since the panel was filled
bool EEUIFMGMainGroup::WantsRefresh()
{
    EEUnit* theUnit = this->GetSelectedUnit();
    bool theResult = false;
    if (this->mHasUnit)
        theResult = theUnit != gWorld.GetUnit(this->mUnitID);
    else if (theUnit)
        theResult = true;
    return theResult;
}

// FUNCTION: EXE 0x66918d
// Returns the button's hot key, or NULL
UIHotKey* EEButtonObject::GetHotKey()
{
    if (this->mHotKeyIndex > 0 && this->mHotKeyIndex < (long)UIHotKey::GetHotKeyCount())
        return UIHotKey::GetHotKey(this->mHotKeyIndex);
    return NULL;
}

// ICF-FOLDED: EXE 0x5720c6
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUIFMGMainGroup::Select()
{
}

// ICF-FOLDED: EXE 0x5720c6
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUIFMGMainGroup::Virtual08()
{
}
