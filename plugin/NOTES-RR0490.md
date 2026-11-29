# lsRevRead 0.49.0 / 0.48.1 - notes (2026-11-28, Saturday evening)

## Requests (Rassul, CT)
- 19:12 "whay are you not checking everything like i told you" (the pane showed 4.8x limit selling where the model gave no HL)
- 19:24 "isn't thee a minimum threshold . 1.2 is not it"; 19:29 "these bars are huge . why didn't you color them"
- 19:32 "go.. also check the code .. make sure the design and implementation is correct without memory leaks etc."
- 19:35 / 19:40 "the stop run should reuqire a key level .. not a menthorq level", "stop run reuqires price levels only"
- 19:52 "implement the burst for stoprun direction like we did before . a boderate should be 1 to 1.5x . .5-1 is light"
- 20:17 "Go. Finish up the model so I can restart irt and check the hod lod for multiple markets this week"

## What changed
- 0.48.1 (PressRead.h 1.0.13): a key-level stop run counts only through a PRICE level (priceName: MenthorQ / options levels and the VWAP
  bands are not); words Light 0.5-1x, Moderate 1-1.5x of the typical run; SR mark needs Moderate+ (1.0x).
- 0.49.0 (HitBack.h 1.1.0, OrderFlowFeed.h 1.20.0):
  - TOP half: market (delta) and limit (book) bars vs the normal for that time of day (same clock time +-1 candle, nearest 10 earlier
    sessions, 9+ values). Delta from the candle store; the book from the pane's own earlier session files (read once per session).
    Label at the market's threshold (ES 2.07, NQ 2.14, CL 2.13, GC 2.79, HG 3.45, NG 2.43, 6E 2.74). No history = 14-candle height, no label.
    The SR mark stands on its own when no label carries it.
  - BOTTOM half: the model's H rule. Feed: Rec.hbLo / hbHi = big lots of orders starting at or after the second the candle's low / high
    printed. Pane: defender's big lots since the RTH session's running low / high vs the pushing side's, 8 candles; height =
    min(ratio / 2, lots / size); a line at the rule; grey under it; green / red + ratio when met; "H" once.
    Sizes: ES 1,039, NQ 489, CL 135, GC 88, HG 30, NG 100, 6E 133 lots. hb-<MKT>-<spb>.txt lines now carry 7 fields (3-field lines still load).

## Tests (Linux, ASan + UBSan, -Wall -Wextra -Werror)
- tests_press/t_press2.cpp: words, priceName (caught "VWAP+1" read as a price level), SR mark on ES 11-27 data.
- tests_hitback/t_feedhb.cpp: hbC, hbLo / hbHi incl. ties and orders without a time.
- tests_hitback/t_hb2.cpp: file lines (3 / 7 fields, bad lines, trim), time-of-day normal, and the hit-back rule against the study on
  52 ES sessions: 104 of 104 day highs / lows the same H (or no H) as the study. Same check run for NQ, CL, GC, HG, NG, 6E: 590 of 590.
- tests_hitback/t_tod.cpp: the book normal read from REAL session files (10 ES files, 2,628 candles, normals for the next session).
- MinGW syntax check of RevRead.cpp against the real irtsdk.h: no new error or warning (the 3 RT_LONG errors are the SDK header's own).

## Code review of the new code (memory / state)
- All new state is per chart (Ext): todD, todB (<= 8,000 each), rthSess (cleared at 12,000), hb (<= 6,000). No statics, no new / delete.
- File work only in calc: todLoad once per session (flag set before the read, so a failed read is not retried every calc), hbSync as before.
- Draw: the hit-back arrays cover one RTH session before the first visible candle to the last visible one - bounded per draw.

## NOT verified - needs his IRT with a live feed (Sunday 17:00 CT on)
- What the two halves look like on the chart (no draw test exists for this pane), in several markets.
- The pane draws nothing while the market is closed ("no order feed"): cause NOT found; status shows 3,000 candles and Friday's 336
  order records loaded and draws running.
- The feed's after-low / after-high lots on live orders (the rule itself is checked on the study data, where the print second is a
  10-second bucket; live it is the exact second).
- The SR mark's own rule still needs a 14-candle ratio of 1.9x+ on its candle (PressRead srBasic) - unchanged.
