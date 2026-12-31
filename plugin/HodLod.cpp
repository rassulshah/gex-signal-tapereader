/********************************************************************************
 *  HodLod.cpp  --  Investor/RT RTX extension  lsHodLod  (1.0.0, 2026-10-09; 1.1.8 2026-10-12: the day's first IN call ledger; 1.1.9: "called h:mm", "Range used")
 *  2.70.6 (2026-12-24 18:32 CT "switch positions", Rassul, screenshot with the two sections circled): in the HOD / LOD box the Day / Favorite section (the
 *         last 5 days) and the Hod / Lod Times section (with the HOD / LOD swept table) change places: Stops | Exp. / Act. | Day / Favorite | Hod / Lod Times.
 *         Nothing inside a section changes; the box keeps its size and place; tests_hodlod/t_hl2706.cpp.
 *  2.46.1 (2026-11-25 17:00 CT, Rassul 2026-11-25 16:46-17:00 CT "high volume rejection from an attempted break of a level", both sides (LevelMarks 1.25.0)): VOB(T) WATCH = the nearest untouched major levels, any kind; TESTING "Bk / VOB(T)".
 *  2.46.0 (2026-11-25 14:29 CT, Rassul 2026-11-25 14:28-14:29 CT "relabel sweep to VOB (volume off the bottom) and VOT (Volume off the top)"): the Level line says VOB / VOT ("VOB: CWL", "VOB(T) WATCH: ...", "TESTING: ONL Bk / VOB"); the voice says "E S, V O B, C W L." (new clips lsFlexLevels\Voice\vob-<MKT>-<LV>.wav / vot-<MKT>-<LV>.wav; the old sw-*.wav clips stay).
 *  2.45.1 (2026-11-25 13:12 CT, Rassul "bearish sweeps use highs and bullish sweeps use lows"): SWEEP WATCH names only highs above price, lows below.
 *  2.45.0 (2026-11-25, Rassul 11:41 CT "update the level line to look for potential sweep levels", 11:47 "rename to Sweep Watch also . go"; mockup
 *         watch-sweep-levels-mockup.html): SWEEP WATCH. The Now line's level badge reads "SWEEP WATCH: <lv> ..." and its Next levels are only major
 *         levels not yet traded through in the current session part (day = since the RTH opening candle, as LevelMarks 1.22.0; overnight = since
 *         the session start); a side with none stays empty. TESTING / BREAK / SWEEP / BkTst WATCH unchanged. NowLevels 1.5.0, tests_hodlod/t_hl2450.cpp.
 *  2.43.0 (2026-11-22 19:36 CT, Rassul 19:10 "i need to simplify the display and only keep the now line"; 19:36 "1. yes. 2. no go" = the spoken alerts stay
 *         on, no version number on the line; mockup now-line-mockup.html): NOW LINE ONLY. The box (SW / COB rows, session line, 1st / 2nd extreme
 *         table, note rows) and the Options line (with its regime pill / 0DTE tag) are no longer DRAWN (HodLodLogic.h HL_BOX_DRAW /
 *         HL_OPTIONS_LINE_DRAW = false; true brings each back). The box is still laid out for its SPOT: the Now line sits centred on that spot with
 *         its bottom edge on the box's bottom edge (hl::nowSpot, tests_hodlod/t_hl2430.cpp). Nothing else changes: every value is still computed
 *         and written (status, reads, the gamma record), the spoken sweep / Cob alerts, the projection (laid out with no table in its way, as Show
 *         table off), the LOD? / HOD? marker and the HOD / LOD confirm pills. Status line DISPLAY.
 *  2.42.4 (2026-11-20 17:22 CT): the COB row = one tag per Cob wave (TopSignals 1.2.2)
 *  2.42.3 (2026-11-20 17:10 CT): the SW / COB rows show the session of the chart's last candle (after the close and over the weekend: the last session), not the PC clock's
 *  2.42.2 (2026-11-20 16:51 CT, Rassul "get rid of that rule. keep all sweeps of the session"): the SW / COB rows show every sweep / Cob of the session, newest left (no 60-min expiry)
 *  2.42.1 (2026-11-20 14:30 CT): SweepVoice 1.1.2 - speaks the renamed sweep levels 1hH / 1hL / PhrH / PhrL (lsRevRead 0.21.6)
 *  2.42.0 (2026-11-20 14:13 CT, Rassul 13:22 "two signal rows ... sweep row should have strength like 99", 13:36 "perfect"): the signal line becomes TWO rows - SW (top) and
 *         COB - every market's sweeps / Cobs of the last 60 min, newest first, chips "NQ 1:00 PHH (arrow) 38" (HodLodTop 1.2.0, TopSignals 1.2.0)
 *  2.41.4 (2026-11-20 13:40 CT, Rassul "how come i cant hear signals"): SweepVoice 1.1.1 - a sweep is still spoken when it reaches the file up to 15 min after its candle (was 5 min)
 *  2.41.3 (2026-11-20 12:22 CT, Rassul "yes range instead is good. yes cob and all market sweep voice alerts"): the right pill = "Range 133%"
 *         (RTH range so far / ADR, grey under 100%, gold from 100%) in place of the Range Day pill; every chart speaks EVERY market's sweeps and
 *         Cobs once (SweepVoice 1.1.0 offerCob, clips cob-<MKT>-<up|down>.wav).
 *  2.41.2 (2026-11-20 12:04 CT, Rassul "lets only keep cob and sweeps because of the limited room"): no BkTst tags on the signal line.
 *  2.41.1 (2026-11-20 11:58 CT, Rassul "shorten the strip to the vertical price line so it doesnt overlap the delta profile"): the box runs
 *         to the last candle's right edge, not to the price axis.
 *  2.41.0 (2026-11-20 10:53 CT, Rassul "lets go with A", mockup hodlod-box-wide-mockup.html A): no BUY AT / SELL AT sections in the box
 *         (the Today Plan stays in the MQ Reader); one SESSION section across - Exp / Act, the 1st-extreme table right of them (2 rows shorter);
 *         the box starts at the pane's left edge (10:32 "it should be aligned to the left": the ColumnBoard left keep-out is not applied).
 *  2.40.0 (2026-11-20 09:43 CT, Rassul "this looks good. build"; mockup hodlod-box-plan-mockup.html): inside the HOD / LOD box the LOD SWEEPS
 *         section (left) is now BUY AT \xB7 3-HOUR SUPPORT and HOD SWEEPS (right) SELL AT \xB7 3-HOUR RESISTANCE = the MQ Reader's TODAY PLAN
 *         for this market (his Reader 09:33: ES "S1 7,105  PS0+PS  NEAR  T1 7,150.00", sell "-"). Same sources as the Reader: lsCobSignal's
 *         CobSignal.status-<MKT>-180.txt HTFNOW (3-hour R1 / R2 / S1 / S2, standing, swing) + the Reader's state.json (price, expected move,
 *         ladder, time); same rules (TodayPlan.h 1.0.0). Header strip (green / red title, the plan time right), Level | At (grey tags) |
 *         NEAR / SPRING / UPTHRUST chip | Target "T1 7,150.00"; empty side "-". SESSION section, signal / info / Level / Options lines
 *         unchanged; the box is shorter (bottom edge docked as before). The sweep rows are still built and written (SWROW lines) for the
 *         bridge's sweep odds, not drawn. Status: TODAY_PLAN line. No settings change.
 *  2.39.1 (2026-11-20 09:32 CT, Rassul "the gamma badge should be more aligned to the left so you will have more space for the options line and fix the arrows because they are overlapping"):
 *         the regime pill + "0DTE Exp 3:00 PM" at the FAR LEFT of the gamma row (the box's left edge); the gamma line (badge | G V C | Next)
 *         stays centred and moves right only as far as needed to stay clear of the pill; narrow: 0DTE, setups, Next, G V C, regime word,
 *         pill. Arrows: each in its own slot (4 px | 9 px ink | 4 px) counted in the measured width; the Now / gamma line text drawn CENTRED
 *         in its measured box (textIn) - IRT's left-justified text sits ~4 px right of rect.left and ran into the arrows. GammaLine 1.1.0,
 *         NowLevels 1.3.1. No settings change.
 *  2.39.0 (2026-11-20 07:45 CT, Rassul approved "build"; mockups gamma-line-mockup.html + hodlod-new-box-mockup.html): the GAMMA line
 *         between the Now line (unchanged, now one row up) and the HOD / LOD box, both centred over the box: the regime pill (moved from the
 *         Now row: "-GAMMA \xB7 Trending \xB7 Bk / BkTst" / "+GAMMA \xB7 Range \xB7 Sw / Cob") | GAMMA WATCH / TESTING (gold) / BREAK / SWEEP
 *         (red / green, decided at the 3-min close) at the significant MenthorQ intraday strikes (|% of the biggest| >= 50 from
 *         GammaProfile-MQ-<MKT>.csv, names PS / CR / HVL / GW / CW / PW from the book + LRA-GexNodes, else the price) | G V C (gamma pressure
 *         from the book's strike-weighted gamma x the move vs its 20-candle normal; V / C dashes until OptFlow-<MKT>.csv exists) | Next.
 *         "0DTE Exp 3:00 PM" at the row's far left. Narrow pane: 0DTE, Next, G V C, the pill's setups, its regime word drop in that order;
 *         the badge stays. Stale / missing book = no gamma line (the pill + 0DTE stay on the Now row as 2.37.x). Each closed candle is decided
 *         once and appended to lsFlexLevels\HodLod\GammaLine-<MKT>-<spb>s-<session>.csv (WATCH / TESTING / BREAK / SWEEP, strike, pressure
 *         ratio) for the nightly scoring; redrawn from that file after a restart (no repaint). GammaLine.h 1.0.0.
 *  2.38.0 (2026-11-20 06:04 CT, Rassul "ok lets do this", mockup now-box-levels-mockup.html gold PROPOSED 06:02 rows): the Now line adds ONE
 *         short liquidity phrase for the level its badge names ("Bids holding", "ALO bids leaving"), from lsLimitProfile 2.68.0's
 *         lsFlexLevels\DealerProfile\levelliq-<MKT>-<spb>.txt - only the states that passed the Limit Profile's scoring (shown = 1; on
 *         2026-11-20 that is H = "holding" only); grey label, the word green / red by who it helps; a file older than 2 min / missing / other
 *         market = no phrase; on a narrow pane the phrase drops first (NowLevels.h 1.3.0).
 *  2.37.2 (2026-11-19 22:53 CT, Rassul, screenshot of NQ at 10:51 PM still showing "NQ Sw PFL 5:39": "remove signals after an hour"):
 *         the SIGNAL line (Cob | Sw | BkTst) shows a tag only for 60 minutes after its candle (59 min shows, 60 min is gone), aged on
 *         the chart's newest bar time (the last closed bar's end), the PC clock only when no bar time is known (TopSignals.h 1.1.0).
 *         Expired tags go; an empty group leaves its third empty; with all three empty the line stays (empty), the box keeps its height.
 *         + (23:02 CT, Rassul, NQ "SWEEP: PHL" while the forming candle only traded at PHL: "why does it say sweep when there is no sweep
 *         yet, its interacting with the level so its just testing it until there is a break or a sweep") the Now line (NowLevels.h 1.2.0):
 *         the forming candle at / through a watched level = gold "TESTING: <level> Bk / Sw" (no side); BREAK / SWEEP only at the candle's
 *         close from the chart's own marks on it (Bk + BO candle rule / Sw strength 10+ in the right colour), red / green, until the next
 *         close; no mark = back to WATCH. TESTING <level> BkTst (Tst rules) unchanged and first.
 *  2.37.1 (2026-11-19 22:35 CT, Rassul approved, his wording, mockup gamma-tag-mockup.html rows "YOUR IDEA, once the forward test
 *         proves it", shown WITHOUT "?"): the gamma pill at the far left of the Now row carries a label inside it - "-GAMMA \xB7 Trending \xB7
 *         Bk / BkTst" (red) / "+GAMMA \xB7 Range \xB7 Sw / Cob" (green); "0DTE Exp 3:00 PM" follows as before. Narrow pane: the expiry drops
 *         first, then the setups part, then " \xB7 Trending" / " \xB7 Range"; the +/-GAMMA word stays; the Now line is never covered
 *         (HodLodTop.h 1.1.0 gammaTag / nowLeftTag). NOW_ROW status line names the form drawn.
 *         + (22:42 CT, Rassul "how can you have a BkTst Rev when you are testing a level?") the Now line's TESTING badge no longer names the
 *         Rev (it has not printed yet): "TESTING: <level> BkTst <arrow>" (no Rev, no middle dot); WATCH stays "WATCH: <level> BkTst Rev
 *         <arrow>" (NowLevels.h 1.1.0). + (22:46 CT "after it breaks, and continues, you can then have the test of the level after it has the
 *         minimum required retracement") TESTING follows the chart's Tst rules: after a Bk with its FT, overlapping the Bk candle AND 38.2%..100%
 *         back, not past the Bk candle's extreme, max 2 Tsts per move, void on a close beyond the origin / an opposite Bk; under 38.2% = the
 *         gold WATCH (2.36.0 had dropped the 38.2% minimum). No other change.
 *  2.37.0 (2026-11-19 19:29 CT, Rassul "ok.. do it" on mockup hodlod-new-box-mockup.html; 19:33 "switch positions of sweeps and Cobs"):
 *         THE BOX TOP: line 1 = the SIGNAL line (Cob left | Sw centre | BkTst right, newest first; 11 pt -> 10 pt -> tighter spacing ->
 *         the oldest of the most crowded group drops; HodLodTop.h 1.0.0), line 2 = "ES  Close 4:00 PM | LTD ... | NQ -9%  ES -3% ... Norm?
 *         v2.37.0" (Hrly / 3m / Day removed). The gamma pill and "0DTE Exp 3:00 PM" sit at the far left of the Now row (the Now line stays
 *         centred and is never covered: the expiry goes first, then the pill). SPOKEN SWEEP ALERTS (SweepVoice.h 1.0.0): when a drawn Sw
 *         mark (named key level, strength >= 10, Sw colour) is confirmed at its candle close in RTH, its clip plays once per market + level +
 *         side per session ("NQ, sweep, PDL, up"; lsFlexLevels\Voice\sw-<MKT>-<LV>-<up|down>.wav, PlaySound async, a queue, ONE hub per
 *         DLL so several charts of a market speak once; never for marks already there when the chart started; a missing clip = a short
 *         system sound). Status lines SIGNAL_LINE / NOW_ROW / SWEEP_VOICE.
 *  2.36.0 (2026-11-19 18:35-18:48 CT, Rassul "i want to update the now to be more focused on levels indicating the last level broken,
 *         then next level and if it is looking to tst any level that it already broke", "I dont have that much vertical space, use
 *         horizonal", "empasize watch", "remove now", "get rid of the values, just keep the named levels", "Watch becomes testing when
 *         it is testing"; mockup now-box-levels-mockup.html): THE NOW LEVELS LINE - one line at the old Now box spot (centred above the
 *         table / its Gex strip), NowLevels.h 1.0.0 (SDK-free, tests_hodlod/t_hl2360). ONE badge first, live on the forming candle:
 *         TESTING: <level> · BkTst Rev <arrow> (the pullback trades into a broken level's Bk candle) > BREAK / SWEEP: <level> <arrow>
 *         (the forming candle through a watched level, closing through it / back) > WATCH: <level> · BkTst Rev <arrow> (the move topped,
 *         the pullback heads back toward a broken level) > WATCH: Bk / Sw at <arrow> <level> · <arrow> <level> (the nearest levels).
 *         Only signals at named levels; nothing from a Cob (19:02); no REV state (19:04).
 *         WATCH is gold; REV / TESTING / BREAK / SWEEP red or green by side. Then "Next <arrow> <level>" and "Last Bk <arrow> <level>" (lsRevRead's
 *         wy file, this session) only for levels not already named. Levels = the marks' set + the prior 3 clock hours (no POC / Open /
 *         VWAP / gamma). No numbers. The Last Bk part drops first when the pane is narrow. The 2.34.0 read box stays undrawn.
 *  2.20.0 (2026-11-07, Rassul 11:52 CT "there is a read on top of each chart, that is where i need your guidance explained to me depending
 *         on the situation the market is in ... and can grade yourself"; 12:50 "it cant be more than 3 lines"; 12:51 "build it", mockup v2):
 *         the CHART READ - 3 lines across the top of the price area (ChartRead.h 1.0.0, SDK-free, tests_chartread): L1 situation + what
 *         happened, L2 the action (green buy / red sell: the Cob leg's 50% -> 1.33 target, cancel beyond the origin, size note) or a grey
 *         "Wait", L3 the odds + the read grade. Decided from CLOSED bars at each new bar (no repaint); inputs: this box's day view, the drawn
 *         CoBs (lsFlexLevels\CobSignal-<MKT>-<spb>-live.csv + the ZZO lines of its record) and LRA-ReadParams-<MKT>.csv (lra.read_grade,
 *         nightly). Each NEW read (3-min charts) is appended to lsFlexLevels\Reads\<MKT>-<yyyymmdd>.csv for the nightly grader. The strip
 *         sits under the IRT title row (and the Dealer Profile banner when on), right of the left columns, left of the last bar, and moves
 *         right of the table when the table is placed at the top. No hover, no settings change.
 *  2.19.0 (2026-11-06 15:08-15:11 CT, Rassul "do it", "keep it compact and near the gamma regime"): the Range Day pill (Big 61% /
 *         Small 56% / Norm; "?" until open + 30 min) right before the gamma pill, from lsFlexLevels\\LRA-RangeDay-<MKT>.csv (lra.range_day).
 *  2.18.0 (2026-11-04 16:59-17:11 CT, Rassul "swap the LOD Sweeps with HOD sweeps", "PhrL and PhrH", "FAV tag"): the box reads
 *         SESSION | LOD SWEEPS | HOD SWEEPS; prior-hour rows PhrH / PhrL; FAV after each section's favourite level (highest Swept %, sweepable today).
 *  2.17.9 (2026-11-04, Rassul "sometimes the hodlod box collapses", NQ 3-min 11:24 CT): the box showed only its header + Exp / Act
 *         (57 px, status TABLE_BOX 568-625, AXIS_FILL off) on NQ, GC and HG while ES kept its sections. Root cause (HodLodLogic.h
 *         layoutTable): the 10 pt pass dropped the HOD / LOD SWEEPS sections as soon as the full form was a few px wider than the pane
 *         and laid out the 2.12.0 box - the 9 pt sweep box was never tried, a too-wide HEADER also forced the drop, and stretchToAxis
 *         skips a box with no sections. NQ's wider prices (5 digits, "28,512.25 - 28,560.00" ranges) / longer Exp text put it over;
 *         ES fitted by ~7 px. Now: 10 pt full -> 9 pt full -> 9 pt compact (1 no strip caption, 2 half-width % bars, 3 no bars + "a-b"
 *         ranges) - every level row, its price and % always kept; a header wider than the pane drops its RTH % / bar-left extras (as the
 *         2.12.0 box does) instead of the sweeps; the 2.12.0 box only when no form fits. A compact box is stretched to the axis in the
 *         same form. Status: SWEEPS line. No settings change.
 *  2.6.0 (2026-10-22, Rassul 15:57 CT "yes hod lod box"; MBO Roadmap "What does the pre-open book say about the first extreme?", ticket
 *         T-20261022-29): the PRE-OPEN BOOK row "Pre" under Est (PreOpenLogic.h 1.0.0, SDK-free, tested + replayed on ES / NQ MBO): from
 *         30 min before the RTH open to 60 min after it, ONE line - "Bids 2.1x . 70% stay . open sell 1.8x . 1st LOW early ?" - the MBO
 *         book within 1 ATR of price in the last N minutes before the open (setting "Pre-open minutes", default 15), the share of the
 *         size that rested 60 s+ and STAYED into the open, the opening imbalance (first 3 min) and an untested lean ("?" until the nightly
 *         proves it). Live inside the window, frozen at the open, completed at open + 3 min; recorded to lsFlexLevels\HodLod\PreOpen-
 *         <MKT>-<spb>.csv (SNAP + IMB lines) and read back after a restart (never repainted). No mark on the price chart. Its own hover
 *         (HL_PRE_HOVER - the one hover on this box; question / what / why / how / example + the numbers); TRACK_MOUSE for it only.
 *         The order feed: ONE DEPTH_BY_ORDER per chart (hlpo::Feed, the lsMboCheck / OrderFlowFeed.h off::Conn pattern COPIED, not
 *         included), opened only from 45 min before the open to 4 min after it, then deleted (once a day), crash-guard file, 250 ms clock.
 *         Settings: "Show pre-open line" + "Pre-open minutes" (parameter version 8). Status: PREOPEN / PREFEED lines.
 *  2.4.2 (2026-10-18 settings audit, Rassul 15:13 CT "make sure every indicator always has its settings verified and tested so there
 *         are not bugs anymore"): the settings window from ONE table (HodLodSettings.h / SettingsSpec.h / SettingsHost.h). Fixed: the
 *         colour rows were filled / read with setIntegerValue / getIntegerValue (swatches BLACK, a picked colour never saved - the place
 *         files held -1 for every colour); Show boxes now grey their colours; "Up (to the HOD)" / "Down (to the LOD)" -> "Up (HOD)" /
 *         "Down (LOD)" so the row fits (~424 -> ~372 px of 400); file HodLod.settings-<MKT>.txt (keyed, migrated once from
 *         HodLod.place-<MKT>.txt, which is left in place); parameter version 6 (IRT resets the saved rows once; the file keeps them).
 *  2.4.1 (2026-10-18, Rassul approved 15:03 CT the compact Big Lot box "connected to the hod lod box ... so it doesn't overlap"):
 *         the table's rectangle (table + Q-Scores header + GEX row, after the hysteresis) is published on every draw for the other
 *         indicators on this chart (BoxDock.h, LRA_HLB_<symbol>_<spb>_<chart>; lsBigBidAsk 1.16.0 docks its box to it); cleared when the
 *         table is off / not drawn and when the indicator is removed. Nothing drawn here changes.
 *  2.4.0 (2026-10-18 night, Rassul approved the audit-C fixes; audit-C-gamma-hodlod-read findings 7, 8, 13 + the Market State):
 *         - Reg: from ONE MenthorQ source - the HVL0 strike of lsFlexLevels\GammaProfile-MQ-<MKT>.csv (the same snapshot whose
 *           "HVL 0D" line the Dealer Profile draws) against the last CLOSED bar's close: at / above = Pos, below = Neg. The bridge's
 *           LRA-Session GAM used the book's FLIP (MenthorQ's all-expiry HVL: ES 10-16 FLIP 7820 vs HVL0 7780) - two "flips" on one
 *           chart; it is parsed for the status line only. Aged by Fresh.h (one rule for every indicator): STALE -> "Reg: STALE" (grey),
 *           never a stale regime as live; PAUSED (MenthorQ's evening / weekend pause, the closing set) is shown as before.
 *         - Q-Scores aged (Fresh.h judgeDaily): stale -> "Q: STALE", the old scores only in the hover with their date.
 *         - Gex S/R row aged by Fresh.h also outside MenthorQ hours (older than the last close = "STALE 2d", dimmed).
 *         - the Tape Reader slot is reserved only while TapeReader.status-<MKT>.txt was written in the last 120 s (an old file from a
 *           removed Tape Reader no longer pushes the table).
 *         - MARKET STATE (MarketState.h, MARKET-STATE-SPEC.md 1.0): SRC "HODLOD" and "TREND" (this box owns the VWAP trend it shows),
 *           decided once per closed bar (slow state: regime / Q / band / age), re-posted every 10 s so readers see it fresh; cleared on
 *           removal. Nothing drawn changes for it. windows.h now comes first (MarketState.h -> BannerBoard.h); GetCursorPos from it.
 *  2.1.0 (2026-10-14 evening; Rassul 16:01-16:04 CT "a line in the HOD/LOD indicator box that identifies the key GEX levels where a
 *         reaction can occur so it is front and center - this will be where I look for trades"; "must be able to identify strikes like
 *         7750 ... see growth in the absolute gex, regardless of whether it is an identified gamma level"): a GEX row under the header -
 *         at most 3 strikes from lsFlexLevels\LRA-GexNodes-<MKT>.csv (the bridge's lra.gex_nodes, every MenthorQ grid that arrives):
 *         the top 3 abs GEX within 1 expected move or GROWING (up arrow: rank <= 5, share +30% vs its neighbours since the open / last
 *         hour), nearest the price first, one per zone, MenthorQ name in blue. Mouse over the row (TRACK_MOUSE) = the detail (rank,
 *         share, growth as ratios, WALL / FUEL = model, zone mates, what it answers / how to use it / an example). Stale > 20 min in
 *         MenthorQ hours = dimmed + "STALE 25m"; no file = no row. Read every 5 s by stamp, 64 KiB cap, strict parse (HodLodGex.h).
 *         Replay ES 10-14: 7750 G8 is on the line from the 12:46 PM grid (rank 3) through the test of the zone.
 *  2.0.6 (2026-10-14, CR4800; Rassul 07:13 "HOD/LOD table: move it DOWN, default Bottom centre", 07:07 Offset X / Y on every box, 07:18
 *         "test them thoroughly ... dont shake ... dont have garbage values"): default Position Bottom centre (7); a place file holding the
 *         2.0.5 default 1 becomes 7 ONCE per market (HodLod.migrate-206.txt), any other choice is kept. WHY THE TABLE WAS MISSING ON ES /
 *         CL THIS MORNING: 2.0.5 read its checkboxes on the chart (isBoxChecked in draw) - IRT hands the chart copy every box UNCHECKED
 *         (only the settings window's copy has the real values; Dealer Profile 2.5 found the same), so "Show table" read off, the table
 *         was never laid out and no TABLE_BOX was written. Now every setting (Position, Offset X / Y, the 3 checkboxes, the 5 colours)
 *         is saved per market from the settings window into HodLod.place-<MKT>.txt and the chart reads only that file (no file = every
 *         element on). The dialog is filled from the file when it opens; a control he did not touch keeps the file's value. The table's
 *         place has hysteresis (BoxPlace.h): a new spot only after 2 draws, never straight back. Status: PLACE / OPTS lines.
 *  2.0.5 (2026-10-13 night): the header reads "Regime: Neg / Uptrend" (Rassul 21:01; "Range" when there is no trend, 21:20) -
 *         the VWAP trend of the RTH shown, computed natively from the chart's CLOSED bars with VwapTrendLogic.h (vtl::fromChart, RTH:
 *         the same rule as the Tape Reader TREND vote; words = vtl::displayLabel: Uptrend / Dntrend / Strong ...). Default Position Top centre (16:24 "the table at the TOP
 *         of the price pane"; 21:04 "even the location of the hod lod is incorrect"): a place file holding the old default 7 (Bottom
 *         centre) becomes 1 ONCE per market (logged in HodLod.migrate-205.txt), any other choice is kept. The IRT title row (22 px) stays
 *         clear; the table and the projection label keep clear of the Dealer Profile header (top right) / banner (top left, when on) and
 *         the Tape Reader box (its published LAYOUT box, else its Position region, only when it runs on this market); the version
 *         next to the RTH title. Settings made real (his 10-13 rule): Position + a checkbox and a colour for every drawn element - Show
 *         table / Table background, Show projection / Up + Down colours, Show 1st-extreme mark / LOD + HOD colours (parameter version 4:
 *         IRT resets the saved list once, so the dialog shows Top centre).
 *  2.0.4 (2026-10-13): the projection callout ("HOD after 10:45 . 94.34") keeps out of the left level-label band (the Liquidity
 *         column's level names, e.g. "/PDH") - max(110 px, 15% of the pane); it moves right of the band, never over a level label.
 *  2.0.3 (2026-10-13 10:38): the table 33% smaller ("reduce the size of this by 33%. too big"): 9 pt instead of 13, padding x 2/3.
 *  2.4.4 (2026-10-18, Rassul approved the mockup 17:13 CT "build"; the table was ~790 px "way too wide"): the COMPACT table, columns
 *         sized to their text (~350 px): header "ES M2 O0 V2" + "Neg . S.Dn" (regime / trend colours as before); "1st / 2nd" headings;
 *         Exp (blue) / Act / Est rows; grey footer "Exp 3:00 PM . v2.4.4". The Gex S/R moves to its OWN one-line strip ABOVE the table
 *         (same width, 4 px gap, moves with it): green R + the levels above price, red S + the levels below; a strip wider than the
 *         table widens the table. Removed words (RTH hours, expiry countdown, full regime / trend words, the current price) are in the
 *         hovers (header row, strip). Publishes table + strip (LRA_HLB_) and the table alone (LRA_HLT_, the Big Lot box's height).
 *         Offset X / Y removed from Settings (the 9-spot Position only; parameter version 7 - his saved offsets were 0).
 *  2.0.2 (2026-10-13): Rassul's table redesign (mockups a-u): Regime / RTH / Expiry header aligned to the columns, Reclaim column gone,
 *         Expected (blue) / Actual ("LOD IN 8:39 (71%)") / Estimate rows, odds in (), bigger fonts, no 1st-extreme line, projection label on
 *         its arrowhead; Session Info retired (its Regime + Expiry are read here from LRA-Session-<MKT>.csv)
 *  2.0.1 (2026-10-13): audit fixes - RTH-completion and tick-admission checks (external audit 2026-10-12, HodLod 1.1.1)
 *  2.0.0 (2026-10-12 night): the 1st Extreme model (was lsFirstExtreme) merged in: a 3rd table line + the LOD? / HOD? marker, same shadow logs
 *
 *  THE SESSION'S HOD / LOD, on every market's chart (Rassul 2026-10-09, mockup v5 approved: "check everything then build it").
 *    PIECE 1  the session candle on the LEFT edge of the price pane, at real prices: body RTH open -> last close, wicks to the HOD
 *             and LOD, green when close >= open. Above / below: HOD and LOD with their time, the key level each extreme swept
 *             (PFH / PDH / ONH / LonHI ...), took / size for the first extreme and the gap for the second; inside the body the gap,
 *             the range in points and $, and at the open's edge the reclaim time and the Rec. Took (1st extreme -> reclaim). "pending" until the second
 *             extreme prints.
 *    PIECE 2  the table (mockup v15), bottom, centred-left and clear of the candle: "ES  10:00" + the read ("LOD IN  (model in
 *             test)  -  expect HOD after 11:00 83%"), then 1st Time | Reclaim | 2nd Time for E (expected, grey) and A (actual):
 *             E "8:51 +-30m  either" | "8:51 - 9:21  76%" | "after 11:00 83%  HOD";  A "8:51 LOD  in" | "9:09  in" | "pending".
 *             Every other value (took, size, rec. took, gap, room, range, close, the hle 2.0 model outputs) is in the status file.
 *  Every definition is in HodLodLogic.h (tested against an independent Python reference on every bar of 2026-10-09 ES).
 *  Native: the chart's own closed bars + two generated headers (HodLodExpected.h = the model candles, HodLodReadTables.h = the
 *  read tables, built in when present), HodLodExpectedV2.h (hle 2.0, the studies' conditional model) and HodLodMedians.h (the
 *  typical timing). No file is read at run time. No settings (one invisible output, OUTPUT_NO_UI).
 *  Writes: HodLod.status-<MKT>-<secs>.txt (every value drawn), HodLod.reads-<MKT>-<secs>.csv (the read every closed RTH bar +
 *  the day's OUTCOME line) and, on 3-min charts with the read built in, HodLodRead.reads-<MKT>.csv (the nightly scorer's format).
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>                 // (2.4.0) BEFORE irtsdk.h (MSVC C2371 RTBOOL clash otherwise): MarketState.h -> BannerBoard.h needs it
#include <mmsystem.h>                // (2.37.0) PlaySound: the spoken sweep alerts (winmm - pragma below)
#endif
#include "irtsdk.h"
#include "PerfGuard.h"   // (PerfGuard 1.0.0, 2026-10-26) calc / draw timing, memory, lag, budgets -> lsFlexLevels\Perf
#ifndef LSPERF_PLUGIN
#define LSPERF_PLUGIN "HodLod"
#endif
#include "SettingsGuard.h"   // (2026-10-21) SS_SAFE_DIALOG: the settings window never faults, never opens blank
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#include "HostSlot.h"
#include "BoxPlace.h"                // (2.0.6) Offset X / Y rules, hysteresis, the dialog snapshot
#include "HodLodLogic.h"
#include "HodLodConfirm.h"          // (2.21.0) the HOD / LOD confirm badge (SDK-free)
#include "HodLodSettings.h"         // (2.4.2) the ONE settings table (SettingsSpec.h)
#include "DealerProfileSettings.h"   // (2.4.3) the Dealer Profile banner key (its keyed per-market file)
#include "SettingsHost.h"           // (2.4.2) registration / window fill / read / group masters from the table
#include "TodayPlan.h"              // (2.40.0) the TODAY PLAN sections (SDK-free, tests_hodlod/t_hl2400.cpp)
#include "GammaLine.h"              // (2.39.0) the GAMMA line (SDK-free, tests_hodlod/t_hl2390.cpp)
#include "HodLodGex.h"             // (2.1.0) the GEX line: LRA-GexNodes-<MKT>.csv parse / pick / hover text (SDK-free)
#include "HodLodRange.h"          // (2.19.0) the Range Day pill (SDK-free)
#include "HodLodStops.h"
#include "HodLodAdr.h"            // (2.71.0) the ADR section (SDK-free)
#include "SrBoard.h"   // (2.68.0) srb::dec: Price Wave's SR badge rectangles (LRA_SRX_) - the chips and the HOD / LOD pills keep off them
#include "HodLodSweeps.h"         // (2.13.0) the HOD / LOD sweep sections (SDK-free)
static const bool HL_FEED_ROW = false;   // (2.13.0) the "Feed ?" row is not drawn
#include "ChartRead.h"              // (2.20.0) the 3-line chart read (SDK-free) - 2.22.0: still built + logged for lra.read_grade, no longer drawn
#include "SignalBoard.h"            // (2.26.0) sb::readFacts('F'): lsBookFlow's defend ratios for the read box's Book line
#include "ReadBox.h"                // (2.22.0) the compact READ BOX left column (SDK-free, tests_readbox)
#include "NearLevels.h"             // (2.22.0) his key / MenthorQ level files for the Lvl line
#ifdef _WIN32
#define HL_SEP "\\"
#else
#define HL_SEP "/"
#endif
#include "SweepVoice.h"              // (2.37.0) the spoken sweep alerts: parse / rules / queue (SDK-free, tests_hodlod/t_hl2370)
#include <mutex>
#include "HtfSr.h"                   // (2.44.0) the 3-hour S / R (R1 R2 S1 S2) for the Now line's levels (SDK-free; the walk lsHtfSR / the Limit Profile use)
#include "NowLevels.h"               // (2.36.0) the Now levels line: TESTING / WATCH badge, Next, Last Bk (SDK-free, tests_hodlod/t_hl2360)
#include "TopSignals.h"             // (2.35.0) the top line signal badges: latest Cob / Sw / BkTst per market (SDK-free, tests_hodlod/t_hl2350)
#include "MktMove.h"               // (2.29.0) the market strength line (SDK-free)
#include "HodLodHtf.h"             // (2.17.0) the HTF trend + RS line (SDK-free)
#include "HodLodQ.h"               // (2.3.0) MenthorQ Q-Scores: LRA-QScore-<MKT>.csv parse / header parts / hover (SDK-free)
// (2.4.6, Rassul 2026-10-18 20:28 "remove the hoverover on gext strikes and the hod lod box") both hovers (Gex S/R strip, header) off
static const bool HL_HOVERS = false;
// (2.6.0, Rassul 15:57 CT, the agreed PRE-OPEN BOOK design: "a hover on the line") the ONE hover on this box: the Pre row's detail
static const bool HL_PRE_HOVER = false;   // (2.16.0, Rassul 2026-11-02 13:19 CT "remove the hover over text in the hod lod box like the hoverover on the day type") no hover on the box at all
#include "HodLodFx.h"            // (2.0.0) the 1st Extreme model, merged in (was the separate lsFirstExtreme)
#include "Fresh.h"               // (2.4.0) the one freshness / STALE rule (Reg / Q / Gex row / Tape Reader status)
#include "AwareHook.h"           // (2.8.0) the smart-read hook (layer L3)
#include "SelfAware.h"           // (2.9.0) self-awareness
#include "MarketState.h"         // (2.4.0) SRC HODLOD + TREND, once per closed bar
static const bool HL_CANDLE_KEEPOUT = false;   // (2.15.1) the box never moves sideways to dodge candles (it may cover them)
#include "ColumnBoard.h"          // (2.9.x, 2026-10-28) cb::leftKeep: the table stays right of the left Liquidity column
#include "BoxDock.h"             // (2.4.1) the table rectangle for the Big Lot box (lsBigBidAsk) to dock to
#include <chrono>
#include "OptProbe.h"            // (2.70.0) the OPTIONS PROBE (SDK-free): which gold option symbols IRT loads through Rithmic
#include "PreOpenLogic.h"        // (2.6.0) the PRE-OPEN BOOK row (SDK-free)
#include "DayTypeLogic.h"        // (2.7.0) the day type in the header trend (SDK-free, price only)
#include "MarkParams.h"          // (2.7.0) per-market SHOW / LOG params (LRA-PreOpen / LRA-DayType-<MKT>.csv)
#include "NewsWindow.h"          // (2.7.0) the News / settle window and the Feed ? rows
#include <map>
#include <set>
#include <sstream>
#include <algorithm>
#include "VwapTrendLogic.h"      // (2.0.5) the header's trend: the Tape Reader TREND vote's rule, computed here from the chart's closed bars
#include <sys/stat.h>
#include <fstream>
#include <sys/types.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <new>
#include <cstdint>
#include <cmath>

static const COLOR HL_GREY = 0x009CA3AF;

// ---- (2.6.0) the PRE-OPEN BOOK's order feed: ONE DEPTH_BY_ORDER per chart, open only while the pre-open read needs it (45 min before
// the open to 4 min after it; then deleted - its destructor unsubscribes - once a day), opened from calc / draw only behind a crash-guard
// file, read by a 250 ms clock (named symbol only) and by calc / draw, at most 20,000 events / ~15 ms per read. The lsMboCheck 1.1.0 /
// OrderFlowFeed.h off::Conn pattern, COPIED (not included) so this box never depends on the order-flow panes' header (BigLotTiers.h rule).
namespace hlpo {
template <class Tag, typename Tag::type M> struct Rob { friend typename Tag::type robbed(Tag) { return M; } };
struct DboFlag { typedef RTBOOL cppExtension::DEPTH_BY_ORDER::*type; friend type robbed(DboFlag); };
template struct Rob<DboFlag, &cppExtension::DEPTH_BY_ORDER::bDboSubscribed>;
inline int safeNext(cppExtension::DEPTH_BY_ORDER* d) {   // 1 = an event, 0 = none, -1 = the native call faulted (never re-entered)
#if defined(_MSC_VER)
    __try { return d->getNext() == RTX_OK ? 1 : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#else
    try { return d->getNext() == RTX_OK ? 1 : 0; } catch (...) { return -1; }
#endif
}
static const long long TIMER_MS = 250, BUDGET_MS = 15, WAIT_MS = 60000; static const int READ_MAX = 20000;
struct Feed {
    cppExtension::DEPTH_BY_ORDER* dbo = nullptr;
    int attempt = 0, flag = -1; bool blocked = false, dead = false, named = false;
    long long openMs = -1, lastEventMs = -1, events = 0, faults = 0, capHits = 0, opens = 0; std::string via;
    Feed() {}
    Feed(const Feed&) = delete; Feed& operator=(const Feed&) = delete;
    ~Feed() { delete dbo; }
    void close() { delete dbo; dbo = nullptr; attempt = 0; flag = -1; dead = false; named = false; openMs = lastEventMs = -1; via.clear(); }
    // chart context only: 1st the chart symbol spelled out; after 60 s with no event one 2nd try with NULL (= this chart)
    void open(const std::string& symbol, const std::string& guard, long long now, std::string& state) {
        if (blocked || dead || attempt >= 2) return;
        if (attempt == 1 && !(lastEventMs < 0 && openMs >= 0 && now - openMs >= WAIT_MS)) return;
        if (attempt == 0 && !guard.empty()) { std::ifstream g(guard.c_str()); if (g.is_open()) { blocked = true; state = "IRT closed while opening the order feed last time: delete " + guard + " to retry"; return; } }
        if (!guard.empty()) { std::ofstream g(guard.c_str(), std::ios::trunc); g << "opening DEPTH_BY_ORDER try " << (attempt + 1) << "\n"; }
        try {
            delete dbo; dbo = nullptr;
            if (attempt == 0 && !symbol.empty()) { dbo = new (std::nothrow) cppExtension::DEPTH_BY_ORDER(symbol.c_str()); via = "chart symbol " + symbol; named = true; attempt = 1; }
            else { dbo = new (std::nothrow) cppExtension::DEPTH_BY_ORDER(NULL); via = "default (NULL = this chart)"; named = false; attempt = 2; }
            ++opens;
        } catch (...) { faults++; dead = true; }
        flag = -1; openMs = now;
        if (!dbo && !dead) { dead = true; state = "order feed unavailable (out of memory)"; }
        if (!guard.empty()) std::remove(guard.c_str());
    }
    template <class Clock, class Sink> int read(long long now, Clock clock, Sink sink, bool timerPath) {
        if (!dbo || dead || (timerPath && (!named || flag != 1))) return 0;
        const long long t0 = clock(); int n = 0;
        for (;;) {
            if (n >= READ_MAX || ((n & 511) == 511 && clock() - t0 > BUDGET_MS)) { capHits++; break; }
            const int r = safeNext(dbo);
            if (r < 0) { faults++; dead = true; break; }
            if (r == 0) break;
            ++n; sink(dbo->dbo);
        }
        if (!dead) { try { flag = (dbo->*robbed(DboFlag())) ? 1 : 0; } catch (...) { faults++; dead = true; } }
        if (n > 0) { lastEventMs = now; events += n; }
        return n;
    }
    std::string stateText(long long now) const {
        if (blocked) return "blocked (crash guard)";
        if (dead) return "order feed fault: reload the indicator";
        if (!dbo) return "closed";
        if (flag == 0) return "MBO: not subscribed";
        if (lastEventMs < 0) return now - openMs >= WAIT_MS && attempt >= 2 ? "MBO: no events" : "MBO: waiting";
        return "ready";
    }
};
} // namespace hlpo

struct HLState {
    int leftKeepX = 0;   // (2.9.1) the left keep-out x in force (ColumnBoard leftKeep)
    bool dockKeys = false; int keysW = 0, docked = 0; std::string dockLine;   // (2.11.0) the table docked bottom-left, right of the Key Levels column (2.10.0: at its top)
    int candleAvoid = 0;   // (2.9.3) candle keep-out boxes in force
    std::string root, mkt; int mi = -1;
    long nBars = -1; RTDATE lastStamp = 0, firstStamp = 0; float lastTick = 0;
    long long per = 0; double tick = 0;
    bool have = false;                 // a view was built
    hl::Tracker* T = nullptr;          // the last tracker (owned)
    hl::View view; hl::ReadOut rd;
    std::string state = "starting";
    hl::LogState mine, scorer; bool firstPass = true;
    time_t lastStatusWrite = 0; std::string lastStatus;
    bool faulted = false;
    long long recomputes = 0, statusWrites = 0;   // test counters (checklist #31 / #32)
    int projIdx = -1;                  // (1.1.0) the chart bar index of the 1st extreme (the projection line's x), -1 = none
    // (2.0.0) the 1st Extreme model (fx2), 3-min charts only: its view, the chart index of the called candle, its shadow logs
    fx2::View fxView; bool fxHave = false; std::string fxState = "not run"; int fxIdx = -1;
    long long fxLogDay = -1, fxCallDay = -1; int fxLogElapsed = -1; time_t fxStatusWrite = 0; std::string fxLastStatus;
    std::string fcSession;                 // (1.1.8) the session whose first IN call is already in HodLod.firstcall-<MKT>.csv
    std::string projLogged, projSession;   // (1.1.6) the targets already in HodLod.proj-<MKT>.csv for projSession (\n-separated keys)
    // (HL104) MenthorQ level snapshots of MenthorQLevels.csv (the one external input): one per distinct content, <= 32, newest last
    std::vector<hl::MqSnap> mq; long long mqStamp = -2; time_t mqChecked = 0; std::string mqWhy; long long mqLoads = 0;
    // (2.0.2, Rassul 05:52 / 06:08: Session Info retired, its Regime + options Expiry move into the table's header) the bridge's
    // LRA-Session-<MKT>.csv: GAM|POS|NEG ... and EXP|hh:mm ... (bounded read, re-read only when the file changes, at most every 5 s)
    long long sessStamp = -2; time_t sessChecked = 0; std::string sessGam, sessExp; int sessAge = -1; bool sessRec = true;
    // (2.0.5) other indicators' boxes on this pane: the Tape Reader's published box (TapeReader.status-<MKT>.txt LAYOUT), its Position
    // when that is stale, and whether the Dealer Profile banner is on (DealerProfile.settings.txt); re-read at most every 3 s
    std::map<std::string, std::pair<long long, std::string> > tsText; int tsSigs = 0, tsShown = 0, tsFiles = 0; time_t tsChecked = 0; std::vector<tsig::Sig> tsLatest; std::vector<tsig::Sig> tsAll;   /* (2.41.3) every market's Cob / Sw this session, for the voice */ int tsExpired = 0; long long tsClock = 0;   // (2.37.2) the latest per market / type, kept unfiltered; aged every draw on the bar clock   // (2.35.0) wy / Cob record texts by path (stamp, text), the signals found / shown
    // (2.36.0) the Now levels line: this session's closed bars + the forming one (its high / low widened by the live price once a second),
    // the wy marks text (re-read at most every 3 s, by stamp), the finished line and its box
    std::vector<nowl::Bar> nlBars; double nlFh = NAN, nlFl = NAN; long long nlMs = -1, nlWyStamp = -2; time_t nlWyChecked = 0; std::string nlWy, nlWhy = "not run yet";
    long long svStart = 0; int svOffered = 0; std::string svWhy = "not run yet";   // (2.37.0) the spoken sweep alerts: when this chart started (CT wall s; marks up to then are never spoken), clips this chart queued
    int nrKeep = -1;   // (2.37.0) the Now row's left part: 2 gamma pill + expiry, 1 pill, 0 none (it would touch the Now line), -1 not drawn
    std::string hbWhy;   // (2.48.0) the HOD / LOD box: where it was drawn and its text, or why not (status HODLOD_BOX line)
    int nrLvl = -1; std::string nrTag;   // (2.37.1) which gamma label form was drawn (0 full, 1 no setups, 2 the word only), its text
    std::string nlLiqText; long long nlLiqStamp = -1; time_t nlLiqChecked = 0; std::string nlLiqWhy = "not read"; int nlLiqRows = 0; bool nlLiqPhrase = false;   // (2.38.0) lsLimitProfile's level liquidity file
    // (2.39.0) the GAMMA line: the MenthorQ intraday book (parsed with the regime's HVL book, same bounded read), its verdict, the record,
    // the V / C hook file, the segments and what was drawn
    gml::Book gmBook; std::string gmBookWhy = "not read"; fr::Verdict gmV; std::string gmWhy = "not run yet"; long long gmDecidedT = -1; gml::Ev gmLast; int gmRecN = 0, gmAppendFails = 0; std::string gmRecFile;
    std::string gmFlowText; long long gmFlowStamp = -1; time_t gmFlowChecked = 0; std::string gmFlowWhy = "no file";
    gml::Out gmOut; std::vector<gml::Seg> gmBadge, gmGvc, gmNext; bool gmReady = false; bool gmDrawnF = false; int gmLevel = -1; std::string gmText;
    nowl::Out nlOut; std::vector<nowl::Seg> nlSegs; int nlRuns = 0, nlMarks = 0; bool nlDrawn = false; hl::Box nlBox = { 0, 0, 0, 0 }; int nlLevel = 0, nlShown = 0;
    hsr::Walk nlHtfW; long long nlHtfKey = -1; int nlHtfN = 0; std::vector<hsr::Lv> nlHtf; std::string nlHtfWhy = "not run yet";   // (2.44.0) the 3h walk over the closed bars (redone when the last closed bar changes) + the standing levels incl. the forming bar
    mkm::Cob mkCob; int mkCobN = 0;   // (2.30.0) this market's live Cob (lsCobSignal's live file) / Cobs read
    mkm::Stat mk; time_t mkChecked = 0, mkWritten = 0; std::string mkBody; std::vector<mkm::Item> mkItems; int mkWrites = 0, mkRead = 0;   // (2.29.0) the market strength line
    time_t avoidChecked = 0; bool trBoxOk = false; hl::Box trBox = { 0, 0, 0, 0 }; int trPos = 0; bool trSeen = false; bool dpBanner = false;
    // (2.1.0) the GEX line: LRA-GexNodes-<MKT>.csv (re-read only when its stamp changes, at most every 5 s) and the row's hover
    long long gexStamp = -2; time_t gexChecked = 0; hlg::File gex; std::string gexWhy; long long gexLoads = 0;
    bool inGex = false; bool lastGexOk = false, lastHoverOk = false; hl::Box lastGexRow = { 0, 0, 0, 0 }, lastGexHover = { 0, 0, 0, 0 };
    int gexCurX = -100000, gexCurY = -100000; long long gexHovers = 0;
    // (2.3.0) the Q-Scores: LRA-QScore-<MKT>.csv (stamp, at most every 5 s) and their hover
    long long qStamp = -2; time_t qChecked = 0; hlq::File qf; std::string qWhy;
    // (2.13.0) the sweep sections: LRA-HodLodSweeps-<MKT>.csv (the nightly %) + LRA-KeyLevels-<MKT>.csv (the Dealer Profile's prices), each
    // stamp-checked at most every 5 s
    long long rdStamp = -2; time_t rdChecked = 0; hrd::File rdf; std::string rdWhy; hrd::Out rdOut;   // (2.19.0) LRA-RangeDay-<MKT>.csv
    int calH = -1; long long calStamp = -2; std::string calWhy = "not read";   // (2.54.0) lsEventCal's box height (its status file), for the last 5 days panel
    std::string l5Why = "not drawn"; bool l5Ok = false; bool l5In = false; std::string l5NoRoom;   /* (2.69.0) the last 5 days drawn as the box's right column; why not (the panel then) */ hl::Box l5Box = { 0, 0, 0, 0 }; bool hbBoxOk = false; int hbBoxT = 0;
    bool cbbOk = false; hl::Box cbbBox = { 0, 0, 0, 0 }; std::string cbbWhy = "not read yet";   // (2.61.0) lsSweepCobZig's bottom Cob box (LRA_CBB_): the bottom stack sits on top of it
    std::string stWhy = "not drawn"; bool stOk = false; hl::Box stBox = { 0, 0, 0, 0 }; stp::Out stOut; long long stNowT = 0; hl::Box hbBox = { 0, 0, 0, 0 }; std::string chWhy = "not drawn";   // (2.56.0) + the stop levels for the chips / Next tags   // (2.55.0) the Stops resting / Stops run section   // (2.54.0) the HOD / LOD box drawn this pass + its top
    long long swStamp = -2, swKeyStamp = -2; time_t swChecked = 0; hsw::File sw; std::vector<hsw::Lv> swKeys; std::string swWhy, swKeyWhy;
    bool inQ = false, lastQOk = false, lastQHoverOk = false; hl::Box lastQBox = { 0, 0, 0, 0 }, lastQHover = { 0, 0, 0, 0 }; int qCurX = -100000, qCurY = -100000; long long qHovers = 0;
    // (2.4.0) the regime's ONE source: GammaProfile-MQ-<MKT>.csv HVL0 (stamp, at most every 5 s) and its verdict (Fresh.h)
    // (2.40.0) the TODAY PLAN: lsCobSignal's CobSignal.status-<MKT>-180.txt HTFNOW + the MQ Reader's state.json (stamps, last good copies)
    long long tpHtfStamp = -2, tpStStamp = -2; time_t tpChecked = 0, tpHtfMtime = 0; tpl::Htf tpHtf; tpl::St tpSt; std::string tpStPath, tpHtfWhy = "not read", tpStWhy = "not read"; tpl::Plan tpPlan;
    long long hvlStamp = -2; time_t hvlChecked = 0; hlg::HvlBook hvl; std::string hvlWhy; int regSign = 0; bool regFromGex = false; double regGexHvl = 0;   /* (2.5.0) the regime from the Gex S/R file HVL0 */ fr::Verdict regV; fr::Verdict qV; bool qJudged = false;
    long long lastClosedAbs = 0; double lastClose = NAN;     // the last closed bar (CT wall-clock seconds of its END stamp, its close)
    // (2.4.0) the Market State posts: this chart's identity, the facts decided for the last closed bar, when they were last posted
    std::string hlbSym, hlbChart; long hlbSpb = 0; bool hlbPosted = false;   // (2.4.1) the published table rectangle (BoxDock.h)
    std::string mstSym, mstChart; long mstSpb = 0; bool mstPosted = false; long long mstBar = -1, mstMs = -1; std::string mstSig;
    std::map<std::string, std::string> mstKv, mstTrendKv; sa::Hook selfHL, selfTR; sa::Bar selfBar; awh::Hook aw;   // (2.8.0) aw: the smart-read hook
    bp::Hyst hyst; long long hystPlaceSig = -3; std::string placeLine; hl::Box hystPane = { 0, 0, 0, 0 };                           // (2.0.6) the table's place: no ping-pong (reset when the settings change)
    // (2.6.0) the PRE-OPEN BOOK: the engine of today's open, its order feed (+ 250 ms clock), the record, the row's hover
    po::Engine pre; hlpo::Feed preFeed; int preTimerId = 0; bool preTimerOn = false, preTimerTried = false, preBusy = false;
    // (2.15.2, Rassul 2026-11-02 05:03 / 05:20 CT "the bar left is not automatically being updated, it only updates as i move my mouse")
    // a 1 s clock: redraws the chart only when the header's "Bar m:ss left" text would change (once a second, never faster)
    int clkTimerId = 0; bool clkOn = false, clkTried = false; long long clkLastSec = -1, clkFires = 0, clkRedraws = 0;
    long long preDay = -1; bool preNearFrozen = false; bool preSnapWritten = false, preImbWritten = false; long long preWrites = 0, preWriteFails = 0, preRestored = 0;
    RTDATE preStampKey = 0; long long preStampMs = 0; long long preRouted = 0; std::string preState = "not started"; double preTick = 0; std::string preSym; long prePer = 0;
    po::Line preLine; long long preLineMs = -100000; bool preShow = true; int preMin = 15;
    bool inPre = false, lastPreOk = false, lastPreHoverOk = false; hl::Box lastPreRow = { 0, 0, 0, 0 }, lastPreHover = { 0, 0, 0, 0 }; int preCurX = -100000, preCurY = -100000; long long preHovers = 0;
    // (2.7.0) the hovered row: 0 = Pre, 1 = the day type, 2 + k = note row k; the drawn targets (kind, box)
    int hovWhich = 0; std::vector<std::pair<int, hl::Box> > lastTargets;
    htf::Out htf;   // (2.17.0) the last HTF trend / RS read (status HTF line)
    dtl::Result day; dtl::Params dayP; std::string dayLine = "DAYTYPE,not run", dayParamWhy, newsLine = "NEWS,none", preParamWhy; int dayLogged = -99; std::string dayLoggedKey; long long dayLogs = 0, dayLogFails = 0; int preParamShow = 0;
    // (2.20.0) the chart read: the read in force, its inputs' stamps / texts, the log key (the last read written), counters
    crd::Read cread; std::string creadKey, creadWhy = "not run", crParamText, crLive, crRec; long long crParamStamp = -2, crLiveStamp = -2; crd::Params crP;
    long long creadLogs = 0, creadLogFails = 0; int crCobs = 0; bool crKeyLoaded = false; std::string crKeyDay;
    // (2.22.0) the READ BOX: the five lines in force + their inputs (level files, LRA-VolLevels, lsDeltaProfile's decided signals)
    int callSide = 0; std::string callFlip, callSess;   // (2.25.0) the call line: the side first called in, "FLIPPED hh:mm" once it changed, their session
    long long rbBookMs = -100000; int rbBookN = -1;   // (2.26.0) the Book line: last board read (steady ms), facts seen (-1 = no lsBookFlow on this chart)
    rbx::In rbFlow; std::vector<std::string> rbSigPaths; long long rbFlowMs = -1, rbFlowStamp = -2; int rbFlowRuns = 0; bool rbNowOk = false;   // (2.32.0) rbNowOk = the Now line had live market orders   // (2.31.0) the live Flow line: its inputs, the signal files, when it last ran
    rbx::Out rbox; std::string rbWhy = "not run"; nl::Cache rbLv; std::string rbVol, rbSig; long long rbVolStamp = -2, rbSigStamp = -2; std::string rbSigPath; int rbLevels = 0, rbMq = 0, rbSigs = 0;
    // (2.21.0) the HOD / LOD CONFIRM badges: what to draw (chart bar indices), the record's keys, counters for the status line
    struct CfDraw { bool hod; int ext, conf; double px; };
    std::vector<CfDraw> cfDraw; std::set<std::string> cfKeys; bool cfKeysLoaded = false; long long cfStamp = -2; std::string cfPath, cfWhy = "not run"; hadr::Days adrAll; std::string adrFile = "not run", adrWhy = "not drawn"; int adrWrites = 0, adrFails = 0;   /* (2.71.0) the ADR section: the kept days + the chart's own */
    long long cfLogs = 0, cfFails = 0, cfFromRec = 0; int cfDrawn = 0, cfNoPill = 0;
    struct PdDraw { bool hod; int idx; double px; };   // (2.65.0) the PRIOR-DAY HOD / LOD badges: chart bar index + the extreme price
    std::vector<PdDraw> pdDraw; std::string pdWhy = "PRIORDAY,not run"; int pdDrawn = 0, pdNoPill = 0, pdOff = 0;
    std::vector<stp::Bar> stHist;   // (2.65.0) the closed bars of the 6 days BEFORE this session (HodLodStops 1.4.0: levels gone through earlier)
    int opbRuns = 0; long long opbNext = 0; bool opbChecked = false, opbOff = false, opbWaitWritten = false;   // (2.70.0) the OPTIONS PROBE (OptProbe.h)
    ~HLState() { delete T; }
};

