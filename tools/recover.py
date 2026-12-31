"""Verify Red Line's release and recover the playlist from the original PE.

Python 3.9+ and UPX. No execution of the demo or its DLL.
"""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
ZIP = ROOT / "demo-releases/condense&mandarine-red_line.zip"
PLAYLIST = ROOT / "player/playlist.txt"
PREFIX = "Condense&Mandarine - Red Line/"
ZIP_SHA = "14725b2b0cd6984993d6d6c03886d16378c257218df565917536a43ff467be2f"


def recover(exe):
    """Translate preferred virtual addresses through the PE32 section table."""
    pe, = struct.unpack_from("<I", exe, 60)
    count, opt_size = struct.unpack_from("<H12xH", exe, pe + 6)
    base, = struct.unpack_from("<I", exe, pe + 52)
    sections = [struct.unpack_from("<III", exe, pe + 24 + opt_size + 40*i + 12)
                for i in range(count)]

    def offset(address):
        for rva, size, pos in sections:
            relative = address - base - rva
            if 0 <= relative < size:
                return pos + relative
        raise ValueError(f"No file data at {address:#x}")

    # Win32 GUI, after resolution selection. The compiler pops arguments
    # in groups of 16. The last group of 10 ends at 0x40d3df.
    address = 0x40D192
    while address < 0x40D3DF:
        pos = offset(address)
        if exe[pos:pos+3] == b"\x83\xc4\x40":
            address += 3
            continue
        push, name, call, rel = struct.unpack_from("<BIBi", exe, pos)
        if push != 0x68 or call != 0xE8 or address + 10 + rel != 0x401091:
            raise ValueError(f"Unexpected PlayListAdd call at {address:#x}")
        pos = offset(name)
        path = exe[pos:exe.index(b"\0", pos)].decode("ascii")
        if not re.fullmatch(r"datas\\[a-z0-9_]+\.lws", path):
            raise ValueError(path)
        yield path[6:]
        address += 10


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upx", default="upx", help="UPX executable")
    parser.add_argument("--write", action="store_true", help="replace player/playlist.txt")
    args = parser.parse_args()
    if sha256(ZIP.read_bytes()).hexdigest() != ZIP_SHA:
        raise SystemExit("Unexpected ZIP. These addresses are release-specific.")
    with zipfile.ZipFile(ZIP) as archive, tempfile.TemporaryDirectory() as tmp:
        packed = Path(tmp) / "REDLINE.EXE"
        unpacked = Path(tmp) / "unpacked.exe"
        packed.write_bytes(archive.read(PREFIX + packed.name))
        subprocess.run([args.upx, "-q", "-d", "-o", unpacked, packed], check=True)
        names = list(recover(unpacked.read_bytes()))
        if len(names) != 58 or len(set(names)) != 31:
            raise SystemExit("Unexpected playlist size")
        frame = 0
        for index, name in enumerate(names, 1):
            data = archive.read(PREFIX + "DATAS/" + name)
            fields = dict(re.findall(rb"^(\w+) (\d+)\r?$", data, re.M))
            if [int(fields[k]) for k in (b"PreviewFirstFrame", b"PreviewFrameStep",
                                         b"FramesPerSecond")] != [0, 1, 30]:
                raise SystemExit(f"Unexpected preview settings in {name}")
            print(f"{index:2}  {frame:4}  {frame/30:7.3f}s  {name}")
            frame += int(fields[b"PreviewLastFrame"]) + 1
        print(f"{frame} frames, {frame/30:.3f}s")
        if frame != 3516:
            raise SystemExit("Unexpected duration")
        if args.write:
            PLAYLIST.parent.mkdir(exist_ok=True)
            PLAYLIST.write_bytes(("\n".join(names) + "\n").encode("ascii"))
        elif PLAYLIST.read_text(encoding="ascii").splitlines() != names:
            raise SystemExit("Checked-in playlist differs from the release")


if __name__ == "__main__":
    main()
