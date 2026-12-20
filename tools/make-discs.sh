#!/bin/sh
# Make the discs in dist/ with oaknut's disc tool (PyPI: oaknut-disc).
#
#   tools/make-discs.sh source    chess-source.ssd, from src, original and panos
#   tools/make-discs.sh game      chess-game.ssd, with build/panos/chess-rif
set -eu
cd "$(dirname "$0")/.."
mkdir -p dist
image_filepath=dist/chess-$1.ssd
rm -f "$image_filepath"

# The Panos file name-type is t.name on a DFS disc, t standing for the type.
add() { disc put --meta-format none "$image_filepath:$1" "$2"; }

case $1 in
source)
    disc create "$image_filepath" --title "CHESS SRC"
    for module in chess moves think ui scrn; do add "c.$module" "src/$module.c"; done
    add h.chess src/chess.h
    add e.install panos/install.cmd
    add e.build panos/build.cmd
    add t.readme panos/source.txt ;;
game)
    disc create "$image_filepath" --title "CHESS"
    add r.chess build/panos/chess-rif
    add t.readme panos/play.txt ;;
esac
add d.chess original/chess.opn
add d.mate4 original/chess.001
