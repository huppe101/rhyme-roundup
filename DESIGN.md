# Rhyme Roundup — design

An original 3D fetch-quest game in the "mixed-up nursery rhyme" genre, written in C
with raylib. Eighteen public-domain nursery-rhyme characters have each lost one thing.
Find the things scattered around the land and bring each back to its owner.

The map, layout, models and name are original; nothing is taken from any existing game.

## Rules

- Two control modes, toggled with M. Simple is the default.
  - Simple: arrow keys or WASD only. Left / right turn the player, up / down walk forward /
    back, and the camera stays behind the player's back. Coming within reach of
    an item or character triggers the action once; step away and return to repeat.
  - Advanced: arrow keys or WASD move relative to the camera, mouse looks, scroll zooms,
    left click is the action button.
- Hold Shift to run.
- The action:
  - near a lost item: pick it up (swaps with whatever you carry — one item at a time);
  - near a character: they show a picture bubble of what they want; if you carry
    it, they take it and you score 1.
- Q (or right click in advanced mode) drops the carried item. Tab shows the map, I the item checklist.
- 18 deliveries ends the game. R restarts with a new shuffle.
- No music or rhyme text; characters communicate with pictures only.

## Characters and what they lost

| # | Character | Item | Place |
|---|-----------|------|-------|
| 0 | Old King Cole | bowl | castle (north) |
| 1 | Queen of Hearts | tart | castle (north) |
| 2 | Humpty Dumpty | ladder | the long wall (north-east) |
| 3 | Jack and Jill | pail | the hill with the well (east) |
| 4 | Old Woman of the Shoe | soup pot | shoe house (south-east) |
| 5 | Peter | pumpkin | pumpkin house (south) |
| 6 | Mary | watering can | garden (south) |
| 7 | Bo Peep | sheep | empty sheep pen (south-west) |
| 8 | Little Boy Blue | horn | haystack (west) |
| 9 | Mother Hubbard | bone | cottage (west) |
| 10 | Miss Muffet | spoon | tuffet under the spider tree |
| 11 | Jack Horner | pie | corner cottage (north-west) |
| 12 | The Crooked Man | coin | crooked house |
| 13 | Jack Be Nimble | candlestick | cottage near the square |
| 14 | The Fiddling Cat | fiddle | barn |
| 15 | Tommy Tucker | bread | inn |
| 16 | Wee Willie Winkie | lantern | clock tower |
| 17 | Simple Simon | fishing rod | pond (far north-east) |

## World

One continuous 132 x 132 unit map (no screen flipping), fountain square in the middle,
paths radiating out to the places above. 27 fixed hiding spots; each new game shuffles
the 18 items over them, never closer than 20 units to the owner.

## Code layout

- `src/game.h`, `src/game.c` — world data, colliders, shuffle, pick-up/deliver logic.
  No rendering, so it is testable headless (`./rhyme --selftest`).
- `src/draw.c` — all 3D drawing: items, characters, buildings, terrain.
- `src/main.c` — window, camera, input, HUD, picture bubbles, map.

## Art

Everything is built from raylib primitives with a flat-shading shader, so the game has
no external asset dependencies. Each item has one draw function used for the world
model, the carried model and the bubble icon (rendered to a texture at start-up).
Swapping in CC0 model packs (Kenney, Quaternius) later only means replacing those
draw functions with `DrawModel` calls.
