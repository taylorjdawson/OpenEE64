// C:\EEX\Empire Earth\UI Events\EEUIESinglePlayerLoadEvents.cpp (file name inferred: no __FILE__; class prefixes
// EEUIESPL/SPLE). The single-player load (saved game) screen's events: 0x1e8e7d..0x1e93df, the twin of
// EEUIEScenarioLoadEvents.cpp (the SPE unit ends at 0x1e8e7d; the HotKey unit starts at 0x1e93df). EEUIESPLLoadScreen's
// ctor and dtor are out of line after its first user (Open), the ??_G between them. Unit flags: the exe module set.
#include <windows.h>
#include <mbstring.h>
#include <algorithm>
#include <string>
#include <list>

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
#include "lle/UIListBox.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UILBString.h"
#include "lle/UIFormManager.h"
#include "lle/UResourceFile.h"
#include "lle/UIScrollBar.h"
#include "lle/UIFileListBox.h"
#include "lle/FSRestorable.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/NESynchronousServer.h"
#include "lle/UIEditBox.h"

#include "ee/EmpireEarth.h"
#include "ee/EEModSaveBlock.h"   // DEVIATION: the mods of a saved game
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEServer.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEGameOptions.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEGamePreferences.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEUIESinglePlayerLoadEvents.h"
#include "ee/EEGameState.h"
#include "ee/EEUIEMainScreenEvents.h"   // DEVIATION: the command line's "randommap" (EEUIEMSEStartRandomMap)
#include "ee/EEStringIDs.h"             // DEVIATION: "randommap" (its players' names)
#include "ee/EEDatabaseTables.h"        // DEVIATION: "randommap" (their starting citizens: gWorldTable)

// FUNCTION: EXE 0x5e8e7d
// Fills the saved-game list from the event's folder and extension and preselects the last loaded game or scenario
long EEUIESPLLoadScreen::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    FSFileSpec theDirectory;
    FSPath* thePath = new FSPath;
    UWideString theName;
    UString theVolume(gStartupVolume);
    UString theStartup(gStartupDirectory);
    UIForm* theForm = gUIManager->GetFormByID(kFormSinglePlayerLoadGame);
    unsigned long theIndex = 0;
    UIFileListBox* theList = static_cast<UIFileListBox*>(theForm->GetControl(kSPLoadGameFileListBox));
    if (theList) {
        theList->AddValidExtension(this->mExtension);
        theDirectory.SetVolume(gStartupVolume);
        theDirectory.SetDirectory(gStartupDirectory + this->mDirectory);
        thePath->AddDirectory(theDirectory, true);
        theList->SetSearchPaths(thePath);
        theList->CreateEntries(1);
        theName = gUIManager->mInScenarioEditor ? gLoadScenarioName : gLoadSavedGameName;
        if (theList->FindString(theName, theIndex) == true) {
            theList->ChangeSelectionIndex(theIndex, true, false);
            theList->SetScrollBarCurrentRange(theIndex);
        }
    }
    thePath->Dereference();
    return kErrorOK;
}

// DEVIATION: the saved game's mods question (ee/EEModSaveBlock.h): the load event that asked it, and its Yes
static EEUIESPLELoadFile* sModsEvent;
static UIForm* sModsForm;
static bool sModsAnswered;

static void EEModLoadAnyway(UIForm* inForm)
{
    if (sModsEvent == NULL)
        return;
    sModsAnswered = true;
    sModsEvent->ProcessEvent(sModsForm, NULL);
    sModsAnswered = false;
    sModsEvent->Dereference();
    sModsEvent = NULL;
}

// DEVIATION: not in the original. The loading of the Load button (EEUIESPLELoadFile, below), its own function: the
// command line's "loadgame" starts a saved game with it too (EEUIEMSEOpen)
bool EEStartLoadingSavedGame(FSFileSpec* inFile, UWideString& outError)
{
    if (!EEValidateSaveGameFile(*inFile, outError))
        return false;
    gWorld.GetLobbyOptions().GetLock()->WriteLock();
    gWorld.GetLobbyOptions().SetDefaults();
    gWorld.GetLobbyOptions().SetLoadType(2);
    gWorld.GetLobbyOptions().SetMapType((const char*)inFile->GetFile());
    gWorld.GetLobbyOptions().GetLock()->WriteUnlock();
    gLoadSavedGameName = inFile->GetFile().GetIndexedSubstring(0, inFile->GetFile().GetLength() - 5);
    delete inFile;
    gGameState.mGameOptions.SetIsMultiplayer(false);
    if (gCommunications)
        delete gCommunications;
    gCommunications = new EEServer(UWideString("EEName"), gGamePreferences.mSettings.GetNetworkAdapter(), 0, 0, true, true);
    static_cast<EEServer*>(gCommunications)->StartThreads();
    static_cast<EEServer*>(gCommunications)->SetNumLoadResponses(false);
    gGameStateLoadType = 2;
    static_cast<EEServer*>(gCommunications)->StopPing();
    static_cast<EEServer*>(gCommunications)->SetLoadState(true);
    gCommunications->ProcessLocalUserInput(new EEMStartLoading(1, TMGetTime()), kSlotNone);
    return true;
}

