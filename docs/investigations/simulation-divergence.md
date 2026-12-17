# Multiplayer simulation divergence

## Paired incident

On 17 December 2026 at 04:20:08 UTC, the host and client each wrote an out-of-sync dump at physics tick 519244. Both reported 3585 processed inputs, one queued server message and no physics steps remaining. Their RNG seeds differed. The host had 1361466822 and the client had 367538856. Advancing the client's generator six times reaches the host value. This identifies a six-draw separation at that tick. It does not locate the first difference or prove that random draws themselves are the root cause.

The host dump had 1286 unit records. The client and host agreed on the compared IDs, owner, type, tile and hit points for those records. Both had matching tick and seed pairs at saved ticks 375064 and 450034. The divergence therefore occurred after the later matched checkpoint and no later than tick 519244, a 69,210-tick window. The game reported host timeouts to the client, while host TCP connections were still established. A two-peer mismatch can remove a client without identifying which peer first went wrong.

After restoring the saved match, the host wrote another dump at tick 472222 with seed 69886224 and 157 processed inputs. The client was still completing earlier steps and had not written a matching dump at that moment. A separate client dump at tick 1409795 had seed 869162470 and 8317 inputs, with no paired host comparison. Keep these incidents distinct. The host's second dump was only 22,188 ticks after checkpoint 450034. Both peers later wrote dumps in the same second as the carrier crash at tick 2144052 with the same reported RNG seed 310040817. Their other state has not been compared. The relationship to the crash is unproved.

The existing overall dump checksum was zero and cannot be used as evidence that complete simulation state matched. The compared unit fields cover only part of that state. See the main physics input and checksum paths in [`EEPhysics.cpp`](../../src/Empire%20Earth/Physics%20Thread/EEPhysics.cpp) and the host response path in [`NESynchronousServer.cpp`](../../src/Low-Level%20Engine/Network%20Engine/NESynchronousServer.cpp).

## Diagnostic experiment

The [runtime trace branch](https://github.com/taylorjdawson/OpenEE64/tree/experimental/aoc-runtime-trace) adds an opt-in bounded binary trace and an offline comparator. It records tick, RNG seed and draw count, ordered input digest, existing checksum samples, network transitions and selected unit-list events. [Its operating notes](https://github.com/taylorjdawson/OpenEE64/blob/experimental/aoc-runtime-trace/docs/RUNTIME_TRACE.md) describe file creation, privacy and gaps. Offline tests passed normal, address/undefined behavior sanitizer and thread sanitizer runs. Touched C++ units passed macOS syntax checks. Full game integration, native AoC coverage, timing impact and a paired run remain unverified.

For the next experiment, load the same **host** checkpoint copy on both peers in the original player slots. Begin bounded capture before simulation resumes. Compare the first tick with different input digest, RNG seed, draw count or checksum. If a capture dropped summary events, mark the comparison incomplete. Add stable RNG call-site identifiers and state hashes only as needed to narrow that first difference. Keep the original game's checksum enforcement active and avoid reseeding either peer.

A fix is ready only when a reproduced first divergence is explained by a specific state transition, the correction preserves deterministic input and RNG behavior, and both peers continue together through the previous failure window, save and reload.
