# Porting a C program to Panos: the method

How Cambridge Chess was made from a 1987 Unix program, written as a method to repeat
with another one. It assumes the reader is an agent with a shell, this repository as
a model, and no real BBC Micro. Read with it:

- `driving-panos-from-an-agent.md`: Beebium, its console, and the Panos commands
- `acorn-c-on-panos.md`: the compiler's faults, its library, and the manual's errata
- `acorn-files-and-discs.md`: Panos file names, DFS floppies, oaknut, the Econet archive
- `bbc-graphics-from-panos.md`: drawing with the BBC Micro's VDU drivers from C
- `../PORTING.md`: what was changed in this program, and why

## The target

| | |
|---|---|
| Machine | a BBC Micro (any with a Tube) and an Acorn 32016 Second Processor, or a Cambridge Co-Processor; probably a Cambridge Workstation |
| Processor | NS32016 at 6 MHz, with 1 MB; chess searches 30 to 100 positions a second |
| System | Panos 1.40 |
| Compiler | Acorn's "cc version 1.6": Kernighan and Ritchie C, from 1985 |
| Display | the BBC Micro's, through the Tube: text, and graphics by VDU codes |
| Files | DFS floppies, an ADFS hard disc, or an Econet file server |

Programs that suit it are small, written in C before ANSI or easily taken back to
it, and use a terminal or nothing. Board games, puzzles and text adventures from
Usenet's source groups are good candidates.

## The layout to copy

```
original/        the program as found, never edited, and PROVENANCE.md (where from, licence)
src/             the port: modules, a shared header, version.h
panos/           command files (-cmd) and the readmes that go on the discs
tools/           build, check, disc and picture scripts
probes/          small programs which test one thing about the compiler or machine
docs/            these notes
Makefile         the same source built on the host, for testing
pyproject.toml   uv project: Beebium, oaknut-disc, Pillow
```

Commit `original/` first, alone, so that `git diff` shows the port's changes until the
source is split into modules.

## Step 1: build it on the host, and make it repeatable

Before going near Panos, make the program build and test on the host, in the dialect
Panos will need:

```make
CFLAGS = -std=gnu89 -w -O1 -g -fsanitize=address,undefined -DHOST
```

- `-std=gnu89` accepts K&R function definitions. `HOST` is the macro for code that
  differs (the terminal, the clock, file names); everything else must be shared.
- **The sanitizers find the original's faults.** In 1987 code they found out-of-bounds
  writes, a string one byte too long for its buffer, and a search that ran off its
  arrays. Each would have been a mystery crash on the 32016. Fix them in the port and
  list them in `PORTING.md`.
- **Add a batch mode** that runs without the display, the clock, or anything random,
  and prints results that depend only on its arguments. Chess has two:
  `chess bench DEPTH [GAME]` (search one position, print each depth's best line, score
  and node count) and `chess play DEPTH MOVES` (play itself). The node count is the
  important part: equal counts mean the two compilers produced the same program, not
  just the same answer.

`tools/check-host.sh` builds, runs the batch modes, checks a known answer
(`move g5f7  score 790  nodes 2258`) and saves the output for comparison with Panos.
On macOS the system compiler may need `CC="/usr/bin/clang -isysroot $(xcrun --sdk
macosx --show-sdk-path)"`.

## Step 2: take the C back to 1985

Go through `acorn-c-on-panos.md` against the program. The usual changes:

- **No ANSI**: no prototypes, no `enum`, no `void *`, no `const`. K&R definitions:

  ```c
  int f(a,b)
  short a,b;
  { ... }
  ```

- **`unsigned short` is sign-extended** when passed, switched on, compared in a
  condition or returned as an `int`. Cast to `(int)` at every such place. **A narrowing
  cast does nothing**: `(unsigned char)(x >> 8)` keeps all of `x >> 8`, so mask
  instead. These faults give wrong answers, not crashes; only the comparison with the
  host finds them, and CambZ's `fix-acorn-c.py` finds most of them
  ([acorn-c-on-panos.md](acorn-c-on-panos.md)).
