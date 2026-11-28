#!/bin/sh
set -eu

cd "$(dirname "$0")"

cmake -S . -B build
cmake --build build --parallel
install -m 644 build/flasher89-pre-*.bin ../../boot/
