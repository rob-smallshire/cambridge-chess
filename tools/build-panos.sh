#!/bin/sh
# Build CHESS with Acorn's compiler, on an emulated BBC Micro with a 32016.
#
#   tools/build-panos.sh            builds build/panos/chess-rif
#   SPEED=1 tools/build-panos.sh    the same at a real machine's speed
#
# The machine is left running at the Panos prompt with the program and its
# data in adfs::0.$.chess, the current directory. Stop it with
# tools/console.sh stop.
set -eu
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
console() { "$project_dirpath/tools/console.sh" "$@"; }
: "${SPEED:=10}"
: "${BEEBIUM_DIRPATH:=$project_dirpath/../beebium}"
: "${BEEBIUM_SERVER_FILEPATH:=$BEEBIUM_DIRPATH/build/src/server/beebium-server}"
out_dirpath=$project_dirpath/build/panos
mkdir -p "$project_dirpath/build/console" "$out_dirpath"

# Run a Panos command; fail if it does. The prompt comes back either way.
panos() {
    console run "$1" --prompt "->" --timeout "${2:-120}"
    console run "show var cli\$resultcode" | grep -q '"16_0"' || {
        echo "build-panos: failed: $1" >&2; exit 1; }
}

console stop >/dev/null 2>&1 || true
rm -f "$project_dirpath/build/console/default.ssd"
console launch --preset model-b-plus-32016-copro \
    --server "$BEEBIUM_SERVER_FILEPATH" -- --speed "$SPEED"
console run "*Panos" --prompt "->" --timeout 120
panos "set date 20-dec-86 12:00"
# the floppy holds 31 files of 7-character names; build on the hard disc
modules="chess moves think ui scrn"
sources=dfs::0.chess-h,dfs::0.chess-dat,dfs::0.mate4-dat
objects=
console put "$project_dirpath/src/chess.h" --as h.chess
console put "$project_dirpath/original/chess.opn" --as d.chess
console put "$project_dirpath/original/chess.001" --as d.mate4
for module in $modules; do
    console put "$project_dirpath/src/$module.c"
    sources=$sources,dfs::0.$module-c
    objects=$objects${objects:+,}$module
done
panos "create -dir adfs::0.\$.chess"
panos "copy $sources -to adfs::0.\$.chess" 300
panos "set dir adfs::0.\$.chess"
for module in $modules; do panos "cc $module" 3000; done
panos "link $objects c,pas" 1800
panos "copy chess-rif -to dfs::0" 300
console get chess-rif --to "$out_dirpath"
ls -l "$out_dirpath"
