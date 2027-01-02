# Frames

A single player movement shooter in Unreal Engine 5.9, C++, by BuiltbyMikeB. Seven maps in a cyberpunk slum, one frame
that takes any trait, gun and look, bots. Bodies and loose things move in Jolt (`Source/FramesPhysics`). README.md has the five steps; details in `Docs/1_PLAY.md` to `5_SHARE.md`. Code is in `Source/Frames`: Game, Player, Bots, Body, Guns, Menus, World.

## Work on it

- `3 TEST ON THIS PC.bat` runs every step in `Tools/test_plan.txt` and writes `Saved/Workflow/report.txt`. Read the report, fix, run again.
- `4 KEEP TESTING.bat` waits for update.zip until midnight and does the same with each one. The PC rests after every match.
- One step: `Tools\frames compile | look | kit | build <Map> | check <Map> | play <Map> [-Graphics 0..2] [-Width 2560] [-Try "r.X=1"] [-Packaged] [-Stats] | film <Map> [-Eyes] | package | tour`.
- `1 PLAY THE GAME.bat` starts the finished game, and packs it first when it is not there. In tests the player plays by himself (`BLAutoPlay.cpp`).
- Gun numbers: `Source/Frames/Guns/BLWeaponData.h`, then `g++ -std=c++20 Tests/balance_test.cpp -o balance && ./balance`.
- Movement numbers: `Source/Frames/Player/BLMovementComponent.h`. Hands, soldiers and guns: `ArtSource/Blender/make_people.py` (on Manny and Quinn, `Tools\frames people` first; `make_humans.py` has the heads) and
  `make_guns.py` (need `pip install bpy` and MakeHuman's data, CC0). Murals: `ArtSource/ArenaKit/make_graffiti.py`.
- The look, Neon noir: `BLLook::Grade` and `ArtSource/noir.hlsl`, once for all maps. City, garrison and night: `ArtSource/ArenaKit/street.py`.
- Maps are scripts in `ArtSource/ArenaKit`. Building one wipes changes made by hand in the editor.

## Rules of this project

- Budget: 120 fps at 1080p on an RTX 3060 with Graphics on "120 fps". Measure with `Tools\frames play`, never guess.
  The picture shrinks to hold the frame rate: compare "picture %" and "slowest frame", not only fps. A change that costs more than 0.3 ms needs a reason.
- No real lights for the far city: paint its light on. Draw calls and shadowed lights come first when it gets slow.
- Everything in the game is original or openly licensed. Other games may inspire; no copied characters, logos, names, music or files.
- Mike works alone and wants things done: go ahead without asking file by file. Ask before deleting his work, publishing, or spending money.
- Large files (`.uasset`, `.umap`, `.png`, `.fbx`, `.glb`, `.wav`) go through Git LFS.
- Where the studio's documents say otherwise, this file wins.

## The studio

`.claude/` holds Claude Code Game Studios (MIT, github.com/Donchitos/Claude-Code-Game-Studios): agents, skills and checks, set up in
`project.yaml`. Useful here: `/perf-profile`, `/code-review`, `/playtest-report`, `/balance-check`, `/bug-triage`, and the agents
unreal-specialist, performance-analyst, technical-artist and level-designer. Unreal's newer changes: `Docs/engine-reference/unreal`.

## How code is written

From Ponytail (MIT, github.com/DietrichGebert/ponytail), always on; the full text is the skill `ponytail`:
understand the whole problem first, then take the smallest change that solves all of it. Reuse what is here, then the engine, then new
code. No options nobody asked for. Fix causes, not callers. New logic leaves one small test. Say what was skipped or not checked.
