#!/usr/bin/env bash
# Verify that markus.h and main.cc are accepted by the Safe C++ compiler
# (safec++). This is a *proof* check: zero errors means the code is Safe-C++-
# legal (no raw pointers, no unsafe constructs, etc.).
#
# Usage: ./safe-c-check.sh
#
# The script looks for safec++ in this order:
#   1. $SAFECXX environment variable
#   2. safec++ on PATH
#   3. /Users/cristian/Tools/safe-c-macos-arm64/bin/safec++ (local dev box)
# If no toolchain is found it prints a skip message and exits 0, so it is
# safe to call from CI on machines without the toolchain (CI can instead use
# safe-c-check/Dockerfile, which bundles the Safe C release package).
set -u

cd "$(dirname "$0")"

find_safecxx() {
  if [ -n "${SAFECXX:-}" ] && command -v "$SAFECXX" >/dev/null 2>&1; then
    echo "$SAFECXX"
    return 0
  fi
  if command -v safec++ >/dev/null 2>&1; then
    echo "safec++"
    return 0
  fi
  local local_toolchain="/Users/cristian/Tools/safe-c-macos-arm64/bin/safec++"
  if [ -x "$local_toolchain" ]; then
    echo "$local_toolchain"
    return 0
  fi
  return 1
}

SAFECXX_PATH=$(find_safecxx) || {
  echo "safe-c-check: safec++ not found; skipping (set SAFECXX or add it to PATH, or use safe-c-check/Dockerfile)"
  exit 0
}

echo "safe-c-check: using $SAFECXX_PATH"

status=0

# 1. markus.h standalone (via a minimal TU that exercises the public API).
echo "safe-c-check: checking markus.h (safe-c-check/check.cc)..."
if ! "$SAFECXX_PATH" -fsafe-cxx -fsyntax-only -std=c++20 -ferror-limit=100000 \
     -I. safe-c-check/check.cc; then
  status=1
fi

# 2. main.cc (includes markus.h and the CLI).
echo "safe-c-check: checking main.cc..."
if ! "$SAFECXX_PATH" -fsafe-cxx -fsyntax-only -std=c++20 -ferror-limit=100000 \
     -I. main.cc; then
  status=1
fi

if [ "$status" -eq 0 ]; then
  echo "safe-c-check: OK (0 errors)"
else
  echo "safe-c-check: FAILED" >&2
fi
exit "$status"
