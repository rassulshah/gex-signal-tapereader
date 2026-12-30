/********************************************************************************
 *  LiqProfile.cpp  --  Investor/RT RTX extension  lsLiqProfile "Liquidity Profile" (the Rly liquidity profile)  1.0.0  (2026-12-09)
 *
 *  Rassul 2026-12-09 (mockup liq-markets.html v10, 18 examples): the big resting orders on the defending side during a Rly / Cob pullback,
 *    per Block Profile box, as a ratio; only boxes at 1.5x+ from the origin to the 38.2% retracement; the LPoc box outlined gold; a grey line
 *    under the Rly high (Cob low) candle down to the origin. 18:40 CT "build".
 *
 *  ADD it to the PRICE pane of a chart that has lsBlockProfile: it draws one liquidity profile for every Block Profile drawing there (it reads
 *  lsFlexLevels\BlockProfile\<MKT>-<spb>.txt; point 1 = the origin, point 2 = the Rly high / Cob low). The order data is IRT's live
 *  order-by-order feed (DEPTH_BY_ORDER): it exists only from the moment this indicator is on the chart, so every big order is also written to
 *  lsFlexLevels\LiqProfile\<root>-<contract>-<spb>-<yyyymmdd>.csv (the last 2 days, 7 on 3-hour+ charts, are read back after a restart; the
 *  orders still resting at an unload are saved too). A window with under 80% of its open-market minutes covered by the feed shows a grey
 *  "MBO nn% of pullback" tag ("no MBO yet" before the first event). Status: lsFlexLevels\LiqProfile.status-<root>-<spb>.txt.
 *  On a 3-hour+ chart the window starts at the END of point 2's 3-hour candle (the pullback inside that candle is not counted).
 *  Independent review 2026-12-09 19:10 CT: 14 findings fixed before the first install (see LiqProfileLogic.h).
 *  No settings (defaults; the nightly may tune BIG_LOTS / MIN_REST_S in lsFlexLevels\LRA-LiqProfile-<MKT>.csv). Never touches orders.
 *  (1.6.1, 2026-12-11 20:41 CT Rassul "i have removed liq profile and am using liquidity column seperately independently", "go") this file is
 *  ALSO lsLiquidityColumn (LiquidityColumn.cpp = this file + LQP_COLUMN 1): the same order feed, saved orders, profile, traces and LPoc, drawn
 *  only as the column in the Limit Profile's slot (no boxes on the candles, no level strip). One writer per day file in the whole IRT (both
 *  DLLs): a board lock (LRA_LQDW_), refreshed every 5 s; a reader takes over the file when the writer stops.
 *  (1.7.0, 2026-12-11 21:32 CT, mockup v0.3) the column draws ROWS (LiqColumnNodes.h): pullback + target + level liquidity at their prices with
 *  the lots resting and since when, the lots filled / pulled during a touch and the letter after it; it also runs the level strip's engine (no
 *  strip drawn) for its level rows and the Levels Read (LRA_PFQ_), publishes the LPoc history for Price Wave's TLpoc (LRA_LPC_) and writes
 *  lsFlexLevels\LiquidityColumn\<root>-<contract>-<spb>-<yyyymmdd>-events.csv for the nightly (lra.liqcol_score).
 *  (1.11.0, 2026-12-15, mockup liquidity-layers v1.0) two more layers in the 3-minute column: REGULAR rows (every other big-order cluster,
 *  faint, "lots \xB7 since") and the 3-HOUR column's pullback / target rows in blue (posted by the 3-hour column as LRA_HTR_).
 ********************************************************************************/
#ifndef LQP_COLUMN
#define LQP_COLUMN 0   // 1 = lsLiquidityColumn (LiquidityColumn.cpp)
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>     // BEFORE irtsdk.h
#include <direct.h>
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#include "LiqProfileLogic.h"
#include "BlockProfileLogic.h"
#include "MarketKey.h"
#include "NearLevels.h"   // (1.1.0) the key levels named inside a target box
#include "LevelLiqLogic.h"   // (1.2.0) the level strip (includes ProfileBoard.h)
#include "LiqColumnLogic.h"   // (1.6.0) the column's boxes / LPoc rules (and the LRA_LCD_ record)
#include "BannerBoard.h"     // (1.2.0) the slot from the Limit Profile, the profiles' shared records
#include "ColumnBoard.h"     // (1.6.1) the column's LPoc line stops at the price area's right edge
#if LQP_COLUMN
#include "ColOptLogic.h"     // (LiquidityColumn 1.12.0) put support / call resistance rows from the dealer file (OptVolLogic.h)
#include "DealerLogic.h"     // (LiquidityColumn 1.12.0) the dealer file's PRICE / SYMBOL (the contract offset) and its stamp
#endif
#include "LiqColumnNodes.h"  // (1.7.0) the column's rows (pullback / target / level), their text, the LPoc history, params and event lines
#include "HostSlot.h"
#include "IRTReaderLogic.h"   // (1.18.0) irl::domValid / domSorted / bookPost: the ladder of a market without lsIRTReader
#ifndef LQP_CLOCK
#define LQP_CLOCK 0   // (1.18.0) 1 = the order feed is read by a 250 ms clock too (off::Conn's path, OrderFlowFeed.h 1.4.0)
#endif
#if LQP_COLUMN
#define LSPERF_PLUGIN "LiquidityColumn"
#else
#define LSPERF_PLUGIN "LiqProfile"
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <sys/stat.h>
#if defined(_WIN32)
#define LQP_SEP "\\"
#else
#define LQP_SEP "/"
#endif

#define LQP_T135 1796900220LL   // 2026-12-10 10:57 CT (local s): 1.3.5, the only version that booked traded-through orders as fills, was built after this
#define LQP_VERSION "1.19.0"   // (1.19.0, Rassul 2026-12-29 19:13 CT "i see the vpoc but no lpoc", 19:47 "its still not displayed", 19:49 "go", 19:51 "bascially when you show the vpoc , show the lpoc") the column's smaller orders and live lines (LiquidityColumn 1.22.0); the Liquidity Profile itself unchanged. was "1.18.0" // (1.18.0, Rassul 2026-12-29 13:12-13:16 CT, the LPoc study: "review why there were waves that had a vpoc but no lpoc and also see how to analyze lpoc better"): 1) THE LADDER CHECK - every 15 s near price, once a minute everywhere, the big orders counted at a price are held against the ladder (LRA_BK1_, lsIRTReader); what cannot be there any more ends (LiqProfileLogic.h 1.18.0). A market without a reader (Nasdaq: OPEN_BOOK "none came") reads its own ladder: one MARKET_DEPTH, opened from calc behind a guard file after 2 minutes without one, never deleted. 2) an order that walks along with price is no LPoc / T1 / T2. Status LADDER, WALKING, FEED_READS
//   ROOT CAUSE of the wrong orders: IRT keeps only the last few thousand order events; this plugin reads them only when the chart draws (Nasdaq Dec 29: 3.6 of about 9 million seen). LQP_CLOCK 1 reads them 4x a second as lsPullStats / lsIRTReader do - built and tested, OFF until Rassul says so
// was #define LQP_VERSION "1.17.0"   // (1.17.0, Rassul 2026-12-27 19:28 CT "sharpen and calibrate"): LPOC_MIN of LRA-LiqColumn-<MKT>.csv
// was #define LQP_VERSION "1.16.0"   // (1.16.0, Rassul 2026-12-27 18:05 CT "yes read it"): THE OPENING BOOK (LiqProfileLogic.h 1.16.0) - the orders placed before IRT opened, from lsIRTReader 0.9.0's first ladder (LRA_BK1_); status OPEN_BOOK
// was #define LQP_VERSION "1.15.0"   // (1.15.0, Rassul 2026-12-17 05:41-06:04 CT "it can have a low below the origin but has to close above it", "so a low is allowed but not a close", "go"): the pullback / target rows end at a CLOSE past the wave's origin (LiqProfileLogic.h 1.15.0), with Price Wave 2.3.0's Tor
// was #define LQP_VERSION "1.14.0"   // (1.14.0, Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2 ADR"): LRA_LQB_ items add the level rows' ratio / pulled / filled per box (lvq 1.3.0 Result.all) for lsSessionCandles 1.2.0
// was #define LQP_VERSION "1.13.0"   // (1.13.0, Rassul 2026-12-16 21:41-21:47 CT "arent you going to indicate the liquidity around those levels", "when yo umention the liqudition , describe its amount , so i know if its alot or a little", "ok.. build", "are you giving .2 ADR allowance for liquidity so it is not exactly at the level"): the 3-minute column posts its big orders resting now, per level-strip box within the strip's span (LRA_LQB_), for Session Candles' Cob levels read
// was #define LQP_VERSION "1.12.0"   // (1.12.0, Rassul 2026-12-16 18:12 CT "its getting really messy again when it comes to liquidity , lets go back to pullback , target (updto 1.68) and levels liquidity. on the ltf ... this time we can include waves that have breakouts even if they are not completed rly, so i know where to enter and exit , and we can have poc for breakout waves also", 20:15 "go"; mockup ltf-liquidity v1): the 3-MINUTE column follows Price Wave's newest Rly / Cob OR BO / BD wave (LRA_PBX_, Price Wave 2.2.0+; else LRA_PBA_) and draws only the pullback, target and level rows - the regular rows and the 3-hour rows are off on the 3-minute chart (the 3-hour chart's column unchanged)
// was #define LQP_VERSION "1.11.1"   // (1.11.1, Rassul 2026-12-15 14:21 CT "Yes" to "regular rows faint green for bids / faint red for offers")
// was #define LQP_VERSION "1.11.0"   // (1.11.0, 2026-12-15 Rassul 08:19-08:59 CT "i want to see other liquidity levels , perhaps in a lighter shade", "build out the htf liquidity on the ltf which should be blue", "Yes build") the column's REGULAR rows and the 3-HOUR rows (LRA_HTR_); lsLiqProfile itself unchanged
// was #define LQP_VERSION "1.10.0"   // (1.10.0, 2026-12-15 Rassul 06:06 "build , but first show mockup", 07:10 "Full build", "Its own space at the right") the 3-hour chart: history from the nightly's full order data + the 3-minute recording, 5-min box rest, the column's own space
// was #define LQP_VERSION "1.9.1"   // (1.9.1, 21:12 CT) a box's test counts only from when its first big order started counting
// was #define LQP_VERSION "1.9.0"   // (1.9.0, 2026-12-13 19:39 CT Rassul "go"): the box minimum = 1 big order x 30 s (was 2 min), nightly-tunable per session (MIN_BOX_S*); rows say how their lots left ("40 pulled 7:21 PM")
// was #define LQP_VERSION "1.8.0"   // (1.8.0, 2026-12-12 18:14 CT Rassul "yes" on the TgPoc mockup v1.0 - 17:48 "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc", 18:13 "it looks correct"): the column also shows the TgPoc (target POC, lqp::tgPocAt) - "TgPoc <px>" in its header next to the LPoc and a violet line from the extreme candle - and publishes its history for Price Wave's TgPoc badge (LRA_TGC_) and the nightly (TG event lines)
// was #define LQP_VERSION "1.7.0"   // (1.7.0, 2026-12-11 21:32 CT Rassul "yes", add-ons "Feed the Levels Read, Nightly scoring and tuning, Letters on target and level nodes"): the column (LQP_COLUMN) draws pullback + target + level liquidity with lots and time, during / after a touch, feeds the Levels Read (LRA_PFQ_), publishes the LPoc history for Price Wave's TLpoc (LRA_LPC_) and its event lines; lsLiqProfile itself unchanged
// was #define LQP_VERSION "1.6.1"   // (1.6.1, 2026-12-11 20:41 CT Rassul "using liquidity column seperately independently", "go"): the engine also builds lsLiquidityColumn (LQP_COLUMN); one writer per day file across both DLLs (board lock LRA_LQDW_)
// was #define LQP_VERSION "1.6.0"   // (1.6.0, Rassul 2026-12-11 19:08 CT "go" on the Liquidity Profile column): the current wave's boxes published for lsLiquidityColumn (LRA_LCD_, LiqColumnLogic.h) - lots x seconds of every zone box, minBox and each box's busiest price at / below the 50%; nothing drawn here changes
// was #define LQP_VERSION "1.5.0"   // (1.5.0, Rassul 2026-12-11 09:11-09:12 CT "the only thing that should have changed is the overnight values for the boxes", "because of the session differences") the big-order size by session: BIG_LOTS_ASIA / BIG_LOTS_LON in the params file
// was #define LQP_VERSION "1.4.0"   // (1.4.0, 11:2x Rassul "check the indicators to ensure there are no bugs like these ? i need to know when liquidity was taken, when stops were taken ... the profiles must be accurate"): checked against the exchange's own order-by-order record (Dec 8 replay) - an order price traded through is ENDED, not booked as filled; B / A only when lots taken >= lots pulled; a letter only after the feed is read past the deciding candle; "?" when the feed was dark; reloaded / resumed orders unconfirmed until heard of; coverage by event minutes
// was #define LQP_VERSION "1.3.5"   // (1.3.5, 10:54 Rassul "why does it say pulled .. didn't it break ? didnt they take the liquidity"): held -> broken counts the lots taken in the break; traded-through orders = filled
// was #define LQP_VERSION "1.3.4"   // (1.3.4, 10:34 Rassul "make the purple boxes more transparent ... so i can see the candles"): translucent fill + thin edge
// was LQP_VERSION "1.3.3"   // (1.3.3, 10:05 Rassul "fix"): the two last review items - a fill on a box line counts once, an older filled strip node keeps its lots
// was LQP_VERSION "1.3.2"   // (1.3.2, re-check review): latches cleared on a symbol / roll / bar-size change, kept per 17:00 CT session, every A / H re-checked, a held box later broken with nothing filled = P, target boxes kept only when they held (A / H), newest labels win
// was LQP_VERSION "1.3.1"   // (1.3.1, 09:55 Rassul "update to A 2.6x 410 F"): the trace label
// was LQP_VERSION "1.3.0"   // (1.3.0, 2026-12-10 09:2x-09:36 Rassul "there should be some trace that it was there, especially if there was a reversal ... use a letter", "keep it faded , transparent", "not take up space to the right so you can show it going left", "mention how many contracts in the box ... or too its left"): boxes grow LEFT from their candle, labels left; a box price has decided becomes a hollow trace A / H / B / P with the lots filled
// was LQP_VERSION "1.2.3"   // (1.2.3, 2026-12-10 09:22 Rassul "when it mentions multiple levels, just mention 1, you know the order right?"): a target box names one key level
// was LQP_VERSION "1.2.2"   // (1.2.2, 2026-12-10 08:37 Rassul "the read from the perspective of price targetting the liquidity ... using the multiple profiles"): the current wave's pullback and target boxes shared for lsLevelsRead (LRA_PFP_)
// was LQP_VERSION "1.2.1"   // (1.2.1: also the badges / options records read at any age - a chart IRT is not drawing (another tab) posts no fresh copy, and both profiles clear theirs when removed) (1.2.1, 2026-12-10 08:14 Rassul "there is no pullback , target or levels liquidity .. fix it"): the pullback / target boxes also follow Price Wave's latest Rly / Cob (no drawing needed); the strip's nodes brighter and their labels short enough to show
// was LQP_VERSION "1.2.0"   // (1.2.0, 2026-12-10 Rassul "this really should be called the liquidity profile", "go"): the LEVEL STRIP between the Options Profile and the Key Levels column (LevelLiqLogic.h) - big resting orders at the key levels, their states, connectors, a 2-line read; the three profiles share ProfileBoard.h
// was LQP_VERSION "1.1.0"   // (1.1.0: the target boxes beyond point 2 out to the 1.68 extension, LiqProfileLogic.h buildTargets)
static const int LQC_GAP = 16;
static const int LQC_HTF_LBL = 140;   // (1.10.0 review M2) room for Price Wave HTF's key-level labels between the last candle and the column (e.g. "PDH/ONH 7368.25")     // (1.10.0) the 3-hour chart's own space: the gap between the last candle and the column
static const int LQC_COL_W = 112;   // (LiquidityColumn 1.14.0, Rassul 2026-12-21 16:31 CT "make the lqiudity profile 25%smaller") 150 -> 112
// was static const int LQC_COL_W = 150;   // (LiquidityColumn 1.13.0, Rassul 2026-12-20 "can both be the same and be around 150 each ?") the column's width asked from the Limit Profile (it accepts 90..240; was 210 from 1.7.0, 130 before)
#ifndef LQC_HOST_VERSION
#define LQC_HOST_VERSION LQP_VERSION   // lsLiquidityColumn's own version (LiquidityColumn.cpp sets it)
#endif
#if LQP_COLUMN
#define LQP_NAME "LiquidityColumn"
// (1.12.0) the 3-minute column: Price Wave's BO / BD waves too (LRA_PBX_), and no regular / 3-hour rows (Rassul 2026-12-16 18:12 "lets go back to
// pullback , target (updto 1.68) and levels liquidity. on the ltf")
static const bool LQC_BO_WAVES = true, LQC_REG_ON = false, LQC_H3_ON = false;
// (LiquidityColumn 1.13.0, Rassul 2026-12-20 22:28 CT "now PS and CR should only be in the options profile") no PS / CR labels in the column and
// the dealer file is not read; the code stays (one switch) in case they come back
static const bool LQC_OPT_ON = false;
#else
#define LQP_NAME "LiqProfile"
#endif

#if LQP_COLUMN
// (LiquidityColumn 1.13.0) the 150 px column: the time inside a row without AM / PM ("40 \xB7 11:45"); the header keeps it. Draw only - the
// record text (lqn::inside) the nightly and the mockup read is unchanged.
static std::string lcNoAmPm(std::string t) {
    for (const char* ap : { " AM", " PM" }) { size_t k; while ((k = t.find(ap)) != std::string::npos) t.erase(k, 3); }
    return t;
}
#endif
static long long lqMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static short lqC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
static std::string lqFlex() {
    const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string();
    return std::string(up) + LQP_SEP "InvestorRT" LQP_SEP "rtx" LQP_SEP "lsFlexLevels";
}
static void lqMkdir(const std::string& d) {
#if defined(_WIN32)
    if (!d.empty()) _mkdir(d.c_str());
#else
    (void)d;
#endif
}
static long long lqStamp(const std::string& p) { struct stat st; if (p.empty() || stat(p.c_str(), &st) != 0) return -1; return (long long)st.st_mtime * 1000003LL + (long long)st.st_size; }
static bool lqRead(const std::string& p, std::string& out, size_t cap) {
    out.clear(); FILE* f = std::fopen(p.c_str(), "rb"); if (!f) return false; char b[8192]; size_t n;
    while ((n = std::fread(b, 1, sizeof b, f)) > 0) { out.append(b, n); if (out.size() > cap) break; }
    std::fclose(f); return true;
}
static bool lqWrite(const std::string& path, const std::string& text) {   // .tmp -> rename (status file only)
    const std::string tmp = path + ".tmp"; FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) return false;
    const bool w = std::fwrite(text.data(), 1, text.size(), f) == text.size(); const bool fl = std::fflush(f) == 0; std::fclose(f);
    if (!w || !fl) { std::remove(tmp.c_str()); return false; }
    std::remove(path.c_str()); if (std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); return false; } return true;
}
// local wall-clock seconds on the same scale as the bars' getLocaltime() seconds (days from 1970 x 86400 + h:m:s of the local time)
static long long lqDays(long long y, unsigned m, unsigned d) {
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}
static long long lqFromTm(const struct tm& t) { return lqDays(t.tm_year + 1900, (unsigned)t.tm_mon + 1, (unsigned)t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; }
static long long lqNowLocal() {
    const std::time_t now = std::time(nullptr); struct tm t; std::memset(&t, 0, sizeof t);
#if defined(_WIN32)
    if (localtime_s(&t, &now) != 0) return 0;
#else
    if (!localtime_r(&now, &t)) return 0;
#endif
    return lqFromTm(t);
}
static std::string lqYmd(long long localSec) {   // yyyymmdd of a local-seconds stamp
    long long z = localSec / 86400 + 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; long long y = (long long)yoe + era * 400; const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153; const unsigned d = doy - (153 * mp + 2) / 5 + 1; const unsigned m = mp < 10 ? mp + 3 : mp - 9; y += m <= 2;
    char b[48]; std::snprintf(b, sizeof b, "%04lld%02u%02u", y, m, d); return b;   // (1.6.0) room for any value (-Wformat-truncation)
}
static std::string lqHm(long long localSec) { const long long s = ((localSec % 86400) + 86400) % 86400; const int h = (int)(s / 3600), m = (int)(s / 60 % 60);
    char b[16]; std::snprintf(b, sizeof b, "%d:%02d", (h + 11) % 12 + 1, m); return b; }

// (1.9.1 review LOW) the open orders saved in the day files loaded at a key: read from every file first, taken back once after (a second
// restart within 30 min across midnight: the first reload's V line is in the NEW day's file, so yesterday's O lines need it too)
struct LQOpens { std::map<long long, std::pair<long long, lqp::Open> > opens; long long lastLoad = 0; std::map<std::pair<long long, long long>, long long> walk; };   // (1.18.0) walk: the W lines
struct LQState {
    bool keyed = false; std::string root, mkt; int spb = 0; double tick = 0; long long tickKey = 0; std::string sym, symKey;
    std::string toolPath; long long toolStamp = -2, toolMs = -100000; std::vector<bpt::Tool> tools;
    std::vector<bpt::Tool> drawn; int pwIdx = -1; std::string pwNote = "not read yet";   // (1.2.1) his Block Profile drawings + Price Wave's latest Rly / Cob (tools[pwIdx])
    std::vector<lqp::Bar> B; std::vector<long long> T; long n = 0; RTDATE lastRaw = 0; double lastC = 0;
    lqp::Tracker trk; std::set<long long> heart; long long lastHeart = 0;
    // (LiquidityColumn 1.22.0) the SMALLER orders, for the LPoc of a wave without a big one only (the 3-minute column): a second tracker on the same feed, in memory. smFrom = since when it runs; before that the lines' record (lwRec)
    lqp::Tracker sm; bool smOn = false, recWriter = false, recDirty = false; long long smFrom = 0, recMs = -100000, recFails = 0; std::string recPath; std::map<std::pair<long long, long long>, lqn::LpWave> lwRec; size_t smSeen = 0, bigSeen = 0;
    std::string dayDir, dayPath, dayYmd; bool writer = false; std::vector<std::string> buf; long long flushMs = 0; long long writeFails = 0, loadedSegs = 0, loadedBad = 0, reopened = 0, droppedInvented = 0; std::string vPath;
    std::string paramWhy = "no params file (defaults)"; long long paramMs = -100000, paramStamp = -2;
    cppExtension::DEPTH_BY_ORDER* dbo = nullptr; bool dboDead = false, blocked = false; int attempt = 0; long long dboEvents = 0, backlog = 0, lastEventMs = -1, firstEvent = 0, gaps = 0;
    long long tzOff = 0; bool tzSet = false; long long lastEvT = 0; double lastTsRaw = -1; long long lastTsSec = 0; long long staleMs = 0;
    std::vector<lqp::Profile> prof; long long profMs = -100000;
    std::vector<std::vector<lqp::Trace> > pbT, tgT;   // (1.3.0) the trace of each pullback / target box (this pass)
    // (1.3.0 review) a decided box is LATCHED with its ratio at that moment and kept for the session, even when its wave is replaced
    // (1.4.0) the latches live in the logic header (lqp::Latch / latchOne / recheckLatches) so they are tested
    std::map<std::string, lqp::Latch> latch; std::string latchDay; long long latchSeq = 0; bool capNow = false;
    std::vector<lqp::Targets> tgt; nl::Cache lvc; std::vector<nl::Level> lv;   // (1.1.0) the target boxes and the key levels
    // (1.2.0) the level strip: the chart's label (board keys), its params, session memory, result, the Levels profile's badges, the slot
    std::string chart; lvq::Params lvP; std::string lvWhy = "no params file (defaults)"; long long lvStamp = -2, lvMs = -100000;
    lvq::Memory lvM; lvq::Result lvR; std::vector<pfb::Level> lvLevels; std::string lvSrc = "none"; long long boardMs = -100000, pfqMs = -100000;
    lqc::Col lcd; bool lcdOk = false;   /* (1.6.0) the column record, re-stamped once a second from board() while this plugin draws */ bool slotOk = false; bb::Rect slot; int lvDrawn = 0, lvConn = 0; std::string boardSym; long boardSpb = 0; std::string boardChart; std::vector<pfb::Opt> lvOpts;   // (1.2.0) the Options Profile's opR / OPoc / opS, read for combined reads (status only for now)
    long long statusMs = -100000, drawPre = 0, drawPost = 0; bool sawPre = false; std::string lastErr;
    // (1.6.1) the column (lsLiquidityColumn): the published wave's boxes / LPoc (also the LRA_LCD_ record), where and what it drew
    int kPub = -1; bool colOk = false; lqc::Col col; lqc::View view; cb::Peers peers;
    std::string colPlace = "not drawn yet", lpocWhy = "-"; int colBoxes = 0, colSkipped = 0, colGone = 0; bool lpocDrawn = false; long long colWMs = -100000;
    // (1.7.0) the column's rows, the level rows' memory, the LPoc history (LRA_LPC_), its params and its event file
    std::vector<lqn::Row> rows; lqn::LvMem lvMem; lqn::LpHist lph; double tolAtr = lqn::TLPOC_ATR_DEF; int normN = 0; std::string colParamWhy = "not read yet"; long long colParamMs = -100000, colParamStamp = -2;
    std::string evPath; long long evRowsAt = -1; std::set<std::string> evHave; std::string evBuf; long long evFails = 0, evLines = 0, evMs = -100000; bool evWriter = false; int rowsP = 0, rowsT = 0, rowsL = 0, rowsDuring = 0; long long rowsAt = -1; std::vector<std::pair<long long, double> > lpNew;
    // (LiquidityColumn 1.15.0) the LPoc of every wave Price Wave profiles: the waves (LRA_LWV_), the order history of the days the tracker did not load
    bool pfOn = false, pfSet = false; std::string pfParm = "not read yet";   // (LiquidityColumn 1.25.0) the box "Show liquidity profile"
    lqn::Touches tc; long long pfLeast = 0; double tcPx = NAN, tcLo = NAN, tcHi = NAN, tcAtr = 0; long long tcMs = -100000;   /* (LiquidityColumn 1.24.0) the touches */ lqn::PfOut pf; std::string pfWhy = "not drawn yet", pfPost; int pfRoom = -1; long long pfMs = -100000, pfAskMs = -1;   /* (LiquidityColumn 1.23.0) the liquidity profile */ long long lpLots = 0; int restN = -1; long long restT = 0;   /* (1.18.0) LRA_LQR_ */ std::vector<lqn::LpWave> lw, lwT; long long lwMs = -100000, lwPostMs = -100000; std::string lwWhy = "not read yet", lwWhyT = "not read yet";   /* (1.16.0) lwT = the block profile tool's */ std::vector<lqp::Seg> hSegs; std::set<long long> hHeart; bool hLoaded = false; int hFiles = 0;
    bool histReady = false; bool tgFz = false; double tgFzPx = 0, tgFzAlt = 0;   // (1.8.0 review) the LPoc / TgPoc histories caught up with the closed candles (only then published); the TgPoc once its targets froze (reused, no rebuild)
    lqn::LpHist tgh; double tgAlt = -1; lqp::TgPick tgNow; std::vector<std::pair<long long, std::pair<double, double> > > tgNew; bool tgDrawn = false; std::string tgWhy = "-";   // (1.8.0) the TgPoc history (LRA_TGC_), its alt pick, the current pick, the new history lines
    // (1.10.0) the 3-hour chart: what its history came from, and its own space on the right (no Limit Profile there)
    long long htfMboSegs = 0, htf3mSegs = 0, htfOther = 0; int htfMboFiles = 0, htf3mFiles = 0; std::string htfNote = "-";
    cb::UnitProbe mprobe; cb::MarginCtl mctl; int mppb = 0, mRead = -1, mGap = -1, needPx = 0, mAsked = -1; long long mSetOk = 0, mSetFail = 0;
    // (1.11.0) the REGULAR rows (3-minute) and the 3-HOUR rows: read on a 3-minute chart (LRA_HTR_), posted by the 3-hour column
    std::vector<lqn::Row> reg; int regDrawn = 0, regHidden = 0;
    lqn::H3 h3; std::string h3Why = "not read yet"; long long h3Ms = -100000; int h3Drawn = 0, h3Arrows = 0, h3Skipped = 0;
    std::string bookWhy = "waiting"; long long bookMs = -100000, bookFrom = 0, bkT = 0, bkRaw = 0; std::vector<lqp::BookLv> bkL;   // (1.16.0) the opening book: when its 15 minutes began, the ladder waiting for its place among the orders
    // (1.18.0) the ladder check, the market's own ladder, how the feed is read
    long long ladTryMs = -100000, ladMs = -100000, ladAllMs = -100000, ladRaw = 0, ladUs = 0, ladLate = 0; std::string ladWhy = "waiting for a ladder"; double evBid = 0, evAsk = 0;
    cppExtension::MARKET_DEPTH* md = nullptr; bool mdDead = false, mdMine = false; std::string mdGuard; long long mdMs = -100000, noLadMs = -1, mdRaw = 0, mdPosts = 0; std::string mdNote = "not needed";   // md: never deleted (IRT stops when a MARKET_DEPTH is deleted, lsIRTReader 0.8.4)
    int readMax = 0; long long readMs = -1, readGap = 0, readSum = 0, reads = 0;
    std::vector<DEPTH_ORDER> cq; size_t cqHead = 0, cqPeak = 0; int clockId = 0; bool clockOff = false, clockTried = false; long long clockEv = 0, clockDrop = 0, clockTicks = 0;   // LQP_CLOCK
    int bookBoxes = -1;   // (1.13.0) the boxes posted on LRA_LQB_ (-1 = nothing posted)
    std::string h3Post; long long h3PostMs = -100000; std::string h3PostSym; size_t h3PostRows = 0; long long h3RowsAt = -2; bool h3ColOk = false;
#if LQP_COLUMN
    // (LiquidityColumn 1.12.0) PS / CR from LRA-Dealer-<MKT>.csv: the file (re-read when its stamp changes, checked every 3 s), the contract offset,
    // the picks (rebuilt only when the file, the wave, the price or the offset changes) and what was drawn
    std::string optPath; long long optStamp = -2, optCheckMs = -100000; ovl::Hist optH; dl::Data optD; bool optBad = false;
    long optNbOff = -1; long long optStampOff = -3; double optOff = 0; bool optOffOk = true; std::string optOffWhy;
    lqo::Out opt; long long optKeyT = -1, optKeyFile = -3; int optKeyDir = 0; double optKeyOrg = 0, optKeyExt = 0, optKeyPx = 0, optKeyOff = 0, optKeyPad = 0;
    long long optAgeS = -1; std::string optWhy = "not read yet"; int optDrawn = 0, optMoved = 0, optHidden = 0;
#endif
    cb::Peers mpeers; std::string mPeerWhy;   // (1.10.0 review M2) another indicator's right-side column on this chart (Limit Profile levels / dealer, Delta Profile ...): it owns the margin
    ~LQState() { delete dbo; }
};
static std::map<int, LQState*>& lqClocks() { static std::map<int, LQState*> m; return m; }   // (1.18.0) LQP_CLOCK

// (review #8) one writer per day file in this IRT: a second chart of the same contract and bar size keeps its own memory but does not append.
// (1.6.1) across DLLs too (lsLiqProfile and lsLiquidityColumn read the same files): a board lock "LRA_LQDW_<hash of the path>" = "<owner>|<ms>",
// taken when a chart starts on the file (identify) or at the day roll, refreshed at every flush (5 s); older than 20 s = free for a chart that
// STARTS (its owner stopped); never taken over mid-session (review); the owner = this DLL's name + the chart state's address
static const long long LQ_LOCK_MS = 20000;
static std::string lqLockKey(const std::string& path) { unsigned long long h = 1469598103934665603ULL; for (unsigned char c : path) { h ^= c; h *= 1099511628211ULL; }
    char b[48]; std::snprintf(b, sizeof b, "LRA_LQDW_%016llx", h); return b; }
static std::string lqOwnerTag(const void* me) { char b[64]; std::snprintf(b, sizeof b, "%s:%p", LQP_NAME, me); return b; }
static bool lqTakeLock(const std::string& path, const void* me, long long ms, long long life = LQ_LOCK_MS) {   // true = this chart writes the file (taken or refreshed)
    if (path.empty()) return false;
    const std::string k = lqLockKey(path), tag = lqOwnerTag(me); std::string v;
    if (bb::bbGet(k, v) && !v.empty()) { const size_t b = v.rfind('|'); long long at = -1;
        const bool parsed = b != std::string::npos && bb::num(v.substr(b + 1), at);
        if (parsed && v.substr(0, b) != tag && ms >= at && ms - at <= life) return false; }   // another chart's fresh lock
    bb::bbSet(k, tag + "|" + std::to_string(ms)); return true;
}
static void lqDropLock(const std::string& path, const void* me) {
    if (path.empty()) return;
    const std::string k = lqLockKey(path); std::string v;
    if (bb::bbGet(k, v) && v.rfind('|') != std::string::npos && v.substr(0, v.rfind('|')) == lqOwnerTag(me)) bb::bbSet(k, std::string()); }

class LiqProfile : public cppExtension {
public:
    SS_SAFE_DIALOG(LiqProfile, LQP_NAME)
    LiqProfile() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
#if LQP_CLOCK
    virtual int timer(RTX_EVENT* e) { if (!e) return RTX_FAIL; auto it = lqClocks().find(e->v.timer.id); if (it == lqClocks().end()) return RTX_FAIL; try { clockRead(*it->second); } catch (...) { it->second->clockOff = true; } return RTX_OK; }
    void clockRead(LQState& S); void clockStart(LQState& S);
#endif
    void clockStop(LQState& S) { if (S.clockId) { lqClocks().erase(S.clockId); destroyTimer(S.clockId); S.clockId = 0; } S.clockTried = S.clockOff = false; std::vector<DEPTH_ORDER>().swap(S.cq); S.cqHead = 0; }
    // (1.10.0 second review H3b) the SDK: setChartOption is "available in parmsApply and pre calc calls" - the 3-hour column's margin is set here
    // (as the Limit Profile / Delta Profile do), and still tried from calc
    virtual int preCalc(void) {
#if LQP_COLUMN
        try { LQState* S = slot_.get(this, false); if (S && S->keyed) applyMargin(*S); } catch (...) {}
        return RTX_OK;
#else
        return RTX_FAIL;
#endif
    }
    HostSlot<LQState> slot_;
    void clear() { LQState* S = slot_.get(this, false); if (S) { clockStop(*S); dropLadder(*S); unload(*S); release(*S); clearBoard(*S); } slot_.release(this); }
    void clearBoard(LQState& S) { if (S.boardSym.empty()) return;
#if LQP_COLUMN   // (1.6.1) the column's own entries only (a Liq Profile on the same chart keeps its strip; it re-posts LRA_PFP_ within 2 s)
        bb::bbSet(bb::key("LRA_LCW_", S.boardSym, S.boardSpb, S.boardChart), std::string()); bb::bbSet(bb::key("LRA_PFP_", S.boardSym, S.boardSpb, S.boardChart), std::string());
        bb::bbSet(bb::key("LRA_PFQ_", S.boardSym, S.boardSpb, S.boardChart), std::string()); bb::bbSet(bb::key("LRA_LPC_", S.boardSym, S.boardSpb, S.boardChart), std::string());   // (1.7.0)
        bb::bbSet(bb::key("LRA_TGC_", S.boardSym, S.boardSpb, S.boardChart), std::string());   // (1.8.0)
        bb::bbSet(bb::key("LRA_LQB_", S.boardSym, S.boardSpb, S.boardChart), std::string());   // (1.13.0)
        for (const char* k : { "LRA_LQF_", "LRA_LQM_", "LRA_LQR_", "LRA_LWL_", "LRA_LWU_", "LRA_LW1_", "LRA_LW2_", "LRA_LT1_", "LRA_LT2_" }) bb::bbSet(bb::key(k, S.boardSym, S.boardSpb, S.boardChart), std::string());   // (1.16.0 review) the LPoc answers go with the column
        S.pfAskMs = -1; S.pfMs = -100000;   // (1.23.0) asked again at once for the next symbol
        if (!S.h3PostSym.empty()) { bb::bbSet(bb::key("LRA_HTR_", S.h3PostSym, 0, std::string()), std::string()); S.h3PostSym.clear(); S.h3Post.clear(); }   // (1.11.0 review S2) a removed 3-hour column's rows go at once
#else
        bb::bbSet(bb::key("LRA_LVW_", S.boardSym, S.boardSpb, S.boardChart), std::string()); bb::bbSet(bb::key("LRA_PFQ_", S.boardSym, S.boardSpb, S.boardChart), std::string()); bb::bbSet(bb::key("LRA_PFP_", S.boardSym, S.boardSpb, S.boardChart), std::string()); bb::bbSet(bb::key("LRA_LCD_", S.boardSym, S.boardSpb, S.boardChart), std::string());
#endif
        S.boardSym.clear(); }
    void board(LQState& S);
    void levelStrip(LQState& S, long long now);
    void loadLvParams(LQState& S);
    void renderStrip(LQState& S);
    void pump();
    bool identify(LQState& S);
    void feedBars(LQState& S);
    void traces(LQState& S, size_t k, long long now);
    void recheck(LQState& S, long long now);
    void drawBoxes(LQState& S, size_t k, bool back, std::vector<RCT>& used);
    void drawTraces(LQState& S, std::vector<RCT>& used);
    void loadTools(LQState& S);
    void loadParams(LQState& S);
    void loadDay(LQState& S, const std::string& path, long long now) { LQOpens o; readDay(S, path, o); reopenAll(S, o, now); }   // one file (tests)
    void readDay(LQState& S, const std::string& path, LQOpens& o);
    void readOther(LQState& S, const std::string& path, const std::set<long long>& cov, std::set<long long>& add, long long& segs);   // (1.10.0)
    void htfHistory(LQState& S, long long now);   // (1.10.0)
    void applyMargin(LQState& S);   // (1.10.0)
    void reopenAll(LQState& S, const LQOpens& o, long long now); void reopenAll(LQState& S, lqp::Tracker& T, const LQOpens& O, long long now, long long& n);
    void openFeed(LQState& S);
    void drainFeed(LQState& S);
    void readBook(LQState& S, long long now, long long ms); void useBook(LQState& S);   // (1.16.0)
    void ladder(LQState& S, long long now, long long t0, bool cap); void ownLadder(LQState& S, long long ms); void dropLadder(LQState& S);   // (1.18.0)
    std::string ladKey(const LQState& S, const char* k) const { return k + mkey::norm(S.mkt.empty() ? S.root : S.mkt); }
    void flush(LQState& S, bool force);
    void unload(LQState& S);
    void smSizes(LQState& S); void recLoad(LQState& S, long long now); void recSave(LQState& S, long long now, bool unload);   // (LiquidityColumn 1.22.0)
    void release(LQState& S) { if (S.recWriter) lqDropLock(S.recPath, (const void*)&S); S.recWriter = false; if (S.writer) lqDropLock(S.dayPath, (const void*)&S); S.writer = false; if (S.evWriter) lqDropLock(S.evPath, (const void*)&S); S.evWriter = false; }
    void profiles(LQState& S, long long now);
    void status(LQState& S);
    void render(LQState& S, bool back);
    long long localSec(RTDATE d);
    long long chartNow(const LQState& S) const { return lqNowLocal() + S.tzOff; }
#if LQP_COLUMN   // (1.6.1) the column (lsLiquidityColumn)
    void drawColumn(LQState& S);
    void restPost(LQState& S, long long ms);   // (1.18.0)
    std::string columnStatus(const LQState& S) const;
    void columnRows(LQState& S, long long now);   // (1.7.0)
    void h3Board(LQState& S);   // (1.11.0) the 3-hour rows: posted by a 3-hour column, read by a 3-minute one
    void lpHistory(LQState& S);
    void lwHistory(LQState& S); void waveLines(LQState& S); void lineSet(LQState& S, const char* in, const char* const out[3], std::vector<lqn::LpWave>& W0, std::string& note, const char* who, bool& late); lqn::Lp1 lpAt1(const LQState& S, int dir, double org, double ext, long long t) const; bool lpHit(const LQState& S, const lqn::LpWave& w, long long from, long long to, bool bigOnly, lqn::LpPt& q) const; void lpHitNow(const LQState& S, lqn::LpWave& w, long long from, long long to) const; lqn::Lp3 lpAt3(const LQState& S, const lqn::LpWave& w, long long t) const; const lqn::LpWave* recOf(const LQState& S, const lqn::LpWave& w) const;   // (LiquidityColumn 1.15.0)
    void loadColParams(LQState& S);
    void loadOpt(LQState& S);         // (1.12.0) the dealer file for PS / CR
    void optOffset(LQState& S);       // (1.12.0) its contract offset
    void events(LQState& S, long long now);
    int lcTextW(const std::string& t, int sz, bool bold) { FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); return (int)getTextWidth(t.c_str(), -1); }
    void lcText(int x, int y, const std::string& t, COLOR col, int sz, bool bold, int align) {   // align 0 left, 1 right, 2 centre; y = the text's middle
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor(col);
        const int yy = y - (int)(sz * 0.45f + 0.5f); RCT rc;
        if (align == 1) { rc.set(lqC(x - 400), lqC(yy - sz), lqC(x), lqC(yy + sz)); rc.drawText(t.c_str(), false, true); }
        else if (align == 2) { rc.set(lqC(x - 300), lqC(yy - sz), lqC(x + 300), lqC(yy + sz)); rc.drawText(t.c_str(), true, false); }
        else { rc.set(lqC(x), lqC(yy - sz), lqC(x + 600), lqC(yy + sz)); rc.drawText(t.c_str(), false, false); } }
    std::string lcFit(std::string t, int sz, bool bold, int avail) {   // too wide: the last words go, then letters
        bool cut = false;
        while (!t.empty() && lcTextW(t, sz, bold) > avail) { cut = true; const size_t k = t.rfind(' '); if (k == std::string::npos || k == 0) t.pop_back(); else t.erase(k); }
        while (cut && !t.empty() && (t.back() == ' ' || t.back() == '\xB7')) t.pop_back();   // (1.11.0 review S1) no hanging separator
        return t; }
    virtual int parmsInit(unsigned int iVersion); void profileParm(LQState& S);   // (LiquidityColumn 1.25.0) the box "Show liquidity profile"
    void touchStep(LQState& S, bool draw); void drawProfile(LQState& S);   // (LiquidityColumn 1.23.0) the liquidity profile of the 3-minute chart
    void lcBox(int l, int t, int r, int b, COLOR fill) { RCT rc; rc.set(lqC(l), lqC(t), lqC(r), lqC(b)); setPen(fill, 1, P_SOLID); rc.draw(0, fill, fill, DRAW_OPAQUE, PAT_SOLID); }
    void lcSeg(int x1, int y1, int x2, int y2, COLOR col, int w) { setPen(col, (short)w, P_SOLID); PNT a; a.h = lqC(x1); a.v = lqC(y1); a.setDrawPosition(); PNT b; b.h = lqC(x2); b.v = lqC(y2); b.drawLineTo(); }
#endif
    std::string dayFile(const LQState& S, long long now) const { return S.dayDir.empty() ? std::string() : S.dayDir + LQP_SEP + S.root + "-" + S.symKey + "-" + std::to_string(S.spb) + "-" + lqYmd(now) + ".csv"; }
};

