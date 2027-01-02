# 1. Play

1. Double-click `1 PLAY THE GAME.bat`. The first time it packs the finished game, which takes a few minutes. After that it starts at once.
2. Choose Play, build your frame on the two pages Guns and Suit, and press Deploy.
3. Another map: Main menu > Map. Too dark or too bright: Settings > Brightness.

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
| Scoreboard (hold) | Tab | View |
| Pause menu | P or Esc (inside the editor, Esc stops play, so use P) | Menu |

## Moves
Wall run: sprint, jump beside a wall and keep holding W.

Kick off: jump during a wall run, or just after it. You fly where you look, a little faster every time, and get the
double jump back. Kick from wall to wall without landing to keep building speed.

Slide hops: slide, tap Space, land with the slide key still held, tap Space again. Every hop out of a slide adds
5 km/h, up to 76. Holding Space alone keeps your speed but adds none.

Air strafing: in the air, let go of W, hold A or D and turn the view the same way. The arc picks up speed. A fresh
direction right after a jump bends the flight.

Wall hang: hold E next to a wall, in the air or in a wall run. Your hand drags along it and takes your speed, then you hang there by your left arm and shoot
with the right, a little less exact, for as long as you hold E. Let go with W held and you run on with the speed you have left, let go without it and you drop.
Jump kicks off the way you look. After 4.5 seconds at rest your arm gives; the bar shows how long it still holds.

Two grapples: each hook recharges on its own, so let go of one and throw the next. The marks over Q show how many are ready.

Swinging: look at the hook and you are pulled to it, look past it and you swing under it. The rope gets shorter, so every swing gains speed. Let go on the way
up. The hook holds on to walls, signs, houses, the railway, drones and flying cars, and goes along with those that fly. Two small brackets show where it will
hold; when nothing is straight ahead it finds something close to the crosshair.

Cover is a move, not a stop: press E towards a wall up to 5.5 m away and you dash into it, out of a run or a slide too. With a direction held, E goes on to
the next one. Jump into the wall vaults it, jump away from it leaves at full run.

Cover: press E at a wall. The camera steps behind your shoulder and you slide along the wall with your back to it, and the lower it is, the lower you hide: bent, kneeling, or sitting on the ground.
Hold aim at its end to lean out, or behind a low wall to look over it. Enemies hardly notice you there and do not hear your steps. The line
above the moves says whether you are hidden. E, jump, walking away or pushing on past its end lets go.

Ledge peek: hold W and Space at a wall of 1.6 m or more. You hang at the edge with your gun over it. A and D go along
the edge, letting go of Space climbs over, letting go of W or pressing slide drops.

Ledge launch: tap Space while you climb over, or just after, with W held. You fly off the top at 49 km/h or more.

Frame grapple: stand still and grapple the ground up to 14 m away, or do it after a double jump. The rope snaps you
forward. Jump as you touch down to keep the speed.

Against people: slide into an enemy at 27 km/h or more and he goes down (+25). Aim the grapple at somebody within 19 m and he comes
flying to you instead, once every 5 seconds. Blasts throw soldiers, bodies and canisters. Whoever lives through it gets up again.

Equipment: throwing knives kill in one hit and can be picked up again. Hold the grenade key to cook it, let go to throw.
A claymore goes off when an enemy walks in front of it.

Every key can be changed under Controls. Emblems, colours and achievements are under Emblems. The numbers behind the
movement are in BLMovementComponent.h (Kit), those of guns, attachments and equipment in BLWeaponData.h.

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
