#!/usr/bin/env python3
import argparse
import datetime
import mmap
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import time
from pathlib import Path

import numpy
from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
LOADER_DIR = TOOLS_DIR.parent
REPO_DIR = LOADER_DIR.parents[2]
EMULATOR = REPO_DIR / "build" / "pmb887x-emu"
FONT_SOURCE = LOADER_DIR / "recovery" / "font.c"
STUB = LOADER_DIR / "build" / "emergency-stub.bin"
RECOVERY = LOADER_DIR / "build" / "recovery.elf"
PATCH_TOOL = TOOLS_DIR / "patch-bootcore.py"
VKP = REPO_DIR.parent / "patches-src" / "emergency_menu" / "build" / "emergency_menu.vkp"
FULLFLASH_DIR = Path("/home/azq2/Documents/Siemens/backup/emu")
DEVICES = {"EL71": "siemens-el71", "E71": "siemens-e71", "S68": "siemens-s68"}

FIRST_CHAR = 0x20
LARGE_SCREEN_WIDTH = 240
SELECTION_RGB565 = 0x341C
FLASH_BASE = 0xA0000000
HOOK_ADDRESS = 0xA000101C
STUB_ADDRESS = 0xA001A000
HOOK_ORIGINAL = bytes([0x03, 0x00, 0x00, 0xEB])
MARKER = b"EMERGENCY-TEST!!"
DEFAULT_TIMEOUT = 30
STARTUP_KEYS_RELEASE_S = 7
BACKUP_DIR = "backup"
BACKUP_IMEI = {"EL71": "358941005120442", "S68": "490154203237518"}
ESN_OTP_KEY = bytes([0x32, 0xE5, 0xF7, 0x03])
KEY_SELECT = "f1"
KEY_BACK = "f2"
KEY_OK = "kp_enter"
KEY_END = "f4"


def load_fonts():
	source = FONT_SOURCE.read_text()
	fonts = {}
	for match in re.finditer(r"const font_t (\w+) = \{ (\d+), (\d+), (\w+), (\w+) \};", source):
		name, ascent, descent, glyphs_name, bitmap_name = match.groups()
		bitmap_text = re.search(rf"{bitmap_name}\[\] = \{{(.*?)\}};", source, re.S).group(1)
		glyphs_text = re.search(rf"{glyphs_name}\[[^]]*\] = \{{(.*?)\n\}};", source, re.S).group(1)
		bitmap = [int(value, 16) for value in re.findall(r"0x[0-9A-F]{4}", bitmap_text)]
		glyphs = [tuple(int(value) for value in entry.split(", "))
			for entry in re.findall(r"\{ (-?\d+, -?\d+, -?\d+, -?\d+, -?\d+, -?\d+) \}", glyphs_text)]
		fonts[name] = (int(ascent), int(descent), glyphs, bitmap)
	return fonts


FONTS = load_fonts()


def rgb565_to_rgb(color):
	return (((color >> 11) & 0x1F) << 3, ((color >> 5) & 0x3F) << 2, (color & 0x1F) << 3)


class TestFailure(Exception):
	pass


class Layout:
	def __init__(self, width, height):
		is_large = width >= LARGE_SCREEN_WIDTH
		self.regular = FONTS["FONT_REGULAR_LARGE" if is_large else "FONT_REGULAR_SMALL"]
		self.bold = FONTS["FONT_BOLD_LARGE" if is_large else "FONT_BOLD_SMALL"]
		self.line_height = self.regular[0] + self.regular[1] + (4 if is_large else 2)
		self.baseline = (self.line_height - self.regular[0] - self.regular[1]) // 2 + self.regular[0]
		self.softkey_y = height - self.line_height
		self.content_lines = (self.softkey_y - 2 * self.line_height) // self.line_height

	def render(self, text, font):
		_, _, glyphs, bitmap = font
		pad = 4
		width = sum(glyphs[ord(character) - FIRST_CHAR][5] for character in text) + 2 * pad
		mask = numpy.zeros((self.line_height, width), dtype=bool)
		pen = pad
		for character in text:
			offset, glyph_width, glyph_height, x_offset, y_offset, advance = glyphs[ord(character) - FIRST_CHAR]
			top = self.baseline - y_offset - glyph_height
			for row in range(glyph_height):
				for column in range(glyph_width):
					if bitmap[offset + row] & (0x8000 >> column) and 0 <= top + row < self.line_height:
						mask[top + row, pen + x_offset + column] = True
			pen += advance
		columns = numpy.flatnonzero(mask.any(axis=0))
		return mask[:, columns[0]:columns[-1] + 1]


class Screen:
	def __init__(self, image):
		self.image = image.convert("RGB")
		self.pixels = numpy.asarray(self.image).astype(numpy.int16)
		self.layout = Layout(self.image.width, self.image.height)
		height = self.layout.line_height
		self.title_y = height
		self.lines_y = [2 * height + line * height for line in range(self.layout.content_lines)]

	def band(self, y):
		band = self.pixels[y:y + self.layout.line_height]
		colors, counts = numpy.unique(band.reshape(-1, 3), axis=0, return_counts=True)
		background = colors[counts.argmax()]
		return numpy.any(band != background, axis=2), tuple(int(value) for value in background)

	def find(self, y, text, font, is_exact=False):
		mask, _ = self.band(y)
		template = self.layout.render(text, font)
		width = template.shape[1]
		if width > mask.shape[1]:
			return False
		windows = numpy.lib.stride_tricks.sliding_window_view(mask, width, axis=1)
		windows = windows.transpose(1, 0, 2)
		inner = slice(1, width - 1)
		matches = numpy.all(windows[:, :, inner] == template[:, inner], axis=(1, 2))
		if not is_exact:
			return bool(matches.any())
		gap = font[2][0][5] * 2
		for x in numpy.flatnonzero(matches):
			if not mask[:, x + width:x + width + gap].any():
				return True
		return False

	def has_title(self, title):
		return self.find(self.title_y, title, self.layout.bold, True)

	def has_status(self, text):
		return self.find(0, text, self.layout.regular)

	def has_softkey(self, text):
		return self.find(self.layout.softkey_y, text, self.layout.bold, True)

	def contains(self, text):
		return any(self.find(y, text, self.layout.regular) for y in self.lines_y)

	def selected_y(self):
		selection = rgb565_to_rgb(SELECTION_RGB565)
		for y in self.lines_y:
			_, background = self.band(y)
			if all(abs(a - b) <= 8 for a, b in zip(background, selection)):
				return y
		return None

	def is_selected(self, item, is_prefix=False):
		y = self.selected_y()
		return y is not None and self.find(y, item, self.layout.regular, not is_prefix)

	def colors(self):
		return len(self.image.getcolors(maxcolors=1 << 16) or [])


