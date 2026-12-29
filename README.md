# LabPanel

A huge-type home-lab status screen on a **Waveshare ESP32-C6-LCD-1.47** (ESP32-C6FH4, 4 MB
flash, 1.47″ 172×320 ST7789, microSD slot, RGB status LED, one button, no touch). The screen is
read from about a metre away, without reading glasses, so every page shows **one giant value**
under a 32 px label.

New here? Read the **User guide** first. Everything technical is further down.
Full page-by-page table (value formats, sources, thresholds, staleness rules): **`docs/METRICS.md`**.

---

## User guide

### What you need

| Item | Notes |
|---|---|
| Waveshare ESP32-C6-LCD-1.47 board | 1.47″ 320×172 ST7789, TF slot, RGB LED on GPIO8, button on GPIO9 |
| USB-C cable | power + flashing |
| microSD card (optional) | FAT32, any size (a 16 GB card was used); holds the art cache. The panel mounts it in SPI mode (CLK 7, MOSI 6, MISO 5, CS 4) |
| Home Assistant | the panel gets most values as HA sensor states over the native API |
| A Linux/host box (optional) | runs `tools/feed_markets.py` / `tools/feed_art.py` to publish the extra data (metals, BTC, AUD→USD, air quality, AI budget, daily art) as static files on HA `/config/www/labpanel/` |

### What is on the screen

Pages advance automatically every 6 s, in this order:

| # | Page | Example |
|---|---|---|
| 0 | Clock (date + time) | `FRI 26 DEC` / `11:58:31` |
| 1 | Sunrise (warm colours, NB3 sunrise icon before the label) | `5:57` |
| 2 | Sunset (ember colours, NB3 sunset icon before the label) | `8:42` |
| 3 | Weather type today (word + vector icon) | `SHOWER` |
| 4–9 | AI metrics (6) | see below |
| 10 | Art divider — random cached picture, static | |
| 11–17 | Weather metrics (7) | see below |
| 18 | Art divider | |
| 19–24 | HomeLab metrics (6) | see below |
| 25 | Art divider | |
| 26–30 | Markets metrics (5) | see below |
| 31 | Art — today's full-bleed picture, static | (daily sci-fi landscape) |

Special days insert the greeting at page 1 (and shift the rest by one), making 33 pages.
Art dividers sit between sections; the final page is always today's picture and two pictures are
never shown back to back.

**Metric groups** — the left stripe, the bottom dwell bars and the LED all follow the group:
teal **AI** (6 pages) · sky-blue **WEATHER** (7) · amber **HOMELAB** (6) · violet **MARKETS** (5).

Example metric pages: `AI CREDITS LEFT $34.32` · `AI BUDGET USED 1.2%` · `OUTSIDE TEMP 20°` ·
`UV MAX TODAY 6.5` · `AIR PM2.5 10` (unit drawn as a stacked fraction `mcg` over `m³`) ·
`HOMELAB MEM 78%` · `UPS BATT 99%` · `AUD TO USD 0.6517` · `GOLD $3637` · `BITCOIN 49766`.
Metals (gold/silver/platinum) and most metric pages have a small pixel-art icon in front of the
label text on the top line (generated with Nano Banana 3). Full list in `docs/METRICS.md`.

**How to read a page**

- Huge number = the value; small number right after it = the unit (`%`, `°`, `$`, fraction).
  Whole-number temperatures drop `.0` (`20°`); decimals show when they matter (`16.6°`).
  AI BUDGET USED keeps one decimal but never a trailing `.0`.
- Money under $1000 shows cents (`$42.71`); $1000+ drops them (`$1337`).
- Amber value = warning threshold, red value = critical (it breathes/pulses). Thresholds per
  metric are in `docs/METRICS.md`.
- **Amber `STALE` tag at the top right** = *stale*: that sensor has not reported within its own
  expected cadence (e.g. weather 2 h, market feed 2 h, AI spend 6 h, HomeLab memory 30 min,
  UPS 24 h). The value stays clearly readable in normal white — the tag just says "this is
  the last known value, do not trust it blindly". Markets pages show an amber `!` instead of
  `STALE` because the trend percentage shares that corner. Staleness only appears daytime
  06:00–23:00, so a quiet overnight sensor does not light up the whole night. It is not an error
  in the panel — check the HA sensor behind that page.
