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
