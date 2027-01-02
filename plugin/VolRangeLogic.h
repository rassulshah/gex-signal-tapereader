// VolRangeLogic.h (1.0.0, 2026-11-15) - SDK-free logic of lsVolRead / lsRangeRead (VolRead.cpp, RangeRead.cpp): Rassul's "little reader
// for the volume and range" (2026-11-14 21:58 CT "BVG , biggest green bar volume in x many green bars, BVR, biggest red bar volume in x many
// red bars , BV which is the biggest volume in x consecutive bars. and BVMax which is the max number of all three. i will use bvmax to
// display on top of the green or red bars when it is a high number"; 21:59 "put the max stat on top then Bv then BV green annd then BVR";
// 2026-11-15 16:07 "i also want to implement the new volume and range indicators that you are showing in the mockup", 17:06 "go build").
//   value   VOLUME pane: the bar's volume.  RANGE pane: high - low in ticks.
//   colour  green = close >= open, red = close < open.
//   BV / BR   = how many bars in a row before this one had a SMALLER value (the count stops at the first bar as big or bigger).
//   BVG / BRG = the same count over GREEN bars only (for a green bar);  BVR / BRR over RED bars only (for a red bar).
//   Max       = the larger of the two. Counts stop at 99 ("99+").
//   On the bars: the Max number over every CLOSED bar whose Max is 20 or more (decided at the bar's close, never repainted).
//   Read box (left of the pane): title, Max, BV, BVG, BVR for the last CLOSED bar; the other colour's row shows "-".
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <array>
#include "VRRead.h"           // (1.4.0) the pane reads: verdict / candle / two behaviours + the numbers (SDK-free, tests_volrange/t_vrread)
#include "SplitText.h"        // (1.5.0) the split read: verdict + plain-English sentences left, numbers right (SDK-free)
#include "RangeRLogic.h"     // (1.27.3) the Range Read R - shared with Price Wave (SweepCobLogic 1.92.0)
#include "HtfSr.h"          // (1.3.0) the 3-hour R1 / R2 / S1 / S2 walk (SDK-free; = lsLimitProfile / lsCobSignal)

