MX SUPERFLY (XBOX) - RECOMPILED, LINUX BUILD
An unofficial native Linux port of the original Xbox version of the game.
https://github.com/jeremybris/MXSuperfly-Recompiled

This download contains NO game code and NO game data. You need your own copy of the game:
a disc image (.iso) of "MX Superfly (USA)" for the original Xbox, made from your own disc,
or its extracted files.
Not affiliated with or endorsed by THQ, Pacific Coast Power & Light or Microsoft.


HOW TO START

1. Extract the whole archive into a folder you can write to:  tar -xf MXSuperfly-*-Linux-x64.tar.xz
2. Copy your disc image (.iso) into the "assets" folder.
3. Start MXSuperfly (from a terminal: ./MXSuperfly).

The FIRST start translates the game's code from your disc image for your PC. A progress window
shows while it works; it takes a few minutes and happens only once.

To use a disc image where it is, without copying it:  ./MXSuperfly --game "/path/MX Superfly.iso"


REQUIREMENTS

A 64-bit x86 Linux with glibc 2.35 or newer (such as Ubuntu 22.04 or Fedora 36).
A graphics card and driver with Vulkan 1.3. X11 or Wayland.

If the archive has no "compiler/llvm" folder, the first start needs Clang and LLD from your system:
  Ubuntu / Debian:  sudo apt install clang lld
  Fedora:           sudo dnf install clang lld
  Arch:             sudo pacman -S clang lld


CONTROLS

A controller works as on the console. The keyboard always works too:

  W A S D ............ left stick          Arrow keys ......... D-pad
  Space .............. A (throttle, select) E .................. B (back)
  Q, R ............... X, Y                Z, C ............... left, right trigger
  Enter .............. START


SETTINGS

In the game: Options, Recomp Options. F10 opens the same settings and a few more over the game,
also during a race. They are kept in settings.toml beside the executable.
Options, Cheats has a switch for each of the game's cheats, all off at first.
"Quit Game", the last entry of the main menu, closes the game.

The Linux build always draws with Vulkan.


WHERE THINGS ARE

  hdd/E/UDATA/ ........... your save games
  settings.toml .......... your settings
  logs/mxsuperfly.log .... the log of the last run
  shadercache/ ........... shaders kept for the next start (safe to delete)
  MXSuperfly.so .......... the game's code, translated on your PC at the first start

Keep MXSuperfly, libdxcompiler.so and the compiler and assets folders together.
Saves are the same files as the Windows build's: copy "hdd" across to carry on.
Under RecompLauncher (recomplauncher.com) your files are in the launcher's data folder instead,
and the launcher asks for your disc image, so nothing goes in "assets".


KNOWN ISSUES

The Linux build is new. It has been run only with a software Vulkan driver (llvmpipe) under X11,
through the menus, the settings and part of a race. A real graphics card, Wayland, controllers,
sound through real speakers, HDR and the Steam Deck are untested.

To report a problem, describe where you were and attach logs/mxsuperfly.log:
https://github.com/jeremybris/MXSuperfly-Recompiled/issues


CREDITS AND LICENCES

Built on Xbox XBE Recomp by TGP482 (MIT): https://github.com/TGP482/XboxXBE-Recomp
The libraries built into the program are listed in compiler/THIRD_PARTY.txt. When the compiler
folder holds Clang and LLD, they are from the LLVM project (compiler/llvm/LLVM-LICENSE.txt).
libdxcompiler.so is Microsoft's DirectX Shader Compiler. MX Superfly belongs to its owners.
