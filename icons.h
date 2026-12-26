// Vector icons for LabPanel (display primitives only: no icon font dependency).
//   - labpanel_sun_icon()       sunrise / sunset page icon
//   - labpanel_weather_icon()   today's weather type icon (sun, clouds, shower, rain, storm, wind, fog, snow, frost, hail)
//   - labpanel_occasion_icon()  greeting page icon (tree, egg, sparkle, cake, heart, flag)
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "esphome/core/color.h"
#include "esphome/components/display/display.h"

namespace labpanel_icons {

using esphome::Color;
using esphome::display::Display;

inline void sun_icon(Display &d, int cx, int cy, Color c, bool dawn) {
  static const float DX[5] = {-0.87f, -0.5f, 0.0f, 0.5f, 0.87f};
  static const float DY[5] = {0.5f, 0.87f, 1.0f, 0.87f, 0.5f};  // screen y grows down
  const float sy = dawn ? -1.0f : 1.0f;
  for (int i = 0; i < 5; i++) {
    int x1 = cx + (int) lroundf(DX[i] * 18.0f);
    int y1 = cy + (int) lroundf(DY[i] * 18.0f * sy);
    int x2 = cx + (int) lroundf(DX[i] * 25.0f);
    int y2 = cy + (int) lroundf(DY[i] * 25.0f * sy);
    d.line(x1, y1, x2, y2, c);
  }
  if (dawn)
    d.start_clipping(cx - 16, cy - 16, cx + 16, cy);
  else
    d.start_clipping(cx - 16, cy, cx + 16, cy + 16);
  d.filled_circle(cx, cy, 13, c);
  d.end_clipping();
  d.line(cx - 28, cy, cx + 28, cy, c);
}

// small sun disc with 8 rays (full sun)
inline void full_sun(Display &d, int cx, int cy, int r, Color c) {
  d.filled_circle(cx, cy, r, c);
  static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
  static const int DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  for (int i = 0; i < 8; i++) {
    d.line(cx + DX[i] * (r + 3), cy + DY[i] * (r + 3), cx + DX[i] * (r + 9), cy + DY[i] * (r + 9), c);
  }
}

// puffy cloud: three discs + base bar, centred at (cx, cy), half-width w
inline void cloud(Display &d, int cx, int cy, int w, Color c) {
  int r1 = w / 2;
  d.filled_circle(cx - r1 / 2, cy + 2, (int) (w * 0.34f), c);
  d.filled_circle(cx + r1 / 3, cy - 2, (int) (w * 0.42f), c);
  d.filled_circle(cx + r1 - (int) (w * 0.12f), cy + 2, (int) (w * 0.30f), c);
  d.filled_rectangle(cx - r1, cy + 2, 2 * (r1 - (int) (w * 0.12f)) + (int) (w * 0.30f), (int) (w * 0.30f), c);
}

enum WeatherKind {
  W_SUNNY = 0, W_PARTLY, W_CLOUDY, W_SHOWER, W_RAIN, W_HEAVY_RAIN, W_STORM, W_WIND, W_FOG, W_SNOW, W_FROST, W_HAIL
};

inline WeatherKind weather_kind(const std::string &w) {
  if (w.find("STORM") != std::string::npos || w.find("THUNDER") != std::string::npos)
    return W_STORM;
  if (w.find("HAIL") != std::string::npos)
    return W_HAIL;
  if (w.find("SNOW") != std::string::npos || w.find("BLIZZARD") != std::string::npos)
    return W_SNOW;
  if (w.find("FROST") != std::string::npos || w.find("ICE") != std::string::npos)
    return W_FROST;
  if (w.find("FOG") != std::string::npos || w.find("MIST") != std::string::npos || w.find("HAZE") != std::string::npos)
    return W_FOG;
  if (w.find("WIND") != std::string::npos || w.find("GUST") != std::string::npos || w.find("CYCLONE") != std::string::npos)
    return W_WIND;
  if (w.find("HEAVY") != std::string::npos && w.find("RAIN") != std::string::npos)
    return W_HEAVY_RAIN;
  if (w.find("SHOWER") != std::string::npos)
    return W_SHOWER;
  if (w.find("RAIN") != std::string::npos || w.find("DRIZZLE") != std::string::npos)
    return W_RAIN;
  if (w.find("PARTLY") != std::string::npos || w.find("MOSTLY") != std::string::npos || w.find("CLOUD") != std::string::npos) {
    if (w == "CLOUDY" || w == "OVERCAST")
      return W_CLOUDY;
    return W_PARTLY;
  }
  return W_SUNNY;
}

// Weather icon centred at (cx, cy), roughly 76 px wide; colour scheme: sky/amber for sun, pale blue for rain.
inline void weather_icon(Display &d, WeatherKind k, int cx, int cy) {
  Color amber(255, 196, 60), pale(203, 238, 255), cloudc(214, 228, 242), rain(96, 180, 255), bolt(255, 214, 64),
      grey(170, 186, 204);
  int r = 9;
  switch (k) {
    case W_SUNNY:
      full_sun(d, cx, cy, 14, amber);
      break;
    case W_PARTLY:
      full_sun(d, cx - 12, cy - 8, 10, amber);
      cloud(d, cx + 8, cy + 8, 44, cloudc);
      break;
    case W_CLOUDY:
      cloud(d, cx - 4, cy - 2, 40, grey);
      cloud(d, cx + 8, cy + 8, 44, cloudc);
      break;
    case W_SHOWER:
      cloud(d, cx, cy - 8, 48, cloudc);
      for (int i = -1; i <= 1; i++)
        d.line(cx + i * 14 - 2, cy + 14, cx + i * 14 - 6, cy + 24, rain);
      break;
    case W_RAIN:
      cloud(d, cx, cy - 9, 50, grey);
      for (int i = -2; i <= 2; i++)
        d.line(cx + i * 10 - 2, cy + 13, cx + i * 10 - 6, cy + 25, rain);
      break;
    case W_HEAVY_RAIN:
      cloud(d, cx, cy - 9, 50, grey);
      for (int i = -2; i <= 2; i++) {
        d.line(cx + i * 10 - 2, cy + 11, cx + i * 10 - 7, cy + 25, rain);
        d.line(cx + i * 10 + 2, cy + 11, cx + i * 10 - 3, cy + 25, rain);
      }
      break;
    case W_STORM:
      cloud(d, cx, cy - 9, 50, grey);
      d.filled_triangle(cx - 2, cy + 10, cx + 10, cy + 10, cx - 4, cy + 26, bolt);
      d.filled_triangle(cx + 2, cy + 12, cx + 10, cy + 12, cx - 2, cy + 28, bolt);
      d.line(cx - 16, cy + 16, cx - 20, cy + 26, rain);
      d.line(cx + 18, cy + 16, cx + 14, cy + 26, rain);
      break;
    case W_WIND:
      d.line(cx - 30, cy - 10, cx + 14, cy - 10, pale);
      d.line(cx + 14, cy - 10, cx + 20, cy - 16, pale);
      d.line(cx - 24, cy + 2, cx + 26, cy + 2, pale);
      d.line(cx + 26, cy + 2, cx + 20, cy + 10, pale);
      d.line(cx - 30, cy + 14, cx + 6, cy + 14, pale);
      d.line(cx + 6, cy + 14, cx + 12, cy + 22, pale);
      break;
    case W_FOG:
      cloud(d, cx, cy - 12, 44, cloudc);
      for (int i = 0; i < 4; i++)
        d.line(cx - 30 + (i % 2) * 6, cy + 8 + i * 6, cx + 24 - (i % 2) * 6, cy + 8 + i * 6, grey);
      break;
    case W_SNOW:
      cloud(d, cx, cy - 9, 46, cloudc);
      for (int i = -1; i <= 1; i++) {
        int x = cx + i * 16;
        d.line(x - 5, cy + 16, x + 5, cy + 16, pale);
        d.line(x, cy + 11, x, cy + 21, pale);
        d.line(x - 4, cy + 12, x + 4, cy + 20, pale);
        d.line(x + 4, cy + 12, x - 4, cy + 20, pale);
      }
      break;
    case W_FROST:
      d.line(cx, cy - 22, cx, cy + 22, pale);
      d.line(cx - 18, cy - 12, cx + 18, cy + 12, pale);
      d.line(cx + 18, cy - 12, cx - 18, cy + 12, pale);
      d.line(cx - 8, cy - 20, cx - 4, cy - 12, pale);
      d.line(cx + 8, cy - 20, cx + 4, cy - 12, pale);
      d.line(cx - 8, cy + 20, cx - 4, cy + 12, pale);
      d.line(cx + 8, cy + 20, cx + 4, cy + 12, pale);
      break;
    case W_HAIL:
      cloud(d, cx, cy - 9, 48, grey);
      for (int i = -1; i <= 1; i++)
        d.filled_circle(cx + i * 14, cy + 18, 3, pale);
      break;
  }
}

// Greeting page icon for the special-day effect; accent colour, centred at (cx, cy), ~44 px tall.
inline void occasion_icon(Display &d, int effect, Color c, int cx, int cy) {
  // effect values follow OccEffect in occasion.h: 1 XMAS, 2 EASTER, 3 NEWYEAR, 4 BDAY, 5 ANNIV, 6 HOLIDAY
  switch (effect) {
    case 1: {  // Christmas tree: three tiers, trunk, topper star
      d.filled_triangle(cx - 14, cy - 2, cx + 14, cy - 2, cx, cy - 20, c);
      d.filled_triangle(cx - 18, cy + 8, cx + 18, cy + 8, cx, cy - 8, c);
      d.filled_triangle(cx - 22, cy + 18, cx + 22, cy + 18, cx, cy + 4, c);
      d.filled_rectangle(cx - 4, cy + 18, 8, 6, Color(255, 255, 255));
      d.filled_rectangle(cx - 3, cy - 26, 6, 6, Color(255, 226, 120));
      break;
    }
    case 2: {  // Easter egg with bands
      d.filled_circle(cx, cy + 4, 14, c);
      d.filled_circle(cx, cy - 6, 10, c);
      d.filled_rectangle(cx - 13, cy - 1, 26, 3, Color(0, 0, 0));
      d.filled_rectangle(cx - 15, cy + 7, 30, 3, Color(0, 0, 0));
      break;
    }
    case 3: {  // New Year sparkle: 8-ray star + dots
      for (int i = 0; i < 8; i++) {
        float a = i * 3.14159265f / 4.0f;
        int x1 = cx + (int) lroundf(cosf(a) * 6.0f), y1 = cy + (int) lroundf(sinf(a) * 6.0f);
        int x2 = cx + (int) lroundf(cosf(a) * 20.0f), y2 = cy + (int) lroundf(sinf(a) * 20.0f);
        d.line(x1, y1, x2, y2, c);
      }
      d.filled_circle(cx, cy, 5, c);
      d.filled_circle(cx - 24, cy - 14, 2, c);
      d.filled_circle(cx + 26, cy - 10, 2, c);
      d.filled_circle(cx + 20, cy + 18, 2, c);
      break;
    }
    case 4: {  // birthday cake with candle
      d.filled_rectangle(cx - 20, cy, 40, 14, c);
      d.filled_rectangle(cx - 16, cy - 8, 32, 8, Color(255, 255, 255));
      d.filled_rectangle(cx - 1, cy - 22, 3, 14, Color(255, 255, 255));
      d.filled_circle(cx, cy - 25, 3, Color(255, 226, 120));
      break;
    }
    case 5: {  // heart (anniversary)
      d.filled_circle(cx - 9, cy - 5, 10, c);
      d.filled_circle(cx + 9, cy - 5, 10, c);
      d.filled_triangle(cx - 18, cy, cx + 18, cy, cx, cy + 22, c);
      break;
    }
    default: {  // holiday flag
      d.line(cx - 14, cy - 18, cx - 14, cy + 22, c);
      d.line(cx - 13, cy - 18, cx - 13, cy + 22, c);
      d.filled_rectangle(cx - 12, cy - 17, 30, 18, c);
      break;
    }
  }
}

}  // namespace labpanel_icons
