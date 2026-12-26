# Porting notes

`git diff` against `original/chess.c` shows little, because the program is now in
modules. These are the changes.

## For Panos and its compiler

- **Modules.** The compiler runs out of memory on the whole file, so it is now
  `chess.c`, `moves.c`, `think.c` and `ui.c`, sharing `chess.h`. The functions are
  otherwise in their original order and style.
- **Curses** is replaced by `scrn.c`, which has only the calls the program makes.
  Like curses it keeps two copies of the screen and sends the differences.
- **The clock** was `time()`. It is now `centisecs()`, also in `scrn.c`.
- **Input** is a line at a time from Panos, with its echo and editing, so
  `readline` takes the size of its buffer and no longer handles keys itself.
- **Names.** `expand` became `expandply`, as the linker confuses it with Panos's
  `Expand`. `chess.opn` is `chess-dat`, `chess.001` is `mate4-dat`, `chess.lst` is
  `chess-lis`, and a game saved with no name is `game-dat`.
- `bzero` and `memset` became `clear64`, and the arguments affected by the
  compiler's `unsigned short` fault have casts. See the
  [notes on Acorn's C compiler](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/languages/c/compiler-faults.md).

## Faults in the 1987 program, corrected

- With `BSD` defined, `ataks` cleared `sizeof a` bytes of a table passed as a
  pointer: four bytes, not 128.
- `"o-o-o"` needs six bytes and `mvstr1` had five, so it ran into `mvstr2`.
- `o-o` also matched castling on the queen's side. With both possible the move was
  ambiguous and refused.
- In the opening book a kingside castle could be read as queenside, from what an
  earlier line had left in the buffer.
- Loading a game counted one move too many.
- `undo` after castling wrote outside the board, and after a king's move left the
  king marked as moved.
- `set` looked for the black king on f8, not e8, so Black could never castle.
- After the player mated the computer, the player's moves were still taken, and
  the computer never answered. A move is now refused with "game over"; `undo`,
  `get` and `quit` still work.
- `undo` could not take back the first move of a game, or the first after `get`.
- The search adds its moves to the game's list, and could run off the end of it.
  The arrays indexed by ply had 30 entries but nothing kept the search, its
  extensions and its captures within them. They are larger, and the search stops
  at 20 ply.
- With no moves yet played the search read the element before the list's start.
- The first clock shown was the time since an arbitrary date.
- A missing book, or a file that could not be opened, was not noticed.

## Left alone

- The evaluation and the search, with their move ordering. `CaptureSearch` records
  the capture after the best one as its "killer", which looks like a slip but
  affects only the order in which moves are tried.
- `undo` does not restore a pawn that promoted or was taken *en passant*.
- Stalemate is not recognised.
- The time control can stop a search before it has tried the best move. With 60
  seconds a move the sample position's mate is found but then missed; with 300 it
  is delivered.

## Checking it

`chess bench <depth> [game]` and `chess play <depth> <moves>` run without a display,
clock or opening book, so that their output depends only on their arguments. The
host build, with the address and undefined-behaviour sanitizers, and the program on
the emulated 32016 gave the same moves, scores and node counts for both positions
to depth 3, and for 60 plies of self-play at depth 2.

The 32016 searches between 30 and 100 positions a second.

## The graphical board

- **`squares.c`** draws the board in MODE 0 by sending the VDU drivers of the BBC Micro
  ordinary bytes through `rawvdu:`. A square is 6 characters by 3 (48 by 24 pixels).
- **Pieces** are made of characters defined with VDU 23 as they are needed. With a second
  processor all of 128 to 255 can be defined, which
  [`probe7.c`](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/probes/probe7.c) checks. All the
  pieces on both colours of square need 288, so the one used longest ago is replaced.
- **Shapes** are in `pieces.c`, which `tools/make-pieces.py` writes.
- **Typing** is confined to a text window, so that a long line cannot run over the board.
- **`chess text`** gives the original board. The search is not changed.

## The title screen

- **`title.c`** prints it as characters, in the same way as the pieces. The picture is in
  `shapes.c`, which `tools/make-title.py` draws and cuts up. Filling it in as triangles on
  the BBC Micro (PLOT 85) also worked, but took half a minute.
  Change `NAME` in the script for another name, and it is made to fit.
- **VDU 19** makes white show as black while it is drawn, and then reveals it all at once.
