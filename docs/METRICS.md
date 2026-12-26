# LabPanel — what every page shows

Reviewed 2026-12-26 against live Home Assistant states. 29 pages, 6 s each (30 on a special day).
Boot order: 0 clock (date + `HH:MM`:SS) · 1 greeting on a special day only (with occasion icon) ·
sunrise · sunset (`HH:MM` + sun icon, dawn warm orange, dusk orange-red) · weather type (word +
icon: sun, partly cloudy, cloud, shower, rain, heavy rain, storm, wind, fog, snow, frost, hail;
source `sensor.ha_weather_local_icon_descriptor_0`) · 24 metrics (0–23 below) · ART last.
Group = left stripe colour and bottom bar: teal **AI** (0–5), sky **WEATHER** (6–12), amber **LAB**
(13–18), violet **MARKETS** (19–23).

| # | Group | Label | Value | Source | Represents | Stale / colour rules |
|---|-------|-------|-------|--------|------------|----------------------|
| 0 | AI | AI CREDITS LEFT | `$34.32` | `sensor.openrouter_credits_remaining` | OpenRouter prepaid balance left | amber < $20, red < $10 |
| 1 | AI | AI SPEND TODAY | `$0.15` | `sensor.openrouter_spend_day` | OpenRouter spend today | — |
| 2 | AI | AI SPEND HOUR | `$0.09` | `sensor.openrouter_spend_hour` | OpenRouter spend this hour | — |
| 3 | AI | AI SPEND WEEK | `$1.56` | `sensor.openrouter_spend_week` | OpenRouter spend this week | — |
| 4 | AI | AI SPEND MONTH | `$47.90` | `sensor.openrouter_spend_month` | OpenRouter spend this month | — |
| 5 | AI | AI TOTAL USED | `93%` | `usage_total / total_credits` | Lifetime share of the prepaid balance used | amber ≥ 90 % |
| 6 | WEATHER | OUTSIDE TEMP | `20°` | `sensor.local_temp` | Outside temperature; whole degrees lose `.0` | — |
| 7 | WEATHER | FEELS LIKE | `12.8°` | `sensor.local_temp_feels_like` | Apparent temperature | — |
| 8 | WEATHER | HUMIDITY | `66%` | `sensor.local_humidity` | Relative humidity | — |
| 9 | WEATHER | DEW POINT | `12.5°` | `sensor.local_dew_point` | Dew point (°C) | — |
| 10 | WEATHER | UV INDEX | `12` | `sensor.ha_weather_local_uv_max_index_0` | Today's forecast maximum UV index | amber ≥ 8, red ≥ 11 |
| 11 | WEATHER | RAIN CHANCE | `69%` | `sensor.ha_weather_local_rain_chance_0` | Forecast chance of rain today | — |
| 12 | WEATHER | POLLUTION | `11` | feed `air.pm25` (Open-Meteo air quality, local) | PM2.5 µg/m³. Grass/tree pollen are NOT available for Australia (CAMS pollen is Europe-only) | amber ≥ 25, red ≥ 55; stale after 6 h |
| 13 | LAB | NAS DISK USED | `62%` | `sensor.nas_volume_1_volume_used` | nas main volume used | amber ≥ 85 %, red ≥ 92 % |
| 14 | LAB | NAS TEMP | `52°` | `sensor.nas_temperature` | nas chassis/drive temperature | amber ≥ 55 °C |
| 15 | LAB | PROXMOX MEM | `78%` | `sensor.homelab_memory_used` | Proxmox host memory used | amber ≥ 85 %, red ≥ 92 % |
| 16 | LAB | PROXMOX CPU | `37°` | `sensor.homelab_cpu_temp` | Proxmox host CPU temperature | amber ≥ 70 °C, red ≥ 80 °C |
| 17 | LAB | ECOFLOW BATT | `99%` | `sensor.ecoflow_river_3_plus_…_charge_level` | EcoFlow River 3 Plus battery charge | amber < 30 %, red < 15 % |
| 18 | LAB | SD CARD USED | `3%` | `sd_raw` component (FAT volume used/total) | Share of the SD card used by the art cache | amber ≥ 90 %; never stale |
| 19 | MARKETS | GOLD | `$3642` | feed `gold` (gold-api.com XAU) | Gold spot, USD/oz | trend arrow vs previous day |
| 20 | MARKETS | SILVER | `$43` | feed `silver` (gold-api.com XAG) | Silver spot, USD/oz | trend arrow |
| 21 | MARKETS | PLATINUM | `$1333` | feed `platinum` (gold-api.com XPT) | Platinum spot, USD/oz | trend arrow |
| 22 | MARKETS | BITCOIN | `$50049` | feed `btc` (CoinGecko `bitcoin/usd`) | Bitcoin price, USD | 24 h change from CoinGecko, trend arrow |
| 23 | MARKETS | USD TO AUD | `1.5345` | feed `fx` (frankfurter.app, ECB) | 1 USD in AUD, 4 decimals; other pages stay USD | trend arrow |
| page 24 | ART | — | picture | SD-card raw cache filled from NAS `//nas/photo/LabPanel` cache on HA `/local/labpanel/cache/` | Daily sci-fi landscape + every older art file synced from the NAS | 6 s dwell, no bars, static; art prefetched one page early |

