# Price Wave (lsSweepCob 1.2.0) and Wave Volume (lsZzoCombo 3.4.0), WaveStory.h 1.0.0 - 2026-11-30

Rassul 2026-11-30 CT: 06:21 "draw the wave as a histogram like the sweep cob"; 06:24 "add both reads to the right so they dont interfere
with the size of the bars ... i want something meaningfull and not too general"; 07:03 "i will call these two indicators price wave and
wave volume"; 07:07 "a Trend line which measures supply and demand waves"; 07:09 "a break line which makes it very obvkous that there is
breakout supply or demand ... consider shortening , levels etc"; 07:11 "remove the effort reward line for now"; 07:13 "key price levels
as context"; 07:15 "the ratio of the volume wave should be centered ... intensity ... in the color ... everythign should be live";
07:32 "ok build"; 07:37 "the break line should be on top , below that there should be trend line . and below that ... an mbo line";
07:51 "go" (after the replay page).

## What changed
- Price Wave pane (was Sweep Cob): title; right of the last candle row 1 = the event (BREAK on a bar of its colour / failed break /
  retest / swept / broke / testing a level / shortening / near), row 2 = Trend (the last 3 up waves against the last 3 down waves, in
  ticks, widening / narrowing / steady / flipped). Waves, Cob, Lvp, the tune file: unchanged. The nightly scanner is unaffected.
- Wave Volume pane (was Cob Reader): one flat block per wave (was a ramp), the ratio centred over every block, bright at 2.0x+ and dim
  under it, the wave in progress by the same rule; right of the last candle only: this wave against the one before it (0.33 = his
  light pullback), Trend (lots), the order-flow line (stop bursts on his SR scale, a run at a level, a climax - from the stop-run
  journal lsFlexLevels\SR\<MKT>-<spb>-<session>.csv, read at most every 10 s; the first 20 candles after a start / gap and bursts of
  under 8 orders are not counted), the Cob line. The verdict / "Watch -> idea" read of 3.2.0 - 3.3.3 is not drawn.
- BREAK = distance 1.8x+ AND volume 1.5x+ of normal for the time of day (median of the same half hour on earlier sessions) AND it took
  out the previous swing or closed beyond a key level; shown until half of it is retraced. Shortening = each push a fifth shorter.
- Facts only, no trade idea: the study of 2026-11-30 (wave_read_study RESULTS.md) found none of these descriptions predicts direction.

## Tests
- tests_wavestory/t_wavestory.cpp: Trend, event line, Wave Volume lines, fit - ASan / UBSan, -Wall -Wextra -Werror: passed.
- Replay (outputs pw120/replay): both panes drawn by this code over the 2026-11-25 session, 7 markets, 3 moments + stats; ASan clean.
- Syntax: SweepCobLogic.h + ZzoComboView.h with -Wall -Wextra: no warnings. tests_sweepcob t_swc / t_tune: the same result as before.

## Not verified - needs his IRT
- The MSVC build (out\SweepCob.compile.txt, ZzoCombo.compile.txt) - ZzoCombo.cpp's host code (the journal reader, title) was not
  compilable off the PC. The look on his charts in 2+ markets (overlaps with the price axis, the read's room right of the last candle).
- Level lines only in regular hours (the pane's level table is filled at the first regular-hours bar).
- The order-flow line needs the stop-run journal: nothing for hours when Investor/RT was closed.

# Price Wave 1.91.0 - THE PULLBACK LIMIT (2026-12-12)
Rassul 11:05 CT "regarding pullbacks and tests / badges, only look upto 4 pullback waves. also if there is a wave that is bigger or has
more volume than the rly or is a rly dn , stop looking for pullback/tst .. do you understand" (ES Dec 11: the Tor on the 6th down-wave
after the 10:36 AM Rly "is not valid and its R and blue dot are not valid"), 11:11 "go" (the pane numbers); 11:25-11:26 "the low fo the
rly was taken out so stop looking for pullbacks tests", "even if it was touched , it would invalidated looking for pullbacks" (NQ Dec 11,
the Tor 98% after the 5:57 AM PhrH Rly).
- A Rly / Cob's tests (Tst, Tbo, Tor, Tpoc, TLpoc) come only from its first 4 pullback waves.
- The look stops at the first pullback wave whose Price Wave distance ratio or Wave Volume ratio PRINTS above the Rly / Cob's
  (equal = goes on), or whose pivot touches / takes out the Rly / Cob's origin (a quarter tick allowed) - that wave gets no test either.
  An opposite Rly / Cob or a newer same-side Rly / Cob ends it as before. 3-hour charts: the distance ratio only (no volume rule there).
