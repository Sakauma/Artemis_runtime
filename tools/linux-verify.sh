#!/usr/bin/env bash
# Verify the library on a Linux box (the one gate this repository cannot run in
# a macOS-only environment).
#
# usage: tools/linux-verify.sh [build-root]
#   build-root defaults to /tmp/artemis-linux-verify
#
# Runs, in order:
#   1. release configure/build + full regression suite
#   2. the headless (HEADLESS/NULL) configuration - the library without a host
#   3. ASan/UBSan build + suite
#   4. install + building examples/embed against the install tree
#   5. package the release tarballs
#
# Requires: cmake >= 3.16, a C++17 compiler, zlib headers (zlib1g-dev on
# Debian/Ubuntu), python3 optional for the contact sheet in text-calibration.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${1:-/tmp/artemis-linux-verify}
SRC_LIB=$(pkg-config --libs zlib 2>/dev/null || true)

echo "== 0. toolchain =="
cmake --version | head -1
c++ --version | head -1
if [ -z "$SRC_LIB" ] && ! ls /usr/include/zlib.h >/dev/null 2>&1; then
    echo "zlib headers not found: install zlib1g-dev (Debian/Ubuntu) or zlib-devel (Fedora)" >&2
    exit 1
fi

echo "== 1. release build + regression suite =="
cmake -S "$ROOT" -B "$WORK/rel" -DCMAKE_BUILD_TYPE=Release \
      -DARTC_BUILD_TESTS=ON -DARTC_BUILD_CLI=ON >/dev/null
cmake --build "$WORK/rel" --parallel "$(nproc)" >/dev/null
ctest --test-dir "$WORK/rel" --output-on-failure

echo "== 2. headless configuration (no host shell) =="
cmake -S "$ROOT" -B "$WORK/headless" -DCMAKE_BUILD_TYPE=Release \
      -DARTC_BUILD_MAC_HOST=OFF -DARTC_BUILD_TESTS=ON >/dev/null
cmake --build "$WORK/headless" --parallel "$(nproc)" >/dev/null
ctest --test-dir "$WORK/headless" --output-on-failure

echo "== 3. ASan/UBSan (leak check off: process-wide singletons) =="
cmake -S "$ROOT" -B "$WORK/san" -DCMAKE_BUILD_TYPE=Debug \
      -DARTC_BUILD_TESTS=ON -DARTC_BUILD_MAC_HOST=OFF \
      -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
      -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" >/dev/null
cmake --build "$WORK/san" --parallel "$(nproc)" >/dev/null
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 \
    ctest --test-dir "$WORK/san" --output-on-failure

echo "== 4. install + downstream example =="
cmake --install "$WORK/rel" --prefix "$WORK/stage" >/dev/null
cmake -S "$ROOT/examples/embed" -B "$WORK/example" \
      -DCMAKE_PREFIX_PATH="$WORK/stage" >/dev/null
cmake --build "$WORK/example" >/dev/null
"$WORK/rel/artc" --version

echo "== 5. release packages =="
(cd "$WORK/rel" && cpack >/dev/null && cpack --config CPackSourceConfig.cmake >/dev/null)
ls -l "$WORK/rel"/*.tar.gz

echo
echo "all gates passed on Linux"
