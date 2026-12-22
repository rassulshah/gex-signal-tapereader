# Limit Profile 2.98.0 - the Levels Profile (2026-12-21)

## Requests (CT)
- 16:30 "i want to redesign the levels profile so it is similar to the options profile but with key levels . show me some designs."
- 16:31 "you can also make the lqiudity profile 25%smaller and this options key levels profile bigger 25%"
- 16:46 "you can make the levels profile bigger if you need space"
- 16:57 "lets start by just making it look like the options profile without key levels and then we will add step by step"
- 16:59 "the options profiel has the ps and cr badges and the amounts facing price so you need to do the same"
- 17:01 "get rid of the level like 7420 because we will use the price axis , so move the levels provile to the right of liquidity"
- 17:02 "the bars should be facing price"
- 17:06 "ok now add the key levels"
- 17:11 "this looks correct . doulbe check , independent check review , design and code review and build, also check for performance issues, memory leaks in this and other indicators that we have updated ... go"
- 17:20 his picks: PS / CR on every qualifying key level (the 2.97.0 rule); V>OI only on PS / CR rows.
- 18:00 "what can you put in its header?" -> his pick B (the strongest PS / CR on screen, ratio and distance).
- 18:01 "why are there so many PS and CR ?" -> his pick "Near price": KeyOptLogic 1.1.0 measures a strike against the median of the
  strikes within 8 strike steps of price (was MenthorQ's whole list, whose small far strikes made nearly every strike near price
  1.8-2.1x). ES 12-21 2:33 PM: one PS (AsiaHI 7400 5.8x), no CR. This also changes the fallback badge column's PS / CR.
- 18:05 rank chip / ENT-EXIT tags: his pick "Leave them out".
- Approved mockup: levels-profile-step2.html (real ES data, 2:36 PM).

## What changed
- The Key Levels column (right of the Liquidity column, left of the price axis) is 250 px (was 150) and is drawn as the Options Profile
  mirrored (LevelsProfLogic.h 1.0.0):
  - header: a dot + "Levels", "MenthorQ <grid time>" under it, then (his pick B) "PS AsiaHI 5.8x · 8.00 pts" / "CR ..." = the
    strongest PS and CR on screen with the distance from price, and a rule
  - one row per MenthorQ strike on screen (no strike number - the price axis shows it), from price outward:
    key level names | PS / CR badge with its ratio under it | V>OI (PS / CR rows only) / mOI | amount | bars pointing toward price
  - bars: calls above the row, puts below; dark = open interest, bright = traded today; one scale for the column
  - amount: puts (green) for strikes at / below price, calls (red) above
  - PS / CR: KeyOptLogic 1.0.0 unchanged (1.5x+ the typical strike within one strike step of the level, kept down to 1.3x, side kept
    within 0.2 strike step of price)
  - each key level's name (its own colours, merged names cut "PFH+") on ONE strike row: its PS / CR strike, else the nearest strike
    (tie -> more interest on its side); the PS / CR owner first; names never overlap (moved down; the tick from the column edge at the
    level's true price shows where it really is); the level lines across the chart are unchanged
  - off-screen levels and the weekly POC: the same edge-marker text, in rows reserved at the top / bottom
  - dense rows (zoomed out) follow the Options Profile: under 26 px apart no ratio under the badge and one tag; under 14 px text only on
    rows that carry a level, a PS / CR or mOI
- A grid that is not fresh (signed out / over 30 min old in market hours / a holiday) keeps the profile: amber dot, the grid's time, no PS /
  CR (review 1.4 - no design switching).
- Fallback (the column exactly as 2.97.0): no MenthorQ grid at all, no price, a column under 220 px (review 1.2), or no strike on screen
  (zoomed in between two strikes).
- No level is ever dropped (review 1.1): a name that does not fit its row joins the badge before it with "+" (as "ONL+"); one pushed more
  than the old push cap below its row joins the badge above (review 1.3); its line, tick and LRA_PFL_ record stay. On a shared row: the
  PS / CR owner first, key levels before gamma outlines, then the nearest to the strike. Every tick ends at the row's first badge.
- lsLiquidityColumn 1.14.0: the column asks for 112 px (was 150).
- Status: DealerProfile.status-<MKT>-<spb>.txt line LEVELS_PROFILE (drawn / off, why, width, strike rows, PS / CR / V>OI / mOI counts,
  names moved / hidden / cut).

## Not shown any more in the column (by the approved design)
- the level's price badge (the price axis + the rows), the odds %, the liquidity rank chip (K / 1..), the ENT / EXIT tag on the badge.
  They are all still computed (liqlevels.csv, the facts, the status) and come back in the fallback column.

## Tests
- tests_lqz/t_lvp.cpp (new): 53 pass, ASan / UBSan, -Werror; MinGW C++14 build clean. Fixture: the real ES dealer file cut at 2:36 PM.
- tests_lqz/t_kol.cpp: 55 pass (expectations moved to the near-price rule, values checked by hand from the fixtures).
- test_dealerprofile_2980.cpp (new host suite, the real DealerProfile.cpp on the mock SDK, ASan / UBSan): 20 pass - the column, header,
  PS / CR rows, names inside / not overlapping, no price badge, stable redraw, stale grid (amber), no grid (old column), narrow chart, two
  charts in one DLL, destroy. test_dealerprofile_2940 (2.94.0 suite): its 3 stale width checks (170 px) fail as before; versions agree.
- tests_liqprofile: t_lqc_host 36/36, t_lqc_rows 38/38 (two stale expectations fixed: width, version, no AM / PM), t_lqc_host112 36/36
  (the column drawn in a 112 px slot stays inside it), t_lcslot 5/5.
- Settings contract: pass (no settings change; PLUGIN_VERSION 2.98.0).
- MinGW syntax check against the real irtsdk.h: LimitProfile.cpp 0 errors, the same 10 warnings as 2.97.0; LiquidityColumn.cpp 0 errors,
  the same 9 warnings as 1.13.0.
- Independent review: REVIEW-298.md. Fixed: 1.1 (never drop a level), 1.2 (MIN_W 220), 1.3 (push cap), 1.4 (stale keeps the profile),
  1.6 (row texts inside the band), 1.7 (ticks end at the row's first badge), 1.8 (no zero-width boxes); 1.5 rank chip / ENT: his pick, left
  out. OptStream reader findings 5.1-5.5: handled in the reader's own update.

## Risks / not verified (needs his IRT)
- The column on his charts after the restart: widths 112 + 250 must fit (the Limit Profile shrinks both on a narrow chart; under 150 px
  the old column draws).
- Name badge colours are the chips' own (his SessionPrices colours), as before.
