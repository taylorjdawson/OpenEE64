OpenEE64 1.0.7 • Art of Conquest • Apple Silicon
Classic AI with optional local diagnostics

INSTALL
Quit all Empire Earth games. Unzip the package and open Install Diagnostics.command.
Each Mac needs its own matching OpenEE64 Stability 1.0.6 installation and
converted game data. Installation verifies the local files and creates a new
OpenEE64-Diagnostics-1.0.7 folder under Applications in your home folder.

The installer stops if that folder already exists. This is a locally signed
test build. It has no Apple notarization. The Mac may ask you to review the
source of the downloaded installer. Only run a package you trust.

PLAY
Open Empire Earth - AoC Diagnostics.app for regular play. Recording is off.
Use this exact same build on both Macs and start a new game. The LAN version
ends in v1.07. This build uses classic AI. Age of AI is still in development.

Profiles and saves start empty. Existing games stay with their original
installation. Quit 1.0.7 before opening 1.0.6 again. Do not replace a save
from a previous build.

RECORD ONE GAME
1. Quit the game first. Open Play with Diagnostics.command beside the app.
2. Choose host or single player (1), or joining player (2). For a short
   reproduction, choose detailed recording instead (3 or 4).
3. Wait for the Trace active line. Leave the terminal open while you play.
   Quit normally to finish. Start a new process for the next match.

Recording is optional and local. Agree with your LAN partner before using it.
The launcher does not send any files. Each Mac has two private slots under
~/Library/Logs/OpenEE64-1.0.7. Use Finder > Go > Go to Folder to open it.
The recorder will never overwrite an old capture. Move or delete a reviewed
capture to free a slot. Keep raw files, saves, player details and logs private.

SUMMARY OR DETAIL
Summary keeps small digests of 1,024-step blocks. It suits a long game but
can lose the final partial block on a crash. Detail keeps individual event
records up to 32 MiB and is best for short reproducible problems. Missing
events, a full recording or a crash can leave incomplete evidence.

For a local report with Python 3.12 installed, open Terminal in this folder
and run the following for the appropriate slot.

python3 -IB runtime_trace.py "$HOME/Library/Logs/OpenEE64-1.0.7/capture-1.eet"

Unscripted observations deliberately report an inconclusive comparison
(exit 2). They show what was recorded without promising a complete match
or proof of synchronization. For a bug report, describe the map, approximate
time, action immediately beforehand and symptoms. Never attach raw captures
to a public issue. Paired multiplayer and extended play still need testing.
