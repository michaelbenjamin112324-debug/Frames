# How this game is made

Mike (BuiltbyMikeB) has the ideas, plays it and decides. Claude writes the code, the map scripts and the model scripts,
runs them on Mike's PC and reads the results. This page lists the prompts, the tools and the loop, so that anyone can try it.

## The loop
1. Mike says what he wants, in one message.
2. Claude changes the scripts. There is a script for every model, texture, map and test, so nothing is made by hand twice.
3. `KEEP TESTING.bat` on the PC takes in the change, compiles it in Unreal 5.9, builds the maps and lets the bots play.
4. The report holds crashes, frames per second, the time per frame, the warmest the graphics card got, and two pictures per map.
5. Claude reads it, fixes what is wrong or slow, and starts again. After every match the PC rests until the card is cool.

The target: 120 frames per second at 1920 x 1080 on an RTX 3060 and a Ryzen 5 5600X.

## The prompts
Mike's own words where they are in quotation marks, spelling included. The older ones are shortened to what they asked for.

| When | Prompt |
|---|---|
| The start | An FPS like the ones he grew up with, in Unreal 5: wall running, grapple, slides |
| | Menus, kills and deaths, a frame rate counter, a field of view slider, a hint bar |
| | Classes, attachments, throwing knives, grenades, claymores, emblems to unlock |
| | Graphics that suit an RTX 3060. Guns from a pack with an open licence |
| | Faster slides, bunny hops, a scoreboard |
| | The name Frames, the logo, the wordmark |
| | A list of engine work: culling, pooling, a spatial grid, levels of detail |
| | Classes become frames with traits. No points for attachments. Peek over ledges and launch off them. A grapple that snaps you forward |
| Dec 31 | "bring new maps to unreal" |
| Dec 31 | "when finished impliment this [Claude Code Game Studios] and use it to keep running the game and improving it till 12 pm. I want the finished artstyle to be similar to cyberpunk 2077 use our blender plugins and these references to make models and use the unreal engine plugin to do it all [...] also make sure this game stays optimized based on my current pc specs so that i can achieve atleast 120 fps. Also make 5 youtube shorts/insta reels to post as dev logs." |
| Dec 31 | "use this aswell" [Ponytail] |
| Dec 31 | "add this instancing, night hdri, emissive materials, bloom, wet reflections, rain particles, volumetric fog, depth of field, film grain, teal and orange. also reduce redundancy in effects and in the code also remove the music of the game as i found it tacky also add more futuristic military design into the game while adding more grunge color grading along with pbr instancing if we didn't have it already also keep this going till 12pm doing rendition after rendition also make sure to give the computer breaks to keep temps at a safe level" |
| Dec 31 | "also add stylized realism to everything aswell along with roughness mapping to better realize textures" |
| Dec 31 | "also when making those reels make sure to include the blender work and the unreal engine testing. also in the github make sure to include the prompting used and all the skills and plugins im using [...]" |

Reference pictures from other games set the mood only. Every character, sign, sound and map here was made for this project.

## What does the work
| Tool | What it does here |
|---|---|
| [Claude](https://claude.ai), with the desktop app linked to the PC | Writes everything, sends it over, reads the reports |
| Unreal Engine 5.9 | The game. Maps are built by Python scripts inside the editor |
| Blender 5.3 with its MCP add-on | Models from `ArtSource/Blender/make_models.py` and `ArtSource/ArenaKit/make_kit.py`, and the dev log renders |
| [Claude Code Game Studios](https://github.com/Donchitos/Claude-Code-Game-Studios) (MIT) | Studio roles and checklists in `.claude/`: level design, performance, art, code review, testing |
| [Ponytail](https://github.com/DietrichGebert/ponytail) (MIT) | Rules for small, plain code. They are in `CLAUDE.md` |
| [VoiceStudio](https://github.com/debpalash/VoiceStudio) (AGPL-3.0) | Led to the voice of the dev logs: Supertonic 3, one of its engines (OpenRAIL-M licence) |
| GitHub with Git LFS | This page and everything else |

## Claude skills and plugins
Used for Frames:

- Computer use: starts the tester on the PC
- Frontend design: menus, browser version, branding
- Video making: the dev logs
- YouTube Analytics Skills (packaging experiments): titles and thumbnails
- Studio skills in `.claude/skills`: perf-profile, code-review, balance-check, playtest-report, bug-triage, ponytail

Also installed in Mike's Claude and useful for a game:

- Unreal Engine Skills for Claude Code, Meshy 3D Agent, 3D Game Maker
- Headroom (large files), Humanizer (plain writing), Structured Memory
- Welder Social Manager, YouTube Ads Campaign Optimizer
- Engineering, Small Business

## Try it on your own game
Things that made the difference:

- Ask for scripts, not for finished files. A map that is a script can be rebuilt after every change.
- Give a number to reach and a way to measure it. "120 fps on this PC" got more done than "make it fast".
- Let it see its own work: every test leaves pictures.
- Say what must not happen: no copied characters, no spending money, no publishing without a yes.
