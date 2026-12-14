# lsLiquidityColumn 1.4.0 / LiqProfile engine 1.9.0 / LiqColumnNodes 1.2.0 / LiqColumnLogic 1.1.0 / lra.liqcol_score 1.2.0 (2026-12-13)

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
