// Art of Conquest's functions of Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp (tools/game_switch.py): the
// market's cloak effect and the previous unit's id, the two small status bars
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
#include "ee/EECivPowersManager.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEPhysics.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGStatusBox.h"
#include "ee/EEUIFMGStatusButton.h"
#include "ee/EEUIEMGHotKeyStatusButton.h"

// FUNCTION: EXE 0x668070
// Shows a unit in the panel: command mode (market: its cloak effect), hit points, status box, icon bar and
// command buttons
void EEUIFMGMainGroup::SetUnit(EEUnit* inUnit)
{
    if (this->mMode == 4 && this->mPreviousID != 0) {
        RTSUnit* theUnit = gWorld.GetCurrentPlayer()->GetUnit(this->mPreviousID);
        if (theUnit)
            EERemoveCloakEffect(static_cast<EEComplexUnit*>(theUnit));
    }
    if (inUnit && inUnit->mComplexUnit != NULL && inUnit->mPlayer == gWorld.GetCurrentPlayer()) {
        if (inUnit->mUnitClass->mCategory == kUnitCategoryLandCitizen)
            this->mMode = 3;
        else if (inUnit->mUnitClass->mUnitType == kUnitTypeMarketCP) {
            this->mMode = 4;
            EEAddCloakEffect(inUnit);
        } else
            this->mMode = 3;
    } else
        this->mMode = 0;
    this->mPreviousID = this->mUnitID;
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

// FUNCTION: EXE 0x668806
// Lays out the command and research buttons of the player's selected unit (civ power buttons, the class's
// commands, its available techs with hot keys, airport timers); hides them all for others
// NEAR: the first mResearchTechnologies[m] calls begin()/operator+ out of line in the original (inline budget), the frame is 8 bytes
// larger for their temporaries; the free-slot search loop rotates differently
void EEUIFMGMainGroup::ShowCommands(EEUnit* inUnit)
{
    EEComplexUnit* theComplex = inUnit ? inUnit->mComplexUnit : NULL;
    long theFreeSlot = -1;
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
    if (this->mMode == 4) {
        for (long j = 0; j < 8; j++)
            this->ShowCommandButton(thePlayer, inUnit, 0x5dc + j, EEButtonObject::Get(0x5dc + j)->mPosition + 0x6e);
    } else if (this->mMode == 1 || this->mMode == 3) {
        if (gCivPowersManager.HasPower(thePlayer, kCivPowerFanaticism) &&
            gUnitSetManager.GetSet(0x2f)->Contains(inUnit->mUnitClass->mUnitType))
            this->ShowCommandButton(thePlayer, inUnit, 0x28, EEButtonObject::Get(0x28)->mPosition + 0x6e);
        if (gCivPowersManager.HasPower(thePlayer, kCivPowerJustInTimeManufacturing) && theComplex->mUnitClass->HasRallyPoint()) {
            unsigned long theButton = thePlayer->mJITManufacturing ? 0x29 : 0x2a;
            this->ShowCommandButton(thePlayer, inUnit, theButton, EEButtonObject::Get(theButton)->mPosition + 0x6e);
        }
        for (unsigned long k = 0; k < 9; k++) {
            if (theClass->mCommands[k] >= 2 && theClass->mCommands[k] < 0x32)
                this->ShowCommandButton(thePlayer, inUnit, theClass->mCommands[k], k + 0x4e);
            else if (theFreeSlot < 0)
                theFreeSlot = k;
        }
    } else if (this->mMode == 2) {
        static_cast<EEUIFMGStatusButton*>(this->mOwner->GetControl(kMainGameActionButton1))->SetCommandButton(3);
        this->mOwner->GetControl(kMainGameActionButton1)->SetDisplayMode(kDisplayModeShown);
    }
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
            long theCommand = theObject->mID;
            if (theCommand < 0x32 && theNode->mData->mKind == 3) {
                for (unsigned long n = theFreeSlot; n < 9; n++) {
                    bool theFree = theClass->mCommands[n] < 2 || theClass->mCommands[n] >= 0x32;
                    if (!theFree)
                        continue;
                    this->ShowCommandButton(thePlayer, inUnit, theCommand, n + 0x4e);
                    theFreeSlot++;
                    break;
                }
            } else {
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
    }
    if (theComplex->mUnitClass->mUnitType == kUnitTypeAirport)
        this->ShowSpecialButtons(inUnit);
}