int cppExtension::init(void) { return RTX_OK; }
#if LQP_COLUMN
// (LiquidityColumn 1.25.0, Rassul 2026-12-30 10:42 CT "we will make it optional and not displayed by default for now") the one setting: IRT shows the box, keeps it with this indicator on this chart and hands it over with
// getParameters (as lsWavePOC); nothing is saved here. Not readable = off. parmsInit: a chart that had the indicator before the box existed (parameter version 1) gets it unticked
struct LqParms { RTBOOL profile; };
static const char* const LQ_PARMS = "B";
int cppExtension::setup(void) { setParameterVersion(2); setParameterDialogHeight(1); setBoolParameter("Show liquidity profile", (RTBOOL)0); return RTX_OK; }
int LiqProfile::parmsInit(unsigned int iVersion) { if (iVersion >= 2) return RTX_OK; LqParms p; std::memset(&p, 0, sizeof p); return saveParameters(&p, sizeof p, LQ_PARMS) == RTX_OK ? RTX_OK : RTX_FAIL; }
void LiqProfile::profileParm(LQState& S) {
    LqParms p; std::memset(&p, 0, sizeof p); const bool ok = getParameters(&p, sizeof p, LQ_PARMS, "0") == RTX_OK && (p.profile == 0 || p.profile == 1), on = ok && p.profile == 1; S.pfParm = !ok ? "not readable" : on ? "ticked" : "not ticked";
    if (on == S.pfOn && S.pfSet) return;
    S.pfOn = on; S.pfSet = true; S.tc.clear(); S.tcPx = S.tcLo = S.tcHi = NAN; S.pfAskMs = -1; S.pfMs = -100000; S.pfPost.clear();   // the touches start when it is shown
    if (!on && !S.sym.empty()) for (const char* k : { "LRA_LQF_", "LRA_LQM_" }) bb::bbSet(bb::key(k, S.sym, S.spb, S.chart), std::string()); }   // the rows it kept clear and the margin it asked for go with it
#else
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
#endif
int cppExtension::done(void) { LiqProfile* me = static_cast<LiqProfile*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }
int cppExtension::destroy(void) { LiqProfile* me = static_cast<LiqProfile*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); LiqProfile* me = static_cast<LiqProfile*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long LiqProfile::localSec(RTDATE d) {
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    return lqFromTm(t);
}

// (review #2) at an unload: the time the open orders rested so far is recorded, and the orders themselves, so the next load takes them back
void LiqProfile::unload(LQState& S) {
    if (!S.keyed) return;
    const long long now = chartNow(S);
    S.trk.closeOpenPieces(now);
    for (std::string& l : S.trk.out) S.buf.push_back(l);
    S.trk.out.clear();
    S.trk.openLines(now, S.buf);
    if (S.smOn) { try { recSave(S, now, true); } catch (...) { ++S.recFails; } }
    flush(S, true);
}
// (LiquidityColumn 1.22.0) THE SMALLER ORDERS (Rassul 2026-12-29 19:51 CT "bascially when you show the vpoc , show the lpoc"): a third of the big size, 2 lots at least. Measured on Dec 29's orders, waves with an LPoc at their extreme: ES 7 of 13 with
// the big orders alone -> 13 of 13, ES evening 10 of 16 -> 16, gold 3 of 5 -> 5, gold evening 3 of 17 -> 16, crude 2 of 8 -> 8, copper 10 of 15 -> 15 (NQ and the euro had one everywhere)
// In the thin evening markets (gold, crude, copper, gas: big = 6 lots or fewer) every order counts: gold 17 of 17 at the extreme, 86 of 98 at the closes after it (2 lots and more: 16 and 70), copper 18 of 18 and 86 of 114 (8 and 39)
static long long lqSmall(long long big, const std::string& m) { return big <= 0 ? 0 : big <= 2 || (big <= 6 && (m == "GC" || m == "CL" || m == "HG" || m == "NG")) ? 1 : std::max(2LL, (big + 1) / 3); }
void LiqProfile::smSizes(LQState& S) { S.sm.minRest = S.trk.minRest; S.sm.openMin = S.trk.openMin; S.sm.bigDay = lqSmall(S.trk.bigDay, S.mkt); S.sm.bigAsia = lqSmall(S.trk.bigAsia, S.mkt); S.sm.bigLon = lqSmall(S.trk.bigLon, S.mkt); S.sm.big = lqSmall(S.trk.big, S.mkt); }
// the lines' record: read once at a load (6 days), written whole at most once a minute and at an unload, by one chart a contract; at an unload also the smaller orders still open (taken back within 30 minutes, unconfirmed, as the big ones)
void LiqProfile::recLoad(LQState& S, long long now) {
    S.lwRec.clear(); S.recWriter = S.recDirty = false; S.recMs = -100000; S.smFrom = now; S.recPath = S.dayDir.empty() ? std::string() : S.dayDir + LQP_SEP + S.root + "-" + S.symKey + "-" + std::to_string(S.spb) + "-lines.txt";
    std::string txt; if (S.recPath.empty()) return; if (lqStamp(S.recPath) < 0 || !lqRead(S.recPath, txt, 8u * 1024 * 1024)) { const std::string t = S.recPath + ".tmp"; if (lqStamp(t) < 0 || !lqRead(t, txt, 8u * 1024 * 1024)) return; }   // (review) stopped between the two steps of a save
    LQOpens O; size_t i = 0;
    while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) break; std::string l = txt.substr(i, e - i); i = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); if (l.empty()) continue;   // a line without its end: cut
        if (l[0] == 'L') { lqn::LpWave w; if (lqn::parseRec(l, w) && w.te <= now + 300 && w.te >= now - 6 * 86400) S.lwRec[std::make_pair(w.ts, w.te)] = w; continue; }
        lqp::Seg s; lqp::Fill f; long long h = 0, oid = 0, saved = 0; int k = 0; lqp::Open op; lqp::Gone gn; if (!lqp::parseLine(l, s, f, h, k, &oid, &op, &saved, &gn)) continue;
        if (k == 8) O.walk[std::make_pair(s.since, std::llround(s.px / S.tick) * 2 + s.side)] = s.walk; else if (k == 4) O.opens[oid] = std::make_pair(saved, op); }
    long long n = 0; reopenAll(S, S.sm, O, now, n); S.sm.gones.clear(); }
void LiqProfile::recSave(LQState& S, long long now, bool unload) {
    if (!S.smOn || S.recPath.empty()) return; const long long ms = lqMs(); if (!unload && ((ms - S.recMs < 60000 && ms >= S.recMs) || !S.recDirty)) return; S.recMs = ms;
    if (!(S.recWriter = lqTakeLock(S.recPath, (const void*)&S, ms, 150000))) return; S.recDirty = false;   // another chart of this contract writes it
    for (const std::vector<lqn::LpWave>* V : { &S.lw, &S.lwT }) for (const lqn::LpWave& w : *V) { if (w.upto < w.te) continue; const auto k = std::make_pair(w.ts, w.te); const auto o = S.lwRec.find(k); if (o != S.lwRec.end() && lqn::sameLw(o->second, w) && o->second.upto > w.upto) continue; S.lwRec[k] = w; }   // (review) never a shorter one over a longer: an unload while the lines still catch up
    std::string all; for (auto it = S.lwRec.begin(); it != S.lwRec.end();) { if (it->first.second < now - 6 * 86400) { it = S.lwRec.erase(it); continue; } all += lqn::recLine(it->second); all += "\r\n"; ++it; }
    if (unload) { std::vector<std::string> o; S.sm.closeOpenPieces(now); S.sm.openLines(now, o); for (const std::string& l : o) { all += l; all += "\r\n"; } }
    lqMkdir(lqFlex()); lqMkdir(S.dayDir); const std::string tmp = S.recPath + ".tmp"; FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) { ++S.recFails; return; }
    const bool ok = std::fwrite(all.data(), 1, all.size(), f) == all.size() && std::fflush(f) == 0; std::fclose(f); if (!ok) { ++S.recFails; std::remove(tmp.c_str()); return; }
    std::remove(S.recPath.c_str()); if (std::rename(tmp.c_str(), S.recPath.c_str()) != 0) ++S.recFails; }

bool LiqProfile::identify(LQState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string root = rs ? rs : "";
    for (char& c : root) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    const double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || root.empty() || spb <= 0) return false;
    const long long tk = std::llround(tick * 1e9);
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    { const char* cl = getChartLabel(); S.chart = cl ? cl : ""; }   // (1.2.0) the board keys of this chart
    if (!S.keyed || root != S.root || spb != S.spb || tk != S.tickKey || sym != S.sym) {
        if (S.keyed) { unload(S); release(S); }
        if (!S.h3PostSym.empty()) { bb::bbSet(bb::key("LRA_HTR_", S.h3PostSym, 0, std::string()), std::string()); S.h3PostSym.clear(); S.h3Post.clear(); }   // (1.11.0 review S2) another symbol / bar size: this chart's 3-hour rows go
        const bool feedChange = !S.keyed || sym != S.sym || root != S.root;
        S.root = root; S.mkt = mkey::norm(root); S.spb = spb; S.tick = tick; S.tickKey = tk; S.sym = sym; S.keyed = true;
        S.symKey.clear(); for (char c : sym) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) S.symKey += c;
        if (S.symKey.empty()) S.symKey = "X";
        const std::string fx = lqFlex();
        S.toolPath = fx.empty() ? std::string() : fx + LQP_SEP "BlockProfile" LQP_SEP + root + "-" + std::to_string(spb) + ".txt";
        S.dayDir = fx.empty() ? std::string() : fx + LQP_SEP "LiqProfile";
        S.latch.clear(); S.latchDay.clear(); S.latchSeq = 0;   // (1.3.2) another contract / bar size: its traces go
        S.tools.clear(); S.lcdOk = false; S.colOk = false; S.kPub = -1; S.toolStamp = -2; S.toolMs = -100000; S.n = 0; S.B.clear(); S.T.clear(); S.prof.clear(); S.profMs = -100000;
        if (feedChange) { clockStop(S); dropLadder(S); S.evBid = S.evAsk = 0; S.readMax = 0; S.readGap = S.readSum = S.reads = 0; S.readMs = -1; }
        S.ladMs = S.ladAllMs = -100000; S.ladRaw = 0; S.ladWhy = "waiting for a ladder";   // (1.18.0) the new Tracker starts its looks over
        if (feedChange) { delete S.dbo; S.dbo = nullptr; S.dboDead = false; S.blocked = false; S.attempt = 0; S.lastEventMs = -1; S.firstEvent = 0; S.tzSet = false; S.tzOff = 0; S.lastEvT = 0; }
        S.htfMboSegs = S.htf3mSegs = 0; S.htfMboFiles = S.htf3mFiles = 0; S.htfNote = "-"; S.needPx = 0;   // (1.10.0)
        S.reg.clear(); S.h3 = lqn::H3(); S.h3Why = "not read yet"; S.h3Ms = -100000; S.h3Post.clear(); S.h3PostSym.clear(); S.h3PostMs = -100000; S.h3PostRows = 0;   // (1.11.0)
        S.mprobe = cb::UnitProbe(); S.mprobe.units = cb::PIXELS; S.mctl = cb::MarginCtl(); S.mppb = 0; S.mRead = S.mGap = S.mAsked = -1; S.mPeerWhy.clear();   // (1.10.0 review H3) OPT_RIGHT_MARGIN is in pixels (the SDK; live: read 414 = gap 414)
        S.tc.clear(); S.tcPx = S.tcLo = S.tcHi = NAN; S.tcAtr = 0; S.tcMs = -100000; S.bookFrom = 0; S.bookWhy = "waiting"; S.bookMs = -100000; S.bkT = S.bkRaw = 0; S.bkL.clear();   // (1.16.0, review 4) the new Tracker needs the book again
        S.sm = lqp::Tracker(); S.smOn = LQP_COLUMN != 0 && spb == 180; S.smSeen = S.bigSeen = 0; S.lwRec.clear(); S.trk = lqp::Tracker(); S.trk.big = lqp::bigLotsFor(S.mkt); S.trk.openMin = lqp::rthOpenMin(S.mkt); S.heart.clear(); S.lastHeart = 0; S.capNow = false; S.buf.clear(); S.paramStamp = -2; S.paramMs = -100000;
        S.colParamStamp = -2; S.colParamMs = -100000;   // (1.9.0 review H2) the new Tracker has no normals / box rest: read the column file again
        S.lvP = lvq::Params(); S.lvP.boxTicks = lvq::boxTicksFor(S.mkt); S.lvStamp = -2; S.lvMs = -100000; S.lvM = lvq::Memory(); S.lvR = lvq::Result(); S.lvLevels.clear(); S.slotOk = false;   // (1.2.0)
        S.lwT.clear(); S.lwWhyT = "not read yet"; S.lw.clear(); S.lwMs = S.lwPostMs = -100000; S.lwWhy = "not read yet"; S.hSegs.clear(); S.hHeart.clear(); S.hLoaded = false; S.hFiles = 0;   // (LiquidityColumn 1.15.0)
        loadParams(S); smSizes(S);
        const long long now = chartNow(S);
        const int days = spb >= 10800 ? 7 : 2;   // (review #8) a 3-hour+ window spans days
        { LQOpens ops; for (int d = days - 1; d >= 0; --d) readDay(S, dayFile(S, now - (long long)d * 86400), ops); reopenAll(S, ops, now); }   // (1.9.1) every file first
        if (spb >= lqp::HTF_SPB) htfHistory(S, now);   // (1.10.0) the minutes its own files miss: the nightly's full order data, then the 3-minute recording
        S.trk.sortSegs();
        if (S.smOn) recLoad(S, now);
        S.dayYmd = lqYmd(now); S.dayPath = dayFile(S, now);
        S.writer = lqTakeLock(S.dayPath, (const void*)&S, lqMs());
    }
    return true;
}

void LiqProfile::loadParams(LQState& S) {
    const long long now = lqMs(); if (now - S.paramMs < 60000 && now >= S.paramMs) return; S.paramMs = now;
    const std::string fx = lqFlex(); if (fx.empty()) return;
    const std::string p = fx + LQP_SEP "LRA-LiqProfile-" + S.mkt + ".csv"; const long long st = lqStamp(p); if (st == S.paramStamp) return; S.paramStamp = st;
    std::string txt; if (st < 0 || !lqRead(p, txt, 16 * 1024)) { S.paramWhy = "no params file (defaults)"; return; }
    long long big = lqp::bigLotsFor(S.mkt), mr = lqp::MIN_REST_S, ba = 0, bl = 0;
    if (lqp::parseParams(txt, S.mkt, big, mr, S.paramWhy, &ba, &bl)) {
        S.trk.big = big; S.trk.minRest = mr; S.trk.openMin = lqp::rthOpenMin(S.mkt);
        S.trk.bigDay = (ba > 0 || bl > 0) ? big : 0; S.trk.bigAsia = ba; S.trk.bigLon = bl; smSizes(S); }   // (1.5.0) the session sizes (none = the day size all day, as before)
}

void LiqProfile::readDay(LQState& S, const std::string& p, LQOpens& O) {
    if (p.empty()) return;
    std::string txt; if (!lqRead(p, txt, 32u * 1024 * 1024)) return;
    auto& opens = O.opens;          // id -> (saved, order): the last save of each order
    long long& lastLoad = O.lastLoad;   // (1.9.1) the time of the last V line (a load that wrote something)
    std::map<std::pair<long long, long long>, long long> wk;   // (1.18.0) the walking orders of the file: (since, side + 2 x the price in ticks) -> until
    const auto wkey = [&S](long long since, int side, double px) { return std::make_pair(since, std::llround(px / S.tick) * 2 + side); };
    lqp::Seg prev; bool prevSeg = false, v140 = false;   // (1.4.0 review M3) the line before: 1.3.5's invented traded-through fill = its S line, then an F of the same order
    size_t i = 0; while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(i, e - i); i = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty()) continue;
        lqp::Seg s; lqp::Fill f; long long h = 0, oid = 0, saved = 0; int k = 0; lqp::Open op; lqp::Gone gn;
        if (!lqp::parseLine(l, s, f, h, k, &oid, &op, &saved, &gn)) { ++S.loadedBad; continue; }
        if (k == 7) { S.trk.addGone(gn, false); prevSeg = false; continue; }   // (1.9.1) a reloaded order's recorded end
        if (k == 9) { prevSeg = false; continue; }                             // (1.18.0) ended by the ladder check
        if (k == 8) { wk[wkey(s.since, s.side, s.px)] = s.walk; O.walk[wkey(s.since, s.side, s.px)] = s.walk; continue; }
        if (k == 1 && !wk.empty()) { const auto w = wk.find(wkey(s.since, s.side, s.px)); if (w != wk.end() && w->second > s.t0) s.walk = w->second; }
        if (k == 6) { v140 = true; prevSeg = false; const size_t b = l.rfind('|'); const long long vt = b == std::string::npos ? 0 : std::atoll(l.c_str() + b + 1); if (vt > lastLoad) lastLoad = vt; continue; }
        if (k == 2 && !v140 && f.t >= LQP_T135 && prevSeg && prev.t1 == f.t && prev.side == f.side && prev.px == f.px && prev.size == f.lots) { ++S.droppedInvented; prevSeg = false; continue; }   // (a real FILL writes F, then S)
        prevSeg = k == 1; if (k == 1) prev = s;
        if (k == 1) { S.trk.addSeg(s, false); ++S.loadedSegs; } else if (k == 2) S.trk.addFill(f, false); else if (k == 3) S.heart.insert(h / 60);
        else if (k == 5) S.trk.addPull(f.t, f.side, f.px, f.lots, f.to, false);   // (1.4.0) pulls kept across a restart
        else if (k == 4) { auto it = opens.find(oid); if (it == opens.end() || saved >= it->second.first) opens[oid] = std::make_pair(saved, op); } }
}
// orders still resting at the unload, saved <= 30 min ago: tracked again (their time until the unload is already in the pieces; the gap
// while unloaded is not counted). Older saves are dropped - the order may be long gone.
void LiqProfile::reopenAll(LQState& S, const LQOpens& O, long long now) { reopenAll(S, S.trk, O, now, S.reopened); }
void LiqProfile::reopenAll(LQState& S, lqp::Tracker& T, const LQOpens& O, long long now, long long& n) {
    const long long lastLoad = O.lastLoad;
    for (const auto& kv : O.opens) {
        // (1.9.1 re-check) only the LAST unload's orders: one saved before the last load (V line) and not saved again ended in that session
        // (5 s slack: a session that wrote nothing before its unload writes its V line in the same flush, its clock read a moment later)
        if (now - kv.second.first > lqp::REOPEN_S || now < kv.second.first || kv.second.first < lastLoad - 5) {   // too old to take back: unseen since that unload
            lqp::Open o = kv.second.second; o.seenT = kv.second.first; T.unseenMark(o); continue; }
        lqp::Open o = kv.second.second; o.t0 = now;
        const auto w = O.walk.find(std::make_pair(o.since, std::llround(o.px / S.tick) * 2 + o.side)); if (w != O.walk.end() && w->second > now) { o.mv[0] = w->second - lqp::WALK_S; for (int i = 1; i < lqp::WALK_N; ++i) o.mv[i] = std::max(o.mv[0], o.since); o.walkRec = o.since; }   // (1.18.0)
        T.reopen(kv.first, o, now, kv.second.first); ++n; }   // (1.4.0) unconfirmed until the exchange speaks of it
}

