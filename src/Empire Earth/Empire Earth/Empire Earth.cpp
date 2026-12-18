// C:\EEX\Empire Earth\Empire Earth\Empire Earth.cpp (__FILE__ 0x13f2ae's asserts). The game's main unit:
// 0x13e967..0x14622a (its 49 global objects' init chains first, with the inline tables' deleting dtors between them,
// then the functions). Unit flags: the exe's module set. Global names are provisional unless another unit already
// bound them.
#include "RuntimeTrace.inl"
#include <windows.h>
#include <vector>

#include "lle/LowLevelEngine.h"
#include "EEDataText.h"   // EEDbFindFile: the db tables' text forms
#include "ee/EEModTables.h"   // DEVIATION (AoC as a mod): EEDbLoadModTables, the running mods' own tables
#include "ee/EEGraphicsEffects.h"   // DEVIATION: the rasterizer's effects
#include "ee/EELanguage.h"   // DEVIATION: the install's language
#include "platform/PlatMessage.h"
void EETestFixtureStart();   // EETestFixture.cpp (TEST ONLY)
#include "platform/PlatWindow.h"
#include "platform/PlatFile.h"
#include <stdio.h>
#include <string.h>
#include "platform/PlatPath.h"
#include <string>
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSFile.h"

#include "ee/EmpireEarth.h"
#include "ee/EEModManager.h"   // DEVIATION: the mods (their Data folders on the search path)
#include "ee/EEJoinIdentity.h"   // DEVIATION: a retail install's join checksum and version text
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEEvent.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEAIUnitTargetingTable.h"
#include "ee/EETerrainColorTable.h"
#include "ee/EEPathManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEGameState.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEAEManager.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EECivilizationManager.h"
#include "ee/EEDoppelgangerManager.h"
#include "lle/FSRestorable.h"
#include "lle/TSEvent.h"
#include "lle/TSThread.h"
#include "lle/TSScheduler.h"
#include "lle/UResourceFile.h"
#include "lle/TMTimer.h"
#include "lle/FSPersistent.h"
#include "lle/FSPersistentList.h"
#include "lle/GE3DPoint.h"
#include "ee/EEMap.h"
#include "ee/EETeam.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEEffectManager.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEPChecksum.h"
#include "ee/EEPPlayerHelper.h"
#include "ee/EEPWorldHelper.h"
#include "ee/EEPMultiplayerHelper.h"
#include "ee/EEPCalamityHelper.h"
#include "ee/EEPersistentTemplates.h"
#include "lle/GEModelManager.h"
#include "lle/SESoundManager.h"
#include "ee/EEMusicManager.h"
#include "ee/EEGameSound.h"
#include "ee/EEGraphics.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPCombatManager.h"

// chain at 0x53e967 (wrapper)
UString gU530BE0("B7B226DDB7B226DDBCD9344624C93DE6C4A90DD4B7B20375");
// SYNTHETIC: EXE 0x53e967   (wrapper)
// SYNTHETIC: EXE 0x53e971   (ctor)
// SYNTHETIC: EXE 0x53e982   (registrar)
// SYNTHETIC: EXE 0x53e98e   (dtor)
// chain at 0x53e999 (wrapper)
UWideString gU530BC8;
// SYNTHETIC: EXE 0x53e999   (wrapper)
// SYNTHETIC: EXE 0x53e9a3   (ctor)
// SYNTHETIC: EXE 0x53e9ae   (registrar)
// SYNTHETIC: EXE 0x53e9ba   (dtor)
// chain at 0x53e9c5 (wrapper)
UString gExecutableName("Empire Earth.exe");
// SYNTHETIC: EXE 0x53e9c5   (wrapper)
// SYNTHETIC: EXE 0x53e9cf   (ctor)
// SYNTHETIC: EXE 0x53e9e0   (registrar)
// SYNTHETIC: EXE 0x53e9ec   (dtor)
// chain at 0x53e9f7 (wrapper)
UString gSavedGameExtension(".ees");
// SYNTHETIC: EXE 0x53e9f7   (wrapper)
// SYNTHETIC: EXE 0x53ea01   (ctor)
// SYNTHETIC: EXE 0x53ea12   (registrar)
// SYNTHETIC: EXE 0x53ea1e   (dtor)
// chain at 0x53ea29 (wrapper)
UString gScenarioExtension(".scn");
// SYNTHETIC: EXE 0x53ea29   (wrapper)
// SYNTHETIC: EXE 0x53ea33   (ctor)
// SYNTHETIC: EXE 0x53ea44   (registrar)
// SYNTHETIC: EXE 0x53ea50   (dtor)
// chain at 0x53ea5b (wrapper)
UString gU530B88(".ssa");
// SYNTHETIC: EXE 0x53ea5b   (wrapper)
// SYNTHETIC: EXE 0x53ea65   (ctor)
// SYNTHETIC: EXE 0x53ea76   (registrar)
// SYNTHETIC: EXE 0x53ea82   (dtor)
// chain at 0x53ea8d (wrapper)
UString gCampaignExtension(".ssa");
// SYNTHETIC: EXE 0x53ea8d   (wrapper)
// SYNTHETIC: EXE 0x53ea97   (ctor)
// SYNTHETIC: EXE 0x53eaa8   (registrar)
// SYNTHETIC: EXE 0x53eab4   (dtor)
// chain at 0x53eabf (wrapper)
GEViewport gViewport;
// SYNTHETIC: EXE 0x53eabf   (wrapper)
// SYNTHETIC: EXE 0x53eac9   (ctor)
// SYNTHETIC: EXE 0x53ead4   (registrar)
// SYNTHETIC: EXE 0x53eae0   (dtor)
// chain at 0x53eaeb (wrapper)
EEGamePreferences gGamePreferences;
// data the original placed inside gGamePreferences (it addressed them as globals): references to the members
EEGameOptions& gLobbyGameOptions = gGamePreferences.mSettings.mGameOptions;   // +0x4
long& gDifficultyLevel2 = reinterpret_cast<long&>(gGamePreferences.mSettings.mGameOptions.mDifficulty);   // +0x3fc
UWideString& gPlayerName = gGamePreferences.mSettings.mPlayerName;   // +0x460
UWideString& gWonPlayerName = gGamePreferences.mSettings.mSierraUserID;   // +0x474
UWideString& gHostedGameName = gGamePreferences.mSettings.mSierraGameName;   // +0x488
UString& gLoadSavedGameName = gGamePreferences.mSettings.mLastGameFile;   // +0x4ec
UString& gLoadScenarioName = gGamePreferences.mSettings.mLastScenarioFile;   // +0x4fc
float& gSideScrollSpeed = gGamePreferences.mSettings.mSideScrollSpeed;   // +0x520
float& gMasterVolume = gGamePreferences.mSettings.mSoundVolume;   // +0x528
float& gZoomLock = gGamePreferences.mSettings.mZoomLock;   // +0x538
long& gDifficultyLevel = gGamePreferences.mSettings.mComputerPlayerDifficultyLevel;   // +0x568
// DEVIATION: the game's size now. The original has one value for it and for the resolution chosen in the settings
// (mGameWindowHeight, +0x570; mGameWindowWidth, +0x574): these were references to the settings' members. In a
// window the player has sized the two differ (windowed mode), so the game's size is kept apart: it starts as the
// chosen resolution (WinMain), takes a newly chosen one (EEUIEGSEOutOfGameOk) and the window's when the player
// sizes it (EEUserInterface::HandleEvent)
static unsigned long sGameWidth;
static unsigned long sGameHeight;
unsigned long& gGameWindowHeight = sGameHeight;
unsigned long& gGameWindowWidth = sGameWidth;
unsigned long& gTextureMipLevelsToDrop = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mMIPLevelsToDrop);   // +0x58c
long& gModelDetail = gGamePreferences.mSettings.mModelDetail;   // +0x590
unsigned long& gEffectDetail = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mEffectDetail);   // +0x594
unsigned long& gNetworkAdapter = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mNetworkAdapter);   // +0x598
unsigned long& gScreenIndex = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mScreenID);   // +0x5a0
unsigned long& gTerrainMIPLevelsToDrop = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mTerrainMIPLevelsToDrop);   // +0x5a8
unsigned long& gTexturePixelDepth = reinterpret_cast<unsigned long&>(gGamePreferences.mSettings.mTextureBitDepth);   // +0x5ac
long& gAutoSaveCount = reinterpret_cast<long&>(gGamePreferences.mSettings.mNumberOfAutoSaves);   // +0x5b0
long& gHiddenUnitsMode = gGamePreferences.mSettings.mL5BC;   // +0x5c0
bool& gZoomEnabled = gGamePreferences.mSettings.mZoomEnabled;   // +0x5c5
bool& gInterpolateFrames = gGamePreferences.mSettings.mAnimationSmoothing;   // +0x5c7
bool& gFarRearClipping = gGamePreferences.mSettings.mB5C6;   // +0x5ca
bool& gDrawClouds = gGamePreferences.mSettings.mDisplayClouds;   // +0x5cb
unsigned char& gShadowQuality = gGamePreferences.mSettings.mShadowQuality;   // +0x5cc (DEVIATION: mShadowQuality)
bool& gAmbientEffectsEnabled = gGamePreferences.mSettings.mDisplayBattlefieldAmbients;   // +0x5cd
bool& gTrilinearFilter = gGamePreferences.mSettings.mTrilinearFilter;   // +0x5d2
bool& gAmbientSoundEnabled = gGamePreferences.mSettings.mAmbientSounds;   // +0x5d6
bool& gDrawBlood = gGamePreferences.mSettings.mShowBlood;   // +0x5d7
bool& gMusicFollowsBattle = gGamePreferences.mSettings.mMusicEnabled;   // +0x5d8
bool& gOrthographicView = gGamePreferences.mSettings.mB5D6;   // +0x5da
bool& gUnitLighting = gGamePreferences.mSettings.mUnitLighting;   // +0x5db
bool& gDisplayWeatherEffects = gGamePreferences.mSettings.mDisplayWeatherEffects;   // +0x5de
bool& gTakeJPGScreenshots = gGamePreferences.mSettings.mTakeJPGScreenshots;   // +0x5e0
bool& gAntiAliasing = gGamePreferences.mSettings.mAntiAliasing;   // +0x5e1
// SYNTHETIC: EXE 0x53eaeb   (wrapper)
// SYNTHETIC: EXE 0x53eaf5   (ctor)
// SYNTHETIC: EXE 0x53eaff   (registrar)
// SYNTHETIC: EXE 0x53eb0b   (dtor)
// chain at 0x53eb15 (wrapper)
EEWorld gWorld;
// data the original placed inside gWorld (it addressed them as globals): references to the members
long& gNumPlayers = reinterpret_cast<long&>(gWorld.mNumPlayers);   // +0xcc
long& gGameResources = reinterpret_cast<long&>(gWorld.mGameOptions.mResources);   // +0x4fc
bool& gAllowCustomCivs = gWorld.mGameOptions.mAllowCustomCivs;   // +0x516
bool& gIsScenarioGame = gWorld.mGameOptions.mIsScenarioGame;   // +0x519
EEGameOptions& gGameOptions = gWorld.mLobbyOptions;   // +0x51c
float& gCameraZoom = gWorld.mCameraControl.mZoom;   // +0xab0
EEEffectManager*& gEffectManager = gWorld.mEffectManager;   // +0xb1c
float& gSavedGameSpeed = gWorld.mSavedGameSpeed;   // +0xb70
unsigned long& gMaxPlayers = reinterpret_cast<unsigned long&>(gWorld.mMaxPlayers);   // +0xb8c
unsigned long& gStartTime = reinterpret_cast<unsigned long&>(gWorld.mStartTime);   // +0xb90
unsigned short& gLagStatus = gWorld.mLagStatus;   // +0xb94
bool& gGameScreenActive = gWorld.mGameScreenActive;   // +0xb97
bool& gLoadingSavedGame = gWorld.mLoadingSavedGame;   // +0xb98
bool& gWorldClearing = gWorld.mClearing;   // +0xb99
bool& gUnitImprovementsAllowed = gWorld.mUnitImprovementsAllowed;   // +0xb9b
bool& gShowCollisionSpheres = gWorld.mShowCollisionSpheres;   // +0xb9c
bool& gInCinematic = gWorld.mInCinematic;   // +0xba0
bool& gLoadingPlayerMedia = gWorld.mLoadingPlayerMedia;   // +0xba3
bool& gUsingCarbon = gWorld.mUsingCarbon;   // +0xba4
// SYNTHETIC: EXE 0x53eb15   (wrapper)
// SYNTHETIC: EXE 0x53eb1f   (ctor)
// SYNTHETIC: EXE 0x53eb29   (registrar)
// SYNTHETIC: EXE 0x53eb35   (dtor)
// chain at 0x53eb3f (wrapper)
EEEvent gEvent;
// SYNTHETIC: EXE 0x53eb3f   (wrapper)
// SYNTHETIC: EXE 0x53eb49   (ctor)
// SYNTHETIC: EXE 0x53eb53   (registrar)
// SYNTHETIC: EXE 0x53eb5f   (dtor)
// chain at 0x53eb69 (wrapper)
EEDatabase gDatabaseObjects;
// SYNTHETIC: EXE 0x53eb69   (wrapper)
// SYNTHETIC: EXE 0x53eb73   (ctor)
// SYNTHETIC: EXE 0x53eb7d   (registrar)
// SYNTHETIC: EXE 0x53eb89   (dtor)
// chain at 0x53eb93 (wrapper)
EETechTree gTechTree;
// SYNTHETIC: EXE 0x53eb93   (wrapper)
// SYNTHETIC: EXE 0x53eb9d   (ctor)
// SYNTHETIC: EXE 0x53eba7   (registrar)
// SYNTHETIC: EXE 0x53ebb3   (dtor)
// chain at 0x53ebbd (wrapper)
EEToHitTable gToHitTable;
// SYNTHETIC: EXE 0x53ebbd   (wrapper)
// SYNTHETIC: EXE 0x53ebc7   (ctor)
// SYNTHETIC: EXE 0x53ebef   (registrar)
// SYNTHETIC: EXE 0x53ebfb   (dtor)

// FUNCTION: EXE 0x53ebd2
// Destroys the to-hit table and frees it when asked (scalar deleting destructor)

// chain at 0x53ec06 (wrapper)
EEAIUnitTargetingTable gAIUnitTargetingTable;
// SYNTHETIC: EXE 0x53ec06   (wrapper)
// SYNTHETIC: EXE 0x53ec10   (ctor)
// SYNTHETIC: EXE 0x53ec1b   (registrar)
// SYNTHETIC: EXE 0x53ec27   (dtor)
// chain at 0x53ec32 (wrapper)
EEPathManager gPathManager;
// data the original placed inside gPathManager (it addressed them as globals): references to the members
long& gEEAIRegionSize = gPathManager.mLC8;   // +0xc8
// SYNTHETIC: EXE 0x53ec32   (wrapper)
// SYNTHETIC: EXE 0x53ec3c   (ctor)
// SYNTHETIC: EXE 0x53ec46   (registrar)
// SYNTHETIC: EXE 0x53ec52   (dtor)
// chain at 0x53ec5c (wrapper)
EEAIContinentManager gContinentManager;
// data the original placed inside gContinentManager (it addressed them as globals): references to the members
unsigned long& gContinentManagerChecksum = reinterpret_cast<unsigned long&>(gContinentManager.mChecksum);   // +0x120
long& gDCGameSpeed = gContinentManager.mNumWaterTiles;   // +0x134
long& gNumSpaceTiles = gContinentManager.mNumSpaceTiles;   // +0x13c
unsigned long& gMapWidth = reinterpret_cast<unsigned long&>(gContinentManager.mWidth);   // +0x144
unsigned long& gMapHeight = reinterpret_cast<unsigned long&>(gContinentManager.mHeight);   // +0x148
bool& gContinentManagerClearing = gContinentManager.mClearing;   // +0x14c
// SYNTHETIC: EXE 0x53ec5c   (wrapper)
// SYNTHETIC: EXE 0x53ec66   (ctor)
// SYNTHETIC: EXE 0x53ec70   (registrar)
// SYNTHETIC: EXE 0x53ec7c   (dtor)
// chain at 0x53ec86 (wrapper)
EEWorldTable gWorldTable;
// SYNTHETIC: EXE 0x53ec86   (wrapper)
// SYNTHETIC: EXE 0x53ec90   (ctor)
// SYNTHETIC: EXE 0x53ec9a   (registrar)
// SYNTHETIC: EXE 0x53eca6   (dtor)
// chain at 0x53ecc6 (wrapper)
EETerrainTable gTerrainTable;
// SYNTHETIC: EXE 0x53ecc6   (wrapper)
// SYNTHETIC: EXE 0x53ecd0   (ctor)
// SYNTHETIC: EXE 0x53ecda   (registrar)
// SYNTHETIC: EXE 0x53ece6   (dtor)
// chain at 0x53ecf0 (wrapper)
EETerrainColorTable gTerrainColorTable;
// SYNTHETIC: EXE 0x53ecf0   (wrapper)
// SYNTHETIC: EXE 0x53ecfa   (ctor)
// SYNTHETIC: EXE 0x53ed04   (registrar)
// SYNTHETIC: EXE 0x53ed10   (dtor)
// chain at 0x53ed1b (wrapper)
EETerrainTypeTable gTerrainTypeTable;
// SYNTHETIC: EXE 0x53ed1b   (wrapper)
// SYNTHETIC: EXE 0x53ed25   (ctor)
// SYNTHETIC: EXE 0x53ed2f   (registrar)
// SYNTHETIC: EXE 0x53ed3b   (dtor)
// chain at 0x53ed46 (wrapper)
EERandomMapTable gRandomMapTable;
// SYNTHETIC: EXE 0x53ed46   (wrapper)
// SYNTHETIC: EXE 0x53ed50   (ctor)
// SYNTHETIC: EXE 0x53ed5a   (registrar)
// SYNTHETIC: EXE 0x53ed66   (dtor)
// chain at 0x53ed71 (wrapper)
EEGameState gGameState;
// data the original placed inside gGameState (it addressed them as globals): references to the members
long& gGameStateLoadType = reinterpret_cast<long&>(gGameState.mGameOptions.mLoadType);   // +0x3e0
bool& gGameStateIsMultiplayer = gGameState.mGameOptions.mIsMultiplayer;   // +0x410
float& gGameStateGameSpeed = gGameState.mGameSpeed;   // +0x4dc
// SYNTHETIC: EXE 0x53ed71   (wrapper)
// SYNTHETIC: EXE 0x53ed7b   (ctor)
// SYNTHETIC: EXE 0x53ed85   (registrar)
// SYNTHETIC: EXE 0x53ed91   (dtor)
// chain at 0x53ed9b (wrapper)
EEComputerPlayerBehaviorTable gComputerPlayerBehaviorTable;
// SYNTHETIC: EXE 0x53ed9b   (wrapper)
// SYNTHETIC: EXE 0x53eda5   (ctor)
// SYNTHETIC: EXE 0x53edcd   (registrar)
// SYNTHETIC: EXE 0x53edd9   (dtor)

