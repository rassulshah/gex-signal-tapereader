# Reinforcement 1.0.0 (lsReinforce, 2026-12-23)

Rassul 07:05 CT "lets hold off on the buy sell trigger from options on the candle. I am more interested in the correct identifidcaiton of put writing call
writing, and perhaps some type of indicator showing bullish reinforcement", 07:07 "yes" to the mockup (reinforcement-mockup.html), 07:13 "try databento
also test gc".

PURPOSE: at the pullback's put support (a down wave: call resistance), are traders SELLING or BUYING the options there, and is it new business?
Its own pane under the ES / NQ / GC price chart (Price Wave must be on the chart: its newest wave gives the high / low). No settings.

- Upper row: puts at the strike with the most put interest in the pullback; the number = sold / bought since the high (or bought / sold). Green = bullish
  side, red = bearish side, gray = under 1.2x. Lower row: the calls above price. A down wave is the mirror. One line of text on top (the candle under the
  mouse, with its time, else the newest); after it MenthorQ's Prism (SPX / NDX) as the second opinion.
- Colour in the text only where it was measured to matter. The Options Profile 2.9.0 shows the same two lines while the pane is on the chart.

IDENTIFYING (next day's open interest, options that do not expire that day):
| | open interest rose |
|---|---|
| ES + NQ, sold 1.2x+ and volume over open interest | 98% (488 puts, 366 calls; 6 days) |
| ES + NQ, sold but volume under open interest | 70% / 77% |
| GC, sold 1.2x+ and volume over open interest | 80% (592 puts), 81% (657 calls); 45 days |
| GC, volume under open interest | 54% / 55% |

DOES IT HELP (54 days, first time per pullback, this code on lra.options_live's rows; normal = the odds of such a pullback):
| | held | normal |
|---|---|---|
| ES + NQ: writing | 62 of 96, 65% | 50% |
| ES + NQ: new options BOUGHT | 67 of 117, 57% | 48% |
| ES + NQ: new options, even / few | 85 of 150, 57% | 48% |
| ES + NQ: sold, not new | 45 of 82, 55% | 63% |
| GC: writing | 9 of 20, 45% | 48% |
| GC: new options BOUGHT | 3 of 15, 20% | 45% |
- ES / NQ: new business at the level is most of the edge, that it is SOLD adds a little; put buying is no warning. GC: writing does nothing, put buying is the
  warning (15 cases: "?"). The calls above price change nothing. The strikes beside the level do not carry the read.
- NQ / ES count same-day options, delta weighted; GC every expiry in contracts (same-day is a fifth of its trading).

FILES: in LRA-OptLive-<MKT>.csv (lra.options_live 1.1.1, every 5 s); out LRA-Reinforce-<MKT>-<spb>-<chart>-<date>.csv (each candle as it closed: the scoring),
Reinforce.status-<MKT>-<spb>-<chart>.txt.
TESTS: tests_reinforce/t_rfl.cpp on two real days (ES 10-08, GC 10-22), ASan / UBSan; 20,640 updates: memory flat, 0.1 ms a calc, 0.02 ms a draw.
REVIEW (independent, 2026-12-23): 5 real findings, 5 small ones, all fixed with a test each: ES / NQ said something after the day's options expired at 3:00 PM; a dead feed still
had labels that looked like now; a wave that flips inside a candle rewrote closed candles; two charts of a market shared a file; the 4:00 PM candle was lost; gold had no
file before its first same-day option; strikes that did not trade yet were missing; SEEN could run ahead; the 5 PM text; a narrow pane lost its line. No crash, leak or wrong side.
NOT VERIFIED: his IRT (pane size, fonts, axis).

## 1.0.1 (2026-12-23 08:10)
Rassul 08:02 "can you show me how the indicator will look": the pictures (reinforcement-pane.html, drawn from the pane's own drawing list on five real
pullbacks) showed a number half on the taller bar beside it. A number is now over every bar it spans. Rule, bars, texts, record: unchanged. Test: 300
random rows, no number on a bar or on another number (1.0.0 fails it).