- Markets pages show a trend: green ▲ / red ▼ with signed % vs the previous day (or 24 h for BTC);
  a dash means flat/unknown.
- If no data has arrived yet at boot (HA not connected), pages show cached art instead of `--`.
- Percent pages with a bar: the bar colour is the group colour, or warn/crit colour when in
  alarm — UPS battery is green when healthy (≥ 30 %), amber < 30 %, red < 15 %.

**Special days** — a greeting page with its own icon and LED animation appears on: New Year,
Australia Day, Labour Day (VIC), Good Friday, Easter Saturday/Sunday/Monday, ANZAC Day,
King's Birthday (VIC), Melbourne Cup, Christmas, Boxing Day, plus your personal birthdays and
anniversary if configured (see *Private personal dates*).

### The button

One button on GPIO9:

| Action | On a normal page | Inside the Brightness UI |
|---|---|---|
| Click | next page (restarts the 6 s timer) | toggle the selected row (LCD ⇄ LED) |
| Double click | jump to the clock page (page 0) | **save both values and return** to the page |
| Triple click | ask Home Assistant to refresh the data now | ignored |
| Hold (≥ 0.6 s) | **open the Brightness UI** | ramp the selected value in 5 % steps every 220 ms |

### Changing the brightness (Brightness UI)

1. **Hold the button** on any page for about half a second. The `BRIGHTNESS` screen opens with
   two rows. The very first time (and then as a reminder after 1 hour, after 2 hours, and
   thereafter at most once a day) a short help page appears first — `HOLD = CHANGE VALUE`,
   `CLICK = PICK LCD / LED`, `2X CLICK = SAVE + EXIT`; a single click clears it. The schedule is
   stored in flash, so reboots do not reset it.
   - **LCD** — the screen backlight, 0–100 % (Waveshare notes warn that >50 % for long periods can
     stress the panel; the default stays 30 %).
   - **LED** — the RGB status LED brightness, 0–100 %.
2. **Click** to select the row you want (the highlighted row is the one that changes).
3. **Hold** the button: the number steps up or down by 5 % every ~0.2 s while you keep holding
   and stops when you let go. It stops at the extremes (0 % / 100 % — no bounce/wrap); the next
   hold reverses the direction. The screen brightness or the LED changes live as the number moves. Values always snap
   to multiples of 5 % (5, 10, 15 …).
4. While the Brightness UI is open the LED runs a **rainbow breathing cycle** at the LED level
   (even at night), so you can see the LED value change — also while you are editing LCD.
5. **Double click** to save and go back to the pages. Both values are stored in flash and
   restored after a power cycle or reset (30 % LCD and 20 % LED on a fresh device).

### The RGB status LED

Off 22:00–07:00 (outside the Brightness UI). Otherwise it plays a scene per page at your LED
level, with this priority: special-day choreography → critical alert → button flash → HA link
lost → page scene.

- Clock: slow candle-white breath · Sunrise: warm glow swelling · Sunset: ember fading ·
  Weather page: sky-blue wave · **Art: a glow in the average colour of the picture on show**
- AI (teal): breathing; on the AI BUDGET USED page the breath speeds up with budget use
- Weather metrics: slow blue drift · HomeLab (amber): "lub-dub" heartbeat; UPS page shows
  charge colour (green/amber/red) · Markets: violet base tinted by that page's daily trend
  (green shimmer up, red shimmer down, steady violet flat)
- Any critical threshold: red pulse · Special-day events: one animation each, played on the **greeting page and the clock page** (fireworks, green & gold wave, amber breath, violet fade, candle
  flicker, pastel wave, bunny hop, poppy red breathe, purple & gold chase, gold shimmer with turf
  flash, red/green tinsel, red glow with gold sparkle, candle flicker, pink pulse); the other
  pages keep their normal scenes.

### The art page and the microSD card

- Random cached pictures appear between each pair of metric sections (AI → weather → HomeLab → markets), and the final page of the cycle is always the full-bleed picture of the day (320×172); no two pictures are ever shown back to back. The daily picture is downloaded to the card
  and kept in raw RGB565 (`/sd/art/<name>.jpg` + `.rgb`) so the screen can show it instantly and
  without holding it in RAM.
- The panel syncs its cache on boot, at 06:00, and when today's picture is missing: it reads
  `.../local/labpanel/cache/index.txt` from Home Assistant, downloads only new or changed files,
  then prunes the oldest pictures while the card is more than 90 % full (keeps ≥ 10 % free).
