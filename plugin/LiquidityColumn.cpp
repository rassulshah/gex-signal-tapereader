// LiquidityColumn.cpp  --  Investor/RT RTX extension  lsLiquidityColumn  "Liquidity Profile (column)"  1.2.0  (2026-12-11)
// gex-build reads the version from this line:  p->setVersion("1.2.0")
//
// = LiqProfile.cpp + LQP_COLUMN (as lsSweepCobZig = SweepCob.cpp + SWC_ZIG). Rassul 2026-12-11 20:35 CT "right now i am only keeping the key
// levels and the liquidity column", 20:38 "i have removed liq profile and am using liquidity column seperately independently", 20:41 "go".
//   1.2.0 (2026-12-11 21:32 CT Rassul "yes", mockup v0.3, add-ons "Feed the Levels Read, Nightly scoring and tuning, Letters on target and
//          level nodes"): ROWS for the pullback, target and level liquidity at their prices (purple / purple / green bids, red offers), each
//          with the lots resting now and since when ("20 · 7:59 PM"; hollow "0 · left 8:40 PM" = gone), during a touch the lots filled /
//          pulled so far (white outline, "20F 5P · 3 left"), after it the letter (A / H / B / P / ?) with the frozen ratio ("A 4.4x", "20F 5P · 8 new");
//          the level strip's engine runs here too (the level rows; LRA_PFQ_ for the Levels Read, no strip drawn); the LPoc history for Price
//          Wave's TLpoc (LRA_LPC_, Price Wave 1.90.0+); event lines for the nightly (lsFlexLevels\LiquidityColumn\*-events.csv). Width 210 px.
//   1.1.0: the column is ON ITS OWN - its own order-by-order feed (DEPTH_BY_ORDER), the same big-order tracker, saved order files
//          (lsFlexLevels\LiqProfile\<root>-<contract>-<spb>-<yyyymmdd>.csv, shared with lsLiqProfile: one writer per file across both),
//          profile, traces and LPoc as lsLiqProfile 1.6.1, for the latest Rly / Cob (Price Wave's, else the latest Block Profile drawing).
//          On the chart only the column, in the slot the Limit Profile (2.94.0+) reserves left of the Options Profile: no boxes on the
//          candles, no level strip. It also publishes the wave for the Levels Read (LRA_PFP_). Crash guard: LiqProfile\_opening-col-*.txt.
//          Status: lsFlexLevels\LiquidityColumn.status-<root>-<spb>.txt.
//   1.0.0 (2026-12-11 19:08 "go", installed 20:20): a reader of lsLiqProfile's record (needed the Liq Profile on the chart) - replaced.
// ADD it to the PRICE pane of a chart with the Limit Profile. No settings. Never touches orders.
#define LQP_COLUMN 1
#define LQC_HOST_VERSION "1.2.0"
#include "LiqProfile.cpp"
