#!/usr/bin/env python3
"""Build a private macOS peer installer from an xbuild macos-arm64/game folder.

Run with Python 3.12 and Apple developer tools. The peer needs only macOS.
The chosen game folder must be under OpenEE64/build/xbuild/macos-arm64.
Each --extra is an individually reviewed UTF-8 launcher, script or document.
No other files from those directories enter the archive.
"""

import argparse
import configparser
import hashlib
import os
from pathlib import Path
import plistlib
import re
import shlex
import struct
import subprocess
import tempfile
import zipfile

PACKAGE = "AoC-Diagnostics-1.0.7"
BUNDLE = "io.github.taylorjdawson.openee64.aoc.diagnostics107"
MOD = Path("Mods/Art of Conquest")
LOCALES = "0404 0407 0409 040c 0410 0412 0415 0416 0419 0804 0c0a".split()

INSTALL = r'''#!/bin/bash
# Offline private installation. All writable state belongs to a new local copy.
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C
umask 077
cd "$(dirname "$0")"
fail() { echo "Stopped. $*" >&2; exit 1; }
idle() {
    if pgrep -x empire-earth >/dev/null; then
        fail "Quit Empire Earth before installing."
    else
        [[ $? == 1 ]] || fail "Could not check for a running game."
    fi
}
check() {
    local sum
    sum=$(shasum -a 256 < "$1")
    [[ "$sum" == "$2  -" ]] || fail "Unexpected contents of $1"
}
text_digest() {
    /usr/bin/perl -e '
        seek(STDIN, $ARGV[0], 0) or die $!;
        read(STDIN, my $b, $ARGV[1]) == $ARGV[1] or die "Short executable";
        print $b;
    ' "$2" "$3" < "$1" | shasum -a 256 | awk '{print $1}'
}
data_digest() (
    cd "$1"
    find Data Language "$mod/Data" "$mod/Strings" "$mod/Config" "$mod/data.lua" \
        \( -path 'Data/Saved Games' -o -path Data/Scenarios -o -name .DS_Store \) -prune \
        -o -type f -print0 | /usr/bin/perl -0 -e 'print sort <STDIN>' |
        xargs -0 shasum -a 256 | shasum -a 256 | awk '{print $1}'
)
regular_tree() {
    local bad
    bad=$(find "$1" ! -type d ! -type f -print -quit)
    [[ -z "$bad" ]] || fail "Unexpected link or special file under $1"
}

src="$HOME/Applications/OpenEE64-Stability-1.0.6/Empire Earth - AoC Stability.app"
out="$HOME/Applications/OpenEE64-Diagnostics-1.0.7"
name='Empire Earth - AoC Diagnostics.app'
while (( $# )); do
    [[ $# -ge 2 && "$2" == /* ]] || fail "Use --target /absolute/new-folder or --source /absolute/Stability.app"
    case "$1" in
        --target) out=$2 ;;
        --source) src=$2 ;;
        *) fail "Unknown option $1" ;;
    esac
    shift 2
done
[[ $(uname -m) == arm64 ]] || fail "Use Apple Silicon."
[[ ! -e "$out" && ! -L "$out" ]] || fail "Already exists, leaving untouched $out"
[[ -d "$src" && ! -L "$src" ]] || fail "Missing Stability 1.0.6 at $src"
parent=$(cd "$(dirname "$out")" && pwd -P)
source_dir=$(cd "$src" && pwd -P)
[[ "$parent/" != "$source_dir/"* ]] || fail "Cannot install inside Stability."
regular_tree payload
if [[ -e extras || -L extras ]]; then regular_tree extras; fi
check SHA256SUMS @SUM@
shasum -a 256 -c SHA256SUMS >/dev/null
idle
regular_tree "$src"
c="$src/Contents"
s="$c/Resources"
mod='Mods/Art of Conquest'
# Stability writes mutable resources during play. Verify its code, immutable files
# and complete game data separately. Local re-signing changes the host's seal.
codesign --verify --strict --ignore-resources "$c/MacOS/empire-earth"
[[ $(text_digest "$c/MacOS/empire-earth" 5720 14563676) == c3f7ce5754706f22bc63169e77eb8d513285a2ba0e0fb7a16bf349e15d56bdca ]] || fail "Wrong Stability host."
check "$c/Info.plist" 225a78b361b46847e1a45317548a153e3cbb647098d1422a9d3165157c8cdd05
codesign --verify --strict "$s/$mod/aoc.dylib"
check "$s/$mod/aoc.dylib" 3f0567f5d2887b0f41f9bda89969ea374ab4afcde4f65977c5af75332dc010e4
check "$s/$mod/mod.ini" 2e70a622741c3bf17c21510e1c8397f6eaadcfddf56b0a2078851cc7ae4df0e5
check "$s/$mod/config.ini" d377701b0430738c47151ff17fe83e6ba5b610eecf6987b88f2c07f0483d58ca
check "$s/AppIcon.icns" 91e2bbc74d3aa4ed9c5b8575704f1e6c7ed43b1b1808ad0a9d2936ccd9894df3
check "$s/Assets.car" ea35e04f262a46410c91b8a40a886bac878f380b456282990d9486047043b736
check "$s/WONLobby.cfg" b364cef32bf4e4e414f8637b1fd3a732f99c2b96cb2b3ce2a7ec72ad76d944a6
check "$s/zzWONVersion.cfg" db8b98589292f9f9d183c1a6d72bb8f2e3118d82805ecd300eaf75ab42c3d556
echo "Verifying local base and converted AoC data…"
expected=2870afec842217eee58fd0ab4f6cba25cc7b0be28ab9583d426f8ca0c75bc17c
[[ $(data_digest "$s") == "$expected" ]] || fail "Game data differs from the tested Stability 1.0.6 installation."

stage=$(mktemp -d "$parent/.diagnostics107.XXXXXXXX")
trap 'if [[ -d "$stage" ]]; then echo "Incomplete private staging directory at $stage" >&2; fi' EXIT
app="$stage/$name"
r="$app/Contents/Resources"
host="$app/Contents/MacOS/empire-earth"
mkdir -p "$r/Data/Saved Games" "$r/Data/Scenarios" "$r/Users" "$r/$mod" "$r/Strings" "$app/Contents/MacOS"
install -m 700 payload/empire-earth "$host"
install -m 700 payload/aoc.dylib "$r/$mod/aoc.dylib"
install -m 600 payload/mod.ini payload/config.ini "$r/$mod/"
install -m 600 payload/Info.plist "$app/Contents/"
@STRINGS@
@EXTRAS@
# No saves, user accounts, config history, credentials, caches or logs.
printf '[Mods]\nArt of Conquest = 1\n[Game]\nSkip Intro Movies = 1\nFull Screen = 0\n' > "$r/config.ini"
cp -RX "$s/AppIcon.icns" "$s/Assets.car" "$s/Language" "$s/WONLobby.cfg" "$s/zzWONVersion.cfg" "$r/"
cp -RX "$s/$mod/Config" "$s/$mod/Data" "$s/$mod/Strings" "$s/$mod/data.lua" "$r/$mod/"
for dir in Campaigns Civilizations Db Models Movies Music 'Random Map Scripts' Sounds Textures 'Unit Ai Scripts' 'WONLobby Resources'; do
    cp -RX "$s/Data/$dir" "$r/Data/"
done
regular_tree "$app"
[[ $(data_digest "$r") == "$expected" ]] || fail "Incomplete data copy."
echo "Signing and checking the new local app…"
codesign --verify --strict "$r/$mod/aoc.dylib"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --deep --strict "$app"
cmp "$app/Contents/Info.plist" payload/Info.plist
[[ $(text_digest "$host" @RANGE@) == @TEXT@ ]] || fail "Host code differs after signing."
cmp "$r/$mod/aoc.dylib" payload/aoc.dylib
cmp "$r/$mod/mod.ini" payload/mod.ini
(
    cd "$stage"
    shasum -a 256 "$name/Contents/MacOS/empire-earth" "$name/Contents/Info.plist" \
        "$name/Contents/Resources/$mod/aoc.dylib" "$name/Contents/Resources/$mod/mod.ini" @LIST@ > SHA256SUMS
    shasum -a 256 -c SHA256SUMS >/dev/null
)
idle
mkdir "$out"
mv "$stage/"* "$out/"
rmdir "$stage"
printf 'Installed a fresh local profile. Open manually at\n%s\n' "$out/$name"
'''


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sections(data, kind):
    # Thin arm64 Mach-O. Check section bounds before changing path literals.
    magic, cpu, _, typ, count, _, _, _ = struct.unpack_from("<8I", data)
    require((magic, cpu, typ) == (0xfeedfacf, 0x100000c, kind), "Unexpected Mach-O type")
    result = {}
    offset = 32
    for _ in range(count):
        command, size = struct.unpack_from("<II", data, offset)
        require(8 <= size <= len(data) - offset, "Invalid load command")
        if command == 0x19:  # LC_SEGMENT_64
            n, = struct.unpack_from("<I", data, offset + 64)
            require(size == 72 + 80 * n, "Invalid segment")
            for i in range(n):
                name, seg, _, length, pos = struct.unpack_from("<16s16sQQI", data, offset + 72 + 80*i)
                if seg.rstrip(b"\0") == b"__TEXT":
                    require(pos + length <= len(data), "Invalid section")
                    result[name.rstrip(b"\0")] = (pos, length)
        offset += size
    return result


