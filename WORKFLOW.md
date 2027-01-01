# The Frames map workflow

How the maps of Frames are made, from an idea to a tested map in the menu, and how to put the project on GitHub.
Every step is one command. A new map is ready to walk through in about ten minutes; making it good takes longer.

| | |
|---|---|
| ![Dead Air](Docs/dead_air.jpg) | ![Low Tide](Docs/low_tide.jpg) |
| ![Last Rites](Docs/last_rites.jpg) | ![High Rent](Docs/high_rent.jpg) |

1. [What you need](#1-what-you-need)
2. [First start](#2-first-start)
3. [Make a map](#3-make-a-map)
4. [Read the check](#4-read-the-check)
5. [Change the look](#5-change-the-look)
6. [Put it on GitHub](#6-put-it-on-github)
7. [When something goes wrong](#7-when-something-goes-wrong)

## 1. What you need

- Windows, and a graphics card that can do ray tracing. Everything was tested on an RTX 3060 only.
- Unreal Engine 5.9.
- Visual Studio 2022 with the workload "Game development with C++".
- Blender 5.3, only to make new kit pieces or surfaces.

The tools look for Unreal in `Program Files\Epic Games` and in `Epic Games` in your user folder. If yours is somewhere else:

```powershell
$env:UE_ROOT = "D:\Epic Games\UE_5.9"
```

## 2. First start

1. Double-click `BUILD AND OPEN.bat`. It compiles the code and opens the project.
2. Wait until the Output Log says "Frames look: ready".
3. Press Play. In the game, **Main menu > Map** switches maps.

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

Close Unreal before you use the commands below. They start their own copy, and stop if one is open.
Run them in a PowerShell window in this folder (in Explorer: Shift + right-click > Open PowerShell window here).

## 3. Make a map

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

About half a minute. What the numbers mean is in [part 4](#4-read-the-check). Fix, build and check again until it is clean.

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

Add one line to `Source/Frames/BLMaps.h`:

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

Add the map to `ArtSource/ArenaKit/MAPS.md`: what it is, what was measured, and what was **not** tested. Then save it to GitHub ([part 6](#6-put-it-on-github)).

## 4. Read the check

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

## 5. Change the look

| What | Where |
|---|---|
| Rain, puddles, neon, wear, moonlight | The table in `ArtSource/ArenaKit/README.md` |
| Kit pieces | `make_kit.py` (Blender) |
| Surfaces | `make_surfaces.py` (Blender) |
| Graffiti, signs, notices | `make_graphics.ps1` |
| Street sounds | `make_sounds.py` |

All of them are in `ArtSource/ArenaKit`, and each says at the top how to run it. After that, `import_kit.py` and `build_materials.py` bring the result into Unreal.

Keep signs, brands and slogans invented. Study other games for what players like about them, and copy nothing from them.

## 6. Put it on GitHub

`.gitignore` and `.gitattributes` are ready: they leave out everything Unreal makes by itself, and send the big files to Git LFS, GitHub's storage for large files.

### The first time

If this folder already belongs to a repository (it has a hidden `.git` folder), do steps 1 to 3 and go on with "Every time after that".

1. Install [GitHub Desktop](https://desktop.github.com). It brings Git and Git LFS with it. Sign in with your GitHub account.
2. To keep your email address out of the history: on GitHub, **Settings > Emails > Keep my email addresses private**. Then in GitHub Desktop, **File > Options > Git**, choose the address that ends in `noreply.github.com`.
3. **File > Add local repository**, and choose the folder that holds `Frames.uproject`.
4. It says this is not a repository yet. Click **create a repository**. Leave "Initialize with a README" off, and set Git ignore and License to **None**. The project has its own.
5. Look at the list of changes before you go on:
   - About 1250 files, 445 MB. Much more means something is wrong.
   - There must be nothing from `Binaries`, `Intermediate`, `Saved` or `References`.
   - Open `.gitattributes`. It must still mention `lfs`. If it does not, copy the text of `Docs/gitattributes.txt` into it.
6. Type a summary, such as `Frames with four slum maps`, and click **Commit to main**.
7. Click **Publish repository**. Leave **Keep this code private** on.
8. On github.com, open any `.uasset` file. It should say "Stored with Git LFS".

### Every time after that

1. `Tools\frames compile`, then `check` and `play` for each map you changed.
2. In GitHub Desktop, read the list of changes, write one line about them, **Commit to main**, then **Push origin**.

One map or one fix per commit. Unreal files cannot be merged: if two people change the same map at once, one of them loses their work, so agree on who has which map.

### Before you make it public

- **Your Windows folder name** is stored inside many texture files (`C:/Users/<name>/...`). Unreal writes it there on import. It is no password, but everyone could read it.
- **The Android token.** Unreal's AndroidFileServer plugin writes a `SecurityToken` into `Config/DefaultEngine.ini` at every start. It is switched off in `Frames.uproject` for that reason. If you ever switch it on, do not commit that section.
- **A licence.** Without a LICENSE file others may look at your work but not use it. Decide what you want before you add one.
- **Other people's work** in here may be shared as long as its licence files stay: Jolt Physics (MIT), MakeHuman's body (CC0), CrystalRecoil (MIT) and the fonts (OFL, Apache). `Content/Licences/Licences.txt` lists them.

### Space

GitHub's free plan includes 10 GB of LFS storage and 10 GB of downloads a month ([GitHub's page](https://docs.github.com/en/billing/reference/product-usage-included)). Every new version of a map or texture counts again, and so does every download.

## 7. When something goes wrong

| It says | Do this |
|---|---|
| Unreal is open | Save, close it, run the command again |
| Could not find Unreal | Set `UE_ROOT`, see [part 1](#1-what-you-need) |
| No answer from Unreal | Open the log it names, in `Saved/Workflow`, and search for `Error` |
| No floor under a start | The start hangs over nothing. Look at the numbers in `finish(...)` |
| Bots are cut off | A door is not on their grid. Move it to a multiple of 300 |
| My map is not in the menu | Its line in `BLMaps.h` is missing or has a typing mistake, or the code was not compiled |
| The new build is worse | Close Unreal and copy the file from `Saved/MapBackups` back to `Content/ArenaKit/Maps`, without the date in its name |

## Not tested

Real players, wall runs by hand, and any graphics card other than an RTX 3060.
