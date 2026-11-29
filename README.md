# Rhyme Roundup

![Rhyme Roundup: the road to Banbury Cross, with the castle behind it](assets/screenshot.png)

Rhyme Roundup is a small, original 3D fetch-quest game for all ages. Eighteen
nursery-rhyme characters have each lost one thing, and the things are scattered
all over the land. Walk around, find them, and bring each one back to its owner.

- You can only carry one thing at a time; picking up another swaps them.
- Nobody speaks. Walk up to a character and a picture bubble shows
  what they are missing.
- Bring the right thing and you score a point. Return all 18 to finish.
- Every game shuffles the hiding places, so no two rounds are the same.

![Old King Cole showing a picture of the bowl he lost](assets/screenshot-bubble.png)

## Built with

| What | Used for |
|------|----------|
| C (C99) | all game code, about 3,300 lines in `src/` |
| [raylib 5.5](https://www.raylib.com) | window, input, 2D/3D drawing; linked statically |
| OpenGL 3.3 / GLSL 330 | a lit shader (sun, sky light, baked sun shadows, haze, filmic tone mapping) and a sky shader |
| make + clang | build (`make`, `make test`, `make app`) |
| sips, iconutil, codesign | macOS app bundle and icon (`make app`) |

There are no model, texture or sound files. Every building, character and item
is assembled in code from basic shapes. The world is Nursery Valley: a 7 x 5
grid of "screens" (A1 to G5) joined into one walkable valley, with a castle
and four walled homes in the middle, Banbury Cross at the centre, the shoe
house in the east, the crooked house in the west, a river along the south and
three screens in the north-east where it is always night. The valley (ground,
mountains, river, trees, grass and all buildings) is generated once at
start-up and baked into a few meshes, and the item pictures in the
bubbles are rendered from those same models when the game starts. The world,
characters and name are original to this project.

## Build and run

    make        # first run clones and builds raylib 5.5 into vendor/
    ./rhyme
    make test   # headless test: rules over 300 shuffles, and that every place can be walked to

## macOS app

    make app    # builds "dist/Rhyme Roundup.app"

raylib is linked statically into the binary, so the app has no third-party
dynamic libraries; only Apple's own system frameworks are loaded at run time
(macOS does not allow those to be linked statically). The script checks this
with `otool -L` and fails if anything else shows up. The bundle is ad-hoc signed
and built for the architecture of the Mac that builds it.

All models, item pictures and the shader are generated in code and compiled
into the binary, so the only asset file is the app icon (`assets/icon.png`,
rendered by `./rhyme --icon`), which is converted to `AppIcon.icns`.

## Controls

The game starts in **simple** mode. Press **M** to switch between the two.

**Simple (default, keyboard only)** — the camera stays behind you and turns with you.

| Input | Action |
|-------|--------|
| Up / Down (or W / S) | walk forward / back |
| Left / Right (or A / D) | turn (the view turns with you) |
| Walk up to an item | pick it up, or swap it for the one you carry |
| Walk up to a character | they show what they want, and take it if you carry it |
| Shift | run |
| Q | drop the carried item |

Things happen once per approach: to swap back or ask again, step away and walk up again.

**Advanced** — mouse look, and you click to act.

| Input | Action |
|-------|--------|
| Arrow keys or W A S D | move (relative to the camera) |
| Mouse | look around, wheel zooms |
| Shift | run |
| Left click (or E / Space) | pick up / swap item, talk to or give to a character |
| Right click or Q | drop the carried item |

**Both modes**

| Input | Action |
|-------|--------|
| M | switch between simple and advanced controls |
| Tab | map with names and your position |
| F or F11 | toggle fullscreen (or start with `./rhyme --fullscreen`) |
| I | item checklist |
| R | restart with a new shuffle (asks first: Y / Enter to confirm, N to cancel) |

Talk to a character empty-handed and a picture bubble shows what they want.
Bring the right thing to score. 18 of 18 ends the game.

See DESIGN.md for the character/item table and code layout.