- **`char` is unsigned** and **`>>` of a negative number is a logical shift.**
- **The library is thin**: no `memset`, `memcpy`, `bzero`, `index`, `time`, `signal`,
  no `string.h` or `stdlib.h`. Write the few needed (chess's `clear64`), and declare
  `char *malloc();` and the like.
- **The linker ignores case and Panos has many names.** A function of yours that
  matches one (chess's `expand` and Panos's `Expand`) gives "multiply defined".
  Rename yours.
- **File names** are `name-type`, and on a DFS floppy `name` has at most seven
  characters. Choose names that work everywhere: chess's book is `chess-dat`. To find
  a data file beside the program, use `argv[0]`, which is the program's path as typed:
  `chess` in the current directory, `dfs::0.chess` from a floppy.

## Step 3: replace the terminal and the clock

Curses, termcap and `time()` do not exist. Chess's `src/scrn.c` provides, in 280 lines,
the curses calls it made (`move`, `printw`, `clrtoeol`, `refresh`, `standout`, ...):

- It writes to the device **`rawvdu:`**, opened with `fopen("rawvdu:","w")`, which
  passes VDU control codes to the BBC Micro unchanged. `stdout` shows them as `[16]`.
- It keeps the screen as it should be and as it is, and `refresh` sends only the
  difference. Every byte crosses the Tube and is drawn by a 2 MHz 6502, so this
  matters more than on a terminal.
- Chess reads a line at a time from `getchar()`: Panos echoes and edits the line
  itself, and a text window (VDU 28) keeps the echo in its place. For single keys,
  unechoed, use `rawkb:` or OSBYTE 129 (see `acorn-c-on-panos.md`).
- The clock is the Panos procedure `BinaryTime`, in centiseconds:

  ```c
  extern int BinaryTime() asm;
  ```

The same file, with `#ifdef HOST`, drives an ANSI terminal, so the host build is the
same program.

## Step 4: split it into modules

The compiler runs out of memory on a large file: in 1 MB it managed about 47 KB of
source and failed at 51 KB, with "program failure in module pass 1 ... event 0 1 0".
Split well below that, about 20 KB a module:

- One header (`chess.h`) declares everything shared, `extern`; one module defines the
  variables.
- Keep the functions in their original order and style, so the port can still be read
  against the original.
- If a module that is small enough still crashes the compiler, `tools/bisect-cc.py`
  compiles the declarations with each function in turn, on a running machine, to find
  the one at fault.

## Step 5: the command files

Two command files go on the source floppy. They are the whole build on Panos, so a
person with a real machine can do it, and the scripts in `tools/` only type them.

`panos/install.cmd`, on the floppy as `install-cmd`:

```
$ .key Dir[adfs::0.$.chess]
$ . Copy the source of CHESS from the floppy in drive 0 to a hard disc.
$ .    install                         copies it to adfs::0.$.chess
$ .    install -dir adfs::0.$.games    or to another directory
$ create -dir <Dir> -force
$ copy dfs::0.*-c,dfs::0.*-h,dfs::0.*-dat -to <Dir> -force
$ copy dfs::0.build-cmd,dfs::0.readme-txt -to <Dir> -force
$ set dir <Dir>
$ .echo CHESS source is in <Dir>, now the current directory. Type: build
```

`panos/build.cmd`, `build-cmd`, run in the directory it was installed to:

```
$ . Build CHESS from the source in the current directory, which should be
$ . on a hard disc or a file server. It stops at the first error.
$ cc chess
$ cc moves
...
$ cc shapes
$ link chess,moves,think,ui,scrn,squares,pieces,title,shapes c,pas
$ .echo CHESS is built. Type: chess
```

- Every line starts with `$ `. `$ .` starts a comment or a built-in (`.echo`, `.key`).
- `.key Dir[default]` makes an argument `-dir` with a default, used as `<Dir>`.
- A command file stops at the first command that fails.
- `link` takes the objects, then the libraries: `c,pas`. A C program needs both.
- **Compile on a hard disc or file server**, never on a floppy: the compiler's
  temporary file cannot grow past the next file on a DFS disc ("event 1 8").
  On Econet it works, but took 17 minutes against under 10.
- The output is `chess-rif`, run by typing `chess`.
- **Don't run the program from a command file** if it opens files with `fopen`: there
  `fopen` fails, or Panos panics ([acorn-c-on-panos.md](acorn-c-on-panos.md)). And
  don't give a command file the leaf name of a file the program loads
  ([acorn-files-and-discs.md](acorn-files-and-discs.md)).

## Step 6: compile it in Panos, and compare

`tools/build-panos.sh` (see `driving-panos-from-an-agent.md`) makes the source floppy,
installs and builds as a person would, and fetches `chess-rif`. Then
`tools/check-panos.sh` runs the batch modes on a fresh machine from the game floppy,
and `diff`s the moves, scores and node counts against the host's.

When they differ, the compiler is usually at fault, not the program. Narrow it down
with the batch mode at small depths, find the first difference, then write a probe in
`probes/` with the suspect construct and compare it with the host. Each fault found
goes into `acorn-c-on-panos.md` with its probe.

Check speed at real speed too (`SPEED=1`): chess's time control needed a
recommended response time of 30 seconds where the original's default was 400.

## Step 7: make the discs and the archive

`tools/make-discs.sh` uses oaknut's `disc` command to make, from the files in the
repository:

| File | For | Contents |
|---|---|---|
| `chess-game.ssd` | playing from a floppy | the program, its data, `readme-txt` |
| `chess-source.ssd` | building | the source, `install-cmd`, `build-cmd`, the data, `readme-txt` |
| `chess.zip` | an Econet file server | both, in a directory `Chess` with `_c`, `_h`, `_cmd`, `_dat`, `_txt`, `_rif` |

The floppies are 80-track single-sided DFS (200 KB). On DFS a Panos file `name-type`
is stored as `type.name`, so the script adds `c.chess` for `chess-c`:

```sh
disc create dist/chess-game.ssd --title "CAM CHESS"
disc put --meta-format none dist/chess-game.ssd:r.chess build/panos/chess-rif
```

For the archive, files are `Chess._c.chess`, with RISC OS filetype `&FFF` and a date
in 1986, which is what Panos makes and can show:

```sh
disc put --meta-format none --filetype 0xfff --datestamp 1986-12-20T12:00:00 \
    --access WR/R dist/chess.zip:Chess._c.chess src/chess.c
```

The user unpacks it on the server with SparkFS or another archiver that keeps Acorn
file information. Each disc has a short `readme-txt` (in `panos/`) that says what to
type, with the version.

## Step 8: version, CI and release

- `src/version.h` holds `#define VERSION "2026.1"`, used in the program and copied to
  the source disc. `.bumpversion.toml` keeps it, `pyproject.toml`, `uv.lock` and the
  readmes in step: `uvx bump-my-version bump n` makes a commit and tag `v2026.2`.
- `.github/workflows/build.yml` checks that generated sources are up to date, runs
  the host check, the Panos build and the Panos check, and on a tag publishes the
  discs and the archive as a release.

## Making it look like a BBC Micro program

Chess began with the original's letters on a text screen, then gained a board drawn
with redefined characters in MODE 0 and a title screen. How is in
`bbc-graphics-from-panos.md`. Do it after the port works and is checked, and keep the
text display as an option (`chess text`): the batch modes and the comparison do not
depend on it.

## A checklist

1. `original/` committed, with provenance and licence.
2. Host build with `-std=gnu89`, sanitizers and `-DHOST`; batch mode; known answer.
3. K&R C; `(int)` casts on `unsigned short` arguments, switches and conditions;
   masks instead of narrowing casts; no missing
   library functions; no name clashes; short file names.
4. `scrn.c` or equivalent on `rawvdu:` and `BinaryTime`.
5. Modules of 20 KB or so, with one shared header.
6. `install-cmd` and `build-cmd`; build on the hard disc.
7. Host and Panos batch output identical, node for node.
8. Timing at real speed; defaults that suit a 6 MHz machine.
9. Discs, archive, readmes, version, CI, release.
10. Pictures of every screen, looked at.
