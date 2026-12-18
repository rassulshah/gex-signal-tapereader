# lsRangeRead / lsVolRead 1.31.0, VolRangeLogic 1.30.0, RangeRLogic 1.2.0 (2026-12-18)

## Request
- Rassul 11:39 CT: "i want to add 1 more thing about the universal trigger .. for bullish , price needs to close above the poc of the candle and vice versa for bearish".
- 12:1x answers:
  - "Skip the POC check" when the candle's volume at price isn't loaded.
  - "Read it themselves" (the Range pane reads its own candle POC).

## What changed
- The Range pane's R gets condition 6:
  - A green R closes at least a tick above the candle's own volume POC; a red R closes at least a tick below it.
  - Not loaded = skipped.
- lsRangeRead reads IRT's volume at price:
  - VAP_REQUIRED on the Range build only;
  - BARSTATISTICS vpoc behind an exception guard;
  - only for a candle that passed the other 5 conditions;
  - only within the last 2000 3-minute / 120 3-hour candles.
- lsVolRead (the Volume pane) is unchanged and never asks for a POC.

## Tests
- t_vr1300 (new): 13 pass, on ES and HG Dec 11.
  - Not loaded = the same R's as before.
  - POC at the high = no green R; at the low = no red R.
  - POC in the middle: every R closes past it.
  - Asked only for candidates; the Volume pane never asks.
- t_vr1270: 47 pass (status version line updated).
- t_vr1280: 17 pass.
- MinGW vs the real irtsdk.h: VolRead and RangeRead 0 errors, 0 warnings.

## Not verified
- Needs his IRT restart.
- VAP_REQUIRED on a pane (not the price chart) is new for this plugin. Check that the Range pane still loads and its R letters show.
