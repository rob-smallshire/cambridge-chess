# Cambridge Chess: Stanback's chess program for Acorn Panos

![The title screen: King's College Chapel by moonlight, behind a chessboard](docs/images/title.png)

John Stanback's chess program of 1987, from which GNU Chess grew, running under
Panos on Acorn's 32016 Second Processor for the BBC Micro.

It was developed on an emulator, Beebium, and runs on real hardware with a 32016
Second Processor or a Cambridge Co-Processor. It probably also runs on an Acorn Cambridge
Workstation, though we haven't tried.

## What you need

- A BBC Micro with a 32016 Second Processor and 1 MB of memory, or an emulation
  of one, running Panos 1.40. The game has not been tried with less memory.
- To play: the game disc, `cambridge-chess-<version>.ssd`.
- To build: the source disc, `cambridge-chess-source-<version>.ssd`, an ADFS hard
  disc, and Acorn's 32000 C compiler installed in Panos.
- To do either without any drives, from an Econet file server:
  `cambridge-chess-<version>.zip`.

All three are with the latest
[release](https://github.com/rob-smallshire/cambridge-chess/releases/latest).
`<version>` is the release's, with `_` for `.`: `2026_2` for 2026.2.
Both discs are 80-track, single-sided DFS. Each of the three has a `readme-txt`.

In Beebium 0.27.0 or later, the machine to choose is the preset
"Model B+, 32016 Copro (6 MHz)", which has Panos and the compiler on its hard disc.
Put whichever disc you want in drive 0.

At the `*` prompt type `*Panos`, and wait for the `->` prompt.

## Play the prebuilt game

With the game disc in drive 0:

```
-> dfs::0.chess
```

It asks for a response time in seconds. 30 is a good start: RETURN alone gives the
original's 400, which is a long wait. See [How to play](#how-to-play).

![A game in progress: Black's bishop has just retreated to d6](docs/images/game.png)

## Build it on Panos

With the source disc in drive 0:

```
-> dfs::0.install
-> build
-> chess
```

- `install` copies the source to `adfs::0.$.chess` and makes that the current
  directory. For another place, add for example `-dir adfs::0.$.games.chess`; the
  directory above it must exist.
- `build` compiles the five modules and links them into `chess-rif`. It takes under
  ten minutes at a real machine's speed, and stops at the first error.
- `chess` plays the game you have built.

To check the build, type `chess bench 3 mate4-dat`. After about 24 seconds it should
end with `move g5f7  score 790  nodes 2258` and the time taken.

## Play and build from an Econet file server

The zip has both the prebuilt game and the source, for a 32016 with no
drives of its own whose Panos comes from the file server. Copy it to the server and
unpack it there with SparkFS, SparkPlug or another archiver which keeps Acorn file
information. It makes one directory, `Chess`. If that is at the root of the server,
then in Panos:

```
-> set dir nfs:$.Chess
-> chess
```

To build it, log on as a user who may write to that directory, and type `build`.
Nothing needs installing first, because the compiler's temporary files go to the
server too.

Panos keeps `chess-c` on ADFS and NFS as the file `chess` in a directory `_c`, and so
on for its other types, unlike DFS where it is `c.chess`. The archive is laid out to
suit. Its files have the RISC OS type Text, which is what Panos gives every file, even
programs.

## How to play

The board is drawn in MODE 0, and black lines mark the squares of the last move. Start
the game with `chess text` for a board of letters instead: there Black's pieces are marked
`*`, and `N` is a knight.

You are White, at the bottom, and move first. Type each move or command at `Your move is?` and press RETURN. Use small
letters: capitals are not understood.

### Moves

|                |                                                                        |
|----------------|------------------------------------------------------------------------|
| `e2e4`         | move from one square to another, captures included                     |
| `nf3`, `pe4`   | the same by piece and destination, if only one such piece can go there |
| `o-o`, `o-o-o` | castle on the king's or the queen's side (the letter o, not zero)      |
| `a7a8`         | a pawn reaching the last rank always becomes a queen                   |

If a move is not legal, or is mistyped, it simply asks again.

### Commands

|               |                                                                                                   |
|---------------|---------------------------------------------------------------------------------------------------|
| `quit`        | leave the game. It does not ask, or save                                                          |
| `switch`      | change sides. The computer then moves for the side you had, so type it first of all to play Black |
| `go`          | pass: the computer moves again                                                                    |
| `both`        | the computer plays both sides. Only ESCAPE stops it                                               |
| `undo`        | take back one move. Type it twice to take back the computer's reply and your own                  |
| `hint`        | suggest a move. It means nothing (`a1a1`) just after a move from the opening book                 |
| `time`        | change the response time                                                                          |
| `post`        | show or hide the line of play the computer is considering, and its score                          |
| `reverse`     | turn the board round                                                                              |
| `redraw`      | draw the screen again                                                                             |
| `set`         | set up a position, as below                                                                       |
| `save`, `get` | save a game, or load one                                                                          |
| `list`        | write the moves so far to the file `chess-lis`                                                    |
| `help`        | list the commands                                                                                 |

ESCAPE abandons the game at once, even while the computer is thinking.

**Answer 30 when it asks for the response time.** That is seconds for each of the
computer's moves, and makes a reasonable game on a 32016. RETURN alone gives 400, nearly
seven minutes a move. To change it during a game, type `time`.

The response time is a target. The computer may take up to three times as long over a
difficult move, and replies at once from its opening book. While it thinks, the number
at the top right is how many moves ahead it is looking.

### Saving a game

`save` and `get` ask for a file name. End it with `-dat`, as in `mygame-dat`; RETURN
alone means `game-dat`. An existing file of that name is replaced without warning. Files
go in Panos's current directory unless you give a full name:

- `dfs::0.mygame-dat` is on the floppy in drive 0;
- `nfs:&.mygame-dat` is in your own directory on an Econet file server.

The sample position is `mate4-dat`. Type `get`, its name (`dfs::0.mate4-dat` from the
game disc), then `switch`. With 300 seconds a move the computer mates in four,
beginning `g5f7`.

### Setting up a position

After `set`, type a piece and its square, such as `ke1` or `pa7`. The pieces are `k`,
`q`, `r`, `b`, `n` and `p`, and any other letter empties the square. You start by placing
White's; `c` changes to the other colour and back. `#` clears the board and `.` finishes.

### What it does not do

- It does not recognise stalemate.
- `undo` does not turn a promoted pawn back into a pawn, or restore one taken *en
  passant*.

## Build it from this repository

`tools/build-panos.sh` does all of that on an emulated machine and makes the discs and
the archive in `dist/`. It needs only [uv](https://docs.astral.sh/uv/), which
installs Beebium and the other tools from PyPI in the versions `uv.lock` gives. To use a
Beebium source tree with a built server instead, set `BEEBIUM_DIRPATH` to where it is.

`tools/check-host.sh` and then `tools/check-panos.sh` see that the program finds the same
moves on a modern machine as in Panos. GitHub Actions does all this for every change, and
publishes a release for a version's tag: see `.github/workflows/build.yml`.

The version, such as 2026.1, is the year and the release within it. To make a release:

```
uvx bump-my-version bump n     # or bump year, for the first in a new year
git push --follow-tags
```

`make` builds the same source for a modern machine, for testing. Run it in
`original/`, where its opening book is: `../build/chess-host`.

## Porting other programs

What this port taught us about Panos, Acorn's C compiler and the tools that drive
them is in [Notes on the Acorn 32016 Second Processor](https://github.com/rob-smallshire/acorn-32016-notes). It covers the
compiler's faults and their workarounds, the method used here as a guide to porting
another C program, driving Panos from a script or an AI agent with Beebium, and
making DFS floppies and Econet archives. The small programs that tested the
compiler are there too.

## What is here

| | |
|---|---|
| `original/` | the program as posted to Usenet, and where we got it |
| `src/` | the port |
| `panos/` | the command files and readmes for the discs and the archive |
| `PORTING.md` | what was changed and why |
| `tools/build-panos.sh` | builds the program on an emulated machine and makes the discs and the archive |
| `pyproject.toml` | the Python tools which do this, for `uv` |
| `.bumpversion.toml` | where the version is kept; `src/version.h` gives it to the program |
| `tools/make-discs.sh` | makes the discs and the archive |
| `Makefile` | builds the same source on a modern machine, for testing |

## Credits and licence

The program is by John Stanback, with changes for BSD Unix by Rich Salz. The port to
Panos was made in December 2026 by Dr Robert Smallshire and Claude Opus.
The title screen is set in Libre Baskerville, by the Libre Baskerville Project Authors,
under the SIL Open Font License (`tools/fonts/OFL.txt`). It is a revival of the type of
John Baskerville, who became Printer to the University of Cambridge in 1758.

The changes and additions made for the port are under the MIT licence: see `LICENSE`,
which also says what it does not cover.

The 1987 posting has no licence. Steven J. Edwards, who ported the program in 1993, wrote
that it had been "generously released into the public domain". See
`original/PROVENANCE.md`. Panos and the C compiler are Acorn's and are not included, but
the prebuilt game contains parts of their run-time libraries, as any program linked with
them does.