// FUNCTION: EXE 0x53edb0
// Destroys the computer player behaviour table and frees it when asked (scalar deleting destructor)

// chain at 0x53ede4 (wrapper)
EEUnitSetManager gUnitSetManager;
// SYNTHETIC: EXE 0x53ede4   (wrapper)
// SYNTHETIC: EXE 0x53edee   (ctor)
// SYNTHETIC: EXE 0x53ee10   (registrar)
// SYNTHETIC: EXE 0x53ee1c   (dtor)
// chain at 0x53ee26 (wrapper)
EEAEManager gAEManager;
// SYNTHETIC: EXE 0x53ee26   (wrapper)
// SYNTHETIC: EXE 0x53ee30   (ctor)
// SYNTHETIC: EXE 0x53ee3a   (registrar)
// SYNTHETIC: EXE 0x53ee46   (dtor)
// chain at 0x53ee50 (wrapper)
EEAmbientSoundManager gAmbientSoundManager;
// SYNTHETIC: EXE 0x53ee50   (wrapper)
// SYNTHETIC: EXE 0x53ee5a   (ctor)
// SYNTHETIC: EXE 0x53ee64   (registrar)
// SYNTHETIC: EXE 0x53ee70   (dtor)
// chain at 0x53ee7a (wrapper)
EECivilizationManager gCivilizationManager;
// SYNTHETIC: EXE 0x53ee7a   (wrapper)
// SYNTHETIC: EXE 0x53ee84   (ctor)
// SYNTHETIC: EXE 0x53ee8e   (registrar)
// SYNTHETIC: EXE 0x53ee9a   (dtor)
// chain at 0x53eea4 (wrapper)
EEDoppelgangerManager gDoppelgangerManager;
EE_BASE_ONLY(UWideString gCampaignEETheGreeks("EETheGreeks");)
EE_BASE_ONLY(UWideString gCampaignEETheBritish("EETheBritish");)
EE_BASE_ONLY(UWideString gCampaignEETheGermans("EETheGermans");)
EE_BASE_ONLY(UWideString gCampaignEETheFuture("EETheFuture");)
// SYNTHETIC: EXE 0x53eece   (wrapper)
// SYNTHETIC: EXE 0x53eed8   (ctor)
// SYNTHETIC: EXE 0x53eee2   (registrar)
// SYNTHETIC: EXE 0x53eeee   (dtor)
// chain at 0x53eef8 (wrapper)
EE_AOC_ONLY(UWideString gCampaignAOCRoman("AOCRoman");)
// SYNTHETIC: EXE 0x53eef8   (wrapper)
// SYNTHETIC: EXE 0x53ef02   (ctor)
// SYNTHETIC: EXE 0x53ef13   (registrar)
// SYNTHETIC: EXE 0x53ef1f   (dtor)
// chain at 0x53ef2a (wrapper)
EE_AOC_ONLY(UWideString gCampaignAOCPacific("AOCPacific");)
// SYNTHETIC: EXE 0x53ef2a   (wrapper)
// SYNTHETIC: EXE 0x53ef34   (ctor)
// SYNTHETIC: EXE 0x53ef45   (registrar)
// SYNTHETIC: EXE 0x53ef51   (dtor)
// chain at 0x53ef5c (wrapper)
EE_AOC_ONLY(UWideString gCampaignAOCAsian("AOCAsian");)
// SYNTHETIC: EXE 0x53ef5c   (wrapper)
// SYNTHETIC: EXE 0x53ef66   (ctor)
// SYNTHETIC: EXE 0x53ef77   (registrar)
// SYNTHETIC: EXE 0x53ef83   (dtor)
// chain at 0x53ef8e (wrapper)
UWideString gCampaignEEDemo("EEDemo");
// SYNTHETIC: EXE 0x53ef8e   (wrapper)
// SYNTHETIC: EXE 0x53ef98   (ctor)
// SYNTHETIC: EXE 0x53efa9   (registrar)
// SYNTHETIC: EXE 0x53efb5   (dtor)
// chain at 0x53efc0 (wrapper)
UWideString gCampaignEELearning("EELearningCampaign");
// SYNTHETIC: EXE 0x53efc0   (wrapper)
// SYNTHETIC: EXE 0x53efca   (ctor)
// SYNTHETIC: EXE 0x53efdb   (registrar)
// SYNTHETIC: EXE 0x53efe7   (dtor)
// chain at 0x53eff2 (wrapper)
UWideString gU52A280("een1ve1s_");
// SYNTHETIC: EXE 0x53eff2   (wrapper)
// SYNTHETIC: EXE 0x53effc   (ctor)
// SYNTHETIC: EXE 0x53f00d   (registrar)
// SYNTHETIC: EXE 0x53f019   (dtor)
// chain at 0x53f024 (wrapper)
UString gPhysicsThreadName("Physics");
// SYNTHETIC: EXE 0x53f024   (wrapper)
// SYNTHETIC: EXE 0x53f02e   (ctor)
// SYNTHETIC: EXE 0x53f03f   (registrar)
// SYNTHETIC: EXE 0x53f04b   (dtor)
// chain at 0x53f056 (wrapper)
UString gGraphicsThreadName("Graphics");
// SYNTHETIC: EXE 0x53f056   (wrapper)
// SYNTHETIC: EXE 0x53f060   (ctor)
// SYNTHETIC: EXE 0x53f071   (registrar)
// SYNTHETIC: EXE 0x53f07d   (dtor)
// chain at 0x53f088 (wrapper)
UString gDataPreLoadingThreadName("DataPreLd");
// SYNTHETIC: EXE 0x53f088   (wrapper)
// SYNTHETIC: EXE 0x53f092   (ctor)
// SYNTHETIC: EXE 0x53f0a3   (registrar)
// SYNTHETIC: EXE 0x53f0af   (dtor)
// chain at 0x53f0ba (wrapper)
UString gMousePointerThreadName("MousePtr");
// SYNTHETIC: EXE 0x53f0ba   (wrapper)
// SYNTHETIC: EXE 0x53f0c4   (ctor)
// SYNTHETIC: EXE 0x53f0d5   (registrar)
// SYNTHETIC: EXE 0x53f0e1   (dtor)
// chain at 0x53f0ec (wrapper)
UString gScenarioEditorThreadName("ScenEdit");
// SYNTHETIC: EXE 0x53f0ec   (wrapper)
// SYNTHETIC: EXE 0x53f0f6   (ctor)
// SYNTHETIC: EXE 0x53f107   (registrar)
// SYNTHETIC: EXE 0x53f113   (dtor)
// chain at 0x53f11e (wrapper)
UString gUserInterfaceThreadName("UserIntfc");
// SYNTHETIC: EXE 0x53f11e   (wrapper)
// SYNTHETIC: EXE 0x53f128   (ctor)
// SYNTHETIC: EXE 0x53f139   (registrar)
// SYNTHETIC: EXE 0x53f145   (dtor)
// chain at 0x53f150 (wrapper)
UString gCommSendThreadName("CommSend");
// SYNTHETIC: EXE 0x53f150   (wrapper)
// SYNTHETIC: EXE 0x53f15a   (ctor)
// SYNTHETIC: EXE 0x53f16b   (registrar)
// SYNTHETIC: EXE 0x53f177   (dtor)
// chain at 0x53f182 (wrapper)
UString gCommRecvThreadName("CommRecv");
// SYNTHETIC: EXE 0x53f182   (wrapper)
// SYNTHETIC: EXE 0x53f18c   (ctor)
// SYNTHETIC: EXE 0x53f19d   (registrar)
// SYNTHETIC: EXE 0x53f1a9   (dtor)
// chain at 0x53f1b4 (wrapper)
UString gCommMainThreadName("CommMain");
// SYNTHETIC: EXE 0x53f1b4   (wrapper)
// SYNTHETIC: EXE 0x53f1be   (ctor)
// SYNTHETIC: EXE 0x53f1cf   (registrar)
// SYNTHETIC: EXE 0x53f1db   (dtor)
// chain at 0x53f1e6 (wrapper)
UString gCommLagLossThreadName("CommLagLoss");
// SYNTHETIC: EXE 0x53f1e6   (wrapper)
// SYNTHETIC: EXE 0x53f1f0   (ctor)
// SYNTHETIC: EXE 0x53f201   (registrar)
// SYNTHETIC: EXE 0x53f20d   (dtor)
// chain at 0x53f218 (wrapper)
UString gCommRecPlayThreadName("CommRecPlay");
// SYNTHETIC: EXE 0x53f218   (wrapper)
// SYNTHETIC: EXE 0x53f222   (ctor)
// SYNTHETIC: EXE 0x53f233   (registrar)
// SYNTHETIC: EXE 0x53f23f   (dtor)
// chain at 0x53f24a (wrapper)
UString gSoundScavengerThreadName("SoundScavngr");
// SYNTHETIC: EXE 0x53f24a   (wrapper)
// SYNTHETIC: EXE 0x53f254   (ctor)
// SYNTHETIC: EXE 0x53f265   (registrar)
// SYNTHETIC: EXE 0x53f271   (dtor)
// chain at 0x53f27c (wrapper)
UString gCDAudioThreadName("CDAudio");
// SYNTHETIC: EXE 0x53f27c   (wrapper)
// SYNTHETIC: EXE 0x53f286   (ctor)
// SYNTHETIC: EXE 0x53f297   (registrar)
// SYNTHETIC: EXE 0x53f2a3   (dtor)

// The unit's own data (provisional names): the network settings EELoadNetworkSettings reads from the string resources
// (0x4c05d4.., .data, all 1), the start screen's window class (0x4c05e8, a char array: both RegisterClassEx and
// CreateWindowEx take its address), its bitmap, the bitmap's BITMAP and the memory DC (0x52a18c / 0x52a190 / 0x52a188)
EE_BASE_ONLY(long gEETheGreeksChecksum = 1;)
EE_BASE_ONLY(long gEETheBritishChecksum = 1;)
EE_BASE_ONLY(long gEETheGermansChecksum = 1;)
EE_BASE_ONLY(long gEETheFutureChecksum = 1;)
EE_AOC_ONLY(long gAOCRomanChecksum = 1;)
EE_AOC_ONLY(long gAOCPacificChecksum = 1;)
EE_AOC_ONLY(long gAOCAsianChecksum = 1;)
long gEEDemoChecksum = 1;
long gEELearningChecksum = 1;
#ifdef _WIN32
static char sStartScreenClassName[] = "Loading Game Window";
static HBITMAP sStartScreenBitmap;
static BITMAP sStartScreenBitmapInfo;
static HDC sStartScreenDC;
#endif
static TMTimer* sTimer;                     // 0x5319ec (EECreateGameTimer's assert names it)
extern EE_DATA HINSTANCE gInstance;                 // 0x5319d8 (WinMain's instance, set by 0x540d73)
volatile bool gStartScreenPainted;              // 0x5319f0 (the start screen's first WM_PAINT sets it)
char gGameWindowTitle[4];                   // 0x5319f4 the start screen's title (only use 0x13f520 pushes it; never written; size 1..4 inferred)

void EESetThreadFloatingPoint(const char* inThreadName);
void EELoadNetworkSettings();
bool EEInitializePart1();

// the loading splash screen ("Loading Game Window", thread "StartScreenMainThread"; the class has no virtuals: no
// RTTI; provisional names, mEndThreadEvent from the ctor's assert)
class EEStartScreen {
public:
    EEStartScreen(HINSTANCE inInstance);
    ~EEStartScreen();
    void Start();
    void Stop();
#ifdef _WIN32
    static LRESULT CALLBACK WindowProc(HWND inWindow, UINT inMessage, WPARAM inWParam, LPARAM inLParam);
#endif
    static unsigned long ThreadMain(void* inParameter);
    HINSTANCE mInstance;                    // +0x00
    TSThread* mThread;                      // +0x04
    TSEvent* mEndThreadEvent;               // +0x08
    bool mQuit;                             // +0x0c
};
// FUNCTION: EXE 0x53f2ae
// Creates the loading splash screen for the instance, with its end-of-thread event
EEStartScreen::EEStartScreen(HINSTANCE inInstance)
{
    this->mInstance = inInstance;
    ESVERIFY_AT(TSScheduler::CreateEvent(this->mEndThreadEvent) == keseOK, 411);
    this->mQuit = false;
}

// FUNCTION: EXE 0x53f2eb
// Destroys the splash screen's end-of-thread event
EEStartScreen::~EEStartScreen()
{
    TSScheduler::DestroyEvent(this->mEndThreadEvent);
}

// FUNCTION: EXE 0x53f2f6
// In full screen only: starts the splash screen thread and waits until it has painted the splash bitmap
// (Win32 only: elsewhere there is no splash window yet; docs/PORT.md step 4)
void EEStartScreen::Start()
{
#ifdef _WIN32
    if (gGamePreferences.mSettings.GetFullScreen() != true)
        return;
    gStartScreenPainted = false;
    TSScheduler::CreateThread(this->mThread, EEStartScreen::ThreadMain, this);
    while (gStartScreenPainted == false)
        PlatSleep(1);
#endif
}

// FUNCTION: EXE 0x53f331
// In full screen only: tells the splash screen thread to quit, waits for it to end and destroys it
void EEStartScreen::Stop()
{
#ifdef _WIN32
    if (gGamePreferences.mSettings.GetFullScreen() != true)
        return;
    this->mQuit = true;
    this->mEndThreadEvent->Wait(kTSWaitInfinite);
    TSScheduler::DestroyThread(this->mThread);
#endif
}

#ifdef _WIN32

// FUNCTION: EXE 0x53f358
// Splash window procedure: hides the cursor, skips background erases and paints the splash bitmap (flagging it painted)
LRESULT CALLBACK EEStartScreen::WindowProc(HWND inWindow, UINT inMessage, WPARAM inWParam, LPARAM inLParam)
{
    HDC theDC;
    HGDIOBJ theOldObject;
    switch (inMessage) {
    case WM_SETCURSOR:
        ShowCursor(FALSE);
    case WM_ERASEBKGND:
        return 0;
    case WM_PAINT:
        theDC = GetDC(inWindow);
        theOldObject = SelectObject(sStartScreenDC, sStartScreenBitmap);
        BitBlt(theDC, 0, 0, sStartScreenBitmapInfo.bmWidth, sStartScreenBitmapInfo.bmHeight, sStartScreenDC, 0, 0,
               SRCCOPY);
        ReleaseDC(inWindow, theDC);
        SelectObject(sStartScreenDC, theOldObject);
        gStartScreenPainted = true;
        return 0;
    }
    return DefWindowProc(inWindow, inMessage, inWParam, inLParam);
}

// FUNCTION: EXE 0x53f3f9
// Splash screen thread: loads the splash bitmap, shows it in a centred popup window and pumps messages until
// told to quit, then signals its end event and frees the bitmap
unsigned long EEStartScreen::ThreadMain(void* inParameter)
{
    EEStartScreen* theScreen = static_cast<EEStartScreen*>(inParameter);
    unsigned long theMessage;
    void* theParameter1;
    void* theParameter2;
    sStartScreenBitmap = LoadBitmap(theScreen->mInstance, MAKEINTRESOURCE(0x70));
    if (sStartScreenBitmap != NULL) {
        GetObject(sStartScreenBitmap, sizeof(BITMAP), &sStartScreenBitmapInfo);
        WNDCLASSEX theClass;
        theClass.cbSize = sizeof(WNDCLASSEX);
        theClass.style = CS_HREDRAW | CS_VREDRAW;
        theClass.lpfnWndProc = EEStartScreen::WindowProc;
        theClass.cbClsExtra = 0;
        theClass.cbWndExtra = 0;
        theClass.hInstance = theScreen->mInstance;
        theClass.hIcon = NULL;
        theClass.hCursor = LoadCursor(gInstance, MAKEINTRESOURCE(0x68));
        theClass.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
        theClass.lpszMenuName = NULL;
        theClass.lpszClassName = sStartScreenClassName;
        theClass.hIconSm = NULL;
        RegisterClassEx(&theClass);
        RECT theDesktop;
        HWND theDesktopWindow = GetDesktopWindow();
        GetWindowRect(theDesktopWindow, &theDesktop);
        theDesktop.left = UMFloatToLong((theDesktop.right - theDesktop.left) * 0.5f)
                          - UMFloatToLong(sStartScreenBitmapInfo.bmWidth * 0.5f);
        theDesktop.top = UMFloatToLong((theDesktop.bottom - theDesktop.top) * 0.5f)
                         - UMFloatToLong(sStartScreenBitmapInfo.bmHeight * 0.5f);
        HWND theWindow = CreateWindowEx(WS_EX_TOOLWINDOW, sStartScreenClassName, gGameWindowTitle,
                                        WS_POPUP | WS_VISIBLE, theDesktop.left, theDesktop.top,
                                        sStartScreenBitmapInfo.bmWidth, sStartScreenBitmapInfo.bmHeight, NULL, NULL,
                                        theScreen->mInstance, NULL);
        if (theWindow != NULL) {
            HDC theDC = GetDC(theWindow);
            sStartScreenDC = CreateCompatibleDC(theDC);
            ReleaseDC(theWindow, theDC);
            // the splash window's own message pump (TSThread::Receive no longer dispatches Win32 messages)
            do {
                MSG theWin32Message;
                theMessage = 0;
                if (PeekMessage(&theWin32Message, NULL, 0, 0, PM_REMOVE)) {
                    theMessage = theWin32Message.message;
                    TranslateMessage(&theWin32Message);
                    DispatchMessage(&theWin32Message);
                }
                EESetThreadFloatingPoint("StartScreenMainThread");
                if (theScreen->mQuit == true)
                    PostQuitMessage(0);
                PlatSleep(1);
            } while (theMessage != 0x12);
            theScreen->mEndThreadEvent->Set();
            ReleaseDC(theWindow, sStartScreenDC);
        }
        DeleteObject(sStartScreenBitmap);
    }
    return 0;
}
#endif   // _WIN32: the start screen's window

