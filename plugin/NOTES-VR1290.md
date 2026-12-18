# lsVolRead 1.29.0 / VolRangeLogic 1.28.0 - the Volume pane colours only the stop-run bars (2026-12-17)

Rassul 21:52 CT "i want the volume bars to only be colored when ther is a pivot or within 2 bars and meets the volume thresholds and only then have the BV max number .. do you understand ?"; 21:55 "do you understand that i am trying to color the stop run bar and this is a way of identifying it ?"; mockup stop-run-volume-bars-mockup.html (HG Dec 17 evening, NQ Dec 15); 21:59 "ok.. build"; 22:00 "matter of fact only color 99+ bars"; 22:02 "color the stop run bars too" -> "SR badge bars in Volume pane"; 22:06 "the color should match the bar color".

## What changed (the Volume pane only; the Range pane is unchanged)
- A volume bar is coloured only when it is a stop-run bar:
  - the stop-run bar of a ZigZag pivot: Price Wave's 3-bar High / Low ZigZag over the live candles; when a pivot is confirmed (the leg turns), the pivot candle or one of the 2 candles before it with BVMax 99+, the biggest volume of them (a candle that is the other side's pivot does not count; one bar per pivot);
  - or a candle with an SR / SRc badge on Price Wave's price chart (any BVMax): Price Wave 2.7.1 posts them on the banner board (LRA_SRT_, "<ms>|<local seconds>,<side>;...", newest 300, re-set on change or every 10 s); no Price Wave on the chart = these are not coloured.
- Colour = the candle's colour (green close >= open, red below); the bar's BVMax ("99+" or the count) is written on it.
- Every other bar is grey with no number and no letter (the Volume pane's letters - P, CB, SR, Bk, VOB / VOT, AR - and the BVMax 50+ colouring of 1.24.0 are gone from the Volume pane; the read box is unchanged).
- Decided when the pivot is confirmed (2 - 3 candles after it): the colour appears then. From the bars alone, the same on every replay.
- Status: STOPRUN_BARS line (pivot bars, Price Wave SR candles read, how many more coloured) and SRVB lines (the last 6 pivot stop-run bars).

## Examples (replay of the stored bars)
- NQ Tue 12/15: 7:12 AM (1,196 lots, BV 99, the push into the 7:15 high, green candle), 7:33 AM (2,621 lots, into the low), 8:42 AM (11,225 lots, the low). 6:03 (BVMax 68), 8:03 (9) and the 8:33 open bar (3 candles before the 8:42 low) stay grey.
- HG Dec 17 evening: 7:48 PM (510 lots, BV 99 - the SR PFH candle); 7:03 PM (BVMax 92, the SRc PDH candle) through Price Wave's SR list.

## Tests
- tests_volrange/t_vr1280.cpp (new, 17): the NQ / HG bars above, only those coloured, a 99+ on each, no other number or letter, the candle's colour, the SR candle from Price Wave's list (92 on it), grey without the list, the same after a restart half way, none in the Range pane, the status lines. Fixtures nq_1215.txt, hg_1217eve.txt.
- t_vr1270 45 (status VERSION 1.28.0); t_vr1260, t_vr1200, test_volrange_130, t_vr190, t_vr150_split, t_vr1170, t_vr1180, t_vr1181 pass.
- Already failing before this change (stale, unchanged): t_vr1250 (2), t_vr1100 (8; +1 now: "the numbers 31, 69 and 41 stay over their bars" - numbers only on stop-run bars now, intended), t_vr1110 (11), t_vr1150 (1), t_vr180 (4); t_vr1190 needs WyMarks.h (retired); test_volrange_logic needs a fixture path.
- MinGW syntax check with the real irtsdk.h: VolRead 0 warnings (as before).
- No separate review (small change).
