# LabPanel

A huge-type lab status screen on a **Waveshare ESP32-C6-LCD-1.47** (ESP32-C6FH4, 4 MB flash,
1.47″ 172×320 ST7789, TF slot, RGB LED GPIO8, no touch).

The screen sits about 1 m from the owner's eyes and is read without glasses, so each page
shows **one giant value**: 93 px ChakraPetch Bold (~30 arcmin at 1 m) under a 38 px label,
with a segmented position indicator along the bottom. Pages auto-advance every 6 s.

## Pages (16, 6 s each)

| # | Label | Source (Home Assistant entity) |
|---|---|---|
| 1 | CREDITS LEFT | `sensor.openrouter_credits_remaining` |
| 2 | TODAY | `sensor.openrouter_spend_day` |
| 3 | HOUR | `sensor.openrouter_spend_hour` |
| 4 | WEEK | `sensor.openrouter_spend_week` |
| 5 | MONTH | `sensor.openrouter_spend_month` |
| 6 | LIFETIME USED | `sensor.openrouter_usage_total` ÷ `total_credits` attribute |
| 7 | OUTSIDE | `sensor.local_temp` |
| 8 | FEELS LIKE | `sensor.local_temp_feels_like` |
| 9 | HUMIDITY | `sensor.local_humidity` |
| 10 | UV INDEX | `sensor.ha_weather_local_uv_max_index_0` |
| 11 | RAIN CHANCE | `sensor.ha_weather_local_rain_chance_0` |
| 12 | NAS USED | `sensor.nas_volume_1_volume_used` |
| 13 | NAS TEMP | `sensor.nas_temperature` |
| 14 | PVE MEM USED | `sensor.homelab_memory_used` |
| 15 | PVE CPU TEMP | `sensor.homelab_cpu_temp` |
| 16 | ECOFLOW | `sensor.ups_battery_level` |

Values are pushed from Home Assistant over the ESPHome native API (`homeassistant` sensor
platform). The board holds no HA token — only Wi-Fi credentials in the gitignored
`secrets.yaml`. HA refreshes the OpenRouter sensors every 10 min, 06:00–23:59 Sydney; the
board shows the last value meanwhile.

## Hardware

- Display: `mipi_spi` model `WAVESHARE-ESP32-C6-LCD-1.47`, rotation 90 → 320×172.
  SPI: CLK GPIO7, MOSI GPIO6; CS 14, DC 15, RST 21 (built into the model).
- Backlight: GPIO22 via LEDC at 50 % (Waveshare: keep at or below 50 % to avoid panel damage).
- RGB LED on GPIO8 — not used yet.

## Build and flash

```bash
python -m esphome config LabPanel.yaml      # schema check
python -m esphome compile LabPanel.yaml     # ESP-IDF build for ESP32-C6
python -m esphome upload LabPanel.yaml --device COM5
```

`secrets.yaml` is local only (gitignored). Copy the keys from `secrets.yaml` on another
checkout or recreate them: `wifi_ssid`, `wifi_password` (from the HA ESPHome addon),
`api_encryption_key` (base64, 32 bytes), `ota_password`, `ap_password`.

## Provenance

- Hardware identified 2026-12-21 from the Waveshare product page, ASIN `B0DHVQYFGM` and a
  read-only flash probe: `ESP32-C6FH4`, 4 MB flash, 172×320 ST7789, no touch (I²C scan:
  no devices), panel has no MISO. The vendor self-test firmware backup is kept at
  `C:/Users/user/esp32c6-probe/factory-backup-4mb.bin` (sha256 `d2104c17…3a8780`).
- Typography: Chakra Petch Bold (SIL OFL 1.1), from `brand/DownunderNinja/fonts/`.
