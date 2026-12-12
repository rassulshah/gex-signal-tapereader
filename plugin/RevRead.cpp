/*
 *  RevRead.cpp  --  Investor/RT RTX extension  lsRevRead  "Reversal Read"  0.24.0  (2026-11-23 14:18 CT: LevelMarks 1.14.0 - a Sw only on a major level, the 3-hour S / R as mark levels, the AR's ATR way; was 0.23.0  2026-11-23 09:34 CT: LevelMarks 1.13.0 / WyMarks 2.5.0 - the AR bar after a Cx; 0.22.1 2026-11-21 05:51 CT: LevelMarks 1.12.0 - no Sw on a data-release candle; 0.22.0 05:40 CT: LevelMarks 1.11.0 - no Sw on the RTH opening candle; 0.21.8 2026-11-20, 20:3x CT: LevelMarks 1.10.1 - a close ON the level before the attempt is no side, no Sw; 0.21.7 Rassul 16:44 CT "yes, use strict rule": LevelMarks 1.10.0 - a Sw needs a level nobody traded through (wicks count), labelled with the key level its candle crossed; 0.21.6 Rassul 14:20-14:26 CT "the 9:09 was a lonHi", "the sw candle clearly swept the Phrh key level": LevelMarks 1.9.0 - session levels counted from the candle that printed them, a poke that closes back leaves the level, combined names, labels 1hH / 1hL / PhrH / PhrL; 0.21.5 Rassul 13:15 CT "lets go with this": Book Flow back on top - bids / offers net, solid adding, hollow pulling, 2x+ normal labels - and the delta CHANGE alone below; 0.21.4 Rassul 11:58 CT: level marks without the order feed; 0.21.3 10:35 / 10:37 CT: Sw and I judged by their own candle at 20+, the I on named key levels only; 0.21.2 09:20 / 09:24 CT: the I is back - price badge I / level / strength and the strip letter; a candle that is a Sw and an I shows only the Sw; see RVS_VERSION for every version; 0.11.1: 2026-11-16: ratio = bigger side / smaller; 0.11.0: 2026-11-16: the bars are Book Flow; 0.10.1: 2026-11-16: AccumLogic 2.0.1; 0.10.0: 2026-11-16: accumulation / distribution = the simple rule, AccumLogic 2.0.0; 0.9.2: 2026-11-16: bars in a low pane; 0.9.1: 2026-11-16: the accumulation read is always shown (the last zone), + the quiet end and the other side building, AccumLogic 1.2.0; 0.9.0: accumulation / distribution zones + their read, AccumLogic.h; 0.8.0: lsSR runs in the background, SRBack.h; 0.7.0 2026-11-13)
 *
 *  Rassul 2026-11-11 21:13-21:33 CT: "I want to know how i can have indicators that tell this story so i can understand how and why it
 *  reveresed"; "i have the poc of the candle in a pane. i want you to create a similar pane that has each candles poc and also makes a dash
 *  ont he candle. in the indicator pane you can place the read as well as mark the candles with letters like c for climax, whether it is a
 *  buying or selling climax"; "it must be added to the nightly refinement"; "jumpstart this indicator for all markets and refine"; "pay
 *  attention to session, volatility times, location and context"; "key levels, volume levels, gamma levels, vwap, hbo and its tests (like the
 *  testing line), whether the market has a pb or its variant ... the hourly rotation and hbo and whether its pulling back, testing or going
 *  higher with the rotation"; "pay attention to the location of the poc in the candle"; 21:33 "go".
 *
 *  lsRevRead (this file)       - its own pane: one bar per candle = the lots at that candle's POC (IRT's volume at price), the number on top
 *      (green = more bought at the offer there, red = more sold into the bid), the story letters over the bars (C climax red / green, A
 *      absorbed, E exhausted, I initiation; no "?" - his choice 22:19 CT) and the read line of the newest story at the top.
 *      The story comes from the market-by-order feed in 10-second blocks (RevReadLogic.h); the context from the chart itself: session,
 *      volatility window, the hourly steps (lsStepTrend's rule: rotation, the HBO test line, pulling back / testing / going with it), the key /
 *      MenthorQ / volume level files and the session VWAP, and lsBreakout's decided Pb labels (SignalBoard fact E).
 *      Records: lsFlexLevels\RevRead\<MKT>-<spb>-<session>.csv (every step, every measurement; the nightly lra.rev_read scores them).
 *      Thresholds: lsFlexLevels\LRA-RevRead-<MKT>.csv (written by the nightly; defaults when absent).
 *  lsRevReadMarks (RevReadMarks.cpp: #define RVS_MARKS 1 + #include this file) - the price-chart overlay: a white dash on every candle
 *      at its POC price.
 *      (0.4.2, Rassul 2026-11-12 19:20 "can you check the CL because it is not showing") the POC bars / dashes fill from the newest 6000 candles (was: from the
 *      chart's oldest candle, so the candles on screen came last), and a pass runs on while it has used under 10 ms.
 *      (0.4.1, Rassul 2026-11-12 16:33 "tell me about reversal read for hourly how do we get that done"; 16:37 "Ok for hourly reversal read") on a
 *      60-MINUTE (or longer) chart the hold dots are drawn by themselves - the read that was measured on hourly candles (3,709 hourly
 *      extremes, 42 sessions x 7 markets: the extreme held 3 hours 65% at the strong tier against 30% for any; the story letters did not
 *      help on the hourly, so the hourly chart gets the dots only). The checkbox still decides the shorter charts.
 *      (0.4.0, Rassul 2026-11-12 07:07 / 07:12 CT) + the HOLD READ dots, OFF by default (settings: "Hold read dots"): a small red dot over a
 *      high / a green dot under a low that is likely done (rvs::holdOf, the strong tier only: the candle closed well back from its extreme,
 *      on heavy volume / after a long run / back inside the prior high or low). Closed candles only: a dot never changes.
 *      (0.5.0, Rassul 2026-11-13 07:05 "ok build" / 07:09 "the climax waits for the confirmation .. climax on one bar and then after that a green bar occurs
 *      confirming the climax"; 08:14 "buying climax (bearish) should be near the top of a green candle and selling climax (bullish) should be near the
 *      bottom of a red candle and both cases should be confirmed by the next bar") the letters of a story appear only when its climax is in the top
 *      third of a green candle / the bottom third of a red one (CX_LOC) and the NEXT candle closes beyond the climax candle's close the story's way
 *      (CX_CONFIRM 1); I (initiation) is the signal - bold and bright; C / A / E are drawn plain and dim; stories that begin as a test of a level with
 *      no climax are recorded only (LEVEL_SHOW); "Stop run of <level>" in the read is now "Flush / Push through <level>" (the stop run is SR's).
 *      (0.7.0, Rassul 2026-11-13 22:05-22:23 CT "this will be our reversal framework for local pivots", "make sure you can identify all of this in
 *      realtime", "go , but you must allow for variability and discovery as well") THE SIX CHECKS (rvs::Six): Buying fading, Big buyer -> Buyer trapped,
 *      Quick rejection, Bids pulled, Big seller, With trend - computed live from the order feed for the newest pullback lsBreakout decided (fact E:
 *      side + the pivot extreme) and, once lsBreakout posts its Rev candles (fact W: lo = the Rev candle, hi = the pivot candle, raw bar stamps),
 *      decided once at the Rev candle's close, recorded ("R6|" lines: raw values + candidate reads) and posted back as fact X (bar = the Rev candle's
 *      raw stamp, code = count x 1000 + check bits + 64 trapped, lo / hi = the big buyer's / big seller's price, val = the prior candle's extreme) for
 *      the "Rev N" label and the BT / P / S marks. The read on the right = "Rev N" + six lines, a green check / red x each; a white ratio (3.5x) over
 *      the volume bar of the big buyer / big seller. Cut-offs: lsFlexLevels\LRA-RevSix-<MKT>.csv (defaults = Nov 9-11).
 *  lsRevRead has no settings; lsRevReadMarks has two switches (POC dash, Hold read dots). No hovers, no text on the price chart. Order-feed letters exist from the moment the pane is on the chart (IRT has no
 *  order-by-order history); decided letters are reloaded from the session record after a restart. The POC bars / dashes cover all bars.
 */
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>
#endif
#include "irtsdk.h"
#ifndef LSPERF_PLUGIN
#ifdef RVS_MARKS
#define LSPERF_PLUGIN "RevReadMarks"
#else
#define LSPERF_PLUGIN "RevRead"
#endif
#endif
#include "PerfGuard.h"
#ifdef RVS_MARKS
#include "SettingsGuard.h"
#endif
#include "HostSlot.h"
#ifdef RVS_MARKS
#include "WyMarks.h"           // (0.18.0) the I on the candle (SDK-free, tests_wymarks)
#include "SeqAe.h"             // (0.62.0) the sequence record's A / E on the price candle (SDK-free, tests_seqae)
#include "SettingsSpec.h"
#include "SettingsHost.h"
#include "RevReadSettings.h"
#include <chrono>
#endif
#include "MarketKey.h"
#include "NearLevels.h"
#include "SignalBoard.h"
#include "StepTrendLogic.h"
#include "VwapTrendLogic.h"
#include "RevReadLogic.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include "CombRead.h"          // (0.15.0) the one read + the Cx rule - both plugins use it
#include "BsRead.h"            // (0.29.0) the buy / sell read
#include "WyRead.h"            // (0.17.0) the Wyckoff strip: E / A / Sp / Ut / I + their plain read
#include "WyMarks.h"           // (0.21.2) the pane writes the I lines with wyi::iLine (SDK-free, tests_wymarks / tests_rr0212)
#include "WyFreeze.h"          // (0.20.3) each finished session's wy lines, frozen (SDK-free, tests_wyfreeze)
#include <mutex>
#include <iterator>
#include "LevelMarks.h"
#include "HtfSr.h"             // (0.24.0) the 3-hour S / R walk (SDK-free) for LevelMarks 1.14.0
#include "ThrustDot.h"         // (0.44.0) the cyan thrust dot (SDK-free, tests_levelmarks/t_td100)
#include "EventCalLogic.h"     // (0.22.1) the scheduled releases (lsEventCal's list) - no Sw on a release candle        // (0.19.0) Bk / Sw / Cx + one level each, for the price candles (SDK-free, tests_levelmarks)
#include <sstream>
#include <string>
#include <vector>
#include <sys/stat.h>

static const double BF_RATIO_MIN = 1.2;
static const double BF_LABEL_X = 2.0;   // (0.21.5) a Book Flow label = the side's net 2x its normal or more   // (0.11.1) a Book Flow ratio label needs the bigger side 1.2x the smaller or more
static const bool ACC_READ_DRAWN = false;   // (0.12.0, Rassul 2026-11-17 06:03 CT "remove what is there currently now") the Accum / Distrib read is not drawn in the pane (the boxes on the price chart stay; the read stays in the status file)
static const bool RV_DRAW_BOOKFLOW = false;   // (0.29.0, Rassul 19:33 CT "i would also hide the book flow") hidden again; its numbers stay in the background
// was static const bool RV_DRAW_BOOKFLOW = true;   // (0.21.5, Rassul 13:15 CT "lets go with this") drawn again, on top   // was false   // (0.17.3, Rassul 09:29 CT "can we hide bookflow for now and just keep delta + change") the Book Flow half is not drawn - delta + change take the whole pane; Book Flow is still read in the background (the read, the Wyckoff springs)
static const bool STORY_TOP_LINE = false;   // (0.18.3, Rassul 2026-11-18 20:34 CT "there is a read in the signal strip for reversal that needs to be removed": when the story / Rev checks do not fit right of the last candle they are NOT written across the top (over the letter strip) any more
static const bool RV_DRAW_STRIP = false;  // (0.45.0, Rassul 2026-11-27 15:12 CT "the signals would be in the top strip replacing what is currently there", 19:07 "hide context"): the letter strip is not drawn - its letters are still computed and published (wy files, price badges); the top rows carry the read
static const bool TD_ON_CANDLE = false;   // (0.44.2, Rassul 2026-11-27 14:24 CT "add the dots only to the range bar instead of the candle") the thrust dot is drawn only in the Range pane (lsRangeRead); its "TD" lines are still written
static const bool RV_SHOW_I = true;    // (0.21.2, Rassul 2026-11-20 09:20 CT "im thinking of adding I back since it considers levels it should be ok.. add it", 09:24 "build": the I is shown again - strip and price badge - named key levels only (0.19.4); a candle that is also a Sw shows only the Sw)   // was false   // (0.19.5, Rassul 2026-11-19 15:34 CT "i think we should table away I for now. sweep is enough": the I is not shown - not in the letter strip, not on the candles (the wy file carries no I lines, so lsRevReadMarks and lsSDMO show none); the Sw is the mark. Set true to bring it back
static const bool RV_SHOW_BOOKFLOW = true;   // (0.11.0) the pane's bars: true = Book Flow (resting orders added - pulled, bids / offers), false = the candle's buy / sell volume (0.6.0 - 0.10.x)
#define RVS_VERSION "0.76.2"   // (0.76.2, 2026-12-11) PofWords 1.1.0: Price Wave's Tpoc / TLpoc badges read as pullbacks (a Tpoc used to void the badge words)
// was #define RVS_VERSION "0.76.1"   // (0.76.1) SRBack 1.2.1 (2026-12-10, the exchange replay: on a FILL, IRT's buySell is the AGGRESSOR's side - 100% of 821,726 Dec 8 fills: buySell 1 printed at the ask against a resting offer): the stop-run engine's buyers / sellers were swapped
// was #define RVS_VERSION "0.76.0"   // (0.76.0, Rassul 2026-12-06 19:35 CT "get rid of the CX badge"): lsRevReadMarks draws no Cx / Cx? badge on the candles (RM_CX); the climax is still decided and written (the BI after a Cx and the nightly use it)
// was #define RVS_VERSION "0.75.0"   // (0.75.0, Rassul 2026-12-06 09:40 CT "go" on the Stop Run Study, 09:44 / 09:45 "the SR Lon lo was already swept on the move lower", "how can you have stops below a level that is already ran ?"): the background stop-run engine (SRBack 1.2.0, SRLogic 1.3.0) also finds the STOPS of every run from the order feed - chains of aggressive orders 1 ms apart, the market's own rule and size - with the visit (only the first push through a level is a stop run) and publishes them (LRA_SRS_<MKT>) for Price Wave's SR box; nothing new drawn here
// was #define RVS_VERSION "0.74.0"   // (0.74.0, Rassul 2026-12-05 11:02 CT "update the read info box of the stop run indicator to describe the tags on the pullbacks with their detail", "ok.. to all including prior"): the info box adds the newest Price Wave pullback badge (Pb / Tst / Tbo / Toi) and Rly / Cob with their order-flow letters in words (banner LRA_POF_ from lsSweepCobZig 1.48.0, PofWords.h); the top-left note ("no order feed" / "waiting for orders") goes under the Stop run rows (it was drawn over them)
// was "0.73.0"   // (0.73.0, Rassul 2026-12-04 09:14 CT "make the signals section with a gray background. in the stop run line put the level name first like PhrL Moderate stop run"): the Signals strip on a gray band; StopRunRead 1.1.3 (the level first)
// was #define RVS_VERSION "0.72.4"   // (0.72.4, Rassul 2026-12-04 07:16 CT "do it"): ThrustDot 1.2.0 - the candle right after the leg's extreme gets the thrust dot too (the ZigZag confirms the pivot candles later)
// was #define RVS_VERSION "0.72.3"   // (0.72.3, Rassul 2026-12-03 19:18 CT "remove the line": the gray hit-back rule line is no longer drawn in the stop run pane)
// was #define RVS_VERSION "0.72.2"   // (0.72.2, Rassul 2026-12-03 19:15 CT) StopRunRead 1.1.2: the Absorbed line opens with its size word (Light .. Huge); the Hit back text on that line is cut to the room left instead of not drawn
// was #define RVS_VERSION "0.72.1"   // (0.72.1, Rassul 2026-12-03 19:14 CT "show less information in the info box for the stop runs") StopRunRead 1.1.1: the box has no Depth / Reclaim / Odds rows
// was #define RVS_VERSION "0.72.0"   // (0.72.0, Rassul 2026-12-03 18:11 CT "go for all" on the independent review) OrderFlowFeed 1.21.0: the pane state is made from calc only (a state made in draw was rebuilt every draw - with a new order-feed subscription and timer - after calc stopped at 10:32 on Dec 3: 1.6 GB); the feed read behind an access-violation guard; the stop-run / Rev raw hook runs in chart context (not on the 250 ms clock, where IRT may deliver another chart's context); the Rev order record keeps 24 candles and 20,000 merged fills a candle (was 40 / 200,000); status STATE_NEW
// was #define RVS_VERSION "0.71.1"   // (0.71.1, Rassul 2026-12-03 17:32 CT "put absorbed and hitback on one line": the stop-run read is 2 lines - Stop run / Absorbed + Hit back; the bars get the row back)
// was #define RVS_VERSION "0.71.0"   // (0.71.0, Rassul 2026-12-03 17:14 CT "did you add it to the improvement process to improve stop runs, hitback etc. identification detection", "go") SELF-IMPROVING stop-run pane (StopRunRead.h 1.1.0): the hit back line / window and the Odds row per market from the nightly lra.stop_run_tune - lsFlexLevels\\LRA-StopRun-<MKT>.csv, strict, re-read on change every 30 s, compiled values when absent or refused; status line STOP_RUN_TUNE says which and why
// was #define RVS_VERSION "0.70.0"   // (0.70.0, Rassul 2026-12-03 15:58-16:12 CT "show the value of the stoprun as a spike and then maybe the hitback", "even local stop runs ... would be meaningfull", "it would only show against a level", "update the read on top as well as in the infobox", "it should have order flow data", "indicate magnitude, like Big buyer ... Strong Hitback", "build"; mockup claude.ai/artifact/Rg25jyDQx43XsnN8haHscg v7) the STOP RUN pane (StopRunRead.h 1.0.0, SeqMarks 1.10.0): per run through a key level (SR) or a local swing (sr) one spike = the stops' burst, then ONE hit-back bar on the first of the 3 candles after it with the defender's market or resting orders 1.9x+; the read = Stop run / Absorbed / Hit back with magnitude words; the info box = the run's rows; the pressure bars, Cause / Effect and the big-order half are gone; local letters back in the Signals strip
// was #define RVS_VERSION "0.69.0"   // (0.69.0, Rassul 2026-12-03 14:39-14:54 CT "keep it more focused on the major stop runs", "stopruns that are being accumulated", "you can keep F", "ok.. build"; study claude.ai/artifact/TsQ2sjgtxz4epcpyB7gQPm) SeqMarks 1.9.0 FOCUS: the Signals strip shows key-level runs only - SR / F on the run candle, A (attackers 2x+, closed back inside), HL (defender book net 1.9x+ vs the 20 candles before, run candle + 2), R, U drawn gold as a warning; no H and no local letters; a run is grey until it has A or HL
// was #define RVS_VERSION "0.68.0"   // (0.68.0, Rassul 2026-12-02 23:21 CT "get rid of the Abs badge"): lsRevReadMarks draws no Abs badge (RM_ABS) - still decided and written
// was #define RVS_VERSION "0.67.0"   // (0.67.0, Rassul 2026-12-02 14:37-14:40 CT "didn't i ask you to get rid of the BK", "go"): lsRevReadMarks draws no Bk badge (RM_BK) - still decided and written
// was #define RVS_VERSION "0.66.0"   // (0.66.0, Rassul 2026-12-02 13:45-14:03 CT "here should be a rev"): lsRevReadMarks draws no Rev badge (RM_REV) - the Rev is lsSweepCobZig's now (after a Pb / Lvp, a blue-dot candle); still decided and written
// was #define RVS_VERSION "0.65.3"   // (0.65.3, Rassul 2026-12-02 08:08 CT "also get rid of the BI badge"): lsRevReadMarks draws no BI (still decided and written)
// was #define RVS_VERSION "0.65.2"   // (0.65.2, Rassul 2026-12-02 07:53 CT "coordinate all the badges so they dont conflict"): lsRevReadMarks also keeps its tags clear of lsSweepCobZig's labels and Lvp / Pb / Rly badges as drawn (SignalBoard 'S'), and draws no Tst, FT or I badge (07:58-08:00 CT "remove the Tst badge so it doesn't conflict with the pb", "remove the FT also", "remove I also"); all still decided and written; only the first Bk of each ZigZag wave is drawn (08:00 CT "keep only one BK per wave")
// was #define RVS_VERSION "0.65.1"   // (0.65.1, Rassul 2026-12-02 05:49 CT "it can be 2. or 3."): ThrustDot 1.1.0 - the cyan thrust dot needs Thrust >= 1.20 OR PIC >= 1.20 (was both)
// was #define RVS_VERSION "0.65.0"   // (0.65.0, Rassul 2026-12-02 05:22-05:29 CT "show the signals live and repaint them as needed"): the sequence letters (A / E, sr / r / u ...) of the FORMING candle are drawn live in the Signals strip (judged as if it closed now; repaints; never recorded) and its A / E go to RevRead\\sqmlive-<MKT>-<spb>.txt for lsRevReadMarks
// was #define RVS_VERSION "0.64.0"   // (0.64.0, Rassul 2026-12-01 21:35-21:37 CT "require the reclaim to be above the vwap for exhaustion (green bullish) and vice versa", "yes, for the E exhaution"): SeqMarks 1.8.0 - the E only when its reclaim candle closes above the session VWAP (bullish) / below it (bearish); the session VWAP = lsSessionVWAP's (SessionVWAPLogic.h)
static const bool SQ_LIVE = true;
static const bool RM_BK = false;    // (0.67.0) no Bk badge on the candles (14:40 CT "go")
static const bool RM_ABS = false;   // (0.68.0) no Abs badge on the candles (23:21 CT "get rid of the Abs badge")
static const bool RM_REV = false;   // (0.66.0) no Rev badge (14:03 CT): the Price Wave Rev (lsSweepCobZig) is the one Rev on the chart
static const bool RM_FT = false;    // (0.65.2) nor the FT (07:59 CT "remove the FT also"); both still decided and written
static const bool RM_I = false;     // (0.65.2) nor the I (08:00 CT "remove I also")
static const bool RM_ONE_BK = true;  // (0.65.2) one Bk per ZigZag wave and side (08:00 CT "keep only one BK per wave")
static const bool RM_CX = false;    // (0.76.0) no Cx / Cx? badge on the candles (2026-12-06 19:35 CT "get rid of the CX badge")
static const bool RM_BI = false;    // (0.65.3) nor the BI (08:08 CT "also get rid of the BI badge")
static const bool RM_TST = false;   // (0.65.2) lsRevReadMarks draws no Tst badge (07:58 CT); true brings it back   // (0.65.0) false = the 0.64.0 rule: letters on closed candles only
// was #define RVS_VERSION "0.63.0"   // (0.63.0, Rassul 2026-12-01 18:46-18:48 CT "instead of having a stops strips below the bars , use it to for the signals", "you can have other signals as well like h sr etc. so all the signals will be there", mockup signals-strip.html): the strip under the bars is the SIGNALS strip - every sequence letter (sr / r / h / hl / u / f / A / E, key and local) sits there in its candle's column, up to 2 rows (the first by priority on top), green / red; the Stops values are gone and nothing is written over the bars
// was #define RVS_VERSION "0.62.0"   // (0.62.0, Rassul 2026-12-01 10:53 CT "i want the signal like E or A also on top of the green reclaim candle", 11:29 "go", mockup reclaim-marks.html: lsRevReadMarks draws the sequence A / E on the price chart - over the green reclaim candle of a bullish sweep, under the red one of a bearish sweep, a plain bold letter placed first by its candle; read from RevRead\sqm-<MKT>-<spb>.txt (SeqAe.h 1.0.0); the pane keeps its letters)
// was #define RVS_VERSION "0.61.0"   // (0.61.0, Rassul 2026-12-01 07:28-08:04 CT "you need a burst", "only show the stop value if the bar is crossing the level", "no red close below the level", "put a where thiere is absorbtion", "mark with an E", "okay build": SeqMarks 1.7.0 - a local sweep needs no red close beyond the swing before the reclaim; sr only when the stops fired on a crossing candle; A / E on the reclaim candle; the strip shows a swing's stops on crossing candles only) (0.60.3: the Stops strip shows on panes 60 px tall or more, was 150) (0.60.2, 20:18 CT: the Hit back line shows the read candle's own bright / dark bar; the read box keeps the run's strongest) (0.60.1, 17:38 CT "also have F for fuel": the local f - fuel against the broken swing) (0.60.0, Rassul 2026-11-30 17:27 CT "its right .. build": SeqMarks 1.6.0 - a local sr by structure (first break of an eligible pivot + a coloured close back within 3), drawn on the break candle; sell stops only under lows, buy stops only over highs) (0.59.1, 17:17 CT "why does 1:33 have 1.1 when it doesnt run an upwave high level ?": SeqMarks 1.5.1 - a key level counts only when untouched in the 10 candles before the push)
// was #define RVS_VERSION "0.59.0"   // (0.59.0, Rassul 2026-11-30 17:03 CT "a reclaim must also consider color": SeqMarks 1.5.0 - R / r and the close back that confirms an sr need the candle colour of the defender)
// was #define RVS_VERSION "0.58.3"   // (0.58.3, Rassul 2026-11-30 16:46 CT "fix": SeqMarks 1.4.3 - a key level price just fell / rose through from far beyond is not a run (no SR / U / strip value on it))
// was #define RVS_VERSION "0.58.2"   // (0.58.2, Rassul 2026-11-30 16:42 CT "so then put a a U in the strip": SeqMarks 1.4.2 - the strip prints U where the stops of a broken level are used up)
// was #define RVS_VERSION "0.58.1"   // (0.58.1, Rassul 2026-11-30 16:39 CT "lets cap it to 5 candles": SeqMarks 1.4.1 - the stops strip follows a broken level for 5 candles)
// was #define RVS_VERSION "0.58.0"   // (0.58.0, Rassul 2026-11-30 14:47-16:12 CT "just show a strip below the indicator with values like 1.2", "filtering the display of stops only for the bars that are penetratign a level", "ok lets go with your recommendation": the STOPS strip - one row of values at the bottom of the pane (SeqMarks 1.4.0 stopVal): red = sell stops under a broken low, green = buy stops over a broken high, 1.0+ only, only on candles trading beyond the broken level)
// was #define RVS_VERSION "0.57.0"   // (0.57.0, Rassul 2026-11-30 14:11-14:12 CT "why wouldn't the bright green be the hitback market ?", "yes .. lets make it simple like that": SeqMarks 1.3.0 - h = the bright bar at 1.9x, hl = the dark bar at 1.9x, on the defender's side; the line "Hit back: market x (1.9x)   limit x (1.9x)"; the big-order lots stay in the read box)
// was #define RVS_VERSION "0.56.1"   // (0.56.1, Rassul 2026-11-30 13:45 CT "make sure the badges are not on top of the zig zag value": the price-chart tags go around the ZigZag values (lsSweepCobZig: under a pivot low, over a pivot high) - their boxes are taken
// was #define RVS_VERSION "0.56.0"   // (0.56.0, Rassul 2026-11-30 12:50-12:53 CT "did you see hit back ?", "i need to know the hitback and how strong the hitback is for both stop runs and swing runs, this must clearly be indicated": SeqMarks 1.2.0 - H / h measured on the run itself with its strength ("H 1.4x"), HL / hl with its strength, the local steps from the break candle)
// was #define RVS_VERSION "0.55.1"   // (0.55.1, Rassul 2026-11-30 12:38 CT "check es and nq and tell me if we had a stop run and reverse.. becasue it is not showing a sr": SeqMarks 1.1.1 - bursts of 10x+ (readings taken with no baseline after a restart) no longer count in the typical key-level run; they had pushed it to ~20x, so no real run of the day could pass (NQ 12:30 above ONH, 2.3x, 59 orders)
// was #define RVS_VERSION "0.55.0"   // (0.55.0, Rassul 2026-11-30 11:40-12:00 CT "use a small case sr", "it is conflicting with breakouts", "the nq has the right look", "ok build ... major key levels with capital letters and minor with lower case") the LOCAL stop-run sequence in lower case - sr / u / h / hl / r - SeqMarks.h 1.1.0: an eligible ZigZag pivot swept on a 1.0x+ burst and closed back within 3 candles (a break that keeps going = a breakout, no letter); the sr is decided at the reclaim candle and drawn on its burst candle
// was #define RVS_VERSION "0.54.0"   // (0.54.0, Rassul 2026-11-30 09:28-09:31 CT "i like to see the entire process like the SR the HL and when there are no more stops", "also F for fuel", "lets include H and R for reclaims", SR "On the stops candle", "go and make sure you design it right"; StopRun-Sequence-Mockup.html) the stop-run SEQUENCE on the bars - SeqMarks.h 1.0.0: SR on the candle where the stops fired through a key PRICE level, then F / U / H / HL / R on the candles where each happened, at most 2 letters per candle, recorded in RevRead\\sqm-<MKT>-<spb>.txt and drawn from the record (no repaint); the old SR on the reversal candle is not drawn; no local-swing letters
static const bool RV_SEQ_MARKS = true;
static const bool RV_SPIKE = true;   // (0.70.0) the STOP RUN pane: spike + one hit-back bar per run, the 3-line read and the info box (StopRunRead.h); the pressure bars, Cause / Effect and the big-order Hit back half are not drawn
// was #define RVS_VERSION "0.49.1"   // (0.49.1, Rassul 2026-11-28 20:25 CT "The indicator should be self learning and adapting", 20:29 "Go") the pane reads the nightly's tuned thresholds per market - lsFlexLevels\\LRA-RevReadTune-<MKT>.csv from lra.revread_review (SR mark minimum, H ratio and size, the time-of-day label threshold): strict, banded around the compiled values, all or nothing, re-read on change every 30 s; status line TUNE says which values are in force and why. HitBack.h 1.2.0, PressRead.h 1.0.14. (0.49.0, Rassul 2026-11-28 19:12-20:17 CT "whay are you not checking everything", "isn't thee a minimum threshold . 1.2 is not it", "these bars are huge . why didn't you color them", "Go. Finish up the model so I can restart irt and check the hod lod for multiple markets this week"): ONE YARDSTICK PER HALF, the SEHWAT model's own rules (HitBack.h 1.1.0, per market from the 333-session study). TOP: market (delta) and limit (book) bars vs the NORMAL FOR THAT TIME OF DAY (same clock time +-1 candle on the earlier sessions: delta from the candle store, the book from the earlier sessions' order records; label at the market's threshold ES 2.1 NQ 2.1 CL 2.1 GC 2.8 HG 3.5 NG 2.4 6E 2.7; too little history = the 14-candle height, no label); the SR mark no longer needs a label under it. BOTTOM: the HIT BACK = the defender's big orders since the RTH session's running low / high printed vs the pushing side's, 8 candles; height = min(ratio / 2, lots / the market's size), a line at the rule (2x and ES 1,039 NQ 489 CL 135 GC 88 HG 30 NG 100 6E 133 lots), grey under it, green / red with its ratio and one "H" when met (OrderFlowFeed 1.20.0 Rec.hbLo / hbHi; hb-<MKT>-<spb>.txt lines carry the after-low / after-high lots); (0.48.1, Rassul 2026-11-28 19:35-19:54 CT "stop run reuqires price levels only", "a boderate should be 1 to 1.5x . .5-1 is light", "i need it all implemented"): PressRead.h 1.0.13 - a key-level stop run counts only through a PRICE level (MenthorQ / options levels and the VWAP bands are not), the words Light 0.5-1x / Moderate 1-1.5x of the typical run, the SR mark needs Moderate+ (1.0x); (0.48.0, Rassul 2026-11-28 17:56-18:00 CT "since we already have a market and limit comparison do we need a seperate hitback below", "it can be consdiered 1 indicator. ok.. lets build it", "go"): the pane's lower part = HIT BACK (HitBack.h 1.0.0) - per closed candle one bar = big buys - big sells (the SEHWAT big size: ES 56, NQ 27, CL 50, GC 30, HG 30, NG 50, 6E 123 lots; OrderFlowFeed 1.19.0 Rec.hbC) vs the mean |net| of the 14 candles before (floor = the big size), up from zero, green / red, a ratio at 1.9x+; kept per candle in RevRead\\hb-<MKT>-<spb>.txt (back after a restart; live only, IRT has no order history); the pressure bars and the read are unchanged
// was #define RVS_VERSION "0.47.0"   // (0.47.0, Rassul 2026-11-27 23:11-23:25 CT: the info box = Stops (used up?) / Trapped (fuel) / the winning side (defense) / the losing side - TurnBox.h 1.0.0; the gold rows and the old buy / sell read removed)
// was #define RVS_VERSION "0.46.5"   // (0.46.5, Rassul 22:51 CT "i don't have the 9:09 signal": SR back to Moderate+ runs - PressRead 1.0.12)
// was #define RVS_VERSION "0.46.4"   // (0.46.4, Rassul 22:49 CT "yes go": the SR mark needs a Strong+ stop run (1.5x+ its typical) - PressRead 1.0.11)
// was #define RVS_VERSION "0.46.3"   // (0.46.3, Rassul 22:22 CT: SR only on a reversal candle off a pivot that ended a move - PressRead 1.0.7)
// was #define RVS_VERSION "0.46.2"   // (0.46.2, Rassul 22:19 CT "didn't you find a stop run between 10 and 10:30?": when two ratio labels touch, the one carrying SR stays)
// was #define RVS_VERSION "0.46.1"   // (0.46.1, Rassul 2026-11-27 22:18 CT "get rid of the A, its making things messy": A not drawn (still computed); 12 px kept over the labels for SR)
static const bool RV_DRAW_A = false;
static const bool RV_TURN_BOX = true;   // (0.47.0) the info box = TurnBox.h's four lines (the gold rows and the old buy / sell read are not drawn)   // (0.46.1) the A (absorption) marks over the bars - off (Rassul 22:18 CT)
// was #define RVS_VERSION "0.46.0"   // (0.46.0, Rassul 2026-11-27 21:39-22:03 CT: SR only on the first bar since the pivot whose low is below the pivot candle high (PressRead 1.0.6); "add an SR on top of the ratio" (a reclaimed stop run of lows over green ratios / highs over red), "add an A for absorbtion signals on bars", stop runs measured vs their own kind ("1.1x typical", Moderate+, local 2+ ticks) - PressRead 1.0.5)
// was #define RVS_VERSION "0.45.4"   // (0.45.4, Rassul 2026-11-27 20:19 CT "call Context: Stop Run instead" - PressRead 1.0.4)
// was #define RVS_VERSION "0.45.3"   // (0.45.3, Rassul 2026-11-27 20:17 CT stop runs of lows for bullish reads, highs for bearish; flip effect = price - PressRead 1.0.3)
// was #define RVS_VERSION "0.45.2"   // (0.45.2, Rassul 2026-11-27 20:12 CT "Moderate stop run below HVL at <time> with 2.2x burst" - PressRead 1.0.2)
// was #define RVS_VERSION "0.45.1"   // (0.45.1, Rassul 2026-11-27 20:11 CT "Moderate stop run below HVL with 2.2x burst at <time>": the stop-run context ends with the run candle's time - PressRead 1.0.1)
// was #define RVS_VERSION "0.45.0"   // (0.45.0, Rassul 2026-11-27 15:06-19:31 CT, mockup DeltaChange-mockup.html v41, "yes" 19:31) PRESSURE bars (PressRead.h 1.0.0): delta vs normal (bright green / red) + bids net - offers net vs normal (dark green / red), a ratio at 1.9x+; at the top "Cause: ... => Effect: ..." (the one direct cause of the price move) and, near a stop run, "Context: <Light..Huge> [local] stop run below / above ... with N.Nx burst" (key-level runs compared with key-level runs, local with local); gold Delta / DCh / Change / Pts/1k / Icebergs / Book rows over the read; the letter strip not drawn (still computed and published)
// was #define RVS_VERSION "0.44.2"   // (0.44.2, Rassul 2026-11-27 14:24 CT) the thrust dot only in the Range bar, not on the candle
// was #define RVS_VERSION "0.44.1"   // (0.44.1, Rassul 2026-11-27 13:47 CT "add these requirements") LevelMarks 1.32.0: the BI also needs Thrust >= 1.20 and PIC >= 1.20
// was #define RVS_VERSION "0.44.0"   // (0.44.0, Rassul 2026-11-27 12:38-12:44 CT "a blue cyan dot on a green candle that has its low below the high of the down pivot and vice versa, that has its thrust and pic greater than or equal to 1.2", "in the range bar and in the candle in the middle", "1. yes 2. every 3. all 4. no repaint") ThrustDot 1.0.0: "stamp|TD|dir" lines; lsRevReadMarks draws the cyan dot in the middle of the candle body, lsRangeRead in the middle of its bar
// was #define RVS_VERSION "0.43.2"   // (0.43.2, Rassul 2026-11-27 10:29 CT "it needs to be a level that wasnt run") LevelMarks 1.31.2: a BI level untraded since it formed (Asia / London included)
// was #define RVS_VERSION "0.43.1"   // (0.43.1, Rassul 2026-11-27 10:19 CT) LevelMarks 1.31.1: a BI's high above the prior candle's high (bearish: low below the prior low)
// was #define RVS_VERSION "0.43.0"   // (0.43.0, Rassul 2026-11-27 09:50-10:00 CT "consolidate AR and Vob (t) into a new BI (Break In) signal", "its the green one after the lod", "go", "ok" = BVMax or BRMax 20+; BI-mockup.html) LevelMarks 1.31.0 / WyMarks 2.9.0: + the BI badge (BI / level / V or R strength); VOB / VOT and AR not drawn
// was #define RVS_VERSION "0.42.0"   // (0.42.0, Rassul 2026-11-26 17:21 CT) LevelMarks 1.30.0: Asia 6:00 PM - 2:00 AM CT (was 1:00 AM)
// was #define RVS_VERSION "0.41.0"   // (0.41.0, Rassul 2026-11-26 13:36-13:40 CT) LevelMarks 1.29.0: a Cx only at the HOD / LOD stats levels + weekly levels
// was #define RVS_VERSION "0.40.0"   // (0.40.0, Rassul 2026-11-26 13:06-13:16 CT) LevelMarks 1.28.0: a Cx only at a level the climax (and the pivot candle after it) did NOT close beyond
// was #define RVS_VERSION "0.39.0"   // (0.39.0, Rassul 2026-11-26 12:40 / 12:45 CT "cx ... requires a level", "A") LevelMarks 1.27.0: a Cx / Cx? only when a level is inside its candle
// was #define RVS_VERSION "0.38.0"   // (0.38.0, Rassul 2026-11-26 12:23 CT "why is this not a cmx" - ES 10:15 AM) LevelMarks 1.26.0: a sweep candle too light for a VOB / VOT (BVMax < 99) no longer blocks its Cx / Bk
// was RVS_VERSION "0.37.0"   // (0.37.0, Rassul 2026-11-25 16:46-16:59 CT "You know I'm looking for high volume rejection from an attempted break of a level", "In this case we should use 99+ bvmax", both sides (answered 17:00)) LevelMarks 1.25.0: VOB / VOT = BVMax 99+, both sides
// was RVS_VERSION "0.36.2"   // (0.36.2, Rassul 2026-11-25 16:10 CT "thats a problem .. lets just use BVMax 20+") LevelMarks 1.24.2: VOB / VOT strength = BVMax 20+ again
// was RVS_VERSION "0.36.1"   // (0.36.1, Rassul 2026-11-25 16:04 CT "the vob / vot strength requires BV 20+") LevelMarks 1.24.1: the VOB / VOT strength = BV (all candles), was BVMax
// was RVS_VERSION "0.36.0"   // (0.36.0, Rassul 2026-11-25 14:28-14:29 CT "relabel sweep to VOB (volume off the bottom) and VOT (Volume off the top)") the Sw mark is DRAWN as VOB (bullish, under a low) / VOT (bearish, at a high); the files keep the code "Sw"
// was RVS_VERSION "0.35.0"   // (0.35.0, Rassul 2026-11-25 13:56-14:00 CT "tighten strength to reuire the bigest volume in at least 20 bars", "go") LevelMarks 1.24.0: a Sw needs its own candle's BVMax >= 20 (volume only)
// was RVS_VERSION "0.34.0"   // (0.34.0, Rassul 2026-11-25 13:11 CT "bearish sweeps use highs and bullish sweeps use lows") LevelMarks 1.23.0
// was RVS_VERSION "0.33.0"   // (0.33.0, Rassul 2026-11-25 11:39 CT "so lets update the rule to current session") LevelMarks 1.22.0: in the day session a Sw needs its level untouched only since the RTH open (was: since the level formed) - GC 11:24 AM AsiaLO now a bearish Sw; overnight sweeps unchanged
// was "0.32.0"   // (0.32.0, Rassul 2026-11-25 08:39-08:49 CT) LevelMarks 1.21.0: Bk on the last completed 3-hour bar's high / low (3hH / 3hL); the break candle = volume OR range bigger than the candle before, every level
// was "0.31.0"   // (0.31.0, Rassul 2026-11-24 21:23-22:39 CT "i dont want repetitive information in the read", "everything else is a go" on reads-conclude-mockup.html v30): the buy / sell read concludes (BsRead 2.0.0) - who is in control, delta against price (trapped), strong side + delta flip, drying up
// was "0.30.0"   // (0.30.0, Rassul 2026-11-24 20:46-20:54 CT "add the question each answers to the read", "make the update for magnitude also so everything is covered", "go"): the buy / sell bars' DARK part = lots from big orders (S20+, OrderFlowFeed 1.18.0 Rec.bigC); the read's big-order line (BsRead 1.1.0) and a grey column with each line's volume-model question
// was #define RVS_VERSION "0.29.0"   // (0.29.0, Rassul 2026-11-24 19:31-19:44 CT "should this be updated to buy and sell volume instead", "i would also hide the book flow", "i would read the volume, then the buy sell vol, then the absorbtion volume", "Go" on panes-read-mockup.html) the pane: Book Flow hidden, the delta-change bars replaced by BUY / SELL VOLUME bars (both up from zero, "biggest in N" from 10), the read = who hit whom (BsRead.h); the signal strip and every mark unchanged
// was #define RVS_VERSION "0.28.1"   // (0.28.1, Rassul 2026-11-24 16:01 CT "bullish breaks are of highs and bearish breaks are of lows") LevelMarks 1.20.0: a Bk is drawn only through a level on its own side (a high for a bullish Bk, a low for a bearish one; Open / POC either way)
// was #define RVS_VERSION "0.28.0"   // (0.28.0, Rassul 2026-11-24 12:21 CT "use the third line which currently has the percentage .. show mockup", 12:51 "2. do the test", "3. yes"; tst-line3-mockup.html) LevelMarks 1.19.0 / WyMarks 2.8.0 / WyRead 1.11.0 / RevReadLogic 0.17.0 / lsTurn 1.6.0: the Tst badge's 3rd line = A+E / E / A! / blank (absorption and exhaustion at the Tst pivot) instead of the retrace %, decided once and kept in RevRead\\tstl3-<MKT>-<spb>.txt; the Abs badge's P line always shown once known
// was #define RVS_VERSION "0.27.0"   // (0.27.0, Rassul 2026-11-24 11:12 CT "ok. build this", abs-badge-mockup.html v15) LevelMarks 1.18.0 / WyMarks 2.7.0 / RevReadLogic 0.16.0: the Abs badge - effort without result at the first test of a Bk level (Abs / Low 21% or Top 21% / P16 from lsTurn), "Abs/Ex?" when lsTurn saw the attackers' last minute fade, and the next candle's "Ex" (attackers 0.5x or less, closed further away); written "stamp|Abs|..." / "stamp|Ex|dir" in wy-<MKT>-<spb>.txt
// was #define RVS_VERSION "0.26.0"   // (0.26.0, Rassul 2026-11-24 08:33-09:01 CT "go for hourly pivots and 4h high and lows", "go for bk with hourly pivots and 4 hour highs and lows") LevelMarks 1.17.0: the pane also walks the HOURLY PIVOTS (1-hour 1-bar High / Low ZigZag, standing R1 R2 S1 S2) and the last completed 4-HOUR bar's high / low over the chart's closed candles and hands them to the Bk (HpH / HpL / 4hH / 4hL, Bk only, biggest volume in 5+); Sw / Cx / I unchanged
// was #define RVS_VERSION "0.25.0"   // (0.25.0, Rassul 2026-11-23 23:18 CT "the CX came late .. why ?", 23:20 "go") LevelMarks 1.16.0 liveCx: the climax candle shows "Cx?" from its own close while it is the extreme of the running leg (RevRead\\wylive-<MKT>-<spb>.txt, drawn by lsRevReadMarks); the Cx is unchanged
// was #define RVS_VERSION "0.24.1"   // (0.24.1, Rassul 2026-11-23 19:54 CT "why isnt this a cmx ?", 20:16 "go") LevelMarks 1.15.0: the Cx look-back reaches into the 20 candles before the session (run() preV)
// was #define RVS_VERSION "0.24.0"   // (0.24.0, Rassul 2026-11-23 14:00-14:18 CT 'for SW signal it needs to cross a major level like a session or pd pf  weekly or 3h S1 S2 , R1 R2 level etc', 'no the bk and tst can also include hourly', 'for the AR badge ,   if the Green bar is bigger than the ATR and its high is above the cmx bar with the hevy volume , it is also valid AR', 'build': LevelMarks 1.14.0. The pane walks the 3-hour S / R (HtfSr.h - the lines lsHtfSR draws, the Limit Profile's levels) over the chart's closed candles and hands every session the levels standing before each candle; no new file, nothing read from another indicator)
// was "0.23.0"   // (0.23.0, Rassul 2026-11-23 09:25 CT 'i want you to implement the AR which is an automatic rally bar that occurs after a cx . so if there is a climax, and there is a bar that has its low below the pivot high and is within 3 bars of the pivot and has a BRMax of at least 10. so if the cx was in a downwave , the ARbar would have to be green', 09:26 'the AR bar should also have a strength line', 'here is a decent example' (NQ 11-23 6:51 AM, the green candle after the 6:48 pivot low; Cx 6:45), 09:34 'go'; mockup ar-mockup.html) the AR: LevelMarks 1.13.0 arCands (per session, next to seq) + arPick (after the strength lines), written to the wy file as stamp|AR|dir||0|strength and drawn by the marks half as a badge (WyMarks 2.5.0); every other reader of the file skips the new code
// was "0.22.1"   // (0.22.1, Rassul 2026-11-21 05:51 CT "we can skip data release for sweeps, they shouldnt qualify") LevelMarks 1.12.0: a candle holding a scheduled release (Event Calendar list) is never a Sw   // was "0.22.0"   // (0.22.0, Rassul 2026-11-21 05:40 CT "we need to remove opening candle as a candidate for sweeps") LevelMarks 1.11.0: the RTH opening candle is never a Sw   // was "0.21.8"   // (0.21.8) LevelMarks 1.10.1 - no Sw when the close before the attempt sits exactly on the level   // was "0.21.7"   // (0.21.7) LevelMarks 1.10.0   // was "0.21.6"   // (0.21.6) LevelMarks 1.9.0   // was "0.21.5"   // (0.21.5) the split pane: Book Flow on top, delta change below   // was "0.21.4"   // (0.21.4, Rassul 2026-11-20 11:54 / 11:58 CT "go": NG 8:03 Sw ONH was not drawn - with no order-by-order feed the engine never started and the level marks had no key levels) the key levels for Bk / Sw / I / Cx come from the level files when the order engine is not running; nothing else changes
// was "0.21.3"   // (0.21.3, Rassul 2026-11-20 10:34-10:37 CT "the red sweep bar doesnt meet the threshold.. fix", "I should only be on key levels that are named like overnight etc.. and we should have a 20 threshold just like sweeps"): a Sw needs ITS OWN candle at BVMax / BRMax 20+ and shows that candle's strength (LevelMarks 1.8.0); an I needs a session / PD / PF / volume / weekly level (no hour levels) and its own candle at 20+
// was "0.21.2"   // (0.21.2, Rassul 2026-11-20 09:20 CT "im thinking of adding I back since it considers levels it should be ok.. add it and also add the mark to the signals line in reversal indicator, add the badge for it also and include the level and strength line, if both sweep and i are true, only show sweep", 09:24 "build"; mockup i-badge-mockup.html): the I is back (RV_SHOW_I true; named key levels only, as 0.19.4) - on the price chart a badge like Bk / Sw (I / its ONE level by the Bk / Sw priority / strength V or R from 10 up), green UNDER a bullish candle, red OVER a bearish one (WyMarks 2.4.0); on the strip after Sp / Ut (WyRead 1.9.0: the strip's I / B / C come from the published wy lines, so strip and chart agree); a candle that is a Sw AND an I of the same direction shows only the Sw (badge + strip) - the I is written to the wy file with a 7th field "Sw" for the nightly (LevelMarks 1.7.0 iUnderSw)   // was "0.21.1"   // (0.21.1, Rassul 2026-11-20 07:50 CT "update the sweep threshold to 20": a Sw needs BVMax or BRMax >= 20 (was 10) - LevelMarks 1.6.0; the strength line still shows from 10 up)   // was "0.21.0"   // (0.21.0, Rassul 2026-11-20 05:52 CT "ok.. you decide and add it. you can also add for example b for break and c for climax etc."): the letter strip gets B (a Bk candle) and C (a Cx candle) from the price chart's marks, and T (trapped - measured: held 57-63% vs 52-56% for the same reclaim without the trap, ES / NQ / CL, both halves of the days) from WyRead 1.8.0 more(); P (pulled while hit) and X (exhaustion without pulling) are computed and journaled to RevRead\\wyx-<MKT>-<spb>.txt but not drawn (they did not beat their base). At most 2 letters per candle by priority Sp / Ut > T > P > A > X > E > B > C   // was "0.20.3"   // (0.20.3, Rassul 2026-11-19 ~18:35 CT: after 5 PM the earlier sessions lost their key-level marks) each session's wy lines are frozen to RevRead\wymarks-<MKT>-<spb>-<YYYYMMDD>.txt and read back unchanged (WyFreeze.h)   // was "0.20.2"   // (0.20.2, Rassul 2026-11-19 18:29 CT: a Sw needs BVMax or BRMax >= 10 - LevelMarks 1.5.0)   // was "0.20.1"   // (0.20.1, Rassul 2026-11-19 18:19 CT "switch to 10": the strength line on Bk / Sw / Rev badges from 10 up - LevelMarks 1.4.0)   // was "0.20.0"   // (0.20.0, Rassul 2026-11-19 15:35-16:58 CT, mockup price-pane-cleanup-mockup.html, "1. ok 2. ok 3. ok"): lsRevReadMarks draws, after a Bk, its FT (plain letter), Tst (badge: Tst / level / %) and Rev (badge + strength line) - LevelMarks 1.3.0 seq: the BO indicator's FT / Pb / PB Rev rules on the Bk; Bk needs the BO candle rule; a Sw is green (bullish) / red (bearish); no POC / Open levels; one Rev per candle (a Cob Rev from lsCobSignal wins); the reads say Sw / Tst instead of I (WyRead 1.7.1)   // was "0.19.5"   // (0.19.5, Rassul 2026-11-19 15:34 CT "i think we should table away I for now. sweep is enough": the I is hidden everywhere (RV_SHOW_I = false); the Sw on the price candles is the mark)   // was "0.19.4"   // (0.19.4, Rassul 2026-11-19 14:12-14:14 CT "I didnt mention a level", "I should not print if there is no level": an I is kept only when it reclaimed a NAMED key level (the Bk / Sw list: session, PD, PF, volume, weekly, hour levels) - no gamma / MenthorQ levels, no VWAP bands (they move: an I matched to the band's value now was a false I)   // was "0.19.3"   // (0.19.3, Rassul 2026-11-19 13:29 CT "its hard for me to see the white lines so lets make them black instead so bk and other badges will have black writing instead": the candle tags (I / Bk / Sw / Cx - code, level, strength) are written in BLACK on the bright green / red fill)   // was "0.19.2"   // (0.19.2, Rassul 2026-11-19 11:22-11:35 CT "sweeps of key levels on big volume or range are very meaningfull", "consider sw and a second line like v50 or r50, same with breaks", "use the max numbers that we have ... biggest in green bars, red bars, consecutive", "ok.. good build it", "will you add this strength line to the I also": Bk / Sw / I tags get a 3rd line = his BVMax / BRMax (the Volume / Range panes' Max number) "V<N>" / "R<N>" from 20 up - LevelMarks 1.2.0; the letters file carries it as a 6th field)   // was "0.19.1"   // (0.19.1, Rassul 11:13 CT "ok": the marks also keep clear of lsZzoComboMarks (SR / CB35 / CB99) and lsCobSignal (Cob, Lvp, Rev) labels - SignalBoard 1.6.0 kinds Z / K)   // was "0.19.0"   // (0.19.0, Rassul 2026-11-19 10:20-10:40 CT, mockup level-marks-mockup.html v8, "go"): lsRevReadMarks draws Bk / Sw / Cx on the candles too (LevelMarks.h 1.0.0), each with ONE short level name on a 2nd line (session > PD > PF > volume > weekly > hours), and the I with its level (WyRead 1.7.0); tags never overlap (WyMarks 2.0.0 layout); a short dashed line at the level; repeats cut; the letters file carries the level (stamp|letter|dir|level|px)   // was "0.18.5"   // (0.18.5, Rassul 2026-11-19 08:41 CT "lets include this ... a sweep of some htf level, in this case it was an hourly level. build": WyRead 1.2.0 - the prior 3 hours' highs / lows are levels the I can reclaim (the failed HTF breakout))   // was "0.18.4"   // (0.18.4, Rassul 22:33-22:37 CT "modify the I so it is a reclaim of a key level, volume level or a local level", "go": WyRead 1.1.0 - the I closes back through a level its pivot swept; the key / volume level files feed it for the current session)   // was "0.18.3"   // (0.18.3, Rassul 20:34 CT: no story / Rev-check line written over the letter strip when the chart is scrolled to the right edge)   // was "0.18.2"   // (0.18.2, Rassul 19:58 CT "remove the show poc option", "it should only show the I", "there should be no options": lsRevReadMarks draws only the I on the candle - no settings window, POC dash, Cx or hold dots)   // was "0.18.1"   // (0.18.1, Rassul 19:40 CT "all of the symbols are gone like A E I from the strip and the I is not displayed on the candles": the letters of the current session and the 3 before it, each session read by itself - at 5 PM only the new session was kept)   // was "0.18.0"   // (0.18.0, Rassul 2026-11-18 17:06 CT "I also want the I indicator on the candle, put it on top of green candle and below red candles", 17:11 "go" on i-on-candles.html: lsRevReadMarks draws each I of the letters file on its price candle - a small tag, green = bullish I / red = bearish I, white letter - OVER a green candle, UNDER a red one, one row further out when a Cx is on that side; WyMarks.h 1.0.0; A / E / Sp / Ut stay in the pane)   // was "0.17.5"   // (0.17.5, Rassul 13:08 CT: the session letters published to RevRead\\wy-<MKT>-<secs>.txt for the SDMO pane's I letters)   // was "0.17.4"   // (0.17.4, Rassul 09:53 CT "make the signal strip have a dark gray background": a dark gray band behind the letter strip)   // was "0.17.3"   // (0.17.3, Rassul 09:29 CT "can we hide bookflow for now and just keep delta + change": the Book Flow half is hidden, delta + change fill the pane; the old story letters on the Book Flow bars go with it)   // was "0.17.2"   // (0.17.2, Rassul 09:21 CT "a bullish I should have its low below the high of the dnpivot and vice versa": WyRead 1.0.1)   // was "0.17.1"   // (0.17.1, Rassul 09:11 CT "get rid of the reversal read header and make the letters smaller and use 1 line instead of two, if there are multiple letters ... make them smaller"): no title row; the strip is one row at the top, 9 pt, 7 pt side by side when a candle has 2+ letters   // was "0.17.0"   // (0.17.0, 2026-11-18 Rassul 05:45-08:15 CT "filter based on a wyckoff perspective", "lets add the letters on a strip on the top of the pane", "use Sp and Ut", "get rid of the ? marks", "dont put anything ont he candle chart", "lets build this"): a letter strip at the top of the pane - E lack of demand / supply, A effort without result, Sp spring / Ut upthrust (absorbed / flush, stop run, no follow-through), I the other side took over (WyRead.h 1.0.0); the read on the right says the Wyckoff step of a lettered candle   // was "0.16.0"   // (0.16.0, 2026-11-17 Rassul 21:15-21:17 CT "i wnat a more human readable and simplified format for these reads ... i need something practical", "i like it. lets do this"): the read = 3 plain lines (who is winning / why / what to watch, CombRead.h 1.2.0 toPlain), no numbers table; the Rev checks stay   // was "0.15.3"   // (0.15.3, Rassul 18:06 CT "lets go with 1.33x": the delta-change ratio label at 1.33x+ normal, was 2x)   // was "0.15.2"   // (0.15.2, his 17:58 CT screenshot "the delta is not drawing on the new bar", "make the delta pane on the top instead": delta + change on top, Book Flow below; the forming candle's delta drawn live; each session scaled by itself - the evening bars were too small to see; no ratio over the title)   // was "0.15.1"   // (0.15.1, Rassul 16:03 CT "go" after the case review: the pivot reads lead the one read - absorption, trapped, rejection wick, breakout met - CombRead 1.1.0)   // was "0.15.0"   // (0.15.0, Rassul 2026-11-17 15:24-15:41 CT "bookflow at the top and delta with change in delta at the bottom", "1 effective read", "i also want cx (climax) to be on the candles", "after that build"): the pane split - Book Flow bars on top, delta + delta change bars below (all above 0, colour = side, a ratio over a change of 1.33x+ normal); ONE read (CombRead.h: the passive Book Flow + the aggressive delta); lsRevReadMarks draws Cx on the climax candle of a pivot (over a down-pivot, under an up-pivot)   // was "0.14.0"   // (0.14.0, Rassul 12:12 CT "build": posts fact M - the forming candle's market orders - once a second for the HOD / LOD box's Now line)   // was "0.13.3"   // (0.13.3, Rassul 11:20 CT: one split read - verdict + sentences left (the story / Rev checks as the last sentence), the Bids / Offers table right)   // was "0.13.2"   // (0.13.2, his 11:18 CT screenshot: candle time on the Book Flow verdict line; story prices with the tick's decimals)   // was "0.13.1"   // (0.13.1, 2026-11-17 09:32 CT screenshot: the Book Flow read was blank - a candle without a record falls back to the newest earlier one; the mouse right of the candles reads the last closed one)   // was "0.13.0"   // (0.13.0, 2026-11-17 Rassul 08:35-08:44 CT: the Book Flow read split - verdict + plain-English sentences left, the Bids / Offers table right; the title now shows the real version - 0.12.0 still said 0.11.1)   // was "0.11.1"   // (0.11.1, 2026-11-16 Rassul 20:27 CT "i want ratios on bars where 1 is bigger than the other": the label = the bigger Book Flow side / the smaller, on the bigger bar - was the bar against its own 20-candle average)   // was "0.11.0"   // (0.11.0, 2026-11-16 Rassul 20:20 CT "i want to put book flow back": the pane draws the Book Flow bars itself - no lsBookFlowBg needed; buy / sell volume, delta and delta change stay computed, not drawn)   // was "0.10.1"   // (0.10.1, 2026-11-16 19:02 CT: AccumLogic 2.0.1 - the pivot close rule when the climax is the candle before the pivot)   // was "0.10.0"   // (0.10.0, 2026-11-16 Rassul 14:32-14:43 CT "are you overcomplicating it", "high volume on the pivot or right before it should be considered as part of the accum or dsit process", "go": the accumulation / distribution zones are AccumLogic 2.0.0, the simple rule - climax volume, stall, delta turned, with the trend; the read shows Climax / Stall / Delta)   // was "0.9.2"   // (0.9.2, 2026-11-16 Rassul 13:50 CT "where is the reversal read .. its blank": the bars are drawn in a low pane - under about 52 px nothing was drawn)   // was "0.9.1"   // (0.9.1, 2026-11-16 Rassul 12:44-12:45 CT "build", "i dont see the accumulaiton or distibution": the read shows the LAST zone when none is open, in 3 lines when the pane is low; every order event feeds AccumLogic 1.2.0 (resting lots added / pulled / filled per price) for the quiet end and the other side building)   // was "0.9.0"   // (0.9.0, 2026-11-16 Rassul 10:54-10:58 CT "can you create an accumulation indicator like you did with the boxes", "build now create read on the right side": accumulation / distribution zones (AccumLogic.h) found in the background from each candle's buy / sell lots and the Absorbed reads, their read right of the last candle, the zones saved to RevRead\\accum-<MKT>-<spb>.txt for the price-chart boxes (lsCobSignal 1.8.3 draws them). UNPROVEN = "?")   // was "0.8.0"   // (0.8.0, 2026-11-16 Rassul 06:00 CT "take the information you get from ... SR and put it in the reversal read indicator in the background ... continue to only show what it shows now": lsSR's stop-run engine runs here unseen (SRBack.h) and keeps lsSR's journal; nothing new is drawn)   // was "0.7.0"   // = rvs::VERSION = the one setVersion literal (rvh::stamp)

