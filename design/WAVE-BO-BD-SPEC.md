# Wave BO / BD for Price Wave - SAVED DESIGN, NOT BUILT

Status: parked. Rassul 2026-12-10 14:51 CT: "just save the indicator, i am not going to implement it yet."
Mockup (Dec 10 ES and gold, 3-min): https://claude.ai/artifact/JMKrb5Cv8T36QJCuHLL9Bo  (copy: wave-bo-mockup.html)
Prototype logic (runs on SweepCobLogic.h 1.84.0, Linux): wave_bo_prototype.cpp

## His rule (2026-12-10 14:41 CT, verbatim)
"implement BO for waves, when the upwave is amore than 3 bars, bigger than average distance , closes above session vwap ,
has more distnace and wave volume than the prior down wave and makes at least a 20 bar high , closing above the prior
upwave high with increasing distance and volume than the downwave prior to it."

## His design answers (14:45 CT)
- Placement: "bot it in the price wave in the middle of the wave" - the label sits in the middle of the wave block in the
  Price Wave pane (not on the price chart).
- BD mirror for down-waves: yes.
- Timing: live, on the first candle close that meets all rules (can repaint like Price Wave if the wave changes).
- Rly overlap: "put Rly in the wave only, so the wave will have a bo or a rly" - a wave block shows ONE label: Rly when the
  wave is a Rly, otherwise BO / BD. The Rly badge on the price chart is unchanged.

## Rule as interpreted in the mockup (check these before building)
BO fires on the first candle close j inside an up-wave (w.s = origin pivot bar) where ALL hold:
1. Bars: j - w.s + 1 >= 4 ("more than 3 bars", origin candle counted).
2. Size: distance (wave extreme so far - origin low) / avgPrev(+1, k) > 1.0 (avgPrev = mean of the last 20 up-waves).
3. VWAP: close[j] > session VWAP at j (D.VW[j]).
4. Prior down-wave: distance > its size AND wave volume (bars w.s+1..j) > its wave volume (waveVol).
5. 20-bar high: high[j] >= the high of each of the 19 candles before it.
6. Prior up-wave: close[j] > the high of the prior up-wave's end pivot.
BD = mirror (down-wave, origin high, close below VWAP, 20-bar low, close below the prior down-wave's low).

## Dec 10 results (mockup)
- ES: BO 7:00, 7:21, 8:33 AM; BD 9:24 AM, 12:42 PM, 2:24 PM; 5 waves showed Rly instead.
- GC: BO 7:18 AM; BD 8:45, 9:33, 10:39, 11:30 AM, 1:03 PM; 4 waves showed Rly instead.
- Note: in a steady sell-off (gold) BD fires on most legs because rule 2 needs only > 1.0x; consider 1.3x.

## When he says build (estimate given: ~1.5-2 h, ~$20-30)
SweepCobLogic.h (the rule, a wave field bo = -1 / +1), paneLayout (one label per block: Rly > BO/BD, centred), tests
(each rule on/off, mirror, live repaint, Rly precedence), MSVC-emulated MinGW check, independent review, install at restart.
