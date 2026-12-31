/********************************************************************************
 *  OptionsProfile.cpp  --  Investor/RT RTX extension  lsOptionsProfile  "Options Profile"  3.7.0  (2026-12-24; THE BASELINE + the last 30 minutes and the day, NOTES-OptionsProfile-3.6.0.md)
 *  2.4.0 - THE OPTIONS FROM INVESTOR/RT, NO EXCEL (Rassul 18:37 CT "now i need you to make the options in irt work so we dont have these issues
 *  with excel", 20:52 "yes"; OptFeedLogic.h 1.0.0): the options imported into IRT (Data -> Import Data -> Ticker Symbols, Rithmic's own
 *  symbols "G4TZ6 P3640", Instrument Defaults Future Option + the market's exchange) are read every second from IRT (getProperty: bid, ask,
 *  sizes, last, volume, settle) and written as the same lsFlexLevels\LRA-OptStream-<product>-<series>.csv the Excel reader wrote, so this
 *  read and the OptStream reader's sold / bought count work unchanged. One chart per market writes it (the first Options Profile of the
 *  market); a 1 s timer keeps it going when no ticks come. The series = the one of this market's weekly codes in IRT's .All Symbols that
 *  expires next (looked up once a minute; at once when it expires). Status: FEED line.
 *  REVIEW-240 (independent review 21:50 CT, all fixed before the first install): only this market's live series kept from .All Symbols (B1);
 *  nothing written before a two-sided futures quote, volumes only after 3 writes with data (S1); a 500 ms timer and 1.5 s at most between
 *  writes (S2); only the written strikes read every second, sizes / settle once a minute (S3); no import list = the list looked at every
 *  5 min (S4); every native call behind a structured-exception guard + a busy flag (S5, BUILD-LESSONS #57); a series with no data skipped
 *  (S6); the chart's words in IRT terms - "Import GC strikes" (S7); no float noise (S8); the write retried at once (S10).
 *  ON HOLD (Rassul 22:18 CT "lets hold off on this approach"): the feed is OFF unless lsFlexLevels\LRA-OptFeed-ON.txt exists - no owner, no
 *  timer, no .All Symbols scan, no file; the chart reads the Excel boards' files exactly as 2.3.0. Status: FEED,off.
 *  2.3.0 - put support on the right strike (Rassul 09:41 "go and fix", after the independent data review REVIEW-DATA.md): the contract
 *  offset uses the file's expected move (a gap under 1/4 EM is timing noise, not a contract: GC drew every strike 2.5 lower and PS on
 *  3655 instead of the 3650 put wall), the chart / board futures difference the same way (the read's key strike = the badge's strike),
 *  the strikes reach one strike step past the wave (OptLeftLogic 1.3.0), a chart symbol change (the roll) starts the chart over, the
 *  first read of a long flow file in 512 KB steps.
 *  2.2.0 - the read's numbers fixed (Rassul 2026-12-21 07:57 "fix the numbers and show updated mockup"): OptFlowLogic 1.2.0.
 *
 *  2.1.0 - THE OPTIONS READ from the Rithmic stream (Rassul 22:35 "now that you have the data , how will the read look ?", 22:46 "keep the
 *  most valueable informaiton", 22:48 "put this read at the top , below the ready line", 22:54 "put the IV line first.. double check for
 *  memory leaks, design, code reviews and test", 23:01 "test and check this for all the markets"; mockup options-read-rithmic-mockup.html v5):
 *  under "since ..." a status line (green dot "Ready · live 1s", or an amber dot + what to fix) and three lines - IV at the key strike
 *  since the extreme, puts / calls sold v bought at the key strike, calls / puts near the money (OptFlowLogic.h 1.0.0 has every rule).
 *  Data: lsFlexLevels\LRA-OptStream-<product>-<series>.csv (the LRA OptStream reader, every second) and (after the independent review) the
 *  reader's own count, lsFlexLevels\LRA-OptFlow-<product>-<series>-<session>.csv (sold / bought per strike as it happens, the futures and
 *  option midpoints per minute) - read as it grows, so a restart simply reads it again; this plugin writes nothing but its status. The key
 *  strike = the PS (up wave) / CR (down wave) row's price, less the chart / board futures difference, matched to the stream's nearest
 *  strike; without MenthorQ the stream's own biggest put / call volume. Review fixes: every stream file listed by its write time and only
 *  the fresh ones opened (a week of expiries no longer hides the live board), the followed board kept while it is fine, the read refreshed
 *  from draw when no ticks come, the texts fit the column (regular weight, trimmed if still too wide), the column starts under the Event
 *  Calendar's box (LRA_ECR_) when that box sits at the pane's top-left.
 *
 *  2.0.0 - THE OPTIONS PROFILE ON THE LEFT (Rassul 2026-12-20 12:34 CT "im thinking of having a seperate options profile on the left side of
 *  the chart that will have the CR and PS bades and info", 15:38 "just use one color ... zone needs to be tigher", 15:41 "extend zone", 15:54
 *  "just remove we will just keep it simple", 16:05 "switch to Max OI ... just use Vol>OI", 16:07 "split the volume green bar by oi number in
 *  dark green", 16:10 "mOI and V>Oi", "mG", 16:14 "regarding put support it looks valid position", 17:35 "can you build the option profile we
 *  have so far ?"; mockup put-support-options.html View 1). OptLeftLogic.h 1.0.0 has every rule; this host only reads, measures and draws.
 *    ADD it once to the PRICE pane of the 3-minute chart. It draws a 190 px column at the pane's LEFT edge (under the IRT title row, over the
 *    oldest candles) for Price Wave's newest Rly / Cob / BO (or BD / bearish Cob, LRA_PBX_; an older Price Wave: LRA_PBA_):
 *      header "Options" / "since <the wave's extreme>"; a row per strike inside the wave: calls bar above (dark red = open interest, red =
 *      traded today), puts bar below (dark green = open interest, green = traded today), the support side's interest number, the tags
 *      mV / mOI ("mV,OI" on one strike) / mG, the PS / CR badge, the strike
 *    and on the chart the ZONE (up wave: PS to PS + 0.5 ATR, green; down wave: CR - 0.5 ATR to CR, red), translucent, from the wave's
 *    extreme candle to the last candle or the first close through it, with the PS line (2 px) and the CR line (1 px) along it.
 *    Rows and the zone never paint over the HOD / LOD table (BoxDock LRA_HLT_). Data: lsFlexLevels\LRA-Dealer-<MKT>.csv (OVK / OVH / OVP +
 *    dealer_irt file rows 2.6 OVOP / OVOC / OVG), the contract offset as 1.4.x. MenthorQ data 30+ min old: the header says so, nothing else.
 *    The old right-side Opt Vol / 30m columns (1.x, in the Limit Profile's slot) are gone: no LRA_OPW_ slot request, LRA_PFO_ cleared.
 *  ---- 1.x history ----
 *  OptionsProfile.cpp  --  Investor/RT RTX extension  lsOptionsProfile  "Options Profile"  1.0.1  (2026-12-09 13:50 CT: 1.0.1 = the independent review fixes; 1.0.0 13:00 CT)
 *
 *  Rassul 2026-12-09 11:35 CT "lets make this part of the seperate options profile", 12:29 "lets just build the opt vol and 30m change for now",
 *  12:50 "lets build without gex", 12:58 "next to the key levels but to their left. show mockup first", 13:00 "ok build"
 *  (mockup claude.ai/artifact/9kwzPMNxoUgNgcQmmPcrx1).
 *
 *  ADD it once to the PRICE pane (with the Limit Profile on the chart: the Limit Profile 2.92.0 makes room for it left of the Key Levels column).
 *    - two columns: Opt Vol (options traded today per strike, bars pointing left toward price) | 30m change (contracts added in the last 30
 *      minutes, green, pointing right); ratio = value / median of the strikes within 1 expected move; colour and text by intensity
 *      (under 1.0x / 1.5x / 2.0x / 2.0x+); the darker part of an Opt Vol bar = puts, C / P when one side is 70%+
 *    - three lines that stop at the price pane edge: OpRes (red) / OpSup (green) = the biggest Opt Vol strike above / below price, OPoc (cyan
 *      bar with a white outline) = the Opt Vol retracement POC of lsSweepCobZig's latest Rly / Cob; each with its 30m state
 *      (Building / Holding / Quiet)
 *    - a dot in the header row: MenthorQ data age (green < 10 min, yellow 10-30, red > 30)
 *    - (1.4.8) no read box under the headers ("remove the read at the top"); only without the Limit Profile slot (no columns) the 3-line read
 *      box (OpRes / OPoc / OpSup) is drawn at the pane's top right so the levels never vanish
 *  Data: lsFlexLevels\LRA-Dealer-<MKT>.csv (OVK / OVH / OVP rows, PRICE, SYMBOL), MenthorQ's contract; a chart on another contract (a roll)
 *  is shifted by the measured spread (the chart's close at the file's minute - the file's price). No gamma. No settings. Never touches orders.
 *  Status: lsFlexLevels\OptionsProfile.status-<MKT>-<spb>.txt (every 30 s).
 ********************************************************************************/
// PURPOSE (Rassul 2026-12-29 20:30 CT, keep it in mind whenever this is worked on, sharpened or improved): the options profile on the LEFT finds the LOCAL CR and PS after a wave. It is compared alongside the Vpoc and the LPoc: the same pullback, three reads.
// Judge every change by that: does it name the strike where THIS pullback can turn? Not the day's biggest strike - that is the right profile's job (LevelsProfLogic.h, kol::walls).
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
#include "OptLeftLogic.h"
#include "OptFlowLogic.h"   // (2.1.0) the read from the Rithmic stream
#include "OptLiveLogic.h"
#include "OptGexLogic.h"         // (3.8.0; 3.15.0 again; 3.16.0 as MenthorQ) the GEX column: the market makers' net GEX per SPX strike
#include "OptWriteLogic.h"       // (3.0.0) the writing column + the full read
#include "ReinforceLogic.h"      // (2.9.0) the exchange with the Reinforcement pane: LRA_RFL_ (its two lines), LRA_OPL_ (Prism)   // (2.7.0) the read from MenthorQ's Prism (lra.mq_prism): put writing / call buying
#include "OptFeedLogic.h"   // (2.4.0) the stream written from the options imported into IRT
#include "DealerLogic.h"
#include "BannerBoard.h"
#include "BoxDock.h"         // (2.0.0) the HOD / LOD table keep-out (LRA_HLT_)
#include "HostSlot.h"
#define LSPERF_PLUGIN "OptionsProfile"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <cstdint>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <new>
#include <string>
#include <vector>
#if defined(_MSC_VER)
#pragma comment(lib, "kernel32.lib")
#endif

