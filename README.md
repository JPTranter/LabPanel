# LabPanel

A huge-type lab status screen on a **Waveshare ESP32-C6-LCD-1.47** (ESP32-C6FH4, 4 MB flash,
1.47″ 172×320 ST7789, TF slot, RGB LED GPIO8, no touch).

The screen sits about 1 m from the owner's eyes and is read without glasses, so each page
shows **one giant value** under a 32 px label, with a group stripe on the left and 4 group
dwell bars along the bottom. Pages auto-advance every 6 s: 20 data pages + a daily art page.

**What each page shows, its HA entity, thresholds and staleness rules: `docs/METRICS.md`.**

## How the data reaches the panel

```
  feed host "hermes" (always on, feed-host.local)            HA VM 100 (homeassistant.local)             ESP32-C6 panel
  ─────────────────────────────────────────            ─────────────────────────             ──────────────
  /opt/labpanel/tools/feed_markets.py  ── publish ──> /config/www/labpanel/feed.json ──http──> every 5 min
  /opt/labpanel/tools/feed_art.py      ── publish ──> /config/www/labpanel/art.jpg  ──http──> on art page
       │  (also archives full-size to //nas/photo/LabPanel)                                  ▲
       └─ tools/ha_publish.py: ssh root@pve.local → qm guest exec 100 → writes www file       │
  HA sensors (openrouter, weather, nas, proxmox, ecoflow) ─── ESPHome native API (push) ─────┘
```

- **Scheduling lives in feed host**, not on the laptop and not in HA:
  `labpanel-markets.timer` → every 15 min (`systemctl list-timers 'labpanel-*'`),
  `labpanel-art.timer` → `*-*-* 05:40:00 Australia/Sydney` daily, `Persistent=true` (early enough
  for the 06:00 morning briefing on the same Hermes instance, which attaches
  `/opt/labpanel/feed/art.jpg` as the picture of the day alongside its voice note).
- Files on feed host: `/opt/labpanel/tools/` (`feed_markets.py`, `feed_art.py`, `ha_publish.py`),
  state and logs in `/opt/labpanel/feed/`, secrets in `/etc/labpanel.env` (root-only,
  `OPENROUTER_API_KEY`) and `/etc/labpanel-smb.cred` (root-only, NAS account credentials).
- Logs: `journalctl -u labpanel-markets.service` / `-u labpanel-art.service`.
- The laptop only edits sources and flashes firmware. To deploy a script change:
  copy `tools/*.py` to `/opt/labpanel/tools/` on feed host (`pct exec 104` from the PVE host).
- HA supplies the 16 sensor states; it does not generate anything.

## Art

Daily sci-fi landscape, generated with Nano Banana 3 through the OpenRouter Image API
(`aspect_ratio: 16:9`, `1K`; rejected unless ≥ 1000 px wide and 1.55–2.15 w/h), centre-cropped
to 320×172. Wikimedia Commons CC/PD art is the fallback (`--commons` forces it). Every pick is
archived on the NAS at `//nas/photo/LabPanel/` as full-size original + `_320.jpg` + `.json`
sidecar; `feed/art_log.json` records scene, model and cost (~US$0.04 each).

## Hardware

- Display: `mipi_spi` model `WAVESHARE-ESP32-C6-LCD-1.47`, rotation 90 → 320×172.
  SPI: CLK GPIO7, MOSI GPIO6; CS 14, DC 15, RST 21 (built into the model).
- Backlight: GPIO22 via LEDC, 30 % on boot (Waveshare: keep at or below 50 % to avoid panel damage).
- RGB LED on GPIO8: dim group colour (teal AI · sky weather · amber lab · violet markets), red
  pulse on any critical threshold, festive pattern on special days, off 22:00–07:00.
  Ambient level is adjustable live from HA: `number.labpanel_led_level` (0–50 %, default 8 %).
- Button GPIO9 (active low): single = next page, double = page 1, triple = refresh data now.

## Build and flash

```bash
python -m esphome config LabPanel.yaml      # schema check
python -m esphome compile LabPanel.yaml     # ESP-IDF build for ESP32-C6
python -m esphome upload LabPanel.yaml --device labpanel.local   # OTA (DHCP: currently labpanel.local)
```

`secrets.yaml` is local only (gitignored): `wifi_ssid`, `wifi_password`, `api_encryption_key`,
`ota_password`, `ap_password`.

**Private personal dates** (birthdays, anniversary, and the names shown on those pages) are NOT
in this repo. They live in the gitignored config file `personal_dates.h` beside `LabPanel.yaml`:
copy `personal_dates.h.example` to `personal_dates.h` and fill in the month/day/name macros
(`PD_BDAY_A_M/_D/_NAME`, `PD_BDAY_B_M/_D/_NAME`, `PD_ANNIV_M/_D`). Any macro left undefined is
skipped. Never commit `personal_dates.h`; tracked files (`occasion.h`, docs, tools) must stay
free of real dates and names.

## Provenance

- Hardware identified 2026-12-21 from the Waveshare product page, ASIN `B0DHVQYFGM` and a
  read-only flash probe: `ESP32-C6FH4`, 4 MB flash, 172×320 ST7789, no touch (I²C scan:
  no devices), panel has no MISO. The vendor self-test firmware backup is kept at
  `C:/Users/user/esp32c6-probe/factory-backup-4mb.bin` (sha256 `d2104c17…3a8780`).
- Typography: Chakra Petch Bold (SIL OFL 1.1), from `brand/DownunderNinja/fonts/`.
