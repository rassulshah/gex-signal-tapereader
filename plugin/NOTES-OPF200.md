# lsOptionsProfile 2.0.0 - the Options profile on the LEFT (2026-12-20)

Rassul 2026-12-20: 12:34 CT "im thinking of having a seperate options profile on the left side of the chart that will have the CR and PS bades
and info"; 15:38 "the mixed colors bright and dim doesnt' make sense , just use one color t zone needs to be tigher"; 15:41 "extend zone";
15:54 "just remove we will just keep it simple"; 15:57 "A. keep as is"; 16:05 "switch to Max OI ... just use Vol>OI"; 16:07 "split the volume
green bar by oi number in dark green"; 16:10 "mOI and V>Oi", "mG"; 16:14 "regarding put support it looks valid position"; 17:35 "can you build
the option profile we have so far ?". Mockup: put-support-options.html (View 1).

## What it draws (OptLeftLogic.h 1.0.0, OptionsProfile.cpp 2.0.0)
- A 190 px column at the price pane's LEFT edge, under the IRT title row, for Price Wave's newest Rly / Cob / BO (LRA_PBX_; else LRA_PBA_).
- Header "Options" / "since <the wave's extreme, h:mm AM>".
- A row per strike inside the wave (+0.25 ATR): calls bar above (dark red = open interest, red = traded today), puts bar below (dark green = OI,
  green = traded today), one scale; the number = put interest (OI + today) in an up wave, call interest in a down wave.
- Tags (2 at most): mOI, V>OI, mG. Badges: up wave PS = strongest put interest at / below price, CR = most calls added since the extreme above
  price (5+); down wave mirrored.
- The ZONE on the chart: up wave PS .. PS + 0.5 ATR (green, translucent), down wave CR - 0.5 ATR .. CR (red), from the extreme candle to the last
  candle or the first close through it; the other badge's line along it; its price range at the right end.
- Nothing on the HOD / LOD table (LRA_HLB_, TableWatch): the column's ground, header, rows, zone and lines are cut around it.
- MenthorQ data 30+ min old or nothing to show: only the header with the reason (no tall empty panel).
- The 1.x right-side Opt Vol / 30m columns are gone (no LRA_OPW_ slot request).

## Data
lsFlexLevels\LRA-Dealer-<MKT>.csv: OVK / OVH / OVP (unchanged) + dealer_irt file rows 2.6: OVOP / OVOC / OVG = the newest grid's put / call open
interest and net GEX per strike (older readers ignore them). analytics/lra/dealer_irt.py ovol_rows(); test_ovol_rows.py test_oi_gex_rows.

## Tests
- tests_optprofile/t_olp.cpp 38/38 (GC 12/18 10:46 AM example: PS 3660, CR 3670, mOI 3660, V>OI 3660 / 3655, mG 3670, zone 3660.0 - 3661.9;
  a down wave; offset; stale / all-zero OI; zone end; layout, dense rows, HOD / LOD keep-out).
- test_ovol_rows.py 4/4 (+ an all-NaN OI column writes no row).
- MinGW syntax check against the real irtsdk.h: 0 errors, 0 warnings.
- Independent review (2026-12-20): no severe findings; fixed: the keep-out uses LRA_HLB_ for the whole column, short ground without data,
  dense rows (one tag under 26 px, text on key rows only under 14 px), an all-zero OI snapshot = no OI, the zone clamped under the title row,
  closes read from the extreme only, LRA_PFO_ no longer cleared every 10 s.
- Not verified on his IRT yet: add the indicator once to each 3-minute price pane (it was removed from the charts on 12-11).

## lsOptionsProfile 2.0.1 / OptLeftLogic 1.0.1 (2026-12-20 22:31 CT)
Rassul 22:31: "can you make the put support more transparent and you dont need to place the putsupport price range label on top of the putsupport".
- The zone fill is now 30% of the badge colour (C_ZONE_PUT 0x0A3B1C, C_ZONE_CALL 0x481414), still drawn translucent, so the candles show through; the key edge line (PS at the bottom of an up-wave zone, CR at the top of a down-wave zone) stays full colour.
- The "low - high" price label above / below the zone is removed.
- Tests: tests_optprofile/t_olp (version + zone colours). Small change: no separate review agent.

## lsOptionsProfile 2.1.0 / OptFlowLogic 1.1.0 / OptLeftLogic 1.2.0 — the options read from the Rithmic stream (2026-12-20)
Rassul: 22:35 "now that you have the data , how will the read look ?"; 22:46 "i dont want to overdue it but i want to keep the most valueable informaiton"; 22:48 "put this read at the top , below the ready line"; 22:51 "yes" (a 3rd line); 22:54 "yes , put the IV line first.. double check for memory leaks, design, code reviews and test. ensure it all makes sense and is implemented correctly"; 23:01 "you also need to test and check this for all the markets like es , ng , hg , nq , euro etc." Mockup: options-read-rithmic-mockup.html v5.

