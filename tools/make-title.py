"""Draw the picture on the title screen and write it, cut into characters, as src/shapes.c.

    uv run python tools/make-title.py [PREVIEW.png]

The pieces are the outlines in make-pieces.py, so they match the board's. The name is
in Libre Baskerville (tools/fonts), after the printer to the University of Cambridge. Plotting
all this on a BBC Micro took half a minute; printing it as characters is far quicker.
"""
import importlib.util, math, pathlib, sys
from PIL import Image, ImageDraw, ImageFont

root_dirpath = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("pieces", root_dirpath / "tools/make-pieces.py")
pieces = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pieces)

NAME = "CAMBRIDGE CHESS"
LINE = 1.7          # the thickness of the lines inside a piece


def box(x0, y0, x1, y1):
    return (x0, y0, x1, y0, x1, y1, x0, y1)


# Cambridge by night, with y upwards from the ground. A unit is a row of pixels.
def window(x, width, foot, spring, top):
    """A pointed window, its middle at x."""
    w = width / 2
    return (x - w, foot, x + w, foot, x + w, spring, x + w * 0.75, spring + (top - spring) * 0.6, x, top,
            x - w * 0.75, spring + (top - spring) * 0.6, x - w, spring)


def turret(x, width, top, cap):
    """A turret with an onion cap and a finial."""
    w = width / 2
    return [box(x - w, 0, x + w, top), box(x - w - 0.75, top, x + w + 0.75, top + 1.5),
            (x - w, top + 1.5, x + w, top + 1.5, x + w * 0.95, top + cap * 0.35, x + w * 0.5, top + cap * 0.55,
             x + w * 0.2, top + cap * 0.7, x, top + cap, x - w * 0.2, top + cap * 0.7, x - w * 0.5, top + cap * 0.55,
             x - w * 0.95, top + cap * 0.35)]


def battlements(x0, x1, y, step=4):
    return [box(x, y, min(x + step / 2, x1), y + 1.8) for x in range(x0, x1, step)]


def skyline():
    """The white walls, the black windows in them, and the white tracery in those."""
    walls, dark, light = [], [], []
    # ranges of college buildings, with chimneys
    for x0, x1, height in ((4, 62, 27), (84, 126, 31), (194, 232, 31), (256, 316, 27)):
        walls += [box(x0, 0, x1, height), *battlements(x0, x1, height)]
        for x in range(x0 + 5, x1 - 2, 8):
            dark += [window(x, 3, height - 11, height - 6, height - 4), window(x, 3, height - 22, height - 17, height - 15)]
        walls += [box(x, height, x + 3, height + 7) for x in range(x0 + 9, x1 - 6, 17)]
    # a church with a spire
    walls += [box(66, 0, 82, 50), *turret(67, 3, 50, 9), *turret(81, 3, 50, 9), (68, 50, 80, 50, 74, 94)]
    dark += [window(74, 5, 34, 41, 45), window(74, 1.5, 54, 58, 60), box(66, 30, 82, 31)]
    light += [box(73.6, 34, 74.4, 45)]
    # a tower with four pinnacles
    walls += [box(236, 0, 254, 68), *battlements(237, 254, 68), *turret(237, 4, 68, 14), *turret(253, 4, 68, 14)]
    dark += [window(241.5, 4, 48, 57, 61), window(248.5, 4, 48, 57, 61), box(239, 43, 251, 44), box(239, 64, 251, 65)]
    light += [box(241.1, 48, 241.9, 61), box(248.1, 48, 248.9, 61)]
    # King's College Chapel: the west front
    walls += [box(134, 0, 186, 62), (134, 62, 186, 62, 160, 70), *turret(133, 9, 76, 20), *turret(187, 9, 76, 20),
              box(124, 0, 129, 22), box(191, 0, 196, 22), box(159, 69, 161, 76), box(157.5, 73, 162.5, 74)]
    walls += [box(x, 62 + 7.5 * (1 - abs(x + 1.5 - 160) / 26), x + 3, 66 + 8 * (1 - abs(x + 1.5 - 160) / 26))
              for x in (140, 146, 152, 165, 171, 177)]
    dark += [window(160, 34, 21, 43, 58), window(160, 8, 0, 9, 13), window(147, 3, 4, 11, 14), window(173, 3, 4, 11, 14)]
    for x in (133, 187):
        dark += [box(x - 3, y, x + 3, y + 1) for y in (18, 34, 50, 64)]
        dark += [box(x - 0.75, y, x + 0.75, y + 8) for y in (22, 38, 53, 67)]
    light += [box(x - 0.25, 21, x + 0.25, top) for x, top in (
        (147.5, 49), (151.5, 52.5), (155.75, 55), (160, 57.5), (164.25, 55), (168.5, 52.5), (172.5, 49))]
    light += [box(143, 31.5, 177, 32.3), box(143, 42.6, 177, 43.4)]
    light += [(a, 43, a + 0.8, 43, b + 0.8, 53, b, 53) for a, b in ((147.5, 155), (155.75, 164), (164.25, 155.5), (172.2, 164.5))]
    # the moon
    walls += [outline("ellipse", (291, 78, 305, 92))]
    dark += [outline("ellipse", (287, 80, 300, 94))]
    return [[[(x, -y) for x, y in (pairs(p) if isinstance(p[0], (int, float)) else p)] for p in part]
            for part in (walls, dark, light)]


