// Art of Conquest's functions of Empire Earth/Physics Thread/EEPhysics.cpp (tools/game_switch.py): the physics
// functions that know the resource timer, the four air traffic controls and the citizens' swaps
#include <windows.h>
#include "platform/PlatFile.h"
#include <vector>
#include <stdlib.h>

#include "lle/LowLevelEngine.h"
#include "lle/TSEvent.h"
#include "lle/TSThread.h"
#include "lle/TSReadWriteLock.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/NEMessage.h"
#include "lle/ISEntity.h"
#include "lle/ISDevice.h"
#include "lle/ISKeyboard.h"
#include "lle/Input System.h"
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
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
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

#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEGraphics.h"
#include "ee/EEPhysics.h"
#include "ee/EEMessage.h"
#include "ee/EEAEManager.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EECommunications.h"
#include "lle/NESynchronousServer.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEScenarioManager.h"
#include "ee/EETeam.h"
#include "ee/EECampaignProgress.h"
#include "lle/UIBlinkingButton.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "lle/USingleton.h"
#include "lle/UResourceFile.h"
#include "lle/GETerrainMesh.h"
#include "lle/NESynchronousClient.h"
#include "ee/EEClient.h"
#include "ee/EECalamityManager.h"
#include "ee/EEContagionManager.h"
#include "ee/EEPathManager.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEEffectManager.h"
#include "ee/EECivPowersManager.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUserInterface.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EEMap.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModProperties.h"
#include "ee/EEModData.h"   // DEVIATION (AoC as a mod): EE_DATA, for the variables a native mod reads

void EETestFixtureTick();   // EETestFixture.cpp
extern EE_DATA long gU531CF0;
extern EE_DATA unsigned long gU531CF4;              // 0x531cf4 (GetOutOfSynchChecksum: the last out-of-synch checksum)
extern UString gCampaignUser;              // 0x531cd0 (defined at the end of this unit; provisional name)
extern EE_DATA unsigned long& gContinentManagerChecksum;  // 0x530d10 (the continent manager's checksum; provisional name)
extern EE_DATA unsigned long gCollisionPeriod;      // 0x4c237c (.data = 1 after gCollisionDetectionUnit; provisional name)

// FUNCTION: EXE 0x5526d2
// Returns the unit's role in the queued unit swaps (the earliest wins): old 1, new 3; other owner 2 / 4;
// citizen to non-citizen 5 / 7, non-citizen to citizen 6 / 8; 0 when it is not swapped
// NEAR: inline budget: the original calls begin() out of line from the second mSound2Index7[i] on; mIsCitizen through a cast
// (EEPUnitSwap holds EEUnit*)
long EEPhysics::GetUnitSwapKind(EEComplexUnit* inUnit)
{
    long theResult = 0;
    for (long i = this->mUnitSwaps.size() - 1; i >= 0; i--) {
        if (this->mUnitSwaps[i].mOld == inUnit) {
            EEPlayer* theOldPlayer = this->mUnitSwaps[i].mOld->GetPlayer();
            if (theOldPlayer == this->mUnitSwaps[i].mNew->GetPlayer()) {
                theResult = 1;
                if (static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mOld)->mIsCitizen) {
                    if (!static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mNew)->mIsCitizen)
                        theResult = 5;
                } else {
                    if (static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mNew)->mIsCitizen)
                        theResult = 6;
                }
            } else
                theResult = 2;
        } else if (this->mUnitSwaps[i].mNew == inUnit) {
            EEPlayer* theOldPlayer = this->mUnitSwaps[i].mOld->GetPlayer();
            if (theOldPlayer == this->mUnitSwaps[i].mNew->GetPlayer()) {
                theResult = 3;
                if (static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mOld)->mIsCitizen) {
                    if (!static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mNew)->mIsCitizen)
                        theResult = 7;
                } else {
                    if (static_cast<EEComplexUnit*>(this->mUnitSwaps[i].mNew)->mIsCitizen)
                        theResult = 8;
                }
            } else
                theResult = 4;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x552a4d
