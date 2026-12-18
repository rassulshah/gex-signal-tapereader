# lsLiquidityColumn 1.11.0 (LiqColumnNodes 1.4.0, engine LiqProfile 1.15.0) - only liquidity still in play (2026-12-18)

## Requests (CT)
- 08:17 (CL 3-minute picture, the Liquidity column circled) "i want to make the liquidy profile filtered more so it is more actionable, it should only display pullback target (1.68)  and level liqudiity , but this looks noisy"
- 08:24 (NQ picture) "regarding the lqiduity profile , i think the broken lqiudity and pulled liquidity , bascially liquidity that is no longer in play is what is also creating noise"
- Mockup liquidity-in-play-mockup v1.0 (outputs/lqinplay); 10:5x "Commit it".

## Change
- lqn::inPlay(row): big orders rest in the row now (rest.lots > 0) and its letter is not B (broke), P (pulled) or ? (no feed). Live rows, a row being tested with lots left and a held row (A / H) with orders still there stay.
- drawColumn draws only rows in play; the bars scale to the rows drawn. Hidden: B / P / ? rows and rows whose orders all left ("0 left", "pulled", "filled", "gone"). Status COLUMN_LPOC "... not in play (hidden) N".
- Unchanged: the header (Up / Down, broken, LPoc, TgPoc) and its lines, the rows themselves, the event lines, the nightly, the LRA_LQB_ post for Session Candles.
- NQ 8:24 AM: 6 rows -> 3 (the two targets 3.8x / LHI 1.8x and LLO 2.6x).

## Tests
- t_lqn 76 (+12 inPlay), t_lqc_rows 38 (+5: B / P / pulled-level rows hidden, a live level row drawn, the held row still drawn, the counter), version strings in t_lqc_host / t_lqlayers / t_lqhtf.
- Suite: t_lcslot, t_lqc, t_lqc_host, t_lqc_rows, t_lqlayers, t_lqload, t_lqn, t_lqp, t_lqp_host, t_lqp_review, t_lvq, t_review140, t_review_lvq, t_tgpoc pass. t_lqhtf: 7 history checks fail on today's date with the old code too (not this change).
- MinGW (real irtsdk.h): LiquidityColumn / LiqProfile 0 errors, the same 8 warnings as before.
- Not verified on his chart: needs his IRT restart.
