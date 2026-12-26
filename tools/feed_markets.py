"""Fetch gold, silver, platinum and bitcoin prices, compute day trend, publish feed.json to HA /local/labpanel/."""
import datetime as dt
import json
import os
import re
import sys
import time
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
    """AUD -> USD rate (ECB reference rates via frankfurter.app, free, no key)."""
    d = get_json("https://api.frankfurter.app/latest?from=AUD&to=USD")
    return float(d["rates"]["USD"])


def ai_budget():
    """OpenRouter key/workspace budget (GET /api/v1/auth/key -> budgets[]): limit_usd, spend_usd,
    reset_interval. Read fresh every fetch so a changed budget amount/duration is picked up."""
    key = _env("OPENROUTER_API_KEY")
    if not key:
        return None
    req = urllib.request.Request("https://openrouter.ai/api/v1/auth/key",
                                 headers={"Authorization": "Bearer " + key})
    d = json.loads(urllib.request.urlopen(req, timeout=20).read().decode()).get("data", {})
    budgets = d.get("budgets") or []
    pick = next((b for b in budgets if b.get("scope") == "workspace"), None)
    if pick is None and budgets:
        pick = budgets[0]
    if pick is None:
        if d.get("limit") is None:
            return None
        pick = {"limit_usd": d.get("limit"),
                "spend_usd": (d.get("limit") or 0) - (d.get("limit_remaining") or 0),
                "reset_interval": d.get("limit_reset"), "resets_at": None}
    limit = pick.get("limit_usd")
    spent = pick.get("spend_usd")
    if not limit:
        return None
    return {"limit": limit, "spent": round(spent or 0.0, 4),
            "pct": round(100.0 * (spent or 0.0) / limit, 1),
            "reset": pick.get("reset_interval"), "resets_at": pick.get("resets_at"),
            "scope": pick.get("scope")}


def uv():
    """Cloud-adjusted UV for the configured location from Open-Meteo: today's forecast maximum and current value.
    (BoM's UV forecast is clear-sky based and read 13 on a 95 %-cloud day; the model says ~6.)"""
    lat, lon = _env("LABPANEL_LAT", "0.0"), _env("LABPANEL_LON", "0.0")
    tz = _env("LABPANEL_TZ", "UTC").replace("/", "%2F")
    d = get_json(f"https://api.open-meteo.com/v1/forecast?latitude={lat}&longitude={lon}"
                 f"&daily=uv_index_max&current=uv_index&timezone={tz}&forecast_days=1")
    daily = (d.get("daily") or {}).get("uv_index_max") or [None]
    cur = (d.get("current") or {}).get("uv_index")
    return {"max": round(float(daily[0]), 1) if daily[0] is not None else None,
            "now": round(float(cur), 1) if cur is not None else None}


def air():
    """Air pollution at the configured location from Open-Meteo (free): PM2.5, PM10, European AQI.
    Grass/tree pollen are NOT available for Australia (CAMS pollen is Europe only - returns null)."""
    lat, lon = _env("LABPANEL_LAT", "0.0"), _env("LABPANEL_LON", "0.0")
    d = get_json("https://air-quality-api.open-meteo.com/v1/air-quality"
                 f"?latitude={lat}&longitude={lon}&current=pm2_5,pm10,european_aqi")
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
        # state key "audusd" is new: the old "fx" series was USD->AUD (inverted), so a fresh
        # key starts the trend cleanly instead of comparing across the inversion
        feed["fx"] = {"p": round(rate, 4), "d": trend("audusd", rate)}
    except Exception as e:
        print("fx fetch failed:", e)
    try:
        feed["air"] = air()
    except Exception as e:
        print("air fetch failed:", e)
    try:
        feed["uv"] = uv()
    except Exception as e:
        print("uv fetch failed:", e)
    try:
        b = ai_budget()
        if b:
            feed["aibudget"] = b
    except Exception as e:
        print("ai budget fetch failed:", e)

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
