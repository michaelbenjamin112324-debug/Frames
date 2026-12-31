# Performance profile: full game
Measured on Mike's PC (Ryzen 5 5600X, RTX 3060, 64 GB) at 1920 x 1080, Graphics on "120 fps", eight bots fighting, 35 seconds a map,
in the editor's game mode with `Tools\frames play`. The player stands still in these matches: moving fast by hand has not been measured.

## Budget
| Metric | Budget | Measured | Status |
|---|---|---|---|
| Frame time at 1080p | 8.3 ms (120 fps) | 7.7 to 7.9 ms (126 to 130 fps) on all six maps, after the first ten seconds | OK, little to spare |
| First ten seconds of a match | 8.3 ms | 70 to 75 fps in the menu and while loading, then 121 to 124 | WARNING |
| Frame time at 1440p | not set | 9.0 to 9.3 ms (107 to 111 fps) | no budget set |
| Graphics card, warmest | not set | 76 to 81 C, back to 58 C or less before the next match | no budget set |
| Memory | not set | | NOT ASSESSED |
| Finished build without the editor | 8.3 ms | | NOT ASSESSED |

## What the time went on, and what was done
| # | Where | What | Render or game time | Fix |
|---|---|---|---|---|
| 1 | Lumen | took up to 300 pictures of walls every frame | 1.55 to 0.19 ms | 40 pictures a frame, `ApplyGraphics` |
| 2 | HUD | set up its fonts again for every word | 2.4 to 0.36 ms | `BLFont::Get` keeps them |
| 3 | Soldiers | one material per part, light following each part | part of 95 to 117 fps | shared materials, `BLLook::OnlyForShow` |
| 4 | Particles and traffic | whole mesh set up again when one copy moved | about 0.15 ms | only changed places are sent |
| 5 | Nanite | costs the processor time, the walls are simple | about 0.4 ms | off, except on "Best" |

## Tried, and what it gave
- Volumetric fog, film grain and bloom off: no change. They stay on.
- Half the picture size: no change at 1080p. The processor sets the pace, so the picture is now drawn finer instead (80 % instead of 60 %).
- Walls and floors in batches, 395 actors down to about 90: no change in frame rate, but smaller maps. They stay in batches.

## Next
1. Measure the finished build (`Tools\frames package`, then `play -Packaged`).
2. Moving soldiers cost about 1 ms of rendering and 1.7 ms of game time: fewer parts, then parts moved in one go.
3. Load the shaders before the match starts, so the first seconds are smooth.
