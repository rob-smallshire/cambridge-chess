# Stanback's chess program for Acorn Panos

John Stanback's chess program of 1987, from which GNU Chess grew, running under
Panos on Acorn's 32016 Second Processor for the BBC Micro.

It has been run only on an emulator, Beebium, and not yet on a real machine.

## What you need

- A BBC Micro with a 32016 Second Processor and 1 MB of memory, or an emulation
  of one, running Panos 1.40. The game has not been tried with less memory.
- To play: `dist/chess-game.ssd`.
- To build: `dist/chess-source.ssd`, an ADFS hard disc, and Acorn's 32000 C
  compiler installed in Panos.
- To do either without any drives, from an Econet file server: `dist/chess.zip`.

Both discs are 80-track, single-sided DFS. Each of the three has a `readme-txt`.

In a build of Beebium which supports the 32016, the machine to choose is the preset
"Model B+, 32016 Copro (6 MHz)", which has Panos and the compiler on its hard disc.
Put whichever disc you want in drive 0. To work from a command line instead, through
Beebium's console, which has no window:

```
tools/console.sh launch --preset model-b-plus-32016-copro \
    --server ../beebium/build/src/server/beebium-server \
    -- --speed 10 --floppy 0:$PWD/dist/chess-game.ssd
tools/console.sh run "*Panos" --prompt "->" --timeout 120
```

At the `*` prompt type `*Panos`, and wait for the `->` prompt.

## Play the prebuilt game

With `chess-game.ssd` in drive 0:

```
-> dfs::0.chess
```

1. It asks for a response time in seconds. 30 is a good start: RETURN alone gives
   the original's 400, which is a long wait.
2. You are White, at the bottom. Type moves as `e2e4`, and castle with `o-o` or
   `o-o-o`.
3. `help` lists the other commands, among them `switch` to change sides, `undo`,
   `hint`, `save` and `get`. `quit` leaves.

ESCAPE abandons the game at once, even while it is thinking.

## Build it on Panos

With `chess-source.ssd` in drive 0:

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

`dist/chess.zip` has both the prebuilt game and the source, for a 32016 with no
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

## Build it from this repository

`tools/build-panos.sh` does all of that on an emulated machine and makes the discs and
the archive in `dist/`. It needs `uv`, `oaknut-disc` from PyPI, and a development build of Beebium
with 32016 support, in `../beebium` or where `BEEBIUM_DIRPATH` says.

`make` builds the same source for a modern machine, for testing. Run it in
`original/`, where its opening book is: `../build/chess-host`.

## What is here

| | |
|---|---|
| `original/` | the program as posted to Usenet, and where we got it |
| `src/` | the port |
| `panos/` | the command files and readmes for the discs and the archive |
| `PORTING.md` | what was changed and why |
| `docs/acorn-c-on-panos.md` | lessons about Acorn's C compiler, and errata for its manual |
| `probes/` | the small programs which taught us them |
| `tools/build-panos.sh` | builds the program on an emulated machine and makes the discs and the archive |
| `tools/make-discs.sh` | makes the discs and the archive; needs `oaknut-disc` from PyPI |
| `Makefile` | builds the same source on a modern machine, for testing |