// FUNCTION: EXE 0x53f5be
// Puts the calling thread's FPU into 53-bit precision and round-to-nearest mode (the thread name is unused)
// (every game thread calls it first, passing its name)
void EESetThreadFloatingPoint(const char* inThreadName)
{
    if (UMGetFloatingPointPrecision() != kFPPrecision53)
        UMSetFloatingPointPrecision(kFPPrecision53);
    if (UMGetFloatingPointRoundingMode() != 0)
        UMSetFloatingPointRoundingMode(0);
}

// FUNCTION: EXE 0x53f5e9
// Makes every computer player at war with the given player attack it; with the flag set, the others (its allies
// and its own computer player) defend it
void EEAttackPlayers(long inPlayer, unsigned char inFlag)
{
    std::vector<EEComputerPlayer*> theAllies;
    std::vector<EEComputerPlayer*> theEnemies;
    EEPlayer* thePlayer = gWorld.mPlayers[inPlayer];
    if (thePlayer != NULL) {
        for (unsigned long i = 1; i < gWorld.mNumPlayers; i++) {
            EEPlayer* theOther = gWorld.mPlayers[i];
            if (theOther != NULL && theOther->mComputerPlayer != NULL && theOther->mObserverMode == false) {
                EEPlayer* theComputer = theOther->mComputerPlayer;
                bool theIsEnemy = theComputer != thePlayer && thePlayer->mEnemies[theComputer->mPlayerID] != 0;
                if (!theIsEnemy)
                    theAllies.push_back(static_cast<EEComputerPlayer*>(theComputer));
                else
                    theEnemies.push_back(static_cast<EEComputerPlayer*>(theComputer));
            }
        }
        long j;
        for (j = theEnemies.size() - 1; j >= 0; j--)
            theEnemies[j]->mCombatManager->AttackPlayer(thePlayer);
        if (inFlag)
            for (j = theAllies.size() - 1; j >= 0; j--)
                theAllies[j]->mCombatManager->DefendPlayer(thePlayer);
    }
}

// FUNCTION: EXE 0x53f719
// Destroys the AI unit targeting table and frees it when asked (scalar deleting destructor)

#include <algorithm>
#include "lle/UEncryption.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE

// FUNCTION: EXE 0x53f736
// Sums a checksum over the directory's files matching the pattern (name order, one encrypted name skipped): file
// bytes, or write time and size when asked
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x534814)
// The original's sort helpers (0x547719..) call FSFileSpec's GetFile (vtable +0x1c), then UString's operator<;
// the comparison object is empty (one byte)
struct EEFileNameSorter {
    bool operator()(const FSFileSpec& inFirst, const FSFileSpec& inSecond) const
    {
        return inFirst.GetFile() < inSecond.GetFile();
    }
};

unsigned long EEGetFileChecksum(FSFileSpec& inDirectory, const UString& inPattern, long inUseFileTimes)
{
    FSFileSpec theFile;
    std::vector<FSFileSpec> theFiles;
    UString theExcluded;
    UWideString thePath;
    unsigned long theChecksum = 0;
    if (inDirectory.GetFirstFile(inPattern, theFile) != kErrorOK)
        return theChecksum;
    UEDecryptUString(gU530BE0, theExcluded);
    do {
        thePath = theFile.GetFile();
        if (PlatStrICmp(theFile.GetFile(), theExcluded) != 0)
            theFiles.push_back(theFile);
    } while (inDirectory.GetNextFile(theFile) == kErrorOK);
    // DEVIATION (AoC as a mod): Art of Conquest's text, the files in name order and read in blocks (the sum is the
    // same in any order)
    USort(theFiles.begin(), theFiles.end(), EEFileNameSorter());
    unsigned char* theBuffer = new unsigned char[0x800];
    for (std::vector<FSFileSpec>::iterator i = theFiles.begin(); i != theFiles.end(); i++) {
        theFile = *i;
        if ((unsigned char)inUseFileTimes != 0) {
            thePath = theFile.GetVolume();
            thePath += theFile.GetDirectory();
            thePath += theFile.GetFile();
            // the write time's high word plus the size (GetFileAttributesEx's ftLastWriteTime.dwHighDateTime,
            // nFileSizeHigh and nFileSizeLow; files stay below 4 GB)
            PlatFile* theNative = PlatFileOpen(thePath, PLAT_FILE_READ);
            if (theNative != NULL) {
                uint64_t theTime = 0;
                PlatFileGetWriteTime(theNative, &theTime);
                theChecksum += (unsigned long)(theTime >> 32) + PlatFileGetSize(theNative);
                PlatFileClose(theNative);
            }
        } else {
            // Fix: a file that cannot be opened is skipped, and a read that returns no data (an error, or the file
            // shrank) ends the loop; both used to loop forever.
            if (theFile.Open(kFileAccessRead) != kErrorOK)
                continue;
            unsigned long theLength = 0;
            theFile.GetLength(theLength);
            unsigned long theRead;
            while (theLength > 0) {
                unsigned long theAmount = min(theLength, 0x800UL);
                theRead = 0;
                theFile.Read(theBuffer, theAmount, theRead);
                if (theRead == 0 || theRead > theAmount)
                    break;
                for (long j = 0; j < (long)theRead; j++)
                    theChecksum += theBuffer[j];
                theLength -= theRead;
            }
            theFile.Close();
        }
    }
    delete[] theBuffer;
    return theChecksum;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// FUNCTION: EE 0x534a18
// Reads the six campaign checksums from string resources 0x32..0x35, 0x37, 0x36; a missing string keeps the value
// DEVIATION (AoC as a mod): opened for override: an expansion reads the checksums of its own built-in campaigns here
EE_OVERRIDABLE(presentation)
void EELoadNetworkSettings()
{
    UWideString theString;
    char* theEnd;
    if (gResource->GetString(IDS_0x32, theString) == kErrorOK)
        gEETheGreeksChecksum = strtoul(theString, &theEnd, 10);
    if (gResource->GetString(IDS_0x33, theString) == kErrorOK)
        gEETheBritishChecksum = strtoul(theString, &theEnd, 10);
    if (gResource->GetString(IDS_0x34, theString) == kErrorOK)
        gEETheGermansChecksum = strtoul(theString, &theEnd, 10);
    if (gResource->GetString(IDS_0x35, theString) == kErrorOK)
        gEETheFutureChecksum = strtoul(theString, &theEnd, 10);
    if (gResource->GetString(IDS_0x37, theString) == kErrorOK)
        gEEDemoChecksum = strtoul(theString, &theEnd, 10);
    if (gResource->GetString(IDS_0x36, theString) == kErrorOK)
        gEELearningChecksum = strtoul(theString, &theEnd, 10);
}
#endif   // EE_AOC

#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/NEProtocol.h"
#include "lle/NEMessage.h"
#include "ee/EEMessage.h"

void EEEmptyShutdown(bool inShutdown);
uint32_t gBinaryChecksum; // 0x5319e4: the install checksum EEInitializeNetwork computes (sent to clients; 32-bit on the wire)

#include "GEWindow.h"
#include "lle/GEFont.h"
#include "lle/UIFontTable.h"
#include "ee/EERenderObject.h"
#include "ee/EERenderLists.h"
#include "ee/EEROTerrain.h"
#include "ee/EEROGroundShadows.h"
#include "ee/EEROUnits.h"
#include "ee/EEROWater.h"
#include "ee/EEROEffects.h"

void EESetVideoMode(unsigned long, unsigned long, unsigned long, bool);
void EEGraphicsShutdown(bool inShutdown); // registered as a shutdown routine (0x543ece)
GETextureManager* gTextureManager;
GEModelManager* gModelManager;
RTSRenderObject* gU56535C;
RTSRenderObject* gU565358;
RTSRenderObject* gU565354;
RTSRenderObject* gU565350;
RTSRenderObject* gU565360;
GEFont* gFontArial8; // 0x531928 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial9; // 0x53192c (UIFontTable::FindOrCreateFont)
GEFont* gU531930; // 0x531930 (UIFontTable::FindOrCreateFont)
GEFont* gU531934; // 0x531934 (UIFontTable::FindOrCreateFont)
GEFont* gU531938; // 0x531938 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial16; // 0x53193c (UIFontTable::FindOrCreateFont)
GEFont* gFontArial18; // 0x531940 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial20; // 0x531944 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial24; // 0x531948 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial36; // 0x53194c (UIFontTable::FindOrCreateFont)
GEFont* gFontArial48; // 0x531950 (UIFontTable::FindOrCreateFont)
GEFont* gFontArial72; // 0x531954 (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold8; // 0x531958 (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold9; // 0x53195c (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold10; // 0x531960 (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold12; // 0x531964 (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold14; // 0x531968 (UIFontTable::FindOrCreateFont)
GEFont* gFontArialBold16; // 0x53196c (UIFontTable::FindOrCreateFont)
GEFont* gFontTimesNewRoman9; // 0x531970 (UIFontTable::FindOrCreateFont)
GEFont* gFontTimesNewRoman10; // 0x531974 (UIFontTable::FindOrCreateFont)
GEFont* gFontTimesNewRoman12; // 0x531978 (UIFontTable::FindOrCreateFont)
GEFont* gFontTimesNewRoman14; // 0x53197c (UIFontTable::FindOrCreateFont)
GEFont* gFontCourier8; // 0x531980 (UIFontTable::FindOrCreateFont)
GEFont* gFontCourier10; // 0x531984 (UIFontTable::FindOrCreateFont)
GEFont* gFontCourier12; // 0x531988 (UIFontTable::FindOrCreateFont)
GEFont* gFontCourier14; // 0x53198c (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma8; // 0x531990 (UIFontTable::FindOrCreateFont)
GEFont* gU531994; // 0x531994 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma10; // 0x531998 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma12; // 0x53199c (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma14; // 0x5319a0 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma16; // 0x5319a4 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma18; // 0x5319a8 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma20; // 0x5319ac (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma24; // 0x5319b0 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma36; // 0x5319b4 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma48; // 0x5319b8 (UIFontTable::FindOrCreateFont)
GEFont* gFontTahoma72; // 0x5319bc (UIFontTable::FindOrCreateFont)
// The subsystem pointers after the font table (.bss 0x5319c0..0x5319d4; their headers declare them)
class SEMixer;
class SESoundManager;
class NESynchronousCommunications;
class EEWonNet;
class EEArtificialIntelligence;
class EECheatCodes;
class EEUIManager;
class EEMouse;
SEMixer* gConductor;                        // 0x5319c0
SESoundManager* gSoundManager;              // 0x5319c4
NESynchronousCommunications* gCommunications;   // 0x5319c8
EEWonNet* gWonNet;                          // 0x5319cc
EEArtificialIntelligence* gArtificialIntelligence;   // 0x5319d0
EECheatCodes* gCheatCodes;                  // 0x5319d4
EEUIManager* gUIManager;                    // 0x53191c
EEMouse* gMouse;                            // 0x531924
bool gFreeCamera;                           // 0x5319e8 (EmpireEarth.h)
// the game view and water ripple constants (.rdata 0x442090..0x4420a8, read from memory by both graphics initializers)
static const float kStartViewLeft = 0.0f;
static const float kStartViewRight = 1600.0f;
static const float kStartViewTop = 35.0f;
static const float kStartViewBottom = 1085.0f;
static const float kWaterRipplePeriod = 3.1415927f;
static const float kWaterRippleSpeed = 0.025f;
static const float kWaterRippleAmplitude = 0.05f;
#include "ee/EESaveGameFiles.h"
// the save-game version (.rdata 0x4420ac/0x4420b0, before this unit's vtables 0x4420c0; values from the original)
const unsigned long kSaveGameMajorVersion = 0;
// (Empire Earth's own number is 231, Art of Conquest's 250: the original refuses a saved game newer than itself, so
// the Empire Earth build writes 231. It wrote 250 before; EESaveLoad.cpp still takes those without a mods block.)
const unsigned long kSaveGameMinorVersion = EE_AOC_VALUE(231, 250);
// The version this game writes: its own, or the save layout of a running mod (ee/EEModSaveLayout.h)
// DEVIATION (AoC as a mod): the write version is a value, which a running mod's save layout raises
unsigned long gSaveGameMinorVersion = kSaveGameMinorVersion;
#include "lle/PIMModule.h"
#include "lle/Input System.h"
#include "ee/EEUserInterface.h"

void EEReleaseInstanceMutex(bool inShutdown); // a shutdown routine; the argument is unused
bool EEInitializeDisplay();
void EEInitializeGraphics();
// DEVIATION (AoC as a mod): Art of Conquest's result in both games (Empire Earth's text returns true, its caller there
// ignores it)
bool EEInitializeSounds();    // 0x543557; EEInitializePart1 tests its result in AL
void EEInitializeNetwork();
void EEInitializeDatabase(); // 0x5414a3
void EEInitializeGameObjects(); // 0x542363
EEUserInterface* gUserInterface; // 0x5318f8, created by EEInitializePart1

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// FUNCTION: EE 0x5360ca
// Starts the engine (input, threads, timers), opens the display and initializes graphics, sound, network, the
// database, game objects and the user interface; returns whether the display opened
// DEVIATION (AoC as a mod): opened for override: an expansion starts the engine by its own rule (Art of Conquest: it
// refuses to run without sound, saying so)
EE_OVERRIDABLE(presentation)
bool EEInitializePart1()
{
    long theResult = URegisterShutdown(EEReleaseInstanceMutex);

    ESVERIFY_AT(theResult == keseOK, 762);
    theResult = PIMInitialize();

    ESVERIFY_AT(theResult == keseOK, 766);
    EESetThreadFloatingPoint("EEInitializePart1:PIMInitialize");
    theResult = TSInitialize();

    ESVERIFY_AT(theResult == keseOK, 784);
    EESetThreadFloatingPoint("EEInitializePart1:TSInitialize");
    theResult = TMInitialize();

    ESVERIFY_AT(theResult == keseOK, 802);
    EESetThreadFloatingPoint("EEInitializePart1:TMInitialize");
    bool theInitialized = EEInitializeDisplay();
    if (theInitialized) {
        EEInitializeGraphics();
        EESetThreadFloatingPoint("EEInitializePart1:EEInitializeGraphics");
        theResult = ISInitialize(gInstance, gGameWindow, gResource, 100, 250);

        ESVERIFY_AT(theResult == keseOK, 841);
        EESetThreadFloatingPoint("EEInitializePart1:ISInitialize");
        EEInitializeSounds();
        EESetThreadFloatingPoint("EEInitializePart1:InitializeSounds");
        EEInitializeNetwork();
        EESetThreadFloatingPoint("EEInitializePart1:EEInitializeNetwork");
        EEInitializeDatabase();
        EESetThreadFloatingPoint("EEInitializePart1:EEInitializeDatabase");
        EEInitializeGameObjects();
        EESetThreadFloatingPoint("EEInitializePart1:EEInitializeGameObjects");
        gUserInterface = new EEUserInterface;

        if (gUserInterface == NULL) ESVerify(__FILE__, 929, "gUserInterfaceThread != NULL");
    }
    return theInitialized;
}
#endif   // EE_AOC

#include "lle/GERhombus.h"
#include "ee/EEMouse.h"
#include "ee/RTSMousePointer.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEPhysics.h"

// The three threads' stop members (declared in their headers; their COMDATs 0x140999, 0x144488, 0x1444ac are this
// unit's; the same body as RTSGraphics::Shutdown)
inline void RTSMousePointer::Shutdown()
{
    this->mThread->Post(kThreadMessageQuit, NULL, NULL, true);
    this->mThreadDone->Wait(kTSWaitInfinite);
}

inline void RTSPhysics::Shutdown()
{
    this->mThread->Post(kThreadMessageQuit, NULL, NULL, true);
    this->mThreadDone->Wait(kTSWaitInfinite);
}

inline void EEDataPreLoading::Shutdown()
{
    this->mThread->Post(kThreadMessageQuit, NULL, NULL, true);
    this->mThreadDone->Wait(kTSWaitInfinite);
}
#include "lle/UIControl.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "ee/EEUIManager.h"

void EEShutdownThreads(bool inShutdown); // registered as a shutdown routine (0x544324)
EEMusicManager* gMusicManager;
RTSMousePointer* gMousePointer;
EEGraphics* gGraphics;
EEDataPreLoading* gDataPreLoading;
EEPhysics* gPhysics;

#include <list>
#include "lle/GEPhysicalModel.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EECommunications.h"

#include <typeinfo>
#include "ee/EEUnit.h"

// FUNCTION: EXE 0x54265e
// Creates the texture and model managers, activates the screen at 640x480, sets the default render states,
// creates the render objects and every UI font, and registers the graphics shutdown
void EEInitializeGraphics()
{
    UWideString theResourceName;
    UString theFontName;

    GERectangle theGameView;
    gTextureManager = new GETextureManager(gDataPath);

    ESVERIFY_AT(gTextureManager != NULL, 1332);
    gModelManager = new GEModelManager(gDataPath);

    ESVERIFY_AT(gModelManager != NULL, 1336);
    // DEVIATION: the screen starts at the chosen resolution (was 640x480, then 1024x768 for the menus)
    EESetVideoMode(gGameWindowWidth, gGameWindowHeight, gGamePreferences.mSettings.mGameBitDepth, true);
    gGameWindow->Resize(gGameWindowWidth, gGameWindowHeight);
    long theResult = gRasterizer->ActivateScreen(gGamePreferences.mSettings.GetScreenID(), gTextureManager, gGameWindow,
                                                gGamePreferences.mSettings.GetScreenMode(), false, kPixelFormatZPrefer16);

    ESVERIFY_AT(theResult == keseOK, 1346);
    theGameView.SetLeft(kStartViewLeft); theGameView.SetRight(kStartViewRight); theGameView.SetTop(kStartViewTop); theGameView.SetBottom(kStartViewBottom);
    EESetGameViewRectangle(theGameView);
    gRasterizer->SetFog(0, gGamePreferences.mSettings.GetScreenID());
    GEColor theColor(0.0f, 0.0f, 0.0f);
    gRasterizer->SetFogColor(theColor, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetFogType(0, gGamePreferences.mSettings.GetScreenID());
    theColor = GEColor(1.0f, 1.0f, 1.0f);
    gRasterizer->SetAmbientColor(theColor, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetAmbientIntensity(0.0f, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetColorKeying(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetCulling(kCullCW);
    gRasterizer->SetLighting(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetProjectionMode(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetShading(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetSpecular(0, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetZBuffer(kZBufferDisabled, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetZCompare(kCompareLessEqual, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetDithering(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetAntiAliasing(gGamePreferences.mSettings.mAntiAliasing != false, gGamePreferences.mSettings.GetScreenID());
    EEApplyGraphicsEffects(gGamePreferences.mSettings.GetScreenID());   // DEVIATION: the effects (EEGraphicsEffects.h)
    gRasterizer->SetAlphaTesting(1, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetAlphaTestingCompareState(kCompareGreater, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetAlphaTestingRefValue(0.0f, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetWaitForVSync(gGamePreferences.mSettings.mWaitForVSync, gGamePreferences.mSettings.GetScreenID());
    gRasterizer->SetWaterRippleEffect(kWaterRipplePeriod, kWaterRippleSpeed, kWaterRippleAmplitude);
    gU56535C = new EEROTerrain;
    gU565358 = new EEROGroundShadows;
    gU565354 = new EEROUnits;
    gU565350 = new EEROWater;
    gU565360 = new EEROEffects;
    gResource->GetString(IDS_ARIAL, theResourceName);
    theFontName = (const char*)theResourceName;
    gFontArial8 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 8);

    ESVERIFY_AT(gFontArial8, 1399);
    gFontArial9 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 9);

    ESVERIFY_AT(gFontArial9, 1402);
    gU531930 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 10);

    if (!gU531930) ESVerify(__FILE__, 1405, "gFontArial10"); // Preserve original assert spelling over provisional external identity.
    gU531934 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 12);

    if (!gU531934) ESVerify(__FILE__, 1408, "gFontArial12"); // Preserve original assert spelling over provisional external identity.
    gU531938 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 14);

    if (!gU531938) ESVerify(__FILE__, 1411, "gFontArial14"); // Preserve original assert spelling over provisional external identity.
    gFontArial16 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 16);

    ESVERIFY_AT(gFontArial16, 1414);
    gFontArial18 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 18);

    ESVERIFY_AT(gFontArial18, 1417);
    gFontArial20 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 20);

    ESVERIFY_AT(gFontArial20, 1420);
    gFontArial24 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 24);

    ESVERIFY_AT(gFontArial24, 1423);
    gFontArial36 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 36);

    ESVERIFY_AT(gFontArial36, 1426);
    gFontArial48 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 48);

    ESVERIFY_AT(gFontArial48, 1429);
    gFontArial72 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 72);

    ESVERIFY_AT(gFontArial72, 1432);
    // Each bold font is checked after it is created (the checks below tested the regular fonts again).
    gFontArialBold8 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 8);

    ESVERIFY_AT(gFontArialBold8, 1435);
    gFontArialBold9 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 9);

    ESVERIFY_AT(gFontArialBold9, 1438);
    gFontArialBold10 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 10);

    ESVERIFY_AT(gFontArialBold10, 1441);
    gFontArialBold12 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 12);

    ESVERIFY_AT(gFontArialBold12, 1444);
    gFontArialBold14 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 14);

    ESVERIFY_AT(gFontArialBold14, 1447);
    gFontArialBold16 = UIFontTable::FindOrCreateFont(theFontName, 1, 2, 16);

    ESVERIFY_AT(gFontArialBold16, 1450);
    gResource->GetString(IDS_TIMES_NEW_ROMAN, theResourceName);
    theFontName = (const char*)theResourceName;
    gFontTimesNewRoman9 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 9);

    ESVERIFY_AT(gFontTimesNewRoman9, 1457);
    gFontTimesNewRoman10 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 10);

    ESVERIFY_AT(gFontTimesNewRoman10, 1460);
    gFontTimesNewRoman12 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 12);

    ESVERIFY_AT(gFontTimesNewRoman12, 1463);
    gFontTimesNewRoman14 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 14);

    ESVERIFY_AT(gFontTimesNewRoman14, 1466);
    gResource->GetString(IDS_COURIER_NEW, theResourceName);
    theFontName = (const char*)theResourceName;
    gFontCourier8 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 8);

    ESVERIFY_AT(gFontCourier8, 1473);
    gFontCourier10 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 10);

    ESVERIFY_AT(gFontCourier10, 1476);
    gFontCourier12 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 12);

    ESVERIFY_AT(gFontCourier12, 1479);
    gFontCourier14 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 14);

    ESVERIFY_AT(gFontCourier14, 1482);
    gResource->GetString(IDS_TAHOMA, theResourceName);
    theFontName = (const char*)theResourceName;
    gFontTahoma8 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 8);

    ESVERIFY_AT(gFontTahoma8, 1489);
    gU531994 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 9);

    if (!gU531994) ESVerify(__FILE__, 1492, "gFontTahoma9"); // Preserve original assert spelling over provisional external identity.
    gFontTahoma10 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 10);

    ESVERIFY_AT(gFontTahoma10, 1495);
    gFontTahoma12 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 12);

    ESVERIFY_AT(gFontTahoma12, 1498);
    gFontTahoma14 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 14);

    ESVERIFY_AT(gFontTahoma14, 1501);
    gFontTahoma16 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 16);

    ESVERIFY_AT(gFontTahoma16, 1504);
    gFontTahoma18 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 18);

    ESVERIFY_AT(gFontTahoma18, 1507);
    gFontTahoma20 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 20);

    ESVERIFY_AT(gFontTahoma20, 1510);
    gFontTahoma24 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 24);

    ESVERIFY_AT(gFontTahoma24, 1513);
    gFontTahoma36 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 36);

    ESVERIFY_AT(gFontTahoma36, 1516);
    gFontTahoma48 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 48);

    ESVERIFY_AT(gFontTahoma48, 1519);
    gFontTahoma72 = UIFontTable::FindOrCreateFont(theFontName, 0, 2, 72);

    ESVERIFY_AT(gFontTahoma72, 1522);
    theResult = URegisterShutdown(EEGraphicsShutdown);

    ESVERIFY_AT(theResult == keseOK, 1526);
}

