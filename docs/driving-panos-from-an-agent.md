# Driving Panos from an agent: Beebium and its console

How a Claude session (or any script) compiled, ran, tested and photographed
Cambridge Chess on an emulated BBC Micro with a 32016 Second Processor, with no
person at the keyboard. Everything here was done in this repository; the scripts
named are in `tools/`.

See also `porting-to-panos.md` (the method), `acorn-files-and-discs.md` (names,
floppies, oaknut and the Econet archive), `acorn-c-on-panos.md` (the compiler) and
`bbc-graphics-from-panos.md` (the display).

## The machine

[Beebium](https://pypi.org/project/beebium/) is a BBC Micro emulator built as a
server, `beebium-server`, which clients drive over gRPC. Its 32016 Second Processor
arrived in release 0.27.0. Two PyPI packages are needed:

| Package | What it is |
|---|---|
| `beebium-server` | the emulator, with its ROMs, presets and the Panos hard disc, as a binary wheel for Linux (glibc 2.41 or newer), macOS and Windows |
| `beebium[console,imaging]` | the Python client, the `beebium-console` command, and conversion of the screen to Pillow images |

The client needs protobuf 6.31.1 or newer and grpcio 1.76 or newer, though 0.27.0
declares lower minimums. A fresh environment gets the right ones; an old one may
fail at start-up with an import error.

The machine to use is the preset **`model-b-plus-32016-copro`** ("Model B+, 32016
Copro (6 MHz)"): a Model B+ with ADFS and DFS, a 32016 with 1 MB, the Pandora ROM,
and a 30 MB SCSI hard disc holding Panos 1.40 **and Acorn's C compiler** already
installed. Nothing has to be installed by hand.

The server takes `--speed N` to run N times faster than a real machine. Ten is
reliable and is what every script here uses; `SPEED=1` gives real time, for
measuring. Timings: building Cambridge Chess takes about 3 minutes at speed 10 and
under 10 at real speed; a depth-3 search took 23.73 s on Beebium and 23.28 s on a
real Master with a 32016, so Beebium's timing can be trusted.

## Installing it: a uv project

`pyproject.toml` makes the repository a uv project which is not itself a package
(`[tool.uv] package = false`). It pins `beebium`, `beebium-server` and
`oaknut-disc` exactly, and names public PyPI as the default index so that a
private index in a user's own uv configuration never ends up in `uv.lock`. Check
for that after every `uv lock`:

```
grep -oE 'https://[^/"]+' uv.lock | sort | uniq -c   # only pypi.org and files.pythonhosted.org
```

`required-environments` lists Linux x86-64 and macOS arm64, so the lock is sure to
have wheels for GitHub's runner and for a Mac.

Every script runs its tools through `uv run --locked`, so the first run installs
them and later runs check the lock. `tools/beebium.sh COMMAND...` runs a command with
Beebium on hand; set `BEEBIUM_DIRPATH` to a Beebium source tree with a built server
to use that instead, which is how a new Beebium feature can be tried before release.
`tools/console.sh` is `beebium-console` through `tools/beebium.sh`.

## The console

`beebium-console` types lines at a running machine and prints what it answers, so
an agent can use the machine as it would a shell. The machine runs on between
commands until it is stopped. Its state (the target address, a transcript of
everything, and its floppy) is kept in `$BEEBIUM_CONSOLE_DIRPATH`, which
`tools/beebium.sh` sets to `build/console`.

### Commands

| Command | What it does |
|---|---|
| `launch --preset model-b-plus-32016-copro -- --speed 10 --floppy 0:/abs/path.ssd` | Starts the machine and prints its screen. Arguments after `--` go to the server. Give the floppy's path in full. |
| `run LINE [--prompt STR] [--timeout SECS]` | Types the line and RETURN, and prints what comes back up to the next prompt. Exit status 0 at the prompt, 2 if the time ran out, 1 on an error. |
| `read` | Prints what has arrived since, without typing. |
| `screen` | Prints the text on the screen now. |
| `escape`, `break` | Presses ESCAPE or Break. |
| `put HOSTFILE [--as NAME]` | Writes a file to the floppy in drive 0. `--as hello-c` (Panos form) or `--as c.hello` (DFS form). |
| `get GUESTNAME --to DIR` | Copies a file off the floppy. |
| `rm GUESTNAME` | Deletes a file from the floppy. |
| `stop` | Shuts the machine down. |

`--name NAME`, before the command, picks one of several machines.

### Rules learned the hard way

- **The timeout is in emulated seconds.** At speed 10, `--timeout 6000` is ten
  minutes of the machine's time but one of ours. Give compiles and links generous
  timeouts: the chess build used 6000.
- **The prompt comes back after a failure as after a success**, so the console's
  exit status says nothing about the command. Check after each one:

  ```sh
  console run "show var cli\$resultcode" | grep -q '"16_0"'    # 16_0 is success
  ```

  `tools/build-panos.sh` wraps every Panos command in this check.

  A failed compile leaves `16_8FFFFE00`, a failed link `16_8FFFFFC0`. The compiler's
  errors look like this, and are easy to pick out of the output:

  ```
  "dfs::0.chess-c", line 12:
  <the line>
  <a caret under the fault>
  <the message>
  1 error detected
  ```
- **ESCAPE stops a running program** (`console escape`); Panos says
  `Fatal event: Escape` and returns to its prompt. It does not tidy up: a text
  window or keyboard setting the program made stays in force
  ([acorn-c-on-panos.md](acorn-c-on-panos.md)).
- **After a plain Break, `*Panos` may answer `No!`**, because ADFS has kept Panos's
  current directory. Type `*DIR` first, or use `break --ctrl` for a full reset.
- **Panos's prompt is `->`.** The MOS's is `*`. After `launch`, the machine is at
  the MOS: `run "*Panos" --prompt "->" --timeout 120` starts Panos.
- **One command at a time, and one machine per directory.** Two background jobs
  driving the same machine, or a test started while a build ran, stopped the build.
  Run long jobs one after another, and `stop` the machine before launching another.
- **Output arrives through the serial port**, as the MOS's `*FX3` copy, at 19200
  baud: about 1,900 bytes a second, or 0.5 ms a byte, against the 0.2 ms the machine
  alone takes for a VDU byte. That is plenty for compiler messages, but it holds back
  a program that draws, and every byte of a VDU sequence waits for the line: anything measured, or photographed for its speed, should be run without it
  (see `tools/screen.py`, below). The console keeps the copy turned on even though
  Panos and each program turn it off.
- **Only text written through OSWRCH is seen.** Graphics, and anything a program
  draws, need a picture of the screen.
- **The console's floppy is the way in and out.** `put` source files, compile them
  with `cc dfs::0.name`, and `get` the result. A DFS floppy holds 31 files of names
  up to seven characters, and 200 KB at 80 tracks.
- **Interactive programs** can be driven by `run` with `--prompt` set to the
  program's own prompt, but a full-screen program never prints a clean prompt. Give
  such a program a batch mode (see the porting guide) and drive its screen with
  `tools/screen.py`.
- **`--prompt` matches only at the very end of the output.** For a program to signal
  "ready", print the word with no newline and `fflush`. Conversely, end a program's
  output with a newline: Panos's `->` is not recognised after other text on its line.
- **Single keys**, cursor and function keys included, cannot be typed with `run`, which
  types lines. Press them with the Python client by keyboard matrix position, as the
  CambZ project's `tools/press.py` does. Hold a key for about 0.01 real seconds at
  speed 10: 0.1 s is a whole emulated second, long enough for the MOS to auto-repeat.
- **Stop what you start.** A server left running goes on emulating. Leave servers you
  did not start alone: they may be another session's.

### A session, by hand

```sh
tools/console.sh launch --preset model-b-plus-32016-copro -- --speed 10 \
    --floppy "0:$PWD/build/console/default.ssd"
tools/console.sh run "*Panos" --prompt "->" --timeout 120
tools/console.sh put probes/probe3.c                 # becomes c.probe3
tools/console.sh run "cc dfs::0.probe3" --prompt "->" --timeout 600
tools/console.sh run "link dfs::0.probe3 c,pas" --prompt "->" --timeout 600
tools/console.sh run "dfs::0.probe3" --prompt "->"
tools/console.sh stop
```

This is how every fact in `acorn-c-on-panos.md` was found: write a small probe in
`probes/`, compile and run it, and compare its output with the same program built on
a modern machine.

## Pictures of the screen

`tools/screen.py` connects to the console's machine with the Python client (the
target address is in `build/console/default.json`), types lines with pauses, and
saves the screen as a PNG:

```sh
tools/beebium.sh python tools/screen.py build/board.png "dfs::0.chess" 40 30 30 e2e4 15
```

That types `dfs::0.chess`, waits 40 real seconds, types `30`, waits 30, and so on, then
captures. The core of it is:

```python
from beebium.client import Beebium
with Beebium.connect(target) as bbc:
    bbc.keyboard.type("e2e4\r")
    image = bbc.video.capture_frame().to_pil_image().convert("RGB")
```

The frame of MODE 0 is 640 by 256; the script doubles its height so that it looks as
on a monitor. **An agent can read the PNG and see the screen**, which is how the
board, the title and the typography were checked and corrected. Because keys typed
this way do not go through the console, there is no serial copy and the display runs
at full speed.

Look at every picture taken: a test of the output text cannot see a stray pixel, a
broken serif or letters touching.

## Panos at the prompt

What a build script needs, in Panos 1.40:

| Command | |
|---|---|
| `cc name` | compile `name-c` to `name-aof` |
| `link a,b,c c,pas` | link the objects with the C and Pascal libraries into `a-rif` |
| `name` or `dfs::0.name` | run `name-rif` |
| `copy from -to to [-force]` | copy files; wildcards such as `dfs::0.*-c` work |
| `create -dir name -force` | make a directory |
| `set dir adfs::0.$.chess` | change the current directory |
| `set date 20-dec-86 12:00` | set the clock (Panos shows a 2026 date as hex) |
| `delete dfs::0.*-c -noconfirm` | delete files; without `-noconfirm` it asks Y/N for each, which stalls a script |
| `show var cli$resultcode` | the last command's result: `16_0` is success |
| `name` | run the command file `name-cmd`, which stops at its first error (`build` runs `build-cmd`) |

A file's Panos name is `name-type`. On a DFS floppy that is the file `type.name`
(seven characters at most for `name`); on ADFS and Econet it is `name` in a
directory `_type`, for example `_c.chess`. Filing systems are named in the path:
`dfs::0.`, `adfs::0.$.`, `nfs:$.`.

A command file (`-cmd`) holds lines that start with `$ `, and `$ .` for comments and
the built-ins `.echo` and `.key`. `.key Dir[adfs::0.$.chess]` declares an argument
`-dir` with a default, used as `<Dir>`. See `panos/install.cmd` and `panos/build.cmd`.

## The build, as the scripts do it

`tools/build-panos.sh` does what a person with the source floppy would:

1. `tools/make-discs.sh source` makes the source floppy with oaknut's `disc`.
2. It is copied to `build/console/default.ssd`, the console's own floppy (the copy
   matters: the floppy is written to).
3. The machine is launched, Panos started and the date set.
4. `dfs::0.install` copies the source to the hard disc, and `build` runs the command
   file which compiles each module and links them.
5. The source is deleted from the floppy, to make room, and the program is copied back
   to it and fetched with `console get`.
6. The game floppy and the Econet archive are made around the program.

Compiling on the hard disc matters: on a floppy the compiler's temporary file cannot
grow past the file after it, which shows as "program failure ... event 1 8".

`tools/check-panos.sh` then launches a fresh machine with the game floppy, runs the
program's batch modes, compares the moves with the host build's, and takes the two
pictures.

## In GitHub Actions

`.github/workflows/build.yml` runs all of this on every push and pull request, on
`ubuntu-26.04` (the server's Linux wheel needs glibc 2.41; actionlint does not yet
know the label, which is harmless). It takes about 8 minutes, and uploads the discs,
the transcripts and the pictures, so a failed run can be diagnosed from them. On a tag
`vYYYY.N` it also publishes a release. The tag must match `src/version.h`.

GitHub does not start a run for a tag pushed in the same `git push` as the commit that
first adds a workflow. Push the tag on its own.
