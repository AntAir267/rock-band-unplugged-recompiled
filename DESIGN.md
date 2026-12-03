# Rock Band Unplugged native: design notes

A native Linux + Vulkan port of the PSP game by static recompilation: the Allegrex code is translated to C ahead
of time and the PSP system is replaced by native code. Bring your own disc: the repository holds only our tools
and runtime.

## Decisions

### 1. The game (the maintainer, 2026-11-06)
the disc image `Rock Band Unplugged (USA).7z`, ULUS10418, DISC_VERSION 1.00, PSP_SYSTEM_VER 5.03,
ISO sha256 6f6bcc2d...9eff62 [verified]. Unpacked: ~/.local/share/rbu-native/disc/game.iso and game/ (its files).

### 2. Getting the program
Same as the MCLR port: EBOOT.BIN is encrypted (~PSP header) and BOOT.BIN is blanked (all zero) [verified].
tools/install.py runs the maintainer's PPSSPP flatpak with a private config that has DumpFileTypes=3 and keeps the dump.
Result: ~/.local/share/rbu-native/elf/EBOOT.elf, 3,503,408 bytes, sha256 d8d43a1d...a10c72 [verified]. No
decryption code or keys here; nothing downloaded.

### 3a. On the AntStation Toolkit (the maintainer, 2026-11-18: "Yes, move it")
- The runtime and translator are now the AntStation Toolkit's PSP layer (merged from this port and mclr-native),
  pinned as the git submodule third_party/antstation (v0.1.0 -> v0.2.0 -> v0.2.2 -> v0.2.3 -> v0.3.7 -> v0.4.2) (url since 2026-11-23:
  git@github.com:AntAir267/AntStation-Toolkit.git, private). Rock Band's own parts: game/rbu.c (lag hooks and rows, Xbox prompts, Select opens PC Settings, test
  aids) and config/ (patches.py, extra_entries.txt, game.py for psp/tools/install.py). The Makefile includes
  $(ANTSTATION)/psp/psp.mk; PSP_THIRD is this repo's third_party (SDL3, FFmpeg). Fixes to shared code go to the
  AntStation chat, never into the pinned copy; a newer toolkit is a pin move plus these checks again.
