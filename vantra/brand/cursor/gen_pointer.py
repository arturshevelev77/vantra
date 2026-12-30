#!/usr/bin/env python3
"""Generate the Vantra default pointer as an HVIF (Haiku Vector Icon) blob.

The arrow is the classic Mac OS arrow: a 16x16 pixel grid, black outline
('X') and white fill ('W'). Each grid pixel becomes one rectangle path in
Haiku's 32-unit cursor space (2 units per pixel), which the app_server
renders into 22 px. Format follows src/libs/icon/flat_icon/FlatIconImporter.cpp:
'ncif' magic, styles, paths, shapes. Only solid RGB styles and NO_CURVES
closed paths are used.

Output: vantra-pointer.hvif (binary) and vantra-pointer.inc (C array text).
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))

# 16x16 classic arrow. X = black outline, W = white fill, . = transparent.
ARROW = [
    "X...............",
    "XX..............",
    "XWX.............",
    "XWWX............",
    "XWWWX...........",
    "XWWWWX..........",
    "XWWWWWX.........",
    "XWWWWWWX........",
    "XWWWWWWWX.......",
    "XWWWWWWWWX......",
    "XWWWWWWWWWX.....",
    "XWWWWWXXXXXX....",
    "XWWXWWX.........",
    "XWX.XWWX........",
    "XX..XWWX........",
    "X....XWWX.......",
]

UNITS_PER_PIXEL = 2          # 16 px grid -> 32 cursor units
STYLE_TYPE_SOLID_COLOR_NO_ALPHA = 3
PATH_FLAG_CLOSED = 2
PATH_FLAG_NO_CURVES = 8
SHAPE_TYPE_PATH_SOURCE = 10


def runs(kind):
    """Horizontal runs of pixels of one kind, as (x, y, length)."""
    out = []
    for y, row in enumerate(ARROW):
        x = 0
        while x < len(row):
            if row[x] == kind:
                start = x
                while x < len(row) and row[x] == kind:
                    x += 1
                out.append((start, y, x - start))
            else:
                x += 1
    return out


def write_coord(out, c):
    if float(c).is_integer() and -32 <= c <= 95:
        out.append(int(c + 32) & 0x7F)
        return
    v = int(round((c + 128.0) * 102.0))
    assert 0 <= v < 0x8000, c
    out.append(0x80 | (v >> 8))
    out.append(v & 0xFF)


def rect_path(out_paths, x, y, w, h):
    u = UNITS_PER_PIXEL
    x0, y0 = x * u, y * u
    x1, y1 = (x + w) * u, (y + h) * u
    out_paths.append([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])


def build():
    black_paths, white_paths = [], []
    for x, y, n in runs("X"):
        rect_path(black_paths, x, y, n, 1)
    for x, y, n in runs("W"):
        rect_path(white_paths, x, y, n, 1)
    paths = black_paths + white_paths

    b = bytearray(b"ncif")                 # little-endian uint32 of FLAT_ICON_MAGIC
    b.append(2)                            # styles: black, white
    for r, g, bl in ((0, 0, 0), (255, 255, 255)):
        b.append(STYLE_TYPE_SOLID_COLOR_NO_ALPHA)
        b += bytes((r, g, bl))

    b.append(len(paths))                   # paths
    for poly in paths:
        b.append(PATH_FLAG_CLOSED | PATH_FLAG_NO_CURVES)
        b.append(len(poly))
        for x, y in poly:
            write_coord(b, x)
            write_coord(b, y)

    b.append(2)                            # shapes: outline, fill
    for style, first, count in ((0, 0, len(black_paths)),
                                (1, len(black_paths), len(white_paths))):
        b.append(SHAPE_TYPE_PATH_SOURCE)
        b.append(style)
        b.append(count)
        for i in range(first, first + count):
            b.append(i)
        b.append(0)                        # shape flags: no transform
    return bytes(b)


def as_c_array(data, name):
    lines = []
    for i in range(0, len(data), 12):
        chunk = ", ".join("0x%02x" % x for x in data[i:i + 12])
        lines.append("\t" + chunk + ",")
    return "const uint8 %s[] = {\n%s\n};\n" % (name, "\n".join(lines))


if __name__ == "__main__":
    for row in ARROW:
        assert len(row) == 16, row
    data = build()
    with open(os.path.join(HERE, "vantra-pointer.hvif"), "wb") as f:
        f.write(data)
    with open(os.path.join(HERE, "vantra-pointer.inc"), "w") as f:
        f.write(as_c_array(data, "kCursorSystemDefault"))
    print("bytes:", len(data), "black runs:", len(runs("X")), "white runs:", len(runs("W")))
