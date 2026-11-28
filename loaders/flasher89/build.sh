#!/bin/sh
set -eu

cd "$(dirname "$0")"

for target in siemens-pmb8876:siemens apoxi-pmb8875:apoxi-pmb8875 apoxi-pmb8876:apoxi-pmb8876; do
	board=${target%:*}
	name=${target#*:}
	cmake -S src/pre -B "build/pre-$name" -DBOARD="$board"
	cmake --build "build/pre-$name" --parallel
	install -m 644 "build/pre-$name/flasher89-pre.bin" "../../boot/flasher89-pre-$name.bin"
done

for target in siemens:usart apoxi:usart apoxi:usb; do
	platform=${target%:*}
	link=${target#*:}
	cmake -S . -B "build/$platform-$link" -DPLATFORM="$platform" -DLINK="$link"
	cmake --build "build/$platform-$link" --parallel
done
