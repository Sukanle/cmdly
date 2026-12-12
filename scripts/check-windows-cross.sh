#!/bin/sh
# Type-check the cmdly sources for Windows with Zig's bundled clang.
#
# The module build cannot cross-compile: `import std.compat` needs a BMI built
# by the same compiler, and Zig ships libc++ without one. This script instead
# flattens the partitions into plain headers (scripts/flatten_modules.py) and
# compiles every translation unit with `zig c++ -target x86_64-windows-gnu`, so
# the #ifdef _WIN32 branches of io.cpp, history.cpp and the interfaces are at
# least compiled.
#
# Caveats, both from Zig/libc++ rather than from cmdly:
#   - libc++ does not implement std::move_only_function yet, so the check copy
#     substitutes std::function for it.
#   - the MinGW headers are case-sensitive on Linux and windows.h asks for
#     <IntSafe.h> while the file is intsafe.h; a tiny shim directory fixes it.
#
# Usage: scripts/check-windows-cross.sh [--keep]
set -eu

ZIG="${ZIG:-zig}"
command -v "$ZIG" >/dev/null 2>&1 || { echo "zig not found (set ZIG=...)" >&2; exit 1; }

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(mktemp -d)
if [ "${1:-}" != "--keep" ]; then
    trap 'rm -rf "$WORK"' EXIT
fi

python3 "$ROOT/scripts/flatten_modules.py" --out "$WORK" >/dev/null

# libc++ gap, see the header comment.
find "$WORK" -maxdepth 1 \( -name '*.h' -o -name '*.cpp' \) -print0 \
    | xargs -0 sed -i 's/std::move_only_function</std::function</g'

# Case-sensitive MinGW include, see the header comment.
LIB_DIR=$("$ZIG" env | sed -n 's/.*\.lib_dir = "\(.*\)",/\1/p')
SHIM="$WORK/shim"
mkdir -p "$SHIM"
ln -sf "$LIB_DIR/libc/include/any-windows-any/intsafe.h" "$SHIM/IntSafe.h"

export ZIG_GLOBAL_CACHE_DIR="$WORK/cache"
export ZIG_LOCAL_CACHE_DIR="$WORK/cache"

status=0
for source in "$WORK"/*.cpp; do
    object="${source%.cpp}.o"
    if "$ZIG" c++ -target x86_64-windows-gnu -std=c++23 -I"$WORK" -I"$SHIM" -c "$source" -o "$object" \
        > "$WORK/$(basename "$source").log" 2>&1; then
        printf '  ok   %s\n' "$(basename "$source")"
    else
        status=1
        printf '  FAIL %s\n' "$(basename "$source")"
        sed -n '/error:/p' "$WORK/$(basename "$source").log" | head -5
    fi
done

if [ "$status" -eq 0 ]; then
    echo "Windows cross-check passed."
else
    echo "Windows cross-check failed; logs are in $WORK" >&2
fi
exit "$status"
