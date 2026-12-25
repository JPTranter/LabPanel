#!/usr/bin/env python3
"""Convert pictures to/from the LabPanel SD-card raw format (RGB565, little-endian, 320x172).

The panel reads raw RGB565 straight from the SD card (no JPEG decoder), so any picture that
goes on the card must be in this format.

Usage:
  img2raw.py encode PICTURE [PICTURE ...] [-o OUT]   encode any PIL-readable image -> .rgb
  img2raw.py decode FILE.rgb [-o OUT]                decode .rgb -> .png (to look at it)
  img2raw.py info FILE.rgb                           print size / header check

encode crops the picture centrally to the 320:172 aspect ratio and resizes with LANCZOS,
then packs pixels as RGB565 little-endian (lo byte first) - the byte order the panel reads.
Without -o the output takes the input's name with .rgb (encode) or .png (decode).

Examples:
  python tools/img2raw.py encode "D:/photos/nebula.jpg"        -> nebula.rgb
  python tools/img2raw.py encode a.jpg b.png                   -> a.rgb, b.rgb
  python tools/img2raw.py decode D:/art/2026-12-26.rgb         -> 2026-12-26.png
"""
import argparse
import os
import sys

from PIL import Image, ImageOps

W, H = 320, 172
RAW_BYTES = W * H * 2  # 110080


def rgb_to_565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def v565_to_rgb(v):
    r = (v >> 11) & 0x1F
    g = (v >> 5) & 0x3F
    b = v & 0x1F
    return ((r * 255) // 31, (g * 255) // 63, (b * 255) // 31)


def encode(path, out=None):
    im = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
    w, h = im.size
    # centre-crop to the panel aspect ratio 320:172, then resize to the panel size
    target = W / H
    if w / h > target:
        cw = int(round(h * target))
        x0 = (w - cw) // 2
        box = (x0, 0, x0 + cw, h)
    else:
        ch = int(round(w / target))
        y0 = (h - ch) // 2
        box = (0, y0, w, y0 + ch)
    im = im.crop(box).resize((W, H), Image.LANCZOS)
    px = im.load()
    buf = bytearray(RAW_BYTES)
    i = 0
    for y in range(H):
        for x in range(W):
            r, g, b = px[x, y]
            v = rgb_to_565(r, g, b)
            buf[i] = v & 0xFF
            buf[i + 1] = v >> 8
            i += 2
    if out is None:
        out = os.path.splitext(path)[0] + ".rgb"
    if os.path.isdir(out):
        out = os.path.join(out, os.path.splitext(os.path.basename(path))[0] + ".rgb")
    with open(out, "wb") as f:
        f.write(buf)
    print(f"encoded {path} -> {out} ({W}x{H} RGB565 LE, {len(buf)} bytes)")
    return out


def read_raw(path):
    data = open(path, "rb").read()
    if len(data) != RAW_BYTES:
        raise SystemExit(f"{path}: expected {RAW_BYTES} bytes for {W}x{H} RGB565, got {len(data)}")
    return data


def decode(path, out=None):
    data = read_raw(path)
    im = Image.new("RGB", (W, H))
    px = im.load()
    i = 0
    for y in range(H):
        for x in range(W):
            v = data[i] | (data[i + 1] << 8)
            px[x, y] = v565_to_rgb(v)
            i += 2
    if out is None:
        out = os.path.splitext(path)[0] + ".png"
    if os.path.isdir(out):
        out = os.path.join(out, os.path.splitext(os.path.basename(path))[0] + ".png")
    im.save(out)
    print(f"decoded {path} -> {out} ({W}x{H} PNG)")
    return out


def info(path):
    data = read_raw(path)
    print(f"{path}: {W}x{H} RGB565 little-endian, {len(data)} bytes")
    # rough brightness summary so a blank/black file is obvious
    s = sum(data[0::2]) / (len(data) / 2)
    print(f"mean low byte {s:.1f}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    pe = sub.add_parser("encode", help="picture(s) -> .rgb")
    pe.add_argument("inputs", nargs="+")
    pe.add_argument("-o", "--out", help="output file or directory")
    pd = sub.add_parser("decode", help=".rgb -> .png")
    pd.add_argument("input")
    pd.add_argument("-o", "--out", help="output file or directory")
    pi = sub.add_parser("info", help="check a .rgb file")
    pi.add_argument("input")
    a = ap.parse_args(argv)
    if a.cmd == "encode":
        for p in a.inputs:
            encode(p, a.out)
    elif a.cmd == "decode":
        decode(a.input, a.out)
    else:
        info(a.input)


if __name__ == "__main__":
    main()
