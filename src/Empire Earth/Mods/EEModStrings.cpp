// EEModStrings: the game's strings by key, and the texts the mods give them (new unit, not in the original game;
// EEModDatabase.h).
//
// Every string of the game has a key, made from its name by one rule (tools/lang_strings.py: its name in
// ee/EEStringIDs.h without IDS_, in lower case, IDS_NEXT_GRAPH -> next_graph; 0x<its id in hex> where the header has
// none; a name the header made from Art of Conquest's text where Empire Earth's string of that id is another text is
// made from Empire Earth's, in both games). The keys' table, src/Empire Earth/Language/LanguageKeys.cpp, is generated
// with the strings' own. The ids stay the game's: the game asks for a string by its id, a mod names it by its key.
//
// A mod gives texts by key in one UTF-8 file per language in its folder, as EmpireEarthGold's Strings files give them
// by id: Strings\<language>.txt, the game's language as 4 hex digits (0409 for English; the install's language,
// EEModReadGameLanguage). The English file is read first and the game's language's over it, so a key the language's
// file lacks has its English
// text, and a mod that ships the English file alone has its new strings in every language. A line `key = text`: the key
// without the blanks around it (letter case does not count), the text all that follows "= " up to the line's end; \n in
// it is a line break, \\ a backslash. `key #number = text` gives a new string its number too, for a mod's code or data
// that asks for it by number (an expansion's own strings, by their retail numbers): the number is taken only when the
// game's table has no string of it and no mod earlier in the load order took it; else the string is left out, logged in
// Mods\mods.log, as the number is the game's or the earlier mod's. A key that is a string already keeps its id (its
// text is given), and the number is logged as not taken. A cosmetic mod gives no string a number (its lines are taken
// by key): a number it took could leave a simulation mod's string out on one machine. A line starting with ; is a
// comment, a line without = is logged and left. A later line of a key wins, and a later mod's file. A mod's file is
// read before its scripts run (a script names the mod's new strings), the file of a folder it uses on top of its own
// when its script uses it (ee.mod.use), so that the script's next lines name that folder's new strings.
//
// A key no string has (and no number) is a new string: the simulation mods' new strings are given ids up from the one
// above the game's last (past the numbers the mods took), in load order and, within a folder, in the order of the keys
// of both its files, so that every machine gives each the same whatever its language. A cosmetic mod, which may run on
// one machine and not on another, gives its new strings ids down from the one below the last (0xffff, read as a signed
// 16 bits, is -1: no string), so that it shifts none of the simulation mods'; a key a cosmetic mod made new that a
// simulation mod then gives a text is given a simulation id from there on (the cosmetic id keeps its text). A
// simulation mod that only names such a key, giving it no text, gets the cosmetic id, which another machine may not
// have: a simulation mod is not to lean on a cosmetic one's keys. Each is logged by its key, so that a misspelled key,
// which is a new string too, shows in Mods\mods.log. A text is UTF-8 and is given to the game in the game's code page
// (platform/PlatString.h, the install's language's: a character the page lacks becomes '?').
//
// The install's own texts of the game's strings, in its language (the installer's Language\<language>.txt, made from
// the install's Language.dll), are read once at the start, below every mod's: a string none of them gives has the
// install's text, else the table's (English).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <set>
#include <string>
#include <vector>

#include "lle/LowLevelEngine.h"
#include "lle/UResourceFile.h"
#include "lle/UResourceStrings.h"
#include "lle/UWideString.h"
#include "platform/PlatFile.h"
#include "platform/PlatPath.h"
#include "platform/PlatString.h"

#include "ee/EEModOverride.h"
#include "ee/EEModManager.h"

#include "EEModDatabase.h"

static const long kLastStringID = 0xffff;   // (an id is the 16 bits of the string table's: lle/UResourceStrings.h)

static std::map<long, std::string> sTexts;              // the mods' texts by id, in the game's code page
static std::map<std::string, long> sNewStrings;         // the keys of the strings the mods made, and their ids
static std::map<long, std::string> sNewKeys;            // the same the other way round
static long sNextID = -1;                               // a simulation mod's next; -1: the first one above the game's last
static long sNextCosmeticID = kLastStringID - 1;        // a cosmetic mod's next, down from the one below the last
static std::set<std::string> sCosmeticKeys;             // the keys of the new strings that have a cosmetic mod's id
static bool sIsSimulation = true;                       // whether the mod whose texts were read last is a simulation mod
static std::map<long, std::string> sLanguageTexts;      // the install's texts of the game's strings by id, in its code page
static unsigned int sLanguage = 0x0409;                 // the install's language (EEModReadGameLanguage)

