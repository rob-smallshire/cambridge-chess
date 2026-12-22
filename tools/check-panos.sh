#!/bin/sh
# Run the program from the game disc on an emulated machine, and see that it thinks
# just as the build for this one does. Run tools/check-host.sh first.
#
# It leaves pictures of the title screen and the board in build/.
set -eu
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
cd "$project_dirpath"
. tools/names.sh
: "${SPEED:=10}"
console() { tools/console.sh "$@"; }
console stop >/dev/null 2>&1 || true
mkdir -p build/console
cp "dist/$game_filename" build/console/default.ssd
console launch --preset model-b-plus-32016-copro -- --speed "$SPEED" \
    --floppy "0:$project_dirpath/build/console/default.ssd"
trap 'console stop >/dev/null 2>&1 || true' EXIT
console run "*Panos" --prompt "->" --timeout 120
{
    console run "dfs::0.chess bench 3" --prompt "->" --timeout 200
    console run "dfs::0.chess bench 3 dfs::0.mate4-dat" --prompt "->" --timeout 200
} > build/panos-output.txt
cat build/panos-output.txt
tr -d '\r' < build/panos-output.txt | grep -E '^(depth|move) ' > build/panos-moves.txt
diff build/host-moves.txt build/panos-moves.txt
tools/beebium.sh python tools/screen.py build/title-screen.png "dfs::0.chess" 40
tools/beebium.sh python tools/screen.py build/board.png 30 30 e2e4 15
echo "check-panos: passed"
