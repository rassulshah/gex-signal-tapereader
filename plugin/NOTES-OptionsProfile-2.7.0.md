# lsOptionsProfile 2.7.0 - the two lines from MenthorQ alone (2026-12-22)

Requests: 21:06 CT "i think we need to come to a solution that only uses menthorQ"; 21:14 "yes" (ES from SPX, NQ from NDX, the Databento live program off). The look was agreed the same evening:
two lines, put writing and call buying; no strike number (the line reads the PS badge's own strike). Mockup: read-two-lines-final.png.

What changed
- Data: MenthorQ's Prism (market makers' exposure per strike). Feed 0.14.0 reads it after the normal grid of the SPX page (every visit, about once a minute) and the NQ1! page (every 5 minutes; MenthorQ
  updates it every 10). lra.mq_prism turns the dollars into contracts, lra.mq_fast 1.3.0 writes them as PZ rows into LRA-Dealer-ES / NQ.csv after the SPX / NDX rows.
- OptLiveLogic.h 2.0.0: reads the PZ rows; the rule (its header has it). OptionsProfile.cpp: loadFile() keeps the rows, liveRead() uses the badge's strike and growth from the profile itself.
  LRA-OptLive-*.csv (Databento) is no longer read. The dot depends on MenthorQ's age only.
- The log for the scoring: LRA-OptReadMQ-<MKT>-<sec>-<date>.csv, one line per change (400 a day at most); every decoded Prism grid: data/menthorq/prism/<SPX or NDX>_<date>.jsonl.

What the lines say
| Line 1 | when |
|---|---|
| Put writing: Moderate 2.0x ? (green) | new puts at the PS badge (2%+ since the high, volume over open interest) and sold 1.2x+ bought since the high, 1,000+ traded (NDX 50+), a change over 4% of the market makers' position |
| Puts building | new, not clearly sold |
| Puts building ? | new, Prism missing, old (SPX 12 min, NDX 25 min), started after the high, or after the 3:00 PM expiry |
| No new puts | under 2% or volume under open interest |
Line 2: Call buying (green) / Call writing (red) / Calls even / Few calls, price to half a normal day above. A down wave is the mirror. Gold and the other markets: PS / CR only.

Checked on MenthorQ's pages 12-22, 9:15 - 9:35 PM: the five groups add up to 0 at four strikes; with the index's move fitted, gamma agrees within 2.6% (SPX, 35 strikes) and 2.3% (NDX, 65 strikes), and the
NDX numbers come out as whole contracts.
Measured: "new puts at PS" held 116 of 197 = 59% v 48% normal (ES + NQ, their own chains, 54 days). SPX / NDX selling is not measured yet - Prism keeps no history; it is scored from 12-23 on. So the "?" stays.

Known limits
- Same-day expiry only for sold / bought. Trades without a market maker pull the ratio toward 1.
- A put far below price late in the day has no delta left and cannot be read ("-" in the file): the count then starts at the first grid that could be read, if that covers half of the trading since the high.
- "Puts building" also stands for puts that were BOUGHT (white, as agreed), not only for an even split.
- The day's first minutes: SPX / NDX rows start with MenthorQ's first grid after 8:30.

Independent review 2026-12-22 21:50 (13 findings; fixed: 10x+ ratios and impossible splits, strikes that cannot be read, volume older than the market makers' count, the minimum size, the thinning of a long
day, a locked or broken state file, expired options after 3:00 PM, the feed resting a page whose Prism fails; kept as agreed: "Puts building" for bought puts). False "Put writing" with market makers who
never trade, a minute between the grids and +-3 points: 0% to 2:00 PM, at most 6% in the last hour at 1,000 contracts, 0% from 10,000.
Tests: 57 Python, 40 feed, t_oll 60, t_opf_mq 16, t_opf_host 33, t_opf240 35, t_olp 111. ASan / UBSan, -Werror, Windows syntax.
Not verified: a live Prism pullback on his chart (12-23, after 8:30 AM).
