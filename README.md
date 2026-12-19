<p align="center">
  <a href="https://github.com/Empire-Unearthed/OpenEE64">
    <img src="src/Empire%20Earth/res/icon102.ico" style="width: 128px;" alt="OpenEE64 logo"/>
  </a>
</p>

<h1 align="center">OpenEE64</h1>

<h3 align="center">An open-source re-implementation of Empire Earth, a real-time strategy video game where you lead a civilization and conquer your enemies over 500,000 years of human history. Epic is too small a word.</h3>

---

<p align="center">
  <img src="docs/images/readme-banner.webp" alt="Empire Earth in OpenEE64" width="100%"/>
</p>

## Apple Silicon fork

[Project status](docs/age-of-ai/STATUS.md) · [Classic 1.0.7](docs/age-of-ai/BUILD_107.md) · [Pair the engine with Age of AI](docs/age-of-ai/PAIRING.md)

The optional Mac AI port is still in development. The release links
below belong to the original OpenEE64 project.

## Download
| System | Latest release |
|--------|----------------|
| Windows 10 / 11 | [![Latest release](https://img.shields.io/github/v/release/Empire-Unearthed/OpenEE64?include_prereleases&color=green)](https://github.com/Empire-Unearthed/OpenEE64/releases) |
| macOS (Apple Silicon) | [![Latest release](https://img.shields.io/github/v/release/Empire-Unearthed/OpenEE64?include_prereleases&color=green)](https://github.com/Empire-Unearthed/OpenEE64/releases) |
| Linux (x86-64) | [![Latest release](https://img.shields.io/github/v/release/Empire-Unearthed/OpenEE64?include_prereleases&color=green)](https://github.com/Empire-Unearthed/OpenEE64/releases) |
| Android 8+ (arm64, Vulkan) | [![Latest release](https://img.shields.io/github/v/release/Empire-Unearthed/OpenEE64?include_prereleases&color=green)](https://github.com/Empire-Unearthed/OpenEE64/releases) |

#### The first time you open it
The installer is free and not signed with a paid certificate, so your system asks once:

- **Windows:** "Windows protected your PC" → **More info** → **Run anyway**.
- **macOS:** open the installer, then in **System Settings → Privacy & Security** click **Open Anyway**.
- **Linux:** make the download runnable first: right-click → Properties → *Allow executing*, or
  `chmod +x OpenEE64-Setup-*-linux`.
- **Android:** open the downloaded `OpenEE64-*-android.apk` and allow your browser or file manager to install apps
  when it asks. On its first start the app asks for the Empire Earth Community's setup program, `EE_Setup.exe`
  (*Empire Earth: Vanilla*, from [empireearth.eu](https://empireearth.eu/download/)), and sets the game up from it
  on the phone, which takes a few minutes. It plays with on-screen touch controls you can rearrange.

#### Installation
It finds your games when they are in the usual places; otherwise point it at:
   - the **Empire Earth** folder (the one with `Empire Earth.exe`), and
   - the **Art of Conquest** folder (the one with `EE-AOC.exe`).

Your original game folders are only read, never changed.

## Overview
**OpenEE64** combines *Empire Earth* (Stainless Steel Studios / Sierra, 2001) and its expansion *The Art of Conquest* into one codebase and executable, natively on today's systems: 64-bit, high resolutions, modern backends, LAN/online play, cross-platform, lockstep with original 32-bit binaries, and a modding api that lets several mods run together.

It's built on top of an early commit of [Protryon's re-implementation](https://github.com/Protryon/empire_earth_next) while it was still written in C++, and before fixes-all prevented multiplayer compatibility with original binaries.

### Mod Support

A mod is a folder in `Mods`, turned on and ordered in the game's **Game Settings → Mods** page which acts as a **built-in Mod Manager**. Several mods can run at once: data mods change the game's tables and files, script mods add behavior in Lua, and native mods add compiled code. *Art of Conquest* itself is a mod, built that way.

Through their version number within each mod's **mod.ini**, the modding system checks load order and writes it to the game's main **config.ini**. Load orders must be identical to play in multiplayer or load saves, but for saves this can be manually bypassed. Only mods marked as **Kind=simulation** must be identical.

Per-mod **config.ini**'s also exist, enabling mod makers to define their own settings within. A user's **<mod-name>.ini** is created at runtime, and any settings that aren't specifically marked as **Cosmetic=1** will be temporarily synced to the host's settings.

#### Example mods

Each is a folder to copy into `Mods`; its README says what it changes and how it's built.

- [**Civilization Units**](https://github.com/Empire-Unearthed/OpenEE64-Civilization-Units): civilizations train their own unique units in place of the regular ones (England's British Infantry for the Grenadier, Japan's Samurai for the Long Sword, and more), and it adds the Persian Empire, the Moors, the Inca and Japan. A worked example of traits, `replace_unit`, `stats_of` and new civilizations.
- [**Extended Ages**](https://github.com/Empire-Unearthed/OpenEE64-Extended-Ages): adds the Mesolithic and Neolithic Ages and renames five others (Iron, Machine, Information…). A worked example of the chain of ages and `ee.text`.
- [**Extra Animals**](https://github.com/Empire-Unearthed/OpenEE64-Extra-Animals): 25 new wild animals, each built on the closest stock animal for its stats and herding, with its own size, speed and animations.

#### Still to come
Tutorials on making a mod, more API hooks, and full API documentation are in the works. [docs/MODDING_PLAN.md](docs/MODDING_PLAN.md) has most of what's available now and the roadmap.

### Multiplayer

Both **online** and **LAN** play work, **cross-platform**, and even **between NeoEE players who lack OpenEE64**, provided you have the NeoEE mod (comes default installed) turned on. It even distinguishes between players who are playing *Empire Earth* and *Art of Conquest*, just like NeoEE does normally.

## Play

- **Art of Conquest** comes installed as a mod. Open **Mods** in the main menu and turn it on to play the
  expansion; turn it off for classic Empire Earth.
- **Online play:** turn on the **NeoEE** mod. It connects to the NeoEE community servers, where players of the
  original game meet too.
- **LAN play** works between Windows and Mac players with the same mods on.
- Your settings are in `config.ini` and your saved games in `Data/Saved Games`, inside the install folder
  (on macOS, inside the app: right-click **Empire Earth** → *Show Package Contents* → `Contents/Resources`).

### Updating

Download the new installer and run it over your install. Your settings, profiles, saved games and mod choices
stay.

### Uninstalling

Delete the install folder (on macOS, the **Empire Earth** app) and, on Windows, its Start menu and desktop
shortcuts.

## Building from source

Most players never need this: the installers are built automatically for every release. To build it yourself:

**Windows** (Windows 10/11, x86-64): [Python 3.12](https://www.python.org/), [LLVM](https://llvm.org/)
(`clang-cl`, `lld-link`) and [CMake](https://cmake.org/).

```
python -I tools/fetch_wgpu.py
python -I tools/fetch_posix.py sdl3 fonts
python -I tools/xbuild.py sdl3
python -I build.py --game ee
```

**macOS** (Xcode command line tools, Python 3.12, CMake) and **Linux** (clang, lld, CMake and the SDL3 build
packages):

```
python3 -I tools/fetch_posix.py wgpu sdl3 fonts
python3 -I tools/xbuild.py sdl3
python3 -I tools/xbuild.py game --game ee
```

The builds also make the Art of Conquest mod when your installs are in the default place, or when you name them
with `EE_BASE_GAME_DIR` (Empire Earth) and `EE_GAME_DIR` (Art of Conquest).

**The installer:** after a build, `python -I installer/make_kit.py` gathers the game into a kit and
`python -I installer/package.py` (needs `pip install pyinstaller`) makes the one-file installer in `build/dist`.
To try the setup without packaging it, run `python installer/setup_app.py`.

To play a build you made yourself, see [docs/PLAY_FROM_SOURCE.md](docs/PLAY_FROM_SOURCE.md).

For the two-Mac Art of Conquest investigations, see the [multiplayer incident index](docs/investigations/README.md). The tested local patches remain on the `patches/aoc-macos-1.0.5.2` branch.

For the proposed Age of AI port to Apple Silicon, start with the [current handoff](docs/age-of-ai/STATUS.md) and [engineering plan](docs/age-of-ai/README.md). This is work on the OpenEE64 fork.

---

## Credits

OpenEE64 started as a copy of Max Bruce's ([Protryon](https://github.com/Protryon))
[empire_earth_next](https://github.com/Protryon/empire_earth_next), taken from an early commit, and is built on the
source reconstruction of Empire Earth by the [empire_earth](https://github.com/Protryon/empire_earth) project.
Online play is thanks to the
NeoEE community. The built-in fonts are [Liberation](https://github.com/liberationfonts).

The installer converts the game's intro movies with [FFmpeg](https://ffmpeg.org) 7.1.1, licensed under the
[GNU LGPL 2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html) and run as a separate program. It is
built from FFmpeg's unmodified source ([ffmpeg-7.1.1.tar.xz](https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz))
by `tools/build_ffmpeg.py`, which lists exactly how it is configured.

*Empire Earth* is a trademark of its owners. OpenEE64 is a fan project, not affiliated with or endorsed by them,
and it contains none of the original game's data: you need your own copy of the game to play.