class HodLod : public cppExtension {
public:
    SS_SAFE_DIALOG(HodLod, "HodLod")   // (SettingsGuard 1.1.0) every window call guarded + logged; a chart-less copy opens filled
    HodLod() : cppExtension() {}
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* e);                                 // (2.1.0) the GEX row's hover; (2.6.0) the Pre row's hover
    virtual int timer(RTX_EVENT* e);                                 // (2.6.0) the pre-open order feed's 250 ms clock
    void preTick(HLState& S);                                        // (2.6.0) the PRE-OPEN BOOK: feed, engine, record (calc / draw)
    void optProbe(HLState& S);                                       // (2.70.0) the OPTIONS PROBE: gold option symbols through Rithmic (OptProbe.h)
    void preRoute(HLState& S, const DEPTH_ORDER& o);
    void preRestore(HLState& S);
    void preStopTimer(HLState& S) { if (S.preTimerOn) { destroyTimer(S.preTimerId); S.preTimerOn = false; } if (S.preTimerId) preTimers().erase(S.preTimerId); S.preTimerId = 0; }
    static std::map<int, HLState*>& preTimers() { static std::map<int, HLState*> m; return m; }
    static std::map<int, HLState*>& clkTimers() { static std::map<int, HLState*> m; return m; }   // (2.15.2) the bar-countdown clock
    static HLState*& optProbeOwner() { static HLState* o = nullptr; return o; }   // (2.70.0) the one gold chart that probes
    void clkStart(HLState& S)
    {   // once per chart state, only on a real chart (S.mi >= 0, a bar size): the settings-window copy never gets a clock
        if (S.clkTried || S.clkOn || S.mi < 0 || S.per <= 0 || S.per > 3600) return;
        S.clkTried = true; int id = 8700 + (int)(((uintptr_t)&S >> 4) % 1000);
        while (preTimers().count(id) || clkTimers().count(id)) ++id;
        if (createTimer(id, 1000) == RTX_OK) { S.clkTimerId = id; S.clkOn = true; clkTimers()[id] = &S; }
    }
    void clkStop(HLState& S) { if (S.clkOn) { destroyTimer(S.clkTimerId); S.clkOn = false; } if (S.clkTimerId) clkTimers().erase(S.clkTimerId); S.clkTimerId = 0; }
    void loadGex(HLState& S);
    void loadQ(HLState& S);                                          // (2.3.0)
    void loadSweeps(HLState& S);                                     // (2.13.0)
    void loadRange(HLState& S);                                      // (2.19.0)
    // (HL105, Rassul "you should have setting where to put them like upper left etc.") ONE setting: Position (9 spots), default
    // Bottom centre. IRT can return -1 for a LIST parameter outside its settings copy, so the choice is also kept per market in
    // HodLod.place-<MKT>.txt - written only from the dialog's callbacks (loading never saves, #29) and read back by stamp.
    virtual int parmsLoadBody(void);                                     // (2.0.6) fills the dialog from the place file (never saves)
    virtual int parmsApplyBody(void) { savePos(); return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int i) { ss::onUpdate(this, hlset::spec(), hlIds(), (int)i, snap_); savePos(); return RTX_OK; }   // (2.4.2) a show box greys its colours
    static ss::Ids& hlIds() { static ss::Ids I; return I; }        // (2.4.2) the row ids IRT gave the table (one DLL = one parameter list, written once in setup)
    // (2.0.5) the checkboxes and colours (indices into the parameter list, set in setup); (2.0.6) after Offset X / Y
    ss::Snap snap_;                                                    // (2.0.6) the dialog as it opened (2.4.2: SettingsSpec.h)
    struct SetStore { std::string mkt; ss::Store st; };
    std::vector<SetStore> stores_;                                     // (2.4.2) per market, per object (no static chart state)
    ss::Store& storeFor(const std::string& mkt);
    // (2.0.6) the per-market settings: "pos,dx,dy,table,proj,mark,tableBg,projUp,projDn,markLod,markHod" (colours 0..0xFFFFFF, -1 =
    // default); a 2.0.5 file ("7") = that position with everything else default
    struct Place { int pos = hl::POS_DEFAULT; hl::Opts o; long long col[5] = { -1, -1, -1, -1, -1 }; std::string why; long long sig = -3; bool preShow = true; int preMin = 15; bool showBox = true, showLast7 = true; };   /* (2.64.0) both on by default */   // (2.6.0) + the pre-open line
    Place readPlace(const std::string& mkt);
    static Place toPlace(const ss::Values& V);
    hl::Opts opts(const Place& P);
    void savePos();
    Place position(const std::string& mkt);
    std::vector<std::string> migChecked;                 // (2.0.5) markets whose place file was checked for the old default this run
    void migratePlace(const std::string& mkt);
    void loadAvoid(HLState& S);
    int priceEdge();
    HostSlot<HLState> slot_;
    HLState* state(bool create) { return slot_.get(this, create); }
    void clearState()
    {   // (2.4.0) this chart's Market State entries leave the board (removal, symbol / period change), then the state goes
        HLState* S = slot_.get(this, false);
        if (S && S->hlbPosted) { bdk::clearHodLod(S->hlbSym, S->hlbSpb, S->hlbChart); bdk::clearHodLodTable(S->hlbSym, S->hlbSpb, S->hlbChart); S->hlbPosted = false; }   // (2.4.1)
        if (S && S->mstPosted) { mst::clear("HODLOD", S->mstSym, S->mstSpb, S->mstChart); mst::clear("TREND", S->mstSym, S->mstSpb, S->mstChart); S->selfHL.clear(S->mstSym, S->mstSpb, S->mstChart); S->selfTR.clear(S->mstSym, S->mstSpb, S->mstChart); S->aw.clear(S->mstSym, S->mstSpb, S->mstChart); S->mstPosted = false; }
        if (S && optProbeOwner() == S) optProbeOwner() = nullptr;   // (2.70.0) another gold chart may probe
        if (S) { preStopTimer(*S); clkStop(*S); S->preFeed.close(); }   // (2.15.2) the countdown clock stops too            // (2.6.0) the clock stops before the state goes; the feed unsubscribes
        slot_.release(this);
    }
    void refresh(HLState& S);
    bool loadMq(HLState& S);
    void loadSession(HLState& S);
    void loadPlan(HLState& S);                                       // (2.40.0) the TODAY PLAN sections
    void loadHvl(HLState& S);                                        // (2.4.0) the regime's HVL0 book
    void postMst(HLState& S);                                        // (2.4.0) the Market State
    void recompute(HLState& S, long n);
    void writeFiles(HLState& S, const std::vector<hl::ReadRow>& rows);
    void writeProj(HLState& S);
    void writeFirstCall(HLState& S, const std::vector<hl::ReadRow>& rows);
    void writeStatus(HLState& S, const hl::Layout* L);
    void computeFx(HLState& S, long n, long long per);
    void computeRead(HLState& S, const std::vector<hl::Bar>& B, long long per);   // (2.20.0)
    void computeReadBox(HLState& S, const std::vector<hl::Bar>& B, long long per);   // (2.22.0)
    void writeFxLogs(HLState& S);
    void writeFxStatus(HLState& S);
    std::string flexPath(const std::string& name);
    int textW(const std::string& s, int sz, bool bold) { FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); return (int)getTextWidth(s.c_str(), -1); }
    void text(int x, int yc, const std::string& s, COLOR col, int sz, bool bold)
    {   // as SessionInfo: the text's vertical centre on yc
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor(col);
        short yy = (short)(yc - (short)(sz * 0.45f + 0.5f)); int w = (int)getTextWidth(s.c_str(), -1);
        RCT rc; rc.set((short)x, (short)(yy - sz), (short)(x + w + 4), (short)(yy + sz)); rc.drawText(s.c_str(), false, false);
    }
    void textIn(int l, int r, int yc, const std::string& s, COLOR col, int sz, bool bold)
    {   // (2.39.1) the text CENTRED in its measured box [l, r] by IRT itself (as DealerProfile textC 2.52.1): no ~4 px left-justified inset
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor(col);
        const short yy = (short)(yc - (short)(sz * 0.45f + 0.5f)); const int cxm = (l + r) / 2 + ((l + r) & 1);
        RCT rc; rc.set((short)(cxm - 400), (short)(yy - sz), (short)(cxm + 400), (short)(yy + sz)); rc.drawText(s.c_str(), true, false);
    }
    void line(int x1, int y1, int x2, int y2, COLOR c, int w)
    {
        setPen(c, (short)w, P_SOLID);
        PNT a; a.set(0, 0.0f); a.h = (short)x1; a.v = (short)y1; a.setDrawPosition();
        PNT b; b.set(0, 0.0f); b.h = (short)x2; b.v = (short)y2; b.drawLineTo();
    }
    void execute(const hl::Layout& L);
};

int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::done(void)    { static_cast<HodLod*>(this)->clearState(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<HodLod*>(this)->clearState(); return RTX_OK; }
int cppExtension::calc(int)
{ LSPERF_SCOPE(LSPERF_PLUGIN, "calc");
    HodLod* x = static_cast<HodLod*>(this);
    HLState* S = x->state(true);
    if (S) x->refresh(*S);
    if (S && S->mi >= 0) x->preTick(*S);                               // (2.6.0) the pre-open book's feed is read on every calc too
    if (S && S->mi >= 0) x->clkStart(*S);                              // (2.15.2) the 1 s bar-countdown clock (real chart only)
    if (S && S->mi >= 0) { try { x->optProbe(*S); } catch (...) { S->opbOff = true; } }   // (2.70.0) the OPTIONS PROBE (gold chart, outside trading hours)
    return RTX_OK;
}

int cppExtension::setup(void)
{
    // (HL105) Position (9 spots; default Bottom centre since 2.0.6); (2.0.5, Rassul 2026-10-13 "settings must be real") a checkbox and a
    // colour for every drawn element; (2.0.6) Offset X / Y. Controls only, no how-to text. The value array stays hidden from the settings
    // window. The chart reads HodLod.place-<MKT>.txt only (IRT hands the chart copy every box unchecked - why the table vanished in 2.0.5).
    // (2.4.2, settings audit 2026-10-18) every row from hlset::spec(): colours filled / read with setParameterColor / getParameterColor
    // (2.0.5 - 2.4.1 used setIntegerValue / getIntegerValue on the colour rows: the swatches showed BLACK and a colour he picked was never
    // saved); a Show box greys its colours; projection labels shortened so the row fits the window (~400 px); parameter version 6.
    ss::registerAll(this, hlset::spec(), HodLod::hlIds());
    CPEN p(HL_GREY, 1, P_SOLID);
    setOutputParameter("HOD/LOD", DRAW_INVISIBLE, &p, HL_GREY, OUTPUT_NO_UI);
    setArrayDrawingFlags(0, (DRAW_FLAGS)(CONNECT_CNONZERO | NO_AUTOSCALE));
    return RTX_OK;
}

// (2.0.6) the chart's options come from the place file only (the chart copy's checkboxes always read unchecked in IRT)
hl::Opts HodLod::opts(const Place& P)
{
    hl::Opts O = P.o;
    O.tableBg = P.col[0] < 0 ? hl::C_PANEL : hl::optCol((unsigned)P.col[0], hl::C_PANEL); O.projUp = P.col[1] < 0 ? hl::C_GREEN : hl::optCol((unsigned)P.col[1], hl::C_GREEN);
    O.projDn = P.col[2] < 0 ? hl::C_RED : hl::optCol((unsigned)P.col[2], hl::C_RED); O.markLod = P.col[3] < 0 ? hl::C_GREEN : hl::optCol((unsigned)P.col[3], hl::C_GREEN);
    O.markHod = P.col[4] < 0 ? hl::C_RED : hl::optCol((unsigned)P.col[4], hl::C_RED);
    return O;
}
static bool hlColTok(const std::string& t, long long& v) { if (t == "-1") { v = -1; return true; } if (t.empty() || t.size() > 8) return false; for (char c : t) if (c < '0' || c > '9') return false; v = std::strtoll(t.c_str(), nullptr, 10); return v <= 0xFFFFFF; }
static bool hlParsePlace(const std::string& lnIn, HodLod::Place& P)
{
    std::string ln = lnIn; while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
    bp::Place pl; std::vector<std::string> rest; std::string why;
    if (!bp::parse(ln, hl::POS_DEFAULT, pl, &why, &rest)) { P = HodLod::Place(); P.why = "place file ignored (" + why + "): defaults"; return false; }
    HodLod::Place Q; Q.pos = pl.pos; Q.o.dx = pl.dx; Q.o.dy = pl.dy;
    if (!rest.empty()) {
        if (rest.size() != 8) { P = HodLod::Place(); P.pos = pl.pos; P.o.dx = pl.dx; P.o.dy = pl.dy; P.why = "options fields malformed: options default"; return false; }
        for (int k = 0; k < 3; ++k) if (rest[(size_t)k] != "0" && rest[(size_t)k] != "1") { P = HodLod::Place(); P.pos = pl.pos; P.o.dx = pl.dx; P.o.dy = pl.dy; P.why = "options fields malformed: options default"; return false; }
        Q.o.table = rest[0] == "1"; Q.o.proj = rest[1] == "1"; Q.o.mark = rest[2] == "1";
        for (int k = 0; k < 5; ++k) if (!hlColTok(rest[(size_t)(3 + k)], Q.col[k])) { P = HodLod::Place(); P.pos = pl.pos; P.o.dx = pl.dx; P.o.dy = pl.dy; P.why = "a colour field malformed: options default"; return false; }
    }
    P = Q; return true;
}
static std::string hlFormatPlace(const HodLod::Place& P)
{
    bp::Place pl; pl.pos = P.pos; pl.dx = P.o.dx; pl.dy = P.o.dy;
    std::string o = bp::format(pl) + "," + (P.o.table ? "1" : "0") + "," + (P.o.proj ? "1" : "0") + "," + (P.o.mark ? "1" : "0");
    for (int k = 0; k < 5; ++k) o += "," + std::to_string(P.col[k] < 0 || P.col[k] > 0xFFFFFF ? -1 : P.col[k]);
    return o;
}

std::string HodLod::flexPath(const std::string& name)
{
    const char* up = getenv("USERPROFILE");
    if (!up) return "";
#ifdef _WIN32
    return std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\" + name;
#else
    return std::string(up) + "/" + name;     // mock tests on Linux
#endif
}

// the chart -> the market; a symbol change resets everything for this chart (checklist #1 / #30)
void HodLod::refresh(HLState& S)
{
    char rb[32] = { 0 }; const char* rs = getRootSymbol(rb);
    std::string root = rs ? rs : "";
    if (root != S.root) {
        delete S.T; S.T = nullptr;
        S.root = root; S.mkt = hl::marketForRoot(root); S.mi = hl::mktIndex(S.mkt);
        S.mq.clear(); S.mqStamp = -2; S.mqChecked = 0; S.mqWhy.clear();
        S.nBars = -1; S.have = false; S.faulted = false; S.mine = hl::LogState(); S.scorer = hl::LogState(); S.firstPass = true;
        S.state = S.mi < 0 ? "unknown market (root " + root + ")" : "starting";
    }
    if (S.mi < 0 || S.faulted) return;
    if (loadMq(S)) S.nBars = -1;            // (HL104) new MenthorQ levels: rebuild once
    long n = getBarCount();
    if (n < 3) { S.state = "too few bars"; S.have = false; return; }
    RTARRAYI dt(barDateTime);
    if ((long)dt.count < n) { S.state = "timestamp array unavailable"; S.have = false; return; }
    RTDATE last = (RTDATE)dt[(int)n - 1], first = (RTDATE)dt[0];
    float tk = getProperty(SYM_TICKINCR);
    // recompute only when the bars or the tick change (a new bar = the forming bar closed); drawing reuses the result (#32)
    if (n == S.nBars && last == S.lastStamp && first == S.firstStamp && tk == S.lastTick) return;
    S.nBars = n; S.lastStamp = last; S.firstStamp = first; S.lastTick = tk;
    try { recompute(S, n); }
    catch (const std::exception& e) { S.faulted = true; S.have = false; S.state = std::string("fault: ") + e.what() + " (cleared on symbol change)"; }
    catch (...) { S.faulted = true; S.have = false; S.state = "fault (cleared on symbol change)"; }
}

// (HL104) MenthorQLevels.csv (lsFlexLevels, written by the MenthorQ bridge, read by lsDealerProfile too): stat at most every 5 s,
// read only when the stamp changes, at most 64 KiB, strict parse; a changed level set becomes a new snapshot stamped with the file's
// write time (local CT). Missing / oversized / garbage -> no new snapshot (a stale one from an earlier session is never used).
static long long hlLocalAbs(time_t t)
{
    struct tm lt; memset(&lt, 0, sizeof lt);
#ifdef _WIN32
    if (localtime_s(&lt, &t) != 0) return 0;
#else
    if (!localtime_r(&t, &lt)) return 0;
#endif
    return hl::daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400 + lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
}
bool HodLod::loadMq(HLState& S)
{
    time_t now = time(nullptr);
    if (S.mqStamp != -2 && now - S.mqChecked < 5) return false;
    S.mqChecked = now;
    std::string p = flexPath("MenthorQLevels.csv");
    if (p.empty()) { S.mqWhy = "MenthorQ levels: no profile folder"; return false; }
#ifdef _WIN32
    struct _stat64 st; bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; bool ok = stat(p.c_str(), &st) == 0;
#endif
    long long stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (stamp == S.mqStamp) return false;
    S.mqStamp = stamp;
    if (!ok) { S.mqWhy = "MenthorQLevels.csv missing: key levels only"; return true; }
    if ((long long)st.st_size > (long long)hl::MQ_MAX_BYTES) { S.mqWhy = "MenthorQLevels.csv over 64 KiB: ignored"; return true; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) { S.mqWhy = "MenthorQLevels.csv unreadable"; return true; }
        text.resize(hl::MQ_MAX_BYTES + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); }
    S.mqLoads++;
    std::vector<hl::MqLevel> lv; std::string why;
    double tick = (double)getProperty(SYM_TICKINCR); tick = std::round(tick * 1e9) / 1e9;
    if (!hl::parseMq(text, S.mkt, S.root, tick, lv, why)) { S.mqWhy = why + ": key levels only"; return true; }
    S.mqWhy = why;
    bool same = !S.mq.empty() && S.mq.back().lv.size() == lv.size();
    for (size_t i = 0; same && i < lv.size(); i++) same = lv[i].code == S.mq.back().lv[i].code && lv[i].px == S.mq.back().lv[i].px && lv[i].col == S.mq.back().lv[i].col;
    if (same) return false;
    hl::MqSnap sn; sn.atAbs = hlLocalAbs((time_t)st.st_mtime); sn.lv = lv;
    S.mq.push_back(sn);
    if (S.mq.size() > 32) S.mq.erase(S.mq.begin());
    return true;
}

// (2.1.0) the screen cursor (Win32 GetCursorPos, user32 - pragma below); the hover closes when the cursor has moved away from where
// the last mouse event over this pane put it (IRT sends mouse events only for the pane under the mouse)
#if defined(_WIN32) && !defined(HL_TEST_CURSOR)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static bool hlCursor(int& x, int& y) { POINT p; if (!GetCursorPos(&p)) return false; x = (int)p.x; y = (int)p.y; return true; }   // (2.4.0) windows.h is included now (was a local declaration)
#else
static int hl_test_cx = 0, hl_test_cy = 0;
static bool hlCursor(int& x, int& y) { x = hl_test_cx; y = hl_test_cy; return true; }
#endif
void HodLod::loadGex(HLState& S)
{
    time_t now = time(nullptr);
    if (S.gexStamp != -2 && now - S.gexChecked < 5) return;
    S.gexChecked = now;
    std::string p = flexPath("LRA-GexNodes-" + S.mkt + ".csv");
    if (p.empty()) { S.gex = hlg::File(); S.gexWhy = "no profile folder"; S.gexStamp = -1; return; }
#ifdef _WIN32
    struct _stat64 st; bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; bool ok = stat(p.c_str(), &st) == 0;
#endif
    long long stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (stamp == S.gexStamp) return;
    S.gexStamp = stamp;
    if (!ok) { S.gex = hlg::File(); S.gexWhy = "LRA-GexNodes-" + S.mkt + ".csv missing: no GEX line"; return; }
    if ((long long)st.st_size > (long long)hlg::MAX_BYTES) { S.gex = hlg::File(); S.gexWhy = "over 64 KiB: ignored"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) { S.gexStamp = -2; S.gexWhy = "unreadable (kept the last copy)"; return; }
        text.resize(hlg::MAX_BYTES + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); }
    hlg::File F = hlg::parse(text, S.mkt);
    F.arrived = (long long)st.st_mtime;   // (2.9.2) arrival time for Fresh.h 1.1.0 (judged by arrival, the as-of for display)
    S.gexLoads++;
    if (!F.ok) { S.gexWhy = "garbled (" + F.why + "): kept the last good copy"; S.gexStamp = -2; return; }   // a torn write: re-read next time
    S.gex = F; S.gexWhy = F.why;
}

