// DEVIATION (new): the choices of the game options a mod's tables may change, one list for the game's set-up screen
// and the online lobby (ee/EEGameOptionChoices.h).
#include <windows.h>

#include "lle/LowLevelEngine.h"
#include "lle/UResourceFile.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPlayer.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGameVariant.h"
#include "ee/EEStartingResources.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EETechTreeTechID.h"
#include "ee/EEStringIDs.h"
#include "ee/EEGameOptionChoices.h"
#include "ee/EEModEvents.h"     // DEVIATION (mods): the mods' events
#include "ee/EEModMapSizes.h"   // DEVIATION: the mods' map sizes

// the world values of the unit limit's range (its least and most) and of the most wonders for victory
static const long kWorldUnitLimit = 26;
static const long kWorldMostWonders = 77;
static const long kUnitLimitStep = 50;

// -> the unit limit the list offers after inLimit (at most world value #26's most): 50 more, or the step the mods give
static long EENextUnitLimit(long inLimit)
{
    long theStep = kUnitLimitStep;
    // DEVIATION: the hook unit_limit_step (ee/EEModEvents.h). A step past the most ends the list (inLimit and a mod's
    // step could add up past what a long holds)
    if (gModHandlers[kModEventUnitLimitStep] != NULL) {
        theStep = EEModAskUnitLimitStep(inLimit, theStep);
        long theMost = gWorldTable.GetLongValue2(kWorldUnitLimit);
        if (theStep > theMost - inLimit)
            return theMost + 1;
    }
    return inLimit + theStep;
}

// -> whether a game variant row may be chosen
static bool EEIsChoosableVariant(unsigned long inRow)
{
    return inRow < EEGetNumberOfGameVariants() && gGameVariants[inRow] != NULL && gGameVariants[inRow]->mSelectable == true;
}

unsigned long EEGetGameOptionChoiceCount(EEGameOptionChoice inChoice)
{
    switch (inChoice) {
    case kEEChoiceMapType:
        return EERMGetNumberOfGenerators();
    case kEEChoiceMapSize:
        return kGameMapSizeCount + EEModGetMapSizeCount();
    case kEEChoiceResources:
        return EEGetNumberOfResourceLevels();
    case kEEChoiceEpochStart:
        return gEpochChoiceCount + 1;
    case kEEChoiceEpochEnd:
        return gEpochChoiceCount;
    case kEEChoiceUnitLimit: {
        unsigned long theCount = 0;
        long theMost = gWorldTable.GetLongValue2(kWorldUnitLimit);
        for (long theLimit = gWorldTable.GetLongValue(kWorldUnitLimit); theLimit <= theMost;
             theLimit = EENextUnitLimit(theLimit))
            theCount++;
        return theCount;
    }
    case kEEChoiceWonders:
        return gWorldTable.GetLongValue(kWorldMostWonders) + 1;
    case kEEChoiceVariant: {
        unsigned long theCount = 0;
        for (unsigned long i = 0; i < EEGetNumberOfGameVariants(); i++)
            if (EEIsChoosableVariant(i))
                theCount++;
        return theCount;
    }
    }
    return 0;
}

long EEGetGameOptionChoiceValue(EEGameOptionChoice inChoice, unsigned long inEntry)
{
    if (inEntry >= EEGetGameOptionChoiceCount(inChoice))
        return 0;
    switch (inChoice) {
    case kEEChoiceUnitLimit: {
        long theLimit = gWorldTable.GetLongValue(kWorldUnitLimit);
        for (unsigned long i = 0; i < inEntry; i++)
            theLimit = EENextUnitLimit(theLimit);
        return theLimit;
    }
    case kEEChoiceVariant: {
        unsigned long theCount = 0;
        for (unsigned long i = 0; i < EEGetNumberOfGameVariants(); i++)
            if (EEIsChoosableVariant(i) && theCount++ == inEntry)
                return (long)i;
        return 0;
    }
    default:
        return (long)inEntry;
    }
}

bool EEFindGameOptionChoice(EEGameOptionChoice inChoice, long inValue, unsigned long& outEntry)
{
    unsigned long theCount = EEGetGameOptionChoiceCount(inChoice);
    for (unsigned long i = 0; i < theCount; i++)
        if (EEGetGameOptionChoiceValue(inChoice, i) == inValue) {
            outEntry = i;
            return true;
        }
    return false;
}

// Only the display can use a preceding entry. Keep EEFindGameOptionChoice exact for validation.
// With custom steps both lobbies must use the same list as the game, including the final shorter step.
bool EEFindDisplayedGameOptionChoice(EEGameOptionChoice inChoice, long inValue, unsigned long& outEntry)
{
    if (inChoice != kEEChoiceUnitLimit || gModHandlers[kModEventUnitLimitStep] == NULL)
        return EEFindGameOptionChoice(inChoice, inValue, outEntry);
    long theLimit = gWorldTable.GetLongValue(kWorldUnitLimit);
    long theMost = gWorldTable.GetLongValue2(kWorldUnitLimit);
    if (theLimit > theMost)
        return false;
    outEntry = 0;
    while (theLimit < inValue && theLimit < theMost) {
        long theNext = EENextUnitLimit(theLimit);
        if (theNext <= theLimit || theNext > theMost || theNext > inValue)
            break;
        theLimit = theNext;
        ++outEntry;
    }
    return true;
}

void EEGetGameOptionChoiceText(EEGameOptionChoice inChoice, long inValue, UWideString& outText)
{
    outText = "";
    switch (inChoice) {
    case kEEChoiceMapType:
        if (inValue >= 0 && (unsigned long)inValue < EERMGetNumberOfGenerators())
            outText = EERMGetGeneratorDisplayName((unsigned long)inValue);
        break;
    case kEEChoiceMapSize:
        if (inValue >= 0 && inValue < kGameMapSizeCount)
            gResource->GetString(IDS_MAP_SIZE_FIRST + inValue, outText);
        else
            EEModGetMapSizeName(inValue, outText);
        break;
    case kEEChoiceResources:
        if (inValue >= 0 && (unsigned long)inValue < EEGetNumberOfResourceLevels())
            gResource->GetString(EEGetResourceLevel(inValue)->GetNameID(), outText);
        break;
    case kEEChoiceEpochStart:
    case kEEChoiceEpochEnd:
        EETechTree::GetEpochName(inValue, outText);
        break;
    case kEEChoiceUnitLimit:
        sprintf(outText, "%ld", inValue);
        break;
    case kEEChoiceWonders:
        if (inValue > 0)
            sprintf(outText, "%ld", inValue);
        else
            gResource->GetString(IDS_LOBBY_OFF, outText);
        break;
    case kEEChoiceVariant:
        if (inValue >= 0 && (unsigned long)inValue < EEGetNumberOfGameVariants() && gGameVariants[inValue] != NULL)
            gResource->GetString(gGameVariants[inValue]->mNameID, outText);
        break;
    }
}
