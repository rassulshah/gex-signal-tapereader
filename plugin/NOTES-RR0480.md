# lsRevRead 0.48.0 - the Hit back half (2026-11-28)
Requests (CT): 17:21 "for each , put the new indicator"; 17:56 "since we already have a market and limit comparison do we need a seperate hitback below ?"
(answer: yes - 42% of strong Hit back candles had no strong delta, 13% were on the opposite side); 17:58 "is this indictor the former rev read ?";
17:59 "it can be consdiered 1 indicator. ok.. lets build it"; 18:00 "go".
- The Reversal Read pane keeps its pressure bars (bright = market / delta, dark = limit / net book built), labels, SR mark and the read unchanged.
- NEW lower part (36% of the bar area when the pane has 90+ px under the read rows; a thin grey divider): HIT BACK - one bar per closed candle =
  big buys - big sells (aggressor orders at or over the SEHWAT big size: ES 56, NQ 27, CL 50, GC 30, HG 30, NG 50, 6E 123 lots) against the mean
  |net| of the 14 counted candles before it (floor = the big size); up from zero, green = big buyers bigger, red = big sellers bigger; ratio at 1.9x+
  ("17x" from 10 up). HitBack.h 1.0.0 (SDK-free).
- OrderFlowFeed 1.19.0: Rec.hbC / hbOk (Engine.hbThr = hbLotFor(market), set by the pane host at a symbol change) - in memory only, the record line
  and every other pane unchanged.
- Kept per candle in lsFlexLevels\RevRead\hb-<MKT>-<spb>.txt ("stamp|buy|sell"; newest 6000 candles, rewritten at 8000 lines) so the bars come back
  after a restart. LIVE ONLY: IRT has no order-by-order history - bars start from the moment the pane is on the chart.
- Status file: HIT_BACK line (big size, candles, added, file lines, bad lines, write fails, bars drawn).
- Tests: tests_hitback/t_hb (parse / load / trim / ratio / floor / missing candles, ES 11-02 17x) and t_feedhb (Engine.numbers counts hbC per side,
  0 when not set, the record line unchanged, sizes per market) under ASan/UBSan -Werror; MinGW syntax check of RevRead.cpp against the real
  irtsdk.h: 0 errors, no new warnings (RevReadMarks: the same 3 SDK RT_LONG errors as before, MinGW only).
- Not verified: his charts (after the restart) - the Hit back bars start empty and fill candle by candle from the restart on.
- Next (Phase 2, approved plan): the SEHWAT letters on the candles (SR by big orders through the level, E, H / HL, A, T, R) + the numbered story.
