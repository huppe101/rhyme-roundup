# Rhyme Roundup

A small original 3D fetch-quest game in C with raylib. Eighteen nursery-rhyme
characters have each lost something; find the things and bring them back, one at a time.

## Build and run

    make        # first run clones and builds raylib 5.5 into vendor/
    ./rhyme
    make test   # headless rules test over 300 shuffles

## Controls

| Input | Action |
|-------|--------|
| W A S D | move (relative to the camera) |
| Mouse | look around, wheel zooms |
| Shift | run |
| Left click (or E / Space) | pick up / swap item, talk to or give to a character |
| Right click or Q | drop the carried item |
| Tab | big map with names |
| M | show / hide the corner minimap |
| F or F11 | toggle fullscreen (or start with `./rhyme --fullscreen`) |
| I | item checklist |
| R | restart with a new shuffle |

Talk to a character empty-handed and a picture bubble shows what they want.
Bring the right thing to score. 18 of 18 ends the game.

See DESIGN.md for the character/item table and code layout.
