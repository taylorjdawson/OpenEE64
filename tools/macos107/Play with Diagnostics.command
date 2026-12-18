#!/bin/bash
# Start one opt-in observation session for the adjacent OpenEE64 app.
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
umask 077
cd "$(dirname "$0")"
host="$PWD/Empire Earth - AoC Diagnostics.app/Contents/MacOS/empire-earth"
root="$HOME/Library/Logs/OpenEE64-1.0.7"
fail() { echo "Stopped. $*" >&2; exit 1; }
[[ -x "$host" ]] || fail "Run this launcher beside the installed Diagnostics app."
idle() {
    if pgrep -x empire-earth >/dev/null; then
        fail "Please quit the other game before starting this copy."
    else
        [[ $? == 1 ]] || fail "Could not check for a running game."
    fi
}
idle
printf '\nOpenEE64 1.0.7   |   Local diagnostics\n\n'
echo "Only this Mac records. No upload. Keep captures private."
echo "For LAN play, agree with the other player before recording."
echo "Open the app directly any time to play without recording."
echo
echo "1   Host or single player     Long match summary"
echo "2   Joining player            Long match summary"
echo "3   Host or single player     Short detailed trace"
echo "4   Joining player            Short detailed trace"
echo "Q   Quit"
echo
read -r -p "Select a mode [1] " choice
case "${choice:-1}" in
  1) role=1; mode=summary ;;
  2) role=2; mode=summary ;;
  3) role=1; mode=detail ;;
  4) role=2; mode=detail ;;
  q|Q) exit 0 ;;
  *) fail "Choose 1, 2, 3 or 4." ;;
esac
[[ ! -L "$root" ]] || fail "Expected a local diagnostics folder."
if [[ ! -e "$root" ]]; then mkdir -p -m 700 "$root"; fi
[[ -d "$root" && -O "$root" && "$(stat -f %Lp "$root")" == 700 ]] || fail "Use an owner-only diagnostics directory."
for slot in 1 2; do
    file="$root/capture-$slot.eet"
    if [[ ! -e "$file" && ! -L "$file" ]]; then break; fi
done
if [[ -e "$file" || -L "$file" ]]; then
    echo "Both recording slots are full. No recordings were removed."
    echo "Move or delete an old capture in Finder, then relaunch."
    open "$root"
    exit 1
fi
idle
for key in ${!EE_@}; do unset "$key"; done
export EE_RUNTIME_TRACE="$root" EE_TRACE_PLAN="$role:observe" EE_TRACE_MODE="$mode"
export EE_TRACE_MANIFEST="$(uuidgen | shasum -a 256 | awk '{print $1}')"
printf '\nStarting %s recording. Watch for Trace active.\n' "$mode"
echo "Private file: $file"
echo "Keep this window open until you quit the game."
# Forward only recorder status to the terminal. No persistent console log.
result=0
"$host" </dev/null 2>&1 | awk '/^Trace / {print; fflush()}' || result=$?
if [[ -f "$file" && ! -L "$file" ]]; then
    printf '\nRetained %s bytes for local inspection.\n' "$(stat -f %z "$file")"
    echo "An observation does not certify a multiplayer match."
else
    echo "No trace file was created. Check the startup messages above."
fi
if ((result)); then echo "The game ended with status $result. Keep any partial trace private."; fi
exit "$result"
