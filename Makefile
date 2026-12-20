# The host build, for testing: the same source on a modern machine.
# tools/build-panos.sh builds the real thing.
CC = cc
CFLAGS = -std=gnu89 -w -O1 -g -fsanitize=address,undefined -DHOST
SOURCES = src/chess.c src/moves.c src/think.c src/ui.c src/scrn.c src/squares.c src/pieces.c src/title.c src/shapes.c

build/chess-host: $(SOURCES) src/chess.h src/version.h
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

clean:
	rm -f build/chess-host

.PHONY: clean
