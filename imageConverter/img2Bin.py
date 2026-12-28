#!/usr/bin/env python3
"""
Based on waveshare's ConverTo6c_bmp-7.3 converter.py file
"""

import argparse
import re
import sys
from pathlib import Path

from PIL import Image, ImageOps

try:
    import pillow_heif
    pillow_heif.register_heif_opener()
    HEIC = True
except ImportError:
    HEIC = False

PANEL_W, PANEL_H = 800, 480
IMAGE_BYTES = PANEL_W * PANEL_H // 2
PHOTO_EXT = {".jpg", ".jpeg", ".png", ".bmp", ".webp", ".gif", ".tif", ".tiff", ".heic", ".heif"}

PALETTE = [
    (0, 0, 0),        # 0 black
    (255, 255, 255),  # 1 white
    (255, 255, 0),    # 2 yellow
    (255, 0, 0),      # 3 red
    (0, 0, 0),        # 4 (black again - unused code on the panel)
    (0, 0, 255),      # 5 blue
    (0, 255, 0),      # 6 green
]
INDEX_TO_CODE = bytes(i if i in (0, 1, 2, 3, 5, 6) else 0 for i in range(256))

LANDSCAPE_ROTATE = 180


def palette_image():
    flat = [c for rgb in PALETTE for c in rgb] + [0, 0, 0] * (256 - len(PALETTE))
    p = Image.new("P", (1, 1))
    p.putpalette(flat)
    return p


PAL = palette_image()


def load_photo(path: Path) -> Image.Image:
    img = Image.open(path)
    img = ImageOps.exif_transpose(img) 
    return img.convert("RGB")


def convert(path: Path, portrait: bool, mode: str, rotate: int, dither: bool):
    return to_panel(load_photo(path), portrait, mode, rotate, dither)


def convert_auto(path: Path, mode: str, dither: bool = True,
                 portrait_rotate: int = 90, landscape_rotate: int = LANDSCAPE_ROTATE):
    img = load_photo(path)
    landscape = img.width > img.height
    if landscape:
        packed, preview = to_panel(img, False, mode, landscape_rotate, dither)
    else:
        packed, preview = to_panel(img, True, mode, portrait_rotate, dither)
    return packed, preview, landscape


def to_panel(img: Image.Image, portrait: bool, mode: str, rotate: int, dither: bool):
    size = (PANEL_H, PANEL_W) if portrait else (PANEL_W, PANEL_H)
    if mode == "fill":
        img = ImageOps.fit(img, size, Image.LANCZOS, centering=(0.5, 0.5))
    else:
        img = ImageOps.pad(img, size, Image.LANCZOS, color=(255, 255, 255), centering=(0.5, 0.5))

    q = img.quantize(palette=PAL, dither=Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE)
    preview = q.convert("RGB")                

    if rotate:
        q = q.rotate(rotate, expand=True)
    assert q.size == (PANEL_W, PANEL_H)

    codes = q.tobytes().translate(INDEX_TO_CODE)
    packed = bytes((a << 4) | b for a, b in zip(codes[0::2], codes[1::2]))
    assert len(packed) == IMAGE_BYTES
    return packed, preview


def safe_name(stem: str) -> str:
    s = re.sub(r"[^A-Za-z0-9_-]+", "_", stem).strip("_")
    return s or "image"


def main():
    p = argparse.ArgumentParser(description="Convert photos into .bin files for the e-paper frame.")
    p.add_argument("inputs", nargs="+", help="photo files and/or folders")
    p.add_argument("--out", default="bin_out", help="output folder (default: bin_out)")
    p.add_argument("--dir", choices=["portrait", "landscape", "auto"], default="portrait")
    p.add_argument("--mode", choices=["fill", "fit"], default="fill")
    p.add_argument("--rotate", type=int, choices=[90, 270], default=90)
    p.add_argument("--no-dither", action="store_true")
    p.add_argument("--numbered", action="store_true")
    p.add_argument("--preview", action="store_true")
    args = p.parse_args()

    files = []
    for item in args.inputs:
        path = Path(item)
        if path.is_dir():
            files += sorted(f for f in path.iterdir() if f.suffix.lower() in PHOTO_EXT)
        elif path.is_file():
            files.append(path)
        else:
            print(f"Skipping {item}: not found")
    if not files:
        sys.exit("No photos found.")

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    prev_dir = out / "preview"
    if args.preview:
        prev_dir.mkdir(exist_ok=True)

    used = set()   
    ok = 0
    for i, f in enumerate(files, 1):
        if f.suffix.lower() in (".heic", ".heif") and not HEIC:
            print(f"SKIPPED {f.name}: HEIC needs 'pip install pillow-heif'")
            continue
        try:
            if args.dir == "auto":
                data, preview, _ = convert_auto(f, args.mode, not args.no_dither, args.rotate)
            else:
                portrait = args.dir == "portrait"
                data, preview = convert(f, portrait, args.mode, args.rotate if portrait else 0,
                                        not args.no_dither)
        except Exception as e:
            print(f"FAILED  {f.name}: {e}")
            continue

        if args.numbered:
            name = f"{ok + 1:03d}"
        else:
            name = base = safe_name(f.stem)
            n = 2
            while name.lower() in used:         
                name = f"{base}_{n}"
                n += 1
            used.add(name.lower())

        (out / f"{name}.bin").write_bytes(data)
        if args.preview:
            preview.save(prev_dir / f"{name}.png")
        ok += 1
        print(f"{name}.bin  <-  {f.name}")

    print(f"\n{ok} of {len(files)} photos converted into {out}/ - copy the .bin files to the SD card root.")


if __name__ == "__main__":
    main()