## Art cache (SD card)

- Format on the card: `/sd/art/<name>.jpg` (~20 kB, as downloaded) + `<name>.rgb` (320×172 RGB565
  little-endian, 110 kB, decoded on the panel by JPEGDEC — this is what the screen draws).
- Daily picture: fetched once from HA `/local/labpanel/art.jpg` (`YYYY-MM-DD.jpg` → `.rgb`).
- NAS sync: boot, 06:00, and "no picture for today" → GET `/local/labpanel/cache/index.txt`
  (`<name> <size>` lines), download only missing/changed files, decode them, then prune oldest
  files while the card is > 90 % used (keep ≥ 10 % free). feed host runs `tools/art_sync.py`
  (daily 06:00 Sydney + boot) to copy new NAS `*_320.jpg` files into the HA cache and publish the index.
- Alternation: art page visits alternate today's picture / random cached `.rgb` (never the same
  one twice in a row).
- Your own pictures: `python tools/img2raw.py encode PIC -o D:/art/name.rgb` (decode with
  `tools/img2raw.py decode FILE.rgb`); keep ~60–200 files.
- No-data pages (boot before HA pushes states) show a cached picture instead of `--`.
- The card has 16 GB; "SD CARD USED" reads 0–1 % until thousands of pictures are cached.

## Rendering rules

- Money: under $1000 shows cents as a small 52 px suffix (`$42.71`); $1000 and above drops cents (`$1333`).
- Whole-number temperatures/dew point show no decimal (`20°`); real decimals are kept (`16.6°`).
- Main number 92 px; drops to 76 px then 60 px when the string would exceed 292 px (206 px on
  sunrise/sunset to leave room for the sun icon).
- Stale: value turns grey and an amber `!` shows top-right (daytime 06:00–23:00) when a page's value has not
  changed within its own cadence: AI spend/credits 6 h · AI total used 12 h · temp/feels/humidity/dew 2 h ·
  UV/rain forecast 24 h · pollution 6 h · NAS disk 7 d · NAS temp 2 h · Proxmox mem 30 min · Proxmox CPU
  temp 2 h · EcoFlow 24 h · markets/FX feed older than 2 h. SD used, clock, sunrise, sunset are never stale.
- Trend: markets pages show green ▲ / red ▼ + signed percent at the top-right; a dash means flat/unknown.
- Animation (1.2 s eased intro, 300 ms frames, full 110 kB framebuffer so no tearing):
  - **roll** — AI money pages 0–4: value counts 0 → final.
  - **fill** — pages 5, 8, 11, 13, 15, 17, 18: a 5 px bar at y 153 sweeps 0 → value %.
  - **rise** — pages 6, 7, 9, 10, 12, 14, 16, 23: value settles from 24 px below.
  - **ticker** — pages 19–22: value slides in from the trend side; the arrow pulses twice.
  - **alarm pulse** — any warn/crit value breathes at ~0.9 Hz while the page is in alarm.
  - sunrise rises into place, sunset settles from above; ART is static.
- Greeting icon (2-line occasions only): tree (Xmas), egg (Easter), sparkle (New Year), cake
  (birthday), heart (anniversary), flag (public holidays).
- Button: click = next page · double = page 1 · triple = refresh HA data · hold ≥ 0.6 s = brightness
  ramp (1 %/120 ms, 5–50 %); each new hold reverses direction; bounces off the limits.

## Observations (2026-12-24)

- Weather is deliberately split: local (temp/feels/humidity/dew) and local (UV/rain/
  sunrise/sunset/condition) — owner's choice.
- Update cadence differs strongly: OpenRouter ~10 min, Proxmox seconds, NAS volume days, EcoFlow hours,
  UV/rain forecast a few hours; staleness therefore uses per-sensor thresholds above.
