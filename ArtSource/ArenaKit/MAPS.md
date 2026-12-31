# The slum maps

In the game: Main menu > Map. In the editor: open a map in `/Game/ArenaKit/Maps` and press Play. `bl.Side 1` in the console before Play starts you on the east side.
All six use the same rules, bots, weapons, weather and street hazards. Layouts, names and signs are original: the
games below were studied for what players like about their maps, and nothing was copied from them.

| Map | Size | In one line | Learned from |
|---|---|---|---|
| `L_DeadAir` | 80 x 48 m | Two different spawns round a relay station | See README.md |
| `L_LowTide` | 64 x 40 m | Night market beside a flooded road. Small and fast | Black Ops 3: Combine, Fringe, Evac, Hunted |
| `L_LastRites` | 72 x 48 m | Street church round an altar of dead televisions | Destiny 2: Endless Vale, Burnout, Altar of Flame, Javelin-4 |
| `L_HighRent` | 80 x 48 m | Four tenements tied together by skybridges | The Finals: Skyway Stadium, Monaco, Seoul, Kyoto |
| `L_DryDock` | 72 x 48 m | A ship broken in two. Edges to hang from everywhere | Made for the ledge moves |
| `L_LastTrain` | 64 x 40 m | Two stranded trains and open track. Built for speed | Made for wall runs and the frame grapple |

## What was taken from each game

| What players like, or complain about | Where it went |
|---|---|
| Combine: open middle with cover, a narrow covered lane on one side, a flank on the other | Low Tide's Market, Underpass and Tide |
| Black Ops 3 movement: walls worth running on | Low Tide: four boards along the flooded road |
| Endless Vale: three clear lanes. Burnout: separate areas that suit different guns | Last Rites: each team has one open lane for rifles and one of rooms for shotguns |
| Altar of Flame: a middle everybody remembers | Last Rites: the altar, ramps on both sides, a gallery above it for each team |
| Skyway Stadium: high roofs, tight rooms, streets and bridges in one map | High Rent: towers, skyway, square, back streets |
| Seoul's complaint: too few ways up | High Rent: six ramps from the street to the bridges, and a ramp to each roof |
| Skyjacked's complaint: teams trapped in their spawn | Three or four ways out of every spawn, and no start can be seen from the other spawn |

The sources were ranked lists and forum threads, not official play numbers. They agree on Combine and Skyway Stadium; the rest is opinion.

## Measured in the editor

Seconds at sprint speed, mean of six starts per side. Both halves are the same, mirrored or turned, so neither side has an edge.

| | Low Tide | Last Rites | High Rent |
|---|---|---|---|
| To the middle | 4.4 | 4.6 to 5.2 | 4.7 to 5.1 |
| Ground reached first, west / east | 1174 / 1191 | 1703 / 1708 | 1857 / 1863 |
| Frame rate in matches, 1080p, RTX 3060 | 81 to 93 | 87 to 93 | 83 to 94 |
| Longest clear line | 64 m | 70 m, roof to roof | 66 m |
| Pairs of spots 30 to 40 m apart that see each other | 13% | 16% | 14% |

## Things worth knowing

- **Low Tide**: fuse boxes put the flooded road under current for 5 s. Jump, or stay on the boards.
- **Last Rites**: the gallery above the altar is reached by a ramp on one side and over a crate on the other.
- **High Rent**: roofs see far but have two open edges. One bridge per side is broken: a 4 m jump.
- **Water**: `MI_AK_Asphalt_Flood` is Low Tide's road. `PuddleLevel` higher = more water.
- Bots walk the ground floor only. Two enemy marksmen per map stand on high posts; nobody else will follow you up.

## The city

`city()` in `street.py` puts towers, billboards, a rail and traffic round every map that uses `shell()` (all but Dead Air). It has no
collision and no lamps: its light is painted on. The signs are drawn by `make_city_signs.py`, the pieces are at the end of `make_kit.py`.

## Changing a map

| File | What it is |
|---|---|
| `street.py` | Shared: placing, outer walls, city, night, rain, starts |
| `build_map_low_tide.py`, `build_map_last_rites.py`, `build_map_high_rent.py` | One map each. Most of it is written once and built for both teams |

The commands are in WORKFLOW.md in the project folder: `Tools\frames build LowTide`, then `check` and `play`. **Building rebuilds the whole map and wipes changes made by hand**, so work on a copy if you edit in the editor.
A door in a wall that bots must use has to lie between their walking points: x at multiples of 300 (0, +-300 ... +-2700, +-3000) works best.
A new map shows up in the game's menu once it has a line in `Source/Frames/BLMaps.h`. `Tools\frames tour` plays a while on every map in turn.
Everything in `/Game/ArenaKit` is set to go into a packaged build (`Config/DefaultGame.ini`). No packaged build has been made yet.

## Not tested

Real players, balance between classes per map, and the jumps, wall runs and climbs by hand. Other graphics cards than an RTX 3060.