def text_range(data, kind):
    pos, length = sections(data, kind)[b"__text"]
    return pos, length, sha(data[pos:pos+length])


def run(*args):
    subprocess.run(args, check=True)


def stage_binary(src, root, tmp, kind):
    original = src.read_bytes()
    before = text_range(original, kind)
    p = tmp / src.name
    p.write_bytes(original)
    p.chmod(0o700)
    run("/usr/bin/codesign", "--remove-signature", p)
    run("/usr/bin/strip", "-S", p)  # debug symbols contain checkout paths
    data = p.read_bytes()
    pos, length = sections(data, kind)[b"__cstring"]
    literals = data[pos:pos+length]
    # Earlier xbuild outputs contain absolute __FILE__ strings. Change only the
    # checkout prefix at the start of source literals, preserving all offsets.
    prefix = os.fsencode(root)
    marker = b"OpenEE64".rjust(len(prefix), b"_")
    mapped, count = re.subn(rb"(?:^|(?<=\x00))" + re.escape(prefix) + rb"(?=/src/)", marker, literals)
    require(len(mapped) == length, "Invalid remap")
    p.write_bytes(data[:pos] + mapped + data[pos+length:])
    ident = BUNDLE if kind == 2 else BUNDLE + ".aoc"
    run("/usr/bin/codesign", "--force", "--sign", "-", "--timestamp=none", "-i", ident, p)
    run("/usr/bin/codesign", "--verify", "--strict", p)
    binary = p.read_bytes()
    require(before == text_range(binary, kind), f"Changed instruction section in {p.name}")
    require(prefix not in binary, f"Unmapped build path in {p.name}")
    print(f"{p.name}: {count} source paths normalized, instructions verified, SHA256 {sha(binary)}")
    return binary