// (1.10.0, Rassul 2026-12-15 06:06-07:10 CT "build" the Liquidity Profile for the 3-hour chart) another source's day file: its pieces cut to
// the minutes `cov` does not cover (the pieces only - never written back, never an open order), its fills / pulls / ends in those minutes, its
// H minutes added to `add`; a piece that can never count in a 3-hour box (under HTF_BOX_S at its price by its end) is skipped
void LiqProfile::readOther(LQState& S, const std::string& p, const std::set<long long>& cov, std::set<long long>& add, long long& segs) {
    if (p.empty()) return;
    std::string txt; if (!lqRead(p, txt, 32u * 1024 * 1024)) return;
    std::vector<lqp::Seg> cut; std::map<std::pair<long long, long long>, long long> wk;
    size_t i = 0; while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(i, e - i); i = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty()) continue;
        lqp::Seg s; lqp::Fill f; long long h = 0, oid = 0, saved = 0; int k = 0; lqp::Open op; lqp::Gone gn;
        if (!lqp::parseLine(l, s, f, h, k, &oid, &op, &saved, &gn)) { ++S.loadedBad; continue; }
        if (k == 3) { add.insert(lqp::minuteOf(h)); continue; }
        if (k == 8) { wk[std::make_pair(s.since, std::llround(s.px / S.tick) * 2 + s.side)] = s.walk; continue; }   // (1.18.0)
        if (k == 1 && !wk.empty()) { const auto w = wk.find(std::make_pair(s.since, std::llround(s.px / S.tick) * 2 + s.side)); if (w != wk.end() && w->second > s.t0) s.walk = w->second; }
        if (k == 1) { if (s.t1 - s.since < lqp::HTF_BOX_S) continue; cut.clear(); lqp::clipSeg(s, cov, cut);
            for (const lqp::Seg& x : cut) { S.trk.addSeg(x, false); ++segs; } continue; }
        if (k == 2) { if (!cov.count(lqp::minuteOf(f.t))) S.trk.addFill(f, false); continue; }
        if (k == 5) { if (!cov.count(lqp::minuteOf(f.t))) S.trk.addPull(f.t, f.side, f.px, f.lots, f.to, false); continue; }
        if (k == 7) { if (!cov.count(lqp::minuteOf(gn.t))) S.trk.addGone(gn, false); continue; } }   // V / O lines: not ours
}
// (1.10.0) the 3-hour chart's history for the minutes its own day files (just read) do not cover: first the nightly's full order data
// (<root>-<contract>-mbo-<day>.csv), then the 3-minute chart's recording (<root>-<contract>-180-<day>.csv) for what is still missing
void LiqProfile::htfHistory(LQState& S, long long now) {
    if (S.dayDir.empty()) return;
    const std::string base = S.dayDir + LQP_SEP + S.root + "-" + S.symKey + "-";
    std::set<long long> cov(S.heart.begin(), S.heart.end()), addM, add3;
    for (int d = lqp::HTF_DAYS - 1; d >= 0; --d) { const std::string p = base + "mbo-" + lqYmd(now - (long long)d * 86400) + ".csv";
        if (lqStamp(p) >= 0) { ++S.htfMboFiles; readOther(S, p, cov, addM, S.htfMboSegs); } }
    cov.insert(addM.begin(), addM.end());
    for (int d = lqp::HTF_DAYS - 1; d >= 0; --d) { const std::string p = base + "180-" + lqYmd(now - (long long)d * 86400) + ".csv";
        if (lqStamp(p) >= 0) { ++S.htf3mFiles; readOther(S, p, cov, add3, S.htf3mSegs); } }
    S.heart.insert(addM.begin(), addM.end()); S.heart.insert(add3.begin(), add3.end());   // coverage ("MBO nn% of pullback") counts every source
    S.htfNote = std::to_string(S.htfMboFiles) + " full-data day files (" + std::to_string(S.htfMboSegs) + " pieces), " + std::to_string(S.htf3mFiles)
              + " 3-minute recordings (" + std::to_string(S.htf3mSegs) + " pieces) for the minutes its own files miss";
}

void LiqProfile::feedBars(LQState& S) {
    const long n = getBarCount(); if (n < 3) return;
    RTARRAYI times(barDateTime); RTARRAY hi(barHigh), lo(barLow), cl(barClose);
    if ((long)times.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return;
    const RTDATE last = (RTDATE)times[n - 1];
    if (n == S.n && last == S.lastRaw && (double)cl[n - 1] == S.lastC) return;
    const bool full = n != S.n || last != S.lastRaw || S.T.size() != (size_t)n;
    if (full) { S.T.assign((size_t)n, 0); S.B.assign((size_t)n, lqp::Bar()); S.profMs = -100000; }   // (review #9) recompute at once (trace candles)
    const long from = full ? 0 : n - 1;
    for (long i = from; i < n; ++i) { lqp::Bar b; b.t = localSec((RTDATE)times[i]); b.h = hi[i]; b.l = lo[i]; b.c = cl[i];
        if (!std::isfinite(b.h) || !std::isfinite(b.l)) { b.h = b.l = i > 0 ? S.B[(size_t)i - 1].l : 0; }
        if (!std::isfinite(b.c)) { b.c = (b.h + b.l) / 2; }
        b.c = std::min(b.h, std::max(b.l, b.c));
        if (b.h < b.l) std::swap(b.h, b.l);
        S.B[(size_t)i] = b; S.T[(size_t)i] = b.t; }
    S.n = n; S.lastRaw = last; S.lastC = (double)cl[n - 1];
}

void LiqProfile::loadTools(LQState& S) {
    const long long now = lqMs(); if (now - S.toolMs < 2000 && now >= S.toolMs) return; S.toolMs = now;
    const long long st = lqStamp(S.toolPath);
    if (st != S.toolStamp) { S.toolStamp = st; S.drawn.clear(); std::string txt;
        if (st >= 0 && lqRead(S.toolPath, txt, 64 * 1024)) { S.drawn = bpt::dedupe(bpt::parse(txt), (long long)std::max(60, S.spb));
            if (S.spb >= 10800) bpt::oneOnly(S.drawn); } }   // as lsBlockProfile 1.2.1: 3-hour+ charts keep the latest drawing
    // (1.2.1) Price Wave's latest Rly / Cob (LRA_PBA_ "<ms>|<dir>,<origin>,<extreme>,<extreme bar time>,..."): profiled like a drawing, no drawing needed
    std::vector<bpt::Tool> T = S.drawn; int pw = -1; std::string v;
    bool pbxRead = false;
#if LQP_COLUMN
    // (1.12.0) the 3-minute column: Price Wave 2.2.0+'s newest Rly / Cob OR BO / BD wave (LRA_PBX_, same fields); an older Price Wave posts only LRA_PBA_
    if (LQC_BO_WAVES && !S.sym.empty() && S.spb < lqp::HTF_SPB && bb::bbGet(bb::key("LRA_PBX_", S.sym, S.spb, S.chart), v) && !v.empty()) pbxRead = true;
#endif
    if (!pbxRead && (S.sym.empty() || !bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), v))) v.clear();
    if (v.empty()) S.pwNote = "no Price Wave signal on this chart";
    else {
        const size_t bar = v.find('|'); std::vector<std::string> f; long long stMs = -1;
        if (bar != std::string::npos && bar > 0 && bar < 20) { const std::string hd = v.substr(0, bar); char* e = nullptr; stMs = std::strtoll(hd.c_str(), &e, 10); if (!e || *e) stMs = -1;   /* (1.4.0) e points into hd, kept alive */
            size_t a = bar + 1; for (;;) { const size_t c = v.find(',', a); f.push_back(v.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos || f.size() >= 5) break; a = c + 1; } }
        char* e1 = nullptr; char* e2 = nullptr; char* e3 = nullptr; char* e4 = nullptr;
        const long d = f.size() >= 4 ? std::strtol(f[0].c_str(), &e1, 10) : 0; const double org = f.size() >= 4 ? std::strtod(f[1].c_str(), &e2) : 0;
        const double ext = f.size() >= 4 ? std::strtod(f[2].c_str(), &e3) : 0; const long long xt = f.size() >= 4 ? std::strtoll(f[3].c_str(), &e4, 10) : 0;
        if (stMs < 0 || f.size() < 4 || !e1 || *e1 || !e2 || *e2 || !e3 || *e3 || !e4 || *e4 || (d != 1 && d != -1) || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0) || xt <= 0 || (d > 0 ? !(ext > org) : !(ext < org)))
            S.pwNote = "Price Wave signal unreadable";
        else if (now < stMs || now - stMs > 600000) S.pwNote = "Price Wave signal older than 10 min";
        else {
            const long long te = localSec((RTDATE)xt); long ie = -1;
            for (long i = (long)S.T.size() - 1; i >= 0 && ie < 0; --i) if (S.T[(size_t)i] == te) ie = i;
            long io = -1; const double tol = S.tick * 0.5;
            if (ie >= 0) for (long j = ie; j >= 0 && j >= ie - 400 && io < 0; --j) { const lqp::Bar& b = S.B[(size_t)j]; if (d > 0 ? std::fabs(b.l - org) <= tol : std::fabs(b.h - org) <= tol) io = j; }
            if (ie < 0 || io < 0 || io >= ie) S.pwNote = "Price Wave wave not found on this chart's bars";
            else { bpt::Tool t; t.t1 = S.T[(size_t)io]; t.p1 = org; t.t2 = te; t.p2 = ext; t.sym = S.sym;
                bool dup = false; for (size_t qi = 0; qi < S.drawn.size() && !dup; ++qi) { const bpt::Tool& q = S.drawn[qi];
                    if (std::llabs(q.t2 - t.t2) <= S.spb && std::fabs(q.p1 - t.p1) <= S.tick * 2 + 1e-12) { dup = true; pw = (int)qi; } }   // (1.6.0 review) the matching drawing is Price Wave's wave
                char nb[160]; std::snprintf(nb, sizeof nb, "%s %.10g -> %.10g%s%s", d > 0 ? "Rly" : "Cob", org, ext, dup ? " (already drawn)" : "", pbxRead ? " (LRA_PBX_: Rly / Cob / BO / BD)" : ""); S.pwNote = nb;   // (1.12.0) the source
                if (!dup) { pw = (int)T.size(); T.push_back(t); } } }
    }
    bool same = T.size() == S.tools.size(); for (size_t k = 0; same && k < T.size(); ++k) same = bpt::sameTool(T[k], S.tools[k]);
    if (!same) { S.tools = T; S.profMs = -100000; }
    S.pwIdx = pw;
}

