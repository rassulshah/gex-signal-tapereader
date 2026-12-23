# Options Profile 3.0.0 - the writing column (2026-12-23)

Asked for by Rassul 2026-12-23: 08:07, 08:12, 08:53, 08:54, "ok i'll go with your recommendation" 09:09 CT. Mockup: options-profile-full-read.html.

## What is drawn
- Column "Since the high" / "Since the low", 128 px, right of the Options column, under lsSweepCobZig's RS box (LRA_RSB_) and the calendar (LRA_ECR_). Its rectangle: LRA_OWC_ (lsHodLod 2.70.5 keeps the chips off it).
- Per strike: C bar (green bought, red sold), P bar (green sold, red bought), gray = side unknown. Length against the biggest bar shown.
- Codes at the key strike and the far strike only. The strike is written on the row's other line.
- The read (3 lines) in the Options header; on a short the "Dealers sell drops ?" line stays under it.
- Not drawn: no live file, older than 75 s, another contract, after 3:00 PM (ES / NQ), under 320 px of candles left. Then the 2.7.0 lines (Prism) come back.

## Files
- OptWriteLogic.h (owl), ReinforceLogic.h (parse, the key strike, new / side), OptionsProfile.cpp (owFeed: one parsed copy per market for all charts; writeRead once a second; dayRange).
- Input: lsFlexLevels\LRA-OptLive-<ES|NQ|GC|CL>.csv (lra.options_live 1.2.0).
- Status: OptionsProfile.status-<MKT>-<s>-<symbol>.txt, line WRITE.

## Tests
tests_optprofile\t_owl.cpp (run from that folder). The independent count is described in the changelog.

## Open
- Score the column's answers at night against what happened (as the pane's record).
- When Databento ends (renews Jan 1) the column and the read go; the Prism lines come back by themselves.
