# Flab development log

## December 5, 2026

The 1998 renderer keeps 307,200 bytes of background pixels in conventional memory. The game uses those pixels to erase moving sprites and to restore the room after a menu closes. Title and menu art already live in separate raw files. The room background can be rebuilt from its 19 × 15 tiles.

The bank table reserves 960 bytes for 1,920 bytes of entries. The final screen bank holds 45,056 bytes, but the screen copy reads 65,536. The pixel routines look up the row before clipping it, and F12 runs a DOS file write inside IRQ 1. Enter's attack scan skips the direction the hero faces. [The 640K Labyrinth](https://kronuz.com/blog/the-640k-labyrinth/)

The original sheets already mirror three of the eight directions. Each of the five actor files contains 20 nonblank frames. The hero sheet is 64 bytes short and the loader pads the last two rows with transparent pixels.

Turbo C++ 3.0 builds the game inside DOSBox Staging 0.83.1. The build uses the large model, byte-packed records, and unsigned plain `char`. The 21-byte actor record matches both original map files.

The room cache holds eight 1 KiB tiles, and the HUD keeps a 32 × 480 strip. The title and menu stream to the VGA bank window one scanline at a time. The renderer now resolves artwork once per tile, including whether to flip it or darken it.

`S4.RAW` matches `S2.RAW` byte for byte, and `S5.RAW` matches `S3.RAW`. The guardian widens its shoulders and wears green armor. The specter floats, tapers at the hem, and has a violet cloak. Both reuse the original direction and attack frames with two 1 KiB work buffers.

OpenLegends has four cardinal animation tracks. Its player sheet is 128 × 256 pixels with 16 × 16 frames. Its 288 × 104 guard sheet has 24 × 16 north/south walk frames and 16 × 16 east/west frames. The guard script has named walking, hit, falling, and death states. Flab retains its eight directions and adds a brief hit flash to its own sprites.

The room graph reaches all 25 rooms. The gem in room 1 at (4, 3) needs a diagonal passage between wall tiles. The pathfinder preserves that passage and uses cell reservations to keep moving actors apart.

Enter checks the direction the hero faces first. Hunters close in, timid enemies back away, guardians pursue after a hit, and wandering specters retaliate. The AdLib score uses two FM voices, with a third voice for attacks, defeats, gems, and doors.

### DOSBox verification

Both builds use Turbo C++ 3.0 with `-ml -a- -2 -K -O`. The benchmark runs DOSBox Staging 0.83.1 with an S3 Trio64, fixed 30,000 cycles, and XMS, EMS, and UMB disabled. It samples `farcoreleft()` after loading the graphics and times one render and VGA copy of each of the 25 original rooms. The baseline has build compatibility changes and bounds fixes for the bank table and copy.

| Measurement | Baseline | Updated |
| --- | ---: | ---: |
| Free conventional memory after graphics load | 85,072 bytes | 418,144 bytes |
| Timer ticks to draw and display all 25 rooms | 5,052 | 814 |

The game leaves 333,072 more bytes free after loading. The 25-room render and copy takes 16.1% of the baseline ticks.

A scripted tour over the original map completed 25 room crossings, collected all four gems, and reached the victory menu and Daniel's dedication. The tour had 512 KiB of emulated video RAM and ran under `LOADFIX -256`. Combat was tested separately with live enemies. The checks covered the facing-tile attack, a timid enemy's retreat, and a guardian's counterattack.

The bank check wrote and read both sides of all four VGA bank boundaries. The deferred screenshot wrote 307,200 bytes. Both original map files loaded, and the saved round trip was 16,507 bytes. A modified guard sheet loaded through the optional override path. The built executable reached VESA mode 101h through `./play flab`.

An emulator audio capture peaked at −31.9 dBFS while the FM score played and reached −91 dBFS after the mute key. The audio backend and its effects run without loading samples.

### Connected tree canopies

The grass tracks connected edges and corners and selects painted borders from `LAND.RAW`. The first canopy renderer drew each tree in full and added foliage strips between pairs. Dense stands still showed the repeated tree outlines and small gaps.

Each quarter of a cluster tile now checks its two side neighbors and the diagonal. Shared edges fill with foliage, exposed edges have uneven outlines, and a missing diagonal leaves a notch. The texture and crown shading come from `TREE.RAW`.

Matched DOSBox captures of rooms 7, 8, 12, and 19 show continuous foliage across the middle of all 337 shared edges. The pixel comparison found changes in 268 connected tree tiles. All 29 isolated trees and all other tiles match the first canopy renderer pixel for pixel.

In a matched run at 30,000 cycles with 512 KiB of video RAM, drawing all 25 rooms took 814 ticks with the first canopy and 819 with the connected canopy. Free conventional memory after loading was 419,856 and 419,472 bytes, respectively.

### Four-way movement and pickups

The original map has 4,181 tiles reachable with diagonal steps and 3,886 reachable with cardinal steps. Eight openings across seven rooms reconnect the difference. The changed map reaches all 4,181 original tiles and the eight openings through cardinal steps. The openings in rooms 1 and 18 each shorten the left inner wall. The load routine applies the same openings to legacy saves.

