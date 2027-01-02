# Frames: UE5 movement shooter prototype

![The looks on Low Tide](Docs/menu.jpg)

![A match on Dead Air](Docs/match.jpg)

![People, guns and walls of Build 19](Docs/people_guns_walls.jpg)

Why it looks the way it does: [Docs/ART_DECISIONS.md](Docs/ART_DECISIONS.md)

![Last Train in the rain](Docs/last_train.jpg)

Making maps, testing them and putting the project on GitHub: [WORKFLOW.md](WORKFLOW.md)

The prompts, tools, skills and plugins behind it: [Docs/HOW_THIS_IS_MADE.md](Docs/HOW_THIS_IS_MADE.md)

## Open it
Only want to play? Double-click `PLAY THE GAME.bat`: it packs the finished game once (a few minutes), then starts it. To work on it:

1. Close Unreal. Unzip into a new, empty folder, never over an older copy: Unreal does not notice that the code changed.
2. Double-click BUILD AND OPEN.bat. It compiles the code, then opens the project. It needs Visual Studio 2022 with the
   workload "Game development with C++". It is set up for Unreal 5.9 and falls back to 5.8.
3. In the editor, wait until the Output Log says "Frames look: ready". Do not press Play before that.
4. Press Play in the editor. The main menu must say "Build 18" at the bottom. Then press Play and build your frame.

If the build fails, the window stays open and the first errors are in build_errors.txt next to the .bat file.
After changing any C++ file, close Unreal and run the .bat file again.

## Controls
| Action | Keyboard | Gamepad |
|---|---|---|
| Move / look | WASD / mouse | Sticks |
| Sprint | Shift | Left stick click |
| Jump, double jump, wall jump | Space | A |
| Slide / crouch | Ctrl or C | B |
| Grapple (hold) | Q | Left shoulder |
| Look over a ledge | hold W and Space at a wall you cannot see over | hold forward and A |
| Fire / aim / reload | Left mouse / right mouse / R | RT / LT / X |
| Switch weapon | 1, 2 or mouse wheel | Y |
| Equipment 1 / 2 | G / F, or the side mouse buttons | RB / right stick click |
| Spray your emblem | T | D-pad up |
| Cover: take it, or dash into it from a few metres away | E | D-pad down |
| Hang on by one arm and shoot with the other | E in a wall run, or at a wall in the air | D-pad down |
| Next art style | F6 | |
| Scoreboard (hold) | Tab | View |
| Pause menu | P or Esc (inside the editor, Esc stops play, so use P) | Menu |

Wall run: sprint, jump beside a wall and keep holding W.

Kick off: jump during a wall run, or just after it. You fly where you look, a little faster every time, and get the
double jump back. Kick from wall to wall without landing to keep building speed.

Slide hops: slide, tap Space, land with the slide key still held, tap Space again. Every hop out of a slide adds
5 km/h, up to 76. Holding Space alone keeps your speed but adds none.

Air strafing: in the air, let go of W, hold A or D and turn the view the same way. The arc picks up speed. A fresh
direction right after a jump bends the flight.

Wall hang: press E while you run along a wall, or next to any wall in the air. You hold on with your left arm and shoot with the right, a little
less exact. Jump kicks off the way you look with the speed you came with, E runs on, slide lets go. After 4.5 seconds your arm gives.

Two grapples: each hook recharges on its own, so let go of one and shoot the next. The marks over Q show how many are ready.

Cover is a move, not a stop: press E towards a wall up to 5.5 m away and you dash into it, out of a run or a slide too. With a direction held, E goes on to
the next one. Jump into the wall vaults it, jump away from it leaves at full run.

Cover: press E at a wall. The camera steps behind your shoulder and you slide along the wall with your back to it, crouched if it is low.
Hold aim at its end to lean out, or behind a low wall to look over it. Enemies hardly notice you there and do not hear your steps. The line
above the moves says whether you are hidden. E, jump or walking away lets go.

Ledge peek: hold W and Space at a wall of 1.6 m or more. You hang at the edge with your gun over it. A and D go along
the edge, letting go of Space climbs over, letting go of W or pressing slide drops.

Ledge launch: tap Space while you climb over, or just after, with W held. You fly off the top at 49 km/h or more.

Frame grapple: stand still and grapple the ground up to 14 m away, or do it after a double jump. The rope snaps you
forward. Jump as you touch down to keep the speed.

Against people: slide into an enemy at 27 km/h or more and he goes down (+25). Aim the grapple at somebody within 19 m and he comes
flying to you instead, once every 5 seconds. Blasts throw soldiers, bodies and canisters. Whoever lives through it gets up again.

Equipment: throwing knives kill in one hit and can be picked up again. Hold the grenade key to cook it, let go to throw.
A claymore goes off when an enemy walks in front of it.

Another map: Main menu > Map. It loads and its own menu opens.

Every key can be changed under Controls. Emblems, colours and achievements are under Emblems. The numbers behind the
movement are in BLMovementComponent.h (Kit), those of guns, attachments and equipment in BLWeaponData.h.

The first start after an update imports the new paint, emblems and sounds. Wait for "Frames look: ready".

Climb or vault: push forward into a ledge in the air, or press Space next to an obstacle. Low, thin obstacles are
vaulted at full speed, higher ones (up to 2.3 m) are climbed.

## Score
| Event | Points |
|---|---|
| Kill | 100, or 150 for a headshot, times the speed multiplier |
| Assist | 50 times the speed multiplier. Hurt an enemy, then a teammate finishes it within 8 seconds |
| Moving faster than 36 km/h | 5 per second, more when faster |
| Death | -75, never below zero |

