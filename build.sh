#!/bin/sh
# Configures and builds the port on Linux. Output: MXSuperfly in out/build/linux-release (or $MX_BUILD_DIR), with
# libdxcompiler.so and the compiler folder it needs beside it. README.md lists the packages it needs. Run it again after
# changing the sources.
set -e
cd "$(dirname "$0")"
if [ ! -f assets/default.xbe ]; then
    echo "Put the full game files in the assets folder first: it needs default.xbe with the game's folders beside it."
    exit 1
fi
build="${MX_BUILD_DIR:-out/build/linux-release}"
[ -f "$build/build.ninja" ] || cmake --preset linux-release -B "$build"
cmake --build "$build" "$@"
echo "Built: $build/MXSuperfly"