// Reads the physics clocks, tick counters, timing averages and civ timer state from a saved game (the game-over
// flag after version 0.0xce, the resource timer from 0xfa); returns the first read error
long EEPhysics::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    long theResult;
    unsigned long theValue = 0;
    if (inMajorVersion == 0 && inMinorVersion <= 0xce) {
        theResult = RTSPhysics::Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(this->mCurrentTick);
            if (theResult == kErrorOK) {
                theResult = inFile.Read(this->mF84);
                if (theResult == kErrorOK) {
                    theResult = inFile.Read(this->mTicksPerGameSecond);
                    if (theResult == kErrorOK) {
                        theResult = inFile.Read(this->mTickSeconds);
                        if (theResult == kErrorOK) {
                            theResult = inFile.Read(this->mTimeOfDayStep);
                            if (theResult == kErrorOK) {
                                theResult = inFile.Read(this->mTickTime);
                                this->mTickTimeMs = (long)this->mTickTime;
                                if (theResult == kErrorOK) {
                                    theResult = inFile.Read(this->mTickStartTime);
                                    if (theResult == kErrorOK) {
                                        theResult = inFile.Read(this->mPreviousTickStartTime);
                                        if (theResult == kErrorOK) {
                                            theResult = inFile.Read(this->mNumTicksDone);
                                            if (theResult == kErrorOK) {
                                                theResult = inFile.Read(this->mTicksToProcess);
                                                if (theResult == kErrorOK) {
                                                    theResult = inFile.Read(this->mTickGapSum);
                                                    if (theResult == kErrorOK) {
                                                        theResult = inFile.Read(this->mTickGapCount);
                                                        if (theResult == kErrorOK) {
                                                            theResult = inFile.Read(this->mTickWorkSum);
                                                            if (theResult == kErrorOK) {
                                                                theResult = inFile.Read(this->mTickWorkCount);
                                                                if (theResult == kErrorOK) {
                                                                    theResult = inFile.Read(this->mGameClock);
                                                                    this->mGameTime = (long)this->mGameClock;
                                                                    if (theResult == kErrorOK) {
                                                                        theResult = inFile.Read(theValue);
                                                                        this->mAveragePhysicsUpdateTime = theValue;
                                                                        if (theResult == kErrorOK) {
                                                                            theResult = inFile.Read(theValue);
                                                                            this->mAverageTimeBetweenPhysicsTicks = theValue;
                                                                            if (theResult == kErrorOK) {
                                                                                theResult = inFile.Read(this->mTimeOfDayRuns);
                                                                                if (theResult == kErrorOK) {
                                                                                    theResult = inFile.Read(this->mAreaEffectsClock);
                                                                                    if (theResult == kErrorOK) {
                                                                                        theResult = inFile.Read(this->mCivTimerRuns);
                                                                                        if (theResult == kErrorOK) {
                                                                                            theResult = inFile.Read(this->mCivTimerFirstWarning);
                                                                                            if (theResult == kErrorOK) {
                                                                                                theResult = inFile.Read(this->mCivTimerSecondWarning);
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            this->mGameOver = false;
        }
    } else {
        theResult = RTSPhysics::Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(this->mCurrentTick);
            if (theResult == kErrorOK) {
                theResult = inFile.Read(this->mF84);
                if (theResult == kErrorOK) {
                    theResult = inFile.Read(this->mTicksPerGameSecond);
                    if (theResult == kErrorOK) {
                        theResult = inFile.Read(this->mTickSeconds);
                        if (theResult == kErrorOK) {
                            theResult = inFile.Read(this->mTimeOfDayStep);
                            if (theResult == kErrorOK) {
                                theResult = inFile.Read(this->mTickTime);
                                this->mTickTimeMs = (long)this->mTickTime;
                                if (theResult == kErrorOK) {
                                    theResult = inFile.Read(this->mTickStartTime);
                                    if (theResult == kErrorOK) {
                                        theResult = inFile.Read(this->mPreviousTickStartTime);
                                        if (theResult == kErrorOK) {
                                            theResult = inFile.Read(this->mNumTicksDone);
                                            if (theResult == kErrorOK) {
                                                theResult = inFile.Read(this->mTicksToProcess);
                                                if (theResult == kErrorOK) {
                                                    theResult = inFile.Read(this->mTickGapSum);
                                                    if (theResult == kErrorOK) {
                                                        theResult = inFile.Read(this->mTickGapCount);
                                                        if (theResult == kErrorOK) {
                                                            theResult = inFile.Read(this->mTickWorkSum);
                                                            if (theResult == kErrorOK) {
                                                                theResult = inFile.Read(this->mTickWorkCount);
                                                                if (theResult == kErrorOK) {
                                                                    theResult = inFile.Read(this->mGameClock);
                                                                    this->mGameTime = (long)this->mGameClock;
                                                                    if (theResult == kErrorOK) {
                                                                        theResult = inFile.Read(theValue);
                                                                        this->mAveragePhysicsUpdateTime = theValue;
                                                                        if (theResult == kErrorOK) {
                                                                            theResult = inFile.Read(theValue);
                                                                            this->mAverageTimeBetweenPhysicsTicks = theValue;
                                                                            if (theResult == kErrorOK) {
                                                                                theResult = inFile.Read(this->mTimeOfDayRuns);
                                                                                if (theResult == kErrorOK) {
                                                                                    theResult = inFile.Read(this->mAreaEffectsClock);
                                                                                    if (theResult == kErrorOK) {
                                                                                        theResult = inFile.Read(this->mCivTimerRuns);
                                                                                        if (theResult == kErrorOK) {
                                                                                            theResult = inFile.Read(this->mCivTimerFirstWarning);
                                                                                            if (theResult == kErrorOK) {
                                                                                                theResult = inFile.Read(this->mCivTimerSecondWarning);
                                                                                                if (theResult == kErrorOK) {
                                                                                                    theResult = inFile.Read(this->mGameOver);
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (inMinorVersion >= 0xfa && theResult == kErrorOK)
                theResult = inFile.Read(this->mResourceTimerPending);
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x553082
// Runs one physics tick: game clock, civ and resource timers, weather, paths, area effects, units, effects,
// calamities, AI, scenario and game over; then the timing averages and, on a server, the autosave clock
// NEAR: GetLongValue(0x5e) out of line and signed in the original (fild dword); TMGetTime hoisted into ebx
void EEPhysics::Tick()
{
    this->ReportStatistics();
    if (this->mTicksToProcess == 0) {
        this->DrainInput();
        this->ServeLoadSaveRequests();
    }
    // DEVIATION: the camera is not moved here (the original: Update(mSpeed) while ticks were due, paused, the game
    // over or no unit followed): the renderer moves it at each frame by the time gone (EEGraphics::FrameStarting).
    // Moved once a pass of this thread, the view stepped at a refresh rate above the ticks'. The camera feeds no
    // simulation
    if (!(this->mTicksToProcess > 0))
        return;
    EETestFixtureTick();   // shared optional trace and test fixture boundary
    // port: the original stores the sum as a float and truncates it from the x87 stack, unrounded (fst; _ftol)
    double theClock = this->GetTickTime() + this->mGameClock;
    this->mGameClock = theClock;
    this->mGameTime = (long)theClock;
    this->mTickRandom = UMFloatToLong(this->mRandom.Generate());
    this->mPreviousTickStartTime = this->mTickStartTime;
    this->mTickStartTime = TMGetTime();
    this->mTicksToProcess--;
    if (this->mGameOver != false)
        return;
    gWorld.UpdateActiveUnits();
    if (this->mCivTimerRuns)
        this->UpdateCivTimer();
    if (this->mResourceTimerPending) {
        long theResourceTime = gWorldTable.GetLongValue(0x5e) * 1000;
        if (theResourceTime <= this->mGameClock) {
            this->mResourceTimerPending = false;
            if (gWorld.mGameOptions.mResources == 4
                && gCivPowersManager.HasPower(gWorld.GetCurrentPlayer(), kCivPowerJustInTimeManufacturing)) {
                UWideString theText;
                gResource->GetString(IDS_JUST_IN_TIME_MANUFANUFACTURING_IS_NOW, theText);
                gUserInterface->AddChatLogEntry(theText, 0);
            }
        }
    }
    this->UpdateWeather();
    gPathManager.Update();
    this->UpdateAreaEffectsClock();
    this->CheckShiftMode();
    this->UpdateUnits();
    gEffectManager->Update();
    EECalamityManager::GetInstance()->Update(this->mTickTime);
    gArtificialIntelligence->Update();
    long theResult = 0;
    if (!gWorld.mInCinematic)
        theResult = gWorld.mScenarioManager->mGameResult;
    gWorld.mScenarioManager->Update();
    long theNewResult = gWorld.mInCinematic ? 0 : gWorld.mScenarioManager->mGameResult;
    if (theNewResult == 0) {
        if (!gWorld.mInCinematic) {
            theNewResult = gWorld.CheckGameOver();
            if (theNewResult != 0) {
                gWorld.mScenarioManager->mGameResult = theNewResult;
                this->EndGame(theNewResult == 1);
            }
        }
    } else if (theResult == 0)
        this->EndGame(theNewResult == 1);
    this->FlushWorld();
    unsigned long theStart = this->mTickStartTime;
    this->mTickWorkSum += TMGetTime() - theStart;
    this->mTickWorkCount++;
    if (this->mTickWorkSum >= 1000) {
        this->mAveragePhysicsUpdateTime = this->mTickWorkSum / this->mTickWorkCount;
        this->mTickWorkSum = 0;
        this->mTickWorkCount = 0;
    }
    this->mTickGapSum += theStart - this->mPreviousTickStartTime;
    this->mTickGapCount++;
    if (this->mTickGapSum >= 1000) {
        this->mAverageTimeBetweenPhysicsTicks = this->mTickGapSum / this->mTickGapCount;
        this->mTickGapSum = 0;
        this->mTickGapCount = 0;
    }
    this->mNumTicksDone++;
    if (this->mGameStarted) {
        this->mGameStarted = false;
        if ((gWorld.mGameOptions.mCampaignName.GetLength() > 0 && gWorld.mGameOptions.mCampaignChecksum > 0)
            || gWorld.mGameOptions.mIsScenarioGame)
            if (static_cast<unsigned long>(gWorld.GetCurrentPlayer()->mCivilization.GetAvailablePoints()) > 0)
                EESetCivBuilderButtonBlinking(true);
    }
    if (gCommunications->IsServer() != true || !(gGamePreferences.mSettings.mAutoSaveInMilliseconds > 0))
        return;
    this->mAutoSaveClock += this->mTimerInterval;
    if (!(this->mAutoSaveClock > gGamePreferences.mSettings.mAutoSaveInMilliseconds) || gWorld.mInCinematic
        || gWorld.mScenarioManager->mIsShowingDialog)
        return;
    this->mAutoSaveClock = 0;
    gPhysics->PostAutoSave();
    gCommunications->GetCurrentCommunicationsTick();
    gCommunications->GetCurrentCommunicationsTick();
}

// FUNCTION: EXE 0x553950
// Writes the physics clocks, tick counters, timing averages, civ timer state, game-over flag and resource timer
// to the saved game; returns the first write error
long EEPhysics::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    long theResult = RTSPhysics::Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCurrentTick);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mF84);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTicksPerGameSecond);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickSeconds);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTimeOfDayStep);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickStartTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPreviousTickStartTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumTicksDone);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTicksToProcess);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickGapSum);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickGapCount);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickWorkSum);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTickWorkCount);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGameClock);
    if (theResult == kErrorOK)
        theResult = outFile.Write((unsigned long)this->mAveragePhysicsUpdateTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write((unsigned long)this->mAverageTimeBetweenPhysicsTicks);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTimeOfDayRuns);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAreaEffectsClock);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCivTimerRuns);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCivTimerFirstWarning);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCivTimerSecondWarning);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGameOver);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mResourceTimerPending);
    return theResult;
}
