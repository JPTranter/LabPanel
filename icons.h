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

// Greeting-page pixel-art icon per Occasion (occasion.h enum): each event gets an icon tied to
// its history, not a generic flag. Centred at (cx, cy), about 46 px tall. Colours are fixed
// where the real object has them (poppy red, crown gold, flag navy); c is the page accent.
inline void occasion_icon(Display &d, int occ, Color c, int cx, int cy) {
  switch (occ) {
    case 1: {  // NEW YEAR: fireworks burst with sparks
      for (int i = 0; i < 12; i++) {
        float a = i * 3.14159265f / 6.0f;
        int x1 = cx + (int) lroundf(cosf(a) * 7.0f), y1 = cy + (int) lroundf(sinf(a) * 7.0f);
        int x2 = cx + (int) lroundf(cosf(a) * 20.0f), y2 = cy + (int) lroundf(sinf(a) * 20.0f);
        d.line(x1, y1, x2, y2, i % 2 ? Color(251, 191, 36) : c);
        d.filled_circle(cx + (int) lroundf(cosf(a) * 24.0f), cy + (int) lroundf(sinf(a) * 24.0f), 2,
                        i % 3 == 0 ? Color(255, 255, 255) : (i % 2 ? Color(251, 146, 60) : Color(147, 197, 253)));
      }
      d.filled_circle(cx, cy, 4, Color(255, 255, 255));
      break;
    }
    case 2: {  // AUSTRALIA DAY: Australian flag (history: 26 Jan 1788 First Fleet, national day)
      d.line(cx - 18, cy - 22, cx - 18, cy + 22, Color(220, 225, 235));
      d.filled_rectangle(cx - 17, cy - 20, 36, 22, Color(0, 36, 125));
      d.filled_rectangle(cx - 17, cy - 20, 16, 11, Color(255, 255, 255));
      d.filled_rectangle(cx - 10, cy - 20, 3, 11, Color(200, 16, 46));
      d.filled_rectangle(cx - 17, cy - 16, 16, 3, Color(200, 16, 46));
      d.filled_circle(cx + 2, cy - 15, 1, Color(255, 255, 255));   // Southern Cross
      d.filled_circle(cx + 10, cy - 16, 1, Color(255, 255, 255));
      d.filled_circle(cx + 6, cy - 10, 1, Color(255, 255, 255));
      d.filled_circle(cx + 2, cy - 5, 1, Color(255, 255, 255));
      d.filled_circle(cx + 13, cy - 9, 1, Color(255, 255, 255));
      d.filled_circle(cx + 0, cy - 21, 2, Color(255, 255, 255));   // Commonwealth star
      break;
    }
    case 3: {  // LABOUR DAY: hard hat (1856 eight-hour-day movement)
      for (int i = 0; i < 13; i++)
        d.filled_rectangle(cx - 14 + i, cy + 4 - i, 28 - 2 * i, 2, Color(250, 204, 21));
      d.filled_rectangle(cx - 20, cy + 5, 40, 6, Color(250, 204, 21));
      d.filled_rectangle(cx - 3, cy - 14, 6, 7, Color(250, 204, 21));
      d.filled_rectangle(cx - 1, cy - 10, 2, 15, Color(180, 130, 10));
      break;
    }
    case 4: {  // GOOD FRIDAY: the cross
      d.filled_rectangle(cx - 3, cy - 22, 6, 44, Color(150, 90, 50));
      d.filled_rectangle(cx - 14, cy - 9, 28, 6, Color(150, 90, 50));
      break;
    }
    case 5: {  // EASTER SATURDAY: paschal candle (light in the dark); Orthodox/Eastern: keep egg
      d.filled_rectangle(cx - 5, cy - 6, 10, 28, Color(245, 245, 245));
      d.filled_rectangle(cx - 5, cy + 8, 10, 3, Color(200, 60, 60));
      d.filled_rectangle(cx - 8, cy + 21, 16, 3, Color(200, 200, 210));
      d.filled_triangle(cx - 5, cy - 6, cx + 5, cy - 6, cx, cy - 22, Color(251, 146, 60));
      d.filled_circle(cx, cy - 10, 3, Color(255, 226, 120));
      break;
    }
    case 6: {  // EASTER SUNDAY: egg with bands
      d.filled_circle(cx, cy + 4, 14, c);
      d.filled_circle(cx, cy - 6, 10, c);
      d.filled_rectangle(cx - 13, cy - 1, 26, 3, Color(0, 0, 0));
      d.filled_rectangle(cx - 15, cy + 7, 30, 3, Color(0, 0, 0));
      break;
    }
    case 7: {  // EASTER MONDAY: bunny (long ears + round face)
      Color fur(214, 205, 245), pink(244, 114, 182);
      d.filled_rectangle(cx - 10, cy - 22, 6, 20, fur);
      d.filled_rectangle(cx + 4, cy - 22, 6, 20, fur);
      d.filled_rectangle(cx - 8, cy - 20, 2, 14, pink);
      d.filled_rectangle(cx + 6, cy - 20, 2, 14, pink);
      d.filled_circle(cx, cy + 6, 12, fur);
      d.filled_circle(cx - 5, cy + 3, 2, Color(20, 20, 30));
      d.filled_circle(cx + 5, cy + 3, 2, Color(20, 20, 30));
      d.filled_circle(cx, cy + 8, 2, pink);
      break;
    }
    case 8: {  // ANZAC DAY: red poppy (remembrance), 25 April
      Color red(220, 38, 38), dark(40, 20, 20);
      d.filled_circle(cx, cy - 8, 8, red);
      d.filled_circle(cx, cy + 6, 8, red);
      d.filled_circle(cx - 7, cy - 1, 8, red);
      d.filled_circle(cx + 7, cy - 1, 8, red);
      d.filled_circle(cx, cy - 1, 5, dark);
      d.line(cx, cy + 10, cx, cy + 22, Color(74, 222, 128));
      d.line(cx, cy + 16, cx + 8, cy + 20, Color(74, 222, 128));
      break;
    }
    case 9: {  // KING'S BIRTHDAY: crown
      Color gold(251, 191, 36);
      d.filled_rectangle(cx - 16, cy + 6, 32, 8, gold);
      d.filled_triangle(cx - 16, cy + 6, cx - 8, cy + 6, cx - 16, cy - 12, gold);
      d.filled_triangle(cx - 8, cy + 6, cx + 8, cy + 6, cx, cy - 16, gold);
      d.filled_triangle(cx + 8, cy + 6, cx + 16, cy + 6, cx + 16, cy - 12, gold);
      d.filled_circle(cx - 16, cy - 13, 2, gold);
      d.filled_circle(cx, cy - 17, 2, gold);
      d.filled_circle(cx + 16, cy - 13, 2, gold);
      d.filled_circle(cx - 8, cy + 10, 2, Color(220, 38, 38));
      d.filled_circle(cx, cy + 10, 2, Color(59, 130, 246));
      d.filled_circle(cx + 8, cy + 10, 2, Color(220, 38, 38));
      break;
    }
    case 10: {  // MELBOURNE CUP: the gold trophy ("the race that stops a nation", 1st Tue Nov)
      Color gold(251, 191, 36);
      d.filled_rectangle(cx - 12, cy - 14, 24, 15, gold);
      d.filled_triangle(cx - 12, cy + 1, cx + 12, cy + 1, cx, cy + 12, gold);
      d.filled_circle(cx - 16, cy - 7, 5, gold);
      d.filled_circle(cx + 16, cy - 7, 5, gold);
      d.filled_rectangle(cx - 2, cy + 12, 4, 7, gold);
      d.filled_rectangle(cx - 10, cy + 19, 20, 4, gold);
      d.filled_circle(cx - 16, cy - 7, 2, Color(120, 98, 16));
      d.filled_circle(cx + 16, cy - 7, 2, Color(120, 98, 16));
      break;
    }
    case 11: {  // CHRISTMAS: tree: three tiers, trunk, topper star
      d.filled_triangle(cx - 14, cy - 2, cx + 14, cy - 2, cx, cy - 20, c);
      d.filled_triangle(cx - 18, cy + 8, cx + 18, cy + 8, cx, cy - 8, c);
      d.filled_triangle(cx - 22, cy + 18, cx + 22, cy + 18, cx, cy + 4, c);
      d.filled_rectangle(cx - 4, cy + 18, 8, 6, Color(255, 255, 255));
      d.filled_rectangle(cx - 3, cy - 26, 6, 6, Color(255, 226, 120));
      break;
    }
    case 12: {  // BOXING DAY: Christmas box (gift box + bow; the "Christmas box" of 26 Dec)
      Color red(239, 68, 68), gold(251, 191, 36);
      d.filled_rectangle(cx - 16, cy - 4, 32, 22, red);
      d.filled_rectangle(cx - 18, cy - 10, 36, 7, Color(252, 165, 165));
      d.filled_rectangle(cx - 3, cy - 10, 6, 28, gold);
      d.filled_circle(cx - 6, cy - 15, 5, gold);
      d.filled_circle(cx + 6, cy - 15, 5, gold);
      d.filled_circle(cx, cy - 15, 2, red);
      break;
    }
    case 13:  // birthdays: cake
    case 14: {  // birthday cake with candle
      d.filled_rectangle(cx - 20, cy, 40, 14, c);
      d.filled_rectangle(cx - 16, cy - 8, 32, 8, Color(255, 255, 255));
      d.filled_rectangle(cx - 1, cy - 22, 3, 14, Color(255, 255, 255));
      d.filled_circle(cx, cy - 25, 3, Color(255, 226, 120));
      break;
    }
    case 15: {  // anniversary: heart
      d.filled_circle(cx - 9, cy - 5, 10, c);
      d.filled_circle(cx + 9, cy - 5, 10, c);
      d.filled_triangle(cx - 18, cy, cx + 18, cy, cx, cy + 22, c);
      break;
    }
    default: {  // unknown occasion: flag fallback
      d.line(cx - 14, cy - 18, cx - 14, cy + 22, c);
      d.line(cx - 13, cy - 18, cx - 13, cy + 22, c);
      d.filled_rectangle(cx - 12, cy - 17, 30, 18, c);
      break;
    }
  }
}

}  // namespace labpanel_icons
