# Two multiplayer peers on one Apple Silicon Mac

[Issue #8](https://github.com/taylorjdawson/OpenEE64/issues/8) · [Current status](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/STATUS.md)

Use this test to exercise a real direct connection, two human slots, computer
opponents and early simulation agreement. Both human slots are scripted through
the opening and then idle. Test real discovery, network timing and a coordinated
save and reload separately on two Macs. Keep the playable install unchanged.

## Build a private test package

Use this engine checkout (`codex/mp-local`) in place of the single-player
engine in the [paired build](https://github.com/taylorjdawson/OpenEE64/blob/f1512fe9cf34a6d32bc3cb49579586d66c1c02e4/docs/age-of-ai/PAIRING.md).
Keep the [AI revision](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2)
and inventory reference fixed. Rebuild native modules against this host.
Use the Python interpreter from the build environment as PY.

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 5 --incremental
"$PY" -IB tests/mods/ai_entries.py
```

Use a fresh copy of the generated app, with its signed AoC module and
the converted game files from your own installation. Include Data, Language,
Strings, both WON configuration files, and the AoC Config, Data, Strings and
data.lua under Contents/Resources and Mods/Art of Conquest as appropriate.
For the AI test include the freshly built Mods/Age of AI folder. Keep user
files and writable directories such as Users and Saved Games out of the app.
Exclude conversion logs (including Data/Db/converteroutput.log and
Data/Db/converterverification.log) before signing. The stager filters logs
from its copies, so sealing them in the input invalidates copy signatures.
Sign native modules before signing the app. Verify with `codesign --verify
--strict` and the AI checkout's `tests/macos_bundle.py --game "$GAME" --app "$APP"`.
The executable must contain the loopback marker. The marker and signatures
are preflight checks. Use a trusted fresh build from the selected sources.

## Checks without starting Empire Earth

```sh
"$PY" -IB tests/mp_stage.py
"$PY" -IB tests/mp_compare_test.py
"$PY" -IB tests/mp_session.py
"$PY" -IB tests/platform/mp_loopback.py
"$PY" -IB tools/harness/mac_mp.py --app "$APP" --out "$RUN/stage" --ai --stage-only
```

Set RUN to a short private path outside the app and Git. Each output directory
must be new. The session tests use two scripted stand-ins and the socket test
uses real TCP and UDP on loopback. STAGED only verifies package preparation.

## One reserved run on an idle Mac

Reserve the machine on [#5](https://github.com/taylorjdawson/OpenEE64/issues/5).
Close regular games first. The harness refuses a running game, an existing
pair reservation or occupied ports. Do not open another game during the run.
Start with classic AoC, then use a fresh output for Age of AI.

```sh
"$PY" -IB tools/harness/mac_mp.py --app "$APP" --out "$RUN/classic" --ticks 400 &&
"$PY" -IB tools/harness/mac_mp.py --app "$APP" --out "$RUN/ai" --ai --ticks 400 --port 43100
```

Use distinct, non-overlapping blocks for consecutive runs. A port can
remain unavailable after the previous pair has exited. If preflight reports
`loopback-port-unavailable`, keep the failed output, confirm the machine
is idle, and retry with a fresh directory and a different block. Keep the
port checks enabled. To repeat the AI test for longer, use a new output
with `--ai --ticks 1600 --port 43200`.

The coordinator stages two verified app copies, separate writable game data,
homes, temporary directories, working directories and windowed profiles.
Defaults are seed 106, two computers and 20 physics ticks per second.
Use `--computers 1..6`, `--seed`, `--ticks`, `--timeout` (phase or stall),
`--duration` (play deadline) and `--port` to change the trial. Use at least
200 ticks with AI. Interrupt with Ctrl-C. Cleanup stops only the two owned
children. Check for an idle machine and release the reservation after testing.

With the UI fixture, role and base port enabled, the test transport maps
logical services to 127.0.0.1. The host gets offsets 0–15 and the client
16–31, eight fixed and eight dynamic per protocol. Base defaults to 43000
and must be in 40000–49000. Socket preflight briefly binds and releases
the range. A competing bind can still fail the run. Direct IP skips the
WON lobby and the main menu Multiplayer button. The Age of AI menu
guard remains enabled by default. This test does not enable player-facing
multiplayer. The fixture uses the game's slot assignment, ready messages,
start checks, mod transfer and world creation. Production ports and
adapter discovery remain available to ordinary builds and sessions.

## Reading a trial

Watch `progress.json` and `samples.jsonl`. Read `summary.json` after teardown.
Preflight failures before output creation go to the terminal. A timeout at
hosting, joined, ready or loading means the corresponding lobby or game
evidence never arrived. Inspect each peer's out/ui/ui-state.txt, out/game.log
and data/Mods/mods.log locally. Do not upload logs, samples, settings, paths,
saves, player data, binaries or bundles. Share aggregate results only.

**Check shutdown separately.** The driver at `4bb0879` ignores the child
exit status during cleanup. The classic and longer AI clients crashed
after their last recorded ticks. A PASS from that driver establishes
the checks below only. See [the corrected results](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/STATUS.md#single-mac-multiplayer).

PASS requires two live, advancing peers with the expected local slots and
computer roster, matching mod checksum, native activation (410 AoC overrides,
plus 286 with AI), transport evidence, and a complete comparison after shutdown.
AI also requires the client to report the host's synced package, matching
file counts and sizes, takeover and economy activity for every computer on
both peers. Inspect a captured pair again with the original tick target.

```sh
"$PY" -IB tools/harness/mp_compare.py "$RUN/ai/peers/host/out/sync.log" \
  "$RUN/ai/peers/client/out/sync.log" --min-ticks 400
```

Both recorders stop at the same exclusive tick limit, beginning at zero.
The comparator checks tick order, batch boundary, RNG seed, unit count,
checksum and continent checksum. Input count and server lead are timing
observations. The checksum samples a rotating map region. A pass covers
only the observed interval and fields. A live partial write can be PENDING.
Gaps, malformed rows, unequal final tails and a first divergence fail.
Preserve the two outputs privately for diagnosis and rerun in new directories.
