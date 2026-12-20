#!/bin/sh
# Build CHESS with Acorn's compiler, on an emulated BBC Micro with a 32016,
# and make the discs and archive in dist/. It does what the source disc's readme tells
# its user to do: install to the hard disc, then build there.
#
#   tools/build-panos.sh            at ten times a real machine's speed
#   SPEED=1 tools/build-panos.sh    at a real machine's speed
#
# The machine is left running at the Panos prompt, in adfs::0.$.chess. Stop it
# with tools/console.sh stop.
set -eu
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
cd "$project_dirpath"
console() { tools/console.sh "$@"; }
: "${SPEED:=10}"
: "${BEEBIUM_DIRPATH:=$project_dirpath/../beebium}"
: "${BEEBIUM_SERVER_FILEPATH:=$BEEBIUM_DIRPATH/build/src/server/beebium-server}"
floppy_filepath=build/console/default.ssd
mkdir -p build/console build/panos

# Run a Panos command; fail if it does. The prompt comes back either way.
panos() {
    console run "$1" --prompt "->" --timeout "${2:-120}"
    console run "show var cli\$resultcode" | grep -q '"16_0"' || {
        echo "build-panos: failed: $1" >&2; exit 1; }
}

tools/make-discs.sh source
console stop >/dev/null 2>&1 || true
cp dist/chess-source.ssd "$floppy_filepath"      # the console's own floppy
console launch --preset model-b-plus-32016-copro \
    --server "$BEEBIUM_SERVER_FILEPATH" -- --speed "$SPEED" \
    --floppy "0:$project_dirpath/$floppy_filepath"
console run "*Panos" --prompt "->" --timeout 120
panos "set date 20-dec-86 12:00"
panos "dfs::0.install" 600
panos "build" 6000
# The program does not fit beside its source; the floppy here is only a copy.
for name in mate4-dat chess-dat readme-txt build-cmd install-cmd chess-h \
    shapes-c title-c pieces-c squares-c scrn-c ui-c think-c moves-c chess-c; do
    console rm "$name"
done
panos "copy chess-rif -to dfs::0" 300
console get chess-rif --to build/panos
tools/make-discs.sh game
tools/make-discs.sh archive
ls -l dist
