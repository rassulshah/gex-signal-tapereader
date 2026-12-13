# lsRangeRead / lsVolRead 1.28.0 (VolRangeLogic 1.27.0) - 2026-12-12

## His words (Saturday 2026-12-12, CT)
- 12:51 "change the range inciator back to being the range from high to lo and being gray bars. add to averages on it  Exponential ATR 3 period and Exponential ATR 8 period"
- 12:54 "use a white line for the 8 period" / 12:56-12:57 "if the short term is below the white line , color it dark gray"
- 13:02 "color the gray bar green when the bar is above the 3 and 3 is above the 8 and the 3 was below the 8 before that  and the bar low is less than the dnpivot high"; "the candle also has to be green"
- 13:05 "the range should be bigger than the prior range" / 13:07 "now do  for the red bars also"
- 13:13-13:15 "also color for bars that meet conditions that are breakout or breakdown bars", "its basically the logic of the breakout bar that we already have,  if those bars meed the conditions"
- 13:17 "for the breakout bars , add a B on top of the bar and and R for the reversal bars" / 13:18 "from the pivot you can have at most 1 reversal bar and 1 breakout bar"
- 13:21 "the infobox stays as it is today" / 13:22 "build"
- Mockup: Range Read v1.27.0 (artifact 5DavYbAN7hT3sL2bYCFucF, version 15), ES Dec 11 8:30 AM - 1:30 PM.

## What changed (Range pane only; the Volume pane draws the same primitives)
- Bars grey again (1.26.0 coloured every bar like its candle).
- ATR 3 (cyan; dark grey while below ATR 8) and ATR 8 (white) lines: EMA of the true range, alpha 2 / (n + 1), seeded with the first true range; in the pane's unit (ticks); the pane's scale includes them. Values "ATR3 x.xx" / "ATR8 y.yy" (price units) right of the lines' end; the read moves right to make room only while it keeps both its columns, else no values.
- Range test: range > the bar before's, range > ATR 3, ATR 3 > ATR 8, ATR 3 < ATR 8 on the bar before.
- R green: green candle passing the range test, low under the high of the latest down-pivot candle. R red: the mirror. Pivots = Price Wave's 3-bar High / Low ZigZag (swc::Engine::addBar, REV_BARS 3), over the live bars.
- B: lsBreakout's BO / BD candle (its record) passing the range test, coloured by the record.
- At most one R and one B per pivot (the first). Letters R / B over the bar, B above R. Old CB / SR / BI letters only when the bar does not carry both R and B (2 letters max).
- Range pane: the texts of the bars are drawn after the bars, the lines and the dots (were interleaved with the bars); the Volume pane keeps its order.
- Status file: RB line (counts, the ATRs, the ZigZag leg) and RBW lines (the last 6 R / B bars).

## Decided at the candle's close (no repaint) - differs from the mockup
The mockup used the day's final pivots (hindsight). The indicator decides each bar at its close with the ZigZag as it stood then: in an up-leg the latest down pivot is the leg's confirmed low and the latest up pivot is the leg's highest candle so far (down-leg: the mirror). On ES Dec 11 that adds 4 bars the mockup did not show, all moves that turned straight away: 8:30 red, 9:15 green, 10:06 red, 12:03 red. Everything else matches the mockup: R 8:51, 9:00 red, 9:24, 10:18, 10:54, 11:45, 12:18 red, 12:27, 1:27 (11:06 dropped, 2nd of its pivot); B 9:33, 10:18, 1:03 red (8:33 and 12:12 not).