- No test = no R = no blue dot; an R after an allowed test must come by the candle where the first cut pullback starts (review fix).
- LRA_PBA_ (Limit Profile ENT zones, Pullback Read): the pullback is no longer "active" once the look is cut.
- Note: a Tor whose pivot sits exactly at the origin low (a double bottom) is now removed - "even if it was touched".
Tests: tests_sweepcob/t_lim191.cpp 39/39 (ASan/UBSan, -Werror), incl. his ES Dec 11 chart (10:54 Tor + R stay, 13:27 Tor + R gone) and
NQ Dec 11 chart (the 6:48 AM pullback takes out the 5:57 Rly's origin - no badge after it). The whole Price Wave suite: the same results
as 1.90.0 (the known older fails unchanged). MinGW real-SDK syntax check: 0 errors, no new warnings. Independent review: one bug (the R
look ran past the cut) fixed; live-wave volume as the pane; PBA active.
Not verified - needs his IRT: the MSVC build; the look on his charts.

## Price Wave 1.92.0 (2026-12-12 17:18-17:24 CT) - the R needs Range Read's R
- His words: 17:18 "require Price Waves R to have Range reads R" (HG Dec 11 11:06 AM: a green R at the top of a wave); answers: the blue dot with it (Yes), "Only the 3-minute charts"; 17:24 "for green, require a close above prior bar high and vice versa for red".
- RangeRLogic.h (new, namespace rgr) = the Range Read R, ONE copy: lsRangeRead (VolRangeLogic 1.27.3, Engine is an rgr::State) and Price Wave (swc::Engine::rr, fed in addBar) both run it. Rule: range test (range > the candle before's and > ATR 3; ATR 3 just crossed above ATR 8), green candle with its low under the latest down pivot candle's high, within 4 candles counting the pivot, low within 1 x ATR 8 of the pivot low, closing above the prior candle's high (red: the mirror); one per pivot.
- markRev: a candle that meets Price Wave's own R rule (blue dot 1.2x / Tpoc close past P / TLpoc close past the LPoc) is the R only when rangeROk (Range Read R on that candle, same colour); otherwise the look goes on to the next candle. The Range R must belong to the SAME pivot as the pullback's test pivot (review fix: without it an R could land up to 12 candles later on a newer pivot's Range R). Only on 3-minute charts (perSec 180; review fix - was !htf()); off when rrGate is false (tests of Price Wave's own rule).
- Dec 11 (his charts): ES 1.91 R's 10:54 green, 2:48 PM red -> 1.92: 2:51 PM red only (10:54 closed under the 10:51 high); HG 8:27 red, 11:06 green -> none; NQ 10:54 green kept.
- Tests: tests_sweepcob/t_rr192.cpp 12 / 12 (a mutation without the same-pivot check fails 2) (hg_1211_chart_bars.txt added); t_rev / t_rev185 / t_tlpoc / t_lim191 / t_wb (CL Dec 3) run with rrGate = false (Price Wave's own rule, unchanged results; with the gate the CL Dec 3 7:57 PM R goes - no Range R there); the rest of the suite the same as 1.91.0 (t_swc 2 / t_tune 3 old fails unchanged). Independent review: the same-pivot and 3-minute fixes above; stale Range Read texts fixed. Range Read suite: all t_vr / test_volrange results the same as 1.28.2 except the R lists in t_vr1270 (45 / 45). MinGW against the real SDK: SweepCob, SweepCobZig, PriceWaveHTF, PriceWaveHTFPane, WaveVolumeHTF, BlockProfile, LiqProfile, LiquidityColumn, MoneyFlow, Momentum, VolRead, RangeRead - 0 errors, warnings as before.
- gex-build.bat: RangeRLogic.h added to every line that lists SweepCobLogic.h or VolRangeLogic.h.

## Price Wave 1.93.0 (2026-12-12 17:48-18:14 CT) - the TgPoc badge
- His words: 17:48 "like the Tlpoc , i want to identify target poc too", 17:58 "TgPoc", 18:13 "it looks correct", 18:14 "yes".
- markTgPoc: on the Liquidity column's wave (LRA_TGC_, lsLiquidityColumn 1.3.0), the first candle after the extreme candle that reaches the
  TgPoc of the candle before gets a violet "TgPoc" / extension badge over the candle (under it after a down Rly / Cob); the look ends at a
  trade through the origin; kept by its candle (tgKeep, TGP lines in the tests file); not on the 3-hour charts. See NOTES-LQC130-PW193.md.
- 1.94.2 (2026-12-14 00:09 CT, the pre-trading review): the live view also rebuilds when only the forming candle's volume changes. See
  NOTES-ESREVIEW-1213.md.
- 1.95.0 (Rassul 2026-12-14 05:55 CT "how do you identify success test of lpoc right now. i define it as the pivot high touches it without the
  low of the uppivot going above it or it can go above it but the high cannot go beyond 1 atr above the lpoc", tlpoc-rule.html v0.1; 06:12
  case D "Still a TLpoc", ATR "any", case C "Keep the small allowance", "Go, build now"): a TLpoc also when the pivot candle is wholly past
  the LPoc, if its extreme stops within 1 ATR(14) past it (case E; more = no, case F). Unchanged: a pivot candle still touching the LPoc is a
  TLpoc however far it goes (D), the allowance short of it (C, nightly-tuned), every other rule. Test tests_sweepcob/t_tlpoc195.cpp (21/0;
  7 fail on 1.94.2). ATR(14) = the ATR the TLpoc already uses ("any").

## 1.96.0 (2026-12-14) - Price Wave's own SR / SRc / c badges; no Stp badge
Rassul 2026-12-14 CT: 10:10 "why is there no stop run badge on copper ?"; 10:16 "i am not using stop spike indicator , can another
indicator place the badge instead ?"; 10:24 "isn't there a rule that a level can get a stop run ony once , unless it was run deeper ?",
"the way it was designed before", "Go, mockup first" (sr-badge-mockup.html v0.1); 10:33 "the first run was the stop run of the key level
and it was already found , so lets just keep it like that.. build the badge"; 10:37 "remove these stp badges".
- Why there was no badge: the SR / SRc / c badges came only from lsStopSpike's journal; Stop Spike is on no chart (its files stopped
  Sunday 12-13 3:12 PM CT), so nothing was drawn and the RS box's SR row fell back to the old push rule ("SR ONL 9:57" on copper).
- Now (lsSweepCobZig, 3-minute price chart): when lsStopSpike has written no journal of today for the market, Price Wave decides the
  stop runs itself on the CLOSED candles (BarStopRun.h 1.0.0 = Stop Spike's rules: key price levels only - ON / London / Asia / prior
  hour / PD / PF / PW, each once it exists; a new session low / high 1+ tick past every earlier price and past a level the session had
  not passed before this push; the low / high on the SR candle or within 2 after it; a spike = volume 2.0x the candle before or the
  biggest in 10+; BV 50+; confirmed by a green candle / doji on it or the next, or green 2 after (red at a high); a close back across
  the level within those 3 candles). Drawn exactly as before: SR (SRc) over the level on line 2, c on the confirming candle, the latest
  per wave. The RS box's SR row shows the latest of these (badge and box agree). With today's Stop Spike journal present it stands
  aside (the journal is the one source).
- ONLY THE FIRST RUN of a key level (10:33). A later push past the session's earlier low (the 10:31 "SR LOD" option: a real stop pool
  - held 10+ candles, 1-ATR bounce, < 1 ATR past) is coded but switched off (bsr::DEEPER_RUNS false).
- The Stp badge (1.44.0) at the Rly / Cob origin is not drawn (SHOW_STP false).
- Status: the Price Wave pane's status file has a SR_BADGES line (on / off, levels, the runs, the last runs turned away and why).
- Copper Dec 14 (mockup and tests): SR 10:42 PM PFL (c 10:48), SR 4:00 AM AsiaLO (c 4:03); 7:21 AM ONL turned away (no spike: 281 lots
  1.2x, BV 5); 9:57 AM not a run (ONL already run at 7:21). ES: SR 2:06 AM PFH (c 2:12); the 8:51 AM push over PFH is not a run.
- Tests: tests_sweepcob/t_bsr196.cpp (27, logic + real copper / ES candles + a candle-by-candle replay that never removes a badge),
  t_bsr_host196.cpp (7, mock SDK: drawn, the SR row, stands aside for a journal), t_swc (49, the Stp check flipped), t_tlpoc195 (version
  check >= 1.95.0), t_spm / t_srh / t_cbx / t_tlpoc / t_tgpoc193 / t_rev185 / t_wb / t_tst unchanged and passing; MinGW syntax check of the
  5 builds against the real irtsdk.h: 0 errors, no new warnings.
- Not verified until his IRT restart: the badges on his live charts (bar END times from IRT, the levels file).

### 1.96.0 independent review (2026-12-14, fixed before shipping)
- HIGH (fixed): a badge could disappear when the 3rd candle after the run's low traded 1 tick past it (HOLD_MIN was 2) - a repaint.
  Now all 3 candles after E must close before a badge is decided (HOLD_MIN 3): the badge shows 1 candle later and is never removed.
  Test: t_bsr196 case 7 (2 candles = undecided, a 3rd past E = no badge ever) and case 11 (300 random sessions replayed candle by
  candle: 0 badges removed). Copper / ES results unchanged.
- MEDIUM (fixed): the session roll. 5:00-5:30 PM before the new session's first candle closes the key levels file has already rolled,
  so Price Wave keeps its last decision (no recompute); when the new session's first candle closes, the old session's badges are frozen
  (bsrPrevM) and stay drawn. Limit: after an IRT restart the previous session's Price Wave badges are not redrawn (its levels are gone);
  Stop Spike's journal keeps them, Price Wave does not write one. Host test t_bsr_host196 (test clock SWC_TEST_CLOCK).
- MEDIUM (fixed): the whole session must be on the chart (Stop Spike 1.3.2 covered()): first candle by 5:06 PM, no 30-min hole - else
  no badge and the status line says why. t_bsr196 case 10.
- Checked: no Stop Spike journal of Dec 14 exists on the PC for any market, so Price Wave's own badges are on everywhere today.
- LOW (fixed): the status line counts the stop-run levels only ("14 levels" on copper). Header no longer claims "the same rules":
  the push window is E and the 3 candles before (Stop Spike: 15).
- LOW (left): LRA_SSP_ (Stop Spike, keyed by market) wins over LRA_SRH_ in the RS box if Stop Spike runs on another bar size.

## 1.97.0 (2026-12-14) - the SR candle on BVMax 50+ (BarStopRun 1.1.0)
Rassul 2026-12-14 CT: 15:55 "its not there" (copper 7:21 AM, no SR badge after the 1.96.0 restart); 15:59 "so if it was only BV50+ ,
would you have indicated a stop run"; 16:00 "so maybe it is better to also allow BVMax"; 16:01 "are you sure , i have BVMax at 99+";
16:05 "just look for the the BVmax".
- Why 7:21 had no badge in 1.96.0: the rule wanted a spike (volume 2x the candle before or BV 10+) and BV 50+; the 7:21 candle was 281
  lots after 237 (1.2x), BV 5 - but BVG 99+ (the biggest green candle in 99+ green candles), which is what his Volume pane's BVMax shows.
- Now: the SR candle (among the run candle and the 2 before it, past the level, a 20-candle extreme) needs BVMax >= 50 and nothing else;
  the biggest BVMax wins, then the later one. BVMax = bsr::bvMax, the Volume pane's count (VolRangeLogic statFor): BV over all candles and
  BVG / BVR over the candle's own colour, the larger, stopping at the first candle as big or bigger, cap 99, 1500 back, green = close >= open.
  The spike test and the separate BV check are gone. The level rules, the confirmation (SR / SRc / c), the once-per-level rule, the
  whole-session rule and the no-repaint hold are unchanged. Status line: "BVMax 50"; a run turned away says "BVMax n < 50" (or
  "not a 20-candle extreme").
- Today (Dec 14, the research store's candles + today's key levels, same results as the PC's 1.96.0 status lines for the old rule):
  copper + SRc 7:21 AM ONL (BVMax 99); NQ + SR 10:51 AM ONL (c 10:57; was BV 35); ES + SRc 3:03 PM PDL (was "no spike");
  GC and CL unchanged (GC SR 5:30 PM PFH, SR 9:12 AM ONL; CL SRc 7:03 PM PDH; CL 3:09 AM AsiaHI still turned away, BVMax 10).
- Tests: tests_sweepcob/t_bsr197.cpp (43: the 1.96.0 cases with the new reasons, copper with 7:21 SRc, bvMax = the Volume pane on every
  copper candle and on 40 seeded random sessions of up to 4000 candles (2-98% green, both caps, the 1500 look-back), all vs same colour,
  NaN / 0 / negative volume, several candles qualifying (the biggest BVMax wins, a 99 / 99 tie goes to the later), the turned-away reason), t_bsr_host197.cpp (11, mock SDK: 5 copper badges drawn, the
  RS box's SR row = ONL, status line). Regression: t_swc 49, t_tlpoc 31, t_tlpoc195 21, t_rev185 33, t_tgpoc193 20, t_wb 36, t_tst,
  t_rev, t_lim191 39, t_htf180 16, t_brk, t_pof, t_rr192, t_tpoc172 / 173, t_wpoc / 171, t_key176, t_livekey all pass; t_tune has the
  same 3 old count failures as 1.96.0 (unrelated). MinGW syntax check of the 5 builds: 0 errors, the same warnings as 1.96.0.
- Not verified until his IRT restart: the badges on his live charts.

### 1.97.0 independent review (2026-12-14)
- No blockers. bvMax matched the Volume pane on 824k fuzzed candles (the reviewer's own harness) and on the copper / random tests here.
- Fixed: a run turned away names the best BVMax of its 3 candles, and Why.bv now carries that number (it held bar E's own); test added.
- Fixed: the test gaps (several qualifying candles, the 99 / 99 tie, the random parity test with both caps and the 1500 look-back);
  the header / include comments point to t_bsr197.cpp.
- Left (by design): with the 99 cap ties are common; a tie goes to the later candle ("the strongest, then the later one", the 1.0.0 /
  Stop Spike rule). Infinite volume (impossible: IRT volume is an integer) and the 1-minute chart's 2000-candle window at 90%+ one colour
  can differ from the pane by a few counts - neither affects the 3-minute charts.

## 1.98.0 (2026-12-14) - the SR candle on BV 50+ or BVMax 99+ (BarStopRun 1.2.0)
Rassul 2026-12-14 17:46 CT: "change it to BV 50+ or BV Max 99+". 1.97.0 (BVMax 50+) was built but never installed (IRT not restarted).
- The SR candle (among the run candle and the 2 before it, past the level, a 20-candle extreme) now needs BV 50+ (all candles, his 12-11
  rule) OR BVMax 99+ (the Volume pane's cap, shown "99+": the biggest candle of its colour in 99+ candles). The biggest BVMax wins, then the
  later one. A run turned away says "BV a < 50, BVMax m < 99". Status line: "BV 50 or BVMax 99". bsr::bvStats gives BV and BVMax per candle.
- Today (Dec 14, the research store's candles + today's key levels): the same badges as 1.97.0 - copper SRc 7:21 AM ONL (BV 5, BVMax 99+),
  NQ SR 10:51 AM ONL (BVMax 99+), ES SRc 3:03 PM PDL (BVMax 99+), GC / CL unchanged; CL 3:09 AM AsiaHI still turned away (BV 10, BVMax 10).
  What 1.2.0 drops vs 1.1.0: a run whose best candle has BV under 50 and BVMax 50-98 (none today).
- Tests: tests_sweepcob/t_bsr198.cpp (47: the 1.1.0 cases with the new reasons + BV 29 / BVR 0 rejected, BV 29 / BVR 99+ kept, BV 29 /
  BVR 60 rejected, BV 50 / BVMax under 99 kept), t_bsr_host198.cpp (11). Regression: t_swc 49, t_tlpoc 31, t_tlpoc195 21, t_rev185 33,
  t_tgpoc193 20, t_wb 36, t_tst, t_rev, t_lim191 39, t_livekey 3. MinGW syntax check of the 5 builds: 0 errors, the same warnings as 1.96.0.
- Not verified until his IRT restart: the badges on his live charts.
- Independent review (2026-12-14): no blockers (47/47 on its own copy; 3 mutated rules - 1.1.0, AND, BV only - each fail the suite; BV =
  the pane's BV on 129k random candles). Done from it: the random test now also checks BV, the turned-away reasons asserted for the
  rejected runs, the BV 50 boundary checked exactly.

## 1.99.0 (2026-12-14) - a block profile on every 3-hour wave over 3 ATR
Rassul 2026-12-14 21:13 CT (ES 3-hour chart): "I also want a block profile on any wave that is above 3 atr . so will it draw a profile from
the low 6990 on up also ?"; 21:15 "show me mockup"; 21:21 (his manual block profile on that wave, P 7053.00) "i wanted it to draw this one
also"; 21:22 "ok   do it".
- On the 3-hour chart (Price Wave HTF) every ZigZag wave bigger than 3 x the 10-candle ATR (the same size test as the 3-hour Rly: RLY_TR_X 3,
  RLY_TR_N 10, at the candle that confirmed the wave; the forming wave at the last candle) gets a block profile and its P, like a Rly / Cob.
  swc::bigWave; swc::blockWaves now takes Rly || Cob || bigWave (3-hour only). Those waves are NOT Rlys: no Tst / Tbo / Tor / Tpoc / R from
  them, and the Tpoc's P (Engine::poc) still comes from Rlys / Cobs only. The 3-minute chart is unchanged (bigWave is false there).
- ES today: the up wave 6990.50 -> 7197.75 (3.3x ATR, not a Rly: no close over 7368, no 20-candle high) and the forming down wave
  7197.75 -> 7038.75 (3.5x) gain profiles; the Dec 7-9 waves (2.1-2.3x) and the newest wave (1.3x) do not. The up wave keeps its 1.98.0
  Tbo + R (it is a pullback of the down Rly). The P comes from IRT's volume at price, so it should match his manual BProf (7053.00).
- Tests: tests_sweepcob/t_htfbig199.cpp (20: the waves picked on the ES data, every non-Rly profile wave over 3 ATR, badges unchanged from
  1.98.0 - checked wave by wave against the 1.98.0 engine, only the profile list differs -, no test / R after the new profiles, the 3-minute
  and non-HTF engines never big, the cap of 12, NaN / empty / out of range, the profile's boxes + compact P). Regression: t_htf180 16,
  t_swc 49, t_tlpoc 31, t_tlpoc195 21, t_rev185 33, t_tgpoc193 20, t_wb 36, t_tst, t_rev, t_lim191 39, t_livekey 3, t_bsr198 47,
  t_bsr_host198 11 (t_tune: the same 3 old failures). MinGW syntax check of the 5 builds: 0 errors, the same warnings as 1.98.0.
- Independent review (2026-12-14): no blockers (bigWave = the Rly's own size test; every wave flag identical to 1.98.0 on every prefix of the
  ES data; the profile map stays at 12). Done from it: (1) NO OVERLAPS on the 3-hour chart (swc::wavePocLayoutAll): a column ends before the
  next column and before a ZigZag badge / text in its price span (the ZigZag is now laid out first, still drawn last), its ratio text only
  where it fits; a P line stops at the next column whose price span holds it; a P label takes the first place clear of the columns, badges and
  labels (over the line's end, under it, left of its column). Checked on the ES data at 20 / 12 / 8 px a candle (8 px: one P label with no
  clear place left). Other charts: drawn exactly as 1.98.0 (tested). (2) A profile whose volume at price is not loaded yet is retried every
  5 s (was: on the next candle - 3 hours on a 3-hour chart). (3) The 12 profile slots: a big wave never pushes out a Rly / Cob's profile.
  (4) Tests for the exact rule: 2.95x / 3.05x / exactly 3.0x, a gap candle (true range, not high - low), the ATR at the confirming candle,
  every 3-hour Rly also over 3 ATR - t_htfbig199.cpp now 38 checks (the overlap checks fail on the pre-fix layout: 5 failures).
- Not verified until his IRT restart: the profiles on his live 3-hour charts.

## 1.99.1 (2026-12-14) - the 3-candle MA on the 3-hour chart (immediate trend)
Rassul 2026-12-14 21:52 CT: "also add a 3period ma , the idea is that if the close is above the 3 period ma in an uprotation , the immedicate
trend is up and vice versa , do you understand"; 21:58 his choices: the 3-hour price chart, a coloured line, a simple MA of 3 closes, "Go,
mockup first" (htf-ma3-mockup.html, outputs htfma1). Built on 1.99.0 (not installed yet: both go in at the same restart).
- Price Wave HTF draws the simple average of the last 3 closes (swc::ma3Layout, 3-hour only). Each segment takes the colour of the candle it
  ends on: green = that candle's ZigZag wave is up and it closed above the MA (immediate trend up), red = down wave closing below it (down),
  grey = the close against its wave (stalling) or no wave yet; a close exactly on the MA = grey. The wave is the live view the ZigZag draws,
  so the last leg's colours change when the ZigZag redraws it. 2 px, over the profiles' boxes, under every text and the ZigZag / badges.
  The 3-minute Price Wave and the HTF panes draw nothing new.
- Tests: tests_sweepcob/t_ma1991.cpp (23: all 77 colours = the mockup's, the named candles, the MA value, close = MA grey, the visible range,
  not-3-hour nothing, a NaN / 0 close left out, empty). Regression: as 1.99.0 + t_htfbig199 38. MinGW: 0 errors, the same warnings.
- Independent review (2026-12-14): no blockers (bounds probed; 0.3 ms a draw on 16,000 candles; versions consistent). Done from it: the MA is
  drawn under every text (P labels, key-level names, box ratios); it uses the live view only (no grey tail from the fallback engine); a dead
  (0) close never pulls the line off the pane; the close = MA case is tested (the >= mistake now fails 2 checks).
- Not verified until his IRT restart: the line on his live 3-hour charts.

## 1.99.2 (2026-12-15) - the 3-hour Liquidity column's wave + the TLpoc on the 3-hour chart
Rassul 2026-12-15 06:05 CT: "the next thing is to build the liqudity profile for the htf"; 06:06 "build , but first show mockup"; then "Full
build (Recommended)" and "Its own space at the right (Recommended)" (htf-liquidity-mockup.html, outputs htflq1). 06:47 "you can also implement
the Tlpoc badge"; 06:59 "Yes, add it to today's build". Built on 1.99.1 (not installed yet: 1.99.0 / 1.99.1 / 1.99.2 go in at the same restart).
- Price Wave HTF posts LRA_PBA_ for its own chart (key: symbol, 10800, chart) so lsLiquidityColumn 1.5.0 on the 3-hour chart profiles that
  wave's pullback and target liquidity: the newest Rly / Cob while its pullback runs (review H4: its own pullback growing past 3 ATR never takes
  its place - the draft did); a wave over 3 ATR (bigWave) only when the newest Rly / Cob's pullback no longer runs, newer than it, complete,
  with a closed candle after its extreme (never the forming wave), and never the Rly / Cob's own pullback unless a candle closed past its
  origin (second review H4b: a break past the Rly's extreme keeps the Rly posted, inactive). The 3-minute charts post as before.
- The TLpoc on the 3-hour chart (swc::markTLpoc; was never on a 3-hour+ chart): from the 3-hour column's LPoc record (LRA_LPC_ of the 3-hour
  chart), on a Rly / Cob as the 3-hour Tpoc, with the 3-hour Tpoc's rules - the pivot may stop up to 0.20 ATR short of the LPoc (the 3-hour
  Tpoc's allowance; the 3-minute TLpoc keeps the column's nightly allowance) and there is no "less volume" rule (the Rly and its pullback trade
  in different sessions). The 1.95.0 rule (a pivot candle wholly past the LPoc counts only within 1 ATR past it), the 50% retracement and the
  R (the first candle closing back past the LPoc; no Range Read gate on the 3-hour chart) as on the 3-minute chart. A wave over 3 ATR that is
  not a Rly / Cob gets no TLpoc (no tests on those, as 1.99.0).
- Price Wave HTF keeps its decided TLpocs in its own tests file lsFlexLevels\SweepCob\<MKT>-<contract>-10800-tests.csv (no repaint across
  restarts, as the 3-minute file); the nightly (lra.liqcol_score) reads the -180- files only, so the 3-hour lines do not mix into its tuning.
- Tests: t_pba1992 10 (a break of the Rly's low keeps the Rly, inactive; the active Rly stays posted while its pullback and the forming wave are over 3 ATR; 6 candles earlier the same; a
  Rly closed past its origin is no longer active and a wave over 3 ATR is posted only once complete; the LPoc record of ITS chart read, a
  3-minute record not), t_tlpoc_htf1992 30 (both directions: through the
  LPoc, 0.19 ATR short yes / 3-minute no, 0.26 ATR short no, more volume yes on 3-hour / no on 3-minute, the 3-minute rule unchanged, no
  column, another wave, wholly past by more than 1 ATR, the R). t_tlpoc: its "3-hour chart: no TLpoc" check now expects a TLpoc.
- Not verified until his IRT restart: the badge on his live 3-hour charts (needs lsLiquidityColumn on the 3-hour price pane).
- Independent review (2026-12-15, two rounds with the Liquidity column 1.5.0): round 1 H4 (the column lost the Rly to its own pullback once
  that grew past 3 ATR) and round 2 H4b (the same on a break past the Rly's extreme) fixed as above; 3-minute charts verified unchanged.
  Regression: t_htf180 16, t_swc 49, t_tlpoc 31, t_tlpoc195 21, t_rev185 33, t_tgpoc193 20, t_wb 36, t_htfbig199 38, t_ma1991 23, t_tst, t_rev,
  t_lim191 39, t_livekey 3, t_bsr198 47, t_bsr_host198 11, t_rr192 12, t_pba1992 10, t_tlpoc_htf1992 30 (t_tune: the same 3 old failures).
  MinGW (real irtsdk.h) of the 5 builds: 0 errors, the same warnings.

## 1.99.3 (2026-12-15) - the 3-hour P and LPoc on the 3-minute chart (dark blue)
Rassul 2026-12-15 08:09 CT: "the lpoc and p from the htf should also be shown on the ltf 3m charts right ? maybe make them a darker color of
blue. this will help identify that the lower time fram is approaching or at the higher time frame poc or lpoc.. what do you recommend ?";
08:17 "yes, go" (combined-read-mockup v1.1, outputs cread2). Built on 1.99.2 (all three go in at the same IRT restart).
- Price Wave HTF posts LRA_HTL_ keyed by the SYMBOL only (no bar size, no chart - the 3-minute chart of the same contract reads it):
  "<ms>|<dir>|<origin>|<extreme>|<P>|<LPoc>|<box lo>|<box hi>|<ATR>|<active>" for the wave it posts in LRA_PBA_ - P = its Wave POC (a Rly /
  Cob's) or its block-profile P (a wave over 3 ATR), the LPoc = the 3-hour Liquidity column's latest (only when its record is for this
  wave), the LPoc's box = the column's box holding it (12 from the origin), the ATR(14) of the 3-hour chart (swc::htfLvOf / encHtl).
- The 3-minute Price Wave reads it once a second (strict: decHtl; 15 min without a post = none) and draws, under everything: the LPoc
  dashed and P solid in dark blue (#1D4ED8), thin, from the pane's left to the last candle; the LPoc box as a faint translucent band; a label
  right of the last candle "3H LPoc 3775.1 · +9.3 · 0.28 ATR" (the distance from the last close); within 0.20 ATR (the 3-hour Tpoc / TLpoc
  allowance) the line thickens and the label reads "3H LPoc 3775.1 · AT"; a level off the pane = an arrow label at that edge; a label that
  would land on another indicator's box is shortened, else moved to the pane's left edge (swc::htfLvLayout). Status: HTF_LEVELS line.
- Tests: t_htl1993 30 (the record round trip, stale / future / fields / NaN / outside the wave / direction, the LPoc box = the column's
  box, P only when the column is on another wave, the layout: lines, labels, AT at 0.14 ATR and not at 0.21, the arrow, the band, a label
  moved off another indicator's box, NaN; the hosts: the 3-minute chart reads and draws it, a stale post and another contract's post draw
  nothing).
- Independent review (2026-12-15 08:47, review_1993/FINDINGS.md) - all fixed:
  H1 labels covered the other indicators' right-side columns (Key Levels, Liquidity, Options, LMT F, Delta start ~20 px right of the last
     candle): the labels now end at the price area's right edge (cb::layout priceRight, as the Cob box); if they do not fit there, the short
     form; else the full label ends at the last candle, over its line (as the 3-minute P label).
  H2 at AT the LPoc line became solid (Windows draws a dashed pen wider than 1 px solid): now two 1 px dashed lines.
  M3 labels at the pane edges were dropped or drawn as blank boxes: a free row is searched down then up inside the pane; a label with no
     room is left out (never a blank box).
  M4 an unpainted 3-hour chart (minimized / covered) let the 3-minute lines expire: Price Wave HTF re-stamps its last post every 5 s from calc.
  L5 every 3-hour+ chart posted on every draw (a daily chart of the contract would make the lines flicker): only a 3-hour chart posts, on a
     change or every 5 s; an empty value once when the wave loses its levels.
  L6 the band could cover half the pane: none when the LPoc box is over 35% of the pane tall; a dimmer blue (#112F82).
  L7 no test of the posting side: t_htlpost1993 (the ES 3-hour Dec 14 bars: the post with the column's LPoc, the 5 s re-stamp without a
     draw, a daily chart posts nothing).
  Tests: t_htl1993 37 (+ the label bound, the short form, the edge cases, two 1 px dashed lines at AT, the band rule), t_htlpost1993 4; the
  regression (t_htf180, t_swc, t_tlpoc, t_tlpoc195, t_rev185, t_tgpoc193, t_wb, t_htfbig199, t_ma1991, t_tst, t_rev, t_lim191, t_livekey,
  t_bsr198, t_bsr_host198, t_pba1992, t_tlpoc_htf1992, t_rr192, t_key176, t_wpoc171) passes; t_tune the same 3 old failures. MinGW (real
  irtsdk.h) on the 5 builds: 0 errors, the same warnings (8 / 9 / 9 / 8 / 8, all in the SDK / pragma lines).

## 1.99.4 (2026-12-15) - the delta arrow on Tpoc / TLpoc pullbacks and at the 3-hour P / LPoc
Rassul 2026-12-15:
- 09:18 CT: "For the pullbacks, I want to implement a buy or sell trigger which is based on delta. If there is a tpoc or tlpoc that is a bullish , and the candle low is below the high of the dnpivot and has positive delta , give a buy signal. 1 signal per pivot ... The idea is that aggressive buyers are buying the poc or lpoc"
- His picks: "Pivot candle + next 3", "Any positive delta but also indicate the change in delta ratio", "Small arrow only"
- 09:28: "Delta ratio, also make sure to indicate this on bars that react from htf poc and liquidity poc". His picks: "A pivot at the 3H level", "\"3H\" before the ratio"
- 09:31: "a ltf pivot reversal will indicate a signal from ltf or htf poc or lpoc and htf reversal will also indicate signal from a htf poc or lpoc right ?"
- 09:32: "Yes show mockup" (delta-trigger-mockup v1.0-v1.2, outputs dtrig1-3)

### The rule (swc::deltaMarks / dtTrigger)
- After a bullish Tpoc or TLpoc (a DOWN pullback testing P or the LPoc), look at the pivot candle and the next 3.
  - The first candle whose low is below the pivot candle's high, with positive delta (buy volume over sell volume), gets a small green up arrow under it.
  - Bearish is the mirror: the high above the up-pivot candle's low, negative delta, a red down arrow over it.
- One arrow per pivot. None when a later candle takes out the pivot extreme first.
- Closed candles only, on the live view.
- Next to the arrow: the delta ratio = the candle's |delta| / the average |delta| of the 20 candles before it ("1.3x").
- 3-minute chart: a pivot (any wave end in the last 160 candles) within 0.20 of the 3-hour ATR of the 3-hour P or LPoc (LRA_HTL_, 1.99.3) gets the same arrow with "3H 1.3x".
  - A Tpoc / TLpoc pivot at the 3-hour level keeps one arrow (the Tpoc's).
  - Only the last 160 candles count: the 3-hour levels have no history.
- 3-hour chart (Price Wave HTF): its own 3-hour Tpoc / TLpoc.

### Drawing and data
- The arrow is a 6-px filled triangle, 3 px under the candle's low (over its high), below / above every badge at that candle (ours and the L / Z / K boards).
- The ratio is in the plain font right of it, in green / red.
- It goes on the label board ('S'), so the other indicators keep clear.
- Each closed candle's delta comes from IRT's volume at price (BARSTATISTICS buy - sell, deltaFill).
  - The last 600 candles are covered, read once each (at most 200 reads a pass).
  - A candle not loaded yet is retried on the next pass; a candle with unknown delta cannot trigger.

### Tests
- t_dt1994: 36 checks.
  - The trigger: on the pivot candle, 2 candles after, not near, the pivot broken first, no positive delta in 4, unknown delta, Tpoc / TLpoc only (not Tst, not live, not forming), one per pivot, bearish.
  - The 3-hour level: within / outside the allowance, P counts, no record, a Tpoc pivot keeps its own, older than 160.
  - The layout: 6 rows, 3 px under the low, the tip, under a badge, scrolled off.
  - The host: delta read from the volume at price, a 3H Buy drawn with "3H 15.0x", none without the 3-hour levels.

### Independent review (review_1994/FINDINGS.md): no blockers; fixed
- **S1:** the arrow kept clear of the 3-hour labels (1.99.3). They are passed to dtLayout as obstacles.
- **S2:** the arrow and its ratio are placed as one 14 px unit, below / above every badge.
  - The ratio never passes the last candle + 16 px or the price area's edge; it goes left of the arrow when it would.
  - A unit still on something after the moves is left out.
- **S3:** the 3H arrows count only:
  - pivots after the 3-minute candle that printed the 3-hour wave's extreme, and
  - waves that came to the level from outside its band (the wave's start beyond 0.20 ATR on the far side).
  - In the reviewer's ES probe this cut the arrows from about 10.7 to 3.0 per 160 candles.
- **S4:** failed volume-at-price reads are retried every 5 s, at most 10 times per candle.
- **Lows:**
  - L2: no earlier delta shows the arrow alone, without "0.0x".
  - L3: a replay re-reads the deltas.
  - L6: comments moved back to their own lines.
  - L10: a final clear check before drawing.
  - The new misleading-indentation warning is fixed, so the MinGW warning counts are the same as 1.99.3.
- **Not changed** (to confirm with Rassul):
  - L4: when the pivot candle triggers, its Tpoc badge and the arrow + ratio are on one candle (as the approved mockup).
  - L5: a pivot that goes through the 3-hour level by more than 0.20 ATR is not marked.
  - L9: 3H arrows show on any Price Wave price chart under 3 hours.
- **Tests:**
  - t_dt1994 is now 43 checks (+ the unit under the badge with its text, the 3-hour label as an obstacle, the ratio flipping left, no ratio without earlier delta, the wave started inside the band, the 3-hour extreme printed on / after the pivot).
  - The regression passes (t_tune the same 3 old failures).
  - MinGW: 0 errors on the 5 builds, warnings 8 / 9 / 9 / 8 / 8 as before.

## 1.99.5 (2026-12-15) - 3-hour key-level lines only where IN PLAY
- Request: Rassul 15:40 CT (ES 3-hour screenshot, three circled lines) "remove levels that are not in play"; 15:42 form "Within 1 ATR of price
  (Recommended)", "Go, mockup first"; 15:43 "go". Mockup: key-levels-in-play-mockup v1.0 (outputs/klplay1).
- SweepCobLogic.h keyLevelLayout: a key-level line (ON / London / Asia / prior day / prior week) is drawn only on runs of candles where the level is
  within KL_REACH_ATR (1.0) x the 3-hour ATR(14, Wilder, through the candle before) of the candle's high (high level) / low (low level) - klInPlay();
  it comes back when price returns. The current session's labels: only levels in play at the last candle. Sweep tick: only at the end of a drawn line.
- Effect on his ES 3-hour Dec 1-15: key-level line length 3,376 px -> 2,232 px; PWH 7368 (7 ATR away) gone from Dec 14 on; the Dec 3 PD / Asia
  highs and the Dec 11 Asia high shown only while in reach; ONH/AHI 7126 and LHI 7116 labels gone at Dec 15 4 PM (1.9 ATR above the candle).
- Independent review (review_1995/FINDINGS.md): S1 sweep ticks without a line (scrolled back / 1 px a candle) - fixed (endDrawn); S2 the test only
  checked one way - t_kl1995 now has a two-way coverage check (573 candle x level pairs, 0 mismatches, 20 levels in 2+ pieces), the scrolled-back /
  zoomed-out no-lone-tick checks and the no-look-ahead unit case; L1 the ATR fallback used the candle's own range at candle 14 - removed; L2 t_htf180
  wording. Not changed: labels use the forming candle's partial high / low (= "in play at the last candle").
- Tests: t_kl1995 24 checks; t_htf180 (the label check moved from Dec 7 2 PM, no level in play, to Nov 24 2 PM); full regression as 1.99.4
  (t_tune the same 3 old failures). MinGW (real irtsdk.h) 0 errors, warnings as 1.99.4.

## 1.99.6 (2026-12-15) - IRT froze: the volume-at-price reach
- Request: Rassul 16:36 CT "why is linnsofit irt crashing.. fix it .. and check for memory leaks and see if there is any code you made that is crashing
  it .. and fix."
- What the logs show: IRT started 3:01 PM and 3:31 PM, both sessions ended without "ended" (msglog cut mid-line at 3:02:57; the 3:31 session's
  Rithmic log ends 4:35:28 with every connection "Heartbeat has been quiet for 43 s"). In admin\ IRT was writing ESH7_155430_ticks.txt.bin (1.86 GB)
  and NQH7_162727_ticks.txt.bin (371 MB) at ~775 KB/s - historical ticks. IRT's own memory stayed 213-460 MB (Perf\permem2-*), so not a leak. The
  only change since the last clean run (12-14 8:42 PM - 12-15 12:51 PM): Price Wave 1.99.3 / 1.99.4 and the column 1.6.0 (installed at the 12:51
  exit). 1.99.4's delta fill asked for the volume at price of the last 600 candles - on the 3-hour charts 75 days - and IRT fetches the ticks of
  every candle a plugin asks for.
- Fix (SweepCob.cpp): swcVapAt() - no candle older than SWC_VAP_REACH (3-hour 120 = 3 weeks, what the profiles on his chart use; 3-minute 2000 =
  4 days) is ever asked for (all 6 call sites: delta fill, Wave POC, order-flow letters, block profiles, P / Tpoc, Stop Run row). The delta fill:
  3-hour 40 candles, 3-minute 300 (was 600), 60 reads a pass (was 200), a candle not loaded 3 tries (was 10), a failed pass waits 30 s (was 5 s).
- Memory: every cache is bounded (fp 3000, dl <= the fill, srhBS 2000, wpAll <= 12 waves, poc <= 600 candles) - unchanged.
- Tests: t_vap1996 (3-hour host, 600 candles: the fill reads the newest 40 only, candles 121 / 600 back never reach IRT, 3 tries then given up);
  full regression; MinGW 0 errors.

## 1.99.7 (2026-12-15) - lsPriceWaveDaily + the Align row (CobBoxLogic 1.12.0)
- Request: Rassul 17:10 CT "I think we first need alignment with the daily and the 3 hr .. i want a basic price wave indicator with zigzag and 3ma for
  the daily too .. similar to the 3 hr"; 17:12 form "ZigZag + 3-MA only (Recommended)", "Yes, a line in the RS box", "Go, mockup first" (mockup
  daily-price-wave-mockup.html v1.0, outputs/pwdaily1); 17:22 "build"; 17:28 "our first step will be to identify rotational alignement where both the
  daily and the 3hr are both rotating up or down and have closes below the 3ma, so both will have to be red or both will have to be green"; 17:30
  "regarding the close , it is based on the last close , because the current Last price which looks like the close may open above"; 17:31 "i think
  you got it right in the mockup"; 18:01 "put align on top of RS , move the name of the marekt like ES from RS to Align and just have the 3 arrow heads
  next to it with the time frame like D above the arrow head" (form: the 3rd arrow = "3m (this chart)"). Mockup v1.1 (outputs/pwdaily2).
- lsPriceWaveDaily (PriceWaveDaily.cpp = SweepCob.cpp + SWC_ZIG + SWC_HTF + SWC_DAILY), on the DAILY price chart: the 3-bar High/Low ZigZag (green up,
  red down, the live leg dashed) and the 3-candle MA (green / red / grey as on the 3-hour chart), both 2 px - nothing else. NO VAP_REQUIRED flag and
  no call path to IRT's volume at price (pump: feed, live view, post only). A chart whose seconds per bar IRT does not give (<= 0) runs as a day.
- The ALIGN READ = each chart's 3-MA colour at its LAST CLOSED candle (swc::lastMaState of the live view of the closed candles = the colour ma3Layout
  draws there): green = the ZigZag wave is up and the candle closed above the MA, red = down and below, grey = against. The forming candle never
  counts; the colour holds until the next close.
  - lsPriceWaveDaily / lsPriceWaveHTF post it: LRA_PWR_<MKT>_86400 / _10800 = "<ms>|<state>|<bars>" every 5 s (worked out once per closed candle);
    the key is removed when the chart changes market / bar size.
  - the 3-minute chart (cobBoxPublish) uses those posts when they are under 10 minutes old, else walks its own candles (swc::alBars: 17:00-16:00
    sessions, 3-hour buckets ending 8 / 11 PM, 2 / 5 / 8 / 11 AM, 2 / 4 PM = his 3-hour chart's candles; a partial first bucket / session left out;
    the last one = forming; swc::alignOf: Price Wave's engine + live view over the closed ones, cached until they change). Checked on the research
    bars (agree.cpp, ~1,500 points a market): the 5000-candle window = the full history 99.6-100% (daily, ES NQ GC CL) and 100% (3-hour).
  - the 3rd arrow (3m): this 3-minute chart's own 3-MA colour at its last closed candle, the same rule (worked out once per closed candle).
  - CobBoxLogic 1.12.0: Line 10th field "d,h3,m3" ("-" = none; old 9-field lines still decode); the RS box's ALIGN row ON TOP: per market its name
    (moved out of the RS chip) and three arrow heads D / 3H / 3m in their colour ("-" grey / unknown) with the time frame above each; a 2 px green /
    red outline when D and 3H agree. The box is one chip row (32 px) taller.
  - the daily / 3-hour chart draws the MA segment of its last closed candle in the colour decided at its close (swc::ma3PinLast; review M1): the chart
    and the Align arrow always agree (before, the forming candle's ZigZag could recolour it - 11% of closes on his candles).
- Tests: t_align1997 (57: lastMaState = the drawn colour on every prefix of his ES 3-hour and daily candles; the buckets = his 3-hour chart's ends and
  each = its 3-minute bars; the forming candle +/-400 changes nothing; cache / replay / market change; bad input; decPwr; the Line field; the Align
  row layout), t_pwd1997 (23: daily host - lines only in their colours, 0 volume-at-price calls, only LRA_PWR_ES_86400 posted, the forming candle
  changes nothing, seconds per bar 0, 5000 candles 37 ms first pass under ASan), t_pwr1997 (6: the 3-hour post on every closed candle of his
  Dec 1-15 chart), t_cbxal1997 (10: posts win, stale / garbled -> own walk, the RS box draws Align, 0.6 ms a calc). Full regression; MinGW (real
  irtsdk.h) 0 errors on the 6 builds, warnings as 1.99.6.
- Independent review (review_1997/FINDINGS.md): H1 a daily / 3-hour chart switched to another market with the same dates kept posting the old
  market's colour until the next close - fixed (a generation counter bumped at every new market / bar size / replay is in the closed-candle key;
  t_pwd1997 switches ES -> NQ); M1 fixed (above); M2 the build line - added to gex-build.bat; L: decPwr rejects negative stamps; the 3-minute chart's
  own daily walk needs 8+ closed days ("-" below); the post is removed when the indicator is removed (~SWState) or the chart changes market / bar
  size; the daily build posts as 86400 for any seconds per bar of 20-25 h; lsPriceWaveDaily's volume-at-price helpers return at once (compiled out).
  Not changed: off hours a candle counts as closed only once the next one exists (as every Price Wave rule); two charts of the same market and bar
  size share the post (last writer).
- Not verified - needs his IRT: the daily chart's seconds per bar (86400 expected), and that his daily candles are 5 PM - 4 PM sessions (if they are
  RTH-only the 3-minute chart's own walk can differ from the daily chart; the daily chart's post wins whenever lsPriceWaveDaily is on it).

## 1.99.8 (2026-12-15) - the delta arrow on the unconfirmed pivot too
- Request: Rassul 18:38 CT (his GC 3-minute chart, a TLpoc on the 6:12 -> 6:36 PM pullback up into the LPoc 3719.5) "did you implement the signal ?
  why is there no signal"; the 6:36 pivot was still the ZigZag's live leg (confirmation needs a candle under the lows of the 3 before it), and 1.99.4
  drew the arrow on confirmed pivots only. 18:42 "yes" to "make the delta arrow print on the unconfirmed pivot too".
- SweepCobLogic.h deltaMarks: live (provisional) Tpoc / TLpoc pivots and live pivots at the 3-hour P / LPoc get the arrow too - the pivot candle and
  the trigger candle still have to be closed. It can move or go when the ZigZag redraws (a new extreme), as the Tpoc / TLpoc badge does.
- Tests: t_dtlive1998 (6: his GC candles of the evening - the 6:36 live pivot, a Sell at its close with a negative delta, a new high at 6:39 moves it),
  t_dt1994 (44: a live pivot gets the arrow; a live pivot whose candle is still forming does not). MinGW 0 errors, warnings as 1.99.7.

## 2.0.0 (2026-12-15) - signals only when the rotations are in sync (AlignRead.h 1.1.0, CobBoxLogic 1.13.0, CobSignalLogic 1.18.0, lsCobSignal 1.20.0)
- Request: Rassul 20:13 CT "the other thing is that signals need to consistent with the rotations, so update cob , bo , rly's etc. to show only when
  consistent . so the foundation or precondition is that the rotations are in sync , then show the signals.. do you understand". Form: not in sync
  -> "No signals (Recommended)"; rotations -> "D + 3H (Recommended)"; signals -> "all"; "Go, mockup first" (mockup rsync1/signals-in-sync-mockup.html).
  Grey daily (Dec 15 ES: every signal of the drop hidden until 5 PM) -> "Hide (as agreed)". 20:38 (the RS box in 2 rows) "this needs to be redone
  because it is way too tall, show me the mockup first" -> mockup alrow1/align-row-mockup.html -> "A: one-line Align row (Recommended)"; 20:53 "A".
- The rule (every chart, every signal, judged at the signal's own candle - nothing changes later): a bullish signal shows only when the daily AND the
  3-hour colours are both green; a bearish one only when both are red; mixed or grey -> hidden. A chart's colour = its 3-MA colour at its last CLOSED
  candle (the 17:28 / 17:30 rule). The 3m arrow is information only. Hidden signals are still worked out (records, the nightly) - only not drawn.
  - 3-minute Price Wave: Cob, Rly (wave direction, at the wave's end); Lvp, Pb, Tst, Tbo, Tpoc, TLpoc, Tor (the pullback's direction), R (its own
    candle), TgPoc, the Rly / Cob test lines, the delta arrows (each at its trigger candle).
  - 3-hour Price Wave HTF: the same badges, judged by the daily colour (from lsPriceWaveDaily's post, else the 3-hour chart's own walk of its candles
    into daily sessions) and the 3-hour chart's own colour at that candle.
  - Daily: no signals, unchanged.
  - The RS box's Cob box and Signal chip list only the Cobs in sync (their size / direction still count for the RS).
  - The SR / SRc / c stop-run badges on the 3-minute price chart (sell stops under a low = bullish) and the Price Wave pane's Cob / Lvp tags (from
    the 3-minute chart's post).
  - lsCobSignal 1.20.0: the M (Mdb) badges and the CoB entry (38.2) line follow the rule, read from the 3-minute chart's post LRA_ALN_<MKT>; a post once
    read stays in force (the 4-5 PM halt, the weekend, the Price Wave chart closed); candles newer than the post's 3-hour candle hidden; no post ever
    read (Price Wave not on a 3-minute chart of that market) = drawn as before. Its Cob / Lvp labels and Rev have been off since 1.18 / 1.19.
  - lsBreakout: draws nothing since Nov 19 (BKO_DRAW false, records only) - no change needed.
- A period's colour is FROZEN once used (review H1): the colour that judged a session / 3-hour candle while it was current is kept (at the key just
  before it) and never changes afterwards - not when the 3-minute chart's own walk disagrees with the daily / 3-hour chart's post (another contract or
  data: 8 of 69 3-hour candles in the review's ES test), not after a replay with fewer candles (the history is kept, M2), not after a restart (the
  3-minute chart keeps the USED colours in lsFlexLevels\SweepCob\align-<MKT>.txt: written when changed, at most every 30 s and when the
  chart is removed / changes market, .tmp per chart then replace (written through); read once, 64 KiB at most, strict parse, this market only).
  A post's colour is never replaced by the own walk's; a period older than one already used is never changed; nothing is frozen while the chart is
  more than 3 hours behind the PC's clock (the weekend, an old contract, data still filling in); a daily / 3-hour post counts only when its last
  closed candle (now in LRA_PWR_: "<ms>|<state>|<bars>|<END time>") is the one before this chart's session / 3-hour candle. One writer per market
  (LRA_ALNW_<MKT>: two ES 3-minute charts - EP / ES, two contracts - one posts and writes, the newest data wins). The 3-hour chart loads the days'
  colours from the same file, then keeps its own the same way while IRT runs.
- How: AlignRead.h (namespace aln, SDK-free): the session key (5 PM - 4 PM), the 3-hour bucket key (candles ending 8 PM, 11 PM, 2 AM, 5 AM, 8 AM,
  11 AM, 2 PM, 4 PM), the timeline (every closed daily / 3-hour candle's colour + the current ones), at() = the colour as of a candle's time (its own
  session / bucket -> the last closed one before it), show(), the post codec (ascending, <= 2000 entries, <= 32000 chars, same clock, max age).
  swc::closedMa(E) = the colour of the last closed candle without copying the engine (= lastMaState(liveView(E)) on every candle of 4 charts).
  AlignCache keeps both histories from the 3-minute chart's own walk; alignRead() (1/s) builds the timeline from the walk + the daily / 3-hour posts.
  zigLayout takes View::gate (empty = no gate).
- CobBoxLogic 1.13.0 (option A): the Align row is one line - "D 3H 3m" written once at the left, each market's chip = its name + 3 arrow heads; the
  2 px outline when D and 3H agree. The RS box is 244 -> 110 px tall for his 7 markets (mockup numbers).
- Not gated (levels / inputs, not signals): the Wave POC / P, the 3-hour P / LPoc lines, the posts other indicators read (LRA_RLC_ / REV_ / RLW_ / PBW_
  / POF_ / PBA_ / HTL_: lsRangeRead's dot, lsMFI / lsMOM, lsRevRead, the Limit Profile zones) - lsRevReadMarks waits for his answer. The 3-hour
  panes (htfPaneLayout) draw no tags. lsBreakout draws nothing (BKO_DRAW false since Nov 19), no change.
- Independent review (review_2000/FINDINGS.md): H1 a period's colour switched source when it closed (fixed: frozen once used, the file); H2 the Cob
  box / Signal chip listed out-of-sync Cobs (fixed); H3 lsCobSignal ungated everything 10 minutes after the last post (fixed: aln::Reader); M1 a hidden
  counter-Rly no longer ended the Rly test line before it (fixed: every Rly / Cob still ends it, only the drawing is gated); M2 the 3-minute chart's
  daily history (2-5 days) shrank at every replay (fixed: kept, + the file); M3 the CoB entry line (fixed); M4 SR badges and the pane tags (fixed;
  the posts above left as they are); M5 lsBreakout draws nothing; M6 lsCobSignal's gate tested (tests_cobsignal/test_cobsignal_aln120.cpp).
  L1 a new market / bar size clears the timeline and a new 3-hour candle re-reads at once; L2 the 3-hour colours kept for every candle the engine
  holds; L3 the post removed with the indicator; L5 binary search.
- Second review (review_2000/FINDINGS2.md, no H; 952,890 checks of the frozen colours across a weekend, 0 wrong): M1 the last value seen was frozen
  whatever its source / candle (fixed: post flag, forward only, the 3-hour clock guard, the post's candle checked); M2 two ES 3-minute charts both
  posted / wrote (fixed: one writer); M3 the 3-hour chart's days not kept (fixed: loaded from the file); L1 the 3-hour chart re-reads at a new
  session at once; L2 out-of-sync stop runs dropped before the latest per wave is picked; L3 the last write when removed / market change, written
  through; L5 the post decoded only when it changed. Known: L4 an lsCobSignal added while no 3-minute Price Wave chart posts is ungated (as before);
  L6 at install only the last 3-5 days are known (the 3-minute walk) - older signals stay hidden until the file has built up. Not changed: L4 a chart whose bar size does not divide 3 hours draws no signals
  (unknown = hidden); L6 a delta arrow is judged at its trigger candle and its Tpoc / TLpoc at the pivot (each at its own candle); L7 / L8 minor.
- gex-build.bat: AlignRead.h added to the header list of every plugin that includes SweepCobLogic.h (SweepCob, SweepCobZig, PriceWaveHTF,
  PriceWaveDaily, PriceWaveHTFPane, WaveVolumeHTF, BlockProfile, LiqProfile, LiquidityColumn, MoneyFlow, Momentum) and of CobSignal.

## 2.0.1 (2026-12-16) - the "Trend" row for market selection (CobBoxLogic 1.14.0)
- Rassul 04:46 CT: "the bottom line is that the top row will help with market selection, indicating the 2 arrows are in the same direction . the two
  arrows are for the daily and the 3 hr .. When they do this they indicate a market is rotating up or down indicating rotation markdown on higher
  timeframes ... this will then serve as a gate for taking long or short trades on lower timeframes. by seeing singals that are indifify trend
  continuation (breakout + pullback tests) or trend reversals (cob) in that direction"; 04:47 "yes" to dimming the markets not aligned (mockup
  dimrow1/align-dim-mockup.html, his 8:38 PM box); 04:48 "GC shows the two arrows down for daily and 3 hr, so now i will wait for breakdown or cob on
  it"; 04:51 "update the first line to say Trend instead of D 2H 3m".
- The RS box's top row is named "Trend"; a market whose D and 3H arrows are not both green or both red is dimmed (grey name, the darkest green / red
  arrows); aligned markets keep the white name, bright arrows and the 2 px outline. Nothing else changes; the box height is the same.
- lsRevReadMarks (asked 2026-12-15): nothing to gate - it draws only the A / E sequence letters and the Ex badge (context); I / Rev / FT / Tst / Bk /
  Sw / Cx have not been drawn since early December.


## 2.0.2 (2026-12-16) - the 3-hour R1 / R2 / S1 / S2 and the 3-hour spring / upthrust on the 3-BAR ZigZag; the daily ZigZag ratios
- Rassul 04:53 CT: "I also want you to update the sp and ut to be based on 3 bar instead , do you understand" and "I also want R1 R2 and S1 and S2
  lines drawn , similar to the way they are now , but using 3bar instead of 1 bar"; form: Sp / Ut = "3-hour spring / upthrust (Recommended)" (the CoB
  sweep of a 3-hour S1 / S2 / R1 / R2), "Replace with 3-bar (Recommended)", "Go, mockup first" (sr3m2/sr3-mockup.html: ES R1 7118.50 / R2 7126 ->
  R1 7126 / R2 7197.75 at 8:54 PM Dec 15; GC the same levels; 3-hour pivots over 8 sessions ES 15 -> 10, GC 24 -> 13).
- Rassul 05:01-05:02 CT: "the zig zags should have prices ... i dont see it on the dly price wave"; form "ZigZag prices", then (correction: the
  3-hour numbers are wave ratios) "Same as 3-hour (Recommended)"; mockup dlab1/daily-zigzag-ratios-mockup.html (ES / GC daily).
- ONE set of 3-hour levels everywhere, on his 3-bar High / Low ZigZag of the 3-hour bars (a leg turns when a 3-hour bar takes out the lows / highs
  of the 3 bars before it; the same rule as Price Wave's own ZigZag):
  - cobs::Htf (CobSignalLogic.h 1.19.0): lsCobSignal 1.21.0's R1 / R2 / S1 / S2 lines and the CoB's 3-hour sweep (checkWaveHtf), Price Wave's
    3-hour levels and Cob 3-hour sweep, CobCheck.h (Wave Volume), WavePOC's CoB.
  - hsr::Walk (HtfSr.h 1.1.0): lsHtfSR 1.1.0, the Limit Profile's levels, HodLod / NowLevels, Stop Spike, Reversal Read (+ Marks), Vol Read /
    Range Read.
  - analytics/lra/trade_def.py htf_levels (HTF_ZZ_BARS = 3): the locked CoB definition's 3-hour sweep in the nightly CoB study (cob3h_score,
    hodlod_sweep, level_setups follow). Parity: Python = cobs::Htf = hsr::Walk on 20,122 ES 3-minute bars, 0 differences.
  - The HOURLY walks stay 1-bar (Price Wave's hourly walk calls Htf::step; LevelMarks' PivWalk) - only the 3-hour levels were asked for.
    hsr::Walk::zz = 1 keeps the 1-bar walk for t_bk17's PivWalk parity check only. ls3hBO (Bo3hLogic.h) has its own walk: unchanged.
- Daily Price Wave: the ratio at each ZigZag pivot (swc::zigRatios: bold 10 pt, green over a high / red under a low, 4 px off the pivot, the next row
  out on overlap; the newest pivot's label ends at the last candle instead of being dropped). Nothing else on the daily.
- gex-build.bat: RevRead now lists HtfSr.h, WavePOC lists CobSignalLogic.h (they include them; without it they would not rebuild).
- Independent review (review_2002/FINDINGS.md): the walk is right - step3 = Price Wave's own 3-bar engine, parity 0 differences on 179,586
  random bars (cobs::Htf = hsr::Walk = trade_def; zz 1 = the old walk; pivots = swc::Engine's). Fixed: H1 the two lines above in
  gex-build.bat; M1 cob3h_score 1.0.1 PARITY_FROM 2026-12-17 (the record file keeps 1-bar decisions before the install); M3 the texts that
  still said 1-bar (lsCobSignal / lsHtfSR descriptions, the HTF_RULES status line 1.19.0, comments in CobSignalLogic.h, CobBoxLogic.h,
  LevelMarks.h, Bo3hLogic.h, SweepCobLogic.h). Open: M2 ls3hBO's own SP / UT badges still walk 1 bar (asked Rassul); CobCheck.h's Win table
  was measured on the 1-bar CoB set (the nightly cob3h_score re-checks every cell); a chart holding under ~4 days can show a different R1 / S1
  (the 3-bar walk needs up to ~85 hours of history to settle, was ~50).
- Tests: Price Wave 34 suites as 2.0.1 (t_tune the same 3 old failures); t_pwd1997 26/0 (new: the ratios on a tall pane, 5 of 5 pivots, value /
  colour / side, inside, no overlap; one per wave over the whole chart 66 / 66); test_htfsr 98/0 (ES parity 0 / 20,122); test_cobsignal_htf
  48/1 (the old line-109 failure), _190 6/0; 29 consumer suites (HodLod, LevelMarks, Stop Spike, VolRange, Breakout, Turn, ZzoCob, review,
  sqm, flow read) the same as before except t_hl2440 (3h keys now R1 3894.0 / S1 3502.9; the Bk R1 check uses the 3-bar R1) and t_bk17
  (PivWalk parity against zz 1). MinGW (real irtsdk.h) 27 builds: 0 errors, the same warnings.
- Not verified - needs his IRT: the R1 / R2 / S1 / S2 lines on his charts after the restart (ES at 8:54 PM Dec 15: R1 7126, R2 7197.75).

## 2.0.3 (2026-12-16) - the BO / BD breakout badge on the 3-minute chart
- Rassul 06:10 CT (6E 3-minute picture): "so now that we have rotational alignement , the next step is to look for signals on the lower time frame
  starting with breakouts like this"; 06:37 "this is a breakout to the downside with the 3hr and daily timeframe rotational alignement" (the Dec 15
  5:39 PM candle under the 0.2 high, circled); 06:44 "i asked you to implement the signal"; 06:47 "this bar is a breakdown because the htf daily and
  3hr are rotating down, so on the 3 min , you need to mark the breakdowns". Mockup brk1/breakdown-badge-mockup.html (his 6E Dec 15 candles).
- brkSignals (SweepCobLogic.h): on closed candles, BD = the first candle that CLOSES below the last confirmed 3-bar ZigZag swing low (confirmed
  before the candle; same session or under 6 hours old) with a range bigger than the candle before; one per swing low. BO = the mirror at the last
  swing high. The badge (zigLayout): red "BD" under the candle / green "BO" over it, the candle's Thrust under the letters ("2.8x"); only in the
  Trend row's direction (v.gate, 2.0.0: daily and 3-hour both red = BD only, both green = BO only, else none; no timeline = none); never on the
  3-hour / daily chart; none on a candle that already carries Price Wave's B; pushed out until clear of every other mark. Decided at the close,
  never repainted. 6E Nov - Dec: about 11 breaks a session, about 2 drawn (in sync).
- Rassul 06:58 CT "this is good , now add the other pullback tests and update the mockup" (mockup v2): the wave holding a BO / BD candle (not a
  Rly / Cob) is a BO / BD wave (markBko): its pullbacks get the Rly tests - Tst (back to the broken swing), Tbo (back to the BO / BD candle), Tor
  (back to the origin) - and the R, by the same rules (markTst / markBkt / markToi / markLimit / markDeeper / markRev with parW); its break line =
  the swing it closed through, its break candle = the BO / BD candle (breakPick). A 2nd marking pass in liveView: a Rly / Cob test stays exactly as
  the 1st pass decided it (checked: 0 Rly / Cob tests changed on the 6E and ES fixtures; 82 / 46 BO / BD tests added); a pullback tested only as a
  BO / BD's remembers its breakout candle (bkoT) and shows only when that BO / BD was in sync too. 6E Dec 15: BD 5:39 PM, Tbo 6:09 PM, Tor 6:33 PM,
  R 6:39 PM. 3-hour / daily charts: no BO / BD waves.
- Rassul 07:09 CT "arent these also tests ?" (mockup v3: the 7:09 PM and 7:51 PM pullbacks): an older Rly's pullback limit ran over the newer
  BD and wiped its tests - a newer same-side BO / BD wave now owns the pullbacks after it (pass 2 only; the 1st pass is unchanged): 7:09 PM = a
  2nd Tor 92% of the 5:39 PM BD, 7:51 PM = a Tst 67% of the 7:33 PM BD, R 7:54 PM.
- Rassul 07:24 CT "lets also add a rule that the breakout down needs to close below the session vwap" (mockup v4): BD closes below the Session
  VWAP at its candle (Engine::VW, as lsSessionVWAP draws it), BO above; no VWAP yet = no signal. 6E Nov - Dec: 599 -> 475 breaks.
- Independent review (review_2003/FINDINGS.md): H1 the nightly TEST record took a BO / BD test's parent from the nearest Rly - BO / BD tests are
  not recorded (recTests skips bkoT) and not posted to lsCobSignal (LRA_PBL_); M1 the BD gave way to a B from the live view (could appear later =
  repaint) - now the B gives way on a BD candle (one break badge per candle, the BD never repaints); M2 the 2nd pass now runs on a copy and only
  its additions come back (the BO / BD tests, their R / retracement, the BO / BD parents' marks and cut) - every Rly / Cob test, R, cut, TLpoc
  candidate stays as the 1st pass decided (checked old vs new on 3 fixtures: 0 changes); M3 (open, asked): the first close through a swing uses
  it up, also when that candle is narrow or on the wrong side of the VWAP.
- Measured before the build (study bostudy/, 7 markets ~400 sessions, LEARNING): the plain break is the setup, not an entry - entry at the break
  close (stop past the leg's origin, 2R) aligned -0.08R vs mixed -0.12R; his PB Rev after a break aligned +0.10R (1,130, 70%) vs mixed +0.07R vs
  against +0.02R (NQ +0.21R, CL +0.25R, GC +0.16R, HG +0.18R; NG / 6E negative).

## 2.0.4 (2026-12-16) - Cobs follow the DAILY colour alone; the 3-MA colour follows the CONFIRMED 3-bar rotation (AlignRead 1.2.0, lsCobSignal 1.22.0)
- Requests: Rassul 08:21 CT "i also want to get the cob signals right but i think the alignment has to be specifically with only the dly timefram
  rotation specifically"; 08:22 "so basically the moving avg for the dly should be red meaning that the last close is below the 3ma and the rotation
  is dn"; 08:24 "are you lookding for the daily on the current day or the last daily close ?" (the last close); 08:26 (his ES daily, the Dec 2 high
  pivot) "how many cobs are in the down rotation from the high pivot"; 08:31 "cobs require the daily to be favorable" (after the study: daily colour
  with the Cob 51% / +0.02R on 936 Price Wave Cobs = no better than all; daily + 3-hour 58% / +0.10R; the locked CoB with the daily 46% / -0.15R -
  told him; his call). 08:33 "breakouts / breakdowns with theh dly and the 3 hr and cobs with the daily rotation .. am i right ?" (yes).
  08:39 (GC 3-hour, the forming candle after the 3644.6 low drawn grey) "why is this rotation gray, when the last close was below the 3ma and there
  was no 3 bar based reversal ?" Mockup cobd1/cob-daily-rule-mockup.html (ES Nov 23 10:06 AM bearish Cob ONH: daily red, 3-hour green - hidden by
  2.0.3, shown by 2.0.4; reached 1.33).
- The Cob rule: a Cob shows when the DAILY colour (the last closed daily candle: its 3-bar rotation + its close vs its 3-MA) points its way - the
  3-hour is not asked; grey = hidden. Everything that hangs off a Cob follows it: its Lvp, the tests of its pullbacks (Tst / Tbo / Tor / Tpoc /
  TLpoc - the pullback's parent found by pullParent, the tests' forward rule read backwards), their R, its test line (and its B), its TgPoc, the
  Price Wave pane's Cob / Lvp tags, the RS box's Cob box / Signal chip, lsCobSignal's CoB entry line and Mub / Mdb. Rly, BO / BD and their
  pullbacks keep the daily + 3-hour rule. How: View::gateC (empty = gate: 2.0.3's output unchanged); the 3-minute chart aln::showD on its timeline,
  the 3-hour chart the daily part of its gate, the pane / lsCobSignal aln::Reader::showD.
- The rotation (rotAt): the 3-MA colour of a candle = its CONFIRMED 3-bar ZigZag rotation (after the last confirmed pivot the leg in progress, before
  it the confirmed wave) + the close vs the 3-MA. 2.0.0 - 2.0.3 used the leg the dynamic ZigZag DRAWS, so a bounce off a new low (the provisional
  opposite leg, e.g. GC 3-hour "0.2" after 3644.6) turned the colour grey without a 3-bar reversal - and the Trend row / gates with it once that
  candle closed (GC: the 11:00 AM candle would have closed grey; now red). The MA line, closedMa / lastMaState (Trend row D / 3H, the posts, the
  gates, the align walk) all use rotAt. liveView keeps the confirmed d / start in Engine::rotD / rotS (it clears d). The provisional leg is still drawn.
- ES Dec 2 - 16 (his daily down rotation, March contract; Dec 1 - 11 the December bars + 66.5): 8 Cobs - 3 bearish (all reached 1.33: Dec 2 9:30 AM
  LonHI and Dec 3 12:45 PM ONH with the daily still green, Dec 10 9:33 AM LonHI with it grey) and 5 bullish (1 reached 1.33). Under 2.0.4 none of
  them shows except the 8:57 AM Dec 2 bullish Cob that made the high (daily green; lost) - the same as 2.0.3. ES Nov 2 - Dec 16: 4 Cobs newly shown
  (Nov 6 9:39 AM / 11:54 AM, Nov 10 9:06 AM, Nov 23 10:06 AM; 2 reached 1.33).
- Independent review (review_2004/FINDINGS.md, 1 H / 3 M / 6 L): H1 a Cob's test after the Cob's own BO wave was judged as the BO's (D + 3H)
  - pullParent now mirrors the first pass (Rly / Cob parents only; a BO / BD's tests carry bkoT) - ES Oct 23 11:27 AM Tbo / 11:36 AM R now follow
  the daily (t_cobd2004); pullParent = the first pass's parent on every tested pullback of the ES / 6E fixtures (0 of 203 differ). M1 a Cob's Tpoc /
  TLpoc delta arrow followed D + 3H (DtMark::cobPar now). M2 (not changed, his call): the MA LINE still recolours the candles after a pivot when a
  later 3-bar reversal confirms it (the ZigZag redraws them as the new leg) - the gates / posts use the colour at each close (frozen), unaffected;
  an "as of its close" line is possible (needs a mockup + his OK). M3 t_ma1991 / t_align1997 re-run: pass. L1 an Lvp's tests by its parent (Lvps
  off). L2 a view of a view keeps rotD. L3 comments / CobSignal description v1.22.0. L4 (tell him) at the install the colours already used stay
  as kept in align-<MKT>.txt; new candles by the new rule. L5 pullParent only for a pullback badge; closedSt = closedMa (no live-view copy). L6 none.
- The rule change in numbers (2.0.3 -> 2.0.4 colour at the close): ES daily 123 of 416 candles change (57 grey -> green / red, 66 green / red ->
  grey, none green <-> red); ES 3-hour 26 of 71; 6E 3-hour (from 3-minute) 83 of 250. Those days / 3-hour candles show different signals.
- CobBoxLogic 1.15.0 (Rassul 09:56 CT "for the arrrow heads , you just need to have arrow heads for the daily and the 3hr only", his RS box
  screenshot): the Trend chip = the name + 2 arrow heads (D, 3H); the 3m arrow is no longer drawn (still in the LRA_CBX_ post). Same 2.0.4 build
  (not installed yet when changed). t_align1997 59/0, t_cbxal1997 10/0, t_cbx 74/0; MinGW SweepCob 0 errors, 33 warnings.

## 2.0.5 (2026-12-16) - a 3-minute close through the candle before the period that closed against its 3-MA (AlignRead 1.3.0, lsCobSignal 1.23.0)
- Requests: Rassul (after installing 2.0.4) 10:21 CT (GC 3-minute, a break, no BD) "why aren't there breakdown signals here when the 3h and daily
  are down and there is a break" (GC daily grey: Dec 15 closed 3724.9 over its 3-MA 3721.6); 10:28 (ES) "is the reason why you are not showing
  breakdowns here because the last close is above 3 ma on 3 hr" (ES 3-hour green: the 8 AM candle closed 7004.50 over 6998.08); 10:31 "so we will
  need to modify the rules, that the bo would need to close below the 3hr that closed above and for gold the 3 hr would need to close below the daily
  that closed above the 3ma"; 10:34 "for the daily it could also be a 3min close below the daily bar that closed abvoe the ma too right , that would
  put the rotation back down"; 10:36 "i'll take your recommendation, mockup" (the candle's low / high, kept to the period's end, green or grey alike,
  the mirror, Cobs too; mockup ovr1/override-rule-mockup.html); 10:59 "In both cases the rotations are consistently dn because the 3 min close
  right ?"; 11:00 "Yes. Build. The point is for the rotations to be in the same direction."
- The rule (swc::alOverrides): the last closed daily / 3-hour candle before a period closed ABOVE its 3-MA - the first 3-minute candle of the period
  that closes BELOW that candle's low turns the period RED from that candle on, to the period's end; closed BELOW its 3-MA - the first close ABOVE its
  high turns it GREEN. Green or grey alike. Everything gated reads it: BO / BD, Rly and their tests (D + 3H), Cobs (D), the Price Wave pane's tags,
  lsCobSignal's entry line / Mub / Mdb (the post). The 3-hour chart: its own 3-hour closes through the day before (the daily part of its gate). The
  Trend row shows the colours in force now. The frozen history (Hist) keeps the colours used at each period's start; the overrides sit on top
  (Tl::OD / OH: key, the flip candle's END time, the colour), posted as 2 more fields (a 1.2.0 post still reads).
- ES Dec 16: the 3-hour red from the 8:33 AM 3-minute close (6986.50 under the 8 AM candle's low 6987.25) - the 8:48 AM BD 2.1x shows. GC Dec 16: the
  daily red from 4:30 AM (3673.1 under Dec 15's low 3673.3) - the 5:12 AM and 9:57 AM BD show. ES Nov 1 - Dec 16: 12 of 32 days and 82 of 259
  3-hour periods get an override; GC 6 of 13 / 29 of 108.
- Tests: t_ovr2005 24/0 (codec, at(), alOverrides = an O(n^2) reference on ES / GC, no repaint over prefixes, his two cases, the ES 8:48 AM BD with
  the override and not without); t_gate2000 + 3 (the timeline / post / Trend row carry the overrides); t_gateh2000 + 1 (the 3-hour chart's days).
- Independent review (review_2005/FINDINGS.md: 0 H, 1 M, 5 L; "OK to ship"): L3 no bars -> no overrides (guard); L1 the post carries only the
  posted periods' overrides and stays under 30000 characters (oldest out); L2 no override in the warm-up / without a daily read (8+ days or a post);
  L4 a flip that points the way the period's own colour already points is dropped (the own 3-minute walk's candle can differ from the daily / 3-hour
  chart's). M1 NOT changed (known): the overrides are rebuilt from the chart's candles (about 11 days) after a restart, not kept in the file - signals
  older than the chart's window (lsCobSignal's oldest) can differ after a restart. L5 a flip reaches the gate up to 1 s after its candle closes.
  t_ovr2005 24/0, t_gate2000 30/0, t_gateh2000 9/0, t_cbxal1997 10/0 (the Trend row = the colours in force now), t_align2000 59/0, + the 2.0.4 suite
  (t_cobd2004 69/0 ...) ; test_cobsignal_aln123 24/0; MinGW 12 plugins 0 errors, the same warnings as 2.0.4.

## Price Wave 2.0.6 (2026-12-16 13:26-13:44 CT) - the 3-MA colour as of each close; the forming candle keeps the last close's colour
Rassul (CT): 13:26 CL 3-hour screenshot "why is this gray ? it should be red"; 13:27 "and this should be green"; 13:40 "do you realize that the
clolor is supposed to be red"; 13:41 "yes"; 13:43 ES daily "this is the daily chart , why did you make the ma gray"; 13:44 "the current rotation is
down and the close hasn't occurred yet". Mockup: cl-3h-ma-colour-mockup.html.
- Each candle keeps the colour it had AT ITS CLOSE (= what the Trend row showed then). Engine::rotC records every closed candle's confirmed 3-bar
  rotation when the next candle arrives; ma3Layout reads it. 2.0.4 - 2.0.5 coloured a candle by the wave it ended up in, so a later reversal
  recoloured the candles after its pivot (CL Fri 12/11 2 PM / 4 PM grey instead of red).
- A close within half a tick of the MA counts with the wave (maSide; the MA of 3 closes moves in thirds of a tick): CL Mon 12/14 2 AM closed
  77.73, the MA 77.733 - green (was grey). Same rule for the Trend row, the gates and the override side (a close at the MA takes its colour's side).
- The forming candle's segment keeps the last closed candle's colour (ma3Layout formIdx, ma3PinLast covers it): the ES daily today was grey from the
  live price, now red until the day closes.
- Seen in the CL mockup: candles that closed against a rotation that was still in force are grey now where 2.0.5 showed the later wave's colour
  (CL Mon 12/14 8 AM - 2 PM: red -> grey; the reversal down came at 4 PM).
Tests: t_ma2006 (new, his CL chart: both circles, every candle 200 - 235 = an engine rebuilt candle by candle, the forming candle, maSide, rotC),
t_ma1991 updated (4 expected colours + the 77-colour string, now also checked against the candle-by-candle rebuild), version checks -> 2.0.6;
t_align1997 / t_align2000 / t_gate2000 / t_gateh2000 / t_ovr2005 / t_cobd2004 / t_pwd1997 / t_cbxal1997 / t_pwr1997 pass unchanged.
Not verified - needs his IRT: the CL 3-hour and ES daily lines after the restart.

## Price Wave 2.0.7 (2026-12-16 14:10 CT "ok.. build") - finished candles after the close; the override on the forming segment
The two items the 2.0.6 review found (M1 / L2), offered at 14:07 and approved:
- Once the market is closed (4 - 5 PM CT Monday - Thursday, Friday 4 PM - Sunday 5 PM; mktClosed on the PC clock) the last daily / 3-hour candle is
  finished, though IRT keeps it "forming" until the next session's first bar: the line shows its own close's colour (closedWith), the daily /
  3-hour chart posts it (LRA_PWF_<MKT>_<spb>) and the 3-minute chart's Trend row shows it (the post when under 10 minutes old, else
  alignClosedNow on its own candles - the days only with 8+ closed days, as alignOf). Holidays are not in the schedule: on a holiday the candle
  stays "forming" (the last close's colour) - never shown as closed early. The gates and the posts the signals use are unchanged.
- While the market is open, a 3-minute close through the candle before the period (the 2.0.5 override, the 3-minute chart's LRA_ALN_ post under
  10 minutes old; the 3-hour chart: the same 3-hour candle) colours the daily / 3-hour line's forming segment - the line agrees with the Trend row.
Tests: t_done2007 (new: the clock, the Trend row after 4 PM = what it shows at 5 PM on his ES bars, closedWith, ovInForce, ma3PinAt, the host),
the 2.0.6 suite + version checks -> 2.0.7.
Not verified - needs his IRT: the lines and the Trend row between 4 and 5 PM.
Also in 2.0.7: (14:22 CT ES 3-minute screenshot "to make it more compact , just show the ratio") the Rly / Cob boxes on the 3-minute chart show the
ratio only ("3.5x", "10.0x"; a plain box no number), as the 3-hour chart has since 1.80.0 - the column is about half as wide.
Independent review 2.0.7 (0 H, 3 M, 5 L), fixed: M1 the Trend row takes a LRA_PWF_ post only for this session's day / last 3-hour candle (its END
time), L5 then up to 3 days old (an idle weekend chart draws seldom); M2 finished = the market closed AND the candle's period over (a 3-hour candle at
its END, a day at 4 PM of its session - formDone / periodEnd); M3 Christmas and New Year's Day closed (4 PM the day before - 5 PM that day; Good
Friday / Thanksgiving not in the table: the candle stays "forming", never finished early); L4 the daily override pin only for the same day; L6 the old
LRA_PWF_ key cleared on a market change; L7 the day count 8 as alignOf. Not changed: L8 the PC clock is taken as CT (as everywhere in the plugin).

## Price Wave 2.0.8 (2026-12-16 16:23 CT "make thinner , smaller font by 25% and slightly more transparent so i can see the candles")
The Rly / Cob boxes (3-minute and 3-hour): the column narrower (wbColW: the ratio at 8 pt + 6 px, at least 22 px; was max(30 / 34, the 10 pt
text + 8)), the ratio in 8 pt bold (was 10 pt; 7.5 pt is not a size IRT takes), the fills translucent (DRAW_TRANSLUCENT, as the 3-hour LPoc band).
Tests: t_done2007 + 3 checks; t_wb / t_wpoc / t_wpoc171 / t_htf180 / t_htfbig199 and the version checks pass. (t_htl1993's stale-post check needs
the test machine up 15+ minutes - its steady clock minus 15 min.)

## Price Wave 2.0.9 (2026-12-16 16:29 - 17:05 CT) - the prior-candle colour rule; no MA lines; the Cob gate
Rassul (CT): 16:29 "im thinking of change the close above 3ma rule to close above the prior bar high .. what do you think"; 16:31 "infact lets go with
this rule , it is pure priced based and then i want you to remove the moving average lines from the price wave indciator also"; form: "Keep the last
colour" (an inside close), "Mockup first" (prior-candle-colour-mockup.html), "Re-test, then switch" (the Cob rule); 16:53 "ok".
- THE COLOUR of a closed daily / 3-hour candle: green = its 3-bar rotation up AND its close-vs-prior state up, red = down and down, grey otherwise. The state
  (Engine::csC) is latched: a close above the prior candle's high = up, below its low = down, inside keeps it. ma3State keeps its name for every caller
  (closedMa, the Trend row, the gates, alignOf, the finished-candle post); the 3-candle MA is no longer drawn (daily and 3-hour) or used.
- The 3-minute override (2.0.5) now keys on the prior candle's colour: green -> a red flip on a 3-minute close below its low, red -> a green flip above
  its high, grey -> either (the first close through) (HtfC.side 2). ES Dec 16: the 8 AM 3-hour candle grey, the 8:33 close under its low -> red -> the
  8:48 BD shows (t_ovr2005); GC Dec 15's day is already red by the new rule.
- THE COB GATE (AlignRead 1.4.0 showD, Price Wave's gateC, the Cob box, lsCobSignal 1.24.0's entry line / Mub / Mdb): the candle ends 9:30 AM - 4 PM
  CT, the 3-hour colour WITH the Cob, the daily NOT against it (grey is fine). Re-tested on ~400 sessions (3,520 Cobs, 7 markets) with these colours and
  overrides: 289 Cobs, 60% reached 1.33, +0.10R a trade (halves +0.11 / +0.08) vs all Cobs 52%, -0.04R. The 3-hour chart's own Cobs keep the daily-alone gate.
Tests: t_ma1991 / t_ma2006 (the colours = an independent candle-by-candle rebuild with the prior-candle state), t_cobd2004 / t_gate2000 (the Cob gate),
t_ovr2005 (the overrides), t_pwd1997 (no MA line), t_done2007, test_cobsignal_aln123 [4] / [5]; the version checks -> 2.0.9.
Not verified - needs his IRT: the Trend row colours and the Cob badges after the restart.
Independent review 2.0.9 (2 H, 3 M, 3 L), fixed: H1 the Cob gate judges a Cob at its PIVOT candle (the study used the confirming candle) - re-run at the
pivot time on the same ~400 sessions: 259 Cobs, 60%, +0.10R (halves +0.06 / +0.14) - kept at the pivot; H2 everything that hangs off a Cob (its Lvp, the
tests of its pullbacks, their R, its TgPoc, its delta arrows, lsCobSignal's Mub / Mdb) is judged at the Cob's own candle, so it hides with the Cob;
M1 the history file is ALN2 (an ALN1 file of 3-MA colours is not read - the history starts again); M2 the 3-hour chart's own Cob gate = the 3-hour with
it and the daily not against it (no time window there); M3 the overrides take the prior candle's side from the colours in use (sidesFrom); L1 a reader
with no post yet still applies the 9:30 - 4 PM window; L2 swcFormPin reads nothing when there is no line to pin; L3 the descriptions and comments.
lsCobSignal 1.24.0; test_cobsignal_aln122 / 123 updated; t_gateh2000 (the 3-hour chart's Cob gate with the overrides), t_align2000 (ALN2).

## Price Wave 2.1.0 / CobSignalLogic 1.20.0 / lsCobSignal 1.25.0 (2026-12-16 evening) - a Cob needs a level that still had its STOPS

### What he asked
- 18:41 CT "does it make sense that daily did not have to go below the prior day low becoause aisan low oalready took those stops"
- 18:43 "it seems like when the stops are taken , we need to check for a change of behavior wave"
- 18:58 "update the cob code also to only use levels that have stops"; "that includes the indicators and and badges"; 19:23 "also the signals at the top.."
- 19:26 "yes" to adding the current week high / low (CWH / CWL) to the Cob levels.

### What changed
- A key level counts in a Cob's sweep only if NO candle traded a tick through it from the moment it was set up to the start of the PUSH into the Cob origin (cobs::stopsLeft).
- When each level is set (cobs::keyFormT, the KeyLevelsLogic.h windows, bar END times):
  - ONH / ONL and PhrH / PhrL (PHH / PHL): at the RTH open.
  - LonHI / LonLO: at 7:30 AM. AsiaHI / AsiaLO: at 2:00 AM.
  - PFH / PFL and CWH / CWL: at the 5:00 PM session start.
  - PDH / PDL: the prior session's last RTH candle.
  - PWH / PWL: this week's first session start (Sunday 5:00 PM).
  - 3-hour S1 / S2 / R1 / R2: the end of their 3-hour pivot bar (HSnap s1t / s2t / r1t / r2t, new).
- The PUSH = the wave that ends at the origin, extended back while each earlier same-way wave started beyond it (lower highs into a low, higher lows into a high). A small 3-bar bounce inside a decline does not restart it.
- Unknown push or level time = the level keeps its stops (as before). Engine::stopsRule / cobs::Engine::stopsRule = false gives the old rule (tests, studies).
- CWH / CWL join the Cob key-level lists (Price Wave sweptBy; lsCobSignal checkWave / checkWaveHtf).
- Everything built on a Cob follows: the Cob badge and box, its Lvp, its pullback tests and R, TgPoc, the block profile / P, the Trend box Signal row (CobBoxLogic reads Price Wave's Cob flags), the Liquidity column's wave, lsCobSignal's CoB / Mub / Mdb / lines and lsZzoCombo's CoB checklist (CobCheck.h -> CobSignalLogic.h).

### Study (before the build; ~420 sessions Apr 2025 - Dec 11 2026, 7 markets, his win rule 1.33 before the origin, R net of costs)
| Rule | Cobs (all) | Inside his filter (9:30 AM - 4 PM, 3H with, daily not against) | older half | newer half |
|---|---|---|---|---|
| 2.0.9 (any swept level) | 3,520 52% -0.04R | 259 60% +0.10R | 57% +0.06R | 63% +0.14R |
| 2.1.0 (levels with stops) | 2,414 51% -0.04R | 116 66% +0.22R | 61% +0.15R | 72% +0.29R |

- Per market, inside the filter: NQ 75% (32), ES 61% (33), NG 77% (13), CL 53% (19), GC 62% (8), HG 83% (6), EU 60% (5).
- Dec 16 ES:
  - 9:21 Cob up stays: LonLO / PhrL still had their stops (the push began at 6:33).
  - 11:06 Cob drops: LonLO's stops went at 8:33 and price had reclaimed it.
- Dec 16 NQ: 9:12 stays; 8:57 and 11:06 drop.

### Tests
- tests_sweepcob/t_stops2100.cpp (new, 32 checks):
  - keyFormT for every level, including the Wednesday PD / PW.
  - stopsLeft: through / not, half a tick, at the level, before / after the push, highs, unknowns, NaN.
  - HSnap.s1t = the end of the 3-hour bar holding S1.
  - Price Wave on ES Dec 1-16 (es3m_1216day.txt): no Cob names a stale level (an independent staircase); 9:21 stays with LonLO + PHL and without PDL / PFL / PWL; 11:06 goes.
  - New Cobs are a subset of the old, naming only levels the old rule named (or CW); the same for lsCobSignal's engine.
- tests_cobsignal: test_cobsignal_htf / test_cobsignal_190 run with stopsRule = false. They check the sweep / Rev / badge mechanics and the 1.9.0 sweep-set comparison.
- Regression: the Price Wave suites listed in reg2100a / reg2100b, aln120 / 122 / 123, fib, revpb.
  - Pre-existing failures unchanged: test_cobsignal_htf "status: Rev rule + count", test_cobsignal_1120 version, test_cobsignal_lvp.
- MinGW: the same warning counts as 2.0.9, no new ones.
- Independent review (review_2100/FINDINGS.md): no high findings. Changed after it: a dead / bad candle (high or low 0 or not a number) takes no
  stops (test added); the lsCobSignal description names the stops rule. Kept as designed: London is set at 7:30 AM CT for every market because
  the key level's own window is London = candles ending after 2:00 and up to 7:30 (KeyLevelsLogic.h), also for GC / HG / 6E that open at
  7:10 / 7:20; a Cob dropped by the rule can show as a BO / BD wave with its badges instead.
- lsZzoCombo 3.7.1 / lsZzoComboMarks 3.0.7 (version bump only, Rassul 20:15 "go"): their Wave Volume Cob / Lvp tags and SR / CB badges
  come from lsCobSignal's engine (CobCheck.h reads cobs::Engine marks), so they follow the stops rule too. The old ZzoCobFinder.h finder
  the review named is not drawn since 3.0.0 (xr.on).

## Price Wave 2.2.0 - BO / BD waves get their block profile and P; the Liquidity column follows them (2026-12-16)

### Request
- Rassul 18:12 CT: "also on the ltf charts , its getting really messy again when it comes to liquidity , lets go back to pullback , target (updto 1.68) and levels liquidity. on the ltf.. do you understand . but this time we can include waves that have breakouts even if they are not completed rly, so i know where to enter and exit , and we can have poc for breakout waves also".
- Mockup ltf-liquidity-mockup v1 (CL 12/16 BD wave 8:36 - 9:06 AM). 20:15 "go", 20:24 "i already said go".

### Changes (3-minute chart only; the 3-hour chart is unchanged)
- swc::blockWaves: a BO / BD wave (w.bko - the wave holding a breakout candle, not a Rly / Cob) is a main wave like a Rly / Cob: its block profile (teal / blue boxes) and its P line.
  - The 12-profile cap is shared; the newest main waves keep theirs.
- The host posts LRA_PBX_ (the same fields as LRA_PBA_) = the newest Rly / Cob OR BO / BD wave. Only lsLiquidityColumn 1.7.0 reads it.
  - LRA_PBA_ (Limit Profile, Options Profile, Levels Read, Stop Spike, Liq zones) still carries the Rly / Cob only - nothing else on the chart changes.
- lsLiquidityColumn 1.7.0 / LiqProfile engine 1.12.0 (its own notes in LiquidityColumn.cpp): on the 3-minute chart only the pullback, target (to the 1.67 extension) and level rows; the regular rows and the 3-hour rows are off.

### Tests
- tests_sweepcob/t_pbx2200.cpp (new, mock-SDK host, CL 12/16 to 9:03 AM, fixture cl3m_1216_0903.txt): LRA_PBX_ = the BD wave down from 78.23 (a BO / BD wave, its block profile built, one of blockWaves); LRA_PBA_ = the newest Rly / Cob (another wave).
- tests_sweepcob/t_wb.cpp: the 6E 12/07 day-session profiles now include the 7:27 - 7:42 AM BO wave.
- Version literals 2.1.0 -> 2.2.0 in the test files; the Price Wave suites; MinGW: the same warning counts as 2.1.0.
- Independent review (review_2200/FINDINGS.md), fixed before delivery:
  - H1 / M3: LRA_PBX_ keeps the newest Rly / Cob while its pullback still runs (the Liquidity column's LPoc / TgPoc history stays on it, so its TLpoc / TgPoc badges are decided; a BD inside a Rly's pullback does not take the column away from his buy zone). A newer BO / BD wave only after that pullback is over. Test: t_pbx2200 CL 1:03 PM (fixture cl3m_1216_1303.txt).
  - M1: the BO / BD waves take only the block-profile slots the Rlys / Cobs leave free (as the 3-hour big waves). Test: t_wb cap 3 / cap 5.
  - Open for Rassul: once price runs past a Rly's extreme and a newer BO wave forms, the column follows the BO wave, so that Rly's TgPoc badge is no longer decided.

## Price Wave 2.3.0 / Liquidity column 1.10.0 (LiqProfile 1.15.0) - a Tor may wick past the origin, not close past it (2026-12-17)
- Rassul 05:41 CT "I want to modify the origin pullback so that it can have a low below the origin but has to close above it", 06:04 "so a low is allowed but not a close", "go" (on my recommendation to keep the rest of the Rly / Cob alive until a close past the origin too).
- Tor (markToi): the pivot may trade past the origin (bullish: its low under the origin candle's low); no candle from the Rly / Cob's extreme to the pivot may CLOSE past it. Was 1.59.0 - 2.2.0: the pivot not past the origin.
- The pullback limit (pullEnd, 1.91.0): the pullback that touches or trades through the origin with no close past it keeps its test and the look ends at the NEXT pullback wave (was: that wave and every later one got no test). A close past the origin still ends the look at that wave, no test. That wave is not stopped by "more distance than the Rly" (it is the Rly's size or more by definition; 1.48.0 "the 0.70 distance and the 0.6 ratio do not apply" to a Tor) - its volume rule stays. Without this, about a third of these Tors would be dropped (7 markets, last ~20 sessions: 23 with the distance rule vs 32 without).
- The TgPoc look ends at a CLOSE past the origin (was: trading through it). The R look already ended at a close.
- Liquidity column 1.10.0 (LiqProfileLogic.h 1.15.0): the pullback rows' window (windowEnd) and the target rows (buildTargets) end at a CLOSE past the origin (was: a candle trading through it); past the extreme as before. The nightly's liquidity scoring still uses the old trade-through end - to align.
- Real data (7 markets, last ~9,000 3-minute candles each): Tors 215 -> 255 (32 past the origin, 8 that touched it; none lost). Example (mockup tor-past-origin-mockup.html): HG Wed 11/18, the 5:42 AM up Rly (origin low 5.6535), the 8:06 AM pullback low 5.6520 closed 5.6575 - Tor, the R on 8:09 AM.
- A bad print can now make a Tor (ES / NQ Dec 9 9:42 AM: a 130-point spike in the research bars) - IRT's own candles decide on the chart.
- Tests: t_lim191 40 (origin touched / taken out by a wick keeps the test, a close ends the look, NQ Dec 11 6:48 AM now a Tor); t_pof 22 (its Toi check follows parW and the BO waves - it had failed since 2.2.0, not in the regular list); t_done2007 (setVersion 2.3.0); version literals 2.2.0 -> 2.3.0 in 14 tests; the Price Wave suites. Liquidity: t_lqp 152 (a wick keeps the window / targets, a close freezes them; test candles now have a close), t_tgpoc 17, t_lqc, t_lqc_rows, t_lqn, t_lvq, t_lqlayers, t_lqc_host, t_lqhtf, t_lqp_host, t_lcslot, t_lqp_review, t_review140. No separate review agent (Rassul 06:12 "we need to be able prodce code faster"): diff self-checked.

## Price Wave 2.3.1 - Tpoc / TLpoc on BO / BD waves; a BO after a close back (2026-12-17)
- Rassul 07:10 CT "you can have tpoc tlpoc for breakout waves , which means your can also have reversals" (his ES 6:39 / 6:57 AM pullbacks at P 7120.00), 07:12 "go , and isn't this a breakout" (ES 12:27 AM), 07:31 "Yes, include it" (the BO reset) and "since it is more, we will leave it" (the bigger-wave stop stays on printed ratios).
- markTpoc / markTLpoc run on BO / BD waves too (parW); the 2nd (BO) pass's Tpoc / TLpoc come back into the view with their R (after a Tpoc: a green candle, low under the pivot candle's high, close over P; after a TLpoc: a close back past the LPoc; 3-minute: + Range Read's R). The host fills a BO / BD wave's P (pocFill on parW). Badges gated like the other BO tests (that BO in sync).
- His 6:39 / 6:57 AM pullbacks still get no test: each prints -1.0 against the BO wave's 0.8, so the pullback look stops (his rule kept, 07:31). The Tpoc rule alone passes the 6:39 one (t_bo231).
- brkSignals: an earlier close through the swing blocks a BO only while price has stayed through it; a close back at / under the high (at / over a low) resets it. ES Dec 17: the 12:15 AM candle closed 1 tick over 7,077.75 (range not bigger), 12:21 / 12:24 closed back under, so 12:27 AM (close 7,080.50, 12.5 points, Thrust 4.9) is now a BO. Still one BO per swing.
- The BO reset adds signals: t_brk2003 fixtures ES 209 -> 219, 6E 475 -> 493 (its reference now resets on a close back).
- Tests: t_bo231 13 (new, es3m_1217.txt from the IRT store: the 12:27 AM BO, one per swing, a BO wave's Tpoc + R with a set P, no Tpoc without P, the 6:39 AM pullback stays untested); version literals 2.3.0 -> 2.3.1; the Price Wave suites; MinGW at baseline.

## Price Wave 2.3.2 / AlignRead 1.5.0 (2026-12-17 09:45 CT) - Rly and BO need only the 3-hour
Rassul 09:31 "right now breakouts and rly s need alignment with the dly and the 3hr, lets limit this just to the 3 hr .. do you understand"; 09:32 "yes go. for example i want to look for a short after DH took out stops above LH, but i cant see bo or rly or liquidity etc."
- aln::show (and Reader::show): a signal shows when the 3-hour 3-MA colour at its candle points its way. Grey or unknown 3-hour = hidden. The daily is no longer asked; up to 2.3.1 it was "daily AND 3-hour".
- What follows this rule:
  - Rly and BO / BD on the 3-minute chart;
  - the pullback tests (Tst / Tbo / Tor / Tpoc / TLpoc) and R of a Rly / BO;
  - the Signal chip and the Rly box;
  - the 3-hour pane's reader.
- The Cob gate (showD) is unchanged: the 3-hour with the Cob, the daily not against it, 9:30 AM - 4 PM CT. lsCobSignal uses only showD, so it rebuilds with no change in behaviour.
- Note for his CL example at 9:32: the Trend row showed CL daily and 3-hour both green. Bearish Rly / BD therefore show only once the 3-hour turns red: a red 3-hour candle, or the override, where the 3-hour candle before closed above its 3-MA and a 3-minute close went below its low.
- Tests:
  - t_align2000 59: mixed = the 3-hour decides; a grey daily does not matter; a grey 3-hour hides.
  - t_cobd2004 71: D green / 3H red gives the bearish 3H signals, no Cob; the Reader with D grey / 3H red likewise.
  - t_gate2000 30: no bearish Rly / Cob in the current 3-hour candle while both charts are green.
  - t_ovr2005 24.
  - test_cobsignal_aln120 19: D green / 3H red = the bearish one; a grey daily with 3H green = the bullish one.
  - Version literals 2.3.1 -> 2.3.2 (15 suites).
  - Passing: t_done2007, t_bo231, t_gateh2000, t_brk2003, t_ma2006, t_ma1991, t_stops2100, t_kl1995, t_htfbig199, t_pwd1997, t_tlpoc_htf1992, t_pbx2200, t_dt1994.
- Review agent skipped (speed request, a one-line rule change).

## Price Wave 2.4.0 (2026-12-17 11:05 CT) - the Dec 14 Cob plus an unswept level; no rotation gate on Cobs
Rassul 10:46 "what were the cob rules as of 3 days ago"; 10:49 "we are going to go back to the prior definition but require it to sweep a previously unswept level.. do you understand ?"; 10:51 "lets use this cob definition".
- A Cob is the Dec 14 definition (1.95 - 1.99):
  - a 3-bar ZigZag wave, 1.8x or more of the last 20 same-way waves (5+);
  - the origin swept S1 / S2 / R1 / R2 or a session key level, and the pivot came back through it;
  - the origin is at the 50-candle extreme;
  - 3+ candles with 3 in a row of its colour, clear of the origin candle;
  - it beats the prior same-way wave on distance and volume.
- Plus the 2.1.0 stops rule: the swept level still had its stops. CWH / CWL are kept as levels (his 12-16 19:26 "yes"; my stated default at 10:49).
- No rotation gate on a Cob or on what hangs off it: its Lvp, the tests of its pullbacks, its R and the delta arrow after them, the Cob box and the Signal chip. v.gateC = always true on the 3-minute chart, the 3-hour chart and the pane; cobBoxPublish no longer drops a Cob on showD. 2.0.4 - 2.3.2 used showD: in 2.3.2, the 3-hour with it, the daily not against, 9:30 AM - 4 PM.
- lsCobSignal is unchanged: it still uses AlignRead's showD (my stated default at 10:49).
- The 3-hour chart's own Rly / BO gate is now its 3-hour colour alone, so 2.3.2's "just the 3 hr" reaches the 3-hour chart too. Its lambda had kept "daily AND 3-hour".
- Measured (my 10:47 table, 9:30 - 4, ~400 sessions, levels with stops, no gate): 1,061 Cobs, 54%, 0.00R, against 116 Cobs, 66%, +0.22R with the 2.3.2 gate. He knows and chose this definition; he is the filter.
- Today (Dec 17 RTH, ES / NQ / CL / GC / 6E) under this definition: NQ short 9:39 AM at PWH (origin taken 10:12) and 6E long 9:15 AM at PhrL (1.33 at 10:21). Both had been hidden by the 2.3.2 gate.
- Tests:
  - t_gate2000 30: the box lists every Cob with both charts green and with them mixed; the Signal chip is a Cob (any way) or a Rly with the 3-hour.
  - Version literals 2.3.2 -> 2.4.0.
  - Passing: t_cobd2004, t_gateh2000, t_ovr2005, t_done2007, t_bo231, t_dt1994, t_stops2100, t_ma2006, t_pwd1997, t_htfbig199, t_tlpoc_htf1992, t_brk2003, t_kl1995, t_ma1991, t_pbx2200, t_align2000.
  - MinGW at baseline (SweepCob 8, PriceWaveHTF 10).
- Review agent skipped (speed request; the change switches gates off).

## Price Wave 2.4.0 + BarStopRun 1.3.0 (2026-12-17 11:25 CT) - stop runs on RTH extremes, the SR badge first, no gate on stop runs
Rassul 11:09 (6E, circled the 8:48 AM LOD, the HOD / LOD box "Stops run (RTH) PhrL" and the 99+ volume candle) "its there .. look"; 11:10 "yeah , fix it , i need to see stop runs badge !"; 11:11 "if ther eare multiple badges, show the SR stop run badge first"; 11:21 "what is the definition for stop run right now ?" (answered with the rules below).
- BarStopRun 1.3.0 RTH_RUNS: in RTH, a candle that makes a new RTH low / high (1+ tick past every earlier price since the RTH open) is a run too, when it passes a key level on its side whose stops were still there.
  - "Still there" means no candle traded past the level after it existed and before this push started. The push start is the highest high (lowest low) since the last candle that went past E's extreme.
  - The close back may also be across the RTH's earlier extreme that already lay past the level (the low it ran).
  - A new SESSION extreme keeps 1.2.0's path unchanged.
  - Decided badges are never removed; the host keeps the latest per Price Wave wave.
- 6E Dec 17: the 8:48 AM LOD (1.07240) was not a session low (London / Asia lower), so 1.2.0 gave no badge. Now "SR PhrL" (8:48, BV 99+) with "c" on 8:51, which closed back over the 8:15 low 1.07275. 8:15 itself ran PhrL first but BV 2 (turned away).
- Price Wave host (SweepCob.cpp, the 3-minute chart): the stop-run badges are laid out FIRST, before zigLayout, on their candle (+4 px under the low / over the high), and kept free in v.keep, so the Rly / Cob / test / delta badges go beyond them. They are drawn last, on top. Stop runs no longer pass the rotation gate (2.0.0 - 2.3.2: v.gate).
- Tests:
  - t_bsr240 9 (new, fixture eu3m_1217.txt: 6E to 10:45 AM): SR PHL @ 8:48 + c @ 8:51; 8:15 turned away BV 2; no repaint bar by bar; a level run before the push started = no badge; no earlier run = SR.
  - t_bsr198 47 (no repaint over 300 random sessions).
  - t_bsr_host198 12 (copper Dec 14's 5 marks unchanged; red D / 3H: the bullish stop runs still drawn).
  - Passing: t_done2007, t_dt1994, t_gate2000, t_bo231, t_stops2100, t_pbx2200.
  - MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10).
- Not verified on IRT: the badge-first placement on his chart (send a screenshot).
- (11:35, BarStopRun 1.3.0 continued) Rassul 11:28 "so right now its BV50+ or BVMax 99+ , lets add increasing volume with a ratio of 2x or more" and, asked, "use VolTh value >=2 and bigger than the prior bar" / "volth ratio".
  - The SR candle's volume test is now: BV 50+ OR BVMax 99+ OR (VolTH 2.0x+ AND more volume than the candle before).
  - VolTH = volume / the average volume of the 14 live candles before it, as the Volume pane's VolTH (VolRangeLogic thStat).
  - The turned-away reason names the best VolTH ("VolTH 1.98x < 2.0x or not up"); the status line reads "BV 50 or BVMax 99 or VolTH 2.0x up".
  - calls(..., thRule = true): t_bsr198 keeps testing the 1.2.0 volume rule with thRule false.
  - 6E Dec 17 now also: SR PDH at 7:00 AM (BV 15 but VolTH 2.09x, 1,160 vs 1,133) + c 7:03. The 8:15 AM PhrL run stays turned away (VolTH 1.98x).
  - Tests: t_bsr240 13 (+ the 7:00 AM PDH; the VolTH rule alone: 2.5x and up = SR, less than the candle before = none, 1.9x = none); t_bsr198 47; t_bsr_host198 12.
- (11:40) Rassul 11:35 on GC "this is a bar that breaks but is a stop run , do you see the volth ratio .. do you see how it reversed and went up". The 9:03 AM break candle: 888 lots, VolTH 2.35x, labelled BD. The 9:09 LOD was the new RTH low (under 8:05's 3680.2), and 9:12 closed back over LonLO 3689.4. For an RTH run:
  - the SR candle may be the break candle before the extreme. The 20-candle-extreme test applies only to session runs, since E is the new RTH extreme;
  - the close back may come up to 2 candles after the extreme E;
  - "across the earlier RTH extreme" now also needs E to have run it.
  - Result: GC Dec 17 = SR LonLO on 9:03 + c on 9:09, and SR AsiaHI 6:24 (as before). 6E unchanged.
  - The ES Dec 14 fixture gains SRc 8:45 PhrH (a new RTH high past the pre-open hour's high).
  - Tests: t_bsr240 15 (+ GC, fixture gc3m_1217.txt); t_bsr198 47 (ES expectation + 8:45); t_bsr_host198 12; MinGW SweepCobZig 10 (baseline).
- (12:20) SR badge placement: under the lowest low (over the highest high) of the candles under the badge, so no candle is covered. Found in the GC mockup, where the 9:03 SR box covered 9:06 / 9:09.

## Price Wave 2.4.0 (cont., 2026-12-17 12:40 CT) - the Cob push = the SR push; "bigger" = distance only; the climax-run SR
Rassul 12:12 on GC's 1.9 wave (9:09 -> 9:21) "why isnt' it a cob also"; 12:13 "1. it went lower right ?"; 12:14 "yes, and since change the second rule so it works because the wave is bigger .. so the wave is required to be bigger"; 12:19 / 12:27 CL "do you see the sr in cl ?" (the 10:42 HOD on two 99+ candles); 12:35 "ok".
- sweptBy's stops rule: the push into the origin = from the highest high (a Cob from a low; mirror) since the last candle that went past the origin's extreme. This is the same push as BarStopRun 1.3.0's RTH runs, so a level an earlier leg of the same decline swept still counts. 2.1.0 - 2.3.2 used the waves' staircase, which restarted at GC's 8:51 high (2 ticks over 8:21's).
- beatsPrior = more DISTANCE than the previous same-way wave. 1.64.0 - 2.3.2 also needed more volume; GC 9:09's wave had 2,067 lots vs 2,098.
- GC Dec 17: 9:09 -> 9:21 is now a Cob (LonLO, 1.85x). Today's RTH Cobs: NQ 9:39 (PWH, lost), 6E 9:15 (PhrL, 1.33 hit), GC 9:21 (LonLO, open at 10:45).
- BarStopRun 1.3.0 CLIMAX_RUNS (RTH only): a new session / RTH extreme with no key level whose stops were still there gets "SR HOD" / "SR LOD" when:
  - the earlier extreme it ran is 5+ candles old (CLIMAX_POOL);
  - the SR candle (E or the 2 before) has BVMax 99+ OR the VolTH rule (not BV 50+ alone);
  - a candle closes back past the SR candle's OPEN within 2 candles after the extreme;
  - the c rule is as before.
- CL Dec 17: SR HOD on 10:39 (1,472 lots, BVMax 99+, VolTH 2.22x; it ran the 10:15 - 10:18 double top 80.92) + c on 10:45 (closed 81.16 under 10:39's open 81.21). No overnight climax badges (RTH only).
- Copper Dec 14 gains SRc LOD 9:57: the deeper run he turned down on 12-14 now shows as a climax run, per today's request.
- calls(..., climax = true): t_bsr198 keeps the 1.2.0 rules (thRule and climax off).
- Tests:
  - t_bsr240 18 (+ CL: SR HOD 10:39 + c 10:45, none with climax off, none without the close back; the synthetic PHL case now a climax LOD);
  - t_bsr_host198 12 (copper: 6 badges incl. SRc LOD 9:57; the RS row = LOD);
  - t_bsr198 47;
  - t_swc 49 (a Cob beats the prior wave on distance);
  - t_stops2100 34 (the independent push check = the new push);
  - Passing: t_cobd2004, t_kl1995, t_done2007, t_bo231, t_gate2000, t_dt1994, t_ma2006, t_pwd1997, t_htfbig199, t_tlpoc_htf1992, t_brk2003, t_pbx2200, t_ovr2005.
  - MinGW at baseline (SweepCob 8, SweepCobZig 10).

## Price Wave 2.4.1 / BarStopRun 1.4.0 - the climax spike SR candle (2026-12-17)
Rassul 13:19 (CL screenshot) "look at this volume spike at a multi bar low"; 13:38 "first explain why it would get a SR"; 13:52 "go".
- A climax run (RTH, no key level): when no candle that went past the earlier extreme has the volume, the SR candle may be the volume spike up to 2 candles before E that pushed into the earlier extreme without passing it.
  - The spike must point into the run: a red candle for a low, green for a high.
  - Volume test as before: BVMax 99+ or VolTH 2.0x+ and more than the candle before.
  - A candle past the extreme with the volume still wins over a spike.
- For a spike SR candle only:
  - the confirming candle is E or after;
  - the close back counts from E on, past the spike's open OR back across the earlier extreme E ran.
  - Every other run is unchanged.
- CL Dec 17: SR LOD on 9:21 (red, BVMax 99, VolTH 1.82x, low 80.27 = 3 ticks over the 8:03 RTH low 80.24) + c on 9:24 (ran to 80.18, green, closed 80.30 back over 80.24). 80.18 held; CL rallied to 81.23 by 10:36.
- Dec 1-17, ES / NQ / GC / CL / 6E, climax runs only:
  - 5 new SR badges: NQ 12-9 3:00 PM, GC 12-8 7:36 AM, GC 12-17 9:03 AM (a LonLO run on his chart), CL 12-7 9:09 AM, CL 12-17 9:21 AM;
  - no existing badge changed (67 -> 77 marks incl. c).
- Tests:
  - t_bsr240 21: CL now "SR LOD 9:21 c 9:24 SR HOD 10:39 c 10:45"; a green candle is no spike; no close back = no badge; a run candle with the volume beats the spike;
  - t_bsr198 47, t_bsr_host198 12, t_done2007 31, t_ma2006 16;
  - version literals 2.4.0 -> 2.4.1 in 15 tests (only the number changed);
  - MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10).
  - No separate review (small change).

## Price Wave 2.4.2 / lsHodLod 2.68.0 / SrBoard 1.0.0 - white SR badges, kept clear (2026-12-17)
Rassul 15:10 "we need a distinct color for sr badges , what do you suggest"; sr-badge-colour-mockup.html option A; 15:13 "yes , lets do this and you need to make sure it is visible because other badges are being displayed on it" (6E screenshot: lsHodLod's LOD pill sat on the SR PHL badge at 8:48).
- SR / SRc / c badges: white fill, green text under a low (sell stops run), red text over a high (buy stops run). Placement unchanged (first, on the candle).
- Price Wave posts the SR badges' rectangles on the banner board (LRA_SRX_<sym, bar size, chart>; SrBoard.h: "ms|l,t,r,b|...", at most 16, 60 s fresh); re-set on change or every 10 s, cleared when none.
- lsHodLod 2.68.0 reads them into the boxes its Stops / Swept chips and its HOD / LOD pills keep off, so the LOD pill steps under (or beside) the SR badge.
  - One redraw of lag when the chart scrolls (as the Cob box / RS box rectangles).
- gex-build.bat: SrBoard.h added to the HodLod, SweepCob, SweepCobZig, PriceWaveHTF, PriceWaveDaily, PriceWaveHTFPane and WaveVolumeHTF lines.
- Tests:
  - t_srb 15 (encode / decode, stale, malformed, at most 16, the host's white fill and post);
  - t_hl2680 6 (the LOD pill clears the SR rectangle; the host reads LRA_SRX_);
  - t_hl2650 38, t_hl2670 18 (versions), t_bsr_host198 12, t_done2007 31;
  - version literals 2.4.1 -> 2.4.2 in 15 tests;
  - t_hl240 has 1 fail (header versions, line 134), the same before this change;
  - MinGW at baseline: SweepCob 8, SweepCobZig 10, PriceWaveHTF 10, HodLod 1.
  - No separate review (small change).

## Price Wave 2.5.0 / BarStopRun 1.5.0 - the stop run at every Cob origin (2026-12-17)
Rassul 15:13 "also make sure you look for the stoprun no matter the level around the origin of the cobs , do you understand !"; 15:32 "Yes" (cob-origin-sr-mockup.html).
- Every Cob of the session (Engine W, cob): its origin is checked for a stop run on the level the Cob swept that is nearest the origin's extreme (Engine::nearestSwept: S1 / S2 / R1 / R2 from the 3-hour snapshot, key levels from the session's own). This is checked whether or not the origin is a session / RTH extreme, and whether or not the level is on the SR level list (bsr::cobRuns).
- The SR candle is the origin or one of the 2 before it:
  - past the level, with the SR volume (BV 50+, BVMax 99+ or VolTH 2.0x and more than the candle before), the biggest BVMax;
  - else the 1.4.0 spike: a volume candle into the level, before the origin, that stopped short of it.
- The confirming candle works as for every SR (SRc when the SR candle confirms itself; for a spike, the origin or after).
- A close back across the level must come within 2 candles of the SR candle or the origin.
- An origin with a stop-run badge of its side already (the origin +- 2 candles) is left alone.
- The badges join Price Wave's own (bsrM): same drawing, latest per wave, the RS box's SR row; the status line LRA_BSR_ adds "cob origins N".
- Dec 1-17, ES / NQ / GC / CL / 6E, 52 Cobs:
  - 10 already had an SR at the origin;
  - 4 new: ES 12-8 8:33 PHL (the RTH open candle), NQ 12-3 4:03 AM S1, GC 12-2 7:45 AM R1, 6E 12-7 5:48 AM R2;
  - 38 without: 28 no volume, 6 no confirming candle, 4 no close back.
- Copper Dec 14 (t_bsr_host198) gains SRc LonLO 8:33.
- Tests:
  - t_cobsr250 12 (the rule both sides, the spike, no volume / no close back / not past / already badged; GC Dec 17: nearestSwept = LonLO 3689.4 at the 9:09 origin, no second badge next to SR LonLO 9:03);
  - t_bsr_host198 12 (7 badges);
  - t_bsr240 21, t_bsr198 47, t_srb 15, t_done2007 31;
  - version literals 2.4.2 -> 2.5.0 in 17 tests;
  - MinGW at baseline.
  - No separate review (small change).

## Price Wave 2.6.0 - a Cob needs a stop run on the wave before it (2026-12-17)
Rassul 16:44 "when i say cob had a stop run , i mean that the downwave prior to the buillish cob had a stop run and vice versa", "basically its a sequence - stop run on the down wave, followed by a cob on the upwave"; 16:48 "a stop run is required for a cob .. make the update"; 16:56 "there should also be a rule that the cob should close above the stoprun high volume bar, trapping the high volume".
- Engine::srBefore (intraday charts; srRule, default on, kept across reset):
  - a Cob up needs a low stop run (SR / SRc) on the down wave before it: a BarStopRun calls() badge on a candle after that wave's start pivot, up to 2 candles after the origin, or the stop run at the Cob's origin (cobRuns, 2.5.0);
  - and a candle of the Cob wave (after the origin, up to its pivot) closing above that SR candle's high - the volume is trapped;
  - a Cob down is the mirror.
- The 3-hour / daily rules are unchanged. A Cob turned away is counted (status COB_NO_SR). lsCobSignal is unchanged.
- SweepCobLogic.h includes BarStopRun.h. The levels are the session's own (Engine L); the badge uses the key levels file.
- Dec 1-17, ES / NQ / GC / CL / 6E (replay of the stored bars):
  - 52 Cobs before -> 14 now: 6 reached 1.33 first, 6 lost the origin, 2 open (was 17 / 22 / 13);
  - today: GC 9:21 LonLO and 6E 9:15 PHL stay (both won).
  - The trap rule removed none of the 14 on these days.
- Tests:
  - t_cobsr260 7 (GC / 6E Dec 17 Cobs stay; a quiet sweep: no Cob with the rule; an untrapped SR candle: no Cob; 3-hour: off);
  - t_swc 49, t_stops2100 34, t_cobd2004 71, t_align2000 59 now run their Cob mechanics with srRule = false;
  - the regression set passes (t_gate2000, t_kl1995, t_dt1994, t_bsr*, t_srb, t_htl1993, t_rev185, t_lim191, t_htf180 and more);
  - version literals 2.5.0 -> 2.6.0;
  - MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10; BlockProfile / LiqProfile / LiquidityColumn / MoneyFlow / Momentum unchanged).
  - No separate review (small change).

## Price Wave 2.6.1 - the stop runs of every session on the chart (2026-12-17)
Rassul 18:14-18:19 (ES 3:03 PM high, CL 10:39 AM high and 9:21 AM low, ES Dec 14 3:03 PM low) "its a high right ?", "fix it", "here is another example", "another example".
- The bug: the SR badges were worked out for the current session only. The previous session's were kept only when IRT was open at the 5 PM roll, so:
  - IRT reopened in the evening lost the day's badges;
  - older days never had any, though a Cob (2.6.0) needs one.
- The fix:
  - every earlier session on the chart is worked out once (up to 40 per pass) from its own candles and its own key levels (the engine's, since the levels file has rolled), with its Cob origins, and kept (bsrPast, by the session's 5 PM start);
  - a session this run saw live keeps the badges it had at the roll (keys-file levels);
  - all of them are drawn where they are on screen;
  - the status line LRA_BSR_ shows "earlier sessions N".
- Replay (store bars, engine levels):
  - ES Dec 17: SRc HOD 3:03 PM (7276.75 over the 3:00 high 7270, 41,763 lots, closed 7266);
  - CL Dec 17: SR LOD 9:21 + c 9:24, SR HOD 10:39 + c 10:45;
  - ES Dec 14: SRc PDL 3:03 PM (low 7038.75, 27,509 lots).
- Tests:
  - t_bsr_host198 13 (+ a fresh start in the new session: the old session's SR PDL / AsiaLO, SRc ONL / LonLO / LOD worked out and drawn);
  - t_done2007, t_srb, t_gate2000, t_gateh2000, t_cbxal1997, t_dt1994, t_htl1993, t_ovr2005, t_cobsr260, t_kl1995, t_ma2006, t_pwd1997 pass;
  - version literals 2.6.0 -> 2.6.1;
  - MinGW at baseline.
  - No separate review (small change).

## Price Wave 2.6.2 - a BO / BD inside a drawn Rly: the Rly only (2026-12-17)
Rassul 19:36 (NQ Dec 15 7:12 AM, BO 2.0x over Rly AsiaHI) "when there is a bo and a rly , only show Rly".
- zigLayout: the Rly badges drawn are noted (origin bar, pivot bar, direction). A BO / BD badge on a candle inside a drawn Rly wave of its direction (after the origin, up to the pivot) is not drawn.
- When the Rly badge is not drawn (gated / no room), the BO / BD shows as before. A Cob keeps its BO / BD as before.
- Tests:
  - t_brk2003 32: EU 9 Rly drawn with 6 BO / BD signals inside them, ES 6 with 4; 0 BO / BD badges drawn inside them;
  - t_bo231, t_done2007, t_gate2000, t_dt1994, t_pbx2200, t_bsr_host198, t_srb pass;
  - t_htl1993 passes run alone (its 15-minute stale-post check is timing-sensitive when run 3 at a time);
  - version literals 2.6.1 -> 2.6.2;
  - MinGW at baseline.
  - No separate review (small change).

## Price Wave 2.6.3 - "SR 99+" on the badge; a Cob's stop run at its origin or up to 2 candles before (2026-12-17)
Rassul 19:21 CT "add the BV max value after SR , show mockup" (sr-bvmax-mockup.html); 18:07-18:08 "the idea is that there is high volume at the origin or 2 bars before it that gets trapped", "we cap it to upto 2 bars prior"; 20:38 "ad the bv max , SR cap - upto 2 bars"
- SR badge line 1 = "SR 99+" / "SRc 21": the SR candle's BVMax as the Volume pane counts it (swc::bvMaxAt = bsr::bvStats; capped "99+"). Line 2 (the level) and the "c" mark unchanged.
  - The wider badge on the last 2 candles slides left (its right edge before the last candle) and stays over its candle; it was dropped before.
- Engine::srBefore: the SR candle must be the Cob's origin candle or one of the 2 candles before it (was: anywhere on the down wave after its start pivot); up to 2 after the origin as before; the trap rule unchanged.
  - Dec 1-17 (ES / NQ / GC / CL / 6E replay): 14 Cobs -> 13.
    - Gone: CL 12/3 11:00 down PHH (SR 10:06) and 6E 12/7 9:08 up PHL (SR LOD 8:53) - both had reached 1.33.
    - New: ES 12/2 8:42 up PHL (SR PHL 8:36 = 2 candles before; it was the down wave's own start candle, so 2.6.2 did not count it) - neither 1.33 nor the origin by the close.
- SrBoard 1.1.0: 64 rectangles (was 16), posted newest first. With every session's SR badges on the chart (2.6.1) the newest were past the 16 and lsHodLod's pills sat on them (CL 12/17 HOD pill on the SR badge). lsHodLod rebuilds with it (code and version unchanged, 2.68.0).
- Tests:
  - t_bsr_host198 16 (texts "SR 55;SR 99+;SRc 99+;SRc 99+;SRc 21;", bvMaxAt = bvStats on every candle);
  - t_cobsr260 9 (+ ES 12/2 cap Cob, 6E 12/7 no Cob; fixtures es3m_1202.txt, eu3m_1207.txt);
  - t_srb 16 (64, newest first);
  - tests_hodlod/t_hl2680 7 (40 badges carried);
  - the regression set passes; version literals 2.6.2 -> 2.6.3; MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10).
  - t_ovr2005 24: its 8:48 AM BD check now expects the Rly only (2.6.2 hides a BD inside a drawn Rly; that test was not in the 2.6.2 run).
  - No separate review (small change).

## Price Wave 2.7.0 - overnight Cobs (2026-12-17)
Rassul 21:05 CT HG screenshot (the 6.0 down wave from the 7:48 PM high, SR PFH on its top candle) "why isn't this a cob"; 21:09 "yes" (to: count PDH / PFH / PWH and the rest overnight, replay Dec 1-17 first)
- Before: a Cob's swept level was a session key level only when its origin and finish were in RTH; overnight only the 3-hour S1 / S2 / R1 / R2 counted (HG 7:48 PM: R2 5.5165 not reached, R1 not set -> no Cob). The stop-run check (srBefore) read the same RTH levels, so overnight it found none either.
- Now (Engine::onCob, default on; intraday charts only - the 3-hour / daily rules unchanged):
  - an overnight origin counts the key levels known at that candle = KeyLevelsLogic computed at that bar (the levels file's own overnight set): PDH / PDL, PFH / PFL, PWH / PWL, CWH / CWL; AsiaHI / AsiaLO from 2:00 AM; LonHI / LonLO from 7:30 AM; no ONH / ONL / PHH / PHL before the open;
  - Engine::lvAt(p): RTH = the session's levels (L) as before; overnight = LN, cached per session and phase (before 2:00 AM / to 7:30 AM / after);
  - the stops rule (stopsLeft), the stop-run rule (srBefore, now with the overnight levels) and the trap rule apply as in RTH.
- Dec 1-17 replay (ES / NQ / GC / CL / 6E / HG): RTH Cobs unchanged; 7 new overnight Cobs, 4 reached 1.33 first, 2 lost the origin, 1 open:
  - ES 12/14 2:06 AM dn PDH/PFH/AsiaHI won; GC 12/3 12:48 AM dn R1/PDH/PFH won; HG 12/4 2:03 AM up AsiaLO won; 6E 12/17 7:18 AM dn PDH won;
  - CL 12/7 1:15 AM dn PFH lost; 6E 12/3 2:27 AM up AsiaLO lost;
  - HG 12/17 7:48 PM dn PDH/PFH open (tonight);
  - NQ 12/3 4:03 AM (S1) and HG 12/9 7:09 PM (S1) were Cobs already; they now also name PDL / PFL / AsiaLO / CWL.
- Display: the Cob badge keeps its gates (the daily rotation), as for the day's Cobs.
- Tests:
  - t_cobon270 12 (new; fixtures hg3m_1217eve.txt, es3m_1214on.txt): HG 7:48 PM Cob on / off, ES 2:06 AM Cob on / off, AsiaHI from 2:00 AM, LonHI from 7:30 AM, no ONH before the open, 3-hour off;
  - the regression set; version literals 2.6.3 -> 2.7.0; MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10).
  - No separate review (small change).

## Price Wave 2.7.1 - the SR candles for the Volume pane (2026-12-17)
Rassul 22:02 CT "color the stop run bars too" -> "SR badge bars in Volume pane" (lsVolRead 1.29.0, NOTES-VR1290.md)
- Every SR / SRc candle Price Wave draws (all sessions on the chart, not only the visible ones) goes on the banner board: LRA_SRT_ "<steady ms>|<local seconds>,<side -1 low / +1 high>;..." newest first, at most 300, re-set on change or every 10 s, cleared when the chart's symbol / bar size changes.
- lsVolRead colours those candles' volume bars (the candle's colour, the BVMax on it).
- Tests: t_bsr_host198 17 (+ LRA_SRT_: the 5 SR / SRc candles); version literals 2.7.0 -> 2.7.1; the regression set; MinGW at baseline.

## Price Wave 2.7.2 - the Rly's break badge reads BO / BD (2026-12-18)
Rassul 06:28 CT ES screenshot (a red "B 1.5 / 0.7" badge and a "BD 1.5x" badge circled) "b dn BD should both be BD"
- The Rly's break-candle badge (breakPick, 1.20.0 / 1.33.0; was "B") now reads "BD" on a down break and "BO" on an up break, as the breakout badge; its Thrust and VolTH lines are unchanged.
- Prim::brk marks it (tests tell it apart from the breakout badge).
- Tests: t_brk2003 (+ the break badges read BO / BD; its BO / BD counts leave the break badges out), t_swc (B -> brk), t_ovr2005 (BD count leaves them out); version literals 2.7.1 -> 2.7.2; MinGW at baseline. No separate review (label change).

## Price Wave 2.7.3 - the price under the mouse for the session pane (2026-12-18)
Rassul 06:40 CT "when i have the crosshairs on irt witht he chart highlihter on the 3 min chart i can see the horizontal line showiing me the price but i dont see the horizontal line showing me the price on the session chart , so there is a sync issues withe the y axis" (lsSessionCandles 1.3.3)
- The price-chart builds (lsSweepCobZig 3-minute, lsPriceWaveHTF 3-hour, lsPriceWaveDaily) take TRACK_MOUSE: the price under the mouse goes on the banner board LRA_XHP_<market> = "<steady ms>|<price>" (on a 2-tick or 50 ms change, the same price at most every 0.5 s). The event is never used up (RTX_FAIL): IRT's own scroll / zoom / crosshair / highlighter are unchanged.
- Tests: t_bsr_host198 21 (+ the post, the throttle, a click posts nothing); version literals 2.7.2 -> 2.7.3; the regression set; MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10, PriceWaveDaily 9).

## 2.7.4 (2026-12-18) - the RS box: SR and Signal on one row; 3-hour key levels only where swept
- Rassul 08:13 CT (RS box picture: GC "SR ONL 7:39 AM" over "Cob ONL 7:48 AM") "combine SR and Signal to one line , which will mention SR or the Cob depending on what came later.. the idea is that there is a SR first followed by a Cob".
  CobBoxLogic 1.16.0: one row, headed "Signal". It shows the Cob when one came at or after the SR on the same side (RsChip::sigKind 2), otherwise the SR (1), else "-". The SR header and row are gone, so the box is one row shorter.
- Rassul 08:15 CT (CL 3-hour picture) "i told you to get rid of these key levels on the chart because it makes it messy , only display when they are being swept because they are in play then ."
  keyLevelLayout: a key-level line (ON / London / Asia / prior day / prior week) is drawn only where a candle sweeps it: the sweep candle and the 2 before it (KL_SWEEP_BEFORE), with the sweep tick at the end. A level no candle has swept is not drawn. Labels (current session) only while the level is being swept by the forming candle or the one before it. (1.99.5: lines on runs of candles within 1 ATR.)
  ES 3-hour Dec 1-15: 50 short lines, every one ending on its sweep candle; PWH 7368 (never swept) not drawn.
- Tests: t_cbx 78 (one row, the sequence SR then Cob -> Cob, a newer SR -> SR), t_align1997 59 (height), t_kl1995 22 (rewritten: two-way, a swept level <=> its 3-candle line on the sweep candle, labels at 9 cut times),
  t_htf180 16 (short-name label check on LLO); version literals 2.7.3 -> 2.7.4 (19 tests); 26 tests in the regression set pass, plus t_htl1993 alone; MinGW at baseline (SweepCob 8, SweepCobZig 10, PriceWaveHTF 10, PriceWaveDaily 9).
- Not verified: needs his IRT restart. The separate review agent was skipped (small change, his speed rule).

## 2.8.0 (2026-12-18) - THE UNIVERSAL TRIGGER (RangeRLogic 1.1.0)
- Rassul 09:52-10:01 CT: "what are the conditions for displaying R on the price range ?"; 09:55 "for condition 2 , it could also be that the range of that bar is smaller than the range of the bar before it"; 09:58 "we will call condtion 1 expansion and condition 2 contraction. condition 3 is color . condition 4 is pivot condition 5 is close takes out out the prior low (or high for bullish )"; 09:59 "call 5 strong close. so basically the trigger looks for expansion after contraction from a pivot and confirms with a strong close (which takes out the low (or high)"; 10:01 "we will use this as a universal trigger. you can update the R after the pullback tests and anywhere we use a trgger to use this trigger." Mockup: range-r-contraction-mockup (outputs/rrcontr).
- RangeRLogic 1.1.0 (shared with the Range pane, lsRangeRead / lsVolRead 1.30.0): 1 EXPANSION = bigger than the candle before and than ATR 3, ATR 3 over ATR 8; 2 CONTRACTION (the candle before) = ATR 3 was under ATR 8 there, or (new) that candle was smaller than the one before it; 3 COLOUR; 4 PIVOT (the latest swing low candle or the 3 after it, low under its high, within 1 x ATR 8 of the swing low); 5 STRONG CLOSE (over the prior candle's high; red: under its low). One R per swing.
- markRev: the R after every test (Tst / Tbo / Tor / Tpoc / TLpoc), on every chart (3-minute, 3-hour, daily) = the universal trigger on the test's pivot (trigR = RangeRLogic's R of that pivot on that candle). It replaces the blue dot's 1.2x Thrust / PIC (Tst / Tbo / Tor), the close past P (Tpoc) and the close past the LPoc (TLpoc). The blue dot stays on the R candle. rrGate off (tests only) keeps the 1.87.0 - 1.92.0 rules.
- Effect: ES 23,880 candles 96 R's (2.7.4: own rule + Range R gate) -> 132; ES Dec 11 + 2:06 AM red; Dec 1-18 Range pane R's: GC 367 -> 452, ES 330 -> 415, NQ 400 -> 473, CL 271 -> 352.
- Tests: t_trig280 (new, 11: every R = the trigger on its own test pivot on 4 fixtures incl. the 3-hour chart, each R re-checked from the bars - expansion after contraction, colour, pivot, strong close; 7 Tst / Tbo / Tor R's that the 1.2x rule would have refused; made-up contraction candles); version literals 2.7.4 -> 2.8.0 (19 tests); the R tests (t_rev, t_rev185, t_rr192, t_tgpoc193, t_tlpoc, t_tlpoc195, t_tlpoc_htf1992, t_lim191) and the regression set pass; t_wb's 4 failures are the same on 2.7.4 (old). Range pane: t_vr1270 47 (its ES day fixture 21 R's (was 19), ES Nov 20-21 54 (was 44), HG Dec 11 8:51 AM green new), t_vr1280 17.
- Not yet switched (his yes needed): Price Wave's delta arrow, lsBreakout's PB Rev, Cob Signal's Mub / Mdb. Not verified: needs his IRT restart.

## 2.9.0 (2026-12-18) - the DELTA ARROW on the universal trigger
- Rassul 10:46 CT "lets go over 1 by one, go"; item 1 (Price Wave's delta arrow) = "Trigger only".
- What changed:
  - After a Tpoc / TLpoc pullback (or a touch of the 3-hour P / LPoc), the arrow goes on the universal-trigger candle of that pivot (trigR, the same R as 2.8.0's markRev).
  - Delta is no longer required.
  - The delta ratio ("1.3x") is still shown when the candle's delta is known; with no delta, no ratio.
- The arrow and the R now mark the same candle after a Tpoc / TLpoc. The arrow adds the delta ratio.
- `Engine::rrGate = false` (tests only) keeps the 1.99.4 rule (low past the pivot candle's high with positive delta; bear mirror).
- Tests:
  - t_trig280: 13 pass. A new delta-arrow block: 132 arrows on the trigger vs 0 on the old rule (no delta given); with delta given, the same arrows and the ratio "3.0x".
  - t_dt1994: 46 pass, in rrGate-off legacy mode.
  - Version literals 2.8.0 -> 2.9.0 in 19 tests.
- Built with CobSignalLogic 1.21.0 (the Mub / Mdb on the trigger, committed separately).
- Not verified: needs his IRT restart.

## 2.10.0 (2026-12-18): the trigger's 6th condition (close past the candle POC) + P's 80% rule
- Rassul 11:39 CT: "i want to add 1 more thing about the universal trigger .. for bullish , price needs to close above the poc of the candle and vice versa for bearish".
- Rassul 12:1x answers: "Skip the POC check" when the candle's volume at price isn't loaded; Cob Signal / Range pane "Read it themselves".
- Rassul 11:42 CT: "do you have a rule for poc and lpoc , that if it 90% retracement or more , to find the next one ?"
- Rassul 12:1x: "i want the same rule for poc , basically if the lpoc or poc is more than 80, move it higher , but still below 50".
- RangeRLogic 1.2.0 (shared with the Range pane, lsBreakout and lsCobSignal) adds condition 6:
  - A green R closes at least one tick above the candle's own volume POC; a red R closes at least one tick below it.
  - The POC is asked for only after the other 5 conditions pass. That is about 1 candle in 16.
  - A candle that fails only the POC check does not use up the pivot; a later candle in the window can still be the R.
  - Not loaded = the check is skipped.
- Price Wave: Engine::cpocAt. The price-chart builds (lsSweepCobZig, lsPriceWaveHTF) read IRT's candle POC (BARSTATISTICS vpoc):
  - only within the reach: 2000 3-minute / 120 3-hour candles, the 1.99.6 freeze lesson;
  - the R after the tests and the delta arrow both read it (trigR);
  - the panes and the daily build skip it.
- THE 80% RULE for P (wavePocPick), the same as the Liquidity column's LPoc:
  - A P deeper than 80% retracement moves to the next highlighted box toward the extreme: the busiest price in that box or the box after it.
  - It stays at or below the 50%.
  - It takes the first such box no deeper than 80%; if there is none, the first one shallower than P.
  - If there is no such box, P stays.
- Effect on ES 23,880 candles:
  - POC at mid-candle (illustration): R's 1,458 -> 1,386.
  - POC at the high: no green R. POC at the low: no red R.
  - The POC was asked for 1,458 times in total.
- Tests:
  - t_poc2100 (new): 23 pass.
  - t_trig280: 13 pass. t_rr192: 12 pass. Plus the version-literal tests (19) and t_stops2100 (cobs 1.22.0).
  - wavePocPick suites: t_wpoc, t_wpoc171, t_tpoc172, t_tlpoc all pass. t_wb has the same 4 failures as before this change.
  - Mock irtsdk.h (tests_liqprofile/mock): BARSTATISTICS + vpoc, as in the real SDK.
  - MinGW vs the real SDK: 0 errors; warnings at their baselines (Zig 10, HTF 10, Daily 9).
- Not verified: needs his IRT restart. The separate review agent was skipped (his speed rule).

## 2.11.0 (2026-12-18): Buy / Sell badges + only the deeper of Tpoc / TLpoc
- Rassul 15:01 CT: "After it pulls back we should look for the universal trigger right ? If it is there put a compact buy badge on top of the candle".
- Rassul 15:02: "Same with sell". 15:06: "Yes" to buy-sell-badge-mockup.html.
- Rassul 15:03: "If both tlpoc and tpoc are true just show the deeper one", "You can track Both are tested, but just show one".
- Buy / Sell badge: the R after a pullback test (Tst / Tbo / Tor / Tpoc / TLpoc, i.e. the universal trigger) is now drawn as a compact "Buy" in a green box over the candle, or "Sell" in a red box under it.
  - The same placement and gates as the R it replaces.
  - The dot in the candle and the delta arrow stay.
- Deeper badge only: when a pullback is both a Tpoc and a TLpoc, only the DEEPER badge is drawn (tpocShown / tlpocShown).
  - After an up wave: the lower of P and the LPoc. After a down wave: the higher.
  - Equal or unknown = Tpoc.
  - Both stay tracked: the record type "Tpoc+TLpoc", the Buy / Sell, the status. The post to the box shows the deeper one.
  - Wave::tpx = the P the Tpoc tested.
- Tests:
  - t_bs2110 (new): 20 pass.
    - ES last 1500 candles: 13 R's -> 4 Buy + 9 Sell; no "R" text left; Buy over the high in green, Sell under the low in red.
    - The deeper rule, both ways, with the record type kept.
  - The "R" badge expectations moved to Buy / Sell: t_align2000, t_gate2000, t_brk2003, t_cobd2004, t_tst.
  - Version literals -> 2.11.0.
  - MinGW vs the real SDK: 0 errors; warnings at baseline.
- Not verified: needs his IRT restart.

## 2.12.0 (2026-12-18): pivot PRICES on the 3-hour and daily charts
- Rassul 17:08 CT, on a GC 3-hour screenshot: "the zig zags should have price not the ratio".
- Rassul 17:09: "3-hour only" (the 3-hour and the daily; the 3-minute keeps the ratios), and "also you need to tpt the labels like tst  sp ut so they do not overlay the prices".
- Each ZigZag pivot on the 3-hour price chart (zigLayout with htfMode) and the daily (zigRatios) is now labelled with its price instead of the ratio.
  - pivotPx: the pivot high or low, in the market's decimals (GC 3739.6, ES 7379.50, 6E 1.07530).
  - The live leg's label follows the same rule.
- The badges (Tst / Tbo / Tpoc / Rly / Buy / Sell) start 3 px past the price label.
- The ratios stay in the Price Wave / Wave Volume panes, and on the 3-minute chart.
- Seen on his screenshot: every label was printed twice (0.6 over 0.6, -0.4 over the Tst). That looks like a second Price Wave indicator on the same 3-hour chart, probably lsPriceWaveDaily, which draws its own labels without avoiding the 3-hour overlay's badges. Asked him to check.
- Tests:
  - t_px2120 (new): 6 pass. The decimals for 7 markets.
  - ES 3-hour (made from the 3-minute store): 27 pivots, all with prices, no ratios, no overlap with a badge.
  - The 3-minute keeps 59 ratios. The daily: 29 of 29 labels are prices.
  - Version literals -> 2.12.0.

## 2.12.1 (2026-12-18 ~18:05 CT) - pivot prices in the market's own decimals

Rassul 17:51 CT [GC 3-hour screenshot, pivots printed 3739.600098 / 3718.199951 / 3679.500000]: "why did you put so many decimals when gold only has 1.   you should follow the instrument".

- Cause: pivotPx counted the tick's decimals with an absolute 1e-9 test. IRT's SYM_TICKINCR is a float, so GC's 0.1 arrives as 0.100000001 and the count ran to 6 decimals; the 2.12.0 test used exact doubles and missed it.
- Fix: the test is now 1e-3 of the scaled tick, so GC prints 3739.6, ES 7379.50, NQ 28091.25, CL 81.25, HG 5.1235, NG 4.123, 6E 1.07530.
- Tests: t_px2120 [1b] (new) feeds float ticks and float prices as IRT does - failed on 2.12.0 (3739.600098), passes on 2.12.1; 7 pass. Version literals bumped in the 23 suites that check it.
- Files: SweepCobLogic.h, SweepCob.cpp (6 setVersion), SweepCobZig.cpp, PriceWaveHTF.cpp, PriceWaveDaily.cpp, PriceWaveHTFPane.cpp, WaveVolumeHTF.cpp.
- Not verified on his IRT until the restart (3-hour and daily pivot labels).

## Price Wave 2.12.2 (2026-12-18 19:35-20:10 CT) - every block profile built in one update

- Rassul 19:35 CT, GC 3-minute, the 10:09 -> 10:27 AM Rly (2.1) circled: "why doesn't this have the profile".
- Cause: the block profiles (wavePocAll) and the P of the Tpoc (pocFill) were built at most 4 waves per update (calc). After his IRT restart
  at 17:48 the market was closed, IRT calls calc about once with no ticks, so only the day's 4 oldest waves (7:39 Cob, 8:24 / 9:06 / 9:45 BO)
  got a profile; the 10:09 Rly (5th) and every later wave (11:33 Rly, 11:57 BO, 2:03 BO, 3:27 Rly) had none. The wave IS a Rly (all 6 rules
  and the VWAP close pass on his chart's candles - the ChartView export matched the store candle for candle).
- Fix: a budget of swc::WP_BUDGET_BARS (1500) candles of volume at price per update (at least one wave) in place of 4 waves - a whole day's
  12 profiles (GC Dec 18: 61 candles) in one update; and when a new P (or a feed) arrives, the live view is rebuilt in the same update (was: on
  the next one, which on a closed market may never come), so the Tpoc badges show at once.
- Tests: tests_sweepcob/t_wp2122.cpp (new, mock-SDK host, GC Dec 14-18 3-minute candles, ONE calc): 9 of 9 block profiles built, the 10:09
  Rly's P inside origin..50% and its P label drawn, 24 of 24 P's for the Tpoc, the live view = a full rebuild (7 Tpoc). Regression: the 26
  suites (t_bo231 .. t_trig280, t_gate2000, t_align2000, t_tst) all pass; version literals 2.12.1 -> 2.12.2.
- Not verified - needs his IRT: after the restart (market closed) the GC 3-minute chart shows a profile on every Rly / Cob / BO wave of the day.

## Price Wave 2.12.3 (2026-12-18 20:13-21:10 CT) - P inside the highlighted box

- Rassul 20:13 CT "are you sure it doesnt find the poc in a highlighted box ?" (GC 3:27 PM Rly, P 3670.3 with 9 lots, drawn by the Block
  Profile tool); 20:2x "when did i say this?  i thought the idea was to use the highlighted box"; 20:47 "keep it the way it is" (after the test
  below); 20:56 "lets update the poc to be within the box".
- Before: P = the busiest price in the first highlighted box from the origin OR the plain box above it (1.71.0, 12-08 12:4x "the poc will be in
  it or in the box above it"); the 80% rule likewise took the next highlighted box or the box after it.
- Now: P = the busiest price INSIDE the first highlighted box (still at or below the 50%); the 80% rule moves it INSIDE the next highlighted box.
  GC 12-18 3:27 PM Rly: P 3669.7 (8 lots, the cyan box), was 3670.3 (9 lots, the plain box above). The Block Profile tool uses the same pick.
- The pullback test he asked for (20:21 "can you test to see if the poc in the box is more precise for the pullback ?"): 1,610 Rly / Cob / BO
  waves, ES GC CL HG, Nov 19 - Dec 18, IRT's 1-minute footprint. On the 899 pullbacks that went on to a new extreme, the low / high came within
  0.2 ATR of P: now 14%, inside the box 13%, busiest price 50-80% 13%, in a box 50-80% 14%, the 50% line 16%, the 61.8% line 18%; typical miss
  0.85 / 0.90 / 0.79 / 0.79 / 0.68 / 0.73 ATR. Inside the box is not more precise (no worse in any real sense either); he chose it for the box.
- Tests: tests_sweepcob/t_pin2123.cpp (new, 9 pass; on 2.12.2 its P checks fail); version literals 2.12.2 -> 2.12.3.

## Price Wave 2.12.4 (2026-12-18 22:05-22:40 CT) - P = the busiest price between the 50% and 80%

- Rassul 22:05 CT [GC 3-minute, a yellow line he drew at ~3665.5]: "lets update the poc just be the busiest node between the 50% and the 80%.. do
  you understand and would it identify the yellow line which is poc drawn manually"; 22:1x "Strictly below 50%".
- Now: P = the busiest single price DEEPER than the 50% retracement and at most 80% back (a price exactly on the 50% line does not count; equal
  volume: the one nearest the 50%). Nothing traded in that band: the busiest price deeper than the 50%. The 12 boxes are still drawn but no
  longer pick P. Same in the Block Profile tool.
- GC 12-18 11:33 -> 11:54 AM Rly (3661.2 -> 3674.8): P 3665.6 (41 lots, 75% back) = his yellow line, and the 1:27 PM pullback low was 3665.6
  (3668.0, 58 lots, sits exactly on the 50% line). GC 3:27 PM Rly: P 3672.0 (19 lots). ES 12-02 Rly: P 7414.00.
- The 4-week pullback test (2.12.3 notes): this rule was within 0.2 ATR of the pullback low 13% of the time (the others 13-14%, the 61.8% line 18%).
- Tests: t_pin2123 rewritten for this rule (9 pass); t_wpoc, t_wpoc171, t_poc2100 expectations updated to it; version literals 2.12.3 -> 2.12.4.

## Price Wave 2.12.5 (2026-12-19 04:45-05:20 CT) - the automatic P = his walk-back method

- Rassul 04:45 CT "did you impleemtn the block profile right?" (GC 3:27 PM Rly, P 3672.0 - right by the 2.12.4 rule); 04:46 "when i draw it
  manually looking at the prices below 50% , i get the yellow line" (IRT's profile tool: POC 3671.0, VPOC 17); 04:48 "i used irt profile tool , drew
  it from low to high and then moved the high point backward finding the poc below 50%"; 04:49 "go".
- Now (wavePocWalk): the wave's volume profile from the origin to the extreme, its end moved back one candle at a time; the FIRST window whose POC
  (busiest price) is deeper than the 50% retracement gives P, with that window's lots - even deeper than 80% back (04:53 "actually we need to
  consider the case where it is deeper that 80 percent.  we need to continue to use the approach that the manual tool uses even if it is deeper than
  80%").
  05:05 "it needs to match the tool.  for a bullish pullback, i draw the low the high and drag the high point back until i get a poc below 50
  percent": the window's box top is the dragged-back candle's high (bear: its low) - volume an earlier candle traded above it is not counted, as
  in IRT's profile tool.
  No window's POC below the 50%: the 2.12.4 rule (the busiest price 50-80% of the whole wave). The boxes still show the whole wave.
- Used for the block profiles on every Rly / Cob / BO wave, the latest wave's P and the P of the Tpoc (3-minute and 3-hour). The Block Profile
  tool keeps the 2.12.4 rule on the window he draws.
- GC 12-18: 3:27 PM Rly P 3671.0 (17 lots, window to 3:36; 2.12.4 gave 3672.0 - the 3:39 candle crossing the 50% added 9 lots at 3672.0);
  11:33 AM Rly P 3665.6 (41 lots, window to 11:36) - both = his manual lines.
- Tests: tests_sweepcob/t_walk2125.cpp (new, 9 pass); version literals 2.12.4 -> 2.12.5.

## Price Wave 2.12.6 (2026-12-19 09:25-10:00 CT) - the Cob filter (30 / 60-min close) and the 30-minute candles

- Rassul 09:25 CT [GC 12-18 7:48 AM Cob ONL, Fail]: "this cob failed and i need a filter to make sure we have cobs that work.  try using either
  the 30m or 60m green candle. the idea is to show the cob only if at least the 30 min or 60 min candle associated with the wave closes green";
  09:26 "test cobs to see if that makes a differentce"; answer to the rule question: "Candle it prints in".
- Study (outputs/cobfilter/cob-filter-study.html): the Price Wave engine over IRT 3-minute bars, 7 markets, Aug 23 / Sep 13 - Dec 18 (NG to
  Dec 11), 256 Cobs. Fail = one of the next 4 pullback waves through the Cob's origin. Counted only when the origin was intact at the 30 / 60-min
  close. No filter 33% Fail. 30 or 60-min candle holding the CONFIRMING candle closes with the Cob: 191 drawn, 24% Fail; 61 hidden, 57% Fail;
  typical wait 12 min; every market and both halves of the period the same way (Aug-Oct 23 31% vs 57%, Oct 23-Dec 18 16% vs 57%). Other rules:
  the candle holding the Cob's top 28% / 50%; 60-min only 19% / 52% (hides 36%, 24 min). Entering at the close adds no R (about 0R either way):
  the gain is in which Cobs to take pullbacks from.
- Now (cobHtf / cobHtfFilter, in liveView): a Cob is drawn once the 30-min OR the 60-min candle holding its confirming candle has closed green
  (bearish: red). Both closed against it or flat = hidden; still forming = not drawn yet. A hidden Cob takes with it what hangs off it: its
  pullback tests (Tst / Tpoc / Tor ...), the R, its Fail and Lvp, its block profile, its line and its place in the Cob box. The engine and the
  records (lsFlexLevels\SweepCob) still keep every Cob. 3-hour / daily (30 min or slower) charts: no filter. A hidden Cob's wave can still be a
  Rly by the Rly rules.
- 10:08 "also determine if i should keep the stop run requirement or just the 30/60m close requirement?", 10:09 "im trying to identify how best
  to improve the odds of a cob and filter out the fake cobs", answer "30/60 close only": the engine run with and without the 2.6.0 stop-run
  rule (702 Cobs without it): neither 32% Fail, stop run only 33% (256), 30 / 60 close only 22% (521), both 24% (191); with / without a stop run
  once the close passes 24% / 21%. The stop run does not change the odds, it only removed two thirds of the Cobs -> srRule = false by default (the
  SR badges still show).
- More reads on top (both halves the same way): ratio 2.5x+ 17% vs 30%, a wave candle closing beyond the Session VWAP 18% vs 32%, the 60-min
  rotation with the Cob 17% vs 27% (gave back, first hour, range used, RTH vs overnight: no stable difference). His answer: "I need to ensure I get
  enough signals so let's add the close above the session VWAP requirement but sometimes it's an earlier bar in the wave that closes above the
  VWAP" -> the Rly's vwapClose (any candle of the wave after the origin up to its pivot, or the 2 candles after it) is required too: 375 Cobs, 18%
  Fail, held 59%, 1.33 first 65% (about 3.7 a week per market).
- 10:28 "Also check the cob timing per market because early cobs tend to do better ... before 11 am or even 10 30 am ... oil or gold ... first
  couple of hours since the session open": on the new set the first RTH hour was the weakest (28% Fail), 2nd hour 21%, 3rd 11%, later 13%,
  overnight 20%, after the close 11%; ES to 10:30 35% (31) vs after 11:00 11% (9). Small per-market samples, 1st hour unstable between halves
  (21% / 34%): no time cut.
- GC 12-18 7:48 AM Cob ONL: hidden (30-min 7:30-8:00 closed 3655.1 red, 60-min 7:00-8:00 red). GC 12-17 9:21 AM Cob LonLO: drawn at 9:30 (30-min
  9:00-9:30 closed green 3689.3).
- 09:36 "i like this idea , build it , but include the wick and a faint white line representing the poc of the cande too"; 09:44 "make the wich
  white"; 09:51 "why is the wick through the candle ?" (fixed: the wick stops at the body); 09:52 "make the poc of the candle white".
  The 3-minute price chart (lsSweepCobZig) draws each 30-minute candle behind its 3-minute candles (h30Layout): translucent body (dim green /
  dim red), a translucent white 2 px wick from the high to the body and from the body to the low, a solid white 1 px line at the 30-minute POC
  (IRT's volume at price of its candles summed, h30Fill: the last 96 buckets, 60 candle reads a pass, a pass a second). Setting "30-min candles"
  (the indicator's first parameter, on by default).
- Tests: tests_sweepcob/t_cob2126.cpp (new, 40 pass; + every Cob drawn = 30 / 60 close AND VWAP close, srRule false by default): his two GC Cobs, timing (not drawn while the 30-min forms, drawn at its green close, no
  repaint to 12:20 PM), cobHtf by hand (30 red / 60 green, flat, bearish, a 30-minute / 3-hour chart), h30Layout (bodies, wicks never through the
  body, POC line, charts that get none), the host (setting on / off, the POC = by hand, drawn under the badges). Version literals 2.12.5 -> 2.12.6.
- Not verified on his IRT yet: the translucency IRT gives the body / wick, and the parameter dialog (one checkbox).

## Price Wave 2.12.7 (2026-12-19 10:49-11:15 CT) - lsPriceWaveHTF on 30 / 60-minute charts

- Rassul 10:49 CT "also make the price wave so it works on 30 min and 60 min charts"; answers: "Like the 3-hour" (not the 3-minute set), ZigZag
  "3-bar".
- Now Engine::htf() = htfMode and 30 minutes or slower (was 3 hours or slower): lsPriceWaveHTF and its panes on a 30 / 60-minute chart run the
  3-hour rules - the 3-bar ZigZag with pivot prices, the 3-hour Rly (a wave candle closing beyond the prior Rly pivot, the 20-candle high / low, 3x
  the 10-candle ATR, the weekly VWAP close) and its tests / R, block profiles + P on Rlys and on waves over 3 ATR, Tpoc / TLpoc, Buy / Sell. The
  3-hour chart's posts (the 3-hour P / LPoc for the 3-minute chart, the 3-hour rotation) stay 3-hour only. Volume-at-price reach stays 120 candles
  (30-min: 2.5 days, 60-min: 5 days). lsSweepCobZig (the 3-minute Price Wave) on a 30 / 60-min chart: unchanged.
- Mockup: outputs/cobfilter/price-wave-30-60-mockup.html (GC 60 / 30-minute to Dec 18, drawn by the plugin's code on the mock host).
- Rassul 11:11 CT "also determine if it is better to use hourly vs 30 min , as well as having an hourly option for the 3 min chart backgrond
  instead of 30 min .. did hourly do better ?": the sweep study (outputs/cobfilter/htf-sweep-study.html) - 30-min slightly better (PD/PF/PW +
  strong push: +0.40R vs +0.36R; all sweeps +0.03R vs 0.00R; tighter stops); 60-min better in GC and CL. lsSweepCobZig gets parameter 1 "Candle
  period" (30-min / 60-min, appended next to the "30-min candles" box): h30Layout / h30Fill take the period (60-min: 48 hourly buckets = 2 days).
- Tests: tests_sweepcob/t_pw30_2127.cpp (new, 10 pass; fixture gc60_1218.txt); t_cob2126 + the 60-minute period (43 pass); version literals
  2.12.6 -> 2.12.7.

## Price Wave 2.12.8 (2026-12-19) - the Cob needs the 60-minute close; the background candles default to 60-min
- Rassul 13:25 CT "first tell me if i should use a 30 min or hourly background on the 3 min chart ?" -> hourly (on the 375 drawn Cobs the hour holding
  the sweep low green or a strong hourly candle in the wave: 12% Fail vs 35%, every market, both halves; on the 30-min nearly every Cob qualifies).
  13:29 "ok. lets use it. so the cob will also need a 60 min confirmation right ?", 13:31 "if we will use a 30min or 60 min confirmation ?" -> 60-min,
  13:34 "should it also be vice versa" (no: the wave may start in the hour before - 212 of 318 Cobs, 11% Fail vs 17% inside the hour), 13:37 "yes".
- cobHtf: only the 60-minute candle holding the Cob's confirming candle counts (+1 closed with it, 0 against / flat, -1 forming); the VWAP close
  rule unchanged. Study (375 drawn Cobs Aug-Dec 18, 7 markets): 30 or 60 = 3.6 a week per market, 18% Fail, 1.33 first 65%, 12 min after the
  confirming candle (median); 60 only = 3.1 a week, 13% Fail (halves 14 / 12), 73%, 24 min (75% within 39).
- lsSweepCobZig: "Candle period" defaults to 60-min (index 1); the checkbox is now "Background candles" (was "30-min candles"); SWState h30Per 3600.
- This week's Cobs under the rule: outputs/cobfilter/cobs-this-week.html (39 Cobs Dec 14-18; 18 drawn, 5 failed; 21 hidden, 11 failed).
- Tests: t_cob2126 on the 60-min rule (48 pass: 9:30 not drawn, 9:58 not drawn, 10:00 drawn on the 9:21 top; 30-min green + 60-min red hidden);
  version literals 2.12.7 -> 2.12.8; the regression (34 suites) passes (t_htl1993 timing-flaky under load, passes alone).

## Price Wave 2.12.9 (2026-12-19) - the hourly rotation replaces the 3-hour on the 3-minute chart; no POC line on the background candles
- Rassul 13:44 CT "right now we require alignemnt for rly badge to be aligned with the 3hr rotation right ?", "what else requires 3hr rotation ?",
  13:45 "update the 3hr rotatin to instead be the hourly instead.", 13:50 "get rid of the poc line", 14:22 "so basically now we have rly waves and bo
  waves and cob waves that are aligned with the hourly rotation" (the Cob: the 60-min close of 2.12.8, not the rotation).
- SweepCobLogic.h: hrKey / HrCache / hrBars / hrWalk / hrOverrides / hrTimeline / hrAt / hrShow / hrClosedNow / HrReader / hrPostKey - each closed
  hourly candle's 3-MA colour (closedMa on 60-minute candles built from the chart's own candles; a leading partial hour left out; 8 warm-up hours
  unknown), a candle judged by the last hour closed before its hour, the flips inside the hour as alOverrides (a 3-minute close below the low of a
  green hour before it = red, above a red one's high = green, a grey one either way; never a flip to the colour it already has). No post, no file:
  closed candles never change, so the colours never change (no repaint).
- SweepCob.cpp (lsSweepCobZig on the 3-minute chart): View::gate = the hourly colour (Rly, BO / BD, their pullback tests Tst / Tbo / Tor / Tpoc /
  TLpoc, Buy / Sell, the break line, TgPoc, the Tpoc / TLpoc arrows); the Signal chip's Rly; the Trend chip's second arrow = the hourly colour now
  (market closed: the last hour closed; the hourly chart's LRA_PWF_<MKT>_3600 post when it is of that hour). The 3-minute chart posts the hourly
  timeline as LRA_ALN1_<MKT>; the Price Wave pane gates its tags with it (HrReader). The 3-hour timeline (LRA_ALN_<MKT>, the align-<MKT>.txt file,
  the overrides) is still worked out and posted for lsBreakout / lsCobSignal; the 3-hour / daily charts unchanged; the Cob: no rotation (2.4.0).
- Checked on IRT's own 60-minute GC candles: the hours built from the 3-minute candles = IRT's (91 of 91 OHLC), the last 24 colours = IRT's
  60-minute chart walked (24 of 24). This morning: HG 9:09-9:27 (1.8x) had no BO by the rule (the 9:21 break was of the lower pivot); GC 9:21 BO
  hidden (hour red), GC 10:03 BO and the 10:09-10:27 Rly (BO 10:18) shown (the 10:00 hour green; the 3-hour still red hid them).
- H30_POC_ON = false: the background candles draw no POC line and read no volume at price (h30Fill kept for when it comes back).
- Fixes found by t_hr2129 under ASan (a view scrolled before the engine's first candle): the Buy / Sell loop skipped waves with no R (w.rev = -1,
  read E.B[-1]); a pullback's parent Cob with no candle (e = -1) is not read.
- Tests: tests_sweepcob/t_hr2129.cpp (new, 44 pass); t_gate2000 / t_dt1994 set the hourly timeline; t_cob2126 no POC line (49 pass); version
  literals 2.12.8 -> 2.12.9.

## Price Wave 2.13.0 (2026-12-19) - CBO / CBD; the BO / BD candle without the Session VWAP close
- Rassul 14:29-14:31 CT "what would make it a breakout", "and a breakout wave"; 14:39 "what if rule 3 was changed to aligned with the hourly
  rotation"; 14:46 "lets do it so it has a breakout", "i think we should alos require a cob to make a higher high for bullish and a lower low for
  bearish. add the condition"; 14:48 "so im going to be lookin for a sweep that leads to a breakout or a cob that makes a higher high , both need to
  be aligned with the hourly and hold the pullback ... we will call the breakout that is coming from the sweep a CBO" (form: CBO sweep "Like the
  Cob", higher high "The high it fell from", Cob hourly "Hourly rotation", pullback "Mark the hold"); 15:1x the study, "infact make that the cob
  requires a breakout also"; 15:30 "i'll go with your recommendation".
- The study (7 markets Aug 23 / Sep 13 - Dec 18, Fail = a pullback through the origin within 4, every Cob counted from its print): the Cob with the
  60-minute close 326, 14% Fail, 71% to 1.33; + higher high 259, 14%, 70%; hourly rotation instead 267, 21%, 58%; with a breakout in the wave 163,
  13% vs without 163, 15% (halves disagree); hourly rotation + breakout 26% Fail. So the Cob stays as 2.12.9 (COB_HH_ON / COB_GATE_HR false, the
  code kept: Engine::makesHH, hrTimelineOf with the engine's shared HrCache).
- BRK_VWAP false: the BO / BD candle = the first close through the last confirmed swing high / low with a bigger range than the candle before (no
  Session VWAP close); the hourly gate (2.12.9) decides what is drawn: 3,526 drawn (34 a week per market, 65% Fail) vs 2,993 with the VWAP rule (66%).
- CBO / CBD: a BO / BD wave (markBko) whose origin swept a key level with its stops (Engine::sweptBy, the Cob's level rule, no ratio): its breakout
  candle reads "CBO?" / "CBD?" (the "?" until new days prove it): drawn (hour with it) 49 = 0.5 a week per market, 39% Fail, 49% to 1.33; hidden
  (hour against) 210, 59% Fail. The pullback tests and the Buy / Sell of a BO wave as before (the hold). Wave::cbo, copied into the view with bko.
- Mockup: outputs/cobfilter/cbo-mockup.html (this week: 18 CBO / CBD, 2 drawn - CL Fri 4:06 AM held to 1.33, 6E Wed 8:18 AM CBD held to 1.33).
- Tests: tests_sweepcob/t_cbo2130.cpp (new, fixture hg3m_1211_1218.txt: HG Fri 9:21 AM a BO though under the VWAP, the 9:09 - 9:27 wave a CBO, "CBO?"
  drawn when the hour is green, hidden when red); t_brk2003 reference without the VWAP close; version literals 2.12.9 -> 2.13.0.
- (15:38 "so keep the cob but just identify the cbo in it", 15:39 "this is a good example" - HG Fri 9:09 - 9:27 AM) the breakout candle inside a drawn
  Cob of its direction reads "CBO?" / "CBD?" too (the Cob badge stays on the wave top); t_cbo2130 checks one (23 pass). The regression (36 suites)
  passes; t_brk2003's reference updated for the VWAP close.

## Price Wave 2.13.1 (2026-12-19 17:17-17:40 CT) - the Cob makes a higher high; BD badge over the candle, BO under it; no CBO

Requests:
- 17:17 CT "update so that cob is required to make a higher high"
- 17:40 CT "i think get rid of cbo ,  we already have breakout"
- 17:21 CT (6E screenshot, a BD under its candle against the Cob PDH badge) "i need to see the breaks clearly and i think the badge is interfering withother badges, so put the breakdown badge above the bar and vice versa"

What changed (SweepCobLogic.h):
- COB_HH_ON = true: a Cob (bullish) needs its pivot high above the high the decline into its sweep started from (bearish: its low under
  that low) - Engine::makesHH, built in 2.13.0 and left off. The study (7 markets, Aug - Dec 18): 3.2 -> 2.5 Cobs a week per market,
  Fail 14% either way, 1.33 first 71% -> 70%.
- BRK_FLIP = true: the BD / CBD badge sits over its candle's high, the BO / CBO badge under its candle's low (2.0.3 - 2.13.0: BO over,
  BD under); pushed further out until clear of every other mark, as before.
- CBO_ON = false (17:40 CT "i think get rid of cbo , we already have breakout"): the breakout badge always reads BO / BD; the
  2.13.0 CBO? / CBD? label is gone (Wave::cbo is still marked inside the engine for the logs and tests).
- Engine::cobHH (= COB_HH_ON, kept across reset): tests on fixtures whose Cobs make no higher high turn it off to keep checking the
  60-minute close / SR / gating mechanics on the 2.13.0 Cob set (t_cob2126, t_cobd2004 6E, t_cobsr260).
- Version 2.13.1 in SweepCobLogic.h and the six builds' setVersion literals; test literals updated.

Tests: t_cbo2130 25 pass (the BO badge under its candle in both host cases, no CBO? / CBD?, the higher high ON); t_cob2126 50 (+ the 12-18
7:48 AM wave is no Cob with the higher high on), t_cobd2004 77, t_cobsr260 9, t_brk2003 34, t_bo231 13, t_bs2110 20, t_hr2129 44,
t_done2007 31, t_dt1994 46, t_ovr2005 24, t_pbx2200 13, t_cobsr250 12, t_cobon270 12, t_pw30_2127 10, t_walk2125 11 - all pass.
MinGW against the real irtsdk.h: 0 errors, the same 8-10 warnings per build as 2.13.0.
Not verified: on his charts (a BD over its candle should no longer sit on a Cob badge under the wave's low).

## Price Wave 2.13.2 (2026-12-19 18:11-18:34 CT) - a BO / BD against the hourly shows when its wave is 1.8x+ with a VWAP close; 3-line BO / BD badge

Requests (CL Fri 12/18, the 9:54 AM BD through the 9:30 swing low after the 9:24 high swept R1 / PDH / PFH, hidden by the green hourly):
- 18:11 CT "i think we need an exception to show bo or bd after a sweep as in this case where the pdh was swept and then a break occurred"
- 18:17 CT "what if showing the BD only when it is part of a big wave ? like in this case it is 1.8"
- 18:18 CT "do it and build"

Study (wkcob/st131.cpp, 7 markets, the 3-minute store Sep 15 - Dec 18, every first BO / BD of a wave; Fail = a pullback pivot past the wave's
origin within PB_MAX pullbacks; 1.33 first = the 1.33 extension before the origin breaks, in the session):
- with the hourly (shown in 2.13.1): 6,409, 55 a week per market, Fail 52%, 1.33 first 45%
- against the hourly, its wave 1.8x+: 984, 8.4 a week per market, Fail 37% (halves 39 / 36), 1.33 first 50%; every market better than
  its aligned BOs (CL 39 / 52, ES 38 / 52, EU 38 / 48, GC 31 / 55, HG 35 / 53, NG 48 / 54, NQ 34 / 52)
- against the hourly, the swing it breaks made by the first leg from a key-level sweep: 295, Fail 56% (halves 66 / 47), 1.33 first 42% - not built
- against, neither: 2,450, Fail 64% - stay hidden

18:34 CT "so lets use this , a big wave that has within it a close that takes out the session vwap. also the second line of the breakout or
breakdown can mention the type of level and the current ratio that describes the size ratio can be moved to the third line."
- the same study with the VWAP close (st131v.cpp): against the hourly, 1.8x+ AND a candle of the wave closing beyond the Session VWAP: 789,
  6.8 a week per market, Fail 36% (halves 38 / 33), 1.33 first 51%; 1.8x+ without the VWAP close: 195, Fail 45%. Per market Fail 31-44%.

What changed (SweepCobLogic.h): BRK_BIG / BRK_BIG_DR 1.8 / BRK_BIG_VWAP - a BO / BD candle whose wave in the live view (a forming wave with
its ratio so far) is 1.8x+ and has a candle closing beyond the Session VWAP (vwapClose, as the Rly: from the origin to 2 candles after the
pivot) joins the drawn BO / BD candles whatever the hourly. The BO / BD badge has 3 lines: BO / BD, the level it broke (brkLevel: the
best-ranked key level at / beyond the swing and inside its close - session levels, then the prior clock hour PhrH / PhrL, the volume levels,
R1 / R2 / S1 / S2 - else "Swing"), its Thrust (was line 2). The Rly's own break badge (BO / BD, Thrust, VolTH inside a Rly) is unchanged. It appears when the wave reaches 1.8x (CL 9:54 BD: at the 9:57 close,
1.85x), on the BO / BD candle; a wave that falls back under 1.8x is not possible (the ratio only grows inside a wave). Its pullback tests /
Buy / Sell keep the hourly gate (the badge only).

Tests: t_big2132 15 pass (HG fixture: the BO / BD of a 3.16x wave with a VWAP close shows with the hourly against it, the one of a 0.38x
wave stays hidden, BO under / BD over the candle, the badge reads BD / PhrL / 3.9x top to bottom, brkLevel picks PDH / PDL between the swing
and the close, else Swing / the prior hour); t_brk2003 34, t_hr2129 44, t_ovr2005 24 (their gate checks now allow the 1.8x + VWAP BO / BD);
t_cbo2130 25, t_bs2110 20, t_pbx2200 13, t_wb 38, t_bo231 13, t_done2007 31, t_gate2000 30, t_dt1994 46, t_cob2126 50, t_cobd2004 77,
t_cobsr260 9 - all pass. MinGW 0 errors, the same warnings as 2.13.1.

## Price Wave 2.13.3 (2026-12-19 evening) - the BO / BD badge names the swept level first

Rassul 19:34 CT "did yo uwork on updating the breakouts to include the level .. give some example"; 19:37 "what would it be for eth cl example
and the earlier hg exampel i gave you"; 19:40 "i'll go with your recommendation" (rule B: the level swept at the turn before the break first,
then the level the candle closed through, then "Swing").

- Line 2 of the BO / BD badge = brkLabel: brkSwept first, else brkLevel (2.13.2), else "Swing".
- brkSwept: the turns looked at are the origins of the waves of the break's direction, from the wave that made the broken swing (it ends at the
  swing's pivot) up to the break; the latest whose origin swept a level (sweptBy) names it the way a Cob names its level (cobKey: ON > London >
  Asia > day > week).
- CL Fri 12/18 9:54 AM BD: was "Swing" -> now "PDH" (the 9:24 high, 81.53, swept R1 / PDH / PFH; the 9:39 lower high swept nothing).
- HG Fri 12/18 9:21 AM BO: was "Open" -> now "ONL" (the 9:09 low, 5.4255, swept ONL / LonLO / AsiaLO / PHL). It stays hidden while the hourly
  is against it: its wave is 1.77x, under the 1.8x line.
- In the HG Dec 11-18 fixture 11 of 140 BO / BDs get a swept level; the rest keep the 2.13.2 label.
- Switch: BRK_SWEPT (true). New test t_lvl2133 (15 pass, fixtures hg3m_1211_1218.txt and the new cl3m_1211_1218.txt); t_big2132 reads
  line 2 through brkLabel.
- Not verified on his IRT yet: check a BO / BD badge after the restart.

## Price Wave 2.13.4 (2026-12-19 evening) - a Cob from a test of the sweep ("Cob?")

Rassul 19:57 CT [CL 12/18 screenshot, the -1.8 wave circled] "why isn't this a cob when it is a sweep of the PDH?"; 20:26 "its fine , even if it is a
lower high , it can be a test of  the sweep  because many times there is a sweep of a fresh level with stops and then multiple tests prior to a cob. do
you understand?"; answers: a test = trades back through the level (superseded at 20:28), window "Rest of the session", "Build now as Cob?";
20:28 "as long as the frist trade takes out the stops and then the cob high is abvoe the low of the uppivot , do you understand?"

- Engine::testOf(w): only when w's own origin swept nothing new (sweptBy empty). The latest earlier wave of w's direction in the same session whose
  origin made a fresh sweep (sweptBy: the first trade through a level with stops), with no candle past that sweep's extreme since (a new high past it
  = a new sweep), and w's origin candle reaching the sweep's pivot candle (bearish: w's origin high above the LOW of the up-pivot candle that swept;
  bullish: its low under that down-pivot candle's HIGH). Returns the sweep's levels.
- Every other Cob rule unchanged (1.8x, the shape, beats the prior wave, the lower low / higher high, at the extreme, the hourly gate and the VWAP
  close of cobHtfFilter). Badge "Cob?" with the level under it (cobKey); record line "Cob? PDH". Switch COB_TEST_ON / Engine::cobTest.
- CL Fri 12/18: the 9:24 HOD candle (81.53 / low 81.35) swept R1 / PDH / PFH; the 9:39 lower high (81.50) tests it; the 1.85x wave 9:39 - 9:57 ->
  "Cob? PDH". Live it is held back by the hourly gate until 11:03 AM (the hourly green at 9:57).
- HG Dec 11-18 fixture: 7 regular Cobs (unchanged) + 2 Cob?.
- Not measured yet (Rassul chose to build first): the Cob? fail rate vs regular Cobs - the "?" stays until it is.
- New test t_cobt2134 (17 pass). Updated: t_hr2129 (a drawn Cob's own break badge has no hourly gate - the ES window now holds a
  bullish Cob?, its BO counted with it), t_gate2000 (the Cob box check counted the Cobs before reading the box - always 0; now the same Cobs
  as the ungated window, the Signal chip may be a Cob: 2.4.0 "no rotation gate").
  t_stops2100: test Cobs off (Engine::cobTest = false) - its checks are the stops rule of the regular Cob. All 35 related tests pass.

## Price Wave 2.13.5 (2026-12-19 evening) - the 1.8x line on the ratio as shown

Rassul 21:20 CT "what is 1) ?" (the BO / BD size line: the HG Fri 9:21 AM BO hidden, its wave 1.77x), 21:21 "1) you can round it to 1.8 right ?"

- A BO / BD against the hourly: its wave's ratio rounded to 1 decimal, as the chart shows it, must be 1.8x+ (brkBigDr: 1.75 and up), with the VWAP
  close as before. HG 12/18 9:21 AM BO (1.77x, swept ONL) now shows against the hourly: BO / ONL / 1.5x.
- Study (Sep 15 - Dec 18, 7 markets, against the hourly with the VWAP close): 1.8x+ 792 signals 36% Fail (halves 38 / 34); 1.7x+ 850, 36% (38 / 33);
  the rounding (1.75+) sits between them.
- Tests: t_lvl2133 + 2 checks (17 pass), t_big2132 / t_brk2003 / t_hr2129 use brkBigDr; t_cbo2130: the HG 9:21 BO now shows with the hour red.
  11 related tests pass.

## Price Wave 2.13.6 (2026-12-19 evening) - block profiles for the last 5 days

Rassul 21:36 CT [6E Thu 12/17 on Saturday: Cob PDH / Cob PHL without profiles] "why do these cobs dont have block profiles"; 22:25 "yes" to "keep
profiles for the last 5 days instead (up to 40 waves)".

- blockWaves (3-minute, default): the last RTH session's set exactly as before (the newest 12 Rlys / Cobs, its BO / BD waves in the free slots), then
  the Rlys / Cobs of the 4 RTH sessions before it (blockCutoff(D, BLOCK_DAYS)), newest first, up to WB_MAXW_LTF (40). An explicit cap and the 3-hour
  chart (12, any day) are unchanged. The volume at price is still read WP_BUDGET_BARS (1500) candles a pass, so the older profiles fill in over a few
  updates after a restart.
- 6E Dec 11-18 fixture: 40 block waves back to Mon 12/14 7 PM, Thu 12/17 7:18 AM Cob PDH included.
- Tests: new t_blk2136 (10 pass); t_wb (the last session's 4 at the end, earlier days' Rly / Cob before them; yesterday's Rly / Cob kept at the next
  RTH open, its BO waves dropped) and t_pbx2200 (the BO / BD slot check on the last session's set) updated.

## 2.13.7 (2026-12-20) - P is always 50-80% back: block, walk-back, busiest

Requests (Rassul, CT):
- 07:52 [HG Fri 12/18 screenshot] "the only thing that seems to work is the block profile , which profiles the upmove and shows the block which held the pullback"
- 07:55 "why is there no line from the plock profile green box for the cob ?  was there no busy price from 50-80?"; 07:59 "yes" (to the fix)
- 08:04 "you need to find the 50-80% poc , first using the walk back method, then using the block method - which is finding the pice in the highlighted block, then just selecting the buisines price in that zone"
- 08:08 "infact lets switch this up,  find the 50-80% poc , first using the block , then walk back , then busiest price"
- 08:10 "1. it can be any highlighted block."

Why there was no line: the 9:09 -> 9:27 AM Cob ONL 1.8x (5.4255 -> 5.4470). The walk-back (2.12.5) took the first window whose POC was deeper than 50% "even past 80%" - the whole wave's POC was the low itself (63 lots at the 9:06 sweep, 100% back), so P = 5.4255 = the origin = the S1 5.4255 line: its P line ran 1 hour under the cyan S1 line. The 50-80% zone (5.4298 - 5.4363) had the green 2.4x block: 5.4310 (54 lots), 5.4320 (51), 5.4315 (48); the 9:36 pullback low (5.4295) came within 3 ticks of it.

What changed (SweepCobLogic.h wavePocWalk):
1. THE BLOCK: the busiest price 50-80% back (strictly deeper than 50%, at most 80%) inside any highlighted block of the wave's profile (green = high volume, >= 1.5x the average box; blue = volume jump, > 1.75x the box on the origin side).
2. THE WALK-BACK (no highlighted block there): the first window (the wave's end dragged back a candle at a time, the box top = the end candle's high) whose POC is 50-80% back; a POC deeper than 80% no longer stops it.
3. THE BUSIEST PRICE 50-80% back of the whole wave (wavePocPick).
4. Nothing traded 50-80%: the busiest price deeper than 50% (as before).

Results: HG 9:27 Cob ONL -> 5.4310 (green block). GC 12/18 3:27 PM Rly -> 3671.0 (his line, now via a blue block). GC 12/18 11:33 AM Rly -> 3667.8 (28 lots, 51.5% back, blue 5.2x jump block 3666.9-3668.0; the 1:27 PM pullback low 3668.0 held 2 ticks above it) - was 3665.6 (his yellow line, the walk-back); told to Rassul 08:11.

Tests: t_walk2125 (13 pass: + the HG Cob from the recorded trades; the made-up cases re-expected), and the P tests t_wp2122 t_poc2100 t_pin2123 t_bs2110 t_htfbig199 t_pbx2200 t_pw30_2127 t_tlpoc t_tpoc172 t_wb t_wpoc t_wpoc171 t_blk2136 t_px2120 t_lvl2133 t_cobt2134; version literals 2.13.7 in 34 tests. MinGW: 0 errors, the same 8-10 warnings as 2.13.6. No separate review agent (a small rule change).
Also (08:13 "draw the left border of the block profile the same color as the zig zag , so i can quicktly asoociate the zig zag to its block profile"): wavePocLayout draws the block profile column's left border as one 2 px line, the column's full height, in the wave's ZigZag colour (bullish green C_UP, bearish red C_DN), over the boxes' 1 px edges; t_wb +2 checks (40 pass).
Not verified: IRT's own volume at price (the HG numbers are the recorded trades) - check the HG 12/18 Cob's P line after the restart.

## 2.13.8 (2026-12-20) - the POC label shows how far back it is

Rassul 10:15 CT [GC Wed 12/16 7:51 PM Rly] "add the retracement amount like 58% to the blue poc line befoe p and rename p to poc , show mockup"; 10:17 "this is good enough" (the right-aligned label, mockup poc-label-mockup.html); 10:20 "y".

- The blue line's label reads "<how far back>% POC <price> · <lots>" (3-hour charts: "<how far back>% POC <price>"), e.g. GC 12/16 "67% POC 3690.0 · 25", HG 12/18 9:27 AM Cob "74% POC 5.4310 · 54". How far back = (extreme - POC) / (extreme - origin), rounded to a whole percent (0% the extreme, 100% the origin). New helper wpPocText().
- Placement unchanged: the label ends where the line ends (it can sit over a ratio, as he accepted).
- Tests: t_walk2125 16 (+ GC "64% POC 3671.0" / bearish "64% POC 3673.7", HG "74% POC 5.4310"), t_htfbig199 39 (+ 3-hour label = "NN% POC price", no lots), t_wp2122 12 (the label drawn), t_pw30_2127 10, t_wb 40, t_wpoc, t_wpoc171 9, t_tlpoc 31, t_done2007 31, t_htl1993 37 (one timing flake on two runs, passes on rerun; untouched code), t_pin2123 9, t_poc2100 23. MinGW 0 errors, same warnings as 2.13.7. No separate review agent (label text only).
- Not verified: the width on his chart (a longer label; the 3-hour placement still steps away from other labels).

## Price Wave 2.13.9 - the walk-back first (2026-12-21)
Rassul 11:33 CT "while you are doing this i want to piroritize the the walkback method finding the poc int he 50-80% retracement level.. do you understand".
- wavePocWalk order: 1) the WALK-BACK - the profile from the Rly / Cob / BO start to its extreme, the end moved back one candle at a time (the tool's box to that candle's high / low); the first window whose POC is 50-80% back is the POC; 2) no such window: the busiest price 50-80% back inside a highlighted block (green / blue); 3) the busiest price 50-80% back (wavePocPick). 2.13.7 had the block first.
- GC Fri 12/18 11:33 AM Rly: 3667.8 (the block, 52% back, 28 lots) -> 3665.6 (the window to candle 2, 68% back, 41 lots = his yellow line of 12-19). Unchanged: the 3:27 PM Rly 3671.0 (the walk-back already won), HG 12/18 9:27 AM Cob 5.4310 (no window POC 50-80%: the block).
- Tests: t_walk2125 16/0 (the 11:33 AM case now the walk-back; without the candles the block's 3667.8), t_blk2136 10/0, t_bs2110 20/0, t_done2007 31/0, t_htfbig199 39/0, t_pin2123 9/0, t_poc2100 23/0, t_tlpoc 31/0, t_tpoc172 5/0, t_wb 40/0, t_wpoc / t_wpoc171 pass, t_pbx2200 13/0, t_wp2122 12/0 (mock SDK); version strings 2.13.9 in the 6 plugins and the tests; MinGW 0 errors (warnings as 2.13.8).

# Price Wave 2.15.0 - the SoT badge, and the session chart's mouse on the price chart (2026-12-22)
Rassul 10:44 CT "implement SoT, which stands for shortening of the trhust , a badge that is displayed when a level is swept and the sot decreases and the bars
high is above the prior thrust bars low and momentum is higher than the prior momentume low at the prior thrust"; 10:45 "the key level should also have had
stops", "so it wasnt run before.. or this sweep is deeper"; 10:50 "Once you get the SoT remove Rly and Tgpoc and BO badges". Mockup: SoT-badge-mockup.html.
- Thrust = lsSOT's bar (SotLogic.h): a ZigZag pivot past both of the 2 same-side pivots before it. SoT at a low (a high = the mirror), all five: 1 a shorter
  thrust than the last one of the session on that side; 2 the thrust bar's high above the prior thrust bar's low; 3 Momentum 30 (3) above its lowest value
  within 3 candles of the prior thrust; 4 this leg traded from above a level to below it (ONL, LonLO, AsiaLO, PDL, PFL, PWL, CWL, PhrL, S1, S2); 5 that level
  was not run between being set and this leg, or this low is the lowest since it was set.
- Badge: green "SoT" / the level under the low, red over a high, next to the candle; not held back by the rotation gate; live, then fixed once the pivot is
  confirmed. The Rly, TgPoc and BO / BD of the same move are not drawn when the SoT is. Charts under 30 minutes only. Status file: SOT lines.
- His ES 10:27 AM low = SoT ONL (1.50 past 7357.00 after 16.50); the 9:09 AM low is not (bar high 7364.25 under the 7:18 bar's low 7366.25).
- Measured (3-minute bars Oct 1 - Dec 22, 7 markets, entry at the ZigZag turn, stop 1 tick past the pivot): day session 218 SoTs, 1R first 49%, 2R first
  34%; other thrusts that swept a level with stops 48% / 29%. No edge of its own yet - a location mark.
- (09:17 - 09:28 CT "i should see something like a cross hair or highlight on the 3 min chart ltf") calc comes only every ~6 s, so the session chart's
  mouse price was mostly missed: a 200 ms clock (createTimer) looks for it; the price stands on the line; the same price = no redraw.
- Independent review 2026-12-22: after the day session's close the session's key levels count for the SoT; badges are hidden only for a SoT really placed.
- Tests: tests_sweepcob/t_sot2150.cpp 29, t_pw2140.cpp 27 (ASan / UBSan); the staged Price Wave suite: the same results as 2.14.0.
- Not verified - needs his IRT: the MSVC build, the look on his charts, the mouse line between two chart windows.
