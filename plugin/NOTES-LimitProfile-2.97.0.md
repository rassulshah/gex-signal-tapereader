# Limit Profile 2.97.0 - PS / CR on the Key Levels badges (2026-12-21)

## What Rassul asked (CT)
- 14:23 "do you already identify put and call interest at major key levels ?"
- 14:26 "yes, maybe we can call the badge PS-L and CR-L .. show mockup"
- 14:39 "just keep PS and CR instead of PS-L etc. since you will use the levels profile to show the levels with high put and call interest"
- 14:39 "are you also checking around the level in case the call or put interest is not at the level exactly ?"
- (question) the column is 150 px: chip beside the name (A) or on line 2 (B)? -> **"B: on line 2"**
- 14:48 "you can also have indications like V>OI, in smaller font and abreviate the amount also like 1.1k etc.. update mockup"
- Mockups: outputs/cr232/key-levels-psl-crl-mockup.html (version B, real 12-21 data), key-levels-ps-cr-150px-A-vs-B.png

## What changed
- New SDK-free KeyOptLogic.h 1.0.0 (kol): the newest MenthorQ grid from the dealer file (OVK, the newest OVH with its own OVP, OVOP, OVOC),
  the fresh rule, the per-level assignment and the texts.
- DealerProfile.cpp (built as lsLimitProfile) 2.97.0:
  - the dealer-file loader also feeds every `OV...` row to `kol::Parser` -> `kog` (kept per chart like `ovh`; cleared with it).
  - Key Levels column: for every row with a key or volume level (not VWAP, not the pullback POC, not gamma-only rows) the level's price
    minus the chart offset goes to `kol::assign` with the last price minus the offset.
  - A row whose chip shows (rounded ratio >= 1.5x) is a two-line badge: line 1 = the badge exactly as before, line 2 = `PS 9.6x 31k V>OI`
    (PS green / CR red box, the ratio in the side colour, the amount light grey, `V>OI` grey, one point smaller when that stays >= 10 pt). The amount, then
    `V>OI`, are left out when the column is too narrow. Left-justified like the badges (DP_KEYS_RIGHT).
  - Stacking (after the independent review REVIEW-297): the badges are planned exactly as 2.96.0 first; then, biggest ratio first, a wanted
    line 2 becomes a two-line item (`2 * bh + 2` high, wants `level y + (bh + 1) / 2` so line 1 stays on its level, wants kept in price
    order) and is KEPT ONLY if the plan still shows the same badges and adds no edge-marker row (kol::chooseTwo). Line 2 never costs a
    level; in a tight cluster it is simply not drawn (status "no room").
  - No flicker (review 1.3): each level remembers its side (kept while price is within 0.2 strike step of the level) and whether its line
    showed (kept down to 1.3x, shown from 1.5x) - this chart's `cs.kolMem`, pruned to the levels on screen. Only levels on screen own
    strikes (review: a hidden level no longer takes a visible neighbour's strike).
  - V>OI is one point smaller only when that stays at 10 pt or more (never bigger than the line); a column too narrow for "PS 9.6x" draws
    no line 2 (status "too narrow").
  - Status file: `KEY_OPT,KeyOptLogic 1.0.0,<ok / why>,grid HH:MM,strikes n,key levels n,lines PS a / CR b,V>OI c,no room d,too narrow e`.
- The rule (KeyOptLogic header): side by the level vs price; every strike within one strike step of the level, below price for PS / above for
  CR; a strike belongs to the nearest level; interest = OI + today's volume of that side; ratio vs the median strike on that side; hidden
  when MenthorQ is signed out or the grid is over 30 min old in market hours (the Options columns' rule).
- No hover (DP_HOVERS is off - his "no hoverovers"); no "?" (a measurement, not a read).

## Tests
- tests_lqz/t_kol.cpp: 55 pass (ASan / UBSan, -Werror; MinGW C++14 0 / 0). The real 12-21 files: ES AsiaHI PS 9.6x 31k (7400, OI 23,069 +
  today 8,423, no V>OI), LonLO PS 1.9x 6.2k V>OI, PHL PS 1.5x, PFH... PS 2.0x (7380, around the level), Open CR 1.3x hidden (7410 at price is
  not resistance), PHH nothing (its strikes went to the nearer levels), ONH / LonHI CR 1.6x 7.3k V>OI; GC ONL / PHL / LonLO CR 4.8x 1.1k.
  Parser (missing / older OVP, wrong lengths, garbled, bad time, no OI rows), fresh (market hours, the close, Monday pre-open, signed out,
  future grid), amount rounding (half up), the hysteresis (show / keep / side dead band) and the stacking with the REAL push cap
  (cb::planKeys): the same badges shown as 2.96.0, no overlap, price order kept, line 1 on its level, a cluster gets no line 2.
- MinGW against the real irtsdk.h (LimitProfile.cpp): 0 errors, the same warnings as 2.96.0 (all pre-existing).

## Risks / not verified (needs his IRT)
- The look on his charts (font, the two-line rows near the HOD / LOD table and the edge markers) - check after the restart.
- Rows get taller: with many levels close together more badges are pushed (the existing push cap / edge markers apply).
- The OVP rows were never read by this plugin before (the 2.86.0 Options box PS / CR never saw them - found while building; unchanged here).

## Independent review (REVIEW-297, rev297/REVIEW-297.md)
- S 1.1 (line 2 dropped neighbouring levels: the test used 4x the real push cap) - FIXED: chooseTwo, tested with the real cap.
- M 1.2 (edge markers from the shifted want) - FIXED by the same (a choice that adds an edge row is refused).
- M 1.3 (flicker: side / show) - FIXED: side dead band + show 1.5x / keep 1.3x per level.
- m: V>OI font (never bigger than the line), narrow column guard, strike ownership among levels on screen, half-up amounts - FIXED.
- Not changed: hidden over holidays / the half-day (fails safe, same rule as the Options columns).