namespace rvh {
inline void stamp(cppExtension* p) {   // the literal on its own line: gex-build reads the text between the first ( and )
    p->setVersion("0.76.2");
}
inline short coord(int v) { return (short)(v < SHRT_MIN ? SHRT_MIN : v > SHRT_MAX ? SHRT_MAX : v); }
inline std::string flexDir() { const char* u = std::getenv("USERPROFILE"); return u && *u ? std::string(u) + "\\InvestorRT\\rtx\\lsFlexLevels" : std::string(); }
inline void makeDir(const std::string& p) {
#if defined(_WIN32)
    CreateDirectoryA(p.c_str(), NULL);
#else
    mkdir(p.c_str(), 0700);
#endif
}
inline bool known(const std::string& m) { static const char* const K[] = { "ES", "NQ", "CL", "NG", "GC", "HG", "EU" }; for (const char* k : K) if (m == k) return true; return false; }
inline std::string upper(std::string r) { for (size_t i = 0; i < r.size(); ++i) r[i] = (char)std::toupper((unsigned char)r[i]); return r; }
inline std::string marketOf(const std::string& root, const std::string& symbol = std::string()) {
    std::string m = mkey::norm(upper(root)); if (known(m)) return m;
    m = mkey::norm(upper(symbol)); if (known(m)) return m;
    const std::string s = upper(symbol); if (s.size() > 3) { m = mkey::norm(s.substr(0, s.size() - 2)); if (known(m)) return m; }
    return std::string();
}
// the session a local time belongs to: 17:00 CT starts the next trade date
inline std::string sessionOf(const struct tm& t) {
    struct tm x = t; x.tm_isdst = -1; if (x.tm_hour >= 17) x.tm_mday += 1; x.tm_hour = 12; x.tm_min = 0; x.tm_sec = 0;
    std::time_t tt = std::mktime(&x); struct tm y; std::memset(&y, 0, sizeof y);
#if defined(_WIN32)
    localtime_s(&y, &tt);
#else
    localtime_r(&tt, &y);
#endif
    char b[40]; std::snprintf(b, sizeof b, "%04d-%02d-%02d", y.tm_year + 1900, y.tm_mon + 1, y.tm_mday); return b;
}
// RTH open / close (Central minutes) per market, for the session name and the volatility windows
// (0.22.1) scheduled releases for the sweep rule: lsFlexLevels\LRA-Calendar-ALL.csv (the nightly lra.event_calendar, any age - past
// releases count too) + the Event Calendar's built-in dated list and weekly rules for the days the bars cover; times in the bars' own unit
// (IRT RTDATE seconds: CT minutes since 1970 x 60 + 2082844800). Bounded read (2 MB), re-read only when the file stamp changes.
static std::vector<long long> rvReleases(const std::string& flex, const std::string& mkt, long long t0, long long t1) {
    static std::mutex mu; static long long stamp = -2; static ecal::File F;
    std::lock_guard<std::mutex> lk(mu);
    if (!flex.empty()) {
        const std::string p = flex + "\\LRA-Calendar-ALL.csv"; struct stat a;
        const long long st = stat(p.c_str(), &a) == 0 ? (long long)a.st_mtime * 1000000LL + (long long)a.st_size : -1;
        if (st != stamp) { stamp = st; F = ecal::File();
            if (st >= 0 && a.st_size > 0 && a.st_size < 2 * 1024 * 1024) { std::ifstream f(p.c_str(), std::ios::binary); std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); F = ecal::parse(txt); } } }
    const long long OFF = 2082844800LL; std::vector<long long> out;
    auto add = [&](const ecal::Ev& e) { if (e.mkt == "ALL" || e.mkt == mkt) out.push_back(e.t * 60 + OFF); };
    if (F.ok) for (const ecal::Ev& e : F.ev) add(e);
    if (t1 > t0) { const long long d0 = (t0 - OFF) / 86400 - 1, d1 = (t1 - OFF) / 86400 + 1; for (const ecal::Ev& e : ecal::builtIn(mkt, d0, d1)) add(e); }
    std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); return out; }
