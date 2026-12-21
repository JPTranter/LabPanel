"""Daily sci-fi art: pick a free-licensed landscape sci-fi image from Wikimedia Commons
(categories of science-fiction / space / futuristic art), crop to 320x172, publish art.jpg + art.json."""
import datetime as dt
import io
import json
import os
import random
import sys
import urllib.parse
import urllib.request

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
FEED_DIR = os.path.join(os.path.dirname(HERE), "feed")
STATE = os.path.join(FEED_DIR, "art_state.json")
OUT_JPG = os.path.join(FEED_DIR, "art.jpg")
OUT_JSON = os.path.join(FEED_DIR, "art.json")
HA_JPG = "/mnt/data/supervisor/homeassistant/www/labpanel/art.jpg"
HA_JSON = "/mnt/data/supervisor/homeassistant/www/labpanel/art.json"

W, H = 320, 172
ASPECT = W / H
API = "https://commons.wikimedia.org/w/api.php"

SEARCHES = [
    'incategory:"Science fiction art"',
    'incategory:"Space art"',
    'incategory:"Futuristic landscapes"',
    'incategory:"Artist\'s impressions of exoplanets"',
    'incategory:"Science fiction landscapes"',
    'science fiction landscape painting',
    'futuristic city flying cars illustration',
    'alien planet landscape artwork',
]
OK_LIC = ("cc0", "public domain", "cc by", "cc-by", "pd", "gfdl")


def get(url, timeout=40):
    req = urllib.request.Request(url, headers={"User-Agent": "LabPanel-art/1.0 (personal display)"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def candidates(query):
    params = urllib.parse.urlencode({
        "action": "query", "format": "json", "generator": "search",
        "gsrsearch": query + " filetype:bitmap", "gsrnamespace": 6, "gsrlimit": 30,
        "prop": "imageinfo", "iiprop": "url|size|mime|extmetadata", "iiurlwidth": 1280})
    data = json.loads(get(API + "?" + params))
    for page in (data.get("query", {}).get("pages", {}) or {}).values():
        ii = (page.get("imageinfo") or [{}])[0]
        meta = ii.get("extmetadata", {})
        lic = (meta.get("LicenseShortName", {}).get("value") or "").lower()
        yield page.get("title", ""), ii, meta, lic


def pick():
    state = {"seen": []}
    if os.path.exists(STATE):
        try:
            state = json.load(open(STATE))
        except Exception:
            pass
    seen = set(state.get("seen", []))
    random.shuffle(SEARCHES)
    for q in SEARCHES:
        try:
            cands = list(candidates(q))
        except Exception as e:
            print("search failed", q, e)
            continue
        for title, ii, meta, lic in cands:
            if title in seen:
                continue
            if not any(ok in lic for ok in OK_LIC):
                continue
            w, h = ii.get("width", 0), ii.get("height", 0)
            if w < 1200 or h < 600 or w / h < 1.45:
                continue
            src = ii.get("thumburl") or ii.get("url")
            try:
                im = Image.open(io.BytesIO(get(src, 60))).convert("RGB")
            except Exception as e:
                print("download/parse failed", title, e)
                continue
            cw = min(im.width, int(im.height * ASPECT))
            ch = int(cw / ASPECT)
            x0 = (im.width - cw) // 2
            y0 = (im.height - ch) // 2
            im.crop((x0, y0, x0 + cw, y0 + ch)).resize((W, H), Image.LANCZOS).save(OUT_JPG, "JPEG", quality=85)
            artwork = meta.get("Artist", {}).get("value") or ""
            import re
            artwork = re.sub(r"<[^>]+>", "", artwork).strip()
            out = {"date": dt.date.today().isoformat(), "query": q, "title": title,
                   "creator": artwork[:80], "license": meta.get("LicenseShortName", {}).get("value", ""),
                   "source": "https://commons.wikimedia.org/wiki/" + urllib.parse.quote(title.replace(" ", "_")),
                   "updated": int(dt.datetime.now(dt.timezone.utc).timestamp())}
            json.dump(out, open(OUT_JSON, "w"), indent=1)
            seen.add(title)
            state["seen"] = list(seen)[-400:]
            json.dump(state, open(STATE, "w"), indent=1)
            return out
    return None


def main():
    os.makedirs(FEED_DIR, exist_ok=True)
    meta = pick()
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
