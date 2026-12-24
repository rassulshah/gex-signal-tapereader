# lsOptionsProfile 3.6.0 - a box round the most writing of the day; gold and crude need 20 contracts (2026-12-24)

Rassul 2026-12-23: 23:44 CT "use 20", 23:45 "for the day column have some indicator indincating that this is the most amount of writing , what do you suggest, maybe a marker ?", 23:47 "build.. did you already do
reviews with gemini and chant gpt and independent reivew and check for design issue, code issue, memory leaks etc."

## What changed (the column of 3.5.0 stays as it is)
- The Day number of the strike with the most contracts written sits in a filled box with a dark number, as the PS / CR badges: one red box for the calls over price, one green box for the puts at or under price.
  "Most" = the largest sold less bought in one 30 minutes today at that strike (only the 30 minutes that make a Day number). Not the ratio: 16 contracts and 400 are both 10x+.
- It moves when another strike gets more, and when price crosses a strike (its other side counts then). Even: the strike nearer to price. Zoomed out it is the last number to be covered.
- Gold and crude: at least 20 contracts in the 30 minutes (was 10), for the column and line 1. NQ 30 and SPX 1,000 stay.
- The day's memory file has the contracts too (DAY|3|): what 3.5.0 kept is not taken over. A strike whose open interest is not known for a moment keeps its marks.

## Measured (first time price came to a strike, stopped there v normal; the futures' own options; SPX with Prism has one day)
- A Day number, volume over open interest: 926 of 1,873 (49% v 45%), ES, NQ, gold, crude, 43 - 58 days.
- The box by contracts, volume over open interest: 105 of 201 (52% v 46%): ES 27 of 51 (53% v 44%), NQ 38 of 66 (58% v 45%), gold 16 of 36 (44% v 48%), crude 24 of 48 (50% v 46%). A box by the whole day's sold less
  bought: 144 of 308 (47% v 46%), not better. A hint in ES and NQ, nothing in gold and crude.
- 10, 25 or 50 contracts at the strike, crude: 53%, 53%, 52% v 46%. Calls written over price, price turned away before the strike, crude and gold: 10 - 25 contracts 288 of 542 (53% v 55%), 25+ 300 of 494 (61% v 54%).
  He chose 20.

## Checked
- ES 2026-12-23 counted again from the raw rows by a separate program: 417 numbers of the 30 minutes, 1,355 day numbers with their contracts, the box at 71 candles on both sides (142): 0 different. Crude 2026-12-23
  from the raw trades: 4 day numbers with their contracts, 0 different.
- ChatGPT and Gemini: both asked for the whole day instead of the best 30 minutes (tested above: not better); one point taken (open interest unknown for a moment).
- Independent review: no must-fix; two points fixed with tests: in NQ the box compared delta-weighted numbers (now contracts), and zoomed out a box could hide a neighbour's bright 30 minutes (now each half of the column
  makes its own room). Known: the ratio in the box and its contracts can come from different half hours; with 10 - 19 contracts gold and crude's line 1 now says "Puts building" instead of "Put writing".
- 23:59 CT "but the market has 1.8x highlighted instead of 2.8x": 7436 had 1,355 contracts more sold than bought, 7446 had 1,035. Past days, first time price came to the boxed strike, by contracts v by the highest ratio:
  ES 67 of 133 (50% v 44%) v 59 of 137 (43%); NQ 61 of 101 (60% v 45%) v 62 of 128 (48%); gold 53 of 120 (44% v 47%) v 53 of 114 (46%); crude 50 of 111 (45% v 46%) v 55 of 112 (49%). Contracts stay.

## Tests
t_two 420, t_day 5,772, t_olp 136, t_oll 80, t_opf_mq 31, t_opf_host 33, t_opf240 35, t_feed 13. NQ 2026-12-23 from the raw trades: 70 day numbers with their contracts, 0 different. Windows compile clean. 21,000 updates
with the day file saved and read again: the plugin's memory stays at 549,608 bytes.
