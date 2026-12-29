# LabPanel — what every page shows

Reviewed 2026-12-26 (4th pass). 24 metrics, 32 pages, 6 s each (33 on a special day). Layout in `layout.h`:
0 clock · [1 greeting on special days] · sunrise · sunset · weather · AI (6) · **ART** · weather (7)
· **ART** · HomeLab (6) · **ART** · markets (5) · **ART (today's picture)**.
Art dividers sit between sections; each shows a random cached picture that is not the previous one
and not today's picture; art pages are never adjacent; the final page is always today's picture.
Boot order: 0 clock (date + `HH:MM`:SS) · 1 greeting on a special day only (with occasion icon) ·
sunrise · sunset (`HH:MM` + sun icon) · weather type (word + icon from
`<weather text entity>`) · 25 metrics (0–24 below) · ART last.
Group = left stripe colour and bottom bar: teal **AI** (0–6), sky **WEATHER** (7–13), amber
**HOMELAB** (14–19), violet **MARKETS** (20–24).

| # | Group | Label | Value | Source | Represents | Stale / colour rules |
|---|-------|-------|-------|--------|------------|----------------------|
| 0 | AI | AI CREDITS LEFT | `$34.32` | `sensor.openrouter_credits_remaining` | OpenRouter prepaid balance left | amber < $20, red < $10 |
| 1 | AI | AI SPEND TODAY | `$0.15` | `sensor.openrouter_spend_day` | OpenRouter spend today | — |
| 2 | AI | AI SPEND HOUR | `$0.09` | `sensor.openrouter_spend_hour` | OpenRouter spend this hour | — |
| 3 | AI | AI SPEND WEEK | `$1.56` | `sensor.openrouter_spend_week` | OpenRouter spend this week | — |
| 4 | AI | AI SPEND MONTH | `$47.90` | `sensor.openrouter_spend_month` | OpenRouter spend this month | — |
| 6 | AI | AI BUDGET USED | `1.2%` | feed `aibudget.pct` — OpenRouter `GET /api/v1/auth/key` → `budgets[]` (workspace scope, live limit + reset interval) | % of the current OpenRouter budget used (e.g. $10/day; a changed limit or duration is picked up on the next 15 min feed); one decimal, never a trailing `.0` (5.0 → `5%`) | amber ≥ 80 %, red ≥ 100 %; feed > 6 h stale |
| 7 | WEATHER | OUTSIDE TEMP | `20°` | `<outside temp entity>` | Outside temperature | — |
| 8 | WEATHER | FEELS LIKE | `12.8°` | `<feels-like entity>` | Apparent temperature | — |
| 9 | WEATHER | HUMIDITY | `66%` | `<humidity entity>` | Relative humidity | — |
| 10 | WEATHER | DEW POINT | `12.5°` | `<dew-point entity>` | Dew point (°C) | — |
| 11 | WEATHER | UV BOM/SKY MAX | `13` `/ 7.5` | main: HA BoM sensor `${ent_uv}` (`sensor.burwood_east_uv_max_index_0`, value on the BoM website, clear-sky); suffix: feed `uv.max` (Open-Meteo cloud-adjusted sky value); main falls back to sky if HA has no state | Both UV forecast peaks on one page: BoM (gold standard) big, cloud-adjusted sky value small after the slash | amber ≥ 8, red ≥ 11 on the main value; sensor updated daily |
| 12 | WEATHER | RAIN CHANCE | `69%` | `<rain chance entity>` | Forecast chance of rain today | — |
| 13 | WEATHER | AIR PM2.5 | `10` + stacked fraction `mcg/m³` | feed `air.pm25` (Open-Meteo air-quality API, configured location) | Fine-particle (PM2.5) concentration, microgram per cubic metre. No grass/tree pollen for Australia (CAMS pollen is Europe-only). Unit drawn as a two-line fraction (mcg over a bar over m³) beside the value; the font has no µ glyph so mcg = µg. Top-right rating badge with coloured dot: GOOD ≤ 12 (green, WHO 24 h guideline), FAIR 12–35 (amber), POOR > 35 (red, WHO interim-24 h / EPA moderate boundary); badge hidden while STALE is shown | amber ≥ 25, red ≥ 55 (WHO/EPA breakpoints); feed > 6 h stale |
| 14 | HOMELAB | NAS DISK USED | `62%` | `sensor.nas_volume_used` | nas main volume used | amber ≥ 85 %, red ≥ 92 % |
| 15 | HOMELAB | NAS TEMP | `52°` | `sensor.nas_temperature` | nas chassis/drive temperature | amber ≥ 55 °C |
| 16 | HOMELAB | HOMELAB MEM | `78%` | `<mem used entity>` | Home-lab host (Proxmox) memory used | amber ≥ 85 %, red ≥ 92 % |
| 17 | HOMELAB | HOMELAB CPU | `37°` | `<cpu temp entity>` | Home-lab host CPU temperature | amber ≥ 70 °C, red ≥ 80 °C |
| 18 | HOMELAB | UPS BATT | `99%` | any HA battery-charge sensor of a UPS / battery backup (reference build: `sensor.ecoflow_river_3_plus_…_charge_level`) | Battery charge of the UPS / backup supply | bar: green ≥ 30 %, amber < 30 %, red < 15 % |
| 19 | HOMELAB | SD CARD USED | `780 KB` / `0.5%` | `sd_raw` component (esp_vfs_fat_info used/total) | Share of the SD card used by the art cache. Below 0.1 % the raw used size is shown in KB/MB (a few pictures are ~0.005 % of a 16 GB card); otherwise percent with one decimal, no trailing `.0` | amber ≥ 90 %; never stale |
| 20 | MARKETS | AUD TO USD | `0.6517` | feed `fx` (frankfurter.app `from=AUD&to=USD`, ECB) | 1 AUD in USD, 4 decimals; other pages stay USD | trend arrow vs previous day (feed `fx.d`), same as BTC; first day d = 0 |
| 21 | MARKETS | GOLD | `$3637` | feed `gold` (gold-api.com XAU) | Gold spot, USD/oz; NB3 gold-bar sprite beside the label | trend arrow |
| 22 | MARKETS | SILVER | `$43` | feed `silver` (gold-api.com XAG) | Silver spot, USD/oz; NB3 silver-bar sprite beside the label | trend arrow |
| 23 | MARKETS | PLATINUM | `$1385` | feed `platinum` (gold-api.com XPT) | Platinum spot, USD/oz; NB3 platinum-bar sprite beside the label; 24 px label face so it clears the trend text | trend arrow |
| 24 | MARKETS | BITCOIN | `49766` | feed `btc` (CoinGecko) | Bitcoin price, USD | 24 h change, trend arrow |
| between sections | ART dividers (3) | — | picture | SD-card raw cache synced from NAS via HA `/local/labpanel/cache/` | Random cached picture different from the previous one; one between each section | 6 s dwell, static |
| final page | ART | — | picture | today's cached picture (`YYYY-MM-DD.rgb`, downloaded via HA `/local/labpanel/art.jpg` if missing) | Always today's picture | 6 s dwell, static |

## RGB status LED behaviour

The LED (GPIO8) is off 22:00–07:00 and otherwise plays a scene per page at the user LED level,
with this priority: special-day choreography → critical alert → refresh/tap flash → HA link lost →
page scene.

Page scenes: clock = slow candle-white breath · sunrise = warm glow swelling · sunset = ember
fading · sunrise page = 18 s cycle deep-blue pre-dawn → warming red → settles orange · sunset page = 18 s cycle ember orange → rose → settles dark purple · weather page = drifting sky-blue wave · **art = glow in the average colour of the picture
on show** · AI (teal) = breathing, and on AI BUDGET USED the breath speeds up with budget use
(6 s period at 0 % → 1.5 s at 100 %) · weather metrics = slow blue drift, phase per page ·
HomeLab (amber) = "lub-dub" heartbeat, UPS page shows charge colour (green/amber/red) ·
markets = violet base tinted by the page's daily trend (green shimmer up, red down, violet flat).

Special-day choreography (one animation per event, shown on the greeting page and clock page; art pages glow in the picture average colour, metric pages keep their group scenes): New Year = firework burst hopping colours ·
Australia Day = green/gold wave · Labour Day = amber calm breath · Good Friday = dim violet slow
fade · Easter Saturday = candle flicker · Easter Sunday = pastel wave · Easter Monday = lilac
hop-hop-pause · ANZAC = solemn deep poppy-red breathe · King's Birthday = purple/gold chase ·
Melbourne Cup = gold shimmer with turf-green flash · Christmas = red/green tinsel alternation ·
Boxing Day = red glow with gold sparkle · birthdays = candle flicker · anniversary = pink pulse.

While the Brightness UI is open the LED ignores the night window and the page scene and always
runs a rainbow breathing cycle at the LED level, so the LED value change is visible even when
editing LCD. Scene brightness envelopes run 35–100 % of the set LED level; the LED default is
20 % (raise it in the Brightness UI — max 50 %).

Brightness editing snaps every step to the nearest multiple of 5 % (LCD 0–100 %, LED 0–100 %);
holding stops at the extremes and each new hold reverses direction.

## Values that survive a reboot

- Brightness: `g_bl` is a flash-restored global; boot turns the backlight on at the restored level
  (first boot 30 %).
- AI credits / spend today / hour / week / month / total used / budget %: each value is saved to
  flash when HA pushes it and shown after a reboot until a fresh state arrives (never `$0.00`
  or `--` in between).
- Percent values are whole numbers except AI BUDGET USED, which shows one decimal (1.2 %) and
  drops the decimal when it is exactly whole (5 %).

## Art cache (SD card)

- `/sd/art/<name>.jpg` (~20 kB) + `<name>.rgb` (320×172 RGB565 LE, 110 kB, decoded by JPEGDEC on
  the panel; the screen draws the `.rgb`).
- Daily picture from HA `/local/labpanel/art.jpg`; NAS sync from `/local/labpanel/cache/index.txt`
  on boot, 06:00, or when today's picture is missing (missing/changed files only, then prune
  oldest while > 90 % used). the feed host `tools/art_sync.py` (daily 06:00 Sydney + boot) copies new
  NAS `*_320.jpg` files into the HA cache and publishes the index.
