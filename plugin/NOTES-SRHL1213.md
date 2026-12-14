# NOTES-SRHL1213 - SR row (Price Wave 1.94.0), Stop Spike 1.7.2, lsHodLod 2.64.0, nightly statistics (2026-12-13)

Rassul, Sun 2026-12-13 (CT), design on sr-row-hodlod-mockup.html, then 14:06 "update and build":
- 12:50 "currently i have a stoprun line but i want to change it so that it is below the RS line above signal and it is horizontal";
  13:10 "lets keep SR simpler , since their is little space"; 13:13 "put SR before the level and time below , the signals will only
  show Cob signals and not show Rly any more. the 7 day will only mention 1 level using our levels approach of showing Session levels first".
- 12:51 "bring back the 7 day hod lod left side panel ... also show me the hod lod box that use to be at the bottom center".
- 13:31 "if it goest too far, its a break not a sweep" (the 0.20 ADR sweep rule stays); 13:32 "move the stops column before the 1st
  column in the hod lod box"; 13:35 "align next with the left side of the box"; 13:37 "remove Next for the stops line"; 13:38 "does
  stops resting consider S1 R1"; 13:39 "in the Stops run section use arrows just like you use in the stops resting".
- 13:47 "the 7 day hod lod should only consider the price levels we track"; 13:49 "the panel should be using the same as the stats".
- 13:51 / 13:55 "update the 1st and 2nd to be Exp and Act ... add the expected time gap ... abbreviate to Exp. and Act."; 13:57 "update
  to Hod / Lod Times" (Avg Time Gap crossed out); 14:04 then "never mind we will leave it" (the after / last 30 words stay).
- 14:05 "i just want to make sure you constantly update the statistics and do it correctly".

## What changed
| Part | Version | Change |
|---|---|---|
| Price Wave (lsSweepCob family) | 1.94.0 | RS box: an SR row under RS and above Signal - "SR <level>" with the arrow over the time, from Stop Spike's confirmed runs (LRA_SSP_), else Price Wave's own rule (LRA_SRH_); newest run within 90 min; the left SR column is gone (its rect published empty). Signal row = Cobs only (no Rly). CobBoxLogic 1.11.0 |
| Stop Spike | 1.7.2 | levelRank in our order: ON, London, Asia, prior hour, then daily, weekly, rolling hours, the rest |
| lsHodLod | 2.64.0 | box + 7 days ON by default; the box centred at the bottom with the Stops column FIRST; left block "Exp. - <expected gap>" (1st, 2nd) over "Act. - <gap so far>" (1st, 2nd); "Hod / Lod Times", no Avg Time Gap; Level line without NEXT, aligned with the box's left edge |
| HodLodStops | 1.3.0 | Stops run with arrows (no Highs / Lows words); levels in our order; a prior-day / weekly level the session OPENED beyond is not "run" this session; the standing R1 / R2 / S1 / S2 join Stops resting (one name per price) |
| HodLodLast5 | 1.4.0 | one level a cell - the first of the stats levels (ON, Lon, Asia, PhrH / PhrL, PD, PF, DPoc, VAH / VAL); the Favorite counts that level |
| NowLevels | 1.10.0 | segments(..., next = false): no NEXT part |
| lra.hodlod_levels | 1.20.0 | L5 = the stats' levels, one a cell, our order; roll-window days back in the 7 days (kept out of the statistics); bars from the IRT store put on one contract month per session; a session that mixed months, or opens one spread from the last close, stays out of the statistics and its 7-day row names only its own session levels |
| lra.irt_store | 1.3.0 | chart OHLC wins over the footprint's in the merge; a non-3-min chart file is not read; basis_fix() one month per session on read; basis_log.json |
| lra.needs_fixing | 1.3.0 | morning check: HOD / LOD 7-day rows / statistics behind the newest session; the store mixing two months (names the market and days); bars off the 3-min grid |

