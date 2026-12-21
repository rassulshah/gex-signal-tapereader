# lsOptionsProfile 2.0.0 - the Options profile on the LEFT (2026-12-20)

Rassul 2026-12-20: 12:34 CT "im thinking of having a seperate options profile on the left side of the chart that will have the CR and PS bades
and info"; 15:38 "the mixed colors bright and dim doesnt' make sense , just use one color t zone needs to be tigher"; 15:41 "extend zone";
15:54 "just remove we will just keep it simple"; 15:57 "A. keep as is"; 16:05 "switch to Max OI ... just use Vol>OI"; 16:07 "split the volume
green bar by oi number in dark green"; 16:10 "mOI and V>Oi", "mG"; 16:14 "regarding put support it looks valid position"; 17:35 "can you build
the option profile we have so far ?". Mockup: put-support-options.html (View 1).

## What it draws (OptLeftLogic.h 1.0.0, OptionsProfile.cpp 2.0.0)
- A 190 px column at the price pane's LEFT edge, under the IRT title row, for Price Wave's newest Rly / Cob / BO (LRA_PBX_; else LRA_PBA_).
- Header "Options" / "since <the wave's extreme, h:mm AM>".
- A row per strike inside the wave (+0.25 ATR): calls bar above (dark red = open interest, red = traded today), puts bar below (dark green = OI,
  green = traded today), one scale; the number = put interest (OI + today) in an up wave, call interest in a down wave.
- Tags (2 at most): mOI, V>OI, mG. Badges: up wave PS = strongest put interest at / below price, CR = most calls added since the extreme above
  price (5+); down wave mirrored.
- The ZONE on the chart: up wave PS .. PS + 0.5 ATR (green, translucent), down wave CR - 0.5 ATR .. CR (red), from the extreme candle to the last
  candle or the first close through it; the other badge's line along it; its price range at the right end.
- Nothing on the HOD / LOD table (LRA_HLB_, TableWatch): the column's ground, header, rows, zone and lines are cut around it.
- MenthorQ data 30+ min old or nothing to show: only the header with the reason (no tall empty panel).
- The 1.x right-side Opt Vol / 30m columns are gone (no LRA_OPW_ slot request).

## Data
lsFlexLevels\LRA-Dealer-<MKT>.csv: OVK / OVH / OVP (unchanged) + dealer_irt file rows 2.6: OVOP / OVOC / OVG = the newest grid's put / call open
interest and net GEX per strike (older readers ignore them). analytics/lra/dealer_irt.py ovol_rows(); test_ovol_rows.py test_oi_gex_rows.

## Tests
- tests_optprofile/t_olp.cpp 38/38 (GC 12/18 10:46 AM example: PS 3660, CR 3670, mOI 3660, V>OI 3660 / 3655, mG 3670, zone 3660.0 - 3661.9;
  a down wave; offset; stale / all-zero OI; zone end; layout, dense rows, HOD / LOD keep-out).
- test_ovol_rows.py 4/4 (+ an all-NaN OI column writes no row).
- MinGW syntax check against the real irtsdk.h: 0 errors, 0 warnings.
- Independent review (2026-12-20): no severe findings; fixed: the keep-out uses LRA_HLB_ for the whole column, short ground without data,
  dense rows (one tag under 26 px, text on key rows only under 14 px), an all-zero OI snapshot = no OI, the zone clamped under the title row,
  closes read from the extreme only, LRA_PFO_ no longer cleared every 10 s.
- Not verified on his IRT yet: add the indicator once to each 3-minute price pane (it was removed from the charts on 12-11).

## lsOptionsProfile 2.0.1 / OptLeftLogic 1.0.1 (2026-12-20 22:31 CT)
Rassul 22:31: "can you make the put support more transparent and you dont need to place the putsupport price range label on top of the putsupport".
- The zone fill is now 30% of the badge colour (C_ZONE_PUT 0x0A3B1C, C_ZONE_CALL 0x481414), still drawn translucent, so the candles show through; the key edge line (PS at the bottom of an up-wave zone, CR at the top of a down-wave zone) stays full colour.
- The "low - high" price label above / below the zone is removed.
- Tests: tests_optprofile/t_olp (version + zone colours). Small change: no separate review agent.
