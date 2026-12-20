# Compiling C with Acorn's 32000 C compiler on Panos

What we learned porting a 1987 Unix program to Panos 1.40 with the compiler
which calls itself "cc version 1.6". The compiler accepts the C of Kernighan and
Ritchie's first edition. The manual is Acorn's *32000 C Reference Manual*
(July 1985).

Each entry says how we know:

- **Measured**: we ran it, on Beebium's emulation of the 32016 Second Processor.
  The programs are in `probes/`. None of this has been tried on a real machine.
- **Reported**: another user of the same emulated system told us.
- **Manual**: the reference manual says so and we have not checked.

## Faults in the compiler

### An `unsigned short` passed as an argument is sign-extended (measured)

A bare `unsigned short` variable given as an argument arrives as a negative
`int` if its top bit is set:

```c
unsigned short us;
us = 0xFF00;
show(us);              /* receives -256, not 65280 */
show((int)us);         /* 65280 */
show(us + 0);          /* 65280 */
show(us & 0xFFFF);     /* 65280 */
```

Assignment, comparison, arithmetic, `>>` and `&` on the same variable were all
right. **Cast it to `int` in the call**, `printf` included. See
`probes/probe3.c`.

### `switch` on an `unsigned short` misses large cases (measured)

With `mv` an `unsigned short` holding 0xFF00, `switch (mv)` did not take
`case 0xFF00:`. It is probably the same sign extension, so `switch ((int)mv)`
should avoid it, but we have not tested that. See `probes/probe3.c`.

## Not faults, but surprises

- **Plain `char` is unsigned** (measured): `c = 255; c < 0` is false. A `char`
  cannot hold a -1 sentinel or a negative piece code.
- **`-8 >> 1` is 2147483644** (measured, for a constant expression): the shift
  is logical, not arithmetic. C allows either. Divide instead.
- `int`, `long` and pointers are 32 bits, `short` is 16 (measured).
- Division truncates towards zero: `-7/3` is -2 and `-7%3` is -1 (measured).
- `rand()` gave values below 32768 (measured, a few calls).
- There is no `enum` (manual; reported to stop the compiler), and no prototypes
  or other ANSI syntax (reported).
- `sizeof` may not be used in an array's dimension (manual).
- `- =` with a space, and the old `=-`, are errors (manual).
- Assignment of whole structures works (measured).
- Calling a K&R function with fewer arguments than it declares does not upset
  the stack (measured, 20,000 calls), so `printw(fmt,a,b,c,d)` is a workable
  substitute for a variable argument list.

## The library

- **Missing** (measured from the names in the library on disc 5): `time`,
  `memset`, `memcpy`, `bzero`, `index`, `signal`.
- There is no `string.h` or `stdlib.h` (reported). Functions returning `int`
  need no declaration; declare `char *malloc();` and the like yourself.
- `<assert.h>` and `<setjmp.h>` are on the disc as `ASSER-h` and `SETJM-h`, cut
  short by the DFS's seven-character names. `#include <asser.h>` works
  (reported).
- `scanf`'s `%hd` works (measured).
- `getchar()` waits for a whole line, which Panos echoes and lets the user edit
  (measured).
- `argc` and `argv` work, and `argv[0]` is the path as typed, without `-rif`
  (measured).

### Cursor control needs `rawvdu:` (measured)

The standard output shows control characters instead of sending them:
`putchar(22)` prints `[16]`. Open the raw device:

```c
vdu = fopen("rawvdu:", "w");
putc(31,vdu); putc(x,vdu); putc(y,vdu);    /* move the cursor */
fflush(vdu);
```

Bytes 0, 10 and 13 went through it unchanged. See `probes/probe4.c` and
`probes/probe5.c`.

### Telling the time (measured)

Call the Panos procedure `BinaryTime`, which counts centiseconds. Panos's own
procedures must be declared with `asm`:

```c
extern int BinaryTime() asm;
struct { unsigned int low, high; } now;
BinaryTime(&now);      /* a negative result is an error */
```

It needs no extra library in the `link` command. A call takes about 1.7 ms,
since the clock is across the Tube.

## Using the tools

- `cc name` compiles `name-c`. Link with `link name c,pas`: C needs both
  libraries (reported, and what we do).
- **The prompt comes back after a failure as after a success.** Look at
  `show var cli$resultcode`: `16_0` is success.
- The linker ignores case in external names, so `Foo` and `foo` clash
  (reported).
- `cc -aof NAME` and `cc -error FILE` have no effect (reported).
- A 200 KB DFS floppy is soon full. Copy the source to the hard disc and build
  there.
