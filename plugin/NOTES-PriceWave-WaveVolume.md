# Price Wave (lsSweepCob 1.2.0) and Wave Volume (lsZzoCombo 3.4.0), WaveStory.h 1.0.0 - 2026-11-30

Rassul 2026-11-30 CT: 06:21 "draw the wave as a histogram like the sweep cob"; 06:24 "add both reads to the right so they dont interfere
with the size of the bars ... i want something meaningfull and not too general"; 07:03 "i will call these two indicators price wave and
wave volume"; 07:07 "a Trend line which measures supply and demand waves"; 07:09 "a break line which makes it very obvkous that there is
breakout supply or demand ... consider shortening , levels etc"; 07:11 "remove the effort reward line for now"; 07:13 "key price levels
as context"; 07:15 "the ratio of the volume wave should be centered ... intensity ... in the color ... everythign should be live";
07:32 "ok build"; 07:37 "the break line should be on top , below that there should be trend line . and below that ... an mbo line";
07:51 "go" (after the replay page).

## What changed
- Price Wave pane (was Sweep Cob): title; right of the last candle row 1 = the event (BREAK on a bar of its colour / failed break /
  retest / swept / broke / testing a level / shortening / near), row 2 = Trend (the last 3 up waves against the last 3 down waves, in
  ticks, widening / narrowing / steady / flipped). Waves, Cob, Lvp, the tune file: unchanged. The nightly scanner is unaffected.
- Wave Volume pane (was Cob Reader): one flat block per wave (was a ramp), the ratio centred over every block, bright at 2.0x+ and dim
  under it, the wave in progress by the same rule; right of the last candle only: this wave against the one before it (0.33 = his
  light pullback), Trend (lots), the order-flow line (stop bursts on his SR scale, a run at a level, a climax - from the stop-run
  journal lsFlexLevels\SR\<MKT>-<spb>-<session>.csv, read at most every 10 s; the first 20 candles after a start / gap and bursts of
  under 8 orders are not counted), the Cob line. The verdict / "Watch -> idea" read of 3.2.0 - 3.3.3 is not drawn.
- BREAK = distance 1.8x+ AND volume 1.5x+ of normal for the time of day (median of the same half hour on earlier sessions) AND it took
  out the previous swing or closed beyond a key level; shown until half of it is retraced. Shortening = each push a fifth shorter.
- Facts only, no trade idea: the study of 2026-11-30 (wave_read_study RESULTS.md) found none of these descriptions predicts direction.

## Tests
- tests_wavestory/t_wavestory.cpp: Trend, event line, Wave Volume lines, fit - ASan / UBSan, -Wall -Wextra -Werror: passed.
- Replay (outputs pw120/replay): both panes drawn by this code over the 2026-11-25 session, 7 markets, 3 moments + stats; ASan clean.
- Syntax: SweepCobLogic.h + ZzoComboView.h with -Wall -Wextra: no warnings. tests_sweepcob t_swc / t_tune: the same result as before.

## Not verified - needs his IRT
- The MSVC build (out\SweepCob.compile.txt, ZzoCombo.compile.txt) - ZzoCombo.cpp's host code (the journal reader, title) was not
  compilable off the PC. The look on his charts in 2+ markets (overlaps with the price axis, the read's room right of the last candle).
- Level lines only in regular hours (the pane's level table is filled at the first regular-hours bar).
- The order-flow line needs the stop-run journal: nothing for hours when Investor/RT was closed.