// A key as a script or a file writes it -> as the table has it (lower case)
static std::string EEModStringKey(const std::string& inKey)
{
    std::string theKey = inKey;
    for (size_t i = 0; i < theKey.size(); i++) {
        if (theKey[i] >= 'A' && theKey[i] <= 'Z')
            theKey[i] += 'a' - 'A';
    }
    return theKey;
}

// UTF-8 -> the game's code page (a byte that no UTF-8 sequence holds is a character the page lacks, and so is a
// sequence longer than its character needs, one of a UTF-16 surrogate's, which is no character, and a NUL, which
// would end the text)
std::string EEModGameText(const std::string& inText)
{
    static const unsigned long kLeast[] = {0, 1, 0x80, 0x800, 0x10000};   // (the least character of each length)
    std::vector<wchar_t> theWide;
    size_t i = 0;
    while (i < inText.size()) {
        const unsigned char theLead = (unsigned char)inText[i];
        size_t theLength = 0;   // (the sequence's bytes; 0: no sequence starts with this one)
        if (theLead < 0x80)
            theLength = 1;
        else if (theLead >= 0xc2 && theLead < 0xe0)
            theLength = 2;
        else if (theLead >= 0xe0 && theLead < 0xf0)
            theLength = 3;
        else if (theLead >= 0xf0 && theLead < 0xf5)
            theLength = 4;
        unsigned long theCharacter = theLength > 1 ? theLead & (0x7f >> theLength) : theLead;
        size_t k = 1;
        while (k < theLength && i + k < inText.size() && ((unsigned char)inText[i + k] & 0xc0) == 0x80) {
            theCharacter = (theCharacter << 6) | ((unsigned char)inText[i + k] & 0x3f);
            k++;
        }
        if (theLength == 0 || k < theLength) {
            theWide.push_back(L'?');
            i += theLength == 0 ? 1 : k;
            continue;
        }
        const bool theIsCharacter = theCharacter >= kLeast[theLength] && (theCharacter < 0xd800 || theCharacter > 0xdfff);
        theWide.push_back(theIsCharacter && theCharacter <= 0xffff ? (wchar_t)theCharacter : L'?');
        i += theLength;
    }
    std::string theText(2 * theWide.size(), '\0');   // (a double-byte code page's characters take two)
    if (!theWide.empty())
        theText.resize(PlatWideToText(&theWide[0], (uint32_t)theWide.size(), &theText[0], (uint32_t)theText.size()));
    return theText;
}

// The game's code page -> UTF-8, EEModGameText's way back (a UTF-16 surrogate pair one character, a lone surrogate '?')
std::string EEModScriptText(const char* inText)
{
    return PlatTextToUTF8(inText);
}

long EEModFindString(const std::string& inKey)
{
    const std::string theKey = EEModStringKey(inKey);
    unsigned long theLow = 0, theHigh = gResourceStringKeyCount;
    while (theLow < theHigh) {
        unsigned long theMiddle = (theLow + theHigh) / 2;
        if (strcmp(gResourceStringKeys[theMiddle].mKey, theKey.c_str()) < 0)
            theLow = theMiddle + 1;
        else
            theHigh = theMiddle;
    }
    if (theLow < gResourceStringKeyCount && strcmp(gResourceStringKeys[theLow].mKey, theKey.c_str()) == 0)
        return gResourceStringKeys[theLow].mID;
    std::map<std::string, long>::const_iterator theNew = sNewStrings.find(theKey);
    return theNew == sNewStrings.end() ? -1 : theNew->second;
}

std::string EEModGetStringKey(long inID)
{
    static std::map<long, const char*> sGameKeys;   // (the game's, made when first asked)
    if (sGameKeys.empty()) {
        for (unsigned long i = 0; i < gResourceStringKeyCount; i++)
            sGameKeys[gResourceStringKeys[i].mID] = gResourceStringKeys[i].mKey;
    }
    std::map<long, const char*>::const_iterator theKey = sGameKeys.find(inID);
    if (theKey != sGameKeys.end())
        return theKey->second;
    std::map<long, std::string>::const_iterator theNew = sNewKeys.find(inID);
    return theNew == sNewKeys.end() ? std::string() : theNew->second;
}

bool EEModIsNewString(long inID)
{
    return sNewKeys.find(inID) != sNewKeys.end();
}

