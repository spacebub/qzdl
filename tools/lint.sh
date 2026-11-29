#!/bin/sh
# Runs clang-tidy over the project sources.
#
# Usage: tools/lint.sh [build-dir]
#
# The build directory just has to contain a compile_commands.json, which cmake
# writes out on its own (CMAKE_EXPORT_COMPILE_COMMANDS is set in CMakeLists.txt).
set -eu

BUILD_DIR=${1:-build}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

if [ ! -f "$BUILD_DIR/compile_commands.json" ]; then
    echo "no compile_commands.json in $BUILD_DIR; run cmake first" >&2
    exit 1
fi

DB_DIR=$(mktemp -d)
trap 'rm -rf "$DB_DIR"' EXIT

# Third party and generated sources are not ours to fix. clang-tidy checks every
# entry of a file. Tests and bench trees compile the gui sources again, so the
# database keeps one entry per file.
FILES=$(python3 -c '
import json, sys
root, db, out = sys.argv[1:4]
kept = {}
for entry in json.load(open(db)):
    path = entry["file"]
    if path.startswith(root + "/src/") and "/external/" not in path:
        kept.setdefault(path, entry)
json.dump(list(kept.values()), open(out + "/compile_commands.json", "w"))
print("\n".join(kept))
' "$ROOT" "$BUILD_DIR/compile_commands.json" "$DB_DIR")

# The check set and the per-check opt-outs live in .clang-tidy. Warnings are not
# errors there, so clang-tidy exits 0 with a page of them: the output is what says
# whether anything was found.
echo "== clang-tidy =="

REPORT=$(echo "$FILES" | xargs -P "$(nproc)" -I{} clang-tidy -p "$DB_DIR" --quiet "{}" 2>&1) \
    || { printf '%s\n' "$REPORT"; echo "clang-tidy failed to run" >&2; exit 1; }

printf '%s\n' "$REPORT"

if printf '%s\n' "$REPORT" | grep -qE '\[[a-z0-9-]+,?[a-z0-9-]*\]$'; then
    echo "clang-tidy reported the above" >&2
    exit 1
fi

exit 0
