#!/usr/bin/env python3
"""Generate the Vantra default pointer as an HVIF (Haiku Vector Icon) blob.

Format follows src/libs/icon/flat_icon/FlatIconImporter.cpp in Haiku:
  'ficn' magic, styles, paths, shapes. Only solid RGB styles and
  NO_CURVES paths are used. Coordinates use read_coord (1 or 2 bytes).

Output: vantra-pointer.hvif (binary) and vantra-pointer.inc (C array text).
Style: classic Mac OS 8-like arrow, white fill, black outline. Own geometry.
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

# Design units are in Haiku's 32-unit cursor space (rendered into 22 px),
# so the arrow is scaled by 32/22 to fill the cursor box.
K = 32.0 / 22.0 * 0.95
_OUTER = [(0, 0), (0, 17), (4, 13), (7, 20), (10, 19), (7, 12), (12, 12)]
_INNER = [(1.8, 3.2), (1.8, 13.2), (4.8, 10.8), (7.4, 16.6), (8.4, 16.1),
          (5.8, 10.6), (9.6, 10.6)]
OUTER = [(round(x * K * 2) / 2, round(y * K * 2) / 2) for x, y in _OUTER]
INNER = [(round(x * K * 2) / 2, round(y * K * 2) / 2) for x, y in _INNER]

PATH_FLAG_CLOSED = 2
PATH_FLAG_NO_CURVES = 8
SHAPE_TYPE_PATH_SOURCE = 10
STYLE_TYPE_SOLID_COLOR_NO_ALPHA = 3


def write_coord(out, c):
    if float(c).is_integer() and -32 <= c <= 95:
        out.append(int(c + 32) & 0x7F)
        return
    v = int(round((c + 128.0) * 102.0))
    assert 0 <= v < 0x8000, c
    out.append(0x80 | (v >> 8))
    out.append(v & 0xFF)


def build():
    b = bytearray(b"ncif")  # little-endian uint32 of FLAT_ICON_MAGIC
    # styles: black outline, white fill
    b.append(2)
    for r, g, bl in ((0, 0, 0), (255, 255, 255)):
        b.append(STYLE_TYPE_SOLID_COLOR_NO_ALPHA)
        b += bytes((r, g, bl))
    # paths
    b.append(2)
    for poly in (OUTER, INNER):
        b.append(PATH_FLAG_CLOSED | PATH_FLAG_NO_CURVES)
        b.append(len(poly))
        for x, y in poly:
            write_coord(b, x)
            write_coord(b, y)
    # shapes: outline (style 0, path 0), fill (style 1, path 1)
    b.append(2)
    for style, path in ((0, 0), (1, 1)):
        b.append(SHAPE_TYPE_PATH_SOURCE)
        b.append(style)
        b.append(1)
        b.append(path)
        b.append(0)  # shape flags: no transform
    return bytes(b)


def as_c_array(data, name):
    lines = []
    for i in range(0, len(data), 12):
        chunk = ", ".join("0x%02x" % x for x in data[i:i + 12])
        lines.append("\t" + chunk + ",")
    return "const uint8 %s[] = {\n%s\n};\n" % (name, "\n".join(lines))


if __name__ == "__main__":
    data = build()
    with open(os.path.join(HERE, "vantra-pointer.hvif"), "wb") as f:
        f.write(data)
    with open(os.path.join(HERE, "vantra-pointer.inc"), "w") as f:
        f.write(as_c_array(data, "kCursorSystemDefault"))
    print("bytes:", len(data))
