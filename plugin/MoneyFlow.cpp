/********************************************************************************
 *  MoneyFlow.cpp  --  Investor/RT RTX extension  lsMFI  "Money Flow Index"  1.10.0 (settings per indicator, 2026-12-13; see below). 1.5.0 (2026-12-02 05:26 CT "show the signals live and repaint them as needed": the forming candle is judged as if closed - a reclaim on it colours at once and repaints, never recorded (SweepDivHost.h liveRun); 1.4.0 2026-12-01; 1.4.0 21:41 CT: the only VWAP rule = the reclaim closes above (green) / below (red) the session VWAP; 1.3.0 21:35 CT: the reclaim candle also closes above the session VWAP (green) / below it (red); 1.2.0 21:18 CT: green only when the sweep candle's high is above the session VWAP, red only when its low is below; 1.1.0 20:05 CT: no trend filter, the reclaim decides even after a red close below)
 *
 *  Rassul 2026-12-01 18:23 CT "create an mfi indicator (money flow index) like the one in irt with the attached pic settings"; 18:23-18:45 CT the sweep-divergence rules (mfi-mockup.html v9); 19:18 CT "build both".
 *  Money Flow Index 5 (typical price x volume), simple smoothing 2, his IRT settings; axis 0 - 100. MFI swing readings of 5 or less (95 or more for highs) are pinned: no divergence. Gap 5 points.
 *  The line is blue; it turns green from the oscillator's lowest point since a swing low to the close of the reclaim candle when a swing low
 *  is taken out with the oscillator holding above that low (red for a swing high), no trend filter (1.1.0); the rules are SweepDiv.h,
 *  the host SweepDivHost.h. Its own pane, no reference lines, no text.
 *  1.10.0 (2026-12-13, Rassul 03:19 CT "update the mfi indicator so that it can accept different settings"; picked: smoothing type + period, line
 *  colour, per chart; 03:20 "this is just a setting on an indicator just like any setting for any indicator . you can have multiple indicators
 *  with different settting for any chart"; 03:21 "also check and ensure those setting can actually work"): a settings window - Smoothing period
 *  (1-50, default 2), Line colour (default blue), Smoothing type (Simple / Exponential / None, default Simple). Each copy of the indicator keeps
 *  its own values (IRT's own per-indicator parameters, getParameters - SweepDivHost 1.1.0), so two MFIs with different settings can sit on
 *  one chart. The defaults draw exactly what 1.9.2 drew; the pullback divergence colours follow the smoothed line of each copy. Decisions recorded in lsFlexLevels\MFI\dv-<MKT>-<spb>.txt.
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>     // BEFORE irtsdk.h
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#define SWD_SETTINGS    // (1.10.0) the settings window (SweepDivHost 1.1.0): smoothing type + period, line colour - per indicator
#define SWD_PULL_ONLY   // (1.9.0) only the pullback divergences are coloured: no sweep colours, no dots
#define SWD_KIND swd::MFI
#define SWD_NAME "MFI"
#define SWD_CLASS LsMFI
#define SWD_VERSION "1.10.2"   // (1.10.2, 2026-12-24) SweepDiv 1.8.2: the pullback context follows Price Wave 2.17.7's Rly (the daily and the 3-hour chip its way). was "1.10.1"   // (1.10.1, 2026-12-23) SweepDiv 1.8.1: the pullback context follows Price Wave 2.16.0's simple Rly. was "1.10.0"   // (1.10.0, Rassul 2026-12-13 03:19-03:21 CT) settings per indicator: smoothing type + period, line colour (IRT's own parameters)
// was SWD_VERSION "1.9.2"   // (1.9.2, review 2026-12-07 evening) the live run walks only the last 4 sweep candles (SweepDiv run fromI; same answer, t_live)
// was SWD_VERSION "1.9.1"   // (1.9.1, review 2026-12-07) the forming-candle marks are cleared each update again (SweepDivHost liveRec)
// was SWD_VERSION "1.9.0"   // (1.9.0, Rassul 2026-12-05 11:33-11:40 CT "only look for pullback type divergences and color the indicator when they occur", "i dont need dots or anything else on the indicator, its purpose will be to identify divergences on different type of pullback tests", "ive been talking about MFI all this time") the line is blue, red / green only from the earlier pivot to a Pb / Tst / Tbo / Toi pivot that diverges; sweep colours and wave dots off
// was SWD_VERSION "1.8.0"   // (1.8.0, Rassul 2026-12-05 11:30 CT) SweepDiv 1.7.0: the pullback divergence (red / green stretch from the earlier pivot to the pullback pivot)
// was SWD_VERSION "1.7.0"   // (1.7.0, Rassul 2026-12-04 12:01-12:04 CT "place a dot on the highest point of the mfi in the rly or cob wave", "for bearish, find the highest, for bullsh, the lowest", "go") SweepDiv 1.6.0 wave dots from lsSweepCobZig's waves (LRA_RLW_)
// was SWD_VERSION "1.6.0"   // (1.6.0, Rassul 2026-12-03 19:37 CT "ok build") SweepDiv 1.5.0: the context rule (both pivot closes vs the session VWAP, or the pullback after a Price Wave Rly), no gap
#define SWD_TITLE "LRA MFI v1.10.1 - live, repaints - Money Flow Index 5; smoothing (Simple / Exponential / None, period) and line colour in its settings, each copy its own (default simple 2, blue); green from the MFI low since a swing low to the reclaim close when a swept swing low (3-bar ZigZag, up to 3 back) is reclaimed by a green close within 3 candles with MFI holding 5+ above that low, the reclaim closing above the session VWAP; red the mirror (closing below it)."
static void swdStamp(cppExtension* p);
#include "SweepDivHost.h"
static void swdStamp(cppExtension* p) {   // gex-build reads the version from the next line
    p->setVersion("1.10.2");
}
