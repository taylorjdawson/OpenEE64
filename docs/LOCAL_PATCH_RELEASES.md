# Local OpenEE64 patch releases

OpenEE64 v1.0.5 is the upstream base for this series. The fourth number is our local patch release. It increases whenever a new playable build is assembled, including when a patch is reverted. Source changes remain separate commits so they can be tested and proposed upstream individually.

| Local release | Changes | Play status |
|---|---|---|
| 1.0.5.0 | Unmodified OpenEE64 v1.0.5 | Reference build |
| 1.0.5.1 | Art of Conquest save-layout registration | Replaced by 1.0.5.2 |
| 1.0.5.2 | Save fix plus minimap battle-alert bounds guard | Played on both Macs. A carrier-boarding crash ended the session. Previously named AoC Minimap. |
| 1.0.5.3 | Reserved for the next validated change | No build exists yet |

For future releases, use `~/Applications/OpenEE64/<four-part-version>/Empire Earth.app` on each Mac. The app name stays `Empire Earth`. The containing folder identifies the release. Set macOS `CFBundleShortVersionString` to the three-part upstream version, such as `1.0.5`, and `CFBundleVersion` to the local patch number, such as `3`. Stamp only a new app copy, then sign and verify it. Keep the previous version for rollback. Do not rename or edit an app in use.

Every release must record its four-part version, upstream commit, exact local commit or patch hashes, AoC module and converted-data identity, mod order and simulation settings, build toolchain, executable and native-module hashes, tests run, known failures, and the previous release. Include the release record in Git before building the two apps. Mark a release ready for shared play only when both Macs have the same source and simulation data and their new apps have passed signing, launch, AoC registration and a disposable save/reload test. A version number is a label, not a compatibility check.

Build a new release in a fresh destination. Copy stock data and current user content from the previous release without changing the prior app. Confirm saves and profile files match their source copies. Confirm no links point into the previous app. Run only one game process per Mac. For a shared match, use a copy of a trusted host checkpoint and the original LAN player slots. Record the first differing tick if the peers fall out of sync. Retain each old app and checkpoint until the new release passes a longer two-player test.

The current 1.0.5.2 apps retain their existing descriptive names. This ledger maps them to a number without changing running installations. The next assembled release begins the numbered directory layout. Experimental Stability Test and Network Test builds do not enter the release sequence until their changes pass review and the same patch set is built on both Macs.