#ifndef OPF_RITHMIC
#define OPF_RITHMIC 0   // (2.5.0, Rassul 2026-12-22 09:37 CT) 1 = the read from the Rithmic options stream + the IRT options feed (the tests; kept, off)
#endif
#define OPF_VERSION "3.26.0"   // (3.26.0, Rassul 2026-12-31 06:58 CT "also remove the signal column") no Signal column (OPF_SIGCOL 0; 1 = 3.21.0 - 3.25.0, its tests build with it); the Buy / Sell badges on the candles stay
// was #define OPF_VERSION "3.25.0"   // (3.25.0, Rassul 2026-12-29 19:58 CT on gold 3560, "the left was right  because you cannot have ps so close to the top , so it was cr"; 20:01 "so you are using the exsitin g logic on the left") OptLeftLogic 1.15.0 = the logic of 3.23.2 again; 3.24.0 was never installed // (3.23.2, 2026-12-29 13:42 CT) the PS / CR ratio is always there (OptLeftLogic 1.13.2); (3.23.1, 2026-12-29, the independent reviews Rassul asked for 13:06 CT) no flicker of a strike's side while price sits on it; NQ: the ratios, dots and strike numbers row by row
// was #define OPF_VERSION "3.23.0"   // (3.23.0, Rassul 2026-12-29 13:02 CT "ok but it thinkj a ratio would also help") the Net GEX column (OptGexLogic 1.7.0): "GEX" + the total of the strikes near price in the title; a strike of 2.0x the average or more has its ratio under its amount
// was #define OPF_VERSION "3.22.0"   // (3.22.0, Rassul 2026-12-29 12:19 - 12:49 CT, mockup big_strike_selling) every strike has the ratio the PS / CR badges have (its puts at / under price, its calls over it, against the average strike of that side): gray, bold green / red from 2.0x; a dot where options are sold (the Day column's strikes, OptWriteLogic 3.7.0): green = puts, red = calls
// was #define OPF_VERSION "3.21.1"   // (3.21.1, 2026-12-29, the review) a chart too narrow for the columns: their rectangles leave the board; a Signal badge goes on time without a price change
// was #define OPF_VERSION "3.21.0"   // (3.21.0, Rassul 2026-12-29 09:15 CT "instead of having the day column , lets have a signal column instead  that indicates Buy and Sell signals ... stay for a max of 15m", 09:39 "yes buyild") THE SIGNAL COLUMN (owl::signalColumn, Price Wave 2.54.0's LRA_BSG_) in the Day column's place;
//   the one-sided PS / CR zone is left out while the Limit Profile 3.3.0 draws its band (LRA_PCB_)
// was "3.20.0"   // (3.20.0, Rassul 2026-12-29 09:07 CT "remove the Day column") SHOW_DAY 0: the column and what is worked out for it are off; the chart starts where it stood
// was "3.19.0"   // (3.19.0, Rassul 2026-12-29 05:08 CT) the CR / PS prices (1.5x or more) go to Price Wave for the Buy / Sell badges (LRA_OPZ_)
// was "3.18.0"   // (3.18.0, Rassul 2026-12-28 08:51 CT) a PS / CR needs 1.5x the typical strike (OptLeftLogic 1.12.0); an earlier day's net GEX is not drawn from 8:30 AM until the first reading of the day (OptGexLogic 1.6.0). was "3.17.1": (3.17.1, Rassul 2026-12-26 20:25 CT "bpoc on gex profilt", his gold picture) PS / CR come back after a reload on a closed market (the wave is read again in draw); nothing shows in the strip above the columns; (3.17.0, Rassul 2026-12-26 19:12 CT "both positive and negative gamma should be facing price") OptGexLogic 1.5.0: every Net GEX bar points right, to price; the column 88 px (was 142)   // was "3.16.0": (3.16.0, Rassul 2026-12-26 08:49 CT "for the gamma profile , i want to see the gamma like in menthorq") MenthorQ's dollars, bars both ways from a zero line; was 3.15.0 ( Rassul 2026-12-25 20:52 CT "i also want to add the gamma profiles ,so add them and use ndx prism for nq  and spx prism for es.. go") the gamma column is back at the left edge, as it was in 3.10.1: ES = SPX's Prism, NQ = NDX's Prism (a reading every 10 minutes), market makers, in contracts per 5 / 10 points; the others MenthorQ's regular net GEX (OptGexLogic 1.3.1). The mG tag stays off. was "3.14.0": (3.14.0, Rassul 2026-12-25 10:34 CT "i also think the read at the top can be removed", 10:35 "keep it simple") the title only: no "SPX, last 30 min", no two lines, no "since ..." (OptLeftLogic 1.10.0). was "3.13.0": (3.13.0, Rassul 2026-12-25 10:04 CT "give the number there too  put the number on top and ration below") the Day column: the contracts written, under them their ratio (OptWriteLogic 3.5.0). was "3.12.0": (3.12.0, Rassul 2026-12-25 09:25 CT "simplifying it to just have Day column", 09:42 "yes") the "30 min" half of the column is gone on every market (OptWriteLogic 3.4.0). was "3.11.0": (3.11.0, Rassul 2026-12-25 09:21 CT "best to stick with oi and volume wihtout the gamma  to identify put support and call resistance", 09:24 "yes ,  lets just keep it simple") the GEX / contracts column and the mG tag are gone on every market (OptLeftLogic 1.9.0). was "3.10.1": (3.10.1, Rassul 2026-12-25 08:11 CT "i think yes, but can you double check with chatgpt and gemini") the contracts are per 5 points on ES and 10 on NQ (OptGexLogic 1.3.1). was "3.10.0": (3.10.0, Rassul 2026-12-25 07:36 CT "can you determine the amount the mm will have to hedge instead", 07:48 "just goto this strike version", 07:53 "shouldn't we be consistent with menthorq") the GEX column of ES and NQ in contracts per point the market makers buy (+) or sell (-) when price gets to the strike (OptGexLogic 1.3.0). was "3.9.0": (3.9.0, Rassul 2026-12-24 19:01 CT "for the other markets you can just use the regular model with net gex", 19:03 NDX's Prism for NQ) the GEX column on every market (OptGexLogic 1.2.0, mq_fast 1.8.0). was "3.8.1": (3.8.1, Rassul 2026-12-24 17:48 CT "ok lets add this") the GEX column stays on after the close with the last reading (OptGexLogic 1.1.0, mq_fast 1.7.1). was "3.8.0": (3.8.0, Rassul 2026-12-24 16:44 CT "a secone column behingd the bars that have net gex", 16:53 "lets first try only net gex", 16:55 "add the number labels") ES: a GEX column left of the profile, the market makers' net GEX per SPX strike from Prism (OptGexLogic 1.0.0; the row PZNG from lra.mq_prism 1.3.0). was "3.7.0": (3.7.0, Rassul 2026-12-24 11:14 CT "why is there no badge for the call writing strike ?   why are there so many strikes ?", 11:20 "i 'll go withtyour recommendaiton") the 30 min | Day column: the 3 strikes a side with the most contracts, within half a normal day of price; the box = the first of them (OptWriteLogic 3.3.0)   // (3.6.0, Rassul 2026-12-23 23:45 CT "some indicator indincating that this is the most amount of writing", 23:47 "build") the Day number of the strike with the most contracts written sits in a filled box, one a side; (23:44 CT "use 20") gold and crude: 20 contracts in the 30 minutes (was 10)
// was #define OPF_VERSION "3.5.0"   // (3.5.0, Rassul 2026-12-23 22:26 CT "multiple values like last 30 m and day", 22:30 "build") the column has two numbers a strike: the last 30 minutes and the day's strongest 30 minutes. was "3.4.0": (3.4.0, Rassul 2026-12-23 21:02 CT "go with 30 min which would show the change at multiple strikes letting you know where support and resistance is in advance right without requirement structure to form") the "Last 30 min" column, one bar a strike, and both lines count the last 30 minutes; the strikes show without a wave too. (3.3.0, Rassul 2026-12-23 19:07 - 19:54 CT "this will be our base line . it is simple and effective") one column again: two lines (put writing, call buying), bars, tags, badge; no amounts, no second column, no dealers line. ES: SPX with Prism; NQ, gold, crude: MenthorQ with the live trades (Databento). (3.2.0, Rassul 2026-12-23 14:41 "The column for the es should use prism and use spx", 14:42 "I agree that ps and cr need at least 1 and your recommendation .go") the ES column = SPX from Prism, net contracts, in Prism's hours, nothing outside them (14:49); a PS / CR needs 1.0x, else the bigger move before it (Price Wave 2.16.2 LRA_PBM_). (3.1.7, 13:25 CT, Rassul 13:19 "where are the rest of the strikes ?") both columns show every strike on the chart, not only the wave's; (3.1.6, 12:33 CT, Rassul 12:29 "are the bar heights the same ?") both columns: 6 px bars, the calls' on the C line, the puts' on the P line; (3.1.5, 12:15 CT, Rassul 12:08 "check the alignment") the C / P pairs sit on the Options column's own rows, only its strikes; (3.1.4, 2026-12-23 second opinion: Gemini, ChatGPT) the live trades file read in the second it was written in is read once more. (3.1.3, 2026-12-23 Rassul 10:49 CT) the zone runs to the last candle while it holds (OptLeftLogic 1.5.2). (3.1.2, 2026-12-23 Rassul 10:24 CT) the number beside a strike belongs to the longer bar (OptLeftLogic 1.5.1). (3.1.1, 2026-12-23 Rassul 10:11 CT) the read is under the Options title again (3.1.0 had it on the reinforcement column). (3.0.0, 2026-12-23 Rassul 08:53 / 08:54 / 09:09 "ok i'll go with your recommendation", options-profile-full-read.html) THE WRITING COLUMN (OptWriteLogic.h): calls and puts bought / sold at each strike since the high, from the live option trades of ES, NQ, gold and crude, and the full read on top (the answer, the key strike, the other side); the levels stay SPX / NDX. 2.9.1: the ratio and the width. (2.9.0, 2026-12-23 Rassul 07:07 / 07:13 "yes", "try databento") with the Reinforcement pane on the chart the two lines are the pane's (his live option trades; also gold), and this plugin hands it MenthorQ's Prism read (SPX / NDX) as the second opinion; without the pane as 2.8.1. was 2.8.1: (2.8.1, 2026-12-22 the full review Rassul asked for at 22:43) a file that cannot be opened for a moment no longer empties the column; nothing about the day's options after 3:00 PM; a chart switched to another symbol is cleared; a normal day's range is measured again once the candles are loaded; the study file names its chart. was "2.8.0"   // (2.8.0, 2026-12-22 Rassul 22:32 "yes" to the mockup) a down wave: "Dealers sell drops ?" / "Dealers: no help" from the ES / NQ options' own gamma (OptLiveLogic 2.1.0, the PZG row)
// was #define OPF_VERSION "2.7.0"   // (2.7.0, 2026-12-22 Rassul 21:06 "i think we need to come to a solution that only uses menthorQ", 21:14 "yes") the same two lines from MenthorQ alone: SPX / NDX puts sold v bought at the PS badge, calls above price (OptLiveLogic 2.0.0, the file's PZ rows from lra.mq_prism); the Databento file is no longer read
// was #define OPF_VERSION "2.6.0"   // (2.6.0, 2026-12-22 Rassul 20:03 "go and then lets finalize the design") two lines under "Options": put writing + call buying from the live option trades (OptLiveLogic 1.0.0); the PS / CR text lines went (18:20 "it is just publicating")
// was #define OPF_VERSION "2.5.0"   // (2.5.0, 2026-12-22 Rassul 09:55 CT "it should be looking for the most put interest int he retracement") both badges = the most total interest in the retracement (OptLeftLogic 1.4.0); 09:37 "we will stop using rithmic for options information and just stick with what we can get from menthorq": the Rithmic read and feed are off (OPF_RITHMIC 0)
// was #define OPF_VERSION "2.4.0"   // (2.4.0, 2026-12-21 20:52 CT Rassul "yes") the options read from IRT (imported symbols) and written as the stream file: no Excel
// was #define OPF_VERSION "2.3.0"   // (2.3.0, 2026-12-21 09:41 CT Rassul "go and fix") put support on the right strike: offsets under 1/4 EM = 0, the read uses the badge's strike, symbol change resets
// was #define OPF_VERSION "2.2.0"   // (2.2.0, 2026-12-21 07:57 CT Rassul "fix the numbers and show updated mockup") the read keeps its 3 lines with the contracts ("Puts sold 12 v 0"), a 3-print minimum, "est." on the Ready line, IV against its own noise and "quotes lagging" (OptFlowLogic 1.2.0; reader 1.4.0)
// was #define OPF_VERSION "2.1.0"   // (2.1.0, 2026-12-20 22:54 CT Rassul "put the IV line first.. double check for memory leaks, design, code reviews and test") the read under the title from the Rithmic stream (OptFlowLogic.h 1.0.0, OptLeftLogic 1.1.0 HeadRead)
// was #define OPF_VERSION "2.0.1"   // (2.0.1, 2026-12-20 22:31 CT Rassul "can you make the put support more transparent and you dont need to place the putsupport price range label on top of the putsupport") the zone fill is 30% of the badge colour (OptLeftLogic 1.0.1 C_ZONE_PUT / C_ZONE_CALL, still translucent; the key edge line stays full colour) and the "low - high" label above / below the zone is gone
// was #define OPF_VERSION "2.0.0"   // (2.0.0, 2026-12-20 17:35 CT Rassul "can you build the option profile we have so far ?") the left Options profile + the zone (OptLeftLogic.h 1.0.0)
// was #define OPF_VERSION "1.4.8"   // (1.4.8, 2026-12-11 18:56 CT Rassul "remove the read at the top")
#define OPF_NAME "OptionsProfile"

#if defined(_WIN32)
static std::string opfFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
#else
static std::string opfFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : ".") + "/InvestorRT/rtx/lsFlexLevels/"; }   // (2.1.0) the Linux host tests
#endif
static long long opfNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct OPCtx { int dir = 0; double org = 0, ext = 0; long long extDt = 0; std::string src = "none", moreTxt; std::vector<olp::Move> more; };   // (3.2.0) more = the bigger moves before it (LRA_PBM_), newest first
struct OPState {
    std::string mkt, sym, chart, root; long spb = 0;
    std::string path; long long stamp = -2, checkMs = -100000, statusMs = -100000, clearMs = -100000;
    // (2.6.0, 2.7.0) the options read
    ogx::Feed G; std::string gWhy = "not read"; long long gMs = -100000, gLoads = -1; int gOn = 0; std::string gDraw = "off"; int gW = 0; ogx::Near gNear;   // (3.8.0) the GEX column; gW = the pane's width
    oll::Feed P; long long loads = 0;   // the dealer file's PZ rows; how often it was read
    oll::Read live; std::string liveWhy = "not read"; long long liveMs = -100000, liveLogMs = -100000; double adr = 0; bool adrEm = false; double liveK = std::nan(""); int liveSide = 0; bool liveShort = false; long long adrDay = -1, liveExt = 0; long adrBars = 0;
    std::string liveSig, liveLogSig; int liveLogN = 0; long long liveLogDay = 0; bool liveOn = false;
    // (3.0.0) the writing column: the live option trades (one copy per market for all charts), this pullback's read, its rectangle
    owl::Sig sig; long long sigInv = -100000; std::vector<owl::Sig> sigs;   // (3.21.0) this chart's Price Wave post; every market's newest signal
    std::vector<int> dots; double pc1 = 0; std::shared_ptr<const rfl::Feed> W; owl::Read wr; owl::Lines wl; std::vector<int> wRow; owl::Day wd; std::string wdKey; std::string wWhy = "not read", wSig, wDraw = "off"; long long wMs = -100000; bool wOn = false; int wL = 0, wT = 0;
    ovl::Hist H; olp::Snap N; dl::Data D; bool ovBad = false, usable = false; int snapBad = 0; std::string src; double srcRatio = 0; olp::TopRead top;   // src: (2026-12-22) "SPX" / "NDX" = the index chain's rows (OVSRC)
    long nbOff = -1; long long stampOff = -3; double off = 0; bool offOk = false; std::string offWhy;
    OPCtx ctx; long nbSeen = -1; long long nbChgMs = 0, ctxMs = -100000; std::string ctxPost;
    long long ageMin = -1; double atr = 0, px = 0; long long tExt = 0; int iExt = -1;
    olp::Out out; std::string outSig;
    bdk::TableWatch tw;   // (review) LRA_HLB_ = the HOD / LOD table + strip + header: nothing of ours paints on it
    int shown = 0, hidden = 0, zoneDrawn = 0, zoneEnd = -1; long long draws = 0; std::string drawWhy = "not drawn";
    // (2.1.0) the Rithmic stream and the read
    ofl::Flow flow; ofl::Snap snap; ofl::Read read; std::string streamName, flowPath, keySrc = "none", writing; double keyK = std::nan(""), futOff = 0, testK = std::nan("");
    double futVol = -1; std::vector<long long> events; long long calMs = -100000;
    double cx = std::nan("");       // (2.5.0) the far price against the wave since its extreme (down wave: the highest high, up wave: the lowest low)
    double xClose = std::nan("");   // (2.3.0) up wave: the lowest close of a completed candle after the extreme (down wave: the highest)   // (2.3.0) the futures traded since the extreme, the market's releases
    long long streamMs = -100000, nowKey = 0; int nowYear = 0, streamFiles = 0, streamOpened = 0, flowReadFail = 0;
    // (2.1.0 review) the Event Calendar's box at the pane's top-left (LRA_ECR_): the column starts under it
    int ecBottom = 0;
    // (2.4.0) THE FEED (OptFeedLogic.h): the options imported into IRT -> the stream file, written by the market's owner chart
    bool feedOwner = false, feedTimerOn = false; int feedTimerId = 0; long long feedTimerFires = 0;
    std::vector<std::string> feedSyms; std::vector<ofd::Row> feedRows; std::string feedSeries, feedFile, feedWhy = "not started", feedUTime;   // feedSyms: emptied once the rows are made (REVIEW-240 N11)
    long long feedListMs = -100000, feedMs = -100000, feedExpiry = 0, feedWrites = 0, feedFails = 0, feedReads = 0, feedCalls = 0;
    int feedRowsOut = 0, feedSeriesSeen = 0, feedSymbolsSeen = 0, feedPageSize = 0; double feedTookMs = 0, feedListTookMs = 0, feedMaxMs = 0;
    long long feedGapMs = 900;   // the time between two writes: 900 ms, longer when a write takes long (10x its time, 1.5 s at most: REVIEW-240 S2 - the reader
                                 // calls a 3 s step a gap)
    // REVIEW-240: S5 the busy flag (BUILD-LESSONS #57), faults and the quiet period after one; N1 the timer asked once; B1 the true .All Symbols
    // size, the cut and the expired options seen; S4 this market's import list exists; S3 sizes / settle once a minute; S6 dead series
    bool feedOn = false; long long feedOnMs = -100000;   // (ON HOLD 22:18) the feed runs only while lsFlexLevels\LRA-OptFeed-ON.txt exists (looked at every 20 s)
    bool feedTimerTried = false, feedBusy = false, feedCapped = false, feedHasList = false; long long feedBusyMs = 0, feedFaults = 0, feedOffUntil = 0;
    long long feedPageTrue = 0, feedListFileMs = -100000, feedSlowMs = -100000, feedEmptyMs = 0, feedNoQuote = 0; int feedExpiredSeen = 0, feedDeadSeen = 0;
    std::map<std::string, long long> feedDead;   // series -> skipped until (ms)
    double fPrev[4] = { -1, -1, -1, -1 };   // the futures bid / ask / last / volume at the last write (a change = the futures update time)
};

