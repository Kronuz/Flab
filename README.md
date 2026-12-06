# Fantástico Laberinto

![Playing it in DOSBox: the hero in a forest clearing, three creatures around him](gameplay.png)

*Fantástico Laberinto* ("Fantastic Labyrinth") is the game I wrote as my final project for
Programming I at the Instituto Tecnológico de Morelia in 1998. It took months of demos to
convince a few professors I had written it. I made the artwork together with Cesar Romero, my friend from high school.

On Tuuron, a small planet with three moons, a false wizard named Hantrox stole the four
elemental gems that keep it alive and turned the labyrinth's people into their guardians.
You have three years left to put the gems back.

The game lives in one source file, `JUEGO.CPP` (*juego* means game). It runs in VESA mode
`101h` (640 by 480, 256 colors) with 64K bank switching in real mode. It has its own keyboard
and timer interrupt handlers, palette fades through the VGA DAC, and raw 640 × 480 images with
their palette appended.

## Run it

Run `dosbox --set "dosbox machine=svga_s3" JUEGO.EXE` from this directory with [DOSBox Staging](https://www.dosbox-staging.org).
Press a key to leave the title screen, then choose *Iniciar juego*.

- Use the arrow keys or click a tile to walk north, south, east, or west. Click the edge of a room to walk to an exit.
- Press Enter or click an enemy to attack within reach. Right-click or press Space to stop.
- Press F1 for help, F2 to save, F3 to load, and M to toggle AdLib music and effects.
- Press F12 to save the 640 × 480 indexed screenshot as `SCREEN.RAW`.

Walking onto a pickup uses it. Blue elixirs restore 40 energy, purple poison takes 24,
gold amulets strengthen the sword, and green hearts restore one life.

The box above the energy bars holds one piece of equipment. Picking up another piece
leaves the old one on the tile the hero just walked from.

| Equipment | Effect while carried |
| --- | --- |
| Silver shield | Halves enemy damage, rounded up |
| Sword | Adds five damage per strike |
| Boots | Speed up walking |
| Shackle | Slows walking and takes three damage off each strike |
| Veil | Makes the hero partially transparent and harder to notice |

Some enemies leave a pickup on their last tile when defeated.

To rebuild, run `TCC -ml -a- -2 -K -O JUEGO.CPP` with Turbo C++ 3.0 in DOS or DOSBox.
The compiler needs its `BIN`, `INCLUDE`, and `LIB` directories configured.

The actor sheets reserve one blank 32 × 32 frame, followed by four groups of five frames
for standing, the first stride, the second stride, and attacking. Each group is ordered
south, north, east, southeast, northeast. Flab mirrors the last three to face west.
Replacing the duplicate `S4.RAW` or `S5.RAW` with a sheet in this format uses that sheet
for the guardian or specter.

## Read more

[Fantástico Laberinto](https://kronuz.com/projects/early-work/flab/) on my blog.

Part of my [early work](https://kronuz.com/projects/early-work/), the projects from my first website, recovered from an old backup.

Released under the MIT license, see `LICENSE`.
