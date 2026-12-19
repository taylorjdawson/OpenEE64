// TEST ONLY: the in-process UI fixture of the POSIX test driver (tools/harness/posix_game.py). Port addition: the
// Windows harness reaches the same engine methods through its debugger and presentation bridge
// (tools/harness/presentation_bridge.c ui_test); on Linux and macOS there is no such debugger, so the game carries the
// fixture itself. It does nothing unless EE_TEST_UI names a directory (the two hooks at the end of this file: unless
// EE_TEST_SEED / EE_TEST_SYNC are set).
//
// Every 250 ms a thread of its own (with EE_TEST_MP_ROLE, the UI pass instead) takes the UI manager's lock and
//   - writes <dir>/ui-state.txt (atomically: .tmp + rename) in the bridge's format: "form <id> controls <n>",
//     "command <seq>", "pid <pid>", "stack <ids>", "control <i>" (controls with a 0x3f0 trigger event),
//     "combo <i> sel <s> lines <n> a|b|..", "check <i> <0|1>", "list <i> sel <s> lines <n> a|b|.."; plus the
//     game telemetry: "game ms <t> ticks <n> over <0|1> players <n> map <0|1> local <i>" and one
//     "player <i> observer <0|1> result <r> population <n> victory <n>" per world player;
//   - executes the newest line of <dir>/test.command, "<seq> click|select|check|lselect <form> <control> [<k>]",
//     through the controls' own methods (the events go to the application's UI queue, as a player's input does),
//     once per sequence number, only while <form> is on top; the verdict goes to stderr ("TEST UI ...").
#include <windows.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <deque>
#include <vector>
#include <list>
#include <thread>
#include <chrono>
#include <atomic>
#ifndef _WIN32
#include <unistd.h>
#else
#include <process.h>
#endif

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
#include "lle/TSReadWriteLock.h"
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
#include "lle/UIEditBox.h"
#include "lle/UICheckBox.h"
#include "lle/UIRadioButton.h"
#include "lle/FSPath.h"
#include "lle/UIScrollBar.h"
#include "lle/UIFileListBox.h"
#include "lle/UIComboBox.h"
#include "lle/UIBlinkingButton.h"
#include "lle/UIBitmap.h"
#include "lle/UIBackground.h"
#include "lle/NESynchronousServer.h"
#include "lle/FSRestorable.h"
#include "ee/EmpireEarth.h"
#include "ee/EEAction.h"
#include "ee/EEAJoinOrHostAGame.h"
#include "ee/EEModJoin.h"
#include "ee/EEARemovePlayer.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEServer.h"
#include "ee/EEWonNet.h"
#include "ee/EEGameOptions.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEGamePreferences.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEGameVariant.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EEUICPing.h"
#include "ee/EEUIELobbyEvents.h"
#include "ee/EEUIEPostGameSummaryEvents.h"
#include "ee/EEStartingResources.h"
#include "ee/EEStringIDs.h"
#include "ee/EETechTreeTechID.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/EEModManager.h"
#include "ee/EEModOverride.h"
#include "ee/EEModSync.h"
#include "ee/EEUIEWheelZoom.h"
#include "platform/PlatFile.h"
#include "platform/PlatLibrary.h"
#include "ee/EEPhysics.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "ee/EEMap.h"
#include "lle/FSMemoryFile.h"
#include "platform/PlatFile.h"
#include "../Mods/EEModDatabase.h"
#include "../Mods/EEModTable.h"

namespace {

const unsigned long kTriggerEvent = 0x3f0;
unsigned long sLastCommand = 0;

// One direct-IP game per isolated test profile. Only the UI thread touches this state after EETestFixtureStart,
// which precedes EEUserInterface::Run. The network threads only need to know which lobby owns the connection.
std::atomic<bool> sDirectLobby(false);
struct Multiplayer {
    std::string directory;
    const char* role = "invalid";
    std::string phase = "idle";
    const char* error = "none";
    bool host = false;
    unsigned long mods = 0;
    unsigned long computers = 2;
    unsigned humans = 0, ai = 0, ready = 0;
    bool joined = false, canStart = false, startRequested = false;

    void Fail(const char* inWhy)
    {
        phase = "error";
        error = inWhy;
    }

    void Configure(const char* inDirectory, const char* inRole)
    {
        directory = inDirectory;
        host = !strcmp(inRole, "host");
        if (!host && strcmp(inRole, "client"))
            return Fail("role");
        role = host ? "host" : "client";
        const char* port = getenv("EE_TEST_MP_PORT");
        unsigned long base = port ? strtoul(port, NULL, 10) : 0;
        if (!base || base > 65535 || port[strspn(port, "0123456789")])
            return Fail("port");
        const char* count = getenv("EE_TEST_MP_AI");
        if (count) {
            computers = strtoul(count, NULL, 10);
            if (!*count || count[strspn(count, "0123456789")] || computers > 6)
                return Fail("ai");
        }
        // Direct IP has no WON preflight. The driver compares mods on both peers before joining. The engine's
        // direct transfer mode still offers, waits for and seals the real host settings and synced files.
        mods = gModManager.GetModsChecksum();
        if (EEModRunsSimulation() && !getenv("EE_TEST_MOD_JOIN_DIRECT"))
            return Fail("mod-transfer");
    }