class OptionsProfile : public cppExtension {
public:
    SS_SAFE_DIALOG(OptionsProfile, OPF_NAME)
    OptionsProfile() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<OPState> slot_;
    void clear() { OPState* S = slot_.get(this, false); if (S) feedStop(*S); if (S && !S->sym.empty()) { bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_PFO_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_OPC_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_OWC_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_OPZ_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_OPL_", S->sym, S->spb, S->chart), std::string()); } slot_.release(this); }
    void pump();
    void loadFile(OPState& S, long long nowMs);
    void contractOffset(OPState& S);
    void readCtx(OPState& S, long long nowMs);
    void measure(OPState& S);
    void rebuild(OPState& S);   // (3.17.1)
    void stream(OPState& S, long long nowMs);   // (2.1.0)
    void liveRead(OPState& S, long long nowMs);   // (2.6.0)
    void handOver(OPState& S, long long nowMs);
    void dayRange(OPState& S, long long nk);      // (3.0.0) S.adr: a normal day's range, once a day
    void writeRead(OPState& S, long long nowMs);   // (3.0.0) the writing column's numbers
    void liveLog(OPState& S, long long nowMs, long long nowKey);
    void feedTick(OPState& S);                    // (2.4.0) the options from IRT -> the stream file (the market's owner chart)
    void feedClaim(OPState& S);
    void feedStop(OPState& S);
    virtual int timer(RTX_EVENT* e);
    static std::map<std::string, OPState*>& feedOwners() { static std::map<std::string, OPState*> m; return m; }   // market -> the chart that writes it
    static std::map<int, OPState*>& feedTimers() { static std::map<int, OPState*> m; return m; }
    void status(OPState& S, long long nowMs);
    void text(int x, int y, const std::string& s, unsigned col, int sz, bool bold, int align)   // align 0 left, 1 right, 2 centre; y = the text's middle
    {
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor((COLOR)col);
        const short yy = (short)(y - (short)(sz * 0.45f + 0.5f)); RCT rc;
        if (align == 1) rc.set((short)(x - 400), (short)(yy - sz), (short)x, (short)(yy + sz)), rc.drawText(s.c_str(), false, true);
        else if (align == 2) rc.set((short)(x - 300), (short)(yy - sz), (short)(x + 300), (short)(yy + sz)), rc.drawText(s.c_str(), true, false);
        else rc.set((short)x, (short)(yy - sz), (short)(x + 600), (short)(yy + sz)), rc.drawText(s.c_str(), false, false);
    }
    // (2.1.0 review) a text wider than maxW px: first without the " \xB7 " separator, then cut with ".." (never below 10 pt)
    std::string fit(const std::string& s, int sz, bool bold, int maxW)
    {
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f);
        auto w = [&](const std::string& x) { return (int)getTextWidth(x.c_str(), -1); };
        if (w(s) <= maxW) return s;
        std::string t = s; const size_t d = t.find(" \xB7 ");
        // (2.2.0 review) a read line ("Puts sold 12 v 3 \xB7 2 prints ?"): drop the " \xB7 word" part and keep " ?" ("...340 1 print ?" read as 3401);
        // other texts (the status): the separator becomes a space
        if (d != std::string::npos) {
            if (t.size() >= 2 && t.compare(t.size() - 2, 2, " ?") == 0 && d + 3 < t.size() - 2) t = t.substr(0, d) + " ?"; else t.replace(d, 3, " ");
            if (w(t) <= maxW) return t; }
        while (t.size() > 4 && w(t + "..") > maxW) t.pop_back();
        return t + "..";
    }
    void oval(int l, int t, int r, int b, unsigned fill)   // (3.22.0) a filled circle
    { setPen((COLOR)fill, 1, P_SOLID); CBRUSH q((COLOR)fill, PAT_SOLID); q.set(); RCT o; o.set((short)l, (short)t, (short)r, (short)b); o.drawOval(DRAW_OPAQUE); }
    void box(int l, int t, int r, int b, unsigned fill, unsigned edge, int w, bool translucent = false)
    { if (r <= l || b <= t) return; RCT rc; rc.set((short)l, (short)t, (short)r, (short)b); rc.draw((short)w, (COLOR)edge, (COLOR)fill, translucent ? DRAW_TRANSLUCENT : DRAW_OPAQUE, PAT_SOLID); }
    void line(int x1, int y1, int x2, int y2, unsigned col, int w)
    { setPen((COLOR)col, (short)w, P_SOLID); PNT a; a.set(0, 0.0f); a.h = (short)x1; a.v = (short)y1; a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = (short)x2; b.v = (short)y2; b.drawLineTo(); }
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<OptionsProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<OptionsProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); OptionsProfile* me = static_cast<OptionsProfile*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

// the dealer file: re-read only when its stamp changes, checked at most every 3 s; bounded (2 MB)
void OptionsProfile::loadFile(OPState& S, long long nowMs)
{
    if (nowMs - S.checkMs < 3000 && nowMs >= S.checkMs) return;
    S.checkMs = nowMs;
    const long long st = dl::fileStamp(S.path); if (st == S.stamp) return;
    // (2.8.1, review) read first: a file that is being replaced or scanned right now keeps the last good data (its age still counts) and is tried again in 3 s
    std::ifstream f(S.path.c_str(), std::ios::binary); if (!f) return;
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg);
    if (sz <= 0) return;
    std::string t((size_t)std::min<std::streamoff>(sz, (std::streamoff)(2u << 20)), '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
    if (t.empty()) return;
    S.stamp = st; ++S.loads; S.H.clear(); S.N = olp::Snap(); S.D = dl::Data(); S.ovBad = false; S.snapBad = 0; S.src.clear(); S.srcRatio = 0; S.P.clear(); S.G.clear();
    size_t i = 0; std::vector<std::string> snapRows;
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        std::string ln = t.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        if (ln.compare(0, 4, "OVK|") == 0 || ln.compare(0, 4, "OVH|") == 0 || ln.compare(0, 4, "OVP|") == 0) { if (!S.ovBad && !ovl::parseLine(S.H, ln)) S.ovBad = true; continue; }
        if (ln.compare(0, 5, "OVOP|") == 0 || ln.compare(0, 5, "OVOC|") == 0 || ln.compare(0, 4, "OVG|") == 0) { snapRows.push_back(ln); continue; }   // (2.0.0) after the volume rows
        if (ln.compare(0, 6, "OVSRC|") == 0) { S.src = olp::sourceName(ln); S.srcRatio = owl::ratioOf(ln); continue; }
        if (ogx::isRow(ln)) { ogx::parseLine(S.G, ln); continue; }   // (3.8.0) before the other PZ rows
        if (oll::isRow(ln)) { oll::parseLine(S.P, ln); continue; }   // (2.7.0)
        if (ln.compare(0, 4, "NODE") == 0) continue;
        dl::parseLine(S.D, ln);
    }
    if (S.ovBad) S.H.clear();
    for (const std::string& ln : snapRows) if (!olp::parseSnapLine(S.N, S.H, ln)) ++S.snapBad;
    if (!ogx::isIndex(S.mkt) && S.H.ok() && std::llabs(S.N.t - S.H.t.back()) <= olp::SNAP_MAX_LAG_S) ogx::fromSnap(S.G, S.H.k, S.N.gex, S.N.t);   // (3.9.0) MenthorQ's regular net GEX: the grid the volume bars show
}

// the contract offset: 0 on MenthorQ's contract; else the chart's close at the file's minute - the file's PRICE (as 1.4.7)
void OptionsProfile::contractOffset(OPState& S)
{
    const long n = getBarCount();
    if (n == S.nbOff && S.stamp == S.stampOff) return;
    S.nbOff = n; S.stampOff = S.stamp; S.off = 0; S.offOk = true; S.offWhy.clear();
    const char* sy = getSymbol(); const std::string chartSym = sy ? sy : "";
    if (S.D.chartSym.empty() || dl::sameContract(chartSym, S.D.chartSym)) return;
    auto refuse = [&](const char* why) { S.offOk = false; S.offWhy = why; S.nbOff = -1; };
    if (!S.D.hasPrice || S.D.asofSo < 0) { refuse("another contract month and no MenthorQ price / time to measure the spread"); return; }
    if (n < 2) { refuse("chart not loaded yet"); return; }
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime); if ((long)cl.count < n || (long)dt.count < n) { refuse("chart not loaded yet"); return; }
    auto dayOf = [&](long i, double& so) -> long long { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
        so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec; return (long long)(t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; };
    long hit = -1;
    if (S.D.y > 0) {
        const long long want = (long long)S.D.y * 10000 + S.D.mo * 100 + S.D.d; long lo = 0, hi = n - 1;
        while (lo <= hi) { const long mid = lo + (hi - lo) / 2; double so = 0; const long long dy = dayOf(mid, so);
            if (dy < want || (dy == want && so <= S.D.asofSo)) { if (dy == want) hit = mid; lo = mid + 1; } else hi = mid - 1; }
    } else {
        for (long i = n - 1, lo = std::max(0L, n - 3000); i >= lo; --i) { double so = 0; dayOf(i, so); if (so <= S.D.asofSo) { hit = i; break; } } }
    if (hit < 0) { refuse("no chart candle at the MenthorQ file's time"); return; }
    float o = 0;
    // (2.3.0 review) with the file's expected move, as the Limit Profile does: a gap under a quarter of it is timing noise (GC: -2.5 on
    // the stale GCEZ26 label while MenthorQ and the chart are both Feb), only a real roll spread shifts the strikes
    // (2.3.0, review F8) only where a roll spread is far bigger than the timing noise (GC ~30 v +4..+6, ES ~60, NQ ~250): CL's 0.30 roll
    // spread is under a quarter of its expected move (0.45) and HG's 0.01-0.03 is about its quarter - there every gap is a spread
    const bool noiseRule = S.mkt == "GC" || S.mkt == "ES" || S.mkt == "NQ";
    if (dl::offsetFor((float)cl[hit], S.D.px, o, noiseRule ? S.D.em : 0.0f)) S.off = o; else refuse("spread over 3%");
}

// Price Wave's newest wave: LRA_PBX_ (Rly / Cob / BO / BD, Price Wave 2.2.0+), else LRA_PBA_ (Rly / Cob): "<ms>|dir,origin,extreme,extreme bar time,..."
void OptionsProfile::readCtx(OPState& S, long long nowMs)
{
    S.ctx = OPCtx(); std::string val; const char* src = "LRA_PBX_";
    if (S.sym.empty()) return;
    if (!bb::bbGet(bb::key("LRA_PBX_", S.sym, S.spb, S.chart), val) || val.empty()) { src = "LRA_PBA_"; if (!bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), val)) return; }
    if (val.size() >= 400) return;
    const size_t bar = val.find('|'); long long st = -1;
    if (bar == std::string::npos || !bb::num(val.substr(0, bar), st) || nowMs < st) return;
    if (!(nowMs - st <= bb::FRESH_MS || ((S.nbChgMs == 0 || st >= S.nbChgMs - 5000) && nowMs - st <= 24LL * 3600 * 1000))) return;   // fresh, or no new candle since (as 1.4.x)
    const std::vector<std::string> f = bb::split(val.substr(bar + 1), ',', 8); long long d = 0, xt = 0;
    if (f.size() < 4 || !bb::num(f[0], d) || (d != 1 && d != -1) || !bb::num(f[3], xt) || xt <= 0) return;
    char* e1 = nullptr; char* e2 = nullptr; const double org = std::strtod(f[1].c_str(), &e1), ext = std::strtod(f[2].c_str(), &e2);
    if (!e1 || *e1 || !e2 || *e2 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0) || (d > 0 ? !(ext > org) : !(ext < org))) return;
    S.ctx.dir = (int)d; S.ctx.org = org; S.ctx.ext = ext; S.ctx.extDt = xt; S.ctx.src = std::string(src) + (d > 0 ? " up " : " down ") + f[1] + " -> " + f[2];
    // (3.2.0, Rassul 2026-12-23 14:42 CT) the bigger moves before it (Price Wave 2.16.2+): "<ms>|<side>,<origin>,<extreme bar time>|<origin>,<extreme>,<counter move>;..." - only those posted with this very wave
    if (src[4] == 'P' && std::string(src) == "LRA_PBX_" && bb::bbGet(bb::key("LRA_PBM_", S.sym, S.spb, S.chart), val) && val.size() < 400) {
        const std::vector<std::string> q = bb::split(val, '|', 3); if (q.size() == 3 && q[1] == f[0] + "," + f[1] + "," + f[3]) {
            for (const std::string& t : bb::split(q[2], ';', olp::MAX_MOVES)) { const std::vector<std::string> n = bb::split(t, ',', 4); if (n.size() != 3) break; double v[3]; bool ok = true;
                for (int i = 0; i < 3; ++i) { char* e = nullptr; v[i] = std::strtod(n[(size_t)i].c_str(), &e); if (n[(size_t)i].empty() || !e || *e || !std::isfinite(v[i])) ok = false; } if (!ok || !(v[0] > 0) || !(v[1] > 0)) break;
                olp::Move m; m.org = v[0]; m.ext = v[1]; if (v[2] > 0) m.cx = v[2]; S.ctx.more.push_back(m); }
            if (!S.ctx.more.empty()) S.ctx.moreTxt = q[2]; } }
}

// the chart side: the last price, ATR(13) (Wilder), the extreme candle's index and its Central time key
void OptionsProfile::measure(OPState& S)
{
    S.px = 0; S.atr = 0; S.iExt = -1; S.tExt = 0;
    const long n = getBarCount(); if (n < 15) return;
    RTARRAY hi(barHigh), lo(barLow), cl(barClose); RTARRAYI dt(barDateTime);
    if ((long)cl.count < n || (long)hi.count < n || (long)lo.count < n || (long)dt.count < n) return;
    S.px = (double)cl[n - 1]; S.pc1 = n > 1 ? (double)cl[n - 2] : S.px; S.futVol = -1; S.xClose = std::nan(""); S.cx = std::nan("");
    const long a0 = std::max(1L, n - 300); double atr = 0; int k = 0;
    for (long i = a0; i < n; ++i) { const double tr = std::max((double)hi[i], (double)cl[i - 1]) - std::min((double)lo[i], (double)cl[i - 1]);
        if (!std::isfinite(tr)) continue;
        if (k < 13) { atr += tr; ++k; if (k == 13) atr /= 13.0; } else atr = (atr * 12.0 + tr) / 13.0; }
    S.atr = k >= 13 ? atr : 0;
    if (S.ctx.dir != 0 && S.ctx.extDt > 0) {
        for (long i = n - 1, stop = std::max(0L, n - 2000); i >= stop; --i) if ((long long)dt[i] == S.ctx.extDt) { S.iExt = (int)i; break; }
        if (S.iExt >= 0) { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[S.iExt], &t);
            S.tExt = ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
            // (2.3.0) the futures traded after the extreme candle (its end = the read's start): the net line's share
            RTARRAYI vol(barVolume); if ((long)vol.count >= n) { long long sum = 0; for (long i = S.iExt + 1; i < n; ++i) if (vol[i] > 0) sum += (long long)vol[i]; S.futVol = (double)sum; }
            // (2.3.0, Rassul 10:18 "B") the completed candles after the extreme (the forming one is not a close): the lowest / highest close
            for (long i = S.iExt + 1; i < n - 1; ++i) { const double c = (double)cl[i]; if (!std::isfinite(c)) continue;
                if (!std::isfinite(S.xClose) || (S.ctx.dir > 0 ? c < S.xClose : c > S.xClose)) S.xClose = c; }
            for (long i = S.iExt + 1; i < n; ++i) { const double x = (double)(S.ctx.dir > 0 ? lo[i] : hi[i]); if (!std::isfinite(x) || !(x > 0)) continue;   // (2.5.0) with the forming candle
                if (!std::isfinite(S.cx) || (S.ctx.dir > 0 ? x < S.cx : x > S.cx)) S.cx = x; } }
    }
}

