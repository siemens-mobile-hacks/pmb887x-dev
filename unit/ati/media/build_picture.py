#!/usr/bin/env python3
"""Generates picture.inc: a baseline 4:2:0 JPEG and its planes decoded with a floating-point IDCT."""
import io
import math
import os

import numpy as np
from PIL import Image

WIDTH = 64
HEIGHT = 32
ZIGZAG = sorted(range(64), key=lambda i: (i // 8 + i % 8, i // 8 if (i // 8 + i % 8) % 2 else i % 8))


def draw_picture():
    y, x = np.mgrid[0:HEIGHT, 0:WIDTH]
    red = 128 + 100 * np.sin(x / 5)
    green = 255 * y / HEIGHT
    blue = np.where((x // 6 + y // 5) % 2, 220, 40)
    return Image.fromarray(np.dstack([red, green, blue]).astype(np.uint8))


def encode_picture():
    output = io.BytesIO()
    draw_picture().save(output, "JPEG", quality=85, subsampling="4:2:0")
    return output.getvalue()


def parse_segments(data):
    tables = {"quantization": {}, "huffman": {}}
    position = 2
    while True:
        marker = data[position + 1]
        size = int.from_bytes(data[position + 2:position + 4], "big")
        body = data[position + 4:position + 2 + size]
        position += 2 + size
        if marker == 0xDB:
            for start in range(0, len(body), 65):
                tables["quantization"][body[start]] = body[start + 1:start + 65]
        elif marker == 0xC4:
            while body:
                lengths = body[1:17]
                symbols = body[17:17 + sum(lengths)]
                tables["huffman"][body[0]] = build_codes(lengths, symbols)
                body = body[17 + len(symbols):]
        elif marker == 0xDA:
            return tables, data[position:-2].replace(b"\xff\x00", b"\xff")


def build_codes(lengths, symbols):
    codes = {}
    code = 0
    symbols = iter(symbols)
    for length, count in enumerate(lengths, 1):
        for _ in range(count):
            codes[length, code] = next(symbols)
            code += 1
        code <<= 1
    return codes


def decode_planes(data):
    tables, stream = parse_segments(data)
    bits = iter("".join(f"{byte:08b}" for byte in stream))
    basis = np.array([[math.sqrt((1 if u else 0.5) / 4) * math.cos((2 * x + 1) * u * math.pi / 16)
                       for x in range(8)] for u in range(8)])

    def read_symbol(codes):
        length = code = 0
        while (length, code) not in codes:
            code = code * 2 + int(next(bits))
            length += 1
        return codes[length, code]

    def read_value(size):
        if size == 0:
            return 0
        value = int("".join(next(bits) for _ in range(size)), 2)
        return value if value >> (size - 1) else value - (1 << size) + 1

    def read_block(table, predictor):
        quantization = tables["quantization"][table]
        predictor += read_value(read_symbol(tables["huffman"][table]))
        coefficients = np.zeros(64)
        coefficients[0] = predictor * quantization[0]
        index = 1
        while index < 64:
            symbol = read_symbol(tables["huffman"][0x10 | table])
            if symbol == 0:
                break
            index += symbol >> 4
            coefficients[ZIGZAG[index]] = read_value(symbol & 15) * quantization[index]
            index += 1
        pixels = basis.T @ coefficients.reshape(8, 8) @ basis + 128
        return np.clip(np.rint(pixels), 0, 255), predictor

    planes = [np.zeros((HEIGHT, WIDTH)), np.zeros((HEIGHT // 2, WIDTH // 2)), np.zeros((HEIGHT // 2, WIDTH // 2))]
    predictors = [0, 0, 0]
    for row in range(HEIGHT // 16):
        for column in range(WIDTH // 16):
            for plane, blocks in ((0, 2), (1, 1), (2, 1)):
                for block in range(blocks * blocks):
                    top = (row * blocks + block // blocks) * 8
                    left = (column * blocks + block % blocks) * 8
                    pixels, predictors[plane] = read_block(min(plane, 1), predictors[plane])
                    planes[plane][top:top + 8, left:left + 8] = pixels
    return planes


def format_bytes(name, data):
    rows = [", ".join(f"0x{byte:02X}" for byte in data[i:i + 16]) for i in range(0, len(data), 16)]
    return f"static const uint8_t {name}[] = {{\n" + "".join(f"\t{row},\n" for row in rows) + "};\n"


picture = encode_picture()
planes = decode_planes(picture)
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "picture.inc"), "w") as output:
    output.write(f"#define PICTURE_WIDTH {WIDTH}U\n#define PICTURE_HEIGHT {HEIGHT}U\n\n")
    output.write(format_bytes("PICTURE_JPEG", picture))
    for name, plane in zip(("Y", "U", "V"), planes):
        output.write("\n" + format_bytes(f"PICTURE_{name}", plane.astype(np.uint8).tobytes()))
