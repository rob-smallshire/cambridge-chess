#!/bin/sh
# Run beebium-console against this project's own emulated machine.
# BEEBIUM_DIRPATH is a Beebium source tree with a built server.
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
: "${BEEBIUM_DIRPATH:=$project_dirpath/../beebium}"
: "${BEEBIUM_CONSOLE_DIRPATH:=$project_dirpath/build/console}"
export BEEBIUM_CONSOLE_DIRPATH
exec uv run --quiet --project "$BEEBIUM_DIRPATH/clients/beebium-python-client" \
    --extra console beebium-console "$@"