// FUNCTION: EXE 0x5431dc
// Starts the network engine, registers the message types and presents a retail install's join checksum and version
// text (the original checksummed the engine DLLs, databases, AI scripts, models and archive timestamps here)
void EEInitializeNetwork()
{
    FSFileSpec theDirectory;
    theDirectory.SetDirectory(gStartupDirectory);
    long theResult = NEInitialize(theDirectory);

    ESVERIFY_AT(theResult == keseOK, 1578);
    NEMessage::RegisterKnownMessages();
    EEMessage::RegisterKnownMessages();
    theResult = URegisterShutdown(EEEmptyShutdown);

    ESVERIFY_AT(theResult == keseOK, 1586);
    // DEVIATION: the join checksum and version text are a retail install's, constants, not a sum over the game's
    // files: this program has no DLLs and lays its data out otherwise, so no sum of its own is a retail install's
    // (ee/EEJoinIdentity.h)
    EEJoinIdentityStart();
}

// FUNCTION: EXE 0x53fa74
// Registers the saved game's persistent sections (checksum, map, scenario, players, world, effects, ...)
// (called from the start-up 0x540d73)
void EERegisterPersistents()
{
    std::vector<EETeam> theUnused;
    FSPersistentList::Instance()->RegisterPersistent(new EEPChecksum(true));
    FSPersistentList::Instance()->RegisterPersistent(new EEPTGeneric<unsigned long>(2));
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEMap>(4));
    FSPersistentList::Instance()->RegisterPersistent(new EEPTRestorable<GE3DPoint>(GE3DPoint(), 3));
    FSPersistentList::Instance()->RegisterPersistent(new EEPPlayerHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEScenarioManager>(6));
    FSPersistentList::Instance()->RegisterPersistent(new EEPWorldHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPMultiplayerHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEEffectManager>(0xa));
    FSPersistentList::Instance()->RegisterPersistent(new EEPCalamityHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEEnvironmentManager>(0xc));
    long theResult = URegisterShutdown(FSPersistentList::Shutdown);
    ESVERIFY_AT(theResult == keseOK, 1863);
}

// FUNCTION: EXE 0x53fc7c
// Creates the game timer
void EECreateGameTimer()
{
    sTimer = new TMTimer(0, 0, true);
    ESVERIFY_AT(sTimer != NULL, 1876);
}

#include "lle/GE3DLine.h"
#include "lle/GELine.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "ee/EEUIFMGStatusBox.h"
#include "ee/EEUIMiniMap.h"
#include "ee/EERenderObject.h"
#include "ee/EERenderLists.h"
#include "ee/EEROUnits.h"
#include "ee/EEROTerrain.h"
#include "ee/EEROGroundShadows.h"
#include "ee/EEEffect.h"
#include "ee/EEE2DParticle.h"
#include "ee/EEE3DParticle.h"

void CreatePlaneModels(); // actual cdecl effect-media reset, defined in EEEffect.cpp

// FUNCTION: EXE 0x53fcbc
// Loads the status box icons, mini map, effect, unit, sky and ground shadow media
void EELoadGameMedia()
{
    EEUIFMGStatusBox::LoadIcons();
    EEUIMiniMap::LoadMedia();
    CreatePlaneModels();
    EEROUnits::LoadMedia();
    EEROTerrain::CreateSkyModel();
    EEROGroundShadows::CreateShadowModel();
}


// The two original zero-initialized search-path pointers, written here after the replacements are populated.
FSPath* gDataPath;
FSPath* gCivilizationDataPath; // 0x53190c (provisional name)

// FUNCTION: EXE 0x53fe97
// Builds the data search path and the civilization path, replacing the previous ones. The data is the game's own
// Data folder (the data root's: the executable's directory), holding the content of both retail archives and the
// original game's loose data (tools/open_data.py). The original searched four places: this install's Data\data.ssa
// and Data\, then the original Empire Earth's (its install path from the registry); the original game is no longer
// needed. A Data\data.ssa is still mounted when present (an install copy), behind the folder as before.
void EEShowSinglePlayerScreen()
{
    FSArchive theArchive;
    FSFileSpec theArchiveFile;
    FSFileSpec theDirectory;
    FSPath* theDataPath = new FSPath;
    FSPath* theCivilizationPath = new FSPath;
    theArchiveFile.SetVolume(gStartupVolume);
    theArchiveFile.SetDirectory(gStartupDirectory + "data\\");
    theArchiveFile.SetFile("data" + gU530B88);
    if (PlatPathGetAttributes(gStartupVolume + gStartupDirectory + "data\\data" + gU530B88) != PLAT_ATTR_INVALID) {
        theArchive.SetArchive(theArchiveFile);
        theDataPath->AddArchive(theArchive, true);
    }
    theDirectory.SetVolume(gStartupVolume);
    theDirectory.SetDirectory(gStartupDirectory + "data\\");
    theDataPath->AddDirectory(theDirectory, true);
    // DEVIATION: the running mods' own Data folders go ahead of the game's (ee/EEModManager.h); nothing without a mod
    EEModAddDataDirectories(theDataPath);
    theDirectory.SetVolume(gStartupVolume);
    theDirectory.SetDirectory(EEGetCivilizationDirectory(true));
    theCivilizationPath->AddDirectory(theDirectory, true);
    if (gDataPath != NULL)
        gDataPath->Dereference();
    if (gCivilizationDataPath != NULL)
        gCivilizationDataPath->Dereference();
    gCivilizationDataPath = theCivilizationPath;
    gDataPath = theDataPath;
}

// FUNCTION: EXE 0x54013d
// Creates the game state, empty
EEGameState::EEGameState()
    : mChecksum(true)
{
    this->Init();
}

// FUNCTION: EXE 0x5401da
// Destroys the game state, clearing it
EEGameState::~EEGameState()
{
    this->Clear();
}

// the game view in 1600 x 1200 layout units -> the window (reloaded at each use: named consts; 0x44217c, 0x4413bc)
static const float kGameViewScaleX = 0.000625f;
static const float kGameViewScaleY = 0.00083333335f;
// DEVIATION: not in the original (windowed mode). The rectangle the game view was last given, which a window of
// another size is given again (EEResizeGameScreen)
static GERectangle sGameView(kStartViewLeft, kStartViewTop, kStartViewRight, kStartViewBottom);

// FUNCTION: EXE 0x540251
// Sets the viewport to the rectangle (given in 1600x1200 layout units, scaled to the window unless the camera is
// free) and stops camera following
void EESetGameViewRectangle(const GERectangle& inRectangle)
{
    GERectangle theRectangle;
    if (gFreeCamera == false) {
        float theWidth = (float)gGameWindowWidth;
        theRectangle.SetLeft(inRectangle.GetLeft() * kGameViewScaleX * theWidth);
        theRectangle.SetRight(inRectangle.GetRight() * kGameViewScaleX * theWidth);
        float theHeight = (float)gGameWindowHeight;
        // DEVIATION: down the window where the UI scale holds the HUD (was the offset * kGameViewScaleY * theHeight)
        theRectangle.SetTop(UIAnchor::GetVerticalPoint(inRectangle.GetTop() * kGameViewScaleY, gGameWindowWidth,
                                                       gGameWindowHeight));
        theRectangle.SetBottom(UIAnchor::GetVerticalPoint(inRectangle.GetBottom() * kGameViewScaleY, gGameWindowWidth,
                                                          gGameWindowHeight));
        theRectangle.RoundToNearest();
    } else
        theRectangle = inRectangle;
    sGameView = inRectangle;
    gViewport.SetViewRectangle(theRectangle);
    gB529066 = false;
    gCameraFollowing = false;
    gB529068 = false;
}

// DEVIATION: not in the original. The rectangle the game view was last given (EESetGameViewRectangle)
const GERectangle& EEGetGameViewRectangle()
{
    return sGameView;
}

// FUNCTION: EXE 0x540976
// Sets the mouse's bounds and clamps its position into them

// FUNCTION: EXE 0x540999
// Tells the mouse pointer thread to quit and waits until it has
// RTSMousePointer::Shutdown (inline, defined above)

#include "GEWindow.h"

// FUNCTION: EXE 0x54382b
// Creates the music manager, mouse pointer, graphics, data preloading and physics threads; registers their shutdown
void EEInitializeThreads()
{
    gMusicManager = new EEMusicManager(&gConductor->GetConductor(), 0);

    ESVERIFY_AT(gMusicManager != NULL, 2006);
    gMousePointer = new RTSMousePointer(gMouse, gGameWindow, 0);

    if (gMousePointer == NULL) ESVerify(__FILE__, 2010, "gMousePointerThread != NULL");
    gGraphics = new EEGraphics(gRasterizer, gGamePreferences.mSettings.GetScreenID(), gMouse, gUIManager, 0);

    if (gGraphics == NULL) ESVerify(__FILE__, 2018, "gGraphicsThread != NULL");
    gDataPreLoading = new EEDataPreLoading(0);

    if (gDataPreLoading == NULL) ESVerify(__FILE__, 2022, "gDataPreLoadingThread != NULL");
    gPhysics = new EEPhysics(gGraphics, sTimer);

    if (gPhysics == NULL) ESVerify(__FILE__, 2026, "gPhysicsThread != NULL");
    long theResult = URegisterShutdown(EEShutdownThreads);

    ESVERIFY_AT(theResult == keseOK, 2030);
}

// FUNCTION: EXE 0x5409bd
// Switches the screen to the mode of that size and depth (optionally the lowest refresh above 60 Hz), resizes
// the window and clears both surfaces; does nothing when the mode is already active
void EESetVideoMode(unsigned long inWidth, unsigned long inHeight, unsigned long inBitCount, bool inPreferRefresh)
{
    unsigned long theModeCount = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->GetModeCount();
    unsigned long theScreen = gGamePreferences.mSettings.GetScreenID();
    unsigned long theRefresh = 0;
    GEVideoMode theVideoMode = gRasterizer->GetScreen(theScreen)->GetCurrentMode();
    bool theChanged = theVideoMode.mWidth != inWidth || theVideoMode.mHeight != inHeight || theVideoMode.mBitCount != inBitCount;
    if (theChanged) {
    unsigned long theMode;
    if (inPreferRefresh) {
        theMode = theModeCount;
        for (unsigned long i = 0; i < theModeCount; i++) {
            theVideoMode = gRasterizer->GetScreen(theScreen)->GetMode(i);
            if (theVideoMode.mWidth == inWidth && theVideoMode.mHeight == inHeight && theVideoMode.mBitCount == inBitCount
                && (theMode == theModeCount || (theRefresh == 60 && theVideoMode.mRefreshRate > 60)
                    || (theVideoMode.mRefreshRate > 60 && theVideoMode.mRefreshRate < theRefresh))) {
                theRefresh = theVideoMode.mRefreshRate;
                theMode = i;
            }
        }
    } else {
        for (theMode = 0; theMode < theModeCount; theMode++) {
            theVideoMode = gRasterizer->GetScreen(theScreen)->GetMode(theMode);
            if (theVideoMode.mWidth == inWidth && theVideoMode.mHeight == inHeight && theVideoMode.mBitCount == inBitCount)
                break;
        }
    }

    // DEVIATION: a window has any size (windowed mode). The screen's mode is switched for full screen only
    // (DX7Screen::SetMode), so for a window a size that is no listed mode is taken as it is
    bool theIsListed = theMode < theModeCount;
    ESVERIFY_AT(theIsListed || !gGamePreferences.mSettings.GetFullScreen(), 2477);
    if (theIsListed)
        gRasterizer->GetScreen(theScreen)->SetMode(theMode);
    gGameWindow->Resize(inWidth, inHeight);
    GE2DPoint theOrigin = gGameWindow->GetClientOrigin();
    GE2DPoint theEnd(theOrigin.GetX() + (float)gGameWindow->GetWidth(), theOrigin.GetY() + (float)gGameWindow->GetHeight());
    if (gRasterizer->GetPrimarySurface(theScreen) != NULL) {
        GEColor theBlack(0.0f, 0.0f, 0.0f);
        GERectangle theRectangle(theOrigin, theEnd);
        gRasterizer->GetPrimarySurface(theScreen)->Clear(theRectangle, theBlack, 1.0f);
    }
    if (gRasterizer->GetSecondarySurface(theScreen) != NULL) {
        GEColor theBlack(0.0f, 0.0f, 0.0f);
        GERectangle theRectangle(theOrigin, theEnd);
        gRasterizer->GetSecondarySurface(theScreen)->Clear(theRectangle, theBlack, 1.0f);
    }
    if (theIsListed)
        theVideoMode = gRasterizer->GetScreen(theScreen)->GetMode(theMode);
    else {
        theVideoMode.mWidth = inWidth;
        theVideoMode.mHeight = inHeight;
        theVideoMode.mBitCount = inBitCount;
    }
    ESDebugOut("!::EESetVideoMode: Video mode changed to %ldx%ldx%ld at %ldHz.\n",
               theVideoMode.mWidth, theVideoMode.mHeight, theVideoMode.mBitCount, theVideoMode.mRefreshRate);
    } else {
        ESDebugOut("!::EESetVideoMode: Requested video mode is already active.\n");
    }
}

