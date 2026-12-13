# TgPoc (target POC) - lsLiquidityColumn 1.3.0 (LiqProfile.cpp 1.8.0) + Price Wave 1.93.0; Range Read 1.28.4 (2026-12-12)

## His words
- 17:48 CT "like the Tlpoc , i want to identify target poc too ... do you understand?"; 17:58 "TgPoc" (the name); mockup v1.0 (6 copper
  Rlys, real order data) 18:13 "it looks correct , which one did you use" (= the highest-ratio box); 18:14 "yes" (build, ~1.5-2 h, $20-28).
- 18:18 "on the range , remove the breakout B , we will only look for R reversals".
- 18:23 "lets replace it with Bi , which is the opposite of a breakout, it is a break in, similar to the concept of a spring" - NOT built:
  definition questions + a mockup estimate sent; waiting for his answers.

## TgPoc (LiqProfileLogic.h 1.8.0 lqp::tgPocAt)
- The busiest price in the target liquidity: the shown target box (1.5x+) with the highest ratio (Targets::top first, then the others by
  ratio, the nearer to the extreme on a tie); in it the single price with the most lots x seconds (the boxes' own measure) among the prices
  whose big orders STILL rest there (30 s+ at that price). Pulled = the next busiest resting price; nothing resting in that box = the next
  box. Frozen with the boxes (once price trades past the extreme: the orders resting then). alt = the same pick from the first shown box out
  from the extreme (the other rule; the nightly compares both).
- Column (LQP_COLUMN): header "LPoc x \xB7 TgPoc y" (one line when it fits the slot, else the TgPoc on its own line under the LPoc), a violet
  line from the extreme candle to the price area's edge (as the LPoc line); status COLUMN_TGPOC; history per closed candle -> LRA_TGC_ (the
  LPoc record's format, allowance field unused) for Price Wave; TG event lines (TgPoc + alt) for the nightly.
- Price Wave 1.93.0 markTgPoc: on the column's wave, the first candle after the extreme candle that reaches the TgPoc of the candle before
  (up: high at / over it; down: low at / under it) gets a violet "TgPoc" badge (line 1 black) with the extension (line 2 white) over the
  candle (under it after a down Rly / Cob). The look ends at a trade through the origin. A reached one on a closed candle is kept (tgKeep;
  TGP lines in the tests file) - no repaint when the column moves on or IRT restarts. Not on the 3-hour charts.
- Nightly lra.liqcol_score 1.1.0: per market the TgPoc vs alt - waves, reached, stalled (1 ATR back first) / ran on (0.5 ATR past first);
  Price Wave's TgPoc badges counted. LEARNING only (compared, nothing deployed).

## Range Read 1.28.4 (VolRangeLogic 1.27.4)
- B_ON false: no B bars (colour or letter). Only the R.

## Independent review (fixed)
- A kept TgPoc hit could go to a later Rly from the same origin price (two badges on one candle; a wrong TGP line kept for good): TgKeep now
  carries the Rly's extreme candle (TGP field 9); a keep applies only to that Rly. Test: t_tgpoc193 (two Rlys from one origin).
- Pulled orders still counted for their price: the TgPoc measure now counts only the orders STILL RESTING (an order = its price + its time
  there); 400 lots pulled + 10 left at one price lose to 60 resting at the next. Test: t_tgpoc.
- The nightly counted every TG line as unreadable (read_events): skipped there (read by read_tg). Test: test_liqcol_score.
- Back-fill cost: once the targets froze the TgPoc is reused (no rebuild per candle); the history loop has a 15 ms budget per pass; the
  history's buildTargets skips the fills scan.
- A half-built history could give a badge against an old value: LRA_LPC_ / LRA_TGC_ are published only once the history caught up with the
  closed candles; Price Wave keeps / records a hit only 10 s after the TgPoc feed arrived.
- The TgPoc line is 1 px (the mockup), the LPoc line stays 2 px.
- Left as is (noted): Python ends a wave's look at the next wave's first TG line (the plugin a little later); two waves hitting on one candle
  keep one; ties on a rounded ratio go to the nearer box.

## Tests
- tests_liqprofile/t_tgpoc.cpp (new) 17/17; t_lqc_host.cpp (+ TgPoc: header, both lines, LRA_TGC_, status) 29/29; t_lqp 105, t_lqn 32,
  t_lqc 111, t_lqc_rows 33, t_lqp_host 9, t_lcslot 5, t_lvq 38, t_review140 11, t_lqp_review 42 - all pass (ASan / UBSan).
- tests_sweepcob/t_tgpoc193.cpp (new) 20/20; the Price Wave suite unchanged from 1.92.0 (t_swc 2 / t_tune 3 old fails).
- tests_volrange/t_vr1270.cpp 45/45 (no B); t_vr1260, t_vr190, t_vr150_split, test_volrange_130 pass.
- test_liqcol_score.py 12/12 (+ test_tgpoc_reached_stalled_ran_and_alt).
- MinGW against the real SDK: SweepCob, SweepCobZig, PriceWaveHTF, PriceWaveHTFPane, WaveVolumeHTF, LiquidityColumn, LiqProfile,
  BlockProfile, MoneyFlow, Momentum, LevelsRead, VolRead, RangeRead - 0 errors, warnings as before.

## Not verified - needs his IRT
- The MSVC build; the header / line / badge on his charts; the TgPoc on live order data.
