/********************************************************************************
 *  DealerProfile.cpp  --  Investor/RT RTX extension  lsDealerProfile  (v1.0, 2026-09-29; v2.12.0, 2026-10-14; v2.17.0, 2026-10-18)
 *
 *  2.52.1 (2026-11-03, Rassul "go"): the LIQUIDITY rows' rank box and the level-badge rank chips are as wide as their text (one width
 *     per column so the boxes stay aligned: max(old square, widest label + 6)) - "10" / "11" no longer spill out; the rank text is
 *     centred by IRT (textC = drawText centred in a symmetric rect): the left-justified draw lands ~4 px right of its x on his chart, so
 *     the old textLJ centring put every rank right of centre (the king's dark "K" half off its white box). Nothing else changes.
 *  2.17.0 (2026-10-18 night, Rassul approved the audit-C fixes - findings 7 / 10 + the Market State): the grid's STALE test is the
 *     shared Fresh.h rule (the same thresholds as the HOD / LOD box): over 20 min old while MenthorQ updates; while it pauses (16:00-
 *     21:40 CT, the weekend) the closing set is fine but an older one is STALE (before: never stale outside MenthorQ hours, and the
 *     old-file badge waited 25 min). One status file PER CHART, DealerProfile.status-<MKT>-<spb>.txt (before: one file for every chart,
 *     the last chart to draw won - the Tape Reader could lay out against another chart's REACH); DealerProfile.status.txt is still
 *     written for one more version (ChartView / Tape Reader read it), each chart with its own write gate (was a function static shared
 *     by all charts). MARKET STATE (MarketState.h): SRC "GEX" (regime / hvl / cr / ps / the level nearest price, its distance and the
 *     dealers' hedge lots there / data age / stale) for the last closed bar, re-posted every 10 s, cleared on removal. DEX stays
 *     context inside the gamma read (no DEX signal). Nothing drawn moved.
 *  2.12.0 (2026-10-14, Rassul approved the external-audit display list at 18:25 CT, APPROVAL-LIST-2026-10-14.md section 5): hovers
 *     say what the vendor model shows, not a hold / turn forecast; "How to use" = his locked trigger; HL badge "HL?"; touch odds
 *     "a chance to REACH only"; the pick marked ?; HVL regime text behind the hvl_cushion gate. Nothing on the chart moved; the node
 *     B / S text and "futures dealers must BUY N" stay (KEEP, his call 10-14).
 *  2.11.0 (2026-10-14, CR5200, Rassul approved 11:00 CT - mockup-columns.png 10:53 "Liquidity 60 stays LEFT (solid) | right:
 *     Levels 40 | Delta 80 | Dealer 80"): the right side of the price chart is three columns, left to right after a 20 px gap from
 *     the last bar: the LEVELS column (compact badges ONH / CR0 / HVL / PFH / PDH / LonLO, close ones stacked with a tick to their
 *     line; the level line still runs across the chart), the Delta Profile, then the DEALER column (this Profile). This plugin sets
 *     the chart's right margin (gap + levels + delta + dealer, ColumnBoard.h) so price never enters the columns, recomputed when any
 *     width changes. The Profile is one-sided: every bar anchored on the column's right edge growing left toward price, + teal /
 *     - orange; inside each node "B 1.2K" / "S 980" = futures dealers must buy / sell to stay hedged at that price (hidden when the
 *     node is too short or the number is missing); the hover adds the $. The wide level labels ("7870.00 CR0 STALE 24m 1h 68%?")
 *     and the HVL regime tags are gone from the chart - the price, odds "33%  /  50%", liquidity and STALE / age are in each badge's
 *     hover. Settings (controls only, per market): Dealer column px 40-250 (80), Levels column px 30-150 (78 since 11:39), Badge font (9),
 *     Show buy / sell text in node. The dialog is filled from the settings file and an untouched control never overwrites it.
 *     (Rassul 11:39 CT, design B - mockup-hl.png) each badge = [name on its level colour] + [the contracts resting at the level, the
 *     Liquidity Profile's own band, "310" / "1.2K" grey on dark grey]; at the market's LQ confirmation line (2.5x the book behind,
 *     off under 2.1x after 30 s) the block reads "HL 900" bold white on GREEN (bids below price) / RED (offers above) with a 2 px
 *     white outline, and the level line is drawn 3 px across the chart. Native: lsLiquidityProfile 0.16.0 writes the per-price
 *     numbers to lsFlexLevels\LRA-LiqLevels-<MKT>.csv; no file / older than 20 s = name-only badges (never 0). Levels column default
 *     78 px (30-150); "Liquidity in badge" checkbox.
 *     (14:37 CT review, Rassul "F everywhere, makes no sense") no W / F letters anywhere (the colour says it: teal = wall / long gamma,
 *     orange = fuel / short gamma; the hover explains W / F); strikes under 3% of the biggest wall on screen are not drawn; node and
 *     badge text sized to the real text height (pt x 4/3) with padding - hidden / shortened rather than clipped; HrHI / HrLO never shown
 *     (an older shared key-level file can still carry them).
 *  2.9.0 (2026-10-13, Rassul approved 18:05 - dealer-profile-mockup.png): each node's LENGTH = MenthorQ's ABSOLUTE GEX at the
 *     strike (the wall's size), its colour + a "W" / "F" letter by the NET sign (cyan W = wall, net long gamma: holds / pins; lime
 *     F = fuel, net short gamma: accelerant); big absolute with near-zero net = a thin muted node. The 3 biggest strikes carry
 *     their % change since the session's first grid ("+7%"). The dealer hedge on the way to a strike is a coloured number only
 *     (red "-599" = dealers SELL, green "599" = BUY) on the strikes >= 35% of the biggest wall. No GEX value on the face - it is
 *     in the hover. HVL regime tags (+GAMMA fades above / -GAMMA runs below). Header "Dealer Profile v2.9.0" + the grid's time;
 *     "STALE 10h - 4:55 AM" and faded nodes when the grid is over 20 min old while MenthorQ updates. MenthorQ levels: "CR 0D /
 *     GW 0D" = one thin "CR0" line; G2-G10 hidden unless on a key level. Labels stay inside the Profile's published REACH (never
 *     over the Delta / Liquidity Profile columns); every text 10 pt+. Hovers on nodes, HVL tags and the header: the question,
 *     how the number answers it, how to use it, an example. Needs file 2.4 (NODEX / BOOKASOF rows); older files draw as 2.8.7.
 *  2.7.4 (2026-10-12, review): every level badge reads "<price> <NAME>  <odds>" (key levels now carry their price, like the
 *     MenthorQ badges), 10 pt with the name in bold; MenthorQ levels green = PS (support), red = CR (resistance), yellow = HVL,
 *     cyan = other gamma levels; badges never cover a price bar, another badge or a level line, nor the Liquidity / Delta /
 *     Dealer Profile columns. Fixes: key levels from a partly loaded session / week are not drawn; a rolled or Rithmic-named
 *     chart (ESH7, ESZ6) gets the right MenthorQ contract and offset; the status file and the settings file are no longer
 *     written / re-read on every repaint; the MinGW / GNU syntax check compiles (snprintf).
 *  2.0.0 (2026-10-02): THE DEALER PROFILE = one bar per strike of MenthorQ's net GEX (dealer delta change in $ per 1-pt
 *     move): red = dealers SHORT gamma (fuel: they chase price), green = LONG (wall: they lean against it), the darker part
 *     = today's 0DTE (gone at expiry), the value ("-3.9M") on the bar. Same numbers as MenthorQ's Net GEX panel. The running
 *     BUY / SELL total moved to the Dealer Read. Files without net GEX (older Reader) still draw the 1.x nodes below.
 *  1.x: two nodes per strike on the right edge of the price pane, facing price.
 *     (1.3.6: delta on TOP, gamma below)
 *     lower node  synthetic GAMMA on arrival (futures per 0.1 EM): yellow = dealers long gamma (a WALL), purple = short (FUEL)
 *                 "4220  10  (9 to 17)": 10 at the usual pace, 9 if price gets there twice as fast, 17 twice as slow
 *                 (1.3.5 - the whisker line is gone, Rassul 2026-09-30); outline = MenthorQ's snapshot now
 *     upper node  synthetic DELTA: futures dealers must trade because of this strike on the way there (green BUY / red SELL)
 *  Values sit INSIDE the nodes when they fit (operator 2026-09-29: no text outside the nodes); the rest is on the
 *  whole-book banner (top-left) and the legend line. Strikes beyond 1.2 EM fade.
 *
 *  Data: %USERPROFILE%\InvestorRT\rtx\lsFlexLevels\LRA-Dealer-<MKT>.csv, written every 5 min by the LRA Reader
 *  (level-reversal-analytics analytics/lra/dealer_irt.py). Grammar and decisions: DealerLogic.h (tested,
 *  test_dealer_logic.cpp). The market comes from the chart's root symbol (EP -> ES, GCE -> GC ...) unless set.
 *
 *  A separate indicator from lsDealerRead (the checklist strip), so each can be on or off, on any chart.
 *  Parameters are read ONLY in the parms callbacks (GAMMA-PROFILE-PLUGIN.md gotcha 3); positions numbered explicitly.
 *  Never black: the chart background is black.
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <map>
#ifdef _WIN32
#include <windows.h>     // BEFORE irtsdk.h: the SDK's RTBOOL clashes with minwindef.h's BOOL the other way round (MSVC C2371)
#endif
#include "irtsdk.h"
#include "PerfGuard.h"   // (PerfGuard 1.0.0, 2026-10-26) calc / draw timing, memory, lag, budgets -> lsFlexLevels\Perf
#ifndef LSPERF_PLUGIN
#define LSPERF_PLUGIN "DealerProfile"
#endif
#include "SettingsGuard.h"   // (2026-10-21) SS_SAFE_DIALOG: the settings window never faults, never opens blank
#if defined(DP_TEST_CURSOR)
extern void* dp_test_cursor_wnd;
static void* dpCursorWindow() { return dp_test_cursor_wnd; }
#elif defined(_WIN32)
#pragma comment(lib, "user32.lib")   // (2.9.0) GetCursorPos / WindowFromPoint: the hover clears when the mouse leaves the chart
static void* dpCursorWindow() { POINT p; if (!GetCursorPos(&p)) return NULL; return (void*)WindowFromPoint(p); }
#else
static void* dpCursorWindow() { return NULL; }
#endif
#ifdef far
#undef far
#endif
#include "DealerLogic.h"
#include "DealerProfileSettings.h"   // (2.17.1) the settings window table (SettingsSpec.h)
#include "SettingsHost.h"
#include "HostSlot.h"
#include "DealerProfileAuditLogic.h"
#include "OnTouchLogic.h"   // (2.6.0) the overnight touch odds, natively
#include "HtfSr.h"          // (2.66.0) the 3-hour R1 / R2 / S1 / S2 from the chart's own bars (SDK-free, tested; = lsCobSignal's walk)
#include "KeyLevelsLogic.h" // (2.7.0) the key levels, natively from the chart's bars
#include "QueueMeter.h"     // (2.20.0) the queue meter: the live file from lsLiquidityProfile, the badge text and the hover (SDK-free, tested)
#include "SignalBoard.h"    // (2.30.0) SignalBoard 1.4.0 facts: reads B (lsLiquidityProfile resting orders), posts V (levels) and Q (liquidity top 10)
#include "ColumnBoard.h"    // (2.11.0) the right-side columns: widths, layout, margin, board (shared with Delta / Liquidity)
#include "DealerColumnsLogic.h" // (2.11.0) node text, compact badge names, the badge / node hovers
#include "ClaimGates.h"         // (2.12.0) the hvl_cushion gate on the HVL badge hover
#include "Fresh.h"              // (2.17.0) the one freshness / STALE rule (shared with the HOD / LOD box)
#include "SelfAware.h"           // (2.26.0) self-awareness
#include "MarketState.h"        // (2.17.0) SRC GEX, once per closed bar
#include "Top10Stable.h"        // (2.31.0) the steady liquidity top 10
#include "LevelFade.h"          // (2.31.1) moving / quoting levels dimmed "~" (never dropped), tracked by level
#include "BoxDock.h"            // (2.31.0) the HOD/LOD table rectangle (badges keep clear of it)
#include "LimitFeed.h"          // (2.63.0) the own order feed + TopBook engine
#include "ProfileBoard.h"       // (2.93.0) the three profiles' shared records (levels / options / liquidity)
#include "BannerBoard.h"        // (2.73.0) bb::bbGet: lsSweepCobZig's latest Rly / Cob pullback (LRA_PBA_) for the ENT zones
#include <climits>               // (2.81.0) LLONG_MIN (volNodes)
#include "LimitColLogic.h"        /* (2.85.0) the two limit-order columns + the intensity rules (SDK-free, tested: tests_lqz/t_lmc.cpp) */
#include "LevelsProfLogic.h"     // (2.98.0) the Levels Profile: the Key Levels column as the Options Profile mirrored, with the key levels (SDK-free, tests_lqz/t_lvp.cpp)
#include "KeyOptLogic.h"         /* (2.97.0) PS / CR on the Key Levels badges: line 2 "PS 9.6x 31k V>OI" (SDK-free, tested: tests_lqz/t_kol.cpp) */
#include "OptVolLogic.h"         /* (2.84.0) the two options-volume columns (SDK-free, tested: tests_lqz/t_ovl.cpp); 2.86.0 OVP puts rows, PS / CR (t_ovp.cpp) */
#include "PullbackReadLogic.h"   /* (2.86.0) the Limits / Options read boxes (SDK-free, tested: tests_lqz/t_pbr.cpp) */
#include "GexColLogic.h"         // (2.79.0) the GEX column: net GEX per strike + GE1 / GE2 / GT1 / GT2 (SDK-free, tested: tests_lqz/t_gxc.cpp)
#include "LiqZoneLogic.h"       // (2.73.0) the ENT / EXIT liquidity zones (SDK-free, tested: tests_lqz/t_lqz.cpp)
#include "NewsWindow.h"         // (2.75.0) the release window for the ENT / EXIT zones (shared, SDK-free)
#include "SessPocs.h"           // (3.5.0) the prior session's POC / LPoc: the session chart's file (SDK-free, tests_lqz/t_sesspocs.cpp)
#include "BookRows.h"           // (3.2.0) the exchange's resting orders and the last session's VPoc / LPoc from the bridge (SDK-free, tests_lqz/t_bookrows.cpp)
#include "SessTimes.h"          // (3.2.0) Asia / London by the session chart's times, for the levels shown (SDK-free, tests_lqz/t_sesstimes.cpp)
#include "LevelLiq.h"           // (2.68.0) what the liquidity on a level line did (BUILDING / LEAVING / X / H / P), SDK-free, tested
#include "EntryBadge.h"         // (2.56.0) the ENT / EXIT / 1/2 liquidity tags on the Key Levels / Liquidity rows (lsBreakout fact kind E)
#include "LevelsColumn.h"       // (2.28.0) the combined LEVELS + LIQUIDITY column (rows, order, liquidity, rank; SDK-free, tested)
#include "LiqPick.h"           // (2.40.0) which whole-book nodes the Liquidity column shows (top 5 + level-linked >= 50% of the king)
#include "LevelPctLogic.h"      // (2.19.0) the level % badges (LRA-LevelBadges-<MKT>.csv)
#include "LiqTouch.h"          // (2.32.0) the touch tags lsLiquidityProfile decides (SignalBoard S): tag text / colour rules, HELD colour
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <new>
#include <algorithm>
#include <chrono>
#include <memory>

static const int DP_SIDEN = 3;   // (2.35.0) zone mode: the top 3 bids below + the top 3 offers above (max 6)
static const bool DP_BOOK = true;     // (2.40.0) whole-book mode: B code 4 nodes ranked on one steady board of DP_BOOKN, shown by LiqPick (top 5 + level-linked >= 50%)
static const int DP_BOOKN = 15;       // (2.40.0) the steady board's size (ranks 6..15 can show when level-linked)
static const bool DP_ODDS = false;    // (2.40.0, Rassul "get rid of the % displayed in the tags of the levels") no odds on the level badges
static const bool DP_RANK_CHIPS = true;    // (2.42.0, Rassul 2026-11-02 10:35 CT "i want the rank after the name of the level") the liquidity rank box AFTER the level name chips   // was false (2.40.0 "you dont need these ranks because they are on the liquidity profile")
#ifdef DP_LIMIT_NAME
static const char* const DP_TAG = "LP";   // (2.62.0) the Limit Profile's own header tag
#else
static const char* const DP_TAG = "DP";
#endif
static bool& dpOwnFeed() { static bool on = true; return on; }   // (2.63.0) the own order feed (tests of older scenes switch it off)
static const bool DP_LIQ_ON_LINES = true;
static const bool DP_LIQ_LINES_DRAWN = false;   // (2.80.1, Rassul 2026-12-03 15:10 CT on the blue level stretches "remove them") the bright bid / offer stretches are no longer DRAWN; still tracked and recorded (liqlines csv, LevelLiq)   // (2.60.0) a level line is bright over the candles where a node carried its badge (no number)
static const bool DP_NODE_STYLE = true;   // (2.59.0) the native top book drawn as nodes facing price (labels inside, rank outside)
static int& dpGHoldSec() { static int s = 60; return s; }   // (2.59.0) the nodes change once per this many seconds (tests: 0 = every draw)
static const bool DP_LIQ_RANK_FRONT = true;   // (2.52.0, Rassul 2026-11-03 "the rank in front of the liquidity", mockup rank_front.png) Liquidity column: [rank] | R S notP F + bar | lots score pct% - the rank box at the row's FRONT (left), one aligned column
static const bool DP_LIQ_RANK_RIGHT = !DP_LIQ_RANK_FRONT;   // was true (2.42.0, Rassul 10:36 CT "the rank of the liquidity should also be after the level label") Liquidity column: bar | lots pct% names | [rank]
static const bool DP_KEYS_RIGHT = true;    // (2.40.0, Rassul "move the levels to the right side before the liquidity profile")
static const bool GEX_ON = true; static const int GEX_W = 120;   // (2.79.0) the GEX column right of the Liq strip and its width, px (with the profile)
static bool g_gexProfile = false; static long long g_gexProfMs = -100000;   // (2.80.0) the bar profile is OFF by default (Rassul 11:23 CT "lets make showing the profile not the default so the default will be like the lm badge with a ratio"); on = PROFILE,1 in lsFlexLevels\LRA-GexCol.csv
static const bool OVOL_ON = true; static const int OVOL_COL = 90;   // (2.84.0, Rassul 2026-12-04 14:19-14:25 CT "i also think we can remove the gex column", "lets go with 90px. build") the GEX column's place holds two options-volume columns, 90 px each
static const bool LQZ_COL = false, VOL_COL = false;   // (2.85.0, Rassul 2026-12-04 16:30 "lets get rid of the vol column", 16:38 "get rid of liq column") the Vol and Liq columns are not drawn and their reads stopped; the book + the Rly context stay for the limit columns
static const double PS_PAD_ATR = 0.25;   // (2.90.0) PS / CR: strikes up to 0.25 ATR past the Rly / Cob extreme count
static const bool LMT_COLS = false;   // (2.89.0, Rassul 2026-12-07 15:08 CT "for now , i want to remove the limits column and the lmt change column , keep the options columns for now") the two limit columns hidden (still computed: the PBR records and the Limits read)
static const bool OPT_COLS = false;   // (2.91.0, Rassul 2026-12-08 12:33 CT "remove the options column for now .") the Opt since / Opt Vol columns are not drawn and take no width; their math and the nightly PBR record still run (muted)
static int g_lvW = 0;    // (2.93.0, 2026-12-10 Rassul "lets move it to the center between the keylevels and the options profile") the Liquidity Profile's level strip width (LRA_LVW_), 0 = none
static int g_lqIn = 0;   // (3.0.0) the liquidity bars' room in the Levels column: lvp::LIQ_W while lsLiquidityColumn 1.18.0+ posts LRA_LQR_ on this chart, else 0
static int g_lcW = 0;    // (2.94.0, 2026-12-11 19:08 CT Rassul "go" - the Liquidity Profile column in "its own slot left of Opt Vol") lsLiquidityColumn's width (LRA_LCW_), 0 = none
static int g_optW = 0;   // (2.92.0, Rassul 2026-12-09 12:58 CT "next to the key levels but to their left") this chart's lsOptionsProfile width (LRA_OPW_), set in columns() each draw; 0 = none
static int gexColW() { if (OVOL_ON && !LMT_COLS && !OPT_COLS) return g_lcW + g_optW + g_lvW;   // (2.94.0) + the Liquidity Profile column
     return OVOL_ON ? (LMT_COLS ? 4 : 2) * OVOL_COL : (g_gexProfile ? GEX_W : 58); }   // (2.85.0) four 90 px columns: Lmt since Rly | Opt since Rly | Limits | Opt Vol   // was 2 * OVOL_COL   // was { return g_gexProfile ? GEX_W : 58; }
static const bool LQZ_ON = true; static const int LQZ_W = 58;
static const bool VOL_ON = true; static const int VOL_W = 58;   // (2.81.0) the Vol column (cyan badges) left of the Liq strip and its width, px   // (2.73.0) the Liq strip (ENT / EXIT zones) and its width, px, left of the Key Levels column
static const bool DP_LIQ_COL = false;      // (2.71.0) the Liquidity column on the right: hidden (Rassul 2026-11-25)
static const int DP_KEYS_RW = 194, DP_LQ_RW = 170;   // (3.1.0, Rassul 2026-12-26 19:19 CT "need to make this less wider") was 250:   // (2.98.0, Rassul 2026-12-21 16:31 CT "make the lqiudity profile 25%smaller and this options key levels profile bigger 25%", 16:46 "you can make the levels profile bigger if you need space") the Levels Profile 150 -> 250 (lsLiquidityColumn 150 -> 112)
static const bool DP_LVP = true;   // (2.98.0) the Levels Profile (false = the 2.97.0 badge column)
// was static const int DP_KEYS_RW = 150, DP_LQ_RW = 170;   // (2.96.0, Rassul 2026-12-20 "can both be the same and be around 150 each ?", mockup column-widths v2) the Key Levels column 170 -> 150 (DP_LQ_RW: the hidden right Liquidity column, unused)
// was DP_KEYS_RW = 170, DP_LQ_RW = 170;   // (2.42.0, Rassul 2026-11-02 10:27-10:30 CT "the liquidity column is taking up too much space, reduce it by 25% ... make them the same size") 200 + 230 -> 170 + 170 = 340   // was 200, 230:   // (2.40.0) right mode: Key Levels 200 px + Liquidity 230 px (bars + "465  52%  VAH") = one published Levels width of 430 (<= 460)
static const int DP_TOPN = 3; static const double DP_REACH_ATR = 3.0; static const int DP_FAKE_MOVES = 2;   // (2.32.0, Rassul 11:27 CT) the KING + the next 2 = TOP 3 real orders, only within 3 ATR (3-min) of price
// was (2.31.2) DP_TOPN = 5;   // (2.31.2) "real" = rested 30 s+ (Top10Stable) and re-priced under 2 times in 5 min (king persistence study: re-quoting 2+ = pulled 39% vs 8%)
   // (2.31.2) Rassul 10:03 "top 5 means 5 nodes" - the rows shown (both sides together)
static const char* DP_VERSION = "3.8.0";   // (3.8.0, Rassul 2026-12-31 09:28 CT "im not seeing the liquidity in the options lelvesl profile", 09:29 "in other markets too") LevelsProfLogic 1.9.0: every big order of the exchange that rested an hour can show, at its own price. (3.7.2, Rassul 2026-12-31 08:32 CT "the levels should not move from their actual place") LevelsProfLogic 1.8.0: every level badge at its own price. (3.7.1, Rassul 2026-12-30 10:54 CT "i dont think you are marketing put support right.. see options levels profile") KeyOptLogic 1.7.0: the day's PS / CR within a whole normal day of price, 1.5x or more
// was static const char* DP_VERSION = "3.7.0";   // (3.7.0, Rassul 2026-12-30 07:52 CT "ok this looks good ... then build", 08:00 "liquidity profile on the left of the options profile") room for the Liquidity Column's liquidity profile left of this panel: the lines and the PS / CR shading stop at its bars (LRA_LQF_), the right margin asked for is that much wider (LRA_LQM_)
// was static const char* DP_VERSION = "3.6.3";   // (3.6.3, Rassul 2026-12-29 19:58 CT on gold 3560, "the left was right  because you cannot have ps so close to the top , so it was cr"; 20:01 "so you are using the exsitin g logic on the left") KeyOptLogic 1.6.3, LevelsProfLogic 1.7.2: no PS close to the top of the last hour, no CR close to the bottom, as the Options column; 3.6.2 was never installed. (3.6.1, 2026-12-29, Rassul 19:02 CT "1 says cr the other says PS , should that also be CR?") KeyOptLogic 1.6.1: a PS / CR goes with the first close beyond it // was "3.6.0";   // (3.6.0, 2026-12-29, Rassul 18:25 CT "add the ratio to the levels also") LevelsProfLogic 1.7.0, KeyOptLogic 1.6.0: every level of the Levels panel shows its strike's ratio, as the PS / CR. (3.5.1, 2026-12-29 17:28 CT) SessPocs.h 1.0.1: an old session's POC (a market not recorded for days) is not the prior session's. (3.5.0, 2026-12-29 15:47 - 15:48 CT "add a line for the piror session and ensure it is in the levels also", "also add the LPoc for the prior session") the prior session's POC / LPoc: named by the session (LnPoc, LnLPoc ...), the POC stays after price came to it, their lines from the session's start (SessPocs.h)
// was static const char* DP_VERSION = "3.4.1";   // (3.4.1, 2026-12-29 13:42 CT) the PS / CR ratio is always at the badge (LevelsProfLogic 1.6.3); (3.4.0, Rassul 2026-12-29 12:05 CT "for the CR and PS coming from the options levels profile, only have the shaded region gcoming from the right,without all the writing", mockup zones_no_writing; 12:07 "the pullback zone doesn't need to extend to the right , only the options levels profile CR and PS") the day's PS / CR zone is only its shading, on to the right through this panel; the pullback's (the Options Profile's badges) is drawn here too, with a line at its strike, up to the last candle
// was static const char* DP_VERSION = "3.3.1";   // (3.3.1, 2026-12-29, the independent review Rassul asked for 10:08 CT) the PS / CR and its band stay while price sweeps them (KeyOptLogic 1.5.0); the band only on 3-minute charts and right on a scrolled chart; its post goes with the chart's name; the read on top: the PS / CR's distance in ATR (11:28 CT)
// was static const char* DP_VERSION = "3.3.0";   // (3.3.0, Rassul 2026-12-29 09:38 CT "i want some band for this put support or call resistant level", mockup ps_cr_band, 09:39 "yes buyild") THE PS / CR BAND: from Price Wave's
//   last swing low (PS) / high (CR) candle (LRA_SWG_) across the chart and through this column, half a normal candle deep on the side price comes from, only for the one PS / CR shown (1.5x or more). Posted as
//   LRA_PCB_ ("<ms>|<CR>|<PS>|<ATR>") so Price Wave's Buy / Sell uses the zone that is drawn; lsOptionsProfile 3.21.0 leaves its own one-sided zone out while it is there. LevelsProfLogic 1.6.0
// was static const char* DP_VERSION = "3.2.0";   // (3.2.0, Rassul 2026-12-27 15:13 CT "did you make sure that the levels are also in the options levels profile too ?", 15:16 "fix and look online for confirmaing session times", mockup levels_profile_matched.html) the last finished session's VPoc (cyan) and LPoc (purple) as badges, the liquidity bars from the exchange's own orders = the session chart's (BookRows.h, the bridge's LRA-BookRows file; IRT's orders when it is not there), Asia and London by the session chart's times (SessTimes.h, shown only)
// was static const char* DP_VERSION = "3.1.0";   // (3.1.0, Rassul 2026-12-26 19:19 CT "need to make this less wider", 19:23 "why do multiple levels have the smae tags lik mV OI ?", 19:26 "go") LevelsProfLogic 1.4.0: the Levels column 194 px (was 326), two names at most over each other, mV over OI and only on the real biggest strikes, the liquidity bar under the option bars; the chart's right margin follows (pixels)
// was DP_VERSION = "3.0.2";   // (3.0.2, the review Rassul asked for 2026-12-26 16:23 CT) LevelsProfLogic 1.3.2: a big order shows with only one or two strikes that have orders; no strike on screen = the 76 px go back to the price area
// was static const char* DP_VERSION = "3.0.1";   // (3.0.1, Rassul 2026-12-26 16:21 CT "just keep it simple  with the ratio  and the amount") the liquidity bars read "17x-874", no time (LevelsProfLogic 1.3.1); 76 px instead of 104. was "3.0.0":   // (3.0.0, Rassul 2026-12-26 15:23 CT "i also want to merge the lquidity profile with the options levels profile looking for significant liqudity around levels .  so it would just show the liquidity to the left of the bars that are already there", 15:33 "yes, go", 15:34 "you can put the liquidity ratio in the liquidity bar also") the Levels Profile shows the big orders resting around each level left of its option bars (LevelsProfLogic 1.3.0; from lsLiquidityColumn 1.18.0's LRA_LQR_), 104 px wider; the Liquidity column takes no room of its own on the 3-minute chart any more. was "2.99.8":   // (2.99.8, Rassul 2026-12-25 09:24 CT "lets just keep it simple") no mG tag on the Levels Profile (LevelsProfLogic 1.2.2). (2.99.7, Rassul 2026-12-24 08:21 CT "swap ps with CR") the Levels read: CR on top, PS under it (LevelsProfLogic 1.2.1). (2.99.6, Rassul 2026-12-23 19:06 CT) the Levels Profile without the amounts (LevelsProfLogic 1.2.0). (2.99.5, 2026-12-23 review) the closing levels stay after a noon close and over a holiday (KeyOptLogic 1.4.1). (2.99.4, 2026-12-23 Rassul 10:24 CT) the number beside a strike belongs to the longer bar (LevelsProfLogic 1.1.2). (2.99.2, 2026-12-22 review) the same contract rule as the Options Profile: in GC / ES / NQ a gap under a quarter of the expected move is timing, not a roll. was "2.99.1";   // (2.99.1, 2026-12-22 evening) PS / CR within half a normal day's range of price, not 8 strike steps (KeyOptLogic 1.3.0)
// was "2.99.0";   // (2.99.0, Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr and then they are mentioned in the read on top") one PS and one CR on the Levels Profile, both always in its read; was "2.98.0": (2.98.0, Rassul 2026-12-21 16:30-17:11 CT "redesign the levels profile so it is similar to the options profile but with key levels" ... "this looks correct ... build"; mockup levels-profile-step2.html) THE LEVELS PROFILE (LevelsProfLogic.h 1.0.0): the Key Levels column 150 -> 250 px is the Options Profile mirrored - every MenthorQ strike on screen as a row (calls / puts bars, open interest dark + today bright, pointing toward price; the amount on the strike's side; PS / CR + ratio on the key levels that qualify (KeyOptLogic); V>OI only on those rows; mOI) with the key level names on their strike rows, no strike numbers (the price axis). Without a fresh MenthorQ grid the 2.97.0 badges are drawn as before.
// was static const char* DP_VERSION = "2.97.0";   // (2.97.0, Rassul 2026-12-21 14:23-14:48 CT "do you already identify put and call interest at major key levels ?" -> "show mockup" -> "just keep PS and CR" -> "are you also checking around the level" -> his pick "B: on line 2" -> "you can also have indications like V>OI, in smaller font and abreviate the amount"; mockup key-levels-psl-crl-mockup.html) KeyOptLogic 1.0.0: under a key level's badge a second line "PS 9.6x 31k V>OI" (green, put interest at a level under price) / "CR 1.6x 7.3k" (red, call interest above price) when the biggest strike within one strike step is 1.5x+ the typical strike (OI + today's volume, MenthorQ, all expiries)
// was static const char* DP_VERSION = "2.96.0";   // (2.96.0, Rassul 2026-12-20 22:29 CT "did you reduce the size of the liqudity column yet ?" - the plan "can both be the same and be around 150 each ?  adjust the lqiudity and levels badges as needed", mockup column-widths v2) the Key Levels column 150 px (was 170); a merged row that does not fit keeps its first name(s) and says so with "+" ("ONL+" for ONL/LonLO), the price never cut
// was static const char* DP_VERSION = "2.95.0";   // (2.95.0, Rassul 2026-12-18 08:45 CT GC "the cob says overnight low , but the levels profile doesn't show it") LevelsColumn 1.2.0: inside a merged Key Levels row the session levels come first (ON, London, Asia, prior hour, then PD, PF, weeks) - the chip cut for room is the later one (GC: ONL/LonLO 3661.0 kept, PWL 3662.3 after it)
// was static const char* DP_VERSION = "2.94.0";   // (2.94.0, 2026-12-11 19:08 CT Rassul "go" on the Liquidity Profile column, mockup claude.ai/artifact/NphHm56yUNySHD2fcxszxT): a slot for lsLiquidityColumn (LRA_LCW_ -> LRA_LCR_) LEFT of the Options Profile; with too little room it goes first, then the level strip; nothing else changes
// was static const char* DP_VERSION = "2.93.0";   // (2.93.0, 2026-12-10 Rassul "ok. go") a slot for the Liquidity Profile's level strip (LRA_LVW_ -> LRA_LVR_) between the Options Profile and the Key Levels column; the shown key badges published for the other profiles (LRA_PFL_, ProfileBoard.h)
// was DP_VERSION "2.92.0";   // (2.92.0, Rassul 2026-12-09 13:00 CT "ok build") room for the separate Options Profile (lsOptionsProfile 1.0.0) left of the Key Levels column: its width read from LRA_OPW_, the slot published back as LRA_OPR_
// was DP_VERSION = "2.91.0";   // (2.91.0, Rassul 2026-12-08 12:33 CT "remove the options column for now .") OPT_COLS false: no options columns (the Limit Profile shows the Key Levels column only)
// was DP_VERSION = "2.90.0";   // (2.90.0, Rassul 2026-12-07 15:50 CT "go for the fixes") PS / CR pick: a strike up to 0.25 ATR past the Rly / Cob extreme counts (CL 82.00 was 2 cents under the Rly low)
// was DP_VERSION = "2.89.0";   // (2.89.0, Rassul 2026-12-07 15:08 CT "for now , i want to remove the limits column and the lmt change column , keep the options columns for now") LMT_COLS false: only Opt since | Opt Vol (180 px)
// was DP_VERSION = "2.88.0";   // (2.88.0, Rassul 2026-12-06 19:58 CT "not enough room for these reads .. remove for now"): the Limits / Options read boxes are not drawn (DP_READ_BOXES); their nightly record is still written
static const bool DP_READ_BOXES = false;
// was DP_VERSION = "2.87.0";   // (2.87.0, Rassul 2026-12-05 11:04 CT "ok.. to all including prior"): after the close the read boxes stay up (lsSweepCobZig's LRA_PBA_ is kept while no new candle has come since it was written - Price Wave only re-writes it when it redraws) and the options headers read "MQ closed" (grey) when the last grid is the last session's close and MenthorQ is not trading (was red "MQ 6h old")
// was DP_VERSION = "2.86.2";   // (2.86.2, 2026-12-04 23:00 CT his screenshot) the stale options headers fit their column ("MQ 6h old")
// was static const char* DP_VERSION = "2.86.1";   // (2.86.1, Rassul 2026-12-04 21:31 CT "get rid of the question mark") no "?" on the Opt since column
// was static const char* DP_VERSION = "2.86.0";   // (2.86.0, Rassul 2026-12-04 19:58-21:02 CT, mockup cob-steps.html, "build all") the four columns LMT CHANGE (per candle, per row: added - pulled, F = filled) | OPT SINCE | OPT VOL | LIMITS; PS / CR badges (green / red) on the put support / call resistance strikes + their dashed lines (no text); the LIMITS box (verdict, buyers, sellers) and the OPTIONS box (call resistance, put support: calls / puts added since the high, share, pace, Building / Steady / Fading) bottom centre; one record per candle (LimitProfile-PBR-<MKT>.csv)
// was static const char* DP_VERSION = "2.85.0";   // (2.85.0, Rassul 2026-12-04 15:14-16:55 CT "limit profile ... not cpu and memory intensive", "limit orders added", "color by intensity", "get rid of the vol column", "get rid of liq column", "limt since rly and opt since rly as the first two columns", stale MenthorQ / sign-in, "go"): four 90 px columns Lmt since Rly | Opt since Rly | Limits | Opt Vol (LimitColLogic 1.0.0), intensity colour + text, the Vol and Liq columns and their reads gone, options columns cached, faded 10+ min / hidden 30+ min / "MQ: log in"
// was DP_VERSION = "2.84.0";   // (2.84.0, Rassul 2026-12-04 14:01-14:25 CT "can you show the profile and change profile for volume", "i also think we can remove the gex column", "lets go with 90px. build"): the GEX column (GE / GT) gives its place to two options-volume columns, 90 px each - options traded today per strike | added since the Rly high (OptVolLogic 1.0.0, dealer file OVK / OVH rows)
// was DP_VERSION = "2.83.0";   // (2.83.0, 2026-12-04 12:17 CT, Rassul "you are supposed to have values for vol, liq and gamma! you have nothing for gold"): VAP_REQUIRED (the chart had no volume at price once lsDeltaProfile was removed - vap read 0 missing 3277), reads while the Rly is in play (GexColLogic 1.3.1, LiqZoneLogic 1.5.1)
// was DP_VERSION = "2.82.0";   // (2.82.0, Rassul 2026-12-04 09:55-10:00 CT "go"): the Vol entry = the biggest node of a 1-tick profile of the Rly's own candles, 38.2% .. the start, read when the Rly is identified and fixed; the exits (Vol and Gamma) read at identification too; badge prices at the tick's decimals (82.30, not 82.29999)
// was DP_VERSION = "2.81.0";   // (2.81.0, Rassul 2026-12-04 06:41-07:00 CT "the 1 biggest liquidity level at or below 38% to 0%, i want the same for the gamma", "the badge should just have the price on one line and the ratio on the next line, same with gamma", "same with the exits", "i want to add 1 more column for vol, which finds the highest vol node. same rules as liquidity", "make the vol badge cyan", "show vol, then liq, then gamma", "lets use 2 biggest", "it should use current session and upto 1 day if needed", "no [minimum]", "double check the design to make sure there are no memory leaks ... then build") ONE entry per column (38.2% .. 100% back), 2 exits, no minimum, price / ratio badges, the new Vol column (cyan, left of Liq), draw / mouse / dialog never create the per-chart state (only calc does)
// was static const char* DP_VERSION = "2.80.2";   // (2.80.2, Rassul 2026-12-03 18:11 CT "go for all" on the independent review) LimitFeed 1.2.1: the order feed is read behind an access-violation guard (Dec 3 crashes were inside IRT's order-feed code)
// was "2.80.1";   // (2.80.1, Rassul 2026-12-03 15:10 CT "what are these lines in blue" / "remove them") the blue / orange liquidity stretches on the level lines are not drawn (DP_LIQ_LINES_DRAWN); still recorded
// was static const char* DP_VERSION = "2.80.0";   // (2.80.0, Rassul 2026-12-03 11:06-11:50 CT "lets use abs gex", "you dont need to use decimals", "lets make showing the profile not the default so the default will be like the lm badge with a ratio", "one in each zone", "go"; mockup claude.ai/artifact/8ztLbPr8G7eENxspWg9Kch v17) GexColLogic 1.1.0: the GEX column uses MenthorQ's ABSOLUTE GEX (NODEX, lra.index_book abs_gex) for the sizes and the GE / GT picks, the net sign for the colour; by default only the badges ("GE2 3.1x" / "62M") in a 58 px column; PROFILE,1 in lsFlexLevels\LRA-GexCol.csv turns the bar profile back on (120 px)
// was static const char* DP_VERSION = "2.79.0";   // (2.79.0, Rassul 2026-12-03 09:14-09:40 CT "similar to the liq column lets add another column that shows the abs gex", "2 gex levels for entries and 2 for exits with same rules like liq", "call it GE1 and GE2 and GT1 and GT2", "lets just stick with net gex for now", mockup claude.ai/artifact/8ztLbPr8G7eENxspWg9Kch, "ok. build") the GEX column right of the Liq strip (GexColLogic.h 1.0.0): one bar per MenthorQ strike, |net GEX| length, red < 0 / green > 0, the amount in black inside the bar, GE1 / GE2 / GT1 / GT2 badges with the ratio in bold italic left of the bar; a bold white border when a GEX mark and a Liq mark share the price
// was static const char* DP_VERSION = "2.78.0";   // (2.78.0, Rassul 2026-12-03 08:40-08:44 CT "for exit you can use 2 levels ... call it E1 and E2", "lets update to 200", "just build") LiqZoneLogic V14d: EXIT = E1 / E2, the two biggest prices beyond the Rly extreme up to the 200% extension ("?" until tested)
// was static const char* DP_VERSION = "2.77.1";   // (2.77.1, Rassul 2026-12-03 08:37 CT "keep it until the next rally or as long as the current rly is still in play .. so call it Lm1 and Lm2") LiqZoneLogic V14c: the entry spots are Lm1 / Lm2 and stay after the pullback ends, until the next Rly or a close back beyond the origin
// was static const char* DP_VERSION = "2.77.0";   // (2.77.0, Rassul 2026-12-02 23:33 CT "build" on claude.ai/artifact/Df85Jd7SiYaWnZ2EXS9eDj; "i dont want bands"; "i dont want too much computation power used for the profile"; 23:35 "do you remember the compact approach") LiqZoneLogic 1.4.0: ONE PRICE each, the same compact 2-line badge in the Liq strip - S1 (biggest price 38-62% back) / S2 (62% back to the origin), EXIT = the nearest 2x price read once when the pullback is confirmed (6E: the retest of the Rly extreme); the order book is copied only when a read is due (pullback start / confirm / a closed candle), not every 5 s
// was static const char* DP_VERSION = "2.76.0";   // (2.76.0, Rassul 2026-12-02 21:21 CT "i think this is good .. build .. you can further test and refine as part of the nightly process"; Mon / Tue check claude.ai/artifact/AfPrf6Z5qKzi7tvNaYG1H4) LiqZoneLogic 1.3.0: EXIT = the NEAREST band >= 1.3x (6E old orders; GC / NG nearest 2x), the biggest band recorded as a shadow S line for the nightly; record + pick
// was static const char* DP_VERSION = "2.75.0";   // (2.75.0, Rassul 2026-12-02 20:57 CT "ok.. build . review and refine in the process. see if the time the liquididty is there makes it a ggod level for entry and/or exit also"; 20-day review claude.ai/artifact/5SEveCd7XHTHo4A6FmdKz1, mockup claude.ai/artifact/RymonSxGEWLfmHZPdFc4uB) LiqZoneLogic 1.2.0: per-market zones - ENT = the biggest band of FRESH orders (3-60 min) once the pullback reached the market's depth (ES 62%, GC / HG / NG 38%, CL any), none in a release window (NewsWindow.h) or after 10:45 (GC / 6E), solid when the market's read confirms (CL fills, ES ran out + close, HG stacking, GC close, NG iceberg), "?" until proven; EXIT = biggest band (ES / HG / CL?), biggest OLD band (6E?), 2x (GC / NG); record + confirmed / test / rule
// was static const char* DP_VERSION = "2.74.0";   // (2.74.0, Rassul 2026-12-02 18:13-18:36 CT "look for at least 2 entry spots ... and one more that could potentially be around vwap", "ok build") LiqZoneLogic 1.1.0: ENT in 3 slots (38-62% / 62% to the origin, broken pivots first / VWAP), best zone each, no slot drawn; record carries the slot
// was static const char* DP_VERSION = "2.73.0";   // (2.73.0, Rassul 2026-12-02 15:25-15:45 CT "i want to identify possible liquidity levels to exit", "the other thing is for entries especially after a rally", "add the time of how long the order was there", "make it more compact", "build"; mockup claude.ai/artifact/QGSGyGdSJUEat8kwTwpUQR) the Liq strip left of the Key Levels column: at most 2 EXIT zones on the side price is heading and 2 ENT zones in the Rly / Cob pullback area (LiqZoneLogic.h), 2 lines each (EXIT 2.4x / 5h, held 5h; ENT 3.7x / ice 2m), recorded for the nightly (DealerProfile\\<MKT>-<spb>-liqzone-<session>.csv)
// was static const char* DP_VERSION = "2.72.0";   // (2.72.0, Rassul 2026-11-27 10:41 CT "also draw the line for asia high and low") AsiaHI / AsiaLO are full key levels again: their line across the chart (2 px key line) and an unfaded badge; Open / DPoc / VAH / VAL stay faint (no line)
// was static const char* DP_VERSION = "2.71.1";   // (2.71.1, Rassul 2026-11-26 17:19-17:21 CT "yes": AsiaHI / AsiaLO from the Asia session 6:00 PM - 2:00 AM CT, KeyLevelsLogic asiaWindow; was 1:00 AM)
// was static const char* DP_VERSION = "2.71.0";   // (2.71.0, Rassul 2026-11-25 "hide the limit side on the right and keep the levels on the left displayed", 2026-11-26 01:42 CT "did you implement ... hiding the right side of the liquidity profile"): DP_LIQ_COL = false - the LIQUIDITY column (the king / liquidity rows, its header) is not drawn and the published Levels width is the Key Levels column alone (170 px); the header "LP v2.71.0" moves to the top of the Key Levels column; the book is still read, the king still decided and its facts / records / files still written (only the drawing is muted, MuteGuard), the level lines and their liquidity marks on the price chart unchanged
// was static const char* DP_VERSION = "2.70.0";   // (2.70.0, Rassul 2026-11-24 13:53 CT "there are too many levels on the limit profile , remeive the gamma levels. list the key levels", 14:0x CT picked "Volume VAH/VAL/DPoc/WPoc, Asia AsiaHI / AsiaLO, Prior hour PhrH / PhrL"): CR0 / PS0 (gamma), WPoc is no longer a row, dim lines or level-liquidity watches (dpKeepLevel; a merged name keeps its other parts, "Open/PhrH" -> "Open"); 13:57 CT "keep certain levels faded like asia and open. dpoc. dont draw their lines": Asia / Open / DPoc rows are faded with no line across the chart (dpFaint); 14:07 CT "keep vah val also but fade them": VAH / VAL the same. 14:01 CT "remove the vwap badge": no VWAP row. Full: PW / PF / PD / ON / London highs and lows, the 3h R1 / R2 / S1 / S2
// was static const char* DP_VERSION = "2.69.1";   // (2.69.1, Rassul 2026-11-22 19:41 CT "the R1 R2 and S1 and S2 levels should be colored. R should be red and S should be green", 20:22 "A" on now-line-mockup.html picture 2) a level line across the chart whose row carries R1 / R2 is RED, S1 / S2 GREEN (hsr::rsSide / rsColour) - same fade and width as before; the badges keep their colours; a row that is only R / S still leaves its line to lsCobSignal / lsHtfSR (now red / green there too)
// was DP_VERSION = "2.69.0";   // (2.69.0, 2026-11-20 Rassul 11:16 CT "the key levels like overnight pdl pfl etc are too dim, make them a little more noticable", 11:19 "B" on key-level-lines-mockup.html) the KEY level lines across the chart (session / PD / PF / London / Asia / weekly / prior hour / Open) at 55% of their colour and 2 px (DP_XLINE_KEY_FADE / _W); volume and gamma lines stay 30%, 1 px
// was DP_VERSION = "2.68.0";   // (2.68.0, 2026-11-20 Rassul approved 06:02 CT "ok. i'll go with your recommendation", mockup level-liquidity-states-mockup.html) WHAT THE LIQUIDITY ON A LEVEL LINE DID (LevelLiq.h 1.0.0, own MBO feed only): for every bright level-line stretch BUILDING / LEAVING (node lots vs when price came within 1 ATR, +-10%), at the contact candle's close X (attackers slowing, size stays), H (hit, held, closed back), P (pulled while hit); scored per market (NOTES-LP2680.md): all LEARNING, so only H is DRAWN (a small green box on a bid line / red on an offer line at the contact candle - a description) and a line ENDS at the candle that broke 3+ ticks through and closed through; everything else is computed, recorded (<MKT>-<spb>-levelliq-<session>.csv for the nightly lra.levelliq_score) and published for lsHodLod's Now line (DealerProfile\levelliq-<MKT>-<spb>.txt, shown = 0 for states that did not pass); no numbers, no hovers, decided on closed candles, redrawn from the record after a restart
// was "2.67.0";   // (2.67.0, 2026-11-20 Rassul 05:05 CT "no, just 1 king.. we can have the mark as well", mockup limit-profile-king-mockup.html) the LIQUIDITY column shows ONE KING - the biggest REAL resting level within reach on EITHER side (TopBook filters unchanged: rested 2 min+, not re-priced, no just-placed cluster), row "K 8 1m" (no %); the ranked rows 2-6 are gone; the level rows stay, their % of the king; MARKS on the king row (KingMark.h 1.0.0, own order feed only - no MBO = no mark): L = it left (more than half cancelled, not filled) before price reached it, P = pulled while hit (price reached it); the marked row stays 1 minute, then the next king; a filled king just goes; every king end -> lsFlexLevels\\DealerProfile\\<MKT>-<spb>-king-<session>.csv for the nightly (L / P then held vs broke) + the status KING line   // was "2.66.2";   // (2.66.2, 2026-11-16 06:30 CT: the 3-hour S / R line is drawn by lsCobSignal 1.8.2 / lsHtfSR 1.0.1 alone - one orange line across the chart; the second line 2.66.1 added here is gone)   // was "2.66.1";   // (2.66.1, 2026-11-16 Rassul 06:15 CT: the 3-hour R1 / R2 / S1 / S2 rows draw a line across the chart)   // was "2.66.0";   // (2.66.0, 2026-11-15 Rassul 20:35 CT "yes" + 20:55 "i will go with your recommendation": the STANDING 3-hour R1 / R2 / S1 / S2 (HtfSr.h, the same walk as lsCobSignal 1.7.x) join the key-level list - a badge in the Key Levels column (R red, S green; on a named level's exact price the name joins it: "ONH/R1") and the level liquidity row within 1 ATR; a broken level is dropped; no dim line of its own (lsCobSignal draws the 3-hour lines); never in LRA-KeyLevels files)   // was "2.65.2";   // (2.65.2, 2026-11-13 Rassul 10:32 CT: the liquidity lines on the price chart - the bright level stretches and the HELD line - are BLUE (bids) / ORANGE (offers); green / red stay with the hourly trend steps)   // was "2.65.1";   // (2.65.1, 2026-11-11 Rassul 11:01 CT "i want it upto 1 atr beyond , so ovh will get it if it is from the ovnh to ovnh+1atr and ovl will get it if it is at ovnl to ovnl-1atr") then 11:02 CT "actually make + or - 1 ATR": a level liquidity row is the biggest real price within 1 ATR either side of its level (was 2 ticks)
// was "2.65.0";   // (2.65.0, 2026-11-11 Rassul 08:07-10:10 CT "was there any reason that the lqiuidity profile is ony drawing few nodes", "how about top 10 and any liquidity associated with key levels, volume levels cr0 and ps0", then on the mockup "keep top 3 per side + liquidity near levels"; 08:10 "make the white wiriting black in the green nodes") the Liquidity column keeps the top 3 per side and adds a LEVEL LIQUIDITY row for every key level, volume level, CR0 and PS0 that has real resting size within 2 ticks (TopBook 1.2.0 levelLiq: same real-order filters, any distance, 1.5x the typical level or more; dimmer, no rank, the level's name on it); lot numbers in dark ink on the node
// was "2.64.0";   // (2.64.0, 2026-11-11 Rassul 00:17 CT "double check why irt is slow and if the limit profile is causing it and if your development in creating it has bugs or is suboptimal" / 00:18 "irt is freezing right now ... i think its the limit profile implementation") PERFORMANCE FIX, nothing drawn changes: (1) the two status files were REPLACED ON EVERY DRAW (the XLINES "drawn" counter of 2.53.0 grew on every repaint, so the "written when its content changes" gate always fired: 2 file creates + 2 renames per repaint, 600+ a minute while he scrolls; PerfGuard: draw 7 ms on Nov 4 -> 10 - 15 ms -> 54 ms / spikes to 7.9 s on Nov 11 00:15 with the disk busy) - a changed status is now written at most once every 5 s (dpaudit::statusMinGapSec, WriteGate) and the counter is per draw again; (2) the status text is not even built inside that gap (it was formatted on every draw); (3) the bright level stretches (2.60.0) converted the time of EVERY visible candle on EVERY draw - now found by bisection (dpaudit::stretchRange: ~25 conversions per stretch); (4) alignContract scanned up to 3,000 candle times on every draw - now once per candle / dealer file.
// was "2.63.0";   // (2.63.0, 2026-11-10 Rassul 22:16 CT "it needs to read the feed directly") THE LIMIT PROFILE READS THE ORDER FEED ITSELF (LimitFeed.h 1.0.0): its own DEPTH_BY_ORDER per chart + the TopBook engine (the one lsBookFlow runs) -> the top 3 bids / offers without lsBookFlow on the chart; lsBookFlow's kind G is used only until the own feed has its first event (or if it cannot open). Status line OWN_FEED.
// was "2.62.0";   // (2.62.0, 2026-11-10 Rassul 21:41 CT "retire that and only call it the limit profile") lsDealerProfile is retired (no longer built / installed; tools\\retire-dealerprofile-2026-11-10.bat moves its DLL out); built as lsLimitProfile the column header reads "LP v2.62.0" (was "DP v...")
// was "2.61.0";   // (2.61.0, 2026-11-10 Rassul 21:05 CT "remember to add both to the self improvement process") every bright level-line stretch is RECORDED: lsFlexLevels\\DealerProfile\\<MKT>-liqlines-<session>.csv, one line when it starts and at most one a minute while it lasts ("L|level tick|level price|names|side|t0|t1|most lots|pct of king", CT seconds; the nightly lra.liq_lines_score takes the last line of a stretch) - nothing drawn changes
// was "2.60.0";   // (2.60.0, 2026-11-10 Rassul 20:55-20:57 CT "we have dim lines right for the levels", "how would it look if the liquidity was also there on the chart", "i like it but dont keep the amount, because it becomes noisy"; mockup claude.ai/artifact/Fx5CKJkC1mHzj9uyUwWTvn v3) LIQUIDITY ON THE LEVEL LINES: while a node carries a level's badge (the largest node within 1 ATR of it) that level's dim line is drawn BRIGHT over those candles (2 px, green = bids, red = offers), no number; the stretches are remembered while Investor/RT stays open (this session only)
// was "2.59.0";   // (2.59.0, 2026-11-10 Rassul 18:46-20:45 CT "design the limit order profile ... i dont want it always updating every second", "the labels should be inside the node and the profile should be facing price", "the rank can be on the outside", "rank without background", "get rid of the ratio since we already have % king", "keep the level badge left justified so i can easily see the level and then the liquidity", level name "use upto 1 ATR", "it will only be on the profile right, not on the chart"; mockup claude.ai/artifact/6BVGfyxKXGJY6qVbSs29XU v8) THE NODE PROFILE: the native top book (kind G) rows are drawn as nodes anchored at the column's outer edge, pointing at price (length = % of the king), the text INSIDE the node from its tip: [level badge] lots  pct%  time in the top book [S20 / ? / EXIT]; the rank (K, 2-6) outside in front of the node, no box; a key / volume / gamma level within 1 ATR (3-min) names the LARGEST node only; the nodes change once a minute (at once when price is within 2 ticks of one, or the book goes cold). Study (lra.limit_levels 1.1.0, 7 markets, 22,345 touches + 1,100 level sweeps): size / rest / level / hit behaviour do not predict a turn -> a map, no signal drawn.
// was "2.58.0";   // (2.58.0, 2026-11-10 Rassul 08:59) key level badges: NAME then price
// was "2.57.0";   // (2.57.0, 2026-11-09 Rassul 17:28 CT "Ok", B-20261109-LQ1) the ENT / EXIT / 1/2 tags follow the nightly per-market ON / ? / OFF in lsFlexLevels\\LRA-EntryBadge-<MKT>.csv (lra.liq_learn; EntryBadge.h 1.1.0), read at most every 60 s; missing / garbled / older than 8 days = the compiled defaults; the params are snapshotted per label (no repaint of a decided tag)   // was "2.56.0":   // (2.56.0, 2026-11-09 Rassul 16:34 CT "Ok build", mockup v2 8yUygzBF5C8SEx8toBGaQw) the ENT / EXIT / 1/2 liquidity tags on the Key Levels / Liquidity rows (EntryBadge.h 1.0.0, lsBreakout 1.14.0 fact kind E): ES ENT Pdoc at the PB POC, NG ENT Pdoc ?, CL ENT ? at gamma + EXIT ? on the book row, GC 1/2 + rest; PULL from lsBookFlow D; no new column   // was "2.55.1":   // (2.55.1, 2026-11-09 Rassul 13:59 CT "Remove the % real. It is just taking up space") the rows show lots + ? / S20 only; the model keeps running nightly   // was "2.55.0":   // (2.55.0, 2026-11-09 Rassul 13:26 CT) the Liquidity rows add "NN% real" (the per-market real-order model, posted by lsBookFlow 1.38.0 only while the market's model is LIVE: ES / CL / NG today); the 2-min show / cluster rules live in TopBook 1.1.0   // was "2.54.0":   // (2.54.0, 2026-11-09 Rassul 12:55 CT "do it", mockup E9QjUViBERJrEpJruVPKie) the Liquidity column = the NATIVE TOP BOOK from lsBookFlow 1.37.0 (SignalBoard kind G, TopBook.h): the 3 biggest REAL bids below price + the 3 biggest REAL offers above (rested 30 s, not quoting, past the first 2 ticks, >= 2.0x the side normal, not pulled on an earlier approach); rank | bar | lots as before, K = the biggest of the 6; "172 ?" = mostly one order (may not reload), "61 S20" = holds a stationary Big Lot S20 order (the tested LMT order); lsLiquidityProfile no longer needed   // was "2.53.1":   // (2.53.1, 2026-11-07 Rassul 13:09 CT "yes") once per session the 3-min chart appends its key levels to LRA-KeyLevels-<MKT>-hist.csv (the nightly level-value check); nothing on the chart changes
// was "2.53.0":   // (2.53.0, 2026-11-04 20:59-21:14 CT Rassul "levels across the chart for the key levels, volume levels, gamma levels just CR0 and PS0 ... dim and thin so they dont look noisy", "go with proposal A" on lv_mock) every level with a badge in view gets a 1 px solid line across the price area in its own colour at ~30% brightness (DP_XLINE_FADE 0.7 toward the dark ground), behind the badge column; VWAP no line; cut around the HOD/LOD table   // was "2.52.4":   // (2.52.4, 2026-11-04 17:02 CT Rassul "update PHL and PHH to PhrL and PhrH") the prior-hour key levels are shown as PhrH / PhrL (KeyLevelsLogic displayName); the file / record name stays PHH / PHL   // was "2.52.3":   // (2.52.3, 2026-11-04, audit + Rassul "just build it") KEY LEVEL BADGES AT THEIR PRICE: the Key Levels band (IRT title row, edge-marker rows, the HOD/LOD table side it covers) is decided BEFORE what is on screen (ColumnBoard 1.10.0 planKeys) - a level whose line is behind the table / title / marker row becomes the "^ / v name price (distance)" edge marker (the nearest one), never a badge squeezed against the table edge; a badge is pushed at most 2 badge heights from its line (past that: an edge marker near the band edge, else dropped and counted); cb::stack has its missing 3rd pass   // was "2.52.2":   // (2.52.2, 2026-11-03 night, Rassul "fix all" after the Liquidity Profile audit) K = lsLiquidityProfile 0.73.0's KING (SignalBoard B code 3) - its node is rank 1 and the others follow in board order; no LP king = no K (rank 1 shows "1"); while lsLiquidityProfile says its order book is WARMING (B code 9, the first 10 min after a restart) the title reads "LIQUIDITY \xB7 warming" and no rank / K / chip / edge marker is shown   // was "2.52.1":   // (2.52.1, 2026-11-03 Rassul "go") the rank boxes (Liquidity rows + level-badge chips) sized to their text ("10", "11" fit) and the rank text CENTRED by IRT (drawText centred) - the left-justified draw sat ~4 px right of where it was measured, so "K" was half cut off   // was "2.52.0": (2.52.0, 2026-11-03 Rassul "the rank in front of the liquidity") the LIQUIDITY rows' rank box moved to the FRONT of the row (left of R S notP F); same box, colours, column width   // was "2.51.0": (2.51.0, 2026-11-03 Rassul 09:34 CT "remove the held lines") no HELD lines / words on the price chart (DP_HELD_LINES false; grades still read and logged)   // was "2.50.1":   // (2.50.1) no hovers at all (DP_PCT_HOVERS off, no TRACK_MOUSE)   // was "2.50.0":   // (2.50.0, 2026-11-02 Rassul 13:18 CT) no flicker: level ranks and node grades held 10 s, grade zone +-2.5 ticks; HELD lots = the most seen while testing; HELD lines / words never pile up   // was "2.49.0":   // (2.49.0, 2026-11-02 Rassul 12:37 CT) only the PASSED grade letters are drawn (white, fixed slots)   // was "2.48.0":   // (2.48.0, 2026-11-02 Rassul 12:34 CT) grade letters without the white / grey boxes (passed white, failed grey)   // was "2.47.0":   // (2.47.0, 2026-11-02 Rassul 12:27 CT) no level names on the liquidity rows; a level-linked node's rank on its level badge   // was "2.46.0":   // (2.46.0, 2026-11-02 Rassul 12:22 CT) CR0 red / PS0 green; level names never shortened for the grade tags (tags only where they fit)   // was "2.45.0":   // (2.45.0, 2026-11-02 Rassul 12:10-12:12 CT, mockup liq_gap) liquidity label 4 px after its bar, rank box right after the label; grade tags stay on the bar   // was "2.44.0":   // (2.44.0, 2026-11-02 Rassul) CR0 and PS0 (today's 0DTE call resistance / put support) back in the Key Levels column; other gamma levels stay out   // was "2.43.0":   // (2.43.0, 2026-11-02 10:59 CT) the real-liquidity grade R S \xACP F on the Liquidity bar + score, HELD line when a graded node held   // was "2.42.0":   // (2.42.0, 2026-11-02) Key Levels and Liquidity columns 170 px each (were 200 / 230)   // was "2.41.0":   // (2.41.0, 2026-11-01 Rassul 16:32-16:52 CT) new key levels PHH / PHL = the high / low of the hour before the RTH open (KeyLevelsLogic), overnight grey; HG RTH from 07:10 CT (SessionVWAPLogic, his locked rule; was 07:20)   // was 2.40.2:   // (2.40.2, 2026-11-01) the bar export reads his indicators from the CHART only (no getCustomIndicator fallback - the IRT crash rule); the weekly POC stays computed natively from the completed prior week   // was 2.40.1:  (2.40.1, 2026-11-01 cleanup, Rassul "go with your recommendation") code that could no longer run removed: the Dealer Profile bars (render / node rows / header / strength marks), the pre-2.29 Levels column (flushColumn) and badge paths, the GEX rows, the 2.35 code-2 zone mode, the 2.38 king rows, the touch-tag rows / lane, the badge rank chips and odds; the no-order-feed fallback shows the top 5 (was 3); every drawing of 2.40.0 unchanged (identical draw list)   // was 2.40.0:  (2.40.0, 2026-11-01 Rassul 09:49-10:21 CT, mockup lp_proposal.html) THE LIQUIDITY COLUMN = the WHOLE BOOK: the top 5 real-order nodes (lsLiquidityProfile 0.70.0 B code 4: rested >= 10 min, re-priced < 2x in 5 min, any distance; both sides together; steady board in 30 s / out 10 s) + any other node >= 50% of the king within 1 ATR (3-min) above a high level / below a low level (POCs either side) with its REAL rank (6, 7, ...) and the level names (LiqPick.h); the amount is "265  100%" = % of the king (no age, no x); no STAYS / GONE tags, no K rows (the king = rank 1, a white K box); the KEY LEVELS column moved RIGHT, just left of the Liquidity column (the price area starts at the pane's left edge; badges left-justified); no odds % and no rank chips on the level badges   // was 2.39.0:  (2.39.0, 2026-10-29 Rassul 13:02 CT) no Wave POC badge (his "WPOC" = the WEEKLY POC); the weekly POC off screen = its own marker "Weekly POC 7,690.00  (-42.00)" at the Key Levels column's top / bottom edge; liquidity column re-laid out (bars use the column width, the left tag lane wider)
// was 2.38.0:   // (2.38.0, 2026-10-29 Rassul approved 11:18 CT) a WPOC badge in the Key Levels column = the latest wave's OPEN Wave POC from lsWavePOC 1.4.0 (SignalBoard W); the KING nodes from lsLiquidityProfile 0.69.0 (B code 3): a K row at their price, off screen the edge marker "K <price> <lots> (x)"; the Liquidity column: the zone's AGE next to its amount ("223 \xB7 48m", from lsLiquidityProfile 0.69.0's first-candidate time); R? after a touch tag when the zone was rebuilt >= what was hit (untested "?"; live only, not recorded)   // was 2.37.0: (2.37.0, 2026-10-29 Rassul approved 09:33 CT, mockup orderlines-levels-mockup.html) Key Levels badge order left to right: odds (left-justified) ... VALUE, NAME chip(s), the LIQUIDITY RANK box right-most (no rank = no box; same 230 px; odds drop first); rank rule option c: a zone counts only from the level out to 0.25 ATR (3-min) BEYOND it (one-sided, away from price) and each zone goes to ONE level (the nearest) - no rank twice (LevelsColumn.h lrk 1.0.0); liqlevels.csv follows the same rule; every rank change appended to lsFlexLevels\\DealerProfile\\<MKT>-liqlevels-history-<session>.csv (time, level, price, rank, lots)   // was 2.36.1: (2.36.1, 2026-10-28 18:24 CT Rassul "you shouldn't be able to see the background") the Key Levels column ground is SOLID: the chart background colour (getBackgroundColor), the full column (pane left edge to the column edge, pane top to bottom, no cut-out), drawn first in the levels pass - before the narrow-chart return - so nothing DealerProfile or an indicator drawn before it paints there shows through; badges / odds / ticks on top
// was 2.36.0:   // (2.36.0, 2026-10-28 16:26 CT Rassul "the chart is extremely messy, remove the drawing of levels across the chart") NO level lines across the price area (badges stay in the Key Levels column, a <= 6 px tick at its edge), no faint liquidity order lines, no HELD line / word on the chart (HELD = a tag in the liquidity column lane; record + outcome logic unchanged), the off-screen level markers in the Key Levels column top / bottom
// was 2.35.0:   // (2.35.0, 2026-10-28 14:04 CT Rassul approved the new liquidity-column candidate rule) when lsLiquidityProfile 0.67.0 posts its ZONE candidates (SignalBoard B code 2 = LiqTouch 1.1.0 pickZones: real orders only - rested 30 s+, re-priced < 2x in 5 min; a price + its +-1 tick neighbours; >= 2.0x the median real level of that side within 3 ATR, median every 60 s; one node per distribution) the column shows the TOP 3 BIDS below price + the TOP 3 OFFERS above (max 6, fewer when fewer pass), each side on its own steady board (Top10Stable, cap 3), the KING = the biggest of all shown (white chip + K, edge marker unchanged); touch tags + HELD on every shown level; the p97 tier is a log field only (LP status LIQ_CANDIDATES). No code-2 facts (old LP / no order feed) = the 2.34.0 path
// was 2.34.0 (see the line above for 2.35.0)   // (2.34.0, 2026-10-28 12:50 CT Rassul "regarding the levels it should only be the key price levels and the volume levels, 1 vwap level which is the latest. lets not have the gamma levels right now. the percentages should be behind the level names to the left justified. and the level name and value should be right justified. the hod lod should be on the right of the level column not in it") the Key Levels column holds ONLY key levels + volume levels + ONE VWAP badge (the latest session VWAP, computed here from the chart bars with SessionVWAPLogic - RTH during / after RTH, else the overnight one; never the +-1 / +-2 bands), no gamma; inside each row the odds are LEFT-justified at the column's left edge and the name chips + price RIGHT-justified at its right edge (next to the candles); the HOD/LOD table no longer docks in the column (lsHodLod 2.11.0 docks it bottom-left, right of it - ColumnBoard 1.9.1): the column keeps its full height and width; HELD words step clear of that table
// was 2.33.0:   // (2.33.0, 2026-10-28, Rassul 12:16-12:18 CT "i want a column for levels and move all the level badges in the levels column because the chart is too messy. also move the hod lod box aligned with the liquidity profile on the left"; "build everything and do it now") the KEY LEVELS column at the pane's LEFT edge (ColumnBoard 1.9.0): every level badge in it at its own price row (stacked, tick to its line), the HOD/LOD table docked at its top (lsHodLod 2.10.0), thin level lines from the column to LMT F, no badge in the price area, no liquidity rank chip on the badges
// was 2.32.0:   // (2.32.0, 2026-10-28, Rassul approved the liquidity-column build 11:05 CT; 11:08 CT "i also like the held signal ... show it when it held"; 11:27 CT "the HELD lines that show held and the line", top 3 within 3 ATR) (1) the Liquidity column shows the KING + the next 2 = TOP 3 real orders, ranked over the posted book WITHIN 3 ATR (3-min) of the last price only (DP_TOPN 3, DP_REACH_ATR); the off-screen king edge marker unchanged; (2) HELD: a shown (king / top-3) level that held after its touch (0.5 ATR away before 0.25 ATR through - the 10-28 study outcome, decided by lsLiquidityProfile 0.66.0, SignalBoard S) gets its line BRIGHT in the side colour from the touch candle to the HELD candle and the word HELD right of it (bid green, offer red), never over candles or level badges; final, never repainted (DealerProfile.touch-<MKT>-<spb>.csv keeps what was latched / drawn, read back after a restart); untested lines stay dim; (3) the 15-s TOUCH TAG in the Liquidity column at the level's row (STAYS+ / STAYS / GONE / GONE+; STAYS weak grey): bid STAYS / offer GONE green, offer STAYS / bid GONE red; short text only; shown until the outcome; a level that left the top 3 keeps a tag-only row at its price; only levels that were SHOWN when they were touched (latched at the touch)   // was (2.31.2) (2.31.2, 2026-10-28 10:03 CT Rassul "you have too many nodes .. top 5 means 5 nodes") the liquidity column shows the TOP 5 REAL orders in total (both sides together; real = rested 30 s+ and re-priced under 2 times in 5 min; no "~" rows), DP_TOPN; the steady board still tracks 10 so #6-#10 wait as challengers (no flicker); the rest unchanged   // was (2.31.1, 2026-10-28 09:43-09:47 CT Rassul: the king persistence / fade rule, "I like the way the king node is now", "when I scroll up I see another king node") the liquidity top 10 is ranked over the WHOLE book LiquidityProfile posts (its reach around the current price), never only the levels inside the visible pane - the king / ranks no longer change when the chart is scrolled; only the drawing is clipped (an off-screen king = a small edge marker with K and its price); a moving / quoting order (re-priced in 5 min, LevelFade.h 1.0.0, tracked by level: a same-size re-add at the same price under a new order id is the same level, not a move) is DIMMED with "~" instead of dropped (the 2.31.0 drop at 3 moves is gone); the king = rank 1 exactly as before (biggest in the column's reach), a moving king stays king with "~"; never more than 10 rows   // was (2.31.0, 2026-10-28 06:38-06:45 CT Rassul: "still moves some", "shows more than the top10", "rank and amount should switch places", option R "keep the liquidity profile behind the delta profile") the LIQUIDITY top 10 in its own column on the RIGHT after the Delta Profile (ColumnBoard 1.8.0): rank nearest price | bar pointing toward price | lots at the outer edge; a STEADY top 10 (Top10Stable.h 1.0.0: in after 30 s and 1.20x the #10, out 10 s after the order is gone, ranks swap at 1.25x of the 20 s smoothed size, never more than 10); the level badge rank on the badge RIGHT end (facing the column); level lines stop at the price area (never cross LMT F / Delta); badges keep clear of the HOD/LOD box (BoxDock LRA_HLB_)  // was   // (2.30.0, 2026-10-28 overnight build, Rassul 19:08 CT layout) the LIQUIDITY column at the pane's LEFT edge (ColumnBoard 1.6.0) = the TOP 10 resting big orders on screen from lsLiquidityProfile (SignalBoard 1.4.0 'B'), ranked by lots (this indicator owns the rank), bars pointing toward price, a faint order line toward price; each level's badge carries the rank on its LEFT end (the best-ranked order from the level out to 1 ATR beyond it - his rule); level lines run from the column to the LMT F column; posts 'V' (levels) and 'Q' (top 10) facts // was 2.29.0: (2.29.0, 2026-10-27 Rassul 14:35-14:58 CT, mockups level_lines / liqrank / tag_compare) LEVEL LINES: each key / volume level is a line across the price area (right of the left Delta column) with ONE badge centred on it - chips, price, odds, the liquidity rank (top 10) at its end; DPoc cyan, WPoc bright cyan; gamma levels off for now (DP_GAMMA); the Levels column is now the narrow LIQUIDITY column (rank + the big limit orders within 0.5 ATR of the level, LevelsColumn 1.1.0) // was 2.28.0:   // (2.28.0, 2026-10-27, Rassul approved 13:30-13:39 CT "i think this is a cleaner approach. build", mockup levels_final.png) ONE combined LEVELS + LIQUIDITY column: each row = [rank] [liquidity: the big limit orders at the level from lsLiquidityProfile 0.60.0, "800 + 50", red offers / green bids, fill = lots vs the biggest] [level chips: key (solid, SessionPrices colours) then volume (amber outline) then gamma (violet outline) - his 13:37 order] [price] [the % block]; levels within max(2 ticks, 0.3 ATR) share a row; rank 1 = most resting lots on screen (tie: nearer price); every MenthorQ gamma level shown (G2-G10 no longer hidden) + the 3 biggest unnamed gamma strikes as a violet "GEX" row; the nearest level off screen above / below; the Dealer Profile BARS are off (13:36-13:38 "do we need the dealer profile since it is already mentioned in the level" / "lets just get rid of it") - the header (version / STALE) moves to the top of the Levels column; no hovers, no dealers column, no ratio (LevelsColumn.h 1.0.0)   // was 2.27.0:   // (2.27.0, 2026-10-27) the QUEUE METER is no longer drawn in the Levels column (Rassul 2026-10-27 00:43 CT "i dont see the queue helping at all, remove it but you can continue logging it"); its record / file unchanged (lsLiquidityProfile writes it) //   // (2.26.0, 2026-10-26) self-awareness SELFGEX (SelfAware.h, SELF-AWARE.md; ships OFF per market) // 2.25.0 (2026-10-24) level badges = name | price | % block only: no liquidity ratio, no level line after the badge
// prior: "2.24.0";   // 2.23.0 (2026-10-22 evening fix build) QueueMeter.h 1.3.0: the meter badge reads "G1  Q 143 (2.4x)" (lots + the ratio to the normal queue there), the fill / percent only once the queue reached the normal, hover percent capped "200%+" //   // 2.22.0 (2026-10-22 evening, Rassul 17:55 CT "more readable"; QueueMeter.h 1.2.0): the meter badge reads "G1  Q 76%" (wider gap, a space after Q; unlabelled "Q 41%"), no "?" on the badge in any market (NQ / GC still red call only); news / settle window and feed-check lines in the meter hover, a failed feed check = no call outline // 2.21.0 (2026-10-22 evening, the queue meter validation verdict VALIDATE-DEFENDER-SIZE-2026-10-22.md): the meter badge OUTLINE follows the 10-s CALL from lsLiquidityProfile 0.50.0 - 2 px red = under 40% left 10 s after contact (expect the break), 2 px green = 100%+ and holding (ES / CL only); "?" after the text in NQ / GC (red only); no call / LOG markets = 1 px grey (yellow 2 px when the originals are gone); the hover gives the market's out-of-sample odds; the candle-close Q is a record only (its hover line says so); the live file is now LRA-QueueLive-<MKT>.csv //   // 2.20.0 (2026-10-22, Rassul approved the QUEUE METER 13:51-13:52 CT, build ordered 15:20 CT, mockup queue-placement.png panel A): the Levels column doubles as the meter column - the level badge at a tested price fills left to right with the queue left vs the start (green bids defending a low, red offers a high), "G1 Q76%"; originals gone = yellow outline / text "Q33% . orig 0%"; a tested price with no key level (pivot / suddenly defended) = a small unlabeled badge "Q33%"; only within the reach (default 1 ATR) of price; text shrinks to fit, never outside the Levels column; hover with the numbers (? not proven yet); from lsLiquidityProfile 0.49.0's lsFlexLevels\\LRA-QueueMeter-<MKT>.csv (QueueMeter.h 1.0.0; missing / stale > 5 s / garbled = normal badges, QUEUE_METER status line); settings Queue meter / Reach (ATR) / colours (parameter version 9) //   // 2.19.0 (2026-10-21 22:30 CT, Rassul approved Option B + 22:52 "show both hod and lod badges tomorrow on all markets"): the level % badges - next to every level badge a block "33%  /  66%" = how often the 1st / the final LOD (level below the RTH open) or HOD (above) came within 0.25 ADR of it, green outline = beats a random price the same distance from the open, grey = no better; from lsFlexLevels\LRA-LevelBadges-<MKT>.csv (nightly lra.hodlod_levels 1.2.0, per market; missing / garbled = no block, LEVEL_PCT status line); the block alone has a hover (DP_PCT_HOVERS); setting "Level % badges" (parameter version 8); Levels column + 92 px (ColumnBoard 1.3.0) // 2.18.2 (2026-10-19 18:51 CT, Rassul) VAH / VAL red, DPoc cyan, WPoc beige // 2.18.1 (2026-10-19 17:45 CT, live check: DPoc 7703 = his ProfPrevDay to the tick; status showed 3,679 bars with no volume-at-price re-read on every recompute) a bar IRT has no rows for is retried every 10 min, not every new bar // 2.18.0 (2026-10-19 13:14-13:35 CT, Rassul "i want an open live also, make its badge and line white .. prior day poc and prior week poc (Wpoc) .. VAH and VAL"; "RTH open"; "prior day poc is full session"; "both use volume"): new key levels from the chart - Open (today's RTH open, white), DPoc / VAH / VAL (the prior full session's volume profile, 70% value area, teal), WPoc (the prior week's volume POC, blue), from IRT's own volume-at-price (barVolumeProfile) summed per session; status PROFILE line // 2.17.3 (2026-10-18 23:37 CT, Rassul "get rid of the hover over on the gex levels and other places"): every hover OFF (level badges CR0 / HVL / G1 ..., nodes, HVL tags, header) - DP_HOVERS = false, the code kept; no TRACK_MOUSE // 2.17.2 (2026-10-18 his decision list): Snapshot outline removed (dashed); Market / Clock offset / Indicators text hidden (kept in the file) // 2.17.1 (2026-10-18 settings audit): the window from DealerProfileSettings.h / SettingsHost.h; settings per MARKET in DealerProfile.settings-<MKT>.txt (the root-keyed DealerProfile.settings.txt reset at every roll; migrated once, left in place); the indicators row no longer cut off; drawing unchanged // 2.17.0 (2026-10-18): STALE by Fresh.h (one rule with HOD / LOD), a status file per chart (DealerProfile.status-<MKT>-<spb>.txt, the old one kept one more version), Market State SRC GEX // 2.16.0 (2026-10-16, Rassul): node text "480 lots" (colour = buy / sell); level badge NAME | price | GAMMA | ratio (yellow) // 2.15.1: node / hedge-text cut-offs vs the whole grid's biggest strike (not the screen's) // 2.15.0: compact hovers (level / node / HVL / header), dynamic hover width, hover clear of the BIG column // 2.14.1: Levels column >= 150 px (NQ prices) //   // 2.14.0 (2026-10-15 10:34, Rassul): level badges NAME | price | liquidity, Levels column >= 124 px //   // 2.13.0 (2026-10-15 09:53, Rassul): level lines only in the Levels column, not across the chart //   // 2.12.1 (2026-10-15): the chart margin also leaves room for the BIG column (ColumnBoard 1.1.0) //   // 2.12.0 (2026-10-14, Rassul approved the external-audit display list at 18:25 CT, section 5): the bar hover "Teal = MenthorQ model shows + net gamma here (vendor model, data N min old). Not a prediction it holds."; MenthorQ badge hover "MenthorQ model level, about 6 to 8 min delayed. Watch price and tape here; it isn't a turn forecast."; touch odds "A chance to REACH only - not hold or reverse."; "How to use: wait for your trigger - a sweep through the exact level, then RB or CoB, before 11:00 AM CT."; HL badge "HL?" + "whether they hold is unknown"; today's pick marked ? in its hover; HVL regime text behind the hvl_cushion gate. The node B / S text and "dealers must BUY N" stay (his call).   // 2.11.1 (MQF100, 2026-10-14 after-close - "STALE 2h - 9:35 AM" with no reason): when the grid is STALE the header adds WHY and what is being done ("no internet - retrying", "signed out - sign in", "tab asleep - retrying") from the bridge's lsFlexLevels\LRA-MQFeed.txt (bridge 1.30.0, read at most every 5 s, used only while written in the last 5 min); the header hover says why / what is being done / what you do   // 2.11.0 (CR5200, Rassul 2026-10-14 11:00 CT): the Levels / Delta / Dealer columns right of price, the chart margin, one-sided teal / orange nodes with B / S hedge text, compact level badges (detail in the hovers)   // 2.10.0 (Rassul 2026-10-14): HrHI / HrLO no longer drawn; AsiaHI / AsiaLO (18:00-02:00 CT, muted purple) and CWH / CWL (this week's high / low set before yesterday, soft blue) added; a new level within the market's merge ticks joins the line ("ONH . AsiaHI")   // 2.9.0: absolute-GEX nodes, W / F, top-3 %, hedge numbers, HVL tags, STALE header, CR0 merge, G2-G10 hidden, hovers   // 2.8.7: audit defect fixes - external files read bounded (a torn / oversized / malformed file keeps the last good one), level matching on the tick grid (no adjacent-tick merge), settings / status written atomically   // 2.8.6: badges always right of the Liquidity Profile column (its published width); a narrow chart gives up right-side room instead   // 2.8.5: a level's Liq tag = the zone holding its price (else the nearest), as the Liquidity column names it   // 2.8.4: the badge column half-way between the left (past the Liquidity column) and the centre   // 2.8.3: Liq tags for every zone the Liquidity Profile draws (1.7x+; it publishes only its picks)   // 2.8.2: badges in one centred column (price bars no longer push them aside), a badge with no room on its row steps up / down with a tick to its line   // 2.8.1: badges keep their place (no left / centre / left), Liq tags held 30 s (no blinking)   // 2.8.0: on an hourly (15-min+) chart the levels only, from the 3-min chart (LRA-KeyLevels-<MKT>.csv); every level badge (key + gamma) shows the liquidity resting on it, "Liq 977 (2.6x)" (green bids / red offers, from the Liquidity Profile); DEALER DATA STALE only past 25 min   // 2.7.4: badges "<price> <NAME>  <odds>", 10 pt bold names, never over price / labels / profiles; partial-history levels dropped; roll / Rithmic contract match; no file I/O per repaint   // 2.7.3: key-level labels centred like the MenthorQ labels, stepping beside a label on the same row, never over the Delta / Dealer Profiles (Rassul 2026-10-11 19:41)   // 2.7.2: the native key-level cache is per chart (host state), not shared by every chart on the DLL - RA1009 regression audit   // 2.7.1: key levels in his SessionPrices colours (PF teal, PD orange, PW blue, ON grey), a bigger font, odds as "33%  /  50%"   // 2.7.0: every key level (PFH/PFL, PDH/PDL, PWH/PWL, ONH/ONL, LonHI/LonLO, HrHI/HrLO) computed natively from the chart and drawn with its odds   // 2.6.3: key-level odds labels only, no extra amber / purple lines   // 2.6.2: no VWAP lines from the key levels (Session VWAP draws them)   // 2.6.1: overnight odds from the nightly champion (OnTouchParams.h), "?" gone when proven   // 2.6.0: outside RTH (no fresh LRA odds) each MenthorQ level shows its 60-min touch odds computed here from the chart's last 20 closes, "1h 45%?"   // 2.5.2: MenthorQ nodes and levels drawn exactly at their strikes on the same contract (no snapshot-noise shift)   // 2.5.1: per-host state, robust external-input handling, atomic bar export. 2.5.0 (2026-10-08): every level's touch odds "55%/70%" (within 90 min / by the RTH close, one law - lra.level_touch): key levels + hourly swings drawn with their odds, MenthorQ labels from the same file, a white box = a pick   // 2.4.1: the odds text from the model ("1h 50%  Exp 50%  CL 50%", nearest first)   // 2.4.0 (2026-10-07): touch odds on each MenthorQ level (1h / by expiry / by close)   // 2.3.0 (2026-10-07): the MenthorQ key levels (FlexLevels replaced)   // 2.2.3 (20:29): width default 50 (all profiles fit on the right). 2.2.1 (2026-10-05 17:55): Profile width default 80 px. 2.2.0 (2026-10-05): per-chart settings + per-market bar export (one DLL object serves every chart)
static const bool DP_PCT_HOVERS = false;   // (2.50.1) (Rassul 2026-11-02 15:22-15:27 CT "make sure there are no hoverovers" -> "yes") was true;   // (2.19.0) only the level % block has a hover (approved Option B); every other hover stays off
static const int  DP_PCT_W = 92;           // (2.19.0) px the % block adds to the Levels column ("100%  /  100%" bold 9 pt + pads)
static const bool DP_LINES = true;    // (2.29.0, Rassul 14:35-14:58 CT) LEVEL LINES across the chart, one badge centred on each line
                                       // (chips, price, odds, liquidity rank at the end), the Levels column becomes the LIQUIDITY column
static const bool DP_PSCR_BAND = true;     // (3.3.0) the PS / CR band
static const bool DP_XLINES = true;        // (2.53.0) dim level lines across the price area (key, volume, CR0 / PS0)
static const float DP_XLINE_FADE = 0.70f;
static const float DP_XLINE_KEY_FADE = 0.45f; static const int DP_XLINE_KEY_W = 2;   // (2.69.0, his "B") key levels: 55% of the colour, 2 px  // (2.53.0, Proposal A) 30% of the level colour over the dark ground, 1 px solid
static const bool DP_ZERO_DTE = false;   // (2.70.0, Rassul 13:53 CT "remeive the gamma levels") CR0 / PS0 not shown (2.44.0 had added them)
static const bool DP_GAMMA = false;   // (2.29.0, Rassul 14:40 "remove the gamma levels for now") MenthorQ levels + GEX rows not drawn
static const int  DP_LQ_W = 170;      // (2.29.0) the liquidity column width
static const int  DP_KEYS_W = 230;    // (2.33.0) the KEY LEVELS column (left edge) default width; wider when the docked HOD/LOD table is wider (ColumnBoard keysRange 120-460)
static const bool DP_LVC = true;      // (2.28.0) the combined Levels + Liquidity column (false = the 2.27.0 badges)
static const bool DP_BARS = false;     // (2.28.0, Rassul 13:38 "lets just get rid of it") the Dealer Profile bars are not drawn (true brings the column back)
static const int  DP_LVC_W = 420;      // (2.28.0) the column: rank 18 + liquidity 96 + chips + price + % block (ColumnBoard 1.4.0 Levels up to 460)
static const bool DP_HOVERS = false;   // (2.17.3, Rassul 23:37 CT) the hovers are off; true brings them back (the code is unchanged)
//   // 2.1.0 (2026-10-03): SPX / QQQ book tag (file 2.0 SRC row)
//   // 2.0.3 (2026-10-03): number boxes get an explicit width (NUMW) - 0 is the SDK default and still showed "T"
//   // 2.0.2 (2026-10-03, Rassul: "ng looks wierd", "euro also looks strange", font / clock show T): bars capped in height (NG / EU strikes are 100-300 px apart when zoomed in - each bar was a block), values on every visible bar, CL / NG dimmed (options data context only), stale age by date, number fields at the default width
//   // 2.0.1 (2026-10-02 19:12): the how-to text in the settings is gone   // 2.0.0 (2026-10-02, Rassul: "there is no way it is supposed to look like this"): one bar per strike = MenthorQ's net GEX ($ per 1-pt move), red short / green long, today's 0DTE part darker, the value on the bar - as MenthorQ draws it; the old synthetic gamma + running BUY/SELL nodes only for files without net GEX   // 1.5.0: option D pills - the % pill takes its node's colour, filled by size (HEAVY solid / BIG half / MODERATE faint / LIGHT outline), as the Reader's size chips   // 1.4.0: KEY / TGT / MAG tags, REACH in the status (mockup v26)   // 1.3.11: settings guide = (open) lists, no checkbox rows   // 1.3.10: whole-book banner off by default (Rassul 2026-09-30: "i dont think i need the top part")
//   // 1.3.4: cyan wall / lime fuel. 1.3.5: "4220  10  (9 to 17)", no whisker; delta keeps BUY / SELL
static const COLOR C_WALL2 = 0x0022D3EE;   // (2.9.0, approved mockup) WALL = cyan
static const COLOR C_FUEL2 = 0x00A3E635;   // (2.9.0, approved mockup) FUEL = lime
static const COLOR C_WALL  = 0x00E3C341;   // (1.3.9, Rassul 2026-09-30: "yellow and purple like Skylit") long gamma = YELLOW //   // long gamma: CYAN (1.3.4, Rassul 2026-09-30: "Cyan (wall) and Lime (fuel)")
static const COLOR C_FUEL  = 0x00AB47BC;   // short gamma = PURPLE (Skylit) //   // short gamma: LIME (delta keeps green buy / red sell)
static const COLOR C_BUY   = 0x0022C55E;   // dealers buy
static const COLOR C_SELL  = 0x00EF4444;   // dealers sell
static const COLOR C_LQ_BID = 0x003B82F6;   // (2.65.2, Rassul 2026-11-13 10:32 "instead of green and red, use blue and orange for the lines instead because red and green are for the hourly trend steps") a liquidity line on the chart: bids = BLUE
static const COLOR C_LQ_ASK = 0x00F59E0B;   // ... offers = ORANGE (the column, the rings and the tags keep green / red)
static const COLOR C_WHISK = 0x00F8FAFC;   // arrival range
static const COLOR C_SNAP  = 0x00E5E7EB;   // snapshot outline
static const COLOR C_INK   = 0x00E5E7EB;
static const COLOR C_MUTED = 0x009CA3AF;
static const COLOR C_DARK  = 0x000B0F19;   // fills and text ON a coloured node only (never a line)
static const COLOR C_BANNERBG = 0x001C1305;

static COLOR fade(COLOR a, float t)   // toward the dark ground
{
    int ar = (a >> 16) & 0xFF, ag = (a >> 8) & 0xFF, ab = a & 0xFF;
    int br = (C_DARK >> 16) & 0xFF, bg = (C_DARK >> 8) & 0xFF, bb = C_DARK & 0xFF;
    ar = (int)(ar + (br - ar) * t); ag = (int)(ag + (bg - ag) * t); ab = (int)(ab + (bb - ab) * t);
    return (COLOR)(((COLOR)ar << 16) | ((COLOR)ag << 8) | (COLOR)ab);
}
// (2.65.0) text ON a node: dark ink when it sits on the node and the node is bright enough to carry it, white otherwise (text that starts
// in front of a short node is on the black chart)
static COLOR dpInkOn(COLOR node, bool onNode)
{
    const double lum = 0.299 * ((node >> 16) & 0xFF) + 0.587 * ((node >> 8) & 0xFF) + 0.114 * (node & 0xFF);
    return (onNode && lum >= 70.0) ? C_DARK : (COLOR)0x00FFFFFF;
}
// (2.65.0, Rassul 2026-11-11 08:10 / 10:10 CT "any liquidity associated with key levels, volume levels cr0 and ps0", "keep top 3 per side +
// liquidity near levels") the levels whose resting size always gets a row: key and volume levels (src 0, not a VWAP line) and CR0 / PS0
static int dpLevelLiqDir(const std::string&)
{
    return 2;   // (2.65.1, Rassul 11:02 CT "actually make + or - 1 ATR") every level: 1 ATR either side of it (TopBook levelLiq side 2)
}
// (2.68.0) a level row that ALSO names a MenthorQ level (PS / CR / HVL / GEX / CW / PW / 0DTE) next to a key / volume level = confluence
static bool dpMqConf(const std::string& names)
{
    int mq = 0, other = 0; std::string t;
    for (size_t i = 0; i <= names.size(); ++i) { const char c = i < names.size() ? names[i] : '/';
        if (c == '/' || c == '\xB7' || c == ' ' || c == ',') { if (!t.empty()) { std::string u; for (char x : t) u += (char)std::toupper((unsigned char)x);
                const bool isMq = u.compare(0, 2, "PS") == 0 || u.compare(0, 2, "CR") == 0 || u.compare(0, 3, "HVL") == 0 || u.compare(0, 3, "GEX") == 0 || u.compare(0, 2, "CW") == 0 || u.compare(0, 2, "PW") == 0 || u.compare(0, 4, "0DTE") == 0;
                if (isMq) ++mq; else ++other; } t.clear(); }
        else t += c; }
    return mq > 0 && other > 0;
}
static bool dpLevelLiqName(const std::string& name, int src)
{
    std::string u; for (char c : name) if (std::isalnum((unsigned char)c)) u += (char)std::toupper((unsigned char)c);
    if (u.empty()) return false;
    if (u.find("CR0") != std::string::npos || u.find("PS0") != std::string::npos) return true;
    return src == 0 && u.find("VWAP") == std::string::npos;
}

// (2.70.0, Rassul 2026-11-24 13:53-14:0x CT) the Limit Profile's level list: no gamma, no volume levels (POC / VAH / VAL / HVN ...), no Asia, no
// prior-hour levels. A merged name ("ONL/LonLO", "Open/PhrH") keeps the parts that stay; "" = the row is not shown at all.
static std::string dpKeepLevel(const std::string& nm)
{
    std::string out, t; char sep = '/';
    for (size_t i = 0; i <= nm.size(); ++i) { const char c = i < nm.size() ? nm[i] : '/';
        if (c == '/' || c == '\xB7') { if (!t.empty()) { std::string u; for (char x : t) u += (char)std::toupper((unsigned char)x);
                const bool drop = llt::kindOf(t) == llt::GAMMA || (llt::kindOf(t) == llt::VOLUME && u != "DPOC" && u != "VAH" && u != "VAL" && !spc::isName(t))   // (3.2.0) the last session's
                    || u.compare(0, 4, "VWAP") == 0;   // (14:12 CT "keep it": PhrH / PhrL - the pre-open hour, fixed for the day - stay as full key levels)   // (14:01 CT "remove the vwap badge , since i have it drawn on the chart")   // (13:57 CT "keep certain levels faded like asia and open. dpoc") Asia / DPoc stay, faded
                if (!drop) { if (!out.empty()) out += sep; out += t; } }
            t.clear(); if (i < nm.size()) sep = c; }
        else t += c; }
    return out;
}
// (2.70.0, Rassul 13:57 CT "you can also keep certain levels faded like asia and open. dpoc. dont draw their lines") a FAINT level: its badge
// is drawn faded and it gets no line across the chart (nor liquidity stretches on one)
static bool dpFaint(const std::string& nm)
{
    std::string u; for (char x : nm) if (std::isalnum((unsigned char)x)) u += (char)std::toupper((unsigned char)x);
    return /* (2.72.0, 10:41 CT "also draw the line for asia high and low") Asia no longer faint */ u == "OPEN" || u == "DPOC" || u == "VAH" || u == "VAL";   // (14:07 CT "keep vah val also but fade them and they dont get a level drawn")
}
static bool dpSessPoc(const std::string& nm) { return spc::isName(nm); }   // (3.5.0) LnPoc / LnLPoc ... (SessPocs.h), with their line from the session's start
// was static bool dpSessPoc(const std::string& nm) { return nm == "VPoc" || nm == "LPoc"; }   // (3.2.0) the last finished session's: its own bright badge, no line across the chart (the session chart draws it)
static bool dpRowFaint(const lvc::Row& R) { if (R.chips.empty()) return false; for (const lvc::Chip& C : R.chips) if (!dpFaint(C.text)) return false; return true; }
static const float DP_FAINT_FADE = 0.55f;
struct PIdx { int market, width, labels, banner, legend, snap, whisk, fadefar, font, clock, keyPill, keyNode, keyHow, inds, levelsW, badgeFont, liqBadge, levelPct; };
static PIdx PX;
// (2.11.0) width = the DEALER column (40-250, default 80), levelsW = the LEVELS column (30-150, 40), badgeFont = the level badges (9 pt),
// labels = "Show buy / sell text in node" (the B / S hedge text inside each node); (11:39 CT) levelsW default 78 and liqBadge =
// "Liquidity in badge" (the resting contracts at each level beside its name, "HL 900" on a green / red block at the market's 2.5x)
struct Settings { int market = 0, width = 80, font = 10, clock = 0, levelsW = 78, badgeFont = 9; bool liqBadge = true, levelPct = true, labels = true, banner = false, legend = true, snap = true, whisk = true, fadefar = true;
                  bool qm = true; double qmReach = 1.0; COLOR qmBid = 0x0022C55E, qmAsk = 0x00EF4444, qmWarn = 0x00FACC15;   // (2.20.0) the queue meter
                  std::string inds = "cob_bull,cob_bear"; };   // (1.5.0) his custom indicators copied into the bar file

static bool dpFinite(float v) { return dpaudit::finite(v); }
static bool dpFinite(double v) { return dpaudit::finite(v); }

// DealerLogic is also consumed by DealerRead, so keep this Profile-specific boundary check here
// until the shared-header owner can make parsing validation consistent for every consumer.
static void dpSanitizeDealerData(dl::Data& d)
{
    if (!dpFinite(d.asofSo)) d.asofSo = -1;
    if (!dpFinite(d.srcRatio)) d.srcRatio = 1.0f;
    if (!dpFinite(d.book)) { d.book = 0; d.hasBook = false; }
    if (!dpFinite(d.px) || !dpFinite(d.em) || d.px <= 0 || d.em <= 0) d.hasPrice = false;
    std::vector<dl::Node> clean;
    clean.reserve(d.nodes.size());
    for (size_t i = 0; i < d.nodes.size(); ++i) {
        const dl::Node& n = d.nodes[i];
        if (dpFinite(n.k) && dpFinite(n.g) && dpFinite(n.lo) && dpFinite(n.hi) && dpFinite(n.snap) && dpFinite(n.d) &&
            dpFinite(n.gp) && dpFinite(n.dp) && dpFinite(n.usd) && dpFinite(n.usd0)) clean.push_back(n);
    }
    d.nodes.swap(clean);
    std::vector<dl::Data::Tag> cleanTags;
    cleanTags.reserve(d.tags.size());
    for (size_t i = 0; i < d.tags.size(); ++i) if (dpFinite(d.tags[i].k)) cleanTags.push_back(d.tags[i]);
    d.tags.swap(cleanTags);
}

// std::rename does not replace an existing target on MSVC. MoveFileEx preserves the last
// complete bar export if a reader has the target open or replacement otherwise fails.
static bool dpReplaceFile(const std::string& tmp, const std::string& path)
{
#ifdef _WIN32
    return MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return std::rename(tmp.c_str(), path.c_str()) == 0;
#endif
}

static void dpNormalizeSettings(Settings& s)
{
    if (s.market < 0 || s.market > 7) s.market = 0;
    s.width = cb::cleanWidth(cb::DEALER, s.width);              // (2.11.0) the Dealer column: 40-250, else the default 80
    s.levelsW = cb::cleanWidth(cb::LEVELS, s.levelsW);          // (2.11.0) the Levels column: 30-150, else 40
    s.badgeFont = dcol::cleanBadgeFont(s.badgeFont);
    if (s.font < 10) s.font = 10;               // (2.9.0) every text 10 pt or larger
    if (s.font > 24) s.font = 24;
    if (s.clock < -720 || s.clock > 720) s.clock = 0;
    if (s.inds.size() > 160) s.inds.resize(160);
}

// Unknown future rows remain forward-compatible, but a malformed row in the
// declared Dealer grammar rejects the whole changed snapshot rather than
// replacing the prior complete display with a torn prefix.
static bool dpKnownDealerRow(const std::string& line)
{
    size_t p = line.find('|'); std::string k = line.substr(0, p);
    return k == "VERSION" || k == "MARKET" || k == "SYMBOL" || k == "SRC" || k == "ASOF" || k == "LIVE" || k == "PRICE" || k == "BOOK" ||
           k == "NODE" || k == "LEVEL" || k == "WALLHDR" || k == "FUELHDR" || k == "NAMES" || k == "NOWALL" || k == "XROW" || k == "ANOW" ||
           k == "ABIAS" || k == "ASCN" || k == "WALLROW" || k == "FUELROW" || k == "TRADE" || k == "FLAG" || k == "DO" || k == "TRIG" ||
           k == "BOOKLINE" || k == "NEXT" || k == "ADEAL" || k == "AMAG" || k == "KEYLVL" || k == "CHK" || k == "VERDICT" || k == "STOPTGT" ||
           k == "TAG" || k == "LEARN" || k == "VERDICT2" || k == "VOTE" || k == "DLINE" || k == "PLAN" || k == "BOOKCHK" || k == "SUMMARY" ||
           k == "FSUM" || k == "FWIN" || k == "GSTR" || k == "SIG" || k == "LSIG" || k == "FERR" || k == "TURN" || k == "RD" || k == "RMODE" ||
           k == "TR" || k == "TERR" || k == "STAGE" || k == "STG" || k == "SSUM" || k == "SR";
}

using dpaudit::LblBox;                 // (2.7.3) a drawn label box (2.7.4: DealerProfileAuditLogic.h, tested)
class DealerProfile : public cppExtension {
public:
    SS_SAFE_DIALOG(DealerProfile, "DealerProfile")   // (SettingsGuard 1.1.0) every window call guarded + logged; a chart-less copy opens filled
    DealerProfile();
    virtual int parmsLoadBody(void);
    virtual int parmsApplyBody(void);
    virtual int parmsUpdtBody(unsigned int iParmNumber);
    virtual int done(void);
    virtual int destroy(void);
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* e);
    virtual int calc(int iStartBar);   // (2.11.0) the chart margin is set here / in preCalc (IRT accepts it in pre-calc and Apply calls)
    virtual int preCalc(void);

    Settings cfg;
    // (2.11.0) the right-side columns of THIS chart (kept in the host state like every other cache)
    struct ColsState {
        cb::Peers peers; cb::UnitProbe probe; cb::MarginCtl mctl; cb::Layout lay;
        std::string sym, chart; long spb = 0; bool published = false;
        int needPx = 0, ppb = 0, marginRead = -1, marginAsked = -1, setOk = 0, setFail = 0, gapSeen = -1; int marginNeed = -1; long long marginFailMs = -1;   // (3.1.0) the need it was asked for; the last refusal
        int badgesShown = 0, badgesDropped = 0, nodeTexts = 0, nodeTextsHidden = 0, nodesTiny = 0;
        double vwapPx = 0; int vwapBadges = 0, keysFiltered = 0, ttHeldClipped = 0, zeroDte = 0, lqGapMax = 0, heldNamed = 0, rankByName = 0, rankHeld = 0, gradeHeld = 0, heldSkipped = 0;   // (2.34.0)
        long long liqLastMs = -1, lpMedMs = -1; std::string liqLastBody, liqWhy = "not yet"; int liqWrites = 0, liqRows = 0; double lpMedB = 0, lpMedA = 0;   // (2.36.0) <MKT>-liqlevels.csv
        bool wpocSeen = false; double wpocPx = 0;   // (2.38.0) the Wave POC badge (2.39.0: no longer read)
        std::string weeklyText;   // (2.39.0) the weekly POC marker drawn last (tests)
        int lqBarW = 0, lqLotW = 0, lqTagLane = 0;   // (2.39.0) the liquidity column's bar room / amount reserve / tag lane this draw (status, tests)
        struct King { double px = 0; long long lots = 0; bool bid = false; double x = 0; long long since = 0; }; std::vector<King> kings; int kingsOn = 0, kingsEdge = 0;   // (2.38.0)
        bool gNative = false; int gShown = 0, gSingle = 0, gS20 = 0, gReal = 0; long long gBook = 0; std::vector<sb::Fact> gHold; long long gHoldSlot = -1; int gHeld = 0, gNodes = 0, gBadges = 0, gLevelRows = 0, gDarkInk = 0; std::string oprLast, lvrLast, lcrLast, pflLast; long long pflMs = -100000; int pflN = 0; char kingMark = 0; int kingRanksDropped = 0, kingMarkDrawn = 0, kingLines = 0, kingFails = 0;   /* (2.67.0) the one king: its mark now, ranked rows not shown, marks drawn, record lines / failed appends */   /* (2.65.0) level liquidity rows, lot texts in dark ink */ std::shared_ptr<lpf::Feed> lf; std::string lfText = "off"; long long lfEvents = 0; bool lfUsed = false;   /* (2.63.0) the own order feed (one per chart, alive for the chart's life) */ struct GSeg { long long key = 0, t0 = 0, t1 = 0; bool bid = true; std::string name; double px = 0; long long lots = 0, logged = 0; int pct = 0; long long node = 0; bool conf = false; };   /* (2.68.0) node = the node's price (ticks) when the stretch started; conf = the row also names a MenthorQ level */ llq::Tracker ll; std::string llSess; long long llEvalMs = -2, llLastBar = 0, llPubS = 0; std::string llPubBody; int llRecLines = 0, llRecFails = 0, llPubWrites = 0, llPubFails = 0, llMarksDrawn = 0, llEndsDrawn = 0;   /* (2.68.0) LevelLiq.h */ lqz::Engine lqz; gxc::Engine gx; long long gxStamp = -2; int gxDrawn = 0; /* (2.79.0) the GEX column */ gxc::Engine vx; int vxDrawn = 0, vxReads = 0, vxNodes = 0, vxNodesAll = 0; std::string vxWhy = "no read yet"; int ovDrawnT = 0, ovDrawnA = 0, ovRecLines = 0, ovRecFails = 0; long long ovRecId = -1; lmc::Counts lm; long long lmPassUs = 0, lmPassMaxUs = 0, lmPasses = 0; int lmDrawnA = 0, lmDrawnT = 0; long long ovCacheStamp = -9, ovCacheExt = -9; ovl::Col ovT, ovA; /* (2.85.0) the limit counts + the options columns cached per file / Rly */ lmc::Snap chgOpen; lmc::Chg chgLast; std::vector<lmc::Chg> chgHist; long long chgBarT = -1, pbRecT = -1; int chgBars = 0, pbDrawn = 0, pbRec = 0, pbRecFails = 0, psDrawn = 0; std::string pbWhy = "not drawn yet", pbLast; /* (2.86.0) Lmt change snapshots + the read boxes */ std::string ovWhy = "not drawn yet"; /* (2.84.0) the options-volume columns */ /* (2.82.0) the last Vol read, for the status file */ /* (2.81.0) the Vol column: the same engine over the volume at price (this session; + the prior one when a range is thin) */ std::string lqzId; long long lqzLastBar = 0, lqzParamMs = -100000, lqzCtxMs = -1; double lqzTick = 0; int lqzRec = 0, lqzRecFails = 0, lqzDrawn = 0, lqzParams = 0; std::string lqzCtxText = "none";   /* (2.73.0) LiqZoneLogic.h */ int gSegLines = 0, gSegFails = 0;   /* (2.61.0) name / px / most lots / pct + the last recorded t1 */ std::vector<GSeg> gSegs; int gSegDrawn = 0;   /* (2.60.0) bright stretches of a level line: level tick key, CT seconds */ std::map<long long, std::pair<long long, long long> > gSince;   /* (2.59.0) the held minute, node counts, first / last seen per node */   // (2.54.0) the native top book (kind G from lsBookFlow)
        bool lpProto = false, kOn = true, rkHide = false, kingMatched = false; long long lpTracked = 0; int lpCover = -1, lpKings = 0;   // (2.52.2) lsLiquidityProfile 0.73 king / warm-up (B codes 3 / 9)
        double rankReachPx = 0; lrk::History rankHist; int histWrites = 0, histFails = 0, histLines = 0; std::string histMkt;   // (2.37.0) 0.25 ATR rank reach + the rank-change history file
        long nbSeen = -1; long long nbChgMs = 0;   // (2.87.0) the bar count last seen and when it changed (a banner written since then is still current)
        COLOR keysBg = 0;   // (2.36.1) the Key Levels column ground colour drawn (= getBackgroundColor)
        int xlines = 0, xlinesVwap = 0, xlinesHtf = 0, xlinesRs = 0; std::string htfLine; int htfAdded = 0;   // (2.66.0) the 3-hour S / R: rows without their own dim line, the status line, levels added / joined   // (2.53.0) dim level lines drawn / VWAP rows skipped
        long acN = -1; long long acLastT = -1, acStamp = -2; int acClock = -99999, acIdx = -1; long long acScans = 0; std::string acPath;   // (2.64.0) alignContract: the candle at the dealer file's minute, looked for once per candle / file
        int keysOut = 0, keysCapped = 0, keysBot = 0, keysEdgeRow = 0; std::string keysEdgeUp, keysEdgeDn;   // (2.52.3) the band plan
        brw::Reader book; bool bookOn = false; std::string bookWhy; lln::Reader sessF; std::vector<spc::Pk> sess; std::string sessWhy; int sessLines = 0;   /* (3.5.0) */   // (3.2.0) the exchange's orders
        std::string pcbLast, pcbKey, bandText; long long pcbMs = -100000; int bandsDrawn = 0; int lqBars = 0, lqMore = 0;   /* (3.7.0) the liquidity profile's bars kept clear, the margin it wants */   // (3.3.0) the PS / CR band: its post, the status text, pieces drawn on the chart
        lvp::Rest rest; std::string lvpLiqWhy; bool lvpNoGrid = false; int lvpLiq = 0, lvpLiqHid = 0, lvpLiqOwn = 0; double lvpLiqNorm = 0; long long lvpLiqMax = 0;   // (3.0.0)
        int keysW = 0, keysL = 0, keysTop = 0, keysMoved = 0, keysOddsCut = 0, keysRankChips = 0, keysNameCut = 0; bool keysDocked = false, keysPosted = false; std::string keysSym, keysChart; long keysSpb = 0;   // (2.33.0) the Key Levels column
        long long firstMs = -1;
        dcol::LiqLevels liqL; long long liqLStamp = -2, liqLChecked = -1; std::string liqLWhy;   // (11:39 CT) the per-level liquidity file
        bool qFromBoard = false; bool bookMode = false, bInit = false, keysCleared = false; t10::Board bBoard; int bNodes = 0, bExtras = 0, bTop = 0; long long bKing = 0; int qShown = 0, vPosted = 0;   /* (2.40.0) whole-book mode */ t10::Board top10; t10::Board zBid, zAsk; bool zInit = false; int zCands = 0, zShownB = 0, zShownA = 0; bool zMode = false; lfd::Tracker fadeT; std::string fadeMkt; int qBoard = 0, qOff = 0, qQuoting = 0, qMovedMarks = 0, qKingOff = 0;   // (2.31.0) the steady top 10   // (2.30.0) the liquidity top 10 from SignalBoard 'B'; levels posted as 'V'
        lpct::Table lpT; long long lpStamp = -2, lpChecked = -1; std::string lpWhy = "not read yet", lpMkt; int lpShown = 0, lpGreen = 0, lpNoRow = 0, lpNoRoom = 0;   // (2.19.0) the level % file
        qm::File qmF; long long qmStamp = -2, qmChecked = -1, qmMtime = 0; std::string qmMkt; int qmOnBadge = 0, qmAlone = 0, qmFar = 0, qmInactive = 0, qmNoRoom = 0;   // (2.20.0) the queue meter file
        std::vector<lvc::Order> lmtO; long long lmtStamp = -2, lmtChecked = -1; std::string lmtWhy = "not read yet"; int lvcRows = 0, lvcLiq = 0, lvcMerged = 0, lvcGex = 0, lvcChipsCut = 0; int kolShown = 0, kolPs = 0, kolCr = 0, kolVoi = 0, kolLevels = 0, kolNoRoom = 0, kolNarrow = 0; std::string kolWhy = "not run yet";
        bool lvpOn = false; int lvpLvR = 0, lvpLvRhid = 0 /* (3.6.0) */, lvpRows = 0, lvpText = 0, lvpPs = 0, lvpCr = 0, lvpVoi = 0, lvpMoi = 0, lvpMv = 0, lvpMg = 0, lvpHidden = 0, lvpMoved = 0, lvpCut = 0, lvpGap = 0; std::string lvpWhy = "not run yet";   /* (2.98.0) the Levels Profile */
        double kolPs0 = std::nan(""), kolCr0 = std::nan(""); std::string kolKey, kolWalls;   /* (2.99.0) the last PS / CR strikes picked (no flicker), their chart symbol, the status words */ ebd::Out eb; int ebFacts = -1, ebDrawn = 0, ebBook = 0, ebAdded = 0; ebd::Par ebPar, ebSnap; bool ebParInit = false; long long ebParRead = 0, ebSnapTd = 0;   // (2.57.0) nightly params + the snapshot for the current label   /* (2.56.0) */   // (2.28.0)
        std::map<std::string, dcol::HLState> hl; int hlOn = 0, liqBlocks = 0;                   // HL hysteresis per level
        dpaudit::WriteGate gateOld, gateMkt;                                                     // (2.17.0) this chart's status writes (was one static for every chart)
        bool mstPosted = false; std::string mstSym, mstChart; long mstSpb = 0;                   // (2.17.0) the Market State entry of this chart
        long long mstBar = -1, mstMs = -1; std::string mstSig; std::map<std::string, std::string> mstKv; std::shared_ptr<sa::Hook> self;
        // (2.32.0) the touch tags latched for SHOWN levels (key "bar|tick|side"), persisted per market / seconds per bar; this draw's counts
        struct TTag { long long bar = 0; double px = 0; int side = 0, tag = 0, vote = 0, outcome = 0; long long outSec = 0; bool rebuilt = false; };   // (2.38.0) rebuilt = R? (live only)
        std::map<std::string, TTag> ttags; std::string ttFile; bool ttDirty = false; long long ttSaveMs = -100000; std::string ttWhy = "no S producer";
        int ttLatched = 0, ttTagsDrawn = 0, ttTagOnly = 0, ttHeld = 0, ttHeldText = 0, ttHeldNoRoom = 0, qOutReach = 0; double qReachPx = 0;
        // (2.43.0) the real-liquidity grades from lsLiquidityProfile 0.71.0 (SignalBoard S codes 30 testing / 31 decided / 32 HELD)
        struct GradeF { long long bar = 0; double lo = 0, hi = 0, val = 0; int side = 0, code = 0, proven = 0; };
        std::vector<GradeF> grades;
        std::map<std::pair<long long, int>, std::pair<int, long long> > gradeAtTouch;
        std::map<long long, std::pair<GradeF, long long> > gradeHold;   // (2.50.0) node tick -> (last grade seen on it, ms): held 10 s (no flicker)
        std::map<long long, std::pair<std::pair<int, bool>, long long> > rankHold;   // (2.50.0) level tick -> ((rank, bid), ms): held 10 s   // (2.45.0) (touch s, side) -> (rank, lots) frozen at the touch, for the HELD word
        int gradeTags = 0, gradeTesting = 0, heldLines = 0, heldWords = 0;
    };
    ColsState cs;
    ss::Snap dsnap_;                                                    // (2.11.0) the dialog's values when it opened (2.17.1: SettingsSpec.h)
    std::vector<std::pair<std::string, ss::Store> > stores_;            // (2.17.1) per market (files keyed by market: safe across charts)
    ss::Store& settingsStore(const std::string& mkt);
    void columns(const RCT& pane, short axisR, bool hasDealer);         // this draw's layout + the board
    void applyMargin();                                                 // calc / preCalc / Apply: the right margin
    void unpublishCols();
    long long nowMsC();
    // (2.9.0) the file 2.4 rows the Profile alone reads, the hover state and this draw's hover targets
    std::vector<dpaudit::NodeX> nx; dpaudit::BookAsOf bookAt; ovl::Hist ovh; std::string mqState = "ok";   /* (2.84.0) the options-volume rows (2.85.0 + the MenthorQ sign-in state) */
    kol::Grid kog;   /* (2.97.0) the newest grid's strikes, volume, puts and open interest for the Key Levels PS / CR line */
    struct HoverT { short l = 0, t = 0, r = 0, b = 0; std::string key; dpaudit::Hover h; bool pct = false, qm = false; };   // (2.20.0) qm = a queue meter badge (its hover stays on)   // (2.19.0) pct = the level % block (its hover stays on)
    std::vector<HoverT> hovT;                       // this draw's targets (kept in the host state for mouse())
    bool msHas = false; long msBar = -1; float msPrice = 0; short msH = 0, msV = 0; std::string hovKey;
    std::vector<void*> hovWnds;
    bool hvlFound = false; float hvlChartPx = 0;    // this draw's HVL (from the MenthorQ levels) for the regime tags
    std::vector<double> keyPx;                      // this draw's key-level prices (chart scale): G2-G10 show only on one
    bool hitTarget(const HoverT& T) ;
    const HoverT* hovered();
    void drawHover(const HoverT& T, const Settings& S);
    // (2.7.4) this draw's level badges: every level LINE is drawn first, then the badges (MenthorQ first, then key levels), so no
    // line crosses a badge; each badge keeps clear of the price bars, the other badges and the profile columns
    struct LSeg { std::string s; bool bold; COLOR c; };
    struct PendLbl { short y; COLOR border; std::vector<LSeg> seg; std::string key;   // (2.8.1) key = the level, for its sticky x
                     std::string name0, priceTxt, odds, liq; COLOR col = 0; bool pick = false, above = false, stale = false, hvl = false;   // (2.11.0) the badge + its hover
                     bool haveLiq = false, bid = false, hl = false; long long lots = 0; double bx = -1; double px = NAN; int src = 0; };   // (2.28.0) src 0 = key / volume level, 1 = MenthorQ, 2 = big unnamed gamma strike   // (2.19.0) px = the level price (chart scale) for its % side   // (11:39 CT) the liquidity block
    void loadLiqLevels();
    void loadLevelPct();                         // (2.19.0) lsFlexLevels\LRA-LevelBadges-<MKT>.csv, stamp-checked at most once a second
    void loadQueue();                            // (2.20.0) lsFlexLevels\LRA-QueueMeter-<MKT>.csv, stamp-checked at most every 500 ms
    const qm::FileT* queueAt(double chartPx, const Settings& S, bool& used);   // the live test whose zone holds this price (within the reach)
    bool drawMeter(const qm::FileT& T, const std::string& name, short l, short r, int t, int b, int yc, const Settings& S, const std::string& key, const std::string& pxTxt);
    bool levelLiq(PendLbl& P, double chartPx);   // fills the block; true = HL (the level line is drawn 3 px)
    std::vector<PendLbl> pend;
    void flushLabels(const Settings& S);
    void postLevels(const std::vector<lvc::Row>& rows, const std::vector<size_t>& shown, const std::vector<lvc::In>& in, double lastPx);   // (2.30.0)
    void flushLines(const Settings& S);
    void ttUpdate(const std::vector<std::pair<double, int> >& shown, double tick);   // (2.32.0) latch / update the touch tags from SignalBoard S
    void levelLiqStep(ColsState& cs, const std::string& mkt, double tick, long long nowS, long nb, double a1);
    void liqZoneStep(ColsState& cs, lpf::Feed& F, const std::string& mkt, double tick, long long nowF, long nb);
    void volNodes(const std::string& m, double tick, std::vector<gxc::Strike>& sess, std::vector<gxc::Strike>& withPrior);
    std::vector<gxc::Strike> volRly(const std::string& m, double tick, const gxc::Ctx& g, std::string& why);   // (2.82.0) the Vol entry: a 1-tick profile of the Rly's own candles   // (2.81.0) the Vol column's nodes   // (2.73.0) the ENT / EXIT zones, every 5 s   // (2.68.0) LevelLiq.h once a second
    long long ctNowSec();                                                             // (2.32.0) Central wall-clock seconds now (fr::ctAbs)         // (2.29.0) level lines + centred badges + the liquidity column        // (2.28.0) the combined Levels + Liquidity column
    void loadLmt();                              // (2.28.0) lsFlexLevels\LRA-LmtLevels-<MKT>-<spb>.txt (lsLiquidityProfile 0.60.0)
    double atr14();                              // (2.28.0) the chart's 14-candle ATR (the row merge tolerance)
    struct OffLvl { bool have = false; std::string name; double px = 0, dist = 0; std::vector<std::pair<std::string, double> > also; };   // (3.7.2) also: the other levels behind the panel's header, the nearest first
    OffLvl offUp, offDn; double lastPxLv = 0;  // (2.28.0) the nearest level above / below the screen, this draw
    OffLvl offWk;   // (2.39.0) the WEEKLY POC off screen: always its own marker "Weekly POC 7,690.00  (-42.0)" at the column's top / bottom edge
    short rightEdge(const RCT& pane);
    dl::Data D;
    std::string mkt, root;
    float off;
    int lastBar;
    long long loadedStamp = -2; std::string loadedPath;   // (1.3.7) re-read the file only when it changed
    struct Exp { long n = 0; float c = 0; time_t t = 0; };
    std::map<std::string, Exp> expBy;                        // (2.2.0) the chart-bar export throttle, per market
    void exportBars();

    bool dialogReady();
    void syncSettings(bool fromDialog = false);
    // (2.2.7, Rassul 23:33-23:34 "KEY and MAGNET cross over into the delta profile column ... keep them in the dealer profile
    // column") the KEY / TGT / MAG chips stay, drawn INSIDE the 70 px the Profile reserves left of its bars (REACH), never past it.
    // KEY carries the strike's 1-hour GEX change (KEY +18%).
    void drawKeyPct(float k, float step, short anchor, short y, const Settings& S)
    {
        if (true) return;   // (2.11.0) the chips sat left of the Dealer column (in the Delta column); the strike's tags are in its hover
        for (size_t j = 0; j < D.tags.size(); j++) {
            const dl::Data::Tag& T = D.tags[j];
            if (std::fabs(T.k - k) > step * 0.5f) continue;
            int fsz = S.font - 1; if (fsz < 7) fsz = 7;
            std::string txt = T.text;
            int tw = textW(txt.c_str(), fsz, true) + 8;
            while (tw > 62 && txt.size() > 3) { txt = txt.substr(0, txt.size() - 1); tw = textW(txt.c_str(), fsz, true) + 8; }   // never wider than the reserve
            COLOR bg = T.col == 'A' ? 0x00C084FC : T.col == 'B' ? C_WALL : T.col == 'G' ? C_BUY : T.col == 'C' ? 0x0022D3EE : C_INK;
            short ch = (short)(fsz + 5);
            short x2 = (short)(anchor - S.width - 36);                  // (2.2.8) clear of the bar values (e.g. 5.4M) left of a full bar
            box((short)(x2 - tw), (short)(y - ch / 2), x2, (short)(y + ch / 2), bg);
            textLJ((short)(x2 - tw + 4), y, txt.c_str(), C_DARK, fsz, true);
        }
    }
    std::string chartKey(); std::string savedKey; long long savedStamp = -2;
    void fillDialog();
    void load();
    void alignContract();
    void staleBadge();
    fr::Verdict gridVerdict(int clockOff, double& ageMin);           // (2.17.0) the grid's age + its verdict (Fresh.h)
    void postMst();                                                  // (2.17.0) the Market State, SRC GEX
    void clearMst();
    void srcTag();
    void writeStatus(const char* what);
    short yOf(float price);
    void box(short l, short t, short r, short b, COLOR c);
    void glass(int l, int t, int r, int b, COLOR c);   // (3.3.0)
    bool muteDraw = false;   // (2.71.0) set (MuteGuard) only while the hidden Liquidity column is "drawn": its math / facts run, nothing is painted
    struct MuteGuard { bool& f; bool old; MuteGuard(bool& x, bool on) : f(x), old(x) { f = on; } ~MuteGuard() { f = old; } };
    void dashRect(short l, short t, short r, short b, COLOR c);
    void line(short x1, short y1, short x2, short y2, COLOR c, int w);
    void textRJ(short rightX, short y, const char* s, COLOR col, int sz, bool bold);
    void textLJ(short leftX, short y, const char* s, COLOR col, int sz, bool bold);
    void textC(short centerX, short y, const char* s, COLOR col, int sz, bool bold);   // (2.52.1) centred on centerX by IRT itself
    int  textW(const char* s, int sz, bool bold);
    void outline(short l, short t, short r, short b);
    // (2.3.0, Rassul 2026-10-06 21:02 "irt ... pauses every few minutes ... i think its because of flexlevels ... replace with
    // dealerprofile giving the levels"; 2026-10-07 the bridge log: FlexLevels' Remote File check hits the bridge every 61-86 s,
    // HEAD then GET, up to 11 s apart - his "slightly over a minute" pause) the MenthorQ key levels drawn HERE from the local
    // MenthorQLevels.csv the bridge already writes: no HTTP, re-read only when the file changes. Remove lsFlexLevels from the charts.
    struct MQL { float px = 0; std::string label; COLOR col = 0; int w = 1; };
    std::map<std::string, std::vector<MQL> > mql; long long mqlStamp = -2; time_t mqlChecked = 0;
    // (2.4.0) LRA-Touch-<MKT>.csv: TOUCH|code|price|P 1h|P by expiry|P by close|proven (lra.touch_prob, every 5 min)
    struct TP { float px = 0; std::string p1, pe, pc, txt; bool proven = false; };
    std::map<std::string, std::vector<TP> > tps; std::map<std::string, long long> tpStamp; std::map<std::string, time_t> tpChecked, tpAt;
    void loadTouch(const std::string& m);
    // (2.8.0) the Liquidity Profile's zones near price (LRA-LiqZones-<MKT>.csv) -> "Liq 977 (2.6x)" on every level badge
    std::vector<dpaudit::LiqZ> liqZ; long long liqStamp = -2; time_t liqChecked = 0; std::string liqWhy;
    std::map<long long, bool> liqShown;            // level (in 1/10000s of a point) -> it showed a tag last draw (hysteresis)
    struct LiqMem { dpaudit::LiqZ z; time_t seen = 0; };
    std::map<long long, LiqMem> liqMem;            // (2.8.1) the last tag per level, held 30 s through a dip / a refresh gap
    time_t liqGoodAt = 0;                          // (2.8.1) the last good read of the zones file
    int liqColRight = 0;                           // (2.8.6) the Liquidity Profile column's width on this market's chart (px)
    std::map<std::string, short> lblX;             // (2.8.1) each badge's x last draw (sticky placement)
    void loadLiq(const std::string& m);
    void addLiq(PendLbl& P, double chartPx);
    void loadMQLevels();
    void drawMQLevels(const Settings& S);
    // (2.5.0, Rassul 2026-10-08 07:16 "my expectation now is for the levels to [have] probabilities in their labels") LRA-Levels-<MKT>.csv
    // (lra.level_touch, every 5 min): LEVEL|code|name|price|family|P15|P30|P45|P60|P90|Pclose|validated|label|Pexp, PICK|code|price|window|P,
    // STATE|STALE|why. Prices are MenthorQ's (the chart draws them at price + off). Stale (> 20 min or STATE|STALE) = nothing shown.
    struct LV { float px = 0; std::string code, show, fam, label; bool pick = false; };
    std::map<std::string, std::vector<LV> > lvs; std::map<std::string, long long> lvStamp; std::map<std::string, time_t> lvChecked, lvAt;
    std::map<std::string, bool> lvStale;
    void loadLevels(const std::string& m);
    dpaudit::FeedStat feed; long long feedStamp = -2; time_t feedChecked = 0;   // (2.11.1) the bridge's feed diagnosis (one file for every chart)
    void loadFeed();
    const LV* levelAt(const std::string& m, float chartPx);
    double chartTick(const std::string& m);
    void drawKeyLevels(const Settings& S);
    void levelSpan(const RCT& pane, short& x0, short& x1);   // (2.13.0)
    // (2.7.0) the native key levels, cached per market: recomputed when the chart gets a new bar (at most every 10 s)
    // (2.7.2) the cache is per chart: copied in/out of the host State like every other cache (loadHostState / saveHostState)
    // (2.18.0) + the volume-at-price of every closed bar (the DPoc / VAH / VAL / WPoc profiles), held by a shared pointer so the
    // per-draw host-state copy stays cheap; diag = what the profiles were built from (status file PROFILE line)
    struct VapCache { std::map<long long, std::vector<klv::Vap>> bars; std::map<long long, time_t> bad; };   // (2.18.1) bad = a bar IRT had no rows for: retried every 10 min, not every recompute
    struct KLC { long n = -1; long long lastT = 0; time_t at = 0; std::vector<klv::Merged> v; std::shared_ptr<VapCache> vap; klv::ProfDiag diag; int vapRead = 0, vapMissing = 0; std::string histDone; };   // (2.53.1) histDone = the session already in LRA-KeyLevels-<MKT>-hist.csv
    std::map<std::string, KLC> klc;
    const std::vector<klv::Merged>& nativeLevels(const std::string& m);
    std::string profileLine();   // (2.18.0) the PROFILE status line

    // cppExtension can be shared by host charts. These fields are the complete mutable
    // chart state, kept in the SDK's current-host storage rather than on the shared object.
    struct State {
        Settings cfg;
        dl::Data D;
        std::string mkt, root;
        float off = 0.0f;
        int lastBar = 0;
        long long loadedStamp = -2;
        std::string loadedPath;
        std::map<std::string, Exp> expBy;
        std::string savedKey;
        long long savedStamp = -2;
        std::map<std::string, std::vector<MQL> > mql;
        long long mqlStamp = -2;
        time_t mqlChecked = 0;
        std::map<std::string, std::vector<TP> > tps;
        std::map<std::string, long long> tpStamp;
        std::map<std::string, time_t> tpChecked, tpAt;
        std::map<std::string, std::vector<LV> > lvs;
        std::map<std::string, long long> lvStamp;
        std::map<std::string, time_t> lvChecked, lvAt;
        std::map<std::string, bool> lvStale;
        std::map<std::string, KLC> klc;   // (2.7.2, RA1009 regression audit) the native key-level cache is THIS chart's (was on the shared DLL object)
        std::vector<dpaudit::LiqZ> liqZ; long long liqStamp = -2; time_t liqChecked = 0; std::map<long long, bool> liqShown;   // (2.8.0)
        std::map<long long, LiqMem> liqMem; time_t liqGoodAt = 0; std::map<std::string, short> lblX; int liqColRight = 0;     // (2.8.1)
        std::vector<dpaudit::NodeX> nx; dpaudit::BookAsOf bookAt; ovl::Hist ovh; std::string mqState;                      // (2.9.0) (2.84.0 ovh, 2.85.0 mqState)
        kol::Grid kog;                                                                                                      // (2.97.0)
        std::vector<HoverT> hovT; bool msHas = false; long msBar = -1; float msPrice = 0; short msH = 0, msV = 0; std::string hovKey;
        std::vector<void*> hovWnds;
        ColsState cs;                                                                                                      // (2.11.0)
    };
    bool loadHostState(bool create = false);   // (2.81.0) only calc / preCalc create the per-chart state (IRT does not keep a pointer set in draw)
    HostSlot<State> slot_;
    void saveHostState();
    void clearWorkingState();
};

int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::calc(int)     { return RTX_OK; }
int cppExtension::done(void)    { return RTX_OK; }
int cppExtension::destroy(void) { return RTX_OK; }

DealerProfile::DealerProfile() : cppExtension() { off = 0.0f; lastBar = 0; }

// (3.7.0) the bars of the liquidity profile left of this panel (lsLiquidityColumn 1.23.0, LRA_LQF_ "<ms>|<left>|<right>|<left>,<top>,<bottom>;..."): each with its ratio. No age limit: the post is cleared when nothing is drawn
static std::vector<bdk::Box> dpLqBars(const std::string& sym, long spb, const std::string& chart) {
    std::vector<bdk::Box> o; std::string v; if (sym.empty() || !bb::bbGet(bb::key("LRA_LQF_", sym, spb, chart), v) || v.empty() || v.size() > 6000) return o;
    const std::vector<std::string> f = bb::split(v, '|', 5); long long ms = 0, l = 0, r = 0; if (f.size() != 4 || !bb::num(f[0], ms) || !bb::num(f[1], l) || !bb::num(f[2], r) || r <= l || l < -32000 || r > 32000) return o;
    for (const std::string& q : bb::split(f[3], ';', 400)) { const std::vector<std::string> g = bb::split(q, ',', 4); long long a = 0, t = 0, b = 0; if (g.size() != 3 || !bb::num(g[0], a) || !bb::num(g[1], t) || !bb::num(g[2], b) || a >= r || b <= t || a < -32000 || t < -32000 || b > 32000) return std::vector<bdk::Box>(); o.push_back(bdk::mk((int)a, (int)t, (int)r, (int)b)); }
    return o; }
static long long dpLqMore(const std::string& sym, long spb, const std::string& chart) {   // LRA_LQM_ "<ms>|<px>": the right margin it wants over this panel's own
    std::string v; long long ms = 0, px = 0; if (sym.empty() || !bb::bbGet(bb::key("LRA_LQM_", sym, spb, chart), v)) return 0; const std::vector<std::string> f = bb::split(v, '|', 3);
    return f.size() == 2 && bb::num(f[0], ms) && bb::num(f[1], px) && px > 0 && px <= 200 ? px : 0; }
void DealerProfile::clearWorkingState()
{
    cfg = Settings(); D = dl::Data(); mkt.clear(); root.clear(); off = 0.0f; lastBar = 0;
    loadedStamp = -2; loadedPath.clear(); expBy.clear(); savedKey.clear(); savedStamp = -2;
    mql.clear(); mqlStamp = -2; mqlChecked = 0; tps.clear(); tpStamp.clear(); tpChecked.clear(); tpAt.clear();
    lvs.clear(); lvStamp.clear(); lvChecked.clear(); lvAt.clear(); lvStale.clear(); klc.clear();
    liqZ.clear(); liqStamp = -2; liqChecked = 0; liqShown.clear(); liqMem.clear(); liqGoodAt = 0; lblX.clear(); liqColRight = 0;
    nx.clear(); ovh.clear(); kog = kol::Grid(); mqState = "ok"; bookAt = dpaudit::BookAsOf(); hovT.clear(); msHas = false; msBar = -1; msPrice = 0; msH = msV = 0; hovKey.clear(); hovWnds.clear();
    hvlFound = false; hvlChartPx = 0; keyPx.clear(); cs = ColsState();
}

bool DealerProfile::loadHostState(bool create)
{
    State* s = slot_.get(this, create);
    if (!s) { clearWorkingState(); return false; }
    cfg = s->cfg; D = s->D; mkt = s->mkt; root = s->root; off = s->off; lastBar = s->lastBar;
    loadedStamp = s->loadedStamp; loadedPath = s->loadedPath; expBy = s->expBy; savedKey = s->savedKey; savedStamp = s->savedStamp;
    mql = s->mql; mqlStamp = s->mqlStamp; mqlChecked = s->mqlChecked; tps = s->tps; tpStamp = s->tpStamp;
    tpChecked = s->tpChecked; tpAt = s->tpAt; lvs = s->lvs; lvStamp = s->lvStamp; lvChecked = s->lvChecked;
    lvAt = s->lvAt; lvStale = s->lvStale; klc = s->klc;
    liqZ = s->liqZ; liqStamp = s->liqStamp; liqChecked = s->liqChecked; liqShown = s->liqShown;
    liqMem = s->liqMem; liqGoodAt = s->liqGoodAt; lblX = s->lblX; liqColRight = s->liqColRight;
    nx = s->nx; ovh = s->ovh; kog = s->kog; mqState = s->mqState; bookAt = s->bookAt; hovT = s->hovT; msHas = s->msHas; msBar = s->msBar; msPrice = s->msPrice; msH = s->msH; msV = s->msV;
    hovKey = s->hovKey; hovWnds = s->hovWnds; cs = s->cs;
    return true;
}

void DealerProfile::saveHostState()
{
    State* s = slot_.get(this, false);
    if (!s) return;
    s->cfg = cfg; s->D = D; s->mkt = mkt; s->root = root; s->off = off; s->lastBar = lastBar;
    s->loadedStamp = loadedStamp; s->loadedPath = loadedPath; s->expBy = expBy; s->savedKey = savedKey; s->savedStamp = savedStamp;
    s->mql = mql; s->mqlStamp = mqlStamp; s->mqlChecked = mqlChecked; s->tps = tps; s->tpStamp = tpStamp;
    s->tpChecked = tpChecked; s->tpAt = tpAt; s->lvs = lvs; s->lvStamp = lvStamp; s->lvChecked = lvChecked;
    s->lvAt = lvAt; s->lvStale = lvStale; s->klc = klc;
    s->liqZ = liqZ; s->liqStamp = liqStamp; s->liqChecked = liqChecked; s->liqShown = liqShown;
    s->liqMem = liqMem; s->liqGoodAt = liqGoodAt; s->lblX = lblX; s->liqColRight = liqColRight;
    s->nx = nx; s->ovh = ovh; s->kog = kog; s->mqState = mqState; s->bookAt = bookAt; s->hovT = hovT; s->msHas = msHas; s->msBar = msBar; s->msPrice = msPrice; s->msH = msH; s->msV = msV;
    s->hovKey = hovKey; s->hovWnds = hovWnds; s->cs = cs;
}

int DealerProfile::done(void)
{
    if (loadHostState()) { unpublishCols(); clearMst(); }   // (2.17.0) + the Market State entry   // (2.11.0) this chart's columns leave the board (symbol / period change, removal)
    slot_.release(this);
    cs.lf.reset();   // (2.63.0) the member copy lets go too: the feed object is deleted now (its destructor unsubscribes)
    clearWorkingState();
    return RTX_OK;
}

int DealerProfile::destroy(void)
{
    if (loadHostState()) { unpublishCols(); clearMst(); }
    slot_.release(this);
    cs.lf.reset();   // (2.63.0)
    clearWorkingState();
    return RTX_OK;
}

// (2.17.1, settings audit 2026-10-18) the settings come from DealerProfileSettings.h through SettingsHost.h: the window is filled / read
// by the layer, the chart reads ONLY lsFlexLevels\DealerProfile.settings-<MKT>.txt (keyed, per MARKET; the old DealerProfile.settings.txt
// was keyed by the contract root, so every roll reset the settings - it is migrated once and left in place for older readers).
static ss::Ids& dpIds() { static ss::Ids I; return I; }   // the row ids IRT gave the table (one DLL = one parameter list, written once in setup)
static long long dpEbClockSkew = 0;   // (2.57.0) tests only: moves the 60-s params re-read clock
static std::string dpFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
static std::string dpLiqPath(const std::string& mkt) { return dpFlexDir() + "DealerProfile\\" + mkt + "-liqlevels.csv"; }   // (2.36.0)
static std::string dpSettingsPath() { return dpFlexDir() + "DealerProfile.settings.txt"; }
// (2.56.0) a bar's local (Central) time as wall-clock seconds (the clock of every SignalBoard fact; lsBreakout::localSec / lsBookFlow mstCt)
static long long dpCivilSec(const struct tm& t) {
    if (t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}
static long long dpNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static Settings dpFromValues(const ss::Values& V)
{
    using namespace dprset;
    Settings c; c.market = V.i(K_MARKET); c.width = V.i(K_WIDTH); c.levelsW = V.i(K_LEVELS_W); c.badgeFont = V.i(K_BADGE_FONT);
    c.liqBadge = V.b(K_LIQ_BADGE); c.levelPct = V.b(K_LEVEL_PCT); c.font = V.i(K_FONT); c.clock = V.i(K_CLOCK); c.labels = V.b(K_LABELS); c.snap = false;   // (2.17.2) Snapshot outline removed (dashed)
    c.fadefar = V.b(K_FADEFAR); c.banner = V.b(K_BANNER); c.inds = V.s(K_INDS); c.whisk = false; c.legend = false;
    if (c.inds.empty()) c.inds = "cob_bull,cob_bear";   // blank = the default (as before); "none" = off
    c.qm = false;   // (2.27.0, Rassul 2026-10-27 00:43 CT "i dont see the queue helping at all, remove it but you can continue logging it") the meter is never drawn (setting rows hidden); the record is written by lsLiquidityProfile as before
    (void)V.b(K_QUEUE_METER); c.qmReach = V.f(K_QM_REACH); c.qmBid = (COLOR)V.c(K_QM_BID); c.qmAsk = (COLOR)V.c(K_QM_ASK); c.qmWarn = (COLOR)V.c(K_QM_WARN);   // (2.20.0)
    if (!(c.qmReach >= 0.25 && c.qmReach <= 2.0)) c.qmReach = 1.0;
    dpNormalizeSettings(c); return c;
}
bool DealerProfile::dialogReady() { return ss::inDialog(this); }
std::string DealerProfile::chartKey()
{
    // the file follows the chart's own market (the Market list overrides which book is drawn, not where the settings live)
    char rb[32] = {0}; const char* rs = getRootSymbol(rb);
    const int m = ss::marketOfRoot(rs ? rs : "");
    return m >= 0 ? ss::MARKETS[m] : std::string();
}
ss::Store& DealerProfile::settingsStore(const std::string& mkt)
{
    for (size_t i = 0; i < stores_.size(); i++) if (stores_[i].first == mkt) return stores_[i].second;
    if (stores_.size() >= 8) stores_.erase(stores_.begin());
    ss::Store st; st.S = &dprset::spec();
    if (!mkt.empty()) { st.path = dpFlexDir() + "DealerProfile.settings-" + mkt + ".txt"; st.legacyPaths.push_back(dpSettingsPath()); st.legacy = dprset::legacy;
        char rb[32] = {0}; const char* rs = getRootSymbol(rb); st.hint = rs ? rs : ""; }   // the old file was keyed by the root: this chart's row first
    stores_.push_back(std::make_pair(mkt, st)); return stores_.back().second;
}
void DealerProfile::syncSettings(bool fromDialog)
{
    const std::string mkt = chartKey();
    if (fromDialog) {                                   // saved ONLY from the settings window's Apply / OK / changes
        if (!ss::inDialog(this) || mkt.empty()) return;
        ss::Store& st = settingsStore(mkt);
        const ss::Values V = ss::readDialog(this, dprset::spec(), dpIds(), st.load(ss::marketIndex(mkt), dpNowMs(), true), dsnap_);   // untouched -> the file's value; invalid never saved
        if (st.save(V)) dsnap_.take(ss::dialogNow(this, dprset::spec(), dpIds(), V));
        cfg = dpFromValues(V); savedKey = mkt;
        return;
    }
    if (mkt.empty()) { cfg = Settings(); savedKey.clear(); return; }
    cfg = dpFromValues(settingsStore(mkt).load(ss::marketIndex(mkt), dpNowMs()));   // re-read at most once a second, by content
    savedKey = mkt;
}
// (2.11.0) the dialog opens: fill every control from this market's saved values (or the defaults)
void DealerProfile::fillDialog()
{
    if (!ss::inDialog(this)) return;                    // the chart's copy: nothing to fill
    const std::string mkt = chartKey(); if (mkt.empty()) return;
    ss::fillDialog(this, dprset::spec(), dpIds(), settingsStore(mkt).load(ss::marketIndex(mkt), dpNowMs(), true), dsnap_);
}
int DealerProfile::parmsLoadBody(void)  { if (loadHostState()) { fillDialog(); saveHostState(); } return RTX_OK; }   // (2.11.0) opening the window never saves
int DealerProfile::parmsApplyBody(void) { if (loadHostState()) { syncSettings(true); applyMargin(); saveHostState(); } return RTX_OK; }
int DealerProfile::parmsUpdtBody(unsigned int i) { if (loadHostState()) { ss::onUpdate(this, dprset::spec(), dpIds(), (int)i, dsnap_); syncSettings(true); saveHostState(); } return RTX_OK; }

int cppExtension::setup(void)
{
    // (1.3.12, Rassul 2026-09-30) only real settings have a control; controls only, no how-to text.
    // (2.11.0) BUMPED to 6: the column rows (Dealer column / Levels column / Badge font / Show buy / sell text in node). IRT resets
    // the saved rows once; the per-market settings file keeps his values and fills the window when it opens.
    // (2.17.1, settings audit 2026-10-18) the same 12 rows in the same order from dprset::spec() (parameter version 6 kept); the
    // indicators row's label shortened (the row was ~444 px, cut off)
    ss::registerAll(this, dprset::spec(), dpIds());
    {   // PX keeps the row ids for the host tests that address the mocked controls by name (the plugin itself reads through the layer)
        using namespace dprset; const ss::Ids& I = dpIds(); if ((int)I.id.size() == K_N) {
        PX.market = I.id[K_MARKET]; PX.width = I.id[K_WIDTH]; PX.levelsW = I.id[K_LEVELS_W]; PX.badgeFont = I.id[K_BADGE_FONT]; PX.liqBadge = I.id[K_LIQ_BADGE]; PX.levelPct = I.id[K_LEVEL_PCT];
        PX.font = I.id[K_FONT]; PX.clock = I.id[K_CLOCK]; PX.labels = I.id[K_LABELS]; PX.snap = -1; PX.fadefar = I.id[K_FADEFAR];
        PX.banner = I.id[K_BANNER]; PX.inds = I.id[K_INDS]; }
        PX.keyHow = PX.keyNode = PX.keyPill = PX.whisk = PX.legend = -1; }
    return RTX_OK;
}


void DealerProfile::load()
{
    char buf[32] = {0};
    const char* rs = getRootSymbol(buf);
    root = rs ? rs : "";
    mkt = dl::marketFor(cfg.market, root);
    if (mkt.empty()) { D = dl::Data(); nx.clear(); ovh.clear(); kog = kol::Grid(); bookAt = dpaudit::BookAsOf(); loadedPath.clear(); return; }
    const char* up = getenv("USERPROFILE"); if (!up) { D = dl::Data(); nx.clear(); ovh.clear(); kog = kol::Grid(); bookAt = dpaudit::BookAsOf(); return; }
    std::string path = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-Dealer-" + mkt + ".csv";
    long long st = dl::fileStamp(path);
    if (st == loadedStamp && path == loadedPath) return;                   // unchanged, including a known-missing file: no repeat disk open
    if (st < 0) { D = dl::Data(); nx.clear(); ovh.clear(); kog = kol::Grid(); bookAt = dpaudit::BookAsOf(); loadedStamp = st; loadedPath = path; return; } // cache a missing file rather than stat/opening each repaint
    std::vector<std::string> lines;
    if (dpaudit::readBoundedLines(path, lines) != dpaudit::READ_OK || dl::fileStamp(path) != st) return;
    dl::Data parsed;
    std::vector<dpaudit::NodeX> px_; dpaudit::BookAsOf ba_; ovl::Hist ov_; bool ovBad = false; std::string mq_ = "ok";   /* (2.84.0) a malformed OVK / OVH row drops only the volume columns */
    kol::Parser kp_;   /* (2.97.0) OVK / OVH / OVP / OVOP / OVOC -> the newest grid for the Key Levels PS / CR line (a bad row only drops that line) */
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string& ln = lines[i];
        if (ln.compare(0, 2, "OV") == 0) kp_.line(ln);
        if (ln.compare(0, 6, "NODEX|") == 0) { dpaudit::NodeX x; if (!dpaudit::parseNodeX(ln, x)) return; px_.push_back(x); continue; }    // (2.9.0) file 2.4
        if (ln.compare(0, 8, "MQSTATE|") == 0) { mq_ = ln.substr(8, 16); continue; }   // (2.85.0) file 2.5: ok / signed-out / no-tab
        if (ln.compare(0, 4, "OVK|") == 0 || ln.compare(0, 4, "OVH|") == 0) { if (!ovBad && !ovl::parseLine(ov_, ln)) ovBad = true; continue; }   // (2.84.0) file 2.5
        if (ln.compare(0, 9, "BOOKASOF|") == 0) { if (!dpaudit::parseBookAsOf(ln, ba_)) return; continue; }                                // (2.9.0) the grid's time
        if (!dl::parseLine(parsed, ln) && dpKnownDealerRow(ln)) return;   // (2.8.7) every row parsed; a malformed known row rejects the snapshot
    }
    if (parsed.ver.empty()) return;                              // declared file grammar starts with VERSION; do not install a torn prefix
    dpSanitizeDealerData(parsed);
    D = parsed; nx.swap(px_); bookAt = ba_; if (ovBad) ov_.clear(); ovh = ov_; kog = kp_.finish(); mqState = mq_;
    loadedStamp = st; loadedPath = path;
}

// the chart may be another contract than MenthorQ's front future: shift by (close at the file's minute - PRICE)
void DealerProfile::alignContract()
{
    off = 0.0f;
    long n = getBarCount(); if (n < 1 || !D.hasPrice) return;
    RTARRAY close(barClose);
    RTARRAYI dt(barDateTime);
    float c = close[(int)n - 1];
    if (D.asofSo >= 0) {
        // (2.64.0) the candle at the file's minute is looked for once per (candle count, last candle, file, clock setting), not on every draw
        // (the scan converted up to 3,000 candle times per repaint; the answer cannot change while those four are the same)
        const long long lastT = (long long)dt[(int)n - 1];
        if (!(cs.acN == n && cs.acLastT == lastT && cs.acStamp == loadedStamp && cs.acClock == cfg.clock && cs.acPath == loadedPath)) {
            cs.acN = n; cs.acLastT = lastT; cs.acStamp = loadedStamp; cs.acClock = cfg.clock; cs.acPath = loadedPath; cs.acIdx = -1; ++cs.acScans;
            double want = D.asofSo + cfg.clock * 60.0;
            int from = (int)n - 3000; if (from < 0) from = 0;
            for (int i = (int)n - 1; i >= from; i--) {
                struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dt[i], &t);
                double so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec;
                bool sameDay = (D.y == 0) || (t.tm_year + 1900 == D.y && t.tm_mon + 1 == D.mo && t.tm_mday == D.d);
                if (sameDay && so <= want) { cs.acIdx = i; break; }
            }
        }
        if (cs.acIdx >= 0 && cs.acIdx < (int)n) c = close[cs.acIdx];
    }
    // (2.5.2, Rassul 22:15 "irt gamma levels are not placed at the right price level") MenthorQ's strikes are prices on the
    // contract named in the file (SYMBOL, the bridge's irt_symbols.json): on THAT contract they are drawn exactly at the strike.
    // Only a chart on another contract (e.g. the next month during a roll) is shifted by the measured spread. A file without
    // SYMBOL uses the size rule in dl::offsetFor (a gap under a quarter of the expected move is snapshot noise, not a contract).
    if (!D.chartSym.empty() && dl::sameContract(root, D.chartSym)) return;                   // same contract (or continuous): off = 0
    float o = 0;
    // (2.99.2, review) with another contract's label too, where a roll spread is far bigger than the timing noise (GC ~30 v 4-6, ES ~60, NQ ~250): the Options
    // Profile's rule since 2.3.0 - else the same strike was drawn 2.5 points apart on the two while MenthorQ's label was still the old month
    const bool noiseRule = D.chartSym.empty() || mkt == "GC" || mkt == "ES" || mkt == "NQ";
    if (dl::offsetFor(c, D.px, o, noiseRule ? D.em : 0.0f)) off = o;
}

short DealerProfile::yOf(float price) { PNT p; p.set(lastBar, price); return p.v; }
void DealerProfile::box(short l, short t, short r, short b, COLOR c) { if (muteDraw) return; RCT rc; rc.set(l, t, r, b); rc.draw(0, c, c, DRAW_OPAQUE, PAT_SOLID); }
void DealerProfile::glass(int l, int t, int r, int b, COLOR c) { if (muteDraw || r <= l || b <= t) return; RCT rc; rc.set((short)l, (short)t, (short)r, (short)b); rc.draw(0, c, c, DRAW_TRANSLUCENT, PAT_SOLID); }   // (3.3.0) what is under it shows through
void DealerProfile::line(short x1, short y1, short x2, short y2, COLOR c, int w)
{
    if (muteDraw) return;
    setPen(c, (short)w, P_SOLID);
    PNT a; a.set(0, 0.0f); a.h = x1; a.v = y1; a.setDrawPosition();
    PNT b; b.set(0, 0.0f); b.h = x2; b.v = y2; b.drawLineTo();
}
void DealerProfile::dashRect(short l, short t, short r, short b, COLOR c)
{
    if (muteDraw) return;
    setPen(c, 1, P_SOLID);   // (1.3.2) operator: "the border of the node is dashed, make it solid"
    PNT p; p.set(0, 0.0f);
    p.h = l; p.v = t; p.setDrawPosition(); p.h = r; p.drawLineTo(); p.v = b; p.drawLineTo(); p.h = l; p.drawLineTo(); p.v = t; p.drawLineTo();
}
int DealerProfile::textW(const char* s, int sz, bool bold)
{
    FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f);
    return (int)getTextWidth(s, -1);
}
// the rect text draw baselines low (~0.45 x font below y, GammaProfile v0.73): shift up so it sits ON y
void DealerProfile::textRJ(short rightX, short y, const char* s, COLOR col, int sz, bool bold)
{
    if (muteDraw) return;
    FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f);
    setTextColor(col);
    short yy = (short)(y - (short)(sz * 0.45f + 0.5f));
    RCT rc; rc.set((short)(rightX - 400), (short)(yy - sz), rightX, (short)(yy + sz));
    rc.drawText(s, false, true);
}
// (2.52.1) centred text: IRT centres it in a wide symmetric rect (its own font metric, no left inset). The left-justified draw (textLJ)
// shows the text ~4 px right of leftX on his chart (screenshot 2026-11-03: the rank digits sat 4-5 px right of the box centre, the
// price text 4 px right of x+1), so a box centred with textLJ + textW was off by that inset; centring by IRT cancels it.
void DealerProfile::textC(short centerX, short y, const char* s, COLOR col, int sz, bool bold)
{
    if (muteDraw) return;
    FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f);
    setTextColor(col);
    short yy = (short)(y - (short)(sz * 0.45f + 0.5f));
    RCT rc; rc.set((short)(centerX - 300), (short)(yy - sz), (short)(centerX + 300), (short)(yy + sz));
    rc.drawText(s, true, false);
}
void DealerProfile::textLJ(short leftX, short y, const char* s, COLOR col, int sz, bool bold)
{
    if (muteDraw) return;
    FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f);
    setTextColor(col);
    short yy = (short)(y - (short)(sz * 0.45f + 0.5f));
    RCT rc; rc.set(leftX, (short)(yy - sz), (short)(leftX + 900), (short)(yy + sz));
    rc.drawText(s, false, false);
}


// ------------------------------------------------------------------------------------------------------------------------
// (2.9.0) the Profile from file 2.4: one bar per strike, LENGTH = absolute GEX, colour / letter by the net sign (NODE usd)
// ------------------------------------------------------------------------------------------------------------------------

// (2.9.0) the header over the Profile column: "Dealer Profile v2.11.0", then the grid's time / STALE, right-aligned inside the column
// (2.11.0) never wider than the column: "DP v2.11.0" when the full name does not fit, the second line shortened ("STALE 10h")

bool DealerProfile::hitTarget(const HoverT& T)
{
    if (!msHas) return false;
    if (msH >= T.l && msH <= T.r && msV >= T.t && msV <= T.b) return true;           // the event's own pane position
    if (msBar >= 0 && dpFinite(msPrice)) {                                             // the bar / price the mouse points to
        PNT p; p.set((int)msBar, msPrice);
        if (p.h >= T.l && p.h <= T.r && p.v >= T.t && p.v <= T.b) return true;
    }
    return false;
}
const DealerProfile::HoverT* DealerProfile::hovered()
{
    for (size_t i = hovT.size(); i-- > 0;) if ((DP_HOVERS || hovT[i].pct || hovT[i].qm) && hitTarget(hovT[i])) return &hovT[i];   // (2.20.0) + the queue meter   // the last drawn (on top) first; (2.19.0) with the hovers off only the % block
    return nullptr;
}
// the hover box: title + lines, 10 pt+, left of the column it explains, inside the pane, never left of the Liquidity column
void DealerProfile::drawHover(const HoverT& T, const Settings& S)
{
    RCT pane; pane.getPaneRect(false);
    const int fz = S.font < 10 ? 10 : S.font, lh = fz + 5, pad = 7;
    const int lqW = (liqColRight > 0 && time(nullptr) - liqGoodAt <= dpaudit::LIQ_STALE_S) ? liqColRight + 8 : 110;
    const int minL = pane.left + (lqW > 110 ? lqW : 110);
    // (2.15.0, Rassul 13:28) the box never sits under the Liquidity Profile's BIG column (drawn after this indicator, it covered the
    // hover): its right edge stops left of the BIG column when the target is right of it
    int rMax = ((T.pct || T.qm) && cs.lay.levels.w() > 0 ? std::min<int>(T.l, cs.lay.levels.l) : T.l) - 8;   // (2.19.0) the % hover sits left of the whole badge row (its name stays visible)
    if (cs.lay.big.r > cs.lay.big.l && T.l >= cs.lay.big.l) rMax = std::min(rMax, cs.lay.big.l - 4);
    // (2.15.0, Rassul 13:25) the width that wraps evenly: fewest rows, then no row left with only a word or two, then the narrowest
    const int wHi = std::max(240, std::min(440, rMax - minL)), wLo = std::min(240, wHi);
    auto wrapAll = [&](int boxW, std::vector<std::string>& L1, std::vector<std::string>& L2) {
        L1 = dpaudit::wrapPx(T.h.title, boxW - 2 * pad, [&](const std::string& t) { return textW(t.c_str(), fz, true); });
        L2.clear();
        for (size_t i = 0; i < T.h.lines.size(); i++) {
            std::vector<std::string> w = dpaudit::wrapPx(T.h.lines[i], boxW - 2 * pad, [&](const std::string& t) { return textW(t.c_str(), fz, false); });
            L2.insert(L2.end(), w.begin(), w.end());
        }
    };
    const int boxW = dcol::hoverWidth(wLo, wHi, [&](int bw, int& rows, int& widows) {
        rows = 0; widows = 0;
        std::vector<std::string> t = dpaudit::wrapPx(T.h.title, bw - 2 * pad, [&](const std::string& u) { return textW(u.c_str(), fz, true); });
        rows += (int)t.size(); if (t.size() > 1 && textW(t.back().c_str(), fz, true) < (bw - 2 * pad) * 2 / 5) ++widows;
        for (size_t i = 0; i < T.h.lines.size(); i++) {
            std::vector<std::string> w = dpaudit::wrapPx(T.h.lines[i], bw - 2 * pad, [&](const std::string& u) { return textW(u.c_str(), fz, false); });
            rows += (int)w.size(); if (w.size() > 1 && textW(w.back().c_str(), fz, false) < (bw - 2 * pad) * 2 / 5) ++widows;
        }
    });
    std::vector<std::string> L1, L2; wrapAll(boxW, L1, L2);
    int tw = 0; for (const std::string& x : L1) tw = std::max(tw, textW(x.c_str(), fz, true)); for (const std::string& x : L2) tw = std::max(tw, textW(x.c_str(), fz, false));
    const int bw = std::min(boxW, tw + 2 * pad + 2);                    // hug the longest row
    const int h = 2 * pad + lh * (int)(L1.size() + L2.size()) + 4;
    int r = rMax, l = r - bw;
    if (l < minL) { l = minL; r = l + bw; }
    if (r > pane.right - 2) { r = pane.right - 2; l = r - bw; }
    int t = (T.t + T.b) / 2 - h / 2;
    if (t < pane.top + 2) t = pane.top + 2;
    if (t + h > pane.bottom - 2) t = pane.bottom - 2 - h;
    RCT bg; bg.set((short)l, (short)t, (short)r, (short)(t + h)); bg.draw(1, C_MUTED, 0x00111827, DRAW_OPAQUE, PAT_SOLID);
    int y = t + pad + lh / 2;
    for (size_t i = 0; i < L1.size(); i++, y += lh) textLJ((short)(l + pad), (short)y, L1[i].c_str(), C_INK, fz, true);
    y += 4;
    for (size_t i = 0; i < L2.size(); i++, y += lh) textLJ((short)(l + pad), (short)y, L2[i].c_str(), C_MUTED, fz, false);
}
// (2.9.0) the mouse: remember where it is; redraw only when the hovered target changes. Never swallows the event.
int DealerProfile::mouse(RTX_EVENT* e)
{
    if (!DP_HOVERS && !DP_PCT_HOVERS) return RTX_FAIL;                   // (2.17.3) hovers off: the mouse is never used; (2.19.0) the % block hover
    if (!e || (e->type != E_MOUSE_MOVE && e->type != E_MOUSE_HOVER)) return RTX_FAIL;
    if (!loadHostState()) return RTX_FAIL;
    msHas = true; msBar = e->v.mouse.bar; msPrice = e->v.mouse.price; msH = e->v.mouse.h; msV = e->v.mouse.v;
    void* w = dpCursorWindow();
    if (w) {
        std::vector<void*>::iterator it = std::find(hovWnds.begin(), hovWnds.end(), w);
        if (it != hovWnds.end()) hovWnds.erase(it);
        hovWnds.push_back(w);
        if (hovWnds.size() > 8) hovWnds.erase(hovWnds.begin());
    }
    const HoverT* T = hovered();
    const std::string k = T ? T->key : std::string();
    const bool changed = k != hovKey;
    hovKey = k;
    saveHostState();
    if (changed) invalidateChart(false);
    return RTX_FAIL;
}

// (1.2) the strength mark, drawn right-to-left ending at rightX: "2.8%" in its band colour, then 0-3 rising bars, then a
// lightning bolt when COVER has confirmed dealers are actually trading at this level. Shapes, not glyphs (IRT text is ASCII).
void DealerProfile::outline(short l, short t, short r, short b)
{
    setPen(0x00FFFFFF, 2, P_SOLID);
    PNT p; p.set(0, 0.0f);
    p.h = l; p.v = t; p.setDrawPosition(); p.h = r; p.drawLineTo(); p.v = b; p.drawLineTo(); p.h = l; p.drawLineTo(); p.v = t; p.drawLineTo();
}
static COLOR mix(COLOR c, float a)   // the colour at alpha a over the black chart (no line is ever black)
{
    int r = (int)(((c >> 16) & 0xFF) * a), g = (int)(((c >> 8) & 0xFF) * a), b = (int)((c & 0xFF) * a);
    return (COLOR)((r << 16) | (g << 8) | b);
}

void DealerProfile::staleBadge()
{
    if (D.asofSo < 0) return;
    RTDATE now = currentDate(); struct tm t; memset(&t, 0, sizeof(t)); getLocaltime(now, &t);
    double age = dl::staleMin(D.asofSo + cfg.clock * 60.0, t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec);
    if (D.y > 2000) {                                            // (2.0.2) by date: the time-of-day difference wrapped (Friday 16:03 read as 21h on Saturday)
        struct tm a; memset(&a, 0, sizeof(a)); a.tm_year = D.y - 1900; a.tm_mon = D.mo - 1; a.tm_mday = D.d;
        a.tm_hour = (int)(D.asofSo / 3600); a.tm_min = (int)((long)(D.asofSo / 60) % 60); a.tm_isdst = -1;
        struct tm b = t; b.tm_isdst = -1;
        double d = difftime(mktime(&b), mktime(&a)) / 60.0 - cfg.clock;
        if (d > -600) age = d < 0 ? 0 : d;
    }
    // (2.8.0, Rassul 10:24 "i see this alot. dealer data stale. why?") the bridge's options snapshot refreshes every ~10-15 min,
    // so a 10-min line fired on every normal cycle; warn only when a refresh was really missed
    {   // (2.17.0) Fresh.h (was: only past 25 min, at any hour): 20 min while MenthorQ updates, older than the last close while it pauses
        const long long nowCt = fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
        if (!fr::judge(fr::K_DEALER, nowCt - (long long)std::llround(age * 60.0), nowCt).stale()) return;
    }
    char b[40]; if (age >= 2880) snprintf(b, sizeof(b), "STALE %dd", (int)(age / 1440 + 0.5)); else if (age >= 90) snprintf(b, sizeof(b), "STALE %dh", (int)(age / 60 + 0.5)); else snprintf(b, sizeof(b), "STALE %dm", (int)(age + 0.5));
    RCT pane; pane.getPaneRect(false);
    int tw = textW(b, 10, true);
    const bp::Box& col = cs.lay.dealer;                           // (2.11.0) inside the Dealer column (older files only)
    if (col.w() < tw + 16) return;
    short x = (short)(col.r - tw - 16), y = (short)(pane.top + 6);
    RCT bg; bg.set(x, y, (short)(x + tw + 14), (short)(y + 18));
    bg.draw(1, 0x00C0392B, 0x003A1416, DRAW_OPAQUE, PAT_SOLID);
    textLJ((short)(x + 7), (short)(y + 9), b, 0x00FF9A8F, 10, true);
}

// (2.1.0, Rassul 2026-10-03: "for ES it should use SPX data ... SPX instead of ES") when the bars come from the index book
// (SPX for ES, QQQ for NQ, 08:30-15:00 CT) a small tag over the profile says so - the bars jump in size when the book changes
void DealerProfile::srcTag()
{
    if (D.srcBook.empty() || D.srcBook == mkt || D.nodes.empty()) return;
    RCT pane; pane.getPaneRect(false);
    std::string t = D.srcBook + " book";
    int tw = textW(t.c_str(), 10, true);
    const bp::Box& col = cs.lay.dealer;                           // (2.11.0) inside the Dealer column (older files only)
    if (col.w() < tw + 14) return;
    short x = (short)(col.r - tw - 14), y = (short)(pane.top + 30);
    RCT bg; bg.set(x, y, (short)(x + tw + 10), (short)(y + 16));
    bg.draw(1, 0x0022D3EE, 0x00062A33, DRAW_OPAQUE, PAT_SOLID);
    textLJ((short)(x + 5), (short)(y + 8), t.c_str(), 0x0022D3EE, 10, true);
}

// (2.18.0) PROFILE,day cover 99.8%,used 1,DPoc r1 7703 r2 7702.5 r4 7702,week cover 100%,used 1,WPoc r1 .. r4 ..,rows 1,vap read N missing M
std::string DealerProfile::profileLine()
{
    std::map<std::string, KLC>::const_iterator it = klc.find(mkt);
    if (it == klc.end()) return "PROFILE,none yet";
    const KLC& K = it->second; const klv::ProfDiag& g = K.diag;
    auto px = [](double v) { if (!std::isfinite(v)) return std::string("-"); char b[32]; std::snprintf(b, sizeof(b), "%.6g", v); return std::string(b); };
    auto pc = [](double v) { char b[32]; std::snprintf(b, sizeof(b), "%.1f%%", v * 100.0); return std::string(b); };
    return "PROFILE,day cover " + pc(g.dayCover) + ",used " + (g.dayUsed ? "1" : "0") + ",DPoc r1 " + px(g.dpoc1) + " r2 " + px(g.dpoc2) + " r4 " + px(g.dpoc4)
         + ",week cover " + pc(g.weekCover) + ",used " + (g.weekUsed ? "1" : "0") + ",WPoc r1 " + px(g.wpoc1) + " r4 " + px(g.wpoc4)
         + ",rows " + std::to_string(klv::profileRowTicks(mkt)) + ",vap read " + std::to_string(K.vapRead) + " missing " + std::to_string(K.vapMissing)
         + ",cached " + std::to_string(K.vap ? K.vap->bars.size() : 0);
}
void DealerProfile::writeStatus(const char* what)
{
    {   // (2.64.0) nothing can be written inside the gate's gap: do not even build the text (it was formatted on every draw)
        const std::time_t nowG = time(nullptr); const int gap = dpaudit::statusMinGapSec();
        if (gap > 0 && cs.gateOld.at != 0 && cs.gateMkt.at != 0 && nowG >= cs.gateOld.at && nowG - cs.gateOld.at < gap && nowG >= cs.gateMkt.at && nowG - cs.gateMkt.at < gap) return; }
    const char* up = getenv("USERPROFILE"); if (!up) return;
    std::string path = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\DealerProfile.status.txt";
    std::ostringstream f;
    f << "VERSION," << DP_VERSION << "\nROOT," << root << "\nMARKET," << mkt << "\nNODES," << D.nodes.size() << "\nOFFSET," << off << "\nBOOK," << D.srcBook << "\nRATIO," << D.srcRatio << "\nRATIO_MODE," << D.srcMode << "\nSTATE," << what
      << "\nREACH," << cs.lay.w[cb::DEALER] << "\n"   // (2.11.0) the Dealer column's px from the scale's edge (the Read / Analyst add the Delta column)
      << "COLUMNS," << cs.lay.levels.l << "-" << cs.lay.levels.r << "," << cs.lay.delta.l << "-" << cs.lay.delta.r << "," << cs.lay.dealer.l << "-" << cs.lay.dealer.r
      << ",price right " << cs.lay.priceRight << (cs.lay.squeezed ? ",squeezed" : "") << (cb::columnsClean(cs.lay) ? ",clean" : ",OVERLAP") << ",delta " << (cs.peers.on[cb::DELTA] ? "on" : "off") << "\n"
      << "MARGIN,need " << cs.needPx << " px,units " << (cs.probe.units == cb::PIXELS ? "pixels" : "bars") << ",ppb " << cs.ppb << ",liquidity profile +" << cs.lqMore << " px (bars " << cs.lqBars << ")" << ",read " << cs.marginRead
      << ",asked " << cs.marginAsked << ",set ok " << cs.setOk << ",set fail " << cs.setFail << ",gap " << cs.gapSeen << "\n"
      << "BADGES,shown " << cs.badgesShown << ",dropped " << cs.badgesDropped << ",liquidity blocks " << cs.liqBlocks << ",HL " << cs.hlOn
      << ",liquidity file " << (cs.liqLWhy.empty() ? std::string("ok") : cs.liqLWhy) << ",HL line " << cs.liqL.onX << "x / " << cs.liqL.offX << "x" << "\nNODE_TEXT,shown " << cs.nodeTexts << ",hidden " << cs.nodeTextsHidden << ",tiny nodes not drawn " << cs.nodesTiny << "\n"
      << "TOUCH_TAGS,SignalBoard S " << cs.ttWhy << ",LiqTouch " << ltc::VERSION << ",latched (shown at the touch) " << cs.ttLatched << ",kept " << cs.ttags.size() << ",tags drawn " << cs.ttTagsDrawn << " (tag-only rows " << cs.ttTagOnly << "),HELD lines " << cs.ttHeld << ",HELD words " << cs.ttHeldText << ",no room " << cs.ttHeldNoRoom << ",line parts under the HOD/LOD table skipped " << cs.ttHeldClipped << ",reach " << DP_REACH_ATR << " ATR = " << cs.qReachPx << ",beyond reach " << cs.qOutReach << "\n"
      << "LIQUIDITY_TOP10," << (cs.qFromBoard ? "from SignalBoard B (lsLiquidityProfile)" : "no B producer: 2.29.0 level-tagged orders") << ",shown " << cs.qShown << ",levels posted V " << cs.vPosted
      << ",candidates " << (cs.zMode ? "ZONES from lsLiquidityProfile (B code 2: >= 2.0x the median real level, +-1 tick zones, own distribution, 3 ATR)" : "old B list (no code-2 facts)") << " " << cs.zCands << ",shown bids " << cs.zShownB << " / offers " << cs.zShownA << " (max " << DP_SIDEN << " a side)"
      << ",shown top " << (cs.zMode ? 2 * DP_SIDEN : DP_TOPN) << " (both sides),steady Top10Stable " << t10::VERSION << " (in 30 s + 1.20x, out 10 s, swap 1.25x),book levels on screen " << cs.qBoard << ",ranked over the whole posted book (not the visible pane) " << cs.qBoard << " levels,off screen in the top 10 " << cs.qOff << ",king off screen (edge marker) " << cs.qKingOff << ",moving / quoting dimmed ~ (LevelFade " << lfd::VERSION << ", never dropped) " << cs.qQuoting << ",king ~ " << cs.qMovedMarks << ",tracked " << cs.top10.tracked() << ",place " << (cb::LEVELS_LEFT ? "left" : cb::LEVELS_OUTER ? "right, after Delta (rank | bar | lots)" : "right") << "\n"
      << "KEYS_COLUMN,left edge (ColumnBoard " << cb::VERSION << "),x " << cs.keysL << ",width " << cs.keysW << ",ground solid 0x" << std::hex << (unsigned)cs.keysBg << std::dec << " (chart background, full column)" << ",HOD/LOD table " << (cs.keysDocked ? "docked bottom-left, right of the column" : "not docked") << ",VWAP " << cs.vwapPx << " (badges " << cs.vwapBadges << "),filtered (gamma / VWAP bands) " << cs.keysFiltered << ",CR0/PS0 badges " << cs.zeroDte << ",layout odds left | name + price right" << ",badges from y " << cs.keysTop << " to " << cs.keysBot << ",moved (tick) " << cs.keysMoved << ",(2.52.3) behind table / title -> edge marker " << cs.keysOut << ",pushed past 2 badge heights " << cs.keysCapped << ",edge markers " << cs.keysEdgeRow << " (^ " << (cs.keysEdgeUp.empty() ? std::string("-") : cs.keysEdgeUp) << " / v " << (cs.keysEdgeDn.empty() ? std::string("-") : cs.keysEdgeDn) << ")" << ",odds cut " << cs.keysOddsCut << ",merged names cut to + " << cs.keysNameCut << ",liquidity rank chips " << cs.keysRankChips << ",in the price area 0\n" << "XLINES,2.53.0 dim level lines across the price area,drawn " << cs.xlines << ",vwap skipped " << cs.xlinesVwap << ",fade " << DP_XLINE_FADE << "\n"
      << "OWN_FEED," << lpf::VERSION << "," << cs.lfText << ",events " << cs.lfEvents << (cs.lf ? ",via " + cs.lf->via + ",faults " + std::to_string(cs.lf->faults) + ",reconnects " + std::to_string(cs.lf->reconnects) + ",slices capped " + std::to_string(cs.lf->capHits) + "," + cs.lf->tbLine : std::string()) << "\n"
      << "TOP_BOOK_G," << (cs.lfUsed ? "OWN FEED (LimitFeed + TopBook, no lsBookFlow needed)" : cs.gNative ? "NATIVE (lsBookFlow 1.37.0 kind G, TopBook)" : "no kind G (lsBookFlow 1.37.0 not on this chart / no order feed)") << ",book orders " << cs.gBook << ",shown " << cs.gShown << " (3 bids + 3 offers max),mostly one order ? " << cs.gSingle << ",S20 " << cs.gS20 << ",% real rows " << cs.gReal << " (model LIVE markets only)" << ",NODES (2.59.0) drawn " << cs.gNodes << ",ONE KING (2.67.0) mark now " << (cs.kingMark ? std::string(1, cs.kingMark) : std::string("-")) << " drawn " << cs.kingMarkDrawn << ",ranked rows not shown " << cs.kingRanksDropped << ",king records " << cs.kingLines << (cs.kingFails ? ",KING RECORD FAILED " + std::to_string(cs.kingFails) : std::string()) << ",level liquidity rows (2.65.0) " << cs.gLevelRows << ",dark lot texts " << cs.gDarkInk << ",level badges " << cs.gBadges << ",held draws this minute " << cs.gHeld << ",update every " << dpGHoldSec() << " s" << ",LEVEL LIQ (2.68.0 LevelLiq " << llq::VERSION << ") watches " << cs.ll.watches().size() << " letters " << cs.ll.marks().size() << " drawn " << cs.llMarksDrawn << " (H only) line ends " << cs.ll.ends().size() << " record lines " << cs.llRecLines << (cs.llRecFails ? " RECORD FAILED " + std::to_string(cs.llRecFails) : std::string()) << " now-file writes " << cs.llPubWrites << (cs.llPubFails ? " NOW FILE FAILED " + std::to_string(cs.llPubFails) : std::string())<< ",LINES (2.60.0) bright stretches kept " << cs.gSegs.size() << ",drawn " << cs.gSegDrawn << ",recorded lines " << cs.gSegLines << (cs.gSegFails ? ",RECORD FAILED " + std::to_string(cs.gSegFails) : std::string()) << (cs.rkHide && cs.gNative ? ",warming (no ranks)" : "") << "\n"
      << "LIQ_BOOK," << (cs.bookMode ? "WHOLE BOOK (lsLiquidityProfile 0.70.0 B code 4: real orders rested 10 min+, any distance)" : "not in use (no code-4 facts: an older lsLiquidityProfile)") << ",LiqPick " << lpk::VERSION << ",nodes " << cs.bNodes << ",board " << DP_BOOKN << ",king " << cs.bKing << " lots,shown top " << cs.bTop << " + level-linked >= " << (int)(lpk::PCT * 100) << "% within " << lpk::ATR_X << " ATR " << cs.bExtras << ",tags off,odds " << (DP_ODDS ? "on" : "off") << ",badge rank chips " << (DP_RANK_CHIPS ? "on" : "off") << ",Key Levels column " << (DP_KEYS_RIGHT ? "RIGHT (left of the Liquidity column)" : "left") << "\n"
      << "LIQLEVELS," << dpLiqPath(mkt) << ",rows " << cs.liqRows << ",writes " << cs.liqWrites << "," << cs.liqWhy << ",LP median bid " << cs.lpMedB << " / offer " << cs.lpMedA << "\n"
      << "WEEKLY_POC," << (offWk.have ? "off screen " + std::string(offWk.dist >= 0 ? "above" : "below") + " (column edge marker)" : std::string("on screen or none (badge)")) << " (2.39.0; the Wave POC badge of 2.38.0 removed)\n"
      << "LIQ_LAYOUT,bar room " << cs.lqBarW << " px,amount reserve " << cs.lqLotW << " px,tag lane " << cs.lqTagLane << " px (2.39.0: only while a tag is shown)\n"
      << "VOL_COLUMN,GexColLogic " << gxc::VERSION << ",reads " << cs.vxReads << ",Rly rows " << cs.vxNodes << ",session rows " << cs.vxNodesAll << ",drawn " << cs.vxDrawn << "," << cs.vxWhy << "\n"   // (2.82.0)
      << "KEY_OPT,KeyOptLogic " << kol::VERSION << "," << cs.kolWhy << ",grid " << (kog.ok() ? std::to_string((kog.key % 86400) / 3600) + ":" + (((kog.key % 3600) / 60) < 10 ? "0" : "") + std::to_string((kog.key % 3600) / 60) : std::string("none")) << ",strikes " << kog.k.size() << ",chain " << (kog.src.empty() ? std::string("own") : kog.src) << ",key levels " << cs.kolLevels << "," << (cs.kolWalls.empty() ? std::string("no PS / CR") : cs.kolWalls) << ",drawn PS " << cs.kolPs << " / CR " << cs.kolCr << ",V>OI " << cs.kolVoi << ",no room " << cs.kolNoRoom << ",too narrow " << cs.kolNarrow << "\n"   // (2.97.0)
      << "PRIOR_SESSION," << (cs.sessWhy.empty() ? std::string("ok") : cs.sessWhy) << ",lines " << cs.sessLines << [&]() { std::string t; for (const spc::Pk& q : cs.sess) { char b[64]; std::snprintf(b, sizeof b, ",%s %.10g %lld", q.nm.c_str(), q.px, q.lots); t += b; } return t; }() << "\n"
      << "LEVELS_LIQUIDITY," << (cs.bookOn ? "exchange (BookRows " : "IRT (exchange " + (cs.bookWhy.empty() ? std::string("?") : cs.bookWhy) + "; BookRows ") << brw::VERSION << ")," << cs.rest.why << ",prices " << cs.rest.at.size() << ",ATR " << cs.rest.atr << ",normal level " << cs.lvpLiqNorm << " lots,bars " << cs.lvpLiq << " (at their own price " << cs.lvpLiqOwn << ", no room " << cs.lvpLiqHid << "),biggest " << cs.lvpLiqMax << (cs.lvpLiqWhy.empty() || !cs.rest.on ? std::string() : ",no bars: " + cs.lvpLiqWhy) << "\n"   // (3.0.0)
      << "PSCR_BAND," << (cs.bandText.empty() ? std::string("none") : cs.bandText) << "\n"   // (3.3.0)
      << "LEVELS_PROFILE,LevelsProfLogic " << lvp::VERSION << "," << (cs.lvpOn ? "drawn" : "off - the 2.97.0 badges") << "," << cs.lvpWhy << ",width " << cs.keysW << ",strike rows " << cs.lvpRows << " (text " << cs.lvpText << ", " << cs.lvpGap << " px apart),PS " << cs.lvpPs << " / CR " << cs.lvpCr << ",V>OI " << cs.lvpVoi << ",mOI " << cs.lvpMoi << ",mV " << cs.lvpMv << ",mG " << cs.lvpMg << ",names moved " << cs.lvpMoved << ",hidden " << cs.lvpHidden << ",cut " << cs.lvpCut << ",level ratios " << cs.lvpLvR << " (no room " << cs.lvpLvRhid << ")\n"   // (2.98.0)
      << "OPT_VOL,OptVolLogic " << ovl::VERSION << ",strikes " << ovh.k.size() << ",grids " << ovh.v.size() << ",today bars " << cs.ovDrawnT << ",added bars " << cs.ovDrawnA << ",records " << cs.ovRecLines << " (failed " << cs.ovRecFails << ")," << cs.ovWhy << "\n"   // (2.84.0)
      << "PULLBACK_READ,PullbackReadLogic " << pbr::VERSION << ",candles measured " << cs.chgBars << ",boxes drawn " << cs.pbDrawn << ",PS / CR tags " << cs.psDrawn << ",records " << cs.pbRec << " (failed " << cs.pbRecFails << ")," << cs.pbWhy << "\n"   // (2.86.0)
      << "LIMITS,LimitColLogic " << lmc::VERSION << ",passes " << cs.lmPasses << ",last pass " << cs.lmPassUs << " us (max " << cs.lmPassMaxUs << " us),orders " << cs.lm.orders << ",counted " << cs.lm.used << ",since Rly " << (cs.lm.addOk ? "yes" : "no (no Rly / book opened after the high)") << ",rows drawn " << cs.lmDrawnA << " / " << cs.lmDrawnT << ",MenthorQ " << mqState << "\n"   // (2.85.0)
      << "KING_NODES,from lsLiquidityProfile B code 3: " << cs.kings.size() << ",rows on screen " << cs.kingsOn << ",edge markers " << cs.kingsEdge
      << ",(2.52.2) K = " << (!cs.lpProto ? std::string("rank 1 (no lsLiquidityProfile 0.73 state)") : cs.rkHide ? std::string("none (warming)") : !cs.kOn ? std::string("none (no LP king)") : std::string("the LP king ") + (cs.kings.empty() ? std::string("?") : dpaudit::priceText(mkt, cs.kings.back().px) + " " + std::to_string(cs.kings.back().lots) + " lots" + (cs.kingMatched ? " (its node)" : " (added)")))
      << ",LP kings posted " << cs.lpKings << "\n"
      << "LIQ_WARM," << (!cs.lpProto ? "no lsLiquidityProfile 0.73 state" : cs.rkHide ? "warming" : "ready") << ",LP order book tracked " << cs.lpTracked << " s,depth explained " << cs.lpCover << "%,title " << (cs.rkHide ? "LIQUIDITY \xB7 warming (no ranks / K / chips / edge markers)" : "LIQUIDITY") << "\n"
      << (cs.htfLine.empty() ? std::string("HTFSR,none (not a chart under 3 hours, or no bars yet)") : cs.htfLine) << ",in the level list " << cs.htfAdded << ",rows without their own dim line " << cs.xlinesHtf << ",lines in the R / S colour (2.69.1) " << cs.xlinesRs << "\n"
      << "RANK_RULE,LevelsColumn lrk " << lrk::VERSION << ",reach " << lrk::REACH_ATR << " ATR (3-min) beyond = " << cs.rankReachPx << ",one level per zone,history session " << cs.rankHist.session << " lines " << cs.histLines << " writes " << cs.histWrites << " fails " << cs.histFails << "\n"
      << "ENTRY_BADGE,EntryBadge " << ebd::VERSION << ",E facts " << cs.ebFacts << ",label " << (cs.eb.lab ? ebd::labName(cs.eb.lab) + (cs.eb.lab > 10 ? " (Rly)" : "") : std::string("-")) << ",state " << cs.eb.why << ",filled " << (cs.eb.filled ? 1 : 0) << ",pull " << (cs.eb.pull ? 1 : 0) << ",tags " << cs.eb.tags.size() << ",drawn on key rows " << cs.ebDrawn << ",on book rows " << cs.ebBook << ",rows added " << cs.ebAdded << ",params " << cs.ebPar.why << " (" << ebd::parText(cs.ebPar) << "),label uses " << ebd::parText(cs.ebSnap) << "\n"
      << "LEVELS_COLUMN," << (DP_LINES ? "lines (LevelsColumn " : DP_LVC ? "combined (LevelsColumn " : "off (") << lvc::VERSION << ")" << ",rows " << cs.lvcRows << ",merged rows " << cs.lvcMerged << ",with liquidity " << cs.lvcLiq << ",GEX rows " << cs.lvcGex << ",chips cut " << cs.lvcChipsCut << ",orders " << cs.lmtO.size() << ",order file " << (cs.lmtWhy.empty() ? std::string("ok") : cs.lmtWhy) << ",dealer bars " << (DP_BARS ? "on" : "off") << ",off-screen " << (offUp.have ? offUp.name : std::string("-")) << " / " << (offDn.have ? offDn.name : std::string("-")) << "\n"
      << "LEVEL_PCT," << (cfg.levelPct ? "on" : "off (setting)") << ",file " << (cs.lpWhy.empty() ? std::string("ok") : cs.lpWhy) << ",rows " << cs.lpT.rows.size()
      << ",built " << (cs.lpT.built.empty() ? std::string("-") : cs.lpT.built) << ",shown " << cs.lpShown << ",green " << cs.lpGreen << ",no row " << cs.lpNoRow << ",no room " << cs.lpNoRoom << "\n"
      << "QUEUE_METER," << (cfg.qm ? "on" : "off (setting)") << ",reach " << cfg.qmReach << " ATR,file " << cs.qmF.why << (cs.qmF.ok ? ",records " + std::to_string(cs.qmF.t.size()) + ",age " + std::to_string((long long)time(nullptr) - cs.qmMtime) + " s" : std::string())
      << ",on a level badge " << cs.qmOnBadge << ",unlabeled " << cs.qmAlone << ",beyond reach " << cs.qmFar << ",inactive " << cs.qmInactive << ",no room " << cs.qmNoRoom << ",outline = the 10-s call (red / green; grey none),Q letter: Holding strip of lsBookFlow 1.23.0 (a record, Strips\\QUEUE-<MKT>-<spb>.csv by lsLiquidityProfile)\n"
      << profileLine() << "\n";
    // (2.7.4) written when its content changes (or once a minute), not on every repaint. (2.17.0, audit C finding 10) one file PER CHART
    // (DealerProfile.status-<MKT>-<spb>.txt) + the old shared DealerProfile.status.txt for one more version (ChartView / the Tape Reader
    // still read it); each with this chart's own gate (the 2.7.4 function static was shared by every chart on the DLL, lesson 1)
    const std::string body = f.str();
    State* state = slot_.get(this, false);
    const std::uintptr_t id = state ? reinterpret_cast<std::uintptr_t>(state) : reinterpret_cast<std::uintptr_t>(this);
    auto publish = [&](const std::string& target, dpaudit::WriteGate& gate) {
        if (!gate.due(body, time(nullptr))) return;
        // (2.8.7, audit DP-004) written to a unique temp file, checked, then replaced: a reader never sees a half-written status
        const std::string tmp = dpaudit::exportTempPath(target, id);
        bool wrote = false;
        {
            std::ofstream out(tmp.c_str(), std::ios::trunc);
            if (out.is_open()) { out << body; out.flush(); wrote = out.good(); }
        }
        if (!(wrote && dpReplaceFile(tmp, target))) { std::remove(tmp.c_str()); gate.last.clear(); }
    };
    const std::string per = dcol::statusName(mkt, cs.spb);
    if (!per.empty()) publish(std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\" + per, cs.gateMkt);
    publish(path, cs.gateOld);
}

// (2.17.0) the grid's age (minutes, -1 = unknown) and its verdict: Fresh.h, the same thresholds as the HOD / LOD box (unknown = STALE)
fr::Verdict DealerProfile::gridVerdict(int clockOff, double& ageMin)
{
    RTDATE now = currentDate(); struct tm t; memset(&t, 0, sizeof(t)); getLocaltime(now, &t);
    ageMin = dpaudit::ageMinutes(bookAt, t, clockOff);
    if (ageMin < 0) return fr::staleV(-1, false);
    const long long nowCt = fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
    return fr::judge(fr::K_DEALER, nowCt - (long long)std::llround(ageMin * 60.0), nowCt);
}
static int dpDecOfTick(double tick)
{
    if (!(tick > 0)) return 2;
    for (int d = 0; d <= 6; ++d) { const double m = tick * std::pow(10.0, d); if (std::fabs(m - std::floor(m + 0.5)) < 1e-6) return d; }
    return 6;
}
// (2.17.0) MARKET STATE, SRC "GEX": decided for the last CLOSED bar (slow state may update it within the bar), re-posted every 10 s so a
// reader sees it (MarketState.h ignores entries older than 60 s), cleared on removal. The MenthorQ levels are the ones drawn on this
// chart (the same contract pick as drawMQLevels); nodes = the grid's strikes with the dealers' hedge lots (file 2.4).
void DealerProfile::postMst()
{
    if (mkt.empty() || cs.sym.empty()) return;
    const long nb = getBarCount(); if (nb < 2) return;
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime);
    if ((long)cl.count < nb || (long)dt.count < nb) return;
    const double close = (double)cl[(int)nb - 2];
    struct tm bt; memset(&bt, 0, sizeof(bt)); if (!getLocaltime((RTDATE)dt[(int)nb - 2], &bt)) return;
    const long long bar = fr::ctAbs(bt.tm_year + 1900, bt.tm_mon + 1, bt.tm_mday, bt.tm_hour * 3600 + bt.tm_min * 60 + bt.tm_sec);
    std::vector<dcol::MqLvl> lv;
    {   std::vector<std::string> keys; for (auto& kv : mql) keys.push_back(kv.first);
        bool shift = false; const std::string sym = keys.empty() ? std::string() : dpaudit::pickMQSymbol(keys, root, mkt, D.chartSym, shift);
        if (!sym.empty()) { const float sh = shift ? off : 0.0f; for (const MQL& q : mql[sym]) { dcol::MqLvl L; L.label = q.label; L.px = (double)(q.px + sh); lv.push_back(L); } } }
    std::vector<dcol::HedgeNode> nodes;
    for (const dpaudit::NodeX& x : nx) { dcol::HedgeNode h; h.px = (double)(x.k + off); h.hasD = x.hasD; h.d = x.d; nodes.push_back(h); }
    double age = -1; const fr::Verdict v = gridVerdict(cfg.clock, age);
    const double tick = chartTick(mkt);
    std::map<std::string, std::string> kv = dcol::mstGex(lv, nodes, close, tick, dpDecOfTick(tick), age, v.stale());
    std::string sig; for (const auto& p : kv) if (p.first != "data_age_min") sig += p.first + "=" + p.second + ";";
    const long long now = nowMsC();
    if (cs.mstPosted && (cs.sym != cs.mstSym || cs.spb != cs.mstSpb || cs.chart != cs.mstChart)) clearMst();
    const bool newBar = bar != cs.mstBar, changed = sig != cs.mstSig;
    if (newBar || changed) { cs.mstKv = kv; cs.mstBar = bar; cs.mstSig = sig; }
    if (!(newBar || changed || !cs.mstPosted || cs.mstMs < 0 || now - cs.mstMs >= 10000 || now < cs.mstMs)) return;
    mst::publish("GEX", cs.sym, cs.spb, cs.chart, now, cs.mstBar, cs.mstKv);
    if (lsperf::smartAllowed(LSPERF_PLUGIN, cs.sym)) {   // (2.26.0) PerfGuard: self-awareness only while this indicator is within budget
    {   // (2.26.0) SELF-AWARENESS (SelfAware.h, SELF-AWARE.md): price closing within 0.25 ATR of the nearest MenthorQ level is a level call -
        // close above it = support (up), below = resistance (down), once per touch; HIT = 1 ATR away before 1 ATR through (later bars only).
        // Value = the dealers' hedge lots at that level. Display unchanged (SWITCH OFF per market).
        if (!cs.self) cs.self = std::make_shared<sa::Hook>();
        RTARRAY op(barOpen), hi(barHigh), lo(barLow); const int i = (int)nb - 2;
        if (op.count > i && hi.count > i && lo.count > i) {
            std::map<std::string, std::string> kv = cs.mstKv; const std::string nl = sa::factStr(kv, "near_level"); const size_t at = nl.rfind('@');
            const double lpx = at == std::string::npos ? std::nan("") : std::strtod(nl.c_str() + at + 1, nullptr), atr = cs.self->tr.atr();
            const bool touch = lpx == lpx && atr > 0 && std::fabs(close - lpx) <= 0.25 * atr && kv["stale"] != "1";
            kv["call"] = !touch ? "none" : close >= lpx ? "support" : "resistance";
            static const sa::Spec SP = [] { sa::Spec x; x.valueKey = "near_lots"; x.sideKey = "call"; x.eventKey = "near_level"; x.onChange = true; x.rearm = true;
                x.why = { "near_level", "near_dist_ticks", "near_lots", "regime", "hvl", "cr", "ps" }; return x; }();
            cs.self->ind = "GEX";
            sa::fromFacts(*cs.self, SP, cs.sym, cs.spb, cs.chart, mkt, now, sa::Bar{ cs.mstBar, op[i], hi[i], lo[i], close }, kv);
        }
    }
    }
    cs.mstPosted = true; cs.mstSym = cs.sym; cs.mstSpb = cs.spb; cs.mstChart = cs.chart; cs.mstMs = now;
}
void DealerProfile::clearMst()
{
    if (!cs.mstPosted) return;
    mst::clear("GEX", cs.mstSym, cs.mstSpb, cs.mstChart);     if (cs.self) cs.self->clear(cs.mstSym, cs.mstSpb, cs.mstChart);
    cs.mstPosted = false;
}

// (1.3.7, Rassul 2026-09-30: the Read went blank overnight - MenthorQ's price freezes outside RTH) the chart's own last 200
// bars -> LRA-IRT-Bars-<MKT>.csv, so the Reader always has the live price, highs / lows and volume (sweeps, triggers) even at
// night. Written when a bar changes, at most every 15 s; raw chart prices plus the contract offset the Reader takes off.
void DealerProfile::exportBars()
{
    long n = getBarCount(); if (n < 2 || mkt.empty()) return;
    RTARRAY o(barOpen), h(barHigh), l(barLow), c(barClose);
    RTARRAYI v(barVolume);                                   // volume is an integer array in the SDK
    RTARRAYI dtm(barDateTime);
    float lc = c[(int)n - 1];
    time_t now = time(0);
    Exp& E = expBy[mkt];
    if (now - E.t < 15) return;
    if (n == E.n && lc == E.c && now - E.t < 60) return;
    const char* up = getenv("USERPROFILE"); if (!up) return;
    std::string path = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-IRT-Bars-" + mkt + ".csv";
    State* state = slot_.get(this, false);
    const std::uintptr_t id = state ? reinterpret_cast<std::uintptr_t>(state) : reinterpret_cast<std::uintptr_t>(this);
    std::string tmp = dpaudit::exportTempPath(path, id);
    // (1.5.0, Rassul 2026-09-30) his own indicators (cob_bull, cob_bear ... by name, set in the settings) ride along, one
    // column each, so the Reader can check its rebuilt triggers against the chart's - the chart is the source of truth
    std::vector<std::string> names; std::vector<RTARRAY*> arrs;
    {
        std::string cur; std::string all = cfg.inds + ",";
        for (size_t i = 0; i < all.size(); i++) {
            char ch = all[i];
            if (ch == ',' || ch == ';') {
                while (!cur.empty() && cur.back() == ' ') cur.pop_back();
                if (!cur.empty() && names.size() < 8) {
                    RTARRAY* a = new RTARRAY(fEmptyArray);
                    char nm[80]; memset(nm, 0, sizeof(nm)); strncpy_s(nm, sizeof(nm), cur.c_str(), _TRUNCATE);
                    if (a->getChartIndicator(nm) == RTX_OK && a->count > 0) {   /* (2.40.2) chart only - getCustomIndicator(..., TRUE) crashed IRT (lesson 150) */ names.push_back(cur); arrs.push_back(a); } else delete a;
                }
                cur.clear();
            } else if (!(cur.empty() && ch == ' ') && ch != '|') cur += ch;
        }
    }
    std::string nl; for (size_t j = 0; j < names.size(); j++) nl += (j ? "," : "") + names[j];
    bool wrote = false;
    {
        std::ofstream f(tmp.c_str(), std::ios::trunc);
        if (!f.is_open()) { for (size_t j = 0; j < arrs.size(); j++) delete arrs[j]; return; }
        char b[200];
        snprintf(b, sizeof(b), "IRTBARS|2|%s|%s|%.6f|%ld|%s\n", mkt.c_str(), root.c_str(), (double)off, (long)now, nl.c_str()); f << b;
        int from = (int)n - 200; if (from < 0) from = 0;
        for (int i = from; i < (int)n; i++) {
            struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dtm[i], &t);
            snprintf(b, sizeof(b), "%04d-%02d-%02d %02d:%02d:%02d|%.6f|%.6f|%.6f|%.6f|%.0f\n", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                      t.tm_hour, t.tm_min, t.tm_sec, (double)o[i], (double)h[i], (double)l[i], (double)c[i], (double)v[i]);
            std::string row(b); if (!row.empty() && row.back() == '\n') row.pop_back();
            for (size_t j = 0; j < arrs.size(); j++) {
                long k = (long)i - ((long)n - arrs[j]->count);           // the indicator's array ends on the chart's last bar
                char vb[32]; if (k >= 0 && k < arrs[j]->count) snprintf(vb, sizeof(vb), "|%.4f", (double)(*arrs[j])[(int)k]); else snprintf(vb, sizeof(vb), "|");
                row += vb;
            }
            f << row << "\n";
        }
        f.flush(); wrote = f.good();
    }
    for (size_t j = 0; j < arrs.size(); j++) delete arrs[j];
    if (wrote && dpReplaceFile(tmp, path)) { E.n = n; E.c = lc; E.t = now; }
    else std::remove(tmp.c_str());
}

void DealerProfile::loadMQLevels()
{
    time_t now = time(nullptr);
    if (now - mqlChecked < 5 && mqlStamp != -2) return;      // a stat at most every 5 s
    mqlChecked = now;
    const char* up = getenv("USERPROFILE"); if (!up) return;
    std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\MenthorQLevels.csv";
    long long st = dl::fileStamp(p);
    if (st == mqlStamp) return;
    if (st < 0) { mql.clear(); mqlStamp = st; return; }
    std::vector<std::string> lines;
    if (dpaudit::readBoundedLines(p, lines) != dpaudit::READ_OK || dl::fileStamp(p) != st) return;
    std::map<std::string, std::vector<MQL> > m;
    bool head = true;
    for (size_t row = 0; row < lines.size(); ++row) {
        const std::string& ln = lines[row];
        if (head) { head = false; if (ln.compare(0, 6, "SYMBOL") == 0) continue; }
        std::vector<std::string> c; std::stringstream ss(ln); std::string x;
        while (std::getline(ss, x, ',')) c.push_back(x);
        if (c.size() < 5 || c[0].empty()) continue;
        MQL q; if (!dpaudit::parsePositiveFinite(c[1], q.px)) continue; q.label = c[2];
        int v = 0, w = 0; if (!dpaudit::parseInt(c[3], v) || !dpaudit::parseInt(c[4], w)) continue;
        q.col = (COLOR)(v & 0x00FFFFFF); if (q.col == 0) q.col = 0x0022D3EE;   // never black
        q.w = w; if (q.w < 1) q.w = 1; if (q.w > 3) q.w = 3;
        m[c[0]].push_back(q);
    }
    mql.swap(m); mqlStamp = st;
}

void DealerProfile::loadTouch(const std::string& m)
{
    time_t now = time(nullptr);
    if (now - tpChecked[m] < 5 && tpStamp.count(m)) return;
    tpChecked[m] = now;
    const char* up = getenv("USERPROFILE"); if (!up) return;
    std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-Touch-" + m + ".csv";
    long long st = dl::fileStamp(p);
    if (tpStamp.count(m) && st == tpStamp[m]) return;
    if (st < 0) { tps[m].clear(); tpStamp[m] = st; tpAt[m] = 0; return; }
    std::vector<std::string> lines;
    if (dpaudit::readBoundedLines(p, lines) != dpaudit::READ_OK || dl::fileStamp(p) != st) return;
    std::vector<TP> v;
    for (size_t row = 0; row < lines.size(); ++row) {
        const std::string& ln = lines[row];
        std::vector<std::string> c; std::stringstream ss(ln); std::string x;
        while (std::getline(ss, x, '|')) c.push_back(x);
        if (c.size() >= 7 && c[0] == "TOUCH") { TP t; if (!dpaudit::parsePositiveFinite(c[2], t.px)) continue; t.p1 = c[3]; t.pe = c[4]; t.pc = c[5]; t.proven = c[6] == "1"; if (c.size() >= 8) t.txt = c[7]; v.push_back(t); }
    }
    tps[m].swap(v); tpStamp[m] = st; tpAt[m] = st > 0 ? (time_t)(st / 1000003LL) : 0;   // the file's modified time
}

// (2.8.0) re-read at most every second, only when the file changed; parsed (and judged fresh: <= 20 s) every time it is read.
// The freshness is re-checked at each draw from the file's own stamp, so a Liquidity Profile that stops drops the tags in 20 s.
void DealerProfile::loadLiq(const std::string& m)
{
    time_t now = time(nullptr);
    if (now == liqChecked && liqStamp != -2) return;
    liqChecked = now;
    const char* up = getenv("USERPROFILE"); if (!up) { liqZ.clear(); return; }
    std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-LiqZones-" + m + ".csv";
    long long st = dl::fileStamp(p);
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (f.is_open()) { text.resize(65536); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); } }
    liqStamp = st;
    std::vector<dpaudit::LiqZ> z;
    int cr = 0;
    if (dpaudit::parseLiqZones(text, (long long)now, z, liqWhy, &cr)) { liqZ.swap(z); liqGoodAt = now; liqColRight = cr; }
    else if (liqWhy == "stale" || now - liqGoodAt > dpaudit::LIQ_STALE_S) liqZ.clear();   // (2.8.1) a read caught mid-replace keeps the last zones
}
void DealerProfile::addLiq(PendLbl& P, double chartPx)
{
    const long long key = (long long)std::llround(chartPx * 10000.0);
    const time_t now = time(nullptr);
    const dpaudit::LiqZ* z = dpaudit::liqAt(liqZ, chartPx, liqShown[key]);
    liqShown[key] = z != nullptr;
    // (2.8.1, Rassul 11:18 "the liq goes away, then comes back") a tag stays 30 s after its zone dips under the line or the
    // zones drop out between refreshes - while the Liquidity Profile is live; then it goes
    if (z) { LiqMem& m = liqMem[key]; m.z = *z; m.seen = now; }
    else {
        std::map<long long, LiqMem>::iterator it = liqMem.find(key);
        if (it == liqMem.end()) return;
        if (now - it->second.seen > 30 || now - liqGoodAt > dpaudit::LIQ_STALE_S) { liqMem.erase(it); return; }
        z = &it->second.z;
    }
    P.seg.push_back(LSeg{ dpaudit::liqTag(*z), true, z->bid ? C_BUY : C_SELL });   // green = resting bids, red = resting offers
}

// (11:39 CT) LRA-LiqLevels-<MKT>.csv from the Liquidity Profile on this market's chart (native, the per-market file pattern): read at
// most once a second, only when it changed; over 20 s old / garbled = no liquidity (name-only badges, never 0 or garbage)
void DealerProfile::loadLiqLevels()
{
    const long long now = nowMsC();
    if (cs.liqLChecked >= 0 && now >= cs.liqLChecked && now - cs.liqLChecked < 1000) return;
    cs.liqLChecked = now;
    const char* up = getenv("USERPROFILE"); if (!up || mkt.empty()) { cs.liqL = dcol::LiqLevels(); cs.liqLWhy = "no market"; return; }
    const std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-LiqLevels-" + mkt + ".csv";
    const long long st = dl::fileStamp(p);
    const long long unixNow = (long long)time(nullptr);
    if (st == cs.liqLStamp) {                                       // unchanged: only the age can make it stale
        if (cs.liqL.at > 0 && unixNow - cs.liqL.at > dcol::LIQL_STALE_S) { cs.liqL = dcol::LiqLevels(); cs.liqLWhy = "stale"; }
        return;
    }
    if (st < 0) { cs.liqL = dcol::LiqLevels(); cs.liqLStamp = st; cs.liqLWhy = "no file"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (f.is_open()) { text.resize(262144); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); } }
    if (dl::fileStamp(p) != st) return;                              // torn read: try again next second
    dcol::LiqLevels L; std::string why;
    if (dcol::parseLiqLevels(text, unixNow, L, why)) { cs.liqL = L; cs.liqLWhy.clear(); }
    else { cs.liqL = dcol::LiqLevels(); cs.liqLWhy = why; }
    cs.liqLStamp = st;
}
// (2.19.0) the level % file of THIS chart's market: re-read only when its stamp changes (checked at most once a second), bounded, torn-safe;
// missing / garbled / another market = no blocks and the reason on the LEVEL_PCT status line (the last good table is NOT kept for a
// garbled file: a wrong number must never show)
void DealerProfile::loadLevelPct()
{
    const long long now = nowMsC();
    if (cs.lpMkt != mkt) { cs.lpT = lpct::Table(); cs.lpStamp = -2; cs.lpChecked = -1; cs.lpMkt = mkt; cs.lpWhy = "not read yet"; }
    if (cs.lpChecked >= 0 && now >= cs.lpChecked && now - cs.lpChecked < 1000) return;
    cs.lpChecked = now;
    if (mkt.empty()) { cs.lpT = lpct::Table(); cs.lpWhy = "no market"; return; }
    const std::string p = dpFlexDir() + "LRA-LevelBadges-" + mkt + ".csv";
    const long long st = dl::fileStamp(p);
    if (st == cs.lpStamp) return;
    if (st < 0) { cs.lpT = lpct::Table(); cs.lpStamp = st; cs.lpWhy = "no file LRA-LevelBadges-" + mkt + ".csv (the nightly writes it)"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (f.is_open()) { text.resize(lpct::MAX_BYTES + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); } }
    if (dl::fileStamp(p) != st) return;                              // torn read: try again next second
    lpct::Table T; std::string why;
    if (lpct::parse(text, mkt, T, why)) { cs.lpT = T; cs.lpWhy.clear(); } else { cs.lpT = lpct::Table(); cs.lpWhy = why; }
    cs.lpStamp = st;
}
// The reader owns this boundary check rather than QueueMeter.h: it has no MBO book and must not turn a freshly touched but incomplete
// producer file into a queue claim.  All four fields are emitted together by qm::fileText(); q0/q and the test rows are meaningless
// without their producer time, tick grid, current price and ATR reach context.
static const char* dpQueueHeaderIssue(const qm::File& f)
{
    if (f.asof <= 0) return "incomplete live header: ASOF";
    if (!(f.tick > 0) || !dpFinite(f.tick)) return "incomplete live header: TICK";
    if (!(f.last > 0) || !dpFinite(f.last)) return "incomplete live header: LAST";
    if (!(f.atr > 0) || !dpFinite(f.atr)) return "incomplete live header: ATR";
    return nullptr;
}
// (2.20.0) THE QUEUE METER file (lsLiquidityProfile 0.49.0 writes it about once a second while a test is live): bounded, torn-safe,
// stamp-checked at most every 500 ms; older than 5 s (the Liquidity Profile stopped / was removed), incomplete, or garbled = normal badges
void DealerProfile::loadQueue()
{
    const long long now = nowMsC();
    if (cs.qmMkt != mkt) { cs.qmF = qm::File(); cs.qmStamp = -2; cs.qmChecked = -1; cs.qmMkt = mkt; cs.qmMtime = 0; }
    if (cs.qmChecked >= 0 && now >= cs.qmChecked && now - cs.qmChecked < 500) return;
    cs.qmChecked = now;
    if (mkt.empty()) { cs.qmF = qm::File(); cs.qmF.why = "no market"; return; }
    const std::string p = dpFlexDir() + "LRA-QueueLive-" + mkt + ".csv";   // (2.21.0) LRA-QueueMeter-<MKT>.csv is now the nightly params file
    const long long st = dl::fileStampPrecise(p);
    if (st == cs.qmStamp) return;
    if (st < 0) { cs.qmF = qm::File(); cs.qmF.why = "no file LRA-QueueLive-" + mkt + ".csv (lsLiquidityProfile 0.50.0+ on this market writes it)"; cs.qmStamp = st; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (f.is_open()) { text.resize(65536 + 1); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); } }
    if (dl::fileStampPrecise(p) != st) return;                       // torn read: again next time
    if (text.size() > 65536) { cs.qmF = qm::File(); cs.qmF.why = "file too big - not used"; cs.qmStamp = st; return; }
    std::vector<std::string> L; { std::string cur; for (size_t i = 0; i < text.size(); ++i) { if (text[i] == '\n') { L.push_back(cur); cur.clear(); } else cur += text[i]; } if (!cur.empty()) L.push_back(cur); }
    qm::File parsed = qm::parseFile(L, mkt);
    const char* issue = parsed.ok ? dpQueueHeaderIssue(parsed) : nullptr;
    if (issue) { cs.qmF = qm::File(); cs.qmF.why = issue; }
    else cs.qmF = parsed;
    cs.qmStamp = st; cs.qmMtime = dl::fileStampSeconds(st);
}
// the live test whose zone holds this level price, if the meter is on, the file is fresh and the test is within the reach of price
const qm::FileT* DealerProfile::queueAt(double chartPx, const Settings& S, bool& used)
{
    used = false;
    if (!S.qm || !cs.qmF.ok || !(chartPx == chartPx)) return nullptr;
    if (std::llabs((long long)time(nullptr) - cs.qmMtime) > 5) return nullptr;      // stale: the writer stopped
    const double atr = cs.qmF.atr, last = cs.qmF.last, tk = cs.qmF.tick > 0 ? cs.qmF.tick : 0.25;
    const qm::FileT* best = nullptr; double bestD = 1e18;
    for (size_t i = 0; i < cs.qmF.t.size(); ++i) {
        const qm::FileT& T = cs.qmF.t[i];
        if (!T.contact || T.decided >= 0) continue;                       // retained rows support the producer's Q record, not a live badge
        if (chartPx < T.lo - tk * 0.5 || chartPx > T.hi + tk * 0.5) continue;
        if (!(atr > 0) || std::fabs(last - T.anchor) > S.qmReach * atr) continue;   // only where a test is happening, within the reach
        const double d = std::fabs(chartPx - T.anchor); if (d < bestD) { bestD = d; best = &T; }
    }
    used = best != nullptr; return best;
}
// one meter badge between l and r: dark ground, the fill = queue left (green bids / red offers), 1 px outline in the side colour, or 2 px
// yellow with yellow text when the originals are gone; the text shrinks (badge font .. 7 pt, then shorter variants) and never leaves l..r
bool DealerProfile::drawMeter(const qm::FileT& T, const std::string& name, short l, short r, int t, int b, int yc, const Settings& S, const std::string& key, const std::string& pxTxt)
{
    if (r - l < 24) return false;
    const COLOR side = T.side == qm::BID ? S.qmBid : S.qmAsk, ink = T.warn ? S.qmWarn : (COLOR)0x00FFFFFF;
    std::string tx; int fz = 0;
    for (int v = 0; v < 3 && tx.empty(); ++v) for (int f = S.badgeFont; f >= 7; --f) {
        const std::string c = qm::badgeText(v == 2 ? std::string() : name, T, v);
        if (textW(c.c_str(), f, true) + 8 <= r - l) { tx = c; fz = f; break; }
    }
    if (tx.empty()) return false;
    box(l, (short)t, r, (short)b, (COLOR)0x00191919);
    const int fw = (int)std::lround((double)(r - l) * qm::fillFrac(T));
    if (fw > 0) box(l, (short)t, (short)(l + fw), (short)b, mix(side, 0.45f));
    const int call = qm::outlineCall(T);   // (2.21.0) the outline follows the 10-s call: red / green 2 px; none = yellow 2 px (originals gone) or grey 1 px
    const COLOR oc = call == 0 ? C_SELL : call == 1 ? C_BUY : T.warn ? S.qmWarn : C_MUTED;
    if (call >= 0 || T.warn) { setPen(oc, 2, P_SOLID); PNT q; q.set(0, 0.0f); q.h = (short)(l + 1); q.v = (short)(t + 1); q.setDrawPosition(); q.h = (short)(r - 1); q.drawLineTo(); q.v = (short)(b - 1); q.drawLineTo(); q.h = (short)(l + 1); q.drawLineTo(); q.v = (short)(t + 1); q.drawLineTo(); }
    else { line(l, (short)t, r, (short)t, oc, 1); line(r, (short)t, r, (short)b, oc, 1); line(r, (short)b, l, (short)b, oc, 1); line(l, (short)b, l, (short)t, oc, 1); }
    textLJ((short)(l + 4), (short)yc, tx.c_str(), ink, fz, true);
    HoverT H; H.l = l; H.r = r; H.t = (short)t; H.b = (short)b; H.key = "Q|" + key; H.qm = true;
    const qm::Hover qh = qm::hover(T, name, pxTxt, mkt); H.h.title = qh.title; H.h.lines = qh.lines;
    hovT.push_back(H);
    return true;
}
bool DealerProfile::levelLiq(PendLbl& P, double chartPx)
{
    P.haveLiq = false; P.hl = false; P.lots = 0; P.bx = -1;
    if (!cfg.liqBadge) return false;
    loadLiqLevels();
    const dcol::LiqRow* r = dcol::liqRowAt(cs.liqL, chartPx);
    dcol::HLState& h = cs.hl[P.key];
    const bool have = r && r->n >= 1;
    P.hl = dcol::hlStep(h, have, have && r->bid, have ? r->bx : -1, cs.liqL.onX, cs.liqL.offX, nowMsC());
    if (!have) return false;
    P.haveLiq = true; P.bid = r->bid; P.lots = r->n; P.bx = r->bx;
    char b[96];
    if (r->bx > 0) snprintf(b, sizeof(b), "%lld contracts resting %s (%.1fx the book behind)", r->n, r->bid ? "bids" : "offers", r->bx);
    else snprintf(b, sizeof(b), "%lld contracts resting %s (no book behind to compare)", r->n, r->bid ? "bids" : "offers");
    P.liq = b;
    return P.hl;
}

// (2.11.1) lsFlexLevels\LRA-MQFeed.txt (bridge 1.30.0): re-read only when its stamp changes, at most every 5 s; a torn / garbled /
// oversized file keeps the last good copy; its freshness (written in the last 5 min) is checked at use, so a stopped bridge shows nothing
void DealerProfile::loadFeed()
{
    const time_t now = time(nullptr);
    if (now - feedChecked < 5 && feedStamp != -2) return;
    feedChecked = now;
    const char* up = getenv("USERPROFILE"); if (!up) return;
    const std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-MQFeed.txt";
    const long long st = dl::fileStamp(p);
    if (st == feedStamp) return;
    if (st < 0) { feed = dpaudit::FeedStat(); feedStamp = st; return; }
    std::vector<std::string> lines;
    if (dpaudit::readBoundedLines(p, lines, 4096, 16, 512) != dpaudit::READ_OK || dl::fileStamp(p) != st) return;
    const dpaudit::FeedStat f = dpaudit::parseFeed(lines);
    if (f.ok) feed = f;
    feedStamp = st;
}

void DealerProfile::loadLevels(const std::string& m)
{
    time_t now = time(nullptr);
    if (now - lvChecked[m] < 5 && lvStamp.count(m)) return;
    lvChecked[m] = now;
    const char* up = getenv("USERPROFILE"); if (!up) return;
    std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-Levels-" + m + ".csv";
    long long st = dl::fileStamp(p);
    if (lvStamp.count(m) && st == lvStamp[m]) return;
    if (st < 0) { lvs[m].clear(); lvStamp[m] = st; lvStale[m] = false; lvAt[m] = 0; return; }
    std::vector<std::string> lines;
    if (dpaudit::readBoundedLines(p, lines) != dpaudit::READ_OK || dl::fileStamp(p) != st) return;
    std::vector<LV> v; std::vector<float> picks; bool stale = false;
    for (size_t row = 0; row < lines.size(); ++row) {
        const std::string& ln = lines[row];
        std::vector<std::string> c = dl::split(ln, '|');
        if (c.size() >= 2 && c[0] == "STATE" && c[1] == "STALE") stale = true;
        if (c.size() >= 13 && c[0] == "LEVEL") { LV q; if (!dpaudit::parsePositiveFinite(c[3], q.px)) continue; q.code = c[1]; q.show = c[2]; q.fam = c[4]; q.label = c[12]; v.push_back(q); }
        if (c.size() >= 3 && c[0] == "PICK") { float pp = 0; if (dpaudit::parsePositiveFinite(c[2], pp)) picks.push_back(pp); }
    }
    const double tick = chartTick(m);
    for (size_t i = 0; i < picks.size(); ++i) for (size_t j = 0; j < v.size(); ++j)
        if (dpaudit::sameTick(v[j].px, picks[i], tick)) v[j].pick = true;
    lvs[m].swap(v); lvStamp[m] = st; lvStale[m] = stale; lvAt[m] = st > 0 ? (time_t)(st / 1000003LL) : 0;
}

const DealerProfile::LV* DealerProfile::levelAt(const std::string& m, float chartPx)
{
    loadLevels(m);
    if (lvStale[m] || lvAt[m] <= 0 || time(nullptr) - lvAt[m] > 20 * 60) return nullptr;     // stale odds are never shown
    const double tick = chartTick(m);
    for (const LV& q : lvs[m]) if (dpaudit::sameTick(q.px + off, chartPx, tick) || dpaudit::sameTick(q.px, chartPx, tick)) return &q;
    return nullptr;
}

static double tickOfMkt(const std::string& m)
{
    return m == "CL" ? 0.01 : m == "NG" ? 0.001 : m == "GC" ? 0.1 : m == "HG" ? 0.0005 : m == "EU" ? 0.00005 : 0.25;
}

double DealerProfile::chartTick(const std::string& m)
{
    const double tick = getTickIncrement();                    // verified in supplied IRT SDK; do not infer from decimal formatting
    return dpaudit::finite(tick) && tick > 0.0 ? tick : tickOfMkt(m);
}

// (2.18.0) one closed bar's volume-at-price, read the way the Delta Profile reads it (any failure = no rows for that bar)
static int dpVapStats(cppExtension::RTARRAYP* vap, int bar, cppExtension::BARSTATISTICS* st)
{
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    __try {
#endif
        if (!vap || !st || bar < 0) return -2;
        std::memset(st, 0, sizeof(*st));
        if (vap->getBarStatistics(bar, *st) != RTX_OK) return -2;
        return st->prices < 0 ? -2 : st->prices;
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
static int dpVapRows(cppExtension::RTARRAYP* vap, int bar, cppExtension::VOLPROFILE* rows, int count)
{
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    __try {
#endif
        if (!vap || count < 0 || (count > 0 && !rows)) return -2;
        for (int i = 0; i < count; ++i) { std::memset(&rows[i], 0, sizeof(rows[i])); if (vap->getVolumeProfile(bar, i, rows[i]) != RTX_OK) return -2; }
        return count;
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
static bool dpReadVap(cppExtension::RTARRAYP* vap, int bar, std::vector<klv::Vap>& out)
{
    out.clear();
    cppExtension::BARSTATISTICS st; const int n = dpVapStats(vap, bar, &st);
    if (n < 0 || n > 4000) return false;
    std::vector<cppExtension::VOLPROFILE> rows((size_t)n);
    if (n > 0 && dpVapRows(vap, bar, &rows[0], n) != n) return false;
    for (int i = 0; i < n; ++i) if (std::isfinite(rows[(size_t)i].price) && rows[(size_t)i].totalVolume > 0) out.push_back(klv::Vap{ (double)rows[(size_t)i].price, (double)rows[(size_t)i].totalVolume });
    return true;
}

// (2.34.0) the latest session VWAP at the last bar from SessionVWAPLogic (svl::run, 11 outputs per bar: [0] RTH VWAP, [5] overnight VWAP);
// the RTH value while it is non-zero at the last bar (RTH and the frozen post-close lines), else the overnight one; 0 = none
static double dpLatestVwap(const std::vector<klv::Bar>& B, int per, int openMin, int closeMin)
{
    if (B.empty()) return 0.0;
    std::vector<svl::Bar> sb; sb.reserve(B.size());
    for (const klv::Bar& b : B) sb.push_back(svl::Bar{ b.days, b.endSec, b.h, b.l, b.c, b.v > 0 ? b.v : 0.0 });
    std::vector<float> out; svl::run(sb, per, openMin, closeMin, out);
    const float* o = &out[(B.size() - 1) * 11];
    if (o[0] > 0 && std::isfinite(o[0])) return (double)o[0];
    if (o[5] > 0 && std::isfinite(o[5])) return (double)o[5];
    return 0.0;
}
const std::vector<klv::Merged>& DealerProfile::nativeLevels(const std::string& m)
{
    KLC& K = klc[m];
    long n = getBarCount();
    if (n < 2) { K.v.clear(); return K.v; }
    RTARRAY h(barHigh), l(barLow), c(barClose), op(barOpen); RTARRAYI dt(barDateTime), bv(barVolume);
    long long lastT = (long long)dt[(int)n - 1];
    time_t now = time(nullptr);
    if (n == K.n && lastT == K.lastT && now - K.at < 60) return K.v;
    if (now - K.at < 10 && K.n >= 0) return K.v;
    int per = 0;
    for (long i = n - 1; i > 0 && i > n - 40; i--) { long long d = (long long)dt[(int)i] - (long long)dt[(int)i - 1]; if (d > 0 && (per == 0 || d < per)) per = (int)d; }
    if (per <= 0 || per > 86400) per = 180;
    if (per > 900) {   // (2.8.0) an hourly (15-min+) chart: the levels a 3-min chart of this market computed - never its own coarse bars
        K.v.clear(); K.n = n; K.lastT = lastT; K.at = now;
        const char* up = getenv("USERPROFILE"); if (!up) return K.v;
        std::ifstream f((std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-KeyLevels-" + m + ".csv").c_str(), std::ios::binary);
        std::string text; if (f.is_open()) { text.resize(65536); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); }
        std::vector<dpaudit::KeyLv> kv;
        if (dpaudit::parseKeyLevels(text, (long long)now, kv)) for (size_t i = 0; i < kv.size(); i++) {
            const std::string nm = dcol::dropHourly(kv[i].name);         // (2.11.0) an older file may still carry HrHI / HrLO
            if (!nm.empty()) K.v.push_back(klv::Merged{ nm, kv[i].price, kv[i].pivot });
        }
        return K.v;
    }
    long from = n - (long)(15LL * 86400 / per); if (from < 0) from = 0;     // two weeks and a bit: enough for the prior week
    std::vector<klv::Bar> B; B.reserve((size_t)(n - from));
    // (2.18.0) the volume-at-price of each closed bar, read once and kept (the forming bar is never used: the profiles are
    // the PRIOR session / week, so their bars are all closed); a bar IRT has no rows for yet is retried at the next recompute
    if (!K.vap) K.vap = std::make_shared<VapCache>();
    std::vector<std::vector<klv::Vap>> V; V.reserve((size_t)(n - from));
    RTARRAYP vapArr(barVolumeProfile);
    K.vapRead = 0; K.vapMissing = 0;
    const long long firstT = (long long)dt[(int)from];
    for (auto it = K.vap->bars.begin(); it != K.vap->bars.end(); ) { if (it->first < firstT) it = K.vap->bars.erase(it); else ++it; }   // trim to the window
    for (auto it = K.vap->bad.begin(); it != K.vap->bad.end(); ) { if (it->first < firstT) it = K.vap->bad.erase(it); else ++it; }
    for (long i = from; i < n; i++) {
        struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dt[(int)i], &t);
        klv::Bar b{ svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday), t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec, h[(int)i], l[(int)i], c[(int)i] };
        b.o = op.count > (int)i ? op[(int)i] : NAN;
        b.v = bv.count > (int)i ? (double)bv[(int)i] : -1;
        B.push_back(b);
        const long long key = (long long)dt[(int)i];
        auto f = K.vap->bars.find(key);
        if (f != K.vap->bars.end()) { V.push_back(f->second); continue; }
        std::vector<klv::Vap> rows;
        if (i < n - 1) {
            std::map<long long, time_t>::iterator bd = K.vap->bad.find(key);
            if (bd != K.vap->bad.end() && now - bd->second < 600) { K.vapMissing++; V.push_back(rows); continue; }   // (2.18.1) known gap: not re-read yet
            if (dpReadVap(&vapArr, (int)i, rows) && !(rows.empty() && b.v > 0)) { K.vap->bars[key] = rows; K.vapRead++; if (bd != K.vap->bad.end()) K.vap->bad.erase(bd); }
            else { K.vapMissing++; K.vap->bad[key] = now; rows.clear(); }
        }
        V.push_back(rows);
    }
    int o = 0, cl = 0;
    if (!svl::rthOf(m.c_str(), o, cl)) { K.v.clear(); return K.v; }
    double tk = chartTick(m);
    int a0 = 18 * 60, a1 = 2 * 60; klv::asiaWindow(m.c_str(), a0, a1);              // (2.10.0)
    K.diag = klv::ProfDiag();
    K.v = klv::merge(klv::compute(B, per, o, cl, tk, a0, a1, &V, klv::profileRowTicks(m), &K.diag), tk, klv::mergeTicksFor(m));   // (2.18.0) + Open, DPoc / VAH / VAL, WPoc
    {   std::vector<klv::Merged> keep; for (size_t i = 0; i < K.v.size(); ++i) { klv::Merged q = K.v[i]; q.name = dcol::dropHourly(q.name); if (!q.name.empty()) keep.push_back(q); } K.v.swap(keep); }
    K.n = n; K.lastT = lastT; K.at = now;
    {   // (2.8.0) share them with this market's hourly charts (written at each recompute: every new bar, at most every 10 s)
        std::vector<dpaudit::KeyLv> kv; for (size_t i = 0; i < K.v.size(); i++) kv.push_back(dpaudit::KeyLv{ K.v[i].name, K.v[i].price, K.v[i].pivotOnly });
        const char* up = getenv("USERPROFILE");
        if (up && !kv.empty()) {
            const std::string path = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-KeyLevels-" + m + ".csv";
            const std::string tmp = dpaudit::exportTempPath(path, reinterpret_cast<std::uintptr_t>(getUserData()));
            bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::trunc | std::ios::binary); if (f.is_open()) { f << dpaudit::keyLevelsText(kv, (long long)now); ok = (bool)f; } }
            if (!ok || !dpReplaceFile(tmp, path)) std::remove(tmp.c_str());
        }
    }
    {   // (2.53.1, 2026-11-07 Rassul 13:09 CT "yes") once per session, 3-min chart, 10:00-17:00 CT: the day's key levels appended to
        // LRA-KeyLevels-<MKT>-hist.csv for the nightly level-value check (research vs IRT, > 1 tick reported). Marked done only after a
        // flushed good append; a session already in the file's tail (another chart, a restart) is not written again.
        const char* up = getenv("USERPROFILE");
        if (up && !B.empty() && !K.v.empty() && dpaudit::histDue(per, B.back().endSec)) {
            const std::string ses = dpaudit::histDate(B.back().days);
            if (!ses.empty() && ses != K.histDone) {
                const std::string hp = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-KeyLevels-" + m + "-hist.csv";
                std::string tail;
                {   std::ifstream hf(hp.c_str(), std::ios::binary | std::ios::ate);
                    if (hf.is_open()) { const std::streamoff sz = (std::streamoff)hf.tellg(); const std::streamoff from = sz > 4096 ? sz - 4096 : 0;
                        hf.seekg(from); tail.resize((size_t)(sz - from)); hf.read(&tail[0], (std::streamsize)tail.size()); tail.resize((size_t)hf.gcount()); } }
                if (dpaudit::histHas(tail, ses)) K.histDone = ses;
                else {
                    std::vector<dpaudit::KeyLv> hv; for (size_t i = 0; i < K.v.size(); i++) hv.push_back(dpaudit::KeyLv{ K.v[i].name, K.v[i].price, K.v[i].pivotOnly });
                    const std::string line = dpaudit::histLine(ses, (long long)now, hv);
                    if (!line.empty()) {
                        std::ofstream hf(hp.c_str(), std::ios::app | std::ios::binary);
                        if (hf.is_open()) { hf << line; hf.flush(); if (hf.good()) K.histDone = ses; }
                    }
                }
            }
        }
    }
    K.v = stm::apply(K.v, B, per, o, cl, tk);   // (3.2.0) shown: Asia and London by the session chart's times; the files above keep theirs
    {   // (2.34.0, after the hourly-chart export: the shared LRA-KeyLevels file keeps its own codes) Rassul 12:50 CT "1 vwap level which is the latest") the ONE VWAP: the latest session's VWAP at the last bar (SessionVWAPLogic - the
        // same math as lsSessionVWAP: RTH while / after RTH, else the overnight VWAP), on the tick grid; never its +-1 / +-2 SD bands
        const double vw = dpLatestVwap(B, per, o, cl);
        cs.vwapPx = vw;
        if (vw > 0 && tk > 0) K.v.push_back(klv::Merged{ "VWAP", std::round(vw / tk) * tk, false });
    }
    {   // (2.66.0) the standing 3-hour S / R, after every export above (the shared LRA-KeyLevels files and the nightly history keep the
        // named levels only): walked over the same two weeks of bars, the forming bar included (as lsCobSignal and his 3-hour chart)
        cs.htfLine.clear(); cs.htfAdded = 0;
        if (tk > 0 && hsr::periodOk(per) && per < hsr::SECS) {
            hsr::Walk W; hsr::Snap sn;
            for (size_t i = 0; i < B.size(); ++i) { hsr::Bar q; q.t = (long long)B[i].days * 86400LL + (long long)B[i].endSec; q.h = B[i].h; q.l = B[i].l; q.c = B[i].c; const hsr::Snap x = W.add(q, per); if (x.dir != 0) sn = x; }   // an unreadable bar keeps the levels as they stood (review)
            cs.htfAdded = hsr::addTo(K.v, hsr::standing(sn, tk), tk);
            cs.htfLine = hsr::statusText(sn, tk, (int)W.HB.size(), per);
        }
    }
    return K.v;
}

// (2.7.1, Rassul 2026-10-09 09:12) key-level colours from his SessionPrices settings: Prev Full = teal, Prev Day = orange,
// Prev Week = blue, Overnight = grey; London keeps amber; (2.10.0) Asia muted purple, current week soft blue (hourly swings gone). A merged label takes its first name's colour.
static COLOR klColor(const std::string& name, bool pivotOnly)
{
    if (pivotOnly) return (COLOR)0x00C084FC;
    std::string f = name.substr(0, name.find('/'));
    if (f == "PFH" || f == "PFL") return (COLOR)0x00008A8A;
    if (f == "PDH" || f == "PDL") return (COLOR)0x00FFA500;
    if (f == "PWH" || f == "PWL") return (COLOR)0x000000FF;
    if (f == "ONH" || f == "ONL") return (COLOR)0x00808080;
    if (f == "PHH" || f == "PHL" || f == "PhrH" || f == "PhrL") return (COLOR)0x00808080;         // (2.41.0, Rassul 2026-11-01) prior hour = the overnight grey
    if (f == "AsiaHI" || f == "AsiaLO") return (COLOR)0x008E6CC0;   // (2.10.0) Asia = muted purple
    if (f == "CWH" || f == "CWL") return (COLOR)0x005470D6;         // (2.10.0) current week = a softer Prev Week blue
    if (f == "Open") return (COLOR)0x00FFFFFF;                      // (2.18.0, Rassul 2026-10-19 13:14 "make its badge and line white")
    if (f == "VAH" || f == "VAL") return (COLOR)0x00EF4444;          // (2.18.2, Rassul 2026-10-19 18:51 "make VAH and VAL red and DPOC badge cyan and WPoc beige")
    if (f == "DPoc") return (COLOR)0x0022D3EE;                      // (2.18.2) cyan
    if (f == "WPoc") return (COLOR)0x00E8D5B0;                      // (2.18.2) beige
    if (f == "R1" || f == "R2") return (COLOR)0x00EF4444;            // (2.66.0) 3-hour resistance = red
    if (f == "S1" || f == "S2") return (COLOR)0x0022C55E;            // (2.66.0) 3-hour support = green
    if (f == "VWAP") return (COLOR)0x00CBD5E1;                      // (2.34.0) the one VWAP badge: light slate
    return (COLOR)0x00F59E0B;
}
// "33%/50%?" -> "33%  /  50%?" (two spaces each side of the slash between the odds; names are not touched)
static std::string spacedOdds(const std::string& o)
{
    std::string r; r.reserve(o.size() + 8);
    for (size_t i = 0; i < o.size(); i++) {
        if (o[i] == '/' && r.find_last_not_of(' ') != std::string::npos && r[r.find_last_not_of(' ')] == '%') { while (!r.empty() && r.back() == ' ') r.pop_back(); r += "  /  "; while (i + 1 < o.size() && o[i + 1] == ' ') i++; }
        else r += o[i];
    }
    return r;
}

// (2.7.3, Rassul 2026-10-11 19:41 "the levels labels are over the delta profile.. fix this .. for all markets . maybe you can put
// the levels in the center") labels centred; 2.7.4: dpaudit::placeLabel also keeps them off the price bars (DealerProfileAuditLogic.h).

// (2.13.0, Rassul 2026-10-15 09:49 "to cut the clutter of lines, we cap the levels to their column so they dont go across the chart")
// a level line runs only across the Levels column (its badge sits on it); no column laid out = the old full-width line
void DealerProfile::levelSpan(const RCT& pane, short& x0, short& x1)
{
    const bp::Box& c = cs.lay.levels;
    if (cs.lay.ok && c.r > c.l) { x0 = (short)c.l; x1 = (short)c.r; } else { x0 = pane.left; x1 = pane.right; }
}
void DealerProfile::drawKeyLevels(const Settings& S)
{
    if (!mkt.empty()) loadLiq(mkt);                                   // (2.8.0) the liquidity on each level
    // (2.7.0, Rassul 2026-10-09 08:40 "it would probably be better if the dealer profile did all the levels and their probabilities")
    // the key levels (PFH / PFL, PDH / PDL, PWH / PWL, ONH / ONL, LonHI / LonLO) and the latest standing hourly swings (HrHI / HrLO)
    // are computed HERE from the chart's own bars (KeyLevelsLogic.h - lra.key_levels' definitions): a thin line + the label at the
    // right, amber = key level, purple = hourly swing, white box = a pick. The odds: the LRA's champion law while its file is fresh
    // ("42%/60%" = within 90 min / by the RTH close), otherwise the native 60-min odds ("1h 45%?"). The VWAP is never drawn here.
    (void)S;
    if (mkt.empty()) return;
    std::vector<klv::Merged> Lw = nativeLevels(mkt);
    // (2.39.0, Rassul 13:02 CT) NO Wave POC badge: the "WPOC" he asked for in this column is the WEEKLY POC (WPoc, computed here) - the 2.38.0
    // badge from lsWavePOC's fact W was a misunderstanding; lsWavePOC 1.4.2 draws its own right-edge tags again
    if (!Lw.empty()) for (const spc::Pk& q : cs.sess) Lw.push_back(klv::Merged{ q.nm, q.px, false });   // (3.5.0) by the session's name, and the POC stays after price came to it
    // was if (cs.bookOn && !Lw.empty()) for (const brw::Sess& q : cs.book.f.ses) Lw.push_back(klv::Merged{ q.nm, q.px, false });   // (3.2.0) the last finished session's VPoc and LPoc
    const std::vector<klv::Merged>& L = Lw;
    if (L.empty()) return;
    RCT pane; pane.getPaneRect(false);
    long nb = getBarCount(); if (nb < 1) return;
    const otl::OT op = otl::paramsFor(mkt.c_str());
    double onSig = 0, lastC = 0;
    {
        RTARRAY cl(barClose); RTARRAYI dt(barDateTime);
        if (nb > op.win + 1) {
            double cw[64]; int k = 0;
            for (long i = nb - op.win - 1; i < nb; i++) cw[k++] = (double)cl[(int)i];
            long long per = (long long)dt[(int)nb - 1] - (long long)dt[(int)nb - 2];
            if (per <= 0 || per > 3600) per = 180;
            onSig = otl::onSigmaMin(cw, k, (int)per, op.win); lastC = (double)cl[(int)nb - 1];
        }
    }
    if (lastC <= 0) { RTARRAY cl(barClose); const double c0 = (double)cl[(int)nb - 1]; if (dpFinite(c0) && c0 > 0) lastC = c0; }   // (2.11.0) above / below price for the hover
    for (const klv::Merged& q0 : L) {
        klv::Merged q = q0; q.name = dcol::dropHourly(q0.name);       // (2.11.0) never an hourly swing (removed in 2.10.0)
        if (q.name.empty()) continue;
        PNT pp; pp.set((int)(nb - 1), (float)q.price); short y = pp.v;
        if (y <= pane.top || y >= pane.bottom) {   // (2.28.0) the nearest level off screen above / below
            if (lastC > 0 && q.name == "WPoc") { offWk.have = true; offWk.name = "Weekly POC"; offWk.px = q.price; offWk.dist = q.price - lastC; continue; }   // (2.39.0) its own marker, never folded into the nearest-level one
            if (DP_LVC && lastC > 0 && !dpSessPoc(q.name)) { OffLvl& o = q.price > lastC ? offUp : offDn; const double d = q.price - lastC;
                if (!o.have || std::fabs(d) < std::fabs(o.dist)) { o.have = true; o.name = dcol::compactName(klv::displayName(q.name)); o.px = q.price; o.dist = d; } }
            continue;
        }
        if (lastC > 0) lastPxLv = lastC;
        COLOR col = klColor(q.name, q.pivotOnly);                      // (2.7.1) his SessionPrices colours
        PendLbl P; P.key = "K|" + q.name;
        const bool hl = levelLiq(P, q.price);                         // (11:39 CT) high liquidity: the line 3 px across the chart
        (void)hl; (void)col;   // (2.25.0, Rassul 2026-10-24 21:05 "get rid of ... the extra line after the probability") no level line - the badge alone
        std::string odds; bool pick = false;
        const LV* lv = levelAt(mkt, (float)q.price);                // the LRA's champion odds (fresh file only)
        if (lv && !lv->label.empty()) { odds = lv->label; pick = lv->pick; }
        else if (onSig > 0 && lastC > 0) {
            double pr = otl::onTouch(q.price - lastC, onSig, 60, op.nu, op.k);
            if (pr >= 0) { char a[24]; snprintf(a, sizeof(a), op.ready ? "1h %d%%" : "1h %d%%?", (int)std::floor(100.0 * pr + 0.5)); odds = a; }
        }
        odds = spacedOdds(odds);                                      // (2.7.1) "33%  /  50%"
        // (2.7.4, Rassul 2026-10-12: the key-level badges had no price) "<price> <NAME>  <odds>", as the MenthorQ badges
        P.y = y; P.border = pick ? (COLOR)0x00FFFFFF : col;
        const dpaudit::Badge B = dpaudit::badge(mkt, q.price, klv::displayName(q.name), odds);   // (2.10.0) "ONH \xB7 AsiaHI"
        P.seg.push_back(LSeg{ B.price, false, C_INK });
        P.seg.push_back(LSeg{ B.name, true, (COLOR)dpaudit::liftForText(col) });   // his SessionPrices colour (lifted when too dark to read)
        if (!B.odds.empty()) P.seg.push_back(LSeg{ B.odds, false, C_INK });
        // (2.11.0) the compact badge + what its hover says (price, odds, liquidity) - the segments above are no longer drawn
        P.name0 = q.name; P.priceTxt = dpaudit::priceText(mkt, q.price); P.odds = odds; P.col = col; P.pick = pick; P.px = q.price;
        P.above = lastC > 0 && q.price > lastC;
        pend.push_back(P);
    }
}

void DealerProfile::drawMQLevels(const Settings& S)
{
    loadMQLevels();
    if (mql.empty() || mkt.empty()) return;
    loadLiq(mkt);                                                     // (2.8.0)
    (void)S;
    // (2.7.4) the chart's MenthorQ contract: its own symbol, the same contract under another feed's name (ESZ6 = EPZ26), or -
    // on a roll / continuous chart - the dealer file's contract, else the nearest expiry (never the back month by alphabet).
    // Levels of ANOTHER contract than the chart's are drawn at strike + the contract offset (before: at the raw strike).
    std::vector<std::string> keys; for (auto& kv : mql) keys.push_back(kv.first);
    bool shift = false;
    const std::string sym = dpaudit::pickMQSymbol(keys, root, mkt, D.chartSym, shift);
    if (sym.empty()) return;
    const std::vector<MQL>* L = &mql[sym];
    const float sh = shift ? off : 0.0f;
    RCT pane; pane.getPaneRect(false);
    long nb = getBarCount(); if (nb < 1) return;
    // (2.6.0, Rassul 2026-10-09 07:22 "i also dont see the percentages on the levels like CR") outside RTH the LRA odds file is not
    // written (its law is fitted on RTH), so the chart computes the next-60-min touch odds itself: sigma from the last 20 closes
    double onSig = 0, lastC = 0;
    const otl::OT op = otl::paramsFor(mkt.c_str());                   // the nightly champion (OnTouchParams.h)
    {
        RTARRAY cl(barClose); RTARRAYI dt(barDateTime);
        if (nb > op.win + 1) {
            double cw[64]; int k = 0;
            for (long i = nb - op.win - 1; i < nb; i++) cw[k++] = (double)cl[(int)i];
            long long per = (long long)dt[(int)nb - 1] - (long long)dt[(int)nb - 2];
            if (per <= 0 || per > 3600) per = 180;
            onSig = otl::onSigmaMin(cw, k, (int)per, op.win); lastC = (double)cl[(int)nb - 1];
        }
    }
    if (lastC <= 0) { RTARRAY cl(barClose); const double c0 = (double)cl[(int)nb - 1]; if (dpFinite(c0) && c0 > 0) lastC = c0; }   // (2.11.0) above / below price for the hover
    // (2.9.0 clean-up) the key levels' prices on this chart: a G2-G10 line shows only when it sits on one
    keyPx.clear();
    { const std::vector<klv::Merged>& K = nativeLevels(mkt); for (size_t k = 0; k < K.size(); k++) keyPx.push_back(K[k].price); }
    const double tickK = chartTick(mkt);
    for (size_t i = 0; i < L->size(); i++) {
        const MQL& q = (*L)[i];
        const float cp = q.px + sh;                                           // where it is on THIS chart
        const std::string nm0 = dpaudit::stripMQ(q.label);
        // (2.9.0) the HVL = the regime line (its tags are drawn with the Profile), found even when off screen
        if (!hvlFound && dpaudit::mqKind(q.label) == 'Y') { hvlFound = true; hvlChartPx = cp; }
        if (!DP_LVC && dpaudit::mqHiddenGex(nm0) && !dpaudit::onKeyLevel((double)cp, keyPx, tickK)) continue;   // (2.9.0) G2-G10 hidden off key levels; (2.28.0) every gamma level in the combined column
        const std::string nm = dpaudit::mqShowName(nm0);                       // (2.9.0) "CR 0D / GW 0D" -> "CR0"
        PNT pp; pp.set((int)(nb - 1), cp); short y = pp.v;
        if (y <= pane.top || y >= pane.bottom) {   // (2.28.0) the nearest level off screen above / below
            if (DP_LVC && DP_GAMMA && lastC > 0) { OffLvl& o = cp > lastC ? offUp : offDn; const double d = (double)cp - lastC;
                if (!o.have || std::fabs(d) < std::fabs(o.dist)) { o.have = true; o.name = dcol::compactName(nm); o.px = (double)cp; o.dist = d; } }
            continue;
        }
        if (lastC > 0) lastPxLv = lastC;
        // (2.7.4) green = support (PS), red = resistance (CR), yellow = HVL, cyan = the other gamma levels
        const char kind = dpaudit::mqKind(q.label);
        const COLOR col = kind == 'G' ? C_BUY : kind == 'R' ? C_SELL : kind == 'Y' ? (COLOR)0x00FACC15 : (COLOR)0x0022D3EE;
        PendLbl P; P.key = "M|" + q.label;
        const bool hl = levelLiq(P, (double)cp);                              // (11:39 CT) high liquidity: the line 3 px across the chart
        (void)hl;   // (2.25.0) no level line (gamma levels too) - the badge alone
        std::string odds;
        // (2.4.0, Rassul 2026-10-07 12:57 "start showing it now on the levels") the chance price touches this level: in the next
        // hour, by today's 0DTE expiry (when it comes before the close) and by the close; "?" until the market's numbers are proven
        const LV* lv = levelAt(mkt, cp);                                      // (2.5.0) the one-law odds first
        if (lv && !lv->label.empty()) odds = spacedOdds(lv->label);
        else {
            loadTouch(mkt);
            bool fresh = tpAt[mkt] > 0 && time(nullptr) - tpAt[mkt] < 20 * 60;    // stale odds (the bridge stopped) are not shown
            const std::vector<TP>& T = tps[mkt];
            const double tick = chartTick(mkt);   // (2.8.7, audit DP-002) the tick grid, not a relative tolerance
            for (size_t k = 0; fresh && k < T.size(); k++) {
                if (!dpaudit::sameTick(T[k].px + off, cp, tick) && !dpaudit::sameTick(T[k].px, cp, tick)) continue;
                const char* qm = T[k].proven ? "" : "?";
                if (!T[k].txt.empty()) { odds = T[k].txt; break; }                                  // (2.4.1)
                odds = "1h " + T[k].p1 + "%" + qm;
                if (!T[k].pe.empty() && T[k].pe != T[k].pc) odds += "  exp " + T[k].pe + "%" + qm;
                if (!T[k].pc.empty()) odds += "  close " + T[k].pc + "%" + qm;
                break;
            }
            // nothing fresh from the LRA (overnight): the native 60-min odds, "?" until lra.on_vwap_study proves them
            if (odds.find('%') == std::string::npos && onSig > 0 && lastC > 0) {
                double pr = otl::onTouch((double)cp - lastC, onSig, 60, op.nu, op.k);
                if (pr >= 0) { char a[24]; snprintf(a, sizeof(a), op.ready ? "1h %d%%" : "1h %d%%?", (int)std::floor(100.0 * pr + 0.5)); odds = a; }
            }
        }
        P.y = y; P.border = (lv && lv->pick) ? (COLOR)0x00FFFFFF : col;   // (2.5.0) a pick: white box
        const dpaudit::Badge B = dpaudit::badge(mkt, q.px, nm, odds);   // the strike, as MenthorQ writes it (2.9.0: CR0 merged name)
        P.seg.push_back(LSeg{ B.price, false, C_INK });
        P.seg.push_back(LSeg{ B.name, true, col });
        if (!B.odds.empty()) P.seg.push_back(LSeg{ B.odds, false, C_INK });
        // (2.11.0) the compact badge ("CR0", "HVL"); price, odds, liquidity and STALE / age go to its hover
        P.name0 = nm; P.priceTxt = dpaudit::priceText(mkt, q.px); P.odds = odds; P.col = col; P.pick = lv && lv->pick; P.px = (double)cp;
        P.above = lastC > 0 && cp > lastC;
        P.stale = nm.find(" STALE") != std::string::npos; P.hvl = kind == 'Y'; P.src = 1;   // (2.28.0) a gamma level
        pend.push_back(P);
    }
}

// (2.28.0) the order lines lsLiquidityProfile 0.60.0 tagged to a level (this chart's market and bar size): re-read when the stamp
// changes (checked at most every 500 ms), bounded, torn-safe; stale (> 20 s) / missing = no liquidity (the reason on LEVELS_COLUMN)
void DealerProfile::loadLmt()
{
    const long long now = nowMsC();
    if (cs.lmtChecked >= 0 && now >= cs.lmtChecked && now - cs.lmtChecked < 500) return;
    cs.lmtChecked = now;
    const char* up = getenv("USERPROFILE"); if (!up || mkt.empty() || cs.spb <= 0) { cs.lmtO.clear(); cs.lmtWhy = "no market"; return; }
    const std::string p = std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\LRA-LmtLevels-" + mkt + "-" + std::to_string(cs.spb) + ".txt";
    const long long st = dl::fileStamp(p);
    if (st < 0) { cs.lmtO.clear(); cs.lmtStamp = st; cs.lmtWhy = "no file (lsLiquidityProfile 0.60.0 not on this chart)"; return; }
    std::string text;
    {   std::ifstream f(p.c_str(), std::ios::binary); if (f.is_open()) { text.resize(65536); f.read(&text[0], (std::streamsize)text.size()); text.resize((size_t)f.gcount()); } }
    if (dl::fileStamp(p) != st) return;                              // torn read: next time
    std::vector<lvc::Order> o; std::string why;
    if (lvc::parseOrders(text, (long long)time(nullptr), o, why)) { cs.lmtO.swap(o); cs.lmtWhy.clear(); } else { cs.lmtO.clear(); cs.lmtWhy = why; }
    cs.lmtStamp = st;
}
double DealerProfile::atr14()
{   // the chart's 14-candle average true range (the merge tolerance; 0 when the chart is too short)
    const long nb = getBarCount();
    if (nb < 16) return 0;
    RTARRAY hi(barHigh), lo(barLow), cl(barClose);
    double s = 0; int n = 0;
    for (long i = nb - 14; i < nb; ++i) {
        const double h = hi[(int)i], l = lo[(int)i], pc = cl[(int)i - 1];
        if (!(h >= l) || !std::isfinite(pc)) continue;
        s += std::max(h - l, std::max(std::fabs(h - pc), std::fabs(l - pc))); ++n;
    }
    return n ? s / n : 0;
}
// (2.28.0) the 3 biggest gamma strikes of the grid (absolute GEX) that are not already a named level within the merge tolerance:
// a violet "GEX" row (gamma family) - the Dealer bars are off, so a big wall with no MenthorQ name stays visible
// (2.28.0, Rassul approved 13:30-13:39 CT, mockup levels_final.png) THE COMBINED LEVELS + LIQUIDITY COLUMN. Top: "DP v2.28.0" (+ STALE),
// the nearest level ABOVE the screen, the column titles; then one row per price - [rank] [liquidity bar] [chips: key, volume, gamma]
// [price] [% block] - stacked in price order without overlap (cb::stack), a short tick + leader from the true price when a row had to
// move; bottom: the nearest level BELOW the screen. Nothing outside the column; no hovers.


// (2.29.0, Rassul 2026-10-27 14:35-14:58 CT, mockups level_lines / liqrank / tag_compare) LEVEL LINES. Each level (key / volume; gamma off)
// is a thin line across the price area (right of the left Delta column to the liquidity column) with ONE badge centred on it:
// [chips: key solid, volume outlined (DPoc cyan, WPoc bright cyan solid)] [price] [odds] [liquidity rank, ringed red = offers / green =
// bids, white = #1]. Levels within the merge tolerance share one line and badge. A badge that would overlap another slides sideways
// on its own line (the line never moves). The LIQUIDITY column on the right: rank + the big limit orders within 0.5 ATR of the level,
// top 10 ranked, on the level's own line. Off-screen nearest levels as text at the top / bottom of the price area. No hovers.
// (2.36.0) <MKT>-liqlevels.csv: the rows (without the time) - one per level badge in the Key Levels column
struct DpLiqRow { std::string names; double px = 0; int side = 0; long long lots = 0; double ratio = 0; int rank = 0; bool king = false; double zlo = 0, zhi = 0; long long dist = 0; };
static std::string dpLiqBody(const std::string& mkt, const std::vector<DpLiqRow>& rows, double atr, int dec)
{
    std::string o; char b[512];
    for (const DpLiqRow& r : rows) {
        std::string nm = r.names; for (char& c : nm) if (c == ',' || c == '\n' || c == '\r') c = ' ';
        const std::string px = dpaudit::priceText(mkt, r.px);
        if (r.side == 0) snprintf(b, sizeof b, ",%s,%s,%s,NONE,0,0.00,0,0,,,,%.*f\n", mkt.c_str(), nm.c_str(), px.c_str(), dec + 2, std::isfinite(atr) ? atr : 0.0);
        else snprintf(b, sizeof b, ",%s,%s,%s,%s,%lld,%.2f,%d,%d,%s,%s,%lld,%.*f\n", mkt.c_str(), nm.c_str(), px.c_str(), r.side > 0 ? "BID" : "ASK", r.lots,
                      std::isfinite(r.ratio) ? r.ratio : 0.0, r.rank, r.king ? 1 : 0, dpaudit::priceText(mkt, r.zlo).c_str(), dpaudit::priceText(mkt, r.zhi).c_str(), r.dist, dec + 2, std::isfinite(atr) ? atr : 0.0);
        o += b; }
    return o;
}
// the time goes in front of every row; VERSION,1 first
static std::string dpLiqText(const std::string& body, long long tCtMs)
{
    std::string o = "VERSION,1\n"; const std::string t = std::to_string(tCtMs); size_t a = 0;
    while (a < body.size()) { const size_t e = body.find('\n', a); o += t + body.substr(a, (e == std::string::npos ? body.size() : e + 1) - a); if (e == std::string::npos) break; a = e + 1; }
    return o;
}
// written once a minute, or when the rows change (at most every 5 s); atomic (.tmp -> replace); a failed write keeps the old file
static bool dpLiqWrite(long long& lastMs, std::string& lastBody, std::string& why, int& writes, const std::string& mkt, const std::string& body, long long tCtMs, long long nowMs)
{
    if (mkt.empty()) { why = "no market"; return false; }
    const bool changed = body != lastBody;
    if (lastMs >= 0 && nowMs >= lastMs && !((changed && nowMs - lastMs >= 5000) || nowMs - lastMs >= 60000)) return false;
    const std::string dir = dpFlexDir() + "DealerProfile";
#ifdef _WIN32
    CreateDirectoryA(dir.c_str(), NULL);
#endif
    const std::string path = dpLiqPath(mkt), tmp = path + ".tmp";
    bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { const std::string t = dpLiqText(body, tCtMs); f.write(t.data(), (std::streamsize)t.size()); f.flush(); ok = (bool)f; } }
    lastMs = nowMs;   // a failure also waits (never retried on every repaint)
    if (ok && dpReplaceFile(tmp, path)) { lastBody = body; ++writes; why = "ok"; return true; }
    std::remove(tmp.c_str()); why = "write failed"; return false;
}
// (2.37.0) append the rank-change lines (header first when the file is new); a failed append returns false (the caller re-sends next draw)
static bool dpHistAppend(const std::string& path, const std::vector<std::string>& lines)
{
#ifdef _WIN32
    CreateDirectoryA((dpFlexDir() + "DealerProfile").c_str(), NULL);
#endif
    bool fresh = true; { std::ifstream t(path.c_str(), std::ios::binary); fresh = !t.good() || t.peek() == std::ifstream::traits_type::eof(); }
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::app); if (!f) return false;
    std::string o; if (fresh) o = std::string(lrk::historyHeader()) + "\n"; for (const std::string& l : lines) o += l + "\n";
    f.write(o.data(), (std::streamsize)o.size()); f.flush(); return (bool)f;
}
// (2.67.0) append the king's end lines (the header first when the file is new); a failed append returns false (kept, re-sent next draw)
static bool dpKingAppend(const std::string& path, const std::vector<std::string>& lines)
{
#ifdef _WIN32
    CreateDirectoryA((dpFlexDir() + "DealerProfile").c_str(), NULL);
#endif
    bool fresh = true; { std::ifstream t(path.c_str(), std::ios::binary); fresh = !t.good() || t.peek() == std::ifstream::traits_type::eof(); }
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::app); if (!f) return false;
    std::string o; if (fresh) o = "K|end_ct_s|kind L left P pulled-while-hit F filled R replaced X off-board G gone-mixed|side 1 bid -1 offer|price|lots|peak|cancelled|filled|reached|king_from_ct_s|last\n";
    for (const std::string& l : lines) o += l + "\n";
    f.write(o.data(), (std::streamsize)o.size()); f.flush(); return (bool)f;
}
// the median real level per side from lsLiquidityProfile's status line LIQ_CANDIDATES ("median bid X / offer Y lots"), read at most every 10 s
static void dpLiqMedians(double& mb, double& ma, long long& at, const std::string& mkt, long spb, long long nowMs)
{
    if (at >= 0 && nowMs >= at && nowMs - at < 10000) return;
    at = nowMs;
    std::ifstream f((dpFlexDir() + "LiquidityProfile.status-" + mkt + "-" + std::to_string(spb) + ".txt").c_str(), std::ios::binary);
    if (!f) { mb = ma = 0; return; }
    std::string t(65536, '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
    const size_t p = t.find("median bid "); if (p == std::string::npos) { mb = ma = 0; return; }
    char* e = nullptr; const double b = std::strtod(t.c_str() + p + 11, &e);
    const size_t q = t.find(" / offer ", p); double a = 0; if (q != std::string::npos && q < p + 64) a = std::strtod(t.c_str() + q + 9, nullptr);
    mb = std::isfinite(b) && b > 0 ? b : 0; ma = std::isfinite(a) && a > 0 ? a : 0;
}
// (2.39.0) the weekly POC's off-screen marker text: "^ Weekly POC 7,690.00  (+42.00)" (thousands separators); shorter forms when the column is narrow
template <class W> static std::string dpWeeklyOffText(double px, double dist, int dec, bool up, W width, int room)
{
    char b[48]; std::snprintf(b, sizeof(b), "%.*f", dec, px); std::string t = b, o; const size_t dot = t.find('.'); const size_t ip = dot == std::string::npos ? t.size() : dot;
    for (size_t i = 0; i < t.size(); ++i) { if (i > 0 && i < ip && (ip - i) % 3 == 0 && t[i - 1] != '-') o += ','; o += t[i]; }
    char d[32]; std::snprintf(d, sizeof(d), "%s%.*f", dist >= 0 ? "+" : "-", dec, std::fabs(dist));
    const std::string a = up ? "^ " : "v ";
    const std::string c1 = a + "Weekly POC " + o + "  (" + d + ")", c2 = a + "Weekly POC " + o, c3 = a + "WPOC " + o;
    if (width(c1) <= room) return c1;
    if (width(c2) <= room) return c2;
    return c3;
}
void DealerProfile::flushLines(const Settings& S)
{
    cs.badgesShown = cs.badgesDropped = 0; cs.lvcRows = cs.lvcLiq = cs.lvcMerged = cs.lvcChipsCut = 0; cs.qMovedMarks = 0;
    const bp::Box& colAll = cs.lay.levels;
    if (colAll.w() <= 0 || !cs.lay.ok) { cs.badgesDropped = (int)pend.size(); pend.clear(); if (!cs.pcbLast.empty()) { bb::bbSet(cs.pcbKey, std::string()); cs.pcbLast.clear(); } return; }
    // (2.40.0, Rassul 2026-11-01 "move the levels to the right side before the liquidity profile") the published Levels width holds BOTH: the Key
    // Levels column [colAll.l, colAll.l + kWr] then the Liquidity column [.., colAll.r]; a squeezed chart shrinks both in proportion
    const int lqzW = (LQZ_ON && LQZ_COL && DP_KEYS_RIGHT && !DP_LIQ_COL && colAll.w() >= LQZ_W + 120) ? LQZ_W : 0;   // (2.73.0) the Liq strip at the left of the published width
    if (g_lcW > 0 && !(colAll.w() >= lqzW + gexColW() + 120)) g_lcW = 0;   // (2.94.0) too narrow for all: the Liquidity Profile column waits first
    if (g_lvW > 0 && !(colAll.w() >= lqzW + gexColW() + 120)) g_lvW = 0;   // (2.93.0 review) too narrow for both: the Options Profile keeps its slot, the level strip waits
    const int gexW = (GEX_ON && DP_KEYS_RIGHT && !DP_LIQ_COL && colAll.w() >= lqzW + gexColW() + 120) ? gexColW() : 0;   // (2.85.0) no longer needs the Liq strip   // was (GEX_ON && lqzW > 0 && colAll.w() >= LQZ_W + gexColW() + 120)   // (2.79.0) the GEX column right of the Liq strip
    const int volW = (VOL_ON && VOL_COL && lqzW > 0 && colAll.w() >= LQZ_W + gexW + VOL_W + 120) ? VOL_W : 0;   // (2.81.0) the Vol column LEFT of the Liq strip ("show vol, then liq, then gamma")
    const int vL = colAll.l, qL = colAll.l + volW;   // (2.81.0) Vol [vL, qL), Liq [qL, qL + lqzW), GEX [qL + lqzW, kL)
    const int kWr = DP_KEYS_RIGHT ? (DP_LIQ_COL ? std::max(60, (int)((long long)colAll.w() * DP_KEYS_RW / (DP_KEYS_RW + DP_LQ_RW))) : colAll.w() - volW - lqzW - gexW) : 0;   // (2.79.0) - the GEX column   // (2.71.0) no Liquidity column: the Key Levels column is the whole published width
    bp::Box col = colAll; if (DP_KEYS_RIGHT) col.l = colAll.l + volW + lqzW + gexW + kWr;
    RCT pane; pane.getPaneRect(false);
    const long nb = getBarCount();
    const int kf = S.badgeFont, sf = std::max(8, kf - 1);
    const int bh = dcol::textPx(kf) + 4;
    const COLOR C_COL = 0x000B0F19, C_HEAD = 0x0064748B, C_AMBER = 0x00FBBF24, C_GREYC = 0x0094A3B8, C_CYAN = 0x0022D3EE, C_CYANB = 0x00A5F3FC;
    // (2.30.0, 2026-10-28, Rassul 19:08 CT "on the left we have liquidity profile top 10 levels ... in the middle we have the key levels and volume
    // levels, we can put the rank on the left of the badge") the LIQUIDITY column sits at the pane's LEFT edge (ColumnBoard 1.6.0); the level
    // lines run from it across the price area to the LMT F column
    const bool leftCol = cb::LEVELS_LEFT;
    const bool outerCol = !leftCol && cb::LEVELS_OUTER;   // (2.31.0) the column right of the Delta Profile: the badges / lines stay in the price area
    // (2.33.0, Rassul 12:16 CT "a column for levels and move all the level badges in the levels column") THE KEY LEVELS COLUMN at the pane's
    // LEFT edge: [kL, kR], the HOD/LOD table (lsHodLod 2.10.0) docked at its top - the column is as wide as the table when the table is wider
    bdk::Box hb; long long hms = -1; bool hbOn = false;
    if (bdk::peekHodLod(cs.sym, cs.spb, cs.chart, hb, hms) && bdk::valid(hb)) { const long long nm = dpNowMs(); hbOn = nm >= hms && nm - hms <= 10000; }
    const int kL = DP_KEYS_RIGHT ? colAll.l + volW + lqzW + gexW : (int)pane.left + 1;
    if (!cs.sym.empty()) {   // (2.92.0) the slot for lsOptionsProfile [colAll.l + volW + lqzW, kL) published back (empty = no room this draw)
        std::string v;   /* (review) written only when the slot changes; the stamp is kept from the first write (the reader accepts any age) */
        std::string vl;   // (2.93.0) the level strip's slot right of it: [options right, kL)
        std::string vc;   // (2.94.0) lsLiquidityColumn's slot LEFT of the Options Profile: [colAll.l + volW + lqzW, + its width)
        const bool slots = gexW > 0 && !OPT_COLS && OVOL_ON && !LMT_COLS;
        const int lcw = (slots && g_lcW > 0 && gexW >= g_lcW + g_optW + g_lvW) ? g_lcW : 0;
        const bool optOn = slots && g_optW > 0 && gexW >= lcw + g_optW, lvOn = slots && g_lvW > 0 && gexW >= lcw + g_optW + g_lvW;
        const int base = colAll.l + volW + lqzW, optL = base + lcw, optR = optL + (optOn ? g_optW : 0);
        if (lcw > 0) { bb::Rect r; r.l = base; r.r = optL; r.t = (int)pane.top; r.b = (int)pane.bottom; vc = bb::encBanner(1, r); }
        if (optOn) { bb::Rect r; r.l = optL; r.r = lvOn ? optR : kL; r.t = (int)pane.top; r.b = (int)pane.bottom; v = bb::encBanner(1, r); }
        if (lvOn) { bb::Rect r; r.l = optR; r.r = kL; r.t = (int)pane.top; r.b = (int)pane.bottom; vl = bb::encBanner(1, r); }
        if (vc != cs.lcrLast) { cs.lcrLast = vc; bb::bbSet(bb::key("LRA_LCR_", cs.sym, cs.spb, cs.chart), vc); }
        if (v != cs.oprLast) { cs.oprLast = v; bb::bbSet(bb::key("LRA_OPR_", cs.sym, cs.spb, cs.chart), v); }
        if (vl != cs.lvrLast) { cs.lvrLast = vl; bb::bbSet(bb::key("LRA_LVR_", cs.sym, cs.spb, cs.chart), vl); } }   // (2.73.0) + the Liq strip   // (2.40.0) right of the price area, left of the Liquidity column
    // (2.34.0, Rassul 12:50 CT "the hod lod should be on the right of the level column not in it ... on the bottom left next to the levels column")
    // the table docks RIGHT of the column at the bottom (lsHodLod 2.11.0 / ColumnBoard 1.9.1): the column keeps its own width and full height
    int kW = DP_KEYS_W;
    const bool hbDocked = hbOn && hb.l >= kL + kW && hb.l <= kL + kW + 12 && hb.b > (pane.top + pane.bottom) / 2;
    if (DP_KEYS_RIGHT) kW = kWr;
    else { kW = std::min(kW, std::max(cb::keysRange().lo, ((int)pane.right - (int)pane.left) / 3)); kW = std::max(cb::keysRange().lo, std::min(cb::keysRange().hi, kW)); }
    const int kR = kL + kW;
    if (DP_KEYS_RIGHT) {   // (2.40.0) no LEFT Key Levels column any more: the board key is cleared (once per chart) so no plugin keeps out of the left edge
        if (!cs.keysCleared || cs.keysSym != cs.sym || cs.keysSpb != cs.spb || cs.keysChart != cs.chart) { if (!cs.sym.empty()) cb::clearKeys(cs.sym, cs.spb, cs.chart); cs.keysCleared = true; }
        cs.keysPosted = false; cs.keysSym = cs.sym; cs.keysSpb = cs.spb; cs.keysChart = cs.chart;
    } else {
    if (cs.keysPosted && (cs.keysSym != cs.sym || cs.keysSpb != cs.spb || cs.keysChart != cs.chart)) cb::clearKeys(cs.keysSym, cs.keysSpb, cs.keysChart);
    cb::publishKeys(cs.sym, cs.spb, cs.chart, dpNowMs(), kW); cs.keysPosted = !cs.sym.empty(); cs.keysSym = cs.sym; cs.keysSpb = cs.spb; cs.keysChart = cs.chart;
    }
    cs.keysW = kW; cs.keysL = kL; cs.keysDocked = hbDocked; cs.keysMoved = cs.keysOddsCut = cs.keysRankChips = cs.keysNameCut = 0; cs.keysOut = cs.keysCapped = cs.keysBot = cs.keysEdgeRow = 0; cs.keysEdgeUp.clear(); cs.keysEdgeDn.clear(); cs.vwapBadges = cs.keysFiltered = cs.zeroDte = cs.lqGapMax = cs.rankByName = 0;
    const int xL = DP_KEYS_RIGHT ? (int)pane.left + 2 : cb::KEYS_LEFT ? kR + 3 : (leftCol ? col.r + 3 : ((cb::DELTA_LEFT && cs.lay.delta.w() > 0) ? cs.lay.delta.r + 3 : pane.left + 2));
    const int xR = (leftCol || outerCol) ? ((cs.lay.big.w() > 0 ? cs.lay.big.l : cs.lay.priceRight) - 2) : col.l - 1;
    if (cb::KEYS_LEFT) {   // (2.36.1, Rassul 18:24 CT "you shouldn't be able to see the background") the Key Levels column's ground: SOLID, the chart
        // background colour, the FULL column (pane left edge .. kR, pane top .. bottom; no HOD/LOD cut-out - that table docks right of the column and
        // draws after this indicator), first in this pass and before the narrow-chart return; badges / odds / ticks draw on top
        // was (2.33.0) C_COL, cut around the docked HOD/LOD table, only when the price area was 120 px+
        cs.keysBg = getBackgroundColor();
        box((short)(DP_KEYS_RIGHT ? kL : (int)pane.left), (short)pane.top, (short)kR, (short)pane.bottom, cs.keysBg);
        line((short)kR, (short)pane.top, (short)kR, (short)pane.bottom, 0x00334155, 1);
        if (DP_KEYS_RIGHT) line((short)kL, (short)pane.top, (short)kL, (short)pane.bottom, 0x00334155, 1);   // (2.40.0) its left edge faces the price area   // (2.34.0) full height (the table is right of it)
    }
    if (volW > 0) {   // (2.81.0) THE VOL COLUMN [vL, qL): the chart ground, the highest volume nodes as cyan price / ratio badges (1 entry, 2 exits)
        const COLOR vbg = getBackgroundColor(); box((short)vL, (short)pane.top, (short)qL, (short)pane.bottom, vbg);
        line((short)vL, (short)pane.top, (short)vL, (short)pane.bottom, 0x00334155, 1);
        cs.vxDrawn = 0; const int zf = std::max(10, sf), th = dcol::textPx(zf);
        if (nb > 0) { std::vector<std::pair<int, int> > used;
            for (const gxc::Mark& m : cs.vx.marks()) { PNT a; a.set((int)nb - 1, (float)m.px); const int y = (int)a.v, need = 2 * (th + 1) + 2;
                const int y0 = y - need / 2, y1 = y0 + need; if (y0 < (int)pane.top || y1 > (int)pane.bottom) continue;
                bool clash = false; for (const auto& u : used) if (y0 < u.second && u.first < y1) clash = true;
                if (clash) continue;
                used.push_back(std::make_pair(y0, y1));
                const int x0 = vL + 3, x1 = qL - 3;
                if (!muteDraw) { RCT r; r.set((short)x0, (short)y0, (short)x1, (short)y1); r.draw(1, C_CYAN, C_CYAN, DRAW_OPAQUE, PAT_SOLID); }
                const std::string l1 = gxc::priceText(m.px, cs.lqzTick), l2 = m.ratioText(); const int cx = (x0 + x1) / 2, ym = (y0 + y1) / 2, zh = th + 1;
                textLJ((short)(cx - textW(l1.c_str(), zf, true) / 2), (short)(ym - zh / 2), l1.c_str(), (COLOR)0x00000000, zf, true);
                textLJ((short)(cx - textW(l2.c_str(), zf, false) / 2), (short)(ym + zh / 2), l2.c_str(), (COLOR)0x00000000, zf, false);
                ++cs.vxDrawn; } } }
    if (lqzW > 0) {   // (2.73.0) THE LIQ STRIP [colAll.l, kL): the chart ground, then each ENT / EXIT zone as a box at its prices, 2 lines inside
        const COLOR gbg = getBackgroundColor(); const int lqR = qL + lqzW; box((short)qL, (short)pane.top, (short)lqR, (short)pane.bottom, gbg);
        line((short)qL, (short)pane.top, (short)qL, (short)pane.bottom, 0x00334155, 1);
        cs.lqzDrawn = 0; const double tk = cs.lqzTick; const int zf = std::max(10, sf), zh = dcol::textPx(zf) + 1;
        if (tk > 0 && nb > 0) {
            std::vector<std::pair<int, int> > used;   // y ranges already drawn (never two zone boxes on top of each other)
            for (const lqz::Zone& z : cs.lqz.shown()) {
                PNT a; a.set((int)nb - 1, (float)((double)(z.hi + 1) * tk)); PNT b; b.set((int)nb - 1, (float)((double)z.lo * tk));
                int y0 = std::min((int)a.v, (int)b.v), y1 = std::max((int)a.v, (int)b.v); const int need = 2 * zh + 2;
                if (y1 - y0 < need) { const int m = (y0 + y1) / 2; y0 = m - need / 2; y1 = y0 + need; }
                if (y0 < (int)pane.top || y1 > (int)pane.bottom) continue;
                bool clash = false; for (const auto& u : used) { if (y0 < u.second && u.first < y1) clash = true; }
                if (clash) continue;
                used.push_back(std::make_pair(y0, y1));
                const bool bidSide = z.side == 0, solid = z.solid();   // (2.75.0) + confirmed by the market's read   // bids green (buyers), offers red (sellers); proven = solid
                const COLOR fill = bidSide ? (solid ? (COLOR)0x0022C55E : (COLOR)0x0014532D) : (solid ? (COLOR)0x00EF4444 : (COLOR)0x007F1D1D);
                const COLOR ink = solid ? (COLOR)0x00000000 : (COLOR)0x00F8FAFC, edge = bidSide ? (COLOR)0x0022C55E : (COLOR)0x00EF4444;
                const int x0 = qL + 3, x1 = lqR - 3;
                if (!muteDraw) { RCT r; r.set((short)x0, (short)y0, (short)x1, (short)y1); r.draw(1, edge, fill, DRAW_OPAQUE, PAT_SOLID); }
                const bool spot = z.lo == z.hi && !z.retest;   // (2.81.0) a one-price spot / exit: the price on line 1, the ratio on line 2
                char rb[16]; std::snprintf(rb, sizeof rb, "%.1fx", z.ratio);
                const std::string l1 = spot ? gxc::priceText((double)z.lo * tk, tk) : z.line1(), l2 = spot ? std::string(rb) : z.line2(); const int cx = (x0 + x1) / 2, ym = (y0 + y1) / 2;
                textLJ((short)(cx - textW(l1.c_str(), zf, true) / 2), (short)(ym - zh / 2), l1.c_str(), ink, zf, true);
                textLJ((short)(cx - textW(l2.c_str(), zf, false) / 2), (short)(ym + zh / 2), l2.c_str(), ink, zf, false);
                ++cs.lqzDrawn; } } }
    if (OVOL_ON && (gexW > 0 || !OPT_COLS)) { MuteGuard mgOpt(muteDraw, muteDraw || !OPT_COLS);   // (2.85.0) THE FOUR PROFILE COLUMNS [qL + lqzW, kL), 90 px each, what is NEW in this pullback first (Rassul 16:46 "limt since rly and opt since rly as
        // the first two columns"): LMT SINCE RLY | OPT SINCE RLY | LIMITS | OPT VOL. Bars face price, the amount right-justified inside, the ratio (x the median row) left of the bar;
        // colour AND text by intensity (under 1.0x / 1.5x / 2.0x / 2.0x+); the biggest row outlined; "?" on the top row of the two "since" columns until proven.
        // Options columns fade when the MenthorQ grid is 10+ min old and hide at 30+ min or when MenthorQ is signed out (header says so).
        // (2.89.0) no limit columns (LMT_COLS false): Opt since | Opt Vol from c0
        const int c0 = qL + lqzW, c1 = LMT_COLS ? c0 + OVOL_COL : c0, c2 = c1 + OVOL_COL, c3 = c2 + OVOL_COL, c4 = (int)kL; const COLOR gbo = getBackgroundColor();
        box((short)c0, (short)pane.top, (short)c4, (short)pane.bottom, gbo);
        for (int x : { c0, c1, c2, c3 }) if (LMT_COLS || x == c0 || x == c2) line((short)x, (short)pane.top, (short)x, (short)pane.bottom, 0x00334155, 1);
        cs.ovDrawnT = cs.ovDrawnA = cs.lmDrawnA = cs.lmDrawnT = 0; const int zf = std::max(10, sf), th = dcol::textPx(zf);
        // the Rly extreme candle in CT (the chart clock minus the clock setting) - the options "since" point
        long long tExt = 0;
        {   const gxc::Ctx g = cs.vx.context();
            if (g.dir != 0 && g.id > 0) { struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)g.id, &t);
                if (t.tm_year > 100) tExt = ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec) - (long long)(cfg.clock * 60.0); } }
        if (cs.ovCacheStamp != loadedStamp || cs.ovCacheExt != tExt) {   // the options columns rebuilt only when the file or the Rly changes, never per draw
            cs.ovCacheStamp = loadedStamp; cs.ovCacheExt = tExt; cs.ovT = ovl::today(ovh, (double)off); cs.ovA = ovl::added(ovh, tExt, (double)off); }
        const ovl::Col& T = cs.ovT; const ovl::Col& A = cs.ovA;
        const long long cts = ctNowSec(); const long long ageS = (ovh.ok() && cts > 0) ? cts - ovh.t.back() : -1;
        // (2.87.0) MenthorQ closed: not trading now (weekday outside 08:30-15:15 CT, or the weekend) and the last grid is from 13:00 CT or later of the
        // last trading day - its age is the close, not a problem (grey "MQ closed", no red)
        bool mqClosed = false;
        if (ovh.ok() && cts > 0) { const long long dN = cts / 86400, sN = cts % 86400, dG = ovh.t.back() / 86400, sG = ovh.t.back() % 86400;
            auto wd = [](long long d) { return (int)(((d % 7) + 11) % 7); };   // 0 = Sunday (day 0 = 1970-01-01, a Thursday)
            const bool wkNow = wd(dN) >= 1 && wd(dN) <= 5, open = wkNow && sN >= 8 * 3600 + 30 * 60 && sN < 15 * 3600 + 15 * 60;
            long long last = dN; if (!(wkNow && sN >= 15 * 3600)) { last = dN - 1; while (wd(last) == 0 || wd(last) == 6) --last; }
            mqClosed = !open && dG == last && sG >= 13 * 3600; }
        const bool mqOut = mqState == "signed-out", mqStale = ageS > 1800 && !mqClosed, mqOld = ageS > 600 && !mqClosed;
        cs.ovWhy = mqOut ? std::string("MenthorQ signed out") : !T.ok ? T.why : !A.ok ? A.why : A.why.empty() ? std::string("since the Rly high") : A.why;
        if (ageS >= 0) cs.ovWhy += ",grid " + std::to_string(ageS / 60) + " min old";
        // the price scale of the last bar: pixels per tick and the visible ticks
        const double tk = cs.lqzTick > 0 ? cs.lqzTick : 0; double pxPerTick = 0; long long visLo = 0, visHi = -1;
        if (nb > 0 && tk > 0) { RTARRAY bc(barClose); const double cl = (long)bc.count >= nb ? (double)bc[nb - 1] : 0;
            if (dpFinite(cl) && cl > 0) { PNT a; a.set((int)nb - 1, (float)cl); PNT b2; b2.set((int)nb - 1, (float)(cl + 100 * tk)); pxPerTick = std::fabs((double)a.v - (double)b2.v) / 100.0;
                if (pxPerTick > 0) { const long long ct0 = (long long)std::llround(cl / tk); visHi = ct0 + (long long)((a.v - (double)pane.top) / pxPerTick) + 1; visLo = ct0 - (long long)(((double)pane.bottom - a.v) / pxPerTick) - 1; } } }
        const int yTop = (int)pane.top + th + 8;
        // one bar: [cl, cr) column, y centre, height h, the amount, the ratio, top / "?", the full colour
        auto bar = [&](int cl, int cr, int y, int h, double val, double ratio, bool top, bool q, COLOR full, double wFrac, int tierCap, const char* tag = nullptr) {
            const int t = std::min(lmc::tier(ratio), tierCap); const COLOR fill = (COLOR)lmc::blend((unsigned)full, (unsigned)gbo, t), ink = (COLOR)lmc::textColour(t);
            const std::string amt = ovl::amountText(val), rt = ovl::ratioText(ratio, q && top); const int aw = textW(amt.c_str(), zf, true), rw = textW(rt.c_str(), zf, false);
            const bool txt = h >= th - 2; const int bx1 = cr - 3, room = std::max(4, bx1 - (cl + 3) - (txt ? rw + 4 : 0)), tagW = (tag && txt) ? textW(tag, zf, true) + 6 : 0;
            int w = (int)((double)room * wFrac + 0.5); if (txt) w = std::max(w, aw + 6 + (tagW ? tagW + 3 : 0)); w = std::max(2, std::min(w, room)); const int bx0 = bx1 - w;
            if (!muteDraw) { RCT r; r.set((short)bx0, (short)(y - h / 2), (short)bx1, (short)(y + h / 2)); r.draw(top ? 2 : 1, top ? (COLOR)0x00F8FAFC : fill, fill, DRAW_OPAQUE, PAT_SOLID); }
            if (txt) { textRJ((short)(bx1 - 3), (short)y, amt.c_str(), ink, zf, true); if (bx0 - 3 - rw >= cl + 2) textRJ((short)(bx0 - 3), (short)y, rt.c_str(), ink, zf, false); }
            if (tagW && bx0 + 2 + tagW < bx1 - aw - 4) {   // (2.86.0) the PS (green) / CR (red) badge inside the bar, at its left
                const COLOR tc = tag[0] == 'P' ? (COLOR)0x0016A34A : (COLOR)0x00DC2626; box((short)(bx0 + 2), (short)(y - h / 2 + 1), (short)(bx0 + 2 + tagW), (short)(y + h / 2 - 1), tc);
                textC((short)(bx0 + 2 + tagW / 2), (short)y, tag, (COLOR)0x00FFFFFF, zf, true); ++cs.psDrawn; } };
        // the limit columns from the 5-second counts
        auto limCol = [&](bool added, int cl, int cr, int& drawn) {
            if (pxPerTick <= 0 || visHi < visLo) return; const int tpr = lmc::ticksPerRow(pxPerTick, th + 2);
            const std::vector<lmc::Row> R = lmc::rows(cs.lm, added, visLo, visHi, tpr); long long mx = 0; for (const lmc::Row& x : R) mx = std::max(mx, x.val); if (mx <= 0) return;
            const int h = std::max(3, std::min(th + 4, (int)(tpr * pxPerTick * 0.84)));
            for (const lmc::Row& x : R) { PNT p; p.set((int)nb - 1, (float)(((double)x.lo + (x.ticks - 1) / 2.0) * tk)); const int y = (int)p.v; if (y < yTop || y > (int)pane.bottom - 2) continue;
                bar(cl, cr, y, h, (double)x.val, x.ratio, x.top, added, x.side == 0 ? (COLOR)0x0022C55E : (COLOR)0x00EF4444, (double)x.val / (double)mx, 3); ++drawn; } };
        // the options columns from the cached rows
        auto optCol = [&](const ovl::Col& c, int cl, int cr, COLOR full, bool q, int& drawn, double psPx, double crPx) {
            if (!c.ok || nb <= 0 || mqOut || mqStale) return; const int cap = mqOld ? 0 : 3;   // 10+ min old: faint only
            std::vector<std::pair<int, const ovl::Bar*> > vis; double mx = 0;
            for (const ovl::Bar& b : c.bars) { if (!(b.val > 0)) continue; PNT p; p.set((int)nb - 1, (float)b.px); const int y = (int)p.v; if (y < yTop || y > (int)pane.bottom - 2) continue; vis.push_back(std::make_pair(y, &b)); mx = std::max(mx, b.val); }
            if (vis.empty() || !(mx > 0)) return;
            int gap = 1000; for (size_t i = 1; i < vis.size(); ++i) gap = std::min(gap, std::abs(vis[i].first - vis[i - 1].first));
            const int h = std::max(4, std::min(th + 4, (int)(gap * 0.8)));
            for (const auto& vy : vis) { const double bp = vy.second->px; const char* tg = (psPx > 0 && std::fabs(bp - psPx) < 1e-6) ? "PS" : (crPx > 0 && std::fabs(bp - crPx) < 1e-6) ? "CR" : nullptr;
                bar(cl, cr, vy.first, h, vy.second->val, vy.second->ratio, vy.second->top, q, full, vy.second->val / mx, cap, tg); ++drawn; } };
        // (2.86.0) PS / CR: the biggest ADDED strike inside the Rly / Cob wave at or below price (put support) and above it (call resistance)
        const gxc::Ctx gw = cs.vx.context(); double lastPx = 0; { RTARRAY bc2(barClose); if (nb > 0 && (long)bc2.count >= nb) lastPx = (double)bc2[nb - 1]; }
        int psI = -1, crI = -1;
        // (2.90.0, Rassul 2026-12-07 15:50 CT "go" - CL 12-07: the 82.00 strike (599 since the low, 6.1x) held three pullbacks but sat 2 cents under
        // the Rly's low 82.02, outside the wave) a strike up to PS_PAD_ATR x ATR past the Rly / Cob extreme still counts (the pullback study's +-0.25 ATR band)
        const double pickPad = (cs.lf && tk > 0) ? PS_PAD_ATR * cs.lf->tb.atr() * tk : 0.0;
        const double extPad = gw.dir > 0 ? gw.ext + pickPad : gw.ext - pickPad;
        if (A.ok && A.why.empty() && gw.dir != 0 && dpFinite(lastPx) && lastPx > 0 && !mqOut && !mqStale) { psI = ovl::pickStrike(A, lastPx, gw.org, extPad, true); crI = ovl::pickStrike(A, lastPx, gw.org, extPad, false); }
        const double psPx = psI >= 0 ? A.bars[(size_t)psI].px : 0, crPx = crI >= 0 ? A.bars[(size_t)crI].px : 0;
        // (2.86.0) LMT CHANGE: the last closed candle, per row the bigger side: green bids / red offers added (+), grey pulled (-), "F72" = lots filled there
        auto chgCol = [&](int cl, int cr, int& drawn) {
            if (pxPerTick <= 0 || visHi < visLo || !cs.chgLast.ok) return;
            const int tpr = lmc::ticksPerRow(pxPerTick, th + 2);
            const std::vector<lmc::CRow> R = lmc::chgColumn(cs.chgLast, visLo, visHi, tpr); long long mx = 0; std::vector<long long> mags;
            for (const lmc::CRow& x : R) { mx = std::max(mx, std::llabs(x.net)); if (x.net != 0) mags.push_back(std::llabs(x.net)); } if (mx <= 0) return;
            const double med = pbr::medianPos(mags); const int h = std::max(3, std::min(th + 4, (int)(tpr * pxPerTick * 0.84)));
            for (const lmc::CRow& x : R) { if (x.net == 0) continue; PNT pp; pp.set((int)nb - 1, (float)(((double)x.lo + (x.ticks - 1) / 2.0) * tk)); const int y = (int)pp.v; if (y < yTop || y > (int)pane.bottom - 2) continue;
                const bool add = x.net > 0; const COLOR full = add ? (x.side == 0 ? (COLOR)0x0022C55E : (COLOR)0x00EF4444) : (COLOR)0x006B7280;
                const int t = add ? lmc::tier(med > 0 ? (double)x.net / med : 0) : 1; const COLOR fill = (COLOR)lmc::blend((unsigned)full, (unsigned)gbo, t), ink = add ? (COLOR)lmc::textColour(t) : (COLOR)0x00E5E7EB;
                const std::string amt = (add ? "+" : "") + pbr::num(x.net); const int aw = textW(amt.c_str(), zf, true); const bool txt = h >= th - 2;
                const std::string fl = x.fill > 0 ? "F" + pbr::num(x.fill) : std::string(); const int fw = fl.empty() ? 0 : textW(fl.c_str(), zf, false) + 4;
                const int bx1 = cr - 3, room = std::max(4, bx1 - (cl + 3) - fw); int w = (int)((double)room * (double)std::llabs(x.net) / (double)mx + 0.5); if (txt) w = std::max(w, aw + 6); w = std::max(2, std::min(w, room)); const int bx0 = bx1 - w;
                if (!muteDraw) { RCT r; r.set((short)bx0, (short)(y - h / 2), (short)bx1, (short)(y + h / 2)); r.draw(1, fill, fill, DRAW_OPAQUE, PAT_SOLID); }
                if (txt) { textRJ((short)(bx1 - 3), (short)y, amt.c_str(), ink, zf, true); if (fw && bx0 - fw >= cl + 1) textRJ((short)(bx0 - 3), (short)y, fl.c_str(), C_AMBER, zf, false); }
                ++drawn; } };
        if (LMT_COLS) chgCol(c0, c1, cs.lmDrawnA);
        optCol(A, c1, c2, (COLOR)0x00F59E0B, false, cs.ovDrawnA, psPx, crPx);   // (2.86.1, Rassul 21:31 CT "get rid of the question mark") no "?" on the top added strike
        optCol(T, c2, c3, (COLOR)0x003B82F6, false, cs.ovDrawnT, psPx, crPx);
        if (LMT_COLS) limCol(false, c3, c4, cs.lmDrawnT);
        // headers: the options headers carry the MenthorQ state (red when signed out, the grid's age when old)
        char ag[24] = ""; if (ageS >= 600) { if (ageS >= 3600) std::snprintf(ag, sizeof ag, " %lldh", ageS / 3600); else std::snprintf(ag, sizeof ag, " %lldm", ageS / 60); }   // (2.86.2) hours past 60 min
        const char* since = gw.dir < 0 ? "Opt since Lo" : "Opt since Hi";   // (2.86.2) a stale grid: "MQ 6h old" (the 2.86.1 "MQ stale 362m" ran into the next column's header)
        if (mqClosed) ag[0] = 0;   // (2.87.0)
        const std::string h1 = mqOut ? std::string("MQ: log in") : mqClosed ? std::string("MQ closed") : mqStale ? std::string("MQ") + ag + " old" : std::string(since) + ag;
        const std::string h3 = mqOut ? std::string("MQ: log in") : mqClosed ? std::string("MQ closed") : mqStale ? std::string("MQ") + ag + " old" : std::string("Opt Vol") + ag;
        const COLOR hc = (mqOut || mqStale) ? (COLOR)0x00EF4444 : C_HEAD;
        if (LMT_COLS) textLJ((short)(c0 + 4), (short)(pane.top + 4 + th / 2), cs.chgLast.ok ? "Lmt change" : "Lmt change -", C_HEAD, zf, true);
        textLJ((short)(c1 + 4), (short)(pane.top + 4 + th / 2), h1.c_str(), hc, zf, true);
        textLJ((short)(c2 + 4), (short)(pane.top + 4 + th / 2), h3.c_str(), hc, zf, true);
        if (LMT_COLS) textLJ((short)(c3 + 4), (short)(pane.top + 4 + th / 2), "Limits", C_HEAD, zf, true);
        // (2.86.0) the PS / CR dashed lines from the Rly / Cob extreme candle to the last candle (no text: the badges and the Options box carry it)
        long long extIdx = -1; { RTARRAYI bt3(barDateTime); if (gw.id > 0) for (long j = std::min<long>(nb, (long)bt3.count) - 1; j >= 0 && j >= nb - 400; --j) if ((long long)bt3[j] == gw.id) { extIdx = j; break; } }
        if (extIdx >= 0 && !muteDraw) for (int q = 0; q < 2; ++q) { const double kp = q ? crPx : psPx; if (!(kp > 0)) continue;
            PNT a; a.set((int)extIdx, (float)kp); PNT b; b.set((int)nb - 1, (float)kp); const int y = (int)a.v; if (y < (int)pane.top + 2 || y > (int)pane.bottom - 2) continue;
            const int x0 = std::max((int)pane.left, (int)a.h), x1 = std::min((int)qL - 4, (int)b.h + 6); const COLOR lc = q ? (COLOR)0x00EF4444 : (COLOR)0x0022C55E;
            for (int x = x0; x < x1; x += 12) line((short)x, (short)y, (short)std::min(x + 7, x1), (short)y, lc, 1); }
        // (2.86.0) THE TWO READ BOXES, bottom centre of the candles, side by side (above the Cob box when it is there)
        cs.pbWhy = "no Rly / Cob";
        if (gw.dir != 0 && nb > 2) {
            const int dot = 0xB7; const std::string D(1, (char)dot);
            auto ctMinOf = [&](long long dt) { struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)dt, &t); return t.tm_year > 100 ? (int)(t.tm_hour * 60 + t.tm_min - (int)std::lround(cfg.clock)) : -1; };
            const int readMin = cs.chgLast.ok ? ctMinOf(cs.chgLast.barT) : -1; const std::string when = readMin >= 0 ? " " + D + " " + pbr::clock12(readMin) : std::string();
            const pbr::PxText PT = [&](long long t) { return gxc::priceText((double)t * tk, tk); };
            // the zone: the Wave POC P (lsSweepCobZig LRA_WPC_) with the PS strike when within 0.5 ATR
            double pP = 0; { std::string v; if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_WPC_", cs.sym, cs.spb, cs.chart), v) && v.size() < 200) { const size_t bar0 = v.find('|'); long long st = -1;
                if (bar0 != std::string::npos && bb::num(v.substr(0, bar0), st)) { const std::vector<std::string> f = bb::split(v.substr(bar0 + 1), ',', 6); long long d = 0;
                    if (f.size() == 6 && bb::num(f[0], d) && d == gw.dir) { char* e = nullptr; const double x = std::strtod(f[1].c_str(), &e); if (e && *e == 0 && dpFinite(x) && x > 0) pP = x; } } } }
            const double atrPx = cs.lf ? cs.lf->tb.atr() * tk : 0.0; const pbr::Zone z = pbr::zone(pP, psPx, atrPx);
            std::string h1b = "Limits"; if (z.ok) h1b += std::string(" ") + D + (gw.dir > 0 ? " buy zone " : " sell zone ") + pbr::zoneText(z, tk, PT) + " " + pbr::zoneState(z, gw.dir, lastPx, tk);
            pbr::Box L;
            if (cs.chgLast.ok && pxPerTick > 0) {
                const int tpr = lmc::ticksPerRow(pxPerTick, th + 2); std::vector<long long> bvB, bvA;
                for (size_t q = cs.chgHist.size(); q-- > 0 && bvB.size() < (size_t)pbr::BASE_BARS;) { const lmc::Chg& c = cs.chgHist[q]; if (gw.id > 0 && c.barT > gw.id) continue; bvB.push_back(lmc::biggestAdded(c, 0, tpr)); bvA.push_back(lmc::biggestAdded(c, 1, tpr)); }
                if (bvB.size() < 3) { bvB.clear(); bvA.clear(); for (size_t q = 0; q + 1 < cs.chgHist.size(); ++q) { bvB.push_back(lmc::biggestAdded(cs.chgHist[q], 0, tpr)); bvA.push_back(lmc::biggestAdded(cs.chgHist[q], 1, tpr)); } }
                L = pbr::limitsBox(cs.chgLast, tpr, tk, pbr::medianPos(bvB), pbr::medianPos(bvA), PT, h1b + when); }
            else { L.head = h1b; pbr::Line l; l.text = "order-book change after the first full candle"; L.lines.push_back(l); }
            pbr::Box O; O.head = std::string("Options ") + D + (gw.dir > 0 ? " strikes since the high" : " strikes since the low") + when;
            {   auto strikeLine = [&](int i, bool puts) { pbr::Line l; l.col = 0; const std::string nm = puts ? "Put support" : "Call resistance";
                    if (mqOut) { l.text = nm + ": MenthorQ signed out"; return l; } if (mqStale) { l.text = nm + ": MenthorQ grid stale"; return l; }
                    if (i < 0) { l.text = nm + (A.ok && A.why.empty() ? ": none inside the wave" : ": no grid since the high yet"); return l; }
                    const ovl::SideRead r = ovl::sideRead(ovh, (size_t)i, tExt, puts); l.text = ovl::sideLine(puts, gxc::priceText(A.bars[(size_t)i].px, tk), r, gw.dir > 0, D.c_str());
                    if (r.ok && r.split && r.why.empty() && r.word > 0) l.col = puts ? 1 : -1;
                    return l; };
                O.lines.push_back(strikeLine(crI, false)); O.lines.push_back(strikeLine(psI, true)); }
            // layout: room = the candles' area (the pane's left to the Liq strip), each box up to 460 px; bottom on the pane or on top of the Cob box
            const int L0 = (int)pane.left + 4, R0 = (int)qL - 6, gap = 10, W = std::min(460, (R0 - L0 - gap) / 2), lh = th + 3, pad = 5;
            if (W >= 200) {
                const int cx = (L0 + R0) / 2; int bottom = (int)pane.bottom - 4;
                { std::string v; bb::Rect rc; const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
                  if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_CBB_", cs.sym, cs.spb, cs.chart), v) && bb::decBanner(v, ms, rc) && rc.r > cx - gap / 2 - W && rc.l < cx + gap / 2 + W && rc.t > (int)pane.top + 40) bottom = std::min(bottom, rc.t - 6); }
                const pbr::TextW tw0 = [&](const std::string& t) { return textW(t.c_str(), zf, false); };
                const int numW = textW("3 ", zf, true) + 2, txtW = W - 2 * pad - numW;
                std::vector<std::vector<std::pair<std::string, int> > > wr(2);   // per box: (text, colour) rows, the first row of a line keeps its number
                std::vector<std::vector<int> > first(2); const pbr::Box* BX[2] = { &L, &O };
                for (int b = 0; b < 2; ++b) for (size_t i = 0; i < BX[b]->lines.size(); ++i) { const std::vector<std::string> ww = pbr::wrap(BX[b]->lines[i].text, txtW, tw0);
                    for (size_t k = 0; k < ww.size() && k < 3; ++k) { wr[b].push_back(std::make_pair(ww[k], BX[b]->lines[i].col)); first[b].push_back(k == 0 ? (int)i + 1 : 0); } }
                const int rows = (int)std::max(wr[0].size(), wr[1].size()), H = pad + lh + rows * lh + pad, top = bottom - H;
                if (!DP_READ_BOXES) cs.pbWhy = "hidden (2.88.0)";
                else if (top > (int)pane.top + th + 10) {
                    for (int b = 0; b < 2; ++b) { const int x0 = b == 0 ? cx - gap / 2 - W : cx + gap / 2, x1 = x0 + W;
                        if (!muteDraw) { RCT r; r.set((short)x0, (short)top, (short)x1, (short)bottom); r.draw(1, (COLOR)0x00475569, gbo, DRAW_OPAQUE, PAT_SOLID); }
                        textC((short)((x0 + x1) / 2), (short)(top + pad + lh / 2), BX[b]->head.c_str(), (COLOR)0x00E5E7EB, zf, true);
                        for (size_t k = 0; k < wr[b].size(); ++k) { const int y = top + pad + lh + (int)k * lh + lh / 2; const int c = wr[b][k].second;
                            const COLOR col = c > 0 ? (COLOR)0x0022C55E : c < 0 ? (COLOR)0x00EF4444 : (COLOR)0x00CBD5E1;
                            if (first[b][k]) { const std::string n = std::to_string(first[b][k]); textLJ((short)(x0 + pad), (short)y, n.c_str(), col, zf, true); }
                            textLJ((short)(x0 + pad + numW), (short)y, wr[b][k].first.c_str(), col, zf, false); } }
                    ++cs.pbDrawn; cs.pbWhy = "drawn"; }
                else cs.pbWhy = "no room above the Cob box"; }
            else cs.pbWhy = "candle area too narrow";
            // one record per closed candle for the nightly scoring: date-free CT minute, dir, verdict, the two lines' words, PS / CR
            if (cs.chgLast.ok && cs.chgLast.barT != cs.pbRecT && readMin >= 0) { cs.pbRecT = cs.chgLast.barT;
                const long long cts = ctNowSec(); std::string rec = (cts > 0 ? lrk::sessionKey(cts) : std::string("-")) + "," + std::to_string(readMin) + "," + std::to_string(gw.dir) + "," + std::to_string(L.lines.empty() ? 0 : L.lines[0].col)
                    + ",\"" + (L.lines.size() > 1 ? L.lines[1].text : std::string()) + "\",\"" + (L.lines.size() > 2 ? L.lines[2].text : std::string()) + "\"," + gxc::priceText(psPx, tk) + "," + gxc::priceText(crPx, tk)
                    + ",\"" + (O.lines.size() > 1 ? O.lines[1].text : std::string()) + "\",\"" + (O.lines.empty() ? std::string() : O.lines[0].text) + "\"," + (z.ok ? gxc::priceText(z.lo, tk) + "," + gxc::priceText(z.hi, tk) : std::string("0,0")) + "\n";
                const std::string mk = chartKey(); std::ofstream o((dpFlexDir() + "LimitProfile-PBR-" + (mk.empty() ? std::string("X") : mk) + ".csv").c_str(), std::ios::app | std::ios::binary);
                if (o) { o << rec; o.flush(); } if (o) ++cs.pbRec; else ++cs.pbRecFails; } }
    } else if (gexW > 0) {   // (2.79.0) THE GEX COLUMN [colAll.l + lqzW, kL): one bar per MenthorQ strike (net GEX), length = |GEX|, red < 0 / green > 0, the
        // amount in black inside the bar (beside it when the bar is too short), GE1 / GE2 / GT1 / GT2 badges at the left with the ratio (bold italic) left of the bar
        const int gl = qL + lqzW, gr = kL; const COLOR gbg2 = getBackgroundColor(); box((short)gl, (short)pane.top, (short)gr, (short)pane.bottom, gbg2);
        line((short)gl, (short)pane.top, (short)gl, (short)pane.bottom, 0x00334155, 1);
        cs.gxDrawn = 0; const int zf = std::max(10, sf), rf = zf + 2, th = dcol::textPx(zf);
        if (nb > 0 && !g_gexProfile) {   // (2.80.0) the default: only GE1 / GE2 / GT1 / GT2, like the Liq strip's Lm badges - "GE2 3.1x" / "62M", net sign = colour
            std::vector<std::pair<int, int> > used;
            for (const gxc::Mark& m : cs.gx.marks()) { PNT a; a.set((int)nb - 1, (float)m.px); const int y = (int)a.v, need = 2 * (th + 1) + 2;
                int y0 = y - need / 2, y1 = y0 + need; if (y0 < (int)pane.top || y1 > (int)pane.bottom) continue;
                bool clash = false; for (const auto& u : used) if (y0 < u.second && u.first < y1) clash = true;
                if (clash) continue;
                used.push_back(std::make_pair(y0, y1));
                const COLOR fill = m.gex < 0 ? (COLOR)0x00EF4444 : (COLOR)0x0022C55E; const int x0 = gl + 3, x1 = gr - 3;
                const bool both = [&]() { const double tol = cs.lqzTick > 0 ? cs.lqzTick * 2 : 0.01; for (const lqz::Zone& z : cs.lqz.shown()) if (std::fabs((double)z.lo * cs.lqzTick - m.px) <= tol) return true; return false; }();
                if (!muteDraw) { RCT r; r.set((short)x0, (short)y0, (short)x1, (short)y1); r.draw(both ? 2 : 1, both ? (COLOR)0x00F8FAFC : fill, fill, DRAW_OPAQUE, PAT_SOLID); }
                const std::string l1 = gxc::priceText(m.px, cs.lqzTick), l2 = m.ratioText(); /* (2.81.0) price / ratio (was "GE2 3.1x" / "62M") */ const int cx = (x0 + x1) / 2, ym = (y0 + y1) / 2, zh = th + 1;
                textLJ((short)(cx - textW(l1.c_str(), zf, true) / 2), (short)(ym - zh / 2), l1.c_str(), (COLOR)0x00000000, zf, true);
                textLJ((short)(cx - textW(l2.c_str(), zf, false) / 2), (short)(ym + zh / 2), l2.c_str(), (COLOR)0x00000000, zf, false);
                ++cs.gxDrawn; } }
        if (nb > 0 && g_gexProfile) {   // (2.79.0) the profile (on with PROFILE,1)
            const std::vector<gxc::Strike>& SK = cs.gx.strikes(); double mx = 0; std::vector<std::pair<int, const gxc::Strike*> > vis;
            for (const gxc::Strike& k : SK) { PNT a; a.set((int)nb - 1, (float)k.px); const int y = (int)a.v; if (y < (int)pane.top + 2 || y > (int)pane.bottom - 2 || k.size() <= 0) continue; vis.push_back(std::make_pair(y, &k)); mx = std::max(mx, k.size()); }
            int gap = 1000; for (size_t q = 1; q < vis.size(); ++q) gap = std::min(gap, std::abs(vis[q].first - vis[q - 1].first));
            const int bh = std::max(4, std::min(th + 4, (int)(gap * 0.7))); const int bx1 = gr - 4, badgeW = 30, bxMax = bx1 - (gl + 4 + badgeW + 4);
            const double tolPx = (SK.size() >= 2 ? std::fabs(SK[1].px - SK[0].px) * 0.25 : 0.01);
            for (const auto& vy : vis) { const gxc::Strike& k = *vy.second; const int y = vy.first;
                const int w = std::max(2, (int)((double)bxMax * k.size() / std::max(1.0, mx) + 0.5)); const int bx0 = bx1 - w;
                const COLOR fill = k.gex < 0 ? (COLOR)0x00EF4444 : (COLOR)0x0022C55E;
                if (!muteDraw) { RCT r; r.set((short)bx0, (short)(y - bh / 2), (short)bx1, (short)(y + bh / 2)); r.draw(1, fill, fill, DRAW_OPAQUE, PAT_SOLID); }
                const std::string amt = gxc::amountText(k.size()); const int aw = textW(amt.c_str(), zf, true); const bool fit = w >= aw + 6 && bh >= th;
                if (fit) textC((short)((bx0 + bx1) / 2), (short)y, amt.c_str(), (COLOR)0x00000000, zf, true); else textRJ((short)(bx0 - 3), (short)y, amt.c_str(), (COLOR)0x00CBD5E1, zf, false);
                const gxc::Mark* m = cs.gx.markAt(k.px, tolPx);
                if (m) { const std::string lab = m->label(), rt = m->ratioText();
                    const int rw = textW(rt.c_str(), rf, true); const int rx = std::max(fit ? bx0 - 4 : bx0 - 6 - aw, gl + 4 + badgeW + 4 + rw);   // never over the badge
                    if (!muteDraw) { FONT f; f.id = HELVETICA; f.size = (short)rf; f.style = BOLD_ITALIC; setFont(f); setTextColor((COLOR)0x00F8FAFC);
                        const short yy = (short)(y - (short)(rf * 0.45f + 0.5f)); RCT rc; rc.set((short)(rx - 400), (short)(yy - rf), (short)rx, (short)(yy + rf)); rc.drawText(rt.c_str(), false, true); }
                    const int lh = th + 4; RCT b; b.set((short)(gl + 4), (short)(y - lh / 2), (short)(gl + 4 + badgeW), (short)(y + lh / 2));
                    const bool both = [&]() { for (const lqz::Zone& z : cs.lqz.shown()) if (std::fabs((double)z.lo * cs.lqzTick - k.px) <= tolPx * 2) return true; return false; }();
                    if (!muteDraw) b.draw(both ? 2 : 1, both ? (COLOR)0x00F8FAFC : fill, fill, DRAW_OPAQUE, PAT_SOLID);
                    textC((short)(gl + 4 + badgeW / 2), (short)y, lab.c_str(), (COLOR)0x00FFFFFF, zf, true); }
                ++cs.gxDrawn; } } }
    if (xR - xL < 120) { cs.badgesDropped = (int)pend.size(); pend.clear(); return; }
    if (!DP_LIQ_COL) {   // (2.71.0) the title + version at the top of the Key Levels column (the Liquidity column is hidden)
        const std::string ht = std::string(DP_TAG) + " v" + DP_VERSION; textLJ((short)(kL + 4), (short)(pane.top + 4 + bh / 2), ht.c_str(), C_HEAD, sf, true);
        double age0 = -1; if (!nx.empty() && gridVerdict(S.clock, age0).stale()) { char sb0[40]; if (age0 >= 2880) snprintf(sb0, sizeof(sb0), "STALE %dd", (int)(age0 / 1440 + 0.5)); else if (age0 >= 90) snprintf(sb0, sizeof(sb0), "STALE %dh", (int)(age0 / 60 + 0.5)); else snprintf(sb0, sizeof(sb0), "STALE %dm", (int)(age0 + 0.5));
            textLJ((short)(kL + 4 + textW(ht.c_str(), sf, true) + 6), (short)(pane.top + 4 + bh / 2), sb0, 0x00FF9A8F, sf, true); }
    }
    { MuteGuard mg0(muteDraw, !DP_LIQ_COL);
    box(col.l, pane.top, col.r, pane.bottom, C_COL);                       // the liquidity column's ground
    {   double age = -1; const bool stale = !nx.empty() && gridVerdict(S.clock, age).stale();
        // (2.52.2) lsLiquidityProfile's order book is warming: "LIQUIDITY \xB7 warming" on the title row when it fits the column, else the
        // title stays and "\xB7 warming" goes on the row under it (after STALE when that shows)
        const bool warm = cs.bookMode && cs.rkHide; std::string h1 = std::string(DP_TAG) + " v" + DP_VERSION + "  LIQUIDITY"; bool warm2 = false;
        if (warm) { const std::string hw = h1 + " \xB7 warming"; if (textW(hw.c_str(), sf, true) <= col.r - col.l - 10) h1 = hw; else warm2 = true; }
        textLJ((short)(col.l + 6), (short)(pane.top + 4 + bh / 2), h1.c_str(), C_HEAD, sf, true);
        if (stale || warm2) { char b[40] = ""; if (!stale) {} else if (age >= 2880) snprintf(b, sizeof(b), "STALE %dd", (int)(age / 1440 + 0.5)); else if (age >= 90) snprintf(b, sizeof(b), "STALE %dh", (int)(age / 60 + 0.5)); else snprintf(b, sizeof(b), "STALE %dm", (int)(age + 0.5));
            if (stale) textLJ((short)(col.l + 6), (short)(pane.top + 6 + bh + bh / 2), b, 0x00FF9A8F, sf, true);
            if (warm2) textLJ((short)(col.l + 6 + (stale ? textW(b, sf, true) + 6 : 0)), (short)(pane.top + 6 + bh + bh / 2), "LIQUIDITY \xB7 warming", C_HEAD, sf, true); }
    }
    }   // (2.71.0) end of the muted Liquidity header
    const int dec = std::max(0, std::min(6, (int)std::lround(-std::log10(std::max(1e-6, chartTick(mkt))) + 0.49)));
    // (2.36.0, Rassul 16:26 CT "the chart is extremely messy") the off-screen level markers sit in the Key Levels column (top / bottom, small),
    // never in the price area
    auto offLine = [&](const OffLvl& o, int yc, bool up) {
        if (!o.have) return;
        std::string t = std::string(up ? "^ " : "v ") + lvc::offText(o.name, dpaudit::priceText(mkt, o.px), o.dist, dec);
        if (textW(t.c_str(), sf, false) > kW - 8) t = std::string(up ? "^ " : "v ") + o.name + " " + dpaudit::priceText(mkt, o.px);
        if (!o.also.empty()) {   // (3.7.2, review) more than one level behind the header: all of them, with the prices when they fit, else the names, else as many as fit and "+"
            const std::string a = up ? "^ " : "v ", sep = " \xB7 ", n0 = lvp::shortName(o.name, false); const int room = kW - 8; std::string w = a + n0 + " " + dpaudit::priceText(mkt, o.px), m = a + n0; for (const auto& q : o.also) { w += sep + q.first + " " + dpaudit::priceText(mkt, q.second); m += sep + q.first; }
            t = w; if (textW(t.c_str(), sf, false) > room) t = m;
            for (size_t k = o.also.size(); k > 0 && textW(t.c_str(), sf, false) > room; --k) { t = a + n0; for (size_t i = 0; i + 1 < k; ++i) t += sep + o.also[i].first; t += "+"; } }
        textLJ((short)(kL + 4), (short)yc, t.c_str(), C_GREYC, sf, false);
    };
    // the levels: key / volume only (gamma off)
    const double tick = chartTick(mkt), atr = atr14();
    // (2.56.0, Rassul 16:34 CT "Ok build") THE ENTRY / EXIT TAGS (EntryBadge.h): lsBreakout's newest drawn, decided Pb / Pboc / Pdoc (fact kind E)
    // + the chart's closed bars + the levels below + the native top book (G) + lsBookFlow's decided defense (D) -> tags on this column's rows
    std::vector<std::pair<size_t, size_t> > ebIn;   // (tag index, in index)
    cs.eb = ebd::Out(); cs.ebFacts = -1; cs.ebAdded = 0; cs.ebDrawn = 0; cs.ebBook = 0;
    {   std::vector<sb::Fact> F; const long long nowE = dpNowMs();
        if (sb::readFacts('E', cs.sym, cs.spb, cs.chart, nowE, F, true)) {
            cs.ebFacts = (int)F.size();
            std::vector<ebd::Lbl> L; for (const sb::Fact& f : F) { ebd::Lbl x; x.td = f.bar; x.side = f.side; x.code = f.code; x.pbPoc = f.lo; x.stop = f.hi; x.target = f.val; L.push_back(x); }
            std::vector<ebd::Bar> B;
            {   RTARRAY h(barHigh), l(barLow), c(barClose); RTARRAYI dt(barDateTime);
                const long nAll = std::min<long>(nb, std::min<long>((long)dt.count, std::min<long>((long)h.count, std::min<long>((long)l.count, (long)c.count))));
                for (long k = std::max(0L, nAll - 400); k + 1 < nAll; ++k) {   // closed bars only
                    ebd::Bar b; { struct tm tt; std::memset(&tt, 0, sizeof tt); b.t = getLocaltime((RTDATE)dt[(int)k], &tt) ? dpCivilSec(tt) : 0; } b.h = h[(int)k]; b.l = l[(int)k]; b.c = c[(int)k];
                    if (b.t > 0 && std::isfinite(b.h) && std::isfinite(b.l) && std::isfinite(b.c)) B.push_back(b); } }
            std::vector<ebd::Lvl> V; for (const PendLbl& P : pend) if (std::isfinite(P.px) && P.px > 0 && !dpSessPoc(P.name0)) V.push_back(ebd::Lvl{ P.px, dcol::compactName(klv::displayName(P.name0)), P.src != 0 });
            std::vector<ebd::Book> K; { std::vector<sb::Fact> G; if (sb::readFacts('G', cs.sym, cs.spb, cs.chart, nowE, G, false))
                for (const sb::Fact& g : G) if (g.code >= 1 && g.code <= 6 && g.val > 0 && (g.side == 1 || g.side == -1)) K.push_back(ebd::Book{ g.lo, (long long)g.val, g.side > 0 }); }
            std::map<long long, int> Dm; { std::vector<sb::Fact> DF; if (sb::readFacts('D', cs.sym, cs.spb, cs.chart, nowE, DF, true)) for (const sb::Fact& d : DF) Dm[d.bar] = d.code; }
            {   // (2.57.0) the nightly per-market params, read at most every 60 s (bounded: 64 KB), snapshotted when a NEW label arrives
                const long long wall = (long long)std::time(nullptr) + dpEbClockSkew;
                if (!cs.ebParInit || wall - cs.ebParRead >= 60) {
                    cs.ebParRead = wall; std::string txt;
                    { std::ifstream f(dpFlexDir() + "LRA-EntryBadge-" + ebd::root(mkt) + ".csv", std::ios::binary);
                      if (f) { std::vector<char> buf(65537); f.read(buf.data(), 65537); const std::streamsize got = f.gcount(); if (got > 0 && got <= 65536) txt.assign(buf.data(), (size_t)got); else if (got > 65536) txt.assign(65537, 'x'); } }
                    long long nowSec = 0; { const std::time_t tt0 = (std::time_t)wall; struct tm lt; std::memset(&lt, 0, sizeof lt);
#ifdef _WIN32
                      if (localtime_s(&lt, &tt0) == 0) nowSec = dpCivilSec(lt);
#else
                      if (localtime_r(&tt0, &lt)) nowSec = dpCivilSec(lt);
#endif
                    }
                    cs.ebPar = ebd::parse(mkt, txt, nowSec);
                    if (!cs.ebParInit) { cs.ebSnap = cs.ebPar; cs.ebParInit = true; }
                }
                long long newest = 0; for (const ebd::Lbl& x : L) newest = std::max(newest, x.td);
                if (newest != cs.ebSnapTd) { cs.ebSnapTd = newest; cs.ebSnap = cs.ebPar; }
            }
            cs.eb = ebd::compute(mkt, B, L, V, K, tick, atr, [&](long long t, int side) { const auto it = Dm.find(t); return it != Dm.end() && ((side > 0 && it->second == 2) || (side < 0 && it->second == 4)); }, cs.ebSnap);
        } else cs.eb.why = "no E producer (lsBreakout 1.14.0 not on this chart)";
    }
    std::vector<lvc::In> in;
    for (size_t i = 0; i < pend.size(); ++i) {
        const PendLbl& P = pend[i]; if (!std::isfinite(P.px)) continue;
        // (2.44.0, Rassul 2026-11-02 "i also want to add CR0 and PS0 to the levels") today's 0DTE call resistance / put support are the
        // only gamma levels in the column; a merged MenthorQ name ("CR 0D / GW 0D", "PS 0D / G1") shows as "CR0" / "PS0"
        const std::string g0 = P.src != 0 ? dcol::zeroDteName(dcol::compactName(klv::displayName(P.name0))) : std::string();
        if (!DP_GAMMA && P.src != 0 && g0.empty()) continue;
        if (!g0.empty() && !DP_ZERO_DTE) { ++cs.keysFiltered; continue; }   // (2.70.0) no gamma level at all
        if (!g0.empty()) {
            lvc::In x; x.px = P.px; x.name = g0; x.src = P.src;
            x.col = (unsigned long)P.col; x.pick = P.pick; x.stale = P.stale; x.idx = i; in.push_back(x); ++cs.zeroDte; continue;
        }
        {   // (2.34.0, Rassul 12:50 CT "only the key price levels and the volume levels, 1 vwap level which is the latest. lets not have the gamma levels")
            // a gamma-named level, a VWAP band (VWAP+1 / -2 ...) or a second VWAP never reaches the column
            const std::string nm0 = dcol::compactName(klv::displayName(P.name0));
            const bool isVw = nm0.compare(0, 4, "VWAP") == 0;
            if (llt::kindOf(nm0) == llt::GAMMA || (isVw && (nm0 != "VWAP" || cs.vwapBadges >= 1))) { ++cs.keysFiltered; continue; }
            if (isVw) ++cs.vwapBadges;
        }
        lvc::In x; x.px = P.px; x.name = dcol::compactName(klv::displayName(P.name0)); x.src = P.src;
        {   const std::string kept = dpKeepLevel(x.name); if (kept.empty()) { ++cs.keysFiltered; continue; } x.name = kept; }   // (2.70.0) no volume / Asia / prior-hour levels
        x.col = (unsigned long)P.col; x.pick = P.pick; x.stale = P.stale; x.idx = i; x.own = dpSessPoc(x.name); in.push_back(x);
    }
    for (size_t ti = 0; ti < cs.eb.tags.size(); ++ti) {   // (2.56.0) a key-row tag: its level row in the column (added while the tag lives)
        const ebd::Tag& T = cs.eb.tags[ti]; if (T.book || !std::isfinite(T.px) || !(tick > 0)) continue;
        long pi = -1; for (size_t i = 0; i < pend.size(); ++i) if (std::isfinite(pend[i].px) && std::fabs(pend[i].px - T.px) < 0.5 * tick) { pi = (long)i; break; }
        if (pi < 0) { PendLbl P; P.key = "E|" + T.text; P.name0 = T.name.empty() ? std::string("PbPOC") : T.name; P.priceTxt = dpaudit::priceText(mkt, T.px);
            P.col = (COLOR)0x00F8FAFC; P.px = T.px; P.src = 0; PNT pp; pp.set((int)(nb - 1), (float)T.px); P.y = pp.v; pend.push_back(P); pi = (long)pend.size() - 1; ++cs.ebAdded; }
        long ii = -1; for (size_t k = 0; k < in.size(); ++k) if (in[k].idx == (size_t)pi) { ii = (long)k; break; }
        if (ii < 0) { const PendLbl& P = pend[(size_t)pi]; lvc::In x; x.px = P.px; x.name = dcol::compactName(klv::displayName(P.name0)); if (x.name.empty()) x.name = "PbPOC";
            x.src = P.src; x.col = (unsigned long)P.col; x.pick = P.pick; x.stale = P.stale; x.idx = (size_t)pi; in.push_back(x); ii = (long)in.size() - 1; }
        ebIn.push_back(std::make_pair(ti, (size_t)ii));
    }
    std::vector<lvc::Row> rows = lvc::group(in, tick, atr);
    std::vector<std::string> rowTag(rows.size()); std::vector<COLOR> rowTagCol(rows.size(), (COLOR)0);   // (2.56.0)
    for (const std::pair<size_t, size_t>& pr : ebIn) for (size_t r = 0; r < rows.size(); ++r)
        if (std::find(rows[r].members.begin(), rows[r].members.end(), pr.second) != rows[r].members.end()) { const ebd::Tag& T = cs.eb.tags[pr.first];
            rowTag[r] += (rowTag[r].empty() ? "" : " ") + T.text; rowTagCol[r] = T.kind == 1 ? (T.side > 0 ? C_BUY : C_SELL) : C_AMBER; break; }
    if (rows.empty() && !(DP_LVP && DP_KEYS_RIGHT && kog.ok())) { pend.clear(); cs.lvpNoGrid = true; cs.lvpOn = false; cs.lvpRows = cs.lvpText = cs.lvpPs = cs.lvpCr = cs.lvpLiq = cs.lvpLiqHid = cs.lvpLiqOwn = 0; cs.lvpLiqNorm = 0; cs.lvpLiqMax = 0; cs.lvpWhy = cs.lvpLiqWhy = "no MenthorQ grid"; return; }   // (3.0.2 review) no key level on screen: the strikes, PS / CR and the liquidity are still drawn (was: an empty column)
    loadLmt();
    double lastPx = lastPxLv;
    if (!(lastPx > 0) && nb > 0) { RTARRAY cl(barClose); lastPx = (double)cl[(int)nb - 1]; }
    lvc::attach(rows, in, cs.lmtO, tick, atr, lastPx, lvc::TAG_ATR);
    std::vector<size_t> shown; std::vector<int> yOf(rows.size(), 0);
    // (2.52.3) THE BAND FIRST (audit 2026-11-04: the on-screen test used the pane edges and the HOD/LOD table became a hard floor AFTER it, so
    // every level behind the table was squeezed against its edge - HG PFL 6.3180 drawn at ~6.343). [kTop0, kBot0] = under the IRT title row,
    // minus the table side it covers in the Key Levels column; cb::planKeys reserves the edge-marker rows and says which lines are outside.
    int kTop0 = (int)pane.top + ((pane.bottom - pane.top) >= 200 ? 22 : 2), kBot0 = (int)pane.bottom - 4;   // the IRT title row stays clear
    if (hbOn && hb.l < kR && hb.r > kL) { if (hb.t < (pane.top + pane.bottom) / 2) kTop0 = std::max(kTop0, hb.b + 4); else kBot0 = std::min(kBot0, hb.t - 4); }   // (2.34.0) a table NOT docked (its own Position over the column)
    const int kWk = offWk.have ? (offWk.dist >= 0 ? 1 : -1) : 0, kRowH = bh + 2, kPush = cb::KEY_MAX_PUSH * (bh + 1);
    int kFy = (pane.top + pane.bottom) / 2; if (lastPx > 0) { PNT p; p.set((int)nb - 1, (float)lastPx); kFy = p.v; }
    // a row outside the band -> its edge's marker candidate (the nearest to the band wins over a level beyond the pane: it is nearer price)
    int upBestY = -1000000, dnBestY = 1000000;
    auto rowOff = [&](size_t r, bool up, int y) {
        int& best = up ? upBestY : dnBestY; if (up ? y <= best : y >= best) return; best = y;
        OffLvl& o = up ? offUp : offDn; o.have = true; o.px = rows[r].px; o.dist = lastPx > 0 ? rows[r].px - lastPx : 0.0;
        o.name = !rows[r].chips.empty() ? rows[r].chips.front().text : (!rows[r].members.empty() && rows[r].members[0] < in.size() ? in[rows[r].members[0]].name : std::string("level"));
    };
    {   for (size_t r = 0; r < rows.size(); ++r) { PNT p; p.set((int)nb - 1, (float)rows[r].px); yOf[r] = p.v; }
        std::vector<cb::Item> k1(rows.size()); for (size_t r = 0; r < rows.size(); ++r) { k1[r].want = yOf[r]; k1[r].h = bh + 1; }
        const cb::KeyPlan kp1 = cb::planKeys(k1, kTop0, kBot0, kRowH, offUp.have, offDn.have, kWk, kFy, kPush);
        for (size_t r = 0; r < rows.size(); ++r) {
            if (kp1.outside[r]) { rowOff(r, kp1.st[r] == cb::K_UP, yOf[r]); ++cs.keysOut; continue; }
            shown.push_back(r);
        }
    }
    lvc::rank(rows, shown, lastPx);
    // (2.97.0, Rassul 2026-12-21 14:23-14:48 CT, his pick "B: on line 2") PS / CR under a key level's badge (KeyOptLogic): the biggest put (level
    // at / under price) or call (above price) interest within one strike step of the level, vs the typical strike; MenthorQ's prices = chart - off.
    // Key and volume levels on screen only (not VWAP, not the pullback POC, not gamma-only rows - those are strikes already); a strike goes to
    // the nearest of them. (2.99.0) now ONE PS and ONE CR (below); no flicker: cs.kolPs0 / kolCr0 = this chart's last picks (kol::walls).
    std::vector<kol::Chip> kch(rows.size()); std::vector<char> kOk(rows.size(), 0); kol::Walls kWalls; double kClose1 = std::nan(""), kTop = std::nan(""), kBot = std::nan(""), kLeftPs = std::nan(""), kLeftCr = std::nan(""); std::string kPsName, kCrName;   // (2.99.0) the one PS / CR and the levels that name them
    {   cs.kolShown = cs.kolPs = cs.kolCr = cs.kolVoi = cs.kolLevels = cs.kolNoRoom = 0; cs.kolWalls.clear();
        const bool kfr = kol::fresh(kog.key, ctNowSec(), mqState == "signed-out");
        if (!kog.ok()) cs.kolWhy = "no grid (OVK / OVH / OVP / OVOP / OVOC rows)";
        else if (!kfr) cs.kolWhy = mqState == "signed-out" ? "MenthorQ signed out" : "grid stale (over 30 min in market hours)";
        else if (!(lastPx > 0) || !std::isfinite(off)) cs.kolWhy = "no price";
        else {
            // (2.99.0, Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr and then they are mentioned in the read on top") ONE PS and ONE
            // CR (kol::walls): the biggest put strike below price and the biggest call strike above it near price, on screen or not; the key / volume
            // level within a strike step of it (all of them, not only those on screen) names it
            std::vector<double> lv(rows.size(), std::nan("")); std::vector<std::string> nmOf(rows.size());
            for (size_t r = 0; r < rows.size(); ++r) { size_t kc = rows[r].chips.size();
                for (size_t c = 0; c < rows[r].chips.size(); ++c) { const lvc::Chip& C = rows[r].chips[c]; const bool vw = C.text.compare(0, 4, "VWAP") == 0, pb = C.text.compare(0, 2, "Pb") == 0;
                    if ((C.fam == lvc::KEY && !vw) || (C.fam == lvc::VOLUME && !pb && !dpSessPoc(C.text))) { kc = c; break; } }   // (3.2.0) the VPoc / LPoc never name or move the PS / CR
                if (kc >= rows[r].chips.size() || !std::isfinite(rows[r].px)) continue;
                lv[r] = rows[r].px - (double)off; nmOf[r] = lvp::shortName(rows[r].chips[kc].text, rows[r].chips.size() > 1); ++cs.kolLevels; }
            const std::string wkey = cs.sym + "|" + mkt; if (cs.kolKey != wkey) { cs.kolKey = wkey; cs.kolPs0 = cs.kolCr0 = std::nan(""); }
            double hP = 0, hC = 0; {   // (3.3.1, the review) a sweep of the PS / CR does not take it away: it goes with the first close beyond it ((3.6.1); 3.3.1 - 3.6.0: the second)
                RTARRAY cq(barClose); const long nq = std::min<long>(nb, (long)cq.count); if (nq >= 2) kClose1 = (double)cq[(int)nq - 2]; if (nq >= 2) { const double c1 = kClose1 - (double)off, a = atr14(); hP = kol::holdOf(cs.kolPs0, true, c1, a); hC = kol::holdOf(cs.kolCr0, false, c1, a); } }
            {   std::string zv; long long zm = 0; double zc = 0, zp = 0, za = 0; char zt = 0; const long long zn = dpNowMs();   // (3.6.3) the Options column's own CR / PS on this chart (olp::encOpz)
                if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_OPZ_", cs.sym, cs.spb, cs.chart), zv) && zv.size() < 160 && std::sscanf(zv.c_str(), "%lld|%lf|%lf|%lf%c", &zm, &zc, &zp, &za, &zt) == 4 && zm <= zn && zn - zm <= 7200000LL) { if (dpFinite(zc) && zc > 0) kLeftCr = zc; if (dpFinite(zp) && zp > 0) kLeftPs = zp; } }
            if (cs.spb == 180) {   /* the 3-minute chart only: 20 candles = an hour */ RTARRAY hq(barHigh), lq(barLow); const long nh = std::min<long>(nb, std::min((long)hq.count, (long)lq.count));   // (3.6.3) the last hour's high / low
                for (long i = std::max(0L, nh - 1 - kol::END_BARS); i < nh; ++i) { const double h = (double)hq[(int)i], l = (double)lq[(int)i]; if (!dpFinite(h) || !dpFinite(l) || !(l > 0) || h < l) continue; if (!(kTop >= h)) kTop = h; if (!(kBot <= l)) kBot = l; } }
            kWalls = kol::walls(kog, lv, lastPx - (double)off, cs.kolPs0, cs.kolCr0, dpFinite(D.em) && D.em > 0 ? kol::REACH_DAY * (double)D.em : 0.0, hP, hC, kClose1 - (double)off, atr14(), kTop - (double)off, kBot - (double)off, kLeftPs - (double)off, kLeftCr - (double)off);   // (3.7.1) within a normal day, further out twice as big (2.99.3: three quarters of a normal day) (MenthorQ's expected move; 2.99.1: half)
            cs.kolPs0 = kWalls.ps.c.on ? kWalls.ps.c.k : std::nan(""); cs.kolCr0 = kWalls.cr.c.on ? kWalls.cr.c.k : std::nan("");
            for (int sd = 0; sd < 2; ++sd) { const kol::Wall& w = sd == 0 ? kWalls.ps : kWalls.cr; std::string& nm = sd == 0 ? kPsName : kCrName;
                if (w.level < 0 || (size_t)w.level >= rows.size()) continue;
                nm = nmOf[(size_t)w.level];
                if (std::find(shown.begin(), shown.end(), (size_t)w.level) != shown.end()) { kch[(size_t)w.level] = w.c; kOk[(size_t)w.level] = 1; } }
            for (int sd = 0; sd < 2; ++sd) { const kol::Wall& w = sd == 0 ? kWalls.ps : kWalls.cr;
                cs.kolWalls += (sd ? " / CR " : "PS ") + (w.c.on ? kol::strikeText(w.c.k) + " " + kol::ratioText(w.c) + " " + (sd == 0 ? kPsName : kCrName) : std::string("none")); }
            cs.kolWhy = "ok";
        }
    }
    // (2.30.0) THE LIQUIDITY TOP 10 from lsLiquidityProfile's resting big orders (SignalBoard 'B', live): the 10 biggest on screen, ranked by lots
    // (this indicator owns the rank - ChainSpec.h); each level's badge rank = the best-ranked of them from the level out to 1 ATR BEYOND it,
    // never inside (his rule, 2026-10-27). No 'B' producer = the 2.29.0 ranking from the level-tagged order file (said so in the status).
    struct TopQ { double px; long long lots; bool bid; int rank; int y; char mark = 0; int moves = 0; bool dim = false; bool on = true; long long since = 0; int pct = 0; bool extra = false; std::string names; int gTag = 0; int gReal = -1; std::string etag = std::string(); double lvPx = 0; };   // (2.60.0) lvPx = the level this node names   // (2.55.0) gReal = % real (-1 none)   // (2.54.0) gTag 1 = mostly one order ("?"), 2 = a stationary S20 order   // (2.40.0) pct = % of the king; extra = level-linked (names)   // (2.38.0) since = first a candidate (CT s)
    std::vector<TopQ> topq;
    std::vector<int> rowQ(rows.size(), -1);   // (2.36.0) each row's matched liquidity level (index into topq) for the badge chip + liqlevels.csv
    {   std::vector<sb::Fact> B; const long long nowMs = (long long)time(nullptr) * 1000LL;
        // (2.54.0) THE NATIVE TOP BOOK first: lsBookFlow 1.37.0 posts kind G once a second (code 99 = its heartbeat with the book size);
        // the 6 levels arrive decided (filters, steady boards, rank 1-6 by lots) - shown as posted, no second board here
        {   std::vector<sb::Fact> G; cs.lfUsed = false;
            if (dpOwnFeed() && tick > 0 && !cs.sym.empty() && !mkt.empty()) {   // (2.63.0) the own order feed: open / watch / read a slice / evaluate once a second
                if (!cs.lf) cs.lf = std::make_shared<lpf::Feed>();
                lpf::Feed& F = *cs.lf; const long long nowF = lpf::nowMs();
                F.identity(cs.sym + "|" + std::to_string(cs.spb) + "|" + cs.chart, mkt);
                {   RTARRAYI vt(barDateTime), vv(barVolume); const long nB = std::min<long>((long)nb, std::min<long>((long)vt.count, (long)vv.count));
                    if (nB > 0) F.watch(nowF, (long long)vt[(int)nB - 1] * 1000003LL + (long long)vv[(int)nB - 1]); }
                F.open(cs.sym, dpFlexDir() + "DealerProfile\\_opening-LP-" + mkt + "-" + std::to_string(cs.spb) + ".txt", nowF);
                F.drain(nowF, tick);
                {   bool rth = false; struct tm t; memset(&t, 0, sizeof(t)); if (getLocaltime(currentDate(), &t)) { const int m = t.tm_hour * 60 + t.tm_min; rth = m >= 8 * 60 + 30 && m < 15 * 60 + 15; }
                    F.levelTicks.clear(); F.levelDirs.clear(); F.levelNames.clear();   // (2.65.0) the levels whose resting size is always shown: key + volume levels, CR0, PS0; (2.65.1) a high: up to 1 ATR above it, a low: down to 1 ATR below it
                    for (const lvc::In& x : in) { if (!(x.px > 0) || dpSessPoc(x.name) || !dpLevelLiqName(x.name, x.src)) continue; const long long tk = (long long)std::llround(x.px / tick); const int dir = dpLevelLiqDir(x.name); bool have = false;
                        for (size_t q = 0; q < F.levelTicks.size(); ++q) { if (F.levelTicks[q] == tk && F.levelDirs[q] == dir) have = true; }
                        if (!have && F.levelTicks.size() < 64) { F.levelTicks.push_back(tk); F.levelDirs.push_back(dir); F.levelNames.push_back(x.name); } }
                    if (F.lastEventMs >= 0) F.evaluate(nowF, tick, dpFlexDir(), rth); }
                if (!F.kingEv.empty()) {   // (2.67.0) every king end -> <MKT>-<spb>-king-<session>.csv (the nightly scores L / P / F then held vs broke)
                    const long long ctS = ctNowSec(); std::vector<std::string> ln;
                    if (ctS > 0) for (const kgm::Event& e : F.kingEv) { const long long t = ctS - (nowF - e.tMs) / 1000, t0 = ctS - (nowF - e.sinceMs) / 1000;
                        char b[200]; std::snprintf(b, sizeof b, "K|%lld|%c|%d|%s|%lld|%lld|%lld|%lld|%d|%lld|%s", t, e.kind, e.side == 0 ? 1 : -1, dpaudit::priceText(mkt, (double)e.px * tick).c_str(), e.lots, e.peak, e.cxl, e.fill, e.reached ? 1 : 0, t0, dpaudit::priceText(mkt, (double)F.tb.last() * tick).c_str()); ln.push_back(b); }
                    if (!ln.empty() && dpKingAppend(dpFlexDir() + "DealerProfile\\" + mkt + "-" + std::to_string(cs.spb) + "-king-" + lrk::sessionKey(ctS) + ".csv", ln)) { cs.kingLines += (int)ln.size(); F.kingEv.clear(); }
                    else { ++cs.kingFails; if (F.kingEv.size() > 100) F.kingEv.erase(F.kingEv.begin(), F.kingEv.begin() + (long)(F.kingEv.size() - 100)); } }
                try { if (LQZ_ON && F.lastEventMs >= 0) liqZoneStep(cs, F, mkt, tick, nowF, (long)nb); } catch (...) {}   // (2.73.0) the ENT / EXIT zones
                cs.lfText = F.text(nowF); cs.lfEvents = F.events;
                if (F.ready()) { G = F.facts; cs.lfUsed = true; }
            } else if (!dpOwnFeed()) cs.lfText = "off";
            cs.gNative = cs.lfUsed ? !G.empty() : (sb::readFacts('G', cs.sym, cs.spb, cs.chart, dpNowMs(), G, false) && !G.empty());
            cs.gNodes = 0; cs.gBadges = 0; cs.gDarkInk = 0; cs.kingMarkDrawn = 0;
            if (cs.gNative && DP_NODE_STYLE) {   // (2.59.0) once a minute: the last minute's nodes stay unless the book went cold or price is at a node
                bool cold = true; for (const sb::Fact& f : G) if (f.code >= 1 && f.code <= 6 && f.val > 0) cold = false;
                const int holdS = dpGHoldSec(); const long long slot = holdS > 0 ? ctNowSec() / holdS : 0; bool touch = false;
                if (lastPx > 0 && tick > 0) for (const sb::Fact& f : cs.gHold) if (f.code >= 1 && f.code <= 6 && std::fabs(f.lo - lastPx) <= 2.0 * tick) touch = true;
                {   auto markOf = [](const std::vector<sb::Fact>& v) { for (const sb::Fact& f : v) if (f.code == 1) return std::make_pair(f.state, f.lo); return std::make_pair(0, 0.0); };   // (2.67.0) a king mark that appears / ends shows at once (never waits for the minute)
                    if (!cs.gHold.empty() && markOf(G) != markOf(cs.gHold) && (markOf(G).first != 0 || markOf(cs.gHold).first != 0)) touch = true; }
                if (holdS <= 0 || cold || cs.gHold.empty() || slot != cs.gHoldSlot || touch) { cs.gHold = G; cs.gHoldSlot = slot; cs.gHeld = 0; }
                else { G = cs.gHold; ++cs.gHeld; }
            }
            cs.gShown = cs.gSingle = cs.gS20 = cs.gReal = 0; cs.gBook = 0;
            if (cs.gNative) {
                cs.qFromBoard = true; cs.bookMode = true; cs.zMode = false; cs.lpProto = false; cs.kOn = true; cs.kingMatched = false; cs.kings.clear();
                long long king = 0; for (const sb::Fact& f : G) { if (f.code == 99) { cs.gBook = (long long)f.val; continue; } if (f.code >= 1 && f.code <= 6) king = std::max(king, (long long)f.val); }   // (2.65.0) a level liquidity row (code 7) is never the king
                cs.rkHide = cs.gBook <= 0; cs.bKing = king; cs.bNodes = 0; cs.bExtras = 0; cs.bTop = 0; cs.qBoard = 0; cs.qOff = 0; cs.qKingOff = 0;
                cs.gLevelRows = 0;
                cs.kingMark = 0; cs.kingRanksDropped = 0;
                for (const sb::Fact& f : G) { if (f.code == 99 || f.code < 1 || f.code > 7 || !(f.val > 0) || (f.side != 1 && f.side != -1)) continue;   // (2.65.0) code 7 = level liquidity
                    if (f.code >= 2 && f.code <= 6) { ++cs.kingRanksDropped; continue; }   // (2.67.0) ONE KING: the ranked rows 2-6 are not shown (an lsBookFlow kind G still posts them)
                    PNT p; p.set((int)nb - 1, (float)f.lo); TopQ q{ f.lo, (long long)f.val, f.side > 0, f.code, p.v };
                    q.pct = king > 0 ? (int)std::lround(100.0 * f.val / (double)king) : 0; q.extra = f.code == 7; if (q.extra) { q.rank = 7; ++cs.gLevelRows; }   // (2.65.0) level liquidity: no rank, dimmer
                    if (f.code == 1 && cs.lfUsed && (f.state == 'L' || f.state == 'P')) { q.mark = (char)f.state; cs.kingMark = q.mark; }   // (2.67.0) the king's mark - own MBO feed only
                    q.gTag = (f.proven & 4) ? 2 : (f.proven & 2) ? 1 : 0; q.gReal = (f.proven >> 3) - 1; if (q.gReal > 100) q.gReal = -1; if (q.gReal >= 0) ++cs.gReal; if (q.gTag == 1) ++cs.gSingle; if (q.gTag == 2) ++cs.gS20;
                    q.on = !(p.v - bh / 2 <= pane.top + bh + 4 || p.v + bh / 2 >= pane.bottom - 4); if (!q.on) ++cs.qOff;
                    if (!q.extra) { ++cs.bTop; }
                    topq.push_back(q); }
                std::stable_sort(topq.begin(), topq.end(), [](const TopQ& a, const TopQ& b) { return a.rank < b.rank; });
                for (TopQ& q : topq) for (const ebd::Tag& T : cs.eb.tags) if (T.book && tick > 0 && std::fabs(q.px - T.px) < 0.5 * tick) { q.etag = T.text; ++cs.ebBook; }   // (2.56.0) EXIT on its book row
                if (DP_NODE_STYLE) {   // (2.59.0) time in the top book + the level badge
                    const long long nowS = ctNowSec();
                    for (TopQ& q : topq) { const long long key = (long long)std::llround(q.px / (tick > 0 ? tick : 0.25)) * 2 + (q.bid ? 1 : 0);
                        std::map<long long, std::pair<long long, long long> >::iterator it = cs.gSince.find(key);
                        if (it == cs.gSince.end() || nowS - it->second.second > 180) cs.gSince[key] = std::make_pair(nowS, nowS); else it->second.second = nowS;
                        q.since = cs.gSince[key].first; }
                    for (std::map<long long, std::pair<long long, long long> >::iterator it = cs.gSince.begin(); it != cs.gSince.end();) { if (nowS - it->second.second > 180) cs.gSince.erase(it++); else ++it; }
                    const double a1 = (std::isfinite(atr) && atr > 0) ? atr * ((cs.spb > 0 && cs.spb != 180) ? std::sqrt(180.0 / (double)cs.spb) : 1.0) : 0.0;
                    std::vector<double> nd(topq.size(), 1e300);
                    for (size_t k = 0; k < topq.size(); ++k) { if (!topq[k].extra || !cs.lf) continue;   // (2.65.0) a level liquidity row: its own level's name ((2.65.1) the level the feed found it for)
                        const std::map<long long, std::string>::const_iterator rn = cs.lf->rowNames.find((long long)std::llround(topq[k].px / tick) * 2 + (topq[k].bid ? 0 : 1)); if (rn == cs.lf->rowNames.end()) continue;
                        topq[k].names = rn->second; nd[k] = 0; for (const lvc::In& x : in) { if (x.name == rn->second && x.px > 0) topq[k].lvPx = x.px; } }
                    if (a1 > 0) {
                        for (const lvc::In& x : in) { if (lpk::kindOf(x.name) == lpk::NONE || !(x.px > 0) || dpSessPoc(x.name)) continue;
                            { bool own = false; for (const TopQ& q : topq) { if (q.extra && q.names == x.name) own = true; }
                              if (own) continue; }   // (2.65.0) this level has its own row
                            size_t best = topq.size();
                            for (size_t k = 0; k < topq.size(); ++k) if (!topq[k].extra && std::fabs(topq[k].px - x.px) <= a1 && (best == topq.size() || topq[k].lots > topq[best].lots)) best = k;   // the LARGEST node within 1 ATR
                            if (best == topq.size()) continue; const double d = std::fabs(topq[best].px - x.px);
                            if (d < nd[best]) { nd[best] = d; topq[best].names = x.name; topq[best].lvPx = x.px; } }   // a node near several levels: the nearest one
                        for (const TopQ& q : topq) if (!q.names.empty()) ++cs.gBadges;
                        if (DP_LIQ_ON_LINES && nowS > 0 && tick > 0) {   // (2.60.0) the level's line is bright while its node is there
                            for (const TopQ& q : topq) { if (q.names.empty() || !(q.lvPx > 0)) continue; const long long key = (long long)std::llround(q.lvPx / tick); bool ext = false;
                                for (ColsState::GSeg& g : cs.gSegs) if (g.key == key && g.bid == q.bid && nowS - g.t1 <= 180 && nowS >= g.t1) { g.t1 = nowS; if (q.lots > g.lots) { g.lots = q.lots; g.pct = q.pct; } ext = true; break; }
                                if (!ext) { ColsState::GSeg g; g.key = key; g.bid = q.bid; g.t0 = g.t1 = nowS; g.name = q.names; g.px = q.lvPx; g.lots = q.lots; g.pct = q.pct; g.node = (long long)std::llround(q.px / tick); g.conf = dpMqConf(q.names); cs.gSegs.push_back(g); } }
                            for (size_t i = 0; i < cs.gSegs.size();) { if (nowS - cs.gSegs[i].t1 > 86400 || nowS < cs.gSegs[i].t0) cs.gSegs.erase(cs.gSegs.begin() + (long)i); else ++i; }
                            if (cs.gSegs.size() > 400) cs.gSegs.erase(cs.gSegs.begin(), cs.gSegs.begin() + (long)(cs.gSegs.size() - 400));
                            levelLiqStep(cs, mkt, tick, nowS, (long)nb, a1); } }
                }
                cs.gShown = (int)topq.size(); cs.qBoard = cs.gShown;
            }
        }
        if (!cs.gNative) {
        cs.qFromBoard = sb::readFacts('B', cs.sym, cs.spb, cs.chart, dpNowMs(), B, false) && !B.empty(); (void)nowMs;
        }   // (2.54.0) end: no native top book -> the lsLiquidityProfile path
        if (cs.qFromBoard) {
            std::vector<TopQ> all;
            // (2.31.1, Rassul 09:47 "when I scroll up I see another king node") EVERY posted level is ranked - LiquidityProfile already limits them to
            // its reach around the CURRENT price; the visible pane decides only what is drawn (2.31.0 skipped the levels outside the pane here)
            // (2.32.0, Rassul 11:27 CT) only the book within 3 ATR (the 3-min ATR) of the last price is ranked; the king / ranks inside that reach
            // still never depend on the viewport
            const double atr3 = (std::isfinite(atr) && atr > 0) ? atr * ((cs.spb > 0 && cs.spb != 180) ? std::sqrt(180.0 / (double)cs.spb) : 1.0) : 0.0;
            cs.qReachPx = (lastPx > 0 && atr3 > 0) ? DP_REACH_ATR * atr3 : 0.0; cs.qOutReach = 0;
            if (!cs.gNative) {   // (2.54.0) the lsLiquidityProfile sources; the native top book (kind G) skips to the shared rank / badge code below
            // (2.35.0) lsLiquidityProfile 0.67.0 decides the candidates (code 2: zones that passed the 2.0x-median rule within ITS 3 ATR, real
            // orders only) - taken as posted: no second reach / moves filter here, so the column and the touch tags follow exactly the same levels
            cs.bookMode = false; if (DP_BOOK) for (const sb::Fact& f : B) if (f.code == 4 || f.code == 9) { cs.bookMode = true; break; }   // (2.52.2) + code 9: a warming lsLiquidityProfile 0.73 may have no node yet
            if (cs.bookMode) {   // (2.40.0, Rassul 2026-11-01) THE WHOLE BOOK: lsLiquidityProfile 0.70.0's real-order nodes (B code 4, any distance) on ONE steady
                // board (Top10Stable: in 30 s + 1.20x, out 10 s, swap 1.25x; DP_BOOKN deep so ranks 6+ exist), then LiqPick: ranks 1-5 + any node >= 50% of
                // the king within 1 ATR (3-min) above a high level / below a low level (POCs either side), with its real rank and the level names
                cs.zMode = false; cs.zCands = 0; cs.kings.clear(); cs.qOutReach = 0;
                std::vector<t10::In> tin; std::map<long long, long long> sinceOf;
                for (const sb::Fact& f : B) { if (f.code != 4 || (f.side != 1 && f.side != -1) || !(f.val > 0) || !(tick > 0)) continue;
                    const long long k = (f.side > 0 ? 1LL : 2LL) * 1000000000LL + (long long)std::llround(f.lo / tick);
                    bool merged = false; for (t10::In& x : tin) if (x.key == k) { x.lots += (long long)f.val; merged = true; }
                    if (!merged) tin.push_back(t10::In{ k, f.lo, (long long)f.val, f.side > 0, true });
                    if (f.bar > 0) sinceOf[k] = f.bar; }
                if (!cs.bInit) { t10::Params pb2; pb2.n = DP_BOOKN; cs.bBoard = t10::Board(pb2); cs.bInit = true; }
                std::vector<t10::Out> st = cs.bBoard.update(dpNowMs(), tin);
                // (2.52.2, Rassul "fix all": "K 7625 #2" here while lsLiquidityProfile's king was offer 50 @ 7587) THE KING = lsLiquidityProfile 0.73's
                // king (B code 3, one per side; the bigger, then the nearer): its node (same side, within 1 tick) becomes rank 1 and every node ranked
                // ahead of it moves down one; a king not on the board yet is added as rank 1. lsLiquidityProfile 0.73 (B code 9 present) with no king
                // = no K (rank 1 shows "1"). Code 9 state 1 = its order book is WARMING (10 min after a restart): no rank / K / chip / edge marker.
                cs.lpProto = false; cs.rkHide = false; cs.kOn = true; cs.kingMatched = false; cs.lpKings = 0;
                {   const sb::Fact* kf = nullptr;
                    for (const sb::Fact& f : B) {
                        if (f.code == 9) { cs.lpProto = true; cs.rkHide = f.state == 1; cs.lpTracked = (long long)f.val; cs.lpCover = f.proven; }
                        if (f.code == 3 && (f.side == 1 || f.side == -1) && f.val > 0 && f.lo > 0 && std::isfinite(f.lo)) { ++cs.lpKings;
                            if (!kf || f.val > kf->val || (f.val == kf->val && std::fabs(f.lo - lastPx) < std::fabs(kf->lo - lastPx))) kf = &f; } }
                    if (cs.lpProto) {
                        cs.kOn = kf != nullptr && !cs.rkHide;
                        if (cs.kOn && tick > 0) {
                            const bool kb = kf->side > 0; long long bestD = -1; size_t j = st.size();
                            for (size_t i = 0; i < st.size(); ++i) { if (st[i].bid != kb) continue; const long long d = std::llabs(std::llround((st[i].px - kf->lo) / tick)); if (d <= 1 && (bestD < 0 || d < bestD)) { bestD = d; j = i; } }
                            if (j < st.size() && st[j].rank > 0) { const int r0 = st[j].rank; for (t10::Out& o : st) if (o.rank > 0 && o.rank < r0) ++o.rank; st[j].rank = 1; cs.kingMatched = true; }
                            else { for (t10::Out& o : st) if (o.rank > 0) ++o.rank;
                                if (j < st.size()) { st[j].rank = 1; cs.kingMatched = true; }
                                else { t10::Out ko; ko.key = (kb ? 1LL : 2LL) * 1000000000LL + (long long)std::llround(kf->lo / tick); ko.px = kf->lo; ko.lots = (long long)kf->val; ko.bid = kb; ko.rank = 1; ko.onScreen = true; st.push_back(ko); } }
                            ColsState::King K; K.px = kf->lo; K.lots = (long long)kf->val; K.bid = kb; K.x = kf->proven / 100.0; K.since = kf->bar; cs.kings.push_back(K);
                        }
                    }
                }
                std::vector<lpk::Node> nn; for (const t10::Out& o : st) { lpk::Node x; x.px = o.px; x.lots = o.lots; x.bid = o.bid; x.rank = o.rank; nn.push_back(x); }
                std::vector<lpk::Level> lv; for (const lvc::In& x : in) { if (dpSessPoc(x.name)) continue; lpk::Level L; L.px = x.px; L.name = x.name; L.kind = lpk::kindOf(x.name); if (L.kind != lpk::NONE) lv.push_back(L); }
                const std::vector<lpk::Pick> pk = lpk::pick(nn, lv, atr3);
                cs.qBoard = (int)tin.size(); cs.qOff = 0; cs.qQuoting = 0; cs.qKingOff = 0; cs.qMovedMarks = 0; cs.bNodes = (int)tin.size(); cs.bExtras = 0; cs.bTop = 0; cs.bKing = 0;
                for (const t10::Out& o : st) if (o.rank == 1) cs.bKing = o.lots;
                for (const lpk::Pick& x : pk) { const t10::Out& o = st[x.idx]; PNT p; p.set((int)nb - 1, (float)o.px); TopQ q{ o.px, o.lots, o.bid, o.rank, p.v };
                    std::map<long long, long long>::const_iterator si = sinceOf.find(o.key); if (si != sinceOf.end()) q.since = si->second;
                    q.pct = x.pct; q.extra = x.extra; q.names = x.names; if (x.extra) ++cs.bExtras; else ++cs.bTop;
                    q.on = !(p.v - bh / 2 <= pane.top + bh + 4 || p.v + bh / 2 >= pane.bottom - 4); if (!q.on) ++cs.qOff;
                    topq.push_back(q); }
            } else {
            // (2.40.0 cleanup) the FALLBACK when lsLiquidityProfile has no order-by-order feed (no code-4 nodes): its depth-book list within reach,
            // top 5 on the steady top-10 board (the 2.35 code-2 zone mode and the 2.38 king rows are gone - lsLiquidityProfile 0.70 posts neither)
            cs.zMode = false; cs.zCands = 0; cs.kings.clear();
            cs.lpProto = false; cs.rkHide = false; cs.kOn = true;   // (2.52.2) no lsLiquidityProfile 0.73 state here
            for (const sb::Fact& f : B) { if (f.code == 3 || f.code == 9) continue;   // (2.52.2) king / warm-up facts are not levels
                if (cs.qReachPx > 0 && std::fabs(f.lo - lastPx) > cs.qReachPx + tick * 1e-6) { ++cs.qOutReach; continue; }
                PNT p; p.set((int)nb - 1, (float)f.lo);
                bool merged = false; for (TopQ& q : all) if (std::fabs(q.px - f.lo) < tick * 0.5 && q.bid == (f.side > 0)) { q.lots += (long long)f.val; q.moves = std::max(q.moves, (int)f.state); merged = true; }
                if (!merged) { TopQ nq{ f.lo, (long long)f.val, f.side > 0, 0, p.v }; nq.moves = std::max(0, (int)f.state); nq.since = f.code == 2 ? f.bar : 0; all.push_back(nq); } }
            // (2.31.0) the STEADY top 10 (Top10Stable.h): what the book shows now is fed in, the board decides who is in and in what order
            // (2.31.0, Rassul 06:54 CT "the king node moved") f.state = how often the order re-priced in 5 min; (2.31.1) such a level is dimmed "~", never dropped
            // (2.31.1) nothing is dropped for moving: every level goes to the steady board; a moving / quoting level (LevelFade.h, by level) is dimmed "~"
            std::vector<t10::In> tin; tin.reserve(all.size()); std::vector<lfd::In> fin; fin.reserve(all.size());
            for (const TopQ& q : all) { if (q.moves >= DP_FAKE_MOVES) continue;   // (2.31.2) Rassul 10:06 "top 5 nodes that are real": re-priced 2+ times in 5 min = quoting, not shown
                const long long k = (q.bid ? 1LL : 2LL) * 1000000000LL + (long long)std::llround(q.px / tick);
                tin.push_back(t10::In{ k, q.px, q.lots, q.bid, true }); fin.push_back(lfd::In{ k, q.lots, q.moves }); }
            if (cs.fadeMkt != mkt) { cs.fadeMkt = mkt; cs.fadeT.setParams(lfd::forMarket(mkt)); }
            const std::vector<lfd::Tag> tags = cs.fadeT.update(dpNowMs(), fin);
            std::map<long long, bool> dimAt; for (size_t i = 0; i < fin.size(); ++i) dimAt[fin[i].key] = tags[i].quoting;
            std::vector<t10::Out> st;
            st = cs.top10.update(dpNowMs(), tin);
            cs.qBoard = (int)all.size(); cs.qOff = 0; cs.qQuoting = 0; cs.qKingOff = 0; cs.qMovedMarks = 0;
            for (const t10::Out& o : st) { PNT p; p.set((int)nb - 1, (float)o.px); TopQ q{ o.px, o.lots, o.bid, o.rank, p.v };
                for (const TopQ& a0 : all) if (a0.bid == o.bid && std::fabs(a0.px - o.px) < tick * 0.5) q.since = a0.since;   /* (2.38.0) its age */
                if (q.rank > lpk::TOP) continue;   // (2.40.0) top 5 in total (as the whole-book column)
                q.dim = false; (void)dimAt;   // (2.31.2) no "~" - quoting orders are left out instead if (q.dim) ++cs.qQuoting;
                q.on = !(p.v - bh / 2 <= pane.top + bh + 4 || p.v + bh / 2 >= pane.bottom - 4); if (!q.on) ++cs.qOff;
                topq.push_back(q); }
            }   // (2.40.0) end of the pre-2.40 (code 2 / old B) path
            }   // (2.54.0) end of the lsLiquidityProfile sources
            { std::vector<std::pair<double, int> > sh; for (const TopQ& q : topq) sh.push_back(std::make_pair(q.px, q.bid ? 1 : -1)); ttUpdate(sh, tick); }   // (2.32.0)
            if (rowQ.size() < rows.size()) rowQ.assign(rows.size(), -1);
            // (2.37.0, Rassul 09:33 CT option c, LevelsColumn.h lrk) reach = 0.25 ATR (3-min ATR) BEYOND the level, one-sided away from price,
            // and each liquidity zone goes to ONE level only (the nearest qualifying one) - no rank can show on two badges
            {   const double reach = lrk::REACH_ATR * ((atr3 > 0) ? atr3 : 4 * tick); cs.rankReachPx = reach;
                std::vector<double> lvp; for (size_t r : shown) { rows[r].rank = 0; lvp.push_back(rows[r].px); }
                std::vector<lrk::Zone> zs; for (const TopQ& q : topq) { lrk::Zone z; z.px = q.px; z.bid = q.bid; z.rank = q.rank; z.lots = q.lots; zs.push_back(z); }
                const std::vector<int> own = lrk::assign(lvp, zs, lastPx, reach, tick);
                for (size_t i = 0; i < shown.size(); ++i) { const int z = own[i]; if (z < 0) continue; lvc::Row& R = rows[shown[i]]; R.rank = topq[(size_t)z].rank; R.bid = topq[(size_t)z].bid; rowQ[shown[i]] = z; }
                // (2.47.0, Rassul 12:27 CT "you do need to mention the liquidity rank next to the level name") a level-linked liquidity node
                // (its level names) puts its rank on that level's badge too, when the badge has no (better) rank yet
                for (size_t z = 0; z < topq.size(); ++z) { const TopQ& q = topq[z]; if (!q.extra || q.names.empty()) continue;
                    // one level only per node (the 2.37 rule): its FIRST name = the nearest level
                    const std::vector<std::string> tk = lvc::tokens(q.names); bool placed = false;
                    for (const std::string& t : tk) { if (placed) break;
                        for (size_t i = 0; i < shown.size() && !placed; ++i) { lvc::Row& R = rows[shown[i]];
                            bool hit = false; for (const lvc::Chip& C : R.chips) for (const std::string& u : lvc::tokens(C.text)) if (u == t) hit = true;
                            if (!hit) continue; placed = true;
                            if (R.rank > 0 && R.rank <= q.rank) break;
                            R.rank = q.rank; R.bid = q.bid; rowQ[shown[i]] = (int)z; ++cs.rankByName; } } }
                // (2.50.0, Rassul 13:18 CT "there is flickering in the levels") a level's rank stays 10 s after it last qualified (no flicker)
                {   const long long nowH = dpNowMs(); const double tk = tick > 0 ? tick : 0.25; cs.rankHeld = 0;
                    for (size_t i = 0; i < shown.size(); ++i) { lvc::Row& R = rows[shown[i]]; const long long key = (long long)std::llround(R.px / tk);
                        if (R.rank > 0) { cs.rankHold[key] = std::make_pair(std::make_pair(R.rank, R.bid), nowH); continue; }
                        auto it = cs.rankHold.find(key); if (it == cs.rankHold.end() || nowH - it->second.second > 10000) continue;
                        bool taken = false; for (size_t j = 0; j < shown.size(); ++j) if (rows[shown[j]].rank == it->second.first.first) taken = true;
                        if (taken) continue;
                        R.rank = it->second.first.first; R.bid = it->second.first.second; ++cs.rankHeld; }
                    for (auto it = cs.rankHold.begin(); it != cs.rankHold.end();) { if (nowH - it->second.second > 60000) it = cs.rankHold.erase(it); else ++it; } }
            }
        }
        cs.qShown = (int)topq.size();
    }
    long long maxLots = 0; for (size_t r : shown) maxLots = std::max(maxLots, rows[r].lots);
    if (S.levelPct) loadLevelPct();   // (2.40.0) the odds are no longer drawn; the table still feeds the V facts / status
    cs.lpShown = cs.lpGreen = cs.lpNoRow = cs.lpNoRoom = 0;
    auto rect = [&](short l, short t, short r, short b, COLOR c) { line(l, t, r, t, c, 1); line(r, t, r, b, c, 1); line(r, b, l, b, c, 1); line(l, b, l, t, c, 1); };
    auto lower = [](std::string a) { for (char& c : a) c = (char)std::tolower((unsigned char)c); return a; };
    auto chipCol = [&](const lvc::Chip& C, const PendLbl& P, bool& solid) -> COLOR {
        const std::string lt = lower(C.text);
        if (dpSessPoc(C.text)) { solid = true; return (COLOR)spc::colorOf(C.text); }   // (3.2.0) the session chart's colours
        if (lt.find("wpoc") != std::string::npos) { solid = true; return C_CYANB; }   // (14:41 "wpoc should be bright")
        if (lt.find("dpoc") != std::string::npos) { solid = false; return C_CYAN; }   // (14:41 "dpoc should be cyan")
        if (C.fam == lvc::KEY) { solid = true; return fade(P.col, P.stale ? 0.45f : 0.0f); }
        // (2.46.0, Rassul 12:22 CT "go with your recommendation") CR0 = resistance red, PS0 = support green (outline, like the other gamma chips)
        if (lt == "cr0") { solid = false; return C_SELL; }
        if (lt == "ps0") { solid = false; return C_BUY; }
        solid = false; return C_AMBER;
    };
    // pass 1: each row's badge width, line colour / style
    struct BG { size_t r; int y, w, l = 0; COLOR lc; bool dash; std::string odds; int yb = 0; bool on = true; size_t nChips = 0; int ow = 0; bool faint = false; bool plus = false; std::string lastText; bool two = false; int tx = 0; bool mg = false, pl = false; };   /* (2.98.0) tx / mg / pl: the Levels Profile's tick end, merged into another badge, ends with + */   // (2.97.0) two = the PS / CR line 2   // (2.96.0) plus = names were cut: lastText ("ONL+") replaces the last chip's text   // (2.70.0) faint = Asia / Open / DPoc only: faded badge, no line   // (2.34.0) ow = the odds text width (left-justified)   // (2.33.0) yb = the badge's row in the Key Levels column
    std::vector<BG> bgs;
    for (size_t r : shown) {
        const lvc::Row& R = rows[r]; if (R.chips.empty()) continue;
        BG g; g.r = r; g.y = yOf[r]; g.two = r < kOk.size() && kOk[r];   // (2.97.0) a PS / CR line 2 wanted (kol::chooseTwo decides if it fits)
        const PendLbl& P0 = pend[in[R.chips.front().member].idx];
        bool solid = true; g.lc = chipCol(R.chips.front(), P0, solid); g.dash = R.chips.front().fam != lvc::KEY && lower(R.chips.front().text).find("wpoc") == std::string::npos;
        if (R.chips.front().fam == lvc::KEY) g.lc = P0.col;
        if (dpRowFaint(R)) { g.faint = true; g.lc = fade(g.lc, DP_FAINT_FADE); }   // (2.70.0)
        int w = 4;
        for (const lvc::Chip& C : R.chips) w += textW(C.text.c_str(), kf, true) + 8 + 3;
        w += textW(P0.priceTxt.c_str(), kf, true) + 6;
        if (r < rowTag.size() && !rowTag[r].empty()) w += textW(rowTag[r].c_str(), kf, true) + 8 + 3;   // (2.56.0) the ENT / EXIT / 1/2 tag
        if (DP_RANK_CHIPS && R.rank > 0 && !cs.rkHide) w += std::max(bh - 2, textW((R.rank == 1 && cs.kOn) ? "K" : std::to_string(R.rank).c_str(), sf, true) + 6) + 3;   // (2.52.2) K only for the LP king; none while warming   // (2.42.0) the rank box after the names   // (2.52.1) as wide as its text ("10")
        // (2.34.0, Rassul 12:50 CT "the percentages should be behind the level names to the left justified. and the level name and value should be
        // right justified") w = the name chips + price badge only (RIGHT-justified at the column's right edge); the odds are separate text
        // LEFT-justified at the column's left edge; they must not meet (6 px apart) - the odds go first, then the last chips of a merged row
        g.nChips = R.chips.size();
        const int room = kW - 6;
        g.ow = g.odds.empty() ? 0 : textW(g.odds.c_str(), sf, false);
        if (!g.odds.empty() && w + 2 + 6 + g.ow + 4 > room) { g.odds.clear(); g.ow = 0; ++cs.keysOddsCut; }
        while (w + 2 > room && g.nChips > 1) { w -= textW(R.chips[g.nChips - 1].text.c_str(), kf, true) + 8 + 3; --g.nChips; ++cs.lvcChipsCut; }   // (2.42.0) the rank box is kept, a name chip goes first
        // (2.96.0, Rassul 2026-12-20, mockup column-widths v2: "a merged name that doesn't fit is cut to its first name + '+'") a cut row says so: the
        // last name kept carries "+" ("ONL+" for ONL/LonLO); its few extra pixels can cost one more name, never the first
        // and a chip whose own name is merged ("ONL/LonLO" - levels at one price) is cut name by name from the end: "ONL+"
        if (g.nChips > 0) {
            const std::string full = R.chips[g.nChips - 1].text; std::string t = full; const bool cutChips = g.nChips < R.chips.size();
            if (cutChips) t += "+";
            w += textW(t.c_str(), kf, true) - textW(full.c_str(), kf, true);
            while (w + 2 > room && g.nChips > 1 && cutChips && t.find('/') == std::string::npos) {   // the "+" cost one more whole chip
                w -= textW(t.c_str(), kf, true) + 8 + 3; --g.nChips; ++cs.lvcChipsCut;
                const std::string f2 = R.chips[g.nChips - 1].text; w += textW((f2 + "+").c_str(), kf, true) - textW(f2.c_str(), kf, true); t = f2 + "+"; }
            for (size_t sl; w + 2 > room && (sl = t.rfind('/')) != std::string::npos; ) {   // drop the last name of a merged chip
                const std::string t2 = t.substr(0, sl) + "+"; w += textW(t2.c_str(), kf, true) - textW(t.c_str(), kf, true); t = t2; ++cs.keysNameCut; }
            if (t != R.chips[g.nChips - 1].text) { g.plus = true; g.lastText = t; } }
        g.w = std::min(w + 2, room); bgs.push_back(g);
    }
    // pass 2 (2.33.0): every badge in the KEY LEVELS column at its own price row, in price order, never overlapping (cb::stack), below the
    // docked HOD/LOD table (a level the table covers gets its badge right below it, with a tick to its line - never hidden); none in the price area
    std::vector<bp::Box> placed;
    std::sort(bgs.begin(), bgs.end(), [](const BG& a, const BG& b) { return a.y < b.y; });
    // (2.98.0, Rassul 2026-12-21 17:11 CT "this looks correct ... build", mockup levels-profile-step2.html) THE LEVELS PROFILE: with a fresh MenthorQ
    // grid the column is the Options Profile mirrored (LevelsProfLogic): every strike on screen a row, the key levels named on their strike row
    // (their PS / CR strike when KeyOptLogic shows one, else the nearest). The rows above set the badges' place (g.on / yb / l / w), so the
    // other profiles' LRA_PFL_ rows, the level lines and the ticks to the true price work as before. No fresh grid / too narrow: the 2.97.0 plan.
    // (3.3.0, 3.4.0) THE PS / CR ZONES: the pullback's (the Options Profile's badges, LRA_OPZ_) and the day's (this panel's, 1.5x or more), half of Price Wave's ATR 13 deep (else this chart's ATR 14), from its last swing low / high
    double bandPts = 0; long bandLo = -1, bandHi = -1; std::vector<lvp::Zone> zones, dayZones, pull; const bool zOk = DP_PSCR_BAND && cs.spb == 180 && DP_KEYS_RIGHT && DP_LVP && !cs.sym.empty() && lastPx > 0, dayOk = zOk && kog.ok() && kol::fresh(kog.key, ctNowSec(), mqState == "signed-out") && std::isfinite((double)off);
    if (zOk) { double a = 0; std::string v; long long tl = 0, th = 0, ms = 0; const long long nm = dpNowMs(); char tail = 0;
        if (bb::bbGet(bb::key("LRA_SWG_", cs.sym, cs.spb, cs.chart), v) && v.size() < 160 && std::sscanf(v.c_str(), "%lld|%lld|%lld|%lf%c", &ms, &tl, &th, &a, &tail) == 4 && ms <= nm) {
            RTARRAYI bt(barDateTime); const long n = std::min<long>(nb, (long)bt.count); for (long i = n - 1, stop = std::max(0L, n - 2000); i >= stop && (bandLo < 0 || bandHi < 0); --i) { if (bandLo < 0 && (long long)bt[i] == tl) bandLo = i; if (bandHi < 0 && (long long)bt[i] == th) bandHi = i; } }
        if (!(a > 0) || !std::isfinite(a)) a = atr14(); bandPts = a > 0 && std::isfinite(a) ? lvp::BAND_ATR * a : 0;
        double pc = 0, pp = 0, pa = 0; tail = 0; v.clear(); if (dayOk && bandPts > 0 && bb::bbGet(bb::key("LRA_OPZ_", cs.sym, cs.spb, cs.chart), v) && v.size() < 160 && std::sscanf(v.c_str(), "%lld|%lf|%lf|%lf%c", &ms, &pc, &pp, &pa, &tail) == 4 && ms <= nm && nm - ms <= 7200000LL && std::isfinite(pc) && std::isfinite(pp)) {
            const double pz = pa > 0 && std::isfinite(pa) ? lvp::BAND_ATR * pa : bandPts; if (pp > 0) pull.push_back(lvp::Zone(pp, pz, true, true)); if (pc > 0) pull.push_back(lvp::Zone(pc, pz, false, true)); }   // as deep as the Buy / Sell rule takes it (the ATR in the post); (review 12:2x CT) up to 2 hours old (was 10 minutes): a chart that does not repaint in the daily break lost it, and with LRA_PCB_ on the board the Options Profile leaves its own out
        if (dayOk && bandPts > 0) for (int sd = 0; sd < 2; ++sd) { const kol::Chip& c = sd == 0 ? kWalls.ps.c : kWalls.cr.c; if (c.show()) zones.push_back(lvp::Zone(c.k + (double)off, bandPts, sd == 0, false)); }
        dayZones = zones; for (const lvp::Zone& q : pull) { bool dup = false; for (const lvp::Zone& z : dayZones) if (z.ps == q.ps && std::fabs(z.k - q.k) < 1e-6 * q.k) dup = true; if (!dup) zones.push_back(q); } }   // the same strike in both: one zone, the day's
    {   std::string body; const long long nm = dpNowMs(); if (dayOk && bandPts > 0) { char b[96]; std::snprintf(b, sizeof b, "|%.10g|%.10g|%.10g", kWalls.cr.c.show() ? kWalls.cr.c.k + (double)off : 0.0, kWalls.ps.c.show() ? kWalls.ps.c.k + (double)off : 0.0, bandPts / lvp::BAND_ATR); body = b; }
        const std::string kq = bb::key("LRA_PCB_", cs.sym, cs.spb, cs.chart); if (cs.pcbKey != kq) { if (!cs.pcbLast.empty()) bb::bbSet(cs.pcbKey, std::string()); cs.pcbLast.clear(); cs.pcbKey = kq; }   // another symbol / chart name: the old post goes
        if (!cs.sym.empty() && (body != cs.pcbLast || (!body.empty() && (nm - cs.pcbMs >= 1000 || nm < cs.pcbMs)))) { bb::bbSet(kq, body.empty() ? std::string() : std::to_string(nm) + body); cs.pcbLast = body; cs.pcbMs = nm; } }
    lvp::Out lvo;
    cs.lvpOn = false; cs.lvpLvR = cs.lvpLvRhid = 0; cs.lvpRows = cs.lvpText = cs.lvpPs = cs.lvpCr = cs.lvpVoi = cs.lvpMoi = cs.lvpMv = cs.lvpMg = cs.lvpHidden = cs.lvpMoved = cs.lvpCut = cs.lvpGap = 0; cs.lvpLiq = cs.lvpLiqHid = cs.lvpLiqOwn = 0; cs.lvpLiqNorm = 0; cs.lvpLiqMax = 0; cs.lvpLiqWhy.clear();
    if (DP_LVP && DP_KEYS_RIGHT) {
        const bool lfr = kog.ok() && kol::fresh(kog.key, ctNowSec(), mqState == "signed-out");
        cs.lvpNoGrid = !kog.ok(); if (!kog.ok()) cs.lvpWhy = cs.lvpLiqWhy = "no MenthorQ grid";
        else if (!(lastPx > 0) || !std::isfinite((double)off)) cs.lvpWhy = "no price";
        else if (kW < lvp::MIN_W) cs.lvpWhy = "column too narrow";
        else {
            std::vector<lvp::Lvl> lv(bgs.size());
            for (size_t i = 0; i < bgs.size(); ++i) { const BG& g = bgs[i]; if (g.r >= rows.size() || rows[g.r].chips.empty()) continue;
                const lvc::Row& R = rows[g.r]; lvp::Lvl& x = lv[i]; x.name = lvp::shortName(R.chips.front().text, R.chips.size() > 1); x.px = R.px; x.key = R.chips.front().fam == lvc::KEY;
                if (g.r < kOk.size() && kOk[g.r] && g.r < kch.size() && kch[g.r].on) { const kol::Chip& c = kch[g.r]; x.chip = true; x.chipK = c.k; } }
            lvp::In li; li.G = &kog; li.off = (double)off; li.last = lastPx; li.L = kL; li.R = kR; li.top = kTop0; li.bot = kBot0; li.fs = 10; li.kf = kf; li.bh = bh; li.dec = dec;
            li.ps = kWalls.ps.c; li.cr = kWalls.cr.c; li.psName = kPsName; li.crName = kCrName; if (lfr) { li.typP = kWalls.typP; li.typC = kWalls.typC; } li.close1 = kClose1; li.hTop = kTop; li.hBot = kBot; li.endAtr = atr14(); li.leftPs = kLeftPs; li.leftCr = kLeftCr;   /* (3.6.0) the ratio at every level */   // (2.99.0) the one PS / CR, named in the read on top
            li.stale = !lfr;   // (review 1.4) a grid that is not fresh keeps the profile (amber dot, its time; no PS / CR - KeyOptLogic gave none)
            {   const long long sod = kog.key % 86400; const int hh = (int)(sod / 3600), mm = (int)((sod % 3600) / 60); char tb[16];
                std::snprintf(tb, sizeof tb, "%d:%02d %s", (hh + 11) % 12 + 1, mm, hh < 12 ? "AM" : "PM"); li.gridTime = tb; }
            const bool wkUp = offWk.have && offWk.dist >= 0, wkDn = offWk.have && offWk.dist < 0;
            li.rest = &cs.rest;   // (3.0.0)
            li.zones = dayZones;   // (3.3.0, 3.4.0) only the day's go through the panel
            li.atr = bandPts > 0 ? bandPts / lvp::BAND_ATR : atr14();   // (3.3.1, Rassul 11:28 CT "use ATR instead so i know how many atr the support and resistance is from price") the band's ATR 13; without it the chart's own
            const OffLvl up0 = offUp, dn0 = offDn; const int ub0 = upBestY, db0 = dnBestY;
            for (int pass = 0; pass < 4; ++pass) {   // (3.7.2) a level whose own price is behind the header goes to the edge marker; its row can put one more behind
                li.upRows = (offUp.have ? 1 : 0) + (wkUp ? 1 : 0); li.dnRows = (offDn.have ? 1 : 0) + (wkDn ? 1 : 0);
                lvo = lvp::layout(li, lv, [&](double px) { PNT pp; pp.set((int)nb - 1, (float)px); return (int)pp.v; },
                                  [&](const std::string& t, int pt, bool bold) { return textW(t.c_str(), pt, bold); });
                if (!lvo.ok || !lvo.edges) break;
                const bool u0 = offUp.have, d0 = offDn.have; for (size_t i = 0; i < bgs.size(); ++i) if (lvo.edge[i] && bgs[i].r < rows.size()) rowOff(bgs[i].r, lvo.edge[i] == 1, bgs[i].y);
                if (offUp.have == u0 && offDn.have == d0) break; }
            if (!lvo.ok) { offUp = up0; offDn = dn0; upBestY = ub0; dnBestY = db0; }   // (review) the older badges come instead: they plan their own markers
            else for (int sd = 1; sd <= 2; ++sd) { OffLvl& o = sd == 1 ? offUp : offDn; std::vector<size_t> q; for (size_t i = 0; i < bgs.size(); ++i) if (lvo.edge[i] == sd && bgs[i].r < rows.size() && !rows[bgs[i].r].chips.empty() && rows[bgs[i].r].px != o.px) q.push_back(i);
                std::stable_sort(q.begin(), q.end(), [&](size_t x, size_t y) { return sd == 1 ? bgs[x].y > bgs[y].y : bgs[x].y < bgs[y].y; });
                if (!q.empty()) for (const lvc::Row& R : rows) if (R.px == o.px && !R.chips.empty()) { o.name = lvp::shortName(R.chips.front().text, R.chips.size() > 1); break; }   // (review) the first name keeps its "+" too
                for (const size_t i : q) { const lvc::Row& R = rows[bgs[i].r]; o.also.push_back(std::make_pair(lvp::shortName(R.chips.front().text, R.chips.size() > 1), R.px)); } }
            cs.lvpWhy = !lfr ? std::string(mqState == "signed-out" ? "MenthorQ signed out" : "grid not fresh") + " (amber, no PS / CR) - " + lvo.why : lvo.why;
            cs.lvpLiqWhy = lvo.liqWhy; if (!lvo.ok && lvo.why == "no strike on screen") { cs.lvpNoGrid = true; cs.lvpLiqWhy = lvo.why; }   // (3.0.2) the older badges are drawn: no room asked for the bars
            if (lvo.ok) {
                cs.lvpOn = true; cs.lvpLvR = lvo.lvR; cs.lvpLvRhid = lvo.lvRhid; cs.lvpRows = lvo.rows; cs.lvpText = lvo.rowsText; cs.lvpPs = lvo.ps; cs.lvpCr = lvo.cr; cs.lvpVoi = lvo.voi; cs.lvpMoi = lvo.moi; cs.lvpMv = lvo.mv; cs.lvpMg = lvo.mg;
                cs.lvpHidden = lvo.hidden; cs.lvpMoved = lvo.moved; cs.lvpCut = lvo.namesCut; cs.lvpGap = lvo.gap; cs.lvpLiq = lvo.liq; cs.lvpLiqHid = lvo.liqHid; cs.lvpLiqOwn = lvo.liqOwn; cs.lvpLiqNorm = lvo.liqNorm; cs.lvpLiqMax = lvo.liqMax;
                cs.kolShown = lvo.ps + lvo.cr; cs.kolPs = lvo.ps; cs.kolCr = lvo.cr; cs.kolVoi = lvo.voi;
                int uy = lvo.upY, dy = lvo.dnY;   // the edge markers in their reserved rows (as 2.36.0 / 2.39.0)
                if (offUp.have) { offLine(offUp, uy, true); cs.keysEdgeUp = offUp.name; ++cs.keysEdgeRow; uy += bh + 2; }
                if (offDn.have) { offLine(offDn, dy, false); cs.keysEdgeDn = offDn.name; ++cs.keysEdgeRow; dy -= bh + 2; }
                if (offWk.have) { const bool up = offWk.dist >= 0;
                    const std::string t = dpWeeklyOffText(offWk.px, offWk.dist, dec, up, [&](const std::string& x) { return textW(x.c_str(), sf, false); }, kW - 8);
                    textLJ((short)(kL + 4), (short)(up ? uy : dy), t.c_str(), (COLOR)0x00E8D5B0, sf, true); cs.weeklyText = t; }
                cs.keysTop = lvo.bandTop; cs.keysBot = lvo.bandBot;
                for (size_t i = 0; i < bgs.size(); ++i) { BG& g = bgs[i]; const lvp::Pos& q = lvo.pos[i]; g.on = q.on; g.two = false; g.tx = q.tickX; g.mg = q.merged; g.pl = q.plus;
                    if (q.on) { g.yb = q.y; g.l = q.x; g.w = q.w; if (!q.merged) placed.push_back(bp::mk(q.x, q.y - bh / 2 - 1, q.x + q.w, q.y + bh / 2 + 1)); if (q.moved || std::abs(q.y - g.y) > 1) ++cs.keysMoved; }
                    else if (lvo.edge[i]) { g.on = g.mg = true; g.yb = g.y; g.l = g.tx = kL + 1; g.w = 0; }   // (3.7.2) behind the header: its line on the chart stays, no badge and no tick
                    else ++cs.badgesDropped; }
            }
        }
    } else cs.lvpWhy = "off";
    if (!cs.lvpOn) {   // (2.52.3) the band of step 1 (same title row / table / marker rule); planKeys stacks with the push cap and may add a marker row
        // (2.97.0, independent review REVIEW-297 1.1) line 2 never costs a level: the badges are planned exactly as 2.96.0 (one row each); a
        // wanted PS / CR line 2 (biggest ratio first) is kept only if the plan with it shows the same badges and adds no edge row (kol::chooseTwo)
        std::vector<cb::Item> kit;
        {   std::vector<int> ly; std::vector<char> cand; std::vector<double> prio;
            for (const BG& g : bgs) { ly.push_back(g.y); cand.push_back(g.two ? 1 : 0); prio.push_back(g.r < kch.size() ? kch[g.r].ratio : 0.0); }
            auto planW = [&](const std::vector<int>& w, const std::vector<int>& h, std::vector<char>& on) -> int {
                std::vector<cb::Item> k2; for (size_t i = 0; i < w.size(); ++i) { cb::Item it; it.want = w[i]; it.h = h[i]; k2.push_back(it); }
                const cb::KeyPlan p2 = cb::planKeys(k2, kTop0, kBot0, kRowH, offUp.have, offDn.have, kWk, kFy, kPush);
                on.assign(w.size(), 0); for (size_t i = 0; i < w.size(); ++i) on[i] = p2.st[i] == cb::K_SHOWN && k2[i].shown ? 1 : 0;
                return (p2.up ? 2 : 0) + (p2.dn ? 1 : 0); };
            std::vector<char> two(bgs.size(), 0);
            if (std::find(cand.begin(), cand.end(), 1) != cand.end()) two = kol::chooseTwo(ly, cand, prio, bh, planW);
            for (size_t i = 0; i < bgs.size(); ++i) { if (bgs[i].two && !two[i]) ++cs.kolNoRoom; bgs[i].two = two[i] != 0; }
            std::vector<int> w, h; kol::layout(ly, two, bh, w, h);
            for (size_t i = 0; i < bgs.size(); ++i) { cb::Item it; it.want = w[i]; it.h = h[i]; kit.push_back(it); } }
        const cb::KeyPlan kp = cb::planKeys(kit, kTop0, kBot0, kRowH, offUp.have, offDn.have, kWk, kFy, kPush);
        for (size_t i = 0; i < bgs.size(); ++i) { BG& g = bgs[i];
            if (kp.st[i] == cb::K_UP || kp.st[i] == cb::K_DN) { rowOff(g.r, kp.st[i] == cb::K_UP, g.y); if (kp.outside[i]) ++cs.keysOut; } }
        cs.keysCapped = kp.capped; cs.badgesDropped += kp.dropped;
        if (kp.up && offUp.have) { offLine(offUp, kp.upY, true); cs.keysEdgeUp = offUp.name; ++cs.keysEdgeRow; }   // (2.36.0) the edge markers in the column
        if (kp.dn && offDn.have) { offLine(offDn, kp.dnY, false); cs.keysEdgeDn = offDn.name; ++cs.keysEdgeRow; }
        if (offWk.have && kp.wkY > 0) {   // (2.39.0, Rassul 13:02 CT "the weekly POC is missing") its own clearly named marker at the edge it is beyond, in the WPoc beige
            const bool up = offWk.dist >= 0;
            const std::string t = dpWeeklyOffText(offWk.px, offWk.dist, dec, up, [&](const std::string& x) { return textW(x.c_str(), sf, false); }, kW - 8);
            textLJ((short)(kL + 4), (short)kp.wkY, t.c_str(), (COLOR)0x00E8D5B0, sf, true);
            cs.weeklyText = t; }
        cs.keysTop = kp.top; cs.keysBot = kp.bot;
        for (size_t i = 0; i < bgs.size(); ++i) { BG& g = bgs[i]; g.on = kp.st[i] == cb::K_SHOWN && kit[i].shown; g.yb = kit[i].y - (g.two ? (bh + 1) / 2 : 0); g.l = DP_KEYS_RIGHT ? kL + 4 : kR - 3 - g.w;   // (2.40.0) left-justified, facing the price area   // (2.34.0) right-justified
            if (g.on) { placed.push_back(bp::mk(kL + 1, g.yb - bh / 2 - 1, kR - 1, g.yb - bh / 2 + bh + 1 + (g.two ? bh + 1 : 0))); if (std::abs(g.yb - g.y) > 1) ++cs.keysMoved; } }
    }
    if (!cs.sym.empty()) {   // (2.93.0) the shown key badges for the other profiles (LRA_PFL_): name, true price, badge row; re-stamped every 2 s, on change at once
        std::vector<pfb::Level> pl;
        for (const BG& g : bgs) { if (!g.on || g.r >= rows.size() || rows[g.r].chips.empty() || pl.size() >= pfb::MAX_ITEMS) continue;
            const lvc::Row& R = rows[g.r]; if (!std::isfinite(R.px) || dpSessPoc(R.chips.front().text)) continue;
            std::string nm = R.chips.front().text; const size_t sp = nm.find(' '); if (sp != std::string::npos) nm = nm.substr(0, sp);
            pfb::Level q; q.name = nm; q.px = R.px; q.y = g.yb; pl.push_back(q); }
        const long long nm2 = dpNowMs(); std::string body; for (const pfb::Level& q : pl) body += q.name + "@" + pfb::num(q.px) + "@" + std::to_string(q.y) + ";";
        if (body != cs.pflLast || nm2 - cs.pflMs >= 2000 || nm2 < cs.pflMs) { cs.pflLast = body; cs.pflMs = nm2; cs.pflN = (int)pl.size(); bb::bbSet(bb::key("LRA_PFL_", cs.sym, cs.spb, cs.chart), pfb::encLevels(nm2, pl)); } }
    // (2.53.0, Rassul 2026-11-04 "levels across the chart ... dim and thin", Proposal A) every shown level (key, volume, CR0 / PS0; not VWAP)
    // = a 1 px solid line across the price area at its TRUE price, its colour faded to ~30%; it stops at the Key Levels column (the badge tick
    // continues it) and is cut where the HOD/LOD table covers that row. Drawn before the badges.
    cs.gSegDrawn = 0; cs.xlines = 0; cs.xlinesVwap = 0; cs.xlinesHtf = 0; cs.xlinesRs = 0; cs.llMarksDrawn = 0; cs.llEndsDrawn = 0;   // (2.68.0)   // (2.64.0) per draw: a counter that grew on every repaint rewrote the status files on every repaint
    cs.bandsDrawn = 0; cs.bandText.clear();
    const std::vector<bdk::Box> lqBars = dpLqBars(cs.sym, cs.spb, cs.chart); cs.lqBars = (int)lqBars.size();   // (3.7.0)
    if (!zones.empty()) {   // (3.3.0) the zones on the chart: under the level lines and this indicator's marks; cut around the HOD / LOD table, the strip, the calendar and the options columns; the day's on to the panel (which has its own part)
        const int bx1 = ((g_lcW > 0 || g_optW > 0 || g_lvW > 0) && gexW > 0 && !OPT_COLS) ? colAll.l + volW + lqzW : kL;
        int vb0 = 0, vb1 = 0; if (getVisibleBars(&vb0, &vb1) != RTX_OK || vb1 < vb0) { vb0 = 0; vb1 = (int)nb - 1; }   // (3.3.1) a candle off the screen has no usable x
        std::vector<bdk::Box> offB = lqBars; if (hbOn) offB.push_back(hb);
        for (const char* k : { "LRA_RSB_", "LRA_ECR_", "LRA_OPC_", "LRA_OWC_" }) { std::string v; bb::Rect r; if (bb::bbGet(bb::key(k, cs.sym, cs.spb, cs.chart), v) && !v.empty() && bb::decBanner(v, -1, r) && r.r > r.l && r.b > r.t) offB.push_back(bdk::mk(r.l, r.t, r.r, r.b)); }
        for (const lvp::Zone& z : zones) { const long s0 = z.ps ? bandLo : bandHi; char tb[96]; std::snprintf(tb, sizeof tb, "%s%s %s %.*f to %.*f from %s", cs.bandText.empty() ? "" : " / ", z.pull ? "pullback" : "day", z.ps ? "PS" : "CR", dec, z.ps ? z.k : z.k - z.pts, dec, z.ps ? z.k + z.pts : z.k, s0 >= 0 ? "the last swing" : "the last candle"); cs.bandText += tb;
            int t = 0, b = 0, ys = 0; if (!lvp::bandY(z.k, z.pts, z.ps, [&](double q) { PNT pp; pp.set((int)nb - 1, (float)q); return (int)pp.v; }, kTop0, (int)pane.bottom - 1, t, b, ys)) continue;
            const int sw = (int)(s0 >= 0 ? s0 : z.pull ? std::max(0L, (long)nb - 21) : nb - 1); if (sw > vb1) continue;   // (review) the pullback's without a known swing: the last 20 candles (it ends at the last one)   // scrolled back to before that candle
            int bx0 = (int)pane.left + 1; if (sw >= vb0) { PNT p0; p0.set(sw, (float)z.k); bx0 = std::max((int)p0.h, bx0); }
            int bxe = bx1; if (z.pull && (int)nb - 1 <= vb1) { PNT p1; p1.set((int)nb - 1, (float)z.k); bxe = std::min(bx1, (int)p1.h); } if (bxe - bx0 < 4) continue;   // (12:07 CT "the pullback zone doesn't need to extend to the right , only the options levels profile CR and PS") the pullback's ends at the last candle
            std::vector<bdk::Box> q(1, bdk::mk(bx0, t, bxe, b)); for (const bdk::Box& o : offB) { std::vector<bdk::Box> q2; for (const bdk::Box& a : q) { bdk::Box out[4]; const int n = bdk::rectParts(o, a, out); for (int k = 0; k < n; ++k) q2.push_back(out[k]); } q.swap(q2); }
            for (const bdk::Box& a : q) { glass(a.l, a.t, a.r, a.b, (COLOR)(z.ps ? lvp::C_ZONE_PUT : lvp::C_ZONE_CALL)); ++cs.bandsDrawn; }
            if (!z.pull || ys < kTop0 || ys >= (int)pane.bottom) continue;   // (3.4.0, 12:05 CT) the day's: only the shading; the pullback's: a line at its strike
            std::vector<std::pair<int, int> > sg(1, std::make_pair(bx0, bxe)); for (const bdk::Box& o : offB) { std::vector<std::pair<int, int> > s2; for (const auto& a : sg) { int h[2][2]; const int n = bdk::hParts(o, a.first, a.second, ys, h); for (int k = 0; k < n; ++k) if (h[k][1] > h[k][0]) s2.push_back(std::make_pair(h[k][0], h[k][1])); } sg.swap(s2); }
            for (const auto& a : sg) line((short)a.first, (short)ys, (short)a.second, (short)ys, (COLOR)(z.ps ? lvp::C_PUT : lvp::C_CALL), 1); } }
    if (DP_XLINES && DP_KEYS_RIGHT) {
        const int x0 = (int)pane.left + 1, x1 = ((g_lcW > 0 || g_optW > 0 || g_lvW > 0) && gexW > 0 && !OPT_COLS) ? colAll.l + volW + lqzW - 1 : kL - 1; bool segInit = false; int segV0 = 0, segV1 = -1, segHw = 3; std::map<int, long long> segEnd; std::vector<const BG*> sessG;   // (2.64.0) the visible range, half a candle's width, the end times looked up this draw (was 2.60.0: every visible candle)
        for (const BG& g : bgs) {
            if (x1 <= x0) continue;
            if (g.r < rows.size() && !rows[g.r].chips.empty() && dpSessPoc(rows[g.r].chips.front().text)) { sessG.push_back(&g); continue; }   // (3.5.0) their own lines, below; (review) also when the badge found no room in the panel
            if (!g.on) continue;
            if (g.faint) { ++cs.xlinesVwap; continue; }   // (2.70.0) a faint level (Asia / Open / DPoc) draws no line
            const lvc::Row& R = rows[g.r]; bool onlyVw = !R.chips.empty(); for (const lvc::Chip& C : R.chips) if (C.text.compare(0, 4, "VWAP") != 0) onlyVw = false;
            if (onlyVw) { ++cs.xlinesVwap; continue; }
            bool onlyHt = !R.chips.empty(); int rs = 0; for (const lvc::Chip& C : R.chips) { std::string nm = C.text; for (char& ch : nm) if (ch == '\xB7') ch = '/'; if (!hsr::onlyHtf(nm)) onlyHt = false; if (!rs) rs = hsr::rsSide(nm); }   // (2.69.1) rs: the row carries R1 / R2 (+1) or S1 / S2 (-1)   // (2.66.0) a row that is only R1 / R2 / S1 / S2: lsCobSignal draws that line - no second one here (the liquidity stretches below still draw)
            if (g.y <= (int)pane.top + 1 || g.y >= (int)pane.bottom - 1) continue;
            int a = x0, b = x1;
            if (hbOn && g.y >= hb.t && g.y <= hb.b && hb.r > a && hb.l < b) { if (hb.l - 2 > a + 8) b = std::min(b, (int)hb.l - 2); else a = std::max(a, (int)hb.r + 2); }   // around the table
            if (b - a < 4) continue;
            if (!onlyHt) { const bool keyRow = !R.chips.empty() && R.chips.front().fam == lvc::KEY;   // (2.69.0) the badge's first level decides, as its colour does
                const COLOR lc = (COLOR)hsr::rsColour(rs, (unsigned long)g.lc); if (rs) ++cs.xlinesRs;   // (2.69.1, his "A") a line that carries R is red, S green - the fade and the width stay the row's
                { std::vector<std::pair<int, int> > sg(1, std::make_pair(a, b)); for (const bdk::Box& o : lqBars) { std::vector<std::pair<int, int> > s2; for (const auto& z : sg) { int h[2][2]; const int n = bdk::hParts(o, z.first, z.second, g.y, h); for (int k = 0; k < n; ++k) if (h[k][1] > h[k][0]) s2.push_back(std::make_pair(h[k][0], h[k][1])); } sg.swap(s2); }   // (3.7.0) around the liquidity profile's bars
                    for (const auto& z : sg) line((short)z.first, (short)g.y, (short)z.second, (short)g.y, fade(lc, keyRow ? DP_XLINE_KEY_FADE : DP_XLINE_FADE), keyRow ? DP_XLINE_KEY_W : 1); } ++cs.xlines; } else ++cs.xlinesHtf;   // (2.66.2) as 2.66.0: lsCobSignal / lsHtfSR draw the ONE line of an R / S level (2.66.1 drew a second one here)
            if (DP_LIQ_ON_LINES && !cs.gSegs.empty() && tick > 0) {   // (2.60.0) the bright stretches of this level (bar time = bar END)
                const long long key = (long long)std::llround(R.px / tick); bool any = false; for (const ColsState::GSeg& sg : cs.gSegs) if (sg.key == key) { any = true; break; }
                if (any) {   // (2.64.0) by bisection on the candles' end times (dpaudit::stretchRange): a few time conversions per stretch, not one per visible candle per draw
                    if (!segInit) { segInit = true; int v0 = 0, v1 = 0; RTARRAYI dts(barDateTime); if (getVisibleBars(&v0, &v1) != RTX_OK) { v0 = 0; v1 = (int)nb - 1; } segV0 = std::max(0, v0); segV1 = std::min(v1, std::min((int)nb, (int)dts.count) - 1);
                        if (segV1 > segV0) { PNT p0; p0.set(segV0, (float)R.px); PNT p1; p1.set(segV0 + 1, (float)R.px); segHw = std::max(2, std::abs((int)p1.h - (int)p0.h) / 2); } else segHw = 3; }
                    if (segV1 >= segV0) {
                        RTARRAYI dts(barDateTime);
                        auto endOf = [&](int k) -> long long { std::map<int, long long>::iterator it = segEnd.find(k); if (it != segEnd.end()) return it->second;
                            struct tm t; memset(&t, 0, sizeof(t)); long long e = 0; if (getLocaltime((RTDATE)dts[k], &t)) e = fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
                            segEnd[k] = e; return e; };
                        const long long spbS = cs.spb > 0 ? cs.spb : 180;
                        for (const ColsState::GSeg& sg : cs.gSegs) { if (sg.key != key) continue;
                            const long long endS = cs.ll.endIn(key, sg.bid, sg.t0, sg.t1 + spbS);   // (2.68.0) the line ENDS at the candle that broke the level (LevelLiq.h)
                            const long long t1 = endS > 0 ? std::min(sg.t1, endS - 1) : sg.t1;
                            int ka = -1, kb = -1; if (!dpaudit::stretchRange(segV0, segV1, endOf, sg.t0, t1, spbS, ka, kb)) continue;
                            PNT pa; pa.set(ka, (float)R.px); PNT pb; pb.set(kb, (float)R.px); const int xa = pa.h, xb = pb.h, hw = segHw;
                            const int la = std::max(a, xa - hw), lb = std::min(b, xb + hw); if (lb - la < 2) continue;
                        if (DP_LIQ_LINES_DRAWN) { line((short)la, (short)g.y, (short)lb, (short)g.y, sg.bid ? C_LQ_BID : C_LQ_ASK, 2); ++cs.gSegDrawn; if (endS > 0) ++cs.llEndsDrawn; } }
                        // (2.68.0) the drawn letters at their contact candle (decided at its close, redrawn from the record): green on a bid line,
                        // red on an offer line (the defender's colour - his rule green bullish / red bearish), dark letter, no border, no number
                        int lastMarkX = -10000;
                        for (const llq::Mark& m : cs.ll.marks()) { if (m.lvl != key || !cs.ll.drawLetter(m.letter)) continue;
                            int ka = -1, kb = -1; if (!dpaudit::stretchRange(segV0, segV1, endOf, m.endS - 1, m.endS - 1, spbS, ka, kb)) continue;
                            if (endOf(ka) != m.endS) continue;   // its candle is not on screen
                            PNT pm; pm.set(ka, (float)R.px); const int cx = pm.h; if (cx - 6 < a || cx + 6 > b) continue;
                            if (std::abs(cx - lastMarkX) < 14) continue;   // never two boxes on one another
                            box((short)(cx - 6), (short)(g.y - 7), (short)(cx + 6), (short)(g.y + 7), m.bid ? C_BUY : C_SELL);
                            const char txt[2] = { m.letter, 0 }; textC((short)cx, (short)g.y, txt, C_DARK, 10, true); lastMarkX = cx; ++cs.llMarksDrawn; } } } }
        }
        cs.sessLines = 0;
        if (!sessG.empty() && x1 > x0) {   // (3.5.0, Rassul 2026-12-29 15:47 CT "add a line for the piror session and ensure it is in the levels also", 15:48 "also add the LPoc for the prior session") the prior session's POC (cyan) and LPoc
            // (purple): 2 px from the first candle after that session's close to this panel, its words right of the last candle; cut around the strip, the calendar, the table and the options columns
            int v0 = 0, v1 = 0; if (getVisibleBars(&v0, &v1) != RTX_OK || v1 < v0) { v0 = 0; v1 = (int)nb - 1; } RTARRAYI dts(barDateTime); v0 = std::max(0, v0); v1 = std::min(v1, std::min((int)nb, (int)dts.count) - 1);
            if (v1 >= v0) {
                auto endAt = [&](int k) -> long long { struct tm t; memset(&t, 0, sizeof(t)); return getLocaltime((RTDATE)dts[k], &t) ? fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec) : 0; };
                std::vector<bdk::Box> off = lqBars, said; if (hbOn) off.push_back(hb);
                for (const char* k : { "LRA_RSB_", "LRA_ECR_", "LRA_OPC_", "LRA_OWC_" }) { std::string v; bb::Rect r; if (bb::bbGet(bb::key(k, cs.sym, cs.spb, cs.chart), v) && !v.empty() && bb::decBanner(v, -1, r) && r.r > r.l && r.b > r.t) off.push_back(bdk::mk(r.l, r.t, r.r, r.b)); }
                PNT pl; pl.set(v1, 0.0f); PNT pk; pk.set(std::max(v0, v1 - 1), 0.0f); const int hw = v1 > v0 ? std::max(1, std::abs((int)pl.h - (int)pk.h) / 2) : 3;
                for (const BG* g : sessG) { const spc::Pk* q = nullptr; for (const spc::Pk& w : cs.sess) if (w.nm == rows[g->r].chips.front().text) q = &w; if (!q || g->y <= (int)pane.top + 1 || g->y >= (int)pane.bottom - 1) continue;
                    int a = x0; if (endAt(v0) <= q->t0) { if (endAt(v1) <= q->t0) { if (v1 < (int)nb - 1) continue; a = (int)pl.h + hw; } else { int lo = v0, hi = v1; while (hi - lo > 1) { const int c = (lo + hi) / 2; if (endAt(c) > q->t0) hi = c; else lo = c; } PNT p0; p0.set(hi, (float)q->px); a = (int)p0.h - hw; } }   // hi = the first candle after the close
                    a = std::max(a, x0); if (x1 - a < 4) continue; const COLOR col = (COLOR)spc::colorOf(q->nm);
                    std::vector<std::pair<int, int> > sg(1, std::make_pair(a, x1)); for (const bdk::Box& o : off) { std::vector<std::pair<int, int> > s2; for (const auto& z : sg) { int h[2][2]; const int n = bdk::hParts(o, z.first, z.second, g->y, h); for (int k = 0; k < n; ++k) if (h[k][1] > h[k][0]) s2.push_back(std::make_pair(h[k][0], h[k][1])); } sg.swap(s2); }
                    for (const auto& z : sg) line((short)z.first, (short)g->y, (short)z.second, (short)g->y, col, 2); if (!sg.empty()) ++cs.sessLines;
                    if (v1 < (int)nb - 1) continue; const std::string words = q->nm + " " + dpaudit::priceText(mkt, q->px) + (spc::isL(q->nm) && q->lots > 0 ? " \xB7 " + std::to_string(q->lots) : std::string()); const char* b = words.c_str();
                    const int w = textW(b, 10, false), lx = std::max(a, (int)pl.h + hw) + 6; if (lx + w + 4 > x1) continue;
                    for (int side = -1; side <= 1; side += 2) { const int my = g->y + side * 9; const bdk::Box B = bdk::mk(lx, my - 7, lx + w, my + 7); bool ok = my - 7 > (int)pane.top && my + 7 < (int)pane.bottom; for (const bdk::Box& o : off) if (B.l < o.r && o.l < B.r && B.t < o.b && o.t < B.b) ok = false; for (const bdk::Box& o : said) if (B.l < o.r && o.l < B.r && B.t < o.b && o.t < B.b) ok = false;
                        for (const BG* o : sessG) if (o != g && o->y >= B.t && o->y <= B.b) ok = false; if (!ok) continue; textLJ((short)lx, (short)my, b, col, 10, false); said.push_back(B); break; } } } }
    }
    // (2.36.0, Rassul 16:26 CT "remove the drawing of levels across the chart") NO level line in the price area: only the badge's short
    // tick (<= 6 px) to the column's right edge at the level's price (2.53.0: the dim line above now runs up to it)
    for (const BG& g : bgs) {
        if (!g.on) continue;   // (2.33.0) a level whose badge did not fit is not drawn at all (counted as dropped)
        const int bR = g.l + g.w + 2;   // the badge's link to its line: level with it, or a tick from the moved badge's row to the line
        if (DP_KEYS_RIGHT) {   // (2.40.0) the tick runs from the column's LEFT edge (the price side) to the badge
            const int gl = (cs.lvpOn && g.tx > 0) ? g.tx : g.l;   // (2.98.0, review minor) the Levels Profile: to the row's first badge, never through another
            if (std::abs(g.yb - g.y) <= 1) { if (gl > kL + 1) line((short)kL, (short)g.y, (short)(gl - 1), (short)g.y, fade(g.lc, 0.5f), 1); }
            else { const int kx = std::min(gl - 1, kL + 3); line((short)kL, (short)g.y, (short)kx, (short)g.yb, g.lc, 1); if (kx < gl - 1) line((short)kx, (short)g.yb, (short)(gl - 1), (short)g.yb, fade(g.lc, 0.5f), 1); }
            continue; }
        if (std::abs(g.yb - g.y) <= 1) { if (bR < kR) line((short)bR, (short)g.y, (short)kR, (short)g.y, fade(g.lc, 0.5f), 1); }
        else { const int kx = std::max(bR, kR - 6); if (bR < kx) line((short)bR, (short)g.yb, (short)kx, (short)g.yb, fade(g.lc, 0.5f), 1); line((short)kx, (short)g.yb, (short)kR, (short)g.y, g.lc, 1); }
    }
    // (2.98.0) the Levels Profile: its rows (header, bars, amounts, tags, PS / CR + ratio), then each level's NAME on its strike row in the
    // level's own chip colours (no price, odds, rank or tag: the price axis and the rows carry them)
    if (cs.lvpOn) {
        for (const lvp::Item& it : lvo.items) {
            if (it.k == 0) box((short)it.l, (short)it.t, (short)it.r, (short)it.b, (COLOR)it.fill);
            else if (it.k == 2) line((short)it.l, (short)it.t, (short)it.r, (short)it.b, (COLOR)it.col, 1);
            else if (it.k == 3) glass(it.l, it.t, it.r, it.b, (COLOR)it.fill);   // (3.3.0) the PS / CR band
            else if (it.align == 1) textRJ((short)it.l, (short)it.t, it.s.c_str(), (COLOR)it.col, it.fs, it.bold);
            else if (it.align == 2) textC((short)it.l, (short)it.t, it.s.c_str(), (COLOR)it.col, it.fs, it.bold);
            else textLJ((short)it.l, (short)it.t, it.s.c_str(), (COLOR)it.col, it.fs, it.bold);
        }
        for (const BG& g : bgs) {
            if (!g.on || g.r >= rows.size() || rows[g.r].chips.empty()) continue;
            if (g.mg) { ++cs.badgesShown; continue; }   // (review 1.1) its name is in the "+" of the badge it joined; its line and tick are drawn
            const lvc::Row& R = rows[g.r]; const lvc::Chip& C = R.chips.front(); const PendLbl& P = pend[in[C.member].idx];
            std::string ctext = lvp::shortName(C.text, R.chips.size() > 1); if (g.pl && (ctext.empty() || ctext.back() != '+')) ctext += "+";
            const int t = g.yb - bh / 2, b = t + bh, x = g.l, w = g.w;
            bool solid = true; const COLOR cc0 = chipCol(C, P, solid); const COLOR cc = g.faint ? fade(cc0, DP_FAINT_FADE) : cc0;
            if (solid) {
                box((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), cc);
                if (P.pick) rect((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), 0x00FFFFFF);
                const bool dark = (0.299 * ((cc >> 16) & 0xFF) + 0.587 * ((cc >> 8) & 0xFF) + 0.114 * (cc & 0xFF)) >= 150.0;
                textLJ((short)(x + 4), (short)g.yb, ctext.c_str(), dark ? C_DARK : (COLOR)0x00FFFFFF, kf, true);
            } else {
                rect((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), P.stale ? fade(cc, 0.45f) : cc);
                textLJ((short)(x + 4), (short)g.yb, ctext.c_str(), P.stale ? fade(cc, 0.45f) : cc, kf, true);
            }
            if (R.members.size() > 1) ++cs.lvcMerged;
            ++cs.badgesShown; ++cs.lvcRows;
        }
    } else
    // the badges
    for (const BG& g : bgs) {
        if (!g.on) continue;
        const lvc::Row& R = rows[g.r];
        const int t = g.yb - bh / 2, b = t + bh, l = g.l, rgt = l + g.w;   // (2.33.0) the badge's row in the Key Levels column
        if (R.members.size() > 1) ++cs.lvcMerged;
        box((short)l, (short)t, (short)rgt, (short)b, C_COL);
        rect((short)l, (short)t, (short)rgt, (short)b, g.lc);
        int x = l + 3;
        const bool rankRight = !leftCol;   // (2.31.0) the column is on the right: the rank on the badge's RIGHT end, facing it
        // (2.37.0, Rassul approved 09:33 CT) left to right: [odds at the column's left edge] ... VALUE, NAME chip(s), LIQUIDITY RANK box right-most
        const PendLbl& P0 = pend[in[R.chips.front().member].idx];
        // (2.58.0, Rassul 2026-11-10 08:59 "switch the positions showing the level name before the level price") NAME chip(s), then the VALUE
        if (!DP_RANK_CHIPS && !cb::KEYS_LEFT && R.rank > 0 && !cs.rkHide) {   // (2.33.0) dropped: the liquidity column has its own ranks   // (2.30.0, Rassul 19:08 CT "we can put the rank on the left of the badge") the rank first, facing the liquidity column
            const std::string rk = std::to_string(R.rank); const int rl = rankRight ? rgt - 2 - (bh - 2) : l + 2, rr = rl + (bh - 2);
            const COLOR ring = R.bid ? C_BUY : C_SELL;
            RCT rb; rb.set((short)rl, (short)(t + 1), (short)rr, (short)(b - 1)); rb.draw(1, ring, R.rank == 1 ? (COLOR)0x00F8FAFC : (COLOR)0x001E293B, DRAW_OPAQUE, PAT_SOLID);
            const int rkw = textW(rk.c_str(), sf, true);
            textLJ((short)((rl + rr) / 2 - rkw / 2), (short)g.yb, rk.c_str(), R.rank == 1 ? C_DARK : (COLOR)0x00F8FAFC, sf, true);
            if (!rankRight) x = rr + 3;
        }
        for (size_t ci = 0; ci < g.nChips && ci < R.chips.size(); ++ci) { const lvc::Chip& C = R.chips[ci];
            const PendLbl& P = pend[in[C.member].idx];
            const std::string ctext = (g.plus && ci + 1 == g.nChips) ? g.lastText : C.text;   // (2.96.0) "ONL+": more names in this row than fit
            const int w = textW(ctext.c_str(), kf, true) + 8;
            bool solid = true; const COLOR cc0 = chipCol(C, P, solid); const COLOR cc = g.faint ? fade(cc0, DP_FAINT_FADE) : cc0;   // (2.70.0) a faint row: the chip faded too
            if (solid) {
                box((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), cc);
                if (P.pick) rect((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), 0x00FFFFFF);
                const bool dark = (0.299 * ((cc >> 16) & 0xFF) + 0.587 * ((cc >> 8) & 0xFF) + 0.114 * (cc & 0xFF)) >= 150.0;
                textLJ((short)(x + 4), (short)g.yb, ctext.c_str(), dark ? C_DARK : (COLOR)0x00FFFFFF, kf, true);
            } else {
                rect((short)x, (short)(t + 2), (short)(x + w), (short)(b - 2), P.stale ? fade(cc, 0.45f) : cc);
                textLJ((short)(x + 4), (short)g.yb, ctext.c_str(), P.stale ? fade(cc, 0.45f) : cc, kf, true);
            }
            x += w + 3;
        }
        textLJ((short)(x + 1), (short)g.yb, P0.priceTxt.c_str(), (COLOR)0x00F1F5F9, kf, true);   // (2.58.0) the value after the name chip(s)
        x += textW(P0.priceTxt.c_str(), kf, true) + 6;
        if (g.r < rowTag.size() && !rowTag[g.r].empty()) {   // (2.56.0) the tag, filled (ENT green long / red short, EXIT / 1/2 / rest amber), dark text
            const std::string& tg = rowTag[g.r]; const int tw = textW(tg.c_str(), kf, true) + 8; const int tl = std::max(l + 2, std::min(x, rgt - 1 - tw));
            box((short)tl, (short)(t + 2), (short)(tl + tw), (short)(b - 2), rowTagCol[g.r]);
            textLJ((short)(tl + 4), (short)g.yb, tg.c_str(), C_DARK, kf, true); x = tl + tw + 3; ++cs.ebDrawn;
        }
        if (DP_RANK_CHIPS && R.rank > 0 && !cs.rkHide) {   // (2.42.0, Rassul 10:35 CT) the liquidity rank AFTER the level name(s): K = the king, as in the Liquidity column
            const bool king = R.rank == 1 && cs.kOn; const std::string rk = king ? "K" : std::to_string(R.rank);   // (2.52.2)
            const int cw = std::max(bh - 2, textW(rk.c_str(), sf, true) + 6);   // (2.52.1) the chip as wide as its text ("10", "11"), at least the old square
            const int rl = std::min(x, rgt - 1 - cw), rr = rl + cw;
            const COLOR ring = R.bid ? C_BUY : C_SELL;
            RCT rb; rb.set((short)rl, (short)(t + 2), (short)rr, (short)(b - 2)); rb.draw(1, ring, king ? (COLOR)0x00F8FAFC : (COLOR)0x001E293B, DRAW_OPAQUE, PAT_SOLID);
            textC((short)((rl + rr) / 2), (short)g.yb, rk.c_str(), king ? C_DARK : (COLOR)0x00F8FAFC, sf, true);   // (2.52.1) centred by IRT
            ++cs.keysRankChips;
        }
        if (g.two && g.r < kch.size()) {   // (2.97.0, his "B: on line 2" + 14:48 "V>OI, in smaller font and abreviate the amount") "PS 9.6x 31k V>OI" under the badge
            const kol::Chip& c = kch[g.r];
            const int t2 = b + 1, b2 = t2 + bh, y2 = t2 + bh / 2;
            const COLOR cc = c.ps ? C_BUY : C_SELL;
            const std::string lab = kol::label(c), rt = kol::ratioText(c), am = kol::amountText(c.interest);
            const bool vo = kol::vOverOi(c); const int vf = kf - 1 >= 10 ? kf - 1 : kf;   // (review) smaller only above his 10 pt minimum, never bigger than the line
            const int wl = textW(lab.c_str(), kf, true) + 8, wr = textW(rt.c_str(), kf, true), wa = textW(am.c_str(), kf, false), wv = vo ? textW("V>OI", vf, false) : 0;
            const int room = kW - 8; int need = wl + 3 + wr;
            if (need > room) { ++cs.kolNarrow; } else {   // (review) a column too narrow for "PS 9.6x": no line 2
            const bool showA = need + 4 + wa <= room; if (showA) need += 4 + wa;
            const bool showV = vo && need + 4 + wv <= room; if (showV) need += 4 + wv;
            int x2 = DP_KEYS_RIGHT ? l : std::max(kL + 2, rgt - need);
            box((short)x2, (short)(t2 + 2), (short)(x2 + wl), (short)(b2 - 2), cc);
            const bool dk = (0.299 * ((cc >> 16) & 0xFF) + 0.587 * ((cc >> 8) & 0xFF) + 0.114 * (cc & 0xFF)) >= 150.0;
            textLJ((short)(x2 + 4), (short)y2, lab.c_str(), dk ? C_DARK : (COLOR)0x00FFFFFF, kf, true); x2 += wl + 3;
            textLJ((short)x2, (short)y2, rt.c_str(), cc, kf, true); x2 += wr + 4;
            if (showA) { textLJ((short)x2, (short)y2, am.c_str(), (COLOR)0x00E2E8F0, kf, false); x2 += wa + 4; }
            if (showV) textLJ((short)x2, (short)y2, "V>OI", C_GREYC, vf, false);
            ++cs.kolShown; if (c.ps) ++cs.kolPs; else ++cs.kolCr; if (showV) ++cs.kolVoi; }
        }
        if (!g.odds.empty()) textLJ((short)(kL + 4), (short)g.yb, g.odds.c_str(), C_GREYC, sf, false);   // (2.34.0) the odds LEFT-justified at the column's left edge
        ++cs.badgesShown; ++cs.lvcRows;
    }
    // (2.32.0) HELD (Rassul 11:08 / 11:27 CT "the HELD lines that show held and the line"): a shown level that HELD after its touch - its line
    // BRIGHT (side colour, 2 px) from the touch candle to the HELD candle and the word HELD right of the HELD candle; never over a candle or a
    // level badge (steps right a candle at a time, else no word - the line stays); final: drawn from the latched record, never repainted
    // (2.36.0, Rassul 16:51 CT approved) lsFlexLevels\DealerProfile\<MKT>-liqlevels.csv: one row per level badge shown in the Key Levels
    // column with the same liquidity match as its rank chip (the shown zones from the level out to 1 ATR beyond it, one-sided) - the data
    // for the MenthorQ Reader's liquidity section. Written once a minute, or on a change (at most every 5 s); atomic; small (<= ~20 rows).
    {   std::vector<DpLiqRow> lr;
        dpLiqMedians(cs.lpMedB, cs.lpMedA, cs.lpMedMs, mkt, cs.spb, dpNowMs());
        for (const BG& g : bgs) { if (!g.on || (g.r < rows.size() && !rows[g.r].chips.empty() && dpSessPoc(rows[g.r].chips.front().text))) continue; const lvc::Row& R = rows[g.r]; DpLiqRow x; x.px = R.px;
            for (size_t ci = 0; ci < R.chips.size(); ++ci) x.names += (ci ? "/" : "") + R.chips[ci].text;
            const int qi = (cs.qFromBoard && g.r < rowQ.size()) ? rowQ[g.r] : -1;
            if (qi >= 0 && (size_t)qi < topq.size()) { const TopQ& q = topq[(size_t)qi]; x.side = q.bid ? 1 : -1; x.lots = q.lots; x.rank = cs.rkHide ? 0 : q.rank; x.king = q.rank == 1 && cs.kOn && !cs.rkHide;   /* (2.52.2) */
                x.zlo = q.px - tick; x.zhi = q.px + tick; x.dist = tick > 0 ? std::llround(std::fabs(q.px - R.px) / tick) : 0;
                const double med = q.bid ? cs.lpMedB : cs.lpMedA; x.ratio = med > 0 ? (double)q.lots / med : 0; }
            lr.push_back(x); }
        cs.liqRows = (int)lr.size();
        {   // (2.37.0) every change of a level's rank -> lsFlexLevels\DealerProfile\<MKT>-liqlevels-history-<session>.csv (append only on change)
            if (cs.histMkt != mkt) { cs.histMkt = mkt; cs.rankHist = lrk::History(); }
            std::vector<lrk::Row> hr; for (const DpLiqRow& x : lr) { lrk::Row h; h.level = x.names; h.price = dpaudit::priceText(mkt, x.px); h.rank = x.rank; h.lots = x.lots; hr.push_back(h); }
            const long long ctS = ctNowSec();
            if (ctS > 0 && !mkt.empty()) { const std::string sess = lrk::sessionKey(ctS); const std::vector<std::string> ch = cs.rankHist.changes(sess, hr, ctS * 1000LL);
                if (!ch.empty()) { if (dpHistAppend(dpFlexDir() + "DealerProfile\\" + mkt + "-liqlevels-history-" + sess + ".csv", ch)) { ++cs.histWrites; cs.histLines += (int)ch.size(); } else { ++cs.histFails; cs.rankHist.last.clear(); } } }
        }
        if (DP_LIQ_ON_LINES && !mkt.empty()) {   // (2.61.0) the stretches -> <MKT>-liqlines-<session>.csv: at the start, then at most once a minute while it grows
            const long long ctS = ctNowSec(); std::vector<std::string> ln; std::vector<size_t> who;
            if (ctS > 0) for (size_t i = 0; i < cs.gSegs.size(); ++i) { ColsState::GSeg& g = cs.gSegs[i]; if (g.logged == g.t1 || (g.logged > 0 && g.t1 - g.logged < 60) || g.name.empty()) continue;
                std::string nm = g.name; for (size_t c = 0; c < nm.size(); ++c) if (nm[c] == '|' || nm[c] == ',' || nm[c] == '\n' || nm[c] == '\r') nm[c] = ' ';
                char b[256]; std::snprintf(b, sizeof b, "L|%lld|%s|%s|%d|%lld|%lld|%lld|%d", g.key, dpaudit::priceText(mkt, g.px).c_str(), nm.c_str(), g.bid ? 1 : -1, g.t0, g.t1, g.lots, g.pct); ln.push_back(b); who.push_back(i); }
            if (!ln.empty()) { if (dpHistAppend(dpFlexDir() + "DealerProfile\\" + mkt + "-liqlines-" + lrk::sessionKey(ctS) + ".csv", ln)) { for (size_t i : who) cs.gSegs[i].logged = cs.gSegs[i].t1; cs.gSegLines += (int)ln.size(); } else ++cs.gSegFails; } }
        dpLiqWrite(cs.liqLastMs, cs.liqLastBody, cs.liqWhy, cs.liqWrites, mkt, dpLiqBody(mkt, lr, atr, dec), ctNowSec() * 1000LL, dpNowMs());
    }
    // (2.36.0, Rassul 16:26 CT: remove the Liquidity HELD lines) no HELD line / word in the price area any more; HELD shows as the tag in the
    // liquidity column's tag lane (below); the touch record and the outcome logic are unchanged
    cs.ttHeld = cs.ttHeldText = cs.ttHeldNoRoom = cs.ttHeldClipped = 0;
    // (2.43.0, Rassul 2026-11-02 10:56-10:59 CT mockup real_liq v4) THE HELD LINE of a graded liquidity node (S code 32 = HELD: price went 1 ATR
    // the defenders' way before a 3-min block closed through the zone): 2 px in the side colour (bid green / offer red) at the node's price
    // from the touch candle to the candle where it held, the word HELD after it when there is room; a broken node draws nothing; NQ never.
    cs.heldLines = cs.heldWords = cs.gradeTags = cs.gradeTesting = cs.heldNamed = cs.heldSkipped = cs.gradeHeld = 0;
    static const bool DP_HELD_LINES = false;   // (2.51.0, Rassul 09:34 CT "remove the held lines")
    if (DP_HELD_LINES && mkt != "NQ") {
        bool any = false; for (const ColsState::GradeF& g : cs.grades) any = any || g.code == 32;
        const long nbars = getBarCount(); RTARRAYI dtH(barDateTime);
        if (any && nbars > 2 && (long)dtH.count >= nbars) {
            const int nb2 = (int)std::min<long>(nbars, 900); std::vector<long long> endS((size_t)nb2, 0);   // the last bars' END times, Central seconds
            for (int k = 0; k < nb2; ++k) { const int i = (int)nbars - nb2 + k; struct tm bt; memset(&bt, 0, sizeof(bt)); if (getLocaltime((RTDATE)dtH[i], &bt)) endS[(size_t)k] = fr::ctAbs(bt.tm_year + 1900, bt.tm_mon + 1, bt.tm_mday, bt.tm_hour * 3600 + bt.tm_min * 60 + bt.tm_sec); }
            auto barOf = [&](long long sec) -> int { for (int k = 0; k < nb2; ++k) if (endS[(size_t)k] > 0 && endS[(size_t)k] >= sec) return (int)nbars - nb2 + k; return -1; };
            const int xMax = col.l - 4;
            // (2.50.0, Rassul 13:18 CT screenshot: HELD words piled on each other) the biggest node first; a HELD whose line or word would
            // sit on one already drawn is skipped (one HELD per spot)
            std::vector<const ColsState::GradeF*> hs; for (const ColsState::GradeF& g : cs.grades) if (g.code == 32) hs.push_back(&g);
            auto lotsOf = [&](const ColsState::GradeF* g) { auto it = cs.gradeAtTouch.find(std::make_pair(g->bar, g->side)); return it == cs.gradeAtTouch.end() ? 0LL : it->second.second; };
            std::stable_sort(hs.begin(), hs.end(), [&](const ColsState::GradeF* a, const ColsState::GradeF* b) { return lotsOf(a) > lotsOf(b); });
            struct HB { int l, t, r, b; }; std::vector<HB> used;
            auto hit = [&](const HB& x) { for (const HB& u : used) if (x.l < u.r && u.l < x.r && x.t < u.b && u.t < x.b) return true; return false; };
            for (const ColsState::GradeF* gp : hs) { const ColsState::GradeF& g = *gp;
                const int i0 = barOf(g.bar), i1 = barOf(g.bar + (long long)std::llround(g.val)); if (i0 < 0 || i1 < 0) continue;
                const double py = 0.5 * (g.lo + g.hi);
                PNT a; a.set(i0, (float)py, kBarCenter); PNT c; c.set(i1, (float)py, kBarCenter);
                if (a.v <= pane.top + 2 || a.v >= pane.bottom - 2) continue;
                const int x0 = std::max((int)pane.left + 1, (int)a.h), x1 = std::min(xMax, (int)c.h); if (x1 <= x0) continue;
                const COLOR lc = g.side > 0 ? C_LQ_BID : C_LQ_ASK;   // (2.65.2) the HELD line on the chart: blue / orange
                {   const HB lb{ x0, (int)a.v - 8, x1, (int)a.v + 8 }; if (hit(lb)) { ++cs.heldSkipped; continue; } used.push_back(lb); }   // (2.50.0, 13:25 CT "look at the number of held lines") one HELD per spot: any other within 8 px over the same candles is skipped
                line((short)x0, (short)a.v, (short)x1, (short)a.v, lc, 2); ++cs.heldLines;
                // (2.45.0, Rassul 12:12 CT "held line should mention the lotsize and rank") "HELD 854 #2" (K = the king), frozen at the touch
                std::string hw = "HELD";
                { auto it = cs.gradeAtTouch.find(std::make_pair(g.bar, g.side));
                  if (it != cs.gradeAtTouch.end()) hw += "  " + std::to_string(it->second.second) + "  " + (it->second.first == 1 ? std::string("K") : "#" + std::to_string(it->second.first)); }
                int ww = textW(hw.c_str(), sf, true);
                if (x1 + 6 + ww >= xMax) { hw = "HELD"; ww = textW(hw.c_str(), sf, true); }
                if (x1 + 6 + ww < xMax) { const HB wb{ x1 + 6, (int)a.v - 7, x1 + 6 + ww, (int)a.v + 7 };
                    if (!hit(wb)) { used.push_back(wb); textLJ((short)(x1 + 6), (short)a.v, hw.c_str(), lc, sf, true); ++cs.heldWords; if (hw.size() > 4) ++cs.heldNamed; } }
            }
        }
    }
    // (2.30.0) the LIQUIDITY TOP 10 (left column): rank chip, a bar pointing toward price (grows right), the lots - at each order's own price
    if (cs.qFromBoard) {
        MuteGuard mg1(muteDraw, !DP_LIQ_COL);   // (2.71.0) the king / rows are decided and posted, not drawn
        long long mx = 1; for (const TopQ& q : topq) mx = std::max(mx, q.lots);
        // (2.31.1) only on-screen levels are drawn in the column; the ranks / king were decided over the whole book
        std::vector<cb::Item> it2; std::vector<size_t> drawn; for (size_t k = 0; k < topq.size(); ++k) if (topq[k].on) { cb::Item it; it.want = topq[k].y; it.h = bh + 1; it2.push_back(it); drawn.push_back(k); }
        // (2.40.0 cleanup) no KING rows (the king is rank 1) and no touch-tag rows / lane (STAYS / GONE removed)
        int fy = (pane.top + pane.bottom) / 2; if (lastPx > 0) { PNT p; p.set((int)nb - 1, (float)lastPx); fy = p.v; }
        bool offBelow = false; for (const TopQ& q : topq) if (!q.on && q.y > pane.top + bh + 4) offBelow = true;   // (2.31.1) room for the bottom edge marker
        cs.badgesDropped += cb::stack(it2, pane.top + 2 * bh + 10, pane.bottom - 4 - (offBelow ? bh + 2 : 0), fy);
        // (2.31.0) left column: rank | bar -> | lots (bar grows toward price on the right). Right (outer) column, Rassul 06:38 "rank and amount
        // should switch places": rank nearest price (the column's left edge) | <- bar anchored at the outer side, pointing toward price | lots
        // (2.39.0, Rassul 13:02 CT "a big unused black area right of the size bars / lot numbers") the bars use the column: the reserve right of
        // the bar = the longest amount label actually drawn (+ 6 px) and the tag lane only while a tag is drawn (was always 34 px + the tag lane)
        // (2.40.0) the whole-book row text: "265  100%" (% of the king), a level-linked node adds its level names ("164  62%  PDL/PFL")
        // (2.43.0) the real-liquidity grade of a row: the newest grade (testing or decided) whose zone holds the node, same side; NQ: never shown
        const long long nowG = ctNowSec();
        auto gradeOf = [&](const TopQ& q) -> const ColsState::GradeF* {
            if (mkt == "NQ") return nullptr; const ColsState::GradeF* best = nullptr;
            // (2.50.0) +-2.5 ticks around the zone: a node re-centring by a tick no longer drops its grade
            for (const ColsState::GradeF& g : cs.grades) { if (g.code > 31 || g.side != (q.bid ? 1 : -1) || q.px < g.lo - tick * 2.5 || q.px > g.hi + tick * 2.5) continue;
                if (g.code == 31 && nowG > 0 && nowG - g.bar > 3600) continue;                 // a grade shows for 60 min after its touch
                if (!best || g.bar > best->bar) best = &g; }
            const long long key = (long long)std::llround(q.px / (tick > 0 ? tick : 0.25)), nowH = dpNowMs();
            if (best) { cs.gradeHold[key] = std::make_pair(*best, nowH); return best; }
            {   // (2.50.0, Rassul 13:18 CT "sometimes they have the letters and sometimes they dont") the last grade on this node stays 10 s
                auto it = cs.gradeHold.find(key); if (it != cs.gradeHold.end() && nowH - it->second.second <= 10000 && it->second.first.side == (q.bid ? 1 : -1)) { ++cs.gradeHeld; return &it->second.first; } }
            return best; };
        auto scoreOf = [&](const ColsState::GradeF* g) -> std::string {
            if (!g) return std::string();
            if (g->code == 30) { const int s = std::max(0, (int)std::lround(g->val)); char b[16]; std::snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); return b; }
            const int m = (int)std::lround(g->val); if (m & 16) return "broke";
            int n = 0; for (int bit = 1; bit <= 8; bit <<= 1) n += (m & bit) ? 1 : 0; return std::to_string(n) + "/4"; };
        auto bookText = [&](const TopQ& q) { if (cs.gNative) return std::to_string(q.lots) + (q.gTag == 2 ? " S20" : q.gTag == 1 ? " ?" : "") + (q.etag.empty() ? std::string() : " " + q.etag);   // (2.56.0) + the EXIT tag on its book row   // (2.55.1, Rassul 13:59 CT "Remove the % real. It is just taking up space")   // (2.54.0) the native top book: lots + its tag only (mockup E9QjUViBERJrEpJruVPKie)
            std::string t = std::to_string(q.lots); const std::string sc = scoreOf(gradeOf(q)); if (!sc.empty()) t += "  " + sc;
            t += "  " + std::to_string(q.pct) + "%"; return t; };   // (2.47.0, Rassul 12:27 CT) no level names on the liquidity rows: the rank shows on the level's badge
        // (2.52.1) ONE rank-box width for the column (boxes stay aligned): the widest shown rank label + 6, at least the old square
        int RKW = bh - 2;
        for (const TopQ& q : topq) { if (!q.on) continue; const std::string rk0s = (cs.bookMode && q.rank == 1 && cs.kOn) ? std::string("K") : std::to_string(q.rank);   // (2.52.2)
            RKW = std::max(RKW, textW(rk0s.c_str(), sf, true) + 6); }
        int LOTW = 0;
        {   const long long nowS0 = ctNowSec();
            for (const TopQ& q : topq) { if (!q.on) continue; if (cs.bookMode) { LOTW = std::max(LOTW, textW(bookText(q).c_str(), sf, q.rank == 1 && cs.kOn)); continue; }
                std::string lt0 = (q.dim ? "~" : "") + std::to_string(q.lots);
                if (q.since > 0) { const long long age = nowS0 > q.since ? (nowS0 - q.since) / 60 : -1; if (age >= 1 && age < 7 * 24 * 60) lt0 += age >= 60 ? " \xB7 0h00" : " \xB7 00m"; }
                LOTW = std::max(LOTW, textW(lt0.c_str(), sf, false)); }
            LOTW = std::min(LOTW + 6, (col.r - col.l) * (cs.bookMode ? 3 : 2) / (cs.bookMode ? 5 : 4)); }   // (2.40.0) book rows may carry level names: up to 60% of the column
        {   // (2.45.0) the grade tags R S notP F need room on the bar area: the label reserve never takes it (level names shorten to fit)
            // (2.46.0) exact room: bar area >= the tags' width + 2 px
            bool anyG = false; for (const TopQ& q : topq) if (q.on && cs.bookMode && gradeOf(q)) anyG = true;
            if (anyG) { int need = 0; const char* L4[4] = { "R", "S", "\xACP", "F" }; for (int k4 = 0; k4 < 4; ++k4) need += textW(L4[k4], sf, true) + 6;
                const int rk0 = (DP_LIQ_RANK_RIGHT || DP_LIQ_RANK_FRONT) ? RKW : 0; LOTW = std::max(0, std::min(LOTW, (col.r - col.l) - rk0 - 17 - need - 2)); } }
        const int TGR = 0;   // (2.40.0 cleanup) no tag lane
        const bool rkR = DP_LIQ_RANK_RIGHT && cs.bookMode;   // (2.42.0) the rank box at the row's RIGHT end, after the lots / pct / level label
        const bool rkF = DP_LIQ_RANK_FRONT && cs.bookMode;   // (2.52.0) the rank box at the row's FRONT (RKX = col.l + 4), the bar / letters after it, the label 4 px after the bar
        const int RKX = rkR ? col.r - 3 - RKW : col.l + 4, TXR = rkR ? RKX - 4 : col.r - 4;   // (2.52.1) RKW
        const int BX = rkR ? col.l + 4 : RKX + RKW + 3, BAR_R = TXR - 4 - LOTW, BW = std::max(12, BAR_R - BX);
        cs.lqBarW = BW; cs.lqLotW = LOTW; cs.lqTagLane = TGR;
        std::vector<sb::Fact> qf;
        for (size_t k = 0; k < topq.size(); ++k) { const TopQ& q = topq[k]; sb::Fact f; f.bar = (long long)time(nullptr); f.lo = f.hi = q.px; f.side = q.bid ? 1 : -1; f.val = (double)q.lots; f.code = q.rank; f.state = q.dim ? 1 : 0; qf.push_back(f);
        }
        {   // (2.31.1) ranked rows off screen: one small edge marker per edge (arrow, "K price" when the king is there, then the other ranks), never a re-rank
            for (int e = 0; e < 2 && !(cs.bookMode && cs.rkHide); ++e) { const bool up = e == 0; std::string txt; bool any = false; COLOR ac = (COLOR)0x00F8FAFC;   // (2.52.2) no ranks while warming
                for (const TopQ& q : topq) { if (q.on || (q.y <= pane.top + bh + 4) != up) continue; any = true;
                    if (q.rank == 1 && cs.kOn) { ++cs.qKingOff; ac = q.bid ? C_BUY : C_SELL; txt = std::string(q.dim ? "~K " : "K ") + dpaudit::priceText(mkt, q.px) + (txt.empty() ? "" : " ") + txt; }
                    else txt += (txt.empty() ? "" : " ") + std::string("#") + std::to_string(q.rank); }
                if (!any) continue;
                const int yc = up ? pane.top + 2 * bh + 10 - bh / 2 : pane.bottom - 4 - bh / 2, ax = col.l + 4 + (bh - 2) / 2;
                for (int d = 0; d < 4; ++d) line((short)(ax - d), (short)(up ? yc - 3 + d : yc + 3 - d), (short)(ax + d), (short)(up ? yc - 3 + d : yc + 3 - d), ac, 1);
                textLJ((short)(ax + 7), (short)yc, txt.c_str(), (COLOR)0x00CBD5E1, sf, false); }
        }
        for (size_t d = 0; d < drawn.size(); ++d) {
            if (!it2[d].shown) continue;
            const size_t k = drawn[d]; const TopQ& q = topq[k];
            const int yc = it2[d].y, t = yc - bh / 2, b = t + bh;
            if (std::abs(yc - q.y) > 1) { if (outerCol) line((short)col.l, (short)q.y, (short)(col.l + 4), (short)yc, 0x00475569, 1); else line((short)col.r, (short)q.y, (short)(col.r - 6), (short)yc, 0x00475569, 1); }
            const COLOR base = q.dim ? fade(q.bid ? C_BUY : C_SELL, 0.45f) : (q.bid ? C_BUY : C_SELL);   // (2.31.1) moving / quoting = dimmed
            if (cs.bookMode && cs.gNative && DP_NODE_STYLE) {   // (2.59.0) THE NODE: rank (no box) | node anchored at the outer edge, pointing at price | inside from the tip: [level] lots pct% time [tags]
                const bool king = q.rank == 1 && cs.kOn; const std::string rk = (cs.rkHide || q.extra) ? std::string() : king ? "K" : std::to_string(q.rank);   // (2.65.0) a level liquidity row has no rank
                const long long kl = cs.bKing > 0 ? cs.bKing : mx; const int XL = col.l + 4, XR = col.r - 3, rkw = rk.empty() ? 0 : textW(rk.c_str(), sf, true) + 4;
                const int NW = std::max(12, XR - (XL + rkw)); const int fl = std::max(6, (int)std::lround((double)NW * std::min(1.0, (double)q.lots / (double)std::max(1LL, kl))));
                const COLOR nodeCol = q.extra ? fade(base, 0.35f) : base;   // (2.65.0) level liquidity: dimmer than a top-3 node
                const int nx = XR - fl; box((short)nx, (short)(t + 1), (short)XR, (short)(b - 1), nodeCol);
                std::string rest; if (q.since > 0) { const long long nowS = ctNowSec(), age = nowS > q.since ? (nowS - q.since) / 60 : 0;
                    if (age >= 1 && age < 24 * 60) { char ab[24]; if (age >= 60) std::snprintf(ab, sizeof(ab), "%lldh%02lld", age / 60, age % 60); else std::snprintf(ab, sizeof(ab), "%lldm", age); rest = ab; } }
                const std::string tag = std::string(q.gTag == 2 ? " S20" : q.gTag == 1 ? " ?" : "") + (q.etag.empty() ? std::string() : " " + q.etag);
                const bool kRow = !q.extra && q.rank == 1;   // (2.67.0) the king row: "8  1m  L" - no %, the mark after the rest time
                const std::string mk = q.mark ? "  " + std::string(1, q.mark) : std::string();
                const std::string core = kRow ? std::to_string(q.lots) : std::to_string(q.lots) + "  " + std::to_string(q.pct) + "%";
                std::string mt = core + (rest.empty() ? std::string() : "  " + rest) + mk + tag; const int room = XR - 3 - (XL + rkw);
                if (textW(mt.c_str(), sf, true) > room) mt = core + mk + tag;                               // too narrow: the time goes first (never the mark)
                if (textW(mt.c_str(), sf, true) > room) mt = std::to_string(q.lots) + mk + tag;
                if (q.mark) ++cs.kingMarkDrawn;
                const int wM = textW(mt.c_str(), sf, true);
                std::string nm = q.names; int wB = 0;
                if (!nm.empty()) { auto wOf = [&](const std::string& x) { return textW(x.c_str(), sf, true); }; const int rb = room - wM - 12;
                    if (wOf(nm) > rb) { nm = cb::fitName(nm, rb, wOf); if (!nm.empty() && nm != q.names && nm.back() != '+') nm.clear(); }
                    if (!nm.empty()) wB = wOf(nm) + 8; }
                const int tw = wM + (wB > 0 ? wB + 4 : 0); const int tx = std::max(XL + rkw, std::min(nx + 4, XR - 3 - tw)); int x = tx;
                if (wB > 0) { box((short)x, (short)(t + 3), (short)(x + wB), (short)(b - 3), (COLOR)0x00FFFFFF); textC((short)(x + wB / 2), (short)yc, nm.c_str(), C_DARK, sf, true); x += wB + 4; }   // the level badge: white, no border, left of the liquidity
                // (2.65.0, Rassul 08:10 CT "make the white wiriting black in the green nodes ... to make it more readable") the lots in dark ink when they sit on the node
                textLJ((short)x, (short)yc, mt.c_str(), dpInkOn(nodeCol, x >= nx), sf, true); if (x >= nx) ++cs.gDarkInk;
                if (!rk.empty()) { const int re = std::min(nx, tx) - 4; textLJ((short)(re - (rkw - 4)), (short)yc, rk.c_str(), base, sf, true); }   // the rank outside, in front of the node, no background
                ++cs.gNodes; ++cs.lvcLiq; continue; }
            if (cs.bookMode) {   // (2.40.0) [K / rank] | bar (length = % of the king; a level-linked node dimmer) | "lots  pct%  [level names]"
                const bool king = q.rank == 1 && cs.kOn; const std::string rk = cs.rkHide ? std::string() : king ? "K" : std::to_string(q.rank);   // (2.52.2) K = the LP king; blank while warming
                const long long kl = cs.bKing > 0 ? cs.bKing : mx;
                const int fl = std::max(6, (int)std::lround((double)BW * std::min(1.0, (double)q.lots / (double)std::max(1LL, kl))));
                box((short)(BAR_R - fl), (short)(t + 3), (short)BAR_R, (short)(b - 3), fade(base, q.extra ? 0.6f : 0.35f));
                const ColsState::GradeF* gq = gradeOf(q); const std::string sc = scoreOf(gq);
                if (gq) { const std::pair<long long, int> key(gq->bar, gq->side);
                          // (2.50.0) the size BEFORE it was eaten: the most lots and the best rank seen while the grade was testing ("HELD 2 #3" fix)
                          auto ga = cs.gradeAtTouch.find(key);
                          if (ga == cs.gradeAtTouch.end()) cs.gradeAtTouch[key] = std::make_pair(q.rank, q.lots);
                          else if (gq->code == 30) { if (q.lots > ga->second.second) ga->second.second = q.lots; if (q.rank < ga->second.first) ga->second.first = q.rank; }
                          if (cs.gradeAtTouch.size() > 200) cs.gradeAtTouch.erase(cs.gradeAtTouch.begin()); }
                std::string lt = bookText(q);
                if (q.extra && textW(lt.c_str(), sf, king) > TXR - (BAR_R + 4)) {   // too long: the level names shortened to fit ("PDH+"), never past the column
                    const std::string base = std::to_string(q.lots) + (sc.empty() ? "" : "  " + sc) + "  " + std::to_string(q.pct) + "%";
                    // (2.46.0) whole names only ("VAH+", "PFL+", or "VAH"), never cut inside a name ("VA")
                    const int room = TXR - (BAR_R + 4) - textW((base + "  ").c_str(), sf, king);
                    auto wOf = [&](const std::string& x) { return textW(x.c_str(), sf, king); };
                    std::string nm = cb::fitName(q.names, room, wOf);
                    if (!nm.empty() && nm != q.names && nm.back() != '+') {   // fitName cut inside a word: the first whole name, else none
                        std::string first = q.names; const size_t cut = first.find_first_of("/\xB7"); if (cut != std::string::npos) first = first.substr(0, cut);
                        while (!first.empty() && first.back() == ' ') first.pop_back();
                        nm = wOf(first) <= room ? first : std::string(); }
                    lt = nm.empty() ? base : base + "  " + nm; }
                const int lw = textW(lt.c_str(), sf, king);
                const COLOR tc = q.extra ? (COLOR)0x00CBD5E1 : (COLOR)0x00E5E7EB;
                // (2.45.0, Rassul 12:10 CT "too much black space between the bar and the label") the label starts 4 px after the bar,
                // the rank box right after the label (never past the column's right end)
                const int x0 = (rkR || rkF) ? BAR_R + 4 : std::max(BAR_R + 4, TXR - lw);   // (2.52.0) front rank: the label still starts 4 px after the bar
                {   const int rx = rkR ? std::min(RKX, x0 + lw + 4) : RKX;
                    RCT rb; rb.set((short)rx, (short)(t + 1), (short)(rx + RKW), (short)(b - 1)); if (!muteDraw) rb.draw(1, base, king ? (COLOR)0x00F8FAFC : (COLOR)0x001E293B, DRAW_OPAQUE, PAT_SOLID);   // (2.52.1) RKW wide
                    textC((short)(rx + RKW / 2), (short)yc, rk.c_str(), king ? C_DARK : (COLOR)0x00F8FAFC, sf, true);
                    cs.lqGapMax = std::max(cs.lqGapMax, x0 - BAR_R); }
                if (sc.empty()) textLJ((short)x0, (short)yc, lt.c_str(), tc, sf, king);
                else {   // (2.43.0) "lots  SCORE  pct%  names": the score in its own colour (3-4 green, 0-1 / broke red, 2 / testing grey)
                    const std::string s1 = std::to_string(q.lots), s3 = lt.substr(std::min(lt.size(), s1.size() + 2 + sc.size()));
                    int n = -1; if (gq->code == 31 && !((int)std::lround(gq->val) & 16)) { n = 0; for (int bit = 1; bit <= 8; bit <<= 1) n += ((int)std::lround(gq->val) & bit) ? 1 : 0; }
                    const COLOR scc = (gq->code == 31 && ((int)std::lround(gq->val) & 16)) ? C_SELL : n >= 3 ? C_BUY : (n == 0 || n == 1) ? C_SELL : (COLOR)0x0094A3B8;
                    int x = x0; textLJ((short)x, (short)yc, s1.c_str(), tc, sf, king); x += textW((s1 + "  ").c_str(), sf, king);
                    textLJ((short)x, (short)yc, sc.c_str(), scc, sf, true); x += textW(sc.c_str(), sf, true);
                    if (!s3.empty()) textLJ((short)x, (short)yc, s3.c_str(), tc, sf, king);
                    // the four checks ON the bar (left end): passed = white tag / dark letter, failed or testing = dark tag / grey letter
                    const char* L4[4] = { "R", "S", "\xACP", "F" }; const int bits[4] = { 1, 2, 4, 8 };
                    int lx = BX; const int lt0 = t + 2, lb0 = b - 2; bool fit = true; int need = 0;
                    for (int k4 = 0; k4 < 4; ++k4) need += textW(L4[k4], sf, true) + 6;
                    if (BX + need > BAR_R - 2) fit = false;   // (2.45.0) the tags stay ON the bar area (left of its right end)
                    if (fit) { for (int k4 = 0; k4 < 4; ++k4) {
                        const bool pass = gq->code == 31 && ((int)std::lround(gq->val) & bits[k4]);
                        const int w4 = textW(L4[k4], sf, true) + 4;
                        // (2.48.0, Rassul 12:34 CT "remove the background behind the letters") no tag box: the letter on the bar, passed = white, failed / testing = grey
                        (void)lt0; (void)lb0;
                        // (2.49.0, Rassul 12:37 CT "only display a passed label") a failed / untested check draws nothing; each letter keeps its own slot
                        if (pass) textLJ((short)(lx + 2), (short)yc, L4[k4], (COLOR)0x00FFFFFF, sf, true);
                        lx += w4 + 2; }
                      if (gq->code == 30) ++cs.gradeTesting; else ++cs.gradeTags; }
                }
                ++cs.lvcLiq; continue; }
            const std::string rk = std::to_string(q.rank);
            RCT rb; rb.set((short)RKX, (short)(t + 1), (short)(RKX + RKW), (short)(b - 1)); if (!muteDraw) rb.draw(1, base, q.rank == 1 ? (COLOR)0x00F8FAFC : (COLOR)0x001E293B, DRAW_OPAQUE, PAT_SOLID);   // (2.52.1) RKW wide
            textC((short)(RKX + RKW / 2), (short)yc, rk.c_str(), q.rank == 1 ? C_DARK : (COLOR)0x00F8FAFC, sf, true);
            const int fl = std::max(6, (int)std::lround((double)BW * (double)q.lots / (double)mx));
            std::string lt = (q.dim ? "~" : "") + std::to_string(q.lots);   // (2.31.1) "~" = this order is moving / quoting
            if (q.since > 0) { const long long nowS = ctNowSec(), age = nowS > q.since ? (nowS - q.since) / 60 : -1;
              if (age >= 1 && age < 7 * 24 * 60) {   // (2.38.0, Rassul 11:18 CT) "223 \xB7 48m" = resting as a zone 48 min
                char ab[24]; if (age >= 60) std::snprintf(ab, sizeof(ab), " \xB7 %lldh%02lld", age / 60, age % 60); else std::snprintf(ab, sizeof(ab), " \xB7 %lldm", age); lt += ab; } }
            if (q.dim && q.rank == 1) ++cs.qMovedMarks;
            const COLOR ltc = q.dim ? (COLOR)0x0094A3B8 : (COLOR)0x00E5E7EB;
            if (outerCol) {
                box((short)(BAR_R - fl), (short)(t + 3), (short)BAR_R, (short)(b - 3), fade(base, 0.35f));
                const int lw = textW(lt.c_str(), sf, false); textLJ((short)(col.r - 4 - lw), (short)yc, lt.c_str(), ltc, sf, false);   // (2.37.0) amount left of the tag lane   // (2.31.1) the 2.31.0 up/down moved mark is replaced by "~"
            } else {
                box((short)BX, (short)(t + 3), (short)(BX + fl), (short)(b - 3), fade(base, 0.35f));
                textLJ((short)(BX + fl + 3), (short)yc, lt.c_str(), ltc, sf, false);
            }
            ++cs.lvcLiq;
        }
        sb::postFacts('Q', cs.sym, cs.spb, cs.chart, dpNowMs(), qf);
    }
    postLevels(rows, shown, in, lastPx);   // (2.30.0) the levels as SignalBoard 'V' facts (with odds), for READ / the combiner
    if (cs.qFromBoard) { pend.clear(); return; }
    MuteGuard mg2(muteDraw, !DP_LIQ_COL);   // (2.71.0) the fallback Liquidity rows: not drawn
    // (2.29.0 fallback: no 'B' producer) the LIQUIDITY column: rank + the orders at the level, on the level's line
    std::vector<size_t> lq; for (size_t r : shown) if (rows[r].lots > 0) lq.push_back(r);
    std::vector<cb::Item> items;
    for (size_t r : lq) { cb::Item it; it.want = yOf[r]; it.h = bh + 1; items.push_back(it); }
    int focusY = (pane.top + pane.bottom) / 2; if (lastPx > 0) { PNT p; p.set((int)nb - 1, (float)lastPx); focusY = p.v; }
    cs.badgesDropped += cb::stack(items, pane.top + 2 * bh + 10, pane.bottom - 4, focusY);
    const int RKX = col.l + 6, LQX = RKX + bh + 4, LQW = col.r - LQX - 6;
    for (size_t k = 0; k < lq.size(); ++k) {
        if (!items[k].shown) continue;
        const lvc::Row& R = rows[lq[k]]; ++cs.lvcLiq;
        const int yc = items[k].y, t = yc - bh / 2, b = t + bh;
        if (std::abs(yc - yOf[lq[k]]) > 1) line((short)col.l, (short)yOf[lq[k]], (short)(RKX - 1), (short)yc, 0x00475569, 1);
        const COLOR base = R.bid ? C_BUY : C_SELL, txt = R.bid ? (COLOR)0x004ADE80 : (COLOR)0x00F87171;
        if (R.rank > 0) {
            const std::string rk = std::to_string(R.rank);
            RCT rb; rb.set((short)RKX, (short)(t + 1), (short)(RKX + bh - 2), (short)(b - 1)); if (!muteDraw) rb.draw(1, base, R.rank == 1 ? (COLOR)0x00F8FAFC : (COLOR)0x001E293B, DRAW_OPAQUE, PAT_SOLID);
            textC((short)(RKX + (bh - 2) / 2), (short)yc, rk.c_str(), R.rank == 1 ? C_DARK : (COLOR)0x00F8FAFC, sf, true);   // (2.52.1) centred by IRT (fallback column, box unchanged)
        }
        const int fl = std::max(18, (int)std::lround((double)LQW * std::min(1.0, maxLots > 0 ? (double)R.lots / (double)maxLots : 1.0)));
        box((short)LQX, (short)(t + 2), (short)(LQX + fl), (short)(b - 2), fade(base, 0.55f));
        std::string lt = R.liq; while (lt.size() > 3 && textW(lt.c_str(), kf, true) > LQW - 6) lt = lt.substr(0, lt.size() - 1);
        textLJ((short)(LQX + 4), (short)yc, lt.c_str(), txt, kf, true);
    }
    pend.clear();
}

// (2.30.0) the levels as SignalBoard 1.4.0 facts kind 'V' (decided: a level is known before the candles that use it): every key / volume
// level of this chart (code 1) and every MenthorQ gamma level (code 1000 + source) whether or not it is drawn (gamma lines are off for now),
// side +1 = below price (support) / -1 = above; read by the Delta Profile's READ log and its combiner (key / gamma level at a candle)
void DealerProfile::postLevels(const std::vector<lvc::Row>& rows, const std::vector<size_t>& shown, const std::vector<lvc::In>& in, double lastPx)
{
    (void)rows; (void)shown; (void)in;
    std::vector<sb::Fact> v;
    for (size_t i = 0; i < pend.size() && v.size() < 190; ++i) {
        const PendLbl& P = pend[i]; if (!std::isfinite(P.px) || dpSessPoc(P.name0)) continue;
        sb::Fact f; f.bar = (long long)time(nullptr); f.lo = f.hi = P.px; f.side = P.px < lastPx ? 1 : -1; f.val = 0;
        f.code = P.src == 0 ? 1 : 1000 + P.src; f.state = 1; f.proven = 1; v.push_back(f);
    }
    sb::postFacts('V', cs.sym, cs.spb, cs.chart, dpNowMs(), v); cs.vPosted = (int)v.size();
}

// (2.32.0) Central wall-clock seconds now (the same scale lsLiquidityProfile stamps its facts with: fr::ctAbs)
// (2.68.0) the Now-line file for lsHodLod: header + one row per live stretch, written atomically ('.tmp' -> replace)
static bool dpLevelLiqPublish(const std::string& path, const std::string& body)
{
#ifdef _WIN32
    CreateDirectoryA((dpFlexDir() + "DealerProfile").c_str(), NULL);
#endif
    const std::string tmp = path + ".tmp";
    { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return false; f.write(body.data(), (std::streamsize)body.size()); f.flush(); if (!f) { f.close(); std::remove(tmp.c_str()); return false; } }
    if (!dpReplaceFile(tmp, path)) { std::remove(tmp.c_str()); return false; }
    return true;
}
// (2.73.0) LiqZoneLogic.h: the context (lsSweepCobZig LRA_PBA_), the closed candle, the per-market params (LRA-LiqZone-<MKT>.csv, the nightly),
// one step every 5 s over the own feed's book, the record for the nightly (append only)
// (2.81.0) the Vol column's nodes: the volume at price of this session's closed bars (sess) and of this session + the prior one (withPrior),
// one node per profile row (klv::profileRowTicks, the same rows as the DPoc), from the VAP cache the key levels already keep (nothing new is read
// from IRT). The session starts at 17:00 CT. Called only when a Vol read is due (a Rly's pullback start / confirm / a closed candle until found).
void DealerProfile::volNodes(const std::string& m, double tick, std::vector<gxc::Strike>& sess, std::vector<gxc::Strike>& withPrior)
{
    sess.clear(); withPrior.clear();
    std::map<std::string, KLC>::const_iterator it = klc.find(m); if (it == klc.end() || !it->second.vap || !(tick > 0)) return;
    const std::map<long long, std::vector<klv::Vap>>& bars = it->second.vap->bars; if (bars.empty()) return;
    const long long row = std::max(1, klv::profileRowTicks(m));
    std::map<long long, double> cur, all; long long sCur = LLONG_MIN, sPrev = LLONG_MIN;
    for (std::map<long long, std::vector<klv::Vap>>::const_reverse_iterator b = bars.rbegin(); b != bars.rend(); ++b) {
        struct tm t; memset(&t, 0, sizeof(t)); if (!getLocaltime((RTDATE)b->first, &t)) continue;
        // a bar's session: its date, + 1 day from 17:00 CT on (bar times are bar ENDs, so a 17:03 bar is the new session's first)
        const long long day = svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) + ((t.tm_hour * 60 + t.tm_min) > 17 * 60 ? 1 : 0);
        if (sCur == LLONG_MIN) sCur = day;
        if (day != sCur) { if (sPrev == LLONG_MIN) sPrev = day; if (day != sPrev) break; }   // only this session and the one before it
        for (const klv::Vap& r : b->second) { if (!dpFinite(r.price) || !dpFinite(r.vol) || r.vol <= 0) continue;
            const long long tk = (long long)std::llround(r.price / tick); const long long key = (tk >= 0 ? tk / row : -((-tk + row - 1) / row)) * row;
            all[key] += r.vol; if (day == sCur) cur[key] += r.vol; } }
    sess.reserve(cur.size()); withPrior.reserve(all.size());
    for (const auto& kv : cur) { gxc::Strike x; x.px = (double)kv.first * tick; x.gex = 1; x.abs = kv.second; sess.push_back(x); }
    for (const auto& kv : all) { gxc::Strike x; x.px = (double)kv.first * tick; x.gex = 1; x.abs = kv.second; withPrior.push_back(x); }
}
// (2.82.0, Rassul 2026-12-04 09:55-10:00 CT "profiling it looking for the biggest volume node from the start of the down rally to the 38 percent
// retracement", "you should only look at the rly bars upto 38 percent and that remains fixed once the rly is identified") the Rly's own candles:
// the extreme candle = the context id (its chart time), the start candle = gxc::originBar; their volume at price (the VAP cache, else read once
// here), 1 tick per row. Called only when the Vol entry read is due (once per Rly, again next candle only if the rows were not there yet).
std::vector<gxc::Strike> DealerProfile::volRly(const std::string& m, double tick, const gxc::Ctx& g, std::string& why)
{
    std::vector<gxc::Strike> none; if (!(tick > 0) || g.dir == 0 || g.id <= 0) { why = "no Rly"; return none; }
    RTARRAY bh(barHigh), bl(barLow); RTARRAYI bt(barDateTime); const int n = std::min<int>((int)bt.count, std::min<int>((int)bh.count, (int)bl.count));
    int iExt = -1; for (int i = n - 1; i >= 0 && n - 1 - i <= 400; --i) if ((long long)bt[i] == g.id) { iExt = i; break; }
    if (iExt < 0) { why = "extreme candle not on the chart"; return none; }
    const int lo = std::max(0, iExt - 300); std::vector<double> H, L; H.reserve((size_t)(iExt - lo + 1)); L.reserve((size_t)(iExt - lo + 1));
    for (int i = lo; i <= iExt; ++i) { H.push_back((double)bh[i]); L.push_back((double)bl[i]); }
    const int o = gxc::originBar(H, L, iExt - lo, g.dir, g.org, tick); if (o < 0) { why = "start candle not found"; return none; }
    const int iOrg = lo + o;
    std::map<std::string, KLC>::iterator kc = klc.find(m); const VapCache* vc = (kc != klc.end() && kc->second.vap) ? kc->second.vap.get() : nullptr;
    RTARRAYP vapArr(barVolumeProfile); std::vector<std::vector<std::pair<double, double> > > rows; rows.reserve((size_t)(iExt - iOrg + 1));
    int missing = 0;
    for (int i = iOrg; i <= iExt; ++i) {
        std::vector<klv::Vap> r; bool ok = false;
        if (vc) { auto f = vc->bars.find((long long)bt[i]); if (f != vc->bars.end()) { r = f->second; ok = true; } }
        if (!ok) ok = dpReadVap(&vapArr, i, r);
        if (!ok || r.empty()) { ++missing; continue; }
        std::vector<std::pair<double, double> > b; b.reserve(r.size()); for (const klv::Vap& x : r) b.push_back(std::make_pair(x.price, x.vol)); rows.push_back(std::move(b)); }
    if (missing > 0) { why = std::to_string(missing) + " of " + std::to_string(iExt - iOrg + 1) + " Rly candles have no volume at price yet"; return none; }   // all candles or none: a partial profile would pick the wrong node
    std::vector<gxc::Strike> v = gxc::rlyProfile(rows, tick);
    why = "Rly candles " + std::to_string(iExt - iOrg + 1) + ", rows " + std::to_string(v.size()); return v;
}
void DealerProfile::liqZoneStep(ColsState& cs, lpf::Feed& F, const std::string& mkt, double tick, long long nowF, long nb)
{
    if (!(tick > 0) || mkt.empty() || nb < 2) return;
    cs.lqzTick = tick;
    if (nb != cs.nbSeen) { cs.nbSeen = nb; cs.nbChgMs = nowF; }
    const std::string id = mkt + "|" + cs.sym + "|" + std::to_string(cs.spb) + "|" + cs.chart;
    if (cs.lqzId != id) { cs.gx = gxc::Engine(); cs.vx = gxc::Engine(); cs.gxStamp = -2; cs.lqz.reset(); cs.lqz.setParams(lqz::forMarket(mkt)); cs.lqzId = id; cs.lqzLastBar = 0; cs.lqzParamMs = -100000; }
    if (nowF - cs.lqzParamMs >= 60000 || nowF < cs.lqzParamMs) {   // the nightly's per-market values, once a minute (bounded read; garbled = defaults)
        cs.lqzParamMs = nowF; lqz::Params p = lqz::forMarket(mkt);
        std::ifstream in((dpFlexDir() + "LRA-LiqZone-" + mkt + ".csv").c_str(), std::ios::binary);
        if (in) { std::string t; t.resize(16384); in.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)in.gcount()); cs.lqzParams = lqz::parseParams(t, p); } else cs.lqzParams = 0;
        cs.lqz.setParams(p); }
    {   lqz::Ctx c; std::string val; cs.lqzCtxText = "none";
        if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_PBA_", cs.sym, cs.spb, cs.chart), val) && val.size() < 400) {
            const size_t bar = val.find('|'); long long st = -1;
            if (bar != std::string::npos && bb::num(val.substr(0, bar), st) && nowF >= st && (nowF - st <= bb::FRESH_MS || (st >= cs.nbChgMs - 5000 && nowF - st <= 24LL * 3600 * 1000))) {   // (2.87.0) + no new candle since it was written
                const std::vector<std::string> f = bb::split(val.substr(bar + 1), ',', 8); long long d = 0, tt = 0, a = 0;   // (2.77.0) 8 fields: + pullback extreme, confirmed
                if ((f.size() == 5 || f.size() == 6 || f.size() == 8) && bb::num(f[0], d) && (d == 1 || d == -1) && bb::num(f[3], tt) && bb::num(f[4], a)) {
                    char* e1 = nullptr; char* e2 = nullptr; const double org = std::strtod(f[1].c_str(), &e1), ext = std::strtod(f[2].c_str(), &e2);
                    if (e1 && *e1 == 0 && e2 && *e2 == 0 && dpFinite(org) && dpFinite(ext) && org > 0 && ext > 0) {
                        c.dir = (int)d; c.org = (long long)std::llround(org / tick); c.ext = (long long)std::llround(ext / tick); c.id = tt; c.active = a == 1; cs.lqzCtxMs = nowF;
                        if (f.size() == 8) { char* e4 = nullptr; const double pe = std::strtod(f[6].c_str(), &e4); long long pc = 0;   // (2.77.0) the pullback's extreme + confirmed (lsSweepCobZig 1.25.0)
                            if (e4 && e4 != f[6].c_str() && *e4 == 0 && dpFinite(pe) && pe > 0 && bb::num(f[7], pc)) { c.pext = (long long)std::llround(pe / tick); c.pconf = pc == 1; } }
                        if (f.size() >= 6) { const std::vector<std::string> bo = bb::split(f[5], ';', 3);   // (2.74.0) the broken pivots (ENT slot 2)
                            for (const std::string& x : bo) { char* e3 = nullptr; const double v = std::strtod(x.c_str(), &e3); if (e3 && e3 != x.c_str() && *e3 == 0 && dpFinite(v) && v > 0) c.bo.push_back((long long)std::llround(v / tick)); } }
                        cs.lqzCtxText = std::string(d > 0 ? "Rly/Cob up " : "Rly/Cob down ") + f[1] + " -> " + f[2] + (c.active ? " pullback" : ""); } } } }
        if (dpFinite(cs.vwapPx) && cs.vwapPx > 0) c.vwap = (long long)std::llround(cs.vwapPx / tick);   // (2.74.0) ENT slot 3 = the session VWAP the Limit Profile already draws
        {   const long long cts = ctNowSec(); if (cts > 0) { c.ctMin = (int)(((cts % 86400) + 86400) % 86400 / 60); c.news = nw::atCtSec(mkt, cts).news; } }   // (2.75.0) the clock for the 10:45 cutoff + the release window
        cs.lqz.setContext(c);
        {   // (2.79.0) the GEX column: the strikes when the dealer file changed (k + the contract offset), the same Rly context in points
            if (cs.gxStamp != loadedStamp) { cs.gxStamp = loadedStamp; std::vector<gxc::Strike> S;
                for (const dl::Node& n : D.nodes) if (n.hasUsd && dpFinite(n.usd) && dpFinite(n.k)) { gxc::Strike x; x.px = (double)n.k + (double)off; x.gex = (double)n.usd;
                    for (const dpaudit::NodeX& q : nx) if (std::fabs((double)q.k - (double)n.k) < 1e-6 && dpFinite(q.absG) && q.absG > 0) { x.abs = q.absG; break; }   // (2.80.0) MenthorQ's absolute GEX (NODEX)
                    S.push_back(x); }
                cs.gx.setStrikes(S); }
            gxc::Ctx g; g.dir = c.dir; g.org = (double)c.org * tick; g.ext = (double)c.ext * tick; g.pext = (double)c.pext * tick; g.pconf = c.pconf; g.active = c.active; g.id = c.id;
            cs.gx.setContext(g); cs.vx.setContext(g);   // (2.81.0) the Vol column: the same Rly context
            if (nowF - g_gexProfMs >= 60000 || nowF < g_gexProfMs) { g_gexProfMs = nowF; bool on = false;   // (2.80.0) the profile switch, once a minute
                std::ifstream in((dpFlexDir() + "LRA-GexCol.csv").c_str(), std::ios::binary); std::string ln;
                while (in && std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); if (ln == "PROFILE,1") on = true; }
                g_gexProfile = on; } } }
    {   RTARRAY bc(barClose); RTARRAYI bt(barDateTime); const long n = std::min<long>(nb, std::min<long>((long)bt.count, (long)bc.count)); const int k = (int)n - 2;
        if (k >= 0) { const long long t = (long long)bt[k]; const double c = (double)bc[k];
            if (t > cs.lqzLastBar && dpFinite(c) && c > 0) { cs.lqzLastBar = t; cs.lqz.onBarClose(nowF, (long long)std::llround(c / tick)); cs.gx.onBarClose(c); cs.vx.onBarClose(c); } } }
    if (OVOL_ON && cs.ovRecId != cs.vx.context().id && ovh.ok()) {   // (2.84.0) one record per Rly once its pullback runs, for the nightly scoring of the "?" strike
        const gxc::Ctx g = cs.vx.context();   // lsFlexLevels\LimitProfile-OVOL-<MKT>.csv: date, extreme CT sec-of-day, dir, origin, extreme, added top px / contracts / ratio,
        if (g.dir != 0 && g.active && g.id > 0) {   //   today top px / contracts, the biggest GEX strike between origin and extreme (0 = none), CT now (sec-of-day)
            struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)g.id, &t);
            if (t.tm_year > 100) { const long long sod = (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec - (long long)(cfg.clock * 60.0);
                const long long tx = ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, sod);
                const ovl::Col A = ovl::added(ovh, tx, (double)off), T = ovl::today(ovh, (double)off);
                const ovl::Bar* at = nullptr; const ovl::Bar* tt = nullptr; for (const ovl::Bar& b : A.bars) if (b.top) at = &b; for (const ovl::Bar& b : T.bars) if (b.top) tt = &b;
                if (A.ok && A.why.empty() && at && tt) { cs.ovRecId = g.id; double gTop = 0, gBig = 0; const double lo = std::min(g.org, g.ext), hi = std::max(g.org, g.ext);
                    for (const gxc::Strike& k : cs.gx.strikes()) if (k.px >= lo && k.px <= hi && k.size() > gBig) { gBig = k.size(); gTop = k.px; }
                    char b[320]; std::snprintf(b, sizeof b, "%04d-%02d-%02d,%lld,%d,%.6g,%.6g,%.6g,%.0f,%.2f,%.6g,%.0f,%.6g,%lld\n", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, sod, g.dir, g.org, g.ext,
                        at->px, at->val, at->ratio, tt->px, tt->val, gTop, (((ctNowSec() % 86400) + 86400) % 86400));
                    std::ofstream o((dpFlexDir() + "LimitProfile-OVOL-" + mkt + (kog.src.empty() ? std::string() : "-" + kog.src) + ".csv").c_str()   /* (2026-12-22, review) SPX / NDX strikes in their own file: the nightly scoring never mixes two chains */, std::ios::app | std::ios::binary);
                    if (o) { o << b; o.flush(); } if (o) ++cs.ovRecLines; else ++cs.ovRecFails; } } } }
    if (!OVOL_ON && cs.gx.due()) cs.gx.update();   // (2.84.0) no GE / GT reads with the options-volume columns   // (2.79.0) a GE / GT read only when one is due (pullback start / confirm / a closed candle until found)
    if (VOL_ON && VOL_COL && cs.vx.due()) {   // (2.85.0) no Vol reads without the column   // (2.81.0) the Vol column: the nodes are built only when a read is due (never per draw)
        // (2.82.0) the entry from the Rly's own candles only (no fallback); the exits from this session's volume at price (+ the prior session when thin)
        std::string why; const std::vector<gxc::Strike> R = volRly(mkt, tick, cs.vx.context(), why);
        std::vector<gxc::Strike> S, A; volNodes(mkt, tick, S, A);
        cs.vx.setStrikes(R); cs.vx.setFallback(std::vector<gxc::Strike>()); cs.vx.setExitStrikes(S, A); cs.vx.update();
        cs.vxReads++; cs.vxNodes = (int)R.size(); cs.vxNodesAll = (int)S.size();
        { std::string mk; for (const gxc::Mark& q : cs.vx.marks()) mk += std::string(mk.empty() ? "" : " ") + (q.kind == gxc::GE ? "E " : "T ") + gxc::priceText(q.px, tick) + " " + q.ratioText();
          cs.vxWhy = why + ",marks " + (mk.empty() ? std::string("none") : mk); }
        cs.vx.clearNodes(); }   // the marks are frozen in the engine; the node lists are not kept (no per-draw copy)
    {   // (2.85.0) THE LIMIT COLUMNS' COUNT: once every 5 s, one pass over the live book (orders resting 30 s+ only), per-tick sums kept, nothing else
        const tbk::Engine& E0 = F.tb;
        long long curBarT = -1; { RTARRAYI bt2(barDateTime); if (nb > 0 && (long)bt2.count >= nb) curBarT = (long long)bt2[nb - 1]; }   // (2.86.0) the forming candle
        const bool newBar = curBarT > 0 && curBarT != cs.chgBarT;
        if (newBar || cs.lm.lastMs < 0 || nowF - cs.lm.lastMs >= lmc::COUNT_MS || nowF < cs.lm.lastMs) {
            const long long last = E0.last() > 0 ? E0.last() : (E0.inside(0) > 0 ? E0.inside(0) : E0.inside(1));
            const gxc::Ctx g = cs.vx.context(); long long since = 0; bool addOk = false;
            if (g.dir != 0 && g.id > 0) { struct tm t; memset(&t, 0, sizeof(t)); getLocaltime((RTDATE)g.id, &t); const long long cts = ctNowSec();
                if (t.tm_year > 100 && cts > 0) { const long long tx = ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec) - (long long)(cfg.clock * 60.0);
                    since = nowF - (cts - tx) * 1000;   // the Rly high in the book's clock
                    addOk = cts >= tx && F.openMs >= 0 && since >= F.openMs + lmc::RESTED_MS; } }   // a book opened after the high cannot tell old orders from new
            if (last > 0) { const auto t0 = std::chrono::steady_clock::now(); lmc::begin(cs.lm, last, nowF, addOk);
                E0.eachOrder(nowF, [&](const tbk::Engine::OrdView& o) { lmc::add(cs.lm, o.side, o.px, o.sz, o.tRest, nowF, since); });
                cs.lmPassUs = (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count(); cs.lmPassMaxUs = std::max(cs.lmPassMaxUs, cs.lmPassUs); ++cs.lmPasses;
                if (newBar) {   // (2.86.0) LMT CHANGE: the book + fills when a candle starts; the closed candle's change = this snapshot minus the one at its start
                    lmc::Snap now; lmc::snap(now, cs.lm, curBarT, [&E0](int sd, long long px) { return E0.fillAt(sd, px); });
                    if (cs.chgOpen.ok && cs.chgOpen.barT == cs.chgBarT) { cs.chgLast = lmc::diff(cs.chgOpen, now); cs.chgLast.barT = cs.chgBarT;
                        if (cs.chgLast.ok) { ++cs.chgBars; cs.chgHist.push_back(cs.chgLast); if (cs.chgHist.size() > 40) cs.chgHist.erase(cs.chgHist.begin()); } }
                    cs.chgOpen = now; cs.chgBarT = curBarT; } } } }
    if (!LQZ_COL) return;   // (2.85.0) no ENT / EXIT reads without the Liq column
    if (!cs.lqz.due(nowF)) return;
    const tbk::Engine& E = F.tb; lqz::Book B; B.bid = E.inside(0); B.ask = E.inside(1); B.atr = E.atr(); B.last = E.last();
    if (cs.lqz.needsBook()) {   // (2.77.0) the book is copied only when a one-price read is due (pullback start / confirm / a closed 3-min candle)
        B.orders.reserve(E.orders());
        E.eachOrder(nowF, [&B](const tbk::Engine::OrdView& o) { B.orders.push_back(lqz::Ord{ o.side, o.px, o.sz, o.tRest, o.recentMoves }); }); }
    cs.lqz.step(nowF, B, [&E](int sd, long long px) { return E.fillAt(sd, px); }, [&E](int sd, long long px) { return E.cxlAt(sd, px); });
    const std::vector<lqz::Event> ev = cs.lqz.takeEvents(); if (ev.empty()) return;
    const long long ctS = ctNowSec(); if (ctS <= 0) return;
    const std::string path = dpFlexDir() + "DealerProfile\\" + mkt + "-" + std::to_string(cs.spb) + "-liqzone-" + lrk::sessionKey(ctS) + ".csv";
    bool fresh = true; { std::ifstream t(path.c_str(), std::ios::binary); fresh = !t.good() || t.peek() == std::ifstream::traits_type::eof(); }
#ifdef _WIN32
    CreateDirectoryA((dpFlexDir() + "DealerProfile").c_str(), NULL);
#endif
    std::string o; if (fresh) o = std::string("# lsLimitProfile ") + DP_VERSION + " LiqZone " + lqz::VERSION + ": Z|ct_s|what A appear H held I ice C confirmed X gone S shadow (the biggest EXIT band, not drawn)|EXIT/ENT|side 1 bid -1 offer|lo|hi|ratio|age_s|held|ice|absorb_s|lots|ctx_dir|ctx_org|ctx_ext|slot|confirmed|test|rule|pick\n";
    for (const lqz::Event& e : ev) o += lqz::recLine(ctS, e, cs.lqz.context(), tick, nullptr, e.z.kind == lqz::ENT ? cs.lqz.P.entRule : cs.lqz.P.exitRule, e.z.kind == lqz::ENT ? -1 : cs.lqz.P.exitPick) + "\n";   // (2.75.0) + confirmed|test|rule; (2.76.0) + pick
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::app); if (f) { f.write(o.data(), (std::streamsize)o.size()); f.flush(); }
    if (f) cs.lqzRec += (int)ev.size(); else ++cs.lqzRecFails;
}
// (2.68.0) LevelLiq.h: once per own-feed evaluation (~1 s): the closed candle (once), the live stretches, the record, the Now file
void DealerProfile::levelLiqStep(ColsState& cs, const std::string& mkt, double tick, long long nowS, long nb, double a1)
{
    lpf::Feed* LF = (cs.lfUsed && cs.lf) ? cs.lf.get() : nullptr;
    if (!LF || !(tick > 0) || nowS <= 0 || mkt.empty() || nb < 2 || LF->evalMs == cs.llEvalMs) return;
    cs.llEvalMs = LF->evalMs;
    const std::string sess = lrk::sessionKey(nowS), base = dpFlexDir() + "DealerProfile\\", tag = mkt + "-" + std::to_string(cs.spb);
    const std::string recPath = base + tag + "-levelliq-" + sess + ".csv", id = sess + "|" + cs.sym + "|" + tag;
    if (cs.llSess != id) {   // a new session / symbol / period: start clean, then redraw what this session already decided (never repaint)
        cs.ll.reset(); cs.llSess = id; cs.llLastBar = 0;
        std::ifstream in(recPath.c_str(), std::ios::binary);
        if (in) { std::string t; t.resize(262144); in.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)in.gcount()); cs.ll.restore(t); }
    }
    const tbk::Engine& E = LF->tb;
    auto probe = [&E](int sd, long long px) { llq::Probe p; p.resting = E.restingAt(sd, px); p.cxl = E.cxlAt(sd, px); p.fill = E.fillAt(sd, px); return p; };
    {   RTARRAY bo(barOpen), bh(barHigh), bl(barLow), bc(barClose); RTARRAYI bt(barDateTime);
        const long n = std::min<long>(nb, std::min<long>((long)bt.count, std::min<long>((long)bc.count, std::min<long>((long)bh.count, std::min<long>((long)bl.count, (long)bo.count)))));
        const int k = (int)n - 2;   // the last CLOSED candle (a later one exists)
        if (k >= 0) { struct tm t; memset(&t, 0, sizeof(t)); long long e = 0;
            if (getLocaltime((RTDATE)bt[k], &t)) e = fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
            const double o = (double)bo[k], h = (double)bh[k], l = (double)bl[k], c = (double)bc[k];
            if (e > cs.llLastBar && dpFinite(o) && dpFinite(h) && dpFinite(l) && dpFinite(c) && h >= l && l > 0) {
                llq::Bar b; b.endS = e; b.o = (long long)std::llround(o / tick); b.h = (long long)std::llround(h / tick); b.l = (long long)std::llround(l / tick); b.c = (long long)std::llround(c / tick);
                cs.ll.close(b, probe); cs.llLastBar = e; } } }
    std::vector<llq::SegIn> act;
    for (const ColsState::GSeg& g : cs.gSegs) { if (g.node == 0 || nowS - g.t1 > 180 || nowS < g.t0) continue;
        llq::SegIn x; x.lvl = g.key; x.bid = g.bid; x.node = g.node; x.name = g.name; x.conf = g.conf; x.t0 = g.t0; act.push_back(x); }
    const double atrT = (std::isfinite(a1) && a1 > 0) ? a1 / tick : 0.0;
    cs.ll.step(nowS, E.last(), atrT, act, probe);
    {   const std::vector<llq::Rec> r = cs.ll.take();   // the record for the nightly (append only; a failed append is counted, the lines dropped)
        if (!r.empty()) { std::vector<std::string> ln; for (const llq::Rec& x : r) ln.push_back(x.line);
            bool fresh = true; { std::ifstream t(recPath.c_str(), std::ios::binary); fresh = !t.good() || t.peek() == std::ifstream::traits_type::eof(); }
#ifdef _WIN32
            CreateDirectoryA((dpFlexDir() + "DealerProfile").c_str(), NULL);
#endif
            std::ofstream f(recPath.c_str(), std::ios::binary | std::ios::app); std::string o;
            if (fresh) o = std::string("# lsLimitProfile ") + DP_VERSION + " LevelLiq " + llq::VERSION + ": S start|ct_s|name|level_tick|side|node_tick|conf  T state|ct_s|name|level|side|state|S0|lots  C contact|end_ct_s|name|level|side|letters|state|S0|Sc|Se|cancelled|filled|atk_m1|atk_m2|atk_m3|conf  O outcome|ct_s|name|level|side|letters|held/broke  E end|ct_s|name|level|side|B break/P pulled\n";
            for (const std::string& l : ln) o += l + "\n";
            if (f) { f.write(o.data(), (std::streamsize)o.size()); f.flush(); }
            if (f) cs.llRecLines += (int)ln.size(); else ++cs.llRecFails; } }
    {   // the Now file: on change, else a 60-s heartbeat (so a reader can tell a live file from a stale one); never on every repaint
        const std::string body = cs.ll.nowBody(nowS);
        if (body != cs.llPubBody || nowS - cs.llPubS >= 60 || nowS < cs.llPubS) {
            char tk[32]; std::snprintf(tk, sizeof(tk), "%.8g", tick);
            const std::string all = std::string("LEVELLIQ,1,") + DP_VERSION + "\nMARKET|" + mkt + "\nSPB|" + std::to_string(cs.spb) + "\nTICK|" + tk + "\nSTAMP|" + std::to_string(nowS) + "\n" + body;
            if (dpLevelLiqPublish(base + "levelliq-" + tag + ".txt", all)) { cs.llPubBody = body; ++cs.llPubWrites; } else ++cs.llPubFails;
            cs.llPubS = nowS; } }
}
long long DealerProfile::ctNowSec()
{
    RTDATE now = currentDate(); struct tm t; memset(&t, 0, sizeof(t)); if (!getLocaltime(now, &t)) return 0;
    return fr::ctAbs(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
}
// (2.32.0) THE TOUCH TAGS (lsLiquidityProfile 0.66.0, SignalBoard kind S - ChainSpec 1.4.0: LP layer 10 -> this display). A touch is LATCHED
// only when its level is one of the shown rows (king / top 3) at the touch (code 0 = touched, live); its 15-s tag (codes 1-7, final once
// set) and its outcome (11 HELD / 12 BROKE / 13 EXPIRED, final) are then copied from the facts. What is latched is kept in
// lsFlexLevels\DealerProfile.touch-<MKT>-<spb>.csv (atomic; read back after a restart; 36 h kept) - what was drawn is drawn again, never changed.
void DealerProfile::ttUpdate(const std::vector<std::pair<double, int> >& shown, double tick)
{
    if (!(tick > 0) || mkt.empty() || cs.spb <= 0) return;
    const char* up = getenv("USERPROFILE");
    const std::string file = up ? std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\DealerProfile.touch-" + mkt + "-" + std::to_string(cs.spb) + ".csv" : std::string();
    const long long nowCt = ctNowSec();
    if (file != cs.ttFile) {   // another market / chart: read back what was latched (bounded, strict)
        cs.ttFile = file; cs.ttags.clear(); cs.ttDirty = false;
        std::ifstream in(file.c_str(), std::ios::binary); std::string ln; int n = 0;
        while (in && std::getline(in, ln) && ++n < 5000) {
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            std::vector<std::string> f; { std::string c; for (char ch : ln) { if (ch == ',') { f.push_back(c); c.clear(); } else c += ch; } f.push_back(c); }
            if (f.size() != 7) continue;
            char* e = nullptr; ColsState::TTag T; bool ok = true;
            T.bar = std::strtoll(f[0].c_str(), &e, 10); ok = ok && e && !*e; T.px = std::strtod(f[1].c_str(), &e); ok = ok && e && !*e && std::isfinite(T.px);
            T.side = (int)std::strtol(f[2].c_str(), &e, 10); ok = ok && e && !*e; T.tag = (int)std::strtol(f[3].c_str(), &e, 10); ok = ok && e && !*e;
            T.vote = (int)std::strtol(f[4].c_str(), &e, 10); ok = ok && e && !*e; T.outcome = (int)std::strtol(f[5].c_str(), &e, 10); ok = ok && e && !*e;
            T.outSec = std::strtoll(f[6].c_str(), &e, 10); ok = ok && e && !*e;
            if (!ok || (T.side != 1 && T.side != -1) || T.tag < 0 || T.tag > 7 || T.outcome < 0 || T.outcome > 3 || T.bar <= 0) continue;
            if (nowCt > 0 && nowCt - T.bar > 36 * 3600) continue;
            cs.ttags[std::to_string(T.bar) + "|" + std::to_string(std::llround(T.px / tick)) + "|" + std::to_string(T.side)] = T;
        }
    }
    std::vector<sb::Fact> S;
    if (!sb::readFacts('S', cs.sym, cs.spb, cs.chart, dpNowMs(), S, false)) cs.ttWhy = "no S producer (lsLiquidityProfile 0.66.0+ not on this chart)"; else cs.ttWhy = "ok";
    cs.grades.clear();
    for (const sb::Fact& f : S) {
        if ((f.side != 1 && f.side != -1) || f.bar <= 0) continue;
        if (f.code >= 30 && f.code <= 32) { ColsState::GradeF g; g.bar = f.bar; g.lo = f.lo; g.hi = f.hi; g.val = f.val; g.side = f.side; g.code = f.code; g.proven = f.proven; cs.grades.push_back(g); continue; }   // (2.43.0)
        const std::string k = std::to_string(f.bar) + "|" + std::to_string(std::llround(f.lo / tick)) + "|" + std::to_string(f.side);
        std::map<std::string, ColsState::TTag>::iterator it = cs.ttags.find(k);
        if (f.code == ltc::T_PENDING) {
            if (it != cs.ttags.end()) continue;
            bool isShown = false; for (const auto& q : shown) if (std::fabs(q.first - f.lo) < tick * 0.5 && q.second == f.side) isShown = true;
            if (!isShown || cs.ttags.size() >= 3000) continue;
            ColsState::TTag T; T.bar = f.bar; T.px = f.lo; T.side = f.side; cs.ttags[k] = T; cs.ttDirty = true; ++cs.ttLatched;
        } else if (f.code >= 1 && f.code <= 7) {
            if (it != cs.ttags.end() && it->second.tag == ltc::T_PENDING) { it->second.tag = f.code; it->second.vote = (int)std::lround(f.val); cs.ttDirty = true; }
        } else if (f.code == 20) {   // (2.38.0) R?: the zone was rebuilt >= what was hit (lsLiquidityProfile 0.69.0); display only
            if (it != cs.ttags.end() && it->second.tag != ltc::T_PENDING) it->second.rebuilt = true;
        } else if (f.code >= 11 && f.code <= 13) {
            if (it != cs.ttags.end() && it->second.outcome == ltc::O_OPEN && it->second.tag != ltc::T_PENDING) { it->second.outcome = f.code - 10; it->second.outSec = f.bar + (long long)std::llround(f.val); cs.ttDirty = true; }
        }
    }
    const long long ms = dpNowMs();
    if (cs.ttDirty && !file.empty()) {   // written only when something was latched / decided (a few times per touch, never per repaint)
        std::string body; for (std::map<std::string, ColsState::TTag>::const_iterator it = cs.ttags.begin(); it != cs.ttags.end(); ++it) { const ColsState::TTag& T = it->second;
            if (nowCt > 0 && nowCt - T.bar > 36 * 3600) continue;
            char b[160]; std::snprintf(b, sizeof(b), "%lld,%.10g,%d,%d,%d,%d,%lld\n", T.bar, T.px, T.side, T.tag, T.vote, T.outcome, T.outSec); body += b; }
        const std::string tmp = file + ".tmp"; bool wrote = false;
        { std::ofstream out(tmp.c_str(), std::ios::binary | std::ios::trunc); if (out.is_open()) { out << body; out.flush(); wrote = out.good(); } }
        if (wrote && dpReplaceFile(tmp, file)) cs.ttDirty = false; else std::remove(tmp.c_str());
        cs.ttSaveMs = ms;
    }
}

short DealerProfile::rightEdge(const RCT& pane)
{
    RCT scale; scale.getScaleRect();
    short r = pane.right;
    if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) r = (short)(scale.left - 2);
    return r;
}

// (2.11.0, Rassul approved 2026-10-14 11:00 CT) the LEVELS column: one compact badge per level ("ONH", "CR0", "HVL", "LonLO") in
// the column between the gap after the last bar and the Delta Profile, in the level's colour (white border = a pick, dimmed =
// STALE). Close levels stack in price order, never overlapping (cb::stack), each with a tick from its line to the badge; a badge
// that cannot fit is dropped (counted on the status). The level LINE still runs across the chart and through the columns. Every
// detail that used to sit in the wide label (price, odds "33%  /  50%", liquidity, STALE / age) is in the badge's hover.
// (2.14.0) the Levels column is at least 124 px so "LonHI+ 7755.75 476" fits (the setting can make it wider, never narrower than that)
// (2.40.0) DP_LINES: + the Key Levels column (it sits inside the published Levels width, left of the Liquidity column)
static int lvlW(const Settings& c) { if (DP_LINES) return std::min(cb::range(cb::LEVELS).hi, (DP_KEYS_RIGHT ? (DP_LIQ_COL ? DP_KEYS_RW + DP_LQ_RW : DP_KEYS_RW + g_lqIn + (LQZ_ON && LQZ_COL ? LQZ_W : 0) + (GEX_ON ? gexColW() : 0) + (VOL_ON && VOL_COL ? VOL_W : 0)) : DP_LQ_W)); if (DP_LVC) return std::min(cb::range(cb::LEVELS).hi, DP_LVC_W); return std::min(cb::range(cb::LEVELS).hi, std::max(c.levelsW, 150) + (c.levelPct ? DP_PCT_W : 0)); }   // (2.19.0) + the % block   // (2.14.1) 150: an NQ 5-digit price + the HL block
void DealerProfile::flushLabels(const Settings& S)
{
    flushLines(S);   // (2.29.0) the level lines + the Key Levels / Liquidity columns; (2.40.0 cleanup) the pre-2.29 badge / column paths were removed
}

long long DealerProfile::nowMsC()
{
    return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// (2.11.0) this draw's columns: the other plugins' widths from the board (Delta / Liquidity, with their heartbeat), this plugin's
// own Levels + Dealer widths (its settings), the layout (ColumnBoard.h), and what the margin must be; the unit check
void DealerProfile::columns(const RCT& pane, short axisR, bool hasDealer)
{
    const long long now = nowMsC();
    if (cs.firstMs < 0) cs.firstMs = now;
    const char* sy = getSymbol(); cs.sym = sy ? sy : ""; cs.spb = getSecondsPerBar();
    const char* cl = getChartLabel(); cs.chart = cl ? cl : "";
    {   g_optW = 0; std::string ov;   // (2.92.0) lsOptionsProfile on this chart: "<ms>|<width>", fresh 10 s
        if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_OPW_", cs.sym, cs.spb, cs.chart), ov)) { const size_t b = ov.find('|'); long long ms = -1, w = 0;
            if (b != std::string::npos && bb::num(ov.substr(0, b), ms) && bb::num(ov.substr(b + 1), w) && now >= ms && now - ms <= 86400000LL && w >= 120 && w <= 320) g_optW = (int)w; } }   /* (review) any age: lsOptionsProfile clears its entry when removed; a quiet chart never loses the slot */
    {   g_lcW = 0; std::string lc;   // (2.94.0) lsLiquidityColumn on this chart: "<ms>|<width>", re-posted every second; any age (it clears its entry when removed)
        if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_LCW_", cs.sym, cs.spb, cs.chart), lc)) { const size_t b = lc.find('|'); long long ms = -1, w = 0;
            if (b != std::string::npos && bb::num(lc.substr(0, b), ms) && bb::num(lc.substr(b + 1), w) && now >= ms && now - ms <= 86400000LL && w >= 90 && w <= 240) g_lcW = (int)w; } }
    {   std::string q; if (cs.sym.empty() || !bb::bbGet(bb::key("LRA_LQR_", cs.sym, cs.spb, cs.chart), q)) q.clear();   // (3.0.0) the big orders resting, from lsLiquidityColumn
        cs.rest = lvp::decRest(q, now, 86400000LL);
        cs.bookOn = false; if (mkt.empty()) cs.bookWhy = "no market"; else { cs.book.poll(dpFlexDir() + "LRA-BookRows-" + mkt + ".csv", mkt, now); cs.bookWhy = brw::whyNot(cs.book.f, cs.sym, ctNowSec()); cs.bookOn = cs.bookWhy.empty(); }   // (3.2.0)
        cs.sess.clear(); if (mkt.empty()) cs.sessWhy = "no market"; else { cs.sessF.ses = true; cs.sessF.poll(dpFlexDir() + "LRA-SessLines-" + mkt + ".csv", mkt, now); cs.sessWhy = spc::whyNot(cs.sessF.f, cs.sym, ctNowSec()); if (cs.sessWhy.empty()) cs.sess = spc::now(spc::all(cs.sessF.f)); }   // (3.5.0) the prior session's POC / LPoc
        if (cs.bookOn) { double a3 = cs.rest.atr > 0 ? cs.rest.atr : atr14() * (cs.spb > 0 && cs.spb != 180 ? std::sqrt(180.0 / (double)cs.spb) : 1.0); if (!(a3 > 0) || !std::isfinite(a3)) a3 = 0; cs.rest = brw::rest(cs.book.f, now, a3); }   // the same orders as the session chart's lines; without the file IRT's own, as before
        g_lqIn = DP_LVP && cs.rest.on && !cs.lvpNoGrid ? lvp::LIQ_W : 0; }   // any age, as LRA_LCW_ (a quiet chart; the column clears it when removed); no MenthorQ grid = no Levels Profile, no room asked
    {   g_lvW = 0; std::string lv;   // (2.93.0) the Liquidity Profile's level strip: "<ms>|<width>", re-posted every second, fresh 10 s
        if (!cs.sym.empty() && bb::bbGet(bb::key("LRA_LVW_", cs.sym, cs.spb, cs.chart), lv)) { const size_t b = lv.find('|'); long long ms = -1, w = 0;
            if (b != std::string::npos && bb::num(lv.substr(0, b), ms) && bb::num(lv.substr(b + 1), w) && now >= ms && now - ms <= 86400000LL && w >= 60 && w <= 160) g_lvW = (int)w; } }   /* (review) any age, like the Options Profile: lsLiqProfile clears its entry when removed */
    cs.peers.step(cs.sym, cs.spb, cs.chart, now, (1u << cb::DEALER) | (1u << cb::LEVELS));
    cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR;
    in.levels = true; in.levelsW = lvlW(cfg);
    in.dealer = hasDealer; in.dealerW = cfg.width;
    in.delta = cs.peers.on[cb::DELTA]; in.deltaW = cs.peers.w[cb::DELTA];
    in.big = cs.peers.on[cb::BIG]; in.bigW = cs.peers.w[cb::BIG];   // (2.12.1) the BIG column first after the last bar
    cs.lay = cb::layout(in);
    if (g_lcW > 0 && cs.lay.ok) {   // (2.94.0 review) a squeezed chart: the Liquidity Profile column is dropped BEFORE the width is published (flushLines would
        const int lqz = (LQZ_ON && LQZ_COL && DP_KEYS_RIGHT && !DP_LIQ_COL) ? LQZ_W : 0;   // drop it anyway - its 130 px must not shrink the price area for nothing)
        if (cs.lay.levels.w() < lqz + gexColW() + 120) { g_lcW = 0; in.levelsW = lvlW(cfg); cs.lay = cb::layout(in); } }
    if (g_lqIn > 0 && cs.lay.ok) {   // (3.0.0 review) a squeezed chart: no room for the bars = the 76 px are not taken from the price area
        const int lqz = (LQZ_ON && LQZ_COL && DP_KEYS_RIGHT && !DP_LIQ_COL) ? LQZ_W : 0;
        if (cs.lay.levels.w() - lqz - gexColW() < lvp::MIN_W + lvp::LIQ_W) { g_lqIn = 0; in.levelsW = lvlW(cfg); cs.lay = cb::layout(in); } }
    cb::publish(cb::LEVELS, cs.sym, cs.spb, cs.chart, now, lvlW(cfg));
    if (hasDealer) cb::publish(cb::DEALER, cs.sym, cs.spb, cs.chart, now, cfg.width);
    else cb::clear(cb::DEALER, cs.sym, cs.spb, cs.chart);          // an hourly (levels-only) chart has no Dealer column
    cs.published = !cs.sym.empty();
    cs.needPx = cs.lay.ok ? cs.lay.margin : 0;
    // the unit IRT uses for the right margin: the measured gap (last bar on screen) against the value it reports
    int ppb = 0, cur = -1;
    if (getChartOption(OPT_PIXELS_PER_BAR, &ppb) == RTX_OK && ppb > 0) cs.ppb = ppb;
    if (getChartOption(OPT_RIGHT_MARGIN, &cur) == RTX_OK) cs.marginRead = cur;
    const long nb = getBarCount(); int vs = 0, ve = -1;
    if (nb > 1 && getVisibleBars(&vs, &ve) == RTX_OK && ve == (int)nb - 1) {
        PNT pe; pe.set((int)nb - 1, 0.0f, kBarRight);
        cs.gapSeen = axisR - pe.h;
        cs.probe.observe(cs.marginRead, cs.ppb, cs.gapSeen);
    }
}
// (2.11.0) the chart's right margin = gap + Levels + Delta + Dealer, in IRT's unit (cb::marginValue), set only here: calc / preCalc /
// Apply (the SDK: "available in parmsApply and pre calc calls"). Grows at once, shrinks after 60 s; nothing before the first draw.
// (3.1.0) the SDK's own note: "value in pixels" - and the gold chart read 380 with a measured gap of 378 while OPT_PIXELS_PER_BAR gave nothing, so
// nothing was ever asked. Pixels now unless the chart shows bars. Asked ONCE for each need (a margin set by hand stays until the columns change or the
// chart is opened again), DP_MARGIN_MORE px over the need: the gap between the last candle and the column as his charts have it. Before the first draw
// (a chart opened on a shut market has no later calc) a 3-minute chart asks for the Levels column's width.
static const int DP_MARGIN_MORE = 36;
void DealerProfile::applyMargin()
{
    int need = cs.firstMs >= 0 ? cs.needPx : 0; const bool guess = need <= 0;
    if (guess) { if (cs.firstMs >= 0 || !(DP_LINES && DP_KEYS_RIGHT) || getSecondsPerBar() != 180) return; need = DP_KEYS_RW + cb::GAP_PX; }   // (review) this chart's own column alone: lvlW() holds the widths of the chart drawn last
    int cur = -1; if (getChartOption(OPT_RIGHT_MARGIN, &cur) != RTX_OK) cur = cs.marginRead;
    const bool bars = cs.probe.units == cb::BARS && cs.probe.voteBars >= 2;
    int ppb = 0; if (getChartOption(OPT_PIXELS_PER_BAR, &ppb) != RTX_OK || ppb <= 0) ppb = cs.ppb;
    if (bars && ppb <= 0) return;
    const long long nowM = nowMsC(); const int more = getSecondsPerBar() == 180 ? (int)dpLqMore(cs.sym, cs.spb, cs.chart) : 0; cs.lqMore = more; const int px = (guess ? need : cs.mctl.stab.step(need, nowM)) + DP_MARGIN_MORE + more;   // (review) a guess never waits out the 60 s a smaller need takes
    if (px == cs.marginNeed || (cs.marginFailMs >= 0 && nowM >= cs.marginFailMs && nowM - cs.marginFailMs < 10000)) return;   // refused: again after 10 s
    const int v = cb::marginValue(px, ppb, bars ? cb::BARS : cb::PIXELS);
    if (cur >= 0 && std::abs(cur - v) <= (bars ? 0 : 4)) { cs.marginNeed = px; return; }   // it is there already
    if (more > 0 && cur > v) { cs.marginNeed = px; return; }   // (3.7.0) wide enough already (set by hand): never made smaller
    cs.marginAsked = v;
    if (setChartOption(OPT_RIGHT_MARGIN, v) == RTX_OK) { ++cs.setOk; cs.marginNeed = px; cs.marginFailMs = -1; } else { ++cs.setFail; cs.marginFailMs = nowM; }
}
void DealerProfile::unpublishCols()
{
    if (!cs.published) return;
    cb::clear(cb::DEALER, cs.sym, cs.spb, cs.chart); cb::clear(cb::LEVELS, cs.sym, cs.spb, cs.chart);
    if (cs.keysPosted) { cb::clearKeys(cs.keysSym, cs.keysSpb, cs.keysChart); cs.keysPosted = false; }   // (2.33.0)
    if (!cs.pcbLast.empty()) { bb::bbSet(cs.pcbKey, std::string()); cs.pcbLast.clear(); }   // (3.3.0) the PS / CR zone goes with the panel
    if (!cs.oprLast.empty()) { bb::bbSet(bb::key("LRA_OPR_", cs.sym, cs.spb, cs.chart), std::string()); cs.oprLast.clear(); }
    if (!cs.lvrLast.empty()) { bb::bbSet(bb::key("LRA_LVR_", cs.sym, cs.spb, cs.chart), std::string()); cs.lvrLast.clear(); }
    if (!cs.lcrLast.empty()) { bb::bbSet(bb::key("LRA_LCR_", cs.sym, cs.spb, cs.chart), std::string()); cs.lcrLast.clear(); }   /* (2.94.0) the Liquidity Profile column's slot too */   /* (2.93.0) the level strip's slot and the badges go with the Limit Profile */
    if (cs.pflMs >= 0) { bb::bbSet(bb::key("LRA_PFL_", cs.sym, cs.spb, cs.chart), std::string()); cs.pflLast.clear(); cs.pflMs = -100000; }   /* (2.92.0 review) the Options Profile slot goes with the Limit Profile */
    cs.published = false;
}
int DealerProfile::calc(int)  { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); if (loadHostState(true)) { applyMargin(); saveHostState(); } return RTX_OK; }
int DealerProfile::preCalc(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "preCalc"); if (loadHostState(true)) { applyMargin(); saveHostState(); } return RTX_OK; }

int DealerProfile::draw(void)
{ LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    // (2.2.0, 2026-10-05) IRT runs ONE object of this DLL for every chart, so the settings read when another chart's dialog
    // was last applied leaked here: the HG chart drew / exported as GC (LRA-IRT-Bars-GC.csv held copper bars, root CPEZ26) and
    // the profile flipped between markets ("disappears and reappears"). Read THIS chart's settings on every draw.
    if (!loadHostState()) return RTX_OK;
    syncSettings();
    load();
    alignContract();
    pend.clear();                             // (2.7.4) this draw's badges
    offUp = OffLvl(); offDn = OffLvl(); offWk = OffLvl(); lastPxLv = 0;   // (2.28.0) (2.39.0 + the weekly POC)
    hovT.clear(); hvlFound = false;           // (2.9.0) this draw's hover targets / HVL
    if (msHas && !hovWnds.empty()) {          // (2.9.0) the mouse left the chart: no hover
        void* w = dpCursorWindow();
        if (w && std::find(hovWnds.begin(), hovWnds.end(), w) == hovWnds.end()) { msHas = false; hovKey.clear(); }
    }
    // (2.8.0, Rassul 10:29 "add just the levels to the hourly chart") a chart of 15-min+ bars: the levels only - no profile, no
    // stale banner, and never the bar export (the Reader's LRA-IRT-Bars file is the 3-min chart's)
    bool levelsOnly = false;
    {   long nb = getBarCount(); RTARRAYI dt(barDateTime); std::vector<long long> st;
        for (long i = nb - 41 < 0 ? 0 : nb - 41; i < nb && i < (long)dt.count; i++) st.push_back((long long)dt[(int)i]);
        levelsOnly = dpaudit::barSeconds(st) > 900; }
    {   // (2.11.0) the columns of this chart, before anything is drawn
        RCT pane; pane.getPaneRect(false);
        columns(pane, rightEdge(pane), !levelsOnly && DP_BARS);   // (2.28.0) no Dealer column while its bars are off
    }
    drawMQLevels(cfg);                        // (2.3.0) under the profile: the key-level lines first
    drawKeyLevels(cfg);                       // (2.5.0) key levels + hourly swings with their touch odds
    flushLabels(cfg);                         // (2.11.0) the compact badges in the Levels column, over every line
    if (!levelsOnly) {
        if (nx.empty()) { staleBadge(); srcTag(); }   // (2.9.0) a 2.4 file: the header says both (book + STALE)
        exportBars();
    }
    if (const HoverT* T = (DP_HOVERS || DP_PCT_HOVERS) ? hovered() : nullptr) { hovKey = T->key; drawHover(*T, cfg); }   // (2.17.3) DP_HOVERS   // (2.9.0) the hover, over everything (2.11.0: badges too)
    else hovKey.clear();
    writeStatus(D.nodes.empty() ? "no data" : "drawn");
    postMst();                                // (2.17.0) the Market State (behind the scenes; nothing drawn changes)
    saveHostState();
    return RTX_OK;
}

extern "C" cppExtension *CreateExtension(void)
{
    DealerProfile *p = new DealerProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED | ((DP_HOVERS || DP_PCT_HOVERS) ? TRACK_MOUSE : 0));   // (2.17.3) no TRACK_MOUSE while the hovers are off   // (2.9.0) hovers: mouse events even when not selected
#ifdef DP_LIMIT_NAME   // (2026-11-05 12:06 CT Rassul "lets rename the dealer profile to limit profile") built as lsLimitProfile by LimitProfile.cpp
    p->setDescription("LRA Limit Profile: the resting limit orders (liquidity) and the key / volume / gamma levels at each price.");
#else
    p->setDescription("LRA Dealer Profile: what dealers must trade at each strike. The guide is below the settings.");
#endif
    p->setVersion("3.8.0");   // = DP_VERSION (gex-build reads this literal; test_dealerprofile_2110 checks they match)
    return p;
}
