# Working on the OpenEE64 fork

These instructions cover Age of AI and related macOS Art of Conquest work in
`taylorjdawson/OpenEE64`. Keep changes on this fork. Get explicit approval
before opening an upstream PR.

The AI module lives in [a separate fork](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI).
Read [the paired checkout guide](docs/age-of-ai/PAIRING.md) before starting A2.
Use [pair.json](docs/age-of-ai/pair.json) on engine `develop` to select both
commits. Follow the AI fork's AGENTS.md there. Coordinate shared work on
[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) and publish
new tested pins with the handoff. Keep upstream contributions separate
from fork-specific configuration.

1. Read [current work](docs/age-of-ai/STATUS.md), then the relevant section of
   the [plan](docs/age-of-ai/README.md). For crash or LAN evidence, use the
   [incident index](docs/investigations/README.md). Check the branch, HEAD,
   remotes and working tree. Older branches may lack these files. Consult the
   fork's latest `develop` before choosing work.
2. Pick one unclaimed task. Check open work on the fork for its ID. Record
   the branch and scope in a shared task or draft PR when authorized.
   A local edit alone cannot reserve work across clones. Split overlapping
   work first. Keep unrelated experiments out of the change.
3. Use isolated writable profiles, copied saves and one game process per Mac.
   The only exception is a reserved [#8 loopback pair](https://github.com/taylorjdawson/OpenEE64/issues/8)
   on an idle Mac. Only the local test coordinator may start both peers.
   Preserve the playable install. Keep game files, binaries, raw traces,
   private machine and player details, credentials and saves out of Git.
4. When results, scope or blockers change, update **your row and evidence**
   in STATUS.md in the same change. Include the tested revision, reproducible
   checks, failures and skipped tests, plus the next action. Update the plan
   only when the design, dependencies or acceptance criteria change. Link
   incident evidence instead of duplicating it.
5. Before handoff, reconcile with the latest fork status, preserve other
   agents' updates and clear or transfer your claim. Mark a task verified
   only for the scope the evidence covers. For older release branches, prepare
   a docs-only update for fork `develop`. Publish only when authorized.
