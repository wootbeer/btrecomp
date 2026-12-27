# Status

The project's working log, newest first, as "rounds" (the same format as
the sequel's port, [btgarecomp](https://github.com/wootbeer/btgarecomp)'s
STATUS.md, which this project refers to often: the two games share an
engine). PROGRESS.md has the short version.

# Log

## 2026-12-26: 0.1.7

Release 0.1.7, the first with an Android APK: rounds 39 to 48 (.rtz packs, the mod installer, flames and
fireballs), the crash reports, and a check of everything since 0.1.6. The Android app is tested on
one device, the Retroid Pocket 6. Its release APK is built here unsigned and signed by the owner,
whose key never leaves their PC. Published 2026-12-26 with the Windows, Linux and Android
files. The APK's signing certificate, which every update must match: CN=BattleTanx Recompiled,
SHA-256 6e7016231a631b0cd7bff6cb881852c2e0cff4b00c31a15454a3743ba4b924e4.

The check found two of the same fault, fixed: `path::string()` throws on Windows for names outside
the system's code page, in the mod installer's error messages (`lib-patches/RecompFrontend/0018`)
and in the "couldn't write portable.txt" message (`command_line.cpp`). Not tried on Windows.

Checked with the packaged Linux build: the installer's zips from round 43 (same results) and broken
mods with Japanese names; shooting walls and tanks exploding; .rtz packs off, on and reordered; a
first start with no settings; a crash report from an abort.

Known, left alone: plume 0003 (Vulkan memory model) isn't needed here, but does no harm.

## 2026-12-26, round 48: the flames for real (the camera's tag replaced theirs); timing experiment dropped

