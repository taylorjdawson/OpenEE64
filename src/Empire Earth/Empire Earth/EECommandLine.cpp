// C:\EEX\Empire Earth\Empire Earth\EECommandLine.cpp (file name inferred: no __FILE__, no class of its own; the
// command-line parsers Empire Earth.cpp calls (0x12d9e5 before the movies, 0x12d703 after startup) with their
// commands "hostgame", "joinbyip", "update_saved_games", "loadgame", "balancer"; placed between EECivilization.cpp
// and the storm unit EEEMStorm.cpp (0x12dba8..), so the name sorts between them). 0x12cac8..0x12dba8: four file
// static UString $E chains ("-", "/t", "\"", "Text-"), loadgame, the saved game / scenario conversion, the command
// matcher, hostgame / joinbyip, EEUIEMSEMultiPlayer's ??_G, the parsers and vector<UString>::clear's COMDATs.
// Unit flags: the exe module set.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"

#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EmpireEarth.h"
#include "platform/PlatString.h"   // DEVIATION: PlatStrICmp (loadgame's extension)
#include "ee/EECommunications.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEMessage.h"
#include "ee/EEServer.h"
#include "ee/EEClient.h"
#include "ee/EEAction.h"
#include "ee/EEAJoinOrHostAGame.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIEMainScreenEvents.h"
#include "ee/EECameraControl.h"
#include "ee/EESaveLoad.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEModOverride.h"

long EELoadSavedGameFile(const UString& inFileName, bool inFlag1, bool inFlag2, UString inDirectory, bool inArg);  // 0x14cfb1
void CreatePlaneModels();                   // 0x1030ab (EEEffect.cpp)

// The four file statics (0x529ad0, 0x529ac0, 0x529ab0, 0x529aa0)
// chain at 0x52cac8 (wrapper)
//   object 0x929ad0  ctor __imp_??0UString@@QAE@PBD@Z  dtor __imp_??1UString@@UAE@XZ
UString sDash("-");
// SYNTHETIC: EXE 0x52cac8   (wrapper)
// SYNTHETIC: EXE 0x52cad2   (ctor)
// SYNTHETIC: EXE 0x52cae3   (registrar)
// SYNTHETIC: EXE 0x52caef   (dtor)

// chain at 0x52cafa (wrapper)
//   object 0x929ac0  ctor __imp_??0UString@@QAE@PBD@Z  dtor __imp_??1UString@@UAE@XZ
static UString sTab("/t");
// SYNTHETIC: EXE 0x52cafa   (wrapper)
// SYNTHETIC: EXE 0x52cb04   (ctor)
// SYNTHETIC: EXE 0x52cb15   (registrar)
// SYNTHETIC: EXE 0x52cb21   (dtor)

// chain at 0x52cb2c (wrapper)
//   object 0x929ab0  ctor __imp_??0UString@@QAE@PBD@Z  dtor __imp_??1UString@@UAE@XZ
UString sQuote("\"");
// SYNTHETIC: EXE 0x52cb2c   (wrapper)
// SYNTHETIC: EXE 0x52cb36   (ctor)
// SYNTHETIC: EXE 0x52cb47   (registrar)
// SYNTHETIC: EXE 0x52cb53   (dtor)

// chain at 0x52cb5e (wrapper)
//   object 0x929aa0  ctor __imp_??0UString@@QAE@PBD@Z  dtor __imp_??1UString@@UAE@XZ
static UString sText("Text-");
// SYNTHETIC: EXE 0x52cb5e   (wrapper)
// SYNTHETIC: EXE 0x52cb68   (ctor)
// SYNTHETIC: EXE 0x52cb79   (registrar)
// SYNTHETIC: EXE 0x52cb85   (dtor)


// The balancer command's target: compiled away in the shipping build (an empty cdecl body ICF-folded into 0xe123d,
// no marker) (provisional name).
void EERunBalancer(const UString& inFile)
{
}