// (2.3.0) MenthorQ Q-Scores, written by the bridge once a day (lra.gex_nodes.qscore_flex); same bounded, stamp-checked read as the GEX file
void HodLod::loadQ(HLState& S)
{
    time_t now = time(nullptr);
    if (S.qStamp != -2 && now - S.qChecked < 5) return;
    S.qChecked = now;
    std::string p = flexPath("LRA-QScore-" + S.mkt + ".csv");
    if (p.empty()) { S.qf = hlq::File(); S.qWhy = "no profile folder"; S.qStamp = -1; return; }
#ifdef _WIN32
    struct _stat64 st; bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; bool ok = stat(p.c_str(), &st) == 0;
#endif
    long long stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (stamp == S.qStamp) return;
    S.qStamp = stamp;
    if (!ok) { S.qf = hlq::File(); S.qWhy = "LRA-QScore-" + S.mkt + ".csv missing: no Q-Scores"; return; }
    if ((long long)st.st_size > (long long)hlq::MAX_BYTES) { S.qf = hlq::File(); S.qWhy = "over 8 KiB: ignored"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) { S.qStamp = -2; S.qWhy = "unreadable (kept the last copy)"; return; }
        text.resize(hlq::MAX_BYTES + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); }
    hlq::File F = hlq::parse(text, S.mkt);
    if (!F.ok) { S.qWhy = "garbled (" + F.why + "): kept the last good copy"; S.qStamp = -2; return; }
    S.qf = F; S.qWhy.clear();
}

// (2.13.0) the sweep sections' two inputs, bounded and stamp-checked (a torn / missing file keeps the last good copy, or shows "?")
static bool hlSmallRead(const std::string& p, size_t maxB, std::string& text, long long& stamp)
{
#ifdef _WIN32
    struct _stat64 st; const bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; const bool ok = stat(p.c_str(), &st) == 0;
#endif
    stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (!ok || (long long)st.st_size > (long long)maxB) return false;
    std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) return false;
    text.resize(maxB + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount());
    return true;
}
void HodLod::loadRange(HLState& S)   // (2.19.0) lsFlexLevels\\LRA-RangeDay-<MKT>.csv (lra.range_day, nightly); checked every 5 s, re-parsed on change
{
    time_t now = time(nullptr);
    if (S.rdStamp != -2 && now - S.rdChecked < 5) return;
    S.rdChecked = now;
    const std::string p = flexPath("LRA-RangeDay-" + S.mkt + ".csv"); std::string text; long long st = -1;
    if (p.empty()) { S.rdf = hrd::File(); S.rdWhy = "no profile folder"; S.rdStamp = -1; return; }
    if (!hlSmallRead(p, hrd::MAX_BYTES, text, st)) { if (st != S.rdStamp) { S.rdf = hrd::File(); S.rdWhy = "LRA-RangeDay-" + S.mkt + ".csv missing: no Range Day pill"; } S.rdStamp = st; return; }
    if (st != S.rdStamp) { hrd::File F = hrd::parse(text, S.mkt); if (F.ok) { S.rdf = F; S.rdWhy.clear(); } else S.rdWhy = "garbled (" + F.why + "): kept the last good copy"; S.rdStamp = st; }
}
void HodLod::loadSweeps(HLState& S)
{
    time_t now = time(nullptr);
    if (S.swStamp != -2 && now - S.swChecked < 5) return;
    S.swChecked = now;
    const std::string p = flexPath("LRA-HodLodSweeps-" + S.mkt + ".csv"), k = flexPath("LRA-KeyLevels-" + S.mkt + ".csv");
    std::string text; long long st = -1;
    if (p.empty()) { S.sw = hsw::File(); S.swWhy = "no profile folder"; S.swStamp = -1; }
    else if (!hlSmallRead(p, hsw::MAX_BYTES, text, st)) { if (st != S.swStamp) { S.sw = hsw::File(); S.swWhy = "LRA-HodLodSweeps-" + S.mkt + ".csv missing: % shown as ?"; } S.swStamp = st; }
    else if (st != S.swStamp) { hsw::File F = hsw::parse(text, S.mkt); if (F.ok) { S.sw = F; S.swWhy.clear(); } else S.swWhy = "garbled (" + F.why + "): kept the last good copy"; S.swStamp = st; }
    {   // (2.54.0) lsEventCal's box (EventCal.status-<MKT>-<spb>.txt "PLACE,top left l,t WxH"): the last 5 days panel sits under it. Rewritten
        // every 10 min while the calendar draws: older than 15 min = no calendar (the panel starts under the title row)
        const std::string cp = flexPath("EventCal.status-" + S.mkt + "-" + std::to_string((long)getSecondsPerBar()) + ".txt");
        std::string ct; long long cst = -1;
        if (cp.empty() || !hlSmallRead(cp, 4096, ct, cst)) { S.calH = -1; S.calWhy = "no calendar status"; S.calStamp = cst; }
        else if ((long long)now - cst / 1000003LL > 900) { S.calH = -1; S.calWhy = "calendar status older than 15 min"; S.calStamp = cst; }
        else if (cst != S.calStamp) { S.calH = l5::calHeight(ct); S.calWhy = S.calH > 0 ? "calendar " + std::to_string(S.calH) + " px" : "calendar not drawn"; S.calStamp = cst; }
    }
    text.clear(); st = -1;
    if (k.empty()) { S.swKeys.clear(); S.swKeyWhy = "no profile folder"; }
    else if (!hlSmallRead(k, 16384, text, st)) { S.swKeys.clear(); S.swKeyWhy = "LRA-KeyLevels-" + S.mkt + ".csv missing (the Dealer Profile on the 3-min chart writes it): no prices"; S.swKeyStamp = st; }
    else if (st != S.swKeyStamp) { std::vector<hsw::Lv> L; if (hsw::parseKeys(text, (long long)now, 80LL * 3600, L)) { S.swKeys.swap(L); S.swKeyWhy.clear(); } else { S.swKeys.clear(); S.swKeyWhy = "LRA-KeyLevels stale / garbled: no prices"; } S.swKeyStamp = st; }
}

void HodLod::loadSession(HLState& S)
{
    time_t now = time(nullptr);
    if (S.sessStamp != -2 && now - S.sessChecked < 5) return;
    S.sessChecked = now;
    std::string p = flexPath("LRA-Session-" + S.mkt + ".csv");
    if (p.empty()) { S.sessGam.clear(); S.sessExp.clear(); S.sessStamp = -1; return; }
#ifdef _WIN32
    struct _stat64 st; bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; bool ok = stat(p.c_str(), &st) == 0;
#endif
    long long stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (stamp == S.sessStamp) return;
    S.sessStamp = stamp; S.sessGam.clear(); S.sessExp.clear(); S.sessAge = -1; S.sessRec = true;
    if (!ok || (long long)st.st_size > 64 * 1024) return;
    std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) { S.sessStamp = -2; return; }
    std::string line; int nl = 0;
    while (nl++ < 400 && std::getline(f, line)) {
        if (line.size() > 512) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> c; size_t a = 0;
        for (;;) { size_t b = line.find('|', a); c.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; }
        if (c.size() >= 2 && c[0] == "GAM" && (c[1] == "POS" || c[1] == "NEG")) S.sessGam = c[1];
        else if (c.size() >= 2 && c[0] == "EXP" && c[1].size() == 5 && c[1][2] == ':') S.sessExp = c[1];
        else if (c.size() >= 3 && c[0] == "DAGE") { char* e = nullptr; long v = strtol(c[1].c_str(), &e, 10); if (e && *e == 0) S.sessAge = (int)v; S.sessRec = c[2].empty() || c[2] == "OK"; }
    }
}

// (2.40.0) THE TODAY PLAN (TodayPlan.h): the 3-hour levels from lsCobSignal's status file (HTFNOW, <= 64 KiB) and the MQ Reader's own
// state.json (C:\Dev\level-reversal-analytics\data\menthorq\reader\<session>\state.json, <= 16 MiB, only the plan fields parsed).
// Each re-read only when its stamp changes, checked at most every 20 s; a torn read (stamp moved while reading) or a garbled file keeps
// the last good copy. Never the network.
static std::string hlReaderStatePath(const std::string& session)
{
#ifdef _WIN32
    return "C:\\Dev\\level-reversal-analytics\\data\\menthorq\\reader\\" + session + "\\state.json";
#else
    const char* up = getenv("USERPROFILE"); return std::string(up ? up : ".") + "/reader-" + session + "-state.json";   // mock tests
#endif
}
static bool hlStampOf(const std::string& p, long long& stamp, time_t& mt, long long& size)
{
#ifdef _WIN32
    struct _stat64 st; const bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; const bool ok = stat(p.c_str(), &st) == 0;
#endif
    stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1; mt = ok ? (time_t)st.st_mtime : 0; size = ok ? (long long)st.st_size : -1;
    return ok;
}
static bool hlReadAll(const std::string& p, size_t cap, std::string& text)
{
    std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) return false;
    text.resize(cap + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount());
    return text.size() <= cap;
}
void HodLod::loadPlan(HLState& S)
{
    const time_t now = time(nullptr);
    if (S.tpChecked != 0 && now - S.tpChecked < 20 && S.tpStPath == hlReaderStatePath(S.view.session)) { S.tpPlan = tpl::build(S.tpHtf, S.tpHtfMtime > 0 && (long long)(now - S.tpHtfMtime) > tpl::HTF_STALE_S, S.tpSt, S.mkt); return; }
    S.tpChecked = now;
    {   const std::string p = flexPath("CobSignal.status-" + S.mkt + "-180.txt"); long long st = -1, sz = -1; time_t mt = 0;
        if (p.empty() || !hlStampOf(p, st, mt, sz)) { S.tpHtf = tpl::Htf(); S.tpHtfStamp = -1; S.tpHtfMtime = 0; S.tpHtfWhy = "CobSignal.status-" + S.mkt + "-180.txt missing"; }
        else if (st != S.tpHtfStamp) {
            std::string text;
            if (sz > (long long)tpl::MAX_STATUS || !hlReadAll(p, tpl::MAX_STATUS, text)) S.tpHtfWhy = "status over 64 KiB / unreadable (kept the last copy)";
            else { long long st2 = -1, sz2 = -1; time_t mt2 = 0; hlStampOf(p, st2, mt2, sz2);
                const tpl::Htf H = tpl::parseHtf(text);
                if (st2 != st) S.tpHtfWhy = "torn read (kept the last copy)";
                else if (!H.have && S.tpHtf.have) { S.tpHtfStamp = st; S.tpHtfWhy = "no HTFNOW line (kept the last copy)"; }
                else { S.tpHtf = H; S.tpHtfStamp = st; S.tpHtfMtime = mt; S.tpHtfWhy = H.have ? "ok" : "no HTFNOW line"; } }
        }
    }
    {   const std::string p = hlReaderStatePath(S.view.session); long long st = -1, sz = -1; time_t mt = 0;
        if (p != S.tpStPath) { S.tpStPath = p; S.tpSt = tpl::St(); S.tpStStamp = -2; }   // another session: start clean
        if (S.view.session.empty() || !hlStampOf(p, st, mt, sz)) { S.tpSt = tpl::St(); S.tpSt.why = "missing"; S.tpStStamp = -1; S.tpStWhy = "state.json missing for " + (S.view.session.empty() ? std::string("-") : S.view.session); }
        else if (st != S.tpStStamp) {
            std::string text;
            if (sz > (long long)tpl::MAX_STATE || !hlReadAll(p, tpl::MAX_STATE, text)) S.tpStWhy = "state.json over 16 MiB / unreadable (kept the last copy)";
            else { long long st2 = -1, sz2 = -1; time_t mt2 = 0; hlStampOf(p, st2, mt2, sz2);
                tpl::St T = tpl::parseState(text, S.mkt);
                if (st2 != st) S.tpStWhy = "torn read (kept the last copy)";
                else if (!T.ok && S.tpSt.ok) S.tpStWhy = "state.json " + T.why + " (kept the last copy)";
                else if (T.ok && !T.session.empty() && T.session != S.view.session) { S.tpSt = tpl::St(); S.tpSt.why = "for session " + T.session; S.tpStStamp = st; S.tpStWhy = S.tpSt.why; }
                else { S.tpSt = T; S.tpStStamp = st; S.tpStWhy = T.ok ? T.why + " " + T.nowCt : T.why; } }
        }
    }
    S.tpPlan = tpl::build(S.tpHtf, S.tpHtfMtime > 0 && (long long)(now - S.tpHtfMtime) > tpl::HTF_STALE_S, S.tpSt, S.mkt);
}

// (2.4.0, audit C finding 8) the regime's ONE MenthorQ source: GammaProfile-MQ-<MKT>.csv (the bridge writes it with every grid; the
// HVL0 strike = the "HVL 0D" line the Dealer Profile draws from the same snapshot). Bounded read, re-read only when its stamp changes,
// at most every 5 s; a torn / garbled file keeps the last good book.
void HodLod::loadHvl(HLState& S)
{
    time_t now = time(nullptr);
    if (S.hvlStamp != -2 && now - S.hvlChecked < 5) return;
    S.hvlChecked = now;
    std::string p = flexPath("GammaProfile-MQ-" + S.mkt + ".csv");
    if (p.empty()) { S.hvl = hlg::HvlBook(); S.hvlWhy = "no profile folder"; S.hvlStamp = -1; return; }
#ifdef _WIN32
    struct _stat64 st; bool ok = _stat64(p.c_str(), &st) == 0;
#else
    struct stat st; bool ok = stat(p.c_str(), &st) == 0;
#endif
    long long stamp = ok ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
    if (stamp == S.hvlStamp) return;
    S.hvlStamp = stamp;
    if (!ok) { S.hvl = hlg::HvlBook(); S.hvlWhy = "GammaProfile-MQ-" + S.mkt + ".csv missing: no regime"; S.gmBook = gml::Book(); S.gmBookWhy = "missing"; return; }
    if ((long long)st.st_size > (long long)hlg::MAX_BYTES) { S.hvl = hlg::HvlBook(); S.hvlWhy = "over 64 KiB: ignored"; S.gmBook = gml::Book(); S.gmBookWhy = "over 64 KiB"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) { S.hvlStamp = -2; S.hvlWhy = "unreadable (kept the last copy)"; return; }
        text.resize(hlg::MAX_BYTES + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); }
    {   // (2.39.0) the gamma line's book from the same text: a garbled read keeps the last good book (another market / no strikes clear it)
        gml::Book G = gml::parseBook(text, S.mkt); G.arrivedCt = hlLocalAbs((time_t)st.st_mtime);
        if (G.ok || !S.gmBook.ok || G.why == "book is for another market") { S.gmBook = G; S.gmBookWhy = G.ok ? (G.why.empty() ? std::string("ok") : G.why) : G.why; }
        else S.gmBookWhy = "garbled (" + G.why + "): kept the last good book";
    }
    hlg::HvlBook B = hlg::parseHvl(text, S.mkt);
    B.arrivedCt = hlLocalAbs((time_t)st.st_mtime);   // (2.9.2) when the set arrived here (CT wall s)
    if (!B.ok && S.hvl.ok && B.why != "no HVL0 strike in the book" && B.why != "book is for another market") { S.hvlWhy = "garbled (" + B.why + "): kept the last good book"; S.hvlStamp = -2; return; }
    S.hvl = B; S.hvlWhy = B.ok ? std::string() : B.why;
}
// (2.37.0) THE SPOKEN SWEEP ALERTS: ONE hub per DLL - every chart of every market shares it, so several charts / timeframes of a market speak
// a sweep once and two clips never talk over each other. This is deliberate cross-chart state (the per-chart rule does not apply), guarded.
static std::mutex g_svMu; static svx::Hub g_sv;
#if defined(_WIN32) && !defined(HL_TEST_SOUND)
#if defined(_MSC_VER)
#pragma comment(lib, "winmm.lib")
#endif
static bool hlPlayFile(const std::string& path) { return PlaySoundA(path.c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT) != FALSE; }
static bool hlPlayFallback() { return PlaySoundA("SystemAsterisk", NULL, SND_ALIAS | SND_ASYNC | SND_NODEFAULT) != FALSE; }   // a short system sound when a clip is missing
#else
static int hl_test_played = 0, hl_test_fallbacks = 0;
static bool hlPlayFile(const std::string&) { ++hl_test_played; return true; }
static bool hlPlayFallback() { ++hl_test_fallbacks; return true; }
#endif
// the CT wall clock now (this PC's local time = Central, as everywhere in this plugin), as CT wall-clock seconds
static long long hlNowCt()
{
    time_t t = time(nullptr); return hlLocalAbs(t);
}

// (2.0.2) the header's Regime / Expiry segments, rebuilt every draw so the countdown stays current (CT clock of this PC)
// (2.4.0) Regime = the HVL0 book vs the last closed close (one source with the Dealer Profile), aged by Fresh.h: STALE -> "Regime: STALE"
// (grey; the header shortens it to "Reg: STALE"); no book / no HVL0 -> no regime part ("Reg: --" with a trend, as before)
static void hlSessSegs(HLState& S)
{
    S.view.sessSegs.clear();
    S.regSign = 0; S.regV = fr::Verdict();
    if (S.hvl.ok) {
        S.regV = fr::judgeArrived(fr::K_MQ_LEVELS, S.hvl.asofCt, S.hvl.arrivedCt, hlNowCt());   // (2.9.2) by arrival: overnight MenthorQ's as-of lags ~20 min
        const int sg = hlg::regimeSign(S.hvl, S.lastClose);
        if (S.regV.stale()) S.view.sessSegs.push_back(hl::Seg{ "Regime: STALE", hl::C_GREY });
        else if (sg != 0) {
            S.regSign = sg;
            S.view.sessSegs.push_back(hl::Seg{ sg < 0 ? "Regime: Negative" : "Regime: Positive", sg < 0 ? hl::C_RED : hl::C_GREEN });
        }
    }
    if (S.sessExp.size() == 5) {
        int e = atoi(S.sessExp.substr(0, 2).c_str()) * 60 + atoi(S.sessExp.substr(3, 2).c_str());
        time_t t = time(nullptr); struct tm lt;
#ifdef _WIN32
        localtime_s(&lt, &t);
#else
        localtime_r(&t, &lt);
#endif
        int now = lt.tm_hour * 60 + lt.tm_min, left = e - now; if (now >= 17 * 60) left = e + 1440 - now;
        char b[64]; int h12 = (e / 60) % 12 == 0 ? 12 : (e / 60) % 12;
        if (left > 0) snprintf(b, sizeof b, "Expiry %d:%02d %s (in %dh %02dm)", h12, e % 60, e >= 720 ? "PM" : "AM", left / 60, left % 60);
        else snprintf(b, sizeof b, "Expiry %d:%02d %s (expired)", h12, e % 60, e >= 720 ? "PM" : "AM");
        S.view.sessSegs.push_back(hl::Seg{ b, left > 0 && left <= 60 ? hl::C_AMBER : hl::C_GREY });
    }
}

// (2.0.5) the header's trend: vtl::fromChart on the CLOSED bars (B never holds the forming bar), RTH, of the latest RTH session among
// them - the live one, or the prior one while the table shows it (overnight / before the open). Same rule and VWAP arithmetic as the
// Tape Reader TREND vote and lsSessionVWAP; a chart without volume weights every bar equally (as the timing features do).
static void hlTrend(HLState& S, const std::vector<hl::Bar>& B, long long per)
{
    S.view.trendLvl = 0; S.view.trendReady = false; S.view.trendBars = 0; S.view.trendVia.clear();
    int om = 0, cm = 0;
    if (B.empty() || per <= 0 || !svl::rthOf(S.mkt.c_str(), om, cm)) return;
    std::vector<svl::Bar> vb; vb.reserve(B.size());
    for (size_t i = 0; i < B.size(); i++) {
        const long long a = B[i].absEnd; long d = (long)(a >= 0 ? a / 86400 : (a - 86399) / 86400);
        svl::Bar x; x.days = d; x.endSec = (int)(a - (long long)d * 86400); x.h = (float)B[i].h; x.l = (float)B[i].l; x.c = (float)B[i].c;
        x.v = std::isfinite(B[i].v) && B[i].v > 0 ? B[i].v : 1.0; vb.push_back(x);
    }
    int k = (int)vb.size();
    while (k > 0 && svl::classify(vb[(size_t)k - 1].days, vb[(size_t)k - 1].endSec, (int)per, om, cm).kind != svl::RTH) k--;
    if (k <= 0) return;
    const vtl::Trend t = vtl::fromChart(vb, k, (int)per, om, cm, svl::RTH);
    S.view.trendReady = t.ready; S.view.trendLvl = t.ready ? vtl::level(t) : 0; S.view.trendBars = t.bars;
    S.view.trendVia = t.ready ? hl::csvSafe(t.strength == vtl::STR_STRONG ? std::string(vtl::strengthLabel(t)) : std::string(vtl::viaLabel(t))) : std::string();
}

static bool hlAppend(const std::string& p, const std::string& header, const std::string& text);   // (2.7.0) defined with the pre-open record below
// (2.7.0) the DAY TYPE (DayTypeLogic.h): today's CLOSED RTH bars only (the live session; nothing outside RTH / before the open), the
// per-market params from LRA-DayType-<MKT>.csv (strict; missing = defaults), shown in the header trend while called and SHOW != LOG
static void hlDayType(HLState& S, const std::vector<hl::Bar>& B, long long per, long long nowCt)
{
    S.view.dayText.clear(); S.view.dayHover.clear(); S.day = dtl::Result();
    const mp::Params P = mp::get("DayType", S.mkt);
    dtl::Params dp; dp.ibMin = (int)mp::num(P, "IB_MIN", 60, 15, 120); dp.extX = mp::num(P, "EXT_X", 1.5, 1.0, 5.0); dp.vwapHold = mp::num(P, "VWAP_HOLD", 0.80, 0.5, 1.0);
    dp.closePct = mp::num(P, "CLOSE_PCT", 0.35, 0.05, 0.5); dp.rotX = mp::num(P, "ROT_X", 1.25, 1.0, 3.0); dp.rotCross = (int)mp::num(P, "ROT_CROSS", 4, 1, 50);
    dp.rotMin = (int)mp::num(P, "ROT_MIN", 120, 60, 400); dp.mboTells = (int)mp::num(P, "MBO_TELLS", 0, 0, 1); dp.show = mp::mode(P, "SHOW", mp::SHOWQ) != mp::LOG ? 1 : 0;
    S.dayP = dp; S.dayParamWhy = P.missing ? "LRA-DayType-" + S.mkt + ".csv missing - defaults" : P.why;
    int om = 0, cm = 0;
    if (B.empty() || per <= 0 || nowCt <= 0 || !svl::rthOf(S.mkt.c_str(), om, cm)) { S.dayLine = "DAYTYPE," + std::string(dtl::VERSION) + ",no RTH hours / bars"; return; }
    const long long today = nowCt / 86400;
    std::vector<dtl::Bar> v;
    for (size_t i = 0; i < B.size(); i++) {
        const long long a = B[i].absEnd; if (a / 86400 != today) continue;
        const int endMin = (int)((a % 86400) / 60) - om; const int startMin = endMin - (int)(per / 60);
        if (startMin < 0 || endMin > cm - om) continue;          // RTH bars only (bar END stamps)
        dtl::Bar b; b.h = B[i].h; b.l = B[i].l; b.c = B[i].c; b.v = std::isfinite(B[i].v) ? B[i].v : 0; b.endMin = endMin; v.push_back(b);
    }
    S.day = dtl::classify(v, dp);
    S.dayLine = dtl::statusLine(S.day, dp) + (S.dayParamWhy.empty() ? "" : "," + S.dayParamWhy);
    if (S.day.kind == dtl::NONE || !dp.show) return;
    S.view.dayText = S.day.text;
    S.view.dayCol = S.day.kind == dtl::TREND_UP ? hl::C_GREEN : S.day.kind == dtl::TREND_DN ? hl::C_RED : hl::C_SLATE;
    const std::vector<std::string> h = dtl::hover(S.day);
    for (size_t i = 0; i < h.size(); i++) S.view.dayHover.push_back(hl::Line{ hl::Seg{ h[i], i == 0 ? S.view.dayCol : (h[i].compare(0, 4, "  + ") == 0 ? hl::C_SLATE : hl::C_GREY) } });
}

void HodLod::recompute(HLState& S, long n)
{
    S.recomputes++;
    S.pdDraw.clear(); S.stHist.clear(); S.pdWhy = "PRIORDAY,not run (no bars yet)";   // (2.65.0 review) never kept from another symbol / bar size
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000) { S.state = "chart tick size unavailable"; S.have = false; return; }
    tick = std::round(tick * 1e9) / 1e9;      // the float property, back to its decimal value (0.0005 not 0.000500000024)
    RTARRAYI dt(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
    if ((long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.state = "price arrays unavailable"; S.have = false; return; }
    auto absOf = [&](int i) {
        struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dt[i], &t);
        return hl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
    };
    // bar size from the chart's own stamps (bar END): the smallest positive gap of the last 40 bars
    long long per = 0, prev = absOf((int)n - 1);
    for (int i = (int)n - 2; i >= 0 && i >= (int)n - 41; i--) { long long a = absOf(i), d = prev - a; if (d > 0 && (per == 0 || d < per)) per = d; prev = a; }
    if (per <= 0) { S.state = "bar size unknown"; S.have = false; return; }
    if (per > 900) { S.state = "needs bars of 15 minutes or less"; S.have = false; return; }
    // the closed bars (a later bar exists: all but the last) back to 21 calendar days (time cutoff, #23), at most 40,000 bars (#40)
    const int lastClosed = (int)n - 2;
    long long cutoff = absOf(lastClosed) - 21LL * 86400;
    int start = lastClosed;
    while (start > 0 && lastClosed - start < 40000) { long long a = absOf(start - 1); if (a < cutoff) break; start--; }
    std::vector<hl::Bar> B; B.reserve((size_t)(lastClosed - start + 1));
    RTARRAYI vo(barVolume);                   // (HL101) volume for hlr::timing's VWAP trend; missing -> equal weights, flagged
    const bool haveVol = (long)vo.count >= n;
    for (int i = start; i <= lastClosed; i++) {
        hl::Bar b; b.absEnd = absOf(i); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i];
        b.v = haveVol ? (double)vo[i] : NAN;
        B.push_back(b);
    }
    if (!B.empty()) { S.lastClosedAbs = B.back().absEnd; S.lastClose = B.back().c; }
    {   // (2.36.0) the Now levels line's bars: this session's closed bars + the forming one (n - 1); widened live in the draw
        const long long fEnd = absOf((int)n - 1), s0 = tsig::sessionStart(fEnd - 1);
        S.nlBars.clear();
        for (const hl::Bar& b : B) if (b.absEnd > s0) S.nlBars.push_back(nowl::Bar{ b.absEnd, b.o, b.h, b.l, b.c, std::isfinite(b.v) ? b.v : 0.0 });
        S.stHist.clear();   // (2.65.0) HodLodStops 1.4.0: a PDH / PDL gone through after the prior RTH close, a PWH / PWL earlier this week
        for (const hl::Bar& b : B) if (b.absEnd > s0 - 6LL * 86400 && b.absEnd <= s0) S.stHist.push_back(stp::Bar{ b.absEnd, b.h, b.l, b.c, b.o });
        nowl::Bar f; f.t = fEnd; f.o = op[(int)n - 1]; f.h = hi[(int)n - 1]; f.l = lo[(int)n - 1]; f.c = cl[(int)n - 1]; S.nlBars.push_back(f);
        S.nlFh = f.h; S.nlFl = f.l; S.nlMs = -1;
        // (2.44.0) the 3-hour S / R from the chart's own bars (the lines lsHtfSR draws): the walk over the closed bars is kept until a new bar closes;
        // the forming bar joins a copy on every calc
        if (!hsr::periodOk((int)per)) { S.nlHtf.clear(); S.nlHtfWhy = "bar size not a divisor of 4 hours"; }
        else {
            const long long hk = B.empty() ? 0 : B.back().absEnd * 4 + (long long)(B.size() % 4);
            if (hk != S.nlHtfKey || S.nlHtfN != (int)B.size()) { S.nlHtfW.reset(); for (const hl::Bar& b : B) { hsr::Bar q; q.t = b.absEnd; q.h = b.h; q.l = b.l; q.c = b.c; S.nlHtfW.add(q, (int)per); } S.nlHtfKey = hk; S.nlHtfN = (int)B.size(); }
            hsr::Walk w2 = S.nlHtfW; hsr::Bar q; q.t = f.t; q.h = f.h; q.l = f.l; q.c = f.c; if (q.h < q.l) std::swap(q.h, q.l);
            const hsr::Snap sn = w2.add(q, (int)per); S.nlHtf = hsr::standing(sn, tick); S.nlHtfWhy = hsr::statusText(sn, tick, (int)w2.HB.size(), (int)per);
        }
    }
    if (!B.empty()) { S.selfBar = sa::Bar{ B.back().absEnd, B.back().o, B.back().h, B.back().l, B.back().c }; }   // (2.9.0) self-awareness: the closed bar   // (2.4.0) the regime's price + the Market State's bar
    hl::Cfg c; c.mkt = S.mi; c.per = per; c.tick = tick; c.readOpen = hl::readOpenFor(S.mi); c.readN = hl::readNFor(S.mi);
    std::vector<hl::ReadRow> rows;
    hl::ProjLock lock;   // (1.1.6) the target stays where it was set until the 1st extreme is taken out
    hl::Tracker T = hl::runBars(c, B, B.size(), &rows, &lock);
    hl::ReadOut rd = rows.empty() ? hl::ReadOut() : rows.back().out;
    S.view = hl::buildView(T, rd, &rows, &S.mq, &lock);
    {   // (2.29.0) this market's session move (5:00 PM open) over its average session range, from the same closed bars
        std::vector<mkm::Bar> mb; mb.reserve(B.size()); for (const hl::Bar& b : B) mb.push_back(mkm::Bar{ b.absEnd, b.o, b.h, b.l, b.c });
        S.mk = mkm::compute(mb);
        S.mkCob = mkm::Cob(); S.mkCobN = 0;   // (2.30.0) the latest drawn Cob of this session, alive until a close beyond its origin
        try { const std::string cp = flexPath("CobSignal-" + S.mkt + "-" + std::to_string(per) + "-live.csv"); std::string ct; long long cst = 0;
            if (!cp.empty() && hlSmallRead(cp, 512 * 1024, ct, cst)) { const std::vector<mkm::Cob> cc = mkm::parseCobs(ct); S.mkCobN = (int)cc.size(); S.mkCob = mkm::liveCob(cc, mb); } } catch (...) {}
    }
    hlTrend(S, B, per);                       // (2.0.5) "Regime: Neg / Uptrend" - the trend from the closed bars only (no repaint)
    hlDayType(S, B, per, hlNowCt());          // (2.7.0) the day type (header trend text while called), from the same closed bars
    {   // (2.17.0, Rassul 2026-11-02 14:31 CT) the HTF trend (60m / session efficiency) + RS (RSI 14 vs itself) from the same closed bars
        std::vector<htf::In> hb; hb.reserve(B.size()); for (const hl::Bar& b : B) hb.push_back(htf::In{ b.absEnd, b.c });
        const htf::Out o = htf::compute(hb); S.htf = o; S.view.htf.clear();
        auto col = [](int d) { return d > 0 ? hl::C_GREEN : d < 0 ? hl::C_RED : hl::C_SLATE; };
        // (2.17.3, Rassul 14:49 CT) "| Dly: Dn, Wk | Hrly: Side, Wk | 3m: Dn, Wk" - timeframe: trend, RS word
        auto group = [&](const char* lab, bool ok, double er, bool rsOk, double r) {
            int d = 0; S.view.htf.push_back(hl::Seg{ lab, hl::C_GREY });
            S.view.htf.push_back(ok ? hl::Seg{ htf::trendText(er, d) + (rsOk ? "," : ""), col(d) } : hl::Seg{ "-", hl::C_SLATE });
            if (ok) { if (rsOk) { const std::string w = htf::rsWord(r, d); S.view.htf.push_back(hl::Seg{ w, col(d) }); } } };
        if (hl::HDR_DLY) group("Dly:", o.dOk, o.dEr, o.dRsOk, o.dRsi);   // (2.23.0) the daily trend is not shown
        if (S.rbox.ok && S.rbox.trend.text.compare(0, 12, "Hrly Trend: ") == 0) {   // (2.25.0) "Hrly: Up, above 7607" - the read's hourly trend + breakout level (moved here from the read box)
            S.view.htf.push_back(hl::Seg{ "Hrly:", hl::C_GREY }); S.view.htf.push_back(hl::Seg{ S.rbox.trend.text.substr(12), S.rbox.trend.col == rbx::GREEN ? hl::C_GREEN : S.rbox.trend.col == rbx::RED ? hl::C_RED : hl::C_SLATE });
        } else group("Hrly:", o.hOk, o.hEr, o.hRsOk, o.hRsi);
        {   // the chart's own bar size ("3m:"): (2.17.4, Rassul 14:55 CT "the trend shouldn't be displayed twice so use Dntrend") its trend = his
            // VWAP trend (the header's old "Downtrend" text, now shown only here), RS = RSI 14 of the chart bars; the day type (when called) after it
            const std::string ml = std::to_string((long long)(per / 60 > 0 ? per / 60 : 1)) + "m:";
            if (S.view.trendReady) {
                const int lv = S.view.trendLvl; const char* tw = lv >= 2 ? "StrUp" : lv == 1 ? "Up" : lv == -1 ? "Dn" : lv <= -2 ? "StrDn" : "Side";
                int d = 0; S.view.htf.push_back(hl::Seg{ ml, hl::C_GREY });
                S.view.htf.push_back(hl::Seg{ std::string(tw) + (o.mRsOk ? "," : ""), col(lv > 0 ? 1 : lv < 0 ? -1 : 0) });
                if (o.mRsOk) { const std::string w = htf::rsWord(o.mRsi, d); S.view.htf.push_back(hl::Seg{ w, col(d) }); }
            } else group(ml.c_str(), o.mOk, o.mEr, o.mRsOk, o.mRsi);
            if (!S.view.dayText.empty()) {   // "Dntrend . Trend day ?" -> "Trend day ?" (the trend word is already in the 3m group)
                std::string k = S.view.dayText; const size_t p = k.rfind('\xB7'); if (p != std::string::npos) { k = k.substr(p + 1); while (!k.empty() && k[0] == ' ') k.erase(0, 1); }
                (void)k; }   // (2.17.5, Rassul 15:14 CT) the day type is no longer shown in the header (crossed out)
            if (S.rbox.ok && S.rbox.day.text.compare(0, 5, "Day: ") == 0) {   // (2.25.0) "Day: Nor 35%, favours CoB" - the read's Day line (moved here from the read box)
                S.view.htf.push_back(hl::Seg{ "Day:", hl::C_GREY }); S.view.htf.push_back(hl::Seg{ S.rbox.day.text.substr(5), hl::C_SLATE }); }
        }
    }
    {   // (2.7.0) the day-type log for the nightly: one line each time the call changes (a restart logs the current call once again)
        const std::string key = std::to_string(hlNowCt() / 86400) + "," + std::to_string(S.day.kind);
        if (S.day.ready && key != S.dayLoggedKey && !B.empty()) {
            const std::string p = flexPath("HodLod\\DayType-" + S.mkt + ".csv");
            const long long a = B.back().absEnd; char ts[32]; std::snprintf(ts, sizeof ts, "%lld,%02d:%02d", a / 86400, (int)((a % 86400) / 3600), (int)((a % 3600) / 60));
            if (!p.empty() && hlAppend(p, "# lsHodLod day type log: D,<CT day number>,<bar end HH:MM>,<status fields>", std::string("D,") + ts + "," + S.dayLine + "," + hl::HL_VERSION + "\n")) { S.dayLoggedKey = key; S.dayLogs++; }
            else S.dayLogFails++;
        }
    }
    computeFx(S, n, per);                     // (2.0.0) the 1st Extreme model on the same chart (this recompute's bar size)
    S.view.fxSegs = hlfx::headerLine(S.fxView, S.fxHave);
    S.projIdx = -1;                           // (1.1.0) the 1st extreme's bar on this chart, matched by its END stamp
    if (S.view.projOk) for (size_t j = B.size(); j-- > 0;) if (B[j].absEnd == S.view.projFromEnd) { S.projIdx = start + (int)j; break; }
    if (S.view.projOk && S.projIdx >= start && tick > 0) {   // (2.2.2) the first closed bar after the 1st extreme that traded through the target
        const double tgt = (double)S.view.projTo * tick;
        for (size_t j = (size_t)(S.projIdx - start) + 1; j < B.size(); ++j) {
            if (S.view.projUp ? B[j].h >= tgt - tick * 0.5 : B[j].l <= tgt + tick * 0.5) {
                S.view.projHit = true; S.view.projHitMod = (int)(((B[j].absEnd - per) % 86400 + 86400) % 86400 / 60);
                for (size_t q = 0; q < S.view.headLeftSegs.size(); q++)
                    if (S.view.headLeftSegs[q].s.find(S.view.projTxt) != std::string::npos) { S.view.headLeftSegs[q].s = "   " + S.view.projTxt + " hit " + hl::clk(S.view.projHitMod); S.view.headLeftSegs[q].col = hl::C_DIM; }
                break;
            }
        }
    }
    if (!S.mqWhy.empty()) S.view.mqWhy = S.mqWhy + (S.view.mqWhy.empty() ? "" : "; " + S.view.mqWhy);
    S.rd = rd; S.per = per; S.tick = tick; S.have = S.view.has || !S.view.header.empty();
    delete S.T; S.T = new hl::Tracker(T);
    S.state = S.view.has ? (S.view.prior ? "prior session shown" : (S.view.complete ? "RTH complete" : "RTH live")) : "waiting for the RTH open";
    if (start > 0 && lastClosed - start >= 40000) S.state += " (history capped at 40,000 bars)";
    writeFiles(S, rows);
    writeProj(S);
    writeFirstCall(S, rows);
    computeRead(S, B, per);                   // (2.20.0) the chart read from the same closed bars
    if (S.mi >= 0) {   // (2.21.0) the HOD / LOD CONFIRM badges (HodLodConfirm.h): the closed bars of the last 35 calendar days (14 prior RTH sessions
        // + holidays; the replay test shows 34 days give the same badges as the full history), in ticks; a session cut by the first
        // loaded bar never feeds the ADR. Every usable session's badges go to the record once (lsFlexLevels\HodLod\Confirm-<MKT>-<per>s.csv);
        // what is drawn = the record + this pass, so a badge stays exactly as drawn after the window slides or IRT restarts (no repaint).
        const long long cut2 = absOf(lastClosed) - 35LL * 86400;
        int s2 = lastClosed; while (s2 > 0 && lastClosed - s2 < 60000) { if (absOf(s2 - 1) < cut2) break; s2--; }
        std::vector<hcf::Bar> CB; CB.reserve((size_t)(lastClosed - s2 + 1));
        auto tk = [&](double v) { return (long long)std::llround(v / tick); };
        for (int i = s2; i <= lastClosed; i++) CB.push_back(hcf::Bar{ absOf(i), tk(hi[i]), tk(lo[i]), tk(cl[i]), tk(op[i]) });
        const hl::Mkt& K = hl::MKTS[S.mi];
        const std::vector<hcf::Session> SS = hcf::sessions(CB, per, K.open, K.close);
        S.cfPath = flexPath("HodLod\\Confirm-" + S.mkt + "-" + std::to_string(per) + "s.csv");
        std::map<std::string, std::string> rec;   // key -> the record line (day,side,ext hh:mm) -> conf hh:mm,price
        {   std::string txt; long long st = -1;
            if (!S.cfPath.empty() && hlSmallRead(S.cfPath, 512 * 1024, txt, st)) {
                std::istringstream is(txt); std::string ln;
                while (std::getline(is, ln)) { if (ln.size() < 30 || ln[0] != 'B' || ln[1] != ',') continue;
                    std::vector<std::string> f; std::string x; std::istringstream ls(ln); while (std::getline(ls, x, ',')) f.push_back(x);
                    if (f.size() < 7 || f[1].size() != 8 || (f[2] != "HOD" && f[2] != "LOD") || f[3].size() != 5 || f[4].size() != 5) continue;
                    rec[f[1] + "," + f[2] + "," + f[3]] = f[4] + "," + f[5]; }
            } else if (st >= 0) S.cfWhy = "record over 512 KiB - not read";
            S.cfStamp = st;
        }
        int logged = 0, fails = 0;
        for (const hcf::Session& s : SS) for (const hcf::Badge& g : s.badges) {
            const std::string k = hcf::key(s, CB, g); if (rec.count(k)) continue;
            if (!S.cfPath.empty() && hlAppend(S.cfPath, "# lsHodLod confirm badges: B,<day yyyymmdd>,HOD|LOD,<extreme bar end HH:MM>,<confirm bar end HH:MM>,<price>,<ADR>,<plugin>",
                                              hcf::recordLine(s, CB, g, tick, K.dec, (std::string("lsHodLod ") + hl::HL_VERSION).c_str()))) {
                char px[48]; std::snprintf(px, sizeof px, "%.*f", K.dec, (double)g.px * tick); rec[k] = hcf::hm(CB[(size_t)g.conf].absEnd) + "," + px; logged++;
            } else fails++;
        }
        S.cfLogs += logged; S.cfFails += fails;
        S.cfDraw.clear(); S.cfFromRec = 0;
        auto idxOf = [&](long long a) { size_t lo2 = 0, hi2 = CB.size(); while (lo2 < hi2) { size_t m = (lo2 + hi2) / 2; if (CB[m].absEnd < a) lo2 = m + 1; else hi2 = m; } return lo2 < CB.size() && CB[lo2].absEnd == a ? (int)lo2 : -1; };
        for (const auto& kv : rec) {   // the record (this pass's badges are in it already, unless the write failed - below)
            const std::string& k = kv.first; const int y = std::atoi(k.substr(0, 4).c_str()), mo = std::atoi(k.substr(4, 2).c_str()), d = std::atoi(k.substr(6, 2).c_str());
            const long long day = hl::daysFromCivil(y, mo, d) * 86400;
            const long long ae = day + std::atoi(k.substr(13, 2).c_str()) * 3600 + std::atoi(k.substr(16, 2).c_str()) * 60;
            const long long ac = day + std::atoi(kv.second.substr(0, 2).c_str()) * 3600 + std::atoi(kv.second.substr(3, 2).c_str()) * 60;
            const int ie = idxOf(ae), ic = idxOf(ac); if (ie < 0 || ic < ie) continue;
            S.cfDraw.push_back(HLState::CfDraw{ k.compare(9, 3, "HOD") == 0, s2 + ie, s2 + ic, std::atof(kv.second.substr(6).c_str()) }); S.cfFromRec++;
        }
        for (const hcf::Session& s : SS) for (const hcf::Badge& g : s.badges) if (!rec.count(hcf::key(s, CB, g)))   // write failed: still drawn this pass
            S.cfDraw.push_back(HLState::CfDraw{ g.hod, s2 + g.ext, s2 + g.conf, (double)g.px * tick });
        {   // (2.65.0, Rassul 2026-12-13 16:34 CT "can you make sue the hod and lod badges are placed on prior days so i can check them", 18:29 "go")
            // the RTH HOD / LOD candle of each of the last 7 sessions before today (today = the trade day of the last closed bar, unless its RTH is over)
            const long long lastE = CB.empty() ? 0 : CB.back().absEnd; long long td = hcf::tradeDayOf(lastE);
            if (lastE >= td * 86400 + (long long)K.close * 60 || hlNowCt() >= td * 86400 + (long long)K.close * 60) td++;   // today's RTH is over (or a half day's clock is past the close): it is a prior day now
            const std::vector<hcf::DayExt> X = hcf::priorExtremes(CB, SS, per, K.open, td, 7);
            S.pdDraw.clear(); std::string t;
            for (const hcf::DayExt& d : X) {
                S.pdDraw.push_back(HLState::PdDraw{ true, s2 + d.hi, (double)d.hpx * tick }); S.pdDraw.push_back(HLState::PdDraw{ false, s2 + d.lo, (double)d.lpx * tick });
                t += std::string(t.empty() ? "" : "; ") + hcf::ymd(d.day).substr(4) + " HOD " + hcf::hm(CB[(size_t)d.hi].absEnd) + " LOD " + hcf::hm(CB[(size_t)d.lo].absEnd); }
            S.pdWhy = "PRIORDAY," + std::string(hcf::VERSION) + ",days " + std::to_string(X.size()) + " before " + hcf::ymd(td) + " : " + (t.empty() ? std::string("none") : t);
        }
        const hcf::Session* L2 = SS.empty() ? nullptr : &SS.back();
        char ad[48] = "-"; if (L2 && std::isfinite(L2->adrT)) std::snprintf(ad, sizeof ad, "%.*f", K.dec, L2->adrT * tick);
        std::string today; if (L2) for (const hcf::Badge& g : L2->badges) today += std::string(today.empty() ? "" : " ") + (g.hod ? "HOD " : "LOD ") + hcf::hm(CB[(size_t)g.ext].absEnd) + ">" + hcf::hm(CB[(size_t)g.conf].absEnd);
        S.cfWhy = std::string("CONFIRM,") + hcf::VERSION + ",rule close " + std::to_string(hcf::K).substr(0, 4) + " ADR back + held " + std::to_string(hcf::HOLD_SEC / 60) + " min,bars " + std::to_string(CB.size())
                + ",sessions " + std::to_string(SS.size()) + ",last " + (L2 ? hcf::ymd(L2->day) : std::string("-")) + " adr " + ad + (L2 && !L2->why.empty() ? " (" + L2->why + ")" : std::string())
                + ",today " + (today.empty() ? std::string("none") : today) + ",record " + std::to_string(rec.size()) + " (+" + std::to_string(logged) + " now, fails " + std::to_string(S.cfFails) + ")";
        {   // (2.71.0) the ADR section's sessions (Asia, London, Day): the kept ones (lsFlexLevels\HodLod\DayRange-<MKT>.csv) + the chart's own; a finished one that is new or different is kept
            try {
            const hadr::Days C = hadr::ofChart(CB, per, K.open, K.close, tick); hadr::Days keep; std::string why; bool unread = false; const std::string p = flexPath("HodLod\\DayRange-" + S.mkt + ".csv");
            const auto load = [&](const std::string& f, const char* name) { std::string txt; long long st = -1; if (f.empty() || !hlSmallRead(f, 64 * 1024, txt, st)) { if (st >= 0) unread = true; why = st < 0 ? "no file yet" : "file not read"; return false; }
                if (!hadr::parse(txt, S.mkt, K.open, K.close, keep)) { why = "file of other session hours: started again"; return false; } why = std::string(name) + " " + std::to_string(keep.size()) + " sessions"; return true; };
            if (!load(p, "file") && !unread && !p.empty()) { const std::string w0 = why; if (!load(p + ".bak", "the file before it,")) why = unread ? std::string("the file before it not read") : w0; }   // (review) a crash between the two renames of a write leaves only the .bak: never start again beside it
            if (hadr::merge(keep, C, hlNowCt(), K.open, K.close, tick) && !p.empty() && !unread && per <= 900) { hl::FileOps F; if (hl::writeAtomic(F, p, hadr::text(keep, S.mkt, K.open, K.close, K.dec + 1))) S.adrWrites++; else S.adrFails++; }   // a file that is there but cannot be read is never written over
            for (const auto& q : C) hadr::over(keep, q, tick);
            S.adrAll.swap(keep); S.adrFile = why + ",chart " + std::to_string(C.size()) + ",together " + std::to_string(S.adrAll.size());
            } catch (...) { S.adrAll.clear(); S.adrFile = "fault"; }   // (review) the section alone: the rest of the box stays
        }
    }
    S.firstPass = false;
}

