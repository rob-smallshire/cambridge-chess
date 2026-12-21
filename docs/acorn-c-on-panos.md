# Compiling C with Acorn's 32000 C compiler on Panos

What we learned porting a 1987 Unix program to Panos 1.40 with the compiler
which calls itself "cc version 1.6". It takes the C of Kernighan and Ritchie's
first edition. The manual is Acorn's *32000 C Reference Manual* (July 1985).

Unless an entry is marked otherwise we measured it, by running the programs in
`probes/` on Beebium's emulation of the 32016 Second Processor. Nothing here has
been tried on a real machine. *Manual* marks what we took from the manual
without testing, and *Beebium* what that project's developers found.

## Faults in the compiler

### An `unsigned short` is sign-extended as an argument, in a `switch`, and in a condition

```c
unsigned short us;
us = 0xFF00;
show(us);                       /* receives -256, not 65280 */
switch (us) { case 0xFF00: }    /* never taken */
if (us == 0xFF00) ...           /* false */
if (us > 0) ...                 /* false */
show(us == 0xFF00);             /* 1: right, as a value */
```

The compiler widens the value with `MOVXWD`, which extends the sign, where it
should use `MOVZWD` (*Beebium*, from the generated code). Only values of `0x8000`
and above are affected. A comparison is wrong as the condition of `if`, `while`,
`for` or `&&`, but right where its result is used as a value, which is why
`probes/probe3.c` missed it (the CambZ project found it). Two unsigned short
variables compared with each other agree, as both are extended alike, but a constant
cast to one does not: with `us = 0xFFFF`, `if (us != (unsigned short)0xFFFF)` is
true, as the constant is folded to 65535 and the variable extended to -1. A `return` of an
unsigned short from a function returning `int` is extended too; one declared to
return `unsigned short` is safe where its callers see the declaration (*Beebium*).
Assignment, arithmetic, `>>`, `&`, `if (us)`, `!us` and array indexing are right.

**Cast it to `int`**, which cures all of them: `show((int)us)`, `switch ((int)us)`,
`if ((int)us > 0)`. Arguments to `printf` need it too. An `unsigned char` argument is
passed correctly. Chess stores a castle as `0xFF00`, and `prvar[ply] > 0` stopped its
line of play at one until it had the cast.

The CambZ project wrote two tools that find these places from clang's syntax tree of
the host build (compiled with `-std=gnu89 -funsigned-char`): `audit-acorn-c.py` lists
them, with the pass 2 faults below and signed right shifts, and `fix-acorn-c.py` adds
the casts. Run on chess before its fix, `fix-acorn-c.py --dry-run` found exactly the
two faulty comparisons.

### A narrowing cast does nothing

No cast to a narrower type truncates or extends anything, whether its result is a
condition or a value. With `us = 0xFFFF`, `(int)(short)us` is 65535 and
`(short)us / 2` is 32767. With `g = 256` (an `unsigned short`), `r = 0x1234` and
`i = 0x11234` (both `int`), `(unsigned char)g` is 256, `(unsigned char)r + 1` is
`0x1235`, `(unsigned short)i` is 70196, and `if ((unsigned char)g == 0)` is false.
Only storing into a `char` or `short` variable narrows the value.

Mask instead: `(unsigned char)(e & 0xFF)`, `(unsigned short)(e & 0xFFFF)`, and for a
signed 16-bit value `(((int)e & 0xFFFF) ^ 0x8000) - 0x8000`. Or assign to a variable
of the narrow type first. Look out for `(unsigned char)(x >> 8)` and for
`(short)(a + b)` relied on to wrap at 16 bits. `fix-acorn-c.py` adds the masks where
the operand is wider and not already masked or a constant that fits. Chess has no
narrowing casts. (CambZ project.)

### Constructs that make pass 2 fail

These give "LLBE fails -- program failure in module pass2/...", or "Heap failure --
Cannot extend heap". All were found by the CambZ project, whose `PORTING.md` has the
rewrites it used:

| Construct | Message | Instead |
|---|---|---|
| the value of `n++` or `n--` on an `unsigned short`: `c = n--`, `while (n--)`, `a[i]++` as an operand | `pass2/Amap` | `while (n != 0) { --n; ... }`; `--n`, and `n--` as a statement, are right, as is `n++` on a `short` or through a pointer |
| a constant `/` or `%` with an unsigned side: `((unsigned short)6)/3`, `((unsigned)6)%3` | `pass2/C-op` | a plain constant; the same division at run time is right |
| a call straight through an array of function pointers: `(*t[i])()` | `pass2/Not in use`, `Register not claimed`, or heap failure | `{ proc_ptr f = t[i]; (*f)(x); }` |

