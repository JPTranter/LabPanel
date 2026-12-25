# LabPanel — what every page shows

Reviewed 2026-12-24 against live Home Assistant states. 21 pages, 6 s each (art page last).
Group = left stripe colour and bottom bar: teal **AI**, sky **WEATHER**, amber **LAB**, violet **MARKETS**.

| # | Group | Label | Value | Source | Represents | Stale / colour rules |
|---|-------|-------|-------|--------|------------|----------------------|
| 0 | AI | AI CREDITS LEFT | `$34.32` | `sensor.openrouter_credits_remaining` | OpenRouter prepaid balance left (out of 505 USD total, `total_credits` attribute) | amber < $20, red < $10 |
| 1 | AI | AI SPEND TODAY | `$0.15` | `sensor.openrouter_spend_day` | OpenRouter spend today | — |
| 2 | AI | AI SPEND HOUR | `$0.09` | `sensor.openrouter_spend_hour` | OpenRouter spend this hour | — |
| 3 | AI | AI SPEND WEEK | `$1.56` | `sensor.openrouter_spend_week` | OpenRouter spend this week | — |
| 4 | AI | AI SPEND MONTH | `$47.90` | `sensor.openrouter_spend_month` | OpenRouter spend this month | — |
| 5 | AI | AI TOTAL USED | `93%` | `usage_total / total_credits` | Lifetime share of the prepaid balance used | amber ≥ 90 % |
| 6 | WEATHER | OUTSIDE TEMP | `16.6°` | `sensor.local_temp` | Current outside temperature | — |
| 7 | WEATHER | FEELS LIKE | `12.8°` | `sensor.local_temp_feels_like` | Apparent temperature | — |
| 8 | WEATHER | HUMIDITY | `66%` | `sensor.local_humidity` | Relative humidity | — |
| 9 | WEATHER | UV INDEX | `12` | `sensor.ha_weather_local_uv_max_index_0` | Today's forecast maximum UV index | amber ≥ 8, red ≥ 11 |
| 10 | WEATHER | RAIN CHANCE | `69%` | `sensor.ha_weather_local_rain_chance_0` | Forecast chance of rain today | — |
| 11 | LAB | NAS DISK USED | `62%` | `sensor.nas_volume_1_volume_used` | nas main volume used | amber ≥ 85 %, red ≥ 92 % |
| 12 | LAB | NAS TEMP | `52°` | `sensor.nas_temperature` | nas chassis/drive temperature | amber ≥ 55 °C |
| 13 | LAB | PROXMOX MEM | `78%` | `sensor.homelab_memory_used` | Proxmox host memory used | amber ≥ 85 %, red ≥ 92 % |
| 14 | LAB | PROXMOX CPU | `37°` | `sensor.homelab_cpu_temp` | Proxmox host CPU temperature | amber ≥ 70 °C, red ≥ 80 °C |
| 15 | LAB | ECOFLOW BATT | `99%` | `sensor.ecoflow_river_3_plus_…_charge_level` | EcoFlow River 3 Plus battery charge | amber < 30 %, red < 15 % |
| 16 | MARKETS | GOLD | `$3642` | gold-api.com XAU | Gold spot price, USD per troy ounce | trend vs previous day |
| 17 | MARKETS | SILVER | `$43` | gold-api.com XAG | Silver spot price, USD per ounce | trend vs previous day |
| 18 | MARKETS | PLATINUM | `$1333` | gold-api.com XPT | Platinum spot price, USD per ounce | trend vs previous day |
| 19 | MARKETS | BITCOIN | `$45593` | CoinGecko `bitcoin/usd` | Bitcoin price, USD | 24 h change from CoinGecko |
| 20 | ART | — | picture | Generated daily (Nano Banana 3 via OpenRouter, ~$0.04) with Wikimedia Commons CC/PD fallback | Daily sci-fi landscape (water, mountains, planets, cities, flying cars), 12 scene prompts; `feed/art_log.json` keeps the cost log | 6 s dwell, no bars; generated via the OpenRouter Image API with `aspect_ratio: 16:9` and a 1.55–2.15 width/height check (non-landscape results rejected and retried); every pick is archived full-size to `\nas\photo\LabPanel\` (original + `_320.jpg` + `.json` sidecar); `--commons` forces the free path |

## Rendering rules

- Money: under $1000 shows cents as a small 52 px suffix (`$42.71`); $1000 and above drops cents (`$1333`).
- Main number 92 px; drops to 76 px then 60 px when the string would exceed 292 px.
- Degrees stay in the main text (`36.8°`); `%` is the small suffix.
- Stale: value turns grey and an amber `!` shows top-right (daytime 06:00–23:00) when a page's value has not
  changed within its own cadence, chosen from observed behaviour:
  AI spend/credits 6 h · AI total used 12 h · temp/feels/humidity 2 h · UV/rain forecast 24 h ·
  NAS disk 7 d · NAS temp 2 h · Proxmox mem 30 min · Proxmox CPU temp 2 h · EcoFlow 24 h ·
  markets feed older than 2 h. Each sensor stamps its own last-change time on the device.
- Trend: violet pages show green ▲ / red ▼ + signed percent at the top-right; a dash means flat/unknown.
- Animation — only inside ONE band (top = rows 0–85, bottom = rows 86–171); the display has a
  2-band buffer (`buffer_size: 50%`, 55 kB) and no full framebuffer, so anything that changes
  pixels across the row-86 seam (the 92 px value, the label, the stripe) is visibly torn and is
  therefore never animated. Intro is 1.2 s eased, 300 ms frames; ART is static.
  - **underline sweep** — pages 0–4 (AI money): accent rule under the label (y 46) sweeps 16 → 304.
  - **fill sweep** — pages 5, 8, 10, 11, 13, 15 (percentages): a 5 px bar at y 153 sweeps 0 → value %.
  - **arrow pulse** — pages 16–19 (markets): the trend arrow grows about its centre twice on entry.
  - **dwell bars** — the active group bar fills over the 6 s page (all data pages).
  - Threshold alerts stay colour-only on the value; the RGB LED does the pulsing (red on critical).
  - Measured draw cost on the C6 (6-band default buffer): ~160 ms per full frame on a data page,
    ~500 ms on the ART page; with `buffer_size: 50%` the lambda runs twice per frame instead of six
    times (~65 ms data page, ~166 ms art page). The art page is not redrawn on the 600 ms dwell tick.
- Art page: the picture is prefetched one page early (at page 18) so it is loaded on arrival; the
  buffer is released again on leaving the art page (110 kB frame on a ~140 kB free heap).

## Observations (2026-12-24)

- Weather is deliberately split: local (temp/feels/humidity) and local (UV/rain) — owner's choice.
- Update cadence differs strongly: OpenRouter ~10 min, Proxmox seconds, NAS volume days, EcoFlow hours,
  UV/rain forecast a few hours; staleness therefore uses per-sensor thresholds above.
