# lsMFI 1.10.0 - settings per indicator (2026-12-13)

## Requests (CT)
- 03:19 "update the mfi indicator so that it can accept different settings. do you understand ?"
- Picked in the question card: Smoothing type + period, Line colour; scope "Per chart"; estimate "Go" (1-1.5 h, ~$15-20).
- 03:20 "this is just a setting on an indicator just like any setting for any indicator . you can have multiple indicators with different settting for any chart"
- 03:21 "also check and ensure those setting can actually work because there was an issue with updating indicators.. see if there is a problem in how you implement indicators and how to make update them"

## What changed
- lsMFI 1.10.0 (MoneyFlow.cpp, SWD_SETTINGS): a settings window with three rows, parameter version 2:
  Smoothing period (1-50, default 2), Line colour (default blue 3D8BFF), Smoothing type (Simple / Exponential / None, default Simple).
- Each copy of the MFI keeps its OWN values: IRT's own per-indicator parameter set (getParameters, template "IUS"),
  the lsWavePOC pattern that reads "PARMS,native,ok" on his charts. The plugin saves nothing; IRT stores the window's OK with the indicator.
- parmsInit: a set of version 1 (no rows) is replaced by the defaults once (first load after the upgrade).
- A refused / invalid set (all zero = an unfilled copy, out-of-range values) draws the defaults; status PARMS line says which and shows the raw bytes.
- Defaults = exactly 1.9.2 (Simple 2, blue). The pullback-divergence colours follow each copy's own smoothed line.
- Files: record dv-<MKT>-<spb><tag>.txt in lsFlexLevels\MFI; tag "" for Simple 2 (the old names), "-s3", "-e5", "-n" otherwise, so two
  copies with different smoothing never share a record. Status status-<MKT>-<spb><tag>[-cRRGGBB].txt (colour added unless blue).
- SweepDiv.h 1.8.0: OscCfg (smoothing + colour), osc(B, kind, cfg), run(..., cfg), layout(..., base), cfgTag, parseParms.
  EMA: alpha 2 / (N + 1), seeded with the simple average of the first N MFI readings.
- SweepDivHost.h 1.1.0: the rows / native read / parmsInit under SWD_SETTINGS. lsMOM (Momentum.cpp) does not define it: unchanged
  (no rows, parameter version 1, blue line, same files) - it is rebuilt because the headers changed, version not bumped.

## The settings problem found (BUILD-LESSONS 172)
Settings-dialog.log 10-22 .. 12-11: 106 settings windows opened, 102 "no chart, opened on ES", none with a chart; 90 OKs were
"saved to ES (the market it opened on)". The per-market settings layer (SettingsHost.h) therefore sent changes made on other markets'
charts to ES, could not hold two copies with different settings, and could open showing values the chart did not draw. Plugins still on it:
BidAskStats, BigBidAsk, BookFlow, CandleAbsorb, DealerProfile, DefenseLines, DeltaProfile, HodLod, LiquidityProfile, ZoneDefense
(SessionVWAP draws one fixed style since 1.10.0). Moving them to IRT's own set is offered to Rassul.

## Independent review (2026-12-13 ~03:50 CT): SHIP AFTER FIXES - all fixed (SweepDivHost 1.1.1)
1. MAJOR: the 1 s read throttle could keep a change made right after a calc off the chart until the next calc -> the set is read on every
   calc and every draw (no throttle).
2. MINOR: copies differing only in colour shared a status file; the file left after a change stayed stale -> status file per smoothing AND
   colour (status-<MKT>-<spb><tag>[-cRRGGBB].txt), the old one gets "SUPERSEDED,this copy now writes <file>"; a settings change is
   written at once (not after up to 30 s).
3. MINOR: one refused read reset a customised copy -> once a copy has read a good set, a refused / invalid read keeps it ("kept the last good set").
4. MINOR: tests did not prove some claims -> t_osc compares with 1.7.0's osc verbatim; t_mfi_golden (the reviewer's x_cmp) hashes the default
   drawing with a Price Wave pullback banner against 1.9.2's output; no sleeps; same-smoothing / different-colour; refused between good reads.
5. NIT: an out-of-range colour no longer discards the set (top byte ignored). 6. NIT: the EMA seed restarts after a gap (no NaN poisoning);
   the seed (simple average of the first N) may differ from IRT's own MFI exponential smoothing at the start of the chart - check visually.
7. NIT: stale comments fixed. Window order is period / colour / type because of the layout-safe template.
lsMOM: the reviewer's base-vs-new drawing comparison is identical on all 3 fixtures (re-run after the fixes).

## Tests
- tests_swd/t_mfi_host.cpp (mock_mfi/irtsdk.h): 55 / 0 under ASan / UBSan (es_1201, nq_1201, es_1203).
- tests_swd/t_mfi_golden.cpp: default drawing = 1.9.2 bit for bit (hash) on es_1201 / nq_1201 / es_1203 (12,150 primitives, 4.6k-6.7k
  divergence-coloured); Exponential 5 / orange draws divergence colours on the orange line.
- tests_swd/t_osc.cpp 28 / 0; t_mom_host.cpp 6 / 0; t_swd (same output as 1.7.0), t_live 0 mismatches, t_wdot 8 / 0.
- MinGW against the real irtsdk.h: MoneyFlow 0 errors / 5 warnings, Momentum 0 / 5 (= base, all in SweepCobLogic.h).

## Not verified (needs his IRT)
- IRT's real layout of the "IUS" set (packed or aligned) - both handled; the status PARMS line shows the size that worked.
- That IRT calls parmsInit(1) for his existing MFI copies (expected: they open on the defaults once).
