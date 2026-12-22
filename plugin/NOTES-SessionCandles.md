# lsSessionCandles 1.0.0 - Session Candles (2026-12-16)

## Requests (Rassul, Wed 2026-12-16, CT)
- 17:09-17:26 "is there such a thing as a session chart, which draws different candles by session , for example , london session , asia session , overnight session, day session etc.", "can something like this type of chart be created in irt ?", "show me a mockup".
- 18:13 "get rid of the grid on the session chart"; 18:14 "add label in candle like A for Asia and L for London session".
- 18:17 "we will use a different approach like AH>LH or LL< AL , plaicing this text above and below candles indcating a penetration of a prior session".
- 18:23 "if there are 2 highs or lows put on a second line"; 18:24 "on the second line you dont hav eto repeat , just put the second level below the first level that was swept".
- 18:25 "if a high or low hasn't been taken yet , put Stops".
- 18:29 "PLL , becasue we dont track that" (prior day = PDH / PDL only); 18:31 "why did you mention PDL ? wasn't it already taken ?" (a level an earlier session took is not named again).
- 18:37 "create a read that is simple first by indicating which levels still have stops upto the prior day"; 18:38 "how put this on the center top of the chart"; 18:57 "keep the read simple to only indicate the level(s) to look for , for a cob".
- 18:53 "i'll go with your recommendation" (no ON candle by default); 18:56 "remove the onh onl letters", "put the date under the Day".
- 20:15 "go", 20:24 "i already said go"; 20:52 "i had asked for a read to be on the session chart right ?" (the read at the top centre of the session pane).

## What it draws (its own pane under a 3-minute chart; mockup session-candles v16)
- One candle per session, the last 5 trading days in a row from the left:
  - Asia: candles ending after 5:00 PM and up to 2:00 AM.
  - London: after 2:00 AM up to the RTH open.
  - Day: the RTH (ES / NQ 8:30 - 3:00, CL / NG 8:00 - 1:30, GC 7:20 - 12:30, HG 7:10 - 12:30, 6E 7:20 - 2:00). The hour after the close is in no session.
- The letter inside the body (A / L / D, white), beside a thin body in the candle's colour; the name under each candle, the date under the Day.
- Above a candle: the earlier sessions whose HIGH it went a tick past ("DH>LH", a second one on the line under it, without the prefix). Below: the LOWS ("DL<LL"). Green above, red below.
  - Looks back one full day (3 sessions); from the prior day only its Day session (PDH / PDL); a level an earlier session between them already took is not named again.
