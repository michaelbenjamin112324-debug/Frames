# DEAD AIR: arena map and reusable kit

Three more maps made from this kit (Low Tide, Last Rites, High Rent) are described in MAPS.md.

Open `/Game/ArenaKit/Maps/L_DeadAir` and press Play. You start on the west side.
To start on the east side, type `bl.Side 1` in the console before pressing Play.

## Layout (80 x 48 m, X runs east, Y runs south)

- **Relay**, centre: two floors around an open atrium. A stack of screens in the middle blocks the straight line between the spawns.
- **Garden**, north lane: a dead public garden where people now live in shacks and tents, round a glass clinic.
- **Duct**, south lane: wet road, containers, barricades and long boards for wall running.
- Corner platforms in the south-west and north-east are copies of each other, turned 180 degrees.

## The two spawns

| | West: Studio | East: Dock |
|---|---|---|
| Good | 4 m up. Looks down the Garden. Broken bridge (4 m jump) to the relay's upper floor | Roofed and hidden. Four doors at ground level. Shorter way to the Duct |
| Bad | Open to fire. Must come down for the ground floor. Far from the Duct | No view over the map. Must climb for the upper floor. The Garden approach is watched from the Studio |

Why it should balance (measured in the editor, running at sprint speed, mean of six starts per side):

| | West | East |
|---|---|---|
| Relay ground floor, west half / east half | 4.7 s / 5.1 s | 5.0 s / 4.5 s |
| Relay upper floor, west side / east side | 4.4 s / 6.3 s | 6.2 s / 4.3 s |
| Garden, middle | 5.5 s | 6.1 s |
| Duct, middle | 5.7 s | 4.6 s |
| Walkable spots reached first | 1811 | 1912 (98 even) |
| Views from near the spawn that reach the middle | 28% | 14% |
| Starts that can be seen from the enemy's half | 6 of 6, each from 6 to 10% of it | 3 of 6, each from under 1% of it |

So the west trades safety for sight, and the east trades sight for safety. The east also reaches a little more ground first. If real matches lean west, raise the parapets on the Studio's east edge first. If they lean east, take out one row of server racks in the Dock.

The longest clear lines are about 77 m. Of random pairs of spots 30 to 40 m apart, about 20% can see each other; beyond 50 m it is 10% or less. Soldiers are read at night by their glowing team edge.

## The look: a slum at night, in the rain

Neon, street lamps, fires and lit windows do the lighting; the moon only gives edges. All names, brands, signs and graffiti are original.

| Want to change | Where |
|---|---|
| Moonlight | `Moon` in the level, `Intensity` |
| City glow and haze | `Fog`, `Fog Inscattering Luminance`. Higher = brighter sky, less brooding |
| Rain | `Rain` in the level; `MI_AK_Rain`: `Amount`. It stops under a roof |
| Wet ground, puddles, rain rings | Any surface material: `Wet`, `PuddleLevel` (higher = more water), `RainRings`. `Soak` = wet walls |
| Neon signs | `MI_AK_Neo_...`: `Light`, `Flicker` |
| Contrast, bloom, vignette | `Colour` in the level |
| Wear | `Scratches`, `Mud`, `Grime`, `Leaks`, `EdgeWear`, 0 to 1 |

Path tracing for stills, any time in a match: `bl.PathTracing 1` stops the game and draws the picture, `bl.PathTracing 0` goes on. About 16 s a picture at 1080p on an RTX 3060. Bounce light is ray traced on this map only; `bl.TracedBounce 0` before Play uses the faster kind.

Frame rate in a match at 1080p on an RTX 3060: west spawn 79 to 88, east spawn 76 to 84, eight fixed views 77 to 89. Lamps with shadows cost the most.

## What happened here

Nobody explains these; players walk past them.

- **Niko's shrine**, south wall: mural, photos, candles, a bear.
- **Juno, 9 years old**: her father's posters hang all over the map. In the glass clinic are a mattress, a bear and 47 marks on the wall.
- **The wall**, south-east: bullet holes, blood, a drag mark, under one cold lamp.
- **The eviction**: belongings in the rain beside a shack with the notice on its door.
- **The corner** east of the clinic: chalk, blood, and police tape that says NOTHING HAPPENED HERE.
- Curfew notices, burnt-out cars, people arguing behind blinds.

## Things that react