namespace vrr {

static const char* const VERSION = "1.40.1";   // 1.40.1 (Rassul 2027-01-01 19:18 CT "remove the rule about the poc") RangeRLogic 1.11.0; the status line no longer names the POC
// was static const char* const VERSION = "1.40.0";   // 1.40.0 (Rassul 2026-12-30 10:53 CT "the volume and range strip , we are highlighting only the reversals but lets also highlight the breaks"): Engine::stripMark = pivot related, or a break candle of Price Wave (brB)
// was static const char* const VERSION = "1.39.0";   // 1.39.0 (Rassul 2026-12-30 07:32 CT "only color the strip values for range and volume that are pivot related so i can see which ones may be creating the reversal", 07:34 "if it is a green bar, it needs to have its low below the high of dnpivot"): Engine::stripPivot; every other number is grey
// was static const char* const VERSION = "1.38.0";   // 1.38.0 (Rassul 2026-12-27 21:32 CT "then lets add above a mid range close"): RangeRLogic 1.9.0 - a coloured bar closes past the middle of its candle; (21:35 CT "update from VolTh to VolInc and Thrust to the ratio we use , so both reflect the strips at the bottom of their pane") the box's first row = the strip's own number: VolInc = volume / the candle before's, Thrust = range / ATR 8 of the candle before
// was static const char* const VERSION = "1.37.0";   // 1.37.0 (Rassul 2026-12-27 10:23 CT "the strips are on top but i want to move them to the bottom") the strip along the bottom of the Volume and the Range pane, the bars stand on it
// was static const char* const VERSION = "1.36.0";   // 1.36.0 (Rassul 2026-12-26 12:13 CT "remove any painted trigger code, remove the blue dot or any dot code", "we have our trigger already so we dont need any other trigger"): no dot on a bar any more, code and all (the Rly / Cob gate, the Price Wave Rev list, the thrust dots of the price chart's file)
// was static const char* const VERSION = "1.35.0";   // (1.35.0, Rassul 2026-12-26 11:19 - 11:20 CT) RangeRLogic 1.8.0: a bar whose POC is not loaded is not coloured
// was static const char* const VERSION = "1.34.0";   // (1.34.0, Rassul 2026-12-26 11:00 CT) RangeRLogic 1.7.0: a coloured bar is within 1 x ATR 8 of its pivot
// was static const char* const VERSION = "1.33.1";   // (1.33.1, Rassul 2026-12-26 10:54 CT "fix the badges", his gold screenshot): the strip's numbers and the counts over the bars are drawn centred (Prim::ctr) - IRT puts a gap of about 4 px before a text that is not, so the numbers slid right and were cut by their box - and the strip's numbers 1 px higher, in the middle of the box
// was static const char* const VERSION = "1.33.0";   // (1.33.0, Rassul 2026-12-26 10:00 CT "instead of coloring a bar with an R , we will color a range bar green when it has a badge on price and volume and its low is below a dnpivot high and close above its poc or red when its vice versa", 10:02 "the bar indicates demand (or supply )coming from a pullback", 10:03 "also only 1 green bar per pivot", range_bar_new_color_fit.html): RangeRLogic 1.6.0; no R letter; a coloured bar's read says "Demand / Supply on the pullback"
// was static const char* const VERSION = "1.32.0";   // (1.32.0, Rassul 2026-12-26 09:06 CT "on the vol indicator, create a strip on top that indicates the vol increalse vo/vo.1  with one decimal like 1.2", 09:07 "add as strop on top of range that takes the current range and divides it by the atr  also", 09:19 "make the font smaller", 09:20 / 09:21 "badge it if it is 1.2 or more" (both), volume_range_strips_both_fit.html): the strip on top of both panes
// was static const char* const VERSION = "1.31.0";   // (1.31.0, Rassul 2026-12-25 "get rid of the two atr lines", 2026-12-26 08:53 CT "did you remove the two atr lines from the range , the blue and white lines"): the Range pane no longer draws the ATR 3 / ATR 8 lines and their two values; the bars, their colours and the R are unchanged
// was static const char* const VERSION = "1.30.0";   // (1.30.0, Rassul 2026-12-18 11:39 CT "i want to add 1 more thing about the universal trigger .. for bullish , price needs to close above the poc of the candle and vice versa for bearish", 12:1x "Skip the POC check" when not loaded, "Read it themselves"): the Range pane's R = RangeRLogic 1.2.0 - green R also closes at least a tick above the candle's own volume POC, red R below it; Engine::cpocAt (lsRangeRead reads IRT's candle POC, the last 2000 3-minute / 120 3-hour candles; not loaded = skipped)
// was static const char* const VERSION = "1.29.0";   // (1.29.0, Rassul 2026-12-18 09:55-10:01 CT "the trigger looks for expansion after contraction from a pivot and confirms with a strong close", "we will use this as a universal trigger") no change here: the Range pane's R is RangeRLogic 1.1.0 (contraction may be a smaller candle before)
// was static const char* const VERSION = "1.28.0";   // (1.28.0, Rassul 2026-12-17 21:52-22:00 CT "i want the volume bars to only be colored when ther is a pivot or within 2 bars and meets the volume thresholds and only then have the BV max number", "i am trying to color the stop run bar", "only color 99+ bars", stop-run-volume-bars-mockup.html, "build"): the Volume pane colours only the stop-run bar of each ZigZag pivot (the pivot candle or one of the 2 before it, BVMax 99+, the biggest volume) and (22:02 "color the stop run bars too") Price Wave's SR / SRc candles (LRA_SRT_), in the candle's colour (22:06 "the color should match the bar color"), its BVMax on it; every other bar grey, no number, no letter. The Range pane is unchanged
// was static const char* const VERSION = "1.27.4";   // (1.27.4, Rassul 2026-12-12 18:18 CT "on the range , remove the breakout B , we will only look for R reversals"): B_ON false - no B bar (colour or letter); only the R
// was static const char* const VERSION = "1.27.3";   // (1.27.3, Rassul 2026-12-12 17:18 CT "require Price Waves R to have Range reads R", 17:24 "for green, require a close above prior bar high and vice versa for red"): the R (ATRs, ZigZag, range test, 4 candles, 1 ATR 8, one per pivot) moved to RangeRLogic.h, the one copy Price Wave 1.92.0 uses too (Engine is an rgr::State); a green R also closes above the prior candle's high (red: below its low)
// was static const char* const VERSION = "1.27.2";   // (1.27.2, Rassul 2026-12-12 17:09 CT "it has to occur within 4 bars including the pivot" - HG Dec 11 11:06 AM was 4 candles after the 10:54 pivot): an R is the pivot candle or one of the 3 after it (R_MAX_BARS 4 -> 3)
// was static const char* const VERSION = "1.27.1";   // (1.27.1, Rassul 2026-12-12 16:00 CT "the reversal needs to be within 4 bars and the low cannot be higher than 1 atr of the pivot low", 16:11 "i'll go with your recommendaiton" = ATR 8): an R is the pivot candle or one of the 4 after it, its low at most 1 x ATR 8 above the pivot low (red: its high at most 1 x ATR 8 under the pivot high) - R_MAX_BARS, R_MAX_ATR
// was static const char* const VERSION = "1.27.0";   // (1.27.0, Rassul 2026-12-12 12:51-13:22 CT "change the range inciator back to being the range from high to lo and being gray bars. add to averages on it  Exponential ATR 3 period and Exponential ATR 8 period", "use a white line for the 8 period", "if the short term is below the white line , color it dark gray", "color the gray bar green when the bar is above the 3 and 3 is above the 8 and the 3 was below the 8 before that  and the bar low is less than the dnpivot high", "the candle also has to be green", "the range should be bigger than the prior range", "now do  for the red bars also", "also color for bars that meet conditions that are breakout or breakdown bars", "its basically the logic of the breakout bar that we already have", "for the breakout bars , add a B on top of the bar and and R for the reversal bars", "from the pivot you can have at most 1 reversal bar and 1 breakout bar", "the infobox stays as it is today", "build"; mockup 5DavYbAN7hT3sL2bYCFucF v15): the Range pane bars grey again; ATR 3 / ATR 8 lines; R / B bars in green / red (rangeTest, rAt, bAt)
// was static const char* const VERSION = "1.26.0";   // (1.26.0, Rassul 2026-12-11 10:20 CT "make the reversal read bars same color as the candles" -> "Range Read pane"): every Range pane bar in its candle's colour (green up, red down); letters and dots unchanged
// was static const char* const VERSION = "1.25.0";   // (1.25.0, Rassul 2026-12-08 CT "dont color the bars in the range indicator.."): every Range pane bar is grey; letters and dots unchanged
// was static const char* const VERSION = "1.24.0";   // (1.24.0, Rassul 2026-12-07 10:01 CT "i want to only highlight volume bars that have at least a BV max of 50"): in the Volume pane a bar is coloured (and lettered) only when its BVMax is 50+ (VOL_HL_MIN); a marked bar under 50 is grey. The Range pane is unchanged
// was static const char* const VERSION = "1.23.0";   // (1.23.0, Rassul 2026-12-06 19:35 CT "get rid of the CX badge"): a Cx bar is drawn as a plain bar - no Cx letter, no colour (SHOW_CX); still read from the price chart's marks and counted
// was static const char* const VERSION = "1.22.0";   // (1.22.0, Rassul 2026-12-04 07:24-07:25 CT "you should also be looking for the dots right after a wave is a pb or a tst", "go to all"): the Range dot is shown ONLY on the Price Wave Rev candles (lsSweepCobZig LRA_REV_: the first thrust candle after a Pb / Tst), in its side's colour - "the dot should only be displayed after a tst or a pb" (07:26)
// was static const char* const VERSION = "1.21.0";   // (1.21.0, Rassul 2026-12-02 14:37-14:40 CT "get rid of the BK", "go"): a Bk bar is drawn as a plain bar - no Bk letter, no colour, no 10+ number (SHOW_BK); still decided and counted
static const bool SHOW_BK = false;
static const bool SHOW_CX = false;   // (1.23.0)
// was static const char* const VERSION = "1.20.0";   // (1.20.0, Rassul 2026-12-02 14:15 CT) the thrust dot only after a same-side Price Wave Rly / Cob that still holds; bearish = red (dotAfterRly)
// was VERSION = "1.19.0";   // (1.19.0, Rassul 2026-11-27 12:38-12:44 CT) the cyan thrust dot (the price chart's "TD" lines) in the middle of its Range bar
// was static const char* const VERSION = "1.18.1";   // (1.18.1, Rassul 2026-11-27 11:49 CT "the box should always be on the right") scrolled back: the read sits right of the last VISIBLE candle (host); no room there: the small box at the pane's right edge (was the left edge)
// was static const char* const VERSION = "1.18.0";   // (1.18.0, Rassul 2026-11-27 11:03-11:11 CT, Thrust-mockup.html, "build") + Thrust / PIC on the Range read, VolTH / Change on the Volume read (14 candles), gold, above BRMax / BVMax
// was static const char* const VERSION = "1.17.0";   // (1.17.0, Rassul 2026-11-27 09:50-10:00 CT "consolidate AR and Vob (t) into a new BI (Break In) signal") the price chart's BI ("t|BI|dir|lv|px|st") is marked "BI" on BOTH panes (in the AR's place, first after CB); the file's Sw (VOB / VOT) and AR lines are no longer marked
// was static const char* const VERSION = "1.16.0";   // (1.16.0, Rassul 2026-11-25 14:28-14:29 CT "relabel sweep to VOB (volume off the bottom) and VOT (Volume off the top)") the Sw code over a bar shows as VOB (bullish) / VOT (bearish)
// was static const char* const VERSION = "1.15.0";   // (1.15.0, Rassul 2026-11-24 21:23-22:39 CT "everything else is a go" on reads-conclude-mockup.html v30) the Volume read concludes: title = the overall call of the three panes (lsTurn vread + lsRevRead bsv files), effort vs result with price agreement, large orders, who led, sliced / pulled (VRRead 1.6.0)
// was static const char* const VERSION = "1.14.0";   // (1.14.0, Rassul 2026-11-24 20:46 / 20:54) the Volume read: a grey column with the volume-model question of each line (VRRead 1.5.0); full questions when the read has room, short ones when narrow, none under 150 px
// was static const char* const VERSION = "1.13.0";   // (1.13.0, Rassul 2026-11-24 20:00 CT "Go") the Volume read's biggest orders with their Big Lot tier (VRRead 1.4.0, BigTier.h): Engine.mkt, Ctx.mkt / rth
// was static const char* const VERSION = "1.12.0";   // (1.12.0, Rassul 2026-11-24 19:44 CT "Go" on panes-read-mockup.html) the Volume read = how much / the biggest orders and sweeps / icebergs / a neutral note, no Bullish / Bearish verdict (VRRead 1.3.0 volPlain); bars and the Range read unchanged
// was static const char* const VERSION = "1.11.0";   // (1.11.0, Rassul 2026-11-23 09:25-09:34 CT "i want you to implement the AR which is an automatic rally bar that occurs after a cx ... has a BRMax of at least 10", "the AR bar should also have a strength line", "go"; mockup ar-mockup.html): the Range pane shows AR on the candle the price chart marked AR (the AR lines of the same marks file, lsRevRead 0.23.0), with its number from 10 up like a Bk / Sw bar; the Volume pane shows no AR (it is a range bar); a Bk / Sw on the same candle keeps the label   // was "1.10.0";   // (1.10.0, Rassul 2026-11-23 07:26 CT "are the rules for the cx badge and the cx label on the volume different", 07:32 "go with badge for both", 07:33 "why is cx on the range ?"; mockup cx-badge-label-mockup.html): the Volume pane no longer works out Cx itself - it shows Cx exactly on the candles the price chart marked (the Cx lines of lsRevRead's wy-<MKT>-<secs>.txt, as Bk / Sw since 1.8.0), so badge and label can never disagree; no file = no Cx. The Range pane shows no Cx at all (Cx = climactic VOLUME; its own "biggest range at a pivot" carried the same letters). The pane's own pivot rule is gone (it passed a candle that was only the biggest of its own colour in 20+: NQ 2026-11-23 6:21 AM "Cx 31" without a badge, 6:48 AM "Cx 41" where the badge sat on 6:45). The Max numbers, Bk / Sw, CB / SR / Ct, the bars' colours and the read are unchanged; the read's "Climax volume at the high / low" sentence follows the file's Cx too (Volume pane)   // was "1.9.0";   // (1.9.0, Rassul 2026-11-19 18:31-18:35 CT "those info boxes for the range and vol are missing. add them back", "ok but color so it looks nice. build"): the numbers (Max / consecutive / green / red) back next to the 3-line read, coloured (grey labels, the Max gold from 10, green / red rows); dropped when there is no room   // was "1.8.0";   // (1.8.0, Rassul 2026-11-19 18:18 CT "ok" + 18:19 "switch to 10": the panes no longer work out Bk / Sw themselves - they show Bk / Sw exactly on the candles the price chart marked them (lsRevRead's wy-<MKT>-<secs>.txt, the same file lsRevReadMarks draws from), so the panes and the price chart can never disagree; no file = no Bk / Sw. A Bk / Sw bar shows its Max count from 10 up (other bars: from 20 up as before). A Bk / Sw wins over an SR on the same bar)   // was "1.7.0"   // (1.7.0, Rassul 2026-11-19 16:54-16:58 CT "1. ok": the panes' Bk / Sw on the price chart's rules (LevelMarks 1.3.0): a Bk bar's range >= the prior bar's and range or volume up (the BO candle rule); a Sw bar is green for a swept low, red for a swept high; DPoc / WPoc / Open are not levels)
// was VERSION = "1.6.0";   // (1.6.0, 2026-11-17 21:17 CT) the read = 3 plain lines (who is winning / why / what to watch, VRRead.h 1.2.0 toPlain), no numbers table   // was "1.5.3"   // (1.5.3, 2026-11-17 14:25 CT) the verdict starts with the candle time ("2:21 PM Quiet", "Now" for the forming candle)   // was "1.5.2"   // (1.5.2, his 11:18 CT screenshot) the verdict wraps; tick decimals fixed (HG 0.011000 -> 0.0110); range size words; reason names   // was "1.5.1"   // (1.5.1, 2026-11-17 09:32 CT screenshot: the mouse right of the last candle reads the last closed candle; the sentences behind the verdict first)   // was "1.5.0"   // (1.5.0, 2026-11-17 Rassul 08:35-08:44 CT: the split read - verdict + plain-English sentences on the left, the numbers on the right)   // was "1.4.0"   // (1.4.0, 2026-11-17 Rassul 06:54-07:02 CT: the pane reads right of the last candle - verdict / candle / two behaviours + the numbers, for the candle under the mouse; Volume looks inside the candle through lsBookFlow's record; VRRead.h)   // was "1.3.5";   // (1.3.5, 2026-11-16 21:17 CT Rassul "lets not color the volume or range based on just being a rev bar . volume and range should only be colored because the volume or range is significaant": the Rev mark is gone)   // was "1.3.4";   // (1.3.4, 2026-11-16 21:13 CT Rassul "use Cx instead of P, to represent climactic volume or a minor climax": the pivot mark reads Cx)   // was "1.3.3";   // (1.3.3, 2026-11-16 12:53 CT Rassul "the color of the bars must match the color of the bars": a marked bar is drawn in its candle's colour - a red candle is red even when its mark is bullish)   // was "1.3.2";   // (1.3.2, 2026-11-16 12:52 CT Rassul "dont keep the range and volume versions in the box. we have limited verstical space": the read box has no title row - its four rows only)   // was "1.3.1";   // (1.3.1, 2026-11-16 10:58 CT: the read box sits right of the last candle when there is room; the bars then use the whole pane)   // was "1.3.0";   // (1.3.0, 2026-11-16 05:55-06:18 CT Rassul "make sure to highlight it if it has a notable high value on a pivot as well as a reversal , and especially if it is a cob bar near the origin",
// "what about an increas on a break/sweep of a keylevel, vol level", "go", "if there is a bar that is big like biggest range or volume in 50+ , lets highlight it, this includes variants like biggest green or red";
// mockup Dr2SDbU3idUeUYD5c2KAVX) BOTH panes: bars grey, a marked bar green (bullish) / red (bearish) with ONE short code over it, by priority:
//   CB  the Cob bar near the origin (the Cob Reader's CB bar)                      colour = the Cob's side
//   SR  the stop-run bar into the Cob origin (the Cob Reader's SR bar)             colour = the Cob's side
//   Bk  a bar that CLOSES beyond a key / volume / 3-hour S-R level, biggest in 5+  colour = the break's direction
//   Sw  a bar that trades through such a level and closes back, biggest in 5+      colour = against the sweep (a swept high = red)
//   Rev a PB Rev / CoB pullback Rev bar (as 1.1.0, now in the Volume pane too)     colour = the Rev's side
//   Ct  after a Cob: a counter-colour bar bigger than every bar since the origin   colour = against the Cob
//   P   a ZigZag (3-bar High / Low) pivot bar - or the bar before it - biggest in 20+   pivot high = red, pivot low = green
//   (no code) a bar that is the biggest in 50+ bars (all bars or its own colour)   colour = the candle's;  Range only: BO >= 1.2 x ATR (as 1.1.0)
// Every mark is decided from closed bars and the records as they stood, and never changes afterwards.
// was "1.2.0";   // (1.2.0, 2026-11-16 05:49 CT Rassul "the values in the infobox should change as my mouse hovers on different bars in the pane": layout(..., pick) - the read box reads the bar under the mouse (pick = its index; the forming bar = the bar count), the last closed bar when the mouse is not in the pane)   // was "1.1.1";   // (1.1.1, 2026-11-15 independent review: lsBreakout's record files are found by lsBreakout's own file key (boMarket / boFileKey); an unreadable bar no longer inflates the ATR)   // was "1.1.0";   // (1.1.0, 2026-11-15 20:38-20:47 CT Rassul "for the range indicator , when there is a bo that has a range of 1.2*ATR or more as well
// as a pb rev bar ... i want it highlighted in green or red ddepending on whether it is bullish or bearish", "for PB rev do it whenever there is a rev signal also", mockup
// FNJNiY1fR9JBJsU18aZvg4 v2, "build") RANGE pane: bars grey; a BO / BD candle (lsBreakout's record) whose range is >= 1.2 x ATR(13) of the bar before, every PB Rev bar
// (lsBreakout's record) and every CoB pullback Rev bar (lsCobSignal's record) in green (bullish) / red (bearish). A Rev wins over a BO on the same bar. Volume pane unchanged.
static const double HL_ATR_X = 1.2; static const int HL_ATR_N = 13;
enum HlKind { HL_BO = 1, HL_PBREV = 2, HL_COBREV = 3 };
// (1.27.0) THE RANGE PANE (mockup 5DavYbAN7hT3sL2bYCFucF v15): grey bars (high - low); ATR 3 (cyan, dark grey while below ATR 8) and ATR 8 (white) =
// the exponential average of the true range over 3 / 8 candles (alpha 2 / (n + 1), seeded with the first true range), their values at the right end.
// A bar is coloured only when it passes the RANGE TEST - its range bigger than the bar before's and above ATR 3, ATR 3 above ATR 8 after being below it
// on the bar before - and it is
//   R green: a green candle (close > open) whose low is under the high of the latest DOWN pivot candle, within 4 candles counting the pivot (1.27.2) and its low
//            within 1 x ATR 8 of the pivot low (1.27.1; red: its high within 1 x ATR 8 of the pivot high), closing above the prior candle's high
//            (1.27.3; red: below its low);  R red: the mirror (red candle, high over the
//            low of the latest UP pivot candle). Pivots = Price Wave's 3-bar High / Low ZigZag, decided at the candle's close: in an up-leg the latest
//            down pivot is the leg's confirmed low and the latest up pivot is the leg's highest candle so far (the down-leg mirror) - never repainted.
//   B:       lsBreakout's BO (green) / BD (red) candle (its record) - OFF since 1.27.4 (B_ON): only the R.
// At most one R and one B per pivot (the first of each); a bar that is both shows B over R. The info box, the dots and the read are unchanged.
static const int EA_FAST = rgr::EA_FAST, EA_SLOW = rgr::EA_SLOW, ZZ_REV = rgr::ZZ_REV, SCAN_B = 1000;   // the ATR lengths; the ZigZag's 3 bars (swc REV_BARS) - (1.27.3) from RangeRLogic.h; bars looked back for an earlier B of the same pivot
static const bool B_ON = false;   // (1.27.4) the B bars (lsBreakout's BO / BD with the range test): off - "we will only look for R reversals"
static const int R_MAX_BARS = rgr::R_MAX_BARS; static const double R_MAX_ATR = rgr::R_MAX_ATR;   // (1.27.2) an R: within 4 candles INCLUDING the pivot candle = at most 3 after it (1.27.1 allowed 4 after); its low within 1 x ATR 8 (on the R candle) of the pivot low (red: its high within 1 x ATR 8 of the pivot high)
struct Hl { int dir = 0, kind = 0; };
inline std::vector<std::string> hlSplit(const std::string& l, char sep, size_t maxN) {
    std::vector<std::string> f; size_t p = 0;
    while (p <= l.size() && f.size() < maxN) { size_t q = l.find(sep, p); if (q == std::string::npos) q = l.size(); f.push_back(l.substr(p, q - p)); p = q + 1; }
    return f;
}
inline bool hlNum(const std::string& s, long long& v) { if (s.empty()) return false; char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return e && *e == 0; }
template <class F> inline void hlLines(const std::string& text, F fn) {
    size_t a = 0;
    while (a < text.size()) { size_t b = text.find('\n', a); if (b == std::string::npos) b = text.size(); std::string l = text.substr(a, b - a); a = b + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); fn(l); }
}
// "BBO|t|t0|dir|fired|..." (lsBreakout breakouts file): a FIRED breakout -> the BO candle t0 (chart time as IRT stamps it)
inline void parseBo(const std::string& text, std::map<long long, Hl>& out) {
    hlLines(text, [&](const std::string& l) {
        if (l.rfind("BBO|", 0) != 0) return;
        const std::vector<std::string> f = hlSplit(l, '|', 6); long long t0 = 0, d = 0;
        if (f.size() < 5 || f[4] != "1" || !hlNum(f[2], t0) || t0 <= 0 || !hlNum(f[3], d) || (d != 1 && d != -1)) return;
        if (!out.count(t0)) { Hl h; h.dir = (int)d; h.kind = HL_BO; out[t0] = h; }
    });
}
// "BRV|t_rev|side|..." (lsBreakout pb file): every PB Rev bar
inline void parsePbRev(const std::string& text, std::map<long long, Hl>& out) {
    hlLines(text, [&](const std::string& l) {
        if (l.rfind("BRV|", 0) != 0) return;
        const std::vector<std::string> f = hlSplit(l, '|', 4); long long t = 0, d = 0;
        if (f.size() < 3 || !hlNum(f[1], t) || t <= 0 || !hlNum(f[2], d) || (d != 1 && d != -1)) return;
        Hl h; h.dir = (int)d; h.kind = HL_PBREV; out[t] = h;
    });
}
// "REV,<bar end, local secs>,BULL|BEAR,..." (lsCobSignal record): every CoB pullback Rev bar, keyed by LOCAL seconds
inline void parseCobRev(const std::string& text, std::map<long long, Hl>& out) {
    hlLines(text, [&](const std::string& l) {
        if (l.rfind("REV,", 0) != 0) return;
        const std::vector<std::string> f = hlSplit(l, ',', 4); long long t = 0;
        if (f.size() < 3 || !hlNum(f[1], t) || t <= 0 || (f[2] != "BULL" && f[2] != "BEAR")) return;
        Hl h; h.dir = f[2] == "BULL" ? 1 : -1; h.kind = HL_COBREV; out[t] = h;
    });
}
static const int CAP = 99;          // counts are shown as "99+" from here
static const int VOL_HL_MIN = 50;   // (1.24.0) the Volume pane colours only bars with BVMax 50+ (1.28.0: not used - the stop-run bars below)
static const int SRV_BACK = 2;      // (1.28.0) the stop-run bar = the pivot candle or one of the SRV_BACK candles before it ...
static const int SRV_MIN = CAP;     // ... with BVMax 99+ (21:59 "only color 99+ bars"); the biggest volume of them
static const int SHOW_MIN = 20;     // the Max number goes on a bar from this count
static const int SHOW_MIN_LV = 10;  // (1.8.0, Rassul 18:19 CT "switch to 10") ... and on a Bk / Sw bar from this count
static const int LV_MIN = 5, PV_MIN = 20, BIG_MIN = 50, LV_COOL = 10, CT_BACK = 40, CT_FWD = 60;   // (1.3.0) the mark thresholds
enum MkCode { MK_NONE = 0, MK_BO, MK_BIG, MK_P, MK_CT, MK_REV, MK_AR, MK_SW, MK_BK, MK_SR, MK_CB };   // (1.11.0) MK_AR; MK_CB stays the last code (arrays are sized MK_CB + 1)
struct Mk { int code = 0, dir = 0; };
inline const char* mkText(int c) { switch (c) { case MK_P: return "Cx"; case MK_CT: return "Ct"; case MK_REV: return "Rev"; case MK_AR: return "BI"; case MK_SW: return "Sw"; case MK_BK: return "Bk"; case MK_SR: return "SR"; case MK_CB: return "CB"; default: return ""; } }
struct CobIt { long long t = 0, cbT = 0, srT = 0; int side = 0; };
inline long long lvFloorDiv(long long a, long long b) { long long q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }
inline long long lvCivil(long long y, unsigned m, unsigned d) { y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return era * 146097 + (long long)doe - 719468; }
inline long long sessionDay(long long localT) { return lvFloorDiv(localT + 7 * 3600 - 1, 86400); }       // the session starts 17:00 CT: its RTH date as civil days
inline bool lvNameOk(const std::string& name) {                                                          // not the prior-hour levels (they move every hour) and not a VWAP
    bool any = false; size_t a = 0;
    while (a <= name.size()) { size_t b = name.find('/', a); if (b == std::string::npos) b = name.size(); const std::string t = name.substr(a, b - a); a = b + 1;
        const bool skip = t.empty() || t == "PHH" || t == "PHL" || t == "PhrH" || t == "PhrL" || t.compare(0, 4, "VWAP") == 0 || t == "DPoc" || t == "WPoc" || t == "Open";   // (1.7.0) no POC / Open levels
        if (!skip) any = true; }
    return any;
}
inline bool lvPx(const std::string& s, double& v) { if (s.empty()) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == 0 && std::isfinite(v) && v > 0; }
// "YYYY-MM-DD|unix|name=px;name=px..." (lsLimitProfile's LRA-KeyLevels-<MKT>-hist.csv, one line per session)
inline void parseLvHist(const std::string& text, std::map<long long, std::vector<double>>& out) {
    hlLines(text, [&](const std::string& l) {
        const std::vector<std::string> f = hlSplit(l, '|', 4); if (f.size() != 3 || f[0].size() != 10 || f[0][4] != '-' || f[0][7] != '-') return;
        long long y = 0, m = 0, d = 0; if (!hlNum(f[0].substr(0, 4), y) || !hlNum(f[0].substr(5, 2), m) || !hlNum(f[0].substr(8, 2), d) || m < 1 || m > 12 || d < 1 || d > 31) return;
        std::vector<double> v;
        for (const std::string& kv : hlSplit(f[2], ';', 64)) { const size_t q = kv.find('='); double px = 0; if (q == std::string::npos || !lvNameOk(kv.substr(0, q)) || !lvPx(kv.substr(q + 1), px)) continue; v.push_back(px); }
        if (!v.empty()) out[lvCivil(y, (unsigned)m, (unsigned)d)] = v;
    });
}
// "KEYLV,1,<unix>" then "L|name|px|pivot" (lsLimitProfile's LRA-KeyLevels-<MKT>.csv, rewritten while its 3-min chart runs)
inline bool parseLvLive(const std::string& text, long long& at, std::vector<double>& out) {
    out.clear(); at = 0; bool head = false, bad = false;
    hlLines(text, [&](const std::string& l) {
        if (bad) return;
        if (!head) { if (l.compare(0, 8, "KEYLV,1,") != 0 || !hlNum(l.substr(8), at) || at <= 0) { bad = true; return; } head = true; return; }
        const std::vector<std::string> f = hlSplit(l, '|', 5); double px = 0; if (f.size() < 4 || f[0] != "L" || !lvNameOk(f[1]) || !lvPx(f[2], px)) return;
        out.push_back(px);
    });
    if (bad || !head) { out.clear(); return false; }
    return true;
}
// "CK,<t>,BULL|BEAR,...,CB <t> <rank>,SR <t>" (the Cob Reader pane's status, lsZzoCombo 3.0.0 / CobCheck.h)
inline void parseCk(const std::string& text, std::vector<CobIt>& out) {
    hlLines(text, [&](const std::string& l) {
        if (l.rfind("CK,", 0) != 0) return;
        const std::vector<std::string> f = hlSplit(l, ',', 4); CobIt x; if (f.size() < 3 || !hlNum(f[1], x.t) || x.t <= 0 || (f[2] != "BULL" && f[2] != "BEAR")) return;
        x.side = f[2] == "BULL" ? 1 : -1;
        const size_t c = l.rfind(",CB "), r = l.rfind(",SR "); if (c == std::string::npos || r == std::string::npos || r < c) return;
        char* e = nullptr; x.cbT = std::strtoll(l.c_str() + c + 4, &e, 10); if (!e || *e != ' ') return;
        x.srT = std::strtoll(l.c_str() + r + 4, &e, 10); if (!e || *e != 0 || x.cbT < 0 || x.srT < 0) return;
        out.push_back(x);
    });
}
// (1.8.0) "t|Bk|dir|lv|px|st" / "t|Sw|dir|..." (lsRevRead 0.20.0 wy-<MKT>-<secs>.txt): the price chart's Bk / Sw candles by chart time; every other line ignored
// (1.10.0) + "t|Cx|dir|lv|px|" (lv may be empty): the price chart's Cx candles (MK_P; dir +1 = at a pivot low, -1 = at a pivot high). The price chart puts ONE of
// Sw / Bk / Cx on a candle; should a file ever carry two, a Bk / Sw is never replaced by a Cx. Returns the number of Bk / Sw lines (as before); Cx lines are not counted in it.
// (1.11.0) + "t|AR|dir||0|st": the price chart's AR candles go to *ar (candle -> +1 green / -1 red) when it is given - kept apart from out because an AR may share its
// candle with a Bk / Sw / Cx; not counted either.
inline int parseWy(const std::string& text, std::map<long long, Mk>& out, std::map<long long, int>* ar = nullptr) {
    if (text.compare(0, 5, "WY|1|") != 0) return -1;
    int n = 0;
    hlLines(text, [&](const std::string& l) {
        const std::vector<std::string> f = hlSplit(l, '|', 4); long long t = 0, d = 0;
        if (f.size() >= 2 && (f[1] == "Sw" || f[1] == "AR")) return;   // (1.17.0) VOB / VOT and AR: replaced by the BI
        if (f.size() >= 2 && f[1] == "TD") return;   // (1.36.0) a thrust dot line of an old file: not used
        const bool cx = f.size() >= 2 && f[1] == "Cx", isAr = f.size() >= 2 && f[1] == "BI";   // (1.17.0) the BI takes the AR's slot
        if (f.size() < 3 || (f[1] != "Bk" && f[1] != "Sw" && !cx && !isAr) || !hlNum(f[0], t) || t <= 0 || !hlNum(f[2], d) || (d != 1 && d != -1)) return;
        if (isAr) { if (ar) (*ar)[t] = (int)d; return; }
        if (cx) { if (!out.count(t)) { Mk m; m.code = MK_P; m.dir = (int)d; out[t] = m; } return; }
        Mk m; m.code = f[1] == "Bk" ? MK_BK : MK_SW; m.dir = (int)d; out[t] = m; ++n;
    });
    return n;
}
static const bool LV_FROM_WY = true;   // (1.8.0)
static const bool CX_FROM_WY = true;   // (1.10.0) the Volume pane's Cx = the price chart's Cx (the same file); the Range pane has none
static const int LOOK = 1500;       // bars looked back at most (a count can only reach CAP)
enum Mode { VOL = 0, RANGE = 1 };

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0, v = 0; };
struct Stat { int all = 0, same = 0; bool green = false; int mx() const { return std::max(all, same); } };
inline std::string fm(int n) { return n >= CAP ? std::string("99+") : std::to_string(n); }