### What it draws
Under "since <extreme>": a status line — green dot "Ready · live 1s", or an amber dot and what to fix ("No stream - open board", "OptStream off - start it", "Board GCG7 not GCJ7", "Market <mode>", "Sheet stopped - reopen it", "Expired - pick next expiry", "Event tab - pick options") — then:
1. **IV** at the key strike (PS in an up wave, CR in a down wave) since the extreme: "IV falling 26.9 > 26.2% ?" (green), rising (red), flat (grey). Black-76 on the reader's median midpoint of the minute; the series' own expiry from the CME weekly code. A move counts only past max(2% of the level, 2 option ticks / vega).
2. **The key strike's flow**: up wave puts at PS ("Puts sold 3.0x · Building ?" green = writers adding support; bought = red); down wave calls at CR (sold = red, a cap; bought = green).
3. **Near the money**: up wave the 3 call strikes at / above the futures (bought = green); down wave the 3 put strikes at / below (bought = red, sold = green).
Words: Building = the leading side 60%+ and its last 5 completed minutes 1.2x+ the 5 before; Fading under 0.8x; else Steady; none before 10 minutes. Under 10 sided contracts: "<n> traded ?" grey. A ratio under 1.5x is grey. Every line ends in "?" until the pullback study measures it.

### Where the numbers come from
- Snapshot: lsFlexLevels\LRA-OptStream-<product>-<series>.csv (LRA OptStream reader, every second).
- Sold / bought and midpoints: lsFlexLevels\LRA-OptFlow-<product>-<series>-<YYYYMMDD session>.csv, written by the reader 1.3.0 (T / F / M lines) and read here as it grows. The plugin writes nothing but its status file.
- Classification (the reader): a strike's volume rise over its high-water mark, priced by Last: at / under the bid the second before = sold, at / over the ask = bought, between = unknown. Checked against Rithmic's own futures split on Sunday night's log (single-side seconds): 147 right, 6 wrong, 24 unknown.

### The independent review (2026-12-20 ~23:20) and what was done
- C1 only the first 6 stream files were read (alphabetical): every file is listed by its write time, only the fresh ones (≤60 s) opened, at most 6, newest first; the reader moves files older than a day to lsFlexLevels\OptStream-old.
- C2 the first trade at each strike each session was dropped (blank volume): the reader counts now, blank = 0 on a strike already on the board.
- Excel error values / 0 blips: the reader refuses error codes and negative numbers; counts only over each strike's high-water mark (a drop lasting 30 s+ is a reset).
- A series change wiped the session: the flow file is per series and session; the followed board is kept while it is fine.
- Texts overflowed the 190 px column: shorter status texts (bold), the lines in regular weight, a width limit with trimming (first the " · ", then "..").
- The column now starts under the Event Calendar's box (LRA_ECR_) when that box sits at the pane's top-left.
- IV noise: the 2-tick floor (option tick from the board's price ladder: 6E 0.00005, CL 0.01, ES 0.05, GC 0.1, HG 0.0005, NG 0.001, NQ 0.1); medians per minute (the reader).
- Pace on completed minutes; near splits grey; the IV fallback strike at most 2 steps away; read refreshed from draw when no ticks come; FindClose on every path; no casts of huge doubles; gex-build.bat lists OptFlowLogic.h; START-OPTSTREAM.bat restarts the reader after a crash / a hung Excel (exit 4 from a watchdog).
- Kept as designed, to be measured: strike-fixed IV in ES / NQ tends to fall on rallies (put skew) — the interesting case is IV NOT falling while price rises; GC / NG can be the reverse. The study decides.

### Tests
- tests_optprofile/t_ofl.cpp 255/0: all 7 markets' real stream files + the flow files the reader's own code writes for them (gen_flow.py) — parse, expiry, option tick, the 7 sold / 4 bought / 2 unknown read back, IV at the money (GC 26.1%, CL 38.0%, HG 35.5%, ES 19.2%, NQ 25.4%, NG 109.6%, 6E 8.2%), status per market (ES: sheet stopped); expiry codes; Black-76; words / tones / grey / completed-minute pace; IV falling, the 2-tick floor (GC, 6E); file choice; session names; feed robustness; sticky pick.
- tests_optprofile/t_olp.cpp 49/0 (+ fonts / widths, the calendar offset).
- tests_optprofile/t_opf_host.cpp 21/0 on the mock SDK: 9 files / 1 opened, the flow file growing / torn / replaced, draw without calc, fit, the calendar box, the status file, no flip to a second board.
- optstream: test_reader_flow.py (new), test_reader*.py all pass.
- MinGW -fsyntax-only (C++17 and C++14) against the real irtsdk.h: 0 errors, 0 warnings.

### Not verified — needs his IRT
The look on his charts after the restart (the read lines' real widths, the calendar offset); the ES board needs "Open Saved Spreadsheet" again.
