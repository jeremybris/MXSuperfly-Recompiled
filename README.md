# MX Superfly - XBE Recomp

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial native PC port of the original Xbox version of MX Superfly (USA) for Windows and Linux, made by static recompilation with [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp).

> [!NOTE]
> This project does not include any game assets. You must provide the files from your own legally acquired copy of the game to install or build.

## State

Work in progress. Checked with scripted input on Windows 11 with one PC:

| Area | State |
| --- | --- |
| Boot, movies, menus | Works |
| Exhibition race, career race, Freestyle, the Horse mini-game | Start and play. A full three-lap exhibition race ran to its finish, results and replay. No career event has been finished |
| Track editor, trophy room, pause menu | Open and draw. Not used further |
| Rider, bike, track, shadows, HUD | Look right, not compared with a console |
| DirectX 12, DirectX 11, Vulkan | All three draw a race |
| Speed | The race clock keeps real time |
| Widescreen | The game's own 16:9 mode, which the Xbox version has no menu entry for. Used when the output is 3:2 or wider, else 4:3, or set by hand. Follows a change at once |
| HDR | Windows' own picture of the window gets brighter and darker with Paper White on all three renderers. Peak Brightness reaches the output, but its highlights were not measured |
| Quit Game | Closes the game from the main menu, also after a race |
| Recomp Options page | Every setting can be changed there and is saved. Widescreen, Anisotropic Filtering and Skip Intro were seen to take effect; the others were not compared in a race |
| Cheats page | Every cheat turns on and off there and is saved. The tracks, riders, bikes, mini-games and track editor pieces were seen to unlock, and both Xbox Live tracks load |
| Saving and loading | The options save is made at first start and loaded after that. Career saves are not checked |
| Sound | Menu and race sound are produced and do not clip in recordings. Nobody has listened to them |

The Linux build is new: it was run on Ubuntu 26.04 with a software Vulkan driver under X11 only, through the menus, the settings, saving the options and part of a race. A real graphics card, Wayland, controllers, HDR, sound through real speakers and the Steam Deck are untested there.

Not checked yet: the other mini-games, tutorials, saving and loading replays, split screen, real controllers and rumble, texture tools, fullscreen at a resolution other than the desktop's, and how HDR highlights look on a screen.

Known: Xbox Live only ever offered downloads, from a service that is gone. Its screen stays on "Loading"; B leaves it.
The menu backgrounds and movies are 4:3 pictures and stay so in widescreen.

Keyboard: W A S D is the left stick, the arrows the D-pad, Space A (throttle, select), E B (back), Q X, R Y, Z and C the triggers, Enter Start. Not tried with a person at the keys.

## Installation

- Put your game files in the `assets` folder. This can be an ISO, or the extracted data files.
- Run `MXSuperfly.exe`. The first start compiles the game's code for your PC, this only happens once (about 20 seconds on the PC it was made on). Choose Start when it is ready.
- **Quit Game**, the last entry of the main menu, closes the game after asking. From a race, first go back to the main menu with Quit in the pause menu.
- Recomp settings can be adjusted in the game under Options, Recomp Options: up and down pick a setting, left and right change it, at once. The Settings overlay on F10 has the same settings and a few more, and also opens during a race.
- Options, Cheats has a switch for each of the game's cheats, all off at first: everything at once, or only the tracks, riders, bikes, mini-games or bike classes, and the tracks Mall Jump and Backyard Bash, which were unlocked by logging in to Xbox Live. Switching one off locks again what you have not earned. The game's own button codes still work and flip the same switches.

### Linux

- Extract `MXSuperfly-<version>-Linux-x64.tar.xz` and put your game files in its `assets` folder, as above.
- Run `./MXSuperfly`. The first start compiles the game's code for your PC, which takes a few minutes. If the release has no `compiler/llvm` folder, this needs Clang and LLD from your system (`sudo apt install clang lld`, `sudo dnf install clang lld` or `sudo pacman -S clang lld`).
- The Linux build draws with Vulkan only. The other settings are the same. The `README.txt` in the release has more.

