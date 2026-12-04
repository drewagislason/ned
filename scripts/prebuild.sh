#!/bin/sh
# Ned prebuild script for flymake.
#
# flymake runs this as: (cd <project root> && sh scripts/prebuild.sh)
# It does the same code generation as src/Makefile (same commands, run from src/, so the
# generated files are byte-for-byte what make produces), without needing make:
#
#   tools/file2c         built from tools/file2c.c if missing or out of date
#   src/NedManual.h      from docs/NedManual.md   (variable gszNedManual)
#   src/NedSha.h         from the current git commit (variable gszNedSha)
#
# It is safe to run any number of times: a generated file is only rewritten when its source
# changed (the commit id, for NedSha.h), so flymake/make do not recompile for no reason.
#
# POSIX sh only (works with macOS /bin/sh and Linux dash/bash). The C compiler is $CC,
# default "cc". Any failure exits non-zero, which makes flymake fail the build.

CC=${CC:-cc}

# always run from the project root, even if invoked by hand from elsewhere
cd "$(dirname "$0")/.." || exit 1

fail()
{
  echo "prebuild.sh: error: $*" >&2
  exit 1
}

# true if $1 doesn't exist or is older than $2 (find -newer, since "test -nt" is not in older
# POSIX shells)
needs_update()
{
  [ ! -f "$1" ] && return 0
  [ -n "$(find "$2" -newer "$1" 2>/dev/null)" ] && return 0
  return 1
}

# 1. file2c, the tool that turns a text file into a C string
if needs_update tools/file2c tools/file2c.c; then
  echo "prebuild.sh: building tools/file2c with $CC"
  $CC tools/file2c.c -o tools/file2c || fail "can't compile tools/file2c.c"
fi

# 2. src/NedManual.h
if needs_update src/NedManual.h docs/NedManual.md; then
  echo "prebuild.sh: generating src/NedManual.h"
  (cd src && ../tools/file2c ../docs/NedManual.md NedManual.h gszNedManual) || fail "file2c failed for NedManual.h"
  [ -s src/NedManual.h ] || fail "src/NedManual.h is empty"
fi

# 3. src/NedSha.h (short git commit id, same as src/nedsha.sh; "unknown" if not a git checkout)
sha=$(git log --pretty=format:'%h' -n 1 2>/dev/null)
[ -n "$sha" ] || sha=unknown
if [ ! -f src/NedSha.txt ] || [ ! -f src/NedSha.h ] || [ "$(cat src/NedSha.txt)" != "$sha" ]; then
  echo "prebuild.sh: generating src/NedSha.h ($sha)"
  printf '%s' "$sha" > src/NedSha.txt || fail "can't write src/NedSha.txt"
  (cd src && ../tools/file2c NedSha.txt NedSha.h gszNedSha) || fail "file2c failed for NedSha.h"
  [ -s src/NedSha.h ] || fail "src/NedSha.h is empty"
fi

exit 0
