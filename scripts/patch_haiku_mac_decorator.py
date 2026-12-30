#!/usr/bin/env python3
"""Enable Haiku's MacDecorator add-on and make it the default decorator.

Usage: patch_haiku_mac_decorator.py <haiku-src>

Two idempotent edits in the Haiku tree:
  1. build/jam/packages/HaikuExtras -- ship MacDecorator in haiku_extras
     (WinDecorator stays out: it still lacks stack-and-tile support);
  2. src/servers/app/decorator/DecorManager.cpp -- when no decorator setting
     is saved, load /boot/system/add-ons/decorators/MacDecorator instead of
     the built-in "Default" (SATDecorator).

MacDecorator is Haiku's own decorator "resembling Mac OS 8 and 9": striped
title bar, square close/minimize/zoom buttons, black frame outline. Recorded
in docs/FORK_CHANGES.md.
"""
import os
import sys

MARKER = "Vantra: default to MacDecorator"
MAC_DECOR_PATH = "/boot/system/add-ons/decorators/MacDecorator"


def patch_extras(haiku_root):
    path = os.path.join(haiku_root, "build", "jam", "packages", "HaikuExtras")
    src = open(path, encoding="utf-8").read()
    if "\tMacDecorator\n" in src:
        print("already patched", path)
        return
    # The stale Haiku comment above the block contradicts the new content.
    src = src.replace(
        "# MacDecorator WinDecorator need improved stack and tile support",
        "# Vantra (T-055): MacDecorator ships now (see Decorators below);\n"
        "# WinDecorator still needs improved stack and tile support.", 1)
    old = """# Decorators
AddFilesToPackage add-ons decorators :
\tBeDecorator
\tFlatDecorator
\t;
"""
    new = """# Decorators
# Vantra (T-055): MacDecorator ships too; it already sits on SATDecorator.
# WinDecorator still lacks stack-and-tile support and stays out.
AddFilesToPackage add-ons decorators :
\tBeDecorator
\tFlatDecorator
\tMacDecorator
\t;
"""
    if old not in src:
        sys.exit("decorators block not found in " + path)
    open(path, "w", encoding="utf-8").write(src.replace(old, new, 1))
    print("patched", path)


def patch_decor_manager(haiku_root):
    path = os.path.join(haiku_root, "src", "servers", "app", "decorator",
        "DecorManager.cpp")
    src = open(path, encoding="utf-8").read()
    if MARKER in src:
        print("already patched", path)
        return
    old = """\tfCurrentDecorPath("Default")
{
\t_LoadSettingsFromDisk();
}
"""
    new = """\tfCurrentDecorPath("Default")
{
\t_LoadSettingsFromDisk();

\t// %s (T-055): without a saved setting use the Mac OS 8 style
\t// decorator add-on instead of the built-in SATDecorator.
\tif (fCurrentDecor == &fDefaultDecor) {
\t\tstatus_t error = B_OK;
\t\tDecorAddOn* decor = _LoadDecor("%s", error);
\t\tif (decor != NULL) {
\t\t\tfCurrentDecor = decor;
\t\t\tfCurrentDecorPath = "%s";
\t\t}
\t}
}
""" % (MARKER, MAC_DECOR_PATH, MAC_DECOR_PATH)
    if old not in src:
        sys.exit("DecorManager constructor not found in " + path)
    open(path, "w", encoding="utf-8").write(src.replace(old, new, 1))
    print("patched", path)


def main(haiku_root):
    patch_extras(haiku_root)
    patch_decor_manager(haiku_root)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