static long long opfNowKey(int& nowYear);   // (further down)
static std::string opfRead(const std::string& p, size_t maxB);
void OptionsProfile::dayRange(OPState& S, long long nk)
{
    const long nb = getBarCount(); const long long today = (nk + 25200) / 86400;   // the trade date turns at 5 PM
    if (S.adrDay != today || ((S.adr <= 0 || S.adrEm) && nb > S.adrBars + 200)) {               // a normal day's range from this chart's own candles, once a day
        S.adrDay = today; S.adrBars = nb; std::vector<oll::DayRange> D; RTARRAY hi(barHigh), lo(barLow); RTARRAYI dt(barDateTime);
        if ((long)hi.count >= nb && (long)lo.count >= nb && (long)dt.count >= nb) for (long i = std::max(0L, nb - 12000); i < nb; ++i) { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
            oll::addBar(D, ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec), (double)hi[i], (double)lo[i]); if (D.size() > 60) D.erase(D.begin()); }
        S.adr = oll::normalRange(D, today, S.spb); S.adrEm = S.adr <= 0; if (S.adrEm) S.adr = S.D.em > 0 ? S.D.em : 0; }   // (2.8.1, review) MenthorQ's move only until the candles are loaded
}
// (3.0.0) the live option trades: one parsed copy per market for every chart, read again only when the file changed (looked at every 2 s). A half written or missing
// file leaves the last good copy (its own time says how old it is)
struct OWFeed { long long mt = -1, sz = -1, ms = -100000; bool sure = false; std::shared_ptr<const rfl::Feed> F; std::string why = "no live options file"; long long us = 0, loads = 0; };
static OWFeed& owFeed(const std::string& mkt, long long now)
{
    static std::map<std::string, OWFeed> all; OWFeed& q = all[mkt]; if (now - q.ms < 2000 && now >= q.ms) return q;
    q.ms = now; const std::string p = opfFlexDir() + "LRA-OptLive-" + mkt + ".csv"; long long mt = 0, sz = 0;
    {   struct stat st; if (stat(p.c_str(), &st) != 0) { if (!q.F) q.why = "no live options file"; return q; } mt = (long long)st.st_mtime; sz = (long long)st.st_size; }
    if (mt == q.mt && sz == q.sz && q.sure) return q;                                  // (3.1.4, second opinion) sure = read after the second it was written in: a rewrite in that same second has the same stamp
    const bool sure = (long long)std::time(nullptr) > mt;
    if (sz <= 0 || sz > (long long)rfl::MAX_FILE) { if (!q.F) q.why = "live options file size"; return q; }
    const std::string t = opfRead(p, rfl::MAX_FILE); const auto a = std::chrono::steady_clock::now(); std::shared_ptr<rfl::Feed> F = std::make_shared<rfl::Feed>(rfl::parse(t));
    if (!F->ok) { if (!q.F) q.why = F->why; return q; }                              // half written: looked at again in 2 s
    if (F->mkt != mkt) { if (!q.F) q.why = "the live options file is another market's"; return q; }
    q.us = (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - a).count(); q.mt = mt; q.sz = sz; q.sure = sure; q.F = F; q.why.clear(); ++q.loads; return q;
}
// (3.5.0, review) the day's strongest 30 minutes a strike has shown: one memory per market for every chart, kept in a small file so a restart of IRT does not lose it
struct OWMem { owl::Mem m; bool loaded = false, dirty = false; long long ms = -100000; };
static std::map<std::string, OWMem>& owMemAll() { static std::map<std::string, OWMem> all; return all; }
static std::string owMemPath(const std::string& mkt) { return opfFlexDir() + "OptionsProfile.day-" + mkt + ".txt"; }
static OWMem& owMem(const std::string& mkt) { OWMem& q = owMemAll()[mkt]; if (!q.loaded) { q.loaded = true; q.m = owl::memParse(opfRead(owMemPath(mkt), 64 * 1024), mkt); } return q; }
static bool opfWriteAtomic(const std::string& path, const std::string& text);
static void owMemSave(const std::string& mkt, long long now)   // at most every 20 s
{
    const auto it = owMemAll().find(mkt); if (it == owMemAll().end() || !it->second.dirty || (now - it->second.ms < 20000 && now >= it->second.ms)) return; it->second.ms = now; if (opfWriteAtomic(owMemPath(mkt), owl::memText(it->second.m, mkt))) it->second.dirty = false;
}
#ifndef OPF_SIGCOL
#define OPF_SIGCOL 0   // (3.26.0) 1 = the Signal column of 3.21.0 - 3.25.0
#endif
#ifndef OPF_SHOW_DAY
#define OPF_SHOW_DAY 0   // (3.20.0) 1 = the Day column of 3.4.0 - 3.19.0 (its tests build with it)
#endif
#ifndef OPF_DOTS
#define OPF_DOTS 1       // (3.22.0) a dot at the strikes where options are sold
#endif
// (3.4.0) the last 30 minutes at every strike: ES from MenthorQ's Prism (the dealer file's PZ rows), NQ, gold, crude from the live trades; once a second and only when something changed
void OptionsProfile::writeRead(OPState& S, long long nowMs)
{
    if (nowMs - S.wMs < 1000 && nowMs >= S.wMs && S.wSig.find(S.outSig) != std::string::npos) return;   // another file, price or wave: at once
    S.wMs = nowMs; owMemSave(S.mkt, nowMs); auto none = [&](std::string w) { S.wOn = false; S.wr = owl::Read(); S.wl = owl::Lines(); S.wWhy = w; S.wSig.clear(); };
    if (!OPF_SHOW_DAY && !OPF_DOTS) { S.W.reset(); none("the Day column is off"); return; }   // (3.20.0; 3.22.0: read again for the dots)
    const bool es = S.mkt == "ES"; if (!es) { if (!owl::known(S.mkt)) { S.W.reset(); none("too few option trades in this market"); return; } } else S.W.reset();
    if (!S.usable || !S.out.ok) { none("no profile"); return; }
    int yr = 0; const long long nk = opfNowKey(yr); dayRange(S, nk); std::string sg = S.outSig; char b[120];
    if (es) { std::snprintf(b, sizeof b, "|%.6g|%lld|%lld", S.adr, nk > nk / 86400 * 86400 + 54000 ? -1 : nk / 30, S.loads); sg += b; if (S.wOn && S.wSig == sg) return; 
        std::snprintf(b, sizeof b, "P|%lld|%zu|%.6g|%.6g|%d|%lld", S.loads, S.out.rows.size(), S.out.rows.empty() ? 0.0 : S.out.rows.front().k, S.out.rows.empty() ? 0.0 : S.out.rows.back().k, (int)S.out.oiOk, S.N.t); if (S.wdKey != b) { S.wd = owl::dayPrism(S.P, S.out, S.H); S.wdKey = b; }   // (3.5.0) once per file, not per tick
        S.wr = owl::fromPrism(S.P, S.out, nk);
        if (S.wr.ok) {   // only a reading of today, 8:30 AM - 3:00 PM, touches the memory. The file keeps every minute for an hour only, older ones every 5 minutes: a peak seen once stays
            owl::Day d = S.wd; owl::addNow(d, S.wr); std::vector<double> ks, op, oc; for (const olp::Row& r : S.out.rows) { ks.push_back(owl::indexStrike(r.k, S.srcRatio)); op.push_back(r.putOI); oc.push_back(r.callOI); }
            OWMem& M = owMem(S.mkt); if (S.srcRatio > 0 && S.out.oiOk && owl::carry(M.m, std::to_string(S.P.g.back().t / 86400), ks, d, op, oc)) M.dirty = true;   // no ratio or no open interest in the file: the memory is left alone
            owl::dayTo(S.wr, d); } }
    else {
        const OWFeed& q = owFeed(S.mkt, nowMs); S.W = q.F; if (!S.W) { none(q.why); return; }
        if (!rfl::fresh(*S.W, nk)) { none("the live options stopped " + (S.W->seen > 0 ? rfl::clock12(S.W->seen) : std::string("-"))); return; }
        if (!dl::sameContract(S.sym, S.W->und)) { none("the live options are on " + S.W->und); return; }
        const long long tEnd = (std::min(nk, S.W->seen + 60) / 60 + 1) * 60; if (nk - tEnd > 300) { none("closed since " + rfl::clock12(tEnd)); return; }   // the last 30 minutes of now, not of Friday
        std::snprintf(b, sizeof b, "|%.6g|%lld|%lld|%lld", S.adr, tEnd, q.loads, S.W->seen); sg += b; if (S.wOn && S.wSig == sg) return;
        std::snprintf(b, sizeof b, "T|%s|%lld|%lld", S.mkt.c_str(), q.loads, tEnd); if (S.wdKey != b) { S.wd = owl::dayTrades(*S.W, tEnd); S.wdKey = b;
            OWMem& M = owMem(S.mkt); if (owl::carry(M.m, std::to_string(S.W->start) + "/" + S.W->und, S.W->k, S.wd, S.W->op, S.W->oc)) M.dirty = true; }   // a peak inside the minute still running stays, too
        S.wr = owl::fromTrades(*S.W, S.out, tEnd, S.px, &S.wd); }
    if (!S.wr.ok) { none(S.wr.why); return; }
    S.wl = owl::linesOf(S.wr, S.out, S.px, S.adr, owl::proven(S.mkt)); S.wOn = true; S.wWhy = "ok"; S.wSig = sg;
}

// (2.6.0, 2.7.0) the two lines for this chart's pullback, from the dealer file's rows; at most twice a second and only when something changed
void OptionsProfile::liveRead(OPState& S, long long nowMs)
{
    if (S.mkt != "ES" && S.mkt != "NQ") { S.liveOn = false; S.liveWhy = "levels only in this market"; return; }
    if (nowMs - S.liveMs < 500 && nowMs >= S.liveMs) return;
    S.liveMs = nowMs; int yr = 0; const long long nk = opfNowKey(yr);
    auto none = [&](const std::string& why) { S.liveOn = false; S.live = oll::Read(); S.liveWhy = why; S.liveSig.clear(); S.top = olp::TopRead(); if (!S.sym.empty()) bb::bbSet(bb::key("LRA_OPL_", S.sym, S.spb, S.chart), std::string()); };
    if (!S.usable) { none("no usable MenthorQ data"); return; }
    if (S.ctx.dir == 0 || S.tExt <= 0) { none("no Price Wave wave"); return; }
    if (!S.out.ok) { none("no profile: " + S.out.why); return; }
    dayRange(S, nk);
    char sg[400]; std::snprintf(sg, sizeof sg, "%s|%.6g|%lld|%lld", S.outSig.c_str(), S.adr, nk / 30, S.loads);   // everything the profile depends on (the file's stamp, price, wave) + the clock: old Prism goes by itself
    if (S.liveOn && S.liveSig == sg) { handOver(S, nowMs); return; }
    S.liveSig = sg; if (S.liveExt != S.tExt || S.live.dir != S.ctx.dir) { S.liveExt = S.tExt; S.liveK = std::nan(""); S.liveSide = 0; S.liveShort = false; }
    S.top = olp::topRead(S.out, true, S.px, 2); const int bi = S.ctx.dir > 0 ? S.out.ps : S.out.cr; const double bk = bi >= 0 && (size_t)bi < S.out.rows.size() ? S.out.rows[(size_t)bi].k : std::nan("");
    S.live = oll::build(S.P, S.ctx.dir, bk, !S.top.grow.empty(), S.top.grew, S.top.voi, S.tExt, S.px, S.adr, S.off, nk, S.liveK, S.liveSide, S.liveShort);
    S.liveK = S.live.written ? S.live.k : std::nan(""); S.liveSide = S.live.aSide; S.liveShort = S.live.t3 < 0; S.liveOn = S.live.ok; S.liveWhy = S.live.why;
    if (S.live.ok) liveLog(S, nowMs, nk);
    handOver(S, nowMs);
}

// (2.9.0) MenthorQ's own answer (Prism: SPX / NDX) for the Reinforcement pane, again every few seconds: it is only used while fresh
void OptionsProfile::handOver(OPState& S, long long nowMs)
{
    if (S.sym.empty()) return;
    const int bi = S.ctx.dir > 0 ? S.out.ps : S.out.cr; std::string v;
    if (S.liveOn && S.live.ok && S.live.side && S.live.x > 0 && S.live.n > 0 && S.out.ok && bi >= 0 && (size_t)bi < S.out.rows.size()) {
        const double x = S.live.x; v = rfl::encIndex(nowMs, S.tExt, S.ctx.dir, S.mkt == "ES" ? "SPX" : "NDX", S.out.rows[(size_t)bi].px, x, x >= rfl::WRITE_X - 1e-9 ? 1 : x <= 1 / rfl::WRITE_X + 1e-9 ? -1 : 0, S.live.isNew); }
    bb::bbSet(bb::key("LRA_OPL_", S.sym, S.spb, S.chart), v);
}

// (2.6.0) what the chart said, for the study: one line each time a line of the read changes (not its number), at most every 20 s and 400 a day
void OptionsProfile::liveLog(OPState& S, long long nowMs, long long nk)
{
    const oll::Read& r = S.live; char sg[112]; std::snprintf(sg, sizeof sg, "%lld|%d|%d|%d|%d|%d|%d|%.10g", S.tExt, r.t1, r.t2, r.t3, r.isNew ? 1 : 0, r.side ? 1 : 0, r.aSide, r.k);
    const long long day = (nk + 25200) / 86400; if (day != S.liveLogDay) { S.liveLogDay = day; S.liveLogN = 0; S.liveLogSig.clear(); }
    const std::string sig = sg; if (sig == S.liveLogSig || S.liveLogN >= 400 || (nowMs - S.liveLogMs < 20000 && nowMs >= S.liveLogMs)) return;
    S.liveLogSig = sig; S.liveLogMs = nowMs; ++S.liveLogN;
    const std::time_t tt = (std::time_t)(day * 86400); struct tm g; std::memset(&g, 0, sizeof g);
#if defined(_WIN32)
    gmtime_s(&g, &tt);
#else
    gmtime_r(&tt, &g);
#endif
    char fn[96]; std::snprintf(fn, sizeof fn, "LRA-OptReadMQ-%s-%ld-%04d%02d%02d.csv", S.mkt.c_str(), S.spb, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday);
    std::ofstream f((opfFlexDir() + fn).c_str(), std::ios::app | std::ios::binary); if (!f) return;
    const double bpx = S.out.ok && (r.dir > 0 ? S.out.ps : S.out.cr) >= 0 ? S.out.rows[(size_t)(r.dir > 0 ? S.out.ps : S.out.cr)].px : 0;
    std::string chartName = S.chart.substr(0, 24); for (char& c : chartName) if (c == ',' || c == '\n' || c == '\r') c = ' ';
    char b[460]; std::snprintf(b, sizeof b, "%s,%lld,%d,%.10g,%.10g,%lld,%.10g,%.10g,%.4f,%.2f,%.1f,%.1f,%.0f,%.1f,%.1f,%.0f,%.10g,%.10g,%s,%s,%s,%.4f,%s\n", olp::clock12(nk).c_str(), nk, r.dir, S.ctx.org, S.ctx.ext, S.tExt, S.px, r.k, r.share, r.voi, r.sold, r.bought, r.n,
        r.aSold, r.aBought, r.an, S.adr, bpx, r.l1.c_str(), r.l2.c_str(), r.l3.c_str(), std::isfinite(S.P.gam) ? S.P.gam : 0.0, chartName.c_str());   // (2.8.1) the chart, so two charts of a market are not counted twice
    f << b;
}

