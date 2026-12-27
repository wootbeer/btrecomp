# Android port: plan

Status: released with 0.1.7 (2026-12-26). Runs well on the Retroid Pocket 6, the only device tried.

## Decisions

The same as the sequel's Android port (BattleTanx: Global Assault Recompiled, branch
`claude/modest-ramanujan-s0wyga` of wootbeer/btgarecomp, `android/PLAN.md`), which runs on the
owner's Retroid Pocket 6 with picture, sound, controller and touch:

- **Ship the compiled game code in the APK**, like the PC releases. The player supplies their
  own ROM through the system file picker; the APK has no ROM data, and the build fails if a file
  in it is named or headed like an N64 ROM.
- **Official libraries** (N64ModernRuntime, RT64, RecompFrontend) with our changes as patches in
  `lib-patches/`, applied at configure time.
- **App shell**: SDL2's `SDLActivity` hosting the game (`libmain.so`), with the sequel's
  activities (ROM picker, game, share log) and its touch overlay (the owner's DesCore touch
  module).
- **Controller-first, touch too.** Landscape, fullscreen.

## Toolchain (same as the sequel)

Android Gradle Plugin 9.3.2, Gradle 9.5.0, NDK r28c (28.2.13676358), SDK CMake 3.31.6,
`compileSdk`/`targetSdk` 35, `minSdk` 28, `arm64-v8a` only, `ANDROID_STL=c++_shared`, debug
builds `RelWithDebInfo`. SDL 2.32.10 and FreeType 2.13.3 built from source (SHA-256 pinned).
App id `io.github.wootbeer.btrecomp`.

## Library patches from the other ports

RT64, N64ModernRuntime and RecompFrontend are at the same commits in this project, the sequel's
and Worms Armageddon's (warecomp), so their patches apply unchanged after this project's own. plume's
series is warecomp's whole (it has the sequel's and Sin and Punishment's device fixes plus its
own):

| here | what | found on |
| --- | --- | --- |
| N64Recomp 0001 | float-to-int conversions give x86's results on ARM64 (shots went through walls without it) | the sequel |
| plume 0003 | Vulkan memory model enabled where supported (nothing here needs it) | warecomp |
| plume 0004 | boundless descriptor pool sized to the layout | Adreno |
| plume 0005 | new surface after the app was in the background | all |
| plume 0006 | read-only depth loaded, not LOAD_OP_NONE | Adreno |
| plume 0007, 0008 | pipelines that failed to compile aren't bound, and their draws and dispatches are skipped | Galaxy S24 Ultra (Adreno 750), Adreno 619 |
| plume 0009 | without non-uniform texture indexing, shaders made uniform | Mali-G52 |
| plume 0010 | descriptor indexing features and GPU limits in the log | Mali-G52 |
| plume 0011 | present wait only if Android's loader has vkWaitForPresentKHR | Moto G60 (Android 12) |
| plume 0012 | compiled pipelines kept between runs (`rt64-pipeline-cache.bin`) | slow first start, Moto G60 |
| rt64 0012-0015 | DXC by host, application window, app storage, RGBA8 swap chain | all |
| rt64 0016 | no framebuffers for an invalid swap chain | all |
| rt64 0017 | dithered alpha compare drawn with the ubershader | Adreno grain |
| rt64 0018 | shader descriptions kept between runs | all |
| rt64 0019, 0020 | draws skipped without a pipeline; failed pipelines named in the log | Galaxy S24 Ultra |
| rt64 0021 | framebuffer shaders retried without a storage format | Galaxy S24 Ultra |
| rt64 0022, 0023 | the GPU in crash reports; uploads skipped when they failed; a message box naming the GPU when it can't draw the game | Mali-G52 |
| rt64 0024 | frame timings in the log | Adreno 619 |
| rt64 0025 | Render to RAM off on Qualcomm drivers older than 0x80212000 | Moto G60 (Adreno 618), Adreno 630 |
| RecompFrontend 0010-0016 | native window, app folder, swap chain format, Window Mode, Open Mods Folder and Graphics API hidden, touches aren't mouse clicks | all |
| RecompFrontend 0017 | new installs start at Original 2x, the game's frame rate and no MSAA | slow phones |

The ones not marked Android change nothing where every pipeline compiles (PC included).
`src/game/perf.cpp` (warecomp's, at 30 fps): Android performance hints for the threads each
frame depends on, or the fastest cores where the phone takes no hints, and the frame rate and
busiest threads in the log every 10 s.
Crash reports (`src/main/crash_handler.cpp`, Sin and Punishment's) also catch aborts, which
drivers raise when they give up, and list the host call stack.

Not taken: RecompFrontend 0023 (the sequel's netplay text boxes), N64ModernRuntime 0001-0005
(its netplay determinism), everything netplay; warecomp's Xbox controller mapping fix (this port doesn't
load the community controller list).
The Mali-G52 itself still can't draw the game (no descriptor indexing at all, which RT64 needs):
the game says so and names the GPU.

Native code (`src/android/`, `include/btx_android.h`): start-up (output to logcat with the tag
`BTX` and to `log.txt`, the surface for plume, working folder = app storage, input devices
logged), the file dialogs through the document picker, the picked ROM imported at start, the
launcher (Change ROM; no Add to Steam), and the touch controls. The sequel's netplay CHAT button
is left in `TouchControlsView` but never shows (`nativeChatButton` returns 0).

Build: `cmake/Android.cmake` (SDL2, FreeType, nfd; FMA contraction off), `cmake/CrossCompile.cmake`
(host `file_to_c`, generated sources required), root `CMakeLists.txt` (no regeneration when
cross-compiling, MIPS `make` and DXC by host, `libmain.so`).

`src/main/`: a Vulkan, fullscreen window; the Touch Controls tab; touch input for player 1; no
Restart (the system starts apps); portable mode and the data folder replaced by app storage;
aarch64 registers in crash reports.

## Watch on the first device runs

What the sequel had to fix for its own game, which may or may not apply here:

- Frame interpolation (Refresh Rate: Display): jitter or flashing of tanks only on Android
  (the sequel's Adreno runs). It changed its matrix IDs for this; ours were written separately
  (`src/game/interpolation_ids.cpp`).
- Full-screen fades and flashes in letterboxed cutscenes covering the black sides
  (`gEXSetRectAspect`, the sequel's `widescreen.cpp`).
- The HUD in Expand at the phone's aspect ratio (wider than 16:9).
- Smoke and particle grain (rt64 0017 is already in).

## Order of work

1. The build: the APK builds in the sandbox with the real generated code (no device here).
2. Owner: Android Studio Run on the Retroid (or a phone); sends `adb logcat -s BTX` and how it
   looks and plays, controller and touch.
3. Fix what turns up; then a release APK alongside the PC release.
