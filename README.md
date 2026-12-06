# Fantástico Laberinto

![Playing it in DOSBox: the hero in a forest clearing, three creatures around him](gameplay.png)

*Fantástico Laberinto* ("Fantastic Labyrinth") is the game I wrote as my final project for
Programming I at the Instituto Tecnológico de Morelia in 1998. It took months of demos to
convince a few professors I had written it. I made the artwork together with Cesar Romero, my friend from high school.

On Tuuron, a small planet with three moons, a false wizard named Hantrox stole the four
elemental gems that keep it alive and turned the labyrinth's people into their guardians.
You have three years left to put the gems back.

Under the art it is one C file, `JUEGO.CPP` (*juego* means game), of 3,189 lines: VESA mode
`101h` (640 by 480, 256 colors) with 64K bank switching by hand in real mode, its own keyboard
and timer interrupt handlers, palette fades through the VGA DAC, and raw 640x480 images with
their palette appended.

## Run it

With [DOSBox Staging](https://www.dosbox-staging.org): `dosbox --set "dosbox machine=svga_s3" JUEGO.EXE`, then click *Iniciar Juego*
(start game). The game needs a mouse for its menus; arrows move the hero, `Enter` attacks.

To rebuild, run `TCC -ml -a- -2 -K -O JUEGO.CPP` with Turbo C++ 3.0 in DOS or DOSBox.
The compiler needs its `BIN`, `INCLUDE`, and `LIB` directories configured.

## Read more

[Fantástico Laberinto](https://kronuz.com/projects/early-work/flab/) on my blog.

Part of my [early work](https://kronuz.com/projects/early-work/), the projects from my first website, recovered from an old backup.

Released under the MIT license, see `LICENSE`.
