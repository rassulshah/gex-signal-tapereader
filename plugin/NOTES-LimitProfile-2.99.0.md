# Limit Profile 2.99.0 - one PS and one CR on the Levels Profile (2026-12-22)
Rassul 09:28 CT "also why are there 2 put supports ?", 09:29 "there should be 1 put support and 1 cr and then they are mentioned in the read on top".
- KeyOptLogic.h 1.2.0 kol::walls: PS = the strike with the most puts (open interest + today) below price, CR = the most calls above, both within 8 strike
  steps; each named by the nearest key level within one step (never one level for both). A new wall takes over only at 1.1x the old one's size.
- LevelsProfLogic.h 1.1.0: the badge sits on the wall's row; the read on top names both ("PS PFL 7350 7.3x - 34.8 pts"), also when a wall is off screen.
- SPX / NDX (Rassul 14:43 CT "build it. we will use spx conversion", 14:55 "do the same thing for ndx to nq too"): in the cash session the ES file holds the SPX
  chain at ES prices and the NQ file the NDX chain at NQ prices (lra.mq_fast 1.1.0, row OVSRC). The Levels Profile's header names it:
  "SPX 2:52 PM" (was "MenthorQ 2:52 PM"); the status file: KEY_OPT ",chain SPX". Extra tests: t_kol 86, t_lvp 61.
- "Near price" is counted in the usual distance between strikes: NQ / NDX list every 10 points plus the 25s and 75s, so 8 steps were only 40 NQ points,
  now 80 (ES, GC, CL: the same as before).
- Second independent review (15:15 CT): grids more than 30 minutes apart give no pace (the zero row at the session's start read "28.9x Building" at 8:36);
  the OVOL record goes to LimitProfile-OVOL-ES-SPX.csv / -NQ-NDX.csv while those chains are shown, so the nightly scoring never mixes two chains.
- 15:46 screenshot: amounts from 100,000 up without a decimal ("153k"), and "46k" for "45.9k" beside a wide tag: no amount touches V>OI / mOI (t_lvp 62).
- Tags (15:58 / 16:02 CT): mV and mOI on the top strike of each side (puts below price, calls above), "mV,OI" when it is the same strike, mG on the strike with
  the most net gamma on screen (the file's OVG row); V>OI is no longer drawn. Status file: ",mV n,mG n".
- Gold (17:00 CT "do it"): GC's own chain + GLD's, added (lra.mq_fast 1.2.0); the header names it "GC+GLD 9:19 AM", its OVOL records go to LimitProfile-OVOL-GC-GC+GLD.csv.
- Tests: tests_lqz/t_kol.cpp 87, t_lvp.cpp 65, test_dealerprofile_2990.cpp 21 (ASan / UBSan). Independent review 2026-12-22: safe to install.
- Not verified - needs his IRT: the MSVC build, the look on his charts.
