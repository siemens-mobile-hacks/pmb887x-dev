#!/usr/bin/env python3
"""Generates audio-streams.inc: noise encoded as AAC and MP3 and the samples of a floating-point reference decoder."""
import os
import subprocess

import numpy as np

SAMPLE_RATE = 44100
SAMPLES = 10240
NOISE_SEED = 1
NOISE_LEVEL = 3000
STREAMS = (
    ("AAC", "adts", "aac", ("-c:a", "aac", "-b:a", "200k")),
    ("MP3", "mp3", "mp3", ("-c:a", "libmp3lame", "-b:a", "256k", "-write_xing", "0", "-id3v2_version", "0")),
)


def run_ffmpeg(arguments, data):
    command = ("ffmpeg", "-loglevel", "error", *arguments, "pipe:1")
    return subprocess.run(command, input=data, stdout=subprocess.PIPE, check=True).stdout


def format_rows(values, digits, columns):
    rows = [", ".join(f"0x{value:0{digits}X}" for value in values[i:i + columns])
            for i in range(0, len(values), columns)]
    return "".join(f"\t{row},\n" for row in rows)


raw_format = ("-f", "s16le", "-ar", str(SAMPLE_RATE), "-ac", "1")
noise = np.random.default_rng(NOISE_SEED).normal(0, NOISE_LEVEL, SAMPLES).astype("<i2").tobytes()
sections = [f"#define STREAM_SAMPLE_RATE {SAMPLE_RATE}U\n"]
for name, muxer, demuxer, codec in STREAMS:
    stream = run_ffmpeg((*raw_format, "-i", "pipe:0", *codec, "-fflags", "+bitexact", "-f", muxer), noise)
    samples = run_ffmpeg(("-flags2", "+skip_manual", "-f", demuxer, "-i", "pipe:0", "-f", "s16le"), stream)
    reference = np.frombuffer(samples, "<u2")
    sections.append(f"static const uint8_t {name}_STREAM[] = {{\n{format_rows(stream, 2, 16)}}};\n")
    sections.append(f"static const uint16_t {name}_SAMPLES[] = {{\n{format_rows(reference, 4, 16)}}};\n")
    print(name, len(stream), "bytes,", len(reference), "samples")
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio-streams.inc"), "w") as output:
    output.write("\n".join(sections))
