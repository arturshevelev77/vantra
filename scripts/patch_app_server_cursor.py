#!/usr/bin/env python3
"""Replace Haiku's default pointer in app_server with Vantra's pointer.

Usage: patch_app_server_cursor.py <haiku-src>/src/servers/app/CursorData.cpp

Replaces the body of `const uint8 kCursorSystemDefault[] = { ... };` with
vantra/brand/cursor/vantra-pointer.inc. Idempotent. Only the default arrow
changes; other standard cursors (text, resize, copy...) stay as in Haiku.
Recorded in docs/FORK_CHANGES.md.
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
INC = os.path.join(HERE, "..", "vantra", "brand", "cursor", "vantra-pointer.inc")

def main(path):
    src = open(path, encoding="utf-8").read()
    new = open(INC, encoding="utf-8").read()
    pattern = re.compile(r"const uint8 kCursorSystemDefault\[\] = \{.*?\};\n", re.S)
    if not pattern.search(src):
        sys.exit("kCursorSystemDefault not found in " + path)
    out = pattern.sub(lambda m: new, src, count=1)
    if out != src:
        open(path, "w", encoding="utf-8").write(out)
        print("patched", path)
    else:
        print("already patched", path)

if __name__ == "__main__":
    main(sys.argv[1])
