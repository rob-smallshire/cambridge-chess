# Stanback's chess program for Acorn Panos

John Stanback's chess program of 1987, from which GNU Chess grew, running under
Panos on Acorn's 32016 Second Processor for the BBC Micro.

There are two discs in `dist/`, both 80-track single-sided DFS:

- **`chess-game.ssd`**: the game. At the Panos prompt type `dfs::0.chess`. Give it
  30 seconds a move to start with; the original's 400 is a long wait.
- **`chess-source.ssd`**: the source and command files to build it on the machine
  itself, which needs 1 MB, an ADFS hard disc, and Acorn's C compiler. Type
  `dfs::0.install`, then `build`, then `chess`.

Each has a `readme-txt`. It has been run only on an emulator, Beebium, and not yet
on a real machine.

| | |
|---|---|
| `original/` | the program as posted to Usenet, and where we got it |
| `src/` | the port |
| `panos/` | the command files and readmes for the discs |
| `PORTING.md` | what was changed and why |
| `docs/acorn-c-on-panos.md` | lessons about Acorn's C compiler, and errata for its manual |
| `probes/` | the small programs which taught us them |
| `tools/build-panos.sh` | builds the program on an emulated machine and makes both discs |
| `tools/make-discs.sh` | makes the discs; needs `oaknut-disc` from PyPI |
| `Makefile` | builds the same source on a modern machine, for testing |

The tools which run an emulated machine need a development build of Beebium with
32016 support, in `../beebium` or where `BEEBIUM_DIRPATH` says.
