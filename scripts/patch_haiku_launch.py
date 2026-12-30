#!/usr/bin/env python3
"""Adjust Haiku's login launch config for Vantra.

Usage: patch_haiku_launch.py <haiku-src>/data/launch/user

Removes from the desktop target:
  - the Deskbar service (the right-side bar),
  - the installer desktop link job,
and drops the first-login dependency on Deskbar (otherwise first-login never runs).
Idempotent. Recorded in docs/FORK_CHANGES.md.
"""
import re, sys

def main(path):
    src = open(path, encoding="utf-8").read()
    out = src
    # 1. Deskbar service block
    out, n1 = re.subn(r"\n\tservice x-vnd\.Be-TSKB \{\n\t\tlaunch /system/Deskbar\n\t\ton initial_volumes_mounted\n\t\}\n", "\n", out)
    # 2. installer link job
    out, n2 = re.subn(r"\n\tjob create-installer-link \{.*?\n\t\}\n", "\n", out, flags=re.S)
    # 3. first-login no longer waits for Deskbar
    out, n3 = re.subn(r"\n\t\trequires x-vnd\.Be-TSKB", "", out)
    if out == src:
        print("already patched", path)
        return
    open(path, "w", encoding="utf-8").write(out)
    print("patched", path, "deskbar:", n1, "installer:", n2, "requires:", n3)

if __name__ == "__main__":
    main(sys.argv[1])