// (1.1.1) lsBreakout's record file name parts, the same rules as BreakoutLogic.h bko::recFileKey / bko::recMarket (tests_volrange compares them)
inline std::string boFileKey(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size() && out.size() < 24; ++i) { const unsigned char c = (unsigned char)s[i];
        out.push_back((std::isalnum(c) || c == '-' || c == '_') ? (char)std::toupper(c) : '_'); }
    return out.empty() ? "UNKNOWN" : out;
}
inline std::string boMarket(std::string r) {
    for (size_t i = 0; i < r.size(); ++i) r[i] = (char)std::toupper((unsigned char)r[i]);
    const auto has = [&r](const char* p) { return r.find(p) != std::string::npos; };
    if (has("NQ")) return "NQ";
    if (has("GC")) return "GC";
    if (has("CL") || r == "QM") return "CL";
    if (has("HG") || has("CP")) return "HG";
    if (has("NG") || r == "QG") return "NG";
    if (has("EU") || has("6E") || has("E6")) return "EU";
    if (has("ES") || has("EP")) return "ES";
    return boFileKey(r.substr(0, 8));
}
struct Engine : rgr::State {   // (1.27.3) the R state (A3, A8, pUp, pDn, rv, the ZigZag) comes from RangeRLogic.h
    int mode = VOL; double tick = 0.25; std::string mkt;   // (1.13.0) the market for the Big Lot tier (the host sets it)
    std::vector<double> V; std::vector<char> G; std::vector<long long> T; std::vector<Stat> S;   // closed bars only
    // (1.1.0) the highlight: per closed bar its price range, Wilder ATR(13) and its local time; the signal bars come from the host (files)
    std::vector<double> PR, ATR; std::vector<long long> LT; double prevC = NAN, trSum = 0; bool hlOn = false;
    std::map<long long, Hl> hlRaw, hlLocal;            // by chart time (as T) / by local seconds (as LT)
    // (1.3.0) the marks: per closed bar its high / low / close, the pivot mark, the level mark and the 3-hour levels standing BEFORE it
    int spb = 0; std::vector<double> Hh, Ll, Cc; std::vector<signed char> lvC, lvD; std::vector<double> htf;   // htf: 4 per bar (NAN = none)   // (1.10.0) no pv: the pane has no pivot rule of its own any more
    hsr::Walk hw; hsr::Snap hsn;
    std::map<long long, std::vector<double>> lvDay; int lvDone = 0; std::map<long long, int> lvLast;
    std::map<long long, tvr::Row> tv; std::map<long long, std::pair<int, int> > bsv; int tvRows = -1, bsvRows = -1;   // (1.15.0) lsTurn's word on each closed candle (TurnPane\\vread) and lsRevRead's buy / sell verdict + trapped side (RevRead\\bsv), by chart time; -1 = no file
    std::vector<double> Oo, Vol; std::map<long long, vrd::Inside> inside;   // (1.4.0) per closed bar its open and volume; lsBookFlow's per-candle order facts by chart time (the host fills it)
    std::vector<CobIt> cobs; std::map<long long, int> cbAt, srAt, ctAt; int cobN = -1;                    // by bar time (local seconds or chart time)
    std::map<long long, Mk> wy; int wyLines = -1;                                                         // (1.8.0) the price chart's Bk / Sw by chart time (-1 = no file); (1.10.0) and its Cx (MK_P)
    int cxAt(int i) const { if (!CX_FROM_WY || mode != VOL || i < 0 || i >= (int)T.size()) return 0; const auto w = wy.find(T[(size_t)i]); return w != wy.end() && w->second.code == MK_P ? w->second.dir : 0; }   // (1.10.0) the price chart's Cx on closed bar i: +1 at a pivot low, -1 at a pivot high, 0 none (always 0 in the Range pane)
    int wyCx() const { int k = 0; for (const auto& kv : wy) if (kv.second.code == MK_P) ++k; return k; }
    // (1.27.3) A3, A8, eaN, eaFirst, pUp, pDn, rv, zx, zd, zStart, zExt, rUp, rDn: in rgr::State
    std::map<long long, int> wyAr;                                                                        // (1.11.0) the price chart's AR candles by chart time: +1 green / -1 red
    int arAt(int i) const { if (i < 0 || i >= (int)T.size()) return 0; const auto w = wyAr.find(T[(size_t)i]); return w != wyAr.end() ? w->second : 0; }   // (1.11.0) the AR on closed bar i - the Range pane only (BRMax 10+ made it)
    void reset() { Oo.clear(); Vol.clear(); V.clear(); G.clear(); T.clear(); S.clear(); PR.clear(); ATR.clear(); LT.clear(); prevC = NAN; trSum = 0;
        Hh.clear(); Ll.clear(); Cc.clear(); lvC.clear(); lvD.clear(); htf.clear(); hw.reset(); hsn = hsr::Snap(); lvDone = 0; lvLast.clear(); cbAt.clear(); srAt.clear(); ctAt.clear(); cobN = -1;
        resetR(); pvU.clear(); pvD.clear(); sv.clear(); svp.clear(); svx.clear(); svd = 0; svS = 0; svE = 0; svN = 0; }   // (1.27.3); (1.28.0) the stop-run bars   // (1.27.0)
    bool deadBar(int i) const { return Hh[(size_t)i] == 0 && Ll[(size_t)i] == 0 && Cc[(size_t)i] == 0; }
    // (1.10.0) the pane's own ZigZag pivot rule (zigStep, 1.3.0: a confirmed pivot bar, or the bar before, biggest in 20+ of all bars OR of its own colour) is gone:
    // Cx comes from the price chart's file (cxAt), whose rule is the biggest volume of ALL the 20 candles before (LevelMarks.h)
    // the level marks of the bars not yet looked at, with the levels as they stand now (the host calls it after it read the level files)
    void markLevels() {
        const int n = (int)V.size();
        if (LV_FROM_WY) { lvDone = n; return; }   // (1.8.0) the Bk / Sw come from the price chart's marks (wyAt), not from the levels here
        for (int i = std::max(1, lvDone); i < n; ++i) {
            if (deadBar(i) || deadBar(i - 1) || S[(size_t)i].mx() < LV_MIN || tick <= 0) continue;
            const double pc = Cc[(size_t)i - 1], h = Hh[(size_t)i], l = Ll[(size_t)i], c = Cc[(size_t)i]; int code = 0, dir = 0;
            auto one = [&](double p) {
                if (!std::isfinite(p) || p <= 0) return;
                int cd = 0, d = 0;
                if (pc < p && h > p) { if (c > p) { cd = MK_BK; d = 1; } else { cd = MK_SW; d = -1; } }
                else if (pc > p && l < p) { if (c < p) { cd = MK_BK; d = -1; } else { cd = MK_SW; d = 1; } }
                if (!cd) return;
                if (cd == MK_BK) { const double r0 = h - l, r1 = Hh[(size_t)i - 1] - Ll[(size_t)i - 1]; if (!(r0 >= r1 && (r0 > r1 || V[(size_t)i] > V[(size_t)i - 1]))) return; }   // (1.7.0) the BO candle rule
                if (cd == MK_SW && (d > 0) != (G[(size_t)i] != 0)) return;                                                                                                 // (1.7.0) a Sw bar has the rejection's colour
                const long long key = std::llround(p / tick); const auto f = lvLast.find(key); const bool cool = f != lvLast.end() && i - f->second < LV_COOL; lvLast[key] = i;
                if (cool) return;
                if (!code || (cd == MK_BK && code == MK_SW)) { code = cd; dir = d; }
            };
            if (i < (int)LT.size()) { const auto f = lvDay.find(sessionDay(LT[(size_t)i])); if (f != lvDay.end()) for (double p : f->second) one(p); }
            for (int k = 0; k < 4; ++k) one(htf[(size_t)i * 4 + (size_t)k]);
            lvC[(size_t)i] = (signed char)code; lvD[(size_t)i] = (signed char)dir;
        }
        lvDone = n;
    }
    int indexOfTime(long long t) const {
        if (t <= 0) return -1;
        auto a = std::lower_bound(LT.begin(), LT.end(), t); if (a != LT.end() && *a == t) return (int)(a - LT.begin());
        auto b = std::lower_bound(T.begin(), T.end(), t); if (b != T.end() && *b == t) return (int)(b - T.begin());
        return -1;
    }
    int byTime(const std::map<long long, int>& m, int i) const {
        if (m.empty()) return 0;
        if (i < (int)LT.size()) { const auto a = m.find(LT[(size_t)i]); if (a != m.end()) return a->second; }
        const auto b = m.find(T[(size_t)i]); return b != m.end() ? b->second : 0;
    }
    // the Cob marks (CB / SR bars from the Cob Reader, the counter bars found here); marks are only ever added
    void setCobs(const std::vector<CobIt>& c) { cobs = c; cobN = -1; }
    void cobMarks() {
        const int n = (int)V.size(); if (n == cobN) return; cobN = n;
        for (const CobIt& x : cobs) {
            if (x.cbT > 0 && !cbAt.count(x.cbT)) cbAt[x.cbT] = x.side;
            if (x.srT > 0 && !srAt.count(x.srT)) srAt[x.srT] = x.side;
            const int at = indexOfTime(x.t); if (at < 1) continue;
            int org = at; for (int j = at; j >= std::max(0, at - CT_BACK); --j) { if (deadBar(j)) continue; if (x.side > 0 ? Ll[(size_t)j] < Ll[(size_t)org] : Hh[(size_t)j] > Hh[(size_t)org]) org = j; }
            double mxv = 0; for (int j = org + 1; j <= at && j < n; ++j) mxv = std::max(mxv, V[(size_t)j]);
            for (int j = at + 1; j < n && j <= at + CT_FWD; ++j) {
                if (deadBar(j)) continue;
                if (x.side > 0 ? Ll[(size_t)j] < Ll[(size_t)org] : Hh[(size_t)j] > Hh[(size_t)org]) break;          // the origin is gone
                const bool counter = (G[(size_t)j] != 0) != (x.side > 0);
                if (counter && V[(size_t)j] > mxv && mxv > 0) { const long long key = j < (int)LT.size() && LT[(size_t)j] > 0 ? LT[(size_t)j] : T[(size_t)j]; if (!ctAt.count(key)) ctAt[key] = -x.side; }
                mxv = std::max(mxv, V[(size_t)j]);
            }
        }
    }
    int revDir(int i) const {
        int rev = 0;
        const auto a = hlRaw.find(T[(size_t)i]); if (a != hlRaw.end() && a->second.kind != HL_BO) rev = a->second.dir;
        if (!rev && i < (int)LT.size()) { const auto b = hlLocal.find(LT[(size_t)i]); if (b != hlLocal.end() && b->second.kind != HL_BO) rev = b->second.dir; }
        return rev;
    }
    // (1.27.0) the range test of closed bar i: its range bigger than the bar before's and above ATR 3; ATR 3 above ATR 8 after being below it on the bar before
    struct Acc { const Engine& E; int size() const { return (int)E.V.size(); } double v(int i) const { return E.V[(size_t)i]; } double h(int i) const { return E.Hh[(size_t)i]; }   // (1.27.3) the bars as RangeRLogic.h reads them
        double l(int i) const { return E.Ll[(size_t)i]; } double o(int i) const { return E.Oo[(size_t)i]; } double c(int i) const { return E.Cc[(size_t)i]; } bool dead(int i) const { return E.deadBar(i); }
        double vol(int i) const { return E.Vol[(size_t)i]; }   // (1.33.0) the trigger's volume ratio
        double poc(int i) const { return E.cpocAt ? E.cpocAt(i) : NAN; } };   // (1.30.0) the trigger's 6th condition: the candle's volume POC (NAN = not loaded = skipped)
    std::function<double(int)> cpocAt;   // (1.30.0) the host's reader of candle i's volume POC (lsRangeRead: IRT's volume at price), kept across reset
    bool rangeTest(int i) const { return rgr::rangeTest(*this, Acc{ *this }, i); }   // (1.27.3) RangeRLogic.h; rAt (the R decided at the bar's close) is rgr::State's
    int boDir(int i) const {   // (1.27.0) lsBreakout's BO (+1) / BD (-1) record on closed bar i, 0 = none
        if (i < 0 || i >= (int)T.size()) return 0;
        const auto a = hlRaw.find(T[(size_t)i]); if (a != hlRaw.end() && a->second.kind == HL_BO) return a->second.dir;
        if (i < (int)LT.size()) { const auto b = hlLocal.find(LT[(size_t)i]); if (b != hlLocal.end() && b->second.kind == HL_BO) return b->second.dir; }
        return 0;
    }
    // (1.27.0) the B of closed bar i: a BO / BD candle that passes the range test and is the first such candle of its pivot (the bars of one pivot are
    // consecutive: the pivot index only grows); read at draw time because lsBreakout writes the record a few candles after the BO candle
    int bAt(int i) const {
        if (!B_ON) return 0;   // (1.27.4, Rassul 2026-12-12 18:18 CT "remove the breakout B , we will only look for R reversals")
        if (mode != RANGE || i < 1 || i >= (int)pUp.size() || i >= (int)pDn.size()) return 0;
        const int d = boDir(i); if (!d || !rangeTest(i)) return 0;
        const int p = d > 0 ? pUp[(size_t)i] : pDn[(size_t)i]; if (p < 0) return 0;
        for (int j = i - 1; j >= 1 && j >= i - SCAN_B; --j) { if ((d > 0 ? pUp[(size_t)j] : pDn[(size_t)j]) != p) break; if (boDir(j) == d && rangeTest(j)) return 0; }
        return d;
    }
    int rbDir(int i) const { const int r = rAt(i); return r ? r : bAt(i); }   // (1.27.0) the bar's colour: the R's, else the B's
    // (1.27.0) ATR 3 / ATR 8 on bar i (a closed bar, or the forming bar = index n with its candle form); false = none
    bool lineAt(int i, const Bar* form, double& a3, double& a8) const {
        const int n = (int)V.size();
        if (i >= 0 && i < n && i < (int)A3.size() && i < (int)A8.size()) { if (eaN <= 0 || eaFirst < 0 || i < eaFirst || deadBar(i)) return false; a3 = A3[(size_t)i]; a8 = A8[(size_t)i]; return std::isfinite(a3) && std::isfinite(a8); }
        if (i != n || !form || eaN <= 0 || A3.empty() || A8.empty()) return false;
        if (form->h == 0 && form->l == 0 && form->c == 0) return false;
        const double r = std::isfinite(form->h - form->l) && form->h > form->l ? form->h - form->l : 0.0;
        double tr = std::isfinite(prevC) ? std::max(r, std::max(std::fabs(form->h - prevC), std::fabs(form->l - prevC))) : r; if (tick > 0) tr /= tick;
        if (!std::isfinite(tr)) return false;
        a3 = A3.back() + 2.0 / (EA_FAST + 1) * (tr - A3.back()); a8 = A8.back() + 2.0 / (EA_SLOW + 1) * (tr - A8.back());
        return std::isfinite(a3) && std::isfinite(a8);
    }
    // (1.32.0) the strip's number of bar i (closed, or the forming bar = index n with its candle): the Volume pane = its volume / the volume of the bar before; the Range pane = its
    // range / ATR 8 as it stood on the bar before (a big bar does not shrink its own number). NAN = none (no bar before, a dead candle, the ATR's first 8 candles)
    double stripAt(int i, const Bar* form) const {
        const int n = (int)V.size(); if (i < 1 || i > n || (i == n && !form) || deadBar(i - 1)) return NAN;
        const bool f = i == n; if (f ? (form->h == 0 && form->l == 0 && form->c == 0) : deadBar(i)) return NAN;
        double a = NAN, b = NAN;
        if (mode == VOL) { a = f ? valueOf(*form) : V[(size_t)i]; b = V[(size_t)(i - 1)]; }
        else { const int k = i - 1; if (eaN <= 0 || eaFirst < 0 || k - eaFirst < EA_SLOW - 1 || k >= (int)A8.size()) return NAN; a = f ? valueOf(*form) : V[(size_t)i]; b = A8[(size_t)k]; }   // both in whole ticks
        return std::isfinite(a) && std::isfinite(b) && a >= 0 && b > 0 ? a / b : NAN;
    }
    bool rePoc(int lo) { return mode == RANGE && !pend.empty() && rgr::rePoc(*this, Acc{ *this }, tick, lo); }   // (1.35.0) the POCs that were not loaded, asked again
    // (1.27.0) at the close of the bar just added: the ATRs, the ZigZag, the latest pivots and the R (1.27.3: RangeRLogic.h)
    void rbAdd(bool dead, double tr) { srvAdd(dead); if (mode != RANGE) return; rgr::add(*this, Acc{ *this }, tick, dead, tr); }   // (1.27.3) RangeRLogic.h - the Volume pane keeps none of it; (1.28.0) its stop-run bars
    // (1.28.0) the Volume pane's stop-run bars: Price Wave's 3-bar High / Low ZigZag over the live candles (as rgr::add); when a pivot is confirmed (the
    // leg turns) its stop-run bar is the pivot candle or one of the SRV_BACK candles before it with BVMax SRV_MIN+, the biggest volume (a candle that
    // is the other side's pivot does not count; one bar per pivot); sv: -1 under a low (green), +1 over a high (red), 0 none. Decided when the pivot is
    // confirmed (2 - 3 candles after it), from the bars alone: the same on every replay
    std::vector<signed char> sv, svp; std::vector<int> svx; int svd = 0, svS = 0, svE = 0, svN = 0;
    int svAt(int i) const { return i >= 0 && i < (int)sv.size() ? sv[(size_t)i] : 0; }
    // (1.28.0, 22:02 "color the stop run bars too", "SR badge bars in Volume pane") Price Wave's SR / SRc candles (its banner board LRA_SRT_, local seconds -> side;
    // the host fills it every draw; empty = no Price Wave on the chart): coloured and numbered too, whatever their BVMax
    std::map<long long, int> srB;
    int srbAt(int i) const { if (i < 0 || i >= (int)LT.size() || srB.empty()) return 0; const auto w = srB.find(LT[(size_t)i]); return w != srB.end() ? w->second : 0; }
    // (1.40.0) Price Wave's break candles (LRA_BRT_, local seconds -> 1 up / -1 down; the host fills it every draw; empty = no Price Wave on the chart). A break is decided at its candle's close: never the forming one
    std::map<long long, int> brB;
    int brkAt(int i) const { if (i < 0 || i >= (int)LT.size() || brB.empty() || deadBar(i)) return 0; const auto w = brB.find(LT[(size_t)i]); return w != brB.end() ? w->second : 0; }
    int stripMark(int i, const Bar* f) const { const int p = stripPivot(i, f); return p ? p : brkAt(i); }   // +1 / -1 = the box of the strip, 0 = a grey number
    void svPivot(int p, int side) {
        if (p < 0 || p >= (int)sv.size()) return;
        svp[(size_t)p] = (signed char)side; int best = -1;
        for (int k = std::max(0, p - SRV_BACK); k <= p; ++k) { if (deadBar(k) || sv[(size_t)k] || (k != p && svp[(size_t)k] == -side) || S[(size_t)k].mx() < SRV_MIN) continue;
            if (best < 0 || Vol[(size_t)k] >= Vol[(size_t)best]) best = k; }
        if (best >= 0) { sv[(size_t)best] = (signed char)side; ++svN; } }
    // (1.39.0) the Volume pane's latest down / up pivot candle as it stood at each candle's close (-1 none), from the ZigZag below: the same as the Range pane's pUp / pDn (RangeRLogic.h)
    std::vector<int> pvU, pvD;
    void srvAdd(bool dead) {
        if (mode == VOL) { pvU.push_back(pvU.empty() ? -1 : pvU.back()); pvD.push_back(pvD.empty() ? -1 : pvD.back()); }   // a dead candle keeps the pivots before it
        srvStep(dead);
        if (mode == VOL && !dead && svd != 0) { pvU.back() = svx[(size_t)(svd > 0 ? svS : svE)]; pvD.back() = svx[(size_t)(svd < 0 ? svS : svE)]; } }
    // (1.39.0) IS CANDLE i PIVOT RELATED (i == n: the forming candle f)? A green candle whose low is under the high of the latest DOWN pivot candle, a red candle whose high is over the low of the latest UP
    // pivot candle - the pivot as it stood at the candle's close (never repainted), the candle itself when it is the pivot. +1 / -1 = the box's colour, 0 = no box (also a candle that closes where it opened)
    int stripPivot(int i, const Bar* f) const {
        const int n = (int)V.size(); const bool fm = i == n; if (i < 0 || i > n || (fm && !f) || (!fm && deadBar(i))) return 0;
        const double o = fm ? f->o : Oo[(size_t)i], c = fm ? f->c : Cc[(size_t)i], h = fm ? f->h : Hh[(size_t)i], l = fm ? f->l : Ll[(size_t)i]; const int d = c > o ? 1 : c < o ? -1 : 0; if (!d) return 0;
        if (fm) {   // the forming candle that turns the leg as it stands (3-bar rule) is itself the pivot, as it will be at its close
            const std::vector<int>& X = mode == VOL ? svx : zx; const int z = mode == VOL ? svd : zd, e = mode == VOL ? svE : zExt, J = (int)X.size();
            if (z == d && J >= rgr::ZZ_REV && e >= 0 && e < J && !(d > 0 ? h > Hh[(size_t)X[(size_t)e]] : l < Ll[(size_t)X[(size_t)e]])) { bool t = true;
                for (int q = 1; q <= rgr::ZZ_REV && t; ++q) { const size_t y = (size_t)X[(size_t)(J - q)]; t = d > 0 ? l < Ll[y] : h > Hh[y]; } if (t) return d; } }
        const std::vector<int>& P = mode == VOL ? (d > 0 ? pvU : pvD) : (d > 0 ? pUp : pDn); const size_t k = (size_t)(fm ? n - 1 : i); if (k >= P.size()) return 0;
        const int p = P[k]; if (p < 0 || p >= n) return 0;
        return (d > 0 ? l < Hh[(size_t)p] : h > Ll[(size_t)p]) ? d : 0; }
    void srvStep(bool dead) {
        sv.push_back(0); svp.push_back(0); if (mode != VOL || dead) return;
        const int i = (int)V.size() - 1; svx.push_back(i); const int j = (int)svx.size() - 1;
        auto H = [&](int k) { return Hh[(size_t)svx[(size_t)k]]; }; auto L = [&](int k) { return Ll[(size_t)svx[(size_t)k]]; };
        if (j == 1) { svd = H(1) >= H(0) ? 1 : -1; svE = 0; svS = 0; }
        if (j < 1) return;
        if (svd > 0) { if (H(j) > H(svE)) svE = j;
            else if (j >= rgr::ZZ_REV && j != svE) { double m = L(j - 1); for (int q = 2; q <= rgr::ZZ_REV; ++q) m = std::min(m, L(j - q));
                if (L(j) < m) { svPivot(svx[(size_t)svE], 1); svS = svE; svE = j; svd = -1; } } }
        else { if (L(j) < L(svE)) svE = j;
            else if (j >= rgr::ZZ_REV && j != svE) { double m = H(j - 1); for (int q = 2; q <= rgr::ZZ_REV; ++q) m = std::max(m, H(j - q));
                if (H(j) > m) { svPivot(svx[(size_t)svE], -1); svS = svE; svE = j; svd = 1; } } } }
    // the ONE mark of closed bar i (code + direction: +1 green, -1 red), by priority
    Mk markOf(int i) const {
        Mk m; if (!hlOn || i < 0 || i >= (int)T.size()) return m;
        int d = 0;
        if ((d = byTime(cbAt, i)) != 0) { m.code = MK_CB; m.dir = d; return m; }
        if ((d = arAt(i)) != 0) { m.code = MK_AR; m.dir = d; return m; }                                 // (1.17.0) the price chart's BI, both panes, before Bk / Cx
        if (LV_FROM_WY) { const auto w = wy.find(T[(size_t)i]); if (w != wy.end() && w->second.code != MK_P) return w->second; }   // (1.8.0) the price chart's Bk / Sw (wins over an SR on the same bar); (1.10.0) its Cx keeps the Cx place below
        if ((d = byTime(srAt, i)) != 0) { m.code = MK_SR; m.dir = d; return m; }
        if (!LV_FROM_WY && i < (int)lvC.size() && lvC[(size_t)i]) { m.code = lvC[(size_t)i]; m.dir = lvD[(size_t)i]; return m; }
        /* (1.3.5) no Rev mark: a bar is coloured only because its volume / range is significant */
        if ((d = byTime(ctAt, i)) != 0) { m.code = MK_CT; m.dir = d; return m; }
        if ((d = cxAt(i)) != 0) { m.code = MK_P; m.dir = d; return m; }                                  // (1.10.0) the price chart's Cx (Volume pane only)
        if (S[(size_t)i].mx() >= BIG_MIN) { m.code = MK_BIG; m.dir = S[(size_t)i].green ? 1 : -1; return m; }
        if (mode == RANGE && (d = highlight(i)) != 0) { m.code = MK_BO; m.dir = d; return m; }
        return m;
    }
    // +1 green, -1 red, 0 grey for closed bar i: a Rev (PB Rev or CoB Rev) always; a BO / BD only with range >= HL_ATR_X x ATR(13) of the bar before
    int highlight(int i) const {
        if (!hlOn || i < 0 || i >= (int)T.size()) return 0;
        int bo = 0, rev = 0;
        const auto a = hlRaw.find(T[(size_t)i]); if (a != hlRaw.end()) { if (a->second.kind == HL_BO) bo = a->second.dir; else rev = a->second.dir; }
        if (i < (int)LT.size()) { const auto b = hlLocal.find(LT[(size_t)i]); if (b != hlLocal.end()) { if (b->second.kind == HL_BO) { if (!bo) bo = b->second.dir; } else if (!rev) rev = b->second.dir; } }
        (void)rev;   // (1.3.5) a Rev alone no longer colours a bar
        if (bo && i >= 1 && ATR[(size_t)i - 1] > 0 && PR[(size_t)i] >= HL_ATR_X * ATR[(size_t)i - 1] - 1e-12) return bo;
        return 0;
    }
    double valueOf(const Bar& b) const {
        if (mode == VOL) return std::isfinite(b.v) && b.v > 0 ? b.v : 0.0;
        const double r = b.h - b.l; if (!std::isfinite(r) || r <= 0) return 0.0;
        return tick > 0 ? (double)std::llround(r / tick) : r;                    // whole ticks: equal ranges compare equal
    }
    // the counts of a bar with value x and colour g against the closed bars before index n
    Stat statFor(double x, bool g, int n) const {
        Stat s; s.green = g; if (!(x > 0)) return s;
        bool da = false, ds = false; const int lo = std::max(0, n - LOOK);
        for (int j = n - 1; j >= lo && !(da && ds); --j) {
            const bool big = V[(size_t)j] >= x;
            if (!da) { if (big || s.all >= CAP) da = true; else ++s.all; }
            if (!ds && (G[(size_t)j] != 0) == g) { if (big || s.same >= CAP) ds = true; else ++s.same; }
        }
        return s;
    }
    void addBar(const Bar& b, long long localT = 0) { const double x = valueOf(b); const bool g = b.c >= b.o; S.push_back(statFor(x, g, (int)V.size())); V.push_back(x); G.push_back(g ? 1 : 0); T.push_back(b.t);
        const bool dead = b.h == 0 && b.l == 0 && b.c == 0;            // (1.1.1) an unreadable bar (the host zeroes it): no true range, the last real close stays
        const double r = std::isfinite(b.h - b.l) && b.h > b.l ? b.h - b.l : 0.0; const double tr = dead ? 0.0 : std::isfinite(prevC) ? std::max(r, std::max(std::fabs(b.h - prevC), std::fabs(b.l - prevC))) : r;
        const int n = (int)PR.size(); double a = 0;                    // Wilder: the mean of the first HL_ATR_N true ranges, then (prev * (N - 1) + TR) / N
        if (n < HL_ATR_N) { trSum += tr; a = n == HL_ATR_N - 1 ? trSum / HL_ATR_N : 0; } else a = (ATR[(size_t)n - 1] * (HL_ATR_N - 1) + tr) / HL_ATR_N;
        PR.push_back(r); ATR.push_back(a); LT.push_back(localT); if (!dead && std::isfinite(b.c)) prevC = b.c;
        Oo.push_back(b.o); Vol.push_back(b.v);   // (1.4.0)
        Hh.push_back(b.h); Ll.push_back(b.l); Cc.push_back(b.c); lvC.push_back(0); lvD.push_back(0);                 // (1.3.0)
        { double q[4] = { NAN, NAN, NAN, NAN }; if (tick > 0 && spb > 0 && spb < hsr::SECS && hsr::periodOk(spb)) { int k = 0; for (const hsr::Lv& x : hsr::standing(hsn, tick)) if (k < 4) q[k++] = x.px;
              if (!dead && localT > 0) { hsr::Bar hb; hb.t = localT; hb.h = b.h; hb.l = b.l; hb.c = b.c; const hsr::Snap s2 = hw.add(hb, spb); if (s2.dir != 0) hsn = s2; } }
          htf.insert(htf.end(), q, q + 4); }
        rbAdd(dead, tr); }   // (1.27.0)
    Stat forming(const Bar& b) const { return statFor(valueOf(b), b.c >= b.o, (int)V.size()); }
};

