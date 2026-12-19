// C:\EEX\Empire Earth\Scenario Editor Actions\EESEARotateUnits.cpp (file name inferred: no __FILE__; RTTI class
// EESEARotateUnits). The editor's "rotate the selected units" action: 0x1aa74f..0x1aa802 (Virtual4, Rotate). After
// EESEAQuickSaveScenario.cpp, before EESEASaveScenario's ctor. Unit flags: the exe module set.
#include "ee/EEModOverride.h"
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

#include "ee/EmpireEarth.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEUnit.h"
#include "ee/EEAction.h"
#include "ee/EEUIManager.h"
#include "ee/EEUserInterface.h"
#include "ee/EECivilization.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EESEARotateUnits.h"
#include "lle/GE3DPoint.h"                  // DEVIATION: EESEAPlaceUnitsAt
#include "lle/GETerrainMesh.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EESEAPlaceUnitsAt.h"

// FUNCTION: EXE 0x5aa74f
// Turns every selected unit that can turn to face the action's yaw
// DEVIATION (Age of AI): editor undo observes this action around the stock operation.
EE_OVERRIDABLE(simulation)
void EESEARotateUnits::Virtual4()
{
    GETransformation theTransformation;
    EEUIFScenarioEditor* theEditor = gUIManager->mScenarioEditorForm;
    unsigned long theCount = theEditor->GetSelectedUnitCount();
    for (unsigned long i = 0; i < theCount; i++) {
        EEUnit*& theUnit = theEditor->mSelectedUnits[i];
        EEComplexUnit* theComplexUnit = theUnit->mComplexUnit;
        if (theComplexUnit == NULL || !(theUnit->mUnitClass->mAngularAcceleration > 0.0f))
            continue;
        theTransformation = theComplexUnit->mPhysicalModel.GetLocation();
        theTransformation.SetOrientationYPR(this->mYaw, 0.0f, 0.0f);
        theComplexUnit->SetTransformation(theTransformation, true);
    }
}

// FUNCTION: EXE 0x5aa7ec
// Sets the yaw to turn the selected units to and posts the action
void EESEARotateUnits::Rotate(float inYaw)
{
    this->mYaw = inYaw;
    gUserInterface->PostAction(this);
}

// ICF-FOLDED: EXE 0x5720c6
// Does nothing
// (folded into the shared empty slot)
void EESEARotateUnits::Virtual8()
{
}

// DEVIATION: not in the original. Keeps the places and posts the action (ee.ui.editor_place)
EESEAPlaceUnitsAt::EESEAPlaceUnitsAt(const std::vector<EESEAPlaceUnitsAtEntry>& inEntries)
    : EEAction(false), mEntries(inEntries)
{
    gUserInterface->PostAction(this);
}

// DEVIATION: not in the original. Puts each unit that can turn at its place, facing its yaw, as Virtual4 above turns
// one: its height the ground's (the water's surface at 0, as EEPreviewPlacement puts a ghost)
void EESEAPlaceUnitsAt::Virtual4()
{
    GETransformation theTransformation;
    for (unsigned long i = 0; i < this->mEntries.size(); i++) {
        const EESEAPlaceUnitsAtEntry& theEntry = this->mEntries[i];
        EEUnit* theUnit = gWorld.GetUnit(theEntry.mUnitID);
        if (theUnit == NULL)
            continue;   // (deleted by an action before this one)
        EEComplexUnit* theComplexUnit = theUnit->mComplexUnit;
        if (theComplexUnit == NULL || !(theUnit->mUnitClass->mAngularAcceleration > 0.0f))
            continue;
        float theZ = (float)gWorld.mMap->mTerrainMesh.GetMeshZ(theEntry.mX, theEntry.mY);
        if (theZ < 0.0f)
            theZ = 0.0f;
        theTransformation = theComplexUnit->mPhysicalModel.GetLocation();
        theTransformation.SetPosition(GE3DPoint(theEntry.mX, theEntry.mY, theZ));
        theTransformation.SetOrientationYPR(theEntry.mYaw, 0.0f, 0.0f);
        theComplexUnit->SetTransformation(theTransformation, true);
    }
}
