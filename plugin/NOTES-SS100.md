# lsStopSpike / lsStopSpikeMarks 1.0.0 (2026-12-06) - the Stop Spike indicator

## Requests (Rassul, 2026-12-06 CT)
- 14:55 "show mockup, also you can update the info box and the read. the infobox should consider these 4 data points and, increase
  over the prior bar and ratio and clearly indicate the spike, like big spike etc."
- 15:01 "why are you considering bars that never tagged the level or were within 3-5 bars" -> only candles that tagged the level, a new
  high / low past the last 20, within 3 bars of the extreme.
- 16:49-16:55 confirmation: "a stop run of a low needs a green bar or doji on the stop run bar or the bar after it or a green bar 2 bars
  after it" (a high: red).
- 16:57 "you only display the SR badge after confirmation"; 17:00 "put a c on the conf bar. if the SR bar is also the conf bar ... SRc";
  17:03 "in the indicator, dont show it untill confirmation"; 17:04 "there should only be 1" (one pane bar, on the SR candle).
- 17:05 ES Nov 20 LOD "it fits the rules right ?" ... "then mark it" -> no opening / closing / small-turn exclusions.
- 17:14-17:45 the read box: kind under SR, then kinds ON the first line ("SR Crowded Tiny Stops - Stop Cascade"), stop count and size per
  stop with magnitude words, Speed / Burst and Stops / Tiny two per line with the spike word before the ratio, no version header,
  no times; stop-count floor of 1 per candle (17:45).
- 17:48 "lets build this .. i think we have enough. double check for memory leaks and efficiency and proper design and code review once built"
- Mockups: claude.ai/artifact/KcLLnpK6VwWsK63Gq3R442 (read box + info box), claude.ai/artifact/VtMCJriBdXkAKeLguqF5mN (62 cases, 7 markets).

## What it shows
| Element | Rule (decided on closed candles, journalled once, never repainted) |
|---|---|
| Pane bar | one bar under each CONFIRMED stop-run candle; red = buy stops at a high, green = sell stops at a low; height = the strongest spike (biggest in N or 12.5 x ratio, of 50); letters P / B / S / T = the data points that spiked |
| Box (right of the last candle) | over a stop-run candle: its read; over another candle: its four data points; mouse elsewhere: the latest stop run's read |
| Price chart (lsStopSpikeMarks) | SR over the high (under the low) of the stop-run candle, SRc when it confirmed itself, c on the confirming candle |

Data points per candle (attacking side): Speed (most ticks in one second), Burst (most lots in one second), Stops (lots / count of
sweeps: aggressive orders chained within 1 ms that moved 2+ ticks), Tiny stops (1-2 lot orders in 5 ms cascades of 5+ orders, 1+ tick).
A spike: a higher high (lower low) than the candle before, >= 10% of the 15-candle max, and 2.0x the candle before (Speed 1.33x) or the
biggest in 10+. Rules in StopSpikeLogic.h (header comment).

## Files
- StopSpikeLogic.h (sspk::FlowEngine, sspk::Decider, the journal and the read text), StopSpike.cpp (host; SS_MARKS = the overlay),
  StopSpikeMarks.cpp (wrapper).
- Journal: lsFlexLevels\StopSpike\<MKT>-<spb>-<session>.csv - H (tick, version), F (a candle's four data points per side), R (a confirmed
  stop run with every number of its read), X (a stop-run candle that was not confirmed within 2 candles). One writer per file.
- Levels: lsFlexLevels\LRA-KeyLevels-<MKT>.csv (PDH / PFH / ONH / LonHI / AHI / AsiaHI and the lows) + the 3-hour R1 / R2 / S1 / S2 from
  the chart's own bars (HtfSr.h, the lsCobSignal walk).
- tests_ss\: t_ss.cpp (host, mock SDK, real order-feed fixtures of tests_sr2\fx), t_marks.cpp (overlay), ssrun.cpp (the rules as a CLI
  for the study parity), wrap_StopSpike.cpp / wrap_StopSpikeMarks.cpp (MinGW syntax check against the real irtsdk.h).

## Tests (2026-12-06)
- Study parity (ssrun over the 70 research sessions, the aggressor orders of the Databento store at millisecond times): 60 / 62 of the
  reviewed calls (51 stop runs, 11 not). The 2 that differ: GC Nov 30 LOD (live picks the 8:09 / 8:12 run before the 8:21 extreme;
  the study chose with hindsight) and NQ Nov 23 HOD (the study had no order data before the open; live has it).
- t_ss 27 / 27 under -fsanitize=address,undefined (no leaks reported): plugin journal = the logic run on the same events and candles
  (F lines and decisions), restart half way = journal prefix byte-identical and the same text drawn, one bar per confirmed run inside
  the pane with its letters, the box, hover (read over a stop-run candle, the four data points elsewhere), a second chart draws the same
  and does not write, title "Stop Spike v1.0.0".
- t_marks 5 / 5: SR red over the high, c over the confirming candle, SRc green under the low, nothing for an X, no state made in draw.
- MinGW -fsyntax-only -Wall -Wextra against the real irtsdk.h: 0 errors, 0 warnings outside the shared headers (both DLLs).
- Speed: a full ES RTH session (484,490 fills) through the rules in 0.19 s.

## Review (memory, efficiency, design)
- Memory: per chart only the session's candles / flows / journal (about 460 candles a day); the 3-hour snapshots trimmed past 2,000;
  journal lines are written and dropped every pump (a failing disk keeps at most 5,000); a garbage journal over 64 MB is not read in;
  the writer lock is released in the state's destructor; the overlay's state is made in calc only (a state made in draw is not kept by
  IRT - the Nov 18 memory growth); ASan / LSan clean.
- Efficiency: feedBars runs only when a bar, a flow or a waiting candle changed (binary search to the first new bar); the journal is
  read at most twice a second (at once after this chart writes); the info box rebuilds 60 candles only for the hovered one.
- Design: rules in one SDK-free header shared by the plugin, the CLI and the tests; host thin; never repaints (journal); one writer.
- Found and fixed in review: a sweep ended by time while its next order was still open (the 1 ms chain split); a restart's partial
  first candle would have hidden the journalled one; a decided candle could block a later stop run (GC Nov 30); settings-namespace clash
  (the logic namespace is sspk).

## Risks / not verified (needs his Investor/RT)
1. LIVE TIMING: IRT stamps order events to the whole second; inside a second fills are spaced by ARRIVAL. Sweeps (1 ms) and cascades
   (5 ms) are measured on that clock - expect Stops / Tiny stops to differ a little from the study.
2. Order data exists only while the pane is on a chart; candles before it (or before a restart) show no data points (journalled ones do).
3. The live call is made as the move happens: the stop-run candle is chosen from the extreme SO FAR (the study chose from the final
   extreme) - a later extreme can make a second stop run.
4. Box position right of the last candle: needs the chart's right margin; with none it moves inside the pane.
5. Display on his wide monitor not seen yet.
6. Not yet scored nightly (next: an lra part that reads the StopSpike journals - the self-improve loop).