// Whether the game's own table has a string of the id inID (gResourceStrings is sorted by id)
static bool EEModGameHasString(long inID)
{
    unsigned long theLow = 0, theHigh = gResourceStringCount;
    while (theLow < theHigh) {
        unsigned long theMiddle = (theLow + theHigh) / 2;
        if ((long)gResourceStrings[theMiddle].mID < inID)
            theLow = theMiddle + 1;
        else
            theHigh = theMiddle;
    }
    return theLow < gResourceStringCount && (long)gResourceStrings[theLow].mID == inID;
}

// A string a mod's file gives its number (key #number = text) -> its id, or -1 when it is left out (logged; inTitle:
// the file, for the log)
static long EEModSetNumberedText(const std::string& inKey, long inNumber, const std::string& inText,
                                 const std::string& inTitle)
{
    const std::string theKey = EEModStringKey(inKey);
    const long theFound = EEModFindString(theKey);
    if (theFound >= 0) {   // (a string already: the game's, or a mod's)
        if (theFound != inNumber)
            gModManager.Log("%s: \"%s\" is a string already (%ld): the number %ld is not taken", inTitle.c_str(),
                            theKey.c_str(), theFound, inNumber);
        sTexts[theFound] = EEModGameText(inText);
        return theFound;
    }
    if (EEModGameHasString(inNumber)) {
        gModManager.Log("%s: \"%s\" #%ld: the game has a string of that number; left out", inTitle.c_str(),
                        theKey.c_str(), inNumber);
        return -1;
    }
    std::map<long, std::string>::const_iterator theTaken = sNewKeys.find(inNumber);
    if (theTaken != sNewKeys.end()) {
        gModManager.Log("%s: \"%s\" #%ld: a mod earlier in the load order gave that number to \"%s\"; left out",
                        inTitle.c_str(), theKey.c_str(), inNumber, theTaken->second.c_str());
        return -1;
    }
    sNewStrings[theKey] = inNumber;
    sNewKeys[inNumber] = theKey;
    sTexts[inNumber] = EEModGameText(inText);
    return inNumber;
}

// The string of the key has the text from now on; a new string takes a simulation mod's next id or a cosmetic one's
// (EEModSetText, EEModSetInterfaceText)
static long EEModSetTextOfKind(const std::string& inKey, const std::string& inText, bool inIsSimulation)
{
    const bool theIsSimulation = inIsSimulation;
    const std::string theKey = EEModStringKey(inKey);
    long theID = EEModFindString(theKey);
    const bool theIsCosmetic = theID >= 0 && sCosmeticKeys.count(theKey) != 0;
    if (theID < 0 || (theIsSimulation && theIsCosmetic)) {
        if (sNextID < 0)
            sNextID = gResourceStringCount != 0 ? gResourceStrings[gResourceStringCount - 1].mID + 1 : 0;
        while (sNewKeys.count(sNextID) != 0)   // (past the numbers the mods' files took)
            sNextID++;
        while (sNewKeys.count(sNextCosmeticID) != 0)
            sNextCosmeticID--;
        if (sNextID > sNextCosmeticID)
            return -1;
        if (theIsCosmetic)
            sCosmeticKeys.erase(theKey);   // (its cosmetic id keeps its key and text, for what named it)
        else if (!theIsSimulation)
            sCosmeticKeys.insert(theKey);
        theID = theIsSimulation ? sNextID++ : sNextCosmeticID--;
        sNewStrings[theKey] = theID;
        sNewKeys[theID] = theKey;
    }
    sTexts[theID] = EEModGameText(inText);
    return theID;
}

long EEModSetText(const std::string& inKey, const std::string& inText, const EEMod* inMod)
{
    return EEModSetTextOfKind(inKey, inText, inMod != NULL ? inMod->mIsSimulation : sIsSimulation);
}

long EEModSetInterfaceText(const std::string& inKey, const std::string& inText)
{
    return EEModSetTextOfKind(inKey, inText, false);
}