**Flames.** Owner, with round 47's build: the flames on walls still swap; the rest looks good.
Round 47 checked that each flame was given an ID, not that RT64 used it. RT64 takes the matrix
group that's current when vertices are drawn, not when the matrix is loaded, and the flames load
their matrix, then the camera (a projection load, tagged by our hook with the camera's address),
then draw: every flame had the camera's ID. A projection load doesn't change the object, so it's no
longer tagged (`btx_interp_float_matrix`, with the gSPMatrix flags as a new argument).

Checked inside RT64 (temporary log of each transform's tag at its matrix load and at its draw):

| | wrong tag | frames with flames sharing an ID | paired with another flame |
|---|---|---|---|
| shooting walls, before | 996 of 227932 | 203 | 9 |
| shooting walls, after | 0 of 223196 | 0 | 0 |
| tanks exploding, before | 332 of 172004 | 0 | 0 |
| tanks exploding, after | 0 of 173992 | 0 | 0 |

The other wrong tags (284 in each run) were draws meant for automatic matching. Shared with PC.
Btgarecomp's hooks may have the same mistake; not looked at.

**Confirmed** on the Retroid (owner): the flames are fixed. No crash; steady 30 fps after the
first 20 s, same settings as before (bloom Low, MSAA 2x).

**Timing.** The Retroid's third log: 91.5% of the screen's frames shown the new way, 92.0% the old;
94.2% and 95.4% even. No gain in three logs, so plume 0013, rt64 0027 and 0028 and the test option
are removed (in Git before this round). What it did show, with steady play: about 6% of frames
aren't rendered, spread over several reasons, and 11% of game frames are too slow for all four, so
less work per frame (bloom off, no MSAA) is what would help at 120 Hz, not other timing.

## 2026-12-26, round 47: flames on walls and flying fireballs swapped places; the timing test, again

**Flames** (owner: small flames on a wall that was shot jitter or swap positions; explosions moving
through the air flicker). Reproduced on the desktop by shooting walls and ramming tanks, with
temporary logs:

- The small flames (`func_8010BFDC`) are each drawn through the same scratch float matrix on the
  stack (0x8014B0B0), up to 8 loads a frame, so all were on automatic matching, some 3-8 units
  apart. Now each has an ID from its own object ($s4). Shooting walls: 1280 pairs of frames, 10
  flames, every one kept its ID, none moved, nothing left on automatic matching.
- Effect sprites (fireballs, smoke) were paired by position (rounds 8, 11). In one scene of
  exploding tanks that paired 11 with another one's; shooting walls, 0. Now they're known by the
  object that queued them (hooks in `func_800830DC`, `func_80084F90`, `func_80080910`); all draws
  had one. Shared with PC. Not seen at a display rate yet: the owner's to check.

**Timing** (Retroid, round 46's test build, about 90 s): the new way showed 89-93% of the screen's
frames, 94-96% even; the old 92-93%, 96-99%. So round 46's change did not help on the device, and
its simulation was wrong. Not known why; it assumed evenly slow frames. RT64 sharing its pictures
between drawing and presenting was simulated too and doesn't explain it. rt64 0028 now also counts
why frames weren't rendered, every 30 s. Still off in normal builds; drop plume 0013 and rt64
0027/0028's rule if the next log doesn't show how to make them better than the old timing.

## 2026-12-26, round 46: Android, in-between frames dropped too early (test build)

The Retroid's log from round 45's test build (Auto, MSAA 2x, Display 120 Hz, about 2 minutes), after
the first 30 s: old timing 9.4% of frames shown too long and 85% of the screen's 120 a second
shown; by refresh 6.4% and 90%. None too short. So better by refresh, but the drift (1.5% in round
45's simulation) isn't the main cause: frames are missing.

**Cause** (simulated; it gives the device's numbers with 6 ms a frame and 2 ms more for the first):
RT64 draws the four in-between frames one after the other and skips one as soon as the ones before
took longer than their share, so a slow first frame costs the second though all four fit (25-27 of
33 ms on the device).

`lib-patches/rt64/0028`: skip only when the frame no longer fits in the game's frame, while the
timing by refresh is on (it has the slack to show a late frame on time). Simulated: 88.7% of frames
shown becomes 99.8%, uneven 6% becomes 0.1%. When a frame takes 8 ms or more it helps little.
How in-between frames are matched and blended is unchanged. plume 0013 also logs the share shown.

Still off in normal builds; the test build takes turns between everything old and everything new.
Checked: desktop and Android build, desktop runs (unaffected). Next: the Retroid's log.
Open: the hitches of up to 0.33 s in the first 20 s; explosions flying through the air flicker.

## 2026-12-26, round 45: Android, frames timed to the screen's refreshes (off, being compared)

Owner, on the Retroid with Auto, MSAA 2x and Display: ok, but could be better overall; no new
jitter wanted, and the only flicker left is some explosions that move through the air (separate,
not looked at here).

Android has no present wait, so RT64 times in-between frames by when it submits them: one period
after the last, plus a little each time. That drifts against the screen's refreshes. In a
simulation at 120 Hz about 1.5% of frames were shown a refresh too long or short, though the
average rate is right; asking for a refresh for each frame left none to 0.01%, with 3, 4 or 5 swap
chain images and up to 9 ms more delay (none with 3 images). A simulation, not the device.

- `lib-patches/plume/0013`: picks a refresh for each frame (VK_GOOGLE_display_timing) from when
  frames were really shown; falls back to the old timing without a recent report.
- `lib-patches/rt64/0027`: the present queue uses that time if there is one.
- Which frames are drawn, and how they're interpolated, is not touched.
- **Off** in normal builds. `./gradlew assembleDebug -PbtxComparePacing` makes a test build that
  takes turns, 15 seconds each, and logs every 30 s how evenly frames were really shown ("[Pacing]").

Checked: desktop and Android build, the desktop game runs (it keeps its own timing). Not yet run on
a device. Next: the Retroid's log; on for good only if the device's numbers and the owner agree.

## 2026-12-26, round 44: Android on the Retroid Pocket 6; graphics settings in the log

First device run (Snapdragon 8 Gen 2, Adreno 740, driver 0x802a4035, Android 13): the game runs,
no crash; built-in and Xbox controllers; the pipeline cache and performance hints work. The owner
finds the performance could be better. From the shared log:

- The game holds 30 fps (its own rate), no thread over 12% of a core.
- With Framerate on Display the renderer wants a frame every 8.3 ms (120 Hz). It took 11-24 ms for
  long stretches (GPU 7-24 ms), so in-between frames were dropped; later in the same run 8.3 ms
  (GPU 3 ms), after a setting changed that makes RT64 queue its shaders again.
- The renderer waits for the GPU before the next frame, so CPU and GPU time add up.

The log didn't say which settings each stretch had: `src/game/perf.cpp` now logs graphics.json
when it changes (checked on Linux). Next: the owner's log with it, to see what costs the most.

Rounds 42 and 43 on Windows (owner): Install Mods, the texture packs and the Japanese file name
work, with test packs made here.

## 2026-12-24, round 43: the mod installer stays in the mods folder (from millianhero)

- **Security:** recompui's installer joined a zip entry's full name to the mods folder, so a zip
  with "../../x.dll" or an absolute path wrote outside it. `lib-patches/RecompFrontend/0018` (after
  millianhero's 0033) uses only the name after the last "/", "\" or ":", skips folders and "._"
  files, and refuses a second file of the same name. Unlike millianhero's, upper and lower case
  count as the same name, as on Windows. Mods in a folder inside a zip now install; they failed.
- **File dialogs:** RT64 and `src/main/main.cpp` called `NFD_Quit()` even when `NFD_Init()` had
  failed. With the D-Bus portal dialogs that aborts without a session bus. This project's Linux
  build uses the GTK dialogs, whose NFD_Quit does nothing, so it wasn't affected; fixed anyway
  (`lib-patches/rt64/0026`, millianhero's 0034, and main.cpp).

Checked on Linux with a small program around the installer's own source, old and new: zips with
"../../", absolute, "..\" and "C:" names, a normal one, one with a folder, "._" and Japanese names,
and one with repeated names. The old one wrote outside the folder, the new one never did. The
dialog code with the portal backend and no bus: the old one aborts, the new one quits. Not tested:
Windows, Android on a device, the Install Mods button itself.

## 2026-12-24, round 42: RT64 texture packs (.rtz) load (from snprecomp)

Found in Sin and Punishment Recompiled (its commit 086ed83), and the same here: recompui can load
.rtz packs and the Mods tab's installer accepts them, but the project has to register the format
with librecomp and didn't. The old build printed "Skipping non-mod red.rtz" and listed nothing.

- `src/main/main.cpp`: `register_texture_pack_type()` registers the content type (rt64.json,
  toggled at runtime) and the rtz container (no mod.json needed) before `recomp::start`. An .nrm
  with an rt64.json should get its textures too (not tried).
- `lib-patches/N64ModernRuntime/0001` (snprecomp's 0003): a pack without a mod.json is named after
  its file, in UTF-8, there and for its settings file. On Windows `stem().string()` throws for
  characters outside the system's code page, which could stop the game starting.

Checked headless on Linux with made-up packs of flat colours over the title picture's 100 tiles
(hashes from a gdb breakpoint on `RT64::TextureCache::queueGPUUploadTMEM`): listed in the Mods tab;
textures replaced; off and on in the running game; with two packs over the same textures the
higher one wins, by the saved order and after dragging, both ways; a Japanese file name; an .nrm
(a manifest only, no code) loads as before. Not tested: Windows (where the file name fault is),
an Android device, Install Mods' file picker, an .nrm with code, a real pack.

## 2026-12-22, round 41: Android: performance hints (from warecomp)

Owner: bring over Worms Armageddon's (warecomp) speed-up for slower phones. `src/game/perf.cpp`
is warecomp's, called once per game frame from `btx_interp_frame_base`, with a 30 fps target
(33.3 ms) instead of 60: Android's Performance Hint API (Android 13+, looked up at run time)
covers the threads that used at least 2% of a core; where hint sessions fail, those threads are
kept on the fastest cores. Every 10 s the log gets the frame rate, longest frame and busiest
threads (tag `[BTX]`). Android only; nothing on PC.

Checked: switched on for Linux temporarily, the log showed 24-29 fps on lavapipe (this sandbox's
software GPU) and the busiest threads, so the hook runs once per game frame; the hints and fast
cores can't be exercised here. Desktop and the debug APK build. Untested on a phone.

## 2026-12-22, round 40: Android: Samsung, Mali and other phone fixes from the other ports

Owner: warecomp and snprecomp have Mali and Samsung fixes; make sure this port has them. Both
use the same library commits as this project. Compared patch by patch with warecomp (which has
all of snprecomp's and the sequel's device fixes):

- plume: warecomp's whole series replaces round 39's five (the same patches, plus the Mali-G52
  shaders without non-uniform indexing and the log of its limits, the present-wait check for
  Android 12, and the saved pipeline cache).
- rt64 0021-0025: the Galaxy S24 Ultra framebuffer shaders retried without a storage format,
  the GPU summary for crash reports, the message when the GPU can't draw the game (Mali-G52),
  frame timings in the log, Render to RAM off on older Adreno drivers (Moto G60).
- RecompFrontend 0017: lighter graphics defaults on Android for new installs.
- `src/main/crash_handler.cpp`: catches SIGABRT, adds the GPU and the host call stack
  (`_Unwind_Backtrace`), as snprecomp.

Not needed here: warecomp's Xbox controller mapping fix (no community controller list is
loaded). Not taken yet: warecomp's Android performance hints (`perf.cpp`).

Checked: all 54 library patches apply in order; the desktop build plays and its log shows the
new descriptor indexing and limits lines; SIGABRT sent to the running game writes crash_log.txt
with the GPU line and the host call stack; the debug APK builds and has the new code. Untested
on a phone.

## 2026-12-22, round 39: Android build, step 1

Owner's request: start the Android build, like the other ports. The sequel's
Android port (wootbeer/btgarecomp, branch `claude/modest-ramanujan-s0wyga`,
which runs on the owner's Retroid Pocket 6) is brought over: the two games
share their engine and the exact RT64, N64ModernRuntime and RecompFrontend
commits, so its library patches apply unchanged after ours. Details, the
patch table and what to watch on a device: `android/PLAN.md`; setup and
Android Studio steps: `android/README.md`.

- `android/`: the sequel's Gradle project, app id `io.github.wootbeer.btrecomp`,
  version 0.1.6 (versionCode 1), BattleTanx's icon, SDL 2.32.10's Java
  sources unmodified, no internet permission (no netplay here).
  `btx.sdl2SourceDir` (local.properties) builds SDL from a local copy, for a
  machine that can't reach GitHub's release downloads (this sandbox).
- Library patches after ours: N64Recomp 0001 (ARM64 float-to-int as on x86),
  plume 0003-0007, rt64 0012-0020, RecompFrontend 0010-0016. Not netplay's.
- `src/android/`, `include/btx_android.h`, `cmake/Android.cmake`,
  `cmake/CrossCompile.cmake`, `cmake/android/`, root `CMakeLists.txt`:
  as the sequel, with its netplay CHAT button left hidden.
- `src/main/`: Vulkan fullscreen window, Touch Controls tab, touch input for
  player 1, the Android launcher (Change ROM, no Add to Steam), no Restart,
  app storage instead of portable mode, aarch64 registers in crash reports.
  `.gitmodules`: N64ModernRuntime `ignore = dirty` (the N64Recomp patch).

Checked here: the desktop Linux build configures (44 patches applied),
links and plays the intro; `gradlew assembleDebug` builds the debug APK
(18 MB: libmain.so with the recompiled game, libSDL2.so, assets, 24 license
notices; the ROM check passes), and every Java native method has its
function in libmain.so. Not run on a device yet.

## 2026-12-11: 0.1.6

Release 0.1.6: rounds 35-38 (Restart reads the program's path at startup;
the About tab; DS4Windows no longer crashes the game on launch; the gap
check: Add to Steam with artwork, the Graphics API option, F1/F10/F2 menu
keys, and cleanup). Confirmed by the owner on Windows.

## 2026-12-11, round 38: gap check against the other ports; cleanup

Owner: a quick gap check, especially for the added features, and cleanup,
to make the next update worth more.

**Compared with the sequel's port and snprecomp** (README feature lists,
their frontend patches and STATUS):
- Ported:
  - **Add to Steam** in the launcher (`src/main/steam_shortcut.cpp`,
    `include/btx_steam.h`, the sequel's round 206 unchanged but for the
    names). The launcher is now ours (`launcher_init`): the frontend's
    entries with Add to Steam before Exit. Artwork: the owner's two
    SteamGridDB picks (full-size grid files of the thumbnails sent), a
    square cover (1024 x 1024 PNG) and the N64 box art beside a Nintendo 64
    panel (460 x 215 JPEG, so scaled up for the 920 x 430 capsule and the
    1920 x 620 hero, which pads it with a blurred copy). Tested from the
    fake Steam folder: all three pieces written at Steam's sizes. Tested with a fake Steam folder holding another game's
    shortcut: kept; ours added, then updated on a second run with no
    duplicate; the old file kept as `shortcuts.vdf.btx-backup`.
  - **Graphics API option** (`lib-patches/RecompFrontend/0006`, the
    sequel's 0016): the frontend's hidden option shown.
  - **Menu keys** (`0007`-`0009`, the sequel's 0018-0020): F1 and F10 open
    and close the menu like Escape, F2 opens it on the hotkey tab (Cheats,
    set in `cheats_config.cpp`), F1 after F2 keeps that tab. All four apply
    in order after our 0001-0005.
- Not needed or not ported: Steady Distant Scenery (the sequel's blinking
  buildings; here the game drops almost no scenery and the fog-line
  flicker was RT64's depth clip, round 28); netplay and its frontend
  patches (0017, 0021); Lossless Scaling frame generation; sound packs;
  separate music and effects volume (snprecomp); 4-player widescreen
  (bigger work, listed in PROGRESS.md).

**Cleanup:**
- No warnings left in our own code: unused hook parameters in
  `view_distance.cpp`; `std::filesystem::u8path` (deprecated) in
  `command_line.cpp` replaced by the narrow path constructor, which on
  Windows also reads the system code page argv is in (a non-ASCII `--rom`
  path was misread as UTF-8).
- PROGRESS.md rewritten for where the port stands; BUILDING.md's x64 note
  has the link error the owner hit and the `Launch-VsDevShell` fix; README
  and comments in `main.cpp` updated.

Checked here: the configure applies all nine frontend patches; the
frontend library and every file in `src/` compile. The game itself can't be
linked here (no ROM in this container).

## 2026-12-11, round 37: DS4Windows no longer crashes the game on launch

From trwrecomp (PaxDino's issue 7): on Windows, with DS4Windows running and
HidHide not hiding the real PS4/PS5 controller, the game closed on launch.
SDL's HIDAPI PlayStation driver opened the controller DS4Windows already
held; setting `SDL_JOYSTICK_HIDAPI_PS4=0` and `..._PS5=0` fixed it for the
reporter.

`avoid_ds4windows_conflict()` (`src/main/main.cpp`, Windows only), called
in `create_gfx` just before `SDL_Init`: if `DS4Windows.exe` is running
(`CreateToolhelp32Snapshot`), both hints are set to 0 for this run and a
line is logged. Without DS4Windows the HIDAPI driver stays (rumble, gyro,
light bar); environment variables still override the hints.

The same report's second point, stdout and stderr redirected to one log
file overwriting each other, doesn't apply: this port doesn't redirect
them to a file (only to the console, for `--help`).

Linux compiles (the new code is Windows only); not built on Windows here.

## 2026-12-10, round 36: About tab

Owner's request: a simple About page with the credits, "by wootbeer" and a
link to their GitHub.

`src/main/about.cpp` (`btx::config::add_about_tab`, registered after the
Mods tab): a scrolling page with the name and version, "By wootbeer" with
**GitHub** (github.com/wootbeer) and **Project Page** (the repository)
buttons that open the browser (`SDL_OpenURL`), the credits from README.md
plus the bundled fonts, and a note that this is an unofficial fan project
needing the player's own copy of the game.

New container: the submodules and the Linux build libraries were set up
again; the ROM isn't here, so the game can't be linked or run. about.cpp
and main.cpp compile. **Confirmed by the owner** on Windows (with round 37's
build).

## 2026-11-22, round 35: Restart reads the program's path at startup

From the warecomp port of Restart (via snprecomp): spawning
`/proc/self/exe` names the new process "exe". Round 34 already spawned the
resolved path, but read the link when Restart was pressed; once the file is
replaced while the game runs (a rebuild or an in-place update) it reads
"... (deleted)" and the relaunch fails. It's now read in `install()` at
startup, as in their fix. Checked here: Restart, then `pgrep -a
BattleTanxRecom` lists the new process with the same command line and
nothing is named "exe".

## 2026-11-22: 0.1.5

Release 0.1.5: rounds 32-34 (portable by default and command-line
options; enemies keep their normal range at farther draw distances; the
Restart button). All confirmed by the owner.

## 2026-11-22, round 34: Restart button

Owner's request: snprecomp's Restart button (its round 12).

- `lib-patches/RecompFrontend/0005-restart-button.patch` is snprecomp's 0023
  unchanged (it applies on our 0001-0004): `recompui::set_restart_callback`
  adds a Restart icon (`icons/Reset.svg`, already in our assets) between
  Quit and Close in the menu's header, asking first once the game has
  started, and a middle Restart choice in the quit prompt (also Alt+F4 or
  closing the window).
- `src/main/restart.cpp`: the callback quits as Quit does; right before the
  process ends (the end of `main`, or a quiet shutdown fault in
  `src/main/crash_handler.cpp`) the game starts again with the same command
  line and working folder (`CreateProcessW`, or `posix_spawn` of the
  resolved `/proc/self/exe` so the process keeps its name). snprecomp ends
  every quit after 3 s with a watchdog; here only Restart arms one (5 s),
  so Quit is unchanged.

Checked here: the menu shows the button; pressing it asks, and Restart
closed the game and started a new one with the same `--game btx`, which
reached the intro.
**Confirmed by the owner** on Windows.

## 2026-11-22, round 33: enemies keep their normal range at farther draw distances

From the sequel's port (btgarecomp round 227): with a long Draw Distance,
gun turrets opened fire from much farther away, because their range comes
from the draw distance.

Every reader of the draw distance (0x80125858, square at 0x801C9174) was
sorted. Drawing: the culling functions, `func_80083394`'s far plane, and
`func_8010BFDC` (an effect drawer; its `func_8008332C` test). Game logic,
both scaled by the option until now:
- `func_800A1170`: picks the nearest target within range^2 = distance^2 x
  0.92 (`0x80072C7C`, the sequel's constant), storing it at +0x2E (0xFF for
  none). Called from `func_800A1408`.
- `func_800DDC68`: a range of distance x 0.95 (2000 at 1800 or less), used
  by `func_800E56B0` and `func_800E9318`.

**Fix** (`src/game/view_distance.cpp`): the level start records the game's
own distance before the option scales it, and hooks right after both loads
(before 0x800A126C and 0x800DDC78) use it instead. Unlike the sequel, no
governor hook is needed: here the value never changes during a level (it
starts at the level's maximum, `func_800862E8` only raises it below that,
and the step down is stubbed, round 12), so at Original the kept value is
always the real one.

Checked here (first mission at Far, temporary probe): the fire range read
2000 while the draw distance was 6000.

## 2026-11-19, round 32: portable by default; command-line options

Owner's request: portable as the default, leaving existing installs as
they are, and command-line options for nearly every setting, including
selecting the ROM and going straight into the game.

**Where files go** (`btx::cli::choose_data_folder`,
`src/main/command_line.cpp`; `main()` was the only user of recompui's
`get_app_folder_path`, which checks `portable.txt` in the working
directory, then the user folder):
- `--data-dir <folder>`: that folder.
- `portable.txt` next to the executable (or in the working directory, as
  before): that folder.
- Otherwise the user folder if it already has files, or `APP_FOLDER_PATH`
  is set: existing installs are untouched.
- Otherwise a new install: `portable.txt` is written next to the executable
  and that folder is used; if it can't be written (Program Files), the user
  folder, created so the next run sees an existing install.
- `--portable` / `--no-portable` write or remove `portable.txt` first.
  Files aren't moved.

**Command line** (`btx::cli`, `include/btx_command_line.h`):
- Any option on the General, Graphics, Sound, Cheats and Hacks tabs by its
  id (`--draw-distance map-edge`, `--unlimited-ammo on`), dashes or
  underscores, `--name value` or `--name=value`, plus aliases (`--aspect`,
  `--resolution`, `--msaa`, `--framerate`, `--hud`, `--api`, `--filter`,
  `--volume`, `--multiplayer`, ...) and `--fullscreen` / `--windowed`.
  Enum values match the key or the menu name, ignoring case, spaces and
  dashes; numbers are clamped to the option's range. Applied after
  `recompui::config::finalize()` with `set_option_value` and saved with
  `save_config()` (for Graphics that also applies them), as if changed in
  the menu.
- `--rom <file>` runs `recomp::select_rom` (the launcher's button) after the
  game is registered; `recomp::start` then finds it with the stored ROMs.
- `--play` passes the runtime its own `--game btx`; `--game` and
  `--game-mode` still pass through.
- `--help` and `--list-options` (every option, its values and current
  setting). Bad options are listed and the game carries on. The Windows
  Release build is a GUI app, so the text goes to the console it was
  started from (`AttachConsole`), or a message box without one.

Checked here (Linux, a copy of the game with its own home folder): a fresh
install goes portable; an existing `~/.config/btrecomp` is kept; `--rom`
plus `--play` plus four settings and two bad ones selected the ROM, saved
the settings, listed the two errors and went straight to the title;
`--no-portable` then `--portable` switch back and forth; `--data-dir` and
`--help` work. Windows not built here.

## 2026-11-12: 0.1.4

Release 0.1.4: rounds 26-31 (4-player matches no longer freeze, issue #1;
the cull cone has room for a frame of turning; distant scenery fades into
the fog instead of being cut off; experimental Fog and Draw Distance
options, with the far plane and the tanks' detail levels moving out with
the distance). All confirmed by the owner.

## 2026-11-12, round 31: distant tanks keep their textures at farther distances

Owner: round 30 works, but distant tanks have no texture.

**Cause: detail levels.** `func_800824E4` picks an object's model by squared
distance from the camera: two-model objects switch past 90,000 (300
units, `0x800714B8`); three-model ones such as the tanks use the middle
model past 1,000,000 (1000, `0x800714C0`) and the farthest past 2,890,000
(1700, `0x800714BC`). The farthest models are untextured and meant to sit
in the fog, which a farther distance moved away.

**Fix** (`src/game/view_distance.cpp`): at each level start the three
thresholds are scaled by the square of the draw distance's ratio to the
level's own (x9 at Far), so tanks change model as deep in the fog as
before; at Original they're set back to the game's values. Only
`func_800824E4` reads them. Checked here: the first mission at Map Edge
runs normally. **Confirmed by the owner** (rounds 29-31: Fog, Draw
Distance and the tanks' textures all work).

## 2026-11-12, round 30: Draw Distance now moves the far plane

Owner: Fog works, but Draw Distance did nothing (first campaign mission).
In the sandbox the distance did reach 32,000, yet with the fog on the
Arena looked the same at Map Edge as at Original.

**Cause.** The far plane is only rebuilt when the distance changes:
`func_80083394` compares 0x80125858 with its copy at 0x801C9178 and, when
they differ, re-squares it and calls `func_800A5EB0` (`guPerspectiveF`,
fovy 37, far = the distance). The level start (`func_80081AD0`) stores both
from the same register, so round 29's scaled value moved the culling but
not the far plane, or the fog with it.

**Fix** (`src/game/view_distance.cpp`): after the level start stores the
copy (hook before 0x80082168), a farther setting clears it, so the next
frame rebuilds the projections with the new distance, as when the game
raises it by 50. Original is untouched.

Checked here: the first mission's opening view at Far shows the buildings
at the end of the street clearer than at Original.

## 2026-11-12, round 29: Fog and Draw Distance options (experimental)

Owner's request: the sequel's Fog and Draw Distance options (btgarecomp
rounds 158-161), marked experimental. `src/game/view_distance.cpp`, at the
end of the Graphics tab:

- **Fog** On / Off. `func_8007DC5C` sets the fog once a frame with the
  game's only `G_MW_FOG`, 0x64009D00 = `gSPFogPosition(995, 1000)` (the
  sequel's word). Off stores 0 instead (hook before 0x8007E0BC).
- **Draw Distance** Original / Far (x3) / Very Far (x6) / Map Edge (32,000).
  `func_80081AD0` sets the distance at 0x80125858 (the far plane, so the fog
  moves with it), its copy at 0x801C9178 and its square at 0x801C9174 at
  each level start from the level's maximum (`func_80086AE8`, cut to 16
  bits); the hook scales it before the square (0x80082148). Once a second
  `func_800862E8` adds 50 only while it's under the level's maximum, and the
  step down is stubbed (round 12), so a larger value stays. The cap: the
  square is a 32-bit int (46,340 at most) and the level's value a 16-bit
  one. There are no camera scripts storing it here, unlike the sequel.
- **Room in the draw queue.** At Map Edge in the first campaign level,
  `func_80080728`'s 0x800 draw items (16 bytes at 0x801B6C20, count
  0x801B6C10) filled up and over 1,000 draws a second were dropped. When the
  distance is above Original, latched once a frame at the queue reset
  (`func_800805DC`), the items go to 0x80740000 with room for 0x2000 (hooks
  before 0x80080890 and 0x800808BC). At Original the game keeps its own
  limit. The other limits had room: 87 of 300 mesh entries, about 0x1980 of
  the 0xC000-byte matrix pool, and about 0xE500 bytes of the main display
  list's 0x20000 (round 26).

Checked here: Arena and the first campaign level at Map Edge with the fog
off (distance 32,000, the whole map drawn, peak 2,343 items, nothing
dropped); default settings unchanged.

## 2026-11-12, round 28: distant scenery flickering at the fog line

Owner: round 27 made the edges better. New clip (Arena, driving the road):
distant walls, the far fence and signs at the fog line flash on and off
frame to frame. It happens with frame interpolation off and in Original
aspect too; on an emulator the owner saw it once and couldn't repeat it.

Ruled out in the sandbox (temporary probes, removed):
- Draw queue limits (`func_80080728`: 300 meshes, 0x800 items, the 0xC000
  matrix pool): peaks about 49 meshes and 730 items in the Arena, no drops.
- The draw distance: 5000 throughout the match.
- The map regions (`func_80095768` -> `func_800949D8`): the same set every
  frame, no single-frame dropouts.
- Queued draws by position: 5 single-frame dropouts in 943 frames, far too
  few for what the clip shows.
- The sequel's Expand flicker (RT64 rebuilding the view-projection): its
  fixes, lib patches 0001 and 0006, are in, and Original shows it too.

**Likely cause: RT64's F3D depth clip.** `RasterPS.hlsl` discards every
pixel past depth 1022/1024 (0.998), copying a clipping quirk of the F3D
microcodes measured against LLE. This game's fog is `gSPFogPosition(995,
1000)`: at 0.998 it's only about 60% thick, so distant scenery is cut off
while still visible, and small camera movements move it back and forth
across the cut.

**Test** (`lib-patches/rt64/0011-no-f3d-depth-clip.patch`): the clip is
turned off, so far scenery fades all the way into the fog instead. Not
verifiable here (the sandbox's views didn't reach the far plane at a fixed
camera). **Confirmed by the owner:** the distance now looks like the
emulator.

## 2026-11-12, round 27: ground popping in at the screen edges while turning

Owner: round 26 confirmed (deathmatch and single player). New report with a
clip from the Arena (1 player, Deathmatch, 16:9 Expand, Display rate): the
ground texture pops in at the very edges.

- Round 4's widened cull cone is in place, and every cone test
  (`func_800940AC` points, `func_800941E0`/`func_800942A8` with a radius times
  1.5) reads the widened k from the record `func_94060` builds.
- In the sandbox, parked in the Arena with the cone switching between 1x and
  1.6x every second: frames at the same spot differ only in animated ammo
  crates, so nothing visible was being culled while still. The clip itself
  shows the tower and walls entering the edges smoothly.

**Cause:** frame interpolation. The game culls each frame for the angle it
draws, with almost no room (k 2.2 for one player against about 2.24 for the
4:3 edge). RT64's in-between frames turn the camera part of the way between
two game frames using the newer frame's objects, so while turning, the side
the camera turns away from shows ground that frame didn't draw, until the
next game frame. The original never shows an angle it didn't cull for. The
sandbox can't run above the game's rate, so this was checked by reasoning
and the owner's test, not here.

**Fix** (`src/game/widescreen.cpp`): the same hook now also divides k by 1.3
for full-width views (1 player, both 2-player halves, the 3-player top view),
in Original as well as Expand: about 8 degrees of extra room per side, more
than a game frame of turning. Quadrant views keep the game's cone, so 4-player
frames don't grow. Checked here: an Arena match plays normally with it.

## 2026-11-12, round 26: 4-player matches froze (issue #1 again)

Issue #1's reporter came back: with 4 Xbox controllers the game froze
almost as soon as a multiplayer round started, with memory past 10 GB and
heavy CPU use. Fewer controllers were fine.

Reproduced here with 4 virtual SDL pads (a local test harness, not
committed) driving the menus into a 4-player Arena match: the game hung
55-90 s in, the Vulkan backend failing to create a 0 x 0 texture and then
crashing in its barrier code; on D3D12 the same runaway shows as the
memory growth.

**Cause.** `func_8007D4E8` gives each of the two frame slots (+0x90 +
0x18 * slot) a main display list at +0x4: 0x8000 bytes from 0x8030AFF0 +
slot * 0x8000. The second slot's list ends where the frames' start lists
begin (0x8031AFF0) and the game never checks the main list's length. Our
interpolation tags (16 bytes per tagged object, round 3) grew a 4-player
main list to 0x81B0 bytes (0x5660 without them): it wrote over the start
lists, the two frames' lists ended up calling each other, and RT64 followed
them forever, through stale commands that loaded bogus textures.

**Fix** (`src/game/display_list_room.cpp`, hooked after the slot loop at
0x8007D770): both main lists move to 128 KB buffers at 0x80700000 and
0x80720000, in the upper half of RDRAM the game never uses (round 22). The
game reads each slot's buffer every frame, so nothing else needs to change.
The main list's tag cap in `interpolation_ids.cpp` goes from 0x6000 to
0x10000, which still leaves 64 KB for what the game adds after it.

Checked here: the same 4-player run went 3 minutes (stopped by the test's
timer) through several rounds, memory flat at about 580 MB.

## 2026-11-10: 0.1.3

Release 0.1.3: rounds 23-25 (waiting loops no longer burn a core, mouse
support with Mouse Stick and its Turret mode, the cursor hidden while
playing). Owner's checks: keyboard and mouse, the hidden cursor, Turret
mode. Issue #1's fix (0.1.2) confirmed by its reporter so far.

## 2026-11-10, round 25: Mouse Stick Turret mode

Owner: in the sequel's port the mouse can turn the turret on its own (a
game feature there). This game has no free turret except through the
GameShark code "P1 Tank Turret Always On" (802DE7FB 0011, 802DE7FF 0002,
round 19), which turns it with C-Left and C-Right. Asked for: try it, keep
it simple, the option can just turn the hack on.

**Turret** (Mouse Stick's fourth choice, `src/main/mouse_stick.cpp`):
left-right motion, measured as for Turn, holds C-Right or C-Left once the
stick would be past 0.15; the stick itself is left to the keys or a
controller. The buttons are on/off, so the turret turns at the game's speed
while the mouse moves. While it's chosen, `btx_cheats_frame` applies the
turret hack as if its Hacks toggle were on (`btx::mouse_turret_active`).

Checked here: in Ground Zero with the Hacks toggle off, mouse right turned
the turret (and the camera, which follows it) right while the hull kept
its heading (the minimap arrow unchanged), and mouse left turned it back
and past centre.

The container had been reset: rebuilt from a fresh clone (submodules,
N64Recomp, the ROM uploaded by the owner). On Linux the build needs clang
(`CC=clang CXX=clang++`): with gcc, N64Recomp's RECOMP_FUNC isn't weak and
the patched `func_80079530` collides with its recompiled copy at link time.

## 2026-11-10, round 24b: cursor hidden while playing

**Report** (owner, Windows): the keyboard works, but the cursor stays a
pointing hand over the game, so it's unclear whether the game has the
mouse. With Mouse Stick off, our callback left the mouse as the frontend
had it (`GameMouse::Default`), and the cursor kept the shape the menu
gave it. The sequel's port has the same code (no cursor handling of its
own) and the owner doesn't see it there; no code difference found.

**Fix** (`src/main/mouse_stick.cpp`): with Mouse Stick off, `Hidden`
instead of `Default`: the cursor is hidden over the window while the game
runs with no menu open, still free to move, and clicks still reach the
game (sandbox: three left clicks, ammo 70 to 67). With it on, `Captured`
as before. The menu shows the cursor as usual.

## 2026-11-10, round 24: mouse support (from the sequel's port)

Owner's request: the mouse and keyboard support of the sequel's port
(btgarecomp rounds 163-164).

- `lib-patches/RecompFrontend/0004-mouse-bindings-and-capture.patch`, the
  sequel's 0015 unchanged (it applies on top of our 0001-0003, its
  0011-0013): mouse buttons, the side buttons and the wheel's notches
  bindable like keys; the mouse captured while the game runs with no menu
  open; a running total of the mouse's motion.
- `src/main/mouse_stick.cpp` (the sequel's, renamed): Mouse Stick on the
  General tab, Off (default) / Turn / Full with a 5-300% sensitivity;
  player 1's stick follows the mouse's speed over the last 80 ms (750
  pixels a second is full at 100%). It's the input callback, wrapping
  recompinput's `get_n64_input`.
- Keyboard defaults gain the left mouse button on Z (main gun) and the
  right one on R, next to the frontend's Q and R (`src/main/main.cpp`).
  Saved bindings are kept, so they apply to a new setup or Reset to
  Defaults.

Checked here: five left clicks in Ground Zero fired five shots (ammo 70 to
65); with Mouse Stick on Turn, moving the mouse right turned the tank right
and moving it left turned it back. The Controls tab's binding prompt and
the wheel weren't clicked through here; the smoothness of Mouse Stick needs
a check on a PC (the sandbox renders too slowly to judge it).

## 2026-11-10, round 23: waiting loops no longer burn a core

Owner's request, from the sequel's port (its round 188): check whether the
game threads spin while they wait.

**Measured** (sandbox, `top -H`): "Game 2" at ~95% of a core on the title
screen, all the time. gdb samples: `func_8007D850` (waits for the graphics
state's 0xD4 flag) and `func_8007E248` (waits for a free framebuffer), both
in their loops calling `btx_yield_via_priority_drop`, which drains the
external messages and hands off with a priority drop, and returns at once.

**Fix** (`src/main/scheduler_workaround.cpp`): once a thread has been
calling it back to back (each call within 2 ms of the last) for 2 ms, each
call first sleeps until the next external message arrives
(`ultramodern::wait_for_external_message_timed`, at most 1 ms), then drains
and hands off as before. Not from the second call, as first planned: the
hook also runs once per word in `func_80079064`'s copy loop (0x8007907C),
where a sleep per call would cost a millisecond a word; a wait still reacts
at once for its first 2 ms.

**After:** Game 2 at 4% on the title screen and 5% in a mission (the other
game threads under 1%, as before). Checked: boot, title, menus, the story
screen, then Ground Zero with driving, a kill and taking damage, as before.
(An "Insert Rumble Paks Now" prompt in one test run came from the sandbox's
deleted test save; the build before this change showed it too.)

## 2026-11-05: 0.1.2

Release 0.1.2: rounds 18-22 (Screen Filter and Bloom, the RT64 matching
limit for issue #1, the Cheats and Hacks tabs, the frame step counted from
swapped VIs, the tanks' rotation interpolated, the radar arrows
interpolated). Owner's checks: speed, cheats (Campaign Gangs from the
toggle), turning, enemy tanks, the arrows (their position matches an
emulator: the game puts each arrow's corner 50 units above its tank).
Issue #1's fix is untested by its reporter.

Open: enemy turrets turning on their own may still snap (some parts stay
on automatic matching); the Goliath spawn report; the lives counter
flicker (not reproduced).

## 2026-11-05, round 22: radar arrows interpolated (from the sequel's port)

Owner's request: port the sequel's radar-arrow fix (btgarecomp branch
claude/optimistic-cray-t17tfo, rounds 152-154, src/game/marker_interp.cpp).

**This game's arrows.** With radar, `func_80100550` (called from all four
HUD functions; `func_800F6934` for one player) draws a 5 x 5 arrow over
each other tank at its projected position (`func_8009453C`), writing the
rectangle itself into the HUD's list (head 0x8037A174): `G_TEXRECT` and this
microcode's RDPHALF_1/2 (0xB4/0xB3), tile 0, s,t 0, steps 0x0400 (1-cycle),
each team's colour as `G_SETPRIMCOLOR` before its arrows. It doesn't clamp:
an arrow left of the screen has its x wrapped in the 12-bit field (the
"1003" in the HUD logs), which sign-extends back. Found by logging the HUD
head after each of `func_800F6934`'s calls against the arrows' addresses.
Before this, the widescreen HUD pass (round 4) grouped arrows like any HUD
element and anchored any right of x 180 (the wrapped ones too) or left of
140 to a screen edge.

**Fix** (`src/game/marker_interp.cpp`, hooks at `func_80100550`'s entry
and 0x801009B8): the sequel's approach -- each arrow rectangle becomes a
`G_DL` call and two `G_NOOP`s, the called list drawing the same texels as
two triangles under an orthographic projection with an interpolated,
ID-tagged modelview, IDs kept by pairing with last frame's arrow of the
same colour nearest its predicted position (32 px). In F3DEX 1.21
encodings (from RT64's F3D/F3DEX parsers: G_MTX 0x01 with F3D's matrix
flags, viewport by G_MOVEMEM 0x80, G_VTX 0x04 with n at bits 10-15,
G_TRI2 0xB1 with indices x2, G_TEXTURE 0xBB, geometry mode 0xB6/0xB7,
G_SETOTHERMODE_H 0xBA, G_POPMTX 0xBD, G_ENDDL 0xB8). Converted arrows
aren't rectangles to the widescreen pass, so they aren't anchored; each list
widens the scissor to the whole window. Lists in 8 rotating 16 KB slots
from 0x807E0000: the game uses only the first 4 MB (checked: the upper half
stays zero through boot, menus and a mission).

Differences found here: the sequel's half-texel start offset put the
arrow's texels half a texel off in this game; without it the quad matches
the rectangle pixel for pixel (sandbox, 3x resolution, A/B against the
unconverted rectangle). G_TP_PERSP and point filtering as in the sequel.

Checked here (radar forced on with the P1 radar hack): every arrow
converts (1,250 of 1,250); same shape, colour and position as the
rectangle; an arrow moved past the 4:3 edge (test shift) draws whole in the
side area. The sandbox can't render above the game's rate, so the smoothing
itself is for the owner to check.

## 2026-11-04, round 21: tanks' rotation interpolated (turning jitter)

**Report** (owner, round 20 build): still jitter turning, and sometimes
driving forward. The owner: the sequel's port fixed this.

**Cause.** Logged here, the ready-Mtx loads by kind: about 230 a frame
get an ID, about 18 stay automatic, and those are pooled Mtx -- two of
them, at the player's position (the camera's) with a rotation that changes
every frame, loaded about 12 times (one per part): the player's tank's hull
and turret, built in the per-frame pool, so their address said nothing. On
automatic matching our groups don't interpolate rotation (round 11, meant
for the fireballs' random spin), so turning, the tank snapped once a game
frame while the camera and the rest turned smoothly. The float-matrix
emitters are almost unused in game. The sequel's port has the same cause
behind its round 145: there each tank gets its object's address as ID,
with rotation interpolated.

**Fix** (`src/game/interpolation_ids.cpp`): pooled Mtx are tracked like
the effect sprites (round 8): each is paired with the one from last frame
closest to where that one was heading (its translation plus its last
movement, within 64 units, twice that for one seen once), keeps its ID,
and gets the tagged components (rotation interpolated). All loads of one
Mtx in a frame share its ID; a hull and turret at the same spot pair in
load order. Logged here: 480 tracked a second while driving, none new;
short runs of new IDs when tanks come into view.

## 2026-11-04, round 20: frame step counted from swapped VIs (turning jitter)

**Report** (owner, Windows, Display framerate): a lot of jitter when
turning since 0.1.1. Not round 18's matching limit: logged here, no group
came near it during play (largest 64 pairs), and the 256-unit caps
rejected no ID pairs.

**Owner's pacing log:** 1,200 frames, nearly all 2 VIs (a few 4+ at the
start), so frames are shown evenly and the step is what varies. The game
measures its step with osGetTime() (the host clock), which wobbles about
+/-25% of a 2-VI frame (the sequel's port measured the same); rounded to
whole VIs, some 2-VI frames came out 1 or 3 VIs. Each frame also moves by
the previous frame's step (logged here: the camera's yaw change per frame
follows the step one frame earlier), as on hardware, where every frame is
alike. A wrong step is a jump at the display rate, turning most of all.

**Fix** (`src/game/frame_dt_fix.cpp`): the step is the number of VIs of
the frames swapped since the last measurement, x 0.5. The game's VI swap
routine (patches/recompui_patches.c, through `btx_pacing_vi`) adds each
swapped frame's VIs to a counter (`btx_frame_swapped`); the step hook
takes what's been added since its last call. Each swap counts once, so the
game's clock keeps time. With nothing swapped since (only the first frame
here) or more than 16 VIs (a load), the measurement is kept, rounded to
whole VIs as before. Logged here: one 0 at boot, then counts matching the
frames' lengths.

## 2026-11-04, round 19: Cheats and Hacks tabs (stock codes, GameShark)

Owner's request: GameShark codes as in the sequel's port and the other
ports; players say typing the game's codes doesn't work for them (it does
here: round 16), so toggles for those too.

**Stock codes** (Cheats tab, 13 toggles). The Input Code screen's
`func_800DCA7C` matches the text against the 10-byte table at 0x80135698
and sets flags by a jump table: LTSFBLLTS 0x80135760, PLVRZM 0x80135765,
MSTSRVV 0x80135763, DUMMYHAHA 0x80135760/63/67/61 (all levels, with
unlimited ammo and invincible), CRSTLCLR 0x8013576A, HVRL 0x8013576B,
WMNRSMRTR 0x80135773 + 0x8012579A, CDPLT 0x80135770, CNCTHRTM 0x80135771,
LVFRVR 0x80135772, LTSLTSGNGS 0x8012579A, FRGZ 0x80135775, TDZ 0x80135776.
A toggle keeps its flags set while on and clears them once when turned off,
unless another toggle that's on shares the flag (0x8012579A).

**GameShark codes** (Hacks tab, 45 entries, from the owner's list). The
list mixed in the sequel's codes (0x80117F49 level select, 0x80125AB0-
0x80125ABC invulnerability, gangs, mini tanks): they land on unrelated data
here and are left out, as are the codes that set the stock flags
(duplicates of the toggles). Memory codes (the player records at
0x802D8xxx, 0x1928 apart; the camera records at 0x802DE620, 0x348 apart)
are applied every pass of the controller thread's loop (`func_800A8C88`,
hook at 0x800A8CE8; menus and game). The 17 codes that change an
instruction are a nop + hook each in battletanx.us.rev0.toml, running the
original or the code's version by `btx_cheat(n)`; the three in delay slots
(0x8009FB28, 0x8008E528, 0x800F3330) run before their branch, which in
each case doesn't read the register they write. Everybody Is Totally
Invisible turns a `bne` into a non-branch: $s1 is given $v1's value for
the comparison and put back after the delay slot (the code's `dsub` also
writes $ra, which the function reloads from the stack before returning).
Auto win / lose for Queen Lord levels are one picker.

Menu: the sequel's RecompFrontend patches 0011-0013 as
lib-patches/RecompFrontend/0001-0003 (headings, large pickers, slower
description updates); the tabs are src/main/cheats_config.cpp.

Checked here: the Cheats, Hacks and Graphics tabs show; Unlimited Ammo on
(ammo stays at 70 after 7 shots) and Who's Who (every tank green) in
Ground Zero.

## 2026-11-04, round 18: Screen Filter and Bloom; RT64 matching limit (issue #1)

**Screen Filter and Bloom** (owner's request, as in the sequel's port,
btgarecomp round 142): `lib-patches/rt64/0008-screen-filters.patch` and
`0009-bloom.patch`, copied unchanged from the sequel's port (its 0018 and
0019), and the two options at the end of the Graphics tab
(`btx::config::add_graphics_options`, src/main/game_config.cpp), off by
default and passed to `RT64::setScreenFilter` / `setBloom` from the
options' change callbacks. Checked here: CRT's shadow mask and scanlines on
the title screen, Bloom High's glow in game.

**Issue #1** (GitHub: 15 GB of memory and a maxed-out CPU after a while in
a 2-player Arena match, two Xbox controllers). Not reproduced here (the
sandbox can't drive a second player); the likely cause is the one the
sequel's port fixed in its round 147: RT64's `GameFrame::matchScene` checks
every draw against every draw with the same hash in the last frame, so a
group of look-alike draws costs the product of the two counts, each pair a
`std::set` insert, a score and a sort. A split screen draws everything
twice and an Arena match piles up look-alike debris and effects, so the
work and the per-frame pair sets grow with the square. Fix:
`lib-patches/rt64/0010-auto-match-group-limit.patch` (the sequel's 0021):
a group past 4,096 pairs, or one taking the scene past 16,384, isn't
matched; its draws show at the game's own rate, as at Original.

**Patch step** (`cmake/ApplyLibPatches.cmake`): bloom changes lines the
screen filter patch adds, so a patch can't be reverse-checked on its own
any more. Now as in the sequel's port: a stamp in the submodule's Git
folder records the set (by content); when it changes, or the last patch
isn't in the tree, the submodule is reset (`checkout`, `clean`) and every
patch applied again in order. A configure with the same set changes
nothing.

## 2026-10-17: 0.1.1; lives counter flicker parked

Release 0.1.1: the game speed fix (round 16) and the black menu sides
(round 17).

Parked: the user saw the lives counter (top left) flash between whole and
cut off at the left edge of the 4:3 area, as if drawn moved out to the
window edge but clipped by the unwidened scissor. Not reproduced in the
sandbox (60 and 144 fps, taking hits, after a kill; the HUD list draws it
the same every frame, with no scissor commands of its own), and the user
couldn't reproduce it again either.

## 2026-10-17, round 17: last game frame left at the menu's sides

**Report** (user, Windows): after starting a game and quitting to the main
menu, the widescreen sides show leftover picture.

**Cause.** The frame clear (func_8007DC5C) only fills the colour buffer on
3D frames. The logos, menus and 2D story screens skip that fill (their
pictures cover the 4:3 frame; their colour image is 0x400, from
func_8007E150), so nothing draws the sides: black after boot, but after
a game the last 3D frames stay there.

**Fix.** src/game/cutscene_letterbox.cpp: when the clear has no colour
fill, append the same full-screen black fill the cutscene letterbox uses
(RT64 stretches it to the window edges), then restore the clear's
scissor. The game redraws its whole 4:3 frame every time, so nothing is
lost: checked boot, title, attract demo, menus after a quit, and the story
screens whose panels build up.

## 2026-10-17, round 16: game ran at 3/4 speed; cheat codes checked

**Report** (Discord): tank movement and turning much slower than they
should be; cheat codes not working.

**Speed cause.** The game's osInitialize (0x801121E0) ends with
`osClockRate = osClockRate * 3 / 4` (0x801123A0-0x801123E8), turning
62.5 MHz into 46.875 MHz, the CPU count rate. The runtime replaces
osInitialize and skips that, so osClockRate (0x80145DA0) stayed at
62.5 MHz. The frame timer (func_8007AD2C) and every other game timer
divide osGetTime() by it, so a VI came out as 0.375 frame-step units
instead of 0.5 and the whole game ran at 3/4 speed. The earlier "the game
uses the CPU count rate where the clock rate is meant" note was wrong: on
hardware the value is already the count rate when the game reads it.

**Fix.** `btx_init_clock_rate` (src/game/frame_dt_fix.cpp), hooked right
after the osInitialize call in func_800779CC (0x800779E4), does the same
3/4 step. The frame-step snap unit is now 0.5. Measured in the sandbox:
raw frame steps of 1.0, 1.5 and 2.0 for 2-, 3- and 4-VI frames (were 0.75,
1.125, 1.5).

The sequel's port has the same bug (its frame_dt_fix.cpp also snaps to
0.375).

**Cheats.** They work: in the sandbox TDZ shows "TOADS" and LTSFBLLTS
shows "UNLIMITED AMMO" (ammo stayed at 70 after firing). Codes are
entered on Game Setup > Input Code and use only consonants.

## 2026-10-15: beta release preparation

- README rewritten in the sequel's port's style; CHANGELOG.md added (0.1.0,
  first public beta) and shipped in both release packages.
- Removed: the BTX_NO_AUDIO_CAP testing switch, a dead placeholder branch
  in CMakeLists.txt (named after the sequel), stale comments, and notes
  about other projects. `.gitignore` tidied (same coverage).
- Checked: no personal information in tracked files or commits; every
  source file compiles clean with -Wall -Wextra; every third-party license
  the packages collect is present; a fresh configure works; the game runs
  through the menus into a mission.

## 2026-10-15: rounds 14-15 confirmed

On Windows at 144 Hz, Display framerate: turning hard is good, straight
driving better, the noticeable stutter gone; cutscenes and explosions
better. Some shaking of the tank remains, which the user thinks is the
game itself (the hull's pitch changes slightly from frame to frame in the
sandbox logs too).

## 2026-10-15, round 15: letterboxed 3D cutscenes black at the sides

**Report** (user screenshot, Expand): beside the 4:3 frame of a 3D
cutscene ("Civilization came to an end on May 6, 2001"), the scene's
clear colour shows instead of black; the 2D story slides are fine. The
sequel's rounds 101/105 problem.

**Cause.** A 3D cutscene draws through its camera's cutscene viewport:
entry `0x1E0` of the static viewport block (segment 1), a viewport centred
at (160,77) with the scissor at (34,19)-(286,134). The rest of the 4:3
frame stays black, but the frame clear (`func_8007DC5C`) fills the colour
buffer across the whole screen, and RT64 stretches a full-width fill to
the window in Expand.

**Fix** (`src/game/cutscene_letterbox.cpp`, called from the frame-clear
hook): when a camera's viewport list (+0xF4; cameras 0x348 bytes from
`0x802DE620`, count at `0x801B4AB4`, as `func_800A5EB0` reads them) is the
cutscene one, append a black fill of the whole screen (stretched to the
window like the clear), then the clear colour again over just the box
(34,19)-(285,133), which RT64 keeps in the 4:3 frame. The clear colour is
read from the clear's own fill colour command; if the clear didn't fill
the colour buffer this frame, only the black is drawn. Checked by forcing
the gameplay camera onto the cutscene viewport in a temporary build:
black beside and around the box, the scene and its sky inside.

## 2026-10-15, round 14: the camera interpolated as a camera (jitter turning)

**Report** (first build with rounds 8-13 really in it): still jitter
driving forward at the Display framerate, and extreme jitter when turning
hard.

**Cause.** RT64 interpolates the view matrix it splits from the game's
camera x perspective matrix component by component (the projection's
rigid body has decomposition off). The objects are interpolated
separately in world space. For a chase camera swinging round its tank the
two don't agree: the tank, steady in front of the camera on every real
frame, slid sideways in the in-between frames. Driving straight cancels
out to first order; turning doesn't.

**Fix** (`lib-patches/rt64/0007-camera-view-interpolation.patch`,
`ProjectionProcessor::processScene`): when the view is interpolated, its
orientation is slerped and the camera's position (minus the translation
times the inverse 3x3, not the matrix's translation) is lerped, then the
view is rebuilt from both. Falls back to the old blend for invalid or
mirrored decompositions. Checked with a standalone test (chase camera 100
units behind, tank turning 15 degrees and moving in a frame): the tank's
view-space position at mid-frame was off by 2.1 units sideways (about 1
degree, ~25 px at 1080p), now 0.0 (0.8 units in depth from moving along
the chord). Sandbox renders turning and driving normally.

## 2026-10-15, round 13: the build regenerates RecompiledFuncs/ itself

**Found while porting:** nothing reran N64Recomp after a change to
`battletanx.us.rev0.toml`, and the rebuild steps given to the user since
round 8 didn't either. So the hooks added in rounds 8 and 11 (effect
sprite tracking at `0x80080E48`, the frame step at `0x8007B0AC`) and round
12's stub never reached the user's build: the round 8 explosion fix was
never tested. Now `CMakeLists.txt` has a custom command that runs
N64RecompCLI when the config or the symbol file changes (stamp file in the
build directory), with the generated sources as byproducts so the same
build recompiles them; `RecompiledFuncs` depends on it. Checked: a touched
config regenerates and recompiles; an unchanged build does nothing. Only
once `RecompiledFuncs/` exists and the ROM is present (a fresh clone still
generates by hand first).

**The sequel's fixes, audited.** Ported or already present: busy-wait
yields, screen-edge scissors, widescreen culling, HUD anchoring, the
frame-step snapping (round 11), the draw distance pin (round 12), the
audio latency cap (in `main.cpp` since the start), the crash handler.
Checked and not needed: the cutscene camera's far plane (round 12 note);
`(int)step` stalls (the sequel's rounds 127/131: all ten truncations here
multiply the step by a whole factor first); functions merged into another
symbol and called through a pointer (the sequel's round 129 scan, adapted:
92 candidates, none referenced as a pointer). Left: the cutscene sides in
Expand (waiting on a screenshot).

## 2026-10-15, round 12: draw distance pinned at the level's maximum

The sequel's round 110 again. The draw distance at `0x80125858` (also the
far plane: `func_80083394` rebuilds the projection with it, and keeps its
square at `0x801C9174` for culling) is adjusted once a second by
`func_8007AD2C`: with the frame count above 20 (26 in some modes) it grows
by 50 towards the level's maximum (`func_80086AE8`, the table at
`0x80125A30`), otherwise `func_800862B4` takes 100 off, down to 1800. Any
slow second pulled distant scenery in and it popped back later, and the
far plane (with the fog) changed as it went: the sandbox's varying
projection depth terms in round 10. Each level starts at its maximum
(`func_80081AD0`), so `func_800862B4` is stubbed and the distance stays
there. Sandbox (below 20 fps, the worst case): 2000 throughout.

Also checked, the sequel's round 108 (cutscene camera with far plane 0):
not needed here. Both of this game's perspective setups have valid planes
(near 16; far 5000 or the level's distance), and the draw distance is
2000 from the first frame.

## 2026-10-15, round 11: frame step snapped to VIs; flying debris and fireballs keep their IDs

**Reports.** 144 Hz monitor; the driving stutter is visible in game, with
or without MSAA, only at the Display framerate. Explosions still flicker,
"only the explosions that fly away from the object". Cutscenes show extra
things beside them in Expand, as the sequel's did (screenshot requested:
the attract-mode intro and the story slides look right in the sandbox).

**Stutter: the sequel's rounds 88-89 again.** `func_8007AD2C`, the
per-frame timer, measures the time since the last frame with `osGetTime()`
and stores it as a float at `0x801257B0` (raw x 30 / 1,000,000, with the
same clock-rate scaling as the sequel, so one VI is 0.375). The host clock
makes it wobble (measured: 0.7495-0.7599, 1.1245-1.1434), so objects move
unevenly while frames are shown on time; the display rate spreads each
uneven step over its in-between frames. Fix (`src/game/frame_dt_fix.cpp`,
hook before `0x8007B0AC`): rounded to whole VIs, as in the sequel. A first
try at 0.5 per VI would have run everything a third fast; the measured
values (0.75, 1.125, 1.5) settled it.

**Flying debris.** Matrices kept in objects, loaded several times a frame
and moving (debris, burning wreckage) were on automatic matching since
round 5; during the player's explosion up to 95 a frame, and RT64 swapped
identical pieces. They now keep their address as ID when the object drew
the same number of parts in the two previous frames (anything whose count
changes stays automatic, as round 5 had it).

**Fireballs.** Sprites are now paired with the one from the last frame
closest to where it was heading (last position plus last movement), so
fast ones thrown off an explosion stay paired with themselves; a sprite
seen once gets twice the room. Their rotation is no longer interpolated:
the game gives each a new random spin every frame, and interpolating it
turned them through the angles in between. Sandbox (long idle run, the
player killed): ID-tagged transforms that jump or flip in a frame went
from 20 to 1.

## 2026-10-15, round 10: exact projection on interpolated frames (explosions flashing)

**Reports.**
- The pacing log from the user's PC: after loading, every frame took
  exactly 2 VIs and none was late. The game's pacing is steady, so the
  driving stutter is between RT64 and the display. Asked for the monitor
  refresh rate and GPU, and for tests with MSAA off and with a Manual
  framerate.
- Explosions flash only at the Display framerate, never at Original.

**Cause.** The world is drawn with one combined camera x perspective
matrix. On real frames RT64 renders it as is (lib patch 0001); on
interpolated frames it rebuilds it from its own split into view and
projection (`matrixDecomposeViewProj`), and that projection varies from
frame to frame with the fixed-point input (measured in the sandbox: depth
terms -1.01612 to -1.01793 and -32.22 to -32.28). At a typical distance
that moves the world's depth by around 10 units on interpolated frames
only. Fire and smoke sprites are drawn with the game's exact camera-less
projection, often right against the ground or a wreck, so they passed the
depth test on real frames and failed in between: flashing, worst for the
player's own explosion in front of the camera. Ruled out in the sandbox
along the way: scene pairing (the sprites' scene pairs only with itself)
and sprite pairing (round 8 holds); far fewer mis-paired debris shards
than needed to explain it.

**Fix** (`lib-patches/rt64/0006-exact-projection-for-estimated-view.patch`):
after the split, the projection's first three columns are recomputed as
inverse(view) x the game's matrix, so view x projection is exactly the
game's matrix (the w column already was). Interpolated frames blend
between exact projections, consistent with real frames and the sprites.
Sandbox: view x projection now matches to float precision (0.0005 on
values around 3000), projections still classify as perspective, and the
picture is unchanged.

## 2026-10-15, round 9: frame pacing log (intermittent stutter driving)

**Report.** Driving is mostly smooth now, but stutter comes and goes; the
user also still sees explosions flash.

**Video** (driving, 60 fps): the road moves a steady 3-4 px per display
frame, but every 10-15 frames one frame repeats and a neighbouring step is
doubled. That's pacing: now and then a game frame takes 3 VIs instead of
2, and RT64 learns a frame's length only once it's over, so it runs out of
in-between frames. The swap routine (`func_80079530`) swaps once the
threshold (2 VIs) has passed and the next frame is finished, so a 3-VI
frame means the frame was finished late. Not the yields (they don't
sleep), nor the VI timer (same runtime as the sequel, steady 30 fps).

**Added** `src/game/pacing_log.cpp`, called from the patched swap routine
every VI (`btx_pacing_vi`, `patches/syms.ld` `0x8F0000F8`). With
`BTX_PACING_LOG=1` it writes `pacing_log.txt` every 300 VIs: VIs per shown
frame (1/2/3/4+) and "late" VIs, where a swap was due but the frame wasn't
finished. Needs a log from the user's PC.

**Explosions.** In the sandbox the fire sprites pair with themselves
(round 8) and their camera-less projection scene pairs with itself, never
with the world's. Asked the user whether explosions also flash at the
Original framerate (the game's own effect) and for a clip.

## 2026-10-14, round 8: effect sprites tracked in world space (flicker)

**Report.** Round 7 is much smoother. Some particle effects still flicker
(user video: the player's tank exploding, fire and smoke under the death
camera).

**Video.** Fire sprites show in some display frames of a game frame and
not in others (a 4-frame cycle at 15 fps): in the interpolated frames a
sprite slides in from another sprite's place.

**Cause** (sandbox, temporary logs). Fire and smoke are camera-facing
sprites drawn by `func_80080C60` (call at `0x80080E48`). Their matrices
are in camera space and go into the per-frame pool, so they were on
RT64's automatic matching, all with the same model. When the camera moves
(the death camera orbits), their camera-space positions jump and RT64
paired them with each other. The function draws them from a list it
rebuilds every frame (nodes at `0x801C0xxx` hold a different sprite each
frame), so no address identifies a sprite; but each node holds the
sprite's world position (floats at +0x4/+0x8/+0xC), which doesn't depend
on the camera.

**Fix:**
- `src/game/interpolation_ids.cpp` (hook at `0x80080E48`): each sprite
  is paired with the nearest unclaimed sprite from the last frame in
  world space, within 64 units, and keeps its ID (`0x1xxxxxxx`, below
  the addresses used as IDs); new sprites get new IDs. The next ready Mtx
  load uses that ID instead of automatic matching.
- `lib-patches/rt64/0005-id-match-max-distance.patch`: ID pairing also
  stops at 256 units, like automatic matching since round 6.

**Result** (sandbox, firing): of 3208 sprite draws, every one with a
partner last frame was paired with itself (177 new sprites unpaired, as
they should be).

## 2026-10-14, round 7: interpolation switching off and on (own tank jitter)

**Report.** Round 6 helped, but the player's tank still jitters at
Display rate when driving (user video, 60 fps).

**Video.** The scenery moves every display frame (the camera is
interpolated), while the tank jumps about 9 px (at 1080p) and back every
two or three display frames.

**Measured** in the sandbox (temporary logs in RT64):
- The tank's matrices are paired correctly every frame, all at one
  orientation, with steps of 11, 16 or 22 units: frames of two, three or
  four VIs (about 5.5 units per VI).
- On real frames the tank is at exactly the same screen position (the
  camera is locked to it), so the game's own frames are steady.
- RT64 takes the game's frame rate from the last three VI counts between
  presents (`VIHistory::logicalRateFromFactors`), and returns 0, unknown,
  unless all three are equal. With this game's mixed 2/3/4-VI frames it
  was 0 for over half the frames: interpolation switched off for those,
  back on for the next, and its frame timing reset each time.

**Fix** (`lib-patches/rt64/0004-vi-rate-from-latest-factor.patch`): the
rate comes from the latest VI count alone (60/2 = 30, 60/3 = 20, ...).
That is how long the previous frame was shown, the time covered by the
frame being interpolated, so each game frame gets display frames in
proportion to its length. In the sandbox the rate is now never 0 after
startup.

## 2026-10-14, round 6: scenery flying across the screen while driving (Display rate)

**Report.** Round 5 confirmed: the cannon looks right. New: lots of
flickering and jitter when driving forward and back, only at Display rate.

**Measured** in the sandbox with a temporary log in RT64's frame matching
(`GameFrame::match`), with a manual 120 Hz refresh rate (under Xvfb RT64
sees no display rate, so Display never interpolates there):
- In gameplay the camera is part of the projection (one combined
  view x perspective Mtx, reloaded a few times a frame), and nearly every
  object is a ready Mtx loaded with `G_MTX_LOAD`: the level's scenery has
  one world-space Mtx per object (`0x801Dxxxx-0x801Fxxxx` here), drawn
  once per part of its model, so many are loaded several times a frame.
- Round 5 put every such Mtx on RT64's automatic matching, which pairs
  by model and nearest transform with no distance limit. Driving forward
  or back brings objects into the draw range and takes others out, and
  RT64 paired an object coming in with another of the same model going
  out: 210-1150 units apart, sometimes rotated 90 degrees. For the
  interpolated frames the object flew across the screen.
- Nothing in the ready path is short-lived but culled scenery, and no
  ready Mtx loaded more than once changes from frame to frame.

**Fix:**
- `src/game/interpolation_ids.cpp`: a ready Mtx loaded more than once
  keeps its address as ID when its contents are the same as last frame
  (hash of its 64 bytes): static scenery, all of whose loads are the same
  matrix. One that changes stays on automatic matching as in round 5, so
  whatever moved the cannon's particles is handled as before.
- `lib-patches/rt64/0003-auto-match-max-distance.patch`: automatic
  matching rejects a pair more than 256 units apart (shells, the fastest
  thing measured, move about 110 a frame). Left unpaired, an object is
  drawn where it is. This covers pooled Mtx too (destructible objects,
  tanks), which can't have IDs.

**Result** in the sandbox, driving forward and back, then firing: no
object with an ID moves more than 40 units or turns in a frame, and the
only large automatic moves are shells in flight and a few small
camera-space effects. Before: several scenery pairs per frame while
driving. Needs a check on real hardware at Display rate.

## 2026-10-12, round 5: shared matrices off the IDs (cannon particles)

**Report.** Round 4 confirmed on Windows: the flashing is gone at Display
rate, and the widescreen HUD looks right. New: the particles from the
tank's cannon fly all over the place.

**Cause.** Measured in the sandbox while firing: of the ~210 ready Mtx
loaded per frame, 31-35 are loaded more than once in the frame (one by 15
draws), each under a different parent transform: effect and particle
matrices shared by many draws. Each had one ID, and RT64 pairs an ID's
repeats in order, so whenever the number or order of particles changed,
each was interpolated toward a different particle from the last frame.

**Fix** (`src/game/interpolation_ids.cpp`): a ready Mtx loaded more than
once in this frame or the last is treated as shared and left to RT64's
automatic matching, as shared float matrices already were. Only Mtx used
once a frame keep their address as ID.

## 2026-10-12, round 4: widescreen HUD; extended GBI really enabled; Vulkan clipping

**Widescreen HUD** (`src/game/hud_anchor.cpp`). This game has no HUD script
interpreter like the sequel's; fixed code draws it. `func_800F5B6C` picks one
function by player count (stored at `0x8037A140`): `func_800F6934` for one
player, `func_800F8120`/`func_800F9F34`/`func_800FC674` for 2-4. Found by
tracing the 2D primitives' call sites in a temporary build (texture rect
loader `func_800F3D40`, fill rect `func_800F4DFC`). They draw into the HUD's
own list: three rotating 0x8000-byte buffers at `0x80362120` (index
`0x801416F4`), head `0x8037A174`. A hook where the HUD function returns
(`0x800F6664`, before the end-of-list command) rewrites the frame's HUD
once: rectangles are grouped with their neighbours on the same row
(strings, numbers and their icons move together), groups entirely left of
x 140 are anchored left, right of 180 right, others stay centred, and
anchored groups move 16 px further out (the TV-safe margin), with the
scissor widened while anchored. The buffer holds only plain RDP commands
(dumped and checked), so rewriting it in place is safe. Only with 1-2
players, in Expand. Checked in the sandbox: tank icon and lives top left,
ammo top right, radar bottom left at the window edges, health bar centred.

**gEXEnable was wrong for this game's microcode.** RT64's hook is
`G_SPNOOP`, opcode 0x00 in F3DEX 1.21 (this game) and 0xE0 in F3DEX2 (the
sequel). Round 3 copied the sequel's `0xE0525464`, so RT64 never enabled
its extended GBI and ran each extended command's second word as an ordinary
command: round 3's matrix groups did nothing (luckily their parameter words
decode as harmless commands), and the first HUD anchoring crashed RT64 (a
left offset word `0xFFC00000` ran as `G_SETCIMG` to `0x00C00000`, width 1).
Both now use `0x00525464`, so round 3's interpolation IDs are active from
this round on.

**Vulkan clipping** (`lib-patches/plume/`): Vulkan requires scissors and clear rects inside the
render target, where Direct3D 12 just clips them. The window-wide scissor
for anchored HUD elements starts left of the target, so on Vulkan (the
sandbox here, Linux, the Steam Deck) everything drawn with it was dropped.
The patches clip them the D3D12 way. `cmake/ApplyLibPatches.cmake` now
takes a folder for nested submodules (plume is inside RT64).

## 2026-10-12, round 3: interpolation IDs (jitter and flashing at Display rate)

**Report.** Plays fine (Windows build). With Refresh Rate at Display there's
jitter and flashing textures everywhere; fine at Original.

**Cause:** with no IDs, RT64 matches each model with
one from the last frame by comparing positions, and gets it wrong often
enough to show; and its default AUTO position component stops
interpolating whenever an object's speed jumps, flipping between smoothed
and snapped frames.

**This game's matrices.** No draw queue here (the sequel added one).
Models load matrices through a block of small functions (`0x8007E41C`
to `0x8007EBDC`): float matrix to a pooled Mtx (some cache it at float
matrix + 0x40 for the frame), the per-view camera matrix (the pool's first
Mtx), or a ready Mtx, each writing gSPMatrix straight into one of three
display lists. The graphics state is `*0x801257D0`: list heads at
`+0xD8` (main), `+0xDC`, `+0xE0`, Mtx pool pointer at `+0xE8`, frame index at
`+0xD0`, and per-frame slots at `+0x90 + 0x18 * index` with the list buffers
(0x8000, 0x6000 of which the game uses 0x5C00, 0x400) and the pool
(0xC000). `func_8007D850` resets them each frame; `func_8007D998` builds the
master list: the frame clear (`func_8007DC5C`), then the three lists.

**Fix** (`src/game/interpolation_ids.cpp`): a hook in each emitter writes a
gEXMatrixGroup ahead of its gSPMatrix: the float matrix's address as the
ID (automatic if that float matrix made more than one Mtx this frame or
last, i.e. shared scratch), a ready Mtx's own address (automatic if from
the pool), and automatic for the camera matrix. Components are
gEXMatrixGroupDecomposedNormal's (always interpolate), also set as the
frame's base group at the end of the frame clear. Groups replace the top
entry instead of pushing. Each group is 16 bytes in a list the game sized
for itself, so tagging stops well short of a list's end (ending with an
automatic group); the game's own draws keep their room. RT64 patch from the
sequel (`lib-patches/rt64/0002`): an ID with more transforms than last
frame pairs the extra ones with its last transform from last frame.

Runs in the sandbox through the menus into mission 1; the jitter itself
needs checking on real hardware. (Correction, round 4: the gEXEnable used
here is F3DEX2's, so these groups only took effect from round 4.)

## 2026-10-12, round 2: in game; widescreen; Linux and Steam Deck packaging

**Tested in the development sandbox** (Linux, Xvfb, Mesa's llvmpipe
software Vulkan, driven with xdotool): the launcher with **Load ROM**,
then boot, 3DO logo, title screen, the attract intro, Controller Pak note
creation, Game Setup, the campaign story intro, and mission 1 ("Ground
Zero") with the HUD, firing and explosions. No hangs, no crashes. Round 1
had one fix to make first: the entry point's symbol included the `break`
after its call, so when the boot function returned the runtime stopped on
it. `tools/find_functions.py` now ends a path at a `break` (a trap that
never runs: IDO's divide-by-zero checks and this one).

**Screen-edge scissor** (`src/game/screen_edge_scissor_fix.cpp`;
btgarecomp rounds 94 and 97). The same off-by-one as the sequel: the
viewport display lists scissor to 319 x 239, leaving the last column and
row undrawn, and RT64's Expand won't widen a view whose scissor doesn't
span the screen. The lists are a 0x320-byte block at ROM `0xD7040` (just
after the code), copied by `func_8007D4E8` to `0x803C8880`, with its address
at `0x801257C0`; the six edge scissors are at the sequel's offsets. Fixed in
the copy once per VI from the `func_80079530` patch.

**Widescreen culling** (`src/game/widescreen.cpp`; btgarecomp round 98).
With the scissor fixed, RT64 widens the 3D view in Expand, but the game
culled against its 4:3 cone. Here the cull factor is one global
(`0x8012585C`, set per player count by `func_80081AD0` from the same
2.2 / 1.12 / 1.12 / 2.29 table the sequel uses, at `0x80071490`) rather than
a camera field. `func_8008228C` builds each player's cull record and passes
k on the stack; a hook where both of its paths meet (`0x800823D0`) divides
k by the Expand factor for full-width views (1 player, both 2-player
halves, the 3-player top view). Confirmed in the sandbox: the world reaches
the window edges. The HUD is still in the centred 4:3 area.

**Linux and Steam Deck** (as in btgarecomp round 134):
`tools/package-linux.sh` builds a `.tar.gz` with the binary, a launcher
script, a `.desktop` entry and icon, assets and license notices;
`CMakePresets.json` has Linux presets. The game now finds `assets/` next to
its executable when the working directory doesn't have it, which is the
case when Steam launches it as a non-Steam game. Tested here by unpacking
the package and starting it from `/`. The binary needs glibc 2.38+, SDL2,
GTK 3, FreeType and Vulkan from the system. Not yet run on a Deck.

**Crash logs** from btgarecomp round 134: exception code and module, C++
exception type and message, and `crash_log.txt` for uncaught exceptions.

## 2026-10-11, round 1: project set up; symbols, config, audio, first build

**Starting point.** The repository was empty. Two references:
- btgarecomp, the sequel's port: polished, and its frontend, runtime glue,
  saves and build setup carry over directly. Its game-specific fixes don't,
  since every address differs, but the engine is the same, so each one has a
  counterpart to find here.
- bdragoncore/battle-tanx-recomp, an earlier BattleTanx recompilation that
  ran but was buggy. Not used as a base. Its symbol file has about 100
  overlapping function entries, and several libultra functions under the
  wrong names (`0x801124C0` `osInvalDCache` as `osWritebackDCache`,
  `0x80111CBC` `__osEnqueueAndYield` as `__osDispatchThread`, `0x8011BFD0`
  `__osSiRawStartDma` as `osSiRawStartDma`, `0x8011D090` `__osSpSetPc` as
  `osSpGetStatus`, among others). N64Recomp swaps libultra functions for the
  runtime's own by name, so those names put the wrong code in place, which
  goes some way to explain the bugs. Its notes on which loops hang were
  useful leads, and matched the sequel's.

**ROM layout** (`syms/rom_info.md`): ROM `0x1000` loads to `0x80071000`, code
to `0x80125550`, data to `0x80147040`, then BSS. No overlays. Library code
from `0x80110480`; the RSP microcode text sits just before it.

**Symbol file, generated** (`BattleTanxSyms/README.md`).
`tools/find_functions.py` finds functions by following control flow, so a
function's size is what it reaches, never the gap to the next symbol. That
rules out by construction the sequel's main crash class (functions merged
into the one before, failing at runtime with "Failed to find function").
1729 functions, 79 jump tables. Library names from n64sym, kept only in the
library region (below it, n64sym's hits are tiny-signature false positives
such as "osVoiceInit" on game code) and corrected where it named two
functions the same (`syms/library_names.txt`).

**N64Recomp config** (`battletanx.us.rev0.toml`): N64Recomp recompiles all
1729 functions without errors. Two stubs (the game's cache-invalidation
loops, `cache` instructions). Every division is guarded
(`tools/gen_div_guards.py`, 108 sites): the `div` is turned into a nop and a
hook divides only when the divisor isn't zero, otherwise giving the R4300's
results. (The sequel's guards, for comparison, sit in front of the original
`div` without removing it, so its unguarded division still runs.)

**Busy-wait loops**: yields added at the counterparts of the sequel's
hang sites, from the start rather than one hang at a time:

| Here | Sequel | What it waits for |
|---|---|---|
| `func_80079064` (2 loop heads) | `func_800A1384` | VI manager state settled |
| `func_8007A5A4` `0x8007A70C` | `func_80097844` | audio task slot `0x80125764` free (stale register) |
| `func_8007D850` `0x8007D890` | | graphics state field `0xD4` |
| `func_8007E248` (2 loops) | `func_8007A818` | a free framebuffer (stale register, then retry) |
| `func_800A8EE0` | `func_80079FF0` | `*0x802E17D0 == 0` |

**Audio**: the game uses libultra's standard `aspMain` (the sequel uses
`n_aspMain`). `aspMain.us.rev0.toml` recompiles it from the ROM (text
`0x8010F660`, 0xE20 bytes; data `0x80145AA0`, whose halfwords 8-23 are the
command dispatch table).

**Frontend and runtime glue**, from the sequel with names changed: window,
audio output with the latency cap, input, local multiplayer, Controller Pak
saves (`.mpk`), crash reports, theme, Windows packaging. Game-specific parts
redone for this ROM: the per-frame UI pump is a patch of `func_80079530`
(the sequel's `func_800A1858`, same structure), the SI access queue shim
uses this ROM's addresses, the ROM hash is `0x8e485e76e7448bf3`.
