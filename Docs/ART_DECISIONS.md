# Art decisions

What was decided, why, and what was thrown away. Newest first. Mike decides, Claude builds; anyone who works on Frames starts here.

## 2027-01-01, the night of the people

![Three soldiers in Blender, one in the game, one in a blast, seven guns, a mural on the stage of High Wire](people_guns_walls.jpg)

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

**One frame.** There were three frames with fixed traits. Now everybody has the same frame and picks any trait, gun, look and colour. Look and ability no longer
depend on each other.

## Before that

- **No music.** Only the city, the steps and the guns.
- **Teal shadows, orange lights,** grain and a slightly dirty picture, set once for all maps (`BLLook::Grade`).
- **Stylised realism.** Real materials with roughness you can read, shapes a little too big and too clear.
- **A city without lights.** The skyline is painted as if lit, because real lights cost frames. 120 per second on an RTX 3060 wins over every effect.

## Rules that hold

Other games may set the mood. Nothing gets copied: no characters, logos, names, music or files. What a picture costs is measured before it stays.