- "Stops" (amber) over / under a high / low no later session has taken yet.
- The Cob levels read at the top centre: "Cob levels · ES · 4:00 PM", "Above  DH 7,058.50", "Below  DL 6,948.75" - the nearest level that still has its stops above and below price (the prior day's PDH / PDL and today's finished sessions' highs / lows). The candles sit under it.
- No grid, no lines, no settings. Not built: the Overnight / Day view of the mockup (a button there; IRT has no buttons and settings dialogs do not work - say if you want it as a second indicator).

## Files
- SessionCandlesLogic.h (logic + layout, SDK-free), SessionCandles.cpp (host), tests_sessioncandles/ (t_ssn_logic.cpp, t_ssn_host.cpp on the mock SDK, fixture es3m_tail.txt).
- Status: lsFlexLevels\SessionCandles.status-<MKT>-<spb>.txt (sessions with their labels, the read, the levels and when each was taken).

## Tests
- t_ssn_logic (20): session windows per market, the after-close hour, the trading day, a broken candle, penetrations (AL<PDL, LH>AH, DL<LL + AL, DH>LH), Stops, the read, a half tick is not through, the layout inside the pane.
- t_ssn_host (18): ES 3-minute Dec 10 - 16 on the mock SDK - 15 sessions, his Wed 12/16 labels, the dates, the read at the top centre with nothing under it, no text over another, everything in the pane, scale(), the status file, a 3-hour chart = a note only, no growth over repeated calcs.
- MinGW against the real irtsdk.h: 0 warnings.

## Not verified (needs his IRT)
- How IRT labels the pane's own price axis from scale() (the candles and the left labels use the same range).

## Independent review (review_2200/FINDINGS.md), fixed before delivery
- M2: the candles after the RTH close (no session) take a level too: a high / low they traded through loses its "Stops" and is not named again by the next session - the labels and the read now agree.
- L1: the oldest session in the data (it may have started before the chart's first candle) is not drawn.
- L2: a narrow pane draws the newest sessions that fit at 40 px each (scale() uses the same set).
- L3: E-mini crude (QM) / gold (QO) use CL / GC hours.
- L4: the status file is rewritten on a closed candle; the forming candle's changes at most every 30 s.

## 1.1.0 - the liquidity at the read's levels (2026-12-16)
- Rassul 21:41 "arent you going to indicate the liquidity around those levels", 21:42 "when yo umention the liqudition , describe its amount , so i know if its alot or a little", 21:46 "the read has too many lines.. keep it simple , above below", "ok.. build", 21:47 "are you giving .2 ADR allowance for liquidity so it is not exactly at the level". Mockup cob-levels-read v1.
- The read stays three lines (the header, Above, Below). Each level line ends with its liquidity:
  - "LH 26,424.25 · Light 10 offers (1.3x)?": the big orders resting within 0.2 ADR of the level (offers for a level above price, bids for one below), and how much that is.
  - How much = the zone's lots / the lots that side of the book holds in the same width on average (the side's range starts at the last price), on the book's box grid, rounded to 0.1: Light under 1.5x, Moderate 1.5 - 3x, Heavy 3 - 4x, Very Heavy 4x+. Offers red, bids green. "?" until proven per market.
  - "no big offers / bids" = nothing big resting in the zone; "beyond the book" = the zone is wholly outside what the Liquidity column covers (60 boxes either side of price); no column on the chart = the level only.
  - ADR = the average full-day range (Asia + London + Day) of the last complete days the chart holds (up to 10; about 7 with 4,000 3-minute candles).
- Source: lsLiquidityColumn 1.8.0+ on the same chart posts its big orders resting now per level-strip box (LRA_LQB_, once a second, only while its order feed is live). Nothing new subscribes to the book.
- Independent review (quick): fixed before delivery - the ratio is worked out on the side's own side of price and on whole boxes (it read about 2x too high, and very high at the book's edge), the word and the number come from the same rounded ratio, a reloaded order counts as in the column's rows, a negative stamp in a garbled post is refused.
- Tests: t_ssn_host 33 (+ the liquidity: post read, Light 70 offers (1.2x), no big bids, stale / garbled posts, an even book = 1.0x everywhere, the edge, the words); t_ssn_logic 24; t_lqlayers 40 (the LRA_LQB_ post); MinGW 0 warnings.

