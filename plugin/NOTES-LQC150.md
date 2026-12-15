# lsLiquidityColumn 1.5.0 / LiqProfile engine 1.10.0 (2026-12-15) - the Liquidity column on the 3-hour chart

Rassul 2026-12-15 06:05 CT: "the next thing is to build the liqudity profile for the htf , what do you recommend and chang you show mockup .
obvioulsy since this is a htf there will be adjustments"; 06:06 "build , but first show mockup and lets see how we can find liquidity"; 06:14
"add the zig zag wave"; his choices "Full build (Recommended)" and "Its own space at the right (Recommended)"; 06:42 "show me the lpoc and which
profile is the liquidty profile is best to use" (answer: peak lots, an order counted after 5 minutes at its price); 06:50 "remember to build the
target liquidity also , so you need to have both the pullback and the target liquidity". Mockup: htf-liquidity-mockup.html (outputs htflq1).

## What changed
- The same lsLiquidityColumn, added to a 3-hour price pane, draws the 3-hour wave's liquidity: the pullback boxes (12 from the origin to the
  extreme, the LPoc), the TARGET boxes (8 past the extreme, the TgPoc) and the level rows, as on the 3-minute chart. The wave comes from
  Price Wave HTF 1.99.2 (LRA_PBA_ of the 3-hour chart: the newest Rly / Cob or wave over 3 ATR).
- 3-hour rules (lqp::HTF_SPB 10800): an order counts in a box once it rested 5 minutes at its price (HTF_BOX_S 300, every session; the
  3-minute chart keeps 30 s / the nightly's per-session value) and the boxes are measured against their own average only (the 3-minute
  normal-box norms are 0 on the 3-hour chart: they were measured on 3-minute pullbacks).
- History (LiqProfile::htfHistory, once when the chart is keyed): its own day files first; for the minutes they do not cover, the nightly's
  full order data <root>-<contract>-mbo-<yyyymmdd>.csv (lra.liq_history), then IRT's 3-minute recordings <root>-<contract>-180-<yyyymmdd>.csv,
  7 days back. A piece is cut to the uncovered minutes (lqp::clipSeg, `since` kept), fills / pulls / gone lines only in uncovered minutes, so
  nothing is counted twice; pieces that never rested 5 minutes are skipped.
- Its own space: with no Limit Profile slot (LRA_LCR_), the column asks IRT for a right margin (OPT_RIGHT_MARGIN, in pixels as the SDK
  says - live IRT reads 414 = the measured gap) of 210 + 16 + 140 px (room for Price Wave HTF's key-level labels right of the last candle) and
  draws in [price axis - 210, price axis]; "making room..." until the gap is there. A Limit Profile slot wins (the margin is not asked); another
  indicator's right-side column on the chart (Delta Profile, Limit Profile levels / dealer ...) = the column stands down ("no room: ..."). The
  3-minute chart is unchanged.
- Status: COLUMN_HTF,history <n> full-data day files (<pieces>), <n> 3-minute recordings (<pieces>),box rest 300 s,own space asked ...

## lra.liq_history 1.0.1 (nightly, from liqcol_score 1.3.0, after the scoring)
- Every night it writes <root>-<contract>-mbo-<yyyymmdd>.csv into lsFlexLevels\LiqProfile from the MBO store (raw table): the big orders
  (the market's big size per session, LRA-LiqProfile-<MKT>.csv) as pieces S|t0|t1|side|px|lots|since once they rested 5 min at their price,
  F fills, Q cancels of orders that had rested 5 min (a fill's own removal is never a pull; a re-price is not a pull), H every covered minute,
  V version. Events of one order at one time are ordered add, fill, modify, cancel; each order is followed within its session (an order with
  no later event rests to its session's end). One contract per export (the newest session's). A day file is rewritten only when its sessions
  changed and never with fewer covered minutes; atomic writes; manifest data/liqcol/liq_history.json; old files kept. Time limit: what is
  left of the part's 300 s after the scoring; markets not started wait for the next night.
- The store keeps full order detail for about the last 3 sessions, so the history reaches back that far (plus IRT's own recordings).

## Independent review (2026-12-15) and what was done from it
- H1 a full fill was written as a fill AND a pull; H2 pulls of orders that never rested (1-second flickers) -> liq_history 1.0.1 (above).
- H3 live IRT gives no OPT_PIXELS_PER_BAR, so the margin was never set -> pixels (the SDK), the bar width from getPixelsPerBar() while drawing;
  the test mock now fails OPT_PIXELS_PER_BAR like live IRT.
- H4 the column switched from a Rly to the Rly's own pullback once that grew past 3 ATR -> Price Wave HTF posts the newest Rly / Cob while its
  pullback runs; a wave over 3 ATR only after that, complete, never the forming one (Price Wave 1.99.2 notes).
- M1 a day file shrank when the store dropped its oldest session; M3 an order with no later event "rested" to the store's end across sessions;
  M4 no time limit -> fixed (liq_history 1.0.1). M2 the own space covered Price Wave HTF's labels / another column -> room for the labels, stand
  down for another column. Low: rows' "resting now" on the 3-hour chart uses the 5-minute rest as the boxes; an invalid LRA_LCR_ is no slot.
- Second independent review of the fixes (2026-12-15): H1 / H2 / M1-M4 confirmed fixed. Done from it: (H3b) the margin is set from preCalc
  (the SDK: setChartOption only in parmsApply / pre-calc calls - as the Limit Profile / Delta Profile do; still tried from calc, a refused
  set retried by the next preCalc; the mock now refuses it outside preCalc); (H4b, Price Wave 1.99.2) a break past the Rly's extreme keeps
  the Rly posted, never its own pullback; liq_history: the exchange's evening restatement (a re-add at the same price) keeps the rest time,
  the manifest carries the version; applyMargin no longer re-checks LRA_LCR_ (drawColumn's in-pane check decides).

## Tests
- tests_liqprofile/t_lqhtf.cpp 39: clipSeg, the three sources merged by minute coverage, the 5-minute skip, fills, coverage, box rest 300,
  norms 0, the pullback AND target boxes on the 3-hour chart (a 40-lot bid under the low = a 1.5x+ target box and row), no TgPoc once the
  order left, own space 1768-1978, the margin 366 px asked once (no OPT_PIXELS_PER_BAR, bar width from getPixelsPerBar), the 5-minute rest
  for "resting now", the margin set from preCalc (calc refused), making room, the Limit Profile slot case, an invalid slot, standing down for a Delta Profile column, the 3-minute chart
  unchanged, versions.
- Regression: t_lqc_host 36, t_lqn 64, t_lqload 5, t_lqp_host 9, t_lqc_rows 33, t_lcslot 5, t_tgpoc 17, t_review140 11, t_lqc 141, t_lqp 149,
  t_lqp_review 45, t_lvq 38, t_review_lvq 2. lra: test_liq_history 7 (+ the reviewers' 6 probes pass), test_liqcol_score + test_liqcol_norm 23.
- MinGW (real irtsdk.h): 0 errors; the same style warnings as before (shared headers).

## Not verified until his IRT restart
- The column on his live 3-hour charts: he adds lsLiquidityColumn to each 3-hour price pane (Price Wave HTF must be on it).
- The full-order-data export on the real store (heavy queries timed out through the tool during the day; it runs on the PC at night).
