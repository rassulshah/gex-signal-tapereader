# lsCobSignal 1.27.0 / CobSignalLogic 1.22.0: the Mub / Mdb's 6th condition (2026-12-18)

## Request
- Rassul 11:39 CT: "for bullish , price needs to close above the poc of the candle and vice versa for bearish".
- 12:1x answers: "Read it themselves"; "Skip the POC check" when not loaded.

## What changed
- The Mub / Mdb also closes at least a tick past its candle's own volume POC (Engine::cpocAt). Not loaded = skipped.
- lsCobSignal now reads IRT's volume at price:
  - VAP_REQUIRED;
  - BARSTATISTICS vpoc behind an exception guard;
  - only for that candle, and only within the last 2000 3-minute / 120 3-hour candles.

## Tests
- test_cobsignal_mdb126: 101 pass. New block [8], ES with injected CoBs:
  - not loaded = the same marks;
  - POC at the high = no Mub, the Mdb unchanged;
  - POC at the low = no Mdb;
  - POC in the middle: every mark closes past it.
- MinGW (CobSignal, ZzoCombo, SweepCobZig, Breakout, BlockProfile, LiqProfile): 0 errors, warnings at baseline.

## Not verified
Needs his IRT restart.
