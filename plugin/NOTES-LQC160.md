# lsLiquidityColumn 1.6.0 (engine LiqProfile 1.11.0, LiqColumnNodes 1.3.0) - 2026-12-15

## What he asked
- 08:19 CT: "currently the liquiidity profile only shows certain nodes like pullback and target liquidity, levels liquidity but i want to see
  other liquidity levels , perhaps in a lighter shade just to know the liquidity at various levels , can you build this out also ? finally i
  want you to build out the htf liquidity on the ltf which should be blue .. what do you think?"
- 08:20: "so we have pullback liqudity , target liqudity(upto 1.68 extention), levels liquidty regular liquidity to fill up the order book and
  htf liquidity .. right ? show mockup" (liquidity-layers-mockup v1.0, outputs lclayers1)
- 08:23: "on the htf liquidity profile, face price" (the bars already grow from the column's right edge toward price)
- 08:59: "Yes build"

## What changed (the 3-minute column; the 3-hour column only posts)
1. REGULAR rows (lqn::regularRows): every other cluster of big orders resting now.
   - The column's big orders, rested their minimum at their price.
   - Grouped in the level strip's boxes: ES 1 pt, NQ 5, CL 5 c, GC $1, HG / NG 0.005, 6E 0.0002.
   - Within the strip's reach of the last price, not over a pullback / target / level row.
   - The 8 biggest on the pane are drawn: faint violet-grey (#2F2A45), "18 · 12:00 PM" (lots · since), no ratio, no label.
   - At least 12 px tall, never over another row (moved up to 12 px, else left out).
2. 3-HOUR rows: the 3-hour column posts its pullback / target rows as LRA_HTR_.
   - The key is the symbol only, as Price Wave's LRA_HTL_.
   - It posts on a change, re-stamps every 5 s, and posts an empty value once when its wave goes. Only a 3-hour chart posts.
   - The 3-minute column reads it once a second (strict decode, 15 min max age).
   - It draws them in blue (#1D4ED8) BEHIND its own rows: solid while big orders rest, hollow when none / decided, white outline while price is in it.
   - The lots go inside, with the label left of the row in light blue: "3H 1.7x", "3H LPoc 2.0x", "3H T 2.9x", "3H A 1.8x".
   - The bar is capped so its label fits.
   - A 3-hour row off the pane becomes an arrow row at the column's top / bottom, e.g. "^ 3H T 2.9x · 40 · 135.00-140.00". The nearest 3 each side are shown and their rows reserved.
3. With no 3-minute Rly / Cob, the level, 3-hour and regular rows still show under the "no Rly / Cob" line. Before, the column drew nothing.
4. Status lines:
   - COLUMN_LAYERS (3-minute): the 3-hour rows read / drawn / arrows / skipped, and the regular rows kept / drawn / no room.
   - COLUMN_3H_POST (3-hour).
- The events file and the nightly are unchanged: the regular and 3-hour rows are not in the event lines.

## Tests
- t_lqlayers (new, 36 checks), covering:
  - Regular rows: the box sum and its oldest order, too fresh, a remainder, inside a row, out of reach, the 40 kept.
  - The 3-hour record: h3Of (LPoc box, letter, during, level rows not posted), the round trip, stale / future / empty / row count / hi under lo / NaN / negative lots / bad letter / level kind / direction, a wave with no rows, the 24-row cap.
  - The mock 3-minute host: the regular rows drawn with their text and inside the column, never overlapping each other; the 3-hour pullback row drawn behind the column's own row with its lots and label; the two arrow rows; the status line; a stale post and another contract's post draw nothing; without a Rly the layers still show.
- t_lqhtf (+1): the 3-hour column posts LRA_HTR_ with its rows (the 3650 target bids).
- The suite with ASan / UBSan / -Werror: t_lqc, t_lqc_host, t_lqc_rows, t_lqhtf, t_lqn, t_lcslot, t_lqload, t_lqp, t_lqp_host, t_lqp_review, t_lvq, t_review140, t_review_lvq, t_tgpoc.
- MinGW (real irtsdk.h): LiquidityColumn and LiqProfile have 0 errors and only the old misleading-indentation warnings in SweepCobLogic.h / BlockProfileLogic.h.

## Not verified (needs his IRT)
- How faint #2F2A45 looks on his background.
- That the 3-hour column on his 3-hour chart and the 3-minute column use the same getSymbol() (both on the H7 contract).

## Independent review (review_lqc160/FINDINGS.md) - fixed
- B1: a 3-hour row's lots text is now reserved, so a regular row moves off it (or is left out). Test added.
- B2: the 3-hour arrow rows no longer push the column's own rows out.
  - They are drawn after the own rows, each in a free 13 px slot near the top / bottom, at most 3 per side; no slot = left out (counted).
  - Test added: three 3-hour rows above the pane, and the own pullback row is still drawn.
- S1: the arrow text keeps the near edge only ("^ 3H LPoc 2.0x · 547 · 3771.8"); a cut text no longer ends in a hanging "·".
- S2: LRA_HTR_ is cleared when the 3-hour column is removed or changes symbol / bar size. Test added (t_lqhtf).
- S3: regular rows are built only while the order feed is live, and never from reloaded orders not heard of again. The "why" line now names the MBO state first.
- S4: when identify fails (no symbol / tick), the rows, regular rows and 3-hour rows are cleared. Test added.
- Lows fixed:
  - L1: a 3-hour row with under 6 px on the rows' area becomes an arrow.
  - L2: the LPoc is flagged by its box index.
  - L3: the letter code is range-checked.
  - L4: lots are clamped to the decoder's cap.
  - L5: no empty post before this chart posted.
  - L6: a post over 15 min old is not drawn.
  - L7: the post is rebuilt only on new rows or the 5 s re-stamp.
  - L8: the box range is checked before the cast.
  - L9: the counters are reset at the top of drawColumn.
  - L10: the regular text is fitted to the slot.
  - L11: the level-row count shows without a Rly; clearer reason words.
- Not changed:
  - L5: two 3-hour charts of one contract still overwrite each other (rare; noted).
  - L12: lsLiqProfile gets a version-only rebuild (harmless).
  - L13: regular rows have no bid / offer colour (as in the approved mockup), to raise with Rassul.
- t_lqlayers is now 44 checks and t_lqhtf 42.

## 1.6.1 / LiqProfile 1.11.1 (2026-12-15 14:21 CT)
- Request: Rassul 14:21 "Yes" to "Should the regular liquidity rows be faint green for bids and faint red for offers instead of one
  grey-violet?" (review L13). Mockup: liquidity-layers-mockup v1.1 (outputs/lclayers2).
- Change: LiqProfile.cpp draws a regular row in LC_REG_G 0x16422A (side 1 = bid) or LC_REG_R 0x4E1E25 (side 0 = offer); text unchanged
  (LC_MUT). LC_REG (0x2F2A45) removed. No logic change (LiqColumnNodes 1.3.0, LiqColumnLogic unchanged).
- Versions: LQP_VERSION = lqp::VERSION = setVersion 1.11.1; LQC_HOST_VERSION 1.6.1 (+ line 2 literal for gex-build).
- Tests: t_lqlayers (bid row green under the offer row red; no old grey box), t_lqhtf / t_lqc_host version strings; full suite + MinGW.
