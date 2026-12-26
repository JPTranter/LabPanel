// Page layout for LabPanel (32 pages normally, 33 on a special day):
//   0 clock | [1 greeting if special day] | sunrise | sunset | weather
//   | AI metrics (6) | ART divider | weather metrics (7) | ART divider
//   | HomeLab metrics (6) | ART divider | markets metrics (5) | ART today's picture (last page)
// Art dividers sit between each pair of sections (3 of them); the final page is always today's
// picture. Divider picks are random and never repeat the previous picture or today's picture, and
// art pages are never adjacent, so two images are never shown back to back.
// Metric ids keep their original numbers with p=5 (AI TOTAL USED) removed: AI shows 0..4 then 6,
// weather 7..13, HomeLab 14..19, markets 20..24.
#pragma once

inline int lp_total_pages(int off) { return 32 + off; }

// art page index 0..2 for the dividers, 3 for the final (today's) page, -1 when pg is not art
inline int lp_art_index(int pg, int off) {
  int q = pg - off;
  if (q == 10) return 0;   // between AI and weather
  if (q == 18) return 1;   // between weather and HomeLab
  if (q == 25) return 2;   // between HomeLab and markets
  if (q == 31) return 3;   // final, today's image
  return -1;
}

// metric id for a metric page (id 5 removed), -1 for clock / greeting / sun pages / weather / art
inline int lp_metric_p(int pg, int off) {
  int q = pg - off;
  if (q >= 4 && q <= 9) return (q == 9) ? 6 : (q - 4);     // AI: 0..4 then 6 (budget)
  if (q >= 11 && q <= 17) return 7 + (q - 11);             // weather 7..13
  if (q >= 19 && q <= 24) return 14 + (q - 19);            // HomeLab 14..19
  if (q >= 26 && q <= 30) return 20 + (q - 26);            // markets 20..24
  return -1;
}