// DEVIATION: not in the original. The saved game "loadgame" names, for the main screen (ee/EESaveGameFiles.h)
UString gCommandLineSavedGame;

// FUNCTION: EXE 0x52cb90
// "loadgame": starts a saved game on a local server, or falls back to a client, then opens the main menu
// DEVIATION: the main screen starts the loading (gCommunications a client until then, as without a command): the name
// is remembered here and loaded as the screen first opens, from the interface's thread as the Load button loads
// (EEUIEMSEOpen, EEStartLoadingSavedGame). Started here, before the interface's loop ran, the game never started
// DEVIATION: the name may leave out the saved game's extension (gSavedGameExtension), which is then added
EE_OVERRIDABLE(simulation)
long EELoadGameFromCommandLine(const UString& inName)
{
    gCommandLineSavedGame = inName;
    unsigned long theLength = inName.GetLength();
    unsigned long theExtension = gSavedGameExtension.GetLength();
    if (theLength < theExtension ||
        PlatStrICmp((const char*)inName + theLength - theExtension, (const char*)gSavedGameExtension) != 0)
        gCommandLineSavedGame += gSavedGameExtension;
    if (gCommunications != NULL)
        delete gCommunications;
    gCommunications = new EEClient;
    static_cast<EEClient*>(gCommunications)->StartThreads();
    gUIManager->Push(gUIManager->GetFormByID(kFormMainMenu));
    return 0;
}

// DEVIATION: not in the original. "randommap" <map size> [<seed>] (in quotes or bare): a new random map game (map size 0 Tiny .. 5
// Gigantic), the local player and one computer, started as the main screen first opens (EEUIEMSEStartRandomMap), as
// "loadgame" starts a saved game; the same seed makes the same map (ee/EEUIEMainScreenEvents.h)
long gCommandLineRandomMap = -1;
long gCommandLineRandomSeed = -1;
bool gCommandLineRevealMap = false;

static void EERandomMapFromCommandLine(long inMapSize, long inSeed)
{
    gCommandLineRandomMap = inMapSize < 0 ? 0 : inMapSize > 5 ? 5 : inMapSize;
    gCommandLineRandomSeed = inSeed;
    if (gCommunications != NULL)
        delete gCommunications;
    gCommunications = new EEClient;
    static_cast<EEClient*>(gCommunications)->StartThreads();
    gUIManager->Push(gUIManager->GetFormByID(kFormMainMenu));
}

// FUNCTION: EXE 0x52cda7
// Loads one saved game or scenario from a directory and saves it again under a new name; returns the first error
long EEConvertGameFile(const UString& inDirectory, const UString& inFile, const UString& inNewFile)
{
    long theResult = EELoadSavedGameFile(inFile, true, false, inDirectory, 0);
    if (theResult != 0)
        return theResult;
    gWorld.mCameraControl.SetChanged();
    gWorld.mCameraControl.Update(1.0f);
    theResult = SaveGame(inNewFile, TMGetTime(), false, inDirectory);
    return theResult;
}