// chart context only, behind a crash-guard file; 1st try the chart's symbol, 2nd try NULL (= this chart) - as lsWavePOC
void LiqProfile::openFeed(LQState& S) {
    if (S.dbo || S.dboDead || S.blocked || S.attempt >= 2) return;
    if (S.attempt == 1 && S.lastEventMs >= 0) return;
    const std::string guard = S.dayDir.empty() ? std::string() : S.dayDir + LQP_SEP "_opening-" + (LQP_COLUMN ? std::string("col-") : std::string()) + S.root + "-" + S.symKey + "-" + std::to_string(S.spb) + ".txt";   // (1.6.1) one per DLL
    if (S.attempt == 0 && !guard.empty()) {   // (1.6.1 review) either DLL's guard (lsLiqProfile / lsLiquidityColumn open the same feed)
        const std::string tail = S.root + "-" + S.symKey + "-" + std::to_string(S.spb) + ".txt";
        if (lqStamp(S.dayDir + LQP_SEP "_opening-" + tail) >= 0 || lqStamp(S.dayDir + LQP_SEP "_opening-col-" + tail) >= 0) { S.blocked = true; return; } }
    if (!guard.empty()) { lqMkdir(lqFlex()); lqMkdir(S.dayDir); std::ofstream g(guard.c_str(), std::ios::trunc); g << "opening DEPTH_BY_ORDER\n"; }
    try { S.dbo = new (std::nothrow) DEPTH_BY_ORDER(S.attempt == 0 && !S.sym.empty() ? S.sym.c_str() : NULL); }
    catch (...) { S.dboDead = true; }
    ++S.attempt;
    if (!guard.empty()) std::remove(guard.c_str());
}
static int lqSafeNext(cppExtension::DEPTH_BY_ORDER* d) {
#if defined(_MSC_VER)
    __try { return d->getNext() == RTX_OK ? 1 : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#else
    try { return d->getNext() == RTX_OK ? 1 : 0; } catch (...) { return -1; }
#endif
}
// (1.16.0) the opening book (LRA_BK1_, lsIRTReader 0.9.0+ on any chart of this market): taken once, in the first 15 minutes of the order feed, when it is of
// this contract and not older than 2 minutes before the feed's first event
void LiqProfile::readBook(LQState& S, long long now, long long ms) {
    if ((S.trk.bookT > 0 && (!S.smOn || S.sm.bookT > 0)) || S.bkT > 0 || S.bookFrom <= 0 || !S.tzSet || S.sym.empty() || !(S.tick > 0)) return;
    if (now - S.bookFrom > 900) { if (S.bookWhy == "waiting") S.bookWhy = "none came (it needs lsIRTReader 0.9.0+ on a chart of this market)"; return; }
    if (ms - S.bookMs < 1000 && ms >= S.bookMs) return; S.bookMs = ms;
    std::string v; if (!bb::bbGet("LRA_BK1_" + mkey::norm(S.mkt.empty() ? S.root : S.mkt), v) || v.empty()) return;
    long long raw = 0; double tk = 0; std::string sym; std::vector<lqp::BookLv> L;
    if (!lqp::parseBook(v, raw, tk, sym, L)) { S.bookWhy = "unreadable"; return; }
    if (sym != S.sym) { S.bookWhy = "of another contract (" + sym + ")"; return; }
    if (std::fabs(tk - S.tick) > S.tick * 1e-3) { S.bookWhy = "of another tick size"; return; }
    if (raw == S.bkRaw) return;                                          // tried before
    const long long t = localSec((RTDATE)raw); if (t <= 0 || t < S.lastEvT - 2 || t > now + 120) { S.bookWhy = "an older one (" + lqHm(t) + ")"; return; }   // (review 2) orders after it are read already: the next one
    S.bkRaw = raw; S.bkT = t; S.bkL.swap(L);
}
// (1.16.0, review 2) the ladder takes its place among the orders: after the ones up to its own second, before the later ones
void LiqProfile::useBook(LQState& S) {
    S.trk.openingBook(S.bkT, S.bkL, S.tick, lqp::bookRule(S.mkt)); if (S.smOn) S.sm.openingBook(S.bkT, S.bkL, S.tick, lqp::bookRule(S.mkt)); S.bkT = 0; std::vector<lqp::BookLv>().swap(S.bkL);
    S.bookWhy = S.trk.bookT > 0 ? "read" : S.trk.bookRef > 0 ? "refused " + std::to_string(S.trk.bookRef) + "x: the big orders known by name are not in it" : "not a whole ladder yet";
}
// ---- (1.18.0) THE LADDER ---------------------------------------------------------------------------------------------------------------
static int lqSafeAvail(cppExtension::MARKET_DEPTH* d, int* maxLv) {   // no object with a destructor in these frames (MSVC C2712)
#if defined(_MSC_VER)
    __try { const int a = d->available() ? 1 : 0; *maxLv = d->maxLevels; return a; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#else
    try { const int a = d->available() ? 1 : 0; *maxLv = d->maxLevels; return a; } catch (...) { return -1; }
#endif
}
static int lqSafeLevel(cppExtension::MARKET_DEPTH* d, unsigned k, DEPTH_LEVEL* out) {
#if defined(_MSC_VER)
    __try { *out = (*d)[k]; return 1; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#else
    try { *out = (*d)[k]; return 1; } catch (...) { return -1; }
#endif
}
static const long long LAD_WAIT_MS = 120000, LAD_READ_MS = 5000, LAD_LOCK_MS = 20000;
// this chart stops posting the market's ladder; the MARKET_DEPTH itself is left alone, never deleted
void LiqProfile::dropLadder(LQState& S) {
    if (S.mdMine && !S.mkt.empty()) { const std::string k = ladKey(S, "LRA_BKO_"); std::string v; if (bb::bbGet(k, v) && v.rfind('|') != std::string::npos && v.substr(0, v.rfind('|')) == lqOwnerTag((const void*)&S)) bb::bbSet(k, std::string()); }
    S.md = nullptr; S.mdMine = S.mdDead = false; S.mdMs = -100000; S.noLadMs = -1; S.mdRaw = 0; S.mdNote = "not needed"; }
// no lsIRTReader posts this market's ladder (Nasdaq): one chart opens the book itself - from calc only, behind a guard file, one MARKET_DEPTH kept for good - and posts it as the reader does
void LiqProfile::ownLadder(LQState& S, long long ms) {
    if (S.mdDead || S.dayDir.empty()) return;
    if (ms - S.mdMs < LAD_READ_MS && ms >= S.mdMs) return; S.mdMs = ms;
    if (!S.mdGuard.empty() && (std::remove(S.mdGuard.c_str()) == 0 || lqStamp(S.mdGuard) < 0)) S.mdGuard.clear();   // it was locked when the book opened
    std::string v; long long raw = 0; if (bb::bbGet(ladKey(S, "LRA_BK1_"), v) && v.compare(0, 2, "1|") == 0) raw = std::strtoll(v.c_str() + 2, nullptr, 10);
    const long long t = raw > 0 ? localSec((RTDATE)raw) : 0; const bool others = raw > 0 && raw != S.mdRaw && t > 0 && std::llabs(chartNow(S) - t) <= 30 && v.find("|" + S.sym + "|") != std::string::npos;
    if (others) { S.noLadMs = -1; if (S.md) S.mdNote = "a reader posts it"; return; }
    if (S.noLadMs < 0) S.noLadMs = ms;
    if (!S.md && (ms - S.noLadMs < LAD_WAIT_MS || ms - S.lastEventMs > 30000)) return;   // (review) only while orders come in: a closed market needs none
    {   const std::string k = ladKey(S, "LRA_BKO_"), tag = lqOwnerTag((const void*)&S); std::string w; long long at = -1;   // one chart a market
        if (bb::bbGet(k, w) && w.rfind('|') != std::string::npos && w.substr(0, w.rfind('|')) != tag && bb::num(w.substr(w.rfind('|') + 1), at) && ms >= at && ms - at <= LAD_LOCK_MS) { S.mdNote = "another chart reads it"; return; }
        bb::bbSet(k, tag + "|" + std::to_string(ms)); S.mdMine = true; }
    if (!S.md) {
        const std::string guard = S.dayDir + LQP_SEP "_opening-ladder-" + S.mkt + ".txt"; const long long st = lqStamp(guard);
        struct stat gs; const bool old = st >= 0 && stat(guard.c_str(), &gs) == 0 && std::time(nullptr) - gs.st_mtime > 12 * 3600;   // one stop of IRT does not end it for good: tried again on another day
        if (st >= 0 && !old) { S.mdDead = true; S.mdNote = "not opened: Investor/RT closed while opening it (delete LiqProfile\\_opening-ladder-" + S.mkt + ".txt to try again)"; return; }
        lqMkdir(lqFlex()); lqMkdir(S.dayDir); { std::ofstream g(guard.c_str(), std::ios::trunc); g << "opening MARKET_DEPTH " << S.sym << "\n"; }
        try { S.md = new (std::nothrow) MARKET_DEPTH(S.sym.c_str()); } catch (...) { S.mdDead = true; }
        if (std::remove(guard.c_str()) != 0) S.mdGuard = guard; if (!S.md) { S.mdDead = true; S.mdNote = "fault opening it"; return; } S.mdNote = "opened"; return; }   // read from the next pass on
    int ml = 0; const int a = lqSafeAvail(S.md, &ml); if (a < 0) { S.mdDead = true; S.mdNote = "fault: stopped for this run"; return; } if (!a || ml <= 0) { S.mdNote = "IRT gives none yet"; return; }
    std::vector<double> d; d.reserve((size_t)std::min(ml, 200) * 4);
    for (int k = 0; k < ml && k < 200; ++k) { DEPTH_LEVEL L; std::memset(&L, 0, sizeof L); if (lqSafeLevel(S.md, (unsigned)k, &L) < 0) { S.mdDead = true; S.mdNote = "fault: stopped for this run"; return; } d.push_back(L.bid); d.push_back(L.bidsize); d.push_back(L.ask); d.push_back(L.asksize); }
    const long long cd = (long long)currentDate(); if (cd <= 0 || cd == S.mdRaw) return;
    std::string why, left; std::vector<double> w; const bool whole = irl::domValid(d, S.tick, why); if (!whole && !irl::domSorted(d, S.tick, S.evBid, S.evAsk, w, why, &left)) { S.mdNote = "not usable: " + why; return; }
    bb::bbSet(ladKey(S, "LRA_BK2_"), irl::bookGone(cd, left)); bb::bbSet(ladKey(S, "LRA_BK1_"), irl::bookPost(cd, S.tick, S.sym, whole ? d : w)); S.mdRaw = cd; ++S.mdPosts; S.mdNote = "read by this chart";
}
// every 15 s near price, once a minute everywhere: the big orders counted at each price against the ladder (lqp::Tracker::ladderCheck). Only when every order event up to now is in, never in a call that already took over 6 ms (put off 15 s at most)
void LiqProfile::ladder(LQState& S, long long now, long long t0, bool cap) {
    if (cap || S.dboDead || !S.tzSet || S.sym.empty() || !(S.tick > 0) || S.B.empty() || S.lastEventMs < 0) return;
    const long long ms = lqMs(); const bool slow = ms - t0 > 6;
    if (!slow) ownLadder(S, ms);
    if (S.trk.lad.off) { S.ladWhy = S.trk.lad.why; return; }
    if (ms - S.ladMs < lqp::LAD_NEAR_S * 1000 && ms >= S.ladMs) return;
    if (ms - S.ladTryMs < 1000 && ms >= S.ladTryMs) return; S.ladTryMs = ms;
    if (S.trk.bookT <= 0 && S.bookFrom > 0 && now - S.bookFrom <= 900) return;                       // the opening book first
    if (slow && ms - S.ladMs < 2 * lqp::LAD_NEAR_S * 1000) { ++S.ladLate; return; }
    const auto c0 = std::chrono::steady_clock::now();
    std::string v, g; if (!bb::bbGet(ladKey(S, "LRA_BK1_"), v) || v.empty()) { S.ladWhy = "none on the board"; return; }
    long long raw = 0; double tk = 0; std::string sym; std::vector<lqp::BookLv> L; if (!lqp::parseBook(v, raw, tk, sym, L)) { S.ladWhy = "unreadable"; return; }
    if (raw == S.ladRaw) { S.ladWhy = "no new one"; return; }
    if (sym != S.sym || std::fabs(tk - S.tick) > S.tick * 1e-3) { S.ladWhy = "of another contract (" + sym + ")"; return; }
    const long long t = localSec((RTDATE)raw); if (t <= 0 || t > now + 5 || now - t > lqp::LAD_OLD_S) { S.ladWhy = "an old one (" + lqHm(t) + ")"; return; }
    std::set<std::pair<int, long long> > gone; const bool known = bb::bbGet(ladKey(S, "LRA_BK2_"), g) && lqp::parseGone(g, raw, S.tick, gone);
    const bool all = ms - S.ladAllMs >= lqp::LAD_ALL_S * 1000 || ms < S.ladAllMs;
    S.ladRaw = raw; const int r = S.trk.ladderCheck(t, L, known ? &gone : nullptr, S.tick, S.B.back().c, !all);
    if (r >= 0) { S.ladMs = ms; if (all) S.ladAllMs = ms; if (r > 0) S.profMs = -100000; }        // ended ones leave the rows at once
    if (S.smOn) S.sm.ladderCheck(t, L, known ? &gone : nullptr, S.tick, S.B.back().c, !all);
    S.ladWhy = S.trk.lad.why; S.ladUs = std::max(S.ladUs, (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - c0).count());
}
#if LQP_CLOCK
// (1.18.0) the 250 ms clock: only a feed opened with the chart's symbol, only after the chart's own read got events; it reads into a queue, the chart's calc takes it from there
void LiqProfile::clockStart(LQState& S) {
    if (S.clockTried || S.lastEventMs < 0 || S.attempt != 1 || !S.dbo || S.sym.empty()) return; S.clockTried = true;
    int id = 61000 + (int)(((unsigned long long)(size_t)&S >> 4) % 900000); while (lqClocks().count(id)) ++id;
    if (createTimer(id, 250) == RTX_OK) { S.clockId = id; lqClocks()[id] = &S; } }
void LiqProfile::clockRead(LQState& S) {
    if (S.clockOff || S.dboDead || !S.dbo) return; const long long t0 = lqMs(); ++S.clockTicks;
    for (int n = 0; n < 50000; ++n) { if ((n & 1023) == 1023 && lqMs() - t0 > 20) break;
        const int r = lqSafeNext(S.dbo); if (r < 0) { S.clockOff = true; break; } if (r == 0) break; ++S.clockEv;
        if (S.cq.size() - S.cqHead < 400000) S.cq.push_back(S.dbo->dbo); else ++S.clockDrop; }
    S.cqPeak = std::max(S.cqPeak, S.cq.size() - S.cqHead); }
#endif
// every order event into the big-order tracker (<= 5,000 events / ~8 ms per call, the rest next call)
void LiqProfile::drainFeed(LQState& S) {
    openFeed(S);
    if (!S.dbo || S.dboDead) return;
    const long long t0 = lqMs(); int n = 0; bool cap = false;
    if (S.readMs >= 0 && t0 > S.readMs) S.readGap = std::max(S.readGap, t0 - S.readMs); S.readMs = t0;   // (1.18.0) the longest pause between two reads
    long long maxStamp = 0;
    readBook(S, chartNow(S), t0);   // (1.16.0) once per feed (and after every feed gap): what rested before IRT opened
    try {
        while (true) {
#if LQP_CLOCK
            if (n >= 40000 || ((n & 511) == 511 && lqMs() - t0 > 25)) { cap = true; break; }
            const bool fromQ = S.cqHead < S.cq.size();   // (1.18.0) what the clock read comes first, in order
            if (!fromQ) { const int r = lqSafeNext(S.dbo); if (r < 0) { S.dboDead = true; break; } if (r == 0) break; }
            ++n; ++S.dboEvents;
            const DEPTH_ORDER o = fromQ ? S.cq[S.cqHead++] : S.dbo->dbo;
#else
            if (n >= 5000) { cap = true; break; }
            if ((n & 511) == 511 && lqMs() - t0 > 8) { cap = true; break; }
            { const int r = lqSafeNext(S.dbo); if (r < 0) { S.dboDead = true; break; } if (r == 0) break; }
            ++n; ++S.dboEvents;
            const DEPTH_ORDER& o = S.dbo->dbo;
#endif
            if (o.bid > 0 && o.ask > o.bid) { S.evBid = o.bid; S.evAsk = o.ask; }   // (1.18.0) the best prices as of the last order (the own ladder's order)
            // (review #4 / #5) IRT's stamp on the bars' own clock (converted once per distinct stamp), checked against the chart-time estimate
            const double tsRaw = (double)o.timestamp; long long ts = 0;
            if (tsRaw == S.lastTsRaw) ts = S.lastTsSec; else { ts = localSec(o.timestamp); S.lastTsRaw = tsRaw; S.lastTsSec = ts; }
            if (ts > maxStamp) maxStamp = ts;
            lqp::Ev e; e.action = o.action <= 3 ? (int)o.action : 99; e.side = o.buySell == 1 ? 1 : o.buySell == 0 ? 0 : -1;
            const double px = (double)o.price; e.px = (std::isfinite(px) && S.tick > 0) ? (double)std::llround(px / S.tick) * S.tick : px;   // snap to the tick grid (float prices)
            e.size = (long long)o.size; e.id = (long long)o.orderID;
            { const double pp = (double)o.previousPrice; e.from = (std::isfinite(pp) && pp > 0 && S.tick > 0) ? (double)std::llround(pp / S.tick) * S.tick : 0; }   // (1.16.0) a moved order's old price
            e.t = S.tzSet ? lqp::eventTime(ts, chartNow(S), S.lastEvT) : std::max(S.lastEvT, ts > 0 ? ts : chartNow(S));
            // (1.4.0, review M3) a gap on the EXCHANGE clock = the feed was dark (a hidden chart's queued events are not a gap): what rested is
            // kept unconfirmed, and the dark minutes are not covered (no letter is made up over them)
            if (S.lastEvT > 0 && e.t - S.lastEvT > lqp::GAP_S) { S.trk.suspendAll(S.lastEvT, e.t); if (S.smOn) S.sm.suspendAll(S.lastEvT, e.t); ++S.gaps; S.bookFrom = e.t; S.bookWhy = "waiting"; S.tc.clear(); S.tcPx = S.tcLo = S.tcHi = NAN; }
            S.lastEvT = e.t;
            { const long long m = e.t / 60; if (m != S.lastHeart) { S.lastHeart = m; S.heart.insert(m); char b[32]; std::snprintf(b, sizeof b, "H|%lld", m * 60); S.buf.push_back(b); } }   // (1.4.0) coverage = minutes with an order event
            if (S.bkT > 0 && e.t > S.bkT) useBook(S);
#if LQP_COLUMN
            if (S.spb == 180 && S.pfOn) { S.tc.onEvent(e, S.trk, S.tick, S.tcPx, S.tcAtr); if (e.action == lqp::FILL && std::isfinite(e.px) && e.px > 0) { S.tcPx = e.px; S.tcLo = std::isfinite(S.tcLo) ? std::min(S.tcLo, e.px) : e.px; S.tcHi = std::isfinite(S.tcHi) ? std::max(S.tcHi, e.px) : e.px; } }   // (1.24.0) before the tracker takes it
#endif
            S.trk.onEvent(e);
            if (S.smOn) S.sm.onEvent(e);
        }
    } catch (...) { S.dboDead = true; }
    if (cap) ++S.backlog;
    S.capNow = cap;
#if LQP_COLUMN
    if (S.spb == 180) profileParm(S);   // (1.25.0)
    if (n > 0) touchStep(S, false);   // (1.24.0)
#endif
    if (n > 0) { S.readMax = std::max(S.readMax, n); S.readSum += n; ++S.reads; }
#if LQP_CLOCK
    if (S.cqHead >= S.cq.size()) { S.cq.clear(); S.cqHead = 0; } else if (S.cqHead > 65536) { S.cq.erase(S.cq.begin(), S.cq.begin() + (std::ptrdiff_t)S.cqHead); S.cqHead = 0; }
    clockStart(S);
#endif
    // the chart clock vs the PC clock (whole half hours): set from the newest stamps, so an IRT time zone other than Windows' still lines up
    if (n > 0 && maxStamp > 0) { const long long d = maxStamp - lqNowLocal(); const long long off = (long long)std::llround((double)d / 1800.0) * 1800;
        if (off >= -14 * 3600 && off <= 14 * 3600) { S.tzOff = off; S.tzSet = true; } }
    if (n > 0) { S.lastEventMs = t0; if (S.firstEvent == 0) S.firstEvent = S.lastEvT; if (S.bookFrom == 0) S.bookFrom = S.lastEvT; }
    const long long now = chartNow(S);
    if (S.bkT > 0 && !cap && !S.dboDead) useBook(S);
    // (review #3) the forming candle traded through a tracked order's price: it cannot still be resting there - (1.4.0) it is ENDED, never booked
    // as filled (the exchange replay: 1.3.5 invented 2.4x the real fills); an order placed inside the candle counts only past the candle's range
    // when it was first seen; never while events are still unread
    if (!S.B.empty() && S.tick > 0) { const size_t nb = S.B.size(); const long long be = S.B[nb - 1].t, bs = nb > 1 ? S.B[nb - 2].t : be - (S.spb > 0 ? S.spb : 180);
        S.trk.tradedThrough(be, bs, S.B.back().l + S.tick * 0.5, S.B.back().h - S.tick * 0.5, now, cap);
        if (S.smOn) S.sm.tradedThrough(be, bs, S.B.back().l + S.tick * 0.5, S.B.back().h - S.tick * 0.5, now, cap); }
    if (t0 - S.staleMs > 60000 || t0 < S.staleMs) { S.staleMs = t0; S.trk.dropStale(now); if (S.smOn) S.sm.dropStale(now); }
    if (S.smOn) { S.sm.pulls.clear(); S.sm.gones.clear(); S.sm.out.clear(); }   // not used for the smaller orders
    try { ladder(S, now, t0, cap); } catch (...) { S.ladWhy = S.trk.lad.why = "fault"; S.trk.lad.off = true; }   // (1.18.0)
    for (std::string& l : S.trk.out) S.buf.push_back(l);
    S.trk.out.clear();
    if (S.heart.size() > 20000) S.heart.erase(S.heart.begin());
}

void LiqProfile::flush(LQState& S, bool force) {
    const long long ms = lqMs(); if (!force && ms - S.flushMs < 5000 && ms >= S.flushMs) return; S.flushMs = ms;
    if (S.dayDir.empty()) { S.buf.clear(); return; }
    const long long now = chartNow(S); const std::string ymd = lqYmd(now);
    if (ymd != S.dayYmd) { release(S); S.dayYmd = ymd; S.dayPath = dayFile(S, now); S.writer = lqTakeLock(S.dayPath, (const void*)&S, ms); }   // the day roll: the first chart to roll writes (as 1.6.0)
    else if (S.writer) S.writer = lqTakeLock(S.dayPath, (const void*)&S, ms);   // (1.6.1) refreshed; refused only when another chart started while this one was stalled 20 s+ -> it stops writing
    // (1.6.1 review) a reader NEVER takes over mid-session: the writer's open orders and its last 5 s are not in the reader's file lines, so a
    // hand-over would write pieces twice (no order id on S| lines) or lose them - as 1.6.0, the second tracker keeps its own memory only
    if (S.buf.empty() || !S.writer) { if (!S.writer || S.buf.size() > 200000) S.buf.clear(); return; }
    lqMkdir(lqFlex()); lqMkdir(S.dayDir);
    FILE* f = std::fopen(S.dayPath.c_str(), "ab"); if (!f) { ++S.writeFails; if (S.buf.size() > 200000) S.buf.clear(); return; }
    std::string all; if (S.vPath != S.dayPath) all = std::string("V|") + LQP_VERSION + "|" + std::to_string(now) + "\r\n";   // (1.4.0) which version wrote what follows
    for (const std::string& l : S.buf) { all += l; all += "\r\n"; }
    const bool ok = std::fwrite(all.data(), 1, all.size(), f) == all.size() && std::fflush(f) == 0; std::fclose(f);
    if (ok) { S.buf.clear(); S.vPath = S.dayPath; } else { ++S.writeFails; if (S.buf.size() > 200000) S.buf.clear(); }
}

// (review #6) at most once every 2 s, whatever changed; the pieces are sorted so each build skips everything that ended before its window
// (1.3.0) the trace of every shown box (1.5x+): support = bids (a Rly's pullback, a Cob's targets)
static std::string lqLatchKey(const bpt::Tool& t, bool tgt, int i) { char b[160]; std::snprintf(b, sizeof b, "%lld|%.10g|%lld|%.10g|%c%d", t.t1, t.p1, t.t2, t.p2, tgt ? 'T' : 'P', i); return b; }
// (1.4.0) the latches are decided and re-checked in the logic header (tested): a letter only once the feed has been read past the deciding candle,
// taken vs pulled lots counted, '?' when the feed was dark over the test
static lqp::LatchIn lqIn(const LQState& S, long long now) { lqp::LatchIn in; in.B = &S.B; in.F = &S.trk.fills; in.Q = &S.trk.pulls; in.heart = &S.heart;
    in.now = now; in.readT = S.lastEvT; in.spb = S.spb > 0 ? S.spb : 180; in.capped = S.capNow; in.keepTgtBreaks = LQP_COLUMN != 0; return in; }   // (1.7.0) the column keeps a target the run went through (its letter)
void LiqProfile::recheck(LQState& S, long long now) { lqp::recheckLatches(S.latch, lqIn(S, now)); }
void LiqProfile::traces(LQState& S, size_t k, long long now) {
    const lqp::Profile& P = S.prof[k]; const lqp::Targets& G = S.tgt[k];
    S.pbT[k].assign((size_t)lqp::BOXES, lqp::Trace()); S.tgT[k].assign((size_t)lqp::TGT_BOXES, lqp::Trace());
    const lqp::LatchIn in = lqIn(S, now);
    auto one = [&](bool tgt, int i, double lo, double hi, double ratio, bool sup, long long w0, int dir, bool force) -> lqp::Trace {
        lqp::Trace t = lqp::latchOne(S.latch, S.latchSeq, lqLatchKey(S.tools[k], tgt, i), tgt, lo, hi, ratio, sup, w0, dir, in, force);
        if (t.st) t.bar = bpt::barAtOrBefore(S.T, t.tBar);
        return t; };
    // (1.9.1) a box is judged from when its first big order started counting - a crossing before its liquidity existed is no test of it
    if (P.ok) for (int i = 0; i <= lqp::ZONE_TOP; ++i) S.pbT[k][(size_t)i] = one(false, i, P.boxLo(i), P.boxHi(i), P.ratio[i], P.dir > 0, std::max(P.w0, P.first[i]), P.dir, i == P.big);
    if (G.ok) for (int i = 0; i < lqp::TGT_BOXES; ++i) S.tgT[k][(size_t)i] = one(true, i, G.boxLo(i), G.boxHi(i), G.ratio[i], G.dir < 0, std::max(G.w0, G.first[i]), G.dir, i == G.big);   // (1.9.0) the biggest box latched under 1.5x too
}

void LiqProfile::profiles(LQState& S, long long now) {
    const long long ms = lqMs(); if (ms - S.profMs < 2000 && ms >= S.profMs) return; S.profMs = ms;
    S.trk.sortSegs();
    { auto byT = [](const lqp::Fill& a, const lqp::Fill& b) { return a.t < b.t; };   // (review #8) judge() needs the fills in time order
      if (!std::is_sorted(S.trk.fills.begin(), S.trk.fills.end(), byT)) std::stable_sort(S.trk.fills.begin(), S.trk.fills.end(), byT);
      if (!std::is_sorted(S.trk.pulls.begin(), S.trk.pulls.end(), byT)) std::stable_sort(S.trk.pulls.begin(), S.trk.pulls.end(), byT); }   // (1.4.0) pullsIn() too
    { const std::string ses = std::to_string((now + 7 * 3600) / 86400); if (S.latchDay != ses) { S.latch.clear(); S.latchDay = ses; } }   // (1.3.2) one futures session (rolls at 17:00 CT); (review L5) also with no tools on the chart
    recheck(S, now);                                  // (1.3.5) after the sort: it counts the fills of the break
    S.prof.assign(S.tools.size(), lqp::Profile()); S.tgt.assign(S.tools.size(), lqp::Targets());
    S.pbT.assign(S.tools.size(), std::vector<lqp::Trace>()); S.tgT.assign(S.tools.size(), std::vector<lqp::Trace>());
    const int kPub = S.pwIdx >= 0 ? S.pwIdx : (int)S.tools.size() - 1;   // (1.6.0) the wave the Levels Read and the column get
    S.kPub = kPub;
    for (size_t k = 0; k < S.tools.size(); ++k) { const bpt::Tool& t = S.tools[k];
        if (!t.sym.empty() && !S.sym.empty() && t.sym != S.sym) continue;     // another contract (lsBlockProfile rolls it)
        S.prof[k] = lqp::build(S.trk, t.p1, t.t1, t.p2, t.t2, S.B, now, S.heart, (int)k == kPub);
        S.tgt[k] = lqp::buildTargets(S.trk, t.p1, t.t1, t.p2, t.t2, S.B, now);   // (1.1.0)
        traces(S, k, now); }
    // (1.2.2) the current wave for the Levels Read (LRA_PFP_): Price Wave's Rly / Cob, else the latest drawing; boxes at 1.5x+ only
    if (!S.sym.empty()) { pfb::Wave w; const int k = kPub;
        if (k >= 0 && (size_t)k < S.prof.size() && S.prof[(size_t)k].ok) { const lqp::Profile& P = S.prof[(size_t)k]; const lqp::Targets& G = S.tgt[(size_t)k];
            w.dir = P.dir; w.org = S.tools[(size_t)k].p1; w.ext = S.tools[(size_t)k].p2; w.frozen = P.frozen; w.cover = P.cover;
            for (int i = 0; i <= lqp::ZONE_TOP; ++i) { const lqp::Trace& tr = S.pbT[(size_t)k][(size_t)i]; if (tr.st == '?' || (tr.st ? tr.ratio : P.ratio[i]) < lqp::SHOW_X) continue;   // (1.9.0 review M5) 1.5x+ only (a forced biggest box under 1.5x stays out)
                pfb::Box b; b.lo = P.boxLo(i); b.hi = P.boxHi(i); b.ratio = P.ratio[i]; b.filled = P.filled[i]; b.gold = i == P.lpoc; if (tr.st) { b.st = tr.st; b.filled = tr.filled; b.ratio = tr.ratio; b.gold = false; } w.pb.push_back(b); }
            if (G.ok) for (int i = 0; i < lqp::TGT_BOXES; ++i) { const lqp::Trace& tr = S.tgT[(size_t)k][(size_t)i]; if (tr.st == '?' || (tr.st ? tr.ratio : G.ratio[i]) < lqp::SHOW_X) continue;
                pfb::Box b; b.lo = G.boxLo(i); b.hi = G.boxHi(i); b.ratio = G.ratio[i]; b.filled = G.filled[i]; b.gold = i == G.top; b.ext = lqp::Targets::extOf(i); if (tr.st) { b.st = tr.st; b.filled = tr.filled; b.ratio = tr.ratio; b.gold = false; } w.tg.push_back(b); } }
        bb::bbSet(bb::key("LRA_PFP_", S.sym, S.spb, S.chart), pfb::encWave(ms, w));
        // (1.6.0) the same wave for lsLiquidityColumn (LRA_LCD_): every zone box's lots x seconds and its busiest price at / below the 50%
        static_assert(lqc::ZONE == lqp::ZONE_TOP + 1 && lqc::BOXES == lqp::BOXES, "the column's boxes are lsLiqProfile's");
        std::string cv;
        if (k >= 0 && (size_t)k < S.prof.size() && S.prof[(size_t)k].ok) { const lqp::Profile& P = S.prof[(size_t)k]; lqc::Col c;
            c.dir = P.dir; c.org = S.tools[(size_t)k].p1; c.ext = S.tools[(size_t)k].p2; c.t2 = S.tools[(size_t)k].t2; c.frozen = P.frozen;
            c.cover = std::max(0.0, std::min(1.0, P.cover)); c.minBox = S.trk.boxMinOver(P.w0, P.w1); c.norm = P.norm;
            for (int i = 0; i < lqc::ZONE; ++i) { c.ls[i] = P.lots[i]; c.bp[i] = P.bestPx[i]; c.bl[i] = P.bestLots[i];
                if ((size_t)k < S.pbT.size() && (size_t)i < S.pbT[(size_t)k].size()) { const lqp::Trace& tr = S.pbT[(size_t)k][(size_t)i];   // (1.6.0 review) the decided traces as drawn
                    if (tr.st && lqc::letterOk((int)(unsigned char)tr.st)) { c.st[i] = tr.st; c.tr[i] = std::isfinite(tr.ratio) && tr.ratio > 0 ? tr.ratio : 0; c.fl[i] = std::max(0LL, tr.filled); c.pl[i] = std::max(0LL, tr.pulled); } } }
            if (c.t2 > 0 && c.org != c.ext) { cv = lqc::enc(ms, c); S.lcd = c; } }
        S.colOk = !cv.empty(); if (S.colOk) { S.col = S.lcd; S.view = lqc::view(S.col); }   // (1.6.1) the column draws exactly this
#if LQP_COLUMN
        if (S.colOk && S.spb < lqp::HTF_SPB) {   // (1.15.0) the 3-minute chart's LPoc = the LPoc lines' rule: the most big orders resting, 50% to the origin
            const lqn::Lp1 L = lpAt1(S, S.col.dir, S.col.org, S.col.ext, S.B.empty() ? now : std::min(now, S.B.back().t));   /* (review) a shut market: as its last candle closed */ lqc::View& w = S.view; w.lpoc0 = NAN; w.fallback = false; w.first = -1; w.lpoc = L.px > 0 ? L.px : NAN;
            w.lbox = L.px > 0 ? std::max(0, std::min(lqc::ZONE - 1, lqp::boxOf(L.px, S.col.org, S.col.dir, std::fabs(S.col.ext - S.col.org) / lqc::BOXES))) : -1; S.lpLots = L.lots; }
#endif
#if !LQP_COLUMN
        S.lcdOk = !cv.empty(); bb::bbSet(bb::key("LRA_LCD_", S.sym, S.spb, S.chart), cv);
#endif
    }
    { const std::string fx = lqFlex(); if (!fx.empty()) S.lv = nl::levels(S.lvc, fx + LQP_SEP, S.mkt, S.sym, ms, (long long)std::time(nullptr)); }   // (1.1.0) cached, re-read at most every 5 s
}

// colours (0x00RRGGBB): the violet faded toward the dark chart ground (IRT has no alpha; drawn behind the candles), gold LPoc, grey line
static const COLOR C_VIOLET_T = 0x006A55B8, C_VIOLET_EDGE = 0x007A68C8;   // (1.3.4) the see-through fill (IRT's translucent blend) and its edge
static const COLOR C_VIOLET = 0x00413766, C_GOLD = 0x00FACC15, C_GREYLINE = 0x006B7280, C_TEXT = 0x00E6E8EC, C_TAG = 0x009CA3AF;

// ---- (1.2.0) the LEVEL STRIP ------------------------------------------------------------------------------------------------------------
static const int LV_W = 92;          // the strip's width asked from the Limit Profile (narrower than Opt Vol / Key Levels; 16 px of it for connectors)
static const int LV_GAP = 16;        // the connector gap at the strip's right edge

void LiqProfile::loadLvParams(LQState& S) {
    const long long now = lqMs(); if (now - S.lvMs < 60000 && now >= S.lvMs) return;
    S.lvMs = now;
    const std::string fx = lqFlex(); if (fx.empty()) return;
    const std::string p = fx + LQP_SEP "LRA-LevelLiq-" + S.mkt + ".csv"; const long long st = lqStamp(p); if (st == S.lvStamp) return;
    S.lvStamp = st;
    lvq::Params P = lvq::Params(); P.boxTicks = lvq::boxTicksFor(S.mkt);
    std::string txt; if (st < 0 || !lqRead(p, txt, 16 * 1024)) { S.lvP = P; S.lvWhy = "no params file (defaults)"; return; }
    if (!lvq::parseParams(txt, S.mkt, P, S.lvWhy)) { P = lvq::Params(); P.boxTicks = lvq::boxTicksFor(S.mkt); S.lvWhy += " - defaults"; }
    S.lvP = P;
}

// (1.13.0) the big orders resting now (rested their minimum at their price, as the column's rows count them) summed per level-strip box, within
// the strip's span of the last price, for lsSessionCandles' Cob levels read: LRA_LQB_ "<ms>|<box>|<covered lo>|<covered hi>|<n>|<side 1 bids /
// 0 offers>,<box low>,<lots>,<ratio>,<pulled>,<filled>;..." (at most 400 boxes; empty = no order feed)
// (1.14.0, Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2 ADR")
// each box also carries the level rows' own numbers from the level strip (lvq 1.3.0 Result.all): ratio = the box's big orders over the last hour
// as lot-seconds / the average box of its side within the span (the ratio a level row shows), pulled = big lots cancelled there in the last 10
// min (net of the ones that came back), filled = big lots traded there in the last 30 min (or kept for the session as the retest line)
#if LQP_COLUMN
static std::string lqBookPost(const lqp::Tracker& T, const lvq::Result& R, double bs, double last, long long now, int span, long long ms) {
    if (!(bs > 0) || !std::isfinite(bs) || !std::isfinite(last) || !(last > 0) || span < 1) return std::string();
    const double lb = std::floor(last / bs + 1e-9); if (!(std::fabs(lb) < 1e15)) return std::string();
    const long long lastBox = (long long)lb;
    struct It { long long lots = 0, pulled = 0, filled = 0; double ratio = 0; };
    std::map<std::pair<int, long long>, It> M;
    for (const auto& kv : T.live) { const lqp::Open& o = kv.second;
        if (o.remnant || o.size <= 0 || !std::isfinite(o.px) || !(o.px > 0) || (o.side != 0 && o.side != 1) || o.since + (T.restAllBox ? T.restFor(o.since) : T.minRest) > now) continue;   // (review) a reloaded order (conf false) counts, as in the column's rows (restIn)
        const double bd = std::floor(o.px / bs + 1e-9); if (!(bd >= (double)(lastBox - span)) || !(bd <= (double)(lastBox + span))) continue;
        long long& v = M[std::make_pair(o.side, (long long)bd)].lots; v = std::min<long long>(v + o.size, 100000000LL); }
    if (R.ok && std::fabs(R.bs - bs) <= bs * 1e-9 && now - R.t <= 5 && now >= R.t)   // (1.14.0) the level strip's own boxes (same grid; review L7: only a build of the last 5 s)
        for (const lvq::Node& x : R.all) { if ((x.side != 0 && x.side != 1) || x.box < lastBox - span || x.box > lastBox + span) continue;
            const double r = std::isfinite(x.ratio) && x.ratio > 0 ? std::min(x.ratio, 999.0) : 0; const long long pu = std::max(0LL, std::min<long long>(x.pulled, 100000000LL)), fi = std::max(0LL, std::min<long long>(x.filled, 100000000LL));
            if (!(r > 0) && !pu && !fi) continue;
            It& v = M[std::make_pair(x.side, x.box)]; v.ratio = r; v.pulled = pu; v.filled = fi; }
    std::string items; int n = 0;
    for (const auto& kv : M) { if (n >= 400 || items.size() > 28000) break; char b[160];   // (review L10) far under the board's 32,767 limit
        std::snprintf(b, sizeof b, "%s%d,%.10g,%lld,%.4f,%lld,%lld", n ? ";" : "", kv.first.first, (double)kv.first.second * bs, kv.second.lots, kv.second.ratio, kv.second.pulled, kv.second.filled); items += b; ++n; }   // (review L4) 4 decimals: the reader rounds once, to 0.1
    char h[200]; std::snprintf(h, sizeof h, "%lld|%.10g|%.10g|%.10g|%d|", ms, bs, (double)(lastBox - span) * bs, (double)(lastBox + span + 1) * bs, n);
    return h + items; }
#endif

// the strip's width for the Limit Profile (LRA_LVW_ "<ms>|<px>"), once a second, from calc and draw (a quiet chart keeps its slot)
void LiqProfile::board(LQState& S) {
    const long long ms = lqMs(); if (ms - S.boardMs < 1000 && ms >= S.boardMs) return;
    S.boardMs = ms;
    if (S.sym.empty()) return;
    if (!S.boardSym.empty() && (S.boardSym != S.sym || S.boardSpb != S.spb || S.boardChart != S.chart)) clearBoard(S);   // the chart changed symbol / bar size
    S.boardSym = S.sym; S.boardSpb = S.spb; S.boardChart = S.chart;
#if LQP_COLUMN
    // (LiquidityColumn 1.18.0) the 3-minute chart: no slot of its own any more - the big orders resting go to the Levels column (LRA_LQR_), which draws them beside its option bars
    if (S.spb == 180) { bb::bbSet(bb::key("LRA_LCW_", S.sym, S.spb, S.chart), std::string()); restPost(S, ms); }
    else bb::bbSet(bb::key("LRA_LCW_", S.sym, S.spb, S.chart), std::to_string(ms) + "|" + std::to_string(LQC_COL_W));   // (1.6.1) the column's slot
    bb::bbSet(bb::key("LRA_LPC_", S.sym, S.spb, S.chart), S.histReady && S.lph.dir != 0 && !S.lph.h.empty() ? lqn::encLp(ms, S.lph, S.tolAtr) : std::string());   // (1.7.0) the LPoc history for Price Wave's TLpoc; (1.8.0 review) only once caught up (a half-built history could give a badge against an old value)
    bb::bbSet(bb::key("LRA_TGC_", S.sym, S.spb, S.chart), S.histReady && S.tgh.dir != 0 && !S.tgh.h.empty() ? lqn::encLp(ms, S.tgh, lqn::TLPOC_ATR_DEF) : std::string());
    if (S.spb < lqp::HTF_SPB) {   // (1.13.0) the resting big orders per box for Session Candles' Cob levels read (only while the order feed is live)
        const bool live = S.dbo && !S.dboDead && !S.blocked && S.lastEventMs >= 0; const double bs = S.lvR.bs > 0 ? S.lvR.bs : S.tick * S.lvP.boxTicks;
        const std::string bk = live ? lqBookPost(S.trk, S.lvR, bs, S.lastC, chartNow(S), S.lvP.span, ms) : std::string(); S.bookBoxes = bk.empty() ? -1 : (int)std::count(bk.begin(), bk.end(), ';') + (bk.back() == '|' ? 0 : 1);
        bb::bbSet(bb::key("LRA_LQB_", S.sym, S.spb, S.chart), bk); }   // (1.8.0) the TgPoc history for Price Wave's TgPoc badge (the LPoc record's format; its allowance field unused)
#else
    bb::bbSet(bb::key("LRA_LVW_", S.sym, S.spb, S.chart), std::to_string(ms) + "|" + std::to_string(LV_W));
    if (S.lcdOk) bb::bbSet(bb::key("LRA_LCD_", S.sym, S.spb, S.chart), lqc::enc(ms, S.lcd));
#endif   // (1.6.0) the column record stays fresh while this plugin draws (a quiet chart); a stalled plugin ages out in 30 s
}

// every 2 s: the key levels (the Levels profile's own badges when it publishes them, else the key-level files), the nodes, the read, and the
// record for the other profiles (LRA_PFQ_)
void LiqProfile::levelStrip(LQState& S, long long now) {
    const long long ms = lqMs(); if (ms - S.pfqMs < 2000 && ms >= S.pfqMs) return;
    S.pfqMs = ms;
    std::vector<pfb::Level> L; std::string v;
    if (!S.sym.empty() && bb::bbGet(bb::key("LRA_PFL_", S.sym, S.spb, S.chart), v) && pfb::decLevels(v, -1, L) && !L.empty()) S.lvSrc = "Levels profile badges";
    else {
        L.clear();
        for (const nl::Level& x : S.lv) { const std::string k = lqp::keyNames(x.name); if (k.empty() || !std::isfinite(x.px)) continue;
            pfb::Level q; q.name = k.substr(0, k.find(' ')); q.px = x.px; L.push_back(q); }
        S.lvSrc = L.empty() ? "no key levels" : "key-level files (no Limit Profile badges)";
    }
    S.lvLevels = L;
    { std::string ov; S.lvOpts.clear(); if (!S.sym.empty() && bb::bbGet(bb::key("LRA_PFO_", S.sym, S.spb, S.chart), ov)) { if (!pfb::decOpts(ov, -1, S.lvOpts)) S.lvOpts.clear(); } }
    if (!(S.lastC > 0) || S.B.empty()) { S.lvR = lvq::Result(); return; }
    S.trk.sortSegs(); S.trk.pullBox = S.tick * S.lvP.boxTicks;   // (review) a re-price inside its own box is not a pull
    const long long session = (now + 7 * 3600) / 86400;   // the futures session rolls at 17:00 CT
    S.lvR = lvq::build(S.trk, S.lvLevels, S.lastC, S.tick, now, session, S.lvP, S.lvM);
    if (!S.sym.empty()) bb::bbSet(bb::key("LRA_PFQ_", S.sym, S.spb, S.chart), pfb::encLiq(ms, lvq::board(S.lvR)));
}

static void lqLine(int x0, int y0, int x1, int y1) { cppExtension::PNT a; a.h = lqC(x0); a.v = lqC(y0); a.setDrawPosition(); cppExtension::PNT b; b.h = lqC(x1); b.v = lqC(y1); b.drawLineTo(); }

void LiqProfile::renderStrip(LQState& S) {
    S.slotOk = false; S.lvDrawn = S.lvConn = 0;
    if (S.sym.empty()) return;
    RCT pane; pane.getPaneRect(false); const int T = pane.top, Bt = pane.bottom;
    std::string v; bb::Rect R;
    if (!bb::bbGet(bb::key("LRA_LVR_", S.sym, S.spb, S.chart), v) || !bb::decBanner(v, -1, R) || R.r - R.l < 60 || R.l <= (int)pane.left || R.r > (int)pane.right) return;
    S.slotOk = true; S.slot = R;
    const COLOR bg = getBackgroundColor();
    { RCT g; g.set(lqC(R.l), lqC(T), lqC(R.r), lqC(Bt)); setPen(bg, 1, P_SOLID); g.draw(0, bg, bg, DRAW_OPAQUE, PAT_SOLID); }
    setPen((COLOR)0x00334155, 1, P_SOLID); lqLine(R.l, T, R.l, Bt);
    FONT fh; fh.id = HELVETICA; fh.size = 9; fh.style = PLAIN; FONT fl = fh; fl.style = BOLD;
    setFont(fh); setTextColor(C_TAG);
    { RCT t; t.set(lqC(R.l + 4), lqC(T + 1), lqC(R.r), lqC(T + 13)); t.drawText("Liquidity", false, false); }
    // the read: 2 lines under the header (the level above price, the level below), a small red / green triangle first
    const int rTop = T + 14, rBot = rTop + 28;
    { RCT g; g.set(lqC(R.l + 2), lqC(rTop), lqC(R.r - 2), lqC(rBot)); setPen((COLOR)0x002C313D, 1, P_SOLID); g.draw(1, (COLOR)0x002C313D, (COLOR)0x001D1714, DRAW_OPAQUE, PAT_SOLID); }
    const bool noMbo = S.blocked || S.dboDead || !S.dbo || S.lastEventMs < 0;   // (review) no order data: never "no liq"
    if (noMbo) { setFont(fl); setTextColor(C_TAG); RCT t; t.set(lqC(R.l + 6), lqC(rTop + 2), lqC(R.r - 3), lqC(rTop + 14)); t.drawText(S.blocked || S.dboDead ? "no MBO (feed)" : "no MBO yet", false, false); return; }
    for (int k = 0; k < 2; ++k) {
        if (!S.lvR.readOk[k]) continue;
        const int yy = rTop + 2 + k * 13; const bool none = (k == 0 ? S.lvR.vAbove : S.lvR.vBelow) == lvq::V_NONE;
        const COLOR tri = none ? C_TAG : (k == 0 ? (COLOR)0x00EF4444 : (COLOR)0x0022C55E);
        setPen(tri, 1, P_SOLID);
        for (int r = 0; r < 5; ++r) { const int y = k == 0 ? yy + 3 + r : yy + 7 - r; lqLine(R.l + 6 - r, y, R.l + 7 + r, y); }   // up for the level above, down for the one below
        setFont(fl); setTextColor(none ? C_TAG : C_TEXT);
        RCT t; t.set(lqC(R.l + 15), lqC(yy), lqC(R.r - 3), lqC(yy + 12)); t.drawText(S.lvR.read[k].c_str(), false, false);
    }
    if (!S.lvR.ok || S.lvR.groups.empty()) return;
    const int NE = R.r - LV_GAP, room = NE - (R.l + 4); if (room < 20) return;
    double mx = 0; for (const lvq::Group& g : S.lvR.groups) mx = std::max(mx, g.ratio);
    if (!(mx > 0)) return;
    auto Y = [this](double px) { return (int)getVerticalDrawPosition((float)px); };
    std::vector<pfb::Level> rowsNow; { std::string pv; if (bb::bbGet(bb::key("LRA_PFL_", S.sym, S.spb, S.chart), pv) && !pfb::decLevels(pv, -1, rowsNow)) rowsNow.clear(); }   // (review) this draw's badge rows (after a rescale)
    std::vector<std::pair<int, int> > labels;   // label rows already used (never two labels on top of each other)
    for (const lvq::Group& g : S.lvR.groups) {
        int y0 = std::min(Y(g.hi), Y(g.lo)) + 1, y1 = std::max(Y(g.hi), Y(g.lo)) - 1; if (y1 < y0) y1 = y0;
        if (y1 < rBot + 2 || y0 > Bt - 1) continue;          // above the read box / below the pane: not drawn
        y0 = std::max(y0, rBot + 2); y1 = std::min(y1, Bt - 1);
        const int len = std::max(6, (int)std::lround(room * g.ratio / mx)), x0 = NE - len;
        RCT r; r.set(lqC(x0), lqC(y0), lqC(NE), lqC(y1 + 1));
        if (g.st == lvq::FILLED) { setPen((COLOR)0x00A78BFA, 1, P_SOLID); r.draw(1, (COLOR)0x00A78BFA, (COLOR)0x00A78BFA, DRAW_OPAQUE, PAT_HOLLOW); }
        else { const COLOR c = g.st == lvq::PULLED ? (COLOR)0x00555A66 : (COLOR)0x007A68C8; setPen(c, 1, P_SOLID); r.draw(0, c, c, DRAW_OPAQUE, PAT_SOLID); }   // (1.2.1) brighter: the strip has its own ground, nothing behind it
        if (g.top) { setPen(C_GOLD, 1, P_SOLID); r.draw(1, C_GOLD, C_GOLD, DRAW_OPAQUE, PAT_HOLLOW); }
        ++S.lvDrawn;
        // the connector to its level's badge (the Levels profile's row when it published it, else the level's price)
        if (g.lvl >= 0 && (size_t)g.lvl < S.lvR.levels.size()) {
            const pfb::Level& lv = S.lvR.levels[(size_t)g.lvl];
            int ly = Y(lv.px); for (const pfb::Level& q : rowsNow) if (q.name == lv.name && std::fabs(q.px - lv.px) < S.tick * 0.5 && q.y >= 0) { ly = q.y; break; }
            const int ym = (y0 + y1) / 2;
            if (ly > T && ly < Bt) {
                setPen((COLOR)0x00776BA8, 1, P_SOLID); lqLine(NE, ym, NE + 8, ym); lqLine(NE + 8, ym, NE + 8, ly); lqLine(NE + 8, ly, R.r + 3, ly);
                RCT d; d.set(lqC(R.r + 2), lqC(ly - 1), lqC(R.r + 5), lqC(ly + 2)); d.draw(0, (COLOR)0x00A78BFA, (COLOR)0x00A78BFA, DRAW_OPAQUE, PAT_SOLID); ++S.lvConn;
            }
        }
        // the label: the state first, offers on top of the node, bids below it, right-justified at the node's right edge
        char rb[16]; std::snprintf(rb, sizeof rb, "%.1fx", g.ratio);
        const std::string word = lvq::stWord(g.st);
        std::string t = (word.empty() ? std::string() : word + " ") + rb;
        if (g.filled > 0 && (g.st == lvq::FILLED || g.st == lvq::REFILLED)) { const std::string t2 = t + " " + lqp::lotsText(g.filled); setFont(fl); if (getTextWidth(t2.c_str(), -1) <= NE - R.l - 2) t = t2; }   // (1.3.0) the lots filled, when they fit   // (1.2.1) the side shows by the label's place (offers on top, bids below); "pulled offer 2.0x" did not fit the strip
        setFont(fl); const int tw = getTextWidth(t.c_str(), -1); if (tw > NE - R.l - 2) continue;
        const int ty = g.side == 0 ? y0 - 12 : y1 + 1; if (ty < rBot + 1 || ty + 11 > Bt) continue;
        bool clash = false; for (const auto& u : labels) if (ty < u.second && u.first < ty + 11) clash = true;
        if (clash) continue;
        labels.push_back(std::make_pair(ty, ty + 11));
        setTextColor(g.st == lvq::PULLED ? C_TAG : C_TEXT);
        RCT tr; tr.set(lqC(NE - tw), lqC(ty), lqC(NE), lqC(ty + 11)); tr.drawText(t.c_str(), false, false);
    }
}

void LiqProfile::status(LQState& S) {
    const long long ms = lqMs(); if (ms - S.statusMs < 30000 && ms >= S.statusMs) return; S.statusMs = ms;
    const std::string fx = lqFlex(); if (fx.empty()) return;
    std::string o = std::string(LQP_NAME) + " " + (LQP_COLUMN ? std::string(LQC_HOST_VERSION) + " (engine LiqProfile " + LQP_VERSION + ")" : std::string(LQP_VERSION)) + "\nMARKET," + S.mkt + " (" + S.root + ") " + S.sym + "," + std::to_string(S.spb) + "s\n";
    o += "MBO," + std::string(S.blocked ? "not opened (crash guard file present: delete LiqProfile\\_opening-*.txt to retry)" : S.dboDead ? "feed fault - reload the indicator"
         : !S.dbo ? "not opened" : S.lastEventMs < 0 ? "waiting for events" : "live") + ",events " + std::to_string(S.dboEvents) + ",backlog " + std::to_string(S.backlog)
         + ",silences ended " + std::to_string(S.gaps) + (S.firstEvent ? ",first event " + lqHm(S.firstEvent) : std::string()) + ",chart-PC clock " + std::to_string(S.tzOff / 60) + " min"
         + ",order ids are IRT's 32-bit ids (a rare collision can end a tracked order early)\n";
    o += "BIG_ORDERS,>= " + std::to_string(S.trk.bySession() ? S.trk.bigDay : S.trk.big) + " lots" + (S.trk.bySession() ? " day / " + std::to_string(S.trk.bigAt(17 * 3600)) + " Asia / " + std::to_string(S.trk.bigAt(2 * 3600)) + " London" : std::string()) + " counted after " + std::to_string(S.trk.minRest) + " s at a price,in a box (peak lots) after " + std::to_string(S.trk.restFor(9 * 3600)) + " s" + (S.trk.boxSAsia > 0 || S.trk.boxSLon > 0 ? " (Asia " + std::to_string(S.trk.restFor(17 * 3600)) + " s / London " + std::to_string(S.trk.restFor(2 * 3600)) + " s)" : std::string()) + "," + S.paramWhy + ",tracked now " + std::to_string(S.trk.live.size())
         + ",pieces " + std::to_string(S.trk.segs.size()) + " (loaded " + std::to_string(S.loadedSegs) + ", bad lines " + std::to_string(S.loadedBad) + ", reopened " + std::to_string(S.reopened) + "),fills " + std::to_string(S.trk.fills.size())
         + ",ended traded-through " + std::to_string(S.trk.through) + " (" + std::to_string(S.trk.throughLots) + " lots, not counted filled; unconfirmed " + std::to_string(S.trk.unconfThrough) + ")" + ",feed dark gaps " + std::to_string(S.gaps) + " (suspends " + std::to_string(S.trk.suspends) + ")" + ",late after traded-through: fills " + std::to_string(S.trk.lateFills) + " dels " + std::to_string(S.trk.lateDels) + ",1.3.5 invented fills dropped at load " + std::to_string(S.droppedInvented) + ",pulls " + std::to_string(S.trk.pulls.size()) + ",stale " + std::to_string(S.trk.stale) + ",evicted " + std::to_string(S.trk.evicted)
         + ",bad events " + std::to_string(S.trk.bad) + ",write fails " + std::to_string(S.writeFails) + "\n";
    o += "OPEN_BOOK," + S.bookWhy + (S.trk.bookT > 0 ? " " + lqHm(S.trk.bookT) + "," + std::to_string(S.trk.bookLevels) + " prices,typical bid " + std::to_string((long long)S.trk.bookTyp[1]) + " / offer " + std::to_string((long long)S.trk.bookTyp[0]) + " lots,stacks kept " + std::to_string(S.trk.bookStacks) + " now " + std::to_string(S.trk.stacksNow())
         + " (ended " + std::to_string(S.trk.stackEnds) + "),saved orders still there " + std::to_string(S.trk.bookConf) + " / gone " + std::to_string(S.trk.bookGone) : std::string()) + "\n";   // (1.16.0)
    {   const lqp::LadStat& q = S.trk.lad; char b[640];   // (1.18.0)
        std::snprintf(b, sizeof b, "LADDER,%s,looks %lld (not used %lld),last %s %d prices,really there %d of %d now,%d%% of %lld since the start,ended %lld orders (%lld lots) + %lld stacks cut,heard of again %lld (wrong %lld),slowest %lld us,put off %lld,own book: ", S.ladWhy.c_str(), q.looks, q.refused, q.lastT > 0 ? lqHm(q.lastT).c_str() : "-", (int)q.prices, q.there, q.seen,
            q.sumSeen > 0 ? (int)std::llround(100.0 * (double)q.sumThere / (double)q.sumSeen) : 0, q.sumSeen, q.ended, q.lots, q.stacksCut, q.back, q.wrong, S.ladUs, S.ladLate);
        o += b + S.mdNote + (S.mdPosts > 0 ? " (" + std::to_string(S.mdPosts) + " posts)" : std::string()) + "\n";
        std::snprintf(b, sizeof b, "WALKING,%d orders re-priced 3+ times in 30 minutes: no LPoc / T1 / T2\nFEED_READS,%lld reads,most in one read %d,average %lld,longest pause %.1f s,clock %s\n", (int)S.trk.walkers(chartNow(S)), S.reads, S.readMax, S.reads > 0 ? S.readSum / S.reads : 0, (double)S.readGap / 1000.0,
            LQP_CLOCK ? (S.clockId ? (std::to_string(S.clockTicks) + " ticks, " + std::to_string(S.clockEv) + " events, most waiting " + std::to_string(S.cqPeak) + ", dropped " + std::to_string(S.clockDrop) + (S.clockOff ? ", stopped after a fault" : "")).c_str() : "waiting") : "off");
        o += b; }
    o += "FILE," + S.dayPath + (S.writer ? " (writer)" : " (another chart writes it)") + "\n";
    o += "TOOLS," + std::to_string(S.drawn.size()) + " drawn (" + S.toolPath + "),Price Wave: " + S.pwNote + (S.pwIdx >= 0 ? " = TOOL " + std::to_string(S.pwIdx + 1) : std::string()) + "\n";
    for (size_t k = 0; k < S.prof.size() && k < S.tools.size(); ++k) { const lqp::Profile& P = S.prof[k]; const bpt::Tool& t = S.tools[k];
        char b[256]; std::snprintf(b, sizeof b, "TOOL %d,%s %.6g -> %.6g,", (int)k + 1, P.dir > 0 ? "Rly" : P.dir < 0 ? "Cob" : "-", t.p1, t.p2); o += b;
        if (!P.ok) { o += "no profile (other contract / no window yet)\n"; continue; }
        o += "window " + lqHm(P.w0) + "-" + lqHm(P.w1) + (P.frozen ? " (origin broken)" : "") + ",cover " + std::to_string((int)std::lround(P.cover * 100)) + "%,";
        o += "boxes>=1.5x " + std::to_string(P.shown) + ",LPoc " + (P.lpoc >= 0 ? std::to_string(P.lpoc) + " " + lqp::ratioText(P.ratio[P.lpoc]) : std::string("none")) + ",ratios";
        for (int i = 0; i <= lqp::ZONE_TOP; ++i) o += " " + lqp::ratioText(P.ratio[i]);
        o += ",peak lots"; for (int i = 0; i <= lqp::ZONE_TOP; ++i) o += " " + lqc::num(P.lots[i]);   // (1.9.0)
        o += ",divisor " + lqc::num(P.denom) + (P.norm > 0 ? " (normal " + lqc::num(P.norm) + ")" : std::string(" (zone average)"));
        o += ",filled";
        for (int i = 0; i <= lqp::ZONE_TOP; ++i) o += " " + std::to_string(P.filled[i]);
        o += "\n";
        if (k < S.tgt.size() && S.tgt[k].ok) { const lqp::Targets& G = S.tgt[k];   // (1.1.0)
            o += "TARGETS " + std::to_string((int)k + 1) + ",window " + lqHm(G.w0) + "-" + lqHm(G.w1) + (G.frozen ? " (used up / failed)" : "") + ",boxes>=1.5x " + std::to_string(G.shown) + ",ratios";
            for (int i = 0; i < lqp::TGT_BOXES; ++i) o += " " + lqp::ratioText(G.ratio[i]);
            o += ",peak lots"; for (int i = 0; i < lqp::TGT_BOXES; ++i) o += " " + lqc::num(G.lots[i]);   // (1.9.0)
            o += ",divisor " + lqc::num(G.denom) + (G.norm > 0 ? " (normal " + lqc::num(G.norm) + ")" : std::string(" (average)"));
            o += ",filled"; for (int i = 0; i < lqp::TGT_BOXES; ++i) o += " " + std::to_string(G.filled[i]);
            o += "\n"; } }
#if !LQP_COLUMN
    o += "LEVELS," + std::to_string(S.lv.size()) + " (" + S.lvc.note + ")\n";
    { const lvq::Result& L = S.lvR;   // (1.2.0)
      o += "LEVEL_STRIP," + std::string(S.slotOk ? "slot " + std::to_string(S.slot.l) + "-" + std::to_string(S.slot.r) : std::string("no slot (needs Limit Profile 2.93+ with room left of its Key Levels column)"))
           + ",levels " + std::to_string(S.lvLevels.size()) + " from " + S.lvSrc + ",box " + std::to_string(S.lvP.boxTicks) + " ticks,show " + lqp::ratioText(S.lvP.showX) + " / at a level " + lqp::ratioText(S.lvP.levelX)
           + "," + S.lvWhy + ",nodes " + std::to_string(L.nodes.size()) + ",groups " + std::to_string(L.groups.size()) + ",drawn " + std::to_string(S.lvDrawn) + ",connectors " + std::to_string(S.lvConn)
           + ",filled kept " + std::to_string(S.lvM.filled.size()) + ",broken levels " + std::to_string(S.lvM.broken.size()) + ",pulls tracked " + std::to_string(S.trk.pulls.size()) + "\n";
      { std::string os; for (const pfb::Opt& q : S.lvOpts) os += (os.empty() ? "" : " ") + q.role + " " + pfb::num(q.px) + " " + lqp::ratioText(q.ratio); o += "PROFILES_SEEN,levels " + std::to_string(S.lvLevels.size()) + " (" + S.lvSrc + "),options " + (os.empty() ? std::string("none (no Options Profile 1.4.3+ on this chart, or its data is stale)") : os) + "\n"; }
      o += "LEVEL_READ," + (L.readOk[0] ? L.read[0] : std::string("-")) + " | " + (L.readOk[1] ? L.read[1] : std::string("-")) + "\n"; }
#endif
    o += "DRAW,pre " + std::to_string(S.drawPre) + ",post " + std::to_string(S.drawPost) + (S.lastErr.empty() ? std::string() : ",last error " + S.lastErr) + "\n";
#if LQP_COLUMN
    o += columnStatus(S);
#endif
    lqWrite(fx + LQP_SEP LQP_NAME ".status-" + S.root + "-" + (LQP_COLUMN ? S.symKey + "-" : std::string()) + std::to_string(S.spb) + ".txt", o);   // (1.6.1) the column's names its contract
}

void LiqProfile::pump() {
    LQState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) {   // (1.6.0 review) no usable symbol / tick: the column record must not be kept fresh by board() from draw
        if (S->lcdOk) { S->lcdOk = false; if (!S->boardSym.empty()) bb::bbSet(bb::key("LRA_LCD_", S->boardSym, S->boardSpb, S->boardChart), std::string()); }
        S->colOk = false; S->rows.clear(); S->reg.clear(); S->h3 = lqn::H3(); S->h3Why = "no symbol / tick"; S->rowsAt = -1; return; }   // (1.11.0 review S4) the old symbol's rows go
    feedBars(*S); loadTools(*S); loadParams(*S);
#if LQP_COLUMN
    loadColParams(*S);   // (1.9.0 review H1) the nightly's normal boxes / box rest BEFORE the first profile pass (a touched box latches its ratio there)
#endif
    drainFeed(*S);
    flush(*S, false);
    profiles(*S, chartNow(*S));
    loadLvParams(*S); levelStrip(*S, chartNow(*S));   // (1.2.0) (1.7.0: the column too - its level rows, and LRA_PFQ_ for the Levels Read)
#if LQP_COLUMN
    columnRows(*S, chartNow(*S)); lpHistory(*S); events(*S, chartNow(*S));   // (1.7.0)
    try { waveLines(*S); } catch (...) { S->lw.clear(); S->lwT.clear(); S->lwWhy = "fault"; }   // (1.15.0)
    try { h3Board(*S); } catch (...) { S->h3 = lqn::H3(); S->h3Why = "fault"; }   // (1.11.0)
    applyMargin(*S);   // (1.10.0) a 3-hour chart's own space
    if (LQC_OPT_ON && S->spb < lqp::HTF_SPB) { try { loadOpt(*S); optOffset(*S); } catch (...) { S->optH.clear(); S->optWhy = "fault reading the dealer file"; } }   // (1.12.0) PS / CR
#endif
    board(*S);
    status(*S);
}


// (1.3.0) the boxes grow LEFT from their candle (nothing right of price): a live box from the extreme candle, solid violet behind the
// candles (gold outline on the LPoc / the biggest target); a box price has decided is a hollow trace from its deciding candle, faded
// green (A / H at support) or red (A / H at resistance), grey (B / P); the label sits left of the box: "2.1x", "2.4x 1.21 ONL",
// "A 2.1x 340" (lots filled at the touch)
static const int BADGE_GAP = 26;   // px between a box and its candle (half a badge plus a margin)
static const COLOR C_TR_G = 0x0019703F, C_TR_R = 0x008E2B2B, C_TR_X = 0x004B505C, C_TX_G = 0x0022C55E, C_TX_R = 0x00EF4444;
static const int BOX_W = 110;   // the widest box (px) = 5.0x
static int lqBoxW(double r) { return std::max(4, std::min(BOX_W, (int)std::lround(r / 5.0 * BOX_W))); }
static bool lqClash(const std::vector<cppExtension::RCT>& used, const cppExtension::RCT& tr) { for (const cppExtension::RCT& u : used) if (tr.left < u.right && u.left < tr.right && tr.top < u.bottom && u.top < tr.bottom) return true; return false; }

// (1.3.0) LIVE boxes grow LEFT from the extreme candle (nothing right of price), ending BADGE_GAP px left of it (09:40 Rassul "try not to
// overlay on existing badges, you can use the space to the left"): solid violet behind the candles, gold outline on the LPoc / the biggest
// target; label left of the box: "2.1x", "2.4x · 1.21 · ONL". A decided box is drawn by drawTraces instead.
void LiqProfile::drawBoxes(LQState& S, size_t k, bool back, std::vector<RCT>& used) {
    RCT pane; pane.getPaneRect(false); const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
    const lqp::Profile& P = S.prof[k]; if (!P.ok) return;
    const int i2 = bpt::barAtOrBefore(S.T, S.tools[k].t2); if (i2 < 0) return;
    PNT pp; pp.set(i2, 0.0f, kBarCenter); const int xp = pp.h; if (xp < L || xp > R) return;
    auto Y = [this](double px) { return (int)getVerticalDrawPosition((float)px); };
    FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD; FONT fp = fb; fp.style = PLAIN;
    struct It { double lo, hi, ratio; bool gold, tgt; int i; };
    std::vector<It> items;
    for (int i = 0; i <= lqp::ZONE_TOP; ++i) { const bool dec = k < S.pbT.size() && (size_t)i < S.pbT[k].size() && S.pbT[k][(size_t)i].st;
        if ((P.ratio[i] >= lqp::SHOW_X || i == P.big) && !dec) items.push_back(It{P.boxLo(i), P.boxHi(i), P.ratio[i], i == P.lpoc, false, i}); }   // (1.9.0) the biggest box always
    if (k < S.tgt.size() && S.tgt[k].ok) { const lqp::Targets& G = S.tgt[k];
        for (int i = 0; i < lqp::TGT_BOXES; ++i) { const bool dec = k < S.tgT.size() && (size_t)i < S.tgT[k].size() && S.tgT[k][(size_t)i].st;
            if ((G.ratio[i] >= lqp::SHOW_X || i == G.big) && !dec) items.push_back(It{G.boxLo(i), G.boxHi(i), G.ratio[i], i == G.top, true, i}); } }
    for (const It& t : items) {
        const int ya = Y(t.hi), yb = Y(t.lo); if (std::max(ya, yb) < T || std::min(ya, yb) > Bt) continue;   // (review #6) off the pane before clamping
        int y0 = std::max(T, std::min(ya, yb)) + 1, y1 = std::min(Bt, std::max(ya, yb)) - 1; if (y1 < y0) y1 = y0;
        const int x1 = xp - BADGE_GAP, x0 = std::max(L, x1 - lqBoxW(t.ratio)); if (x1 <= x0) continue;
        RCT r; r.set(lqC(x0), lqC(y0), lqC(x1), lqC(y1 + 1));
        // (1.3.4, 10:34 Rassul "make the purple boxes more transparent especially when they are over candles so i can see the candles"):
        // IRT draws the candles before this plugin's pre-draw, so an opaque box hid them - the fill is IRT's translucent blend now (the
        // candles show through) and a thin violet edge keeps the box readable
        if (back) { setPen(C_VIOLET_T, 1, P_SOLID); r.draw(0, C_VIOLET_T, C_VIOLET_T, DRAW_TRANSLUCENT, PAT_SOLID); continue; }
        if (!S.sawPre) { setPen(C_VIOLET_T, 1, P_SOLID); r.draw(0, C_VIOLET_T, C_VIOLET_T, DRAW_TRANSLUCENT, PAT_SOLID); }   // no pre-draw: the fill here
        if (!t.gold) { setPen(C_VIOLET_EDGE, 1, P_SOLID); r.draw(1, C_VIOLET_EDGE, C_VIOLET_EDGE, DRAW_OPAQUE, PAT_HOLLOW); }
        if (t.gold) { setPen(C_GOLD, 2, P_SOLID); r.draw(2, C_GOLD, C_GOLD, DRAW_OPAQUE, PAT_HOLLOW); }
        std::string lab = lqp::ratioText(t.ratio);
        if (t.tgt) { char eb[16]; std::snprintf(eb, sizeof eb, "%.2f", lqp::Targets::extOf(t.i)); lab += std::string(" \xB7 ") + eb;
            std::string kn; const lqp::Targets& G = S.tgt[k];
            for (const nl::Level& lv : S.lv) if (G.boxOf(lv.px) == t.i) { const std::string n2 = lqp::keyNames(lv.name); if (!n2.empty()) kn += (kn.empty() ? "" : " ") + n2; }
            if (!kn.empty()) lab += " \xB7 " + lqp::bestKey(kn); }   // one level: overnight, London, Asia, day, week, prior hour
        const int ym = (y0 + y1) / 2; if (ym - 7 < T || ym + 7 > Bt) continue;
        setFont(fb); const int tw = getTextWidth(lab.c_str(), -1); if (x0 - 3 - tw < L) continue;
        RCT tr; tr.set(lqC(x0 - 3 - tw), lqC(ym - 7), lqC(x0 - 2), lqC(ym + 7)); if (lqClash(used, tr)) continue;
        used.push_back(tr); setTextColor(C_TEXT); tr.drawText(lab.c_str(), false, false);
    }
    if (back) return;
    // the grey line under point 2's candle down to the origin, a tick at the origin
    { const int ye = Y(P.ext), yo = Y(P.org); const int a = std::max(T, std::min(ye, yo)), b = std::min(Bt, std::max(ye, yo));
      if (b > a) { setPen(C_GREYLINE, 1, P_SOLID); PNT p1; p1.h = lqC(xp); p1.v = lqC(a); p1.setDrawPosition(); PNT p2; p2.h = lqC(xp); p2.v = lqC(b); p2.drawLineTo();
        if (yo >= T && yo <= Bt) { PNT q1; q1.h = lqC(std::max(L, xp - 4)); q1.v = lqC(yo); q1.setDrawPosition(); PNT q2; q2.h = lqC(std::min(R, xp + 5)); q2.v = lqC(yo); q2.drawLineTo(); } }
      // too little order data for this window: a grey tag, left of the extreme candle
      if (P.cover < 0.8) { const std::string tag = S.firstEvent || !S.heart.empty() ? "MBO " + std::to_string((int)std::lround(P.cover * 100)) + "% of pullback" : "no MBO yet";
          const int ty = std::min(ye, yo) - 16; if (ty > T && ty + 14 < Bt && xp - 123 > L) { setFont(fp); setTextColor(C_TAG); RCT r; r.set(lqC(xp - 123), lqC(ty), lqC(xp - 3), lqC(ty + 14)); r.drawText(tag.c_str(), false, false); } } }
}

// (1.3.0) the TRACES: every box decided this session (latched, even after its wave was replaced), a hollow faded outline growing left from
// its deciding candle: green (A / H at support) or red (A / H at resistance), grey (B / P); label left: "A 2.1x · 340" (lots filled)
void LiqProfile::drawTraces(LQState& S, std::vector<RCT>& used) {
    RCT pane; pane.getPaneRect(false); const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
    FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD;
    std::vector<const lqp::Latch*> zs; zs.reserve(S.latch.size()); for (const auto& kv : S.latch) if (kv.second.st) zs.push_back(&kv.second);   // (1.4.0) not the undecided
    std::sort(zs.begin(), zs.end(), [](const lqp::Latch* a, const lqp::Latch* b) { return a->seq > b->seq; });   // (1.3.2) the newest label wins a clash
    for (const lqp::Latch* zp : zs) { const lqp::Latch& z = *zp;
        const int bi = bpt::barAtOrBefore(S.T, z.tBar); if (bi < 0) continue;
        PNT pp; pp.set(bi, 0.0f, kBarCenter); const int xa = pp.h; if (xa < L || xa - BADGE_GAP > R) continue;
        const int ya = (int)getVerticalDrawPosition((float)z.hi), yb = (int)getVerticalDrawPosition((float)z.lo);
        if (std::max(ya, yb) < T || std::min(ya, yb) > Bt) continue;
        int y0 = std::max(T, std::min(ya, yb)) + 1, y1 = std::min(Bt, std::max(ya, yb)) - 1; if (y1 < y0) y1 = y0;
        const int x1 = std::min(R, xa - BADGE_GAP), x0 = std::max(L, xa - BADGE_GAP - lqBoxW(z.ratio)); if (x1 <= x0) continue;
        const bool won = z.st == 'A' || z.st == 'H';
        const COLOR oc = !won ? C_TR_X : z.sup ? C_TR_G : C_TR_R, tc = !won ? C_TAG : z.sup ? C_TX_G : C_TX_R;
        setPen(oc, 1, P_SOLID); RCT r; r.set(lqC(x0), lqC(y0), lqC(x1), lqC(y1 + 1)); r.draw(1, oc, oc, DRAW_OPAQUE, PAT_HOLLOW);
        std::string lab = std::string(1, z.st) + " " + lqp::ratioText(z.ratio);   // (09:55 Rassul "update to A 2.6x 410 F")
        if (z.st == '?') lab += " no MBO";                                                                  // (1.4.0) the feed was dark over the test
        else if (z.st == 'P') { if (z.pulled > 0) lab += " " + lqp::lotsText(z.pulled) + " pulled"; if (z.filled > 0) lab += " " + lqp::lotsText(z.filled) + " F"; }   // (1.4.0) what left, then what traded
        else if (z.filled > 0) lab += " " + lqp::lotsText(z.filled) + " F";
        const int ym = (y0 + y1) / 2; if (ym - 7 < T || ym + 7 > Bt) continue;
        setFont(fb); const int tw = getTextWidth(lab.c_str(), -1); if (x0 - 3 - tw < L) continue;
        RCT tr; tr.set(lqC(x0 - 3 - tw), lqC(ym - 7), lqC(x0 - 2), lqC(ym + 7)); if (lqClash(used, tr)) continue;
        used.push_back(tr); setTextColor(tc); tr.drawText(lab.c_str(), false, false);
    }
}

void LiqProfile::render(LQState& S, bool back) {
    const long n = getBarCount(); if (n < 3 || S.T.size() != (size_t)n) return;
    std::vector<RCT> used;   // (review #10) one label list for every drawing
    for (size_t k = 0; k < S.prof.size() && k < S.tools.size(); ++k) drawBoxes(S, k, back, used);
    if (!back) drawTraces(S, used);
}

#if LQP_COLUMN
// ---- (1.6.1) THE COLUMN (lsLiquidityColumn): in the slot the Limit Profile reserves LEFT of the Options Profile (LRA_LCW_ -> LRA_LCR_) ----------
//   "< Liquidity" / "Up 8:15 PM" / "LPoc 5.5725"; the zone's boxes at 1.5x+ pointing left toward price (a decided box = its trace: outline green /
//   red when it held, grey when it broke, "A 2.6x" and the lots inside); a grey line at the right edge from the origin to the extreme; the LPoc
//   as a violet line from the extreme candle to the price area's right edge; "MBO nn% of pullback" in its own bottom row. No slot = nothing.
// ---- (1.7.0) the column's rows, params, LPoc history and events --------------------------------------------------------------------------
// LRA-LiqColumn-<MKT>.csv (the nightly's tuned TLpoc allowance), looked at once a minute; garbled = the default and the reason in the status
// (LiquidityColumn 1.12.0) the dealer file LRA-Dealer-<MKT>.csv for PS / CR: its OVK / OVH / OVP rows (ovl) and PRICE / SYMBOL (dl); checked every
// 3 s, re-read only when its stamp changes, at most 2 MB (lsOptionsProfile's reader)
void LiqProfile::loadOpt(LQState& S) {
    const long long nowMs = lqMs(); if (nowMs - S.optCheckMs < 3000 && nowMs >= S.optCheckMs) return;
    S.optCheckMs = nowMs;
    const std::string mk = dl::marketForRoot(S.root);
    if (mk.empty()) { S.optH.clear(); S.optD = dl::Data(); S.optStamp = -2; S.optWhy = "no MenthorQ market for " + S.root; return; }
    const std::string p = lqFlex() + LQP_SEP "LRA-Dealer-" + mk + ".csv";
    if (p != S.optPath) { S.optPath = p; S.optStamp = -2; }
    const long long st = dl::fileStamp(p); if (st == S.optStamp) return;
    S.optStamp = st; S.optH.clear(); S.optD = dl::Data(); S.optBad = false; S.optNbOff = -1;
    std::ifstream f(p.c_str(), std::ios::binary); if (!f) { S.optWhy = "no dealer file"; return; }
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg);
    if (sz <= 0) { S.optWhy = "empty dealer file"; return; }
    std::string t((size_t)std::min<std::streamoff>(sz, (std::streamoff)(2u << 20)), '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
    size_t i = 0;
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        std::string ln = t.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        if (ln.compare(0, 4, "OVK|") == 0 || ln.compare(0, 4, "OVH|") == 0 || ln.compare(0, 4, "OVP|") == 0) { if (!S.optBad && !ovl::parseLine(S.optH, ln)) S.optBad = true; continue; }
        if (ln.compare(0, 4, "NODE") == 0) continue;
        dl::parseLine(S.optD, ln);
    }
    if (S.optBad) { S.optH.clear(); S.optWhy = "malformed options volume rows"; }
    else S.optWhy = S.optH.ok() ? std::string("ok") : std::string("no options volume rows");
}
// the contract offset: 0 on MenthorQ's own contract; else the chart's close at the file's minute - the file's PRICE (dl::offsetFor, under 3%);
// another month with no measurable spread = refused (nothing drawn, never unshifted) - lsOptionsProfile's rule
void LiqProfile::optOffset(LQState& S) {
    const long n = getBarCount();
    if (n == S.optNbOff && S.optStamp == S.optStampOff) return;
    S.optNbOff = n; S.optStampOff = S.optStamp; S.optOff = 0; S.optOffOk = true; S.optOffWhy.clear();
    const char* sy = getSymbol(); const std::string chartSym = sy ? sy : "";
    if (S.optD.chartSym.empty() || dl::sameContract(chartSym, S.optD.chartSym)) return;
    auto refuse = [&](const char* why) { S.optOffOk = false; S.optOffWhy = why; S.optNbOff = -1; };
    if (!S.optD.hasPrice || S.optD.asofSo < 0) { refuse("another contract month and no MenthorQ price / time to measure the spread"); return; }
    if (n < 2) { refuse("chart not loaded yet"); return; }
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime); if ((long)cl.count < n || (long)dt.count < n) { refuse("chart not loaded yet"); return; }
    auto dayOf = [&](long i, double& so) -> long long { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
        so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec; return (long long)(t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; };
    long hit = -1;
    if (S.optD.y > 0) {
        const long long want = (long long)S.optD.y * 10000 + S.optD.mo * 100 + S.optD.d; long lo = 0, hi = n - 1;
        while (lo <= hi) { const long mid = lo + (hi - lo) / 2; double so = 0; const long long dy = dayOf(mid, so);
            if (dy < want || (dy == want && so <= S.optD.asofSo)) { if (dy == want) hit = mid; lo = mid + 1; } else hi = mid - 1; }
    } else { for (long i = n - 1, lo = std::max(0L, n - 3000); i >= lo; --i) { double so = 0; dayOf(i, so); if (so <= S.optD.asofSo) { hit = i; break; } } }
    if (hit < 0) { refuse("no chart candle at the MenthorQ file's time"); return; }
    float o = 0; if (dl::offsetFor((float)cl[hit], S.optD.px, o)) S.optOff = o; else refuse("spread over 3%");
}
void LiqProfile::loadColParams(LQState& S) {
    const long long ms = lqMs(); if (ms - S.colParamMs < 60000 && ms >= S.colParamMs) return; S.colParamMs = ms;
    const std::string fx = lqFlex(); if (fx.empty() || S.mkt.empty()) return;
    const std::string p = fx + LQP_SEP "LRA-LiqColumn-" + S.mkt + ".csv"; const long long st = lqStamp(p); if (st == S.colParamStamp) return;
    S.colParamStamp = st; std::string txt; double t = lqn::TLPOC_ATR_DEF; lqn::Norms N;
    auto setNorms = [&](const lqn::Norms& x) { S.trk.normPb = x.pb; S.trk.normPbAsia = x.pbAsia; S.trk.normPbLon = x.pbLon;   // (1.9.0) the normal boxes (none = the zone average alone)
        S.trk.normTg = x.tg; S.trk.normTgAsia = x.tgAsia; S.trk.normTgLon = x.tgLon; S.normN = x.n;
        S.trk.boxS = x.boxS > 0 ? x.boxS : lqp::MIN_BOX_S; S.trk.boxSAsia = x.boxSAsia; S.trk.boxSLon = x.boxSLon;   // (1.9.0) the rest an order needs to count in a box
        const long long lm = S.spb >= lqp::HTF_SPB ? 0 : x.lpMin; if (lm != S.trk.lpMin) { S.trk.lpMin = lm; S.lw.clear(); S.lwT.clear(); S.lwMs = -100000; }   // (1.17.0) measured on 3-minute waves; a new value: every wave's line again, by one rule
        if (S.spb >= lqp::HTF_SPB) { S.trk.boxS = S.trk.boxSAsia = S.trk.boxSLon = lqp::HTF_BOX_S; S.trk.restAllBox = true;   // (1.10.0) 3-hour: 5 min at its price, every session;
            S.trk.normPb = S.trk.normPbAsia = S.trk.normPbLon = S.trk.normTg = S.trk.normTgAsia = S.trk.normTgLon = 0; S.normN = 0; } };   // the 3-minute normals do not apply (the zone's own average)
    if (st < 0 || !lqRead(p, txt, 8 * 1024)) { S.tolAtr = t; setNorms(lqn::Norms()); S.colParamWhy = "no params file (default)"; return; }
    if (!lqn::parseParams(txt, S.mkt, t, S.colParamWhy, &N)) { S.tolAtr = lqn::TLPOC_ATR_DEF; setNorms(lqn::Norms()); S.colParamWhy += " - default"; return; }
    S.tolAtr = t; setNorms(N);
}
// (1.10.0) the 3-hour chart's own space: the right margin the column asked for in its last draw (gap + its width), in IRT's unit
// (cb::UnitProbe from the measured gap, as the Limit Profile), set only from calc (the SDK: parmsApply / pre-calc calls); grows at once,
// shrinks after 60 s; nothing asked while the Limit Profile gives the slot (needPx 0)
void LiqProfile::applyMargin(LQState& S) {
    if (S.spb < lqp::HTF_SPB || S.needPx <= 0) return;
    // (second review) a Limit Profile slot: drawColumn sets needPx 0 when the slot is valid (inside the pane - only known while drawing), so no second check here
    if (!S.mPeerWhy.empty()) return;   // (review M2) another indicator's column owns the right side
    int ppb = 0; if (getChartOption(OPT_PIXELS_PER_BAR, &ppb) != RTX_OK || ppb <= 0) ppb = S.mppb;   // (review H3) live IRT: 0 - the bar width from the last draw (getPixelsPerBar)
    if (S.mprobe.units == cb::BARS && ppb <= 0) return;   // the bar width unknown: never guess a margin
    int cur = -1; if (getChartOption(OPT_RIGHT_MARGIN, &cur) != RTX_OK) cur = S.mRead;
    const int v = S.mctl.want(S.needPx, ppb, S.mprobe.units, cur, lqMs()); if (v < 0) return;
    S.mAsked = v; if (setChartOption(OPT_RIGHT_MARGIN, v) == RTX_OK) ++S.mSetOk; else { ++S.mSetFail; S.mctl.lastSet = -1; }   // (second review) refused (calc): the next preCalc asks at once
}
// the rows the column draws (after each profile pass, every 2 s): the published wave's pullback and target boxes, the level rows
void LiqProfile::columnRows(LQState& S, long long now) {
    if (S.rowsAt == S.profMs) return;
    S.rowsAt = S.profMs;
    S.trk.sortSegs();   // (1.9.1 review) restIn walks the pieces in end order
    S.rows.clear(); S.rowsP = S.rowsT = S.rowsL = S.rowsDuring = 0; S.tgNow = lqp::TgPick();
    const lqp::LatchIn in = lqIn(S, now);
    std::vector<lqn::Row> rly;
    const int k = S.kPub;
    if (S.colOk && k >= 0 && (size_t)k < S.tools.size() && (size_t)k < S.prof.size() && S.prof[(size_t)k].ok) {
        const bpt::Tool& tool = S.tools[(size_t)k]; const lqp::Profile& P = S.prof[(size_t)k]; const lqc::Col& c = S.col; const lqc::View& w = S.view;
        for (int i = 0; i < lqc::ZONE; ++i) {
            const auto it = S.latch.find(lqLatchKey(tool, false, i)); const bool pend = it != S.latch.end() && !it->second.st;
            if (!w.shown[i] && !pend) continue;
            lqn::Row r; r.kind = lqn::PB; r.side = P.dir > 0 ? 1 : 0; r.edge = P.dir; r.box = i; r.lo = lqc::boxLo(c, i); r.hi = lqc::boxHi(c, i); r.ratio = w.disp[i];
            r.st = c.st[i]; r.filled = c.fl[i]; r.pulled = c.pl[i]; long long after = 0;
            if (it != S.latch.end()) { r.tTouch = it->second.tTouch; r.tBar = it->second.tBar; after = it->second.a; }
            if (pend) { r.during = true; r.ratio = it->second.ratio; lqn::touchLots(in, r.side, r.lo, r.hi, it->second.a, r.edge, r.filled, r.pulled); }
            r.rest = lqn::restIn(S.trk, r.side, r.lo, r.hi, r.edge, now, r.st || r.during ? after : 0, lqn::leftFrom(now, P.w0));   // (1.9.1) back to the window start
            r.tag = lqn::levelInside(S.lvLevels, r.lo, r.hi); rly.push_back(r); ++S.rowsP; }
        if ((size_t)k < S.tgt.size() && S.tgt[(size_t)k].ok) { const lqp::Targets& G = S.tgt[(size_t)k];
            S.trk.sortSegs(); S.tgNow = lqp::tgPocAt(S.trk, G, now);   // (1.8.0) the TgPoc now (the pieces sorted: tgPocAt binary-searches them by their end)
            for (int i = 0; i < lqp::TGT_BOXES; ++i) {
                const lqp::Trace tr = (size_t)k < S.tgT.size() && (size_t)i < S.tgT[(size_t)k].size() ? S.tgT[(size_t)k][(size_t)i] : lqp::Trace();
                const auto it = S.latch.find(lqLatchKey(tool, true, i)); const bool pend = it != S.latch.end() && !it->second.st;
                if (G.ratio[i] < lqp::SHOW_X && !tr.st && !pend && i != G.big) continue;   // (1.9.0) the biggest target box always
                lqn::Row r; r.kind = lqn::TG; r.side = G.dir > 0 ? 0 : 1; r.edge = G.dir; r.box = i; r.lo = G.boxLo(i); r.hi = G.boxHi(i); r.ext = lqp::Targets::extOf(i);
                r.ratio = tr.st ? tr.ratio : G.ratio[i]; r.st = tr.st; r.filled = tr.st ? tr.filled : 0; r.pulled = tr.st ? tr.pulled : 0; long long after = 0;
                if (it != S.latch.end()) { r.tTouch = it->second.tTouch; r.tBar = it->second.tBar; after = it->second.a; }
                if (tr.st && tr.tBar) r.tBar = tr.tBar;
                if (pend) { r.during = true; r.ratio = it->second.ratio; lqn::touchLots(in, r.side, r.lo, r.hi, it->second.a, r.edge, r.filled, r.pulled); }
                r.dim = G.frozen && !r.st && !r.during;
                r.rest = lqn::restIn(S.trk, r.side, r.lo, r.hi, r.edge, now, r.st || r.during ? after : 0, lqn::leftFrom(now, G.w0));
                r.tag = lqn::levelInside(S.lvLevels, r.lo, r.hi); rly.push_back(r); ++S.rowsT; } } }
    std::vector<lqn::Row> lv;
    if (S.lvR.ok || !S.lvR.nodes.empty()) { const long long session = (now + 7 * 3600) / 86400;
        lv = lqn::mergeLevels(lqn::levelRows(S.lvR, S.lvMem, session, S.latch, S.latchSeq, in, S.trk), rly); }
    S.rowsL = (int)lv.size();
    S.rows = rly; S.rows.insert(S.rows.end(), lv.begin(), lv.end());
    for (const lqn::Row& r : S.rows) if (r.during) ++S.rowsDuring;
    // (1.11.0, Rassul 2026-12-15 08:19 "i want to see other liquidity levels , perhaps in a lighter shade") the REGULAR rows: every other big-order
    // cluster resting now, in the level strip's boxes, not over a row above (3-minute charts; the 3-hour column keeps its rows only)
    const bool feedLive = S.dbo && !S.dboDead && !S.blocked && S.lastEventMs >= 0;   // (review S3) only while the order feed is live
    if (LQC_REG_ON && S.spb < lqp::HTF_SPB && feedLive) { const double bs = S.lvR.bs > 0 ? S.lvR.bs : S.tick * S.lvP.boxTicks; S.reg = lqn::regularRows(S.trk, bs, S.lastC, now, S.lvP.span, S.rows); }
    else S.reg.clear();
}
// (1.11.0, Rassul 2026-12-15 08:19 "build out the htf liquidity on the ltf which should be blue") a 3-HOUR column posts its pullback / target rows
// for the 3-minute column of the same contract (LRA_HTR_, keyed by the symbol only): on every change, re-stamped every 5 s while it runs, an
// empty value once when its wave goes; only a 3-hour chart posts (a 4-hour / daily chart would make them flicker). A 3-MINUTE column reads it
// once a second; 15 min without a post = nothing drawn.
void LiqProfile::h3Board(LQState& S) {
    if (S.sym.empty()) return;
    const long long ms = lqMs(); const std::string key = bb::key("LRA_HTR_", S.sym, 0, std::string());
    if (S.spb == lqp::HTF_SPB) {
        if (S.rowsAt == S.h3RowsAt && S.colOk == S.h3ColOk && ms - S.h3PostMs < 5000 && ms >= S.h3PostMs) return;   // (review L7) nothing new and no re-stamp due
        S.h3RowsAt = S.rowsAt; S.h3ColOk = S.colOk;
        std::vector<lqn::H3Row> R; if (S.colOk) R = lqn::h3Of(S.rows, S.view.lpoc, S.view.lbox);
        const std::string body = S.colOk ? lqn::encH3(0, S.col.dir, S.col.org, S.col.ext, R) : std::string();
        if (body.empty() && S.h3Post.empty()) { S.h3PostMs = ms; return; }   // (review L5) nothing posted yet: no empty value over another 3-hour chart's post
        if (body != S.h3Post || S.sym != S.h3PostSym || (!body.empty() && ms - S.h3PostMs >= 5000)) {
            bb::bbSet(key, body.empty() ? std::string() : lqn::encH3(ms, S.col.dir, S.col.org, S.col.ext, R));
            S.h3Post = body; S.h3PostSym = S.sym; S.h3PostMs = ms; S.h3PostRows = R.size(); }
        return; }
    if (S.spb >= lqp::HTF_SPB) return;
    if (!LQC_H3_ON) { S.h3 = lqn::H3(); S.h3Why = "off on the 3-minute chart (1.12.0)"; return; }   // (1.12.0) pullback, target and level rows only
    if (ms - S.h3Ms < 1000 && ms >= S.h3Ms) return;
    S.h3Ms = ms;
    std::string v; if (!bb::bbGet(key, v)) v.clear();
    lqn::H3 h; std::string why; if (!lqn::decH3(v, ms, 900000, h, why)) h = lqn::H3();
    S.h3 = h; S.h3Why = h.ok ? (h.r.empty() ? std::string("live, no rows") : std::string("live")) : why;
}
// the LPoc at each closed candle of the published wave (as the column showed it at that close), for Price Wave's TLpoc; a new wave starts over
void LiqProfile::lpHistory(LQState& S) {
    const int k = S.kPub;
    if (!S.colOk || k < 0 || (size_t)k >= S.tools.size() || S.B.size() < 2) { if (!S.colOk) { S.lph = lqn::LpHist(); S.tgh = lqn::LpHist(); S.tgAlt = -1; S.histReady = false; S.tgFz = false; } return; }
    S.trk.sortSegs();   // (review) lqp::build binary-searches the pieces by their end: drainFeed appends them out of order
    const bpt::Tool& t = S.tools[(size_t)k]; const int dir = t.p2 > t.p1 ? 1 : -1;
    if (!lqn::sameWave(S.lph, dir, t.p1, t.p2, t.t1, t.t2)) { S.lph = lqn::LpHist(); S.lph.dir = dir; S.lph.org = t.p1; S.lph.ext = t.p2; S.lph.t1 = t.t1; S.lph.t2 = t.t2; S.lph.upto = std::max(t.t1, t.t2);
        S.tgh = S.lph; S.tgAlt = -1; S.histReady = false; S.tgFz = false; }   // (1.8.0) the TgPoc history follows the same wave and candles; (review) not published until caught up
    const long long lastClosed = std::min(S.B[S.B.size() - 2].t, chartNow(S)); int done = 0;   // a closed candle: not the newest one, and not ahead of the clock
    auto it = std::upper_bound(S.B.begin(), S.B.end(), S.lph.upto, [](long long w, const lqp::Bar& b) { return w < b.t; });
    const auto t0c = std::chrono::steady_clock::now();   // (1.8.0 review) a time budget per pass: a back-fill (restart / new wave) never holds calc long
    for (; it != S.B.end() && it->t <= lastClosed && done < lqn::LP_STEP_MAX; ++it, ++done) {
        if (done > 0 && std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0c).count() > 15) break;
        const long long te = it->t;
        const lqp::Profile P = lqp::build(S.trk, t.p1, t.t1, t.p2, t.t2, S.B, te, S.heart, true);
        double lp = 0;
        if (P.ok) { lqc::Col c; c.dir = P.dir; c.org = t.p1; c.ext = t.p2; c.t2 = t.t2; c.frozen = P.frozen; c.cover = std::max(0.0, std::min(1.0, P.cover));
            c.minBox = S.trk.boxMinOver(P.w0, P.w1); c.norm = P.norm;
            for (int i = 0; i < lqc::ZONE; ++i) { c.ls[i] = P.lots[i]; c.bp[i] = P.bestPx[i]; c.bl[i] = P.bestLots[i];
                const auto L = S.latch.find(lqLatchKey(t, false, i));   // a box decided by then shows its frozen ratio (as the column did)
                if (L != S.latch.end() && L->second.st && L->second.tBar <= te && lqc::letterOk((int)(unsigned char)L->second.st)) { c.st[i] = L->second.st; c.tr[i] = L->second.ratio; } }
            const lqc::View v = lqc::view(c); if (std::isfinite(v.lpoc)) lp = v.lpoc; }
        if (S.spb < lqp::HTF_SPB) lp = std::max(0.0, lpAt1(S, dir, t.p1, t.p2, te).px);   // (1.15.0) the 3-minute chart: the LPoc lines' rule
        const size_t before = S.lph.h.size(); const double prev = before ? S.lph.h.back().second : -1;
        lqn::lpAdd(S.lph, te, lp);
        if (S.lph.h.size() != before || prev != lp) { S.lpNew.push_back(std::make_pair(te, lp)); if (S.lpNew.size() > 2000) S.lpNew.erase(S.lpNew.begin()); }
        // (1.8.0) the TgPoc the column showed at this close: the targets as they stood then (frozen once the run past the extreme started)
        {   double gp = S.tgFzPx, ga = S.tgFzAlt;
            if (!S.tgFz) {   // (review) once the targets froze, the window and the resting time are fixed: the same pick for every later candle
                const lqp::Targets G = lqp::buildTargets(S.trk, t.p1, t.t1, t.p2, t.t2, S.B, te, false);
                const lqp::TgPick g = lqp::tgPocAt(S.trk, G, te); gp = std::isfinite(g.px) ? g.px : 0; ga = std::isfinite(g.alt) ? g.alt : 0;
                if (G.ok && G.frozen) { S.tgFz = true; S.tgFzPx = gp; S.tgFzAlt = ga; } }
            const size_t gb = S.tgh.h.size(); const double gprev = gb ? S.tgh.h.back().second : -1;
            lqn::lpAdd(S.tgh, te, gp);
            if (S.tgh.h.size() != gb || gprev != gp || ga != S.tgAlt) { S.tgNew.push_back(std::make_pair(te, std::make_pair(gp, ga))); if (S.tgNew.size() > 2000) S.tgNew.erase(S.tgNew.begin()); }
            S.tgAlt = ga; }
    }
    S.histReady = it == S.B.end() || it->t > lastClosed;   // (review) caught up: the loop ran out of closed candles (not the step cap or the time budget)
}
// (1.15.0) the LPoc of a wave at time t (lqn::lpocAt): from the tracker where its files / the live feed cover that candle, else from the older days'
// files; px -1 = no order record of that candle at all
lqn::Lp1 LiqProfile::lpAt1(const LQState& S, int dir, double org, double ext, long long t) const {
    const auto on = [t](const std::set<long long>& H) { const auto it = H.lower_bound(t / 60 - 3); return it != H.end() && *it <= t / 60; };
    if (on(S.heart)) return lqn::lpocAt(S.trk.segs, &S.trk.live, S.trk, dir, org, ext, S.tick, t);
    if (on(S.hHeart)) return lqn::lpocAt(S.hSegs, nullptr, S.trk, dir, org, ext, S.tick, t);
    lqn::Lp1 none; none.px = -1; return none; }
