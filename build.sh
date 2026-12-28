#!/bin/bash
# Builds GUNE5D.ini, the file with all game changes.
#   ./build.sh path/to/main.dol
# main.dol comes from your own disc image (USA, revision 1): folder sys, file main.dol.
set -e
[ -f "$1" ] || { echo "Usage: ./build.sh path/to/main.dol (from your own disc)"; exit 1; }
DOL=$(realpath "$1"); HERE=$(cd "$(dirname "$0")" && pwd); B="$HERE/build"
SYM_COMMIT=4fdf0492
rm -rf "$B"; mkdir -p "$B/gdl/d/config/GUNE5D" "$B/work"
cp -r "$HERE"/mods/. "$B"/; cp "$DOL" "$B/dol/main.dol"
if [ -n "$SYMBOLS" ]; then cp "$SYMBOLS" "$B/gdl/d/config/GUNE5D/symbols.txt"
else curl -fsSL "https://raw.githubusercontent.com/sabishii-bit/Gauntlet-Dark-Legacy-Decompilation/$SYM_COMMIT/config/GUNE5D/symbols.txt" -o "$B/gdl/d/config/GUNE5D/symbols.txt"; fi
grep -rlI -e '@ROOT@' -e '@WORK@' "$B" | xargs sed -i "s#@ROOT@#$B#g; s#@WORK@#$B/work#g"
mkdir -p "$B/v13/g" "$B/v14/f" "$B/out" "$B/v20/o"
python3 "$B/v13/mk13.py" "$B/v13/g/GUNE5D.ini"
python3 "$B/v14/mk14.py" "$B/v14/f/GUNE5D.ini"
python3 "$B/v15/mk15.py" "$B/out/GUNE5D.ini"
BASEINI="$B/out/GUNE5D.ini" python3 "$B/v20/mk20.py" "$B/GUNE5D.ini"
echo; echo "Done: $B/GUNE5D.ini"
