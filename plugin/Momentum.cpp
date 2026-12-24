/********************************************************************************
 *  Momentum.cpp  --  Investor/RT RTX extension  lsMOM  "Momentum"  1.5.0  (2026-12-02 05:26 CT "show the signals live and repaint them as needed": the forming candle is judged as if closed - a reclaim on it colours at once and repaints, never recorded (SweepDivHost.h liveRun); 1.4.0 2026-12-01; 1.4.0 21:41 CT: the only VWAP rule = the reclaim closes above (green) / below (red) the session VWAP; 1.3.0 21:35 CT: the reclaim candle also closes above the session VWAP (green) / below it (red); 1.2.0 21:18 CT: green only when the sweep candle's high is above the session VWAP, red only when its low is below; 1.1.0 20:05 CT: no trend filter, the reclaim decides even after a red close below)
 *
 *  Rassul 2026-12-01 19:01 CT "also do the same with a momentum indicator with these settings"; 18:23-18:45 CT the sweep-divergence rules (mfi-mockup.html v9, mom-mockup.html v1); 19:18 CT "build both".
 *  Momentum interval 5 on the close (close - the close 5 candles back), no smoothing, his IRT settings; axis = the visible range. Gap = 10% of the mean |MOM| of the 20 candles before the sweep (no pinned rule).
 *  The line is blue; it turns green from the oscillator's lowest point since a swing low to the close of the reclaim candle when a swing low
 *  is taken out with the oscillator holding above that low (red for a swing high), no trend filter (1.1.0); the rules are SweepDiv.h,
 *  the host SweepDivHost.h. Its own pane, no reference lines, no text, no settings. Decisions recorded in lsFlexLevels\MOM\dv-<MKT>-<spb>.txt.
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
#define SWD_NO_PULL   // (1.8.0) no pullback divergence: the sweep colours of 1.6.0 (the pullback-only change was meant for MFI)
#define SWD_KIND swd::MOM
#define SWD_NAME "MOM"
#define SWD_CLASS LsMOM
#define SWD_VERSION "1.8.4"   // (1.8.4, 2026-12-24) SweepDiv 1.8.2: the pullback context follows Price Wave 2.17.7's Rly (the daily and the 3-hour chip its way). was "1.8.3"   // (1.8.3, 2026-12-23) SweepDiv 1.8.1: the pullback context follows Price Wave 2.16.0's simple Rly. was "1.8.2"   // (1.8.2, review 2026-12-07 evening) the live run walks only the last 4 sweep candles (SweepDiv run fromI; same answer, t_live)
// was SWD_VERSION "1.8.1"   // (1.8.1, review 2026-12-07) the forming-candle marks are cleared each update again (SweepDivHost liveRec)
// was SWD_VERSION "1.8.0"   // (1.8.0, Rassul 2026-12-05 11:40 CT "ive been talking about MFI all this time") back to the 1.6.0 behaviour: sweep-divergence colours, no pullback divergence
// was SWD_VERSION "1.7.0"   // (1.7.0, Rassul 2026-12-05 11:30-11:33 CT "only look for pullback type divergences and color the indicator when they occur", "i dont need dots or anything else on the indicator, its purpose will be to identify divergences on different type of pullback tests") SweepDiv 1.7.0: the line is blue, red / green only from the earlier pivot to a Pb / Tst / Tbo / Toi pivot that diverges; the sweep-divergence colours are off
// was SWD_VERSION "1.6.0"   // (1.6.0, Rassul 2026-12-03 19:37 CT "ok build") SweepDiv 1.5.0: the context rule (both pivot closes vs the session VWAP, or the pullback after a Price Wave Rly), no gap
#define SWD_TITLE "LRA MOM v1.5.0 - live, repaints - Momentum 5 on the close, no smoothing, blue; green from the Momentum low since a swing low to the reclaim close when a swept swing low (3-bar ZigZag, up to 3 back) is reclaimed by a green close within 3 candles with Momentum holding above that low by 10% of its normal size, the reclaim closing above the session VWAP; red the mirror (closing below it). No settings."
static void swdStamp(cppExtension* p);
#include "SweepDivHost.h"
static void swdStamp(cppExtension* p) {   // gex-build reads the version from the next line
    p->setVersion("1.8.4");
}
