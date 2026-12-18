# lsRangeRead / lsVolRead 1.30.0 - the Range pane's R is the universal trigger (2026-12-18)

## Requests (CT)
- 09:52 "what are the conditions for displaying R on the price range ?"; 09:55 "for condition 2 , it could also be that the range of that bar is smaller than the range of the bar before it"; 09:58 / 09:59 the names: 1 expansion, 2 contraction, 3 colour, 4 pivot, 5 strong close - "the trigger looks for expansion after contraction from a pivot and confirms with a strong close"; 10:01 "we will use this as a universal trigger".

## Change
- RangeRLogic 1.1.0: CONTRACTION = ATR 3 under ATR 8 on the candle before, OR (new) the candle before smaller than the one before it. Expansion, colour, pivot, strong close and one R per swing unchanged.
- VolRangeLogic 1.29.0 (no code change, the shared header), VolRead.cpp VR_VERSION 1.30.0 (setVersion), RangeRead.cpp 1.30.0 (gex-build line).
- Dec 1-18 replay: GC 367 -> 452 R's, ES 330 -> 415, NQ 400 -> 473, CL 271 -> 352. Price Wave 2.8.0 uses the same R after its pullback tests.

## Tests
- tests_volrange/t_vr1270.cpp 47 pass (counts: its ES day fixture 21 R's (was 19), ES Nov 20-21 54 (was 44); HG Dec 11 8:51 AM green new - ATR 3 already over ATR 8, the candle before smaller; every range-test candle = expansion after contraction); t_vr1280 17 pass.
- The other suites: the same failures as before this change (old fixtures, see reg280b).
- Not verified on his chart: needs his IRT restart.