The hero's click route prefers an open detour around an occupied cell. Where an actor temporarily blocks the only route, the hero waits and retries with the same destination. Physical movement still reserves cells for each actor. When two arrow keys are held, the most recently pressed axis wins.

Standard clerics retreat from the nearby hero. Five of the 23 spectral clerics on the original map also retreat. The retreat search can move sideways out of a pocket and takes the farthest available refuge if the desired separation is out of reach. Damage uses the current position of each animated sprite. A fleeing enemy at the 32-pixel reach boundary can take a hit and is out of reach one pixel farther away.

The map places seven blue elixirs, five purple vials, two gold amulets, and three green hearts on optional floor tiles. An elixir restores up to 40 energy, a vial deals 24 damage, an amulet adds two points of sword damage, and a heart restores a lost life. The route finder prefers a short detour around poison. All four gems are reachable with the poison tiles excluded.

The black box above the energy bars is part of the original sidebar art. The first version used it for a silver ward that absorbed one strike. The current game uses it as a one-piece equipment slot. A shield halves enemy damage on every hit, a sword adds five damage, boots speed up walking, a shackle slows walking and reduces damage by three, and a veil reduces visibility. Saves with a held ward load it as a shield.

The cardinal DOSBox tour crossed 27 room boundaries and reached the original ending. It covers all four gems with roaming enemies disabled. The combat fixtures cover a temporarily blocked route, a cleric fleeing around a corner, the 32-pixel melee boundary, and the pickup effects.

A gear swap drops the previous piece in the cell the hero just vacated. That cell belongs to the hero until the movement finishes. The source checks its ownership before starting the swap, and one cardinal step back recovers the piece. The save stores equipped gear in a spare map header field and dropped gear in the ordinary map cells.

One tile took 28 updates in the boots test, 34 with an empty equipment slot, and 44 with the shackle. The veil draws alternating pixels of the hero's sprite and reduces the distance at which an enemy notices the hero.

Eleven of the 84 enemies on the original map leave loot. An eligible enemy leaves its item on its occupied floor tile. Leaving a room or saving while a defeated enemy is still moving preserves the pending drop. Defeated actors and their loot use the same legacy map and save sizes.

## December 6, 2026

### Mouse cursor redraw

The game used to hide and restore the software cursor even when the lives indicator had nothing to draw. Overlapping sprites also hid it while erasing and repainting. Pixel writes now update the saved background under opaque cursor pixels, and screen reads see that background. The cursor updates once when its position or shape changes. The life markers and both energy bars redraw when their values change.

A DOSBox fixture copied a scanline under the cursor across the 64 KiB VGA bank boundary. The cursor stayed visible, and moving it revealed the new pixels. An actor refresh left the cursor visible, and 12 updates with unchanged HUD values wrote zero pixels.

### Forest colors and texture

The first connected canopy used one green patch for all three tree types. The new renderer keeps the original crowns, berries, and trunks from `TREE.RAW`. It fills transparent pixels inside the connected outline with texture sampled from the matching tree, mixing in the neighboring type near a join.

Matched DOSBox captures of rooms 7, 8, 12, and 19 preserved 193,608 opaque sprite pixels in connected stands. Those pixels show 36 palette entries, up from 17 in the previous renderer. All 336 shared edges in the sample have a solid center, and the 29 isolated trees match the previous captures pixel for pixel.

In a matched run at 30,000 cycles with 512 KiB of video RAM, drawing and displaying all 25 rooms took 819 timer ticks before these two changes and 814 after. Free conventional memory after loading the graphics was 413,792 bytes before and 414,608 after.

### Larger items

The nine pickup and gear icons scale from 13 × 13 to 17 × 17 on the floor and in the equipment slot. The four quest gems gain two pixels in each dimension and keep their original 32 × 32 frames. Both changes reuse the original colors and add no sprite buffers.

Matched DOSBox captures show more visible pixels for every floor item. The elixir grows from 68 to 110 visible pixels. The equipment slot contains the larger shield and sword, and the underlying pixels restore cleanly after swapping and clearing gear. Removing each floor item also restores its tile pixel for pixel.

### Wall caps at the cardinal passages

The first openings in rooms 1 and 18 removed the left wall cap and exposed a straight wall tile. Each room now shortens the matching right wall by one tile and uses the original cap on both new ends. The map and the save loader apply the same six tile changes.

DOSBox captures match all four original cap sprites pixel for pixel. The route finder crosses each gap in two cardinal steps. The original map and an existing save load with the same wall layout, and reapplying the changes preserves an actor occupying an open tile. All 25 rooms remain reachable, with 4,191 accessible tiles compared with 4,189 before the matching openings.

### Local save files

`MAPA.SAV` belongs to the player and is ignored along with the temporary save files, screenshots, compiler object file, and local VS Code settings. On a fresh checkout, Load shows a short message and returns to the menu. DOSBox checks covered the missing save, starting from `MAPA.DAT`, saving and reloading, and loading an existing save.
