#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
sdk="${FM1_DOCK:-$PWD/build/sdk}"
cc -std=c99 -O2 -I"$sdk/firmware/dock" tests/smoke.c src/JAEL/horn.c -lm -o build/smoke
build/smoke
cc -std=c99 -O2 -Isrc/JAEL tests/loading.c -o build/loading
build/loading
