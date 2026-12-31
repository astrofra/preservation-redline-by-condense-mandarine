"""Measure Red Line against the 30 Hz Pouet capture. Requires opencv-python."""
import argparse
from pathlib import Path
import re
import statistics
import subprocess
import tempfile
import zipfile

import cv2

from recover import PLAYLIST, PREFIX, ZIP


def timeline():
    start = 0
    with zipfile.ZipFile(ZIP) as archive:
        for name in PLAYLIST.read_text(encoding="ascii").splitlines():
            data = archive.read(PREFIX + "DATAS/" + name)
            last = int(re.search(rb"^PreviewLastFrame (\d+)", data, re.M)[1])
            yield start, start + last, name
            start += last + 1


def compare(player, video, frames):
    # Batch files bound disk usage and stay below the Windows command line limit.
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        next_frame = 0
        for pos in range(0, len(frames), 192):
            batch = frames[pos:pos+192]
            args = [str(player)]
            for index in batch:
                args.extend(["--frame", str(index)])
            subprocess.run(args, cwd=folder, check=True, timeout=90)
            for index in batch:
                path = folder / f"redline-{index:04}.ppm"
                actual = cv2.imread(str(path))
                path.unlink()
                while next_frame < index:
                    if not video.grab():
                        raise ValueError(f"Short reference at frame {index}")
                    next_frame += 1
                ok, expected = video.read()
                next_frame += 1
                if not ok or actual is None or expected.shape != actual.shape:
                    raise ValueError(f"Missing frame or resolution mismatch at {index}")
                yield index, sum(cv2.mean(cv2.absdiff(expected, actual))[:3]) / 3


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("player", type=Path)
    parser.add_argument("video", help="Local 640x360 video-only reference")
    parser.add_argument("--all", action="store_true", help="measure every playback frame")
    args = parser.parse_args()
    video = cv2.VideoCapture(args.video)
    if not video.isOpened() or abs(video.get(cv2.CAP_PROP_FPS) - 30) > .001:
        raise SystemExit("Expected the 30 fps Red Line reference")
    cues = list(timeline())
    if args.all:
        frames = list(range(cues[-1][1] + 1))
    else:
        frames = [i for start, end, _ in cues for i in (start, (start + end)//2, end)]
    errors = dict(compare(args.player.resolve(), video, frames))
    video.release()
    print(" start    end   mean    max  worst  scene")
    for start, end, name in cues:
        indices = [i for i in range(start, end + 1) if i in errors]
        worst = max(indices, key=errors.get)
        mean = statistics.mean(errors[i] for i in indices)
        print(f"{start:6} {end:6} {mean:6.2f} {errors[worst]:6.2f} {worst:6}  {name}")
    print(f"{len(errors)} frames, mean absolute channel error "
          f"{statistics.mean(errors.values()):.3f}/255, max frame mean {max(errors.values()):.3f}")


if __name__ == "__main__":
    main()
