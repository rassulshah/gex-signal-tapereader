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

# Price Wave 1.91.0 - THE PULLBACK LIMIT (2026-12-12)
Rassul 11:05 CT "regarding pullbacks and tests / badges, only look upto 4 pullback waves. also if there is a wave that is bigger or has
more volume than the rly or is a rly dn , stop looking for pullback/tst .. do you understand" (ES Dec 11: the Tor on the 6th down-wave
after the 10:36 AM Rly "is not valid and its R and blue dot are not valid"), 11:11 "go" (the pane numbers); 11:25-11:26 "the low fo the
rly was taken out so stop looking for pullbacks tests", "even if it was touched , it would invalidated looking for pullbacks" (NQ Dec 11,
the Tor 98% after the 5:57 AM PhrH Rly).
- A Rly / Cob's tests (Tst, Tbo, Tor, Tpoc, TLpoc) come only from its first 4 pullback waves.
- The look stops at the first pullback wave whose Price Wave distance ratio or Wave Volume ratio PRINTS above the Rly / Cob's
  (equal = goes on), or whose pivot touches / takes out the Rly / Cob's origin (a quarter tick allowed) - that wave gets no test either.
  An opposite Rly / Cob or a newer same-side Rly / Cob ends it as before. 3-hour charts: the distance ratio only (no volume rule there).
- No test = no R = no blue dot; an R after an allowed test must come by the candle where the first cut pullback starts (review fix).
- LRA_PBA_ (Limit Profile ENT zones, Pullback Read): the pullback is no longer "active" once the look is cut.
- Note: a Tor whose pivot sits exactly at the origin low (a double bottom) is now removed - "even if it was touched".
Tests: tests_sweepcob/t_lim191.cpp 39/39 (ASan/UBSan, -Werror), incl. his ES Dec 11 chart (10:54 Tor + R stay, 13:27 Tor + R gone) and
NQ Dec 11 chart (the 6:48 AM pullback takes out the 5:57 Rly's origin - no badge after it). The whole Price Wave suite: the same results
as 1.90.0 (the known older fails unchanged). MinGW real-SDK syntax check: 0 errors, no new warnings. Independent review: one bug (the R
look ran past the cut) fixed; live-wave volume as the pane; PBA active.
Not verified - needs his IRT: the MSVC build; the look on his charts.
