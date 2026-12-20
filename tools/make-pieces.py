"""Draw the chess pieces and write them as C data for the graphical board.

    uv run --with pillow python tools/make-pieces.py [PREVIEW.png]

A square is 6 by 3 characters in MODE 0, 48 by 24 pixels, and a pixel is half as
wide as it is high. The shapes below are on a grid of 48 by 48 of the pixel's
width, drawn large and then reduced. Writes src/pieces.c.
"""
import pathlib, sys
from PIL import Image, ImageDraw

WIDTH, HEIGHT, SCALE = 48, 24, 8
NAMES = "pawn knight bishop rook queen king".split()
root_dirpath = pathlib.Path(__file__).resolve().parent.parent

# For each piece: filled shapes, then the lines drawn inside them.
P, E, L = "polygon", "ellipse", "line"
SHAPES = {
    "pawn": ([(E, 17, 7, 31, 21), (E, 15, 19, 33, 25),
              (P, 21, 22, 27, 22, 29, 31, 35, 36, 35, 42, 13, 42, 13, 36, 19, 31)],
             [(L, 17, 37, 31, 37)]),
    "knight": ([(P, 19, 4, 23, 9, 30, 11, 36, 18, 39, 28, 39, 42, 14, 42, 14, 37, 18, 31, 25, 25,
                 22, 24, 17, 27, 14, 31, 9, 30, 7, 25, 11, 18, 14, 12, 17, 9)],
               [(L, 15, 16, 18, 16), (L, 28, 15, 32, 21, 34, 30, 34, 37), (L, 10, 26, 12, 26),
                (L, 18, 38, 34, 38)]),
    "bishop": ([(E, 21, 3, 27, 9), (E, 14, 8, 34, 31), (P, 18, 28, 30, 28, 32, 35, 16, 35),
                (P, 16, 35, 32, 35, 40, 38, 40, 42, 8, 42, 8, 38)],
               [(L, 24, 13, 24, 23), (L, 19, 18, 29, 18), (L, 19, 29, 29, 29), (L, 18, 34, 30, 34)]),
    "rook": ([(P, 10, 7, 16, 7, 16, 11, 21, 11, 21, 7, 27, 7, 27, 11, 32, 11, 32, 7, 38, 7, 38, 16,
               33, 19, 33, 32, 37, 36, 39, 36, 39, 42, 9, 42, 9, 36, 11, 36, 15, 32, 15, 19, 10, 16)],
             [(L, 13, 17, 35, 17), (L, 17, 33, 31, 33), (L, 12, 37, 36, 37)]),
    "queen": ([(P, 6, 12, 13, 24, 14, 7, 20, 22, 24, 5, 28, 22, 34, 7, 35, 24, 42, 12, 37, 33,
                37, 42, 11, 42, 11, 33), (E, 3, 9, 9, 15), (E, 11, 4, 17, 10), (E, 21, 2, 27, 8),
               (E, 31, 4, 37, 10), (E, 39, 9, 45, 15)],
              [(L, 14, 31, 34, 31), (L, 14, 36, 34, 36)]),
    "king": ([(P, 22, 2, 26, 2, 26, 5, 30, 5, 30, 9, 26, 9, 26, 14, 22, 14, 22, 9, 18, 9, 18, 5, 22, 5),
              (E, 5, 13, 25, 33), (E, 23, 13, 43, 33), (P, 24, 10, 30, 18, 24, 32, 18, 18),
              (P, 11, 28, 37, 28, 37, 42, 11, 42)],
             [(L, 24, 17, 24, 29), (L, 14, 31, 34, 31), (L, 14, 36, 34, 36)]),
}


def reduced(items, width=0):
    """The shapes as a set of (x, y) pixels."""
    image = Image.new("L", (WIDTH * SCALE, WIDTH * SCALE))
    draw = ImageDraw.Draw(image)
    for kind, *numbers in items:
        points = [n * SCALE for n in numbers]
        if kind == L:
            draw.line(points, fill=255, width=width * SCALE, joint="curve")
        else:
            getattr(draw, kind)(points, fill=255)
    image = image.resize((WIDTH, HEIGHT), Image.Resampling.BOX)
    return {(x, y) for x in range(WIDTH) for y in range(HEIGHT) if image.getpixel((x, y)) >= 110}


def grown(pixels):
    """The pixels and their neighbours, two across and one up and down."""
    near = [(0, 0), (1, 0), (-1, 0), (2, 0), (-2, 0), (0, 1), (0, -1), (1, 1), (-1, 1), (1, -1), (-1, -1)]
    return {(x + dx, y + dy) for x, y in pixels for dx, dy in near if 0 <= x + dx < WIDTH and 0 <= y + dy < HEIGHT}


def art(name, black):
    """(mask, ink): the pixels which hide the square, and which of them are white."""
    fills, lines = SHAPES[name]
    body, marks = reduced(fills), reduced(lines, 2)
    mask = grown(body)
    if black:                                  # black, its lines white, a white rim
        return mask, (mask - body) | (marks & body)
    return mask, body - marks                  # white, its lines and rim black


def words(pixels):
    """For each character, left to right then down, its top and bottom four rows."""
    return [sum(1 << (31 - i) for i in range(32) if (cx * 8 + i % 8, cy * 8 + half * 4 + i // 8) in pixels)
            for cy in range(3) for cx in range(6) for half in range(2)]


def c_rows(values):
    return ",\n   ".join(",".join(f"0x{v:X}" for v in values[i:i + 6]) for i in range(0, len(values), 6))


def c_table(name, black_and_index):
    rows = []
    for black in (False, True):
        for piece in NAMES:
            text = c_rows(words(art(piece, black)[black_and_index]))
            rows.append(f"   /* {'black' if black else 'white'} {piece} */\n   {text}")
    return f"unsigned int {name}[432]=\n  {{\n" + ",\n".join(rows) + "\n  };\n"


def c_rim():
    """The line round a square of the last move, just inside its edge."""
    line = {(x, y) for x in range(2, WIDTH - 2) for y in range(1, HEIGHT - 1)
            if x < 4 or x >= WIDTH - 4 or y in (1, HEIGHT - 2)}
    return f"unsigned int rim[36]=\n  {{\n   {c_rows(words(line))}\n  }};\n"


def preview(filepath):
    """Every piece on both colours of square, as the program draws them."""
    image = Image.new("L", (WIDTH * 12, HEIGHT * 2))
    for column in range(12):
        mask, ink = art(NAMES[column % 6], column >= 6)
        for row in range(2):
            for x in range(WIDTH):
                for y in range(HEIGHT):
                    light = (column + row) % 2 == 0
                    back = light or (x + y) % 2 == 0
                    image.putpixel((column * WIDTH + x, row * HEIGHT + y),
                                   255 * (((x, y) in ink) if (x, y) in mask else back))
    image.resize((image.width * 2, image.height * 4), 0).save(filepath)


if __name__ == "__main__":
    (root_dirpath / "src/pieces.c").write_text(
        "/*\n    pieces.c: the pieces for the graphical board, 48 by 24 pixels each.\n"
        "    Made by tools/make-pieces.py: change that, not this.\n\n"
        "    Two words to a character, 18 characters to a piece, left to right and then\n"
        "    down: white's pawn, knight, bishop, rook, queen and king, then black's.\n"
        "    Where cover has a 1 the piece hides its square, and shows ink's pixel.\n"
        "    The rim is the line round the squares of the last move.\n*/\n\n"
        + c_table("cover", 0) + "\n" + c_table("ink", 1) + "\n" + c_rim())
    if len(sys.argv) > 1:
        preview(sys.argv[1])
