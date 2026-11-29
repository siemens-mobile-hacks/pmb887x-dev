#!/bin/sh
set -eu

cd "$(dirname "$0")"

cmake -S . -B build
cmake --build build --parallel
for platform in siemens apoxi; do
	install -m 644 "build/flasher89-$platform.bin" "../../boot/flasher89-$platform.bin"
done