// SYNTHETIC: EXE 0x540ccf
// (the scalar deleting destructor, emitted with the vtable; slot EEGameState+0x0)

// FUNCTION: EXE 0x540ceb
// Stops the music, ambient sounds (disabling them) and every one-shot sound
// (EEWorld::Clear and the main game form call it)
void EEStopAllSounds()
{
    if (gMusicManager)
        gMusicManager->Stop();
    gAmbientSoundManager.StopSounds();
    gAmbientSoundManager.SetEnabled(false);
    gSoundManager->StopAllOneShotSounds();
}

void ReleasePlaneModels(); // effect media cleanup, defined in EEEffect.cpp

// FUNCTION: EXE 0x540d1e
// Releases the status box icons, mini map, effect, unit, sky and ground shadow media
void EEUnloadGameMedia()
{
    EEUIFMGStatusBox::UnloadIcons();
    EEUIMiniMap::UnloadMedia();
    ReleasePlaneModels();
    EEROUnits::ReleaseMedia();
    EEROTerrain::ReleaseSkyModels();
    EEROGroundShadows::ReleaseShadowModel();
}

// FUNCTION: EXE 0x540d3c
// Points the texture, model and sound managers at the data search path
void EESetDataPaths()
{
    gTextureManager->SetTexturePath(gDataPath);
    gModelManager->SetModelPath(gDataPath);
    gSoundManager->SetPath(gDataPath);
}

#include "lle/TSReadWriteLock.h"

// FUNCTION: EXE 0x5411a2
// Ends the current game: pauses graphics and physics, releases the scene, deletes the communications, and
// clears the world and game state under the world lock
void EEClearGame()
{
    gGraphics->PostPause();
    for (bool theStarted = gGraphics->mIsPaused; theStarted == false; theStarted = gGraphics->mIsPaused)
        PlatSleep(1);
    gPhysics->mThread->Post(0x402, NULL, NULL, true);
    while (gPhysics->mTimerRunning)
        PlatSleep(1);
    gGraphics->PostReleaseScene();
    gGraphics->PostMessage50AAndWait();
    gDataPreLoading->WaitForMessageQueue();
    if (gCommunications != NULL) {
        NESynchronousCommunications* theCommunications = gCommunications;
        gCommunications = NULL;
        delete theCommunications;
    }
    gWorld.mLock->WriteLock();
    gWorld.Clear();
    gGameState.Clear();
    gPhysics->PostInit();
    gGameScreenActive = false;
    gWorld.mLock->WriteUnlock();
}

// FUNCTION: EXE 0x541481
// Creates the game threads and registers the saved game's persistent sections
void EEInitializePart2()
{
    EEInitializeThreads();
    EESetThreadFloatingPoint("EEInitializePart2:EEInitializeThreads");
    EERegisterPersistents();
    EESetThreadFloatingPoint("EEInitializePart2:EEInitializePersistentList");
    // DEVIATION: the camera starts in the zoom mode config.ini's ZoomStyle names (F2's last choice,
    // EEGamePreferences::SetZoomStyle); the original started each run in mode 0 and took the setting only when the
    // scenario editor closed
    long theZoomStyle = gGamePreferences.GetSettings().mZoomStyle;
    gWorld.mCameraControl.mMode = theZoomStyle >= 0 && theZoomStyle <= 2 ? theZoomStyle : 0;
}

// FUNCTION: EXE 0x54260b
// Creates the AI scheduler with no computer players and a 1000 ms update interval

// SYNTHETIC: EXE 0x542639
// (the scalar deleting destructor, emitted with the vtable; slot EEArtificialIntelligence+0x0, stores EEArtificialIntelligence vtable)

// FUNCTION: EXE 0x54318c
// Sizes the memory pools for tile unit lists, sounds, doppelgangers and 2D/3D particles
void EEInitGamePools()
{
    EETile::SetUnitListPoolSize(500, 100);
    SESoundManager::InitializeSoundsPool(500, 100, 10);
    gDoppelgangerManager.SetPoolSize(500, 100);
    gDoppelgangerManager.SetComplexPoolSize(100, 100);
    EEE2DParticle::SetPoolSize(256, 20);
    EEE3DParticle::SetPoolSize(256, 20);
}


#ifdef _WIN32
static HANDLE sInstanceMutex;               // 0x5319dc
#endif
// The names the game goes by: its window's class and title, and the mutex a second copy finds
EE_BASE_ONLY(static const char kGameWindowClass[] = "SSSI Empire Earth";)
EE_AOC_ONLY(static const char kGameWindowClass[] = "Empire Earth Expansion";)
EE_BASE_ONLY(static const char kGameWindowTitle[] = "Empire Earth";)
EE_AOC_ONLY(static const char kGameWindowTitle[] = "Empire Earth: The Art of Conquest";)
EE_BASE_ONLY(static const char kGameInstanceMutex[] = "StainlessSteelStudiosPresentsEmpireEarth";)
EE_AOC_ONLY(static const char kGameInstanceMutex[] = "MadDocSoftwarePresentsEmpireEarthExpansion";)

// FUNCTION: EXE 0x54398d
// Creates the single-instance mutex; returns false when another copy of the game already holds it
// (called by the start-up 0x540d73)
bool EECreateInstanceMutex()
{
#ifdef _WIN32   // (the test harness finds the GetLastError call here: keep it direct)
    sInstanceMutex = CreateMutex(NULL, FALSE, kGameInstanceMutex);
    if (sInstanceMutex != NULL && GetLastError() == 0)
        return true;
    return false;
#else
    return PlatSystemSingleInstance(kGameInstanceMutex) != 0;
#endif
}

#include "lle/GEMovie.h"
#include "lle/ISEntity.h"

void EEChangeGameScreen(unsigned long inWidth, unsigned long inHeight, bool inFullScreen); // defined below

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// FUNCTION: EE 0x538867
// Plays the Sierra, Stainless Steel Studios and Empire Earth intro movies (Escape, Space or a click skips one),
// then switches to 1024x768; none when inSkipMovies (the command line hosts or joins a game)
// DEVIATION (AoC as a mod): opened for override: an expansion plays its own intro movies (Art of Conquest: its
// developer's movie); Art of Conquest's argument list in both games (inSkipMovies)
EE_OVERRIDABLE(presentation)
void EEPlayIntroMovies(bool inSkipMovies)
{
    std::vector<UString> theMovies;
    // DEVIATION (movies are MPEG-1): the black between and after the movies covers the whole back buffer (the
    // original's 640x480 was its whole screen; ours is the chosen resolution, so it left the rest of the last frame)
    GESurface* theBackBuffer = gRasterizer->GetSecondarySurface(gGamePreferences.mSettings.GetScreenID());
    GERectangle theRectangle(0.0f, 0.0f, (float)(long)theBackBuffer->GetWidth(), (float)(long)theBackBuffer->GetHeight());
    long thePriority = TSScheduler::GetCurrentThread()->GetPriority();
    TSScheduler::GetCurrentThread()->SetPriority(PLAT_PRIORITY_NORMAL);
    PlatWindowRaise(gGameWindow->GetOSRepresentation());
    gRasterizer->SetWaitForVSync(true, gGamePreferences.mSettings.GetScreenID());
    gISMouse->Resume();
    gISKeyboard->Resume();
    // DEVIATION (movies are MPEG-1): the converted movies the data holds, X.mpg for the original's X.bik (DX7Movie)
    theMovies.push_back("Movies\\Sierra.mpg");
    theMovies.push_back("Movies\\SSSI.mpg");
    theMovies.push_back("Movies\\Empire Earth.mpg");
    for (std::vector<UString>::iterator it = theMovies.begin(); it != theMovies.end() && inSkipMovies == false; it++) {
        FSFileSpec* theFile;
        if (gDataPath->FindFile(*it, theFile) != kErrorOK)
            continue;
        // DEVIATION (movies are MPEG-1): the whole screen, the movie fitted into it with its shape kept (DX7Movie);
        // the original's 640x480 rectangle was its whole screen
        GEMovie* theMovie = gRasterizer->CreateMovie(*theFile, gGamePreferences.mSettings.GetScreenID());
        if (theMovie != NULL) {
            long theResult;
            do {
                unsigned long theMessage;
                void* theParameter1;
                void* theParameter2;
                gUserInterface->mThread->Receive(theMessage, theParameter1, theParameter2);
                theResult = theMovie->RenderFrame();
                if (theResult == kErrorOK)
                    theResult = gRasterizer->ShowScene(gGamePreferences.mSettings.GetScreenID());
                if (theResult != kErrorOK && theResult != 7)
                    gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->RestoreAllSurfaces();
                gISMouse->Refresh();
                gISKeyboard->Refresh();
                ISEntity* theEntity;
                gISKeyboard->GetEntity(kKeyEscape, theEntity);
                if (theEntity->JustPressed())
                    theResult = 7;
                gISKeyboard->GetEntity(kKeySpace, theEntity);
                if (theEntity->JustPressed())
                    theResult = 7;
                gISMouse->GetEntity(kMouseLeftButton, theEntity);
                if (theEntity->JustPressed())
                    theResult = 7;
                PlatSleep(1);
            } while (theResult != 7);
            gRasterizer->Clear(GEColor(0.0f, 0.0f, 0.0f), theRectangle, gGamePreferences.mSettings.GetScreenID());

            gRasterizer->ShowScene(gGamePreferences.mSettings.GetScreenID());
            theMovie->Stop();
            theMovie->Dereference();
        }
        delete theFile;
    }
    gRasterizer->Clear(GEColor(0.0f, 0.0f, 0.0f), theRectangle, gGamePreferences.mSettings.GetScreenID());

    gRasterizer->ShowScene(gGamePreferences.mSettings.GetScreenID());
    EEChangeGameScreen(gGameWindowWidth, gGameWindowHeight, false);   // DEVIATION: the chosen resolution (was 1024x768)
    gISMouse->Suspend();
    gISKeyboard->Suspend();
    gRasterizer->SetWaitForVSync(gGamePreferences.mSettings.mWaitForVSync, gGamePreferences.mSettings.GetScreenID());
    TSScheduler::GetCurrentThread()->SetPriority(thePriority);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x543cf0
// Closes the single-instance mutex, ends the debug recording and saves the preferences
// (no direct caller: registered as a shutdown routine)
void EEReleaseInstanceMutex(bool inShutdown)
{
#ifdef _WIN32
    CloseHandle(sInstanceMutex);
#endif
    ESEndRecording();
    gGamePreferences.Save();
}

// Database shutdown is defined with the startup family below.


#include "ee/EEDisplayDevices.h"

void DeleteEffectBatchBuffers(); // effect-render cleanup, defined in EEEffect.cpp
extern std::vector<GETexture*> gU4E8EF0; // defined in EERenderObject.cpp
unsigned long sOriginalVideoMode; // 0x52a1a8: the video mode index found at start-up, restored at shutdown

// FUNCTION: EXE 0x543ece
// Releases models, textures and fonts, restores the start-up video mode, destroys the game window and deletes
// the render objects and the texture and model managers
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x538d76): the space-cliff
// textures are released too, a list only Art of Conquest's text fills (EERenderObject.cpp), empty in a base game
void EEGraphicsShutdown(bool inShutdown)
{
    gModelManager->RemoveAllModels();
    for (unsigned long i = 0; i < gU4E8EF0.size(); i++)
        gU4E8EF0[i]->Dereference();
    gTextureManager->RemoveAllTextures();
    gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->SetMode(sOriginalVideoMode);
    gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->Release(gGameWindow);
    gFontTimesNewRoman9->Dereference();
    gFontTimesNewRoman10->Dereference();
    gFontTimesNewRoman12->Dereference();
    gFontTimesNewRoman14->Dereference();
    gFontArial8->Dereference();
    gFontArial9->Dereference();
    gU531930->Dereference();
    gU531934->Dereference();
    gU531938->Dereference();
    gFontArial16->Dereference();
    gFontArial18->Dereference();
    gFontArial20->Dereference();
    gFontArial24->Dereference();
    gFontArial36->Dereference();
    gFontArial48->Dereference();
    gFontArial72->Dereference();
    gFontArialBold8->Dereference();
    gFontArialBold9->Dereference();
    gFontArialBold10->Dereference();
    gFontArialBold12->Dereference();
    gFontArialBold14->Dereference();
    gFontArialBold16->Dereference();
    gFontCourier8->Dereference();
    gFontCourier10->Dereference();
    gFontCourier12->Dereference();
    gFontCourier14->Dereference();
    gFontTahoma8->Dereference();
    gU531994->Dereference();
    gFontTahoma10->Dereference();
    gFontTahoma12->Dereference();
    gFontTahoma14->Dereference();
    gFontTahoma16->Dereference();
    gFontTahoma18->Dereference();
    gFontTahoma20->Dereference();
    gFontTahoma24->Dereference();
    gFontTahoma36->Dereference();
    gFontTahoma48->Dereference();
    gFontTahoma72->Dereference();
    gDisplayRasterizers.clear();
    delete gGameWindow;
    gGameWindow = NULL;
    DeleteEffectBatchBuffers();
    gRasterizer->Deactivate();
    delete gU565350;
    gU565350 = NULL;
    delete gU565358;
    gU565358 = NULL;
    delete gU56534C;
    gU56534C = NULL;
    delete gU56535C;
    gU56535C = NULL;
    delete gU565354;
    gU565354 = NULL;
    delete gU565360;
    gU565360 = NULL;
    delete gTextureManager;
    gTextureManager = NULL;
    delete gModelManager;
    gModelManager = NULL;
}

// SYNTHETIC: EXE 0x54423e
// (the scalar deleting destructor, emitted with the vtable; )

// SYNTHETIC: EXE 0x54425b
// (the scalar deleting destructor, emitted with the vtable; )

// SYNTHETIC: EXE 0x544278
// (the scalar deleting destructor, emitted with the vtable; )

#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEMiniMap.h"

class GELODPolygon;
class GELODVertex;

// FUNCTION: EXE 0x544295
// Releases the particle and complex unit pools and logs the list node pools' statistics
// (EEDeleteDatabase passes true; the argument is not read)
void EEReleaseGamePools(bool inShutdown)
{
    EEE3DParticle::ReleasePool();
    EEE2DParticle::ReleasePool();
    EEComplexUnit::ReleasePool();
    UList<EEMiniMapDot>::sNodePool.DumpStats(false);
    UList<EEMiniMapUnitDot>::sNodePool.DumpStats(false);
    UList<GELODPolygon*>::sNodePool.DumpStats(false);
    UList<GELODVertex*>::sNodePool.DumpStats(false);
    UList<EEComplexUnit*>::sNodePool.DumpStats(false);
}

// FUNCTION: EXE 0x5442e0
// Releases the attack target, tile unit list and doppelganger pools
void EEReleaseUnitPools()
{
    EECPAttackSubGroup::ReleaseTargetPool();
    EETile::ReleaseUnitListPool();
    gDoppelgangerManager.Release();
}

// FUNCTION: EXE 0x5442f4
// Does nothing (the network start-up registers it as its shutdown routine)
void EEEmptyShutdown(bool inShutdown)
{
}

// FUNCTION: EXE 0x5442f5
// Deletes the sound manager, logs its memory pool and frees the pool and its locks
// (no direct caller: registered as a shutdown routine)
void EEDeleteSoundManager(bool inShutdown)
{
    delete gSoundManager;
    gSoundManager = NULL;
    SESoundManager::DumpMemoryPoolInfo();
    SESoundManager::CleanupMemoryPoolAndDestroyCriticalSections();
}

#include "ee/EEWonNet.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUnitPicker.h"

// FUNCTION: EXE 0x544324
// Stops physics, deletes the communications and WON connection, then shuts down and deletes the physics, data
// preloading, graphics and mouse pointer threads, the music manager and the user interface
void EEShutdownThreads(bool inShutdown)
{
    gPhysics->mThread->Post(0x402, NULL, NULL, true);
    while (gPhysics->mTimerRunning)
        PlatSleep(1);
    delete gCommunications;
    gCommunications = NULL;
    EEWonNet* theWonNet = gWonNet;
    gWonNet = NULL;
    delete theWonNet;
    gMousePointer->mThread->Post(0x402, NULL, NULL, true);
    while (gMousePointer->mIsShown)
        PlatSleep(1);
    gGraphics->PostPause();
    for (bool theStarted = gGraphics->mIsPaused; theStarted == false; theStarted = gGraphics->mIsPaused)
        PlatSleep(1);
    gPhysics->Shutdown();
    delete gPhysics;
    gPhysics = NULL;
    gDataPreLoading->Shutdown();
    delete gDataPreLoading;
    gDataPreLoading = NULL;
    gGraphics->Shutdown();
    delete gGraphics;
    gGraphics = NULL;
    gMousePointer->Shutdown();
    delete gMousePointer;
    gMousePointer = NULL;
    delete gMusicManager;
    gMusicManager = NULL;
    delete gUserInterface;
    gUserInterface = NULL;
    gUnitPicker.Reset();
}

// FUNCTION: EXE 0x544488
// Tells the physics thread to quit and waits until it has
// RTSPhysics::Shutdown (inline, defined above)

// FUNCTION: EXE 0x5444ac
// Tells the data preloading thread to quit and waits until it has
// EEDataPreLoading::Shutdown (inline, defined above)

#include "ee/EECameraControl.h"
#include "ee/EEButtonObject.h"

void CreateEffectBatchBuffers(); // effect reset, defined in EEEffect.cpp
extern bool sIconsLoaded; // the status box's icons-loaded flag (defined in EEUIFMGStatusBox's unit)

