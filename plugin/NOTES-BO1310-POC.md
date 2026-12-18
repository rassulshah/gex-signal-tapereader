# lsBreakout 1.31.0 / BreakoutLogic 1.30.0: the PB Rev's 6th condition (2026-12-18)

## Request
- Rassul 11:39 CT: "for bullish , price needs to close above the poc of the candle and vice versa for bearish".
- 12:1x: "Skip the POC check" when the volume at price isn't loaded.

## What changed
- The trigger Rev (and BRO) also closes at least a tick past its candle's own volume POC (revPocOk).
- The POC comes from the volume at price lsBreakout already reads (vapAt rows): the biggest row. On a tie, bull takes the highest row and bear the lowest.
- No rows = skipped.

## Tests
- test_bo1300_trig: 54 pass. New block [7] on ES, NQ, GC and 6E:
  - not loaded = the same Revs;
  - POC at the high = no bull Rev, bear Revs unchanged;
  - POC at the low = no bear Rev;
  - POC in the middle: every Rev closes past it.
- MinGW (Breakout, Breakout1, WavePOC): 0 errors; the same 5 old warnings.

## Not verified
Needs his IRT restart.
