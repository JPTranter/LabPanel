"""Daily sci-fi art for LabPanel: generate our own 1-per-day landscape sci-fi picture with
Nano Banana 3 via OpenRouter (prompt ideas after proxima.art/prompts/category/sci-fi — scale,
material, limited palette), centre-crop to 320x172, publish art.jpg + art.json to HA /local/labpanel/.

Falls back to a Wikimedia Commons CC/PD pick if generation fails.  --commons forces the free path.
"""
import base64
import datetime as dt
import io
import json
import os
import random
import re
import sys
import time
import urllib.parse
import urllib.request


def _env(key, default=None):
    """Value from the environment, else ~/.labpanel.env or /etc/labpanel.env."""
    v = os.environ.get(key)
    if v:
        return v
    for p in ("/etc/labpanel.env", os.path.expanduser("~/.labpanel.env")):
        if os.path.exists(p):
            for line in open(p, encoding="utf-8", errors="ignore"):
                m = re.match(r"\s*" + re.escape(key) + r"\s*=\s*(.+?)\s*$", line)
                if m:
                    return m.group(1).strip().strip('"').strip("'")
    return default

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
FEED_DIR = os.path.join(os.path.dirname(HERE), "feed")
STATE = os.path.join(FEED_DIR, "art_state.json")
LOG = os.path.join(FEED_DIR, "art_log.json")
OUT_JPG = os.path.join(FEED_DIR, "art.jpg")
OUT_JSON = os.path.join(FEED_DIR, "art.json")
HA_JPG = "/mnt/data/supervisor/homeassistant/www/labpanel/art.jpg"
HA_JSON = "/mnt/data/supervisor/homeassistant/www/labpanel/art.json"

W, H = 320, 172
ASPECT = W / H
MODEL = "google/gemini-nano-banana-3"
NAS_DIR = _env("LABPANEL_NAS_DIR", r"//nas/photo/LabPanel")        # UNC path (Windows)
SMB_CRED = _env("LABPANEL_SMB_CRED", "/etc/labpanel-smb.cred")      # smbclient credentials file
SMB_SHARE = _env("LABPANEL_SMB_SHARE", "//nas/photo")
SMB_FOLDER = _env("LABPANEL_SMB_FOLDER", "LabPanel")

# Scene ideas: landscape sci-fi worlds — water, mountains, planets, cities, flying cars.
# Written as painterly/photographic language with one palette and something tiny for scale.
SCENES = [
    ("canyon_planet", "A frozen canyon wall at dusk under a vast glowing gas giant filling the sky, a tiny lone explorer standing on a ledge, volcanic glow from below, hard rim light from a distant star, anamorphic lens, atmospheric haze, film grain, limited palette of orange light against teal shadow, matte painting, ultra wide landscape composition"),
    ("ocean_city", "A sprawling futuristic coastal city at dawn with glass towers rising from calm turquoise water, flying cars leaving thin trails in the sky, mist on the bay, distant mountains, soft pink and blue light, anamorphic lens, atmospheric haze, photographic, ultra wide landscape"),
    ("mountain_beacons", "Snow-capped alien mountain range with towering crystal beacons glowing at the summits, a winding river reflecting violet light, two moons low on the horizon, a small caravan of hover vehicles on a ridge, painterly matte painting, limited palette violet and cold blue, atmospheric haze, film grain, wide landscape"),
    ("flying_cars", "Streams of flying cars weaving between colossal futuristic towers above a busy canal, late evening golden fog, reflections on wet streets far below, one small girl on a rooftop watching, cinematic anamorphic lens, haze, subtle film grain, warm amber against cool slate, wide landscape composition"),
    ("water_world", "An ocean planet surface with giant floating arcology platforms linked by bridges, waves catching morning light, a shuttle descending toward the water, pale blue sky with a ringed planet overhead, painterly, atmospheric haze, limited teal and cream palette, film grain, ultra wide landscape"),
    ("desert_arches", "Red desert plain with weathered ancient arches and a crashed colony ship half buried in sand, dusty light beams, two tiny figures walking toward it, giant moon rising, photographic, atmospheric haze, scorched and scratched metal, limited orange and deep blue palette, film grain, wide landscape"),
    ("city_lake", "A futuristic city of glass spires ringing a mountain lake at night, bridges of light across the water, flying cars passing the peaks, reflections sharp and still, aurora overhead, matte painting, anamorphic lens, atmospheric haze, limited cyan and magenta palette, ultra wide landscape"),
    ("glacier_spaceport", "A spaceport carved into a glacier valley with a sleek orbital shuttle lifting off, steam and ice crystals in the exhaust light, mountains towering behind, tiny ground crew figures in orange suits, painterly realism, atmospheric haze, film grain, cold blue against orange exhaust, wide landscape"),
    ("ring_city", "An orbital ring city above a clouded planet seen through a curved window of glass, tiny silhouette of a person looking out, sunlight flaring across the ring, distant mountains of cloud, photographic, anamorphic lens, haze, limited gold and blue palette, ultra wide landscape"),
    ("river_valley", "Emerald river winding through a green valley between tall alien rock pillars, small futuristic monorail threading along the cliff, waterfalls, soft mist, distant futuristic city on the horizon, painterly matte painting, atmospheric haze, film grain, wide landscape"),
    ("planet_beach", "Black sand beach on an alien moon with slow purple surf, enormous ringed planet rising over the sea, small campfire and two tiny campers, flying vehicle parked on the dune, photographic, haze, limited indigo and amber palette, film grain, ultra wide landscape"),
    ("hover_highway", "A curving elevated highway of light through a neon city at night with flying cars streaming past, rain-slick surfaces, towering holo-billboards, one small courier on a hoverbike in the foreground, anamorphic lens, haze, film grain, teal and orange palette, cinematic wide landscape"),
]