inline void rthOf(const std::string& m, int& o, int& c) {
    if (m == "ES" || m == "NQ") { o = 510; c = 900; } else if (m == "CL" || m == "NG") { o = 480; c = 870; } else if (m == "GC") { o = 440; c = 810; } else if (m == "HG") { o = 440; c = 780; } else { o = 440; c = 840; }
}
inline std::string recDir(const std::string& flex) { return flex.empty() ? std::string() : flex + "\\RevRead"; }
inline std::string recPath(const std::string& flex, const std::string& mkt, int spb, const std::string& session) {
    return flex.empty() || mkt.empty() || spb <= 0 || session.empty() ? std::string() : recDir(flex) + "\\" + mkt + "-" + std::to_string(spb) + "-" + session + ".csv";
}
// a small text file, bounded (params / the session record's letter lines)
inline bool readLines(const std::string& path, std::vector<std::string>& out, size_t maxBytes) {
    out.clear(); std::ifstream in(path.c_str(), std::ios::binary); if (!in.is_open()) return false;
    std::string all; all.reserve(4096); char buf[4096];
    while (in.good() && all.size() < maxBytes) { in.read(buf, sizeof buf); const std::streamsize n = in.gcount(); if (n <= 0) break; all.append(buf, (size_t)n); }
    size_t a = 0, nl; while ((nl = all.find('\n', a)) != std::string::npos) { std::string l = all.substr(a, nl - a); if (!l.empty() && l.back() == '\r') l.pop_back(); out.push_back(l); a = nl + 1; }
    return true;
}
static const COLOR C_GREEN = 0x0022C55E, C_RED = 0x00EF4444, C_WHITE = 0x00E5E7EB, C_GRAY = 0x009CA3AF, C_DIM = 0x006B7280, C_BAR_GREEN = 0x00178A42, C_BAR_RED = 0x00B03A3A, C_BAR_FLAT = 0x004B5563, C_DASH = 0x00FFFFFF, C_STRIP = 0x00333333, C_LEVEL = 0x00F0C040, C_TAG_TEXT = 0x00000000;   // (0.19.3) C_TAG_TEXT: black writing on the candle tags   // (0.19.0) C_LEVEL: the level line of a candle mark
// SEH-guarded VAP reads (as lsCandleAbsorb / lsWavePOC): -1 = a fault (never read again on this chart), -2 = no data
typedef cppExtension::RTARRAYP RTARRAYP; typedef cppExtension::BARSTATISTICS BARSTATISTICS; typedef cppExtension::VOLPROFILE VOLPROFILE;
inline int readStatistics(RTARRAYP* vap, int bar, BARSTATISTICS* stats) {
#if defined(_MSC_VER)
    __try {
#endif
        if (!vap || !stats || bar < 0) return -2;
        std::memset(stats, 0, sizeof(*stats));
        if (vap->getBarStatistics(bar, *stats) != RTX_OK) return -2;
        if (stats->prices < 0) return -2;
        return stats->prices;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
inline int readPrices(RTARRAYP* vap, int bar, VOLPROFILE* rws, int count) {
#if defined(_MSC_VER)
    __try {
#endif
        if (!vap || !rws || bar < 0 || count <= 0) return -2;
        for (int i = 0; i < count; ++i) { std::memset(&rws[i], 0, sizeof(VOLPROFILE)); if (vap->getVolumeProfile(bar, i, rws[i]) != RTX_OK) return -2; }
        return count;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
// one bar's volume-at-price rows; 1 = read, 0 = no VAP for the bar, -1 = fault. pv = sum(price in ticks x volume) for the VWAP
inline int vapRows(RTARRAYP& vap, int chartBar, double tick, std::vector<rvs::VRow>& out, double& pv, long long* dmm = nullptr) {   // dmm (0.6.0): [0] the bar's max delta, [1] its min delta
    out.clear(); pv = 0; if (dmm) { dmm[0] = 0; dmm[1] = 0; }
    if (vap.count <= chartBar) return 0;
    BARSTATISTICS st; const int prices = readStatistics(&vap, chartBar, &st);
    if (prices == -1) return -1;
    if (prices <= 0 || prices > 100000) return 0;
    if (dmm) { dmm[0] = (long long)st.maxDelta; dmm[1] = (long long)st.minDelta; }
    std::vector<VOLPROFILE> rv((size_t)prices);
    const int got = readPrices(&vap, chartBar, &rv[0], prices);
    if (got == -1) return -1;
    if (got < 0) return 0;
    for (const VOLPROFILE& v : rv) {
        if (!std::isfinite((double)v.price) || v.buyVolume < 0 || v.sellVolume < 0 || v.buyVolume + v.sellVolume <= 0) continue;
        const double q = (double)v.price / tick; if (!std::isfinite(q) || std::fabs(q) > 4e15) continue;
        rvs::VRow r; r.tick = (long long)std::llround(q); r.vol = (long long)v.buyVolume + (long long)v.sellVolume; r.dlt = (long long)v.buyVolume - (long long)v.sellVolume;
        out.push_back(r); pv += (double)r.tick * (double)r.vol;
    }
    return out.empty() ? 0 : 1;
}
// the candle POC store of one chart (both plugins): candle end -> Poc; read in calc only, a capped number of bars per pass
struct PocStore {
    std::map<long long, rvs::Poc> poc; std::map<long long, double> pv; int next = 0; long seenCount = -1; bool fault = false; long long missing = 0; long long lastKey = 0;
    void reset() { poc.clear(); pv.clear(); next = 0; seenCount = -1; missing = 0; lastKey = 0; }
    // (0.4.2, Rassul 2026-11-12 19:20 "can you check the CL because it is not showing": the pane filled from the chart's OLDEST candle,
    // 300 a pass, so the candles on screen came last - minutes on a quiet evening) only the newest KEEP candles are ever kept, so the
    // fill starts there; and a pass may run on past 300 candles while it has used under 10 ms (at most 3000).
    static const int KEEP = 6000;
    void start(long count) { if (next == 0 && lastKey == 0 && count - 1 > KEEP) next = (int)(count - 1 - KEEP); }
    static long long nowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    static bool more(int done, long long t0) { return done < 300 || (done < 3000 && nowMs() - t0 < 10); }
};
} // namespace rvh

#ifndef RVS_MARKS
// =====================================================================================================================
// lsRevRead - the pane
// =====================================================================================================================
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#define OFF_SDK 1
#include "OrderFlowFeed.h"
#include "FlowRead.h"          // (0.12.0) the order flow + pulling / stacking read (SDK-free, tests_revread/t_flowread)
#include "SplitText.h"         // (0.13.0) the split read: verdict + sentences left, numbers right (SDK-free)
#include "AccumLogic.h"        // (0.9.0) accumulation / distribution zones (SDK-free, tests_accum)
#include "SRBack.h"            // (0.8.0) lsSR in the background: same rules, same journal, nothing drawn
#include "TurnBox.h"           // (0.47.0) the info box: Stops / Trapped / winning side / losing side (SDK-free, tests_box)
#include "PressRead.h"         // (0.45.0) the pressure bars + the cause => effect read + the stop-run context
#include <functional>
#include "SessionVWAPLogic.h"   // (0.64.0) the session VWAP for the E rule (SeqMarks 1.8.0)
#include "SeqMarks.h"
#include "StopRunRead.h"     // (0.70.0) the stop-run pane: spike / hit back / read (SDK-free, tests_srr)          // (0.54.0) the stop-run sequence letters on the bars (SDK-free, tests_sqm)
#include "PofWords.h"           // (0.74.0) Price Wave badge letters in words (SDK-free, tests_revread/t_pfw)
#include "BannerBoard.h"        // (0.74.0) bb::bbGet: LRA_POF_
#include "HitBack.h"           // (0.48.0) the Hit back half: net big orders vs normal (SDK-free, tests_hitback)
namespace rvs {
struct PaneLogic {   // the MboPane contract (the base's own bars / records are not drawn by this pane)
    static const char* name() { return "RevRead"; }
    static const char* title() { return "Reversal Read"; }
    static const char* version() { return RVS_VERSION; }
    static int metrics() { return 3; }
    static int paceMetric() { return off::PM_ADD; }
    static int optGate() { return ofo::G_OSTACK; }
    static std::string optLine(const ofo::Snap& s, int gate, const std::string&) { return ofo::stackLine(s, gate); }
    static bool resets() { return false; }
    static std::string hoverQuestion() { return "Why did it reverse?"; }
    static const char* const* hoverVerbs() { static const char* const v[2] = { "Buyers", "Sellers" }; return v; }
    static off::Info info(const off::PaneBar*, const off::Params&) { return off::Info(); }
    static long long value(const off::Rec& r, int metric, int s) { return metric == 0 ? r.addC[s] : metric == 1 ? r.pullC[s] : r.refN[s]; }
    static void decide(off::PaneBar& b, const off::Params&, bool) { for (int s = 0; s < 2; ++s) { b.spike[s] = false; b.dash[s] = -1; b.let[s].clear(); } b.msg = decltype(b.msg)(); }
};
} // namespace rvs

class RevRead : public off::MboPane<rvs::PaneLogic> {
public:
    RevRead() : off::MboPane<rvs::PaneLogic>() {}
    virtual bool barMarks() const { return false; }
    virtual bool textOff() const { return true; }
    virtual int parmsTitle(char* pStr, int size) { return off::copyTitle(pStr, size, rvs::PaneLogic::title(), RVS_VERSION) ? RTX_OK : RTX_FAIL; }
    struct Ext : off::PaneExt {
        std::unique_ptr<rvs::Engine> eng; std::string mkt, session, path, note, symbol; int spb = 0; double tick = 0;
        long long bigBars = 0, qTags = 0;   // (0.30.0) bars drawn with a big-order part / question tags drawn (the status)
        size_t written = 0; long long writeFails = 0, events = 0, skipped = 0, sessions = 0, reconnects = -1, marksLoaded = 0;
        long long stamp = -1; int ctSec = 0; long long localSec = 0; int rthO = 510, rthC = 900;
        rvh::PocStore ps; long long fedCandle = 0; bool aligned = true;
        double vwPV = 0, vwV = 0; std::string vwSession; long long vwTick = 0;
        nl::Cache lvc; long long lvlMs = -100000; size_t nLevels = 0; int lvNoFeed = -1; std::string lmDiag;   // (0.21.7) LEVEL_MARKS status: candles / marks per session read, errors   // (0.21.4) levels read without the order feed (-1 = the engine supplied them)
        int hDir = 0, hRot = 0; long long hPx = 0, hTop = 0; bool hBroken = false; long hCount = -1;
        long long lastPx = 0, barLo = 0, barHi = 0;                       // the forming candle (ticks)
        long long parMs = -100000; long long parSig = -2; int parKeys = 0; int pbBits = 0; long long pbMs = -100000;
        std::map<long long, prd::Tags> ptags; size_t ptagRuns = 0;   // (0.46.0) the SR / A marks of candles 3+ back (final), and the run count they saw
        prd::LocalTable ltab; long long ltabKey = 0; int ltabN = -1; size_t ltabJ = 0;   // (0.46.0) the local swing runs, rebuilt when a candle closes or the journal grows
        std::map<long long, long long> todD, todB; std::string todSess; int todFiles = 0; long long todLabels = 0, hMarks = 0, todFails = 0; std::map<long long, int> rthSess;   // (0.49.0) the time-of-day normals: delta / book by candle stamp; the RTH session id of a candle
        sqm::Store sq; bool sqLoaded = false; std::string sqPath, sqLiveTxt;   /* (0.65.0) the live A / E file as last written */ long long sqBad = 0, sqDrawn = 0, sqHidden = 0, sqFails = 0, sqDecided = 0; std::map<long long, int> hMarkAt;   // (0.54.0) the sequence letters' record + the H marks by candle
        srr::Par srp; long long srpMs = -100000, srpSig = -2; std::string srpWhy = "not read yet", srpMkt;   // (0.71.0) the stop-run pane's values in force (LRA-StopRun-<MKT>.csv)
        hbk::Par tune; bool tuneOn = false; long long tuneMs = -100000, tuneSig = -2; std::string tuneWhy = "not read yet"; std::string tuneMkt;   // (0.49.1) the thresholds in force: the compiled values, or the nightly's (LRA-RevReadTune-<MKT>.csv)
        hbk::Store hb; bool hbLoaded = false; std::string hbPath; long long hbBad = 0, hbAdded = 0, hbFails = 0, hbDrawn = 0; size_t hbLines = 0;   // (0.48.0) the Hit back lots per candle (file + this run)
        long long drawn = 0, spikes = 0; std::string lastRead; std::string pressRead; int rowsEnd = 0;   // (0.74.0) rowsEnd = the y under the Stop run rows drawn this pass (0 = none)   // (0.45.0) the top rows' text as last drawn (the status file)
        long long wySig = -1; wyr::Out wy; int wyBars = 0;
        std::map<long long, std::pair<int, int> > bsv; bool bsvDirty = false; long long bsvMs = -1; std::string bsvKey;   // (0.31.0) the buy / sell verdict + trapped side of each closed candle, for the Volume read's overall call (RevRead\\bsv-<MKT>-<spb>.txt)
        wyr::Out wyMore; std::map<long long, std::vector<wyr::SMk> > wyBC;   // (0.21.0) T / P / X of the session (WyRead 1.8.0 more(); drawn per showMore) and the B / C strip letters (the Bk / Cx candle marks)
        std::pair<long long, int> cxLive = std::make_pair(0LL, 0);   // (0.25.0) the live Cx? of the running leg (LevelMarks liveCx): stamp, side
        std::map<long long, int> tdDone, tdMk;   /* (0.44.0) the thrust dots: every decided candle (0 = none) and the dots */ std::map<long long, lvm::Mark> lvMarks; std::map<long long, std::vector<lvm::SMark> > lvSeq; std::map<long long, lvm::AbsMk> absMk;   /* (0.27.0) the Abs badges (LevelMarks absMarks) */ std::map<long long, std::pair<int, int> > teq; std::string teqSig; std::map<long long, std::string> tl3; bool tl3Loaded = false, tl3Dirty = false; std::string tl3Path;   /* (0.28.0) lsTurn's Ex? per candle + the Tst line-3 decisions */   /* (0.20.0) FT / Tst / Rev after a Bk */ std::map<long long, std::pair<std::string, long long> > iLv; std::map<long long, std::string> iSt; std::map<long long, int> iSw;   /* (0.21.2) the I's under a Sw (stamp -> dir): written flagged, not drawn */   /* (0.19.2) the I's strength */ std::vector<std::pair<long long, std::string> > lvKey;   // (0.19.0) the candle marks (Bk / Sw / Cx) with their level, and the level each I reclaimed (short name, px in ticks)   // (0.17.0) the Wyckoff strip of the session, rebuilt when a candle closes or a Book Flow record arrives
        // (0.7.0) the six checks
        rvs::Six six; int sixKeys = 0; long long sixParMs = -100000, sixParSig = -2; int sixLoaded = 0, sixDecided = 0;
        int pvDir = 0; long long pvTp = 0, pvExt = 0, pvW = 0; std::map<long long, int> trendAt; int trendNow = 0; std::vector<sb::Fact> revF; long long sixPostMs = -100000; long long mPostMs = -100000; int mPosts = 0;   // (0.14.0) fact M: the forming candle's market orders
        rvs::SixRead live; bool haveLive = false;
        acc::Engine ac; bool acLoaded = false; std::string acMkt, acPath, acBody; int acSpb = 0; long long acMs = -100000, acWrites = 0, acFails = 0; std::set<long long> acSeen; std::vector<acc::Abs> acPend;   // (0.9.0)
        srb::Back sr;                                                     // (0.8.0) the stop-run engine in the background
        tbx::BigTrack big; long long bigThr = 0;                          // (0.47.0) big resting orders followed order by order (the info box's defense line)
        std::map<long long, std::vector<rvs::VRow> > vrows;               // (0.47.0) IRT volume at price of the closed candles (the Trapped line), newest 1,500
    };
    Ext* ext(S_& S) { if (!S.ext) S.ext.reset(new (std::nothrow) Ext()); return static_cast<Ext*>(S.ext.get()); }

    // ---- the feed: every order event, once, in order ------------------------------------------------------------------
    virtual void onRaw(S_& S, const DEPTH_ORDER& o) {
        Ext* e = ext(S); if (!e) return;
        try {   // (0.8.0) the stop-run engine first and on its own: nothing it does can change the read below
            struct tm st; const struct tm* ns = nullptr;
            if (o.timestamp && (long long)o.timestamp != e->sr.stamp) { std::memset(&st, 0, sizeof st); if (getLocaltime(o.timestamp, &st)) ns = &st; }
            e->sr.onRaw(o, ns, S.market, S.symbol, (int)S.spb, S.tick);
        } catch (...) { ++e->sr.faults; }
        const std::string mkt = rvh::marketOf(S.market);
        if (mkt.empty()) { e->note = "market not supported (" + S.market + ")"; ++e->skipped; return; }
        if (S.spb <= 0 || 3600 % (int)S.spb != 0) { e->note = "needs bars that divide the hour"; ++e->skipped; return; }
        if (!(S.tick > 0) || !o.timestamp) { ++e->skipped; return; }
        e->note.clear();
        if ((long long)o.timestamp != e->stamp) {                         // one clock conversion per second
            struct tm t; std::memset(&t, 0, sizeof t);
            if (!getLocaltime(o.timestamp, &t)) { ++e->skipped; return; }
            e->stamp = (long long)o.timestamp; e->ctSec = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
            const std::string sess = rvh::sessionOf(t);
            if (!e->eng || sess != e->session || mkt != e->mkt || (int)S.spb != e->spb) openSession(S, *e, sess, mkt);
            if (e->eng) { char cb[40]; std::snprintf(cb, sizeof cb, "%04d-%02d-%02d %02d:%02d:%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec); e->eng->clock = cb; context(S, *e); }
        }
        if (!e->eng) return;
        if (e->reconnects < 0) { e->reconnects = S.feed.reconnects; e->symbol = S.symbol; }
        if (S.feed.reconnects != e->reconnects || S.symbol != e->symbol) { e->big.reset(); e->six.reset(); e->eng->reset(); e->reconnects = S.feed.reconnects; e->symbol = S.symbol; }   // the book is re-sent
        const off::Ev x = off::evOf(o, S.tick, 0);
        if (x.action > 3 || x.px <= 0) { ++e->skipped; return; }
        e->six.onEvent(e->stamp, x.action, x.implied ? -1 : x.side, (long long)x.px, x.size, x.id, x.aggr, e->eng->book);   // (0.7.0) before the engine applies it (a MOD needs the order's old price)
        e->eng->onEvent(e->stamp * 1000, x.action, x.implied ? -1 : x.side, (long long)x.px, x.size, x.id, x.aggr); ++e->events;
        try { e->big.onEvent(e->stamp, (int)S.spb, x.action, x.implied ? -1 : x.side, (long long)x.px, x.size, x.id, e->bigThr); } catch (...) {}   // (0.47.0)
        if (x.action == off::FILL) e->lastPx = (long long)x.px;
        if (!x.implied && x.side >= 0 && x.action != off::MOD) e->ac.onBook(e->stamp, x.action == off::NEW ? 0 : x.action == off::DEL ? 1 : 2, x.action == off::FILL ? x.side == off::ASK : x.side == off::BID, (long long)x.px, x.size);   /* (0.76.1) a FILL's buySell = the aggressor: the resting order is the other side */   /* (0.9.1) the book cells of the accumulation zones */
    }
    void openSession(S_& S, Ext& e, const std::string& sess, const std::string& mkt) {
        if (e.eng) flush(e);
        std::unique_ptr<rvs::Engine> old; old.swap(e.eng);
        const bool same = old && e.mkt == mkt && e.spb == (int)S.spb;
        e.mkt = mkt; e.spb = (int)S.spb; e.tick = S.tick; e.session = sess; ++e.sessions; rvh::rthOf(mkt, e.rthO, e.rthC);
        e.eng.reset(new (std::nothrow) rvs::Engine()); if (!e.eng) return;
        if (!same) { e.six = rvs::Six(); e.sixParSig = -2; e.trendAt.clear(); e.haveLive = false; } e.six.spb = e.spb; if (e.sixParSig == -2) e.six.P = rvs::sixFor(mkt);
        e.eng->P = rvs::forMarket(mkt); e.eng->tick = e.tick; e.eng->spb = e.spb; e.written = 0; e.parMs = -100000; e.parSig = -2;
        if (same) { e.eng->book.swap(old->book); e.eng->lvl[0].swap(old->lvl[0]); e.eng->lvl[1].swap(old->lvl[1]); e.eng->hist.swap(old->hist); e.eng->base.swap(old->base); e.eng->p95 = old->p95; e.eng->nextId = old->nextId; }   // the 17:00 roll keeps the book and the normal
        const std::string flex = rvh::flexDir(); rvh::makeDir(flex); rvh::makeDir(rvh::recDir(flex));
        e.path = rvh::recPath(flex, mkt, e.spb, sess);
        std::vector<std::string> L; if (!e.path.empty() && rvh::readLines(e.path, L, 4 * 1024 * 1024)) { e.marksLoaded = e.eng->loadMarks(L); e.eng->lastV = rvs::lastV(L); e.sixLoaded += e.six.load(L);
            try { accLoad(S, e); for (const std::string& l : L) { acc::Abs a; if (acc::parseAbsLine(l, e.tick, a) && a.t > e.ac.resume && e.acSeen.insert(a.t * 2 + (a.side > 0 ? 1 : 0)).second) e.acPend.push_back(a); } } catch (...) {}   /* (0.9.0) the Absorbed reads decided before this restart */ }   // a restart: the letters decided before stay
        if (!e.path.empty()) { struct stat st; if (stat(e.path.c_str(), &st) != 0) { std::ofstream f(e.path.c_str(), std::ios::binary | std::ios::app); f << "H|" << RVS_VERSION << "|" << mkt << "|" << e.spb << "|" << sess << "|tick " << rvs::Engine::num(e.tick) << "\n"; } }
    }
    // the context a story is stamped with when it starts: session, volatility window, the hourly read, levels, Pb (once a second)
    void context(S_& S, Ext& e) {
        rvs::Ctx c; c.session = rvs::sessionOf(e.ctSec, e.rthO, e.rthC); c.volWin = rvs::volWindow(e.ctSec, e.rthO, e.rthC);
        const long long last = e.lastPx > 0 ? e.lastPx : e.barLo; const long long lo = e.barLo > 0 ? std::min(e.barLo, last) : last, hi = e.barHi > 0 ? std::max(e.barHi, last) : last;
        if (last > 0) c.hourly = rvs::hourlyText(e.hDir, e.hRot, e.hPx, e.hTop, e.hBroken, last, lo, hi, e.eng->P.zoneTicks + 2, e.tick);
        const long long now = off::steadyMs();
        if (now - e.pbMs >= 1000 || now < e.pbMs) {                      // lsBreakout's decided Pb / Pboc / Pdoc (fact E), the last 30 minutes
            e.pbMs = now; e.pbBits = 0; const char* sy = getSymbol(); const char* cl = getChartLabel(); std::vector<sb::Fact> F;
            if (sy && cl && sb::readFacts('E', sy, getSecondsPerBar(), cl, now, F, true)) { long long newest = 0; for (const sb::Fact& f : F) newest = std::max(newest, f.bar);
                for (const sb::Fact& f : F) if (newest - f.bar <= 1800) e.pbBits |= f.side > 0 ? 1 : 2;
                e.pvDir = 0; for (const sb::Fact& f : F) if (f.bar == newest && f.side != 0 && std::isfinite(f.hi) && f.hi > 0) { e.pvDir = f.side > 0 ? 1 : -1; e.pvExt = (long long)std::llround(f.hi / e.tick) + (f.side > 0 ? 1 : -1); } }   // (0.7.0) the newest decided pullback: its stop is 1 tick beyond the pivot
            e.revF.clear(); e.pvW = 0; if (sy && cl) { std::vector<sb::Fact> W; sb::readFacts('W', sy, getSecondsPerBar(), cl, now, W, false); for (const sb::Fact& f : W) { if (f.state == 1) e.revF.push_back(f); else if (f.side != 0 && f.hi > 0) { e.pvW = (long long)std::llround(f.hi); e.pvDir = f.side > 0 ? 1 : -1; } } }   // state 0 = the newest pullback without a Rev (also a provisional one): the live read's pivot                                  // (0.7.0) lsBreakout's Rev candles (when it posts them)
            sixTick(e, sy ? sy : "", cl ? cl : "", now);
        }
        if (now - e.sixParMs >= 30000 || now < e.sixParMs) {             // (0.7.0) the nightly's cut-offs of the six checks
            e.sixParMs = now; const std::string p = rvh::flexDir() + "\\LRA-RevSix-" + e.mkt + ".csv"; struct stat st; const long long sig = stat(p.c_str(), &st) == 0 ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
            if (sig != e.sixParSig) { e.sixParSig = sig; rvs::SixParams P = rvs::sixFor(e.mkt); e.sixKeys = 0; std::vector<std::string> L; if (sig >= 0 && rvh::readLines(p, L, 64 * 1024)) e.sixKeys = rvs::sixParse(L, e.mkt, P); e.six.P = P; }
        }
        c.pb = e.pbBits;
        if (now - e.lvlMs >= 5000 || now < e.lvlMs) {                    // the level files (key / MenthorQ), re-read at most every 5 s, + the session VWAP
            e.lvlMs = now; const std::string flex = rvh::flexDir(); std::vector<std::pair<long long, std::string> > out;
            if (!flex.empty()) { const std::vector<nl::Level> v = nl::levels(e.lvc, flex + "\\", e.mkt, S.symbol, now, (long long)std::time(nullptr));
                for (const nl::Level& l : v) if (l.px > 0 && out.size() < 400) out.push_back(std::make_pair((long long)std::llround(l.px / e.tick), l.name.substr(0, 24))); }
            if (e.vwV > 0) out.push_back(std::make_pair((long long)std::llround(e.vwPV / e.vwV), std::string("VWAP")));
            if (e.hDir != 0 && e.hPx > 0) out.push_back(std::make_pair(e.hPx, std::string("the HBO test line")));
            e.nLevels = out.size(); e.eng->levels.swap(out);
        }
        if (now - e.parMs >= 30000 || now < e.parMs) {                   // the nightly's thresholds (LRA-RevRead-<MKT>.csv), re-read on change
            e.parMs = now; const std::string p = rvh::flexDir() + "\\LRA-RevRead-" + e.mkt + ".csv"; struct stat st; const long long sig = stat(p.c_str(), &st) == 0 ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
            if (sig != e.parSig) { e.parSig = sig; rvs::Params P = rvs::forMarket(e.mkt); e.parKeys = 0; std::vector<std::string> L; if (sig >= 0 && rvh::readLines(p, L, 64 * 1024)) e.parKeys = rvs::parseParams(L, e.mkt, P); e.eng->P = P; }
        }
        if (now - e.tuneMs >= 30000 || now < e.tuneMs || e.tuneMkt != e.mkt) {   // (0.49.1) the nightly's tuned thresholds (lra.revread_review), re-read on change
            if (e.tuneMkt != e.mkt) { e.tuneMkt = e.mkt; e.tuneSig = -2; }
            e.tuneMs = now; const std::string p = rvh::flexDir() + "\\LRA-RevReadTune-" + (e.mkt == "6E" ? std::string("EU") : e.mkt) + ".csv"; struct stat st; const long long sig = stat(p.c_str(), &st) == 0 ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
            if (sig != e.tuneSig) { e.tuneSig = sig; hbk::Par P = hbk::parFor(e.mkt); std::string why; std::vector<std::string> L; bool on = false;
                try { if (sig >= 0 && st.st_size <= 4096 && rvh::readLines(p, L, 4096)) on = hbk::tune(L, e.mkt, P, why); else why = sig < 0 ? "no file" : "file not readable"; } catch (...) { P = hbk::parFor(e.mkt); on = false; why = "read fault"; }
                e.tune = P; e.tuneOn = on; e.tuneWhy = on ? std::string("nightly file") : why; }
        }
        if (now - e.srpMs >= 30000 || now < e.srpMs || e.srpMkt != e.mkt) {   // (0.71.0) the nightly's stop-run values (lra.stop_run_tune), re-read on change
            if (e.srpMkt != e.mkt) { e.srpMkt = e.mkt; e.srpSig = -2; }
            e.srpMs = now; const std::string p = rvh::flexDir() + "\\LRA-StopRun-" + (e.mkt == "6E" ? std::string("EU") : e.mkt) + ".csv"; struct stat st; const long long sig = stat(p.c_str(), &st) == 0 ? (long long)st.st_mtime * 1000003LL + (long long)st.st_size : -1;
            if (sig != e.srpSig) { e.srpSig = sig; srr::Par P; std::string why; std::vector<std::string> L; bool on = false;
                try { if (sig >= 0 && st.st_size <= 4096 && rvh::readLines(p, L, 4096)) on = srr::parse(L, e.mkt, P, why); else why = sig < 0 ? "no file" : "file not readable"; } catch (...) { on = false; why = "read fault"; }
                e.srp = on ? P : srr::Par(); e.srpWhy = on ? std::string("nightly file") : why; }
        }
        e.eng->ctx = c;
    }
    // (0.7.0) once a second: decide the Revs lsBreakout posted, the live read of the newest pullback, and post the reads (fact X)
    int trendOf(const Ext& e, long long candle) const { const auto it = e.trendAt.find(candle); return it != e.trendAt.end() ? it->second : e.trendNow; }
    void sixTick(Ext& e, const std::string& sym, const std::string& chart, long long now) {
        const long long cur = e.six.candleOf(e.stamp);
        for (const sb::Fact& f : e.revF) { const long long tr = (long long)std::llround(f.lo), tp = (long long)std::llround(f.hi); if (f.side == 0 || tr <= 0 || tp <= 0 || tr >= cur || tr < tp || e.six.done.count(tr)) continue;
            if (e.six.decide(f.side > 0 ? 1 : -1, tp, tr, trendOf(e, tp), e.eng ? e.eng->clock : std::string())) ++e.sixDecided; }
        e.haveLive = false;
        if (e.pvDir != 0) { long long tp = e.pvW; int n = 0; if (tp > 0 && !e.six.cn.count(tp)) tp = -1;   /* lsBreakout named the pivot candle (fact W); else the newest decided pullback's stop (fact E) finds it */
            if (tp == 0)                                          // the pivot candle: the newest of the last 10 whose extreme is the pivot (1 tick of tolerance: an unsigned trade may have made it)
            for (auto it = e.six.cn.rbegin(); it != e.six.cn.rend() && n < 10; ++it, ++n) { if (!it->second.any) continue; const long long x = e.pvDir < 0 ? it->second.hi : it->second.lo; if (std::llabs(x - e.pvExt) <= 1) { tp = it->first; break; } }
            if (tp < 0) tp = 0; e.pvTp = tp; bool printed = false; for (auto it = e.six.done.rbegin(); it != e.six.done.rend() && !printed; ++it) printed = it->second.tp == tp;   /* its Rev is decided: the read is final, no live one */
            if (tp > 0 && !printed) { e.live = e.six.eval(e.pvDir, tp, 0, e.stamp, trendOf(e, tp)); e.haveLive = e.live.ok; } }
        if (now - e.sixPostMs >= 1000 || now < e.sixPostMs) { e.sixPostMs = now; std::vector<sb::Fact> v;
            auto mk = [&](const rvs::SixRead& r, int state) { sb::Fact f; f.bar = r.tr; f.side = r.dir; int bits = 0; for (int i = 0; i < 6; ++i) if (r.c[i]) bits |= 1 << i; if (r.trapped) bits |= 64;
                f.code = r.n * 1000 + bits; f.lo = (double)r.bbPx * e.tick; f.hi = (double)r.bsPx * e.tick; f.val = (double)r.pl * e.tick; f.state = state; f.proven = 0; v.push_back(f); };
            int n = 0; for (auto it = e.six.done.rbegin(); it != e.six.done.rend() && n < 30; ++it, ++n) mk(it->second, 1);
            if (e.haveLive) mk(e.live, 0);
            if (!sym.empty()) sb::postFacts('X', sym, getSecondsPerBar(), chart, now, v); }
        if (e.eng) { for (const std::string& l : e.six.out) e.eng->out.push_back(l); e.six.out.clear(); }
    }
    void flush(Ext& e) {
        if (!e.eng || e.path.empty() || e.written >= e.eng->out.size()) return;
        std::ofstream f(e.path.c_str(), std::ios::binary | std::ios::app);
        if (!f.is_open()) { ++e.writeFails; return; }
        for (; e.written < e.eng->out.size(); ++e.written) f << e.eng->out[e.written] << "\n";
        f.flush(); if (!f.good()) ++e.writeFails;
        if (e.eng->out.size() > 20000) { e.eng->out.clear(); e.written = 0; }
    }
    // ---- (0.9.0) accumulation / distribution zones (AccumLogic.h) ----------------------------------------------------------------
    void accLoad(S_& S, Ext& e) {
        const std::string mkt = rvh::marketOf(S.market); const int spb = (int)S.spb; if (mkt.empty() || spb <= 0) return;
        if (e.acLoaded && mkt == e.acMkt && spb == e.acSpb) return;
        e.ac.reset(); e.ac.spb = spb; e.acMkt = mkt; e.acSpb = spb; e.acLoaded = true; e.acSeen.clear(); e.acPend.clear(); e.acBody.clear();
        const std::string flex = rvh::flexDir(); e.acPath = flex.empty() ? std::string() : rvh::recDir(flex) + "\\accum-" + mkt + "-" + std::to_string(spb) + ".txt";
        if (e.acPath.empty()) return;
        std::ifstream f(e.acPath.c_str(), std::ios::binary); if (!f) return;
        std::string txt(262144, '\0'); f.read(&txt[0], (std::streamsize)txt.size()); txt.resize((size_t)f.gcount()); if (txt.size() >= 262144) return;
        e.ac.load(acc::parseFile(txt), acc::parseLast(txt)); e.acBody = txt;
    }
    void accFeed(S_& S, Ext& e, long long key, const rvs::Poc& p, const std::string& cs) {
        accLoad(S, e); if (!e.acLoaded || !p.ok) return;
        acc::Bar b; b.t = key; b.lo = p.lo; b.hi = p.hi; b.close = p.close; b.buy = p.buy; b.sell = p.sell;
        const bool live = e.ac.resume > 0 ? key > e.ac.resume : (!cs.empty() && cs == e.session);   // a first run starts with the running session; a restart goes on after the file
        if (!live) { e.ac.prime(b); return; }
        for (size_t i = 0; i < e.acPend.size();) { const acc::Abs& a = e.acPend[i]; if (a.t <= key) { e.ac.onAbsorb(a.t, a.side > 0, a.px, a.shown, a.lots, a.x); e.acPend.erase(e.acPend.begin() + (long)i); } else ++i; }
        e.ac.onCandle(b);
    }
    void accPump(S_& S, Ext& e) {
        if (!e.acLoaded) return;
        if (e.eng) {                                                      // a story that just reached Absorbed (decided once)
            auto see = [&](const rvs::Story& s) { if (s.tA <= 0 || s.anchor <= 0) return; const long long t = s.tA / 1000; if (!e.acSeen.insert(t * 2 + (s.bottom ? 1 : 0)).second) return;
                acc::Abs a; a.t = t; a.side = s.bottom ? 1 : -1; a.px = s.anchor; a.shown = s.shownSz; a.lots = s.absLots; a.x = s.absR; e.acPend.push_back(a); };
            for (int b = 0; b < 2; ++b) if (e.eng->live[b]) see(e.eng->st[b]);
            for (size_t i = e.eng->ended.size() > 8 ? e.eng->ended.size() - 8 : 0; i < e.eng->ended.size(); ++i) see(e.eng->ended[i]);
            if (e.acSeen.size() > 4000) e.acSeen.clear();
            if (e.acPend.size() > 400) e.acPend.erase(e.acPend.begin(), e.acPend.begin() + 200);
        }
        const long long now = off::steadyMs(); if (now - e.acMs < 1000 && now >= e.acMs) return; e.acMs = now;
        if (e.acPath.empty() || e.ac.lastT <= 0) return;
        const std::string body = acc::fileText(e.ac, e.acMkt, S.tick); if (body == e.acBody) return;
        const std::string tmp = e.acPath + ".tmp"; bool ok = false;
        { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f.write(body.data(), (std::streamsize)body.size()); f.flush(); ok = f.good(); } }
#if defined(_WIN32)
        if (ok) ok = ::MoveFileExA(tmp.c_str(), e.acPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        if (ok) ok = std::rename(tmp.c_str(), e.acPath.c_str()) == 0;
#endif
        if (ok) { e.acBody = body; ++e.acWrites; } else { std::remove(tmp.c_str()); ++e.acFails; }
    }
    void stopAll() { S_* S = testState(); if (!S) return; Ext* e = ext(*S); if (e) { flush(*e); try { e->sr.stop(); } catch (...) {} } }
    virtual void afterPump(S_& S, long long, bool) { Ext* e = ext(S); if (e) { if (e->eng && e->stamp > 0) e->eng->onClock(e->stamp * 1000); flush(*e); try { e->sr.afterPump(); } catch (...) { ++e->sr.faults; } try { accPump(S, *e); } catch (...) {} } }
    virtual void afterTimer(S_& S, long long) { Ext* e = ext(S); if (e) { flush(*e); try { e->sr.flush(); } catch (...) { ++e->sr.faults; } } }
    virtual void statusExtra(S_& S, std::ostream& o) {
        Ext* e = ext(S); if (!e) { o << "\nREV_READ,unavailable"; return; }
        const rvs::Engine* E = e->eng.get();
        try { o << "\n" << e->sr.status(); } catch (...) {}
        try { int op = 0, cf = 0; for (const acc::Zone& z : e->ac.Z) { if (z.state == acc::OPEN) ++op; else if (z.state == acc::CONFIRMED) ++cf; }
              o << "\nACCUM,AccumLogic " << acc::VERSION << ",UNPROVEN (every zone is a ?),zones " << e->ac.Z.size() << ",open " << op << ",confirmed " << cf << ",candles " << e->ac.B.size() << ",absorbed reads " << e->ac.A.size() << ",resumed after " << e->ac.resume << ",file " << e->acPath << ",writes " << e->acWrites << ",fails " << e->acFails; } catch (...) {}
        o << "\nLEVEL_MARKS," << (e->lmDiag.empty() ? std::string("not computed yet") : e->lmDiag) << " (0.21.7: candles / wy letters / Bk-Sw-Cx marks per session read)";
        o << "\nLEVELS_NO_FEED," << e->lvNoFeed << " (0.21.4: key levels read from the level files when the order engine is not running; -1 = the engine supplied them)" << "\nREV_READ,version " << RVS_VERSION << ",market " << e->mkt << ",session " << e->session << ",events " << e->events << ",skipped " << e->skipped << (e->note.empty() ? std::string() : ",note " + e->note)
          << ",fills " << (E ? E->fills : 0) << ",side mismatch " << (E ? E->sideMismatch : 0) << ",book " << (E ? E->book.size() : 0) << ",blocks " << (E ? E->hist.size() : 0) << ",normal p95 " << (E ? E->p95 : 0)
          << ",stories " << (E ? E->nextId - 1 : 0) << ",letters " << (E ? E->marks.size() : 0) << " (reloaded " << e->marksLoaded << ")" << ",levels " << e->nLevels << ",params keys " << e->parKeys << ",proven " << (E ? E->P.proven : 0)
          << ",record " << e->path << ",write fails " << e->writeFails
          << "\nREV_READ_CONTEXT," << (E ? E->ctx.session : std::string("?")) << "," << (E && E->ctx.volWin ? rvs::volName(E->ctx.volWin) : "no volatility window") << "," << (E ? E->ctx.hourly : std::string()) << ",pb bits " << e->pbBits
          << ",bar ends aligned " << (e->aligned ? "yes" : "NO - letters off")
          << "\nREV_READ_POC,candles " << e->ps.poc.size() << ",without VAP " << e->ps.missing << (e->ps.fault ? ",VAP FAULT - remove and re-add the indicator" : "")
          << "\nREV_SIX,fills " << e->six.fills << ",candles " << e->six.cn.size() << ",decided " << e->six.done.size() << " (now " << e->sixDecided << ", reloaded " << e->sixLoaded << ")" << ",params keys " << e->sixKeys
          << ",big buyer lots " << e->six.P.bbLots << ",big seller lots " << e->six.P.bsLots << ",rejection x " << e->six.P.rejX << ",pulled x " << e->six.P.pullX << ",fading x " << e->six.P.fadeX
          << ",pullback " << (e->pvDir > 0 ? "long" : e->pvDir < 0 ? "short" : "none") << ",pivot candle " << e->pvTp << ",trend " << e->trendNow << ",Rev facts " << e->revF.size() << ",live " << (e->haveLive ? e->live.n : -1)
          << "\nREV_READ_READ," << e->lastRead << ",draws " << e->drawn
          << "\nPRESS_READ," << prd::VERSION << "," << e->pressRead << ",stop-run lines " << e->sr.jf.rall.size()
          << "\nSTOP_RUN_PANE," << srr::VERSION << ",on " << (RV_SPIKE ? 1 : 0) << ",runs drawn " << e->spikes << "\nSTOP_RUN_TUNE," << (e->srp.tuned ? "nightly file" : "compiled values") << " (" << e->srpWhy << "),HB_X " << e->srp.hbX << ",HB_N " << e->srp.hbN << ",odds key " << e->srp.odds[0] << "/" << e->srp.odds[1] << ",local " << e->srp.odds[2] << "/" << e->srp.odds[3]<< "\nSEQ_MARKS," << sqm::VERSION << ",candles with letters " << e->sq.m.size() << ",decided up to " << e->sq.water << ",decided this run " << e->sqDecided << ",letters drawn " << e->sqDrawn << ",letters without room " << e->sqHidden << ",bad lines " << e->sqBad << ",write fails " << e->sqFails
          << "\nHIT_BACK," << hbk::VERSION << ",big size " << off::hbLotFor(e->mkt) << ",candles " << e->hb.size() << ",added " << e->hbAdded << ",file lines " << e->hbLines << ",bad lines " << e->hbBad << ",write fails " << e->hbFails << ",bars drawn " << e->hbDrawn << ",H marks " << e->hMarks
          << "\nTIME_OF_DAY,delta candles " << e->todD.size() << ",book candles " << e->todB.size() << " from " << e->todFiles << " earlier sessions (" << e->todSess << "),labels " << e->todLabels << ",load faults " << e->todFails
          << "\nTUNE," << (e->tuneOn ? "nightly file" : "compiled values") << " (" << e->tuneWhy << "),SR_MIN " << e->tune.srMin << ",H_RATIO " << e->tune.hRatio << ",H_LOTS " << e->tune.hLots << ",TOD_X " << e->tune.tod;
    }
    // ---- calc: the candles (bars + VAP are read here only) ----------------------------------------------------------------
    void rvCalc() {
        pump();
        S_* S = testState(); if (!S) return; Ext* e = ext(*S); if (!e) return;
        if (S->hov.left()) invalidateChart(false);                         // (0.6.0) the mouse left the chart: back to the newest story
        try { candles(*S, *e); } catch (...) { e->note = "calc error"; }
    }
    // (0.48.0) the Hit back lots: the file is read once per market / bar size; each decided candle with its big-order lots (Rec.hbC) is added once
    // and appended as "stamp|buy|sell" (bounded: rewritten to the newest hbk::KEEP candles when it reaches hbk::TRIM_AT lines). Calc only.
    void hbSync(S_& S, Ext& e) {
        const std::string mk = rvh::marketOf(S.market); if (mk.empty() || S.spb <= 0) return;
        const std::string flex = rvh::flexDir(); if (flex.empty()) return;
        const std::string path = rvh::recDir(flex) + "\\hb-" + mk + "-" + std::to_string((long long)S.spb) + ".txt";
        if (!e.hbLoaded || path != e.hbPath) {
            e.hb.clear(); e.hbPath = path; e.hbLoaded = true; e.hbBad = 0; e.hbLines = 0;
            std::vector<std::string> L; if (rvh::readLines(path, L, 2 * 1024 * 1024)) { std::string t; for (const std::string& l : L) { t += l; t += '\n'; } e.hb = hbk::load(t, &e.hbBad, &e.hbLines); }
        }
        std::string add;
        for (const auto& kv : S.ser.bars) {
            if (!kv.second.ok) continue;
            const off::Rec& r = kv.second.r;
            if (!r.hbOk || r.partial) continue;
            if (e.hb.count(kv.first)) continue;
            hbk::V v; v.b = r.hbC[off::ASK]; v.s = r.hbC[off::BID];           // buyers hit the offers (ASK), sellers hit the bids (BID)
            v.lb = r.hbLo[off::ASK]; v.ls = r.hbLo[off::BID]; v.hb = r.hbHi[off::ASK]; v.hs = r.hbHi[off::BID]; v.ext = true;   // (0.49.0) after the candle's low / high printed
            e.hb[kv.first] = v; add += hbk::line(kv.first, v); ++e.hbAdded; ++e.hbLines;
        }
        if (add.empty()) return;
        while (e.hb.size() > hbk::KEEP) e.hb.erase(e.hb.begin());
        if (e.hbLines >= hbk::TRIM_AT) {
            const std::string tmp = path + ".tmp"; bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << hbk::dump(e.hb); f.flush(); ok = f.good(); } }
#if defined(_WIN32)
            if (ok && !::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); ok = false; }
#else
            if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); ok = false; }
#endif
            if (ok) e.hbLines = e.hb.size(); else ++e.hbFails;
            return;
        }
        std::ofstream f(path.c_str(), std::ios::binary | std::ios::app);
        if (f) { f << add; f.flush(); }
        if (!f) ++e.hbFails;
    }
    // (0.49.0) the book's time-of-day normal: the earlier sessions' order records (this pane's own session files, up to hbk::TOD_SESSIONS within
    // hbk::TOD_DAYS_BACK days), read ONCE per session; value = bids net added - offers net added per closed candle. Calc only, bounded.
    void todLoad(S_& S, Ext& e) {
        if (S.curSession.empty() || S.curSession == e.todSess) return;
        e.todSess = S.curSession; e.todB.clear(); e.todFiles = 0;
        const std::string flex = rvh::flexDir(); if (flex.empty()) return;
        const std::string d = rvh::recDir(flex), stemS = S.market + "-" + off::fileKey(S.symbol) + "-" + std::to_string(S.spb);   // = the pane's own session files (MboPane dir() / stem())
        const std::vector<std::string> back = off::daysBefore(S.curSession, hbk::TOD_DAYS_BACK);
        for (size_t i = 0; i < back.size() && e.todFiles < hbk::TOD_SESSIONS; ++i) {
            off::SessionFile hf; hf.open(back[i], d + "\\" + stemS + "-" + back[i] + ".csv", std::string(), std::string(), (size_t)off::REC_NUMS);
            if (!hf.load() || hf.rows.empty()) continue;
            ++e.todFiles;
            for (std::map<long long, off::Row>::const_iterator it = hf.rows.begin(); it != hf.rows.end(); ++it) {
                off::Rec rr; if (!off::recFrom(it->second.nums, 0, rr) || rr.partial) continue;
                e.todB[it->first] = (rr.addC[off::BID] - rr.pullC[off::BID]) - (rr.addC[off::ASK] - rr.pullC[off::ASK]);
            }
        }
        while (e.todB.size() > 8000) e.todB.erase(e.todB.begin());
    }
    void candles(S_& S, Ext& e) {
        try { hbSync(S, e); } catch (...) { ++e.hbFails; }   // (0.48.0)
        try { todLoad(S, e); } catch (...) { ++e.todFails; e.todB.clear(); }   // (0.49.0)
        const long count = getBarCount(); if (count < 2 || !(S.tick > 0) || S.spb <= 0) return;
        RTARRAYI times(barDateTime); RTARRAY hi(barHigh), lo(barLow), cl(barClose), opn(barOpen);   // (0.5.0) the open: the climax candle's colour
        if (times.count < count || hi.count < count || lo.count < count || cl.count < count) return;
        const double tick = S.tick; rvh::PocStore& P = e.ps;
        if (P.seenCount > count || (P.lastKey != 0 && P.next > 0 && P.next <= count - 1 && (long long)times[P.next - 1] != P.lastKey)) P.reset();   // the chart was reloaded
        P.seenCount = count;
        { const double fl = (double)lo[(int)count - 1], fh = (double)hi[(int)count - 1]; if (std::isfinite(fl) && std::isfinite(fh) && fl > 0) { e.barLo = (long long)std::llround(fl / tick); e.barHi = (long long)std::llround(fh / tick); } }
        e.aligned = ((long long)times[(int)count - 1] % (long long)S.spb) == 0;
        if (!P.fault) {
            RTARRAYP vap(barVolumeProfile); int done = 0; P.start(count); const long long t0 = rvh::PocStore::nowMs();
            for (; P.next < count - 1 && rvh::PocStore::more(done, t0); ++P.next, ++done) {       // closed bars only; 300 a pass, more while under 10 ms (0.4.2)
                const int i = P.next; const long long key = (long long)times[i]; std::vector<rvs::VRow> rows; double pv = 0; long long dmm[2] = { 0, 0 };
                const int r = rvh::vapRows(vap, i, tick, rows, pv, dmm);
                if (r < 0) { P.fault = true; break; }
                const double h = (double)hi[i], l = (double)lo[i], c = (double)cl[i];
                if (r == 0 || !std::isfinite(h) || !std::isfinite(l) || !std::isfinite(c)) { ++P.missing; P.lastKey = key; continue; }
                const long long ht = (long long)std::llround(h / tick), lt = (long long)std::llround(l / tick), ct = (long long)std::llround(c / tick);
                rvs::Poc p = rvs::pocOf(key, rows, lt, ht, ct); { const double o = opn.count >= count ? (double)opn[i] : 0.0; if (std::isfinite(o) && o > 0) p.open = (long long)std::llround(o / tick); } p.maxD = dmm[0]; p.minD = dmm[1];
                struct tm t; std::memset(&t, 0, sizeof t); const bool tOk = getLocaltime((RTDATE)key - 1, &t) != 0; const std::string cs = tOk ? rvh::sessionOf(t) : std::string(); p.sess = rvs::sessId(cs); rvs::biggestIn(P.poc, p);   // (0.6.0)
                e.todD[key] = p.buy - p.sell; while (e.todD.size() > 8000) e.todD.erase(e.todD.begin());   // (0.49.0) the delta's time-of-day normal
                P.poc[key] = p; P.pv[key] = pv; P.lastKey = key; e.six.setTotal(key, p.total);
                e.vrows[key] = rows; while (e.vrows.size() > 1500) e.vrows.erase(e.vrows.begin());   // (0.47.0) the Trapped line
                try { accFeed(S, e, key, p, cs); } catch (...) {}   // (0.9.0) the accumulation zones: this closed candle, once
                while (P.poc.size() > (size_t)rvh::PocStore::KEEP) { P.pv.erase(P.poc.begin()->first); P.poc.erase(P.poc.begin()); }
                // the session VWAP from IRT's own volume at price (17:00 CT starts a new one)
                if (tOk) { const std::string& s = cs; if (s != e.vwSession) { e.vwSession = s; e.vwPV = 0; e.vwV = 0; } e.vwPV += pv; e.vwV += (double)p.total; }
                if (e.eng && e.aligned && key > e.fedCandle) { e.eng->onCandle(key, p, ct); e.fedCandle = key;
                    if (cs == e.session && key > e.eng->lastV) { e.eng->out.push_back(rvs::vLine(p, tick)); e.eng->lastV = key; } }   // (0.6.0) the background record, once per candle of this session   // the letters of that candle are decided now, once
            }
        }
        if (count != e.hCount && P.next >= count - 1) { e.hCount = count; hourly(S, e, times, hi, lo, cl, (int)count); vwTrend(S, e, times, hi, lo, cl, (int)count); }
        if (e.eng) flush(e);
    }
    // lsStepTrend's hourly steps on this chart's closed candles (the same walk as its 60-minute design): rotation, the newest step, its test line
    template <class TA, class FA> void hourly(S_& S, Ext& e, TA& times, FA& hi, FA& lo, FA& cl, int count) {
        e.hDir = 0; e.hRot = 0; e.hBroken = false; if (!stp::periodOk((int)S.spb) || (int)S.spb >= 3600) return;
        RTARRAY op(barOpen); if (op.count < count) return;
        stp::Engine E; const int first = std::max(0, count - 1 - stp::MAX_BARS);
        for (int i = first; i < count - 1; ++i) { stp::Bar b; b.t = (long long)times[i] - (long long)S.spb;
            const double o = (double)op[i], h = (double)hi[i], l = (double)lo[i], c = (double)cl[i]; if (!std::isfinite(o) || !std::isfinite(h) || !std::isfinite(l) || !std::isfinite(c) || h < l) continue;
            b.o = (long long)std::llround(o / S.tick); b.h = (long long)std::llround(h / S.tick); b.l = (long long)std::llround(l / S.tick); b.c = (long long)std::llround(c / S.tick); E.addBar(b); }
        const int nh = (int)E.H.size() - (E.curClosed ? 0 : 1); if (nh < 2) return;
        stp::Engine X; X.hourly = true;
        for (int j = 0; j < nh; ++j) { const stp::Hour& h = E.H[(size_t)j]; stp::Bar b; b.t = h.k * 3600; b.o = h.o; b.h = h.h; b.l = h.l; b.c = h.c; X.addBar(b); }
        X.sealTo((E.H[(size_t)nh - 1].k + 1) * 3600);
        e.hRot = X.zdir; if (X.S.empty()) return;
        const stp::Step& q = X.S.back(); e.hDir = q.dir; e.hPx = q.px; e.hTop = stp::stepTop(q); e.hBroken = q.brI >= 0;
    }
    // (0.7.0) his vwapTrend at the newest closed candle (VwapTrendLogic.h on this chart's closed candles, the session of that candle), kept per candle
    template <class TA, class FA> void vwTrend(S_& S, Ext& e, TA& times, FA& hi, FA& lo, FA& cl, int count) {
        RTARRAYI vo(barVolume); if (vo.count < count || count < 3) return;
        std::vector<svl::Bar> B; const int first = std::max(0, count - 1 - 700); B.reserve((size_t)(count - first));
        for (int i = first; i < count - 1; ++i) { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime((RTDATE)times[i], &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return;
            svl::Bar b; b.days = svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); b.endSec = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; b.h = (float)hi[i]; b.l = (float)lo[i]; b.c = (float)cl[i]; b.v = (double)vo[i]; B.push_back(b); }
        if (B.empty()) return;
        const vtl::Trend tr = vtl::fromChart(B, (int)B.size(), (int)S.spb, e.rthO, e.rthC);
        e.trendNow = vtl::level(tr); e.trendAt[(long long)times[count - 2]] = e.trendNow; while (e.trendAt.size() > 400) e.trendAt.erase(e.trendAt.begin());
    }
    virtual int scale(int, int, double* dMin, double* dMax) { if (dMin) *dMin = 0; if (dMax) *dMax = 1; return RTX_OK; }
    virtual int draw(void) {
        LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
        pump(true);
        S_* S = testState(); if (!S) return RTX_OK;
        Ext* e = ext(*S); if (!e) return RTX_OK;
        S->hov.left();
        try { render(*S, *e); } catch (...) { S->state = "draw error"; }
        return RTX_OK;
    }
    static const int LINE_H = 14;
    int put(const std::string& t, int x, int y, COLOR c, int lim) {
        const int w = (int)getTextWidth(t.c_str(), -1); if (x + w > lim) return -1;
        setTextColor(c); RCT r; r.set(rvh::coord(x), rvh::coord(y), rvh::coord(x + w), rvh::coord(y + LINE_H - 1)); r.drawText(t.c_str(), false, false);
        return w;
    }
    void render(S_& S, Ext& e) {
        e.bigBars = 0; e.qTags = 0;   // (0.30.0, the review) counts of THIS draw
        RCT pane; pane.getPaneRect(false);
        const long count = getBarCount(); if (count < 2) return;
        RTARRAYI times(barDateTime); if (times.count < count) return;
        int v0 = 0, v1 = 0; if (getVisibleBars(&v0, &v1) != RTX_OK) return; v0 = std::max(0, v0); v1 = std::min((int)count - 1, v1);
        FONT fp; fp.id = HELVETICA; fp.size = 9; fp.style = PLAIN; FONT fb = fp; fb.style = BOLD; FONT fl = fp; fl.size = 11; fl.style = BOLD; FONT fq = fl; fq.style = PLAIN;   // fq (0.5.0): the quiet letters C / A / E
        const double bw = (double)std::max(1, (int)getPixelsPerBar());
        std::vector<std::pair<int, rvs::Poc> > c; c.reserve((size_t)(v1 - v0 + 1));
        for (int i = v0; i <= v1; ++i) { const auto it = e.ps.poc.find((long long)times[i]); if (it == e.ps.poc.end()) continue; PNT p; p.set(i, 0.0f, kBarCenter); c.push_back(std::make_pair((int)p.h, it->second)); }
        // (0.11.0, Rassul 2026-11-16 19:31-20:20 CT "instead of having the buy and sell volume, would it be an issue if the book flow showed instead", "i want to put
        // book flow back ... delta change, delta and buy and sell volume can be invisible in the background") the pane's bars = BOOK FLOW: per candle the resting
        // orders ADDED minus PULLED near the price (bf::netOf, the very numbers lsBookFlow draws), bids left in green, offers right in red, a bar only when
        // the net is positive; (0.11.1) "1.6x" on the bigger bar = the bigger side / the smaller side. Buy / sell volume, delta and the letters' own
        // numbers are still computed (the reads use them) - not drawn.
        std::vector<double> bfx[2];
        struct BFc { int x = 0; long long net[2] = { 0, 0 }; double x2[2] = { 0, 0 }; long long t = 0; }; std::vector<BFc> BF;   // (0.21.5) per candle: bid / offer net (added - pulled), signed, and x the side's normal
        flr::In flowIn; bool flowOk = false; int flowBar = -1;   // (0.12.0)
        cbr::In cb; int cbBar = -1;   // (0.15.0) the one read: the candle under the mouse, else the last closed one
        std::vector<prd::Row> prRows;   // (0.45.0) the gold rows over the read (the read's candle) - (0.47.0) not drawn
        tbx::Box tbBox;                 // (0.47.0) the info box of the read's candle
        if (RV_SHOW_BOOKFLOW) {
            c.clear(); off::PaneBar lb; bool haveLive = false;                 // the forming candle: its numbers as of now (as lsBookFlow builds them)
            {   const auto it = S.accs.find(S.formingKey);
                if (it != S.accs.end() && it->second.events > 0 && (long long)times[(int)count - 1] == S.formingKey) { lb = S.ser.make(S.formingKey, S.e.numbers(it->second, S.formingKey == S.firstBarKey, S.params.load.p)); haveLive = lb.ok; } }
            auto netOf = [](const off::Rec& r, int s) { return r.addC[s] - r.pullC[s]; };   // = bf::netOf (BookFlowLogic.h): resting lots added - pulled on side s
            auto recOf = [&](int i) -> const off::Rec* { if (i == (int)count - 1) return haveLive ? &lb.r : nullptr;
                const auto it = S.ser.bars.find((long long)times[i]); return it != S.ser.bars.end() && it->second.ok ? &it->second.r : nullptr; };
            for (int i = v0; i <= v1; ++i) { const off::Rec* r = recOf(i); if (!r) continue;
                rvs::Poc q; q.ok = true; q.t = (long long)times[i]; q.buy = std::max(0LL, netOf(*r, off::BID)); q.sell = std::max(0LL, netOf(*r, off::ASK));
                {   // (0.11.1, Rassul 20:27 CT "i want ratios on bars where 1 is bigger than the other") the bigger side / the smaller side, on the bigger bar
                    const long long big = std::max(q.buy, q.sell), sml = std::min(q.buy, q.sell); const int sd = q.buy >= q.sell ? 0 : 1;
                    bfx[0].push_back(big > 0 && big != sml ? (sml > 0 ? std::min(99.9, (double)big / (double)sml) : 99.9) : 0.0); bfx[1].push_back((double)sd); }
                PNT p; p.set(i, 0.0f, kBarCenter); c.push_back(std::make_pair((int)p.h, q));
                {   // (0.21.5, Rassul 2026-11-20 13:15 CT "lets go with this") the Book Flow bar = the side's net (added - pulled), signed: + adding (solid), - pulling (hollow);
                    // its label = |net| / the side's normal (the mean |net| of the up to 20 candles before with a record, 10 at least), shown at BF_LABEL_X or more
                    BFc f; f.x = (int)p.h; f.t = (long long)times[i]; f.net[0] = netOf(*r, off::BID); f.net[1] = netOf(*r, off::ASK);
                    long long sm[2] = { 0, 0 }; int n = 0;
                    for (int j = i - 1; j >= 0 && n < 20 && i - j <= 60; --j) { const off::Rec* q2 = recOf(j); if (!q2) continue; ++n; sm[0] += std::llabs(netOf(*q2, off::BID)); sm[1] += std::llabs(netOf(*q2, off::ASK)); }
                    for (int s2 = 0; s2 < 2; ++s2) f.x2[s2] = n >= 10 && sm[s2] > 0 ? std::min(99.9, (double)std::llabs(f.net[s2]) * (double)n / (double)sm[s2]) : 0.0;
                    BF.push_back(f); } }
            {   // (0.12.0) the order flow read's candle: the one under the mouse, else the last closed one; its numbers + x the 20 candles before
                const int hbF = S.hov.hover.bar; flowBar = hbF >= 0 && hbF < (int)count - 1 ? hbF : (int)count - 2;   // (0.13.1) the forming candle (= the mouse right of the candles) reads the last closed one
                cbBar = flowBar;
                if (const off::Rec* r0 = cbBar >= 0 ? recOf(cbBar) : nullptr) {   // (0.15.0) the passive side of the one read: this very candle's Book Flow (no fallback - without it the read says so)
                    cb.bookOk = true;
                    for (int s2 = 0; s2 < 2; ++s2) { cb.add[s2] = r0->addC[s2]; cb.pull[s2] = r0->pullC[s2]; cb.pullNear[s2] = r0->pullClose[s2]; cb.ref[s2] = r0->refC[s2]; cb.ice[s2] = r0->ice[s2]; }
                    cb.hit[0] = r0->hitC[off::BID]; cb.hit[1] = r0->hitC[off::ASK]; cb.bigBuy = r0->aggrMax[off::ASK]; cb.bigSell = r0->aggrMax[off::BID]; }
                const off::Rec* r = flowBar >= 0 ? recOf(flowBar) : nullptr;
                // (0.13.1, his 09:32 CT screenshot: the read was blank) a candle without a Book Flow record (the feed restarted with IRT, a gap) falls back to
                // the newest earlier candle that has one, up to 10 back; the table's time shows which candle it is
                for (int j = flowBar - 1; !r && j >= 0 && j >= flowBar - 10; --j) { const off::Rec* q = recOf(j); if (q) { r = q; flowBar = j; } }
                if (r) { flowOk = true; std::vector<long long> pb[2], rb[2];
                    for (int j = flowBar - 1, n = 0; j >= 0 && n < flr::NORM_N && flowBar - j <= 3 * flr::NORM_N; --j) { const off::Rec* q = recOf(j); if (!q) continue; ++n; for (int s2 = 0; s2 < 2; ++s2) { pb[s2].push_back(q->pullC[s2]); rb[s2].push_back(q->refC[s2]); } }
                    for (int s2 = 0; s2 < 2; ++s2) { flowIn.add[s2] = r->addC[s2]; flowIn.pull[s2] = r->pullC[s2]; flowIn.ref[s2] = r->refC[s2]; flowIn.hit[s2] = r->hitC[s2]; flowIn.ice[s2] = r->ice[s2];
                        flowIn.pullX[s2] = flr::timesNormal(r->pullC[s2], pb[s2]); flowIn.refX[s2] = flr::timesNormal(r->refC[s2], rb[s2]); } } }
            {   // (0.14.0, Rassul 2026-11-17 11:16-12:12 CT "look at the green candle and the flow .. it doesnt match", "build") FACT M, once a second: the
                // forming candle's market orders for the HOD / LOD box's "Now" line - lo = lots sold (hitting the bids), hi = lots bought (lifting the
                // offers), val = |delta| x the median |delta| of the 20 candles before (0 = not known), side = delta's sign, state 0 = live
                const long long msM = off::steadyMs();
                if (msM - e.mPostMs >= 1000 || msM < e.mPostMs) { e.mPostMs = msM; std::vector<sb::Fact> mv;
                    if (haveLive) { std::vector<long long> dd; for (int j = (int)count - 2, nn = 0; j >= 0 && nn < flr::NORM_N && (int)count - 2 - j <= 3 * flr::NORM_N; --j) { const off::Rec* q = recOf(j); if (!q) continue; ++nn; dd.push_back(std::llabs(q->hitC[1] - q->hitC[0])); }
                        const long long dl = lb.r.hitC[1] - lb.r.hitC[0]; sb::Fact f; f.bar = (long long)times[(int)count - 1]; f.lo = (double)lb.r.hitC[0]; f.hi = (double)lb.r.hitC[1];
                        f.side = dl > 0 ? 1 : dl < 0 ? -1 : 0; f.val = flr::timesNormal(std::llabs(dl), dd); f.state = 0; f.proven = 0; mv.push_back(f); }
                    const char* msy = getSymbol(); const char* mcl = getChartLabel(); if (msy && mcl) { sb::postFacts('M', msy, getSecondsPerBar(), mcl, msM, mv); ++e.mPosts; } } }
        }
        static const std::map<long long, std::vector<rvs::Mark> > none;
        // (0.6.0) buy and sell volume side by side; no values; the "biggest in" count on a bar that is the biggest in 10+ candles
        // (0.15.0, Rassul 15:24 CT "bookflow at the top and delta with change in delta at the bottom") a pane 70 px or taller is split: Book Flow on top, delta below
        const int paneH = (int)(pane.bottom - pane.top); const bool split = RV_SHOW_BOOKFLOW && paneH >= 70; const int bfBottom = split ? (int)pane.top + paneH * 50 / 100 : (int)pane.bottom;   /* (0.21.5) the split line: BOOK FLOW above it, DELTA CHANGE below (Rassul 13:15 CT) */   // (0.15.2) bfBottom = the split line: DELTA above it, BOOK FLOW below (Rassul 17:58 CT "make the delta pane on the top instead")
        const std::vector<rvs::BSBar> B = (RV_DRAW_BOOKFLOW || true) ? std::vector<rvs::BSBar>() /* (0.21.5) the Book Flow bars are drawn in the split block below */ : split ? rvs::layoutBS(c, e.eng ? e.eng->marks : none, bfBottom + 2, pane.bottom, 12, bw, 14) : rvs::layoutBS(c, e.eng ? e.eng->marks : none, pane.top, bfBottom, 12, bw, LINE_H + 2);
        struct BfLab { int l, t, r, b, side; double x; char tx[16]; }; std::vector<BfLab> bfLab;   // (0.11.1) the ratio labels: bigger / smaller on the bigger bar, 1.2x or more; where two would overlap the bigger ratio stays
        if (RV_SHOW_BOOKFLOW) { setFont(fb);
            for (size_t k = 0; k < B.size() && k < bfx[0].size(); ++k) { const double x = bfx[0][k]; if (x < BF_RATIO_MIN) continue; const rvs::BSBar& b = B[k]; const int s = bfx[1][k] > 0.5 ? 1 : 0;
                BfLab L; L.x = x; L.side = s; if (x >= 99.0) std::snprintf(L.tx, sizeof L.tx, "99x+"); else std::snprintf(L.tx, sizeof L.tx, "%.1fx", x);
                const int w = (int)getTextWidth(L.tx, -1), cx = s == 0 ? b.x - b.w / 2 : b.x + 1 + b.w / 2, y = s == 0 ? b.numYB : b.numYS;
                L.l = cx - w / 2; L.r = L.l + w + 1; L.t = y; L.b = y + 12;
                if (!bfLab.empty()) { const BfLab& p = bfLab.back(); if (L.l < p.r + 2 && L.t < p.b && p.t < L.b) { if (L.x > p.x) bfLab.back() = L; continue; } }
                bfLab.push_back(L); } }
        for (const rvs::BSBar& b : B) {
            if (b.topB < b.bottom) off::fillFlat(this, b.x - b.w, b.topB, b.x, b.bottom, rvh::C_GREEN);
            if (b.topS < b.bottom) off::fillFlat(this, b.x + 1, b.topS, b.x + 1 + b.w, b.bottom, rvh::C_RED);
            setFont(fb);
            if (b.nB) { const std::string t = std::to_string(b.nB); const int w = (int)getTextWidth(t.c_str(), -1); const int cx = b.x - b.w / 2 - (b.nS ? w / 2 : 0); setTextColor(rvh::C_GREEN); RCT r; r.set(rvh::coord(cx - w / 2), rvh::coord(b.numYB), rvh::coord(cx - w / 2 + w + 1), rvh::coord(b.numYB + 12)); r.drawText(t.c_str(), false, false); }
            if (b.nS) { const std::string t = std::to_string(b.nS); const int w = (int)getTextWidth(t.c_str(), -1); const int cx = b.x + 1 + b.w / 2 + (b.nB ? w / 2 : 0); setTextColor(rvh::C_RED); RCT r; r.set(rvh::coord(cx - w / 2), rvh::coord(b.numYS), rvh::coord(cx - w / 2 + w + 1), rvh::coord(b.numYS + 12)); r.drawText(t.c_str(), false, false); }
            if (!b.marks.empty()) { setFont(fl); int tw = 0; std::vector<std::string> T;
                for (const rvs::Mark& m : b.marks) { std::string t(1, m.letter); T.push_back(t);   /* (Rassul 2026-11-11 22:19 CT "get rid of the ? mark after the signals so just have C instead of C?") no "?" */ tw += (int)getTextWidth(t.c_str(), -1) + 2; }
                int x = b.x - tw / 2; const int y = std::max((int)pane.top + LINE_H + 2, b.letY - 2);
                for (size_t k = 0; k < T.size(); ++k) { const int w = (int)getTextWidth(T[k].c_str(), -1); const bool sig = b.marks[k].letter == 'I';   /* (0.5.0, "ok build") the initiation is the signal: bold and bright; C / A / E are the story so far: plain and dim */
                    setFont(sig ? fl : fq); setTextColor(sig ? (b.marks[k].col > 0 ? rvh::C_GREEN : rvh::C_RED) : (b.marks[k].col > 0 ? rvh::C_BAR_GREEN : rvh::C_BAR_RED)); RCT r; r.set(rvh::coord(x), rvh::coord(y), rvh::coord(x + w + 1), rvh::coord(y + 13)); r.drawText(T[k].c_str(), false, false); x += w + 2; } }
        }
        if (split) {   // (0.15.0, 15:28 CT "the change in delta that is negative on the same side as the positive delta") per candle: delta (left, bright) and its
                       // change from the candle before (right, dim), both drawn UP from the bottom, green = buyers / red = sellers; a ratio over a change of 1.33x+ normal
            auto sessKey = [&](int i) -> long long { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime((RTDATE)times[i], &t)) return 0; long long k = (long long)(t.tm_year) * 400 + t.tm_yday; return t.tm_hour >= 17 ? k + 1 : k; };
            auto pocAt = [&](int i) -> const rvs::Poc* { if (i < 0 || i >= (int)count) return nullptr; const auto it = e.ps.poc.find((long long)times[i]); return it != e.ps.poc.end() && it->second.ok ? &it->second : nullptr; };
            // (0.17.0) the Wyckoff strip under the title row: up to 3 letters per candle, one under the other (Sp / Ut, A, E, I)
            // (0.17.1, Rassul 09:11 CT "the strip is taking up too much space ... get rid of the reversal read header ... make the letters smaller and use
            // 1 line ... if there are multiple letters, can you just make them smaller") ONE row at the very top of the pane (no title row), 9 pt; a candle
            // with 2+ letters writes them side by side in 7 pt
            const int WY_ROW = 11, wyTop = (int)pane.top + 2;
            const int wyShift = 0; (void)wyShift;   // (0.21.5) the strip sits over the Book Flow half   // a very low pane: the row is drawn over the bars' top
            {   // rebuilt only when a candle closed or a Book Flow record arrived (the same closed candles give the same letters - no repaint)
                auto hasRec = [&](int i) { if (i < 0) return 0; const auto it = S.ser.bars.find((long long)times[i]); return it != S.ser.bars.end() && it->second.ok ? 1 : 0; };
                const long long sig = (long long)times[(int)count - 2] * 16 + (pocAt((int)count - 2) ? 8 : 0) + hasRec((int)count - 2) * 4 + hasRec((int)count - 3) * 2 + hasRec((int)count - 4);
                if (sig != e.wySig) { e.wySig = sig;
                    auto recClosed = [&](int i) -> const off::Rec* { const auto it = S.ser.bars.find((long long)times[i]); return it != S.ser.bars.end() && it->second.ok ? &it->second.r : nullptr; };
                    // (0.18.1, Rassul 19:40 CT "all of the symbols are gone like A E I from the strip and the I is not displayed on the candles": at 5 PM
                    // the new session started and only ITS letters were kept, so the day's letters vanished) the letters of the current session AND the 3
                    // sessions before it (each session read by itself, exactly as before; at most 2,400 candles back) - the buy / sell volume comes from
                    // IRT's own volume at price, so earlier sessions keep their letters after a restart too
                    int dec = 0; { double t = S.tick; while (dec < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10.0; ++dec; } }
                    // (0.24.0) the 3-hour S / R as they stood BEFORE each candle traded (= at the close of the candle before): one walk over the chart's closed
                    // candles, in ticks (the same numbers the level file uses). A chart whose bar size does not divide 3 hours, or unreadable prices: none.
                    std::vector<lvm::H3> h3All; int h3Now = 0;
                    try { RTARRAY xh(barHigh), xl(barLow), xc(barClose); const int nC = (int)count - 1;
                        if (hsr::periodOk((int)S.spb) && S.tick > 0 && nC > 1 && xh.count >= nC && xl.count >= nC && xc.count >= nC) {
                            h3All.assign((size_t)nC + 1, lvm::H3()); hsr::Walk hw; hsr::Snap prev; lvm::PivWalk pw; pw.secs = 3600; pw.off = 0; lvm::Blk4 b4; lvm::Blk4 b3; b3.len = 10800; b3.off = 7200; lvm::PivSnap pprev;   /* (0.32.0) + the 3-hour bar (LevelMarks 1.21.0) */   /* (0.26.0) + the hourly pivots and the 4-hour high / low (LevelMarks 1.17.0) */
                            for (int i = 0; i < nC; ++i) { hsr::Bar q; q.t = (long long)times[i]; q.h = std::round((double)xh[i] / S.tick); q.l = std::round((double)xl[i] / S.tick); q.c = std::round((double)xc[i] / S.tick);
                                if (q.h < q.l) std::swap(q.h, q.l);
                                const hsr::Snap sn = (q.t > 0 && std::isfinite(q.h) && std::isfinite(q.l) && std::isfinite(q.c)) ? hw.add(q, (int)S.spb) : prev; prev = sn;
                                lvm::H3 z; const auto tk = [](bool ok, double x) -> long long { return ok && std::isfinite(x) && x > 0 ? (long long)std::llround(x) : 0LL; };
                                z.r1 = tk(sn.r1ok, sn.r1); z.r2 = tk(sn.r2ok, sn.r2); z.s1 = tk(sn.s1ok, sn.s1); z.s2 = tk(sn.s2ok, sn.s2);
                                // (0.26.0) the hourly pivots after this candle (= before the next) and the 4-hour high / low before THIS candle
                                const bool okq = q.t > 0 && std::isfinite(q.h) && std::isfinite(q.l) && std::isfinite(q.c);
                                if (okq) { const std::pair<long long, long long> f4 = b4.add(q.t, (long long)S.spb, (long long)std::llround(q.h), (long long)std::llround(q.l)); h3All[(size_t)i].h4h = f4.first > 0 ? f4.first : 0; h3All[(size_t)i].h4l = f4.second > 0 ? f4.second : 0;
                                    const std::pair<long long, long long> f3 = b3.add(q.t, (long long)S.spb, (long long)std::llround(q.h), (long long)std::llround(q.l)); h3All[(size_t)i].h3h = f3.first > 0 ? f3.first : 0; h3All[(size_t)i].h3l = f3.second > 0 ? f3.second : 0; }
                                const lvm::PivSnap ps = okq ? pw.add(q.t, (long long)S.spb, (long long)std::llround(q.h), (long long)std::llround(q.l), (long long)std::llround(q.c)) : pprev; pprev = ps;
                                z.hr1 = ps.r1; z.hr2 = ps.r2; z.hs1 = ps.s1; z.hs2 = ps.s2;
                                h3All[(size_t)i + 1] = z; }
                            const lvm::H3& zl = h3All.back(); h3Now = (zl.r1 > 0) + (zl.r2 > 0 && zl.r2 != zl.r1) + (zl.s1 > 0) + (zl.s2 > 0 && zl.s2 != zl.s1); } } catch (...) { h3All.clear(); h3Now = 0; }
                    wyr::Out all; int nBars = 0; int segEnd = (int)count - 2;
                    wyr::Out moreAll;   // (0.21.0) T / P / X, each session read by itself (decided on closed candles)
                    std::map<long long, lvm::Mark> lvAll; std::map<long long, std::pair<std::string, long long> > iLvAll;   // (0.19.0)
                    std::map<long long, std::vector<lvm::SMark> > seqAll;   // (0.20.0) FT / Tst / Rev after a Bk
                    std::map<long long, lvm::AbsMk> absAll; std::map<long long, int> tdAll;   /* (0.44.0) */ tdot::Chart tdX;
                    try { RTARRAY th0(barHigh), tl0(barLow), to0(barOpen), tc0(barClose); const int nC = (int)count - 1;   /* (0.44.0) the chart's closed candles for Thrust / PIC */
                        if (nC > 0 && th0.count >= nC && tl0.count >= nC && to0.count >= nC && tc0.count >= nC) for (int i = 0; i < nC; ++i) { tdX.T.push_back((long long)times[i]); tdX.O.push_back((double)to0[i]); tdX.H.push_back((double)th0[i]); tdX.L.push_back((double)tl0[i]); tdX.C.push_back((double)tc0[i]); }
                        if (!std::is_sorted(tdX.T.begin(), tdX.T.end())) tdX = tdot::Chart(); } catch (...) { tdX = tdot::Chart(); }   // (0.27.0) the Abs badges + the next-candle Ex
                    std::vector<lvm::ArCand> arAll; std::vector<lvm::BiCand> biAll;   /* (0.43.0) the BI candidates (LevelMarks 1.31.0), picked with the strength lines */   // (0.23.0) the AR candidates of every Cx (each session by itself); picked after the strength lines
                    // (0.18.4) the key / volume levels the I can reclaim (WyRead 1.1.0): the level files as they stand now - for the CURRENT session only
                    // (older sessions had other levels; they use their own pivot lows / highs); the moving VWAP and the HBO line are not reclaim levels
                    // (0.21.4, Rassul 2026-11-20 11:54 CT "would this have been a sweep" - NG 8:03 Sw ONH not drawn: no order feed on NG, so no engine and no levels)
                    // the key levels come from the order engine when it runs, else straight from the same level files (nl::levels, the 5 s cache) - the level
                    // marks (Bk / Sw / I / Cx) no longer need the order-by-order feed
                    std::vector<std::pair<long long, std::string> > lvSrc; if (e.eng && !e.eng->levels.empty()) lvSrc = e.eng->levels;
                    else { const std::string flex = rvh::flexDir(), mk = !e.mkt.empty() ? e.mkt : rvh::marketOf(S.market);
                        if (!flex.empty() && !mk.empty() && S.tick > 0) { const std::vector<nl::Level> v = nl::levels(e.lvc, flex + "\\", mk, S.symbol, off::steadyMs(), (long long)std::time(nullptr));
                            for (const nl::Level& l : v) if (l.px > 0 && lvSrc.size() < 400) lvSrc.push_back(std::make_pair((long long)std::llround(l.px / S.tick), l.name.substr(0, 24))); }
                        e.lvNoFeed = (int)lvSrc.size(); }
                    std::vector<wyr::Lvl> lvNow; for (const auto& lp : lvSrc) { if (!lvm::keyForI(lp.second, lp.first)) continue;   /* (0.21.2) the same rule, now LevelMarks keyForI (tested) */   /* (0.19.4, Rassul 14:14 CT "I should not print if there is no level") only the named key levels (the Bk / Sw list) - gamma / MenthorQ levels give no I */   /* (0.19.4, Rassul 14:12 CT "I didnt mention a level": the VWAP bands (VWAP-1 / -2 / +1 ...) move - an I that "reclaimed" today's band at its value NOW is not a level it reclaimed then; only VWAP itself was skipped before) */ wyr::Lvl z; z.px = lp.first; z.name = lp.second; lvNow.push_back(z); }
                    // (0.20.3, Rassul 2026-11-19 ~18:35 CT: after 5 PM the earlier sessions lost their key-level marks - ES 11-19 9:42 AM Sw PDL V99+) each
                    // session's range, so its wy lines can be frozen to RevRead\wymarks-<MKT>-<spb>-<YYYYMMDD>.txt and read back unchanged (WyFreeze.h)
                    struct SegR { int seg; std::string nm; long long t0, t1; }; std::vector<SegR> segs;
                    auto sessName = [&](int i) -> std::string { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime((RTDATE)times[i], &t)) return std::string();
                        if (t.tm_hour >= 17) { t.tm_mday += 1; t.tm_hour = 12; t.tm_isdst = -1; if (std::mktime(&t) == (time_t)-1) return std::string(); }
                        char b[16]; if (std::strftime(b, sizeof b, "%Y%m%d", &t) != 8) return std::string(); return std::string(b); };
                    {   // (0.28.0) lsTurn 1.6.0's Ex? of every candle it read whole, and the Tst line-3 decisions made before (kept for good: no repaint)
                        const std::string fx = rvh::flexDir(), mx = !e.mkt.empty() ? e.mkt : rvh::marketOf(S.market);
                        auto rd = [](const std::string& path, size_t cap, std::string& out, std::string* sg) -> int { struct stat st; if (stat(path.c_str(), &st) != 0) return 0; if ((size_t)st.st_size > cap) return -1;
                            const std::string z = std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime); if (sg && *sg == z) return 2;
                            std::ifstream f(path.c_str(), std::ios::binary); if (!f) return -1; out.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); if (sg) *sg = z; return 1; };
                        if (!fx.empty() && !mx.empty() && S.spb > 0) {
                            const std::string base = rvh::recDir(fx), sp = std::to_string((long long)S.spb);
                            std::string t; const int r1 = rd(base + "\\turnexq-" + mx + "-" + sp + ".txt", 262144, t, &e.teqSig);
                            if (r1 == 1) { std::map<long long, std::pair<int, int> > m; if (wyi::parseTeq(t, mx, (long long)S.spb, m)) e.teq.swap(m); } else if (r1 == 0) { e.teq.clear(); e.teqSig.clear(); }
                            const std::string p3 = base + "\\tstl3-" + mx + "-" + sp + ".txt"; if (p3 != e.tl3Path) { e.tl3Path = p3; e.tl3.clear(); e.tl3Loaded = false; e.tl3Dirty = false; }
                            if (!e.tl3Loaded) { std::string u; const int r3 = rd(p3, 262144, u, nullptr); std::map<long long, std::string> m;
                                if (r3 == 0) e.tl3Loaded = true; else if (r3 == 1) { if (wyi::parseTl3(u, mx, (long long)S.spb, m)) for (const auto& kv : m) e.tl3[kv.first] = kv.second; e.tl3Loaded = true; } } } }
                    std::set<long long> noSw;   // (0.38.0) LevelMarks 1.26.0: the closed candles whose own BVMax is under 99 can not be a Sw - known BEFORE run(), so a failed sweep candle keeps its Cx / Bk (ES 11-26 10:15 AM)
                    try { RTARRAYI vo(barVolume); RTARRAY so(barOpen), sc(barClose); const int nC = (int)count - 1;
                        if (nC > 0 && vo.count >= nC && so.count >= nC && sc.count >= nC) {
                            std::vector<long long> T((size_t)nC); std::vector<double> V((size_t)nC); std::vector<char> G((size_t)nC);
                            for (int i = 0; i < nC; ++i) { T[(size_t)i] = (long long)times[i]; const double vv = (double)vo[i]; V[(size_t)i] = std::isfinite(vv) && vv > 0 ? vv : 0.0; G[(size_t)i] = (double)sc[i] >= (double)so[i] ? 1 : 0; }
                            if (std::is_sorted(T.begin(), T.end())) noSw = lvm::swWeak(T, V, G); } } catch (...) { noSw.clear(); }
                    for (int seg = 0; seg < 4 && segEnd >= 0 && (int)count - 2 - segEnd < 2400; ++seg) {
                    std::vector<wyr::Bar> WB; std::vector<lvm::H3> WH;   /* (0.24.0) WH[j] = the 3h S / R before WB[j] */ const long long sk = sessKey(segEnd); int first = segEnd;
                    while (first > 0 && segEnd - first < 600 && sessKey(first - 1) == sk) --first;
                    for (int i = first; i <= segEnd; ++i) { const rvs::Poc* p = pocAt(i); if (!p) continue; wyr::Bar b; b.t = (long long)times[i];
                        b.h = p->hi; b.l = p->lo; b.c = p->close; b.o = p->open > 0 ? p->open : p->close; b.buy = p->buy; b.sell = p->sell; b.qTop = p->qTop; b.qBot = p->qBot; if (p->hi - p->lo + 1 >= 4) { b.qTopLots = p->qTopLots; b.qBotLots = p->qBotLots; }   /* (0.28.0) Tst line 3 */   /* (0.27.0) the Abs position line */
                        if (const off::Rec* r = recClosed(i)) { b.book = true; for (int s2 = 0; s2 < 2; ++s2) { b.addNet[s2] = r->addC[s2] - r->pullC[s2]; b.pull[s2] = r->pullC[s2]; /* (0.21.0) P / X */ b.aggrMax[s2] = r->aggrMax[s2]; b.sweepLv[s2] = r->sweepLv[s2]; b.ice[s2] = r->ice[s2]; } }
                        struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[i], &t)) b.when = off::clock12(t.tm_hour, t.tm_min);
                        WB.push_back(b); WH.push_back((size_t)i < h3All.size() ? h3All[(size_t)i] : lvm::H3()); }
                    nBars += (int)WB.size(); std::string dg = "s" + std::to_string(seg) + " bars " + std::to_string(WB.size());   // (0.21.7) LEVEL_MARKS
                    try { std::vector<wyr::Lvl> lvI; if (seg == 0) for (const wyr::Lvl& z : lvNow) if (lvm::levelForI(z.name, z.px)) lvI.push_back(z);   /* (0.21.2) no file PHH / PHL for the I (they move every hour - a repaint); the candle hour levels stay */
                        const wyr::Out o = wyr::run(WB, S.tick, dec, wyr::Params(), lvI); for (const auto& kv : o.marks) all.marks[kv.first] = kv.second; for (const auto& kv : o.reads) all.reads[kv.first] = kv.second;
                        // (0.19.0, Rassul 10:37 CT "put level under I too") the I's level as the candle tag's short name (MenthorQ / gamma: no name)
                        for (const auto& kv : o.ilv) { const auto hb = o.ilvHb.find(kv.first); int h = hb != o.ilvHb.end() ? hb->second : 0;
                            std::string nm = kv.second.second; long long lpx = kv.second.first;
                            {   // (0.21.2, "same priority as Bk / Sw") the ONE level shown = the best-priority level the candle reclaimed (LevelMarks iPick)
                                const auto ic = o.ilvC.find(kv.first); const auto mk2 = o.marks.find(kv.first); int sd = 0;
                                if (mk2 != o.marks.end()) for (const wyr::Mark& m : mk2->second) if (m.k == 'I') sd = m.dir;
                                wyr::Lvl z; if (ic != o.ilvC.end() && sd != 0 && lvm::iPick(ic->second, sd, z)) { nm = z.name; lpx = z.px; h = z.hb; } }
                            if (!lvm::iKey(lvm::pri(nm, h))) { nm.clear(); h = 0; }   // (0.21.3, Rassul 10:37 CT "I should only be on key levels that are named like overnight etc..") no hour level names an I
                            const std::string sn = lvm::iLevel(nm, h, nm.find("high") != std::string::npos); iLvAll[kv.first] = std::make_pair(sn, lpx); }
                        dg += " wy " + std::to_string(o.marks.size()); } catch (const std::exception& ex) { dg += std::string(" wy ERR ") + ex.what(); } catch (...) { dg += " wy ERR"; }
                    try { const wyr::Out o2 = wyr::more(WB, S.tick, dec); for (const auto& kv : o2.marks) moreAll.marks[kv.first] = kv.second; for (const auto& kv : o2.reads) moreAll.reads[kv.first] = kv.second; } catch (...) {}   // (0.21.0)
                    // (0.19.0, Rassul 10:20-10:40 CT, mockup v8, "go") Bk / Sw / Cx with one level each - the current session with the level files, earlier ones with their hour levels
                    const std::vector<long long> relNow = WB.empty() ? std::vector<long long>() : rvh::rvReleases(rvh::flexDir(), !e.mkt.empty() ? e.mkt : rvh::marketOf(S.market), WB.front().t, WB.back().t);   // (0.22.1)
                    std::vector<double> preV;   // (0.24.1) the volume of the 20 candles before the session's first: the Cx look-back (LevelMarks 1.15.0)
                    { for (int i = first - 1; i >= 0 && (int)preV.size() < 20; --i) { const rvs::Poc* p = pocAt(i); if (!p) continue; preV.push_back((double)(p->buy + p->sell)); } std::reverse(preV.begin(), preV.end()); }
                    try { const std::map<long long, lvm::Mark> lm = lvm::run(WB, seg == 0 ? lvNow : std::vector<wyr::Lvl>(), lvm::rthOpenMin(!e.mkt.empty() ? e.mkt : rvh::marketOf(S.market)), (long long)S.spb, &relNow, WH.size() == WB.size() && !h3All.empty() ? &WH : nullptr, &preV, noSw.empty() ? nullptr : &noSw)   /* (0.38.0) LevelMarks 1.26.0 noSw */   /* (0.24.0) LevelMarks 1.14.0: + the 3h S / R, a Sw only on a major level */   /* (0.22.0) LevelMarks 1.11.0: no Sw on the RTH opening candle; (0.22.1) 1.12.0: nor on a release candle */; for (const auto& kv : lm) lvAll[kv.first] = kv.second;
                        if (seg == 0) { try { e.cxLive = lvm::liveCx(WB, lm, &preV, &lvNow, WH.size() == WB.size() && !h3All.empty() ? &WH : nullptr);   /* (0.39.0) LevelMarks 1.27.0: the Cx? needs a level too */ } catch (...) { e.cxLive = std::make_pair(0LL, 0); } }   // (0.25.0) the live Cx? (this session, the last closed candle)
                        // (0.20.0, Rassul 15:35-16:58 CT, price-pane-cleanup-mockup.html) Bk -> FT -> Tst -> Rev (LevelMarks 1.3.0 seq), the session by itself
                        const std::map<long long, std::vector<lvm::SMark> > sq = lvm::seq(WB, lm); for (const auto& kv : sq) seqAll[kv.first] = kv.second;
                        if (e.tl3Loaded) {   // (0.28.0) the Tst's 3rd line (LevelMarks 1.19.0 tstL3), decided once the candle after the pivot closed; an older session decides its last pivot too
                            std::vector<double> preR; std::vector<lvm::PreQ> preQ;
                            for (int i = first - 1; i >= 0 && (int)preR.size() < 20; --i) { const rvs::Poc* p = pocAt(i); if (!p) continue; preR.push_back((double)(p->hi - p->lo)); lvm::PreQ z; if (p->hi - p->lo + 1 >= 4) { z.top = p->qTopLots; z.bot = p->qBotLots; } preQ.push_back(z); }
                            std::reverse(preR.begin(), preR.end()); std::reverse(preQ.begin(), preQ.end());
                            const std::map<long long, std::string> l3 = lvm::tstL3(WB, sq, &e.teq, &preV, &preR, &preQ, seg > 0);
                            for (const auto& kv : l3) if (!e.tl3.count(kv.first)) { e.tl3[kv.first] = kv.second; e.tl3Dirty = true; } }
                        { const std::map<long long, lvm::AbsMk> am = lvm::absMarks(WB, seg == 0 ? lvNow : std::vector<wyr::Lvl>(), !e.mkt.empty() ? e.mkt : rvh::marketOf(S.market), WH.size() == WB.size() && !h3All.empty() ? &WH : nullptr, &preV); for (const auto& kv : am) absAll[kv.first] = kv.second; }   // (0.27.0) the Abs badge (LevelMarks 1.18.0)
                        { const std::vector<lvm::ArCand> ac = lvm::arCands(WB, lm); arAll.insert(arAll.end(), ac.begin(), ac.end()); }
                        { std::vector<long long> dec; const std::map<long long, int> td = tdot::dots(WB, tdX, &e.tdDone, &dec); for (long long t : dec) { const auto q = td.find(t); e.tdDone[t] = q != td.end() ? q->second : 0; } for (const auto& kv : td) tdAll[kv.first] = kv.second; }   // (0.44.0) the thrust dots, decided once per closed candle (no repaint)
                        { const std::vector<lvm::BiCand> bc = lvm::biCands(WB, seg == 0 ? lvNow : std::vector<wyr::Lvl>(), lvm::rthOpenMin(!e.mkt.empty() ? e.mkt : rvh::marketOf(S.market)), (long long)S.spb, &relNow, WH.size() == WB.size() && !h3All.empty() ? &WH : nullptr); biAll.insert(biAll.end(), bc.begin(), bc.end()); }   // (0.43.0) the BI (Break In): pivot + first break of a major level + colour + overlap here, BVMax / BRMax 20+ below   // (0.23.0) the AR after a Cx: colour + overlap here, BRMax below
                        dg += " lv " + std::to_string(lm.size()) + " keys " + std::to_string(seg == 0 ? lvNow.size() : 0) + (seg == 0 ? " 3h " + std::to_string(h3Now) : std::string()); } catch (const std::exception& ex) { dg += std::string(" lv ERR ") + ex.what(); } catch (...) { dg += " lv ERR"; }
                    e.lmDiag = (seg == 0 ? std::string() : e.lmDiag + "; ") + dg;
                    { SegR r; r.seg = seg; r.nm = sessName(segEnd); r.t0 = (long long)times[first]; r.t1 = (long long)times[segEnd]; segs.push_back(r); }   // (0.20.3)
                    segEnd = first - 1; }
                    // (0.19.4, Rassul 14:14 CT "I should not print if there is no level") an I without a named level is not kept (letter strip, candle tag and file alike)
                    for (auto it = all.marks.begin(); it != all.marks.end(); ) { const auto il = iLvAll.find(it->first); const bool named = il != iLvAll.end() && !il->second.first.empty();
                        if (!named || !RV_SHOW_I) { std::vector<wyr::Mark>& v = it->second; v.erase(std::remove_if(v.begin(), v.end(), [](const wyr::Mark& m) { return m.k == 'I'; }), v.end()); }
                        if (it->second.empty()) { all.reads.erase(it->first); it = all.marks.erase(it); } else ++it; }
                    // (0.19.2) the strength line (his BVMax / BRMax, as the Volume / Range panes count it) for every Bk / Sw and I, from the chart's closed candles
                    std::map<long long, std::string> iStAll;
                    try { RTARRAYI vo(barVolume); RTARRAY sh(barHigh), sl(barLow), so(barOpen), sc(barClose); const int nC = (int)count - 1;
                        if (nC > 0 && vo.count >= nC && sh.count >= nC && sl.count >= nC && so.count >= nC && sc.count >= nC) {
                            std::vector<long long> T((size_t)nC); std::vector<double> V((size_t)nC), R((size_t)nC); std::vector<char> G((size_t)nC);
                            for (int i = 0; i < nC; ++i) { T[(size_t)i] = (long long)times[i]; const double vv = (double)vo[i]; V[(size_t)i] = std::isfinite(vv) && vv > 0 ? vv : 0.0;
                                R[(size_t)i] = lvm::rangeTicks((double)sh[i], (double)sl[i], S.tick); G[(size_t)i] = (double)sc[i] >= (double)so[i] ? 1 : 0; }
                            if (std::is_sorted(T.begin(), T.end())) { lvm::fillStrength(lvAll, T, V, R, G); e.lmDiag += " | after strength " + std::to_string(lvAll.size());
                                for (auto& kv : seqAll) for (lvm::SMark& m : kv.second) if (m.code == 'R') m.st = lvm::strengthAt(T, V, R, G, kv.first);   // (0.20.0) the Rev's strength line
                                { const std::map<long long, lvm::SMark> ar = lvm::arPick(arAll, lvAll, T, V, R, G); for (const auto& kv : ar) seqAll[kv.first].push_back(kv.second); }
                                { const std::map<long long, lvm::SMark> bi = lvm::biPick(biAll, T, V, R, G, tdX.T.empty() ? nullptr : &tdX);   /* (0.44.1) + Thrust / PIC 1.20 */ for (const auto& kv : bi) seqAll[kv.first].push_back(kv.second); }   // (0.43.0) the BI: the first candidate of each pivot with BVMax or BRMax 20+   // (0.23.0) the AR: the first candidate with BRMax 10+, with its strength line
                                for (const auto& kv : all.marks) for (const wyr::Mark& m : kv.second) if (m.k == 'I') { const std::string st = lvm::strengthAt(T, V, R, G, kv.first); if (!st.empty()) iStAll[kv.first] = st; }
                                // (0.21.3, Rassul 10:37 CT "we should have a 20 threshold just like sweeps") an I whose own candle's BVMax / BRMax is under 20 is not kept
                                for (auto it = all.marks.begin(); it != all.marks.end(); ) { const auto ti = std::lower_bound(T.begin(), T.end(), it->first);
                                    const bool weak = ti == T.end() || *ti != it->first || lvm::strengthN(V, R, G, (int)(ti - T.begin()), (int)(ti - T.begin())) < lvm::I_MIN;
                                    std::vector<wyr::Mark>& v = it->second; if (weak) v.erase(std::remove_if(v.begin(), v.end(), [](const wyr::Mark& m) { return m.k == 'I'; }), v.end());
                                    if (weak && v.empty()) { iStAll.erase(it->first); all.reads.erase(it->first); it = all.marks.erase(it); } else { if (weak) iStAll.erase(it->first); ++it; } } } } } catch (...) {}
                    e.iSt.swap(iStAll);
                    // (0.21.2, Rassul 09:20 CT "if both sweep and i are true, only show sweep") an I on a Sw candle of the same direction leaves the strip and the
                    // price chart (after the Sw strength rule, fillStrength, dropped the weak Sw's); it is kept in iSwAll and written to the wy file flagged (7th field "Sw") so the nightly still scores it
                    std::map<long long, int> iSwAll;
                    for (auto it = all.marks.begin(); it != all.marks.end(); ) { std::vector<wyr::Mark>& v = it->second;
                        for (auto q = v.begin(); q != v.end(); ) { if (q->k == 'I' && lvm::iUnderSw(lvAll, it->first, q->dir)) { iSwAll[it->first] = q->dir; q = v.erase(q); } else ++q; }
                        if (v.empty()) { all.reads.erase(it->first); it = all.marks.erase(it); } else ++it; }
                    e.lvKey.clear(); for (const wyr::Lvl& z : lvNow) if (lvm::pri(z.name, 0) >= 0 && z.name.find('|') == std::string::npos) e.lvKey.push_back(std::make_pair(z.px, z.name.substr(0, 24)));   // (0.19.0) the key / volume levels the BO indicator labels its Rly with
                    // (0.21.0) the read of a DRAWN T / P / X joins the candle's read (right of the last candle); hidden ones are journaled only
                    {   const std::string mkS = rvh::marketOf(S.market);
                        for (const auto& kv : moreAll.marks) for (const wyr::Mark& m : kv.second) { if (!wyr::showMore(m.k, mkS)) continue; const auto rd = moreAll.reads.find(kv.first); if (rd == moreAll.reads.end()) continue;
                            wyr::Read& rr = all.reads[kv.first]; if (rr.head.empty()) rr = rd->second; else if (rr.head != rd->second.head) { rr.lines.push_back(""); rr.lines.push_back(rd->second.head); for (const std::string& l : rd->second.lines) rr.lines.push_back(l); } } }
                    e.wyMore.marks.swap(moreAll.marks); e.wyMore.reads.swap(moreAll.reads);
                    {   e.wyBC.clear(); for (const auto& kv : lvAll) if (kv.second.code == 'B' || kv.second.code == 'C') { wyr::SMk x; x.lab = kv.second.code == 'B' ? "B" : "C"; x.dir = kv.second.dir; e.wyBC[kv.first].push_back(x); }
                        for (const auto& kv : all.marks) for (const wyr::Mark& m : kv.second) if (m.k == 'I') { wyr::SMk x; x.lab = "I"; x.dir = m.dir; e.wyBC[kv.first].push_back(x); } }   // (0.21.2) + the shown I's   // (0.21.0) B / C, replaced below by the published (frozen) file lines when they are written
                    e.wyBars = nBars; e.wy.marks.swap(all.marks); e.wy.reads.swap(all.reads); e.lvMarks.swap(lvAll); e.iLv.swap(iLvAll); e.lvSeq.swap(seqAll); e.absMk.swap(absAll); e.tdMk.swap(tdAll); if (e.tdDone.size() > 20000) e.tdDone.clear(); e.iSw.swap(iSwAll);
                    // (0.17.5, Rassul 13:08 CT "yes, just like the mockup" - the I letters on the SDMO pane too) the session's letters are published
                    // once per closed candle to lsFlexLevels\RevRead\wy-<MKT>-<secs>.txt (candle stamp|letter|dir); lsSDMO draws the I's from it, so the
                    // two panes always agree (and the nightly scores every letter from it)
                    try { const std::string flex = rvh::flexDir(), mk = rvh::marketOf(S.market);
                        if (!flex.empty() && !mk.empty() && S.spb > 0) {
                            const std::string head = "WY|1|" + mk + "|" + std::to_string((long long)S.spb) + "|" + RVS_VERSION + "\n"; std::string txt;   // (0.20.3) the body first, then the frozen sessions
                            for (const auto& kv : e.wy.marks) for (const wyr::Mark& m : kv.second) { txt += std::to_string(kv.first) + "|" + wyr::label(m) + "|" + std::to_string(m.dir);
                                if (m.k == 'I') { const auto il = e.iLv.find(kv.first); const auto is = e.iSt.find(kv.first); const std::string st = is != e.iSt.end() ? is->second : std::string();
                                    if (il != e.iLv.end()) txt += "|" + il->second.first + "|" + std::to_string(il->second.second) + "|" + st;   // (0.19.0) the I's level: 5 fields; (0.19.2) + its strength: 6
                                    else if (!st.empty()) txt += "||0|" + st; }
                                txt += "\n"; }
                            for (const auto& kv : e.iSw) { const auto il = e.iLv.find(kv.first); if (il == e.iLv.end()) continue; const auto is = e.iSt.find(kv.first);   // (0.21.2) the I under a Sw: recorded, flagged, never drawn
                                txt += wyi::iLine(kv.first, kv.second, il->second.first, il->second.second, is != e.iSt.end() ? is->second : std::string(), true) + "\n"; }
                            for (const auto& z : e.lvKey) txt += "L|" + std::to_string(z.first) + "|" + z.second + "\n";   // (0.19.0) the levels (WyMarks parseLevels)
                            for (const auto& kv : e.lvMarks) txt += std::to_string(kv.first) + "|" + lvm::codeText(kv.second.code) + "|" + std::to_string(kv.second.dir) + "|" + kv.second.lv + "|" + std::to_string(kv.second.px) + "|" + kv.second.st + "\n";   // (0.19.0) Bk / Sw / Cx; (0.19.2) + the strength (6th field, may be empty)
                            for (const auto& kv : e.lvSeq) for (const lvm::SMark& m : kv.second) {   // (0.20.0) FT: 3 fields; Tst: level + its % (no dashed line: px 0); Rev: + its strength
                                txt += std::to_string(kv.first) + "|" + lvm::seqText(m.code) + "|" + std::to_string(m.dir);
                                if (m.code == 'T') { const auto q3 = e.tl3.find(kv.first); txt += "|" + m.lv + "|0|" + (q3 != e.tl3.end() ? q3->second : std::string()); }   /* (0.28.0) line 3 = A+E / E / A! / blank (was the retrace %) */ else if (m.code == 'N') txt += "|" + m.lv + "|" + std::to_string(m.px) + "|" + m.st;   /* (0.43.0) BI: level, its price, strength (6 fields) */ else if (m.code == 'R' || m.code == 'A') txt += "||0|" + m.st;   // (0.23.0) AR: as a Rev - no level, its strength
                                txt += "\n"; }
                            for (const auto& kv : e.tdMk) txt += std::to_string(kv.first) + "|TD|" + std::to_string(kv.second) + "\n";   // (0.44.0) the thrust dot: 3 fields
                            // (0.27.0) the Abs badge: "stamp|Abs|dir|<Top 21% / Low 21% or empty>|<level px>|<level short name>"; its next-candle Ex: "stamp|Ex|dir"
                            for (const auto& kv : e.absMk) { txt += std::to_string(kv.first) + "|Abs|" + std::to_string(kv.second.dir) + "|" + lvm::absPos(kv.second) + "|" + std::to_string(kv.second.lvPx) + "|" + kv.second.lv + "\n";
                                if (kv.second.ex && kv.second.exT > 0) txt += std::to_string(kv.second.exT) + "|Ex|" + std::to_string(kv.second.dir) + "\n"; }
                            auto putFile = [](const std::string& path, const std::string& body) { const std::string tmp = path + ".tmp";
                                bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << body; f.flush(); ok = f.good(); } }
#if defined(_WIN32)
                                if (ok && !::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) std::remove(tmp.c_str());
#else
                                if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) std::remove(tmp.c_str());