// (2.22.0) the READ BOX left column (ReadBox.h): HTF / Day / Lvl / Mkt / Lmt from the closed bars (60-min bars built from them), the
// Range Day read (rdOut), his level files (LRA-KeyLevels / LRA-Dealer / LRA-Levels + LRA-VolLevels) and lsDeltaProfile's DECIDED
// signals (lsFlexLevels\DeltaProfile\<MKT>-<SYM>-<spb>-signals-<day>.csv, today's and yesterday's file). Native IRT data only.
void HodLod::computeReadBox(HLState& S, const std::vector<hl::Bar>& B, long long per)
{
#ifdef _WIN32
    const std::string sep = "\\";
#else
    const std::string sep = "/";
#endif
    rbx::In I; I.mkt = S.mkt; I.dec = hl::MKTS[S.mi].dec; I.per = per; I.tick = S.tick > 0 ? S.tick : NAN;   // (2.32.0) the level line's distance in ticks
    I.openMin = hl::MKTS[S.mi].open; I.closeMin = hl::MKTS[S.mi].close;
    const size_t from = B.size() > 2400 ? B.size() - 2400 : 0;   // ~5 days of 3-min bars: the 60-min ZigZag / ATR history
    for (size_t i = from; i < B.size(); i++) { rbx::Bar b; b.t = B[i].absEnd; b.o = B[i].o; b.h = B[i].h; b.l = B[i].l; b.c = B[i].c; I.bars.push_back(b); }
    if (I.bars.size() < 3) { S.rbox = rbx::Out(); S.rbWhy = "no bars"; return; }
    const char* sy0 = getSymbol(); const std::string sym = sy0 ? sy0 : "";
    // levels: key + volume names go to the Lvl line, MenthorQ codes only to its "+" confluence
    const std::string dir = flexPath(""); std::vector<nl::Level> lv;
    if (!dir.empty()) lv = nl::levels(S.rbLv, dir, S.mkt, sym, (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(), (long long)std::time(nullptr));
    {   std::string t; long long st = -1;
        if (hlSmallRead(flexPath("LRA-VolLevels-" + S.mkt + ".csv"), 64 * 1024, t, st)) { if (st != S.rbVolStamp) { S.rbVolStamp = st; S.rbVol = t; } } else { S.rbVolStamp = st; S.rbVol.clear(); }
        // the volume file is for ONE session (DATE) and contract (SYMBOL): used only when both match
        std::string date, fsym; std::vector<nl::Level> vv; size_t a = 0;
        while (a < S.rbVol.size()) { size_t b = S.rbVol.find('\n', a); if (b == std::string::npos) b = S.rbVol.size(); const std::vector<std::string> c = nl::fields(S.rbVol.substr(a, b - a)); a = b + 1; double px;
            if (c.size() >= 2 && c[0] == "DATE") date = c[1]; else if (c.size() >= 2 && c[0] == "SYMBOL") fsym = c[1];
            else if (c.size() >= 4 && c[0] == "LEVEL" && nl::parseReal(c[3], px)) vv.push_back(nl::Level{ c[1], px }); }
        const long long key = rbx::sessionOf(I.bars.back().t); char d[16]; { const long long z = key + 719468, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
            const long long dd = doy - (153 * mp + 2) / 5 + 1, mm = mp + (mp < 10 ? 3 : -9), yy = yoe + era * 400 + (mm <= 2); std::snprintf(d, sizeof d, "%04lld-%02lld-%02lld", yy, mm, dd); }
        if (date == d && nl::sameContract(sym, fsym)) lv.insert(lv.end(), vv.begin(), vv.end()); }
    for (const nl::Level& x : lv) {
        size_t p0 = 0; const std::string& n = x.name;
        while (p0 <= n.size()) { size_t p1 = n.find('/', p0); if (p1 == std::string::npos) p1 = n.size(); std::string t = n.substr(p0, p1 - p0); p0 = p1 + 1;
            while (!t.empty() && t[0] == ' ') { t.erase(0, 1); }
            while (!t.empty() && t.back() == ' ') { t.pop_back(); }
            if (t == "PHH") t = "PhrH";
            if (t == "PHL") t = "PhrL";
            std::string u; for (char ch : t) if (ch != ' ') u += ch;
            if (rbx::isHigh(t) || rbx::isLow(t) || t == "DPoc" || t == "WPoc") I.levels.push_back(rbx::Level{ t, x.px });
            else if (u.rfind("CR", 0) == 0 || u.rfind("PS", 0) == 0 || u.rfind("HVL", 0) == 0 || u.rfind("GW", 0) == 0) I.mq.push_back(rbx::Level{ u.size() > 4 && u.back() == 'D' ? u.substr(0, u.size() - 1) : u, x.px }); }
    }
    S.rbLevels = (int)I.levels.size(); S.rbMq = (int)I.mq.size();
    // lsDeltaProfile's decided signals: today's and yesterday's record (the session crosses midnight UTC)
    {   const long long day = rbx::dayOf(I.bars.back().t); std::string all; long long stamp = 0; S.rbSigPaths.clear();
        for (long long dd = day - 1; dd <= day; dd++) { std::string t; long long st = -1;
            const std::string p = flexPath("DeltaProfile" + sep + S.mkt + "-" + sym + "-" + std::to_string(per) + "-signals-" + std::to_string(dd) + ".csv");
            if (!p.empty()) S.rbSigPaths.push_back(p);   // (2.31.0) the live Flow line watches the same files
            if (hlSmallRead(p, 2 * 1024 * 1024, t, st)) { all += t; stamp += st; S.rbSigPath = p; } }
        if (stamp != S.rbSigStamp) { S.rbSigStamp = stamp; S.rbSig = all; }
        I.sigs = rbx::parseSigs(S.rbSig); S.rbSigs = (int)I.sigs.size(); }
    // the day: lsHodLod's Range Day read (pre-open / 30-min) and the ATR(14) day range
    I.day.kind = S.rdOut.kind; I.day.pBig = S.rdOut.pBig; I.day.pSmall = S.rdOut.pSmall; I.day.xr = S.rdOut.xr; I.day.post = S.rdOut.post;
    I.day.adr = std::isfinite(S.view.rdAtr) && S.view.rdAtr > 0 ? S.view.rdAtr : S.view.adrTrim;
    { S.rbFlow = rbx::In(); S.rbFlow.mkt = I.mkt; S.rbFlow.dec = I.dec; S.rbFlow.per = I.per; S.rbFlow.tick = I.tick; S.rbFlow.sigs = I.sigs; const size_t nb = I.bars.size(); for (size_t q = nb >= 2 ? nb - 2 : 0; q < nb; q++) S.rbFlow.bars.push_back(I.bars[q]); S.rbFlowMs = -1; S.rbFlowStamp = -2; }   // (2.31.0)
    S.rbox = rbx::build(I); S.rbBookMs = -100000;   // (2.26.0) the draw re-reads the book at once
    S.rbWhy = S.rbox.why + ",levels " + std::to_string(S.rbLevels) + ",mq " + std::to_string(S.rbMq) + ",dp signals " + std::to_string(S.rbSigs) + ",book facts " + std::to_string(S.rbBookN) + ",day " + (S.rdOut.kind < 0 ? "none" : "ok");
}

// (2.20.0) the CHART READ (ChartRead.h): built from the closed bars at each recompute; a new read (3-min charts) is appended to
// lsFlexLevels\Reads\<MKT>-<yyyymmdd>.csv, its key kept in <MKT>-<yyyymmdd>.last so a restart never writes it twice
void HodLod::computeRead(HLState& S, const std::vector<hl::Bar>& B, long long per)
{
#ifdef _WIN32
    const std::string sep = "\\";
#else
    const std::string sep = "/";
#endif
    if (S.mi < 0 || B.empty()) { S.creadWhy = "no bars"; S.cread = crd::Read(); return; }
    std::string t; long long st = -1;
    if (hlSmallRead(flexPath("LRA-ReadParams-" + S.mkt + ".csv"), 64 * 1024, t, st)) { if (st != S.crParamStamp) { S.crParamStamp = st; S.crP = crd::parseParams(t, S.mkt); } }
    else { S.crParamStamp = st; S.crP = crd::Params(); S.crP.why = "no file"; }
    const long spb = getSecondsPerBar(); const std::string key = S.mkt + "-" + std::to_string(spb);
    std::string live; long long ls = -1;
    if (hlSmallRead(flexPath("CobSignal-" + key + "-live.csv"), 256 * 1024, live, ls)) { if (ls != S.crLiveStamp) { S.crLiveStamp = ls; S.crLive = live; S.crRec = crd::readTail(flexPath("CobSignal" + sep + key + ".csv")); } }
    else { S.crLiveStamp = ls; S.crLive.clear(); S.crRec.clear(); }
    crd::In I; I.mkt = S.mkt; I.openMin = hl::MKTS[S.mi].open; I.dec = hl::MKTS[S.mi].dec; I.per = per;
    const size_t from = B.size() > 700 ? B.size() - 700 : 0;
    for (size_t i = from; i < B.size(); i++) { crd::Bar b; b.t = B[i].absEnd; b.o = B[i].o; b.h = B[i].h; b.l = B[i].l; b.c = B[i].c; I.bars.push_back(b); }
    const hl::View& v = S.view; const double tick = S.tick;
    I.adr = v.adrTrim; I.onOk = v.onOk; I.onHi = (double)v.onHi * tick; I.onLo = (double)v.onLo * tick;
    I.side = v.side; I.lod = v.lod > 0 ? (double)v.lod * tick : NAN; I.hod = v.hod > 0 ? (double)v.hod * tick : NAN; I.lodMod = v.lodMod; I.hodMod = v.hodMod;
    I.sweptLod = v.sweptLod; I.sweptHod = v.sweptHod; I.P = S.crP;
    I.cobs = crd::parseCobs(S.crLive, S.crRec); S.crCobs = (int)I.cobs.size();
    S.cread = crd::build(I);
    S.creadWhy = std::string("sit ") + S.cread.sit + ",params " + S.crP.why + ",cobs " + std::to_string(S.crCobs);
    computeReadBox(S, B, per);               // (2.22.0) the READ BOX (drawn); the 3-line read above stays for the log only
    if (!S.cread.ok || per != 180) return;      // the log: 3-min charts only (one chart per market writes it)
    const std::string day = crd::ymd(S.cread.at), base = flexPath("Reads" + sep + S.mkt + "-" + day);
    if (!S.crKeyLoaded || S.crKeyDay != day) { std::string k; long long ks = -1; S.creadKey = hlSmallRead(base + ".last", 4096, k, ks) ? k : std::string(); S.crKeyLoaded = true; S.crKeyDay = day; }
    const std::string k = crd::key(S.cread);
    if (k == S.creadKey) return;
    if (hlAppend(base + ".csv", crd::logHeader(), crd::logRow(S.cread, I.dec, std::string("lsHodLod ") + hl::HL_VERSION) + "\n")) {
        S.creadKey = k; S.creadLogs++;
        std::ofstream f((base + ".last").c_str(), std::ios::binary | std::ios::trunc); if (f.is_open()) { f << k; }
    } else S.creadLogFails++;
}

// the read log (every closed RTH bar's read, live or replayed after a restart) + the OUTCOME line; marks only after a good write (#6)
// (1.1.5, Rassul 2026-10-12 "add updated ... time ... error ... you should also be tracking it for improvement purposes"): one line per
// change of the projected target (side or price) on the live session, 3-min charts only - what the chart showed and when. The
// nightly loop scores each target against the day's final HOD / LOD (error, updates, side flips) to refine the range model.
void HodLod::writeProj(HLState& S)
{
    const hl::View& v = S.view;
    if (S.per != 180 || S.mi < 0 || v.prior || !v.projOk || !(S.tick > 0)) return;
    const int dec = hl::MKTS[S.mi].dec;
    std::string tgt = hl::trimNum((double)v.projTo * S.tick, dec);
    // (1.1.6) one line per locked target: session | side | from | target; every key already in the file for this session is
    // skipped, so a restart (or a replay of the day) never writes a line twice
    std::string key = "\n" + v.session + "|" + (v.projUp ? "HOD" : "LOD") + "|" + std::to_string(v.projFrom) + "|" + tgt + "\n";
    std::string p = flexPath("HodLod.proj-" + S.mkt + ".csv"); if (p.empty()) return;
    if (S.projSession != v.session) {
        S.projSession = v.session; S.projLogged = "\n";
        std::ifstream f(p.c_str()); std::string ln;
        while (std::getline(f, ln)) if (ln.compare(0, v.session.size() + 1, v.session + ",") == 0) {
            std::vector<std::string> c; size_t a = 0, b; while ((b = ln.find(',', a)) != std::string::npos) { c.push_back(ln.substr(a, b - a)); a = b + 1; } c.push_back(ln.substr(a));
            double fr = 0; if (c.size() >= 5 && std::sscanf(c[3].c_str(), "%lf", &fr) == 1)
                S.projLogged += c[0] + "|" + c[2] + "|" + std::to_string((long long)std::llround(fr / S.tick)) + "|" + c[4] + "\n";
        }
    }
    if (S.projLogged.find(key) != std::string::npos) return;
    hl::FileOps F;
    if (!F.exists(p)) F.write(p, "session,bar_end,side,from,target,exp_range,range_so_far,stage,model,version\n", true);
    char re[32]; snprintf(re, sizeof re, "%.6g", v.projRange);
    int at = v.projLockMod >= 0 ? v.projLockMod : v.lastMod;   // the bar the target was set on
    std::string ln = v.session + "," + hl::hhmm(at) + "," + (v.projUp ? "HOD" : "LOD") + "," + hl::trimNum((double)v.projFrom * S.tick, dec) + "," + tgt + "," + re + "," +
        hl::trimNum((double)v.rangeT * S.tick, dec) + "," + std::to_string(v.projStage) + "," + (v.projV2 ? "v2" : "v1") + "," + hl::HL_VERSION + "\n";
    if (F.write(p, ln, true)) {
        S.projLogged += key.substr(1);
        // (2.14.0, Rassul 2026-11-01 20:38 CT "ok") SHADOW: the overnight-range-scaled target beside every live one (study 2026-11-01: the
        // scaled range beat the plain median in ES / NQ / HG, mean |error| 0.354 vs 0.364 ADR). Logged only - nothing drawn changes; the
        // nightly (lra.hodlod_levels proj_shadow) scores both against the day's final extreme before anything is promoted.
        const int t = v.onOk ? hsw::onTercile(S.sw, (double)(v.onHi - v.onLo) * S.tick, v.adrTrim) : -1;
        const std::string ps = flexPath("HodLod.projON-" + S.mkt + ".csv");
        if (t >= 0 && S.sw.projX100[t] > 0 && std::isfinite(v.adrTrim) && !ps.empty()) {
            const double alt = (std::max)(S.sw.projX100[t] / 100.0 * v.adrTrim, (double)v.rangeT * S.tick);
            const double from = (double)v.projFrom * S.tick, at = v.projUp ? from + alt : from - alt;
            if (!F.exists(ps)) F.write(ps, "session,bar_end,side,from,live_target,on_target,on_tercile,mult,adr,on_range,version\n", true);
            char b2[256]; std::snprintf(b2, sizeof b2, "%s,%s,%s,%s,%s,%s,%d,%.2f,%.4f,%.4f,%s\n", v.session.c_str(), hl::hhmm(v.projLockMod >= 0 ? v.projLockMod : v.lastMod).c_str(),
                v.projUp ? "HOD" : "LOD", hl::trimNum(from, dec).c_str(), tgt.c_str(), hl::trimNum(at, dec).c_str(), t, S.sw.projX100[t] / 100.0, v.adrTrim,
                (double)(v.onHi - v.onLo) * S.tick, hl::HL_VERSION);
            F.write(ps, b2, true);
        }
    }
}

// (1.1.8) the day's FIRST IN call, once per session (3-min charts): immutable - a session already in the file is never written again,
// so a restart, a replay or a later stronger call cannot change it. The nightly scores it against the day's exact first extreme and
// counts the sessions with no call (coverage).
void HodLod::writeFirstCall(HLState& S, const std::vector<hl::ReadRow>& rows)
{
    if (S.per != 180 || S.mi < 0 || rows.empty() || !(S.tick > 0)) return;
    if (S.fcSession == rows[0].session) return;          // this session's call is already on file
    hl::FirstCall f = hl::firstCall(rows);
    if (!f.ok) return;
    std::string p = flexPath("HodLod.firstcall-" + S.mkt + ".csv"); if (p.empty()) return;
    hl::FileOps F;
    if (F.exists(p)) {
        std::ifstream in(p.c_str()); std::string ln;
        while (std::getline(in, ln)) if (ln.compare(0, f.session.size() + 1, f.session + ",") == 0) { S.fcSession = f.session; return; }
    } else if (!F.write(p, std::string(hl::FIRSTCALL_HEADER) + "\n", true)) return;
    if (F.write(p, hl::firstCallLine(f, S.tick, hl::MKTS[S.mi].dec), true)) S.fcSession = f.session;
}

void HodLod::writeFiles(HLState& S, const std::vector<hl::ReadRow>& rows)
{
    if (rows.empty() && !(S.view.complete && !S.view.prior)) return;
    hl::FileOps F;
    std::string session = rows.empty() ? S.view.session : rows[0].session;
    std::string mine = flexPath("HodLod.reads-" + S.mkt + "-" + std::to_string(S.per) + ".csv");
    if (mine.empty()) return;
    if (!S.mine.primed || S.mine.session != session) {
        if (!F.exists(mine)) F.write(mine, std::string(hl::HL_LOG_HEADER) + "\n", true);
        hl::primeFromFile(S.mine, mine, session, 4, 5, "OUTCOME");
    }
    int dec = hl::MKTS[S.mi].dec;
    for (size_t i = 0; i < rows.size(); i++) {
        if (rows[i].barEnd <= S.mine.lastBarEnd) continue;
        if (!F.write(mine, hl::readLogLine(S.mkt, (int)S.per, rows[i], !S.firstPass, S.tick, dec) + "\n", true)) break;
        S.mine.lastBarEnd = rows[i].barEnd;
    }
    if (S.view.complete && !S.view.prior && S.view.session == session && !S.mine.outcomeDone)
        if (F.write(mine, hl::outcomeLine(S.view, (int)S.per, S.tick) + "\n", true)) { S.mine.outcomeDone = true; S.mine.lastBarEnd = S.view.lastMod; }
#if HL_HAVE_READ
    // the nightly scorer's own file (hodlod_read.py LOG_COLS) - the read model is fitted on 3-min bars, so only 3-min charts write it
    if (S.per == 180 && hl::readSessionMatches(S.mi)) {
        std::string sp = flexPath("HodLodRead.reads-" + S.mkt + ".csv");
        if (!S.scorer.primed || S.scorer.session != session) hl::primeFromFile(S.scorer, sp, session, 1, 2, nullptr);
        for (size_t i = 0; i < rows.size(); i++) {
            if (rows[i].barEnd <= S.scorer.lastBarEnd || rows[i].out.state != 1) continue;
            if (!F.write(sp, hl::scorerLine(S.mkt, rows[i]) + "\n", true)) break;
            S.scorer.lastBarEnd = rows[i].barEnd;
        }
    }
#endif
}

// the status file: every value drawn, keyed by market AND seconds per bar (#9); written on change, at most every 2 s, and
// every 30 s regardless; atomic (#5)

// ------------------------------------------------------------------------------------------------ (2.0.0) the 1st Extreme model
static double fxRound(double v) { return std::round(v * 1e7) / 1e7; }   // the chart's float prices back to their decimal values
static std::string fxDayTxt(long long day)
{
    int y, m, d; hl::civilFromDays(day, y, m, d); char b[16]; snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, d); return b;
}
// what lsFirstExtreme 1.0.1 did: 3-min charts, the closed bars back to 45 calendar days (14 complete sessions + the overnight),
// prices on the instrument's ticks (1.0.1 rounded to 1e-7 only), strictly increasing stamps; fx2::buildView for the last closed bar's day; the shadow logs once per bar
void HodLod::computeFx(HLState& S, long n, long long per)
{
    S.fxHave = false; S.fxIdx = -1;
    const int m = hlfx::fxMarket(S.mkt);
    if (m < 0) { S.fxState = "market not in the 1st Extreme model"; return; }
    if (per != 180) { S.fxState = "3-minute charts only (the model's bars)"; return; }
    RTARRAYI dt(barDateTime), vol(barVolume); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
    if ((long)dt.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.fxState = "price arrays unavailable"; return; }
    if ((long)vol.count < n) { S.fxState = "volume unavailable (the model needs volume)"; return; }
    auto absOf = [&](int i) {
        struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dt[i], &t);
        return fx2::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
    };
    const int lastClosed = (int)n - 2;
    if (lastClosed < 1) { S.fxState = "too few bars"; return; }
    // (2.0.0) prices back to the instrument's own ticks: the chart's float 4135.6 is 4135.60009765625 and a 1e-7 rounding keeps that
    // error (GC / HG / NG / 6E), which moved two NG calls in the parity replay; the model was fitted on tick prices
    const double tk = fx2::MKTS[m].tick;
    auto onTick = [&](double v) { return fxRound(std::round(v / tk) * tk); };
    long long cutoff = absOf(lastClosed) - 45LL * 86400;
    int start = lastClosed; while (start > 0 && lastClosed - start < 60000) { if (absOf(start - 1) < cutoff) break; start--; }
    std::vector<fx2::Bar> B; B.reserve((size_t)(lastClosed - start + 1));
    std::vector<long long> ends; ends.reserve((size_t)(lastClosed - start + 1));
    for (int i = start; i <= lastClosed; i++) {
        fx2::Bar b; b.tEnd = absOf(i); b.o = onTick(op[i]); b.h = onTick(hi[i]); b.l = onTick(lo[i]); b.c = onTick(cl[i]); b.v = (double)vol[i];
        if (!B.empty() && b.tEnd <= B.back().tEnd) { ends.push_back(0); continue; }
        B.push_back(b); ends.push_back(b.tEnd);
    }
    if (B.empty()) { S.fxState = "no closed bars"; return; }
    long long day = fx2::floorDiv(B.back().tEnd, 86400);
    S.fxView = fx2::buildView(m, B, day);
    S.fxHave = true;
    S.fxState = S.fxView.state == fx2::ST_UNAVAILABLE ? S.fxView.why : "ok";
    if (S.fxView.called) for (size_t j = ends.size(); j-- > 0;) if (ends[j] == S.fxView.formedEnd) { S.fxIdx = start + (int)j; break; }
    writeFxLogs(S);
}
static bool fxAppend(const std::string& p, const std::string& header, const std::string& text)
{
    bool fresh = false; { std::ifstream t(p.c_str()); fresh = !t.good(); }
    std::ofstream f(p.c_str(), std::ios::out | std::ios::app | std::ios::binary);
    if (!f.is_open()) return false;
    if (fresh) f << header;
    f << text; f.flush(); return f.good();
}
// the shadow logs the nightly scorer reads (same files and lines as lsFirstExtreme): each assessed bar once, the call once per day;
// primed from the file after a restart so the day's lines already there are never repeated
void HodLod::writeFxLogs(HLState& S)
{
    const fx2::View& V = S.fxView;
    if (V.decisions.empty() || V.day < 0) return;
    std::string dayTxt = fxDayTxt(V.day);
    std::string pd = flexPath("FirstExtreme.decisions-" + S.mkt + ".csv"), pc = flexPath("FirstExtreme.calls-" + S.mkt + ".csv");
    if (pd.empty()) return;
    if (S.fxLogDay != V.day) {
        S.fxLogDay = V.day; S.fxLogElapsed = -1; S.fxCallDay = -1;
        std::ifstream f(pd.c_str()); std::string ln;
        while (std::getline(f, ln)) if (ln.compare(0, 10, dayTxt) == 0 && ln.size() > 11) { int e = atoi(ln.c_str() + 11); if (e > S.fxLogElapsed) S.fxLogElapsed = e; }
        std::ifstream g(pc.c_str()); while (std::getline(g, ln)) if (ln.compare(0, 10, dayTxt) == 0) S.fxCallDay = V.day;
    }
    std::string add; int maxE = S.fxLogElapsed;
    for (const auto& D : V.decisions) if (D.elapsed > S.fxLogElapsed) { add += fx2::decisionLine(V, D, dayTxt); maxE = (std::max)(maxE, D.elapsed); }
    if (!add.empty() && fxAppend(pd, fx2::DECISION_HEADER, add)) S.fxLogElapsed = maxE;
    if (V.called && S.fxCallDay != V.day && fxAppend(pc, fx2::CALL_HEADER, fx2::callLine(V, dayTxt))) S.fxCallDay = V.day;
}
void HodLod::writeFxStatus(HLState& S)
{
    if (S.mi < 0) return;
    std::string t = std::string("VERSION,") + fx2::FX_VERSION + " (inside lsHodLod " + hl::HL_VERSION + ")\nMODEL," + fx2::FX_MODEL + "\nMARKET," + S.mkt + "\nSTATE," + S.fxState + "\n";
    if (S.fxHave) {
        const fx2::View& V = S.fxView; char b[512];
        snprintf(b, sizeof b, "VIEW,state=%d,elapsed=%d,p_low=%.4f,p_high=%.4f,p_in=%.4f,low=%.10g,high=%.10g,called=%d,side=%d,price=%.10g,prob=%.4f,formed=%d,declared=%d,failed=%d,failed_at=%d,verdict=%d\n",
                 (int)V.state, V.elapsed, V.pLow, V.pHigh, V.pIn, V.lo, V.hi, (int)V.called, V.side, V.price, V.prob, V.formed, V.declared, (int)V.failed, V.failedAt, V.verdictKnown ? V.verdict : 9);
        t += b;
        std::string line; for (const auto& g : S.view.fxSegs) line += g.s; t += "LINE," + line + "\n";
    }
    time_t now = time(nullptr);
    if (t == S.fxLastStatus && now - S.fxStatusWrite < 30) return;
    if (now - S.fxStatusWrite < 2) return;
    std::string p = flexPath("FirstExtreme.status-" + S.mkt + ".txt"); if (p.empty()) return;
    hl::FileOps F;
    if (hl::writeAtomic(F, p, t)) { S.fxLastStatus = t; S.fxStatusWrite = now; }
}

void HodLod::writeStatus(HLState& S, const hl::Layout* L)
{
    if (S.mi < 0) return;
    std::string text;
    if (S.T && L) text = hl::statusText(S.view, *L, *S.T, S.rd, (int)S.per, S.state) + "CHART," + S.root + "," + std::to_string(S.per) + "\n" + S.placeLine;   // (HL105) chart identity for SessionInfo; (2.0.6) PLACE / OPTS
    else text = std::string("VERSION,") + hl::HL_VERSION + "\nMARKET," + S.mkt + "\nPER," + std::to_string(S.per) + "\nSTATE," + S.state + "\nLEFT_KEEP," + std::to_string(S.leftKeepX) + " (ColumnBoard " + cb::VERSION + ")\nCANDLE_KEEPOUT," + std::to_string(S.candleAvoid) + " boxes (the table + strip never cover candles when a clear spot exists)\n";
    text += std::string("AWARENESS,") + awh::VERSION + " AWHODLOD decided " + std::to_string(S.aw.writes) + " records\nPERF," + lsperf::statusOf(this) + "\n";   // (2.8.0)
    {   char b[320]; std::snprintf(b, sizeof b, "MKT_LINE,%s,own %s move %.2f pos %.2f adr sessions %d,others read %d,shown %d,writes %d,own cob %d at %lld (of %d read),cob markets %d\n", mkm::VERSION, S.mk.ok ? "ok" : "not ready", S.mk.ratio, S.mk.pos, S.mk.sessions, S.mkRead, (int)S.view.mkts.size(), S.mkWrites, S.mkCob.dir, S.mkCob.t, S.mkCobN, (int)S.view.cobs.size()); text += b; }   // (2.29.0)
    {   std::lock_guard<std::mutex> lk(g_svMu); char b[400]; std::snprintf(b, sizeof b, "SWEEP_VOICE,%s,%d,%s,queued here %d,fallbacks %d,last missing %s,skipped rth %d / old %d / colour %d,%s\n", svx::VERSION, g_sv.spoken, g_sv.last.empty() ? "-" : g_sv.last.c_str(), S.svOffered, g_sv.fallbacks, g_sv.lastMissing.empty() ? "-" : g_sv.lastMissing.c_str(), g_sv.skippedRth, g_sv.skippedOld, g_sv.skippedColour, S.svWhy.c_str()); text += b; }   // (2.37.0)
    {   char b[320]; std::snprintf(b, sizeof b, "TOP_SIGNALS,%s,files %d,signals this session %d,badges %d,expired %d,clock %s (latest Cob / Sw / BkTst per market, newest first, 60 min each; the line shows what fits)\n", tsig::VERSION, S.tsFiles, S.tsSigs, S.tsShown, S.tsExpired, S.lastClosedAbs > 0 ? "bar" : "pc"); text += b; }   // (2.37.2) expired / clock   // (2.35.0)
    time_t now = time(nullptr);
    bool changed = text != S.lastStatus;
    if (!(changed && now - S.lastStatusWrite >= 2) && now - S.lastStatusWrite < 30) return;
    std::string p = flexPath("HodLod.status-" + S.mkt + "-" + std::to_string(S.per) + ".txt");
    if (p.empty()) return;
    hl::FileOps F;
    if (hl::writeAtomic(F, p, text)) { S.lastStatus = text; S.lastStatusWrite = now; S.statusWrites++; }
}