// The texts of one Strings file put in ioTexts by key, over what is there, and the numbers its lines give in ioNumbers
// (inTitle: its name in the log) -> false when there is no such file
static bool EEModReadStringsFile(const std::string& inPath, const std::string& inTitle,
                                 std::map<std::string, std::string>& ioTexts, std::map<std::string, long>& ioNumbers)
{
    FILE* theFile = PlatFOpen(inPath.c_str(), "rb");
    if (theFile == NULL)
        return false;
    std::string theData;
    char theChunk[4096];
    size_t theRead;
    while ((theRead = fread(theChunk, 1, sizeof(theChunk), theFile)) > 0)
        theData.append(theChunk, theRead);
    fclose(theFile);
    if (theData.compare(0, 3, "\xef\xbb\xbf") == 0)
        theData.erase(0, 3);   // (a UTF-8 file's mark)
    size_t theStart = 0;
    long theLine = 0;
    while (theStart < theData.size()) {
        size_t theEnd = theData.find('\n', theStart);
        if (theEnd == std::string::npos)
            theEnd = theData.size();
        std::string theText = theData.substr(theStart, theEnd - theStart);
        theStart = theEnd + 1;
        theLine++;
        if (!theText.empty() && theText[theText.size() - 1] == '\r')
            theText.erase(theText.size() - 1);
        const size_t theFirst = theText.find_first_not_of(" \t");
        if (theFirst == std::string::npos || theText[theFirst] == ';')
            continue;
        const size_t theEquals = theText.find('=');
        if (theEquals == std::string::npos || theEquals == theFirst) {
            gModManager.Log("%s:%ld: not a line \"key = text\", left out", inTitle.c_str(), theLine);
            continue;
        }
        std::string theValue;
        for (size_t i = theEquals + (theText.compare(theEquals, 2, "= ") == 0 ? 2 : 1); i < theText.size(); i++) {
            if (theText[i] == '\\' && i + 1 < theText.size() && (theText[i + 1] == 'n' || theText[i + 1] == '\\')) {
                theValue += theText[i + 1] == 'n' ? '\n' : '\\';
                i++;
            } else {
                theValue += theText[i];
            }
        }
        const size_t theKeyEnd = theText.find_last_not_of(" \t", theEquals - 1);   // (theFirst at the least)
        std::string theKey = theText.substr(theFirst, theKeyEnd - theFirst + 1);
        long theNumber = -1;
        const size_t theHash = theKey.find('#');
        if (theHash != std::string::npos) {   // (key #number)
            const std::string theDigits = theKey.substr(theHash + 1);
            char* theStop = NULL;
            theNumber = theDigits.empty() ? -1 : strtol(theDigits.c_str(), &theStop, 10);
            const size_t theNameEnd = theHash == 0 ? std::string::npos : theKey.find_last_not_of(" \t", theHash - 1);
            if (theNumber < 0 || theNumber >= kLastStringID || theStop == NULL || *theStop != '\0'
                || theNameEnd == std::string::npos) {
                gModManager.Log("%s:%ld: not a line \"key #number = text\" (a number 0 to %ld), left out",
                                inTitle.c_str(), theLine, kLastStringID - 1);
                continue;
            }
            theKey = theKey.substr(0, theNameEnd + 1);
            ioNumbers[EEModStringKey(theKey)] = theNumber;
        }
        ioTexts[EEModStringKey(theKey)] = theValue;
    }
    return true;
}

