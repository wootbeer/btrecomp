# Changelog

## [Unreleased]

## [0.1.7 (12-26-2026)]

### Added
- Android version (early): Android 9 or newer, 64-bit ARM, with Vulkan. Made
  for handhelds with a controller, with touch controls too. The app asks for
  your ROM the first time. Tested on a Retroid Pocket 6

### Security
- Installing a mod from a zip could write files outside the mods folder if
  the zip was made to do so. Files now always go in the mods folder

### Fixed
- Small flames on a wall that was shot no longer jitter or swap places, and
  fireballs flying out of an explosion no longer get mixed up with each
  other, with Framerate above Original
- Mods inside a folder in a zip can be installed
- A broken mod with a name Windows can't show in your language (Japanese on
  an English PC, for example) gives an error message instead of closing the
  game
- RT64 texture packs (`.rtz`) load. They could be installed from the Mods
  tab, but were then skipped and never listed. They can be turned on and off
  and dragged into another order while the game runs; the higher one wins

### Changed
- Crash reports name your graphics card and driver, and on Linux list more
  of what the game was doing

## [0.1.6 (12-11-2026)]

### Added
- About tab in the menu with the version, credits and a link to the
  author's GitHub
- Add to Steam in the launcher, like in Global Assault: adds the game to
  your Steam library as a non-Steam game, with its artwork (Steam is
  closed first if it's running)
- Graphics API option on the Graphics tab (Auto, D3D12 or Vulkan). Try
  Vulkan if the game crashes or shows nothing with D3D12
- F1 and F10 open and close the menu like Escape, and F2 opens it on the
  Cheats tab

### Fixed
- The game could close on launch on Windows with DS4Windows running (a PS4
  or PS5 controller seen twice). With DS4Windows running, the game now
  leaves the controller to it
- A ROM path with accented letters given with `--rom` on Windows is read
  correctly
- Restart on Linux works even if the game's file was replaced while it ran

## [0.1.5 (11-22-2026)]

### Added
- Portable by default: new installs keep settings, saves and the ROM copy
  next to the game. Existing installs stay where they are. Add or delete
  `portable.txt`, or use `--portable` / `--no-portable`, to switch
- Command-line options: `--rom` to select the ROM, `--play` to skip the
  launcher, and nearly every setting (`--fullscreen`, `--draw-distance far`,
  `--unlimited-ammo on` and so on). `--help` lists them
- Restart button in the menu, next to Quit, like in the Sin and Punishment
  port. The quit prompt has a Restart choice too

### Fixed
- With a farther Draw Distance, enemies could target and fire from much
  farther away than normal. Their range now stays as in the original game

## [0.1.4 (11-12-2026)]

### Added
- Fog and Draw Distance options at the end of the Graphics tab, like in
  Global Assault. Experimental. Fog can be turned off, and Draw Distance
  can be Far, Very Far or Map Edge. Both are off by default

### Fixed
- 4-player matches froze soon after the round started, with memory use
  climbing into the gigabytes (issue #1). The game ran out of room for
  what it draws each frame with 4 players; it now has plenty
- The ground could pop in at the left and right edges of the screen while
  turning at higher frame rates. The game now draws a little past the
  screen edges so the smooth in-between frames always have ground to show
- Distant walls and signs flickered at the edge of the fog. They now fade
  into the fog instead of being cut off

## [0.1.3 (11-10-2026)]

### Added
- Mouse support, like in Global Assault. Mouse buttons, the side buttons
  and the scroll wheel can be bound on the Controls tab. Left click fires
  the main gun and right click is R by default
- Mouse Stick on the General tab: turn the tank with the mouse (Turn),
  drive with it too (Full), or turn the turret on its own (Turret), with a
  sensitivity slider. Off by default. Turret turns on the GameShark code
  that frees the turret by itself
- The mouse cursor is hidden over the game while you play (it shows again
  in the menu)

### Fixed
- The game kept one CPU core busy at all times, even on the title screen,
  while waiting for the next frame. Better battery life on the Steam Deck

## [0.1.2 (11-05-2026)]

### Added
- Cheats tab: the game's own codes as on/off toggles, no typing needed
- Hacks tab: GameShark codes for this game (radar, cloak, infinite
  ammo and weapons, green or invisible tanks, go through walls and more)
- Screen Filter (CRT, Scanlines, LCD) and Bloom options at the end of the
  Graphics tab, like in Global Assault. Off by default

### Fixed
- Radar arrows over the other tanks stuttering at high framerate. They now
  move as smoothly as the tanks, like in Global Assault, and stay on their
  tanks in widescreen
- Jitter when turning (and driving) at high framerate. Your tank's turning
  wasn't smoothed between frames; now it is, like in Global Assault. The
  game's frame time also now comes from the screen refreshes instead of
  the PC clock, so it's exactly even
- Slowdown and memory use climbing in busy scenes above the Original
  framerate, like a long 2-player match in the Arena

## [0.1.1 (10-17-2026)]

### Fixed
- Game running at 3/4 speed. Tanks, turning, timers and everything else
  now run at the original speed
- Leftover picture at the sides of the menus after quitting a game in
  widescreen

## [0.1.0 (10-15-2026)]

First public beta.

### Added
- Native Windows and Linux builds, including the Steam Deck
- ROM picker. Accepts .z64, .n64 and .v64
- Widescreen with the HUD moved out to the screen edges
- Black bars beside cutscenes in widescreen
- High framerate (Display) with smooth motion for tanks, the camera,
  scenery and explosions
- Controller Pak saves
- Fire (Z) on the right trigger by default
- crash_log.txt generates upon crash
- Licenses
- App icon

### Fixed
- Jitter and stutter while driving and turning at high framerate
- Explosions and particles flickering at high framerate
- Scenery popping in when the framerate dipped (draw distance now stays at
  the max)
- Uneven game speed from timing wobble on PC
- 1-pixel gap at the right and bottom edges of the screen
- Anchored HUD missing on Vulkan (Linux / Steam Deck)
