#!/usr/bin/env python3
import argparse
import hashlib
import struct
import subprocess
import tempfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parents[3]
FLASH_SIZE = 64 << 20
OFFSET = 1 << 20


def fixture(path, directory):
	source = path.read_bytes()
	name = path.relative_to(directory).as_posix().encode()
	if len(name) >= 512 or any(byte < 32 for byte in name):
		raise ValueError(f"Invalid TAP name: {path}")
	lines = subprocess.check_output(["node", TOOLS / "vkp-dump.mjs", path], text=True).splitlines()
	if not lines:
		raise RuntimeError(f"No reference output for {path}")
	valid = not lines[0].startswith("error ")
	digest = hashlib.md5()
	if valid:
		for line in lines:
			address, undo, old, new = line.split()
			data = bytes.fromhex(new)
			digest.update(struct.pack("<IIBB", int(address, 16), len(data), int(undo), old != "-"))
			if old != "-":
				digest.update(bytes.fromhex(old))
			digest.update(data)
	header = struct.pack("<III16s", len(name), len(source), valid, digest.digest())
	return header + name + source


def run_batch(image, count):
	image.seek(OFFSET)
	image.write(struct.pack("<4sI", b"VKP1", count))
	image.truncate(FLASH_SIZE)
	image.flush()
	subprocess.run([REPO / "tools/unit.py", "-d", "siemens-el71", "-u", "recovery-vkp", "-f", image.name,
		"--no-build", "-t", str(120 + count * 5)], cwd=REPO, check=True)


parser = argparse.ArgumentParser(description="Run the ARM VKP parser against @sie-js/vkp fixtures in QEMU")
parser.add_argument("--work-dir", type=Path)
parser.add_argument("--limit", type=int, default=0)
parser.add_argument("corpus", type=Path)
args = parser.parse_args()
directory = args.corpus.resolve()
files = sorted(directory.rglob("*.vkp"))
if not files:
	parser.error(f"No .vkp files in {directory}")
if args.limit < 0:
	parser.error("--limit must be non-negative")
if args.work_dir:
	args.work_dir.mkdir(parents=True, exist_ok=True)
with tempfile.NamedTemporaryFile(dir=args.work_dir, suffix=".bin") as image:
	image.write(b"\xFF" * OFFSET)
	image.seek(OFFSET + 8)
	count = 0
	for path in files[:args.limit or None]:
		record = fixture(path, directory)
		if len(record) > FLASH_SIZE - OFFSET - 8:
			parser.error(f"Patch does not fit in the fixture image: {path}")
		if image.tell() + len(record) > FLASH_SIZE:
			run_batch(image, count)
			image.seek(OFFSET + 8)
			count = 0
		image.write(record)
		count += 1
	run_batch(image, count)
