// EEModCivilizationTags: a made civilization's tags, in its file and sent to the other players (new unit, not in the
// original game; ee/EEModCivilizations.h).
#include <windows.h>
#include "ee/EETestSync.h"
#include <string.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "lle/LowLevelEngine.h"
#include "lle/NEMessage.h"
#include "lle/NEMessageID.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/FSFile.h"

#include "ee/EECommunications.h"
#include "ee/EEMessage.h"
#include "ee/EEClassRegistry.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEModCivilizations.h"
#include "ee/EEModJoin.h"
#include "ee/EEModJoinTransfer.h"
#include "ee/EEModManager.h"
#include "ee/EEModPlayers.h"

// The block's mark, after a civilization file's upgrade list
static const unsigned char kFileMark[8] = {'E', 'E', 'M', 'O', 'D', 'C', 'I', 'V'};
// The longest tag a file or a message carries (its length is one byte)
static const size_t kLongestTag = 255;
// The longest tags message. The host takes an input into a communications tick only while its size, the tick's and
// 0x1c stay under 0x240 (NESynchronousServer::SendCommunicationsTick), so one of 535 bytes or more would never leave
// its queue; 0x200 is under that, and is the host's own receive buffer
// (NESynchronousServer::ProcessPendingPlayerInputs)
static const unsigned long kLongestTagsMessage = 0x200;

// The Civilization Builder's civilization's tags
static std::vector<std::string> sBuilderTags;

// ---- a civilization file's block: the mark, the tags' count and each tag, the powers' count and each power's
// category's name and its own; each text its length (one byte), then its bytes

// A text of the block read -> false where the file ends
static bool EEModReadFileText(FSFile& inFile, std::string& outText)
{
    unsigned char theLength = 0;
    char theText[kLongestTag];
    unsigned long theRead = 0;
    if (inFile.Read(theLength) != kErrorOK || inFile.Read(theText, theLength, theRead) != kErrorOK ||
        theRead != theLength)
        return false;
    outText.assign(theText, theLength);
    return true;
}

static long EEModWriteFileText(FSFile& inFile, const std::string& inText)
{
    unsigned char theLength = (unsigned char)(inText.size() < kLongestTag ? inText.size() : kLongestTag);
    unsigned long theWritten = 0;
    long theResult = inFile.Write(theLength);
    if (theResult == kErrorOK)
        theResult = inFile.Write(inText.c_str(), theLength, theWritten);
    return theResult;
}

// The block a civilization file carries after its upgrade list, where the original stops reading, read where the
// file stands: its tags, and its upgrades of the mods' categories by their names (EEModFindUpgrade: their ids, which
// depend on the mods that run, appended to ioUpgrades; one no running mod has is left out, logged). Nothing when the
// file ends there.
static void EEModReadCivilizationFileBlock(FSFile& inFile, std::vector<std::string>& outTags,
                                           std::vector<unsigned short>& ioUpgrades)
{
    outTags.clear();
    unsigned char theMark[sizeof(kFileMark)];
    unsigned long theRead = 0;
    uint32_t theCount = 0;
    if (inFile.Read(theMark, sizeof(theMark), theRead) != kErrorOK || theRead != sizeof(theMark) ||
        memcmp(theMark, kFileMark, sizeof(kFileMark)) != 0 || inFile.Read(theCount) != kErrorOK)
        return;
    std::string theTag;
    for (uint32_t i = 0; i < theCount; i++) {
        if (!EEModReadFileText(inFile, theTag))
            return;
        outTags.push_back(theTag);
    }
    if (inFile.Read(theCount) != kErrorOK)
        return;
    std::string theCategory;
    std::string theLevel;
    for (uint32_t i = 0; i < theCount; i++) {
        if (!EEModReadFileText(inFile, theCategory) || !EEModReadFileText(inFile, theLevel))
            return;
        unsigned short theUpgrade;
        if (EEModFindUpgrade(theCategory, theLevel, theUpgrade))
            ioUpgrades.push_back(theUpgrade);
        else
            gModManager.Log("a civilization file's upgrade %s of the category \"%s\" left out: no running mod has it",
                            theLevel.c_str(), theCategory.c_str());
    }
}

