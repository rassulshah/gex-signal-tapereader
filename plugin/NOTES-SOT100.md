# lsSOT 1.0.0 - SOT (shortening of thrust), 2026-12-13

## Requests (CT)
- 04:43 "create an indicator called sot . it is the combination of 2 existing indicators . see pic" (his RTL custom indicators
  sot_Lows_wave and sot_highs_wave; picture of both RTL setups)
- 04:50 "i updated sot lows wave to be consistent with sot highs wave to use upto 3 waves, check now"
- 04:55 "just build me the indicator"

## His formulas (read from his IRT database, db\object.db irt_scan, 04:51 CT)
- sot_highs_wave: ( Ups#1==0 and REF(HI,Ups#1) > SMAX( REF(HI,Ups#2), REF(HI,Ups#3) ) ) ? REF(HI,Ups#1) - SMAX(...) : 0
- sot_Lows_wave:  ( Dns#1==0 and REF(LO,Dns#1) < SMIN( REF(LO,Dns#2), REF(LO,Dns#3) ) ) ? REF(LO,Dns#1) - SMIN(...) : 0
- Ups#k / Dns#k: Signal Statistics on zzo_uppivot_dynamic_HL_bar3 / ZZO_Dnpivot_dynamic_HLBar3 (IRT Zig Zag Oscillator pivots).
- Shown as Histogram, Solid (+/-), Up blue, Dn red. Note: he also has an older RTL named "Sot" (sotUp<=3 ? 1 : sotDn<=3 ? 2 : 0) -
  untouched; the plugin is lsSOT.

## What it draws (its own pane)
- On each 3-bar High / Low ZigZag pivot beyond BOTH of the 2 same-side pivots before it: a bar of how far it went beyond, in points -
  blue up from the zero line for pivot highs, red down for pivot lows (= his two formulas added together). 0 elsewhere.
- The ZigZag = swd::pivots = Price Wave's (pivot for pivot, t_sot). Dynamic like his ZZO: the running extreme of the leg still
  forming is a pivot too; its bar moves while the leg extends.
- Added under his standing IRT rules: the ratio to the last same-side thrust above / below each bar ("0.6x" = this push went 0.6 times
  as far = shortening); the info box right of the last candle for the candle under the mouse (latest thrust at or before it: side, time,
  points + ticks, the pivot it went beyond, ratio, "forming" for the live leg); the pane's axis in points (+-1.25 x the biggest visible
  thrust; the bars use the same scale).
- No settings. Status: lsFlexLevels\Sot.status-<MKT>-<spb>.txt (version, rule, bars, pivots, the last 10 thrusts).

## Independent review before delivery (2026-12-13 ~05:20 CT): SHIP AFTER FIXES - fixed
- MAJOR wrong decimals on CL / GC / HG / NG / 6E (IRT hands the tick as a float): tick snapped (cleanTick), decimals with a 1e-5 tolerance.
- MAJOR parity with his RTL not proven by bars he can see: the engine's pivots = Price Wave's, and his formula logic is emulated bar by
  bar; a check against his own RTL series needs sot_highs_wave / sot_Lows_wave on a chart with lsChartView (ChartView.labels.txt now
  lists CI[sot_highs_wave] and CI[sot_Lows_wave]; his GC / HG charts do not carry them right now).
- MAJOR the tallest thrust lost its ratio label in a ~100 px pane: a label with no room above / below goes beside the bar.
- MINOR the box: no title row, nothing the bars show (his pane-read rules 11-16 / 11-24): line 1 the thrust, line 2 the conclusion.
  The box still covers the newest bars when the right margin is narrower than it (as the Range / Volume boxes).
- MINOR a zero-price candle = broken (flat at the last close); ratios "0.05x" / "12x"; the ratio compares within the session (17:00 CT);
  a hovered candle older than the candles kept shows no thrust; the mouse leaving is also noticed in draw (weekend, no ticks);
  one label tracker per side.
- Not changed: the value array is not written (nothing in IRT reads it); red bars go BELOW the zero line like his RTL histogram (his
  11-18 rule says bars up from zero - asked him).

## Files
SotLogic.h (engine, SDK-free), Sot.cpp (host, from VolRead's host pattern), tests_sot/ (t_sot.cpp, t_sot_host.cpp, mock/irtsdk.h, fixtures),
tools\gex-build.bat (call :one Sot lsSOT ... + Sot in the :status list).

## Tests
- t_sot.cpp 61 / 0 on es_1201, nq_1201, es_1203 (after the review: float ticks, labels vs labels and bars in 2D, his 100 px pane
  with 22 px candles, the box clear of the bars, strict beyond, equal highs, session start, box rows): pivots = swd::pivots; every candle = his formulas evaluated bar by bar with Signal
  Statistics semantics (independent emulation); sides; ratios; layout inside the pane, up above / down below, labels never overlap;
  the box picks the latest thrust at or before the hovered candle.
- t_sot_host.cpp 22 / 0 on each fixture (after the review: the cursor still over the pane / gone with no calc, hover before any
  thrust, a zero-price candle, a float 0.01 tick on CL-like prices) under ASan / UBSan (mock SDK): no settings rows; one bar per visible thrust; chart thrusts =
  the engine; status file; the box (latest / hovered / mouse gone); scale; bars fed one at a time = one straight run; a forming
  candle beyond the leg = the dynamic pivot with a live thrust; a shorter history starts again; a broken (NaN) candle; destroy.
- MinGW against the real irtsdk.h: 0 errors, 0 warnings.

## Not verified (needs his IRT)
- Parity with his RTL on his chart: put sot_highs_wave / sot_Lows_wave next to lsSOT once and compare a few bars.
- How his ZZO "dynamic" signal treats the forming leg on HIS chart (the plugin moves the live bar with the leg).

## 1.0.1 (2026-12-13 12:50 CT) - "also for the sot line create a subtle gray 0 line"
- A 1 px dark grey (0x404040) zero line across the pane, drawn first (under the bars). t_sot checks it.

## 1.0.2 (2026-12-13 13:02 CT) - "remove the ratios on top of the sot bars"
- The ratio labels above / below the bars are gone. The bars, the zero line and the info box stay; the box's line 2 still says
  Shortening / Lengthening (the ratio is under / over 1.0x), and the status file keeps the ratio per thrust (TH lines).
- Tests: t_sot 64 / 0 (es_1201, nq_1201, es_1203: no ratio labels in a 160 px or a 100 px pane); t_sot_host 22 / 0 on each fixture
  (no labels drawn, VERSION,SOT 1.0.2). The 1.0.1 header fails 6 checks (the test catches labels). MinGW vs the real irtsdk.h: 0 / 0.

## 1.1.0 - Momentum 40 (2026-12-14)
- Requests (CT): 11:49 "also for the sot indicator add a momentum 40 period on it also in darkgray . show mockup"; 11:53 "use 3 period
  smoothing"; 11:53 "build" (sot-mom-mockup.html v3, option A recommended: own scale sharing the zero line).
- What: Momentum 40 = the close minus the close 40 candles back (his Momentum indicator's formula with interval 40), averaged over the
  last 3 candles (simple). A dark grey (0x808080) 2 px line on its OWN scale - the biggest |value| on the visible candles reaches the pane
  edge less 4 px - sharing the SOT zero line, drawn under the bars (the box covers it). Its value at the last visible candle as a small
  dark grey label "Mom 40 (3) -39.17" left of that candle, above the line when positive, below when negative; skipped if it would sit on
  the box. The forming candle counts (live). The pane's axis is still the SOT points (scale() unchanged). No settings.
- Status file: a MOM line (rule + the latest value).
- Tests (before the review): t_sot 94 / 0 (+11 per fixture: formula = (c-c40) 3-candle average, none on the first 42 candles, one segment per visible pair,
  2 px dark grey, under the bars, own scale fills to the edge less 4 px, zero on the zero line and the sign above / below, the label text
  and place, never on the box, under 43 candles nothing, a wrong-size vector ignored, the status line); t_sot_host 25 / 0 on each fixture
  (+3: segments drawn with pen 0x808080 width 2 = one per visible pair, the label drawn, the status MOM line). MinGW against the real
  irtsdk.h: 0 errors, 0 warnings.
- Independent review (2026-12-14 ~12:10 CT): NOT READY -> fixed
  - HIGH the live value went stale: a close moving inside the forming candle's range skipped compute(), so the line end, the label and
    the status MOM line kept the old value (ES -1.17 vs -1.00). Now a close / open change updates the forming candle and its one
    Momentum value (momentumAt), without re-running the ZigZag. Host test: close-only change = momentumAt.
  - MEDIUM the label sat on a SOT bar (23-31% of windows), was crossed by its own line (66-72%) or vanished near the box. Now it is
    placed where it touches nothing: above the line over its width, below it, the top / bottom edge, the left corners; dropped only
    if all fail. Test: every window end of the fixtures, live edge and scrolled back - 0 touches, shown in 2,286 of 2,290.
  - LOW the 2 px grey pen stayed in force for the bars / box: reset to 1 px after the line (host test).
  - LOW draw cost zoomed out: one pen, one polyline (a new start only where the line breaks), and candles in one pixel column merge
    into one vertical stroke: at most 2 segments per pixel column (2,868 candles at 0.3 px -> 1,600 segments).
  - Minor: "+0.00" / "-0.00" -> "0.00"; a broken (0) close gives no value instead of a full-price spike; stale header comments.
  - Tests after the fixes: t_sot 109 / 0, t_sot_host 28 / 0 on each fixture (ASan / UBSan); MinGW vs the real irtsdk.h 0 / 0.

## 1.2.0 (2026-12-14) - Momentum 40 green + Momentum 80 red, 1 px
Rassul 2026-12-14 CT: 19:20 "also add 80 period momentum in red and turn the existing 40 momentum green .. show mockup", 19:22 "can you
make bot lines thinner", 19:23 "build" (sot-mom-mockup-v5.html).
- Momentum 40 turns green (was dark grey); Momentum 80 added in red = the close minus the close 80 candles back (4 hours on 3-min), the
  same 3-candle simple average; both lines 1 px (were 2 px), under the bars, on ONE momentum scale (the biggest |value| of either line on
  the visible candles fills the pane less 4 px) sharing the SOT zero line. Red is drawn first, green over it.
- Each line's value as a label in its colour ("Mom 40 (3) -39.17", "Mom 80 (3) -34.83") left of the last visible candle, placed where it
  touches no bar, no line, the box or the other label (the 1.1.0 candidate spots plus a second row of spots).
- Host: a new pen and a new start per line colour (the green line never joins the red line's end); the live forming candle updates both
  values. Status: MOM (green) and MOM80 (red) lines. Momentum 80 needs 83 candles (none before).
- Tests (before the review): t_sot 145 / 0 (+ (8): the 80 formula, green / red 1 px segment counts, red under green under the bars, the shared scale at the last
  candle, both labels with the right values / colours, 0 touches over every window end in 100 / 160 px panes live and scrolled back, 80 alone,
  a wrong-size 80 ignored, under 83 candles, status), t_sot_host 29 / 0 on each fixture (two colours, the green line's own start, both labels,
  the pen reset), ASan / UBSan clean; MinGW vs the real irtsdk.h 0 / 0.
- Independent review (2026-12-14 ~19:45 CT): no blockers. Fixed from it: when the spots near the last candle are taken, a label now tries
  the same rows one and two label-widths further left (beside the other label) before the pane's left corners - no Mom 40 label 1.1.0
  showed is lost, and at the live edge both labels sit near the last candle in 98%+ of windows (100 / 160 px panes, 8 / 22 px candles).
  Tests added: those rates per pane size / candle width (live and scrolled back), 0 touches, the 82 / 83 / 84 candle boundary, the shared
  scale only when segments end at the last candle, the live Momentum 80 value and label (host). The FILE comment lists MOM / MOM80.
- Tests after the review: t_sot 202 / 0, t_sot_host 30 / 0 on each fixture (ASan / UBSan); MinGW vs the real irtsdk.h 0 / 0.

## 1.2.1 (2026-12-14) - Momentum 80 removed, Momentum 40 grey again
Rassul 2026-12-14 20:44 CT: "on the sot indicator, get rid of the 80 period and go back to having 40 period in gray".
- The host no longer computes or passes Momentum 80 (no red line, no Mom 80 label, no MOM80 status line); Momentum 40 is dark grey
  (0x808080) again and stays 1 px (his 19:22 "make bot lines thinner"). The engine keeps its two-line path (tested, unused).
- Tests: t_sot 202 / 0, t_sot_host 28 / 0 on each fixture (one grey 1 px line, the Mom 40 label, no Mom 80, status MOM grey / no MOM80),
  ASan / UBSan clean; MinGW vs the real irtsdk.h 0 / 0. A revert onto the reviewed 1.1.0 host path and the reviewed 1.2.0 engine.