The multiplier goes from x1.0 at a jog to x4.0 at 76 km/h and fades slowly.
All these numbers, and the field of view, are at the top of BLCharacter.cpp.

## Where things are
| File | What it does |
|---|---|
| BLMovementComponent | Sprint, slide, wall run, grapple, climb, vault. Every tuning number is in the header |
| BLFootwork | Weight: how fast you gain speed, brake and turn. Used by you and the bots. Numbers in the header |
| BLCharacter | Input, camera, gun, health. Class names and score numbers are at the top of the .cpp |
| BLBot | Enemy and teammate soldiers: body, gun, damage. Tuning numbers at the top of the .cpp |
| BLBotMind | What bots see, hear and decide. `bl.BotThoughts 2` in the console writes it over their heads |
| BLBullets | Every bullet in flight: drag, drop, one ricochet, near misses. Gun numbers are in BLWeaponData.h |
| BLStreet | Fuel barrels, fuse boxes, lamps, fire drums, rain, and the batches the city, walls and traffic are drawn in. Used on DEAD AIR (ArtSource/ArenaKit/README.md) |
| Tools/frames | Builds, checks and plays maps from the command line. See WORKFLOW.md |
| Plugins/CrystalRecoil | Recoil patterns, third-party, MIT |
| BLPlayerController | Opens and closes the menus, starts and ends the match |
| BLMenu | Main menu and pause menu |
| BLPages | Emblems and achievements, controls, settings, licences, maps |
| BLMaps.h | The list behind the Maps page. One line per map |
| BLProgress | Career, achievements, emblems, colours, settings and key bindings, saved between sessions |
| BLGear | Knives, grenades and claymores |
| BLGraffiti | The paint on the walls, your spray, scorch marks. Pictures are in ArtSource/Paint |
| BLStage | The soldiers and the gun shown behind the menus |
| BLGameMode | Builds the arena and the bots' walk grid |
| BLHUD | Everything on screen in a match |
| BLBody | The soldier: 14 joints, moved by code. The walk is in UBLBody::Pose, feet on slopes and steps in Plant, flinching in Hit |
| BLRagdoll, BLFall.h | A falling soldier. He braces in the air, goes limp on the ground, and stands up again when he is still alive |
| BLJolt, Source/FramesPhysics | Jolt Physics (MIT) moves bodies, canisters and cases, and everyone who walks pushes them. Limb sizes and joints: BLManShape.h. Tests/physics_test.cpp checks it without Unreal |
| BLFx | All particles |
| BLScenery | Sky dome, ship, cranes, spire, wall fittings, loose canisters and cases |
| BLSounds | Sound effects. There is no music |
| BLAir, BLAirDsp.h | Wind that rises with your speed and a heartbeat when little health is left, synthesized live. Tests/air_test.cpp checks it |
| BLLook::Grade | The colour, grain, bloom and contrast of the picture, once for all maps |

## Frames and balance
Play opens the frame screen. There is one frame and it is yours: any two guns, any attachments that fit, any one trait, two
pieces of equipment, and a suit in five parts: head, chest, left arm, right arm and legs,
each from Plated, Runner or Long coat and in one of six colours. The page Suit has eight ready-made skins to start from, and Shuffle rolls a new one. Looks change nothing but the look.

| Trait | What it does |
|---|---|
| Second wind | A gun kill makes the next reload 40% faster |
| Runner | A gun kill gives 10% more speed for 5 seconds |
| Steady hand | Each headshot in a row kicks less |
| Slide loader | Rounds slip into the magazine while you slide |
| Clean shot, Quick hands | See the frame screen |

| File | What it does |
|---|---|
| BLWeaponData.h | Every gun and attachment number |
| BLLoadouts | Saves your frame |
| BLClassMenu | The frame screen |
| Tests/balance_test.cpp | Checks kill times for all 1440 builds |

The rules: attachments never change damage or fire rate, each has a downside, and every gun has a range where it is
fastest. After changing a number, run the test:
`g++ -std=c++20 Tests/balance_test.cpp -o balance && ./balance`

## Frame rate
Settings > Graphics has three levels: 120 fps, Balanced and Best. The first two change the resolution by themselves to
stay inside the frame time (not inside the editor). The settings are in ABLPlayerController::ApplyGraphics.
`TEST ON THIS PC.bat` measures them on your card and writes Saved/Workflow/report.txt.

## Graphics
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

## Third-party code
Recoil uses the runtime part of CrystalRecoil by CrystalVapor (github.com/Solessfir/CrystalRecoil, MIT).
Keep Plugins/CrystalRecoil/LICENSE with the game, and name it in the credits.

Physics of bodies and loose things: Jolt Physics by Jorrit Rouwe (github.com/jrouwe/JoltPhysics, MIT), in Source/FramesPhysics/Jolt with its licence.

The soldiers stand on Epic's Manny and Quinn and move by Epic's rifle animations; both come with Unreal and stay out of this repository. Their heads start from MakeHuman (makehumancommunity.org, CC0). Clothes, machine parts, guns and paint are our own.

HUD fonts: Barlow, SIL Open Font License, in Content/Fonts/OFL.txt. Keep that file with the game.

Everything else was made for this project.

The city's signs use Noto Sans CJK (SIL Open Font License) as pictures only.

Claude Code Game Studios by Donchitos and Ponytail by Dietrich Gebert (both MIT) are in .claude, for working on the project.
They are not part of the game.

## Not in yet
Multiplayer, volume sliders, real textures on the soldiers.