def api_key():
    key = os.environ.get("OPENROUTER_API_KEY")
    if not key:
        for line in open(os.path.expanduser("~/.labpanel.env"), encoding="utf-8", errors="ignore"):
            m = re.match(r"\s*OPENROUTER_API_KEY\s*=\s*(.+?)\s*$", line)
            if m:
                key = m.group(1).strip().strip('"').strip("'")
                break
    return key


def get(url, timeout=40):
    req = urllib.request.Request(url, headers={"User-Agent": "LabPanel-art/1.0 (personal display)"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def _smb_put(local, name):
    import subprocess
    r = subprocess.run(["smbclient", "-A", SMB_CRED, SMB_SHARE, "-c",
                        f'cd {SMB_FOLDER}; put "{local}" "{name}"'],
                       capture_output=True, text=True, timeout=120)
    return r.returncode == 0, (r.stderr or r.stdout).strip()[-200:]


def archive(data, meta, ext=".png"):
    """Keep the full-size original, the 320x172 panel copy and a JSON sidecar on the NAS.
    Windows: UNC path. Linux (feed host): smbclient with /etc/labpanel-smb.cred."""
    stem = f"{meta['date']}_{meta.get('scene') or meta.get('title','art')[:40].replace(' ','_').replace('File:','')}"
    im = Image.open(io.BytesIO(data)).convert("RGB")
    cw = min(im.width, int(im.height * ASPECT)); ch = int(cw / ASPECT)
    x0 = (im.width - cw) // 2; y0 = (im.height - ch) // 2
    try:
        if os.name == "nt":
            os.makedirs(NAS_DIR, exist_ok=True)
            base = os.path.join(NAS_DIR, stem)
            with open(base + ext, "wb") as f:
                f.write(data)
            im.crop((x0, y0, x0 + cw, y0 + ch)).resize((W, H), Image.LANCZOS).save(base + "_320.jpg", "JPEG", quality=88)
            meta["archived"] = base.replace("\\", "/")
            with open(base + ".json", "w", encoding="utf-8") as f:
                json.dump(meta, f, indent=1, ensure_ascii=False)
            return True
        tmp = os.path.join(FEED_DIR, "_arch")
        os.makedirs(tmp, exist_ok=True)
        paths = {ext: os.path.join(tmp, stem + ext), "_320.jpg": os.path.join(tmp, stem + "_320.jpg"),
                 ".json": os.path.join(tmp, stem + ".json")}
        with open(paths[ext], "wb") as f:
            f.write(data)
        im.crop((x0, y0, x0 + cw, y0 + ch)).resize((W, H), Image.LANCZOS).save(paths["_320.jpg"], "JPEG", quality=88)
        meta["archived"] = f"smb:{SMB_SHARE}/{SMB_FOLDER}/{stem}"
        with open(paths[".json"], "w", encoding="utf-8") as f:
            json.dump(meta, f, indent=1, ensure_ascii=False)
        for suffix, path in paths.items():
            ok, msg = _smb_put(path, stem + suffix)
            if not ok:
                print("archive FAIL:", msg)
                return False
        for path in paths.values():
            os.remove(path)
        return True
    except Exception as e:
        print("archive FAIL:", e)
        return False


def crop_save(im_bytes):
    im = Image.open(io.BytesIO(im_bytes)).convert("RGB")
    # centre-crop to 320:172
    cw = min(im.width, int(im.height * ASPECT))
    ch = int(cw / ASPECT)
    x0 = (im.width - cw) // 2
    y0 = (im.height - ch) // 2
    im.crop((x0, y0, x0 + cw, y0 + ch)).resize((W, H), Image.LANCZOS).save(OUT_JPG, "JPEG", quality=88)


def blobs_from(msg):
    out = []
    content = msg.get("content")
    if isinstance(content, list):
        for part in content:
            if isinstance(part, dict):
                if part.get("type") in ("image_url", "output_image", "image"):
                    iu = part.get("image_url") or {}
                    url = iu.get("url") if isinstance(iu, dict) else iu
                    if url:
                        out.append(url)
                if isinstance(part.get("data"), str):
                    out.append(part["data"])
    for im in (msg.get("images") or []):
        if isinstance(im, dict):
            iu = im.get("image_url")
            url = iu.get("url") if isinstance(iu, dict) else None
            out.append(url or im.get("url") or im.get("data") or "")
        elif isinstance(im, str):
            out.append(im)
    return [b for b in out if isinstance(b, str) and b]


def blob_bytes(blob):
    m = re.match(r"data:image/(\w+);base64,(.*)", blob, re.S)
    if m:
        return base64.b64decode(m.group(2))
    if re.match(r"https?://", blob):
        return get(blob, 120)
    return base64.b64decode(blob)


def is_landscape(data):
    """True only for a true wide frame (the panel is 320x172, aspect 1.86): reject portrait/square/tall."""
    try:
        im = Image.open(io.BytesIO(data))
    except Exception:
        return False, None
    w, h = im.size
    ok = w >= 1000 and 1.55 <= (w / h) <= 2.15
    return ok, (w, h)


def generate(attempts=2):
    """Ask the OpenRouter Image API for a 16:9 picture (aspect_ratio is enforced by the API,
    then checked again on the bytes). Returns meta dict or None."""
    for attempt in range(attempts):
        name, scene = random.choice(SCENES)
        prompt = ("Wide cinematic landscape science-fiction artwork in 16:9 landscape orientation, "
                  "horizon low, subject spread left to right. " + scene +
                  ". No text, no logos, no frame, no borders, no watermark. Full-bleed picture.")
        body = {"model": MODEL, "prompt": prompt, "n": 1, "resolution": "1K",
                "aspect_ratio": "16:9", "response_format": "b64_json"}
        req = urllib.request.Request("https://openrouter.ai/api/v1/images",
                                     data=json.dumps(body).encode(),
                                     headers={"Authorization": "Bearer " + api_key(),
                                              "Content-Type": "application/json", "User-Agent": "labpanel-art"},
                                     method="POST")
        try:
            with urllib.request.urlopen(req, timeout=300) as r:
                payload = json.loads(r.read().decode())
        except Exception as e:
            print("generation request failed:", e)
            return None
        cost = (payload.get("usage") or {}).get("cost")
        for item in (payload.get("data") or []):
            blob = item.get("b64_json") or item.get("url")
            if not blob:
                continue
            try:
                data = blob_bytes(blob)
            except Exception as e:
                print("image fetch failed:", e)
                continue
            ok, dims = is_landscape(data)
            if not ok:
                print(f"attempt {attempt + 1}: generated image {dims} is not landscape - rejecting")
                continue
            crop_save(data)
            ext = ".png" if data[:4] == b"\x89PNG" else ".jpg"
            meta = {"date": dt.date.today().isoformat(), "source": "generated", "scene": name,
                    "model": MODEL, "aspect_ratio": "16:9", "generated_size": list(dims),
                    "prompt": prompt, "cost_usd": cost,
                    "updated": int(dt.datetime.now(dt.timezone.utc).timestamp())}
            archive(data, meta, ext)
            json.dump(meta, open(OUT_JSON, "w"), indent=1)
            try:
                log = json.load(open(LOG))
            except Exception:
                log = []
            log.append({"date": meta["date"], "ts": meta["updated"], "scene": name, "model": MODEL,
                        "cost_usd": cost, "generated_size": list(dims)})
            json.dump(log[-120:], open(LOG, "w"), indent=1)
            return meta
        print("no usable image in reply (attempt %d)" % (attempt + 1))
    return None


# ---------- Wikimedia Commons fallback (free, CC/PD) ----------
SEARCHES = ['incategory:"Science fiction art"', 'incategory:"Space art"',
            'incategory:"Artist\'s impressions of exoplanets"']
OK_LIC = ("cc0", "public domain", "cc by", "cc-by", "pd", "gfdl")


def commons():
    state = {"seen": []}
    if os.path.exists(STATE):
        try:
            state = json.load(open(STATE))
        except Exception:
            pass
    seen = set(state.get("seen", []))
    random.shuffle(SEARCHES)
    for q in SEARCHES:
        params = urllib.parse.urlencode({
            "action": "query", "format": "json", "generator": "search",
            "gsrsearch": q + " filetype:bitmap", "gsrnamespace": 6, "gsrlimit": 30,
            "prop": "imageinfo", "iiprop": "url|size|mime|extmetadata", "iiurlwidth": 1280})
        try:
            data = json.loads(get("https://commons.wikimedia.org/w/api.php?" + params))
        except Exception as e:
            print("search failed", q, e)
            continue
        for page in (data.get("query", {}).get("pages", {}) or {}).values():
            ii = (page.get("imageinfo") or [{}])[0]
            meta = ii.get("extmetadata", {})
            lic = (meta.get("LicenseShortName", {}).get("value") or "").lower()
            title = page.get("title", "")
            if title in seen or not any(ok in lic for ok in OK_LIC):
                continue
            w, h = ii.get("width", 0), ii.get("height", 0)
            if w < 1200 or h < 600 or not (1.55 <= w / h <= 2.15):
                continue
            try:
                raw = get(ii.get("thumburl") or ii.get("url"), 60)
                crop_save(raw)
            except Exception as e:
                print("download failed", title, e)
                continue
            artist = re.sub(r"<[^>]+>", "", meta.get("Artist", {}).get("value") or "").strip()
            out = {"date": dt.date.today().isoformat(), "source": "commons", "title": title,
                   "creator": artist[:80], "license": meta.get("LicenseShortName", {}).get("value", ""),
                   "source_url": "https://commons.wikimedia.org/wiki/" + urllib.parse.quote(title.replace(" ", "_")),
                   "updated": int(dt.datetime.now(dt.timezone.utc).timestamp())}
            archive(raw, out, ".jpg" if raw[:3] == b"\xff\xd8\xff" else ".png")
            json.dump(out, open(OUT_JSON, "w"), indent=1)
            seen.add(title)
            state["seen"] = list(seen)[-400:]
            json.dump(state, open(STATE, "w"), indent=1)
            return out
    return None


def main():
    os.makedirs(FEED_DIR, exist_ok=True)
    meta = None
    if "--commons" not in sys.argv:
        meta = generate()
        if not meta:
            print("generation failed - falling back to Wikimedia Commons")
    if not meta:
        meta = commons()
    if not meta:
        print("no art picked")
        return 1
    print(json.dumps(meta, ensure_ascii=False))
    if "--publish" in sys.argv:
        sys.path.insert(0, HERE)
        from ha_publish import publish
        for local, remote in ((OUT_JPG, HA_JPG), (OUT_JSON, HA_JSON)):
            ok, out, err = publish(local, remote)
            print("publish", os.path.basename(local), "ok" if ok else f"FAIL {out} {err}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
