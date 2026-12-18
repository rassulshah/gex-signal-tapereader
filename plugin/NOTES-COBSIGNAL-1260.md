# lsCobSignal 1.26.0 / CobSignalLogic 1.21.0 — the Mub / Mdb on the universal trigger (2026-12-18)

## Request
- Rassul 2026-12-18 10:01 CT: "we will use this as a universal trigger. you can update the R after the pullback tests and anywhere we use a trgger to use this trigger."
- 10:5x CT, item 3 of 7 (Cob Signal's Mub / Mdb): "Use the trigger (Recommended)".

## What changed
After a drawn Lvp, the Mub (bull CoB) / Mdb (bear CoB) is the FIRST candle that meets all of these:

1. **EXPANSION.** Its range, in whole ticks, is bigger than the candle before it and bigger than ATR 3, and ATR 3 is above ATR 8. ATR 3 and ATR 8 are the exponential true range of RangeRLogic.h, kept per candle in Engine::RS.
2. **CONTRACTION.** On the candle before, ATR 3 was under ATR 8, or that candle was smaller than the one before it.
3. **COLOUR.** The CoB's colour.
4. **PIVOT.** All three of these hold (bear is the mirror):
   - It is the Lvp pivot candle or one of the 3 candles after it.
   - Its low is under the pivot candle's high.
   - Its low is within 1 x ATR 8 of the pivot low.
5. **STRONG CLOSE.** It closes above the prior candle's high (Mdb: below its low).

None of these:
- **No passing candle in those 4 candles:** no Mub / Mdb for that Lvp.
- **Price takes out the CoB wave's origin first:** cancelled, as before.

This replaces the 1.14.0 blue-dot rule (Thrust and PIC 1.20+, no time limit). Nothing else changes:
- the strength line still shows the thrust;
- it is drawn only after a drawn CoB;
- the AlignRead gate is unchanged;
- it is decided at the candle's close and never repainted.

`COBS_MDB_TRIG 0` or `Engine::mdbTrig = false` gives the old rule.

## Tests
- **test_cobsignal_mdb126: 97 pass** (ASan / UBSan, -Werror).
  - Real ES (~20k candles), GC 11-03 and 6E 11-05, plus a run with synthetic CoBs injected to get many more Lvps.
  - Every Mub / Mdb passes an independent re-check of the rule (own ATR 3 / ATR 8). Each is the first passing candle from the Lvp pivot.
  - Marks land on exactly the Lvps that have a passing candle in their 4 candles.
  - The strength-line thrust is the same as before.
  - Prefix runs decide only marks the full run keeps, unchanged (no repaint).
  - The old rule still works with mdbTrig false.
  - Counts: 59 Lvps; 19 Mub / Mdb on the trigger vs 53 on the old rule.
- **Older suites** (1120, 190, aln120, aln122, aln123, fib, htf, lvp, revpb): identical results with the old header, the new header, and COBS_MDB_TRIG=0. Their failures are older pins, unchanged.
- **MinGW vs the real irtsdk.h:**
  - CobSignal: 0 errors, 0 warnings.
  - ZzoCombo, WavePOC, BlockProfile, LiqProfile, SweepCob, Breakout (with this header and BreakoutLogic 1.29.0): 0 errors.

## Not changed
The CoB pullback "Rev" of lsCobSignal (1.16.0: a blue-dot candle with the Pb / Lvp gate) still uses its own rule. Ask Rassul whether it should move to the trigger too.