- You can add your own pictures: `python tools/img2raw.py encode PIC.jpg -o D:/art/my_pic.rgb`
  then drop the `.rgb` into `art/` on the card. `python tools/img2raw.py decode FILE.rgb` turns
  one back into a PNG, `info` prints its format.
- The card has a 16 GB size in the reference build, so `SD CARD USED` shows the raw size (e.g. `780 KB`) while use is below 0.1 % of the card,
  then percent with one decimal — that is normal.

---

## Technical reference

### How the data reaches the panel

```
  Host / Feed host (always on)                         HA (e.g. homeassistant.local)              ESP32-C6 panel
  ───────────────────────                       ──────────────────────              ──────────────
  tools/feed_markets.py  ── publish ──> /config/www/labpanel/feed.json ──http──> every 5 min
  tools/feed_art.py      ── publish ──> /config/www/labpanel/art.jpg  ──http──> on the art page
  tools/art_sync.py      ── publish ──> /config/www/labpanel/cache/* ──http──> on boot / 06:00
  HA sensors (weather, openrouter, proxmox, nas, ecoflow) ── ESPHome native API (push) ──┘
```

- `tools/feed_markets.py` pulls gold/silver/platinum (gold-api.com), BTC (CoinGecko),
  AUD→USD (frankfurter.app), air PM2.5 (Open-Meteo air-quality API) and the OpenRouter budget
  (`GET /api/v1/auth/key` → `budgets[]`, so a changed limit or interval is picked up on the next
  run) and publishes `feed.json`.
- `tools/feed_art.py` generates the daily sci-fi picture with Nano Banana 3 via OpenRouter
  (`aspect_ratio: 16:9`, `1K`, rejected unless ≥ 1000 px and 1.55–2.15 w/h), crops to 320×172,
  archives the original + `_320.jpg` + JSON sidecar on the NAS (`//nas/photo/LabPanel/`)
  and falls back to Wikimedia Commons CC/PD art (`--commons` forces it). Cost ≈ US$0.04 each.
- `tools/art_sync.py` lists the NAS art folder (smbclient) and copies new/changed `*_320.jpg`
  files to HA `/local/labpanel/cache/` with an `index.txt`.
- Scheduling (systemd timers on the CT in the reference build):
  `labpanel-markets.timer` every 15 min · `labpanel-art.timer` daily 05:40 Australia/Sydney ·
  `labpanel-art_sync.timer` daily 06:00 + 3 min after boot. All `Persistent=true`.
- Deploy a script change: copy `tools/*.py` to `/opt/labpanel/tools/` on the feed host, and the
  systemd unit files to `/etc/systemd/system/` then `systemctl daemon-reload`.
- Secrets live on the CT in `/etc/labpanel.env` (`OPENROUTER_API_KEY`) and
  `/etc/labpanel-smb.cred` (NAS account, root-only).
- Logs: `journalctl -u labpanel-markets.service` / `-u labpanel-art.service`.

### Hardware pins and display

- Display: `mipi_spi` model `WAVESHARE-ESP32-C6-LCD-1.47`, rotation 90 → 320×172.
  SPI: CLK GPIO7, MOSI GPIO6, MISO GPIO5 (SD card is shared on the same bus), CS GPIO14,
  DC GPIO15, RST GPIO21.
- Backlight: GPIO22 via LEDC, 0–100 % (default 30 %, restored from flash). Waveshare warns that
  >50 % for long periods can stress the panel.
- RGB LED: WS2812 on GPIO8 — **RGB colour order** (`rgb_order: RGB`; the usual GRB setting makes
  red scenes show green on this board).
- Button: GPIO9 active-low (filtered 15 ms).
- microSD: SPI mode, CS GPIO4; FAT long filenames + VFS directory support enabled in
  `sdkconfig_options` (ESPHome disables both by default; without them `stat/mkdir/readdir`
  fail with ENOTSUP even though the card mounts).

### Fonts and icons

- Chakra Petch Bold (SIL OFL 1.1) — sizes 92/76/60 px value, 52 px unit, 44/38 px greeting,
  32/24 px label. The font has no `µ` glyph: the air-quality unit is drawn as a stacked
  `mcg` / `m³` fraction instead.
