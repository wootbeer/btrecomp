# Android build

Released since 0.1.7 (notes on how it was made: [PLAN.md](PLAN.md)). The app is SDL's `SDLActivity` hosting the game,
built by Android Studio from the repo-root `CMakeLists.txt` as `libmain.so`. Like the
Windows and Linux releases, the APK carries the compiled game code but no ROM: the build
fails if a file in it is named or headed like an N64 ROM.

It's the sequel's Android port (BattleTanx: Global Assault Recompiled), brought over: the two
games share their engine and the same RT64, N64ModernRuntime and RecompFrontend versions.

## One-time setup

1. **Build the desktop version first, with the ROM in place** ([BUILDING.md](../BUILDING.md)).
   The Android build reuses two things from it:
   - the files generated from the ROM: `RecompiledFuncs/`, `RecompiledPatches/` and
     `rsp/aspMain.cpp`, in the checkout itself;
   - `file_to_c(.exe)`, a build tool that ends up in the desktop build folder (`build/`).

   If the Android build is in a separate checkout or worktree, copy `RecompiledFuncs/`,
   `RecompiledPatches/` and `rsp/` into it, and run `git submodule update --init --recursive`
   there.

2. **Android Studio, SDK Manager, SDK Tools** (tick "Show Package Details"):
   NDK **28.2.13676358** and CMake **3.31.6**. Gradle tries to install these itself when
   missing, but the SDK Manager is the reliable way.

3. **`android/local.properties`** (Android Studio creates it with `sdk.dir`; it isn't
   committed). Add the desktop build folder, with forward slashes:

       btx.hostToolsDir=C:/Users/Matt/btrecomp/build

   (`local.properties.example` shows the whole file.)

## Build and run

Open the `android/` folder in Android Studio, let the Gradle sync finish, pick the device
(USB debugging on), press **Run**. The debug build compiles the game optimised (with debug
info), so the first build takes a while.

From a terminal instead: `gradlew assembleDebug` in `android/` (the APK lands in
`app/build/outputs/apk/debug/`).

Requirements: Android 9 or newer (API 28), 64-bit ARM, Vulkan.

On first launch the app asks for the ROM (system file picker; .z64, .v64 or .n64). It's
validated like on desktop and copied into the app's private storage, which is excluded
from backups and device transfers. The launcher's **Change ROM** picks another one.

Back (the system one, not a controller's) opens and closes the game's menu; the launcher's
Exit closes the app. The on-screen touch controls show during a match and hide while a
controller is in use; their style, size and opacity are on the **Touch Controls** tab.

## Logs

After a crash the next start offers to share the log, and the app icon's long-press menu has
**Share log**. The game's output also goes to logcat with the tag `BTX`:

    adb logcat -s BTX

A native crash's full report (logcat cuts some of it):

    adb shell dumpsys dropbox --print data_app_native_crash

## Release build

Signed with your own release key, so updates install over each other. Every release must be
signed with the same key and have a higher `versionCode` (`app/build.gradle.kts`, with
`versionName` the same as the PC release's tag). Copy `keystore.properties.example` to
`keystore.properties` and fill it in (gitignored); then `.\gradlew assembleRelease` in
`android/` makes `app/build/outputs/apk/release/BattleTanxRecompiled-<version>-android.apk`.

Without `keystore.properties` that APK is unsigned (and can't be installed) until it's signed with
`apksigner` from the SDK's `build-tools`:

    apksigner sign --ks <key.jks> --out <signed.apk> <unsigned.apk>

## Layout

- `app/src/main/java/org/libsdl/app/`: SDL's Java sources, unmodified, from SDL 2.32.10
  (zlib license, `licenses/SDL2.txt`). Must match the SDL version in `cmake/Android.cmake`.
- `app/src/main/java/io/github/wootbeer/btrecomp/`: the activities (`RomPickerActivity` asks
  for the ROM, `BattleTanxActivity` runs the game), the touch overlay and the log sharing.
- `cmake/Android.cmake`, `cmake/CrossCompile.cmake` (repo root): the Android side of the
  native build. `src/android/`: the Android-only native code. `lib-patches/`: the library
  changes, the Android ones named `android-...`.

## Vulkan validation (testing aid)

To have Khronos' Vulkan validation layer check what RT64 sends the GPU driver, add
`btx.vulkanValidation=true` to `android/local.properties` and press Run. The debug APK then
carries the layer (about 22 MB, downloaded once and checked against a fixed SHA-256). Then turn on
Android's GPU debug layers for the app (phone plugged in, `adb` from the SDK's `platform-tools`):

    adb shell settings put global enable_gpu_debug_layers 1
    adb shell settings put global gpu_debug_app io.github.wootbeer.btrecomp
    adb shell settings put global gpu_debug_layers VK_LAYER_KHRONOS_validation
    adb shell setprop debug.vulkan.khronos_validation.enables VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT

Restart the game; the layer's reports go to logcat (search for `Validation`). It slows the game
down. To turn it off again:

    adb shell settings delete global enable_gpu_debug_layers
    adb shell settings delete global gpu_debug_app
    adb shell settings delete global gpu_debug_layers
    adb shell setprop debug.vulkan.khronos_validation.enables ""

and remove the line from `local.properties`.