    void Observe(UIForm* form)
    {
        if (!form || !sDirectLobby || phase == "error")
            return;
        if (!gCommunications || gCommunications->IsServer() != host)
            return Fail("endpoint");
        // EEMStartLoading sets the human count and session flag before posting the splash. A game requires
        // the actual main game form, a built world and both human players in the agreed order (World is 0).
        bool mainGame = gUIManager->IsFormOnStack(gUIManager->GetFormByID(kFormMainGame));
        if (mainGame || form->GetFormID() == kFormSplash) {
            if (!gCommunications->GetIsMultiplayerSession() || gCommunications->GetNumHumanPlayers() != 2)
                return Fail("session");
            if (!mainGame) {
                phase = "starting";
                return;
            }
            if (phase != "game") {
                gWorld.mLock->ReadLock();
                bool valid = gWorld.mMap && gPhysics && gWorld.GetNumPlayers() == 3 + computers &&
                             gWorld.mCurrentPlayer == (host ? 1 : 2);
                for (unsigned i = 1; valid && i < 3 + computers; ++i)
                    valid = gWorld.GetPlayer(i) && gWorld.GetPlayer(i)->IsHuman() == (i <= 2);
                gWorld.mLock->ReadUnlock();
                if (!valid)
                    return Fail("world");
                phase = "game";
            }
            return;
        }
        if (phase == "game")
            return Fail("left-game");
        if (form->GetFormID() != kFormLobby)
            return;

        // Server assignment and the client's full player updates are asynchronous. Wait for the actual local
        // slot and the open form's handlers. Only change the host's empty rows, through the ordinary combo events.
        unsigned local = host ? 0 : 1;
        UICheckBox* check = dynamic_cast<UICheckBox*>(form->GetControl(12 + local));
        if (!check || !check->GetTriggerEvent(kControlTriggerButtonUp))
            return;
        bool layout = true, allReady = true;
        bool change[16] = {};
        humans = ai = ready = 0;
        gGameOptions.mLock->ReadLock();
        for (unsigned i = 0; i < 16; ++i) {
            const EEGameOptionsPlayer& player = gGameOptions.mPlayers[i];
            if (player.mType == 1) {
                ++humans;
                if (player.mIsReady)
                    ++ready;
            } else if (player.mType == 0)
                ++ai;
            if ((player.mType == 1 || player.mType == 0) && !player.mIsReady)
                allReady = false;
            if (player.mSlot != i || player.mIsLocal != (i == local))
                layout = false;
            if (i < 2) {
                if (player.mType != 1 && !(host && i == 1 && player.mType == 3))
                    layout = false;
            } else if (player.mType != (i < 2 + computers ? 0 : 4)) {
                layout = false;
                change[i] = host && player.mType == 3;
            }
        }
        bool valid = gGameOptions.mIsMultiplayer && !gGameOptions.mLoadType;
        gGameOptions.mLock->ReadUnlock();
        if (!valid)
            return Fail("options");
        joined = layout && humans == 2;
        canStart = joined && allReady;
        if (layout) {
            phase = "lobby";
            return;
        }
        if (phase != "hosting" || humans != 1)
            return;
        for (unsigned i = 2; i < 16; ++i) {
            if (!change[i])
                continue;
            UIComboBox* box = dynamic_cast<UIComboBox*>(form->GetControl(30 + i));
            if (!box || !box->GetTriggerEvent(kControlTriggerSelectionChanged) || !box->GetListBox() ||
                box->GetListBox()->GetLineCount() != 3)
                return;
            box->SetCurrentSelection(i < 2 + computers ? 1 : 2);   // open / computer / closed
        }
    }

