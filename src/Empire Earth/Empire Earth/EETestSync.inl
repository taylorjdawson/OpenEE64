// TEST ONLY. Included once by EETestFixture.cpp. A single fresh local opening, with no replay,
// saves, immediate selections or unclassified inputs. No borrowed pointers survive dispatch.
#include <mutex>

namespace EETestSync {
namespace {
constexpr size_t kLimit = 4 * 1024 * 1024;
struct Capture {
    bool started = false, ready = false, done = false, connected = false, applied = false;
    unsigned long seed = 0, generator = 0, attempts = 0, next = 0, remaining = 0, pending = 0, rate = 0;
    unsigned long kind = 0;
    float speed = 0;
    const void* dispatch = NULL;
    std::string path, bytes;

    void Reject(unsigned long reason)
    {
        done = true;
        dispatch = NULL;
        fprintf(stderr, "TEST sync observer rejected %lu\n", reason);
    }

    bool Begin()
    {
        const char* log = getenv("EE_TEST_SYNC");
        if (!log || !*log || getenv("EE_TEST_REPLAY") || getenv("EE_TEST_SAVE_AT_PT"))
            return false;
        path = log;
        FILE* file = fopen((path + ".prepared").c_str(), "rb");
        if (!file)
            return false;
        char token[74] = {};
        size_t n = fread(token, 1, sizeof(token), file);
        bool ok = !ferror(file) && n == 73 && !memcmp(token, "fixed-v2 ", 9) &&
            strspn(token + 9, "0123456789abcdef") == 64;
        if (fclose(file) || !ok)
            return false;
        bytes = std::string("classic-execution-v1 ") + token + "\n";
        return true;
    }

    bool Snapshot()
    {
        if (!gCommunications || !gCommunications->IsServer() || gCommunications->GetIsMultiplayerSession() ||
            !gWorld.mMap || gWorld.mCurrentPlayer != 1 || gModManager.GetActiveCount() != 1)
            return false;
        const auto& mod = gModManager.GetActive(0);
        if (!mod.mIsSimulation || mod.mID != "unearthed.aoc" || mod.mNative != "aoc" ||
            !mod.mSync.empty() || !mod.mOptions.empty() || !mod.mLayers.empty())
            return false;
        const auto& o = gWorld.mGameOptions;
        unsigned long index = 0;
        if (o.mLoadType || o.mIsMultiplayer || o.mIsScenarioGame || o.mCheatCodes ||
            EERMFindGenerator(o.mMapType, index) || index != generator)
            return false;
        const char* map = (const char*)EERMGetGeneratorDisplayName(index);
        if (!map || (strcmp(map, "Continental") && strcmp(map, "Planets Small")))
            return false;
        unsigned long players = gWorld.GetNumPlayers();
        if (players < 3 || players > 9)
            return false;
        bytes += "world " + std::to_string((int32_t)seed) + " " + std::to_string(players - 2) + " " + map + "\n";
        speed = gWorld.GetGameSpeed();
        uint32_t bits;
        memcpy(&bits, &speed, sizeof(bits));
        bytes += "rules";
        const long fields[] = {gWorld.mMap->GetSize(), o.GetMapSize(), o.GetEpochStart(), o.GetEpochEnd(),
            o.GetGameSpeed(), (long)bits, o.GetVariant(), o.GetResources(), o.GetUnitLimit(),
            (long)gWorld.mNumberOfWondersToWin, o.GetDifficulty(), gWorld.mVictoryEnabled, gWorld.mTeamsLocked,
            o.GetLockSpeed(), o.GetRevealMap(), gWorld.mCheatsEnabled, o.GetRecordGames(), o.GetAllowCustomCivs(),
            o.GetB407(), gWorld.mUsingCarbon, gWorld.mUnitImprovementsAllowed};
        for (long value : fields)
            bytes += " " + std::to_string(value);
        bytes += "\n";
        for (unsigned long i = 0; i < 16; ++i) {
            const auto& slot = o.mPlayers[i];
            if (i >= players - 1) {
                if (slot.mType < 3)
                    return false;
                continue;
            }
            auto* player = gWorld.GetPlayer(i + 1);
            if (!player || player->mObserverMode || player->IsHuman() != (i == 0) ||
                slot.mType != (i == 0 ? 1u : 0u) || (i == 0 && player->GetSlot() != kSlotServer))
                return false;
            bytes += "slot " + std::to_string(i) + " " + std::to_string(slot.mType) + " " +
                std::to_string(slot.mTeam) + " " + std::to_string(slot.mColor) + " " +
                std::to_string(player->mMaxStartingCitizens) + "\n";
        }
        // Compare the actual active slots in host table order. Never serialize function addresses.
        unsigned long active = 0;
        for (unsigned long i = 0; i < gEEModOverridableCount; ++i) {
            const auto& entry = gEEModOverridables[i];
            if (!entry.mSlot || !*entry.mSlot || !entry.mBase || !entry.mName)
                return false;
            if (*entry.mSlot != entry.mBase) {
                bytes += "override " + std::to_string(entry.mKind) + " " + entry.mName + "\n";
                if (bytes.size() > kLimit || ++active > 4096)
                    return false;
            }
        }
        return active > 0;
    }