// (LiquidityColumn 1.17.0) the same with the two targets (lqn::linesAt)
lqn::Lp3 LiqProfile::lpAt3(const LQState& S, const lqn::LpWave& w, long long t) const {
    const int dir = w.dir; const double org = w.org, ext = w.ext;
    const auto on = [t](const std::set<long long>& H) { const auto it = H.lower_bound(t / 60 - 3); return it != H.end() && *it <= t / 60; };
    lqn::Lp3 r; const bool a = on(S.heart); if (!a && !on(S.hHeart)) return r;
    r = a ? lqn::linesAt(S.trk.segs, &S.trk.live, S.trk, dir, org, ext, S.tick, t) : lqn::linesAt(S.hSegs, nullptr, S.trk, dir, org, ext, S.tick, t);
    if (r.v[0].px > 0 || !S.smOn) return r;   // (1.22.0) no big order: the price with the most smaller ones; before this load: as recorded
    if (t >= S.smFrom) { r.v[0] = lqn::lpocAt(S.sm.segs, &S.sm.live, S.sm, dir, org, ext, S.tick, t); r.v[0].weak = r.v[0].px > 0; }
    else if (const lqn::LpWave* q = recOf(S, w)) if (t <= q->upto) { const lqn::LpPt v = lqn::recAt(*q, t); r.v[0].px = std::llround(v.px / S.tick) * S.tick; r.v[0].lots = v.lots; r.v[0].weak = v.weak; }   // on the tick grid again (the text has 10 digits)
    return r; }