void EEModReadStrings(const EEMod& inMod, const std::string& inRoot)
{
    static const unsigned int kFallbackLanguage = 0x0409;   // (English: read first, the game's language's file over it)
    sIsSimulation = inMod.mIsSimulation;   // (the texts its scripts give from here on are the mod's: EEModSetText)
    const std::string theFolder = inMod.mFolder + "\\" + inRoot.substr(inMod.mDirectory.size());
    std::map<std::string, std::string> theTexts;   // (by key, of both files: the new ones are given their ids in this order)
    std::map<std::string, long> theNumbers;        // (the keys the files give a number)
    std::string theTitle;   // (the files read, for the log)
    const unsigned int theLanguages[2] = {kFallbackLanguage, sLanguage};
    for (int i = 0; i < 2; i++) {
        if (i == 1 && theLanguages[1] == kFallbackLanguage)
            break;
        char theName[32];
        sprintf(theName, "Strings\\%04x.txt", theLanguages[i]);
        if (!EEModReadStringsFile(inRoot + theName, theFolder + theName, theTexts, theNumbers))
            continue;
        theTitle += (theTitle.empty() ? theFolder + "Strings\\" : std::string(" + ")) + (theName + 8);
    }
    if (theTitle.empty())
        return;
    // (a cosmetic mod gives no string a number: a number it took could leave a simulation mod's string out on this
    // machine alone, and a mod's code asks for its strings by number; its lines are taken by their keys)
    if (!inMod.mIsSimulation && !theNumbers.empty()) {
        gModManager.Log("%s: a cosmetic mod gives no string a number: its %lu line(s) \"key #number\" are taken by key",
                        theTitle.c_str(), (unsigned long)theNumbers.size());
        theNumbers.clear();
    }
    unsigned long theNew = 0;
    unsigned long theNumbered = 0;
    // the strings the files give a number first, so that no new string by key takes a number one of them names
    for (std::map<std::string, long>::const_iterator it = theNumbers.begin(); it != theNumbers.end(); ++it) {
        const long theOld = EEModFindString(it->first);
        if (EEModSetNumberedText(it->first, it->second, theTexts[it->first], theTitle) == it->second && theOld < 0)
            theNumbered++;
    }
    for (std::map<std::string, std::string>::const_iterator it = theTexts.begin(); it != theTexts.end(); ++it) {
        if (theNumbers.count(it->first) != 0)
            continue;
        const long theOld = EEModFindString(it->first);
        const long theID = EEModSetText(it->first, it->second, &inMod);
        if (theID < 0) {
            gModManager.Log("%s: no id is left for the new string \"%s\", left out", theTitle.c_str(), it->first.c_str());
            continue;
        }
        if (theID != theOld) {   // (a key no string had, or one moved from a cosmetic id to a simulation one)
            gModManager.Log("%s: \"%s\" is a new string (%ld): %s", theTitle.c_str(), it->first.c_str(), theID,
                            theOld < 0 ? "no string had that key" : "a cosmetic mod's string had it");
            theNew++;
        }
    }
    gModManager.Log("%s: %lu text(s) by key, %lu of them new strings, %lu new by their own numbers", theTitle.c_str(),
                    (unsigned long)theTexts.size(), theNew, theNumbered);
}

void EEModClearStrings()
{
    sTexts.clear();
    sNewStrings.clear();
    sNewKeys.clear();
    sNextID = -1;
    sNextCosmeticID = kLastStringID - 1;
    sCosmeticKeys.clear();
    sIsSimulation = true;
}

std::string EEModGameString(const char* inKey)
{
    static std::map<std::string, std::string> sGameTexts;   // (by key, in the game's code page)
    static bool sRead = false;
    if (!sRead) {
        sRead = true;
        char theRoot[PLAT_MAX_PATH];
        std::map<std::string, std::string> theTexts;
        std::map<std::string, long> theNumbers;   // (not used: these are the game's own texts by key)
        if (PlatPathGetDataRoot(theRoot, sizeof(theRoot)) != 0) {
            const unsigned int theLanguages[2] = {0x0409, sLanguage};
            for (int i = 0; i < 2; i++) {
                if (i == 1 && theLanguages[1] == theLanguages[0])
                    break;
                char theName[32];
                sprintf(theName, "Strings\\%04x.txt", theLanguages[i]);
                EEModReadStringsFile(std::string(theRoot) + theName, theName, theTexts, theNumbers);
            }
        }
        for (std::map<std::string, std::string>::const_iterator it = theTexts.begin(); it != theTexts.end(); ++it)
            sGameTexts[it->first] = EEModGameText(it->second);
    }
    std::map<std::string, std::string>::const_iterator theText = sGameTexts.find(EEModStringKey(inKey));
    return theText != sGameTexts.end() ? theText->second : std::string(inKey);
}

// A string a running mod gave, else the install's language's text of it, by its id (UResourceFile::sStringOverride)
EE_OVERRIDABLE(presentation)
bool EEModGetText(long inID, UWideString& outString)
{
    std::map<long, std::string>::const_iterator theText = sTexts.find(inID);
    if (theText == sTexts.end()) {
        theText = sLanguageTexts.find(inID);
        if (theText == sLanguageTexts.end())
            return false;
    }
    outString = theText->second.c_str();
    return true;
}

void EEModReadGameLanguage(unsigned int inLanguage, const std::string& inPath)
{
    sLanguage = inLanguage;
    std::map<std::string, std::string> theTexts;
    std::map<std::string, long> theNumbers;   // (none: they are the game's own strings)
    if (inPath.empty() || !EEModReadStringsFile(inPath, inPath, theTexts, theNumbers))
        return;
    for (std::map<std::string, std::string>::const_iterator it = theTexts.begin(); it != theTexts.end(); ++it) {
        const long theID = EEModFindString(it->first);
        if (theID >= 0)
            sLanguageTexts[theID] = EEModGameText(it->second);
    }
    UResourceFile::sStringOverride = EEModGetText;
}

unsigned int EEModGameLanguage()
{
    return sLanguage;
}
