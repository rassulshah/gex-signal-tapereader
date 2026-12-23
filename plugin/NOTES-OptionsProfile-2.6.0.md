# lsOptionsProfile 2.6.0 - the read from the live option trades (2026-12-22)

Requests: 18:20 "i want to identify put writing and then classify its magnitude and have somehting to compare with"; "i think we might as well remove the line because i already see PS below as
well as CR"; 18:55 "so should i just stick with two lines , 1 for put writing and 1 for pro customer call buying ?"; 20:03 "go and then lets finalize the design"; 20:08 "so menthorQ for the levels and
databento for put writing etc. right ?" Mockup: read-final.png.

What changed
- OptLiveLogic.h 1.0.0 (new, SDK-free): the file's parser, the two lines, the freshness rule, a normal day's range from the chart's own candles.
- OptionsProfile.cpp: liveRead() (one parse per market for all charts, at most every 2 s; the read at most twice a second), liveLog() (LRA-OptRead-..csv, one line per change, 400 a day at most), the LIVE row
  in the status file, the header block. The other parts (profile, badges, tags, zone) are unchanged.
- The header's dot: green = MenthorQ under 30 minutes old and the live feed up; amber otherwise. The live lines stay when MenthorQ is old.
- Colours: up wave put writing / call buying green, call writing red; a down wave call writing / put buying red, put writing green; everything else white.

Rules and numbers: OptLiveLogic.h's header. Measured with this code: 62 of 96 held (65%, 50% normal).

Known limits
- Line 1's strike is the future's own (ES 7350), not always the SPX badge's price (7367): only the future's own biggest strike carried the read in the test. Its number is always in the line.
- A high from before 5:00 PM the evening before is not in the file: the MenthorQ line is shown.
- From the quarterly roll until that Friday the daily options still trade against the old month: a chart on the new month shows the MenthorQ line in those days.
- NQ without the spread legs (as measured); ES with them. The archive keeps both.

Tests: t_oll 93, t_opf_mq 18 checks (live file, half written, other contract, feed stopped, MenthorQ gone), t_opf_host 33, t_opf240 35, t_olp 111, test_options_live 13. ASan / UBSan, -Werror, Windows syntax.
Parity: the live program's per-strike counts equal the study's (contracts 100% on 12-18), the shipped rule picks the study's strike in 97% of 5,076 candles.
Independent review 2026-12-22 (6 findings, all fixed: the program could start before the futures' prices were in; a file error ended the feed; the normal range missed the newest day; a spread with
one leg; the quarterly Friday; the 3 MB file limit).
Live on his PC since 20:46 CT: ES, NQ, GC, delay 0.35 s, no errors.
Not verified: on his chart (needs his IRT restart).

Off: data\options\live_off.txt stops the program; the chart falls back to MenthorQ's line by itself.
