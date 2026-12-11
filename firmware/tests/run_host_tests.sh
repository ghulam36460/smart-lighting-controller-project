#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-clang}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
CFLAGS="-std=c11 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer"

"$CC" $CFLAGS -I"$ROOT/main" \
  "$ROOT/tests/test_radar.c" "$ROOT/main/radar.c" -o "$OUT/test_radar"
"$OUT/test_radar"

"$CC" $CFLAGS -I"$ROOT/main" \
  "$ROOT/tests/test_control.c" "$ROOT/main/control_state.c" "$ROOT/main/status_auth.c" \
  -o "$OUT/test_control"
"$OUT/test_control"
