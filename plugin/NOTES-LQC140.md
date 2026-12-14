# lsLiquidityColumn 1.4.0 -> 1.4.1 / LiqProfile engine 1.9.0 -> 1.9.1 / LiqColumnNodes 1.2.0 -> 1.2.1 / LiqColumnLogic 1.1.0 / lra.liqcol_score 1.2.0 (2026-12-13)

## Requests (Rassul, Sun 2026-12-13 CT)
- 19:22 "no pullback liquidity is being identified" (ES / NQ screenshot)
- 19:26 "also look at the nq target lqiudiity .. i dont see the amount of lots"
- 19:36 "wasn't it 30 seconds ?" - 19:37 "what should be the solution ?" - 19:39 "go" (box minimum 30 s, labels keep the lots that left and say how, the nightly judges 30 s vs 2 min per market and session)
- 19:41 "can you check if the nq is showing the correct values, showing only 3 filled ?" (checked: correct - one 3-lot bid at 26705.25, filled 1+1+1 at 7:37:17 PM)
- 19:42 "how can this be 3.4 x" - 19:4x "ok" on "measure every box against a normal box for that market and session ... unless they're the biggest in the zone"
- 19:45 "shouldn't it just be lots , why do you multiply it by seconds ?" -> his pick "Peak lots"
- 19:55 "did yo uimplement the 80% retracement rule to look higher if the lpoc is 80% retracement or more" (his 2026-12-12 rule, never built) - 20:00 "no just lpoc" (not Price Wave's volume P)

## What changed
- **Box size = PEAK LOTS** (LiqProfileLogic 1.9.0): the most lots of big orders resting in a box at one time (lqp::PeakAcc; an end at the same second as a start first, so one order's size change never counts twice). An order counts once it rested MIN_BOX_S (30 s, never under MIN_REST_S) at its price. Was lots x seconds with a 1-big-order x 2-min minimum. Pullback boxes, target boxes, each box's busiest price (the LPoc) and the TgPoc's per-price pick.
- **Normal box**: ratio = box / max(zone average, the normal box of that market and session) - Tracker::normPb* / normTg*, from LRA-LiqColumn-<MKT>.csv NORM_PB / NORM_PB_ASIA / NORM_PB_LON / NORM_TG / NORM_TG_ASIA / NORM_TG_LON (lra.liqcol_score 1.2.0); none = the zone average alone (as before). The LRA_LCD_ record gets a 13th field `norm` only when there is one (a 12-field record still decodes).
- **The biggest box is always shown** (Profile::big / Targets::big / lqc::View::big: most peak lots, at least one big order, a tie nearer the origin / extreme), under 1.5x too, and latched (latchOne force) so it gets its letter when price tests it. It does not count as "highlighted" for the LPoc.
- **LPoc 80% rule** (LiqColumnLogic 1.1.0, column only): an LPoc deeper than the 80% retracement moves to the next highlighted box higher in the lower half (its busiest price or the box above's), at or below the 50%; none = it stays. Status: "(80% rule: moved up from X)".
- **Tested box whose lots left before price got there** (20:42 "explain the empty node that says 8.0", 20:44 "ok"): "0F 0P · 30 pulled 8:12 PM" instead of "0F 0P · 0 left".
- **How lots left** (LiqColumnNodes 1.2.0): a row whose orders all left says "40 pulled 7:21 PM", "15 filled 7:23 PM", "10F 5P · 7:23 PM" or "15 gone 7:23 PM" (traded through, nothing heard) instead of "0 · left 7:21 PM" - restIn chains each order's pieces back (same price, same since) for its biggest size and when it began to shrink (tA); fills from tA to 120 s after it left, pulls from tA to the moment it left.
- **Box rest per session**: MIN_BOX_S / MIN_BOX_S_ASIA / MIN_BOX_S_LON (5..600 s) in LRA-LiqColumn-<MKT>.csv (the column host sets Tracker::boxS*).
- **Status**: BIG_ORDERS "in a box (peak lots) after N s"; TOOL / TARGETS "peak lots ..., divisor X (normal Y | zone average)"; COLUMN_WAVE "minBox N lots, box size = peak lots, normal box ..."; COLUMN_LPOC the 80% move.
- **Nightly** (lra.liqcol_norm, called by lra.liqcol_score 1.2.0): rebuilds the same boxes from the column's day files for every Rly / Cob (Price Wave's TEST rows + the column's own LP / TG event lines), normal = median zone average of the last 20 sessions (8+ waves per session part); the box rest 30 / 60 / 120 s judged on the biggest box held vs broke (both halves, 20+ each, 5 points); writes the keys above into LRA-LiqColumn-<MKT>.csv (only when they change).

## Real data (the engine replayed on tonight's day files)
- NQ Rly 26690 -> 26818.5 at 7:41 PM: old = one box 3.4x; new = 4 boxes (26705.25 "3 filled 7:37 PM", 26720 "3 pulled 7:34 PM", 26739.75/26740, 26749.25), LPoc 26705.25 -> 26720 by the 80% rule.
- ES Cob 7185.75 -> 7161.5 at 8:18 PM: old = nothing; new = 7179.75-7181.75 8.0x "30 pulled 8:12 PM", LPoc 7180.
- ES Rly 7167 -> 7185.5 (7:17 PM): the 15 / 20-lot bids at 7182 / 7180 sat ABOVE the 38% zone line (7179.25) - outside the pullback zone by design, not shown either way.
- Normals: ES / NQ have 1-2 recorded waves per session part so far (day files since Dec 9): "none yet" for several nights; the zone average until then.

## Independent review (20:2x CT) - fixed
- H1 the column file (normals / box rest) is read BEFORE the first profile pass (a box touched on load latched at the zone average).
- H2 a re-key (contract roll / bar size / tick) re-reads the column file (the new Tracker had lost the normals).
- H3 a session without its own NORM_* / MIN_BOX_S_* key = none / 30 s - never the day session's value (C++ and the nightly agree).
- H4 the nightly reads only the newest 45 day files per contract and binary-searches the pieces (0.13 s for ES + NQ).
- M5 the Levels Read (LRA_PFP_) still gets 1.5x+ boxes only (a forced biggest box under 1.5x stays out); lsLiqProfile draws the biggest box too.
- M6 a box with real size never reads 0.0x (0.1x floor), so the biggest box (by its lots) is shown and latched the same way everywhere.
- M7 nightly parity: the pullback window ends at the END of the candle through the origin, the target window at the START of the first candle through the origin or past the extreme, each order's rest by its own session, never under 30 s.
- M8 a re-sent NEW with an old stamp never moves an order's clock back (a restart could double a peak).
- L11 the 80% rule takes the first higher pick no deeper than 80% (else the first shallower one); L12 identical day-file lines are kept (two orders); L13 a hand-set rest off the grid is kept; "gone" instead of "left" for lots that traded through.
- Open (LOW): two orders at one price placed in the same second can share a chain in the row text; only the orders that left in the last second are counted in "how they left"; build() costs ~4 ms on a 3-day unfrozen drawing (the history back-fill keeps its 15 ms budget).

## Tests
- tests_liqprofile: t_lqp 131, t_lqc 141 (parity with the volume P before the 80% rule: 19,160 / 19,160; 7,164 LPocs moved), t_lqn 53, t_lqc_host 36, t_lqc_rows 33, t_lqp_review 42, t_lvq 38, t_tgpoc 17, t_review140 11, t_lqp_host 9 - all pass under ASan / UBSan -Werror.
- MinGW against the real irtsdk.h: LiqProfile.cpp / LiquidityColumn.cpp 0 errors; the same 8 pre-existing SweepCobLogic.h indentation warnings as 1.8.0.
- lra: test_liqcol_norm 11, test_liqcol_score 12 pass; a dry run on the real ES / NQ files leaves LRA-LiqColumn-<MKT>.csv unchanged (no normals yet).

## Not verified - needs his IRT
- The column on the live charts after the install (ChartView / status check), a box shown under 1.5x when a normal is in force (no normal yet), the latch of a forced biggest box on a live test.
- The level strip / level rows are unchanged (still lots x seconds).

## 1.4.1 / engine 1.9.1 / LiqColumnNodes 1.2.1 (21:1x CT, after the first restart)
- 21:12 "explain the nodes": ES "P 3.2x" (7175.75-7177.75) was lettered by price crossing the box at 8:21 PM - 26 minutes before the 20-lot offer
  that made the box existed (8:47 PM). A box is now judged only from when its first big order started counting (Profile::first / Targets::first,
  the host passes max(window start, first) to latchOne). Pre-existing since the column started (1.6.0); visible now that more boxes show.
- 21:15 "how come no liquidity": HG rows read "8 gone 8:59 PM" / "14 gone 8:59 PM" - 8:59 PM was the IRT unload for the install, not the orders
  leaving. Orders reloaded after a restart (not yet heard of again) now count as resting in the row text until heard of or dropped (10 min).
- GC at 9:15 PM: the Cob ended 9:09 PM and IRT was closed 9:04-9:14 ("MBO 17% of pullback"): no 6+ lot offer rested in its zone - correct.
- Tests: t_lqp 136 (the 8:21-before-8:47 case: old start -> P, new start -> no letter, then a real later test -> H), t_lqn 55 (the reloaded
  order resting; dropped -> gone), all suites pass; MinGW 0 errors (the same 8 SweepCobLogic.h warnings).
- (1.2.1 / 1.9.1, 21:22 CT) The lots-that-left text now looks back to the wave's window start (at most 12 h), not just the last hour: ES H box
  read "30 pulled 8:12 PM" until 9:12, then "0F 0P - 0 left" (his 21:20 screenshot). lqn::leftFrom(now, w0); t_lqn +3 checks (58).
- (1.2.1 / 1.9.1, 21:50 CT, after the independent review of the patch) The review found the reload fix only lasted 10 min: an order taken back after
  a restart and never heard of again is dropped (UNCONF_S) and the row read "gone 8:59 PM" again. Now every such order's end is marked
  (lqp::Gone): heard of then filled / pulled / moved / traded through before resting again -> "47 pulled 9:15 PM" / "47 filled ..." / "47 gone
  9:16 PM" (recorded as G lines); never heard of -> "47 unseen since 8:59 PM" (rebuilt from the O lines at each load, never recorded twice).
  Review M1: a box's test now starts when the box first held enough to be shown (min(peak, 1.5x the divisor)), not at an earlier small order.
  Review M2: PULL_CAP 20000 -> 100000. Review L: restIn's last-piece search walks back from now (was a forward scan). Kept: same-candle touch
  (bars cannot order a dip inside the candle the order came in); a book re-sent under new order ids would double count for up to 10 min.
  Tests: t_lqp 149, t_lqn 64, t_lqc_rows 33, all suites pass; MinGW 0 errors (the same 8 SweepCobLogic.h warnings).
- (1.2.1 / 1.9.1, 22:05 CT, the review's re-check) H: a test already under way keeps its own start (the box's start can move later as lots
  stack - it was left undecided); M: a reloaded order that rested again is a normal order (pieceR clears its reload marks - a same-second fill
  then cancel made a wrong "10 filled"); M: only the LAST unload's open orders are taken back (an order saved before the last load and not
  saved again ended in that session - a second restart within 30 min brought it back as resting; 5 s slack for a V line written in the unload's
  own flush). Tests: t_lqp_review 45, new t_lqload 4 - each new check fails with its fix taken out; all suites pass; MinGW 0 errors.
  Review LOW (final check): the open orders from both day files loaded at a key are read first and taken back once (readDay / reopenAll), so
  a second restart across midnight sees the first reload's V line in the new day's file. t_lqload 5 checks. The final check: no HIGH / MEDIUM.
