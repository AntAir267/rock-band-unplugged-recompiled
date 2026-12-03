# Rock Band Unplugged: Recompiled

> **Warning: this port is super laggy and needs a lot more testing.** It is not ready to play.

**Parked, unfinished starter work:** the PSP's Rock Band Unplugged, translated from its original code into C and
rebuilt as a native Linux program with Vulkan graphics. Today it boots, plays the How to Play tutorial and plays
Quickplay songs from start to finish with all of their instrument tracks, including failing and retrying a song. It
also has audio and video lag calibration, Xbox button prompts and a colour-matched button layout, all in a PC
SETTINGS row in the game's own Options menu. Everything else is unchecked. **Not maintained right now;
contributions welcome, no support.**

None of the game is included. You build it from your own copy:

- your own disc image of the game: USA, ULUS10418, version 1.00 (sha256 `6f6bcc2d50cafc0d13f193f083e5ce4f55c6c61431990f8ac8dae40d8a9eff62`);
- PPSSPP installed (free, ppsspp.org or Flathub). The game's program on the disc is encrypted, and this project
  contains no way to decrypt it. Setup has your PPSSPP open the disc for a few seconds and keeps the program it
  decrypts. If you already have that dump, you can use it instead.

## What is known

- It is super laggy when played. The cause hasn't been found; that is the first open job.
- Otherwise tested only with scripted runs, on AMD (RADV) and NVIDIA graphics cards on Linux: boot, the tutorial,
  the menus and a 90-second Quickplay route that plays a song.
- Career/tour modes, other languages and the strike-line icons for a custom button layout are unchecked.
- DESIGN.md records how it works, what was found in the game and what is still open.

## Building

You need Linux on x86-64, clang 20, make, Python 3, the Vulkan loader and headers (a driver with Vulkan 1.3),
glslangValidator and 7-Zip. Put two library builds in third_party/ (they are not in git):

- SDL3 (shared) in third_party/sdl3 (include/, lib/libSDL3.so.0);
- FFmpeg 8 (static libavcodec and libavutil, with the ATRAC3 and ATRAC3+ decoders) in third_party/ffmpeg-rel.

The runtime and translator are the AntStation Toolkit's PSP layer, the submodule third_party/antstation; this
repository holds Rock Band's own parts: game/rbu.c and config/.

1. `git clone --recursive` this repository (or run `git submodule update --init` after cloning).
2. Set up your copy. This checks the disc image, keeps it in disc/ and gets the decrypted program into elf/:

   `python3 third_party/antstation/psp/tools/install.py config /path/to/your.iso ~/.local/share/rbu-native`

3. Unpack the disc's files next to it:

   `7z x ~/.local/share/rbu-native/disc/game.iso -o$HOME/.local/share/rbu-native/game`

4. `make` translates the program into gen/ and builds build/rbu (`make JOBS=8` for more parallel jobs).
   gen/ holds the game's translated code, so never publish it.
5. Run `build/rbu`. `make install` adds it to the applications menu. Saves and settings go in
   ~/.local/share/rbu-native/save.

Controls: any controller or the keyboard, with Xbox prompts. PC SETTINGS is the fourth row of the game's Options
menu, and Select/Back opens it anywhere. It has audio lag and video lag (-200 to 400 ms each) and the colour-matched
layout (B red, Y yellow, A green, X blue), which fills the game's own Customize preset. The game's Controls page
changes the rest.

## Not affiliated

This is an unofficial fan project. It is not made or endorsed by Harmonix, Backbone Entertainment, MTV Games or
Electronic Arts. The game and its names belong to their owners.

## Licence

This project's own code is public domain (LICENSE). It is built on the AntStation Toolkit (public domain). CREDITS.md
lists the other parts.
