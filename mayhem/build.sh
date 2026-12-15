#!/usr/bin/env bash
# mayhem/build.sh — builds the whole of libxrpl (every src/libxrpl module) twice:
# sanitized with the fuzz harnesses (mayhem/harnesses/*.cpp -> /mayhem/<name> +
# /mayhem/<name>-standalone), and with normal flags together with upstream's full
# gtest suite (src/tests/libxrpl -> mayhem/build/test/xrpl_tests, run by
# mayhem/test.sh). See mayhem/CMakeLists.txt.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS SRC

cd "$SRC"

# 1+2) Sanitized library + harnesses. Assertions stay enabled (no NDEBUG), as with
# upstream's -Dassert=ON fuzzing builds, so XRPL_ASSERT violations abort.
# mayhem/lsan_off.cc (LeakSanitizer off at build time) is linked into every
# fuzz and -standalone binary.
cmake -S mayhem -B mayhem/build/fuzz -G Ninja -DXRPL_FUZZ=ON \
    -DLSAN_OFF_SRC="$SRC/mayhem/lsan_off.cc" \
    -DCMAKE_BUILD_TYPE=None \
    -DCMAKE_C_FLAGS="-O1 -fsanitize=fuzzer-no-link $SANITIZER_FLAGS $DEBUG_FLAGS" \
    -DCMAKE_CXX_FLAGS="-O1 -fsanitize=fuzzer-no-link $SANITIZER_FLAGS $DEBUG_FLAGS"
cmake --build mayhem/build/fuzz -j"$MAYHEM_JOBS"
for b in mayhem/build/fuzz/fuzz_*; do
    [ -x "$b" ] && [ -f "$b" ] && cp -f "$b" "$SRC/"
done

# 3) Unit tests with normal flags.
cmake -S mayhem -B mayhem/build/test -G Ninja -DXRPL_FUZZ=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
    -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build/test -j"$MAYHEM_JOBS"
