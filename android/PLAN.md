# Android port: plan

Status: step 1 (the build) in progress, 2026-12-22. Nothing has run on a device yet.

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

## What came over from the sequel

RT64, N64ModernRuntime and RecompFrontend are at the same commits in both projects, so the
sequel's patches apply unchanged; they come after this project's own:

| the sequel | here | what |
| --- | --- | --- |
| N64Recomp 0001 | N64Recomp 0001 | float-to-int conversions give x86's results on ARM64 (shots went through walls without it) |
| plume 0001 | plume 0003 | Adreno: boundless descriptor pool sized to the layout |
| plume 0002 | plume 0004 | new surface after the app was in the background |
| plume 0006, 0007 | plume 0005, 0006 | pipelines that failed to compile aren't bound or used (Adreno 619, Galaxy S24) |
| plume 0008 | plume 0007 | Adreno: read-only depth loaded, not LOAD_OP_NONE |
| rt64 0002 | rt64 0012 | DXC by host; file_to_c / nfd from the parent project |
| rt64 0003 | rt64 0013 | application window without X11 |
| rt64 0004 | rt64 0014 | RT64's data folder in app storage |
| rt64 0005 | rt64 0015 | RGBA8 swap chain |
| rt64 0006 | rt64 0016 | no framebuffers for an invalid swap chain (all platforms) |
| rt64 0008 | rt64 0017 | dithered alpha compare drawn with the ubershader (Adreno grain) |
| rt64 0016 | rt64 0018 | shader descriptions kept between runs (no first-use stutter) |
| rt64 0024, 0025 | rt64 0019, 0020 | draws skipped without a pipeline; failed pipelines named in the log |
| RecompFrontend 0001-0005 | RecompFrontend 0010-0014 | native window, app folder, swap chain format, Window Mode hidden, no Open Mods Folder |
| RecompFrontend 0017 | RecompFrontend 0015 | Graphics API option hidden (Vulkan only) |
| RecompFrontend 0018 | RecompFrontend 0016 | touches aren't mouse clicks (left click fires, as on PC) |

The ones not marked Android change nothing where every pipeline compiles (PC included).

Not taken: plume 0005 (the sequel's own PC change), RecompFrontend 0023 (text boxes for its
netplay), N64ModernRuntime 0001-0005 (its netplay determinism), everything netplay, sky,
Lossless Scaling and flicker log.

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