- Weather type uses vector primitives drawn in `icons.h` (all BoM icon descriptors mapped); sunrise and sunset use NB3 sprites.
- Greeting icons and metric corner icons are **Nano Banana 3 pixel-art sprites** stored as
  RGB565 arrays: `icons_pixel.h` (14 occasions, 44×44), `icons_metal.h` (gold/silver/platinum,
  36×36), `icons_page.h` (metric page labels, 36×36). Regenerate with
  `python tools/gen_occasion_icons.py`, `tools/gen_metal_icons.py`, `tools/gen_page_icons.py`
  (`--force` all, `--only <key>` one). Sprites are tracked in `tools/occ_icons/`,
  `tools/metal_icons/`, `tools/page_icons/`; the 1K sources stay local and gitignored.

### Build and flash

```bash
python -m esphome config LabPanel.yaml      # schema check
python -m esphome compile LabPanel.yaml     # ESP-IDF build for ESP32-C6
python -m esphome upload LabPanel.yaml --device labpanel.local   # OTA (or a serial port)
```

On Windows with ESP-IDF installed under `C:\eidf`:

```bash
unset MSYSTEM MSYSTEM_PREFIX MSYSTEM_CHOST MINGW_PREFIX MINGW_CHOST MINGW_PACKAGE_PREFIX
export ESPHOME_ESP_IDF_PREFIX='C:\eidf'
python -m esphome compile LabPanel.yaml
```

ESPHome does not track `includes:` files for incremental builds: after editing `occasion.h`,
`icons*.h` or `art_blit.h`, run `python -m esphome clean LabPanel.yaml` (or touch
`LabPanel.yaml`) and compile again.

### Local configuration (never committed)

- `secrets.yaml` (gitignored — copy `secrets.yaml.example`): Wi-Fi and OTA/API keys, the HA
  `ha_base` host:port for static files, and the Home Assistant `ent_*` entity ids for every page.
- **Private personal dates and names** (birthdays, anniversary): NOT in this repo. They live in
  the gitignored `personal_dates.h` beside `LabPanel.yaml` — copy `personal_dates.h.example`
  and fill in the month/day/name macros (`PD_BDAY_A_M/_D/_NAME`, `PD_BDAY_B_M/_D/_NAME`,
  `PD_ANNIV_M/_D`). Any undefined macro is skipped. Tracked files must stay free of real dates
  and names; git history was scrubbed for this once.

### Home Assistant entities used

Values arrive as HA sensor states (native API push) or as feed JSON (markets, air, AI budget).
See `docs/METRICS.md` for the exact entity id per page. The panel also exposes its own controls
to HA: `light.labpanel_backlight`, `number.labpanel_led_level` (0–100), the button binary
sensor and the usual ESPHome diagnostics.

### Project layout

| Path | Purpose |
|---|---|
| `LabPanel.yaml` | the whole firmware (display lambda, pages, animations, LED scenes, button, SD sync) |
| `occasion.h` | special-day calendar logic (no private data) |
| `personal_dates.h.example` | template for the private dates file |
| `icons.h`, `icons_pixel.h`, `icons_metal.h`, `icons_page.h` | vector icons + NB3 sprite arrays |
| `art_blit.h` | raw RGB565 art row-streaming blit |
| `components/sd_raw/` | SD mount, JPEG→RGB565 decode, file list, avg colour, prune, used % |
| `tools/feed_markets.py`, `feed_art.py`, `art_sync.py`, `ha_publish.py` | host-side feeds |
| `tools/img2raw.py` | standalone JPEG ↔ RGB565 converter (`encode` / `decode` / `info`) |
| `tools/gen_*_icons.py` | NB3 sprite generators and header writers |
| `docs/METRICS.md` | every page: source, format, thresholds, stale limits, animations, LED scenes |
| `docs/lessons/LESSONS_LEARNT.md` | project lessons: BoM sources, UTC timestamps, enclosure/drawing rules |
| `hardware/` | reference photos/dimensions of the board |
| `feed/` | local state/output of the feed scripts (gitignored) |

### Provenance

- Hardware identified 2026-12-21 from the Waveshare product page, ASIN `B0DHVQYFGM` and a
  read-only flash probe: ESP32-C6FH4, 4 MB flash, 172×320 ST7789, no touch (I²C scan found no
  devices), panel has no MISO. Vendor self-test firmware backup kept outside the repo
  (`esp32c6-probe/factory-backup-4mb.bin`).
- Typography: Chakra Petch Bold (SIL OFL 1.1).