void HodLod::execute(const hl::Layout& L)
{
    for (size_t i = 0; i < L.items.size(); i++) {
        const hl::Item& it = L.items[i];
        switch (it.k) {
            case hl::K_FILL: { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(0, (COLOR)it.c1, (COLOR)it.c1, DRAW_OPAQUE, PAT_SOLID); break; }
            case hl::K_RECT:
                if (it.c2 == 0xFFFFFFFFu) {       // hollow (the candle body): four lines
                    line(it.l, it.t, it.r, it.t, (COLOR)it.c1, it.w); line(it.r, it.t, it.r, it.b, (COLOR)it.c1, it.w);
                    line(it.r, it.b, it.l, it.b, (COLOR)it.c1, it.w); line(it.l, it.b, it.l, it.t, (COLOR)it.c1, it.w);
                } else { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw((short)it.w, (COLOR)it.c1, (COLOR)it.c2, DRAW_OPAQUE, PAT_SOLID); }
                break;
            case hl::K_LINE: line(it.l, it.t, it.r, it.b, (COLOR)it.c1, it.w); break;
            case hl::K_TEXT: text(it.l, (it.t + it.b) / 2, it.s, (COLOR)it.c1, it.fs, it.bold); break;
            default: break;
        }
    }
}

static long long hlFileStamp(const std::string& p)
{
#ifdef _WIN32
    struct _stat64 st; if (_stat64(p.c_str(), &st) != 0) return -1;
#else
    struct stat st; if (stat(p.c_str(), &st) != 0) return -1;
#endif
    return (long long)st.st_mtime * 1000003LL + (long long)st.st_size;
}
// (2.0.6) the settings window's copy has no bar size: only there are the dialog values real (on the chart every box reads unchecked)
static std::string hlMarket(cppExtension* x) { char rb[32] = { 0 }; const char* rs = x->getRootSymbol(rb); return hl::marketForRoot(rs ? rs : ""); }
// (2.4.2) the settings store of one market: HodLod.settings-<MKT>.txt (keyed), migrated once from HodLod.place-<MKT>.txt
ss::Store& HodLod::storeFor(const std::string& mkt)
{
    for (size_t i = 0; i < stores_.size(); i++) if (stores_[i].mkt == mkt) return stores_[i].st;
    if (stores_.size() >= 8) stores_.erase(stores_.begin());
    SetStore n; n.mkt = mkt; n.st.S = &hlset::spec(); n.st.path = flexPath("HodLod.settings-" + mkt + ".txt");
    n.st.legacyPaths.push_back(flexPath("HodLod.place-" + mkt + ".txt")); n.st.legacy = hlset::legacy;
    stores_.push_back(n); return stores_.back().st;
}
HodLod::Place HodLod::toPlace(const ss::Values& V)
{
    using namespace hlset;
    Place P; P.pos = V.i(K_POSITION); P.o.dx = 0; P.o.dy = 0;   // (2.4.4) Offset X / Y removed (the 9-spot Position only)
    P.o.table = V.b(K_SHOW_TABLE); P.o.proj = V.b(K_SHOW_PROJ); P.o.mark = V.b(K_SHOW_MARK);
    const int ck[5] = { K_TABLE_BG, K_PROJ_UP, K_PROJ_DN, K_MARK_LOD, K_MARK_HOD };
    for (int k = 0; k < 5; ++k) P.col[k] = (long long)V.c(ck[k]);
    P.preShow = V.b(K_SHOW_PRE); P.preMin = V.i(K_PRE_MIN); if (P.preMin < 5 || P.preMin > 60) P.preMin = 15;   // (2.6.0)
    P.showBox = V.b(K_SHOW_BOX); P.showLast7 = V.b(K_SHOW_LAST7);   // (2.60.0) both off by default; (2.64.0) both ON by default (a file without the keys = on)
    P.why = V.why; return P;
}
static long long hlNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int HodLod::parmsLoadBody(void)
{
    if (!ss::inDialog(this)) return RTX_OK;                              // loading never saves (#29)
    const std::string mkt = hlMarket(this); if (mkt.empty()) return RTX_OK;
    const ss::Values V = storeFor(mkt).load(ss::marketIndex(mkt), hlNowMs(), true);
    ss::fillDialog(this, hlset::spec(), hlIds(), V, snap_);
    return RTX_OK;
}
void HodLod::savePos()
{
    if (!ss::inDialog(this)) return;                                    // (2.0.6) never from the chart copy (its boxes read unchecked)
    const std::string mkt = hlMarket(this); if (mkt.empty()) return;
    ss::Store& st = storeFor(mkt);
    const ss::Values F = st.load(ss::marketIndex(mkt), hlNowMs(), true);
    const ss::Values V = ss::readDialog(this, hlset::spec(), hlIds(), F, snap_);   // untouched -> the file's value; invalid never saved
    if (st.save(V)) snap_.take(ss::dialogNow(this, hlset::spec(), hlIds(), V));
}
// (2.0.6) ONE-TIME migration (Rassul 07:13 "move it DOWN, default Bottom centre"): per market, the first time 2.0.6 sees its place file,
// a 2.0.5 default "1" (alone, or "1,0,0" ...) becomes 7 (Bottom centre); any other value is his choice and stays. HodLod.migrate-206.txt
// records every market checked (and what was done), so a later deliberate "Top centre" is never migrated again.
void HodLod::migratePlace(const std::string& mkt)
{
    for (size_t i = 0; i < migChecked.size(); i++) if (migChecked[i] == mkt) return;
    if (migChecked.size() >= 16) migChecked.erase(migChecked.begin());
    migChecked.push_back(mkt);
    const std::string logp = flexPath("HodLod.migrate-206.txt"), p = flexPath("HodLod.place-" + mkt + ".txt");
    if (logp.empty() || p.empty()) return;
    std::string log;
    {   std::ifstream f(logp.c_str(), std::ios::binary); std::string ln; int nl = 0;
        while (nl++ < 200 && std::getline(f, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            if (ln.compare(0, mkt.size() + 1, mkt + ",") == 0) return;                     // this market was already checked
            if (ln.size() < 200) log += ln + "\n"; } }
    std::string cur;
    {   std::ifstream f(p.c_str()); if (f.is_open() && std::getline(f, cur) && !cur.empty() && cur.back() == '\r') cur.pop_back(); }
    time_t t = time(nullptr); struct tm lt;
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    char when[32]; strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", &lt);
    hl::FileOps F; std::string what;
    Place P; const bool ok = !cur.empty() && hlParsePlace(cur, P);
    if (ok && P.pos == hl::POS_PREV_DEFAULT) {
        P.pos = hl::POS_DEFAULT;
        if (!hl::writeAtomic(F, p, hlFormatPlace(P) + "\n")) return;      // not written: try again on the next load
        what = "place 1 (2.0.5 default Top centre) -> 7 (Bottom centre)";
    } else what = cur.empty() ? "no place file: default 7 (Bottom centre)" : "place '" + cur.substr(0, 40) + "' kept (his choice)";
    hl::writeAtomic(F, logp, log + mkt + "," + when + "," + hl::HL_VERSION + "," + what + "\n");
}
HodLod::Place HodLod::readPlace(const std::string& mkt)
{
    if (mkt.empty()) return Place();
    return toPlace(storeFor(mkt).load(ss::marketIndex(mkt), hlNowMs()));
}
// the per-market settings file is the ONLY source while drawing (IRT hands the chart copy a stale list / unchecked boxes);
// (2.4.2) re-read at most once a second and compared by content (lesson 84), never by stamp alone
HodLod::Place HodLod::position(const std::string& mkt)
{
    if (!mkt.empty()) migratePlace(mkt);                                // the 2.0.6 one-time 1 -> 7 on the old place file, before it migrates
    return readPlace(mkt);
}
// (2.0.5) the boxes of other indicators the table keeps clear of: bounded reads, at most every 3 s
void HodLod::loadAvoid(HLState& S)
{
    time_t now = time(nullptr);
    if (S.avoidChecked != 0 && now - S.avoidChecked < 3) return;
    S.avoidChecked = now; S.trBoxOk = false; S.trSeen = false;
    {   // the Tape Reader's status: "POSITION,<0-8>" and "LAYOUT,drawn,<note>,box l t r b,region ..." (written >= every 30 s while it draws)
        const std::string p = flexPath("TapeReader.status-" + S.mkt + ".txt");
        const long long st = hlFileStamp(p);
        if (!p.empty() && st >= 0) {
#ifdef _WIN32
            struct _stat64 sb; bool ok = _stat64(p.c_str(), &sb) == 0;
#else
            struct stat sb; bool ok = stat(p.c_str(), &sb) == 0;
#endif
            // (2.4.0, audit C finding 13) the slot is reserved only while the Tape Reader is drawing (its status written in the last 120 s,
            // Fresh.h fileFresh); a file left by a removed Tape Reader (ES: written Wed) no longer pushes the table
            const bool fresh = ok && (long long)sb.st_size <= 64 * 1024 && fr::fileFresh((long long)sb.st_mtime, (long long)now, fr::TAPE_STATUS_MAX_SEC);
            S.trSeen = fresh;
            std::ifstream f(p.c_str(), std::ios::binary); std::string ln; int nl = 0;
            while (ok && nl++ < 200 && std::getline(f, ln)) {
                if (ln.size() > 2048) continue;
                if (!ln.empty() && ln.back() == '\r') ln.pop_back();
                if (ln.compare(0, 9, "POSITION,") == 0 && ln.size() == 10 && ln[9] >= '0' && ln[9] <= '8') S.trPos = ln[9] - '0';
                if (fresh && ln.compare(0, 13, "LAYOUT,drawn,") == 0) {
                    size_t k = ln.find(",box "); int l, t, r, b;
                    if (k != std::string::npos && std::sscanf(ln.c_str() + k + 5, "%d %d %d %d", &l, &t, &r, &b) == 4 && r > l && b > t && r - l < 4000 && b - t < 4000) {
                        S.trBox = hl::Box{ l, t, r, b }; S.trBoxOk = true; }
                }
            }
        }
    }
    {   // the Dealer Profile's whole-book banner (top left, off by default): (2.4.3) the "banner" key of DealerProfile.settings-<MKT>.txt
        // (lsDealerProfile 2.17.1, keyed per market); before the Dealer Profile has migrated, the old root-keyed DealerProfile.settings.txt
        // row of this market through the same legacy reader the Dealer Profile uses (dprset::legacy) - never a positional column here
        S.dpBanner = false;
        std::string text; ss::Values V;
        const std::string pk = flexPath("DealerProfile.settings-" + S.mkt + ".txt"), pl = flexPath("DealerProfile.settings.txt");
        const int mi = ss::marketIndex(S.mkt);
        if (!pk.empty() && ss::readSmall(pk, text) && ss::parse(dprset::spec(), mi, text, V)) S.dpBanner = V.b(dprset::K_BANNER);
        else if (!pl.empty() && ss::readSmall(pl, text)) { V = ss::defaults(dprset::spec(), mi); if (dprset::legacy(dprset::spec(), mi, text, V)) S.dpBanner = V.b(dprset::K_BANNER); }
    }
}
// (2.0.5) the avoid boxes for this pane: the Dealer Profile header (right-aligned at the scale edge, ~44 px tall, 2.9.0
// DealerProfile.cpp header()) and its banner when on (top left, ~30 px), the Tape Reader box (published, else its Position region)
static std::vector<hl::Box> hlAvoid(const HLState& S, const hl::Box& pane, int priceEdge)
{
    std::vector<hl::Box> v;
    const int DP_HDR_W = 250, DP_HDR_H = 46, DP_BANNER_W = 440, DP_BANNER_H = 32, TR_W = 700, TR_H = 48;   // (2.0.6) the Tape Reader 1.1.3 banner (2 lines, 11 pt)
    v.push_back(hl::Box{ pane.r - DP_HDR_W, pane.t, pane.r, pane.t + DP_HDR_H });
    if (S.dpBanner) v.push_back(hl::Box{ pane.l, pane.t, pane.l + DP_BANNER_W, pane.t + DP_BANNER_H });
    if (S.trBoxOk) v.push_back(hl::Box{ S.trBox.l - 2, S.trBox.t - 2, S.trBox.r + 2, S.trBox.b + 2 });
    else if (S.trSeen) {   // no fresh box (not drawn yet / another chart): reserve its Position spot at the 11 pt size, up to the last bar
        const int r = priceEdge > 0 ? priceEdge : pane.r - (pane.r - pane.l) * 15 / 100;
        const hl::Box area = { pane.l + 110, pane.t + 2, (std::max)(pane.l + 112, r), pane.b - 2 };
        const int W = (std::min)(TR_W, area.r - area.l), H = (std::min)(TR_H, area.b - area.t);
        if (W > 0 && H > 0) v.push_back(hl::placeIn(area, W, H, S.trPos));
    }
    return v;
}
// the last price bar's right edge (x): where the usable area ends (never beyond the last bar); -1 = unknown
int HodLod::priceEdge()
{
    long n = getBarCount(); if (n < 2) return -1;
    RTARRAY cl(barClose); if ((long)cl.count < n) return -1;
    PNT p; if (p.set((int)(n - 1), cl[(int)(n - 1)], kBarRight) != RTX_OK) return -1;
    return p.h > 0 ? (int)p.h : -1;
}

// ---- (2.6.0) the PRE-OPEN BOOK ----------------------------------------------------------------------------------------------------
// one order event -> the engine, on the Central clock of the event's own stamp (whole seconds; cached per stamp)
void HodLod::preRoute(HLState& S, const DEPTH_ORDER& o)
{
    S.preRouted++;
    if (!(S.preTick > 0) || !std::isfinite((double)o.price) || o.price <= 0) { S.pre.ignored++; return; }
    const double q = (double)o.price / S.preTick; if (!(q > 0 && q < 4e12)) { S.pre.ignored++; return; }
    const long long px = (long long)std::llround(q);
    long long ms = 0;
    if (o.timestamp != 0 && o.timestamp == S.preStampKey) ms = S.preStampMs;
    else if (o.timestamp != 0) {
        struct tm t; memset(&t, 0, sizeof t);
        if (getLocaltime((RTDATE)o.timestamp, &t) && t.tm_mon >= 0 && t.tm_mon <= 11 && t.tm_mday >= 1 && t.tm_mday <= 31) {
            ms = (hl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) * 86400LL + t.tm_hour * 3600LL + t.tm_min * 60LL + t.tm_sec) * 1000LL;
            S.preStampKey = o.timestamp; S.preStampMs = ms;
        }
    }
    if (ms <= 0) { S.pre.ignored++; return; }
    const int side = o.buySell == 1 ? po::BID : o.buySell == 0 ? po::ASK : -1;
    S.pre.onEvent((int)o.action, side, px, (long long)o.size, (unsigned long long)(unsigned int)o.orderID, ms);
}
// the record of today's session (SNAP / IMB lines) -> the frozen read after a restart (no repaint); bounded read (256 KiB, 4,000 lines)
void HodLod::preRestore(HLState& S)
{
    const std::string p = flexPath("HodLod\\PreOpen-" + S.mkt + "-" + std::to_string(S.prePer) + ".csv"); if (p.empty()) return;
    std::ifstream f(p.c_str(), std::ios::binary); if (!f.is_open()) return;
    const std::string ses = po::sessionKey(S.pre.dayMs); std::string ln; int lines = 0; long long bytes = 0;
    bool gotSnap = false, gotImb = false;
    while (lines++ < 4000 && bytes < 262144 && std::getline(f, ln)) {
        bytes += (long long)ln.size() + 1;
        po::Snap sn; po::Imb im; const int k = po::parseRec(ln, ses, S.mkt, S.prePer, S.pre.dayMs, sn, im);
        if (k == 1 && !gotSnap) { S.pre.restoreSnap(sn); gotSnap = true; S.preRestored++; }
        else if (k == 2 && !gotImb) { if (!gotSnap) { S.pre.restoreSnap(sn); gotSnap = true; } S.pre.restoreImb(im); gotImb = true; S.preRestored++; }
    }
    S.preSnapWritten = gotSnap; S.preImbWritten = gotImb;
}
// (2.7.1, 2026-10-22 evening fix build: DAYTYPE "log fails 17" - lsFlexLevels\HodLod\ did not exist, so every append failed) the
// record's folder is created first (one level: lsFlexLevels\HodLod)
static void hlMakeParent(const std::string& p)
{
    const size_t k = p.find_last_of("\\/"); if (k == std::string::npos || k == 0) return;
    const std::string d = p.substr(0, k);
#if defined(_WIN32)
    CreateDirectoryA(d.c_str(), NULL);
#else
    ::mkdir(d.c_str(), 0755);
#endif
}
static bool hlAppend(const std::string& p, const std::string& header, const std::string& text)
{
    hlMakeParent(p);
    bool fresh = true; { std::ifstream t(p.c_str(), std::ios::binary); if (t.is_open()) { t.seekg(0, std::ios::end); fresh = t.tellg() <= 0; } }
    std::ofstream f(p.c_str(), std::ios::binary | std::ios::app); if (!f.is_open()) return false;
    if (fresh) f << header << "\n";
    f << text; f.flush(); return f.good();
}
// calc / draw (chart context): today's engine, the chart's near band, the feed while it is wanted, the decisions, the record
// (2.70.0, Rassul 2026-12-20 16:34 CT "is there a plugin you can create for linnsoft that gets the data for the options using rightmic data ?", 17:05 "ok lets do the probe")
// THE OPTIONS PROBE (OptProbe.h): on ONE gold chart, outside his trading hours, at most 6 runs per IRT session, ask IRT for 16 likely gold
// option symbols (one put strike near price) - security type, last / bid / ask, open interest, volume, quote time, expiry - and for the
// first 2 it knows, today's 1-minute bars with volume traded at the ask (buyers) and at the bid (sellers). Writes
// lsFlexLevels\HodLod\OptProbe-GC.txt; draws nothing. Crash guard: OptProbe-GC.guard says RUNNING during the IRT calls and DONE after; a
// RUNNING found at the next start turns the probe off.
void HodLod::optProbe(HLState& S)
{
    if (S.opbOff || S.mkt != "GC") return;
    if (optProbeOwner() && optProbeOwner() != &S) return;
    const char* sy0 = getSymbol(); const std::string sym = sy0 ? sy0 : "";
    const long long now = hlNowCt();
    const std::string sp = flexPath(std::string("HodLod") + HL_SEP + "OptProbe-GC.txt"), gp = flexPath(std::string("HodLod") + HL_SEP + "OptProbe-GC.guard");
    if (sp.empty() || gp.empty()) return;
    hl::FileOps F;
    int fm = 0, fy = 0;
    if (!opb::parseFut(sym, fm, fy)) {   // not a GC<month><year> chart: say so once (the status file shows why nothing ran)
        if (!S.opbWaitWritten) { S.opbWaitWritten = true; hl::writeAtomic(F, sp, std::string("OPTPROBE,") + opb::VERSION + "\nSTATE,not run - chart symbol '" + sym.substr(0, 20) + "' is not GC<month><year>\n"); }
        return;
    }
    if (!S.opbChecked) {
        S.opbChecked = true; optProbeOwner() = &S; S.opbNext = now + opb::FIRST_DELAY_S;
        std::string g; long long st = -1;
        if (hlSmallRead(gp, 4096, g, st) && g.compare(0, 7, "RUNNING") == 0) {
            S.opbOff = true;
            hl::writeAtomic(F, sp, std::string("OPTPROBE,") + opb::VERSION + "\nSTATE,OFF - Investor/RT stopped during the last probe (guard: " + g.substr(0, 40) + "); the probe stays off\n");
            return;
        }
    }
    if (S.opbRuns >= opb::RUNS_MAX || now < S.opbNext) return;
    if (!opb::allowed(now)) {   // his trading hours: wait (checked again every minute)
        S.opbNext = now + 60;
        if (!S.opbWaitWritten) { S.opbWaitWritten = true; hl::writeAtomic(F, sp, std::string("OPTPROBE,") + opb::VERSION + "\nSTATE,waiting - never runs Mon-Fri 8:15 AM - 3:15 PM CT\n"); }
        return;
    }
    S.opbNext = now + opb::EVERY_S;
    double px = (double)getProperty(SYM_LAST);
    if (!(std::isfinite(px) && px > 0)) { const long n2 = getBarCount(); if (n2 > 0) { RTARRAY cl2(barClose); if ((long)cl2.count >= n2) px = (double)cl2[(int)(n2 - 1)]; } }
    int strike = 0; const std::vector<opb::Cand> C = opb::candidates(sym, now, px, strike);
    if (C.empty()) return;
    if (!hl::writeAtomic(F, gp, "RUNNING " + std::to_string(now) + "\n")) return;   // the guard before any call into IRT for an option symbol
    S.opbRuns++;
    std::vector<opb::Res> R; int barsDone = 0;
    for (const opb::Cand& c : C) {
        opb::Res r; r.sym = c.sym; r.why = c.why;
        try {
            const char* t = c.sym.c_str();
            r.sectype = (long)getLongProperty(SYM_SECTYPE, t);
            r.last = (double)getProperty(SYM_LAST, t); r.bid = (double)getProperty(SYM_BID, t); r.ask = (double)getProperty(SYM_ASK, t);
            r.oi = (double)getProperty(SYM_OPENINT, t); r.vol = (double)getProperty(SYM_VOL, t);
            r.quoteT = (long long)getLongProperty(SYM_QUOTETIME, t); r.expD = (long long)getLongProperty(SYM_EXPDATE, t);
            if (opb::found(r) && barsDone < 2) {   // today's 1-minute bars with volume at price: buyers (at the ask) / sellers (at the bid)
                barsDone++; r.barsTried = true;
                RTBARS b(PD_INTRA, 1, true, t, false, 0, false);
                r.bars = (long)b.count;
                for (long i = 0; i < (long)b.count && i < 2000; i++) { BARSTATISTICS bs; std::memset(&bs, 0, sizeof bs); if (b.getBarStatistics((int)i, bs) == RTX_OK) { r.buyV += bs.buyVolume; r.sellV += bs.sellVolume; } }
            }
        } catch (...) { r.err = "fault"; }
        R.push_back(r);
    }
    {   // (OptProbe 1.1.0, 17:34 "check different option strikes") the strike ladder in the first format IRT knows
        std::string f1; for (const opb::Res& r : R) if (opb::found(r)) { f1 = r.sym; break; }
        for (const opb::Cand& c : opb::ladder(f1, strike)) {
            opb::Res r; r.sym = c.sym; r.why = c.why;
            try {
                const char* t = c.sym.c_str();
                r.sectype = (long)getLongProperty(SYM_SECTYPE, t);
                r.last = (double)getProperty(SYM_LAST, t); r.bid = (double)getProperty(SYM_BID, t); r.ask = (double)getProperty(SYM_ASK, t);
                r.oi = (double)getProperty(SYM_OPENINT, t); r.vol = (double)getProperty(SYM_VOL, t);
                r.quoteT = (long long)getLongProperty(SYM_QUOTETIME, t); r.expD = (long long)getLongProperty(SYM_EXPDATE, t);
            } catch (...) { r.err = "fault"; }
            R.push_back(r);
        }
    }
    const DATA_SOURCE ds = getDataSource(); const std::string src = ds == DS_RITHMIC ? std::string("Rithmic") : "source " + std::to_string((int)ds);
    hl::writeAtomic(F, sp, opb::text("ran", now, sym, px, strike, S.opbRuns, src, R));
    hl::writeAtomic(F, gp, "DONE " + std::to_string(now) + "\n");
}

void HodLod::preTick(HLState& S)
{
    if (S.mi < 0 || S.preBusy) return;
    S.preBusy = true;
    struct Unbusy { HLState* s; ~Unbusy() { s->preBusy = false; } } unbusy = { &S };
    try {
        const long per = getSecondsPerBar();
        const float tk = getProperty(SYM_TICKINCR);
        if (!(std::isfinite(tk) && tk > 0)) { S.preState = "no tick size"; return; }
        if (S.pre.mkt != S.mkt || S.pre.openMin != hl::MKTS[S.mi].open || per != S.prePer || (double)tk != S.preTick) {   // a new market / bar size: start clean
            preStopTimer(S); S.preFeed.close(); S.pre = po::Engine(); S.pre.mkt = S.mkt; S.pre.openMin = hl::MKTS[S.mi].open; S.pre.s20 = po::s20Of(S.mkt);
            S.preDay = -1; S.prePer = per; S.preTick = (double)tk; S.preTimerTried = false; S.preStampKey = 0; S.preRouted = 0;
        }
        const long long nowCt = hlNowCt(); if (nowCt <= 0) { S.preState = "no clock"; return; }
        const long long nowMs = nowCt * 1000LL, dayMs = (nowCt / 86400LL) * 86400000LL;
        if (dayMs != S.preDay) {
            preStopTimer(S); S.preFeed.close(); S.preTimerTried = false;
            S.pre.setDay(dayMs); S.preDay = dayMs; S.preNearFrozen = false; S.preSnapWritten = S.preImbWritten = false; S.preLineMs = -100000;
            preRestore(S);
        }
        const int wday = (int)(((nowCt / 86400LL) + 4) % 7);   // 1970-01-01 was a Thursday: 0 = Sunday
        if (wday == 0 || wday == 6) { if (S.preFeed.dbo) { preStopTimer(S); S.preFeed.close(); } S.preState = "weekend"; return; }
        if (!S.preShow) { if (S.preFeed.dbo) { preStopTimer(S); S.preFeed.close(); } S.preState = "off (Show pre-open line unchecked)"; return; }
        if (!S.pre.snapDone && nowMs < S.pre.winStartMs() - 60000LL && S.pre.P.windowMin != S.preMin) S.pre.P.windowMin = S.preMin;   // a new N applies before the window only
        {   // the near band = 1 ATR(14) of the chart's closed candles (>= 4 ticks), frozen at the window's start; the fallback reference = the last close
            const long n = getBarCount(); RTARRAY hA(barHigh), lA(barLow), cA(barClose);
            if (n >= 3 && (long)hA.count >= n && (long)lA.count >= n && (long)cA.count >= n) {
                const double last = (double)cA[(int)n - 1]; if (std::isfinite(last) && last > 0) S.pre.refFallback = (long long)std::llround(last / (double)tk);
                if (!S.preNearFrozen) {
                    double sum = 0; int k = 0;
                    for (long i = n - 2; i >= 1 && k < 14; --i, ++k) {
                        const double h = hA[(int)i], l = lA[(int)i], pc = cA[(int)i - 1];
                        if (!(std::isfinite(h) && std::isfinite(l) && std::isfinite(pc)) || h < l) { k--; continue; }
                        sum += (std::max)(h - l, (std::max)(std::fabs(h - pc), std::fabs(l - pc)));
                    }
                    if (k > 0) S.pre.nearTicks = (std::max)(4, (int)std::lround(sum / k / (double)tk));
                    if (nowMs >= S.pre.winStartMs()) S.preNearFrozen = true;
                }
            }
        }
        const long long st = hlNowMs();
        const bool want = S.pre.wantFeed(nowMs) && !(S.pre.snapDone && S.pre.imbDone);
        if (want) {
            const char* sy = getSymbol(); S.preSym = sy ? sy : "";
            const std::string dir = flexPath("HodLod");
#if defined(_WIN32)
            if (!dir.empty()) CreateDirectoryA(dir.c_str(), NULL);
#endif
            S.preFeed.open(S.preSym, dir.empty() ? std::string() : flexPath("HodLod\\_opening-dbo-" + S.mkt + "-" + std::to_string(per) + ".txt"), st, S.preState);
            S.preFeed.read(st, hlNowMs, [&](const DEPTH_ORDER& o) { preRoute(S, o); }, false);
            if (!S.preTimerTried && !S.preTimerOn && S.preFeed.named && S.preFeed.flag == 1) {
                S.preTimerTried = true; int id = 7600 + (int)(((uintptr_t)&S >> 4) % 1000);
                while (preTimers().count(id)) ++id;
                if (createTimer(id, (int)hlpo::TIMER_MS) == RTX_OK) { S.preTimerId = id; S.preTimerOn = true; preTimers()[id] = &S; }
            }
            S.preState = "reading (" + S.preFeed.stateText(st) + ")";
        } else if (S.preFeed.dbo) { preStopTimer(S); S.preFeed.close(); S.preState = "feed closed (read done for today)"; }
        else S.preState = nowMs < S.pre.feedStartMs() ? "waiting for " + po::hm12(S.pre.openMin - S.pre.P.windowMin - S.pre.P.leadMin) : "idle";
        S.pre.tick(nowMs);
        // the record: SNAP once frozen at the open, IMB once the opening imbalance is in (first line per session + kind wins)
        if ((S.pre.snapDone && !S.preSnapWritten) || (S.pre.imbDone && !S.preImbWritten)) {
            const std::string p = flexPath("HodLod\\PreOpen-" + S.mkt + "-" + std::to_string(per) + ".csv");
            if (!p.empty()) {
                if (S.pre.snapDone && !S.preSnapWritten) { if (hlAppend(p, po::REC_HEADER, po::recLine(S.pre, per, false))) { S.preSnapWritten = true; S.preWrites++; } else S.preWriteFails++; }
                if (S.pre.imbDone && !S.preImbWritten && S.preSnapWritten) { if (hlAppend(p, po::REC_HEADER, po::recLine(S.pre, per, true))) { S.preImbWritten = true; S.preWrites++; } else S.preWriteFails++; }
            }
        }
    } catch (...) { S.preState = "pre-open error (kept the last read)"; }
}
// the 250 ms clock: reads the named stream between IRT's calc / draw calls (IRT keeps only the last few thousand events per subscriber)
int HodLod::timer(RTX_EVENT* e)
{
    if (!e) return RTX_FAIL;
    {   // (2.15.2) the bar-countdown clock: one redraw when the second changes, nothing else (the draw computes the text from the clock)
        std::map<int, HLState*>::const_iterator ic = clkTimers().find(e->v.timer.id);
        if (ic != clkTimers().end()) {
            HLState* C = ic->second; if (!C) return RTX_OK;
            try { ++C->clkFires; const long long sec = hlNowCt();
                  if (sec != C->clkLastSec) { C->clkLastSec = sec; ++C->clkRedraws; invalidateChart(false); } } catch (...) {}
            return RTX_OK;
        }
    }
    HLState* S = nullptr;
    { std::map<int, HLState*>::const_iterator it = preTimers().find(e->v.timer.id); if (it != preTimers().end()) S = it->second; }
    if (!S) return RTX_FAIL;                                                // not ours
    if (S->preBusy) return RTX_OK;
    S->preBusy = true;
    struct Unbusy { HLState* s; ~Unbusy() { s->preBusy = false; } } unbusy = { S };
    try { S->preFeed.read(hlNowMs(), hlNowMs, [&](const DEPTH_ORDER& o) { preRoute(*S, o); }, true); if (S->preFeed.dead) preStopTimer(*S); } catch (...) {}
    return RTX_OK;
}

