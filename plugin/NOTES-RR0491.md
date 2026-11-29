# lsRevRead 0.49.1 (HitBack.h 1.2.0, PressRead.h 1.0.14) - 2026-11-28 ~20:55 CT

Rassul 20:25 CT: "Add the indicator to the nightly review analyzing it especially around hod lod to increase its effectiveness,
enhance it, further optimize and customize it so it helps me trade. The indicator should be self learning and adapting." 20:29 "Go".

## What changed
- The pane reads the nightly's tuned thresholds per market: `lsFlexLevels\LRA-RevReadTune-<MKT>.csv`, written by `lra.revread_review`
  (VERSION,1 / MARKET / SR_MIN / H_RATIO / H_LOTS / TOD_X / ASOF). Re-read on change, at most every 30 s, 4 KiB cap.
  (NOT `LRA-RevRead-<MKT>.csv` - that name is lra.rev_read's file for the older Reversal Read engine and is untouched.)
- STRICT (hbk::tune): VERSION first, MARKET must match, full finite numbers, all four values present, each inside its band around
  the compiled value (SR_MIN 0.5 - 2.5, H_RATIO 1.5 - 3, H_LOTS 0.5x - 2x, TOD_X 0.8x - 1.3x). Anything else: NOTHING is applied,
  the compiled values stay, and the status line says why.
- Used for: the SR mark's minimum (prd::tags minRel), the H rule's ratio and size (hbk::hitBack, the rule line), the time-of-day
  label / HL threshold (top half).
- Status file: `TUNE,<nightly file | compiled values> (<why>),SR_MIN x,H_RATIO x,H_LOTS n,TOD_X x`.
- No drawing change. With the first night's file (= the compiled values) the pane is identical to 0.49.0.

## Tests
- tests_hitback/t_tune.cpp (new): good file, CRLF, every grid-edge file the nightly can write for all 7 markets (700 files), 6E / EU,
  27 refused files (order, version, market, missing, duplicate, out of band each key, garbage numbers, unknown key, too long) with the
  values left untouched, and the H rule following the tuned ratio / size. ASan / UBSan, -Wall -Wextra -Werror: passed.
- tests_hitback/t_hb2.cpp: 104 / 104 turns = the study (unchanged). t_feedhb, tests_press/t_press2: passed.
- MinGW syntax check of RevRead.cpp against the real irtsdk.h: the same diagnostics as 0.49.0 (only the SDK header's own).

## Not verified - needs his IRT
- The MSVC build (gex-build, out\RevRead.compile.txt) and the TUNE line in RevRead\status-<MKT>-<SYM>-180.txt on a live chart.
- A threshold changed by the nightly applies to candles decided from then on; candles already decided keep their marks until IRT
  restarts (then the whole history is drawn with the thresholds in force).
- The SR minimum is learned on the study's burst measure (burst / 1.7); the pane's own measure is the run against the session's
  typical run. Same scale by design, not identical - once the pane has recorded 20+ sessions of its own marks the nightly should
  score those records directly.
