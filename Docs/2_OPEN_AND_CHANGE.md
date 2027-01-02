# 2. Open and change

## What you need

- Windows, and a graphics card that can do ray tracing. Everything was tested on an RTX 3060 only.
- Unreal Engine 5.9.
- Visual Studio 2022 with the workload "Game development with C++".
- Blender 5.3, only to make new kit pieces or surfaces.

The tools look for Unreal in `Program Files\Epic Games` and in `Epic Games` in your user folder. If yours is somewhere else:

```powershell
$env:UE_ROOT = "D:\Epic Games\UE_5.9"
```

## Open it

1. Close Unreal. Unzip into a new, empty folder, never over an older copy: Unreal does not notice that the code changed.
2. Double-click `2 OPEN IN UNREAL.bat`. It compiles the code, then opens the project. It needs Visual Studio 2022 with the
   workload "Game development with C++". It is set up for Unreal 5.9 and falls back to 5.8.
3. In the editor, wait until the Output Log says "Frames look: ready". Do not press Play before that.
4. Press Play in the editor. Then press Play and build your frame.

If the build fails, the window stays open and the first errors are in build_errors.txt next to the .bat file.
After changing any C++ file, close Unreal and run the .bat file again.

## The soldiers

The soldiers are the one thing this repository cannot bring along: they stand on Epic's Manny and Quinn, which may not be put online.
Make them once from your own Unreal (Python 3.13, about 20 minutes, most of it baking). Without them the bots are plain boxes.

```powershell
Tools\frames people                                   # fetches Manny, Quinn and their rifle animations
pip install bpy pillow numpy                          # Blender as a Python module; make_humans.py says where MakeHuman's data goes
python ArtSource\Blender\make_people.py ArtSource\Humans
python ArtSource\Blender\make_people.py ArtSource\Guns --hands
Tools\frames look
Tools\frames cloth                                    # the coat, as a graph of cloth nodes
```

## Quick changes

| I want to change | Open | Then |
|---|---|---|
| Damage, recoil, magazines | `Source/Frames/Guns/BLWeaponData.h`, `Guns` | The balance test below, then step 3 |
| A skin or its name | `Source/Frames/Guns/BLWeaponData.h`, `Skins` | Step 3 |
| How fast I run, hang, hook, slide | `Source/Frames/Player/BLMovementComponent.h` | Step 3 |
| The look (Neon noir) | `BLLook::Grade` in `Source/Frames/World/BLLook.cpp`, `ArtSource/noir.hlsl` | Step 3 |
| Keys | In the game: Controls | Nothing |
| A map | [Step 4](4_MAKE_A_MAP.md) | |

The rules: attachments never change damage or fire rate, each has a downside, and every gun has a range where it is
fastest. After changing a number, run the test:
`g++ -std=c++20 Tests/balance_test.cpp -o balance && ./balance`

## Where the code is

Everything is in `Source/Frames`, in seven folders.

### Game: starting, maps, the match

| File | What it does |
|---|---|
| BLPlayerController | Opens and closes the menus, starts and ends the match |
| BLMaps.h | The list behind the Maps page. One line per map |
| BLGameMode | Builds the arena and the bots' walk grid |
| BLAutoPlay | Plays the player in tests and films |

### Player: you, moving, shooting, camera

| File | What it does |
|---|---|
| BLMovementComponent | Sprint, slide, wall run, grapple, climb, vault. Every tuning number is in the header |
| BLFootwork | Weight: how fast you gain speed, brake and turn. Used by you and the bots. Numbers in the header |
| BLCharacter | Input, camera, gun, health. Class names and score numbers are at the top of the .cpp |
| BLHands | The arms you see in first person |
| BLHooks | What the grapple finds to hold on to |
| BLSwing.h | The rope. Tests/swing_test.cpp checks it without Unreal |

### Bots: enemies and teammates

| File | What it does |
|---|---|
| BLBot | Enemy and teammate soldiers: body, gun, damage. Tuning numbers at the top of the .cpp |
| BLBotMind | What bots see, hear and decide. `bl.BotThoughts 2` in the console writes it over their heads |

### Body: how every soldier moves, falls and gets up

