# lsOptionsProfile 3.5.0 - the last 30 minutes and the day, side by side (2026-12-23)

Rassul 2026-12-23: 22:26 CT "have , muliple values like last 30 m and day .  this will allow me to see which strikes for the whole day right ?", 22:29 "this looks good. lets keep this", 22:30 "build", 22:31 "you can
review with chat gpt and gemini and do independent review, make sure you are calculating correctly and dont have errors and mistakes and double check the code and clauclations and design and memory leaks".

## What it shows
- The baseline and the two lines under the title are unchanged. The second column keeps its 88 px and now has two numbers a strike, no bars: "30 min" | "Day".
- At / under price the puts written (green), over price the calls written (red). 1.4x = sold 1.4 times the bought.
- 30 min: bright = 1.2x or more, today's volume over the open interest and the window 2%+ of what was there before it. Faint = 1.1x or more, or not new.
- Day: the strongest bright 30 minutes of today at that strike, so far. It stays when the 30 minutes move on. It is never under the bright number beside it.
- Why not the whole day added up: on SPX nearly every strike then reads 1.0x - 1.1x, the writing of one half hour drowns in the day.

| Market | Where the trades come from |
|---|---|
| ES | MenthorQ: SPX with Prism, 8:30 AM - 3:00 PM, nothing while Prism is old |
| NQ, gold, crude | their own options, live (Databento) |
| copper, gas, euro | no column (too few trades) |

What it is not: a written option can also be somebody closing; neither source says open or close. SPX is worked out from the market makers' net gamma and delta per strike: trades without a market maker, and trades that
net out, are not seen. A strike looked at all day has more chances of a strong half hour, so Day is a memory of where writing happened, not a stronger signal than 30 min.

## Measured (ES' own options, 57 days; SPX with Prism has one day)
Written, volume over open interest, last 30 minutes: price stopped there 111 of 212 (52% v 44%). Marks older than 30 minutes: 11 of 40 (28% v 43%). So: 30 min is the signal, Day shows which strikes were worked.

## The calculation, checked four ways
1. Counted again from the raw rows of the 2026-12-23 ES file by a separate Python program: 71 candles, 417 thirty-minute numbers, 1,355 day numbers, 0 different. (The first run of this check found a real mistake: Day
   compared Prism's same-day volume with the open interest of every expiry. Now both are every expiry.)
2. Counted again inside the tests from random trades, minute by minute.
3. Every one of today's 182 Prism readings played back as the chart saw it, also with the strikes and the SPX ratio moving: the day number fell 0 times.
4. NQ and crude from the raw trades by the reviewer's own program: 9,491 and 5,556 thirty-minute numbers, 64 and 5 day numbers, 0 different. Gold had no day number in the file of 2026-12-23.

## The reviews (22:31 CT)
- ChatGPT and Gemini (method and code): the formula sold = (V + N) / 2 and its sign are right when a market maker is on the other side; trades without one cannot be told. One point taken: "new" never works with less
  than nothing traded before the window. Their other claims were checked in the code and do not apply (missing open interest is refused, the 30 contracts are plain contracts, the 4% is of the position on purpose).
- Independent review, all fixed with a test each (t_day.cpp): the ES day number could fall when price moved the file's strikes, when the SPX ratio moved or after one incomplete file; yesterday's could survive a file
  read before the open; in thin markets windows that change only because old trades leave them were not looked at; a peak inside the running minute was lost; two rules for a tie. Second look: no must-fix; a file
  without its ratio no longer touches the memory; a strike whose open interest is corrected starts over.
- So the day is now remembered by strike (ES: the SPX strike itself) and session, once per market for every chart, in lsFlexLevels\OptionsProfile.day-<market>.txt (at most every 20 seconds): a restart of Investor/RT
  keeps it.

## Tests
t_two 420, t_day 2,735 (new), t_olp 136, t_oll 80, t_opf_mq 31, t_opf_host 33, t_opf240 35, t_feed 13. Windows compile clean. 21,000 updates with the day file saved and read again: the plugin's memory stays at
493,208 bytes.

