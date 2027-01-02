# 3. Test

## The short way

1. Close Unreal.
2. Write what you want tested into `Tools/test_plan.txt`, one step per line. What is in there now works too.
3. Double-click `3 TEST ON THIS PC.bat`.
4. Read `Saved/Workflow/report.txt`. It should say `The code is built`, `crashed: False` and about 120 frames per second.

`4 KEEP TESTING.bat` does the same again for every `update.zip` that arrives, until midnight. That is how Claude tests on this PC.

The tests go easy on the PC: low priority, half the processor for building, a stop at 83 degrees on the graphics card, and a break after every match.

## The steps

Each line also works by itself in a PowerShell window in this folder, with `Tools\frames` in front.

| Step | What it does |
|---|---|
| `compile` | Builds the code |
| `play HighWire` | A match without anyone at the keys. Measures frame rate and heat |
| `play HighWire -Sneak` | The same, from cover to cover |
| `play HighWire -Hang` | The same, hanging on walls and swinging with both hooks |
| `play HighWire -Cover` | Thrown at walls all over the map, takes cover, walks away. `stuck` must be 0 |
| `film HighWire -Eyes` | 420 pictures through the player's eyes, in `Saved/Film`. Also with `-Sneak` or `-Hang` |
| `film HighWire -Falls`, `-Menu` | Soldiers falling and getting up, the frame screen |
| `check HighWire`, `build HighWire` | For maps, see [step 4](4_MAKE_A_MAP.md) |
| `package`, then `play HighWire -Packaged` | The finished game, and a match in it |

Films take about 1 GB each. The pictures may be deleted once they are a video.

## Frame rate
Settings > Graphics has three levels: 120 fps, Balanced and Best. The first two change the resolution by themselves to
stay inside the frame time (not inside the editor). The settings are in ABLPlayerController::ApplyGraphics.
`3 TEST ON THIS PC.bat` measures them on your card and writes Saved/Workflow/report.txt.

## When something goes wrong

| It says | Do this |
|---|---|
| Unreal is open | Save, close it, run the command again |
| Could not find Unreal | Set `UE_ROOT`, see [step 2](2_OPEN_AND_CHANGE.md) |
| No answer from Unreal | Open the log it names, in `Saved/Workflow`, and search for `Error` |
| No floor under a start | The start hangs over nothing. Look at the numbers in `finish(...)` |
| Bots are cut off | A door is not on their grid. Move it to a multiple of 300 |
| My map is not in the menu | Its line in `BLMaps.h` is missing or has a typing mistake, or the code was not compiled |
| The new build is worse | Close Unreal and copy the file from `Saved/MapBackups` back to `Content/ArenaKit/Maps`, without the date in its name |