// (2.1.0) a file into a string, at most maxB bytes ("" when missing)
static std::string opfRead(const std::string& p, size_t maxB)
{
    std::ifstream f(p.c_str(), std::ios::binary); if (!f) return std::string();
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg); if (sz <= 0 || (size_t)sz > maxB) return std::string();
    std::string t((size_t)sz, '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount()); return t;
}
// (2.1.0) the PC's Central time key and year
static long long opfNowKey(int& year)
{
    const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
    localtime_s(&lt, &tn);
#else
    localtime_r(&tn, &lt);
#endif
    year = lt.tm_year + 1900;
    return ovl::ctKey(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, (long long)lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
}

#if !defined(_WIN32)
#include <dirent.h>
#include <sys/stat.h>
#endif
// (2.1.0 review C1) every LRA-OptStream-<product>-*.csv with the seconds since it was written (its file time, no opening)
static void opfListStreams(const std::string& dir, const std::string& prod, std::vector<std::string>& names, std::vector<long long>& ages)
{
    const std::string pre = "LRA-OptStream-" + prod + "-";
#if defined(_WIN32)
    WIN32_FIND_DATAA fd; std::memset(&fd, 0, sizeof fd);
    FILETIME nf; GetSystemTimeAsFileTime(&nf); const unsigned long long nowFt = ((unsigned long long)nf.dwHighDateTime << 32) | nf.dwLowDateTime;
    struct FindGuard { HANDLE h; ~FindGuard() { if (h != INVALID_HANDLE_VALUE) FindClose(h); } } g{ FindFirstFileA((dir + pre + "*.csv").c_str(), &fd) };   // (review) closed on every path
    if (g.h == INVALID_HANDLE_VALUE) return;
    do { if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue; if (names.size() >= 200) break;
        const unsigned long long ft = ((unsigned long long)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
        names.push_back(fd.cFileName); ages.push_back(nowFt >= ft ? (long long)((nowFt - ft) / 10000000ULL) : 0);
    } while (FindNextFileA(g.h, &fd));
#else
    DIR* d = opendir(dir.c_str()); if (!d) return;
    const std::time_t tn = std::time(nullptr);
    for (struct dirent* e = readdir(d); e && names.size() < 200; e = readdir(d)) {
        const std::string n = e->d_name; if (n.size() <= pre.size() + 4 || n.compare(0, pre.size(), pre) != 0 || n.compare(n.size() - 4, 4, ".csv") != 0) continue;
        struct stat st; if (stat((dir + n).c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
        names.push_back(n); ages.push_back(tn >= st.st_mtime ? (long long)(tn - st.st_mtime) : 0); }
    closedir(d);
#endif
}
// (2.1.0 review) the bytes of a file from offset `from`, at most maxB; size = the file's size now (-1 = missing)
static std::string opfReadFrom(const std::string& p, long long from, size_t maxB, long long& size)
{
    size = -1; std::ifstream f(p.c_str(), std::ios::binary); if (!f) return std::string();
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); if (sz < 0) return std::string(); size = (long long)sz;
    if (from >= size) return std::string();
    const size_t n = (size_t)std::min<long long>(size - from, (long long)maxB);
    f.seekg((std::streamoff)from, std::ios::beg); std::string t(n, '\0'); f.read(&t[0], (std::streamsize)n); t.resize((size_t)f.gcount()); return t;
}

// (2.1.0) the stream, at most once a second (review: the key strike and the read too): the market's fresh LRA-OptStream files (review C1:
// every file listed by its write time, only the fresh ones opened), the one already followed while it is fine (review: no flipping), the
// reader's flow file for it read as it grows (the sold / bought counts and the midpoints - review: counted once, by the reader); then the read
void OptionsProfile::stream(OPState& S, long long nowMs)
{
    if (!(nowMs - S.streamMs >= 900 || nowMs < S.streamMs)) return;
    S.streamMs = nowMs;
    S.nowKey = opfNowKey(S.nowYear);
    if (nowMs - S.calMs >= 60000 || nowMs < S.calMs) {   // (2.3.0) the market's scheduled releases (the Event Calendar's file), once a minute
        S.calMs = nowMs; S.events = ofl::calendarEvents(opfRead(opfFlexDir() + "LRA-Calendar-ALL.csv", 64 * 1024), S.mkt); }
    const std::string dir = opfFlexDir(), prod = ofl::streamProd(S.mkt);
    std::vector<std::string> names; std::vector<long long> ages;
    opfListStreams(dir, prod, names, ages);
    std::vector<ofl::Cand> c;
    for (size_t k : ofl::chooseFiles(ages)) { ofl::Cand x; x.name = names[k]; x.s = ofl::parse(opfRead(dir + x.name, ofl::MAX_TEXT)); c.push_back(x); }
    S.streamFiles = (int)names.size(); S.streamOpened = (int)c.size();
    const std::string chartSym = S.sym;
    const int i = ofl::pick(c, [&](const std::string& und) { return dl::sameContract(chartSym, und); }, S.nowKey, S.nowYear, S.streamName);
    if (i < 0) { S.snap = ofl::Snap(); S.snap.why = names.empty() ? "no stream file" : "no readable stream file"; S.streamName.clear(); }
    else { S.snap = c[(size_t)i].s; S.streamName = c[(size_t)i].name; }
    // the flow file of this stream and session: read from where we stopped (a new name / a shorter file = from the start)
    const std::string fn = S.snap.ok ? ofl::flowName(S.streamName, S.nowKey) : std::string();
    if (!fn.empty()) {
        if (fn != S.flow.name) { S.flow.reset(fn); S.flowPath = dir + fn; }
        long long size = -1; const std::string t = opfReadFrom(S.flowPath, S.flow.used, ofl::FLOW_CHUNK, size);
        if (size < 0) S.flow.why = "no flow file yet (LRA OptStream 1.3.0+ writes it with the first trade / minute)";
        else if (size < S.flow.used) { S.flow.reset(fn); ++S.flowReadFail; }   // the file was replaced: read it again next second
        else if (!t.empty()) { S.flow.used += (long long)ofl::feed(S.flow, t);
            const std::string want = "," + S.streamName.substr(14, S.streamName.size() - 18);   // "#LRA-OptFlow,1,<session>,GC-G3MZ6"
            if (!S.flow.head.empty() && !(S.flow.head.size() >= want.size() && S.flow.head.compare(S.flow.head.size() - want.size(), want.size(), want) == 0)) {
                S.flow.reset(fn); S.flow.why = "flow file header is for another board"; ++S.flowReadFail; } }
    }
    // the key strike: the PS (up) / CR (down) row's chart price -> the stream's nearest strike, the chart / board futures difference taken
    // off (review: a continuous chart in a roll); else the stream's own biggest put / call volume
    S.keyK = std::nan(""); S.keySrc = "none"; S.futOff = 0;
    {   const double fm = S.snap.fmid();
        if (S.snap.ok && ofl::fin(fm) && S.px > 0 && std::fabs(S.px - fm) <= 0.03 * S.px) S.futOff = S.px - fm;
        if (S.D.em > 0 && std::fabs(S.futOff) < 0.25 * S.D.em) S.futOff = 0; }   // (2.3.0 review) the same contract: the badge's own strike, never a neighbour by timing noise
    if (S.out.ok) { const int ki = S.out.dir > 0 ? S.out.ps : S.out.cr;
        if (ki >= 0 && (size_t)ki < S.out.rows.size()) { S.keyK = ofl::nearestStrike(S.snap, S.out.rows[(size_t)ki].px - S.futOff); if (ofl::fin(S.keyK)) S.keySrc = "MenthorQ"; } }
    if (!ofl::fin(S.keyK) && S.ctx.dir != 0 && S.atr > 0) {
        const double pad = std::max(olp::PAD_ATR * S.atr, ofl::strikeStep(S.snap)); S.keyK = ofl::keyFallback(S.snap, S.ctx.dir, std::min(S.ctx.org, S.ctx.ext) - pad - S.futOff, std::max(S.ctx.org, S.ctx.ext) + pad - S.futOff);
        if (ofl::fin(S.keyK)) S.keySrc = "stream"; }
    // (2.3.0, Rassul 12:49 / 12:55) the CR test (up wave) / PS test (down wave) strike: the most call / put interest within 1 ATR of the extreme
    S.testK = std::nan("");
    if (S.out.ok && std::isfinite(S.out.testPx)) S.testK = ofl::nearestStrike(S.snap, S.out.testPx - S.futOff);   // (REVIEW-233 M3) any dealer strike in the window
    S.read = ofl::makeRead(S.flow, S.snap, S.keyK, S.ctx.dir, S.tExt, S.nowKey, S.sym, S.nowYear, S.snap.ok && dl::sameContract(S.sym, S.snap.und),
                           S.D.em > 0 ? (double)S.D.em : 0.0, S.futVol, &S.events, S.testK, olp::TEST_REACH_ATR * S.atr, S.out.testBadge);   // (2.3.0) the bands reach one expected move; the net's share
    // (2.4.0, REVIEW-240 S7) the options from IRT: the chart says what to do in IRT words ("Import GC strikes"), not the Excel board's
    S.read.status = ofd::chartStatus(S.read.status, S.snap.ok && S.snap.tag.compare(0, 4, "IRT_") == 0, S.feedOwner, S.feedHasList, !S.feedSeries.empty(), S.feedWhy,
                                     ofd::prodOf(S.mkt));
}

// (2.4.0) THE FEED: the options imported into IRT -> lsFlexLevels\LRA-OptStream-<product>-<series>.csv (OptFeedLogic.h)
// the local (Central) wall clock as "YYYY-MM-DD HH:MM:SS" (the stream file's W / U times)
static std::string opfStamp()
{
    const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
    localtime_s(&lt, &tn);
#else
    localtime_r(&tn, &lt);
#endif
    char b[64]; std::snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec); return b;
}
// the whole file at once: .tmp, then over the old one (a reader never sees half a file)
static bool opfWriteAtomic(const std::string& path, const std::string& text)
{
    const std::string tmp = path + ".tmp";
    { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return false; f.write(text.data(), (std::streamsize)text.size()); f.flush(); if (!f.good()) { f.close(); std::remove(tmp.c_str()); return false; } }
#if defined(_WIN32)
    for (int i = 0; i < 3; ++i) {   // (REVIEW-240 S10) the reader may have the file open for a moment: try again at once
        if (::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
        ::SwitchToThread(); }
    std::remove(tmp.c_str()); return false;
#else
    if (std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); return false; }
    return true;
#endif
}
// (REVIEW-240 S5, BUILD-LESSONS #57) every native read of the feed behind a structured-exception guard, with no C++ object in its frame:
// -1 = IRT faulted (the feed then stays off for a while, never re-entered in a loop)
static int opfProps(cppExtension* x, const char* t, const int* ids, int n, float* out) {
#if defined(_MSC_VER)
    __try {
#endif
        for (int i = 0; i < n; ++i) out[i] = x->getProperty((SYMBOL_PROPERTY_ID)ids[i], t);
        return n;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
#if defined(_MSC_VER)
__declspec(noinline)
#endif
static cppExtension::QUOTEPAGE* opfPageMake(void* buf) { return new (buf) cppExtension::QUOTEPAGE(); }   // apart: a new-expression needs unwinding (C2712)
static int opfPageOpen(void* buf, cppExtension::QUOTEPAGE** q) {   // .All Symbols, built in the caller's buffer (no destructor in this frame)
#if defined(_MSC_VER)
    __try {
#endif
        *q = opfPageMake(buf); return (*q)->count < 0 ? 0 : 1;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { *q = nullptr; return -1; }
#endif
}
static int opfPageAt(cppExtension::QUOTEPAGE* q, long i, char* out, int cap) {   // the i-th symbol copied out ("" = none)
#if defined(_MSC_VER)
    __try {
#endif
        out[0] = 0; const char* p = (*q)[(int)i]; if (!p) return 0;
        int n = 0; while (n < cap - 1 && p[n]) { out[n] = p[n]; ++n; } out[n] = 0; return n;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { out[0] = 0; return -1; }
#endif
}
static int opfPageClose(cppExtension::QUOTEPAGE* q) {
#if defined(_MSC_VER)
    __try {
#endif
        if (q) { q->~QUOTEPAGE(); }
        return 1;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
static bool opfFileExists(const std::string& path) { std::FILE* f = std::fopen(path.c_str(), "rb"); if (!f) return false; std::fclose(f); return true; }

// the first Options Profile chart of a market (a real chart: a bar size of an hour or less) writes the market's feed; its 1 s timer keeps it
// going when the market has no ticks (IRT calls calc only for ticks)
void OptionsProfile::feedClaim(OPState& S)
{
    if (S.mkt.empty() || S.sym.empty() || S.spb <= 0 || S.spb > 3600) return;
    {   const long long now = opfNowMs();   // (ON HOLD, Rassul 22:18) off unless the switch file is there; turned off = the timer and ownership go
        if (now - S.feedOnMs >= 20000 || now < S.feedOnMs) { S.feedOnMs = now; S.feedOn = opfFileExists(opfFlexDir() + "LRA-OptFeed-ON.txt"); }
        if (!S.feedOn) { if (S.feedOwner || S.feedTimerOn) feedStop(S); S.feedWhy = "off (on hold - LRA-OptFeed-ON.txt turns it on)"; return; } }
    std::map<std::string, OPState*>& O = feedOwners();
    const auto it = O.find(S.mkt);
    if (it == O.end() || it->second == nullptr) { O[S.mkt] = &S; S.feedOwner = true; }
    else S.feedOwner = it->second == &S;
    if (S.feedOwner && !S.feedTimerOn && !S.feedTimerTried) {   // (REVIEW-240 N1) asked once: a refused timer is not asked again on every calc
        S.feedTimerTried = true;
        int id = 9300 + (int)(((uintptr_t)&S >> 4) % 500); while (feedTimers().count(id)) ++id;
        if (createTimer(id, 500) == RTX_OK) { S.feedTimerId = id; S.feedTimerOn = true; feedTimers()[id] = &S; } }   // (REVIEW-240 S2) 500 ms
}
void OptionsProfile::feedStop(OPState& S)
{
    if (S.feedTimerOn) { destroyTimer(S.feedTimerId); S.feedTimerOn = false; }
    if (S.feedTimerId) { feedTimers().erase(S.feedTimerId); }
    S.feedTimerId = 0; S.feedTimerTried = false;
    std::map<std::string, OPState*>& O = feedOwners();
    for (auto it = O.begin(); it != O.end();) { if (it->second == &S) it = O.erase(it); else ++it; }
    S.feedOwner = false;
}
int OptionsProfile::timer(RTX_EVENT* e)
{
    if (!e) return RTX_FAIL;
    const auto it = feedTimers().find(e->v.timer.id); if (it == feedTimers().end() || !it->second) return RTX_FAIL;   // not ours
    OPState* S = it->second; ++S->feedTimerFires;
    const long long now = opfNowMs();
    if (S->feedOwner && (now - S->feedMs >= S->feedGapMs || now < S->feedMs)) { try { feedTick(*S); } catch (...) { S->feedWhy = "fault in the timer (kept off this tick)"; } }   // calc did not write this second
    return RTX_OK;
}
// once a second: the market's option symbols in IRT (.All Symbols, once a minute; every 20 s while none), the series expiring next, every
// strike's values from IRT, the stream file
void OptionsProfile::feedTick(OPState& S)
{
    const long long t0 = opfNowMs();
    if (!(t0 - S.feedMs >= S.feedGapMs || t0 < S.feedMs)) return;
    if (S.feedOffUntil > t0) return;                                       // (REVIEW-240 S5) a fault: quiet for a while
    if (S.feedBusy && t0 - S.feedBusyMs < 30000) return;                   // (BUILD-LESSONS #57) never re-entered; a pass stuck 30 s+ is let go
    S.feedBusy = true; S.feedBusyMs = t0;
    struct Unbusy { OPState* s; ~Unbusy() { s->feedBusy = false; } } unbusy = { &S };
    S.feedMs = t0;
    auto fault = [&](const char* what) { ++S.feedFaults; S.feedOffUntil = t0 + (S.feedFaults >= 3 ? 3600000LL : 60000LL);
        S.feedWhy = std::string("IRT faulted reading ") + what + (S.feedFaults >= 3 ? " (off for an hour)" : " (off for a minute)"); };
    const std::string prod = ofd::prodOf(S.mkt);
    int year = 0; const long long nk = opfNowKey(year);
    if (S.feedExpiry > 0 && nk >= S.feedExpiry) { S.feedListMs = -100000; S.feedSeries.clear(); S.feedRows.clear(); }   // the series expired: look again now
    if (t0 - S.feedListFileMs >= 20000 || t0 < S.feedListFileMs) {         // (REVIEW-240 S4) the reader's import list for this market
        S.feedListFileMs = t0; S.feedHasList = opfFileExists(opfFlexDir() + "LRA-OptSymbols-" + prod + "-next.txt"); }
    const long long every = !S.feedSeries.empty() ? 60000 : (S.feedHasList ? 20000 : 300000);   // none yet: 20 s with an import list, else 5 min
    double listMs = 0;
    if (t0 - S.feedListMs >= every || t0 < S.feedListMs) {
        S.feedListMs = t0; ++S.feedReads;
        ofd::Scan sc; long pageN = 0;
        {   alignas(cppExtension::QUOTEPAGE) static char pageBuf[sizeof(cppExtension::QUOTEPAGE)];   // one at a time (IRT's GUI thread)
            cppExtension::QUOTEPAGE* q = nullptr;
            const int op = opfPageOpen(pageBuf, &q);
            if (op < 0 || !q) { fault(".All Symbols"); return; }
            pageN = q->count < 0 ? 0 : q->count; sc.page = pageN;
            const long n = (long)std::min<long long>(pageN, (long long)ofd::MAX_SYMBOLS);
            char sy[64]; bool bad = false;
            for (long i = 0; i < n; ++i) { const int r = opfPageAt(q, i, sy, (int)sizeof sy); if (r < 0) { bad = true; break; } if (r > 0) ofd::scanAdd(sy, prod, nk, year, S.feedDead, t0, sc); }
            if (pageN > (long)ofd::MAX_SYMBOLS) sc.capped = true;
            if (opfPageClose(q) < 0 || bad) { fault(".All Symbols"); return; } }
        S.feedPageTrue = pageN; S.feedPageSize = (int)std::min<long long>(pageN, (long long)ofd::MAX_SYMBOLS); S.feedCapped = sc.capped;
        S.feedExpiredSeen = sc.expired; S.feedDeadSeen = sc.dead;
        S.feedSyms.swap(sc.live);
        ofd::Pick pk = ofd::pickSeries(S.feedSyms, prod, nk, year);
        if (pk.series.empty()) pk.why = ofd::whyNone(sc);
        if (pk.series != S.feedSeries) { S.feedSeries = pk.series; std::fill(S.fPrev, S.fPrev + 4, -1.0); S.feedEmptyMs = 0; S.feedSlowMs = -100000; }
        S.feedExpiry = pk.expiry; S.feedWhy = pk.series.empty() ? pk.why : "ok"; S.feedSeriesSeen = pk.seriesSeen; S.feedSymbolsSeen = pk.symbolsSeen;
        S.feedRows = pk.series.empty() ? std::vector<ofd::Row>() : ofd::rowsOf(S.feedSyms, prod, pk.series);
        std::vector<std::string>().swap(S.feedSyms);                       // (REVIEW-240 N11) the list is not kept
        S.feedFile = pk.series.empty() ? std::string() : ofd::fileName(prod, pk.series);
        listMs = (double)(opfNowMs() - t0); S.feedListTookMs = listMs;
    }
    if (S.feedSeries.empty() || S.feedRows.empty()) return;
    long calls = 0; float v[7];
    ofd::Fut F; F.und = S.sym; F.exch = ofd::exchOf(prod); F.prod = prod;
    {   static const int fid[5] = { SYM_BID, SYM_ASK, SYM_LAST, SYM_VOL, SYM_PREVCLOSE };
        if (opfProps(this, S.sym.c_str(), fid, 5, v) < 0) { fault("the futures"); return; }
        calls += 5;
        auto f = [](float x) { const double d = (double)x; return std::isfinite(d) ? d : std::nan(""); };
        F.bid = f(v[0]); F.ask = f(v[1]); F.last = f(v[2]); F.vol = f(v[3]); F.settle = f(v[4]);
        const double now4[4] = { F.bid, F.ask, F.last, F.vol }; bool chg = S.feedUTime.empty();
        for (int i = 0; i < 4; ++i) if (!(now4[i] == S.fPrev[i])) { chg = true; S.fPrev[i] = now4[i]; }
        if (chg) S.feedUTime = opfStamp(); }
    F.uTime = S.feedUTime;
    if (!ofd::futReady(F)) { ++S.feedNoQuote; S.feedWhy = "waiting for the futures quote (" + S.sym + ")"; S.feedCalls = calls; return; }   // (REVIEW-240 S1)
    int lo = 0, hi = -1; ofd::windowOf(S.feedRows, ofd::futMid(F), lo, hi);   // (REVIEW-240 S3) only the strikes written
    const bool slow = t0 - S.feedSlowMs >= 60000 || t0 < S.feedSlowMs;        // sizes / settle: once a minute
    if (slow) S.feedSlowMs = t0;
    {   static const int fast[4] = { SYM_BID, SYM_ASK, SYM_LAST, SYM_VOL };
        static const int all[7] = { SYM_BID, SYM_ASK, SYM_LAST, SYM_VOL, SYM_BIDSIZE, SYM_ASKSIZE, SYM_PREVCLOSE };
        auto f = [](float x) { const double d = (double)x; return std::isfinite(d) ? d : std::nan(""); };
        for (int i = lo; i <= hi; ++i) { ofd::Row& r = S.feedRows[(size_t)i];
            for (ofd::Leg* L : { &r.c, &r.p }) { if (!L->on) continue;
                const bool full = slow || !std::isfinite(L->settle);   // the first read of a leg: all seven
                if (opfProps(this, L->sym.c_str(), full ? all : fast, full ? 7 : 4, v) < 0) { fault(L->sym.c_str()); return; }
                calls += full ? 7 : 4;
                L->bid = f(v[0]); L->ask = f(v[1]); L->last = f(v[2]); L->vol = f(v[3]);
                if (full) { L->bidq = f(v[4]); L->askq = f(v[5]); L->settle = f(v[6]); }
                L->seen = L->hasData() ? std::min(L->seen + 1, 1000000) : 0; } } }
    S.feedCalls = calls;
    if (ofd::windowEmpty(S.feedRows, lo, hi)) {                               // (REVIEW-240 S6) a series with no data: skipped after a minute
        if (S.feedEmptyMs == 0) S.feedEmptyMs = t0;
        else if (t0 - S.feedEmptyMs >= ofd::DEAD_MS && S.feedSeriesSeen > 1) {   // only when another imported series can take over
            S.feedDead[S.feedSeries] = t0 + ofd::DEAD_FOR_MS; S.feedWhy = "series " + S.feedSeries + " has no data - trying the next";
            S.feedSeries.clear(); S.feedRows.clear(); S.feedListMs = -100000; S.feedEmptyMs = 0; return; }
    } else S.feedEmptyMs = 0;
    for (auto it = S.feedDead.begin(); it != S.feedDead.end();) { if (it->second <= t0) it = S.feedDead.erase(it); else ++it; }
    int rows = 0; const std::string text = ofd::streamText(opfStamp(), "IRT|" + S.feedSeries, F, S.feedRows, &rows);
    S.feedRowsOut = rows;
    if (!text.empty()) { if (opfWriteAtomic(opfFlexDir() + S.feedFile, text)) { ++S.feedWrites; S.feedWhy = "ok"; }   // (REVIEW-240 S10) the reason clears
                         else { ++S.feedFails; S.feedWhy = "the stream file could not be written"; } }
    S.feedTookMs = (double)(opfNowMs() - t0); S.feedMaxMs = std::max(S.feedMaxMs, S.feedTookMs);
    S.feedGapMs = std::max(900LL, std::min(1500LL, (long long)((S.feedTookMs - listMs) * 10)));   // (REVIEW-240 S2 / N5) the writes' own time, 1.5 s at most
}

void OptionsProfile::status(OPState& S, long long nowMs)
{
    if (nowMs - S.statusMs < 30000 && nowMs >= S.statusMs) return;
    S.statusMs = nowMs;
    std::string sy = S.sym; for (char& ch : sy) if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) ch = '_';
    const std::string p = opfFlexDir() + "OptionsProfile.status-" + S.mkt + "-" + std::to_string(S.spb) + "-" + sy + ".txt", tmp = p + ".tmp";
    std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return;
    const int dec = S.mkt == "GC" ? 1 : S.mkt == "HG" || S.mkt == "NG" ? 3 : S.mkt == "EU" ? 4 : 2;
    f << "VERSION,lsOptionsProfile " << OPF_VERSION << ",OptLeftLogic " << olp::VERSION << ",OptVolLogic " << ovl::VERSION << ",OptFlowLogic " << ofl::VERSION << "\n"
      << "FILE," << S.path << ",strikes " << S.H.k.size() << ",grids " << S.H.v.size() << (S.ovBad ? ",MALFORMED volume rows" : "") << ",OI snapshot " << (S.N.ok ? "yes" : "no")
      << (S.snapBad ? ",bad OI rows " + std::to_string(S.snapBad) : std::string()) << ",symbol " << S.D.chartSym << ",chain " << (S.src.empty() ? std::string("own") : S.src) << "\n"
      << "OFFSET," << S.off << (S.offOk ? std::string() : " (refused: " + S.offWhy + ")") << "\n"
      << "WAVE," << S.ctx.src << ",extreme bar " << S.iExt << ",since " << (S.tExt > 0 ? olp::clock12(S.tExt) : std::string("-")) << ",ATR " << S.atr << ",price " << S.px << "\n"
      << "OUT," << olp::statusText(S.out, dec) << "\n"
      << "SIGNAL_COLUMN," << (S.sig.on ? S.wDraw : std::string(OPF_SIGCOL ? "no Price Wave on the chart" : "off (removed)")) << "," << [&]() { std::string v; for (const owl::Sig& g : S.sigs) v += (v.empty() ? "" : " / ") + owl::sigText(g) + " " + g.nm; return v.empty() ? std::string("-") : v; }() << "\n"   // (3.21.0)
      << "WRITE," << owl::VERSION << "," << (S.wOn ? "on" : "off") << "," << S.wWhy << "," << (S.wOn && S.wr.s.size() == S.out.rows.size() ? owl::statusText(S.wr, S.out, S.px, S.adr, S.wl, S.wDraw == "ok" ? &S.wRow : nullptr) : std::string("-")) << ",trades " << (S.W ? S.W->state + " " + S.W->und + " " + (S.W->seen > 0 ? rfl::clock12(S.W->seen) : std::string("-")) + ", minutes " + std::to_string(S.W->m.size()) : std::string("not used")) << ",column " << S.wDraw << " " << S.wL << "," << S.wT << "\n"
      << [&]() { S.gNear = ogx::nearOf(S.G, S.off, S.px, S.D.em > 0 ? (double)S.D.em : 0.0); return ""; }()   // (3.23.1) of the reading this line shows
      << "GEX," << ogx::VERSION << "," << (S.gOn ? "on" : "off") << "," << S.gWhy << "," << ogx::statusText(S.G, false, &S.gNear) << ",column " << S.gDraw << ",pane " << S.gW << " px\n"
      << "LIVE," << oll::VERSION << "," << (S.liveOn ? "on" : "off") << "," << S.liveWhy << "," << (S.live.ok ? S.live.l1 + " | " + S.live.l2 + (S.live.l3.empty() ? std::string() : " | " + S.live.l3) : std::string("-")) << ",strike " << (ofl::fin(S.live.k) ? oll::kText(S.live.k) : std::string("-")) << ",new "
          << (long long)std::llround(100 * S.live.share) << "% / " << ofl::fmt1(S.live.voi) << "x OI,sold " << ofl::fmt1(S.live.sold) << " bought " << ofl::fmt1(S.live.bought) << " contracts " << (long long)S.live.n
          << ",other side sold " << ofl::fmt1(S.live.aSold) << " bought " << ofl::fmt1(S.live.aBought) << " contracts " << (long long)S.live.an << ",Prism " << (S.P.ok() ? S.P.src + " " + std::to_string(S.P.g.size()) + " grids, " + olp::clock12(S.P.g.front().t) + " - " + olp::clock12(S.P.g.back().t) : S.P.bad ? std::string("bad rows") : std::string("none")) << ",dealer gamma " << (std::isfinite(S.P.gam) ? std::to_string((long long)std::llround(100 * S.P.gam)) + "% at " + olp::clock12(S.P.gamT) : std::string("none")) << ",normal range " << S.adr << ",logged " << S.liveLogN << "\n"
      << "READ_TOP," << (S.top.verdict.empty() ? std::string("-") : S.top.verdict) << "," << S.top.ps << "," << S.top.cr << "," << S.top.grow << "\n"
      << "MQ_AGE_MIN," << S.ageMin << "\n"
      << "FEED," << (!S.feedOn ? std::string("off") : S.feedOwner ? std::string("writing ") + (S.feedFile.empty() ? std::string("nothing") : S.feedFile)
                    : feedOwners().count(S.mkt) ? std::string("not this chart (another ") + S.mkt + " chart writes it)"
                                                : std::string("no writer (a ") + S.mkt + " chart of an hour or less writes it)")   // (REVIEW-240 N2)
      << "," << S.feedWhy << ",series " << (S.feedSeries.empty() ? std::string("-") : S.feedSeries) << ",expires " << (S.feedExpiry > 0 ? ofl::hm12(S.feedExpiry % 86400) : std::string("-"))
      << ",options of this market in IRT " << S.feedSymbolsSeen << " (series " << S.feedSeriesSeen << ", expired " << S.feedExpiredSeen << ", no data " << S.feedDeadSeen
      << ", .All Symbols " << S.feedPageTrue << (S.feedCapped ? " CUT" : "") << "),import list " << (S.feedHasList ? "yes" : "no")   // (REVIEW-240 B1 / S4)
      << ",faults " << S.feedFaults << ",no futures quote " << S.feedNoQuote
      << ",strikes " << S.feedRows.size() << " (written " << S.feedRowsOut << "),writes " << S.feedWrites << ",fails " << S.feedFails << ",IRT calls " << S.feedCalls
      << ",took " << (long long)S.feedTookMs << " ms (max " << (long long)S.feedMaxMs << ", every " << S.feedGapMs << " ms),list took " << (long long)S.feedListTookMs << " ms (" << S.feedReads << " looks),timer " << (S.feedTimerOn ? "on" : "off") << " (" << S.feedTimerFires << " fires)\n"
      << "STREAM," << OPF_VERSION << " OptFlowLogic " << ofl::VERSION << ",files " << S.streamFiles << " (opened " << S.streamOpened << ")," << (S.streamName.empty() ? std::string("none") : S.streamName)
      << (S.snap.ok ? ",series " + S.snap.series + ",board " + S.snap.und + ",strikes " + std::to_string(S.snap.rows.size()) + ",written " + std::to_string(S.nowKey - S.snap.wKey) + " s ago,futures updated "
          + std::to_string(S.snap.uKey > 0 ? S.nowKey - S.snap.uKey : -1) + " s ago,mode " + S.snap.mode : ",why " + S.snap.why)
      << ",expiry " << (S.read.expiry > 0 ? olp::clock12(S.read.expiry) + " in " + std::to_string((S.read.expiry - S.nowKey) / 60) + " min" : "unknown (" + S.read.expiryWhy + ")") << "\n"
      << "FLOW," << S.flowPath << "," << S.flow.why << ",read " << S.flow.used << " bytes,T " << S.flow.tLines << " (sold " << S.flow.sold << ", bought " << S.flow.bought << ", unknown " << S.flow.unk
      << "),F " << S.flow.fLines << ",M " << S.flow.mLines << ",V " << S.flow.vLines << ",bad " << S.flow.bad << ",minutes " << S.flow.m.size() << ",strikes with midpoints " << S.flow.mid.size()
      << (S.flowReadFail ? ",re-read " + std::to_string(S.flowReadFail) : std::string()) << ",futures offset " << S.futOff << "\n"
      << "READ," << S.read.status << " | " << S.read.verdict.text << " | " << S.read.iv.text << " | " << S.read.key.text << " | " << S.read.near.text << " | " << S.read.net.text << ",key strike " << (ofl::fin(S.keyK) ? olp::strikeText(S.keyK) : std::string("-")) << " (" << S.keySrc << ")"
      << ",IV level " << (ofl::fin(S.read.lvlS) ? ofl::fmt1(100 * S.read.lvlS) : std::string("-")) << ">" << (ofl::fin(S.read.lvlN) ? ofl::fmt1(100 * S.read.lvlN) : std::string("-"))
      << ",skew " << (ofl::fin(S.read.skS) ? ofl::fmt1(100 * S.read.skS) : std::string("-")) << ">" << (ofl::fin(S.read.skN) ? ofl::fmt1(100 * S.read.skN) : std::string("-"))
      << ",IV minutes " << (S.read.fearS ? ofl::hm12(S.read.fearS * 60) : std::string("-")) << ">" << (S.read.fearN ? ofl::hm12(S.read.fearN * 60) : std::string("-"))
      << ",writing " << (S.writing.empty() ? std::string("-") : S.writing) << ",key futures " << (ofl::fin(S.read.keyFut) ? ofl::fmt1(S.read.keyFut) : std::string("-"))
      << ",near futures " << (ofl::fin(S.read.nearFut) ? ofl::fmt1(S.read.nearFut) : std::string("-")) << ",key pace " << (ofl::fin(S.read.keyPace) ? ofl::fmt1(S.read.keyPace) : std::string("-"))
      << ",near pace " << (ofl::fin(S.read.nearPace) ? ofl::fmt1(S.read.nearPace) : std::string("-"))
      << ",test " << (S.read.test.text.empty() ? std::string("-") : S.read.test.text) << " strike " << (ofl::fin(S.testK) ? olp::strikeText(S.testK) : std::string("-"))
      << " from " << (S.read.testFrom ? ofl::hm12(S.read.testFrom * 60) : std::string("-")) << " in-reach min " << S.read.testMin
      << " pace " << (ofl::fin(S.read.testPace) ? ofl::fmt1(S.read.testPace) : std::string("-"))
      << ",IV strikes " << S.read.fearK << ",flat bands " << (ofl::fin(S.read.bandL) ? ofl::fmt1(100 * S.read.bandL) : std::string("-")) << " / " << (ofl::fin(S.read.bandS) ? ofl::fmt1(100 * S.read.bandS) : std::string("-"))
      << ",release in the window " << (S.read.relAt > 0 ? ofl::hm12(S.read.relAt) : std::string("none")) << ",expected move " << S.D.em << ",futures since the extreme " << (long long)S.futVol << ",releases " << S.events.size()
      << ",calendar box bottom " << S.ecBottom << "\n"
      << "SIZES,big from " << olp::BIG_X << "x,average puts " << (long long)S.out.typP << " calls " << (long long)S.out.typC << "," << [&]() { std::string v; for (size_t i = 0; i < S.out.rows.size(); ++i) { const bool ps = olp::putSide(S.out, (int)i); const double r = olp::sizeOf(S.out, (int)i, ps); const int d = i < S.dots.size() ? S.dots[i] : 0; if (std::floor(r * 10 + .5 + 1e-9) / 10 < olp::BIG_X - 1e-9 && !d) continue; v += (v.empty() ? "" : " / ") + olp::strikeText(S.out.rows[i].k) + (ps ? " puts " : " calls ") + olp::sizeText(r) + (d > 0 ? " puts sold" : d < 0 ? " calls sold" : ""); } return v.empty() ? std::string("-") : v; }() << "\n"   // (3.22.0)
      << "DRAWN," << S.drawWhy << ",rows " << S.shown << ",hidden " << S.hidden << ",zone " << S.zoneDrawn << (S.zoneEnd >= 0 ? ",zone ended at bar " + std::to_string(S.zoneEnd) : std::string()) << ",draws " << S.draws << ",slots made " << hostSlotMade() << "\n";
    f.close(); std::remove(p.c_str()); std::rename(tmp.c_str(), p.c_str());
}

// (3.17.1) the numbers behind the bars, the badges and the zone, from the wave / price / grid now in S (only when one of them changed)
void OptionsProfile::rebuild(OPState& S)
{
    char sig[256]; std::snprintf(sig, sizeof sig, "%lld|%lld|%.10g|%d|%.10g|%.10g|%lld|%.10g|%d|%.10g|%.10g|%.10g", S.stamp, S.H.ok() ? S.H.t.back() : 0LL, S.px, S.ctx.dir, S.ctx.org, S.ctx.ext, S.tExt, S.off, S.offOk ? 1 : 0, S.atr, S.xClose, S.cx);
    if (sig + S.ctx.moreTxt != S.outSig) {
        S.outSig = sig + S.ctx.moreTxt;
        if (!S.offOk) { S.out = olp::Out(); S.out.why = "contract offset refused: " + S.offWhy; }
                else S.out = olp::build(S.H, S.N, S.tExt, S.off, S.ctx.dir, S.ctx.org, S.ctx.ext, S.atr, S.px, S.xClose, S.cx, S.D.em > 0 ? (double)S.D.em : 0.0, S.ctx.more);   // (2.9.1) + a normal day, (3.2.0) + the bigger moves
        S.out.src = S.src;
    }
}

void OptionsProfile::pump()
{
    OPState* S = slot_.get(this, true); if (!S) return;
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); const std::string root = rs ? rs : "";
    const char* sy = getSymbol(); const char* cl = getChartLabel(); const long spb = getSecondsPerBar();
    const std::string mkt = dl::marketForRoot(root);
    auto dropKeys = [&]() { if (!S->sym.empty()) for (const char* k : { "LRA_OPC_", "LRA_OPW_", "LRA_PFO_", "LRA_OPL_", "LRA_OWC_", "LRA_OPZ_" }) bb::bbSet(bb::key(k, S->sym, S->spb, S->chart), std::string()); };
    if (mkt.empty() && !root.empty() && !S->mkt.empty()) {   // (2.8.1, review) the chart now shows a symbol outside the 7 markets: the old market's profile goes
        dropKeys(); feedStop(*S); *S = OPState(); }
    if (mkt.empty() || spb <= 0) return;
    const std::string symNow = sy ? sy : "";
    if (mkt != S->mkt || spb != S->spb || (!S->sym.empty() && !symNow.empty() && symNow != S->sym)) {   // (2.3.0 review) a contract change (the roll) starts over too
        dropKeys();   // the old chart's keys go (review M6: all three, as clear())
        feedStop(*S);   // (2.4.0) the timer and the market's feed go with the old chart
        *S = OPState(); S->mkt = mkt; S->spb = spb; S->path = opfFlexDir() + "LRA-Dealer-" + mkt + ".csv"; }
    if ((!S->chart.empty() && S->chart != (cl ? cl : "")) || (!S->sym.empty() && (!sy || !*sy))) dropKeys();   // (3.23.1) and when the symbol is gone for a moment
      // (2.8.1, review) the chart got another label: its key under the old one goes
    S->root = root; S->sym = sy ? sy : ""; S->chart = cl ? cl : "";
    const long long now = opfNowMs();
    if (!S->sym.empty() && (now - S->clearMs >= 10000 || now < S->clearMs)) {   // (2.0.0) the old right-side slot stays cleared (1.x asked the Limit Profile for room)
        S->clearMs = now; bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::string()); }   // (review) LRA_PFO_ is no longer touched here (only cleared when removed)
    {   const long nbNow = getBarCount(); if (nbNow != S->nbSeen) { if (S->nbSeen >= 15 && nbNow > S->nbSeen && nbNow - S->nbSeen <= 50) S->nbChgMs = now; S->nbSeen = nbNow; } }   // (3.17.1) the first sight and history that loads (more than 50 candles at once) are no new candle: the wave Price Wave posted before this instance counts (a closed market redraws rarely)
    loadFile(*S, now); contractOffset(*S); readCtx(*S, now); measure(*S);
    {   long long ageMin = -1;
        if (S->H.ok()) { const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
            localtime_s(&lt, &tn);
#else
            localtime_r(&tn, &lt);
#endif
            const long long nk = ovl::ctKey(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, (long long)lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
            ageMin = nk >= S->H.t.back() ? (nk - S->H.t.back()) / 60 : 0; S->usable = olp::usable(S->H.t.back(), nk); }
        else S->usable = false;
        S->ageMin = ageMin; }
    rebuild(*S);
    try { liveRead(*S, now); } catch (...) { S->liveOn = false; S->liveWhy = "fault (kept off this tick)"; }   // (2.6.0)
    try { writeRead(*S, now); } catch (...) { S->wOn = false; S->wWhy = "fault (kept off this tick)"; }   // (3.0.0)
#if OPF_RITHMIC
    feedClaim(*S);                                   // (2.4.0) the options from IRT (the market's owner chart writes the stream file)
    if (S->feedOwner) { try { feedTick(*S); } catch (...) { S->feedWhy = "fault (kept off this tick)"; } }
    stream(*S, now);   // (2.1.0)
#endif
    if (S->sig.on) for (const owl::Sig& g : S->sigs) if (now >= g.end && (now - S->sigInv >= 2000 || now < S->sigInv)) { S->sigInv = now; invalidateChart(false); break; }   // (3.21.1) a badge whose 15 minutes are over: painted away
    status(*S, now);
}

int OptionsProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    OPState* S = slot_.get(this, false);
    if (!S || S->mkt.empty()) return RTX_OK;
    try {
        ++S->draws; S->shown = S->hidden = S->zoneDrawn = 0; S->zoneEnd = -1; S->dots.clear();
        RCT pane; pane.getPaneRect(false);
        const auto offBoard = [&]() { if (!S->sym.empty()) for (const char* k : { "LRA_OPC_", "LRA_OWC_", "LRA_OPZ_" }) bb::bbSet(bb::key(k, S->sym, S->spb, S->chart), std::string()); };   // (3.21.1) nothing drawn: nobody keeps off it
        const long nb = getBarCount(); if (nb < 2) { S->drawWhy = "no bars"; offBoard(); return RTX_OK; }
        const int top = (int)pane.top, bot = (int)pane.bottom, L0 = (int)pane.left + 1;
        // (3.17.1) without ticks calc does not come, and Price Wave may post its wave after our last calc: the wave is read again here (once a second)
        // (at once when its post changed: the next paint may be far off)
        if (!S->sym.empty()) { const long long t = opfNowMs(); std::string v; if (!bb::bbGet(bb::key("LRA_PBX_", S->sym, S->spb, S->chart), v) || v.empty()) { v.clear(); bb::bbGet(bb::key("LRA_PBA_", S->sym, S->spb, S->chart), v); }
            if (S->ctx.dir != 0) { const size_t b = v.find('|'); v.erase(0, b == std::string::npos ? 0 : b + 1); }   // with a wave its stamp does not matter
            if (v != S->ctxPost || t - S->ctxMs >= 1000 || t < S->ctxMs) { S->ctxPost = v; S->ctxMs = t; const std::string was = S->outSig; readCtx(*S, t); measure(*S); rebuild(*S); if (was != S->outSig) S->streamMs = -100000; } }
        if ((int)pane.right - L0 < olp::colW(S->out) + 160) { S->drawWhy = "pane too narrow"; offBoard(); return RTX_OK; }
        const unsigned bg = (unsigned)getBackgroundColor();
        // the HOD / LOD table + strip + header (LRA_HLB_, TableWatch): nothing of ours paints over it
        const long long now = opfNowMs();
        const bool tblOn = !S->sym.empty() && S->tw.refresh(S->sym, S->spb, S->chart, now); const bdk::Box tbl = S->tw.box;
#if OPF_RITHMIC
        if (S->feedOwner && (now - S->feedMs > S->feedGapMs + 600 || now < S->feedMs)) { try { feedTick(*S); } catch (...) {} }   // (2.4.0) no ticks: the feed goes on (with the timer)
        if (now - S->streamMs > 2000 || now < S->streamMs) { try { stream(*S, now); } catch (...) {} }   // (review) no ticks = no calc: the read must not freeze on "Ready"
#endif
        {   std::string v; S->sig = OPF_SIGCOL && !S->sym.empty() && bb::bbGet(bb::key("LRA_BSG_", S->sym, S->spb, S->chart), v) ? owl::decSig(v, now) : owl::Sig(); S->sigs.clear();   // (3.21.0) Price Wave is on this chart = the column stands
            if (S->sig.on) S->sigs = owl::sigList([](const std::string& m) { std::string q; return bb::bbGet("LRA_BSA_" + m, q) ? q : std::string(); }, now); }   // the newest Buy / Sell of every market
        // (3.8.0) the GEX column at the pane's left edge (ES; 3.9.0 every market): the profile stands right of it while it is on
        S->gDraw = "off"; S->gW = (int)pane.right - (int)pane.left; if (now - S->gMs > 1000 || now < S->gMs || S->gLoads != S->loads) { S->gMs = now; S->gLoads = S->loads; int yr = 0;
            S->gOn = 0; if (!S->offOk) S->gWhy = "no contract offset"; else if (ogx::isIndex(S->mkt)) S->gOn = ogx::stateOf(S->G, opfNowKey(yr), S->gWhy, ogx::idxMaxAge(S->mkt));
            else { S->gOn = S->usable && S->G.ok() ? 2 : 0; S->gWhy = S->gOn ? "regular model" : S->G.ok() ? "the grid is too old" : "no net GEX in the file"; } }   // (3.9.0) with the volume bars of the same grid   // (3.8.1) 2 = bright, 1 = dim
        const bool gFit = (int)pane.right - (L0 + ogx::W + 1 + olp::colW(S->out) + 1 + (S->sig.on ? owl::SIG_W : OPF_SHOW_DAY && (S->mkt == "ES" || owl::known(S->mkt)) ? owl::W : 0)) >= 320 && (int)pane.bottom - (int)pane.top >= 200 && L0 + ogx::W + 1 + olp::colW(S->out) <= (int)pane.left + ((int)pane.right - (int)pane.left) / 2,   /* (3.16.0 review) at most half the pane: the Event Calendar keeps off it only then */ gOn = S->gOn > 0 && gFit; if (S->gOn && !gFit) S->gDraw = "pane too narrow";
        const int L = gOn ? L0 + ogx::W + 1 : L0;
        S->ecBottom = 0;   // (review) the Event Calendar's box at the pane's top-left (LRA_ECR_): the column starts under it
        {   std::string v; bb::Rect r;
            if (!S->sym.empty() && bb::bbGet(bb::key("LRA_ECR_", S->sym, S->spb, S->chart), v) && bb::decBanner(v, now, r) && r.l < L + olp::colW(S->out) && r.r > L0 && r.t <= top + 40 && r.b < bot - 200)
                S->ecBottom = r.b + 2; }
        const bool stale = !S->usable;   // (2026-12-22) was: 30+ minutes old, also after the close
        const std::string noData = S->ageMin < 0 ? std::string("no MenthorQ options data") : stale ? "MenthorQ data " + std::to_string(S->ageMin) + " min old" : std::string();
        auto yOf = [&](double p) { PNT q; q.set((int)nb - 1, (float)p); return (int)q.v; };
        auto keep = [&](int l, int t, int r, int b) { return !(tblOn && bdk::hitsTable(tbl, l, t, r, b)); };
        auto parts = [&](int l, int t, int r, int b) { std::vector<std::vector<int> > v; bdk::Box out[4]; const int n = tblOn ? bdk::rectParts(tbl, bdk::mk(l, t, r, b), out) : 0;
            if (!tblOn) v.push_back(std::vector<int>{ l, t, r, b }); else for (int k = 0; k < n; ++k) v.push_back(std::vector<int>{ out[k].l, out[k].t, out[k].r, out[k].b }); return v; };
        olp::HeadRead hr;
#if !OPF_RITHMIC
        // (3.14.0, Rassul 2026-12-25 10:34 CT "i also think the read at the top can be removed", 10:35 "keep it simple") the title and its dot only, on every market. What was sold and bought is still read
        // for the Day column and the status file: ES from MenthorQ's SPX while Prism answers, NQ, gold, crude from the live trades of their own options. The dot: green = MenthorQ under 30 minutes old
        if (now - S->liveMs > 3000 || now < S->liveMs) { try { liveRead(*S, now); } catch (...) { S->liveOn = false; } }   // since the wave's high: logged for the nightly scoring, not drawn
        hr.on = hr.titleOnly = true; hr.showStatus = false; hr.dot = !stale && S->ageMin >= 0 && S->ageMin < 30 ? olp::C_PUT : olp::C_AMBER;
        try { writeRead(*S, now); } catch (...) { S->wOn = false; }
        const bool rOn = !stale && S->out.ok && S->wOn && S->wr.ok && S->wr.s.size() == S->out.rows.size();
#else
        hr.on = true;   // (2.1.0) the read: green dot + "Ready" and the lines, or an amber dot + what to fix
        if (S->read.ready) { hr.dot = olp::C_PUT; hr.statusCol = olp::C_PUT; hr.status = S->read.status; hr.showStatus = false;   // (2.3.0) the green dot by the title, no "Ready" line
            auto col = [](int t) { return t > 0 ? olp::C_PUT : t < 0 ? olp::C_CALL : olp::C_MUT; };
            // (2.3.0, Rassul 11:24-11:56) the verdict, the writing line under it, a thin grey rule, then IV / puts / calls (the net: status file only)
            if (!S->read.verdict.text.empty()) hr.lines.push_back(std::make_pair(S->read.verdict.text, col(S->read.verdict.tone)));
            if (!S->read.verdict.text.empty()) { const std::pair<std::string, int> w = olp::writingText(S->out, S->read.key.tone); S->writing = w.first;
                if (!w.first.empty()) hr.lines.push_back(std::make_pair(w.first, col(w.second))); }
            if (!hr.lines.empty()) hr.sepAfter = (int)hr.lines.size() - 1;
            for (const ofl::Line* ln : { &S->read.iv, &S->read.key, &S->read.near }) if (!ln->text.empty()) hr.lines.push_back(std::make_pair(ln->text, col(ln->tone)));
            // (2.3.0, Rassul 12:49 / 12:55) the CR / PS test at the wave's top / bottom: the last line, only once price came within reach
            if (!S->read.test.text.empty()) hr.lines.push_back(std::make_pair(S->read.test.text, col(S->read.test.tone))); }
        else { hr.dot = olp::C_AMBER; hr.statusCol = olp::C_TXT; hr.status = S->read.status.empty() ? std::string("No stream - open the board") : S->read.status; }
#endif
        std::vector<int> dots; S->out.close1 = S->pc1;   // (3.23.1) a strike at price keeps the side of the last completed candle
#if !OPF_RITHMIC
        if (OPF_DOTS && rOn) dots = owl::dotsOf(S->wr, S->out, S->px, S->adr);   // (3.22.0)
#endif
        const olp::Draw D = olp::layout(S->out, yOf, keep, L, top, bot, bg, noData, 10, parts, &hr, S->ecBottom, &dots); S->dots = dots;
        if (!S->sym.empty()) bb::bbSet(bb::key("LRA_OPZ_", S->sym, S->spb, S->chart), stale ? std::string() : olp::encOpz(now, S->out, S->atr));   // (3.19.0)
        // (2.3.0) the column's rectangle on the banner board (LRA_OPC_): lsHodLod 2.70.2's HOD? / LOD? marker keeps off it
        if (!S->sym.empty()) { std::string v; if (D.ok) { bb::Rect r; r.l = L0; r.t = std::max(top, S->ecBottom); r.r = L + olp::colW(S->out); r.b = bot; v = bb::encBanner(now, r); }
            bb::bbSet(bb::key("LRA_OPC_", S->sym, S->spb, S->chart), v); }
        // (3.4.0) the "Last 30 min" column: right of the Options column, under Price Wave's RS box (LRA_RSB_) and the calendar (LRA_ECR_) where they are above it; its rectangle on the banner
        // board (LRA_OWC_) for the HOD / LOD chips. Not on a narrow chart
        const int cW = S->sig.on ? owl::SIG_W : owl::W; olp::Draw WD; S->wDraw = "off"; S->wL = L + olp::colW(S->out) + 1; S->wT = std::max(top + olp::TITLE_H, S->ecBottom);
#if !OPF_RITHMIC
        if ((S->sig.on || (OPF_SHOW_DAY && rOn && noData.empty())) && D.ok) {
            if ((int)pane.right - (S->wL + cW) < 320) S->wDraw = "pane too narrow";
            else { for (const char* pre : { "LRA_RSB_", "LRA_ECR_" }) { std::string v; bb::Rect q; if (!S->sym.empty() && bb::bbGet(bb::key(pre, S->sym, S->spb, S->chart), v) && !v.empty() && bb::decBanner(v, -1, q) && q.l < S->wL + cW && q.r > S->wL && q.t < (top + bot) / 2) S->wT = std::max(S->wT, q.b + 1); }
                WD = S->sig.on ? owl::signalColumn(S->sigs, keep, S->wL, S->wT, bot, bg, parts, 10) : owl::column(S->wr, S->out, S->px, S->adr, yOf, keep, S->wL, S->wT, bot, bg, parts, 10, &S->wRow); S->wDraw = WD.ok ? "ok" : WD.why; } }
#endif
        const int colR = WD.ok ? S->wL + cW + 1 : L + olp::colW(S->out) + 1;
        if (!S->sym.empty()) { std::string v; if (WD.ok) { bb::Rect q; q.l = S->wL; q.t = S->wT; q.r = S->wL + cW; q.b = bot; v = bb::encBanner(now, q); } bb::bbSet(bb::key("LRA_OWC_", S->sym, S->spb, S->chart), v); }
        // the zone first (under the column): from the extreme candle to the last candle; (1.5.2) shorter only while price is through it
        if (S->out.ok && S->out.zone && !stale && S->iExt >= 0 && S->iExt < nb) {
            std::vector<double> closes; { RTARRAY c(barClose); const long m = std::min(nb, (long)c.count); for (long i = S->iExt; i < m; ++i) closes.push_back((double)c[i]); }   // (review) from the extreme only
            const int ie0 = olp::zoneEnd(closes, 0, S->out), ie = ie0 >= 0 ? S->iExt + ie0 : -1; S->zoneEnd = ie;
            PNT a; a.set(S->iExt, (float)S->out.zHi); PNT b; b.set(ie >= 0 ? ie : (int)nb - 1, (float)S->out.zLo);
            int xs = std::max((int)a.h, colR), xe = std::min((int)b.h, (int)pane.right - 2);
            const int yt = std::max((int)a.v, top + olp::TITLE_H), yb = std::min(std::max((int)b.v, (int)a.v + 2), bot);   // (review) never into the IRT title row
            const bool up = S->out.dir > 0; const unsigned zc = up ? olp::C_PUT : olp::C_CALL;
            const bool panelBand = [&]() { std::string v; return !S->sym.empty() && bb::bbGet(bb::key("LRA_PCB_", S->sym, S->spb, S->chart), v) && !v.empty(); }();   // (3.21.0) the Limit Profile draws the PS / CR band: one band, not two
            if (xe > xs && yb > yt && !panelBand) {
                std::vector<std::pair<int, int> > parts; parts.push_back(std::make_pair(xs, xe));
                if (tblOn && bdk::hitsTable(tbl, xs, yt, xe, yb)) { parts.clear(); const bdk::Box g = bdk::grow(tbl, bdk::KEEP_MARGIN);
                    if (g.l > xs) parts.push_back(std::make_pair(xs, std::min(xe, g.l)));
                    if (g.r < xe) parts.push_back(std::make_pair(std::max(xs, g.r), xe)); }
                const unsigned zf = up ? olp::C_ZONE_PUT : olp::C_ZONE_CALL;   // (2.0.1) the fill: 30% of the colour, translucent
                for (const auto& pr : parts) { box(pr.first, yt, pr.second, yb, zf, zf, 0, true);
                    const int ky = up ? yb : yt; line(pr.first, ky, pr.second, ky, zc, 2); ++S->zoneDrawn; }
                {   const int other = up ? S->out.cr : S->out.ps;   // the other badge's line (CR in an up wave, PS in a down wave), cut at the table
                    if (other >= 0) { const int yo = yOf(S->out.rows[(size_t)other].px);
                        if (yo > top + olp::TITLE_H && yo < bot) { bdk::Seg sg[2]; const int ns = tblOn ? bdk::segParts(tbl, xs, yo, xe, yo, sg) : 0;
                            if (!tblOn) line(xs, yo, xe, yo, up ? olp::C_CALL : olp::C_PUT, 1); else for (int k = 0; k < ns; ++k) line(sg[k].x1, sg[k].y1, sg[k].x2, sg[k].y2, up ? olp::C_CALL : olp::C_PUT, 1); } } }
                // (2.0.1) no "low - high" price label on the zone (Rassul 22:31 "you dont need to place the putsupport price range label")
            }
        }
        // (3.17.1) the strip between the pane's top and the column heads belongs to the columns too: no badge, box or candle shows over them (IRT's own title row is above the pane)
        if (D.ok && noData.empty() && S->ecBottom <= top) for (const std::vector<int>& q : parts((int)pane.left, top, WD.ok && S->wT > top + olp::TITLE_H ? S->wL : colR, top + olp::TITLE_H))   /* (review) never over the RS / calendar box above the Day column */ if (q.size() == 4 && q[2] > q[0] && q[3] > q[1]) box(q[0], q[1], q[2], q[3], bg, bg, 0);
        std::vector<olp::Item> items; if (gOn && D.ok) { S->gNear = ogx::nearOf(S->G, S->off, S->px, S->D.em > 0 ? (double)S->D.em : 0.0); const olp::Draw GD = ogx::column(S->G, S->off, yOf, keep, L0, std::max(top + olp::TITLE_H, S->ecBottom), bot, bg, parts, 10, S->gOn == 1 || S->gOn == 3, S->gOn == 3, &S->gNear);   /* (3.16.0) MenthorQ's own dollars, bars both ways from zero */ S->gDraw = GD.ok ? "ok " + std::to_string(GD.shown) : GD.why; items = GD.items; }
        items.insert(items.end(), D.items.begin(), D.items.end()); items.insert(items.end(), WD.items.begin(), WD.items.end());
        for (const olp::Item& it : items) {
            if (it.k == 0) box(it.l, it.t, it.r, it.b, it.fill, it.col, 0);
            else if (it.k == 1) text(it.l, it.t, it.maxW > 0 ? fit(it.s, it.fs, it.bold, it.maxW) : it.s, it.col, it.fs, it.bold, it.align);
            else if (it.k == 3) oval(it.l, it.t, it.r, it.b, it.fill);   // (3.22.0)
            else line(it.l, it.t, it.r, it.b, it.col, 1);
        }
        S->shown = D.shown; S->hidden = D.hidden; S->drawWhy = D.ok ? (noData.empty() ? std::string("ok") : noData) : D.why;
    } catch (...) { S->drawWhy = "fault (kept off this draw)"; }
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    OptionsProfile* p = new OptionsProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Options Profile - at the price pane's left edge for Price Wave's newest Rly / Cob / BO: the read (IV, sold / bought at PS / CR and near the money, from the Rithmic stream), open interest and today's volume per strike (puts / calls), mV / mOI, the PS / CR badges and the zone on the chart, the gamma column (ES: SPX Prism, NQ: NDX Prism, others: net GEX) (MenthorQ).");
    p->setVersion("3.26.0");   // = OPF_VERSION (gex-build reads this literal)
    return p;
}