int HodLod::draw(void)
{ LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    HLState* S = state(false);   // (2.65.2 review) read only - calc creates it (the Delta Profile 2.39.0 / Event Calendar 1.3.1 lesson: IRT does not keep a pointer set inside draw(), so a state made here is rebuilt - and leaked - on every draw)
    if (!S) return RTX_OK;
    refresh(*S);
    if (S->mi < 0) return RTX_OK;
    RCT pane; pane.getPaneRect(false);
    hl::Box pb = { pane.left, pane.top, pane.right, pane.bottom };
    {   // (2026-10-28 overnight, Rassul 22:06 CT screenshot: the table sat over the LEFT Liquidity column) the table and everything this indicator
        // places from the pane's left edge keep right of the left columns (ColumnBoard leftKeep - the one rule for every plugin)
        const char* sy = getSymbol(); const char* cl = getChartLabel();
        const long long nowMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        const int keep = cb::leftKeep(sy ? sy : "", getSecondsPerBar(), cl ? cl : "", (int)pane.left, nowMs);   // (2.11.0) the Key Levels column IS a keep-out again: the table docks RIGHT of it (was 2.10.0: inside it)
        int kw = 0; S->dockKeys = cb::keysFresh(sy ? sy : "", getSecondsPerBar(), cl ? cl : "", nowMs, kw); S->keysW = kw;   // (2.10.0) lsDealerProfile 2.33.0's Key Levels column on this chart
        if (!hl::HL_WIDE_SESSION && keep > pb.l && pb.r - keep > 260) pb.l = keep;   // (2.41.0, Rassul 10:32 CT "it should be aligned to the left") no left keep-out: the box starts at the pane's left edge (keep still logged)
        S->leftKeepX = keep;
    }
    if (!S->have || !S->T) {
        std::string s = "HOD/LOD: " + S->state;
        if (pb.r - pb.l > 200 && pb.b - pb.t > 40) text(pb.l + 8, pb.b - 14, s, HL_GREY, 8, false);
        writeStatus(*S, nullptr);
        writeFxStatus(*S);
        return RTX_OK;
    }
    const double tick = S->tick;
    auto yOf = [&](long long ticks) { return (int)getVerticalDrawPosition((float)((double)ticks * tick)); };
    hl::Measure M = [&](const std::string& s, int fs, bool bold) { return textW(s, fs, bold); };
    int projX = -1;                           // (1.1.0) the projection line's x: the 1st extreme's bar centre
    if (S->view.projOk && S->projIdx >= 0 && S->projIdx < (int)getBarCount()) {
        PNT p; if (p.set(S->projIdx, (float)((double)S->view.projFrom * tick), kBarCenter) == RTX_OK && p.h > 0) projX = (int)p.h;
    }
    loadSession(*S); loadHvl(*S); hlSessSegs(*S);   // (2.0.2) Regime / Expiry in the header (Session Info retired); (2.4.0) Regime from the HVL0 book
    loadAvoid(*S);                           // (2.0.5) the Dealer Profile header / banner and the Tape Reader box
    loadGex(*S);                             // (2.1.0) the GEX line, nearest the chart's last price first
    {   long n = getBarCount(); double px = NAN;
        if (n > 0) { RTARRAY cl(barClose); if ((long)cl.count >= n) px = (double)cl[(int)(n - 1)]; }
        time_t t = time(nullptr); struct tm lt; memset(&lt, 0, sizeof lt);
#ifdef _WIN32
        localtime_s(&lt, &t);
#else
        localtime_r(&t, &lt);
#endif
        hlg::toView(S->view, S->gex, px, (long long)t, lt.tm_wday, lt.tm_hour * 60 + lt.tm_min, hl::MKTS[S->mi < 0 ? 0 : S->mi].dec);
    }
    {   // (2.5.0, Rassul 10:40 "i also dont see the regime") the HVL book stale / missing but the Gex S/R file LIVE: the regime from ITS HVL0
        const double h = hlg::hvlFromGex(S->gex);
        S->regFromGex = false;
        if (S->regSign == 0 && S->view.gexStale.empty() && std::isfinite(h) && std::isfinite(S->lastClose) && S->lastClose > 0) {
            S->regSign = S->lastClose >= h ? 1 : -1; S->regFromGex = true; S->regGexHvl = h;
            for (size_t q = 0; q < S->view.sessSegs.size(); q++) if (S->view.sessSegs[q].s.compare(0, 6, "Regime") == 0) { S->view.sessSegs.erase(S->view.sessSegs.begin() + (long)q); break; }
            S->view.sessSegs.insert(S->view.sessSegs.begin(), hl::Seg{ S->regSign < 0 ? "Regime: Negative" : "Regime: Positive", S->regSign < 0 ? hl::C_RED : hl::C_GREEN });
        }
    }
    loadQ(*S);                               // (2.3.0) the Q-Scores top left of the header
    loadSweeps(*S);                          // (2.13.0) the HOD / LOD sweep sections: % (nightly) + today's prices (Dealer Profile key levels)
    loadRange(*S);                           // (2.19.0) the Range Day pill beside the gamma pill
    {   hrd::In I; I.ok = S->view.rdOk; I.on = S->view.rdOn; I.pr = S->view.rdPr; I.gap = S->view.rdGap; I.news = S->view.rdNews; I.x30 = S->view.rdX30;
        S->rdOut = hrd::read(S->rdf, I);
        S->view.rangePill = S->rdOut.kind < 0 ? hl::Seg{ std::string(), 0 } : hl::Seg{ S->rdOut.s, S->rdOut.kind == 1 ? hl::C_GREEN : (S->rdOut.kind == 2 ? hl::C_RED : hl::C_GREY) };
        // (2.41.3, Rassul 2026-11-20 12:09 / 12:22 CT "instead of big 52%, can you indicate the % of the avg day session range that has been consumed", "yes
        // range instead is good") the pill = the RTH range so far / the average day range (ADR = the box's trimmed mean of the prior RTH ranges);
        // grey under 100%, gold from 100%; no range yet / no ADR = no pill. The Range Day call is still computed (status / nightly), not drawn.
        {   const double a = S->view.adrTrim, r = (double)S->view.rangeT * S->tick;
            if (S->view.rangeT > 0 && S->tick > 0 && std::isfinite(a) && a > 0) { const int pc = (int)std::llround(100.0 * r / a);
                S->view.rangePill = hl::Seg{ "Range " + std::to_string(pc) + "%", pc >= 100 ? hl::C_AMBER : hl::C_GREY }; }
            else S->view.rangePill = hl::Seg{ std::string(), 0 }; }
    }
    {   std::vector<hsw::Row> hi, lo; const double openPx = (S->view.has && !S->view.prior) ? (double)S->view.open * tick : 0.0;
        hsw::build(S->sw, S->swKeys, openPx, hl::MKTS[S->mi < 0 ? 0 : S->mi].dec, hi, lo);
        S->view.swOn = true; S->view.swHi.clear(); S->view.swLo.clear();
        for (const hsw::Row& r : hi) S->view.swHi.push_back(hl::View::SwRow{ r.name, r.px, r.pct, r.elig });
        for (const hsw::Row& r : lo) S->view.swLo.push_back(hl::View::SwRow{ r.name, r.px, r.pct, r.elig });
    }
    loadPlan(*S);                            // (2.40.0) the TODAY PLAN replaces the drawn sweep sections (the sweep rows above still go to the status file)
    {   S->view.planOn = true; S->view.planBuy.clear(); S->view.planSell.clear(); S->view.planTime = S->tpPlan.time12;
        for (const tpl::Row& r : S->tpPlan.buy) S->view.planBuy.push_back(hl::View::PlanRow{ r.level, r.tags, r.chip, r.target });
        for (const tpl::Row& r : S->tpPlan.sell) S->view.planSell.push_back(hl::View::PlanRow{ r.level, r.tags, r.chip, r.target });
    }
    S->qV = hlq::fresh(S->qf, hlNowCt()); S->qJudged = S->qf.ok;   // (2.4.0) their age: stale -> "Q: STALE"
    hlq::toView(S->view, S->qf, S->view.trendReady ? hl::trendWord(S->view.trendLvl) : std::string(), S->view.trendLvl, &S->qV);
    const int pe = priceEdge();
    std::vector<hl::Box> avoid = hlAvoid(*S, pb, pe);
    {   // (2.9.3, 2026-10-28 06:38 CT, Rassul's rule "callouts never cover candles"; the left side is free again - ColumnBoard 1.8.0) the
        // visible candles are keep-outs too: grouped into ~40 px columns (high .. low + 4 px), so the table + strip dock where no candle is
        const long n = getBarCount(); RTARRAY hi(barHigh), lo(barLow); S->candleAvoid = 0;
        if (HL_CANDLE_KEEPOUT && n > 0 && (long)hi.count >= n && (long)lo.count >= n) {   // (2.15.1, Rassul 22:06 CT "it shifts .. it should be left") candles are NOT keep-outs: the box stays left
            int sl = 0, sr = -1, st = 0, sb = 0, seen = 0;
            for (long i = n - 1; i >= 0 && seen < 800; --i, ++seen) {
                PNT a, c; if (a.set((int)i, (float)hi[(int)i], kBarLeft) != RTX_OK || c.set((int)i, (float)lo[(int)i], kBarRight) != RTX_OK) break;
                const int xl = (int)a.h, xr = (int)c.h; if (xr < pb.l) break; if (xl > pb.r) continue;
                const int yt = (std::min)((int)a.v, (int)c.v) - 4, yb = (std::max)((int)a.v, (int)c.v) + 4;
                if (sr < 0) { sl = xl; sr = xr; st = yt; sb = yb; continue; }
                if (sr - xl > 40) { if (sr > pb.l + 70) { avoid.push_back(hl::Box{ sl, st, sr, sb }); ++S->candleAvoid; } sl = xl; sr = xr; st = yt; sb = yb; }   // (2.15.0) candles in the left 70 px may sit under the box (Rassul "Stretch left to chart edge")
                else { sl = (std::min)(sl, xl); st = (std::min)(st, yt); sb = (std::max)(sb, yb); }
            }
            if (sr >= 0 && sr > pb.l + 70) { avoid.push_back(hl::Box{ sl, st, sr, sb }); ++S->candleAvoid; }
        }
    }
    const Place PL = position(S->mkt);
    const hl::Opts O = opts(PL);
    {   // (2.6.0) the PRE-OPEN BOOK row: the read (cached 1 s - a live read walks the book), its hover only while the mouse is on it
        S->preShow = PL.preShow; S->preMin = PL.preMin;
        preTick(*S);
        const long long nowMs = hlNowCt() * 1000LL, st = hlNowMs();
        if (st - S->preLineMs >= 1000 || st < S->preLineMs) { S->preLine = po::lineAt(S->pre, nowMs, S->preFeed.lastEventMs >= 0 ? 1 : 0); S->preLineMs = st; }
        {   // (2.7.0) VALIDATE-CONTEXT-MARKS 2026-10-22: the Pre row is LOG ONLY until the nightly promotes it (LRA-PreOpen-<MKT>.csv PARAM,SHOW); it keeps recording
            const mp::Params PP = mp::get("PreOpen", S->mkt); S->preParamShow = mp::mode(PP, "SHOW", mp::LOG); S->preParamWhy = PP.missing ? "no file - LOG" : PP.why;
        }
        S->view.preOn = S->preShow && S->preParamShow != mp::LOG && S->preLine.show && S->pre.dayMs >= 0 && S->preState != "weekend";
        S->view.preText = S->preLine.s;
        S->view.preCol = S->preLine.col == po::COL_GREEN ? hl::C_GREEN : S->preLine.col == po::COL_RED ? hl::C_RED : hl::C_GREY;
        S->view.preHover.clear();
        if (HL_PRE_HOVER && S->inPre && S->hovWhich == 0 && S->view.preOn)
            for (const po::HLine& h : po::hover(S->pre, nowMs)) S->view.preHover.push_back(hl::Line{ hl::Seg{ h.s, h.col == po::COL_GREEN ? hl::C_GREEN : h.col == po::COL_RED ? hl::C_RED : (h.bold ? hl::C_SLATE : hl::C_GREY) } });
    }
    {   // (2.7.0) the NEWS / SETTLE window row and the Feed ? row (NewsWindow.h), checked every draw against the PC's CT clock
        S->view.notes.clear();
        const nw::Gate g = nw::atCtSec(S->mkt, hlNowCt());
        if (g.news) {
            hl::View::Note N; N.label = "News"; N.col = hl::C_AMBER;
            N.text = g.label + " \xB7 -" + std::to_string(g.pre) + " / +" + std::to_string(g.post) + " min \xB7 marks ?";
            const char* H[] = { "News / settle window ?  ", "Question: is a scheduled release or the settlement moving price right now?",
                "What it is: the window around a tier-1 release (CPI / NFP 7:30 AM, FOMC 1:00 PM), the EIA reports (CL Wed / NG Thu 9:30 AM) or this market's daily settlement.",
                "Why it matters: inside the window sweeps run wider and order-flow marks are not proven, so every mark drawn in it carries '?'.",
                "How to use: a level is a plan, not a trade, until the window ends; judge stops in R and prefer the CoB over the reversal bar.",
                "Example: ES CPI day 7:25 - 7:45 AM: an Sr at 7:31 shows as 'Sr?'." };
            for (int i = 0; i < 6; i++) N.hover.push_back(hl::Line{ hl::Seg{ i == 0 ? std::string(H[0]) + g.label : std::string(H[i]), i == 0 ? hl::C_AMBER : hl::C_SLATE } });
            S->view.notes.push_back(N);
        }
        if (g.feedBad && HL_FEED_ROW) {   // (2.13.0, Rassul 19:13 CT "get rid of the feed line": not drawn; the feed check still gates the MBO marks)
            hl::View::Note N; N.label = "Feed"; N.col = hl::C_AMBER; N.text = "? live MBO feed does not match \xB7 MBO marks record only";
            const char* H[] = { "Feed ?", "Question: can the order-by-order (MBO) marks on this market be trusted today?",
                "What it is: the nightly compares this PC's recorded MBO feed with the exchange data (LRA-FeedCheck file); here they did not match.",
                "Why it matters: Sr, St, turn orders, the queue-meter call and the reversal stages are built from that feed.",
                "How to use: those marks are recorded only (not drawn) on this market until the check passes again; price, options and levels are unaffected.",
                "Example: NQ feed dropped 3% of the book events overnight -> 'Feed ?' and no Sr / St on NQ." };
            for (int i = 0; i < 6; i++) N.hover.push_back(hl::Line{ hl::Seg{ i == 0 ? std::string(H[0]) + "  " + g.feedWhy : std::string(H[i]), i == 0 ? hl::C_AMBER : hl::C_SLATE } });
            S->view.notes.push_back(N);
        }
        S->newsLine = std::string("NEWS,") + nw::VERSION + "," + (g.news ? g.label : std::string("none")) + ",feed " + (g.feedBad ? "BAD (" + g.feedWhy + ")" : std::string("ok"));
    }
    {   // (2.29.0) THE MARKET STRENGTH LINE: this chart writes lsFlexLevels\HodLod.move-<MKT>.txt (on change, at least every 60 s) and reads the
        // other markets' files every 5 s; a market whose file is older than 10 minutes (its chart is closed) drops off the line
        const time_t nowE = time(nullptr);
        if (S->mkChecked == 0 || nowE - S->mkChecked >= 5 || nowE < S->mkChecked) {
            S->mkChecked = nowE;
            try {
                if (S->mk.ok && !S->mkt.empty()) {
                    char body[96]; std::snprintf(body, sizeof body, "%.2f,%.2f,%d,%lld", S->mk.ratio, S->mk.pos, S->mkCob.dir, S->mkCob.t);
                    if (S->mkBody != body || nowE - S->mkWritten >= 60) {
                        const std::string p = flexPath("HodLod.move-" + S->mkt + ".txt"); hl::FileOps F;
                        if (!p.empty() && hl::writeAtomic(F, p, mkm::fileLine(S->mkt, S->mk, (long long)nowE, S->mkCob))) { S->mkBody = body; S->mkWritten = nowE; S->mkWrites++; }
                    }
                }
                S->mkItems.clear(); S->mkRead = 0;
                for (int k = 0; k < 7; k++) { const std::string m = hl::MKTS[k].code; mkm::Item it;
                    if (m == S->mkt) { if (S->mk.ok) { it.mkt = m; it.ratio = S->mk.ratio; it.pos = S->mk.pos; it.epoch = (long long)nowE; it.cobDir = S->mkCob.dir; it.cobT = S->mkCob.t; S->mkItems.push_back(it); } continue; }
                    const std::string p = flexPath("HodLod.move-" + m + ".txt"); if (p.empty()) continue;
                    std::string text; long long st = 0;
                    if (hlSmallRead(p, 256, text, st) && mkm::parseLine(text, m, it)) { S->mkItems.push_back(it); S->mkRead++; } }
            } catch (...) {}
        }
        S->view.mkts.clear();
        for (const mkm::Seg& g : mkm::line(S->mkItems, (long long)nowE))
            S->view.mkts.push_back(hl::View::MkSeg{ g.s, g.flat ? hl::C_GREY : g.dir > 0 ? hl::C_GREEN : hl::C_RED, g.bold, g.bold ? g.dir : 0 });
        S->view.cobs.clear(); S->view.swChips.clear(); S->view.cobChips.clear();
        // (2.35.0) the latest Cob (Rev), Sw and BkTst of every market: the 14 record files are read (bounded, kept by stamp) and parsed at
        // most every 5 s; the draw only copies the finished badges
        try {
            if (S->tsChecked == 0 || nowE - S->tsChecked >= 5 || nowE < S->tsChecked) {
                S->tsChecked = nowE; S->tsFiles = 0;
                const long long nowL = hlNowCt(), from = tsig::sessionStart(S->lastClosedAbs > 0 ? S->lastClosedAbs - 1 : nowL);   // (2.42.3) the session of the chart's last candle, not the PC clock: after the close / over the weekend the rows keep the last session (Rassul 17:05 CT "when i restart will they be in the signal line")
                std::vector<tsig::Sig> all;
                for (int k = 0; k < 7; k++) { const std::string m = hl::MKTS[k].code;
                    const std::string ps[2] = { flexPath(std::string("RevRead") + HL_SEP + "wy-" + m + "-180.txt"), flexPath(std::string("CobSignal") + HL_SEP + m + "-180.csv") };
                    for (int j = 0; j < 2; j++) { const std::string& p = ps[j]; if (p.empty()) continue; std::string t; long long st = -1;
                        if (hlSmallRead(p, tsig::MAX_BYTES, t, st)) { auto& e = S->tsText[p]; if (e.first != st) { e.first = st; e.second.swap(t); } S->tsFiles++; }
                        else if (st == -1) S->tsText.erase(p);   // missing: dropped; too big: the last good text is kept
                        const auto it = S->tsText.find(p); if (it == S->tsText.end()) continue;
                        const std::vector<tsig::Sig> v = j == 0 ? tsig::parseWy(it->second.second, m, from, nowL) : tsig::parseCob(it->second.second, m, from, nowL);
                        all.insert(all.end(), v.begin(), v.end()); } }
                S->tsSigs = (int)all.size(); S->tsLatest = tsig::latest(all); S->tsAll = all;
            }
            // (2.37.2, Rassul 22:53 CT "remove signals after an hour") a tag shows for 60 min after its candle, aged on the chart's newest
            // bar time (the last closed bar's END = the forming bar's start); the PC clock only when no bar time is known
            S->tsClock = tsig::ageClock(S->lastClosedAbs, hlNowCt());
            const std::vector<tsig::Sig> keep = tsig::freshOnly(S->tsLatest, S->tsClock);
            S->tsExpired = (int)(S->tsLatest.size() - keep.size());
            for (const tsig::Sig& g : keep) S->view.cobs.push_back(hl::View::CobSeg{ g.mkt, tsig::clock12(g.t), g.dir, tsig::label(g) });
            // (2.42.0) the two rows: every Sw / Cob of the last 60 min (not only the latest per market), newest first
            S->view.swChips.clear(); S->view.cobChips.clear();
            for (int rr = 0; rr < 2; rr++) for (const tsig::Sig& g : tsig::rowOf(S->tsAll, rr == 0 ? "Sw" : "Cob", S->tsClock)) {
                htop::Chip c; c.mkt = tsig::mktLabel(g.mkt); c.when = tsig::clock12(g.t); c.lv = g.lv; c.num = g.num; c.dir = g.dir; (rr == 0 ? S->view.swChips : S->view.cobChips).push_back(c); }
        } catch (...) {}
        S->tsShown = (int)S->view.cobs.size();
    }
    {   // (2.14.0, Rassul 20:06-20:38 CT mockup v14) the 1st-extreme time table, the Day forecast, RTH % done and the bar's time left
        S->view.tmOk = hsw::timeCum(S->sw, S->view.tmCum); S->view.tmOpenMin = S->mi >= 0 ? hl::MKTS[S->mi].open : -1; S->view.tmQ = S->sw.tmN > 0 && S->sw.tmN < hsw::MIN_N;
        S->view.tm2Ok = hsw::timeCum2(S->sw, S->view.tm2Cum, S->view.tm2Open);
        S->view.secOk = hsw::secRow(S->sw, S->view.secK, S->view.secMin, S->view.secPct, S->view.secLast, S->view.secOpen);   // (2.50.0) the 2nd-extreme row (SEC2)
        S->view.gapAvg = S->sw.ok ? S->sw.gapAvg : -1;   // (2.59.0) the nightly's average HOD <-> LOD time (GAPAVG)
        S->view.sxHi.clear(); S->view.sxLo.clear();   // (2.51.0) the HOD / LOD swept lines, in the nightly's row order
        if (S->sw.ok) { for (const std::string& k : S->sw.hiOrd) { const auto it = S->sw.hi.find(k); if (it == S->sw.hi.end()) continue; hl::SwCell c; c.name = k; c.pct = it->second.pct; c.rnd = it->second.rnd; S->view.sxHi.push_back(c); }
                        for (const std::string& k : S->sw.loOrd) { const auto it = S->sw.lo.find(k); if (it == S->sw.lo.end()) continue; hl::SwCell c; c.name = k; c.pct = it->second.pct; c.rnd = it->second.rnd; S->view.sxLo.push_back(c); } }   // (2.49.0) the 2-hour table, labelled from the nightly's own open
        S->view.hdrExtra.clear(); S->view.hdrLeft.clear();
        const int t = S->view.onOk ? hsw::onTercile(S->sw, (double)(S->view.onHi - S->view.onLo) * tick, S->view.adrTrim) : -1;
        const std::string day = hsw::dayText(S->sw, t);
        if (!day.empty()) S->view.hdrExtra.push_back(hl::Seg{ "Day  " + day, hl::C_SLATE });
        if (hl::HDR_LEFT && S->mi >= 0) {   // (2.23.0) "RTH opens / % done" and "Bar m:ss left" are not shown
            const hl::Mkt& K = hl::MKTS[S->mi]; const long long now = hlNowCt(); const int sod = (int)(((now % 86400) + 86400) % 86400), mod = sod / 60;
            std::string rth;
            if (mod < K.open) rth = "RTH opens " + hl::clkAmPm(K.open);
            else if (mod >= K.close) rth = "RTH closed";
            else rth = "RTH " + std::to_string((int)((mod - K.open) * 100 / (K.close - K.open))) + "% done";
            S->view.hdrLeft.push_back(hl::Seg{ rth, hl::C_SLATE });
            const int per = S->per > 0 && S->per <= 3600 ? (int)S->per : 0;
            if (per > 0) { const int left = per - (sod % per); char b[32]; std::snprintf(b, sizeof b, "Bar %d:%02d left", left / 60, left % 60); S->view.hdrLeft.push_back(hl::Seg{ b, hl::C_SLATE }); }
        }
        try {   // (2.28.0, Rassul 2026-11-16 13:06 CT "fill up the black space with session close time and when the last date to trade the contract ... compact") right after the market: "Close 4:00 PM" (the chart session's close) and "LTD Dec 18 (32d)" (the contract's last trading day, IRT's own SYM_EXPDATE; amber within 7 days, red within 3)
            const RTDATE last = S->lastStamp; struct tm t;
            if (last) { const RTDATE stop = getSessionStop(last); memset(&t, 0, sizeof(t));
                if (stop && getLocaltime(stop, &t) && t.tm_hour >= 0 && t.tm_hour < 24 && t.tm_min >= 0 && t.tm_min < 60) S->view.hdrLeft.push_back(hl::Seg{ "Close " + hl::clkAmPm(t.tm_hour * 60 + t.tm_min), hl::C_SLATE }); }
            const RTDATE ex = (RTDATE)(unsigned long)getLongProperty(SYM_EXPDATE);   // a long: the RTDATE does not fit a signed 32-bit long
            memset(&t, 0, sizeof(t));
            if (last && ex && getLocaltime(ex, &t) && t.tm_mon >= 0 && t.tm_mon <= 11 && t.tm_mday >= 1 && t.tm_mday <= 31) {
                const long long days = (long long)ex / 86400 - (long long)last / 86400;
                if (days >= 0 && days <= 400) { static const char* const MON[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
                    char b[48]; std::snprintf(b, sizeof b, "LTD %s %d (%lldd)", MON[t.tm_mon], t.tm_mday, days);
                    S->view.hdrLeft.push_back(hl::Seg{ b, days <= 3 ? hl::C_RED : days <= 7 ? hl::C_AMBER : hl::C_SLATE }); } }
        } catch (...) {}
    }
    S->placeLine = "PLACE,pos " + std::to_string(PL.pos) + ",dx " + std::to_string(O.dx) + ",dy " + std::to_string(O.dy) + (PL.why.empty() ? "" : "," + PL.why)
                 + "\nOPTS,table " + (O.table ? "on" : "off (Show table unchecked in Settings)") + ",projection " + (O.proj ? "on" : "off") + ",mark " + (O.mark ? "on" : "off") + ",moves " + std::to_string(S->hyst.moves) + "\n";
    {   // (2.25.0) the call line's tail (the Lvl read), FLIPPED, the upcoming sweep level, the time table only until the first extreme is in
        S->view.callTail.clear();
        if (S->rbox.ok && !S->rbox.lvl.text.empty() && S->rbox.lvl.text != "Lvl: no level near") S->view.callTail.push_back(hl::Seg{ S->rbox.lvl.text, hl::C_GREY });
        const bool firstIn = S->view.firstCalledIn || S->view.firstFinal;
        if (S->view.session != S->callSess) { S->callSess = S->view.session; S->callSide = 0; S->callFlip.clear(); }
        if (!S->view.prior && firstIn && S->view.side != 0) {
            if (S->callSide != 0 && S->callSide != S->view.side) { const long long nowF = hlNowCt(); S->callFlip = "FLIPPED " + hl::clkAmPm((int)((((nowF % 86400) + 86400) % 86400) / 60)); }
            S->callSide = S->view.side; }
        S->view.callFlip = S->view.prior ? std::string() : S->callFlip;
        hl::markSweeps(S->view, S->rbox.ok ? S->rbox.px : NAN, S->rbox.ok && std::isfinite(S->rbox.atr) ? S->rbox.atr / 4 : NAN);
        if (hl::CALL_ROW && firstIn) S->view.tmOk = false;
    }
    hl::Layout L = hl::layoutAll(S->view, pb, yOf, M, pe, PL.pos, projX, &avoid, &O);
    {   // (2.0.6) the table's place has hysteresis: a new spot only after 2 draws, never straight back (reset when the settings change)
        if (PL.sig != S->hystPlaceSig || pb.l != S->hystPane.l || pb.t != S->hystPane.t || pb.r != S->hystPane.r || pb.b != S->hystPane.b) { S->hyst.reset(); S->hystPlaceSig = PL.sig; S->hystPane = pb; }   // settings or the pane changed: start clean
        if (L.tableOk) {
            const bp::Box want = bp::mk(L.table.l, L.table.t, L.table.l + 1, L.table.t + 1);
            bool blocked = false; if (S->hyst.have) for (const hl::Box& a : avoid) { const bp::Box c = bp::mk(S->hyst.cur.l, S->hyst.cur.t - (L.gexOk ? L.table.t - L.gexRow.t : 0), S->hyst.cur.l + (L.table.r - L.table.l), S->hyst.cur.t + (L.table.b - L.table.t));   /* (2.4.4) + the strip */ if (bp::overlap(c, bp::mk(a.l, a.t, a.r, a.b))) blocked = true; }
            bp::Box got = S->hyst.step(want, blocked);
            const int tw = L.table.r - L.table.l, th = L.table.b - L.table.t, sh = L.gexOk ? L.table.t - L.gexRow.t : 0;   // (2.4.4) + the Gex S/R strip above
            if (got.l < pb.l || got.t - sh < pb.t || got.l + tw > pb.r || got.t + th > pb.b) { S->hyst.reset(); got = S->hyst.step(want); }   // never kept outside the pane
            const int dx = got.l - L.table.l, dy = got.t - L.table.t;
            if (dx || dy) { for (size_t i = 0; i < L.items.size(); ++i) if (L.items[i].role == hl::R_TABLE || L.items[i].role == hl::R_NOTE) { L.items[i].l += dx; L.items[i].r += dx; L.items[i].t += dy; L.items[i].b += dy; }
                            L.table.l += dx; L.table.r += dx; L.table.t += dy; L.table.b += dy;
                            if (L.gexOk) { L.gexRow.l += dx; L.gexRow.r += dx; L.gexRow.t += dy; L.gexRow.b += dy; }
                            if (L.qOk) { L.qBox.l += dx; L.qBox.r += dx; L.qBox.t += dy; L.qBox.b += dy; }
                            if (L.preOk) { L.preRow.l += dx; L.preRow.r += dx; L.preRow.t += dy; L.preRow.b += dy; }   // (2.6.0)
                            if (L.dayOk) { L.dayBox.l += dx; L.dayBox.r += dx; L.dayBox.t += dy; L.dayBox.b += dy; }   // (2.7.0)
                            for (size_t q = 0; q < L.noteRows.size(); ++q) { L.noteRows[q].l += dx; L.noteRows[q].r += dx; L.noteRows[q].t += dy; L.noteRows[q].b += dy; } }
        }
    }
    {   // (2.11.0, 2026-10-28 12:50 CT Rassul "the hod lod should be on the right of the level column not in it. and it should be on the bottom left
        // next to the levels column") the docked table sits at the BOTTOM-LEFT of the price area, immediately RIGHT of the Key Levels column (ColumnBoard 1.9.1)
        // was (2.10.0, 2026-10-28, Rassul 12:16 CT "move the hod lod box aligned with the liquidity profile on the left"; the level badges moved into
        // lsDealerProfile 2.33.0's Key Levels column at the pane's LEFT edge) while that column is on this chart the table + its strip / Q header /
        // rows dock at the column's TOP-LEFT (under the IRT title row) whatever the Position setting; the column takes the table's width
        S->docked = 0; S->dockLine = S->dockKeys ? "KEYS_DOCK,column " + std::to_string(S->keysW) + " px" : std::string("KEYS_DOCK,no Key Levels column (Position setting)");
        if (S->dockKeys && L.tableOk) {
            int ul = L.table.l, ut = L.table.t, ur = L.table.r, ub = L.table.b;
            auto add = [&](const hl::Box& b) { if (b.r > b.l && b.b > b.t) { ul = (std::min)(ul, b.l); ut = (std::min)(ut, b.t); ur = (std::max)(ur, b.r); ub = (std::max)(ub, b.b); } };
            if (L.gexOk) add(L.gexRow);
            if (L.qOk) add(L.qBox);
            if (L.preOk) add(L.preRow);
            if (L.dayOk) add(L.dayBox);
            for (size_t q = 0; q < L.noteRows.size(); ++q) add(L.noteRows[q]);
            const cb::Dock d = cb::dockKeys(ul, ut, ur, ub, (int)pane.left, (int)pane.top, (int)pane.bottom, S->keysW);   // (2.11.0) bottom-left, right of the column
            if (d.ok) {
                const int dx = d.dx, dy = d.dy;
                for (size_t i = 0; i < L.items.size(); ++i) if (L.items[i].role == hl::R_TABLE || L.items[i].role == hl::R_NOTE) { L.items[i].l += dx; L.items[i].r += dx; L.items[i].t += dy; L.items[i].b += dy; }
                L.table.l += dx; L.table.r += dx; L.table.t += dy; L.table.b += dy;
                if (L.gexOk) { L.gexRow.l += dx; L.gexRow.r += dx; L.gexRow.t += dy; L.gexRow.b += dy; }
                if (L.qOk) { L.qBox.l += dx; L.qBox.r += dx; L.qBox.t += dy; L.qBox.b += dy; }
                if (L.preOk) { L.preRow.l += dx; L.preRow.r += dx; L.preRow.t += dy; L.preRow.b += dy; }
                if (L.dayOk) { L.dayBox.l += dx; L.dayBox.r += dx; L.dayBox.t += dy; L.dayBox.b += dy; }
                for (size_t q = 0; q < L.noteRows.size(); ++q) { L.noteRows[q].l += dx; L.noteRows[q].r += dx; L.noteRows[q].t += dy; L.noteRows[q].b += dy; }
                S->docked = 1; S->dockLine += ",docked bottom-left right of the column at " + std::to_string(ul + dx) + "," + std::to_string(ut + dy) + " (" + std::to_string(ur - ul) + " x " + std::to_string(ub - ut) + ")";
            } else S->dockLine += ",table taller than the pane: own Position";
        }
        S->placeLine += S->dockLine + "\n";
    }
    {   // (2.17.7, 2026-11-03 Rassul "go" on hodlod_wide.png) the box runs to the PRICE AXIS (the price pane's drawing-area right edge): same rows,
        // font and colours, the extra width spread over SESSION | HOD SWEEPS | LOD SWEEPS; it may cover the bottom of lsDealerProfile's
        // LIQUIDITY column (Rassul accepted). Placement / hysteresis / dock above are unchanged: pass 2 is moved onto their final spot.
        RCT sc; sc.getScaleRect();
        int axisR = (int)pane.right; if (sc.left > pane.left + 100 && sc.left < pane.right) axisR = (int)sc.left;   // the axis inside the pane rect (some hosts include it)
        // (2.41.1, Rassul 2026-11-20 11:58 CT "shorten the strip to the vertical price line so it doesnt overlap the delta profile") the box stops
        // at the last candle's right edge (the profiles live right of it); a box already wider than that keeps its own width
        if (pe > (int)pane.left + 300 && pe < axisR) axisR = pe + 1;
        const int w0 = L.table.r - L.table.l;
        const bool st = hl::stretchToAxis(L, S->view, pb, yOf, M, pe, PL.pos, projX, &avoid, O, axisR);
        S->placeLine += "AXIS_FILL," + std::string(st ? "on" : "off") + ",axis " + std::to_string(axisR) + ",width " + std::to_string(w0) + " -> " + std::to_string(L.table.r - L.table.l) + (L.tableOk ? ",right " + std::to_string(L.table.r) : std::string()) + "\n";
        // (2.17.9) which sweep form was drawn: full / compact 1-3 / off (only when no form fits the pane)
        static const char* const TIER_TXT[4] = { "full", "compact 1 (no caption)", "compact 2 (half % bars)", "compact 3 (no % bars)" };
        S->placeLine += "SWEEPS," + std::string(!L.tableOk ? "no table" : L.swOk && L.swTier >= 0 && L.swTier <= 3 ? TIER_TXT[L.swTier] : (S->view.swOn && (!S->view.swHi.empty() || !S->view.swLo.empty()) ? "off (no sweep form fits the pane: the header-only box)" : "off (no sweep rows)"))
                      + ",font " + std::to_string(L.tableFs) + "\n";
        {   char rb[400]; std::snprintf(rb, sizeof rb, "RANGEDAY,%s,%s,pBig %.2f,pSmall %.2f,on %.2f,prior %.2f,gap %.2f,news %d,x30 %.2f,atr14 %.6g,%s,xr %.2f\n",   // (2.19.0; xr = Exp Range)
                S->rdOut.s.empty() ? "none" : S->rdOut.s.c_str(), S->rdOut.post ? "30-min read" : "pre-open read", S->rdOut.pBig, S->rdOut.pSmall,
                S->view.rdOn, S->view.rdPr, S->view.rdGap, S->view.rdNews, S->view.rdX30, S->view.rdAtr, S->rdWhy.empty() ? "ok" : S->rdWhy.c_str(), S->rdOut.xr);
            S->placeLine += rb;
            // (2.19.0) the sweep rows as drawn, for the MQ Reader's 1st-extreme sweep table (bridge /api/reader "hodlod_box")
            for (int sd = 0; sd < 2; sd++) for (const hl::View::SwRow& r : sd ? S->view.swLo : S->view.swHi)
                S->placeLine += std::string("SWROW|") + (sd ? "LOD" : "HOD") + "|" + r.name + "|" + r.px + "|" + r.pct + "|" + (r.elig ? "1" : "0") + "\n";   // '|': prices carry commas
            // (2.40.0) the TODAY PLAN as drawn (the sweep sections above are no longer drawn; their SWROW lines stay for the bridge's sweep odds)
            S->placeLine += tpl::statusLine(S->tpPlan, "htf " + S->tpHtfWhy + " ; reader " + S->tpStWhy + (L.planOk ? " ; drawn" : " ; not drawn (pane too narrow: the header-only box)")); }
    }
    // (2.43.0, Rassul 2026-11-22 19:10 CT "only keep the now line") NOW LINE ONLY: the box was laid out above (placement, hysteresis, dock, width -
    // all unchanged) only for its SPOT; it is not drawn. The layout is redone with no table, so the projection runs uncut and its label keeps
    // clear of nothing that is not there (exactly as Show table off). HL_BOX_DRAW true = the 2.42.4 picture.
    const bool boxLaid = L.tableOk; const hl::Box boxAt = L.table; const std::vector<hl::Box> boxNotes = L.noteRows; int nsForm = -1;
    if (!hl::HL_BOX_DRAW && boxLaid) { hl::Opts O3 = O; O3.table = false; L = hl::layoutAll(S->view, pb, yOf, M, pe, PL.pos, projX, &avoid, &O3); }
    if (S->fxHave && S->fxView.called && S->fxIdx >= 0 && S->fxIdx < (int)getBarCount()) {   // (2.0.0) the LOD? / HOD? marker on the called candle
        PNT p; int mx = -1;
        if (p.set(S->fxIdx, (float)S->fxView.price, kBarCenter) == RTX_OK && p.h > 0) mx = (int)p.h;
        std::function<int(double)> yPx = [&](double v) { return (int)getVerticalDrawPosition((float)v); };
        const size_t m0 = L.items.size();
        // (2.70.2) the left Options column (lsOptionsProfile 2.3.0, LRA_OPC_) is a block the marker keeps off - only for this call
        const size_t nb0 = L.blocks.size(); bool opc = false;
        {   const char* osy = getSymbol(); const char* ocl = getChartLabel(); std::string ov; bb::Rect orc;
            if (osy && ocl && bb::bbGet(bb::key("LRA_OPC_", osy, getSecondsPerBar(), ocl), ov) && !ov.empty() && bb::decBanner(ov, hlNowMs(), orc)) {
                L.blocks.push_back(hl::Box{ orc.l, orc.t, orc.r, orc.b }); opc = true; } }
        hlfx::marker(L, S->fxView, pb, mx, yPx, M);
        if (opc && L.blocks.size() > nb0) L.blocks.erase(L.blocks.begin() + (long)nb0);   // (2.70.2 review F7) only the column goes: the marker's own box stays
        hl::tagElem(L, m0, hl::E_MARK);
    }
    {   // (2.1.0) the GEX row's hover: open while the mouse is on the row (or its detail); closed once the cursor left this pane
        if (S->inGex) { int cx = 0, cy = 0; if (hlCursor(cx, cy) && (std::abs(cx - S->gexCurX) > 8 || std::abs(cy - S->gexCurY) > 8)) S->inGex = false; }
        if (HL_HOVERS && S->inGex && L.gexOk) hl::layoutGexHover(L, S->view, pb, pe > 0 ? pe : pb.r, M);
        if (S->inQ) { int cx = 0, cy = 0; if (hlCursor(cx, cy) && (std::abs(cx - S->qCurX) > 8 || std::abs(cy - S->qCurY) > 8)) S->inQ = false; }   // (2.3.0) the Q-Scores' detail
        if (HL_HOVERS && S->inQ && L.qOk && !S->inGex) hl::layoutQHover(L, S->view, pb, pe > 0 ? pe : pb.r, M);
        if (S->inPre) { int cx = 0, cy = 0; if (hlCursor(cx, cy) && (std::abs(cx - S->preCurX) > 8 || std::abs(cy - S->preCurY) > 8)) S->inPre = false; }   // (2.6.0) the Pre row's detail
        if (HL_PRE_HOVER && S->inPre) {   // (2.7.0) the hovered row's detail: Pre / day type / a note row
            const std::vector<hl::Line>* hv = nullptr; const int w = S->hovWhich;
            if (w == 0 && L.preOk) hv = &S->view.preHover;
            else if (w == 1 && L.dayOk) hv = &S->view.dayHover;
            else if (w >= 2 && (size_t)(w - 2) < S->view.notes.size() && (size_t)(w - 2) < L.noteRows.size()) hv = &S->view.notes[(size_t)(w - 2)].hover;
            if (hv) hl::layoutRowHover(L, *hv, pb, pe > 0 ? pe : pb.r, M);
        }
    }
    hl::applyOpts(L, O);                      // (2.0.5) the Settings checkboxes and colours
    S->lastGexOk = L.gexOk && L.tableOk; S->lastGexRow = L.gexRow; S->lastHoverOk = L.gexHoverOk && L.tableOk; S->lastGexHover = L.gexHover;
    if (!S->lastGexOk) S->inGex = false;
    S->lastQOk = L.qOk && L.tableOk; S->lastQBox = L.qBox; S->lastQHoverOk = L.qHoverOk && L.tableOk; S->lastQHover = L.qHover;
    if (!S->lastQOk) S->inQ = false;
    S->lastPreOk = L.preOk && L.tableOk; S->lastPreRow = L.preRow; S->lastPreHoverOk = L.preHoverOk && L.tableOk; S->lastPreHover = L.preHover;   // (2.6.0)
    S->lastTargets.clear();                                                // (2.7.0) every row with a hover
    if (L.tableOk) {
        if (L.preOk) S->lastTargets.push_back(std::make_pair(0, L.preRow));
        if (L.dayOk) S->lastTargets.push_back(std::make_pair(1, L.dayBox));
        for (size_t q = 0; q < L.noteRows.size(); ++q) S->lastTargets.push_back(std::make_pair(2 + (int)q, L.noteRows[q]));
    }
    S->lastPreOk = !S->lastTargets.empty();
    if (!S->lastPreOk) S->inPre = false;
    S->placeLine += hlq::statusLine(S->qf, S->qWhy, S->qJudged ? &S->qV : nullptr) + "Q_BOX," + (S->lastQOk ? std::to_string(L.qBox.l) + "," + std::to_string(L.qBox.t) + "," + std::to_string(L.qBox.r) + "," + std::to_string(L.qBox.b) : std::string("none"))
                  + ",hover " + (S->lastQHoverOk ? std::to_string(L.qHover.l) + "," + std::to_string(L.qHover.t) + "," + std::to_string(L.qHover.r) + "," + std::to_string(L.qHover.b) : std::string("off")) + ",hovers " + std::to_string(S->qHovers) + "\n";
    S->placeLine += hlg::statusLine(S->gex, S->view, S->gexWhy) + "GEX_BOX," + (S->lastGexOk ? std::to_string(L.gexRow.l) + "," + std::to_string(L.gexRow.t) + "," + std::to_string(L.gexRow.r) + "," + std::to_string(L.gexRow.b) : std::string("none"))
                  + ",hover " + (S->lastHoverOk ? std::to_string(L.gexHover.l) + "," + std::to_string(L.gexHover.t) + "," + std::to_string(L.gexHover.r) + "," + std::to_string(L.gexHover.b) : std::string("off")) + ",hovers " + std::to_string(S->gexHovers) + "\n";
    {   // (2.4.0) the regime's source, for the status file (FLIP / the session GAM are shown only to prove they are not used)
        const int dec = hl::MKTS[S->mi < 0 ? 0 : S->mi].dec;
        S->placeLine += std::string("REGIME,") + (S->regFromGex ? std::string(S->regSign > 0 ? "Pos" : "Neg") + " (from Gex S/R HVL0 " + hl::trimNum(S->regGexHvl, dec) + ", LIVE)"
                                                 : std::string(S->regV.stale() && S->hvl.ok ? "STALE" : (S->regSign > 0 ? "Pos" : (S->regSign < 0 ? "Neg" : "none"))))
                      + ",src GammaProfile-MQ-" + S->mkt + ".csv HVL0 " + (S->hvl.ok ? S->hvl.hvlTxt : std::string("-"))
                      + ",close " + (std::isfinite(S->lastClose) ? hl::trimNum(S->lastClose, dec) : std::string("-"))
                      + ",data " + (S->hvl.ok ? std::string(fr::word(S->regV.st)) + " " + fr::ageShort(S->regV.ageSec) : std::string("-"))
                      + ",FLIP " + (S->hvl.flipTxt.empty() ? std::string("-") : S->hvl.flipTxt) + " not used,session GAM " + (S->sessGam.empty() ? std::string("-") : S->sessGam) + " not used"
                      + (S->hvlWhy.empty() ? "" : "," + S->hvlWhy) + "\n";
    }
    {   // (2.6.0) the PRE-OPEN BOOK's status
        const long long nowMs = hlNowCt() * 1000LL; const po::Engine& E = S->pre;
        {   char hb[320]; std::snprintf(hb, sizeof hb, "HTF,%s,3m ER %+.2f RSI %.1f,60m bars %d %s ER %+.2f RSI %.1f,sessions %d %s ER %+.2f RSI %.1f\n", htf::VERSION, S->htf.mEr, S->htf.mRsOk ? S->htf.mRsi : -1.0, S->htf.nH, S->htf.hOk ? "ok" : "too few", S->htf.hEr, S->htf.hRsOk ? S->htf.hRsi : -1.0, S->htf.nD, S->htf.dOk ? "ok" : "too few", S->htf.dEr, S->htf.dRsOk ? S->htf.dRsi : -1.0); S->placeLine += hb; }
        S->placeLine += S->dayLine + ",logged " + std::to_string(S->dayLogs) + ",log fails " + std::to_string(S->dayLogFails) + "\n" + S->newsLine + "\n";   // (2.7.0)
        S->placeLine += "PREOPEN," + std::string(po::VERSION) + ",state " + S->preState + ",show " + (S->preShow ? "on" : "off") + ",param SHOW " + mp::modeName(S->preParamShow) + " (" + S->preParamWhy + ")" + ",window " + std::to_string(E.P.windowMin) + " min"
                      + (E.dayMs >= 0 ? ",session " + po::sessionKey(E.dayMs) + ",open " + po::hm12(E.openMin) : std::string()) + ",near " + std::to_string(E.nearTicks) + " ticks,s20 " + std::to_string(E.s20)
                      + ",snap " + (E.snapDone ? "done" : "no") + ",imb " + (E.imbDone ? "done" : "no") + ",restored " + std::to_string(S->preRestored) + ",written " + std::to_string(S->preWrites) + ",fails " + std::to_string(S->preWriteFails)
                      + ",line '" + S->preLine.s + "',row " + (S->lastPreOk ? std::to_string(S->lastPreRow.l) + "," + std::to_string(S->lastPreRow.t) + "," + std::to_string(S->lastPreRow.r) + "," + std::to_string(S->lastPreRow.b) : std::string("none")) + ",hovers " + std::to_string(S->preHovers) + "\n"
                      + "PREFEED," + S->preFeed.stateText(hlNowMs()) + ",via " + (S->preFeed.via.empty() ? std::string("-") : S->preFeed.via) + ",opens " + std::to_string(S->preFeed.opens) + ",events " + std::to_string(S->preFeed.events)
                      + ",routed " + std::to_string(S->preRouted) + ",book " + std::to_string(E.book.size()) + ",ignored " + std::to_string(E.ignored) + ",caps " + std::to_string(S->preFeed.capHits) + ",faults " + std::to_string(S->preFeed.faults)
                      + ",clock " + (S->preTimerOn ? "on" : "off") + ",want " + (E.wantFeed(nowMs) ? "yes" : "no") + "\n";
    }
    postMst(*S);                             // (2.4.0) the Market State (behind the scenes; nothing drawn changes)
    execute(L);
    hl::Box stripBox = { 0, 0, 0, 0 }; bool stripOk = false;   // (2.21.0) the read strip's rectangle: a confirm badge keeps off it
    static const bool HL_READBOX_DRAW = false;   // (2.34.0, Rassul 16:18 CT) the Now read box is not drawn (true brings it back)
    static const int HL_RB_LEFT = 4;   // (2.22.2) the read box's left edge = the pane left + 4 px (was + 38)
    if (S->rbox.ok) {   // (2.31.0, Rassul 2026-11-17 07:16-07:18 CT "is the flow read realtime and updating", "yes , i want it to be realtime flow") THE FLOW LINE, LIVE:
        // once a second - the Delta Profile's signal files are re-read when they changed and "still in play" is tested against the LIVE last price,
        // so an event price has traded through drops out at once and a new event shows without waiting for the candle to close
        const long long fms = hlNowMs();
        if (S->rbFlowMs < 0 || fms < S->rbFlowMs || fms - S->rbFlowMs >= 1000) {
            S->rbFlowMs = fms;
            try {
                long long st = 0; for (const std::string& p : S->rbSigPaths) st += hlFileStamp(p);
                if (st != S->rbFlowStamp) { S->rbFlowStamp = st; std::string all; for (const std::string& p : S->rbSigPaths) { std::string t; long long s2 = -1; if (hlSmallRead(p, 2 * 1024 * 1024, t, s2)) all += t; } S->rbFlow.sigs = rbx::parseSigs(all); }
                double live = NAN; { const long n2 = getBarCount(); if (n2 > 0) { RTARRAY cl2(barClose); if ((long)cl2.count >= n2) live = (double)cl2[(int)(n2 - 1)]; } }
                S->rbFlow.livePx = live;
                if (!S->rbFlow.bars.empty()) { rbx::applyFlow(S->rbox, rbx::flowLine(S->rbFlow, S->rbox.at + S->rbFlow.per, S->rbox.atr)); S->rbFlowRuns++; }
                {   // (2.32.0, Rassul 2026-11-17 11:16-12:12 CT "look at the green candle and the flow .. it doesnt match", "build") THE NOW LINE: the forming
                    // candle's market orders (fact M, lsRevRead 0.14.0, posted once a second): lots bought / sold and |delta| x its 20-candle normal
                    const char* msy = getSymbol(); const char* mcl = getChartLabel(); std::vector<sb::Fact> mf; rbx::LiveIn lv;
                    if (msy && mcl && sb::readFacts('M', msy, getSecondsPerBar(), mcl, fms, mf, false)) {
                        const sb::Fact* nf = nullptr; for (const sb::Fact& f : mf) if (f.state == 0 && (!nf || f.bar >= nf->bar)) nf = &f;
                        if (nf && std::isfinite(nf->lo) && std::isfinite(nf->hi) && nf->lo >= 0 && nf->hi >= 0) { lv.ok = true; lv.sell = (long long)std::llround(nf->lo); lv.buy = (long long)std::llround(nf->hi); lv.x = nf->val > 0 ? nf->val : NAN; } }
                    S->rbNowOk = lv.ok;
                    rbx::applyNow(S->rbox, rbx::nowLine(lv, rbx::clockOf(S->rbox.at + S->rbFlow.per))); }
            } catch (...) {}
        }
    }
    if (S->rbox.ok) {   // (2.26.0) the Book line: lsBookFlow's newest defend ratios (fact F, this chart), re-read once a second; the forming candle when it is there
        const long long bms = hlNowMs();
        if (S->rbBookMs < 0 || bms < S->rbBookMs || bms - S->rbBookMs >= 1000) {
            S->rbBookMs = bms; rbx::BookIn bk; S->rbBookN = -1;
            const char* bsy = getSymbol(); const char* bcl = getChartLabel(); std::vector<sb::Fact> bf;
            if (bsy && bcl && sb::readFacts('F', bsy, getSecondsPerBar(), bcl, bms, bf, false)) {
                S->rbBookN = (int)bf.size(); const sb::Fact* nf = nullptr;
                for (const sb::Fact& f : bf) if (!nf || f.bar >= nf->bar) nf = &f;
                if (nf && nf->bar + 2LL * (long long)getSecondsPerBar() >= S->rbox.at) { bk.ok = true; bk.b = nf->lo; bk.s = nf->hi; bk.bits = nf->code; }
            }
            rbx::applyBook(S->rbox, bk);
        }
    }
    S->nlDrawn = false;
    if (!S->nlBars.empty() && S->tick > 0) {   // (2.36.0) THE NOW LEVELS LINE, live once a second on the forming candle (NowLevels.h)
        const long long nms = hlNowMs();
        if (S->nlMs < 0 || nms < S->nlMs || nms - S->nlMs >= 1000) {
            S->nlMs = nms;
            try {
                const time_t nowE = time(nullptr);
                if (S->nlWyChecked == 0 || nowE - S->nlWyChecked >= 3 || nowE < S->nlWyChecked) {   // lsRevRead's marks for this market / bar size
                    S->nlWyChecked = nowE;
                    const std::string p = flexPath(std::string("RevRead") + HL_SEP + "wy-" + S->mkt + "-" + std::to_string(S->per) + ".txt"); std::string t; long long st = -1;
                    if (p.empty()) { S->nlWy.clear(); S->nlWyStamp = -1; }
                    else if (hlSmallRead(p, nowl::MAX_BYTES, t, st)) { if (st != S->nlWyStamp) { S->nlWyStamp = st; S->nlWy.swap(t); } }
                    else if (st == -1) { S->nlWy.clear(); S->nlWyStamp = -1; }   // missing: no marks; too big: the last good text is kept
                }
                double live = S->rbox.ok ? S->rbFlow.livePx : NAN;   // the read box's once-a-second last price when it ran, else the chart's own
                if (!std::isfinite(live)) { const long n2 = getBarCount(); if (n2 > 0) { RTARRAY cl2(barClose); if ((long)cl2.count >= n2) live = (double)cl2[(int)(n2 - 1)]; } }
                nowl::Bar& f = S->nlBars.back();
                if (std::isfinite(live) && live > 0) { S->nlFh = std::isfinite(S->nlFh) ? (std::max)(S->nlFh, live) : live; S->nlFl = std::isfinite(S->nlFl) ? (std::min)(S->nlFl, live) : live; f.h = S->nlFh; f.l = S->nlFl; f.c = live; }
                const long long t0 = S->nlBars.size() > 1 ? S->nlBars.front().t - (long long)S->per : f.t;
                const std::vector<nowl::Mark> marks = nowl::parseWy(S->nlWy, S->tick, t0, f.t);
                std::vector<nowl::Key> keys; for (const hsw::Lv& k : S->swKeys) { size_t a = 0; const std::string& nm = k.name;   // a merged row ("PFL/PDL") gives each name
                    while (a <= nm.size()) { const size_t e = nm.find('/', a); const std::string one = nm.substr(a, e == std::string::npos ? std::string::npos : e - a); if (!one.empty()) keys.push_back(nowl::Key{ one, k.px }); if (e == std::string::npos) break; a = e + 1; } }
                for (const hsr::Lv& z : S->nlHtf) if (z.px > 0) keys.push_back(nowl::Key{ z.name, z.px });   // (2.44.0) R1 R2 S1 S2
                std::function<int(const std::string&)> stopsOf;   // (2.69.3, Rassul 15:28 "only have the nearest level that has stops") the Stops column's state (the last draw's); none yet = the nearest level each side
                if (S->stOut.ok) { const stp::Out* sp = &S->stOut; stopsOf = [sp](const std::string& nm) { return stp::status(*sp, nm); }; }
                S->nlOut = nowl::compute(S->nlBars, marks, keys, std::isfinite(live) ? live : f.c, S->tick, nowl::rthOpenMin(S->mkt), stopsOf);   // (2.45.0) Sweep Watch: untouched levels of the current session part only
                {   // (2.38.0) lsLimitProfile 2.68.0's level liquidity (DealerProfile\levelliq-<MKT>-<spb>.txt): read at most every 3 s, judged fresh every run
                    if (S->nlLiqChecked == 0 || nowE - S->nlLiqChecked >= 3 || nowE < S->nlLiqChecked) {
                        S->nlLiqChecked = nowE;
                        const std::string p = flexPath(std::string("DealerProfile") + HL_SEP + "levelliq-" + S->mkt + "-" + std::to_string(S->per) + ".txt"); std::string t; long long st = -1;
                        if (p.empty()) { S->nlLiqText.clear(); S->nlLiqStamp = -1; }
                        else if (hlSmallRead(p, 64 * 1024, t, st)) { if (st != S->nlLiqStamp) { S->nlLiqStamp = st; S->nlLiqText.swap(t); } }
                        else if (st == -1) { S->nlLiqText.clear(); S->nlLiqStamp = -1; }   // missing: no phrase; too big: the last good text is kept (and goes stale)
                    }
                }
                const nowl::Liq lq = nowl::parseLiq(S->nlLiqText, S->mkt, (long long)S->per, hlNowCt());
                S->nlLiqWhy = S->nlLiqText.empty() ? std::string("no file") : lq.why; S->nlLiqRows = (int)lq.rows.size();
                S->nlSegs = nowl::segments(S->nlOut, lq, false); S->nlLiqPhrase = false; for (const nowl::Seg& g : S->nlSegs) if (g.drop == 3) S->nlLiqPhrase = true;   // (2.64.0, 13:37 "remove Next for the stops line") no NEXT part: the box's Stops column has the next levels
                S->nlMarks = (int)marks.size(); S->nlRuns++;
                S->nlWhy = !S->nlOut.ok ? std::string("too few bars / no price")
                         : std::string(S->nlOut.bs.state == 1 ? "closed Bk " + S->nlOut.bs.name + "; " : S->nlOut.bs.state == 2 ? "closed Sw " + S->nlOut.bs.name + "; " : S->nlOut.bs.state == 3 ? "testing Bk / Sw " + S->nlOut.bs.name + "; " : S->nlOut.bs.why.empty() ? "" : S->nlOut.bs.why + "; ")   // (2.37.2) BREAK / SWEEP only at the close, from the marks
                           + (S->nlOut.tst.ok ? std::string(S->nlOut.tst.state == 2 ? "testing " : "test coming ") + S->nlOut.tst.lv + " " + std::to_string(S->nlOut.tst.pct) + "% back" : "no test: " + S->nlOut.tst.why);
            } catch (...) { S->nlSegs.clear(); S->nlWhy = "fault (kept off)"; }
            try {   // (2.39.0) THE GAMMA LINE (GammaLine.h): the MenthorQ intraday book, the last closed candle decided once + recorded, the live state
                S->gmReady = false; S->gmBadge.clear(); S->gmGvc.clear(); S->gmNext.clear();
                const long long nowCt = hlNowCt();
                S->gmV = S->gmBook.ok ? fr::judgeArrived(fr::K_MQ_LEVELS, S->gmBook.asofCt, S->gmBook.arrivedCt, nowCt) : fr::Verdict();
                if (S->mi < 0) S->gmWhy = "market not known";
                else if (!S->gmBook.ok) S->gmWhy = "gamma line: book " + S->gmBookWhy;
                else if (S->gmV.stale()) S->gmWhy = "gamma line: book " + S->gmV.tag + " (no line)";
                else {
                    const int dec = hl::MKTS[S->mi].dec;
                    std::vector<gml::NameAt> names;   // LRA-GexNodes STR names at their chart prices (MenthorQ's level names)
                    if (S->gex.ok) for (const hlg::Loc& L2 : S->gex.locs) for (const hlg::Mem& m : L2.mem) { double px = 0; if (gml::fullD(m.chartTxt, px) && !m.name.empty()) names.push_back(gml::NameAt{ px, m.name }); }
                    const gml::Ctx gc = gml::makeCtx(S->gmBook, names, S->tick, dec);
                    if (S->nlBars.size() >= 3) {   // the last CLOSED candle: decided once (found in the record or decided now and appended)
                        const long long tk = S->nlBars[S->nlBars.size() - 2].t;
                        if (tk != S->gmDecidedT) {
                            const std::string rp = flexPath(std::string("HodLod") + HL_SEP + gml::recPath(S->mkt, (long long)S->per, tk));
                            std::string rt; long long rst = -1;
                            if (!rp.empty() && !hlSmallRead(rp, gml::REC_MAX, rt, rst)) rt.clear();
                            const gml::StepR r = gml::closedStep(gc, S->nlBars, rt, S->mkt, (long long)S->per, dec, hl::HL_VERSION);
                            if (r.have && !r.append) { S->gmLast = r.ev; S->gmDecidedT = tk; }
                            else if (r.have && !rp.empty() && hlAppend(rp, gml::recHeader(), r.line)) { S->gmLast = r.ev; S->gmDecidedT = tk; S->gmRecN++; S->gmRecFile = rp; }
                            else if (r.have) { S->gmAppendFails++; S->gmLast = gml::Ev(); }   // retried on the next run; nothing shown as decided until it is written
                        }
                    }
                    double gLive = S->nlBars.empty() ? NAN : S->nlBars.back().c;
                    S->gmOut = gml::live(gc, S->nlBars, gLive, S->gmDecidedT == (S->nlBars.size() >= 2 ? S->nlBars[S->nlBars.size() - 2].t : -2) ? &S->gmLast : nullptr);
                    {   // the V / C hook (the MenthorQ integration writes it): read at most every 5 s
                        const time_t nowE = time(nullptr);
                        if (S->gmFlowChecked == 0 || nowE - S->gmFlowChecked >= 5 || nowE < S->gmFlowChecked) {
                            S->gmFlowChecked = nowE; const std::string fp = flexPath("OptFlow-" + S->mkt + ".csv"); std::string t; long long st = -1;
                            if (fp.empty()) { S->gmFlowText.clear(); S->gmFlowStamp = -1; }
                            else if (hlSmallRead(fp, gml::FLOW_MAX, t, st)) { if (st != S->gmFlowStamp) { S->gmFlowStamp = st; S->gmFlowText.swap(t); } }
                            else if (st == -1) { S->gmFlowText.clear(); S->gmFlowStamp = -1; }
                        }
                        S->gmOut.f = gml::parseFlow(S->gmFlowText, S->mkt, nowCt); S->gmFlowWhy = S->gmOut.f.why;
                    }
                    S->gmBadge = gml::badgeSegs(S->gmOut); gml::addWatchWord(S->gmBadge, S->gmOut, gLive);
                    S->gmGvc = gml::gvcSegs(S->gmOut); S->gmNext = gml::nextSegs(S->gmOut);
                    S->gmReady = !S->gmBadge.empty();
                    S->gmWhy = S->gmReady ? std::string(gml::stateWord(S->gmOut.state)) + (S->gmOut.g.dir ? (S->gmOut.g.dir > 0 ? ",G buy" : ",G sell") : ",G -") + ",g " + std::to_string(S->gmOut.g.g).substr(0, 6)
                                            + ",book " + std::string(fr::word(S->gmV.st)) + " asof " + nowl::clock12(S->gmBook.asofCt) : "gamma line: " + S->gmOut.why;
                }
            } catch (...) { S->gmReady = false; S->gmWhy = "fault (kept off)"; }
            try {   // (2.37.0) THE SPOKEN SWEEP ALERTS (SweepVoice.h): this chart's drawn Sw marks newer than its start, once per market + level + side
                const long long nowL = hlNowCt(); if (S->svStart == 0) S->svStart = nowL;
                if (S->mi < 0) S->svWhy = "market not known";
                else {
                    // (2.41.3, Rassul 2026-11-20 12:22 CT "yes cob and all market sweep voice alerts") EVERY market's sweeps and Cobs, from the same
                    // files the signal line reads (S->tsAll); the ONE hub per DLL says each once even when several charts offer it
                    const std::vector<svx::Sw> own = svx::parseSw(S->nlWy, S->svStart, nowL + 60);
                    auto colour = [&](long long t, int dir) -> int { for (size_t q = 0; q + 1 < S->nlBars.size(); q++) if (S->nlBars[q].t == t) { const nowl::Bar& b = S->nlBars[q]; return dir > 0 ? (b.c > b.o ? 1 : 0) : (b.c < b.o ? 1 : 0); } return -1; };
                    auto unknown = [](long long, int) -> int { return -1; };   // another market's candle: the wy file holds only drawn Sw marks (colour rule applied there)
                    std::lock_guard<std::mutex> lk(g_svMu); int nSw = (int)own.size(), nCob = 0;
                    S->svOffered += g_sv.offer(S->mkt, S->svStart, nowL, own, hl::MKTS[S->mi].open, hl::MKTS[S->mi].close, colour);
                    for (int k = 0; k < 7; k++) { const std::string m = hl::MKTS[k].code; std::vector<svx::Sw> sw;
                        for (const tsig::Sig& g : S->tsAll) { if (g.mkt != m) continue;
                            if (g.type == "Sw" && m != S->mkt) { svx::Sw x; x.t = g.t; x.dir = g.dir; x.lv = svx::canon(g.lv); x.st = 99; if (!x.lv.empty() && x.t >= S->svStart && x.t <= nowL + 60) sw.push_back(x); }
                            else if (g.type == "Cob" && g.t >= S->svStart && g.t <= nowL + 60) { S->svOffered += g_sv.offerCob(m, S->svStart, nowL, g.t, g.dir, hl::MKTS[k].open, hl::MKTS[k].close); ++nCob; } }
                        if (!sw.empty()) { nSw += (int)sw.size(); S->svOffered += g_sv.offer(m, S->svStart, nowL, sw, hl::MKTS[k].open, hl::MKTS[k].close, unknown); } }
                    const int sws = nSw; (void)nCob;
                    bool miss = false; std::string usedPath;
                    const bool played = g_sv.pump(hlNowMs(), [&](const std::string& f) -> long long {
                            usedPath = flexPath(std::string("Voice") + HL_SEP + f); if (usedPath.empty()) return -1;
                            std::ifstream in(usedPath.c_str(), std::ios::binary); if (!in) return -1;
                            char hb[256]; in.read(hb, sizeof hb); const std::string head(hb, (size_t)in.gcount()); in.clear(); in.seekg(0, std::ios::end); const long long sz = (long long)in.tellg();
                            const long long ms = svx::wavMs(head, sz); if (ms <= 0 || ms > 15000) return -1;
                            return hlPlayFile(usedPath) ? ms : -1; },
                        [&]() -> long long { miss = true; hlPlayFallback(); return svx::FALLBACK_MS; });
                    if (played) { const std::string lp = flexPath(std::string("HodLod") + HL_SEP + "SweepVoice.log");
                        char tb[32]; { const long long n2 = nowL; std::snprintf(tb, sizeof tb, "%s", nowl::clock12(n2).c_str()); }
                        if (!lp.empty()) hlAppend(lp, "# lsHodLod spoken sweep alerts: <CT clock>,<market>,<text>,<clip>,<played|MISSING - system sound>,<version>", std::string(tb) + "," + S->mkt + "," + g_sv.last + "," + usedPath + "," + (miss ? "MISSING - system sound" : "played") + "," + hl::HL_VERSION); }
                    S->svWhy = "start " + nowl::clock12(S->svStart) + ",sw marks after start (all markets) " + std::to_string(sws) + ",cobs " + std::to_string(nCob) + ",queue " + std::to_string((int)g_sv.q.size());
                }
            } catch (...) { S->svWhy = "fault (kept quiet)"; }
        }
    }
    S->nrKeep = -1; S->nrLvl = -1; S->nrTag.clear();
    {   // (2.36.0) at the old Now box spot: centred on the table, just above it (and its Gex strip); no table = the pane's bottom centre
        // (2.37.0, mockup hodlod-new-box-mockup.html) + at the far left of the same row (the box's left edge): the gamma pill and "0DTE Exp 3:00 PM"
        // (moved out of the box header); the Now line stays centred and is never covered - the expiry goes first, then the pill (HodLodTop.h nowLeft)
        int l = pb.l + HL_RB_LEFT, r = priceEdge(); if (r <= 0 || r > pb.r) r = pb.r; r -= 6;
        // (2.43.0) hl::nowSpot: box drawn = 4 px above it (as before); box laid out but not drawn = on its bottom edge; no box = the pane's bottom centre
        const hl::NowSpot NS = hl::nowSpot(boxLaid, boxAt, boxNotes, L.tableOk, L.gexOk, L.gexRow, (int)pane.bottom, l, r); nsForm = NS.form;
        auto meas = [&](const std::string& s2, bool bold) { return textW(s2, 10, bold); };
        // (2.48.0, Rassul 2026-11-26 08:17-08:31 CT, TopBox-mockup.html "ok build") THE HOD / LOD BOX docked on the pane's bottom edge,
        // centred on the candles (the pane's left edge to the last bar), and the Level line right on top of it, centred the same way
        // (11-26 08:11 "why is the levels not centeed like the news box at the top": it was centred on the hidden 2.43.0 box's spot)
        const int cxC = ((int)pb.l + r) / 2;
        // (2.57.0, Rassul 11-27 08:15 "the stops resting and run box needs to be a part of the hod box just like the 1st and 2nd are")
        // the Stops section is a column INSIDE the box: its size is measured first, the box reserves it after a grey divider
        S->stOk = false; S->stOut = stp::Out();
        std::vector<stp::Lv> K; for (const hsw::Lv& k : S->swKeys) K.push_back(stp::Lv{ k.name, k.px });
        std::vector<stp::Bar> SB; for (const nowl::Bar& b : S->nlBars) SB.push_back(stp::Bar{ b.t, b.h, b.l, b.c, b.o });   // (2.64.0) + the open: the session's first open
        std::vector<stp::Lv> RS; for (const hsr::Lv& z : S->nlHtf) RS.push_back(stp::Lv{ z.name, z.px });   // (2.64.0) the standing R1 / R2 / S1 / S2 for "Stops resting"
        const stp::Out SO = stp::compute(K, SB, S->mi >= 0 ? hl::MKTS[S->mi].open : 510, S->tick, SB.empty() ? NAN : SB.back().c, &RS,
                                         &S->stHist, S->mi >= 0 ? hl::MKTS[S->mi].close : -1);   // (2.65.0) + the bars before the session and the RTH close
        S->stOut = SO; S->stNowT = SB.empty() ? 0 : SB.back().t;
        // (2.61.0, Rassul 2026-12-04 09:30 "I want the cob line moved to bottom center") lsSweepCobZig 1.32.0 draws the Cob box at the bottom
        // centre and puts its rectangle on the banner board: the HOD / LOD box and the Level line sit on top of it, the Level line centred on it
        int botY = (int)pane.bottom; S->cbbOk = false;
        {   const char* csy = getSymbol(); const char* ccl = getChartLabel(); std::string cv; bb::Rect rc;
            const long long cms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (!csy || !ccl || !bb::bbGet(bb::key("LRA_CBB_", csy, getSecondsPerBar(), ccl), cv) || cv.empty()) S->cbbWhy = "none (no Cob box on this chart)";
            else if (!bb::decBanner(cv, cms, rc)) S->cbbWhy = "stale / garbled entry";
            else if (rc.b < (int)pane.bottom - 6 || rc.t <= (int)pane.top + 60) S->cbbWhy = "not at the pane's bottom";
            else { S->cbbOk = true; S->cbbBox = hl::Box{ rc.l, rc.t, rc.r, rc.b }; botY = rc.t - 1; S->cbbWhy = "above it at " + std::to_string(botY); } }
        auto measSt = [&](const std::string& s2, bool bold) { return textW(s2, stp::FS, bold); };   // (2.64.1) the column's text is stp::FS pt
        const stp::Draw SD0 = stp::layout(SO, measSt, 0, 100000, 0, 0, 1000000, true);   // dry run: the column's width and height
        const int stW = SD0.ok ? SD0.r - (SD0.l + stp::PX) : 0, stH = SD0.ok ? SD0.b - SD0.t + 2 : 0, extraW = SD0.ok ? stW + 2 : 0;
        hsb::Draw HB; S->hbWhy = "not drawn (no room)"; bool colLaid = false;   // (2.64.0 review) the box was laid out WITH the Stops column
        // (2.69.0, Rassul 2026-12-19 17:05 CT "i want the last 7 days to be in the same lod hod box but only the last 5 so it doesn't increase the height
        // of the box", hodlod-last5-in-box-mockup.html) Show last 7 = the last 5 days as a column at the box's RIGHT (HodLodLast5 1.6.0 layoutBox, the
        // box's own height); the separate panel only when the box is off or has no room for the column
        S->l5In = false; auto meas9 = [&](const std::string& s2, bool bold) { return textW(s2, l5::FS_BOX, bold); };
        int l5W = 0; S->l5NoRoom.clear(); std::string& l5NoRoom = S->l5NoRoom;
        if (PL.showLast7 && PL.showBox && S->sw.ok && !S->sw.l5.empty()) { const l5::Draw L0 = l5::layoutBox(S->sw.l5, meas9, 0, 0, 1000, 0); if (L0.ok) l5W = L0.r - L0.l + 1; else l5NoRoom = L0.why; }
        bool l5Laid = false;
        // (2.71.0, Rassul 2026-12-30 17:29 CT "before the lod hod analysis i want a section that indicates ADR statistics", "ADR section mockup v4.html") the ADR section: the first part of the room between
        // Exp. / Act. and the Hod / Lod Times, its own divider, then the last 5 days. No room for both = the box without it (as 2.70.8)
        const double adPv = S->mi >= 0 ? hl::MKTS[S->mi].pv : NAN; const hadr::View AV = S->mi >= 0 ? hadr::compute(S->adrAll, hlNowCt(), hl::MKTS[S->mi].open, hl::MKTS[S->mi].close) : hadr::View();
        int adW = AV.ok ? hadr::width(AV, adPv, meas) : 0; bool adLaid = false; S->adrWhy = AV.ok ? "not drawn: no room" : "not drawn: no session known yet";
        // (2.69.1, Rassul 2026-12-19 17:18 CT "build updated hod lod box and you can put it over the entire chart length over the profiles") the box's
        // room = the whole pane width (past the last bar, over the profiles on the right), not up to the last bar (2.48.0 - 2.69.0); still flush left
        const int rBox = (int)pb.r - 4;
        if (!PL.showBox) S->hbWhy = "off (Show HOD / LOD box unchecked)";   // (2.60.0) the Level line then sits on the pane's bottom edge
        else if (rBox - (int)pb.l >= 40) {
            // (2.64.0, Rassul 12:51 "show me the hod lod box that use to be at the bottom center", 13:32 "move the stops column before the 1st column") centred on the
            // candles again (docked bottom-left 2.54.1 - 2.63.0), the Stops column at its LEFT
            if (adW > 0) {   // (2.71.0) with it the box can reach the profiles on the right: then with the tighter gaps when that makes it narrower
                HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true, adW + 1 + l5W); adLaid = HB.ok;
                if (HB.ok && HB.r - HB.l > r - (int)pb.l) { const hsb::Draw H2 = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, true, true, adW + 1 + l5W); if (H2.ok && H2.r - H2.l < HB.r - HB.l) HB = H2; }
            }
            if (!adLaid) HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true, l5W);
            l5Laid = HB.ok && l5W > 0;
            if (!HB.ok && l5W > 0) { HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true); l5NoRoom = "no room in the box"; }   // (2.69.0) the panel instead
            colLaid = HB.ok && extraW > 0;
            if (!HB.ok && extraW > 0) { HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox); S->stWhy = "not drawn: no room for the column"; }
            // (2.65.1, Rassul 2026-12-13 19:16 CT ES screenshot "move the box more to the left so there is no black space") centred, the box
            // left a thin strip at the pane's left edge: within 120 px of it, the box sat flush left (2.65.1 - 2.65.2)
            if (HB.ok) { const int gap = HB.l - (int)pb.l;
                // (2.66.0, Rassul 2026-12-16 13:01 "move the hod lod box to left justify without black space , it has a tendency to move") always flush left
                if (gap > 0) { for (hsb::Item& it : HB.items) { it.l -= gap; it.r -= gap; } HB.l -= gap; HB.r -= gap; } }
        }
        const bool withStops = colLaid && HB.r - HB.l > extraW;   // (2.64.0 review) not on the fallback box: its own text starts at its left edge
        if (HB.ok && HB.t > (int)pane.top + 24) {
            for (const hsb::Item& it : HB.items) {
                if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, 10, it.bold);
                else line(it.l, it.t, it.r, it.b, (COLOR)it.col, 1);
            }
            S->hbWhy = "drawn " + std::to_string(HB.l) + "," + std::to_string(HB.t) + "," + std::to_string(HB.r) + "," + std::to_string(HB.b) + " : " + HB.text;
            if (withStops) {
                const stp::Draw SD = stp::layout(SO, measSt, HB.l + 6 - stp::PX, HB.b, HB.b - HB.t, HB.t, HB.l + 6 - stp::PX + stW + 1, true);   // (2.64.0) at the box's LEFT: its text lines up with the box's (6 px in)
                if (SD.ok) {
                    for (const stp::Item& it : SD.items) {
                        if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                        else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, it.fs, it.bold);
                        else line(it.l, it.t, it.r, it.b, (COLOR)it.col, 1);
                    }
                    S->stOk = true; S->stBox = hl::Box{ (std::max)(SD.l, HB.l), SD.t, SD.r, SD.b };
                    S->stWhy = "drawn in the box " + std::to_string(SD.l) + "," + std::to_string(SD.t) + "," + std::to_string(SD.r) + "," + std::to_string(SD.b) + " : " + SD.text;
                } else S->stWhy = "not drawn: " + SD.why;
            } else if (!SD0.ok) S->stWhy = "not drawn: " + SD0.why;
            if (adLaid && HB.daysX >= 0) {   // (2.71.0) the ADR section, then the divider to the last 5 days
                const int xA = HB.l + HB.daysX; hadr::Look LK; LK.txt = hsb::C_TXT; LK.head = hsb::C_HEAD; LK.gold = l5::C_AMBER; LK.sep = hsb::C_SEPV; const hadr::Draw AD = hadr::layout(AV, adPv, meas, xA, HB.t, HB.b, adW, LK);
                for (const hadr::Item& it : AD.items) { if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, 10, it.bold); else line(it.l, it.t, it.r, it.b, (COLOR)it.col, 1); }
                if (l5W > 0) line(xA + adW, HB.t + 4, xA + adW, HB.b - 4, (COLOR)hsb::C_SEPV, 1);
                S->adrWhy = !AD.ok ? std::string("not drawn: the box is too low") : "in the box " + std::to_string(AD.l) + "," + std::to_string(AD.t) + "," + std::to_string(AD.r) + "," + std::to_string(AD.b) + " sessions " + std::to_string(AV.n10) + "/" + std::to_string(AV.n50) + " : " + AD.text;
            }
            if (l5Laid && HB.daysX >= 0) {   // (2.70.6, 18:32 CT "switch positions") the last 5 days between Exp. / Act. and the Hod / Lod Times, between the two dividers hsb drew; was (2.69.0) at the box's right
                const int xD = HB.l + HB.daysX + (adLaid ? adW + 1 : 0); const l5::Draw P5 = l5::layoutBox(S->sw.l5, meas9, xD, HB.t, HB.b, xD + l5W - 1);
                if (P5.ok) {
                    for (const l5::Item& it : P5.items) {
                        if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                        else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, l5::FS_BOX, it.bold);
                        else line(it.l, it.t, it.r, it.b, (COLOR)it.col, 1);
                    }
                    S->l5In = true;
                    S->l5Why = "in the box " + std::to_string(P5.l) + "," + std::to_string(P5.t) + "," + std::to_string(P5.r) + "," + std::to_string(P5.b) + " days " + std::to_string(P5.shown) + " : " + P5.text;
                } else l5NoRoom = P5.why; }
        } else { if (!HB.why.empty()) S->hbWhy = "not drawn: " + HB.why; HB.ok = false; S->adrWhy = "not drawn: no HOD / LOD box"; S->stWhy = PL.showBox ? "not drawn: no HOD / LOD box" : "off (Show HOD / LOD box unchecked; the chips stay)"; }
        S->hbBoxOk = HB.ok; S->hbBoxT = HB.t; S->hbBox = hl::Box{ HB.l, HB.t, HB.r, HB.b };
        const int anchorB = HB.ok ? HB.t : botY;   // (2.61.0) on the Cob box when there is one   // the Level line's bottom edge ON the box's top edge (no gap); no box = the pane's bottom
        const int cx = cxC;
        const hl::Seg pill = hl::gammaPill(S->view); std::string ex; unsigned exC = hl::C_SLATE;
        for (size_t q = 0; q < S->view.sessSegs.size(); q++) if (S->view.sessSegs[q].s.compare(0, 6, "Expiry") == 0) { ex = hl::hlShortExpiry(S->view.sessSegs[q].s); exC = S->view.sessSegs[q].col == hl::C_AMBER ? hl::C_AMBER : hl::C_SLATE; }
        const unsigned pf = pill.col == hl::C_GREEN ? hl::C_PILL_G : (pill.col == hl::C_RED ? hl::C_PILL_R : hl::C_PILL_N);
        const int xL = NS.left;
        // (2.39.0, mockups gamma-line-mockup.html / hodlod-new-box-mockup.html) THE GAMMA LINE at the old Now spot (just above the box), centred
        // on the box: regime pill | badge | G V C | Next, "0DTE Exp 3:00 PM" at the box's left edge; the Now line moves one row up (3 px gap)
        gml::Draw G; S->gmDrawnF = false; S->gmLevel = -1; S->gmText.clear();
        if (S->gmReady && r - l >= 40) {
            G = gml::layout(htop::gammaTag(pill.s), pill.col, pf, S->gmBadge, S->gmGvc, S->gmNext, htop::zeroDte(ex), exC, meas, cx, anchorB, l, r, xL, 10);
            if (G.ok && G.t <= (int)pane.top + 24) G = gml::Draw();   // no room under the title row: no gamma line (the pill stays on the Now row)
            if (!hl::HL_OPTIONS_LINE_DRAW) { if (G.ok) { S->gmLevel = G.level; S->gmText = G.text; } G = gml::Draw(); }   // (2.43.0) NOW LINE ONLY: laid out for the status text, never painted
        }
        const bool gmDrawn = G.ok;
        if (gmDrawn) {
            for (const gml::Item& it : G.items) {
                if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, 10, it.bold);   // (2.39.1) in its measured box
                else line(it.l, it.t, it.r, it.b, (COLOR)it.col, it.col == gml::C_SEP ? 1 : 2);
            }
            S->gmDrawnF = true; S->gmLevel = G.level; S->gmText = G.text;
        }
        const int nowB = gml::nowBottom(G, anchorB);
        std::vector<nowl::Seg> nlSegs2;   // (2.56.0, Rassul 17:14 "the next line should also mention if the level was swept already or not") a gold "stops" / grey "swept" after each stop level
        for (const nowl::Seg& g : S->nlSegs) {
            nlSegs2.push_back(g);
            if (!g.chip) continue;
            const int st = stp::status(S->stOut, g.s2); if (st < 0) continue;
            nlSegs2.back().tag = st ? "swept" : "stops"; nlSegs2.back().tagCol = stp::C_SWEPT2;   // (2.57.0, 19:09 "show it like PDL stops but put stops dimmer smaller") inside the chip, 8 pt, dim
        }
        nowl::Draw D; if (!nlSegs2.empty() && r - l >= 40) D = nowl::layout(nlSegs2, meas, HB.ok ? (HB.l + HB.r) / 2 : (S->cbbOk ? (S->cbbBox.l + S->cbbBox.r) / 2 : cx), nowB, l, r, 10);   // (2.55.0, Rassul 16:08 "update Vob Watch to Next and center it") centred on the box   // (2.50.0) the Level line flush left ON the box (its left edge = the box's)
        // (2.70.3, Rassul 2026-12-21 18:10 CT "move the nearest stop level to the center of the hod lod box") the Level line stays centred on the
        // box (nowl::layout above, inside [l, r]); the 2.64.0 shift to the box's left edge (Rassul 13:35 "align next with the left side of the box") is gone
        const int yB = nowB, yT = D.ok ? D.t : yB - 18;
        const int gLeft = (G.pill || G.exp) ? (std::min)(G.l, G.pill ? G.pillL : G.expL) : G.l;   // (2.39.1) the pill / 0DTE at the far left
        if (gmDrawn && !(yT > (int)pane.top + 24) && !stripOk) { stripBox = hl::Box{ gLeft, G.t, G.r, G.b }; stripOk = true; }
        if (yT > (int)pane.top + 24) {
            if (D.ok) {
                for (const nowl::Item& it : D.items) {
                    if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                    else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, it.fs > 0 ? it.fs : 10, it.bold);   // (2.39.1) in its measured box; (2.57.0) a chip tag at its own size
                    else line(it.l, it.t, it.r, it.b, (COLOR)it.col, it.col == nowl::C_SEP ? 1 : 2);
                }
                S->nlDrawn = true; S->nlBox = hl::Box{ D.l, D.t, D.r, D.b }; S->nlLevel = D.level; S->nlShown = D.shown;
            }
            htop::Left Lf;
            if (!gmDrawn && hl::HL_OPTIONS_LINE_DRAW) {   // (2.39.0) no gamma line (book stale / missing, no room): the pill + 0DTE stay at the left of the Now row (2.37.x); (2.43.0) not with NOW LINE ONLY
                auto meas3 = [&](const std::string& s2, int f, bool bold) { return textW(s2, f, bold); };
                Lf = htop::nowLeftTag(htop::gammaTag(pill.s), pill.col, pf, htop::zeroDte(ex), exC, meas3, xL, yT, yB, D.ok ? D.l : 1000000, r, 10);   // (2.37.1) the labelled pill
                for (const htop::It& it : Lf.items) {
                    if (it.k == 3) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                    else if (it.k == 1) text(it.l, (it.t + it.b) / 2, it.s, (COLOR)it.col, it.fs, it.bold);
                }
                S->nrKeep = Lf.keep; S->nrLvl = Lf.lvl; S->nrTag = Lf.tag;
            }
            if (!stripOk && (D.ok || Lf.keep > 0 || gmDrawn)) {   // the confirm badges keep off the rows, as they did off the read box
                stripBox = D.ok ? S->nlBox : (gmDrawn ? hl::Box{ G.l, G.t, G.r, G.b } : hl::Box{ xL, yT, Lf.r, yB });
                if (D.ok && Lf.keep > 0) stripBox.l = (std::min)(stripBox.l, xL);
                if (gmDrawn) { stripBox.l = (std::min)(stripBox.l, gLeft); stripBox.r = (std::max)(stripBox.r, G.r); stripBox.t = (std::min)(stripBox.t, G.t); stripBox.b = (std::max)(stripBox.b, G.b); }
                stripOk = true; }
        }
        if (HB.ok) {   // (2.48.0) the confirm badges keep off the HOD / LOD box too
            if (stripOk) { stripBox.l = (std::min)(stripBox.l, HB.l); stripBox.r = (std::max)(stripBox.r, HB.r); stripBox.t = (std::min)(stripBox.t, HB.t); stripBox.b = (std::max)(stripBox.b, HB.b); }
            else { stripBox = hl::Box{ HB.l, HB.t, HB.r, HB.b }; stripOk = true; }
        }
        if (S->stOk) { if (stripOk) { stripBox.r = (std::max)(stripBox.r, S->stBox.r); stripBox.t = (std::min)(stripBox.t, S->stBox.t); stripBox.b = (std::max)(stripBox.b, S->stBox.b); } else { stripBox = S->stBox; stripOk = true; } }   // (2.55.0)
    }
    {   // (2.54.0, LastFive-Vertical-mockup.html) THE LAST 5 DAYS PANEL: flush with the pane's left edge, centred vertically between the Event
        // Calendar (its status file) and the Level line / HOD-LOD box; the nightly's L5 rows (each day's HOD / LOD, time, <= 2 levels swept)
        int r5 = priceEdge(); if (r5 <= 0 || r5 > pb.r) r5 = pb.r;
        int top5 = (int)pane.top + (std::max)(24, S->calH > 0 ? S->calH : 0);
        {   // (2.64.0 review: the RS box grew 2 rows for the SR row) Price Wave's RS box (LRA_RSB_) at the top-left: the 7 days start under it
            const char* rsy = getSymbol(); const char* rcl = getChartLabel(); std::string rv; bb::Rect rc;
            const long long rms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (rsy && rcl && bb::bbGet(bb::key("LRA_RSB_", rsy, getSecondsPerBar(), rcl), rv) && !rv.empty() && bb::decBanner(rv, rms, rc)
                && rc.l < (int)pane.left + 400 && rc.t < ((int)pane.top + (int)pane.bottom) / 2 && rc.b > top5 && rc.b < (int)pane.bottom)
                top5 = rc.b + 4; }
        const int bot5 = S->nlDrawn ? S->nlBox.t : (S->hbBoxOk ? S->hbBoxT : (S->cbbOk ? S->cbbBox.t : (int)pane.bottom));
        auto meas5 = [&](const std::string& s2, bool bold) { return textW(s2, 10, bold); };
        S->l5Ok = false;
        // (2.67.0, Rassul 2026-12-16 16:26 CT "under favorite add a line for today , which will indicate the lod and hod swepp till now , which is subject
        // to change") the Today row: this session's RTH LOD / HOD so far (time, the levels swept), the 1st extreme boxed; "-" before the RTH open
        l5::Day td; const l5::Day* tdp = nullptr;
        const bool l5Panel = PL.showLast7 && !S->l5In;   // (2.69.0) in the box: no separate panel
        if (l5Panel) {
            if (S->view.has && !S->view.prior && !S->view.session.empty()) {   // this session's RTH so far
                td.date = S->view.session; td.first = S->view.side == 1 ? "LOD" : S->view.side == 2 ? "HOD" : "";
                td.hodT = S->view.hodMod; td.lodT = S->view.lodMod;
                // (review M3) every key level each extreme went through, in the stats order (the dated rows' order)
                std::vector<std::pair<std::string, double> > kp; for (const hsw::Lv& k : S->swKeys) kp.push_back(std::make_pair(k.name, k.px));
                const double op = (double)S->view.open * tick;
                td.hodLv = l5::sweptNames(kp, op, (double)S->view.hod * tick, true); td.lodLv = l5::sweptNames(kp, op, (double)S->view.lod * tick, false); }
            else { const long long nc = hlNowCt(); if (nc > 0) td.date = l5::sessDate(nc); }   // (review M1) before the RTH open (the view still shows the prior session): "-"
            tdp = &td; }
        const l5::Draw P = l5Panel ? l5::layout(S->sw.ok ? S->sw.l5 : std::vector<l5::Day>(), meas5, (int)pane.left, top5, bot5 - 2, r5, tdp) : l5::Draw();   // (2.60.0) Show last 7 (off by default)
        if (!PL.showLast7) S->l5Why = "off (Show last 7 unchecked)";
        else if (S->l5In) { /* (2.69.0) drawn in the box (l5Why set there) */ }
        else if (P.ok) {
            for (const l5::Item& it : P.items) {
                if (it.k == 0) { RCT rc; rc.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rc.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
                else if (it.k == 1) textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, 10, it.bold);
                else line(it.l, it.t, it.r, it.b, (COLOR)it.col, 1);
            }
            S->l5Ok = true; S->l5Box = hl::Box{ P.l, P.t, P.r, P.b };
            S->l5Why = (S->l5NoRoom.empty() ? std::string() : "panel (not in the box: " + S->l5NoRoom + ") ") + "drawn " + std::to_string(P.l) + "," + std::to_string(P.t) + "," + std::to_string(P.r) + "," + std::to_string(P.b) + " days " + std::to_string(P.shown) + " : " + P.text;
        } else S->l5Why = "not drawn: " + P.why;
    }
    {   // (2.56.0, LevelSwept-mockup.html) "Stops" / "Swept" chips in the centre of every stop level's line, clear of the boxes
        int rc = priceEdge(); if (rc <= 0 || rc > pb.r) rc = pb.r;
        std::vector<stp::Box> av;
        if (S->hbBoxOk) av.push_back(stp::Box{ S->hbBox.l, S->hbBox.t, S->hbBox.r, S->hbBox.b });
        if (S->stOk) av.push_back(stp::Box{ S->stBox.l, S->stBox.t, S->stBox.r, S->stBox.b });
        if (S->nlDrawn) av.push_back(stp::Box{ S->nlBox.l, S->nlBox.t, S->nlBox.r, S->nlBox.b });
        if (S->l5Ok) av.push_back(stp::Box{ S->l5Box.l, S->l5Box.t, S->l5Box.r, S->l5Box.b });
        if (S->cbbOk) av.push_back(stp::Box{ S->cbbBox.l, S->cbbBox.t, S->cbbBox.r, S->cbbBox.b });   // (2.61.0) the Cob box
        {   // (2.62.0, Rassul 2026-12-05 21:59-22:09 CT: a "Swept" chip sat on lsSweepCobZig's Signal row, "yes") the RS box and the Stop Run box
            // (LRA_RSB_ / LRA_SRB_ on the banner board) are boxes the chips keep off
            const char* csy = getSymbol(); const char* ccl = getChartLabel();
            const long long cms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (csy && ccl) for (const char* pre : { "LRA_RSB_", "LRA_SRB_", "LRA_ECR_", "LRA_OWC_" }) {   // (2.70.4) + the Event Calendar, now right of the RS box; (2.70.5) + the Options Profile's writing column
                 std::string cv; bb::Rect rr;
                if (bb::bbGet(bb::key(pre, csy, getSecondsPerBar(), ccl), cv) && !cv.empty() && bb::decBanner(cv, cms, rr)) av.push_back(stp::Box{ rr.l - 2, rr.t - 2, rr.r + 2, rr.b + 2 }); }
            // (2.68.0, Rassul 2026-12-17 15:13 CT 6E screenshot "make sure it is visible because other badges are being displayed on it": the LOD pill
            // sat on Price Wave's SR PHL badge) Price Wave's SR badges (LRA_SRX_, SrBoard.h) are boxes the chips and the HOD / LOD pills keep off
            if (csy && ccl) { std::string sv; if (bb::bbGet(bb::key(srb::PREFIX, csy, getSecondsPerBar(), ccl), sv) && !sv.empty())
                for (const srb::Rect& r : srb::dec(sv, cms)) av.push_back(stp::Box{ r.l - 2, r.t - 2, r.r + 2, r.b + 2 }); } }
        auto measC = [&](const std::string& s2, bool bold) { return textW(s2, 10, bold); };
        auto yP = [&](double px) { return (int)getVerticalDrawPosition((float)px); };
        std::string ct;
        const std::vector<stp::Item> CH = stp::chips(S->stOut, yP, measC, (int)pane.left, rc, (int)pane.top + (std::max)(24, S->calH > 0 ? S->calH : 0), (int)pane.bottom, av, &ct, S->stNowT);
        for (const stp::Item& it : CH) {
            if (it.k == 0) { RCT rr; rr.set((short)it.l, (short)it.t, (short)it.r, (short)it.b); rr.draw(1, (COLOR)it.col, (COLOR)it.fill, DRAW_OPAQUE, PAT_SOLID); }
            else textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, it.fs, false);
        }
        S->chWhy = !S->stOut.ok ? "not drawn: " + S->stWhy : CH.empty() ? std::string("none on screen") : std::to_string((int)std::count_if(CH.begin(), CH.end(), [](const stp::Item& q) { return q.k == 0; })) + " chips : " + ct;
        {   // (2.65.0, Rassul 2026-12-13 16:34 CT "can you make sue the hod and lod badges are placed on prior days so i can check them ... if i want
            // to check the 7 days hod lod i can do that and see the hod lod badges", 18:29 "go"; prior-day-badges-mockup.html) a filled "HOD" (red, above
            // the high) / "LOD" (green, below the low) pill on the RTH extreme candle of each of the last 7 sessions - the same pill as the 2.21.0 confirm
            // badge, no line, no dot; with the 7-day panel (Show last 7). It keeps off the boxes, the Level line, the 7-day panel, the chips and the
            // RS / Stop Run / Cob boxes; no clear spot = left out (counted). Only candles on screen.
            S->pdDrawn = 0; S->pdNoPill = 0; S->pdOff = 0;
            if (PL.showLast7 && !S->pdDraw.empty()) {
                std::vector<hcf::Px> ob;
                for (const stp::Box& b : av) ob.push_back(hcf::Px{ b.l, b.t, b.r, b.b });
                for (const stp::Item& it : CH) if (it.k == 0) ob.push_back(hcf::Px{ it.l - 1, it.t - 1, it.r + 1, it.b + 1 });
                auto addB = [&](const hl::Box& b) { if (b.r > b.l && b.b > b.t) ob.push_back(hcf::Px{ b.l - 2, b.t - 2, b.r + 2, b.b + 2 }); };
                for (const hl::Box& b : avoid) addB(b);
                for (const hl::Box& b : L.blocks) addB(b);   // the older layout's pieces, as the 2.21.0 confirm badge
                if (L.tableOk) addB(L.table);
                if (L.gexOk) addB(L.gexRow);
                if (L.qOk) addB(L.qBox);
                if (L.preOk) addB(L.preRow);
                if (L.dayOk) addB(L.dayBox);
                for (const hl::Box& b : L.noteRows) addB(b);
                for (const hl::Item& it : L.items) if (it.elem == hl::E_PROJ || it.elem == hl::E_MARK) addB(hl::Box{ (std::min)(it.l, it.r), (std::min)(it.t, it.b), (std::max)(it.l, it.r), (std::max)(it.t, it.b) });
                if (stripOk) addB(stripBox);
                const int fs = 9, pw = textW("HOD", fs, true) + 8, ph = 14;
                const int rEdge = pe > 0 && pe < pb.r ? pe : pb.r;
                const hcf::Px pz{ pb.l, (int)pane.top + 20, rEdge, pb.b };
                const long nb = getBarCount();
                for (const HLState::PdDraw& d : S->pdDraw) {
                    if (d.idx < 0 || d.idx >= nb || (long long)getSecondsPerBar() != (long long)S->per) { S->pdOff++; continue; }   // (review) the bars it was worked out on
                    PNT a; if (a.set(d.idx, (float)d.px, kBarCenter) != RTX_OK) { S->pdOff++; continue; }
                    const int xe = (int)a.h, y = (int)a.v;
                    if (xe < pz.l || xe > pz.r || y < pz.t || y > pz.b) { S->pdOff++; continue; }   // off screen
                    hcf::Px p;
                    if (hcf::pill(xe, xe, y, d.hod, pw, ph, pz, ob, p)) {
                        const COLOR col = (COLOR)(d.hod ? hl::C_RED : hl::C_GREEN);
                        RCT bx; bx.set((short)p.l, (short)p.t, (short)p.r, (short)p.b); bx.draw(0, col, col, DRAW_OPAQUE, PAT_SOLID);
                        text(p.l + 4, (p.t + p.b) / 2, d.hod ? "HOD" : "LOD", (COLOR)0x00FFFFFF, fs, true);
                        ob.push_back(p); S->pdDrawn++;
                    } else S->pdNoPill++;
                }
            }
        }
    }
    S->placeLine += "CHIPS," + std::string(stp::VERSION) + "," + S->chWhy + "\n";
    S->placeLine += S->pdWhy + (PL.showLast7 ? ",pills " + std::to_string(S->pdDrawn) + ",no clear spot " + std::to_string(S->pdNoPill) + ",off screen " + std::to_string(S->pdOff) : std::string(",off (Show last 7 unchecked)")) + "\n";   // (2.65.0)
    S->placeLine += "COB_BOX," + S->cbbWhy + "\n";   // (2.61.0)
    S->placeLine += "STOPS," + std::string(stp::VERSION) + "," + S->stWhy + "\n";
    S->placeLine += "LAST5," + std::string(l5::VERSION) + "," + S->calWhy + "," + S->l5Why + "\n";
    S->placeLine += "ADR," + std::string(hadr::VERSION) + "," + S->adrFile + ",writes " + std::to_string(S->adrWrites) + ",fails " + std::to_string(S->adrFails) + "," + S->adrWhy + "\n";   // (2.71.0)
    S->placeLine += "HODLOD_BOX,2.57.3," + S->hbWhy + "\n";
    S->placeLine += std::string("DISPLAY,") + hl::HL_VERSION + ",level line + HOD / LOD box (2.48.0)"
                  + (hl::HL_BOX_DRAW ? std::string(",box drawn") : boxLaid ? ",box NOT drawn - laid out at " + std::to_string(boxAt.l) + " " + std::to_string(boxAt.t) + " " + std::to_string(boxAt.r) + " " + std::to_string(boxAt.b) : std::string(",box NOT drawn - no spot"))
                  + (hl::HL_OPTIONS_LINE_DRAW ? ",options line drawn" : ",options line NOT drawn (decided + recorded)") + ",now line " + (S->nlDrawn ? "drawn" : "not drawn")
                  + ",spot form " + std::to_string(nsForm) + " (0 above the drawn box / 1 on the hidden box's bottom edge / 2 pane bottom centre),spoken alerts + records unchanged\n";
    S->placeLine += "NOW_LEVELS," + std::string(nowl::VERSION) + "," + (S->nlDrawn ? "box " + std::to_string(S->nlBox.l) + "," + std::to_string(S->nlBox.t) + "," + std::to_string(S->nlBox.r) + "," + std::to_string(S->nlBox.b)
                    + (S->nlLevel == 1 ? ",Last Bk dropped" : S->nlLevel == 3 ? ",liquidity phrase dropped" : "") + ",pieces " + std::to_string(S->nlShown) + "/" + std::to_string((int)S->nlSegs.size()) : std::string("not drawn")) + ",runs " + std::to_string(S->nlRuns)
                  + ",4h " + std::to_string((int)S->nlHtf.size()) + " (" + S->nlHtfWhy + ")" + ",liq " + S->nlLiqWhy + " rows " + std::to_string(S->nlLiqRows) + " phrase " + (S->nlLiqPhrase ? "1" : "0") + ",marks " + std::to_string(S->nlMarks) + ",bars " + std::to_string((int)S->nlBars.size()) + "," + S->nlWhy + ",line " + nowl::plain(S->nlSegs) + "\n";
    S->placeLine += "GAMMA_LINE," + std::string(gml::VERSION) + "," + (S->gmDrawnF ? "drawn level " + std::to_string(S->gmLevel) + (S->gmLevel >= 1 ? " (narrow: 0DTE" + std::string(S->gmLevel >= 2 ? ", setups" : "") + (S->gmLevel >= 3 ? ", Next" : "") + (S->gmLevel >= 4 ? ", G V C" : "") + (S->gmLevel >= 5 ? ", regime word" : "") + (S->gmLevel >= 6 ? ", pill" : "") + " dropped)" : "") : std::string(!hl::HL_OPTIONS_LINE_DRAW ? (S->gmReady ? "not drawn (2.43.0 now line only; decided + recorded)" : "not drawn (2.43.0 now line only)") : S->gmReady ? "not drawn (no room)" : "not drawn"))
                  + "," + S->gmWhy + ",book " + S->gmBookWhy + ",strikes " + std::to_string((int)S->gmBook.s.size()) + ",V/C hook " + S->gmFlowWhy
                  + ",record " + (S->gmRecFile.empty() ? std::string("-") : S->gmRecFile) + " +" + std::to_string(S->gmRecN) + (S->gmAppendFails ? " append fails " + std::to_string(S->gmAppendFails) : "") + ",line " + S->gmText + "\n";
    S->placeLine += "NOW_ROW," + std::string(htop::VERSION) + ",left " + (S->gmDrawnF ? std::string("pill + 0DTE at the far left of the gamma row (2.39.1)") : std::string()) + (S->gmDrawnF ? std::string() : S->nrKeep == 2 ? "gamma tag + 0DTE expiry" : S->nrKeep == 1 ? (S->nrLvl <= 0 ? "gamma tag (expiry dropped: no room)" : S->nrLvl == 1 ? "gamma tag short (expiry + setups dropped: no room)" : "gamma word only (expiry + label dropped: no room)") : S->nrKeep == 0 ? "none (would touch the Now line)" : "not drawn")
                  + ",tag " + (S->nrTag.empty() ? std::string("-") : S->nrTag) + "\n";   // (2.37.1)
    S->placeLine += "SIGNAL_LINE," + std::string(htop::VERSION) + "," + (L.tableOk ? "font " + std::to_string(L.sigFs) + " pt" + (L.sigTight ? " tight" : "") + ",shown " + std::to_string(L.sigShown) + ",dropped " + std::to_string(L.sigDropped) : std::string("no table")) + ",sw " + std::to_string(S->view.swChips.size()) + ",cob " + std::to_string(S->view.cobChips.size()) + " (2.42.2: SW row over COB row, the whole session, newest first)\n";
    if (S->rbox.ok && !HL_READBOX_DRAW) S->placeLine += "READBOX," + std::string(rbx::VERSION) + ",not drawn (2.34.0: removed from the price pane; still built)," + S->rbWhy + "\n";
    else if (S->rbox.ok) {   // (2.22.0) the READ BOX left column; (2.22.1) at the pane top, as wide as its text, clear of the left-edge labels
        const int fs = 10;
        int l = pb.l + HL_RB_LEFT, r = priceEdge(); if (r <= 0 || r > pb.r) r = pb.r; r -= 6;   // (2.22.2, Rassul ES 10:22 "move the read at the top to the left more") 4 px in; the opaque box covers a left-edge label (NQ "86%") under it
        const int t = (int)pane.top + 2;   // Rassul "move the read up to cover the black space": the very top of the price pane, under the legend strip
        int tw = 0; for (int k = 0; k < S->rbox.n && k < 5; k++) tw = (std::max)(tw, textW(S->rbox.l[k].text, fs, false));
        const rbx::Layout RL0 = rbx::layout(l, t, r, (int)pane.bottom, tw, fs, S->rbox.n);
        if (L.tableOk && RL0.ok && L.table.t < RL0.box.b && L.table.b > RL0.box.t && L.table.l < RL0.box.r && L.table.r > l) l = (std::max)(l, L.table.r + 6);   // a table at the top keeps its spot
        rbx::Layout RL = rbx::layout(l, t, r, (int)pane.bottom, tw, fs, S->rbox.n);
        if (RL.ok) {   // (2.31.0, Rassul 2026-11-17 07:03 CT "move flow read to the bottom center above the hod lod box") centred on the HOD / LOD table, just above it
            // (above its Gex strip when that is drawn); no table = the bottom centre of the pane. Without room it stays at the top left as before.
            const int bw2 = RL.box.r - RL.box.l, bh2 = RL.box.b - RL.box.t;
            const int anchorT = L.tableOk ? (L.gexOk ? (std::min)(L.table.t, L.gexRow.t) : L.table.t) : (int)pane.bottom - 22;
            const int cx2 = L.tableOk ? (L.table.l + L.table.r) / 2 : (l + r) / 2;
            int nl2 = cx2 - bw2 / 2; if (nl2 + bw2 > r) nl2 = r - bw2; if (nl2 < l) nl2 = l;
            const int nt2 = anchorT - 4 - bh2;
            if (nt2 > (int)pane.top + 24) { const int dx2 = nl2 - RL.box.l, dy2 = nt2 - RL.box.t; RL.box.l += dx2; RL.box.r += dx2; RL.box.t += dy2; RL.box.b += dy2;
                for (int k = 0; k < 5; k++) { RL.line[k].l += dx2; RL.line[k].r += dx2; RL.line[k].t += dy2; RL.line[k].b += dy2; } }
        }
        if (RL.ok) {
            RCT bg; bg.set((short)RL.box.l, (short)RL.box.t, (short)RL.box.r, (short)RL.box.b); bg.draw(1, (COLOR)0x003A3F47, (COLOR)0x0015181D, DRAW_OPAQUE, PAT_SOLID);
            stripBox = hl::Box{ RL.box.l, RL.box.t, RL.box.r, RL.box.b }; stripOk = true;
            auto meas = [&](const std::string& s) { return textW(s, RL.fs, false); };
            static const unsigned COLS[5] = { hl::C_SLATE, hl::C_GREEN, hl::C_RED, 0x009CA3AF, hl::C_BLUE };
            for (int k = 0; k < S->rbox.n && k < 5; k++) { const rbx::Line& ln = S->rbox.l[k]; const unsigned c = COLS[ln.col >= 0 && ln.col <= 4 ? ln.col : 0];
                text(RL.line[k].l, (RL.line[k].t + RL.line[k].b) / 2, rbx::fit(ln.text, RL.line[k].r - RL.line[k].l, meas), (COLOR)c, RL.fs, false); }
            S->placeLine += "READBOX," + std::string(rbx::VERSION) + ",box " + std::to_string(RL.box.l) + "," + std::to_string(RL.box.t) + "," + std::to_string(RL.box.r) + "," + std::to_string(RL.box.b)
                          + ",text " + std::to_string(tw) + "," + S->rbWhy + "\n";
            for (int k = 0; k < S->rbox.n && k < 5; k++) S->placeLine += "READBOX_L" + std::to_string(k + 1) + "," + std::to_string(S->rbox.l[k].col) + "," + S->rbox.l[k].text + "\n";
        } else S->placeLine += "READBOX," + std::string(rbx::VERSION) + ",no room," + S->rbWhy + "\n";
    } else S->placeLine += "READBOX," + std::string(rbx::VERSION) + ",not built," + S->rbWhy + "\n";
    S->placeLine += "CHARTREAD," + std::string(crd::VERSION) + ",not drawn (2.22.0: the read box replaces it; still logged)," + S->creadWhy + ",logs " + std::to_string(S->creadLogs) + ",fails " + std::to_string(S->creadLogFails) + "\n";
    {   // (2.21.0) the HOD / LOD CONFIRM badges: a thin line from the extreme candle to the bar that confirmed it, a small dot there, and a
        // filled "HOD" (red, above the high) / "LOD" (green, below the low) pill on the extreme candle - no border, no other text, no hover.
        // The pill keeps off the table, the read strip, the target badge / 1st-extreme marker, every text block and other indicators' boxes;
        // no clear spot = the line and dot only (counted in the status line). Only bars on screen are drawn.
        std::vector<hcf::Px> ob;
        auto addB = [&](const hl::Box& b) { if (b.r > b.l && b.b > b.t) ob.push_back(hcf::Px{ b.l - 2, b.t - 2, b.r + 2, b.b + 2 }); };
        for (const hl::Box& b : L.blocks) addB(b);
        if (L.tableOk) addB(L.table);
        if (L.gexOk) addB(L.gexRow);
        if (L.qOk) addB(L.qBox);
        if (L.preOk) addB(L.preRow);
        if (L.dayOk) addB(L.dayBox);
        for (const hl::Box& b : L.noteRows) addB(b);
        for (const hl::Item& it : L.items) if (it.elem == hl::E_PROJ || it.elem == hl::E_MARK) addB(hl::Box{ (std::min)(it.l, it.r), (std::min)(it.t, it.b), (std::max)(it.l, it.r), (std::max)(it.t, it.b) });
        if (stripOk) addB(stripBox);
        for (const hl::Box& b : avoid) addB(b);
        const int fs = 9, pw = textW("HOD", fs, true) + 8, ph = 14;
        const int rEdge = pe > 0 && pe < pb.r ? pe : pb.r;
        const hcf::Px pz{ pb.l, (int)pane.top + 20, rEdge, pb.b };
        S->cfDrawn = 0; S->cfNoPill = 0;
        const long nb = getBarCount();
        for (const HLState::CfDraw& d : S->cfDraw) {
            if (!hl::HL_CONFIRM_BADGE) break;   // (2.63.0, Rassul 2026-12-08 10:32 CT "get rid of the HOD and LOD badges") not drawn; the record still kept
            if (d.ext < 0 || d.conf >= nb) continue;
            PNT a, c; if (a.set(d.ext, (float)d.px, kBarCenter) != RTX_OK || c.set(d.conf, (float)d.px, kBarCenter) != RTX_OK) continue;
            const int xe = (int)a.h, xc = (int)c.h, y = (int)a.v;
            if (xc < pz.l || xe > pz.r || y < pz.t || y > pz.b) continue;   // off screen
            const COLOR col = (COLOR)(d.hod ? hl::C_RED : hl::C_GREEN);
            line((std::max)(xe, pz.l), y, (std::min)(xc, pz.r), y, col, 1);
            if (xc >= pz.l && xc <= pz.r) { RCT dot; dot.set((short)(xc - 2), (short)(y - 2), (short)(xc + 2), (short)(y + 2)); dot.draw(0, col, col, DRAW_OPAQUE, PAT_SOLID); }
            hcf::Px p;
            if (xe >= pz.l && hcf::pill(xe, xc, y, d.hod, pw, ph, pz, ob, p)) {
                RCT bx; bx.set((short)p.l, (short)p.t, (short)p.r, (short)p.b); bx.draw(0, col, col, DRAW_OPAQUE, PAT_SOLID);
                text(p.l + 4, (p.t + p.b) / 2, d.hod ? "HOD" : "LOD", (COLOR)0x00FFFFFF, fs, true);
                ob.push_back(p); S->cfDrawn++;
            } else S->cfNoPill++;
        }
        S->placeLine += S->cfWhy + ",draw " + std::to_string(S->cfDraw.size()) + " (record " + std::to_string(S->cfFromRec) + "),pills " + std::to_string(S->cfDrawn) + ",no clear spot " + std::to_string(S->cfNoPill) + "\n";
    }
    {   // (2.4.1) the table's rectangle for the docked Big Lot box (BoxDock.h): table + Q header + GEX row, as drawn; none = cleared
        const char* sy = getSymbol(); const char* cl = getChartLabel();
        const std::string sym = sy ? sy : "", chart = cl ? cl : ""; const long spb = getSecondsPerBar();
        if (S->hlbPosted && (sym != S->hlbSym || spb != S->hlbSpb || chart != S->hlbChart)) { bdk::clearHodLod(S->hlbSym, S->hlbSpb, S->hlbChart); bdk::clearHodLodTable(S->hlbSym, S->hlbSpb, S->hlbChart); S->hlbPosted = false; }
        if (L.tableOk && L.table.r > L.table.l && L.table.b > L.table.t && !sym.empty()) {
            bdk::Box u = bdk::mk(L.table.l, L.table.t, L.table.r, L.table.b);
            auto add = [&](const hl::Box& b) { if (b.r > b.l && b.b > b.t) { u.l = (std::min)(u.l, b.l); u.t = (std::min)(u.t, b.t); u.r = (std::max)(u.r, b.r); u.b = (std::max)(u.b, b.b); } };
            if (S->lastQOk) add(L.qBox);
            if (S->lastGexOk) add(L.gexRow);
            const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            bdk::publishHodLod(sym, spb, chart, ms, u);
            bdk::publishHodLodTable(sym, spb, chart, ms, bdk::mk(L.table.l, L.table.t, L.table.r, L.table.b));   // (2.4.4) the table alone: the Big Lot box takes its height
            S->hlbSym = sym; S->hlbSpb = spb; S->hlbChart = chart; S->hlbPosted = true;
            S->placeLine += "HLB_BOX," + std::to_string(u.l) + "," + std::to_string(u.t) + "," + std::to_string(u.r) + "," + std::to_string(u.b) + " (published for the Big Lot box)\n";
        } else if (S->hlbPosted) { bdk::clearHodLod(S->hlbSym, S->hlbSpb, S->hlbChart); bdk::clearHodLodTable(S->hlbSym, S->hlbSpb, S->hlbChart); S->hlbPosted = false; S->placeLine += "HLB_BOX,none\n"; }
    }
    writeStatus(*S, &L);
    writeFxStatus(*S);
    return RTX_OK;
}