// FUNCTION: EXE 0x540306
// Re-creates the display at the new size (full screen or not): reactivates the rasterizer, resets render states
// and the camera, reloads mouse, textures, buttons and icons and restarts the mouse pointer thread
void EEChangeGameScreen(unsigned long inWidth, unsigned long inHeight, bool inFullScreen)
{
    GERectangle theGameView;
    GE2DPoint theOrigin = gGameWindow->GetClientOrigin();
    unsigned long theScreen = gGamePreferences.mSettings.GetScreenID();
    GERectangle theOldRectangle(theOrigin, GE2DPoint(theOrigin.mX + (float)gGameWindow->GetWidth(),
                                                    theOrigin.GetY() + (float)gGameWindow->GetHeight()));
    unsigned long thePrecision = UMGetFloatingPointPrecision();
    bool theHadPointer = false;
    if (gMousePointer != NULL) {
        theHadPointer = true;
        gMousePointer->Shutdown();
        delete gMousePointer;
        gMousePointer = NULL;
    }
    gMouse->Release();
    if (gRasterizer->GetIsActivated()) {
        GEColor theBlack(0.0f, 0.0f, 0.0f);
        gRasterizer->GetPrimarySurface(theScreen)->Clear(theOldRectangle, theBlack, 1.0f);
        theBlack = GEColor(0.0f, 0.0f, 0.0f);
        gRasterizer->GetSecondarySurface(theScreen)->Clear(theOldRectangle, theBlack, 1.0f);
        gRasterizer->GetScreen(theScreen)->Release(gGameWindow);
        DeleteEffectBatchBuffers();
        gRasterizer->Deactivate();
    }
    long theResult = gRasterizer->Activate();

    ESVERIFY_AT(theResult == keseOK, 2978);
    CreateEffectBatchBuffers();
    theResult = gRasterizer->GetScreen(theScreen)->Capture(gGameWindow, gGamePreferences.mSettings.GetFullScreen());

    ESVERIFY_AT(theResult == keseOK, 2987);
    EESetVideoMode(inWidth, inHeight, gGamePreferences.mSettings.mGameBitDepth, true);
    gGameWindow->Resize(inWidth, inHeight);
    // DEVIATION: the settings' UI scale is taken with the screen's size (lle/UIAnchor.h): the game view below and the
    // forms laid out after this go by it
    UIAnchor::SetScale(gGamePreferences.mSettings.mMenuUIScale * 0.01f, gGamePreferences.mSettings.mHUDUIScale * 0.01f);
    theResult = gRasterizer->ActivateScreen(theScreen, gTextureManager, gGameWindow,
                                           gGamePreferences.mSettings.GetScreenMode(), inFullScreen,
                                           gGamePreferences.mSettings.mGameBitDepth == 16 ? 12 : 13);

    ESVERIFY_AT(theResult == keseOK, 3004);
    if (gGraphics != NULL)
        gGraphics->SetSurface(gRasterizer->GetSecondarySurface(theScreen));
    gWorld.mCameraControl.ResetZoom();
    gWorld.mCameraControl.SetChanged();
    theGameView.SetLeft(kStartViewLeft); theGameView.SetRight(kStartViewRight); theGameView.SetTop(kStartViewTop); theGameView.SetBottom(kStartViewBottom);
    EESetGameViewRectangle(theGameView);
    gRasterizer->SetFog(0, theScreen);
    GEColor theColor(0.0f, 0.0f, 0.0f);
    gRasterizer->SetFogColor(theColor, theScreen);
    gRasterizer->SetFogType(0, theScreen);
    theColor = GEColor(1.0f, 1.0f, 1.0f);
    gRasterizer->SetAmbientColor(theColor, theScreen);
    gRasterizer->SetAmbientIntensity(0.0f, theScreen);
    gRasterizer->SetColorKeying(1, theScreen);
    gRasterizer->SetCulling(kCullCW);
    gRasterizer->SetLighting(1, theScreen);
    gRasterizer->SetShading(1, theScreen);
    gRasterizer->SetSpecular(0, theScreen);
    gRasterizer->SetZBuffer(kZBufferDisabled, theScreen);
    gRasterizer->SetZCompare(kCompareLessEqual, theScreen);
    gRasterizer->SetDithering(1, theScreen);
    gRasterizer->SetAntiAliasing(gGamePreferences.mSettings.mAntiAliasing != false, theScreen);
    EEApplyGraphicsEffects(theScreen);   // DEVIATION: the effects (EEGraphicsEffects.h)
    gRasterizer->SetAlphaTesting(1, theScreen);
    gRasterizer->SetAlphaTestingCompareState(kCompareGreater, theScreen);
    gRasterizer->SetAlphaTestingRefValue(0.0f, theScreen);
    gRasterizer->SetWaitForVSync(gGamePreferences.mSettings.mWaitForVSync, theScreen);
    gRasterizer->SetWaterRippleEffect(kWaterRipplePeriod, kWaterRippleSpeed, kWaterRippleAmplitude);
    GERectangle theRectangle(theOrigin, GE2DPoint(theOrigin.mX + (float)gGameWindow->GetWidth(),
                                                 theOrigin.mY + (float)gGameWindow->GetHeight()));
    theColor = GEColor(0.0f, 0.0f, 0.0f);
    gRasterizer->GetPrimarySurface(theScreen)->Clear(theRectangle, theColor, 1.0f);
    theColor = GEColor(0.0f, 0.0f, 0.0f);
    theRectangle = GERectangle(theOrigin, GE2DPoint(theOrigin.mX + (float)gGameWindow->GetWidth(),
                                                 theOrigin.mY + (float)gGameWindow->GetHeight()));
    gRasterizer->GetSecondarySurface(theScreen)->Clear(theRectangle, theColor, 1.0f);
    theRectangle = GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth(), (float)gGameWindow->GetHeight());
    gMouse->SetBounds(theRectangle);
    gMouse->Load(gRasterizer->GetScreen(theScreen));
    theResult = gTextureManager->RefreshAllTextures();

    ESVERIFY_AT(theResult == keseOK, 3070);
    EEButtonObject::Reload();
    if (sIconsLoaded == true) {
        EEUIFMGStatusBox::ReloadIcons();
        EEUIFMGStatusBox::UnloadIcons();
        EEUIFMGStatusBox::LoadIcons();
    }
    if (theHadPointer) {
        gMousePointer = new RTSMousePointer(gMouse, gGameWindow, 0);

        if (gMousePointer == NULL) ESVerify(__FILE__, 3094, "gMousePointerThread != NULL");
    }
    if (gMousePointer != NULL)
        gMousePointer->mThread->Post(0x405, gRasterizer->GetPrimarySurface(gGamePreferences.mSettings.GetScreenID()), NULL, true);
    UMSetFloatingPointPrecision(thePrecision);
    if (UMGetFloatingPointRoundingMode() != 0)
        UMSetFloatingPointRoundingMode(0);
}

// DEVIATION: not in the original (windowed mode). Gives the game the size the player gave its window: of what
// EEChangeGameScreen does, only what goes by the size. The screen is kept, with its textures, the buttons' and the
// icons' pictures and the mouse pointer's thread; its back buffer and Z-buffer are made again
// (GERasterizer::ResizeScreen). The camera keeps its zoom, and the game view the rectangle it has (the whole view,
// or what a cinematic's bars leave of it)
void EEResizeGameScreen(unsigned long inWidth, unsigned long inHeight, bool inZBuffer)
{
    unsigned long theScreen = gGamePreferences.mSettings.GetScreenID();
    gGameWindow->Resize(inWidth, inHeight);
    long theResult = gRasterizer->ResizeScreen(theScreen, gGameWindow, inZBuffer,
                                              gGamePreferences.mSettings.mGameBitDepth == 16 ? 12 : 13);

    ESVERIFY(theResult == keseOK);
    if (gGraphics != NULL)
        gGraphics->SetSurface(gRasterizer->GetSecondarySurface(theScreen));
    gWorld.mCameraControl.SetChanged();
    EESetGameViewRectangle(sGameView);
    gMouse->SetBounds(GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth(), (float)gGameWindow->GetHeight()));
}

#include "lle/Graphics Engine.h"
#include "ee/EEUserInterface.h"
#include "gx/GX.h"

void EEEnumerateDisplayDevices(); // 0x548514
void CreateEffectBatchBuffers(); // effect reset, defined in EEEffect.cpp
GERasterizer* gRasterizer;
GEWindow* gGameWindow;

// FUNCTION: EXE 0x5444d0
// Starts the graphics engine, picks the preferred rasterizer, validates screen, depths and resolution (falling
// back to 800x600x16), creates and captures the game window; returns true
bool EEInitializeDisplay()
{
    GE2DPoint theOrigin;
    FSFileSpec theDirectory;
    theDirectory.SetDirectory(gStartupDirectory);
    long theResult = GEInitialize(theDirectory, gInstance);

    ESVERIFY_AT(theResult == keseOK, 3369);
    // DEVIATION: the settings' video card is the graphics adapter that draws (gx/GX.h: the adapters' list). The one
    // the settings keep (Screen ID, its place in the list) is asked for before the devices are enumerated, which
    // starts the GPU side; when that one could not be started, the settings take the one that draws
    GXSetAdapterChoice(gGamePreferences.mSettings.mScreenID);
    EEEnumerateDisplayDevices();
    gGamePreferences.mSettings.mScreenID = GXGetActiveAdapter();
    unsigned long theRasterizer;
    for (theRasterizer = 0; theRasterizer < GERasterizer::GetRasterizerCount(); theRasterizer++) {
        gRasterizer = GERasterizer::GetRasterizer(theRasterizer);
        if (gRasterizer->GetName() == gGamePreferences.mSettings.mRasterizerName)
            break;
    }
    if (theRasterizer < GERasterizer::GetRasterizerCount()) {
        gRasterizer = GERasterizer::GetRasterizer(theRasterizer);
    } else {
        gRasterizer = GERasterizer::GetRasterizer(0);
        gGamePreferences.mSettings.mRasterizerName = gRasterizer->GetName();
    }
    theResult = gRasterizer->Activate();

    ESVERIFY_AT(theResult == keseOK, 3402);
    if (gRasterizer->GetScreenCount() <= gGamePreferences.mSettings.mScreenID)
        gScreenIndex = 0;
    gRasterizer->SetScreenID(gGamePreferences.mSettings.GetScreenID());
    if ((gGamePreferences.mSettings.mGameBitDepth != 32 && gGamePreferences.mSettings.mGameBitDepth != 16)
        || (gGamePreferences.mSettings.mGameBitDepth == 32 && !gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->Get32BitDeviceSupport()))
        gGamePreferences.mSettings.mGameBitDepth = 16;
    if ((gGamePreferences.mSettings.mTextureBitDepth != 32 && gGamePreferences.mSettings.mTextureBitDepth != 16)
        || (gGamePreferences.mSettings.mTextureBitDepth == 32 && !gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->Get32BitTextureSupport()))
        gGamePreferences.mSettings.mTextureBitDepth = 16;
    GEScreen* theScreen = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID());
    unsigned long theMode;
    for (theMode = 0; theMode < theScreen->GetModeCount(); theMode++) {
        if (theScreen->GetMode(theMode).mWidth == gGameWindowWidth
            && theScreen->GetMode(theMode).mHeight == gGameWindowHeight
            && theScreen->GetMode(theMode).mBitCount == gGamePreferences.mSettings.mGameBitDepth)
            break;
    }
    if (theScreen->GetModeCount() <= theMode) {
        gGameWindowWidth = gGamePreferences.mSettings.mGameWindowWidth = 800;   // DEVIATION: both (gGameWindowWidth)
        gGameWindowHeight = gGamePreferences.mSettings.mGameWindowHeight = 600;
        gGamePreferences.mSettings.mGameBitDepth = 16;
    }
    gGamePreferences.Save();
    CreateEffectBatchBuffers();
    // the window class (name, icon 0x66) is the platform window system's (PlatWindowSetAppName in WinMain); its
    // events go to EEUserInterface::HandleEvent (TSThread::SetEventPump)
    GERectangle theDesktop = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->GetDesktopRectangle();
    theScreen = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID());
    // DEVIATION (AoC as a mod): the window's title is a running simulation mod's when one states it (its mod.ini's
    // WindowTitle, ee/EEModManager.h: the mods have started, EEShowSinglePlayerScreen), else the game's own
    UString theTitle(gModManager.GetWindowTitle() != NULL ? gModManager.GetWindowTitle() : kGameWindowTitle);
    theOrigin.SetXY(theDesktop.GetLeft(), theDesktop.GetTop());
    if (gGamePreferences.mSettings.GetFullScreen() == false) {
        // DEVIATION: the window opens at the chosen resolution (was 640 x 480, the size of the original's start)
        theResult = theScreen->CreateAWindow(theOrigin, gGameWindowWidth, gGameWindowHeight,
                                             UString(kGameWindowClass),
                                             theTitle, gGameWindow, 1, NULL);
        if (theResult == keseOK)   // DEVIATION: no smaller than the game's smallest resolution
            PlatWindowSetMinimumSize(gGameWindow->GetOSRepresentation(), 800, 600);
    } else {
        theResult = theScreen->CreateAWindow(theOrigin, (unsigned long)theDesktop.GetWidth(),
                                             (unsigned long)theDesktop.GetHeight(), UString(kGameWindowClass),
                                             theTitle, gGameWindow, 0, NULL);
    }

    ESVERIFY_AT(theResult == keseOK, 3523);
    // typed text always arrives (WM_CHAR did): the window's text input is on from the start
    PlatTextInputStart(gGameWindow->GetOSRepresentation(), 0, 0, 0, 0);
    theResult = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->Capture(gGameWindow, gGamePreferences.mSettings.GetFullScreen());

    ESVERIFY_AT(theResult == keseOK, 3527);
    sOriginalVideoMode = gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID())->GetCurrentModeIndex();
    return true;
}

#ifdef _WIN32
#include <objbase.h>
#endif

bool EEParseCommandLineFirstPass(const char* inCommandLine, bool& outShowMovies);   // 0x52d9e5
EE_AOC_ONLY(int EERun(HINSTANCE inInstance, char* inCommandLine);)
bool EEParseCommandLine(const char* inCommandLine); // 0x52d703 (after start-up)
HINSTANCE gInstance;
UResourceFile* gResource;
#pragma optimize("g", off)   // rule 4, owner 2026-11-01: WinMain is no-/Og (memory locals, constant push 1/pop eax test)
#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// NO MARK (AoC as a mod): nothing to carry: the program's start, before any mod is loaded; Art of Conquest's differs
//   by its window's name and the order of two start-up calls, and the one exe keeps its own (the owner's rule: no
//   special treatment)
// FUNCTION: EE 0x535ca7
// Runs the game: single-instance check, start-up, splash and intro, the user interface loop, then shutdown;
// returns 1 when the window system cannot start, else 0
// (the previous instance and show command arguments are unused)
static int EERun(HINSTANCE inInstance, char* inCommandLine)
{
    long theResult;
    bool theInitialized;
    EEStartScreen theSplashScreen(inInstance);
    // DEVIATION (AoC as a mod): Art of Conquest's first pass and intro movies, in both games (no movies when the
    // command line hosts or joins a game)
    bool theShowMovies;
    FSFileSpec theLogFile;
    if (EECreateInstanceMutex()) {
        // the window system (platform/PlatWindow.h): the game's window class with the game's icon,
        // its events pumped by the UI thread's TSThread::Receive (this thread: EEUserInterface::Run runs on it)
        PlatWindowSetAppName(kGameWindowClass, 0x66);
        if (!PlatWindowSystemStart()) {
            PlatMessageShow("Empire Earth", PlatWindowLastError(), PLAT_MESSAGE_ERROR);
            return 1;
        }
        TSThread::SetEventPump(EEPumpWindowEvent, PlatCurrentThreadId());
        PlatWindowSetSizeWatch(EEUserInterface::WindowSizing);   // DEVIATION: the game follows its window's size
#ifdef _WIN32
        PlatWindowSetNativeMessageHook(EENativeMessageHook);
#endif
#ifdef _WIN32
        HRESULT theHResult = CoInitialize(NULL);

        ESVERIFY_AT(theHResult == S_OK || theHResult == S_FALSE, 3623);
#endif
        UMSetFloatingPointPrecision(kFPPrecision53);
        UMFastMath::BuildSqrtTable();
        if (EEParseCommandLineFirstPass(inCommandLine, theShowMovies)) {
            gInstance = inInstance;
            ESInitialize(inInstance);
            // the game's directory is the data root (the executable's directory, or EE_DATA_ROOT), wherever it was
            // started from: its Data, Users and config.ini are found relative to it (the original used the current
            // directory)
            PlatPathEnterDataRoot();
            FSInitialize("");
            theLogFile.SetVolume(gStartupVolume);
            theLogFile.SetDirectory(gStartupDirectory);
            ESBeginRecording(theLogFile);
            EEStartLanguage();   // DEVIATION: the install's language (its code page, texts and fonts: ee/EELanguage.h)
            gResource = new UResourceFile(inInstance);   // the language resources are linked into the exe

            ESVERIFY_AT(gResource, 3652);
            EEInitializeDefaultSettings();
            theResult = gGamePreferences.Load();

            ESVERIFY_AT(theResult == keseOK, 3657);
            gGameWindowWidth = gGamePreferences.mSettings.mGameWindowWidth;   // DEVIATION: starts as the chosen resolution
            gGameWindowHeight = gGamePreferences.mSettings.mGameWindowHeight;
            // DEVIATION (AoC as a mod): the campaign checksums are read after the data path, where the mods start, so
            // that a mod's override of EELoadNetworkSettings runs (was before it); only the campaign menu reads them
            EEShowSinglePlayerScreen();
            EELoadNetworkSettings();
            // the original tests the constant 1 here (push 1; pop eax; test eax,eax; je, no-/Og)
            if (1) {
                theSplashScreen.Start();
                theInitialized = EEInitializePart1();
                theSplashScreen.Stop();
                if (theInitialized) {
                    // DEVIATION: none either with config.ini's "Skip Intro Movies" (EEGamePreferences.h)
                    EEPlayIntroMovies(theShowMovies == false || gGamePreferences.mSettings.mSkipIntroMovies != 0);
                    EEInitializePart2();
                    EETestFixtureStart();   // TEST ONLY: nothing unless EE_TEST_UI is set (EETestFixture.cpp)
                    if (EEParseCommandLine(inCommandLine)) {
                        theResult = gUserInterface->Run((void*)&(const UString&)inCommandLine);
                        theInitialized = theResult == kErrorOK;
                        EEClearGame();
                        UShutdown(theInitialized, false);
                        gDataPath->Dereference();
                        gCivilizationDataPath->Dereference();
                    }
                } else {
                    UShutdown(theInitialized, false);
                    gDataPath->Dereference();
                    gCivilizationDataPath->Dereference();
                }
            }
        }
#ifdef _WIN32
        CoUninitialize();
#endif
        PlatWindowSystemStop();
    }
    return 0;
}
#endif   // EE_AOC

#ifdef _WIN32
// the Windows entry point (the previous instance and show command arguments are unused)
int WINAPI WinMain(HINSTANCE inInstance, HINSTANCE inPreviousInstance, LPSTR inCommandLine, int inShowCommand)
{
    EEModWaitForRestart();   // DEVIATION: a copy the Mods page's Restart started waits for the closing one
    return EERun(inInstance, inCommandLine);
}
#else
// The POSIX entry point. The game's data is the data root (EE_DATA_ROOT, else the executable's directory, a macOS app
// bundle's Contents/Resources: platform/PlatPath.h), which becomes the current directory; the arguments are joined into
// the command line WinMain gets. --smoke-test checks what needs no game data (CI): the window system, a window, the
// renderer's wgpu device and presented frames, then reports whether the data root holds the game's data.