    void Command(const char* op, UIForm* form)
    {
        if (phase == "error")
            return;
        if (!strcmp(op, host ? "mp_host" : "mp_join")) {
            if (phase != "idle" || form->GetFormID() != kFormMainMenu)
                return Fail("menu");
            // The direct action reads the last random map options. Start both isolated profiles from engine
            // defaults. The host distributes the options and start seed in the ordinary communications stream.
            EEGameOptions defaults;
            defaults.SetDefaults();
            gGamePreferences.GetSettings().mGameOptions = defaults;
            sDirectLobby = true;
            phase = host ? "hosting" : "joining";
            EEAction* action = new EEAJoinOrHostAGame(host ? 0 : 2, UWideString(host ? "TestHost" : "TestClient"),
                                                     UWideString(host ? "LocalTest" : "127.0.0.1"));
            gUserInterface->PostAction(action);
            action->Dereference();
            return;
        }
        if (phase != "lobby" || startRequested || !joined || form->GetFormID() != kFormLobby)
            return Fail("lobby");
        if (!strcmp(op, "mp_ready")) {
            UICheckBox* check = dynamic_cast<UICheckBox*>(form->GetControl(host ? 12 : 13));
            if (!check || !check->GetTriggerEvent(kControlTriggerButtonUp))
                return Fail("ready-control");
            check->SetChecked(true);
            if (!check->GetIsChecked())
                return Fail("ready-disabled");
            // SetChecked fires Checked. The lobby handles ButtonUp, which sends the guaranteed ready messages.
            check->FireTriggerEvent(kControlTriggerButtonUp);
        } else if (host && !strcmp(op, "mp_start")) {
            UIControl* start = form->GetControl(kLobbyStartGameButton);
            if (!canStart || !start || !start->GetTriggerEvent(kControlTriggerButtonUp))
                return Fail("start");
            // EEUIELEStart runs LobbyCheckStart (including mod overrides) and sends EEMStartLoading.
            startRequested = true;
            start->FireTriggerEvent(kControlTriggerButtonUp);
        } else
            Fail("command");
    }
} sMP;

void PrintText(FILE* outFile, const char* inText)
{
    for (int k = 0; inText && inText[k] && k < 80; k++) {
        unsigned char c = (unsigned char)inText[k];
        if (c < 0x20 || c >= 0x7f || c == '|' || c == '\\')
            fprintf(outFile, "\\x%02x", c);
        else
            fputc(c, outFile);
    }
}

void PrintLines(FILE* outFile, const UILBString* inList)
{
    unsigned long theLines = inList ? inList->GetLineCount() : 0;
    for (unsigned long k = 0; k < theLines && k < 64; k++) {
        fputc(k ? '|' : ' ', outFile);
        PrintText(outFile, (const char*)inList->GetData(k));
    }
    fputc('\n', outFile);
}

void WriteTelemetry(FILE* outFile)
{
    EEPhysics* thePhysics = gPhysics;
    unsigned long thePlayers = gWorld.GetNumPlayers();
    fprintf(outFile, "game ms %ld ticks %lu over %d players %lu map %d local %ld\n",
            thePhysics ? (long)thePhysics->mGameTime : -1L, thePhysics ? (unsigned long)thePhysics->mNumTicksDone : 0UL,
            thePhysics ? (int)thePhysics->mGameOver : 0, thePlayers, gWorld.mMap != NULL ? 1 : 0,
            (long)gWorld.mCurrentPlayer);
    for (unsigned long i = 0; i < thePlayers && i < 17; i++) {
        EEPlayer* thePlayer = gWorld.GetPlayer(i);
        if (thePlayer)
            fprintf(outFile, "player %lu observer %d result %lu population %ld victory %ld\n", i,
                    (int)thePlayer->mObserverMode, (unsigned long)thePlayer->mGameResult,
                    (long)thePlayer->mPopulationCount, (long)thePlayer->mEndOfGameCount);
    }
}

void Execute(const std::string& inDirectory, UIForm* inForm, unsigned long inFormID)
{
    FILE* theCommand = fopen((inDirectory + "/test.command").c_str(), "r");
    if (!theCommand)
        return;
    char theLine[200] = {0};
    bool theRead = fgets(theLine, sizeof(theLine), theCommand) != NULL;
    fclose(theCommand);
    if (!theRead)
        return;
    unsigned long theSeq = 0, a = 0, b = 0, c = 0;
    char theOp[32] = {0};
    int theFields = sscanf(theLine, "%lu %31s %lu %lu %lu", &theSeq, theOp, &a, &b, &c);
    if (theFields < 4 || theSeq <= sLastCommand)
        return;
    sLastCommand = theSeq;
    if (!sMP.directory.empty() && !strncmp(theOp, "mp_", 3)) {
        sMP.Command(theOp, inForm);
        return;
    }
    const char* theVerdict = "rejected";
    UIControl* theControl = (a == inFormID && b < inForm->GetControlCount()) ? inForm->GetControl(b) : NULL;
    if (theControl && !strcmp(theOp, "click") && theControl->GetTriggerEvent(kTriggerEvent)) {
        if (UIRadioButton* theRadio = dynamic_cast<UIRadioButton*>(theControl))
            theRadio->Check();
        theControl->FireTriggerEvent(kTriggerEvent);
        theVerdict = "triggered";
    } else if (theControl && !strcmp(theOp, "click") && dynamic_cast<UIRadioButton*>(theControl)) {
        // a radio button with no event of its own (the scenario editor's tabs): its Check does the work
        static_cast<UIRadioButton*>(theControl)->Check();
        theVerdict = "radio-checked";
    } else if (theControl && !strcmp(theOp, "select") && theFields >= 5) {
        UIComboBox* theCombo = dynamic_cast<UIComboBox*>(theControl);
        if (theCombo && theCombo->GetListBox() && c < theCombo->GetListBox()->GetLineCount()) {
            theCombo->SetCurrentSelection(c);
            theVerdict = "selected";
        }
    } else if (theControl && !strcmp(theOp, "check") && theFields >= 5) {
        if (UICheckBox* theCheck = dynamic_cast<UICheckBox*>(theControl)) {
            theCheck->SetChecked(c != 0);
            theVerdict = "checked";
        }
    } else if (theControl && !strcmp(theOp, "lselect") && theFields >= 5) {
        UILBString* theList = dynamic_cast<UILBString*>(theControl);
        if (theList && c < theList->GetLineCount()) {
            theList->ChangeSelectionIndex(c, true, false);
            theVerdict = "list-selected";
        }
    }
    fprintf(stderr, "TEST UI %s %s control %lu value %lu on form %lu (seq %lu, top form %lu)\n", theVerdict, theOp, b, c,
            a, theSeq, inFormID);
}

void Poll(const std::string& inDirectory)
{
    UIManager* theManager = gUIManager;
    if (!theManager)
        return;
    theManager->LockUIForCopyData();
    UIForm* theForm = theManager->GetCurrentForm();
    std::string theTemporary = inDirectory + "/ui-state.tmp";
    FILE* theState = fopen(theTemporary.c_str(), "w");
    if (theState) {
        unsigned long theFormID = theForm ? theForm->GetFormID() : 0;
        unsigned long theCount = theForm ? theForm->GetControlCount() : 0;
        fprintf(theState, "form %lu controls %lu\n", theFormID, theCount);
        fprintf(theState, "command %lu\n", sLastCommand);
        if (!sMP.directory.empty()) {
            sMP.Observe(theForm);
            fprintf(theState, "mp role %s phase %s humans %u ai %u ready %u error %s mods %lu\n",
                    sMP.role, sMP.phase.c_str(), sMP.humans, sMP.ai, sMP.ready, sMP.error, sMP.mods);
        }
#ifdef _WIN32
        fprintf(theState, "pid %lu\n", (unsigned long)_getpid());
#else
        fprintf(theState, "pid %lu\n", (unsigned long)getpid());
#endif
        fprintf(theState, "stack");
        for (unsigned long i = 0; i < theManager->GetFormCount() && i < 64; i++) {
            UIForm* theStacked = theManager->GetStackedForm(i);
            if (theStacked)
                fprintf(theState, " %lu", theStacked->GetFormID());
        }
        fprintf(theState, "\n");
        for (unsigned long i = 0; i < theCount && i < 2000; i++) {
            UIControl* theControl = theForm->GetControl(i);
            if (!theControl)
                continue;
            if (theControl->GetTriggerEvent(kTriggerEvent))
                fprintf(theState, "control %lu event-rva 0\n", i);   // the bridge format (no RVA here)
            if (dynamic_cast<UIRadioButton*>(theControl))
                fprintf(theState, "radio %lu id %lu\n", i, (unsigned long)theControl->GetId());
            if (UIComboBox* theCombo = dynamic_cast<UIComboBox*>(theControl)) {
                unsigned long theSelection = 0xffffffffUL;
                theCombo->GetCurrentSelection(theSelection);
                const UILBString* theList = theCombo->GetListBox();
                fprintf(theState, "combo %lu sel %ld lines %lu", i, (long)(int32_t)theSelection,
                        theList ? theList->GetLineCount() : 0UL);
                PrintLines(theState, theList);
            } else if (UICheckBox* theCheck = dynamic_cast<UICheckBox*>(theControl)) {
                fprintf(theState, "check %lu %d\n", i, theCheck->GetIsChecked() ? 1 : 0);
            } else if (UILBString* theList = dynamic_cast<UILBString*>(theControl)) {
                unsigned long theSelection = 0xffffffffUL;
                theList->GetCurrentSelection(theSelection);
                fprintf(theState, "list %lu sel %ld lines %lu", i, (long)(int32_t)theSelection, theList->GetLineCount());
                PrintLines(theState, theList);
            }
        }
        WriteTelemetry(theState);
        fclose(theState);
        rename(theTemporary.c_str(), (inDirectory + "/ui-state.txt").c_str());
        if (theForm)
            Execute(inDirectory, theForm, theFormID);
    }
    theManager->UnlockUIForCopyData();
}

}   // namespace

