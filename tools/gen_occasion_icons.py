"""Generate the LabPanel greeting-page pixel-art icons with Nano Banana 3 (OpenRouter image API)
and turn them into 44x44 RGB565 C arrays in icons_pixel.h.

Usage:  python tools/gen_occasion_icons.py            # regenerate all missing icons
        python tools/gen_occasion_icons.py --force     # regenerate every icon
        python tools/gen_occasion_icons.py --only anzac boxing
Sources are kept in tools/icon_src/<key>.png, the final 44x44 sprites in tools/occ_icons/<key>.png
(transparent background); icons_pixel.h is written from those.
"""
import base64
import io
import json
import os
import re
import sys
import time
import urllib.request

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC_DIR = os.path.join(HERE, "icon_src")
SPR_DIR = os.path.join(HERE, "occ_icons")
OUT_H = os.path.join(ROOT, "icons_pixel.h")
MODEL = "google/gemini-nano-banana-3"
SIZE = 44

# (occ index in occasion.h, key, subject). occ 13 and 14 share "cake".
ICONS = [
    (1, "newyear", "a bursting firework explosion, gold, cyan and red sparks flying outward"),
    (2, "australia", "the Australian national flag waving on a flagpole, navy blue with the Union Jack in the corner and white Southern Cross stars"),
    (3, "labour", "a yellow construction hard hat safety helmet, viewed from the front"),
    (4, "goodfriday", "a wooden Christian cross standing on a small hill"),
    (5, "eastersat", "a tall white paschal candle with a red cross band and a bright orange flame"),
    (6, "eastersun", "a decorated Easter egg with bright colourful stripes and dots"),
    (7, "eastermon", "a cute Easter bunny rabbit face with two long pink ears"),
    (8, "anzac", "a red remembrance poppy flower with a black centre and green stem"),
    (9, "kings", "a golden royal crown with three points, red and blue jewels"),
    (10, "cup", "a golden racing trophy cup with two handles on a small base"),
    (11, "christmas", "a decorated Christmas tree with a golden star on top and colourful baubles"),
    (12, "boxing", "a red Christmas gift box with a golden ribbon and bow on top"),
    (13, "cake", "a birthday cake with white frosting, a lit candle and a cherry"),
    (15, "heart", "a shiny pink heart with a small white highlight"),
]
OCC2KEY = {}
for occ, key, _ in ICONS:
    OCC2KEY[occ] = key
OCC2KEY[14] = "cake"


def api_key():
    key = os.environ.get("OPENROUTER_API_KEY")
    if key:
        return key
    for p in ("/etc/labpanel.env", os.path.expanduser("~/.labpanel/.env")):
        if os.path.exists(p):
            for line in open(p, encoding="utf-8", errors="ignore"):
                m = re.match(r"\s*OPENROUTER_API_KEY\s*=\s*(.+?)\s*$", line)
                if m:
                    return m.group(1).strip().strip('"').strip("'")
    raise SystemExit("OPENROUTER_API_KEY not found")


def generate(subject):
    prompt = ("Retro 16-bit pixel art video game item icon, single centred object, bold thick dark "
              "outline, chunky visible pixels, bright saturated colours, strong silhouette, fills "
              "most of the frame. Flat solid pure magenta (#FF00FF) background, no shadow, no "
              "gradient, no text, no letters, no numbers, no border, no frame, no watermark. "
              "Subject: " + subject + ".")
    body = {"model": MODEL, "prompt": prompt, "n": 1, "resolution": "1K",
            "aspect_ratio": "1:1", "response_format": "b64_json"}
    req = urllib.request.Request("https://openrouter.ai/api/v1/images",
                                 data=json.dumps(body).encode(),
                                 headers={"Authorization": "Bearer " + api_key(),
                                          "Content-Type": "application/json", "User-Agent": "labpanel-icons"},
                                 method="POST")
    with urllib.request.urlopen(req, timeout=300) as r:
        payload = json.loads(r.read().decode())
    cost = (payload.get("usage") or {}).get("cost")
    for item in payload.get("data") or []:
        blob = item.get("b64_json") or item.get("url")
        if not blob:
            continue
        if blob.startswith("data:"):
            data = base64.b64decode(blob.split(",", 1)[1])
        elif blob.startswith("http"):
            with urllib.request.urlopen(blob, timeout=120) as r:
                data = r.read()
        else:
            data = base64.b64decode(blob)
        return data, cost, prompt
    raise RuntimeError("no image in response")