All of these are `BLHazard` actors. Players, bots, grenades and fire set them off by the same rules, so they chain. Each side has the same set.

| Kind | What it does |
|---|---|
| Barrel | A few hits light it, 1.6 s later it blows up, sets off others near it and burns for 6 s. Back after 30 s |
| Fusebox | Shoot it: the wet floor at `Pool` is live for 5 s. Jump and it cannot hurt you |
| Lamp | Shoot it out: bots notice you about half as fast in the dark. Back after 45 s |
| Fire | Lights the street, burns whoever stands in it |

Loose cans and boxes (Target Points tagged `Loose`) clatter when kicked, and bots hear it.


## Using the kit

Making a map step by step: WORKFLOW.md in the project folder.

Everything is in `/Game/ArenaKit`: 91 meshes, 104 textures, 17 master materials, 237 material instances, 5 sounds.

- Grid 400 cm, half 200, fine 100. Sizes are in the names, in cm (`SM_AK_Wall_400x400`).
- Pivot: middle of the footprint, at the bottom. Floors: middle of the top surface. Walls run along X and are 40 thick. Ramps climb towards +X.
- Solid pieces have simple collision. Small dressing (trash, tents, cables, laundry, bedding, tape) has none, so it never catches a player.
- Material slots are named by job: Surface, Trim, Accent, Glass, Glow, Sign, Leaf, Rubber, Soil, Facade. A forge mode can recolour a piece by swapping the instance in one slot.
- Colour, grime, moss, rust and graffiti are settings on the instances. To make a new variation, duplicate an `MI_AK_...` and change its values.
- Decals are in `Materials/Decals`: graffiti, notices, stencils, blood, bullet holes, scorch marks.
- The earlier look's pieces (air barriers, ivy, bench) are still in the kit but no longer in this map.

## Making another map with it

Set World Settings > GameMode Override to `BLMapGameMode` and place:

- Player Starts with the Player Start Tag `West_0` to `West_5` and `East_0` to `East_5` (0 is the player's)
- Target Points with an actor tag: `HoldWest` / `HoldEast` (marksmen), `MenuStage` (menu camera, 106 cm above the floor)
- For a raised spawn, Target Points `BotWay_0`, `BotWay_1` and so on: the bots' way down. The last one stands on the ground.

Bots only plan routes on the ground floor (Z 0, X +-3750, Y +-2250). That limit comes from the game's own walk grid.

## Rebuilding from source

`ArtSource/ArenaKit` holds the scripts: `make_kit.py`, `make_surfaces.py` (Blender), `make_graphics.ps1`, `make_sounds.py`, then `import_kit.py`, `build_materials.py`, `build_level.py` (Unreal).
**`build_level.py` rebuilds the whole level and wipes changes made to L_DeadAir by hand.** Work on a copy of the level if you want to keep both.

## Before you package the game

Everything in `/Game/ArenaKit` is on the always-cook list (`Config/DefaultGame.ini`), maps included.

## Code

- New: `BLMapGameMode`, `BLFootwork`, `BLBullets`, `BLBotMind`, `BLStreet`. What each does is in the project's README.
- Changed: `BLBot`, `BLBody`, `BLRagdoll`, `BLCharacter`, `BLMovementComponent`, `BLWeaponData`, `BLGear`, `BLScenery`, `BLSounds`, `BLFx`, `BLGameMode` (test switch only). These also change play in the built-in arena; its look is untouched.
- `Config/DefaultEngine.ini`: three added lines switch on ray tracing for the project (`r.RayTracing`, `r.PathTracing`, `r.SkinCache.CompileShaders`).
- For testing: `bl.AutoStart 1` skips the menu and logs bots and frame rate; with it, `bl.StreetTest 1` sets off every hazard and photographs it, `bl.PhotoTour` takes pictures. `bl.BotThoughts 1` logs every decision.

## Not tested

- Balance with real players. The numbers above are geometry only. Real bullet flight makes long shots harder; the kill-time test in `Tests` still passes, but it does not know about aiming.
- The feel of the new movement in the hand. Curves were checked by numbers and by watching bots, not played.
- The five new sounds by ear. The test runs have no sound.
- Movement on the map by hand: bridge jump, wall runs, vaults and grapples were sized from the game's values.
- Multiplayer: the game does not have it yet. Starts for six a side are in place.
- Any graphics card other than an RTX 3060, and a packaged build.
