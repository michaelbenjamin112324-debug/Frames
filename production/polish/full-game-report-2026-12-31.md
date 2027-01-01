# Performance profile: full game
Measured on Mike's PC (Ryzen 5 5600X, RTX 3060, 64 GB) at 1920 x 1080, Graphics on "120 fps", eight bots fighting, 35 seconds a map,
in the editor's game mode with `Tools\frames play`. Since build 16 the player runs, hops, grapples and shoots by himself (`BLAutoPlay.cpp`),
at 25 to 45 km/h on average and up to 84. Nobody has played these builds by hand yet.

## Budget
| Metric | Budget | Measured | Status |
|---|---|---|---|
| Frame time at 1080p | 8.3 ms (120 fps) | 7.8 to 7.9 ms (126 to 129 fps) on all six maps, after the first ten seconds, picture at 64 to 79 % | OK |
| Slowest frame in each 5 seconds | 8.3 ms | 9.3 to 14.2 ms (70 to 107 fps for one frame) | not met for single frames |
| First ten seconds | 8.3 ms | 70 to 75 fps (the menu is held at 60 on purpose), then 121 to 124 | OK |
| Frame time at 1440p | not set | 9.0 to 9.3 ms (107 to 111 fps) | no budget set |
| Graphics card, warmest | not set | 76 to 81 C, back to 58 C or less before the next match | no budget set |
| Memory | not set | 1340 MB at the start, 1382 MB after a match of six minutes | no budget set |
| A whole match, finished build, Last Train | no crash | 352 s to the last kill, 127 to 128 fps, slowest frames in play under 15 ms | OK |
| Finished build without the editor | 8.3 ms | 7.8 to 7.9 ms (126 to 128 fps) on Low Tide, picture at 71 to 74 %, 838 MB on disk of which 261 MB only for finding crashes | OK |

## What the time went on, and what was done
| # | Where | What | Render or game time | Fix |
|---|---|---|---|---|
| 1 | Lumen | took up to 300 pictures of walls every frame | 1.55 to 0.19 ms | 40 pictures a frame, `ApplyGraphics` |
| 2 | HUD | set up its fonts again for every word | 2.4 to 0.36 ms | `BLFont::Get` keeps them |
| 3 | Soldiers | one material per part, light following each part | part of 95 to 117 fps | shared materials, `BLLook::OnlyForShow` |
| 4 | Particles and traffic | whole mesh set up again when one copy moved | about 0.15 ms | only changed places are sent |
| 5 | Nanite | costs the processor time, the walls are simple | about 0.4 ms | off, except on "Best" |
| 6 | TSR smoothing | kept its memory at 3840 x 2160 for a 1920 x 1080 picture | 1.15 of 6.3 ms on the card | `sg.AntiAliasingQuality 2` on "120 fps" |
| 7 | HUD | 37 drawing passes, one for every change from box to line to word | 0.97 to 0.48 ms, 4 passes | shelves in `BLHUD.cpp` |
| 8 | Import leftovers | 331 materials nobody saw, which also stopped the finished game from packing | not frame time | removed by `frames_look.py` |
| 9 | Engine add-ons | 247 came along into the finished game | Frames.exe 368 to 222 MB | `TargetDenyList` in `Frames.uproject` |

## How to read the numbers
The picture shrinks and grows by itself until a frame takes 8 ms. That is why every test landed near 128 fps, and why earlier tries
("fog off: no change", "half the size: no change") said less than we thought. Since build 16 the log shows the size of the picture and the slowest
frame. A saving shows up there first.

## Tried on Low Tide, 1080p
| Change | fps | Picture | Kept |
|---|---|---|---|
| as it was | 127 to 130 | 59 to 69 % | |
| TSR memory at screen size | 129 to 136 | 75 %, the limit then | yes, limit now 100 % |
| one step lower still | 135 to 141 | 75 % | no: expected to flicker more on thin lines, not compared by eye |
| volumetric fog off | 127 to 128 | 65 to 69 % | no |
| shadows one step lower | 126 to 127 | 68 to 69 % | no |
| Lumen light one step lower | 128 to 131 | 67 to 75 % | no |
| Lumen reflections off | 128 to 130 | 59 to 63 % | no |
| no occlusion queries | 126 to 129, but stops of 100 ms | 57 to 60 % | no |
| finished build at 960 x 540 | 154 to 167 | not logged | shows the card sets the pace at 1080p |

## Next
1. Play it by hand. The test player aims like a machine (35 kills, 3 deaths), so it says nothing about how hard the bots feel.
2. Memory went up 42 MB in that match. Look again after an hour of play.
3. Moving soldiers cost about 1 ms of rendering: parts moved in one go.
