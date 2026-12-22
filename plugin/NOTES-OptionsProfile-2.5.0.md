# Options Profile 2.5.0 - PS / CR = the most interest in the retracement; the Rithmic read is off (2026-12-22)
Rassul 09:52 CT "how can this be PS .. look at the bar", 09:55 "it should be looking for the most put interest int he retracement"; 09:37 "we will stop
using rithmic for options information and just stick with what we can get from menthorq".
- OptLeftLogic.h 1.4.0: both badges = the most TOTAL interest (open interest + today) in the 38.2% - 100% retracement of the wave; in a down wave PS = the
  most puts between the low and the 38.2% of the bounce, under price; no "most added" rule. The badge row's number, ratio and V>OI are the badge's own side.
- OptionsProfile.cpp: OPF_RITHMIC 0 = no stream files read, no IRT option feed, no "OptStream off" line.
- SPX / NDX (Rassul 14:43 CT "build it. we will use spx conversion", 14:55 "do the same thing for ndx to nq too"): in the cash session the ES file holds the SPX
  chain at ES prices and the NQ file the NDX chain at NQ prices (lra.mq_fast 1.1.0, row OVSRC). The header names it: "SPX since 12:48 PM"; the status
  file: ",chain SPX".
- The ratio under PS / CR: against the typical strike NEAR price (8 strikes each side), the Levels Profile's rule, so both show the same number for the
  same strike (SPX 7300 = ES 7368 at 2:52 PM: 3.5x on both; before 9.6x here, 3.4x there).
- "Near price" is counted in the usual distance between strikes: NQ / NDX list every 10 points plus the 25s and 75s, so 8 steps were only 40 NQ points,
  now 80 (ES, GC, CL: the same as before).
- OptVolLogic.h: grids more than 30 minutes apart give no pace.
- The read at the top (Rassul 15:48 CT "dont forget to update the reads at the top also"), from the same SPX / NDX rows, no Rithmic: "PS Reinforced ?" (ES / NQ
  only: puts at PS grew 2%+ of its interest since the high AND today's puts are over its open interest; measured Sep 28 - Dec 18 on the futures' own chains:
  held 60% of the time, 50% expected - so "?"), the PS and the CR with ratio and distance, "Puts at PS +39% . 1.5x OI". Down wave: CR and calls.
- 15:46 screenshot: the column no longer goes blank 30 minutes after the close (the closing data stays until the next session, amber dot); amounts from 100,000 up
  without a decimal ("153k") so they never run into V>OI / mOI.
- Tags (Rassul 15:58 "V>OI seems to be on alot of levels which is not helpfull", 16:02 "for the pullback lets use mG, mV and mOI ... maybe ... a combined approach
  like mV,OI"): mV = the most traded today, mOI = the most open interest (the support side of the wave), "mV,OI" when one strike has both, mG = the most net
  gamma on the line under it. One strike each; V>OI is gone from the rows (the read still says "1.5x OI").
- Gold (17:00 CT "do it"): the file's rows are GC's own chain + GLD's, added (lra.mq_fast 1.2.0, row OVSRC|GC+GLD); the header names it "GC+GLD since 8:48 AM".
- Tests: t_opf_mq.cpp 5 (the shipped build with the SPX file), t_olp.cpp 111 (was 90); with -DOPF_RITHMIC=1 t_opf_host 33, t_opf240 35 (ASan / UBSan). Independent review 2026-12-22: safe to install.
- Not verified - needs his IRT: the MSVC build, the look on his charts.