// ---- the drawing (SDK-free)
struct View { int readX = -1;   /* (1.3.1) the x just right of the last candle when it is on screen: the read box goes there; -1 = the left edge */ int l = 0, t = 0, r = 800, b = 100, first = 0, last = 0, bw = 6, textH = 11; std::function<double(int)> X; std::function<int(const std::string&)> textW;
    std::function<int(const std::string&, int)> stripW;   // (1.32.0) the width of a bold text at that many points
};
struct Prim { int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string text; bool fill = false, bold = false, line = false; int fs = 0; bool ctr = false; };   // (1.33.1) ctr = drawn centred on x0 .. x1   // (1.32.0) fs = the text's size in points, 0 = the pane's own 9   // (1.27.0) line = a 2 px line from (x0, y0) to (x1, y1)   // (1.19.0) oval = a filled dot in [x0, x1] x [y0, y1] (fill is set too)
static const unsigned C_GREY = 0x006B6B6B;
static const unsigned C_UP = 0x0022C55E, C_DN = 0x00EF4444, C_TXT = 0x00FFFFFF, C_BOXBG = 0x000D0D0D, C_BOXLN = 0x00888888;   // 0x00RRGGBB
static const int BOX_W = 92, BOX_PAD = 3;
// (1.32.0) the strip: one number a bar with one decimal, a box in the candle's colour from STRIP_BOX up (as printed); (1.39.0) the box only on a pivot related candle, (1.40.0) or a break candle, every other number grey (was: white from 1.0, grey under it)
static const int STRIP_H = 14; static const double STRIP_BOX = rgr::BOX_X; static const unsigned C_STRIP_LO = 0x007A8494, C_STRIP_ON = 0x00000000;
inline double stripPrinted(double r) { return rgr::printed(r); }   // (1.33.0) RangeRLogic.h: the trigger reads the same printed number
inline std::string stripText(double r) { char b[16]; const double q = stripPrinted(r); std::snprintf(b, sizeof b, q < 9.95 ? "%.1f" : "%.0f", q); return b; }
static const unsigned C_LABEL = 0x0094A3B8, C_GOLD = 0x00F0C040;   // (1.9.0) the numbers column: grey labels, a Max of 10+ in gold

