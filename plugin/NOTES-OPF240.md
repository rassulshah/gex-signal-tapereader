# lsOptionsProfile 2.4.0 + OptStream reader 1.6.0 - the options from Investor/RT, no Excel (2026-12-21)

**ON HOLD (Rassul 22:18 CT "lets hold off on this approach .. is there a way to make rtrader more efficient in giving the symbols in excel").**
lsOptionsProfile 2.4.0 installs with the feed OFF: it runs only while `lsFlexLevels\LRA-OptFeed-ON.txt` exists (no owner, no timer, no .All
Symbols read, no file otherwise - the chart reads the Excel boards' files exactly as 2.3.0; status `FEED,off`). The reader's default is the Excel
mode again; `--irt` = the IRT files; the Excel mode writes no import list. To resume: create the switch file, start the reader with `--irt`,
import the list. Tests: t_opf240 35/0 (off without the file, on with it, off again when it goes), t_ofd 47/0, t_opf_host 33/0, test_reader_160
/ 150 / 140c / flow ALL PASS.

Rassul 2026-12-21: 18:37 CT "now i need you to make the options in irt work so we dont have these issues with excel"; 19:10 "how can you now
work on getting options data directly into irt instead of through excel"; 20:11 "i had to change the security type to futures option and
update the exchange to comex . need to figure otu how to automate this"; 20:49 "i restarted irt"; 20:52 "yes" (build it, gold first);
21:06 "there is a scheduler also that can be used to import the strikes . look into that later on . Also a button can be created";
21:21 "you can also build an indicator that checks and imports if the strikes have not been imported for that day right?".

## Why
R|Trader Pro's Excel Options Boards froze R|Trader (and Excel) with 7 boards open. IRT already receives Rithmic's option quotes for any option
symbol in its database (proven 20:49: OptProbe found G4TZ6 P3630 last 16.60 bid 14.60 ask 15.70 OI 58 vol 5). A plugin cannot CREATE symbols
(getProperty on an unknown ticker returns 0 and creates nothing), so the symbols are imported once a day; everything after that is automatic.

## The chain
1. The reader (1.6.0) writes `lsFlexLevels\LRA-OptSymbols-GC-next.txt` after 4:05 PM CT (and at start): the weeklies of the next TWO trading
   days (the second covers the hours after the first expires at 12:30 PM until the evening import), the strike nearest the futures price and
   30 each side (Rassul 22:09 "keep it practical to the strikes we need": +-$150 on gold; the reads use +-20 at most), call and put:
   244 lines like `G4TZ6 P3640` (Rithmic's own symbols, one space). Price: the newest IRT stream file of gold,
   else the last close in `lsFlexLevels\ChartView\GC_*.json`. Week number = the n-th such weekday of the month (G5TZ6 = the 5th Tuesday).
2. Rassul imports it: Data -> Import Data -> Ticker Symbols. Instrument Defaults must be Future Option / COMEX / session 31 (set 20:14).
3. lsOptionsProfile 2.4.0 on the first gold chart (bar size up to an hour) = the market's FEED OWNER:
   - lists IRT's .All Symbols once a minute (every 20 s while none), keeps this market's options (OptFeedLogic parseSym), picks the weekly
     series that expires next (ofl::seriesExpiry; at once when it expires);
   - every second: futures bid / ask / last / volume / prev close (the chart's symbol) and, for the 121 strikes written, bid / ask / last /
     volume of each leg (sizes and prev close once a minute) - about 970 getProperty calls a second at most; a 500 ms timer covers the
     seconds without ticks; nothing is written before the futures has a two-sided quote; a leg's volume only after 3 writes with data;
   - writes `lsFlexLevels\LRA-OptStream-GC-<series>.csv` atomically, the SAME format the Excel reader wrote (W tag `IRT_<series>`), the 121
     strikes around the money - so the Options Profile read and the counts work unchanged;
   - self-throttles: the next write after 10x the time the last one took (900 ms .. 1.5 s - the reader calls a 3 s step a gap);
   - every native call (.All Symbols, getProperty) behind a structured-exception guard with a busy flag (BUILD-LESSONS #57): a fault turns
     the feed off for a minute (an hour after 3);
   - a series whose whole window has no data for 3 min is skipped for 10 min when another imported series can take over (holiday weeklies);
   - the chart says what to do in IRT words: "Import GC strikes", "Import next GC strikes", "IRT feed starting / paused", "Futures quiet";
   - status line FEED: writing / not this chart, why, series, expiry, options in IRT, strikes, writes, fails, IRT calls, took ms (max,
     every N ms), list time, timer.
4. The reader (1.6.0, default = IRT files, no Excel): each new W time of a fresh IRT stream file (written in the last 20 s) read once ->
   LRA-OptFlow (bought / sold per strike, F / M lines) and the trade log (C:\LRA-Data\optstream), as before. Status MODE line.
   `--excel` = the old Excel mode; it reads the IRT files too and never writes / counts an Excel board whose file IRT writes (IRT_WRITES_IT).

## Independent review (REVIEW-240, 21:50 CT) - all fixed before the first install
B1 the .All Symbols scan keeps only this market's LIVE weekly series (expired / other markets' options never fill the cap; true count + CUT in
the status). S1 no write before a two-sided futures quote; volumes blank until a leg has had data 3 writes; the reader treats a blank IRT volume
as unknown (a start no longer counts the day's volume as one trade - proven: without the fix the test gets 52 fake trades). S2 500 ms timer,
1.5 s cap. S3 only the written window read, sizes / settle once a minute. S4 no import list = every 5 min. S5 SEH guards + busy flag.
S6 dead series skipped. S7 IRT words on the chart. S8 "%.7g" prices, whole sizes / volumes. S9 the reader survives a malformed file.
S10 the replace retried at once, the reason cleared after a good write. N1 timer asked once; N2 "no writer"; N5 the list time outside the
throttle; N6 the plugin's own head line required; N11 the symbol list not kept. Not done: N4 (owner on a stale contract), N7 (clock step back),
N8 (--excel reads IRT files at the Excel pace), N9, N10 (other markets' codes unverified), N12, N13 (retire OptProbe later).

## Tests
- t_ofd 47/0 (OptFeedLogic: symbols, series pick, rows, window, exact S line, parse-back; review: blank fresh volumes, no write without a
  futures quote, no float noise, the live series behind 10,000 expired / ES options, dead series, the cap, chart words), t_opf240 31/0 (owner
  + 500 ms timer, import list / "Import GC strikes", first writes without volumes, 4 calls per leg, the file, the second chart not the owner,
  timer, U time, no futures ask = no write, busy flag, FEED status, expiry rollover, list once a minute, a dead series skipped, destroy),
  t_opf_host 33/0 - ASan / UBSan, -Werror. MinGW against the real irtsdk.h: 0 errors, 0 warnings; clang -fms-extensions with _MSC_VER (the
  __try branches): 0 errors.
- test_reader_160 ALL PASS (helpers; file mode on the plugin's own output fx_irt/snap1..5 from gen_irt.cpp: sold at the bid, bought at the
  ask, a minute gap = unknown, each write counted once, F / M lines, trade log, an Excel-era file ignored, the import list (244 CRLF
  lines), the price fallbacks, Saturday / Thursday evening lists; a start with blank volumes; a malformed strike; --excel with gold from
  IRT: the GC Excel board left alone, ES read),
  test_reader_150 / 140c / flow ALL PASS.

## Limits / not verified
- Gold only. ES / NQ / CL / NG / HG / 6E need their import rules (codes exist in ofl::seriesExpiry; strike steps / multipliers and the exchange
  switch in Instrument Defaults before each import) - next.
- Holidays are not known: a list may name a series that does not exist (harmless: no data for it).
- No bought / sold split from IRT bars (RTBARS 1-min = 0 for options): the reader splits from the 1 s bid / ask snapshots, as with Excel.
- Old option symbols stay in IRT's database (a weekly clean-up to add).
- The cost of ~970 getProperty calls a second in IRT is measured only on the mock: read the FEED line "took ... ms" after the restart.
- Instrument Defaults are global: any NEW symbol typed into IRT is now created as a COMEX future option until they are set back.
- Scheduler / button import: to be checked (Rassul 21:06 / 21:21). A plugin can warn, not import.
