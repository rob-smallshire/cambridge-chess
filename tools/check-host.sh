#!/bin/sh
# Build the program for this machine, with the compiler's checks on memory and
# arithmetic, and see that it finds the moves it should.
set -eu
cd "$(dirname "$0")/.."
make ${CC:+CC="$CC"}
tools/moves.sh build/chess-host original/chess.001 > build/host-moves.txt
grep -q '^move g5f7  score 790  nodes 2258$' build/host-moves.txt || {
    echo "check-host: the wrong move for the sample position:" >&2
    cat build/host-moves.txt >&2; exit 1; }
build/chess-host play 2 60 > build/host-game.txt
test "$(wc -l < build/host-game.txt)" -eq 60
echo "check-host: passed"