// E = the closed bars; form / haveForm = the forming bar (drawn as a bar, never numbered); v.first / v.last = visible bar indexes
// (the forming bar's index = E.V.size())
// (1.18.0, Rassul 2026-11-27 11:03-11:11 CT "a stat that measures the HLR/ATR ... called thrust ... in the range infobox above BRMAX", "also add this for
// volume which is VO/VMA ... above BVMAX", "up to 2 decimals", "next to thrust i also want a close value (CL-CL.1) / avg difference in closes", "it needs
// to be ABS value", "lets add this for vol as well abs(vo-vo.1) / average differences in vol", "PIC for progress in the close", "VolTH for vol Thrust",
// "instead of 20, lets use 14 for both the range and vol. build"; mockup Thrust-mockup.html). Candle k = closed bar index (k == n: the forming bar f):
//   Thrust = (high - low) / ATR(14)              ATR = the average true range of the 14 candles BEFORE k
//   PIC    = |close - prior close| / the average |close - prior close| of the 14 candles before k   (progress in close)
//   VolTH  = volume / VMA(14)                    VMA = the average volume of the 14 candles before k
//   Change = |volume - prior volume| / the average |volume - prior volume| of the 14 candles before k
// Dead (empty) candles are skipped; fewer than 14 usable candles before k = "-". Text "1.72x" (2 decimals).
static const int TH_N = 14;
struct ThStat { double a = NAN, b = NAN; };   // Range: a = Thrust, b = PIC; Volume: a = VolTH, b = Change   (1.38.0: a is no longer shown - the box prints stripRow)
inline ThStat thStat(const Engine& E, int k, const Bar* f) {
    ThStat o; const int n = (int)E.Cc.size(); if (k < 0 || k > n || (k == n && !f) || (int)E.Vol.size() != n) return o;
    const double h = k == n ? f->h : E.Hh[(size_t)k], l = k == n ? f->l : E.Ll[(size_t)k], c = k == n ? f->c : E.Cc[(size_t)k], vo = k == n ? f->v : E.Vol[(size_t)k];
    std::vector<int> J; for (int j = k - 1; j >= 1 && (int)J.size() < TH_N + 1; --j) if (!E.deadBar(j)) J.push_back(j);   // newest first: J[0] = the prior candle
    if ((int)J.size() < TH_N + 1) return o;
    double tr = 0, dc = 0, vm = 0, dv = 0;
    for (int q = 0; q < TH_N; ++q) { const int j = J[(size_t)q], p = J[(size_t)q + 1];
        const double pc = E.Cc[(size_t)p]; tr += std::max(E.Hh[(size_t)j] - E.Ll[(size_t)j], std::max(std::fabs(E.Hh[(size_t)j] - pc), std::fabs(E.Ll[(size_t)j] - pc)));
        dc += std::fabs(E.Cc[(size_t)j] - pc); vm += E.Vol[(size_t)j]; dv += std::fabs(E.Vol[(size_t)j] - E.Vol[(size_t)p]); }
    tr /= TH_N; dc /= TH_N; vm /= TH_N; dv /= TH_N;
    const double pcK = E.Cc[(size_t)J[0]], pvK = E.Vol[(size_t)J[0]];
    if (E.mode == VOL) { if (vm > 0) o.a = vo / vm; if (dv > 0) o.b = std::fabs(vo - pvK) / dv; }
    else { if (tr > 0) o.a = (h - l) / tr; if (dc > 0) o.b = std::fabs(c - pcK) / dc; }
    return o;
}
// (1.38.0, Rassul 2026-12-27 21:35 CT "update from VolTh to VolInc and Thrust to the ratio we use , so both reflect the strips at the bottom of their pane") the box's first
// row: the strip's number of that candle, printed as the strip prints it (k == n: the forming candle f)
inline std::string stripRow(const Engine& E, int k, const Bar* f) { const double r = E.stripAt(k, f); return std::isfinite(r) ? stripText(r) + "x" : std::string("-"); }
inline std::string thText(double x) { if (!std::isfinite(x) || x < 0) return "-"; char b[24]; std::snprintf(b, sizeof b, "%.2fx", std::min(x, 999.99)); return b; }
inline std::vector<Prim> layout(const Engine& E, const View& v, const Bar* form, int pick = -1)
{
    std::vector<Prim> P; const int n = (int)E.V.size(), W = v.r - v.l, H = v.b - v.t; if (W < 40 || H < 12 || !v.X) return P;
    const bool box = W >= BOX_W + 60; const bool right = box && v.readX >= 0 && v.readX + BOX_W + 2 <= v.r;   // (1.3.1, Rassul 2026-11-16 10:58 CT "move others reads to the right") right of the last candle when there is room
    const int bxL = right ? v.readX : v.r - 2 - BOX_W, bx1 = bxL + BOX_W; const bool lbox = box && !right;   /* (1.18.1, Rassul 2026-11-27 11:49 CT "the box should always be on the right") no room right of the last candle: the box sits at the RIGHT edge of the pane and the bars under it are not drawn (was the left edge) */
    const int th = std::max(8, v.textH), sh = H >= STRIP_H + 2 * th + 22 ? STRIP_H : 0, vt = v.t, bb = v.b - sh, top = vt + (E.hlOn ? 2 : 1) * th + 2;          // (1.37.0) the strip at the bottom: the bars stand on it (bb); room for the number (and, 1.3.0, the code) over the tallest bar
    const double fv = form ? E.valueOf(*form) : 0.0;
    const int a = std::max(0, v.first), z = std::min(n - 1 + (form ? 1 : 0), v.last);
    auto valAt = [&](int i) { return i < n ? E.V[(size_t)i] : fv; };
    const int hw = std::max(1, (int)(v.bw * 0.8) / 2);
    double mx = 0; for (int i = a; i <= z; ++i) { if (lbox && (int)std::lround(v.X(i)) + hw > bxL - 1) continue; mx = std::max(mx, valAt(i)); }   // (1.32.0 review) the same bars as drawn below: none can stand out of the pane
    std::vector<Prim> TX;   // (1.27.0) the texts of the bars, drawn after the bars
    if (mx > 0 && bb - top >= 4) for (int i = a; i <= z; ++i) {
        const double x = v.X(i); const int x0 = (int)std::lround(x) - hw, x1 = (int)std::lround(x) + hw; if (x0 < v.l || x1 > v.r || (lbox && x1 > bxL - 1)) continue;
        const double val = valAt(i); if (!(val > 0)) continue;
        const bool g = i < n ? E.G[(size_t)i] != 0 : (form->c >= form->o);
        const int y = bb - std::max(1, (int)std::lround(val / mx * (bb - top)));
        unsigned col = g ? C_UP : C_DN;
        Mk mk; if (E.hlOn) { if (i < n) mk = E.markOf(i); if (!SHOW_BK && mk.code == MK_BK) mk = Mk(); if (!SHOW_CX && mk.code == MK_P) mk = Mk(); if (E.mode == VOL && mk.code && !(i < n && E.S[(size_t)i].mx() >= VOL_HL_MIN)) mk = Mk(); col = mk.code ? (g ? C_UP : C_DN) : C_GREY; }   // (1.3.0) grey unless a marked bar; (1.3.3) a marked bar takes its CANDLE's colour (green up, red down), not the mark's direction
        int srv = 0; if (E.mode == VOL) { mk = Mk(); srv = i < n ? (E.svAt(i) ? E.svAt(i) : E.srbAt(i)) : 0; col = srv ? (g ? C_UP : C_DN) : C_GREY; }   // (1.28.0) the Volume pane: the stop-run bars only (22:06 "the color should match the bar color": the candle's colour), no letters
        const unsigned mkCol = E.mode == RANGE ? (g ? C_UP : C_DN) : col;   // (1.27.0) a CB / SR / BI letter keeps today's colour (the candle's, 1.26.0)
        int rR = 0, rB = 0;   // (1.27.0) the Range pane: grey, unless an R (decided at the close) or a B bar
        if (E.mode == RANGE) { col = C_GREY; if (i < n) { rR = E.rAt(i); rB = E.bAt(i); } if (rR) col = rR > 0 ? C_UP : C_DN; else if (rB) col = rB > 0 ? C_UP : C_DN; }
        // was (1.26.0): if (E.mode == RANGE) col = g ? C_UP : C_DN;   // every Range pane bar in its candle's colour
        Prim f; f.fill = true; f.x0 = x0; f.x1 = x1; f.y0 = y; f.y1 = bb; f.col = col; P.push_back(f);
        int yTop = y - 1;                                                                // texts stack upward from the bar's top
        auto put = [&](const std::string& s, unsigned c, bool bold) {
            const int w = v.textW ? v.textW(s) : (int)s.size() * 6;
            Prim t; t.text = s; t.col = c; t.bold = bold; t.ctr = true; t.x0 = (int)std::lround(x - w / 2.0); t.x1 = t.x0 + w; t.y1 = yTop; t.y0 = t.y1 - th;
            if (t.y0 < vt) { t.y0 = vt; t.y1 = vt + th; }
            bool ok = t.x0 >= v.l && t.x1 <= (lbox ? bxL - 1 : v.r);
            for (int up = 0; ok && up < 3; ++up) {                                       // never over another text: one row up (twice at most), else not drawn
                bool clash = false; for (const std::vector<Prim>* V2 : { &P, &TX }) { for (const Prim& q : *V2) if (!q.fill && !q.line && q.x0 < t.x1 + 2 && t.x0 < q.x1 + 2 && q.y0 < t.y1 && t.y0 < q.y1) { clash = true; break; } if (clash) break; }
                if (!clash) break;
                if (up == 2 || t.y0 - th < vt) { ok = false; break; }
                t.y0 -= th; t.y1 -= th;
            }
            if (ok) { (E.mode == RANGE ? TX : P).push_back(t); yTop = t.y0; }   // (review) the Volume pane draws in the order it always did (texts between the bars)
        };
        if (rR && !E.ds) put("R", rR > 0 ? C_UP : C_DN, true);   // (1.33.0) no letter any more: the colour says it   // (1.27.0) the letters right over the bar: R, then B on top
        if (rB) put("B", rB > 0 ? C_UP : C_DN, true);
        if (E.mode == VOL) { if (srv) put(fm(E.S[(size_t)i].mx()), C_TXT, false); }   // (1.28.0) the number on the stop-run bar only
        else if (i < n && E.S[(size_t)i].mx() >= ((mk.code == MK_BK || mk.code == MK_SW || mk.code == MK_AR) ? SHOW_MIN_LV : SHOW_MIN)) put(fm(E.S[(size_t)i].mx()), C_TXT, false);          // closed bars only: decided once; (1.8.0) a Bk / Sw bar from 10 up
        if (mk.code >= MK_P && !(rR && rB && !E.ds)) put(mk.code == MK_SW ? (mk.dir > 0 ? "VOB" : "VOT") : mkText(mk.code), mkCol, true);   // (1.27.0) at most 2 letters: none when the bar has R and B   /* (1.16.0, Rassul 2026-11-25 14:28-14:29 CT "relabel sweep to VOB (volume off the bottom) and VOT (Volume off the top)") was "Sw" */                                          // (1.3.0) the ONE code of a marked bar, in its colour
    }
    P.insert(P.end(), TX.begin(), TX.end());
    if (sh && z >= a) { const int st = bb;   // (1.37.0) its top   // (1.32.0) the strip: 8 points when every number fits over its bar, else 7, else only the boxed ones (the bigger of two that would touch)
        auto wOf = [&](const std::string& q, int fs) { return v.stripW ? v.stripW(q, fs) : (int)q.size() * (fs - 2); };
        const double pitch = z > a ? (v.X(z) - v.X(a)) / (z - a) : v.bw; const int w8 = wOf("0.0", 8), w7 = wOf("0.0", 7);
        const int fs = pitch >= w8 + 2 ? 8 : 7, w3 = fs == 8 ? w8 : w7, w2 = wOf("00", fs); const bool all = pitch >= w8 + 2 || pitch >= w7 + 2;
        struct Cell { int i, l, r, x0, x1; double q; int bx; std::string s; }; std::vector<Cell> C;
        for (int i = a; i <= z; ++i) { const double r = E.stripAt(i, form); if (!std::isfinite(r)) continue; Cell c; c.i = i; c.q = stripPrinted(r); c.bx = c.q >= STRIP_BOX - 1e-9 ? E.stripMark(i, form) : 0; if (!all && !c.bx) continue; c.s = stripText(r);
            const double x = v.X(i); const int w = c.s.size() == 3 ? w3 : w2, bw = all ? std::max(w, (int)pitch - 1) : w + 2; c.l = (int)std::lround(x - bw / 2.0); c.r = c.l + bw - 1; c.x0 = c.l + (bw - w) / 2; c.x1 = c.x0 + w;   // a pixel at least between two boxes
            if (c.l < v.l || c.r > v.r || c.x1 > v.r || (lbox && c.r > bxL - 1)) continue;
            C.push_back(c); }
        std::vector<char> on(C.size(), 1);
        if (!all) { std::vector<size_t> o(C.size()); for (size_t k = 0; k < o.size(); ++k) o[k] = k; std::vector<char> pv(C.size()); for (size_t k = 0; k < C.size(); ++k) pv[k] = E.stripPivot(C[k].i, form) != 0; /* (1.40.0, the review) narrow candles: a break never pushes out a reversal */ std::stable_sort(o.begin(), o.end(), [&](size_t p, size_t q) { return pv[p] != pv[q] ? pv[p] > pv[q] : C[p].q > C[q].q; }); std::fill(on.begin(), on.end(), 0);
            for (size_t k : o) { bool ok = true; for (size_t j = k; ok && j-- > 0 && C[j].r >= C[k].l - 1;) if (on[j]) ok = false; for (size_t j = k + 1; ok && j < C.size() && C[j].l <= C[k].r + 1; ++j) if (on[j]) ok = false; on[k] = ok; } }
        for (size_t k = 0; k < C.size(); ++k) { if (!on[k]) continue; const Cell& c = C[k]; const bool bx = c.bx != 0, g = c.bx > 0;   // (1.39.0) a box only on a pivot related candle (1.40.0) or a break
            if (bx) { Prim f; f.fill = true; f.x0 = c.l; f.x1 = c.r; f.y0 = st + 1; f.y1 = st + STRIP_H - 2; f.col = g ? C_UP : C_DN; P.push_back(f); }
            Prim t; t.text = c.s; t.fs = fs; t.ctr = true; t.bold = bx; t.col = bx ? C_STRIP_ON : C_STRIP_LO; t.x0 = c.x0; t.x1 = c.x1; t.y0 = st; t.y1 = st + STRIP_H - 1;   /* (1.33.1) IRT draws the 8 px digits from 3 px under the top of the rectangle (measured): 2 px over and under them in the 12 px box */ P.push_back(t); }
    }
    bool newRead = false;
    if (v.readX >= 0 && n > 0 && (int)E.Oo.size() == n && (int)E.Vol.size() == n) {
        // (1.4.0, Rassul 2026-11-17 06:54-07:02 CT; mockups RLzNyNZo4rDHuJA2vKwdfY / NdxMKEmswYJHTCjYKW57bi) THE READ, right of the last candle, no frame: four
        // lines (verdict / candle / two behaviours), then the numbers beside them - about the candle under the mouse, else the last closed one
        const bool onForm = pick == n && form != nullptr; const int at = pick >= 0 && pick < n ? pick : n - 1;
        vrd::Ctx x; x.dec = vrd::decOf(E.tick);
        for (int j = std::max(0, at - 24); j <= at; ++j) { if (E.deadBar(j)) continue; vrd::Cd k; k.o = E.Oo[(size_t)j]; k.h = E.Hh[(size_t)j]; k.l = E.Ll[(size_t)j]; k.c = E.Cc[(size_t)j]; k.vol = E.Vol[(size_t)j];
            if (j < (int)E.LT.size()) { k.when = vrd::clock12(E.LT[(size_t)j]); }
            x.c.push_back(k); }
        if (onForm) { vrd::Cd k; k.o = form->o; k.h = form->h; k.l = form->l; k.c = form->c; k.vol = form->v; k.when = "now"; x.c.push_back(k); }
        const Stat s = onForm ? E.forming(*form) : E.S[(size_t)at]; x.cntAll = s.all; x.cntSame = s.same;
        x.mkt = E.mkt; if (at >= 0 && at < (int)E.LT.size() && E.LT[(size_t)at] > 0) x.rth = btr::rthOf(E.LT[(size_t)at] + (onForm ? E.spb : 0), E.spb);   // (1.13.0)
        { const int ai = onForm ? at : at - 1; if (ai >= 0 && ai < (int)E.ATR.size()) x.atr = E.ATR[(size_t)ai]; }
        if (!onForm) { x.cx = E.cxAt(at) ? E.cxAt(at) : E.cxAt(at - 1);                                // (1.10.0) the price chart's Cx on this candle or the one before (0 in the Range pane)
            const auto it = E.inside.find(E.T[(size_t)at]); if (it != E.inside.end()) x.in = it->second; }
        if (!onForm && E.mode == VOL && at >= 0 && at < (int)E.T.size()) {   // (1.15.0) the other panes' word, the candles after it, who led the large orders
            x.tick = E.tick; const long long t0 = E.T[(size_t)at];
            const auto ti = E.tv.find(t0); if (ti != E.tv.end()) { x.tvOk = true; x.tv = ti->second; }
            const auto bi = E.bsv.find(t0); if (bi != E.bsv.end()) { x.bsOk = true; x.bsV = bi->second.first; x.bsTrap = bi->second.second; }
            for (int j = at + 1; j < n && (int)x.nx.size() < 10; ++j) { if (E.deadBar(j)) break; vrd::Cd q; q.o = E.Oo[(size_t)j]; q.h = E.Hh[(size_t)j]; q.l = E.Ll[(size_t)j]; q.c = E.Cc[(size_t)j]; x.nx.push_back(q); }
            if (x.tvOk && x.tv.kind == 1) for (int j = at - 1; j >= 0 && j >= at - 12; --j) { const auto tj = E.tv.find(E.T[(size_t)j]); if (tj != E.tv.end() && tj->second.kind == 1 && tj->second.end == x.tv.end) { x.again = true; break; } }
            { std::vector<const tvr::Row*> rows; for (int j = at; j >= 0 && j >= at - 30; --j) { const auto tj = E.tv.find(E.T[(size_t)j]); rows.push_back(tj == E.tv.end() ? nullptr : &tj->second); if (!rows.back()) break; } vrd::leadOf(rows, x); } }
        vrd::Out o = (!onForm && E.deadBar(at)) ? vrd::Out() : (E.mode == VOL ? vrd::volPlain(x, vrd::volumeRead(x)) : vrd::toPlain(vrd::rangeRead(x), true));   // (1.12.0) the Volume read: how much / orders / icebergs, no verdict (VRRead 1.3.0)
        if (o.ok && !onForm && E.mode == RANGE && E.ds) { const int ds = E.rAt(at);   // (1.33.0, 10:02 CT "the bar indicates demand (or supply )coming from a pullback") a coloured bar's read says so; the sentence on its shape stays
            if (ds) { if (o.verdict == -ds) o.ex.clear();   /* (review) a sentence for the other side ("Buyers rejected the new low." under a red bar) is left out */ o.verdict = ds; o.head = ds > 0 ? "Demand on the pullback" : "Supply on the pullback"; const std::string w = ds > 0 ? "Watch: holds above this candle's low -> buyers stay in control." : "Watch: stays under this candle's high -> sellers stay in control.";
                if (o.ex.size() >= 2) o.ex.back() = w; else o.ex.push_back(w); } }
        // (1.9.0, Rassul 2026-11-19 18:31-18:35 CT "those info boxes for the range and vol are missing. add them back", "ok but color so it looks nice. build")
        // the numbers next to the read again, in his 11-14 order - Max on top, the consecutive count, green, red; the other colour's row shows "-"
        if (o.ok) { const std::string pr = E.mode == VOL ? "BV" : "BR"; const bool dead = !onForm && E.deadBar(at);
            auto row = [](const std::string& l, const std::string& a, int c) { vrd::Row r; r.lab = l; r.a = a; r.ca = c; return r; };
            o.rows.clear();
            {   const ThStat ts = dead ? ThStat() : thStat(E, onForm ? n : at, onForm ? form : nullptr);   // (1.18.0) Thrust + PIC / VolInc + Change on top, gold
                const bool vm = E.mode == VOL;
                // two rows (a "PIC 2.62x" cell beside Thrust made the numbers column too wide for a ~300 px read - it vanished at 284 px)
                const std::string sr = dead ? std::string("-") : stripRow(E, onForm ? n : at, onForm ? form : nullptr);   // (1.38.0) was thText(ts.a) = / the average of 14
                o.rows.push_back(row(vm ? "VolInc" : "Thrust", sr, sr != "-" ? 3 : 2));
                o.rows.push_back(row(vm ? "Change" : "PIC", thText(ts.b), std::isfinite(ts.b) ? 3 : 2)); }
            o.rows.push_back(row(pr + "Max", dead ? "-" : fm(s.mx()), dead ? 2 : (s.mx() >= SHOW_MIN_LV ? 3 : 0)));
            o.rows.push_back(row(pr, dead ? "-" : fm(s.all), dead ? 2 : 0));
            // (1.18.0) the pane fits 4 rows (66 px): the new Thrust row would push BRR / BVR out, so the candle's OWN colour row is shown alone - a green
            // candle "BRG <n>", a red one "BRR <n>" (the other colour's row was always "-"); nothing is lost
            o.rows.push_back(s.green ? row(pr + "G", !dead ? fm(s.same) : "-", !dead ? 1 : 2) : row(pr + "R", !dead ? fm(s.same) : "-", !dead ? -1 : 2)); }   // (1.6.0, Rassul 21:15-21:17 CT "more human readable and simplified", "lets do this") three plain lines, no numbers
        if (o.ok) {   // (1.5.0, Rassul 2026-11-17 08:35-08:44 CT "a split with the left having a verdict and human readable explanation and the right side to have
            // the data points") LEFT: the verdict line, then plain-English sentences word-wrapped (most important first); RIGHT: the numbers
            auto tw = [&](const std::string& q) { return v.textW ? v.textW(q) : (int)q.size() * 6; };
            int rh = th + 2; if ((H - 2) / rh < (int)o.rows.size() && (H - 2) / (th + 1) >= (int)o.rows.size()) rh = th + 1;   /* (1.18.0) 1 px tighter when that is what fits the 5 number rows */
            const int y0 = v.t + 1, fit = (H - 2) / rh;
            const unsigned vc = o.verdict == 1 ? C_UP : o.verdict == -1 ? C_DN : o.verdict == 2 ? C_TXT : C_BOXLN;
            const int headW = tw(o.head) + (o.why.empty() ? 0 : 6 + tw(o.why));
            int wk = 0, wa2 = 0, wb2 = 0; for (const vrd::Row& r : o.rows) { wk = std::max(wk, tw(r.lab)); wa2 = std::max(wa2, tw(r.a)); wb2 = std::max(wb2, tw(r.b)); }
            const int dataW = o.rows.empty() ? 0 : wk + 12 + wa2 + 14 + wb2;
            int x0 = v.readX; spt::Cols cl = spt::cols(v.r - x0 - 4, dataW, headW);
            if (fit >= 1 && cl.leftW > 0) {
                newRead = true;
                auto put2 = [&](const std::string& t, int xx2, int y, unsigned col, bool bold) { if (t.empty()) return 0; Prim q; q.bold = bold; q.text = t; q.col = col; q.x0 = xx2; q.x1 = xx2 + tw(t); q.y0 = y; q.y1 = y + rh; P.push_back(q); return tw(t); };
                // (1.5.2) the verdict wraps (at most 2 lines) so a long one no longer pushes the numbers out
                // (1.5.3, Rassul 2026-11-17 14:23-14:25 CT "are all of these indicators defaulting to the current" -> "i'll go with your recommendation") the verdict
                // starts with the candle's time, like the Reversal Read ("2:21 PM Quiet"), so it is plain which candle is read; the forming candle reads "Now"
                const std::string pre = onForm ? std::string("Now ") : (at < (int)E.LT.size() && E.LT[(size_t)at] > 0 ? vrd::clock12(E.LT[(size_t)at]) + " " : std::string());
                const std::string hd = pre + o.head;
                // (1.14.0) the volume-model question column (Volume read only): full when the read keeps 220 px, short when it keeps 150, else none
                const bool hasQ = !o.headQ.empty() && o.exQ.size() == o.ex.size();
                int qW = 0; bool qFull = false;
                if (hasQ) { int wf = tw(o.headQ), ws = tw(vrd::shortQ(o.headQ)); for (const std::string& q : o.exQ) { wf = std::max(wf, tw(q)); ws = std::max(ws, tw(vrd::shortQ(q))); }
                    if (cl.leftW - (wf + 8) >= 220) { qW = wf + 8; qFull = true; } else if (cl.leftW - (ws + 8) >= 150) qW = ws + 8; }
                const int xT = x0 + qW, lw = cl.leftW - qW; std::string lastQ;
                auto tagQ = [&](const std::string& q, int y) { if (!qW || q.empty() || q == lastQ) return; lastQ = q; put2(qFull ? q : vrd::shortQ(q), x0, y, C_LABEL, false); };
                const std::vector<std::string> HL = spt::headLines(hd, o.why, lw, std::max(1, std::min(2, fit - 1)), tw); const int nh = (int)HL.size();
                for (int i = 0; i < nh; ++i) { const int y = y0 + i * rh; const std::string& h = HL[(size_t)i];
                    if (i == 0) tagQ(o.headQ, y);
                    if (i == 0 && h.compare(0, hd.size(), hd) == 0) { put2(pre, xT, y, C_TXT, true); put2(o.head, xT + tw(pre), y, vc, true); if (h.size() > hd.size() + 1) put2(h.substr(hd.size() + 1), xT + tw(hd + " "), y, C_TXT, true); }
                    else put2(h, xT, y, C_TXT, true); }
                std::vector<std::string> EX;
                if (!hasQ) { EX = spt::wrap(o.ex, lw, fit - nh, tw); for (size_t i = 0; i < EX.size(); ++i) put2(EX[i], xT, y0 + (int)(i + (size_t)nh) * rh, C_TXT, false); }
                else for (size_t k = 0; k < o.ex.size(); ++k) {   // sentence by sentence, so each question sits on the first line of its sentence
                    const int left = fit - nh - (int)EX.size(); if (left <= 0) break;
                    const std::vector<std::string> W = spt::wrap(std::vector<std::string>(1, o.ex[k]), lw, left, tw); if (W.empty()) break;
                    for (size_t i = 0; i < W.size(); ++i) { const int y = y0 + (int)(EX.size() + (size_t)nh) * rh; if (i == 0) tagQ(o.exQ[k], y); put2(W[i], xT, y, C_TXT, false); EX.push_back(W[i]); } }
                if (cl.dataOn) {
                    const int xb = x0 + cl.leftW + spt::GAP, ca = xb + wk + 12, cb = ca + wa2 + 14;
                    auto colOf = [](int c) -> unsigned { return c == 1 ? C_UP : c == -1 ? C_DN : c == 2 ? C_LABEL : c == 3 ? C_GOLD : C_TXT; };   // (1.9.0) 3 = gold (a Max of 10+)
                    { Prim e; e.fill = true; e.x0 = xb - 13; e.x1 = xb - 13; e.y0 = y0 + 2; e.y1 = std::min(v.b - 3, y0 + std::max(nh + (int)EX.size(), std::min(fit, (int)o.rows.size())) * rh); e.col = 0x00374151; P.push_back(e); }
                    for (size_t i = 0; i < o.rows.size() && (int)i < fit; ++i) { const vrd::Row& r = o.rows[i]; const int y = y0 + (int)i * rh;
                        put2(r.lab, xb, y, C_LABEL, false); put2(r.a, ca, y, colOf(r.ca), i == 0 || r.ca != 2); put2(r.b, cb, y, colOf(r.cb), true); }   // (1.9.0) grey labels; values bold (a grey - plain)
                }
            }
        }
    }
    if (box && !newRead) {                                                              // the 1.2.0 read box (a narrow pane / the chart scrolled back): the last CLOSED bar
        const int rows = 6, rh = std::max(8, std::min(th + 1, (H - 2 * BOX_PAD) / rows));   /* (1.18.0) 6 rows: + Thrust / PIC (VolTH / Change) */ const int bh = rows * rh + 2 * BOX_PAD;
        const int x0 = bxL, y0 = v.t + std::max(0, (H - bh) / 2), x1 = bx1, y1 = std::min(v.b, y0 + bh);
        Prim bg; bg.fill = true; bg.x0 = x0; bg.y0 = y0; bg.x1 = x1; bg.y1 = y1; bg.col = C_BOXBG; P.push_back(bg);
        const int E4[4][4] = { {x0, y0, x1, y0}, {x0, y1, x1, y1}, {x0, y0, x0, y1}, {x1, y0, x1, y1} };
        for (const auto& e : E4) { Prim ln; ln.fill = true; ln.x0 = e[0]; ln.y0 = e[1]; ln.x1 = e[2]; ln.y1 = e[3]; ln.col = C_BOXLN; P.push_back(ln); }
        const bool vol = E.mode == VOL; const std::string pre = vol ? "BV" : "BR";
        // (1.2.0) the bar the box reads: the one under the mouse (a closed bar, or the forming bar = index n), else the last closed bar
        const bool onForm = pick == n && form != nullptr; const int at = pick >= 0 && pick < n ? pick : n - 1;
        const bool have = onForm || at >= 0; const Stat s = onForm ? E.forming(*form) : at >= 0 ? E.S[(size_t)at] : Stat();
        struct Row { std::string k, val; unsigned col; };
        const ThStat ts = have ? thStat(E, onForm ? n : at, onForm ? form : nullptr) : ThStat();   // (1.18.0)
        const Row R[6] = { { vol ? "VolInc" : "Thrust", have ? stripRow(E, onForm ? n : at, onForm ? form : nullptr) : std::string("-"), C_GOLD }, { vol ? "Change" : "PIC", thText(ts.b), C_GOLD },
                           { pre + "Max", have ? fm(s.mx()) : "-", s.green ? C_UP : C_DN }, { pre, have ? fm(s.all) : "-", C_TXT },
                           { pre + "G", have && s.green ? fm(s.same) : "-", C_UP }, { pre + "R", have && !s.green ? fm(s.same) : "-", C_DN } };
        auto tw = [&](const std::string& q) { return v.textW ? v.textW(q) : (int)q.size() * 6; };
        for (int k = 0; k < 6; ++k) {
            const int y = y0 + BOX_PAD + k * rh; if (y + rh > y1) break;
            Prim a2; a2.text = R[k].k; a2.col = C_TXT; a2.x0 = x0 + 5; a2.x1 = a2.x0 + tw(R[k].k); a2.y0 = y; a2.y1 = y + rh; P.push_back(a2);
            Prim b2; b2.bold = true; b2.text = R[k].val; b2.col = R[k].col; b2.x1 = x1 - 5; b2.x0 = b2.x1 - tw(R[k].val); b2.y0 = y; b2.y1 = y + rh; P.push_back(b2);
        }
    }
    return P;
}