### RecompLauncher

`recomplauncher.json`, at the top of each release, lets [RecompLauncher](https://recomplauncher.com) set the game up: pick your disc image or game folder, and the launcher builds the game's code from it, starts the game and shows its settings on the game's page. For that the exe takes:

- `--game <path>` (or `--game=<path>`): your copy, a disc image (.iso) or the folder with `default.xbe`, in place of the `assets` folder.
- `--prepare`: builds the game's code without a window, prints `progress <0-1> <text>` lines and exits with 0 when it is built or already was.
- `RECOMPLAUNCHER_DATA` in the environment: the folder for everything the game writes (`settings.toml`, `hdd` with the saves, `logs`, `CrashDumps`, `textures`, `cache`) instead of the folder of the exe.

Without them nothing changes.

## Features

These come from the recompiler's runtime. Those listed as not checked above are untested with this game.

### Display
- **Monitor** - Picks the monitor the game shows on, for Fullscreen and Borderless (and where Windowed opens). Lists every connected monitor by its Windows number and desktop resolution.
- **Display Mode** - Switch between Fullscreen, Borderless (the default) and Windowed. The mouse cursor is hidden over the game in Fullscreen and Borderless, except while the F10 overlay is open.
- **Resolution** - Defaults to your desktop resolution, replacing the original 640x480 resolution.
- **Widescreen** - Auto follows the shape of the window or screen; On and Off keep 16:9 or 4:3, with black bars where needed.
- **Render Resolution** - Renders the game at 20% to 200% of the output resolution, allowing supersampling or downscaling independent of the window size.
- **V-Sync** - Reduces screen tearing.
- **HDR Output** - Enables HDR10 output on displays with HDR turned on in the system, detected automatically. Highlights extend up to the display's peak brightness.
- **HDR Paper White** - How bright white in the menus and ordinary parts of the picture is, 80 to 500 nits. Auto, at the left end, follows the SDR brightness set in Windows.
- **HDR Peak Brightness** - How bright the strongest highlights get, 400 to 4000 nits. Auto uses what the display reports. Set it no higher than the display can show, or highlights lose detail.
- **Max Frame Rate** - Caps the frame rate to your monitor's refresh rate or a custom value, or removes the cap entirely.
- **Colour Blind Mode** - Adjusts the colours for Protanopia, Deuteranopia or Tritanopia.

### Graphics
- **Renderer** - Choose between DirectX 12, DirectX 11 and Vulkan. Linux has Vulkan only.
- **Multisample Antialiasing (MSAA)** - Enables 2x, 4x or 8x MSAA to smooth jagged edges while preserving a sharp image.
- **Anisotropic Filtering** - Forces the selected level (2x, 4x, 8x or 16x) on all textures, which keeps the ground sharp into the distance.

### Textures
- **Texture Replacement** - Replaces the game's textures with the .dds or .png images in the textures\replacement folder beside the exe.
- **Texture Dumping** - Saves every texture the game uses into the textures\dumps folder beside the exe.
- **Dump Format** - Choose between PNG or DDS, which keeps the original compression and mipmaps.

### Controller
Supports Xbox, PlayStation and Switch controllers, with hot plugging and rumble.

### General
- **Skip Intro** - The legal text, logo movies and intro at the start are left out. Turn it off to see them again from the next start.
- **Pause On Focus Loss** - Pauses the game and its sound while the window is in the background or minimized.
- **Audio Mode** - Plays in 5.1 surround, stereo or mono, picked automatically by default.

### Miscellaneous
- **Boot Splash** - Place a `splash.png` (or `.bmp`) beside the exe to display a splash screen at launch.

## System Requirements

### Minimum
- **OS**
  - Windows 10 64-bit
  - Linux, 64-bit x86, with glibc 2.35 or newer (such as Ubuntu 22.04 or Fedora 36), X11 or Wayland
- **GPU** with support for Direct3D 12, Direct3D 11 or Vulkan 1.3 (on Linux: Vulkan 1.3)

## Building

### 1. Clone the Repository
Clone this repository using [Git](https://git-scm.com/).

### 2. Add the Required Game Files
Place your extracted game data files in the `assets` folder. `default.xbe` must be there, with the game's folders beside it.

### 3. Install Dependencies
Install Visual Studio 2022 with **Desktop development with C++**, **C++ Clang tools for Windows** and **C++ CMake tools for Windows** (`build.bat` offers to add the last two).

### 4. Build the Project
Run `build.bat`. The first build recompiles the game and takes a while. The exe is written to `out\build\release`.

### Building on Linux
Install Clang, LLD, CMake 3.25 or newer, Ninja, Git, Python 3 and the development packages SDL builds against. On Ubuntu or Debian:

```
sudo apt install clang lld cmake ninja-build git python3 pkg-config libx11-dev libxext-dev libxrandr-dev \
    libxcursor-dev libxi-dev libxkbcommon-dev libwayland-dev libdecor-0-dev libasound2-dev libpulse-dev libpipewire-0.3-dev
```

Put the extracted game files in `assets`, then run `./build.sh`. The executable is written to `out/build/linux-release`. Start it there with `./MXSuperfly --game <your disc image or game folder>`.

## Credits

- [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp), the recompiler and runtime this is built on. A changed copy is in `sdk`, under its MIT license (`sdk/LICENSE`).
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) for the overridable function layout and instruction hooks.
- [Zydis](https://github.com/zyantific/zydis) for decoding x86 instructions, [toml++](https://github.com/marzer/tomlplusplus) for the configs, [Dear ImGui](https://github.com/ocornut/imgui) for the settings overlay and [SDL](https://github.com/libsdl-org/SDL) for the window, input and controllers.

## Notes for Development

- `config/game.toml` holds the library addresses. It was completed by hand, so do not write it again with `xbe_symbols`.
- `src/game/hooks.cpp` holds the replaced game functions: reading back shader constants, the widescreen switch, the intro skip (called from the `[[hook]]` in `config/game.toml`), and the clock of a race frame: the game runs races at 30 frames a second, and its own wait could lose a vertical blank and show a frame for 50 ms.
- `src/game/recomp_menu.cpp` holds the Recomp Options page: it edits the game's menu scripts as they are read and gives the rows their values. It also adds the Cheats page, and Quit Game to the main menu.
- `src/game/cheats.cpp` holds the cheats: what each bit of the game's cheat word unlocks, and the switches for them.
- `sdk` is Xbox XBE Recomp at commit `d4a5888` with local changes, which `config/sdk-local-changes.patch` also holds as a patch: a process object behind the threads (the game crashed at boot without it), pacing by the game's presentation interval, four stream sound calls, the HDR paper white and peak brightness settings with their slider rows, hiding the mouse cursor in Fullscreen and Borderless, what RecompLauncher needs (`--game`, `--prepare`, `RECOMPLAUNCHER_DATA`), an exact frame timer, shaders and pipelines kept in `shadercache` for the next start, and `XBE_FRAMES=<file.csv>`, which writes a line of timings for each frame. The rest is debug output.
- `recomplauncher.json` describes the settings and paths to RecompLauncher. Change it with them.
- `release.bat v1.0.0` makes `MXSuperfly-v1.0.0-Windows-x64.zip`. `release.sh v1.0.0 --llvm /usr/lib/llvm-15` makes `MXSuperfly-v1.0.0-Linux-x64.tar.xz` from a build, with that Clang in it for players who have none. Build it on the oldest system it should run on.
- The Linux side of the runtime is in the `*_linux.cpp` files of `sdk/runtime` and `#ifdef`s beside the Windows code: SDL for the window, input and sound, and Vulkan.
- `tools/capture.ps1` runs the game with scripted input and saves frames.