// (2.4.0) MARKET STATE: SRC "HODLOD" + "TREND" for the last CLOSED bar. The facts are decided once for that bar; the slow state (regime,
// Q, band, age) may change them within the bar (MARKET-STATE-SPEC: "and when a slow state changes"). The same facts are re-posted every
// 10 s (MarketState.h ignores entries older than 60 s, so a 3-min bar must be refreshed to stay visible); cleared in clearState().
void HodLod::postMst(HLState& S)
{
    if (S.mi < 0 || S.lastClosedAbs <= 0) return;
    const char* sy = getSymbol(); const char* cl = getChartLabel();
    const std::string sym = sy ? sy : "", chart = cl ? cl : ""; const long spb = getSecondsPerBar();
    if (sym.empty()) return;
    if (S.mstPosted && (sym != S.mstSym || spb != S.mstSpb || chart != S.mstChart)) { mst::clear("HODLOD", S.mstSym, S.mstSpb, S.mstChart); mst::clear("TREND", S.mstSym, S.mstSpb, S.mstChart); S.selfHL.clear(S.mstSym, S.mstSpb, S.mstChart); S.selfTR.clear(S.mstSym, S.mstSpb, S.mstChart); S.aw.clear(S.mstSym, S.mstSpb, S.mstChart); S.mstPosted = false; }
    hl::MstIn in; in.tick = S.tick; in.dec = hl::MKTS[S.mi].dec; in.regime = S.regSign;
    in.dataAgeMin = (S.hvl.ok && S.regV.known) ? S.regV.ageSec / 60 : -1;
    in.qOk = S.qf.ok && S.qJudged && !S.qV.stale(); in.qm = S.qf.m; in.qo = S.qf.o; in.qv = S.qf.v;
    in.bandOk = S.gex.ok && S.gex.band && hlg::showable(S.gex) && S.view.gexStale.empty(); in.bandHi = S.gex.bandTop; in.bandLo = S.gex.bandBot;
    std::map<std::string, std::string> kv = hl::mstHodLod(S.view, in);
    std::string sig; for (const auto& p : kv) if (p.first != "data_age_min") sig += p.first + "=" + p.second + ";";
    const long long now = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const bool newBar = S.lastClosedAbs != S.mstBar, changed = sig != S.mstSig;
    if (newBar || changed) { S.mstKv = kv; S.mstTrendKv = hl::mstTrend(S.view); S.mstBar = S.lastClosedAbs; S.mstSig = sig; }
    if (S.mstPosted && S.mstBar > 0 && lsperf::smartAllowed(LSPERF_PLUGIN, sym)) { S.aw.src = "HODLOD"; S.aw.tick(sym, spb, chart, hl::MKTS[S.mi].code, now, S.mstBar, awh::factsRead("hod / lod")); }   // (2.8.0) L3, links OFF
    if (!(newBar || changed || !S.mstPosted || S.mstMs < 0 || now - S.mstMs >= 10000 || now < S.mstMs)) return;
    mst::publish("HODLOD", sym, spb, chart, now, S.mstBar, S.mstKv);
    mst::publish("TREND", sym, spb, chart, now, S.mstBar, S.mstTrendKv);
    if (lsperf::smartAllowed(LSPERF_PLUGIN, sym)) {   // (2.9.0) PerfGuard: self-awareness only while this indicator is within budget
    if (S.selfBar.t == S.mstBar && S.mstBar > 0) {   // (2.9.0) SELF-AWARENESS (SelfAware.h, SELF-AWARE.md), display unchanged (SWITCH OFF per market)
        // HL: the box's first extreme of the day - HOD first = down from here, LOD first = up; once per new call. Value = range used.
        // TREND: the trend engine turning up / down (a new sign of the trend level). Value = the trend level. HIT = 1 ATR its way first.
        const std::string mk = hl::MKTS[S.mi].code;
        static const sa::Spec HL = [] { sa::Spec x; x.valueKey = "range_used"; x.sideKey = "first_extreme"; x.onChange = true;
            x.why = { "first_extreme", "hod", "lod", "proj_hi", "proj_lo", "range_used", "regime", "trend_word" }; return x; }();
        S.selfHL.ind = "HL"; sa::fromFacts(S.selfHL, HL, sym, spb, chart, mk, now, S.selfBar, S.mstKv);
        std::map<std::string, std::string> tk = S.mstTrendKv; const double lv = sa::factNum(tk, "trend");
        tk["dir"] = !(lv == lv) ? "?" : lv > 0 ? "up" : lv < 0 ? "down" : "none";
        static const sa::Spec TR = [] { sa::Spec x; x.valueKey = "trend"; x.sideKey = "dir"; x.onChange = true; x.rearm = true;
            x.why = { "trend", "trend_word" }; return x; }();
        S.selfTR.ind = "TREND"; sa::fromFacts(S.selfTR, TR, sym, spb, chart, mk, now, S.selfBar, tk);
    }
    }
    S.mstSym = sym; S.mstSpb = spb; S.mstChart = chart; S.mstPosted = true; S.mstMs = now;
}

