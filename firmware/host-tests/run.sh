#!/bin/sh
# Host-side checks of the timing table, adjust clamping and palette mapping.
#   FABGL_DIR=/path/to/FabGL ./run.sh
# APLLCalcParams() is copied out of your FabGL checkout so the APLL figures
# match the library exactly.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC="$HERE/../CrtTester"
: "${FABGL_DIR:?set FABGL_DIR to a FabGL 1.0.9 checkout}"
OUT=$(mktemp -d)
python3 - "$FABGL_DIR/src/fabutils.cpp" "$OUT/apll.cpp" <<'PY'
import sys
src = open(sys.argv[1]).read()
i = src.index('void APLLCalcParams(double freq')
j = src.index('\n}\n', i) + 3
open(sys.argv[2], 'w').write(
    '#include "fabgl.h"\n#define FABGLIB_XTAL 40000000\n#define FABGLIB_USE_APLL_AB_COEF 0\n'
    'namespace fabgl {\nconst FontInfo FONT_8x8={8,8}, FONT_8x14={8,14};\n' + src[i:j] + '\n}\n')
PY
g++ -std=c++17 -Wall -I"$HERE" -I"$SRC" -o "$OUT/test_modes" \
    "$HERE/test_modes.cpp" "$SRC/modes.cpp" "$OUT/apll.cpp"
"$OUT/test_modes"
