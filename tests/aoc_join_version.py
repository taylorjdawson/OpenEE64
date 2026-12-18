"""Check the actual join matcher offline with the AoC mod's old and new version strings."""
from pathlib import Path
import configparser
import subprocess
import tempfile

config = configparser.ConfigParser(interpolation=None)
config.read("src/Art of Conquest/Mod/mod.ini")
version = config["Mod"]["GameVersion"]
assert version == "2002.8.17.v1.06"
assert config["Mod"]["Id"] == "unearthed.aoc" and "Version" not in config["Mod"]
checks = config["Mod"]["JoinChecksums"]
source = Path("src/Empire Earth/Communications/EEJoinIdentity.cpp").read_text()
body = source[source.index("static const uint32_t kGameJoinChecksums"):]
mock = r"""
#include "ee/EEJoinIdentity.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cassert>
struct Manager {
    const char* checks;
    const char* GetJoinChecksums() { return checks; }
    void Log(const char*, ...) { assert(false); }
} gModManager;
struct UWideString {
    std::string text;
    size_t Find(const char* s, size_t pos) const { return text.find(s,pos); }
    size_t GetLength() const { return text.size(); }
    const char* GetIndexedSubstring(size_t pos, size_t last) const {
        assert(last+1 == text.size());
        return text.c_str()+pos;
    }
    void operator=(const char* s) { text=s; }
} gGameVersion;
unsigned long gBinaryChecksum;
"""
test = r"""
int main(int argc, char** argv) {
    assert(argc==3);
    gModManager.checks = argv[2];
    for (const char* version : {argv[1], (char*)"2002.8.17.v1.00"}) {
        gGameVersion = version;
        EEJoinIdentityStart();
        int n=0;
        do {
            std::string current=gGameVersion.text;
            std::string other = (current.substr(0,5)=="v1.06" ? "v1.00" : "v1.06") + current.substr(5);
            assert(EEJoinIdentityMatch(current.c_str(),gBinaryChecksum)==kJoinMatches);
            assert(EEJoinIdentityMatch(other.c_str(),gBinaryChecksum)==kJoinOtherVersion);
            ++n;
        } while (EEJoinIdentityPresentNext());
        assert(n==3);
    }
    puts("PASS matching and mixed AoC versions, 3 identities in each direction");
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary=Path(tmp)/"join"
    subprocess.run(["clang++", "-std=c++17", "-Iinclude", "-x", "c++", "-", "-o", str(binary)],
                   input=mock+body+test, text=True, check=True)
    subprocess.run([str(binary),version,checks], check=True)
