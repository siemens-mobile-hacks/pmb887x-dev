#!/bin/bash
# Usage: check-cases.sh CORPUS...
set -e
unit_dir=$(realpath "$(dirname "$0")/../../..")
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
cd "$unit_dir"
status=0
for corpus in "$@"; do
	cc -O1 -Wall -I. -o "$build_dir/check-$corpus" \
		-DDSP_CASES_INCLUDE="\"ati/dsp/cases/$corpus-cases.inc\"" \
		-DDSP_CASES_GOLDEN_INCLUDE="\"ati/dsp/cases/$corpus-golden.inc\"" \
		ati/dsp/cases/{check-cases,case-stream}.c ati/dsp/{xtensa,hifi}-model.c
	echo "$corpus:"
	"$build_dir/check-$corpus" || status=1
done
exit $status