After one of these, or the hang below, later compiles on the same machine may fail
strangely ("internal error", heap failure, or a hang), so try each suspect on a
fresh machine.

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

### A cast in an array's dimension makes the compiler hang

```c
unsigned short a[8+1];                        /* compiles */
unsigned short b[((unsigned char)0x08)+1];    /* never finishes */
int c[(int)8];                                /* nor this */
```

Any cast in any dimension does it. Pass 1 of the compiler follows a null pointer
round and round with no check on its stack (*Beebium*, in the debugger), so a real
machine should hang the same way. The compiler runs on with no output until ESCAPE
stops it; after that, later compiles
on the same machine seemed to hang too, so test a suspect on a fresh machine. Give
array sizes plain constants: a program whose constants are written as
`((word)0x0400)` needs a twin without the cast for its dimensions. (Measured by the
CambZ project.)

### "LLBE fails -- program failure in module pass2/Adump", with `!` or `==` in an initialiser

```c
char a = 1; int b = 80;           /* compiles */
char c = (!0); int d = 80;        /* pass2/Adump/3 */
char e = (1==1); int f = 80;      /* pass2/Adump/2 */
int g = (!0); int h = 80;         /* fails too */
char i = (!0);                    /* compiles, if it is the last initialised */
```

A static initialiser that is a constant expression using `!` or `==` makes pass 2
fail when another initialised variable follows it. In a larger file the same fault
was reported as `pass2/Stack`. So the 1980s favourite `#define TRUE (!FALSE)` breaks
initialisers: define `TRUE` as `1`. (Measured by the CambZ project.)

### The preprocessor expands `#define` lines that `#ifndef` skips

```c
#define GET_CH panos_get_ch
...
#ifndef GET_CH
#define GET_CH getchar      /* skipped, but expanded all the same */
#endif
```

cpp expands macros in a `#define` line even inside a skipped region, so the skipped
line became `#define panos_get_ch getchar`. As `getchar` is a function-like macro in
`stdio.h`, used there without its arguments, the compile stopped with "number of
macro actual parameters does not agree with definition". A `#define` that may be
skipped must not name a function-like macro without its arguments; CambZ wrote a
function, `default_get_ch`, to name instead. (CambZ project.)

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
- `printf`'s `%lX` prints a decimal number and a letter X: `%06lX` of `0xC5F` gives
  `003167X`. `%lx` is right but in capitals (`C5F`), as is `%x`; `%ld` and `%04X` are
  right (CambZ).
- `getchar()` waits for a whole line, which Panos echoes and lets the user edit. For
  single keys see below.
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

**Single keys, without echo or RETURN**, can be read in two ways (measured by the
CambZ project, on Beebium at speed 10; see its `docs/keyboard-on-panos.md`):

- **The device `rawkb:`.** `fopen("rawkb:","r")` and `getc` return each key at once,
  not echoed: RETURN is 13. `getchar()` from the ordinary keyboard still works after.
- **The host's OSBYTE calls**, through the Panos procedure `OSByte`, whose results come
  before its arguments:

  ```c
  extern int OSByte() asm;
  unsigned int r1, r2; int cbit;
  OSByte(&r1, &r2, &cbit, a, x, y);     /* OSBYTE a with X=x, Y=y */
  ```

  | Call | Result |
  |---|---|
  | `128, 255, 0` | `r1` is the number of keys waiting |
  | `129, cs & 255, cs >> 8` | waits up to `cs` centiseconds: `r1` the key and `r2` 0, or `r2` 255 if none came |
  | `4, 1, 0` | cursor keys give 136 to 139 (left, right, down, up) and COPY 135; `4, 0, 0` restores |
  | `225, 128, 0` | function keys give 128 (f0) upwards; `225, 1, 0` restores |
  | `229, 1, 0` | ESCAPE gives 27 instead of stopping the program; `229, 0, 0` restores |
  | `134, 0, 0` | `r1` the text cursor's column and `r2` its row, counted from the text window's corner |

  Restore what you change before the program ends. An OSBYTE that returns two values
  puts the 6502's X in `r1` and Y in `r2`.
