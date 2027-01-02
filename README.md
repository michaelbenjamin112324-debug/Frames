# Frames

A fast first person shooter in Unreal Engine 5.9 about moving: wall runs, two grapples, hanging on by one arm while you shoot, cover you dash into.
Seven maps in a cyberpunk slum, bots, one frame that you build yourself. By [BuiltbyMikeB](https://www.youtube.com/@BuiltbyMikeB).

![A match on Dead Air](Docs/pictures/match.jpg)

## Start here

| Step | Do this | Read |
|---|---|---|
| 1. Play | Double-click `1 PLAY THE GAME.bat` | [Controls and moves](Docs/1_PLAY.md) |
| 2. Change something | Double-click `2 OPEN IN UNREAL.bat` | [Open and change](Docs/2_OPEN_AND_CHANGE.md) |
| 3. Test it | Double-click `3 TEST ON THIS PC.bat` | [Test](Docs/3_TEST.md) |
| 4. Make a map | `Tools\frames new MyMap` | [Make a map](Docs/4_MAKE_A_MAP.md) |
| 5. Share it | `Tools\frames package`, GitHub Desktop | [Share](Docs/5_SHARE.md) |

Cloned from GitHub? Begin with step 2: the finished game is not in here, and neither are Epic's Manny and Quinn, whom the soldiers stand on.

## The folders

| Folder | What is in it | Change it by hand? |
|---|---|---|
| Docs | The five steps above, pictures, notes | Yes |
| Source/Frames | The game's code, in seven folders: Game, Player, Bots, Body, Guns, Menus, World | Yes |
| ArtSource | Where models, textures, sounds and maps come from: scripts and pictures | Yes |
| Content | What Unreal made of ArtSource | In the editor |
| Tools, Tests | The commands behind the steps, and small checks that run without Unreal | Seldom |
| Config, Plugins, Source/FramesPhysics | Unreal's settings, recoil and physics by others | Seldom |
| .claude, production, project.yaml, CLAUDE.md | How Claude works on this project | No need |
| Binaries, Intermediate, DerivedDataCache, Saved | Unreal makes these again. Not on GitHub | No |

## More

![The looks on Low Tide](Docs/pictures/menu.jpg)

- Why it looks the way it does: [art decisions](Docs/notes/ART_DECISIONS.md)
- The prompts, tools and plugins behind it: [how this is made](Docs/notes/HOW_THIS_IS_MADE.md)
- How the shorts do: [numbers](Docs/REELS.md)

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
