# lsRevRead 0.54.0 - the stop-run sequence on the bars (SeqMarks.h 1.0.0), SRLogic 1.2.1 / SRBack 1.1.1

Requests (Rassul, 2026-11-30 CT): 09:28 "i like to see the entire process like the SR the HL and when there are no more stops with the new
label etc. i didnt see this on the bars in the indicator"; 09:29 "also F for fuel right ?"; 09:31 "lets include H and R for reclaims";
SR placement question answered "On the stops candle"; 09:31 "go and make sure you design it right".

## What changed
- SR is drawn on the candle where the stops fired through a key PRICE level (lsSR journal run, burst 1.5x+, Moderate+ against the typical
  key-level run - the Stop Run line's own numbers). The old SR (on the reversal candle with a 1.9x+ label after a reclaimed run) is not drawn.
- After a run, on the candle where each happened (8 candles, once per run): F big fuel, U stops used up, H hit back (market orders, the Hit
  back half's H), HL hit back limit (book pressure at the label threshold, at / beyond the level), R reclaim (close back across the level;
  a second R when the first reclaim was lost and made again).
- At most 2 letters per candle (SR > R > H > HL > U > F), all recorded; green = the sequence under a low, red = above a high.
- No local-swing letters (2026-11-30 00:23 CT "lsr basically at every swing break"; last night's record: 41 LSR vs 5 SR on ES).
- Record: RevRead\sqm-<MKT>-<spb>.txt (SQM|1); decided at the candle's close, drawn from the record - no repaint.
- SRLogic 1.2.1: the burst normal is seeded from the session journal after a restart (today 9:15: 25x - 38x, then too small).

## Checked
- tests_sqm/t_sqm.cpp (ASan/UBSan, -Werror): sequence, mirror, same-candle SR + R, price-level filter, window, record. t_seed.cpp: the seed.
- Replay ES / NQ 11-25, 11-26, 11-27, 11-30 from the plugin's own records: 2 - 5 SR per session; the C++ header and an independent Python
  replay agree on all 47 lettered candles; marks(i) on the series cut at i == on the full series (no repaint).
- MinGW syntax check against the real irtsdk.h: lsRevRead, lsRevReadMarks, lsSR - no new errors or warnings.

## Not verified - needs his IRT
- F and H in live use (their inputs are not recorded per price, so they are not in the replay).
- The letters' placement over the bars on his chart (overlap with ratio labels) - check with a ChartView export after his restart.
- H is only known for candles in view; nothing is decided while the chart is scrolled away from the last candle.
