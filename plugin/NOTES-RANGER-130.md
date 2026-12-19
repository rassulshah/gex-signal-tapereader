# RangeRLogic 1.3.0 - the universal trigger without contraction (2026-12-18 ~19:00 CT)

Rassul 18:33 CT: "remove the condition that the bar before the buy  bar is smaller than the bar before it.. do you understand"; 18:42 CT: "no , i am saying that contraction is not required".

## What changed
- Condition 2 (CONTRACTION) is removed from `rgr::rangeTest`. Before (1.1.0 - 1.2.0): on the candle before the trigger candle, ATR 3 under ATR 8, or that candle smaller than the one before it. Now neither is checked.
- The universal trigger is now: 1 expansion (bigger than the candle before and than ATR 3, ATR 3 over ATR 8), 3 colour, 4 pivot (the pivot candle or up to 3 after it, low under the pivot high, within 1 ATR 8 of the pivot low), 5 strong close past the candle before, 6 close past the candle's volume POC (not loaded = skipped).
- One header, so it changes every user: Price Wave Buy / Sell and the delta arrow (SweepCob family), the Range pane R (lsRangeRead / lsVolRead), lsBreakout / lsBreakout1 PB Rev, lsCobSignal Mub / Mdb and the CoB pullback Rev. The plugins' own version numbers do not change; RangeRLogic 1.3.0 is the change.

## Effect (test data)
- Range pane R, ES Nov 20-21: 73 R candles (54 with the 1.1.0 contraction, 44 with 1.27.3's ATR-only contraction). ES day file: 25 (21 before); HG Dec 11 8:30 AM - 1:30 PM: 8:51 green and 9:18 red added.
- Cob Signal Mub / Mdb on the test days: 26 (12 before).
- More triggers everywhere: expect more Buy / Sell, R, Rev and Mub / Mdb marks.

## Tests (all pass)
- t_trig280 13 (the made-up candles now pass on expansion alone; the bar re-check no longer requires contraction), t_poc2100 23, t_bs2110 20, t_dt1994 46, plus the Price Wave regression set.
- t_vr1270 47 (counts and the HG list updated, 8:33 now passes the range test), t_vr1300 13, t_vr1280 17.
- test_bo1300_trig 54, test_cobsignal_mdb126 107 (their independent rules drop contraction).
- MinGW syntax (real irtsdk.h): SweepCobZig, Breakout, CobSignal, RangeRead - 0 errors, warnings at baseline.
- Note: test_bo1300_trig does not build with -Werror because of a pre-existing misleading-indentation warning in BreakoutLogic.h line 1157 (not from this change).

Not verified on his IRT until the next restart.
