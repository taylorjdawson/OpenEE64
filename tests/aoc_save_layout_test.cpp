// Offline check for the native AoC module. Link this file with EEAoCSaveLayout.cpp.
// From the repository root on macOS or Linux:
// clang++ -std=c++17 -Iinclude -I"src/Art of Conquest/Mod" tests/aoc_save_layout_test.cpp "src/Art of Conquest/Mod/EEAoCSaveLayout.cpp" -o build/aoc_save_layout_test
#include <cstdio>
#include "ee/EEModManager.h"
#include "ee/EEModNative.h"
#include "ee/EEModOverride.h"
#include "EEAoCMod.h"

// The build's Together group makes EEPlayer::Save a witness for all the save overrides.
// The module only examines the names. Leave the function pointers null.
static EEModOverride sEntries[] = {
    {"_ZN8EEPlayer4LoadEmmR6FSFile", nullptr},
    {"", nullptr}
};
extern "C" const EEModOverrideTable EEModOverrides = {2, sEntries};

static int sLogs;
static int sRegistrations;
static bool sAccept;

static bool Register(const EEMod&, unsigned long version, bool retail, unsigned long epochs)
{
    ++sRegistrations;
    return version == 250 && retail && epochs == 15 && sAccept;
}

static bool Check(const char* name, bool present, bool accept)
{
    sEntries[1].mName = name;
    sLogs = sRegistrations = 0;
    sAccept = accept;
    EEMod mod;
    EEModHost host = {};
    host.mLog = [](const EEMod&, const char*) { ++sLogs; };
    host.mRegisterSaveLayout = Register;
    bool result = EEAoCRegisterSaveLayout(&host, mod);
    if (result == (!present || accept) && sRegistrations == (present ? 1 : 0) && sLogs == (present ? 0 : 1))
        return true;
    std::fprintf(stderr, "Unexpected save layout for %s (result %d, registrations %d, logs %d)\n",
                 name, result, sRegistrations, sLogs);
    return false;
}

int main()
{
    for (const char* name : {"_ZN8EEPlayer4SaveEmmR6FSFile", "?Save@EEPlayer@@UEAAJKKAEAVFSFile@@@Z"}) {
        if (!Check(name, true, true) || !Check(name, true, false))
            return 1;
    }
    // The extra Mach-O assembler prefix and a different signature cannot be table keys for this override.
    if (!Check("__ZN8EEPlayer4SaveEmmR6FSFile", false, true) || !Check("_ZN8EEPlayer4SaveEv", false, true))
        return 1;
    std::puts("AoC save layout tests passed");
    return 0;
}
