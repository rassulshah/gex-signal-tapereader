# Liquidity column 1.12.0 - put support / call resistance in the column (2026-12-18)

## Request (Rassul, CT)
- 18:36 "is it possible to have the put support and call resistance also in the liqudiity column profile  so i dont need another profile column .. show mockup"
- 18:37 "the idea is to only show the put suppor and call resistance.. so for example , if there is a breakout wave or a rly , i want  to know where the put support is .. etc..."
- 18:56 "make the cr and ps more compact and it can be justified on the left side of the liquidity profile.. show updated mockup"
- 19:01 "just keep PS and CR with the level on top and the ratio and number below"
- 19:05 "build"
- 19:15 "move the ratio to the left and make sure it and the ps and cr badges are aligne to the left , no black space .. update mockup"
- Mockup: outputs/optpb/liquidity-column-ps-cr-mockup.html (v4).

## What changed
- New ColOptLogic.h 1.0.0 (namespace lqo, SDK-free): PS = the strike inside the column's wave (origin .. extreme, up to 0.25 ATR past the extreme)
  with the most options volume added since the wave's extreme candle, at or below price; CR = the same above price. Same rule as the Limit
  Profile's PS / CR (OptVolLogic 1.1.0: ovl::added / pickStrike / sideRead).
- Each label: two lines, flush left in the column (x = column left + 2):
  - line 1: the PS (green) / CR (red) badge, then the level (market decimals);
  - line 2, starting under the badge: the pace ratio ("2.0x", options added in the last 5+ min vs the 5+ min before), then the contracts added
    since the extreme ("+175": puts for PS, calls for CR). The ratio is green / red when that side is Building (1.2x+ and 60%+ of the strike's
    new volume), grey otherwise.
- A label that would sit on an order-book row or on the other label steps away (CR up, PS down, up to 40 px) with a leader to its price; no
  room = not drawn (counted in the status).
- Data: lsFlexLevels\LRA-Dealer-<MKT>.csv (OVK / OVH / OVP rows), read at most every 3 s, only when its stamp changes, 2 MB cap. The contract
  offset is measured as lsOptionsProfile does (another month with no PRICE to measure = refused, nothing drawn). Newest grid 30+ min old =
  nothing drawn.
- 3-minute charts only; the 3-hour chart's column is unchanged. The Limit Profile (LiqProfile.cpp without LQP_COLUMN) is unchanged.
- Status file: new COLUMN_OPTIONS line (ColOptLogic version, CR / PS read, drawn / moved / hidden, file, strikes, grids, age, offset).
- No 1-ATR distance filter (the 18:2x proposal was not answered): PS / CR show wherever the strike is inside the wave.
- gex-build.bat: LiquidityColumn's line also lists ColOptLogic.h OptVolLogic.h DealerLogic.h.

## Tests
- tests_liqprofile/t_colopt.cpp (new, 24 pass): the logic, incl. his real ES file at 10:19 AM -> "PS 7350.00 1.2x +225 Building | CR 7360.00 0.8x +84".
- tests_liqprofile/t_colopt_host.cpp (new, 13 pass, ASan/UBSan, -Werror): PS 105 / CR 110 drawn flush left (badge and ratio at x 1502, level
  at 1526), Building ratio green, Steady grey, everything inside the slot, COLUMN_OPTIONS status, stale file (40 min) = nothing, another month
  without PRICE = refused.
- t_lqc_host 36, t_lqc_rows 38, t_lqlayers 41, t_lqp_host 9, t_lcslot 5: all pass.
- t_lqhtf: 7 of 42 fail - the same 7 fail on the PC's current (1.11.0) code: the 3-hour history test depends on the date (Friday evening);
  not caused by this change (the new code is off on the 3-hour chart).
- MinGW against the real irtsdk.h: LiquidityColumn 9 / LiqProfile 9 warnings, all misleading-indentation in other headers, = baseline; 0 errors.

## Not verified - needs his IRT
- The look on his charts (spacing next to the order-book rows) and the file read on his machine; check the status line COLUMN_OPTIONS after
  the restart.