    bool Finish()
    {
        FILE* file = fopen((path + ".execution").c_str(), "wbx");
        if (!file)
            return false;
        bool ok = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size() && !ferror(file);
        return !fclose(file) && ok;
    }

    void Record(Event event, unsigned long a, unsigned long b, unsigned long c, const void* message)
    {
        if (done || (!started && event == Unsupported))
            return;
        if (event == Seed) {
            if (started || a != b || c != 1 || !Begin())
                return Reject(event);
            started = true;
            seed = a;
            return;
        }
        if (!started || bytes.size() > kLimit)
            return Reject(event);
        if (event == Generated) {
            if (ready || connected || ++attempts > 11 || (attempts == 1 ? b != seed : a != generator))
                return Reject(event);
            generator = a;
            connected = c;
            bytes += "map " + std::to_string(a) + " " + std::to_string(b) + " " + std::to_string(c) + "\n";
            return;
        }
        if (event == World) {
            if (ready || !connected || a != seed || b || c || !Snapshot())
                return Reject(event);
            ready = true;
            return;
        }
        if (event == Unsupported)
            return Reject(a);
        if (!ready)
            return Reject(event);
        switch (event) {
        case Turn:
            if (dispatch || pending || remaining || !a || (rate && rate != a) || b > 254 || c > 4096)
                return Reject(event);
            rate = a;
            remaining = b;
            pending = c;
            bytes += "turn " + std::to_string(rate) + " " + std::to_string(b) + " " + std::to_string(c) + "\n";
            break;
        case Dispatch:
            if (!pending || dispatch || !message || b != kSlotServer ||
                (a != kMessageEnterShiftMode && a != kMessageExitShiftMode))
                return Reject(a);
            dispatch = message;
            kind = a;
            applied = false;
            break;
        case Applied:
            if (!dispatch || dispatch != message || applied || a != kind || b != kSlotServer ||
                c != (kind == kMessageEnterShiftMode))
                return Reject(event);
            applied = true;
            break;
        case Returned:
            if (!dispatch || dispatch != message || !applied)
                return Reject(event);
            dispatch = NULL;
            --pending;
            bytes += kind == kMessageEnterShiftMode ? "shift 1\n" : "shift 0\n";
            break;
        case Frame:
            if (dispatch || pending || !remaining || a != next || b != remaining ||
                gWorld.GetGameSpeed() != speed || gWorld.mCurrentPlayer != 1)
                return Reject(event);
            bytes += "pt " + std::to_string(next++) + "\n";
            --remaining;
            if (c) {
                done = true;
                if (bytes.size() > kLimit || !Finish())
                    return Reject(event);
                fputs("TEST sync observer complete\n", stderr);
            }
            break;
        default:
            Reject(event);
        }
    }
};
} // namespace

void Observe(Event event, unsigned long a, unsigned long b, unsigned long c, const void* message)
{
    static std::mutex lock;
    static Capture capture;
    std::lock_guard<std::mutex> guard(lock);
    capture.Record(event, a, b, c, message);
}
} // namespace EETestSync
