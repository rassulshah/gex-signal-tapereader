# Limit Profile 2.95.0 / LevelsColumn 1.2.0 - session levels first in a merged Key Levels row (2026-12-18)

## Request
- Rassul 08:45 CT (GC 3-minute picture: RS box "Cob ONL 7:48 AM", the Key Levels column with no ONL) "the cob says overnight low , but the levels profile doesn't show it"

## Why it was missing
- LRA-KeyLevels-GC.csv had ONL/LonLO 3661.0 and PWL 3662.3. The Key Levels column puts levels within max(2 ticks, 0.3 ATR) on one row (1.3 points apart here).
- The row's chips were in price order (PWL, then ONL/LonLO), and the column drops the last chips that do not fit its width: GC's status said "chips cut 1". ONL/LonLO was the one cut.

## Change
- LevelsColumn.h 1.2.0: inside a row the KEY chips follow his level order (as Price Wave / Stop Spike rank them): ON, London, Asia, prior hour, then prior day, prior full session, weeks, then the rest (Open ...). A chip ranks by its best name ("PFH/PDH" = PD). Same rank = price order as before. Volume and gamma chips stay after the key chips.
- The row sits at its first chip's price (now ONL 3661.0); the chip cut for room is the later one (PWL).
- DealerProfile.cpp / LimitProfile.cpp: version 2.95.0 (no other change).

## Tests
- tests_lvc/test_levelscolumn.cpp 34 pass (+6): his GC 8:45 levels -> [ONL/LonLO | PWL] at 3661.0, [PhrL | Open], [PDL | VAL] unchanged; the full order ON, London, Asia, prior hour, PD, PF, PW.
- MinGW (real irtsdk.h) LimitProfile.cpp: 0 errors, the same 10 warnings as 2.94.0.
- Not run: the old test_dealerprofile_* host tests (need the tests_dp290 data, not in the cloud copy). Not verified on his chart: needs his IRT restart.
- DealerProfileSettings.h PLUGIN_VERSION 2.94.0 -> 2.95.0 (no settings change). The settings contract pins the setVersion literal to it: the 2.95.0 commit at 8:46 failed the contract ("setVersion literal must be setVersion("2.94.0")") and held every build from 8:52 to 8:56 CT, until this file was committed (contract PASS 49853 checks at 8:56). Lesson: a Limit Profile version bump also bumps DealerProfileSettings.h.