#endif
                                if (!ok) std::remove(tmp.c_str()); };
                            auto getFile = [](const std::string& path) -> std::string { struct stat st; if (stat(path.c_str(), &st) != 0 || (size_t)st.st_size > wyf::MAX_BYTES) return std::string();
                                std::ifstream f(path.c_str(), std::ios::binary); if (!f) return std::string(); return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); };
                            // (0.20.3) the frozen sessions: the live one is written as computed; once over (the forming candle is in a newer session) its file is
                            // read back unchanged (+ any candle that closed after its last write) and replaces the recompute, which had only hour levels
                            std::vector<wyf::Seg> sg; for (const SegR& g : segs) { wyf::Seg x; x.seg = g.seg; x.nm = g.nm; x.t0 = g.t0; x.t1 = g.t1; sg.push_back(x); }
                            const bool liveSame = (int)count >= 2 && sessKey((int)count - 1) == sessKey((int)count - 2);
                            const std::string dir = rvh::recDir(flex), pre = dir + "\\wymarks-" + mk + "-" + std::to_string((long long)S.spb) + "-";
                            const std::vector<std::string> fin = wyf::apply(wyf::splitLines(txt), sg, liveSame, mk, (long long)S.spb,
                                [&](const std::string& nm) { return pre + nm + ".txt"; }, getFile, putFile);
                            std::string out = head; for (const std::string& ln : fin) out += ln + "\n";
                            // (0.21.0) the strip's B / C = the Bk / Cx lines the price chart draws (the same frozen file lines - they never change)
                            {   std::map<long long, std::vector<wyr::SMk> > bc = wyr::stripFromLines(fin);   // (0.21.2) + the I (WyRead 1.9.0): the strip shows what the price chart shows, frozen sessions included
                                e.wyBC.swap(bc); }
                            // (0.21.0) the T / P / X journal (every one computed, shown or not): RevRead\wyx-<MKT>-<spb>.txt "stamp|letter|dir|shown"; a
                            // separate file so the readers of wy-<MKT>-<spb>.txt (lsRevReadMarks, lsSDMO, lsBreakout, lsHodLod, lsVolRead, lsWavePOC) see no new codes
                            {   std::string jx = "WYX|1|" + mk + "|" + std::to_string((long long)S.spb) + "|" + RVS_VERSION + "\n";
                                for (const auto& kv : e.wyMore.marks) for (const wyr::Mark& m : kv.second) jx += std::to_string(kv.first) + "|" + wyr::label(m) + "|" + std::to_string(m.dir) + "|" + (wyr::showMore(m.k, mk) ? "1" : "0") + "\n";
                                putFile(rvh::recDir(flex) + "\\wyx-" + mk + "-" + std::to_string((long long)S.spb) + ".txt", jx); }
                            putFile(rvh::recDir(flex) + "\\wy-" + mk + "-" + std::to_string((long long)S.spb) + ".txt", out);
                            if (e.tl3Dirty && e.tl3Loaded && !e.tl3Path.empty()) { putFile(e.tl3Path, wyi::tl3Text(e.tl3, mk, (long long)S.spb, RVS_VERSION)); e.tl3Dirty = false; }   // (0.28.0)
                            // (0.25.0) the live Cx? in a file of its own (lsRevReadMarks draws it; nothing else reads it; never in the wy / wymarks records):
                            // RevRead\wylive-<MKT>-<spb>.txt  "WYL|1|<MKT>|<spb>|<version>" then "stamp|Cx?|dir" (or no line)
                            putFile(rvh::recDir(flex) + "\\wylive-" + mk + "-" + std::to_string((long long)S.spb) + ".txt", "WYL|1|" + mk + "|" + std::to_string((long long)S.spb) + "|" + RVS_VERSION + "\n"
                                + (e.cxLive.first > 0 && !e.lvMarks.count(e.cxLive.first) ? std::to_string(e.cxLive.first) + "|Cx?|" + std::to_string(e.cxLive.second) + "\n" : std::string())); } } catch (...) {} } }
            if (RV_DRAW_STRIP) {   FONT f7 = fb; f7.size = 7;
                // (0.17.4, Rassul 09:53 CT "make the signal strip have a dark gray background") a dark gray band behind the letters, from the pane's left
                // edge to just past the last candle (never under the read text on the right)
                {   const int lastI = std::min(v1, (int)count - 1); PNT pl; pl.set(lastI, 0.0f, kBarCenter); PNT pp; pp.set(std::max(v0, lastI - 1), 0.0f, kBarCenter);
                    const int half = std::max(2, ((int)pl.h - (int)pp.h) / 2 + 1);
                    off::fillFlat(this, (int)pane.left, wyTop - 1, (int)pl.h + half, wyTop + WY_ROW + 1, rvh::C_STRIP); }
                const std::string mkD = rvh::marketOf(S.market);
                for (int i = v0; i <= v1 && i < (int)count - 1; ++i) { const long long ti = (long long)times[i];
                    // (0.21.0, Rassul 2026-11-20 05:52 CT) the candle's letters = A / E / Sp / Ut (+ I when shown) + the drawn T / P / X + B / C, at most 2
                    // by priority (WyRead stripPick: Sp / Ut > T > P > A > X > E > B > C), the same colours and sizes as before
                    std::vector<wyr::SMk> cand;
                    { const auto it = e.wy.marks.find(ti); if (it != e.wy.marks.end()) for (const wyr::Mark& m : it->second) { if (m.k == 'I') continue;   /* (0.21.2) the I comes with B / C from the published lines */ wyr::SMk x; x.lab = wyr::label(m); x.dir = m.dir; cand.push_back(x); } }
                    { const auto it = e.wyMore.marks.find(ti); if (it != e.wyMore.marks.end()) for (const wyr::Mark& m : it->second) if (wyr::showMore(m.k, mkD)) { wyr::SMk x; x.lab = wyr::label(m); x.dir = m.dir; cand.push_back(x); } }
                    { const auto it = e.wyBC.find(ti); if (it != e.wyBC.end()) for (const wyr::SMk& x : it->second) cand.push_back(x); }
                    const std::vector<wyr::SMk> pick = wyr::stripPick(cand, 2); if (pick.empty()) continue;
                    PNT pt; pt.set(i, 0.0f, kBarCenter); const int cx = (int)pt.h; const bool many = pick.size() > 1; setFont(many ? f7 : fb);
                    int tw = 0; for (const wyr::SMk& m : pick) tw += (int)getTextWidth(m.lab.c_str(), -1);
                    int xx = cx - tw / 2; const int yy = wyTop + (many ? 1 : 0);
                    for (const wyr::SMk& m : pick) { const std::string t = m.lab; const int w = (int)getTextWidth(t.c_str(), -1);
                        setTextColor(m.dir > 0 ? rvh::C_GREEN : rvh::C_RED); RCT r; r.set(rvh::coord(xx), rvh::coord(yy), rvh::coord(xx + w + 1), rvh::coord(yy + WY_ROW)); r.drawText(t.c_str(), false, false); xx += w; } } }
            const int dTop = bfBottom + 3, dBot = (int)pane.bottom - 2, dH = dBot - dTop - 14;   // (0.21.5) the BOTTOM half: the title row, then the change bars   // (0.15.2) the top half under the title row; 14 px kept for the labels; (0.17.0) under the Wyckoff strip
            struct DB { int x; long long dl, chg; bool hasChg; double lab; long long sess; }; std::vector<DB> D;
            for (int i = v0; RV_DRAW_BOOKFLOW && i <= v1; ++i) { const rvs::Poc* p = pocAt(i); if (!p) continue; const rvs::Poc* q = pocAt(i - 1); DB d;   /* (0.30.0, the review) only while the delta-change bars are drawn */ PNT pt; pt.set(i, 0.0f, kBarCenter); d.x = (int)pt.h; d.dl = p->cdlt; d.hasChg = q != nullptr; d.chg = q ? p->cdlt - q->cdlt : 0; d.lab = 0;
                if (q) { std::vector<long long> h; for (int k = i - 1; k >= 1 && (int)h.size() < 20 && i - k <= 40; --k) { const rvs::Poc* a = pocAt(k); const rvs::Poc* b2 = pocAt(k - 1); if (a && b2) h.push_back(a->cdlt - b2->cdlt); }
                    if (h.size() >= 10) d.lab = cbr::changeLabel(d.chg, cbr::medAbs(h)); }
                d.sess = sessKey(i); D.push_back(d); }
            // (0.15.2, Rassul 17:58 CT "the delta is not drawing on the new bar") the FORMING candle is drawn live: its delta so far from IRT's volume at price
            if (RV_DRAW_BOOKFLOW && v1 >= (int)count - 1 && count >= 2) { RTARRAYP vap(barVolumeProfile); std::vector<rvs::VRow> rows; double pv = 0;   /* (0.30.0) as above */
                if (rvh::vapRows(vap, (int)count - 1, S.tick, rows, pv) > 0) { long long dl = 0; for (const rvs::VRow& r : rows) dl += r.dlt; const rvs::Poc* q = pocAt((int)count - 2);
                    DB d; PNT pt; pt.set((int)count - 1, 0.0f, kBarCenter); d.x = (int)pt.h; d.dl = dl; d.hasChg = q != nullptr; d.chg = q ? dl - q->cdlt : 0; d.lab = 0; d.sess = sessKey((int)count - 1); D.push_back(d); } }
            // (0.15.2) each SESSION is scaled by itself (the evening's bars were too small to see next to the day session's), on the session's 95th
            // percentile so one huge bar does not flatten the rest - a taller bar is clipped at the top
            std::map<long long, long long> mxS; { std::map<long long, std::vector<long long> > all; for (const DB& d : D) { if (d.hasChg) all[d.sess].push_back(std::llabs(d.chg)); }
                for (auto& kv : all) { std::vector<long long>& v = kv.second; std::sort(v.begin(), v.end()); const long long p95 = v.empty() ? 0 : v[(size_t)std::min(v.size() - 1, (size_t)(0.95 * (double)v.size()))]; mxS[kv.first] = std::max(1LL, p95 * 115 / 100); } }
            const long long mx = 1;
            const int w = std::max(1, (int)std::lround(bw * 0.5));   // (0.21.5) one bar per candle now
            if (!RV_DRAW_BOOKFLOW) {   // (0.45.0, Rassul 2026-11-27 15:06-19:31 CT, PressRead.h) the PRESSURE bars + the read rows at the top of the pane.
                // Per closed candle: LEFT bright = |delta| vs its 14 candles before (green buyers / red sellers); RIGHT dark = |bids net added - offers net
                // added| vs its 14 before (dark green = bids built more, dark red = offers) - only candles with an order record; a ratio at 1.9x+ (two labels
                // that touch: the bigger stays). Top: "Context: ..." (only near a stop run) then "Cause: ... => Effect: ..." of the read's candle (the candle
                // under the mouse, else the last closed one). Every candle is a CLOSED candle - the forming one has no bars and no read.
                FONT f10 = fp; f10.size = 10; f10.style = PLAIN; FONT f10b = f10; f10b.style = BOLD;
                const int lastC = (int)count - 2, hist0 = std::max(0, std::min(v0, cbBar >= 0 ? cbBar : v0) - 460);
                std::vector<prd::Cdl> PC((size_t)std::max(0, lastC + 1)); std::vector<long long> PK(PC.size(), 0);
                for (int i = hist0; i <= lastC; ++i) { PK[(size_t)i] = (long long)times[i] - 2082844800LL;   // SR journal time = RTDATE (1904) - 1970 offset (local)
                    const rvs::Poc* p = pocAt(i); if (!p || p->hi <= 0 || p->lo <= 0 || p->close <= 0) continue;
                    prd::Cdl& c = PC[(size_t)i]; c.ok = true; c.o = (double)(p->open > 0 ? p->open : p->close) * S.tick; c.h = (double)p->hi * S.tick; c.l = (double)p->lo * S.tick; c.c = (double)p->close * S.tick;
                    c.buy = p->buy; c.sell = p->sell;
                    const auto ri = S.ser.bars.find((long long)times[i]);
                    if (ri != S.ser.bars.end() && ri->second.ok) { const off::Rec& r = ri->second.r; c.book = true; c.nb = r.addC[off::BID] - r.pullC[off::BID]; c.na = r.addC[off::ASK] - r.pullC[off::ASK];
                        c.iceB = r.iceTraded[off::BID]; c.iceA = r.iceTraded[off::ASK]; } }
                std::vector<srr::Cdl> SC(PC.size());   // (0.70.0) the stop-run pane's candles: PC + the order record's attacker / iceberg numbers
                for (int i = hist0; i <= lastC; ++i) { const prd::Cdl& c = PC[(size_t)i]; if (!c.ok) continue; srr::Cdl& d = SC[(size_t)i];
                    d.ok = true; d.o = c.o; d.h = c.h; d.l = c.l; d.c = c.c; d.buy = c.buy; d.sell = c.sell; d.book = c.book; d.nb = c.nb; d.na = c.na;
                    const auto ri = S.ser.bars.find((long long)times[i]);
                    if (ri != S.ser.bars.end() && ri->second.ok && !ri->second.r.partial) { const off::Rec& r = ri->second.r; d.rec = true; d.thrAggr = r.thrAggr;
                        for (int s2 = 0; s2 < 2; ++s2) { d.aggrC[s2] = r.aggrC[s2]; d.aggrMax[s2] = r.aggrMax[s2]; d.sweepSize[s2] = r.sweepSize[s2]; d.sweepLv[s2] = r.sweepLv[s2]; d.ice[s2] = r.ice[s2]; d.iceShown[s2] = r.iceShown[s2]; d.iceTraded[s2] = r.iceTraded[s2]; } } }
                auto clockOf = [&](int k) { struct tm t; std::memset(&t, 0, sizeof t); return k >= 0 && k < (int)count && getLocaltime((RTDATE)times[k], &t) ? off::clock12(t.tm_hour, t.tm_min) : std::string(); };
                std::vector<prd::KeyRun> runs; runs.reserve(e.sr.jf.rall.size());
                for (const srb::RAll& a : e.sr.jf.rall) { prd::KeyRun r; r.end = a.end; r.lvl = a.lvl; r.px = (double)a.px * S.tick; r.side = a.side; r.x = a.x; r.vol = a.vol; r.ovol = a.ovol; r.reach = (double)a.reach * S.tick; runs.push_back(r); }
                const std::map<long long, sr::JBar>& jb = e.sr.jf.J.bars;
                auto burst = [&](long long end, int side) -> double { const auto it = jb.find(end); return it == jb.end() ? -1.0 : side < 0 ? it->second.xD : it->second.xU; };
                // (0.46.0) the local swing-run table: rebuilt only when a candle closes, the window moves or the journal gets new candle lines
                { const long long lk = lastC >= 0 && lastC < (int)PK.size() ? PK[(size_t)lastC] : 0;
                  if (lk != e.ltabKey || hist0 != e.ltabN || jb.size() != e.ltabJ || e.ltab.lo.size() != PC.size()) { e.ltab = prd::localTable(PC, PK, burst); e.ltabKey = lk; e.ltabN = hist0; e.ltabJ = jb.size(); } }
                if (runs.size() < e.ptagRuns || e.ptags.size() > 6000) e.ptags.clear();   // a new session's journal (or too many): start over
                e.ptagRuns = runs.size();
                auto tagOf = [&](int i) -> prd::Tags {   // the SR / A marks of closed candle i; final (cached) once 3+ candles back
                    const long long k = PK[(size_t)i]; const auto it = e.ptags.find(k); if (it != e.ptags.end()) return it->second;
                    const prd::Tags g = prd::tags(PC, PK, i, runs, e.ltab, clockOf, S.tick, e.tune.ok() ? e.tune.srMin : prd::SR_MIN_REL); if (i <= lastC - 3) e.ptags[k] = g; return g; };
                const int rowY0 = (int)pane.top + 2, rowH2 = 15, bTop = rowY0 + 2 * rowH2 + 12 + 12, sqStripH = RV_SEQ_MARKS && (int)pane.bottom - (int)pane.top >= 60 ? 29 : 0,   /* (0.63.0) the Signals strip: 2 rows of letters (was 15: the Stops values) */   /* (0.60.3, Rassul 2026-12-01 05:53 CT "i dont see the stops strips at the bottom of the indicator") shown on panes 60+ px tall (was 150: his pane is ~95 px) */ bAll = (int)pane.bottom - 2 - sqStripH;   // (0.58.0) the stops strip: the last 15 px of a pane 150+ px tall
                const int hbH = !RV_SPIKE && bAll - bTop >= 90 ? (int)((bAll - bTop) * 0.36) : 0;   // (0.48.0) the Hit back part: the lower 36% when the pane is 90+ px under the read rows
                const int bBot = bAll - (hbH > 0 ? hbH + 6 : 0), bH = bBot - bTop;   // (0.46.0) bTop +24 px: room over the labels for the A / SR marks
                int limTop = (int)pane.right - 6; if (v1 >= (int)count - 1) { PNT q; q.set((int)count - 1, 0.0f, kBarCenter); limTop = std::min(limTop, (int)q.h + (int)bw); }
                struct SqHit { bool ok = false; int dir = 0, col = 0, lcol = 0; bool rec = false, loc = false; std::string line, read; } sqHit;   // (0.56.0) the hit back of the read candle's run, for the line and the read
                std::map<int, int> sqY; struct SqBox { int l, t, r, b; }; std::vector<SqBox> sqOcc;   // (0.54.0) per candle: the y the letters stand on; the ratio labels drawn (letters keep clear)
                if (bH > 8 && RV_SPIKE) {   // (0.70.0) THE STOP RUN PANE: per recorded run (SR / sr) its spike, then ONE hit-back bar - nothing else
                    const double CAP = 5.0; const int ww = std::max(2, (int)std::lround(bw * 0.7)); auto hOf = [&](double v) { return std::min(bH, std::max(1, (int)std::lround(std::min(v, CAP) / CAP * bH))); };
                    /* (0.72.3, Rassul 2026-12-03 19:18 CT "remove the line") no hit-back rule line in the stop run pane */
                    FONT f10s = f10; f10s.style = BOLD; setFont(f10s); long long nSp = 0;
                    auto bar = [&](int i, double v, COLOR fill, COLOR ink) { PNT pt; pt.set(i, 0.0f, kBarCenter); const int x = (int)pt.h, h = hOf(v);
                        if (x - ww / 2 + ww > limTop) return;
                        off::fillFlat(this, x - ww / 2, bBot - h, x - ww / 2 + ww, bBot, fill);
                        char t[16]; std::snprintf(t, sizeof t, "%.1fx", std::min(99.9, v)); const int tw2 = (int)getTextWidth(t, -1);
                        setTextColor(ink); RCT r; r.set(rvh::coord(x - tw2 / 2), rvh::coord(std::max(bTop - 13, bBot - h - 13)), rvh::coord(x - tw2 / 2 + tw2 + 1), rvh::coord(std::max(bTop - 1, bBot - h - 1))); r.drawText(t, false, false); };
                    for (int i = std::max(v0, hist0); i <= v1 && i <= lastC; ++i) { const auto it = e.sq.m.find((long long)times[i]); if (it == e.sq.m.end()) continue;
                        for (const sqm::Mark& m : it->second) { if (m.code != sqm::SR || m.dir == 0) continue;
                            const double sp = burst(PK[(size_t)i], m.dir > 0 ? -1 : 1);   // the stops: sellers under a low (red), buyers over a high (green)
                            if (sp > 0) bar(i, sp, m.dir > 0 ? rvh::C_RED : rvh::C_GREEN, m.dir > 0 ? rvh::C_RED : rvh::C_GREEN);
                            const srr::Hit H = srr::hitOf(SC, i, m.dir, lastC, e.srp);
                            if (H.j >= 0 && H.j <= v1) bar(H.j, std::max(H.mx, H.bx), H.limit ? (m.dir > 0 ? rvh::C_BAR_GREEN : rvh::C_BAR_RED) : (m.dir > 0 ? rvh::C_GREEN : rvh::C_RED), m.dir > 0 ? rvh::C_GREEN : rvh::C_RED);
                            ++nSp; break; } }
                    e.spikes = nSp; setFont(f10);
                }
                if (bH > 8 && !RV_SPIKE) {
                    const int wb = std::max(1, (int)std::lround(bw * 0.36)); const double RMAX = 4.5;
                    struct PL { int l, r, t; double x; int side; bool sr; }; std::vector<PL> labs; setFont(f10);
                    struct AM { int x, yb, side; }; std::vector<AM> ams;   // (0.46.0) A = an absorption read on the candle, in the absorber's colour
                    // (0.49.0) the bars' yardstick = the normal for that time of day (HitBack.h todNormal); a label only on that yardstick, at the
                    // market's threshold; too little history for a candle = its 14-candle height as before and no label
                    const hbk::Par todP = e.tune.ok() ? e.tune : hbk::parFor(rvh::marketOf(S.market)); const double todThr = prd::LABEL_X; (void)todP;   /* (0.56.0, Rassul 13:11 CT "just use 1.9 is almost double the average") a flat 1.9x on every market */ long long nLab = 0;
                    for (int i = std::max(v0, hist0); i <= v1 && i <= lastC; ++i) { prd::BarPair bp = prd::bars(PC, i); const prd::Cdl& pc = PC[(size_t)i]; if (!pc.ok) continue;
                        bool tod[2] = { false, false };
                        {   const long long kk = (long long)times[i];
                            const double nA = hbk::todNormal(e.todD, kk, (int)S.spb); if (nA > 0) { tod[0] = true; bp.agg = (double)std::llabs(pc.d()) / nA; bp.aSide = pc.d() >= 0 ? 1 : -1; }
                            if (pc.book) { const double nP = hbk::todNormal(e.todB, kk, (int)S.spb); if (nP > 0) { tod[1] = true; bp.pas = (double)std::llabs(pc.nb - pc.na) / nP; bp.pSide = pc.nb - pc.na >= 0 ? 1 : -1; } } }
                        if (bp.agg <= 0 && bp.pas <= 0) continue;
                        PNT pt; pt.set(i, 0.0f, kBarCenter); const int x = (int)pt.h; const prd::Tags tg = tagOf(i); bool srLab = false;
                        const int hA = bp.agg > 0 ? std::min(bH, std::max(1, (int)std::lround(bp.agg / RMAX * bH))) : 0, hP = bp.pas > 0 ? std::min(bH, std::max(1, (int)std::lround(bp.pas / RMAX * bH))) : 0;
                        if (hA > 0) off::fillFlat(this, x - wb, bBot - hA, x, bBot, bp.aSide >= 0 ? rvh::C_GREEN : rvh::C_RED);
                        if (hP > 0) off::fillFlat(this, x + 1, bBot - hP, x + 1 + wb, bBot, bp.pSide >= 0 ? rvh::C_BAR_GREEN : rvh::C_BAR_RED);
                        for (int k = 0; k < 2; ++k) { const double rx = k == 0 ? bp.agg : bp.pas; if (!tod[k] || rx < todThr) continue; ++nLab;
                            char t[16]; std::snprintf(t, sizeof t, "%.1fx", std::min(99.9, rx)); const int tw2 = (int)getTextWidth(t, -1);
                            const int cx = k == 0 ? x - wb / 2 : x + 1 + wb / 2, top = std::max(bTop - 13, bBot - (k == 0 ? hA : hP) - 13);
                            PL L; L.l = cx - tw2 / 2; L.r = L.l + tw2 + 1; L.t = top; L.x = rx; L.side = k == 0 ? bp.aSide : bp.pSide; L.sr = !RV_SEQ_MARKS && (L.side >= 0 ? tg.srUp : tg.srDn); if (L.sr) srLab = true; { const std::map<int, int>::iterator sy = sqY.find(i); if (sy == sqY.end() || top < sy->second) sqY[i] = top; }
                            if (!labs.empty()) { PL& q = labs.back(); if (L.l < q.r + 2 && L.t < q.t + 12 && q.t < L.t + 12) { if ((L.sr && !q.sr) || (L.sr == q.sr && L.x > q.x)) q = L; continue; } }   // (0.46.2) a label with SR wins a collision
                            labs.push_back(L); }
                        if (sqY.find(i) == sqY.end()) sqY[i] = bBot - std::max(hA, hP) - 1;
                        if (!RV_SEQ_MARKS && (tg.srUp || tg.srDn) && !srLab) {   // (0.49.0) the SR mark stands on its own when no ratio label carries it (x < 0 = no number)
                            const int w2 = (int)getTextWidth("SR", -1); PL L; L.l = x - w2 / 2; L.r = L.l + w2 + 1; L.t = std::max(bTop - 13, bBot - std::max(hA, hP) - 1); L.x = -1.0; L.side = tg.srUp ? 1 : -1; L.sr = true;
                            if (!labs.empty()) { PL& q = labs.back(); if (L.l < q.r + 2 && L.t < q.t + 12 && q.t < L.t + 12) { if (!q.sr) q = L; continue; } }
                            labs.push_back(L); }
                        if (RV_DRAW_A && tg.a != 0) { AM a; a.x = x; a.yb = bBot - std::max(hA, hP) - 13; a.side = tg.a; ams.push_back(a); } }
                    e.todLabels = nLab;
                    for (const PL& L : labs) { char t[16]; std::snprintf(t, sizeof t, "%.1fx", std::min(99.9, std::max(0.0, L.x))); setTextColor(L.side >= 0 ? rvh::C_GREEN : rvh::C_RED); RCT r; r.set(rvh::coord(L.l), rvh::coord(L.t), rvh::coord(L.r), rvh::coord(L.t + 12));
                        if (L.x >= 0) { r.drawText(t, false, false); SqBox ob; ob.l = L.l; ob.t = L.t; ob.r = L.r; ob.b = L.t + 12; sqOcc.push_back(ob); }
                        if (L.sr) { setFont(f10b); const int cx = (L.l + L.r) / 2, w2 = (int)getTextWidth("SR", -1); RCT q; q.set(rvh::coord(cx - w2 / 2), rvh::coord(L.t - 12), rvh::coord(cx - w2 / 2 + w2 + 1), rvh::coord(L.t)); q.drawText("SR", false, false); setFont(f10); } }
                    // (0.46.0) A over the candle: above any ratio / SR label within 22 px, else over its taller bar; never above the bar area's top - 24
                    setFont(f10b);
                    for (const AM& a : ams) { int ya = std::min(a.yb, bBot - 13);
                        for (const PL& L : labs) if (std::abs((L.l + L.r) / 2 - a.x) < 22) ya = std::min(ya, L.t - (L.sr ? 24 : 12));
                        ya = std::max(ya, bTop - 13 - 24); const int w2 = (int)getTextWidth("A", -1);
                        setTextColor(a.side > 0 ? rvh::C_GREEN : rvh::C_RED); RCT q; q.set(rvh::coord(a.x - w2 / 2), rvh::coord(ya), rvh::coord(a.x - w2 / 2 + w2 + 1), rvh::coord(ya + 12)); q.drawText("A", false, false); }
                    setFont(f10);
                }
                // (0.48.0) HIT BACK: one bar per closed candle = big buys - big sells (Rec.hbC live, else RevRead\hb-<MKT>-<spb>.txt) vs the mean |net| of
                // the 14 counted candles before (floor = the big size); up from zero, green = big buyers bigger, red = big sellers; a ratio at 1.9x+.
                if (hbH > 0) {
                    const int hTop = bBot + 6, hBot = bAll, hH = hBot - hTop - 13;   // 13 px over the tallest bar for its label
                    off::fillFlat(this, (int)pane.left, bBot + 2, std::max((int)pane.left + 1, limTop), bBot + 3, rvh::C_BAR_FLAT);   // a thin divider between the two parts
                    // (0.49.0) the model's H rule (HitBack.h hitBack): from the candle of the RTH session's running low / high, the defender's big orders
                    // since that low / high printed vs the pushing side's, 8 candles; height = min(ratio / 2, lots / the market's size); a thin line at
                    // the rule; grey under it; green (buyers at the low) / red (sellers at the high) with the ratio when met, "H" on the first such candle
                    const std::string mkH = rvh::marketOf(S.market); const hbk::Par hp = e.tune.ok() ? e.tune : hbk::parFor(mkH); int rthO = 0, rthC = 0; const bool rthOk = hbk::rthFor(mkH, rthO, rthC);
                    // the candles needed: one whole RTH session before the first visible candle (so the running low / high of every drawn candle is the
                    // session's own, wherever the chart is scrolled) up to the last visible closed candle - bounded work per draw
                    const int hbBack = (rthC - rthO) * 60 / std::max(1, (int)S.spb) + 2, hb0 = std::max(hist0, std::max(v0, hist0) - hbBack), hb1 = std::min(lastC, v1);
                    if (hH > 8 && hp.ok() && rthOk && hb1 >= hb0) {
                        std::vector<hbk::Cx> HC((size_t)(hb1 + 1 - hb0));
                        if (e.rthSess.size() > 12000) e.rthSess.clear();
                        for (int i = hb0; i <= hb1; ++i) { hbk::Cx& c = HC[(size_t)(i - hb0)]; const rvs::Poc* p = pocAt(i); if (!p || p->hi <= 0 || p->lo <= 0) continue;
                            const long long k = (long long)times[i]; c.ok = true; c.h = p->hi; c.l = p->lo;
                            {   const std::map<long long, int>::const_iterator si = e.rthSess.find(k);
                                if (si != e.rthSess.end()) c.sess = si->second;
                                else { struct tm t; std::memset(&t, 0, sizeof t); int id = 0;
                                    if (getLocaltime((RTDATE)(k - (long long)S.spb), &t)) { const int mod = t.tm_hour * 60 + t.tm_min; if (mod >= rthO && mod < rthC) id = (t.tm_year + 1900) * 1000 + t.tm_yday + 1; }
                                    e.rthSess[k] = id; c.sess = id; } }
                            const auto ri = S.ser.bars.find(k);
                            if (ri != S.ser.bars.end() && ri->second.ok && ri->second.r.hbOk && !ri->second.r.partial) { const off::Rec& r = ri->second.r;
                                c.v.b = r.hbC[off::ASK]; c.v.s = r.hbC[off::BID]; c.v.lb = r.hbLo[off::ASK]; c.v.ls = r.hbLo[off::BID]; c.v.hb = r.hbHi[off::ASK]; c.v.hs = r.hbHi[off::BID]; c.v.ext = true; c.ord = true; }
                            else { const auto hi2 = e.hb.find(k); if (hi2 != e.hb.end()) { c.v = hi2->second; c.ord = true; } } }
                        const std::vector<hbk::HPair> HB = hbk::hitBack(HC, hp);
                        const int wh = std::max(1, (int)std::lround(bw * 0.36)), yRule = hBot - std::max(1, (int)std::lround((double)hH / hbk::H_FULL)); int lastR = INT_MIN; long long nDrawn = 0, nMark = 0;
                        off::fillFlat(this, (int)pane.left, yRule, std::max((int)pane.left + 1, limTop), yRule + 1, rvh::C_BAR_FLAT);   // the rule: a bar that reaches it is a hit back
                        FONT f10h = f10; f10h.style = BOLD;
                        for (int i = std::max(v0, hb0); i <= hb1; ++i) { const hbk::HPair& q = HB[(size_t)(i - hb0)]; if (!q.lo.on && !q.hi.on) continue;
                            PNT pt; pt.set(i, 0.0f, kBarCenter); const int x = (int)pt.h; const bool both = q.lo.on && q.hi.on;
                            for (int w2 = 0; w2 < 2; ++w2) { const hbk::HBar& b = w2 == 0 ? q.lo : q.hi; if (!b.on || (b.def <= 0 && b.push <= 0)) continue; ++nDrawn;
                                const int h = std::min(hH, std::max(1, (int)std::lround(std::min(b.score, hbk::H_FULL) / hbk::H_FULL * hH)));
                                const COLOR c = b.met ? (w2 == 0 ? rvh::C_GREEN : rvh::C_RED) : rvh::C_BAR_FLAT;
                                const int x0 = both ? (w2 == 0 ? x - wh : x + 1) : x - wh, x1 = both ? (w2 == 0 ? x : x + 1 + wh) : x + wh;
                                off::fillFlat(this, x0, hBot - h, x1, hBot, c);
                                if (!b.met) continue;
                                if (b.mark) { if (e.hMarkAt.size() > 4000) e.hMarkAt.clear(); e.hMarkAt[(long long)times[i]] = w2 == 0 ? 1 : -1; }   // (0.54.0) the H of the sequence letters
                                char t[16]; std::snprintf(t, sizeof t, b.ratio >= 10 ? "%.0fx" : "%.1fx", std::min(99.0, b.ratio)); setFont(f10); const int tw2 = (int)getTextWidth(t, -1), cx = (x0 + x1) / 2, l = cx - tw2 / 2;
                                if (l > lastR + 2) { setTextColor(c); RCT r; r.set(rvh::coord(l), rvh::coord(hBot - h - 13), rvh::coord(l + tw2 + 1), rvh::coord(hBot - h - 1)); r.drawText(t, false, false); lastR = l + tw2; }
                                if (b.mark) { ++nMark; setFont(f10h); const int wm = (int)getTextWidth("H", -1); setTextColor(c); RCT r; r.set(rvh::coord(cx - wm / 2), rvh::coord(hBot - h - 25), rvh::coord(cx - wm / 2 + wm + 1), rvh::coord(hBot - h - 13)); r.drawText("H", false, false); setFont(f10); } } }
                        e.hbDrawn = nDrawn; e.hMarks = nMark;
                    }
                }
                // (0.54.0) THE STOP-RUN SEQUENCE (SeqMarks.h): every closed candle is decided once (a candle whose journal line has not arrived waits
                // one candle; nothing is decided while the chart is scrolled away from the last candle), recorded in RevRead\sqm-<MKT>-<spb>.txt and
                // drawn from the record - bold letters over the candle's bars, the first by priority on top, at most 2, clear of the ratio labels
                if (RV_SEQ_MARKS) { try {
                    const std::string flexQ = rvh::flexDir(), mkQ = rvh::marketOf(S.market);
                    if (!flexQ.empty() && !mkQ.empty() && S.spb > 0 && lastC >= 0) {
                        const std::string qPath = rvh::recDir(flexQ) + "\\sqm-" + mkQ + "-" + std::to_string((long long)S.spb) + ".txt";
                        if (!e.sqLoaded || qPath != e.sqPath) { e.sq = sqm::Store(); e.sqPath = qPath; e.sqLoaded = true; e.sqBad = 0;
                            std::vector<std::string> L; if (rvh::readLines(qPath, L, 2 * 1024 * 1024)) { std::string t; for (const std::string& l : L) { t += l; t += '\n'; } e.sq = sqm::load(t, &e.sqBad); } }
                        const double sqMin = e.tune.ok() ? e.tune.srMin : prd::SR_MIN_REL;
                        const hbk::Par sqP = e.tune.ok() ? e.tune : hbk::parFor(mkQ); const double sqThr = prd::LABEL_X;   // (0.56.0) flat 1.9x
                        struct SeqSrc { std::function<bool(int)> ok; std::function<double(int)> c, l, h, o; std::function<sqm::Run(int, int)> run; std::function<bool(int, int, int, double)> fuel; std::function<double(int, int)> burst, hlx, hmx, runx, bookx; std::function<void(int, int, std::vector<double>&)> levels; std::function<bool(int, int, long long&, long long&, long long&, long long&)> lots; std::function<double()> hRatio; std::function<long long()> hLots; std::function<long long(int)> buy, sell; std::function<double(int)> vper; std::function<double(int, double, int)> vnear; std::function<double(int)> vwap; } SS;
                        SS.ok = [&](int k) { return k >= hist0 && k <= lastC && PC[(size_t)k].ok; };
                        SS.c = [&](int k) { return PC[(size_t)k].c; }; SS.o = [&](int k) { return PC[(size_t)k].o; }; SS.l = [&](int k) { return PC[(size_t)k].l; }; SS.h = [&](int k) { return PC[(size_t)k].h; };
                        SS.run = [&](int k, int dir) { const std::function<bool(double)> fr = [&](double px) { return sqm::fresh(SS, k, dir, px, hist0); }; return sqm::keyRun(runs, PK[(size_t)k], dir, sqMin, &fr); };   // (0.58.3) fresh levels only
                        auto pasOf = [&](int k, int dir, bool raw) -> double { const prd::Cdl& pc = PC[(size_t)k]; if (!pc.book) return 0.0; double pas = 0; int ps = pc.nb - pc.na >= 0 ? 1 : -1;
                            const double nP = hbk::todNormal(e.todB, (long long)times[k], (int)S.spb);
                            double thr = sqThr;
                            if (nP > 0) pas = (double)std::llabs(pc.nb - pc.na) / nP; else { const prd::BarPair bp = prd::bars(PC, k); pas = bp.pas; ps = bp.pSide; thr = prd::LABEL_X; }
                            return ps == dir && (raw || pas >= thr - 1e-9) ? pas : 0.0; };   // (0.56.0) the strength; raw = also under the threshold
                        SS.hlx = [&](int k, int dir) -> double { return pasOf(k, dir, false); };
                        // (0.57.0) the bright bar: the candle's market delta x the normal for that time of day (as drawn), on side dir
                        auto aggOf = [&](int k, int dir, bool raw) -> double { const prd::Cdl& pc = PC[(size_t)k]; if (!pc.ok) return 0.0; double ag = 0; int as = pc.d() >= 0 ? 1 : -1;
                            const double nA = hbk::todNormal(e.todD, (long long)times[k], (int)S.spb);
                            if (nA > 0) ag = (double)std::llabs(pc.d()) / nA; else { const prd::BarPair bp = prd::bars(PC, k); ag = bp.agg; as = bp.aSide; }
                            return as == dir && (raw || ag >= sqThr - 1e-9) ? ag : 0.0; };
                        SS.hmx = [&](int k, int dir) -> double { return aggOf(k, dir, false); };
                        // (0.69.0) SeqMarks 1.9.0 HL: the defender's resting orders net added on candle k (bids for dir +1) x the mean |net| of the 20 candles
                        // before with book data (5+); 0 = no book / no normal
                        SS.bookx = [&](int k, int dir) -> double { if (k < 0 || k >= (int)PC.size() || !PC[(size_t)k].book) return 0.0; double s = 0; int n = 0;
                            for (int j = k - 1; j >= 0 && j >= k - 60 && n < sqm::NORM_N; --j) if (PC[(size_t)j].book) { s += (double)std::llabs(PC[(size_t)j].nb - PC[(size_t)j].na); ++n; }
                            if (n < sqm::NORM_MIN || !(s > 0)) return 0.0;
                            return (double)dir * (double)(PC[(size_t)k].nb - PC[(size_t)k].na) / (s / n); };
                        // (0.58.0) the key price levels a journal run crossed, by candle (end key) - for the stops strip
                        struct SqLvE { int side; double px, x; }; std::map<long long, std::vector<SqLvE> > sqLv; for (const prd::KeyRun& r : runs) if (!sqm::sideName(r.lvl, r.side).empty()) { SqLvE z; z.side = r.side; z.px = r.px; z.x = r.x; sqLv[r.end].push_back(z); }
                        SS.levels = [&](int k, int dir, std::vector<double>& out) { const auto it = sqLv.find(PK[(size_t)k]); if (it == sqLv.end()) return; const int want = dir > 0 ? -1 : 1; for (const auto& z : it->second) if (z.side == want && sqm::fresh(SS, k, dir, z.px, hist0)) out.push_back(z.px); };
                        SS.runx = [&](int k, int dir) -> double { const auto it = sqLv.find(PK[(size_t)k]); if (it == sqLv.end()) return 0.0; const int want = dir > 0 ? -1 : 1; double m = 0; for (const auto& z : it->second) if (z.side == want && z.x > m && sqm::fresh(SS, k, dir, z.px, hist0)) m = z.x; return m; };
                        SS.burst = [&](int k, int dir) { return burst(PK[(size_t)k], dir > 0 ? -1 : 1); };   // the stops' side: sellers under a low, buyers over a high
                        // (0.56.0) the big market lots of candle k for the run's own hit back: the live feed's candle, else the hb record
                        SS.lots = [&](int k, int dir, long long& d, long long& p, long long& de, long long& pe) -> bool { if (k < hist0 || k > lastC) return false; const long long tk = (long long)times[k]; hbk::V v; bool got = false;
                            const auto ri = S.ser.bars.find(tk);
                            if (ri != S.ser.bars.end() && ri->second.ok && ri->second.r.hbOk && !ri->second.r.partial) { const off::Rec& r = ri->second.r;
                                v.b = r.hbC[off::ASK]; v.s = r.hbC[off::BID]; v.lb = r.hbLo[off::ASK]; v.ls = r.hbLo[off::BID]; v.hb = r.hbHi[off::ASK]; v.hs = r.hbHi[off::BID]; v.ext = true; got = true; }
                            else { const auto h2 = e.hb.find(tk); if (h2 != e.hb.end()) { v = h2->second; got = true; } }
                            if (!got || !v.ext) return false;
                            if (dir > 0) { d = v.b; p = v.s; de = v.lb; pe = v.ls; } else { d = v.s; p = v.b; de = v.hs; pe = v.hb; }
                            return true; };
                        SS.buy = [&](int k) -> long long { return PC[(size_t)k].ok ? (long long)PC[(size_t)k].buy : 0LL; }; SS.sell = [&](int k) -> long long { return PC[(size_t)k].ok ? (long long)PC[(size_t)k].sell : 0LL; };   // (0.61.0) A / E legs
                        SS.vper = [&](int k) -> double { const auto it = e.vrows.find((long long)times[k]); if (it == e.vrows.end() || it->second.empty()) return 0.0; long long t = 0; for (const rvs::VRow& v : it->second) t += v.vol; return (double)t / (double)it->second.size(); };   // the candle's average volume per price
                        SS.vnear = [&](int k, double px, int w) -> double { const auto it = e.vrows.find((long long)times[k]); if (it == e.vrows.end() || it->second.empty() || !(S.tick > 0)) return -1.0; const long long pT = (long long)std::llround(px / S.tick); long long t = 0;
                            for (const rvs::VRow& v : it->second) { if (std::llabs(v.tick - pT) <= w) t += v.vol; } return (double)t; };   // the volume within w ticks of px (-1 = no rows: never thin)
                        // (0.64.0, Rassul 2026-12-01 21:35-21:37 CT "require the reclaim to be above the vwap for exhaustion") the session VWAP of a candle,
                        // lsSessionVWAP's arithmetic (SessionVWAPLogic.h: RTH VWAP in the day session, frozen after the close, the overnight VWAP overnight),
                        // computed once per pass on first use, from 500 candles before the first decided one; 0 = unknown (the E is kept)
                        std::vector<double> sqVw; bool sqVwDone = false; int sqVwA = 0;
                        SS.vwap = [&](int k) -> double {
                            if (!sqVwDone) { sqVwDone = true; int om = -1, cm = -1;
                                if (svl::rthOf(mkQ.c_str(), om, cm) && S.spb > 0) { RTARRAYI vo(barVolume); RTARRAY vh(barHigh), vl(barLow), vc(barClose); sqVwA = std::max(0, hist0 - 500); std::vector<svl::Bar> VB;
                                    if (vo.count > lastC && vh.count > lastC && vl.count > lastC && vc.count > lastC) for (int j = sqVwA; j <= lastC; ++j) { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime((RTDATE)times[j], &t)) { VB.clear(); break; }
                                        svl::Bar b; b.days = svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); b.endSec = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; b.h = (float)vh[j]; b.l = (float)vl[j]; b.c = (float)vc[j]; b.v = (double)vo[j]; VB.push_back(b); }
                                    if (!VB.empty()) { std::vector<float> vo2; svl::run(VB, (int)S.spb, om, cm, vo2); sqVw.assign(VB.size(), 0.0);
                                        for (size_t q = 0; q < VB.size(); ++q) { const svl::Cls cq = svl::classify(VB[q].days, VB[q].endSec, (int)S.spb, om, cm); const float vv = cq.kind == svl::ON ? vo2[q * 11 + 5] : (cq.kind == svl::RTH || cq.kind == svl::POST) ? vo2[q * 11] : 0.0f; sqVw[q] = vv > 0 ? (double)vv : 0.0; } } } }
                            const int q = k - sqVwA; return q >= 0 && q < (int)sqVw.size() ? sqVw[(size_t)q] : 0.0; };
                        SS.hRatio = [&]() { return sqP.ok() ? sqP.hRatio : 0.0; }; SS.hLots = [&]() { return sqP.ok() ? sqP.hLots : 0LL; };
                        long long sqFuel[2] = { 0, 0 };   // the lots of the last big-fuel verdict, by direction (0 = bullish)
                        SS.fuel = [&](int k0, int k, int dir, double lpx) { const int sd = dir > 0 ? -1 : 1; const long long lvT = (long long)std::llround(lpx / S.tick);   // (0.60.1) the level is passed in: key-level and local runs alike
                            long long tl = 0; double tpx = 0;
                            for (int j = k0; j <= k; ++j) { const auto it = e.vrows.find((long long)times[j]); if (it == e.vrows.end()) continue;
                                for (const rvs::VRow& v : it->second) { if (sd < 0 ? v.tick >= lvT : v.tick <= lvT) continue; const long long side = sd < 0 ? (v.vol - v.dlt) / 2 : (v.vol + v.dlt) / 2; if (side <= 0) continue; tl += side; tpx += (double)side * (double)v.tick * S.tick; } }
                            double sN = 0; int nN = 0; for (int j = k0 - 1; j >= hist0 && j >= k0 - 40 && nN < prd::NORM_N; --j) if (PC[(size_t)j].ok) { sN += (double)(dir > 0 ? PC[(size_t)j].sell : PC[(size_t)j].buy); ++nN; }
                            const bool big = nN >= 5 && sqm::bigFuel(tl, tpx, sN / nN, PC[(size_t)k].c, dir); if (big) sqFuel[dir > 0 ? 0 : 1] = tl;
                            return big; };
                        bool chg = false; const int first = hist0 + 15;
                        if (!jb.empty() && lastC >= first && v1 >= lastC && (long long)times[lastC] > e.sq.water) {
                            int from = lastC; while (from - 1 >= first && from > lastC - 40 && (long long)times[from - 1] > e.sq.water) --from;
                            for (int i = from; i <= lastC; ++i) { const long long k = (long long)times[i]; if (k <= e.sq.water) continue;
                                if (i == lastC && jb.find(PK[(size_t)i]) == jb.end()) break;   // its journal line is not in yet: decided with the next candle
                                std::vector<sqm::Emit> em = sqm::decideAt(SS, i, hist0); std::vector<sqm::Mark> mk;   // (0.55.0) + the local letters; a local sr goes back on its burst candle
                                for (sqm::Emit& q : em) { sqm::Mark& m = q.m;
                                    if (m.code == sqm::F) m.v = sqFuel[m.dir > 0 ? 0 : 1]; else if (m.code == sqm::SR && !m.loc && S.tick > 0) { const sqm::Run rr = SS.run(i, m.dir); if (rr.ok) m.v = (long long)std::llround(rr.px / S.tick); } else if (m.code == sqm::SR && m.loc && S.tick > 0 && q.px > 0) m.v = (long long)std::llround(q.px / S.tick);   /* (0.70.0) a local run's level */
                                    if (q.bar == i) mk.push_back(m); else if (q.bar >= hist0 && q.bar < i && sqm::addLate(e.sq, (long long)times[q.bar], m)) chg = true; }
                                if (sqm::decide(e.sq, k, mk)) { chg = true; ++e.sqDecided; } } }
                        if (chg) { const std::string tmp = qPath + ".tmp"; bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << sqm::dump(e.sq); f.flush(); ok = f.good(); } }
#if defined(_WIN32)
                            if (ok && !::MoveFileExA(tmp.c_str(), qPath.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); ok = false; }
#else
                            if (ok && std::rename(tmp.c_str(), qPath.c_str()) != 0) { std::remove(tmp.c_str()); ok = false; }
#endif
                            if (!ok) ++e.sqFails; }
                        // (0.65.0, Rassul 2026-12-02 05:22-05:29 CT "show the signals live and repaint them as needed") the FORMING candle is judged
                        // as if it closed now (its o / h / l / c from the chart, buy / sell from its volume at price; no stops burst, key-level run,
                        // book or hit back yet): its letters (and a letter it decides back on an earlier candle - an sr on its burst candle) are drawn
                        // live in the strip and written to RevRead\sqmlive-<MKT>-<spb>.txt for the price chart's A / E. Never recorded: the next
                        // pass judges the candle again (repaints); when it closes the normal decision above takes over.
                        std::map<int, std::vector<sqm::Mark> > sqLive; const int F = lastC + 1;
                        if (SQ_LIVE && F == (int)count - 1 && v1 >= lastC && lastC >= hist0 + 15) {
                            RTARRAY fo(barOpen), fh(barHigh), fl(barLow), fc(barClose); RTARRAYP fvap(barVolumeProfile); std::vector<rvs::VRow> frows; double fpv = 0;
                            prd::Cdl fd; long long fB = 0, fS = 0;
                            if (fo.count > F && fh.count > F && fl.count > F && fc.count > F && std::isfinite(fh[F]) && std::isfinite(fl[F]) && std::isfinite(fc[F]) && fh[F] >= fl[F] && fh[F] > 0) {
                                fd.ok = true; fd.o = std::isfinite(fo[F]) && fo[F] > 0 ? fo[F] : fc[F]; fd.h = fh[F]; fd.l = fl[F]; fd.c = fc[F];
                                if (rvh::vapRows(fvap, F, S.tick, frows, fpv) > 0) for (const rvs::VRow& r : frows) { fB += (r.vol + r.dlt) / 2; fS += (r.vol - r.dlt) / 2; }
                                fd.buy = fB; fd.sell = fS; }
                            if (fd.ok) { SeqSrc SL = SS;
                                SL.ok = [&](int k) { return k == F ? true : SS.ok(k); };
                                SL.c = [&](int k) { return k == F ? fd.c : SS.c(k); }; SL.o = [&](int k) { return k == F ? fd.o : SS.o(k); };
                                SL.l = [&](int k) { return k == F ? fd.l : SS.l(k); }; SL.h = [&](int k) { return k == F ? fd.h : SS.h(k); };
                                SL.buy = [&](int k) -> long long { return k == F ? fB : SS.buy(k); }; SL.sell = [&](int k) -> long long { return k == F ? fS : SS.sell(k); };
                                SL.run = [&](int k, int dir) { return k == F ? sqm::Run() : SS.run(k, dir); };
                                SL.burst = [&](int k, int dir) { return k == F ? -1.0 : SS.burst(k, dir); };
                                SL.hlx = [&](int k, int dir) { return k == F ? 0.0 : SS.hlx(k, dir); }; SL.bookx = [&](int k, int dir) { return k == F ? 0.0 : SS.bookx(k, dir); }; SL.hmx = [&](int k, int dir) { return k == F ? 0.0 : SS.hmx(k, dir); };
                                SL.runx = [&](int k, int dir) { return k == F ? 0.0 : SS.runx(k, dir); };
                                SL.levels = [&](int k, int dir, std::vector<double>& out) { if (k != F) SS.levels(k, dir, out); };
                                SL.lots = [&](int k, int dir, long long& d, long long& p2, long long& de, long long& pe) { return k == F ? false : SS.lots(k, dir, d, p2, de, pe); };
                                SL.fuel = [&](int k0, int k, int dir, double lpx) { return k == F ? false : SS.fuel(k0, k, dir, lpx); };
                                SL.vper = [&](int k) { return k == F ? 0.0 : SS.vper(k); }; SL.vnear = [&](int k, double px, int w) { return k == F ? -1.0 : SS.vnear(k, px, w); };
                                SL.vwap = [&](int k) { return SS.vwap(k == F ? lastC : k); };   // the forming candle against the last known session VWAP
                                for (const sqm::Emit& q : sqm::decideAt(SL, F, hist0)) { if (q.bar < hist0 || q.bar > F) continue;
                                    if (q.bar < F) { const auto it = e.sq.m.find((long long)times[q.bar]); bool had = false; if (it != e.sq.m.end()) for (const sqm::Mark& m : it->second) if (m == q.m) had = true; if (had) continue; }
                                    sqLive[q.bar].push_back(q.m); } } }
                        {   // the live A / E for the price chart (lsRevReadMarks): written only when it changed
                            std::string lt = "SQM|1\n"; for (const auto& kv : sqLive) for (const sqm::Mark& m : kv.second) if (m.code == sqm::A || m.code == sqm::E) lt += std::to_string((long long)times[kv.first]) + "|" + sqm::label(m) + "|" + std::to_string(m.dir) + "\n";
                            if (lt != e.sqLiveTxt) { const std::string lp = rvh::recDir(flexQ) + "\\sqmlive-" + mkQ + "-" + std::to_string((long long)S.spb) + ".txt", tmp = lp + ".tmp"; bool ok = false;
                                { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << lt; f.flush(); ok = f.good(); } }
#if defined(_WIN32)
                                if (ok && !::MoveFileExA(tmp.c_str(), lp.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); ok = false; }
#else
                                if (ok && std::rename(tmp.c_str(), lp.c_str()) != 0) { std::remove(tmp.c_str()); ok = false; }
#endif
                                if (ok) e.sqLiveTxt = lt; else ++e.sqFails; } }
                        // (0.56.0) the hit back of the run the read's candle belongs to: its strength for the line and the read
                        if (cbBar >= first && cbBar <= lastC && SS.ok(cbBar)) { const sqm::Live lv = sqm::liveRun(SS, cbBar, hist0);
                            if (lv.ok) { long long hd = 0, hpu = 0; const double hx = sqm::hitX(SS, lv.a, cbBar, lv.dir, nullptr, &hd, &hpu);
                                double px = 0, mx = 0; for (int j = lv.a; j <= cbBar; ++j) if (SS.ok(j)) { px = std::max(px, pasOf(j, lv.dir, true)); mx = std::max(mx, aggOf(j, lv.dir, true)); }
                                const bool bull = lv.dir > 0; char t[200];
                                const double mxB = aggOf(cbBar, lv.dir, true), pxB = pasOf(cbBar, lv.dir, true);   // (0.60.2, Rassul 2026-11-30 20:18 CT "the hitback line doesnt change when i hover over different bars") the LINE = the read candle's own bars; the read box keeps the run's strongest
                                std::snprintf(t, sizeof t, "market %.1fx (%.1fx)   limit %.1fx (%.1fx)", std::min(mxB, 99.0), sqThr, std::min(pxB, 99.0), sqThr); sqHit.line = t; const int lineCol = mxB >= sqThr - 1e-9 || pxB >= sqThr - 1e-9 ? lv.dir : 0;
                                if (hx < 0) std::snprintf(t, sizeof t, "market %.1fx (%.1fx), limit %.1fx (%.1fx)", std::min(mx, 99.0), sqThr, std::min(px, 99.0), sqThr);
                                else if (hd <= 0) std::snprintf(t, sizeof t, "market %.1fx (%.1fx), limit %.1fx (%.1fx); no big %s orders since the %s", std::min(mx, 99.0), sqThr, std::min(px, 99.0), sqThr, bull ? "buy" : "sell", bull ? "low" : "high");
                                else std::snprintf(t, sizeof t, "market %.1fx (%.1fx), limit %.1fx (%.1fx); big orders since the %s: %lld lots %s, %lld %s", std::min(mx, 99.0), sqThr, std::min(px, 99.0), sqThr, bull ? "low" : "high", hd, bull ? "bought" : "sold", hpu, bull ? "sold" : "bought");
                                sqHit.read = t; sqHit.col = mx >= sqThr - 1e-9 || px >= sqThr - 1e-9 ? lv.dir : 0; sqHit.lcol = lineCol;
                                sqHit.ok = true; sqHit.dir = lv.dir; sqHit.rec = lv.rec; sqHit.loc = lv.loc; } }
                        // (0.63.0) THE SIGNALS STRIP under the bars: every candle's letters from the record, in its column - row 1 the first by priority,
                        // row 2 the next (a third, the SR + R + H case, joins row 2); a letter that would touch its row's previous one waits for room
                        // (counted in the status line); nothing is drawn over the bars any more
                        long long nq = 0, nHid = 0;
                        if (sqStripH > 0) {
                            const int sy0 = (int)pane.bottom - sqStripH + 2; off::fillFlat(this, (int)pane.left, sy0 - 3, std::max((int)pane.left + 1, limTop), sy0 - 2, rvh::C_BAR_FLAT);
                            off::fillFlat(this, (int)pane.left, sy0 - 2, std::max((int)pane.left + 1, limTop), (int)pane.bottom, (COLOR)0x00374151);   // (0.73.0) the Signals strip's gray band
                            setFont(f10b); const int wl = (int)getTextWidth("Signals", -1); put("Signals", (int)pane.left + 6, sy0, rvh::C_WHITE, limTop + 1);
                            int lastR[2] = { (int)pane.left + 6 + wl + 6, (int)pane.left + 6 + wl + 6 };
                            auto sqGet = [&](int q) -> const std::vector<sqm::Mark>* { if (q < 0 || q >= (int)count) return nullptr; const auto it = e.sq.m.find((long long)times[q]); return it == e.sq.m.end() ? nullptr : &it->second; };   // (0.69.0) runState
                            for (int i = std::max(v0, hist0); i <= v1 && i <= lastC + 1; ++i) { const auto it = e.sq.m.find((long long)times[i]); const auto il = sqLive.find(i);   // (0.65.0) + the live letters
                                if (it == e.sq.m.end() && il == sqLive.end()) continue;
                                std::vector<sqm::Mark> all; if (it != e.sq.m.end()) all = it->second; if (il != sqLive.end()) all.insert(all.end(), il->second.begin(), il->second.end());
                                const std::vector<sqm::Mark> dv = sqm::drawn(all); if (dv.empty()) continue;
                                PNT pt; pt.set(i, 0.0f, kBarCenter); const int x = (int)pt.h;
                                for (int row = 0; row < 2 && row < (int)dv.size(); ++row) {
                                    std::string tl = sqm::label(dv[(size_t)row]); int dir = dv[(size_t)row].dir;
                                    if (row == 1) for (size_t q = 2; q < dv.size(); ++q) tl += " " + sqm::label(dv[q]);
                                    const int w2 = (int)getTextWidth(tl.c_str(), -1) + 1, l = x - w2 / 2;
                                    if (l <= lastR[row] + 1 || l + w2 > limTop) { ++nHid; continue; }
                                    { COLOR col = dir > 0 ? rvh::C_GREEN : rvh::C_RED;   // (0.69.0) U = a warning (gold); a run with no A / HL yet = grey
                                      if (sqm::focus()) { if (dv[(size_t)row].code == sqm::U) col = rvh::C_LEVEL; else if (sqm::runState(sqGet, i, dir, hist0) == 0) col = rvh::C_DIM; }
                                      setTextColor(col); } RCT r; r.set(rvh::coord(l), rvh::coord(sy0 + row * 13), rvh::coord(l + w2), rvh::coord(sy0 + row * 13 + 12)); r.drawText(tl.c_str(), false, false);
                                    lastR[row] = l + w2; ++nq; } }
                            setFont(f10); }
                        e.sqDrawn = nq; e.sqHidden = nHid;
                    } } catch (...) {} }
                tbBox = tbx::Box();   // (0.47.0) no read candle = no box
                if (RV_SPIKE && cbBar >= 1 && cbBar <= lastC) {   // (0.70.0) the read = the newest run at or before the read's candle (40 candles): Stop run / Absorbed / Hit back + the info box
                    auto colOf = [](int c) -> COLOR { return c > 0 ? rvh::C_GREEN : c < 0 ? rvh::C_RED : rvh::C_GRAY; };
                    srr::Run R; int recl = -1; bool hasA = false;
                    for (int q = cbBar; q >= hist0 && q >= cbBar - 40 && R.k < 0; --q) { const auto it = e.sq.m.find((long long)times[q]); if (it == e.sq.m.end()) continue;
                        for (const sqm::Mark& m : it->second) if (m.code == sqm::SR && m.dir != 0) { R.k = q; R.dir = m.dir; R.loc = m.loc; R.px = m.v > 0 ? (double)m.v * S.tick : 0.0;
                            if (!m.loc) R.lvl = sqm::keyRun(runs, PK[(size_t)q], m.dir, 0.0).lvl;
                            R.spike = burst(PK[(size_t)q], m.dir > 0 ? -1 : 1); break; } }
                    if (R.k >= 0) for (int q = R.k; q <= cbBar && q <= R.k + sqm::WINDOW; ++q) { const auto it = e.sq.m.find((long long)times[q]); if (it == e.sq.m.end()) continue;
                        for (const sqm::Mark& m : it->second) { if (m.dir != R.dir) continue; if (m.code == sqm::R && recl < 0) recl = q; if (m.code == sqm::A && q <= R.k + sqm::HL_N) hasA = true; } }
                    const srr::Read rd = R.k >= 0 ? srr::read(SC, R, recl, cbBar, S.tick, clockOf, hasA, e.srp) : srr::Read();
                    int yy = rowY0; std::string pr2;
                    for (int n2 = 0; n2 < 3; ++n2) { const std::string lab = rd.ok ? rd.lab[n2] + ": " : (n2 == 0 ? std::string("Stop run: ") : std::string()); const std::string txt = rd.ok ? rd.line[n2] : (n2 == 0 ? std::string("none in the last 40 candles") : std::string());
                        if (lab.empty()) break;
                        setFont(f10b); const int wl = (int)getTextWidth(lab.c_str(), -1); put(lab, (int)pane.left + 6, yy, rvh::C_WHITE, limTop + 1);
                        setFont(f10); put(txt, (int)pane.left + 6 + wl, yy, rd.ok ? colOf(rd.col[n2]) : rvh::C_GRAY, limTop + 1); pr2 += (pr2.empty() ? "" : " | ") + lab + txt;
                        if (n2 == 1 && rd.ok) {   // (0.71.1, Rassul 2026-12-03 17:32 CT "put absorbed and hitback on one line") the Hit back follows the Absorbed text on its line
                            const int x2 = (int)pane.left + 6 + wl + (int)getTextWidth(txt.c_str(), -1) + 14; const std::string l3 = rd.lab[2] + ": ";
                            setFont(f10b); const int w3 = (int)getTextWidth(l3.c_str(), -1); put(l3, x2, yy, rvh::C_WHITE, limTop + 1);
                            setFont(f10); std::string h3 = rd.line[2];   // (0.72.2) cut to the room left (put() draws nothing that does not fit)
                            while (h3.size() > 4 && x2 + w3 + (int)getTextWidth((h3 + "...").c_str(), -1) > limTop + 1) h3.pop_back();
                            if (h3.size() < rd.line[2].size()) h3 += "...";
                            put(h3, x2 + w3, yy, colOf(rd.col[2]), limTop + 1); pr2 += " | " + l3 + rd.line[2]; yy += rowH2; break; }
                        yy += rowH2; }
                    e.pressRead = pr2; e.rowsEnd = yy;   // (0.74.0)
                    if (rd.ok) { tbBox.ok = true; tbBox.dir = rd.hc; tbBox.head = rd.head; tbBox.lines.clear();
                        for (const srr::Row& r : rd.rows) { tbx::Line L; L.lab = r.lab; L.text = r.text; L.col = r.col; tbBox.lines.push_back(L); } }
                }
                else if (cbBar >= 1 && cbBar <= lastC) {
                    const prd::Metrics pm = prd::metrics(PC, cbBar); const prd::Read pr = prd::read(pm); prRows.clear();   // (0.47.0) the gold rows are gone (Rassul 23:25 "dont need them")
                    auto colOf = [](int c) -> COLOR { return c > 0 ? rvh::C_GREEN : c < 0 ? rvh::C_RED : rvh::C_GRAY; };
                    const prd::Ctx cx = prd::context(PC, PK, cbBar, runs, e.ltab, clockOf, pr.ok ? (pr.ec != 0 ? pr.ec : pr.cc) : 0, S.tick);   // opposite-side runs only (0.45.3)
                    int yy = rowY0;
                    if (pr.ok) { const std::string a = "Cause: ", b = "  =>  Effect: ";
                        setFont(f10b); const int wa = (int)getTextWidth(a.c_str(), -1), wbx = (int)getTextWidth(b.c_str(), -1), we = (int)getTextWidth(pr.effect.c_str(), -1); setFont(f10); const int wc = (int)getTextWidth(pr.cause.c_str(), -1);
                        int xx = (int)pane.left + 6;
                        if (xx + wa + wc + wbx + we <= limTop) { setFont(f10b); put(a, xx, yy, rvh::C_WHITE, limTop + 1); xx += wa; setFont(f10); put(pr.cause, xx, yy, colOf(pr.cc), limTop + 1); xx += wc;
                            setFont(f10b); put(b, xx, yy, rvh::C_WHITE, limTop + 1); xx += wbx; put(pr.effect, xx, yy, colOf(pr.ec), limTop + 1); }
                        else { setFont(f10b); const int w0 = (int)getTextWidth("Effect: ", -1); if (xx + w0 + we <= limTop) { put("Effect: ", xx, yy, rvh::C_WHITE, limTop + 1); put(pr.effect, xx + w0, yy, colOf(pr.ec), limTop + 1); } } }
                    yy += rowH2;   // (0.45.0, Rassul 19:38 CT "put the context line below the cause effect line")
                    if (cx.ok) { setFont(f10b); const int w1 = (int)getTextWidth("Stop Run: ", -1); setFont(f10); const int w2 = (int)getTextWidth(cx.text.c_str(), -1);
                        if ((int)pane.left + 6 + w1 + w2 <= limTop) { setFont(f10b); put("Stop Run: ", (int)pane.left + 6, yy, rvh::C_WHITE, limTop + 1); setFont(f10); put(cx.text, (int)pane.left + 6 + w1, yy, colOf(cx.col), limTop + 1); }
                        }
                    if (sqHit.ok) {   // (0.56.0) on the Stop Run row, after its text: "Hit back: 0.5x (1.0x)   Bids: 1.6x (1.9x)" in the defender's colour when met
                        int x0 = (int)pane.left + 6; if (cx.ok) { setFont(f10b); const int w1 = (int)getTextWidth("Stop Run: ", -1); setFont(f10); x0 += w1 + (int)getTextWidth(cx.text.c_str(), -1) + 18; }
                        setFont(f10b); const int wl = (int)getTextWidth("Hit back: ", -1); setFont(f10); const int wt = (int)getTextWidth(sqHit.line.c_str(), -1);
                        if (x0 + wl + wt <= limTop) { setFont(f10b); put("Hit back: ", x0, yy, rvh::C_WHITE, limTop + 1); setFont(f10); put(sqHit.line, x0 + wl, yy, colOf(sqHit.lcol), limTop + 1); } }
                    e.pressRead = "Cause: " + pr.cause + " => Effect: " + pr.effect + (cx.ok ? " | Stop Run: " + cx.text : std::string()) + (sqHit.ok ? " | Hit back: " + sqHit.line : std::string());
                    // (0.47.0) the info box of the read's candle (TurnBox.h): the big-lot size in force = the newest record's S20 aggressor tier
                    try {
                        for (int q = lastC; q >= 0 && q >= lastC - 5; --q) { const auto ri = S.ser.bars.find((long long)times[q]); if (ri != S.ser.bars.end() && ri->second.ok && ri->second.r.thrAggr > 0) { e.bigThr = ri->second.r.thrAggr; break; } }
                        std::vector<long long> RTK(PK.size(), 0); for (int q = hist0; q <= lastC && q < (int)RTK.size(); ++q) RTK[(size_t)q] = (long long)times[q];
                        const int dirB = pr.ok ? (pr.ec != 0 ? pr.ec : pr.cc) : 0; int pvB = -1; if (dirB != 0) prd::srBasic(PC, PK, cbBar, runs, e.ltab, clockOf, S.tick, dirB, &pvB);
                        auto beyond = [&](long long rtk, long long lvT, int sd, long long& lotsB, double& pxl) -> bool { const auto it = e.vrows.find(rtk); if (it == e.vrows.end()) return false;
                            for (const rvs::VRow& v : it->second) { if (sd < 0 ? v.tick >= lvT : v.tick <= lvT) continue; const long long side = sd < 0 ? (v.vol - v.dlt) / 2 : (v.vol + v.dlt) / 2; if (side <= 0) continue; lotsB += side; pxl += (double)side * (double)v.tick * S.tick; }
                            return true; };
                        auto aggrBig = [&](long long rtk, int side) -> long long { const auto ri = S.ser.bars.find(rtk); if (ri == S.ser.bars.end() || !ri->second.ok) return 0; return ri->second.r.aggrMax[side < 0 ? off::BID : off::ASK]; };
                        tbBox = tbx::box(PC, PK, RTK, cbBar, cx, pvB, S.tick, burst, beyond, aggrBig, &e.big, e.bigThr, clockOf);
                    } catch (...) { tbBox = tbx::Box(); }
                    if (sqHit.ok) {   // (0.56.0) the read: a "Hit back" line under Stops / Trapped; a run the box does not know gets a box of its own
                        const bool bull = sqHit.dir > 0;
                        if (!tbBox.ok) { tbBox.ok = true; tbBox.dir = sqHit.dir; tbBox.head = clockOf(cbBar) + std::string(bull ? " - Sell stops run" : " - Buy stops run") + (sqHit.loc ? " (swing)" : "") + (sqHit.rec ? ", reclaimed" : ""); }
                        if (tbBox.dir == sqHit.dir) { tbx::Line L; L.lab = "Hit back"; L.text = sqHit.read; L.col = sqHit.col != 0 ? 1 : 0; tbBox.lines.insert(tbBox.lines.begin() + (long)std::min<size_t>(2, tbBox.lines.size()), L); } }
                }
            }
            else if (dH > 8 && mx > 0 && !D.empty()) { setFont(fb); int lastR = -100000; double lastX = 0;
                const std::string ttl = "Delta change"; const int tlR = (int)pane.left + 6 + (int)getTextWidth(ttl.c_str(), -1) + 4, tlB = dTop + 14;   // the title's box: no ratio label over it
                for (const DB& d : D) { const double m2 = (double)mxS[d.sess]; const int h1 = std::min(dH, (int)((double)std::llabs(d.dl) * dH / m2)), h2 = std::min(dH, (int)((double)std::llabs(d.chg) * dH / m2));
                    (void)h1;   // (0.21.5, Rassul 13:15 CT) the delta bar itself is not drawn - only its change from the candle before, green / red by sign
                    if (d.hasChg && h2 > 0) off::fillFlat(this, d.x - w / 2, dBot - h2, d.x - w / 2 + w, dBot, d.chg >= 0 ? rvh::C_GREEN : rvh::C_RED);
                    if (d.lab > 0) { char t[16]; std::snprintf(t, sizeof t, "%.1fx", d.lab); const int tw2 = (int)getTextWidth(t, -1), cx = d.x, l = cx - tw2 / 2;
                        if (l < lastR + 2 && d.lab <= lastX) continue;   // two labels side by side: the bigger one stays (the later one is skipped when smaller)
                        if (l < tlR && dBot - h2 - 13 < tlB) continue;     // (0.15.2) never over the "Delta + change" title
                        setTextColor(d.chg >= 0 ? rvh::C_GREEN : rvh::C_RED); RCT r; r.set(rvh::coord(l), rvh::coord(dBot - h2 - 13), rvh::coord(l + tw2 + 1), rvh::coord(dBot - h2 - 1)); r.drawText(t, false, false); lastR = l + tw2; lastX = d.lab; } }
                setFont(fb); put(ttl, (int)pane.left + 6, dTop, rvh::C_GRAY, (int)pane.right - 6); }
            if (RV_DRAW_BOOKFLOW) {   // (0.29.0) hidden: not drawn   // (0.21.5, Rassul 2026-11-20 13:15 CT "lets go with this") BOOK FLOW, the top half - "are they defending?": per candle the bids' net (green, left)
                // and the offers' net (red, right), up from zero; solid = more added than pulled, hollow = more pulled; a label at BF_LABEL_X+ the side's normal.
                // No legend row (13:16 CT "dont keep the extra line at the top ... i dont want it taking up too much space")
                const int tY = wyTop + WY_ROW + 1, bBot = bfBottom - 1, bTop = tY + 14, bH = bBot - bTop;
                setFont(fb); const std::string bt = "Book Flow"; const int btR = (int)pane.left + 6 + (int)getTextWidth(bt.c_str(), -1) + 4;
                if (bH > 6 && !BF.empty()) {
                    std::vector<long long> mg; for (const BFc& f : BF) { mg.push_back(std::llabs(f.net[0])); mg.push_back(std::llabs(f.net[1])); } std::sort(mg.begin(), mg.end());
                    const long long mxB = std::max(1LL, mg[std::min(mg.size() - 1, (size_t)(0.95 * (double)mg.size()))] * 115 / 100);   // the 95th percentile: one huge bar does not flatten the rest (taller = clipped)
                    const int wb = std::max(1, (int)std::lround(bw * 0.36));
                    struct BL { int l, t, r, side; double x; char tx[16]; }; std::vector<BL> labs;
                    for (const BFc& f : BF) for (int s2 = 0; s2 < 2; ++s2) { const long long n = f.net[s2]; if (n == 0) continue;
                        const int h = std::min(bH, std::max(1, (int)std::llround((double)std::llabs(n) * (double)bH / (double)mxB)));
                        const int l = s2 == 0 ? f.x - wb : f.x + 1, r = l + wb, t = bBot - h; const COLOR col = s2 == 0 ? rvh::C_GREEN : rvh::C_RED;
                        if (n > 0) off::fillFlat(this, l, t, r, bBot, col);
                        else { off::fillFlat(this, l, t, l + 1, bBot, col); off::fillFlat(this, r - 1, t, r, bBot, col); off::fillFlat(this, l, t, r, t + 1, col); off::fillFlat(this, l, bBot - 1, r, bBot, col); }
                        if (f.x2[s2] >= BF_LABEL_X) { BL L; L.side = s2; L.x = f.x2[s2]; std::snprintf(L.tx, sizeof L.tx, "%.1fx", f.x2[s2]);
                            const int tw = (int)getTextWidth(L.tx, -1); L.l = (l + r) / 2 - tw / 2; L.r = L.l + tw + 1; L.t = std::max(tY, t - 13);
                            if (L.l < btR && L.t < tY + 13) continue;   // never over the title
                            if (!labs.empty()) { BL& p = labs.back(); if (L.l < p.r + 2 && L.t < p.t + 12 && p.t < L.t + 12) { if (L.x > p.x) p = L; continue; } }   // overlapping: the bigger stays
                            labs.push_back(L); } }
                    for (const BL& L : labs) { setTextColor(L.side == 0 ? rvh::C_GREEN : rvh::C_RED); RCT rr; rr.set(rvh::coord(L.l), rvh::coord(L.t), rvh::coord(L.r), rvh::coord(L.t + 12)); rr.drawText(L.tx, false, false); } }
                setFont(fb); put(bt, (int)pane.left + 6, tY, rvh::C_GRAY, (int)pane.right - 6); }
            if (split && RV_DRAW_BOOKFLOW) {   // (0.29.0) no halves while Book Flow is hidden   // a thin line between the halves, under the candles only (the read right of the last candle runs over both halves)
                int xEnd = (int)pane.right; if (v1 >= (int)count - 1) { PNT q; q.set((int)count - 1, 0.0f, kBarCenter); xEnd = (int)q.h + (int)bw; }
                setPen(rvh::C_DIM, 1, P_SOLID); PNT a; a.set(0, 0.0f); a.h = rvh::coord((int)pane.left); a.v = rvh::coord(bfBottom + 2); a.setDrawPosition(); PNT b2; b2.set(0, 0.0f); b2.h = rvh::coord(xEnd); b2.v = rvh::coord(bfBottom + 2); b2.drawLineTo(); }
            // the aggressive side of the one read
            if (cbBar >= 1) { const rvs::Poc* p = pocAt(cbBar); const rvs::Poc* q = pocAt(cbBar - 1);
                if (p && q) { cb.deltaOk = true; cb.dl = p->cdlt; cb.dlPrev = q->cdlt; std::vector<long long> hd, hc;
                    for (int k = cbBar - 1; k >= 1 && (int)hd.size() < 20 && cbBar - k <= 40; --k) { const rvs::Poc* a = pocAt(k); const rvs::Poc* b2 = pocAt(k - 1); if (!a) continue; hd.push_back(a->cdlt); if (b2) hc.push_back(a->cdlt - b2->cdlt); }
                    const double md = cbr::medAbs(hd), mc = cbr::medAbs(hc); cb.dlX = hd.size() >= 10 && md > 0 ? (double)std::llabs(cb.dl) / md : 0; cb.chgX = hc.size() >= 10 && mc > 0 ? (double)std::llabs(cb.dl - cb.dlPrev) / mc : 0; } }
            // (0.15.0 / CombRead 1.1.0, the case review 15:50-16:03 CT) the pivot reads: the read candle and the 40 before it - prices in ticks, each candle's
            // heaviest buying / selling row from its volume at price; the time each candle is called by in the sentences
            if (cbBar >= 41) { cb.tick = S.tick; { int d = 0; double t = S.tick; while (d < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10.0; ++d; } cb.dec = d; }
                long long prevC = 0;
                for (int k2 = cbBar - 40; k2 <= cbBar; ++k2) { const rvs::Poc* p = pocAt(k2); cbr::In::PC q;
                    if (p) { q.ok = true; q.h = p->hi; q.l = p->lo; q.c = p->close; q.o = p->open > 0 ? p->open : (prevC > 0 ? prevC : p->close); q.dl = p->cdlt; q.bN = p->bNode; q.bD = p->bNodeD; q.sN = p->sNode; q.sD = p->sNodeD; prevC = p->close;
                        struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[k2], &t)) q.when = off::clock12(t.tm_hour, t.tm_min); }
                    cb.pc.push_back(q); } }
        }
        // (0.7.0) the six checks: the read shown = the decided Rev under the mouse, else the live pullback, else the newest decided Rev of the last 10 candles
        const rvs::SixRead* six = nullptr;
        { const int hb6 = S.hov.hover.bar; if (hb6 >= 0 && hb6 < (int)count) { const auto it = e.six.done.find((long long)times[hb6]); if (it != e.six.done.end()) six = &it->second; }
          if (!six && e.haveLive) six = &e.live;
          if (!six && !e.six.done.empty() && (long long)times[(int)count - 1] - e.six.done.rbegin()->first <= 10LL * (long long)S.spb) six = &e.six.done.rbegin()->second; }
        // a white ratio over the volume bar of a big order that passed its check (the big buyer at the pivot, the big seller on the Rev candle)
        { setFont(fb); auto ratio = [&](long long candle, bool buyBar, double x) { for (const rvs::BSBar& b : B) { if (b.t != candle) continue; char t[24]; std::snprintf(t, sizeof t, "%.1fx", x); const int w = (int)getTextWidth(t, -1);
                    const int cx = buyBar ? b.x - b.w / 2 : b.x + 1 + b.w / 2; const int y = std::max((int)pane.top + LINE_H + 2, (buyBar ? (b.nB ? b.numYB : b.topB - 1) : (b.nS ? b.numYS : b.topS - 1)) - 13);
                    setTextColor(rvh::C_WHITE); RCT r; r.set(rvh::coord(cx - w / 2), rvh::coord(y), rvh::coord(cx - w / 2 + w + 1), rvh::coord(y + 12)); r.drawText(t, false, false); break; } };
          auto both = [&](const rvs::SixRead& r) { if (r.c[1] && r.bbC > 0) ratio(r.bbC, r.dir < 0, r.bbX); if (r.c[4]) ratio(r.tr, r.dir > 0, r.bsX); };
          if (!B.empty()) { for (auto it = e.six.done.lower_bound(B.front().t); it != e.six.done.end(); ++it) both(it->second); if (e.haveLive) both(e.live); } }
        // the title (top-left)
        int x = pane.left + 6; const int y = pane.top + 2, lim = pane.right - 6;
        // (0.17.1, Rassul 09:11 CT "lets get rid of the reversal read header") no title row: the version is in the status file and the settings description
        if (RV_SHOW_BOOKFLOW) { setFont(fb); for (const BfLab& L : bfLab) { setTextColor(L.side == 0 ? rvh::C_GREEN : rvh::C_RED); RCT r; r.set(rvh::coord(L.l), rvh::coord(L.t), rvh::coord(L.r), rvh::coord(L.b)); r.drawText(L.tx, false, false); } }
        // (0.9.0) the accumulation / distribution read: a column right of the last candle; the story / Rev read moves right of it
        int accShift = 0; std::string accRead;
        const acc::Zone* z = e.ac.current(); if (!z) z = e.ac.last();   /* (0.9.1) nothing open: the last zone, with its time and result */
        if (z) {
            std::string dec; if (z->tDec > 0) { struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)z->tDec, &t)) dec = off::clock12(t.tm_hour, t.tm_min); }
            std::vector<acc::Line> L = acc::readLines(*z, S.tick, (int)S.spb, dec);
            if (!L.empty() && (pane.bottom - pane.top - 2) / (int)L.size() < 12) L = acc::readCompact(*z, S.tick, (int)S.spb, dec);   /* (0.9.1) a low pane: 3 lines */
            for (size_t i = 0; i < L.size(); ++i) accRead += (i ? " > " : "") + L[i].text;
            const int y0 = pane.top + 2, room = pane.bottom - y0; const int rowH = L.empty() ? 17 : std::min(17, room / (int)L.size());
            if (rowH >= 10) { setFont(rowH >= 16 ? fl : fb); int wmax = 0; for (const acc::Line& l : L) wmax = std::max(wmax, (int)getTextWidth(l.text.c_str(), -1));
                PNT pl; pl.set((int)count - 1, 0.0f, kBarCenter); const int xr = (int)pl.h + (int)bw / 2 + 18;
                if (ACC_READ_DRAWN && v1 >= (int)count - 1 && xr + wmax <= pane.right - 6) {
                    for (size_t i = 0; i < L.size(); ++i) { const COLOR c = L[i].col == 3 ? (COLOR)acc::C_AMBER : L[i].col == 2 ? rvh::C_WHITE : L[i].col > 0 ? rvh::C_GREEN : rvh::C_RED; put(L[i].text, xr, y0 + (int)i * rowH, c, pane.right - 5); }
                    accShift = wmax + 26; } }
        }
        std::string read; int blockR = 0;   // (0.12.0) blockR = the right end of the story drawn right of the last candle (0 = not there)
        // (0.13.3, Rassul 2026-11-17 11:20 CT "the left was supposed to have the read and the right the data points") with the Book Flow read on screen the
        // pane is ONE split read: left = verdict + sentences (the story / Rev checks become its last sentence), right = the Bids / Offers table. The story
        // block is not drawn on its own any more; it was taking the room and the table was dropped.
        const bool splitOn = flowOk && v1 >= (int)count - 1; std::string storySent;
        auto noNum = [](const std::string& t) { const size_t d = t.find(". "); return d != std::string::npos && d <= 3 ? t.substr(d + 2) : t; };
        const int yN = std::max(y, e.rowsEnd); e.rowsEnd = 0;   // (0.74.0) under the Stop run rows, never on them
        if (!e.note.empty()) { setFont(fp); put(e.note, x, yN, rvh::C_GRAY, lim); read = e.note; }
        else if (!e.eng) { const std::string fs = S.feed.stateText(off::steadyMs()); const std::string t = fs != "ready" && !fs.empty() ? "no order feed - " + fs : "waiting for orders"; setFont(fp); put(t, x, yN, rvh::C_GRAY, lim); read = t; }
        else {
            // (0.6.0) the read: numbered behaviour steps for the candle under the mouse (default: the newest story), in the empty space right of
            // the last candle; when the candles fill the pane, one line next to the title
            struct Row { std::string t; COLOR c; std::string t2; COLOR c2; }; std::vector<Row> R;
            auto timeOf = [&](long long sec) { struct tm t; std::memset(&t, 0, sizeof t); return getLocaltime((RTDATE)sec, &t) ? off::clock12(t.tm_hour, t.tm_min) : std::string(); };
            const int hb = S.hov.hover.bar; const rvs::Story* s = nullptr;
            if (hb >= 0 && hb < (int)count - 1) { const long long key = (long long)times[hb]; s = e.eng->storyAt(key, e.spb);
                { Row r; r.t = timeOf(key); r.c = rvh::C_WHITE; R.push_back(r); }
                const auto it = e.ps.poc.find(key); if (it != e.ps.poc.end() && it->second.ok) { Row r; r.t = "Buy " + std::to_string(it->second.buy); r.c = rvh::C_GREEN; r.t2 = "Sell " + std::to_string(it->second.sell); r.c2 = rvh::C_RED; R.push_back(r); } }
            else { s = e.eng->newest(e.stamp * 1000); if (s) { Row r; r.t = timeOf(s->t0 / 1000); r.c = rvh::C_WHITE; R.push_back(r); } }
            if (s) { const std::vector<rvs::Seg> L = e.eng->readSteps(*s);
                for (const rvs::Seg& g : L) { Row r; r.t = g.text; r.c = g.col > 1 ? rvh::C_WHITE : g.col > 0 ? rvh::C_GREEN : g.col < 0 ? rvh::C_RED : rvh::C_GRAY; R.push_back(r); } }
            for (size_t i = 0; i < R.size(); ++i) read += (i ? " > " : "") + R[i].t + (R[i].t2.empty() ? std::string() : " " + R[i].t2);
            if (six && splitOn) {                                        // (0.13.3) the Rev checks as one sentence: what passed, how many of six
                const std::vector<rvs::SixLine> L = rvs::sixLines(*six); read.clear(); int okN = 0, nN = 0; std::string pass;
                for (size_t i = 0; i < L.size(); ++i) { read += (i ? " > " : "") + L[i].text + (L[i].ok == 1 ? " +" : L[i].ok == 0 ? " -" : "");
                    if (L[i].ok < 0) continue;
                    ++nN;
                    if (L[i].ok == 1) { ++okN; pass += (pass.empty() ? "" : ", ") + noNum(L[i].text); } }
                storySent = (L.empty() ? std::string("Rev") : L[0].text) + ": " + std::to_string(okN) + " of " + std::to_string(nN) + " checks" + (pass.empty() ? std::string(".") : " - " + pass + ".");
            }
            else if (six) {                                              // (0.7.0) "Rev N" + six lines, a green check / red x in front of each
                const std::vector<rvs::SixLine> L = rvs::sixLines(*six); read.clear(); for (size_t i = 0; i < L.size(); ++i) read += (i ? " > " : "") + L[i].text + (L[i].ok == 1 ? " +" : L[i].ok == 0 ? " -" : "");
                setFont(fl); int wmax = 0; for (const rvs::SixLine& l : L) wmax = std::max(wmax, (int)getTextWidth(l.text.c_str(), -1) + 18);
                PNT pl; pl.set((int)count - 1, 0.0f, kBarCenter); const int xr = (int)pl.h + (int)bw / 2 + 18 + accShift; const int rowH = 17, y0 = pane.top + LINE_H + 6;
                if (v1 >= (int)count - 1 && xr + wmax <= lim && y0 + (int)L.size() * rowH <= pane.bottom) {
                    for (size_t i = 0; i < L.size(); ++i) { const int yy = y0 + (int)i * rowH; const rvs::SixLine& l = L[i];
                        if (l.ok < 0) { put(l.text, xr, yy, rvh::C_WHITE, lim + 1); continue; }
                        const COLOR mc = l.ok ? rvh::C_GREEN : rvh::C_RED; setPen(mc, 2, P_SOLID);
                        auto seg = [&](int x0, int y0_, int x1, int y1) { PNT a; a.set(0, 0.0f); a.h = rvh::coord(x0); a.v = rvh::coord(y0_); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = rvh::coord(x1); b.v = rvh::coord(y1); b.drawLineTo(); };
                        if (l.ok) { seg(xr, yy + 7, xr + 3, yy + 11); seg(xr + 3, yy + 11, xr + 10, yy + 3); } else { seg(xr + 1, yy + 3, xr + 9, yy + 11); seg(xr + 9, yy + 3, xr + 1, yy + 11); }
                        put(l.text, xr + 16, yy, l.ok ? rvh::C_WHITE : rvh::C_GRAY, lim + 1); } }
                else if (STORY_TOP_LINE) { setFont(fb); for (size_t i = 0; i < L.size(); ++i) { const COLOR c = L[i].ok < 0 ? rvh::C_WHITE : L[i].ok ? rvh::C_GREEN : rvh::C_GRAY; const int w = put(L[i].text, x, y, c, lim); if (w < 0) break; x += w + 8; } }
            }
            else if (R.empty()) read = "no story";
            else if (splitOn) {                                          // (0.13.3) the story as the read's last sentence: "Story 11:07 AM: buyers climax 2.5x, absorbed ..."
                std::string t; for (size_t i = 1; i < R.size(); ++i) { std::string w = noNum(R[i].t) + (R[i].t2.empty() ? std::string() : " " + R[i].t2);
                    if (!t.empty() && w.size() > 1 && std::isupper((unsigned char)w[0]) && std::islower((unsigned char)w[1])) w[0] = (char)std::tolower((unsigned char)w[0]);
                    t += (t.empty() ? "" : ", ") + w; }
                if (!t.empty()) storySent = "Story " + R[0].t + ": " + t + ".";
            }
            else {
                setFont(fl); int wmax = 0; for (const Row& r : R) wmax = std::max(wmax, (int)getTextWidth(r.t.c_str(), -1) + (r.t2.empty() ? 0 : 10 + (int)getTextWidth(r.t2.c_str(), -1)));
                PNT pl; pl.set((int)count - 1, 0.0f, kBarCenter); const int xr = (int)pl.h + (int)bw / 2 + 18 + accShift; const int y0 = pane.top + 2;
                // (0.12.0, Rassul 06:03 CT "move the climax") the story sits in the empty space right of the last candle, from the pane's top; a low pane
                // gets the small font and 14 px rows so the steps still fit one under the other
                int rowH = 17; if (y0 + (int)R.size() * rowH > pane.bottom) { rowH = 14; setFont(fb); wmax = 0; for (const Row& r : R) wmax = std::max(wmax, (int)getTextWidth(r.t.c_str(), -1) + (r.t2.empty() ? 0 : 10 + (int)getTextWidth(r.t2.c_str(), -1))); }
                if (v1 >= (int)count - 1 && xr + wmax <= lim && y0 + (int)R.size() * rowH <= pane.bottom) {
                    for (size_t i = 0; i < R.size(); ++i) { const int yy = y0 + (int)i * rowH; const int w = put(R[i].t, xr, yy, R[i].c, lim + 1); if (w > 0 && !R[i].t2.empty()) put(R[i].t2, xr + w + 10, yy, R[i].c2, lim + 1); }
                    blockR = xr + wmax; }
                else if (STORY_TOP_LINE) { setFont(fb);   // (0.18.3) off: no story line over the letter strip
                    for (size_t i = 0; i < R.size(); ++i) { if (i) { const int w = put(">", x, y, rvh::C_GRAY, lim); if (w < 0) break; x += w + 5; }
                        int w = put(R[i].t, x, y, R[i].c, lim); if (w < 0) break; x += w + 5; if (!R[i].t2.empty()) { w = put(R[i].t2, x, y, R[i].c2, lim); if (w < 0) break; x += w + 5; } } }
            }
        }
        (void)flowOk;
        if ((cb.bookOk || cb.deltaOk || !RV_DRAW_BOOKFLOW) && cbBar >= 0 && v1 >= (int)count - 1) {   // (0.29.0) with Book Flow hidden: the buy / sell read   // (0.15.0, Rassul 15:31 CT "1 effective read") THE ONE READ: Book Flow (passive) + delta (aggressive)
            const std::string mk = rvh::marketOf(getRootSymbol() ? getRootSymbol() : "", getSymbol() ? getSymbol() : ""); cb.mkt = mk;
            std::string when; { struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[cbBar], &t)) when = off::clock12(t.tm_hour, t.tm_min); } cb.when = when;
            cbr::Out fo; std::string foHeadQ; std::vector<std::string> foExQ;   // (0.30.0) the volume-model question of the head / each sentence (buy / sell read)
            if (RV_DRAW_BOOKFLOW) fo = cbr::toPlain(cb, cbr::read(cb));
            else {   // (0.29.0) THE BUY / SELL READ (BsRead.h): who hit whom on the candle under the mouse (else the last closed one), from IRT's volume at price
                auto pk = [&](int i) -> const rvs::Poc* { if (i < 0 || i >= (int)count) return nullptr; const auto it = e.ps.poc.find((long long)times[i]); return it != e.ps.poc.end() && it->second.ok ? &it->second : nullptr; };
                const auto buildIn = [&](int cbBar) { bsr::In bi; const rvs::Poc* p0 = pk(cbBar);
                if (p0) { bi.ok = true; bi.buy = p0->buy; bi.sell = p0->sell; bi.nB = p0->bbv; bi.nS = p0->bsv; bi.open = p0->open; bi.close = p0->close; bi.hi = p0->hi; bi.lo = p0->lo;   /* (0.31.0) + the candle and the 40 before for the conclusions */
                    for (int k = cbBar - 1; k >= 0 && cbBar - k <= 40; --k) { const rvs::Poc* a = pk(k); bsr::Prev q; if (a && a->hi > 0 && a->lo > 0) { q.ok = true; q.hi = a->hi; q.lo = a->lo; q.close = a->close; q.buy = a->buy; q.sell = a->sell; } bi.prev.push_back(q); if (!q.ok) break; }
                    if (const rvs::Poc* q0 = pk(cbBar - 1)) { bi.prevOk = true; bi.prevDelta = q0->buy - q0->sell; }
                    for (int k = cbBar - 1; k >= 0 && (int)bi.pb.size() < bsr::NORM_N && cbBar - k <= 40; --k) { const rvs::Poc* a = pk(k); if (!a) continue; bi.pb.push_back(a->buy); bi.ps.push_back(a->sell);
                        if (const rvs::Poc* b2 = pk(k - 1)) bi.pswing.push_back(std::llabs((a->buy - a->sell) - (b2->buy - b2->sell))); } } return bi; };
                bsr::In bi = buildIn(cbBar);
                {   // (0.30.0) the big orders' share, from the order feed's record of this candle
                    const auto ri = S.ser.bars.find((long long)times[cbBar]);
                    if (ri != S.ser.bars.end() && ri->second.ok) { const off::Rec& rr = ri->second.r; bi.bigOk = rr.bigOk; bi.bigBuy = rr.bigC[off::ASK]; bi.bigSell = rr.bigC[off::BID];
                        bi.allBuy = rr.aggrC[off::ASK]; bi.allSell = rr.aggrC[off::BID]; bi.thr = rr.thrAggr; } }
                {   // (0.31.0) every closed candle in view gets its verdict once (the Volume read's overall call): +1 / -1 / 0 and the trapped side (+1 buyers, -1 sellers)
                    const std::string key = mk + "|" + std::to_string((long long)S.spb); if (e.bsvKey != key) { e.bsv.clear(); e.bsvKey = key; e.bsvMs = -1; }
                    int added = 0; for (int i = (int)count - 2; i >= 0 && i >= (int)count - 200 && added < 400; --i) { const long long t = (long long)times[i]; if (e.bsv.count(t) || !pk(i) || !pk(i - 20)) continue;
                        const bsr::Out q = bsr::read(buildIn(i)); if (!q.ok) continue; int trap = 0; for (const std::string& x : q.ex) { if (x.find("buyers trapped") != std::string::npos) trap = 1; if (x.find("sellers trapped") != std::string::npos) trap = -1; }
                        e.bsv[t] = std::make_pair(q.verdict, trap); e.bsvDirty = true; ++added; }
                    while (e.bsv.size() > 900) e.bsv.erase(e.bsv.begin());
                    const long long nowB = rvh::PocStore::nowMs();
                    if (e.bsvDirty && (e.bsvMs < 0 || nowB - e.bsvMs >= 10000 || nowB < e.bsvMs)) { e.bsvMs = nowB; const std::string flex = rvh::flexDir();
                        if (!flex.empty() && !mk.empty()) { std::string t = "BSV|1|" + mk + "|" + std::to_string((long long)S.spb) + "|" + RVS_VERSION + "\n"; for (const auto& kv : e.bsv) t += std::to_string(kv.first) + "|" + std::to_string(kv.second.first) + "|" + std::to_string(kv.second.second) + "\n";
                            const std::string path = rvh::recDir(flex) + "\\bsv-" + mk + "-" + std::to_string((long long)S.spb) + ".txt", tmp = path + ".tmp"; bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << t; f.flush(); ok = f.good(); } }
#if defined(_WIN32)
                            if (ok && !::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); ok = false; }
#else
                            if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); ok = false; }
