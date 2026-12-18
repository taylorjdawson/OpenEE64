// TEST ONLY. Opt in before process start. Never evaluate probe arguments in a normal run.
#ifndef EE_EETESTSYNC_H
#define EE_EETESTSYNC_H

#include <stdlib.h>
#include <string.h>

namespace EETestSync {
inline bool Enabled()
{
    static const bool enabled = getenv("EE_TEST_SYNC_OBSERVE") &&
        !strcmp(getenv("EE_TEST_SYNC_OBSERVE"), "1") && getenv("EE_TEST_SYNC_INTERVAL");
    return enabled;
}

enum Event { Seed, Generated, World, Turn, Dispatch, Applied, Returned, Unsupported, Frame };
void Observe(Event event, unsigned long a = 0, unsigned long b = 0, unsigned long c = 0,
             const void* message = NULL);
}
#define EE_SYNC_TEST(...) do { if (EETestSync::Enabled()) EETestSync::Observe(__VA_ARGS__); } while (0)

#endif