const lqn::LpWave* LiqProfile::recOf(const LQState& S, const lqn::LpWave& w) const { const auto it = S.lwRec.find(std::make_pair(w.ts, w.te)); return it != S.lwRec.end() && lqn::sameLw(it->second, w) ? &it->second : nullptr; }
// (LiquidityColumn 1.22.0) the first fill from `from` on, before `to`, of an order at the wave's LPoc of the second before
bool LiqProfile::lpHit(const LQState& S, const lqn::LpWave& w, long long from, long long to, bool bigOnly, lqn::LpPt& q) const {
    const lqn::LpPick Z(w.dir, w.org, w.ext, S.tick); const int side = w.dir > 0 ? 1 : 0; bool any = false; int n = 0;
    if (from < S.smFrom) if (const lqn::LpWave* r = recOf(S, w)) if (to <= r->upto) { for (const lqn::LpPt& z : r->h) if (z.t > from && z.t < to && z.px > 0 && !(bigOnly && z.weak)) { q = z; q.px = std::llround(z.px / S.tick) * S.tick; return true; } return false; }   // a candle before this load: as recorded
    for (const std::vector<lqp::Fill>* V : { &S.trk.fills, &S.sm.fills }) { long long pt = -1; double pp = 0;
        for (auto it = std::lower_bound(V->begin(), V->end(), from, [](const lqp::Fill& f, long long t) { return f.t < t; }); it != V->end() && it->t < to && (!any || it->t < q.t); ++it) {
            if (it->side != side || (it->t == pt && it->px == pp) || !Z.in(it->px)) continue; pt = it->t; pp = it->px; if (++n > 200) return any;
            const lqn::Lp1 L = lpAt3(S, w, it->t - 1).v[0]; if (!(L.px > 0) || (bigOnly && L.weak) || std::llround(L.px / S.tick) != std::llround(it->px / S.tick)) continue;
            q.t = it->t; q.px = L.px; q.lots = L.lots; q.weak = L.weak; any = true; break; } }
    return any; }
// (review) the same for the forming candle, called every second: only the fills that came since (the feed's order), so a fast candle costs no more than its fills; kept: the first hit and the first of a big order
void LiqProfile::lpHitNow(const LQState& S, lqn::LpWave& w, long long from, long long to) const {
    const std::vector<lqp::Fill>* const V[2] = { &S.trk.fills, &S.sm.fills }; const int side = w.dir > 0 ? 1 : 0; const lqn::LpPick Z(w.dir, w.org, w.ext, S.tick);
    if (w.fEnd != to) { w.fEnd = to; w.fT = -1; w.fPx = 0; w.fHit.clear(); for (int k = 0; k < 2; ++k) w.fN[k] = (size_t)(std::lower_bound(V[k]->begin(), V[k]->end(), from, [](const lqp::Fill& f, long long t) { return f.t < t; }) - V[k]->begin()); }
    int n = 0; for (int k = 0; k < 2; ++k) { if (w.fN[k] > V[k]->size()) w.fN[k] = V[k]->size();   // the oldest quarter was dropped
        for (; w.fN[k] < V[k]->size() && n < 60; ++w.fN[k]) { const lqp::Fill& f = (*V[k])[w.fN[k]]; if (f.t < from || f.t >= to || f.side != side || (f.t == w.fT && f.px == w.fPx) || !Z.in(f.px)) continue; w.fT = f.t; w.fPx = f.px;
            bool big = false; for (const lqn::LpPt& z : w.fHit) big = big || !z.weak; if (big) continue; ++n;
            const lqn::Lp1 L = lpAt3(S, w, f.t - 1).v[0]; if (!(L.px > 0) || (L.weak && !w.fHit.empty()) || std::llround(L.px / S.tick) != std::llround(f.px / S.tick)) continue;
            lqn::LpPt q; q.t = f.t; q.px = L.px; q.lots = L.lots; q.weak = L.weak; w.fHit.push_back(q); } }
    std::stable_sort(w.fHit.begin(), w.fHit.end(), [](const lqn::LpPt& a, const lqn::LpPt& b) { return a.t < b.t; }); }
// the last 11 days' (1.18.2; was 8) order records the tracker did not load (it loads today and yesterday): this chart's own files, then the nightly's full order data for
// the minutes still missing - pieces and coverage only, kept apart from the tracker (nothing else on the column changes)
void LiqProfile::lwHistory(LQState& S) {
    if (S.hLoaded || S.dayDir.empty()) return;
    S.hLoaded = true; const long long now = chartNow(S); const std::string base = S.dayDir + LQP_SEP + S.root + "-" + S.symKey + "-";
    std::set<long long> cov(S.heart.begin(), S.heart.end()), got;
    const auto take = [&](const std::string& path) { std::string txt; if (lqStamp(path) < 0 || !lqRead(path, txt, 32u * 1024 * 1024)) return;
        ++S.hFiles; std::vector<lqp::Seg> cut; std::set<long long> add; size_t i = 0;
        while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(i, e - i); i = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); if (l.empty()) continue;
            lqp::Seg s; lqp::Fill f; long long h = 0, oid = 0, saved = 0; int k = 0; lqp::Open op; lqp::Gone gn; if (!lqp::parseLine(l, s, f, h, k, &oid, &op, &saved, &gn)) continue;
            if (k == 3) add.insert(lqp::minuteOf(h)); else if (k == 1) { cut.clear(); lqp::clipSeg(s, cov, cut); S.hSegs.insert(S.hSegs.end(), cut.begin(), cut.end()); } }
        got.insert(add.begin(), add.end()); };
    // (1.18.1 review) an order's piece is in the file of the day it ENDS: the chart's own files do not cut each other (an order resting past midnight lost the evening before).
    // The nightly's files only fill what the chart's own files miss: a heartbeat counts for its minute and for the next 3 quiet ones, as where the orders of a candle are read (else a quiet minute had both copies)
    for (int src = 0; src < 2; ++src) {
        for (int d = 10; d >= 0; --d) take(base + (src ? std::string("mbo-") : std::to_string(S.spb) + "-") + lqYmd(now - (long long)d * 86400) + ".csv");
        S.hHeart.insert(got.begin(), got.end()); if (src) break;
        got.insert(S.heart.begin(), S.heart.end()); cov.insert(got.begin(), got.end());
        std::set<long long> quiet; for (const long long m : got) for (int k = 1; k <= 3; ++k) if (!got.count(m + k)) quiet.insert(m + k);   // covered only while one of its own orders still runs through that minute (not after IRT was closed)
        const auto runs = [&](long long t0, long long t1) { for (auto it = quiet.lower_bound(lqp::minuteOf(t0)); it != quiet.end() && *it * 60 < t1; it = quiet.erase(it)) cov.insert(*it); };
        for (const lqp::Seg& g : S.hSegs) runs(g.t0, g.t1); for (const lqp::Seg& g : S.trk.segs) runs(g.t0, g.t1); for (const auto& kv : S.trk.live) runs(kv.second.t0, now); got.clear(); }
    std::stable_sort(S.hSegs.begin(), S.hSegs.end(), [](const lqp::Seg& a, const lqp::Seg& b) { return a.t1 < b.t1; });
}
// once a second (calc and draw), the 3-minute chart: the waves Price Wave profiles, each one's LPoc at every closed candle from its extreme on (at
// most 70 minutes; 15 ms a pass), posted back (LRA_LWL_)
void LiqProfile::waveLines(LQState& S) {
    if (S.spb != 180 || S.sym.empty() || S.B.size() < 2) return;
    const long long ms = lqMs(); if (ms - S.lwMs < 1000 && ms >= S.lwMs) return; S.lwMs = ms;
    bool late = false;
    static const char* const OT[3] = { "LRA_LWU_", "LRA_LT1_", "LRA_LT2_" }, * const OW[3] = { "LRA_LWL_", "LRA_LW1_", "LRA_LW2_" };   // (1.17.0) the LPoc, T1, T2
    lineSet(S, "LRA_LWT_", OT, S.lwT, S.lwWhyT, "Block Profile 1.3.0+", late);   // (1.16.0) the few profiles he drew, first
    lineSet(S, "LRA_LWV_", OW, S.lw, S.lwWhy, "Price Wave 2.25.0+", late);
    if (!late) recSave(S, chartNow(S), false);   // (1.22.0)
}
// one list of waves (`in`) answered (`out`)
void LiqProfile::lineSet(LQState& S, const char* in, const char* const out[3], std::vector<lqn::LpWave>& W0, std::string& note, const char* who, bool& late) {
    const long long ms = lqMs(); std::string v; if (!bb::bbGet(bb::key(in, S.sym, S.spb, S.chart), v)) v.clear();
    std::vector<lqn::LpWave> W; if (!lqn::decWaves(v, ms, 86400000LL, W)) { note = v.empty() ? std::string("no ") + who + " on this chart" : std::string("the list is old or unreadable"); if (v.empty()) W0.clear(); for (int k = 0; k < 3; ++k) bb::bbSet(bb::key(out[k], S.sym, S.spb, S.chart), std::string()); return; }
    note = "live"; if (!W.empty()) lwHistory(S);
    lqn::mergeWaves(W0, W); S.trk.sortSegs(); if (S.smOn) S.sm.sortSegs();
    const auto order = [](std::vector<lqp::Fill>& V, size_t& seen) { const auto byT = [](const lqp::Fill& a, const lqp::Fill& b) { return a.t < b.t; }; if (V.size() == seen) return; if (!std::is_sorted(V.begin() + (std::ptrdiff_t)(V.size() > seen && seen > 0 ? seen - 1 : 0), V.end(), byT)) std::stable_sort(V.begin(), V.end(), byT); seen = V.size(); };
    order(S.trk.fills, S.bigSeen); order(S.sm.fills, S.smSeen);   // only the new ones are looked at
    const long long lastClosed = std::min(S.B[S.B.size() - 2].t, chartNow(S)); const auto t0c = std::chrono::steady_clock::now();
    const lqp::Bar& F = S.B.back(); const long long prev = S.B[S.B.size() - 2].t, tn = std::min(chartNow(S), F.t); bool slow = false;   // the forming candle
    for (lqn::LpWave& w : W0) { if (w.done || late) continue;   // the newest wave is first in the list
        const auto hit = [&](long long f0, long long f1, bool bigOnly, lqn::LpPt& q) { return lpHit(S, w, f0, f1, bigOnly, q); };
        auto it = std::lower_bound(S.B.begin(), S.B.end(), std::max(w.te, w.upto + 1), [](const lqp::Bar& b, long long t) { return b.t < t; });
        for (; it != S.B.end() && it->t <= lastClosed; ++it) { if (it->t > w.te + lqn::LW_LOOK_S) { w.done = true; break; }
            if (S.capNow && S.lastEvT < it->t) break;   // (1.18.1 review) the order feed is behind this candle's close: next second
            if (it->t > w.te && it != S.B.begin()) lqn::lwBar(w, (it - 1)->t, it->t, it->l, it->h, true, hit);   // (1.22.0)
            if (w.over[0] && w.over[1] && w.over[2]) { w.upto = it->t; S.recDirty = true; continue; }   // all three lines have ended: nothing to look up
            lqn::lwAdd(w, it->t, lpAt3(S, w, it->t)); S.recDirty = true; for (int k = 0; k < 3; ++k) w.tail[k].clear();   // that candle is closed now
            if (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0c).count() > 15) { late = true; break; } }
        if (w.done || w.te > F.t || F.t > w.te + lqn::LW_LOOK_S || (w.over[0] && w.over[1] && w.over[2])) { for (int k = 0; k < 3; ++k) w.tail[k].clear(); continue; }
        // (1.22.0) LIVE: what the forming candle adds, worked out again every second; over the time budget: the older waves keep what they had a second ago (encLines leaves out what is not newer than the closed candles)
        if (late || slow || tn <= 0 || (w.upto < prev && w.te <= prev)) continue;
        if (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0c).count() > 15) { slow = true; continue; }
        for (int k = 0; k < 3; ++k) w.tail[k].clear(); w.wkNow = w.wk;
        if (F.t > w.te) { lpHitNow(S, w, prev, F.t); lqn::lwBar(w, prev, F.t, F.l, F.h, false, [&](long long, long long, bool bigOnly, lqn::LpPt& q) { for (const lqn::LpPt& z : w.fHit) if (!(bigOnly && z.weak)) { q = z; return true; } return false; }); }
        lqn::lwTail(w, F.t, lpAt3(S, w, tn)); }
    for (int k = 0; k < 3; ++k) bb::bbSet(bb::key(out[k], S.sym, S.spb, S.chart), lqn::encLines(ms, W0, k));
}
// the event lines for the nightly: every decided row (once) and the LPoc changes; one writer per file in this IRT (board lock), every 5 s
void LiqProfile::events(LQState& S, long long now) {
    const std::string fx = lqFlex(); if (fx.empty() || S.root.empty() || S.symKey.empty()) { S.evBuf.clear(); S.lpNew.clear(); S.tgNew.clear(); return; }
    const std::string dir = fx + LQP_SEP "LiquidityColumn", path = dir + LQP_SEP + S.root + "-" + S.symKey + "-" + std::to_string(S.spb) + "-" + lqYmd(now) + "-events.csv";
    if (path != S.evPath) {   // a new file (start, day roll, contract): what it already holds is not written again (a restart)
        if (S.evWriter) lqDropLock(S.evPath, (const void*)&S);
        S.evPath = path; S.evWriter = false; S.evHave.clear(); S.evBuf.clear(); S.evRowsAt = -1;
        std::string old;
        if (lqRead(S.evPath, old, 4 * 1024 * 1024)) { size_t a = 0; while (a < old.size()) { size_t b = old.find('\n', a); if (b == std::string::npos) b = old.size();
            std::string l = old.substr(a, b - a); a = b + 1; while (!l.empty() && (l.back() == '\r' || l.back() == '\n')) l.pop_back();
            std::vector<std::string> f; size_t c0 = 0; for (;;) { const size_t c1 = l.find(',', c0); f.push_back(l.substr(c0, c1 == std::string::npos ? std::string::npos : c1 - c0)); if (c1 == std::string::npos || f.size() > 20) break; c0 = c1 + 1; }
            if (f[0] == "TR" && f.size() >= 11) { const int kind = f[1] == "P" ? 0 : f[1] == "T" ? 1 : 2; double lo = 0, hi = 0; long long tt = 0, tb = 0;
                if (!lqc::numD(f[3], lo) || !lqc::numD(f[4], hi) || !lqc::numL(f[9], tt) || !lqc::numL(f[10], tb) || f[6].size() != 1) continue;
                char kb[200]; std::snprintf(kb, sizeof kb, "%d|%s|%.10g|%.10g|%lld|%c|%lld", kind, f[2].c_str(), lo, hi, tt, f[6][0], tb); S.evHave.insert(kb); }
            else if (f[0] == "LP" && f.size() >= 6) S.evHave.insert("LP|" + f[1] + "|" + f[2] + "|" + f[4] + "|" + f[5]);
            else if (f[0] == "TG" && f.size() >= 7) S.evHave.insert("TG|" + f[1] + "|" + f[2] + "|" + f[3] + "|" + f[5] + "|" + f[6]); } } }   // (1.8.0)
    if (S.rowsAt != S.evRowsAt) { S.evRowsAt = S.rowsAt;   // (review) only when the rows were rebuilt
        // (review) the key carries the letter and its deciding candle: a letter that changes later (P -> B, H -> A) is written again; the nightly keeps the last
        for (const lqn::Row& r : S.rows) { if (!r.st) continue;
            char kb[200]; std::snprintf(kb, sizeof kb, "%d|%d|%.10g|%.10g|%lld|%c|%lld", r.kind, r.side, r.lo, r.hi, r.tTouch, r.st, r.tBar);
            if (!S.evHave.insert(kb).second) continue;
            S.evBuf += lqn::trLine(r, r.tBar, S.lph.dir, S.lph.org, S.lph.ext); } }
    for (const auto& e : S.lpNew) { const std::string ln = lqn::lpLine(e.first, e.second, S.lph.dir, S.lph.org, S.lph.ext);
        std::string key = "LP|" + std::to_string(e.first) + "|" + lqc::num(e.second) + "|" + lqc::num(S.lph.org) + "|" + lqc::num(S.lph.ext);
        if (S.evHave.insert(key).second) S.evBuf += ln; }
    S.lpNew.clear();
    for (const auto& e : S.tgNew) {   // (1.8.0) the TgPoc history
        std::string key = "TG|" + std::to_string(e.first) + "|" + lqc::num(e.second.first) + "|" + lqc::num(e.second.second) + "|" + lqc::num(S.tgh.org) + "|" + lqc::num(S.tgh.ext);
        if (S.evHave.insert(key).second) S.evBuf += lqn::tgLine(e.first, e.second.first, e.second.second, S.tgh.dir, S.tgh.org, S.tgh.ext); }
    S.tgNew.clear();
    if (S.evHave.size() > 50000) S.evHave.clear();
    const long long ms = lqMs(); if (ms - S.evMs < 5000 && ms >= S.evMs) return; S.evMs = ms;
    S.evWriter = lqTakeLock(S.evPath, (const void*)&S, ms);
    if (!S.evWriter) { S.evBuf.clear(); return; }   // another chart of this contract writes it
    if (S.evBuf.empty()) return;
    lqMkdir(fx); lqMkdir(dir);
    FILE* f = std::fopen(S.evPath.c_str(), "ab"); if (!f) { ++S.evFails; if (S.evBuf.size() > 1000000) S.evBuf.clear(); return; }
    const bool ok = std::fwrite(S.evBuf.data(), 1, S.evBuf.size(), f) == S.evBuf.size() && std::fflush(f) == 0; std::fclose(f);
    if (ok) { for (char ch : S.evBuf) if (ch == '\n') ++S.evLines; S.evBuf.clear(); } else { ++S.evFails; if (S.evBuf.size() > 1000000) S.evBuf.clear(); }
}
static const COLOR LC_H3 = 0x001D4ED8, LC_H3T = 0x0093B4FF, LC_REG_G = 0x0016422A, LC_REG_R = 0x004E1E25;   // (1.11.1, Rassul 2026-12-15 14:21 CT "Yes" to "regular rows faint green for bids / faint red for offers") bids faint green, offers faint red
// was static const COLOR LC_H3 = 0x001D4ED8, LC_H3T = 0x0093B4FF, LC_REG = 0x002F2A45;   // (1.11.0) the 3-hour rows (Price Wave's 3H line blue), their labels, the regular rows (faint violet-grey)
static const COLOR LC_VIOLET = 0x006A55B8, LC_VIOLET_DIM = 0x00403560, LC_LPOC = 0x00A78BFA, LC_RATIO = 0x00C4B5FD, LC_HEAD = 0x00E6E8EC,
                   LC_MUT = 0x008A909C, LC_SEP = 0x002C313D, LC_LINE = 0x004B5563;