#ifdef __APPLE__
__attribute__((visibility("hidden")))
#endif
bool EETestFixtureDirectLobby()
{
    return sDirectLobby;
}

// RunPass, after the UI has consumed its events and actions. No detached worker touches multiplayer controls.
#ifdef __APPLE__
__attribute__((visibility("hidden")))
#endif
void EETestFixtureMultiplayerPass()
{
    if (sMP.directory.empty())
        return;
    typedef std::chrono::steady_clock Clock;
    static Clock::time_point next;
    static bool polling = false;
    if (polling || Clock::now() < next)
        return;
    polling = true;
    Poll(sMP.directory);
    next = Clock::now() + std::chrono::milliseconds(250);
    polling = false;
}

extern long gU531CF0;                       // EEPhysics.cpp: the count of input messages processed
extern unsigned long& gContinentManagerChecksum;

// Pins a game's start seed to EE_TEST_SEED when that is set (EEMStartLoading::Execute, before it seeds the random
// generator): the Windows harness's --seed, from inside the game
void EETestFixtureSeed(int32_t& ioSeed)
{
    const char* theSeed = getenv("EE_TEST_SEED");
    if (!theSeed || !*theSeed)
        return;
    fprintf(stderr, "TEST seed pin: %ld -> %s\n", (long)ioSeed, theSeed);
    ioSeed = (int32_t)strtol(theSeed, NULL, 10);
}

// EE_TEST_MOD_SYNC_LOOPBACK: as a game is made, its join package (its mods' settings and synced files) sent to a
// joining player over a lossy channel of the test's own and put together on his side, in this one process
// (ee/EEModSync.h EEModSyncLoopback, ee/EEModJoinWire.h EEModJoinSimulate); the result goes to stderr and
// Mods\mods.log (EEModSealSyncedFiles calls it once the game's files stand)
void EETestFixtureModSyncLoopback()
{
    if (getenv("EE_TEST_MOD_SYNC_LOOPBACK") == NULL)
        return;
    std::string theReport;
    const bool theOK = EEModSyncLoopback(theReport);
    fprintf(stderr, "TEST mod sync loopback: %s: %s\n", theOK ? "passed" : "FAILED", theReport.c_str());
    gModManager.Log("TEST synced files loopback: %s: %s", theOK ? "passed" : "FAILED", theReport.c_str());
}

// EE_TEST_LOCKSTEP: the server issues a communications turn only when the simulation has run every tick of the
// turns before (the Windows harness's --lockstep, from inside the game; timing only, no game state is written).
// Without it the turn a message lands in that the simulation posts to itself (a finished granary's replant order)
// depends on how far the server's clock is ahead, which differs from run to run and from machine to machine. The
// server calls this before it sends a communications tick (gNETestTurnGate, NESynchronousServer.cpp).
extern void (*gNETestTurnGate)(NESynchronousServer* inServer);