- Checks against the last own-runtime build (15ead87), same keys, 90 s headless Quickplay [verified: work/move]:
  generated code 4,582/4,582 functions identical (funcs.h now declares the hooks); every count line identical;
  "Sound Unit id != 0x28" errors 2 -> 0 (MCLA's deferred ATRAC tail move); 40 of 89 frames differ, worst 0.11% of
  pixels at 3x, largest difference 27/255, none over 32 (MCLA's depth worked out in double). Vulkan validation layer:
  no messages over 60 s into a song.
- 2026-11-18: pin moved to v0.2.0 (system functions for Burnout Legends: no-network answers, module loading, YCbCr
  movies; Rock Band imports 16 of them but its route never calls them). Generated code byte-for-byte the same; the
  90 s run's 89 frames and count lines identical to v0.1.0 [verified: work/move2].
- 2026-11-18: pin moved to v0.2.2 (the write watch moved into the toolkit as psp/runtime/watch.c, removed from
  game/rbu.c; v0.2.1: disc directory listings without . and ..). Generated code the same; the 90 s route's 89 frames
  and count lines identical to v0.2.0; the Options row checked again [verified: work/move3].
- 2026-11-18: pin moved to v0.2.3 (scripted virtual controllers, RBU_VPADS; headless VPADS runs ignore real pads). The
  every-controller check (silent and resting pads present, presses split over two pads, late plug-in, unplug and replug)
  passed out of tree in the AntStation chat: 89/89 frames as the KEYS route. In tree: same code, 89/89 frames and count
  lines as v0.2.2 [verified: work/move4]. Rebindable controls: the game's own Customize preset (section 9).
- 2026-11-23: pin moved to v0.3.7 (the maintainer: "Yes, move it"). PSP changes since v0.2.3: movie fixes for Burnout (v0.3.1-v0.3.5;
  the route plays none) and a starved streamed ATRAC returning buffer-is-empty 0x80630023 (v0.3.7). Translator, game.h
  and psp.mk unchanged, so the generated code is the same. 90 s route [verified: work/r-a, work/r-b, work/route-cmp.txt]:
  on an RDNA 3.5 laptop GPU (RADV), v0.3.7 against v0.2.3: 89/89 frames identical, 0 count lines differ, 0 ATRAC errors,
  2 refused adds each. On an RTX 4070 with the Khronos validation layer: 89 frames and count lines, 0 ATRAC
  errors, 0 validation messages; frames against the RDNA 3.5 GPU differ only by rounding (worst frame 0.011% of pixels over
  32/255) [verified: farm run 20261123-091447]. tests/route90.sh and compare_routes.sh run this check on any toolkit tree.
- 2026-11-23: pin moved to v0.4.2 (the maintainer: "move to it"). PSP changes: io path guards and stat dates, sceCtrlPeekLatch, and
  an opt-in LOOP_HOOK in mipsc.py (safe points on backward branches). Rock Band leaves LOOP_HOOK off, so the generated
  code is unchanged (14 files, sha256 the same before and after the build) [verified: work/gen-hash]. 90 s route against
  v0.3.7 on the same card: RDNA 3.5 laptop GPU with the validation layer, 89/89 frames identical, 0 count lines differ, 0
  validation messages [verified: work/r-e vs work/r-b]; RTX 4070 with the validation layer, 89/89 frames identical,
  0 count lines differ, 0 validation messages [verified: farm runs 20261123-140317 vs 20261123-091447]. 0 ATRAC
  errors and 2 refused adds in every run. The AntStation chat ran LOOP_HOOK on out of tree with the same result.
- 2026-12-02: pin moved to v0.7.0, the newest public AntStation tag (asked for with the public release as parked starter
  work). PSP changes: hooks for a game's own renderer (v0.5.0, weak defaults), game shaders and GAME_CFLAGS in psp.mk,
  mipsc.py walking on past a branch into another branch's delay slot, PSP settings page up to 128 rows. Generated code
  unchanged (14 files, sha256 the same before and after) [verified: farm run 20261202-012549-029]. 90 s route on an RTX
  4070 with the validation layer against v0.4.2 on the same card: 89/89 frames identical, 0 count lines differ, 0
  validation messages, 0 ATRAC errors [verified: same run vs 20261123-140317]. On a Radeon (RADV STRIX1) against v0.4.2:
  89/89 frames identical, 0 count lines differ, 0 ATRAC errors [verified: farm run 20261202-014146-757 vs work/r-e].
- 2026-11-24: installed copy updated to v0.4.2 (the maintainer: "update the installed copy"). The app-menu entry runs build/rbu in
  this folder; the program was built on the RTX 4070 PC (sha256 610df256...) and copied in, gen/image.bin unchanged; the Nov 18
  build is kept as work/rbu-installed-20261118. A 30 s headless start on the RDNA 3.5 laptop GPU, with a scratch --user
  folder, ran to --secs and exited 0 [verified: work/inst-check].
- The submodule clones from GitHub over ssh on any PC with the maintainer's key (before 2026-11-23 it was a local folder and needed
  `git -c protocol.file.allow=always`).
- Everything below that names runtime/ or tools/ files now means the toolkit's psp/runtime and psp/tools.

### 3. Starting point: the MCLR port's runtime and translator
Copied from the Midnight Club: L.A. Remix port (mclr-native) at d309c86 (2026-10-31, main before its Midnight Club 3 graphics merge), plus
its later VFPU constant fix (327d1bd). Removed everything specific to Midnight Club: patch points, draw distance,
city and prop lists, speed blur, sea, Xbox control layout and its prompt textures, the in-game PC Settings and Quit
rows. Kept: translator, kernel (fibers), GE renderer on Vulkan 1.3, SAS/ATRAC/sceAudio, sceMpeg via FFmpeg,
saves, native dialog screens, settings file (scale, filtering, fullscreen, prompts, sharp menus/world).
SDL3 and FFmpeg builds copied from mclr-native/third_party (not committed). Env vars are RBU_* (were MCLR_*).
The runtime stays a copy, not shared code: the two ports change it independently.

### 4. The program is a fixed-address executable
Unlike MCLR's relocatable module, EBOOT.elf is ELF type EXEC: one LOAD segment at 0x08804000, file 0x35606c,
memory 0x448f44, entry 0x08804114, gp 0x08b62060, .text 0x08804030-0x08b33174 (3.2 MB), section headers kept,
.eh_frame and .gcc_except_table present (C++) [verified: readelf]. No relocations, so mipsc.py finds pointers by
scanning (Image.scan_pointers): aligned words in allocated data sections holding a .text address, and lui +
addiu/ori pairs in code building one. A false find only splits a function (falling into an entry is a tail call).
Jump tables: the lui + lo pair before a `jr` without the relocation check.
- First result: 4,188 entries (1,653 jal targets, the rest from the scans), 136 jump tables, 109 `jr` without
  a table, 93.9% of non-zero .text words reached by the walks [verified: work/cover.py]. Unreached runs are
  1,760 (175 KB); spot checks look like unused functions [guess].
- Calls to code not found end the run with "jump to unknown guest address"; the address goes in
  tools/entries.txt and the translator takes it as an entry.
- vuc2i/vc2i are encoded .s here (23 sites) but write a quad, as PPSSPP reads them; the translator used the
  encoded size and failed. Fixed.

- Pointer scan details that mattered [verified: each was a run stopping on "jump to unknown guest address"]:
  a call's register clobbers apply after its delay slot (the game registers hundreds of handlers as
  `jal register; addiu a2, a2, lo` with the pointer built in the slot); jump tables are bounded by the switch's
  own `sltiu` (else the pointer run swallows the vtables after a table); the table's lui is only taken if the
  base register isn't rewritten in between (except `addu base, base, index`).