static GXSurface* EESmokeSurface(GXDirectDraw* inDirectDraw, unsigned long inCaps, unsigned long inWidth,
                                 unsigned long inHeight)
{
    GXSURFACEDESC theDescription = {};
    theDescription.dwSize = sizeof(theDescription);
    theDescription.dwFlags = GXSD_CAPS | GXSD_WIDTH | GXSD_HEIGHT | GXSD_PIXELFORMAT;
    theDescription.dwWidth = inWidth;
    theDescription.dwHeight = inHeight;
    theDescription.ddsCaps.dwCaps = inCaps;
    GXPIXELFORMAT& theFormat = theDescription.ddpfPixelFormat;
    theFormat.dwSize = sizeof(theFormat);
    theFormat.dwFlags = GXPF_RGB;
    theFormat.dwRGBBitCount = 32;
    theFormat.dwRBitMask = 0xff0000;
    theFormat.dwGBitMask = 0xff00;
    theFormat.dwBBitMask = 0xff;
    GXSurface* theSurface = NULL;
    if (inDirectDraw->CreateSurface(&theDescription, &theSurface, NULL) != GX_OK)
        return NULL;
    return theSurface;
}

// Whether the data root holds the game (its Data folder with the db tables) -> nonzero; the root into outRoot
static int EEDataPresent(char* outRoot, uint32_t inSize)
{
    if (!PlatPathGetDataRoot(outRoot, inSize))
        return 0;
    std::string theDb = std::string(outRoot) + "Data\\Db";
    uint32_t theAttributes = PlatPathGetAttributes(theDb.c_str());
    return theAttributes != PLAT_ATTR_INVALID && (theAttributes & PLAT_ATTR_DIRECTORY) != 0;
}

static void EEReportMissingData(const char* inRoot)
{
    char theText[1024];
    snprintf(theText, sizeof(theText),
             "%s: game data not found in %s (no Data\\Db folder there).\n"
             "Copy the installed game (its Data and Users folders) there, or point EE_DATA_ROOT at a copy of it: "
             "see README.md, 'Linux and macOS'.", kGameWindowTitle, inRoot && *inRoot ? inRoot : "the data root");
    PlatMessageShow("Empire Earth", theText, PLAT_MESSAGE_ERROR);
}

// -> 0: the window, the wgpu device and 30 presented frames worked (the data root is reported); 2: no display or no
// GPU adapter; 1: a check failed
static int EESmokeTest()
{
    char theRoot[PLAT_MAX_PATH] = "";
    int theData = EEDataPresent(theRoot, sizeof(theRoot));
    PlatWindowSetAppName(kGameWindowClass, 0);
    if (!PlatWindowSystemStart()) {
        fprintf(stderr, "smoke test: no window system: %s\n", PlatWindowLastError());
        return 2;
    }
    char theTitle[96];
    snprintf(theTitle, sizeof(theTitle), "%s (smoke test)", kGameWindowTitle);
    PlatWindow* theWindow = PlatWindowCreate(theTitle, 640, 480, 0);
    if (theWindow == NULL) {
        fprintf(stderr, "smoke test: no window: %s\n", PlatWindowLastError());
        return 2;
    }
    GXDirectDraw* theDirectDraw = NULL;
    if (GXDirectDrawCreate(NULL, &theDirectDraw) != GX_OK) {
        fprintf(stderr, "smoke test: no wgpu device (no GPU adapter)\n");
        return 2;
    }
    theDirectDraw->SetCooperativeLevel(theWindow, GXSCL_NORMAL);
    GXSurface* thePrimary = EESmokeSurface(theDirectDraw, GXSCAPS_PRIMARYSURFACE, 0, 0);
    GXSurface* theBack = EESmokeSurface(theDirectDraw, GXSCAPS_OFFSCREENPLAIN | GXSCAPS_3DDEVICE, 640, 480);
    if (thePrimary == NULL || theBack == NULL) {
        fprintf(stderr, "smoke test: FAIL surfaces\n");
        return 1;
    }
    int theFailed = 0;
    for (int theFrame = 0; theFrame < 30; theFrame++) {
        GXBLTFX theFill = {sizeof(GXBLTFX), (unsigned long)(0x00102030 * (theFrame % 8))};
        theBack->Blt(NULL, NULL, NULL, GXBLT_COLORFILL, &theFill);
        GXSURFACEDESC theLocked = {};
        theLocked.dwSize = sizeof(theLocked);
        RECT theAll = {0, 0, 640, 480};
        if (theBack->Lock(NULL, &theLocked, 0, NULL) == GX_OK) {
            uint32_t thePixel = *(const uint32_t*)((const unsigned char*)theLocked.lpSurface + 10 * theLocked.lPitch + 40);
            theBack->Unlock(NULL);
            if ((thePixel & 0xffffff) != (theFill.dwFillColor & 0xffffff))
                theFailed = 1;
        } else
            theFailed = 1;
        thePrimary->Blt(&theAll, theBack, NULL, 0, NULL);   // presents into the window
        PlatInputEvent theEvent;
        while (PlatWindowPollEvent(&theEvent))
            ;
        PlatSleep(16);
    }
    theBack->Release();
    thePrimary->Release();
    theDirectDraw->Release();
    PlatWindowDestroy(theWindow);
    printf("smoke test: window, wgpu device, 30 frames presented and read back%s\n", theFailed ? ": FAIL" : "");
    if (theData)
        printf("smoke test: the game's data is in %s\n", theRoot);
    else
        printf("smoke test: game data not found in %s (EE_DATA_ROOT; README.md 'Linux and macOS')\n",
               *theRoot ? theRoot : "the data root");
    PlatWindowSystemStop();
    return theFailed ? 1 : 0;
}

int main(int argc, char** argv)
{
    std::string theCommandLine;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--smoke-test"))
            return EESmokeTest();
        if (i > 1)
            theCommandLine += ' ';
        theCommandLine += argv[i];
    }
    EEModWaitForRestart();   // DEVIATION: a copy the Mods page's Restart started waits for the closing one
    char theRoot[PLAT_MAX_PATH] = "";
    if (!EEDataPresent(theRoot, sizeof(theRoot))) {
        EEReportMissingData(theRoot);
        return 3;
    }
    if (!PlatPathEnterDataRoot()) {
        PlatMessageShow("Empire Earth", "The game's data directory could not be entered (EE_DATA_ROOT).",
                        PLAT_MESSAGE_ERROR);
        return 1;
    }
    std::vector<char> theBuffer(theCommandLine.begin(), theCommandLine.end());
    theBuffer.push_back(0);
    EE_TRACE_SESSION();
    return EERun(NULL, &theBuffer[0]);
}
#endif
#pragma optimize("g", on)   // ??_GUResourceFile 0x54494d (no-/Og in the original) is emitted under WinMain's state
// FUNCTION: EXE 0x54494d
// Destroys the resource file and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x544977
// Returns an iterator to the first world table entry

// FUNCTION: EXE 0x54499e
// Returns an iterator past the last world table entry

// FUNCTION: EXE 0x5449c5
// Appends a copy of the file spec to the vector

// FUNCTION: EXE 0x5449f6
// Copies a world table entry iterator

// FUNCTION: EXE 0x544a15
// Empties the display rasterizer list

// TEMPLATE: EXE 0x544a68
// USingleton<EECalamityManager>::DestroyInstance (inline; EEDeleteDatabase): deletes the calamity manager

// FUNCTION: EXE 0x544aa0
// Creates a new saved-game number section with the same tag

// FUNCTION: EXE 0x544b08
// Adds nothing to the checksum (value sections)
// (shared by EEPTGeneric<unsigned long> and EEPTRestorable<GE3DPoint>)

// FUNCTION: EXE 0x544b13
// Reads the section's number from the saved game; a short read fails with error 0xe

// FUNCTION: EXE 0x544b59
// Writes the section's number to the saved game; a short write fails with error 0xe

// FUNCTION: EXE 0x544ba2
// Creates a new, empty saved-game map section with the same tag

// FUNCTION: EXE 0x544c38
// Loads the section's object from the saved game
// (shared by EEPTPRestorable<EEMap>, <EEScenarioManager>, <EEEffectManager> and <EEEnvironmentManager>)

// FUNCTION: EXE 0x544c68
// Saves the section's object to the saved game
// (shared by EEPTPRestorable<EEMap>, <EEScenarioManager>, <EEEffectManager> and <EEEnvironmentManager>)

// FUNCTION: EXE 0x544c98
// Creates a saved-game point section with the given tag and point

// FUNCTION: EXE 0x544d1b
// Creates a new saved-game point section (at the origin) with the same tag

// FUNCTION: EXE 0x544d86
// Reads the section's point from the saved game

// FUNCTION: EXE 0x544dab
// Writes the section's point to the saved game

// FUNCTION: EXE 0x544dd0
// Creates a new, empty saved-game scenario section with the same tag

// FUNCTION: EXE 0x544e66
// Creates a new, empty saved-game effects section with the same tag

// FUNCTION: EXE 0x544ef9
// Creates a new, empty saved-game environment section with the same tag

// FUNCTION: EXE 0x544f8c
// Adds the section's object to the checksum
// (shared by EEPTPRestorable<EEMap>, <EEScenarioManager>, <EEEffectManager> and <EEEnvironmentManager>)

// FUNCTION: EXE 0x544faa
// Destroys a saved-game value section and frees it when asked (scalar deleting destructor)
// (shared by EEPTGeneric<unsigned long> and EEPTRestorable<GE3DPoint>)

// FUNCTION: EXE 0x544fd6
// Destroys the saved-game map section and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x545001
// Destroys the saved-game map section, deleting the map when it owns it

// FUNCTION: EXE 0x54505d
// Destroys the saved-game scenario section and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x545088
// Destroys the saved-game scenario section, deleting the scenario manager when it owns it

// FUNCTION: EXE 0x5450e4
// Destroys the saved-game effects section and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x54510f
// Destroys the saved-game effects section, deleting the effect manager when it owns it

// FUNCTION: EXE 0x54516b
// Destroys the saved-game environment section and frees it when asked (scalar deleting destructor)

// FUNCTION: EXE 0x545196
// Destroys the saved-game environment section, deleting the environment manager when it owns it

// FUNCTION: EXE 0x5451f2
// Inserts a copy of the file spec before the position; returns an iterator to it

// FUNCTION: EXE 0x5452a6
// Allocates room for the given number of file specs; returns whether any was allocated

// FUNCTION: EXE 0x545305
// Destroys every file spec in the vector and frees its storage

// FUNCTION: EXE 0x545388
// Removes the display rasterizers in the range; returns an iterator to the first one after it

// FUNCTION: EXE 0x54541f
// Allocates room for the given number of unit set pointers; returns whether any was allocated

// FUNCTION: EXE 0x54547c
// Inserts the given number of copies of the file spec before the position, growing as needed

// FUNCTION: EXE 0x545b5d
// Destroys the file specs in the range

// FUNCTION: EXE 0x545b89
// Returns the file spec iterator moved forward by the count

// FUNCTION: EXE 0x545bb7
// Copy-constructs the given number of copies of the file spec into raw storage; returns the end

// FUNCTION: EXE 0x545c41
// Throws length_error for a file spec vector that grew too long

// FUNCTION: EXE 0x545cbd
// Returns the file spec iterator moved back by the count

// FUNCTION: EXE 0x545ceb
// Prints the complex unit list node pool's statistics (to the debugger when asked)

// FUNCTION: EXE 0x545d72
// Prints the mini map dot list node pool's statistics (to the debugger when asked)

// FUNCTION: EXE 0x545df9
// Prints the mini map unit dot list node pool's statistics (to the debugger when asked)

// FUNCTION: EXE 0x545e80
// Sorts the file specs by file name

// FUNCTION: EXE 0x545f4f
// Prints the LOD vertex list node pool's statistics (to the debugger when asked)

// FUNCTION: EXE 0x545fd6
// Prints the LOD polygon list node pool's statistics (to the debugger when asked)

// FUNCTION: EXE 0x54605d
// Copies a range of display rasterizers; returns the end of the destination

// FUNCTION: EXE 0x5460a0
// Copy-constructs a range of file specs into raw storage; returns the end

// FUNCTION: EXE 0x546146
// Assigns the file spec to every element of the range

// FUNCTION: EXE 0x54617e
// Copies a range of file specs backwards to end at the destination; returns its start

// FUNCTION: EXE 0x5461c8
// Destroys one display rasterizer in place

// FUNCTION: EXE 0x5461f6
// Copy-constructs a file spec in place

#include "lle/SECD.h"
#include "lle/UMFastMath.h"
#include <string.h>

// FUNCTION: EXE 0x53fcda
// Loads and starts a .wav or .mp3 sound (a bare name tries .wav, then .mp3), registering it as a one-shot when
// asked; returns the sample and instance, -1 on failure
void EELoadSound(const UString& inName, unsigned long inType, unsigned long& outSample,
                 unsigned long& outInstance, unsigned long inFlag)
{
    FSFileSpec theUnusedFile;
    UString theOtherName;
    UString theName;
    unsigned long theSample = (unsigned long)-1;
    unsigned long theInstance = (unsigned long)-1;
    if (inName.GetLength() > 4 &&
        (inName.GetSubstring(inName.GetLength() - 4, 4).EqualsIgnoreCase(".wav", 4) ||
         inName.GetSubstring(inName.GetLength() - 4, 4).EqualsIgnoreCase(".mp3", 4))) {
        theSample = gSoundManager->Load(inName, inType, 1);
        if (!UIsNone32(theSample)) {
            theInstance = gSoundManager->Play(theSample, 1.0f, 0.0f, 1.0f, false, NULL);
            if (UIsNone32(theInstance)) {
                gSoundManager->Unload(theSample);
                theSample = (unsigned long)-1;
            } else if ((unsigned char)inFlag == 1)
                gSoundManager->RegisterOneShotSound(theSample, theInstance);
        }
    } else {
        theName = inName;
        theName += ".wav";
        EELoadSound(theName, inType, theSample, theInstance, inFlag);
        if (UIsNone32(theSample)) {
            theName = inName;
            theName += ".mp3";
            EELoadSound(theName, inType, theSample, theInstance, inFlag);
        }
    }
    outSample = theSample;
    outInstance = theInstance;
}

#include "ee/EEDbObject.h"
#include "ee/EEStartingResources.h"
#include "ee/EEMedia.h"
#include "lle/USingleton.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EESoundObject.h"
#include "ee/EEMusicObject.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEButtonObject.h"
#include "ee/EEAnimal.h"
#include "ee/EEColorTable.h"
#include "ee/EEUCUpgradeTable.h"
#include "ee/EECPBehavior.h"
#include "ee/EEGameVariant.h"
#include "ee/EECalamityManager.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EECheatCodes.h"

#include "lle/User Interface.h"

void EEDeleteDatabase(bool inShutdown); // Original registered callback 0x143d0c.
void EEDeleteGameObjects(bool inShutdown);
long EEFn0FCA98(); // 0x4fca98: a post-load check that returns 0
void EEBuildSightRings(); // the start-up's sight distance tables
long EEClearRandomMapGenerators(); // clears the random-map generator list; returns 0

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// FUNCTION: EE 0x538360
// Starts the sound engine and music conductor from the preferences and creates the sound manager; returns true
// DEVIATION (AoC as a mod): opened for override: an expansion starts the sound engine by its own rule (Art of Conquest:
// false when the sound engine does not start, not an assertion); Art of Conquest's result in both games
EE_OVERRIDABLE(presentation)
bool EEInitializeSounds()
{
    FSFileSpec theStartupDirectory;
    FSFileSpec theUnusedFile;
    UWideString theMusicDirectory(260);
    theStartupDirectory.SetDirectory(gStartupDirectory);
    long theResult = SEInitialize(theStartupDirectory, gGameWindow, false);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x7bf, "theResult == keseOK");
    theResult = SEMixer::GetMixer(0, gConductor);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x7c3, "theResult == keseOK");
    theResult = SEMixer::UseMixer(gConductor);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x7c5, "theResult == keseOK");
    theResult = gConductor->GetConductor().SetChannelGroupCount(8);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x7c8, "theResult == keseOK");
    if (gGamePreferences.mSettings.mMusicEnabled) {
        theResult = gConductor->GetConductor().SetConductorState(1);
        if (theResult != kErrorOK && theResult != 2)
            ESVerify(__FILE__, 0x7cd, "theResult == keseOK || theResult == keseAlready");
    } else {
        theResult = gConductor->GetConductor().SetConductorState(0);
        if (theResult != kErrorOK) ESVerify(__FILE__, 0x7d2, "theResult == keseOK");
    }
    if (gGamePreferences.mSettings.mReverbEnabled) gConductor->GetConductor().SetReverb(1); else gConductor->GetConductor().SetReverb(0);
    gConductor->GetConductor().SetVolume(gGamePreferences.mSettings.mMusicVolume);
    gConductor->GetConductor().SetIntensity(0, false);
    // the music is the game's own Data\Music (the original fell back to the install's when the game had none)
    sprintf(theMusicDirectory, "%s%s%s", (const char*)gStartupVolume, (const char*)gStartupDirectory, "Data\\Music\\");
    theResult = gConductor->GetConductor().SetMusicFolder(theMusicDirectory);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x7ec, "theResult == keseOK");
    gSoundManager = new SESoundManager(gDataPath, gConductor, 50, 0);
    if (gSoundManager == NULL) ESVerify(__FILE__, 0x7f0, "gSoundManager");
    float theChannels = (float)gSoundManager->GetMaxChannels() * gGamePreferences.mSettings.GetMaxNumberOfSounds();
    unsigned long theMaximum = UMFloatToLong(theChannels);
    gSoundManager->SetMaxChannels(theMaximum < 8 ? 8 : theMaximum);
    gSoundManager->SetMasterVolume(gGamePreferences.mSettings.mSoundVolume);
    gSoundManager->SetCategoryPriority(0x31, 0);
    gSoundManager->SetCategoryPercentage(0x31, 1.0f);
    SECD::SetNotificationRecipient(gGameWindow);
    gSoundManager->SetLatency(200);
    theResult = URegisterShutdown(EEDeleteSoundManager);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x80c, "theResult == keseOK");
    return true;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Empire Earth/Empire Earth.cpp
