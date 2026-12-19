# Working on the OpenEE64 fork

These instructions cover Age of AI and related macOS Art of Conquest work in
`taylorjdawson/OpenEE64`. Keep changes on this fork. Get explicit approval
before opening an upstream PR.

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
   The sole exception is one reserved [local multiplayer run](docs/LOCAL_MP.md)
   on an idle Mac. Only its coordinator may start the two loopback peers.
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