inline std::string statusText(const Engine& E, const std::string& mkt, const std::string& sym, int spb)
{
    const bool vol = E.mode == VOL; const std::string pre = vol ? "BV" : "BR"; char b[200];
    std::string o = std::string("VERSION,") + VERSION + "\nPANE," + (vol ? "Volume" : "Range") + "\nMARKET," + mkt + "\nSYMBOL," + sym + "\nBAR_SECONDS," + std::to_string(spb) + "\nBARS," + std::to_string(E.V.size()) +
        "\nRULES,count of bars in a row before the bar with a smaller value (all bars / same colour); Max = the larger; cap 99+; number on closed bars with Max >= " + std::to_string(SHOW_MIN) + "; box = the last closed bar\n";
    const int n = (int)E.V.size(); int big = 0; for (const Stat& s : E.S) if (s.mx() >= SHOW_MIN) ++big;
    o += "NUMBERED," + std::to_string(big) + "\n";
    { int bx = 0, big12 = 0, all = 0, br = 0; for (int i = std::max(1, n - 100); i < n; ++i) { const double r = E.stripAt(i, nullptr); if (!std::isfinite(r)) continue; ++all; if (stripPrinted(r) >= STRIP_BOX - 1e-9) { ++big12; if (E.stripMark(i, nullptr)) { ++bx; if (!E.stripPivot(i, nullptr)) ++br; } } } const double r = E.stripAt(n - 1, nullptr);
      o += std::string("STRIP,") + (vol ? "volume / the bar before's" : "range / ATR 8 of the bar before") + ",box from 1.2 on a pivot related candle or a break (1.40.0),breaks known " + std::to_string(E.brB.size()) + ",last closed bar " + (std::isfinite(r) ? stripText(r) : std::string("-")) + ",boxed " + std::to_string(bx) + " (by a break only " + std::to_string(br) + "; 1.2+ " + std::to_string(big12) + ") of the last " + std::to_string(all) + "\n"; }
    if (E.hlOn) { int cnt[MK_CB + 1] = { 0 }; std::string last; int shown = 0;
        for (int i = n - 1; i >= 0; --i) { const Mk m = E.markOf(i); if (!m.code) continue; ++cnt[m.code]; if (m.code >= MK_P && shown < 8) { ++shown; last = "MARK," + std::to_string(E.T[(size_t)i]) + "," + std::to_string(i < (int)E.LT.size() ? E.LT[(size_t)i] : 0) + "," + mkText(m.code) + "," + (m.dir > 0 ? "G" : "R") + "\n" + last; } }
        o += "MARKS,1.3.0,CB " + std::to_string(cnt[MK_CB]) + ",SR " + std::to_string(cnt[MK_SR]) + ",Bk " + std::to_string(cnt[MK_BK]) + ",Sw " + std::to_string(cnt[MK_SW]) + ",Rev " + std::to_string(cnt[MK_REV]) + ",Ct " + std::to_string(cnt[MK_CT]) + ",P " + std::to_string(cnt[MK_P]) +
             ",big50 " + std::to_string(cnt[MK_BIG]) + ",BO " + std::to_string(cnt[MK_BO]) + ",level days " + std::to_string(E.lvDay.size()) + ",Cobs read " + std::to_string(E.cobs.size()) + "\n" + "WY,1.8.0 Bk / Sw from the price chart's marks file," + (E.wyLines < 0 ? std::string("no file - no Bk / Sw") : std::to_string(E.wyLines) + " Bk / Sw read") + "\n"
             + (vol ? "OTHERS,1.15.0 lsTurn vread " + (E.tvRows < 0 ? std::string("no file") : std::to_string(E.tvRows) + " candles") + ",lsRevRead bsv " + (E.bsvRows < 0 ? std::string("no file") : std::to_string(E.bsvRows) + " candles") + "\n" : std::string())
             + "CX,1.10.0 " + (vol ? std::string("Cx from the price chart's marks file,") + (E.wyLines < 0 ? std::string("no file - no Cx") : std::to_string(E.wyCx()) + " Cx read") : std::string("no Cx in the Range pane (Cx = climactic volume)")) + "\n"
             + "AR,1.11.0 " + (vol ? std::string("no AR in the Volume pane (AR = a range bar)") : std::string("AR from the price chart's marks file,") + (E.wyLines < 0 ? std::string("no file - no AR") : std::to_string(E.wyAr.size()) + " AR read")) + "\n" + last; }
    if (E.hlOn) { int g = 0, r = 0; for (int i = 0; i < n; ++i) { const int h = E.highlight(i); if (h > 0) ++g; else if (h < 0) ++r; }
        o += "HIGHLIGHT,1.1.0 grey bars; BO / BD with range >= 1.2 x ATR(13) of the bar before, every PB Rev and CoB Rev bar green / red,signals read " + std::to_string(E.hlRaw.size()) + " + " + std::to_string(E.hlLocal.size()) + ",green " + std::to_string(g) + ",red " + std::to_string(r) + "\n"; }
    if (E.mode == VOL) { std::string last; int k = 0; for (int i = n - 1; i >= 0 && k < 6; --i) if (E.svAt(i)) { ++k; last += "SRVB," + std::to_string(E.T[(size_t)i]) + "," + std::to_string(i < (int)E.LT.size() ? E.LT[(size_t)i] : 0) + "," + (E.svAt(i) < 0 ? "LOW" : "HIGH") + "\n"; }
        int nb = 0; for (int i = 0; i < n; ++i) if (!E.svAt(i) && E.srbAt(i)) ++nb;
        o += "STOPRUN_BARS,1.28.0 coloured only (in the candle's colour, its BVMax on it): the stop-run bar of a ZigZag pivot (the pivot candle or the " + std::to_string(SRV_BACK) + " before it) with BVMax " + fm(SRV_MIN) + ", the biggest volume; and Price Wave's SR / SRc candles (LRA_SRT_); the rest grey,pivot bars " + std::to_string(E.svN) + ",Price Wave SR candles " + std::to_string(E.srB.size()) + " read (" + std::to_string(nb) + " more coloured)\n" + last; }   // (1.28.0)
    if (E.mode == RANGE) {   // (1.27.0) the R / B bars and the ATR lines
        int rg = 0, rr = 0, bg = 0, br = 0; std::string lastRb; int shown = 0;
        for (int i = n - 1; i >= 0; --i) { const int r = E.rAt(i), q = E.bAt(i); if (r > 0) ++rg; else if (r < 0) ++rr; if (q > 0) ++bg; else if (q < 0) ++br;
            if ((r || q) && shown < 6) { ++shown; lastRb = "RBW," + std::to_string(E.T[(size_t)i]) + "," + std::to_string(i < (int)E.LT.size() ? E.LT[(size_t)i] : 0) + "," + (r ? "R" : "") + (q ? "B" : "") + "," + ((r ? r : q) > 0 ? "G" : "R") + "\n" + lastRb; } }
        char z[512]; std::snprintf(z, sizeof z, "RB,1.27.4 grey bars; R only (no B since 1.27.4) after the range test (range > the bar before's and > ATR 3; ATR 3 just crossed above ATR 8); R within 4 candles (the pivot included) and 1 ATR 8 of its pivot and closing past the prior candle's high / low,R green %d,R red %d,B green %d,B red %d,ATR3 %.2f,ATR8 %.2f ticks,ZigZag %s\n",
            rg, rr, bg, br, E.A3.empty() ? 0.0 : E.A3.back(), E.A8.empty() ? 0.0 : E.A8.back(), E.zd > 0 ? "up-leg" : E.zd < 0 ? "down-leg" : "none");
        if (!E.ds) { o += z; o += lastRb; }
        else { std::string ld; int sh = 0; const Engine::Acc ac{ E };   // (1.33.0) the coloured bars = the trigger
            for (int i = n - 1; i >= 1 && sh < 6; --i) { const int d = E.rAt(i); if (!d) continue; ++sh; const int pv = d > 0 ? E.pUp[(size_t)i] : E.pDn[(size_t)i];
                std::snprintf(b, sizeof b, "DSW,%lld,%lld,%s,vol %.1f,range %.1f,pivot %lld\n", E.T[(size_t)i], i < (int)E.LT.size() ? E.LT[(size_t)i] : 0LL, d > 0 ? "G" : "R", stripPrinted(rgr::volRatio(ac, i)), stripPrinted(rgr::rangeRatio(E, ac, i)), pv >= 0 ? E.T[(size_t)pv] : 0LL); ld = b + ld; }
            o += "DS,RangeRLogic " + std::string(rgr::VERSION) + " the coloured bars = demand / supply on a pullback = the Buy / Sell trigger: both strips boxed (1.2+); the candle's colour; low under the last down pivot candle's high and less than 1 ATR 8 above its low; close above the middle of the candle" + std::string(!rgr::DS_POC ? "" : "; close above its own POC (" + std::string(E.pocMust ? "not loaded = not coloured, " + std::to_string(E.pend.size()) + " waiting for it" : "not loaded = skipped") + ")") + "; the first of its pivot; red = the mirror,green " + std::to_string(rg) + ",red " + std::to_string(rr) + "\n" + ld; } }
    for (int i = std::max(0, n - 5); i < n; ++i) { const Stat& s = E.S[(size_t)i]; std::snprintf(b, sizeof b, "LAST,%lld,%s,%.10g,%sMax=%s,%s=%s,%s%s=%s\n", E.T[(size_t)i], s.green ? "G" : "R", E.V[(size_t)i], pre.c_str(), fm(s.mx()).c_str(), pre.c_str(), fm(s.all).c_str(), pre.c_str(), s.green ? "G" : "R", fm(s.same).c_str()); o += b; }
    return o;
}

} // namespace vrr
