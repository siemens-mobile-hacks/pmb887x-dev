#!/usr/bin/env python3
import argparse

from PIL import Image

parser = argparse.ArgumentParser(description="Generate the recovery spinner at both display sizes")
parser.add_argument("image")
parser.add_argument("output")
args = parser.parse_args()

DANGER_BACKGROUND = 0xA8C6

source = Image.open(args.image).convert("RGBA")
with open(args.output, "w") as output:
	output.write('#include "sprite.h"\n')
	output.write(f"\nconst uint16_t SPRITE_DANGER_BACKGROUND = 0x{DANGER_BACKGROUND:04X};\n")
	for size in (32, 64):
		image = source.resize((size, size), Image.Resampling.LANCZOS)
		output.write(f"\nconst uint16_t SPRITE_PIXELS_{size}[2][{size} * {size}] = {{\n")
		for background in (0xFFFF, DANGER_BACKGROUND):
			r, g, b = background >> 11, (background >> 5) & 63, background & 31
			canvas = Image.new("RGBA", image.size, (r * 255 // 31, g * 255 // 63, b * 255 // 31, 255))
			canvas.alpha_composite(image)
			pixels = [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) for r, g, b, _ in (canvas.getpixel((x, y)) for y in range(size) for x in range(size))]
			output.write("\t{\n")
			for start in range(0, len(pixels), 12):
				output.write("\t\t" + ", ".join(f"0x{v:04X}" for v in pixels[start:start + 12]) + ",\n")
			output.write("\t},\n")
		output.write("};\n")