#endif
                            if (ok) e.bsvDirty = false; } } }
                const bsr::Out bo = bsr::read(bi); foHeadQ = bo.headQ; foExQ = bo.exQ; fo.verdict = bo.verdict; fo.head = bo.ok ? bo.head : std::string("No volume at price for this candle"); fo.ex = bo.ex; storySent.clear(); }   // (0.16.0, Rassul 21:15-21:17 CT "more human readable and simplified", "lets do this") three plain lines, no table
            {   // (0.17.0) a lettered candle reads its Wyckoff step: the candle under the mouse, or (no mouse) the newest letter of the last 3 candles
                int wb = -1; const int hbW = S.hov.hover.bar;
                if (hbW >= 0 && hbW < (int)count - 1) { if (e.wy.reads.count((long long)times[hbW])) wb = hbW; }
                else for (int k = (int)count - 2; k >= 0 && k >= (int)count - 4; --k) if (e.wy.reads.count((long long)times[k])) { wb = k; break; }
                if (wb >= 0 && !RV_DRAW_BOOKFLOW) { if (wb == cbBar) { const wyr::Read& wr = e.wy.reads.at((long long)times[wb]); if (!wr.head.empty()) { fo.ex.push_back("Strip: " + wr.head); if (!foExQ.empty()) foExQ.push_back(std::string()); } } }   // (0.29.0) the strip letter's step as one more line of the same candle
                else if (wb >= 0) { const wyr::Read& wr = e.wy.reads.at((long long)times[wb]); fo = cbr::Out(); fo.head = wr.head; fo.verdict = wr.dir > 0 ? 1 : wr.dir < 0 ? -1 : 0;
                    for (const std::string& l : wr.lines) if (!l.empty()) fo.ex.push_back(l);
                    struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[wb], &t)) when = off::clock12(t.tm_hour, t.tm_min); storySent.clear(); } }
            setFont(fb); const int rowH = 14; int y0 = pane.top + 2; PNT pl; pl.set((int)count - 1, 0.0f, kBarCenter);
            const int xT = blockR > 0 ? blockR + 26 : (int)pl.h + (int)bw / 2 + 18;
            if (!prRows.empty()) {   // (0.45.0) the gold rows of the read's candle on top: Delta / DCh / Change / Pts/1k / Icebergs, then Book (green / red)
                FONT f10 = fp; f10.size = 10; setFont(f10);
                for (const prd::Row& r : prRows) { if (y0 + rowH > (int)pane.bottom) break; put(r.t, xT, y0, r.col == 2 ? rvh::C_LEVEL : r.col > 0 ? rvh::C_GREEN : rvh::C_RED, lim + 1); y0 += rowH; }
                setFont(fb); }
            if (RV_TURN_BOX) {   // (0.47.0, Rassul 23:11-23:25 CT) the info box: Stops / Trapped / the winning side / the losing side, nothing else
                FONT f10 = fp; f10.size = 10; f10.style = PLAIN; FONT f10b = f10; f10b.style = BOLD; FONT f11b = f10b; f11b.size = 11;
                try {   // (0.74.0) Price Wave's newest pullback badge and Rly / Cob, their order-flow letters in words
                    const char* psy = getSymbol(); const char* pcl = getChartLabel(); std::string pv; std::vector<pfw::Item> PI;
                    if (psy && pcl && bb::bbGet(bb::key("LRA_POF_", psy, getSecondsPerBar(), pcl), pv) && pfw::parse(pv, (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(), PI) && !PI.empty()) {
                        const std::vector<pfw::Line> PL = pfw::lines(PI, [this](long long t) { struct tm tt; std::memset(&tt, 0, sizeof tt); return getLocaltime((RTDATE)t, &tt) ? off::clock12(tt.tm_hour, tt.tm_min) : std::string(); });
                        if (!PL.empty() && !tbBox.ok) { tbBox.ok = true; tbBox.dir = PL[0].col; tbBox.head = "Price Wave badges"; }
                        for (const pfw::Line& l : PL) { tbx::Line L; L.lab = l.lab; L.text = l.text; L.col = l.col; tbBox.lines.push_back(L); } }
                } catch (...) {}
                if (tbBox.ok) {
                    setFont(f11b); put(tbBox.head, xT, y0, RV_SPIKE ? (tbBox.dir > 0 ? rvh::C_GREEN : tbBox.dir < 0 ? rvh::C_RED : rvh::C_GRAY) : rvh::C_WHITE, lim + 1); y0 += rowH + 2;
                    for (const tbx::Line& ln : tbBox.lines) {
                        if (y0 + rowH > (int)pane.bottom) break;
                        setFont(f10b); const std::string lab = ln.lab + ": "; const int wl2 = (int)getTextWidth(lab.c_str(), -1); put(lab, xT, y0, rvh::C_WHITE, lim + 1);
                        setFont(f10); const COLOR cc = ln.col > 0 ? rvh::C_GREEN : ln.col < 0 ? rvh::C_RED : rvh::C_WHITE;
                        // word-wrap the text into the room left of the price axis (continuation lines indented under the text)
                        std::string rest = ln.text; const int room = std::max(60, lim - (xT + wl2));
                        while (!rest.empty() && y0 + rowH <= (int)pane.bottom) {
                            size_t cut = rest.size(); while (cut > 0 && (int)getTextWidth(rest.substr(0, cut).c_str(), -1) > room) { const size_t sp = rest.rfind(' ', cut - 1); if (sp == std::string::npos || sp == 0) break; cut = sp; }
                            put(rest.substr(0, cut), xT + wl2, y0, cc, lim + 1); y0 += rowH; rest = cut < rest.size() ? rest.substr(cut + 1) : std::string(); }
                    }
                    read += " || box " + tbBox.head; for (const tbx::Line& ln : tbBox.lines) read += " | " + ln.lab + ": " + ln.text;
                }
                if (!accRead.empty()) read = accRead + " || " + read;
                e.lastRead = read; ++e.drawn; return;
            }
            auto tw = [&](const std::string& q) { return (int)getTextWidth(q.c_str(), -1); };
            int wl = 0, wa = 0, wb = 0; for (const cbr::Row& r : fo.rows) { wl = std::max(wl, tw(r.lab)); wa = std::max(wa, tw(r.a)); wb = std::max(wb, tw(r.b)); }
            const int headW = (when.empty() ? 0 : tw(when) + 8) + tw(fo.head) + (fo.why.empty() ? 0 : 6 + tw(fo.why));
            const int dataW = fo.rows.empty() ? 0 : wl + 12 + wa + 14 + wb;
            const int fit = (pane.bottom - y0) / rowH;   // the read runs down the whole pane, over both halves
            const spt::Cols cl = spt::cols(lim - xT, dataW, headW);
            if (cl.leftW > 0 && fit >= 1) {
                if (blockR > 0) { setPen(rvh::C_GRAY, 1, P_SOLID); PNT a; a.set(0, 0.0f); a.h = rvh::coord(xT - 13); a.v = rvh::coord(y0 + 2); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = rvh::coord(xT - 13); b.v = rvh::coord(std::min((int)pane.bottom - 3, y0 + fit * rowH)); b.drawLineTo(); }
                const COLOR vc = fo.verdict == 1 ? rvh::C_GREEN : fo.verdict == -1 ? rvh::C_RED : fo.verdict == 2 ? rvh::C_WHITE : rvh::C_GRAY;
                // (0.30.0) the volume-model question column (the buy / sell read): full questions when the read keeps 220 px, short ones when 150, else none
                const bool hasQ = !foHeadQ.empty() && foExQ.size() == fo.ex.size();
                int qW = 0; bool qFull = false;
                auto shortQ = [](const std::string& q) { return q == "2 Who hit whom?" ? std::string("2 Who hit?") : q; };
                if (hasQ) { int wf = tw(foHeadQ), ws = tw(shortQ(foHeadQ)); for (const std::string& q : foExQ) { if (q.empty()) continue; wf = std::max(wf, tw(q)); ws = std::max(ws, tw(shortQ(q))); }
                    if (cl.leftW - (wf + 8) >= 220) { qW = wf + 8; qFull = true; } else if (cl.leftW - (ws + 8) >= 150) qW = ws + 8; }
                const int xQ = xT, xR = xT + qW, lw = cl.leftW - qW; std::string lastQ;
                auto tagQ = [&](const std::string& q, int yy) { if (!qW || q.empty() || q == lastQ) return; lastQ = q; put(qFull ? q : shortQ(q), xQ, yy, rvh::C_DIM, xR - 2); ++e.qTags; };
                const std::string lead = when.empty() ? fo.head : when + " " + fo.head;
                const std::vector<std::string> HL = spt::headLines(lead, fo.why, lw, std::max(1, std::min(2, fit - 1)), tw); const int nh = (int)HL.size();
                for (int i = 0; i < nh; ++i) { const int yy = y0 + i * rowH; const std::string& h = HL[(size_t)i];
                    if (i == 0) tagQ(foHeadQ, yy);
                    if (i == 0 && h.compare(0, lead.size(), lead) == 0) { int xx = xR;
                        if (!when.empty()) { put(when, xx, yy, rvh::C_GRAY, lim + 1); xx += tw(when + " "); }
                        put(fo.head, xx, yy, vc, lim + 1); xx += tw(fo.head + " ");
                        if (h.size() > lead.size() + 1) put(h.substr(lead.size() + 1), xx, yy, rvh::C_WHITE, lim + 1); }
                    else put(h, xR, yy, rvh::C_WHITE, lim + 1); }
                std::vector<std::string> SS = fo.ex; if (!storySent.empty() && storySent.compare(0, 6, "Story ") != 0) SS.push_back(storySent);   // (0.16.0) the Rev checks stay; the long climax story sentence goes   // the story / Rev checks last
                std::vector<std::string> EX;
                if (!hasQ) { EX = spt::wrap(SS, lw, fit - nh, tw); for (size_t i = 0; i < EX.size(); ++i) put(EX[i], xR, y0 + (int)(i + (size_t)nh) * rowH, rvh::C_WHITE, lim + 1); }
                else for (size_t k = 0; k < SS.size(); ++k) {   // sentence by sentence: each question on the first line of its sentence
                    const int left = fit - nh - (int)EX.size(); if (left <= 0) break;
                    const std::vector<std::string> W = spt::wrap(std::vector<std::string>(1, SS[k]), lw, left, tw); if (W.empty()) break;
                    for (size_t i = 0; i < W.size(); ++i) { const int yy = y0 + (int)(EX.size() + (size_t)nh) * rowH; if (i == 0 && k < foExQ.size()) tagQ(foExQ[k], yy); put(W[i], xR, yy, rvh::C_WHITE, lim + 1); EX.push_back(W[i]); } }
                if (cl.dataOn && fit >= 2) {
                    const int xb = xT + cl.leftW + spt::GAP, c1 = xb + wl + 12, c2 = c1 + wa + 14;
                    const int nRows = std::min(fit, (int)fo.rows.size());
                    setPen(rvh::C_GRAY, 1, P_SOLID); { PNT a; a.set(0, 0.0f); a.h = rvh::coord(xb - 13); a.v = rvh::coord(y0 + 2); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = rvh::coord(xb - 13); b.v = rvh::coord(std::min((int)pane.bottom - 3, y0 + nRows * rowH)); b.drawLineTo(); }
                    auto colOf = [](int c, bool head) -> COLOR { return c > 0 ? rvh::C_GREEN : c < 0 ? rvh::C_RED : head ? rvh::C_WHITE : rvh::C_WHITE; };
                    for (int i = 0; i < nRows; ++i) { const cbr::Row& r = fo.rows[(size_t)i]; const int yy = y0 + i * rowH;
                        if (!r.lab.empty()) put(r.lab, xb, yy, rvh::C_GRAY, lim + 1);
                        put(r.a, c1, yy, colOf(r.ca, r.head), lim + 1); put(r.b, c2, yy, colOf(r.cb, r.head), lim + 1); }
                }
            }
            read += " || read " + when + ": " + fo.head + " " + fo.why;
            read += " || big-order bars " + std::to_string(e.bigBars) + " | question tags " + std::to_string(e.qTags);   // (0.30.0) counts of the last draw (the status)
        }
        if (!accRead.empty()) read = accRead + " || " + read;
        e.lastRead = read; ++e.drawn;
    }
};

