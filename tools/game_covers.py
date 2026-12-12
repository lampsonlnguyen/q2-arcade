#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Make Q2SPOT Cover Flow JPEGs from the real host game renderer."""
import argparse
import io
import pathlib
import re
import subprocess
import tempfile
import zipfile
from PIL import Image, ImageOps

SIZE = 128
ROOT = pathlib.Path(__file__).resolve().parents[1]

def uris():
    # The native browser table is the single source of game URIs.
    return re.findall(r'\{"([a-z0-9-]+)","[^"]+",ARCADE_[A-Z_]+\}', (ROOT / "src/browse.c").read_text())

def filename(uri):
    h = 2166136261
    for byte in (uri + "\tcover").encode("utf-8"):
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return f"{h:08x}.jpg"

def generate(renderer, output):
    output.mkdir(parents=True, exist_ok=True)
    expected = set(uris())
    if not expected:
        raise ValueError("No game URIs")
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([str(renderer.resolve()), tmp], check=True)
        frames = {p.stem: p for p in pathlib.Path(tmp).glob("*.ppm")}
        if set(frames) != expected:
            raise ValueError("Renderer and browser game inventories differ")
        for old in output.glob("*.jpg"):
            old.unlink()
        for uri, frame in sorted(frames.items()):
            with Image.open(frame) as source:
                image = ImageOps.contain(source.convert("RGB"), (SIZE, SIZE), Image.Resampling.LANCZOS)
            cover = Image.new("RGB", (SIZE, SIZE), (12, 12, 12))
            cover.paste(image, ((SIZE-image.width)//2, (SIZE-image.height)//2))
            cover.save(output / filename(uri), "JPEG", quality=90, subsampling=0)

def check(package):
    expected = {".arcade/covers/" + filename(uri) for uri in uris()}
    if not expected:
        raise ValueError("No covers expected")
    with zipfile.ZipFile(package) as archive:
        actual = [n for n in archive.namelist() if n.startswith(".arcade/covers/") and n.endswith(".jpg")]
        if set(actual) != expected or len(actual) != len(expected):
            raise ValueError("Packaged covers do not match native game rows")
        for name in actual:
            with Image.open(io.BytesIO(archive.read(name))) as image:
                if image.format != "JPEG" or image.size != (SIZE, SIZE):
                    raise ValueError(name)
                image.load()
                if all(lo == hi for lo, hi in image.getextrema()):
                    raise ValueError("Blank cover: " + name)

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--renderer", type=pathlib.Path)
    parser.add_argument("--output", type=pathlib.Path)
    parser.add_argument("--check", type=pathlib.Path)
    args = parser.parse_args()
    if args.check:
        check(args.check)
    elif args.renderer and args.output:
        generate(args.renderer, args.output)
    else:
        parser.error("Use --check ZIP or --renderer PROGRAM --output DIRECTORY")
