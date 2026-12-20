#!/usr/bin/env bash
# Builds and runs The Last Haul's rules checks without Unreal.
#
#   bash Tests/run.sh            run every check
#   bash Tests/run.sh Saves      run only the checks whose name contains "Saves"
#
# Needs only a C++ compiler (g++ or clang++). Nothing is written into the project:
# the build and the checks' scratch files go to a temporary folder that is removed
# afterwards.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-g++}"
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/last-haul-build-XXXXXX")"
trap 'rm -rf -- "$BUILD"' EXIT

# The sanitizers stop the run on memory mistakes, integer overflow and numbers too big
# for the type they are stored in, inside the game's rules. Ordinary checks miss those.
"$CXX" -std=c++20 -O1 -g -fno-omit-frame-pointer \
    -Wall -Wextra -Werror=format -Werror=return-type \
    -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all \
    -I "$ROOT/Tests/engine_stub" \
    -I "$ROOT/Source/LastHaul" \
    "$ROOT/Source/LastHaul/HaulCareer.cpp" \
    "$ROOT/Tests/engine_stub/EngineStub.cpp" \
    "$ROOT/Tests/main.cpp" \
    "$ROOT/Tests/freight_tests.cpp" \
    "$ROOT/Tests/upkeep_tests.cpp" \
    "$ROOT/Tests/save_tests.cpp" \
    "$ROOT/Tests/soak_tests.cpp" \
    -o "$BUILD/rules_checks"

# The checks' own scratch files (pretend save files) go inside the build folder too, so
# they are removed with it even if a check crashes.
mkdir -p "$BUILD/scratch"
UBSAN_OPTIONS="print_stacktrace=1" TMPDIR="$BUILD/scratch" "$BUILD/rules_checks" "$@"
