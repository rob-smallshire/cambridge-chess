# Files, discs and archives for Panos

How Panos names files on each filing system, how the floppies and the Econet archive
are made on a modern machine with oaknut, and what to watch for. The script that does
it all is `tools/make-discs.sh`.

## Panos file names

A Panos file name is `name-type`: `chess-c`, `chess-h`, `build-cmd`, `chess-rif`. The
type is not an extension: each filing system stores it differently.

| Filing system | Panos path | Stored as | Limits |
|---|---|---|---|
| DFS floppy | `dfs::0.chess-c` | the file `chess` in DFS directory `c`: `c.chess` | `name` at most 7 characters; the type is one letter (see below); 31 files a side |
| ADFS hard disc | `adfs::0.$.chess.chess-c` | `chess` in a directory `_c`: `$.chess._c.chess` | 10 characters a name |
| Econet (NFS) | `nfs:$.Chess.chess-c` | as ADFS: `$.Chess._c.chess` | as the server allows |

On DFS the directory is a single character, chosen for each type by a table that
Panos's start-up command file `!Panos` sets as variables, `File$dfs:-cmd` being `e.-`
and so on (`show var` lists them; Acorn's *Panos Guide to Operations* gives the whole table). The
types that matter for C:

| Type | DFS | |
|---|---|---|
| `-c` | `c.` | C source |
| `-h` | `h.` | C header |
| `-aof` | `o.` | object file |
| `-rif` | `r.` | program |
| `-cmd` | `e.` | command file |
| `-dat` | `d.` | data |
| `-lis` | `y.` | listing |
| `-txt` | `t.` | text (used for the readmes) |
| `-tmp` | `z.` | the compiler's temporary files |

So `chess-c` is `c.chess`, `build-cmd` is `e.build`, `chess-rif` is `r.chess`. A
type not in the table cannot be stored on a DFS floppy under a name Panos will find, so
choose types from it.

Panos makes the `_type` directories it needs on ADFS and Econet (for example `_aof` and
`_tmp` when compiling), so an archive or a hard disc need only hold those of the
files it ships.

Names in a path are separated by `.`. A filing system is named first: `dfs::0.`,
`adfs::0.$.`, `nfs:$.`. `&` on Econet is the user's own directory:
`nfs:&.mygame-dat`.

Some of Acorn's own headers were cut to seven characters by DFS when the compiler was
shipped: `assert-h` is `ASSER-h` and `setjmp-h` is `SETJM-h`. Include them as
`<asser.h>` and `<setjm.h>`.

## Floppies are DFS

Make Panos floppies as Acorn DFS: single-sided, 80 tracks, 200 KB (`.ssd`). Panos
reads them as `dfs::0`, and in the machine used here `adfs::0` is the hard disc.
DFS's limits shape the project:

- **Seven-character names.** Choose names for source and data that fit, everywhere:
  the same names go to ADFS and Econet.
- **31 files.** The source floppy holds 9 modules, 2 headers, 2 command files, 2 data
  files and a readme: 16 files.
- **200 KB.** The source and the 117 KB program do not fit together, so the build
  script deletes the source from its working copy of the floppy before copying the
  program back.
- **Don't compile on a floppy.** The compiler writes a temporary file, which on DFS
  cannot grow past the file stored after it: "program failure ... event 1 8". Install
  to the hard disc first, as `install-cmd` does.
- **`#include "file.h"` is looked for in the current directory**, not beside the
  source. `cc dfs::0.x` run from elsewhere does not find `dfs::0.h.defs`. Any of these
  works: `set dir dfs::0` then `cc x`; `set var C$include "A0:$.PanosLib,dfs::0"`; or
  `#include "dfs::0.h.defs"`. The chess build avoids it by building in the directory
  holding the source.
- **A command file must not share its leaf name with a file the program loads.** DFS
  keeps them apart only by directory letter. When `e.dejavu`, a command file, ran a
  program that loaded `d.dejavu`, every later command file failed with "Channel" from
  the host's DFS. Chess has `e.install` and `e.build` beside `d.chess`, so it is safe.
  (CambZ project.)

## Dates

Panos 1.40 shows a date in 1986 properly, but one in 2026 as raw hexadecimal. So:

- the build sets the clock first: `set date 20-dec-86 12:00`;
- the archive's files are all dated `1986-12-20T12:00:00`.

Fixed dates also make the archive reproducible: two builds give the same bytes.

## oaknut's `disc` command

[oaknut-disc](https://pypi.org/project/oaknut-disc/) reads and writes Acorn DFS, ADFS
and AFS disc images, and zip archives with Acorn file information, on any modern
machine. It is pinned in `pyproject.toml`; `make-discs.sh` runs it as
`uv run --locked disc`. `disc --help` and `disc COMMAND --help` describe it fully.
What the chess build uses:

```sh
disc create dist/chess-game.ssd --title "CAM CHESS"
disc put --meta-format none dist/chess-game.ssd:r.chess build/panos/chess-rif
disc put --meta-format none dist/chess-game.ssd:t.readme panos/play.txt
```

- A path in an image is `IMAGE:INNER`, the inner path in Acorn form, with `.`
  separating directories.
- **`--meta-format none`** stops `disc put` looking for Acorn metadata beside the
  host file (an `.inf` sidecar, extended attributes or a `,fff` name suffix). Without
  it, what happens to lie on the host can change the image.
- Other commands worth knowing: `disc cat` (print a file), `disc get` and `disc
  export` (copy out), `disc find`, `disc compare` (are two images equivalent),
  `disc identify`, and `disc adfs`, `disc dfs` and `disc afs` for each filing
  system's administration, including making hard disc images.

The console's `put` and `get` do the same for the floppy of a running machine, with
Panos names: `tools/console.sh put src/chess.c --as chess-c`.

## The Econet archive

A BBC Micro with a 32016 and no drives at all can run Panos from an Econet file
server, and play and build from there. `chess.zip` is made for that: one directory
`Chess` to unpack onto the server, which holds the program and the source, so there is
no install step.

```sh
disc create dist/chess.zip
for d in Chess Chess._c Chess._h Chess._cmd Chess._dat Chess._txt Chess._rif; do
    disc mkdir dist/chess.zip:$d
    disc set-datestamp dist/chess.zip:$d 1986-12-20T12:00:00
done
disc put --meta-format none --filetype 0xfff --datestamp 1986-12-20T12:00:00 \
    --access WR/R dist/chess.zip:Chess._c.chess src/chess.c
```

- **Names follow the ADFS form**, `Chess._c.chess` for `chess-c`, as Panos expects on
  the network.
- **Each file carries Acorn information** in the zip's "ARC0" extra field, as SparkFS
  writes it: load and exec addresses holding RISC OS filetype `&FFF` (Text, which is
  what Panos gives every file) and the date, and access `WR/R`. A RISC OS archiver
  (SparkFS, SparkPlug) restores them on unpacking; a plain unzip does not.
- **Paths in `disc put` use `.`, not `/`.** With `/`, oaknut made flat members named
  `Chess._c.chess` instead of a directory tree.
- **`--filetype 0xfff`**, not `fff`, which is refused.
- **Set the directories' dates** too, or the archive changes with each build.
- Check it with `unzip -l`, which should show `Chess/_c/chess` and so on, and with
  Python's `zipfile` for the extra fields.

On the server, from Panos on the client:

```
-> set dir nfs:$.Chess
-> chess
-> build        (as a user who may write to Chess)
```

The archive was tested on an emulated **Acorn Level 3 File Server** (Beebium preset
`model-b-l3fs-aun`), with a diskless Model B+ and 32016 as station 1, running ANFS
4.18, connected by AUN over the loopback interface. Playing worked even for a user
with only read access, who can save games with `nfs:&.name-dat`; building worked with
all the temporary files on the server, in 17 minutes at real speed against under 10
from a hard disc. Unpacking on a real RISC OS server with SparkFS has not been tried.
Setting up a server disc that starts Panos over the network is a project of its own:
it needs Panos's library on the server and a boot file pointing Panos at it
(`A0:$.PanosLib` becomes `nfs:$.PanosLib`).