class Emulator:
	def __init__(self, work_dir, name, fullflash, device, startup="EMERGENCY", sdcard=None, extra=()):
		self.work_dir = work_dir
		self.name = name
		self.socket_path = work_dir / f"{name}.sock"
		self.log_path = work_dir / f"{name}.log"
		self.shot_index = 0
		if self.socket_path.exists():
			self.socket_path.unlink()

		arguments = [
			str(EMULATOR), "--device", device, "--fullflash", str(fullflash), "--startup", startup, "--headless",
			"--qemu-monitor", f"unix:{self.socket_path},server,nowait",
		]
		if sdcard:
			arguments += ["--sdcard", str(sdcard)]
		arguments += list(extra) + os.environ.get("EMERGENCY_EMULATOR_ARGS", "").split()
		environment = dict(os.environ, TMPDIR="/tmp/codex")
		self.started = time.time()
		self.process = subprocess.Popen(arguments, stdout=open(self.log_path, "w"), stderr=subprocess.STDOUT,
			env=environment, cwd=REPO_DIR)
		self.monitor = self.connect()

	def connect(self):
		deadline = time.time() + DEFAULT_TIMEOUT
		while time.time() < deadline:
			if self.process.poll() is not None:
				raise TestFailure(f"emulator exited, see {self.log_path}")
			try:
				monitor = socket.socket(socket.AF_UNIX)
				monitor.connect(str(self.socket_path))
				monitor.settimeout(DEFAULT_TIMEOUT)
				self.monitor = monitor
				self.read_prompt()
				return monitor
			except (FileNotFoundError, ConnectionRefusedError):
				time.sleep(0.2)
		raise TestFailure("monitor did not appear")

	def read_prompt(self):
		data = b""
		while not data.endswith(b"(qemu) "):
			chunk = self.monitor.recv(65536)
			if not chunk:
				raise TestFailure("monitor closed")
			data += chunk
		return data.decode(errors="replace")

	def command(self, line):
		self.monitor.sendall((line + "\n").encode())
		return self.read_prompt()

	def key(self, name, hold_ms=200, pause=0.5):
		self.command(f"sendkey {name} {hold_ms}")
		time.sleep(hold_ms / 1000 + pause)

	def screen(self):
		path = self.work_dir / f"{self.name}.ppm"
		self.command(f"screendump {path}")
		return Screen(Image.open(path))

	def save_shot(self, label):
		path = self.work_dir / "shots" / f"{self.name}-{self.shot_index:02d}-{label}.png"
		path.parent.mkdir(exist_ok=True)
		self.screen().image.save(path)
		self.shot_index += 1
		return path

	def wait_for(self, predicate, description, timeout=DEFAULT_TIMEOUT):
		deadline = time.time() + timeout
		matched = 0
		while time.time() < deadline:
			screen = self.screen()
			matched = matched + 1 if predicate(screen) else 0
			if matched == 2:
				return screen
			time.sleep(0.4)
		path = self.save_shot("timeout")
		raise TestFailure(f"timeout waiting for {description}, see {path}")

	def wait_title(self, title, timeout=DEFAULT_TIMEOUT):
		return self.wait_for(lambda screen: screen.has_title(title), f"title {title!r}", timeout)

	def wait_text(self, text, timeout=DEFAULT_TIMEOUT):
		return self.wait_for(lambda screen: screen.contains(text), f"text {text!r}", timeout)

	def wait_screen(self, title, text, timeout=DEFAULT_TIMEOUT):
		return self.wait_for(lambda screen: screen.has_title(title) and screen.contains(text),
			f"{title!r} with {text!r}", timeout)

	def highlight(self, item, is_prefix=False):
		for _ in range(40):
			for _ in range(3):
				if self.screen().is_selected(item, is_prefix):
					return
				time.sleep(0.2)
			self.key("down", pause=0.2)
		path = self.save_shot("not-found")
		raise TestFailure(f"menu item {item!r} not found, see {path}")

	def select(self, item):
		self.highlight(item)
		self.key(KEY_SELECT)

	def toggle(self, item):
		self.highlight(item)
		self.key(KEY_OK)

	def read_memory(self, address, size):
		output = self.command(f"xp /{size}xb {address:#x}")
		values = re.findall(r"0x([0-9a-f]{2})", output.split("\n", 1)[1] if "\n" in output else output)
		return bytes(int(value, 16) for value in values[:size])

	def registers(self):
		return self.command("info registers")

	def log(self):
		return self.log_path.read_text(errors="replace")

	def stop(self):
		try:
			self.monitor.sendall(b"quit\n")
		except OSError:
			pass
		try:
			self.process.wait(timeout=10)
		except subprocess.TimeoutExpired:
			self.process.kill()
			self.process.wait()


def expected_esn(log):
	recovered = re.search(r"(?:Recovered|Using cached) ESN ([0-9A-F]{8})", log)
	if recovered:
		return recovered.group(1)
	otp = re.search(r"PMB887X_FLASH0_OTP0=([0-9A-F]{8})", log)
	if not otp:
		return "?"
	stored = bytes(a ^ b for a, b in zip(bytes.fromhex(otp.group(1)), ESN_OTP_KEY))
	return stored[::-1].hex().upper()


def run(command, **kwargs):
	return subprocess.run(command, check=True, capture_output=True, text=True, **kwargs)


def mtools_environment():
	return dict(os.environ, MTOOLS_SKIP_CHECK="1")


def make_card(path, size, fat_type, files, partition_type, recovery):
	if path.exists():
		path.unlink()
	with open(path, "wb") as card:
		card.truncate(size)
	subprocess.run(["sfdisk", "-q", str(path)], input=f",,{partition_type}\n", text=True, check=True)
	run(["mkfs.fat", "-F", str(fat_type), "--offset", "2048", str(path)])
	if recovery:
		run(["mmd", "-i", f"{path}@@1M", "::boot"], env=mtools_environment())
		run(["mcopy", "-i", f"{path}@@1M", str(recovery), "::boot/recovery.elf"], env=mtools_environment())
	for name, source in files.items():
		if "/" in name:
			subprocess.run(["mmd", "-D", "s", "-i", f"{path}@@1M", f"::{name.rsplit('/', 1)[0]}"],
				env=mtools_environment(), capture_output=True)
		run(["mcopy", "-i", f"{path}@@1M", str(source), f"::{name}"], env=mtools_environment())


def card_list(card, directory=""):
	output = run(["mdir", "-b", "-i", f"{card}@@1M", f"::{directory}"], env=mtools_environment()).stdout
	return [line.split("/")[-1] for line in output.splitlines() if line.strip()]


def card_read(card, name, output):
	if output.exists():
		output.unlink()
	run(["mcopy", "-i", f"{card}@@1M", f"::{name}", str(output)], env=mtools_environment())
	return output.read_bytes()


def card_fsck(card, work_dir):
	partition = work_dir / "partition.img"
	run(["dd", f"if={card}", f"of={partition}", "bs=1M", "skip=1", "status=none"])
	result = subprocess.run(["fsck.fat", "-n", str(partition)], capture_output=True, text=True)
	partition.unlink()
	expected_notes = ("Free cluster summary", "files,")
	return [line for line in result.stdout.splitlines()[1:] if not any(note in line for note in expected_notes)]


def apply_vkp(image, vkp):
	patched = bytearray(image)
	for line in vkp.read_text().splitlines():
		line = line.split(";")[0].strip()
		if not line or line.startswith("#"):
			continue
		address, data = line.split(":")
		offset = int(address, 16)
		parts = data.split()
		new = bytes.fromhex(parts[-1])
		old = bytes.fromhex(parts[0]) if len(parts) == 2 else b"\xFF" * len(new)
		if patched[offset:offset + len(old)] != old:
			raise TestFailure(f"VKP old data mismatch at {offset:#x}")
		patched[offset:offset + len(new)] = new
	return bytes(patched)