- The card has 16 GB; "SD CARD USED" reads 0–1 % until thousands of pictures are cached.

## Rendering rules

- Money: under $1000 shows cents as a small 52 px suffix; $1000+ drops cents.
- Whole-number temperatures/dew point show no decimal (`20°`); real decimals are kept.
- Main number 92 px, stepping down to 76 then 60 px to fit 292 px.
- Stale: the value stays in its normal colour (fully readable) and an amber `STALE` tag shows at
  the top-right (markets show amber `!` because the trend % shares the corner); shown daytime
  06:00–23:00 only, when a page has not heard from its sensor within the sensor's own cadence:
  AI spend/credits 6 h · AI total used 12 h · AI budget 6 h · temp/feels/humidity/dew 2 h ·
  UV 6 h · rain 24 h · air PM2.5 6 h · NAS disk 7 d · NAS temp 2 h · HomeLab mem 30 min · HomeLab CPU temp
  2 h · UPS 24 h · markets/FX feed > 2 h. SD used, clock, sunrise, sunset never stale.
  (Each `on_value` stamps `g_seen[metric index]` — keep those indices in step with the metric
  numbering; a mismatch makes a page permanently stale.)
- Trend: markets ▲/▼ + signed percent top-right.
- Animation (1.2 s eased intro, full framebuffer): roll (AI money 0–4) · fill (5, 6, 9, 12, 14, 16,
  18, 19 — bar colour = group accent, warn/crit colour, or UPS battery green/amber/red) · rise
  (7, 8, 10, 11, 13, 15, 17, 24) · ticker (20–23) · alarm pulse.
