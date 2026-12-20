#!/bin/sh
# Make the discs and the archive in dist/ with oaknut's disc tool, which uv installs.
#
#   tools/make-discs.sh source    chess-source.ssd, from src, original and panos
#   tools/make-discs.sh game      chess-game.ssd, with build/panos/chess-rif
#   tools/make-discs.sh archive   chess.zip, both, for an Econet file server
set -eu
cd "$(dirname "$0")/.."
mkdir -p dist
disc() { uv run --quiet --locked disc "$@"; }
case $1 in
archive) image_filepath=dist/chess.zip ;;
*) image_filepath=dist/chess-$1.ssd ;;
esac
rm -f "$image_filepath"

# The Panos file name-type is t.name on a DFS disc, t standing for the type.
add() { disc put --meta-format none "$image_filepath:$1" "$2"; }

# On ADFS and NFS name-type is _type.name: the file name in the directory _type.
# Panos gives every file the RISC OS filetype &FFF, so these have it too.
stamp=1986-12-20T12:00:00     # Panos 1.40 shows no date for 2026
put() {
    disc put --meta-format none --filetype 0xfff --datestamp "$stamp" \
        --access WR/R "$image_filepath:Chess._$1" "$2"
}

case $1 in
archive)
    disc create "$image_filepath"
    for directory in Chess Chess._c Chess._h Chess._cmd Chess._dat Chess._txt Chess._rif; do
        disc mkdir "$image_filepath:$directory"
        disc set-datestamp "$image_filepath:$directory" "$stamp"
    done
    for module in chess moves think ui scrn squares pieces title shapes; do put "c.$module" "src/$module.c"; done
    put h.chess src/chess.h
    put h.version src/version.h
    put cmd.build panos/build.cmd
    put txt.readme panos/econet.txt
    put rif.chess build/panos/chess-rif
    put dat.chess original/chess.opn
    put dat.mate4 original/chess.001
    exit ;;
source)
    disc create "$image_filepath" --title "CHESS SRC"
    for module in chess moves think ui scrn squares pieces title shapes; do add "c.$module" "src/$module.c"; done
    add h.chess src/chess.h
    add h.version src/version.h
    add e.install panos/install.cmd
    add e.build panos/build.cmd
    add t.readme panos/source.txt ;;
game)
    disc create "$image_filepath" --title "CAM CHESS"
    add r.chess build/panos/chess-rif
    add t.readme panos/play.txt ;;
esac
add d.chess original/chess.opn
add d.mate4 original/chess.001