- **Without `229, 1`, ESCAPE ends the program**, even while it waits in OSBYTE 129:
  no 27 comes back. Panos prints "+++ Fatal event: Escape / Detected by module Event"
  and leaves the screen as it was, with any VDU 28 text window and the OSBYTE 4 and
  225 settings still in force. CambZ sets `229, 1` while it runs and restores it at
  exit. The alternative a C program can call is `DeclareEventHandler` (Panos
  Programmer's Reference Manual, chapter 12), which we have not tried.

### Acorn's C library and the Tube are slow; Panos's library is faster

Measured by the CambZ project on Beebium at real speed, on a machine the console did
not start (see the timing note at the end):

- **Reading a file with `fread` or `getc` takes about 0.9 ms a byte**, 1.1 KB/s:
  12.3 s for a 13.6 KB file on a DFS floppy. Asking `fread` for the whole file at
  once, for single bytes or for 1 KB blocks made no difference. It is probably one
  OSBGET for each byte (not traced).
- **Panos's `LoadFile`** (Programmer's Reference Manual 7.9) loads the whole file with
  one OSFILE on the host, as Panos's `copy` does: 2.7 s for the same file, about 5
  KB/s, which is the floppy's own speed. A Panos `STRING` is passed as its characters
  and then its length, and a negative result is an error:

  ```c
  extern int LoadFile() asm;
  r = LoadFile(name, strlen(name), size, buffer);
  ```

  `BlockRead` and `SBlockRead` (6.17 and 6.22) read blocks from a stream; untried.
- **Screen output is one OSWRCH a byte across the Tube** however it is written:
  `putc`, an `fwrite` of a large block, or Panos's stream calls. Each VDU byte costs
  the 6502 about 0.1 ms, more for a character printed in MODE 0 (*Beebium*). The two
  processors do not overlap, though: the host waits while the 32016 works out the
  next bytes. CambZ's title, 24 KB of VDU 23 and printed codes stored compressed,
  took 17.5 s when it was expanded and sent a byte at a time, and no less in 1 KB
  `fwrite`s. Expanded into memory first and sent with one `fwrite`, it took 4.8 s.
  So work out a large picture before you send any of it.
- **Time on a machine the console did not start.** The console's serial copy
  holds output to 0.5 ms a byte, which doubled CambZ's first figure.

CambZ's `PORTING.md`, section "Acorn's C library and the Tube", has the full
account. Chess reads its 9,500-byte opening book with `getc`; at that rate the book
would take about 8.5 s of its start-up, though we have not timed it.

### `fopen` of a disc file fails in a program run from a command file

A program typed at the Panos prompt opens its files; the same program run from a
command file does not. Panos's tidying up after the failed open frees a field of its
own that it never set (*Beebium*, traced in the coprocessor debugger). Depending on
what that memory holds, `fopen` either returns `NULL` quietly, or Panos prints
"Panic: Store.SystemDeallocate fails" and the machine drops to the BBC Micro's `*`
prompt. A program that may be started from a command file must do without streams
for its files. It should read a file whole with `GetFileInformation` and `LoadFile`,
and write one with `SaveFile(name, strlen(name), (unsigned)length, buffer)`
(Programmer's Reference Manual 7.10), which replaces any file of that name. Chess is
started by typing `chess`, so its `getc` reads work; a play script would break them.
(CambZ project; its `PORTING.md` has the details.)

### The tools

- `cc name` compiles `name-c`; `link name c,pas` makes `name-rif`. A C program
  needs both libraries (*Beebium*).
- **The linker ignores case, and Panos's library has many names.** Our `expand`
  clashed with Panos's `Expand`: "makes unqualified reference to symbol which is
  multiply defined". Rename yours. Others found: `Stop`, `Name`, `FileName`,
  `Allocate`, `Deallocate`, `Call` and `OSByte` (CambZ, which renames with
  `#define`).
- **Module names clash too.** The library has modules `File` and `IO`; CambZ's
  `file.c` and `io.c` displaced them, and the link failed with "no definition found
  for code symbol FindInput". Name modules distinctively.
- **A module with only data cannot refer to other modules**: "Fatal error: unused
  link table entries in module ...". A table of pointers to other modules'
  functions needs one function in its module, which can do nothing. (CambZ.)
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
