# lsCobSignal 1.28.0 / CobSignalLogic 1.23.0: the CoB pullback Rev on the universal trigger (2026-12-18)

## Request
Rassul 14:30 CT "rev - yes", answering "Cob Signal's own pullback Rev still uses the old blue-dot rule. Should it move to the trigger too?"

## What changed
After a drawn CoB, each pullback's Rev is the FIRST candle that meets all 6 conditions of the universal trigger. The pivot is the pullback's pivot candle: its lowest low so far (bear: its highest high).

1. **EXPANSION.** The candle's range is bigger than the candle before it and bigger than ATR 3, and ATR 3 is above ATR 8.
2. **CONTRACTION.** On the candle before, ATR 3 was under ATR 8, or that candle was smaller than the one before it.
3. **COLOUR.** The CoB's colour.
4. **PIVOT.** It is the pivot candle or one of the 3 after it, its low is under the pivot's high, and its low is within 1 x ATR 8 of the pivot's low.
5. **STRONG CLOSE.** It closes past the prior candle.
6. **CLOSE PAST THE CANDLE'S OWN VOLUME POC.** If the POC isn't loaded, this check is skipped.

The 1.16.0 blue-dot candle rule is replaced. These stay as they were:
- the pullback volume rule (<= 0.5x of the wave);
- up to 3 Revs per CoB;
- the end on a close through the origin;
- the Pb / Lvp drawing gate.

`COBS_REV_TRIG 0` or `Engine::revTrig = false` gives the old rule. RevMark.pvIdx = the pivot candle used.

## Tests
- test_cobsignal_mdb126: 107 pass. New block [9] on ES (~20k candles):
  - 9 Revs on the trigger vs 17 on the old rule.
  - Every Rev passes an independent trigger re-check on its pivot.
  - The volume rule and the 3-Rev cap hold.
  - POC not loaded = the same Revs; POC at the high = no bull Rev; POC at the low = no bear Rev.
- Older suites (revpb, htf, 190, 1120): identical with the new header, with COBS_REV_TRIG=0, and with the 1.22.0 header.
- t_stops2100 (Price Wave): cobs 1.23.0 pin.
- MinGW against the real SDK: CobSignal, ZzoCombo, SweepCobZig, WavePOC all 0 errors, warnings at baseline.

## Not verified
Needs his IRT restart.