## Found on 12-13 (the statistics)
The 7-day rows and the statistics for ES / NQ / CL stopped at 12-08: the roll window (12-09 .. 12-11) was out of everything, and the
store had two contract months mixed bar by bar in ES 12-09 / 12-11, NQ 12-11, EU 12-07 .. 12-10, CL 10-14 / 10-15 / 12-09, GC 11-26,
HG 11-25 / 11-26 (the footprint reader and the 3-min chart on different months; a 5-min chart wrote EU's chart file). After the fix
every market's 7-day rows run through 12-11 (NG 12-10: the store has no NG 12-11 session). CL 12-09 keeps one unexplained jump after
the fix (kept out of the statistics).

## Tests
- tests_hodlod: 43 suites run new vs the 2.63.0 baseline under ASan / UBSan; every difference traced to an intended change; 8 suites
  updated to 2.64.0 (2380, 2440, 2510, 2540, 2550, 2573, 2590, 2600); new t_hl2640 46 / 0.
- t_cbx 71 / 0; t_ss 66 / 0; t_why 50 / 0. MinGW vs the real irtsdk.h: HodLod, SweepCob, SweepCobZig, PriceWaveHTF, StopSpike 0 errors,
  warnings identical to the originals'.
- analytics: test_irt_store_basis 10 / 0, test_irt_store_live 2 / 0, test_hodlod_levels (+5 new; the fx_audit enrolment test needs
  the full repo), test_needs_fixing_data 2 / 0 (also as a script).

## Independent review (2026-12-13) and what was fixed
1. BUG: the Stops column was drawn over the fallback box (the box laid out without the column) - now only when the box was laid out
   with it (colLaid).
2. 'Before the session' only from the session's first bar (ends by 5:06 PM) with a real open - a chart whose history starts later no
   longer hides a level run this session.
3-5. The store's one-month fix: a single jump moves bars only when a spread measured in this market within 12 days (2+ agreeing jumps)
   explains it, near a roll; jumps of other sizes, too few bars, or a jump left after the move = 'unclear' -> out of the statistics
   and no 7-day row (CL 12-09). Jumps after a hole (up to 60 min) count.
7. Every roll-window day's 7-day row names only its own session levels.
9. chart_3m reads the timeframe from the most common bar step.
10-11. The morning check reports a missing / torn sweep file; L5 and DATA read separately; the test runs as a script too.
12. lsStopSpikeMarks' version line 1.7.2 (was 1.6.4).
13. hodlod_levels' module globals cleared at each night's start.
14. The 7-day panel starts under Price Wave's RS box when that box sits at the top-left (the SR row made it taller).
Open: #6 R1 / R2 / S1 / S2 in Stops resting (his 13:38 question - ask him); #8 ~28 other modules still read the raw 3-min store (a
shared one-month reader is the follow-up); 5-min rows at :00 / :15 / :30 / :45 in EU 12-07 .. 12-10 stay (on the grid).

## Not verified (needs his IRT)
The SR row and the box at the bottom centre on his charts after the restart; the Stops column with real R / S pivots.