## 1.2.0 - the liquidity measured the Liquidity column's way (2026-12-17)
- Rassul 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" - answered "Column's way + 0.2 ADR (Recommended)": the same counting and ratio as the column's level rows, over the far side of the level out to 0.2 ADR, with pulled / filled.
- The zone = the level's own box and the boxes BEYOND it out to 0.2 ADR: offers at / above a high above price, bids at / below a low under price (the stops side; the column ties a box to a level the same way). Orders between price and the level no longer count.
- Each box comes from the column with its level-row numbers (lsLiquidityColumn 1.9.0, LevelLiqLogic.h 1.3.0 Result.all): ratio = the box's big orders over the last hour as lot-seconds / the average box of its side within 60 boxes of price; pulled = big lots cancelled there in the last 10 min (net of the ones that came back); filled = big lots traded there in the last 30 min (or kept for the session).
- How much = the BIGGEST box in the zone that has big orders resting now (the ratio the column's row for that box shows): Light under 1.5x (the column draws no level row under 1.5x), Moderate 1.5 - 3x, Heavy 3 - 4x, Very Heavy 4x+. The lots = everything big resting in the zone.
- Then, by the level strip's box rule (lvq): "filled N (30 min)" when big lots traded there in the last 30 min (at least as many as were pulled) - at a level the read still lists, that is offers / bids absorbed at the level; else "pulled N (10 min)" when as many lots were pulled in the last 10 min as still rest. These are the strip's windows, not the column row's F / P counts since a touch, so the window is written out.
  - "DH 7,058.50 · Heavy 70 offers (3.4x)?  ·  filled 60 (30 min)", "DL 6,948.75 · no big bids  ·  pulled 80 (10 min)". Just-reloaded orders (no hour of count yet) show their lots without a word; "no big offers to the book's edge" when the zone runs past the 60 boxes the column covers.
- Needs lsLiquidityColumn 1.9.0+ (a 1.8.0 post is refused - status "old Liquidity column (needs 1.9.0+)" - and the levels show alone until both are installed: one IRT restart).
- Independent review (2 medium, 8 low; no high), fixed before delivery: M1 the boxes carry their LIVE last-hour ratio / 30-min fills (a fill kept for the session as the column's retest line no longer lends its old ratio to a new small order); M2 pulled / filled name their windows (they are the strip's, not the column row's touch counts); L3 lvq's third state branch; L4 the ratio posted with 4 decimals (one rounding: 1.45 no longer reads Moderate); L5 never 0.0x; L6 "to the book's edge"; L7 ratios only from a level-strip build of the last 5 s; L8 an old column's post named in the status; L9 a refused post keeps no boxes and stops at the announced count; L10 the post capped well under the board's 32,767 characters.
- Tests: t_ssn_host 46 (+ the far side only, the biggest resting box gives the word, filled / pulled with their windows, the 1.8.0 post named, NaN / negative / extra fields / too many boxes refused, the no-ratio case, 0.1x floor, the book's edge, the third state branch); t_ssn_logic 24; t_lqlayers 41 (the 1.9.0 post: 0.7500 / 1.2500 / 1.0000); t_lvq 40 (Result.all live values, a 3-hour-old fill not in it); t_lqc_host 36, t_lqhtf 42, t_lqp_host 9, t_lqn 64, t_lqc_rows 33, t_tgpoc 17, t_lcslot 5, t_review_lvq pass; MinGW at baseline (Session Candles 0, Liquidity column 8, LiqProfile 8 - all in older shared headers).

## 1.3.0 - acts like a chart; the read levels' liquidity on the chart (2026-12-17)
- Rassul 07:48 CT "the candles dont respond to the scale ... i also dont see the chart highlighter and cross hairs ... it needs to act more like a chart or indicator ... there should be price indicated on the axis like on any regular chart", 07:57 "mouse scroll should work like a chart", "I want to see the levels liquidity above or below the session highs and lows that is in the read", 08:04 "Build" (mockup session-candles-1.3-mockup.html).
- IRT's axis: every price is placed with getVerticalDrawPosition (the pane's own scale), so dragging / scrolling the axis moves and stretches the candles; setMinMaxDrawPrice (and scale()) give the autoscale the candles' range with room for the labels and the read; no price labels of our own. (Was: our own mapping - the axis read 4,800-7,800 while the candles ignored it: scale() was asked before the pane was measured; rangeOf now never makes a range many times the candles.)
- The last price: a thin line right of the newest candle and its price in the axis in the newest candle's colour (DRAW_IN_SCALE).
- Crosshair: TRACK_MOUSE; a line at the mouse with its price in the axis (grey), a line down, the session candle under the mouse highlighted; gone 1.5 s after the last mouse move; the mouse events are never used up, so IRT's own scroll / zoom / drag work as on any chart.
- Scrolling: the pane shows the sessions up to the chart's last visible candle (getVisibleBars / scale()'s end bar) - scroll back = older sessions (no read and no zones: they are about now); at the newest candle = live again.
- The read levels' liquidity (Rassul 08:08 "So now I should be able to see the stops liquidity that price will want to target sweep and where a potential cob can come from"): each read level gets an amber line from its session candle; right of the newest candle its zone out to 0.2 ADR (red offers above a high, green bids below a low), shaded by the size word (Light 18%, Moderate 30%, Heavy 46%, Very Heavy 62%), the biggest resting box a solid bar at its middle price (Liq.wall), the part past the column's reach outlined only, the read's words inside ("Very Heavy 70 offers 4.5x?", "filled 60 (30 min)" / "pulled 80 (10 min)"). Needs 110 px right of the newest candle.
- Not verified on IRT yet: getVerticalDrawPosition / setMinMaxDrawPrice / getVisibleBars on an own pane and the DRAW_IN_SCALE tag (none of his indicators used the last two before) - check after the restart.
- Tests: t_ssn_host 61 (+ the axis fit, no own labels, a wick where the axis puts it and following a squeezed axis, the last price on the axis and its line, the crosshair and its redraw, the wheel left to IRT, the crosshair gone after 1.5 s, scrolled back = older sessions and no read, the zone / wall / level line / labels, no text overlap); t_ssn_logic 24; the shared mock (tests_liqprofile/mock/irtsdk.h) gains ppp, setMinMaxDrawPrice and DRAW_IN_SCALE (t_lqlayers 41, t_lqc_host 36, t_lqp_host 9, t_lqhtf 42 still pass); MinGW 0 warnings.

## 1.3.1 (2026-12-17 09:25 CT) - the time axis
Rassul 09:08 "the chart doesn't respond to the x axis, you only implemented the y axis" -> "it should be like it is for the price chart"; 09:11 "i dont see the current price on the y axis , i cannot put the chart highlighter on the current session candle", "what else is not there ?". Mockup: outputs/ssn132/session-candles-time-axis-mockup.html.
- Each session candle now spans its own candles on IRT's time axis. The host finds the session's first and last candle (S.all, chart index = off + i), takes the part in view from getVisibleBars, places it with PNT::set(bar, price, kBarCenter) +- half a bar (getPixelsPerBar) and counts the part out of view in bar widths. Zoom, scroll and IRT's own highlighter therefore work as on the price chart. The body is the span less min(12 px, 15%); the wick sits in the middle of the span, or of the part in view.
- The axis (scale() over iStartBar..iEndBar, and setMinMaxDrawPrice) fits the candles in view, as the price chart's autoscale does.
- Texts are placed by priority: letters and the zones' words, then Stops, then the levels taken (DH>LH), then the names, then the dates. A text is dropped when it would leave the pane, sit over a text already placed, sit over a candle (a white letter inside its own body excepted), or sit under the read box. Zoomed out, the dates go first.
- The read box is top centre over the candles in view. The zones sit in the chart's right margin, from the newest candle + 10 px to the pane's edge, and need about 130 px. The status line DRAWN gives "time axis, right margin N px".
- **Bug fixed:** DRAW_IN_SCALE is an EXTENDED flag (RTX_FLAGS_EXT). 1.3.0 put it in setFlags, where bit 4 means "array 4 is a signal", so IRT never let the indicator draw in the axis: no last-price tag and no crosshair price. It is now set with setExtendedFlags(DRAW_IN_SCALE).
- No visible candles from IRT (getVisibleBars fails, or pixels per bar <= 0): the 1.3.0 columns.
- Mock: Host.xFrom, so PNT::set gives h = 50 + (bar - xFrom) x barW (default 0: the other suites are unchanged).
- Tests: t_ssn_host 69. The 1.2.0 checks run in the column fallback. The new time-axis checks:
  - the newest session spans its own candles;
  - zoomed out, it is half as wide and still ends at its last candle;
  - scrolled back 100 candles, the running session is clipped at the pane edge and there is no read;
  - at 1 px a candle over 1,800 candles, every session in view is drawn and no text sits over another text or a candle;
  - the extended flag is set;
  - the 1.3.0 axis / crosshair / scroll / zone checks pass on the time axis.
- t_ssn_logic 24. MinGW 0 warnings.
- Review agent skipped (Rassul 06:12 speed request; a change to an approved build).
- Not verified on IRT yet: the tags in the axis now that the flag is right, IRT's highlighter over the candles, and the zones' room in his right margin.

## 1.3.2 (2026-12-17 10:25 CT) - the instrument's price scale
Rassul 10:19 "when i put my mouse on the htf 3 hr chart , i see a horizontal price line on the 3hr , but i dont see this on the session charts . do you understand?"; 10:20 "go !".
- IRT draws its linked price line (from the mouse on another chart of the market) and its own crosshair price only in price panes. The Session pane had its own scale, so IRT treated it as an indicator pane. It now sets INSTRUMENT_SCALE ("this extension scaling is to the same scale as the instrument when NO_UI flag is on"). scale() / setMinMaxDrawPrice stay, in case IRT still asks.
- Risk, to check on his IRT: IRT may fit the pane to the 3-minute bars in view instead of the session candles, which could cut off the label rows above and below them. The fallback is the session candles on the chart's price pane with the 3-minute candles hidden.
- Tests: t_ssn_host 70 (+ the flags). MinGW 0.

## 1.3.3 (2026-12-18 06:40 CT) - the price line from Price Wave's chart
Rassul 06:40 "when i have the crosshairs on irt witht he chart highlihter on the 3 min chart i can see the horizontal line showiing me the price but i dont see the horizontal line showing me the price on the session chart , so there is a sync issues withe the y axis".
- 1.3.2's INSTRUMENT_SCALE did not make IRT draw its linked price line in this pane.
- Now Price Wave 2.7.3 (on the 3-minute, 3-hour and daily price charts) posts the price under the mouse on the banner board: LRA_XHP_<market> = "<steady ms>|<price>" (on a 2-tick or 50 ms change; never uses the mouse event up). While that is under 1.5 s old and the mouse is not in this pane, this pane draws a line at that price across the pane, with the price on the axis (grey, as its own crosshair).
- Risk, to check on his IRT: the pane draws only when IRT redraws it. A session pane under the same chart redraws with it; on a separate chart it follows only if IRT redraws that chart for its chart highlighter. If the line lags there, the next step is CALL_CONTINUOUSLY (the pane redraws while idle).
- Tests: t_ssn_host 73 (+ the line and its price at 6,987.25, gone after 1.5 s, another market's price not drawn); t_ssn_logic; MinGW 0. Price Wave: t_bsr_host198 21 (+ the post, the throttle, a click posts nothing).

## 1.3.4 (2026-12-18 08:12 CT) - no Stops on the running session; the mouse line in its own window
Rassul 08:12 (screenshot: "Session CL" in its own chart window, "Stops" over the Day candle that had just started) "also , the current session shouldn't indicate stops until it ends".
- Stops only on a session that has ended (Sess::done: a later candle exists). The running session keeps its penetration labels (DH>LH ...).
- The session candles are in their own chart window, which IRT redraws only for its own ticks / mouse. calc (every tick of the market) now looks at Price Wave's mouse post (LRA_XHP_<market>, at most every 40 ms): a new post -> this chart redraws, so the 1.3.3 line follows the mouse; once more when the line gets older than 1.5 s, so it goes. In a quiet market (few ticks) the line can lag.
- Tests: t_ssn_logic 25 (+ the running Day: no Stops; ended: Stops above and below); t_ssn_host 78 (+ calc redraws on a new post, not twice for the same post, once more to clear it). MinGW 0.

## 1.4.0 (2026-12-19 evening) - the Target line, and the liquidity instead of "Stops"

Rassul 18:38 CT [Session CL] "add a level to the top center indicating the next level that price is targetting . for example the day was targetting
the prior day high . show mockup"; 19:32 "just use target , because that is were price is going in the direction in the current moment and is the
closest right ?"; 21:19 "build". 17:46 [Session GC] "instead of saying stops , actually indicate the liqudity similar to the liquidity info we get from
the lqiuidity column profile , show mockup"; 21:20 "2. liquidity labels - yes".

- The read box: "Cob levels · GC · 4:00 PM" then one line "Target <arrow> PDH 81.43  +0.40 · <liquidity>": the nearest level that still has its
  stops (the read's levels: PDH / PDL and today's ended sessions' highs / lows) in the direction of Price Wave's hourly colour now (LRA_ALN1_<MKT>,
  posted by Price Wave on the market's 3-minute chart, under 10 minutes old). The arrow is drawn with lines in the hourly's colour (the font has no
  arrow). None left that way: "none left above (PDH taken 9:21 AM)". The hourly unknown (no Price Wave post / stale) or flat: Above / Below as 1.3.4.
- With a Target only its level's amber line and liquidity zone are drawn (was both levels).
- Each ended session's untaken high / low: the big orders resting beyond it out to 0.2 ADR, the Liquidity column's way (liqAt, as the read's levels):
  "Very Heavy 4.5x" over "70 offers" (red over a high, green "bids" under a low); nothing resting = "no big offers / bids" (grey); no Liquidity column
  post, a stale post, beyond what the column covers, or scrolled back = "Stops" as before. PAD_TOP / PAD_BOT one line taller.
- Status: TARGET and SESLIQ lines.
- Tests: new t_ssn140 (22 pass); t_ssn_logic 25, t_ssn_host 78 (unchanged: no hourly post there = Above / Below). MinGW 0 errors 0 warnings.
- gex-build.bat's SessionCandles line does not list AlignRead.h (only a rebuild trigger; the include compiles) - a change to AlignRead.h alone will
  not rebuild this plugin.
- Not verified on his IRT yet: check the box and the labels after the restart (Price Wave must be on the market's 3-minute chart for the Target).

## 1.5.0 (2026-12-21) + Price Wave 2.14.0 - the liquidity from the 3-minute chart, never "Stops"; the mouse price both ways

**Requests:** Rassul 18:38 CT "didnt we agree to have tha actual liquidity like the liquidity in the liqudidyt column instead of saying stops"
(his 6E session window, 5-min, said Stops on every untaken high / low); 18:40 "also regarding the crosshairs/chart highlighter, when i move the
mouse on 3m ltf , it shows on the session chart , but not vice versa"; 18:41 "yes" (both, one build). Mockup: session-candles-1.5.0-mockup.html.

**Why it said Stops:** 1.4.0 read the Liquidity column only on its own chart (LRA_LQB_<symbol>_<seconds>_<chart>); the session window is its
own chart with no column, so every label fell back to "Stops" (status: "BOOK,no Liquidity column 1.9.0+ on this chart"). On ES (column on
the same chart) most older session lows were beyond the book the column covers - also "Stops".

**Changes:**
- The book: this chart's own Liquidity column first; else the freshest LRA_LQB_<symbol>_* post of any other chart of the symbol (the
  3-minute chart), found by a look at the banner board (this process's environment, GetEnvironmentStringsA) at most every 5 s and then
  read directly while it stays fresh (15 s). Status BOOK line: "from this chart" / "from the Liquidity column of another 6EH7 chart (180 s)".
- The label beyond an ended session's untaken high / low (ssn::beyondLabel): resting big orders = "Moderate 2.6x" / "74 bids" (as 1.4.0);
  none = "no big bids" / "no big offers" (grey); the zone beyond what the book covers = "beyond book" (grey); no book at all = no label.
  Never "Stops".
- The mouse: a move on the session chart posts LRA_XHS_<market> = "<steady ms>|<price>" (half a tick after 500 ms, 2 ticks after 50 ms).
  Price Wave 2.14.0 (3-minute, 3-hour and daily price charts) draws a thin grey line at that price across its pane while the post is under
  1.5 s old and newer than its own mouse post; its calc redraws the chart for a new post (at most every 100 ms) and once to clear a stale line.

**Tests:** tests_sessioncandles/t_ssn150.cpp 26/0 (ASan/UBSan), t_ssn_logic.cpp 26/0 and t_ssn_host.cpp 78/0 (expectations moved: no Stops,
1.5.0, the BOOK line); tests_sweepcob/t_pw2140.cpp 16/0 (line drawn / not when the mouse is on the chart, stale, other market, garbled,
off the pane; calc redraw cadence). MinGW real-SDK syntax: SessionCandles 0 errors 0 warnings; the six Price Wave builds 0 errors, the same
warnings as 2.13.9. t_ssn140.cpp (1.4.0) still expects Stops - superseded.

**Review (design / code / memory):** no new state that grows (two strings, a few numbers per chart); the environment copy is taken at most
every 5 s and only on a chart without its own column (freed at once); Price Wave reads one board entry every 40 ms at most and asks IRT to
redraw at most 10 times a second, only while the mouse moves on the session chart. Not verified on his charts yet: installs at the next
IRT restart.

# Session Candles 1.5.1 (2026-12-22)
Rassul 09:17 - 09:28 CT "when i am moving my mouse over a prior session high , i should see something like a cross hair or highlight on the 3 min chart ltf".
IRT sends no event for a still mouse: a 500 ms clock posts its price again while the cursor stays in this pane (same window, within 3 px), so Price Wave
2.15.0's line stays; it goes when the mouse leaves. Independent review: the clock stops before the state is wiped on a contract / bar-size change
(was a leak and a use after free) - fixed and tested. Tests: t_ssn150.cpp 35, t_ssn_host.cpp 78 (ASan / UBSan).