| File | What it does |
|---|---|
| BLBody | The soldier: 14 joints, moved by code. The walk is in UBLBody::Pose, feet on slopes and steps in Plant, flinching in Hit |
| BLRagdoll, BLFall.h | A falling soldier. He braces in the air, goes limp on the ground, and stands up again when he is still alive |
| BLJolt, Source/FramesPhysics | Jolt Physics (MIT) moves bodies, canisters and cases, and everyone who walks pushes them. Limb sizes and joints: BLManShape.h. Tests/physics_test.cpp checks it without Unreal |
| BLWalk | Reads Epic's rifle animations |
| BLSmooth.h | No joint ever jumps |

### Guns: guns, equipment, balance

| File | What it does |
|---|---|
| BLBullets | Every bullet in flight: drag, drop, one ricochet, near misses. Gun numbers are in BLWeaponData.h |
| BLGear | Knives, grenades and claymores |
| BLWeaponData.h | Every gun, attachment, trait, suit and skin: names and numbers |
| BLLoadouts | Saves your frame |

### Menus: menus and everything on screen

| File | What it does |
|---|---|
| BLMenu | Main menu and pause menu |
| BLPages | Emblems and achievements, controls, settings, licences, maps |
| BLProgress | Career, achievements, emblems, colours, settings and key bindings, saved between sessions |
| BLStage | The soldiers and the gun shown behind the menus |
| BLHUD | Everything on screen in a match |
| BLClassMenu | The frame screen: guns and suit |

### World: look, effects, sounds, scenery

| File | What it does |
|---|---|
| BLStreet | Fuel barrels, fuse boxes, lamps, fire drums, rain, and the batches the city, walls and traffic are drawn in. Used on DEAD AIR (ArtSource/ArenaKit/README.md) |
| BLGraffiti | The paint on the walls, your spray, scorch marks. Pictures are in ArtSource/Paint |
| BLFx | All particles |
| BLScenery | Sky dome, ship, cranes, spire, wall fittings, loose canisters and cases |
| BLSounds | Sound effects. There is no music |
| BLAir, BLAirDsp.h | Wind that rises with your speed and a heartbeat when little health is left, synthesized live. Tests/air_test.cpp checks it |
| BLLook | Materials, suit colours, the colour of the picture (`Grade`) |

### Beside them

| Folder | What it is |
|---|---|
| Source/FramesPhysics | Jolt Physics, and the few lines that connect it |
| Plugins/CrystalRecoil | Recoil patterns, third-party, MIT |

## Change the art
| What | Where |
|---|---|
| Layout, colours, lamps | ArtSource/make_arena.py, then run it with Python 3 and rebuild |
| Surface shader: bevels, wear, grime | ArtSource/surface.hlsl |
| Textures | ArtSource/T_*.png. Replace one, keep the name, delete Content/Look and reopen the project |
| Sky and planet | ArtSource/sky.hlsl |
| Speed streaks and red edge | ArtSource/rush.hlsl |
| Soldiers and guns, burning away | ArtSource/man.hlsl, ArtSource/armor.hlsl. Team and class colours: FBLUniform in BLLook |
| Soldiers | ArtSource/Blender/make_people.py dresses Epic's Manny and Quinn (`Tools\frames people` fetches them); heads and helpers: make_humans.py, panel lines, faces and tattoos: human_sheets.py |
| How they move | BLWalk reads Epic's rifle animations once, BLBody blends them and adds aim, stairs, hits, falls. The coat: Tools/make_cloth.py |
| Scenery | ArtSource/Blender/make_models.py (Blender), then ArtSource/split_models.py |
| Murals | ArtSource/ArenaKit/make_graffiti.py |
| Sounds | ArtSource/Sound/*.wav. Replace one, keep the name, delete Content/Look and reopen |
| Sun, haze, colour grading | ABLGameMode::BuildArena |
| Guns, attachments, hands | ArtSource/Blender/make_guns.py (Blender). It models, paints and bakes them, and measures where attachments go |
| Speed against quality | Top of BLPlayerController.cpp |

If everything is plainly coloured, the setup script did not run. Open Tools > Execute Python Script and pick
Content/Python/init_unreal.py, then look for "Frames look" in the Output Log.
