#!/bin/bash
set -eu
cd "$(dirname "$0")"
board=${BOARD:-siemens-el71}
target=${1:-sdram_bench}
cmake -B "build/$board" -DBOARD="$board" -DSOAK_SECONDS="${SOAK_SECONDS:-60}"
cmake --build "build/$board" --target "$target"
if [[ ${2:-} != --build-only ]]; then
	exec ../../boot.sh "build/$board/$target.bin"
fi
