# LabPanel — lessons learnt

Project-specific lessons, kept as short rules. Add a lesson when a bug or a design correction
has cost real time.

## Firmware / data sources

1. **HA BoM timestamp sensors are UTC ISO 8601, not local time.** The BoM sunrise/sunset
   entities arrive as e.g. `2026-12-28T18:58:10+00:00`; slicing `HH:MM` after the `T` showed
   18:58 / 09:44 on the panel. Normalise with the stamp's own offset, then add the panel's
   current local offset computed from `now` vs `gmtime` (DST-safe: +660 min AEDT, +600 AEST).
2. **The BoM is the gold standard for weather and UV, and it is available in HA.** Use the BoM
   integration entities (`sensor.burwood_east_uv_max_index_0` = the value on the BoM website,
   `…astronomical_sunrise_time_0` / `…sunset_time_0`). Do not replace BoM with Open-Meteo as the
   primary source — the owner checks the BoM site.
3. **Know what a UV figure means.** BoM's forecast UV index is clear-sky (potential peak; 13
   today); Open-Meteo `uv_index_max` is cloud-adjusted (7.5 under 92 % cloud). Showing both is
   honest: page 11 shows BoM big and `/ 7.5` (sky) small; the Open-Meteo value stays as fallback.
4. **No trailing ".0" anywhere — including suffixes.** The main UV value stripped it but the
   `/ %.1f` sky suffix printed `/ 8.0`; apply the whole-number check to every formatted number
   (`deg1` rule).
5. **A top-right badge needs reserved label width.** Drawing the air-quality rating (GOOD ≤ 12
   green, FAIR ≤ 35 amber, POOR > 35 red µg/m³) at the top-right overlapped the AIR PM2.5 label.
   Reserve space in `max_right` for that page so the label drops to the 24 px face, and anchor
   the badge flush right (`x = 314`) with the coloured dot left of the text; hide it while STALE
   is shown.
6. **HA numeric sensors belong in the `sensor:` block, text timestamps in `text_sensor:`.** A
   `text_sensor` state is a `std::string` and fails `?:` type checks against a float.

## Enclosure / hardware

7. **The vendor mechanical drawing in `hardware/` is the spec; read each dimension's arrows.**
   PCB is **20.32 × 36.37 × 1.15**; LCD glass **19.39 × 36.28 × 1.45**; active area
   **17.39 × 32.35**; perspex backing slab **2.5**; brass standoffs **2.5** (4× M2.00-2.5H)
   behind the PCB. 5.10 = PCB + perspex + LCD; 7.60 − 5.10 = 2.50 standoffs. The 36.28 LCD and
   36.37 PCB differ by <0.1 mm — easy to swap.
8. **Standoffs are not symmetric.** Far pair 13.28 mm apart (drawing), USB-end pair ~16.2 mm
   (scaled), 2.4 mm in from both short edges; PCB has rounded corners r ≈ 2.2.
9. **Buttons are right-angle tactiles on the PCB back at the two long sides**, nubs pointing
   180° apart out the sides (BOOT left, RST right, ~7.3 mm from the USB end). BOOT gets a
   flexible pod pad (U-cut slots), RST a Ø1.8 pinhole tab; never put these in the back plate.
10. **0.4 mm nozzle, 2 lines on walls/top/bottom = 0.8 mm everywhere.** Two-part design is
    simplest: one wrap-around `top` with a 0.8 mm lip on the LCD border (window on the active
    area, button pods + USB/FPC mouths on it) and a flat 0.8 mm `back` plate pushed in from the
    rear, recessed 0.2 mm, ~0.075 mm/side for friction fit (PETG shrinks 0.2–0.4 %).
11. **White PETG is the LED diffuser — no hole.** The owner rejected the side aperture; white
    PETG lets the WS2812 glow through the 0.8 mm wall. Dark filament blocks it; if dark is used,
    bore Ø3 mm cleanly through every shell the ray crosses.
12. **Photo overlay calibration must use the board outline, not a guessed internal pattern.**
    Rectify the back photo to the 20.32 × 36.37 outline (4 standoff fiducials mapped to model
    coordinates); if cork/background shows inside the model PCB, the fiducials are wrong.
13. **When part count / stack / wall rules change, rewrite the sculta enclosure from scratch.**
    Patching a stale multi-revision file leaves old constants and produces obscure
    `SCULTA_BOOLEAN_APPROXIMATE` errors; a clean parameterised script evals in one pass.
