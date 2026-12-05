# Limit Profile 2.86.0 + Price Wave 1.39.0 - the Pullback Read (2026-12-04)

Rassul 2026-12-04 CT: 19:19 "once price touches the poc level +.2 atr you can stop extending it as well as if there is another rly or cob or
after 1 hr"; 20:16 "ok show change"; 20:18 "lets keep the lmt change and move limits behind opt vol"; 20:20-20:32 the two boxes ("the first box
will be describing the limit and the second box will be describing the options activity", "put the verdict on the top", "for options, put
resistance on top and support below", "get rid of line 3 options"); 20:35 "lets go with 1 and 2 to help identify if it is put support and
traders defending by measuring the building of put support as price comes to it"; 20:58 "you can remove the option support and resistance text
from the price chart"; 21:00 "add PS and CR to the opt vol and opt since cob columns"; 21:01 "put it in green and red"; 21:02 "build all".
Mockup: claude.ai/artifact/N5dsKA1ufQ3xgqf9wifq9r (cob-steps.html v24).

## What changed
- lsLimitProfile 2.86.0 (DealerProfile.cpp):
  - Columns: LMT CHANGE | OPT SINCE HI (LO) | OPT VOL | LIMITS (was Lmt since Rly | Opt since Rly | Limits | Opt Vol).
  - LMT CHANGE (LimitColLogic 1.1.0): the last CLOSED candle, per row (screen rows like the other columns): the resting size at its end minus
    its start, fills added back (= added - pulled); per row the bigger side; green bids / red offers added (+), grey pulled (-), "F72" amber =
    lots filled there. Snapshots of every resting order (no 30 s rule) + the cumulative fills per tick at each candle start. Needs one full
    candle after IRT starts (header "Lmt change -" until then).
  - PS / CR (OptVolLogic 1.1.0): the biggest strike ADDED since the Rly / Cob extreme inside the wave at / below price (PS, green badge) and
    above it (CR, red badge), in both options columns; dashed green / red lines from the extreme candle to the last candle, no text.
  - LIMITS box (PullbackReadLogic 1.0.0): header "Limits · buy zone 7400-03 testing · 10:27 AM" (the zone = Price Wave's P with the PS strike
    when within 0.5 ATR; sell zone for a bearish Rly / Cob); line 1 the verdict (Buyers in control / Sellers in control / Buyers holding /
    Balanced), line 2 buyers, line 3 sellers - Light / Moderate / Big vs the normal biggest added row (median of the 10 candles before the
    extreme; the last candles when fewer than 3 are known).
  - OPTIONS box: line 1 Call resistance, line 2 Put support: "+1,451 calls since the high (90%) · 5.7x pace · Building"; pace = calls / puts per
    minute over the last 5+ min of grids vs the 5+ min before; Building = 1.2x+ and 60%+ on that side, Fading under 0.8x, else Steady.
  - Boxes bottom centre of the candles, side by side (up to 460 px each), above the Cob box (LRA_CBB_) when it is under them.
  - One record per closed candle: lsFlexLevels\LimitProfile-PBR-<MKT>.csv (session, CT minute, dir, verdict colour, buyers line, sellers
    line, PS, CR, PS line, CR line, zone) - for the nightly scoring. Status line PULLBACK_READ.
- lsSweepCobZig / lsSweepCob 1.39.0 (SweepCobLogic.h): the P line ends at the first candle that touches P +- 0.2 ATR(13) (Wilder), closes
  through P, or comes 1 hour after the wave's end candle (a newer Rly / Cob already replaced the profile); LRA_WPC_ shares P.
- dealer_irt.py (file 2.5 + OVP rows): an OVP row (the puts part) right after each OVH row; older plugins ignore it.

## Tests
- tests_lqz/t_ovp.cpp (ES Dec 2 grids 9:08-10:26): PS 7400 +553 / CR 7425 +1,617; 10:27 read +403 puts 73% 1.7x Building, +1,451 calls 90%
  5.7x Building; 10:21 0.8x Steady; 10:15 1.1x Steady; malformed / unmatched OVP never fatal. 18 passed.
- tests_lqz/t_pbr.cpp (ES Dec 2 Lmt change per candle from the MBO store): 10:27 "Buyers in control", "Moderate buyers accumulating (1.1x)
  at 7404-05 (+281, 30 filled)", "Light sellers pulling (0.6x) at 7408-09 (-149)"; 10:24 "Sellers in control", "Moderate sellers stacking
  (1.3x) at 7410-11 (+313)"; snapshot diff; zone; 12-hour time; wrap. 15 passed.
- t_lmc 10 / t_ovl 18 (unchanged results), t_wpoc + the new end rules (touch, close, hour, ATR, LRA_WPC_ text) passed; ASan / UBSan -Werror.
- t_swc (1 fail) / t_tune (4 fails): the same failures as before this change (checked against the unchanged header).
- MinGW -fsyntax-only against the real irtsdk.h: no new warnings in DealerProfile.cpp / SweepCob*.cpp (the irtsdk.h RT_LONG errors are the SDK's).
- test_ovol_rows.py: 3 passed.

## Not verified - needs his IRT
- The MSVC build (out\LimitProfile.compile.txt, SweepCobZig.compile.txt) and the look on his charts in 2+ markets: box room left of the
  columns, the Cob box offset, the PS / CR badges in narrow bars, the dashed lines.
- The Lmt change column only from the first full candle after IRT starts (no historical order-by-order data in IRT).
- No host test on the mock SDK for these draws (DealerProfile.cpp has no mock harness in the repo) - checked by the logic tests above.
