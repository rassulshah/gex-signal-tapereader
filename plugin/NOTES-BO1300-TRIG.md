# lsBreakout 1.30.0 / BreakoutLogic 1.29.0 — the PB Rev on the universal trigger (2026-12-18)

## Request
- Rassul 2026-12-18 10:01 CT: "we will use this as a universal trigger. you can update the R after the pullback tests and anywhere we use a trgger to use this trigger."
- 10:5x CT, item 2 of 7 (lsBreakout's PB "Rev"): "Use the trigger (Recommended)".
- The trigger (09:58–09:59 CT): "expansion after contraction from a pivot and confirms with a strong close".
  - 1 expansion
  - 2 contraction
  - 3 colour
  - 4 pivot
  - 5 strong close

## What changed
After a Pb (and the thrust off a Rly Pboc, the BRO record), the Rev is the FIRST bar from the Pb pivot bar on that meets all of these:

1. **EXPANSION.** Its range, in whole ticks, is bigger than the candle before it and bigger than ATR 3, and ATR 3 is above ATR 8. ATR 3 and ATR 8 are the exponential true range of RangeRLogic.h.
2. **CONTRACTION.** On the candle before, ATR 3 was under ATR 8, or that candle was smaller than the one before it.
3. **COLOUR.** Green (BD: red).
4. **PIVOT.** All three of these hold (bear is the mirror):
   - It is the Pb pivot bar or one of the 3 bars after it.
   - Its low is under the pivot bar's high.
   - Its low is within 1 x ATR 8 of the pivot low.
5. **STRONG CLOSE.** It closes above the prior bar's high (BD: below its low).

This replaces the 1.27.4 thrust rule (range > 0.8 x ATR(13) with a close past the prior bar, or >= 1.2 x ATR(13)). Nothing else changes:
- one Rev per Pb;
- the wave-over and traded-beyond-the-pivot breaks;
- provisional Pbs;
- the records (BRV / BRO).

The BO indicator draws nothing since 1.29.0 (records only). So the change shows in the Rev records that the nightly pb_rev study reads.

`BKO_REV_TRIG 0` (compile-time) or `Engine::revTrig = false` gives the old thrust rule. The older test suites build with it (run_tests.sh CXX / CXX0).

## Tests (Linux, ASan / UBSan)
- **test_bo1300_trig: 34 pass.**
  - Real 3-minute bars: ES, NQ and GC week, ES 10-28..30, 6E 11-04..05.
  - Every Rev re-checked by an independent rule (own ATR 3 / ATR 8): all pass.
  - Each one is the first bar from the pivot that passes.
  - Bar-by-bar replay = one straight pass (no repaint).
  - Counts:

    | Market | Trigger | Old rule | Same Rev bar |
    |---|---|---|---|
    | ES week | 37 | 99 | 33 |
    | NQ week | 38 | 81 | 37 |
    | GC week | 33 | 79 | 29 |
    | ES 10-28 | 11 | 34 | — |
    | 6E | 4 | 8 | — |

    The trigger is stricter: about 40% as many Revs.
- **Older suites with BKO_REV_TRIG=0:** identical to the 1.28.0 header.
  - Pass/fail counts: test_bo190_rev 12/13, 1190_rev 9/3, 192_rev 6/0, 192_prov 16/1, 1220_book 11/1, 1230_reva 7/1.
  - Their failures are older pins, unchanged.
  - The rest (host, hide, pdoc, entry, retrace, pbt, pct, rlyhbo, rlytrend) are identical with the trigger on or off.
- **MinGW vs the real irtsdk.h:** 0 errors; the same 5 old misleading-indentation warnings as before (Breakout and Breakout1).

## Build
gex-build.bat: RangeRLogic.h added to the hash lists of WavePOC, Breakout, Breakout1, CobSignal, ZzoCombo and ZzoComboMarks.

## Risks / not verified
- The nightly pb_rev study's PARITY row `pbrev_atr_x 1.2` and the pb-rev skill text describe the old rule. They will flag "needs rewrite" until updated (LRA code is not changed in trading hours).
- PB Rev results measured before today were on the old rule.
