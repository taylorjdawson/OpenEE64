"""Check the actual join matcher offline with the AoC mod's old and new version strings."""
from pathlib import Path
import configparser
import subprocess
import tempfile

config = configparser.ConfigParser(interpolation=None)
config.read("src/Art of Conquest/Mod/mod.ini")
version = config["Mod"]["GameVersion"]
assert version == "2002.8.17.v1.07"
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
    const char* versions[] = {argv[1], "2002.8.17.v1.06", "2002.8.17.v1.00"};
    for (const char* version : versions) {
        gGameVersion = version;
        EEJoinIdentityStart();
        int n=0;
        do {
            const std::string current = gGameVersion.text;
            const std::string base = std::string(version).substr(std::string(version).find('v'));
            assert(current.substr(0, base.size()) == base);
            for (const char* peer : versions) {
                const std::string full = peer;
                const std::string other = full.substr(full.find('v')) + current.substr(base.size());
                assert(EEJoinIdentityMatch(other.c_str(), gBinaryChecksum) ==
                       (full == version ? kJoinMatches : kJoinOtherVersion));
            }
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