## 2.64.1 / Price Wave 1.94.1 (Sun 2026-12-13, after the 2.64.0 build, not yet installed)
Rassul: 16:20 "if pdh has gone through then the stops are run ."; 16:22 "yes, because its stops were run already";
16:22 "you may need to abreviate to LHI and AHI etc."; 16:23 "and make the font slightly smaller in the stops run box."
| Part | Version | Change |
|---|---|---|
| HodLodStops.h | 1.3.1 | a level already gone through before today's session is LISTED under Stops run (no time), not left out |
| HodLodStops.h / HodLod.cpp | 1.3.1 / 2.64.1 | Stops column text 9 pt (was 10); measured and drawn at 9 |
| HodLodStops.h / HodLodLast5.h | 1.3.1 / 1.4.1 | short names LHI / LLO / AHI / ALO in the Stops column and the 7-day panel (level keys unchanged) |
| CobBoxLogic.h (Price Wave) | 1.11.1 / 1.94.1 | the RS box SR and Signal chips use the same short names ("SR LLO", "Cob AHI") |
Tests: t_hl2640 52/0 (before-session run listed with no time, short names, 9 pt items); t_cbx 74/0 (+3: short names); t_hl2540 /
2550 / 2560 / 2570 updated to the short names (2550 line 52 now checks "LHI"); all 44 HodLod suites re-run against a 2.64.0 overlay:
the only differences are the intended names (old version-text fails unchanged); MinGW against the real SDK: same warnings, 0 errors.
Independent review (16:45): no code bugs. Open (follow-up, not in this build): "before" = the session OPENED beyond the level; a PWL / PDL
gone through earlier and back inside by 5 PM still shows under Stops resting (needs the earlier sessions' bars or a nightly "taken" flag);
the box can grow a row when levels run before the session (check his ChartView export after the restart); the short-name map exists 4
times (NowLevels, HodLodStops, HodLodLast5, CobBoxLogic) - one shared header later.
Not verified until his IRT restart: the 9 pt text width in the live box, the short names on his charts.

## 2.64.2 (Sun 2026-12-13, built on 2.64.1, not yet installed)
Rassul 16:42 "there are too many levels in the stops run , so limit it only to which levels were run in the RTH session , eventhough we
know other levels were run in order not to take up so much space , just update the headers to includ Stops run (RTH)"; 16:43 "make sure
that the levels line right above the hod lod box looks just like it does now with only the "Next" removed".
| Part | Version | Change |
|---|---|---|
| HodLodStops.h | 1.3.2 | "Stops run (RTH)": lists only levels run by a bar ending after the RTH open (ES: the 8:33 bar on); levels run overnight / before the session stay RUN (status, chips, the Level line's "swept", never under Stops resting) but are not listed |
| lsHodLod | 2.64.2 | HL_VERSION / PLUGIN_VERSION / setVersion |
Level line: checked against the installed code - NowLevels 1.10.0 only drops the NEXT part (the "NEXT ..." after TESTING / VOB / VOT /
WATCH BkTst, and the gold "Next <below> <above>" when nothing is tested); badges, chips, stops / swept tags, the liquidity phrase,
LAST BK, colours and the 10 pt font are unchanged; on the box's top-left edge (13:35). Mockup hodlod-build-mockup.html shows both.
Tests: t_hl2640 54/0 (+ the 8:30 pre-open bar vs the 8:33 RTH bar, the header), t_hl2550 window tests on every run level + RTH listing.

## 2.65.0 (Sun 2026-12-13, prior-day-badges-mockup.html)
Rassul 16:34 "can you make sue the hod and lod badges are placed on prior days so i can check them so for example, if i want to check the
7 days hod lod i can do that and see the hod lod badges"; 18:29 "go" (also on the Stops resting fix offered at 16:50).
| Part | Version | Change |
|---|---|---|
| HodLodConfirm.h | 1.1.0 | priorExtremes(): the RTH HOD / LOD candle (the FIRST bar that printed it; RTH bar = starts >= open, ends <= close, as the 7-day panel) of each of the last 7 sessions before today; today counts once its RTH close has passed; a session cut by the first loaded bar is skipped; tradeDayOf() |
| lsHodLod | 2.65.0 | a filled red "HOD" pill above / green "LOD" pill below those candles (the 2.21.0 pill: no line, no dot), with the 7-day panel ("Show last 7"); keeps off the boxes, Level line, 7-day panel, chips, RS / Stop Run / Cob boxes; status line PRIORDAY (days, times, pills, no clear spot, off screen) |
| HodLodStops.h | 1.4.0 | a PDH / PDL gone through after the prior day's RTH close, a PWH / PWL earlier this week (from Sunday 5:00 PM), count as run before the session even when back inside by 5:00 PM: not resting, not listed under Stops run (RTH), "swept"; the host passes the 6 days of bars before the session and the RTH close |
Checked: the badge times equal the overnight 7-day rows on every shared day (ES Dec 3 / 4 / 7 / 8: 4 of 4).
Found: the research store's ES 3-min bars for Dec 9 still mix two contract months after irt_store.basis_fix (9:15 - 10:42 about 65
points higher, inside single source rows) - the overnight 7-day row / stats for ES Dec 9 may be wrong; the plugin uses the chart's own
bars. Follow-up: fix basis_fix for a mid-session switch inside one source (estimate first).
Independent review (18:55): no bugs. Fixed: badges / history cleared at the top of every recompute and drawn only on the bar size they were
worked out on (a chart switched to 30-min kept 3-min indices); a half day ends by the clock (Dec 24 ES closes 12:15 with no later bar);
"PRIORDAY," on the default status; the test builds with -Werror; + window-edge and CL close tests.
Open (low): a holiday Monday's short session (MLK Jan 19) counts as the prior day for Tuesday's PDH / PDL window; the pills follow the
chart's sessions, the panel the overnight file (between the close and the nightly run they can differ by a day).
Tests: t_hl2650 34/0 (new, -Werror), t_hl2640 54/0, all HodLod suites vs the 2.64.0 overlay: only the intended version-pin change (t_hl2210 updated).

## 2.65.1 (Sun 2026-12-13 19:16 CT, ES screenshot)
Rassul: "move the box more to the left so there is no black space"; "is the levels line missing" -> chose "Keep the level chips, drop the word".
- The HOD / LOD box: centred on the candles, but within BOX_SNAP (120) px of the pane's left edge it sits flush left, like the 7-day panel.
- NowLevels 1.11.0: with nothing tested the Level line shows the nearest level chips (below green, above red, with "stops" / "swept" and the
  liquidity phrase) without the word "Next"; the NEXT part after TESTING / VOB / VOT / WATCH stays off.
Tests: t_hl2650 38/0, t_hl2640 54/0, the NowLevels suites vs the 2.64.0 overlay unchanged; MinGW clean.