EXFAT_PARTITION_OFFSET = 1 << 20
EXFAT_METADATA_COPY = 64 << 20
EXFAT_ENTRY_SIZE = 32
EXFAT_FILE, EXFAT_STREAM, EXFAT_NAME, EXFAT_BITMAP = 0x85, 0xC0, 0xC1, 0x81
EXFAT_NO_FAT_CHAIN = 0x02
EXFAT_ALLOCATION_POSSIBLE = 0x01


def checksum16(data, skip=()):
	value = 0
	for index, byte in enumerate(data):
		if index in skip:
			continue
		value = (((value & 1) << 15) | (value >> 1)) + byte & 0xFFFF
	return value


class ExfatImage:
	def __init__(self, path):
		self.file = open(path, "r+b")
		boot = self.read(0, 512)
		assert boot[3:11] == b"EXFAT   "
		fields = struct.unpack_from("<IIIII", boot, 80)
		self.fat_offset, self.fat_length, self.heap_offset, self.cluster_count, self.root = fields
		self.cluster_size = 512 << boot[109]
		self.bitmap_cluster = None
		for offset in range(0, self.cluster_size, EXFAT_ENTRY_SIZE):
			entry = self.read_cluster(self.root)[offset:offset + EXFAT_ENTRY_SIZE]
			if entry[0] == EXFAT_BITMAP:
				self.bitmap_cluster = struct.unpack_from("<I", entry, 20)[0]
		self.bitmap = bytearray(self.read_cluster(self.bitmap_cluster))

	def read(self, offset, size):
		self.file.seek(EXFAT_PARTITION_OFFSET + offset)
		return self.file.read(size)

	def write(self, offset, data):
		self.file.seek(EXFAT_PARTITION_OFFSET + offset)
		self.file.write(data)

	def cluster_offset(self, cluster):
		return self.heap_offset * 512 + (cluster - 2) * self.cluster_size

	def read_cluster(self, cluster):
		return self.read(self.cluster_offset(cluster), self.cluster_size)

	def allocate(self, count):
		run = 0
		for cluster in range(2, self.cluster_count + 2):
			bit = cluster - 2
			run = run + 1 if not self.bitmap[bit // 8] & (1 << bit % 8) else 0
			if run == count:
				first = cluster - count + 1
				for used in range(first, first + count):
					self.bitmap[(used - 2) // 8] |= 1 << (used - 2) % 8
				self.write(self.cluster_offset(self.bitmap_cluster), bytes(self.bitmap))
				return first
		raise RuntimeError("card is full")

	def add_entry_set(self, directory, name, attributes, first_cluster, size):
		name_entries = (len(name) + 14) // 15
		entries = bytearray(EXFAT_ENTRY_SIZE * (2 + name_entries))
		entries[0] = EXFAT_FILE
		entries[1] = 1 + name_entries
		struct.pack_into("<H", entries, 4, attributes)
		hash_value = 0
		for character in name.upper().encode("utf-16-le"):
			hash_value = (((hash_value & 1) << 15) | (hash_value >> 1)) + character & 0xFFFF
		struct.pack_into("<BBxBHxxQxxxxIQ", entries, EXFAT_ENTRY_SIZE, EXFAT_STREAM, EXFAT_ALLOCATION_POSSIBLE | EXFAT_NO_FAT_CHAIN,
			len(name), hash_value, size, first_cluster, size)
		encoded = name.encode("utf-16-le")
		for index in range(name_entries):
			offset = EXFAT_ENTRY_SIZE * (2 + index)
			entries[offset] = EXFAT_NAME
			chunk = encoded[index * 30:(index + 1) * 30]
			entries[offset + 2:offset + 2 + len(chunk)] = chunk
		struct.pack_into("<H", entries, 2, checksum16(entries, skip=(2, 3)))

		data = bytearray(self.read_cluster(directory))
		need = len(entries) // EXFAT_ENTRY_SIZE
		run = 0
		for slot in range(len(data) // EXFAT_ENTRY_SIZE):
			run = run + 1 if not data[slot * EXFAT_ENTRY_SIZE] & 0x80 else 0
			if run == need:
				start = (slot - need + 1) * EXFAT_ENTRY_SIZE
				data[start:start + len(entries)] = entries
				self.write(self.cluster_offset(directory), bytes(data))
				return
		raise RuntimeError("directory is full")

	def add_file(self, directory, name, content):
		clusters = max(1, (len(content) + self.cluster_size - 1) // self.cluster_size)
		first = self.allocate(clusters)
		self.write(self.cluster_offset(first), content)
		self.add_entry_set(directory, name, 0x20, first if content else 0, len(content))

	def add_directory(self, directory, name):
		cluster = self.allocate(1)
		self.write(self.cluster_offset(cluster), bytes(self.cluster_size))
		self.add_entry_set(directory, name, 0x10, cluster, self.cluster_size)
		return cluster

	def close(self):
		self.file.close()


def make_exfat_card(path, size, files, recovery=None, cluster_size=None):
	with open(path, "wb") as card:
		card.truncate(size)
	subprocess.run(["sfdisk", "-q", str(path)], input=",,7\n", text=True, check=True)
	partition = str(path) + ".partition"
	with open(partition, "wb") as image:
		image.truncate(size - EXFAT_PARTITION_OFFSET)
	command = ["mkfs.exfat", "-q"] + (["-c", str(cluster_size)] if cluster_size else []) + [partition]
	subprocess.run(command, check=True, capture_output=True)
	with open(partition, "rb") as source, open(path, "r+b") as card:
		card.seek(EXFAT_PARTITION_OFFSET)
		card.write(source.read(min(size - EXFAT_PARTITION_OFFSET, EXFAT_METADATA_COPY)))
	os.unlink(partition)

	image = ExfatImage(path)
	if recovery:
		boot = image.add_directory(image.root, "boot")
		image.add_file(boot, "recovery.elf", open(recovery, "rb").read())
	for name, source in files.items():
		image.add_file(image.root, name, open(source, "rb").read())
	image.close()


def copy_partition(card, partition):
	with open(card, "rb") as source, open(partition, "wb") as target:
		size = os.fstat(source.fileno()).st_size - EXFAT_PARTITION_OFFSET
		target.truncate(size)
		position = EXFAT_PARTITION_OFFSET
		while True:
			try:
				start = os.lseek(source.fileno(), position, os.SEEK_DATA)
			except OSError:
				break
			end = os.lseek(source.fileno(), start, os.SEEK_HOLE)
			source.seek(start)
			target.seek(start - EXFAT_PARTITION_OFFSET)
			while start < end:
				chunk = source.read(min(end - start, 16 << 20))
				target.write(chunk)
				start += len(chunk)
			position = end


def exfat_dump(card, work_dir, *arguments):
	partition = work_dir / "exfat-partition.img"
	copy_partition(card, partition)
	result = subprocess.run(["dump.exfat", *arguments, str(partition)], capture_output=True, text=True)
	partition.unlink()
	return result.stdout


def exfat_list(card, work_dir, directory="/"):
	names = []
	for line in exfat_dump(card, work_dir, "-s", directory).splitlines():
		if "File Directory Entry" in line:
			names.append("")
		elif "FileName:" in line and names:
			names[-1] += bytes.fromhex(line.split()[-1]).decode("utf-16-le").rstrip("\0")
	return [name for name in names if name]


def exfat_read(card, work_dir, name):
	dump = exfat_dump(card, work_dir, "-c", "-d", f"/{name}")
	size = int(re.search(r"DataLength:\s+(\d+)", dump).group(1))
	ranges = re.search(r"Cluster chain:\s+(.*)", dump).group(1)
	image = ExfatImage(card)
	data = bytearray()
	for start, count in re.findall(r"(\d+):(\d+)", ranges):
		for cluster in range(int(start), int(start) + int(count)):
			data += image.read_cluster(cluster)
	image.close()
	return bytes(data[:size])


def exfat_fsck(card, work_dir):
	partition = work_dir / "exfat-fsck.img"
	copy_partition(card, partition)
	result = subprocess.run(["fsck.exfat", "-n", str(partition)], capture_output=True, text=True)
	partition.unlink()
	return [line for line in result.stdout.splitlines() + result.stderr.splitlines()
		if "exfatprogs version" not in line and "clean" not in line]


class Suite:
	def __init__(self):
		self.results = []

	def check(self, condition, message):
		if not condition:
			raise TestFailure(message)

	def run_case(self, name, function):
		started = time.time()
		print(f"--- {name}", flush=True)
		try:
			function()
			self.results.append((name, True, ""))
			print(f"PASS {name} ({time.time() - started:.0f} s)", flush=True)
		except Exception as error:
			self.results.append((name, False, str(error)))
			print(f"FAIL {name}: {error}", flush=True)

	def summary(self):
		failed = [result for result in self.results if not result[1]]
		print(f"\n{len(self.results) - len(failed)} passed, {len(failed)} failed")
		for name, _, message in failed:
			print(f"  {name}: {message.splitlines()[0]}")
		return not failed


def make_test_patch(original):
	firmware_start = 0x500000
	erased = next(offset for offset in range(0x600000, 0x2000000, 0x1000) if original[offset:offset + 16] == b"\xFF" * 16)
	block_end = 0x520000
	string_new = b"TESTSTR1"
	lines = ["; recovery VKP test patch"]
	writes = []

	def record(address, old, new, text_new=None, undo=True):
		lines.append(f"{address:08X}: {old.hex().upper()} {text_new or new.hex().upper()}")
		writes.append((address, new, old, undo))

	record(firmware_start, original[firmware_start:firmware_start + 4], b"\x11\x22\x33\x44")
	overlap = bytes(range(0xA0, 0xA8))
	record(firmware_start + 0x10, original[firmware_start + 0x10:firmware_start + 0x18], overlap)
	record(firmware_start + 0x14, overlap[4:8], b"\x55\x66\x77\x88")
	record(block_end - 4, original[block_end - 4:block_end + 4], b"\xC0\xC1\xC2\xC3\xC4\xC5\xC6\xC7")
	record(firmware_start + 0x100, original[firmware_start + 0x100:firmware_start + 0x108], string_new,
		text_new='"TESTSTR1"')
	lines.append(f"+{firmware_start:08X}")
	number_address = 0x200
	number_new = (0x12345678).to_bytes(4, "little") + (300).to_bytes(2, "little")
	lines.append(f"{number_address:08X}: {original[firmware_start + number_address:firmware_start + number_address + 6].hex()} "
		"0x12345678,0i00300")
	writes.append((firmware_start + number_address, number_new, original[firmware_start + number_address:
		firmware_start + number_address + 6], True))
	lines.append("+0")
	lines.append("#pragma disable undo")
	record(firmware_start + 0x300, original[firmware_start + 0x300:firmware_start + 0x302], b"\xDE\xAD", undo=False)
	lines.append("#pragma enable undo")
	lines.append("#pragma enable old_equal_ff")
	lines.append(f"{erased:08X}: 0102030405060708 /* erased flash */")
	writes.append((erased, bytes(range(1, 9)), b"\xFF" * 8, True))
	lines.append("#pragma disable old_equal_ff")
	return "\r\n".join(lines) + "\r\n", writes


def prepare_images(work_dir):
	images = work_dir / "images"
	images.mkdir(exist_ok=True)
	for model in DEVICES:
		run([sys.executable, "-I", str(PATCH_TOOL), str(FULLFLASH_DIR / f"{model}.bin"), str(STUB),
			str(images / f"{model}-emergency.bin")])

	original = bytearray((FULLFLASH_DIR / "EL71.bin").read_bytes())
	no_firmware = bytearray((images / "EL71-emergency.bin").read_bytes())
	no_firmware[0x8003C:0x80040] = b"\xFF\xFF\xFF\xFF"
	(images / "EL71-no-firmware.bin").write_bytes(no_firmware)

	modified = bytearray(original)
	for offset in (0x2000000, 0x2041234, 0x3A00010):
		modified[offset:offset + len(MARKER)] = MARKER
	(images / "EL71_test_image.bin").write_bytes(modified)
	(images / "el71.bin").write_bytes(original)

	layout = bytearray(original)
	layout[0x2880000 - 32:0x2880000] = b"\xFF" * 32
	(images / "LAYOUT.BIN").write_bytes(layout)
	(images / "ZERO5M.BIN").write_bytes(bytes(0x500000))
	region = bytearray(original[0x3A00000:0x3F00000])
	region[0x100:0x110] = b"REGION-WRITE-OK!"
	(images / "region.bin").write_bytes(region)
	(images / "SHORT.BIN").write_bytes(bytes(0x1000))
	broken = bytearray(RECOVERY.read_bytes())
	broken[0x18:0x1C] = b"\xFF\xFF\xFF\x7F"
	(images / "broken-recovery.elf").write_bytes(broken)
	patch_text, _ = make_test_patch(original)
	(images / "test.vkp").write_text(patch_text)
	return images


def main():
	parser = argparse.ArgumentParser(description="Emergency recovery emulator tests")
	parser.add_argument("--work-dir", default="/tmp/codex/emergency-test")
	parser.add_argument("cases", nargs="*")
	args = parser.parse_args()

	work_dir = Path(args.work_dir)
	work_dir.mkdir(parents=True, exist_ok=True)
	shutil.rmtree(work_dir / "shots", ignore_errors=True)
	images = prepare_images(work_dir)
	suite = Suite()

	def firmware(model):
		return images / f"{model}-emergency.bin"

	def card(name, files, size=512 << 20, fat_type=32, partition_type="c", recovery=RECOVERY):
		path = work_dir / f"{name}.img"
		make_card(path, size, fat_type, files, partition_type, recovery)
		return path

	def exfat_card(name, files, size, cluster_size=None):
		path = work_dir / f"{name}.img"
		if path.exists():
			path.unlink()
		make_exfat_card(path, size, files, RECOVERY, cluster_size)
		return path

	def backup_regions(emulator, regions, timeout=600):
		boot_menu(emulator)
		emulator.select("Backup to SD card")
		emulator.wait_title("Backup to SD card", timeout=40)
		for region in regions:
			emulator.toggle(region)
		emulator.key(KEY_SELECT)
		screen = emulator.wait_screen("Backup", f"{regions[-1]} saved", timeout)
		emulator.save_shot("saved")
		for region in regions:
			suite.check(screen.contains(f"{region} saved (MD5 OK)"), f"{region} backup was not verified")

	def check_backups(model, regions, names, read):
		original = (FULLFLASH_DIR / f"{model}.bin").read_bytes()
		expected = {"EELITE": original[0x40000:0x80000], "FFS_1": original[0x3A00000:0x3F00000]}
		for region in regions:
			content = expected[region]
			pattern = re.compile(rf"{model}_{region}_{BACKUP_IMEI[model]}_\d{{8}}_\d{{6}}\.bin")
			matches = [name for name in names if pattern.fullmatch(name)]
			suite.check(len(matches) == 1, f"{region} backup name in {names}")
			suite.check(read(matches[0]) == content, f"{region} backup content")

	def boot_menu(emulator):
		screen = emulator.wait_title("Emergency Recovery", timeout=40)
		time.sleep(max(0, emulator.started + STARTUP_KEYS_RELEASE_S - time.time()))
		return screen

	def open_apply(emulator):
		boot_menu(emulator)
		emulator.select("Restore from SD card")
		return emulator.wait_title("/", timeout=40)

	def open_full_image(emulator, name, choice):
		open_apply(emulator)
		emulator.select(name)
		screen = emulator.wait_for(lambda s: s.has_title(name) and s.has_softkey("Continue"), "image check", 60)
		emulator.save_shot("check")
		emulator.key(KEY_SELECT)
		emulator.wait_title("What to write", timeout=60)
		emulator.save_shot("what")
		emulator.select(choice)
		return screen

	def confirm_write(emulator, title):
		emulator.wait_screen(title, "Do not remove the battery", 60)
		emulator.key(KEY_SELECT)

	def wait_apply_result(emulator, timeout=600):
		return emulator.wait_for(lambda s: s.has_title("Restore") and s.contains("Done.") or
			s.has_title("Cancelled") or s.has_title("Writing failed") or s.has_title("Verification failed"), "apply result", timeout)

	def check_firmware_started(emulator, delay=30):
		time.sleep(delay)
		screen = emulator.screen()
		emulator.save_shot("firmware")
		suite.check(not screen.has_title("Emergency Recovery"), "recovery is running")
		suite.check(screen.colors() > 16, "firmware did not draw the idle screen")

	def case_normal_boot(model):
		def case():
			emulator = Emulator(work_dir, f"normal-boot-{model}", firmware(model), DEVICES[model], startup="ONLINE")
			try:
				check_firmware_started(emulator)
				suite.check(emulator.read_memory(HOOK_ADDRESS, 4) != HOOK_ORIGINAL, "hook is not installed")
			finally:
				emulator.stop()
		return case

	def case_info(model, lines, extra=(), name=None):
		def case():
			label = name or f"info-{model}"
			emulator = Emulator(work_dir, label, firmware(model), DEVICES[model], sdcard=card(label, {}), extra=extra)
			try:
				screen = boot_menu(emulator)
				emulator.save_shot("menu")
				today = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d")
				suite.check(screen.has_status(model) and screen.has_status(today), "status bar")
				for softkey in ("Select", "OK", "Back"):
					suite.check(screen.has_softkey(softkey), f"softkey {softkey!r}")
				for item in ("Reboot system now", "Restore from SD card", "Backup to SD card", "Phone info", "Power off"):
					suite.check(screen.contains(item), f"menu item {item!r} missing")

				emulator.select("Phone info")
				screen = emulator.wait_title("Phone info", timeout=60)
				emulator.save_shot("info")
				esn = expected_esn(emulator.log())
				expected = list(lines) + [f"ESN-{esn}"]
				seen = set()
				for _ in range(8):
					for line in expected:
						label, value = line.split("-", 1)
						if (not value or screen.contains(value)) and screen.contains(label):
							seen.add(line)
					emulator.key("down", pause=0.2)
					emulator.key("down", pause=0.2)
					emulator.key("down", pause=0.2)
					screen = emulator.screen()
				emulator.save_shot("info-end")
				for line in expected:
					suite.check(line in seen, f"info line {line!r}")
				emulator.key(KEY_OK)
				emulator.wait_title("Emergency Recovery")
			finally:
				emulator.stop()
		return case

	def info_lines(model, hwid, panel, family, imei, skey=""):
		return [f"Board-{model} (HWID {hwid})", f"LCD-{panel}", f"PMIC-family {family}", "Flash-CS0, 0020:8819,",
			f"Model-{model}", f"IMEI-{imei}", f"SKEY-{skey}", "HASH-", "BKEY-", "Boot-bootcore 3.0,"]

	def case_loader_fallback(name, sdcard_files, recovery):
		def case():
			sd = card(name, sdcard_files, recovery=recovery) if sdcard_files is not None else None
			emulator = Emulator(work_dir, name, firmware("EL71"), DEVICES["EL71"], sdcard=sd)
			try:
				check_firmware_started(emulator)
			finally:
				emulator.stop()
		return case

	def case_no_firmware_no_card():
		emulator = Emulator(work_dir, "no-firmware-no-card", images / "EL71-no-firmware.bin", DEVICES["EL71"],
			startup="ONLINE")
		try:
			time.sleep(10)
			pc = int(re.search(r"R15=([0-9a-f]{8})", emulator.registers()).group(1), 16)
			suite.check(0x00080000 <= pc < 0x00098000, f"bootcore service mode is not running (PC {pc:08X})")
		finally:
			emulator.stop()

	def case_listing(name, size, fat_type, partition_type):
		def case():
			sd = card(name, {"EL71_test_image.bin": images / "EL71_test_image.bin", "el71.bin": images / "el71.bin",
				"notes.txt": images / "SHORT.BIN"}, size, fat_type, partition_type)
			emulator = Emulator(work_dir, name, firmware("EL71"), DEVICES["EL71"], sdcard=sd)
			try:
				screen = open_apply(emulator)
				emulator.save_shot("list")
				suite.check(screen.contains("EL71_test_image.bin"), "long file name")
				suite.check(screen.contains("el71.bin"), "lower-case 8.3 name")
				suite.check(not screen.contains("notes.txt"), "non-.bin file listed")
			finally:
				emulator.stop()
		return case

	def case_keep_bootcore():
		sd = card("keep", {"EL71_test_image.bin": images / "EL71_test_image.bin"})
		emulator = Emulator(work_dir, "keep-bootcore", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			screen = open_full_image(emulator, "EL71_test_image.bin", "All except bootcore")
			suite.check(not screen.contains("WARNING"), "unexpected warning")
			confirm_write(emulator, "EL71_test_image.bin")
			emulator.wait_for(lambda s: s.has_title("Restore") and s.contains("KB/s"), "progress", 30)
			emulator.save_shot("progress")
			screen = wait_apply_result(emulator)
			emulator.save_shot("done")
			suite.check(screen.contains("MD5 verified."), "flash MD5 was not verified")
			for offset in (0x2000000, 0x2041234, 0x3A00010):
				suite.check(emulator.read_memory(FLASH_BASE + offset, 16) == MARKER, f"marker at {offset:#x}")
			suite.check(emulator.read_memory(HOOK_ADDRESS, 4) != HOOK_ORIGINAL, "bootcore changed")
		finally:
			emulator.stop()

	def case_everything():
		sd = card("everything", {"el71.bin": images / "el71.bin"}, 256 << 20, 16, "6")
		emulator = Emulator(work_dir, "everything", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_full_image(emulator, "el71.bin", "Everything")
			confirm_write(emulator, "el71.bin")
			screen = wait_apply_result(emulator)
			suite.check(screen.contains("MD5 verified."), "flash MD5 was not verified")
			suite.check(emulator.read_memory(HOOK_ADDRESS, 4) == HOOK_ORIGINAL, "bootcore was not written")
			suite.check(emulator.read_memory(STUB_ADDRESS, 8) == b"\xFF" * 8, "stub area was not erased")
		finally:
			emulator.stop()

	def case_cancel_apply():
		sd = card("cancel-apply", {"EL71_test_image.bin": images / "EL71_test_image.bin"})
		emulator = Emulator(work_dir, "cancel-apply", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_full_image(emulator, "EL71_test_image.bin", "All except bootcore")
			confirm_write(emulator, "EL71_test_image.bin")
			emulator.wait_for(lambda s: s.contains("KB/s"), "progress", 30)
			time.sleep(3)
			emulator.key(KEY_BACK)
			screen = wait_apply_result(emulator, timeout=60)
			emulator.save_shot("cancelled")
			suite.check(screen.has_title("Cancelled") and screen.contains("Stopped before"), "apply was not cancelled")
			suite.check(emulator.read_memory(FLASH_BASE + 0x3A00010, 16) != MARKER, "writing went on to the end")
		finally:
			emulator.stop()

	def case_cancel_restore_verification():
		name = "cancel-restore-verification"
		sd = card(name, {"EL71_test_image.bin": images / "EL71_test_image.bin"})
		emulator = Emulator(work_dir, name, firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_full_image(emulator, "EL71_test_image.bin", "All except bootcore")
			confirm_write(emulator, "EL71_test_image.bin")
			emulator.wait_title("Verify", timeout=300)
			emulator.key(KEY_BACK)
			emulator.wait_screen("Cancelled", "Writing finished.", 30)
			suite.check(emulator.read_memory(FLASH_BASE + 0x3A00010, len(MARKER)) == MARKER, "restore incomplete")
		finally:
			emulator.stop()

	def case_one_region():
		sd = card("region", {"EL71_test_image.bin": images / "EL71_test_image.bin"})
		emulator = Emulator(work_dir, "one-region", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_full_image(emulator, "EL71_test_image.bin", "FFS_1")
			confirm_write(emulator, "EL71_test_image.bin")
			screen = wait_apply_result(emulator)
			suite.check(screen.contains("MD5 verified."), "flash MD5 was not verified")
			suite.check(emulator.read_memory(FLASH_BASE + 0x3A00010, 16) == MARKER, "FFS_1 marker missing")
			suite.check(emulator.read_memory(FLASH_BASE + 0x2000000, 16) != MARKER, "FIRMWARE was written")
			suite.check(emulator.read_memory(FLASH_BASE + 0x2041234, 16) != MARKER, "FFS_2 was written")
		finally:
			emulator.stop()

	def case_layout_and_region_files():
		region_name = "EL71_FFS_1_20260101_000000.bin"
		sd = card("layout", {"LAYOUT.BIN": images / "LAYOUT.BIN", "ZERO5M.BIN": images / "ZERO5M.BIN",
			f"backup/{region_name}": images / "region.bin", "SHORT.BIN": images / "SHORT.BIN"})
		emulator = Emulator(work_dir, "layout", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_full_image(emulator, "LAYOUT.BIN", "FFS_0")
			screen = emulator.wait_title("Cannot write region", timeout=60)
			emulator.save_shot("refused")
			suite.check(screen.contains("A2840000") and screen.contains("A2880000"), "layout details")
			emulator.key(KEY_OK)

			emulator.wait_title("Emergency Recovery")
			emulator.select("Restore from SD card")
			emulator.wait_title("/", timeout=40)
			emulator.select("LAYOUT.BIN")
			emulator.wait_for(lambda s: s.has_title("LAYOUT.BIN") and s.has_softkey("Continue"), "check", 60)
			emulator.key(KEY_SELECT)
			emulator.wait_title("What to write", timeout=60)
			emulator.select("All except bootcore")
			emulator.wait_title("Layout differs", timeout=60)
			emulator.save_shot("layout-differs")
			emulator.key(KEY_BACK)

			for name in ("ZERO5M.BIN", "SHORT.BIN"):
				emulator.wait_title("Emergency Recovery")
				emulator.select("Restore from SD card")
				emulator.wait_title("/", timeout=40)
				emulator.select(name)
				emulator.wait_screen("Unknown image", "No region matches", 40)
				emulator.save_shot(name.lower())
				emulator.key(KEY_OK)

			emulator.wait_title("Emergency Recovery")
			emulator.select("Restore from SD card")
			emulator.wait_title("/", timeout=40)
			emulator.select("backup/")
			emulator.wait_title("/backup", timeout=40)
			emulator.highlight("EL71_FFS_1_", is_prefix=True)
			emulator.key(KEY_SELECT)
			screen = emulator.wait_text("Region file for FFS_1", timeout=40)
			emulator.save_shot("region-file")
			suite.check(screen.contains("A3A00000"), "region target")
			emulator.key(KEY_SELECT)
			emulator.wait_text("Do not remove the battery", 60)
			emulator.key(KEY_SELECT)
			screen = wait_apply_result(emulator)
			suite.check(screen.contains("Done."), "region file flashing failed")
			suite.check(emulator.read_memory(FLASH_BASE + 0x3A00100, 16) == b"REGION-WRITE-OK!", "region data")
		finally:
			emulator.stop()

	def case_backup(model):
		def case():
			sd = card(f"backup-{model}", {})
			emulator = Emulator(work_dir, f"backup-{model}", firmware(model), DEVICES[model], sdcard=sd)
			try:
				boot_menu(emulator)
				emulator.select("Backup to SD card")
				emulator.wait_title("Backup to SD card", timeout=40)
				for region in ("FULLFLASH", "EELITE", "FFS_1"):
					emulator.toggle(region)
				emulator.save_shot("checklist")
				emulator.key(KEY_SELECT)
				emulator.wait_for(lambda s: s.contains("KB/s"), "progress", 30)
				emulator.save_shot("progress")
				screen = emulator.wait_screen("Backup", "FFS_1 saved", 900)
				emulator.save_shot("saved")
				for region in ("FULLFLASH", "EELITE"):
					suite.check(screen.contains(f"{region} saved (MD5 OK)"), f"{region} backup was not verified")
			finally:
				emulator.stop()

			original = (FULLFLASH_DIR / f"{model}.bin").read_bytes()
			patched = firmware(model).read_bytes()
			names = card_list(sd, BACKUP_DIR)
			pattern = re.compile(rf"{model}_(EELITE|FFS_1|FULLFLASH)_{BACKUP_IMEI[model]}_\d{{8}}_\d{{6}}\.bin")
			files = {pattern.fullmatch(name).group(1): name for name in names if pattern.fullmatch(name)}
			suite.check(set(files) == {"EELITE", "FFS_1", "FULLFLASH"}, f"backup names {names}")
			full = card_read(sd, f"{BACKUP_DIR}/{files['FULLFLASH']}", work_dir / "FULL.bin")
			suite.check(full == patched, "FULL content")
			suite.check(card_read(sd, f"{BACKUP_DIR}/{files['EELITE']}", work_dir / "EELITE.bin") == original[0x40000:0x80000],
				"EELITE content")
			ffs_1 = card_read(sd, f"{BACKUP_DIR}/{files['FFS_1']}", work_dir / "FFS_1.bin")
			suite.check(len(ffs_1) > 0 and ffs_1 in full, "FFS_1 content")
			problems = card_fsck(sd, work_dir)
			suite.check(not problems, f"fsck: {problems}")
		return case

	def case_backup_md5_mismatch():
		sd = card("backup-md5-mismatch", {}, 128 << 20, 16, "6")
		signature = STUB.read_bytes()[:64]
		emulator = Emulator(work_dir, "backup-md5-mismatch", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			boot_menu(emulator)
			emulator.select("Backup to SD card")
			emulator.wait_title("Backup to SD card", timeout=40)
			emulator.toggle("FULLFLASH")
			with sd.open("r+b") as card_file, mmap.mmap(card_file.fileno(), 0) as sectors:
				suite.check(sectors.find(signature) < 0, "stub bytes already present on the empty card")
				emulator.key(KEY_SELECT)
				deadline = time.monotonic() + 30
				while (offset := sectors.find(signature)) < 0:
					if time.monotonic() >= deadline:
						raise TestFailure("bootcore data did not reach the card")
					time.sleep(0.1)
				sectors[offset] ^= 1
			screen = emulator.wait_screen("Backup", "Backup MD5 mismatch.", 300)
			suite.check(not screen.contains("FULLFLASH saved"), "corrupted backup reported as saved")
		finally:
			emulator.stop()
		suite.check(not card_list(sd, BACKUP_DIR), "corrupted backup left on the card")

	def case_cancel_backup():
		sd = card("cancel-backup", {})
		emulator = Emulator(work_dir, "cancel-backup", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			boot_menu(emulator)
			emulator.select("Backup to SD card")
			emulator.wait_title("Backup to SD card", timeout=40)
			emulator.toggle("FULLFLASH")
			emulator.key(KEY_SELECT)
			emulator.wait_for(lambda s: s.contains("KB/s"), "progress", 30)
			time.sleep(3)
			emulator.key(KEY_BACK)
			emulator.wait_screen("Backup", "Cancelled", 60)
			emulator.save_shot("cancelled")
		finally:
			emulator.stop()
		suite.check(not [name for name in card_list(sd, BACKUP_DIR) if name.endswith(".bin")], "partial file left")
		problems = card_fsck(sd, work_dir)
		suite.check(not problems, f"fsck: {problems}")

	def case_reboot():
		emulator = Emulator(work_dir, "reboot", firmware("EL71"), DEVICES["EL71"], sdcard=card("reboot", {}))
		try:
			boot_menu(emulator)
			emulator.select("Reboot system now")
			check_firmware_started(emulator)
		finally:
			emulator.stop()

	def case_e71_warning():
		sd = card("e71", {"EL71_test_image.bin": images / "EL71_test_image.bin"})
		emulator = Emulator(work_dir, "e71-warning", firmware("E71"), DEVICES["E71"], sdcard=sd)
		try:
			open_apply(emulator)
			emulator.select("EL71_test_image.bin")
			screen = emulator.wait_title("EL71_test_image.bin", timeout=60)
			emulator.save_shot("warnings")
			suite.check(screen.contains("WARNING: other phone model!"), "model warning")
			suite.check(screen.contains("WARNING: other phone's IMEI!"), "IMEI warning")
			emulator.key(KEY_BACK)
			emulator.wait_title("Emergency Recovery")
		finally:
			emulator.stop()

	def case_sdhc():
		sd = card("sdhc", {"el71.bin": images / "el71.bin"}, 4 << 30)
		emulator = Emulator(work_dir, "sdhc", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			screen = open_apply(emulator)
			emulator.save_shot("list")
			suite.check(screen.contains("el71.bin"), "file on SDHC card")
			emulator.select("el71.bin")
			screen = emulator.wait_title("el71.bin", timeout=60)
			suite.check(screen.contains("358941005120442"), "image read from SDHC card")
		finally:
			emulator.stop()

	def case_sdxc_exfat():
		sd = exfat_card("sdxc-exfat", {"EL71_test_image.bin": images / "EL71_test_image.bin"}, 64 << 30)
		emulator = Emulator(work_dir, "sdxc-exfat", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			screen = open_apply(emulator)
			emulator.save_shot("list")
			suite.check(screen.contains("EL71_test_image.bin"), "file on the exFAT card")
			emulator.select("EL71_test_image.bin")
			emulator.wait_for(lambda s: s.has_title("EL71_test_image.bin") and s.has_softkey("Continue"), "check", 60)
			emulator.key(KEY_SELECT)
			emulator.wait_title("What to write", timeout=60)
			emulator.select("FFS_1")
			confirm_write(emulator, "EL71_test_image.bin")
			screen = wait_apply_result(emulator)
			suite.check(screen.contains("Done."), "flashing from exFAT failed")
			suite.check(emulator.read_memory(FLASH_BASE + 0x3A00010, 16) == MARKER, "FFS_1 marker missing")
			emulator.key(KEY_OK)
			emulator.wait_title("Emergency Recovery")
			emulator.started = 0
			backup_regions(emulator, ["EELITE"])
		finally:
			emulator.stop()
		names = exfat_list(sd, work_dir, f"/{BACKUP_DIR}")
		check_backups("EL71", ["EELITE"], names, lambda name: exfat_read(sd, work_dir, f"{BACKUP_DIR}/{name}"))

	def case_exfat_small_cluster():
		sd = exfat_card("exfat-small", {}, 256 << 20, 4096)
		emulator = Emulator(work_dir, "exfat-small", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			backup_regions(emulator, ["EELITE", "FFS_1"])
		finally:
			emulator.stop()
		names = exfat_list(sd, work_dir, f"/{BACKUP_DIR}")
		check_backups("EL71", ["EELITE", "FFS_1"], names,
			lambda name: exfat_read(sd, work_dir, f"{BACKUP_DIR}/{name}"))
		problems = exfat_fsck(sd, work_dir)
		suite.check(not problems, f"fsck: {problems}")

	def case_mmc():
		sd = card("mmc", {"el71.bin": images / "el71.bin"})
		emulator = Emulator(work_dir, "mmc", firmware("EL71"), DEVICES["EL71"], sdcard=sd,
			extra=("--sdcard-type", "mmc"))
		try:
			screen = open_apply(emulator)
			emulator.save_shot("list")
			suite.check(screen.contains("el71.bin"), "file on the MMC card")
			emulator.key(KEY_BACK)
			emulator.wait_title("Emergency Recovery")
			backup_regions(emulator, ["EELITE"])
		finally:
			emulator.stop()
		check_backups("EL71", ["EELITE"], card_list(sd, BACKUP_DIR),
			lambda name: card_read(sd, f"{BACKUP_DIR}/{name}", work_dir / name))
		problems = card_fsck(sd, work_dir)
		suite.check(not problems, f"fsck: {problems}")

	def open_patch(emulator, path):
		boot_menu(emulator)
		emulator.select("Apply patch (VKP)")
		emulator.wait_title("/", timeout=40)
		folder = ""
		for part in path.split("/")[:-1]:
			emulator.select(f"{part}/")
			folder += f"/{part}"
			emulator.wait_title(folder, timeout=40)
		emulator.select(path.split("/")[-1])
		return emulator.wait_for(lambda s: s.contains("The patch"), "patch screen", 60)

	def case_vkp_progress():
		original = firmware("EL71").read_bytes()
		patch = images / "sparse.vkp"
		lines = []
		for block in range(16):
			for offset in (0, 8):
				address = 0x1000000 + block * 0x80000 + offset
				old = original[address]
				lines.append(f"{address:08X}: {old:02X} {old ^ 0xFF:02X}")
		patch.write_text("\n".join(lines))
		sd = card("vkp-progress", {patch.name: patch})
		emulator = Emulator(work_dir, "vkp-progress", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			open_patch(emulator, patch.name)
			emulator.key(KEY_SELECT)
			emulator.wait_text("Do not remove the battery")
			emulator.key(KEY_SELECT)
			emulator.wait_screen("Apply patch", "/4.0 MB")
			emulator.save_shot("progress")
			emulator.wait_screen("Apply patch", "MD5 verified.", 120)
		finally:
			emulator.stop()

	def case_vkp_apply_revert():
		original = (FULLFLASH_DIR / "EL71.bin").read_bytes()
		_, writes = make_test_patch(original)
		sd = card("vkp", {"patches/test.vkp": images / "test.vkp"})
		emulator = Emulator(work_dir, "vkp-apply-revert", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			boot_menu(emulator)
			emulator.select("Apply patch (VKP)")
			emulator.wait_title("/", timeout=40)
			emulator.select("patches/")
			emulator.wait_title("/patches", timeout=40)
			emulator.save_shot("browser")
			emulator.key(KEY_BACK)
			emulator.wait_title("/", timeout=40)
			emulator.key(KEY_BACK)
			emulator.wait_title("Emergency Recovery", timeout=40)
			screen = open_patch(emulator, "patches/test.vkp")
			emulator.save_shot("patch")
			suite.check(screen.contains("can be applied") and screen.has_softkey("Apply") and screen.contains("8, 48 bytes"),
				"patch summary")
			emulator.key(KEY_SELECT)
			emulator.wait_text("Do not remove the battery", 30)
			emulator.key(KEY_SELECT)
			emulator.wait_screen("Apply patch", "MD5 verified.", 120)
			emulator.save_shot("applied")
			applied = bytearray(original)
			for address, new, _, _ in writes:
				applied[address:address + len(new)] = new
			for address, new, _, _ in writes:
				expected = bytes(applied[address:address + len(new)])
				suite.check(emulator.read_memory(FLASH_BASE + address, len(new)) == expected, f"applied at {address:#x}")

			emulator.key(KEY_OK)
			screen = open_patch(emulator, "patches/test.vkp")
			suite.check(screen.contains("is applied") and screen.has_softkey("Revert"), "applied state")
			emulator.key(KEY_SELECT)
			emulator.wait_text("Do not remove the battery", 30)
			emulator.key(KEY_SELECT)
			emulator.wait_screen("Revert patch", "MD5 verified.", 120)
			emulator.save_shot("reverted")
			reverted = bytearray(applied)
			for address, new, old, undo in reversed(writes):
				if undo:
					reverted[address:address + len(new)] = old[:len(new)]
			for address, new, _, _ in writes:
				expected = bytes(reverted[address:address + len(new)])
				suite.check(emulator.read_memory(FLASH_BASE + address, len(new)) == expected, f"reverted at {address:#x}")
		finally:
			emulator.stop()

	def case_vkp_conflict():
		patch = Path("/home/azq2/dev/sie/patches/patches/EL71v45/10773-BS_SM_Black_EL71sw45_fixed2.vkp")
		sd = card("vkp-conflict", {"10773.vkp": patch})
		emulator = Emulator(work_dir, "vkp-conflict", firmware("EL71"), DEVICES["EL71"], sdcard=sd)
		try:
			screen = open_patch(emulator, "10773.vkp")
			emulator.save_shot("patch")
			suite.check(screen.contains("4743"), "write count")
			suite.check(screen.contains("cannot be applied") and screen.contains("A05C233A, line 23."), "conflict details")
			suite.check(not screen.has_softkey("Apply") and not screen.has_softkey("Revert"), "no action for a conflict")
		finally:
			emulator.stop()

	def case_vkp():
		suite.check(VKP.exists(), f"{VKP} is missing")
		for model in DEVICES:
			original = (FULLFLASH_DIR / f"{model}.bin").read_bytes()
			suite.check(apply_vkp(original, VKP) == firmware(model).read_bytes(), f"VKP result differs for {model}")

	cases = {
		"vkp": case_vkp,
		"normal-boot-EL71": case_normal_boot("EL71"),
		"normal-boot-S68": case_normal_boot("S68"),
		"info-EL71": case_info("EL71", info_lines("EL71", "28", "JBT6K71", 2, "358941005120442", "10088896")),
		"info-E71": case_info("E71", info_lines("E71", "2D", "JBT6K71", 4, "490154203237518")),
		"info-S68": case_info("S68", info_lines("S68", "24", "EPSON L2F50333T", 2, "490154203237518", "12345678")),
		"info-otp": case_info("EL71", info_lines("EL71", "28", "JBT6K71", 2, "490154203237518"),
			("--siemens-imei", "490154203237518"), "info-otp"),
		"no-card": case_loader_fallback("no-card", None, None),
		"no-recovery": case_loader_fallback("no-recovery", {}, None),
		"broken-recovery": case_loader_fallback("broken-recovery", {}, images / "broken-recovery.elf"),
		"no-firmware-no-card": case_no_firmware_no_card,
		"list-fat32": case_listing("list-fat32", 512 << 20, 32, "c"),
		"list-fat16": case_listing("list-fat16", 256 << 20, 16, "6"),
		"sdhc": case_sdhc,
		"e71-warning": case_e71_warning,
		"keep-bootcore": case_keep_bootcore,
		"everything": case_everything,
		"cancel-apply": case_cancel_apply,
		"cancel-restore-verification": case_cancel_restore_verification,
		"one-region": case_one_region,
		"layout": case_layout_and_region_files,
		"backup-EL71": case_backup("EL71"),
		"backup-S68": case_backup("S68"),
		"cancel-backup": case_cancel_backup,
		"backup-md5-mismatch": case_backup_md5_mismatch,
		"reboot": case_reboot,
		"sdxc-exfat": case_sdxc_exfat,
		"exfat-small-cluster": case_exfat_small_cluster,
		"mmc": case_mmc,
		"vkp-apply-revert": case_vkp_apply_revert,
		"vkp-progress": case_vkp_progress,
		"vkp-conflict": case_vkp_conflict,
	}
	selected = args.cases or list(cases)
	for name in selected:
		suite.run_case(name, cases[name])
	sys.exit(0 if suite.summary() else 1)


main()