## Independent review (2026-12-12) - fixed
- A dead (unreadable) bar reset the pivot to "none" and let a pivot get a 2nd B: it now keeps the pivot before it (test: BO on 10:18 and 10:24 with a dead bar between - only 10:18 is a B; the test fails on the old code).
- The ATR 3 value was unreadable in dark grey: light grey (#9CA3AF) while ATR 3 is below ATR 8 (the line stays dark grey).
- The Volume pane draws its texts between the bars as before (identical primitives in identical order to 1.27.0).
- ATR 8 segments drawn first, then ATR 3 over them; no line point on dead bars (gap, not a drop to the floor); the values' room is measured from a fixed template (the read does not jitter as the live value changes digits); the Volume pane keeps none of the new per-bar data; SCAN_B 400 -> 1000; the Range description rewritten.
- Left as is: the tallest bar keeps 2 text rows (a 3rd text - R, B and the number - is dropped there rather than shrinking the bars); the ZigZag starts on the first chart bar (Price Wave keeps the newest 5,000) - pivots agree after the first legs.

## Tests
- tests_volrange/t_vr1270.cpp (fixture es_1211.txt, ESZ6 from his chart): 33 / 33 under ASan / UBSan -Werror - ATRs (7.67 / 5.70 at 8:30 AM), R and B lists, one per pivot, no repaint (part runs = full run), colours, lines, values, letters, narrow pane, forming bar, Volume pane, dead bar, reset, status.
- Updated for 1.27.0: t_vr1260 (Range grey again), t_vr190 / test_volrange_logic (lines are not texts), t_vr150_split (the Range read sits right of the values). Other old failures unchanged from before.
- Volume pane: identical primitives in identical order to 1.27.0 on the ES fixture (3 widths x 3 picks).
- MinGW against the real irtsdk.h: VolRead.cpp and RangeRead.cpp 0 errors, 0 warnings.

## Not verified - needs his IRT
- The 2 px lines (PNT setDrawPosition / drawLineTo, as SweepCobZig) in the Range pane; the values' room right of the last candle on his monitor.

## 1.28.1 (VolRangeLogic 1.27.1) - 2026-12-12 16:00-16:11 CT
- His words: 16:00 "the reversal needs to be within 4 bars and the low cannot be higher than 1 atr of the pivot low , do you understand"; 16:11 "i'll go with your recommendaiton" (ATR = ATR 8, the white line, on the R candle).
- An R is the pivot candle or one of the 4 candles after it; green: its low at most 1 x ATR 8 above the pivot candle's low; red: its high at most 1 x ATR 8 under the pivot candle's high (R_MAX_BARS 4, R_MAX_ATR 1.0). A candle that fails these does not use up the pivot's one R.
- ES Dec 11 8:30 AM - 1:30 PM: no change (9:15 passes: low 14.50 over the pivot low, ATR 8 15.00); all day 27 R (28 before: 6:24 AM red dropped). Test data, 5 sessions: 200 R (226 before), the late ones 5-10 candles after the pivot and a few too far from the pivot price.
- Independent review: correct, no blocker; added on its advice a made-up-bars test that a candle failing the new check does not use up its pivot's R (tests_volrange/syn_r1271.txt) and the NQ Nov 23 candle 464 test that the ATR 8 is the R candle's, not the pivot candle's - both fail on the broken code.
- Tests: t_vr1270 41 / 41 (adds the 1.27.1 checks on ES Dec 11 and ES Nov 20-21: 61 R instead of 70, 10:39 AM +9 candles, 9:15 AM red 24.00 under the pivot high vs ATR 8 18.67); t_vr1260 / t_vr190 / t_vr150_split / test_volrange_130 pass; Volume pane identical; MinGW 0 errors 0 warnings.

## 1.28.2 (VolRangeLogic 1.27.2) - 2026-12-12 17:09 CT
- His words (HG Dec 11, the green R on the 11:06 AM candle, 4 candles after the 10:54 Tst pivot): "it has to occur within 4 bars including the pivot."
- An R is the pivot candle or one of the 3 candles after it (R_MAX_BARS 4 -> 3; 1.27.1 read "within 4 bars" as 4 after the pivot).
- ES Dec 11 8:30 AM - 1:30 PM: 9:15 and 10:18 are no longer R (10:18 keeps its B); all day 25 R (27 at 1.27.1). ES Nov 20-21: 57 (61). HG Dec 11: 11:06 and 9:15 no longer R; 9:27 red, 11:45, 12:00 red stay.
- Tests: t_vr1270 43 / 43 (adds hg_1211.txt, his HG chart's ChartView export); t_vr1260 / t_vr190 / t_vr150_split / test_volrange_130 pass; Volume pane identical; MinGW 0 / 0.
- Not changed: Price Wave's R (its own rule, no candle limit) - awaiting his answer.

## 1.28.3 (VolRangeLogic 1.27.3) - 2026-12-12 17:18-17:24 CT
- The R moved to RangeRLogic.h (rgr), the one copy Price Wave 1.92.0 runs too ("require Price Waves R to have Range reads R"); the Engine is an rgr::State (A3, A8, pUp, pDn, rv, the ZigZag), rangeTest / rbAdd call rgr. Proven unchanged by the 1.27.2 tests and identical Range / Volume pane draw lists before the new rule.
- New rule, 17:24 "for green, require a close above prior bar high and vice versa for red": a green R closes above the prior candle's high, a red R below its low.
- ES Dec 11 8:30 AM - 1:30 PM R: 8:30 red, 8:51, 9:00 red, 9:24, 10:06 red, 11:45, 12:18 red, 12:27, 1:27 (10:54 and 12:03 red gone); all day 19 (25). ES Nov 20-21: 44 (57). HG Dec 11: 11:45, 12:00 red (9:27 red gone).
- Tests: t_vr1270 45 / 45 (made-up bars now syn_r1273.txt: bar 19 closes over bar 18's high); t_vr1260 / t_vr190 / t_vr150_split / test_volrange_130 pass.

## Range Read 1.28.4 / VolRangeLogic 1.27.4 (2026-12-12 18:18 CT)
- His words: "on the range , remove the breakout B , we will only look for R reversals". B_ON false: no B bars (colour or letter).
- Next (asked 18:23, not built): "Bi" - a break in (the opposite of a breakout, like a spring); definition questions and a mockup estimate sent.
- Tests: t_vr1270 45/45 (B checks now expect none), t_vr1260, t_vr190, t_vr150_split, test_volrange_130 pass; MinGW 0 / 0.