- A guessed entry inside a bigger function can pull code from below the entry into its C function (a branch
  back past the entry); the function then starts with `goto L<entry>`. 47 such functions at first.
- .init and .fini (either side of .text) count as code: crt0 calls _init at 0x08804000.

### 4b. Runtime behaviour learnt from this game
- Device names come upper case ("DISC0:/PSP_GAME/USRDIR/FAT"): io.c lowers the device part.
- Data the FAT points at is opened as raw sector runs: `disc0:/sce_lbn0x94500_size0x1b800`. Plus the UMD file
  ioctls (0x01020001/6 start sector, 0x01020004 position, 0x01020007 size, 0x01010005 seek), as PPSSPP has them [guess:
  command meanings from memory of PPSSPP, check if reads go wrong].
- Display lists and flips go through a 64-entry command ring at 0x08c289b4 (+0x220 count, +0x224 read index, +0x228
  lists in flight; entries at +0x20, 8 bytes: type 0 list, 1 flip to arg, 2 wait until arg isn't shown, 3 counter)
  [verified: ring dumps and probes, runs r25-r30]. It is worked through, inlined, in ~75 functions, in the vblank handler
  (0x089064f0) and in the GE finish callback (0x089066fc, only for finish id 0x1111), always with interrupts suspended
  (sceKernelCpuSuspendIntr / ResumeIntrWithSync). A flip waits for no list in flight.
  Lists run at once here, so the finish callback must not run inside the code that queued the list: it is held until
  interrupts are enabled again and no interrupt handler is running (ge_deliver_callbacks: after EnQueue, at
  CpuResumeIntr, at each scheduler poll). Run inside, the callback worked the ring under the queuing code and they
  skipped every flip between them. Lists queued from inside a GE callback run after the current one.
- The boot splash is drawn by the CPU at 0x088044f0 in main RAM (inside .text, overwriting boot-only code) and shown
  with SetFrameBuf(0x088044f0, 512, 8888) before the main thread starts.
- The vblank handler reads the clock; the clock calls poll for interrupts. Interrupts no longer nest from a handler.
- Free memory queries (sceKernelMaxFreeMemSize) size the game's heap: answering 0 crashed at guest 0x360.
- Interrupt state is per thread (a thread that blocked with interrupts suspended stopped all timers), and no thread
  switch happens inside an interrupt handler (one that woke a thread from the GE finish callback left everything
  running "in the interrupt" with time stopped) [verified: runs s3, s5].
- Songs: each song is five mono ATRAC3 stems (192-byte packets, whole-file loop, sample offset 1171), streamed through
  small buffers (0x1a80, 0x1a00, 0x1900 bytes: not whole packets) by the game's thread bbe_atrac3_decode, which reads
  them out of the scrambled .ATM itself. sceAtrac streams as a PSP (and PPSSPP's AtracCtx2) does: packets from the data
  offset, wrap to 0 when the next packet won't fit, the first fill's partial last packet moved to the start. The game
  reads into the offered space asynchronously and adds it after the next decode. An add bigger than the free space is
  refused (0x80630018). When a song starts, the refill thread still holds a read it did for the previous music on the
  same ID (2,212 bytes on stem 0, 384 on stem 2, 112 on stem 3) and adds it first thing with nothing written; accepted,
  that stem decoded nothing for the whole song. A stream's first add must have changed its bytes since SetData, else
  it is refused [verified: RBU_ATRAC_WATCH runs s23-s26; 3 decode errors in a whole song after, 1,400 before].
  Tried and dropped: a plain ring over the file, a trimmed first fill, decoding from a host copy of the file.
- Test aids for audio: RBU_WAV=file (every channel, mono widened), RBU_ATRAC_DEBUG=1 (bad packet counts per stream),
  RBU_ATRAC_WATCH=id (stream calls of one stem during a song, with the buffer bytes changed between them).
- New kernel calls: sleep/wakeup with pending wakeup counts, message pipes (ring buffer, wait modes 0 and 1),
  thread status queries, event flag poll/clear, volatile memory at 0x08400000 (4 MB, below the game).

### 6. Lag calibration (the maintainer, 2026-11-18: "an in-game option to control the -ms to account for different screens", then
"negative lag" and "separate audio/video lag")
- PC Settings rows "Audio lag" and "Video lag", each -200 to 400 ms in 5 ms steps (left/right, held repeats), saved as lag=
  and vlag= in settings.ini; 0 is the original. They mean how late the player hears the music and sees the picture, as in
  Rock Band's own calibration. Negative values are for a setup quicker than the PSP the game was timed on.
- Audio lag A: the judging runs A later against the audio clock. Video lag V: everything drawn to the music is drawn
  V - A ahead, so the picture as seen lines up with the music as heard. Equal values draw as the original.
- Hooks (PATCH_AFTER in tools/mipsc.py), all in the per-frame poll f_08af608c [verified: disassembly; RAM diffs, runs t3/t6]:
  - 0x08af6e9c and 0x08af6ebc: the song time (from the audio, 0x08b7cf70) passed in $f12 to the note judging
    (f_08a9f600) and the phrase and bar tracking (f_08af5ab4): minus A.
  - 0x08af6eb8: the song seconds (that time x 0.001, stored at +0x284) the highway is drawn from: plus (V - A) / 1000.
  - 0x08af6cec: the player object's time (+0x658, kept at 0x08b7ba50) the venue, camera and band follow: plus V - A.
- Checks, both with no input and RBU_LAG_FROM=2750 so runs pick the same random song:
  - Audio 500: every miss counted exactly 500 ms of song time later (miss 7: 18,845 -> 19,345; miss 12: 21,297 -> 21,797)
    [verified: runs lagf0/lagf500].
  - Video 250: the highway at frame 3900 matches the original's at 3915 (15 frames = 250 ms ahead), misses unchanged
    [verified: runs vlag0c/vlag250b frame strips]. Test values must not be multiples of the note spacing (the intro's
    notes are 500 ms apart, so a 500 ms shift looked like none).
- Dead ends: shifting only the judging call's argument left the phrase logic on the old time (a missed song failed 189
  frames later for 500 ms, not 30); shifting the time at its load also moved the song seconds, so the picture; the
  +0x658 time alone moves the venue but not the highway.
