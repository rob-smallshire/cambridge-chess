# The names of the discs and the archive in dist/, which carry the version from
# src/version.h with _ for . (2026.2 makes cambridge-chess-2026_2.ssd). Sourced by
# the other scripts, from the project's directory.
version=$(sed -n 's/^#define VERSION "\(.*\)"$/\1/p' src/version.h | tr . _)
test -n "$version"
game_filename=cambridge-chess-$version.ssd
source_filename=cambridge-chess-source-$version.ssd
archive_filename=cambridge-chess-$version.zip
