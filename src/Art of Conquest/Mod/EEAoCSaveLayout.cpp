// EEAoCSaveLayout: Art of Conquest's save layout, the module its reader and writer (new unit, not in the original game;
// ee/EEModSaveLayout.h). Art of Conquest's build keeps its layout where it was, in its texts of the classes' Load and
// Save, and compiles none of this unit.
//
// The module registers the layout, Art of Conquest's version 0.250, as it starts: while the mod runs the game writes
// that version and gives it to every Load and Save, takes a save of it whose mods block names the mod, and takes the
// files of that layout that carry no mods block (retail Art of Conquest's saved games, scenarios and campaigns).
//
// What reads and writes the layout is Art of Conquest's text of the game's Load, Save and RepairPointers functions
// and of the player's Reset and dtor, which the game marks for override: the module's build brings them (module.build
// beside this unit names them in its line Together, so that they come all or not at all: a game that wrote the
// record with one half of them could not read it with the other). The layout is registered only when the build
// brought them: a module built without them saves the game's own layout, with its mods block.
#include <string.h>

#include "ee/EEModNative.h"
#include "ee/EEModOverride.h"

#include "EEAoCMod.h"

// Art of Conquest's save version, 0.250 (its kSaveGameMinorVersion, .rdata 0x4420b0 of its exe)
static const unsigned long kAoCSaveGameMinorVersion = 250;
// Art of Conquest's epoch count (its kOriginalEpochCount: its saved options' "random epoch" value)
static const unsigned long kAoCOriginalEpochCount = 15;

// The module's table of its overrides (its build writes it: ee/EEModOverride.h)
extern "C" const EEModOverrideTable EEModOverrides;

// Whether the module's build brought the layout's functions: the player's Save stands for them all (Together)
static bool EEAoCCarriesSaveLayout()
{
    for (unsigned long i = 0; i < EEModOverrides.mCount; i++) {
        // The override table uses LLVM IR names (tools/override_entry.py), without Mach-O's extra underscore.
        const char* theName = EEModOverrides.mOverrides[i].mName;
        if (strcmp(theName, "?Save@EEPlayer@@UEAAJKKAEAVFSFile@@@Z") == 0 ||
            strcmp(theName, "_ZN8EEPlayer4SaveEmmR6FSFile") == 0)
            return true;
    }
    return false;
}

bool EEAoCRegisterSaveLayout(const EEModHost* inHost, const EEMod& inMod)
{
    if (!EEAoCCarriesSaveLayout()) {
        inHost->mLog(inMod, "its build does not carry the save layout's functions: the game's own layout is saved");
        return true;
    }
    return inHost->mRegisterSaveLayout(inMod, kAoCSaveGameMinorVersion, true, kAoCOriginalEpochCount);
}