- The judging poll also runs in the menus (their music is a song), so "in a song" can't be told from it.
- The game's Options screens (Controls, Audio Settings, Other Options) are fixed scenes in UI_1.STR, not a list the code
  fills, so PC Settings opens with Select/Back (Backspace) anywhere, the overlay of GAME-GOALS' fallback. The game keeps
  running underneath: pause a song first. Test aids: RBU_LAG_MS, RBU_VLAG_MS, RBU_LAG_FROM, RBU_MISS_LOG,
  RBU_WATCH_ADDR=a,b, RBU_RAMDUMP=dir (RAM every 60 vblanks from 3600 to 4200), RBU_TIME_CALLERS.

### 7. Xbox button prompts (the maintainer, 2026-11-18)
- All PSP button icons (menu prompt bars, the highway's strike line) come from one 128x64 sheet, hash 0x9e01a74dcc198a70
  [verified: RBU_TEX_DUMP through menus and a song, run tex]. ge.c xbox_glyphs redraws its face buttons in the sheet's own
  colours (clear ground, 134-grey rim, dark disc) as Xbox A/B/X/Y in their colours (cross A, circle B, square X, triangle
  Y, as the pad is mapped), and writes LB/RB on the R and L shapes. START and the D-pad icons stay.
- The texture dump writes every pixel opaque: the sheet's grey ground is really clear (redrawn opaque it showed as grey
  squares on the highway).