// FUNCTION: EXE 0x52ce0c
// "update_saved_games": converts every saved game and scenario to "UPDATED <name>", logging to "saved game
// conversion.log", and deletes each original once its conversion succeeded
void EEUpdateSavedGames()
{
    FSFileSpec theLog;
    FSFileSpec theSearch;
    FSFileSpec theFile;
    std::vector<UString> theNames;
    gWorld.mLock->WriteLock();
    CreatePlaneModels();
    if (gCommunications != NULL)
        delete gCommunications;
    gCommunications = new EEServer(UWideString("EEName"), gGamePreferences.mSettings.GetNetworkAdapter(), 0, 0, true, true);
    static_cast<EEServer*>(gCommunications)->StartThreads();
    TMTime theTime;
    TMGetTimeOfDay(theTime);
    theLog.SetVolume(gStartupVolume);
    theLog.SetDirectory(gStartupDirectory);
    theLog.SetFile("saved game conversion.log");
    theLog.Delete();
    theLog.Create();
    if (theLog.FOpen("w") == 0) {
        FILE* theStream = theLog;
        fprintf(theStream, "Saved game conversion started on %02ld/%02ld/%02ld, %02ld:%02ld.%02ld\n", theTime.mMonth + 1,
                theTime.mDay, theTime.mYear, theTime.mHour, theTime.mMinute, theTime.mSecond);
        fflush(theStream);

        theNames.clear();
        theSearch.SetVolume(gStartupVolume);
        theSearch.SetDirectory(gStartupDirectory + "Data\\Saved Games\\");
        long theStatus = theSearch.GetFirstFile("*.ees", theFile);
        if (theStatus == 0) {
            do {
                if (theFile.GetFile().Find("UPDATED ", 0) != 0)
                    theNames.push_back(theFile.GetFile());
            } while (theSearch.GetNextFile(theFile) == 0);
        }
        for (unsigned long i = 0; i < theNames.size(); i++) {
            fprintf(theStream, "Beginning conversion of file %s... ", (const char*)theNames[i]);
            fflush(theStream);
            {
                UString thePrefix("UPDATED ");
                UString theDirectory("Data\\Saved Games\\");
                theStatus = EEConvertGameFile(theDirectory, theNames[i], thePrefix + theNames[i]);
            }
            if (theStatus == 0) fprintf(theStream, "success!\n"); else fprintf(theStream, "failed!\n");
            fflush(theStream);
            if (theStatus != 0)
                continue;   // keep the original when its conversion failed (it was deleted either way)
            theFile.SetVolume(gStartupVolume);
            theFile.SetDirectory(gStartupDirectory + "Data\\Saved Games\\");
            theFile.SetFile(theNames[i]);
            theFile.Delete();
        }

        theNames.clear();
        theSearch.SetVolume(gStartupVolume);
        theSearch.SetDirectory(gStartupDirectory + "Data\\Scenarios\\");
        theStatus = theSearch.GetFirstFile("*.scn", theFile);
        if (theStatus == 0) {
            do {
                if (theFile.GetFile().Find("UPDATED ", 0) != 0)
                    theNames.push_back(theFile.GetFile());
            } while (theSearch.GetNextFile(theFile) == 0);
        }
        for (unsigned long j = 0; j < theNames.size(); j++) {
            fprintf(theStream, "Beginning conversion of file %s... ", (const char*)theNames[j]);
            fflush(theStream);
            {
                UString thePrefix("UPDATED ");
                UString theDirectory("Data\\Scenarios\\");
                theStatus = EEConvertGameFile(theDirectory, theNames[j], thePrefix + theNames[j]);
            }
            if (theStatus == 0) fprintf(theStream, "success!\n"); else fprintf(theStream, "failed!\n");
            fflush(theStream);
            if (theStatus != 0)
                continue;   // keep the original when its conversion failed (it was deleted either way)
            theFile.SetVolume(gStartupVolume);
            theFile.SetDirectory(gStartupDirectory + "Data\\Scenarios\\");
            theFile.SetFile(theNames[j]);
            theFile.Delete();
        }

        fprintf(theStream, "Conversion completed!\n");
        fflush(theStream);
        theLog.Close();
    }
    gWorld.mLock->WriteUnlock();
}

