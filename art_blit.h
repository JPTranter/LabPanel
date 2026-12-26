// Blit a 320x172 RGB565 little-endian raw picture (.rgb on the SD card) onto the display.
// Reads the file row by row through the sd_raw component: no full-frame RAM buffer.
#pragma once

#include <string>
#include <cstdint>

#include "esphome/core/color.h"
#include "esphome/components/display/display.h"
#include "esphome/components/sd_raw/sd_raw.h"
#include "icons.h"

// Backwards-compatible wrappers used from the YAML lambdas.
inline void labpanel_sun_icon(esphome::display::Display &d, int cx, int cy, esphome::Color c, bool dawn) {
  labpanel_icons::sun_icon(d, cx, cy, c, dawn);
}

inline bool labpanel_blit_raw(esphome::display::Display &d, esphome::sd_raw::SdRawComponent *sd,
                              const std::string &name) {
  if (sd == nullptr || name.empty() || !sd->begin_read(name))
    return false;
  uint8_t row[320 * 2];
  bool ok = true;
  for (int y = 0; y < 172; y++) {
    if (sd->read_bytes(row, sizeof(row)) != sizeof(row)) {
      ok = false;
      break;
    }
    for (int x = 0; x < 320; x++) {
      uint16_t v = (uint16_t) (row[2 * x] | (row[2 * x + 1] << 8));
      esphome::Color c((uint8_t) (((v >> 11) & 0x1F) * 255 / 31), (uint8_t) (((v >> 5) & 0x3F) * 255 / 63),
                       (uint8_t) ((v & 0x1F) * 255 / 31));
      d.draw_pixel_at(x, y, c);
    }
  }
  sd->end_read();
  return ok;
}
