#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
CXX="${CXX:-g++}"

"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -O2 \
  -I "$ROOT/Plugins/MedievalVillage/Source/MedievalVillage/Public" \
  "$ROOT/tests/layout_tests.cpp" -o "$WORK/layout_tests"
"$WORK/layout_tests"
python3 "$ROOT/tests/check_integration.py"
