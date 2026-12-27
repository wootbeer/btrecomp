# Progress / Roadmap

Where the port stands. STATUS.md has the full history of how each piece was
found and fixed.

The goal is the original game, running natively: fixes are limited to what
the PC port needs (timing, rendering and runtime differences from the N64),
and leave the game's own behaviour, look and balance alone.

## Working

Released up to 0.1.7; see CHANGELOG.md for what each version added.

- **The game**: menus, the campaign, Controller Pak saves, and local
  multiplayer for up to 4 players (4-player matches tested several rounds
  by a player with 4 controllers).
- **Widescreen** (Expand): the 3D view fills the window, culled to match,
  with room for a frame of turning; the HUD at the window edges (1-2
  players). The 4-player quadrants stay 4:3 (RT64 widens only full-width
  views).
- **Higher framerates** (Display), smooth on Windows at 144 Hz; RT64 fixes
  in `lib-patches/rt64/`. `BTX_PACING_LOG=1` writes `pacing_log.txt`.
- **Graphics options**: screen filters, bloom, the Graphics API (Auto,
  D3D12, Vulkan), and experimental Fog and Draw Distance (Far to Map Edge,
  with the far plane, detail levels and the draw queue moved out to match,
  and enemies keeping their normal range).
- **Controls**: controllers, keyboard and mouse, all remappable; Mouse
  Stick (Turn, Full, Turret); DS4Windows no longer conflicts.
- **Cheats and GameShark codes** as toggles (Cheats and Hacks tabs).
- **Menu**: F1/F10 open it like Escape, F2 opens it on the Cheats tab;
  Restart next to Quit; an About tab with the credits.
- **Launcher**: Start Game, Controls, Settings, Mods, Add to Steam, Exit.
- **Portable by default** for new installs, and command-line options for
  the ROM, skipping the launcher and nearly every setting (`--help`).
- **Windows and Linux (Steam Deck) packages** (`tools/package-*`).
- **Recompilation**: all game code in one section with no overlays,
  recompiled with no errors; every division guarded; the audio microcode
  recompiled from the ROM.

## Next

- Android: released with 0.1.7, tested on one device, a Retroid Pocket 6 (`android/README.md`).
  Needs other phones, above all Mali and older Adreno ones.
- Widescreen for the 4-player quadrants (off-centre projections per
  quadrant, the culling, scissors and each player's HUD moved).
- Keep playing through the campaign and fix what turns up.

## Where things are

| Path | What |
|---|---|
| `battletanx.us.rev0.toml` | N64Recomp config: stubs, hooks, division guards (the build regenerates `RecompiledFuncs/` when it changes) |
| `lib-patches/` | Local fixes to RT64, plume and RecompFrontend, applied at configure time |
| `BattleTanxSyms/` | Symbol file (function boundaries), generated |
| `aspMain.us.rev0.toml` | RSP audio microcode config |
| `src/main/` | Frontend: window, audio, input, config, crash reporting |
| `src/game/` | Game-specific fixes and runtime compatibility |
| `patches/` | Whole-function replacements compiled for MIPS |
| `syms/` | ROM layout, library names, the function list |
| `tools/` | Symbol and config generators, analysis scripts, packaging |