// DEVIATION: not in the original. A command's values (outValues): the ones between quotes, as the original's commands
// give them (-loadgame "My Game", -randommap "2" "7"), else the words after the command (-randommap 2 7); with
// inIsOneValue the rest of the argument is one value, its words and all (-loadgame My Game). An argument ends at the
// next dash outside quotes (EEParseCommandLine), so a value with a dash in it is given in quotes
static void EECommandValues(const UString& inArgument, const UString& inCommand, bool inIsOneValue,
                            std::vector<UString>& outValues)
{
    std::vector<UString> theTokens;
    UString theArgument = inArgument;
    theArgument.Tokenize(sQuote, theTokens);
    outValues.clear();
    if (theTokens.size() > 1) {
        for (unsigned long i = 1; i < theTokens.size(); i += 2)
            outValues.push_back(theTokens[i]);
        return;
    }
    std::string theRest = (const char*)inArgument + inCommand.GetLength();
    std::string theWord;
    for (size_t i = 0; i <= theRest.size(); i++) {
        bool theIsSpace = i == theRest.size() || theRest[i] == ' ' || theRest[i] == '\t';
        if (!theIsSpace) {
            theWord += theRest[i];
            continue;
        }
        if (theWord.empty())
            continue;
        if (inIsOneValue && !outValues.empty())
            outValues.back() += UString(" ") + UString(theWord.c_str());
        else
            outValues.push_back(UString(theWord.c_str()));
        theWord.clear();
    }
}

// FUNCTION: EXE 0x52d3a4
// Returns whether an argument starts with a command (case-insensitively: the argument is lowered first)
bool EEIsCommand(UString inArgument, UString inCommand)
{
    bool theResult = false;
    unsigned long theLength = inCommand.GetLength();
    UString theStart;
    inArgument.ToLower();
    theStart = inArgument.GetSubstring(0, theLength);
    if (theStart.Equals(inCommand, theLength))
        theResult = true;
    return theResult;
}

// FUNCTION: EXE 0x52d414
// "hostgame": hosts a multiplayer game with the given game name as the given player
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x5227e4): the player's and the
// game's names set before the menu
bool EEHostGameFromCommandLine(const UString& inPlayerName, const UString& inGameName)
{
    if (gCommunications != NULL) {
        delete gCommunications;
        gCommunications = NULL;
    }
    gCommunications = new EEClient;
    static_cast<EEClient*>(gCommunications)->StartThreads();
    gPlayerName = UWideString((const char*)inPlayerName);
    gGamePreferences.mSettings.mHostGameName = UWideString((const char*)inGameName);
    gUIManager->Push(gUIManager->GetFormByID(kFormMainMenu));
    EEUIEMSEMultiPlayer* theEvent = new EEUIEMSEMultiPlayer;
    theEvent->ProcessEvent(gUIManager->GetFormByID(kFormMainMenu), NULL);
    theEvent->Dereference();
    EEAction* theAction = new EEAJoinOrHostAGame(0, UWideString((const char*)inPlayerName),
                                                 UWideString((const char*)inGameName));
    gUserInterface->PostAction(theAction);
    theAction->Dereference();
    return true;
}

// FUNCTION: EXE 0x52d5a5
// "joinbyip": joins the game at an address as the given player, trying a given number of times
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x52290d): the player's name set
// before the menu
bool EEJoinByIPFromCommandLine(const UString& inPlayerName, const UString& inAddress, long inTrys)
{
    if (gCommunications != NULL) {
        delete gCommunications;
        gCommunications = NULL;
    }
    gCommunications = new EEClient;
    static_cast<EEClient*>(gCommunications)->SetMaxNumConnectionTrys(inTrys);
    static_cast<EEClient*>(gCommunications)->StartThreads();
    gPlayerName = UWideString((const char*)inPlayerName);
    gUIManager->Push(gUIManager->GetFormByID(kFormMainMenu));
    EEUIEMSEMultiPlayer* theEvent = new EEUIEMSEMultiPlayer;
    theEvent->ProcessEvent(gUIManager->GetFormByID(kFormMainMenu), NULL);
    theEvent->Dereference();
    EEAction* theAction = new EEAJoinOrHostAGame(2, UWideString((const char*)inPlayerName),
                                                 UWideString((const char*)inAddress));
    gUserInterface->PostAction(theAction);
    theAction->Dereference();
    return true;
}

