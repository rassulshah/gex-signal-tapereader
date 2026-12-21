# Universal trigger 1.4.0 — green candle closing above the prior candle's high (2026-12-21)

Rassul 2026-12-21 04:42 CT: "update universal trigger to green bar , close above high and vice versa".

## What changed (RangeRLogic.h 1.4.0 — one copy shared by every use)
- The trigger is now: a GREEN candle that CLOSES ABOVE THE PRIOR CANDLE'S HIGH (bearish: red, closes below the prior candle's low), at the pivot — the pivot candle or one of the 3 after it, its low back under the pivot candle's high and within 1 x ATR 8 of the pivot low (unchanged; without it every green candle closing above the prior high would fire).
- Switched off: 1 EXPANSION (bigger than the candle before and ATR 3, ATR 3 over ATR 8) and 6 CLOSE PAST THE CANDLE POC (EXPANSION_ON / POC_ON = false; the POC is no longer read).
- Every use changes together: Price Wave's R / blue dot after Tst / Tbo / Tor / Tpoc and its Buy / Sell, the Range pane R, lsBreakout's PB Rev, lsCobSignal's Mub / Mdb / Rev. BreakoutLogic.h / CobSignalLogic.h only skip the POC read (no rule change of their own).
- More R's: ES Dec 11 RTH 16 (was 10), the whole day 44 (was 25), ES Nov 20-21 126 (was 73), HG Dec 11 RTH 12 (was 4).

## Tests (ASan / UBSan), all updated to 1.4.0 and passing
t_trig280 13/0, t_poc2100 19/0, t_rr192 12/0, t_bs2110 20/0 (unchanged), t_vr1300 9/0, t_vr1270 47/0, test_bo1300_trig 49/0, test_cobsignal_mdb126 105/0. MinGW -fsyntax-only against the real irtsdk.h: SweepCobZig.cpp, RangeRead.cpp, Breakout.cpp, CobSignal.cpp — 0 errors.

## Not verified — needs his IRT
The R / blue dots on his charts after the restart (more of them than before).
