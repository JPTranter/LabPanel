"""Fetch gold, silver, platinum and bitcoin prices, compute day trend, publish feed.json to HA /local/labpanel/."""
import datetime as dt
import json
import os
import sys
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
FEED_DIR = os.path.join(os.path.dirname(HERE), "feed")
STATE = os.path.join(FEED_DIR, "state.json")
OUT = os.path.join(FEED_DIR, "feed.json")
HA_PATH = "/mnt/data/supervisor/homeassistant/www/labpanel/feed.json"


def get_json(url, timeout=20):
    req = urllib.request.Request(url, headers={"User-Agent": "LabPanel-feed/1.0"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode())


def metals():
    out = {}
    for key, sym in (("gold", "XAU"), ("silver", "XAG"), ("platinum", "XPT")):
        d = get_json(f"https://api.gold-api.com/price/{sym}")
        out[key] = float(d["price"])
    return out


def btc():
    d = get_json("https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd&include_24hr_change=true")
    return float(d["bitcoin"]["usd"]), float(d["bitcoin"].get("usd_24h_change") or 0.0)


def fx():
    """USD -> AUD rate (ECB reference rates via frankfurter.app, free, no key)."""
    d = get_json("https://api.frankfurter.app/latest?from=USD&to=AUD")
    return float(d["rates"]["AUD"])


def air():
    """Air pollution near local from Open-Meteo (free): PM2.5, PM10, European AQI.
    Grass/tree pollen are NOT available for Australia (CAMS pollen is Europe only - returns null)."""
    d = get_json("https://air-quality-api.open-meteo.com/v1/air-quality"
                 "?latitude=-37.93&longitude=145.23&current=pm2_5,pm10,european_aqi")
    c = d.get("current") or {}
    return {"pm25": c.get("pm2_5"), "pm10": c.get("pm10"), "eaqi": c.get("european_aqi")}


def main():
    os.makedirs(FEED_DIR, exist_ok=True)
    state = {"closes": {}}         # asset -> {"YYYY-MM-DD": price}
    if os.path.exists(STATE):
        try:
            state = json.load(open(STATE))
        except Exception:
            pass
    closes = state.setdefault("closes", {})

    prices = metals()
    btc_p, btc_chg = btc()
    today = dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%d")

    def trend(asset: str, price: float):
        hist = closes.setdefault(asset, {})
        prev = None
        for day in sorted(hist):
            if day < today:
                prev = hist[day]
        hist[today] = price
        # keep 14 days
        for day in sorted(hist)[:-14]:
            hist.pop(day, None)
        if prev:
            return round((price - prev) / prev * 100.0, 2)
        return 0.0

    feed = {"updated": int(time.time()),
            "updated_iso": dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")}
    for k, v in prices.items():
        feed[k] = {"p": round(v, 2), "d": trend(k, v)}
    feed["btc"] = {"p": round(btc_p, 0), "d": round(btc_chg, 2)}
    try:
        rate = fx()
        feed["fx"] = {"p": round(rate, 4), "d": trend("fx", rate)}
    except Exception as e:
        print("fx fetch failed:", e)
    try:
        feed["air"] = air()
    except Exception as e:
        print("air fetch failed:", e)

    json.dump(state, open(STATE, "w"), indent=1)
    json.dump(feed, open(OUT, "w"), indent=1)
    print(json.dumps(feed))

    if "--publish" in sys.argv:
        sys.path.insert(0, HERE)
        from ha_publish import publish
        ok, out, err = publish(OUT, HA_PATH)
        print("publish", "ok" if ok else f"FAIL {out} {err}")


if __name__ == "__main__":
    main()
