// DEVIATION (new): the choices the game's set-up screens offer for the game options a mod's tables may change, one
// list for both: single player's and the multiplayer game's lobby (src/Empire Earth/UI Events/EEUIELobbyEvents.cpp)
// and the online lobby's game options (EELobbyGameOptionsCtrl, src/Empire Earth/WONAPI/WONLobby/GameCode). The
// original filled each screen its own way, the online lobby mostly from fixed lists in its layout file, so a mod's map
// types showed there but not its game variants, starting resources, unit limits or wonder counts
// (docs/DEVIATIONS.md, "The online lobby offers the game options' choices as the game's set-up screen does").
// The map sizes are one list too, of the game's six and the mods' (docs/DEVIATIONS.md, "Map sizes past Gigantic").
//
// Each list is built from the loaded tables (the mods' changes in them: mods apply as the game starts), and an
// entry's value is the option's value in EEGameOptions, so what a screen sends is what it sent before: with the
// original's tables every list is the original's.
#ifndef EE_EEGAMEOPTIONCHOICES_H
#define EE_EEGAMEOPTIONCHOICES_H

class UWideString;

enum EEGameOptionChoice {
    kEEChoiceMapType,       // the random map types, by their names' order (value: the generator's index)
    kEEChoiceMapSize,       // Tiny .. Gigantic, then the mods' sizes (ee/EEModMapSizes.h; value: the size)
    kEEChoiceResources,     // the starting resources (value: the set's index)
    kEEChoiceEpochStart,    // the epochs, then a random one (value: the epoch; gEpochChoiceCount for the random one)
    kEEChoiceEpochEnd,      // the epochs (value: the epoch)
    kEEChoiceUnitLimit,     // world value #26's least to its most, steps of 50 or unit_limit_step's (value: the limit)
    kEEChoiceWonders,       // off, then 1 to world value #77 (value: the wonders for victory, 0 for off)
    kEEChoiceVariant,       // the game variants that may be chosen (value: the variant's row in gGameVariants)
};

// -> the number of entries of a list
unsigned long EEGetGameOptionChoiceCount(EEGameOptionChoice inChoice);
// -> the value of a list's entry (0 for an entry past its end)
long EEGetGameOptionChoiceValue(EEGameOptionChoice inChoice, unsigned long inEntry);
// -> the text naming a value (empty for a map type, starting resources or variant the tables do not have)
void EEGetGameOptionChoiceText(EEGameOptionChoice inChoice, long inValue, UWideString& outText);
// -> the entry of a value; false when no entry has it
bool EEFindGameOptionChoice(EEGameOptionChoice inChoice, long inValue, unsigned long& outEntry);

// A saved limit between a mod's steps selects the preceding entry. The saved value itself stays exact.
bool EEFindDisplayedGameOptionChoice(EEGameOptionChoice inChoice, long inValue, unsigned long& outEntry);

#endif