int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::done(void)    { static_cast<RevRead*>(this)->stopAll(); static_cast<RevRead*>(this)->release(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<RevRead*>(this)->stopAll(); static_cast<RevRead*>(this)->release(); return RTX_OK; }
int cppExtension::setup(void)   { return RTX_OK; }
int cppExtension::calc(int)     { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); static_cast<RevRead*>(this)->rvCalc(); return RTX_OK; }

extern "C" cppExtension* CreateExtension(void) {
    RevRead* p = new RevRead();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | VAP_REQUIRED | TRACK_MOUSE);      // its own pane, draws itself; (0.6.0) the mouse picks the candle the read is about; IRT's volume at price
    p->setExtendedFlags(CALL_CONTINUOUSLY);                              // the order feed keeps coming while no trade prints
    p->setDescription("LRA Reversal Read 0.21.2 - a letter strip at the top, at most 2 per candle: Sp spring / Ut upthrust, I the other side took over at a key level (not on a Sw candle), T trapped traders, A effort without result, E lack of demand / supply, B a break of a key level (the price chart's Bk), C a climax candle (Cx) (green = buyers / a low, red = sellers / a top); then Book Flow (resting orders added - pulled: bids green, offers red); bottom: delta (bright) and its change from the candle before (dim), green = buyers, red = sellers, a ratio over a change of 1.33x+ normal; one read right of the last candle combines both. Earlier: two bars per candle = its buy volume (green) and sell volume (red); a number on a bar = the biggest in that many candles (10 or more); letters C climax (red = selling, green = buying), A absorbed, E exhausted, I initiation; the read (right of the last candle) = the six checks of the newest pullback / Rev (Rev N: buying fading, big buyer trapped, quick rejection, bids pulled, big seller, with trend), else the reversal behaviours of the candle under the mouse. Market-by-order feed.");
    rvh::stamp(p);   // RVS_VERSION
    return p;
}