def key_magenta(im):
    """RGBA copy with the magenta background made transparent (plus near-magenta anti-alias)."""
    im = im.convert("RGBA")
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if r > 160 and b > 160 and g < 110 and abs(r - b) < 80:
                px[x, y] = (r, g, b, 0)
    return im


def to_sprite(src_path, spr_path):
    im = Image.open(src_path)
    im = key_magenta(im)
    bbox = im.getbbox()   # alpha bbox
    if not bbox:
        raise RuntimeError("empty bbox after keying: " + src_path)
    im = im.crop(bbox)
    # fit into SIZE-2 square, nearest-neighbour (keeps the chunky pixels)
    scale = min((SIZE - 2) / im.width, (SIZE - 2) / im.height)
    nw, nh = max(1, round(im.width * scale)), max(1, round(im.height * scale))
    im = im.resize((nw, nh), Image.NEAREST)
    out = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    out.paste(im, ((SIZE - nw) // 2, (SIZE - nh) // 2), im)
    out.save(spr_path)
    return out


def rgb565(c):
    r, g, b = c[0] >> 3, c[1] >> 2, c[2] >> 3
    return (r << 11) | (g << 5) | b


def write_header():
    names = []
    arrays = []
    for occ, key, _ in ICONS:
        spr = os.path.join(SPR_DIR, key + ".png")
        if not os.path.exists(spr):
            print("missing sprite:", spr)
            continue
        im = Image.open(spr).convert("RGBA")
        data = []
        for y in range(SIZE):
            for x in range(SIZE):
                r, g, b, a = im.getpixel((x, y))
                data.append(0 if a < 128 else rgb565((r, g, b)))
        names.append((occ, key))
        arrays.append((key, data))
    with open(OUT_H, "w", newline="\n") as f:
        f.write("// Generated by tools/gen_occasion_icons.py from NANO BANANA 3 pixel-art icons.\n")
        f.write("// Greeting-page sprites: 44x44 RGB565, transparent pixels stored as 0 (page background\n")
        f.write("// is black). Order = ICON_KEYS; occasion -> key mapping lives in icons.h.\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write(f"static const int LP_ICON_SZ = {SIZE};\n")
        f.write("static const int LP_ICON_KEYS[] = {" + ", ".join(str(o) for o, _ in names) + "};\n")
        f.write(f"static const int LP_ICON_COUNT = {len(names)};\n\n")
        for key, data in arrays:
            f.write(f"static const uint16_t lp_icon_{key}[{SIZE * SIZE}] = {{\n")
            for i in range(0, len(data), 16):
                f.write("  " + ",".join(f"0x{v:04X}" for v in data[i:i + 16]) + ",\n")
            f.write("};\n\n")
        f.write("static const uint16_t *const lp_icons[] = {" + ", ".join("lp_icon_" + k for k, _ in arrays) + "};\n")
        f.write("\nstatic inline const uint16_t *lp_icon_for_occ(int occ) {\n")
        f.write("  switch (occ) {\n")
        for i, (occ, key) in enumerate(names):
            f.write(f"    case {occ}: return lp_icons[{i}];\n")
        f.write("    case 14: return lp_icons[" + str([k for _, k in names].index("cake")) + "];  // birthday B shares the cake\n")
        f.write("    default: return nullptr;\n  }\n}\n")
    print("wrote", OUT_H, f"({len(names)} icons)")


def main():
    force = "--force" in sys.argv
    only = None
    if "--only" in sys.argv:
        only = sys.argv[sys.argv.index("--only") + 1:]
    os.makedirs(SRC_DIR, exist_ok=True)
    os.makedirs(SPR_DIR, exist_ok=True)
    for occ, key, subject in ICONS:
        if only and key not in only:
            continue
        src = os.path.join(SRC_DIR, key + ".png")
        spr = os.path.join(SPR_DIR, key + ".png")
        if os.path.exists(spr) and not force and not only:
            continue
        if force or only or not os.path.exists(src):
            print("generating", key, "...")
            data, cost, prompt = generate(subject)
            with open(src, "wb") as f:
                f.write(data)
            with open(os.path.join(SRC_DIR, key + ".txt"), "w", encoding="utf-8") as f:
                f.write(prompt + "\n")
            print("  ok", len(data), "bytes, cost", cost)
            time.sleep(1.0)
        to_sprite(src, spr)
        print("  sprite", spr)
    write_header()


if __name__ == "__main__":
    main()
