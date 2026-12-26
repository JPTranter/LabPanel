// Page layout for LabPanel (34 pages normally, 35 on a special day):
//   0 clock | [1 greeting if special day] | sunrise | sunset | weather
//   | ART divider | AI metrics (7) | ART divider | weather metrics (7)
//   | ART divider | HomeLab metrics (6) | ART divider | markets metrics (5)
//   | ART today's picture (last page)
// Every ART divider shows a random cached picture; the final art page is always today's picture.
// Art pages are never adjacent, so two images are never shown back to back.
#pragma once

inline int lp_total_pages(int off) { return 34 + off; }

// art page index 0..3 for the dividers, 4 for the final (today's) page, -1 when pg is not art
inline int lp_art_index(int pg, int off) {
  int q = pg - off;
  if (q == 4) return 0;    // before AI
  if (q == 12) return 1;   // before weather metrics
  if (q == 20) return 2;   // before HomeLab metrics
  if (q == 27) return 3;   // before markets
  if (q == 33) return 4;   // final, today's image
  return -1;
}

// metric index 0..24 for a metric page, -1 for clock / greeting / sun pages / weather page / art
inline int lp_metric_p(int pg, int off) {
  int q = pg - off;
  if (q >= 5 && q < 12) return q - 5;              // AI 0..6
  if (q >= 13 && q < 20) return 7 + (q - 13);      // weather 7..13
  if (q >= 21 && q < 27) return 14 + (q - 21);     // HomeLab 14..19
  if (q >= 28 && q < 33) return 20 + (q - 28);     // markets 20..24
  return -1;
}
