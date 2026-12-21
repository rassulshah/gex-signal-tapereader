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

## 2.69.2 (2026-12-20) - no chip on a swept level

Rassul 08:00 CT: "also when a levels gets swept we have a gray line nd a badge and it becomes noisey , so just remove the line and the badge."
HodLodStops 1.5.0 (SWEPT_CHIPS = false): a level that was run gets no chip - neither the grey "Swept" badge nor its grey second line ("7:54 · 8h 6m"). The gold "Stops" chips on levels not yet run stay; the Stops resting / Stops run column in the box and the "swept" tag on the Next line are unchanged. The level's own line is the key level's (drawn by the Limit Profile in the level's colour) - not changed.
Tests: t_hl2560 (23), t_hl2570 (17), t_hl2640 (54), t_hl2650 (38), t_hl2670 (18), t_hl2680 (7), t_hl2690 (27), t_hl2600 (18) pass; t_hl2570's stale version checks updated (HodLodStops 1.5.0, NowLevels 1.11.0). MinGW: 0 errors.

## lsHodLod 2.69.3 (NowLevels 1.12.0) - 2026-12-20
Rassul 15:28 CT (screenshot "↓ CWL stops  ↑ ALO swept"): "update to only have the nearest level that has stops".
- The Level line above the HOD / LOD box: the level chips are now ONE chip - the nearest level whose stops are still there (the Stops
  column's state). A swept level is skipped and the next level out is looked at; a level that is not a stop level is skipped too.
- BREAK / VOB / VOT / TESTING / BkTst chips are unchanged (they show what is happening at a level now).
- No Stops state yet (first draw, or the Stops column could not be worked out): the nearest level each side, as before.
- Tests: t_hl2693 9/9 (new); t_hl2560 23, t_hl2570 17, t_hl2600 18, t_hl2640 54, t_hl2650 38, t_hl2670 18, t_hl2680 7, t_hl2690 27 - all pass.
  MinGW syntax check against the real irtsdk.h: 0 errors (1 old warning in first_extreme_inference.cpp).
- No separate review agent (small change). Not verified on his IRT yet.

## lsHodLod 2.70.0 (OptProbe 1.0.0) - 2026-12-20
Rassul 16:34 CT: "is there a plugin you can create for linnsoft that gets the data for the options using rightmic data ?"; 17:05 "ok lets do the probe".
- Question: does Investor/RT, through his Rithmic feed, load COMEX gold option symbols (quotes, open interest, 1-minute bars split into
  volume traded at the ask = buyers and at the bid = sellers)? Linnsoft's Rithmic symbol guide lists futures only, so the symbol format is unknown.
- The probe (inside lsHodLod, already on his gold chart; draws nothing): ONE gold chart, never Mon-Fri 8:15 AM - 3:15 PM CT, first run
  1 minute after the chart loads, then every 5 minutes, at most 6 runs per IRT session. Each run asks IRT for 16 likely symbols for one put
  strike at / below price ($10 grid): the session's same-day weekly (Mon G<n>M, Tue G<n>T, Wed G<n>W, Thu G<n>R, Fri OG<n>) and the monthly
  OG, each with two month codes, the strike as dollars or x10, with and without the space (e.g. "G3MZ6 P3660", "OGF7 P3660").
  For each: security type, last / bid / ask, open interest, volume, quote time, expiry; for the first 2 IRT knows: today's 1-minute bars
  with buyer / seller volume. Written to lsFlexLevels\HodLod\OptProbe-GC.txt.
- Crash guard: OptProbe-GC.guard = RUNNING during the IRT calls, DONE after; RUNNING at the next start = the probe stays off.
- Tests: t_hl2700 15/15 (new); t_hl2560 23, t_hl2570 17, t_hl2600 18, t_hl2640 54, t_hl2650 38, t_hl2670 18, t_hl2680 7, t_hl2690 27,
  t_hl2693 9 - all pass. MinGW syntax check against the real irtsdk.h: 0 errors, 0 new warnings.
- Risk: an unknown symbol might make IRT show a message (why it never runs in trading hours). No separate review agent (small, self-contained).
- OptProbe 1.1.0 (Rassul 17:34 CT, screenshot of IRT's Chart Wizard with an "Option" ticker type: "it seems like irt supports options but you
  need to come up with a way to check different option strikes"): THE STRIKE LADDER - once a symbol is found, the same format is tried
  with the puts 20 / 10 below and 10 / 20 above and the call at the same strike, to prove any strike can be built by changing the number.
  t_hl2700 19/19.
- lsHodLod 2.70.1 / OptProbe 1.2.0 (Rassul 18:08 CT "you need to look it up ..first check online"): runs 1-2 of 1.1.0 (18:01 / 18:06, data source
  Rithmic) found none of the 16 CME-style names. Online: Rithmic writes an option "<root><month><year> <C|P><strike>.<EXCHANGE>" (Sierra Chart
  support board: "6BU3 P1510.CME"; Sierra Chart uses "-CME"; the number of spaces varies) and Linnsoft's Rithmic guide says the exchange name
  must exactly match Rithmic's. 1.2.0 tries 27 names: same-day weekly / OG option month / OG futures month x 1-3 spaces x no suffix / ".COMEX" /
  "-COMEX", strike in dollars; the ladder keeps the spaces and the suffix. t_hl2700 20/20.

## lsHodLod 2.70.2 - 2026-12-21
Rassul 09:41 CT (screenshot, circled the Options header) "also what is this": the HOD? 76% / "called 9:03" marker of the 7:27 HOD candle sat on the left Options profile's header. lsOptionsProfile 2.3.0 now puts its column's rectangle on the banner board (LRA_OPC_<symbol>_<spb>_<chart>); the marker treats it as a block for that one call (HodLod.cpp, before hlfx::marker; taken off again right after), so the box goes beside the candle (right, then left) or is not drawn (the header line still carries the call). Tests: tests_hodlod/t_hl2702.cpp 6/0 (over the column without it, beside the candle with it, no box when nowhere is clear, the host reads LRA_OPC_ only for that call), t_hl2700 20/0 (version checks moved to 2.70.2). MinGW HodLod.cpp 0 / 0 in the plugin files. Not verified - needs his IRT: the marker on the live chart with the Options profile on.
- (2.70.2 review F7, 2026-12-21 ~11:20 CT) only the Options column rectangle is erased after the marker call (`L.blocks.erase(begin + nb0)` when it was pushed) - the 2.70.2 draft's `resize(nb0)` also dropped the marker's own box, so the prior-day pills could sit on it. t_hl2702 7/0 (new: the column erased, the marker's box kept, an earlier block untouched), t_hl2700 20/0, MinGW HodLod.cpp 0 errors (the one warning is first_extreme_inference.cpp's, as in 2.70.1).
