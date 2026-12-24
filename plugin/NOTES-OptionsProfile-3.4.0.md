# lsOptionsProfile 3.4.0 - the last 30 minutes at every strike (2026-12-23)

Rassul 2026-12-23: 20:02 CT "i think this would make a better 2nd column", 20:12 "should we do it differently like based on the last hour instead of the hgih ?", 21:02 "go with 30 min which would show the change at
multiple strikes letting you know where support and resistance is in advance right without requirement structure to form", 21:46 "lets just stick to  spx", 21:51 "the column is too big , make it smaller by 25%",
21:52 "is the PB 1.3x green put buying or was it put selling?", 21:56 "is it better to only indicate writing for this column".

## What it shows
- The baseline (3.3.0) stays: title, two lines, bars, tags, PS / CR badge from the newest BO / Rly / Cob wave, strike.
- New: "Last 30 min", 88 px wide, right of it. One bar a strike, WRITING only (21:56 "is it better to only indicate writing for this column"): at / under price the puts written (green, PW), over price
  the calls written (red, CW). Bright with its code and ratio: sold 1.2x or more the bought, today's volume over the open interest, 2%+ of the interest traded in the window. Dim, no text: a weaker lean or
  not new. Nothing: bought, even or too few.
- The two lines and the grey line under the title use the same 30 minutes ("SPX, last 30 min").
- No wave needed: strikes and column show without one (no PS / CR, no lines then).

| Market | Where the trades come from |
|---|---|
| ES | MenthorQ: SPX with Prism, 8:30 AM - 3:00 PM, nothing while Prism is old |
| NQ, gold, crude | their own options, live (Databento) |
| copper, gas, euro | no column (too few trades) |

What it is not: a written option can also be somebody closing; neither source says open or close. Prism is worked out from the market makers' net gamma and delta per strike (what nets out is not seen).

## Measured
ES' own options, 57 days, strikes whose volume was over the open interest, when price came to them (stopped v normal): puts written 49 of 91 (54% v 43%), calls written 62 of 121 (51% v 44%), puts bought 67 of
116 (58% v 43%: no sign of a break, so not shown in red), calls bought 62 of 138 (45% v 44%). Without volume over open interest: nothing (159 days). SPX with Prism has one day (2026-12-23): the nightly
learning (lra.opt_levels_learn 1.1.0) now scores the same 30 minutes, own_*_30 from the live trades and mm_*_30 from Prism.

## Independent review
One must-fix and two wrong texts, all fixed with tests: on rows that sit between the live strikes line 1 could say "No new puts" at a strike that trades, and line 2 missed contracts (both lines now read the live
strikes themselves); ES without an open interest snapshot said "No new puts" (now no line); Prism's far strikes unknown gave "Few calls" (now no line), and line 2 is added up first, then split. Also: a market
closed for more than 5 minutes shows no "last 30 minutes", and ES goes off at 3:00 PM at once.

## Tests
t_two (new meaning), t_olp, t_oll, t_opf_mq, t_opf_host, t_opf240, t_feed; Windows compile; 24,000 chart updates on two charts: the plugin's own memory does not grow (479,758 bytes after 8,000 and after 22,000).