STARS = [(12, 62), (27, 84), (41, 56), (52, 74), (60, 91), (92, 80), (101, 62), (113, 90), (120, 70), (122, 47),
         (146, 88), (172, 84), (200, 66), (206, 88), (219, 54), (224, 78), (231, 95), (262, 60), (270, 88),
         (279, 70), (284, 50), (309, 62), (313, 86)]


def pairs(numbers):
    return list(zip(numbers[::2], numbers[1::2]))


def outline(kind, numbers):
    if kind == "polygon":
        return pairs(numbers)
    x0, y0, x1, y1 = numbers
    n = 8 if x1 - x0 < 10 else 14
    return [((x0 + x1) / 2 + (x1 - x0) / 2 * math.cos(2 * math.pi * i / n),
             (y0 + y1) / 2 + (y1 - y0) / 2 * math.sin(2 * math.pi * i / n)) for i in range(n)]


def strokes(points):
    """A thick line through the points, as a quadrilateral for each part."""
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        length = math.hypot(x1 - x0, y1 - y0)
        dx, dy = (y1 - y0) / length * LINE / 2, (x0 - x1) / length * LINE / 2
        yield [(x0 + dx, y0 + dy), (x1 + dx, y1 + dy), (x1 - dx, y1 - dy), (x0 - dx, y0 - dy)]


# The screen is 1280 units wide and 1024 high, with 0,0 at the bottom left
MIDDLE = 640
HORIZON, NEAR = 672, 268    # where the board's sides would meet, and its front edge
GROUND = 440                # the ground behind it
ROWS = 26                   # of characters, from the top

image = Image.new("1", (640, 256))
canvas = ImageDraw.Draw(image)


def fill(polygon, ink, x=0, y=0, scale=1.0):
    """Fill a polygon whose origin goes at x, y on the screen, its own y being downwards."""
    points = [(math.floor((x + px * scale) / 2), 255 - math.floor((y - py * scale) / 4)) for px, py in polygon]
    canvas.polygon(points, fill=ink, outline=ink)


def piece(name, x, y, scale, white):
    """A piece standing at x, y, with a rim of the other colour to show it up."""
    fills, lines = pieces.SHAPES[name]
    body = [outline(kind, numbers) for kind, *numbers in fills]
    for dx, dy in ((-8, 0), (8, 0), (0, -8), (0, 8)):
        for polygon in body:
            fill(polygon, not white, x - 24 * scale + dx, y + 42 * scale + dy, scale)
    for polygon in body:
        fill(polygon, white, x - 24 * scale, y + 42 * scale, scale)
    for _, *numbers in lines:
        for part in strokes(pairs(numbers)):
            fill(part, not white, x - 24 * scale, y + 42 * scale, scale)


def up(depth):
    return HORIZON - (HORIZON - NEAR) * 10 / (10 + depth)


def board():
    """Eight rows in perspective, with a thick front edge."""
    for r in range(8):
        near, far = 1560 / (10 + r), 1560 / (11 + r)
        for c in range(-4, 4):
            corners = [(c * near, up(r)), ((c + 1) * near, up(r)), ((c + 1) * far, up(r + 1) - 4), (c * far, up(r + 1) - 4)]
            fill([(x, -y) for x, y in corners], (r + c) & 1, MIDDLE)
    near, far = 4 * 156, 4 * 1560 / 18
    fill([(x, -y) for x, y in ((-near, NEAR - 8), (near, NEAR - 8), (near, NEAR - 24), (-near, NEAR - 24))], 1, MIDDLE)
    canvas.line([((MIDDLE + x) / 2, 255 - y / 4) for x, y in (
        (-near, NEAR), (-far, up(8)), (far, up(8)), (near, NEAR))], fill=1)


