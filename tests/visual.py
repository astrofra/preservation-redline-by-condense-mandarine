"""Offline smoke test for the recovered edit and rendering. Standard library only."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile


def signature(path):
    header = b"P6\n640 360\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 640*360*3:
        raise ValueError(f"Unexpected image format in {path}")
    rgb = data[len(header):]
    means = [sum(rgb[c::3]) / (640*360) for c in range(3)]
    for y in (0, 180):
        for x in range(0, 640, 160):
            start = (y*640 + x)*3
            total = sum(sum(rgb[i:i+480]) for i in range(start, start+180*1920, 1920))
            means.append(total / (160*180*3))
    return means


def main():
    with Path(__file__).with_name("checkpoints.csv").open(newline="") as stream:
        table = csv.reader(stream)
        next(table)
        samples = {int(frame): list(map(int, row)) for frame, *row in table}
    with tempfile.TemporaryDirectory() as tmp:
        args = [str(Path(sys.argv[1]).resolve())]
        for frame in samples:
            args.extend(["--frame", str(frame)])
        subprocess.run(args, cwd=tmp, check=True, timeout=60)
        errors = {}
        for frame, expected in samples.items():
            actual = signature(Path(tmp) / f"redline-{frame:04}.ppm")
            errors[frame] = max(abs(a - b) for a, b in zip(actual, expected))
        worst = max(errors, key=errors.get)
        print(f"{len(samples)} checkpoints, largest deviation {errors[worst]:.2f} at {worst}")
        # Leave room for JPEG decoding, GL filtering and YUV video compression.
        failures = [frame for frame, error in errors.items() if error > 10]
        if failures:
            raise SystemExit(f"Review frames {failures}")


if __name__ == "__main__":
    main()
