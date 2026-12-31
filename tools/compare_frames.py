"""Re-run paired 2.5/2.6 water_check benchmarks or summarize an existing series."""
import argparse
from collections import defaultdict
import os
from pathlib import Path
from statistics import median
import subprocess
import sys


def benchmark(executable, mode, count, offscreen):
    exe = executable.resolve(strict=True)
    env = dict(os.environ, SDL_AUDIODRIVER="dummy")
    if mode == "sdl":
        env["SDL_VIDEODRIVER"] = "dummy"
    elif offscreen:
        env["SDL_VIDEODRIVER"] = "offscreen"
    args = [str(exe), str(count)] + (["gl"] if mode == "gl" else [])
    process = subprocess.run(args, cwd=exe.parent, capture_output=True, env=env, text=True)
    if process.returncode:
        raise RuntimeError(f"{exe} returned {process.returncode}\n{process.stderr}")
    return next(row for row in process.stdout.splitlines() if row.startswith("count="))


def summarize(rows):
    grouped = defaultdict(list)
    for row in rows:
        number, release, mode, size, *fields = row.split()
        record = dict(field.split("=", 1) for field in fields)
        if record["drawn"] != size or record["count"] != size:
            raise ValueError(f"Incorrect scene in run {number}")
        grouped[mode, int(size), release].append(record)
    print("backend ships version runs fps_median p95_median_ms p99_median_ms worst_ms")
    for group, records in sorted(grouped.items()):
        values = [median(float(r[k]) for r in records) for k in ("fps", "p95", "p99")]
        values.append(max(float(r["max"]) for r in records))
        print(*group, len(records), *(f"{value:.2f}" for value in values))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--read", type=Path)
    parser.add_argument("--before", type=Path)
    parser.add_argument("--after", type=Path)
    parser.add_argument("--output", type=Path, default=Path("paired.txt"))
    parser.add_argument("--offscreen", action="store_true", help="use SDL offscreen for GL")
    parser.add_argument("--runs", type=int, default=3)
    args = parser.parse_args()
    if args.read:
        summarize(args.read.read_text(encoding="utf-8").splitlines())
        return
    if not args.before or not args.after or args.runs < 1:
        parser.error("Provide --before and --after and at least one pair, or use --read.")
    variants = [("26", args.after), ("25", args.before)]
    with args.output.open("x", encoding="utf-8") as file:
        for iteration in range(1, args.runs + 1):
            for mode, count in [("sdl", 10), ("sdl", 100), ("gl", 100)]:
                for release, path in variants:
                    result = benchmark(path, mode, count, args.offscreen)
                    print(iteration, release, mode, count, result, file=file, flush=True)
                    print(iteration, release, mode, count, result, file=sys.stderr)
            variants.reverse()
    summarize(args.output.read_text(encoding="utf-8").splitlines())


if __name__ == "__main__":
    main()
