#!/usr/bin/env python3
import argparse
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
LOADER_DIR = TOOLS_DIR.parent
BSP_DIR = LOADER_DIR.parents[1]


def build(work_dir):
	binary = work_dir / "vkp-dump"
	subprocess.run(["cc", "-O2", "-Wall", "-Wextra", "-Werror", "-I", str(TOOLS_DIR / "host"),
		"-I", str(LOADER_DIR / "recovery"), "-o", str(binary), str(TOOLS_DIR / "vkp-dump.c"),
		str(LOADER_DIR / "recovery" / "vkp.c")], check=True)
	return binary


def dump(command, path):
	result = subprocess.run(command + [str(path)], capture_output=True, text=True, cwd=BSP_DIR)
	return result.stdout.splitlines()


def compare(binary, path):
	ours = dump([str(binary)], path)
	reference = dump(["node", str(TOOLS_DIR / "vkp-dump.mjs")], path)
	ours_valid = not (ours and ours[0].startswith("error"))
	reference_valid = not (reference and reference[0].startswith("error"))
	if ours_valid != reference_valid:
		return f"{path}: validity ours={ours_valid} reference={reference_valid} ({ours[:1]} {reference[:1]})"
	if ours_valid and ours != reference:
		for index, (a, b) in enumerate(zip(ours, reference)):
			if a != b:
				return f"{path}: write {index}: ours={a[:80]} reference={b[:80]}"
		return f"{path}: write count ours={len(ours)} reference={len(reference)}"
	return None


parser = argparse.ArgumentParser(description="Compare the recovery VKP parser with @sie-js/vkp")
parser.add_argument("--work-dir", default="/tmp/codex/vkp-compare")
parser.add_argument("--limit", type=int, default=0)
parser.add_argument("corpus")
args = parser.parse_args()

work_dir = Path(args.work_dir)
work_dir.mkdir(parents=True, exist_ok=True)
binary = build(work_dir)
files = sorted(Path(args.corpus).rglob("*.vkp"))
if args.limit:
	files = files[:args.limit]

with ThreadPoolExecutor(max_workers=8) as pool:
	problems = [problem for problem in pool.map(lambda path: compare(binary, path), files) if problem]
for problem in problems[:40]:
	print(problem)
print(f"{len(files) - len(problems)} of {len(files)} patches match")
sys.exit(1 if problems else 0)
