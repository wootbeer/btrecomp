# BattleTanx (1998 N64) Recompiled and Port

You will need the game file from a licensed copy in order to play it.

A native PC and Android port of BattleTanx, made by statically recompiling the N64 game
with [N64Recomp](https://github.com/N64Recomp/N64Recomp) and running it on
[N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) with
[RT64](https://github.com/rt64/rt64) for rendering. It uses the same engine as
the sequel, so it's built the same way as
[BattleTanx: Global Assault Recompiled](https://github.com/wootbeer/btgarecomp).

Unofficial, and not affiliated with the rights holders. **No game data is
included.** You need your own dump of the game to build or play this.

## Features
- Runs natively on Windows, Linux (including the Steam Deck) and Android.
- Widescreen. The HUD moves out to the edges of the screen.
- High framerate. Set Framerate to Display in the graphics settings to
  match your monitor.
- Controller Pak saves.
- Cheats and GameShark codes as toggles in the menu.
- Optional CRT, Scanlines and LCD screen filters, and bloom.
- Experimental Fog and Draw Distance options to see farther.
- Portable by default, and command-line options for nearly every setting (PC).
- Add to Steam from the launcher, Restart in the menu, and F1/F2 menu
  keys (F2 opens the Cheats tab) (PC).
- Choice of graphics API (D3D12 or Vulkan) on Windows.
- Keyboard, mouse and controller support, all remappable. Fire (Z) is on
  the right trigger and left mouse button by default. Mouse Stick (General
  tab) turns the tank with the mouse.
- RT64 texture packs (`.rtz`): install them from the Mods tab. They can be
  turned on and off, and dragged into another order, while the game runs; the
  higher one in the list wins

## Game Files
You need your own data file, BattleTanx (USA).
SHA-1 of the `.z64`:
535860D941738AC1210C20A9B80114FEA0E0FF17
`.n64` and `.v64` files work too.

Start the game, pick **Load ROM** and select your file. It only has to be
done once. On Android the app asks for the file the first time it starts;
**Change ROM** in the launcher picks another one.

### Where settings and saves go
New installs are **portable**: settings, saves and your ROM copy are kept
next to the game, in the same folder, with a `portable.txt` file that marks
it. If you already played an earlier version, nothing changes: your files
stay in your user folder (`%LOCALAPPDATA%\btrecomp` on Windows,
`~/.config/btrecomp` on Linux). If the game's folder can't be written to,
the user folder is used.

On Android everything is kept inside the app. Uninstalling the app deletes
your saves, so install updates over the old version.

To switch on PC, add or delete `portable.txt` next to the game, or start it once
with `--portable` or `--no-portable`. Switching doesn't move your files, so
copy them over if you want to keep them.

## Command Line
Run the game with `--help` to see every option. Some examples:
```
BattleTanxRecompiled --rom "BattleTanx (USA).z64" --play
BattleTanxRecompiled --fullscreen --draw-distance far --fog off
BattleTanxRecompiled --unlimited-ammo on --volume 60 --play
```
- `--rom <file>` selects your ROM, like **Load ROM**.
- `--play` skips the launcher and starts the game.
- `--portable`, `--no-portable` and `--data-dir <folder>` choose where
  settings and saves go.
- Any setting on the General, Graphics, Sound, Cheats and Hacks tabs can be
  set too, saved as if you changed it in the menu. `--list-options` lists
  them all with their values.

On the Steam Deck, put options in the game's **Launch Options** in Steam.

## Download
Get the latest build from the
[Releases](https://github.com/wootbeer/btrecomp/releases) page.
- **Windows:** unzip it anywhere and run `BattleTanxRecompiled.exe`.
- **Linux / Steam Deck:** extract it and run `BattleTanxRecompiled`. On the
  Deck you can add it to Steam as a non-Steam game to play in Game Mode.
- **Android:** download the APK and open it to install it (allow installs
  from unknown apps if asked).

## Android
Needs Android 9 or newer, a 64-bit ARM device and Vulkan. It's made for
handhelds with a controller, and works with touch too.

- **Touch controls** show during a match and hide while a controller is in
  use. Touch the screen to bring them back. Their size, opacity and joystick
  or D-pad are on the **Touch Controls** tab.
- **Menu:** Android's Back button or gesture opens and closes it.
- **Graphics** start on light settings. On a fast device, raise Resolution,
  Framerate and MSAA on the Graphics tab. If it isn't smooth, turn off Bloom
  first, then MSAA.
- **Something wrong?** Hold down the app's icon and pick **Share log**, and
  attach the log to your issue.

## Building
See [BUILDING.md](BUILDING.md). For Android, see
[android/README.md](android/README.md).

## Issues and Limitations

Known:
- Beta. Tested on Windows.
- The Android version is new, and tested on one device so far, a Retroid
  Pocket 6. Older phones may be slow or show graphics problems.

Else:
- Please see the "Issues" section in GitHub. Screenshots or a short video
  help a lot.
- If the game crashes on PC, attach `crash_log.txt` from the game's folder. On
  Android, share the log when the app offers to.

## Changes
See [CHANGELOG.md](CHANGELOG.md).

## Credits
- [N64Recomp and N64ModernRuntime](https://github.com/N64Recomp) by Mr-Wiseguy
  and contributors, which this port is built with
- [RT64](https://github.com/rt64/rt64) by Dario and contributors, the renderer
- [RecompFrontend](https://github.com/N64Recomp/RecompFrontend) by the N64Recomp
  contributors, the launcher and input layer
- [SDL](https://www.libsdl.org), the Android app's window and input
- DesCore, my Android shell, for the touch controls
- [n64sym](https://github.com/shygoo/n64sym) by shygoo, used to name the
  library functions
- The CRT screen filter is based on Timothy Lottes' CRT shader and the LCD
  filter on LCD3x by Gigaherz, both public domain
- [rabbitizer](https://github.com/Decompollaborate/rabbitizer), the MIPS
  decoder used by the scripts in `tools/`

## License
The project's own code is GPL-3.0; see [COPYING](COPYING). Third-party
licenses ship in the `licenses` folder of each release. The game itself
remains the property of its rights holders.