static void LockstepGate(NESynchronousServer* inServer)
{
    while (gPhysics && !gPhysics->mGameOver &&
           (long)(inServer->GetCurrentPhysicsTick() - (unsigned long)gPhysics->mNumTicksDone) > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

// A save pinned to a tick (the Windows harness's --save-pinned on this build; TEST ONLY): when EE_TEST_SAVE_AT_PT names
// a tick, the first tick at or past it queues the save request a player's Save Game queues (EEMLoadOrSaveGame, quiet,
// as EEMLoadOrSaveGame::Execute queues it), so the game's own EEPhysics::ServeLoadSaveRequests writes it at the next
// communications turn's start, as it writes a player's: <startup>data\Saved Games\<EE_TEST_SAVE_NAME or harness>.ees.
// No screen opens and the game does not pause. With EE_TEST_LOCKSTEP the turns fall on the same ticks in every run, so
// the save is of the same tick in every run and in both builds. stderr: "TEST save-pinned at PT <n> as <file>".
extern UString gSavedGameExtension;           // ".ees" (Empire Earth.cpp)
static void EETestFixturePinnedSave()
{
    static long sAt = -2;
    if (sAt == -2) {
        const char* theAt = getenv("EE_TEST_SAVE_AT_PT");
        sAt = theAt && *theAt ? atol(theAt) : -1;
    }
    if (sAt < 0 || gPhysics == NULL || (long)gPhysics->mNumTicksDone < sAt || !gCommunications->IsServer())
        return;
    sAt = -1;
    const char* theName = getenv("EE_TEST_SAVE_NAME");
    // (operator+: a UString holds what its capacity allows, and += leaves what does not fit out)
    UString theFile = UString(theName && *theName ? theName : "harness") + gSavedGameExtension;
    NEMessage* theSave = new EEMLoadOrSaveGame(UWideString((const char*)theFile), TMGetTime(), 0, 1,
                                               gCommunications->GetNumberOfCTsProcessedInPhysics(), 0);
    gPhysics->QueueMessage(theSave);
    theSave->Dereference();
    fprintf(stderr, "TEST save-pinned at PT %lu as %s\n", (unsigned long)gPhysics->mNumTicksDone,
            (const char*)theFile);
}

// Writes one line per physics tick to the file EE_TEST_SYNC names, when that is set (EEPhysics::Tick, before the
// tick changes anything): "<ticks done> <current tick> <random seed> <units> <checksum> <continents> <inputs> <lead>".
// <checksum> is the game's own out-of-synch checksum of all it covers (flags 0x7f: the units with their positions,
// goals and area effects, air traffic, the map, the calamities) less the count of input messages it adds, which is
// wall-clock timing, as is <lead> (the server's physics tick less the ticks done); the continent manager's checksum
// is apart. 32 bits each, so the lines are the same where long is 64-bit: two builds that play the same game write
// the same first six columns. At the ticks listed in EE_TEST_SYNC_DUMP (comma separated) the game also writes its
// out-of-synch dump (OOS <date>.log in the data root: every unit by member), which ends a recording.
void EETestFixtureTick()
{
    EETestFixturePinnedSave();
    static FILE* sFile = NULL;
    static unsigned long sPairTicks = 0;
    static bool sTried = false;
    if (!sTried) {
        sTried = true;
        // Sample the same half-open interval on each local peer. Wall-clock shutdown
        // can be several ticks apart. Never truncate either log after comparison.
        const char* theLimit = getenv("EE_TEST_MP_TICKS");
        if (theLimit && getenv("EE_TEST_UI") && getenv("EE_TEST_MP_ROLE") && getenv("EE_TEST_MP_PORT"))
            sPairTicks = strtoul(theLimit, NULL, 10);
        const char* theName = getenv("EE_TEST_SYNC");
        if (theName && *theName)
            sFile = fopen(theName, "w");
        if (sFile)
            fprintf(stderr, "TEST sync log on %s\n", theName);
    }
    if (!sFile)
        return;
    EEPhysics* thePhysics = gPhysics;
    if (sPairTicks && (unsigned long)thePhysics->mNumTicksDone >= sPairTicks)
        return;
    unsigned long theUnits = 0;
    for (RTSUnit* theUnit = gWorld.mUnits.mFirst; theUnit != NULL; theUnit = theUnit->mTileNode->mNext)
        theUnits++;
    bool theDump = false;
    const char* theList = getenv("EE_TEST_SYNC_DUMP");
    while (theList && *theList) {
        char* theEnd;
        if (strtoul(theList, &theEnd, 10) == (unsigned long)thePhysics->mNumTicksDone && theEnd != theList)
            theDump = true;
        theList = *theEnd == ',' ? theEnd + 1 : NULL;
    }
    // (EE_TEST_SYNC_FLAGS: other flags, hexadecimal. A recording of the original holds ffff, but the map's part is one
    // 64 x 64 window, the next one at every call, and the recorder calls more often than once a tick: with the map's
    // flag 4 left out (fffb) the line ends with every window's sum instead, a whole round, so the next tick starts
    // at the same window)
    const char* theFlagsText = getenv("EE_TEST_SYNC_FLAGS");
    unsigned long theFlags = theFlagsText && *theFlagsText ? strtoul(theFlagsText, NULL, 16) : 0x7f;
    uint32_t theChecksum = (uint32_t)(thePhysics->GetOutOfSynchChecksum(theDump, theFlags) - (unsigned long)gU531CF0);
    long theLead = gCommunications && gCommunications->IsServer() == true
        ? (long)(static_cast<NESynchronousServer*>(gCommunications)->GetCurrentPhysicsTick() - thePhysics->mNumTicksDone) : 0;
    fprintf(sFile, "%lu %lu %08x %lu %08x %08x %ld %ld", (unsigned long)thePhysics->mNumTicksDone,
            (unsigned long)thePhysics->mCurrentTick, (unsigned)(uint32_t)thePhysics->mRandom.GetSeed(), theUnits,
            (unsigned)theChecksum, (unsigned)(uint32_t)gContinentManagerChecksum, (long)gU531CF0, theLead);
    if (theFlagsText && *theFlagsText && !(theFlags & 4) && gWorld.mMap) {
        unsigned long theStart = gWorld.mMap->mChecksumCursor;
        long theWindows = 0;
        do {
            fprintf(sFile, " %08x", (unsigned)(uint32_t)gWorld.mMap->ComputeChecksum());
        } while (gWorld.mMap->mChecksumCursor != theStart && ++theWindows < 64);
    }
    fprintf(sFile, "\n");
    fflush(sFile);
}

// One line of the replay's report: to stderr, and to the debugger (the Windows harness reads the game there)
static void ReplayReport(const char* inFormat, ...)
{
    char theText[400];
    va_list theArguments;
    va_start(theArguments, inFormat);
    vsnprintf(theText, sizeof(theText), inFormat, theArguments);
    va_end(theArguments);
    fputs(theText, stderr);
#ifdef _WIN32
    OutputDebugStringA(theText);
#endif
}

// EE_TEST_REPLAY names a file of recorded inputs: the commands a player gave in a session on another copy of the game
// are given again here, each on the physics tick it was executed on there. One input per line, in order:
// "<physics tick> msg <hex of the exported message>", or "<physics tick> umsg <hex>" for an input that was executed
// between two ticks (a civilization bought on its screen). Before the server sends the communications tick that
// starts at an input's physics tick (gNETestTurnGate; with the lockstep the simulation has then run every tick sent
// so far), the message is rebuilt and handed to the server as the user interface hands a player's
// (ProcessLocalUserInput: it gets the host's selection number, a selection runs at once), so it is executed with that
// tick's inputs; a umsg is executed there and then. Inputs whose tick has passed are reported ("TEST replay late").
static bool sReplayShiftHeld = false;
static bool sReplayLockstep = false;

static void ReplayGate(NESynchronousServer* inServer)
{
    struct Input {
        unsigned long mTick;
        bool mBetweenTicks;
        std::string mBytes;
    };
    static std::deque<Input> sInputs;
    static bool sLoaded = false;
    static unsigned long sDone = 0;
    static unsigned long sLate = 0;
    if (sReplayLockstep)
        LockstepGate(inServer);
    if (!sLoaded) {
        const char* theName = getenv("EE_TEST_REPLAY");
        FILE* theFile = fopen(theName, "r");
        if (!theFile)
            return;
        static char sLine[20000];
        while (fgets(sLine, sizeof(sLine), theFile)) {
            unsigned long theTick;
            char theKind[8];
            int theStart = 0;
            if (sscanf(sLine, "%lu %7s %n", &theTick, theKind, &theStart) < 2 || theStart == 0)
                continue;
            Input theInput;
            theInput.mTick = theTick;
            theInput.mBetweenTicks = strcmp(theKind, "umsg") == 0;
            for (const char* theHex = sLine + theStart; isxdigit((unsigned char)theHex[0]) && isxdigit((unsigned char)theHex[1]); theHex += 2) {
                char theByte[3] = {theHex[0], theHex[1], 0};
                theInput.mBytes.push_back((char)strtoul(theByte, NULL, 16));
            }
            if (theInput.mBytes.size() >= 4)
                sInputs.push_back(theInput);
        }
        fclose(theFile);
        sLoaded = true;
        ReplayReport("TEST replay on %s: %lu inputs\n", theName, (unsigned long)sInputs.size());
    }
    if (sInputs.empty() || !gPhysics || !gCommunications || gCommunications->IsServer() != true)
        return;
    unsigned long theTick = inServer->GetCurrentPhysicsTick();
    while (!sInputs.empty() && sInputs.front().mTick <= theTick) {
        Input& theInput = sInputs.front();
        unsigned char theType = (unsigned char)theInput.mBytes[1];
        NEMessage* theMessage = NEMessage::ConvertMemoryToMessage((unsigned char*)&theInput.mBytes[0]);
        if (theInput.mTick < theTick || theMessage == NULL) {
            sLate++;
            ReplayReport("TEST replay late: type %u of physics tick %lu at %lu%s\n", (unsigned)theType, theInput.mTick, theTick,
                         theMessage ? "" : " (not built)");
        }
        if (theMessage != NULL) {
            // (the user interface's lock, as its thread holds while it hands a player's input: a selection runs at
            // once and rebuilds the map's area outlines, which the graphics thread copies under this lock)
            if (gUIManager != NULL)
                gUIManager->LockUIForCopyData();
            if (theInput.mBetweenTicks) {
                theMessage->Execute();
                theMessage->Dereference();
                if (gUIManager != NULL)
                    gUIManager->UnlockUIForCopyData();
                // (a save request, the recorded session's autosave: the physics thread serves it between ticks, so
                // the next communications tick waits for that; a save restarts every computer player's manager timer)
                while (theType == kMessageLoadOrSaveGame && gPhysics->mLoadSaveRequests.size() > 0)
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            } else {
                // (the recorded player held Shift from Enter Shift Mode to Exit Shift Mode: EETestFixtureReplayInputs)
                if (theType == kMessageEnterShiftMode)
                    sReplayShiftHeld = true;
                else if (theType == kMessageExitShiftMode)
                    sReplayShiftHeld = false;
                gCommunications->ProcessLocalUserInput(theMessage, kSlotNone);
                if (gUIManager != NULL)
                    gUIManager->UnlockUIForCopyData();
            }
            sDone++;
        }
        sInputs.pop_front();
        if (sInputs.empty())
            ReplayReport("TEST replay finished at physics tick %lu: %lu inputs given, %lu late\n", theTick, sDone, sLate);
    }
}

// The replay's part in EEPhysics::DrainInput (for each physics tick message, before its inputs are executed; nothing
// unless EE_TEST_REPLAY is set): while the recorded player held Shift no key is down here, so EEPhysics::CheckShiftMode
// posts an Exit Shift Mode of its own every 4 s of game time. Those are dropped from the tick's inputs (the recorded
// one, given after the hold ends, ends the mode). Returns the number of inputs left.
unsigned long EETestFixtureReplayInputs(std::deque<NEMessage*>& ioMessages, unsigned long inCount)
{
    if (!sReplayShiftHeld)
        return inCount;
    unsigned long theCount = 0;
    for (unsigned long i = 0; i < inCount; i++) {
        if (ioMessages[theCount]->GetType() == kMessageExitShiftMode) {
            ioMessages[theCount]->Dereference();
            ioMessages.erase(ioMessages.begin() + theCount);
        } else
            theCount++;
    }
    return theCount;
}

// TEST ONLY: EE_TEST_MOD_TABLES names a folder (made when it is not there) that gets every table the running mods
// serve the game in place of its own file (EEModDatabase::FindFile), as <stem>.dat, byte for byte (EERun, after the
// engine is initialised: the mods' scripts have run)
static void EETestFixtureDumpModTables()
{
    const char* theFolder = getenv("EE_TEST_MOD_TABLES");
    if (!theFolder || !*theFolder)
        return;
    PlatCreateDirectory(theFolder);
    unsigned long theCount = 0;
    for (unsigned long i = 0; EEModTable::GetTableName(i) != NULL; i++) {
        std::string theStem = EEModTable::GetTableName(i);
        FSFileSpec* theFile = NULL;
        if (!gModDatabase.FindFile(UString(("db\\" + theStem + ".dat").c_str()), theFile))
            continue;
        FSMemoryFile* theMemory = dynamic_cast<FSMemoryFile*>(theFile);
        if (theMemory == NULL) {   // (the mods serve a table from memory: anything else is not one of theirs)
            delete theFile;
            continue;
        }
        unsigned long theLength = 0;
        theMemory->GetLength(theLength);
        FILE* theOut = PlatFOpen((std::string(theFolder) + "\\" + theStem + ".dat").c_str(), "wb");
        if (theOut != NULL) {
            if (theLength > 0)
                fwrite(theMemory->GetData(), 1, theLength, theOut);
            fclose(theOut);
            theCount++;
        }
        delete theFile;
    }
    fprintf(stderr, "TEST mod tables: %lu written to %s\n", theCount, theFolder);
}

// Starts the fixture's thread when EE_TEST_UI names a directory (EERun, after the engine is initialised)
void EETestFixtureStart()
{
    EETestFixtureDumpModTables();
    const char* theLockstep = getenv("EE_TEST_LOCKSTEP");
    if (theLockstep && *theLockstep && *theLockstep != '0') {
        sReplayLockstep = true;
        gNETestTurnGate = LockstepGate;
        fputs("TEST lockstep on", stderr);
        fputc(10, stderr);
    }
    const char* theReplay = getenv("EE_TEST_REPLAY");
    if (theReplay && *theReplay)
        gNETestTurnGate = ReplayGate;   // (it keeps the lockstep when that is on too)
    const char* theDirectory = getenv("EE_TEST_UI");
    if (!theDirectory || !*theDirectory)
        return;
    if (const char* theRole = getenv("EE_TEST_MP_ROLE")) {
        sMP.Configure(theDirectory, theRole);
        return;
    }
    std::string theCopy(theDirectory);
    fprintf(stderr, "TEST UI fixture on %s\n", theCopy.c_str());
    std::thread([theCopy]() {
        for (;;) {
            Poll(theCopy);
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    }).detach();
}

// The tech tree's logs. EE_TEST_START_DUMP names a file that gets every tech's state after the start's research
// (EETechTree::ResearchToEpoch) and a line for every epoch a player researches; EE_TEST_PREREQUISITES logs, in the
// mods' log, what a researched tech did to each tech a mod's script told of it (EETechTree::TellModDependents).
static FILE* OpenStartDump()
{
    static const char* sPath = getenv("EE_TEST_START_DUMP");
    return sPath != NULL ? fopen(sPath, "ab") : NULL;
}

void EETestFixtureLogStartState(EETechTree& inTree, long inEpoch)
{
    FILE* theFile = OpenStartDump();
    if (theFile == NULL)
        return;
    std::vector<long> theIDs;
    inTree.GetNodeIDs(theIDs);
    for (unsigned long i = 0; i < theIDs.size(); i++) {
        EETechTreeNode* theNode = inTree.Get(theIDs[i]);
        if (theNode == NULL)
            continue;
        std::string theFlags;
        for (unsigned long k = 0; k < theNode->mPrerequisiteFlags.size(); k++)
            theFlags += theNode->mPrerequisiteFlags[k] ? '1' : '0';
        fprintf(theFile, "start %ld player %ld tech %ld available %d researched %d obsolete %d flags %s epoch %ld outside %d\n", inEpoch,
                (long)inTree.mPlayerIndex, theIDs[i], (int)theNode->mIsAvailable, (int)theNode->mIsResearched,
                (int)theNode->mIsObsolete, theFlags.c_str(), theNode->mEpoch, (int)theNode->mData->IsOutsideEpochs());
    }
    fclose(theFile);
}

void EETestFixtureLogEpochResearched(EETechTree& inTree, long inEpoch)
{
    FILE* theFile = OpenStartDump();
    if (theFile == NULL)
        return;
    fprintf(theFile, "epoch researched: player %ld number %ld stable id %ld\n", (long)inTree.mPlayerIndex, inEpoch, EEEpochStableID(inEpoch));
    fclose(theFile);
}

void EETestFixtureLogTold(EETechTree& inTree, long inTech, long inPrerequisite)
{
    static const bool sIsLogged = getenv("EE_TEST_PREREQUISITES") != NULL;
    EETechTreeNode* theNode = sIsLogged ? inTree.Get(inTech) : NULL;
    if (theNode == NULL)
        return;
    unsigned long theMet = 0;
    for (unsigned long k = kPrerequisiteFirst; k < theNode->mPrerequisiteFlags.size(); k++)
        theMet += theNode->mPrerequisiteFlags[k] ? 1 : 0;
    gModManager.Log("TEST ONLY: player %ld tech %ld told of %ld: %lu of %lu prerequisites met, %s", (long)inTree.mPlayerIndex,
                    inTech, inPrerequisite, theMet, (unsigned long)theNode->mData->mPrerequisites.size(),
                    theNode->mIsAvailable ? "available" : "not available");
}

// TEST ONLY: the native probe's partner (tests/native_probe/NativeProbe.cpp, a mod's module built by tools/build.py
// --native-mod): the game's side of what the module hands over and takes. Called by the probe only, through the
// table EETestFixtureNativeModule hands it: the exe does not export this unit's names (tools/game_exports.py).
void* EETestNativeProbeAllocate(unsigned long inSize)
{
    return malloc(inSize);
}

void EETestNativeProbeFree(void* inBlock)
{
    free(inBlock);
}

std::string* EETestNativeProbeNewString(unsigned long inLength)
{
    return new std::string(inLength, 'g');
}

void EETestNativeProbeDeleteString(std::string* inText)
{
    delete inText;
}

// The game's own malloc, free, operator new, sized operator delete, fwrite and __stdio_common_vfprintf
void EETestNativeProbeRuntime(void** outAddresses, unsigned long inCount)
{
    void* (*theNew)(size_t) = &::operator new;
    void (*theDelete)(void*, size_t) = &::operator delete;
#ifdef _WIN32
    void* thePrint = (void*)&__stdio_common_vfprintf;   // (what the UCRT's inline fprintf calls)
#else
    void* thePrint = (void*)&vfprintf;
#endif
    void* theAddresses[6] = {(void*)&malloc, (void*)&free, (void*)theNew, (void*)theDelete, (void*)&fwrite, thePrint};
    for (unsigned long i = 0; i < inCount && i < 6; i++)
        outAddresses[i] = theAddresses[i];
}

FILE* EETestNativeProbeOpen(const std::string& inPath)
{
    return PlatFOpen(inPath.c_str(), "wb");
}

// Closes the file the probe wrote and reads it back -> its size, its first line into outFirstLine
long EETestNativeProbeClose(FILE* inFile, const std::string& inPath, std::string& outFirstLine)
{
    fclose(inFile);
    FILE* theFile = PlatFOpen(inPath.c_str(), "rb");
    if (theFile == NULL)
        return -1;
    char theLine[256] = {0};
    if (fgets(theLine, sizeof(theLine), theFile) != NULL)
        outFirstLine.assign(theLine, strcspn(theLine, "\r\n"));
    fseek(theFile, 0, SEEK_END);
    long theSize = ftell(theFile);
    fclose(theFile);
    return theSize;
}

// The probe's object of a game class: cast to the game's class, its virtual called, deleted -> what it gave
long EETestNativeProbeTake(UIEvent* inEvent, bool& outIsZoom)
{
    outIsZoom = dynamic_cast<EEUIEWheelZoom*>(inEvent) != NULL;
    long theResult = inEvent->ProcessEvent(NULL, NULL);
    delete inEvent;
    return theResult;
}

UIEvent* EETestNativeProbeMake()
{
    return new EEUIEWheelZoom;
}

UResourceFile* EETestNativeProbeResource()
{
    return gResource;
}

// The partners by name -> NULL for another
static void* EETestFixtureNativeProbeFind(const char* inName)
{
    static const struct {
        const char* mName;
        void* mAddress;
    } kPartners[] = {
        {"EETestNativeProbeAllocate", (void*)&EETestNativeProbeAllocate},
        {"EETestNativeProbeFree", (void*)&EETestNativeProbeFree},
        {"EETestNativeProbeNewString", (void*)&EETestNativeProbeNewString},
        {"EETestNativeProbeDeleteString", (void*)&EETestNativeProbeDeleteString},
        {"EETestNativeProbeRuntime", (void*)&EETestNativeProbeRuntime},
        {"EETestNativeProbeOpen", (void*)&EETestNativeProbeOpen},
        {"EETestNativeProbeClose", (void*)&EETestNativeProbeClose},
        {"EETestNativeProbeTake", (void*)&EETestNativeProbeTake},
        {"EETestNativeProbeMake", (void*)&EETestNativeProbeMake},
        {"EETestNativeProbeResource", (void*)&EETestNativeProbeResource},
    };
    for (size_t i = 0; i < sizeof(kPartners) / sizeof(kPartners[0]); i++) {
        if (strcmp(kPartners[i].mName, inName) == 0)
            return kPartners[i].mAddress;
    }
    return NULL;
}

// A native module loaded, before its EEModMain (Mods/EEModNative.cpp): with EE_TEST_NATIVE_PROBE set, a module that
// exports EETestNativeProbePartners (the probe) gets the partners' table through it
void EETestFixtureNativeModule(PlatLibrary* inLibrary)
{
    if (getenv("EE_TEST_NATIVE_PROBE") == NULL)
        return;
    typedef void (*Partners)(void* (*inFind)(const char* inName));
    Partners thePartners = (Partners)PlatLibrarySymbol(inLibrary, "EETestNativeProbePartners");
    if (thePartners != NULL)
        thePartners(EETestFixtureNativeProbeFind);
}

// TEST ONLY: the override probe's marked functions (tests/override_probe/OverrideProbe.cpp, a mod's module that
// overrides each of them; ee/EEModOverride.h), one of each form: a free function, a constructor, a member function
// and a virtual method. Each gives what the game's own text computes here; the probe's overrides call that text
// through its F$base and change the result by the amounts EETestFixtureOverrideProbe expects. A second probe
// (tests/override_probe_over) lays its own overrides over the first's and calls them through its F$next.
EE_OVERRIDABLE(simulation)
long EETestOverrideProbeFree(long inValue)
{
    return inValue * 2 + 1;
}

class EETestOverrideProbe {
public:
    EETestOverrideProbe(long inValue);
    virtual ~EETestOverrideProbe() {}
    long Get() const;
    virtual long Add(long inValue);

    long mValue;
};

EE_OVERRIDABLE(simulation)
EETestOverrideProbe::EETestOverrideProbe(long inValue)
{
    this->mValue = inValue;
}

EE_OVERRIDABLE(ai)
long EETestOverrideProbe::Get() const
{
    return this->mValue;
}

EE_OVERRIDABLE(presentation)
long EETestOverrideProbe::Add(long inValue)
{
    return this->mValue + inValue;
}

// One probe's line in Mods\mods.log: what it gave, against what the game's own text gives and what the probes'
// overrides give (inLayers: how many mods' overrides lie over the function, 0 none)
static void EETestFixtureOverrideProbeSay(const char* inWhat, long inGot, long inOwn, long inOverridden, long inLayers)
{
    long theWanted = inLayers > 0 ? inOverridden : inOwn;
    gModManager.Log("TEST ONLY override probe %s %s gave %ld (the game's own text %ld, the probes' overrides %ld; %s)",
                    inGot == theWanted ? "PASS" : "FAIL", inWhat, inGot, inOwn, inOverridden,
                    inLayers > 1 ? "overridden twice" : inLayers == 1 ? "overridden" : "not overridden");
}

// The modules started (EEModLoadNatives): with EE_TEST_OVERRIDE_PROBE set, each marked probe called as the game calls
// it, and what it gave logged. A probe's module overrides all four or none. EE_TEST_OVERRIDE_PROBE=1: the first
// probe alone (each function 1000 more, the constructor 100); =2: the second laid over it (20000 and 200 more on
// top, which it can only give by calling the first through its F$next). With no mod's function in a slot, the
// game's own values.
void EETestFixtureOverrideProbe()
{
    const char* theSetting = getenv("EE_TEST_OVERRIDE_PROBE");
    if (theSetting == NULL)
        return;
    bool theIsOverridden = false;
    for (unsigned long i = 0; i < gEEModOverridableCount; i++) {
        if (strstr(gEEModOverridables[i].mName, "EETestOverrideProbe") == NULL)
            continue;
        bool theIsHeld = *gEEModOverridables[i].mSlot != gEEModOverridables[i].mBase;
        gModManager.Log("TEST ONLY override probe: the slot of %s holds %s", gEEModOverridables[i].mName,
                        theIsHeld ? "a mod's function" : "the game's own text");
        theIsOverridden = theIsOverridden || theIsHeld;
    }
    long theLayers = !theIsOverridden ? 0 : atol(theSetting) == 2 ? 2 : 1;
    long theMore = theLayers == 2 ? 20000 : 0;        // (what the second probe adds to a function's value)
    long theMade = theLayers == 2 ? 307 : 107;        // (mValue of the probe made from 7, by one probe and by both)
    EETestFixtureOverrideProbeSay("the free function (20)", EETestOverrideProbeFree(20), 41, 1041 + theMore, theLayers);
    EETestOverrideProbe* theProbe = new EETestOverrideProbe(7);
    EETestFixtureOverrideProbeSay("the constructor (7)", theProbe->mValue, 7, theMade, theLayers);
    EETestFixtureOverrideProbeSay("the member function", theProbe->Get(), 7, theMade + 1000 + theMore, theLayers);
    // (through the virtual table: a pointer the compiler cannot see the class of)
    EETestOverrideProbe* volatile theCalled = theProbe;
    EETestFixtureOverrideProbeSay("the virtual method (5)", theCalled->Add(5), 12, theMade + 5 + 1000 + theMore,
                                  theLayers);
    delete theProbe;
}