// (1.18.0) LRA_LQR_: the big orders resting now (a shut market: at the last candle's end), at most once a second (board's own pace). No order record of that time = an
// empty list with its stamp: the Levels column keeps the room and shows none
void LiqProfile::restPost(LQState& S, long long ms) {
    const std::string k = bb::key("LRA_LQR_", S.sym, S.spb, S.chart); if (S.B.size() < 2 || !(S.tick > 0)) { bb::bbSet(k, std::to_string(ms) + "|0|0|0|"); S.restN = -1; return; }
    const long long t = std::min(chartNow(S), S.B.back().t); double sum = 0; size_t n = 0;
    for (size_t i = S.B.size() - 1; i > 0 && n < 13; --i, ++n) { const lqp::Bar& b = S.B[i]; const double pc = S.B[i - 1].c; sum += std::max(b.h - b.l, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); }
    const auto on = [t](const std::set<long long>& H) { const auto it = H.lower_bound(t / 60 - 3); return it != H.end() && *it <= t / 60; };
    S.trk.sortSegs(); std::vector<lqn::RestO> at; const bool a = on(S.heart); if (!a) lwHistory(S); const bool b = !a && on(S.hHeart);   // (review) a shut market: the older days' files (loaded once)
    if (a) at = lqn::restingAt(S.trk.segs, &S.trk.live, S.trk, S.tick, t); else if (b) at = lqn::restingAt(S.hSegs, nullptr, S.trk, S.tick, t);
    S.restN = a || b ? (int)at.size() : -1; S.restT = t;
    bb::bbSet(k, lqn::encRest(ms, a || b ? t : 0, S.trk.big, n ? sum / (double)n : 0.0, at, S.tick, S.B.back().c));
}
// (LiquidityColumn 1.23.0, Rassul 2026-12-30 07:29 - 07:52 CT, mockup liquidity_profile_session_minimum.html) THE LIQUIDITY PROFILE (lqn::profBars): between the last candle and the Levels column, the bars at the
// column pointing toward price. It only uses the free room there (the chart's Right Margin): under 56 px nothing is drawn, and with the last candle off the screen nothing either. The rows it takes go to
// LRA_LQF_ "<ms>|<left>|<right>|<left>,<top>,<bottom>;..." (a bar with its ratio) so the Session VWAP's "VWAP 50" label and the Limit Profile's lines keep off them; LRA_LQM_ "<ms>|<px>" asks the Limit Profile for that much more right margin
static COLOR lqLvCol(const std::string& n) {   // the key levels' own colours (lsLimitProfile klColor), light enough for the dark bars
    const std::string f = n.substr(0, 2);
    if (n == "PS") return 0x004ADE80; if (n == "CR") return 0x00F87171;
    if (f == "PF") return 0x002DD4BF; if (f == "PD") return 0x00FFB020; if (f == "PW" || f == "CW") return 0x0093C5FD; if (f == "ON" || f == "Ph") return 0x00D1D5DB;
    if (f == "Lo") return 0x00FCD34D; if (f == "As" || f == "AH" || f == "AL") return 0x00D8C7FF; if (f == "DP") return 0x0067E8F9; if (f == "WP") return 0x00E8D5B0; if (f == "VA" || f == "R1" || f == "R2") return 0x00FCA5A5; if (f == "S1" || f == "S2") return 0x0086EFAC;
    return 0x00E6E8EC; }
// (1.24.0) the touches, every quarter of a second (calc and draw): how far price traded since the last pass
void LiqProfile::touchStep(LQState& S, bool draw) {
    if (!S.pfOn) return;   // (1.25.0)
    if (S.spb == 180 && S.tzSet) S.tc.least = lqn::profLeast(S.mkt, S.trk, std::max(S.lastEvT, chartNow(S)));
    const long long ms = lqMs(); if (S.spb != 180 || S.capNow || !S.tzSet || (!draw && ms - S.tcMs < 250 && ms >= S.tcMs)) return; S.tcMs = ms;
    if (std::isfinite(S.tcPx)) { S.tc.step(S.trk, S.tick, S.tcPx, std::isfinite(S.tcLo) ? S.tcLo : S.tcPx, std::isfinite(S.tcHi) ? S.tcHi : S.tcPx, S.tcAtr, std::max(S.lastEvT, chartNow(S))); S.tcLo = S.tcHi = S.tcPx; } }