// FUNCTION: EXE 0x52d703
// Runs the command-line commands after startup; without one, starts a client and opens the main menu. Returns
// false when the game should quit (update_saved_games)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x522a36): the balancer command
// (EERunBalancer has an empty body in both retail games)
EE_OVERRIDABLE(simulation)
bool EEParseCommandLine(const char* inCommandLine)
{
    std::vector<UString> theArguments;
    std::vector<UString> theTokens;
    UString theLine(inCommandLine);
    UString theArgument;
    bool theResult = true;
    bool theNoCommand = true;
    if (theLine.NestedTokenize(sDash, UString("\"\""), theArguments)) {
        for (std::vector<UString>::iterator theIt = theArguments.begin(); theIt != theArguments.end(); theIt++) {
            theArgument = *theIt;
            if (EEIsCommand(theArgument, UString("hostgame"))) {
                theArgument.Tokenize(sQuote, theTokens);
                if (theTokens.size() == 4) {
                    theNoCommand = false;
                    EEHostGameFromCommandLine(theTokens[1], theTokens[3]);
                }
            } else if (EEIsCommand(theArgument, UString("joinbyip"))) {
                theArgument.Tokenize(sQuote, theTokens);
                if (theTokens.size() == 6) {
                    theNoCommand = false;
                    EEJoinByIPFromCommandLine(theTokens[1], theTokens[3], atoi(theTokens[5]));
                }
            } else if (EEIsCommand(theArgument, UString("update_saved_games"))) {
                EEUpdateSavedGames();
                theResult = false;
                theNoCommand = false;
            } else if (EEIsCommand(theArgument, UString("loadgame"))) {
                // DEVIATION: the name in quotes or bare (EECommandValues)
                EECommandValues(theArgument, UString("loadgame"), true, theTokens);
                if (theTokens.size() == 1) {
                    EELoadGameFromCommandLine(theTokens[0]);
                    theNoCommand = false;
                }
            } else if (EEIsCommand(theArgument, UString("randommap"))) {   // DEVIATION: not in the original
                EECommandValues(theArgument, UString("randommap"), false, theTokens);
                if (theTokens.size() >= 1) {
                    EERandomMapFromCommandLine(atoi(theTokens[0]), theTokens.size() >= 2 ? atoi(theTokens[1]) : -1);
                    theNoCommand = false;
                }
            } else if (EEIsCommand(theArgument, UString("balancer"))) {
                theArgument.Tokenize(sQuote, theTokens);
                if (theTokens.size() == 2) {
                    EERunBalancer(theTokens[1]);
                    theNoCommand = false;
                }
            }
        }
    }
    if (theNoCommand == true) {
        if (gCommunications != NULL)
            delete gCommunications;
        gCommunications = new EEClient;
        static_cast<EEClient*>(gCommunications)->StartThreads();
        gUIManager->Push(gUIManager->GetFormByID(kFormMainMenu));
    }
    return theResult;
}

// FUNCTION: EXE 0x52d9e5
// Scans the command line at startup: no intro movies when it hosts or joins a game; always returns true
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x522c91): no intro movies when the
// command line hosts or joins a game
bool EEParseCommandLineFirstPass(const char* inCommandLine, bool& outShowMovies)
{
    std::vector<UString> theArguments;
    std::vector<UString> theTokens;
    UString theLine(inCommandLine);
    UString theArgument;
    outShowMovies = true;
    if (!theLine.Tokenize(sDash, theArguments))
        return true;
    for (std::vector<UString>::iterator theIt = theArguments.begin(); theIt != theArguments.end(); theIt++) {
        theArgument = *theIt;
        if (EEIsCommand(theArgument, UString("hostgame")))
            outShowMovies = false;
        else if (EEIsCommand(theArgument, UString("joinbyip")))
            outShowMovies = false;
    }
    return true;
}

// The deferred COMDATs: EEMStartLoading ctor, EEUIEMSEMultiPlayer ??_G, vector<UString>::clear/erase, copy
// TEMPLATE: EXE 0x52cd73
// TEMPLATE: EXE 0x52d57a
// TEMPLATE: EXE 0x52dadd
// TEMPLATE: EXE 0x52db18
// TEMPLATE: EXE 0x52db83
