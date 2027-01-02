# Art decisions

What was decided, why, and what was thrown away. Newest first. Mike decides, Claude builds; anyone who works on Frames starts here.

## 2027-01-01, 21:51: after Mike's first playtest of the new moves

**One look.** Neon noir stays, the other six are gone, with their code. A brightness slider in the settings does what a second look was good for.

**The hang is held, not pressed.** Pressing E at 60 km/h missed the wall. Now he holds it, the next wall is his, and the hand takes the speed first. So it is also the
brake of the wall run.

**Cover only where he fits.** A dash now asks first whether his whole body fits at that wall and can get there, fences nobody sees included, and slows down before it.
How he hides depends on the height: he sits, kneels, bends or stands.

**The grapple swings.** Looking at the hook pulls as before, which he liked. Looking past it swings, and it holds on to everything that hangs in the air.

## 2027-01-01, 21:15: Neon noir

Mike likes Street film and Noir and asked for both in one: muted tones, vibrant surroundings. Neon noir is the grade of Street film, then one pass
(`ArtSource/noir.hlsl`): what has little colour (concrete, sky, rain, floor) goes grey and darker, what has much (neon, screens, red metal, enemy
lights) gets two fifths more. Of three strengths he chose the middle between the second and the one nearest to noir. It is now the first style and what everybody starts with. 

## 2027-01-01, evening: six looks to choose from, cover, bodies that hold together

**The look is open again.** Mike wants to try until he likes one. So the whole picture can be drawn in six ways, switched with F6 while playing or in Settings:
Street film (as before), Ink (outlines, printed dots), Brush (flat strokes), Arena (bright and clean), Noir (grey, only hot colours stay), Poster (six inks on paper).
One line of numbers each in `BLLook.cpp`, drawn by `ArtSource/ink.hlsl` and `style.hlsl`. Which one stays is his decision; the others go then.

**Cover shows the man.** The game stays in first person. In cover (E at a wall) the camera steps behind his shoulder, because hiding is only fun when you see that you
are hidden. Aiming leans him out and goes back to his eyes, so a shot is still a shot in first person. His leaning head can be seen and hit.

**Arms with joints.** The gloves were stiff and stuck to the gun. Now there are two arms on Epic's skeleton: shoulders go with the eyes, hands with the gun, elbows
follow. The reload is Epic's rifle reload, seen from the gun, and the magazine really comes out (`split_magazines.py` cuts it from the finished model).

**Nobody jumps between poses.** When a pose changes too fast for a human joint, the difference melts away in a twentieth of a second (`BLSmooth.h`). Knees take
landings, feet stay where they stand while he turns, toes and gun stay out of walls, and a fallen man gets up next to where he lies, never through a wall.

## 2027-01-01, the night of the people

![Three soldiers in Blender, one in the game, one in a blast, seven guns, a mural on the stage of High Wire](../pictures/people_guns_walls.jpg)

**People, not robots.** The bots were robots in armour. They are now people with machine parts: one machine arm, a jaw, a pair of legs, an eye that glows.
A face makes it clear who shoots at you, and the machine parts are the one place where colour and light go.

| Look | Body | What you notice first |
|---|---|---|
| Plated | Manny | Helmet with one glass eye, plate carrier, radio, orange |
| Runner | Quinn | Machine legs, hair like a crest, glowing tattoos, yellow |
| Coat | Manny | Hood, mask, half a face of black metal, a long coat that is real cloth, blue |

**Epic's Manny and Quinn underneath.** LocoDev's ragdoll videos show Epic's mannequin, and it moves like a person because its skeleton is one. So every
character stands on that skeleton now: same bones, same proportions, 1.8 m tall. That also brings Epic's rifle animations: eight ways to walk and eight to run.
The bodies are allowed in Unreal games but not in a public project, so `Tools\frames people` takes them from your own Unreal, and `make_people.py` dresses them.
The heads come from MakeHuman (CC0). Clothes, plates, arms and paint are made for this game.

**Code stays in charge of the body.** The animation is a suggestion. Aim, stairs, hits, being knocked over and getting up are worked out on top of it, and in a
fall Jolt takes over all of it.

**Dark gear, one paint.** Cloth and metal stay between black and grey. Each look gets one paint colour and one light colour, and the player picks them. In a
street full of neon the quiet silhouette reads better than a loud one.

**Cloth as a graph of nodes.** The coat hangs from the belt and swings by Unreal's Chaos Cloth. Its nodes can be opened and changed in the editor:
`/Game/Cloth/CA_CoatSkirt`, built by `Tools/make_cloth.py`.

**Guns without brands.** Seven guns drawn from scratch: real proportions, real parts, worn edges, stamped serials. No maker's names and no copies of one model.

**Ten murals.** Big, flat, loud shapes against wet concrete, as in games with a strong paint style, but every letter and face was drawn for Frames
(`make_graffiti.py`). They hang where a route begins, so they are signposts too.

**High Wire.** The newest map is made for the moves: long walls to run along, a street to fall into, cables over it. Names, signs and shapes are ours.

**Suits in parts.** Head, chest, both arms and legs come from any of the three suits, each in its own colour. The three models stand in one pose and every one
shows only its own parts; the rest of it is shrunk to nothing inside the body. So nothing had to be modelled twice, and a new suit brings five new parts.

**One frame.** There were three frames with fixed traits. Now everybody has the same frame and picks any trait, gun, look and colour. Look and ability no longer
depend on each other.

## Before that

- **No music.** Only the city, the steps and the guns.
- **Teal shadows, orange lights,** grain and a slightly dirty picture, set once for all maps (`BLLook::Grade`).
- **Stylised realism.** Real materials with roughness you can read, shapes a little too big and too clear.
- **A city without lights.** The skyline is painted as if lit, because real lights cost frames. 120 per second on an RTX 3060 wins over every effect.

## Rules that hold

Other games may set the mood. Nothing gets copied: no characters, logos, names, music or files. What a picture costs is measured before it stays.
