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

## lsOptionsProfile 2.2.0 / OptFlowLogic 1.2.0 + LRA OptStream reader 1.4.0 — the read's numbers fixed (2026-12-21)
Rassul 07:55 "isnt it enough, meaning does it clearly indicate iv is falling (bullish) and put writing and call buying ?" (the answer: keep the 3 lines, fix the numbers); 07:57 "fix the numbers and show updated mockup". Mockup: outputs/fix220b/before_after_final.png (GC 12-21 7:42 AM, drawn by the final code on the real files; the first draft was outputs/fix220/before_after.png). Background: the independent review of the Options Flow design (scratchpad/ofp/REVIEW-OFP.md): only 34% of NQ / 13% GC option contracts were clean prints at the bid / ask; packages, wide markets, stale prints and stale gold quotes.

### Reader 1.4.0 (tools/optstream/optstream_reader.py)
- classify(): sold at / under the bid of the second before, bought at / over its ask; between: the side of the midpoint (Lee-Ready); at the midpoint unknown. This second's quotes VETO only: a "sold" over the new ask, or a "bought" under the new bid = quotes moved with the futures = unknown ("split"); AT the new opposite quote vetoes only a print that was not at the old bid / ask (a sell that takes the bid and moves the quote down a whole spread stays sold - review).
- Unknown also when: the old quote was locked (bid = ask); the market is wide (spread > 25% of the midpoint AND > 3 ticks, the tick = the smallest step of the board's price ladder - review: the smallest spread was up to 85x the tick on NQ at night); the price sits outside both seconds' quotes by more than a spread ("stale": e.g. NQ 01:26:58 28150P printed 118 v an 80 ask; GC 07:34:04 3650P 6.6 v an 8.2 bid); or it is a package leg.
- Package (after the review): every leg is called first; a leg is a package leg only when a partner in the same second (another strike, or the same strike's other side - a straddle) with an equal or 2x/3x/4x size points the OPPOSITE way for the dealers (call bought / put sold +1, call sold / put bought -1): a spread nets out. Same-way partners (a risk reversal, a sweep across strikes) keep their calls; seconds with 5+ legs (a burst after a release, e.g. GC 07:31:17 with 11 legs after the 7:30 data) are never packages. The first draft (any size-matched partner) marked 34% of GC / 31% of NQ prints unknown, most of them same-way.
- T lines gain bid1, ask1 and the reason (12 fields); plugins up to 2.1.0 read the first 9 and keep working.
- Tests: test_reader_140.py (new, ALL PASS: classify cases, the review's veto cases, locked, wide on a ladder tick, risk reversal not a package, a one-strike straddle a package, 5 legs never), test_reader*.py all pass.

### OptFlowLogic 1.2.0 / lsOptionsProfile 2.2.0
- The lines show the contracts: "Puts sold 12 v 0 · Building ?" (was "Puts sold all · Building ?"); a verdict needs 10+ sided contracts AND 3+ prints on the leading side, else grey "Puts sold 12 v 0 · 2 prints ?"; one print over 2/3 of the leading side is one block, grey "Puts sold 42 v 0 · block ?"; a tie is grey "Puts even 7 v 7 ?" (was "sold"); a line over 32 characters drops the word and keeps the counts ("Calls bought 2.5k v 1.1k ?"). The host's width fit now drops the whole " · word" part of a read line (it used to join "340 1 print" into "3401 print").
- Ready line: "Ready · live 1s · est." (bought / sold is worked out from the quotes).
- IV: a move must also beat 2.5x the strike's median minute-to-minute IV change over the last 60 minutes (quote bounce); "IV: quotes lagging ?" (grey) when the option's midpoint moved under 60% of a full Black-76 reprice at the starting IV (new futures, new time to expiry), on both sides the IV used (the out-of-the-money option at the start and now), checked when that repriced move is 3+ option ticks - stale gold / crude quotes made IV look like it fell. The tick floor uses the smaller of the start / now vega (a put fallen to a few ticks read "IV rising" from rounding alone).
- Not done (kept for the study): the 0DTE clock adjustment of IV (a calendar-time total-variance adjustment would itself make IV "fall" mechanically in RTH); a price-move adjustment per market.
- GC 12-21 7:42 AM, the moment it read bullish before PS broke at 7:45: was IV falling + "Puts sold all · Building" (2 green); now IV falling + "Puts sold 11 v 0 · 2 prints ?" (6 at 7:31 + 5 at 7:38; the 7:34 1-lot printed 1.6 under the bid = stale) + "Calls: 4 traded ?" = 1 green, 2 grey.

### The independent review (scratchpad/ofp_rev/REVIEW-220.md, 2026-12-21 ~08:20) and what was done
- S1 (severe): "IV: quotes lagging" fired on FRESH quotes in normal 0DTE waves (delta x move is linear; an OTM option loses value slower than that) and hid the bullish IV read. Fixed: the full reprice at the starting IV; test: a 35-pt GC wave at 5 h with fresh quotes, IV 29.0 -> 27.5% reads "IV falling", the same wave with the put quote stuck reads "lagging".
- S1b: the tick floor used the start vega; fixed (the smaller vega); test: a put fallen to a few ticks never reads a red "IV rising".
- Should-fix 1-5 and the minor items: all done (veto, package rule, the noise window 60 min + reuse of the start / now minutes, line fit, the block rule, ties, locked quote, ladder tick, NOISE_K 2.5). Not done: an "IV: strike too far out" text (the smaller-vega floor already reads such a strike as flat); the key strike leaving the reader's +-20 strike window still reads "lagging" (grey, harmless).
- Tests: t_ofl 279/0 (new: ties, block, a long prints line, the gamma wave, the stuck quote in the same wave, the cheap put), t_olp 49/0, t_opf_host 23/0 (the fixture's Monday weekly expired: the test moved it to G3MF7; new: the fit drops " · word", the status fit), MinGW C++17 / C++14: 0 errors / 0 warnings in the plugin files (the SDK's own MSVC types are the only MinGW errors, as always).

## lsOptionsProfile 2.3.0 / OptLeftLogic 1.3.0 (+ lsHodLod 2.70.2, lra.mbo_onedrive 1.4.3) - put support on the right strike (2026-12-21)
Rassul 09:09 "my concern are the three things that help in establishing put support strength and bullish reinforcement ... you need to confirm and independently review whether you have used the menthorq and rithmic data correctly"; 09:14 "also you need to check for memory leaks, code efficiency etc.."; 09:41 "go and fix . also what is this". Independent review: scratchpad/rev_data/REVIEW-DATA.md. Mockups: outputs/fix230/ (fix1_put_support.png, fix23_read_lines.png, options-read-fixes.html).

### What the review found on GC 12-21 7:42 (and what was checked again here)
- PS on the wrong strike: the dealer file's SYMBOL comes from the hand-kept irt_symbols.json (still GCEZ26 / EPZ26 / ... since the November roll) while MenthorQ's GC1! data and the chart are both Feb (MenthorQ PRICE 3653.70 at 7:38 v the GCG7 board 3653.83). The label mismatch made the profile measure a "contract offset" from bar timing (-2.5 = half a gold strike): every strike was drawn 2.5 low, 3655 (136 OI) became PS while the 3650 put wall (1,684 OI, 11x) was never a candidate (the search stopped 0.25 ATR past the wave), and the read's key strike sat exactly between two board strikes.
- IV: during the pullback (7:15-7:30) IV did not fall on any strike (ATM 28.7 -> 29.4); in the 7:30-7:31 minute every strike dropped 1.5-2 points at once (calls and puts both cheapened, so not stale quotes). Neither his calendar nor the public calendars checked list a 7:30 release today; the cause is not confirmed. Fixed-strike IV also adds a skew roll-down as price moves to the strike.
- Flow: the read looked at one put strike and the 3 nearest calls; the whole board 7:15-7:42 was puts sold 178 v 4 (130 in the 3620 put, three prints 7:38-7:39) and calls sold 73 v 16 (out-of-the-money calls sold 68 v 12) - net dealer hedging about +9 futures, about 0.5% of the futures traded. The 8:30 mockup's "Calls: 4 traded" used the 7:49 futures to pick the strikes (harness bug); live it would read "Calls: 18 traded ?".
- Expiry: today's board holds about 3% of the 3650 put open interest; most is in the Dec 28 and Jan 26 gold options.
- Code: no leaks or sanitizer reports; memory bounded (about 5 MB per chart per day); makeRead 89-254 us a second.

### Done in 2.3.0 (fix 1 + fix 5)
- OptionsProfile.cpp: dl::offsetFor gets the file's expected move (a gap under 1/4 EM = timing noise = 0; a real roll spread stays); the chart / board futures difference the same way, so the read's key strike is the PS badge's own strike; a chart symbol change (the roll) resets the chart's state (and clears its LRA_OPC_); the column's rectangle on the banner board (LRA_OPC_) for lsHodLod.
- OptLeftLogic 1.3.0: the strikes and the PS / CR search reach max(0.25 ATR, one strike step) past the wave (GC: 5 points), so a wall just under the wave's start is a candidate. On the 12-18 fixture PS moves from 3660 (885 put interest) to 3650 (2,694, 3.3 under the wave's start).
- OptFlowLogic 1.2.0 (unreleased): the flow file read 512 KB a pass (was 4 MB in one pass at chart load).
- lsHodLod 2.70.2: the HOD? / LOD? "called" marker keeps off the Options column (beside the candle, or no box) - it sat on the Options header at 9:41.
- lra.mbo_onedrive 1.4.3: C:\LRA-Data\optstream day folders older than the newest 20 and lsFlexLevels\OptStream-old files older than 14 days MOVE to OneDrive\LRA-Data\optstream (verified, never deleted; nightly, never Mon-Fri 08:15-15:15).
- Not changed: irt_symbols.json (the 1/4 EM rule makes the stale label harmless here; Limit Profile already used it). LiqProfile's own offset has the same gap but its PS / CR are off (LQC_OPT_ON false).
- Fixes 2 + 3 (Rassul 10:00 "can you check online and see if you are doing things correctly and once confirmed build and finish this") - OptFlowLogic 1.3.0:
  - Checked online first: MenthorQ's own Put Support / Call Resistance are the strikes with the biggest net put / call gamma across all expirations incl. 0DTE (menthorq.com/guide/key-gamma-levels) - on 12-21 the same 3650 strike as the put open interest; SpotGamma's HIRO sums each option trade's delta notional as the dealers' hedging (the futures line); Savickas & Wilson (JFQA 2003): the quote rule signs about 83% of option trades right (87% without complex / package trades), Lee-Ready 80%, tick 59% - the reader's quote rule + midpoint unknown + package filter; Unusual Whales net flow: calls at the ask add, at the bid subtract, the mid is not counted; moontowermeta "sticky vs floating strike": a single strike's IV changes as spot moves along the skew, so the fear read uses the at-the-money (floating, VIX-style) level and flags a parallel one-minute step of every strike as a jump.
  - Line 1: IV AT THE MONEY (the two strikes around the futures, distance-weighted), first minute since the extreme v the last; floors as 1.2.0 (2%, 2 ticks / the smaller vega, 2.5x its own 60-minute noise); grey "IV a > b% · data h:mm ?" when a scheduled release (lsFlexLevels\LRA-Calendar-ALL.csv, the Event Calendar's file) falls inside the window, grey "· jump h:mm ?" when one-minute steps with 80%+ of the 4 strikes around the money moving the same way by 1 vol point+ (and past the noise) make half the move or more.
  - Lines 2 / 3: bands - up wave puts from the PS strike down one expected move (MenthorQ's EM; none = 10 strike steps), out-of-the-money calls from the futures up one EM (membership at the print's minute); down wave calls from CR up, OTM puts down. Text "Puts sold 158 v 2 · +18 fut ?": the dealers' futures = sum of (bought - sold) x |Black-76 delta| at the print's minute with that minute's at-the-money IV (customers buy calls / sell puts -> dealers buy futures). Grey for under 10 sided, under 3 prints ("· 2 prints"), one block ("· block"), under 1.5x. The pace word (Building / Steady / Fading) is gone - the futures number took its place.
  - Line 4: "Net: dealers +9 fut (0.5%) ?" - both bands, and the share of the futures traded since the extreme candle (the chart's bar volumes); green / red at 2%+ (a guess until the study measures it), else grey.
  - Ready line: "Ready · 0DTE · est." (days to the board's expiry, 0-9; 10+ keeps "live 1s").
  - Real GC 12-21 file through the plugin's own code: 7:29 "IV rising 28.7 > 29.3% ?" red, "Puts: 15 traded ?", "Calls: 20 traded ?"; 7:42 "IV 28.7 > 27.0% · jump 7:31 ?" grey, "Puts sold 158 v 2 · +18 fut ?" green, "Calls sold 70 v 13 · -13 fut ?" red.
  - Not done (needs him): a second R|Trader board on the expiry that holds the PS open interest (GC: the Dec 28 options) - until then the Ready line says 0DTE.
  - Tests: t_ofl 295/0 (new: the one-minute jump, a steady drop, a release in the window, the calendar parse, the bands with their dealer futures, the net and its share, a down wave), t_olp 53/0, t_opf_host 32/0 (the net line drawn and in the status), MinGW 0 / 0.

### Tests
- t_olp 53/0 (new: one strike step past the wave, the GC 12-21 case with offset 0 and -2.5), t_ofl 279/0, t_opf_host 30/0 (new: stale label + 2.5 gap -> offset 0, board gap 0, key strike = PS strike 3675; the roll resets; LRA_OPC_ published and cleared), MinGW C++17 / C++14 0 / 0 in the plugin files.
- tests_hodlod: t_hl2702 6/0 (the marker goes beside the candle off the column; no box when nowhere is clear; the host reads LRA_OPC_ only for that call), t_hl2700 20/0; MinGW HodLod.cpp 0 / 0.
- analytics/test_mbo_onedrive_143.py ALL PASS (dry run, 5 oldest days + an old file moved, content intact, newest 20 stay, second run idle, never in trading hours); test_mbo_fix_1026 passes.

### Put support between the 38.2% and the Rly's start (OptLeftLogic 1.3.0, 2026-12-21 10:10-10:31 CT)
Rassul 10:14 "it should be at or below the 38% , so are you looking for the most put interest (oi +vol today ) at or below 38% ?", 10:16 "i would not let it go below the rly because it would mean the rly failed", 10:18 "B", 10:19 "so basically put support is the most put interest from 38 to 100% of the rly right?", 10:26 "the bottom line is for you to identify large put interest in the retracement zone correctly", 10:28 "add the ratio in the PS badge", 10:31 "put the ratio below the PS badge".
- PS = the strike with the most put interest (open interest + today's volume, all expiries, MenthorQ) between the 38.2% retracement (+ 0.1 ATR) and the Rly's start, at / below price; it steps down as price trades under it; when price is under the last strike in the range, PS stays until a 3-minute candle closes below it, then it is removed; never under the start. Down wave mirrored (CR).
- The ratio (the key strike's interest against the median strike's) is drawn under the badge in the badge's colour ("1.3x"), when the rows are 26 px+ apart. KEY_MIN_X = 0 (no minimum yet - the 1.0x / 1.5x choice is his).

## OptFlowLogic 1.4.0 + LRA OptStream reader 1.4.0 (G / V lines) + lra.iv_pullback 1.0.0 - line 1 = fear (2026-12-21)
Rassul 10:43 "how do other platforms do it to guage fear? what to practitioners recommend?", 10:46 "thats fine , does that make logical sense and does that match the multiple pullbacks that worked?", 10:57 "ok", 10:58 "so you are calculating this data from rithmic right ?", 10:59 "you have the iv for every put and call from righmic", 11:01 "yes".

### What practitioners use (checked online 10:43)
- VIX / GVZ / VIX1D: a strip of out-of-the-money options around price at constant maturity - it moves with price (a fixed strike's IV slides along the skew as price comes to it; SpotGamma uses fixed-strike vol for position P&L, not as a fear gauge).
- Skew / risk reversal: downside puts against upside calls; less negative = less downside fear.

### Line 1 now
- "IV 29.0>29.8 · skew 1.7>2.2 ?": the IV LEVEL = the average IV of the 7 strikes nearest the futures (each on its out-of-the-money side, the other side by parity when that has no quote); the SKEW = the IV at the futures - 0.5% minus at + 0.5% (straight line between the nearest strikes with an IV, 8 out at most). The extreme's minute (the futures' high / low in the extreme bar's 3 minutes - the IRT bar time is its end) against the newest complete minute.
- Up wave: green when both are flat (0.3 points or less) or falling, red when both rise, grey mixed. Down wave mirrored: fear flat or rising in the bounce = red (bearish), both falling = green.
- Not used: a strike whose quotes have not changed for 30 minutes; an option worth under 5 option ticks over its intrinsic value (its IV is rounding - 6E's 0DTE grid: a true 11.0 read 8.7). Under 5 usable strikes: "IV: no quotes near price ?". The last 45 minutes before the expiry: "IV: expiring".
- Gone: the at-the-money pair, the jump / release greying ("a sudden drop counts"), the 60-minute noise floor, "quotes lagging" (a quote that moves less than a reprice at the old IV IS the IV moving - it greyed exactly the green cases). A release inside the window is shown in the status file only ("release in the window h:mm").
- Status file: READ line + ",IV level a>b,skew c>d,IV minutes h:mm>h:mm,release in the window ..."; FLOW line + ",V n".

### Measured before building (12-21, 7 markets, Sunday 23:33 - 10:46, 63 decided pullbacks to the 38.2%)
- Green held 15 of 25 (60%), grey 9 of 22 (41%), red 2 of 6 (33%); all 31 of 63 (49%). IV level alone: rising 33%, flat 65%, falling 50%. Skew alone: no difference.
- Not proven: buy pullbacks alone green 5 of 11; the two halves of the night disagree; mostly overnight waves (5 boards stopped at 8:38). The "?" stays.
- Gold 12-21: the 7:15 high, the 38.2% touched at 7:21 - IV 29.0 > 29.8, skew 1.7 > 2.2 = red; it broke the start at 7:45 and fell to 3633.

### Rithmic's own IV and delta (reader 1.4.0)
- The board's "Option Delta" / "Implied Volatility" columns (one IV per strike, the call's and put's the same) go to the stream file as G lines after each S line and to the flow file as V lines (minute median, on change). In the saved 12-20 workbooks Rithmic's IV is within 0.1-0.3 points of the IV from the midpoints, but smoothed; whether it moves live is what the V lines show. The plugin skips G lines (parse ignores them) and counts V lines; nothing reads them yet.
- lra.iv_pullback reports per day file how often Rithmic's IV moved and how its minute moves track ours (correlation). If it moves with the market, line 1 switches to Rithmic's IV.

### lra.iv_pullback 1.0.0 (nightly part, analytics/lra/iv_pullback.py)
- Every day's flow files (lsFlexLevels, OptStream-old, OneDrive\LRA-Data\optstream\old): the futures waves (ZigZag 2 x ATR(13) of 3-minute bars, 4+ ATR), the first touch of the 38.2%, HELD / BROKE, line 1's read at the touch (the same code as the plugin - the 7:12 / 7:21 gold numbers are checked in both tests). Cases kept in data\pullback_read\iv_cases.csv; iv_summary.json; research-artifacts\setups\IV-PULLBACK.md. PROVEN needs 20+ a side and the same direction on both halves of the sessions (5+ a side in each); until then LEARNING and the "?" stays.

### The second review (scratchpad/rev230/REVIEW-230.md) - what was done
- S1 / F9: the net line stays grey ("?") until the nightly study calibrates a share per market - one print or block coloured it, and the 2% was a guess. NET_TONE_SHARE removed; the share still shows.
- F1: a band line whose count verdict and dealer futures disagree in sign ("Calls bought 15 v 8 · -1 fut") is grey.
- F2 / F3 / F4 / F5 / F6: gone with the new line 1 (no jump detector, no at-the-money pair, no release greying; two minutes read a pass, cached).
- F7: lsHodLod 2.70.2 erases only the column rectangle after the marker (the marker's own box stays a block); t_hl2702 7/0.
- F8: the quarter-expected-move noise rule for the MenthorQ offset only on GC / ES / NQ (CL's 0.30 roll spread is under a quarter of its EM).
- M1 net line at most 32 characters (the share goes first); M2 the IV cache capped at 30,000 (the oldest minutes go); M4 the fallback key strike pads max(0.25 ATR, one strike step) as OptLeftLogic; M6 a symbol change clears all three banner keys; M9 lra.mbo_onedrive moves the real optstream folders only for the real OneDrive root (test added).
- Not done: M3 (delta at the ATM IV for every strike - small), M5 / M7 / M8 / M10 (minor, listed), the stale irt_symbols.json at the source (dealer_irt.py; bridge code, after hours).

### Tests
- t_ofl 313/0 (+ the net grey with one print / at 2.9%, F1 grey); earlier: t_ofl 311/0 (new: the strip = the level and the two prices = the skew; green / red / grey up and down; a one-minute drop counts; flat = green for a buy, red for a sell; a release keeps the colour; 30-minute stale quotes; 45 minutes to expiry; the 32-character fit; 6E's far strikes left out; the start = the minute of the extreme bar's high / low; parity with the scorer on 12-21 gold 7:12 / 7:21 and the cache), t_olp 64/0, t_opf_host 32/0; MinGW C++17 / C++14 0 / 0.
- Reader: test_reader_140g ALL PASS (G lines from the saved ES board: 7370 delta 0.5144 / IV 0.093729; END unchanged; V lines = the minute's median, written on change; no columns = no G lines), test_reader / _140 / _flow / _131 / _log / _main / _mock pass.
- analytics/lra/test_iv_pullback.py ALL PASS.

### Not verified - needs his IRT
- Line 1 on the live charts after the restart; the reader restarted (G / V lines in the files).

### After the independent review of line 1 (scratchpad/rev232/REVIEW-232.md, 2026-12-21 ~11:30) - what was done
Rassul 11:31 "remove the first line and move the rest up and put the ready dot next to the header", 11:33 "while you are doing this ..." (go on the fixes), 11:24 "where is the verdict", 11:38 "update to PS Not Reinforced".
- S2 FIXED STRIKES: the 7 strikes nearest the futures at the wave's extreme are read again now; the level = their median IV then / now, the change = the median of each strike's own change; the skew at the start's fixed prices (futures then -/+ 0.5%). The moving strip measured price sliding along the skew (NQ -5 points per 1% move, NG +4, ES -2).
- S3 QUOTES: each strike's IV = the call's and the put's averaged when both are usable (NG differed by 5 points, CL by 1.2 - one side alone jumped the level when the futures crossed a strike); a side out of price order with its neighbour strikes is dropped (CL 00:37: IV 58.7).
- The flat band per measure = max(0.3 points, 2.5 x its median one-minute change over the last 30 minutes) - 0.3 sat inside the noise on CL / NG / GC / HG; shown in the status file ("flat bands a / b").
- The start: the extreme bar's own minutes (bar END m0: m0-3 .. m0-1; 2.3.0 draft took m0 too). The cache knows the option tick it was made with.
- "IV: too few strikes ?" when under 5 strikes have a usable IV (6E's 0DTE board always: 2-3 strikes worth 5+ ticks).
- THE VERDICT (line 1 now, "Line 0"): "PS Reinforced 3/3 ?" green when fear, the puts and the calls all back the buy, "PS Not Reinforced ?" red when any is against it, "PS Partly n/3 ?" grey otherwise; down wave "CR ..." mirrored. The net line left the panel (status file only).
- The header: the "Ready ..." line is gone; the dot sits left of "Options" (green ready, amber not); when not ready one line says what to fix.
- Scorer (lra.iv_pullback): the same fixed-strike read (150 random minute pairs in 6 markets: C++ = Python, 0 mismatches); pullbacks picked with no look-ahead (a CONFIRMED swing low, the running high, the first 38.2% touch after the low was confirmed; another touch after a new high); PROVEN needs a one-sided z of 2.33+ too (S1: without it random reads passed 1 night in 4); a file still on disk is scored again with the current version; a frozen futures feed is reported, not a crash.
- RESULT on 12-21 after the fixes (64 pullbacks, 7 markets): the read backs the trade 19 of 37 held (51%), grey / against 7 of 14 (50%), z 0.09 - NO EDGE YET. The earlier 60 / 41 / 33% came mostly from price itself (a falling price raises a moving strip: "red" then meant "still falling"). Gold 12-21: 7:21 grey (level +0.55 over its 0.42 band, skew -1.0); at 7:42 green (every strike dropped at 7:31) - and it broke at 7:45.
- Tests: t_ofl 326/0 (new: fixed strikes 3665..3680 at 7:12, the 7:21 numbers = the scorer, the bands, out-of-order call dropped, the tick-keyed cache, 6E without / with the tick test 6 / 0, the verdict), t_olp 66/0 (no status line when ready, the dot by the title), t_opf_host 32/0 (the verdict drawn first, no Ready / Net lines); MinGW C++17 / C++14 0 / 0; test_iv_pullback ALL PASS.

### The size word, the writing line, declining IV (2026-12-21 11:44-12:08)
Rassul 11:44 "so how do you know if there was aggressive selling of puts ?", 11:45 "how do you determine if there was put writing ?", 11:48 "look for put support at strikes where volume > OI and the line that says puts sold", 11:50 "go to the ratio (eg heavy 3.2x) and writing text.. show mockup", 11:56 "move PS writing likely under PS Reinforced and put a slight gray seperator below between it and IV line", 12:07 "dont we need declining iv ?", 12:08 "the question is whether you are getting iv correctly from rithmic".
- Lines 2 / 3: "Puts sold 157 · V.Heavy 25x ?" - the leading side's contracts per minute since the extreme against the 60 minutes before it on the same band (10+ contracts there, else "Puts sold 157 v 15 ?"); Light under 1.5x, Mod 1.5-3x, Heavy 3-4x, V.Heavy 4x+; the dealers' futures and the paces go to the status file (",key futures ..., key pace ...").
- The writing line under the verdict: "PS writing likely · vol 1.6x OI ?" (green) when the PS strike's put volume today is over its open interest (MenthorQ, all expiries) and the puts line is green; "PS vol 0.1x OI · no writing ?" / "· not sold ?" grey otherwise; "vol new" with no open interest before today; down wave "CR ..." with the calls (red). Then a thin grey rule (HeadRead.sepAfter), then IV / puts / calls.
- Line 1 colour: green only when fear DECLINES (the level falls past its band, the skew does not rise past its), red when it rises, flat / mixed grey - for either wave (a buy is backed by green, a sell by red). On 12-21 (64 pullbacks): falling 6 of 11 held, flat 14 of 29, rising 6 of 12 - not decided.
- Gold 12-21 through the plugin's own code: 7:22 "PS Partly 0/3 ?" / "PS vol 0.1x OI · no writing ?"; 7:43 "PS Not Reinforced ?" (puts sold V.Heavy 25x, IV 28.8>26.9, calls sold V.Heavy 6.7x) - broke at 7:45.
- Tests: t_ofl 330/0 (the size against the hour before 11x / 3.6x, the words, declining-only green), t_olp 71/0 (the writing texts, the rule under the writing line), t_opf_host 32/0; MinGW 0 / 0.

### The CR test / PS test line (2026-12-21 12:49-13:20)
Rassul 12:48 "do you also do reads now for call resistance ?", 12:49 "for example when price was going to this level , it was tagging CR and i think there was call writing there at the time, you can check", 12:55 "yes" (to the CR test line, about 45 min / $6).
- The read already mirrored for a down wave (CR verdict, "CR writing likely", calls at CR, puts near the money). What was missing: whether CR is holding when an UP wave reaches it (and the mirror, PS at the bottom of a down wave).
- The test strike (OptLeftLogic Out::test): the most call interest (up wave) / put interest (down wave) from 0.25 ATR past the extreme to 1 ATR short of it (up: [high - 0.25 ATR, high + 1 ATR]). A strike price went past by more than 0.25 ATR was broken, not tested (ES 12-21 9:59: 7425 under a 7430.9 high).
- The line (OptFlowLogic testLine, the last line of the read): the options at that strike counted only in the minutes the futures were within 1 ATR of it (from an hour before the extreme): up wave calls - sold = red (writers capping: the rally may stop there), bought = green (it may break); down wave puts - sold = green (the floor holds), bought = red. Size = the leading side's contracts per in-reach minute against the strike's pace over the hour before the first in-reach minute. "CR 3650 sold 40 · Heavy 3.2x ?", "CR 3650: 6 traded ?" (under 10: grey), no line until price comes within reach. Not part of the verdict (the verdict is the pullback's).
- The status file READ line: ",test <text> strike <k> from <time> in-reach min <n> pace <x>".
- Real data 12-21 (the plugin's own code): ES 9:59 top 7430.9 -> "CR 7430 sold 105 v 80 · block ?" grey (price fell to 7394); NQ 10:35 low 28027 -> "PS 28020 bought 30 · Mod 2.2x ?" red (broke at 11:14, 28004.6); GC: single-strike 0DTE prints are thin (3665 at the 7:12 top: 1 contract) - mostly grey on GC. His 9:54 / 10:09 GC tags of 3650 could not be checked: the GC board stopped streaming at 8:38 (MenthorQ: 3650 calls 405 today v 798 OI = 0.5x, +39 in 9:44-10:14; 3645 calls 242 v 83 OI = 2.9x, +49).
- Heavy put buying at a low can also be capitulation (ES 9:11: "PS 7390 bought 94 · 3.6x" red, then +40 points) - "?" until the nightly scores it per market.
- Tests: t_ofl 345/0 (sold / bought both waves, in-reach counting only at the strike, 20 in-reach minutes, pace 18x, never in reach = no line, under 10 = grey, bad inputs, 5-digit strike fits 32), t_olp 76/0 (3665 at the 3665.5 / 3663.2 highs, none at 3667.0, PS 3650 at the 3651.1 low, none at 3649.4), t_opf_host 33/0 (the status test field); MinGW C++17 / C++14 0 / 0.
- Not verified - needs his IRT and a streaming GC board.

### After the independent review REVIEW-233 (scratchpad/rev233/REVIEW-233.md, 2026-12-21 ~13:15) - what was done
- S1 the test line's size: the strike's sided contracts per in-reach minute against ANY board strike's per in-reach minute over the 3 hours before (30+ strike-minutes, 10+ contracts) - the hour-before pace of the same strike (mostly out of reach) read a plain ES arrival "Heavy 3.4x". Null run on the 12-21 arrivals (probe2): ES median 1.4x (was 3.4x), GC 1.2x. The size words still need the nightly null per market before the "?" goes.
- S2 / M1: reader (see optstream_reader.py 1.4.0 notes) - no F / M / V lines from a frozen sheet; gap rises written U "gap".
- M2 the IV band: 2.5 x the one-minute noise x sqrt(minutes since the start, at most 16); the noise from the 30 minutes before the newest minute whatever the start. The GC 7:12 -> 7:21 bands 0.83 / 1.16 (were 0.42 / 0.3) = the scorer (iv_pullback mirrored).
- M3 the test strike: the CR (up) / PS (down) badge when it lies in the test window, else the most interest there over EVERY dealer strike (not only the rows) and the line says "Top" / "Low" instead of "CR" / "PS".
- M4 no OI snapshot: no writing line.
- M5 a line is coloured only when its leading side has 10+ contracts (GC 9 calls bought had turned the verdict); m3 no size word in the first 3 minutes.
- Not done (minor, listed in the review): one failing board backs off all boards (m1), the 60-minute baseline before the session open (m4), "Partly 0/3" with nothing measured (m5), makeRead rescans since the extreme each second (m6: under 1 ms), nearestStrike on NQ's mixed grid with an offset (m8), scorer parity (a) rounding, (b)(c) fallback minutes, (e) the ATR floor's whole-file median.
- Tests: t_ofl 348/0, t_olp 79/0, t_opf_host 33/0; reader 10 suites ALL PASS (new test_reader_140c: frozen sheet, gap); test_iv_pullback ALL PASS; MinGW C++17 / C++14 0 / 0.
