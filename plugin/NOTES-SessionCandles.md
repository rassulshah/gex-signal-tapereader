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
