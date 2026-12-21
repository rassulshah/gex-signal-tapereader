# Column widths 150 + 150 — LiquidityColumn 1.13.0 and Limit Profile 2.96.0 (2026-12-20)

## Requests (Rassul, CT)
- 2026-12-20 "what is the current size of the liquidity column and the levels profile" → "can both be the same and be around 150 each ?  adjust the lqiudity and levels badges as needed.  show mockup" (mockup column-widths v2, outputs/colw/).
- 22:28 "now PS and CR should only be in the options profile".
- 22:29 "also , did you reduce the size of the liqudity column yet ?"

## What changed
- **lsLiquidityColumn 1.13.0** (LiquidityColumn.cpp + LiqProfile.cpp, engine LiqProfile 1.15.0 unchanged):
  - The column asks the Limit Profile for 150 px (was 210). On a 3-hour chart its own space is 150 + 16 + 140 = 306 px (was 366).
  - No PS / CR labels in the column, and the dealer file is no longer read here (`LQC_OPT_ON = false`, one switch). Status `COLUMN_OPTIONS,off (...)`.
  - The time inside a row drops AM / PM ("40 · 11:45"); the header keeps it. Draw only — `lqn::inside` (records, nightly, mockup) unchanged.
  - The bars scale to the narrower room automatically (W − 70 = 80 px); the "LPoc · TgPoc" header already takes two lines when one line does not fit.
- **lsLimitProfile 2.96.0** (DealerProfile.cpp, LimitProfile.cpp, DealerProfileSettings.h — no settings change):
  - The Key Levels column is 150 px (`DP_KEYS_RW` 170 → 150). Published Levels width with all three slots: 150 + 130 + 240 + 92 = 612 (was 632); with the 150 px Liquidity column it is 150 + 150 + 240 + 92 = 632.
  - A row that does not fit says so: dropped chips put "+" on the last name kept, and a merged chip ("ONL/LonLO/AsiaL/PhrL", levels at one price) is cut name by name from the end ("ONL/LonLO+"). Before, a long merged name pushed the price past the column's edge. Status `KEYS_COLUMN ... merged names cut to + N`.

## Tests (Linux, ASan / UBSan)
- tests_liqprofile: t_lqc_host 36/0, t_colopt_host 10/0 (rewritten: no PS / CR, no dealer read, status off), t_lqhtf 42/0 (306 px), t_lqlayers 41/0, t_lqc_rows 38/0 (no AM / PM inside a row), t_lcslot 5/0, t_lqp_host 9/0, t_colopt 24/0, t_lqn 76/0, t_tgpoc 17/0.
- test_dealerprofile_2960.cpp (new, from 2940): 18/0 — widths 612 / 482, the slots, two charts, and scene 6 (merged row cut to "ONL/LonLO+", the price inside the column).
- MinGW -fsyntax-only against the real irtsdk.h: LiquidityColumn.cpp and LimitProfile.cpp — 0 errors, the same 9 / 10 old warnings as before the change.

## Not verified — needs his IRT
- The look at 150 px on his charts (row text fit with real lot counts, the two-line header).