- Metric icons (most metric pages, 36×36 placed in front of the label text at the top-left,
  vertically centred on the label; long labels switch to the 24 px face to clear the trend
  text / `!`; NB3 sprites
  in `icons_page.h`, `tools/gen_page_icons.py`, sprites in `tools/page_icons/`): credits = coin
  stack · day = desk calendar · hour = stopwatch · week = calendar week · month = calendar with
  circled day · total used = battery gauge · budget = speedometer · temp = thermometer + sun ·
  feels = thermometer + heat glow · humidity = water drop · dew point = drop on leaf · UV = sun ·
  rain = cloud + rain · air = air swirl · NAS disk = hard drive · NAS temp = drive + thermometer ·
  HomeLab mem = RAM stick · HomeLab CPU = microchip · UPS = power unit · SD = SD card ·
  AUD/USD = two currency coins with exchange arrows · Bitcoin = golden B coin. Metal pages carry
  their own sprite at the top-left (see below); other pages have no corner icon.
- Special-day icons are **Nano Banana 3 pixel-art sprites** (44×44 RGB565 in `icons_pixel.h`,
  14 sprites; regenerate with `python tools/gen_occasion_icons.py [--force] [--only key]`; sprites
  in `tools/occ_icons/`, 1K sources gitignored in `tools/icon_src/`), one per occasion, tied to its
  history: New Year = fireworks burst ·
  Australia Day = Australian flag (26 Jan 1788 First Fleet, national day) · Labour Day = hard hat
  (1856 eight-hour-day movement) · Good Friday = cross · Easter Saturday = paschal candle ·
  Easter Sunday = egg · Easter Monday = bunny · ANZAC Day = red poppy (remembrance) ·
  King's Birthday = crown · Melbourne Cup = gold trophy ("race that stops a nation") ·
  Christmas = tree · Boxing Day = gift box (the "Christmas box" of 26 Dec) · birthday = cake ·
  anniversary = heart. Every greeting shows its icon above the text: 2-line greetings use the
  44 px face, 3-line greetings (Australia Day, King's Birthday, Melbourne Cup, birthdays) use the
  38 px face with a tighter 38 px step so icon + 3 lines fit the 172 px panel.
- Brightness UI help: shown on the first open, then suppressed for 1 h, then 2 h, then at most
  once a day thereafter (count + last-show epoch are flash-restored); a single click clears the
  help without changing the selection.
- Button: click = next page · double = page 1 · triple = refresh HA data · hold ≥ 0.6 s (any page)
  = open the **Brightness UI**: two rows, LCD (screen backlight 0–100 %) and LED (RGB status LED
  level 0–100 %). In the UI: click toggles the selected row · hold ramps the selected value up or
  down in 5 % steps every 220 ms (direction flips on each new hold, bounces at the limits; the
  display or LED changes live) · double click saves (both values are restore_value stores in
  flash) and returns to the running page. Page advance and dwell animations pause while the UI is
  open.