def picture():
    for ink, polygons in zip((1, 0, 1), skyline()):
        for polygon in polygons:
            fill(polygon, ink, 0, GROUND, 4)
    for i, (x, y) in enumerate(STARS):
        for dx, dy in ((0, 0), (-1, 0), (1, 0), (0, -1), (0, 1))[:1 if i % 3 else 5]:
            image.putpixel((x * 2 + dx, round(255 - GROUND / 4 - y + dy)), 1)
    board()
    for name, x, depth, scale, white in (("queen", -225, 4, 6, 1), ("king", 225, 4, 6, 0), ("knight", -400, 1, 6, 1),
                                         ("rook", 410, 1, 5.5, 0), ("pawn", -70, 2, 4.5, 1), ("pawn", 75, 1, 5, 0)):
        piece(name, MIDDLE + x, up(depth) + 6, scale, white)
    heading(606, 5)


def glyph(font, letter, scale):
    """A letter as pixels, cut to its left and right edges, with its cap height in whole ones."""
    _, cap_top, _, base = font.getbbox("H")
    left, _, right, _ = font.getbbox(letter)
    margin = 4                          # rows above the capitals and below the line
    rows = round((base - cap_top) * scale / 2)      # a pixel is half as wide as it is high
    down = (base - cap_top) / rows
    columns = math.ceil((right - left) * scale)
    big = Image.new("L", (round(columns / scale), round((rows + 2 * margin) * down)))
    ImageDraw.Draw(big).text((-left, margin * down - cap_top), letter, font=font, fill=255)
    small = big.resize((columns, rows + 2 * margin), Image.Resampling.BOX).point(lambda v: 255 * (v >= 100))
    x0, _, x1, _ = small.getbbox()
    return small.crop((x0, 0, x1, small.height)), margin


def heading(width, top):
    """The name across the screen, its letters on whole pixels and never touching."""
    font = ImageFont.truetype(root_dirpath / "tools/fonts/LibreBaskerville-wght.ttf", 800,
                              layout_engine=ImageFont.Layout.BASIC)
    font.set_variation_by_axes([600])
    scale = min(width / font.getlength(NAME), 0.085)    # no higher than there is room for
    glyphs, x, gap = [], 0, 0
    for letter in NAME:
        if letter == " ":
            gap = round(font.getlength(" ") * scale) + 2
            continue
        bitmap, margin = glyph(font, letter, scale)
        x += gap
        glyphs.append((x, bitmap))
        x += bitmap.width
        gap = 4
    for at, bitmap in glyphs:
        image.paste(1, (at + (640 - x) // 2, top - margin), bitmap)


def cut():
    """The patterns, in order of first use, and the numbers of those in each place."""
    pixels, patterns, places = image.load(), {}, []
    for row in range(ROWS):
        for column in range(80):
            bits = sum(1 << (63 - i) for i in range(64) if pixels[column * 8 + i % 8, row * 8 + i // 8])
            places.append(patterns.setdefault(bits, len(patterns)))
    return list(patterns), places


def c_rows(items, length):
    return ",\n   ".join(",".join(items[i:i + length]) for i in range(0, len(items), length))


if __name__ == "__main__":
    picture()
    patterns, places = cut()
    runs = []                   # pairs: how many, of which
    for place in places:
        if runs and runs[-1][1] == place:
            runs[-1][0] += 1
        else:
            runs.append([1, place])
    words = [f"0x{w:X}" for bits in patterns for w in (bits >> 32, bits & 0xFFFFFFFF)]
    numbers = [str(n) for count, place in runs for n in ((place,) if count == 1 else (-count, place))]
    (root_dirpath / "src/shapes.c").write_text(
        "/*\n    shapes.c: the picture on the title screen, as characters.\n"
        "    Made by tools/make-title.py: change that, not this.\n\n"
        "    The shapes are the top and bottom halves of each different character.\n"
        "    The places are the shape to print at each place, by number, row by row.\n"
        "    A negative number, -n, means that the next shape is wanted n times.\n*/\n\n"
        f"unsigned int shapes[]=\n  {{\n   {c_rows(words, 6)}\n  }};\n\n"
        f"short places[]=\n  {{\n   {c_rows(numbers, 16)}\n  }};\n\nint nplaces={len(numbers)};\n")
    print(len(patterns), "patterns", len(numbers), "numbers")
    if len(sys.argv) > 1:
        image.resize((1280, 1024), 0).save(sys.argv[1])
