# A4 · Two-Mac compatibility and replay protocol

[Test design #3](https://github.com/taylorjdawson/OpenEE64/issues/3) · [Local diagnostics and offline results](DIAGNOSTICS.md) · [Handoff](STATUS.md)

**Open question.** In the [classic AoC incident](../investigations/simulation-divergence.md),
the last matching saved tick and seed were at 450034. The two RNG states at
519244 were six draws apart. Neither fact identifies the first different
decision. The zero dump checksum cannot certify equal worlds. Keep that
investigation separate from Age of AI.

This is a proposed test contract. Only the offline checks in the diagnostics
report have run for A4. No paired result, compatibility guarantee or release
decision follows from them.

## Choose the control first

| Track | Requires | What to compare |
|---|---|---|
| C0 | A0, recovered Stability 1.0.6, private inputs | Preserve the existing classic reference, LAN identity and saves. Run the [short comparison](CHECKS.md) separately. |
| C1 | A1, rebuilt host and native AoC, classic AI | Run the cases below without Age of AI. Check C0 regressions and explain engine or data changes before testing the mod. |
| M | A3, verified AoC plus active Age of AI on that engine | Repeat against the same M manifest. Require real AI activity, zero simulation stub hits and the AI checks below. |

Paired cases require two Apple Silicon Macs with authorized installations,
matching converted data and disposable profiles. Use only the selected pair of builds. A deliberate refusal test is
the sole mixed pairing. Compare peers and repeats **within** each track.
Between tracks compare coverage, intended behavior and cost. Do not expect
classic and modded AI to produce identical orders.

Before qualifying M, verify the loaded overrides on each Mac. The
[native AoC module](../../src/Art%20of%20Conquest/Mod/EEAoCCivPowers.cpp)
uses the host tick for its player handler. The [host](../../src/Empire%20Earth/Physics%20Thread/EEPhysics.cpp)
announces `tick_end` after the world flush. Verify one AI safe point per
completed gameplay step, in the same order, including after reload. Count
actual calls to RNG, command, persistence and decision hooks on the active
paths. A registered handler or two idle peers cannot pass.

## Join and start

[EEModJoin](../../include/ee/EEModJoin.h) checks the original identity and,
for marked lobby joins, simulation mod IDs, versions, startup settings and
registrations in load order. An unmarked request can represent retail and a
direct server join skips the lobby mod check. The host sends non-startup
settings and [synced files](../../include/ee/EEModSync.h) later. A transfer
digest allows reuse of local bytes. It cannot prove what the AI loaded.

For M, use a distinct LAN identity. Keep the existing checks. Require a
versioned agreement before advancing simulation, including direct entry,
rejoin, retry and saved-game starts. Refuse an unsupported path before play.
After the host package is sealed, personalities mounted and parsed, difficulty
applied and slots finalized, each peer independently builds the manifest.
Compare section digests and the whole manifest on **both** peers.

| Section | Values that must agree |
|---|---|
| Build | Protocol and digest schemas, engine revision and simulation build fingerprint, architecture/math options, AoC ID/revision/patches/layout, AI mode, module IDs, versions, source and patch pins, loaded code fingerprints excluding local signing, registration and override order including the winning handlers |
| World | Edition, converted simulation tables and scripts by content, map generator, script and size, seed, rules, resources, victory, epochs, speed and physics rate, autosave policy, slot order, controllers, teams, civilizations, bonuses and AI difficulty |
| Effective AI | Typed defaults plus applied startup and host values, effective per-slot overrides, AoC options, flag lists, difficulty sections, enabled fixes, AI scripts, RNG algorithm and seed policy |
| Personalities | Complete host set actually mounted, sorted by relative path bytes with length and content hash, parsed IDs, resolved slot assignments and fallback status. Check omitted files and stale caches. |
| Resume | Fresh or load, save layout, required mod IDs and state schema, agreed host checkpoint identity and saved simulation manifest. Compare actual restored state separately. |

The [pinned AI settings](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/docs/openee64.md#settings)
make the page keys startup values. Local `ai_easy`, `ai_hard`, word lists
and AoC keys can still change the result. Exclude only proven cosmetic
settings, such as volume or camera, and local paths, names and signatures.
Invalidate readiness on any change. Recompute on every match. Never silently
fall back to classic when M was requested.

### Case matrix

Change one item at a time from a known matching pair. For every rejection
require zero gameplay steps, a visible reason naming the category and remedy
(e.g. match the AI patch or restart with matching startup settings), and a
successful retry after correction. Record the rejecting phase on each side.

| ID | Exercise | Expected result |
|---|---|---|
| J0 · A1 then M | In a disposable game set `EE_TEST_MOD_SYNC_LOOPBACK=1` for that process only. Check `TEST mod sync loopback: passed` and file/setting counts. | Simulated lossy transfer reconstructs the package. Require populated personalities for M. Repeat all actual LAN cases without the fixture. |
| J1 · C1, M | Join a matching host. In M vary only client personality files, then a transferable non-startup setting if present. | Both use the host set and values. Local preferences and files remain intact after leaving. |
| J2 · M | Missing or disabled AI on either side, classic peer, stale module, same label with changed patch, reversed simulation order, mismatched engine, AoC, data or startup value. | Refuse each. Classic with AI absent on both sides still starts separately. |
| J3 · M | Select Easy, then Hard. Vary one effective local difficulty override, list or AoC option. Separately omit a required host personality, interrupt transfer or change a slot after ready. | Refuse unresolved differences or incomplete sets. Changed slots require new agreement. |
| J4 · C1, M | Vary camera, frame cap and audio only. Try direct entry and rejoin with and without agreement. | Cosmetics allow play and preserve state. Unsupported routes and missing M agreement refuse. |
| J5 · C1, M | Leave after a refused start, retry, close the room, immediately rehost, then play a second match without quitting. Change the host personality set in M. Repeat with B hosting. | Fresh room and server, no stale readiness, settings, files, queued orders or AI memory. Both see the new set. |

Distinguish discovery, join, transfer, readiness, server start and first
physics step. Check a delayed response and departure in a separate disposable
run. Record timeout, cleanup and recovery without counting the interrupted
game as a replay. See [network lifecycle](../investigations/network-lifecycle.md).

## Canonical AI comparison (proposed v1)

On the simulation thread, sample after all decision handlers and their
queued work for the step are accounted for, before the next input batch.
Label by completed physics tick (PT) and phase. At a save also sample the
actual serialization boundary. At load sample after pointer repair, resets
and mod readers, before any new input, draw or decision. Keep the same
logical state encoding across all three phases.

1. Freeze a field registry for the pinned AI. Include per-slot personality,
   goals, priorities, budgets, production, armies and membership, target IDs,
   remembered threats, plans, pending decisions and orders with arguments,
   queue position, tie breakers, cooldowns and due simulation ticks. Include
   script variables, waits, triggers, dictionaries, next IDs and every AI RNG
   stream's state. Include anything persisted or able to affect a future
   decision. Inventory omitted caches and prove deterministic rebuild.
2. Encode by ascending numeric field tag. Use little-endian u32 tags, counts,
   byte lengths and IDs, u64 ticks, fixed-width signed integers in two's
   complement, byte booleans and explicit presence bytes. Preserve declared
   finite IEEE float bits and exact script text bytes in the pinned encoding.
   Write each record as field count followed by (tag, byte length, payload)
   tuples. Prefix lists with element count and each element with byte length.
   Use 0 for absent or false and 1 for present or true. Never truncate IDs.
   Use slot and stable entity IDs, including generation where reused. Sort
   unordered collections by canonical key bytes. Preserve execution order in
   queues, lists and any iteration that influences decisions. Reject duplicate
   keys, unknown fields, unresolved references and unsupported values.
3. Hash the bytes with SHA-256, prefixed by the fixed ASCII domain
   `OpenEE64/A4/AI/v1`. Compare PT, phase and manifest separately. Keep
   per-slot and per-section hashes for localization. Use distinct domains for
   manifest sections and commands with the same framing. Never hash raw
   structs, pointers, padding, display state, clocks or profiler counters.
4. Cross-check [properties](../../include/ee/EEModProperties.h) and decoded
   [module state](../../include/ee/EEModSavedState.h). The engine counts the
   former in sync checks. The latter is opaque, keyed by mod ID and outside
   that checksum. Version the module payload and bind it to the simulation
   configuration. Require all expected blocks, lengths and versions with zero
   skipped blocks. Compare decoded persistent fields with the live projection
   at save and the full restored digest with the uninterrupted state. Sample
   both sides of serialization to detect save-induced mutations. Do not
   call a mutating save writer as a tick probe.

Before relying on this digest, require identical bytes across address,
allocation and unordered insertion changes and a save round trip. Mutate one
pending order, meaningful queue order, remembered target, script wait and RNG
state separately. Each must change the corresponding digest even when the
engine checksum stays equal. Publish synthetic golden vectors with the
implementation. An incomplete field inventory blocks a full-state claim.

## Paired run sheet

1. **F · Fresh.** Start on physical LAN with A hosting. One process per Mac,
   separate writable data, profile, saves and output for every trial. Keep
   the playable install untouched. Use AoC, NeoEE off, seed 106, Continental,
   two humans in slots 1–2 allied against two allied AI in 3–4, Medium
   difficulty, default lobby speed, fixed 20 PT/s. Freeze remaining defaults,
   civilizations, personalities, map size, autosave schedule and team choices
   in the manifest. Verify actual seed and rate. If the lobby cannot pin
   them, preserve the resolved values and use the same host checkpoint for
   repeats. Record seeded fresh replay as blocked. In a separate controlled
   fresh-game fixture, [`EE_TEST_SEED=106`](../../src/Empire%20Earth/Communications/EEMessage.cpp)
   on both processes can pin the start seed. Verify the active path first.
   Never apply it during restore or change a running generator. Repeat
   separately on Planets Small and a pinned naval map.
2. **F · Play.** Join through the LAN list. Confirm agreement, loading and
   first PT on both sides. Give each human a gather, build, move and attack
   order. Verify execution, AI gathering, advancement, attack and recovery.
   Exercise boarding, launches, paratroopers and missiles where supported.
   Record the applied command schedule privately by PT, phase, slot and
   ordinal. Keep native out-of-sync (OOS) enforcement on.
3. **S · Save and continue.** During combat with pending AI work, request
   a new named save. Verify completion and a fresh, nonempty, structurally
   valid file on **each** Mac. Record actual saved PT S, layout, RNG, AI
   digest and save result on each. Repeat with the other requester and an
   autosave as separate cases. Preserve originals. On the same live pair
   continue without reloading through at least S + 6000 PT. This is the
   uninterrupted branch U, including the same save event. Use no new human
   commands in that interval for the first trial. Require continuing combat
   and decisions. A premature game end needs a new checkpoint.
4. **R · Joint reload.** Quit both apps. Privately verify identical copies of
   the **host** checkpoint by size and SHA-256 on both Macs. Rehost via LAN,
   same roles, original slots and simulation settings. Only the resume
   section should change. Never substitute separate local
   saves or a single-player load. Check restored PT, RNG, AI, orders and world
   immediately. Advance to the same endpoint with the same external inputs.
   Compare both peers within U, both within R, then each R to its U.
   Require equal semantic state and decision outputs at every corresponding
   boundary. Compare network checksums within each live pair. Across restart,
   communications ticks (CT), input counters and batching can reset. Use a
   reviewed PT-aligned world digest excluding transport bookkeeping for U/R.
   Cover ordered units, ownership, positions, health, goals, player resources,
   timers, effects, map and pending simulation work with the same canonical
   encoding. Without it, report limited coverage. Verify new human orders,
   another named save and a second joint reload.
5. **R+ · Repeat.** Repeat with a deterministic schedule of post-save orders
   applied at identical PTs. Require the same normalized external command
   arguments and order. Manual clicks alone cannot establish this. If no
   paired input driver exists, keep this case blocked. Repeat F/S/R with B
   hosting a *new* game, preserving that game's slots on reload. Test a
   same-process reload separately for stale state. Record any authorized
   overlay trial separately from physical LAN.
6. **N · Negative saves.** Use synthetic loader fixtures or disposable copies.
   Keep supported old classic saves on their matching classic path. Reject M
   with absent, incompatible, truncated, oversized or unknown AI state,
   changed required settings or modules, or mismatched checkpoint copies.
   Reject a modded save as classic. Require a clear error before simulation,
   unchanged originals and a clean subsequent valid load. Quarantine
   [mixed-layout files](../investigations/saves-and-loading.md) for offline
   checks. Never infer compatibility by changing a header.
7. **I · Historical control.** Only with the private matching host checkpoint,
   original slots and verified compatible classic build, replay from 450034
   through and beyond 519244. Preserve coverage from before resume. If the
   original inputs are unavailable, label this a new continuation. Do not
   attribute a historical cause from a new run or combine unpaired dumps.

## Verdict and minimum report

For each ID and variant, record the following after manual redaction.

- Case, track, public engine/AoC/AI and patch pins, test revision, synthetic
  seed or private scenario alias, map class, rule preset, PT rate, AI count,
  A/B roles and slot numbers, network class, repeat and capture mode.
- Expected and observed stage on each peer, agreement by section, refusal
  category and retry, activity and fallback counts, save requester, file
  verification on each side, layout/state versions and restored boundary.
- Planned and actual PT ranges, common counts, CT coverage, gaps, loss,
  first differing field and phase or last confirmed match, latency summary,
  OOS, timeout, stall, crash or exit, verdict and next check.

**Pass** only the named case with all expected observations and complete
required coverage. Unexpected acceptance, silent fallback, state differences,
lost saves, OOS, crashes or stalls fail the affected case. Report missing
dependencies as blocked and missing evidence as inconclusive. Follow the
[comparison rules](DIAGNOSTICS.md#finding-the-first-difference) even if a
comparator exits zero. The [A5 repeatability and endurance matrix](README.md)
remains a separate gate on a single candidate.