#else
// =====================================================================================================================
// lsRevReadMarks - the price-chart overlay: a white dash on each candle at its POC price
// =====================================================================================================================
// (0.18.2, Rassul 2026-11-18 19:58 CT "remove the show poc option from the reversal read marks", "it should only show the I", "there should
// be no options") lsRevReadMarks draws ONLY the Reversal Read I on the candle; no settings window, no POC dash, no Cx, no hold dots
inline long long rmSteadyMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct RmState { std::map<long long, std::vector<wyi::M> > iMarks; std::string wySig;   // (0.19.0) every candle mark (I / Bk / Sw / Cx with its level)
    long long wyCk = -100000; int wyRead = -1; long long iDrawn = 0;
    std::string liveSig; long long liveT = 0; wyi::M liveM;
    std::string tabSig; std::map<long long, wyi::TurnAbs> tabs;
    std::string aeSig; std::map<long long, sqa::AE> ae; std::map<long long, wyi::M> aeM; std::set<long long> aeLive; };   /* (0.65.0) aeLive = the stamps whose A / E is live (may be the forming candle) */   // (0.62.0) the sequence A / E per candle stamp (+ its mark for the layout)   // (0.27.0) lsTurn's P / Ex? per Abs candle (RevRead\\turnabs-<MKT>-<spb>.txt)   // (0.25.0) the live Cx? (RevRead\\wylive-<MKT>-<spb>.txt): its candle stamp and mark   // the I letters (candle stamp -> +1 / -1) from RevRead\\wy-<MKT>-<secs>.txt, looked at every 3 s, re-read only when its size / time changed