// FUNCTION: EE 0x536364
// Loads every database table in start-up order, creates the user folders (campaigns, saved games, scenarios,
// users), loads the ambient sounds, sizes the game pools and registers the database shutdown
// DEVIATION (AoC as a mod): opened for override: an expansion loads the game's tables in its own order (Art of
// Conquest: the world table first, its civilization powers)
EE_OVERRIDABLE(simulation)
void EEInitializeDatabase()
{
    FSFileSpec theDirectory;
    UString thePath;
    UWideString theUserDirectory;
    FSFileSpec* theDbFile;
    long theResult;
    theResult = EEDbFindFile(gDataPath, kDbStartingResourcesFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1011, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1012, "theDbFile != NULL");
    theResult = EEStartingResources::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1014, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbUnitBehaviorFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1019, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1020, "theDbFile != NULL");
    theResult = EEUnitBehavior::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1022, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbSoundsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1027, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1028, "theDbFile != NULL");
    theResult = EESoundObject::LoadTable(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1030, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbGraphicsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1035, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1036, "theDbFile != NULL");
    theResult = EEGraphicObject::LoadTable(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1038, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbGfxEffectsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1043, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1044, "theDbFile != NULL");
    theResult = EEGraphicEffect::LoadTable(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1046, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbMusicFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1051, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1052, "theDbFile != NULL");
    theResult = EEMusicObject::LoadTable(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1054, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbFamilyFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1059, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1060, "theDbFile != NULL");
    theResult = EETerrainTypeTable::LoadDamageTables(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1062, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbButtonsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1067, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1068, "theDbFile != NULL");
    theResult = EEButtonObject::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1070, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbTechTreeFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1075, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1076, "theDbFile != NULL");
    theResult = gTechTree.Load(*theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1078, "theResult == keseOK");
    delete theDbFile;
    FSFileSpec* theEvents;
    FSFileSpec* theEffects;
    theResult = EEDbFindFile(gDataPath, kDbEventsFile, theEvents);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1083, "theResult == keseOK");
    if (theEvents == NULL) ESVerify(__FILE__, 1084, "theDbEventsFile");
    theResult = EEDbFindFile(gDataPath, kDbEffectsFile, theEffects);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1086, "theResult == keseOK");
    if (theEffects == NULL) ESVerify(__FILE__, 1087, "theDbEffectsFile");
    theResult = EEEvent::LoadEvents(*theEvents, *theEffects);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1089, "theResult == keseOK");
    delete theEvents;
    delete theEffects;
    theResult = EEDbFindFile(gDataPath, kDbAnimalsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1095, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1096, "theDbFile != NULL");
    theResult = EEAnimal::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1098, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbColorTableFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1103, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1104, "theDbFile != NULL");
    theResult = EEColorTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1106, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbAIUnitTargetingFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1111, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1112, "theDbFile != NULL");
    theResult = EEAIUnitTargetingTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1114, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbTerrainFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1119, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1120, "theDbFile != NULL");
    theResult = EETerrainTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1122, "theResult == keseOK");
    delete theDbFile;
    theResult = EETerrainColorTable::Load();
    if (theResult != kErrorOK) ESVerify(__FILE__, 1127, "theResult == keseOK");
    theResult = EEDbFindFile(gDataPath, kDbTerrainTypeFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1131, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1132, "theDbFile != NULL");
    theResult = EETerrainTypeTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1134, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbCliffTerrainFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1139, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1140, "theDbFile != NULL");
    theResult = EECliffTerrainTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1142, "theResult == keseOK");
    delete theDbFile;
    // DEVIATION (AoC as a mod): the running mods' own tables (ee/EEModTables.h), before the civilizations
    EEDbLoadModTables(gDataPath);
    theResult = EEDbFindFile(gDataPath, kDbCivilizationFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1147, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1148, "theDbFile != NULL");
    theResult = gCivilizationManager.Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1150, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbRandomMapFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1155, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1156, "theDbFile != NULL");
    theResult = EERandomMapTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1158, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbWorldFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1163, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1164, "theDbFile != NULL");
    theResult = gWorldTable.Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1166, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbWeaponToHitFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1171, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1172, "theDbFile != NULL");
    theResult = EEToHitTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1174, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbCalamityFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1179, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1180, "theDbFile != NULL");
    theResult = EECalamityManager::GetInstance()->LoadCalamityClasses(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1182, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbUnitSetFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1187, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1188, "theDbFile != NULL");
    theResult = gUnitSetManager.Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1190, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbAreaEffectFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1195, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1196, "theDbFile != NULL");
    theResult = gAEManager.Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1198, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbUpgradeFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1203, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1204, "theDbFile != NULL");
    theResult = EEUCUpgradeTable::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1206, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbCPBehaviorFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1211, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1212, "theDbFile != NULL");
    theResult = EECPBehavior::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1214, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbGameVariantFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1219, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1220, "theDbFile != NULL");
    theResult = EEGameVariant::Load(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1222, "theResult == keseOK");
    delete theDbFile;
    theResult = EEDbFindFile(gDataPath, kDbPremadeCivsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1227, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1228, "theDbFile != NULL");
    theResult = gCivilizationManager.LoadPremadeCivilizations(theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1230, "theResult == keseOK");
    delete theDbFile;
    theResult = UIInitialize();
    if (theResult != kErrorOK) ESVerify(__FILE__, 1235, "theResult == keseOK");
    theDirectory.SetVolume(gStartupVolume);
    theDirectory.SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    theDirectory.SetVolume(gStartupVolume);
    theDirectory.SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    theDirectory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    theDirectory.SetDirectory(gStartupDirectory + "Users\\");
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    thePath = gStartupDirectory + "Users\\default\\";
    theDirectory.SetDirectory(thePath);
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    theResult = gResource->GetString(IDS_CIVILIZATIONS, theUserDirectory);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1281, "theResult == keseOK");
    thePath = thePath + (const char*)theUserDirectory + "\\";
    theDirectory.SetDirectory(thePath);
    if (!theDirectory.IsDirectory()) theDirectory.CreateDirectory();
    theResult = EEDbFindFile(gDataPath, kDbAmbientSoundsFile, theDbFile);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1292, "theResult == keseOK");
    if (theDbFile == NULL) ESVerify(__FILE__, 1293, "theDbFile != NULL");
    gAmbientSoundManager.Load(*theDbFile);
    delete theDbFile;
    if (EESoundObject::Get(kSoundHotKeyAlarm) != NULL)
        EESoundObject::Get(kSoundHotKeyAlarm)->LoadMedia();
    EEGraphicEffect::SortMediaByKind();
    theResult = EEFn0FCA98();
    if (theResult != kErrorOK) ESVerify(__FILE__, 1306, "theResult == keseOK");
    CreatePlaneModels();
    EEInitGamePools();
    theResult = URegisterShutdown(EEDeleteDatabase);
    if (theResult != kErrorOK) ESVerify(__FILE__, 1316, "theResult == keseOK");
}
#endif   // EE_AOC

// FUNCTION: EXE 0x542363
// Sets up random maps, game options, physics models and sight rings, creates the mouse, unit classes, UI
// manager, AI, cheat codes and game timer, and registers their shutdown
void EEInitializeGameObjects()
{
    FSFileSpec theDirectory;
    theDirectory.SetDirectory(gStartupDirectory);
    EERandomMap::Initialize(theDirectory);
    gGameOptions.SetDefaults();
    gWorld.mGameOptions.SetDefaults();
    EEInitPhysicsModels();
    EEBuildSightRings();
    gMouse = new EEMouse;
    if (gMouse == NULL) ESVerify(__FILE__, 0x4ee, "gMouse != NULL");
    long theResult = gMouse->Load(gRasterizer->GetScreen(gGamePreferences.mSettings.GetScreenID()));
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x4f2, "theResult == keseOK");
    gMouse->SetBounds(GERectangle(0.0f, 0.0f, (float)gGameWindow->GetWidth(), (float)gGameWindow->GetHeight()));
    gMouse->SetPosition(GE2DPoint(512.0f, 384.0f));
    gMouse->SetSensitivity(gGamePreferences.mSettings.mMouseSensitivity);
    gMouse->mPointer = 0;
    EEUnitClass::CreateUnitClasses();
    EETechTree::BuildUnitClassInfo();
    gUIManager = new EEUIManager(gRasterizer, gGamePreferences.mSettings.GetScreenMode() + 1, gGamePreferences.mSettings.GetScreenID(), "db\\");
    if (gUIManager == NULL) ESVerify(__FILE__, 0x50a, "gUIManager != NULL");
    UIManager::SetMouseLeftHanded(gGamePreferences.mSettings.mRightHandMouseOrientation == false);
    UIControl::SetBorderColors(GEColor(0.34765625f, 0.39453125f, 0.390625f),
                              GEColor(0.69140625f, 0.76171875f, 0.7578125f));
    gArtificialIntelligence = new EEArtificialIntelligence;
    if (gArtificialIntelligence == NULL) ESVerify(__FILE__, 0x514, "gArtificialIntelligence != NULL");
    gCheatCodes = new EECheatCodes;
    if (gCheatCodes == NULL) ESVerify(__FILE__, 0x518, "gCheatCodes != NULL");
    EECreateGameTimer();
    theResult = URegisterShutdown(EEDeleteGameObjects);
    if (theResult != kErrorOK) ESVerify(__FILE__, 0x51f, "theResult == keseOK");
    // GERasterizer::GetScreen and GERectangle::operator= out of line and emits the EEArtificialIntelligence ctor 0x54260b)
}

// FUNCTION: EXE 0x543e04
// Deletes the game timer, AI, cheat codes, UI manager, mouse and mini map and clears the world and game state
void EEDeleteGameObjects(bool inShutdown)
{
    delete sTimer;
    sTimer = NULL;
    EEAIContinentManager::Shutdown();
    delete gCheatCodes;
    gCheatCodes = NULL;
    delete gArtificialIntelligence;
    gArtificialIntelligence = NULL;
    delete gUIManager;
    gUIManager = NULL;
    gMouse->Release();
    delete gMouse;
    gMouse = NULL;
    gWorld.Clear();
    if (gMiniMap != NULL) {
        delete gMiniMap;
        gMiniMap = NULL;
    }
    gAEManager.Clear();
    gGameState.Clear();
    EEFreePhysicsModels();
    EEClearRandomMapGenerators();
}

#include "ee/EEUnitAction.h"

// Cleanup routines defined in other units
void EEReportLeakingUnits();
void EEUnloadBuiltInGraphicObjects();
void EEDeleteMediaTable();

// FUNCTION: EXE 0x543d0c
// Unloads every database table and its media, deletes the calamity manager and language resources, frees the pools
void EEDeleteDatabase(bool inShutdown)
{
    gPathManager.Clear();
    EEReleaseUnitPools();
    EEReportLeakingUnits();
    EEUnitAction::DeleteScripts();
    EEUnitClass::ReleaseUnitClasses();
    EEFn0FCA98();
    unsigned long theSound = 962;
    if (EESoundObject::Get(theSound) != NULL)
        EESoundObject::Get(theSound)->UnloadMedia();
    EEUnloadBuiltInGraphicObjects();
    EEAnimal::Unload();
    gAmbientSoundManager.ClearSounds();
    EETerrainTypeTable::ClearDamageTables();
    EECalamityManager::GetInstance()->DestroyCalamityClasses(inShutdown);
    gDatabaseObjects.Clear();
    EEButtonObject::Unload();
    EEGraphicEffect::UnloadTable();
    EEDeleteMediaTable();
    EEMusicObject::ClearAll();
    EESoundObject::UnloadTable();
    EEColorTable::Unload();
    EEAIUnitTargetingTable::Unload();
    EETerrainTable::Unload();
    EETerrainColorTable::Unload();
    EETerrainTypeTable::Unload();
    EECliffTerrainTable::Unload();
    EERandomMapTable::Unload();
    EEUCUpgradeTable::Unload();
    EEUnitBehavior::Unload();
    EEStartingResources::Unload();
    EEGameVariant::Unload();
    gWorldTable.Clear();
    gTechTree.UnloadAll();
    USingleton<EECalamityManager>::DestroyInstance();
    delete gResource;
    EEReleaseGamePools(true);
}

// The deferred COMDATs at the end of the unit (0x14494d..0x14622a: the inline-class deleting dtors and every template
// instantiation) are compiled without /Og, while every user function is -O1: the file ends with an unmatched
// `#pragma optimize("g", off)` (VC6 compiles deferred inline/template bodies at the end of the TU with the pragma
// state in force there; probe build/scratch_exe-core/probes/p2.cpp). Evidence: with it vector<EEUnitSet*>::_Buy
// 0x54541f goes 17.65 -> exact and nothing else changes.
#pragma optimize("g", off)

// TEMPLATE: EXE 0x54630b
// TEMPLATE: EXE 0x5463c4
// TEMPLATE: EXE 0x546a13

// TEMPLATE: EXE 0x54640a
// ??4EEDisplayRasterizer@@QAEAAU0@ABU0@@Z
// TEMPLATE: EXE 0x546442
// ??4?$vector@UEEDisplayScreen@@V?$allocator@UEEDisplayScreen@@@std@@@std@@QAEAAV01@ABV01@@Z
// TEMPLATE: EXE 0x5468dc
// ?begin@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@QBE?AV?$_Ptrit@UEEDisplayMode@@HPBU1@ABU1@PAU1@AAU1@@2@XZ
// TEMPLATE: EXE 0x546903
// ?size@?$vector@UEEDisplayScreen@@V?$allocator@UEEDisplayScreen@@@std@@@std@@QBEIXZ
// TEMPLATE: EXE 0x546934
// ?_Buy@?$vector@UEEDisplayScreen@@V?$allocator@UEEDisplayScreen@@@std@@@std@@IAE_NI@Z
// TEMPLATE: EXE 0x546993
// ?_Tidy@?$vector@UEEDisplayScreen@@V?$allocator@UEEDisplayScreen@@@std@@@std@@IAEXXZ
// TEMPLATE: EXE 0x546a7a
// ?_Insertion_sort@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x546aa6
// ?_Sort@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0HUEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x546b87
// ?_Unguarded_insertion_sort@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@PAVFSFileSpec@@@Z
// TEMPLATE: EXE 0x546be0
// ??D?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@std@@QBEAAVFSFileSpec@@XZ
// TEMPLATE: EXE 0x546bee
// ?_Ucopy@?$vector@UEEDisplayScreen@@V?$allocator@UEEDisplayScreen@@@std@@@std@@IAEPAUEEDisplayScreen@@V?$_Ptrit@UEEDisplayScreen@@HPBU1@ABU1@PAU1@AAU1@@2@0PAU3@@Z
// TEMPLATE: EXE 0x546c84
// ?_Destroy@std@@YAXPAUEEDisplayScreen@@@Z
// TEMPLATE: EXE 0x546cb2
// ??4EEDisplayScreen@@QAEAAU0@ABU0@@Z
// TEMPLATE: EXE 0x546cea
// ??_GEEDisplayScreen@@QAEPAXI@Z
// TEMPLATE: EXE 0x546d21
// ??4?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@QAEAAV01@ABV01@@Z
// TEMPLATE: EXE 0x547145
// ?end@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@QBE?AV?$_Ptrit@UEEDisplayMode@@HPBU1@ABU1@PAU1@AAU1@@2@XZ
// TEMPLATE: EXE 0x54716c
// ?size@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@QBEIXZ
// TEMPLATE: EXE 0x54719d
// ?_Buy@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@IAE_NI@Z
// TEMPLATE: EXE 0x5471fc
// ?_Tidy@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@IAEXXZ
// TEMPLATE: EXE 0x54728e
// ?_Insertion_sort_1@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@PAVFSFileSpec@@@Z
// TEMPLATE: EXE 0x5473ac
// ??E?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@std@@QAEAAV01@XZ
// TEMPLATE: EXE 0x5473c5
// ?make_heap@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x547404
// ?sort_heap@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x54744c
// ?_Unguarded_partition@std@@YA?AV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@V21@0UEEFileNameSorter@@PAVFSFileSpec@@@Z
// TEMPLATE: EXE 0x547719
// ?_Unguarded_insert@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@VFSFileSpec@@UEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x54778b
// ?_Ucopy@?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@IAEPAUEEDisplayMode@@V?$_Ptrit@UEEDisplayMode@@HPBU1@ABU1@PAU1@AAU1@@2@0PAU3@@Z
// TEMPLATE: EXE 0x547820
// ??4EEDisplayMode@@QAEAAU0@ABU0@@Z
// TEMPLATE: EXE 0x54785b
// ??0EEDisplayScreen@@QAE@ABU0@@Z
// TEMPLATE: EXE 0x547895
// ??_GEEDisplayMode@@QAEPAXI@Z
// TEMPLATE: EXE 0x5478bf
// ??0?$vector@UEEDisplayMode@@V?$allocator@UEEDisplayMode@@@std@@@std@@QAE@ABV01@@Z
// TEMPLATE: EXE 0x547959
// ?_Make_heap@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@PAHPAVFSFileSpec@@@Z
// TEMPLATE: EXE 0x5479c9
// ?pop_heap@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0UEEFileNameSorter@@@Z
// TEMPLATE: EXE 0x5479f5
// ?iter_swap@std@@YAXV?$_Ptrit@VFSFileSpec@@HPAV1@AAV1@PAV1@AAV1@@1@0@Z
// TEMPLATE: EXE 0x547a1e
// ?_Construct@std@@YAXPAUEEDisplayMode@@ABU2@@Z
// The UList<EEComplexUnit*>::sNodePool chain pieces and the memory pool's COMDATs, the FSFileSpec heap helpers
// TEMPLATE: EXE 0x54622a
// TEMPLATE: EXE 0x54624d
// TEMPLATE: EXE 0x546276
// TEMPLATE: EXE 0x546286
// TEMPLATE: EXE 0x546296
// TEMPLATE: EXE 0x5462a6
// TEMPLATE: EXE 0x5462d9
// TEMPLATE: EXE 0x546866
// TEMPLATE: EXE 0x547a6a
// TEMPLATE: EXE 0x547bb9
// TEMPLATE: EXE 0x547c29
// TEMPLATE: EXE 0x547c5f
// TEMPLATE: EXE 0x547d39
// TEMPLATE: EXE 0x547d8a
// TODO 0x547da5, 0x547dcd,
// 0x547dd9, 0x547de5, 0x547df1: COMDATs not emitted/named yet

// ICF-FOLDED: EXE 0x4fca98
// (no address of its own: folded into the shared `xor eax, eax; ret` body of EEUnitGoal::GetOutOfSynchChecksum)
long EEFn0FCA98()
{
    return 0;
}