long EEModReadCivilizationFile(FSFile& inFile, UWideString& outName, std::vector<unsigned short>& outUpgrades,
                               std::vector<std::string>& outTags)
{
    unsigned long theLength = 0;
    unsigned long theCount = 0;
    unsigned long theRead = 0;
    char theName[0x200];
    long theResult = inFile.Read(theLength);
    if (theResult != kErrorOK)
        return theResult;
    if (theLength >= sizeof(theName))
        return kErrorFailed;
    memset(theName, 0, sizeof(theName));
    if (theLength != 0 && inFile.Read(theName, theLength, theRead) == kErrorOK)
        outName = theName;
    else if (theLength == 0)
        outName = "";
    theResult = inFile.Read(theCount);
    for (unsigned long i = 0; i < theCount && theResult == kErrorOK; i++) {
        unsigned long theUpgrade = 0;
        theResult = inFile.Read(theUpgrade);
        if (theResult != kErrorOK)
            break;
        if (EEModIsFixedCategory(theUpgrade >> 6))
            outUpgrades.push_back((unsigned short)theUpgrade);
        else
            gModManager.Log("a civilization file's upgrade %lu left out: its category is not there, or not at the "
                            "number its file has", theUpgrade);
    }
    if (theResult == kErrorOK)
        EEModReadCivilizationFileBlock(inFile, outTags, outUpgrades);
    return theResult;
}

long EEModWriteCivilizationFileBlock(FSFile& inFile, const std::vector<std::string>& inTags,
                                     const std::vector<unsigned short>& inNamed)
{
    if (inTags.empty() && inNamed.empty())
        return kErrorOK;
    unsigned long theWritten = 0;
    long theResult = inFile.Write(kFileMark, sizeof(kFileMark), theWritten);
    if (theResult == kErrorOK)
        theResult = inFile.Write((uint32_t)inTags.size());
    for (size_t i = 0; i < inTags.size() && theResult == kErrorOK; i++)
        theResult = EEModWriteFileText(inFile, inTags[i]);
    if (theResult == kErrorOK)
        theResult = inFile.Write((uint32_t)inNamed.size());
    for (size_t i = 0; i < inNamed.size() && theResult == kErrorOK; i++) {
        std::string theCategory;
        std::string theLevel;
        EEModGetUpgradeName(inNamed[i], theCategory, theLevel);
        theResult = EEModWriteFileText(inFile, theCategory);
        if (theResult == kErrorOK)
            theResult = EEModWriteFileText(inFile, theLevel);
    }
    return theResult;
}

void EEModSplitNamedUpgrades(std::vector<unsigned short>& ioUpgrades, std::vector<unsigned short>& outNamed)
{
    outNamed.clear();
    std::string theCategory;
    std::string theLevel;
    size_t theKept = 0;
    for (size_t i = 0; i < ioUpgrades.size(); i++) {
        if (EEModGetUpgradeName(ioUpgrades[i], theCategory, theLevel))
            outNamed.push_back(ioUpgrades[i]);
        else
            ioUpgrades[theKept++] = ioUpgrades[i];
    }
    ioUpgrades.resize(theKept);
}

void EEModSetBuilderTags(const std::vector<std::string>& inTags)
{
    sBuilderTags = inTags;
}

const std::vector<std::string>& EEModGetBuilderTags()
{
    return sBuilderTags;
}

// ---- the message

// A player's made civilization's tags (kMessageCivilizationTags): the selection id every game message carries, the
// player's number, how many tags, then each as its length (one byte) and its bytes
class EEMCivilizationTags : public EEMessage {
public:
    EEMCivilizationTags(unsigned char* inData) : mIsWhole(true) { this->ImportMessage(inData); }
    EEMCivilizationTags(unsigned char inPlayer) : EEMessage(kMessageCivilizationTags, false), mPlayer(inPlayer),
                                                  mIsWhole(true)
    {
        this->mFastSelectionID = 0;
    }
    virtual void ExportMessage(unsigned char** outPayloadPointer, unsigned long& outMessageSize);
    virtual unsigned long ExportSize();
    virtual void ImportMessage(unsigned char* inPayloadPointer);
    virtual bool IsResponse(NEMessage* inMessage) { return false; }
    virtual void Execute();
    virtual char* GetMessageLabel() const { return const_cast<char*>("Civilization Tags"); }

    unsigned char mPlayer;
    std::vector<std::string> mTags;
    bool mIsWhole;                          // false: a received one read past its count or kLongestTagsMessage

    // A message with no tag: the header, the selection id, the player and the count
    static const unsigned long kEmptySize = 4 + sizeof(mFastSelectionID) + sizeof(mPlayer) + sizeof(uint32_t);
};

unsigned long EEMCivilizationTags::ExportSize()
{
    unsigned long theSize = EEMCivilizationTags::kEmptySize;
    for (size_t i = 0; i < this->mTags.size(); i++)
        theSize += 1 + (unsigned long)this->mTags[i].size();
    return theSize;
}

