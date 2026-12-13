#!/bin/bash
set -eu
cd "$(dirname "$0")"

monitor=OFF
cable=OFF
case "${1:-}" in
	--monitor) monitor=ON; shift ;;
	--cable) cable=ON; shift ;;
	--help)
		echo "Usage: ./run.sh [--monitor | --cable] [boot options]"
		echo "Default: scan 108 GPIOs on E71 and check MCI pads through GPIO MON."
		echo "--monitor: check only the six MCI pads."
		echo "--cable: also scan GPIO11-15. Unplug the phone for 5 seconds when prompted."
		exit 0 ;;
esac

cmake -B build -DBOARD="${BOARD:-siemens-e71}" -DMONITOR_ONLY="$monitor" -DSCAN_CABLE="$cable"
cmake --build build
exec ../../boot.sh build/app.bin "$@"
