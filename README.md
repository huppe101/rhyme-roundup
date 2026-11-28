# Rhyme Roundup

A small original 3D fetch-quest game in C with raylib. Eighteen nursery-rhyme
characters have each lost something; find the things and bring them back, one at a time.

## Build and run

    make        # first run clones and builds raylib 5.5 into vendor/
    ./rhyme
    make test   # headless rules test over 300 shuffles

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

| Input | Action |
|-------|--------|
| W A S D | move (relative to the camera) |
| Mouse | look around, wheel zooms |
| Shift | run |
| Left click (or E / Space) | pick up / swap item, talk to or give to a character |
| Right click or Q | drop the carried item |
| Tab | map with names and your position |
| F or F11 | toggle fullscreen (or start with `./rhyme --fullscreen`) |
| I | item checklist |
| R | restart with a new shuffle (asks first: Y / Enter to confirm, N to cancel) |

Talk to a character empty-handed and a picture bubble shows what they want.
Bring the right thing to score. 18 of 18 ends the game.

See DESIGN.md for the character/item table and code layout.