// FUNCTION: EXE 0x5e900e
// Loads the selected saved game: validates it, sets up the lobby options and a new local server and starts loading
// (an invalid file shows the reason; the file spec is freed on every path)
long EEUIESPLELoadFile::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UWideString theMessage;
    UString theName;
    UString theFileName;
    FSFileSpec* theFile = NULL;
    UIFileListBox* theList = static_cast<UIFileListBox*>(inForm->GetControl(kSPLoadGameFileListBox));
    unsigned long theSelection;
    if (theList->GetCurrentSelection(theSelection) == kErrorOK) {
        theName = theList->GetData(theSelection);
        theFileName = theName + this->mExtension;
        if (EEOpenSaveGameFile(theFileName, this->mDirectory, theFile) == kErrorOK && theFile->Open(kFileAccessRead) == kErrorOK) {
            // DEVIATION: a save made with other mods than the ones running is asked about first; Yes comes back
            // here and loads it, No stays on this screen (ee/EEModSaveBlock.h; the game's own Yes / No box). Nothing for a save
            // made without mods while none runs.
            // DEVIATION (AoC as a mod): asked before the file's check, so that a save of the layout of a mod that does
            // not run (ee/EEModSaveLayout.h), which the check refuses, is asked about by its mods as any save is
            std::string theWarning = sModsAnswered ? std::string() : EEModSaveWarning(*theFile);
            sModsAnswered = false;
            if (!theWarning.empty()) {
                delete theFile;
                if (sModsEvent != NULL)
                    sModsEvent->Dereference();
                sModsEvent = this;
                sModsEvent->Reference();
                sModsForm = inForm;
                gUIManager->DisplayQuestion(UWideString(theWarning.c_str()), 1, NULL, EEModLoadAnyway, NULL);
                return kErrorOK;
            }
            // DEVIATION: the loading that stood here is EEStartLoadingSavedGame (the command line's "loadgame" starts
            // a saved game with it too)
            if (!EEStartLoadingSavedGame(theFile, theMessage)) {
                gUIManager->DisplayMessage(theMessage, true, NULL, 0, true);
                delete theFile;     // an invalid file is freed (and closed) too; it leaked
            }
        } else if (theFile != NULL) {
            delete theFile;         // found but not opened: freed too (it leaked)
        }
    }
    return kErrorOK;
}

// FUNCTION: EXE 0x5e92a1
// Posts the event that fills the load screen with saved games from data\Saved Games
long EEUIESPLEOpen::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    UString theExtension;
    UString theDirectory;
    theExtension = gSavedGameExtension;
    theDirectory = UString("data\\") + UString("Saved Games\\");
    UIEvent* theEvent = new EEUIESPLLoadScreen(theExtension, theDirectory);
    gUserInterface->PostEvent(theEvent, NULL);
    theEvent->Dereference();
    return kErrorOK;
}

// FUNCTION: EXE 0x5e9356
// Creates the load-screen fill event for a file extension and folder
// (EEUIESPLLoadScreen's ctor, then its ??_G and dtor)

// FUNCTION: EXE 0x5e9398
// Destroys the load-screen fill event and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x5e93b4
// Destroys the load-screen fill event, releasing its extension and folder strings

// DEVIATION: not in the original. Starts the command line's "randommap" (gCommandLineRandomMap): a local server, the
// lobby's options as a new game starts them (SetDefaults: the last game's options, the first map script) at that map
// size, the local player in slot 0 and a computer in slot 1, then the loading, as the lobby's Start sends it
long EEUIEMSEStartRandomMap::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    long theMapSize = gCommandLineRandomMap;
    gCommandLineRandomMap = -1;
    if (theMapSize < 0)
        return kErrorOK;
    UWideString theHumanName;
    UWideString theComputerName;
    EEGameOptionsPlayer theHuman;
    EEGameOptionsPlayer theComputer;
    gWorld.GetLobbyOptions().GetLock()->WriteLock();
    gGameState.mGameOptions.SetIsMultiplayer(false);
    if (gCommunications != NULL)
        delete gCommunications;
    gCommunications = new EEServer(UWideString("EEName"), gGamePreferences.mSettings.GetNetworkAdapter(), 0, 0, true, true);
    static_cast<EEServer*>(gCommunications)->StartThreads();
    static_cast<EEServer*>(gCommunications)->SetNumLoadResponses(0);
    gWorld.GetLobbyOptions().SetDefaults();
    gWorld.GetLobbyOptions().mMapSize = (unsigned long)theMapSize;
    gResource->GetString(IDS_SE_HUMAN, theHumanName);
    theHuman.mType = 1;
    theHuman.mSlot = 0;
    theHuman.mColor = 0;
    theHuman.mIsLocal = true;
    theHuman.mIsReady = true;
    theHuman.mName = theHumanName;
    theHuman.mStartingCitizens = gWorldTable.GetLongValue(0x30);
    gWorld.GetLobbyOptions().mPlayers[0] = theHuman;
    gResource->GetString(IDS_COMPUTER, theComputerName);
    theComputer.mType = 0;
    theComputer.mSlot = 1;
    theComputer.mColor = 1;
    theComputer.mIsLocal = false;
    theComputer.mIsReady = true;
    theComputer.mName = theComputerName;
    theComputer.mStartingCitizens = gWorldTable.GetLongValue(0x30);
    gWorld.GetLobbyOptions().mPlayers[1] = theComputer;
    static_cast<EEServer*>(gCommunications)->StopPing();
    static_cast<EEServer*>(gCommunications)->SetLoadState(1);
    EESeedGameRandom(TMGetTime());
    long theSeed = gCommandLineRandomSeed >= 0 ? gCommandLineRandomSeed : rand();
    gCommandLineRevealMap = true;
    gCommunications->ProcessLocalUserInput(new EEMStartLoading(1, theSeed), kSlotNone);
    gWorld.GetLobbyOptions().GetLock()->WriteUnlock();
    return kErrorOK;
}