void LiqProfile::drawProfile(LQState& S) {
    S.pf = lqn::PfOut(); S.pfRoom = -1; const long long ms = lqMs(); std::string post;
    const std::string key = S.sym.empty() ? std::string() : bb::key("LRA_LQF_", S.sym, S.spb, S.chart);
    const auto done = [&](const std::string& why) { S.pfWhy = why; if (key.empty() || (post == S.pfPost && ms - S.pfMs < 1000 && ms >= S.pfMs)) return; S.pfPost = post; S.pfMs = ms; bb::bbSet(key, post.empty() ? post : std::to_string(ms) + "|" + post); };
    if (!key.empty() && !S.blocked && !S.dboDead && (S.pfAskMs < 0 || ms - S.pfAskMs >= 60000 || ms < S.pfAskMs)) { S.pfAskMs = ms; bb::bbSet(bb::key("LRA_LQM_", S.sym, S.spb, S.chart), std::to_string(ms) + "|" + std::to_string(lqn::PF_WANT_MORE)); }
    if (S.B.size() < 14 || !(S.tick > 0)) { done("no candles yet"); return; }
    const long nb = getBarCount(); int vs = 0, ve = -1; if (nb < 2 || getVisibleBars(&vs, &ve) != RTX_OK || ve != (int)nb - 1) { done("the last candle is off the screen"); return; }
    RCT pane; pane.getPaneRect(false); RCT scale; scale.getScaleRect(); int axisR = (int)pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
    S.mpeers.step(S.sym, S.spb, S.chart, ms, 0u);
    cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR; in.levels = S.mpeers.on[cb::LEVELS]; in.levelsW = S.mpeers.w[cb::LEVELS]; in.delta = S.mpeers.on[cb::DELTA]; in.deltaW = S.mpeers.w[cb::DELTA];
    in.dealer = S.mpeers.on[cb::DEALER]; in.dealerW = S.mpeers.w[cb::DEALER]; in.big = S.mpeers.on[cb::BIG]; in.bigW = S.mpeers.w[cb::BIG];
    const cb::Layout Lc = cb::layout(in); int right = axisR; if (Lc.ok && Lc.margin > 0) right = Lc.priceRight + cb::GAP_PX;   // the left edge of the Levels column
    PNT pe; pe.set((int)nb - 1, 0.0f, kBarRight);
    lqn::PfIn I; I.L = (int)pe.h + 8; I.R = right - 4; I.top = (int)pane.top + 2; I.bot = (int)pane.bottom - 2; I.tick = S.tick; I.last = S.B.back().c; S.pfRoom = I.R - I.L;
    {   std::string v; bb::Rect r; const int l = std::max(I.L, I.R - lqn::PF_MAX_W);   // the calendar box at the top (lsEventCal's LRA_ECR_, as Price Wave reads it): the bars start under it
        if (bb::bbGet(bb::key("LRA_ECR_", S.sym, S.spb, S.chart), v) && !v.empty() && bb::decBanner(v, -1, r) && r.r > l && r.l < I.R && r.b > I.top && r.b < (I.top + I.bot) / 2) I.top = r.b + 2; }
    const long long t = std::min(chartNow(S), S.B.back().t); { double sum = 0; int n = 0; for (size_t i = S.B.size() - 1; i > 0 && n < 13; --i, ++n) { const lqp::Bar& b = S.B[i]; const double pc = S.B[i - 1].c; sum += std::max(b.h - b.l, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); } I.atr = n ? sum / n : 0; }
    const auto on = [t](const std::set<long long>& H) { const auto it = H.lower_bound(t / 60 - 3); return it != H.end() && *it <= t / 60; }; const bool a = on(S.heart); if (!a) lwHistory(S);   // a shut market after a restart: the day's files, as the Levels column's bars (restPost)
    if (!a && !on(S.hHeart)) { done(S.blocked ? "MBO not opened" : S.dboDead ? "MBO feed fault" : "no order record of the last candle"); return; }
    const long long least = lqn::profLeast(S.mkt, S.trk, t); S.tc.least = least; S.pfLeast = least;
    if (a) { S.trk.sortSegs(); I.o = lqn::ordersAt(S.trk.segs, &S.trk.live, S.trk, S.tick, t, least); } else I.o = lqn::ordersAt(S.hSegs, nullptr, S.trk, S.tick, t, least); I.norm = S.trk.normAt(t, false);
    {   const long long tb = t - lqn::PF_BACK_S;   // (1.24.0) 15 minutes ago: only in one unbroken feed, and past the first 10 minutes of it (orders not heard of since a restart); a shut market: no arrows
        if (a && S.bookFrom > 0 && tb >= S.bookFrom + lqp::UNCONF_S) { I.cmp = std::max(least, lqn::profLeast(S.mkt, S.trk, tb)); I.back = true; I.was = lqn::ordersAt(S.trk.segs, &S.trk.live, S.trk, S.tick, tb, I.cmp, t); } }
    for (const char* k : { "LRA_PCB_", "LRA_OPZ_" }) {   // first in the list (a bar at both shows them): the day's PS / CR (the Limit Profile's), then the pullback's (the Options Profile's): "<ms>|<CR>|<PS>|<ATR>", up to 2 hours old as the Limit Profile reads it
        std::string v; long long pm = 0; double cr = 0, ps = 0, a = 0; char tail = 0; if (!bb::bbGet(bb::key(k, S.sym, S.spb, S.chart), v) || v.size() >= 160 || std::sscanf(v.c_str(), "%lld|%lf|%lf|%lf%c", &pm, &cr, &ps, &a, &tail) != 4 || pm > ms || ms - pm > 7200000LL) continue;
        for (int w = 0; w < 2; ++w) { const double q = w ? cr : ps; if (!std::isfinite(q) || !(q > 0)) continue; lqn::PfLv l; l.name = w ? "CR" : "PS"; l.px = q; I.lv.push_back(l); } }
    for (const pfb::Level& x : S.lvLevels) { if (x.name.empty() || x.name.compare(0, 4, "VWAP") == 0) continue; lqn::PfLv l; l.name = x.name; l.px = x.px; I.lv.push_back(l); }
    S.tcAtr = I.atr; touchStep(S, true); if (a) I.tc = lqn::touchView(S.tc, I.o);   // (1.24.0) held / refilled / filled / pulled: only from the live feed
    S.pf = lqn::profBars(I, [this](double px) { return (int)getVerticalDrawPosition((float)px); }, [this](const std::string& x) { return lcTextW(x, 10, true); });
    static const COLOR P1 = 0x006B21A8, P2 = 0x002E1248, P3 = 0x00A855F7, C1 = 0x000E7490, C2 = 0x00062A36, C3 = 0x0022D3EE, WH = 0x00FFFFFF;
    int lm = I.R; for (const lqn::PfBar& b : S.pf.b) { const COLOR f1 = b.poc ? C1 : P1, f2 = b.poc ? C2 : P2, f3 = b.ghost ? 0x006B7280 : b.poc ? C3 : P3; const int yc = (b.y0 + b.y1) / 2;
        if (!b.ghost) { if (b.xs > b.x0) lcBox(b.x0, b.y0, b.xs, b.y1, f2); lcBox(b.xs, b.y0, b.x1, b.y1, f1); }
        lcSeg(b.x0, b.y0, b.x1, b.y0, f3, 1); lcSeg(b.x0, b.y1, b.x1, b.y1, f3, 1); lcSeg(b.x0, b.y0, b.x0, b.y1, f3, 1); lcSeg(b.x1, b.y0, b.x1, b.y1, f3, 1);
        lcBox(b.x0, b.y0, b.x0 + lqn::PF_STRIP - 1, b.y1 + 1, b.side == 1 ? 0x0022C55E : 0x00EF4444);   // (1.24.0) "its just a little strip": bids green, offers red
        if (!b.amt.empty()) lcText(b.x0 + lqn::PF_PAD + lqn::PF_STRIP, yc, b.amt, b.ghost ? 0x009CA3AF : WH, 10, true, 0);
        if (b.let) lcText(b.x0 + 2 * lqn::PF_PAD + lqn::PF_STRIP + lcTextW(b.amt, 10, true), yc, std::string(1, b.let), b.ghost ? 0x00D1D5DB : WH, 10, true, 0);   // (1.24.0) H R F P
        if (b.grow && !b.amt.empty()) { const int cx = b.x0 + lqn::PF_PAD + lqn::PF_STRIP + lcTextW(b.amt, 10, true) + 8; for (int k = 0; k < 4; ++k) { const int yy = b.grow > 0 ? yc - 2 + k : yc + 2 - k; lcSeg(cx - k, yy, cx + k + 1, yy, WH, 1); } }   // (1.24.0) "keep it small": 7 x 4 px
        if (b.cap) for (int k = 1; k <= lqn::PF_PAD - 1; ++k) { const int h = (b.y1 - b.y0) * (lqn::PF_PAD - 1 - k) / (2 * (lqn::PF_PAD - 1)); lcSeg(b.x0 - k, yc - h, b.x0 - k, yc + h + 1, f3, 1); }   // its left end pointed: longer than drawn
        if (!b.name.empty()) lcText(b.x1 - lqn::PF_PAD, yc, b.name, lqLvCol(b.name), 10, true, 1);
        if (!b.rat.empty()) lcText(b.x0 - lqn::PF_PAD - (b.cap ? lqn::PF_PAD : 0), yc, b.rat, WH, 10, true, 1);
        if (post.size() < 4000) { const int l = b.x0 - (b.cap ? lqn::PF_PAD : 0) - (b.rat.empty() ? 0 : lqn::PF_PAD + lcTextW(b.rat, 10, true)); lm = std::min(lm, l); char q[64]; std::snprintf(q, sizeof q, "%s%d,%d,%d", post.empty() ? "" : ";", l, b.y0, b.y1); post += q; } }
    if (!post.empty()) post = std::to_string(lm) + "|" + std::to_string(I.R) + "|" + post;
    done(S.pf.why);
}
void LiqProfile::drawColumn(LQState& S) {
    S.colBoxes = 0; S.colSkipped = 0; S.colGone = 0; S.h3Drawn = S.h3Arrows = S.h3Skipped = S.regDrawn = S.regHidden = 0; S.lpocDrawn = false; S.lpocWhy = "-"; S.tgDrawn = false; S.tgWhy = std::isfinite(S.tgNow.px) ? "-" : "none";
    if (S.spb == 180) { S.needPx = 0; S.colPlace = "in the Levels column (Limit Profile 3.0.0+)"; S.lpocWhy = S.tgWhy = "drawn by Price Wave"; profileParm(S); if (S.pfOn) drawProfile(S); else { S.pf = lqn::PfOut(); S.pfRoom = -1; S.pfWhy = "off (Show liquidity profile: " + S.pfParm + ")"; } return; }   // (1.18.0) no column of its own on the 3-minute chart; (1.23.0) the liquidity profile
    RCT pane; pane.getPaneRect(false);
    const int top = (int)pane.top, bot = (int)pane.bottom;
    bb::Rect R; std::string v;
    bool slot = !S.sym.empty() && bb::bbGet(bb::key("LRA_LCR_", S.sym, S.spb, S.chart), v) && bb::decBanner(v, -1, R) && R.r - R.l >= 90 && R.l > (int)pane.left && R.r <= (int)pane.right + 1;
    if (slot) { S.needPx = 0; S.colPlace = "Limit Profile slot " + std::to_string(R.l) + "-" + std::to_string(R.r); }
    else if (S.spb >= lqp::HTF_SPB) {   // (1.10.0, Rassul 2026-12-15 "Its own space at the right") a 3-hour chart has no Limit Profile: the column asks the
        // chart for its own right margin (applyMargin, from calc) and draws in it, between the last candle and the price scale
        RCT scale; scale.getScaleRect(); int axisR = (int)pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
        // (review M2) another indicator's column at the right (it owns OPT_RIGHT_MARGIN): stand down, never fight it for the margin
        S.mpeers.step(S.sym, S.spb, S.chart, lqMs(), 0u); S.mPeerWhy.clear();
        { static const char* const nm[] = { "Liquidity Profile", "Limit Profile levels", "Delta Profile", "Limit Profile", "big prints" };
          for (int c = 0; c < cb::NCOL; ++c) if (S.mpeers.on[c] && S.mpeers.w[c] > 0) { S.mPeerWhy = nm[c]; break; } }
        if (!S.mPeerWhy.empty()) { S.needPx = 0; S.colPlace = "no room: the " + S.mPeerWhy + " column owns the right side of this chart"; return; }
        // (review M2) its own space leaves room for Price Wave HTF's key-level labels (drawn from 8 px right of the last candle)
        S.needPx = LQC_COL_W + LQC_GAP + LQC_HTF_LBL;
        { int ppb = (int)getPixelsPerBar(); if (ppb > 0) S.mppb = ppb; else if (getChartOption(OPT_PIXELS_PER_BAR, &ppb) == RTX_OK && ppb > 0) S.mppb = ppb; }   // (review H3) the bar width: available while drawing
        int cur = -1; if (getChartOption(OPT_RIGHT_MARGIN, &cur) == RTX_OK) S.mRead = cur;
        const long nb = getBarCount(); int vs = 0, ve = -1; S.mGap = -1;
        if (nb > 1 && getVisibleBars(&vs, &ve) == RTX_OK && ve == (int)nb - 1) { PNT pe; pe.set((int)nb - 1, 0.0f, kBarRight); S.mGap = axisR - pe.h; S.mprobe.observe(S.mRead, S.mppb, S.mGap); }
        if (S.mGap >= 0 && S.mGap < S.needPx - 10) { S.colPlace = "making room: asked for a " + std::to_string(S.needPx) + " px right margin (gap " + std::to_string(S.mGap) + " px)"; return; }
        R.l = axisR - LQC_COL_W; R.r = axisR; R.t = (int)pane.top; R.b = (int)pane.bottom; slot = R.l > (int)pane.left + 60;
        if (!slot) { S.colPlace = "no room on this chart"; return; }
        S.colPlace = "own space (3-hour) " + std::to_string(R.l) + "-" + std::to_string(R.r) + (S.mGap < 0 ? std::string(" (last candle off screen)") : std::string()); }
    else { S.needPx = 0; S.colPlace = "no slot (no Limit Profile 2.94.0+ or no room): nothing drawn"; return; }
    const int L = R.l, Rt = R.r, W = Rt - L, zf = 10, th = zf + 4;
    const COLOR bg = getBackgroundColor();
    lcBox(L, top, Rt, bot, bg);
    lcSeg(L, top, L, bot, LC_SEP, 1);
    lcText(L + W / 2, top + 4 + th / 2, "< Liquidity", LC_HEAD, zf, true, 2);
    const int y2 = top + 4 + th + th / 2, y3 = y2 + th; int yTop = top + 3 * th + 8;   // (1.8.0) yTop moves down a row when the TgPoc needs its own header line
    int yBot = bot;
    if (!S.colOk) {   // why there is no Rly / Cob column yet; (1.11.0) the level, 3-hour and regular rows still show under it
        const std::string why = S.blocked ? std::string("MBO not opened") : S.dboDead ? std::string("MBO feed fault") : S.tools.empty() ? std::string("no Rly / Cob")   // (1.11.0 review S3) the feed first
                              : (S.lastEventMs < 0 && S.trk.segs.empty()) ? std::string("no order data yet") : std::string("pullback not started");
        lcText(L + W / 2, y2, lcFit(why, zf, false, W - 6), LC_MUT, zf, false, 2); }
    else {
        const lqc::Col& c = S.col; const lqc::View& w = S.view; const int dec = lqc::decimalsOf(S.tick);
        lcText(L + W / 2, y2, lcFit(std::string(c.dir > 0 ? "Up " : "Down ") + lqc::hm12(c.t2) + (c.frozen ? " broken" : ""), zf, false, W - 6), LC_MUT, zf, false, 2);
        {   // (1.8.0) "LPoc 5.5725 \xB7 TgPoc 5.6115" on one line when it fits the column, else the TgPoc on its own line under it
            const std::string lp = std::isfinite(w.lpoc) ? "LPoc " + lqc::priceText(w.lpoc, dec) : std::string(), tg = std::isfinite(S.tgNow.px) && S.spb != 180 ? "TgPoc " + lqc::priceText(S.tgNow.px, dec) : std::string();   // (1.17.0, Rassul 2026-12-26 15:22 CT "yes remove it") the 3-minute chart: T1 / T2 are the targets
            const std::string one = lp + (!lp.empty() && !tg.empty() ? std::string(" \xB7 ") : std::string()) + tg;
            if (!one.empty() && lcTextW(one, zf, true) <= W - 6) lcText(L + W / 2, y3, one, LC_LPOC, zf, true, 2);
            else if (!one.empty()) { if (!lp.empty()) lcText(L + W / 2, y3, lcFit(lp, zf, true, W - 6), LC_LPOC, zf, true, 2);
                if (!tg.empty()) { const int y4 = lp.empty() ? y3 : y3 + th; lcText(L + W / 2, y4, lcFit(tg, zf, true, W - 6), LC_LPOC, zf, true, 2); if (!lp.empty()) yTop += th; } } }
        const bool lowCover = c.cover < 0.8;
        if (lowCover) { yBot = bot - th - 4;   // the cover line has its own row: no bar under it
            char cb2[48]; std::snprintf(cb2, sizeof cb2, "MBO %d%% of pullback", (int)std::lround(c.cover * 100));
            lcText(L + W / 2, bot - 2 - th / 2, lcFit(cb2, zf, false, W - 6), LC_MUT, zf, false, 2); } }
    auto Y = [this](double px) { return (int)getVerticalDrawPosition((float)px); };
    if (S.colOk) { const int ya = Y(S.col.ext), yb = Y(S.col.org); const int a = std::max(yTop, std::min(ya, yb)), b = std::min(yBot, std::max(ya, yb));
        if (b > a) lcSeg(Rt - 3, a, Rt - 3, b, LC_LINE, 1); }
    struct Used { int l, t, r, b; };
    std::vector<Used> used; used.reserve(S.rows.size() * 2 + S.reg.size() + S.h3.r.size() * 2 + 2);
    auto clash = [&used](const Used& u) { for (const Used& q : used) if (u.l < q.r && q.l < u.r && u.t < q.b && q.t < u.b) return true; return false; };
    const int xR = Rt - 6, room = std::max(0, W - 70);
    // (1.11.0, Rassul 2026-12-15 08:19 "build out the htf liquidity on the ltf which should be blue", mockup liquidity-layers v1.0) THE 3-HOUR ROWS
    // (3-minute charts): a row off the pane = an arrow row at the column's top / bottom (the nearest 3 each side, their rows reserved); a row on
    // the pane = a blue bar at its prices BEHIND the column's own rows (solid while big orders rest there, hollow when none / decided, a white
    // outline while price is in it), its lots inside and "3H 1.7x" / "3H LPoc 2.0x" / "3H T 2.9x" left of it where the column's rows leave room
    struct H3Box { int x0, t0, t1; std::string lab, in; };
    std::vector<H3Box> h3b; std::vector<const lqn::H3Row*> h3up, h3dn; const int dec = lqc::decimalsOf(S.tick);
    // (1.11.0 review L6) a 3-hour post older than 15 min is not drawn even when calc has stopped re-reading it
    if (S.spb < lqp::HTF_SPB && S.h3.ok && !S.h3.r.empty() && S.h3.ms >= 0 && lqMs() - S.h3.ms <= 900000) {
        std::vector<const lqn::H3Row*> in;
        for (const lqn::H3Row& r : S.h3.r) { const int ya = Y(r.hi), yb = Y(r.lo);   // (review L1) a row with under 6 px on the rows' part of the pane = an arrow
            if (std::max(ya, yb) < yTop + 6) h3up.push_back(&r); else if (std::min(ya, yb) > yBot - 6) h3dn.push_back(&r); else in.push_back(&r); }
        std::sort(h3up.begin(), h3up.end(), [](const lqn::H3Row* a, const lqn::H3Row* b) { return a->lo < b->lo; });   // the nearest first
        std::sort(h3dn.begin(), h3dn.end(), [](const lqn::H3Row* a, const lqn::H3Row* b) { return a->hi > b->hi; });
        double mx = 0; for (const lqn::H3Row* r : in) mx = std::max(mx, r->ratio);
        for (const lqn::H3Row* r : in) {
            const int ya = Y(r->hi), yb = Y(r->lo); int t0 = std::max(yTop, std::min(ya, yb)) + 1, t1 = std::min(yBot, std::max(ya, yb)) - 1;
            if (t1 < t0) { ++S.h3Skipped; continue; }
            const std::string inner = lqn::lots(r->lots), lab = lqn::h3Label(*r); const int tw = lcTextW(inner, zf, false), lw = lcTextW(lab, zf, true);
            const int room3 = std::max(tw + 8, std::min(room, xR - (L + 2) - lw - 3));   // its label fits left of it ("3H LPoc 2.0x" is wider than the rows' 70 px)
            const int len = std::min(room3, std::max(lqc::barLen(r->ratio, mx, room3), tw + 8)); if (len < 1) { ++S.h3Skipped; continue; }
            const int x0 = xR - len;
            if (r->lots > 0 && !r->st) lcBox(x0, t0, xR, t1 + 1, LC_H3);
            else { RCT rc; rc.set(lqC(x0), lqC(t0), lqC(xR), lqC(t1 + 1)); setPen(LC_H3, 1, P_SOLID); rc.draw(1, LC_H3, LC_H3, DRAW_OPAQUE, PAT_HOLLOW); }
            if (r->during) { RCT rc; rc.set(lqC(x0), lqC(t0), lqC(xR), lqC(t1 + 1)); setPen(LC_HEAD, 2, P_SOLID); rc.draw(1, LC_HEAD, LC_HEAD, DRAW_OPAQUE, PAT_HOLLOW); }
            h3b.push_back(H3Box{ x0, t0, t1, lab, inner }); ++S.h3Drawn; } }
    // (1.7.0) every row at its price: the pullback and target boxes (purple; a target dimmed once the run started), the level rows (green bids /
    // red offers); inside: lots resting now and since when, or during a touch the lots filled / pulled so far (white outline), or after it the
    // letter's lots; the label left of the row
    double maxR = 0; for (const lqn::Row& r : S.rows) if (lqn::inPlay(r)) maxR = std::max(maxR, r.ratio);   // (1.11.0) the bars scale to the rows drawn
    for (const lqn::Row& r : S.rows) {
        if (!lqn::inPlay(r)) { ++S.colGone; continue; }   // (LiquidityColumn 1.11.0, Rassul 2026-12-18 08:17 / 08:24 CT) only liquidity still in play: no B / P / ? rows, no row whose orders all left
        const int ya = Y(r.hi), yb = Y(r.lo);
        if (std::max(ya, yb) < yTop || std::min(ya, yb) > yBot) continue;
        int t0 = std::max(yTop, std::min(ya, yb)) + 1, t1 = std::min(yBot, std::max(ya, yb)) - 1; if (t1 < t0) t1 = t0;
        std::string in = lcNoAmPm(lqn::inside(r)); int tw = lcTextW(in, zf, false);   // (1.13.0) no AM / PM inside a row
        if (tw + 8 > room) { in = lcFit(in, zf, false, room - 8); tw = lcTextW(in, zf, false); }
        const int len = std::min(room, std::max(lqc::barLen(r.ratio, maxR, room), tw + 8)); if (len < 1) continue;
        const int x0 = xR - len, ym = (t0 + t1) / 2;
        const bool sup = lqn::support(r), won = r.st == 'A' || r.st == 'H', lvl = r.kind == lqn::LV;
        COLOR ink = lvl ? (sup ? C_TX_G : C_TX_R) : r.dim ? LC_MUT : LC_RATIO, txt = LC_HEAD;
        RCT rc; rc.set(lqC(x0), lqC(t0), lqC(xR), lqC(t1 + 1));
        if (r.st) {   // decided: the outline (green / red when it held, grey when it broke or the feed was dark), the letter's colour
            const COLOR oc = r.st == '?' || !won ? C_TR_X : sup ? C_TR_G : C_TR_R; ink = r.st == '?' || !won ? C_TAG : sup ? C_TX_G : C_TX_R; txt = ink;
            setPen(oc, 1, P_SOLID); rc.draw(1, oc, oc, DRAW_OPAQUE, PAT_HOLLOW);
        } else if (r.rest.lots > 0 || r.during) {
            const COLOR fc = lvl ? (sup ? C_TR_G : C_TR_R) : r.dim ? LC_VIOLET_DIM : LC_VIOLET;
            if (r.rest.lots > 0) lcBox(x0, t0, xR, t1 + 1, fc);
            else { setPen(lvl ? ink : C_VIOLET_EDGE, 1, P_SOLID); rc.draw(1, fc, fc, DRAW_OPAQUE, PAT_HOLLOW); txt = LC_MUT; }
            if (r.during) { setPen(LC_HEAD, 2, P_SOLID); rc.draw(1, LC_HEAD, LC_HEAD, DRAW_OPAQUE, PAT_HOLLOW); txt = LC_HEAD; }
        } else {   // nothing rests there now: hollow, its line left
            const COLOR oc = lvl ? ink : C_VIOLET_EDGE; setPen(oc, 1, P_SOLID); rc.draw(1, oc, oc, DRAW_OPAQUE, PAT_HOLLOW); txt = LC_MUT; }
        used.push_back(Used{ x0, t0, xR, t1 + 1 }); ++S.colBoxes;
        if (t1 + 1 - t0 >= 11) lcText(xR - 3, ym, in, txt, zf, false, 1); else ++S.colSkipped;
        const std::string lab = lqn::label(r); const int lw = lcTextW(lab, zf, true);
        const Used u{ x0 - 3 - lw, ym - 7, x0 - 2, ym + 7 };
        if (u.l < L + 2 || u.t < yTop || u.b > yBot || clash(u)) ++S.colSkipped;
        else { used.push_back(u); lcText(x0 - 3, ym, lab, ink, zf, true, 1); }
    }
    // (1.11.0) the 3-hour rows' lots and labels where the column's own rows leave room: at the bar's middle, else near its top / bottom
    for (const H3Box& b : h3b) {
        const int tw = lcTextW(b.in, zf, false), lw = lcTextW(b.lab, zf, true);
        bool inDone = false, labDone = false;
        for (const int ym : { (b.t0 + b.t1) / 2, b.t0 + 8, b.t1 - 8 }) {
            if (ym - 7 < b.t0 - 1 || ym + 7 > b.t1 + 2 || ym - 7 < yTop || ym + 7 > yBot) continue;
            if (!inDone && b.t1 + 1 - b.t0 >= 11) { const Used u{ xR - 3 - tw, ym - 7, xR, ym + 7 }; if (!clash(u)) { lcText(xR - 3, ym, b.in, LC_HEAD, zf, false, 1); used.push_back(Used{ xR - 3 - tw, ym - 14, xR, ym + 7 }); inDone = true; } }   // (review B1) reserved, with the text's full height (lcText draws a little above y)
            if (!labDone) { const Used u{ b.x0 - 3 - lw, ym - 7, b.x0 - 2, ym + 7 }; if (u.l >= L + 2 && !clash(u)) { used.push_back(u); lcText(b.x0 - 3, ym, b.lab, LC_H3T, zf, true, 1); labDone = true; } }
            if (inDone && labDone) break; }
        if (!labDone) ++S.h3Skipped; }
    // (review B2) the arrow rows for the 3-hour rows off the pane: after the column's own rows, each in a free 13 px slot from the top (bottom)
    // inward, never over a row; no slot = left out (counted)
    {   const int ah = 13; int nUp = 0, nDn = 0;
        auto slot = [&](int y0, int step) { for (int k = 0; k < 3; ++k) { const int yy = y0 + step * k * (ah + 2); if (yy < yTop || yy + ah > yBot) break; const Used u{ L + 4, yy, Rt - 4, yy + ah }; if (!clash(u)) return yy; } return INT_MIN; };
        for (const lqn::H3Row* r : h3up) { int yy = INT_MIN; if (nUp < 3) yy = slot(yTop + 1, 1); if (yy == INT_MIN) { ++S.h3Skipped; continue; }
            lcBox(L + 4, yy, Rt - 4, yy + ah, LC_H3); lcText(L + 7, yy + ah / 2, lcFit(lqn::h3Arrow(*r, true, dec), zf, true, W - 14), LC_HEAD, zf, true, 0); used.push_back(Used{ L + 4, yy, Rt - 4, yy + ah }); ++S.h3Arrows; ++nUp; }
        for (const lqn::H3Row* r : h3dn) { int yy = INT_MIN; if (nDn < 3) yy = slot(yBot - ah - 1, -1); if (yy == INT_MIN) { ++S.h3Skipped; continue; }
            lcBox(L + 4, yy, Rt - 4, yy + ah, LC_H3); lcText(L + 7, yy + ah / 2, lcFit(lqn::h3Arrow(*r, false, dec), zf, true, W - 14), LC_HEAD, zf, true, 0); used.push_back(Used{ L + 4, yy, Rt - 4, yy + ah }); ++S.h3Arrows; ++nDn; } }
    // (1.11.0, Rassul 08:19 "i want to see other liquidity levels , perhaps in a lighter shade just to know the liquidity at various levels") THE
    // REGULAR ROWS: the biggest RG_SHOW clusters on the pane, faint violet-grey, "lots \xB7 since" only (no ratio, no label); never over another
    // row (moved up to 12 px, else left out); at least 12 px tall so the text fits
    S.regDrawn = S.regHidden = 0;
    if (!S.reg.empty()) {
        long long mxL = 1; int nIn = 0;
        std::vector<const lqn::Row*> vis;
        for (const lqn::Row& r : S.reg) { const int ya = Y(r.hi), yb = Y(r.lo), ym = (ya + yb) / 2; if (ym < yTop + 6 || ym > yBot - 6) continue;
            vis.push_back(&r); mxL = std::max(mxL, r.rest.lots); if (++nIn >= lqn::RG_SHOW) break; }
        for (const lqn::Row* r : vis) {
            const int ya = Y(r->hi), yb = Y(r->lo); int t0 = std::min(ya, yb), t1 = std::max(ya, yb);
            if (t1 - t0 < 12) { const int m = (t0 + t1) / 2; t0 = m - 6; t1 = m + 6; }
            const std::string in = lcFit(lcNoAmPm(lqn::inside(*r)), zf, false, std::max(10, room - 8)); const int tw = lcTextW(in, zf, false);   // (review L10) fitted to the slot
            const int len = std::min(room, std::max(tw + 8, (int)std::lround(0.6 * room * (double)r->rest.lots / (double)mxL)));
            const int x0 = xR - len; bool ok = false;
            for (const int dy : { 0, -4, 4, -8, 8, -12, 12 }) { const Used u{ x0, t0 + dy, xR, t1 + dy };
                if (u.t < yTop || u.b > yBot || clash(u)) continue;
                t0 += dy; t1 += dy; ok = true; break; }
            if (!ok) { ++S.regHidden; continue; }
            lcBox(x0, t0, xR, t1, r->side ? LC_REG_G : LC_REG_R); used.push_back(Used{ x0, t0, xR, t1 });   // (1.11.1) side 1 = bid
            lcText(xR - 3, (t0 + t1) / 2, in, LC_MUT, zf, false, 1); ++S.regDrawn; } }
    // (LiquidityColumn 1.12.0, Rassul 2026-12-18 18:36-19:05 CT "have the put support and call resistance also in the liqudiity column", "make the
    // cr and ps more compact and it can be justified on the left side", "just keep PS and CR with the level on top and the ratio and number below")
    // PUT SUPPORT / CALL RESISTANCE: two compact labels, flush left in the column: the PS / CR badge and the level on top, "1.2x +225" below
    // starting under the badge (19:15 "move the ratio to the left ... aligne to the left , no black space")
    // (the pace ratio, the contracts added since the extreme); the ratio in the badge's colour when that side is Building. A label that would sit
    // on a row or the other label steps away (CR up, PS down, up to 40 px) with a leader to its price; no room = not drawn (counted)
    S.optDrawn = S.optMoved = S.optHidden = 0;
    if (LQC_OPT_ON && S.colOk && S.spb < lqp::HTF_SPB) {
        const lqc::Col& oc = S.col; double price = 0, atr = 0;
        if (!S.B.empty()) { price = S.B.back().c; size_t n = 0; double sum = 0;
            for (size_t i = S.B.size() - 1; i > 0 && n < 13; --i, ++n) { const lqp::Bar& b = S.B[i]; const double pc = S.B[i - 1].c; sum += std::max(b.h - b.l, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); }
            if (n > 0) atr = sum / (double)n; }
        const double pad = lqo::PAD_ATR * atr, tk = S.tick > 0 ? S.tick : 0.01, pxKey = std::round(price / tk) * tk;
        S.optAgeS = S.optH.ok() ? std::max(0LL, lqNowLocal() - S.optH.t.back()) : -1;
        if (!S.optH.ok()) { S.opt = lqo::Out(); S.opt.why = S.optWhy; S.optKeyT = -1; }
        else if (!S.optOffOk) { S.opt = lqo::Out(); S.opt.why = "contract offset refused: " + S.optOffWhy; S.optKeyT = -1; }
        else if (S.optAgeS > lqo::STALE_S) { S.opt = lqo::Out(); S.opt.why = "MenthorQ grid " + std::to_string(S.optAgeS / 60) + " min old"; S.optKeyT = -1; }
        else if (S.optKeyFile != S.optStamp || S.optKeyT != oc.t2 || S.optKeyDir != oc.dir || S.optKeyOrg != oc.org || S.optKeyExt != oc.ext || S.optKeyPx != pxKey || S.optKeyOff != S.optOff || std::fabs(S.optKeyPad - pad) > tk * 0.5) {
            S.optKeyFile = S.optStamp; S.optKeyT = oc.t2; S.optKeyDir = oc.dir; S.optKeyOrg = oc.org; S.optKeyExt = oc.ext; S.optKeyPx = pxKey; S.optKeyOff = S.optOff; S.optKeyPad = pad;
            S.opt = lqo::build(S.optH, oc.t2, S.optOff, oc.dir, oc.org, oc.ext, pad, price); }   // rebuilt only when something changed, never per draw
        if (S.opt.ok) {
            const int x0 = L + 2, bw = 20, bh = 12, lh = 11, fz = 10;   // flush left in the column (19:15 "aligned to the left, no black space")
            for (int k = 0; k < 2; ++k) {
                const bool isCr = k == 0; const lqo::Pick& p = isCr ? S.opt.cr : S.opt.ps; if (!p.ok) continue;
                const COLOR ink = isCr ? C_TX_R : C_TX_G;
                const int yp = Y(p.px); if (yp < yTop + 4 || yp > yBot - 4) { ++S.optHidden; continue; }
                const std::string lv = lqc::priceText(p.px, dec), r2 = lqo::ratioText(p), l2 = lqo::lotsText(p);
                const int w2 = (r2.empty() ? 0 : lcTextW(r2, fz, true) + 4) + lcTextW(l2, fz, false), w = std::max(bw + 4 + lcTextW(lv, fz, true), w2);   // line 2 starts under the badge
                int yl = yp; bool ok = false;
                for (int step = 0; step <= 40; step += 4) { const int cand = isCr ? yp - step : yp + step;
                    const Used u{ x0, cand - bh / 2 - 1, x0 + w, cand + bh / 2 + lh + 1 };
                    if (u.t < yTop || u.b > yBot || clash(u)) continue;
                    yl = cand; ok = true; break; }
                if (!ok) { ++S.optHidden; continue; }
                if (yl != yp) { lcSeg(L + 1, yp, x0 - 2, yp, ink, 1); lcSeg(x0 - 2, yp, x0 - 2, yl, ink, 1); ++S.optMoved; }
                lcBox(x0, yl - bh / 2, x0 + bw, yl + bh / 2, ink); lcText(x0 + bw / 2, yl, isCr ? "CR" : "PS", 0x00FFFFFF, fz, true, 2);
                lcText(x0 + bw + 4, yl, lv, LC_HEAD, fz, true, 0);
                int xx = x0; if (!r2.empty()) { lcText(xx, yl + lh, r2, p.building ? ink : LC_MUT, fz, true, 0); xx += lcTextW(r2, fz, true) + 4; }
                lcText(xx, yl + lh, l2, LC_HEAD, fz, false, 0);
                used.push_back(Used{ x0, yl - bh / 2 - 1, x0 + w, yl + bh / 2 + lh + 1 }); ++S.optDrawn; } } }
    if (!S.colOk) return;   // (1.11.0) no Rly / Cob: no LPoc / TgPoc line
    const lqc::Col& c = S.col; const lqc::View& w = S.view;
    // the LPoc and (1.8.0) TgPoc lines: from the extreme candle to the price area's right edge, at their prices
    const bool haveL = std::isfinite(w.lpoc), haveG = std::isfinite(S.tgNow.px);
    if (!haveL && S.spb < lqp::HTF_SPB) S.lpocWhy = "no big order resting 50% to the origin"; else if (!haveL) S.lpocWhy = w.first >= 0 ? "no single price at / below the 50% in the box or the box above" : "no highlighted box and no single price with real size";
    if (!haveL && !haveG) return;
    int xe = L - 1;   // the price area's right edge: left of a BIG / Delta column between the candles and this slot
    {   RCT scale; scale.getScaleRect(); int axisR = (int)pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
        S.peers.step(S.sym, S.spb, S.chart, lqMs(), 0u);
        cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR;
        in.levels = S.peers.on[cb::LEVELS]; in.levelsW = S.peers.w[cb::LEVELS]; in.delta = S.peers.on[cb::DELTA]; in.deltaW = S.peers.w[cb::DELTA];
        in.dealer = S.peers.on[cb::DEALER]; in.dealerW = S.peers.w[cb::DEALER]; in.big = S.peers.on[cb::BIG]; in.bigW = S.peers.w[cb::BIG];
        const cb::Layout Lc = cb::layout(in);
        if (Lc.ok && Lc.margin > 0) { if (in.delta && Lc.delta.w() > 0) xe = std::min(xe, Lc.delta.l - 1); if (in.big && Lc.big.w() > 0) xe = std::min(xe, Lc.big.l - 1); } }
    if (S.T.size() != (size_t)getBarCount()) { if (haveL) S.lpocWhy = "bars changed since the last calc"; if (haveG) S.tgWhy = "bars changed since the last calc"; return; }   // (review) the candle map is stale until the next calc
    const int i2 = bpt::barAtOrBefore(S.T, c.t2);
    int xs = (int)pane.left + 1;   // no extreme candle on the chart: from the left edge
    if (i2 >= 0) { PNT p; p.set(i2, 0.0f, kBarCenter); xs = (int)p.h; }
    xs = std::max((int)pane.left + 1, std::min(xs, xe));
    auto line = [&](double px, int width, bool& drawn, std::string& why) {
        const int yl = Y(px); if (yl < top || yl > bot) { why = "off the pane"; return; }
        if (xe - xs > 1) { lcSeg(xs, yl, xe, yl, LC_LPOC, width); drawn = true; } else why = "no room left of the columns"; };
    if (haveL && S.spb != 180) line(w.lpoc, 2, S.lpocDrawn, S.lpocWhy);   // (1.15.0) the 3-minute chart: Price Wave draws every wave's LPoc line
    else if (haveL) S.lpocWhy = "drawn by Price Wave (every wave's own line)";
    if (haveG && S.spb != 180) line(S.tgNow.px, 1, S.tgDrawn, S.tgWhy); else if (haveG) S.tgWhy = "drawn by Price Wave (every wave's T1 / T2)";   // (1.17.0)
    // was    if (haveG) line(S.tgNow.px, 1, S.tgDrawn, S.tgWhy);   // (review) the TgPoc line thin (the mockup), the LPoc line 2 px
}
std::string LiqProfile::columnStatus(const LQState& S) const {
    std::string o = "COLUMN," + S.colPlace + "\n";
    if (S.spb == lqp::HTF_SPB) o += "COLUMN_3H_POST," + (S.h3Post.empty() ? std::string("nothing posted (no wave)") : std::to_string(S.h3PostRows) + " rows posted for the 3-minute column (LRA_HTR_)") + "\n";   // (1.11.0)
    else if (S.spb < lqp::HTF_SPB) o += "COLUMN_LAYERS,3-hour rows " + (S.h3.ok ? std::to_string(S.h3.r.size()) + " (" + S.h3Why + "; drawn " + std::to_string(S.h3Drawn) + ", arrows " + std::to_string(S.h3Arrows) + ", skipped " + std::to_string(S.h3Skipped) + ")" : S.h3Why)
        + ",regular " + std::to_string(S.reg.size()) + " kept (drawn " + std::to_string(S.regDrawn) + ", no room " + std::to_string(S.regHidden) + ")\n"   // (1.11.0)
        + "COLUMN_BOOK_POST," + (S.bookBoxes < 0 ? std::string("nothing (no order feed)") : std::to_string(S.bookBoxes) + " boxes for Session Candles (LRA_LQB_)") + "\n";   // (1.13.0)
    if (S.spb == 180) { const int dec = lqc::decimalsOf(S.tick); o += "COLUMN_PROFILE," + S.pfWhy + ",room " + std::to_string(S.pfRoom) + " px,smallest order " + std::to_string(S.pfLeast > 0 ? S.pfLeast : (long long)S.trk.big) + " lots,normal " + lqc::num(S.trk.normAt(S.restT > 0 ? S.restT : 0, false)) + ",orders " + std::to_string(S.pf.orders) + " (off the screen " + std::to_string(S.pf.off) + "),bars " + std::to_string(S.pf.b.size()) + ",grown " + std::to_string(S.pf.up) + " fewer " + std::to_string(S.pf.dn) + ",letters " + std::to_string(S.pf.letters) + " outlines " + std::to_string(S.pf.ghosts) + " (touches " + std::to_string(S.tc.made) + ")"
              + ",hidden " + std::to_string(S.pf.hidden) + ",names " + std::to_string(S.pf.named) + " (no room " + std::to_string(S.pf.nameCut) + ")"; for (const lqn::PfBar& b : S.pf.b) o += " | " + lqc::priceText((double)b.lo * S.tick, dec) + (b.hi != b.lo ? "-" + lqc::priceText((double)b.hi * S.tick, dec) : std::string()) + " " + (b.rat.empty() ? std::string("-") : b.rat) + " " + std::to_string(b.lots) + " (one " + std::to_string(b.one) + ")" + (b.name.empty() ? std::string() : " " + b.name) + (b.poc ? " LPoc" : "") + (b.let ? std::string(" ") + b.let : std::string()) + (b.ghost ? " outline" : ""); o += "\n"; }   // (1.23.0)
    if (S.smOn) o += "COLUMN_SMALL,>= " + std::to_string(S.sm.big) + " lots now,resting " + std::to_string(S.sm.live.size()) + ",pieces " + std::to_string(S.sm.segs.size()) + ",fills " + std::to_string(S.sm.fills.size()) + ",lines recorded " + std::to_string(S.lwRec.size()) + (S.recWriter ? " (writer)" : "") + ",write fails " + std::to_string(S.recFails) + "\n";   // (1.22.0)
    if (S.spb >= lqp::HTF_SPB) {   // (1.10.0) the 3-hour chart: its history sources, its box rest and its own space
        o += "COLUMN_HTF,history " + S.htfNote + ",box rest " + std::to_string(S.trk.boxS) + " s,own space asked " + std::to_string(S.needPx) + " px (margin read "
           + std::to_string(S.mRead) + ", set " + std::to_string(S.mAsked) + ", unit " + (S.mprobe.units == cb::PIXELS ? std::string("px") : std::string("bars")) + ", ok " + std::to_string(S.mSetOk)
           + ", fail " + std::to_string(S.mSetFail) + ", gap " + std::to_string(S.mGap) + " px)\n"; }
    if (!LQC_OPT_ON && S.spb < lqp::HTF_SPB) o += "COLUMN_OPTIONS,off (1.13.0: put support / call resistance show only in the Options Profile)\n";
    else if (S.spb < lqp::HTF_SPB) {   // (1.12.0) PS / CR
        const int dec = lqc::decimalsOf(S.tick);
        o += "COLUMN_OPTIONS,ColOptLogic " + std::string(lqo::VERSION) + "," + (S.opt.ok ? lqo::statusText("CR", S.opt.cr, dec) + "," + lqo::statusText("PS", S.opt.ps, dec) : "none (" + S.opt.why + ")")
           + ",drawn " + std::to_string(S.optDrawn) + " (moved " + std::to_string(S.optMoved) + ", no room / off the pane " + std::to_string(S.optHidden) + ")"
           + ",file " + (S.optPath.empty() ? std::string("-") : S.optPath) + " (" + S.optWhy + ", strikes " + std::to_string(S.optH.k.size()) + ", grids " + std::to_string(S.optH.v.size())
           + ", newest " + (S.optAgeS < 0 ? std::string("-") : std::to_string(S.optAgeS / 60) + " min old") + "),offset " + lqc::num(S.optOff) + (S.optOffOk ? std::string() : " (refused: " + S.optOffWhy + ")") + "\n"; }
    if (!S.colOk) return o + "COLUMN_WAVE,none (tool " + std::to_string(S.kPub + 1) + " of " + std::to_string(S.tools.size()) + ")\nCOLUMN_ROWS,level " + std::to_string(S.rowsL) + " (no Rly / Cob)\n";   // (1.11.0 review L11)
    const lqc::Col& c = S.col; const lqc::View& w = S.view;
    o += "COLUMN_WAVE," + std::string(c.dir > 0 ? "up" : "down") + ",origin " + lqc::num(c.org) + ",extreme " + lqc::num(c.ext) + ",t2 " + lqc::hm12(c.t2) + (c.frozen ? ",broken" : "") + ",cover " + lqc::num(c.cover) + ",minBox " + lqc::num(c.minBox) + " lots,box size = peak lots,normal box " + (c.norm > 0 ? lqc::num(c.norm) + " lots (nightly)" : std::string("none yet (zone average)"))
       + ",normals in file " + std::to_string(S.normN) + "\nCOLUMN_BOXES";
    for (int i = 0; i < lqc::ZONE; ++i) { o += ","; if (c.st[i]) o += std::string(1, c.st[i]) + " " + lqp::ratioText(c.tr[i]) + " (live " + lqp::ratioText(w.ratio[i]) + ")"; else o += lqp::ratioText(w.ratio[i]); if (w.shown[i]) o += "*"; if (w.hl[i]) o += "h"; }
    o += "\nCOLUMN_LPOC," + (std::isfinite(w.lpoc) ? lqc::priceText(w.lpoc, lqc::decimalsOf(S.tick)) + " box " + std::to_string(w.lbox) + (S.spb < lqp::HTF_SPB ? " (the most big orders resting 50% to the origin: " + std::to_string(S.lpLots) + " lots)" : w.fallback ? std::string(" (no highlighted box: the busiest price to the 50%)") : " (first highlighted " + std::to_string(w.first) + ")") + (std::isfinite(w.lpoc0) ? " (80% rule: moved up from " + lqc::priceText(w.lpoc0, lqc::decimalsOf(S.tick)) + ")" : std::string()) : std::string("none"))
       + ",line " + (S.lpocDrawn ? std::string("drawn") : S.lpocWhy) + ",boxes drawn " + std::to_string(S.colBoxes) + ",not in play (hidden) " + std::to_string(S.colGone) + ",labels skipped " + std::to_string(S.colSkipped) + "\n";
    // (1.7.0) the rows, the LPoc history for Price Wave, the params, the event file
    o += "COLUMN_ROWS,pullback " + std::to_string(S.rowsP) + ",target " + std::to_string(S.rowsT) + ",level " + std::to_string(S.rowsL) + ",being tested " + std::to_string(S.rowsDuring);
    for (const lqn::Row& r : S.rows) o += " | " + std::string(r.kind == lqn::PB ? "P" : r.kind == lqn::TG ? "T" : "L") + " " + lqc::priceText(r.lo, lqc::decimalsOf(S.tick)) + "-" + lqc::priceText(r.hi, lqc::decimalsOf(S.tick)) + " " + lqn::label(r) + " [" + lqn::inside(r) + "]";
    {   const int dec = lqc::decimalsOf(S.tick);   // (1.8.0)
        o += "\nCOLUMN_TGPOC," + (std::isfinite(S.tgNow.px) ? lqc::priceText(S.tgNow.px, dec) + " box " + std::to_string(S.tgNow.box) : std::string("none")) + ",alt (first shown box) "
           + (std::isfinite(S.tgNow.alt) ? lqc::priceText(S.tgNow.alt, dec) + " box " + std::to_string(S.tgNow.altBox) : std::string("none")) + ",line " + (S.tgDrawn ? std::string("drawn") : S.tgWhy)
           + ",history " + std::to_string(S.tgh.h.size()) + " changes" + (S.tgh.h.empty() ? std::string() : ",latest " + lqc::hm12(S.tgh.h.back().first) + " " + lqc::priceText(S.tgh.h.back().second, dec)); }
    o += "\nCOLUMN_LPOC_HISTORY," + std::to_string(S.lph.h.size()) + " changes" + (S.lph.h.empty() ? std::string() : ",latest " + lqc::hm12(S.lph.h.back().first) + " " + lqc::priceText(S.lph.h.back().second, lqc::decimalsOf(S.tick))) + ",TLpoc allowance " + lqc::num(S.tolAtr) + " ATR (" + S.colParamWhy + ")" + (S.trk.lpMin > 0 ? ",LPoc needs " + std::to_string(S.trk.lpMin) + " lots at a price" : std::string()) + "\n";
    if (S.spb < lqp::HTF_SPB) { int nl = 0; for (const lqn::LpWave& q : S.lw) if (!q.h.empty() || !q.tail[0].empty()) ++nl; const int dec = lqc::decimalsOf(S.tick);   // (1.15.0)
        if (S.spb == 180) o += "COLUMN_REST_POST," + (S.restN < 0 ? std::string("no order record of the last candle") : std::to_string(S.restN) + " big orders or groups resting at " + lqc::hm12(S.restT)) + "\n";   // (1.18.0)
        o += "COLUMN_TOOL_LINES," + S.lwWhyT + ",drawn profiles " + std::to_string(S.lwT.size()) + "\n";   // (1.16.0)
        o += "COLUMN_WAVE_LINES," + S.lwWhy + ",waves " + std::to_string(S.lw.size()) + ",with an LPoc " + std::to_string(nl) + ",older day files " + std::to_string(S.hFiles) + " (" + std::to_string(S.hSegs.size()) + " pieces)";
        int k = 0; for (const lqn::LpWave& q : S.lw) if (k < 6) { ++k; o += " | " + lqc::hm12(q.ts) + " " + (q.dir > 0 ? "up " : "down ") + lqc::priceText(q.org, dec) + " -> " + lqc::priceText(q.ext, dec) + ":"; if (q.h.empty() && q.tail[0].empty()) o += " none"; const auto pt = [&](const lqn::LpPt& z) { o += " " + lqc::hm12(z.t) + " " + (z.px > 0 ? lqc::priceText(z.px, dec) + " x" + std::to_string(z.lots) + (z.weak ? "w" : "") : std::string("-")); }; for (size_t z = q.h.size() > 4 ? q.h.size() - 4 : 0; z < q.h.size(); ++z) pt(q.h[z]); if (!q.tail[0].empty()) o += " now"; for (const lqn::LpPt& z : q.tail[0]) pt(z); }
        o += "\n"; }
    o += "COLUMN_EVENTS," + S.evPath + (S.evWriter ? " (writer)" : " (another chart writes it)") + ",lines " + std::to_string(S.evLines) + ",write fails " + std::to_string(S.evFails) + "\n";
    return o;
}
#endif

int LiqProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    LQState* S = slot_.get(this, false);
    if (!S || !S->keyed) return RTX_OK;   // draw never creates the state or reads the feed
    try {
        const bool pre = getReason() == REASON_PREDRAW;
#if LQP_COLUMN
        if (!pre) { ++S->drawPost; board(*S); try { waveLines(*S); } catch (...) { S->lw.clear(); S->lwT.clear(); S->lwWhy = "fault"; } drawColumn(*S); }   // (1.15.0 review) the wave lines from draw too (a quiet chart, a weekend)
        //   // (1.6.1) the column only: nothing on the candles, no level strip
#else
        if (pre) { ++S->drawPre; S->sawPre = true; render(*S, true); }
        else { ++S->drawPost; render(*S, false); board(*S); renderStrip(*S); }   // (1.2.0) the level strip last, in its own slot
#endif
    } catch (const std::exception& ex) { S->lastErr = std::string("draw: ") + ex.what(); }
      catch (...) { S->lastErr = "draw: unknown"; }
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    LiqProfile* p = new LiqProfile();
    p->setArrayCount(1);
#if LQP_COLUMN
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Liquidity Profile (column) - its own order feed: the latest Rly / Cob's pullback and target liquidity and the big orders at the key levels, each at its price (1.5x+), the lots resting and since when, what happens during and after a touch (A / H / B / P), the LPoc (the volume-P rules) and the TgPoc (the busiest price in the target liquidity); in the Limit Profile's slot left of the Options Profile.");
    p->setVersion(LQC_HOST_VERSION);   // = LiquidityColumn.cpp's literal (gex-build reads that file's line)
#else
    p->setFlags(PRE_DRAWING | POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Liquidity Profile - for every Block Profile drawing: the big resting orders on the defending side during the pullback (bids for a Rly, offers for a Cob), per box as a ratio, boxes at 1.5x+ from the origin to the 38.2% retracement, the LPoc box outlined gold, a grey line under the Rly high to the origin. Order-by-order data, recorded while the indicator is on the chart.");
    p->setVersion("1.19.0");   // = LQP_VERSION = lqp::VERSION (gex-build reads this literal)
#endif
    return p;
}
