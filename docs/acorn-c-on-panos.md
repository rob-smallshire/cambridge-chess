# Compiling C with Acorn's 32000 C compiler on Panos

What we learned porting a 1987 Unix program to Panos 1.40 with the compiler
which calls itself "cc version 1.6". It takes the C of Kernighan and Ritchie's
first edition. The manual is Acorn's *32000 C Reference Manual* (July 1985).

Unless an entry is marked otherwise we measured it, by running the programs in
`probes/` on Beebium's emulation of the 32016 Second Processor. Nothing here has
been tried on a real machine. *Manual* marks what we took from the manual
without testing, and *Beebium* what that project's developers found.

## Faults in the compiler

### An `unsigned short` is sign-extended as an argument and in a `switch`

```c
unsigned short us;
us = 0xFF00;
show(us);                       /* receives -256, not 65280 */
switch (us) { case 0xFF00: }    /* never taken */
```

The compiler widens the value with `MOVXWD`, which extends the sign, where it
should use `MOVZWD` (*Beebium*, from the generated code). Assignment,
comparison, arithmetic, `>>` and `&` are right.

**Cast it to `int`**, which cures both: `show((int)us)`, `switch ((int)us)`.
Arguments to `printf` need it too. An `unsigned char` argument is passed
correctly. See `probes/probe3.c`.

### "program failure in module pass 1 ... please submit a CSR"

This is not a complaint about your program. The event numbers tell its two
causes apart (*Beebium*):

- **`event 0 1 0`: out of memory.** Split the source. On a 1 MB machine our
  program compiled up to about 47 KB in one file and failed at 51 KB; with 512 KB
  the limit was below 27 KB. A 64 KB file of comments compiles, so it is the
  program which counts and not the size of the file. That is more than 20 bytes
  of memory for each byte of source.
- **`event 1 8-...`: the disc is full**, or rather the compiler's `-tmp` file
  could not grow because another file lies just after it on a DFS floppy.
  Compile on an ADFS hard disc.

## Things to know

### The language

- Plain `char` is unsigned: after `c = 255`, `c < 0` is false. A `char` cannot
  hold a -1 sentinel.
- `>>` on a negative `int` is a logical shift: `-8 >> 1` is 2147483644. C allows
  it, but programs often assume otherwise. Divide instead.
- `int`, `long` and pointers are 32 bits and `short` is 16.
- Division truncates towards zero.
- There are no prototypes, nor any other ANSI syntax.
- A K&R function may be called with fewer arguments than it declares without
  upsetting the stack, so `printw(fmt,a,b,c,d)` can stand in for a function with
  a variable number of them.

- An initialiser over 32767 in an array of `unsigned short` gives `Warning: Trunction at
  line N`. The values seemed to be right: a table of pictures stored so drew correctly.

### The library

- It has no `time`, `memset`, `memcpy`, `bzero`, `index` or `signal`.
- There is no `string.h` or `stdlib.h` (*Beebium*). Functions which return `int`
  need no declaration. Declare `char *malloc();` and the like yourself.
- `rand()` gave only values below 32768 in a few calls.
- `getchar()` waits for a whole line, which Panos echoes and lets the user edit.
- `argv[0]` is the program's path as typed, without `-rif`, so a program can find
  a data file beside itself.

**Control characters need `rawvdu:`.** Standard output shows them instead of
sending them: `putchar(22)` prints `[16]`. Bytes 0, 10 and 13 go through the raw
device unchanged:

```c
vdu = fopen("rawvdu:", "w");
putc(31,vdu); putc(x,vdu); putc(y,vdu);    /* move the cursor */
fflush(vdu);
```

**The time** comes from the Panos procedure `BinaryTime`, in hundredths of a
second. Panos's own procedures must be declared with `asm`. This one needs
nothing more in the `link` command, and takes about 1.7 ms:

```c
extern int BinaryTime() asm;
struct { unsigned int low, high; } now;
BinaryTime(&now);      /* a negative result is an error */
```

### The tools

- `cc name` compiles `name-c`; `link name c,pas` makes `name-rif`. A C program
  needs both libraries (*Beebium*).
- **The linker ignores case, and Panos's library has many names.** Our `expand`
  clashed with Panos's `Expand`: "makes unqualified reference to symbol which is
  multiply defined". Rename yours.
- The prompt comes back after a failure as after a success. Look at
  `show var cli$resultcode`: `16_0` is success. A command file stops at the first
  error by itself.
- `-nodiags` made our program 2 KB smaller and no faster.
- On a DFS floppy a name has at most seven characters.
- `chess-c` is the file `c.chess` on DFS, but `_c.chess` on ADFS and NFS.
- Compiling works with the source on an Econet file server and no local drives. Our
  build took 17 minutes that way, against under ten from a hard disc, with both
  machines emulated at real speed. Panos makes directories such as `_aof` itself.
- Panos gives its files the RISC OS filetype `&FFF` and a RISC OS date. It showed a
  date in 1986 properly, and one in 2026 as raw hexadecimal addresses.

## Errata for the 32000 C Reference Manual

Where the manual (Issue 1, July 1985) and cc 1.6 with its library disagree:

| Section | The manual | What happens |
|---|---|---|
| 2.1 | `-aof name` names the object file | It has no effect: the file is named after the source |
| 2.1 | `-error name` sends errors to a file | It has no effect: they go to the screen |
| 2.1 | `-help` is an option | It prints only the version |
| 4.4, `assert` | `#include <assert-h>` | The file is on the disc as `ASSER-h`. Use `<asser.h>` |
| 4.4, `longjmp` | `#include <setjmp-h>` | The file is on the disc as `SETJM-h`. Use `<setjm.h>` |
| 4.4, `log` | `<errno-h>` defines `EDOM` | There is no such file |
| 4.3.2 | The mathematical functions listed do not include `tan` or `pow` | Both are there, and worked for the one value tried |
| 3.2.3 | Structures can be assigned and passed as arguments | They can also be returned by a function |

The two header names were cut short by the DFS's limit of seven characters.

The manual is silent on the faults above, on the sign of `char` and on `>>`. These
of its statements we checked, and they are right: `enum` is not allowed (3.3.1),
`sizeof` is not allowed in an array's dimension (3.1.3), `+ =` with a space is an
error (3.1.2), structure arguments are passed by value (3.2.3), `getenv` reads
Panos's global variables, and `scanf` accepts `%hd`.