class RevReadMarks : public cppExtension {
public:
    HostSlot<RmState> slot_;
    // the I letters the pane published for this market and candle size (bounded 1 MB read; a torn / foreign file keeps the last good set)
    void pump() {
        RmState* sp = slot_.get(this, true); if (!sp) return; RmState& s = *sp;
        const long long now = rmSteadyMs(); if (now - s.wyCk < 3000 && now >= s.wyCk) return; s.wyCk = now;
        const char* rs = getRootSymbol(); const char* sy = getSymbol(); const std::string mk = rvh::marketOf(rs ? rs : "", sy ? sy : ""); const long spb = (long)getSecondsPerBar();
        const std::string flex = rvh::flexDir(); if (flex.empty() || mk.empty() || spb <= 0) return;
        try { pumpLive(s, flex, mk, spb); } catch (...) { s.liveT = 0; }   // (0.25.0)
        try { pumpTurnAbs(s, flex, mk, spb); } catch (...) { s.tabs.clear(); s.tabSig.clear(); }   // (0.27.0)
        try { pumpAe(s, flex, mk, spb); } catch (...) { s.ae.clear(); s.aeM.clear(); s.aeSig.clear(); }   // (0.62.0)
        const std::string path = rvh::recDir(flex) + "\\wy-" + mk + "-" + std::to_string((long long)spb) + ".txt";
        struct stat st; if (stat(path.c_str(), &st) != 0) { if (!s.wySig.empty()) { s.wySig.clear(); s.iMarks.clear(); } s.wyRead = -1; return; }
        const std::string sig = path + ":" + std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime); if (sig == s.wySig) return;
        if ((size_t)st.st_size > wyi::MAX_BYTES) { s.wyRead = -2; return; }
        std::ifstream f(path.c_str(), std::ios::binary); if (!f) return;
        const std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::map<long long, std::vector<wyi::M> > m; const int n = wyi::parseAll(txt, m); if (n < 0) return;
        s.iMarks.swap(m); s.wySig = sig; s.wyRead = n;
    }
    // (0.27.0) lsTurn's line per Abs candle: the biggest print (line 3) and the same-candle Ex? (line 1); a missing / foreign file = none
    void pumpTurnAbs(RmState& s, const std::string& flex, const std::string& mk, long spb) {
        const std::string path = rvh::recDir(flex) + "\\turnabs-" + mk + "-" + std::to_string((long long)spb) + ".txt";
        struct stat st; if (stat(path.c_str(), &st) != 0 || st.st_size > 262144) { s.tabSig.clear(); s.tabs.clear(); return; }
        const std::string sig = std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime); if (sig == s.tabSig) return;
        std::ifstream f(path.c_str(), std::ios::binary); if (!f) return;
        const std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::map<long long, wyi::TurnAbs> m; if (!wyi::parseTurnAbs(txt, mk, m)) return;
        s.tabs.swap(m); s.tabSig = sig;
    }
    // (0.62.0) the A / E of the pane's stop-run sequence record (decided once on the reclaim candle, never repainted); a missing file = none,
    // a torn / foreign one keeps the last good set
    void pumpAe(RmState& s, const std::string& flex, const std::string& mk, long spb) {
        const std::string path = rvh::recDir(flex) + "\\sqm-" + mk + "-" + std::to_string((long long)spb) + ".txt";
        struct stat st; if (stat(path.c_str(), &st) != 0) { s.aeSig.clear(); s.ae.clear(); s.aeM.clear(); s.aeLive.clear(); return; }
        if ((size_t)st.st_size > sqa::MAX_BYTES) return;
        // (0.65.0) + the live A / E of the forming candle (RevRead\sqmlive-<MKT>-<spb>.txt, rewritten by the pane as it changes): drawn where the record has none
        const std::string lpath = rvh::recDir(flex) + "\\sqmlive-" + mk + "-" + std::to_string((long long)spb) + ".txt"; struct stat lst; const bool hasL = stat(lpath.c_str(), &lst) == 0 && (size_t)lst.st_size <= 65536;
        const std::string sig = path + ":" + std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime) + (hasL ? ":" + std::to_string((long long)lst.st_size) + ":" + std::to_string((long long)lst.st_mtime) : std::string()); if (sig == s.aeSig) return;
        std::ifstream f(path.c_str(), std::ios::binary); if (!f) return;
        const std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::map<long long, sqa::AE> m; if (!sqa::parse(txt, m)) return;
        s.aeLive.clear();
        if (hasL) { std::ifstream lf(lpath.c_str(), std::ios::binary); if (lf) { const std::string lt((std::istreambuf_iterator<char>(lf)), std::istreambuf_iterator<char>()); std::map<long long, sqa::AE> ml;
            if (sqa::parse(lt, ml)) for (const auto& kv : ml) if (!m.count(kv.first)) { m[kv.first] = kv.second; s.aeLive.insert(kv.first); } } }
        std::map<long long, wyi::M> mm; for (const auto& kv : m) { wyi::M x; x.code = 'a'; x.dir = kv.second.dir; mm[kv.first] = x; }   // 'a': by the candle (over green, under red), plain letter
        s.ae.swap(m); s.aeM.swap(mm); s.aeSig = sig;
    }
    // (0.25.0) the live Cx? the pane wrote for this market and candle size: one "stamp|Cx?|dir" line or none (a missing / foreign file = none)
    void pumpLive(RmState& s, const std::string& flex, const std::string& mk, long spb) {
        const std::string path = rvh::recDir(flex) + "\\wylive-" + mk + "-" + std::to_string((long long)spb) + ".txt";
        struct stat st; if (stat(path.c_str(), &st) != 0 || st.st_size > 4096) { s.liveSig.clear(); s.liveT = 0; return; }
        const std::string sig = std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime); if (sig == s.liveSig) return;
        std::ifstream f(path.c_str(), std::ios::binary); if (!f) return;
        const std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        s.liveSig = sig; s.liveT = 0; long long t = 0; int d = 0;
        if (wyi::parseLive(txt, mk, t, d)) { s.liveT = t; s.liveM = wyi::M(); s.liveM.code = 'C'; s.liveM.dir = d; }
    }
    virtual int draw(void) {
        LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
        RmState* sp = slot_.get(this, false); if (!sp) return RTX_OK; RmState& s = *sp;
        try {
            if (s.iMarks.empty() && s.liveT <= 0 && s.ae.empty()) return RTX_OK;
            const long count = getBarCount(); if (count < 2) return RTX_OK;
            RTARRAYI times(barDateTime); if (times.count < count) return RTX_OK;
            int v0 = 0, v1 = 0; if (getVisibleBars(&v0, &v1) != RTX_OK) return RTX_OK; v0 = std::max(0, v0); v1 = std::min((int)count - 1, v1);
            RCT pane; pane.getPaneRect(false);
            RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
            if (op.count < count || hi.count < count || lo.count < count || cl.count < count) return RTX_OK;
            // (0.18.0, Rassul 17:06 CT) the I on the candle: OVER a green candle, UNDER a red one; green tag = bullish, red = bearish; decided marks only (never repaints)
            // (0.19.0, Rassul 2026-11-19 10:20-10:40 CT, mockup level-marks-mockup.html v8, "go") + Bk / Sw / Cx; each tag = the code (bold) and ONE short
            // level name on a 2nd line; the I first, the level mark further out; no tag covers a candle or another tag (WyMarks layout); a short dashed
            // line at the level price; nothing right of the last bar
            FONT f1; f1.id = HELVETICA; f1.size = 10; f1.style = BOLD; FONT f2; f2.id = HELVETICA; f2.size = 8; f2.style = PLAIN;
            std::vector<wyi::Candle> C; std::vector<int> barOf; std::vector<wyi::Want> W; std::vector<const wyi::M*> WM; std::vector<std::string> l1, l2, l3;
            int xLast = 0; { PNT pl; pl.set(std::min(v1, (int)count - 1), 0.0f, kBarCenter); xLast = (int)pl.h + 6; }
            int dx = 8; if (v1 > v0) { PNT a; a.set(v0, 0.0f, kBarCenter); PNT b; b.set(v0 + 1, 0.0f, kBarCenter); dx = std::max(2, (int)b.h - (int)a.h); }
            for (int i = v0; i <= v1; ++i) {
                const double o = (double)op[i], h = (double)hi[i], l = (double)lo[i], c = (double)cl[i]; if (!std::isfinite(o) || !std::isfinite(h) || !std::isfinite(l) || !std::isfinite(c)) continue;
                PNT p; p.set(i, 0.0f, kBarCenter); wyi::Candle cd; cd.x = (int)p.h; cd.yHigh = (int)getVerticalDrawPosition((float)h); cd.yLow = (int)getVerticalDrawPosition((float)l); cd.halfW = std::max(1, dx * 32 / 100); cd.green = c >= o;
                C.push_back(cd); barOf.push_back(i);
                { const auto ia = s.ae.find((long long)times[i]); const auto im = s.aeM.find((long long)times[i]);   // (0.62.0) the A / E first: nearest its candle
                  if (ia != s.ae.end() && im != s.aeM.end() && (i < (int)count - 1 || s.aeLive.count((long long)times[i]))) { setFont(f1); const char t[2] = { ia->second.code, 0 }; wyi::Want wt; wt.candle = (int)C.size() - 1; wt.side = 0; wt.w = (int)getTextWidth(t, -1) + 2 * wyi::PAD_X; wt.h = wyi::LINE1_H;
                      W.push_back(wt); WM.push_back(&im->second); l1.push_back(t); l2.push_back(std::string()); l3.push_back(std::string()); } }
                const auto it = s.iMarks.find((long long)times[i]);
                if (RM_CX && s.liveT > 0 && (long long)times[i] == s.liveT) {   // (0.25.0) the live Cx?: a badge like the Cx, "Cx?", no level / strength; not where a Cx already is
                    bool hasCx = false; if (it != s.iMarks.end()) for (const wyi::M& m : it->second) if (m.code == 'C') hasCx = true;
                    if (!hasCx) { setFont(f1); wyi::Want wt; wt.candle = (int)C.size() - 1; wt.side = wyi::sideOf(s.liveM); wt.w = (int)getTextWidth("Cx?", -1) + 2 * wyi::PAD_X; wt.h = wyi::LINE1_H;
                        W.push_back(wt); WM.push_back(&s.liveM); l1.push_back("Cx?"); l2.push_back(std::string()); l3.push_back(std::string()); } }
                if (it == s.iMarks.end()) continue;
                for (const wyi::M& m : it->second) {
                    if (m.code == 'S' || m.code == 'A' || m.code == 'D' || (m.code == 'T' && !RM_TST) || (m.code == 'B' && !RM_BK) || (m.code == 'R' && !RM_REV) || (m.code == 'F' && !RM_FT) || (m.code == 'I' && !RM_I) || (m.code == 'N' && !RM_BI) || (m.code == 'Q' && !RM_ABS) || (m.code == 'C' && !RM_CX)) continue;   /* (0.65.2, Rassul 2026-12-02 07:58 CT "to make things easier remove the Tst badge so it doesn't conflict with the pb") the Tst is still decided and written, not drawn */   /* (0.44.0) D = the thrust dot, drawn below as a dot */   // (0.43.0, Rassul 2026-11-27 09:50 CT "consolidate AR and Vob (t) into a new BI") VOB / VOT and AR are still written (the nightly scores them) but no longer drawn - the BI replaces them
                    const wyi::TurnAbs* tz = nullptr; if (m.code == 'Q') { const auto tq = s.tabs.find((long long)times[i]); if (tq != s.tabs.end() && tq->second.dir == m.dir) tz = &tq->second; }   // (0.27.0)
                    const std::string a1 = m.code == 'Q' ? wyi::absLine1(tz) : m.code == 'S' ? std::string(m.dir > 0 ? "VOB" : "VOT") /* (0.36.0) was "Sw" */ : std::string(wyi::textOf(m.code)), a2 = m.lv, a3 = m.code == 'C' ? std::string() : m.code == 'Q' ? wyi::absLine3(tz) : m.st;   /* (0.27.0) Abs: "Abs" / "Abs/Ex?", position, P */ setFont(f1); int w = (int)getTextWidth(a1.c_str(), -1); if (!a2.empty()) { setFont(f2); w = std::max(w, (int)getTextWidth(a2.c_str(), -1)); }
                    if (!a3.empty()) { setFont(f2); w = std::max(w, (int)getTextWidth(a3.c_str(), -1)); }   // (0.19.2) the strength: a 3rd line, same font as the level
                    wyi::Want wt; wt.candle = (int)C.size() - 1; wt.side = wyi::sideOf(m); wt.w = w + 2 * wyi::PAD_X; wt.h = wyi::LINE1_H + (a2.empty() ? 0 : wyi::LINE2_H) + (a3.empty() ? 0 : wyi::LINE2_H); W.push_back(wt); WM.push_back(&m); l1.push_back(a1); l2.push_back(a2); l3.push_back(a3); } }
            if (TD_ON_CANDLE) {   // (0.44.2, Rassul 14:24 CT "add the dots only to the range bar instead of the candle") off; (0.44.0, 12:39 CT "put the cyan dot ... in the candle in the middle") the thrust dot: cyan, in the middle of the candle's body
                const COLOR TD_COL = (COLOR)0x0022D3EE;   // cyan #22D3EE (0x00RRGGBB, as C_GREEN)
                const int rr = std::max(2, std::min(4, dx * 32 / 100 + 1));
                for (size_t q = 0; q < C.size(); ++q) { const int i = barOf[q]; const auto it = s.iMarks.find((long long)times[i]); if (it == s.iMarks.end()) continue;
                    bool has = false; for (const wyi::M& m : it->second) if (m.code == 'D') has = true; if (!has) continue;
                    const int ym = (int)getVerticalDrawPosition((float)(((double)op[i] + (double)cl[i]) / 2.0)); const int xm = C[q].x;
                    setPen(TD_COL, 1, P_SOLID); CBRUSH bb(TD_COL, PAT_SOLID); bb.set(); RCT o; o.set((short)(xm - rr), (short)(ym - rr), (short)(xm + rr + 1), (short)(ym + rr + 1)); o.drawOval(DRAW_OPAQUE); } }
            if (W.empty()) return RTX_OK;
            // (0.19.0, Rassul 10:51 CT "remember placement of other signals like cmx so you have to coordinate everything") the BO indicator's letters
            // as drawn (SignalBoard 'L': candle, side, px from the extreme to the letter's outer edge) are taken boxes: our tags go around them
            std::vector<wyi::Box> taken; std::set<int> cobRev;
            try { const char* sy = getSymbol(); const char* chl = getChartLabel(); std::vector<sb::Ev> ev;
                // (0.19.1, Rassul 11:13 CT "ok": lsZzoComboMarks 'Z' (SR / CB35 / CB99) and lsCobSignal 'K' (Cob..., Lvp, Rev) publish their labels as drawn too)
                for (const char kind : { 'L', 'Z', 'K', 'S' }) { ev.clear();   // (0.65.2) + 'S' lsSweepCobZig's ratios / Lvp / Pb / Rly badges as drawn
                if (sb::readAll(kind, sy ? sy : "", getSecondsPerBar(), chl ? chl : "", rmSteadyMs(), ev) && !ev.empty()) {
                    std::map<long long, size_t> at; for (size_t q = 0; q < barOf.size(); ++q) { struct tm m; std::memset(&m, 0, sizeof m); if (!getLocaltime((RTDATE)times[barOf[q]], &m)) continue;
                        at[wyi::civilDays(m.tm_year + 1900, (unsigned)(m.tm_mon + 1), (unsigned)m.tm_mday) * 86400LL + m.tm_hour * 3600 + m.tm_min * 60 + m.tm_sec] = q; }
                    for (const sb::Ev& x : ev) { const auto it = at.find(x.bar); if (it == at.end() || !(x.val > 0) || x.val > 400) continue; const wyi::Candle& cd = C[it->second];
                        if (kind == 'K' && x.flag == 7) cobRev.insert((int)it->second);   // (0.20.0) a Cob Rev on this candle: one Rev per candle
                        wyi::Box b; sb::tagBox(x, cd.x, cd.yHigh, cd.yLow, b.l, b.t, b.r, b.b); taken.push_back(b); } } } } catch (...) {}
            if (!cobRev.empty()) {   // (0.20.0, Rassul 16:03 CT "thats fine") a Tst Rev on a candle where lsCobSignal drew its Rev is not drawn again
                std::vector<wyi::Want> W2; std::vector<const wyi::M*> WM2; std::vector<std::string> a1, a2, a3;
                for (size_t k = 0; k < W.size(); ++k) { if (WM[k]->code == 'R' && cobRev.count(W[k].candle)) continue; W2.push_back(W[k]); WM2.push_back(WM[k]); a1.push_back(l1[k]); a2.push_back(l2[k]); a3.push_back(l3[k]); }
                W.swap(W2); WM.swap(WM2); l1.swap(a1); l2.swap(a2); l3.swap(a3); }
            std::vector<int> zturn;   // (0.65.2) the ZigZag pivot bars (chart index), for one Bk per wave
            try {   // (0.56.1) the ZigZag values of lsSweepCobZig stand right under a pivot low / over a pivot high (4 px off, one text line): taken, so
                    // no tag is drawn on top of them. The same 3-bar High / Low ZigZag (a leg turns when a candle takes out the 3 before it), from 300
                    // candles before the view; the live leg's extreme too (it carries the live value).
                const int z0 = std::max(0, v0 - 300), zN = (int)count - 1 - z0;   // closed candles z0 .. count - 2 = 0 .. zN - 1; zN = the forming one
                if (zN > 8) {
                    std::vector<double> zh((size_t)zN + 1), zl((size_t)zN + 1); for (int j = 0; j <= zN; ++j) { zh[(size_t)j] = (double)hi[z0 + j]; zl[(size_t)j] = (double)lo[z0 + j]; }
                    auto zok = [&](int j) { return j >= 0 && j <= zN && std::isfinite(zh[(size_t)j]) && std::isfinite(zl[(size_t)j]); };
                    auto zbox = [&](int j, bool high) { const int bar = z0 + j; if (bar < v0 || bar > v1 || !zok(j)) return; PNT p; p.set(bar, 0.0f, kBarCenter);
                        const int y = (int)getVerticalDrawPosition((float)(high ? zh[(size_t)j] : zl[(size_t)j])); wyi::Box b; b.l = (int)p.h - 18; b.r = (int)p.h + 18;
                        if (high) { b.b = y - 2; b.t = y - 20; } else { b.t = y + 2; b.b = y + 20; } b.ok = true; taken.push_back(b); };
                    int d = 0, ext = 0; bool fin = true; for (int j = 0; j <= zN && fin; ++j) fin = zok(j);
                    if (fin) {   // lsSweepCobZig's own steps (SweepCobLogic.h Engine::add, REV_BARS 3) on the closed candles
                        for (int j = 1; j < zN; ++j) {
                            if (j == 1) { d = zh[1] >= zh[0] ? 1 : -1; ext = 0; }
                            if (d > 0) { if (zh[(size_t)j] > zh[(size_t)ext]) ext = j;
                                else if (j >= 3 && j != ext) { const double m = std::min(zl[(size_t)j - 1], std::min(zl[(size_t)j - 2], zl[(size_t)j - 3])); if (zl[(size_t)j] < m) { zbox(ext, true); zturn.push_back(z0 + ext); ext = j; d = -1; } } }
                            else { if (zl[(size_t)j] < zl[(size_t)ext]) ext = j;
                                else if (j >= 3 && j != ext) { const double m = std::max(zh[(size_t)j - 1], std::max(zh[(size_t)j - 2], zh[(size_t)j - 3])); if (zh[(size_t)j] > m) { zbox(ext, false); zturn.push_back(z0 + ext); ext = j; d = 1; } } } }
                        if (d != 0) { int e2 = ext; if (d > 0 ? zh[(size_t)zN] > zh[(size_t)e2] : zl[(size_t)zN] < zl[(size_t)e2]) e2 = zN;   // the live leg's extreme (the forming candle too)
                            zbox(e2, d > 0); } } } } catch (...) {}
            if (RM_ONE_BK && !zturn.empty()) {   // (0.65.2, Rassul 2026-12-02 08:00 CT "keep only one BK per wave") the first Bk of each ZigZag wave and side is drawn
                std::set<std::pair<long, int> > seen; std::vector<wyi::Want> W2; std::vector<const wyi::M*> WM2; std::vector<std::string> a1, a2, a3;
                for (size_t k = 0; k < W.size(); ++k) { if (WM[k]->code == 'B') { const int bar = barOf[(size_t)W[k].candle];
                        const long wave = (long)(std::lower_bound(zturn.begin(), zturn.end(), bar) - zturn.begin());   // pivots before it = its wave
                        if (!seen.insert(std::make_pair(wave, WM[k]->dir)).second) continue; }
                    W2.push_back(W[k]); WM2.push_back(WM[k]); a1.push_back(l1[k]); a2.push_back(l2[k]); a3.push_back(l3[k]); }
                W.swap(W2); WM.swap(WM2); l1.swap(a1); l2.swap(a2); l3.swap(a3); }
            const std::vector<wyi::Box> P = wyi::layout(C, W, (int)pane.top, (int)pane.bottom, xLast, taken);
            double rmTick_ = (double)getProperty(SYM_TICKINCR); if (!std::isfinite(rmTick_) || rmTick_ <= 0 || rmTick_ >= 1000) rmTick_ = 0;   // the only tick source
            for (size_t k = 0; k < W.size(); ++k) { const wyi::Box& g = P[k]; if (!g.ok) continue; const wyi::M& m = *WM[k];
                const COLOR col = m.dir > 0 ? rvh::C_GREEN : rvh::C_RED;
                const bool plain = wyi::plainOf(m) || m.code == 'a';   // (0.62.0) the sequence A / E: a plain coloured letter, as in the pane   // (0.20.0) FT = a plain coloured letter; every other mark a badge (black text)
                if (!plain) { RCT r; r.set(rvh::coord(g.l), rvh::coord(g.t), rvh::coord(g.r), rvh::coord(g.b)); r.draw(0, col, col, DRAW_OPAQUE, PAT_SOLID); }
                setTextColor(plain ? col : rvh::C_TAG_TEXT); setFont(f1); RCT t1; t1.set(rvh::coord(g.l), rvh::coord(g.t), rvh::coord(g.r), rvh::coord(g.t + wyi::LINE1_H)); t1.drawText(l1[k].c_str(), true, false);
                int yNext = g.t + wyi::LINE1_H - 1;
                if (!l2[k].empty()) { setFont(f2); RCT t2; t2.set(rvh::coord(g.l), rvh::coord(yNext), rvh::coord(g.r), rvh::coord(yNext + wyi::LINE2_H)); t2.drawText(l2[k].c_str(), true, false); yNext += wyi::LINE2_H; }
                if (!l3[k].empty()) { setFont(f2); RCT t3; t3.set(rvh::coord(g.l), rvh::coord(yNext), rvh::coord(g.r), rvh::coord(std::min((int)g.b, yNext + wyi::LINE2_H))); t3.drawText(l3[k].c_str(), true, false); }   // (0.19.2) the strength
                if (m.code == 'I') ++s.iDrawn;
                if (m.px > 0 && rmTick_ > 0) {   // the level: a short dashed line from 1.5 candles left to 2.5 candles right of the candle
                    const int y = (int)getVerticalDrawPosition((float)((double)m.px * rmTick_)); if (y <= (int)pane.top || y >= (int)pane.bottom) continue;
                    const int x = C[(size_t)W[k].candle].x; const int xa = std::max((int)pane.left, x - dx * 3 / 2), xb = std::min(xLast, x + dx * 5 / 2);
                    setPen(rvh::C_LEVEL, 1, P_DASH); PNT a; a.set(0, 0.0f); a.h = rvh::coord(xa); a.v = rvh::coord(y); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = rvh::coord(xb); b.v = rvh::coord(y); b.drawLineTo(); } }
        } catch (...) {}
        return RTX_OK;
    }
};
int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::done(void)    { return RTX_OK; }
int cppExtension::destroy(void) { static_cast<RevReadMarks*>(this)->slot_.release(this); return RTX_OK; }
int cppExtension::setup(void)   { return RTX_OK; }   // (0.18.2) no settings window
int cppExtension::calc(int)     { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); try { static_cast<RevReadMarks*>(this)->pump(); } catch (...) {} return RTX_OK; }

extern "C" cppExtension* CreateExtension(void) {
    RevReadMarks* p = new RevReadMarks();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | INSTRUMENT_SCALE | NO_UI);
    p->setDescription("LRA Reversal Read marks 0.21.2 - Bk / Sw / I / Cx on the candles with their level and strength (I under a bullish candle, over a bearish one; a Sw candle shows only the Sw), and after a Bk its FT, Tst (level + A+E / E / A!) and Rev (+ strength); green = bullish, red = bearish. Needs the Reversal Read pane on the same chart. No settings.");
    rvh::stamp(p);   // RVS_VERSION
    return p;
}
#endif
