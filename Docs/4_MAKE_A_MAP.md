# 4. Make a map

From an idea to a tested map in the menu. Every step is one command. A new map is ready to walk through in about ten minutes; making it good takes longer.

| | |
|---|---|
| ![Dead Air](pictures/dead_air.jpg) | ![Low Tide](pictures/low_tide.jpg) |
| ![Last Rites](pictures/last_rites.jpg) | ![High Rent](pictures/high_rent.jpg) |

Close Unreal before you use the commands below. Run them in a PowerShell window in the project folder (in Explorer: Shift + right-click > Open PowerShell window here).

A map is a Python script that places pieces from the kit. One half is written, and the other team's half is made from it, so both teams get the same map.

### Step 1: decide three things

- **One sentence.** "Night market beside a flooded road. Small and fast."
- **Three lanes that play differently.** For example one open, one covered, one for wall running.
- **A middle people remember.** An altar of televisions, a stack of screens.

### Step 2: start the script

```powershell
Tools\frames new MyMap
```

This copies Low Tide to `ArtSource/ArenaKit/build_map_my_map.py`. You start from a map that works.

### Step 3: place the pieces

Open the script. The lines you will use most:

| Line | What it does |
|---|---|
| `shell(3200, 2000, ...)` | The outer walls and the ground. Half the length and half the width, in cm |
| `S.K('Wall_400x400', x, y, z, yaw, f, Surface='Concrete')` | One kit piece, for both teams |
| `S.D('Graf_Rent', x, y, z, 300, 150, '-x')` | A picture on a wall or on the ground |
| `finish(...)` | Six starts, two high posts for marksmen, the menu camera, night, rain and fog |

X runs east, Y runs south, Z up, all in cm. The west team starts at negative X.
The names of all pieces and materials are in `Content/ArenaKit`, without `SM_AK_` and `MI_AK_`.

Rules that saved the four maps trouble:

- Work on a grid of 400. Use 200 or 100 only for cover.
- **Doors that bots must use go where bots walk: x at a multiple of 300** (0, 300, 600 ... 3000, and the same below zero).
- Give every spawn at least three ways out.
- Put something solid on the straight line between the two spawns.
- Bots stay on the ground floor. Upper floors belong to players and to the two marksmen.
- Anything a player can bump into needs a simple shape. For trash, cables and cloth, add `solid=False`.

### Step 4: build it

```powershell
Tools\frames build MyMap
```

**This makes the whole map again. Anything you moved by hand in the editor is lost.** The old map file is kept in `Saved/MapBackups`.
To finish a map by hand, first save it under another name in the editor. Walls, floors and props lie in batches: click one, then pick a copy in the list `Instances` in the Details panel, or click it again in the view, to move just that copy.

### Step 5: check it

```powershell
Tools\frames check MyMap
```

About half a minute. What the numbers mean is in [Read the check](#read-the-check). Fix, build and check again until it is clean.

### Step 6: let the bots play it

```powershell
Tools\frames play MyMap
Tools\frames play MyMap -East
```

A short match without a window, once from each side. It must say `crashed: False`. The first frame rate is always low, because the map is still loading.
It leaves two pictures in `Saved/Screenshots/WindowsEditor`: `ak_menu.png` and `ak_match.png`. Your own career and achievements are not changed.

### Step 7: play it yourself

```powershell
Tools\frames open MyMap
```

No check can tell you whether it is fun. Run every wall, make every jump, stand at both spawns and ask: do I know where to go?

### Step 8: put it in the menu

Add one line to `Source/Frames/Game/BLMaps.h`:

```cpp
{ TEXT("My Map"), TEXT("64 x 40 m"), TEXT("One sentence about it."), TEXT("/Game/ArenaKit/Maps/L_MyMap") },
```

Then compile, and let the game walk through every map once:

```powershell
Tools\frames compile
```

```powershell
Tools\frames tour
```

### Step 9: write it down

Add the map to `ArtSource/ArenaKit/MAPS.md`: what it is, what was measured, and what was **not** tested. Then save it to GitHub ([step 5](5_SHARE.md)).

## Read the check

| Line | What it means | What you want |
|---|---|---|
| `NAV points ... islands` | Places where bots can walk, and how many separate groups they form | One big group. Single leftover points do no harm |
| `NAV starts off the main island` | Starts that bots cannot leave | `[]` |
| `PLACE` | Starts and posts that are stuck in a wall | `blocked False` everywhere |
| `TIME` | Seconds from each spawn to a place, sprinting. Only for places listed in `Tools/check_map.py` | 4 to 6 s to the middle, about the same for both |
| `GROUND first reached by` | How much of the map each team reaches first | Two numbers close together |
| `SIGHT` | How often two random spots can see each other, by distance | Under 20% at 30 to 40 m |
| `LONGEST` | The longest clear lines | None from spawn to spawn |
| `EXPOSED` | Starts the enemy can see from their own half | As few as possible |
| `UNREACHED on foot` | Floors nobody can walk to | No `low ones`. High ones are roofs, reached by wall running or grappling |

The four maps, for comparison:

| | Dead Air | Low Tide | Last Rites | High Rent |
|---|---|---|---|---|
| Bots' walking points | 303 | 200 | 288, and 2 single ones | 316 |
| Ground reached first, west / east | 1811 / 1912 | 1174 / 1191 | 1703 / 1708 | 1857 / 1863 |
| See each other at 30 to 40 m | 20% | 13% | 16% | 14% |

These are measurements of the building, not of real matches. Only people playing can show whether a map is balanced.

## Change the look

| What | Where |
|---|---|
| Rain, puddles, neon, wear, moonlight | The table in `ArtSource/ArenaKit/README.md` |
| Kit pieces | `make_kit.py` (Blender) |
| Surfaces | `make_surfaces.py` (Blender) |
| Graffiti, signs, notices | `make_graphics.ps1` |
| Street sounds | `make_sounds.py` |

All of them are in `ArtSource/ArenaKit`, and each says at the top how to run it. After that, `import_kit.py` and `build_materials.py` bring the result into Unreal.

Keep signs, brands and slogans invented. Study other games for what players like about them, and copy nothing from them.

## Not tested

Real players, wall runs by hand, and any graphics card other than an RTX 3060.
