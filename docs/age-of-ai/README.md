# Age of AI on Apple Silicon

[Current tasks and results](STATUS.md) · [Reproduction guide](CHECKS.md) · [AoC incidents](../investigations/README.md)

The goal is a fresh Art of Conquest (AoC) skirmish with Age of AI on two
Apple Silicon Macs over LAN. Keep classic AI as the default. Install the
candidate separately and keep existing games on Stability 1.0.6. Treat
old saves as classic AI until migration has its own evidence.

For single-Mac multiplayer testing see [the local pair](STATUS.md#single-mac-multiplayer).
Keep this development build separate from the single-player pins and the
two-Mac LAN results.

## What belongs in this fork

- **OpenEE64 fork** — engine fixes, a manifest pinning the AI source and
  patch revisions, optional build target, test fixtures, compatibility
  checks and documentation. Keep development on fork branches. Upstream
  changes and public releases are separate decisions.
- **[Age of AI fork](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI)** — native adapters, generator, mod behavior, configuration and tests.
  Follow the [paired checkout guide](PAIRING.md) and [source manifest](pair.json).
  Preserve the original [Grille base](https://github.com/Grille/Empire-Earth-Age-of-AI/tree/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69)
  for comparisons. Classic builds work offline without the AI checkout.
- **Local machines** — each player supplies the game and converted data.
  Keep private test packages, saves, profiles, logs and raw evidence local.
  For any module distribution, review the pinned [GPLv3 and OpenEE64 exception](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/LICENSE-EXCEPTION)
  against the actual revision. Preserve notices and provide corresponding
  mod source, patches and build scripts to recipients. Review engine terms
  separately before public distribution.

## Proposed milestones

Version labels are planning aids. Record actual revisions in [STATUS.md](STATUS.md).
The [native integration notes](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/docs/openee64.md)
describe Windows testing and Linux compilation. macOS and simultaneous AoC
operation are open questions. The retail DLL's multiplayer setting cannot
establish compatibility for the native module.

### A0 · Recover Stability 1.0.6

Start from `baa2a92a58eedec93d07980ca8daf3d4d97ef619` in a clean checkout.
Preserve save layout 250, the existing mod ID, LAN suffix `v1.06`, minimap
bounds checks and the two crash fixes. Exclude separate networking experiments.
[Reproduce the patched build](CHECKS.md) and review the source and tests
against the recorded patch set. Record the fork revision and fixture outcomes.

- AI paratroopers with an empty airport queue use the current goal. Test
  unloading at a free tile, moving to a blocked destination, human rally
  targets, missing passengers and missing attack targets.
- The active AoC renderer prepares all 13 space cliff textures on the
  graphics thread. Verify complete binding before draw, cleanup on partial
  failure and ordinary ground fallback. Check the resulting shoreline visually.

### A1 · Upgrade the classic control ([1.0.7 test record](BUILD_107.md))

The mod's [minimum engine revision](https://github.com/Empire-Unearthed/OpenEE64/commit/2c0c792f26aa85ffca9c3c5a49cc3568796e946c)
adds join synchronization. Evaluate [9a60716](https://github.com/Empire-Unearthed/OpenEE64/commit/9a60716f21e50d35fa4853d861a6694c535b6311),
which includes [new override points](https://github.com/Empire-Unearthed/OpenEE64/commit/3ff7a650c7ea2e0be12fb982f49e2dec31685de0)
and [mod state and events](https://github.com/Empire-Unearthed/OpenEE64/commit/0d69ba686c4dfc8c4879f0d956be905a3857d214).
Pin and rebuild the host and AoC together. On both revisions the save and
stability patches passed dry runs. A new override declaration disrupted the
minimap patch context. A two-line context check succeeded. Regenerate and
review the patch against the selected source. Verify bounds through every
`RTSMiniMap::Ping` path with overrides active and inactive.

Run the A0 regressions and compare classic AI on land and space maps, new
saves, reloads and LAN. Explain upgraded-engine differences before attributing
any change to the AI. In the earlier [paired incident](../investigations/simulation-divergence.md)
the saved tick and RNG seed matched at 450034. RNG states differed by six
draws at 519244. The first divergent tick and cause remain unknown. On a
compatible control replay a copy of the same host checkpoint with the
original slots if available. Record missing private inputs explicitly.

### A2 · Build the optional module (proposed 1.1.0 alpha)

The [fork generator](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/scripts/build/gen_openee64.py)
now reads arm64 exports and marks from the selected engine. The matched
pair passes strict validation and links. See [current evidence](PAIRING.md#results-and-next-work)
and [#7](https://github.com/taylorjdawson/OpenEE64/issues/7). Regenerate from
source and retest both checkouts when the interface changes.

The local package includes settings and personalities. Two fresh
single-player openings verified takeover and early economic activity.
The classic control ran separately. Verify clean shutdown and longer play. Keep optional chat models and concurrent rendering disabled. Give
experimental matches a distinct LAN identity before paired tests.

### A3 · Prove AoC behavior (proposed beta)

The [startup path](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/dll/eeaimod.c#L1194)
selects the base game. Detect the active expansion and verify tables, powers,
aircraft, transports, space rules and override order. Audit zero-return
stubs and [unfinished attack-group launch](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/dll/ai/attack.c#L756).
Observe gathering, epoch advances, attacks, recovery and continued decisions
after loading. Instrument fallback calls so an idle AI cannot pass the test.

### A4 · Keep peers synchronized

1. **At join** compare engine, AoC and AI revisions, simulation data,
   module order, rules and effective settings after difficulty overrides.
   [Host personality transfer](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/docs/openee64.md#the-same-game-on-every-pc)
   leaves some AoC, list and difficulty options local. Compare the resolved
   personality set after transfer. Enforce [compatibility](../../include/ee/EEModJoin.h)
   on every start and rejoin path with an actionable mismatch message.
   Allow cosmetic differences.
2. **During play** keep decisions on the simulation thread with stable
   iteration order, unit IDs, deterministic math and seeded randomness.
   Capture a bounded history of inputs, RNG states and draw counts, engine
   checksums and a canonical AI digest per tick. Include pending orders,
   plans, remembered threats and script state. Exclude addresses, padding,
   presentation and wall time. Compare the earliest difference. Preserve
   out-of-sync detection and never reseed peers to conceal a mismatch.
3. **Across saves** version the AI state. The [saved byte stream](../../include/ee/EEModSavedState.h)
   falls outside the automatic simulation checksum. Use [synchronized properties](../../include/ee/EEModProperties.h)
   for small fields and explicitly compare the canonical AI digest across
   peers and after restore. Reject unknown state versions with a clear error.

### A5 · Proposed release criteria (1.1.0 candidate)

Record a single candidate manifest and link actual results for each gate.
Rerun affected checks when a dependency or simulation behavior changes.

| Gate | Evidence required |
|---|---|
| Classic control | A0 and A1 pass with the AI disabled. Older classic saves still work. A requested but missing module produces a visible error. |
| Repeatability | At least 100 automated seeded matches with repeat runs across land, naval and space, 2/4/6 AI players and all 15 epochs where applicable. Vary camera, frame rate and player slot. Compare equivalent input streams and observe combat, carrier boarding and paratroopers. Zero simulation stub hits. |
| Lobby | Exercise `EE_TEST_MOD_SYNC_LOOPBACK`, differing local personalities and settings, stale and missing modules, mixed versions, rehosting and a second match in the same process. Confirm both successful synchronization and intentional refusals on real peers. |
| Persistence | Save mid-battle on each peer, confirm both files exist, quit both apps and reload a copy of the host save in the original slots. Compare restored state immediately and subsequent ticks with uninterrupted play under the same inputs. Test unsupported versions. |
| Endurance | At least three independent two-Mac matches covering the three map classes and swapping hosts. Include a four-hour real-time session and a run beyond tick 519244. Compare command latency and simulation time to the control. Zero unexplained state differences, stalls, crashes or lost saves. |

**Planning estimate.** Roughly 4–10 engineering weeks with one engineer,
the private inputs and two Macs. Allow about half a day for source recovery,
3–7 working days each for the control upgrade and Mac prototype, 1–3 weeks
for AoC behavior and 2–5 weeks for synchronization and paired validation.
Tasks can overlap. Re-estimate after the symbol inventory, first working
AoC skirmish and investigation of the earlier divergence.
