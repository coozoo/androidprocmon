#!/usr/bin/env python3
"""Tells the bundled Qt where its plugins are, in the AppRun go-appimage writes.

    python3 tools/appimage/patch-apprun.py appdir/AppRun

go-appimage exports QT_PLUGIN_PATH only when it bundles everything (deploy -s), which we
don't. Without it Qt looks for its plugins where the build machine had them and beside the
program, finds no display plugin and aborts at start.

Fails when AppRun no longer looks as expected, so a changed go-appimage is noticed in CI
rather than by an AppImage that does not start.
"""

import sys

ANCHOR = "# Run experimental bundle that bundles everything"

ADDED = """\
############################################################################################
# Android Process Monitor: the bundled Qt's plugins
############################################################################################

# go-appimage says where they are only when it bundles everything
if [ -z "$QT_PLUGIN_PATH" ] ; then
  PLATFORMS=$(find "${HERE}" -type d -path '*/plugins/platforms' | head -n 1)
  if [ -n "$PLATFORMS" ] ; then
    export QT_PLUGIN_PATH="$(dirname "$PLATFORMS")"
  fi
fi

"""

path = sys.argv[1]
with open(path, encoding="utf-8") as f:
    lines = f.read().split("\n")
at = next((i for i, line in enumerate(lines) if line.startswith(ANCHOR)), None)
if at is None or at == 0 or not lines[at - 1].startswith("####"):
    sys.exit(f"{path}: no '{ANCHOR}' section; the AppRun of go-appimage has changed")
# before the banner of that section
lines[at - 1:at - 1] = ADDED.split("\n")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
print(f"{path}: Qt plugin path added")
