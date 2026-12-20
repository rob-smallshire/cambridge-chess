#!/bin/sh
# What CHESS thinks of two positions, without the times: tools/moves.sh PROGRAM SAMPLE
set -eu
"$1" bench 3 | grep -E '^(depth|move) '
"$1" bench 3 "$2" | grep -E '^(depth|move) '