void EEMCivilizationTags::ExportMessage(unsigned char** outPayloadPointer, unsigned long& outMessageSize)
{
    unsigned long theMessageSize = this->ExportSize();
    *outPayloadPointer = new unsigned char[theMessageSize];
    if (*outPayloadPointer == NULL)
        return;
    unsigned long theLocation = this->ExportHeader(*outPayloadPointer);
    memcpy(*outPayloadPointer + theLocation, &this->mFastSelectionID, sizeof(this->mFastSelectionID));
    theLocation += sizeof(this->mFastSelectionID);
    memcpy(*outPayloadPointer + theLocation, &this->mPlayer, sizeof(this->mPlayer));
    theLocation += sizeof(this->mPlayer);
    uint32_t theCount = (uint32_t)this->mTags.size();
    memcpy(*outPayloadPointer + theLocation, &theCount, sizeof(theCount));
    theLocation += sizeof(theCount);
    for (size_t i = 0; i < this->mTags.size(); i++) {
        unsigned char theLength = (unsigned char)this->mTags[i].size();
        memcpy(*outPayloadPointer + theLocation, &theLength, sizeof(theLength));
        theLocation += sizeof(theLength);
        memcpy(*outPayloadPointer + theLocation, this->mTags[i].data(), theLength);
        theLocation += theLength;
    }
    ESVERIFY(theLocation == theMessageSize);
    outMessageSize = theMessageSize;
}

// (a received one is read against kLongestTagsMessage from its own start: the engine gives a message's maker its
// bytes alone)
void EEMCivilizationTags::ImportMessage(unsigned char* inPayloadPointer)
{
    ESVERIFY(inPayloadPointer != NULL);
    unsigned long theLocation = this->ImportHeader(inPayloadPointer);
    memcpy(&this->mFastSelectionID, inPayloadPointer + theLocation, sizeof(this->mFastSelectionID));
    theLocation += sizeof(this->mFastSelectionID);
    memcpy(&this->mPlayer, inPayloadPointer + theLocation, sizeof(this->mPlayer));
    theLocation += sizeof(this->mPlayer);
    uint32_t theCount = 0;
    memcpy(&theCount, inPayloadPointer + theLocation, sizeof(theCount));
    theLocation += sizeof(theCount);
    this->mTags.clear();
    this->mIsWhole = theCount <= kLongestTagsMessage - theLocation;
    for (uint32_t i = 0; this->mIsWhole && i < theCount; i++) {
        unsigned char theLength = 0;
        this->mIsWhole = theLocation + sizeof(theLength) <= kLongestTagsMessage;
        if (!this->mIsWhole)
            break;
        memcpy(&theLength, inPayloadPointer + theLocation, sizeof(theLength));
        theLocation += sizeof(theLength);
        this->mIsWhole = theLocation + theLength <= kLongestTagsMessage;
        if (!this->mIsWhole)
            break;
        this->mTags.push_back(std::string((const char*)inPayloadPointer + theLocation, theLength));
        theLocation += theLength;
    }
}

void EEMCivilizationTags::Execute()
{
    EE_SYNC_TEST(EETestSync::Unsupported, this->GetType());
    if (!this->mIsWhole) {
        gModManager.Log("a civilization tags message for player %u dropped: not whole", (unsigned)this->mPlayer);
        return;
    }
    // (sent before the civilization's request, the tags are the player's when the civilization is applied, which
    // applies their traits: EEModAnnounceCivilizationApplied. Applied here only for a civilization already applied)
    EEModSetPlayerFileTags(this->mPlayer, this->mTags);
    EEPlayer* thePlayer = EEModFindPlayer(this->mPlayer);
    if (thePlayer != NULL && thePlayer->mCivUpgradesPurchased)
        EEModApplyCivilizationTraits(thePlayer);
}

void EEModSendCivilizationTags(unsigned char inPlayer, const std::vector<std::string>& inTags)
{
    EEMCivilizationTags* theMessage = new EEMCivilizationTags(inPlayer);
    for (size_t i = 0; i < inTags.size(); i++) {
        if (inTags[i].size() > kLongestTag ||
            theMessage->ExportSize() + 1 + inTags[i].size() > kLongestTagsMessage) {
            gModManager.Log("the tag \"%s\" of player %u's civilization is not sent: too long, or too many tags",
                            inTags[i].c_str(), (unsigned)inPlayer);
            continue;
        }
        theMessage->mTags.push_back(inTags[i]);
    }
    if (gCommunications->GetIsMultiplayerSession()) {
        // (only a host of ours knows the kind 0xfc: a retail host would leave the game over it. Without them, every
        // player alike plays this civilization without its tags)
        if (EEModHostIsOurs())
            gCommunications->ProcessLocalUserInput(theMessage, kSlotNone);
        else {
            gModManager.Log("civilization tags not sent: the host is not an OpenEE64 game");
            theMessage->Dereference();
        }
    } else {
        theMessage->Execute();
        theMessage->Dereference();
    }
}

NEMessage* EEModBuildCivilizationTagsMessage(unsigned char* inMemory)
{
    return new EEMCivilizationTags(inMemory);
}