def review_path(name, data):
    # wgpu is a prebuilt dependency with generic CI Rust panic locations.
    if name == "payload/empire-earth":
        data = data.replace(b"/Users/runner/.cargo/", b"")
    for marker in (b"/Users/", b"/private/var/folders/", b"/private/tmp/", b"/home/",
                   os.fsencode(Path.home()) + b"/", b"-----BEGIN PRIVATE KEY-----"):
        require(marker not in data, f"Private path or key detected in {name}")


def make(args):
    game = args.game.resolve(strict=True)
    root = game.parents[3]
    require(game == root / "build/xbuild/macos-arm64/game", "Expected macos-arm64/game")
    app = game / "Empire Earth.app"
    contents = app / "Contents"
    res = contents / "Resources"
    run("/usr/bin/codesign", "--verify", "--deep", "--strict", app)
    files = {}
    for lang in LOCALES:
        filename = f"Strings/{lang}.txt"
        data = (res / filename).read_bytes()
        require(data == (root / "src/Empire Earth/Language" / filename).read_bytes(), "Engine strings mismatch")
        files["payload/" + filename] = data
    for filename, expected in (
        ("AppIcon.icns", "91e2bbc74d3aa4ed9c5b8575704f1e6c7ed43b1b1808ad0a9d2936ccd9894df3"),
        ("Assets.car", "ea35e04f262a46410c91b8a40a886bac878f380b456282990d9486047043b736"),
        (MOD / "config.ini", "d377701b0430738c47151ff17fe83e6ba5b610eecf6987b88f2c07f0483d58ca"),
    ):
        require(sha((res / filename).read_bytes()) == expected, f"Review changed asset {filename}")
    files["payload/config.ini"] = (res / MOD / "config.ini").read_bytes()
    ini = (res / MOD / "mod.ini").read_bytes()
    config = configparser.ConfigParser(interpolation=None)
    config.read_string(ini.decode("utf-8"))
    for key, value in dict(Id="unearthed.aoc", Name="Art of Conquest", Native="aoc", Kind="simulation",
                           GameVersion="2002.8.17.v1.07", JoinChecksums="504356262, 237718113, 237717621").items():
        require(config.get("Mod", key) == value, f"Unexpected mod.ini {key}")
    files["payload/mod.ini"] = ini
    info = plistlib.loads((contents / "Info.plist").read_bytes())
    require(info["CFBundleExecutable"] == "empire-earth", "Unexpected host name")
    info.update(CFBundleIdentifier=BUNDLE, CFBundleName="Empire Earth - AoC Diagnostics",
                CFBundleShortVersionString="1.0.7", CFBundleVersion="107")
    files["payload/Info.plist"] = plistlib.dumps(info)
    with tempfile.TemporaryDirectory() as temp:
        files["payload/empire-earth"] = stage_binary(contents / "MacOS/empire-earth", root, Path(temp), 2)
        files["payload/aoc.dylib"] = stage_binary(res / MOD / "aoc.dylib", root, Path(temp), 8)

    extras = []
    commands = []
    for p in args.extra:
        name = p.name
        require(not p.is_symlink() and p.is_file() and p.stat().st_size <= 2**20 and
                re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9 ._+-]*\.(?:md|txt|command|sh|py)", name),
                f"Expected reviewed document or launcher, got {name}")
        require(name.casefold() not in {n.casefold() for n in extras}, "Duplicate extra")
        data = p.read_bytes()
        require(b"\0" not in data, f"Binary extra {name}")
        data.decode("utf-8")
        files["extras/" + name] = data
        extras.append(name)
        mode = "700" if p.suffix in (".command", ".sh", ".py") else "600"
        commands.append(f'install -m {mode} {shlex.quote("extras/" + name)} "$stage/"')
    files["SHA256SUMS"] = "".join(f"{sha(v)}  {k}\n" for k, v in sorted(files.items())).encode()
    pos, length, digest = text_range(files["payload/empire-earth"], 2)
    script = INSTALL.replace("@SUM@", sha(files["SHA256SUMS"])).replace("@TEXT@", digest)
    script = script.replace("@RANGE@", f"{pos} {length}").replace("@LIST@", shlex.join(extras))
    strings = " ".join("payload/Strings/" + lang + ".txt" for lang in LOCALES)
    script = script.replace("@STRINGS@", f'install -m 600 {strings} "$r/Strings/"')
    script = script.replace("@EXTRAS@", "\n".join(commands))
    files["Install Diagnostics.command"] = script.encode()
    for name, data in files.items():
        review_path(name, data)
    if args.check_only:
        print(f"Checked {len(files)} prospective ZIP entries. No archive written.")
        return
    with zipfile.ZipFile(args.output, "x") as archive:
        for name, data in sorted(files.items()):
            entry = zipfile.ZipInfo(f"{PACKAGE}/{name}")
            entry.create_system = 3
            executable = name.endswith((".command", ".py", ".sh", "empire-earth", "aoc.dylib"))
            entry.external_attr = (0o100700 if executable else 0o100600) << 16
            archive.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
    with zipfile.ZipFile(args.output) as archive:
        require(archive.testzip() is None, "Bad ZIP")
    print(sha(args.output.read_bytes()), args.output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True)
    parser.add_argument("--extra", type=Path, action="append", default=[])
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--output", type=Path, help="New ZIP file")
    action.add_argument("--check-only", action="store_true", help="Check inputs without creating a ZIP")
    make(parser.parse_args())
