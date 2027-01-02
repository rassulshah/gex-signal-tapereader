// SweepCobLogic.h -- lsSweepCob / lsSweepCobZig 1.0.0 (2026-11-29): the "sweep Cob" pane and its ZigZag. SDK-free; every rule and
// the layout live here (tests_sweepcob/t_swc.cpp).
//
// Rassul 2026-11-29 16:08 CT: "create an indictor, its purpose is to look for a cob especially when levels are swept. for example, lets say
//   lon lo or S1 is swept, and an upwave occurs, when that upwave occurs and is a big upwave with a significant distance ratio, it will
//   possibly be a cob".  16:14 "lets use a distance ratio of 1.8. also watch the pullbacks after ward, they should hold by not going below
//   the origin of the cob and they should be small like .7 or less and that would be lvp".  16:18 "1. yes [S1 / S2 / R1 / R2 count]
//   2. complete  3. either  4. just on the indicator".  16:20 "i also need a corresponding zig zag like i am currently using".  16:23 "go".
// Reference = his RTL custom indicator Distance_Ratio_updn: ZigZag Oscillator, Use High / Low, Min Price Change 3 Bars;
//   uppivot ? dist / (average rotation size of the last 20 up legs) : dnpivot ? -dist / (average of the last 20 down legs) : 0.
//
// RULES (all decided when the wave is COMPLETE = the ZigZag turned off it on a closed bar; nothing is ever changed afterwards)
//   ZigZag   High / Low, 3 bars: an up wave turns down on a bar whose LOW is below the lows of the previous 3 bars (a down wave turns up on
//            a HIGH above the previous 3 highs); a strictly higher high (lower low) moves the wave's extreme.
//   ratio    the wave's size (origin pivot to its own pivot) / the average size of the previous 20 waves of the same direction (5+ needed).
//   sweep    bullish: the wave's origin low is below a level and its pivot high back above it (1.89.0, Rassul 2026-12-11 "price pane should be
//            consistent with the indicator": the Cob pane's lsCobSignal test; the pivot bar no longer has to CLOSE above it - the 2026-11-15
//            close rule is dropped so both show the same Cobs). Mirror for a bearish wave.
//            Levels: the 3-hour S1 / S2 (R1 / R2) standing at the origin bar when the origin is the 3-hour swing's extreme, and - both
//            pivots in RTH - the session's key levels ONL PDL PFL LonLO PWL AsiaLO PHL (ONH PDH PFH LonHI PWH AsiaHI PHH); exactly the
//            level sets and tests of lsCobSignal 1.12 (cobs::Htf, klv::compute reused, not re-written).
//   at the extreme (1.0.3) bullish: the origin's low is below the HIGH of the LOD bar = the bar holding the session's low so far (the session
//            runs from 5:00 PM CT; as of the confirming bar). Bearish: the origin's high is above the LOW of the HOD bar.
//   Cob      a sweep AND ratio >= 1.8 AND at the extreme.
//   pullback the next waves the other way after a Cob, the first 3: one that trades through the Cob's origin ends the look ("Fail" on
//            that wave); one that holds the origin and has a ratio <= 0.7 is an Lvp.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "RangeRLogic.h"   // (1.92.0) the Range Read R (shared with lsRangeRead / VolRangeLogic 1.27.3)
#include "WaveStory.h"        // (1.2.0) the read right of the last candle: Trend + one event line (break / level / shortening)
#include "PullOfLogic.h"       // (1.47.0) the order-flow letters
#include "CobSignalLogic.h"   // cobs::Htf / HSnap (3-hour S / R), klv::compute (key levels), svl::classify (sessions)
#include "SessPocs.h"          // (2.58.0) the prior session's POC / LPoc
#include "AlignRead.h"        // (2.0.0) the rotations-in-sync gate (aln), shared with lsBreakout / lsCobSignal
#include "BarStopRun.h"       // (2.6.0) bsr::calls / cobRuns: a Cob needs a stop run on the wave before it

namespace swc {
static const char* const VERSION = "2.81.0";   // 2.81.0 (Rassul 2027-01-02 09:58 CT "switch the positions where the candle chips are on top of the rotation chips", 09:59 "build"): the Trend row, CobBoxLogic 1.33.0
// was static const char* const VERSION = "2.80.0";   // 2.80.0 (Rassul 2027-01-01 20:07 CT "if the range isnt 1.2 but it increases , we can show a smaller circle", gold Dec 30 8:15 PM): the small circle (bsSmall)
// was static const char* const VERSION = "2.79.0";   // 2.79.0 (Rassul 2027-01-01 19:42 CT "remove rule 7 and rule 6 or if there is a rally and there is a pullback that is 50% or more within the next 3 dnwaves ..."): the circle and the Buy / Sell - no hourly candle any more; the VWAP side OR a 50% pullback after a Rly (bsRly)
// was static const char* const VERSION = "2.78.0";   // 2.78.0 (Rassul 2027-01-01 19:18 CT "remove the rule about the poc", crude Dec 30 8:03 PM): the trigger of the circle and the Buy / Sell no longer looks at the candle's own POC (RangeRLogic 1.11.0)
// was static const char* const VERSION = "2.77.0";   // 2.77.0 (Rassul 2027-01-01 15:52 CT, ES Dec 18 7:45 AM: "you cannot have a dn rly when the hourly background candle is green"): a Rly, the easier one too, stands only while the hourly candle behind its high / low has its colour (rlyBg); the hour turns against it = the Rly goes, and what hangs off it. 15:56 CT "lets also align bo and bd with the hourly candle along with buy and sell signals": a BO / BD, a Buy / Sell and the trigger circle too, at their own close and after it (hourOk); CBO / CBD as before (the turn after a swept level, the daily chip its way). The hourly candle being asked of every BO / BD, the VWAP / chip / sweep list of 2.73.0 is always met
// was static const char* const VERSION = "2.76.0";   // 2.76.0 (Rassul 2027-01-01 15:41 CT "for the automated block profile , lets remove the blocks for now"): the blocks of the automatic block profiles (the boxes with their ratios and the coloured left border) are not drawn; the POC, LPoc, T1 and T2 lines stay, a POC / LPoc line starts at its wave's first candle. Nothing else changes: the profiles are still worked out, the POC is picked as before. WB_DRAW brings them back
// was static const char* const VERSION = "2.75.0";   // 2.75.0 (Rassul 2027-01-01 15:33 CT "Tor needs to be less than 100%"): a Tor's pullback stays short of the origin - one that reaches or trades past it (100% and more, as printed) is no Tor and gets no R after it. Was (2.3.0, 2026-12-17 "so a low is allowed but not a close"): a wick past the origin counted. Every chart
// was static const char* const VERSION = "2.74.0";   // 2.74.0 (Rassul 2027-01-01 13:56 CT, GC Dec 31 11:54 AM / 12:00 PM "the bar on the left is part of a dnwave and the bar on the right look like the breakout because its part of the upwave and meets the conditions of the bo"): a BO / BD candle must be in a wave of its own side at its close (the up wave runs to it); one that is not does not use the swing up, so the next candle that passes gets the badge
// was static const char* const VERSION = "2.73.0";   // 2.73.0 (Rassul 2027-01-01 10:13 CT "so lets do this vwap or chip up or green hourly candle"): a BO / BD on the wrong side of the VWAP with the hourly chip not its way counts too when the HOURLY CANDLE is its colour at that close (hrCandle = the candle behind the 3-minute candles); the sweep as before. About 97% of all swing breaks are a BO / BD now (was 80%). The Buy / Sell rule "the last signal should have been a BD" (2.58.0) sees the added ones too
// was static const char* const VERSION = "2.72.0";   // 2.72.0 (Rassul 2027-01-01 09:56 CT, 6E's 3:36 PM candle of Dec 31 "why isnt the volume strip ratio green for this bar", 09:59 "this is the pivot", the 3:21 PM swing high it went through): every candle that breaks the last swing counts as a break for the Volume and the Range strips (swingBreaks, brkPost), also without the VWAP / the hourly chip its way. The BO / BD badges are unchanged
// was static const char* const VERSION = "2.71.0";   // 2.71.0 (Rassul 2026-12-31 20:13 CT "when both rly and bo is true on the same bar , create a combined badge instead of having 2 badges"): a Rly whose high is the BO candle = one badge: the BO / BD / CBO / CBD badge with the Rly's blue box as the left part of its first line (in italic for the easier Rly), the level and the Thrust under them as before. Was: the BO / BD alone
// was static const char* const VERSION = "2.70.1";   // 2.70.1 (Rassul 2026-12-31 17:46 CT "poc and lpoc are always part of the bpoc and thbpoc should be displayed for the rly"): every block profile is the same: the POC / LPoc of the added ones (an easier Rly, a wave of 2.9 ATR) are levels of a Buy / Sell like the others; no T1 / T2. A profile whose volume was not there at the start is loaded in a shut market too (from draw), and all of them fit one update (WP_BUDGET_BARS)
// was static const char* const VERSION = "2.70.0";   // 2.70.0 (Rassul 2026-12-31 14:27 CT "there is an easier version of Rly that i want you to show", 14:28 "you can use a different Rly badge by making it italic"): THE EASIER Rly, 3-minute chart, the name in italic (rlyEasyOf, Wave::rlyE). It has a block profile, POC and LPoc (14:37 "anytime you have a rly , pfrofile it"), but no test, target or chip; the Rly as before, its badge first (14:36)
// was static const char* const VERSION = "2.69.0";   // 2.69.0 (Rassul 2026-12-31 11:44 CT "we should show the block profiel and poc and lpoc on this wave , so we will use a rule where if it is 2.9 or more or distance ratio is 1 or more like it is  now, display the block profile"): the 3-minute chart: every wave of 2.9 average candles or more has its block profile, POC and LPoc too (blockWaves), beside the Rly / Cob / BO / BD waves of 1.0x or more as before (these no longer lose it after the 12th of the session). The added ones have no T1 / T2 and are no level of a Buy / Sell (WavePoc::extra)
// was static const char* const VERSION = "2.68.0";   // 2.68.0 (Rassul 2026-12-31 08:28 CT "add the candle background now to the 4hr htf chart using daily candles as the background"): lsPriceWaveHTF draws the daily candles (5 PM to 5 PM) behind its 4-hour candles, as the hourly ones on the 3-minute chart
// was static const char* const VERSION = "2.67.1";   // 2.67.1 (Rassul 2026-12-31 07:31 CT "the warning line about jobless claims dissappeared , it should stay at least 10 min after the event", 07:33 "infact lets update to 15 min") WarnLine 1.1.0: a report stays on the warning line 15 minutes after its release
// was static const char* const VERSION = "2.67.0";   // 2.67.0 (Rassul 2026-12-31 06:20 CT "I want to define markedown - it is the alignment of the the daily and the 4 hr. in the directionof the daily rottion and current candle", 06:21 "the 4 hour shows an up gray rotation that is unconfirmed and has red candles  so i ti sstill bearish", 06:27 "now lets align it with the hourly as well, look for the same rotaiton and last hourly candle close is red and its close is below session vwap", 06:40 "when markets are in markdown , you will add MD to the RS Line  before the up or dn chip", 06:42 "you can split tha tchip in half"): phaseOf / lastHour, "MD" / "MU" on the RS line (CobBoxLogic 1.32.0)
// was static const char* const VERSION = "2.66.2";   // 2.66.2 (Rassul 2026-12-31 05:40 CT "i cant see the poc in the candle. make it white and dont extend it"): the background candle's POC line white, inside its own candle only; 05:54 "the current style with glowing edges", "make the [wick] more prominant": the body (open to close) with an edge that glows into it, the wick 3 px and light; the 3-minute candles in their own colours over it
// was static const char* const VERSION = "2.66.1";   // 2.66.1 (Rassul 2026-12-30 21:48 CT "the candle background is not visible .. make the background slightly more visible"): the background candles about half as bright again (C_H30_UP / DN / WICK)
// was static const char* const VERSION = "2.66.0";   // 2.66.0 (Rassul 2026-12-30 21:13 CT "allow touch to count", on the ES Buy trigger of 9:09 PM whose low was exactly the LPoc 7387.00): a swing that TOUCHES the Vpoc / LPoc / the prior session's POC or LPoc to the tick counts as having reached it (was: a tick past it)
// was static const char* const VERSION = "2.65.1";   // 2.65.1 (Rassul 2026-12-30 19:50 CT "i did but i dont see the candles"): the background candles' settings are read with getParameters (the chart's copy has blank controls), on and hourly by default
// was static const char* const VERSION = "2.65.0";   // 2.65.0 (Rassul 2026-12-30 17:46 - 17:55 CT "do you remember the background i had asked for to have a multi hour candle", "yes hourly default which should match the hourly candles on an hourly chart", "in the hourly candle have the hourly poc for it also", "make the white line more subtle and make the candle background less noticable", mockup "Hourly candle POC mockup v4.html"): the background candles darker, their POC back as a thin grey line (each runs on through the next candle, 18:10 "extend the prior bar poc for the current bar"), a 4-hour choice
// was static const char* const VERSION = "2.64.0";   // 2.64.0 (Rassul 2026-12-30 15:27 CT "add the square on the BO badges if they meet rule 4 about Its volume is at least 1.2x the candle before it"): the break square on every BO / BD / CBO / CBD badge whose candle has 1.2 times the volume of the candle before; no VWAP, no range rule any more
// was static const char* const VERSION = "2.63.0";   // 2.63.0 (Rassul 2026-12-30 11:04 CT "for breakouts that close above vwap and breakdowns that close below vwap , have a square , similar to the circle that we have for reversals"): the break square, brkSq
// was static const char* const VERSION = "2.62.0";   // 2.62.0 (Rassul 2026-12-30 10:53 CT "the volume and range strip , we are highlighting only the reversals but lets also highlight the breaks"): the break candles (every BO / BD / CBO / CBD the engine finds) go to the Volume and the Range pane (brkPost, LRA_BRT_). Nothing drawn here changes
// was static const char* const VERSION = "2.61.0";   // 2.61.0 (Rassul 2026-12-30 10:14 CT "update that it shows the green circle only on close above session vwap"): the trigger dot - green only when its candle closed over the Session VWAP, red only when it closed under it (bsSide, the Buy / Sell badge's own check). The trigger itself, the Range pane's coloured bars and the badges are the same
// was static const char* const VERSION = "2.60.0";   // 2.60.0 (Rassul 2026-12-29 19:13 CT "i see the vpoc but no lpoc", 19:47 "its still not displayed", 19:49 "go", 19:51 "bascially when you show the vpoc , show the lpoc"): the LPoc lines live (LiquidityColumn 1.22.0): in the forming candle too, a line ends in the candle that hit an order placed after the last close (LwPt inside a candle), and a wave without a big order shows the most smaller ones (weak: a line, never the level of a Buy / Sell). 2.59.0 (Rassul 2026-12-29 18:39 CT "add a square chip under the arrows that indicate if the the candlefor each chip is currently green on red") CobBoxLogic 1.31.0: the daily / 4-hour / hourly candle now under each arrow of the Trend row. 2.58.1 (2026-12-29 17:28 CT, NQ after days without a recorder) SessPocs.h 1.0.1: a prior session's POC stands no longer than the session after it can last. 2.58.0 (Rassul 2026-12-29 15:47 - 15:48 CT "add a line for the piror session and ensure it is in the levels also .  for example , the day session went to London poc and then reversed", "also add the LPoc for the prior session"): the prior session's POC and LPoc (SessPocs.h, the session chart's file) are levels of a Buy / Sell: LnPoc, LnLPoc ...; 16:05 CT "for there to be a sell signals , the last signal should have been a  BD not a BO": a Sell needs a BD / CBD as the last breakout, a Buy a BO / CBO (lastBrk)
// was static const char* const VERSION = "2.57.0";   // 2.57.0 (Rassul 2026-12-29 15:44 CT, his 4-hour ES chart: "add the bar poc for each candle so i dont need a seperat indicator"): the bar POC (2.27.0: a white 1 px dash as wide as the candle spacing) on lsPriceWaveHTF too
// was static const char* const VERSION = "2.56.0";   // 2.56.0 (Rassul 2026-12-29 11:50 - 12:05 CT): a Buy / Sell counts the PULLBACK's PS / CR (the Options Profile, LRA_OPZ_) and the DAY's (the Limit Profile's band, LRA_PCB_); 2.54.0 / 2.55.0 (never installed) took only the day's
// was static const char* const VERSION = "2.55.0";   // 2.55.0 (Rassul 2026-12-29 10:15 CT "add another requirement that the buy or sell needs to be within 3 bars of the pivot"): RangeRLogic 1.10.0; + the independent review he asked for at 10:08 (a Buy / Sell is no longer written as "no level" too early: BsClock, bsStep)
// was static const char* const VERSION = "2.54.0";   // 2.54.0 (Rassul 2026-12-29 09:15 CT "lets have a signal column instead that indicates Buy and Sell signals ... stay for a max of 15m", 09:49 "for all markets so it needs to mention the name of the market", 09:38 "i want some band for this put support or call resistant level", 09:39 "yes buyild"):
//   the newest Buy / Sell is posted for the Options Profile's Signal column (encSig, LRA_BSA_<MKT>), the last swing low / high for the Limit Profile's PS / CR band (LRA_SWG_); a Buy / Sell's PS / CR is the zone that band shows (LRA_PCB_)
// was static const char* const VERSION = "2.53.0";   // 2.53.0 (Rassul 2026-12-29 09:07 CT) the strip's "Signal" row says "Setup" (CobBoxLogic 1.30.0)
// was static const char* const VERSION = "2.52.0";   // 2.52.0 (Rassul 2026-12-29 08:54 CT "this bar never swept vpoc", 08:55 "did the pivot sweep the vpoc ?"): a Vpoc / LPoc counts only when the swing really traded past it (no "near enough") and its line was still on the chart
// was static const char* const VERSION = "2.51.0";   // 2.51.0 (Rassul 2026-12-29 07:39 CT "no , it needs to be above vwap  for bullish and then needs vpoc lpoc cr or ps"): VWAP is the side only (bsSide), no longer a level
// was static const char* const VERSION = "2.50.0";   // 2.50.0 (Rassul 2026-12-29 05:08 CT "i agree that location matters , we should require at least 1 level , either lpoc, vpoc, cr/ps zone with 1.5 or more  or vwap"; 05:09 "lets build this but have Vpoc instead of POC"): a Buy / Sell badge needs a level its swing reached (bsLevel) and names it on line 2
// was static const char* const VERSION = "2.49.0";   // 2.49.0 (Rassul 2026-12-28 15:59 CT "update the block profile only when the distance ration is 1 or more"): blockDr
// was static const char* const VERSION = "2.48.0";   // 2.48.0 (Rassul 2026-12-28 14:57 CT "yes"): sweeps count for a CBO / CBD until 4:00 PM on every market, not only to the day session's end (SWEEP_TO4)
// was static const char* const VERSION = "2.47.0";   // 2.47.0 (Rassul 2026-12-28 13:55 / 13:58 CT): a CBO / CBD after every new low / high past a key level, not only the first one (SWEEP_ONCE false); 14:03 "would only count if it was a completed close": the chips' dash only by a finished candle's close (NEG_LIVE false)
// was static const char* const VERSION = "2.46.0";   // 2.46.0 (Rassul 2026-12-28 12:15 CT "lets limit to 2 signals in the signal line - cbo and rly"): the Signal row shows no Cob (CobBoxLogic 1.29.0); the chart's badges are unchanged
// was static const char* const VERSION = "2.45.0";   // 2.45.0 (Rassul 2026-12-28 11:12 CT "lets go back to the chips ,  the up chip cannot have a close below a prior bar low  even if the rotation is up so in this case it can be a gray dash
// until it is reinstated with a close above a prior bar high"): the daily, 4-hour and hourly chip = the ZigZag's direction, "-" while the newest close outside the candle before it (since the ZigZag's pivot) is against it (CHIP_NEG, legNeg)
// was static const char* const VERSION = "2.44.0";   // 2.44.0 (Rassul 2026-12-28 11:06 CT "doesn't it already ?", on whether a BO / BD goes by the hourly chip): the hourly rotation of a BO / BD = the third chip (ltfAt) on that candle
// was static const char* const VERSION = "2.43.0";   // 2.43.0 (Rassul 2026-12-28 10:30 CT "the third chip should be hourly"): the Trend row's third chip = the hourly candles' ZigZag (LTF_P 3600, was the 30-minute); the Rly
// goes by the same chip: daily, 4-hour and hourly
// was static const char* const VERSION = "2.42.0";   // 2.42.0 (Rassul 2026-12-28 09:32 CT "basicaly the rly signal needs all the chips to be up or dn"): the 3-minute Rly needs the daily, the 4-hour AND the 30-minute chip
// its way at the candle that confirms it (rlyOf, ltfAt); the Signal row the same (CobBoxLogic 1.28.0). 09:46 / 09:48 CT: a BO / BD needs the VWAP, the hourly rotation OR a sweep (BRK_SWEEP), not the daily chip
// was static const char* const VERSION = "2.41.0";   // 2.41.0 (Rassul 2026-12-28 09:13 / 09:15 CT "lets simplify the chips.  just look at the rotation to see if it is up or dn", "no other rules,  either the zigzag is up or dn"): the daily, 4-hour and 30-minute chip = the way that chart's ZigZag line goes, nothing else (CHIP_ZZ, legOf): no confirming close, no close through the prior candle, no 2-candle turn, no "-". The daily / 4-hour charts' ZigZag lines keep their colour from the start (legWaveOk). AlignRead 1.9.0 (ALN6). And 09:20 / 09:21 CT "the CBO and CBD should not be prhh or prhl", "it should be either a key level like session overnight daily weekly etc.": a CBO / CBD needs a swept Asia, London, overnight, prior day, prior full session or weekly level (cboLevels)
// was static const char* const VERSION = "2.40.0";   // 2.40.0 (Rassul 2026-12-28 08:07 / 08:09 CT "so its zig zag up ,  there was a close above the dn pivot high  and as the zig zag is continuing up, there is no close below a prior bar low ...", "why is dec 22 and 23 down ?"): the daily chip stays up while the ZigZag is up and no day closes under the prior day's low (a low under the 2 days before no longer makes it "-"); down = the mirror
// was static const char* const VERSION = "2.39.0";   // 2.39.0 (Rassul 2026-12-28 07:50 / 07:52 CT "cbo of aisa low is no longer valid because asia low stops were taken by london", "we are going to completely align with the daily rotation ... cbo reuqires daily rotation to also be up"): a CBO / CBD needs the daily chip its way (as the Rly and the Cob) and a level nobody had traded through before the last push into that turn (SWEEP_CLEAN)
// was static const char* const VERSION = "2.38.0";   // 2.38.0 (Rassul 2026-12-28 07:36 CT, copper's daily candle circled: "the clos below the prior bar low  negatest the rotation up on the chip"): the daily chip - a confirmed up rotation is "-" from a close under the prior day's low (today: a 3-minute close) until a close over the prior day's high; down = the mirror; the 4-hour and 30-minute chips unchanged
// was static const char* const VERSION = "2.37.0";   // 2.37.0 (Rassul 2026-12-27 21:53 CT "lets now add the buy and sell badges,  if the demand bar closes above vwap , show buy , if it is below vwap , show sell"; 22:38 "lets keep it simple for now.  i'll just try it the way it currently is"): Buy over a green trigger candle that closed above the Session VWAP, Sell under a red one that closed below it (bsSide); no sweep filter
// was static const char* const VERSION = "2.36.0";   // 2.36.0 (Rassul 2026-12-27 21:32 CT "then lets add above a mid range close"): the trigger dot - RangeRLogic 1.9.0, the close past the middle of the candle
// was static const char* const VERSION = "2.35.0";   // 2.35.0 (Rassul 2026-12-27 10:04 CT, crude Dec 23 evening "i see a lot of breakdown waves but no purple lines") blockWaves: the BO / BD waves of the last 5 sessions keep their POC and LPoc lines (they went when the next RTH session opened; only Rlys / Cobs stayed)
// was static const char* const VERSION = "2.34.0";   // 2.34.0 (Rassul 2026-12-27 05:48 CT "below the rs box , dynamically a warning line", 05:54 "yes") the warning line (WarnLine.h) on the 3-minute price chart; nothing changed in this file
// was static const char* const VERSION = "2.33.0";   // 2.33.0 (Rassul 2026-12-27 05:43 CT "add a rule for the cbo for there to be a close above the breakout level in the same wave ... the cbo has to close above or there needs to be a green bar that closes above in the same wave"): CBO_CLOSE
// was: 2.32.0 (Rassul 2026-12-27 05:11 CT "when CBO  or CBD badges are not with trend make them dimmer or gray"): the CBO / CBD badge is grey when the daily chip was not its way at that candle (dailyOk; "-" = grey too)
// was: 2.31.0 (2026-12-26, Rassul 20:31 CT with a crude chart "the cbo wave has a poc but no lpoc"): an LPoc whose orders were pulled keeps its line up to the candle that saw them gone (before, the whole line went), and no LPoc comes after price passed the wave's origin (20:39 CT "where is this purple line coming from ?")
// was: 2.30.0 (2026-12-26, Rassul 19:01 CT with a gold chart "its messed up"): the words of the POC / LPoc / T1 / T2 lines never on a candle, a wave line, a badge or a block profile (clearWords); no clear place = the line alone
// was static const char* const VERSION = "2.29.0";   // 2.29.0 (2026-12-26, the review Rassul asked for at 16:23 CT): RangeRLogic 1.8.1, the late POCs from draw too, the POC / LPoc lines never over the Options Profile's columns
// was static const char* const VERSION = "2.28.0";   // 2.28.0 (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): each profiled wave's two TARGET lines, blue: T1 = the price with the most big orders resting past the wave's end up to its 1.27 extension, T2 past that up to the 1.68
// was static const char* const VERSION = "2.27.0";   // 2.27.0 (Rassul 2026-12-26 13:30 - 13:31 CT "the barpoc is being showin on the rs block at the top", "it is also being shows over the net gext and the options profile sections"): the 3-minute price chart draws each candle's own POC itself (a white dash, as his IRT indicator MaxPriceVol) - only on the candles, never over the RS box, the Options Profile's columns, the calendar or the HOD / LOD table; scrolled back, no line runs into the columns on the right
// was static const char* const VERSION = "2.26.0";   // 2.26.0 (Rassul 2026-12-26 13:21 CT "now i want you to put a dot on bars that qualify for the trigger"): a dot in the middle of every candle that qualifies for the trigger (RangeRLogic: the same bars the Range pane colours) - green = buy, red = sell, a thin white ring
// was static const char* const VERSION = "2.25.0";   // 2.25.0 (Rassul 2026-12-26 12:08 - 12:28 CT "i want to change the liqudity rule.  i want it to match the poc rule", "there was a breakdown wave , a vpoc line , and a lpoc line", "yes and cbo waves too", "yes like that", "look for lpocs 50% to origin", "so 95% is in range and vald"; mockup lpoc_line_fit): on the 3-minute chart every wave with a block profile (Rly, Cob, BO / BD, CBO / CBD) gets its LPoc line too - purple, from the wave to the first candle that reaches it, as the POC line; the LPoc comes from the Liquidity column (LRA_LWL_)
// was static const char* const VERSION = "2.24.0";   // 2.24.0 (Rassul 2026-12-26 12:13 CT "remove any painted trigger code, remove the blue dot or any dot code", "we have our trigger already so we dont need any other trigger"): the painted trigger candle, the trigger dot, the Buy / Sell badge and the blue square at the end of the test line are out, code and all; the breaks, tests, waves and records are the same
// was static const char* const VERSION = "2.23.2";   // 2.23.2 (Rassul 2026-12-26 11:19 - 11:20 CT) RangeRLogic 1.8.0: on the 3-minute price chart a candle whose POC is not loaded is not the trigger (as in the Range pane)
// was static const char* const VERSION = "2.23.1";   // 2.23.1 (Rassul 2026-12-26 11:00 CT "add another rule that the low has to be below 1 atr from the dnpivot low and vice versa") RangeRLogic 1.7.0: the trigger candle within 1 x ATR 8 of its pivot
// was static const char* const VERSION = "2.23.0";   // 2.23.0 (Rassul 2026-12-26 10:00 CT "we will color a range bar green when it has a badge on price and volume and its low is below a dnpivot high and close above its poc or red when its vice versa", 10:03 "also only 1 green bar per pivot", 10:04 "the green bar is the buy trigger and the red bar is the sell trigger"): RangeRLogic 1.6.0 - the Buy / Sell after a pullback test is the Range pane's coloured bar of that pivot (any candle until the next pivot, not only the first 4; the pullback still has to be deeper than half of the move on the 3-minute chart); the clean-sweep rule for a CBO / CBD (09:49) is in the code but OFF (SWEEP_CLEAN); 10:19 "i dont want to see buy or sell badges on the chart", 10:22 "however you can color the bar after a pb test badge", "by bar, i mean candle": no Buy / Sell badges and no dots, that candle is painted bright green / red from its close on
// was static const char* const VERSION = "2.22.0";   // 2.22.0 (Rassul 2026-12-25 20:35 CT "can we use ratios that are based on waves from the same session because if it using 20 consecutive waves it will use smaller overnight waves which will make the am waves look very big with large ratios", 20:42 "ok") a wave's price ratio and volume ratio = the wave / the mean of the last 20 same-way waves of its own SESSION (Asia, London, the day session, after the close - zzd::sesPart; the days before included), so the Cob's 1.8x, the Rly's 1.0x and the tests go by it too; the 4-hour and daily charts keep the last 20 waves. (20:42 "i also want to go back to CBO not requiring the daily rotation and it would be displayed instead of BO") the first breakout after a key level sweep is a CBO / CBD whatever the daily chip says, on the chart and on the Signal row (CobBoxLogic 1.25.0); a Cob, a Rly and a stop run still need the daily
// was static const char* const VERSION = "2.21.2";   // 2.21.2 (21:02 CT "i want to turn it back where CBO requires the Daily otherwise its just a BO") the 2.21.0 rule again: the first breakout after a sweep without the daily chip is a BO / BD. 2.21.1 (20:50 CT "lets turn it back for BO and CBO", picked "Undo tonight's rule 5") the first breakout after a sweep without the daily chip is not drawn again. 2.21.0 (Rassul 2026-12-24 20:16 CT "yes" to fixing the 4-hour key levels before the restart) a higher time frame chart takes ONH / ONL, LonHI / LonLO, AsiaHI / AsiaLO, PDH / PDL from the 3-minute chart of the same contract (KeyLvPost.h: LRA_KLV_<SYMBOL>, kept in SweepCob\\keylv-<SYMBOL>.txt) instead of from its own candles; a day the 3-minute chart never saw shows none of them; an overnight pivot names no level that was still being made. (20:23 CT "modify rule 5 to include It's the first breakout after that sweep") the first breakout after a key level sweep is a BO / BD when the daily chip is not its way (it was not drawn). Before:
// was static const char* const VERSION = "2.20.0";   // 2.20.0 (Rassul 2026-12-24 19:14 CT "we changed 3 hour to 4 hr charts instead", 19:29 "yes move to 4h") the 3-hour frame is 4 hours everywhere (aln::HTF_P): lsPriceWaveHTF on a 240-minute chart shows its pullback tests and posts its P / LPoc to the 3-minute chart ("4H P"), the timeline for lsCobSignal; R1 / R2 / S1 / S2 from 4-hour candles; the Buy / Sell / R after a test closes past its candle's own volume POC again (RangeRLogic 1.5.0, 19:32 CT "a close above the bars poc")
// was static const char* const VERSION = "2.19.1";   // 2.19.1 (Rassul 2026-12-24 18:46 / 18:48 CT "we have rules for BO and BD that are differnt right", "yes.. take it off Boand BD"): a BO / BD goes by its own rules alone (the swing, the range, the VWAP or the hourly colour), the daily chip only for CBO / CBD, Cob, SR, Rly; 18:49 "remove stop runs from the signals, we will only have cob CBO and Rly there" (CobBoxLogic 1.23.0)
// was static const char* const VERSION = "2.19.0";   // 2.19.0 (Rassul 2026-12-24 17:06 CT "change the sort from rs to trend") the strip at the top: 3 green chips left, 3 red chips right (CobBoxLogic 1.22.0)
// was static const char* const VERSION = "2.18.0";   // 2.18.0 (Rassul 2026-12-24 10:59 - 11:03 CT "there needs to be a close above the dnpivot high unless the dnpivot is a green bar which closes above the prior bar high", "keep the zig zag gray untill the rotaiton is confirmed. the chip for the dly will just be \"-\""): the daily, 4-hour and 30-minute chips = the newest ZigZag leg, "-" until a close confirms it (legWalk); the daily chart's ZigZag grey until then; no flip on a 3-minute close
// was static const char* const VERSION = "2.17.9";   // 2.17.9 (Rassul 2026-12-24 10:27 CT "update 3h to 4h chip , also update rly to be consistent with 4h instead") the Trend row's second arrow and the Rly's second chip = the 4-HOUR (H4_P): daily, 4-hour, 30-minute; the 3-hour timeline is still worked out and posted (LRA_ALN_) for lsCobSignal. 2.17.8 (Rassul 2026-12-24 10:18 CT "we are going to align the signals withe the dly rotation ... the starting point will be the dly rotaion chip") the 3-minute chart's SR, Cob, BO / CBO and Rly print only the daily chip's way (dailyOk); the Signal row never shows one against the chip over it (CobBoxLogic 1.21.0). 2.17.7 (Rassul 2026-12-24 09:43 CT "include CBO in the Signal ,  it says for upto 1hr", 09:44 09:46 "align it with the daily and 3h.. so the rly occurs when the daily and 3 hr are aligned so both have the up chips . then we can the signals line to include Rly also") (1) a 3-minute Rly needs the DAILY and the 3-HOUR chip its way when its wave is confirmed (was: the 60-minute rotation); (2) the RS box's Signal row: the newest of SR, CBO / CBD, Cob and Rly, for 1 hour (CobBoxLogic 1.20.0). 2.17.6 (Rassul 2026-12-24 08:57 CT "lets use the 30 min 3 bar rotation", 08:58 "basically the 3 min will instead refer to 30 min instead") the Trend row's third arrow = the 30-minute chart (ltf30): daily, 3-hour, 30-minute. 2.17.5 (08:45 CT "the 3min up is incorrect.. we have too many of those") it was the VWAP trend (built, never installed). 2.17.4 (Rassul 2026-12-24 08:28 CT "dont put the price in the badge") the 3-hour chart's key-level badges: the name without the price. 2.17.3 (Rassul 2026-12-24 08:23 CT "create a third chip forthe ltf 3m") the RS box's Trend chip: a third arrow, the 3-minute chart (CobBoxLogic 1.19.0). 2.17.2 (Rassul 2026-12-24 08:09 CT "this is missing a 6E at the top and the alignment needs to be improved") the RS box (CobBoxLogic 1.18.0): bright names, a frame for every market, text in the middle of its row, equal columns
// was static const char* const VERSION = "2.17.1";   // 2.17.1 (Rassul 2026-12-23 23:01 CT "at the top we have chips for daily rotation and the hourly , update the hourly to 3h") the RS box's Trend row: the second arrow = the 3-hour colour (2.12.9 - 2.17.0: the hourly); nothing else changes
// was static const char* const VERSION = "2.17.0";   // 2.17.0 (Rassul 2026-12-23 14:56 CT "we can have an alternative which is the hourly rotation with favorable close like we had before", 15:01 "Let's just use these rules", 15:11 the universal trigger "only when there is a pullback test that is deeper than 50 percent") Buy / Sell after a pullback deeper than 50%; a BO / BD needs the VWAP or the hourly colour; the Rly's earlier rules are back (with the 1.0x ratio); (14:42 CT) the bigger moves before the newest wave for lsOptionsProfile (LRA_PBM_), nothing drawn changes; 2.16.1 (14:12 CT "bo can be on top again") BO / CBO over the candle, BD / CBD under it; 2.16.0 (Rassul 2026-12-23 13:34 CT "lets simplify the rules", 13:38 "simplify for Rly also") BO / BD: a green candle over the last swing high (a wick counts), a bigger range than the candle before, closing above the VWAP; CBO / CBD: after a swept key level, no VWAP needed (brkSignals). Rly: a wave over the last swing high with a close above the VWAP, printed ratio 1.0 or bigger (rlyOf). No hourly colour on either; one break badge rule for all waves (the Rly's own B is off).
// was static const char* const VERSION = "2.15.3";   // 2.15.3 (Rassul 2026-12-23 12:08 CT, his ES chart: the Rly badge sat on the calendar) a pivot's badges keep off the Event Calendar: beside the pivot when it is right above; 2.15.2 (Rassul 2026-12-23 08:36 CT) the RS box right next to the Options Profile, the calendar right of it (its room: LRA_ECF_); 2.15.1: 2.15.1 (Rassul 2026-12-23 08:18 CT "the sot dn needs to be compared with a consecutive sot dn in order to consder the sot badge .. because the prior sot was blue"): a SoT only when the thrust just before it was on the same side; 2.15.0 (Rassul 2026-12-22 10:44-10:45 CT "i want you to implement SoT, which stands for shortening of the trhust , a badge that is displayed when a level is swept and the sot decreases and the bars high is above the prior thrust bars low and momentum is higher than the prior momentume low at the prior thrust", "the key level should also have had stops", "so it wasnt run before.. or this sweep is deeper" - SoT-badge-mockup.html; 10:50 CT "Once you get the SoT remove Rly and Tgpoc and BO badges": the Rly, TgPoc and BO / BD badges of that same move are not drawn): the SoT badge under a low (green) / over a high (red) with the level it swept - see sotOf()
// was static const char* const VERSION = "2.14.0";   // 2.14.0 (Rassul 2026-12-21 18:40 CT "when i move the mouse on 3m ltf , it shows on the session chart , but not vice versa", 18:41 "yes"): the price under the mouse on the Session Candles chart (lsSessionCandles 1.5.0, LRA_XHS_<market>) is drawn on the 3-minute / 3-hour / daily price chart as a thin grey line while the mouse is there (1.5 s)
// was static const char* const VERSION = "2.13.9";   // 2.13.9 (Rassul 2026-12-21 11:33 CT "while you are doing this i want to piroritize the the walkback method finding the poc int he 50-80% retracement level.. do you understand"): the block profile's POC = 1) the walk-back window POC 50-80% back, 2) else the busiest price 50-80% in a highlighted block, 3) else the busiest 50-80% (2.13.7 had the block first)
// was static const char* const VERSION = "2.13.8";   // 2.13.8 (Rassul 2026-12-20 10:15 CT [GC Wed 12/16 7:51 PM Rly] "add the retracement amount like 58% to the blue poc line befoe p and rename p to poc , show mockup", 10:17 "this is good enough" [the right-aligned label], 10:20 "y"): the blue line's label reads "<how far back>% POC <price> \xB7 <lots>" (3-hour: "<how far back>% POC <price>"), e.g. "67% POC 3690.0 \xB7 25"; placement unchanged (right end of the line)
// was static const char* const VERSION = "2.13.7";   // 2.13.7 (Rassul 2026-12-20 07:55 CT [HG Fri 12/18, the 9:27 AM Cob ONL 1.8x] "why is there no line from the plock profile green box for the cob ?  was there no busy price from 50-80?", 07:59 "yes", 08:04 "you need to find the 50-80% poc , first using the walk back method, then using the block method - which is finding the pice in the highlighted block, then just selecting the buisines price in that zone"): 08:08 "lets switch this up,  find the 50-80% poc , first using the block , then walk back , then busiest price": P is always 50-80% back - 1) the busiest price 50-80% back inside any highlighted block (08:10 "it can be any highlighted block": green or blue), 2) the walk-back: the first window whose POC is 50-80% back (a POC deeper than 80%, e.g. the sweep's own volume at the origin, no longer stops it), 3) the busiest price 50-80% back, 4) nothing traded there: the busiest deeper than 50%; (08:13 "draw the left border of the block profile the same color as the zig zag") the block profile's left border = a 2 px line in its ZigZag's colour (HG: 5.4255, 63 lots at the 9:06 sweep, -> 5.4310, 54 lots, 74% back, in the green 2.4x block = what held the 9:36 pullback)
// was static const char* const VERSION = "2.13.6";   // 2.13.6 (Rassul 2026-12-19 21:36 CT [6E Thu 12/17, Cob PDH / Cob PHL] "why do these cobs dont have block profiles", 22:25 "yes" to "keep profiles for the last 5 days instead (up to 40 waves)"): the 3-minute block profiles cover the last BLOCK_DAYS (5) RTH sessions, the newest WB_MAXW_LTF (40) Rly / Cob / BO waves (was: the last RTH session, 12)
// was static const char* const VERSION = "2.13.5";   // 2.13.5 (Rassul 2026-12-19 21:21 CT "1) you can round it to 1.8 right ?" - the HG 12/18 9:21 AM BO in a 1.77x wave): the BO / BD against the hourly compares its wave ratio as the chart shows it, rounded to 1 decimal (1.75 and up = 1.8x)
// was static const char* const VERSION = "2.13.4";   // 2.13.4 (Rassul 2026-12-19 20:26 CT "even if it is a lower high , it can be a test of  the sweep  because many times there is a sweep of a fresh level with stops and then multiple tests prior to a cob", 20:27 "Rest of the session", "Build now as Cob?", 20:28 "as long as the frist trade takes out the stops and then the cob high is abvoe the low of the uppivot"): a Cob can start at a TEST of an earlier fresh sweep (testOf), shown "Cob?"
// was static const char* const VERSION = "2.13.3";   // 2.13.3 (Rassul 2026-12-19 19:37 CT "what would it be for eth cl example and the earlier hg exampel i gave you", 19:40 "i'll go with your recommendation"): line 2 of the BO / BD badge names the key level swept at the turn before the break first (brkSwept: CL 12/18 9:54 BD -> PDH, swept by the 9:24 high; HG 12/18 9:21 BO -> ONL, swept by the 9:09 low), then the level it closed through (brkLevel), then "Swing"
// was static const char* const VERSION = "2.13.2";   // 2.13.2 (Rassul 2026-12-19 18:11-18:18 CT, CL 9:54 AM BD hidden by the green hourly: "i think we need an exception to show bo or bd after a sweep", "what if showing the BD only when it is part of a big wave ? like in this case it is 1.8", "do it and build"; 18:34 "a big wave that has within it a close that takes out the session vwap", "the second line of the breakout or breakdown can mention the type of level and the current ratio ... moved to the third line"): BRK_BIG - a BO / BD against the hourly shows once its wave reaches 1.8x and a candle of it closed beyond the Session VWAP (789, Fail 36%, 1.33 first 51%); the BO / BD badge: line 2 = the level it broke (brkLevel, else Swing), line 3 = its Thrust (study 7 markets Sep 15 - Dec 18: 984, Fail 37% / 1.33 first 50% vs the hourly-aligned BOs 52% / 45%; the sweep exception 295, 56%, halves 66 / 47 - not built)
// was static const char* const VERSION = "2.13.1";   // 2.13.1 (17:40 CT "i think get rid of cbo , we already have breakout": CBO_ON off - the badge reads BO / BD) (Rassul 2026-12-19 17:17 CT "update so that cob is required to make a higher high": COB_HH_ON on - a Cob's pivot beyond the swing the decline into its sweep began at; 17:21 CT 6E screenshot "i need to see the breaks clearly and i think the badge is interfering withother badges, so put the breakdown badge above the bar and vice versa": BRK_FLIP - the BD / CBD badge over its candle, the BO / CBO badge under it)
// was static const char* const VERSION = "2.13.0";   // 2.13.0 (Rassul 2026-12-19 14:39-14:48 CT "what if rule 3 was changed to aligned with the hourly rotation", "lets do it so it has a breakout", "i think we should alos require a cob to make a higher high  for bullish and a lower low for bearish. add the condition", "so im going to be lookin for a sweep that leads to a breakout or a cob that makes a higher high , both need to be aligned with the hourly and hold the pullback ... we will call the breakout that is coming from the sweep a CBO"; form: CBO sweep "Like the Cob", higher high "The high it fell from", Cob hourly "Hourly rotation", pullback "Mark the hold"): the BO / BD candle no longer needs the Session VWAP close (BRK_VWAP); a BO / BD wave whose origin swept a key level with its stops reads CBO / CBD (Wave::cbo); a Cob makes a higher high / lower low (COB_HH_ON, makesHH) and is drawn when the hourly colour points its way (COB_GATE_HR, hrTimelineOf) instead of the 60-minute close
// was static const char* const VERSION = "2.12.9";   // 2.12.9 (Rassul 2026-12-19 13:45 CT "update the 3hr rotatin to instead be the hourly instead."): on the 3-minute chart the rotation gate (Rly, BO / BD, their pullback tests, Buy / Sell, break line, TgPoc, Tpoc / TLpoc arrows), the Signal chip's Rly and the Trend chip's second arrow use the HOURLY colour (hrKey .. hrReader) instead of the 3-hour; the Price Wave pane reads it from LRA_ALN1_<MKT>; the 3-hour timeline is still worked out and posted (LRA_ALN_) for lsBreakout / lsCobSignal
// was static const char* const VERSION = "2.12.8";   // 2.12.8 (Rassul 2026-12-19 13:29 CT "so the cob will also need a 60 min confirmation right ?", 13:31 "if we will use a 30min or 60 min confirmation ?" -> 60-min, 13:37 "yes"): a Cob is drawn once the 60-MINUTE candle holding its confirming candle closes with it (the 30-minute one no longer counts; cobHtf); the background candles default to 60-min. Study (cob-filter-study, 375 drawn Cobs Aug-Dec 18, 7 markets): 30 or 60 = 3.6 a week per market, 18% Fail, 1.33 first 65%, 12 min after the confirming candle (median); 60 only = 3.1, 13% (halves 14 / 12), 73%, 24 min
// was static const char* const VERSION = "2.12.7";   // 2.12.7 (Rassul 2026-12-19 10:49 CT "also make the price wave so it works on 30 min and 60 min charts", 10:5x "Like the 3-hour" + "3-bar"): lsPriceWaveHTF (+ its panes) on a 30 / 60-minute chart runs the 3-hour rules - the ZigZag (3-bar) with pivot prices, the 3-hour Rly, its tests and R, the block profiles + P, Tpoc / TLpoc and the Buy / Sell badges (Engine::htf(): perSec >= 1800 with htfMode). (11:11 "having an hourly option for the 3 min chart backgrond instead of 30 min") the 3-minute chart's background candles: 30 or 60 minutes (setting "Candle period")
// was static const char* const VERSION = "2.12.6";   // 2.12.6 (Rassul 2026-12-19 09:25 CT [GC 12-18 7:48 AM Cob ONL, Fail] "this cob failed and i need a filter to make sure we have cobs that work.  try using either the 30m or 60m green candle. the idea is to show the cob only if at least the 30 min or 60 min candle associated with the wave closes green", 09:26 "test cobs to see if that makes a differentce", 09:3x "Candle it prints in"): THE COB FILTER - a Cob is drawn only once the 30-minute OR the 60-minute candle holding its confirming candle (the candle the Cob prints on) has closed green (bearish: red); both closed against it (or flat) = hidden, with what hangs off it (its pullback tests, R, Fail, Lvp, block profile, line, the Cob box); still forming = not drawn yet (cobHtf / cobHtfFilter, applied in liveView; 3-hour and slower charts unfiltered). (10:08-10:1x "30/60 close only") the stop-run requirement of 2.6.0 is dropped (srRule = false): 30 / 60-min close only, 521 Cobs 22% Fail vs both 191 Cobs 24%. (10:2x "add the close above the session VWAP requirement but sometimes it's an earlier bar in the wave that closes above the VWAP") + the Rly's VWAP close (any candle of the wave, or the 2 after its pivot): 375 Cobs, 18% Fail. Study (cob-filter-study.html, 256 Cobs, 7 markets, Aug-Dec 18): shown Cobs Fail 24%, hidden 57%, every market and both halves the same way; typical wait 12 min. (09:36 "i like this idea , build it , but include the wick and a faint white line representing the poc of the cande too") the 3-minute price chart also draws each 30-minute candle behind its 3-minute candles: translucent body, a white wick that stops at the body (09:44, 09:51), a solid white line at its volume POC (09:52) (h30Layout; setting "30-min candles")
// was static const char* const VERSION = "2.12.5";   // 2.12.5 (Rassul 2026-12-19 04:46-04:49 CT "i used irt profile tool , drew it from low to high and then moved the high point backward finding the poc below 50%", "go"): wavePocWalk - the automatic P (block profiles, the latest wave, the Tpoc) = his method: the wave's profile with its end moved back one candle at a time, the first window whose POC is deeper than the 50% - even deeper than 80% (04:53 "even if it is deeper than 80%"); none: the busiest 50-80% of the whole wave. GC 12-18 3:27 PM Rly 3671.0 (was 3672.0), 11:33 AM Rly 3665.6. The Block Profile tool keeps wavePocPick (its window is his)
// was static const char* const VERSION = "2.12.4";   // 2.12.4 (Rassul 2026-12-18 22:05 CT "lets update the poc just be the busiest node between the 50% and the 80%.. do you understand and would it identify the yellow line which is poc drawn manually", 22:1x "Strictly below 50%"): wavePocPick - P = the busiest price deeper than the 50% retracement and at most 80% back (exactly on the 50% does not count), nothing there = the busiest deeper than 50%; the boxes no longer pick P. GC 12-18 11:33 AM Rly: P 3665.6 (his yellow line; the 1:27 PM pullback low), was 3667.8. The Block Profile tool uses the same pick
// was static const char* const VERSION = "2.12.3";   // 2.12.3 (Rassul 2026-12-18 20:13-20:2x CT, GC 3:27 PM Rly P 3670.3 [9 lots] in a plain box: "are you sure it doesnt find the poc in a highlighted box ?", "when did i say this?  i thought the idea was to use the highlighted box"; 20:47 "keep it the way it is" after the pullback test [no rule beat the 61.8% line], 20:56 "lets update the poc to be within the box"): wavePocPick takes P from INSIDE the first highlighted box only (was: it or the box above it, 1.71.0 "the poc will be in it or in the box above it"); the 80% rule moves P into the next highlighted box only (was: it or the box after it). GC 3:27 PM Rly: P 3669.7 (8 lots, the cyan box), was 3670.3. The Block Profile tool uses the same pick
// was static const char* const VERSION = "2.12.2";   // 2.12.2 (Rassul 2026-12-18 19:35 CT, GC 3-minute "why doesn't this have the profile" [the 10:09 -> 10:27 AM Rly, 2.1]): the block profiles and the P of the Tpoc were built at most 4 waves per update (calc); after a restart on a closed market IRT calls calc about once, so only the day's 4 oldest waves got a profile. Now a budget of WP_BUDGET_BARS (1500) candles of volume at price per update - a whole day in one update - and a new P rebuilds the live view in the same update (was: on the next one)
// was static const char* const VERSION = "2.12.1";   // 2.12.1 (Rassul 2026-12-18 17:51 CT "why did you put so many decimals when gold only has 1.   you should follow the instrument" [GC 3-hour pivots printed 3739.600098]): pivotPx counts the tick's decimals with a tolerance of 1e-3 of the scaled tick - IRT's SYM_TICKINCR is a float (0.1 -> 0.100000001) and the 1e-9 test ran to 6 decimals; now GC 3739.6, ES 7379.50, CL 81.25, HG 5.1235, NG 4.123, 6E 1.07530
// was:    2.12.0 (Rassul 2026-12-18 17:08 CT "the zig zags should have price not the ratio" [GC 3-hour], 17:09 answer "3-hour only" [the 3-hour and the daily; the 3-minute keeps the ratios], "also you need to tpt the labels like tst  sp ut so they do not overlay the prices"): on the 3-hour and daily price charts each ZigZag pivot is labelled with its PRICE (pivotPx, the market's decimals) instead of the ratio; the Tst / Tpoc / Rly badges start 3 px past it
// was static const char* const VERSION = "2.11.0";   // 2.11.0 (Rassul 2026-12-18 15:01-15:06 CT "After it pulls back we should look for the universal trigger right ? If it is there put a compact buy badge on top of the candle", "Same with sell", "Yes" to buy-sell-badge-mockup.html; 15:03 "If both tlpoc and tpoc are true just show the deeper one", "You can track Both are tested, but just show one"): the R after a pullback test is drawn as a compact "Buy" (green, over the candle) / "Sell" (red, under it); a Tpoc + TLpoc pullback draws only the deeper badge (tpocShown / tlpocShown), both kept in the records
// was static const char* const VERSION = "2.10.0";   // 2.10.0 (Rassul 2026-12-18 11:39 CT "i want to add 1 more thing about the universal trigger .. for bullish , price needs to close above the poc of the candle and vice versa for bearish", 12:1x "Skip the POC check" when not loaded; 11:42 / 12:1x "i want the same rule for poc , basically if the lpoc or poc is more than 80, move it higher , but still below 50"): (1) THE UNIVERSAL TRIGGER's 6th condition - the R after the tests and the delta arrow need the close past the candle's own volume POC (RangeRLogic 1.2.0; Engine::cpocAt, the host reads IRT's candle POC for a candle that passed the other 5; not loaded = skipped); (2) THE 80% RULE for P (wavePocPick): a P deeper than 80% moves to the next highlighted box toward the extreme, still at or below the 50%
// was static const char* const VERSION = "2.9.0";   // 2.9.0 the DELTA ARROW = the universal trigger on the Tpoc / TLpoc (and 3-hour P / LPoc) pivot, delta no longer required, the ratio still shown (Rassul 2026-12-18 10:5x CT "Trigger only")
// was static const char* const VERSION = "2.8.0";   // 2.8.0 THE UNIVERSAL TRIGGER (Rassul 2026-12-18 09:55-10:01 CT "expansion after contraction from a pivot and confirms with a strong close", "we will use this as a universal trigger. you can update the R after the pullback tests"): the R after every test = RangeRLogic 1.1.0's R on the test pivot, every chart
// was static const char* const VERSION = "2.7.4";   // 2.7.4 the RS box: SR and Signal on one row, whichever came last (CobBoxLogic 1.16.0, Rassul 2026-12-18 08:13 CT); 3-hour key-level lines only where a candle sweeps them (08:15 CT "only display when they are being swept")
// was static const char* const VERSION = "2.7.3";   // 2.7.3 the price under the mouse on the banner board (LRA_XHP_) for the Session Candles pane (Rassul 2026-12-18 06:40 CT)
// was static const char* const VERSION = "2.7.2";   // 2.7.2 the Rly's break badge reads BO / BD (was "B") (Rassul 2026-12-18 06:28 CT "b dn BD should both be BD")
// was static const char* const VERSION = "2.7.1";   // 2.7.1 the SR candles on the banner board (LRA_SRT_) for the Volume pane (Rassul 2026-12-17 22:02 CT "color the stop run bars too")
// was static const char* const VERSION = "2.7.0";   // 2.7.0 overnight Cobs: the session key levels known at the origin (Rassul 2026-12-17 21:05-21:09 CT HG "why isn't this a cob", "yes")
// was static const char* const VERSION = "2.6.3";   // 2.6.3 the SR badge shows its BVMax ("SR 99+"); a Cob's stop run at its origin or up to 2 candles before (Rassul 2026-12-17 20:38 CT)
// was static const char* const VERSION = "2.6.2";   // 2.6.2 a BO / BD inside a drawn Rly: the Rly only (Rassul 2026-12-17 19:36 CT)
// was static const char* const VERSION = "2.6.1";   // 2.6.1 the previous session's SR badges after a fresh start (Rassul 2026-12-17 18:16 CT "fix it")
// was static const char* const VERSION = "2.6.0";   // 2.6.0 a Cob needs a stop run on the wave before it (srBefore; Rassul 2026-12-17 16:44-16:48 CT)
// was static const char* const VERSION = "2.5.0";   // 2.5.0 the stop run at every Cob origin (BarStopRun 1.5.0 cobRuns, nearestSwept; Rassul 2026-12-17 15:13 / 15:32 CT)
// was static const char* const VERSION = "2.4.2";   // 2.4.2 the SR badges white (green / red text) and on the banner board (LRA_SRX_) so lsHodLod keeps off them (Rassul 2026-12-17 15:13 CT)
// was static const char* const VERSION = "2.4.1";   // 2.4.1 BarStopRun 1.4.0: the climax spike SR candle (Rassul 2026-12-17 13:52 "go")
// was static const char* const VERSION = "2.4.0";   // 2.4.0 (Rassul 2026-12-17 10:49-10:51 CT "we are going to go back to the prior definition but require it to sweep a previously unswept level", "lets use this cob definition"): a Cob = the Dec 14 definition (1.95 - 1.99: the swept level, ratio 1.8, the 50-candle extreme, the shape, beats the prior wave) + the swept level still had its stops (2.1.0, CWH / CWL kept); NO rotation gate on Cobs or what hangs off them (Lvp, the tests of its pullbacks, its R, the Cob box / Signal chip; 2.0.4 - 2.3.2: showD). The 3-hour chart's Rly / BO gate = its 3-hour colour alone (as 2.3.2 on the 3-minute chart). lsCobSignal unchanged
// was static const char* const VERSION = "2.3.2";   // 2.3.2 (Rassul 2026-12-17 09:31-09:32 CT "right now breakouts and rly s need alignment with the dly and the 3hr, lets limit this just to the 3 hr", "yes go"): Rly, BO / BD and their pullback tests / R need only the 3-hour 3-MA colour their way (AlignRead 1.5.0); the Cob gate unchanged
// was static const char* const VERSION = "2.3.1";   // 2.3.1 (Rassul 2026-12-17 07:10-07:12 CT "you can have tpoc tlpoc for breakout waves , which means your can also have reversals", "go", "isn't this a breakout", "Yes, include it"; "since it is more, we will leave it" - the bigger-wave stop stays on printed ratios): Tpoc / TLpoc (and their R) on BO / BD waves (markTpoc / markTLpoc on parW; the 2nd pass's Tpoc / TLpoc come back; the host fills the BO / BD wave's P); a BO / BD after a weak close through the swing that closed back is the first again (brkSignals)
// was static const char* const VERSION = "2.3.0";   // 2.3.0 (Rassul 2026-12-17 05:41 CT "I want to modify the origin pullback so that it can have a low below the origin but has to close above it", 06:04 "so a low is allowed but not a close", "go" on keeping the rest alive to a close): Tor = its pivot may trade past the origin, no candle may CLOSE past it (markToi); the pullback that reaches the origin keeps its test and the look ends at the NEXT pullback wave (pullEnd; not stopped by "more distance than the Rly"); the TgPoc look ends at a close past the origin (with the Liquidity column 1.10.0: pullback / target rows end at a close)
// was static const char* const VERSION = "2.2.0";   // 2.2.0 (Rassul 2026-12-16 18:12 CT "lets go back to pullback , target (updto 1.68) and levels liquidity. on the ltf ... include waves that have breakouts even if they are not completed rly, so i know where to enter and exit , and we can have poc for breakout waves also", 20:15 "go"): 3-minute - a BO / BD wave (w.bko) gets its block profile and P like a Rly / Cob (blockWaves); the host posts LRA_PBX_ (the newest Rly / Cob or BO / BD wave) for lsLiquidityColumn
// was VERSION = "2.1.0";   // 2.1.0 (Rassul 2026-12-16 18:43-19:26 CT "it seems like when the stops are taken , we need to check for a change of behavior wave", "update the cob code also to only use levels that have stops", "that includes the indicators and and badges", "also the signals at the top..", "yes" to CWH / CWL): a Cob sweep counts a level only while it still had its STOPS - no candle traded a tick through it from the moment it was set up to the start of the push into the Cob origin (the staircase of lower highs into a low / higher lows into a high); the 3-hour S1 / S2 / R1 / R2 from their pivot bar; + this week's high / low (CWH / CWL) - CobSignalLogic 1.20.0 stopsLeft / keyFormT. Every Cob-based badge (Lvp, tests, R, TgPoc, block profile / P, the Trend box Signal row, the Liquidity column wave) follows
// was static const char* const VERSION = "2.0.9";   // 2.0.9 (Rassul 2026-12-16 16:29-16:53 CT "change the close above 3ma rule to close above the prior bar high", "lets go with this rule , it is pure priced based and then i want you to remove the moving average lines from the price wave indciator also", form "Keep the last colour", "Mockup first", prior-candle-colour-mockup.html, "ok"): the daily / 3-hour colour = the rotation + the close vs the PRIOR CANDLE (above its high = up, below its low = down, inside keeps - Engine::csC); the MA lines gone; (+ the re-test "Re-test, then switch") a Cob signals only 9:30 AM - 4 PM CT with the 3-hour with it and the daily not against it (AlignRead 1.4.0 showD)
// was static const char* const VERSION = "2.0.8";   // 2.0.8 (Rassul 2026-12-16 16:23 CT "make thinner , smaller font by 25% and slightly more transparent so i can see the candles"): the Rly / Cob boxes - the column narrower (wbColW), the ratio in 8 pt (was 10), the fills translucent (Prim::tr)
// was static const char* const VERSION = "2.0.7";   // 2.0.7 (Rassul 2026-12-16 14:10 CT "ok.. build" - the 2.0.6 review M1 / L2): once the market is closed (4 - 5 PM, Friday 4 PM - Sunday 5 PM) the last daily / 3-hour candle counts as closed on the line and the Trend row (mktClosed, closedWith, alignClosedNow); while a period is open, a 3-minute override in force colours the daily / 3-hour line's forming segment (ovInForce)
//        + (14:22 CT "to make it more compact , just show the ratio") the Rly / Cob boxes on the 3-minute chart show the ratio only, as on the 3-hour chart
// was static const char* const VERSION = "2.0.6";   // 2.0.6 (Rassul 2026-12-16 13:26-13:41 CT CL 3-hour screenshots "why is this gray ? it should be red", "and this should be green", "do you realize that the clolor is supposed to be red", "yes"; cl-3h-ma-colour-mockup.html): the 3-MA line keeps each candle's colour AS OF ITS CLOSE (Engine::rotC - a later 3-bar reversal no longer recolours the candles after its pivot); a close within half a tick of the MA counts with the wave (maSide - the line, the Trend row, the gates and the override side alike)
// was static const char* const VERSION = "2.0.5";   // 2.0.5 (Rassul 2026-12-16 10:31-11:00 CT, see alOverrides / AlignRead 1.3.0): a 3-minute close through the daily / 3-hour candle before the period that closed against its 3-MA puts that time frame back the other way (red / green) until the period ends - "The point is for the rotations to be in the same direction"; the 3-hour chart: its own 3-hour closes through the day before; the Trend row shows the colours in force now
// was static const char* const VERSION = "2.0.4";   // 2.0.4 (Rassul 2026-12-16 08:21 CT "i also want to get the cob signals right but i think the alignment has to be specifically with only the dly timefram rotation specifically", 08:22 "so basically the moving avg for the dly should be red meaning that the last close is below the 3ma and the rotation is dn", 08:31 "cobs require the daily to be favorable"): a Cob, its Lvp, its pullback tests (Tst / Tbo / Tor / Tpoc / TLpoc), their R, its test line and its TgPoc show when the DAILY colour (the last closed daily candle: 3-bar rotation + close vs its 3-MA) points the Cob's way - the 3-hour is not asked (View::gateC); grey = hidden. Rly, BO / BD and their pullbacks keep the daily + 3-hour rule. And (08:39 "why is this rotation gray, when the last close was below the 3ma and there was no 3 bar based reversal ?" - GC 3-hour, the forming candle after the 3644.6 low) the 3-MA colour follows the CONFIRMED 3-bar rotation (rotAt): the provisional opposite leg the dynamic ZigZag draws no longer turns it grey / the other colour - the MA line, closedMa / lastMaState (the Trend row's D / 3H, the posts, the gates).
// was static const char* const VERSION = "2.0.3";   // 2.0.3 (Rassul 2026-12-16 06:10-06:44 CT "the next step is to look for signals on the lower time frame starting with breakouts like this", 06:37 "this is a breakout to the downside with the 3hr and daily timeframe rotational alignement", 06:44 "i asked you to implement the signal"): the BO / BD breakout badge on the 3-minute chart (brkSignals), in the Trend row's direction only
// was static const char* const VERSION = "2.0.2";   // 2.0.2 (Rassul 2026-12-16): the daily chart's ZigZag ratios (zigRatios, 05:01-05:02 "the zig zags should have prices ... i dont see it on the dly price wave", "Same as 3-hour"); the 3-hour R1 / R2 / S1 / S2 and the 3-hour spring / upthrust of the Cob from the 3-bar ZigZag (CobSignalLogic 1.19.0 Htf::step3, 04:53 "using 3bar instead of 1 bar")
// was static const char* const VERSION = "2.0.1";   // 2.0.1 (Rassul 2026-12-16 04:46-04:51 CT): CobBoxLogic 1.14.0 - the RS box's top row named "Trend", the markets whose D and 3H do not agree dimmed (market selection)
// was static const char* const VERSION = "2.0.0";   // 2.0.0 (Rassul 2026-12-15 20:13 CT "signals need to consistent with the rotations, so update cob , bo , rly's etc. to show only when consistent . so the foundation or precondition is that the rotations are in sync , then show the signals"; not in sync = "No signals", "D + 3H", all signals, a grey daily hides): View::gate + AlignRead.h
// was static const char* const VERSION = "1.99.8";   // 1.99.8 (Rassul 2026-12-15 18:38 CT "did you implement the signal ? why is there no signal" - his GC TLpoc at 6:36 PM, the pivot not confirmed yet; 18:42 "yes" to "make the delta arrow print on the unconfirmed pivot too"): the delta arrow on the live (provisional) pivot as well
// was static const char* const VERSION = "1.99.7";   // 1.99.7 (Rassul 2026-12-15 17:10-17:22 CT "i want a basic price wave indicator with zigzag and 3ma for the daily too .. similar to the 3 hr", "Yes, a line in the RS box", "build"): lsPriceWaveDaily (ZigZag + 3-MA, no volume at price) and the Align read (alignOf / lastMaState: the daily and 3-hour 3-MA colour, 17:28 "both will have to be red or both will have to be green") for the RS box
// was static const char* const VERSION = "1.99.6";   // 1.99.6 (Rassul 2026-12-15 16:36 CT "why is linnsofit irt crashing.. fix it"): no logic change here - SweepCob.cpp never asks IRT for the volume at price of a candle older than SWC_VAP_REACH (3-hour 120, 3-minute 2000; the delta fill 40 / 300) - 1.99.4 asked for 75 days of ticks on the 3-hour charts and IRT froze
// was static const char* const VERSION = "1.99.5";   // 1.99.5 (Rassul 2026-12-15 15:40 CT "remove levels that are not in play", 15:42 "Within 1 ATR of price (Recommended)", 15:43 "go"; key-levels-in-play mockup v1.0): 3-hour key-level lines only where in play (within 1 ATR of the candle), labels only in play at the last candle
// was static const char* const VERSION = "1.99.4";   // 1.99.4 (Rassul 2026-12-15 09:18-09:32 CT "a buy or sell trigger which is based on delta", delta-trigger-mockup v1.2, "Yes show mockup"): the DELTA ARROW after a Tpoc / TLpoc and at the 3-hour P / LPoc (deltaMarks / dtLayout)
// was static const char* const VERSION = "1.99.3";   // 1.99.3 (Rassul 2026-12-15 08:09 CT "the lpoc and p from the htf should also be shown on the ltf 3m charts right ? maybe make them a darker color of blue. this will help identify that the lower time fram is approaching or at the higher time frame poc or lpoc", 08:17 "yes, go"; combined-read-mockup v1.1): the 3-hour P and LPoc on the 3-minute price chart in dark blue - Price Wave HTF posts LRA_HTL_ (symbol-wide), the 3-minute Price Wave draws it (htfLvLayout)
// was static const char* const VERSION = "1.99.2";   // 1.99.2 (Rassul 2026-12-15 06:06-07:10 CT "build" the Liquidity Profile for the 3-hour chart): host only - Price Wave HTF posts LRA_PBA_ (the latest Rly / Cob / wave over 3 ATR) for lsLiquidityColumn on the 3-hour chart; and (06:47 "you can also implement the Tlpoc badge", 06:59 "Yes, add it to today's build") the TLpoc on the 3-hour chart from the 3-hour column's LPoc, with the 3-hour Tpoc's rules (0.20 ATR, no volume rule) - markTLpoc
// was VERSION = "1.99.1";   // 1.99.1 (Rassul 2026-12-14 21:52 CT "also add a 3period ma ... if the close is above the 3 period ma in an uprotation, the immedicate trend is up and vice versa"; 21:58 the 3-hour chart, a coloured line, a simple MA of 3 closes, "Go, mockup first"): the 3-candle MA on Price Wave HTF
// was VERSION = "1.99.0";   // 1.99.0 (Rassul 2026-12-14 21:13-21:22 CT, ES 3-hour chart "I also want a block profile on any wave that is above 3 atr", "i wanted it to draw this one also", "ok do it" - htf-block-mockup.html panel B): on the 3-hour chart (lsPriceWaveHTF) a block profile + P on every ZigZag wave over 3x the 10-candle ATR, not only Rlys / Cobs; no tests / R on those
// was VERSION = "1.98.0";   // 1.98.0 (Rassul 2026-12-14 17:46 CT "change it to BV 50+ or BV Max 99+"): BarStopRun 1.2.0, the SR candle on BV 50+ or BVMax 99+ (1.97.0 never went live)
// was VERSION = "1.97.0";   // 1.97.0 (Rassul 2026-12-14 15:55-16:05 CT, copper 7:21 AM ONL run "its not there", "so maybe it is better to also allow BVMax", "are you sure , i have BVMax at 99+", "just look for the the BVmax"): Price Wave's own SR candle (BarStopRun.h 1.1.0) needs BVMax 50+ (the larger of BV and BVG / BVR, as the Volume pane) - the 2x / BV 10 spike test and the BV 50 check are gone
// was VERSION = "1.96.0";   // 1.96.0 (Rassul 2026-12-14 10:10-10:31 CT "why is there no stop run badge on copper ?", "i am not using stop spike indicator , can another indicator place the badge instead ?", "the way it was designed before", the deeper rule; sr-badge-mockup.html v0.1, "Go, mockup first"): with no lsStopSpike journal of today, Price Wave decides the SR / SRc / c itself on the closed candles (BarStopRun.h 1.0.0 = Stop Spike's rules, the spike = candle volume) and the RS box's SR row shows those; a level's stops run once - only the FIRST run of a key level gets a badge (10:33 "the first run was the stop run of the key level and it was already found , so lets just keep it like that .. build the badge"); (10:37 "remove these stp badges") no Stp badge (SHOW_STP)
// was VERSION = "1.95.0";   // 1.95.0 (Rassul 2026-12-14 05:55-06:12 CT, tlpoc-rule.html v0.1: "i define it as the pivot high touches it without the low of the uppivot going above it or it can go above it but the high cannot go beyond 1 atr above the lpoc"; case D "Still a TLpoc", ATR "any", case C "Keep the small allowance", "Go, build now"): a TLpoc also when the pivot candle is WHOLLY past the LPoc, as long as its extreme stops within 1 ATR(14) past it (case E; more than 1 ATR = no, case F). Unchanged: a pivot candle still touching the LPoc is a TLpoc however far its extreme goes (case D), the allowance short of it (case C), every other rule
// was static const char* const VERSION = "1.94.2";   // (1.94.2, independent review 2026-12-13) host only (SweepCob.cpp live()): the live view is also rebuilt when only the forming candle's VOLUME changes and after a replay / a re-set of the bars (it could keep showing the old copy until the next price change) - tests_sweepcob/t_livekey.cpp
// was static const char* const VERSION = "1.94.1";   // (1.94.1, Rassul 2026-12-13 16:22 CT "you may need to abreviate to LHI and AHI etc.", 16:23 "make the font slightly smaller in the stops run box") CobBoxLogic 1.11.1: the SR / Signal chips with the short level names
// was static const char* const VERSION = "1.94.0";   // 1.94.0 (Rassul 2026-12-13 12:50-14:06 CT, sr-row-hodlod-mockup.html, "update and build"): the SR column on the left of the price chart moved into the RS box as a row between RS and Signal ("SR ONH v" over the time, CobBoxLogic 1.11.0); the Signal row shows Cobs only
// was static const char* const VERSION = "1.93.0";   // 1.93.0 (Rassul 2026-12-12 17:48 CT "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc", 18:13 "it looks correct", 18:14 "yes"): the TgPoc badge - violet "TgPoc" / the extension on the candle that reaches the Liquidity column's TgPoc (LRA_TGC_), see markTgPoc
// was static const char* const VERSION = "1.92.0";   // 1.92.0 (Rassul 2026-12-12 17:18 CT "require Price Waves R to have Range reads R" - HG Dec 11 11:06 AM; 17:2x answers: the blue dot with it, 3-minute charts only; 17:24 "for green, require a close above prior bar high and vice versa for red"): an R (and its blue dot) needs Range Read's R on the same candle, same colour - worked out here with RangeRLogic.h, the code lsRangeRead runs (range test, 4 candles counting the pivot, 1 ATR 8, the close past the prior candle, one per pivot); a Price Wave R candle without it is skipped and the look goes on to the next candle; the Range R must belong to the same pivot (so the R stays within 4 candles counting the test pivot). Only on the 3-minute charts (perSec 180). Engine::rr, rrGate, rangeROk
// was VERSION = "1.91.0";   // 1.91.0 (Rassul 2026-12-12 11:05-11:11 CT "regarding pullbacks and tests / badges,  only look upto 4 pullback waves.   also if there is a wave that is bigger or has more volume than the rly or is a rly dn , stop looking for pullback/tst .. do you understand", ES 12-11 Tor on the 6th down-wave after the 10:36 AM Rly: "this tor is not valid and its R and blue dot are not valid because they come after 4 pullback waves. if it had more distance or volume , it would be disqualified also", 11:11 "go" - the pane numbers): THE PULLBACK LIMIT - a Rly / Cob's tests (Tst / Tbo / Tor / Tpoc / TLpoc, Pb when on) only on its first 4 pullback waves; the look stops at the first pullback wave whose Price Wave distance ratio or Wave Volume ratio prints above the Rly / Cob's own (that wave gets no test either); (11:25-11:26 CT, his NQ Dec 11 Tor 98% after the PhrH Rly: "here is another situation where the low fo the rly was taken out so stop looking for pullbacks tests", "even if it was touched , it would invalidated looking for pullbacks") and at the first pullback wave whose pivot touches or trades through the Rly / Cob's origin (its low; bearish: its high) - that wave gets no test either; no test = no R = no blue dot. See markLimit.
// was static const char* const VERSION = "1.90.0";   // 1.90.0 (Rassul 2026-12-11 21:32 CT "lets add a test just like tpoc , call it TLpoc and make it purple. this will make it consistent with the other badges", "i'll go with your recommendation"): THE TLPOC - the Tpoc rules applied to lsLiquidityColumn's LPoc (LRA_LPC_, the LPoc of the candle before the pivot) for the Rly / Cob the column profiles; a purple "TLpoc" badge, both badges (Tpoc first) when a pullback is both; it beats Tst / Tbo / Tor / Pb as Tpoc does; the R after a TLpoc = the first green candle from the pivot candle on with its low under the pivot candle's high and its close back over the LPoc (no size rule; a Tpoc and a TLpoc on one pivot: the Tpoc's R)
// was static const char* const VERSION = "1.89.0";   // 1.89.0 (Rassul 2026-12-11 10:07-10:21 CT "the cob shows on the indicaotr but not on the price pane .. fix", "price pande should be consistent with the indicator so show it"): the Cob's sweep is the Cob pane's (lsCobSignal) test - the origin beyond the level and the wave's pivot back beyond it; the pivot candle no longer has to CLOSE back through it (CL 10:03 AM: high 77.10 back over ONL 76.84, closed 76.45 - a Cob on the pane, none on the price chart)
// was static const char* const VERSION = "1.88.0";   // 1.88.0 (Rassul 2026-12-11 08:39 CT "for tpoc reversal , the green candles close has to be over p , that will be the reversal trigger in the case for tpoc , whereas for the other R associated with other tests it is the 1.2 threshold", "build"): THE R after a TPOC = the first green candle from the pivot candle on with its low under the pivot candle's high and its CLOSE over P (bearish: red, high over the pivot candle's low, close under P), no size rule; after a Tst / Tbo / Tor the R stays the blue-dot candle (Thrust or PIC 1.2x). No test = no R = no dot (1.87.0: the 1.2x rule for every test, Tpoc included)
// was VERSION = "1.87.0";   // 1.87.0 (Rassul 2026-12-11 08:08-08:11 CT, CL 7:24 AM pullback: "lets make it consistent, everything is based on a test first, so there needs to be a tst, tbo tor or tpoc for both the R and the blue dot and the R will be consistent across all thesese tests requireing the 1.2 pic or th", "lets make tpoc consistent also"): THE R (and its blue dot) after EVERY test - Tst / Tbo / Tor / Tpoc - with ONE rule: the first green candle from the pivot candle on with its low under the pivot candle's high and Thrust >= 1.2 or PIC >= 1.2 (revCandle, the blue dot); no test = no R = no dot (was 1.85.0-1.86.0: R only after a Tpoc, green with its high over P, no size rule); review fixes: markTst also stops at an opposite Cob, and a newer same-side Rly no longer hides the next test pivot from an earlier test's R look
// was VERSION = "1.86.0";   // 1.86.0 (Rassul 2026-12-10 22:20-22:23 CT, HG 9:39 PM pullback of the 8:24 PM bearish Rly, labelled Tor 92%: "why didnt you label this a tpoc", "yes build"): THE TPOC no longer fails on closes past P - its pivot CANDLE must still touch P (down pullback: the pivot candle's high at / over P; up pullback: its low at / under P), and its pivot reaches P or stops up to 0.15 ATR (at least a tick) short of it. HG 9:39 PM: pivot candle low 5.4850 under P 5.4860 -> Tpoc, its R the red 9:42 PM candle (was Tor: the 9:33 / 9:39 candles closed 8-10 ticks over P).
// was VERSION = "1.85.0";   // 1.85.0 (Rassul 2026-12-10 20:2x-20:5x CT, HG 7:06 PM Rly: "we are going to update the reversal to be a green bar that has its low below the high of a down pivot that has its low below the poc your draw and its high abvoe the poc", "the idea is that after a rly or cob , there is a pullback that touches/pierces the poc line and then has a green bar that reverses by having its high above the poc", "and the dnpivot high cannot be below the poc", "build"): and 20:44 "use tpoc rules for the pivot": THE POC REV (markRev) - the R badge is now only this: after a Rly, a pullback that is a TPOC (markTpoc + markDeeper: its pivot reaches P - through it or up to 0.15 ATR short, 0.20 on 3-hour - no close more than 0.10 ATR past P, 50%+ of the Rly, less volume, deeper than an earlier badged test) and whose pivot candle is not wholly past P, then the first GREEN candle from that pivot candle on (the pivot candle itself counts) whose low is under the pivot candle's high and whose high is over P. Cob = mirror (red, its low under P). No thrust / PIC rule (was: a blue-dot candle after a Pb / Lvp / Tst / Tbo / Tpoc / Toi). 20:50-20:51 "remember that tpoc takes precedence over tor", "tpoc takes precedence over all pullbacks / tsts": a Tpoc is checked first and is never hidden by an earlier deeper Pb / Tst / Tbo / Tor (markDeeper); "do not wait for the pivot reversals to be completed because you need to give the trigger right away": the R runs on the live view, so the pullback pivot is the extreme so far (no 3-bar confirmation wait; it repaints if price goes on). 21:06 (6E: "the last one says tst , but it should be tpoc"): the Tpoc allowances (0.15 ATR short of P, a close 0.10 ATR past P) are at least one tick. Assumed (not answered): one R per Tpoc; none after a close past the Rly / Cob origin, once an opposite Rly / Cob or a newer same-side Rly / Cob starts, or once a candle trades past the pivot.
// was VERSION = "1.84.1";   // 1.84.1 (Rassul 2026-12-10 19:46 CT, HG 7:06 PM Rly: "my yellow line is correct. it is the price with more volume and fits the rule. it is also closer to the 1st highlighted box"): the Wave POC (P) is still the busiest price in the first highlighted box or the box above it, but ONLY at or below the 50% retracement - 1.71.0 let the box above reach past the 50%, so P went to 5.5085 (43 lots, above the 50% at 5.5063) instead of 5.5050 (33 lots, the busiest that fits); ES Dec 2 keeps 7413.50 (5.1k, in the box above, under the 50%)
// was VERSION = "1.84.0";   // 1.84.0 (2026-12-09 14:56 CT, Rassul "remember to update the indicator the badges and the sr box"): the Stop Spike badges and the SR column follow Stop Spike 1.4.0 (shown only with a pivot on the stop-run candle or within 3 after it, one per pivot; SpikeMarks.h 1.2.0)
// was VERSION = "1.83.2";   // 1.83.2 (Rassul 2026-12-08 19:05 CT, 3-hour ES screenshot: the block boxes showed no ratio - 12 boxes of a 110-point wave are ~10 px, under the text limit): on a 3-hour+ chart a box shows its ratio from 8 px tall.
// was VERSION = "1.83.1";   // 1.83.1 (Rassul 2026-12-08 18:31 CT "update the Toi badges to Tor also for htf"): the Toi badge reads "Tor" on every chart (the record keeps the type name Toi).
// was VERSION = "1.83.0";   // 1.83.0 (Rassul 2026-12-08 15:00-15:03 CT "also create a Price Wave and Wave Volume for the HTF chart", "it will not need a read", "put the name of the indicators to the left top", "no blackspace", "build"): htfPaneLayout - the Price Wave HTF and Wave Volume HTF panes (lsPriceWaveHTFPane / lsWaveVolumeHTF)
// was static const char* const VERSION = "1.82.0";   // 1.82.0 (Rassul 2026-12-08 14:52-14:56 CT "what we discussed should not be drawing relative strength etc.. maybe you should create a htf separate version", "go"): the 3-hour rules only in lsPriceWaveHTF (Engine::htfMode); its P label without the lots
// was static const char* const VERSION = "1.81.0";   // 1.81.0 (2026-12-08 14:39 CT, Rassul "draw a small white line indicating the level that the rly or tst swept", "build"): 3-hour - a short white line at the level each Rly broke / each test swept; the right-side labels use LHI / LLO / AHI / ALO
// was static const char* const VERSION = "1.80.0";   // 1.80.0 (Rassul 2026-12-08 12:14-13:54 CT, the 3-hour Rly mockup v15, "okay build"): THE 3-HOUR RULES on a 3-hour+ chart - Rly (weekly VWAP close, close beyond the prior same-way pivot, 20-candle extreme, > 3 ATR), pullbacks without the volume rule (Toi 0.25 ATR / 30%, Tpoc 0.2 ATR, Rev low 0.1 ATR), compact block boxes (ratio only), key-level lines (keyLevelLayout)
// was static const char* const VERSION = "1.76.0";   // 1.76.0 (1.76.0, Rassul 2026-12-08 13:31 CT "indicate the key level that was swept on tests also, on the second line and move the retracement to the third line"): Tst / Tbo / Tpoc / Toi badges - line 2 the key level the pivot swept, line 3 the retracement
// was static const char* const VERSION = "1.75.0";   // 1.75.0 (2026-12-08 13:20 CT, Rassul "i cant see the black font, use black for the 1st line and then white for the 2nd lines for all badges"): every badge - line 1 black, line 2 (and 3) white
// was static const char* const VERSION = "1.74.0";   // 1.74.0 (2026-12-08 13:18 CT, Rassul "do it also"): Tpoc counts within 0.15 ATR short of P (was 0.10)
// was static const char* const VERSION = "1.73.0";   // 1.73.0 (2026-12-08 13:13 CT, Rassul "but the first one touches and pierces it ?", "fix it"): Tpoc = the pullback reaches P (within 0.1 ATR short, or through it), no close more than 0.1 ATR beyond P, no 70%-distance cap
// was static const char* const VERSION = "1.72.0";   // 1.72.0 (2026-12-08 13:07 CT, Rassul "if price qualifies for multiple types of tests including tpoc, show tpoc", "go"): Tpoc wins over Tst / Tbo / Toi
// was static const char* const VERSION = "1.71.0";   // 1.71.0 (2026-12-08 12:45 CT, Rassul "its the first box from the low (origin) going up", "build"): P = the biggest row in the first highlighted box from the origin (or the box after it toward the extreme); old rule when none
// was static const char* const VERSION = "1.70.3";   // 1.70.3 (2026-12-08 11:19 CT, "it has to be greater than 1.75"): cyan = a jump strictly above 1.75x. 1.70.2: the cyan jump box at 1.75x (1.70.1: 1.8x; was 1.9x), Price Wave block profiles and the Block Profile tool. 1.70.0: 1.70.0 (2026-12-08 10:32-10:33 CT, Rassul): no Rly badge on a Cob wave; the price chart's stop-run badges: only the latest per wave (SpikeMarks 1.1.0). 1.69.9: 1.69.9 (2026-12-08 09:28 CT, Rassul "and also make it white color"): the Cob badge's 2nd line (its key level) in white. 1.69.8: 1.69.8 (2026-12-08 09:15 CT, Rassul "2nd line of cob should only mention the key level"): the Cob badge's 2nd line, the pane's "Cob xx" and the RS / Signal chip name ONE level - the swept key level by ON > London > Asia > day > week (on the Cob's side), else the first swept level (S1 / R1 ...); no order-flow letters. 1.69.7 (2026-12-08 08:36 CT, Rassul "you should be mentioning key levels in this order overnight, lon, asia, day, week. also Rly should be mentioning lows instead of highs because it is going lower"): a bearish Rly names only a low (ONL / LonLO / AsiaLO / PDL / ... / VAL / S1), a bullish one only a high; key order ON, London, Asia, day, week. 1.69.6 (2026-12-08 08:27 CT, Rassul "london lo can only be swept later session"): the overnight / London highs and lows count only for a candle after the overnight session (RTH on), the Asia ones only from 2:00 CT (London on). 1.69.5 (2026-12-08 07:58-08:05 CT, Rassul "the levels in the rly should give preference to key levels first ..", "go"): the Rly's 2nd line names a KEY level (ON / Asia / London / prior day / prior full session / weekly) the wave broke OR swept (traded 1+ tick past it) before anything else; then the prior hour, the volume levels and the 3-hour levels, which still need a close through (ES 8:00: "PhrL" -> "LonLO")
// was VERSION = "1.69.4";   // 1.69.4 (2026-12-08 05:27 CT, Rassul "the white line in the price wave also seems like it was supressing the disance bars"): the pane's height is the biggest wave on screen (+10%), no longer at least 4.0x (kept for the removed Cob line), so the bars fill the pane
// was VERSION = "1.69.3";   // 1.69.3 (2026-12-08 05:16 CT, Rassul "the cob line can be removed becasue we have a sginal line at the top"): the Cob box at the bottom centre of the candles ("Cob GC R1 5:45 PM") is no longer drawn - the Signal row of the RS box shows the Cobs
// was VERSION = "1.69.2";   // 1.69.2 (2026-12-08 05:14 CT, Rassul "remove that lower line that is just above the bars"): the pane's Cob ratio line (white, at cobDr 1.8x) is no longer drawn
// was VERSION = "1.69.1";   // 1.69.1 (2026-12-07 20:20 CT, Rassul "there is no box profile" on the ES 8:09 PM Rly: its Tst was already printed but the wave was still provisional in the live view until the pullback ended): a Rly / Cob counts as DONE once the next wave has started (waveDone) - its P and Tpoc no longer wait for the closed engine; (20:21 "you should start drawing as soon at the rly starts to qualify") the block profile is drawn from the moment the wave qualifies as a Rly / Cob and grows with it (blockWaves takes the forming wave too)
// was VERSION = "1.69.0";   // 1.69.0 (2026-12-07 17:47-17:50 CT, Rassul "the block profile should show for prior cob and rly but it doesnt", "day session has passed but i want to see its profiles of cobs and rly also", "go"; mockup block-profile-all.html): the block profile (wave boxes + P line) on EVERY completed Rly / Cob since the last RTH open (blockWaves), newest WB_MAXW
// was VERSION = "1.68.0";   // 1.68.0 (2026-12-07 16:48 CT, Rassul "ok.. lets use this approach .. build"): CobBoxLogic 1.9.0 - the RS line = (price - the session open) / ADR, ranked (the MQ Reader rule)
// was VERSION = "1.67.0";   // 1.67.0 (2026-12-07 16:27-16:40 CT, Rassul "go"): THE TPOC - a 50%+ pullback whose pivot is within 0.1 ATR of the Rly / Cob's Wave POC (P), no break-candle rule; order Tst / Tbo / Tpoc / Toi; a Rev follows it like the other tests; the host fills Engine::poc (P per Rly / Cob) from IRT's volume at price
// was VERSION = "1.66.0";   // 1.66.0 (2026-12-07 16:34-16:35 CT, Rassul "get rid of Pb", "the rev should appear after any type of test .. it requires test and then a candle with a blue dot"): PB_ON false - no Pb badge and no Pb ratio line in the pane; the Rev follows a Tst / Tbo / Toi (a Pb no more) and is the first blue-dot candle after the test (16:36 "its just a bluedot candle after a tst"; the Rev rule = ThrustDot.h's blue dot)
// was VERSION = "1.65.0";   // 1.65.0 (2026-12-07 13:34-13:53 CT, Rassul "build"; mockup wave-boxes.html): THE WAVE BOXES - the latest Rly / Cob's volume at price in 12 equal boxes over the wave from its origin candle; 1.5x+ the average box filled green / red with "1.7x 562", a 1.9x+ jump from the origin-side box filled cyan with "2.3x 326"; replaces the Wave POC's grey profile rows, spine and 50% tick (P line kept)
// was VERSION = "1.64.1";   // 1.64.1 (2026-12-07 13:05 CT, Rassul "sometimes the bar at the high doesn't close above the vwap but the bar 1 or 2 to the left or the right does so that qualifies the rly"): a close beyond the Session VWAP in the 2 candles after the Rly pivot also qualifies it; StopRunHL 1.7.1 (SR tile line 3 "Light 0.8x \xB7 BVM 35")
// was VERSION = "1.64.0";   // 1.64.0 (2026-12-07 10:44 CT, Rassul "the cob always has more distance and volume than the prior wave of the same type"): a Cob must beat the previous wave of its own direction on distance AND volume (beatsPrior)
// (1.64.0, 11:43 CT "add the vol th also on the third line of the B badge") the B badge: B / Thrust / VolTH (volThOf)
// (1.64.0, 11:16-11:21 CT "the 2nd and 3rd go below the breakout so they cant be a tbo", "both did not takeout the low of the origin so they are both toi") a Tbo's pivot must stay inside the breakout candle; past it the pullback is judged as a Toi (the origin bar / the bar after it, origin low not taken)
// (1.64.0, 10:46 CT "for the second line of the rly ... just show the level the Rly broke through, if any") the Rly badge's 2nd line = rlyBroke
// was VERSION = "1.63.0";   // 1.63.0 (2026-12-07 09:55 CT, Rassul "update the Tst 2nd line to have the amount of retracement instead", "all the pullback types that test"): the Pb / Tst / Tbo / Toi badge 2nd line = the retracement of the Rly / Cob ("55%", retText) instead of the order-flow letters
// was VERSION = "1.62.0";   // 1.62.0 (2026-12-07 08:43 CT, Rassul "also implement 90 min rule on SR box"): StopRunHL 1.6.0 - an SR tile shows the run only for 90 minutes after its candle
// was VERSION = "1.61.0";   // 1.61.0 (2026-12-07 08:18 CT, Rassul "latest signal needs to be within 90 minutes , otherwise dont show signal"): CobBoxLogic 1.8.0 - the RS box's Signal row only for a Rly / Cob of the last 90 minutes
// was VERSION = "1.60.0";   // 1.60.0 (2026-12-07 08:09-08:12 CT, Rassul "its missing the badge , but the indicator is there", "lets add it to price wave"): lsSweepCobZig draws the Stop Spike SR / SRc / c badges itself (SpikeMarks.h, from lsStopSpike's journal) - no lsStopSpikeMarks needed
// was VERSION = "1.59.0";   // 1.59.0 (2026-12-06 23:10-23:26 CT, Rassul "for toi, do you check to see if the distance and vol is less than the rly", "if the rally has a break then every type of pullback must be at or below the high of the break", his 6E 12-04 case "i think only this pullback wave qualifies if the 4 rules wasnt there", "go"): (1) BREAK RULE - when the Rly / Cob has a break candle (the B, breakPick) every pullback type (Pb / Tst / Tbo / Toi) needs its pivot at or below the break candle's high (bear: at or above its low) - inBreak(); (2) no first-4 limit for Pb / Tst / Tbo / Toi (PULL_MAX) - the look still ends at an opposite Rly / Cob, a newer same-side Rly / Cob, or the origin (Tst keeps up to 3); (3) Toi: its pivot may not trade past the Rly's origin (its distance under the Rly's)
// was VERSION = "1.58.0";   // (1.58.0, Rassul 2026-12-06 19:58 CT "get rid of the first line (rotation)") CobBoxLogic 1.7.0: the RS box has no HTFR row
// was VERSION = "1.57.0";   // (1.57.0, Rassul 2026-12-06 19:42 CT, "remove it") lsSweepCobZig no longer draws its own SR badge on the price candles (the older StopRunHL rule); the Stop Spike overlay (lsStopSpikeMarks) is the SR mark. The SR column is unchanged.
// was VERSION = "1.56.0";   // (1.56.0, Rassul 2026-12-06 evening "fix": the SR column shows the Stop Spike stop runs) each market's tile reads lsStopSpike's LRA_SSP_<MKT> first (its confirmed SR / SRc, "SRc \xB7 Big 9.6x"); LRA_SRH_ (StopRunHL) only where no Stop Spike pane publishes. StopRunHL 1.5.0.
// was VERSION = "1.55.0";   // (1.55.0, Rassul 2026-12-06 09:40 "go" on the Stop Run Study, 09:44 / 09:45 "the SR Lon lo was already swept", "how can you have stops below a level that is already ran ?") StopRunHL 1.4.0: a level is run once a session; with the order feed a stop run needs stops through its level
// was VERSION = "1.54.7";   // (1.54.7, Rassul 2026-12-06 08:33 "some of these dont even run highs or lows") StopRunHL 1.3.0: a stop run must run the last swing low / high
// was VERSION = "1.54.6";   // (1.54.6, Rassul 2026-12-06 08:22-08:23 "are you sure you are measuring stop runs correctly ?", "ok fix") StopRunHL 1.2.0: a stop run must close back within 3 candles; broken levels drop out
// was VERSION = "1.54.5";   // (1.54.5, Rassul 2026-12-06 07:42 "swap time and the name of the market") StopRunHL 1.1.1
// was VERSION = "1.54.4";   // (1.54.4, Rassul 22:16-22:24 "make this more compact", tile B, "build") StopRunHL 1.1.0: the SR box as compact tiles
// was VERSION = "1.54.3";   // (1.54.3, Rassul 22:12 CL chart) CobBoxLogic 1.6.1: the RS box chips tighten before wrapping onto a 2nd row
// was VERSION = "1.54.2";   // (1.54.2, Rassul 22:09 "yes" to keeping lsHodLod's "Swept" chips off the boxes) the RS box and the Stop Run box put their rectangles on the banner board (LRA_RSB_ / LRA_SRB_)
// was VERSION = "1.54.1";   // (1.54.1, 2026-12-05 21:57 review "check the design ... efficient and no memory leaks") the Stop Run caches (candle buy / sell volume by bar time, levels, tuned line) cleared when the chart changes market / contract / bar size
// was VERSION = "1.54.0";   // 1.54.0 (2026-12-05 16:25-16:30 CT) Rassul "both because cob requires 3 in a row": a Cob needs 3+ consecutive candles of its colour after its origin (COB_RUN; real ES test bars 101 -> 73 Cobs); the Rly badge's 2nd line white (16:33); the SR badge carries its level on a 2nd line (16:36); and his 16:29 chart showed no Stop Run box - the box now goes under the calendar when it fits there, rows are compact, a weekend shows the last session (StopRunHL.h 1.0.4)
// was static const char* const VERSION = "1.53.0";   // 1.53.0 (2026-12-05 16:17-16:18 CT, Rassul "this example on the mockup of crude looks very good. build", "just show the latest one"): the SR badge on the price chart at the candle of this market's latest Stop Run - under the low (green) / over the high (red), clear of the other badges
// was static const char* const VERSION = "1.52.3";   // 1.52.3 (2026-12-05 16:13 CT "dont put too much space to the right", StopRunHL.h 1.0.3): the Stop Run box as wide as its longest line
// was static const char* const VERSION = "1.52.2";   // 1.52.2 (2026-12-05 16:12 CT, Rassul "simple ... the second line should simply be the magnitude of the stop run and the third should be the magnitude of the hitback", StopRunHL.h 1.0.2)
// was static const char* const VERSION = "1.52.1";   // 1.52.1 (2026-12-05 16:10 CT, Rassul "make sure there is no blackspace on the left of the stop run box", StopRunHL.h 1.0.1): the Stop Run rows fill the box edge to edge, the market name on the row's own colour
// was static const char* const VERSION = "1.52.0";   // 1.52.0 (2026-12-05 15:52 CT, Rassul "This is good. Build.", mockup stoprun-pane.html v6, StopRunHL.h 1.0.0): the STOP RUN pane down the left side of the price chart - every market's latest stop run through a HOD / LOD stats level that looks like the runs that made the day's high / low (burst and depth per market from the nightly lra.hodlod_sweep), line 3 the hit back with its size and Absorbed; no odds
// was static const char* const VERSION = "1.51.0";   // 1.51.0 (2026-12-05 14:10 CT, Rassul "Go for all", CobBoxLogic 1.5.0): the RS line restarts at Asia (5 PM) / London (2 AM) / RTH and shows the rank #1 (strongest, left) .. #n instead of the ratio; header "RS Asia" / "RS Lon" / "RS RTH"
// was static const char* const VERSION = "1.50.0";   // 1.50.0 (2026-12-05 14:04 CT, Rassul "put the 3h in its own row above the rs line it will be the HTFR line", CobBoxLogic 1.4.0): the RS box gains the HTFR line above the RS line - each market's 3-hour rotation, published with its RS line (LRA_CBX_ 7th field)
// was static const char* const VERSION = "1.49.0";   // 1.49.0 (2026-12-05 11:30 CT, Rassul "when any type of pullback is occurring and there is a momentum divergence color the indicator", "go"): host only - the pullbacks (Pb / Tst / Tbo / Toi) with their previous same-side pivot shared as LRA_PBW_ for lsMOM / lsMFI (SweepDiv 1.7.0)
// was static const char* const VERSION = "1.48.0";   // 1.48.0 (2026-12-05 11:15-11:20 CT, Rassul "cob will also have a second definition of a Tst also that tests the origin of the cob, which is either the pivot bar or the first bar after the pivot", "lets call this type Toi, test of the origin", "implement this for Rly also ... it would probably be a deep test, and it would support all the other rules like 38% or more", his ES examples "these pullbacks are very deep so how to ensure they get caught"): Toi = one of the first 4 pullbacks of a Rly / Cob that is not a Pb / Tst / Tbo, trades to / through the HIGH of the origin bar or the bar after it (bear: the low), no candle CLOSES beyond the origin, retraces 38%+, volume up to the Rly's (TOI_VOL_X 1.0); the 0.70 distance and the 0.6 ratio do not apply (an origin test retraces ~90-100%)
// was static const char* const VERSION = "1.47.0";   // 1.47.0 (2026-12-05 10:11-11:09 CT, Rassul "for each type of pullback, add a second line that describes the order flow that helped create the turn", "use 1 letter for each", "for stop run use S", "use a comma between different order flow events like I,D", the Cob "add that on the second line ... what led to the cob like a stop run", "the final badge would be rly, having a second line", "ok.. to all"): order-flow letters (PullOfLogic.h) on a 2nd line of the Pb / Tst / Tbo (bar before \xB7 turn bar), Rly and Cob (the bar before .. the bar after the origin, S first; the Cob keeps its level first) badges, black text under a faint line
// was static const char* const VERSION = "1.46.0";   // 1.46.0 (2026-12-05 10:42 CT, Rassul "the cob needs to be at least 3 bars and the low of the pivot high bar or the bar before that or the bar after that must have its low above the high of the pivot low bar, this is the no overlap requirement"): a Cob wave needs 3+ bars (origin to pivot, both counted) and NO OVERLAP - bullish: the low of the pivot-high bar, the bar before it or the bar after it is above the high of the origin (pivot-low) bar; bearish: a high below the origin bar's low
// was static const char* const VERSION = "1.45.0";   // 1.45.0 (2026-12-05 10:24-10:27 CT, Rassul "the low of the cob origins low bar should be below the high of the 50 bar low bar", "yes lets implement that"): the Cob origin test uses the bar with the LOWEST LOW OF THE LAST 50 BARS (up to the origin) instead of the session / RTH low bar - bullish: origin low < that bar's high; bearish: origin high > the low of the 50-bar-high bar
// was static const char* const VERSION = "1.44.0";   // 1.44.0 (2026-12-05 06:39-06:47 CT, Rassul "implement the Stp badge which is at the opposite side of the Rly, it will have a 2nd row that indicates the price level of the stop. make sure it doesn't overlap other badges, make it yellow badge", "make it more compact", "build", mockup stp-badge.html B): a compact yellow "Stp" badge at the origin of the LATEST Rly / Cob of each side, row 2 = the stop 1 tick past the origin (bull: under the origin low; bear: above the origin high), kept clear of every other badge / label
// was static const char* const VERSION = "1.43.0";   // 1.43.0 (2026-12-05 06:15-06:23 CT, Rassul "another badge for Tbo, which stands for test of the break, so if pb or tst are not there tbo can be there if the pullback wave is below the high of the breakout bar", "all pullback waves need to have a retracement of 38% or more and all have to be less than or equal to .7 distance and have to have less volume", mockup pullback-types.html): ONE pullback rule for Pb / Tst / Tbo (pullOk: retrace >= 0.38 of the Rly, distance <= 0.70 of the Rly, less volume than the Rly); the bkt pullback is drawn as a "Tbo" badge when it is not a Pb / Tst
// was static const char* const VERSION = "1.42.0";   // 1.42.0 (2026-12-05 06:13 CT, Rassul "i want to add another rule where more than 33% of the wave is above the prior wave high, so a wave like this would not qualify", NQ 12-05 ~2:10 AM Rly): Rly rule 6 - more than RLY_PAST_X (0.33) of the wave lies beyond the previous same-side pivot (bullish: pivot high - previous up-pivot high > 0.33 x the wave; bearish mirror)
// was static const char* const VERSION = "1.41.0";   // 1.41.0 (2026-12-05 05:47 CT, Rassul "lets change it back to having the low of the bar above the high instead of just the close"): Rly rule 2 back to the 1.4.0 rule - the pivot candle's LOW is above the previous up-pivot candle's HIGH (mirror: its HIGH below the previous down-pivot LOW); 1.37.0's close rule removed
// was static const char* const VERSION = "1.40.0";   // 1.40.0 (2026-12-04 23:09 CT, Rassul "i like this better. from now on draw the profile from 0 to 50%, this will help get a better pullback level", mockup new-p.html): the Wave POC profile is drawn from the origin to the 50% retracement only and P = its biggest row (was: P at / beyond the 38.2%, the whole wave drawn); the 50% tick replaces the 38.2%
// was static const char* const VERSION = "1.39.0";   // 1.39.0 (2026-12-04 19:19 CT, Rassul "once price touches the poc level +.2 atr you can stop extending it as well as if there is another rly or cob or after 1 hr", 21:02 "build all"): the P line ends at the first candle that touches P +- 0.2 ATR(13) (Wilder), closes through it, or 1 hour after the wave's end; LRA_WPC_ shares P with the Limit Profile (its buy zone)
// was static const char* const VERSION = "1.38.0";   // 1.38.0 (2026-12-04 16:30-16:55 CT, Rassul "bring back wave poc for the rallies and cobs ... the poc at or below the 38% retracement", "profiling the latest rly or cob", "go"): the Wave POC on the latest Rly / Cob (wavePocPick / wavePocLayout), volume at price from IRT
// was static const char* const VERSION = "1.37.0";   // 1.37.0 (2026-12-04 15:11 CT, Rassul "lets change the rule to close above the high instead of low above the high"): Rly rule 2 = the pivot candle closes beyond the previous same-side pivot candle's extreme
// was static const char* const VERSION = "1.36.0";   // 1.36.0 (2026-12-04 12:04 CT): the Rly / Cob waves shared with lsMFI (LRA_RLW_) for its wave dots - no engine change
// was static const char* const VERSION = "1.35.0";   // 1.35.0 (2026-12-04 11:57-11:58 CT, Rassul "when looking for a tst the wave cannot be bigger or have more volume than the rly, same with the pb etc.", "in terms of distance it cannot be bigger than 70 percent"): a Tst / bkt pullback under 0.70 of the Rly's distance with less volume (smallPull); a newer same-side Rly / Cob owns the pullbacks after it
// was static const char* const VERSION = "1.34.0";   // 1.34.0 (2026-12-04 10:59-11:41 CT, Rassul "the 1.2 threshold just like the blue dot", "the bullish break needs to be a green bar and vice versa", "the blue dot only occurs after a pullback wave and that pullback wave needs to have a pb or tst or below the breakout bar high", mockup rev-dots.html v3, "1-3"): the R candle = the blue-dot rule only (no close past the prior candle), a bkt pullback (markBkt) sets up an R like a Pb / Tst, the break candle green (bull) / red (bear)
// was static const char* const VERSION = "1.33.0";   // 1.33.0 (2026-12-04 10:06 CT, Rassul "the identification of the break bar here is incorrect. the break bar should be increasing in range over the prior bar and breaking the pivot which is what the second bar does"): 10:44 "it doesnt need to close through the pivot", mockup break-bar.html B, 10:47 "it should be the highest bar in the rally upto that point": the break candle (isBreakBar) straddles the pivot, out-ranges the candle before and is the rally's highest so far; the ONE B goes to the highest broken swing high (pivots 1-3 back) that has one (breakPick); the break line and the Tst rules use the same pivot / candle
// was static const char* const VERSION = "1.32.0";   // 1.32.0 (2026-12-04 09:33 CT, Rassul "I want the cob line moved to bottom center with the latest to the left. I want the RS line made a little taller so it can take up two lines", "build"): the Cob box (CobBoxLogic 1.3.0) - no engine change
// was static const char* const VERSION = "1.31.0";   // 1.31.0 (2026-12-04 07:43 CT, Rassul "i also want the dot in the candle in the middle"): the R candle also gets the thrust dot in the middle of the candle (cyan bullish / red with a white ring bearish, as in the Range pane) - Prim k = 5
// was static const char* const VERSION = "1.30.0";   // 1.30.0 (2026-12-04 07:39 CT, Rassul "price cannot close passed the break bar"): a Tst needs every candle of the pullback to CLOSE inside the break candle (bullish: no close under its low; bearish: no close over its high) - a wick past it is fine; a close past it ends the look (was: the pivot within the break candle + 0.20 ATR)
// was static const char* const VERSION = "1.29.0";   // 1.29.0 (2026-12-04 07:24-07:25 CT, Rassul "go to all"): a Tst pivot may go up to 0.20 ATR past the break candle (was: not past it); the host shares the Rev candles (LRA_REV_) so lsRangeRead puts the thrust dot on every R
// was static const char* const VERSION = "1.28.0";   // 1.28.0 (2026-12-04 07:20 CT, Rassul "you can have upto 3 tst", "if the pivot is within .20 atr give it the tst"): up to 3 Tsts per break (each pullback that tags the line, among the first PB_MAX), and a pivot within 0.20 ATR(14) of the break line counts as a tag
// was VERSION = "1.27.0";   // 1.27.0 (2026-12-03 18:03-18:05 CT, Rassul "implement Tst . when there is no pb and the distance ratio is less than 1.5 and pivot tags the break line but doesnt go above the break bar", "yes there should be a Rev", "yes for cob waves as well"): TST - the first pullback pivot after a Rly / Cob whose printed ratio is under TST_DR (1.5), that is not a Pb / Lvp, that tags the wave's break line (the pivot it broke) without trading past the break candle; a "Tst" badge (Pb style); a Rev is looked for after it as after a Pb; Cob waves get the B badge and the break line too (was Rly only)
// was VERSION = "1.26.0";   // 1.26.0 (2026-12-02 23:53 CT, Rassul "this breakout doesnt break a pivot 1 2 or three so it shouldnt be a breakout. the one before it is the breakout"): B badges / broken pivots only for pivots 1-3 back (PIV_BACK, was 12 waves back); 23:56 CT "I think cap it at 1 bo": one B per Rly (B_MAX); 23:58 CT "this blue line makes no sense": the test line starts at the candle that broke the pivot (was at the pivot); 00:01 CT "2 R badges make no sense": one R per candle, a Pb's R search ends at the next Pb / Lvp pivot
// was VERSION = "1.25.0";   // 1.25.0 (2026-12-02 23:33 CT, Rassul "build", lsLimitProfile 2.77.0): host only - LRA_PBA_ gets the pullback's extreme and whether it is confirmed (the Limit Profile reads its EXIT once then)
// was VERSION = "1.24.0";   // 1.24.0 (2026-12-02 23:28 CT, Rassul "another rule once you see a Rly that is bullish, dont look for bearish pb and rev, instead look for bullish pb and rev, and vice versa"): a Rly ends the Pb look of an earlier opposite Rly / Cob (markPb), and a Rev is not marked once an opposite Rly started after its pullback pivot (markRev)
// was VERSION = "1.23.0";   // 1.23.0 (2026-12-02 23:19-23:20 CT, Rassul "remove the space on the left of the badges of B, Pb and Rev badges", "same with Rly and any other badge"): every badge text (Cob / Lvp / Pb / Rly / Rev / B + thrust) is centred in its box (drawn centred over the whole box, not left-aligned from +3 px) and the box is BADGE_PAD (4 px) wider than its text, was 6; 23:21 CT "make the strength line for the B badge smaller font than the B": the B badge's Thrust line in a smaller font (8 pt); 23:22 CT "for the Cob badge, put the level below the cob": "Cob" with its level on a small 2nd line (was "Cob S1" on one line); 23:23 CT "shorten the Rev to just R": the Rev badge reads R
static const int BADGE_PAD = 4;   // (1.23.0) px of box around a badge's text (2 each side)
static const bool BRK_ON = true;   // (2.0.3) the BO / BD breakout badge on the 3-minute chart
static const int ROW2_CUT = 3;     // (1.23.0) the small 2nd line of a badge is this many px lower than a full row
// was VERSION = "1.22.0";   // 1.22.0 (2026-12-02 18:36 CT "ok build", the 3 ENT slots): brokenPivots() - lsSweepCobZig adds the pivots the latest Rly / Cob broke to LRA_PBA_
// was VERSION = "1.21.0";   // 1.21.0 (2026-12-02 16:40 CT): host only - lsSweepCobZig shares the latest Rly / Cob pullback (LRA_PBA_: side, origin, extreme, active) for the Limit Profile ENT zones
// was VERSION = "1.20.0";   // 1.20.0 (2026-12-02, Rassul 15:40-15:45 CT, mockup local-break-badges.html, "build"): up to 3 breaks per Rly (one per pivot it broke, each beyond the one before), each a "B" badge in the Rly colour with the break candle's Thrust on line 2 (was one white B); F after the first break
// was VERSION = "1.19.0";   // 1.19.0 (2026-12-02, Rassul 14:42-14:46 CT "it should be on the earlier Break", "it should be a bar that is breaking a pivot , its low should be at or below the pivot and its high should be above it and its range should be increasing , being bigger han the prior bar"): the white B = the first candle of the Rly wave whose low is at or below the pivot and high above it (bear: high at or above, low below) with a range bigger than the candle before - no close through needed
// was VERSION = "1.18.0";   // 1.18.0 (2026-12-02, Rassul 14:36-14:40 CT "im thinking of only have pb", "go"): no Lvp - LVP_ON false; a Cob's pullbacks are judged by the Pb rule like a Rly's (printed ratio 0.6 or less, origin held, first 4, size under 0.70, retrace 0.38+); the pane's grey line now at the Pb ratio 0.6
static const bool SOT_ON = true;    // (2.15.0) the SoT badge (3-minute charts and any under 30 minutes)
static const int SOT_MOM = 30, SOT_MSM = 3, SOT_MW = 3;   // (2.15.0) Momentum 30 with a 3-candle average (= lsSOT's line); the prior thrust's momentum low = the lowest within 3 candles of it
static const bool LVP_ON = false;
static const bool COB_TEST_ON = true;   // (2.13.4, Rassul 2026-12-19 20:26 - 20:28 CT) a Cob from a test of an earlier sweep (Engine::testOf), drawn "Cob?" until proven
static const bool COB_HH_ON = true;     // (2.13.1, Rassul 2026-12-19 17:17 CT "update so that cob is required to make a higher high") ON; (2.13.0, 14:46 CT) a Cob makes a higher high (bearish: a lower low) - Engine::makesHH; was OFF pending his answer (study: 3.2 -> 2.5 Cobs a week per market, Fail 14% either way)
static const double RLY_DR = 1.0;         // (2.16.0, Rassul 2026-12-23 13:53 CT "You can just use a ratio bigger than or equal to 1") a Rly = the ratio printed on the ZigZag, 1.0 or more
static const bool RLY_B = false;          // (2.16.0) the Rly / Cob's own break badge (breakPick): off, brkSignals marks every break; breakPick still gives the test line
static const bool BRK_HR = true;        // (2.17.0) a BO / BD on the wrong side of the VWAP counts when the hourly colour is with it
#ifndef SWC_BRK_SWEEP
#define SWC_BRK_SWEEP 1
#endif
static const bool BRK_SWEEP = SWC_BRK_SWEEP != 0;   // (2.42.0, Rassul 2026-12-28 09:46 CT "It closes above VWAP, or the hourly rotation is up, or a sweep like CBO", 09:48 "no BO /BD doesn't need daily chip.  it needs the hourly rotation , vwap or sweep") the BO / BD's third way: the first break after a turn that swept a key level
static const bool BRK_FLIP = false;     // (2.16.1, Rassul 2026-12-23 14:12 CT "bo can be on top again") BO / CBO over their candle, BD / CBD under it. was true: (2.13.1, Rassul 17:21 CT "put the breakdown badge above the bar and vice versa") the BD / CBD badge over its candle, the BO / CBO badge under it (2.0.3 - 2.13.0: BO over, BD under)
static const bool COB_GATE_HR = false;  // OFF pending his answer (study: hourly rotation 21% Fail / 58% to 1.33 vs the 60-min close 14% / 71%); (2.13.0, Rassul 14:48 CT form "Hourly rotation") a Cob on a chart faster than 30 minutes is drawn when the hourly colour points its way (hrShow; 2.12.6 - 2.12.9: the 30 / 60-minute close, cobHtf)
// was VERSION = "1.17.0";   // 1.17.0 (2026-12-02, Rassul 14:32 CT): a Pb needs the printed ratio 0.6 or less (PBR_DR, was 0.7)
// was VERSION = "1.16.0";   // 1.16.0 (2026-12-02, Rassul 14:25 CT "so maybe it should only use distance"): the Pb on distance only (PB_VOL false) - ratio, size vs the Rly / Cob, retracement, first 4 pullbacks
// was VERSION = "1.15.0";   // 1.15.0 (2026-12-02, Rassul 14:15 CT): host only - lsSweepCobZig shares its Rly / Cob list (LRA_RLC_) so lsRangeRead draws the thrust dot only after a same-side Rly / Cob
// was VERSION = "1.14.0";   // 1.14.0 (2026-12-02, Rassul 14:08 CT "update to 4 pullbacks instead of 3"): Pb / Lvp from the first 4 pullbacks after a Rly / Cob (PB_MAX 4)
// was VERSION = "1.13.0";   // 1.13.0 (2026-12-02, Rassul 13:45-14:03 CT "the rev should fit the conditions of the blue bar", "here should be a rev"): the Rev badge - the first blue-dot candle after a Pb / Lvp (markRev); the Reversal Read's and Cob signal's Rev badges come off the chart
// was VERSION = "1.12.0";   // 1.12.0 (2026-12-02, Rassul 13:05-13:08 CT "update the rev tag so it requires a pb or a lvp", "go"): host only - lsSweepCobZig shares its Pb / Lvp pivots (LRA_PBL_) for lsCobSignal's Rev; no rule changed here
// was VERSION = "1.11.0";   // 1.11.0 (2026-12-02, Rassul 12:47-12:48 CT "so this is all becasue the outliers were dropped", "then maybe we should keep the outliers", "currently the distance ratio keeps them"): the 20-wave average keeps every wave again (DROP_OUT false) - dropping >2.5x the median threw out the morning's real RTH waves
// was VERSION = "1.10.0";   // 1.10.0 (2026-12-02, Rassul 12:27-12:39 CT "why isn't this a cob", "ok do it"): a wave that starts in RTH is at the extreme when its origin is at the RTH low / high (was the whole 5 PM session, so the overnight low blocked RTH Cobs)
// was VERSION = "1.9.0";   // 1.9.0 (2026-12-02, Rassul 11:57-12:20 CT, "ok.. build"): the Cob box on the price chart (CobBoxLogic.h, drawn by lsSweepCobZig); no wave rule changed
// was VERSION = "1.8.0";   // 1.8.0 (2026-12-02, Rassul 09:33 CT "make the B on the break candles unbold add a F for the followthough candle": B plain, + F; 09:27-09:30 CT "use 20 instead like the price wave and remove outliers (typically caused by open and close times)", "build"): the wave ratio = size / the mean of the last 20 same-way waves without outliers (above 2.5x / below 0.2x their median) - the same rule as Wave Volume (ZzoDeltaLogic)
// was VERSION = "1.7.0";   // 1.7.0 (2026-12-02, Rassul 08:18-08:34 CT "build"): the Rly test line (thin blue, the pivot the Rly broke, to its first test / the next Rly / the Rly origin breaking; a dot at a test), the white B in the breakout candle (closes through that level, range > the candle before), both sides; Pb after a Cob too, the Lvp shown instead when a pullback is both
// was VERSION = "1.6.0";   // 1.6.0 (2026-12-02, Rassul 08:08 CT "update the cob badge so its consistent with the Cob that i display on the Price Wave ... go"): the ZigZag draws the Price Wave Cob as a badge ("Cob S1", the Cob's colour, nearest the ratio); lsCobSignal no longer draws its Cob / Lvp labels
// was VERSION = "1.5.0";   // 1.5.0 (2026-12-02, Rassul 07:43-07:54 CT): Pb (markPb: one of the first 3 pullbacks after a Rly, ratio <= 0.7, retraces >= 0.38 from the Rly's extreme, size and volume < 0.68 of the Rly) as a badge; Rly as a blue badge; every ZigZag label / badge stacked from the candle out and kept clear of the other indicators' labels (View::keep); "build"
// was VERSION = "1.4.0";   // 1.4.0 (2026-12-02, Rassul 07:33 CT "create a Rly signal based on HHRly signal", 07:36 "the htf is the 60 min and its direction"): the blue Rly on the ZigZag - rlyOf() / hourDir(), live, repaints; mirror for a down 60-min direction
// was VERSION = "1.3.0";   // 1.3.0 (2026-12-02, Rassul 05:22-05:29 CT "price wave needs to be mor dynamic like wave volume and repaint as necessary like wave volume. same goes for the zigzag", "show the signals live and repaint them as needed"): liveView() - the forming bar is walked as if closed and the live tail is split at its extreme (as Wave Volume / ZzoDeltaLogic LIVE_SPLIT does): the wave to the extreme is judged as if complete (ratio, Cob, Lvp, Fail) and the bars after it are shown at once as the provisional opposite wave with its own ratio and Lvp / Cob test. Everything provisional is drawn (ZigZag legs dashed) and repaints; the decided waves, the status file and the nightly records are unchanged. The ZigZag carries an "Lvp" badge (05:40 CT "i also want a badge for lvp") - a box in the Cob's colour beyond the pullback pivot's ratio
// was VERSION = "1.2.1";   // 1.2.1 (2026-11-30, Rassul 08:20 CT "go"): WaveStory.h 1.1.0 - the Shortening line measures progress high to high (low to low) and carries the effort of the last push; "near" tighter; "Broke above / below"
// was VERSION = "1.2.0";   // 1.2.0 (2026-11-30, Rassul 06:24-07:32 CT "add both reads to the right", "a Trend line which measures supply and demand waves", "a break line", "key price levels as context", "i will call these two indicators price wave and wave volume", "ok build"): the pane is titled Price Wave; right of the last candle a Trend line and one event line (WaveStory.h 1.0.0) - facts only, live. No change to the waves, the Cob or the Lvp.
// was VERSION = "1.1.1";   // 1.1.1 (2026-11-29, Rassul 20:29 CT on the 6E 8:03 PM low "what about moderate local at 7:51" / "i'll go with your recomendation"): scan only - every wave also says whether its origin swept a LOCAL swing (an earlier same-side ZigZag pivot, unbroken, at most 30 bars before the origin, the pivot bar closed back through it) so the nightly can score Cobs from local sweeps before any is drawn; nothing changes on the chart   // 1.1.0 (2026-11-29, Rassul 18:48-18:50 CT "do you review the stop run and other indicator every night for refinement" / "i'll go with your recommendation"): the two thresholds are engine values (cobDr, lvpDr; his 1.8 / 0.7 are the defaults) so the nightly lra.sweepcob_score can deploy a per-market value that its judge passed (LRA-SweepCobTune-<MKT>.csv, tune() below: strict, inside fixed bands, all or nothing); scan = true (the nightly's scanner only) also records every wave's swept levels and its at-extreme flag; no rule change   // 1.0.5 (Rassul 17:47 CT screenshot "the sweep cob needs to be updated live"): the wave in progress is drawn too - its block from the last pivot to the newest bar with its ratio so far (it grows with the forming bar; no Cob / Lvp tag until the wave completes), and the ZigZag's dashed live leg carries the same ratio. 1.0.4 (Rassul 17:15 CT "why dont other bars have the ratio ?"): every wave's block carries its ratio (the Cob / Lvp / Fail / 1.8+ ones are placed first; one that would sit on another label is still left out). 1.0.3 (Rassul 16:34 CT "the origin of the cob low, its low should be below the high of the lod bar"): a bullish Cob's origin low must be below the HIGH of the bar that holds the session's low so far (session = from 5:00 PM CT, as of the wave's confirming bar); a bearish Cob's origin high above the LOW of the session-high bar. 1.0.2 (16:32-16:33 CT "why do you have +2 or + 3 or +4 ?", his pick "1"): the tag names the first swept level only ("Cob S1"); the full list stays in the status file. 1.0.1 (Rassul 2026-11-29 16:31 CT "remove x"): the pane's ratios read 2.4, not 2.4x (as on his ZigZag)
static const double COB_DR = 1.8, LVP_DR = 0.7;   // his numbers = the defaults
static const double COB_DR_MIN = 1.5, COB_DR_MAX = 2.5, LVP_DR_MIN = 0.5, LVP_DR_MAX = 0.9;   // (1.1.0) the bands a tuned value must be inside
static const int REV_BARS = 3, AVG_N = 20, AVG_MIN = 5, PB_MAX = 4;
static const int PULL_MAX = 1000000;   // (1.59.0) Pb / Tst / Tbo / Toi: no first-4 limit (PB_MAX stays for the Cob look and the Lvp)   // (1.14.0, Rassul 2026-12-02 14:08 CT "update to 4 pullbacks instead of 3") Pb and Lvp: one of the first 4 pullbacks (was 3)
static const double OUT_HI = 2.5, OUT_LO = 0.2;   // (1.8.0) outliers out of the 20-wave average (the same rule as Wave Volume)
static const bool DROP_OUT = false;   // (1.11.0, Rassul 2026-12-02 12:48 CT "then maybe we should keep the outliers", "currently the distance ratio keeps them") the plain mean of the 20 waves again, as his Distance_Ratio
static const int LOCAL_BARS = 30;   // (1.1.1) a local swing at most this many bars before the origin (= PressRead.h localRun)
static const int COB_LOOK = 50;
static const int COB_BARS = 3;
static const int COB_RUN = 3;    // (1.54.0, Rassul 2026-12-05 14:54 / 16:25 CT "a bullish cob requires at least 3 green consecutive bars and vice versa", "both because cob requires 3 in a row") the Cob wave holds 3+ consecutive candles of its colour (close > open bull, < open bear) after its origin
static const double TOI_VOL_X = 1.0;   // (1.48.0) a Toi's volume up to 1.0x the Rly / Cob's   // (1.46.0) a Cob wave's minimum bars, origin and pivot both counted   // (1.45.0) the Cob origin's 50-bar low / high
static const int MAX_BARS = 6000, KEEP_BARS = 5000;   // the host feeds at most KEEP_BARS; at MAX_BARS it replays the newest KEEP_BARS

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0, v = 0; };   // t = bar END, local seconds
// (2.6.3, Rassul 2026-12-17 19:21 CT "add the BV max value after SR , show mockup" (sr-bvmax-mockup.html), 20:38 "ad the bv max") the SR badge's
// line 1 = "SR 99+" / "SRc 29": the SR candle's BVMax as the Volume pane counts it (bsr::bvStats: BV = candles in a row before it with less volume,
// the same over candles of its own colour, the larger; capped at 99 = "99+"; 0 for no volume)
inline int bvMaxAt(const std::vector<Bar>& B, int i) {
    if (i < 0 || i >= (int)B.size()) return 0;
    const double x = B[(size_t)i].v; if (!(x > 0)) return 0; const bool g = B[(size_t)i].c >= B[(size_t)i].o;
    int all = 0, same = 0; bool da = false, ds = false; const int lo = std::max(0, i - bsr::BVM_LOOK);
    for (int j = i - 1; j >= lo && !(da && ds); --j) { const bool big = B[(size_t)j].v >= x;
        if (!da) { if (big || all >= bsr::BVM_CAP) da = true; else ++all; }
        if (!ds && (B[(size_t)j].c >= B[(size_t)j].o) == g) { if (big || same >= bsr::BVM_CAP) ds = true; else ++same; } }
    return std::max(all, same); }
inline std::string bvTxt(int v) { return v >= bsr::BVM_CAP ? std::string("99+") : std::to_string(v < 0 ? 0 : v); }
inline std::string srTop(bool self, int bvMax) { return std::string(self ? "SRc " : "SR ") + bvTxt(bvMax); }
struct RAcc { const std::vector<Bar>& B; double tick;   // (1.92.0) the bars as RangeRLogic.h reads them (= lsRangeRead's: range in whole ticks, dead = h = l = c = 0)
    int size() const { return (int)B.size(); } double v(int i) const { return rgr::ticksOf(B[(size_t)i].h, B[(size_t)i].l, tick); }
    double h(int i) const { return B[(size_t)i].h; } double l(int i) const { return B[(size_t)i].l; } double o(int i) const { return B[(size_t)i].o; } double c(int i) const { return B[(size_t)i].c; }
    bool dead(int i) const { return B[(size_t)i].h == 0 && B[(size_t)i].l == 0 && B[(size_t)i].c == 0; }
    double vol(int i) const { return B[(size_t)i].v; }   // (2.23.0) the trigger's volume ratio
    const std::function<double(int)>* pf = nullptr;   // (2.10.0) the candle's volume POC (the host's reader; NAN = not known): the trigger's 6th condition
    double poc(int i) const { return pf && *pf ? (*pf)(i) : NAN; } };
struct Wave {
    int s = -1, e = -1, conf = -1, dir = 0;   // s = the origin pivot bar, e = its own pivot bar, conf = the bar that confirmed it
    double size = 0, dr = 0, origin = 0;      // dr 0 = no average yet
    bool cob = false, lvp = false, fail = false; int pbOf = -1;   // pbOf = the Cob wave this one is a pullback of
    bool cobT = false;                         // (2.13.4) a Cob from a TEST of an earlier sweep (testOf): its badge reads "Cob?"
    bool cobHid = false;                       // (2.12.6; 2.12.8: the 60-minute candle only) a view only: a Cob whose 30 / 60-minute candle did not close with it (or has not closed yet) - not drawn as a Cob (cob = false)
    bool live = false;                         // (1.3.0) provisional: only in a liveView() copy, repaints
    bool pb = false;                           // (1.5.0) Pb: a small, light pullback of a Rly - see pbOfRly()
    int tgp = -1; double tgx = 0, tge = 0;   // (1.93.0) on a Rly / Cob: the candle that reached the Liquidity column's TgPoc (-1 = none), the TgPoc, its extension - see markTgPoc()
    double tpx = 0;   // (2.11.0) the P a Tpoc tested (to show only the deeper of Tpoc / TLpoc)
    bool tlpoc = false; double lp = 0;   // (1.90.0) TLpoc: the Tpoc rules on the Liquidity column's LPoc (lp = the LPoc tested) - see markTLpoc()
    bool lpc = false; double lpd = 0, lpa = 0, lpL = 0;   // (1.90.0) a TLpoc candidate (every rule but the allowance met, within 0.50 ATR + 1 tick): lpd = short of the LPoc in ATR (<= 0 = through), lpa = the ATR, lpL = the LPoc - recorded for the nightly allowance tuning
    bool tpoc = false;  // (1.67.0) Tpoc: a 50%+ pullback that tests the Rly / Cob's Wave POC (P) within TPOC_ATR - see markTpoc()
    bool toi = false;   // (1.48.0) Toi: a deep pullback that tests the Rly / Cob origin bar (or the bar after it)
    bool bkt = false;   // (1.34.0) a pullback wave whose pivot trades back below the breakout candle's high (bear: above its low) - sets up an R like a Pb / Tst
    double th = 0, thRef = 0;                  // (2.15.0) the thrust of this wave's pivot (lsSOT's: how far it went past both of the 2 same-side pivots before it, in points; 0 = none) and the pivot price it went past
    bool sot = false; std::string sotLv;       // (2.15.0) SoT: a shorter thrust that swept a level which still had stops - see sotOf(); sotLv = the level its badge names
    bool rlyE = false;                         // (2.70.0) the easier Rly (rlyEasyOf), only where there is no Rly / Cob: an italic badge
    bool rly = false;                          // (1.4.0) Rly: a rally wave over the last swing high (under the last low) - see rlyOf()
    bool tst = false;                          // (1.27.0) Tst: a pullback that tested the Rly / Cob wave's break line - see markTst()
    bool cbo = false;   // (2.13.0, Rassul 2026-12-19 14:48 CT "we will call the breakout that is coming from the sweep a CBO") a BO / BD wave whose origin swept a key level nobody had swept yet (sweptBy, the Cob's level rule; no ratio): its breakout candle reads CBO / CBD
    bool bko = false; int bkoBar = -1; double bkoLvl = 0;   // (2.0.3) a BO / BD wave (not a Rly / Cob): the wave holding a breakout candle (bkoBar) through the swing at bkoLvl - its pullbacks get the tests a Rly's get
    long long bkoT = 0;                        // (2.0.3) on a pullback: tested only as the pullback of a BO / BD wave - the END time of that breakout candle (its badge shows only when that BO / BD was in sync)
    double ret = -1;                           // (1.63.0) the retracement of the Rly / Cob this pullback was badged for (0.55 = 55%), -1 = none
    int cut = -1;                              // (1.91.0) on a Rly / Cob: the last candle its pullback look may use - the candle the first pullback wave past the limit starts from (markLimit; -1 = not cut by the limit) - an R after one of its tests must come by then (markRev), and its pullback is no longer active (LRA_PBA_)
    int rev = -1;                              // (1.87.0) the R candle after this test pullback - Tst / Tbo / Tor / Tpoc (bar index), -1 = none - see markRev() (1.85.0-1.86.0: after a Tpoc only; 1.13.0-1.84.1: after a Pb / Lvp / Tst ...)
    std::string lv;                            // the swept levels ("S1/LonLO")
    bool sl = false;                           // (1.1.1, scan only) the origin swept a local swing and the pivot bar closed back through it
    std::string sw; bool ext = false;          // (1.1.0, scan only) every wave: the levels it swept and whether its origin is at the session extreme
};
inline bool parW(const Wave& w) { return w.rly || w.cob || w.bko; }
// (2.0.4) the Rly / Cob a pullback wave j was tested against - the first pass's forward rule (markTst etc., no BO / BD flags yet) read backwards:
// a wave the pullback's way that is a Rly / Cob ends the look (no parent), the first wave the other way that is a Rly / Cob is the parent; a BO / BD
// wave is passed over (its own tests carry bkoT - review H1: a Cob's Tbo after the Cob's BO wave was judged as the BO's); at most PAR_LOOK waves
// back (the tests stop after 4 pullbacks; 7 waves back at most on every fixture); -1 = none
static const size_t PAR_LOOK = 64;
template <class EngT> inline int pullParent(const EngT& E, size_t j) {
    if (j >= E.W.size()) return -1;
    const Wave& w = E.W[j];
    for (size_t i = j; i-- > 0 && j - i <= PAR_LOOK; ) { const Wave& p = E.W[i];
        if (p.dir == w.dir) { if (p.rly || p.cob) return -1; continue; }
        if (p.rly || p.cob) return (int)i; }
    return -1; }

// (1.90.0) lsLiquidityColumn's LPoc of ONE Rly / Cob (its origin / extreme = this engine's wave, as Price Wave posted it in LRA_PBA_), by candle
// END time (changes only), and the TLpoc allowance (x ATR; the nightly may tune it per market in LRA-LiqColumn-<MKT>.csv)
struct LpFeed { int dir = 0; double org = 0, ext = 0, tolAtr = 0.15; std::vector<std::pair<long long, double> > h; };
// (1.93.0) a reached TgPoc kept by its candle (no repaint): the Rly / Cob's direction and origin, the TgPoc
struct TgKeep { int dir = 0; double px = 0, org = 0; long long te = 0;   // te (review) = the Rly / Cob's extreme candle end: a later Rly from the same origin price never takes it
    bool operator==(const TgKeep& o) const { return dir == o.dir && px == o.px && org == o.org && te == o.te; } bool operator!=(const TgKeep& o) const { return !(*this == o); } };
struct Engine; inline int rotAt(const Engine& T, int i);   // (2.0.6) Engine::addBar records each closed candle's rotation with it
struct HrCache;   // (2.13.0) the hourly colours (defined with hrKey, below)
struct DhCache;   // (2.17.7) the daily / 4-hour colours worked out on an engine's own candles (dhOf, below)
// (2.16.0) a breakout candle: its bar, side, the swing it broke (bar, price), its Thrust; cbo = the first one after a turn that swept a key level (swept = that level's name, org = the turn's bar)
struct BrkSig { int bar = -1, dir = 0, pivBar = -1, ok = -1;   /* (2.33.0) ok = the candle whose close made it a CBO / CBD (bar itself, or a later one of the wave) */ double piv = 0, th = 0; bool cbo = false; int org = -1; std::string swept; };
// (2.47.0) when a level was made: London's at 7:30 or at the day session's open when that is earlier (copper 7:10, gold and 6E 7:20: its candles stop there, KeyLevelsLogic.h). cobs::keyFormT says 7:30, so a low
// between that open and 7:30 did not count as one under LonLO (copper Dec 14: 5.3500 at 7:21, the 8:33 low 5.3545 is not deeper)
template <class BarT> inline long long keyForm(const std::string& nm, long sess, int openMin, const std::vector<BarT>& B, const std::vector<svl::Cls>& cls, int p0) {
    const long long t = cobs::keyFormT(nm, sess, openMin, B, cls, p0); return nm == "LonLO" || nm == "LonHI" ? std::min(t, (long long)sess * 86400 + openMin * 60LL) : t; }
struct Engine {
    std::string mkt; double tick = 0.25; int perSec = 180, openMin = 510, closeMin = 900;
    std::shared_ptr<const aln::Tl> dhT, h4T, m3T;   // (2.42.0) m3T = the 30-minute one;   (2.17.7) the daily chip over time as the chart shows it, (2.17.9) the 4-hour one (hrTimeline, H4_P): the host sets them; empty = worked out on this engine's candles
    mutable std::shared_ptr<DhCache> dhc;   // (2.17.7) that walk, shared by the engine's copies (the live view)
    mutable std::shared_ptr<HrCache> hrc;   // (2.13.0) the hourly walk the Cob gate uses, shared by this engine's copies (the live view) so it is walked again only when a closed hour changes
    std::vector<Bar> B; std::vector<klv::Bar> K; std::vector<svl::Cls> cls; cobs::Htf H; std::vector<cobs::HSnap> hs;
    std::map<long, std::map<std::string, double> > L;   // a session's key levels, known from its first RTH bar
    int d = 0, ext = 0, start = 0, zzD = 0; std::vector<Wave> W;   // (2.41.0) zzD: liveView only - the way the ZigZag goes with the forming candle (d is 0 there)
    std::vector<signed char> csC;   // (2.0.9) csC[i] = the close vs the prior candle, latched: +1 once a close above the prior high, -1 below the prior low, an inside close keeps it (B.size() entries)
    std::vector<signed char> rotC;   // (2.0.6) rotC[i] = the confirmed 3-bar rotation when candle i CLOSED (+1 up, -1 down, 0 none) - B.size() - 1 entries (the newest candle: rotAt now)
    int rotD = 0, rotS = -1;   // (2.0.4) in a liveView() copy: the confirmed rotation (d / start, which liveView clears) - see rotAt
    double cobDr = COB_DR, lvpDr = LVP_DR; bool scan = false;
    // (2.21.0, Rassul 2026-12-24 20:16 CT "yes" to fixing the 4-hour key levels) a higher time frame chart's candles are too big for the levels of a part of a session (PDH right on 57 of 239
    // sessions on 4 hours): the 3-minute chart's own values (the host reads its post / file, KeyLvPost.h; kept across reset()); a session it does not know shows none of them on a chart
    // over 1 hour, a 30 / 60-minute chart keeps its own. Null = as before (the other indicators, the tests)
    std::shared_ptr<const std::map<long, std::map<std::string, double> > > L3;
    static bool sesLv(const std::string& n) { return n == "ONH" || n == "ONL" || n == "LonHI" || n == "LonLO" || n == "AsiaHI" || n == "AsiaLO" || n == "PDH" || n == "PDL"; }
    void fix3(long sess, std::map<std::string, double>& m) const {
        const auto it = L3->find(sess); if (it == L3->end() && perSec <= 3600) return;
        if (perSec > 3600) for (auto k = m.begin(); k != m.end();) if (sesLv(k->first)) k = m.erase(k); else ++k;   // (review 4) a 30 / 60-minute chart keeps its own where the 3-minute chart knows only some
        if (it != L3->end()) for (const auto& kv : it->second) if (sesLv(kv.first)) m[kv.first] = kv.second; }
    // (2.21.0) the part of the session that makes the level is over before candle i ends: a trade past the level is then one after it (all before is in the level itself)
    bool lvOver(const std::string& n, int i) const {
        const bool on = n == "ONH" || n == "ONL", lon = n == "LonHI" || n == "LonLO", as = n == "AsiaHI" || n == "AsiaLO"; if (!on && !lon && !as) return true;
        if (i < 0 || i >= (int)cls.size()) return true; const svl::Cls& q = cls[(size_t)i]; if (q.startSec >= 17 * 3600) return false;
        return q.startSec + perSec > (on ? openMin * 60 : lon ? std::min(openMin, 450) * 60 : 2 * 3600); }
    bool sesAvg = true;       // (2.22.0) the wave ratios against waves of the same session; false = any session, the 2.21.2 average (tests of the other rules on short files); kept across reset
    bool dayGate = true;      // (2.17.8) the daily chip first (dailyOk); false = the signals without it (tests of the other rules)
    bool cobHtfOn = true;   // (2.12.6) the Cob filter (cobHtfFilter) in liveView; false = every Cob drawn as before (tests of other rules)
    // (2.7.0, Rassul 2026-12-17 21:05-21:09 CT HG 7:48 PM "why isn't this a cob", "yes") overnight Cobs: an origin before the RTH open counts the session
    // key levels known at that candle (KeyLevelsLogic at that bar: PDH / PDL, PFH / PFL, PWH / PWL, CWH / CWL, AsiaHI / AsiaLO after 2:00 AM, LonHI / LonLO
    // after 7:30 AM - the levels file's own overnight set; no ONH / ONL / PHH / PHL before the open) as well as the 3-hour S / R; false = RTH only (2.6.3);
    // kept across reset()
    bool onCob = true;
    mutable std::map<long, std::map<std::string, double> > LN;   // (2.7.0) the overnight levels per session x 4 + phase (0 before 2:00 AM, 1 to 7:30 AM, 2 after)
    bool onOk() const { return onCob && !htf() && perSec > 0 && perSec < 3600; }
    const std::map<std::string, double>* lvAt(int p) const {   // (2.7.0) the key levels known at candle p: RTH = the session's (L), overnight = LN
        if (p < 0 || p >= (int)B.size() || p >= (int)cls.size()) return nullptr;
        const svl::Cls& c = cls[(size_t)p];
        if (c.kind == svl::RTH) { const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(c.sess); return it == L.end() ? nullptr : &it->second; }
        if (c.kind != svl::ON || !onOk() || K.size() != B.size()) return nullptr;
        const long long es = ((B[(size_t)p].t % 86400) + 86400) % 86400; const int em = (int)(es / 60);
        const int ph = es >= 17 * 3600 ? 0 : em <= 2 * 60 ? 0 : em <= 7 * 60 + 30 ? 1 : 2;
        const long key = c.sess * 4 + ph;
        std::map<long, std::map<std::string, double> >::iterator it = LN.find(key);
        if (it == LN.end()) {
            const std::vector<klv::Bar> Kp(K.begin(), K.begin() + (long)p + 1);
            std::map<std::string, double> m; for (const klv::Level& x : klv::compute(Kp, perSec, openMin, closeMin, tick)) m[x.code] = x.price;
            it = LN.emplace(key, m).first;
            while (LN.size() > 160) LN.erase(LN.begin());
            it = LN.find(key); if (it == LN.end()) return nullptr; }
        return &it->second; }
    bool srRule = false;   // (2.12.6, Rassul 2026-12-19 10:08 CT "also determine if i should keep the stop run requirement or just the 30/60m close requirement?", 10:1x "30/60 close only": 702 Cobs, 7 markets, Aug-Dec 18 - with or without a stop run they fail alike [21% / 24% once the 30 / 60-min close is required]; the stop run only cut two thirds of them) OFF: no stop run needed (the SR badges still show). true = the 2.6.0 rule (tests / studies): a Cob needs a stop run on the wave before it; kept across reset()
    bool stopsRule = true;   // (2.1.0) a Cob's swept level must still have had its stops (false = the 2.0.9 rule - tests / studies); kept across reset()   // (1.1.0) kept across reset(): the host / the scanner set them
    std::function<double(int)> cpocAt;   // (2.10.0) the host's reader of candle i's volume POC (IRT's volume at price; NAN = not loaded), kept across reset
    rgr::State rr; double rrPrevC = NAN; bool rrGate = true; bool cobHH = COB_HH_ON; bool cobTest = COB_TEST_ON;   /* (2.13.4) cobTest: the Cob from a test (testOf), kept across reset */ /* (2.13.1) the Cob's higher high (COB_HH_ON); kept across reset; off = the 2.13.0 rule (tests on older fixtures) */   // (1.92.0) the Range Read R per bar (RangeRLogic.h); rrGate (kept across reset) = an R needs it
    struct Look { int cob = -1, n = 0; }; std::vector<Look> looks;
    struct Ext { int hiI = -1, loI = -1; }; std::map<long, Ext> X;   // (1.0.3) a session's high bar / low bar so far (the first bar at that price)
    std::map<long, Ext> XR;   // (1.10.0) the same, RTH bars only: a wave starting in RTH is judged against the RTH high / low
    long long offExt_ = 0;   // sweeps of 1.8x+ that were not at the session extreme (not a Cob)
    long long cobs_ = 0, lvps_ = 0, fails_ = 0, noSr_ = 0, noHH_ = 0;   /* (2.13.0) noHH_ = 1.8x+ waves turned away for no higher high (lower low) */   // (2.6.0) noSr_ = Cobs turned away for no stop run on the wave before
    // (1.64.0, Rassul 2026-12-07 10:51-10:52 CT "a rly high must close above the session vwap and vice versa") the Session VWAP at each bar's
    // close, as lsSessionVWAP draws it: RTH bars = the RTH VWAP from the open, overnight bars = the O/N VWAP from 17:00, after the close = the
    // RTH VWAP frozen; typical price (h + l + c) / 3 x volume (svl::Acc). 0 = none yet
    std::vector<std::pair<int, int> > brkSw;   // (2.72.0) every break of the last swing (candle, side), for the strips: swingBreaks
    std::vector<BrkSig> brk;   // (2.16.0) the live view's breakout candles (liveView -> markBko), so the drawing does not look for them again
    std::vector<double> VW; svl::Acc accR, accO; long vwSess = -1; double rthLast = 0;
    svl::Acc accW; long vwWeek = -1;   // (1.80.0) the WEEKLY VWAP on a 3-hour+ chart (from Sunday 5 PM CT)
    bool htfMode = false;   // (1.82.0, Rassul 2026-12-08 14:52-14:56 CT "what we discussed should not be drawing relative strength etc.. maybe you should create a htf separate version", "go") set by lsPriceWaveHTF only - the normal Price Wave never switches to the 3-hour rules
    bool htf() const { return htfMode && perSec >= 1800; }   // (2.12.7, Rassul 2026-12-19 10:49 CT "also make the price wave so it works on 30 min and 60 min charts", 10:5x "Like the 3-hour", "3-bar") lsPriceWaveHTF on a 30 / 60-minute chart = the 3-hour rules (was 3-hour+ only: perSec >= 10800)
    // was: return htfMode && perSec >= 10800;   // (1.80.0) Rassul 2026-12-08 12:14-13:54 CT, the 3-hour Rly mockup v15, "okay build": the 3-hour+ rules
    LpFeed lpf;   // (1.90.0) the column's LPoc (the host sets it from LRA_LPC_; empty = no column on this chart)
    std::map<long long, std::pair<int, double> > tlKeep;   // (1.90.0 review) the DECIDED TLpocs (pivot candle end -> the pullback's direction, the LPoc tested): a TLpoc stays one when the column moves on to
                                          // a newer wave or restarts (no repaint); the host keeps it across replays and restarts (the tests file)
    LpFeed tgf;   // (1.93.0) the column's TgPoc history (the host sets it from LRA_TGC_, the LPoc record's format; empty = no column)
    std::map<long long, TgKeep> tgKeep;   // (1.93.0) the reached TgPocs (candle end -> the wave), kept across replays and restarts (the host's tests file, TGP lines)
    std::map<long long, double> poc;   // (1.67.0) the Wave POC (P) of each Rly / Cob, by its origin candle's time (the host fills it from IRT's volume at price); 0 = none

    void reset() { hrc.reset(); dhc.reset(); brk.clear(); brkSw.clear(); VW.clear(); accR.reset(); accO.reset(); accW.reset(); vwWeek = -1; vwSess = -1; rthLast = 0; B.clear(); K.clear(); cls.clear(); H.reset(); hs.clear(); L.clear(); LN.clear(); poc.clear(); lpf = LpFeed(); tlKeep.clear(); tgf = LpFeed(); tgKeep.clear(); d = 0; ext = 0; start = 0; W.clear(); looks.clear(); X.clear(); XR.clear(); offExt_ = 0; cobs_ = lvps_ = fails_ = noSr_ = 0; rr.resetR(); rrPrevC = NAN; rotC.clear(); csC.clear(); }
    bool setMarket(const std::string& root, double tk, int spb) {
        const std::string m0 = mkt; reset(); mkt = cobs::mktKey(root); if (mkt != m0) { dhT.reset(); h4T.reset(); m3T.reset(); } tick = tk > 0 ? tk : 0.25; perSec = spb > 0 ? spb : 180;
        return svl::rthOf(mkt.c_str(), openMin, closeMin);
    }
    int partAt(long long tEnd) const { if (!sesAvg) return 0; const long long dd = tEnd >= 0 ? tEnd / 86400 : -((86399 - tEnd) / 86400); return zzd::sesPart(svl::classify((long)dd, (int)(tEnd - dd * 86400), perSec, openMin, closeMin), perSec); }   // (2.22.0) the session of a candle by its end (the forming one too); 0 on 30-minute candles and up
    int partOf(int bar) const { return bar < 0 || bar >= (int)B.size() ? -1 : partAt(B[(size_t)bar].t); }   // -1 = no such candle: matches nothing
    int partW(const Wave& w) const { return zzd::wavePart(partOf(w.s), partOf(w.e)); }   // a wave's session
    double avgPrev(int dir, size_t upto, int part) const {   // (2.22.0) part = the wave's session: only the waves of that session count
          // (1.8.0, Rassul 2026-12-02 09:27 CT "remove outliers (typically caused by open and close times)") the
        // mean of the last AVG_N same-way waves without those above OUT_HI x / below OUT_LO x their median (all of them if fewer than AVG_MIN stay)
        std::vector<double> v; const int N = sesAvg ? zzd::sesWaves(part) : AVG_N; for (size_t k = upto; k-- > 0 && (int)v.size() < N;) if (W[k].dir == dir && partW(W[k]) == part) v.push_back(W[k].size);
        if ((int)v.size() < AVG_MIN) return 0;
        std::vector<double> o = v; std::sort(o.begin(), o.end()); const double md = o.size() % 2 ? o[o.size() / 2] : 0.5 * (o[o.size() / 2 - 1] + o[o.size() / 2]);
        double s = 0; int n = 0; for (double x : v) if (!DROP_OUT || (x <= OUT_HI * md && x >= OUT_LO * md)) { s += x; ++n; }
        if (n < AVG_MIN) { s = 0; n = 0; for (double x : v) { s += x; ++n; } }
        return n > 0 && s > 0 ? s / n : 0;
    }
    std::string sweptBy(const Wave& w, int leg = -1, bool to4 = false) const {   // to4 (2.48.0): the hours after the day session's end too, with the day's levels
        //   // leg >= 0: a level counts only when nothing traded through it before that candle (the start of the last leg into the origin)
        const int p0 = w.s, p1 = w.e, j = w.conf; if (p0 < 0 || p1 <= p0 || j >= (int)B.size() || hs.size() != B.size()) return std::string();
        const int side = w.dir; const double eps = tick * 0.25;
        const double e0 = side > 0 ? B[(size_t)p0].l : B[(size_t)p0].h, e1 = side > 0 ? B[(size_t)p1].h : B[(size_t)p1].l, c1 = B[(size_t)p1].c;
        std::string out; auto add = [&](const char* nm) { if (!out.empty()) out += "/"; out += nm; };
        auto through = [&](double v) { return side > 0 ? (e0 < v && v < e1) : (e1 < v && v < e0); };   // (1.89.0) as lsCobSignal: the pivot back beyond it (no close needed)
        (void)c1;
        const cobs::HSnap& h = hs[(size_t)p0];
        // (2.1.0, Rassul 2026-12-16 18:58-19:26 CT "update the cob code also to only use levels that have stops" - CobSignalLogic 1.20.0 stopsLeft):
        // a level counts only if no candle traded a tick through it between the moment it was set and the start of the push into this origin
        // (the start pivot of the wave before this one); unknown push = as before
        // the push = the staircase into the origin: the wave before this one, extended back while each earlier same-way wave started beyond it
        // (lower highs into a low, higher lows into a high) - a small 3-bar bounce inside the decline does not restart the push
        // (2.4.0, Rassul 2026-12-17 12:13-12:14 CT GC 9:09 "it went lower right ?", "yes": the same push as the SR badge, BarStopRun 1.3.0) the push = from
        // the highest high (a Cob from a low; mirror) since the last candle that went past the origin's extreme - the whole decline into a new low, so
        // a level its earlier legs swept still counts (2.1.0 - 2.3.2: the staircase of the waves, which restarted at a slightly higher pullback high)
        int ps = -1;
        if (stopsRule) { int a = p0 - 1; while (a >= 0 && !(side > 0 ? B[(size_t)a].l < e0 - eps : B[(size_t)a].h > e0 + eps)) --a;
            ps = std::max(0, a + 1); double hb = side > 0 ? B[(size_t)ps].h : B[(size_t)ps].l;
            for (int k = ps; k < p0; ++k) { const double x = side > 0 ? B[(size_t)k].h : B[(size_t)k].l; if (side > 0 ? x > hb : x < hb) { hb = x; ps = k; } } if (leg >= 0) ps = leg; }
        if (side > 0) { if (!(h.dir >= 0 || e0 > h.ext + eps)) {      // the origin is the low of the 3-hour down swing
                if (h.s1ok && through(h.s1) && cobs::stopsLeft(B, h.s1, 1, h.s1t, ps, tick)) add("S1");
                if (h.s2ok && std::fabs(h.s2 - h.s1) > eps && through(h.s2) && cobs::stopsLeft(B, h.s2, 1, h.s2t, ps, tick)) add("S2"); } }
        else { if (!(h.dir <= 0 || e0 < h.ext - eps)) {
                if (h.r1ok && through(h.r1) && cobs::stopsLeft(B, h.r1, -1, h.r1t, ps, tick)) add("R1");
                if (h.r2ok && std::fabs(h.r2 - h.r1) > eps && through(h.r2) && cobs::stopsLeft(B, h.r2, -1, h.r2t, ps, tick)) add("R2"); } }
        const svl::Cls& c = cls[(size_t)j]; const svl::Cls& c0 = cls[(size_t)p0];
        const std::map<std::string, double>* lvm = nullptr;
        if (c.kind == svl::RTH && c0.kind == svl::RTH && c.sess == c0.sess) lvm = lvAt(j);
        else if (onOk() && c0.kind == svl::ON && (c.kind == svl::ON || c.kind == svl::RTH) && c.sess == c0.sess) lvm = lvAt(p0);   // (2.7.0) an overnight origin
        else if (to4 && c.kind == svl::POST && (c0.kind == svl::RTH || c0.kind == svl::POST) && c.sess == c0.sess) { const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(c.sess); if (it != L.end()) lvm = &it->second; }
        {
            if (lvm) { const std::map<std::string, double>& lvs = *lvm;
                static const char* const LO[] = { "ONL", "PDL", "PFL", "LonLO", "PWL", "AsiaLO", "PHL", "CWL" };   // (2.1.0) + this week's high / low (Rassul 19:26 "yes")
                static const char* const HI[] = { "ONH", "PDH", "PFH", "LonHI", "PWH", "AsiaHI", "PHH", "CWH" };
                for (int q = 0; q < 8; ++q) { const char* nm = side > 0 ? LO[q] : HI[q]; const std::map<std::string, double>::const_iterator v = lvs.find(nm);
                    if (v != lvs.end() && std::isfinite(v->second) && through(v->second)
                        && cobs::stopsLeft(B, v->second, side, keyForm(nm, c.sess, openMin, B, cls, p0), ps, tick)) add(nm); }
            }
        }
        return out;
    }
    // (1.76.0, Rassul 2026-12-08 13:31 CT "indicate the key level that was swept on tests also, on the second line and move the retracement to the third line") the key levels a PULLBACK's pivot swept: its pivot candle traded
    // beyond the level (a down pullback: under a low level; an up pullback: over a high level) and that candle or the next closed back. RTH, the
    // session's own key levels; "/"-joined in the sweptBy order, empty = none
    std::string pullSwept(const Wave& p) const {
        const int e = p.e, n = (int)B.size(); if (e < 0 || e >= n || cls.size() != B.size()) return std::string();
        const svl::Cls& c = cls[(size_t)e]; if (c.kind != svl::RTH && !htf()) return std::string();   // (1.80.0) 3-hour: overnight pivots too
        const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(c.sess); if (it == L.end()) return std::string();
        const bool low = p.dir < 0; const double eps = tick * 0.25; const Bar& b = B[(size_t)e];
        const double c2 = e + 1 < n ? B[(size_t)e + 1].c : b.c;
        static const char* const LO[] = { "ONL", "PDL", "PFL", "LonLO", "PWL", "AsiaLO", "PHL" };
        static const char* const HI[] = { "ONH", "PDH", "PFH", "LonHI", "PWH", "AsiaHI", "PHH" };
        std::string out;
        for (int q = 0; q < 7; ++q) { const char* nm = low ? LO[q] : HI[q]; const std::map<std::string, double>::const_iterator v = it->second.find(nm);
            if (v == it->second.end() || !std::isfinite(v->second)) continue; const double x = v->second;
            if (htf() && !lvOver(nm, e)) continue;   // (2.21.0) as rlyBroke (1.69.6): a level still being made
            const bool beyond = low ? b.l < x - eps : b.h > x + eps, back = low ? (b.c > x || c2 > x) : (b.c < x || c2 < x);
            if (beyond && back) { if (!out.empty()) out += "/"; out += nm; } }
        return out;
    }
    // (2.5.0, Rassul 2026-12-17 15:13 CT "make sure you look for the stoprun no matter the level around the origin of the cobs", 15:32 "Yes") of the
    // levels a Cob swept (w.lv, "/"-joined), the one nearest its origin's extreme and its price (S1 / S2 / R1 / R2 from the 3-hour snapshot at the
    // origin, the key levels from the session's own); none found = ("", 0)
    std::pair<std::string, double> nearestSwept(const Wave& w) const {
        const int p0 = w.s, n = (int)B.size(); if (p0 < 0 || p0 >= n || w.lv.empty() || hs.size() != B.size() || cls.size() != B.size()) return std::make_pair(std::string(), 0.0);
        const int j = w.conf >= 0 && w.conf < n ? w.conf : (w.e >= 0 && w.e < n ? w.e : p0);
        const double e0 = w.dir > 0 ? B[(size_t)p0].l : B[(size_t)p0].h; const cobs::HSnap& h = hs[(size_t)p0];
        const std::map<std::string, double>* lvm = cls[(size_t)p0].kind == svl::ON && onOk() ? lvAt(p0) : nullptr;   // (2.7.0) an overnight origin: the levels known there
        if (!lvm) { const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(cls[(size_t)j].sess); if (it != L.end()) lvm = &it->second; }
        std::string best; double bp = 0; size_t a = 0;
        while (a <= w.lv.size()) { const size_t c = w.lv.find('/', a); const std::string nm = w.lv.substr(a, c == std::string::npos ? std::string::npos : c - a);
            double px = NAN;
            if (nm == "S1") px = h.s1; else if (nm == "S2") px = h.s2; else if (nm == "R1") px = h.r1; else if (nm == "R2") px = h.r2;
            else if (lvm) { const std::map<std::string, double>::const_iterator v = lvm->find(nm); if (v != lvm->end()) px = v->second; }
            if (std::isfinite(px) && px > 0 && (best.empty() || std::fabs(px - e0) < std::fabs(bp - e0))) { best = nm; bp = px; }
            if (c == std::string::npos) break;
            a = c + 1;
        }
        return std::make_pair(best, bp);
    }
    // (2.13.4, Rassul 2026-12-19 20:26 CT "even if it is a lower high , it can be a test of the sweep because many times there is a sweep of a fresh level with
    // stops and then multiple tests prior to a cob", 20:27 "Rest of the session", 20:28 "as long as the frist trade takes out the stops and then the cob high is
    // abvoe the low of the uppivot") a Cob from a TEST of an earlier sweep: w's origin swept nothing new (sweptBy empty), but an earlier wave of w's direction
    // in the same session started at a fresh sweep (sweptBy: the first trade through a level with stops), no candle has gone past that sweep's extreme since
    // (a new high past it = a new sweep; rest of the session otherwise), and w's origin candle reaches the sweep's pivot candle (bearish: w's origin high above
    // the LOW of the up-pivot candle that swept; bullish: its low under that down-pivot candle's HIGH). Returns that sweep's levels ("R1/PDH/PFH"), the latest
    // sweep first; empty = none. CL 12/18: the 9:24 HOD (81.53, low 81.35) swept R1 / PDH / PFH, the 9:39 lower high (81.50) tests it -> the 1.85x wave down
    std::string testOf(const Wave& w) const {
        const int n = (int)B.size(), p0 = w.s; if (!cobTest || p0 < 0 || p0 >= n || cls.size() != B.size() || hs.size() != B.size()) return std::string();
        const int d = w.dir; const double eps = tick * 0.25, e0 = d > 0 ? B[(size_t)p0].l : B[(size_t)p0].h;
        const svl::Cls& c0 = cls[(size_t)p0]; if (c0.kind == svl::NONE) return std::string();
        for (size_t k = W.size(); k-- > 0;) { const Wave& q = W[k]; if (q.dir != d || q.s < 0 || q.s >= p0) continue;
            const svl::Cls& cq = cls[(size_t)q.s]; if (cq.kind == svl::NONE || cq.sess != c0.sess) break;   // this session only
            const Bar& pv = B[(size_t)q.s]; const double x = d > 0 ? pv.l : pv.h;   // the sweep's pivot candle and its extreme
            bool past = false; for (int i = q.s + 1; i <= p0 && !past; ++i) past = d > 0 ? B[(size_t)i].l < x - eps : B[(size_t)i].h > x + eps;
            if (past) continue;   // price went past this sweep (a newer sweep, or none)
            if (!(d > 0 ? e0 < pv.h - eps : e0 > pv.l + eps)) continue;   // the test reaches the sweep's pivot candle
            const std::string sw = sweptBy(q); if (!sw.empty()) return sw; }
        return std::string();
    }
    bool atExtreme(const Wave& w) const {   // (1.45.0, Rassul 2026-12-05 10:26 CT "the low of the cob origins low bar should be below the high of the 50 bar low bar")
        // bullish: the origin bar's low is under the HIGH of the bar holding the lowest low of the last COB_LOOK bars (ending at the origin);
        // bearish: the origin bar's high is above the LOW of the 50-bar-high bar. Replaces the session / RTH low-bar test of 1.0.3 / 1.10.0.
        if (w.s < 0 || w.s >= (int)B.size()) return false;
        const int a = std::max(0, w.s - COB_LOOK + 1); int k = w.s;
        for (int j = a; j <= w.s; ++j) { if (w.dir > 0 ? B[(size_t)j].l < B[(size_t)k].l : B[(size_t)j].h > B[(size_t)k].h) k = j; }
        return w.dir > 0 ? B[(size_t)w.s].l < B[(size_t)k].h : B[(size_t)w.s].h > B[(size_t)k].l;
    }
    bool cobShape(const Wave& w) const {   // (1.46.0) 3+ bars and no overlap with the origin bar (see VERSION)
        if (w.s < 0 || w.e < 0 || w.e - w.s + 1 < COB_BARS || w.e >= (int)B.size()) return false;
        { int run = 0, best = 0; for (int j = w.s + 1; j <= w.e; ++j) { const Bar& x = B[(size_t)j]; run = (w.dir > 0 ? x.c > x.o : x.c < x.o) ? run + 1 : 0; best = std::max(best, run); }
          if (best < COB_RUN) return false; }   // (1.54.0) 3 in a row of its colour
        const Bar& o = B[(size_t)w.s];
        for (int j = w.e - 1; j <= w.e + 1; ++j) { if (j <= w.s || j >= (int)B.size()) continue;
            if (w.dir > 0 ? B[(size_t)j].l > o.h : B[(size_t)j].h < o.l) return true; }
        return false;
    }
    // (1.64.0, Rassul 2026-12-07 10:44 CT "the cob always has more distance and volume than the prior wave of the same type ... in this case
    // the cob on nq must have more distance and volume but it didn't so it is not a cob"): the Cob wave beats the previous wave of its own
    // direction on BOTH distance and volume (the candles after the origin up to the pivot, as Wave Volume sums them)
    double wvol(const Wave& w) const { double v = 0; for (int i = w.s + 1; i <= w.e && i < (int)B.size(); ++i) v += B[(size_t)i].v; return v; }
    // (2.13.0, Rassul 2026-12-19 14:46 CT "i think we should alos require a cob to make a higher high  for bullish and a lower low for bearish. add the
    // condition", form "The high it fell from"): the Cob's pivot beyond the swing the wave into its origin started from (bullish: its high over the
    // high the decline into the sweep began at; bearish: its low under that low). COB_HH_ON
    bool makesHH(const Wave& w) const {
        if (W.empty() || w.e < 0 || w.e >= (int)B.size()) return true;
        const Wave& p = W.back();
        if (p.dir == w.dir || p.s < 0 || p.s >= (int)B.size()) return true;
        return w.dir > 0 ? B[(size_t)w.e].h > B[(size_t)p.s].h + 1e-9 : B[(size_t)w.e].l < B[(size_t)p.s].l - 1e-9; }
    bool beatsPrior(const Wave& w) const {   // (2.4.0, Rassul 2026-12-17 12:14 CT "change the second rule so it works because the wave is bigger .. so the wave is required to be bigger"): distance only (1.64.0 - 2.3.2: distance AND volume)
        for (size_t k = W.size(); k-- > 0;) { const Wave& q = W[k]; if (q.dir != w.dir) continue;
            return w.size > q.size + 1e-12; }
        return true;   // no earlier wave of its direction: nothing to beat
    }
    bool localSweep(const Wave& w) const {   // (1.1.1) the nearest earlier same-side pivot still unbroken when this origin printed
        bool have = false; double later = 0; const double eps = tick * 0.5;
        for (size_t k = W.size(); k-- > 0;) { const Wave& q = W[k]; if (q.dir != w.dir) continue;
            if (w.s - q.s > LOCAL_BARS) break;
            const bool unbroken = !have || (w.dir > 0 ? q.origin < later - eps : q.origin > later + eps);
            if (unbroken && (w.dir > 0 ? w.origin < q.origin - eps && B[(size_t)w.e].c > q.origin : w.origin > q.origin + eps && B[(size_t)w.e].c < q.origin)) return true;
            later = have ? (w.dir > 0 ? std::min(later, q.origin) : std::max(later, q.origin)) : q.origin; have = true; }
        return false;
    }
    // (2.6.0, Rassul 2026-12-17 16:44 CT "when i say cob had a stop run , i mean that the downwave prior to the buillish cob had a stop run and vice
    // versa", "basically its a sequence - stop run on the down wave, followed by a cob on the upwave"; 16:48 "a stop run is required for a cob .. make
    // the update") a Cob needs a stop run on the wave before it: a low SR (sell stops run) on the down wave before a Cob up, a high SR before a Cob
    // down - one of Price Wave's stop-run badges (BarStopRun calls: the level runs, the RTH and climax runs) on a candle after that wave's start
    // pivot, up to 2 candles after the origin, or the stop run at the Cob's origin whatever level it swept (cobRuns). Intraday charts only.
    // (16:56 "there should also be a rule that the cob should close above the stoprun high volume bar, trapping the high volume") and a candle of the
    // Cob wave (after the origin, up to its pivot) closes above that stop-run candle's HIGH (a Cob down: below its LOW) - the volume is trapped
    bool srBefore(const Wave& w, const std::string& lv) const {
        if (!srRule || htf() || perSec >= 3600) return true;
        const int n = (int)B.size(); if (w.s < 0 || w.s >= n) return false;
        // (2.6.3, Rassul 2026-12-17 18:07-18:08 CT "the idea is that there is high volume at the origin or 2 bars before it that gets trapped", "we cap it
        // to upto 2 bars prior", 20:38 "SR cap - upto 2 bars") the SR candle is the origin candle or one of the 2 before it (was: anywhere on the wave
        // before, from its start pivot); up to 2 after the origin as before
        const long long tLo = B[(size_t)std::max(0, w.s - 2)].t, tHi = B[(size_t)std::min(n - 1, w.s + 2)].t;
        std::vector<bsr::Bar> BB; const int from = std::max(0, n - 2000); BB.reserve((size_t)(n - from));
        for (int i = from; i < n; ++i) { const Bar& b = B[(size_t)i]; bsr::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; BB.push_back(x); }
        std::vector<bsr::Lv> LV;
        if (!cls.empty()) { const std::map<std::string, double>* lvm = cls.back().kind == svl::ON ? lvAt(n - 1) : nullptr;   // (2.7.0) overnight: the levels known now
            if (!lvm) { const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(cls.back().sess); if (it != L.end()) lvm = &it->second; }
            if (lvm) for (const auto& kv : *lvm) { bsr::Lv v; v.name = kv.first; v.px = kv.second; LV.push_back(v); } }
        const int side = -w.dir;
        auto trapped = [&](long long t) {   // a close of the Cob wave beyond the SR candle's far side (a low SR: over its high)
            int k = -1; for (int i = n - 1; i >= from; --i) if (B[(size_t)i].t == t) { k = i; break; }
            if (k < 0) return false;
            const double x = side < 0 ? B[(size_t)k].h : B[(size_t)k].l;
            for (int i = std::max(k, w.s) + 1; i <= w.e && i < n; ++i) if (side < 0 ? B[(size_t)i].c > x : B[(size_t)i].c < x) return true;
            return false; };
        const std::vector<spm::Mark> M = bsr::calls(BB, LV, perSec, openMin, tick);
        for (const spm::Mark& m : M) if (!m.c && m.side == side && m.t >= tLo && m.t <= tHi && trapped(m.t)) return true;
        Wave q = w; q.lv = lv; const std::pair<std::string, double> ns = nearestSwept(q); if (ns.first.empty()) return false;
        bsr::CobO c; c.t = B[(size_t)w.s].t; c.side = side; c.px = ns.second; c.name = ns.first;
        std::vector<spm::Mark> M2; for (const spm::Mark& m : M) if (!(m.t >= tLo && m.t <= tHi)) M2.push_back(m);   // an untrapped SR on this wave does not block the origin's own check
        for (const spm::Mark& m : bsr::cobRuns(BB, std::vector<bsr::CobO>(1, c), tick, M2)) if (!m.c && m.side == side && trapped(m.t)) return true;
        return false;
    }
    // ---- (2.15.0) SoT = shortening of the thrust (Rassul 2026-12-22 10:44-10:45 CT, his ES 10:27 AM low) ----------------------------------------------
    // THRUST (exactly lsSOT's bars, SotLogic.h 1.3.0): a pivot beyond BOTH of the 2 same-side ZigZag pivots before it; its size = how far past the
    // further of the two. The PRIOR thrust = the last one on the same side in the same session (17:00 CT start). (2.15.1) It must be the thrust just
    // before this one: an up thrust between two down thrusts (blue between two red bars of the pane) = nothing consecutive to compare, no SoT.
    // SoT at a low (a high = the mirror), all five:
    //   1 shorter    this thrust went less far than the prior one ("the sot decreases")
    //   2 overlap    this thrust bar's high is above the prior thrust bar's low
    //   3 momentum   Momentum 30 (3-candle average, the pane's grey line) at this thrust bar is above its lowest value around the prior thrust bar
    //                (SOT_MW candles either side - the smoothed line bottoms a candle or two after the low)
    //   4 level      this down leg traded from above a level to below it: the key lows (ONL, LonLO, AsiaLO, PDL, PFL, PWL, CWL, PhrL) and the 3-hour S1 / S2
    //   5 stops      no candle traded through that level between it being set and this leg ("it wasnt run before") - or this low is lower than
    //                every low since the level was set ("or this sweep is deeper")
    // Decided once per confirmed pivot (never changed after); the leg still forming is judged live and repaints with its extreme, as the ratios do.
    static long long sotSess(long long t) { return cobs::floorDiv(t + 7 * 3600, 86400); }   // = sot::sessionOf
    double momAt(int i) const {   // = sot::momentumAt(B, i, 30, 3); NAN = not enough candles / a broken close
        if (i < SOT_MOM + SOT_MSM - 1 || i >= (int)B.size()) return NAN;
        double s = 0; for (int k = 0; k < SOT_MSM; ++k) { const double a = B[(size_t)(i - k)].c, b = B[(size_t)(i - k - SOT_MOM)].c;
            if (!std::isfinite(a) || !std::isfinite(b) || !(a > 0) || !(b > 0)) return NAN; s += a - b; }
        return s / SOT_MSM; }
    // the levels the leg s -> e swept that still had stops ("ONL/S1"); down = a down leg into a low
    std::string sotSwept(int s, int e, bool down) const {
        const int n = (int)B.size(); if (s < 0 || e <= s || e >= n || hs.size() != B.size() || cls.size() != B.size()) return std::string();
        const double eps = tick * 0.5, x0 = down ? B[(size_t)s].h : B[(size_t)s].l, x1 = down ? B[(size_t)e].l : B[(size_t)e].h;
        auto crossed = [&](double v) { return std::isfinite(v) && v > 0 && (down ? x0 > v + eps && x1 < v - eps : x0 < v - eps && x1 > v + eps); };
        auto stops = [&](double v, long long formT) {   // 5: fresh, or deeper than every candle since the level was set
            if (cobs::stopsLeft(B, v, down ? 1 : -1, formT, s, tick)) return true;
            for (int i = s; i >= 0 && B[(size_t)i].t > formT; --i) { const Bar& b = B[(size_t)i];
                if (!(b.h > 0) || !(b.l > 0) || !std::isfinite(b.h) || !std::isfinite(b.l)) continue;
                if (down ? b.l <= x1 + eps : b.h >= x1 - eps) return false; }
            return true; };
        std::string out; auto add = [&](const char* nm) { if (!out.empty()) out += "/"; out += nm; };
        const std::map<std::string, double>* lv = lvAt(e);
        if (!lv && cls[(size_t)e].kind == svl::POST) { const std::map<long, std::map<std::string, double> >::const_iterator it = L.find(cls[(size_t)e].sess); if (it != L.end()) lv = &it->second; }   // (review) after the day session's close (12:30 PM on gold) to 5 PM: that session's levels
        if (lv) {
            static const char* const LO[] = { "ONL", "LonLO", "AsiaLO", "PDL", "PFL", "PWL", "CWL", "PHL" };
            static const char* const HI[] = { "ONH", "LonHI", "AsiaHI", "PDH", "PFH", "PWH", "CWH", "PHH" };
            for (int q = 0; q < 8; ++q) { const char* nm = down ? LO[q] : HI[q]; const std::map<std::string, double>::const_iterator v = lv->find(nm);
                if (v != lv->end() && crossed(v->second) && stops(v->second, keyForm(nm, cls[(size_t)e].sess, openMin, B, cls, e))) add(nm); } }
        const cobs::HSnap& h = hs[(size_t)e];
        if (down) { if (h.s1ok && crossed(h.s1) && stops(h.s1, h.s1t)) add("S1");
                    if (h.s2ok && std::fabs(h.s2 - h.s1) > eps && crossed(h.s2) && stops(h.s2, h.s2t)) add("S2"); }
        else { if (h.r1ok && crossed(h.r1) && stops(h.r1, h.r1t)) add("R1");
               if (h.r2ok && std::fabs(h.r2 - h.r1) > eps && crossed(h.r2) && stops(h.r2, h.r2t)) add("R2"); }
        return out; }
    void sotOf(Wave& w) const {   // w = a wave about to be added (its s / e / dir set; W = the waves before it)
        w.th = 0; w.thRef = 0; w.sot = false; w.sotLv.clear();
        const int n = (int)B.size(); if (!SOT_ON || htf() || perSec <= 0 || perSec >= 1800 || w.e < 0 || w.e >= n || w.s < 0 || w.dir == 0) return;
        const bool down = w.dir < 0; const Bar& b = B[(size_t)w.e]; const double x = down ? b.l : b.h;
        double p[2] = { 0, 0 }; int np = 0; const Wave* pr = nullptr; const Wave* last = nullptr; const long long ses = sotSess(b.t);   // last = the thrust just before, either side
        for (size_t k = W.size(); k-- > 0;) { const Wave& q = W[k]; if (q.e < 0 || q.e >= n) continue;
            if (!last && q.th > 0) last = &q;
            if (q.dir != w.dir) continue;
            if (np < 2) p[np++] = down ? B[(size_t)q.e].l : B[(size_t)q.e].h;
            if (!pr && q.th > 0) pr = &q;
            if (np == 2 && (pr || sotSess(B[(size_t)q.e].t) != ses)) break; }
        if (np < 2) return;
        const double ref = down ? std::min(p[0], p[1]) : std::max(p[0], p[1]);
        if (!(down ? x < ref : x > ref)) return;
        w.th = std::fabs(x - ref); w.thRef = ref;
        if (!pr || sotSess(B[(size_t)pr->e].t) != ses) return;   // the first thrust of its side this session: nothing to compare
        if (last != pr) return;                                                                                // (2.15.1) a thrust of the other side came between
        if (!(w.th < pr->th - tick * 0.5)) return;                                                             // 1
        const Bar& a = B[(size_t)pr->e];
        if (!(down ? b.h > a.l + tick * 0.5 : b.l < a.h - tick * 0.5)) return;                                  // 2
        const double m = momAt(w.e); if (!std::isfinite(m)) return;
        double mp = NAN; for (int i = std::max(0, pr->e - SOT_MW); i <= std::min(w.e - 1, pr->e + SOT_MW); ++i) { const double y = momAt(i);
            if (std::isfinite(y) && (!std::isfinite(mp) || (down ? y < mp : y > mp))) mp = y; }
        if (!std::isfinite(mp) || !(down ? m > mp + 1e-9 : m < mp - 1e-9)) return;                              // 3
        const std::string lv = sotSwept(w.s, w.e, down); if (lv.empty()) return;                                // 4, 5
        w.sot = true; w.sotLv = sotKey(lv, down); }
    static std::string sotKey(const std::string& lv, bool down);   // the ONE level the badge names (his order: overnight, London, Asia, day, week) - defined with cobKey
    void done(Wave w) {   // a wave was confirmed: its ratio, the Cob test, then the open pullback looks
        w.size = w.dir > 0 ? B[(size_t)w.e].h - B[(size_t)w.s].l : B[(size_t)w.s].h - B[(size_t)w.e].l;
        w.origin = w.dir > 0 ? B[(size_t)w.s].l : B[(size_t)w.s].h;
        const double a = avgPrev(w.dir, W.size(), partW(w)); w.dr = a > 0 ? w.size / a : 0;
        const int me = (int)W.size();
        for (size_t q = 0; q < looks.size();) {
            Look& k = looks[q]; const Wave& cw = W[(size_t)k.cob];
            if (cw.dir == w.dir) { ++q; continue; }
            const double px = w.dir < 0 ? B[(size_t)w.e].l : B[(size_t)w.e].h;
            const bool broke = cw.dir > 0 ? px < cw.origin : px > cw.origin;
            if (broke) { if (!w.fail) { w.fail = true; ++fails_; } looks.erase(looks.begin() + (long)q); continue; }
            if (w.pbOf < 0) w.pbOf = k.cob;
            if (LVP_ON && !w.lvp && w.dr > 0 && w.dr <= lvpDr + 1e-9) { w.lvp = true; ++lvps_; }
            if (++k.n >= PB_MAX) { looks.erase(looks.begin() + (long)q); continue; }
            ++q;
        }
        sotOf(w);   // (2.15.0) the thrust and the SoT of its pivot
        if (scan) { w.sw = sweptBy(w); w.ext = atExtreme(w); w.sl = localSweep(w); }
        const bool cobBase = w.dr >= cobDr - 1e-9 && cobShape(w) && beatsPrior(w), hh = !cobHH || makesHH(w); if (cobBase && !hh) ++noHH_;   // (2.13.0) + the higher high
        if (cobBase && hh) { std::string lv = sweptBy(w); bool viaT = false;   // (1.64.0) + beats the prior same-way wave
            if (lv.empty() && cobTest) { lv = testOf(w); viaT = !lv.empty(); }   // (2.13.4) a test of an earlier sweep: "Cob?"
            if (!lv.empty()) { if (atExtreme(w)) { if (srBefore(w, lv)) { w.lv = lv; w.cob = true; w.cobT = viaT; ++cobs_; Look k; k.cob = me; looks.push_back(k); } else ++noSr_; } else ++offExt_; } }
        W.push_back(w);
    }
    void addBar(const Bar& b) {
        if (!B.empty()) rotC.push_back((signed char)rotAt(*this, (int)B.size() - 1));   // (2.0.6) the candle before this one is final: its rotation at its close
        B.push_back(b); hs.push_back(H.add(cobBar(b), perSec));
        {   // (2.0.9) the close vs the prior candle (a dead / bad candle on either side keeps the state)
            int cs = csC.empty() ? 0 : csC.back(); const size_t n = B.size();
            if (n >= 2) { const Bar& p = B[n - 2]; const bool ok = std::isfinite(b.c) && b.c > 0 && std::isfinite(p.h) && std::isfinite(p.l) && p.h >= p.l && p.l > 0;
                if (ok) { if (b.c > p.h) cs = 1; else if (b.c < p.l) cs = -1; } }
            csC.push_back((signed char)cs); }
        { const bool dead = b.h == 0 && b.l == 0 && b.c == 0; rgr::add(rr, RAcc{ B, tick, &cpocAt }, tick, dead, rgr::trueRange(rrPrevC, b.h, b.l, b.c, dead)); }   // (1.92.0) the Range Read R of this bar
        klv::Bar kb; kb.days = (long)cobs::floorDiv(b.t, 86400); kb.endSec = (int)(b.t - (long long)kb.days * 86400); kb.h = (float)b.h; kb.l = (float)b.l; kb.c = (float)b.c; kb.o = (float)b.o; kb.v = b.v;
        K.push_back(kb);
        const svl::Cls c = svl::classify(kb.days, kb.endSec, perSec, openMin, closeMin); cls.push_back(c);
        {   // (1.64.0) the Session VWAP at this bar
            if (c.kind != svl::NONE && c.sess != vwSess) { vwSess = c.sess; accR.reset(); accO.reset(); rthLast = 0; }
            const double tp = (b.h + b.l + b.c) / 3.0; double vw = 0;
            if (c.kind == svl::RTH) { accR.add(tp, b.v); vw = accR.ok() ? accR.vw : 0; rthLast = vw; }
            else if (c.kind == svl::ON) { accO.add(tp, b.v); vw = accO.ok() ? accO.vw : 0; }
            else if (c.kind == svl::POST) vw = rthLast;
            if (htf() && c.kind != svl::NONE) {   // (1.80.0) 3-hour+: the weekly VWAP (typical price x volume) - the week = the Monday of the session date
                const long wd = (long)(((c.sess % 7) + 11) % 7), wk = c.sess - (wd + 6) % 7; if (wk != vwWeek) { vwWeek = wk; accW.reset(); }
                accW.add(tp, b.v); vw = accW.ok() ? accW.vw : 0; }
            VW.push_back(vw);
        }
        if ((c.kind == svl::RTH || (htf() && c.kind == svl::POST)) && !L.count(c.sess)) {   // (2.20.0 review) a 4-hour gold / copper candle is never inside RTH (5 - 9 AM starts before the open, 9 AM - 1 PM ends after 12:30): the first candle past the open
            std::map<std::string, double>& m = L[c.sess];
            const std::vector<klv::Level> lv = klv::compute(K, perSec, openMin, closeMin, tick);
            for (const klv::Level& x : lv) m[x.code] = x.price;
            if (htf() && L3) fix3(c.sess, m);   // (2.21.0)
            while (L.size() > 40) L.erase(L.begin());
        }
        const int j = (int)B.size() - 1;
        if (c.kind != svl::NONE) { Ext& x = X[c.sess];
            if (x.hiI < 0 || b.h > B[(size_t)x.hiI].h) x.hiI = j;
            if (x.loI < 0 || b.l < B[(size_t)x.loI].l) x.loI = j;
            while (X.size() > 40) X.erase(X.begin());
            if (c.kind == svl::RTH) { Ext& r = XR[c.sess];
                if (r.hiI < 0 || b.h > B[(size_t)r.hiI].h) r.hiI = j;
                if (r.loI < 0 || b.l < B[(size_t)r.loI].l) r.loI = j;
                while (XR.size() > 40) XR.erase(XR.begin()); } }
        if (j == 0) return;
        if (j == 1) { d = B[1].h >= B[0].h ? 1 : -1; ext = 0; start = 0; }
        if (d > 0) {
            if (B[(size_t)j].h > B[(size_t)ext].h) ext = j;
            else if (j >= REV_BARS && j != ext) { double m = B[(size_t)j - 1].l; for (int q = 2; q <= REV_BARS; ++q) m = std::min(m, B[(size_t)(j - q)].l);
                if (B[(size_t)j].l < m) { Wave w; w.s = start; w.e = ext; w.conf = j; w.dir = 1; if (ext > start) done(w); start = ext; ext = j; d = -1; } }
        } else {
            if (B[(size_t)j].l < B[(size_t)ext].l) ext = j;
            else if (j >= REV_BARS && j != ext) { double m = B[(size_t)j - 1].h; for (int q = 2; q <= REV_BARS; ++q) m = std::max(m, B[(size_t)(j - q)].h);
                if (B[(size_t)j].h > m) { Wave w; w.s = start; w.e = ext; w.conf = j; w.dir = -1; if (ext > start) done(w); start = ext; ext = j; d = 1; } }
        }
    }
    static cobs::Bar cobBar(const Bar& b) { cobs::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; return x; }
};

// (1.0.5) the wave in progress: from the last pivot to the extreme so far (the forming bar included); dr = its size so far / the same average
struct Live { bool ok = false; int s = -1, e = -1, dir = 0; double size = 0, dr = 0, ext = 0; };
inline Live liveWave(const Engine& E, const Bar* form) {
    Live L; const int n = (int)E.B.size(); if (E.d == 0 || n < 2 || E.start < 0 || E.start >= n || E.ext < 0 || E.ext >= n) return L;
    L.dir = E.d; L.s = E.start; L.e = E.ext; L.ext = E.d > 0 ? E.B[(size_t)E.ext].h : E.B[(size_t)E.ext].l;
    if (form && (E.d > 0 ? form->h > L.ext : form->l < L.ext)) { L.ext = E.d > 0 ? form->h : form->l; L.e = n; }
    if (L.e <= L.s) return L;
    L.size = E.d > 0 ? L.ext - E.B[(size_t)L.s].l : E.B[(size_t)L.s].h - L.ext;
    const double a = E.avgPrev(E.d, E.W.size(), zzd::wavePart(E.partOf(L.s), L.e < n ? E.partOf(L.e) : E.partAt(form->t))); L.dr = a > 0 && L.size > 0 ? L.size / a : 0; L.ok = L.size > 0;
    return L;
}

// WAS until 2.15.3 (the rules now: rlyOf, below):
// (1.4.0, Rassul 2026-12-02 07:33 CT "create a Rly signal based on HHRly signal", 07:35 "go show mockup") his RTL HHRly made native,
// on the same 3-bar ZigZag. A finished UP wave w (pivot high at w.e, confirmed at w.conf) is a Rly when ALL of:
//   1. the 60-minute direction is up at the confirming bar (hourDir, = his CI_HTFRotation = 1)
//   2. the pivot bar's LOW is above the previous up-pivot bar's HIGH (1.41.0, back from 1.37.0's close above that high)
//   3. the pivot high is the highest high of the 20 bars ending at the confirming bar (MAX(HI,20))
//   4. the wave (pivot high - the down-pivot low it started from) >= RLY_TR_X (3) x the 10-bar average true range at the confirming bar
//   5. the wave > the average of the previous 20 waves of both sides (his ZZO distance / avgdistance > 1)
//   6. more than RLY_PAST_X (0.33) of the wave is above the previous up-pivot HIGH: (pivot high - that high) > 0.33 x the wave (1.42.0)
// Mirror for a DOWN wave (60-min direction down, pivot candle's HIGH below the previous down-pivot LOW, lowest low of 20, same size tests).
static const bool RLY_ON = true;   // false = no Rly marks
static const bool RLY_TEST = true;   // (1.7.0) the Rly test lines and the B breakout candle
static const double RLY_TR_X = 3.0, RLY_PAST_X = 0.33; static const int RLY_TR_N = 10, RLY_HI_N = 20;   // (2.17.0) both charts' again
inline bool vwapClose(const Engine& T, const Wave& w, int last = 0x7FFFFFFF);   // (1.64.0) defined with rlyBroke
// (2.17.7, Rassul 2026-12-24 09:46 CT "align it with the daily and 3h.. lets do that so the rly occurs when the daily and 3 hr are aligned so both have the up chips")
// the daily and the 4-HOUR chip ((2.17.9, 10:27 CT "update rly to be consistent with 4h instead"); 2.17.7 - 2.17.8: the 3-hour) on candle i (+1 green up, -1 red down, 0 "-" / unknown), as they stood then: the chart's own record (Engine::dhT / h4T), else worked out here (defined with hrTimeline)
inline void dhAt(const Engine& E, int i, int& d, int& h);
inline int ltfAt(const Engine& E, int i);   // (2.42.0) the Trend row's third chip (2.43.0: hourly) on candle i
// (2.17.8, Rassul 2026-12-24 10:18 CT "we are going to align the signals withe the dly rotation , so the dly rotation up will be a requirement for a bullish stop run ... and Cob and CBO
// and Rly etc. ... the starting point will be the dly rotaion chip , after that there will be two types of signals , trend reversal in the direction of the daily rotation which are cbo and
// cob or trend continuation in the direction fo the daily rotation which will be a bullish Rly") THE DAILY COMES FIRST on the 3-minute chart: a signal of side dir on candle i needs the
// daily chip its way at that candle ("-" / unknown = none). SR (the host), Cob (cobHtfFilter); not the BO / BD (2.19.1), not the CBO / CBD (2.22.0); the Rly needs the 4-hour chip too (rlyOf).
// Sep - Dec 23, 7 markets, day sessions, 4 average candles for against 4 against, from the candle each one is known: daily with / against: SR 68% (184) / 55% (213), CBO 55% (184) / 43%
// (230), Cob 59% (75) / 43% (86), BO 52% (1,040) / 48% (893)
static const bool SIG_DAILY = true;
inline bool dailyOk(const Engine& E, int i, int dir) { if (!SIG_DAILY || !E.dayGate) return true; int d = 0, h = 0; dhAt(E, i, d, h); return d != 0 && d == dir; }
// (2.13.5, Rassul 2026-12-19 21:21 CT "you can round it to 1.8 right ?") the ratio as the chart shows it (one decimal): 0.95 and up = 1.0
inline bool rlyDr(double dr) { return std::isfinite(dr) && std::floor(dr * 10.0 + 0.5 + 1e-9) / 10.0 >= RLY_DR - 1e-9; }
// (2.17.0, Rassul 2026-12-23 14:57 CT "tell me the additional conditions we had before for rly because we might need some", 15:01 "Let's just use these rules") THE 3-MINUTE Rly, mirror for a down wave:
//   1. (2.42.0, 2.43.0) the daily, the 4-hour AND the hourly chip are up when the wave is confirmed (dhAt, ltfAt; 2.17.9: the first two; 2.17.7: the 3-hour; 2.17.0 - 2.17.6: the 60-minute rotation, 1-bar)     2. the whole top candle is above the last swing high (its low over that high)
//   3. the highest high of the 20 candles up to there                        4. the wave is at least 3x the 10-candle average true range
//   5. its printed ratio is 1.0x or bigger (2.16.0; was: over the average of the 20 waves before it)     6. more than a third of the wave is above that swing high
//   7. a candle of it closes above the Session VWAP (vwapClose, the caller)
// RLY_FULL = false: 2.16.0's short list (over the last swing high, 5 and 7). Measured (7 markets, Sep - Dec 23, RTH): 2.6 a day against 6.0; after a 38% pullback a new high came before the start
// broke 59% (n 1,090) against 52% (n 2,700) - from where price stood then 59% and 52% were to be expected: cleaner waves, no edge of their own
static const bool RLY_FULL = true;
// (2.77.0, Rassul 2027-01-01 15:52 CT "you cannot have a dn rly when the hourly background candle is green") THE HOUR BEHIND THE RLY: the hourly candle (by the candles' END time, as the background draws it) that
// holds the wave's extreme candle e, as it stands now - its close = the newest candle of that hour in E, closed hours their last one. Green = its close at or over its open (the background's own rule). Charts under an hour
#ifndef SWC_RLY_BG
#define SWC_RLY_BG 1
#endif
static const bool RLY_BG = SWC_RLY_BG != 0;
inline bool rlyBg(const Engine& E, int e, int dir) {
    if (!RLY_BG || E.htf() || E.perSec >= 3600) return true; const int n = (int)E.B.size(); if (e < 0 || e >= n) return false; const auto hr = [&](int i) { return (E.B[(size_t)i].t - 1) / 3600; };
    const long long h = hr(e); int a = e, z = e; while (a > 0 && hr(a - 1) == h) --a; while (z + 1 < n && hr(z + 1) == h) ++z;
    return (E.B[(size_t)z].c >= E.B[(size_t)a].o) == (dir > 0); }
// (2.79.0) the same hour as it stood at the close of candle i (never a later candle): for a signal that is decided there
inline bool rlyBgAt(const Engine& E, int e, int dir, int i) {
    if (E.htf() || E.perSec >= 3600) return true; const int n = (int)E.B.size(); if (e < 0 || e > i || i >= n) return false; const auto hr = [&](int x) { return (E.B[(size_t)x].t - 1) / 3600; };
    const long long h = hr(e); int a = e, z = e; while (a > 0 && hr(a - 1) == h) --a; while (z + 1 <= i && hr(z + 1) == h) ++z; return (E.B[(size_t)z].c >= E.B[(size_t)a].o) == (dir > 0); }
inline bool rlyOf(const Engine& E, size_t k, bool bg = true) {   // (2.79.0) bg false: without the hour behind it
    if (k < 2 || k >= E.W.size()) { return false; }
    const Wave& w = E.W[k]; const Wave& q = E.W[k - 2];
    const int n = (int)E.B.size(), c = w.conf; if (q.dir != w.dir || c < RLY_HI_N || c >= n || w.e < 1 || q.e < 0) return false;
    const Bar& P = E.B[(size_t)w.e]; const Bar& Q = E.B[(size_t)q.e];
    if (E.htf()) {   // (1.80.0, Rassul 12:17-12:20 CT "drop rule 2", "close above prior rly high", "only apply the following rules: close above vwap, prior rly high,
        // 20 bar high, greater than 2 atr", "use 3 atr") THE 3-HOUR Rly: a candle of the wave closes beyond the previous same-way wave's pivot, the 20-candle
        // high / low, more than 3x the 10-candle ATR; + the weekly VWAP close (vwapClose, the caller). No direction, pivot or 20-wave-average rule.
        bool cl = false; for (int i = std::max(w.s + 1, 0); i <= w.e && i < n; ++i) if (w.dir > 0 ? E.B[(size_t)i].c > Q.h : E.B[(size_t)i].c < Q.l) { cl = true; break; }
        if (!cl) return false;
        for (int i = c - RLY_HI_N + 1; i <= c; ++i) if (w.dir > 0 ? E.B[(size_t)i].h > P.h : E.B[(size_t)i].l < P.l) return false;
        double tr = 0; for (int i = c - RLY_TR_N + 1; i <= c; ++i) { const Bar& b = E.B[(size_t)i]; const double pc = E.B[(size_t)i - 1].c; tr += std::max(b.h, pc) - std::min(b.l, pc); } tr /= RLY_TR_N;
        const double size = w.dir > 0 ? P.h - E.B[(size_t)w.s].l : E.B[(size_t)w.s].h - P.l;
        return tr > 0 && size > RLY_TR_X * tr; }
    if (!(w.dir > 0 ? P.h > Q.h : P.l < Q.l) || !rlyDr(w.dr)) return false;   // (2.16.0) over the last swing, 5
    if (!RLY_FULL) return true;
    if (w.dir > 0 ? !(P.l > Q.h) : !(P.h < Q.l)) return false;                                                                                          // 2
    for (int i = c - RLY_HI_N + 1; i <= c; ++i) if (w.dir > 0 ? E.B[(size_t)i].h > P.h : E.B[(size_t)i].l < P.l) return false;                             // 3
    double tr = 0; for (int i = c - RLY_TR_N + 1; i <= c; ++i) { const Bar& b = E.B[(size_t)i]; const double pc = E.B[(size_t)i - 1].c; tr += std::max(b.h, pc) - std::min(b.l, pc); } tr /= RLY_TR_N;
    const double size = w.dir > 0 ? P.h - E.B[(size_t)w.s].l : E.B[(size_t)w.s].h - P.l; if (!(tr > 0) || size < RLY_TR_X * tr) return false;               // 4
    if (!((w.dir > 0 ? P.h - Q.h : Q.l - P.l) > RLY_PAST_X * size)) return false;                                                                       // 6
    if (bg && !rlyBg(E, w.e, w.dir)) return false;   // (2.77.0) the hourly candle behind it
    int dD = 0, dH = 0; dhAt(E, c, dD, dH); return dD == w.dir && dH == w.dir && ltfAt(E, c) == w.dir;   // (2.42.0) + the third chip, (2.43.0) the hourly                                                                          // 1
}

// (2.70.0, Rassul 2026-12-31 14:27 CT with ES 1:00 - 1:09 PM, up 15 points, ratio 1.1, no Rly: its daily, 4-hour and hourly chips were down) THE EASIER Rly of the 3-minute chart, mirror for a down wave:
//   1. "The hourly rotation is up": a) the hour of the Rly's high has traded above the high of the hour before it, b) that hour is green at the close of the candle of the high (its close over the hour's open)
//   2. "The wave is more than 2.5 ATR" (waveAtrX, the 10-candle range), a) its printed ratio is 1.0x or more, b) at least 3 green candles in a row in the wave, or (more than 3 ATR and a printed ratio above 1.2)
//   3. "The High is above the last swing high"     5. "It makes the highest high of 20 candles"
// The hour by the candles' END time, as IRT's hourly chart; the hour before = the one before it that has candles (over the break and the weekend: the last one).
static const bool RLYE_ON = true; static const double RLYE_TR_X = 2.5, RLYE_TR_X2 = 3.0, RLYE_DR2 = 1.2; static const int RLYE_ROW = 3;
inline double waveAtrX(const Engine& D, size_t k);   // defined with blockWaves
inline double shownDr(double dr) { return std::isfinite(dr) ? std::floor(dr * 10.0 + 0.5 + 1e-9) / 10.0 : 0; }   // the ratio as the chart prints it
inline bool rlyHour(const Engine& E, int e, int dir) {   // 1.
    if (e < 1 || e >= (int)E.B.size()) return false; const auto hr = [&](int i) { return (E.B[(size_t)i].t - 1) / 3600; };
    const long long h = hr(e); int i = e; double ext = dir > 0 ? -1e300 : 1e300; for (; i >= 0 && hr(i) == h; --i) ext = dir > 0 ? std::max(ext, E.B[(size_t)i].h) : std::min(ext, E.B[(size_t)i].l);
    if (i < 0) return false; const double op = E.B[(size_t)i + 1].o; const long long h0 = hr(i); double was = dir > 0 ? -1e300 : 1e300; for (; i >= 0 && hr(i) == h0; --i) was = dir > 0 ? std::max(was, E.B[(size_t)i].h) : std::min(was, E.B[(size_t)i].l);
    const double c = E.B[(size_t)e].c; return dir > 0 ? ext > was && c > op : ext < was && c < op; }
inline bool rlyEasyOf(const Engine& E, size_t k, bool bg = true) {
    if (E.htf() || k < 2 || k >= E.W.size()) return false; const Wave& w = E.W[k]; const Wave& q = E.W[k - 2]; const int n = (int)E.B.size(), c = w.conf;
    if (w.dir == 0 || q.dir != w.dir || c < RLY_HI_N || c >= n || w.s < 0 || w.e <= w.s || w.e >= n || w.e > c || q.e < 0 || q.e >= n) return false;
    const Bar& P = E.B[(size_t)w.e]; const Bar& Q = E.B[(size_t)q.e]; const double dr = shownDr(w.dr);
    if (!(w.dir > 0 ? P.h > Q.h : P.l < Q.l) || !(dr >= 1.0 - 1e-9)) return false;                                                            // 3, 2a
    for (int i = c - RLY_HI_N + 1; i <= c; ++i) if (w.dir > 0 ? E.B[(size_t)i].h > P.h : E.B[(size_t)i].l < P.l) return false;             // 5
    const double x = waveAtrX(E, k); if (!(x > RLYE_TR_X)) return false;                                                                      // 2
    if (!(x > RLYE_TR_X2 && dr > RLYE_DR2 + 1e-9)) { int row = 0, most = 0; for (int i = w.s; i <= w.e; ++i) { const Bar& b = E.B[(size_t)i]; row = (w.dir > 0 ? b.c > b.o : b.c < b.o) ? row + 1 : 0; most = std::max(most, row); } if (most < RLYE_ROW) return false; }   // 2b
    return rlyHour(E, w.e, w.dir) && (!bg || rlyBg(E, w.e, w.dir)); }                                                                                                          // 1

// (2.12.0, Rassul 2026-12-18 17:08 CT "the zig zags should have price not the ratio", 17:09 "3-hour only" [the 3-hour and the daily]) the
// pivot's PRICE in the market's own decimals (the tick's: GC 0.1 -> 1, ES 0.25 -> 2, 6E 0.00005 -> 5)
inline std::string pivotPx(double p, double tick) {
    int dec = 0; if (tick > 0 && std::isfinite(tick)) { double t = tick; while (dec < 6 && std::fabs(t - std::round(t)) > 1e-3 * std::fabs(t)) { t *= 10; ++dec; } }   // (2.12.1) relative 1e-3 of the scaled tick: IRT's tick is a float (0.1 arrives as 0.100000001) - 1e-9 ran GC to 6 decimals
    char b[32]; std::snprintf(b, sizeof b, "%.*f", dec, p); return b; }
inline std::string ratioText(double dr, bool sign, int dir) { char b[24]; std::snprintf(b, sizeof b, "%s%.1f", sign && dir < 0 ? "-" : "", dr); return b; }
// (1.5.0, Rassul 2026-12-02 07:43 CT "now lets implement the pb . its like the lvp but for rly . the distance ratio must be less than or
// equal to .6 and the distance and volume must be less than .68 of the Rly") one of the first PB_MAX (3) pullback waves after a Rly (as the
// Lvp after a Cob; the look ends when a pullback trades past the Rly's origin) whose ratio <= PBR_DR (0.7, was 0.6) AND whose size AND volume are
// both < PBR_X (0.68) of the Rly's AND whose extreme retraces at least PBR_RET (0.38) of the Rly, measured from the Rly's extreme (07:48 CT: the 5:03 PM 0.6 bounce on GC Dec 1). Volume of a wave = the bars after its start pivot through its end pivot.
static const double PBR_DR = 0.6, PBR_X = 0.70, PBR_RET = 0.38;   // (1.17.0, Rassul 2026-12-02 14:32 CT "instead of .7 ... .6 instead so i should see a distance ratio of .6 on the wave and that would show a pb") the printed ratio 0.6 or less (was 0.7)
static const bool PB_VOL = false;   // (1.16.0, Rassul 2026-12-02 14:25 CT "so maybe it should only use distance right ? this would cover the case of effort") a Pb is judged on distance only - its volume against the Rly / Cob is not a condition (true brings the 0.70 volume test back)   // (08:15 CT "ok. use 70": size and volume < 0.70 of the Rly, was 0.68)   // (07:47 CT "update to .7 as the trhreshold instead of .6 and require at least a .38 retracement")
inline double waveVol(const Engine& E, const Wave& w) { double v = 0; for (int i = w.s + 1; i <= w.e && i < (int)E.B.size(); ++i) v += E.B[(size_t)i].v; return v; }
static const double PB_SZ_X = 0.70;
inline bool smallPull(const Engine& T, const Wave& p, const Wave& r) { const double rv = waveVol(T, r);
    return p.size <= PB_SZ_X * r.size + 1e-9 && (T.htf() || rv <= 0 || waveVol(T, p) < rv); }   // (1.80.0) 3-hour: no "less volume" rule (the Rly and its pullback trade in different sessions)   // (1.43.0) distance <= 0.70 (was < 0.70)
// (1.43.0) the retracement of Rly / Cob r by pullback p, from r's extreme to p's extreme, as a share of r
inline double pullRet(const Engine& T, const Wave& p, const Wave& r) { if (!(r.size > 0) || p.e < 0 || r.e < 0) return 0.0;
    const double rx = r.dir > 0 ? T.B[(size_t)r.e].h : T.B[(size_t)r.e].l, px = p.dir < 0 ? T.B[(size_t)p.e].l : T.B[(size_t)p.e].h;
    return (r.dir > 0 ? rx - px : px - rx) / r.size; }
// (1.43.0, Rassul 06:23 CT) EVERY pullback (Pb, Tst, Tbo): retrace >= 0.38, distance <= 0.70, less volume than the Rly / Cob
inline bool pullOk(const Engine& T, const Wave& p, const Wave& r) { return pullRet(T, p, r) >= PBR_RET - 1e-9 && smallPull(T, p, r); }
inline int breakBarOf(const Engine& T, size_t k);   // (1.59.0) the B candle of Rly / Cob k (breakPick), -1 = none - defined after breakPick
// (1.59.0) the break rule: a pullback of Rly / Cob k reaches its break candle - bullish: the pullback pivot's low at or below the break candle's
// high (bear: its high at or above the break candle's low); a Rly / Cob with no break candle passes. brk = the break candle (-1 = none)
inline bool inBreak(const Engine& T, const Wave& p, const Wave& r, int brk) {
    const int n = (int)T.B.size(); if (brk < 0 || brk >= n) return true; if (p.e < 0 || p.e >= n) return false;
    return r.dir > 0 ? T.B[(size_t)p.e].l <= T.B[(size_t)brk].h + 1e-12 : T.B[(size_t)p.e].h >= T.B[(size_t)brk].l - 1e-12; }
static const bool PB_ON = false;   // (1.66.0, Rassul 2026-12-07 16:34 CT "get rid of Pb", 16:35 "the rev should appear after any type of test") no Pb badge; the Rev follows a Tst / Tbo / Toi
inline void markPb(Engine& T) {
    for (Wave& w0 : T.W) w0.pb = false;
    if (!PB_ON) return;
    for (size_t k = 0; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!r.rly && !r.cob) continue;   // (1.7.0, 08:30 CT "apply pb for cob also but show lvp first") a Cob's pullbacks too
        int n = 0; const int brk = breakBarOf(T, k);   // (1.59.0)
        // the retracement of the Rly: from the Rly's extreme to the pullback's extreme (a Fibonacci retracement), not the pullback's own leg
        for (size_t j = k + 1; j < T.W.size() && n < PULL_MAX; ++j) { Wave& p = T.W[j]; if (T.W[j].rly && T.W[j].dir != r.dir) break;   // (1.24.0, Rassul 23:28 CT "once you see a Rly that is bullish, dont look for bearish pb and rev ... and vice versa") an opposite Rly ends this one's Pb look
            if (p.dir == r.dir) continue;
            ++n;
            const double px = p.dir < 0 ? T.B[(size_t)p.e].l : T.B[(size_t)p.e].h;
            if (r.dir > 0 ? px < r.origin : px > r.origin) break;
            if (p.dr > 0 && std::atof(ratioText(p.dr, false, 1).c_str()) <= PBR_DR + 1e-9 &&   // the ratio as the ZigZag prints it (-0.6 counts)
                pullOk(T, p, r) && inBreak(T, p, r, brk)) { p.pb = true; if (p.ret < 0) p.ret = pullRet(T, p, r); } } }   // (1.43.0) the one pullback rule (was: size < 0.70, retrace 0.38, no volume test)   // (1.16.0) distance only
}

static const int PIV_BACK = 3;   // (1.26.0) a B / broken pivot counts only for the last PIV_BACK (3) same-side pivots before the Rly (moved up in 1.33.0)
// (1.33.0, Rassul 2026-12-04 10:06-10:47 CT "the break bar should be increasing in range over the prior bar and breaking the pivot", "it doesnt
// need to close through the pivot, its low is below the pivot and its high is above the pivot and its range is higher than the bar before it",
// mockup break-bar.html B "the highest swing high the Rly broke", "lets add one more rule, it should be the highest bar in the rally upto that
// point") a break candle for level L: its low at / below L and its high above it (bear: high at / above, low below), a bigger range than the
// candle before, and the highest high of the rally so far (bear: the lowest low) - from the rally's start candle `from` to the candle before it
inline bool isBreakBar(const Engine& T, int i, double L, bool up, int from) {
    if (i < 1 || i >= (int)T.B.size()) return false;
    const Bar& b = T.B[(size_t)i]; const Bar& pb = T.B[(size_t)i - 1];
    if (up ? !(b.c > b.o) : !(b.c < b.o)) return false;   // (1.34.0, Rassul 11:08 CT "the bullish break needs to be a green bar and vice versa")
    if (!(up ? (b.l <= L && b.h > L) : (b.h >= L && b.l < L)) || !(b.h - b.l > pb.h - pb.l)) return false;
    for (int j = std::max(from, 0); j < i; ++j) if (up ? T.B[(size_t)j].h >= b.h : T.B[(size_t)j].l <= b.l) return false;
    return true; }
// the pivots a Rly / Cob wave k can break: the same-side pivots 1, 2, 3 back (PIV_BACK) still standing past its origin, each beyond the one
// before (higher highs / lower lows), short of the wave's extreme; nearest first
inline std::vector<std::pair<double, int> > brokenLevels(const Engine& T, size_t k) {
    std::vector<std::pair<double, int> > lv; const int n = (int)T.B.size(); if (k >= T.W.size()) return lv;
    const Wave& r = T.W[k]; if (r.e < 0 || r.e >= n) return lv; const bool up = r.dir > 0;
    const double ext = up ? T.B[(size_t)r.e].h : T.B[(size_t)r.e].l, org = r.origin; double run = up ? -1e300 : 1e300;
    for (long qq = (long)k - 2, cnt = 0; qq >= 0 && cnt < PIV_BACK; qq -= 2, ++cnt) { const Wave& p = T.W[(size_t)qq];
        if (p.e < 0 || p.e >= n || p.dir != r.dir) continue;
        const double L2 = up ? T.B[(size_t)p.e].h : T.B[(size_t)p.e].l;
        if (up ? L2 >= ext : L2 <= ext) break;
        if (up ? (L2 > run && L2 > org) : (L2 < run && L2 < org)) { lv.push_back(std::make_pair(L2, p.e)); run = L2; } }
    return lv; }
// THE BREAK of wave k: the nearest broken swing high (bear: low) that has a break candle (isBreakBar), then the next one up; bar -1 = none
struct BreakPick { int bar = -1; double lvl = 0; int piv = -1; };
inline BreakPick breakPick(const Engine& T, size_t k) {
    BreakPick o; const int n = (int)T.B.size(); if (k >= T.W.size()) return o; const Wave& r = T.W[k]; if (r.s < 0 || r.e < 0 || r.e >= n) return o;
    if (r.bko && !r.rly && !r.cob) { if (r.bkoBar > r.s && r.bkoBar <= r.e) { o.bar = r.bkoBar; o.lvl = r.bkoLvl; } return o; }   // (2.0.3) a BO / BD wave: its BO / BD candle and swing
    const std::vector<std::pair<double, int> > lv = brokenLevels(T, k);
    for (size_t m = 0; m < lv.size(); ++m) for (int i = std::max(r.s + 1, 1); i <= r.e && i < n; ++i)   // nearest pivot first (11:03 6E: its B + Tst stay); a pivot with no break candle passes to the next one up (GC: 3753.0 -> 3760.0)
        if (isBreakBar(T, i, lv[m].first, r.dir > 0, r.s)) { o.bar = i; o.lvl = lv[m].first; o.piv = lv[m].second; return o; }
    return o; }
inline int breakBarOf(const Engine& T, size_t k) { return breakPick(T, k).bar; }
// (1.27.0) the break of a Rly / Cob wave k - the level of the break line and its break candle (-1 = it broke nothing). (1.33.0) breakPick; a
// wave with no break candle keeps the 1.27.0 line (the pivot 2 waves back, from the first candle that traded through it) so its Tst can still run
inline int breakOf(const Engine& T, size_t k, double& lvl) {
    const int n = (int)T.B.size(); lvl = 0; if (k < 2 || k >= T.W.size()) return -1;
    const BreakPick bp = breakPick(T, k); if (bp.bar >= 0) { lvl = bp.lvl; return bp.bar; }
    const Wave& r = T.W[k]; const Wave& q = T.W[k - 2];
    if (q.dir != r.dir || q.e < 0 || q.e >= n || r.s < 0 || r.e < 0 || r.e >= n) return -1;
    const bool up = r.dir > 0; lvl = up ? T.B[(size_t)q.e].h : T.B[(size_t)q.e].l;
    for (int i = std::max(r.s + 1, 0); i <= r.e && i < n; ++i) if (up ? T.B[(size_t)i].h > lvl : T.B[(size_t)i].l < lvl) return i;
    return -1;
}
// (1.27.0, Rassul 2026-12-03 18:03 CT "implement Tst . when there is no pb and the distance ratio is less than 1.5 and pivot tags the break line
// but doesnt go above the break bar", 18:05 "yes there should be a Rev", "yes for cob waves as well") THE TST: after a Rly / Cob wave that broke a
// pivot, the first of its first PB_MAX pullbacks whose pivot TAGS the break line (bullish: its low at or below the line; bearish: its high at or
// above) - when that pivot is not a Pb / Lvp, its printed ratio is under TST_DR and it does not trade past the break candle (bullish: its low not
// below the break candle's low; bearish: its high not above the break candle's high), it is a Tst. One per break; the look ends at the first
// tag (a later touch is not the test), at an opposite Rly, or when a pullback trades past the wave's origin.
static const double TST_DR = 1.5, TST_ATR = 0.20; static const int TST_MAX = 3;   // (1.28.0) a pivot within 0.20 ATR(14) of the line tags it; up to 3 Tsts per break
// (1.28.0) ATR(14) at candle i: the average true range of the 14 candles before it (0 = not enough candles)
inline double atrAt(const Engine& T, int i) { const int n = (int)T.B.size(); if (i < 15 || i > n) return 0; double s = 0;
    for (int j = i - 14; j < i; ++j) { const Bar& b = T.B[(size_t)j]; const double pc = T.B[(size_t)j - 1].c; s += std::max(b.h - b.l, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); }
    return s / 14.0; }
// (1.35.0, Rassul 2026-12-04 11:57-11:58 CT "when looking for a tst the wave cannot be bigger or have more volume than the rly, same with the pb etc.",
// "in terms of distance it cannot be bigger than 70 percent") a Tst / bkt pullback: under PB_SZ_X (0.70) of the Rly's distance and less volume than the Rly
// (a Pb already has both under 0.70)
inline void markTst(Engine& T) {
    const int n = (int)T.B.size();
    for (Wave& w : T.W) w.tst = false;
    for (size_t k = 2; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;
        double lvl = 0; const int bk = breakOf(T, k, lvl); if (bk < 0) continue;
        const bool up = r.dir > 0; int cnt = 0, nTst = 0; const int brk = breakBarOf(T, k);   // (1.59.0)
        for (size_t j = k + 1; j < T.W.size() && cnt < PULL_MAX && nTst < TST_MAX; ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;   // (1.87.0 review) an opposite Cob ends it too, as in every other test (was: an opposite Rly only)
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }   // (1.35.0) a newer same-side Rly / Cob owns the pullbacks after it
            ++cnt; if (p.e < 0 || p.e >= n) break;
            const Bar& pv = T.B[(size_t)p.e];
            if (up ? pv.l < r.origin : pv.h > r.origin) break;
            const double tol = TST_ATR * atrAt(T, p.e);   // (1.28.0) within 0.20 ATR of the line = a tag
            if (!(up ? pv.l <= lvl + tol : pv.h >= lvl - tol)) continue;   // has not come back to the line yet
            bool closedPast = false;   // (1.30.0) "price cannot close passed the break bar": any close of the pullback beyond the break candle
            for (int c = std::max(p.s, 0); c <= p.e && c < n; ++c) if (up ? T.B[(size_t)c].c < T.B[(size_t)bk].l : T.B[(size_t)c].c > T.B[(size_t)bk].h) { closedPast = true; break; }
            if (closedPast) break;   // the break failed: no Tst here or later
            if (!p.pb && !p.lvp && p.dr > 0 && std::atof(ratioText(p.dr, false, 1).c_str()) < TST_DR - 1e-9 && pullOk(T, p, r) && inBreak(T, p, r, brk)) { p.tst = true; ++nTst; if (p.ret < 0) p.ret = pullRet(T, p, r); } } }   // (1.35.0) + under 70% of the Rly, less volume   // (1.28.0) up to 3 per break (was: the look ended at the first tag)
}

// (1.87.0: revCandle = the blue dot; markRev uses it after every Tst / Tbo / Tor / Tpoc - see markRev. The 1.13.0 text below is history; the close
// over the prior candle's high was dropped in 1.34.0.) (1.13.0, Rassul 2026-12-02 13:45-14:03 CT "the rev should fit the conditions of the blue bar", "here should be a rev") THE REV: after a Pb or
// an Lvp pullback, the first candle from its pivot candle on (the pivot candle itself counts, REV_LOOK candles at most) that is a blue-dot candle
// turning back the Rly / Cob way. Bullish (after a down pullback; bearish = mirror): GREEN, closes above the prior candle's HIGH, its LOW below the
// HIGH of the pullback's pivot candle, and Thrust >= 1.2 or PIC >= 1.2 (ThrustDot.h: range / the average true range of the 14 candles before,
// |close - prior close| / the average |close change| of those 14). None once a candle trades beyond the pivot (the pullback went on). Live: repaints
// with the Pb / Lvp.
static const int REV_LOOK = 12, REV_N = 14; static const double REV_X = 1.2;
// (1.22.0) the pivots a Rly / Cob wave broke (same rule as its B badges): earlier same-side pivots still standing past its origin, each beyond
// the one before it, nearest first, at most n, short of the wave's extreme - shared with the Limit Profile's ENT slot 2 (LRA_PBA_)
// (1.26.0, Rassul 2026-12-02 23:53 CT "this breakout doesnt break a pivot 1 2 or three so it shouldnt be a breakout. the one before it is the breakout")
// a B / broken pivot counts only for the last PIV_BACK (3) same-side pivots before the Rly - was 12
static const bool F_ON = false;   // (1.43.0, Rassul 2026-12-05 06:24 CT "also remove the white F") no F follow-through letter
static const int B_MAX = 1;   // (1.26.0, Rassul 23:56 CT "I think cap it at 1 bo") one B badge per Rly (was up to 3)
// (2.16.2, Rassul 2026-12-23 14:42 CT "I agree that ps and cr need at least 1 and your recommendation .go") the bigger moves before wave k, newest first: older Rly / Cob / BO waves of
// its side whose start lies beyond the last one's and was never closed beyond since. A move runs from that start to the farthest price since; cx = the counter move's far price since
// that extreme (0 = none yet). For lsOptionsProfile (LRA_PBM_): when no strike of the newest move reaches 1.0x it looks in the bigger one before it, then in the one before that
struct BigMove { double org = 0, ext = 0, cx = 0; };
static const size_t BIG_MOVES = 2;
inline std::vector<BigMove> biggerMoves(const Engine& E, size_t k, size_t nMax = BIG_MOVES) {
    std::vector<BigMove> o; const int nb = (int)E.B.size(); if (k >= E.W.size() || nb < 2) return o;
    auto orgOf = [&](const Wave& w) { return w.origin != 0 ? w.origin : (w.s >= 0 && w.s < nb ? (w.dir > 0 ? E.B[(size_t)w.s].l : E.B[(size_t)w.s].h) : 0.0); };
    const int d = E.W[k].dir; double far = orgOf(E.W[k]); if (!d || far == 0) return o;
    double hi = -1e300, lo = 1e300, worst = d > 0 ? 1e300 : -1e300; int at = -1, done = nb, seen = nb;   // the candles [done, nb): their extreme (hi for an up wave) and its candle; [seen, nb): the worst close
    for (size_t j = k; j-- > 0 && o.size() < nMax;) { const Wave& w = E.W[j]; if (w.e < 0 || w.e >= nb || w.s < 0) continue;
        while (done > w.e) { --done; const Bar& b = E.B[(size_t)done]; if (d > 0 ? b.h >= hi : b.l <= lo) { if (d > 0) hi = b.h; else lo = b.l; at = done; } }
        while (seen > w.e + 1) { --seen; const double c = E.B[(size_t)seen].c; worst = d > 0 ? std::min(worst, c) : std::max(worst, c); }
        const double g = orgOf(w); if (w.dir != d || !(w.rly || w.cob || w.bko) || g == 0 || d * (far - g) <= 0 || d * (worst - g) < 0) continue;
        BigMove m; m.org = g; m.ext = d > 0 ? hi : lo; if (d * (m.ext - g) <= 0) continue;
        for (int i = at + 1; i < nb; ++i) { const double x = d > 0 ? E.B[(size_t)i].l : E.B[(size_t)i].h; if (m.cx == 0 || (d > 0 ? x < m.cx : x > m.cx)) m.cx = x; }
        o.push_back(m); far = g; }
    return o; }
inline std::vector<double> brokenPivots(const Engine& E, size_t k, size_t nMax = 3) {
    std::vector<double> lv;
    if (k >= E.W.size()) return lv;
    const Wave& r = E.W[k]; const int n = (int)E.B.size();
    if (r.e < 0 || r.e >= n || r.dir == 0) return lv;
    const bool up = r.dir > 0;
    const double ext = up ? E.B[(size_t)r.e].h : E.B[(size_t)r.e].l; double run = up ? -1e300 : 1e300;
    for (long q = (long)k - 2, cnt = 0; q >= 0 && cnt < PIV_BACK && lv.size() < nMax; q -= 2, ++cnt) { const Wave& p = E.W[(size_t)q];
        if (p.e < 0 || p.e >= n || p.dir != r.dir) continue;
        const double L2 = up ? E.B[(size_t)p.e].h : E.B[(size_t)p.e].l;
        if (up ? L2 >= ext : L2 <= ext) break;
        if (up ? (L2 > run && L2 > r.origin) : (L2 < run && L2 < r.origin)) { lv.push_back(L2); run = L2; } }
    return lv;
}
inline double thrustOf(const Engine& T, int k) {   // (1.20.0) Thrust = the candle's range / the average true range of the REV_N candles before (0 = not enough candles)
    if (k < REV_N + 1 || k >= (int)T.B.size()) return 0;
    double tr = 0;
    for (int j = k - REV_N; j < k; ++j) { const double pc = T.B[(size_t)j - 1].c; tr += std::max(T.B[(size_t)j].h - T.B[(size_t)j].l, std::max(std::fabs(T.B[(size_t)j].h - pc), std::fabs(T.B[(size_t)j].l - pc))); }
    tr /= REV_N; return tr > 0 ? (T.B[(size_t)k].h - T.B[(size_t)k].l) / tr : 0;
}
// (1.64.0, Rassul 2026-12-07 11:43 CT "add the vol th also on the third line of the B badge") VolTH = the candle's volume / the average
// volume of the 14 candles before it (= lsVolRead's VolTH, VolRangeLogic thStat; dead candles with no volume skipped); 0 = not enough candles
inline double volThOf(const Engine& T, int k) {
    if (k < 1 || k >= (int)T.B.size()) return 0;
    double s = 0; int n = 0; for (int j = k - 1; j >= 0 && n < 14; --j) { if (!(T.B[(size_t)j].v > 0)) continue; s += T.B[(size_t)j].v; ++n; }
    return n == 14 && s > 0 ? T.B[(size_t)k].v / (s / 14.0) : 0;
}
// (2.0.3) THE BREAKOUT (Rassul 2026-12-16 06:10 CT on his 6E chart "the next step is to look for signals on the lower time frame starting with
// breakouts like this", 06:37 "this is a breakout to the downside with the 3hr and daily timeframe rotational alignement" - the 5:39 PM candle
// of Dec 15 that broke the swing low under the 0.2 high, 06:44 "i asked you to implement the signal"): on CLOSED candles of the 3-minute chart,
//   BD = the first candle that CLOSES below the last confirmed swing low of the 3-bar ZigZag (a pivot confirmed before this candle, in the same
//        session or under 6 hours old) with a range bigger than the candle before it, closing below the Session VWAP (07:24); one per swing low.
//        BO = the mirror at the last swing high (closing above the VWAP).
// Drawn only in the Trend row's direction (2.3.2: the 3-hour 3-MA red for a BD, green for a BO - v.gate; 2.0.0 - 2.3.1 the daily as well), never repainted
// (closed candles and confirmed pivots only). th = the candle's Thrust (range / the average true range before it), shown under the letters.
static const long long BRK_PIV_AGE = 6 * 3600;   // a pivot from the previous session counts while it is under 6 hours old
// (2.16.0, Rassul 2026-12-23 13:34 CT "lets simplify the rules to something like this green bar High above the last confirmed ZigZag swing high. A wick through does count.
// bullish breakouts require to be above vwap and vice versa / Its range is bigger than the candle before it. / One BO per swing high. / In the case of a reversal from a key
// level , it doenst need to be above vwap and it is labeled CBO instead of BO", 13:35 "go")
//   BO  = a closed GREEN candle that trades over the last confirmed swing high (a wick counts), with a bigger range than the
//         candle before, closing above the Session VWAP; one per swing high (the first candle that passes). BD = the mirror (red, the swing low, under the VWAP).
//         (2.17.0, 2.21.2) instead of the VWAP: the hourly rotation its way, or the first break after a turn that swept a key level
//   CBO / CBD = that first break after a swept key level (brkTurn, the Cob's level rule), whatever the daily chip says (2.22.0; 2.17.8 - 2.21.2 with the daily its way), with a close past the swing in the same wave (2.33.0). The next break of that move is a BO / BD.
// Judged only with what was known at that candle's close.
inline std::string cobKey(const Wave& w);
struct BrkTurn { int org = -1; std::string lv; };
// the latest turn of side d, from the one that made the broken swing (wave k of V, ending at that swing) up to candle i, whose origin swept a key level; the wave holding candle i is cut there
// (2.23.0) A CLEAN SWEEP (see SWEEP_CLEAN): a turn counts for the CBO / CBD only when (1) nothing had traded through the level before the last leg into that turn (the start of that leg on; a level formed
// later counts from there) and (2) no candle after the turn, up to the break, went past the turn's extreme (then that sweep failed; an earlier one counts as long as its own extreme still stands)
// ON since 2.39.0 (Rassul 2026-12-28 07:50 CT, the euro's 7:00 AM CBO AsiaLO: "cbo of aisa low is no longer valid because asia low stops were taken by london": London had traded through it at 2:54 AM). It was off from
// 2026-12-26: it takes away copper's Dec 18 9:21 CBO ONL (the 9:09 low is the second push through ONL; the first one's CBO, 7:45, stays) and crude's Dec 24 10:09. First pushes 52% of 87, later ones 44% of 52 (1R, mid Sept - Dec 24)
#ifndef SWC_SWEEP_CLEAN
#define SWC_SWEEP_CLEAN 1
#endif
static const bool SWEEP_CLEAN = SWC_SWEEP_CLEAN != 0;   // since 2.47.0 only (2): the turn's extreme still stands
// (2.47.0, Rassul 2026-12-28 13:55 CT, copper's 9:09 low under LonLO "the 3min looks like a fresh sweep ... it went lower than prior lows below london low right ?", 13:58 "ok do it") EVERY NEW LOW UNDER A KEY LEVEL IS A FRESH
// SWEEP (new high over one: CBD): the Cob's stops rule (sweptBy without the leg), as he had it on 2026-12-26 "you need stops so the push should go lower?". 2.39.0 - 2.46.0: a level counted once ((1) above). The euro's 7:00 AM
// CBO AsiaLO of that rule stays away by the daily chip ("-"). With the daily its way, six markets, since mid Oct / Nov: after the first sweep 44 of 67 made 1R first, after a later, lower push 30 of 44
#ifndef SWC_SWEEP_ONCE
#define SWC_SWEEP_ONCE 0
#endif
static const bool SWEEP_ONCE = SWC_SWEEP_ONCE != 0;
// (2.48.0, Rassul 2026-12-28 14:57 CT "yes" to "count sweeps until 4:00 PM on every market", gold's 1:21 PM BO) the CBO / CBD after the day session's end (gold 12:30, copper 12:00, crude 1:30, 6E 2:00, ES / NQ 3:00) too, as the
// session chart's Day candle. Until 2.47.0 a turn there had no key levels: never a CBO. The Cob is unchanged (the day session and the night)
#ifndef SWC_SWEEP_TO4
#define SWC_SWEEP_TO4 1
#endif
static const bool SWEEP_TO4 = SWC_SWEEP_TO4 != 0;
// (2.41.0, Rassul 2026-12-28 09:20 CT "the CBO and CBD should not be prhh or prhl", 09:21 "it should be either a key level like session overnight daily weekly etc.") the levels whose sweep makes a CBO / CBD: Asia, London,
// overnight, the prior day, the prior full session, last week and this week. Not the prior hour (PHL / PHH) nor the 3-hour swings (S1 S2 R1 R2): those turns leave a BO / BD. The Cob keeps its own list
#ifndef SWC_CBO_KEY
#define SWC_CBO_KEY 1
#endif
static const bool CBO_KEY = SWC_CBO_KEY != 0;
inline std::string cboLevels(const std::string& lv) {
    static const char* const K[] = { "ONL", "PDL", "PFL", "LonLO", "PWL", "AsiaLO", "CWL", "ONH", "PDH", "PFH", "LonHI", "PWH", "AsiaHI", "CWH" }; if (!CBO_KEY) return lv;
    std::string o; for (size_t a = 0; a <= lv.size();) { size_t b = lv.find('/', a); if (b == std::string::npos) b = lv.size(); const std::string t = lv.substr(a, b - a); a = b + 1; for (const char* k : K) if (t == k) { o += (o.empty() ? "" : "/") + t; break; } }
    return o; }
inline BrkTurn brkTurn(const Engine& V, size_t k, int d, int i) {
    BrkTurn o; if (i < 1 || i >= (int)V.B.size()) return o;
    for (size_t j = k; j < V.W.size() && V.W[j].s < i; ++j) { Wave q = V.W[j]; if (q.s < 0) continue; const int leg = q.dir != d ? q.s : j > 0 ? V.W[j - 1].s : -1;
        if (q.dir != d) { if (q.e < i) continue;   // (review 2) the leg against d still ran at candle i (it went on to a new extreme later): its extreme as it stood then is the turn
            int x = q.s + 1; for (int y = q.s + 2; y <= i; ++y) if (d > 0 ? V.B[(size_t)y].l < V.B[(size_t)x].l : V.B[(size_t)y].h > V.B[(size_t)x].h) x = y;
            if (x >= i) continue; q.dir = d; q.s = x; q.e = i + 1; q.conf = i; q.lv.clear(); }
        if (q.e > i) { q.e = q.s + 1; for (int x = q.s + 2; x <= i; ++x) if (d > 0 ? V.B[(size_t)x].h > V.B[(size_t)q.e].h : V.B[(size_t)x].l < V.B[(size_t)q.e].l) q.e = x; }
        if (q.conf < 0 || q.conf > i) q.conf = i;
        if (SWEEP_CLEAN) { bool past = false; for (int x = q.s + 1; x <= i && !past; ++x) past = d > 0 ? V.B[(size_t)x].l < V.B[(size_t)q.s].l : V.B[(size_t)x].h > V.B[(size_t)q.s].h; if (past) continue; }   // the sweep's extreme was taken out: that sweep failed; (review) an earlier turn whose own extreme still stands keeps its place
        q.lv = cboLevels(V.sweptBy(q, SWEEP_CLEAN && SWEEP_ONCE ? leg : -1, SWEEP_TO4)); if (q.lv.empty()) continue; const std::string nm = cobKey(q); if (!nm.empty()) { o.org = q.s; o.lv = nm; } }
    return o; }
inline Engine liveView(const Engine& E, const Bar* form);
// E = the closed candles, V = their live view (its waves; none = made here)
inline aln::Tl hrTimelineOf(const Engine& T); inline bool hrShow(const aln::Tl& T, long long tEnd, int dir);
// (2.33.0, Rassul 2026-12-27 05:43 CT) a CBO / CBD needs a CLOSE past the swing it broke: its own candle's, or a later candle of its colour (green for a CBO) in the same wave = before the candle that
// confirmed that wave's end. Until then, or never: no CBO - a BO / BD when that rule passes (its wick counts), else nothing - and the turn still waits for its CBO: the next break that closes past its swing.
// Aug / Oct - Dec 24, ES NQ CL GC (529): 71% closed past it themselves, 17% later in the wave, 12% never. The odds did not differ (4 candles' range for before against: 48% of 335, 39% of 79, 43% of 58)
static const bool CBO_CLOSE = true;
// (2.73.0, Rassul 2027-01-01 10:13 CT "vwap or chip up or green hourly candle") the colour of the hourly candle as it stood at candle i's close: +1 green (also where it opened, as the candle drawn behind the chart), -1 red, 0 unknown
#ifndef SWC_BRK_HRC
#define SWC_BRK_HRC 1
#endif
static const bool BRK_HRC = SWC_BRK_HRC != 0;
inline int hrCandle(const Engine& E, int i);   // defined with h30Key
// (2.74.0, Rassul 2027-01-01 13:56 CT "the bar on the left is part of a dnwave and the bar on the right look like the breakout because its part of the upwave") THE BREAK CANDLE'S WAVE: at its close the 3-bar
// ZigZag went its way and ran to this very candle (a new extreme since the last swing of the other side), so it stays inside that wave whatever comes next: nothing repaints. lastOpp = the other side's last swing
// confirmed by that close. GC Dec 31: 11:54 AM went over the 11:48 high with its wick and made a new low, still the down wave = no BO; 12:00 PM turned the wave up = the BO
#ifndef SWC_BRK_WAVE
#define SWC_BRK_WAVE 1
#endif
static const bool BRK_WAVE = SWC_BRK_WAVE != 0;
inline bool brkInWave(const Engine& E, int i, int side, int lastOpp) {
    if ((i < (int)E.rotC.size() ? (int)E.rotC[(size_t)i] : rotAt(E, i)) != side) return false;
    for (int j = std::max(0, lastOpp + 1); j < i; ++j) if (side > 0 ? E.B[(size_t)j].h >= E.B[(size_t)i].h : E.B[(size_t)j].l <= E.B[(size_t)i].l) return false;
    return true; }
// (2.77.0, Rassul 2027-01-01 15:56 CT "lets also align bo and bd with the hourly candle along with buy and sell signals") the hourly candle behind candle i has the signal's colour: at candle i's own close (it was so when the
// signal came) and as it stands now in V (the live view) - the hour turns against it = the signal goes, as the Rly
#ifndef SWC_HOUR_ALIGN
#define SWC_HOUR_ALIGN 1
#endif
static const bool HOUR_ALIGN = SWC_HOUR_ALIGN != 0;
inline bool hourOk(const Engine& E, const Engine& V, int i, int dir) { const int per = E.perSec > 0 ? E.perSec : 180; if (!HOUR_ALIGN || E.htf() || per >= 3600) return true; return hrCandle(E, i) == dir && rlyBg(V, i, dir); }
inline std::vector<BrkSig> brkSignals(const Engine& E, const Engine* V = nullptr) {
    std::vector<BrkSig> out; const int n = (int)E.B.size(); if (n < 3) return out;
    if (!V) { const Engine own = liveView(E, nullptr); return brkSignals(E, &own); }
    struct Pv { int conf, bar, side; double px; size_t w; }; std::vector<Pv> pv;
    for (size_t k = 0; k < E.W.size(); ++k) { const Wave& w = E.W[k]; if (!w.live && w.e >= 0 && w.e < n && w.conf >= 0 && w.conf < n) pv.push_back(Pv{ w.conf, w.e, w.dir > 0 ? 1 : -1, w.dir > 0 ? E.B[(size_t)w.e].h : E.B[(size_t)w.e].l, k }); }
    std::stable_sort(pv.begin(), pv.end(), [](const Pv& a, const Pv& b) { return a.conf < b.conf; });
    const bool ses = (int)E.cls.size() == n, vok = (int)E.VW.size() == n;
    size_t q = 0; int lastHi = -1, lastLo = -1, usedHi = -1, usedLo = -1, turnHi = -1, turnLo = -1;   // turn*: the swept turn that already had its CBO / CBD
    for (int i = 1; i < n; ++i) {
        while (q < pv.size() && pv[q].conf <= i - 1) { if (pv[q].side > 0) lastHi = (int)q; else lastLo = (int)q; ++q; }
        const Bar& b = E.B[(size_t)i]; const Bar& p = E.B[(size_t)i - 1];
        if (ses && E.cls[(size_t)i].sess != E.cls[(size_t)i - 1].sess) continue;   // the session's first candle: no candle before it to beat
        if (!(b.h - b.l > p.h - p.l) || b.c == b.o) continue;
        const int side = b.c > b.o ? 1 : -1, pi = side < 0 ? lastLo : lastHi; if (pi < 0 || (side < 0 ? usedLo : usedHi) == pi) continue;
        const Pv& k = pv[(size_t)pi];
        if (ses && E.cls[(size_t)k.bar].sess != E.cls[(size_t)i].sess && b.t - E.B[(size_t)k.bar].t >= BRK_PIV_AGE) continue;
        if (!(side > 0 ? b.h > k.px : b.l < k.px)) continue;   // (review 1) his words, nothing more: the first candle that passes them all, also when a smaller candle went through the swing before it
        if (BRK_WAVE) { int op = side > 0 ? lastLo : lastHi; for (size_t z = q; z < pv.size() && pv[z].conf <= i; ++z) if (pv[z].side != side) op = (int)z; if (!brkInWave(E, i, side, op >= 0 ? pv[(size_t)op].bar : -1)) continue; }   // (2.74.0) in a wave of its side; else the swing stays unused
        BrkTurn t = brkTurn(*V, k.w, side, i); int& turn = side > 0 ? turnHi : turnLo; const bool first = t.org >= 0 && t.org != turn;   // first = the first break after a turn that swept a key level = a CBO / CBD, whatever the daily chip says (2.22.0)
        const double vw = vok ? E.VW[(size_t)i] : 0.0; const bool vwOk = vw > 0 && (side > 0 ? b.c > vw : b.c < vw);
        // (2.17.0, Rassul 2026-12-23 14:56 CT "Right now the Bo requires VWAP but we can have an alternative which is the hourly rotation with favorable close like we had before") the VWAP OR
        // the hourly colour at that candle (hrShow: the hourly rotation AND the close on the right side of the 3-candle hourly average); neither = no BO / BD
        // (2.19.1, Rassul 2026-12-24 18:48 CT "take it off Boand BD"; 2.17.8 - 2.19.0: all four) only a CBO / CBD needs the daily chip its way; one against it is not drawn but is that turn's first break all the same, so the next one is a BO / BD, exactly the BO / BD there would be without the chip
        // (2.22.0, Rassul 2026-12-25 20:42 CT "i also want to go back to CBO not requiring the daily rotation and it would be displayed instead of BO") that first break is always the CBO / CBD. was:
        // (2.21.2, Rassul 2026-12-24 21:02 CT "i want to turn it back where CBO requires the Daily otherwise its just a BO"; 20:23 CT "modify rule 5 to include It's the first breakout after that sweep"): the first break after
        // a sweep is a CBO / CBD with the daily chip its way, else a BO / BD (rule 5 = the VWAP, or the hourly, or that). 2.19.1 - 2.20.0, 2.21.1: without the daily chip it was not drawn
        int okBar = i; if (first && CBO_CLOSE && !(side > 0 ? b.c > k.px : b.c < k.px)) { okBar = -1; int end = n; for (size_t z = q; z < pv.size(); ++z) if (pv[z].side == side && pv[z].conf > i) { end = pv[z].conf; break; }
            for (int j = i + 1; j < end; ++j) { const Bar& c = E.B[(size_t)j]; if (side > 0 ? c.c > c.o && c.c > k.px : c.c < c.o && c.c < k.px) { okBar = j; break; } } }
        const bool swept = first && okBar >= 0;   // (2.33.0) the first break after the turn, closed past its swing
        // (2.39.0, Rassul 2026-12-28 07:52 CT "we are going to completely align with the daily rotation.  this means that the signals will be Rly and Cbo and Cob when they are with the daily rotation . this
        // means cbo reuqires daily rotation to also be up") a CBO / CBD needs the daily chip its way as it stood at that candle; without it ("-" too) it is a BO / BD when that rule passes, else nothing, and the turn has had its break
        const bool cbo = swept && dailyOk(E, i, side); if (swept && !cbo) turn = t.org;
        if (!cbo && !hourOk(E, *V, i, side)) continue;   // (2.77.0) the hourly candle behind it has its colour; the swing stays unused
        if (!cbo && !vwOk && !(BRK_SWEEP && first) && !(BRK_HRC && hrCandle(E, i) == side)) { if (!BRK_HR || ltfAt(E, i) != side) continue; }   // (2.44.0) the hourly chip; was the hourly gate (hrTimelineOf, hrShow: the 3-bar rotation and the close against its 3-candle average)
        (side < 0 ? usedLo : usedHi) = pi; if (cbo) turn = t.org;
        BrkSig g; g.bar = i; g.dir = side; g.pivBar = k.bar; g.piv = k.px; g.th = thrustOf(E, i); g.cbo = cbo; if (cbo) { g.org = t.org; g.swept = t.lv; g.ok = okBar; } out.push_back(g); }
    return out;
}
// (2.72.0, Rassul 2027-01-01 09:59 CT "this is the pivot") EVERY BREAK OF THE LAST SWING, for the strips: brkSignals' candle - closed, green, over the last confirmed swing high (a wick counts), a bigger range than the
// candle before; one per swing (mirror: red, the swing low) - whatever the VWAP, the hourly chip and the swept levels say. Closed candles and confirmed swings only: never repainted
inline std::vector<std::pair<int, int> > swingBreaks(const Engine& E) {
    std::vector<std::pair<int, int> > out; const int n = (int)E.B.size(); if (n < 3) return out;
    struct Pv { int conf, bar, side; double px; }; std::vector<Pv> pv;
    for (const Wave& w : E.W) if (!w.live && w.e >= 0 && w.e < n && w.conf >= 0 && w.conf < n) pv.push_back(Pv{ w.conf, w.e, w.dir > 0 ? 1 : -1, w.dir > 0 ? E.B[(size_t)w.e].h : E.B[(size_t)w.e].l });
    std::stable_sort(pv.begin(), pv.end(), [](const Pv& a, const Pv& b) { return a.conf < b.conf; });
    const bool ses = (int)E.cls.size() == n; size_t q = 0; int lastHi = -1, lastLo = -1, usedHi = -1, usedLo = -1;
    for (int i = 1; i < n; ++i) {
        while (q < pv.size() && pv[q].conf <= i - 1) { if (pv[q].side > 0) lastHi = (int)q; else lastLo = (int)q; ++q; }
        const Bar& b = E.B[(size_t)i]; const Bar& p = E.B[(size_t)i - 1]; if (ses && E.cls[(size_t)i].sess != E.cls[(size_t)i - 1].sess) continue;
        if (!(b.h - b.l > p.h - p.l) || b.c == b.o) continue;
        const int side = b.c > b.o ? 1 : -1, pi = side < 0 ? lastLo : lastHi; int& used = side < 0 ? usedLo : usedHi; if (pi < 0 || used == pi) continue;
        const Pv& k = pv[(size_t)pi]; if (ses && E.cls[(size_t)k.bar].sess != E.cls[(size_t)i].sess && b.t - E.B[(size_t)k.bar].t >= BRK_PIV_AGE) continue;
        if (!(side > 0 ? b.h > k.px : b.l < k.px)) continue;
        if (BRK_WAVE) { int op = side > 0 ? lastLo : lastHi; for (size_t z = q; z < pv.size() && pv[z].conf <= i; ++z) if (pv[z].side != side) op = (int)z; if (!brkInWave(E, i, side, op >= 0 ? pv[(size_t)op].bar : -1)) continue; }   // (2.74.0) as brkSignals: in a wave of its side
        used = pi; out.push_back(std::make_pair(i, side)); }
    return out; }
// (2.0.3, Rassul 06:58 CT "this is good , now add the other pullback tests and update the mockup") a BO / BD wave = the wave holding the first
// breakout candle of brkSignals (on the closed candles E0), when it is not a Rly / Cob: its pullbacks get the Tst / Tbo / Tor tests and the R as
// a Rly's do, its break line = the swing it closed through, its break candle = the BO / BD candle (3-minute chart only). Returns true when any.
inline bool markBko(Engine& T, const Engine& E0) {
    for (Wave& w : T.W) { w.bko = false; w.cbo = false; w.bkoBar = -1; w.bkoLvl = 0; w.bkoT = 0; }
    if (!BRK_ON || T.htf()) return false;
    bool any = false; T.brk = brkSignals(E0, &T); T.brkSw = swingBreaks(E0);
    for (const BrkSig& g : T.brk) for (Wave& w : T.W) { if (w.dir != g.dir || !(w.s < g.bar && g.bar <= w.e)) continue;
        if (!w.rly && !w.cob && !w.bko) { w.bko = true; w.bkoBar = g.bar; w.bkoLvl = g.piv; w.cbo = g.cbo; any = true; } break; }   // (2.16.0) cbo: its breakout candle is a CBO / CBD
    return any; }
// (2.62.0) the break candles for the Volume / Range pane's strips: "<local seconds>,<1 up / -1 down>;..." the newest first, at most 300 (a BO / BD the chart leaves out because a Rly / Cob badge stands there counts too)
inline std::string brkPost(const Engine& D) {
    std::map<int, int> m; for (const std::pair<int, int>& g : D.brkSw) m[g.first] = g.second; for (const BrkSig& g : D.brk) if (g.dir) m[g.bar] = g.dir;   // (2.72.0) + every break of the last swing
    std::string o; int k = 0; for (auto g = m.rbegin(); g != m.rend() && k < 300; ++g) { if (g->first < 0 || g->first >= (int)D.B.size()) continue; o += std::to_string(D.B[(size_t)g->first].t) + (g->second > 0 ? ",1;" : ",-1;"); ++k; }
    return o; }
inline bool revCandle(const Engine& T, int k, int pv, int d) {
    if (k < REV_N + 1 || k >= (int)T.B.size() || pv < 0) return false;
    const Bar& b = T.B[(size_t)k]; const Bar& q = T.B[(size_t)k - 1];
    (void)q; { const double ta = T.htf() ? 0.1 * atrAt(T, k) : 0.0;   /* (1.80.0) 3-hour: the low may be up to 0.1 ATR above the pivot candle high */
      if (!(d > 0 ? (b.c > b.o && b.l < T.B[(size_t)pv].h + ta) : (b.c < b.o && b.h > T.B[(size_t)pv].l - ta))) return false; }   // (1.66.0, Rassul 16:36 CT "its just a bluedot candle after a tst") = the blue dot exactly (ThrustDot.h: the turn's colour, its low under the pivot candle's high, Thrust or PIC >= 1.2)   // (1.34.0, Rassul 2026-12-04 10:59-11:03 CT "the 1.2 threshold just like the blue dot") the blue-dot rule only (was: also a close beyond the prior candle's high / low)
    double tr = 0, dc = 0;
    for (int j = k - REV_N; j < k; ++j) { const double pc = T.B[(size_t)j - 1].c;
        tr += std::max(T.B[(size_t)j].h - T.B[(size_t)j].l, std::max(std::fabs(T.B[(size_t)j].h - pc), std::fabs(T.B[(size_t)j].l - pc))); dc += std::fabs(T.B[(size_t)j].c - pc); }
    tr /= REV_N; dc /= REV_N; if (!(tr > 0) || !(dc > 0)) return false;
    return (b.h - b.l) / tr >= REV_X - 1e-9 || std::fabs(b.c - q.c) / dc >= REV_X - 1e-9;
}
// (1.24.0) true when a Rly wave of direction -d started after the pullback's pivot pv and by candle k (it runs against a Rev of direction d)
inline bool oppRlyBy(const Engine& T, int d, int pv, int k) { for (const Wave& w : T.W) if ((w.rly || w.cob) && w.dir == -d && w.s >= pv && w.s < k) return true; return false; }
// (1.34.0, Rassul 2026-12-04 10:59-11:24 CT "draw a dot on any bar that meets the threshold that also occurs after a pullback goes below the breakout high",
// "the blue dot only occurs after a pullback wave and that pullback wave needs to have a pb or tst or below the breakout bar high") THE BREAKOUT-CANDLE TEST:
// after a Rly / Cob with a break candle (breakPick), one of its first PB_MAX pullback waves whose pivot trades back to / below the break candle's high
// (bear: to / above its low) is a bkt pullback - its R (markRev) is searched like a Pb / Tst's. The look ends at an opposite Rly or a pullback past the
// Rly's origin.
inline void markBkt(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) w.bkt = false;
    for (size_t k = 2; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;
        const BreakPick bp = breakPick(T, k); if (bp.bar < 0) continue; const bool up = r.dir > 0;
        const double bh = up ? T.B[(size_t)bp.bar].h : T.B[(size_t)bp.bar].l; int cnt = 0;
        for (size_t j = k + 1; j < T.W.size() && cnt < PULL_MAX; ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }   // (1.35.0) a newer same-side Rly / Cob owns the pullbacks after it
            ++cnt; if (p.e < 0 || p.e >= n) break;
            const Bar& pv = T.B[(size_t)p.e];
            if (up ? pv.l < r.origin : pv.h > r.origin) break;
            const double bl = up ? T.B[(size_t)bp.bar].l : T.B[(size_t)bp.bar].h;   // (1.64.0, Rassul 11:16-11:21 CT "the 2nd and 3rd go below the breakout so they cant be a tbo") the pivot stays inside the breakout candle: at / above its low (bear: at / below its high); deeper = the Toi look
            if ((up ? pv.l <= bh && pv.l >= bl - 1e-12 : pv.h >= bh && pv.h <= bl + 1e-12) && pullOk(T, p, r)) { p.bkt = true; if (p.ret < 0) p.ret = pullRet(T, p, r); } } }   // (1.43.0) + retrace 0.38   // (1.35.0) + under 70% of the Rly, less volume
}
// (1.67.0, Rassul 2026-12-07 16:27-16:40 CT "another type of pullback called the Tpoc ... price has to test it by an allowance of .1 atr", "the
// pullback has to be at least 50% and test the poc + .1atr . it does not have to test the break out bar", "go"): THE TPOC - a pullback of a Rly / Cob
// whose pivot is within TPOC_ATR x ATR(14) of the wave's Wave POC (P, Engine::poc) either side and that retraces at least TPOC_RET of it; under 70%
// of the Rly's distance with less volume (pullOk), its pivot not past the origin; no break-candle rule. A Tst / Tbo comes first; Toi after it.
// The look ends at an opposite Rly / Cob, a newer same-side Rly / Cob, or a candle closing beyond the origin (as Toi).
static const double TPOC_ATR = 0.15, TPOC_RET = 0.50, TPOC_CLOSE_ATR = 0.10;   // (1.74.0, Rassul 2026-12-08 13:18 CT "do it also") short of P: 0.15 ATR (was 0.10)   // (1.73.0) TPOC_ATR = how far short of P still counts; TPOC_CLOSE_ATR = how far beyond P a close may be
inline void markTpoc(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) { w.tpoc = false; w.tpx = 0; }
    if (T.poc.empty()) return;
    for (size_t k = 2; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;   // (2.3.1, Rassul 2026-12-17 07:10 CT "you can have tpoc tlpoc for breakout waves , which means your can also have reversals", 07:12 "go") + a BO / BD wave (was: Rly / Cob only)
        if (r.s < 0 || r.e < 0 || r.s >= n || r.e >= n) continue;
        const auto it = T.poc.find(T.B[(size_t)r.s].t); if (it == T.poc.end() || !(it->second > 0)) continue;
        const double P = it->second; const bool up = r.dir > 0; const double org = up ? T.B[(size_t)r.s].l : T.B[(size_t)r.s].h; int cnt = 0;
        for (size_t j = k + 1; j < T.W.size() && cnt < PULL_MAX; ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }
            ++cnt; if (p.e < 0 || p.e >= n) break;
            bool closed = false; for (int q = r.e; q <= p.e && q < n; ++q) if (up ? T.B[(size_t)q].c < org : T.B[(size_t)q].c > org) closed = true;
            if (closed) break;
            // (1.72.0, Rassul 2026-12-08 13:06 CT "if price qualifies for multiple types of tests including tpoc, show tpoc, this goes for htf and 3 min", 13:07 "go") a Tpoc is checked even when the pullback is already a Tst / Tbo and wins over them (was: skipped)
            const Bar& pv = T.B[(size_t)p.e]; const double x = up ? pv.l : pv.h;
            if (up ? x < org : x > org) continue;   // not past the origin
            // (1.73.0, Rassul 2026-12-08 13:12-13:13 CT "but the first one touches and pierces it ?", "fix it") a Tpoc = the pullback REACHES P: its pivot within TPOC_ATR short of P or through it (was: the pivot within TPOC_ATR of P
            // either side, so a pullback that pierced P by more was missed), and no candle of the pullback closes more than TPOC_CLOSE_ATR beyond P
            // (1.85.0, Rassul 2026-12-10 21:06 CT, 6E 9:03 PM pullback: "the last one says tst , but it should be tpoc" - it pierced P 1.08155 by 2 ticks and
            // closed 1 tick under it, while 0.10 ATR was 0.36 of a tick on the quiet evening 6E) both allowances are at least ONE TICK, and the
            // comparisons allow a quarter tick for IRT's float prices (was: 0.15 / 0.10 ATR even when under a tick, 1e-12)
            const double atr0 = atrAt(T, p.e); if (!(atr0 > 0)) continue;
            const double tk = T.tick > 0 ? T.tick : 0.25, ep = 0.25 * tk, tol = std::max((T.htf() ? 0.20 : TPOC_ATR) * atr0, tk);
            if (!(up ? x <= P + tol + ep : x >= P - tol - ep)) continue;   // short of P by more than the allowance
            // (1.86.0, Rassul 2026-12-10 22:20-22:23 CT, HG 9:39 PM pullback labelled Tor: "why didnt you label this a tpoc", "yes build") the pivot CANDLE must
            // still touch P - for a down pullback its high at / over P, for an up pullback its low at / under P - and closes past P on the way no longer
            // matter (was 1.73.0-1.85.0: no pullback candle closing more than TPOC_CLOSE_ATR x ATR, at least a tick, past P)
            if (up ? pv.h < P - ep : pv.l > P + ep) continue;   // the pivot candle is wholly past P
            const double rt = pullRet(T, p, r); if (rt < TPOC_RET - 1e-9) continue;
            { const double rv = waveVol(T, r); if (!T.htf() && rv > 0 && waveVol(T, p) >= rv) continue; }   // (1.73.0) less volume than the Rly / Cob; no 70%-distance cap (was pullOk) - P sits in the origin half, so a test of it is often deeper than 70% (ES 3-hour Nov 19 90%, Nov 23 77%)
            p.tpoc = true; p.tpx = P; p.pb = p.tst = p.bkt = p.toi = false; p.ret = rt; } }   // (1.72.0) Tpoc wins: the other test flags cleared
}
// (1.90.0) THE TLPOC - see VERSION. markTpoc's rules with the Liquidity column's LPoc in place of P: for the Rly / Cob the column profiles (its
// origin and extreme within half a tick of the feed's), each of its pullbacks (PULL_MAX, before a close past the origin) whose pivot does not trade
// past the origin, reaches the LPoc (within tolAtr x ATR(14) short of it, at least a tick, or through it), whose pivot candle still touches it
// (1.95.0: or, wholly past it, whose extreme stops within 1 ATR(14) past it), that retraced 50%+ and had less volume than the Rly. The LPoc = the one the column showed at the close of the candle BEFORE the pivot candle
// (the level price came to; the pivot candle's own when there is none). It clears Pb / Tst / Tbo / Tor (a Tpoc stays: both badges).
// (1.99.2, Rassul 2026-12-15 06:47 CT "you can also implement the Tlpoc badge", 06:59 "Yes, add it to today's build") also on the 3-hour chart, from the
// 3-hour Liquidity column's LPoc (LRA_LPC_ of that chart), on a Rly / Cob as the 3-hour Tpoc, with the 3-hour Tpoc's rules: the allowance short of the
// LPoc 0.20 ATR (the 3-hour Tpoc's, was: never on a 3-hour+ chart) and no "less volume" rule (the Rly and its pullback trade in different sessions).
// the record "<ms>|<dir>|<origin>|<extreme>|<allowance x ATR>|<candle end>:<LPoc>;..." (lqn::encLp); strict; older than maxAgeMs = no column (empty)
inline bool decLp(const std::string& s, long long nowMs, long long maxAgeMs, LpFeed& out, std::string& why) {
    out = LpFeed(); why.clear();
    if (s.empty()) { why = "no Liquidity column"; return false; }
    if (s.size() > 20000) { why = "too long"; return false; }
    std::vector<std::string> f; size_t a = 0; for (;;) { const size_t c = s.find('|', a); f.push_back(s.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos || f.size() > 7) break; a = c + 1; }
    if (f.size() != 6) { why = "fields"; return false; }
    auto num = [](const std::string& x, double& v) { if (x.empty() || x.size() > 32) return false; char* e = nullptr; v = std::strtod(x.c_str(), &e); return e && *e == '\0' && std::isfinite(v); };
    auto inum = [](const std::string& x, long long& v) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; v = std::strtoll(x.c_str(), &e, 10); return e && *e == '\0'; };
    long long ms = -1, dir = 0; LpFeed F;
    if (!inum(f[0], ms) || ms < 0) { why = "stamp"; return false; }
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > maxAgeMs)) { why = "stale (no Liquidity column drawing)"; return false; }
    if (!inum(f[1], dir) || (dir != 1 && dir != -1)) { why = "direction"; return false; }
    if (!num(f[2], F.org) || !num(f[3], F.ext) || !(F.org > 0) || !(F.ext > 0) || (dir > 0 ? !(F.ext > F.org) : !(F.ext < F.org))) { why = "prices"; return false; }
    if (!num(f[4], F.tolAtr) || F.tolAtr < 0.05 || F.tolAtr > 0.50) { why = "allowance"; return false; }
    F.dir = (int)dir; long long last = 0; size_t b = 0; const std::string& h = f[5];
    while (b < h.size()) { size_t c = h.find(';', b); if (c == std::string::npos) c = h.size(); const std::string e = h.substr(b, c - b); b = c + 1;
        const size_t k = e.find(':'); long long t = 0; double px = 0;
        if (k == std::string::npos || !inum(e.substr(0, k), t) || t <= last || !num(e.substr(k + 1), px) || px < 0) { why = "history"; return false; }
        F.h.push_back(std::make_pair(t, px)); last = t; if (F.h.size() > 1000) { why = "history too long"; return false; } }
    if (F.h.empty()) { why = "no LPoc yet"; return false; }
    out = F; return true;
}
inline bool sameFeed(const LpFeed& a, const LpFeed& b) { return a.dir == b.dir && a.org == b.org && a.ext == b.ext && a.tolAtr == b.tolAtr && a.h == b.h; }
// (1.90.0) a test's record line for the nightly (lsFlexLevels\SweepCob\<MKT>-<contract>-<spb>-tests.csv, written by lsSweepCobZig once the test is decided):
// TEST,<pivot candle end>,<type>,<pullback dir>,<pivot price>,<retracement>,<P>,<LPoc>,<R candle end, 0 = none>,<Rly origin>,<Rly extreme>,<Rly start end>,<Rly extreme end>
// (2.11.0, Rassul 2026-12-18 15:03 CT "If both tlpoc and tpoc are true just show the deeper one", "You can track Both are tested, but just show one"):
// a pullback that is both a Tpoc and a TLpoc keeps both (the records - testType "Tpoc+TLpoc" -, the R / Buy / Sell, the status), but only the DEEPER
// badge is drawn: the level nearer the origin - after an up wave (the pullback goes down) the lower of P and the LPoc, after a down wave the higher;
// equal or unknown = the Tpoc
inline bool tpocShown(const Wave& w) { if (!w.tpoc) return false; if (!w.tlpoc || !(w.tpx > 0) || !(w.lp > 0)) return true; return w.dir < 0 ? w.tpx <= w.lp : w.tpx >= w.lp; }
inline bool tlpocShown(const Wave& w) { return w.tlpoc && !tpocShown(w); }
inline std::string testType(const Wave& w) {
    if (w.tpoc) return w.tlpoc ? "Tpoc+TLpoc" : "Tpoc";
    if (w.tlpoc) return "TLpoc";
    if (w.tst) return "Tst";
    if (w.bkt) return "Tbo";
    if (w.toi) return "Tor";
    return w.pb ? "Pb" : std::string();
}
inline double lpAt(const LpFeed& f, long long t) { double v = 0; for (const auto& e : f.h) { if (e.first > t) break; v = e.second; } return v; }
constexpr double TLPOC_PAST_ATR = 1.0;   // (1.95.0, Rassul 2026-12-14 05:55 CT "the high cannot go beyond 1 atr above the lpoc") a pivot candle wholly past the LPoc
constexpr double TLPOC_HTF_ATR = 0.20;   // (1.99.2) the 3-hour TLpoc's allowance short of the LPoc (= the 3-hour Tpoc's, markTpoc)
constexpr double TLPOC_ATR_MAX = 0.50;   // (1.90.0) the widest allowance the nightly may set (= lqn / decLp's 0.50 cap)
inline void markTLpoc(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) { w.tlpoc = false; w.lp = 0; w.lpc = false; w.lpd = w.lpa = w.lpL = 0; }
    const LpFeed& F = T.lpf;   // (1.99.2) the 3-hour chart too (was: if (T.htf()) return;)
    const bool feed = F.dir != 0 && !F.h.empty(); if (!feed && T.tlKeep.empty()) return;
    const double tk = T.tick > 0 ? T.tick : 0.25, ep = 0.25 * tk;
    for (size_t k = 2; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;   // (2.3.1) + a BO / BD wave (the Liquidity column follows it on LRA_PBX_)
        if (r.s < 0 || r.e < 0 || r.s >= n || r.e >= n) continue;
        const bool up = r.dir > 0; const double ext = up ? T.B[(size_t)r.e].h : T.B[(size_t)r.e].l;
        const bool mine = feed && r.dir == F.dir && std::fabs(r.origin - F.org) <= 0.5 * tk && std::fabs(ext - F.ext) <= 0.5 * tk;   // the column's wave
        if (!mine && T.tlKeep.empty()) continue;
        const double org = up ? T.B[(size_t)r.s].l : T.B[(size_t)r.s].h; int cnt = 0;
        for (size_t j = k + 1; j < T.W.size() && cnt < PULL_MAX; ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }
            ++cnt; if (p.e < 0 || p.e >= n) break;
            bool closed = false; for (int q = r.e; q <= p.e && q < n; ++q) if (up ? T.B[(size_t)q].c < org : T.B[(size_t)q].c > org) closed = true;
            if (closed) break;
            const Bar& pv = T.B[(size_t)p.e]; const double x = up ? pv.l : pv.h;
            if (up ? x < org : x > org) continue;   // not past the origin
            const auto kp = T.tlKeep.find(pv.t);   // a decided TLpoc stays one (the same pullback direction)
            const bool kept = kp != T.tlKeep.end() && kp->second.first == p.dir && kp->second.second > 0;
            if (kept) { p.tlpoc = true; p.lp = kp->second.second; p.pb = p.tst = p.bkt = p.toi = false; if (!p.tpoc) p.ret = pullRet(T, p, r); }
            if (!mine) continue;
            double L = p.e - 1 > r.e ? lpAt(F, T.B[(size_t)p.e - 1].t) : 0; if (!(L > 0)) L = lpAt(F, T.B[(size_t)p.e].t);
            if (!(L > 0) || !std::isfinite(L)) continue;
            const double atr0 = atrAt(T, p.e); if (!(atr0 > 0)) continue;
            if (up ? pv.h < L - ep : pv.l > L + ep) {                       // the pivot candle wholly past the LPoc:
                if (up ? x < L - TLPOC_PAST_ATR * atr0 - ep : x > L + TLPOC_PAST_ATR * atr0 + ep) continue; }   // (1.95.0) a TLpoc only within 1 ATR past it
            const double rt = pullRet(T, p, r); if (rt < TPOC_RET - 1e-9) continue;
            { const double rv = waveVol(T, r); if (!T.htf() && rv > 0 && waveVol(T, p) >= rv) continue; }   // (1.99.2) 3-hour: no volume rule (as the 3-hour Tpoc)
            const double dist = up ? x - L : L - x;                          // > 0 = short of the LPoc
            if (dist > TLPOC_ATR_MAX * atr0 + tk + ep) continue;             // never a TLpoc at any allowance the nightly may set
            p.lpc = true; p.lpd = dist / atr0; p.lpa = atr0; p.lpL = L;      // a candidate (the nightly tunes the allowance on these)
            if (kept) continue;                                              // decided already
            const double tol = std::max((T.htf() ? TLPOC_HTF_ATR : F.tolAtr) * atr0, tk);   // (1.99.2) 3-hour: the 3-hour Tpoc's 0.20 ATR
            if (!(up ? x <= L + tol + ep : x >= L - tol - ep)) continue;   // short of the LPoc by more than the allowance
            p.tlpoc = true; p.lp = L; p.pb = p.tst = p.bkt = p.toi = false; if (!p.tpoc) p.ret = rt; } }
}
// (1.93.0, Rassul 2026-12-12 17:48-18:14 CT, mockup v1.0) the TgPoc badge: on the Liquidity column's wave (LRA_TGC_ = the TgPoc it showed at each
// closed candle; origin / extreme = this wave's), the first candle after the extreme candle that reaches the TgPoc of the candle before (up: its
// high at / over it, down: its low at / under it) - a violet "TgPoc" badge with the extension ((TgPoc - origin) / (extreme - origin)) over the
// candle (under it after a down Rly / Cob). The look ends at a candle trading through the origin (the targets end there too). A reached TgPoc on a
// closed candle is kept by its candle (tgKeep: no repaint when the column moves on to a newer wave or restarts). Not on the 3-hour charts.
inline void markTgPoc(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) { w.tgp = -1; w.tgx = w.tge = 0; }
    if (T.htf()) return;
    const LpFeed& F = T.tgf; const bool feed = F.dir != 0 && !F.h.empty(); if (!feed && T.tgKeep.empty()) return;
    const double tk = T.tick > 0 ? T.tick : 0.25, ep = 0.25 * tk;
    for (size_t k = 2; k < T.W.size(); ++k) { Wave& r = T.W[k]; if (!r.rly && !r.cob) continue;
        if (r.s < 0 || r.e < 0 || r.s >= n || r.e >= n) continue;
        const bool up = r.dir > 0; const double ext = up ? T.B[(size_t)r.e].h : T.B[(size_t)r.e].l, org = r.origin, span = ext - org;
        if (!(up ? span > 0 : span < 0)) continue;
        bool kept = false;   // a kept one of this wave (its direction and origin), after its extreme candle
        for (auto it = T.tgKeep.upper_bound(T.B[(size_t)r.e].t); it != T.tgKeep.end() && !kept; ++it) {
            if (it->second.dir != r.dir || std::fabs(it->second.org - org) > 0.5 * tk || !(it->second.px > 0) || it->second.te != T.B[(size_t)r.e].t) continue;
            const auto b = std::lower_bound(T.B.begin(), T.B.end(), it->first, [](const Bar& x, long long t) { return x.t < t; });
            if (b == T.B.end() || b->t != it->first) continue;
            r.tgp = (int)(b - T.B.begin()); r.tgx = it->second.px; r.tge = (r.tgx - org) / span; kept = true; }
        if (kept) continue;
        const bool mine = feed && r.dir == F.dir && std::fabs(org - F.org) <= 0.5 * tk && std::fabs(ext - F.ext) <= 0.5 * tk;   // the column's wave
        if (!mine) continue;
        for (int i = r.e + 1; i < n; ++i) { const Bar& b = T.B[(size_t)i];
            if (up ? b.c < org - ep : b.c > org + ep) break;                       // (2.3.0) a CLOSE past the origin: the targets ended (was: trading through it)
            const double G = lpAt(F, T.B[(size_t)i - 1].t); if (!(G > 0) || !std::isfinite(G)) continue;
            if (up ? b.h >= G - ep : b.l <= G + ep) { r.tgp = i; r.tgx = G; r.tge = (G - org) / span; break; } } }
}
#ifndef SWC_TOR_UNDER_100
#define SWC_TOR_UNDER_100 1
#endif
static const bool TOR_UNDER_100 = SWC_TOR_UNDER_100 != 0;   // (2.75.0) false = 2.3.0 - 2.74.0: a wick past the origin is still a Tor
// (1.48.0) Toi: see VERSION. The look ends at an opposite Rly / Cob, a newer same-side Rly / Cob, or a candle closing beyond the origin.
inline void markToi(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) w.toi = false;
    for (size_t k = 2; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;
        const int o = r.s; if (o < 0 || o + 1 >= n || r.e < 0) continue; const bool up = r.dir > 0;
        const double zone = up ? std::max(T.B[(size_t)o].h, T.B[(size_t)o + 1].h) : std::min(T.B[(size_t)o].l, T.B[(size_t)o + 1].l);
        const double org = up ? T.B[(size_t)o].l : T.B[(size_t)o].h; const double rv = waveVol(T, r); int cnt = 0; const int brkT = breakBarOf(T, k);
        for (size_t j = k + 1; j < T.W.size() && cnt < PULL_MAX; ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }
            ++cnt; if (p.e < 0 || p.e >= n) break;
            bool closed = false; for (int q = r.e; q <= p.e && q < n; ++q) if (up ? T.B[(size_t)q].c < org : T.B[(size_t)q].c > org) closed = true;
            if (closed) break;
            const Bar& pv = T.B[(size_t)p.e];
            if (p.pb || p.tst || p.bkt || p.tpoc || p.tlpoc) continue;   // (1.67.0) + a Tpoc comes first (1.90.0: and a TLpoc)
            { const double tz = T.htf() ? 0.25 * atrAt(T, p.e) : 0.0;   // (1.80.0) 3-hour: within 0.25 ATR of the origin zone
              if (!(up ? pv.l <= zone + tz : pv.h >= zone - tz)) continue; }
            // (2.3.0, Rassul 2026-12-17 05:41 CT "modify the origin pullback so that it can have a low below the origin but has to close above it",
            // 06:04 "so a low is allowed but not a close"): the pivot MAY trade past the origin; no candle may CLOSE past it (the closed check above,
            // to the pivot candle) - was 1.59.0-2.2.0: the pivot not past the origin
            if (!inBreak(T, p, r, brkT)) continue;   // (1.59.0) the break rule
            if (TOR_UNDER_100 && std::lround(pullRet(T, p, r) * 100.0) >= 100) continue;   // (2.75.0, Rassul 2027-01-01 15:33 CT "Tor needs to be less than 100%") as the badge prints it (retText): the origin reached or passed = no Tor
            if (pullRet(T, p, r) < (T.htf() ? 0.30 : PBR_RET) - 1e-9) continue;   // (1.80.0) 3-hour: 30%+
            if (!T.htf() && rv > 0 && waveVol(T, p) > TOI_VOL_X * rv + 1e-9) continue;   // (1.80.0) 3-hour: no volume rule
            p.toi = true; if (p.ret < 0) p.ret = pullRet(T, p, r); } }
}
// (1.91.0) THE PULLBACK LIMIT - see VERSION. A Rly / Cob's tests come only from its first PULL_WAVES (4) pullback waves (the waves against it, counted
// from the one after its extreme). The look stops at the first pullback wave whose distance ratio (the Price Wave pane's number, Wave::dr) or volume
// ratio (the Wave Volume pane's number: its volume / the mean of the 20 same-way waves before it, volRatios) PRINTS above the Rly / Cob's own - that wave
// and every later one get no test, so no R and no blue dot. An opposite Rly / Cob or a newer same-side Rly / Cob ends the look as before. Run after
// every mark* that sets a test and before markDeeper / markRev (clearing afterwards = stopping each look there: no test before the stop depends on a
// later wave). 3-hour charts: the distance ratio only (no volume rule there, as smallPull / markTpoc). (1.91.0, 11:25-11:26 CT) The look also stops at
// the first pullback wave whose pivot TOUCHES or trades through the Rly / Cob's origin (bullish: the pivot candle's low at / under the origin
// candle's low, a quarter tick allowed for IRT's float prices; bearish: its high at / over the origin's high) - that wave gets no test either.
static const int PULL_WAVES = 4;
// (2.3.0) the pullback that reaches the origin (a Tor at / past it) is at least the Rly's size in points by definition, so "more distance than the
// Rly / Cob" does not stop it (1.48.0: "the 0.70 distance and the 0.6 ratio do not apply" to a Tor); its volume rule stays
#ifndef SWC_TOR_PAST_DR_FREE
#define SWC_TOR_PAST_DR_FREE 1
#endif
static const bool TOR_PAST_DR_FREE = SWC_TOR_PAST_DR_FREE != 0;
inline std::vector<double> volRatios(const Engine& T) {
    const size_t nW = T.W.size(); std::vector<double> vol(nW, 0.0), v(nW, 0.0); std::vector<int> part(nW, -1);   // (2.22.0) the waves of the same session only, as Wave::dr
    for (size_t k = 0; k < nW; ++k) part[k] = T.partW(T.W[k]);
    for (size_t k = 0; k < nW; ++k) vol[k] = waveVol(T, T.W[k]);
    if (nW > 0 && T.W[nW - 1].live && T.W[nW - 1].s >= 0) {   // (review) the forming wave counts every candle to the newest, as the Wave Volume pane's live wave
        double v = 0; for (int i = T.W[nW - 1].s + 1; i < (int)T.B.size(); ++i) v += T.B[(size_t)i].v; vol[nW - 1] = v; }
    for (size_t k = 0; k < nW; ++k) { double s = 0; int c = 0;
        const int N = T.sesAvg ? zzd::sesWaves(part[k]) : AVG_N; for (size_t j = k; j-- > 0 && c < N;) if (T.W[j].dir == T.W[k].dir && part[j] == part[k]) { s += vol[j]; ++c; }
        v[k] = c >= AVG_MIN && s > 0 ? vol[k] / (s / c) : 0.0; }
    return v; }
inline double printedRatio(double x) { return std::atof(ratioText(x, false, 1).c_str()); }   // as the panes print it (one decimal)
// (2.22.0, review) wave j against the waves of r's session, distance and volume: "bigger than the Rly / Cob" compares like with like when the pullback pivots in another session
inline double sameBaseD(const Engine& T, size_t j, const Wave& r) { const Wave& p = T.W[j]; const double b = T.partW(p) == T.partW(r) ? 0 : T.avgPrev(p.dir, j, T.partW(r)); return b > 0 ? p.size / b : p.dr; }
inline double sameBaseV(const Engine& T, size_t j, const Wave& r, double own) { const Wave& p = T.W[j]; const int part = T.partW(r); if (T.partW(p) == part) return own; const int N = zzd::sesWaves(part); double s = 0; int c = 0;
    for (size_t q = j; q-- > 0 && c < N;) if (T.W[q].dir == p.dir && T.partW(T.W[q]) == part) { s += waveVol(T, T.W[q]); ++c; }
    double pv = waveVol(T, p); if (p.live && j + 1 == T.W.size()) for (int i = p.e + 1; i < (int)T.B.size(); ++i) pv += T.B[(size_t)i].v;   // the forming wave counts to the newest candle, as volRatios
    return c >= AVG_MIN && s > 0 ? pv / (s / c) : own; }
// the first wave index after Rly / Cob k that is no longer one of its pullbacks (T.W.size() = the look is still open)
inline size_t pullEnd(const Engine& T, size_t k, const std::vector<double>& vr) {
    if (k >= T.W.size()) return T.W.size();
    const Wave& r = T.W[k]; int cnt = 0; bool atOrg = false;
    for (size_t j = k + 1; j < T.W.size(); ++j) { const Wave& p = T.W[j];
        if ((p.rly || p.cob) && p.dir != r.dir) return j;            // a Rly / Cob the other way
        if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) return j; continue; }   // a newer same-side Rly / Cob owns the pullbacks after it
        if (cnt >= PULL_WAVES) return j;                              // the 5th pullback wave
        if (atOrg) return j;                                          // (2.3.0) the wave after the one that reached the origin
        bool orgWave = false;
        if (r.s >= 0 && r.s < (int)T.B.size() && r.e >= 0 && p.e >= 0 && p.e < (int)T.B.size()) {   // the origin touched or taken out
            const double tk = T.tick > 0 ? T.tick : 0.25, ep = 0.25 * tk;
            const double org = r.dir > 0 ? T.B[(size_t)r.s].l : T.B[(size_t)r.s].h, x = r.dir > 0 ? T.B[(size_t)p.e].l : T.B[(size_t)p.e].h;
            if (r.dir > 0 ? x <= org + ep : x >= org - ep) {
                // (2.3.0, Rassul 06:04 CT "so a low is allowed but not a close") a CLOSE past the origin (from the Rly / Cob's extreme to this
                // pivot) ends the look here, no test; only a wick past it: this wave may still be a Tor and the look ends at the next pullback wave
                for (int q = r.e; q <= p.e && q < (int)T.B.size(); ++q) if (r.dir > 0 ? T.B[(size_t)q].c < org : T.B[(size_t)q].c > org) return j;
                atOrg = orgWave = true; } }
        if (!(orgWave && TOR_PAST_DR_FREE) && r.dr > 0 && p.dr > 0 && printedRatio(sameBaseD(T, j, r)) > printedRatio(r.dr) + 1e-9) return j;   // more distance than the Rly / Cob
        if (!T.htf() && k < vr.size() && j < vr.size() && vr[k] > 0 && vr[j] > 0 && printedRatio(sameBaseV(T, j, r, vr[j])) > printedRatio(vr[k]) + 1e-9) return j;   // more volume
        ++cnt; }
    return T.W.size(); }
inline void markLimit(Engine& T) {
    for (Wave& w : T.W) w.cut = -1;
    if (T.W.empty()) return;
    const std::vector<double> vr = volRatios(T);
    for (size_t k = 0; k < T.W.size(); ++k) { if (!parW(T.W[k])) continue; const int d = T.W[k].dir;
        const size_t pe = pullEnd(T, k, vr);
        // (review) cut by the limit (a pullback wave, not a Rly / Cob): the look's last candle = where that wave starts; markRev ends there
        if (pe < T.W.size() && T.W[pe].dir != d && !T.W[pe].rly && !T.W[pe].cob && T.W[pe].s >= 0) T.W[k].cut = T.W[pe].s;
        for (size_t j = pe; j < T.W.size(); ++j) { Wave& p = T.W[j];
            if ((p.rly || p.cob) && p.dir != d) break;
            if (p.dir == d) { if (p.rly || p.cob || p.bko) break; continue; }
            p.pb = p.tst = p.bkt = p.toi = p.tpoc = p.tlpoc = false; p.lp = 0; p.tpx = 0; p.lpc = false; p.lpd = p.lpa = p.lpL = 0; p.ret = -1; } }
}
// (1.63.0, Rassul 2026-12-07 09:57 CT "if there is a pullback test, the next tst needs to have a deeper retracement", "gold has valid lower 2nd
// test, but copper is higher so it should not be displayed"): after a Pb / Tst / Tbo / Toi of a Rly / Cob, a later one of the same Rly / Cob shows
// only when its pivot is beyond the deepest badged pivot so far (bullish: a lower low, bearish: a higher high); otherwise its badge is removed
inline void markDeeper(Engine& T) {
    const int n = (int)T.B.size();
    for (size_t k = 0; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue; const bool up = r.dir > 0; bool have = false; double deep = 0;
        for (size_t j = k + 1; j < T.W.size(); ++j) { Wave& p = T.W[j]; if ((p.rly || p.cob) && p.dir != r.dir) break;
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }
            if (!(p.pb || p.tst || p.bkt || p.tpoc || p.tlpoc || p.toi) || p.e < 0 || p.e >= n) continue;
            const double x = up ? T.B[(size_t)p.e].l : T.B[(size_t)p.e].h;
            if (have && !(up ? x < deep - 1e-12 : x > deep + 1e-12)) { if (p.tpoc || p.tlpoc) continue;   // (1.90.0) a TLpoc as a Tpoc   // (1.85.0, Rassul 2026-12-10 20:50-20:51 CT "tpoc takes precedence over all pullbacks / tsts") a Tpoc is never removed by an earlier, deeper test (it leaves 'deepest so far' as it was)
                p.pb = p.tst = p.bkt = p.tpoc = p.tlpoc = p.toi = false; p.ret = -1; continue; }
            have = true; deep = x; } }
}
// (1.88.0, Rassul 2026-12-11 08:39 CT "for tpoc reversal , the green candles close has to be over p , that will be the reversal trigger in the case for
// tpoc , whereas for the other R associated with other tests it is the 1.2 threshold", "build") AFTER A TPOC the R is instead the first GREEN candle
// with its low under the pivot candle's high and its CLOSE over P (bearish: red, high over the pivot candle's low, close under P) - no size rule.
// (1.87.0) THE R - see VERSION. One rule after every test (Rassul 2026-12-11 08:08 CT "everything is based on a test first, so there needs to be a
// tst, tbo tor or tpoc for both the R and the blue dot and the R will be consistent across all these tests requireing the 1.2 pic or th", 08:11
// "lets make tpoc consistent also"). Bullish (after a Rly; a Cob = mirror): each pullback (down wave) after the Rly that is a Tst / Tbo / Tor / Tpoc
// (set by markTst / markBkt / markToi / markTpoc / markDeeper, which run before this), then the first candle from that pivot candle on (REV_LOOK
// candles at most, before the next test pivot of the same side) that is the blue dot (revCandle): GREEN, low < the pivot candle's high, and
// Thrust >= 1.2 or PIC >= 1.2. The look ends at a close past the Rly's origin, an opposite Rly / Cob, a newer same-side Rly / Cob, a candle past the
// pivot, or an opposite Rly started after the pivot (oppRlyBy); a newer same-side Rly / Cob ends the PULLBACK scan (its pullbacks are its own) but not the
// candle look of an earlier test - that one ends at the next test pivot of the same side. One R per candle; the dot is drawn in the R candle (no test =
// no R = no dot). 3-hour: revCandle lets the R's low sit up to 0.1 ATR above the pivot candle's high (1.80.0, as the 3-hour blue dot).
// (was 1.85.0-1.86.0: only after a Tpoc, green with high > P and no size rule; 1.26.0-1.84.1: revCandle after a Pb / Lvp / Tst / Tbo / Tpoc / Toi)
// (1.92.0) the R / blue dot gate: Range Read's R (RangeRLogic.h) on candle q in colour d AND of the same pivot pv (review: so the R stays within 4
// candles counting the test pivot - a later Range R of a newer pivot is not this test's R); only on the 3-minute charts ("Only the 3-minute charts"),
// always true elsewhere or with rrGate off
inline bool rangeROk(const Engine& T, int q, int d, int pv) {
    if (!T.rrGate || T.perSec != 180) return true;
    if (q < 0 || q >= (int)T.rr.pUp.size() || q >= (int)T.rr.pDn.size() || T.rr.rAt(q) != d) return false;
    return (d > 0 ? T.rr.pUp[(size_t)q] : T.rr.pDn[(size_t)q]) == pv;
}
// (2.8.0) THE UNIVERSAL TRIGGER on candle q in colour d for the pivot candle pv: RangeRLogic's R (decided at q's close) of that same pivot - any chart
inline bool trigR(const Engine& T, int q, int d, int pv) {
    if (q < 0 || q >= (int)T.rr.rv.size() || q >= (int)T.rr.pUp.size() || q >= (int)T.rr.pDn.size() || T.rr.rAt(q) != d) return false;
    return (d > 0 ? T.rr.pUp[(size_t)q] : T.rr.pDn[(size_t)q]) == pv;
}
// (2.23.0) candle q still has pv as its latest pivot on side d (the trigger has no 4-candle limit any more: a test pivot's look ends when a newer pivot takes over)
inline bool trigPivot(const Engine& T, int q, int d, int pv) { const std::vector<int>& P = d > 0 ? T.rr.pUp : T.rr.pDn; return q >= 0 && q < (int)P.size() && P[(size_t)q] == pv; }
// (2.17.0, Rassul 2026-12-23 15:11 CT "Regarding the universal trigger, I want to put it in the candle also but only when there is a pullback test that is deeper than 50 percent") the
// Buy / Sell and its dot on the 3-minute chart: the tested pullback's extreme gave back more than this share of the Rly / Cob / BO wave (0 = any test, as 2.11.0 - 2.16.1)
static const double BS_DEEP = 0.50;
// (2.24.0, Rassul 2026-12-26 12:13 CT; (2.26.0) the dot is back, on every trigger candle) the price chart draws no Buy / Sell badge and no painted candle - the trigger is the Range pane's green / red bar; Wave::rev is
// only written to the test records for the nightly
inline void markRev(Engine& T) {
    const int n = (int)T.B.size(); for (Wave& w : T.W) w.rev = -1;
    std::set<int> usedR;
    for (size_t k = 0; k < T.W.size(); ++k) { const Wave& r = T.W[k]; if (!parW(r)) continue;
        if (r.s < 0 || r.e < 0 || r.s >= n || r.e >= n) continue;
        const bool up = r.dir > 0; const int d = r.dir;
        const double org = up ? T.B[(size_t)r.s].l : T.B[(size_t)r.s].h; int from = r.e;
        double P = 0; { const auto it = T.poc.find(T.B[(size_t)r.s].t); if (it != T.poc.end() && it->second > 0 && std::isfinite(it->second)) P = it->second; }   // (1.88.0) the Wave POC, for a Tpoc's R
        const double eps = std::max(0.25 * (T.tick > 0 ? T.tick : 0.25), 1e-9 * std::max(1.0, std::fabs(P)));   // a quarter tick: the close must be STRICTLY past P (P + eps), float-safe - keep the sign
        for (size_t j = k + 1; j < T.W.size(); ++j) { Wave& p = T.W[j];
            if ((p.rly || p.cob) && p.dir != r.dir) break;             // an opposite Rly / Cob
            if (p.dir == r.dir) { if (p.rly || p.cob || p.bko) break; continue; }   // a newer same-side Rly / Cob owns the pullbacks after it
            if (p.e < 0 || p.e >= n) break;
            bool closed = false; for (int q = std::max(from, 0); q <= p.e && q < n; ++q) if (up ? T.B[(size_t)q].c < org : T.B[(size_t)q].c > org) { closed = true; break; }
            if (closed) break;                                          // a close past the origin: no more R for this Rly / Cob
            from = p.e;
            if (!(p.tst || p.bkt || p.toi || p.tpoc || p.tlpoc)) continue;         // no test, no R
            if (BS_DEEP > 0 && !T.htf() && !(pullRet(T, p, r) > BS_DEEP + 1e-9)) continue;   // (2.17.0) 3-minute: only after a pullback deeper than half of the move
            const int pv = p.e; const Bar& pb = T.B[(size_t)pv];
            int nextPv = n; for (size_t wj = j + 1; wj < T.W.size(); ++wj) { const Wave& q = T.W[wj];
                if (q.dir == p.dir && (q.tst || q.bkt || q.toi || q.tpoc || q.tlpoc) && q.e > pv) { nextPv = q.e; break; } }   // the next test pivot of the same side (this Rly's or a newer one's) owns its own R; an opposite Rly / Cob ends the look in oppRlyBy (1.87.0 review: no stop at a newer same-side Rly here)
            const bool ds = T.rrGate && T.rr.ds;   // (2.23.0)
            for (int q = pv; q < n && (ds || q <= pv + REV_LOOK) && q < nextPv && (r.cut < 0 || q <= r.cut); ++q) { const Bar& b = T.B[(size_t)q];   // (1.91.0 review) not past the limit
                if (ds && q > pv && !trigPivot(T, q, d, pv)) break;     // (2.23.0) a newer pivot
                if (q > pv && (up ? b.l < pb.l : b.h > pb.h)) break;    // traded past the pivot: the pullback went on
                if (q > pv && (up ? b.c < org : b.c > org)) break;      // closed past the origin
                if (oppRlyBy(T, d, pv, q)) break;
                // (2.8.0, Rassul 2026-12-18 10:01 CT "we will use this as a universal trigger. you can update the R after the pullback tests and anywhere
                // we use a trgger to use this trigger") THE R after every test (Tst / Tbo / Tor / Tpoc / TLpoc), every chart (3-minute, 3-hour, daily) = THE
                // UNIVERSAL TRIGGER on this test's pivot: RangeRLogic's R (1 expansion or 2 contraction, 3 colour, 4 pivot = this test pivot, 5 strong close).
                // It replaces the blue dot's 1.2x Thrust / PIC (Tst / Tbo / Tor), the close past P (Tpoc) and the close past the LPoc (TLpoc).
                // rrGate off (tests only) keeps the 1.87.0 - 1.92.0 rules without the Range R.
                bool hit = false;
                if (T.rrGate) hit = trigR(T, q, d, pv);
                else hit = p.tpoc ? (P > 0 && (up ? (b.c > b.o && b.l < pb.h && b.c > P + eps) : (b.c < b.o && b.h > pb.l && b.c < P - eps)))   // (1.88.0) after a Tpoc: the close past P
                                  : p.tlpoc ? (p.lp > 0 && (up ? (b.c > b.o && b.l < pb.h && b.c > p.lp + eps) : (b.c < b.o && b.h > pb.l && b.c < p.lp - eps)))   // (1.90.0) after a TLpoc: the close back past the LPoc
                                  : revCandle(T, q, pv, d);                                                                              // after a Tst / Tbo / Tor: the blue dot (1.2x)
                if (hit) { if (usedR.insert(q).second) p.rev = q; break; } } } }
}

// (1.3.0) the LIVE view the pane and the ZigZag draw: a copy of the engine with the forming bar walked as if closed, then the live tail
// split at its extreme - the wave to the extreme judged as if complete, the bars after it as the provisional opposite wave (its extreme
// = the most extreme bar since). Every wave the copy adds is live (repaints on the next tick); E itself (decided, recorded) is untouched.
// (2.12.6, Rassul 2026-12-19 09:25-09:3x CT, cob-filter-study.html "Candle it prints in") THE COB FILTER. The 30-minute and the 60-minute candles
// are built from the chart's candles (buckets by candle START, as hourDir; open = the first candle's open, close = the last one's close). For a
// Cob: the bucket of each holding its CONFIRMING candle (w.conf, the candle it prints on). +1 = drawn: at least one of the two has closed with
// the Cob (bullish green: close > open; bearish red); 0 = hidden: both closed and neither with it (a flat close does not count); -1 = not yet:
// none closed with it and one is still forming. A bucket has closed when its last candle is closed (index <= lastClosed) and a later candle
// exists or that candle ends the bucket (its END time = the bucket's end). Charts of 30 minutes or slower (the 3-hour, the daily): +1, no filter.
static const long long COB_HTF_A = 1800, COB_HTF_B = 3600;
// (2.12.8, Rassul 2026-12-19 13:29-13:37 CT) only the 60-MINUTE candle (COB_HTF_B) holding the confirming candle counts now: +1 = it closed with
// the Cob, 0 = it closed against it or flat, -1 = still forming. (2.12.6-2.12.7: the 30 OR the 60-minute candle.)
inline int cobHtf(const Engine& T, const Wave& w, int lastClosed) {
    const int n = (int)T.B.size(), per = T.perSec > 0 ? T.perSec : 180;
    if (per >= COB_HTF_A || T.htf()) return 1;
    if (w.conf < 0 || w.conf >= n) return -1;
    const long long P = COB_HTF_B, k = cobs::floorDiv(T.B[(size_t)w.conf].t - per, P);
    int a = w.conf, z = w.conf;
    while (a > 0 && cobs::floorDiv(T.B[(size_t)a - 1].t - per, P) == k) --a;
    while (z + 1 < n && cobs::floorDiv(T.B[(size_t)z + 1].t - per, P) == k) ++z;
    const bool closed = z <= lastClosed && (z + 1 < n || T.B[(size_t)z].t >= (k + 1) * P);
    if (!closed) return -1;
    const double o = T.B[(size_t)a].o, c = T.B[(size_t)z].c;
    return (std::isfinite(o) && std::isfinite(c) && (w.dir > 0 ? c > o : c < o)) ? 1 : 0;
}
// the view's Cobs that cobHtf (or the VWAP close, below) does not pass stop being Cobs (cobHid = true), and so does what hangs off them: the Fail / Lvp the engine's look of
// such a Cob put on its pullbacks (the look replayed as done() runs it: the next PB_MAX waves the other way, the first one through the origin
// fails) unless a drawn Cob's look put it there too; pbOf moves to a drawn Cob's look or -1. Runs before the Rly / tests pass (liveView), so the
// pullback tests, the R, the block profile, the lines and the Cob box never see a hidden Cob.
inline aln::Tl hrTimelineOf(const Engine& T);   // (2.13.0) defined with the hourly gate, below
inline bool hrShow(const aln::Tl& T, long long tEnd, int dir);
inline void cobHtfFilter(Engine& T, int lastClosed) {
    if (!T.cobHtfOn) return;
    const size_t nW = T.W.size(); std::vector<char> hid(nW, 0); bool any = false;
    // (10:2x, Rassul "I need to ensure I get enough signals so let's add the close above the session VWAP requirement but sometimes it's an earlier
    // bar in the wave that closes above the VWAP") + the Rly's VWAP rule (vwapClose: a candle of the wave after the origin, up to the pivot or the 2
    // candles after it, closes beyond the Session VWAP) - charts faster than 30 minutes (cobHtf's): 375 Cobs 18% Fail vs 146 without it 32%
    const int per = T.perSec > 0 ? T.perSec : 180; const bool fast = per < COB_HTF_A && !T.htf();
    aln::Tl hr; if (fast && COB_GATE_HR) hr = hrTimelineOf(T);   // (2.13.0) the hourly colours (the 3-minute chart's Rly / BO gate, worked out on this engine's candles)
    for (size_t k = 0; k < nW; ++k) { const Wave& w = T.W[k]; if (!w.cob) continue;
        const bool gateOk = (fast && COB_GATE_HR) ? (w.e >= 0 && w.e < (int)T.B.size() && hrShow(hr, T.B[(size_t)w.e].t, w.dir)) : cobHtf(T, w, lastClosed) == 1;   // (2.13.0) the hourly colour at the Cob's pivot (2.12.6 - 2.12.9: the 30 / 60-minute close)
        if (!gateOk || (fast && (!vwapClose(T, w) || !dailyOk(T, w.conf, w.dir)))) { hid[k] = 1; any = true; } }   // (2.17.8) + the daily chip its way when the wave was confirmed
    if (!any) return;
    const int nb = (int)T.B.size(); std::vector<char> fS(nW, 0), fH(nW, 0), lS(nW, 0), lH(nW, 0); std::vector<int> pS(nW, -1);
    for (size_t k = 0; k < nW; ++k) { const Wave& c = T.W[k]; if (!c.cob) continue; int m = 0;
        for (size_t j = k + 1; j < nW && m < PB_MAX; ++j) { const Wave& u = T.W[j]; if (u.dir == c.dir || u.e < 0 || u.e >= nb) continue;
            const double px = u.dir < 0 ? T.B[(size_t)u.e].l : T.B[(size_t)u.e].h;
            if (c.dir > 0 ? px < c.origin : px > c.origin) { (hid[k] ? fH : fS)[j] = 1; break; }
            if (!hid[k] && pS[j] < 0) pS[j] = (int)k;
            if (LVP_ON && u.dr > 0 && u.dr <= T.lvpDr + 1e-9) (hid[k] ? lH : lS)[j] = 1;
            ++m; } }
    for (size_t j = 0; j < nW; ++j) { Wave& u = T.W[j];
        if (fH[j] && !fS[j]) u.fail = false;
        if (lH[j] && !lS[j]) u.lvp = false;
        if (u.pbOf >= 0 && (size_t)u.pbOf < nW && hid[(size_t)u.pbOf]) u.pbOf = pS[j]; }
    for (size_t k = 0; k < nW; ++k) if (hid[k]) { T.W[k].cob = false; T.W[k].cobHid = true; }
}
inline Engine liveView(const Engine& E, const Bar* form) {
    Engine T = E; const size_t nW = E.W.size();
    if (form) T.addBar(*form);
    T.zzD = T.d != 0 ? T.d : E.zzD;   // (2.41.0) a view of a view keeps it
    const int n = (int)T.B.size();
    if (T.d != 0 && T.start >= 0 && T.ext > T.start && T.ext < n) {
        const int d = T.d, s = T.start, x = T.ext;
        Wave a; a.s = s; a.e = x; a.conf = n - 1; a.dir = d; T.done(a);
        if (x < n - 1) { int e2 = x + 1;
            for (int i = x + 2; i < n; ++i) if (d > 0 ? T.B[(size_t)i].l < T.B[(size_t)e2].l : T.B[(size_t)i].h > T.B[(size_t)e2].h) e2 = i;
            const double sz = d > 0 ? T.B[(size_t)x].h - T.B[(size_t)e2].l : T.B[(size_t)e2].h - T.B[(size_t)x].l;
            if (sz > 0) { Wave b; b.s = x; b.e = e2; b.conf = n - 1; b.dir = -d; T.done(b);
                Wave& lb = T.W.back(); lb.th = 0; lb.thRef = 0; lb.sot = false; lb.sotLv.clear(); } }   // (2.15.0) the counter wave of the live tail carries no thrust (as lsSOT)
    }
    for (size_t k = nW; k < T.W.size(); ++k) T.W[k].live = true;
    cobHtfFilter(T, form ? (int)T.B.size() - 2 : (int)T.B.size() - 1);   // (2.12.6) the Cob filter: before the Rly / tests pass
    if (RLY_ON) { for (Wave& w0 : T.W) w0.ret = -1; for (size_t k = 0; k < T.W.size(); ++k) { T.W[k].rly = rlyOf(T, k) && vwapClose(T, T.W[k]); T.W[k].rlyE = RLYE_ON && !T.W[k].rly && !T.W[k].cob && rlyEasyOf(T, k); }   // (2.70.0) + the easier one
        auto marks = [&T]() { markPb(T); markTst(T); markBkt(T); markTpoc(T); markTLpoc(T); markTgPoc(T); markToi(T); markLimit(T); markDeeper(T); markRev(T); };
        for (Wave& w0 : T.W) { w0.bko = false; w0.cbo = false; w0.bkoBar = -1; w0.bkoLvl = 0; w0.bkoT = 0; }
        marks();   // (1.13.0) the Rly / Cob tests
        // (2.0.3) the BO / BD waves' tests: a 2nd pass on a COPY with them as parents; only what the 2nd pass adds comes back - the tests of the
        // pullbacks the 1st pass left untested (+ their R / retracement, and bkoT = the breakout candle they test) and the BO / BD parents' marks
        // and limit cut. Everything the 1st pass decided (Rly / Cob tests, R, cut, TLpoc candidates, TgPoc) stays exactly as it was (review M2).
        {   Engine T2 = T; const bool bk = markBko(T2, E); T.brk = T2.brk; T.brkSw = T2.brkSw; if (bk) {
                std::swap(T, T2); for (Wave& w0 : T.W) w0.ret = -1; marks(); std::swap(T, T2);   // T2 = the 2nd pass
                for (size_t j = 0; j < T.W.size() && j < T2.W.size(); ++j) { Wave& w = T.W[j]; const Wave& q = T2.W[j];
                    if (q.bko) { w.bko = true; w.cbo = q.cbo; w.bkoBar = q.bkoBar; w.bkoLvl = q.bkoLvl; w.cut = q.cut; }   // (2.13.0) + cbo
                    const bool was = w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi || w.rev >= 0;
                    if (was || !(q.tst || q.bkt || q.toi || q.tpoc || q.tlpoc || q.rev >= 0)) continue;
                    w.tst = q.tst; w.bkt = q.bkt; w.toi = q.toi; w.rev = q.rev; w.ret = q.ret;
                    w.tpoc = q.tpoc; w.tlpoc = q.tlpoc; w.lp = q.lp; w.tpx = q.tpx;   // (2.3.1) a BO / BD wave's Tpoc / TLpoc (and its R above)
                    for (size_t k = j; k-- > 0;) { const Wave& r = T2.W[k]; if (r.dir == w.dir) continue; if (r.rly || r.cob) break; if (r.bko) { w.bkoT = T.B[(size_t)r.bkoBar].t; break; } } } } } }   // (1.13.0) + Rev   // (1.5.0) + Pb   // (1.4.0) the Rly mark (live waves too: repaints)
    T.rotD = E.d != 0 ? E.d : E.rotD; T.rotS = E.d != 0 ? E.start : E.rotS;   // (2.0.4) the confirmed 3-bar rotation, for rotAt (the 3-MA colour); (review L2) a view of a view keeps it
    T.d = 0;   // every wave is in W now: no separate live leg / block
    return T;
}

// ---- drawing: SDK-free primitives ------------------------------------------------------------------------------------------------------------
struct Prim { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; bool dash = false; int bar = -1; bool thin = false; bool plain = false; bool ctr = false; bool sub2 = false; bool tr = false; bool sm = false; bool brk = false; bool it = false; /* (2.70.0) bold italic */ bool ex = false; /* (2.69.0) of a wave that is here by its size only: its words get their place last (clearWords) */ };   // (2.0.8) tr = a translucent fill (the candles show through), sm = the box ratio in the small bold font (8 pt)   // (1.23.0) small = the 2nd line of a badge (B thrust, Cob level), a smaller font than the badge name   // (1.23.0) ctr = a badge text, centred in its box (x0..x1 = the box)   // (1.8.0) plain = drawn in the regular (not bold) font   // (1.7.0) thin = a 1 px line (the Rly test lines)   // (1.5.0) bar = the pivot bar a ZigZag label / badge belongs to (published so other marks keep clear), -1 = none   // k 0 fill, 1 text (bold 10), 2 line
struct View { int l = 0, t = 0, r = 800, b = 150, first = 0, last = 0, bw = 8; std::function<double(int)> X; std::function<double(double)> Y; std::function<int(const std::string&)> textW; int textH = 14; int lastX = 100000; bool htf = false;   /* (1.80.0) a 3-hour+ chart: compact block boxes, key-level lines */
    std::vector<Prim> keep;
    std::vector<Prim> avoid;   // (2.15.3) boxes the pivots' ratio / badge stacks keep off (the Event Calendar); a badge with no room beside it either is drawn as before, never dropped for them
    std::function<std::string(int, bool)> of;
    std::function<bool(long long, int)> gate;
    std::function<std::string(long long, int)> bsLv;   // (2.50.0) the level a Buy / Sell badge came off (trigger candle END time, +1 / -1): "" = none, no badge; not set = the badge without a level (2.37.0)
    std::function<bool(long long, int)> gateC; };   // (2.0.4) the Cob gate (the daily colour alone): a Cob and everything that hangs off it; empty = gate   // (2.0.0) the rotations-in-sync gate: gate(candle END time, +1 bullish / -1 bearish) false = the signal is not drawn; empty = no gate   // (1.47.0) the host's order-flow letters of a bar for a bullish (true) / bearish turn: footprint A E T D + the nightly's K P I H B   // (1.5.0) pixel boxes other indicators already drew (SignalBoard L / Z / K): our labels and badges go past them
static const unsigned C_STP = 0x00FACC15;   // (1.44.0) the Stp badge yellow
static const bool SHOW_STP = false;    // (1.96.0, Rassul 2026-12-14 10:37 CT "remove these stp badges") the Stp badge at the Rly / Cob origin is not drawn
#ifndef SWC_CHIP_ZZ
#define SWC_CHIP_ZZ 1      // t_leg2180.cpp sets 0: it tests the rules of 2.18.0 - 2.40.0
#endif
#ifndef SWC_CHIP_NEG
#define SWC_CHIP_NEG 1
#endif
// (2.47.0, Rassul 2026-12-28 14:03 CT "the close below a prior day would only count if it was a completed close because today we can dip below the low of the prior day only to bounce above it") only a FINISHED candle's close makes or
// ends the dash, on all three chips; the running candle's price does not (until 2.46.0 its last closed 3-minute close did). Its high / low still move the ZigZag itself
#ifndef SWC_NEG_LIVE
#define SWC_NEG_LIVE 0
#endif
static const bool NEG_LIVE = SWC_NEG_LIVE != 0;
static const bool CHIP_NEG = SWC_CHIP_NEG != 0;   // (2.45.0, Rassul 2026-12-28 11:12 CT) an up chip with a close under the prior candle's low = "-" until a close over the prior candle's high; down = the mirror; all three chips
static const bool CHIP_ZZ = SWC_CHIP_ZZ != 0;   // (2.41.0, Rassul 2026-12-28 09:15 CT "no other rules,  either the zigzag is up or dn") a chip = the ZigZag's direction, the forming candle's high / low in it; the rules at legOf are not used
static const unsigned C_MA_GREY = 0x009CA3AF;
static const unsigned C_RLY = 0x003B82F6;   // (1.4.0) the Rly blue (as his HHRly mark)
static const unsigned C_TGT = 0x004A8CFF;   // (2.28.0) the target lines' blue
static const unsigned C_TLPOC = 0x00A78BFA;   // (1.90.0) the TLpoc purple (the Liquidity column's LPoc violet)
static const unsigned C_UP = 0x0022C55E, C_UP_MID = 0x0015803D, C_UP_DIM = 0x0014532D, C_DN = 0x00EF4444, C_DN_MID = 0x00B91C1C, C_DN_DIM = 0x007F1D1D,
                      C_TXT = 0x00E5E7EB, C_GREY = 0x006B7280, C_HEAD = 0x009A9A9A;
// (2.12.6, Rassul 2026-12-19 09:36 CT "i like this idea , build it , but include the wick and a faint white line representing the poc of the cande
// too" - cob-filter-study.html) THE 30-MINUTE CANDLES behind the 3-minute ones: every 30-minute bucket on screen (buckets as cobHtf) gets a
// translucent body (open..close: the dim green up / dim red down; at least 1 px), a translucent white 2 px wick at its middle (the high to the body, the body to the low - never through it), and a 1 px
// white line (solid, 09:52) at its POC = the price with the most volume in its candles (poc[bucket], summed by the host from IRT's volume at price; none
// yet = no line). The forming bucket is drawn as it stands. Charts faster than 30 minutes that divide it only (not the 3-hour / daily).
static const unsigned C_H30_UP = 0x000E311E, C_H30_DN = 0x00401518, C_H30_WICK = 0x00C9CED6, C_H30_POC = 0x00FFFEFE;   // (2.66.2, 12-31 05:40 "make it white") was 0x888D94   // (2.66.1, 21:48 "slightly more visible") were 0x092013, 0x2B0E0F, 0x3E4248   // (2.65.0, 17:55 "make the white line more subtle and make the candle background less noticable") about a third of the brightness; were C_UP_DIM, C_DN_DIM, 0x00FFFFFF, 0x00FFFEFE   // (09:44 "make the wich white") the wick white (translucent); (09:52 "make the poc of the candle whichte") the POC line solid white (0xFFFEFE: told apart from the wick in the draw list)
inline long long hrOff(long long P);   // below: the 4-hour candles start at 5 PM, 9 PM, 1 AM ... (3600 past a multiple of 4 hours); 30 and 60 minutes on the clock (0)
static const long long DAY_P = 86400;   // (2.68.0) the daily candles behind the 4-hour chart: a day = the session from 5 PM (a candle belongs to the session it starts in; IRT stamps a candle's end, the last one of a day 4 PM)
inline long long h30Key(long long t, int per, long long P = COB_HTF_A) { return cobs::floorDiv(t - per - (P == DAY_P ? 17 * 3600 : hrOff(P)), P); }   // (2.12.7) P = the candle period (30 or 60 minutes; (2.65.0) or 4 hours)
inline int hrCandle(const Engine& E, int i) {
    const int n = (int)E.B.size(), per = E.perSec > 0 ? E.perSec : 180; if (i < 0 || i >= n || per >= COB_HTF_B) return 0;
    const long long k = h30Key(E.B[(size_t)i].t, per, COB_HTF_B); int a = i; while (a > 0 && h30Key(E.B[(size_t)a - 1].t, per, COB_HTF_B) == k) --a;
    const double o = E.B[(size_t)a].o, c = E.B[(size_t)i].c; if (!std::isfinite(o) || !std::isfinite(c)) return 0; return c >= o ? 1 : -1; }
inline bool h30Chart(const Engine& D, long long P = COB_HTF_A) { const int per = D.perSec > 0 ? D.perSec : 180; return D.htf() ? P == DAY_P && per >= 10800 && per < P && P % per == 0 : per < P && P % per == 0; }   // (2.68.0) the HTF chart (3- or 4-hour candles): the daily ones only
// (2.12.7, Rassul 2026-12-19 11:11 CT "having an hourly option for the 3 min chart backgrond instead of 30 min") P = 1800 (30-min) or 3600 (60-min)
// (2.66.2, Rassul 2026-12-31 05:54 CT, of 14 mockups: "the current style i have with glowing edges", "the current style but make the [wick] more prominant") the body's edge and the glow from it into the body: rings of `n` px, each a share of the edge's colour
static const unsigned C_H30_EUP = 0x002FBF6B, C_H30_EDN = 0x00E05252;
struct H30Ring { int n, pct; }; static const H30Ring H30_RING[6] = { { 2, 100 }, { 2, 46 }, { 2, 33 }, { 2, 21 }, { 2, 12 }, { 2, 5 } };
inline unsigned h30Mix(unsigned a, unsigned b, int pct) { unsigned o = 0; for (int s = 0; s <= 16; s += 8) { const int x = (int)((a >> s) & 255), y = (int)((b >> s) & 255); o |= (unsigned)((x * (100 - pct) + y * pct + 50) / 100) << s; } return o; }
inline bool h30Is(unsigned col) { if (col == C_H30_UP || col == C_H30_DN) return true; for (const H30Ring& r : H30_RING) if (col == h30Mix(C_H30_UP, C_H30_EUP, r.pct) || col == h30Mix(C_H30_DN, C_H30_EDN, r.pct)) return true; return false; }   // a body's colour (tests)
inline int h30Half(int bw) { return bw >= 6 ? 2 : bw >= 4 ? 1 : 0; }   // half of IRT's candle body: 5 px at 6 to 30 px a candle (measured on his charts)
static const bool H30_POC_RUN = false;   // (2.66.2, Rassul 2026-12-31 05:40 CT "dont extend it") true = a candle's POC runs on through the candle after it (2.65.0 - 2.66.1)
static const bool H30_POC_ON = true;   // (2.65.0, Rassul 2026-12-30 17:52 CT "in the hourly candle have the hourly poc for it also") drawn again; was false: (2.12.9, Rassul 2026-12-19 13:50 CT "get rid of the poc line") the background candles' POC line is not drawn (and its volume at price not read)
inline std::vector<Prim> h30Layout(const Engine& D, const View& v, const std::map<long long, double>& poc, long long P = COB_HTF_A) {
    std::vector<Prim> out; const int n = (int)D.B.size(), per = D.perSec > 0 ? D.perSec : 180;
    if (n == 0 || !h30Chart(D, P) || !v.X || !v.Y) return out;
    const int f = std::max(0, v.first), l = std::min(n - 1, v.last); if (l < f) return out;
    int a = f; while (a > 0 && h30Key(D.B[(size_t)a - 1].t, per, P) == h30Key(D.B[(size_t)a].t, per, P)) --a;   // the first bucket from its first candle
    const double tol = D.tick > 0 ? D.tick / 2 : 1e-9; double bh = 1e18, bl = 0;   // the high / low of the candle before (the first one on the screen: not asked)
    // (2.65.0) a POC line over the candles i .. z: IRT draws the plugin over the candles, so it leaves out the body (a wick: its pixel) of every candle it meets and lies behind them (their own POC dashes are drawn over it)
    const auto line = [&](double px, int i, int z, int xs, int x1) { const int y = (int)std::lround(v.Y(px)), hb = v.bw >= 12 ? 3 : std::max(1, h30Half(v.bw));
        const auto seg = [&](int xa, int xb) { xb = std::min(xb, x1); if (xb < xa) return; Prim pl; pl.k = 0; pl.tr = false; pl.col = C_H30_POC; pl.x0 = xa; pl.x1 = xb; pl.y0 = pl.y1 = y; out.push_back(pl); };
        for (int j = i; j <= z; ++j) { const Bar& b = D.B[(size_t)j]; if (!std::isfinite(b.o) || !std::isfinite(b.c)) continue; if (!(b.h >= b.l) || y < (int)std::lround(v.Y(b.h)) || y > (int)std::lround(v.Y(b.l))) continue;
            const int yt = (int)std::lround(v.Y(std::max(b.o, b.c))), yb = (int)std::lround(v.Y(std::min(b.o, b.c))), hw = y >= yt && y <= yb ? hb : 0, xm2 = (int)std::lround(v.X(j)); seg(xs, xm2 - hw - 1); xs = std::max(xs, xm2 + hw + 1); }   // (review) a wick: its own pixel
        seg(xs, x1); };
    for (int i = a; i <= l;) {
        const long long k = h30Key(D.B[(size_t)i].t, per, P); int z = i; double h = D.B[(size_t)i].h, lo = D.B[(size_t)i].l;
        while (z + 1 < n && h30Key(D.B[(size_t)z + 1].t, per, P) == k) { ++z; h = std::max(h, D.B[(size_t)z].h); lo = std::min(lo, D.B[(size_t)z].l); }
        const double o = D.B[(size_t)i].o, c = D.B[(size_t)z].c;
        if (std::isfinite(o) && std::isfinite(c) && std::isfinite(h) && std::isfinite(lo) && h >= lo && h > 0) {
            const int x0 = (int)std::lround(v.X(i)) - v.bw / 2 + 1, x1 = (int)std::lround(v.X(z)) + (v.bw - 1) / 2 - 1;
            if (x1 > x0) {
                const bool up = c >= o; const int xm = (x0 + x1) / 2;
                const size_t f0 = out.size(); const auto put = [&](int ax, int ay, int bx, int by, unsigned col) { if (bx < ax || by < ay) return; Prim q; q.k = 0; q.tr = true; q.col = col; q.x0 = ax; q.x1 = bx; q.y0 = ay; q.y1 = by; out.push_back(q); };
                const int y0 = (int)std::lround(v.Y(std::max(o, c))), y1 = std::max(y0 + 2, (int)std::lround(v.Y(std::min(o, c)))); const unsigned cb0 = up ? C_H30_UP : C_H30_DN, ce = up ? C_H30_EUP : C_H30_EDN;   // (2.66.2) at least 3 px: an hour that closes at its open is its two edges
                int a0 = 0; bool full = false;   // the rings from the edge in: no pixel twice (IRT's see-through box is an XOR) and none 1 px thin (review: a 1 px XOR box could be its own outline twice = nothing)
                for (const H30Ring& r : H30_RING) { const int m = r.n, cl = h30Mix(cb0, ce, r.pct), xa = x0 + a0, xb = x1 - a0, ya = y0 + a0, yb = y1 - a0; if (xb < xa || yb < ya) { full = true; break; }
                    if (yb - ya + 1 <= 2 * m + 1 || xb - xa + 1 <= 2 * m + 1) { put(xa, ya, xb, yb, (unsigned)cl); full = true; break; }
                    put(xa, ya, xb, ya + m - 1, (unsigned)cl); put(xa, yb - m + 1, xb, yb, (unsigned)cl); put(xa, ya + m, xa + m - 1, yb - m, (unsigned)cl); put(xb - m + 1, ya + m, xb, yb - m, (unsigned)cl); a0 += m; }
                if (!full) put(x0 + a0, y0 + a0, x1 - a0, y1 - a0, cb0);
                // (09:51 "why is the wick through the candle ?") the wicks stop at the body: the high down to its top, its bottom down to the low
                put(xm - 1, (int)std::lround(v.Y(h)), xm + 1, y0 - 1, C_H30_WICK); put(xm - 1, y1 + 1, xm + 1, (int)std::lround(v.Y(lo)), C_H30_WICK);
                // (2.66.2) every 3-minute candle on the screen painted once more with what lies on it: the second XOR gives the candle its own colour back
                {   const size_t f1 = out.size(); const int hb = h30Half(v.bw);
                    for (int j = std::max(i, f); j <= std::min(z, l); ++j) { const Bar& b = D.B[(size_t)j]; if (!std::isfinite(b.o) || !std::isfinite(b.c) || !(b.h >= b.l)) continue; const int cx = (int)std::lround(v.X(j)), ct = (int)std::lround(v.Y(std::max(b.o, b.c))), cb = (int)std::lround(v.Y(std::min(b.o, b.c))), ch = (int)std::lround(v.Y(b.h)), cl = (int)std::lround(v.Y(b.l));
                        const int R3[3][4] = { { cx - hb, ct, cx + hb, cb }, { cx, ch, cx, ct - 1 }, { cx, cb + 1, cx, cl } };
                        for (const auto& r : R3) for (size_t q = f0; q < f1; ++q) { Prim c2 = out[q]; c2.x0 = std::max(c2.x0, r[0]); c2.y0 = std::max(c2.y0, r[1]); c2.x1 = std::min(c2.x1, r[2]); c2.y1 = std::min(c2.y1, r[3]); if (c2.x1 < c2.x0 || c2.y1 < c2.y0) continue; c2.bar = j; out.push_back(c2); } } }
                const auto it = poc.find(k);
                if (H30_POC_ON && it != poc.end() && std::isfinite(it->second) && it->second >= lo - tol && it->second <= h + tol) {   // (review) half a tick: IRT's candle prices are floats
                    line(it->second, i, z, x0 + 2, x1 - 2); }   // (2.66.2) between the edges
                // (2.65.0, 18:10 "extend the prior bar poc for the current bar", 18:26 "in the first mockup it isnt extending the line") every candle's POC runs on through the candle after it
                if (H30_POC_ON && H30_POC_RUN && i > 0) { const auto ip = poc.find(h30Key(D.B[(size_t)i - 1].t, per, P));
                    if (ip != poc.end() && std::isfinite(ip->second) && ip->second >= bl - tol && ip->second <= bh + tol) line(ip->second, i, z, x0 - 2, x1); } } }
        bh = h; bl = lo; i = z + 1; }
    return out;
}
// (2.65.0, Rassul 2026-12-30 18:33 CT "make sure this shading doesn't conflickt with the other shading from the options etc.") IRT mixes two see-through fills into a third colour (put support's green over a red hour
// = olive), so the background candles leave out what others shade: `zones` (the PS / CR zones, the 4-hour LPoc band, the block profile's highlighted boxes) from the bodies and wicks, `boxes` (the options columns, the HOD / LOD
// box, the RS box, the calendar) from everything; nothing left of xl or right of xr. Pixels inclusive
inline std::vector<Prim> h30Cut(const std::vector<Prim>& V, const std::vector<Prim>& boxes, const std::vector<Prim>& zones, int xl, int xr) {
    std::vector<Prim> out, a, b; const auto take = [&](const Prim& z) { if (z.x1 < z.x0 || z.y1 < z.y0) return; b.clear();
        for (const Prim& p : a) { if (p.x1 < z.x0 || p.x0 > z.x1 || p.y1 < z.y0 || p.y0 > z.y1) { b.push_back(p); continue; }
            Prim q = p; if (p.y0 < z.y0) { q.y1 = z.y0 - 1; b.push_back(q); } q = p; if (p.y1 > z.y1) { q.y0 = z.y1 + 1; b.push_back(q); }
            q = p; q.y0 = std::max(p.y0, z.y0); q.y1 = std::min(p.y1, z.y1); Prim s = q; if (p.x0 < z.x0) { s.x1 = z.x0 - 1; b.push_back(s); } s = q; if (p.x1 > z.x1) { s.x0 = z.x1 + 1; b.push_back(s); } }
        a.swap(b); };
    for (const Prim& p : V) { Prim q = p; q.x0 = std::max(p.x0, xl); q.x1 = std::min(p.x1, xr); if (q.x1 < q.x0) continue; a.assign(1, q); for (const Prim& z : boxes) take(z); if (p.col != C_H30_POC) for (const Prim& z : zones) take(z); out.insert(out.end(), a.begin(), a.end()); }
    return out;
}

inline int brokeRank(const std::string& n);   // (1.69.8) defined with rlyBroke
inline int brokeSide(const std::string& n);
// (1.69.8) the ONE level a Cob names: its swept KEY level by ON > London > Asia > day > week (a bearish Cob swept a high) ("R1/ONH/PDH/LonHI" -> ONH),
// else the first swept level (S1 / R1 ...)
inline std::string cobKey(const Wave& w) {
    std::string best, first; int br = 1000; size_t a = 0;
    while (a <= w.lv.size()) { size_t b = w.lv.find('/', a); if (b == std::string::npos) b = w.lv.size(); const std::string t = w.lv.substr(a, b - a); a = b + 1;
        if (t.empty()) continue; if (first.empty()) first = t;
        const int rk = brokeRank(t); if (rk < 14 && brokeSide(t) != w.dir && rk < br) { br = rk; best = t; } }
    return best.empty() ? first : best;
}
inline std::string Engine::sotKey(const std::string& lv, bool down) {   // (2.15.0) as cobKey: a low names a low, a high a high; PHL / PHH read PhrL / PhrH
    Wave w; w.lv = lv; w.dir = down ? 1 : -1; const std::string k = cobKey(w); return k == "PHL" ? std::string("PhrL") : k == "PHH" ? std::string("PhrH") : k; }
inline std::string cobText(const Wave& w) { return (w.cobT ? "Cob? " : "Cob ") + cobKey(w); }   /* (2.13.4) "Cob?" from a test */   // (1.69.8) the key level (was the first swept level)   // "Cob S1": the first swept level (3-hour before key levels)
inline bool hits(const Prim& a, const Prim& b) { return a.x0 < b.x1 + 2 && b.x0 < a.x1 + 2 && a.y0 < b.y1 && b.y0 < a.y1; }

// (1.2.0) a wave's volume against NORMAL FOR ITS TIME OF DAY: the sum of its bars' volume / the sum of each bar's normal, where a bar's
// normal is the median volume of the bars in the same half hour on the sessions before (bars older than one session). It does not jump at
// the open or fade overnight, as a ratio against the waves just before would (replay 2026-11-30: that gave 20x+ at every open). It is
// only the size test of a BREAK - it is not printed, the Wave Volume pane shows the volume.
struct VolNorm { double m[48]; bool ok[48]; };
inline VolNorm volNorm(const Engine& E) {
    VolNorm N; for (int k = 0; k < 48; ++k) { N.m[k] = 0; N.ok[k] = false; }
    const int n = (int)E.B.size(), lim = n - 460; if (lim < 960) return N;
    std::vector<double> by[48];
    for (int i = 0; i < lim; ++i) { const long long t = E.B[(size_t)i].t - 1; const int k = (int)((((t % 86400) + 86400) % 86400) / 1800); if (E.B[(size_t)i].v > 0) by[k].push_back(E.B[(size_t)i].v); }
    for (int k = 0; k < 48; ++k) if (by[k].size() >= 5) { std::sort(by[k].begin(), by[k].end()); N.m[k] = by[k][by[k].size() / 2]; N.ok[k] = N.m[k] > 0; }
    return N;
}
inline double waveRel(const Engine& E, const VolNorm& N, int s, int e, const Bar* form) {
    double t = 0, nm = 0; const int n = (int)E.B.size();
    for (int i = std::max(0, s + 1); i <= e; ++i) { const Bar* b = i < n ? &E.B[(size_t)i] : form; if (!b) continue;
        const long long tt = b->t - 1; const int k = (int)((((tt % 86400) + 86400) % 86400) / 1800); if (!N.ok[k]) continue; t += b->v; nm += N.m[k]; }
    return nm > 0 ? t / nm : 0.0;
}
struct Story { std::vector<wvs::PW> w; std::vector<wvs::Lv> lv; double unit = 0; wvs::Trend tr; wvs::Ev ev; };
// the last waves with their distance and volume ratios, the wave in progress last, the key levels known now (regular hours), the read
inline Story story(const Engine& E, const Bar* form) {
    Story S; const int n = (int)E.B.size(); if (n < 2) return S;
    const size_t nW = E.W.size(), from = nW > 40 ? nW - 40 : 0;
    (void)from; const VolNorm N = volNorm(E);
    const double lastC = form ? form->c : E.B.back().c;
    const size_t a0 = nW > 12 ? nW - 12 : 0;
    for (size_t k = a0; k < nW; ++k) { const Wave& w = E.W[k]; if (w.e < 0 || w.e >= n || w.s < 0) continue;
        wvs::PW q; q.dir = w.dir; q.dr = w.dr; q.vx = waveRel(E, N, w.s, w.e, nullptr); q.origin = w.origin; q.ext = w.dir > 0 ? E.B[(size_t)w.e].h : E.B[(size_t)w.e].l;
        q.close = w.conf >= 0 && w.conf < n ? E.B[(size_t)w.conf].c : lastC; q.t = E.B[(size_t)w.e].t; S.w.push_back(q); }
    const Live lw = liveWave(E, form);
    if (lw.ok && lw.dr > 0) { wvs::PW q; q.dir = lw.dir; q.dr = lw.dr; q.vx = waveRel(E, N, lw.s, std::min(lw.e, n), form); q.origin = lw.dir > 0 ? E.B[(size_t)lw.s].l : E.B[(size_t)lw.s].h; q.ext = lw.ext;
        q.close = lastC; q.live = true; q.t = lw.e < n ? E.B[(size_t)lw.e].t : (form ? form->t : E.B.back().t); S.w.push_back(q); }
    else if (!S.w.empty()) S.w.back().close = lastC;   // no wave in progress: the newest close judges the last one
    if (S.w.empty()) return S;
    S.unit = E.avgPrev(S.w.back().dir, nW, S.w.back().live ? zzd::wavePart(E.partOf(lw.s), E.partAt(S.w.back().t)) : E.partW(E.W[nW - 1]));   // (2.22.0) the newest wave's session
    if (!E.cls.empty() && E.cls.back().kind == svl::RTH) { const std::map<long, std::map<std::string, double> >::const_iterator it = E.L.find(E.cls.back().sess);
        if (it != E.L.end()) for (const std::pair<const std::string, double>& x : it->second) if (std::isfinite(x.second) && x.second > 0) { wvs::Lv l; l.name = x.first; l.px = x.second; S.lv.push_back(l); } }
    std::vector<wvs::W> tw; for (const wvs::PW& q : S.w) { wvs::W x; x.dir = q.dir; x.x = E.tick > 0 ? std::fabs(q.ext - q.origin) / E.tick : 0.0; tw.push_back(x); }   // the Trend is on the distance itself, in ticks
    S.tr = wvs::trend(tw); S.ev = wvs::eventOf(S.w, S.lv, S.unit, E.tick);
    return S;
}
// the read, right of the last candle only (never over the blocks): the event line on top (a BREAK on a bar of its colour), the Trend line under it
inline void readLayout(const Engine& E, const View& v, const Bar* form, std::vector<Prim>& P) {
    const int x0 = v.lastX + 10, room = v.r - 4 - x0; if (v.lastX >= v.r || room < 60) return;
    const Story S = story(E, form); int y = v.t + 1; const int rh = v.textH + 1;
    auto put = [&](const std::string& s0, unsigned col, bool bar, unsigned barCol) { const std::string s = wvs::fit(s0, room - (bar ? 6 : 0), v.textW); if (s.empty() || y + v.textH > v.b) return;
        const int w = v.textW(s);
        if (bar) { Prim f; f.k = 0; f.x0 = x0 - 3; f.x1 = x0 + w + 3; f.y0 = y; f.y1 = y + v.textH; f.col = barCol; P.push_back(f); }
        Prim p; p.k = 1; p.s = s; p.col = col; p.x0 = x0; p.x1 = x0 + w; p.y0 = y; p.y1 = y + v.textH; P.push_back(p); y += rh; };
    // (Rassul 07:37 CT "the break line should be on top , below that there should be trend line") row 1 = the event (a BREAK on its bar), row 2 = the Trend; the rows are fixed so the Trend never jumps
    if (S.ev.kind == 1) put(S.ev.text, 0x00FFFFFF, true, S.ev.side > 0 ? C_UP_MID : C_DN_MID);
    else if (S.ev.kind > 0) put(S.ev.text, C_TXT, false, 0);
    y = v.t + 1 + rh;
    if (S.tr.ok) put(wvs::trendText(S.tr, 1), S.tr.side > 0 ? C_UP : S.tr.side < 0 ? C_DN : C_TXT, false, 0);
}

// the pane: one block per completed wave (up from zero, the wave's colour), the 1.8 / 0.7 lines, the tags. Nothing but the read right of the last bar.
inline std::vector<Prim> paneLayout(const Engine& E, const View& v, const Bar* form = nullptr, const Engine* view = nullptr) {
    std::vector<Prim> P; if (!v.X || !v.textW || v.b - v.t < 40) return P;
    Engine own; if (!view) { own = liveView(E, form); view = &own; } const Engine& D = *view;   // (1.3.0) the live view: provisional waves included
    const int top = v.t + 2 * v.textH + 6, bot = v.b - 1, right = std::min(v.r, v.lastX);
    const Live lw = liveWave(D, nullptr);   // (1.3.0) D has no separate live wave (d = 0): every wave is a block
    // (1.69.4, Rassul 2026-12-08 05:27 CT "it was supressing the disance bars") the top = the biggest wave on screen + 10% (at least 1.0x,
    // at most 8.0x); it was at least 4.0x so the 1.8x Cob line fitted, which squashed a quiet night's 0.3-1.1x waves into the bottom quarter
    double cap = 0; for (const Wave& w : D.W) if (w.e >= v.first && w.s <= v.last && w.dr > cap) cap = w.dr;
    if (lw.ok && lw.dr > cap) cap = lw.dr;
    cap = std::max(1.0, std::min(cap * 1.1, 8.0));
    auto yOf = [&](double dr) { return bot - (int)std::lround(std::min(dr, cap) / cap * (double)(bot - top)); };
    std::vector<Prim> tx;   // texts placed so far (no overlaps: a text that would touch one already placed is not drawn)
    auto text = [&](int xc, int yTop, const std::string& s, unsigned col, bool centre) {
        const int w = v.textW(s); Prim p; p.k = 1; p.s = s; p.col = col; p.x0 = centre ? xc - w / 2 : xc; p.x1 = p.x0 + w; p.y0 = yTop; p.y1 = yTop + v.textH;
        if (p.x0 < v.l + 1) { p.x1 += v.l + 1 - p.x0; p.x0 = v.l + 1; }
        if (p.x1 > right - 1) { p.x0 -= p.x1 - (right - 1); p.x1 = right - 1; }
        if (p.x0 < v.l + 1 || p.y0 < v.t || p.y1 > v.b) return false;
        for (const Prim& q : tx) if (hits(p, q)) return false;
        tx.push_back(p); return true; };
    text(v.l + 4, v.t + 1, std::string("Price Wave v") + VERSION, C_HEAD, false);
    struct Blk { const Wave* w; int x0, x1, y; }; std::vector<Blk> blk;
    for (const Wave& w : D.W) {
        if (w.e < v.first || w.s + 1 > v.last || !(w.dr > 0)) continue;
        const bool tail = w.live && &w == &D.W.back();   // (1.3.0) the newest live wave runs to the newest bar, as Wave Volume's does
        const int a = std::max(w.s + 1, v.first), b2 = std::min(tail ? (int)D.B.size() - 1 : w.e, v.last); if (b2 < a) continue;
        int x0 = (int)std::lround(v.X(a)) - v.bw / 2, x1 = (int)std::lround(v.X(b2)) + (v.bw - 1) / 2;
        x0 = std::max(x0, v.l); x1 = std::min(x1, right - 1); if (x1 < x0) continue;
        const bool up = w.dir > 0, hot = w.cob || w.lvp, big = printedRatio(w.dr) >= E.cobDr - 1e-9;   // (2.22.0) as printed: a block that reads 1.8x is bright
        Prim p; p.k = 0; p.x0 = x0; p.x1 = x1; p.y0 = yOf(w.dr); p.y1 = bot;
        p.col = up ? (hot ? C_UP : big ? C_UP_MID : C_UP_DIM) : (hot ? C_DN : big ? C_DN_MID : C_DN_DIM);
        P.push_back(p); Blk k; k.w = &w; k.x0 = x0; k.x1 = x1; k.y = p.y0; blk.push_back(k);
    }
    int lvX = -1, lvY = 0;   // (1.0.5) the wave in progress: last pivot + 1 .. the newest bar on the chart
    if (lw.ok && lw.dr > 0) { const int a0 = std::max(lw.s + 1, v.first), b0 = std::min((int)D.B.size(), v.last);
        if (b0 >= a0) { int x0 = std::max((int)std::lround(v.X(a0)) - v.bw / 2, v.l), x1 = std::min((int)std::lround(v.X(b0)) + (v.bw - 1) / 2, right - 1);
            if (x1 >= x0) { Prim p; p.k = 0; p.x0 = x0; p.x1 = x1; p.y0 = yOf(lw.dr); p.y1 = bot; const bool big = printedRatio(lw.dr) >= E.cobDr - 1e-9;
                p.col = lw.dir > 0 ? (big ? C_UP_MID : C_UP_DIM) : (big ? C_DN_MID : C_DN_DIM); P.push_back(p); lvX = (x0 + x1) / 2; lvY = p.y0; } } }
    {   // (1.69.2, Rassul 2026-12-08 05:14 CT "remove that lower line that is just above the bars") no Cob ratio line any more
      if (LVP_ON || PB_ON) { Prim c; c.k = 2; c.x0 = v.l; c.x1 = right - 1; c.y0 = c.y1 = yOf(LVP_ON ? E.lvpDr : PBR_DR); c.col = C_GREY; P.push_back(c); } }   // (1.66.0) no Pb: no Pb ratio line
    // tags first (Cob, Lvp, Fail), then the ratios of the waves that matter
    for (const Blk& k : blk) { const Wave& w = *k.w; const int xc = (k.x0 + k.x1) / 2;
        const long long te = w.e >= 0 && w.e < (int)D.B.size() ? D.B[(size_t)w.e].t : 0;   // (2.0.0 review M4) the tags of signals in sync only
        const auto& gC = v.gateC ? v.gateC : v.gate;   // (2.0.4) a Cob and its Lvp: the daily alone
        if (w.cob) { if (!v.gate || gC(te, w.dir)) text(xc, k.y - 2 * v.textH - 1, cobText(w), w.dir > 0 ? C_UP : C_DN, true); }
        else if (w.lvp) { long long tc = te; if (v.gate) { const int par = pullParent(D, (size_t)(k.w - &D.W[0])); if (par >= 0 && D.W[(size_t)par].cob && D.W[(size_t)par].e >= 0 && D.W[(size_t)par].e < (int)D.B.size()) tc = D.B[(size_t)D.W[(size_t)par].e].t; }   // (2.0.9 review H2) judged at its Cob: hidden with it
            if (!v.gate || gC(tc, -w.dir)) text(xc, k.y - 2 * v.textH - 1, "Lvp", C_TXT, true); }
        else if (w.fail) text(xc, k.y - 2 * v.textH - 1, "Fail", C_GREY, true); }
    for (int pass = 0; pass < 2; ++pass) for (const Blk& k : blk) { const Wave& w = *k.w;   // (1.0.4) every wave; the ones that matter first
        const bool key = w.cob || w.lvp || w.fail || w.pbOf >= 0 || printedRatio(w.dr) >= E.cobDr - 1e-9;
        if (key == (pass == 0)) text((k.x0 + k.x1) / 2, k.y - v.textH - 1, ratioText(w.dr, false, w.dir), key ? C_TXT : C_HEAD, true); }
    if (lvX >= 0) text(lvX, lvY - v.textH - 1, ratioText(lw.dr, false, lw.dir), C_TXT, true);
    P.insert(P.end(), tx.begin(), tx.end());
    readLayout(E, v, form, P);
    return P;
}

// the price chart: the ZigZag leg by leg in its colour, the ratio at every pivot (+ above an up pivot, - under a down pivot, as his RTL
// indicator plots it), the live leg dashed from the last pivot to the newest extreme (it moves until the 3-bar reversal confirms it).
// (1.47.0) S: a stop run - price traded past the given pivot price and a bar in [c0, c1] closed back through it (bull = a run under a low)
inline bool stopRunOver(const Engine& E, double piv, int r0, int r1, int c0, int c1, bool bull) {
    const int n = (int)E.B.size(); bool ran = false, back = false;
    for (int j = std::max(0, r0); j <= r1 && j < n; ++j) if (bull ? E.B[(size_t)j].l < piv : E.B[(size_t)j].h > piv) ran = true;
    for (int j = std::max(0, c0); j <= c1 && j < n; ++j) if (bull ? E.B[(size_t)j].c > piv : E.B[(size_t)j].c < piv) back = true;
    return ran && back;
}
// the pivot a turn at wave k's END would run: the end of the earlier wave with the same direction (k - 2)
inline bool priorSamePivot(const Engine& E, size_t k, double& px) {
    if (k < 2 || k >= E.W.size()) return false;
    const Wave& q = E.W[k - 2]; const Wave& w = E.W[k];
    if (q.dir != w.dir || q.e < 0 || q.e >= (int)E.B.size()) return false;
    px = q.dir > 0 ? E.B[(size_t)q.e].h : E.B[(size_t)q.e].l;
    return true;
}
// (1.63.0) a retracement as the badge shows it: 0.552 -> "55%", none -> ""
inline std::string retText(double r) { if (!(r >= 0) || r > 9.99) return std::string(); char b[16]; std::snprintf(b, sizeof b, "%d%%", (int)std::lround(r * 100.0)); return b; }
// a pullback wave k: "<bar before>\xB7<turn bar>"
inline std::string pullOf(const Engine& E, const View& v, size_t k) {
    const Wave& w = E.W[k]; const int e = w.e; if (e < 1 || e >= (int)E.B.size()) return std::string();
    const bool bull = w.dir < 0;   // a down pullback turns up
    std::string a = v.of ? v.of(e - 1, bull) : std::string(), b = v.of ? v.of(e, bull) : std::string();
    double piv = 0;
    if (priorSamePivot(E, k, piv)) { if (stopRunOver(E, piv, e - 2, e - 1, e - 1, e - 1, bull)) a += 'S'; else if (stopRunOver(E, piv, e - 1, e, e, e, bull)) b += 'S'; }
    return pof::pullLine(a, b);
}
// a Rly / Cob wave k: its origin (the wave before it ended there) - the bar before, the origin bar and the bar after, S first
inline std::string originOf(const Engine& E, const View& v, size_t k) {
    const Wave& w = E.W[k]; const int o = w.s; if (o < 1 || o + 1 >= (int)E.B.size()) return std::string();
    const bool bull = w.dir > 0; std::string all;
    if (v.of) for (int j = o - 1; j <= o + 1; ++j) all += v.of(j, bull);
    double piv = 0;
    if (k >= 1 && priorSamePivot(E, k - 1, piv) && stopRunOver(E, piv, o - 1, o + 1, o, o + 1, bull)) all += 'S';
    return pof::originLine(all);
}
// (1.64.0, Rassul 2026-12-07 10:45-10:46 CT "for the second line of the rly ... just show the level the Rly broke through, if any .. so it could
// be level, vol level, hourly high or low etc"): the ONE level the Rly wave broke - its origin on one side, a candle of the wave (after the origin, up
// to the pivot) CLOSING beyond it. Every level type is looked at: the key levels, the volume levels (VAH / VAL / DPoc / WPoc / Open), the prior
// clock hour's high / low at the pivot (PhrH / PhrL, from the bars) and the 3-hour R1 / R2 / S1 / S2; several = the first by the SR tile order
// (overnight, Asia / London, prior hour, daily, weekly, then volume levels, then 3-hour). "" = it broke no level.
// (1.64.0) a Rly needs a candle of its wave (after the origin, up to the pivot) closing beyond the Session VWAP: above it for a bullish Rly,
// below it for a bearish one (a bar with no VWAP yet does not count)
static const int VWAP_AFTER = 2;   // (1.64.1) candles after the Rly pivot whose close also counts
inline bool vwapClose(const Engine& T, const Wave& w, int last) {   // (2.79.0) last: no candle after it is looked at
    const int n = (int)T.B.size(); if ((int)T.VW.size() != n || w.s < 0 || w.e >= n) return false;
    // (1.64.1, Rassul 13:05 "sometimes the bar at the high doesn't close above the vwap but the bar 1 or 2 to the left or the right does so that
    // qualifies the rly"): the 2 candles AFTER the pivot count too (the candles before it are already in the wave)
    for (int i = w.s + 1; i <= std::min(std::min(n - 1, last), w.e + VWAP_AFTER); ++i) { const double v = T.VW[(size_t)i]; if (!(v > 0)) continue;
        if (w.dir > 0 ? T.B[(size_t)i].c > v : T.B[(size_t)i].c < v) return true; }
    return false;
}
// (1.69.5) the key levels first (index < KEY_N), then the prior hour, the volume levels, the 3-hour levels
static const int BROKE_KEY_N = 14;
inline int brokeRank(const std::string& n) {
    static const char* const ORD[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PDH", "PDL", "PFH", "PFL", "PWH", "PWL",
                                       "CWH", "CWL", "PhrH", "PhrL", "VAH", "VAL", "DPoc", "WPoc", "Open", "R1", "R2", "S1", "S2" };
    for (int i = 0; i < (int)(sizeof ORD / sizeof ORD[0]); ++i) if (n == ORD[i]) return i;
    return 99;
}
// (1.69.7) +1 = a high (ONH, LonHI, AsiaHI, PDH, PhrH, VAH, R1 ...), -1 = a low, 0 = either (DPoc, WPoc, Open)
inline int brokeSide(const std::string& n) {
    if (n == "R1" || n == "R2") return 1;
    if (n == "S1" || n == "S2") return -1;
    if (n.size() >= 2 && n.compare(n.size() - 2, 2, "HI") == 0) return 1;
    if (n.size() >= 2 && n.compare(n.size() - 2, 2, "LO") == 0) return -1;
    if (n == "DPoc" || n == "WPoc" || n == "Open") return 0;
    if (!n.empty() && n.back() == 'H') return 1;
    if (!n.empty() && n.back() == 'L') return -1;
    return 0;
}
inline std::string rlyBroke(const Engine& E, size_t k);
// (2.70.0, Rassul 2026-12-31 14:36 CT "similar the the original rly badge , mention the level") the easier Rly's second line: the level as the Rly's; none = the prior hour's high / low the wave traded past (rule 1a: a wick
// counts for this badge), else the last swing it went past (rule 3), as a BO / BD names it
inline std::string rlyEasyLv(const Engine& E, size_t k) {
    const std::string s = rlyBroke(E, k); if (!s.empty() || k >= E.W.size()) return s; const Wave& w = E.W[k]; if (w.s < 0 || w.e <= w.s || w.e >= (int)E.B.size() || w.dir == 0) return s;
    const auto hr = [&](int i) { return (E.B[(size_t)i].t - 1) / 3600; }; int i = w.e; for (const long long h = hr(i); i >= 0 && hr(i) == h; --i) {} if (i < 0) return "Swing";
    double was = w.dir > 0 ? -1e300 : 1e300; for (const long long h = hr(i); i >= 0 && hr(i) == h; --i) was = w.dir > 0 ? std::max(was, E.B[(size_t)i].h) : std::min(was, E.B[(size_t)i].l);
    const Bar& a = E.B[(size_t)w.s]; const Bar& b = E.B[(size_t)w.e]; return w.dir > 0 ? (a.l < was && b.h > was ? "PhrH" : "Swing") : (a.h > was && b.l < was ? "PhrL" : "Swing"); }
inline std::string rlyBroke(const Engine& E, size_t k) {
    if (k >= E.W.size()) return std::string();
    const Wave& w = E.W[k]; const int n = (int)E.B.size(); if (w.s < 0 || w.e <= w.s || w.e >= n) return std::string();
    const int d = w.dir; const double eps = E.tick * 0.25;
    const double o = d > 0 ? E.B[(size_t)w.s].l : E.B[(size_t)w.s].h;
    std::vector<std::pair<std::string, double> > cand;
    if ((int)E.cls.size() == n) { const std::map<long, std::map<std::string, double> >::const_iterator it = E.L.find(E.cls[(size_t)w.e].sess);
        if (it != E.L.end()) for (const auto& kv : it->second) { if (kv.first == "PHH" || kv.first == "PHL") continue; cand.push_back(kv); } }
    {   // the prior clock hour at the pivot (bar END times: the hour [H-1:00, H:00) = bars ending in (H-1:00, H:00])
        const long long h1 = cobs::floorDiv(E.B[(size_t)w.e].t - 1, 3600) * 3600, h0 = h1 - 3600; double hh = -1e300, ll = 1e300;
        for (int i = w.e; i >= 0 && E.B[(size_t)i].t > h0; --i) if (E.B[(size_t)i].t <= h1) { hh = std::max(hh, E.B[(size_t)i].h); ll = std::min(ll, E.B[(size_t)i].l); }
        if (hh > -1e299) { cand.push_back(std::make_pair(std::string("PhrH"), hh)); cand.push_back(std::make_pair(std::string("PhrL"), ll)); } }
    if ((int)E.hs.size() == n) { const cobs::HSnap& h = E.hs[(size_t)w.s];
        if (h.r1ok) cand.push_back(std::make_pair(std::string("R1"), h.r1));
        if (h.r2ok) cand.push_back(std::make_pair(std::string("R2"), h.r2));
        if (h.s1ok) cand.push_back(std::make_pair(std::string("S1"), h.s1));
        if (h.s2ok) cand.push_back(std::make_pair(std::string("S2"), h.s2)); }
    std::string best; int br = 1000;
    for (const auto& c : cand) { const double v = c.second; if (!std::isfinite(v)) continue;
        if (!(d > 0 ? o < v - eps : o > v + eps)) continue;   // the origin on the other side
        // (1.69.6) a level of a part of the session still running is not swept / broken in that part: ONH / ONL / LonHI / LonLO only by a candle
        // after the overnight session, AsiaHI / AsiaLO only by one from 2:00 CT on (London or later)
        const bool onLv = c.first == "ONH" || c.first == "ONL" || c.first == "LonHI" || c.first == "LonLO", asLv = c.first == "AsiaHI" || c.first == "AsiaLO";
        auto barOk = [&](int i) { if (!onLv && !asLv) return true; if ((int)E.cls.size() != n) return true; if (E.htf()) return E.lvOver(c.first, i); const svl::Cls& q = E.cls[(size_t)i];
            if (q.kind != svl::ON) return true; return asLv && q.startSec >= 2 * 3600 && q.startSec < 17 * 3600; };
        bool closed = false; for (int i = w.s + 1; i <= w.e; ++i) if (barOk(i) && (d > 0 ? E.B[(size_t)i].c > v + eps : E.B[(size_t)i].c < v - eps)) { closed = true; break; }
        const int rk = brokeRank(c.first);
        if (brokeSide(c.first) == -d) continue;   // (1.69.7) a bearish Rly names a low, a bullish one a high
        if (!closed) {   // (1.69.5) a key level counts when the wave only SWEPT it: a candle of the wave traded 1+ tick past it
            if (rk >= BROKE_KEY_N) continue;
            bool swept = false; for (int i = w.s + 1; i <= w.e; ++i) if (barOk(i) && (d > 0 ? E.B[(size_t)i].h >= v + E.tick - eps : E.B[(size_t)i].l <= v - E.tick + eps)) { swept = true; break; }
            if (!swept) continue; }
        if (rk < br) { br = rk; best = c.first; } }
    return best;
}
// (2.13.2, Rassul 2026-12-19 18:34 CT "the second line of the breakout or breakdown can mention the type of level and the current ratio that
// describes the size ratio can be moved to the third line") THE LEVEL A BO / BD CANDLE BROKE: the best-ranked key level (brokeRank: the session
// levels, then the prior clock hour PhrH / PhrL, the volume levels, R1 / R2 / S1 / S2) at or beyond the swing it closed through and inside its
// range (a BO: swing <= level < high; a BD: low < level <= swing; the close until 2.15.3), of its side (brokeSide); none = "Swing"
inline std::string brkLevel(const Engine& E, const BrkSig& g) {
    const int n = (int)E.B.size(), i = g.bar; if (i < 0 || i >= n || !(E.tick > 0)) return "Swing";
    const int d = g.dir; const double eps = E.tick * 0.25, c = d > 0 ? E.B[(size_t)i].h : E.B[(size_t)i].l;   // (2.16.0) the candle's high / low: a wick breaks it too (was the close)
    std::vector<std::pair<std::string, double> > cand;
    if ((int)E.cls.size() == n) { const std::map<std::string, double>* lv = E.lvAt(i);   // (2.16.0, review 4) the levels known at that candle: an overnight BO keeps its label at the open (was: the day session's list, which starts at 8:30)
        if (!lv && E.cls[(size_t)i].kind == svl::POST) { const std::map<long, std::map<std::string, double> >::const_iterator it = E.L.find(E.cls[(size_t)i].sess); if (it != E.L.end()) lv = &it->second; }
        if (lv) for (const auto& kv : *lv) { if (kv.first == "PHH" || kv.first == "PHL") continue; cand.push_back(kv); } }
    {   const long long h1 = cobs::floorDiv(E.B[(size_t)i].t - 1, 3600) * 3600, h0 = h1 - 3600; double hh = -1e300, ll = 1e300;   // the prior clock hour
        for (int j = i; j >= 0 && E.B[(size_t)j].t > h0; --j) if (E.B[(size_t)j].t <= h1) { hh = std::max(hh, E.B[(size_t)j].h); ll = std::min(ll, E.B[(size_t)j].l); }
        if (hh > -1e299) { cand.push_back(std::make_pair(std::string("PhrH"), hh)); cand.push_back(std::make_pair(std::string("PhrL"), ll)); } }
    if ((int)E.hs.size() == n) { const cobs::HSnap& h = E.hs[(size_t)i];
        if (h.r1ok) cand.push_back(std::make_pair(std::string("R1"), h.r1));
        if (h.r2ok) cand.push_back(std::make_pair(std::string("R2"), h.r2));
        if (h.s1ok) cand.push_back(std::make_pair(std::string("S1"), h.s1));
        if (h.s2ok) cand.push_back(std::make_pair(std::string("S2"), h.s2)); }
    std::string best; int br = 99;
    for (const auto& q : cand) { const double v = q.second; if (!std::isfinite(v) || !(v > 0)) continue;
        const int bs = brokeSide(q.first); if (bs != 0 && bs != d) continue;
        if (!(d > 0 ? (v >= g.piv - eps && v < c - eps) : (v <= g.piv + eps && v > c + eps))) continue;
        const int rk = brokeRank(q.first); if (rk < br) { br = rk; best = q.first; } }
    return best.empty() ? std::string("Swing") : best;
}
// the badge's line 2: a CBO / CBD names the key level swept at the turn, a BO / BD the level it broke (brkLevel), else "Swing" (2.13.3 - 2.15.3: the swept level first on every BO / BD)
inline std::string brkLabel(const Engine& E0, const BrkSig& g) { return g.cbo && !g.swept.empty() ? g.swept : brkLevel(E0, g); }
// (2.37.0) +1 Buy / -1 Sell / 0: candle i is a trigger (Engine::rr) and closed on its side of the Session VWAP as it stood at that close (0 = no VWAP yet)
// (2.64.0) the break square: a break candle (BO / BD, CBO / CBD) with at least 1.2 times the volume of the candle before it (the volume strip's own number and box): +1 / -1, 0 = none.
// 2.63.0: also a close on its side of the Session VWAP and a range of 1.2 average candles
inline int brkSq(const Engine& E, const BrkSig& g) {
    const int i = g.bar; if (!g.dir || i < 1 || i >= (int)E.B.size()) return 0; const RAcc a{ E.B, E.tick }; return rgr::boxed(rgr::volRatio(a, i)) ? g.dir : 0; }
// (2.79.0, Rassul 2027-01-01 19:42 CT "remove rule 7 and rule 6 or if there is a rally and there is a pullback that is 50% or more within the next 3 dnwaves that dont go below the rally low and none of the
// waves are bigger than the rally wave") A PULLBACK AFTER A RLY stands in for the VWAP side. Green trigger i (red the mirror), p = the pullback's low it came off (rr.pUp): one of the last BS_RLY_PULLS (3) up waves before p is a
// Rly (either kind) with p in its 1st, 2nd or 3rd down wave; p is 50% or more of the Rly down from its high; no candle since went under the Rly's low (at it is fine); none of those down waves, the one to p as well, is longer than the
// Rly. All of it as it stood at i's close: the Rly was confirmed by then and its hour was its way then (rlyBgAt). -1 = no such Rly, else its wave index
#ifndef SWC_BS_RLY
#define SWC_BS_RLY 1
#endif
#ifndef SWC_BS_HOUR
#define SWC_BS_HOUR 0      // 1 = 2.77.0 - 2.78.0: the hourly candle behind a trigger must be its way too
#endif
static const double BS_RLY_RET = 0.50; static const int BS_RLY_PULLS = 3;
inline int bsRly(const Engine& E, int i, int d) {
    const std::vector<int>& pv = d > 0 ? E.rr.pUp : E.rr.pDn; const int n = (int)E.B.size(); if (!SWC_BS_RLY || d == 0 || i < 0 || i >= n || i >= (int)pv.size()) return -1; const int p = pv[(size_t)i]; if (p < 1 || p > i) return -1;
    const auto lo = [&](int x) { return d > 0 ? E.B[(size_t)x].l : -E.B[(size_t)x].h; }; const auto hi = [&](int x) { return d > 0 ? E.B[(size_t)x].h : -E.B[(size_t)x].l; };   // turned over for a red one
    const double eps = E.tick > 0 ? 0.25 * E.tick : 1e-9; int j = (int)(std::upper_bound(E.W.begin(), E.W.end(), p - 1, [](int v, const Wave& w) { return v < w.s; }) - E.W.begin()) - 1;   // the wave that runs to p: the last one that starts before it
    if (j < 1 || E.W[(size_t)j].dir != -d || E.W[(size_t)j].e < p) return -1;
    double big = hi(E.W[(size_t)j].s) - lo(p), least = lo(p); int seen = i;   // big = the longest of the pullback waves so far, least = the lowest low after the Rly
    for (int k = j - 1, q = 1; k >= 0 && q <= BS_RLY_PULLS; k -= 2, ++q) { const Wave& r = E.W[(size_t)k]; if (r.dir != d || r.s < 0 || r.e <= r.s || r.e >= p) return -1;
        for (; seen > r.e; --seen) least = std::min(least, lo(seen));
        const double top = hi(r.e), bot = lo(r.s), size = top - bot;
        if (size > eps && least >= bot - eps && big <= size + eps && top - lo(p) >= BS_RLY_RET * size - eps && r.conf >= 0 && r.conf <= i && rlyBgAt(E, r.e, d, i) && ((rlyOf(E, (size_t)k, false) && vwapClose(E, r, i)) || (RLYE_ON && rlyEasyOf(E, (size_t)k, false)))) return k;
        if (k >= 1) big = std::max(big, hi(E.W[(size_t)k - 1].s) - lo(E.W[(size_t)k - 1].e)); }
    return -1; }
inline bool bsWay(const Engine& E, int i, int d) { if (!d || i < 0 || i >= (int)E.B.size() || i >= (int)E.VW.size()) return false; const double w = E.VW[(size_t)i], c = E.B[(size_t)i].c;
    return (w > 0 && (d > 0 ? c > w : c < w) && (!SWC_BS_HOUR || hourOk(E, E, i, d))) || bsRly(E, i, d) >= 0; }   // (2.77.0, 2.78.0: + the hourly candle behind it its way; 2.79.0: the VWAP side, or a pullback after a Rly)
inline int bsSide(const Engine& E, int i) { const int d = E.rr.rAt(i); return bsWay(E, i, d) ? d : 0; }
// (2.80.0, Rassul 2027-01-01 20:07 CT "if the range isnt 1.2 but it increases , we can show a smaller circle") the SMALL circle: RangeRLogic's small trigger on the same side rules. No Buy / Sell badge, no colour in the Range pane
inline int bsSmall(const Engine& E, int i) { const int d = E.rr.sAt(i); return bsWay(E, i, d) ? d : 0; }
inline int dotR(int bw) { return std::max(2, std::min(4, bw / 3)); }          // the circle's radius at bw px a candle
inline int dotSmallR(int bw) { return std::max(1, dotR(bw) - 2); }   // the small one's: 5 px across against 9
inline std::vector<Prim> zigLayout(const Engine& E0, const View& v, const Bar* form, const Engine* view = nullptr) {
    std::vector<Prim> P; if (!v.X || !v.Y || !v.textW || E0.B.size() < 2) return P;
    Engine own; if (!view) { own = liveView(E0, form); view = &own; } const Engine& E = *view;   // (1.3.0) the live view: a provisional leg is dashed and repaints
    struct SotD { int s, e, dir; }; std::vector<SotD> sotDrawn; struct Ez { size_t k; int edge, x; }; std::vector<Ez> easy;   /* (2.70.0) */ struct RlyBrk { int dir; bool easy; std::string lv; }; std::map<int, RlyBrk> onBrk;   /* (2.71.0) the BO / BD candles that are a Rly's high / low too */   // (review) the SoT badges really placed: a badge gives way only to one that shows
    auto sotHides = [&sotDrawn](int bar, int dir) { for (const SotD& w : sotDrawn) if (w.dir == dir && w.s < bar && bar <= w.e) return true; return false; };   // (2.15.0, Rassul 2026-12-22 10:50 CT "Once you get the SoT remove Rly and Tgpoc and BO badges") a TgPoc / BO / BD of the move that ended in a SoT
    std::vector<Prim> tx, badges, bLetters, bBoxes;   // (1.3.0) badges = the Lvp boxes (fills), drawn under their text; (1.7.0) bLetters = the B in the candle
    auto px = [&](int i, bool hi) { return hi ? E.B[(size_t)i].h : E.B[(size_t)i].l; };
    for (const Wave& w : E.W) {
        if (w.e < v.first - 1 || w.s > v.last + 1) continue;
        Prim p; p.k = 2; p.col = CHIP_ZZ && E.htf() && w.live && w.dir != E.zzD ? C_MA_GREY : w.dir > 0 ? C_UP : C_DN; p.dash = w.live;   // (2.41.0) the 3h / 4h chart as the daily: gray until the ZigZag turns, so its coloured line and the 4-hour chip agree
        p.x0 = (int)std::lround(v.X(w.s)); p.y0 = (int)std::lround(v.Y(px(w.s, w.dir < 0)));
        p.x1 = (int)std::lround(v.X(w.e)); p.y1 = (int)std::lround(v.Y(px(w.e, w.dir > 0)));
        P.push_back(p);
        if (!(w.dr > 0) || w.e < v.first || w.e > v.last) continue;
        // (1.5.0, Rassul 07:53 CT "use badges for Rly also ... coordinate all the badges so they dont conflict") one stack per pivot, from the
        // candle out: the ratio, then the Lvp / Pb badge(s), then the Rly badge. Each item takes the first row clear of what is already placed
        // (ours) and of the other indicators' labels (v.keep); the next item starts beyond it.
        bool avoid = !v.avoid.empty(), onBox = false;   // onBox: an avoided box was in the way
        auto taken = [&](const Prim& f) { if (f.y0 < v.t || f.y1 > v.b || f.x0 < v.l || f.x1 > v.r) return true;
            for (const Prim& q : tx) { if (hits(f, q)) return true; }
            for (const Prim& q : badges) { if (hits(f, q)) return true; }
            for (const Prim& q : v.keep) { if (hits(f, q)) return true; }
            if (avoid) for (const Prim& q : v.avoid) { if (hits(f, q)) { onBox = true; return true; } }
            return false; };
        const int up = w.dir > 0 ? 1 : 0; int edge = up ? p.y1 - 4 : p.y1 + 4;   // the outer edge so far
        auto place = [&](Prim& f, int gap, int hh = 0) { if (hh <= 0) hh = v.textH; for (int k = 0; k < 6; ++k) { f.y0 = up ? edge - gap - hh : edge + gap; f.y1 = f.y0 + hh;
                if (!taken(f)) { edge = up ? f.y0 : f.y1; return true; } edge = up ? f.y0 : f.y1; gap = 2; } return false; };
        int sideW = 0;   // (2.15.3) half the ratio's width
        // (2.15.3) past the avoided boxes: in the stack, else right (then left) of the pivot, from the ratio's row towards the candle, else as before 2.15.3
        auto placeA = [&](Prim& f, int gap, int hh) { const int e0 = edge; const Prim fs = f; onBox = false; if (place(f, gap, hh)) return true; if (!avoid || !onBox) return false; f = fs; if (hh <= 0) hh = v.textH; edge = e0;
            const Prim f0 = f; const int bw = f.x1 - f.x0, base = up ? p.y1 - 4 : p.y1 + 4;
            for (int sd = 1; sd >= -1; sd -= 2) for (int dy = 0; dy <= hh; dy += 2) { f.x0 = sd > 0 ? p.x1 + sideW + 4 : p.x1 - sideW - 4 - bw; f.x1 = f.x0 + bw; f.y0 = up ? base - hh + dy : base - dy; f.y1 = f.y0 + hh; if (!taken(f)) return true; }
            f = f0; avoid = false; const bool ok = place(f, gap, hh); avoid = true; return ok; };
        // (2.12.0, Rassul 17:08 "the zig zags should have price not the ratio", "3-hour only") the 3-hour chart labels the pivot with its price;
        // (17:09 "you need to put the labels like tst spaced out so they do not overlay the prices") the badges then start 3 px past it
        const std::string s = E.htfMode ? pivotPx(px(w.e, w.dir > 0), E.tick) : ratioText(w.dr, true, w.dir); const int tw = v.textW(s);
        Prim t; t.k = 1; t.s = s; t.col = w.dir > 0 ? C_UP : C_DN; t.x0 = p.x1 - tw / 2; t.x1 = t.x0 + tw; t.bar = w.e;
        sideW = tw / 2; if (placeA(t, 0, 0)) { tx.push_back(t); if (E.htfMode) edge += up ? -3 : 3; }
        struct Bd { std::string s; unsigned col; std::string l2; bool ofl = false; std::string l3 = std::string(); }; std::vector<Bd> bs;
        const size_t kw = (size_t)(&w - &E.W[0]);   // (1.47.0) this wave's index, for its order-flow letters
        if (w.cob) { const std::string lv2 = cobKey(w);   // (1.69.8, Rassul 09:15 "2nd line of cob should only mention the key level") no order-flow letters (were originOf)
            bs.push_back(Bd{ w.cobT ? "Cob?" : "Cob", w.dir > 0 ? C_UP : C_DN, lv2, true }); }   /* (2.13.4) a Cob from a test: "Cob?" */   // (1.23.0, Rassul 23:22 CT "for the Cob badge, put the level below the cob") "Cob" with its level on a small 2nd line   // (1.6.0, Rassul 08:08 CT "update the cob badge so its consistent with the Cob that i display on the Price Wave") the Price Wave Cob, nearest the ratio
        if (w.lvp) bs.push_back(Bd{ "Lvp", w.dir > 0 ? C_DN : C_UP, "" });   // (1.3.0) the Cob's colour
        // (1.63.0, Rassul 2026-12-07 09:55 CT "update the Tst 2nd line to have the amount of retracement instead", "all the pullback types that test")
        // Pb / Tst / Tbo / Toi: the 2nd line = how much of the Rly / Cob the pullback retraced ("55%"); the order-flow letters stay in the read box
        const std::string pof2 = (w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) ? retText(w.ret) : std::string();   // was pullOf(E, v, kw) (1.47.0)
        // (1.76.0, Rassul 2026-12-08 13:31 CT "indicate the key level that was swept on tests also, on the second line and move the retracement to the third line") a test badge: line 2 = the key level its pivot swept (key levels first,
        // as the Cob), line 3 = the retracement; no level swept = the retracement on line 2 as before
        std::string pKey; if (w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) { Wave tw; tw.lv = E.pullSwept(w); tw.dir = -w.dir; if (!tw.lv.empty()) pKey = cobKey(tw); if (!pKey.empty() && brokeRank(pKey) >= 14) pKey.clear(); }   // key levels only (ON, Lon, Asia, day, full session, week)
        const std::string pl2 = pKey.empty() ? pof2 : pKey, pl3 = pKey.empty() ? std::string() : pof2;
        if (w.pb && !w.lvp) bs.push_back(Bd{ "Pb", w.dir > 0 ? C_DN : C_UP, pl2, true, pl3 });
        if (w.tst) bs.push_back(Bd{ "Tst", w.dir > 0 ? C_DN : C_UP, pl2, true, pl3 });
        if (w.bkt && !w.pb && !w.tst && !w.lvp) bs.push_back(Bd{ "Tbo", w.dir > 0 ? C_DN : C_UP, pl2, true, pl3 });
        if (tpocShown(w) && !w.bkt && !w.pb && !w.tst && !w.lvp) bs.push_back(Bd{ "Tpoc", w.dir > 0 ? C_DN : C_UP, pl2, true, pl3 });   // (2.11.0) only the deeper of Tpoc / TLpoc   // (1.67.0)
        if (tlpocShown(w) && !w.bkt && !w.pb && !w.tst && !w.lvp) bs.push_back(Bd{ "TLpoc", C_TLPOC, pl2, true, pl3 });   // (2.11.0) only when deeper than the Tpoc (was: under a Tpoc on one line)   // (1.90.0) purple; under a Tpoc on one line (the Tpoc carries the level / retracement)
        if (w.toi && !w.tpoc && !w.tlpoc && !w.bkt && !w.pb && !w.tst && !w.lvp) bs.push_back(Bd{ "Tor", w.dir > 0 ? C_DN : C_UP, pl2, true, pl3 });   // (1.48.0)   // (1.43.0) test of the break bar, when no Pb / Tst   // (1.27.0) the test of the break line, the Pb's colour   // (1.7.0) an Lvp shows instead of a Pb     // (1.5.0) the Rly's colour (this pullback runs against it)
        // (2.16.0, Rassul 2026-12-23 13:55 CT "if there is a rly and a Bo on the same bae just use the Bo tag") the Rly's pivot candle is a BO / CBO of its side: that tag alone (3-minute chart, where it is drawn)
        bool boHere = false; if ((w.rly || w.rlyE) && BRK_ON && !v.htf && v.gate) for (const BrkSig& g : E.brk) if (g.bar == w.e && g.dir == w.dir && g.bar < (int)E0.B.size()) { boHere = true; if (!w.cob) { RlyBrk r; r.dir = w.dir; r.easy = !w.rly; r.lv = rlyBroke(E, kw); onBrk[w.e] = r; } break; }
        if (w.rly && !w.cob && !boHere) bs.push_back(Bd{ "Rly", C_RLY, rlyBroke(E, kw), true });
        if (v.gate) {   // (2.0.0) only the badges in sync with the rotations: Cob / Rly point the wave's way, the pullback badges the other way
            const auto& gC = v.gateC ? v.gateC : v.gate;   // (2.0.4) a Cob, its Lvp and the tests of a Cob's pullbacks: the daily alone
            bool needP = false; for (const Bd& d : bs) if (d.s != "Cob" && d.s != "Cob?" && d.s != "Rly") needP = true;   // (review L5) the parent only for a pullback badge
            const int par = (!needP || w.bkoT != 0) ? -1 : pullParent(E, kw); const bool parCob = par >= 0 && E.W[(size_t)par].cob && E.W[(size_t)par].e >= 0 && E.W[(size_t)par].e < (int)E.B.size();   /* (2.12.9, t_hr2129 ASan) a parent with no candle (e = -1) is not read */   // (review L1) by its parent (an Lvp's is its Cob)
            const long long te = E.B[(size_t)w.e].t; const bool okC = gC(te, w.dir), okP = parCob ? gC(E.B[(size_t)E.W[(size_t)par].e].t, -w.dir) : v.gate(te, -w.dir);   // (2.16.0) no gate on a Rly or a BO / BD; their pullback tests keep the hourly colour at their own candle   // (2.0.9 review H2) a Cob's pullback badge: judged at its Cob (hidden with it)   // (2.0.3) a BO / BD's test: that BO / BD in sync too
            std::vector<Bd> kept; for (const Bd& d : bs) if ((d.s == "Cob" || d.s == "Cob?") ? okC : d.s == "Rly" || okP) kept.push_back(d); bs.swap(kept); }   /* (1.70.0, Rassul 10:32 "if there is a Cob, there is no need to show a Rly since its already a cob") */   // (1.64.0) the level it broke (was originOf, the origin's order-flow letters)                     // (1.5.0) a badge, as the others
        bool sotOk = false;   // (2.15.0, Rassul 10:50 CT) the SoT, once placed, replaces the Rly of its own move
        if (w.sot) bs.insert(bs.begin(), Bd{ "SoT", w.dir > 0 ? C_DN : C_UP, w.sotLv, true });   // (2.15.0) next to the candle, before the other badges of this pivot: green under a low, red over a high; never held back by the rotation gate (it marks the turn against it)
        for (const Bd& d : bs) { const std::string& b2 = d.s; const int bw2 = std::max(std::max(v.textW(b2), d.l2.empty() ? 0 : v.textW(d.l2)), d.l3.empty() ? 0 : v.textW(d.l3)) + BADGE_PAD;
            if (sotOk && d.s == "Rly") continue;
            const int hh = d.l2.empty() ? v.textH : !d.l3.empty() ? 3 * v.textH - 2 * ROW2_CUT : 2 * v.textH - ROW2_CUT;   // (1.76.0) + a 3rd line
            Prim f; f.k = 0; f.col = d.col; f.x0 = p.x1 - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = w.e;
            if (!placeA(f, 3, hh)) continue;
            Prim g; g.k = 1; g.s = b2; g.col = 0x00000000; g.x0 = f.x0; g.x1 = f.x1; g.y0 = f.y0; g.y1 = f.y0 + v.textH; g.ctr = true;
            badges.push_back(f); tx.push_back(g);
            if (d.s == "SoT") { sotOk = true; sotDrawn.push_back(SotD{ w.s, w.e, w.dir }); }
            if (!d.l2.empty()) { Prim g2 = g; g2.s = d.l2; g2.sub2 = true; g2.y0 = f.y0 + v.textH; g2.y1 = d.l3.empty() ? f.y1 : g2.y0 + v.textH - ROW2_CUT; g2.col = 0x00FFFFFF;
                if (!d.l3.empty()) { Prim g3 = g2; g3.s = d.l3; g3.y0 = g2.y1; g3.y1 = f.y1; tx.push_back(g3); }   // (1.76.0) line 3 white
                  /* (1.75.0, Rassul 2026-12-08 13:20 CT "i cant see the black font, use black for the 1st line and then white for the 2nd lines for all badges") line 1 black, line 2 white */   /* (1.69.9, Rassul 09:28 "and also make it white color") the Cob's level in white */ tx.push_back(g2);   // (1.47.0) black letters; (1.54.0, Rassul 16:33 "the second line for Rly cant be seen, so make it white") white on the blue Rly
                if (d.ofl) { Prim ln; ln.k = 2; ln.thin = true; ln.col = 0x00000000; ln.x0 = f.x0 + 2; ln.x1 = f.x1 - 2; ln.y0 = ln.y1 = f.y0 + v.textH - 1; badges.push_back(ln); } } }   // the faint line under the name
        if (w.rlyE && !w.rly && !w.cob && !boHere && !sotOk) { Ez e; e.k = kw; e.edge = edge; e.x = p.x1; easy.push_back(e); }   // (2.70.0) an easier Rly: its place after all the others
    }
    // (1.93.0) the TgPoc badge on the candle that reached the column's TgPoc: violet, "TgPoc" (black) / the extension (white), over the candle after
    // an up Rly / Cob (under it after a down one), past what is already placed
    // (2.28.0, Rassul 2026-12-26 15:22 CT "yes remove it") not on the 3-minute chart any more: the target lines T1 / T2 end where price reaches them. Still recorded (TGP lines)
    if (v.htf) for (const Wave& w : E.W) { if (w.tgp < 0 || w.tgp < v.first || w.tgp > v.last || w.tgp >= (int)E.B.size()) continue;
        if (v.gate && !w.rly && !((w.cob && v.gateC) ? v.gateC : v.gate)(E.B[(size_t)((w.cob && v.gateC && w.e >= 0 && w.e < (int)E.B.size()) ? w.e : w.tgp)].t, w.dir)) continue;   // (2.0.0); (2.0.4) a Cob's: the Cob gate; (2.0.9 review H2) at the Cob's own candle
        if (sotHides(w.tgp, w.dir)) continue;   // (2.15.0)
        const int d = w.dir; const Bar& b = E.B[(size_t)w.tgp]; char eb[16]; std::snprintf(eb, sizeof eb, "%.2f", w.tge);
        const std::string s1 = "TgPoc", s2 = eb; const int bw2 = std::max(v.textW(s1), v.textW(s2)) + BADGE_PAD, hh = 2 * v.textH - ROW2_CUT;
        Prim f; f.k = 0; f.col = C_TLPOC; const int xc = (int)std::lround(v.X(w.tgp)); f.x0 = xc - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = w.tgp;
        int edge = d > 0 ? (int)std::lround(v.Y(b.h)) - 3 : (int)std::lround(v.Y(b.l)) + 3; bool ok = false;
        for (int k = 0; k < 8 && !ok; ++k) { f.y0 = d > 0 ? edge - hh : edge; f.y1 = f.y0 + hh;
            bool hit = f.y0 < v.t || f.y1 > v.b || f.x0 < v.l || f.x1 > v.r;
            if (!hit) for (const Prim& q : tx) if (hits(f, q)) { hit = true; break; }
            if (!hit) for (const Prim& q : badges) if (hits(f, q)) { hit = true; break; }
            if (!hit) for (const Prim& q : v.keep) if (hits(f, q)) { hit = true; break; }
            if (!hit) ok = true; else edge = d > 0 ? f.y0 - 2 : f.y1 + 2; }
        if (!ok) continue;
        Prim g; g.k = 1; g.s = s1; g.col = 0x00000000; g.x0 = f.x0; g.x1 = f.x1; g.y0 = f.y0; g.y1 = f.y0 + v.textH; g.bar = w.tgp; g.ctr = true;
        Prim g2 = g; g2.s = s2; g2.sub2 = true; g2.col = 0x00FFFFFF; g2.y0 = f.y0 + v.textH; g2.y1 = f.y1;
        badges.push_back(f); tx.push_back(g); tx.push_back(g2); }
    // (1.7.0, Rassul 2026-12-02 08:18-08:34 CT "I want to draw a test line, which is at the prior high . it is drawn as long as the Rly is valid
    // upto the point it is tested until the next Rly or a counter raly", "identify local breakouts after the rly by putting a B in the candle
    // that is the breakout candle , which is a candle that is breaking out and its range is increasing over the prior bar", "use a white B",
    // "remember to have it for the bear side too", "build") per Rly: a thin blue line at the pivot it broke (the same-side pivot before it),
    // from that pivot to the first candle that trades back to it (a dot there), else to the next Rly (either side) or the candle that trades
    // through the Rly's origin, else the newest candle; and a white "B" inside the first candle of the Rly's wave that CLOSES through that
    // level with a bigger range than the candle before it. Live (from the live view), repaints with the Rly.
    // (2.0.3 review M1) the BO / BD candles drawn (in sync): decided on closed candles, they never give way to a B (the B comes from the live view
    // and can appear later) - a candle that is both shows the BO / BD only, one break badge per candle
    const std::vector<BrkSig>& brk = E.brk; std::set<int> bdBars;   // (2.16.0) the live view's (markBko); v.gate set = the 3-minute price chart
    if (BRK_ON && !v.htf && v.gate) for (const BrkSig& g : brk) if (g.bar >= v.first && g.bar <= v.last && g.bar < (int)E0.B.size() && !sotHides(g.bar, g.dir)) bdBars.insert(g.bar);
    if (RLY_TEST) {
        const int n = (int)E.B.size(); std::vector<size_t> rl; for (size_t k = 2; k < E.W.size(); ++k) if (E.W[k].rly || E.W[k].cob) rl.push_back(k);   // (1.27.0) Cob waves too; (2.0.0 review M1) every Rly / Cob still ends the line before it
        for (size_t a = 0; a < rl.size(); ++a) { const Wave& r = E.W[rl[a]]; const Wave& q = E.W[rl[a] - 2]; const bool up = r.dir > 0;
            if (q.e < 0 || q.e >= n || r.s < 0 || r.e >= n) continue;
            if (v.gate && (r.e < 0 || (!r.rly && !((r.cob && v.gateC) ? v.gateC : v.gate)(E.B[(size_t)r.e].t, r.dir)))) continue;   // (2.0.4) a Cob's line: the daily alone; (2.0.0) the test line / B of a Rly / Cob in sync only
            double lvl = 0; int bk = breakOf(E, rl[a], lvl);   // (1.33.0) the break line = the highest broken pivot with a break candle (breakPick), else the 1.27.0 line
            if (bk < 0) { lvl = up ? E.B[(size_t)q.e].h : E.B[(size_t)q.e].l; bk = q.e; }
            const double org = r.origin;
            const int stop = a + 1 < rl.size() ? E.W[rl[a + 1]].e : n - 1; int end = n - 1;
            for (int i = r.e + 1; i < n; ++i) { if (i > stop) { end = stop; break; }
                const Bar& b = E.B[(size_t)i];
                if (up ? b.l < org : b.h > org) { end = i; break; }
                if (up ? b.l <= lvl : b.h >= lvl) { end = i; break; } }
            if (end >= v.first && bk <= v.last) {   // (1.26.0, Rassul 23:58 CT "this blue line makes no sense") the line starts at the break candle, not at the old pivot (it ran through the candles in between)
                Prim ln; ln.k = 2; ln.thin = true; ln.col = C_RLY; ln.x0 = (int)std::lround(v.X(std::max(bk, v.first - 1))); ln.x1 = (int)std::lround(v.X(std::min(end, v.last + 1)));
                ln.y0 = ln.y1 = (int)std::lround(v.Y(lvl)); if (ln.y0 >= v.t && ln.y0 <= v.b && ln.x1 > ln.x0) P.push_back(ln); }   // (2.24.0) no square where it was tested
            // (1.20.0, Rassul 2026-12-02 15:40-15:45 CT "if there are multiple breaks because of multiple pivots , label them multiple times upto a
            // max of 3 times", "use a badge ... instead of a white B", "just use the thrust value to make it more compact") the pivots the Rly broke:
            // earlier same-side pivots still standing past the Rly's origin, each beyond the one before it (a higher high / lower low), nearest
            // first, at most 3, below the wave's extreme; per pivot the first candle of the wave whose low is at or below it and high above it
            // (bear: high at or above, low below) with a range bigger than the candle before = a "B" badge (Rly colour) with the candle's Thrust on
            // line 2; one badge per candle; a thin blue line from that pivot to its break candle (the first pivot keeps its test line above).
            // F (unchanged) = the follow-through candle after the FIRST break.
            // (1.33.0) ONE B (B_MAX 1): the break candle of breakPick - the highest broken swing high with a candle that straddles it, out-ranges
            // the candle before and is the rally's highest so far (bear: mirror); none = no B
            if (RLY_B) {   const BreakPick bpk = breakPick(E, rl[a]); std::set<int> used; bool first = true;
                for (int i = bpk.bar; i >= 0; i = -1) { const Bar& b = E.B[(size_t)i];
                        if (used.insert(i).second && i >= v.first && i <= v.last && !bdBars.count(i) && !sotHides(i, r.dir)) {
                            const double th = thrustOf(E, i); char tb[16]; std::snprintf(tb, sizeof tb, "%.1f", th > 0 ? th : 0.0);
                            const std::string l2 = th > 0 ? std::string(tb) : std::string("-");
                            const double vt = volThOf(E, i); char vb[16]; std::snprintf(vb, sizeof vb, "%.1f", vt > 0 ? std::min(vt, 99.9) : 0.0);   // (1.64.0) line 3 = VolTH
                            const std::string l3 = vt > 0 ? std::string(vb) : std::string("-");
                            // (2.7.2, Rassul 2026-12-18 06:28 CT "b dn BD should both be BD") the break badge reads BO / BD as the breakout badge (was "B")
                            const std::string l1 = up ? "BO" : "BD";
                            const int bw2 = std::max(v.textW(l1), std::max(v.textW(l2), v.textW(l3))) + BADGE_PAD, xc = (int)std::lround(v.X(i));
                            const int bh3 = 3 * v.textH - 2 * ROW2_CUT;
                            Prim f; f.k = 0; f.col = up ? C_UP : C_DN; f.x0 = xc - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = i;
                            int edge = up ? (int)std::lround(v.Y(b.h)) - 3 : (int)std::lround(v.Y(b.l)) + 3; bool ok = false;
                            for (int tries = 0; tries < 8 && !ok; ++tries) { f.y0 = up ? edge - bh3 : edge; f.y1 = f.y0 + bh3;
                                bool hit = f.y0 < v.t || f.y1 > v.b || f.x0 < v.l || f.x1 > v.r;
                                if (!hit) for (const Prim& q : tx) if (hits(f, q)) { hit = true; break; }
                                if (!hit) for (const Prim& q : badges) if (hits(f, q)) { hit = true; break; }
                                if (!hit) for (const Prim& q : bBoxes) if (hits(f, q)) { hit = true; break; }
                                if (!hit) for (const Prim& q : v.keep) if (hits(f, q)) { hit = true; break; }
                                if (!hit) ok = true; else edge = up ? f.y0 - 2 : f.y1 + 2; }
                            if (ok) { bBoxes.push_back(f);
                                Prim g1; g1.k = 1; g1.s = l1; g1.brk = true; g1.col = 0x00000000; g1.x0 = f.x0; g1.x1 = f.x1; g1.ctr = true; g1.y0 = f.y0; g1.y1 = f.y0 + v.textH; g1.bar = i; bLetters.push_back(g1);
                                Prim g2; g2.k = 1; g2.s = l2; g2.col = 0x00FFFFFF; g2.plain = true; g2.sub2 = true; g2.x0 = f.x0; g2.x1 = f.x1; g2.ctr = true; g2.y0 = f.y0 + v.textH; g2.y1 = f.y0 + 2 * v.textH - ROW2_CUT; g2.bar = i; bLetters.push_back(g2);
                                Prim g3 = g2; g3.s = l3; g3.y0 = g2.y1; g3.y1 = f.y1; bLetters.push_back(g3); } }   // (1.64.0) line 3: VolTH
                        if (F_ON && first) { first = false;   // (1.43.0, Rassul 06:24 CT "remove the white F": off)  (1.8.0) F = the first of the next 3 candles in the Rly's colour with a higher high and close than the break candle (bear: lower)
                            for (int j = i + 1; j < n && j <= i + 3; ++j) { const Bar& fb = E.B[(size_t)j];
                                if (up ? (fb.c > fb.o && fb.h > b.h && fb.c > b.c) : (fb.c < fb.o && fb.l < b.l && fb.c < b.c)) {
                                    if (j >= v.first && j <= v.last) { const Bar& cb = E.B[(size_t)j]; Prim t; t.k = 1; t.s = "F"; t.col = 0x00FFFFFF; t.plain = true;
                                        const int tw = v.textW(t.s), xc = (int)std::lround(v.X(j)), ym = (int)std::lround(v.Y((cb.o + cb.c) / 2));
                                        t.x0 = xc - tw / 2; t.x1 = t.x0 + tw; t.y0 = ym - v.textH / 2; t.y1 = t.y0 + v.textH;
                                        bool hit = t.y0 < v.t || t.y1 > v.b; for (const Prim& q : tx) if (hits(t, q)) hit = true; for (const Prim& q : badges) if (hits(t, q)) hit = true; for (const Prim& q : bBoxes) if (hits(t, q)) hit = true;
                                        if (!hit) bLetters.push_back(t); }
                                    break; } } }
                        break; } } }
    }
    if (E.d != 0 && E.start >= 0 && E.start < (int)E.B.size()) {   // the live leg
        int e = E.ext; double epx = px(e, E.d > 0); int ei = e;
        if (form) { if (E.d > 0 ? form->h > epx : form->l < epx) { epx = E.d > 0 ? form->h : form->l; ei = (int)E.B.size(); } }
        if (ei > E.start && ei >= v.first - 1 && E.start <= v.last + 1) {
            Prim p; p.k = 2; p.dash = true; p.col = E.d > 0 ? C_UP : C_DN;
            p.x0 = (int)std::lround(v.X(E.start)); p.y0 = (int)std::lround(v.Y(px(E.start, E.d < 0)));
            p.x1 = (int)std::lround(v.X(ei)); p.y1 = (int)std::lround(v.Y(epx)); P.push_back(p);
            const Live lw = liveWave(E, form);   // (1.0.5) the live leg's ratio so far
            if (lw.ok && lw.dr > 0 && ei >= v.first && ei <= v.last) { const std::string s = E.htfMode ? pivotPx(epx, E.tick) : ratioText(lw.dr, true, lw.dir); const int tw = v.textW(s);   // (2.12.0) the 3-hour: the price
                Prim t; t.k = 1; t.s = s; t.col = p.col; t.x0 = p.x1 - tw / 2; t.x1 = t.x0 + tw; t.y0 = E.d > 0 ? p.y1 - v.textH - 4 : p.y1 + 4; t.y1 = t.y0 + v.textH;
                bool clash = t.y0 < v.t || t.y1 > v.b || t.x0 < v.l || t.x1 > v.r; for (const Prim& q : tx) if (hits(t, q)) clash = true;
                if (!clash) tx.push_back(t); } }
    }
    // (2.0.3) the BO / BD breakout badge (brkSignals): green "BO" over the candle / red "BD" under it ((2.13.1) BRK_FLIP: BD over, BO under), its Thrust under the letters (as the B
    // badge), in the Trend row's direction only (bdBars, above: the B gives way on that candle); pushed out until clear of every other mark
    if (BRK_ON && !v.htf && v.gate) {
        for (const BrkSig& g : brk) { const int i = g.bar; if (!bdBars.count(i)) continue;
            const bool up = g.dir > 0; const auto rb = onBrk.find(i); const bool both = rb != onBrk.end() && rb->second.dir == g.dir;   // (2.71.0) a Rly here too: one badge for both
            const std::string l1 = g.cbo ? (up ? "CBO" : "CBD") : (up ? "BO" : "BD"); char tb[16]; const int rw = both ? v.textW("Rly") + BADGE_PAD : 0, lw = v.textW(l1) + BADGE_PAD; std::snprintf(tb, sizeof tb, "%.1fx", g.th > 0 ? std::min(g.th, 99.9) : 0.0);
            // (2.13.2, Rassul 18:34 CT) line 2 = the level it broke (brkLevel: a key level, else "Swing"), line 3 = its Thrust (was line 2)
            const std::string l3 = g.th > 0 ? std::string(tb) : std::string("-"); std::string l2 = brkLabel(E0, g); if (both && l2 == "Swing" && !rb->second.lv.empty()) l2 = rb->second.lv;   // (2.71.0) the break names a swing only, the Rly went through a key level: that one
            const int bw2 = std::max(rw + lw, std::max(v.textW(l2), v.textW(l3)) + BADGE_PAD), xc = (int)std::lround(v.X(i)), bh = 3 * v.textH - 2 * ROW2_CUT;
            const Bar& b = E0.B[(size_t)i]; Prim f; f.k = 0; f.col = g.cbo && !dailyOk(E0, i, g.dir) ? C_GREY : up ? C_UP : C_DN;   // (2.32.0) a CBO / CBD against the daily chip: grey
            f.x0 = xc - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = i;
            const bool above = BRK_FLIP ? !up : up;   // (2.13.1) BD / CBD over the candle, BO / CBO under it
            int edge = above ? (int)std::lround(v.Y(b.h)) - 3 : (int)std::lround(v.Y(b.l)) + 3; bool ok = false;
            for (int tries = 0; tries < 8 && !ok; ++tries) { f.y0 = above ? edge - bh : edge; f.y1 = f.y0 + bh;
                bool hit = f.y0 < v.t || f.y1 > v.b || f.x0 < v.l || f.x1 > std::min(v.r, v.lastX + bw2 / 2);
                if (!hit) for (const Prim& q : tx) if (hits(f, q)) { hit = true; break; }
                if (!hit) for (const Prim& q : badges) if (hits(f, q)) { hit = true; break; }
                if (!hit) for (const Prim& q : bBoxes) if (hits(f, q)) { hit = true; break; }
                if (!hit) for (const Prim& q : v.keep) if (hits(f, q)) { hit = true; break; }
                if (!hit) ok = true; else edge = above ? f.y0 - 2 : f.y1 + 2; }
            if (!ok) continue;
            bBoxes.push_back(f);
            Prim g1; g1.k = 1; g1.s = l1; g1.col = 0x00000000; g1.x0 = f.x0; g1.x1 = f.x1; g1.ctr = true; g1.y0 = f.y0; g1.y1 = f.y0 + v.textH; g1.bar = i;
            if (both) { Prim r = f; r.col = C_RLY; r.x1 = f.x0 + (int)std::lround(bw2 * (double)rw / (rw + lw)); r.y1 = g1.y1; bBoxes.push_back(r); g1.x0 = r.x1; Prim t = g1; t.s = "Rly"; t.it = rb->second.easy; t.x0 = r.x0; t.x1 = r.x1; bLetters.push_back(t); }   // (2.71.0) the Rly's blue part
            bLetters.push_back(g1);
            Prim g2; g2.k = 1; g2.s = l2; g2.col = 0x00FFFFFF; g2.plain = true; g2.sub2 = true; g2.x0 = f.x0; g2.x1 = f.x1; g2.ctr = true; g2.y0 = f.y0 + v.textH; g2.y1 = f.y0 + 2 * v.textH - ROW2_CUT; g2.bar = i; bLetters.push_back(g2);
            Prim g3 = g2; g3.s = l3; g3.y0 = g2.y1; g3.y1 = f.y1; bLetters.push_back(g3); } }   // (2.13.2) line 3: the Thrust
    // (2.37.0) THE BUY / SELL BADGE (Rassul 2026-12-27 21:53 CT "lets now add the buy and sell badges,  if the demand bar closes above vwap , show buy , if it is below vwap , show sell"): a trigger
    // dot's candle that closed on its side of the Session VWAP - green over it = "Buy" over the candle, red under it = "Sell" under it; pushed out until clear of every other mark. The dot stays.
    if (!v.htf && E.rrGate && E.rr.ds) for (int i = std::max(0, v.first); i <= v.last && i < (int)E0.B.size() && i < (int)E.B.size(); ++i) { const int d = bsSide(E, i); if (!d) continue;
        std::string ln; if (v.bsLv) { ln = v.bsLv(E.B[(size_t)i].t, d); if (ln.empty()) continue; }   // (2.50.0) no level = no badge (the dot stays); line 2 = the level
        const Bar& b = E.B[(size_t)i]; const std::string l = d > 0 ? "Buy" : "Sell"; const int bw2 = std::max(v.textW(l), ln.empty() ? 0 : v.textW(ln)) + BADGE_PAD, xc = (int)std::lround(v.X(i)), bh = ln.empty() ? v.textH : 2 * v.textH - ROW2_CUT; Prim f; f.k = 0; f.col = d > 0 ? C_UP : C_DN; f.x0 = xc - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = i;
        int y = d > 0 ? (int)std::lround(v.Y(b.h)) - 3 - bh : (int)std::lround(v.Y(b.l)) + 3; bool ok = false;
        for (int tries = 0; tries < 60 && !ok; ++tries, y += d > 0 ? -3 : 3) { f.y0 = y; f.y1 = y + bh; if (f.y0 < v.t || f.y1 > v.b || f.x0 < v.l || f.x1 > std::min(v.r, v.lastX + bw2 / 2)) break;
            Prim q0 = f; q0.y0 -= 2; q0.y1 += 2; bool hit = false;   // 2 px of air to the next mark
            for (const std::vector<Prim>* L : std::initializer_list<const std::vector<Prim>*>{ &tx, &badges, &bBoxes, &v.keep }) { if (hit) break; for (const Prim& q : *L) if (hits(q0, q)) { hit = true; break; } }
            for (int z = std::max(0, i - 6); !hit && z <= i + 6 && z < (int)E.B.size(); ++z) { if (z == i || v.X(z) + v.bw / 2 < f.x0 || v.X(z) - v.bw / 2 > f.x1) continue; if (v.Y(E.B[(size_t)z].h) <= f.y1 && v.Y(E.B[(size_t)z].l) >= f.y0) hit = true; }   // not over a neighbour's candle
            if (!hit) ok = true; }
        if (!ok) continue;
        bBoxes.push_back(f); Prim g; g.k = 1; g.s = l; g.col = 0x00000000; g.x0 = f.x0; g.x1 = f.x1; g.ctr = true; g.y0 = f.y0; g.y1 = f.y0 + v.textH; g.bar = i; bLetters.push_back(g);
        if (!ln.empty()) { Prim g2 = g; g2.s = ln; g2.col = 0x00FFFFFF; g2.plain = true; g2.sub2 = true; g2.y0 = g.y1; g2.y1 = f.y1; bLetters.push_back(g2); } }
    // (1.44.0) the Stp badge: the latest Rly / Cob of each side, at its origin (the other end of the wave from the Rly badge), "Stp" over the
    // stop = 1 tick past the origin; compact (two small rows, tight box); pushed away from the origin until clear of every other mark
    // (1.96.0, Rassul 2026-12-14 10:37 CT "remove these stp badges") not drawn: SHOW_STP false
    if (SHOW_STP) {   std::vector<Prim> stp;
        auto fmt = [&](double x) { int dec = 0; double t = E.tick; while (dec < 6 && t > 0 && std::fabs(t - std::round(t)) > 1e-7) { t *= 10; ++dec; }
            char b[32]; std::snprintf(b, sizeof b, "%.*f", dec, x); return std::string(b); };
        int last[2] = { -1, -1 }; for (size_t k = 0; k < E.W.size(); ++k) { const Wave& w = E.W[k]; if ((w.rly || w.cob) && !w.live && w.s >= 0) last[w.dir > 0 ? 1 : 0] = (int)k; }
        for (int sd = 0; sd < 2; ++sd) { if (last[sd] < 0) continue; const Wave& w = E.W[(size_t)last[sd]]; const int o = w.s;
            if (o < v.first || o > v.last || o >= (int)E.B.size() || !(E.tick > 0)) continue;
            const bool up = w.dir > 0; const Bar& ob = E.B[(size_t)o]; const std::string l2 = fmt(up ? ob.l - E.tick : ob.h + E.tick);
            const int rowH = v.textH, hh = 2 * v.textH - ROW2_CUT, bw2 = std::max(v.textW("Stp"), v.textW(l2)) + 2, xc = (int)std::lround(v.X(o));
            Prim f; f.k = 0; f.col = C_STP; f.x0 = xc - bw2 / 2; f.x1 = f.x0 + bw2; f.bar = o;
            auto clear = [&](const Prim& q0) { if (q0.y0 < v.t || q0.y1 > v.b || q0.x0 < v.l || q0.x1 > v.r) return false;
                for (const std::vector<Prim>* L : { &tx, &badges, &bBoxes, &bLetters, &stp }) for (const Prim& q : *L) if (hits(q0, q)) return false;
                for (const Prim& q : v.keep) { if (hits(q0, q)) return false; }
                return true; };
            bool ok = false;
            for (int pass = 0; pass < 2 && !ok; ++pass) { const bool below = (pass == 0) == up;   // first on the stop side of the origin, then the other side
                int y = below ? (int)std::lround(v.Y(ob.l)) + 3 : (int)std::lround(v.Y(ob.h)) - 3 - hh;
                for (int tries = 0; tries < 40 && !ok; ++tries) { f.y0 = y; f.y1 = y + hh; if (clear(f)) ok = true; else y += below ? 3 : -3; } }
            if (!ok) continue;
            stp.push_back(f);
            Prim g1; g1.k = 1; g1.s = "Stp"; g1.col = 0x00000000; g1.x0 = f.x0; g1.x1 = f.x1; g1.ctr = true; g1.y0 = f.y0; g1.y1 = f.y0 + rowH; g1.bar = o;
            Prim g2 = g1; g2.s = l2; g2.col = 0x00FFFFFF; g2.plain = true; g2.sub2 = true; g2.y0 = f.y0 + rowH; g2.y1 = f.y1;   // (1.75.0) line 2 white
            bLetters.push_back(g1); bLetters.push_back(g2); }
        bBoxes.insert(bBoxes.end(), stp.begin(), stp.end()); }
    // (2.26.0) THE TRIGGER DOT (Rassul 2026-12-26 13:21 CT "now i want you to put a dot on bars that qualify for the trigger"): every closed candle the Range pane colours - Engine::rr, the same rule and
    // the same code (one a pivot; its POC not loaded = none) - whether or not its pullback tested a level. Under the badges and the texts.
    if (!v.htf && E.rrGate && E.rr.ds) for (int i = std::max(0, v.first); i <= v.last && i < (int)E0.B.size() && i < (int)E.B.size(); ++i) { const int d = bsSide(E, i); if (!d) continue;   // (2.61.0) was E.rr.rAt(i): only a green one that closed over the Session VWAP, a red one that closed under it (the VWAP not known = none)
        const Bar& b = E.B[(size_t)i]; const int xm = (int)std::lround(v.X(i)), ym = (int)std::lround(v.Y((b.h + b.l) / 2.0)), r = std::max(2, std::min(4, v.bw / 3));
        if (xm - r - 1 < v.l || xm + r + 1 > v.r || ym - r - 1 < v.t || ym + r + 1 > v.b) continue;
        Prim o; o.k = 5; o.bar = i; o.col = 0x00FFFFFF; o.x0 = xm - r - 1; o.x1 = xm + r + 1; o.y0 = ym - r - 1; o.y1 = ym + r + 1; P.push_back(o);
        o.col = d > 0 ? C_UP : C_DN; o.x0 = xm - r; o.x1 = xm + r; o.y0 = ym - r; o.y1 = ym + r; P.push_back(o); }
    // (2.80.0) THE SMALL CIRCLE, the same place and white edge
    if (!v.htf && E.rrGate && E.rr.ds) for (int i = std::max(0, v.first); i <= v.last && i < (int)E0.B.size() && i < (int)E.B.size(); ++i) { const int d = bsSmall(E, i); if (!d) continue;
        const Bar& b = E.B[(size_t)i]; const int xm = (int)std::lround(v.X(i)), ym = (int)std::lround(v.Y((b.h + b.l) / 2.0)), r = dotSmallR(v.bw);
        if (xm - r - 1 < v.l || xm + r + 1 > v.r || ym - r - 1 < v.t || ym + r + 1 > v.b) continue;
        Prim o; o.k = 5; o.bar = i; o.col = 0x00FFFFFF; o.x0 = xm - r - 1; o.x1 = xm + r + 1; o.y0 = ym - r - 1; o.y1 = ym + r + 1; P.push_back(o);
        o.col = d > 0 ? C_UP : C_DN; o.x0 = xm - r; o.x1 = xm + r; o.y0 = ym - r; o.y1 = ym + r; P.push_back(o); }
    // (2.63.0, rule 2.64.0: brkSq) THE BREAK SQUARE (Rassul 2026-12-30 11:04 CT "for breakouts that close above vwap and breakdowns that close below vwap , have a square , similar to the circle that we have for reversals"): the circle's size and white edge, in the middle of the candle; right under the circle when the candle has both
    if (!v.htf && E.rrGate && E.rr.ds) { int last = -1; for (size_t q = E.brk.size(); q-- > 0;) { const BrkSig& g = E.brk[q]; const int i = g.bar; if (i > v.last || i >= (int)E0.B.size() || i >= (int)E.B.size() || i == last) continue; if (i < std::max(0, v.first)) break; const int d = brkSq(E, g); if (!d || !bdBars.count(i)) continue; last = i;   // (2.64.0) bdBars: only where the badge is
        const Bar& b = E.B[(size_t)i]; const int xm = (int)std::lround(v.X(i)), r = std::max(2, std::min(4, v.bw / 3)); int ym = (int)std::lround(v.Y((b.h + b.l) / 2.0)); if (bsSide(E, i)) ym += 2 * r + 3; else if (bsSmall(E, i)) ym += r + dotSmallR(v.bw) + 3;
        if (xm - r - 1 < v.l || xm + r + 1 > v.r || ym - r - 1 < v.t || ym + r + 1 > v.b) continue;
        Prim o; o.k = 6; o.bar = i; o.col = 0x00FFFFFF; o.x0 = xm - r - 1; o.x1 = xm + r + 1; o.y0 = ym - r - 1; o.y1 = ym + r + 1; P.push_back(o);
        o.col = d > 0 ? C_UP : C_DN; o.x0 = xm - r; o.x1 = xm + r; o.y0 = ym - r; o.y1 = ym + r; P.push_back(o); } }
    // (2.70.0, 14:36 CT "when the original rly badge and this badge conflict show the originial rly badge") the easier Rlys, italic, newest first: after every other badge and letter of the chart (these do not move for one), past what is on their pivot already, only where there is room
    for (size_t z = easy.size(); z-- > 0;) { const Ez& e = easy[z]; const Wave& w = E.W[e.k]; const bool up = w.dir > 0; const std::string l2 = rlyEasyLv(E, e.k); const int bw = std::max(v.textW("Rly"), l2.empty() ? 0 : v.textW(l2)) + BADGE_PAD, hh = l2.empty() ? v.textH : 2 * v.textH - ROW2_CUT;
        Prim f; f.k = 0; f.col = C_RLY; f.x0 = e.x - bw / 2; f.x1 = f.x0 + bw; f.bar = w.e; int edge = e.edge, gap = 3; bool ok = false;
        for (int t = 0; t < 6 && !ok; ++t) { f.y0 = up ? edge - gap - hh : edge + gap; f.y1 = f.y0 + hh; ok = f.y0 >= v.t && f.y1 <= v.b && f.x0 >= v.l && f.x1 <= v.r; const auto free = [&](const std::vector<Prim>& Q) { for (const Prim& q : Q) if (hits(f, q)) return false; return true; }; ok = ok && free(tx) && free(badges) && free(bBoxes) && free(bLetters) && free(v.keep) && free(v.avoid); edge = up ? f.y0 : f.y1; gap = 2; }
        if (!ok) continue; Prim g; g.k = 1; g.s = "Rly"; g.it = true; g.ctr = true; g.x0 = f.x0; g.x1 = f.x1; g.y0 = f.y0; g.y1 = f.y0 + v.textH; bBoxes.push_back(f); bLetters.push_back(g);
        if (!l2.empty()) { g.s = l2; g.it = false; g.sub2 = true; g.col = 0x00FFFFFF; g.y0 = f.y0 + v.textH; g.y1 = f.y1; bLetters.push_back(g); Prim ln; ln.k = 2; ln.thin = true; ln.x0 = f.x0 + 2; ln.x1 = f.x1 - 2; ln.y0 = ln.y1 = f.y0 + v.textH - 1; bBoxes.push_back(ln); } }
    P.insert(P.end(), badges.begin(), badges.end());
    P.insert(P.end(), tx.begin(), tx.end());
    P.insert(P.end(), bBoxes.begin(), bBoxes.end());   // (1.20.0) the B badge boxes, under their text
    P.insert(P.end(), bLetters.begin(), bLetters.end());
    return P;
}

// (1.6.0, Rassul 2026-12-02 08:08 CT "also want this to be consistent with the cob in the mq reader") the record the Reader reads instead of
// lsCobSignal's: lsFlexLevels\SweepCob\<MKT>-<spb>.csv, one COB line per DECIDED Price Wave Cob in lsCobSignal's own layout (so the Reader's
// parser is unchanged) - COB,t,BULL|BEAR,label,levels,dratio,ext,adr,leg start,leg end,R,V,SHOW - plus a ZZO line marking it OK.
// t = the bar that confirmed the Cob's pivot (known then, never earlier); ext = the origin's swept extreme; adr / R / V not used (0).
inline std::string recLines(const Engine& E, const Wave& w) {
    if (!w.cob || w.conf < 0 || w.conf >= (int)E.B.size() || w.s < 0 || w.e < 0) return std::string();
    const long long t = E.B[(size_t)w.conf].t; const char* side = w.dir > 0 ? "BULL" : "BEAR"; char b[400];
    std::snprintf(b, sizeof b, "COB,%lld,%s,%s,%s,%.2f,%.10g,0,%lld,%lld,0,0,SHOW\nZZO,%lld,%s,0,OK,%lld\n", t, side, cobText(w).c_str(), w.lv.c_str(), w.dr, w.origin,
                  E.B[(size_t)w.s].t, E.B[(size_t)w.e].t, t, side, t);
    return b;
}

// (1.1.0) the nightly's tuned thresholds, LRA-SweepCobTune-<MKT>.csv:  VERSION,1 / MARKET,<MKT> / COB_DR,<x> / LVP_DR,<x> / ASOF,<date>
// Strict: VERSION first, MARKET must match, both numbers full-token, finite and inside their bands - anything else = false and the
// defaults stay (why says which line). All or nothing.
inline bool tuneNum(const std::string& t, double lo, double hi, double& out) {
    if (t.empty() || t.size() > 12) return false;
    char* end = nullptr; const double v = std::strtod(t.c_str(), &end);
    if (!end || *end != 0 || !std::isfinite(v) || v < lo - 1e-9 || v > hi + 1e-9) return false;
    out = v; return true;
}
inline bool tune(const std::vector<std::string>& L, const std::string& market, double& cob, double& lvp, std::string& why) {
    double c = 0, l = 0; bool hc = false, hl = false, hm = false; size_t n = 0;
    for (std::string ln : L) { while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back(); if (ln.empty() || ln[0] == '#') continue;
        const size_t k = ln.find(','); if (k == std::string::npos) { why = "bad line"; return false; } const std::string a = ln.substr(0, k), b = ln.substr(k + 1);
        if (n++ == 0) { if (a != "VERSION" || b != "1") { why = "VERSION,1 must be first"; return false; } continue; }
        if (a == "MARKET") { if (b != market) { why = "another market"; return false; } hm = true; }
        else if (a == "COB_DR") { if (hc || !tuneNum(b, COB_DR_MIN, COB_DR_MAX, c)) { why = "COB_DR outside 1.5 - 2.5"; return false; } hc = true; }
        else if (a == "LVP_DR") { if (hl || !tuneNum(b, LVP_DR_MIN, LVP_DR_MAX, l)) { why = "LVP_DR outside 0.5 - 0.9"; return false; } hl = true; }
        else if (a == "ASOF") { if (b.size() > 40) { why = "bad ASOF"; return false; } }
        else { why = "unknown line " + a.substr(0, 20); return false; } }
    if (!hm || !hc || !hl) { why = "MARKET, COB_DR and LVP_DR are all needed"; return false; }
    cob = c; lvp = l; why = "nightly file"; return true;
}

inline std::string statusText(const Engine& E, const std::string& sym) {
    std::string s = std::string("lsSweepCob ") + VERSION + "\nVERSION," + VERSION + "\nMARKET," + E.mkt + "\nSYMBOL," + sym + "\nSECONDS_PER_BAR," + std::to_string(E.perSec) +
        "\nRULES,ZigZag High/Low 3 bars; ratio = wave / average of the previous 20 same-direction waves of the same session (5+; 2.22.0); Cob = a swept level (S1 S2 R1 R2 or a session key level, the pivot back beyond it - 1.89.0 as lsCobSignal, no close needed), ratio >= 1.8 and the origin at the 50-bar extreme (its low under the high of the 50-bar-low bar; mirror); Lvp = a pullback (first 3) that holds the Cob origin with ratio <= 0.7; Fail = a pullback through the origin" +
        "\nCOB_DR," + ratioText(E.cobDr, false, 1) + "\nLVP_DR," + ratioText(E.lvpDr, false, 1) + "\nBARS," + std::to_string(E.B.size()) + "\nWAVES," + std::to_string(E.W.size()) + "\nCOBS," + std::to_string(E.cobs_) + "\nCOB_NO_SR," + std::to_string(E.noSr_) + "\nLVPS," + std::to_string(E.lvps_) + "\nFAILS," + std::to_string(E.fails_) + "\nSWEEPS_NOT_AT_EXTREME," + std::to_string(E.offExt_) + "\n";
    int n = 0;
    for (size_t k = E.W.size(); k-- > 0 && n < 40;) { const Wave& w = E.W[k]; if (!w.cob && !w.lvp && !w.fail) continue; ++n;
        char b[200]; std::snprintf(b, sizeof b, "%s,%lld,%s,%.2f,%s,%.10g\n", w.cob ? "COB" : w.lvp ? "LVP" : "FAIL", E.B[(size_t)w.e].t, w.dir > 0 ? "UP" : "DN", w.dr, w.lv.empty() ? "-" : w.lv.c_str(), w.origin); s += b; }
    n = 0;   // (2.15.0) the last SoTs: the pivot candle's end, UP = a low (bullish), the thrust in points, the price it went past, the level
    for (size_t k = E.W.size(); k-- > 0 && n < 10;) { const Wave& w = E.W[k]; if (!w.sot) continue; ++n;
        char b[200]; std::snprintf(b, sizeof b, "SOT,%lld,%s,%.10g,%.10g,%s\n", E.B[(size_t)w.e].t, w.dir < 0 ? "UP" : "DN", w.th, w.thRef, w.sotLv.c_str()); s += b; }
    return s;
}
// ---- (1.38.0) THE WAVE POC (Rassul 2026-12-04 16:30 CT "bring back wave poc for the rallies and cobs and use volume profile and then identify the poc at or below
// the 38% retracement", 16:32 "it should be profiling the latest rly or cob", "add a zig zag so i can see it clearly"): the volume profile of the LATEST completed
// Rly or Cob wave on a spine at its start candle; P = the biggest volume row at or below the 38.2% retracement (bearish: at or above), its line to the right
// until a candle closes through it; a newer Rly / Cob replaces it. The host fills rows from IRT's volume at price (calc only); the layout is drawn from this.
static const double WP_DEEP = 0.80;   // (2.10.0) the 80% rule: a P deeper than this retracement moves to the next highlighted box (as the LPoc)
static const double WP_RET = 0.5;   /* (1.40.0) the profile and P: from the origin to the 50% retracement (was 0.382) */ static const int WP_MIN_W = 40, WP_MAX_W = 90, WP_ROW_PX = 3;
struct WavePoc { bool ok = false, extra = false;   /* (2.69.0) extra: here by its size or as an easier Rly (blockWaves), not a Rly / Cob / BO / BD wave of 1.0x+ */ long long ts = 0, te = 0; int s = -1, e = -1, dir = 0, endBar = -1, endWhy = 0;   /* (1.39.0) endWhy 1 touched P +- 0.2 ATR, 2 closed through, 3 one hour */ double org = 0, ext = 0, r38 = 0, pocPx = 0, pocVol = 0, maxVol = 0;
                 std::vector<std::pair<double, double> > rows; std::string why = "no Rly / Cob yet";
                 double poc0 = NAN;   // (2.10.0) P before the 80% rule moved it (NAN = not moved)
                 double lpPx = 0; long long lpLots = 0; int lpEnd = -1, lpWhy = 0; bool lpWeak = false;   // (2.60.0) weak = smaller orders, no big one
                 struct Tg { double px = 0; long long lots = 0; int end = -1, why = 0; }; Tg tg[2]; };   // (2.28.0) T1, T2: as the LPoc line's   // (2.25.0) the LPoc line: its price (0 = none), lots, the candle it ends at (-1 = still open), why (as endWhy)
static const int WB_N = 12; static const double WB_TOP = 1.5, WB_JUMP = 1.75;   // (1.70.2, Rassul 2026-12-08 11:18 CT "lets go with 1.75"; 11:16 1.8) was 1.9
struct WaveBox { double lo = 0, hi = 0, vol = 0, x = 0, jx = 0; int kind = 0; };   // kind 0 plain, 1 high volume (>= WB_TOP x the average), 2 volume jump (>= WB_JUMP x the origin-side box)
inline std::vector<WaveBox> waveBoxes(const WavePoc& P, int n = WB_N)
{
    std::vector<WaveBox> B; if (P.rows.empty() || P.dir == 0 || n < 2) return B;
    const double pmin = std::min(P.org, P.ext), pmax = std::max(P.org, P.ext); if (!(pmax > pmin)) return B;
    const double sz = (pmax - pmin) / n; B.resize((size_t)n);
    for (int i = 0; i < n; ++i) { B[(size_t)i].lo = pmin + i * sz; B[(size_t)i].hi = i == n - 1 ? pmax : pmin + (i + 1) * sz; }
    double tot = 0;
    for (const auto& r : P.rows) { if (!(r.second > 0) || r.first < pmin - sz * 0.5 || r.first > pmax + sz * 0.5) continue;
        int i = (int)std::floor((r.first - pmin) / sz); i = std::max(0, std::min(n - 1, i)); B[(size_t)i].vol += r.second; tot += r.second; }
    if (!(tot > 0)) { B.clear(); return B; }
    const double avg = tot / n;
    for (int i = 0; i < n; ++i) { WaveBox& b = B[(size_t)i]; b.x = b.vol / avg;
        const int o = P.dir > 0 ? i - 1 : i + 1;   // the neighbour on the origin side (bullish: below, bearish: above)
        if (o >= 0 && o < n && B[(size_t)o].vol > 0) b.jx = b.vol / B[(size_t)o].vol;
        b.kind = b.x >= WB_TOP ? 1 : (b.jx > WB_JUMP + 1e-9 ? 2 : 0); }   /* (1.70.3, Rassul 11:19 "it has to be greater than 1.75") strictly above */
    return B;
}
// (1.69.1) a wave is DONE when the closed engine has it, or (live view) when the next wave has already started - its extreme is then a pivot
// on the chart (the Tst / Tbo / Tpoc of its pullback are judged from it); only the newest, still-forming wave is not done
inline bool waveDone(const Engine& D, size_t k) { return k < D.W.size() && (!D.W[k].live || k + 1 < D.W.size()); }
inline int latestRlyCob(const Engine& D)
{
    for (int k = (int)D.W.size() - 1; k >= 0; --k) { const Wave& w = D.W[(size_t)k];
        if (waveDone(D, (size_t)k) && (w.rly || w.cob) && w.s >= 0 && w.e > w.s && w.e < (int)D.B.size()) return k; }
    return -1;
}
// rows (price, volume) of the wave's candles -> the POC between the origin and the 50% retracement (WP_RET; r38 holds that level); false = no row there
// (2.12.4, Rassul 2026-12-18 22:05 CT "lets update the poc just be the busiest node between the 50% and the 80%.. do you understand and would it
// identify the yellow line which is poc drawn manually", 22:1x "Strictly below 50%") P = THE BUSIEST PRICE DEEPER THAN THE 50% RETRACEMENT AND AT
// MOST 80% BACK (a price exactly on the 50% line does not count); the boxes no longer pick P (they stay drawn). Equal volume: the one nearer the
// 50%. Nothing traded in that band: the busiest price deeper than the 50% (to the origin). GC 12-18 11:33 -> 11:54 AM Rly 3661.2 -> 3674.8: P 3665.6
// (41 lots, 75% back) = his yellow line and the 1:27 PM pullback low (3668.0, 58 lots, is exactly the 50%). Was (1.71.0 - 2.12.3): the busiest
// price in the first highlighted box from the origin (2.12.3: inside it; before: it or the box above), the 80% rule, else the busiest origin -> 50%.
inline bool wavePocPick(WavePoc& P, double tick)
{
    P.ok = false; P.pocVol = P.maxVol = 0; P.poc0 = NAN; if (P.rows.empty() || !(tick > 0) || P.dir == 0) { P.why = "no volume at price"; return false; }
    P.r38 = P.ext - WP_RET * (P.ext - P.org);
    for (const auto& r : P.rows) P.maxVol = std::max(P.maxVol, r.second);
    const double span = P.ext - P.org; if (!(std::fabs(span) > 0)) { P.why = "no wave"; return false; }
    auto ret = [&](double px) { return (P.ext - px) / span; };   // 0 at the extreme, 1 at the origin (either direction)
    auto pick = [&](double deepest) { double bv = 0, bp = NAN, br = 0;
        for (const auto& r : P.rows) { if (!(r.second > 0) || !std::isfinite(r.first)) continue; const double q = ret(r.first);
            if (q <= WP_RET + 1e-7 || q > deepest + 1e-7) continue;   // strictly deeper than the 50%, at most `deepest` back
            if (r.second > bv || (r.second == bv && q < br)) { bv = r.second; bp = r.first; br = q; } }
        if (!(bv > 0)) return false;
        P.pocVol = bv; P.pocPx = bp; return true; };
    if (pick(WP_DEEP)) { P.ok = P.maxVol > 0; P.why = P.ok ? "ok (busiest 50-80%)" : "no volume"; return P.ok; }
    if (pick(1.0)) { P.ok = P.maxVol > 0; P.why = P.ok ? "ok (nothing 50-80%: busiest past 80%)" : "no volume"; return P.ok; }
    P.why = "no volume deeper than the 50% retracement"; return false;
}
// (2.12.5, Rassul 2026-12-19 04:46-04:49 CT "when i draw it manually looking at the prices below 50% , i get the yellow line", "i used irt profile tool
// , drew it from low to high and then moved the high point backward finding the poc below 50%", "go") HIS METHOD: the profile of the whole wave
// (origin -> extreme), its end moved back one candle at a time; the FIRST window whose POC (its busiest price) is deeper than the 50% retracement
// gives P - even deeper than 80% back (04:53 "even if it is deeper than 80%"). No window's POC below the 50%: wavePocPick (the busiest price
// 50-80% of the whole wave). bars = each candle's volume at price, origin first (price in ticks, lots). P.rows (the whole wave) stay for the boxes.
// GC 12-18: the 3:27 PM Rly -> 3671.0 (17 lots, the window to 3:36), the 11:33 AM Rly -> 3665.6 (41 lots, the window to 11:36) = his lines.
inline bool wavePocWalk(WavePoc& P, const std::vector<std::vector<std::pair<long long, double> > >& bars, double tick)
{
    const bool base = wavePocPick(P, tick);   // r38, maxVol and the fallback
    if (!(tick > 0) || P.dir == 0) return base;   // (2.13.7) no candles: the block and the fallback only
    const double span = P.ext - P.org; if (!(std::fabs(span) > 0)) return base;
    auto ret = [&](double px) { return (P.ext - px) / span; };
    // (05:05 "it needs to match the tool.  for a bullish pullback, i draw the low the high and drag the high point back until i get a poc below 50
    // percent") the tool's box runs from the origin to the dragged-back point - the end candle's high (bull) / low (bear): volume beyond it is not
    // counted (matters when an earlier candle of the window traded past it). Windows from the whole wave back; the first POC deeper than the 50% wins.
    // (2.13.9, Rassul 2026-12-21 11:33 CT "while you are doing this i want to piroritize the the walkback method finding the poc int he 50-80%
    // retracement level") THE ORDER: 1) the walk-back - the first window (the end moved back from the whole wave) whose POC is 50-80% back;
    // 2) no such window: the busiest price 50-80% back inside any highlighted block (green / blue); 3) wavePocPick's busiest 50-80%.
    // (was 2.13.7, 08:08 "first using the block , then walk back , then busiest price")
    // 1) THE WALK-BACK (2.13.9, Rassul 2026-12-21 11:33 CT "i want to prioritize the walkback method finding the poc in the 50-80% retracement level")
    for (int k = (int)bars.size() - 1; k >= 0; --k) {
        bool any = false; long long cap = 0;
        for (const auto& r : bars[(size_t)k]) if (r.second > 0 && std::isfinite(r.second)) { if (!any || (P.dir > 0 ? r.first > cap : r.first < cap)) cap = r.first; any = true; }
        if (!any) continue;   // a candle with no volume at price: the same window as the one before it
        std::map<long long, double> acc;
        for (int j = 0; j <= k; ++j) for (const auto& r : bars[(size_t)j]) if (r.second > 0 && std::isfinite(r.second) && (P.dir > 0 ? r.first <= cap : r.first >= cap)) acc[r.first] += r.second;
        long long pt = 0; double pv = 0;   // the window's POC; equal volume: the one nearer the 50%
        for (const auto& q : acc) if (q.second > pv || (q.second == pv && std::fabs(ret((double)q.first * tick) - 0.5) < std::fabs(ret((double)pt * tick) - 0.5))) { pv = q.second; pt = q.first; }
        // (2.13.7, Rassul 2026-12-20 08:04 CT "you need to find the 50-80% poc , first using the walk back method") only a window POC 50-80% back
        // counts (was: deeper than 50%, even past 80% - 04:53); a POC deeper than 80% (HG 12-18: the 9:06 sweep's 63 lots at the low) keeps the walk going
        if (pv > 0 && ret((double)pt * tick) > WP_RET + 1e-7 && ret((double)pt * tick) <= WP_DEEP + 1e-7) {
            P.pocPx = (double)pt * tick; P.pocVol = pv; P.ok = P.maxVol > 0;
            P.why = P.ok ? "ok (the walk-back: the POC of the window to candle " + std::to_string(k + 1) + " of " + std::to_string(bars.size()) + ")" : "no volume"; return P.ok; } }
    // 2) THE BLOCK (no window POC 50-80%)
    {   const std::vector<WaveBox> WB = waveBoxes(P); double bv = 0, bp = NAN, br = 0; const double eps = tick * 1e-3;
        for (const auto& r : P.rows) { if (!(r.second > 0) || !std::isfinite(r.first)) continue; const double q = ret(r.first);
            if (q <= WP_RET + 1e-7 || q > WP_DEEP + 1e-7) continue;
            bool inBlock = false; for (const WaveBox& b : WB) if (b.kind != 0 && r.first >= b.lo - eps && r.first <= b.hi + eps) inBlock = true;   // (08:10 "it can be any highlighted block") the green (high volume) or the blue (volume jump)
            if (!inBlock) continue;
            if (r.second > bv || (r.second == bv && q < br)) { bv = r.second; bp = r.first; br = q; } }
        if (bv > 0) { P.pocPx = bp; P.pocVol = bv; P.ok = P.maxVol > 0; P.why = P.ok ? "ok (no window POC 50-80%: the busiest price 50-80% in a highlighted block)" : "no volume"; return P.ok; } }
    if (base) P.why += " (no highlighted block 50-80%, no window POC 50-80%)";
    return base;
}
// (1.39.0) WP_TOUCH_ATR / WP_ATR_N / WP_MAX_S: the P line ends at the first candle after the wave that touches P +- 0.2 ATR(13) (bull: its low at or under
// P + 0.2 ATR; the ATR of the candles before it, Wilder), closes through P, or ends 1 hour or more after the wave's end candle; -1 = none yet
static const double WP_TOUCH_ATR = 0.2; static const int WP_ATR_N = 13; static const long long WP_MAX_S = 3600;
inline std::vector<double> wilderAtr(const Engine& D, int n)   // a[j] = the ATR(n) through candle j (0 until n candles)
{
    std::vector<double> a(D.B.size(), 0.0); double sum = 0, cur = 0;
    for (size_t j = 0; j < D.B.size(); ++j) { const Bar& b = D.B[j]; double tr = b.h - b.l;
        if (j > 0) { const double pc = D.B[j - 1].c; tr = std::max(tr, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); }
        if ((int)j < n) { sum += tr; if ((int)j == n - 1) cur = sum / n; } else cur = (cur * (n - 1) + tr) / n;
        a[j] = (int)j >= n - 1 ? cur : 0.0; }
    return a;
}
inline int wavePocEnd(const Engine& D, const WavePoc& P, int* why = nullptr)
{
    if (why) *why = 0;
    if (!P.ok || P.e < 0 || P.e >= (int)D.B.size()) return -1;
    const std::vector<double> atr = wilderAtr(D, WP_ATR_N); const long long t0 = D.B[(size_t)P.e].t;
    for (size_t j = (size_t)P.e + 1; j < D.B.size(); ++j) { const Bar& b = D.B[j]; const double a = atr[j - 1];
        if (a > 0 && (P.dir > 0 ? b.l <= P.pocPx + WP_TOUCH_ATR * a : b.h >= P.pocPx - WP_TOUCH_ATR * a)) { if (why) *why = 1; return (int)j; }
        if (P.dir > 0 ? b.c < P.pocPx : b.c > P.pocPx) { if (why) *why = 2; return (int)j; }
        if (!D.htf() && b.t - t0 >= WP_MAX_S) { if (why) *why = 3; return (int)j; } }   // (1.80.0) 3-hour: no 1-hour cap
    return -1;
}
// (2.25.0) THE LPOC LINE OF EVERY WAVE (Rassul 2026-12-26 12:08 - 12:28 CT "i want to change the liqudity rule.  i want it to match the poc rule", "there was a breakdown wave , a vpoc line , and a lpoc line", "yes and cbo waves too", "yes like that", "look for lpocs 50% to origin", "so 95% is in range and vald"; mockup lpoc_line_fit). The Liquidity column has the orders: it gets the
// profiled waves (LRA_LWV_, encLw) and answers with each wave's LPoc at every closed candle after its extreme (LRA_LWL_, decLw): the price with
// the most big orders resting deeper than the 50% retracement up to the origin. The line's rule = the POC line's (wavePocEnd): it ends at the
// first candle that comes within 0.2 ATR(13) of the LPoc OF THE CANDLE BEFORE (what stood there as price came), at that price; none in 1 hour =
// it ends there; until then it follows the LPoc. Orders gone (no LPoc any more) = no line.
struct LwPt { long long t = 0; double px = 0; long long lots = 0; bool weak = false; };   // (2.60.0) weak: "x5w"; t inside a candle (not a candle's end) = the LPoc was hit there
typedef std::map<std::pair<long long, long long>, std::vector<LwPt> > LwMap;   // (origin candle end, extreme candle end) -> the LPoc's changes
typedef std::vector<const WavePoc*> WpList;   // the newest first
inline WpList wpList(const std::map<long long, WavePoc>& all) { WpList L; for (auto it = all.rbegin(); it != all.rend(); ++it) L.push_back(&it->second); return L; }
inline std::string encLw(long long ms, const WpList& all) {
    std::string o = std::to_string(ms) + "|"; bool first = true; int n = 0; for (int x = 0; x < 2; ++x) for (const WavePoc* q : all) { if (n >= 160) break; const WavePoc& P = *q; if (P.extra != (x == 1) || P.dir == 0 || P.te <= P.ts || !(P.org > 0) || !(P.ext > 0)) continue;
        char b[140]; std::snprintf(b, sizeof b, "%s%lld,%lld,%d,%.10g,%.10g", first ? "" : ";", P.ts, P.te, P.dir > 0 ? 1 : -1, P.org, P.ext); o += b; first = false; ++n; } return o; }
inline std::string encLw(long long ms, const std::map<long long, WavePoc>& all) { return encLw(ms, wpList(all)); }
inline bool decLw(const std::string& s, long long nowMs, long long maxAgeMs, LwMap& out, std::string& why) {
    out.clear(); why.clear(); if (s.empty()) { why = "no Liquidity column 1.15.0+ on this chart"; return false; } if (s.size() > 32000) { why = "too long"; return false; }
    const auto inum = [](const std::string& x, long long& v) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; v = std::strtoll(x.c_str(), &e, 10); return e && *e == '\0'; };
    const auto num = [](const std::string& x, double& v) { if (x.empty() || x.size() > 32) return false; char* e = nullptr; v = std::strtod(x.c_str(), &e); return e && *e == '\0' && std::isfinite(v); };
    const size_t bar = s.find('|'); long long ms = -1; if (bar == std::string::npos || !inum(s.substr(0, bar), ms) || ms < 0) { why = "stamp"; return false; }
    if (nowMs < ms || nowMs - ms > maxAgeMs) { why = "stale (no Liquidity column drawing)"; return false; }
    size_t a = bar + 1; while (a < s.size()) { size_t e = s.find(';', a); if (e == std::string::npos) e = s.size(); const std::string it = s.substr(a, e - a); a = e + 1; if (it.empty()) continue;
        const size_t c = it.find(','), d = it.find(':'); long long ts = 0, te = 0; if (c == std::string::npos || d == std::string::npos || d < c || !inum(it.substr(0, c), ts) || !inum(it.substr(c + 1, d - c - 1), te) || te <= ts) { out.clear(); why = "wave"; return false; }
        std::vector<LwPt>& H = out[std::make_pair(ts, te)]; H.clear(); size_t b = d + 1; while (b < it.size()) { size_t f = it.find('/', b); if (f == std::string::npos) f = it.size(); const std::string q = it.substr(b, f - b); b = f + 1;
            const size_t g = q.find('='), x = q.find('x'); LwPt p; p.weak = q.size() > 1 && q.back() == 'w'; if (g == std::string::npos || x == std::string::npos || x < g || !inum(q.substr(0, g), p.t) || !num(q.substr(g + 1, x - g - 1), p.px) || p.px < 0 || !inum(q.substr(x + 1, q.size() - x - 1 - (p.weak ? 1 : 0)), p.lots) || p.lots < 0 || (!H.empty() && p.t <= H.back().t)) { out.clear(); why = "history"; return false; }
            H.push_back(p); if (H.size() > 200) { out.clear(); why = "history too long"; return false; } } }
    return true; }
inline LwPt lwAt(const std::vector<LwPt>& H, long long t) { LwPt v; for (const LwPt& q : H) { if (q.t > t) break; v = q; } return v; }
// (2.31.0, Rassul 2026-12-26 with two crude pictures) 20:31 CT "the cbo wave has a poc but no lpoc" (9:00-9:39: 20 lots at 80.70 rested 9:25 to 9:50, then were pulled, nothing else rested in that
// half, so the whole line went): when nothing rests there any more, the last price that held the LPoc for LP_STAY candle closes or more after the wave ended keeps its line, up to the candle that
// saw it gone (why 4). 20:39 CT "where is this purple line coming from ?" (the 9:57-10:06 down wave, passed at 10:18, got 25 lots placed at 10:29): the look ends when a candle trades past the
// wave's origin - no order placed later belongs to that wave
static const int LP_STAY = 3;
inline void waveLp1(const Engine& D, WavePoc& P, const std::vector<LwPt>& H, const std::vector<double>& atr);
// (2.60.0) the big orders first (as before); no line from them: the smaller ones (weak) too. So a big order that comes after a small one was hit still gets its line, and a Buy / Sell its level
inline void waveLp(const Engine& D, WavePoc& P, const LwMap& M, const std::vector<double>& atr) {
    P.lpPx = 0; P.lpLots = 0; P.lpEnd = -1; P.lpWhy = 0; P.lpWeak = false; if (P.e < 0 || P.e >= (int)D.B.size() || D.htf()) return;
    const auto it = M.find(std::make_pair(P.ts, P.te)); if (it == M.end() || it->second.empty()) return; const std::vector<LwPt>& H = it->second;
    bool any = false, big = false; for (const LwPt& q : H) { any = any || q.weak; big = big || (q.px > 0 && !q.weak); }
    if (!any) { waveLp1(D, P, H, atr); return; }
    if (big) { std::vector<LwPt> G = H; for (LwPt& q : G) if (q.weak) { q.px = 0; q.lots = 0; q.weak = false; } waveLp1(D, P, G, atr); if (P.lpPx > 0) return; }
    waveLp1(D, P, H, atr); }
inline void waveLp1(const Engine& D, WavePoc& P, const std::vector<LwPt>& H, const std::vector<double>& atr) {
    P.lpPx = 0; P.lpLots = 0; P.lpEnd = -1; P.lpWhy = 0; P.lpWeak = false;
    const long long t0 = D.B[(size_t)P.e].t; const auto set = [&P](const LwPt& q) { P.lpPx = q.px; P.lpLots = q.lots; P.lpWeak = q.weak; };
    LwPt run, kept; int held = 0, keptEnd = -1;   // the price now and for how many closes; the last one that stayed, and the candle that saw it gone
    const auto see = [&](int j) { const LwPt v = lwAt(H, D.B[(size_t)j].t); if (v.px > 0 && v.px == run.px) { ++held; run = v; return; } if (run.px > 0 && held >= LP_STAY) { kept = run; keptEnd = j; } run = v; held = v.px > 0 ? 1 : 0; };
    const auto stay = [&]() { if (keptEnd < 0) return; set(kept); P.lpEnd = keptEnd; P.lpWhy = 4; };
    see(P.e);
    for (int j = P.e + 1; j < (int)D.B.size(); ++j) { const Bar& b = D.B[(size_t)j]; const double a = (size_t)j - 1 < atr.size() ? atr[(size_t)j - 1] : 0; const LwPt L = run;   // what rested there as the candle before closed
        if (L.px > 0 && (P.dir > 0 ? b.l <= L.px + WP_TOUCH_ATR * a : b.h >= L.px - WP_TOUCH_ATR * a)) { set(L); P.lpEnd = j; P.lpWhy = 1; return; }
        for (const LwPt& q : H) { if (q.t >= b.t) break; if (q.t > D.B[(size_t)j - 1].t && q.px > 0) { set(q); P.lpEnd = j; P.lpWhy = 1; return; } }   // (2.60.0) came after the last close and was hit in this candle
        if (P.dir > 0 ? b.l < P.org : b.h > P.org) { stay(); return; }
        see(j);
        if (b.t - t0 >= WP_MAX_S) { if (run.px > 0) { set(run); P.lpEnd = j; P.lpWhy = 3; } else stay(); return; } }
    if (run.px > 0) set(run); else stay(); }
// (2.28.0) the target lines T1 (k 0) / T2 (k 1): the LPoc line's rule on the other side - it ends at the first later candle that comes within 0.2 ATR(13) of the
// target of the candle BEFORE, or 1 hour after the wave; until then it follows the target
inline void waveTg(const Engine& D, WavePoc& P, const LwMap& M, const std::vector<double>& atr, int k) {
    WavePoc::Tg& g = P.tg[k ? 1 : 0]; g = WavePoc::Tg(); if (P.extra || P.e < 0 || P.e >= (int)D.B.size() || D.htf()) return;   // (2.69.0) a wave that is here by its size only: POC and LPoc, no targets
    const auto it = M.find(std::make_pair(P.ts, P.te)); if (it == M.end() || it->second.empty()) return; const std::vector<LwPt>& H = it->second;
    const long long t0 = D.B[(size_t)P.e].t; const auto set = [&g](const LwPt& q) { g.px = q.px; g.lots = q.lots; };
    for (size_t j = (size_t)P.e + 1; j < D.B.size(); ++j) { const Bar& b = D.B[j]; const double a = j - 1 < atr.size() ? atr[j - 1] : 0; const LwPt L = lwAt(H, D.B[j - 1].t);
        if (L.px > 0 && (P.dir > 0 ? b.h >= L.px - WP_TOUCH_ATR * a : b.l <= L.px + WP_TOUCH_ATR * a)) { set(L); g.end = (int)j; g.why = 1; return; }
        if (b.t - t0 >= WP_MAX_S) { set(lwAt(H, b.t)); g.end = (int)j; g.why = 3; return; } }
    set(lwAt(H, D.B.back().t)); }
// (2.50.0) THE LEVEL OF A BUY / SELL (Rassul 2026-12-29 05:08 CT "we should require at least 1 level , either lpoc, vpoc, cr/ps zone with 1.5 or more  or vwap"): the swing before the trigger (the candles after the pivot before it,
// up to and with the trigger candle) reached one of these, and the trigger candle closed back on the trade's side of it:
//   Vpoc  the block profile's POC (P) of a wave in the trade's direction: a candle of the swing touched it or traded past it ((2.66.0) Rassul 2026-12-30 21:13 CT "allow touch to count"; 2.52.0 - 2.65.1: at least a tick past it), and its line was still running when the swing began (endBar in the swing). (2.52.0) before
//         that 0.2 ATR short of it was enough, and a P price had gone through long ago counted again: GC Dec 29 8:24 AM Sell, pivot 3605.8, Vpoc 3606.8 never reached, the P of the 6:51-7:09 wave named
//   LPoc  that wave's LPoc line, the same way (lpEnd in the swing, touched or traded past)
//   CR    (Sell) the options chart's call resistance zone, 1.5x or more: the strike and 0.5 ATR under it;  PS (Buy) the put support zone: the strike and 0.5 ATR over it - as posted while the swing's candles formed (BsZ)
// The close over (Buy) / under (Sell) the Session VWAP is asked before that (bsSide); touching the VWAP is not a level (2.51.0).
//   LnPoc  (2.58.0) the prior session's POC / LPoc (SessPocs.h: APoc, LnPoc, DyPoc, ALPoc, LnLPoc, DyLPoc): touched or traded past by a candle of the swing while its line stood
// (2.66.0 review) back = the close at least one tick on the trade's side: a close exactly on the level is not (off 0.25 ticks the float close let about half of those through).
// The badge names the furthest one reached. "" = none.
struct BsZ { long long t = 0; double cr = 0, ps = 0, atr = 0; int src = 0; };   // src (2.56.0): 0 = the pullback's (Options Profile), 1 = the day's (Limit Profile)   // t: the END time of the last closed candle when it was read; cr / ps 0 = none
static const double BS_ZONE_ATR = 0.5; static const long long BS_WAVE_S = 3 * 3600;
// (2.58.0, Rassul 2026-12-29 16:05 CT "for there to be a sell signals , the last signal should have been a  BD not a BO") THE LAST BREAKOUT: a Sell needs the newest BO / CBO / BD / CBD at or before its candle to be a
// BD / CBD, a Buy a BO / CBO (Rly does not count). A CBO / CBD counts from the candle whose close made it one. 0 = none yet. Past signals (ES CL GC NQ, Sep 4 - Dec 28, 2,414 without a level check): 19% had it against them;
// ES CL GC Buys against it reached 1R first 36% (123) v 47% (549), Sells 52% (142) v 54% (478)
#ifndef SWC_BS_BRK
#define SWC_BS_BRK 1      // 0 = without this rule
#endif
// (2.66.0) 1 = an LPoc of smaller orders only (drawn when a wave has no big one) is a level of a Buy / Sell too; 0 = big orders only (2.60.0)
#ifndef SWC_BS_SMALL
#define SWC_BS_SMALL 0
#endif
inline int lastBrk(const Engine& D, int i) { int k = -1, d = 0; for (const BrkSig& g : D.brk) { const int at = g.cbo ? std::max(g.bar, g.ok) : g.bar; if (at >= 0 && at <= i && at >= k) { k = at; d = g.dir; } } return d; }
inline std::string bsLevel(const Engine& D, int i, const std::map<long long, WavePoc>& W, const std::vector<double>& atr, const std::vector<BsZ>& Z, bool* pend = nullptr, const std::vector<spc::Pk>* sp = nullptr) {
    if (pend) *pend = false; const int d = bsSide(D, i); if (!d || (size_t)i >= D.rr.pUp.size() || (size_t)i >= D.rr.pDn.size()) return std::string();
    const std::vector<int>& own = d > 0 ? D.rr.pUp : D.rr.pDn; const std::vector<int>& oth = d > 0 ? D.rr.pDn : D.rr.pUp;   // pUp: the newest DOWN pivot, pDn: the newest UP pivot (RangeRLogic)
    if (SWC_BS_BRK && !D.brk.empty() && lastBrk(D, i) != d) { if (pend && i == (int)D.B.size() - 1) *pend = true; return std::string(); }   // (review) D.brk knows closed candles only: whether the newest candle is itself the BD / BO shows when the next one opens - wait, never write "-" before that. (2.58.0) the last breakout went the other way
    const int pv = own[(size_t)i]; if (pv < 0 || pv > i) return std::string(); int a = oth[(size_t)pv]; if (a < 0 || a >= pv) a = std::max(0, pv - 3); if (a >= i) return std::string();
    const auto X = [&](int j) { return d > 0 ? D.B[(size_t)j].l : D.B[(size_t)j].h; }; const double c = D.B[(size_t)i].c; const long long ti = D.B[(size_t)i].t;
    std::string nm; double best = 0; const auto take = [&](double px, const char* s) { if (nm.empty() || (px - best) * d < -1e-9) { nm = s; best = px; } };   // the furthest: the lowest for a Buy, the highest for a Sell
    for (auto it = W.rbegin(); it != W.rend(); ++it) { const WavePoc& P = it->second; if (P.dir != d || P.e < 0 || P.e > pv || P.te > ti || ti - P.te > BS_WAVE_S) continue;
        if (!P.ok) { if (pend && ti - P.te <= WP_MAX_S) *pend = true; continue; }
        const int j0 = std::max(a, P.e) + 1;
        const auto past = [&](double px) { for (int j = j0; j <= i; ++j) if ((X(j) - px) * d <= 0.5 * D.tick) return true; return false; };   // (2.66.0) at the line or past it; was: a tick or more past it
        if (P.pocPx > 0 && (P.endWhy == 1 || P.endWhy == 2) && P.endBar >= j0 && P.endBar <= i && D.B[(size_t)P.endBar].t - P.te <= WP_MAX_S && (c - P.pocPx) * d > 0.5 * D.tick && past(P.pocPx)) take(P.pocPx, "Vpoc");
        if (P.lpPx > 0 && (!P.lpWeak || SWC_BS_SMALL) && P.lpWhy == 1 && P.lpEnd >= j0 && P.lpEnd <= i && D.B[(size_t)P.lpEnd].t - P.te <= WP_MAX_S && (c - P.lpPx) * d > 0.5 * D.tick && past(P.lpPx)) take(P.lpPx, "LPoc"); }
    double x = X(a + 1); for (int j = a + 2; j <= i; ++j) x = d > 0 ? std::min(x, X(j)) : std::max(x, X(j));
    for (const BsZ& z : Z) { if (z.t < D.B[(size_t)a].t || z.t >= ti) continue; const double k = d > 0 ? z.ps : z.cr; if (k > 0 && z.atr > 0 && (c - k) * d > 1e-9 && (x - (k + d * BS_ZONE_ATR * z.atr)) * d <= 1e-9) take(k, d > 0 ? "PS" : "CR"); }
    if (sp && !sp->empty()) { double px = 0; const std::string s = spc::swept(*sp, d, D.tick, c, D.perSec > 0 ? D.perSec : 180, [&](const std::function<void(long long, double, double)>& f) { for (int j = a + 1; j <= i; ++j) f(D.B[(size_t)j].t, D.B[(size_t)j].l, D.B[(size_t)j].h); }, px); if (!s.empty()) take(px, s.c_str()); }   // (2.58.0) the prior session's
    return nm; }
// LRA_OPZ_ from the Options Profile of the same chart: "<ms>|<CR>|<PS>|<ATR>" (prices on this chart, 0 = none at 1.5x)
inline bool decOpz(const std::string& s, long long nowMs, long long maxAgeMs, BsZ& z) {
    z = BsZ(); if (s.empty() || s.size() > 160) return false; std::vector<std::string> x; size_t p = 0; for (;;) { const size_t q = s.find('|', p); x.push_back(s.substr(p, q == std::string::npos ? std::string::npos : q - p)); if (q == std::string::npos || x.size() > 4) break; p = q + 1; }
    if (x.size() != 4 || x[0].empty()) return false; char* e = nullptr; const long long ms = std::strtoll(x[0].c_str(), &e, 10); if (!e || *e || ms < 0 || nowMs < ms || nowMs - ms > maxAgeMs) return false;
    double v[3]; for (int k = 0; k < 3; ++k) { if (x[(size_t)k + 1].empty()) return false; e = nullptr; v[k] = std::strtod(x[(size_t)k + 1].c_str(), &e); if (!e || *e || !std::isfinite(v[k]) || v[k] < 0) return false; }
    z.cr = v[0]; z.ps = v[1]; z.atr = v[2]; return true; }
// (2.55.0, the review of 2026-12-29) the PC's clock against the candles: how late (seconds) each new candle was first seen after its start, the least of the last 20 = how far the clock (or the feed) is off.
// Until one candle was seen to open: not known (ok() false) - then a signal waits for the next candle
struct BsClock { std::vector<long long> q; bool ok() const { return !q.empty(); } long long off() const { long long m = 0; for (size_t i = 0; i < q.size(); ++i) m = i ? std::min(m, q[i]) : q[i]; return m; }
    void opened(long long local, long long start) { const long long d = local - start; if (d < -170 || d > 170) return; q.push_back(d); if (q.size() > 20) q.erase(q.begin()); } };
// (2.54.0) LRA_BSG_, the Signal column's badge: "<ms>|<1 / -1>|<Vpoc | LPoc | CR | PS>|<the signal candle's close>|<its END time>|<ms it goes, 15 minutes after that END>"; "<ms>|0" = none now
static const long long SIG_SHOW_S = 15 * 60;
inline std::string encSig(long long ms, int d, const std::string& nm, double c, long long t, long long msEnd) { char b[160]; if (!d || nm.empty() || ms >= msEnd) std::snprintf(b, sizeof b, "%lld|0", ms); else std::snprintf(b, sizeof b, "%lld|%d|%s|%.10g|%lld|%lld", ms, d > 0 ? 1 : -1, nm.c_str(), c, t, msEnd); return b; }
inline long long sigLive(const std::string& s, long long ms) { long long m = 0, t = 0, e = 0; int d = 0; char nm[8] = { 0 }; double c = 0; return std::sscanf(s.c_str(), "%lld|%d|%7[^|]|%lf|%lld|%lld", &m, &d, nm, &c, &t, &e) == 6 && ms < e ? t : 0; }   // the END time of the signal a post still shows; 0 = none
// the newest Buy / Sell with a level that is decided (done: its candle has closed) and closed less than 15 minutes ago (now, local seconds); false = none
template <class F> bool newestSig(const std::map<long long, std::pair<int, std::string> >& M, long long now, long long& t, int& d, std::string& nm, F done) {
    for (auto it = M.rbegin(); it != M.rend(); ++it) { if (it->first > now || it->second.second.empty() || !it->second.first || !done(it->first)) continue; if (now - it->first >= SIG_SHOW_S) return false; t = it->first; d = it->second.first; nm = it->second.second; return true; } return false; }
// the record of the decided ones, so a badge never changes after a restart: "<candle END, local seconds>,<1 / -1>,<Vpoc | LPoc | CR | PS | ->,<close>"; the first line of a candle counts
typedef std::map<long long, std::pair<int, std::string> > BsRec;
inline std::string bsLine(long long t, int d, const std::string& nm, double c) { char b[96]; std::snprintf(b, sizeof b, "%lld,%d,%s,%.10g\n", t, d > 0 ? 1 : -1, nm.empty() ? "-" : nm.c_str(), c); std::string o = b; if (nm.empty()) o.insert(o.size() - 1, ",2"); return o; }   // (2.66.0) ",2" = no level by the touch rule; one without it was decided by the rule before
inline void bsParse(const std::string& txt, BsRec& R) {
    size_t p = 0; while (p < txt.size()) { size_t q = txt.find('\n', p); if (q == std::string::npos) break; const std::string l = txt.substr(p, q - p); p = q + 1;   // a line without its end: still being written
        const size_t a = l.find(','), b = a == std::string::npos ? a : l.find(',', a + 1), c = b == std::string::npos ? b : l.find(',', b + 1); if (c == std::string::npos) continue;
        char* e = nullptr; const std::string t0 = l.substr(0, a), d0 = l.substr(a + 1, b - a - 1), n0 = l.substr(b + 1, c - b - 1); const long long t = std::strtoll(t0.c_str(), &e, 10); if (t0.empty() || !e || *e || t <= 0 || (d0 != "1" && d0 != "-1")) continue;
        if (n0 != "Vpoc" && n0 != "LPoc" && n0 != "CR" && n0 != "PS" && n0 != "-" && !spc::isName(n0)) continue; R.emplace(t, std::make_pair(d0 == "1" ? 1 : -1, n0 == "-" && l.size() > c + 2 && l.compare(l.size() - 2, 2, ",2") == 0 ? std::string() : n0)); } }   // "-" = no level by the rule before 2.66.0: worked out again (SweepCob.cpp bsStep)
// (1.39.0) LRA_WPC_ for the Limit Profile: "<dir>,<P>,<38.2%>,<ended 0/1>,<wave start>,<wave end>" (prices; the times = the candles' END, local seconds)
inline std::string wpcText(const WavePoc& P)
{
    if (!P.ok) return std::string();
    char b[160];
    std::snprintf(b, sizeof b, "%d,%.10g,%.10g,%d,%lld,%lld", P.dir > 0 ? 1 : -1, P.pocPx, P.r38, P.endBar >= 0 ? 1 : 0, P.ts, P.te); return b;
}
inline std::string wpPrice(double px, double tick)
{
    int dec = 0; double t = tick; while (dec < 6 && std::fabs(t - std::round(t)) > 1e-7) { t *= 10; ++dec; }
    char b[32]; std::snprintf(b, sizeof b, "%.*f", dec, px); return b;
}
// (1.99.3) THE 3-HOUR LEVELS ON THE 3-MINUTE CHART (Rassul 2026-12-15 08:09-08:17 CT, mockup v1.1): Price Wave HTF posts the wave its Liquidity
// column profiles - its P (the volume POC of the Rly / Cob or the wave over 3 ATR) and the column's LPoc with that LPoc's box (the column's 12 boxes
// from the origin) and the 3-hour ATR(14) - as LRA_HTL_ keyed by the SYMBOL only (no bar size, no chart: the 3-minute chart of the same contract
// reads it): "<ms>|<dir>|<origin>|<extreme>|<P>|<LPoc>|<box lo>|<box hi>|<ATR>|<active>" (0 = none for P / LPoc / box). The 3-minute Price Wave
// draws them in dark blue: the LPoc dashed, P solid, thin; the LPoc box a faint band; a label right of the last candle with the distance from the
// last close in points and 3-hour ATR; within HTFLV_AT_ATR (0.20, the 3-hour Tpoc / TLpoc allowance) the line thickens and the label reads "AT";
// a level off the pane = an arrow label at its top / bottom edge.
struct HtfLv { bool ok = false; int dir = 0, act = 0; double org = 0, ext = 0, P = 0, lpoc = 0, bLo = 0, bHi = 0, atr = 0; long long ms = -1; };
static const unsigned C_HTFLV = 0x001D4ED8, C_HTFLV_BAND = 0x00112F82;   // dark blue; the band a dimmer blue, drawn translucent by the host (review L6)
constexpr double HTFLV_BAND_MAX = 0.35;   // (review L6) no band when the LPoc box is over 35% of the pane tall (a blue wash over the candles)
constexpr double HTFLV_AT_ATR = 0.20;
inline std::string encHtl(long long ms, const HtfLv& h)
{
    char b[300]; std::snprintf(b, sizeof b, "%lld|%d|%.10g|%.10g|%.10g|%.10g|%.10g|%.10g|%.10g|%d", ms, h.dir, h.org, h.ext, h.P, h.lpoc, h.bLo, h.bHi, h.atr, h.act ? 1 : 0);
    return b;
}
inline bool decHtl(const std::string& s, long long nowMs, long long maxAgeMs, HtfLv& out, std::string& why)
{
    out = HtfLv(); why.clear();
    if (s.empty()) { why = "no 4-hour Price Wave"; return false; }
    if (s.size() > 400) { why = "too long"; return false; }
    std::vector<std::string> f; size_t a = 0; for (;;) { const size_t c = s.find('|', a); f.push_back(s.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos || f.size() > 11) break; a = c + 1; }
    if (f.size() != 10) { why = "fields"; return false; }
    auto num = [](const std::string& x, double& v) { if (x.empty() || x.size() > 32) return false; char* e = nullptr; v = std::strtod(x.c_str(), &e); return e && *e == '\0' && std::isfinite(v); };
    auto inum = [](const std::string& x, long long& v) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; v = std::strtoll(x.c_str(), &e, 10); return e && *e == '\0'; };
    HtfLv h; long long ms = -1, d = 0, act = 0;
    if (!inum(f[0], ms) || ms < 0) { why = "stamp"; return false; }
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > maxAgeMs)) { why = "stale (no 4-hour chart drawing)"; return false; }
    if (!inum(f[1], d) || (d != 1 && d != -1)) { why = "direction"; return false; }
    if (!num(f[2], h.org) || !num(f[3], h.ext) || !(h.org > 0) || !(h.ext > 0) || (d > 0 ? !(h.ext > h.org) : !(h.ext < h.org))) { why = "prices"; return false; }
    if (!num(f[4], h.P) || !num(f[5], h.lpoc) || !num(f[6], h.bLo) || !num(f[7], h.bHi) || !num(f[8], h.atr) || h.P < 0 || h.lpoc < 0 || h.bLo < 0 || h.bHi < h.bLo || h.atr < 0) { why = "levels"; return false; }
    if (!inum(f[9], act) || (act != 0 && act != 1)) { why = "active"; return false; }
    const double lo = std::min(h.org, h.ext), hi = std::max(h.org, h.ext), m = hi - lo;   // the levels lie in the wave (a little tolerance)
    auto inWave = [&](double x) { return x == 0 || (x >= lo - 0.01 * m && x <= hi + 0.01 * m); };
    if (!inWave(h.P) || !inWave(h.lpoc) || !inWave(h.bLo) || !inWave(h.bHi)) { why = "levels outside the wave"; return false; }
    if (!(h.P > 0) && !(h.lpoc > 0)) { why = "no P / LPoc yet"; return false; }
    h.dir = (int)d; h.act = (int)act; h.ms = ms; h.ok = true; out = h; return true;
}
// the label text of one level: "3H LPoc 3775.1 · +9.3 · 0.28 ATR" ("· AT" within HTFLV_AT_ATR; no ATR part without an ATR)
inline std::string htfLvText(const char* nm, double px, double lastC, double atr, double tick, bool at)
{
    const double d = px - lastC; char b[64];
    std::string t = std::string("4H ") + nm + " " + wpPrice(px, tick);
    if (at) return t + " \xB7 AT";
    std::snprintf(b, sizeof b, " \xB7 %s%s", d >= 0 ? "+" : "-", wpPrice(std::fabs(d), tick).c_str()); t += b;
    if (atr > 0) { std::snprintf(b, sizeof b, " \xB7 %.2f ATR", std::fabs(d) / atr); t += b; }
    return t;
}
struct HtfLvDraw { std::vector<Prim> p; int bandY0 = -1, bandY1 = -1, bandX0 = 0, bandX1 = 0; };
// the layout: lines from the pane's left to the last candle; labels right of it when they fit before labR (the price area's right edge, left of the
// other indicators' columns: review H1) and clear of the boxes other indicators drew (v.keep); else the short form there; else the full label
// right-aligned to end at the last candle, over its line (as the 3-minute P label). Every label stays inside the pane (a free row searched down,
// then up: review M3); a label with no room is left out, never a blank box. At AT the dashed LPoc line is two 1 px dashed lines (a dashed pen
// wider than 1 px draws solid in Windows: review H2). Nothing when lastC is not finite.
inline HtfLvDraw htfLvLayout(const HtfLv& h, const View& v, double lastC, double tick, int labR = -1)
{
    HtfLvDraw o; if (!h.ok || !v.Y || !std::isfinite(lastC) || !(lastC > 0) || !(tick > 0)) return o;
    const int xl = v.l, xr = std::max(v.l + 10, v.lastX), th = v.textH + 2;
    const int R = std::min(v.r, labR > v.l ? labR : v.r) - 2;   // a label ends by here
    auto tw = [&](const std::string& s) { return (v.textW ? v.textW(s) : (int)s.size() * 7) + 10; };
    auto clearOf = [&](int x0, int y0, int x1, int y1) { for (const Prim& q : v.keep) if (q.x1 >= x0 && q.x0 <= x1 && q.y1 >= y0 && q.y0 <= y1) return false; return true; };
    std::vector<std::pair<int, int> > used;   // label rows taken (y0, y1)
    const int ylo = v.t + 1, yhi = v.b - th - 1;
    auto freeNear = [&](int y) {   // a free label row near y inside the pane: y, then down / up by a row; INT_MIN = none
        if (yhi < ylo) return INT_MIN;
        auto cl = [&](int yy) { return std::max(ylo, std::min(yhi, yy)); };
        auto ok = [&](int yy) { for (const auto& u : used) if (yy + th >= u.first && yy <= u.second) return false; return true; };
        const int y0 = cl(y);
        for (int k = 0; k < 10; ++k) for (int sg = 1; sg >= -1; sg -= 2) { if (k == 0 && sg < 0) continue; const int yy = cl(y0 + sg * k * (th + 2)); if (ok(yy)) return yy; }
        return INT_MIN; };
    auto put = [&](const std::string& t, int x0, int w, int yy) {
        used.push_back(std::make_pair(yy, yy + th));
        Prim f; f.k = 0; f.x0 = x0; f.x1 = x0 + w; f.y0 = yy; f.y1 = yy + th; f.col = C_HTFLV; o.p.push_back(f);
        Prim tx; tx.k = 1; tx.s = t; tx.col = 0x00FFFFFF; tx.x0 = x0; tx.x1 = x0 + w; tx.y0 = yy; tx.y1 = yy + th; tx.ctr = true; o.p.push_back(tx); };
    if (h.bHi > h.bLo && h.lpoc > 0) { int y0 = (int)std::lround(v.Y(h.bHi)), y1 = (int)std::lround(v.Y(h.bLo)); if (y0 > y1) std::swap(y0, y1);
        y0 = std::max(y0, v.t); y1 = std::min(y1, v.b);
        if (y1 > y0 && (double)(y1 - y0) <= HTFLV_BAND_MAX * (double)(v.b - v.t)) { o.bandY0 = y0; o.bandY1 = y1; o.bandX0 = xl; o.bandX1 = xr; } }
    struct L { const char* nm; double px; bool dash; };
    const L lv[2] = { { "LPoc", h.lpoc, true }, { "P", h.P, false } };
    for (const L& q : lv) { if (!(q.px > 0)) continue;
        const bool at = h.atr > 0 && std::fabs(q.px - lastC) <= HTFLV_AT_ATR * h.atr + 1e-9;
        const int y = (int)std::lround(v.Y(q.px));
        if (y < v.t || y > v.b) {   // off the pane: an arrow label at that edge (right of the last candle, else ending at it)
            const bool up = y < v.t; const std::string t = std::string(up ? "\x5E " : "v ") + htfLvText(q.nm, q.px, lastC, h.atr, tick, false);
            const int w = tw(t); int x0 = xr + 6; if (x0 + w > R) x0 = std::max(xl + 2, xr - 2 - w);
            const int yy = freeNear(up ? v.t + 2 : v.b - th - 2); if (yy != INT_MIN) put(t, x0, w, yy);
            continue; }
        if (q.dash && at) {   // AT: the dashed line thicker = two 1 px dashed lines
            for (int d = 0; d < 2; ++d) { Prim ln; ln.k = 2; ln.x0 = xl; ln.x1 = xr; ln.y0 = ln.y1 = std::min(v.b, y + d); ln.col = C_HTFLV; ln.dash = true; ln.thin = true; o.p.push_back(ln); } }
        else { Prim ln; ln.k = 2; ln.x0 = xl; ln.x1 = xr; ln.y0 = ln.y1 = y; ln.col = C_HTFLV; ln.dash = q.dash; ln.thin = !at; o.p.push_back(ln); }
        const std::string full = htfLvText(q.nm, q.px, lastC, h.atr, tick, at), shrt = std::string("4H ") + q.nm + (at ? " AT" : "");
        bool done = false;
        for (const std::string& t : { full, shrt }) { const int w = tw(t), x0 = xr + 6; if (x0 + w > R) continue;   // right of the last candle
            const int yy = freeNear(y - th / 2); if (yy == INT_MIN || !clearOf(x0, yy, x0 + w, yy + th)) continue;
            put(t, x0, w, yy); done = true; break; }
        if (!done) { const int w = tw(full), x0 = std::max(xl + 2, xr - 2 - w);   // ending at the last candle, over its line
            const int yy = freeNear(y - th - 2); if (yy != INT_MIN) put(full, x0, w, yy); } }
    return o;
}
// the record Price Wave HTF posts for the wave its column profiles (P: the Rly / Cob's Wave POC or the big wave's block-profile P; the LPoc only
// when the column's record is for this wave; its box = the column's box holding it: 12 from the origin)
inline HtfLv htfLvOf(int dir, double org, double ext, double P, const LpFeed& F, double tick, double atr, bool act)
{
    HtfLv h; if (dir == 0 || !(org > 0) || !(ext > 0)) return h;
    h.dir = dir; h.org = org; h.ext = ext; h.P = P > 0 && std::isfinite(P) ? P : 0; h.atr = atr > 0 && std::isfinite(atr) ? atr : 0; h.act = act ? 1 : 0;
    const double tk = tick > 0 ? tick : 0.25;
    const bool mine = F.dir == dir && !F.h.empty() && std::fabs(F.org - org) <= 0.5 * tk && std::fabs(F.ext - ext) <= 0.5 * tk;
    if (mine) { const double L = F.h.back().second; const double span = std::fabs(ext - org), bs = span / 12.0;
        if (L > 0 && std::isfinite(L) && bs > 0) { const double d = std::fabs(L - org); int i = (int)std::floor(d / bs + 1e-9); if (i > 11) i = 11; if (i < 0) i = 0;
            h.lpoc = L; const double a = org + (double)dir * bs * i, b = org + (double)dir * bs * (i + 1); h.bLo = std::min(a, b); h.bHi = std::max(a, b); } }
    h.ok = h.P > 0 || h.lpoc > 0; return h;
}
// (1.99.4) THE DELTA ARROW (Rassul 2026-12-15 09:18 CT "For the pullbacks, I want to implement a buy or sell trigger which is based on delta. If there
// is a tpoc or tlpoc that is a bullish , and the candle low is below the high of the dnpivot and has positive delta , give a buy signal. 1 signal per
// pivot ... The idea is that aggressive buyers are buying the poc or lpoc", his picks "Pivot candle + next 3", "Any positive delta but also indicate the
// change in delta ratio", "Small arrow only", 09:28 "Delta ratio, also make sure to indicate this on bars that react from htf poc and liquidity poc",
// "A pivot at the 3H level", "\"3H\" before the ratio", 09:31-09:32 the 3-hour chart too, "Yes show mockup"; delta-trigger-mockup v1.2):
//   after a bullish Tpoc / TLpoc (a DOWN pullback testing P or the LPoc): from its pivot candle and the next DT_LOOK, the first candle whose low is
//   below the pivot candle's high with positive delta (buy volume over sell volume) = a small green up arrow under it; bearish = the mirror (high
//   above the up-pivot candle's low, negative delta, red down arrow over it); one per pivot; none when a later candle takes out the pivot extreme
//   first. Next to it the delta ratio: the candle's |delta| / the average |delta| of the DT_AVG candles before it ("1.3x"). On a 3-minute chart a
//   pivot (any wave end) within HTFLV_AT_ATR of the 3-hour P or LPoc (LRA_HTL_) gets the same arrow with "3H 1.3x" (the last DT_H3_BACK candles:
//   the 3-hour levels have no history; review S3: only pivots after the 3-minute candle that printed the 3-hour wave's extreme, and only a wave that
//   came to the level from outside its band). On a 3-hour chart: its own Tpoc / TLpoc. Closed candles only; the live view (it may move with the wave).
constexpr int DT_LOOK = 3, DT_AVG = 20, DT_H3_BACK = 160;
static const unsigned C_DT_UP = 0x0022C55E, C_DT_DN = 0x00EF4444;
struct DtMark { int i = -1, j = -1, dir = 0; long long pt = 0, tt = 0; double d = 0, x = 0; bool h3 = false; bool cobPar = false; long long cobT = 0; };   // (2.0.9 review H2) cobT: that Cob's candle (the gate judges the arrow there)   // (2.0.4 review M1) cobPar: a Tpoc / TLpoc pullback of a Cob (the daily-only gate)
// the trigger for the pivot candle i (bull = a down pullback's low); dl = each closed candle's delta by its end time (missing / NaN = unknown)
inline bool dtTrigger(const Engine& D, const std::map<long long, double>& dl, int i, bool bull, int nClosed, DtMark& m) {
    if (i < 0 || i >= nClosed || nClosed > (int)D.B.size()) return false;
    const Bar& pv = D.B[(size_t)i];
    const bool ds = D.rrGate && D.rr.ds;   // (2.23.0) no 4-candle limit: until a newer pivot
    for (int j = i; (ds || j <= i + DT_LOOK) && j < nClosed; ++j) {
        if (ds && j > i && !trigPivot(D, j, bull ? 1 : -1, i)) return false;
        const Bar& b = D.B[(size_t)j];
        if (j > i && (bull ? b.l < pv.l : b.h > pv.h)) return false;   // the pivot extreme taken out first
        // (2.9.0, Rassul 2026-12-18 10:5x CT "Trigger only" for the delta arrow - "we will use this as a universal trigger ... anywhere we use a trgger")
        // the arrow candle = THE UNIVERSAL TRIGGER on this pivot (RangeRLogic's R: expansion after contraction, colour, pivot, strong close); delta is no
        // longer required (1.99.4 - 2.8.0: low past the pivot candle's high / low with positive / negative delta); the ratio is still shown when known
        const auto it = dl.find(b.t); const double d = (it != dl.end() && std::isfinite(it->second)) ? it->second : NAN;
        if (D.rrGate) { if (!trigR(D, j, bull ? 1 : -1, i)) continue; }
        else if (!std::isfinite(d) || !(bull ? b.l < pv.h : b.h > pv.l) || !(bull ? d > 0 : d < 0)) continue;   // rrGate off (tests only): the 1.99.4 delta rule
        double s = 0; int n = 0;
        for (int k = std::max(0, j - DT_AVG); k < j; ++k) { const auto q = dl.find(D.B[(size_t)k].t); if (q != dl.end() && std::isfinite(q->second) && D.B[(size_t)k].v > 0) { s += std::fabs(q->second); ++n; } }
        m.i = i; m.j = j; m.dir = bull ? 1 : -1; m.pt = pv.t; m.tt = b.t; m.d = std::isfinite(d) ? d : 0; m.x = std::isfinite(d) && n > 0 && s > 0 ? std::fabs(d) / (s / n) : 0; return true; }
    return false;
}
inline std::vector<DtMark> deltaMarks(const Engine& D, const std::map<long long, double>& dl, const HtfLv* h3, int nClosed) {
    std::vector<DtMark> out; std::set<int> piv; if (nClosed > (int)D.B.size()) nClosed = (int)D.B.size();
    for (size_t k = 0; k < D.W.size(); ++k) { const Wave& p = D.W[k];
        if (!(p.tpoc || p.tlpoc) || p.e < 0 || p.e >= nClosed || piv.count(p.e)) continue;   // (1.99.8) a live (provisional) pivot too: the arrow can go when the ZigZag redraws, as the Tpoc / TLpoc badge
        piv.insert(p.e); DtMark m; if (dtTrigger(D, dl, p.e, p.dir < 0, nClosed, m)) { if (p.bkoT == 0) { const int par = pullParent(D, k); m.cobPar = par >= 0 && D.W[(size_t)par].cob; if (m.cobPar && D.W[(size_t)par].e >= 0 && D.W[(size_t)par].e < (int)D.B.size()) m.cobT = D.B[(size_t)D.W[(size_t)par].e].t; } out.push_back(m); } }
    if (h3 && h3->ok && h3->atr > 0 && std::isfinite(h3->atr)) {
        const double tol = HTFLV_AT_ATR * h3->atr;
        int h3From = -1;   // (review S3) the last closed candle that printed the 3-hour wave's extreme (its high / low within half a tick... a 1e-6 band); none in view = the 160-candle limit only
        for (int i = nClosed - 1; i >= 0 && i >= nClosed - 4000; --i) { const Bar& q = D.B[(size_t)i]; if (h3->dir > 0 ? q.h >= h3->ext - 1e-6 * std::fabs(h3->ext) : q.l <= h3->ext + 1e-6 * std::fabs(h3->ext)) { h3From = i; break; } }
        for (const Wave& w : D.W) {
            if (w.e < 0 || w.e >= nClosed || w.e < nClosed - DT_H3_BACK || w.dir == 0 || piv.count(w.e)) continue;   // (1.99.8) live pivots too
            if (w.e <= h3From || w.s < 0 || w.s >= nClosed) continue;   // (review S3) only after the 3-hour extreme printed on this chart
            const double px = w.dir < 0 ? D.B[(size_t)w.e].l : D.B[(size_t)w.e].h, st = w.dir < 0 ? D.B[(size_t)w.s].h : D.B[(size_t)w.s].l; bool hit = false;
            for (const double lv : { h3->P, h3->lpoc }) if (lv > 0 && std::fabs(px - lv) <= tol + 1e-9 && (w.dir < 0 ? st > lv + tol : st < lv - tol)) hit = true;   // (review S3) the wave came to the level from outside its band
            if (!hit) continue;
            piv.insert(w.e); DtMark m; if (dtTrigger(D, dl, w.e, w.dir < 0, nClosed, m)) { m.h3 = true; out.push_back(m); } } }
    return out;
}
inline std::string dtText(const DtMark& m) { if (!(m.x > 0)) return m.h3 ? std::string("4H") : std::string(); char b[24]; std::snprintf(b, sizeof b, "%s%.1fx", m.h3 ? "4H " : "", std::min(99.9, m.x)); return b; }   // (review L2) no earlier delta: no ratio
// the arrow (a 6-px filled triangle) under the trigger candle's low (bullish) / over its high (bearish) with its ratio beside it, placed as ONE unit
// (review S2): below / above every badge already at that candle (ours: Z, the 3-hour labels - review S1 - pass them in Z; the other indicators':
// v.keep); the ratio right of the arrow, or left of it when it would pass labR (the price area's right edge: the other indicators' columns);
// a unit still on something after the moves is left out (review L10)
inline std::vector<Prim> dtLayout(const std::vector<DtMark>& M, const Engine& D, const View& v, const std::vector<Prim>& Z, int labR = -1) {
    std::vector<Prim> o; if (!v.Y || !v.X || D.B.empty()) return o;
    const int R = std::min(v.r, labR > v.l ? labR : v.r) - 2, H = std::max(8, v.textH);
    for (const DtMark& m : M) {
        int j = -1; { auto it = std::lower_bound(D.B.begin(), D.B.end(), m.tt, [](const Bar& b, long long t) { return b.t < t; }); if (it != D.B.end() && it->t == m.tt) j = (int)(it - D.B.begin()); }
        if (j < 0 || j < v.first || j > v.last) continue;
        const Bar& b = D.B[(size_t)j]; const int cx = (int)std::lround(v.X(j)), hw = 5; const bool up = m.dir > 0;
        const std::string t = dtText(m); const int tw = t.empty() ? 0 : (v.textW ? v.textW(t) : (int)t.size() * 7) + 2;
        int ux0 = cx - hw, ux1 = cx + hw;                       // the unit's x range: the arrow + its text
        bool right = true;
        if (tw > 0) { if (cx + hw + 2 + tw <= R) ux1 = cx + hw + 2 + tw; else { right = false; ux0 = cx - hw - 2 - tw; } }
        if (ux0 < v.l || ux1 > R) continue;
        int y = up ? (int)std::lround(v.Y(b.l)) + 3 : (int)std::lround(v.Y(b.h)) - 3;   // the unit's edge nearest the candle
        auto box = [&](int yy, int& a, int& z) { if (up) { a = yy; z = yy + H; } else { a = yy - H; z = yy; } };
        auto hits = [&](const Prim& q, int a, int z) { if (q.k != 0 && q.k != 1) return false; const int qa = std::min(q.y0, q.y1), qz = std::max(q.y0, q.y1);
            return q.x1 >= ux0 && q.x0 <= ux1 && qz >= a && qa <= z; };
        for (int pass = 0; pass < 6; ++pass) { bool moved = false; int a = 0, z = 0; box(y, a, z);
            auto bump = [&](const Prim& q) { if (!hits(q, a, z)) return; const int qa = std::min(q.y0, q.y1), qz = std::max(q.y0, q.y1);
                if (up) { if (qz + 2 > y) { y = qz + 2; moved = true; box(y, a, z); } } else { if (qa - 2 < y) { y = qa - 2; moved = true; box(y, a, z); } } };
            const std::vector<Prim>* const Ls[3] = { &Z, &v.keep, &o }; for (const std::vector<Prim>* L : Ls) { for (const Prim& q : *L) bump(q); }
            if (!moved) break; }
        int a = 0, z = 0; box(y, a, z); if (a < v.t || z > v.b) continue;
        bool clear = true; const std::vector<Prim>* const Lc[3] = { &Z, &v.keep, &o }; for (const std::vector<Prim>* L : Lc) { for (const Prim& q : *L) { if (hits(q, a, z)) clear = false; } }
        if (!clear) continue;
        const unsigned col = up ? C_DT_UP : C_DT_DN; const int ay0 = a + (H - 6) / 2;   // the arrow in the middle of the unit
        for (int r = 0; r < 6; ++r) { const int w = up ? r : 5 - r; Prim f; f.k = 0; f.x0 = cx - w; f.x1 = cx + w; f.y0 = f.y1 = ay0 + r; f.col = col; f.bar = j; o.push_back(f); }   // bar: on the label board (the other indicators keep clear)
        if (tw > 0) { Prim tx; tx.k = 1; tx.plain = true; tx.s = t; tx.col = col; tx.bar = j; tx.x0 = right ? cx + hw + 2 : cx - hw - 2 - tw; tx.x1 = tx.x0 + tw; tx.y0 = a; tx.y1 = z; o.push_back(tx); }
    }
    return o;
}
inline std::string wpVol(double v) { char b[24]; if (v >= 1000) std::snprintf(b, sizeof b, "%.1fk", v / 1000.0); else std::snprintf(b, sizeof b, "%.0f", v); return b; }
// (1.65.0, Rassul 2026-12-07 13:34-13:53 CT "chop up the rly or cob into a number of boxes with a volume print in each box and then identifying the
// high volume boxes that could serve as support or resistance", "12 is still big but effective", "it should be on the rly", "shift it so it starts from
// the rly origin", "the threshold for the highlight can be 1.5x and you dont need to show the green dashed lines", "color that box cyan indicating the big
// jump in volume (1.9x) or more", "build"; mockup wave-boxes.html): THE WAVE BOXES - the Rly / Cob's volume at price (origin -> extreme) in WB_N equal
// price boxes; a box at WB_TOP x the wave's average box is filled in the wave's colour (green bullish / red bearish) with "1.7x 562"; a box with WB_JUMP x
// the volume of its neighbour on the origin side (the volume jump a pullback reaches last) is filled cyan with "2.3x 326"; the rest outlined, the volume
// only. Replaces the grey profile rows, the spine and the 50% tick; P (the Wave POC line) stays.
// (1.71.0) WB_N / WB_TOP / WB_JUMP / WaveBox / waveBoxes moved above wavePocPick (P is picked from the boxes)
// (2.0.8) the box column's width for a ratio tw px wide at 10 pt: the text at 8 pt (0.8 of it) + 3 px a side, at least 22 px (was max(30 / 34, tw + 8))
inline int wbTextW8(int tw10) { return (tw10 * 4 + 4) / 5; }
inline int wbColW(int tw10) { return std::max(22, wbTextW8(tw10) + 6); }
inline std::string wbText(const WaveBox& b, bool compact = false)
{
    if (compact) { char c[16]; c[0] = 0; if (b.kind == 1) std::snprintf(c, sizeof c, "%.1fx", std::min(99.9, b.x)); else if (b.kind == 2) std::snprintf(c, sizeof c, "%.1fx", std::min(99.9, b.jx)); return c; }   // (1.80.0, Rassul 13:48 CT "make the box profile for the htf more compact by only showing the ratio")
    char r[24]; r[0] = 0; if (b.kind == 1) std::snprintf(r, sizeof r, "%.1fx ", std::min(99.9, b.x)); else if (b.kind == 2) std::snprintf(r, sizeof r, "%.1fx ", std::min(99.9, b.jx));
    return std::string(r) + wpVol(b.vol);
}
static const unsigned C_WB_JUMP = 0x000E7490, C_WB_EDGE = 0x004B5563;   // the jump box fill (dark cyan; its outline C_WB_CY) / the plain boxes' outline
static const unsigned C_WB_CY = 0x0022D3EE;
// (1.69.0, Rassul 2026-12-07 17:47-17:50 CT "the block profile should show for prior cob and rly", "day session has passed but i want to see its
// profiles of cobs and rly also") WHICH waves keep a block column: every completed (not live) Rly / Cob whose origin candle is at or after the first
// candle of the LAST RTH session (today's RTH while it runs; overnight = the day session just finished + tonight's waves), the newest WB_MAXW.
// (1.69.1) provisional and still-forming Rly / Cob waves included: the column shows as soon as the wave qualifies and is rebuilt as it grows.
static const int WB_MAXW = 12;
// (2.13.6, Rassul 2026-12-19 21:36 CT "why do these cobs dont have block profiles" [6E Thu 12/17 on Saturday], 22:25 "yes") the 3-minute chart: the waves
// of the last BLOCK_DAYS RTH sessions, the newest WB_MAXW_LTF (the 3-hour keeps WB_MAXW, any day); the volume at price is still read WP_BUDGET_BARS a pass
static const int BLOCK_DAYS = 5, WB_MAXW_LTF = 150;   // (2.35.0, Rassul 2026-12-27 10:09 CT "try to back fille the blue and purple lines", "for all markets") was 40: ES, NQ, crude and gold have about 115 (142 at most) such waves in 5 sessions
// (2.12.2, Rassul 2026-12-18 19:35 CT "why doesn't this have the profile") the volume at price read per update for the block profiles (and the P of the
// Tpoc): up to this many candles (at least one wave) - was 4 waves an update, which after a restart on a closed market (one update) left every
// Rly / Cob / BO wave after the day's 4th without its profile
static const int WP_BUDGET_BARS = 2500;   /* (2.70.1) was 1500: 150 waves are up to about 1,430 candles; all of them in the one update a shut market gives */
inline long long blockCutoff(const Engine& D, int days = 1)
{   // the END time of the candle before the first candle of the days-th most recent RTH session (1 = the most recent); 0 = no RTH candle in the
    // history, or (2.13.6) fewer than days RTH sessions in it (then every wave counts)
    if (D.openMin < 0 || D.B.size() < 2 || days < 1) return 0;
    const long long om = (long long)D.openMin * 60; int seen = 0;
    for (size_t i = D.B.size(); i-- > 1;) { const long long s1 = D.B[i].t % 86400, s0 = D.B[i - 1].t % 86400; const bool newDay = D.B[i].t / 86400 != D.B[i - 1].t / 86400;
        if (s1 > om && (s0 <= om || newDay) && s1 <= om + 3600 && ++seen >= days) return D.B[i - 1].t; }
    return 0;
}
// (1.99.0, Rassul 2026-12-14 21:13 CT "I also want a block profile on any wave that is above 3 atr", 21:22 "ok do it") a 3-HOUR wave bigger than
// RLY_TR_X (3) x the RLY_TR_N (10)-candle ATR at the candle that confirmed it (the live wave: the last candle) - the same size test as the 3-hour
// Rly (rlyOf). It gets a block profile + P like a Rly / Cob; it is NOT a Rly (no Tst / Tbo / Tor / R from it).
inline bool bigWave(const Engine& D, size_t k) {
    if (!D.htf() || k >= D.W.size()) return false;
    const Wave& w = D.W[k]; const int n = (int)D.B.size(); if (w.s < 0 || w.e <= w.s || w.e >= n || w.dir == 0) return false;
    const int c = std::min(w.conf >= 0 ? w.conf : n - 1, n - 1); if (c < RLY_TR_N) return false;
    double tr = 0; for (int i = c - RLY_TR_N + 1; i <= c; ++i) { const Bar& b = D.B[(size_t)i]; const double pc = D.B[(size_t)i - 1].c; tr += std::max(b.h, pc) - std::min(b.l, pc); }
    tr /= RLY_TR_N;
    const double size = w.dir > 0 ? D.B[(size_t)w.e].h - D.B[(size_t)w.s].l : D.B[(size_t)w.s].h - D.B[(size_t)w.e].l;
    return std::isfinite(tr) && tr > 0 && std::isfinite(size) && size > RLY_TR_X * tr;
}
// (2.49.0, Rassul 2026-12-28 15:59 CT "update the block profile only when the distance ration is 1 or more") a wave gets its block profile (and the POC / LPoc / T1 / T2 lines that belong to it) only at a distance ratio of 1.0 or more, as printed on
// the ZigZag; a wave under it leaves the profiles there are. A forming wave gets it once it reaches 1.0. Every chart. The Rly (1.0x+) and the Cob (1.8x+) on the 3-minute chart have it by their own rules: this is for the BO / BD waves
#ifndef SWC_WB_DR
#define SWC_WB_DR 1
#endif
inline bool blockDr(const Wave& w) { return !SWC_WB_DR || (std::isfinite(w.dr) && std::round(w.dr * 10 + 1e-7) >= 10); }
// (2.69.0, Rassul 2026-12-31 11:44 CT [ES 3-minute, the 11:03 - 11:21 AM down wave: 16.75 points = 2.9 average candles, ratio 0.9, no profile] "if it is 2.9 or more or distance ratio is 1 or more like it is  now, display the block profile")
// THE 3-MINUTE CHART'S RULE (every chart of lsSweepCobZig): a wave has its block profile, POC and LPoc when it is a Rly / Cob / BO / BD wave with a printed ratio of 1.0x or more (blockBreak, "like it is now") or an easier Rly (rlyE), or its size is WB_ATR_X (2.9) x the 10-candle average true range or more.
// (Every wave of 1.0x+, a break or not, would add the small bounces: ES Dec 30, 8:30 AM - 1 PM, 12 profiles instead of 7.)
// The range is the least one from the wave's extreme candle to the candle that confirmed it, so a profile that is there at the extreme does not go away while the turn is confirmed. A wave that still runs: the newest candle does not count
// (its range starts at 0, so the average dropped and a profile came and went as each candle opened); when it IS the extreme it counts at least as an average candle.
static const double WB_ATR_X = 2.9;
inline double waveAtrX(const Engine& D, size_t k) {   // 0 = not known
    if (k >= D.W.size()) return 0; const Wave& w = D.W[k]; const int n = (int)D.B.size(); if (w.s < 0 || w.e <= w.s || w.e >= n || w.dir == 0) return 0;
    int c = std::min(w.conf >= w.e ? w.conf : n - 1, n - 1); double least = 0; const bool runs = c == n - 1 && (w.live || w.conf < w.e); if (runs && w.e < c) --c;
    for (int j = std::max(w.e, RLY_TR_N); j <= c; ++j) { double tr = 0; for (int i = j - RLY_TR_N + 1; i <= j; ++i) { const Bar& b = D.B[(size_t)i]; const double pc = D.B[(size_t)i - 1].c; tr += std::max(b.h, pc) - std::min(b.l, pc); }
        if (runs && j == n - 1) { const Bar& b = D.B[(size_t)j]; const double pc = D.B[(size_t)j - 1].c, own = std::max(b.h, pc) - std::min(b.l, pc); tr += std::max(0.0, (tr - own) / (RLY_TR_N - 1) - own); }
        tr /= RLY_TR_N; if (std::isfinite(tr) && tr > 0 && (!(least > 0) || tr < least)) least = tr; }
    const double size = w.dir > 0 ? D.B[(size_t)w.e].h - D.B[(size_t)w.s].l : D.B[(size_t)w.s].h - D.B[(size_t)w.e].l;
    return least > 0 && std::isfinite(size) && size > 0 ? size / least : 0; }
inline bool blockBreak(const Wave& w) { return (w.rly || w.cob || w.bko) && blockDr(w); }   // the rule before: a Rly / Cob / BO / BD wave of 1.0x or more
inline bool blockSize(const Engine& D, size_t k) { return waveAtrX(D, k) >= WB_ATR_X - 1e-9; }
inline std::vector<int> blockWaves(const Engine& D, int cap = -1)
{   // wave indices, oldest first: the newest 12 Rlys / Cobs (3-minute: since the last RTH open; 3-hour: any day) and (1.99.0, 3-hour) the waves
    // over 3 ATR (bigWave) in the slots the Rlys / Cobs leave free - a big wave never pushes a Rly / Cob's profile out
    // (2.2.0, Rassul 2026-12-16 18:12 CT "include waves that have breakouts even if they are not completed rly ... and we can have poc for breakout
    // waves also", 20:15 "go") 3-minute: a BO / BD wave (w.bko) gets its block profile and P like a Rly / Cob
    // (2.13.6, 2.35.0) the default on the 3-minute chart: the last BLOCK_DAYS sessions, up to WB_MAXW_LTF in all (an explicit cap: the last session only, as before)
    if (cap < 0 && !D.htf()) {   // (2.69.0) the 3-minute chart: the waves of the last BLOCK_DAYS sessions, newest first, WB_MAXW_LTF in all: the Rlys / Cobs, then the BO / BD waves, then the easier Rlys ((2.70.0, 14:37 CT) "anytime you have a rly , pfrofile it"), then the others (blockSize) in the slots left - a later group never pushes one of an earlier one out
        std::vector<int> o; const long long c5 = blockCutoff(D, BLOCK_DAYS);
        for (int pass = 0; pass < 4; ++pass) for (int k = (int)D.W.size() - 1; k >= 0 && (int)o.size() < WB_MAXW_LTF; --k) { const Wave& w = D.W[(size_t)k]; if (w.s < 0 || w.e <= w.s || w.e >= (int)D.B.size()) continue;
            if (D.B[(size_t)w.s].t <= c5) break;
            const int of = !blockBreak(w) ? (w.rlyE ? 2 : 3) : w.rly || w.cob ? 0 : 1; if (of == pass && (of < 3 || blockSize(D, (size_t)k))) o.push_back(k); }
        std::sort(o.begin(), o.end()); return o; }
    if (cap < 0) cap = WB_MAXW;
    std::vector<int> cand, out; const long long cut = D.htf() ? 0 : blockCutoff(D);   // (1.80.0) 3-hour: any day
    if (cap <= 0) return out;
    // (2.2.0 review M1) the BO / BD waves take only the slots the Rlys / Cobs leave free (as the 3-hour big waves) - they never push a Rly / Cob out
    const bool ltf = !D.htf(); auto isMain = [](const Wave& w) { return w.rly || w.cob; };
    for (int k = (int)D.W.size() - 1; k >= 0 && (int)cand.size() < cap * 4; --k) { const Wave& w = D.W[(size_t)k];
        if (!(isMain(w) || (ltf && w.bko) || bigWave(D, (size_t)k)) || !blockDr(w) || w.s < 0 || w.e <= w.s || w.e >= (int)D.B.size()) continue;   // (1.99.0) 3-hour: + every wave over 3 ATR   // (1.69.1, Rassul 20:21 "start drawing as soon at the rly starts to qualify") the forming / provisional wave too (was: not live)
        if (D.B[(size_t)w.s].t <= cut) break;
        cand.push_back(k); }
    int nR = 0; for (int k : cand) if (isMain(D.W[(size_t)k])) ++nR;
    const int bigSlots = cap - std::min(nR, cap); int tR = 0, tB = 0;
    for (int k : cand) { const Wave& w = D.W[(size_t)k]; if (isMain(w)) { if (tR < cap) { out.push_back(k); ++tR; } } else if (tB < bigSlots) { out.push_back(k); ++tB; } }
    std::sort(out.begin(), out.end()); return out;
}
inline int barAt(const Engine& D, long long t)
{   // the candle ending at t, -1 = not in the history
    size_t lo = 0, hi = D.B.size(); while (lo < hi) { const size_t m = (lo + hi) / 2; if (D.B[m].t < t) lo = m + 1; else hi = m; }
    return lo < D.B.size() && D.B[lo].t == t ? (int)lo : -1;
}
inline bool primHit(const Prim& a, const Prim& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1; }
// (1.99.0) capR = the column's right edge at most (the next column / a badge starts there), lineCap = the P line's end at most, block = what the
// P label must not cover (the other columns, the ZigZag badges, labels already placed); all off by default (the 3-minute chart: unchanged)
// (2.13.8, Rassul 2026-12-20 10:15 CT "add the retracement amount like 58% to the blue poc line befoe p and rename p to poc") the POC label:
// how far back into the wave it sits (0% the extreme, 100% the origin) then "POC" and the price, e.g. "67% POC 3690.0"
inline std::string wpPocText(const WavePoc& P, double tick)
{
    const double span = P.ext - P.org; std::string pct;
    if (std::fabs(span) > 0 && std::isfinite(P.pocPx)) { const double r = (P.ext - P.pocPx) / span; if (std::isfinite(r)) pct = std::to_string((long long)std::lround(r * 100.0)) + "% "; }
    return pct + "POC " + wpPrice(P.pocPx, tick);
}
#ifndef SWC_WB_DRAW
#define SWC_WB_DRAW 0
#endif
static const bool WB_DRAW = SWC_WB_DRAW != 0;   // (2.76.0, Rassul 2027-01-01 15:41 CT "lets remove the blocks for now") true = the boxes drawn, as until 2.75.0
inline std::vector<WaveBox> shownBoxes(const WavePoc& P) { return WB_DRAW ? waveBoxes(P) : std::vector<WaveBox>(); }   // the boxes that are drawn (wavePocPick and the POC rules ask waveBoxes)
inline std::vector<Prim> wavePocLayout(const WavePoc& P, const View& v, double tick, int capR = INT_MAX, int lineCap = INT_MAX, const std::vector<Prim>* block = nullptr)
{
    std::vector<Prim> out; if (!P.ok || !v.X || !v.Y || !(tick > 0) || P.s < v.first - 400) return out;
    const int sx = (int)std::lround(v.X(P.s) - v.bw * 0.45);
    std::vector<WaveBox> B = shownBoxes(P);
    int bxR = sx;   // the column's right edge (the P line starts there)
    if (!B.empty() && capR < sx + 4) B.clear();   // (1.99.0) no room for a column at all: the P line only
    if (!B.empty()) {
        // (2.0.7, Rassul 2026-12-16 14:22 CT ES 3-minute "to make it more compact , just show the ratio") the 3-minute chart too: the ratio only (as the 3-hour since 1.80.0)
        int tw = 0; for (const WaveBox& b : B) tw = std::max(tw, v.textW ? v.textW(wbText(b, true)) : (int)wbText(b, true).size() * 7);
        const int w = wbColW(tw); bxR = std::min(sx + w, capR);   // (2.0.8) narrower, for the 8 pt ratio
        const int rowPx = (int)std::lround(std::fabs(v.Y(B[0].lo) - v.Y(B[0].hi))); const bool txt = rowPx >= (v.htf ? 8 : v.textH - 5) && bxR - sx >= wbTextW8(tw) + 3;   // (2.0.8) the 8 pt text needs 2 px less   /* (1.83.2) 3-hour: the ratio from 8 px; (1.99.0) and only where it fits */
        const unsigned up = P.dir > 0 ? C_UP_MID : C_DN_MID, upE = P.dir > 0 ? C_UP : C_DN;
        for (const WaveBox& b : B) { const int yt = (int)std::lround(v.Y(b.hi)), yb = (int)std::lround(v.Y(b.lo));
            if (b.kind != 0) { Prim f; f.k = 0; f.x0 = sx; f.x1 = bxR; f.y0 = std::min(yt, yb); f.y1 = std::max(yt, yb); f.col = b.kind == 1 ? up : C_WB_JUMP; f.tr = true; out.push_back(f); } }   // (2.0.8) translucent
        for (const WaveBox& b : B) { const int yt = (int)std::lround(v.Y(b.hi)), yb = (int)std::lround(v.Y(b.lo)); const unsigned ec = b.kind == 1 ? upE : b.kind == 2 ? C_WB_CY : C_WB_EDGE;
            auto ln = [&](int x0, int y0, int x1, int y1) { Prim l; l.k = 2; l.thin = true; l.x0 = x0; l.y0 = y0; l.x1 = x1; l.y1 = y1; l.col = ec; out.push_back(l); };
            ln(sx, yt, bxR, yt); ln(sx, yb, bxR, yb); ln(sx, yt, sx, yb); ln(bxR, yt, bxR, yb);
            if (txt) { Prim t; t.k = 1; t.ctr = true; t.plain = b.kind == 0; t.sm = true; t.s = wbText(b, true); t.x0 = sx; t.x1 = bxR;
                const int cy = (yt + yb) / 2; t.y0 = cy - v.textH / 2; t.y1 = t.y0 + v.textH; t.col = C_TXT; out.push_back(t); } }
        // (2.13.7, Rassul 2026-12-20 08:13 CT "draw the left border of the block profile the same color as the zig zag , so i can quicktly asoociate the
        // zig zag to its block profile") the column's left border: one 2 px line its full height in the wave's ZigZag colour (bullish green, bearish red)
        {   int ct = INT_MAX, cb = INT_MIN; for (const WaveBox& b : B) { const int yt = (int)std::lround(v.Y(b.hi)), yb = (int)std::lround(v.Y(b.lo)); ct = std::min(ct, std::min(yt, yb)); cb = std::max(cb, std::max(yt, yb)); }
            if (cb > ct) { Prim l; l.k = 2; l.thin = false; l.x0 = l.x1 = sx; l.y0 = ct; l.y1 = cb; l.col = P.dir > 0 ? C_UP : C_DN; out.push_back(l); } }
    }
    // P: its line to the right from the column (to the candle that ended it, else the last bar), the price and lots at its right end
    const unsigned CY = 0x0022D3EE; const int yp = (int)std::lround(v.Y(P.pocPx)); const int x0 = bxR + 1;
    const int xe = std::min(P.endBar >= 0 ? (int)std::lround(v.X(P.endBar)) : v.lastX, lineCap);
    if (xe > x0) { Prim l; l.k = 2; l.x0 = x0; l.x1 = xe; l.y0 = l.y1 = yp; l.col = CY; out.push_back(l); }
    { const std::string s = v.htf ? wpPocText(P, tick) : wpPocText(P, tick) + " \xB7 " + wpVol(P.pocVol); const int w = v.textW ? v.textW(s) : (int)s.size() * 7;   // (1.82.0) 3-hour: the price only
      Prim t; t.k = 1; t.plain = true; t.s = s; t.x1 = std::max(xe, x0 + w + 2); t.x0 = t.x1 - w - 2; t.y1 = yp - 2; t.y0 = t.y1 - v.textH; t.col = CY;
      if (!v.htf && P.lpPx > 0) { const int yl = (int)std::lround(v.Y(P.lpPx)); if (yl <= yp - 3 && yl >= t.y0 - 1) { t.y0 = yp + 2; t.y1 = t.y0 + v.textH; } }   // (2.25.0) the wave's LPoc line just over the POC line: the POC label goes under its line
      if (block) {   // (1.99.0) 3-hour: the first place clear of the other columns / badges / labels - over the line's end, under it, further back along
          // the line (over, under), the price alone along the line, left of the column; none clear: where it was
          Prim own; own.x0 = sx; own.x1 = bxR; own.y0 = -1000000; own.y1 = 1000000;   // its own column (any height)
          auto clear = [&](const Prim& f) { if (!B.empty() && primHit(f, own)) return false; for (const Prim& q : *block) if (primHit(f, q)) return false; return true; };
          std::vector<Prim> c; auto at = [&](const std::string& txt, int x1, bool under) { Prim f = t; f.s = txt; const int ww = v.textW ? v.textW(txt) : (int)txt.size() * 7;
              f.x1 = x1; f.x0 = x1 - ww - 2; if (under) { f.y0 = yp + 2; f.y1 = f.y0 + v.textH; } c.push_back(f); };
          at(s, t.x1, false); at(s, t.x1, true);
          for (int x1 = t.x1 - 8; x1 - w - 2 >= x0; x1 -= 8) { at(s, x1, false); at(s, x1, true); }
          { const std::string sp = wpPrice(P.pocPx, tick); const int wp = v.textW ? v.textW(sp) : (int)sp.size() * 7;
            for (int x1 = xe; x1 - wp - 2 >= x0; x1 -= 8) { at(sp, x1, false); at(sp, x1, true); } }
          { Prim f = t; f.x1 = sx - 2; f.x0 = f.x1 - w - 2; c.push_back(f); }
          for (const Prim& f : c) if (clear(f)) { t = f; break; } }
      out.push_back(t); }
    return out;
}
// (1.99.0, the review of 2026-12-14: the 3-hour chart now has more profiles, a forming wave's column starts on the candle where the last one's P
// line and the pullback badges are) EVERY BLOCK PROFILE, oldest first. 3-hour (v.htf): a column ends before the next column and before a ZigZag
// badge / text in its price span (avoid = zigLayout's output), its ratio text only where it fits; a P line stops at the next column whose price
// span holds it; each P label takes the first place clear of the columns, the badges and the labels before it. Other charts: as before.
inline std::vector<Prim> wavePocLayoutAll(const std::map<long long, WavePoc>& all, const View& v, double tick, const std::vector<Prim>& avoid)
{
    std::vector<Prim> out;
    // (2.35.0) 3-minute: a wave off the screen (its column and its line) gives nothing - with 5 sessions of waves most are
    const auto off = [&v](const WavePoc& P) { if (!v.X || P.s < 0) return false; const double x0 = v.X(P.s), x1 = P.endBar >= 0 ? v.X(P.endBar) : v.lastX; return x0 - v.bw - 4 > v.r || std::max(x1, x0 + 300.0) < v.l; };
    if (!v.htf || !v.X || !v.Y) { for (int x = 0; x < 2; ++x) for (const auto& q : all) { if (q.second.extra != (x == 1) || off(q.second)) continue; std::vector<Prim> Q = wavePocLayout(q.second, v, tick); if (x) for (Prim& p : Q) p.ex = true; out.insert(out.end(), Q.begin(), Q.end()); } return out; }   // (2.69.0) the added ones (by size) last
    std::vector<const WavePoc*> L; for (const auto& q : all) if (q.second.ok && q.second.s >= v.first - 400) L.push_back(&q.second);
    std::stable_sort(L.begin(), L.end(), [](const WavePoc* a, const WavePoc* b) { return a->s < b->s; });
    const size_t n = L.size(); std::vector<int> sx(n); std::vector<double> lo(n), hi(n);
    for (size_t i = 0; i < n; ++i) { sx[i] = (int)std::lround(v.X(L[i]->s) - v.bw * 0.45); lo[i] = std::min(L[i]->org, L[i]->ext); hi[i] = std::max(L[i]->org, L[i]->ext); }
    std::vector<Prim> cols, placed;   // the columns as drawn, the labels placed so far
    std::vector<int> capR(n, INT_MAX);
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) if (sx[j] > sx[i]) { capR[i] = sx[j] - 2; break; }   // the next column
        const int yt = (int)std::lround(v.Y(hi[i])), yb = (int)std::lround(v.Y(lo[i]));
        for (const Prim& a : avoid) { if (a.k == 2 || a.x0 <= sx[i] + 4) continue;   // a badge on the origin candle itself: cannot be avoided
            if (a.y0 < std::max(yt, yb) && std::min(yt, yb) < a.y1) capR[i] = std::min(capR[i], a.x0 - 2); }
        if (WB_DRAW && capR[i] >= sx[i] + 4) { Prim c; c.k = 0; c.x0 = sx[i]; c.y0 = std::min(yt, yb); c.y1 = std::max(yt, yb);
            int tw = 0; for (const WaveBox& b : waveBoxes(*L[i])) tw = std::max(tw, v.textW ? v.textW(wbText(b, true)) : (int)wbText(b, true).size() * 7);
            c.x1 = std::min(sx[i] + wbColW(tw), capR[i]); cols.push_back(c); } }   // (2.0.8) = wavePocLayout's column
    for (size_t i = 0; i < n; ++i) {
        int lineCap = INT_MAX; const double pp = L[i]->pocPx;
        for (size_t j = i + 1; j < n; ++j) if (sx[j] > sx[i] && pp >= lo[j] && pp <= hi[j]) { lineCap = sx[j] - 2; break; }
        std::vector<Prim> block = avoid; block.erase(std::remove_if(block.begin(), block.end(), [](const Prim& a) { return a.k == 2; }), block.end());
        for (const Prim& c : cols) if (c.x0 != sx[i]) block.push_back(c);
        block.insert(block.end(), placed.begin(), placed.end());
        const std::vector<Prim> Q = wavePocLayout(*L[i], v, tick, capR[i], lineCap, &block);
        for (const Prim& q : Q) if (q.k == 1 && q.col == 0x0022D3EE) placed.push_back(q);   // its POC label ("67% POC 3690.0 \xB7 25", 3-hour price only)
        out.insert(out.end(), Q.begin(), Q.end()); }
    return out;
}
static const int STUB_PX = 40;   // (2.30.0) a line that began left of the screen and ends within this many px of the left edge: no words
inline std::string lpText(const WavePoc& P, double tick) {   // "95% LPoc 7499.00 \xB7 200"
    const double span = P.ext - P.org; std::string pct; if (std::fabs(span) > 0) pct = std::to_string((long long)std::lround((P.ext - P.lpPx) / span * 100.0)) + "% ";
    char b[32]; if (P.lpLots >= 1000) std::snprintf(b, sizeof b, "%.1fk", (double)P.lpLots / 1000.0); else std::snprintf(b, sizeof b, "%lld", P.lpLots);
    return pct + "LPoc " + wpPrice(P.lpPx, tick) + (P.lpLots > 0 ? std::string(" \xB7 ") + b : std::string()); }
// (2.25.0) the LPoc lines (3-minute chart): each from its wave's column to its end, 2 px purple, the label at its right end over the line like the POC's; a
// label moves under the line, back along it or a little past its end rather than cover a POC label, another LPoc label or a badge (avoid), and is left out when no place is
// clear; an LPoc at the POC's own price is drawn 3 px under it so both lines are seen; no POC line runs through a label
inline std::vector<Prim> lpocLayoutAll(const WpList& all, const View& v, double tick, const std::vector<Prim>& drawn)
{
    std::vector<Prim> out, block; if (v.htf || !v.X || !v.Y || !(tick > 0)) return out;
    for (const Prim& q : drawn) { if (q.k == 2 && q.col == 0x0022D3EE && q.y0 == q.y1) { Prim b = q; b.y0 -= 1; b.y1 += 2; block.push_back(b); } if (q.k == 1 || q.k == 5 || q.k == 6 || (q.k == 0 && !q.tr)) block.push_back(q); }   // every text and badge already placed (not the see-through boxes)
    for (int x = 0; x < 2; ++x) for (const WavePoc* pp : all) { const WavePoc& P = *pp; if (P.extra != (x == 1) || !(P.lpPx > 0) || P.s < v.first - 400 || P.s < 0) continue;   // the newest wave's label first; (2.69.0) the added waves last
        const int sx = (int)std::lround(v.X(P.s) - v.bw * 0.45); int x0 = sx + 1;
        if (P.ok) { int tw = 0; const std::vector<WaveBox> B = shownBoxes(P); for (const WaveBox& b : B) tw = std::max(tw, v.textW ? v.textW(wbText(b, true)) : (int)wbText(b, true).size() * 7); if (!B.empty()) x0 = sx + wbColW(tw) + 1; }   // = wavePocLayout's column
        int y = (int)std::lround(v.Y(P.lpPx)); const int xe = P.lpEnd >= 0 ? (int)std::lround(v.X(P.lpEnd)) : v.lastX;
        if (P.ok && std::abs(y - (int)std::lround(v.Y(P.pocPx))) < 3) y = (int)std::lround(v.Y(P.pocPx)) + 3;
        if (y < v.t || y > v.b || xe < v.l || x0 > v.r) continue;
        if (xe > x0) { Prim l; l.k = 2; l.x0 = x0; l.x1 = xe; l.y0 = l.y1 = y; l.col = C_TLPOC; out.push_back(l); }
        const std::string s = lpText(P, tick); const int w = v.textW ? v.textW(s) : (int)s.size() * 7;
        Prim t; t.k = 1; t.plain = true; t.ex = P.extra; t.s = s; t.col = C_TLPOC; const auto place = [&](int x1, bool under) { t.x1 = x1; t.x0 = x1 - w - 2; t.y0 = under ? y + 2 : y - 2 - v.textH; t.y1 = t.y0 + v.textH; };
        const auto clear = [&]() { if (t.y0 < v.t || t.y1 > v.b) return false; for (const Prim& q : block) if (primHit(t, q)) return false; return true; };
        const int xr = std::max(xe, x0 + w + 2); bool ok = false;
        for (int x1 = xr; !ok && (x1 == xr || x1 - w - 2 >= x0); x1 -= 8) { place(x1, false); ok = clear(); if (!ok) { place(x1, true); ok = clear(); } }
        for (int x1 = xr + 8; !ok && x1 <= std::min(v.lastX, xr + w + 60); x1 += 8) { place(x1, false); ok = clear(); if (!ok) { place(x1, true); ok = clear(); } }   // a short line: past its end
        if (ok) { out.push_back(t); block.push_back(t); } }
    return out;
}
inline std::vector<Prim> lpocLayoutAll(const std::map<long long, WavePoc>& all, const View& v, double tick, const std::vector<Prim>& drawn) { return lpocLayoutAll(wpList(all), v, tick, drawn); }
// (2.28.0) THE TARGET LINES (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): from the wave's
// extreme candle to their end, 2 px blue; "T1" / "T2" left of the start (over or under the line there when something is in the way; at the left edge when the start is off
// the screen), "<extension>  <price> . <lots>" at the right end as the LPoc's label. `drawn` = every item placed before (the LPoc lines too)
inline std::string tgText(const WavePoc& P, int k, double tick) {
    const WavePoc::Tg& g = P.tg[k ? 1 : 0]; const double span = P.ext - P.org; char x[24] = "", b[32]; if (std::fabs(span) > 0) std::snprintf(x, sizeof x, "%.2f  ", (g.px - P.org) / span);
    if (g.lots >= 1000) std::snprintf(b, sizeof b, "%.1fk", (double)g.lots / 1000.0); else std::snprintf(b, sizeof b, "%lld", g.lots);
    return x + wpPrice(g.px, tick) + (g.lots > 0 ? std::string(" \xB7 ") + b : std::string()); }
inline std::vector<Prim> tgtLayoutAll(const WpList& all, const View& v, double tick, const std::vector<Prim>& drawn, int xl = -32000)   // xl = the right edge of the columns on the left
{
    std::vector<Prim> out, block; if (v.htf || !v.X || !v.Y || !(tick > 0)) return out;
    for (const Prim& q : drawn) { if (q.k == 2 && q.y0 == q.y1 && !q.thin) { Prim b = q; b.y0 -= 1; b.y1 += 1; block.push_back(b); } if (q.k == 1 || q.k == 5 || q.k == 6 || (q.k == 0 && !q.tr)) block.push_back(q); }
    struct Ln { const WavePoc* P; int k, x0, x1, y; }; std::vector<Ln> L; const int xf = std::max(xl, (int)std::lround(v.X(v.first) - v.bw * 0.5));   // the left edge of the candles on the screen
    for (const WavePoc* pp : all) for (int k = 0; k < 2; ++k) { const WavePoc::Tg& g = pp->tg[k]; if (!(g.px > 0) || pp->e < 0 || pp->e < v.first - 400 || pp->e > v.last) continue;
        Ln n; n.P = pp; n.k = k; n.x0 = (int)std::lround(v.X(pp->e)); n.x1 = g.end >= 0 ? (int)std::lround(v.X(g.end)) : v.lastX; n.y = (int)std::lround(v.Y(g.px));
        if (n.y < v.t || n.y > v.b || n.x1 <= std::max(n.x0, xf) || n.x1 < v.l || n.x0 > v.r) continue; if (n.x0 < xf && n.x1 < xf + STUB_PX) continue;   // (2.30.0) only the last few px of a line that began left of the screen: nothing (his gold chart: a 6 px stub with its words)
        n.x0 = std::max(n.x0, xf); L.push_back(n); Prim l; l.k = 2; l.x0 = n.x0; l.x1 = n.x1; l.y0 = l.y1 = n.y; l.col = C_TGT; out.push_back(l); l.y0 -= 1; l.y1 += 1; block.push_back(l); }
    for (const Ln& n : L) {   // the lines are all known: no label on another one's line
        const auto put = [&](const std::string& s, int x0, int y0, int w) {   // w = its width, measured once
            Prim t; t.k = 1; t.plain = true; t.s = s; t.col = C_TGT; t.x0 = x0; t.x1 = x0 + w; t.y0 = y0; t.y1 = y0 + v.textH;
            if (t.y0 < v.t || t.y1 > v.b || t.x0 < v.l) return false; for (const Prim& q : block) if (primHit(t, q)) return false; out.push_back(t); block.push_back(t); return true; };
        const std::string a = n.k ? "T2" : "T1", s = tgText(*n.P, n.k, tick); const int wa = (v.textW ? v.textW(a) : 14) + 2, w = (v.textW ? v.textW(s) : (int)s.size() * 7) + 2, up = n.y - 2 - v.textH, dn = n.y + 2;
        bool ok = n.x0 - wa - 2 > xf && put(a, n.x0 - wa - 2, n.y - v.textH / 2, wa);
        for (int x = n.x0 + 1; !ok && x <= n.x0 + 61 && x + wa <= std::max(n.x1, n.x0 + wa + 1); x += 6) ok = put(a, x, up, wa) || put(a, x, dn, wa);
        const int xr = std::max(n.x1, n.x0 + w); ok = false;
        for (int x1 = xr; !ok && (x1 == xr || x1 - w >= n.x0); x1 -= 8) ok = put(s, x1 - w, up, w) || put(s, x1 - w, dn, w);
        for (int x1 = xr + 8; !ok && x1 <= std::min(v.lastX, xr + w + 60); x1 += 8) ok = put(s, x1 - w, up, w) || put(s, x1 - w, dn, w); }
    return out;
}
inline std::vector<Prim> tgtLayoutAll(const std::map<long long, WavePoc>& all, const View& v, double tick, const std::vector<Prim>& drawn, int xl = -32000) { return tgtLayoutAll(wpList(all), v, tick, drawn, xl); }
// (2.30.0, Rassul 2026-12-26 19:01 CT, a gold chart with five of them over the candles: "its messed up") THE WORDS OF THE POC / LPOC / T1 / T2 LINES of the 3-minute chart, after
// everything is laid out. V = the lines and their words as laid out, obs = what no word may cover (candleBoxes, the wave lines, badges, the other indicators' boxes). The words of the
// newest line are placed first: where they are when that is clear, else along their line from its right end back (over, then under), else from its end on (10 px off at most); none clear =
// the line stays without words. xl = the left end of the price area, xr = its right end.
inline std::vector<Prim> candleBoxes(const View& v, const std::vector<Bar>& B, const Bar* form = nullptr)
{
    std::vector<Prim> o; if (!v.X || !v.Y) return o; const int n = (int)B.size(), h = std::max(1, v.bw / 2);
    for (int j = std::max(0, v.first); j <= v.last && j <= n; ++j) { if (j == n && !form) break; const Bar& b = j < n ? B[(size_t)j] : *form; if (!(b.h >= b.l) || !(b.l > 0)) continue;
        Prim q; q.k = 0; const int x = (int)std::lround(v.X(j)); q.x0 = x - h; q.x1 = x + h; q.y0 = (int)std::lround(v.Y(b.h)) - 1; q.y1 = (int)std::lround(v.Y(b.l)) + 1; o.push_back(q); }
    return o;
}
inline void lineBoxes(const Prim& l, std::vector<Prim>& o)   // a slanted line as small boxes
{
    const int dx = std::abs(l.x1 - l.x0), dy = std::abs(l.y1 - l.y0), n = std::min(400, std::max(1, std::max(dx, dy) / 6)); 
    for (int i = 0; i < n; ++i) { const double a = (double)i / n, c = (double)(i + 1) / n; const int xa = (int)std::lround(l.x0 + (l.x1 - l.x0) * a), xb = (int)std::lround(l.x0 + (l.x1 - l.x0) * c), ya = (int)std::lround(l.y0 + (l.y1 - l.y0) * a), yb = (int)std::lround(l.y0 + (l.y1 - l.y0) * c);
        Prim q; q.k = 0; q.x0 = std::min(xa, xb) - 1; q.x1 = std::max(xa, xb) + 1; q.y0 = std::min(ya, yb) - 1; q.y1 = std::max(ya, yb) + 1; o.push_back(q); }
}
inline bool lineWord(const Prim& p) { return p.k == 1 && p.plain && (p.col == 0x0022D3EE || p.col == C_TLPOC || p.col == C_TGT) && p.s.size() > 2; }   // not the short "T1" / "T2"
inline void clearWords(std::vector<Prim>& V, const View& v, const std::vector<Prim>& obs, int xl, int xr, bool strict = false)   // strict = nothing right of xr (scrolled back)
{
    std::vector<Prim> block = obs; struct W { Prim t; int l; }; std::vector<W> L; std::vector<Prim> o; const auto level = [](const Prim& p) { return p.k == 2 && !p.thin && p.y0 == p.y1; };
    for (const Prim& p : V) { if (lineWord(p)) continue;
        if (level(p)) { Prim b = p; b.y0 -= 1; b.y1 += 1; block.push_back(b); } else if (p.k == 0 || p.k == 1 || p.k == 5 || p.k == 6) block.push_back(p);
        else if (p.k == 2 && p.x0 == p.x1 && std::abs(p.y1 - p.y0) > 1) { Prim b = p; b.k = 0; b.y0 = std::min(p.y0, p.y1) - 1; b.y1 = std::max(p.y0, p.y1) + 1; b.x0 = p.x0 - 1; b.x1 = p.x0 + 1;   // (review) a profile's upright edge: the whole column, a row without a fill has only thin edges
            for (const Prim& q : V) if (q.k == 2 && q.thin && q.y0 == q.y1 && q.x0 == p.x0 && q.y0 >= b.y0 && q.y0 <= b.y1) b.x1 = std::max(b.x1, q.x1 + 1); block.push_back(b); } }
    for (size_t i = 0; i < V.size(); ++i) { const Prim& p = V[i]; if (!lineWord(p)) { o.push_back(p); continue; }
        W w; w.t = p; w.l = -1; if (i > 0 && level(V[i - 1]) && V[i - 1].col == p.col && (V[i - 1].y0 == p.y1 + 2 || V[i - 1].y0 == p.y0 - 2) && V[i - 1].x0 <= p.x1 && p.x0 <= V[i - 1].x1 + 80) w.l = (int)i - 1;   // (review) laid out line, then its words
        if (w.l < 0) { double best = 1e300, px = 0; const size_t c = p.s.find(" \xB7 "), b = p.s.rfind(' ', c == std::string::npos || c == 0 ? std::string::npos : c - 1); if (b != std::string::npos) px = std::strtod(p.s.c_str() + b + 1, nullptr); const double yp = px > 0 && v.Y ? v.Y(px) : -1e9;   // the price in its words: the line at that price first
            for (size_t j = 0; j < V.size(); ++j) { const Prim& q = V[j]; if (!(level(q) && q.col == p.col && (q.y0 == p.y1 + 2 || q.y0 == p.y0 - 2) && q.x0 <= p.x1 && p.x0 <= q.x1 + 80)) continue; const double d = (std::fabs(q.y0 - yp) <= 4 ? 0 : 100000.0) + std::abs(q.x1 - p.x1); if (d < best) { best = d; w.l = (int)j; } } }
        L.push_back(w); }
    std::stable_sort(L.begin(), L.end(), [&](const W& a, const W& b) { const int xa = a.l >= 0 ? V[(size_t)a.l].x0 : a.t.x0, xb = b.l >= 0 ? V[(size_t)b.l].x0 : b.t.x0; return a.t.ex != b.t.ex ? b.t.ex : xa > xb; });   // (2.69.0) the added waves' words last
    for (const W& w : L) { Prim t = w.t; const int wd = t.x1 - t.x0, h = t.y1 - t.y0;
        const auto clear = [&]() { if (t.y0 < v.t || t.y1 > v.b || t.x0 < xl || t.x1 > (strict ? xr : std::max(xr, w.t.x1))) return false; for (const Prim& q : block) if (primHit(t, q)) return false; return true; };
        if (w.l >= 0 && V[(size_t)w.l].x0 <= xl && V[(size_t)w.l].x1 < xl + STUB_PX) continue;   // a stub at the left edge: no words
        bool ok = clear();
        if (!ok && w.l >= 0) { const Prim& q = V[(size_t)w.l]; const int x0 = std::max(q.x0, xl);
            const auto put = [&](int x1, bool under) { t.x1 = x1; t.x0 = x1 - wd; t.y0 = under ? q.y0 + 2 : q.y0 - 2 - h; t.y1 = t.y0 + h; return clear(); };
            for (int x1 = q.x1; !ok && x1 - wd >= x0; x1 -= 6) ok = put(x1, false) || put(x1, true);
            for (int x1 = std::max(q.x1, x0 + wd) + 6; !ok && x1 <= std::min(xr, q.x1 + wd + 10); x1 += 6) ok = put(x1, false) || put(x1, true); }
        if (ok) { o.push_back(t); block.push_back(t); } }
    V.swap(o);
}
// (2.27.0) THE BAR POC (Rassul 2026-12-26 13:30 - 13:31 CT "the barpoc is being showin on the rs block at the top", "it is also being shows over the net gext and the options profile sections"): a white 1 px dash as wide as
// the candle spacing at each visible candle's volume POC. bp = the closed candles' POCs by engine index (<= 0 = not known), form = the forming candle's. The parts
// inside a rectangle of `off` (the other indicators' boxes) or left of xl (the Options Profile's columns) are left out.
inline std::vector<Prim> barPocLayout(const View& v, const std::vector<float>& bp, double form, int xl, const std::vector<Prim>& off)
{
    std::vector<Prim> out; if (!v.X || !v.Y) return out; const int n = (int)bp.size();
    for (int j = std::max(0, v.first); j <= v.last && j <= n; ++j) { const double px = j < n ? (double)bp[(size_t)j] : form; if (!(px > 0)) continue;
        const int xm = (int)std::lround(v.X(j)), y = (int)std::lround(v.Y(px)), h = std::max(1, v.bw / 2); if (y < v.t || y > v.b) continue;
        std::vector<std::pair<int, int> > seg(1, std::make_pair(std::max(std::max(v.l, xl), xm - h), std::min(v.r, xm + h)));
        for (const Prim& q : off) { if (y < q.y0 || y > q.y1) continue; std::vector<std::pair<int, int> > s2;
            for (const auto& g : seg) { if (q.x1 < g.first || q.x0 > g.second) { s2.push_back(g); continue; } if (g.first < q.x0) s2.push_back(std::make_pair(g.first, q.x0 - 1)); if (g.second > q.x1) s2.push_back(std::make_pair(q.x1 + 1, g.second)); } seg.swap(s2); }
        for (const auto& g : seg) if (g.second > g.first) { Prim l; l.k = 2; l.thin = true; l.col = 0x00FFFFFF; l.x0 = g.first; l.x1 = g.second; l.y0 = l.y1 = y; l.bar = j; out.push_back(l); } }
    return out;
}
// (2.27.0) a line cut to [xl, xr]; false = nothing left of it (scrolled back, the ZigZag's leg to a candle off the screen ran over the columns on the right)
inline bool clipX(Prim& p, int xl, int xr)
{
    if (p.k != 2) return true;
    if (p.x0 > p.x1) { std::swap(p.x0, p.x1); std::swap(p.y0, p.y1); }
    if (p.x1 < xl || p.x0 > xr) return false;
    const double dx = p.x1 - p.x0, dy = p.y1 - p.y0; const int x0 = p.x0, y0 = p.y0;
    if (p.x0 < xl) { p.y0 = (int)std::lround(y0 + dy * (xl - x0) / dx); p.x0 = xl; }
    if (p.x1 > xr) { p.y1 = (int)std::lround(y0 + dy * (xr - x0) / dx); p.x1 = xr; }
    return true;
}
// (1.99.1, Rassul 2026-12-14 21:52 CT "also add a 3period ma , the idea is that if the close is above the 3 period ma in an uprotation , the
// immedicate trend is up and vice versa"; 21:58 his choices: the 3-hour chart, a coloured line, a simple MA of 3 closes; the mockup
// htf-ma3-mockup.html) THE 3-CANDLE MA on the 3-hour price chart (v.htf only): the simple average of the last 3 closes, each segment in the
// colour of the candle it ends on - green = that candle's ZigZag wave is up and it closed above the MA (the immediate trend is up), red = its
// wave is down and it closed below (down), grey = the close is against its wave (the wave is stalling) or no wave yet. (2.0.4) The wave = the
// confirmed 3-bar rotation (rotAt) - the provisional opposite leg the ZigZag draws does not count. (2.0.6) Each candle keeps the colour it had AT ITS
// CLOSE (Engine::rotC): a later confirmed reversal no longer recolours the candles after its pivot; a close within half a tick of the MA counts with the wave.
static const int MA_N = 3;
// (2.0.6, Rassul 13:27 CT "and this should be green": CL Mon 12/14 2 AM closed 77.73, the MA 77.733) +1 above / -1 below / 0 = within half a tick
// (the MA of 3 closes moves in thirds of a tick: a close a third of a tick under it is AT it)
inline int maSide(double c, double m, double tick) { const double h = 0.5 * (tick > 0 ? tick : 0.25); return c > m + h ? 1 : c < m - h ? -1 : 0; }
// (2.0.9, Rassul 2026-12-16 16:29 - 16:53 CT "change the close above 3ma rule to close above the prior bar high", "it is pure priced based", "Keep the
// last colour") THE COLOUR of candle i: green = its rotation is up and its close-vs-prior state is up (the last close outside the prior candle was above
// its high), red = down and down, grey = the state against the rotation (or none yet). The name stays (every caller: closedMa, the Trend row, the gates,
// the overrides); maOut still gives the 3-candle MA for the record - it is no longer drawn or used. -2 = no state (the first candle).
inline int ma3State(const Engine& T, int i, int waveDir, double* maOut = nullptr)
{   // +1 up, -1 down, 0 against / no wave, -2 = none here
    const int n = (int)T.B.size(); if (i < 1 || i >= n || i >= (int)T.csC.size()) return -2;
    if (maOut) { *maOut = NAN; if (i >= MA_N - 1) { double m = 0; bool ok = true; for (int j = i - MA_N + 1; j <= i; ++j) { const double cj = T.B[(size_t)j].c; if (!std::isfinite(cj) || !(cj > 0)) ok = false; m += cj; } if (ok) *maOut = m / MA_N; } }
    const int cs = T.csC[(size_t)i];
    return waveDir > 0 && cs > 0 ? 1 : waveDir < 0 && cs < 0 ? -1 : 0;
}
// (2.0.4, Rassul 2026-12-16 08:39 CT "why is this rotation gray, when the last close was below the 3ma and there was no 3 bar based reversal ?")
// THE ROTATION of candle i = the CONFIRMED 3-bar ZigZag: after the last confirmed pivot (start) the leg in progress (d); up to it the confirmed
// wave that ends on or after it (s < i <= e, not live). The provisional opposite leg the live view draws (the dynamic ZigZag) never changes it -
// so the 3-MA colour (the line, the Trend row's D / 3H, the signal gates) turns only on a 3-bar reversal. (2.0.0 - 2.0.3: the drawn leg.)
inline int rotAt(const Engine& T, int i) {
    const int d = T.d != 0 ? T.d : T.rotD, s0 = T.d != 0 ? T.start : T.rotS;   // a live view: d / start kept in rotD / rotS
    if (d != 0 && s0 >= 0 && i > s0) return d;
    int wd = 0; for (const Wave& w : T.W) if (!w.live && w.dir != 0 && w.s >= 0 && w.s < i && i <= w.e) wd = w.dir;
    return wd; }
// (2.0.6, Rassul 13:43-13:44 CT ES daily "why did you make the ma gray", "the current rotation is down and the close hasn't occurred yet") formIdx =
// the forming candle (-1 none): its segment keeps the last closed candle's colour - the MA point moves with the price, the colour only at a close
inline std::vector<Prim> ma3Layout(const Engine& T, const View& v, int formIdx = -1)
{
    std::vector<Prim> out; const int n = (int)T.B.size(); if (!v.htf || !v.X || !v.Y || n < MA_N + 1) return out;
    const int a = std::max(MA_N, v.first), b = std::min(n - 1, v.last + 1); if (a > b) return out;
    // (2.0.6, Rassul 13:26 CT "why is this gray ? it should be red") each candle's rotation AS OF ITS CLOSE (rotC; the newest = rotAt now): a later
    // 3-bar reversal no longer recolours the candles after its pivot (2.0.4 - 2.0.5: the confirmed wave the candle ended up in)
    std::vector<int> wd((size_t)(b - a + 2), 0);   // candles a - 1 .. b (slot 0 = a - 1, kept for the indexing)
    for (int i = std::max(0, a - 1); i <= b; ++i) wd[(size_t)(i - a + 1)] = i < (int)T.rotC.size() ? (int)T.rotC[(size_t)i] : rotAt(T, i);
    for (int i = a; i <= b; ++i) { double m0 = 0, m1 = 0;
        if (ma3State(T, i - 1, 0, &m0) == -2) continue;
        int st = ma3State(T, i, wd[(size_t)(i - a + 1)], &m1); if (st == -2 || !std::isfinite(m0) || !std::isfinite(m1)) continue;   // (2.0.9) no MA value (a dead / bad close): no segment
        if (i == formIdx) { const int sp = ma3State(T, i - 1, wd[(size_t)(i - a)]); if (sp != -2) st = sp; }   // (2.0.6) not closed yet
        Prim p; p.k = 2; p.x0 = (int)std::lround(v.X(i - 1)); p.y0 = (int)std::lround(v.Y(m0)); p.x1 = (int)std::lround(v.X(i)); p.y1 = (int)std::lround(v.Y(m1));
        p.col = st > 0 ? C_UP : st < 0 ? C_DN : C_MA_GREY; out.push_back(p); }
    return out;
}
static const long long LTF_P = 3600;    // (2.43.0, Rassul 2026-12-28 10:30 CT "the third chip should be hourly") the Trend row's third chip; 2.17.6 - 2.42.0: 1800
static const long long H4_P = 14400;   // (2.17.9) the 4-hour candles from the 5 PM session start: 5 PM, 9 PM, 1 AM, 5 AM, 9 AM, 1 PM
inline long long hrOff(long long P) { return P == H4_P ? 3600 : 0; }
inline long long hrKeyP(long long tEnd, long long P) { return cobs::floorDiv(tEnd - 1 - hrOff(P), P); }
// (2.18.0, Rassul 2026-12-24 10:59 CT "for there to be an up rotation to be confirmed , there needs to be a close above the dnpivot high unless the dnpivot is a
// green bar which closes above the prior bar high", 11:03 "so we keep the zig zag gray untill the rotaiton is confirmed.  the chip for the dly will just be "-"
// because 2 things are required the 3 bar zigzag high low roation (which we have) + the confirmation") THE ROTATION CHIP of the daily, the 4-hour and the
// 30-minute candles = the colour of the newest ZigZag leg:
//   1. the leg turns: after a down leg's low a candle (the forming one too) trades above the highs of the 2 candles before it (a 3-candle high); until then the old leg counts
//   2. it is confirmed: a candle CLOSED above the high of the pivot's candle, or the pivot's candle itself closed green above the high of the candle before it
// up and confirmed = green, down and confirmed (the mirror) = red, turned but not confirmed = "-" (0). A new extreme of the old leg first: that leg goes on in its
// colour. Closed candles never change; inside a candle only its high / low so far count (they never go back, so no flicker). Until 2.17.9 the chips were the 3-bar
// reversal and the last close outside the prior candle, with a flip on a 3-minute close (rotAt / ma3State / alOverrides: still the hourly gate's and the 3-hour chart's).
struct Zz { int d = 0, ext = 0, start = 0; };   // the 3-bar High/Low ZigZag of a candle list, as Engine::addBar walks it (t_leg2180 checks they agree)
inline void zzStep(const std::vector<Bar>& B, const Bar& b, Zz& z) {   // B = the candles before b
    const int j = (int)B.size(); auto at = [&](int k) -> const Bar& { return k == j ? b : B[(size_t)k]; };
    if (j == 0) { z = Zz(); return; }
    if (j == 1) { z.d = b.h >= B[0].h ? 1 : -1; z.ext = z.start = 0; }
    if (z.d > 0 ? b.h > at(z.ext).h : b.l < at(z.ext).l) { z.ext = j; return; }
    if (j < REV_BARS || j == z.ext) return;
    double m = z.d > 0 ? B[(size_t)j - 1].l : B[(size_t)j - 1].h; for (int q = 2; q <= REV_BARS; ++q) m = z.d > 0 ? std::min(m, B[(size_t)(j - q)].l) : std::max(m, B[(size_t)(j - q)].h);
    if (z.d > 0 ? b.l < m : b.h > m) { z.start = z.ext; z.ext = j; z.d = -z.d; } }
// candle k traded above the highs (up) / under the lows of the 2 before it
inline bool legTurn(const std::vector<Bar>& B, const Bar* f, int k, int dir) {
    if (k < 2) return false; const Bar& b = k == (int)B.size() && f ? *f : B[(size_t)k]; const Bar& p = B[(size_t)k - 1]; const Bar& q = B[(size_t)k - 2];
    return dir > 0 ? b.h > std::max(p.h, q.h) : b.l < std::min(p.l, q.l); }
// the close that confirms a leg of direction dir from the pivot candle p, among the closed candles up to last
inline int legConfAt(const std::vector<Bar>& B, int p, int dir, int last) {   // that candle, -1 = none yet
    last = std::min(last, (int)B.size() - 1); if (p < 0 || p > last || dir == 0) return -1; const Bar& q = B[(size_t)p];
    if (p > 0 && (dir > 0 ? q.c > q.o && q.c > B[(size_t)p - 1].h : q.c < q.o && q.c < B[(size_t)p - 1].l)) return p;
    for (int k = p + 1; k <= last; ++k) if (dir > 0 ? B[(size_t)k].c > q.h : B[(size_t)k].c < q.l) return k;
    return -1; }
inline bool legConf(const std::vector<Bar>& B, int p, int dir, int last) { return legConfAt(B, p, dir, last) >= 0; }
// (2.38.0, Rassul 2026-12-28 07:36 CT on copper's daily candle "the clos below the prior bar low  negatest the rotation up on the chip") 3. a confirmed up leg
// is negated ("-") by a close under the prior candle's low and is back with a close over the prior candle's high (a close inside it changes nothing); down = the
// mirror. The forming candle: its last closed 3-minute candle's close counts, until its own close decides. was: the colour stayed until the leg turned
// THE DAILY CHIP ONLY (LEG_NEG, the one he pointed at): mid Oct - Dec 24, ES GC CL NQ, on the 4-hour and 30-minute too it took away 45 more of 347 "all three agree" badges that had done as well as the rest
struct Leg { int p = -1, dir = 0; bool conf = false, neg = false; int col() const { return conf && !neg ? dir : 0; } };   // the pivot candle it starts from
inline bool legNeg(const std::vector<Bar>& B, const Bar* f, int p, int dir) {
    if (dir == 0 || B.empty()) return false; const int nc = (int)B.size(), k0 = legConfAt(B, p, dir, nc - 1); bool neg = false;
    for (int k = std::max(1, k0 >= 0 && !CHIP_ZZ ? k0 : p + 1); k < nc + (f ? 1 : 0); ++k) { const double c = k < nc ? B[(size_t)k].c : f->c; const Bar& q = B[(size_t)k - 1]; if (c < q.l) neg = dir > 0; else if (c > q.h) neg = dir < 0; }
    return neg; }
// B = the closed candles, z = their ZigZag, f = the forming candle so far (may be null)
static const bool LEG_NEG = true;   // (2.38.0) the daily: the rule 3 above
inline Leg legOf(const std::vector<Bar>& B, const Zz& z0, const Bar* f, bool day) {
    Leg L; const int nc = (int)B.size(); if (nc < 2) return L; Zz z = z0; if (f) zzStep(B, *f, z);
    if (CHIP_ZZ) { L.p = z.start; L.dir = z.d; L.conf = true; L.neg = CHIP_NEG && legNeg(B, NEG_LIVE ? f : nullptr, L.p, L.dir); return L; }   // (2.41.0); (2.45.0) + the close through the candle before, from the candle after the pivot on
    const int last = f ? nc : nc - 1; L.p = z.start; L.dir = z.d;
    if (z.ext < last) for (int k = z.ext + 1; k <= last; ++k) if (legTurn(B, f, k, -z.d)) { L.p = z.ext; L.dir = -z.d; break; }
    L.conf = legConf(B, L.p, L.dir, nc - 1);
    // (2.40.0, Rassul 2026-12-28 08:07 CT "so its zig zag up ,  there was a close above the dn pivot high  and as the zig zag is continuing up, there is no close below a prior bar low  and if there is you would then again
    // need a close above the prior bar  high , zig zag up"; 08:09 "why is dec 22 and 23 down ?") THE DAILY: a day under the lows of the 2 days before it is not a turn yet: while the ZigZag itself still goes the confirmed
    // way and the other way is not confirmed, that rotation stands (only a close through the prior day negates it). was: "-" from that day on
    if (LEG_NEG && day && !L.conf && L.dir == -z.d && legConf(B, z.start, z.d, nc - 1)) { L.p = z.start; L.dir = z.d; L.conf = true; }
    L.neg = LEG_NEG && day && legNeg(B, f, L.p, L.dir); return L; }
// the chip over time, from a chart's own candles: tl = the colour after each closed candle (oldest first, the warm-up left out), ov = the changes inside a
// candle (from the 3-minute candle that made them), last = after the last closed candle, now = with the forming candle's high / low
struct LegWalk { std::string mkt; double sum = -1, fh = 0, fl = 0; size_t n = (size_t)-1; long long f0 = 0, k0 = 0, P = 0; std::vector<std::pair<long long, int> > used;
    std::vector<std::pair<long long, int> > tl; std::vector<aln::Ov> ov; int last = 0, now = 0, nC = 0; long long curK = 0; int dir = 0; };   // (2.67.0) dir = the ZigZag's direction with the forming candle so far, also while the chip is "-" (0 = under LEG_WARM candles)
static const int LEG_WARM = 8;
// P = 86400 (the session days), 14400 / 1800 (hrKey); used = the colours a period really went by (aln::Hist: a daily chart's post, or before a restart), may be null
inline void legWalk(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, long long P, const std::vector<std::pair<long long, int> >* used, LegWalk& W) {
    double sum = 0; for (const Bar& b : B) sum += b.h + b.l + b.c; const long long ft = form ? form->t : 0; const double fh = form ? form->h : 0, fl = form ? form->l : 0;   // (review 3) the forming candle's high and low each by itself
    static const std::vector<std::pair<long long, int> > none; const std::vector<std::pair<long long, int> >& U = used ? *used : none;
    if (W.mkt == mkt && W.sum == sum && W.fh == fh && W.fl == fl && W.n == B.size() && W.f0 == (B.empty() ? 0 : B.front().t) && W.k0 == ft && W.P == P && W.used == U) return;
    W = LegWalk(); W.mkt = mkt; W.sum = sum; W.fh = fh; W.fl = fl; W.n = B.size(); W.f0 = B.empty() ? 0 : B.front().t; W.k0 = ft; W.P = P; W.used = U;
    const bool day = P == 86400; if (per <= 0 || per > P || (!day && P % per)) return;
    auto keyOf = [&](long long t) { return day ? aln::sess(t) : hrKeyP(t, P); }; auto startOf = [&](long long k) { return day ? k * 86400 - 7 * 3600 : k * P + hrOff(P); };
    std::vector<Bar> H; Zz z; Bar cur; bool have = false; long long kk = 0; double lc = 0; int col = 0; Leg fix; int fixU = 0; bool fixed = false, held = false;   // held (review 1): that day was judged by the opposite colour (the daily chart holds more days than this one): it stays until the own legs say the same
    auto colour = [&](const Bar* f) { Leg L = legOf(H, z, f, day); if (held) { if (L.col() != col) return col; held = false; } if (fixed && L.p == fix.p && L.dir == fix.dir) {
            if (CHIP_ZZ) { if (!(NEG_LIVE && f && !H.empty() && (f->c > H.back().h || f->c < H.back().l))) return fixU; }   // (2.45.0) the colour that day was judged by, until a close outside the candle before decides again
            else L.conf = fix.conf; }
        return L.col(); };
    auto close = [&]() { zzStep(H, cur, z); H.push_back(cur); };
    auto open = [&](long long k) { fixed = held = false; col = 0; if ((int)H.size() < LEG_WARM) return; const Leg L = legOf(H, z, nullptr, day); col = L.col();
        const auto it = std::lower_bound(U.begin(), U.end(), k, [](const std::pair<long long, int>& p, long long x) { return p.first < x; });
        if (it != U.begin()) { const int u = (it - 1)->second; if (u != col) { if (u != 0 && u == -L.dir) held = true; else { fix = L; fix.conf = u != 0; fixU = u; fixed = true; } col = u; } } };   // that day's own close confirmed the leg (or not): so it does here
    auto put = [&](const Bar& b, bool isForm) {
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.c) || !std::isfinite(b.o) || !(b.h >= b.l) || !(b.c > 0)) return;
        const long long k = keyOf(b.t);
        if (!have || k != kk) {
            if (!have && b.t - per > startOf(k)) { return; }   // a first period the chart does not hold from its start: left out
            if (have) { close(); if ((int)H.size() >= LEG_WARM) { const int c = legOf(H, z, nullptr, day).col(); W.tl.push_back(std::make_pair(kk, c)); } }
            have = true; kk = k; cur = b; lc = H.empty() ? b.c : H.back().c; open(k); }
        else { cur.h = std::max(cur.h, b.h); cur.l = std::min(cur.l, b.l); cur.c = b.c; cur.v += b.v; }
        W.curK = kk; if ((int)H.size() < LEG_WARM) return;
        if (!isForm) lc = b.c; Bar x = cur; x.c = lc;   // (2.38.0) the last CLOSED 3-minute candle's close (none yet in this period = the last period's: no change)
        const int c = colour(&x); if (isForm) { W.now = c; return; }
        if (c != col) { aln::Ov o; o.key = k; o.t = b.t; o.col = c; W.ov.push_back(o); col = c; } W.now = c; };
    for (const Bar& b : B) put(b, false);
    if (form) put(*form, true);
    W.nC = (int)H.size(); W.last = W.tl.empty() ? 0 : W.tl.back().second; if (have && W.nC >= LEG_WARM) W.dir = legOf(H, z, &cur, day).dir; }   // (2.67.0)
// every candle closed (the market is closed): the colour after the last one
inline int legClosedNow(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, long long P) {
    std::vector<Bar> A = B; if (form) A.push_back(*form); if (A.empty()) return 0; Bar x = A.back(); x.t += P; x.o = x.h = x.l = x.c;   // one candle of the next period closes the last
    LegWalk W; legWalk(A, &x, per, mkt, P, nullptr, W); return W.last; }
// (2.67.0, Rassul 2026-12-31 06:20 / 06:21 / 06:27 CT) MARKDOWN = the daily and the 4-hour rotation down and their candle now red, the hourly rotation down and
// its last CLOSED candle red with its close below the Session VWAP; MARKUP = the mirror. A rotation = the ZigZag's direction (a gray, unconfirmed leg does
// not end it, nor does a "-" chip). May 2025 - Dec 29 2026, six markets, every hourly close: a new session low / high followed 81% of 6,704 with all of it, 57% of
// 3,512 with the daily and the 4-hour only (a read of direction: a quarter ADR further before a quarter back was 51%).
struct HourC { int col = 0, side = 0; long long key = 0; double o = 0, c = 0, vw = 0; };   // col: +1 green / -1 red; side: its close over (+1) / under (-1) the Session VWAP at that close; 0 = none / on it
// the last candle of period LTF_P before the hour curKey in the session of ft (B / VW = the 3-minute candles and the Session VWAP at each one's close)
inline HourC lastHour(const std::vector<Bar>& B, const std::vector<double>& VW, long long curKey, long long ft, double tick) {
    HourC r; if (VW.size() != B.size()) return r; const double e = tick > 0 ? tick * 0.1 : 1e-9; int i = (int)B.size() - 1;
    while (i >= 0 && hrKeyP(B[(size_t)i].t, LTF_P) >= curKey) --i;
    if (i < 0 || aln::sess(B[(size_t)i].t) != aln::sess(ft) || hrKeyP(B[(size_t)i].t, LTF_P) != curKey - 1) return r;   // the session's first hour: none closed yet; (review 2) a gap: not an hour from long ago
    r.key = hrKeyP(B[(size_t)i].t, LTF_P); r.c = B[(size_t)i].c; r.vw = VW[(size_t)i];
    for (int k = i; k >= 0 && hrKeyP(B[(size_t)k].t, LTF_P) == r.key; --k) r.o = B[(size_t)k].o;
    if (!std::isfinite(r.o) || !std::isfinite(r.c) || !(r.o > 0) || !(r.c > 0)) return HourC();
    r.col = r.c > r.o + e ? 1 : r.c < r.o - e ? -1 : 0; if (std::isfinite(r.vw) && r.vw > 0) r.side = r.c > r.vw ? 1 : r.c < r.vw ? -1 : 0; return r; }
// rD / r4 / r1 = the rotations, cD / c4 = the daily and the 4-hour candle now
inline int phaseOf(int rD, int cD, int r4, int c4, int r1, const HourC& h) { const int d = rD > 0 ? 1 : rD < 0 ? -1 : 0; return d && cD == d && r4 == d && c4 == d && r1 == d && h.col == d && h.side == d ? d : 0; }
// the daily chart's own colour after its last closed candle, and with one more candle f closed (E.d / ext / start = its ZigZag)
inline int legLast(const Engine& E, const Bar* f = nullptr) {
    if ((int)E.B.size() + (f ? 1 : 0) < LEG_WARM) return 0; Zz z; z.d = E.d; z.ext = E.ext; z.start = E.start; if (!f) return legOf(E.B, z, nullptr, E.perSec >= 86400).col();
    std::vector<Bar> B = E.B; zzStep(B, *f, z); B.push_back(*f); return legOf(B, z, nullptr, E.perSec >= 86400).col(); }
// a ZigZag wave drawn in its colour only once it is confirmed (T = the live view, nC = its closed candles)
inline bool legWaveOk(const Engine& T, const Wave& w, int nC) {
    const int n = (int)T.B.size(); if (w.s < 0 || w.e <= w.s || w.e >= n) return false; if (CHIP_ZZ) return !(w.live && w.dir != T.zzD);   /* (2.41.0) the newest coloured line goes the chip's way; the counter move after it is gray until the ZigZag turns */ if (!legConf(T.B, w.s, w.dir, std::min(nC - 1, w.live ? n - 1 : w.conf - 1))) return false;
    if (!w.live) return true; bool turn = false; for (int k = w.s + 1; k < n && !turn; ++k) turn = legTurn(T.B, nullptr, k, w.dir); return turn; }
// (1.99.7, Rassul 2026-12-15 17:10 CT "I think we first need alignment with the daily and the 3 hr .. i want a basic price wave indicator with
// zigzag and 3ma for the daily too .. similar to the 3 hr"; 17:12 his choices "ZigZag + 3-MA only (Recommended)", "Yes, a line in the RS box";
// the mockup daily-price-wave-mockup.html v1.0; 17:22 "build") THE ZIGZAG LINES ALONE (lsPriceWaveDaily): the wave lines zigLayout draws
// first, nothing else (no ratio, no badges) - green up, red down, the live leg dashed.
// (2.18.0, Rassul 2026-12-24 11:03 CT "so we keep the zig zag gray untill the rotaiton is confirmed") nC = the closed candles: a leg and its price stay grey until a close confirms it (legWaveOk)
inline std::vector<Prim> zigLines(const Engine& T, const View& v, int nC) {
    std::vector<Prim> P; if (!v.X || !v.Y || T.B.size() < 2) return P;
    for (const Wave& w : T.W) {
        if (w.s < 0 || w.e < 0 || w.s >= (int)T.B.size() || w.e >= (int)T.B.size() || w.e < v.first - 1 || w.s > v.last + 1) continue;
        Prim p; p.k = 2; p.col = !legWaveOk(T, w, nC) ? C_MA_GREY : w.dir > 0 ? C_UP : C_DN; p.dash = w.live;
        p.x0 = (int)std::lround(v.X(w.s)); p.y0 = (int)std::lround(v.Y(w.dir < 0 ? T.B[(size_t)w.s].h : T.B[(size_t)w.s].l));
        p.x1 = (int)std::lround(v.X(w.e)); p.y1 = (int)std::lround(v.Y(w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l));
        P.push_back(p); }
    return P;
}
// (2.0.2, Rassul 2026-12-16 05:01-05:02 CT "the zig zags should have prices ... i see it on the 3h ... but i dont see it on the dly price wave", form
// "Same as 3-hour") lsPriceWaveDaily: each wave's ratio at its pivot (its size vs the average of the last 20 waves of its direction, "-" = a down
// wave), placed as zigLayout places its ratio - 4 px off the pivot, over a high / under a low, the next row out when it would cover another one
inline std::vector<Prim> zigRatios(const Engine& T, const View& v, int nC) {
    std::vector<Prim> P; if (!v.X || !v.Y || !v.textW || T.B.size() < 2) return P;
    for (const Wave& w : T.W) {
        if (!(w.dr > 0) || w.e < 0 || w.e >= (int)T.B.size() || w.e < v.first || w.e > v.last) continue;
        const bool up = w.dir > 0; const std::string s = pivotPx(up ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l, T.tick); const int tw = v.textW(s);   // (2.12.0, Rassul 17:08 "the zig zags should have price not the ratio") the daily: the pivot's price (was the ratio)
        const int x = (int)std::lround(v.X(w.e)), y = (int)std::lround(v.Y(up ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l));
        Prim t; t.k = 1; t.s = s; t.col = !legWaveOk(T, w, nC) ? C_MA_GREY : up ? C_UP : C_DN; t.x0 = x - tw / 2; t.x1 = t.x0 + tw; t.bar = w.e;
        const int xr = std::min(v.r, v.lastX); if (t.x1 > xr) { t.x0 = xr - tw; t.x1 = xr; }   // the newest pivot: ends at the last candle, not dropped
        int edge = up ? y - 4 : y + 4; bool ok = false;
        for (int k = 0; k < 4 && !ok; ++k) { t.y0 = up ? edge - v.textH : edge; t.y1 = t.y0 + v.textH; ok = t.y0 >= v.t && t.y1 <= v.b && t.x0 >= v.l && t.x1 <= std::min(v.r, v.lastX);
            for (const Prim& q : P) if (ok && hits(t, q)) ok = false;
            if (!ok) edge = up ? t.y0 - 2 : t.y1 + 2; }
        if (ok) P.push_back(t); }
    return P;
}
// (1.99.7) THE ALIGN READ for the RS box's Align row (Rassul 17:28 CT "our first step will be to identify rotational alignement where both the
// daily and the 3hr are both rotating up or down and have closes below the 3ma, so both will have to be red or both will have to be green"):
// each chart's 3-MA COLOUR at its LAST CLOSED candle, as ma3Layout draws it - green = the ZigZag wave the candle is in is up and it closed above
// the 3-candle MA, red = down and below, grey = the close is against its wave. Aligned = the daily and the 3-hour both green or both red.
// (17:30 "regarding the close , it is based on the last close , because the current Last price which looks like the close may open above") the
// forming candle never counts: the colour is decided when a candle closes (the live view of the closed candles) and holds until the next close.
inline int lastMaState(const Engine& T) {   // +1 green, -1 red, 0 grey / none
    const int n = (int)T.B.size(); if (n < MA_N + 1) return 0; const int i = n - 1; const int wd = rotAt(T, i);   // (2.0.4) the confirmed rotation (was the drawn leg)
    const int st = ma3State(T, i, wd); return st == -2 ? 0 : st;
}
// the session (17:00 CT start, local seconds; k * 86400 - 7 h = its start) and the 3-hour bucket (0..7: 17-20, 20-23, 23-2, 2-5, 5-8, 8-11, 11-14,
// 14-16 - the bars of his 3-hour chart) of a bar that ENDS at tEnd
// (2.0.4: both use rotAt now - the confirmed 3-bar rotation.) (2.0.0) lastMaState(liveView(E, nullptr)) without copying the engine: the colour of the last CLOSED candle (= the last candle of E) - the leg in
// progress if it ends there, else the provisional opposite leg if that ends there, else grey (t_align2000 checks it on every candle of 5 charts)
inline int closedMa(const Engine& E) {
    const int n = (int)E.B.size(); if (n < MA_N + 1) return 0; const int i = n - 1; const int wd = rotAt(E, i);   // (2.0.4) the confirmed 3-bar rotation (2.0.0 - 2.0.3: the leg the live view drew, incl. the provisional opposite leg)
    const int st = ma3State(E, i, wd); return st == -2 ? 0 : st;
}
inline long long alSess(long long tEnd) { return aln::sess(tEnd); }   // (2.0.0) one definition, in AlignRead.h
inline int alBucket(long long tEnd) { return aln::bucket(tEnd); }
static const int AL_MIN_DAYS = 8;
struct AlignOut { int d = 0, h3 = 0; int nD = 0, n3 = 0; };   // the daily / 3-hour MA colour at the last closed candle (+1 green, -1 red, 0 grey / unknown); nD / n3 = closed daily / 3-hour bars
// (2.0.5) a closed daily / 3-hour candle for the overrides: its key, where it closed vs its 3-MA (+1 above, -1 below, 0 on it / no MA), its low / high
struct HtfC { long long key = 0; int side = 0; double lo = 0, hi = 0; };   // (2.0.9) side = its colour: +1 green (a red flip only), -1 red (a green flip only), 2 grey (either, the first close through), 0 unknown (none)
struct AlignCache { std::string mkt; double tick = 0; long long kD = LLONG_MIN, k3 = LLONG_MIN; int sD = 0, s3 = 0;
    std::vector<std::pair<long long, int> > tlD, tlH;
    std::vector<HtfC> cD, c3; LegWalk wD; };   // (2.18.0) wD: the daily chip (legWalk); cD no longer filled   // (2.0.5) every closed daily / 3-hour candle of the walk (oldest first) - alOverrides   // (2.0.0) every closed daily (session key) / 3-hour (bucket key) candle's colour at its close, oldest first (warm-up left out)
// B = the chart's closed bars (t = END, local seconds), per = its seconds per bar (180 .. 3600), form = the forming bar (may be null). The
// daily / 3-hour bars are built from them (a leading bucket / session the chart does not hold from its start is left out: its high / low
// would be short); the last one is forming (as on the daily / 3-hour chart: a bar is closed once a later one exists) and does not count; the
// closed ones are walked once - Price Wave's engine and live view, as the daily / 3-hour chart draws them - and the colour is kept until they change.
inline void alBars(const std::vector<Bar>& B, const Bar* form, int per, std::vector<Bar>& HD, std::vector<Bar>& H3) {   // the daily / 3-hour bars (t = END; the last one = forming)
    HD.clear(); H3.clear(); long long sD = LLONG_MIN, s3 = LLONG_MIN; bool skipD = false, skip3 = false;
    auto put = [](std::vector<Bar>& H, const Bar& b, long long tEndBucket, bool fresh) {
        if (fresh) { Bar x = b; x.t = tEndBucket; H.push_back(x); return; }
        Bar& x = H.back(); x.h = std::max(x.h, b.h); x.l = std::min(x.l, b.l); x.c = b.c; x.v += b.v; };
    const size_t nB = B.size() + (form ? 1 : 0);
    for (size_t i = 0; i < nB; ++i) {
        const Bar& b = i < B.size() ? B[i] : *form;
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.c) || !std::isfinite(b.o) || !(b.h >= b.l) || !(b.c > 0)) continue;
        const long long s = alSess(b.t), st = s * 86400 - 7 * 3600; const int k = alBucket(b.t); const long long key3 = s * aln::HTF_N + k;
        if (s != sD) { sD = s; skipD = HD.empty() && b.t - per > st; if (!skipD) put(HD, b, st + 23 * 3600, true); }
        else if (!skipD) put(HD, b, 0, false);
        if (key3 != s3) { s3 = key3; const long long b0 = st + (long long)k * aln::HTF_P; skip3 = H3.empty() && b.t - per > b0; if (!skip3) put(H3, b, k < aln::HTF_N - 1 ? b0 + aln::HTF_P : st + 23 * 3600, true); }   // (2.20.0) 4 hours
        else if (!skip3) put(H3, b, 0, false);
    }
}
inline AlignOut alignOf(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, double tick, AlignCache& C) {
    const bool fits = per > 0 && per <= aln::HTF_P && aln::HTF_P % per == 0; AlignOut o; if (!(fits || per == 10800) || (B.empty() && !form)) return o;   // (2.20.0) the 4-hour chart; a 3-hour chart: its days only
    //   // (2.0.0) a 3-hour chart too (its daily candles)
    if (C.mkt != mkt || C.tick != tick) { C.kD = C.k3 = LLONG_MIN; C.mkt = mkt; C.tick = tick; }   // another market: walk again
    std::vector<Bar> HD, H3; alBars(B, form, per, HD, H3);
    // (2.0.0) the walk keeps every closed candle's colour (closedMa: O(1) a candle) - the history the signals are judged by; the first warm candles
    // (8 days / 8 three-hour candles) are left out: unknown
    auto walk = [&](const std::vector<Bar>& H, int spb, long long& key, int& st, std::vector<std::pair<long long, int> >& tl, bool day, size_t warm, std::vector<HtfC>& hc) -> int {
        if (H.size() < 2) { tl.clear(); hc.clear(); key = LLONG_MIN; return 0; }
        const size_t nc = H.size() - 1; double sum = 0; for (size_t i = 0; i < nc; ++i) sum += H[i].h + H[i].l + H[i].c;
        const long long k = (long long)nc * 1000003LL ^ H[0].t ^ (H[nc - 1].t << 1) ^ (long long)std::llround(sum / (tick > 0 ? tick : 1e-9));
        if (k != key) { Engine E; E.htfMode = true; E.setMarket(mkt, tick, spb); tl.clear(); hc.clear();
            for (size_t i = 0; i < nc; ++i) { E.addBar(H[i]); const int c = closedMa(E); const long long kk = day ? aln::sess(H[i].t) : aln::bkey(H[i].t); if (i + 1 >= warm) tl.push_back(std::make_pair(kk, c)); st = c;
                double m = 0; HtfC q; q.key = kk; q.lo = H[i].l; q.hi = H[i].h; if (i + 1 >= warm && ma3State(E, (int)E.B.size() - 1, 0, &m) != -2) q.side = c == 0 ? 2 : c; hc.push_back(q); }   // (2.0.9) the side = its colour (green: a red flip on a 3-minute close below its low; red: a green flip above its high; grey: either)   // (2.0.5; review L2: no side in the warm-up - unknown is not overridden)
            key = k; }
        return st; };
    o.nD = HD.empty() ? 0 : (int)HD.size() - 1; o.n3 = H3.empty() ? 0 : (int)H3.size() - 1;
    legWalk(B, form, per, mkt, 86400, nullptr, C.wD); C.tlD = C.wD.tl; o.d = C.wD.last;   // (2.18.0) the daily: the ZigZag leg and its close
    //   // (review L) under 8 closed days the daily walk is unreliable (wrong 15 / 366 with 5 days, 1 / 366 with 10): "-"
    if (!fits) { C.tlH.clear(); C.c3.clear(); C.k3 = LLONG_MIN; o.n3 = 0; return o; }
    { const int h = walk(H3, (int)aln::HTF_P, C.k3, C.s3, C.tlH, false, 8, C.c3); o.h3 = o.n3 >= MA_N + 1 ? h : 0; }
    return o;
}
// (2.0.7, Rassul 2026-12-16 14:10 CT "ok.. build": the 2.0.6 review M1) the CME futures here are closed 4 - 5 PM CT Monday - Thursday and Friday 4 PM -
// Sunday 5 PM: then the last daily / 3-hour candle is finished, though IRT shows it as forming until the next session's first bar (local seconds)
inline bool mktClosed(long long nowLocal) {
    if (nowLocal <= 0) return false;
    long long day = nowLocal / 86400; if (nowLocal % 86400 < 0) --day; const long long tod = nowLocal - day * 86400; const int dow = (int)(((day + 4) % 7 + 7) % 7);   // 0 Sunday (1970-01-01 = Thursday)
    {   // (review M3) the full-day closures: Christmas and New Year's Day (closed from 4 PM the day before to 5 PM that day; a weekend after it stays closed)
        const long long z = day + 719468, era = (z >= 0 ? z : z - 146096) / 146097; const long long doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153; const int dd = (int)(doy - (153 * mp + 2) / 5 + 1), mm = (int)(mp < 10 ? mp + 3 : mp - 9);
        if (((mm == 12 && dd == 25) || (mm == 1 && dd == 1)) && tod < 17 * 3600) return true;
        if (((mm == 12 && dd == 24) || (mm == 12 && dd == 31)) && tod >= 16 * 3600) return true; }
    if (dow == 6) return true;
    if (dow == 0) return tod < 17 * 3600;
    if (dow == 5) return tod >= 16 * 3600;
    return tod >= 16 * 3600 && tod < 17 * 3600;
}
// (review M2) the forming candle's period is over: the market closed AND its period ended - a 3-hour candle at its END stamp, a day at 4 PM of its
// session (a candle that already belongs to the next session - a holiday's trading counted in the next day - is never finished early)
inline long long periodEnd(long long formT, int spb) { return spb >= 72000 ? aln::sess(formT) * 86400 + 16 * 3600 : formT; }
inline bool formDone(long long formT, int spb, long long nowLocal) { return mktClosed(nowLocal) && periodEnd(formT, spb) <= nowLocal; }
// the colour a candle gets when it closes: the engine of the closed candles + f, as if closed (closedMa)
inline int closedWith(const Engine& E, const Bar& f) { Engine T = E; T.addBar(f); return closedMa(T); }
// (2.0.7) the Trend row while the market is closed: the daily / 3-hour colours with today's day and its last 3-hour candle closed (0 = too few candles)
inline void alignClosedNow(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, double tick, int& d, int& h3) {
    d = 0; h3 = 0; std::vector<Bar> HD, H3; alBars(B, form, per, HD, H3);
    auto all = [&](const std::vector<Bar>& H, int spb) { if (H.size() < (size_t)MA_N + 1) return 0; Engine E; E.htfMode = true; E.setMarket(mkt, tick, spb); for (const Bar& b : H) E.addBar(b); return closedMa(E); };
    d = legClosedNow(B, form, per, mkt, 86400); h3 = all(H3, (int)aln::HTF_P);   // (2.18.0) the daily: legWalk   // the days: 8+ closed, as alignOf (review L7: all of them are closed here)
}
// (2.0.7, the 2.0.6 review L2) the 3-minute chart's override in force for the current day (day) / 3-hour candle: its colour, 0 = none
inline int ovInForce(const aln::Tl& T, bool day) {
    const std::vector<aln::Ov>& L = day ? T.OD : T.OH; const long long k = day ? T.curS : T.curK;
    int c = 0; for (const aln::Ov& o : L) if (o.key == k) c = o.col;   // (2.18.0 review 5) the newest one
    return c;
}
// (2.0.7) pin the segment ending on candle idx
inline void ma3PinAt(std::vector<Prim>& MA, const View& v, int idx, int st) {
    if (!v.X || idx < 0) return;
    const int x1 = (int)std::lround(v.X(idx));
    for (Prim& p : MA) if (p.k == 2 && p.x1 == x1) p.col = st > 0 ? C_UP : st < 0 ? C_DN : C_MA_GREY;
}
// (2.0.5, Rassul 2026-12-16 10:31 "the bo would need to close below the 3hr that closed above and for gold the 3 hr would need to close below the
// daily that closed above the 3ma", 10:34 "it could also be a 3min close below the daily bar that closed abvoe the ma too right , that would put the
// rotation back down", 10:36 "i'll take your recommendation", 11:00 "The point is for the rotations to be in the same direction") THE OVERRIDES: the
// candle before a period (C, the last closed daily / 3-hour candle) closed ABOVE its 3-MA - the first closed bar B of the period (3-minute on the
// 3-minute chart; 3-hour candles on the 3-hour chart for the days) that closes BELOW that candle's low turns the period red from that bar on, to the
// period's end; closed BELOW its 3-MA - the first close ABOVE its high turns it green. Green or grey alike (the mirror too). day = sessions, else
// 3-hour buckets. Ascending keys, one per period (the first close decides; closed bars never change - no repaint).
// (2.0.9 review M3) the candles' sides from the colours they are JUDGED by (a timeline: the daily / 3-hour chart's post, else the own walk): a candle in
// the timeline takes its colour there (grey = 2), the rest keep the own walk's - so a grey candle's flip is never the wrong way for the colour in force
inline std::vector<HtfC> sidesFrom(const std::vector<HtfC>& C, const std::vector<std::pair<long long, int> >& tl) {
    std::vector<HtfC> o = C;
    for (HtfC& q : o) { const auto it = std::lower_bound(tl.begin(), tl.end(), q.key, [](const std::pair<long long, int>& p, long long k) { return p.first < k; });
        if (it != tl.end() && it->first == q.key && q.side != 0) q.side = it->second == 0 ? 2 : it->second; }
    return o; }
inline std::vector<aln::Ov> alOverrides(const std::vector<Bar>& B, const std::vector<HtfC>& C, bool day) {
    std::vector<aln::Ov> out; if (C.empty()) return out; long long done = LLONG_MIN;
    for (const Bar& b : B) {
        const long long k = day ? aln::sess(b.t) : aln::bkey(b.t); if (k == done) continue;
        const auto it = std::lower_bound(C.begin(), C.end(), k, [](const HtfC& c, long long x) { return c.key < x; });   // the candle before: the last key under k
        if (it == C.begin()) continue;
        const HtfC& c = *(it - 1); if (c.side == 0 || !std::isfinite(b.c)) continue;
        const bool dn = c.side > 0 && b.c < c.lo, up = (c.side < 0 || c.side == 2) && b.c > c.hi;   // (2.0.9) grey (2): the first close through either side
        if (dn || up) { aln::Ov o; o.key = k; o.t = b.t; o.col = dn ? -1 : 1; out.push_back(o); done = k; } }
    return out;
}
// (2.12.9, Rassul 2026-12-19 13:45 CT "update the 3hr rotatin to instead be the hourly instead.") THE HOURLY GATE: on the 3-minute chart the Rly,
// BO / BD, their pullback tests, their Buy / Sell, the break line, the TgPoc and the Tpoc / TLpoc arrows (View::gate), the Signal chip's Rly and the
// Trend chip's second arrow use the 60-MINUTE colour where they used the 3-hour one - the same rule on hourly candles: each closed hourly candle's
// 3-MA colour (closedMa: the confirmed 3-bar rotation and the close vs its 3-candle MA; grey = against), a candle judged by the last hourly candle
// CLOSED before its hour, and the same flip inside the hour (alOverrides: a 3-minute close below the low of a green hour before it = red, above the
// high of a red one = green, the first close through either side of a grey one). Built from the chart's own candles (no post, no history file:
// closed candles never change, so the colours never change). The daily, the 3-hour chart, lsBreakout and lsCobSignal keep the 3-hour timeline.
inline long long hrKey(long long tEnd, long long P = 3600) { return cobs::floorDiv(tEnd - 1 - hrOff(P), P); }   // (2.17.6) P = the candle period: 3600 the hourly gate, 1800 the Trend row's 30-minute arrow
      // the hour holding a candle that ENDS at tEnd (= h30Key(tEnd, per, 3600) for a period dividing 60 minutes)
struct HrCache { std::string mkt; double tick = 0; long long key = LLONG_MIN; std::vector<std::pair<long long, int> > tl; std::vector<HtfC> hc; int last = 0; };
// the hourly candles of the chart's closed candles + the forming one (END = the hour's end; a leading hour the chart does not hold from its start
// is left out; the last one is the forming hour and is not walked)
inline void hrBars(const std::vector<Bar>& B, const Bar* form, int per, std::vector<Bar>& H1, long long P = 3600) {
    H1.clear(); long long kk = LLONG_MIN; bool skip = false; const size_t nB = B.size() + (form ? 1 : 0);
    for (size_t i = 0; i < nB; ++i) { const Bar& b = i < B.size() ? B[i] : *form;
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.c) || !std::isfinite(b.o) || !(b.h >= b.l) || !(b.c > 0)) continue;
        const long long k = hrKey(b.t, P);
        if (k != kk) { kk = k; skip = H1.empty() && b.t - per > k * P + hrOff(P); if (!skip) { Bar x = b; x.t = (k + 1) * P + hrOff(P); H1.push_back(x); } }
        else if (!skip) { Bar& x = H1.back(); x.h = std::max(x.h, b.h); x.l = std::min(x.l, b.l); x.c = b.c; x.v += b.v; } }
}
// every closed hourly candle's colour (oldest first, the first 8 left out: warm-up) and its side for the flips; walked again only when they change
inline void hrWalk(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, double tick, HrCache& C, long long P = 3600) {
    if (per <= 0 || per > P || P % per) { C.tl.clear(); C.hc.clear(); C.key = LLONG_MIN; C.last = 0; return; }
    if (C.mkt != mkt || C.tick != tick) { C.key = LLONG_MIN; C.mkt = mkt; C.tick = tick; }
    std::vector<Bar> H; hrBars(B, form, per, H, P);
    if (H.size() < 2) { C.tl.clear(); C.hc.clear(); C.key = LLONG_MIN; C.last = 0; return; }
    const size_t nc = H.size() - 1; double sum = 0; for (size_t i = 0; i < nc; ++i) sum += H[i].h + H[i].l + H[i].c;
    const long long k = (long long)nc * 1000003LL ^ H[0].t ^ (H[nc - 1].t << 1) ^ (long long)std::llround(sum / (tick > 0 ? tick : 1e-9));
    if (k == C.key) return;
    Engine E; E.htfMode = true; E.setMarket(mkt, tick, (int)P); C.tl.clear(); C.hc.clear(); C.last = 0;
    for (size_t i = 0; i < nc; ++i) { E.addBar(H[i]); const int c = closedMa(E); const long long kk = hrKey(H[i].t, P);
        if (i + 1 >= 8) { C.tl.push_back(std::make_pair(kk, c)); C.last = c; }
        double m = 0; HtfC q; q.key = kk; q.lo = H[i].l; q.hi = H[i].h; if (i + 1 >= 8 && ma3State(E, (int)E.B.size() - 1, 0, &m) != -2) q.side = c == 0 ? 2 : c; C.hc.push_back(q); }
    C.key = k;
}
// the flips inside an hour (as alOverrides for the daily / 3-hour): the first 3-minute close through the hourly candle before it
inline std::vector<aln::Ov> hrOverrides(const std::vector<Bar>& B, const std::vector<HtfC>& C, long long P = 3600) {
    std::vector<aln::Ov> out; if (C.empty()) return out; long long done = LLONG_MIN;
    for (const Bar& b : B) { const long long k = hrKey(b.t, P); if (k == done) continue;
        const auto it = std::lower_bound(C.begin(), C.end(), k, [](const HtfC& c, long long x) { return c.key < x; });
        if (it == C.begin()) continue;
        const HtfC& c = *(it - 1); if (c.side == 0 || !std::isfinite(b.c)) continue;
        const bool dn = c.side > 0 && b.c < c.lo, up = (c.side < 0 || c.side == 2) && b.c > c.hi;
        if (dn || up) { aln::Ov o; o.key = k; o.t = b.t; o.col = dn ? -1 : 1; out.push_back(o); done = k; } }
    return out;
}
// the hourly timeline (aln::Tl: H = the closed hours' colours, curK = the forming hour, hNow = the last closed hour's colour, OH = the flips; D unused)
inline aln::Tl hrTimeline(const HrCache& C, const std::vector<Bar>& B, long long formT, long long P = 3600) {
    aln::Tl T; T.curK = hrKey(formT, P); T.hNow = C.last; T.H = C.tl; T.curS = 0; T.dNow = 0;
    for (const aln::Ov& o : hrOverrides(B, C.hc, P)) {   // never a flip to the colour the hour already has (as the 3-minute chart's agrees())
        const int b = o.key >= T.curK ? T.hNow : aln::before(T.H, o.key); if (!(b == o.col)) T.OH.push_back(o); }
    return T;
}
// the colour a candle ending at tEnd is judged by, and the gate (the colour points the signal's way; grey / unknown = hidden)
inline int hrAt(const aln::Tl& T, long long tEnd, long long P = 3600) { const long long k = hrKey(tEnd, P); const int h = k >= T.curK ? T.hNow : aln::before(T.H, k); return aln::ovAt(T.OH, k, tEnd, h); }
inline bool hrShow(const aln::Tl& T, long long tEnd, int dir) { const int h = hrAt(T, tEnd); return h != 0 && h == dir; }
// (2.13.0) the hourly timeline of an engine's own candles (the last one = the forming hour's), the walk kept in the engine's shared cache
inline aln::Tl hrTimelineOf(const Engine& T) {
    if (T.B.empty()) return aln::Tl();
    if (!T.hrc) T.hrc = std::make_shared<HrCache>();
    const int per = T.perSec > 0 ? T.perSec : 180; hrWalk(T.B, nullptr, per, T.mkt, T.tick, *T.hrc);
    return hrTimeline(*T.hrc, T.B, T.B.back().t); }
// the Trend chip while the market is closed: the hourly colour with the last hour closed
inline int hrClosedNow(const std::vector<Bar>& B, const Bar* form, int per, const std::string& mkt, double tick, long long P = 3600) {
    std::vector<Bar> H; hrBars(B, form, per, H, P); if (H.size() < (size_t)MA_N + 1) return 0;
    Engine E; E.htfMode = true; E.setMarket(mkt, tick, (int)P); for (const Bar& b : H) E.addBar(b); return closedMa(E); }
// (2.17.7) the daily (and 3-hour) chips over time from an engine's own candles, as the 3-minute chart works them out (SWC_CLASS::alignRead) without the daily / 3-hour
// charts' posts: each closed day's / 3-hour candle's colour (days: 8 closed ones first) and the flips on a close through the candle before the period
struct DhCache { AlignCache C; size_t n = (size_t)-1; int per = 0; std::string mkt; Bar f, b; aln::Tl T; LegWalk h4; aln::Tl T4; LegWalk m3; aln::Tl T30; size_t n3 = (size_t)-1; int per3 = 0; std::string mkt3; Bar f3, b3; };   // (2.42.0) + the 30-minute chip over time, on its own
// a leg walk as a timeline (hrAt): H = the closed candles' colours, curK / hNow = the forming candle and the colour before it, OH = the changes inside a candle
inline aln::Tl legTl(const LegWalk& W) { aln::Tl T; T.curK = W.curK; T.hNow = W.last; T.H = W.tl; T.OH = W.ov; return T; }
inline DhCache& dhWalk(const Engine& E) {
    if (!E.dhc) E.dhc = std::make_shared<DhCache>(); DhCache& c = *E.dhc; static const Bar none; const Bar& f = E.B.empty() ? none : E.B.front(); const Bar& b = E.B.empty() ? none : E.B.back();
    auto eq = [](const Bar& x, const Bar& y) { return x.t == y.t && x.h == y.h && x.l == y.l && x.c == y.c; };
    if (c.n == E.B.size() && c.per == E.perSec && c.mkt == E.mkt && eq(c.f, f) && eq(c.b, b)) return c;
    c.n = E.B.size(); c.per = E.perSec; c.mkt = E.mkt; c.f = f; c.b = b; c.T = aln::Tl(); c.T4 = aln::Tl(); if (E.B.empty()) return c;
    const AlignOut a = alignOf(E.B, nullptr, E.perSec > 0 ? E.perSec : 180, E.mkt, E.tick, c.C); aln::Tl& T = c.T;
    T.curS = aln::sess(b.t); T.curK = aln::bkey(b.t); T.dNow = a.d; T.hNow = a.h3; T.D = c.C.tlD; T.H = c.C.tlH;
    T.OD = c.C.wD.ov;   // (2.18.0) the daily chip's changes inside a day
    for (const aln::Ov& o : alOverrides(E.B, sidesFrom(c.C.c3, T.H), false)) if ((o.key >= T.curK ? T.hNow : aln::before(T.H, o.key)) != o.col) T.OH.push_back(o);
    legWalk(E.B, nullptr, E.perSec > 0 ? E.perSec : 180, E.mkt, H4_P, nullptr, c.h4); c.T4 = legTl(c.h4);   // (2.17.9) the 4-hour, (2.18.0) by the ZigZag leg and its close
    return c; }
inline const aln::Tl& dhOf(const Engine& E) { return E.dhT ? *E.dhT : dhWalk(E).T; }
inline const aln::Tl& h4Of(const Engine& E) { return E.h4T ? *E.h4T : dhWalk(E).T4; }
inline void dhAt(const Engine& E, int i, int& d, int& h) { d = h = 0; if (i < 0 || i >= (int)E.B.size()) return; int h3 = 0; aln::at(dhOf(E), E.B[(size_t)i].t, d, h3); h = hrAt(h4Of(E), E.B[(size_t)i].t, H4_P); }
// (2.42.0) the third chip over time ((2.43.0) hourly), as the Trend row's third arrow (LTF_P): the host's own record (m3T), else worked out on this engine's candles
inline const aln::Tl& m3Of(const Engine& E) { if (E.m3T) return *E.m3T;
    if (!E.dhc) E.dhc = std::make_shared<DhCache>(); DhCache& c = *E.dhc; static const Bar none; const Bar& f = E.B.empty() ? none : E.B.front(); const Bar& b = E.B.empty() ? none : E.B.back();
    auto eq = [](const Bar& x, const Bar& y) { return x.t == y.t && x.h == y.h && x.l == y.l && x.c == y.c; };
    if (c.n3 == E.B.size() && c.per3 == E.perSec && c.mkt3 == E.mkt && eq(c.f3, f) && eq(c.b3, b)) return c.T30;
    c.n3 = E.B.size(); c.per3 = E.perSec; c.mkt3 = E.mkt; c.f3 = f; c.b3 = b; c.T30 = aln::Tl(); if (E.B.empty()) return c.T30;
    legWalk(E.B, nullptr, E.perSec > 0 ? E.perSec : 180, E.mkt, LTF_P, nullptr, c.m3); c.T30 = legTl(c.m3); return c.T30; }
inline int ltfAt(const Engine& E, int i) { return i < 0 || i >= (int)E.B.size() ? 0 : hrAt(m3Of(E), E.B[(size_t)i].t, LTF_P); }
// (2.17.6, Rassul 2026-12-24 08:57 CT "lets use the 30 min 3 bar rotation", 08:58 "basically the 3 min will instead refer to 30 min instead") THE TREND
// ROW'S THIRD ARROW: the 30-minute candles' chip ((2.43.0) the hourly candles', LTF_P); (2.18.0) by the same rule as the daily and the 4-hour (legWalk)
// the Price Wave pane's read of the 3-minute chart's hourly post (LRA_ALN1_<MKT>, aln::encode of hrTimeline): as aln::Reader, by the hour
struct HrReader {
    aln::Tl T; bool ever = false; std::string last;
    void read(const std::string* v, long long nowMs) { if (!v || (ever && *v == last)) return; aln::Tl x; if (aln::decode(*v, nowMs, 400LL * 86400000LL, x)) { T = x; ever = true; last = *v; } }
    bool show(long long tEnd, int dir) const { if (!ever) return true; if (hrKey(tEnd) > T.curK) return false; return hrShow(T, tEnd, dir); }
};
inline std::string hrPostKey(const std::string& mkt) { return "LRA_ALN1_" + aln::key(mkt).substr(8); }
// the daily / 3-hour chart's own MA colour (lsPriceWaveDaily / lsPriceWaveHTF post it): "<ms>|<state>|<bars>"; false = none, garbled or older than maxAgeMs
inline bool decPwr(const std::string& v, long long nowMs, long long maxAgeMs, int& d, long long* tEnd = nullptr) {   // (2.0.0, second review M1) + the poster's last closed candle (END time): "<ms>|<state>|<bars>|<tEnd>"; an older 3-field post = unknown (LLONG_MIN)
    d = 0; if (tEnd) *tEnd = LLONG_MIN; if (v.empty() || v.size() > 64) return false;
    const size_t a = v.find('|'); if (a == std::string::npos) return false; const size_t b = v.find('|', a + 1); if (b == std::string::npos) return false;
    char* e = nullptr; const long long ms = std::strtoll(v.c_str(), &e, 10); if (!e || *e != '|' || e == v.c_str()) return false;
    if (ms < 0 || nowMs < ms || nowMs - ms > maxAgeMs) return false;   // (review L) a negative / garbage stamp never reads as fresh
    const std::string ds = v.substr(a + 1, b - a - 1); if (ds != "1" && ds != "-1" && ds != "0") return false;
    const size_t c = v.find('|', b + 1);
    if (c != std::string::npos) { const std::string ts = v.substr(c + 1); char* e2 = nullptr; const long long t = std::strtoll(ts.c_str(), &e2, 10);
        if (ts.empty() || ts.size() > 20 || !e2 || *e2 != 0) return false;
        if (tEnd) *tEnd = t; }
    d = ds == "1" ? 1 : ds == "-1" ? -1 : 0; return true;
}
// (1.99.7 review M1) the MA segment that ends on the LAST CLOSED candle is drawn in the colour decided at its close (st = lastMaState of the closed
// candles' live view - what the Align row shows), not the one the forming candle's ZigZag would give it now: the chart and the Align arrow agree
inline void ma3PinLast(std::vector<Prim>& MA, const View& v, int iClosed, int st) {
    if (!v.X || iClosed < 0) return;
    const int x1 = (int)std::lround(v.X(iClosed));
    for (Prim& p : MA) if (p.k == 2 && p.x1 >= x1) p.col = st > 0 ? C_UP : st < 0 ? C_DN : C_MA_GREY;   // (2.0.6) + the forming candle's segment (not closed yet)
}
// (1.80.0, Rassul 2026-12-08 13:47 CT "i want to see the key levels so i can anticipate the level the rly and the test will sweep", "update mockup",
// 13:52 "this looks good", 13:54 "okay build") THE KEY-LEVEL LINES on a 3-hour+ chart (v.htf): each session's ON / London / Asia / prior day / prior
// week highs and lows as a line over that session's candles from when the level is known (prior day / week: the session start; Asia: the first
// candle starting at or after 2 AM; ON / London: the first candle ending after the 8:30 open) until a candle trades through it (a tick there) or
// the session ends; past sessions dimmed; the current session's unswept levels labelled right of the last candle - the nearest 2 above and 2 below
// the last close, levels at the same price on one label ("ONH/LonHI"), labels never overlapping. Colours: ON grey, London purple, Asia amber,
// prior day orange, prior week blue (2 px).
inline unsigned klDim(unsigned c) { const unsigned r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255; return ((r * 45 / 100) << 16) | ((g * 45 / 100) << 8) | (b * 45 / 100); }
// (1.99.5, Rassul 2026-12-15 15:40 CT "remove levels that are not in play", 15:42 "Within 1 ATR of price (Recommended)", 15:43 "go") a key-level
// line is drawn only on the candles where it is IN PLAY: within KL_REACH_ATR x the 3-hour ATR(14) (Wilder, through the candle before) of that
// candle's high (a high level) / low (a low level); it comes back when price returns within reach (one line per run of in-play candles). The
// current session's labels: only levels in play at the last candle. The sweep tick is always in play (the candle traded through the level).
static const double KL_REACH_ATR = 1.0;
static const int KL_SWEEP_BEFORE = 2;   // (2.7.4) the 3-hour key-level line: the sweep candle and the 2 before it
inline bool klInPlay(const Engine& E, const std::vector<double>& at, int i, double x, bool hi) {
    const int n = (int)E.B.size(); if (i < 0 || i >= n) return false;
    double a = i > 0 ? at[(size_t)i - 1] : 0.0; if (!(a > 0)) return true;   // no ATR yet (first 14 candles): as before; (review L1) never the candle's own range
    const Bar& b = E.B[(size_t)i]; const double d = hi ? x - b.h : b.l - x; return d <= KL_REACH_ATR * a; }
inline std::vector<Prim> keyLevelLayout(const Engine& E, const View& v, double tick)
{
    std::vector<Prim> out; const int n = (int)E.B.size(); if (!v.htf || n < 2 || !v.X || !v.Y || (int)E.cls.size() != n || !(tick > 0)) return out;
    static const char* const NM[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PDH", "PDL", "PWH", "PWL" };
    auto fam = [](const std::string& nm) { return nm.compare(0, 2, "ON") == 0 ? 0 : nm.compare(0, 3, "Lon") == 0 ? 1 : nm.compare(0, 4, "Asia") == 0 ? 2 : nm.compare(0, 2, "PD") == 0 ? 3 : 4; };
    static const unsigned COL[5] = { 0x009CA3AF, 0x00A78BFA, 0x00FBBF24, 0x00F97316, 0x003B82F6 };
    const long lastS = E.cls[(size_t)n - 1].sess; const long long om = E.openMin >= 0 ? (long long)E.openMin * 60 : 8 * 3600 + 1800;
    struct Lab { std::string nm; double v; unsigned c; }; std::vector<Lab> lab;
    for (const auto& kv : E.L) { const long sid = kv.first; int a = -1, z = -1;
        for (int i = 0; i < n; ++i) if (E.cls[(size_t)i].sess == sid) { if (a < 0) a = i; z = i; }
        if (a < 0 || z < v.first - 1 || a > v.last + 1) continue;
        const bool cur = sid == lastS;
        for (const char* nm0 : NM) { const auto it = kv.second.find(nm0); if (it == kv.second.end() || !std::isfinite(it->second)) continue;
            const std::string nm = nm0; const double x = it->second; const int f = fam(nm); const bool hi = nm.back() == 'H' || nm.back() == 'I';
            int s0 = a;
            if (f == 2) { s0 = -1; for (int i = a; i <= z; ++i) { const long long en = E.B[(size_t)i].t % 86400, st = (E.B[(size_t)i].t - E.perSec) % 86400; if (en > 2 * 3600 && st < 17 * 3600) { s0 = i; break; } } }   // (2.21.0) the candle over 2:00 AM too (was: from 2:00 AM on)
            if (f <= 1) { s0 = -1; for (int i = a; i <= z; ++i) { const long long en = E.B[(size_t)i].t % 86400; if (en > om && en < 17 * 3600) { s0 = i; break; } } }
            if (s0 < 0) continue;
            int sw = -1; for (int i = s0; i <= z; ++i) if (hi ? E.B[(size_t)i].h > x + tick * 0.25 : E.B[(size_t)i].l < x - tick * 0.25) { sw = i; break; }
            const unsigned c = cur ? COL[f] : klDim(COL[f]);
            const int y = (int)std::lround(v.Y(x)); if (y < v.t || y > v.b) continue;
            const int iz = sw >= 0 ? sw : z;   // the line's last candle
            int xEnd = sw >= 0 ? (int)std::lround(v.X(sw)) : (cur ? v.lastX : (int)std::lround(v.X(z) + v.bw * 0.5)); xEnd = std::min(xEnd, v.lastX);
            // (2.7.4, Rassul 2026-12-18 08:15 CT "i told you to get rid of these key levels on the chart because it makes it messy , only display when
            // they are being swept because they are in play then .") a level shows only where a candle SWEEPS it: a short line over the sweep candle
            // and the KL_SWEEP_BEFORE candles before it, ending in the sweep tick. A level no candle has swept is not drawn. (1.99.5: runs of candles
            // within 1 ATR)
            (void)iz; if (sw < 0) continue;
            {   const int i0 = std::max(s0, sw - KL_SWEEP_BEFORE); const int xa = std::max(v.l, (int)std::lround(v.X(i0) - v.bw * 0.5));
                if (xEnd > xa && (int)std::lround(v.X(sw)) <= v.lastX) { Prim l; l.k = 2; l.thin = f != 4; l.x0 = xa; l.x1 = xEnd; l.y0 = l.y1 = y; l.col = c; out.push_back(l);
                    Prim t; t.k = 2; t.thin = false; t.x0 = t.x1 = xEnd; t.y0 = y - 4; t.y1 = y + 4; t.col = c; out.push_back(t); } }
            if (cur && sw >= n - 2) { /* (2.7.4) labelled only while being swept: by the forming candle or the one before it */ bool m = false; for (Lab& q : lab) if (std::fabs(q.v - x) < tick * 0.5) { q.nm += "/" + nm; m = true; break; } if (!m) lab.push_back(Lab{ nm, x, COL[f] }); } } }
    // (1.81.0, Rassul 2026-12-08 14:38 CT "draw a small white line indicating the level that the rly or tst swept", 14:39 "build") a short white
    // line (3 candles) at the key level each Rly broke (its badge's 2nd line, on the first candle of the wave that crossed it) and each test's pivot
    // swept (on the pivot candle); the level's price from the session of those candles
    {   auto lvAt = [&](const std::string& nm0, int i0, int i1) { const std::string nm = nm0.substr(0, nm0.find('/')); double r = NAN; if (nm.empty()) return r;
            for (int i = std::min(i1, n - 1); i >= std::max(i0, 0); --i) { const auto it = E.L.find(E.cls[(size_t)i].sess); if (it == E.L.end()) continue; const auto q = it->second.find(nm); if (q != it->second.end() && std::isfinite(q->second)) return q->second; }
            return r; };
        auto tickAt = [&](double lv, int i) { if (!std::isfinite(lv) || i < v.first - 2 || i > v.last + 2) return; const int y = (int)std::lround(v.Y(lv)); if (y < v.t || y > v.b) return;
            Prim l; l.k = 2; l.thin = false; l.x0 = std::max(v.l, (int)std::lround(v.X(i) - v.bw * 1.6)); l.x1 = std::min(v.lastX, (int)std::lround(v.X(i) + v.bw * 1.6)); l.y0 = l.y1 = y; l.col = 0x00FFFFFF; if (l.x1 > l.x0) out.push_back(l); };
        for (size_t k = 0; k < E.W.size(); ++k) { const Wave& w = E.W[k]; if (w.s < 0 || w.e < 0 || w.e >= n) continue;
            if (w.rly && !w.cob) { const std::string nm = rlyBroke(E, k); const double lv = lvAt(nm, w.s, w.e); if (!std::isfinite(lv)) continue;
                int c = w.e; for (int i = w.s; i <= w.e; ++i) if (E.B[(size_t)i].l <= lv && E.B[(size_t)i].h >= lv) { c = i; break; } tickAt(lv, c); }
            else if (w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) { Wave tw; tw.lv = E.pullSwept(w); tw.dir = -w.dir; if (tw.lv.empty()) continue; const std::string key = cobKey(tw);
                if (key.empty() || brokeRank(key) >= 14) continue; tickAt(lvAt(key, w.e - 8, w.e), w.e); } } }
    if (lab.empty()) return out;
    const double px = E.B[(size_t)n - 1].c; std::vector<Lab> up, dn;
    for (const Lab& q : lab) (q.v >= px ? up : dn).push_back(q);
    std::sort(up.begin(), up.end(), [](const Lab& a, const Lab& b) { return a.v < b.v; }); std::sort(dn.begin(), dn.end(), [](const Lab& a, const Lab& b) { return a.v > b.v; });
    if (up.size() > 2) up.resize(2); if (dn.size() > 2) dn.resize(2);
    std::vector<std::pair<int, Lab> > ls; for (const Lab& q : up) ls.push_back(std::make_pair((int)std::lround(v.Y(q.v)), q)); for (const Lab& q : dn) ls.push_back(std::make_pair((int)std::lround(v.Y(q.v)), q));
    std::sort(ls.begin(), ls.end(), [](const std::pair<int, Lab>& a, const std::pair<int, Lab>& b) { return a.first < b.first; });
    const int h = v.textH + 2; std::vector<int> ly; for (size_t i = 0; i < ls.size(); ++i) { int y = ls[i].first; if (i && y - ly.back() < h + 1) y = ly.back() + h + 1; ly.push_back(y); }
    // (1.81.0, Rassul 2026-12-08 14:40 CT "only on the badges on the side, LonHI to LHI, AsiaHI to AHI, LonLO to LLO, ALO for asia low") short names on the labels only
    auto shortNm = [](std::string t) { auto sub = [&t](const char* a, const char* b) { size_t p = 0; while ((p = t.find(a, p)) != std::string::npos) { t.replace(p, std::strlen(a), b); p += std::strlen(b); } };
        sub("LonHI", "LHI"); sub("LonLO", "LLO"); sub("AsiaHI", "AHI"); sub("AsiaLO", "ALO"); return t; };
    for (size_t i = 0; i < ls.size(); ++i) { const Lab& q = ls[i].second; const std::string txt = shortNm(q.nm);   // (2.17.4, Rassul 2026-12-24 08:28 CT "dont put the price in the badge") the name only; was + the price
        const int w = (v.textW ? v.textW(txt) : (int)txt.size() * 7) + 8; int lx = v.lastX + 8; if (lx + w > v.r - 2) lx = v.r - 2 - w;
        const int y = ly[i]; if (y - h / 2 < v.t || y + h / 2 > v.b) continue;
        if (y != ls[i].first) { Prim c; c.k = 2; c.thin = true; c.x0 = lx - 6; c.x1 = lx; c.y0 = ls[i].first; c.y1 = y; c.col = q.c; out.push_back(c); }
        Prim f; f.k = 0; f.x0 = lx; f.x1 = lx + w; f.y0 = y - h / 2; f.y1 = y + h / 2; f.col = q.c; out.push_back(f);
        Prim t; t.k = 1; t.s = txt; t.col = 0x00000000; t.x0 = lx; t.x1 = lx + w; t.y0 = f.y0; t.y1 = f.y1; t.ctr = true; out.push_back(t); }
    return out;
}
// (1.83.0, Rassul 2026-12-08 15:00-15:03 CT "also create a Price Wave and Wave Volume for the HTF chart", "it will not need a read", "put the name of the indicators to the left top", "no blackspace", "build") THE HTF PANES (mockup v20): one block per ZigZag wave across its candles, filling the
// pane (no empty space, no read); mode 0 = Price Wave HTF (the wave's distance ratio w.dr), mode 1 = Wave Volume HTF (the wave's volume / the average
// of the previous 20 same-way waves, 5+); green up / red down, bright at 1.5+; the value above the block; the name at the top left
inline std::vector<double> htfVolRatios(const Engine& D) {
    std::vector<double> r(D.W.size(), 0.0);
    for (size_t k = 0; k < D.W.size(); ++k) { const Wave& w = D.W[k]; if (w.s < 0 || w.e < 0) continue; double sm = 0; int m = 0;
        for (size_t q = k; q-- > 0 && m < 20;) { const Wave& u = D.W[q]; if (u.dir != w.dir || u.s < 0 || u.e < 0) continue; sm += waveVol(D, u); ++m; }
        if (m >= 5 && sm > 0) r[k] = waveVol(D, w) / (sm / m); }
    return r;
}
inline std::vector<Prim> htfPaneLayout(const Engine& D, const View& v, int mode, const std::string& title) {
    std::vector<Prim> out; const int n = (int)D.B.size(); if (!v.X || n < 2) return out;
    const std::vector<double> vr = mode == 1 ? htfVolRatios(D) : std::vector<double>();
    auto val = [&](size_t k) { return mode == 1 ? vr[k] : D.W[k].dr; };
    double mx = 0; for (size_t k = 0; k < D.W.size(); ++k) { const Wave& w = D.W[k]; if (w.s < 0 || w.e < 0 || w.e < v.first || w.s > v.last) continue; const double x = val(k); if (std::isfinite(x)) mx = std::max(mx, x); }
    mx = std::max(mx, 1.0);
    const int th = v.textH, base = v.b - 2, hmax = std::max(8, v.b - v.t - th - 6);
    for (size_t k = 0; k < D.W.size(); ++k) { const Wave& w = D.W[k]; if (w.s < 0 || w.e < 0 || w.e < v.first || w.s > v.last || w.e >= n) continue;
        const double x = val(k); if (!(x > 0) || !std::isfinite(x)) continue;
        const int x0 = std::max(v.l, (int)std::lround(v.X(w.s))), x1 = std::min(v.lastX, (int)std::lround(v.X(w.e))); if (x1 <= x0) continue;
        const int h = std::max(2, (int)std::lround(x / mx * hmax)); const bool big = x >= 1.5 - 1e-9;
        Prim f; f.k = 0; f.x0 = x0; f.x1 = x1 - 1; f.y0 = base - h; f.y1 = base; f.col = w.dir > 0 ? (big ? C_UP : C_UP_DIM) : (big ? C_DN : C_DN_DIM); f.bar = w.e; out.push_back(f);
        char b[24]; if (mode == 1) std::snprintf(b, sizeof b, "%.1fx", std::min(99.9, x)); else std::snprintf(b, sizeof b, "%.1f", std::min(99.9, x));
        const int tw = v.textW ? v.textW(b) : (int)std::strlen(b) * 7; const int cx = (x0 + x1) / 2;
        if (x1 - x0 >= tw - 6) { Prim t; t.k = 1; t.s = b; t.col = C_TXT; t.plain = !big; t.ctr = true; t.x0 = cx - tw / 2 - 2; t.x1 = cx + tw / 2 + 2; t.y1 = std::max(v.t + th, base - h - 1); t.y0 = t.y1 - th; out.push_back(t); } }
    { Prim t; t.k = 1; t.s = title; t.col = C_TXT; t.x0 = v.l + 4; t.x1 = v.l + 4 + (v.textW ? v.textW(title) : (int)title.size() * 7) + 4; t.y0 = v.t + 1; t.y1 = v.t + 1 + th; out.push_back(t); }
    return out;
}
} // namespace swc

