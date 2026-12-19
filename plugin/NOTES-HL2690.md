# lsHodLod 2.69.0 / HodLodLast5 1.6.0 — the last 5 days inside the HOD / LOD box (2026-12-19)

## Request
Rassul 2026-12-19 17:05 CT (GC screenshot, the 7-day panel and the empty space right of the box circled):
"i want the last 7 days to be in the same lod hod box but only the last 5 so it doesn't increase the height of the box"

Mockup: hodlod-last5-in-box-mockup.html (drawn by the plugin's own layout code, GC Fri 12/18 values from his screenshot).

## What changed
- HodLodLast5.h 1.6.0: `l5::layoutBox()` = the last 5 days as a column for the box's right side, at the box's own height.
  Rows: Day | LOD | HOD, Favorite (over the 5 days shown), a thin line, the 5 days newest first; the 1st extreme's time boxed in amber
  (as in the panel). Text 9 pt (`FS_BOX`, as the Stops column); the row height shrinks to fit (16 px down to 13 px), then days drop.
  No Today row: the box's Act. cells already show today's 1st / 2nd extreme with their levels.
- HodLodLogic.h 2.69.0: `hsb::layout(..., extraR)` reserves a column at the box's RIGHT after a grey divider; the swept rule line ends before it.
  The compact fallback (tighter gaps) keeps the column on a narrow chart.
- HodLod.cpp 2.69.0: with "Show last 5 days" (key show_last7, was labelled "Show last 7") and the box on, the box is laid out with the
  column and the column drawn inside its frame. The separate 7-day panel is drawn only when the box is off or has no room for the column
  (status file LAST5 line says which: "in the box ..." / "panel (not in the box: <why>) drawn ...").
- HodLodSettings.h: PLUGIN_VERSION 2.69.0; the label "Show last 5 days" (same key, same parameter version 9 - no dialog reset).
- The prior-day HOD / LOD pills on the candles (2.65.0) still follow the same checkbox, unchanged.

## Tests
- New tests_hodlod/t_hl2690.cpp: 25 pass (the column: 5 days in 117 px, every item inside, no overlaps, Favorite of 5, 1st boxed, no Today;
  shorter boxes shrink rows then drop days; the box wider by the column, same height, divider, nothing crosses into it; compact fallback;
  host source checks).
- Updated version literals: t_hl2650 (38 pass), t_hl2670 (18), t_hl2680 (7); t_hl2600 (18) now checks the panel gate `l5Panel`.
- Also run: t_hl2540 40, t_hl2573, t_hl2590 12, t_hl2640 54 - all pass.
- Pre-existing, unchanged by this build (same on 2.68.0): t_hl240 "header versions" 1 fail, t_hl2570 "versions" 1 fail, t_hl2550 /
  t_hl2560 SEGV in the test's main (fixtures).
- MinGW syntax check against the real irtsdk.h: 0 errors; 1 warning (first_extreme_inference.cpp misleading indentation, pre-existing).

## Not verified
On his IRT: the column's width on each market's chart (a narrow chart uses the compact box; no room at all = the panel as before).

# lsHodLod 2.69.1 — the box over the whole chart width (2026-12-19)

Rassul 17:18 CT "build updated hod lod box and you can put it over the entire chart length over the profiles .. do you understand".
- HodLod.cpp: the box's room is the whole pane width (`rBox = pane right - 4`), past the last bar and over the right-side profiles
  (2.48.0 - 2.69.0: up to the last bar). It stays flush left and keeps its normal spacing (no compact fallback on his charts), so the
  last 5 days column fits. The Level line stays centred on the candles; the fallback 7-day panel still ends at the last bar.
- Tests: t_hl2690 27 pass (+ the rBox checks); t_hl2600 18 and t_hl2640 54 now look for the rBox call; version literals 2.69.1 in
  t_hl2650 38, t_hl2670 18, t_hl2680 7. MinGW: 0 errors, the 1 old warning.