// (2.1.0) over the GEX row (or its open detail, 6 px dead band so the edge never flickers): the detail shows. Never swallows the event.
int HodLod::mouse(RTX_EVENT* e)
{
    if (!e) return RTX_FAIL;
    HLState* S = state(false); if (!S) return RTX_FAIL;
    if (HL_PRE_HOVER && (e->type == E_MOUSE_MOVE || e->type == E_MOUSE_HOVER)) {   // (2.6.0) the Pre row (or its open detail): the one hover
        const int mh = e->v.mouse.h, mv = e->v.mouse.v, g = S->inPre ? 6 : 0;
        auto inB = [&](const hl::Box& b) { return mh >= b.l - g && mh <= b.r + g && mv >= b.t - g && mv <= b.b + g; };
        int which = -1; for (size_t q = 0; q < S->lastTargets.size() && which < 0; ++q) if (inB(S->lastTargets[q].second)) which = S->lastTargets[q].first;   // (2.7.0) Pre / day / notes
        const bool ip = S->lastPreOk && (which >= 0 || (S->inPre && S->lastPreHoverOk && inB(S->lastPreHover)));
        if (ip) hlCursor(S->preCurX, S->preCurY);
        if (which >= 0 && which != S->hovWhich) { S->hovWhich = which; if (S->inPre) invalidateChart(false); }
        if (ip != S->inPre) { S->inPre = ip; if (ip) ++S->preHovers; invalidateChart(false); }
    }
    if (!HL_HOVERS) return RTX_FAIL;                                         // (2.4.6) no hovers: the mouse is never used
    if (e->type != E_MOUSE_MOVE && e->type != E_MOUSE_HOVER) return RTX_FAIL;
    const int mh = e->v.mouse.h, mv = e->v.mouse.v, g = S->inGex ? 6 : 0;
    auto inB = [&](const hl::Box& b) { return mh >= b.l - g && mh <= b.r + g && mv >= b.t - g && mv <= b.b + g; };
    const bool in = S->lastGexOk && (inB(S->lastGexRow) || (S->inGex && S->lastHoverOk && inB(S->lastGexHover)));
    if (in) hlCursor(S->gexCurX, S->gexCurY);
    if (in != S->inGex) { S->inGex = in; if (in) ++S->gexHovers; invalidateChart(false); }
    {   // (2.3.0) the Q-Scores (or their open detail)
        const int gq = S->inQ ? 6 : 0;
        auto inQB = [&](const hl::Box& b) { return mh >= b.l - gq && mh <= b.r + gq && mv >= b.t - gq && mv <= b.b + gq; };
        const bool iq = !in && S->lastQOk && (inQB(S->lastQBox) || (S->inQ && S->lastQHoverOk && inQB(S->lastQHover)));
        if (iq) hlCursor(S->qCurX, S->qCurY);
        if (iq != S->inQ) { S->inQ = iq; if (iq) ++S->qHovers; invalidateChart(false); }
    }
    return RTX_FAIL;
}

extern "C" cppExtension *CreateExtension(void)
{
    HodLod *p = new HodLod();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | FRONT_DRAWING | OVERLAY | INSTRUMENT_SCALE | ((HL_HOVERS || HL_PRE_HOVER) ? TRACK_MOUSE : 0));   // (2.6.0) TRACK_MOUSE for the Pre row's hover only   // (2.4.6) no TRACK_MOUSE while the hovers are off   // (2.1.0) TRACK_MOUSE: the GEX row's hover
    p->setDescription("LRA HOD / LOD: one compact table - Regime, the RTH hours and the options expiry; Expected (1st / 2nd time and their odds) and Actual (the extreme with its IN odds), a thin grey separator between the 1st and 2nd columns; the version small at the right of the top line (2.12.0: no Q-Scores, no 1ST / 2ND row, no Est row, no expiry footer). GEX: the strikes where a reaction can occur (top 3 abs GEX within 1 expected move or growing, from LRA-GexNodes-<MKT>.csv) - mouse over the row for the detail. A projection line from the 1st extreme to the target with its label on the arrowhead. The 1st Extreme model runs in the background (its call box on the candle). Use Settings > Position to place it. Reg / trend top right; Gex S/R = the 3 biggest abs-GEX strikes from the RTH open up to 1.38x the 1D Max (red) and down to 1.38x the 1D Min (green). 2.4.0: Reg = price vs the MenthorQ HVL the Dealer Profile draws; stale data reads STALE (Reg / Q / Gex row), never as live. 2.6.0: the Pre row - the pre-open MBO book (bids vs offers near price in the last N minutes before the open, the share that stayed, the opening imbalance) and an untested lean for the day's first extreme, shown from 30 min before the open to 60 min after; mouse over it for the detail.");
    p->setVersion("2.71.0");   // = hl::HL_VERSION = hlset::PLUGIN_VERSION (gex-build reads this literal; t_hl240 checks they match)
    return p;
}
