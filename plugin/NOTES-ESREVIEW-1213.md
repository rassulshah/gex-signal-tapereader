# ES LTF chart - pre-trading review (2026-12-13 / 14)

Rassul 2026-12-13 22:53 CT "overnight do a review of the indicators that i currently use on the ES and ensure they have no errors ,
mistakes, memory leaks etc .. so its ready for me to trade tomorrow"; 22:56 "look at the indicators i currently use on ES ltf chart and make
sure they are all working optimally and are correct, no errors".

## What was reviewed
Three independent reviews (tests under AddressSanitizer / UndefinedBehaviorSanitizer / LeakSanitizer, a MinGW syntax check against the real
irtsdk.h, a code review of the recent changes, speed and memory) of every indicator on the ES 3-min chart, plus the Liquidity column
(reviewed 3 times on 12-13, 1.4.1):
- Price Wave 1.94.1 (lsSweepCob, lsSweepCobZig), Range Read / Volume Read 1.28.4
- HOD / LOD box 2.65.1 (lsHodLod), SOT 1.0.2
- Limit Profile 2.94.0, Session VWAP 1.11.3, CoB Signal 1.19.0, Breakout 1.29.0, Wave Volume (ZZO Combo) 3.7.0, Event Calendar 1.5.0,
  IRT Reader 0.8.8, ChartView 1.3.2, Journal 0.2.0, Reversal Read marks 0.76.2

No crash, sanitizer error, memory leak or slow path in any of them. Failing checks in older test suites are version pins and rules he
changed later (each read and explained), not defects.

## Fixed (this commit)
1. HELD for Rassul, not in this commit: Breakout 1.29.1 / EntryFacts 1.0.1 (the Limit Profile's ENT / EXIT tags could get an "ENT Pdoc"
   from a no-breakout Rly pullback that lsBreakout has not drawn since 1.25.0; Rly facts only while bko::SHOW_RLY_PBOC; test
   tests_bo100/t_efx101.cpp 7/6 before, 13/0 after). The independent check found that fact kind E also feeds the Reversal Read
   (lsRevRead / lsRevReadMarks: its "Pb" context and the six checks' pullback pivot, RevRead.cpp:478-528) - the fix would also take the
   Rly pullbacks out of the Reversal Read. That is his call (asked 12-14); the files wait in the outputs folder esfix1214/held.
2. lsHodLod 2.65.2 / HodLodStops 1.4.1 (LOW): "Stops run (RTH)" also listed runs in the 3:00 - 4:00 PM hour after the close (Rassul 12-13
   "limit it only to which levels were run in the RTH session"). Listed only up to the RTH close now; the level still counts as run.
   Test tests_review/t_review_stops.cpp 11/2 before, 13/0 after.
3. lsHodLod 2.65.2 (latent): draw() no longer creates the chart state (calc does - the Delta Profile 2.39.0 / Event Calendar 1.3.1 lesson).
   Test tests_review/t_hl_host.cpp (16,060 real ES candles, 1,848 calc / draw passes, timers, symbol switch, close): 15/15.
4. Price Wave 1.94.2 (LOW): the live view is also rebuilt when only the forming candle's VOLUME changes and after a reset / replay, so the
   volume rules (pullback limit, Tpoc / TLpoc / Tor) never read an old copy (still at most 4 rebuilds a second). Test
   tests_sweepcob/t_livekey.cpp 1/2 before, 3/0 after.
5. tools/gex-build.bat (via gex-build.next.bat): every header a plugin really includes (g++ -MM) is on its "call :one" line, so an edit to
   it rebuilds the plugin (SessionVWAP, Breakout(1), CobSignal, ZzoCombo(Marks), Price Wave family, JournalProbe, Sot, RevReadMarks,
   VolRead, RangeRead, HodLod). The unchanged plugins rebuild once from the same source.

New tests also kept: test_dealerprofile_2940.cpp (Limit Profile 2.92-2.94 slots, 13/0), test_sessionvwap_1113.cpp (2 SD bands, 6/0;
SessionVWAP_test_support mock + NO_UI).

Independent check of fixes 2-5 (2026-12-14 00:30 CT): correct; t_livekey 3/0, t_review_stops 13/0, t_hl2650 38/0, a per-market close
test 28/28 (a run on the closing bar is listed, 3 minutes later is not), no new MinGW warnings; gex-build.next.bat CRLF, every added header a
real dependency (g++ -MM), longest fingerprint 727 characters (under the 1023 set /p limit).

## Not changed (noted)
- HG only: hl::MKTS ends HG RTH at 12:30 (COMEX copper's floor close is 12:00), so an HG run 12:00-12:30 is still listed.
- Breakout draws nothing since 1.29.0 but still posts its breakout Pb / Pboc / Pdoc facts, so ENT tags can come from signals not on the
  chart - his decision (asked 12-14).
- HG only: HodLodStops ends London at 7:20 (MKTS open) while the key levels end it at 7:10.
- Status labels: CoB Signal status prints its logic version 1.17.0 (DLL 1.19.0), Breakout 1.28.0 (DLL 1.29.x), Range / Volume Read 1.27.4
  (DLL 1.28.4); stale IRT descriptions (Session VWAP "v1.11.1 ... 1 SD", Breakout "v1.14.0", CoB Signal "v1.10.0"). Cosmetic.
- Status files of HOD / LOD and SOT are rewritten at most every 2 s while the candle forms (house rule 5 s). Harmless.
- LRA-KeyLevels-<MKT>.csv is accepted up to 80 h old: keep the Limit Profile on the ES 3-min chart (it writes it).