- PC Settings "Button prompts" switches back to the PSP's. Not changed: the How to Play pictures of the PSP itself.
  Checked by frame shots of the main menu, song select and the strike line [verified: run xb2].

### 8. PC SETTINGS row in the game's Options menu (the maintainer, 2026-11-18)
- The Options screen (CONTROLS, AUDIO SETTINGS, OTHER OPTIONS) is a scene loaded whole from UI_1.STR as a memory image:
  write watches on its row count and text fields saw no code writing them [verified: runs opt3, opt5]. Its data also has
  a fourth text row, CREDITS (72 px down, string 607), and a fourth row component option04, both hidden in the US game;
  its list of rows holds 3 with room for 4 [verified: RAM dumps with the cursor on each row, runs opt/opt4].
- game/rbu.c options_row_tick: finds the scene through *0x08b76284 (the loaded scenes' table; roots of class 0x08b35008
  from +0x80) by its object names (Credits, AudioSettings, OtherOptions, option04; objects from *(root+0x164) to
  *(root+0x168), name at +0x10). While it shows (float at root+0x3bc is 1.0; the rows' 0x4000 flag stays set after
  leaving, so X on the main menu opened the page until this was used [verified: run opt9]), the Credits element gets the
  visible rows' flags (+0x64, +0x100), the text PC SETTINGS (+0x198, +0x170 length + 1, +0x194 width 121), and option04
  joins the list as its fourth row (a row record like the game's: {1, 1, 4, data} -> [entry] -> {component, 1}). The
  game's own cursor, wrap-around and yellow highlight then cover it; X (or Start) with the cursor on row 3 opens PC
  Settings instead of anything the game would do. Select / Back still opens the page anywhere.
- Checked by frame shots [verified: runs opt6, opt7, opt10]: the row in the game's font; Up from CONTROLS wraps to it;
  X opens the page; B closes it back to Options; leaving and re-entering keeps the row; X on the main menu enters
  Options. Not checked: the other languages (the row reads PC SETTINGS in each).
- Test aids added: RBU_WATCHW=addr,vblank (write watch, now the toolkit's watch.c: logs the host code writing addr, covering the uncached mirror
  and stores up to 16 bytes wide; addr2line on the logged offset gives the translated guest function and line),
  RBU_RAMDUMP_AT=v1,v2 (RAM at those vblanks).

### 9. Rebindable controls: the game's own Controls page (the maintainer, 2026-11-18: "Yes, do it")
- Options > Controls has five presets (Default, Cold Shoulder, Dark Malafeew, Lower Arc, Customize; LB/RB switch them).
  Customize gives every button row arrows to choose its function (track switch left/right, the four notes, overdrive,
  unassigned): D-pad up/down picks the button, left/right its function, X restores the default, A confirms. Every
  controller button and keyboard key reaches the game as a PSP button, so this covers both; the rows show Xbox icons.
- Checked [verified: runs ctl3, ctl3b/ctl5]: Customize, five Downs to the A row, Right made it unassigned, A saved
  SETTING.SAV (savedata log); reopening Controls showed it; a new process with that save opened Controls on Customize
  with A still unassigned. Nothing built: the game's binding system already does what the rule asks.
- Not checked: playing a song on a custom layout (the game applies its own binding; no port code involved).
- With a save present the boot route skips How to Play: the main menu is up at about vblank 1150 (route in ctl5).
- Colour-matched buttons (the maintainer, 2026-11-18: "make it a quickly selectable optional layout"): a PC Settings action fills
  the game's Customize preset with B red, Y yellow, A green, X blue, LB/RB and D-pad left/right track switch, D-pad
  up/down overdrive, and selects it (game/rbu.c colour_layout_apply). Presets are applied by the game's UI script (a
  native "set setting" per button from UI data, f_088a7fa0 called through the script natives at 0x088a0108), so a sixth
  preset would mean editing script data; Customize is the game's own slot for this. It writes the live settings save
  (*0x08b77424, SETTING.SAV image: +0x69c4 preset, +0x69c8 ten actions) and the active table (0x08b5a500). It replaces
  whatever was in Customize. Checked [verified: runs col, col2, col3]: the Controls page shows Customize with the colour
  layout (the PSP picture's buttons recoloured too); confirming saves it (SETTING.SAV preset 4 and the ten actions); a
  song started after applying it plays with the active table set to the layout. The strike line showed no button icons in
  that song (with Default it shows them) [guess: the game shows those hints for built-in presets only].

### 5. Imports
35 libraries, 324 functions. New against MCLR: sceDmac, scePspNpDrm_user (EDAT files: the disc's
USRDIR/CANARY.EDAT, and bought songs), sceHttp, sceSsl, sceNet*, sceNp, sceNpAuth, sceNpService,
sceNpCommerce2 (the PSN Music Store, offline since the PSN store closed for PSP: these answer "no network").

## The disc (USRDIR)
- MUSIC/<SONG>/: <SONG>.ATM (the song: 56-byte header, magic 0xad5b57c0, then 5 equal tracks, ABC.ATM 5 x 0x1be310
  [verified: sizes add up]; track data looks scrambled [guess]; likely one per instrument, decoded through mono-output
  sceAtrac (SetMOutHalfwayBuffer) and muted on a miss [guess]), <SONG>_PREVIEW.AT3 (RIFF
  WAVE, ATRAC3, 44.1 kHz stereo), BEATMATCH.STR (the chart). 55 folders: 41 songs with previews and T01-T15
  (training) [verified: listing].
- STREAMS/*.STR: venues (ARENA_*, BIG_CLUB_*, SMALL_CLUB_*, THEATRE_*), WORLDMAP, ANIMS_0-2, COMMON,
  GLOBAL_BINARY, JUKEBOX, ROCKERMAKER, TUTORIAL_ROOM. UI/UI_0-2.STR, PRESET/0-15.STR.
- FAT: 16 KB table of 16-byte entries (hash, offset, size?) [guess]. TEXT/*.TXT (45), TEXTURES/*.PNG (54),
  SOUNDS/*.BNK (71), MOVIES/BBE_LOGO.PMF and RB_CREDITS.PMF.

## Testing
As in MCLR: `--test` virtual clock, `--headless`, `--secs N`, `--hang N`, `--shot-every N DIR`, `--user DIR`,
RBU_KEYS="frame:buttons,..." (PSP hex: X 4000, O 2000, START 8, up 10, right 20, down 40, left 80),
`--trace`, RBU_VK_VALIDATE, RBU_VK_SOFTWARE, RBU_MONKEY=seed, `--prof FILE`, `--data DIR`.
Rhythm timing matters here more than in a racer: audio position against the game clock must be checked with
numbers (RBU_WAV capture, note-hit timing logs), not by ear alone.

## Progress
- 2026-11-06: disc unpacked, program decrypted, runtime forked and cleaned, translator handles EXEC. First build.
  Boots: loads its global data, text and UI pack 1, then shows the Autosave question (run r31: 60 flips a second,
  3x render, right fonts and art). With scripted X presses (run r32/r33): EA logo, How to Play, main menu, Tutorials,
  Lesson 1, the note highway with four tracks. Audio flows (RBU_WAV: mixer channel all run, music channel from the
  lesson, real peaks); FFmpeg logged 6 "Sound Unit id != 0x28" ATRAC3 errors [guess: packet alignment at a loop or
  ring wrap]. Mono-output and halfway-buffer ATRAC calls added. `make install` puts it in the app menu.
  Then (same day): Quickplay works end to end (route in work: X x5, X Quickplay, Down+X "Learn to play? No", X x3):
  song list, difficulty, Livin' on a Prayer with band, venue, notes and solos; all five stems decode; with no notes
  hit the song fails at 55% and Retry restarts it. work/song-livin-on-a-prayer.wav is a minute of its audio.
  Open: the maintainer's play-test (note timing against the audio is unchecked), controls for notes
  (PSP: d-pad left/up red/yellow, triangle/circle green/blue, L/R track switch), Xbox prompts, the PC Settings row
  in the game's Options, Music Store / network calls (dead PSN: answer "no network"), CANARY.EDAT/DLC, movies.
- 2026-12-02: PARKED (PSP work is parked; the maintainer asked for this port to be published as unfinished starter work).
  The public copy is made by tools/export_public.sh (AntTools' publish/export.py, antstation profile, DESIGN.md scrubbed)
  as a fresh-history repository with the public AntStation as its submodule at the pin's public tag. This repository stays
  the true copy. To resume: move to the newest AntStation tag and run tests/route90.sh on an AMD and an NVIDIA card (compare
  with tests/compare_routes.sh); then: it is super laggy when played (the maintainer, 2026-12-03; cause not found), then
  the open items above (career/tour, custom-layout
  strike-line icons, other languages).
