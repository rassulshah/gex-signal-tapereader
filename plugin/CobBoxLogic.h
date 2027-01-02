// CobBoxLogic.h 1.3.0 (2026-12-04: RS box at the top, Cob box at the bottom centre; 1.0.0 2026-12-02) - the Cob box on the price chart: every market's session relative strength (line 1) and today's Cobs
// in every market (line 2, more lines when needed). SDK-free, no files (the markets share their line through the IRT process
// environment block, as BannerBoard.h / SignalBoard.h do). Tests: tests_sweepcob/t_cbx.cpp.
// Rassul 2026-12-02 11:57-12:20 CT: "create a cob box , which identifies the cobs today on the 2nd line and the session relative strength
// on the first line", "the cob line should show all cobs today for all markets . the session relative strenght line is alos for all markts",
// "on the strength line show the strongest markets with more intensity in green or red depending on how bullish or bearish they are",
// "the cob line automaticlaally uses an additional line if it needs additional space because of more cobs. the cob should show the latest
// cobs to the left ... past cobs that came earlier can be less intense", "all cobs in the current session and only cobs in the last 2
// hours before the current session", "after 2 hours in the current session, prior session cobs will not be shown", "the relative
// strength line should show the intensity of the bullish markets as well" (every lean shaded, a slight one faintest), "sort the stronges
// to the left and the weakes to the right" (strongest = most bullish ... weakest = most bearish), "ok.. build".
//   SESSION   each market's own: RTH = its open to 5 PM CT, overnight = 5 PM to its open (CT, the bars' clock).
//   RS        the market's up waves against its down waves that started in the current session (ticks, the live view): ratio = the
//             bigger / the smaller, side = the bigger. Shade: under 1.2x faintest (two decimals), 1.2-1.5x dark, 1.5-2x medium, 2x+ bright;
//             exactly even = no fill. Sorted most bullish (left) -> most bearish (right); a market with no line / an old session = "–" last;
//             a line whose bars stopped more than STALE_S ago = "*".
//   COBS      every Cob (the Price Wave Cob, live view) whose pivot is in the current session, plus the Cobs in the 2 hours before it -
//             those only during the first 2 hours of the session. Newest on the left; the newest time brightest, then medium, then dark;
//             prior-session ones darkest. Chip: "GC <down arrow>ONH 9:30 AM" (the arrow drawn as a small triangle - the chart font has none). Wraps onto more lines inside the box's width.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace cbx {

static const char* const VERSION = "1.33.0";   // (1.33.0, Rassul 2027-01-02 09:58 CT "on the first line we have the rotation chips and then below there were candle chips, switch the positions where the candle chips are on top of the rotation chips . show mockup", mockup "Trend row candles on top", 09:59 "build") the Trend row: the candle squares on top, the rotation arrows under them
// was static const char* const VERSION = "1.32.0";   // (1.32.0, Rassul 2026-12-31 06:40 CT "when markets are in markdown , you will add MD to the RS Line  before the up or dn chip", 06:42 "you can split tha tchip in half because the relative strength has different color , so half the chip is alllocated to MU or MD and the other is RS") the RS chip of a market in markdown / markup is split: "MD" on red / "MU" on green, then the arrow and the rank in the RS colour (swc::phaseOf)
// was static const char* const VERSION = "1.31.0";   // (1.31.0, Rassul 2026-12-29 18:39 CT "add a square chip under the arrows that indicate if the the candlefor each chip is currently green on red", 18:44 "build", mockup candle_squares_mockup.html) under each arrow of the Trend row a square: that time frame's candle right now (daily, 4-hour, hourly) - green over its open, red under it, grey on it
// was static const char* const VERSION = "1.30.0";   // (1.30.0, Rassul 2026-12-29 09:07 CT "update the signal line to say Setup instead") the row's label
// was static const char* const VERSION = "1.29.0";   // (1.29.0, Rassul 2026-12-28 12:15 CT "lets limit to 2 signals in the signal line - cbo and rly") the Signal row: no Cob (SIG_COB false; a wave that is a Cob and a Rly reads Rly)
// was static const char* const VERSION = "1.28.0";   // (1.28.0, Rassul 2026-12-28 09:32 CT "basicaly the rly signal needs all the chips to be up or dn") the Signal row: a Rly only while all three chips point its way
// (withAll); the Cob and the CBO / CBD with the daily chip as before (09:44 "lets update the signal line so it also supports Cob  because cob is in line with the the daily chip")
// was static const char* const VERSION = "1.27.0";   // (1.27.0, Rassul 2026-12-28 07:52 CT "we are going to completely align with the daily rotation") the Signal row: a CBO / CBD too only while its market's daily chip points its way
// was static const char* const VERSION = "1.26.0";   // (1.26.0, Rassul 2026-12-27 05:11 CT "when CBO  or CBD badges are not with trend make them dimmer or gray") the Signal chip of a CBO / CBD against its market's daily chip is grey; (1.25.0, Rassul 2026-12-25 20:42 CT "go back to CBO not requiring the daily rotation") the Signal row shows a CBO / CBD whatever its market's daily chip says; a Cob and a Rly still only its way
// was static const char* const VERSION = "1.24.0";   // (1.24.0) the hidden HTF rotation: 4-hour candles
// was static const char* const VERSION = "1.23.0";   // (1.23.0, Rassul 2026-12-24 18:49 CT "remove stop runs from the signals, we will only have cob CBO and Rly there") no SR on the Signal row (SIG_SR). was "1.22.0": (1.22.0, Rassul 2026-12-24 17:06 CT "change the sort from rs to trend , meaning the 3 green chips on the left and 3 red chips on the right , so the sort is based on trend confluence") the markets stand by their three trend chips, trendKey(); the RS row keeps its rank and shade
// was static const char* const VERSION = "1.21.0";   // (1.21.0, Rassul 2026-12-24 10:18 CT "the starting point will be the dly rotaion chip") the Signal row shows only a signal the way of its market's daily chip ("-" = none). was "1.20.0": (1.20.0, Rassul 2026-12-24 09:43 CT "include CBO in the Signal ,  it says for upto 1hr", 09:46 "then we can the signals line to include Rly also") the Signal row = the newest of a market's SR, CBO (CBD), Cob and Rly, for 1 hour (was SR / Cob, 90 minutes). was "1.19.0": (1.19.0, Rassul 2026-12-24 08:23 CT "create a third chip forthe ltf 3m. how did i do this before ?") the Trend chip has its 3-minute arrow again (as 1.12.0 - 1.14.0, 12-15 / 12-16): D, 3H, 3m. (Price Wave 2.17.6, 08:58 CT: the third arrow is the 30-MINUTE chart's, still the field m3.) (2.17.9, 10:27 CT: the second arrow is the 4-HOUR's, still the field h3; the frame says D = 4H.) The frame still says D = 3H. (1.18.0, Rassul 2026-12-24 08:09 CT "this is missing a 6E at the top and the alignment needs to be improved") bright names, a frame for every market, text in the middle, equal columns. was "1.16.0"
// static const char* const VERSION = "1.16.0";   // (1.16.0, Rassul 2026-12-18 08:13 CT "combine SR and Signal to one line , which will mention SR or the Cob depending on what came later.. the idea is that there is a SR first followed by a Cob") one Signal row: the newer of the market's SR and Cob
// was static const char* const VERSION = "1.15.0";   // (1.15.0, Rassul 2026-12-16 09:56 CT "for the arrrow heads , you just need to have arrow heads for the daily and the 3hr only") the Trend chip: the name + 2 arrow heads (D, 3H); the 3m arrow is not drawn (still in the post)
// was static const char* const VERSION = "1.14.0";   // (1.14.0, Rassul 2026-12-16 04:46 CT "the top row will help with market selection, indicating the 2 arrows are in the same direction ... this will then serve as a gate for taking long or short trades on lower timeframes", 04:47 "yes" to dimming the markets not aligned, mockup align-dim-mockup.html; 04:51 "update the first line to say Trend instead of D 2H 3m") the Align row: a market whose D and 3H arrows do not agree is dimmed (grey name, dark arrows); the row's name "Trend"
// was static const char* const VERSION = "1.13.0";   // (1.13.0, Rassul 2026-12-15 20:38 CT "this needs to be redone because it is way too tall, show me the mockup first", 20:5x form "A: one-line Align row", mockup align-row-mockup.html) the Align row is ONE line: the name + 3 arrow heads, "D 3H 3m" written once as the row name - the chip is as narrow as the RS chip, the 7 markets fit on one row again
// was static const char* const VERSION = "1.12.0";   // (1.12.0) Rassul 2026-12-15 17:10-17:22 CT "I think we first need alignment with the daily and the 3 hr", "Yes, a line in the RS box", "build" (mockup daily-price-wave-mockup.html v1.0): the ALIGN row ON TOP of RS (18:01) - per market its name + three arrow heads, the daily (D), 3-hour (3H) and this 3-minute (3m) chart's 3-MA colour at the last closed candle (17:28 "both will have to be red or both will have to be green", 17:30 "it is based on the last close"), the time frame above each, outlined green / red when D and 3H agree; the name left the RS chip; the line's 10th field
// was static const char* const VERSION = "1.11.1";   // (1.11.1) Rassul 2026-12-13 16:22 CT "you may need to abreviate to LHI and AHI etc.", 16:23 "make the font slightly smaller in the stops run box": the SR and Signal chips show LHI / LLO / AHI / ALO (little space in the RS box)
// was static const char* const VERSION = "1.11.0";   // 1.11.0 (2026-12-13 Rassul 12:50 CT "currently i have a stoprun line but i want to change it so that it is below the RS line above signal and it is horizontal", 13:10 "keep SR simpler", 13:13 "put SR before the level and time below, the signals will only show Cob signals and not show Rly any more", 14:06 "update and build"; sr-row-hodlod-mockup.html): an SR row between RS and Signal - per market "SR ONH v" over the stop run's time (green = stops under a low were run, red = over a high), "-" none in the last 90 min; the Signal row = the latest Cob only (no Rly)
// was VERSION = "1.10.0";   // 1.10.0 (2026-12-10 09:26 CT Rassul "put the rank number on the same line to save vertical space"): the RS chip is one line - "NQ v #1"
// was static const char* const VERSION = "1.9.0";   // 1.9.0 (2026-12-07 16:47-16:48 CT Rassul "isnt there a more standard easier way, how do you do it in the mq reader?", "ok.. lets use this approach .. build"): the RS = (price now - the RS session's opening price) / ADR (mean RTH range of the last 20 sessions), ranked #1 strongest up .. last; was the up-waves against the down-waves since the session start
// was VERSION = "1.8.0";   // 1.8.0 (2026-12-07 08:18 CT Rassul "latest signal needs to be within 90 minutes , otherwise dont show signal") the Signal row shows a market's latest Rly / Cob only when its pivot ended within SIG_MAX_S (90 min) of the clock
static const long long SIG_MAX_S = 60 * 60;   // (1.20.0) 1 hour (1.8.0 - 1.19.0: 90 minutes)
static bool SIG_COB = false;  // (1.29.0) the Cobs on the Signal row; true = 1.6.0 - 1.28.0 (the tests of that rule)
static bool SIG_SR = false;   // (1.23.0) the stop runs on the Signal row; true = as 1.11.0 - 1.22.0 (the tests of that rule)
static const long long SR_MAX_S = 60 * 60;   // (1.20.0) 1 hour, as the others   // (1.11.0) a stop run shows for 90 minutes after its candle (as the old SR column, srh 1.6.0)
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (2026-12-06 19:58 CT Rassul "get rid of the first line (rotation)") the HTFR row is not drawn (SHOW_HTFR); the box is one line shorter
static const bool SHOW_HTFR = false;
// was static const char* const VERSION = "1.6.1";   // 1.6.1 (22:12 his CL chart: the 7th chip wrapped, a tall empty box) tighter chips before wrapping
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (2026-12-05 21:26-21:30 CT Rassul "lets also add the signal line under the RS RTS line. this line indicates either a cob or a Rly and only the latest one", "only the time is enough", "goback to prior cob", "so this signal can be cob or it can be Rly , it will always be the latest signal only", "build"; mockup stoprun-pane.html v15): the Signal row under the RS row - each market's LATEST Cob or Rly (whichever is newer; a wave that is both = Cob), green up / red down, "Cob PWH" + arrow over the time (a Rly: "Rly" + arrow); the line value gains an 8th field
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (2026-12-05 13:58-14:10 CT Rassul "does the session relative strength update for each session like Asia , London etc ? Also I want a rank instead of a ratio so the strongest market has a rank of 1 and it is to the left while the weakest market is to the right with a higher number", mockup rs-3h-mockup.html v3, "Go for all"): the RS restarts at each of 3 sessions - Asia 5 PM, London 2 AM, RTH at the market's open (rsStart) - and its chip shows the rank #1 (strongest, left) .. #n (weakest, right) instead of the ratio; the shade still by strength; the header "RS Asia" / "RS Lon" / "RS RTH" when every market is in the same session
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (2026-12-05 13:51-14:04 CT Rassul "indicate if the 3hr is rotating up or dn", "put the 3h in its own row above the rs line it will be the HTFR line that indicates the higher time frame rotation", mockup rs-3h-mockup.html v2, "I'll go with your recommendation"): the HTFR line - each market's 3-hour ZigZag rotation (htfDir, the walk of trade_def.htf_levels / the Cob's 3-hour S / R), a green up / red down chip above its RS chip; the line value gains a 7th field (old 6-field values still read)
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (2026-12-04 09:33 CT): the Cob line its own box at the bottom centre (newest left), the RS chips two rows tall (rsLayout / cobLayout)
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-02 16:26-16:28 CT "it did not color correctly, it needed to stick out more", mockup rs-line.html, "go"): RS shade by RANK per side (the strongest bull brightest green, the weakest bear brightest red, fading toward the middle), under 1.05x always the faintest, a white outline on each side's leader
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-02 14:09 CT): the RS shades readable, 4 steps (RS_UP / RS_DN)
static const long long PRIOR_S = 2 * 3600;      // the Cobs in the 2 hours before the session ...
static const long long PRIOR_SHOW_S = 2 * 3600; // ... shown for the first 2 hours of it
static const long long STALE_S = 15 * 60;       // a market whose newest bar is this much older than the clock = "*"
static const long long FRESH_MS = 6LL * 3600 * 1000;   // a line not refreshed for 6 h is dropped (its chart closed long ago)
static const int MAX_COBS = 24;                  // per market line, newest kept
static const char* const ORDER[7] = { "ES", "NQ", "CL", "GC", "HG", "NG", "EU" };

// colours (0x00RRGGBB as the other headers)
static const unsigned UP3[3] = { 0x0014532D, 0x0015803D, 0x0022C55E }, DN3[3] = { 0x007F1D1D, 0x00B91C1C, 0x00EF4444 };
static const unsigned UP_FAINT = 0x000C2A17, DN_FAINT = 0x002E1010;   // (was the RS faint shade, too dark to read - 1.1.0)
// (1.1.0, Rassul 2026-12-02 14:09 CT "the RS line isnt colored by intensity of green and red , it should be") the RS shades, 4 steps that read on the
// black chart: under 1.2x, 1.2-1.5x, 1.5-2x, 2x+
static const double RS_FLAT = 1.05;   // (1.2.0) under this a lean is drawn faintest
static const unsigned RS_UP[4] = { 0x00166534, 0x0015803D, 0x0016A34A, 0x0022C55E }, RS_DN[4] = { 0x00991B1B, 0x00B91C1C, 0x00DC2626, 0x00EF4444 };
static const unsigned C_BG = 0x00111111, C_EDGE = 0x00555555, C_DIM = 0x006B7280, C_TXT = 0x00E5E7EB, C_TXT2 = 0x00D1D5DB, C_BLACK = 0x00000000, C_WHITE = 0x00FFFFFF;

// each market's RTH open (minutes after midnight CT); the session switches at 5 PM CT
inline int openMin(const std::string& m) {
    if (m == "ES" || m == "NQ") return 8 * 60 + 30;
    if (m == "CL" || m == "NG") return 8 * 60;
    if (m == "GC" || m == "EU" || m == "6E") return 7 * 60 + 20;
    if (m == "HG") return 7 * 60 + 10;
    return 8 * 60 + 30;
}
inline std::string label(const std::string& m) { return m == "EU" ? "6E" : m; }
inline long long floorDay(long long t) { long long d = t / 86400; if (t < 0 && t % 86400) --d; return d; }
// the start (local seconds) of the session that holds t
inline long long sessionStart(const std::string& m, long long t) {
    const long long d = floorDay(t); const int mod = (int)((t - d * 86400) / 60); const int op = openMin(m);
    if (mod >= 17 * 60) return d * 86400 + 17 * 3600;            // overnight, started today 5 PM
    if (mod >= op) return d * 86400 + (long long)op * 60;         // RTH (to 5 PM)
    return (d - 1) * 86400 + 17 * 3600;                           // overnight, started yesterday 5 PM
}
// (1.5.0) the RS session that holds t: Asia from 5 PM CT, London from 2 AM CT, RTH from the market's open (the Cob line keeps sessionStart)
static const int LON_MIN = 2 * 60;
inline long long rsStart(const std::string& m, long long t) {
    const long long d = floorDay(t); const int mod = (int)((t - d * 86400) / 60); const int op = openMin(m);
    if (mod >= 17 * 60) return d * 86400 + 17 * 3600;
    if (mod >= op) return d * 86400 + (long long)op * 60;
    if (mod >= LON_MIN) return d * 86400 + (long long)LON_MIN * 60;
    return (d - 1) * 86400 + 17 * 3600;
}
inline const char* rsName(const std::string& m, long long t) {
    const long long s = rsStart(m, t), k = ((s % 86400) + 86400) % 86400;
    return k == 17 * 3600 ? "Asia" : k == (long long)LON_MIN * 60 ? "Lon" : "RTH";
}
inline std::string rsHeader(long long t) {   // "RS Asia" when every market is in the same session, else "RS"
    const std::string a = rsName(ORDER[0], t);
    for (const char* m : ORDER) if (a != rsName(m, t)) return "RS";
    return "RS " + a;
}
inline bool isRth(const std::string& m, long long t) { const long long s = sessionStart(m, t); return ((s % 86400) + 86400) % 86400 != 17 * 3600; }

struct Cob { int dir = 0; std::string lv; long long t = 0; };      // t = the pivot bar's END, local seconds
struct Sig { char k = 0; int dir = 0; long long t = 0; std::string lv; };   // (1.6.0) the latest signal: k 'C' Cob / 'B' CBO, CBD (1.20.0; t = its candle's END) / 'R' Rly / 0 none; t = the pivot bar's END
struct Line { std::string mkt; long long now = 0, sess = 0; double up = 0, dn = 0; double rs = 0; bool hasRs = false;   // (1.9.0) rs = (price - the RS session's open) / ADR
              std::vector<Cob> cobs; long long ms = -1; int htf = 0; Sig sig;   // (1.4.0) htf = the 3-hour rotation +1 / -1, 0 = unknown
              struct Al { bool ok = false; int d = 0, h3 = 0, m3 = 0; bool cOk = false; int c[3] = { 0, 0, 0 }; int ph = 0; } al; };   // (1.32.0) ph = -1 markdown, +1 markup, 0 neither     // (1.31.0) c = the daily / 4-hour / hourly candle now: +1 over its open, -1 under it, 0 on it
                // (1.12.0) the Align read: d / h3 / m3 = the daily / 3-hour / 3-minute chart's 3-MA colour at its last closed candle (+1 green, -1 red, 0 grey / unknown)

// (1.4.0) the 3-hour rotation: 3-hour bars from 5 PM CT built from the chart's own bars (the forming one counts), his 1-bar High / Low
// ZigZag on them (a bar making both a new extreme and a break keeps the extreme). Hidden (SHOW_HTFR false); still the 1-bar walk - the
// 3-hour levels (trade_def.htf_levels, the Cob's 3-hour S1 / S2 / R1 / R2) walk 3 bars since 2026-12-16. B = bars with .t (END, local seconds) .h .l; per = seconds per bar. Returns +1 up, -1 down, 0 unknown.
template <class BarT> inline int htfDir(const std::vector<BarT>& B, long long per) {
    static const long long HTF = 14400;   // (1.24.0) 4 hours (was 3)
    if (per <= 0 || per >= HTF || HTF % per || B.size() < 2) return 0;
    struct HB { long long k; double h, l; };
    std::vector<HB> hb; hb.reserve(B.size() * (size_t)per / (size_t)HTF + 2);
    int d0 = 0, e0 = 0;
    auto step = [&hb](int i, int& d, int& e) {
        if (i < 1) return;
        if (d == 0) { d = hb[1].h >= hb[0].h ? 1 : -1; e = 0; }
        const HB& b = hb[(size_t)i]; const HB& p = hb[(size_t)i - 1];
        if (d > 0) { if (b.h > hb[(size_t)e].h) e = i; else if (b.l < p.l && i != e) { d = -1; e = i; } }
        else { if (b.l < hb[(size_t)e].l) e = i; else if (b.h > p.h && i != e) { d = 1; e = i; } }
    };
    for (const BarT& x : B) {
        if (!std::isfinite(x.h) || !std::isfinite(x.l) || !(x.h >= x.l)) continue;
        const long long a = x.t - per - 3600; long long k = a / HTF; if (a < 0 && a % HTF) --k;   // 5 PM CT = 7200 s past a 3-hour boundary
        if (hb.empty() || k != hb.back().k) { if (!hb.empty()) step((int)hb.size() - 1, d0, e0); hb.push_back(HB{ k, x.h, x.l }); }
        else { HB& b = hb.back(); b.h = std::max(b.h, x.h); b.l = std::min(b.l, x.l); }
    }
    if (hb.size() < 2) return 0;
    int d = d0, e = e0; step((int)hb.size() - 1, d, e);   // the forming 3-hour bar, as the live chart walks it
    return d;
}

// the producer: one market's line from its waves (already the live view). wave = origin bar time, pivot bar time, dir, size (price), cob, level
// (1.9.0, Rassul 2026-12-07 16:47-16:48 CT "this seems too complicated. isnt there a more standard easier way, how do you do it in the mq reader?",
// "ok.. lets use this approach .. build") THE RS = (price now - the opening price of the RS session) / ADR, ranked across the markets (the MQ Reader
// 2.97 rule). RS session = Asia from 5 PM, London from 2 AM, RTH from the market's open (rsStart); its opening price = the open of the first bar
// ending after its start. ADR = the mean RTH range (high - low) of the last ADR_N complete RTH sessions (ADR_MIN at least), from the chart's bars.
static const int ADR_N = 20, ADR_MIN = 5;
inline int closeMin(const std::string& m) {
    if (m == "ES" || m == "NQ") return 15 * 60;
    if (m == "CL" || m == "NG") return 13 * 60 + 30;
    if (m == "HG") return 12 * 60;   // (2026-12-27, Rassul 16:31 CT "yes fix for copper": its day ends at 12:00 noon CT, CME's settlement; was 12:30)
    if (m == "GC") return 12 * 60 + 30;
    if (m == "EU" || m == "6E") return 14 * 60;
    return 15 * 60;
}
// T = bar END times (local seconds, ascending), H / L the highs / lows; 0 = not enough sessions
inline double adrOf(const std::string& m, const std::vector<long long>& T, const std::vector<double>& H, const std::vector<double>& L, long long now) {
    const int op = openMin(m), cl = closeMin(m); const long long today = floorDay(now); std::vector<double> rng; long long day = -1; double hi = 0, lo = 0; bool have = false;
    auto flush = [&]() { if (have && day < today && hi > lo) rng.push_back(hi - lo); have = false; };
    for (size_t i = 0; i < T.size() && i < H.size() && i < L.size(); ++i) { const long long d = floorDay(T[i]); const int mn = (int)((T[i] - d * 86400) / 60);
        if (mn <= op || mn > cl) continue;   // RTH bars: ending after the open, up to the close
        if (d != day) { flush(); day = d; hi = H[i]; lo = L[i]; have = true; } else { hi = std::max(hi, H[i]); lo = std::min(lo, L[i]); } }
    flush();
    if ((int)rng.size() < ADR_MIN) return 0;
    double s = 0; int n = 0; for (size_t i = rng.size(); i-- > 0 && n < ADR_N;) { s += rng[i]; ++n; } return s / n;
}
// the RS of a market at `now`: (last - the RS session's opening price) / adr; false = no bar of this RS session yet or no ADR
inline bool rsOf(const std::string& m, const std::vector<long long>& T, const std::vector<double>& O, double last, double adr, long long now, double& rs) {
    if (!(adr > 0) || !std::isfinite(last)) return false;
    const long long r0 = rsStart(m, now);
    const size_t n = std::min(T.size(), O.size()); size_t k = n;   // the first bar ending after r0, found from the end (the session is near the end)
    while (k > 0 && T[k - 1] > r0) --k;
    if (k >= n || !(O[k] > 0)) return false;
    rs = (last - O[k]) / adr; return std::isfinite(rs);
}
struct WaveIn { long long tStart = 0, tPivot = 0; int dir = 0; double size = 0; bool cob = false; std::string lv; bool rly = false; };
inline Line lineOf(const std::string& mkt, long long now, double tick, const std::vector<WaveIn>& W) {
    Line L; L.mkt = mkt; L.now = now; L.sess = sessionStart(mkt, now);
    const long long from = L.sess - PRIOR_S, rs0 = rsStart(mkt, now);   // (1.5.0) RS from the Asia / London / RTH start
    for (const WaveIn& w : W) {
        if (w.tStart > rs0 && tick > 0 && std::isfinite(w.size) && w.size > 0) (w.dir > 0 ? L.up : L.dn) += w.size / tick;
        if (w.cob && w.tPivot > from && w.tPivot <= now) { Cob c; c.dir = w.dir; c.lv = w.lv.substr(0, w.lv.find('/')); c.t = w.tPivot; L.cobs.push_back(c); }
        if (SIG_COB && w.cob && (w.dir == 1 || w.dir == -1) && w.tPivot <= now && w.tPivot >= L.sig.t) {   // (1.6.0) the latest signal; (1.11.0, 13:13 "the signals will only show Cob signals and not show Rly any more") Cobs only
            L.sig.k = 'C'; L.sig.dir = w.dir; L.sig.t = w.tPivot; L.sig.lv = w.lv.substr(0, w.lv.find('/')); }
        else if (w.rly && (w.dir == 1 || w.dir == -1) && w.tPivot <= now && w.tPivot > L.sig.t) { L.sig.k = 'R'; L.sig.dir = w.dir; L.sig.t = w.tPivot; L.sig.lv.clear(); }   // (1.20.0, Rassul 2026-12-24 09:46 CT) the Rly again; a wave that is both = the Cob
    }
    if ((int)L.cobs.size() > MAX_COBS) L.cobs.erase(L.cobs.begin(), L.cobs.end() - MAX_COBS);
    return L;
}

// (1.20.0, Rassul 2026-12-24 09:43 CT "include CBO in the Signal ... whichever occured last") a breakout out of a swept key level: newer than the Cob = the line's signal.
// The same candle as a Cob's pivot = the Cob (a wave that is both reads Cob everywhere). t = the breakout candle's END, lv = the level that was swept
inline void addCbo(Line& L, long long t, int dir, const std::string& lv) {
    if ((dir != 1 && dir != -1) || t <= 0 || t > L.now || (L.sig.k && (t < L.sig.t || (t == L.sig.t && L.sig.k == 'C')))) return;   // one candle: Cob, then CBO, then Rly
    L.sig.k = 'B'; L.sig.dir = dir; L.sig.t = t; L.sig.lv = lv.substr(0, lv.find('/')); }

// the environment value: "<ms>|<now>|<sess>|<up>|<dn>|<dir>,<t>,<lv>;..."
inline std::string clean(const std::string& s) { std::string o; for (char c : s) { if (o.size() >= 12) break; if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; } return o; }
inline std::string encode(long long ms, const Line& L) {
    char b[160]; std::snprintf(b, sizeof b, "%lld|%lld|%lld|%.1f|%.1f|", ms, L.now, L.sess, L.up, L.dn);
    std::string o = b;
    for (const Cob& c : L.cobs) { char x[64]; std::snprintf(x, sizeof x, "%d,%lld,", c.dir > 0 ? 1 : -1, c.t); o += x; o += clean(c.lv); o += ';'; }
    o += L.htf > 0 ? "|1" : L.htf < 0 ? "|-1" : "|0";   // (1.4.0) the 3-hour rotation, a 7th field
    if (L.sig.k == 'C' || L.sig.k == 'B' || L.sig.k == 'R') { char x[64]; std::snprintf(x, sizeof x, "|%c,%d,%lld,", L.sig.k, L.sig.dir > 0 ? 1 : -1, L.sig.t); o += x; o += clean(L.sig.lv); }   // (1.6.0) 8th field
    else o += "|-";
    if (L.hasRs) { char x[40]; std::snprintf(x, sizeof x, "|%.4f", L.rs); o += x; } else o += "|-";   // (1.9.0) 9th field: the RS in ADR
    auto sg = [](int v) { return v > 0 ? "1" : v < 0 ? "-1" : "0"; };
    if (L.al.ok) { o += "|"; o += sg(L.al.d); o += ","; o += sg(L.al.h3); o += ","; o += sg(L.al.m3); } else o += "|-";   // (1.12.0) 10th field: the Align read d,h3,m3
    if (L.al.cOk) { o += "|"; o += sg(L.al.c[0]); o += ","; o += sg(L.al.c[1]); o += ","; o += sg(L.al.c[2]); } else o += "|-";   // (1.31.0) 11th field: the three candles now
    if (L.al.ph) { o += "|"; o += sg(L.al.ph); }   // (1.32.0) 12th field, only in a markdown (-1) / markup (1)
    return o;
}
// (1.31.0) a time frame's candle right now: its open = the open of the first bar whose period key is the newest bar's; keys[i] / opens[i] of the closed
// bars (oldest first), then the forming bar. +1 over the open, -1 under it, 0 on it (to a tenth of a tick: float prices)
template <class KeyOf> inline int candleNow(const std::vector<long long>& T, const std::vector<double>& O, long long formT, double formO, double last, double tick, KeyOf keyOf) {
    const long long k = keyOf(formT); double op = formO;
    for (size_t i = std::min(T.size(), O.size()); i-- > 0;) { if (keyOf(T[i]) != k) break; if (std::isfinite(O[i]) && O[i] > 0) op = O[i]; }
    if (!std::isfinite(op) || !(op > 0) || !std::isfinite(last) || !(last > 0)) return 0;
    const double d = last - op, e = tick > 0 ? tick * 0.1 : 1e-9; return d > e ? 1 : d < -e ? -1 : 0; }
inline bool toLL(const std::string& s, long long& v) { if (s.empty() || s.size() > 20) return false; char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return e && *e == 0; }
inline bool toD(const std::string& s, double& v) { if (s.empty() || s.size() > 24) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == 0 && std::isfinite(v) && v >= 0 && v < 1e9; }
inline std::vector<std::string> split(const std::string& s, char d) { std::vector<std::string> f; size_t a = 0; for (;;) { const size_t c = s.find(d, a); if (c == std::string::npos) { f.push_back(s.substr(a)); break; } f.push_back(s.substr(a, c - a)); a = c + 1; } return f; }
inline bool decode(const std::string& mkt, const std::string& v, long long nowMs, Line& L) {
    if (v.size() > 4000) return false;
    const std::vector<std::string> f = split(v, '|'); if (f.size() < 6 || f.size() > 12) return false;   // (1.32.0) 12 = + markdown / markup   // (1.31.0) 11 = + the candles   // (1.12.0) 10 = + the Align read   // (1.9.0) 9 = + the RS in ADR   // (1.4.0) 7 = + the 3-hour rotation; (1.6.0) 8 = + the latest signal
    L = Line(); L.mkt = mkt;
    if (!toLL(f[0], L.ms) || !toLL(f[1], L.now) || !toLL(f[2], L.sess) || !toD(f[3], L.up) || !toD(f[4], L.dn)) return false;
    if (nowMs >= L.ms && nowMs - L.ms > FRESH_MS) return false;
    if (f.size() >= 8 && f[7] != "-") { const std::vector<std::string> g = split(f[7], ','); long long d = 0, t = 0;
        if (g.size() != 4 || (g[0] != "C" && g[0] != "B" && g[0] != "R") || !toLL(g[1], d) || (d != 1 && d != -1) || !toLL(g[2], t) || g[3].size() > 12) return false;
        L.sig.k = g[0][0]; L.sig.dir = (int)d; L.sig.t = t; L.sig.lv = g[3]; }
    if (f.size() >= 9 && f[8] != "-") { if (f[8].empty() || f[8].size() > 24) return false; char* e = nullptr; const double x = std::strtod(f[8].c_str(), &e);
        if (!e || *e != 0 || !std::isfinite(x) || std::fabs(x) > 1000) return false;
        L.rs = x; L.hasRs = true; }
    auto three = [&](const std::string& q, int* a) { const std::vector<std::string> g = split(q, ','); if (g.size() != 3) return false;
        for (int i = 0; i < 3; ++i) { if (g[(size_t)i] == "1") a[i] = 1; else if (g[(size_t)i] == "-1") a[i] = -1; else if (g[(size_t)i] == "0") a[i] = 0; else return false; }
        return true; };
    if (f.size() >= 10 && f[9] != "-") { int a[3] = { 0, 0, 0 }; if (!three(f[9], a)) return false;
        L.al.ok = true; L.al.d = a[0]; L.al.h3 = a[1]; L.al.m3 = a[2]; }
    if (f.size() >= 11 && f[10] != "-") { if (!three(f[10], L.al.c)) return false; L.al.cOk = true; }   // (1.31.0)
    if (f.size() == 12) { if (f[11] == "-1") L.al.ph = -1; else if (f[11] == "1") L.al.ph = 1; else return false; }   // (1.32.0)
    if (f.size() >= 7) { if (f[6] == "1") L.htf = 1; else if (f[6] == "-1") L.htf = -1; else if (f[6] == "0") L.htf = 0; else return false; }
    if (!f[5].empty()) for (const std::string& c : split(f[5], ';')) { if (c.empty()) continue; const std::vector<std::string> g = split(c, ',');
        long long d = 0, t = 0; if (g.size() != 3 || !toLL(g[0], d) || !toLL(g[1], t) || (d != 1 && d != -1)) return false;
        Cob x; x.dir = (int)d; x.t = t; x.lv = g[2]; L.cobs.push_back(x); if ((int)L.cobs.size() > MAX_COBS) return false; }
    return true;
}

// ---- what the box shows --------------------------------------------------------------------------------------------------------
struct SrSig { int dir = 0; long long t = 0; std::string lv; };   // (1.11.0) a market's latest stop run: dir +1 = stops under a low were run (bullish), -1 = over a high; t = its candle's END
struct SrIn { std::string mkt; int dir = 0; long long t = 0; std::string lv; };   // (1.11.0) one market's line from the SR board (lsStopSpike LRA_SSP_ / Price Wave LRA_SRH_)
struct RsChip { std::string pre, post; int dir = 0; unsigned bg = 0, fg = 0; bool fill = false; double score = 0; bool none = false; double r = 0; bool top = false; int htf = 0; Sig sig; SrSig sr; Line::Al al;   // (1.12.0) al = the Align read
    static std::string shortLv(const std::string& v) { std::string o, t; for (size_t i = 0; i <= v.size(); ++i) { const char ch = i < v.size() ? v[i] : '\0'; if (ch == '/' || ch == ' ' || ch == '\0') { o += t == "LonHI" ? "LHI" : t == "LonLO" ? "LLO" : t == "AsiaHI" ? "AHI" : t == "AsiaLO" ? "ALO" : t; if (ch) o += ch; t.clear(); } else t += ch; } return o; }   // (1.11.1) LHI / LLO / AHI / ALO
    int sigKind() const { if ((sig.k == 'C' || sig.k == 'B' || sig.k == 'R') && (!sr.dir || sig.t >= sr.t)) return 2; if (sr.dir) return 1; return 0; }   // (1.16.0) the Signal row: 2 = the Cob or (1.20.0) the CBO / Rly (at or after the SR), 1 = the SR (newer than the Cob, or no Cob), 0 = none
    std::string srTop() const { return sr.dir ? (sr.lv.empty() ? std::string("SR") : "SR " + shortLv(sr.lv)) : std::string("-"); } std::string sigTop() const { return sig.k == 'C' ? (sig.lv.empty() ? std::string("Cob") : "Cob " + shortLv(sig.lv)) : sig.k == 'B' ? std::string(sig.dir > 0 ? "CBO" : "CBD") + (sig.lv.empty() ? std::string() : " " + shortLv(sig.lv)) : sig.k == 'R' ? std::string("Rly") : std::string("-"); } std::string text() const { return pre + (dir > 0 ? " ^" : dir < 0 ? " v" : " ") + post; } };
struct CobChip { std::string pre, post; int dir = 0; unsigned bg = 0, fg = 0; long long t = 0; std::string text() const { return pre + (dir > 0 ? " ^" : " v") + post; } };   // text() = the tests' view; the box draws the arrow
inline std::string clock12(long long t) {
    const long long d = floorDay(t); const int mn = (int)((t - d * 86400) / 60); int h = mn / 60; const int m = mn % 60; const bool pm = h >= 12; h %= 12; if (h == 0) h = 12;
    char b[24]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, pm ? "PM" : "AM"); return b;
}
// (1.21.0) the daily chip first: a signal shows only the way it points now (no chip / "-" = no signal)
inline bool withDaily(const RsChip& c, int dir) { return c.al.ok && c.al.d != 0 && c.al.d == dir; }
inline bool withAll(const RsChip& c, int dir) { return withDaily(c, dir) && c.al.h3 == dir && c.al.m3 == dir; }   // (1.28.0) the three arrows of the Trend row
// a market's line as seen at `clock` (local seconds, the PC): "–" when missing or from another session, "*" when its bars stopped
inline RsChip rsChip(const std::string& mkt, const Line* L, long long clock) {
    RsChip c; const std::string m = label(mkt);
    if (L && L->sig.k && clock - L->sig.t <= SIG_MAX_S) c.sig = L->sig;   // (1.20.0) + the CBO and the Rly, 1 hour   // (1.6.0) the Signal row shows whatever the session; (1.8.0) only a signal of the last 90 minutes; (1.11.0) a Cob only (an older lsSweepCob on another chart may still send an Rly)
    if (L) { c.htf = L->htf; c.al = L->al; if (c.sig.k && (!withDaily(c, c.sig.dir) || (c.sig.k == 'R' && !withAll(c, c.sig.dir)) || (c.sig.k == 'C' && !SIG_COB))) c.sig = Sig(); }   // (1.27.0) every signal only while the daily chip points its way (1.25.0 - 1.26.0: not the CBO / CBD)
      // (1.4.0) the 3-hour rotation shows even before the session has waves; (1.12.0) the Align read too
    if (!L || L->sess != sessionStart(mkt, clock) || rsStart(mkt, L->now) != rsStart(mkt, clock) || (!L->hasRs && !(L->up + L->dn > 0))) { c.pre = m; c.post = "-"; c.fg = C_DIM; c.none = true; c.score = -1e9; return c; }
    const bool old = clock - L->now > STALE_S;
    if (L->hasRs) {   // (1.9.0) the RS in ADR: the sign = the side, the size = the strength (r = 1 + |rs|, so a move under 0.05 ADR stays faintest)
        const double v = L->rs; c.pre = m; c.score = v; c.r = 1.0 + std::fabs(v); char b[24]; std::snprintf(b, sizeof b, "%+.2f", v); c.post = std::string(b) + (old ? "*" : "");
        if (std::fabs(v) < 0.005) { c.fg = C_TXT; return c; }
        c.dir = v > 0 ? 1 : -1; c.fill = true; c.bg = v > 0 ? RS_UP[0] : RS_DN[0]; c.fg = C_WHITE; return c; }
    if (!(L->up > 0) || !(L->dn > 0)) {   // one side only so far
        const int s = L->up > 0 ? 1 : -1; c.score = s * 9.0; c.fill = true; c.bg = s > 0 ? RS_UP[3] : RS_DN[3]; c.fg = C_BLACK;
        c.r = 9; c.pre = m; c.dir = s; c.post = std::string("all") + (old ? "*" : ""); return c; }
    const double Lg = std::log(L->up / L->dn), r = std::exp(std::fabs(Lg)); c.score = Lg; c.r = r; char b[24];
    if (r < 1.005) { c.pre = m; c.post = std::string("1.0x") + (old ? "*" : ""); c.fg = C_TXT; return c; }
    const bool up = Lg > 0;
    if (r < 1.2) { std::snprintf(b, sizeof b, "%.2fx", r); c.fill = true; c.bg = up ? RS_UP[0] : RS_DN[0]; c.fg = C_WHITE; }
    else { std::snprintf(b, sizeof b, "%.1fx", r); const int lvl = r < 1.5 ? 1 : r < 2.0 ? 2 : 3; c.fill = true; c.bg = up ? RS_UP[lvl] : RS_DN[lvl]; c.fg = lvl == 3 ? C_BLACK : C_WHITE; }
    c.pre = m; c.dir = up ? 1 : -1; c.post = std::string(b) + (old ? "*" : ""); return c;
}
// (1.22.0) the order: green chips less red chips (3 green first, 3 red last), then the daily chip, the 4-hour, the hourly (1.28.0 and before: the 30-minute); "-" = 0
inline int trendKey(const RsChip& c) { auto g = [](int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }; const int d = c.al.ok ? g(c.al.d) : 0, h = c.al.ok ? g(c.al.h3) : 0, m = c.al.ok ? g(c.al.m3) : 0; return 100 * (d + h + m) + 9 * d + 3 * h + m; }
inline std::vector<RsChip> rsLine(const std::vector<Line>& lines, long long clock) {
    std::vector<RsChip> o;
    for (const char* m : ORDER) { const Line* f = nullptr; for (const Line& L : lines) if (L.mkt == m) f = &L; o.push_back(rsChip(m, f, clock)); }
    std::stable_sort(o.begin(), o.end(), [](const RsChip& a, const RsChip& b) { return a.score > b.score; });
    // (1.2.0) the shade by rank: bulls from the left (strongest first), bears from the right (weakest first); 4 steps, the leader brightest
    // and outlined; a lean under RS_FLAT stays in the faintest shade whatever its rank
    int nb = 0; for (size_t i = 0; i < o.size(); ++i) { RsChip& c = o[i]; if (!c.fill || c.dir <= 0) continue;
        int lvl = std::max(0, 3 - nb); if (c.r < RS_FLAT) lvl = 0; c.bg = RS_UP[lvl]; c.fg = lvl >= 2 ? C_BLACK : C_WHITE; c.top = nb == 0; ++nb; }
    int nd = 0; for (size_t i = o.size(); i-- > 0;) { RsChip& c = o[i]; if (!c.fill || c.dir >= 0) continue;
        int lvl = std::max(0, 3 - nd); if (c.r < RS_FLAT) lvl = 0; c.bg = RS_DN[lvl]; c.fg = lvl >= 2 ? C_BLACK : C_WHITE; c.top = nd == 0; ++nd; }
    // (1.5.0) the rank instead of the ratio: #1 = the strongest (left) .. #n = the weakest; "*" kept (bars stopped)
    int rk = 0; for (RsChip& c : o) { if (c.none) continue; const bool st = !c.post.empty() && c.post.back() == '*';
        c.post = "#" + std::to_string(++rk) + (st ? "*" : ""); }
    std::stable_sort(o.begin(), o.end(), [](const RsChip& a, const RsChip& b) { return trendKey(a) > trendKey(b); });   // (1.22.0) last: by trend; the same trend = by RS, as before
    return o;
}
// (1.11.0) the SR row: each chip's market gets its latest stop run when its candle ended within SR_MAX_S of the clock (a few minutes ahead =
// another PC clock, allowed); several lines for one market = the newest
inline void attachSR(std::vector<RsChip>& rs, const std::vector<SrIn>& in, long long clock) {
    for (RsChip& c : rs) { c.sr = SrSig(); if (!SIG_SR) continue;   // (1.23.0)
        for (const SrIn& s : in) { if (label(s.mkt) != c.pre || (s.dir != 1 && s.dir != -1) || s.t <= 0 || clock - s.t > SR_MAX_S || s.t - clock > 300 || !withDaily(c, s.dir)) continue;   // (1.21.0) + the daily chip
            if (!c.sr.dir || s.t > c.sr.t) { c.sr.dir = s.dir; c.sr.t = s.t; c.sr.lv = s.lv.substr(0, 12); } } }
}
inline std::vector<CobChip> cobLine(const std::vector<Line>& lines, long long clock) {
    struct X { std::string mkt; Cob c; bool prior; };
    std::vector<X> xs;
    for (const Line& L : lines) {
        const long long s = sessionStart(L.mkt, clock);
        if (L.sess != s && L.sess != sessionStart(L.mkt, s - 1)) continue;   // a line from an older session than the last one
        for (const Cob& c : L.cobs) {
            if (c.t > clock + 300) continue;
            const bool cur = c.t > s, prior = !cur && c.t > s - PRIOR_S && clock < s + PRIOR_SHOW_S;   // bar END times: a bar ending at the open belongs before it
            if (cur || prior) xs.push_back(X{ L.mkt, c, prior });
        }
    }
    std::stable_sort(xs.begin(), xs.end(), [](const X& a, const X& b) { if (a.c.t != b.c.t) return a.c.t > b.c.t; for (const char* m : ORDER) { if (a.mkt == m) return b.mkt != m; if (b.mkt == m) return false; } return false; });
    std::vector<CobChip> o; int rank = 0; long long prevT = -1;
    for (const X& x : xs) {
        if (prevT >= 0 && x.c.t != prevT && !x.prior) { ++rank; }
        prevT = x.c.t;
        const int lvl = x.prior ? 0 : std::max(0, 2 - rank);
        CobChip c; c.t = x.c.t; c.bg = x.c.dir > 0 ? UP3[lvl] : DN3[lvl]; c.fg = lvl == 2 ? C_BLACK : C_WHITE;
        c.pre = label(x.mkt); c.dir = x.c.dir > 0 ? 1 : -1; c.post = (x.c.lv.empty() ? std::string() : x.c.lv + " ") + clock12(x.c.t);
        o.push_back(c);
    }
    return o;
}

// ---- layout -------------------------------------------------------------------------------------------------------------------
// (1.3.0, Rassul 2026-12-04 09:30-09:33 CT "I want the cob line moved to bottom center with the latest to the left. I want the RS line made a
// little taller so it can take up two lines", mockup cob-move.html, "build") TWO boxes: the RS box at the top (each chip two text rows tall:
// the market on row 1, the arrow + ratio on row 2) and the Cob box at the bottom centre (one row, newest left, wraps upwards when needed).
struct Item { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; int dir = 0; };   // k 0 fill, 1 text (bold), 2 text (plain), 3 frame, 4 arrow (dir 1 up / -1 down, in the box)
struct Layout { int l = 0, t = 0, w = 0, h = 0; std::vector<Item> items; };   // (1.3.0) l / t = the box's top-left (the frame)
typedef std::function<int(const std::string&, bool)> TextW;
static const int PAD = 5, GAP = 4, CPAD = 5;

// the white 2 px outline of the leader chip (four fills; the host fills x0..x1+1 / y0..y1+1)
inline void outline(std::vector<Item>& it, int x, int y, int w, int h) {
    it.push_back(Item{ 0, x, y, x + w, y + 1, C_WHITE, "", 0 }); it.push_back(Item{ 0, x, y + h - 1, x + w, y + h, C_WHITE, "", 0 });
    it.push_back(Item{ 0, x, y, x + 1, y + h, C_WHITE, "", 0 }); it.push_back(Item{ 0, x + w - 1, y, x + w, y + h, C_WHITE, "", 0 });
}
// (1.12.0) a coloured outline, 2 px (the Align chip when D and 3H agree)
inline void outline2(std::vector<Item>& it, int x, int y, int w, int h, unsigned col) {
    for (int k = 0; k < 2; ++k) { const int a = x + k, b = y + k, ww = w - 2 * k, hh = h - 2 * k; if (ww < 2 || hh < 2) break;
        it.push_back(Item{ 0, a, b, a + ww, b + 1, col, "", 0 }); it.push_back(Item{ 0, a, b + hh - 1, a + ww, b + hh, col, "", 0 });
        it.push_back(Item{ 0, a, b, a + 1, b + hh, col, "", 0 }); it.push_back(Item{ 0, a + ww - 1, b, a + ww, b + hh, col, "", 0 }); }
}
// the RS box at (x0, y0), at most maxW wide: header "RS", then the chips, each 2 * lineH tall (wraps onto another chip row when narrow)
// (1.18.0, Rassul 2026-12-24 08:09 CT "this is missing a 6E at the top and the alignment needs to be improved") every market's name is bright and every
// market has a frame in the Trend row (green / red when D and 3H agree, grey when not: 6E was dark grey on black and looked missing); the text sits in the
// middle of its row (the host draws a capital 5-6 px under the top of its rectangle: the letters ran into the frame under them); all columns are equally wide (colW)
// when there is room for it, the arrows are as high as the letters
static const int ROW_H = 17, SIG_H = 31, TXT_UP = 2;            // a one-line row, the two-line Signal chip, how far a text's rectangle starts above its row
static const unsigned C_FRAME = 0x004B5563;
static const int SQ_H = 9, SQ_W = 8, SQ_DY = 10;   // (1.33.0) SQ_DY: the arrows stand this much lower when the squares are over them   // (1.31.0) the squares under the arrows: 8 x 8, the Trend row that much taller
static const int PH_PAD = 3, PH_GAP = 2;   // (1.32.0) the split RS chip: each half's padding, the gap between them
static const int LTF_GAP = 5;   // (1.19.0) the 3-minute arrow stands this much apart from the daily and the 3-hour
inline Layout rsLayoutP(const std::vector<RsChip>& rs, int x0, int y0, int maxW, int lineH, const TextW& textW, const std::string& rsHdr, int CPAD, int GAP, int colW = 0, int* widest = nullptr) {   // (1.6.1) the chip padding / gap as parameters
    Layout Lo; if (rs.empty() || maxW < 80 || lineH < 8) return Lo;
    // (1.4.0) each chip row has the HTFR row (one line: the market + its 3-hour arrow) above it, chip for chip in the same columns
    const int chipH = SIG_H, alH = ROW_H + SQ_H, hH = SHOW_HTFR ? lineH + 1 : 0, gH = SHOW_HTFR ? 2 : 0, hdrW = std::max(std::max(std::max(SHOW_HTFR ? textW("HTFR", false) : 0, textW(rsHdr, false)), textW("Setup", false)), std::max(textW("SR", false), textW("Trend", false))) + 6, xs = x0 + PAD + hdrW, aw = std::max(6, lineH / 2);
    std::vector<Item> it; it.reserve(rs.size() * 12 + 4);
    int x = xs, y = y0 + 2, right = x;
    auto headers = [&](int yy) {
        if (SHOW_HTFR) it.push_back(Item{ 2, x0 + PAD, yy, x0 + PAD + hdrW, yy + lineH, C_DIM, "HTFR", 0 });
        const int ya = yy + hH + gH, yr = ya + alH + 2;   // (1.12.0, Rassul 18:01 "put align on top of RS") the Align row first, then RS / SR / Signal
        it.push_back(Item{ 2, x0 + PAD, ya - TXT_UP + SQ_H / 2, x0 + PAD + hdrW, ya - TXT_UP + SQ_H / 2 + lineH, C_DIM, "Trend", 0 });   // (1.14.0, 04:51 "say Trend instead of D 2H 3m"; 1.13.0 one line, "D 3H 3m")
        it.push_back(Item{ 2, x0 + PAD, yr - TXT_UP, x0 + PAD + hdrW, yr - TXT_UP + lineH, C_DIM, rsHdr, 0 });
        // (1.16.0) one row, "Signal": the SR row (1.11.0) and the Signal row combined
        { const int ys = yr + ROW_H + 2 + (SIG_H - ROW_H) / 2 - TXT_UP; it.push_back(Item{ 2, x0 + PAD, ys, x0 + PAD + hdrW, ys + lineH, C_DIM, "Setup", 0 }); } };
    const int rsH = ROW_H;   // (1.10.0) the RS chip is ONE line: arrow, RS ((1.12.0) the market's name moved to the Align chip)
    const int rowH = hH + gH + alH + 2 + rsH + 2 + chipH;   // (1.16.0) one Signal row (SR or Cob); was + 2 + chipH for the SR row (1.11.0)   // (1.13.0) the Align row one line   // (1.6.0) HTFR + RS + Signal; (1.11.0) + the SR row; (1.12.0) + the Align row (on top)
    const int alSw = std::max(aw + 2, textW("-", true)), alG = 2;   // (1.13.0) the Align chip: the name + 3 arrow-head slots on one line
    headers(y);
    for (const RsChip& c : rs) {
        const int sp1 = textW(" ", true);
        const int wPre = textW(c.pre, true), wPost = textW(c.post, true), wM = !c.none && c.al.ph ? textW(c.al.ph > 0 ? "MU" : "MD", true) : 0, wR = (c.dir ? aw + 2 : 0) + wPost, w2 = (wM ? wM + 2 * PH_PAD + PH_GAP + 2 * PH_PAD - 2 * CPAD : 0) + wR;   // (1.32.0) + the "MD" / "MU" half     // (1.10.0) one line; (1.12.0) no name
        const int wA = wPre + 4 + 3 * alSw + 2 * alG + LTF_GAP;   // (1.19.0) + the 3-minute arrow. was 2 * alSw + alG;   // (1.15.0) "ES" + 2 arrow heads (D, 3H; 1.13.0 - 1.14.0: + 3m)
        const int wH = SHOW_HTFR ? wPre + (c.htf ? aw + 3 : textW(" -", true)) : 0;
        // (1.16.0) the Signal chip = the newer of the SR (1.11.0) and the Cob (1.6.0): the sequence is a stop run, then the Cob from it - a Cob at
        // or after the SR shows the Cob, a newer SR shows the SR; "SR ONH" / "Cob PWH" + arrow over the time
        const int sk = c.sigKind(), sDir = sk == 2 ? c.sig.dir : sk == 1 ? c.sr.dir : 0;
        const std::string sT = sk == 2 ? c.sigTop() : sk == 1 ? c.srTop() : std::string("-"), sB = sk == 2 ? clock12(c.sig.t) : sk == 1 ? clock12(c.sr.t) : std::string();
        const int wS = std::max(textW(sT, true) + (sDir ? aw + 3 : 0), sB.empty() ? 0 : textW(sB, false));
        const int own = std::max(std::max(std::max(w2, wH), wS), wA) + 2 * CPAD, w = std::max(own, colW);   // (1.18.0) colW = one width for all
        if (widest) *widest = std::max(*widest, own);
        if (x + w > x0 + maxW - PAD && x > xs) { x = xs; y += rowH + 2; }
        if (SHOW_HTFR) {   // the HTFR chip: green rotating up, red rotating down, "-" unknown
            const int hx = x + (w - wH) / 2;
            if (c.htf) { it.push_back(Item{ 0, x, y, x + w, y + hH, c.htf > 0 ? UP3[1] : DN3[1], "", 0 });
                it.push_back(Item{ 1, hx, y, hx + wPre, y + lineH, C_WHITE, c.pre, 0 });
                it.push_back(Item{ 4, hx + wPre + 3, y + 3, hx + wPre + 3 + aw, y + lineH - 3, C_WHITE, "", c.htf }); }
            else it.push_back(Item{ 1, hx, y, hx + wH, y + lineH, C_DIM, c.pre + " -", 0 });
        }
        {   // (1.12.0, Rassul 17:28 "both the daily and the 3hr are both rotating up or down and have closes below the 3ma, so both will have to be red or
            // both will have to be green", 17:30 "it is based on the last close", 18:01 "put align on top of RS , move the name of the marekt like ES from
            // RS to Align and just have the 3 arrow heads next to it with the time frame like D above the arrow head", 3rd = "3m (this chart)") the
            // Align chip: the market's name, then three arrow heads - D / 3H / 3m (each chart's 3-MA colour at its last closed candle: green up =
            // rotating up and closed above its 3-MA, red down = rotating down and closed below, "-" grey / unknown) with the time frame above each;
            // a green / red outline when D and 3H agree (aligned)
            // (1.13.0, 20:38 "way too tall", form "A") ONE line: the name, then the 3 arrow heads (D, 3H, 3m - the order the row name gives)
            const int ya = y + hH + gH, sx = x + (w - wA) / 2;
            const int v3[3] = { c.al.ok ? c.al.d : 0, c.al.ok ? c.al.h3 : 0, c.al.ok ? c.al.m3 : 0 };
            const bool alg = v3[0] && v3[0] == v3[1];   // (1.14.0, 04:46 / 04:47) in sync = a market to trade (its signals show); not in sync = dimmed: grey name, dark arrows
            it.push_back(Item{ 1, sx, ya - TXT_UP + SQ_H / 2, sx + wPre, ya - TXT_UP + SQ_H / 2 + lineH, C_TXT, c.pre, 0 });   // (1.18.0) always bright; was C_DIM when D and 3H disagree
            const int dy = c.al.cOk ? SQ_DY : 0;   // (1.33.0) the arrows under the squares; no candle known = no squares, the arrows stay where they were
            for (int k = 0; k < 3; ++k) { const int cx = sx + wPre + 4 + k * (alSw + alG) + (k == 2 ? LTF_GAP : 0) + alSw / 2;   // (1.19.0) D, 3H and, a little apart, this 3-minute chart ((1.15.0): D and 3H only)
                if (v3[k]) it.push_back(Item{ 4, cx - aw / 2, ya + 4 + dy, cx - aw / 2 + aw, ya + ROW_H - 4 + dy, v3[k] > 0 ? UP3[alg ? 2 : 1] : DN3[alg ? 2 : 1], "", v3[k] });
                else { const int wd = textW("-", true); it.push_back(Item{ 1, cx - wd / 2, ya - TXT_UP + dy, cx - wd / 2 + wd, ya - TXT_UP + dy + lineH, C_DIM, "-", 0 }); }
                if (c.al.cOk) { const int q = c.al.c[k], sl = cx - SQ_W / 2, st = ya + 4;   // (1.33.0) on top; was ya + ROW_H - 2, under the arrows
                    it.push_back(Item{ 0, sl, st, sl + SQ_W, st + SQ_W, q > 0 ? UP3[2] : q < 0 ? DN3[2] : C_DIM, "", 0 }); } }   // (1.31.0)
            outline2(it, x, ya, w, alH, alg ? (v3[0] > 0 ? UP3[2] : DN3[2]) : C_FRAME);
        }
        const int yc = y + hH + gH + alH + 2;   // the RS chip, under the Align chip (1.12.0; 1.13.0 one line)
        // (1.32.0) the split: the left half = markdown / markup, the RS in the rest (rx, rw); the halves are equal unless the rank needs more room
        int hw = 0; if (wM) { hw = (w - PH_GAP) / 2; if (w - PH_GAP - hw < wR + 2 * PH_PAD) hw = std::max(wM + 2 * PH_PAD, w - PH_GAP - wR - 2 * PH_PAD);
            const bool mu = c.al.ph > 0; it.push_back(Item{ 0, x, yc, x + hw, yc + rsH, mu ? UP3[2] : DN3[2], "", 0 });
            const int mx = x + (hw - wM) / 2; it.push_back(Item{ 1, mx, yc - TXT_UP, mx + wM, yc - TXT_UP + lineH, C_BLACK, mu ? "MU" : "MD", 0 }); }
        const int rx = wM ? x + hw + PH_GAP : x, rw = w - (rx - x);
        if (c.fill) it.push_back(Item{ 0, rx, yc, rx + rw, yc + rsH, c.bg, "", 0 });
        if (c.top) outline(it, rx, yc, rw, rsH);
        int cx = rx + (rw - wR) / 2;   // (1.10.0) "NQ v #1" on one line; (1.12.0) "v +0.31" (the name is in the Align chip)
        (void)sp1;
        if (c.dir) { it.push_back(Item{ 4, cx, yc + 4, cx + aw, yc + ROW_H - 4, c.fg, "", c.dir }); cx += aw + 2; }
        it.push_back(Item{ 1, cx, yc - TXT_UP, cx + wPost, yc - TXT_UP + lineH, c.fg, c.post, 0 });
        {   // (1.16.0) the Signal chip (one row): the newer of the SR and the Cob, green up / red down, its name + arrow over the time; none = "-"
            const int ys = yc + rsH + 2, wT = textW(sT, true);
            if (sDir) { it.push_back(Item{ 0, x, ys, x + w, ys + chipH, sk == 2 && c.sig.k == 'B' && !withDaily(c, sDir) ? C_FRAME : sDir > 0 ? UP3[1] : DN3[1], "", 0 });   // (1.26.0) grey: a CBO / CBD against the daily chip
                const int tx = x + (w - (wT + aw + 3)) / 2; it.push_back(Item{ 1, tx, ys - TXT_UP, tx + wT, ys - TXT_UP + lineH, C_WHITE, sT, 0 });
                it.push_back(Item{ 4, tx + wT + 3, ys + 4, tx + wT + 3 + aw, ys + ROW_H - 4, C_WHITE, "", sDir });
                const int wB = textW(sB, false), bx = x + (w - wB) / 2; it.push_back(Item{ 2, bx, ys + 14 - TXT_UP, bx + wB, ys + 14 - TXT_UP + lineH, C_WHITE, sB, 0 }); }
            else { const int tx = x + (w - wT) / 2, ty = ys + (chipH - ROW_H) / 2 - TXT_UP; it.push_back(Item{ 1, tx, ty, tx + wT, ty + lineH, C_DIM, sT, 0 }); }   // (1.18.0) in the middle
        }
        x += w + GAP; right = std::max(right, x);
    }
    Lo.l = x0; Lo.t = y0; Lo.w = std::min(maxW, right - x0 - GAP + PAD); Lo.h = y + rowH + 3 - y0;
    Lo.items.reserve(it.size() + 1); Lo.items.push_back(Item{ 3, x0, y0, x0 + Lo.w, y0 + Lo.h, C_EDGE, "", 0 });
    Lo.items.insert(Lo.items.end(), it.begin(), it.end());
    return Lo;
}
// (1.6.1, Rassul 22:12 his CL chart: with the Signal row the 7th chip wrapped onto a 2nd row - a tall box, mostly empty) tighter chips
// (2 px padding, 2 px apart) when the normal ones would wrap; wraps only when even those do not fit
// (1.18.0) eqW: as wide as the box may be with equal columns (0 = never): all chips as wide as the widest one when they still fit on one row in it
inline Layout rsLayout(const std::vector<RsChip>& rs, int x0, int y0, int maxW, int lineH, const TextW& textW, const std::string& rsHdr = "RS", int eqW = 0) {
    int widest = 0;
    const Layout A = rsLayoutP(rs, x0, y0, maxW, lineH, textW, rsHdr, CPAD, GAP, 0, &widest);
    const int one = 2 + (SHOW_HTFR ? (lineH + 1) + 2 : 0) + ROW_H + SQ_H + 2 + ROW_H + 2 + SIG_H + 3;   // a single chip row's height: Trend, RS, Signal
    if (A.w == 0) return A;
    if (A.h <= one) {
        if (eqW <= 0) return A;
        static const int TRY[3][2] = { { CPAD, GAP }, { 3, 3 }, { 2, 3 } };   // the normal spacing first, then a little tighter
        for (const int* q : { TRY[0], TRY[1], TRY[2] }) {
            const Layout E = rsLayoutP(rs, x0, y0, maxW, lineH, textW, rsHdr, q[0], q[1], widest - 2 * (CPAD - q[0]));
            if (E.w > 0 && E.h <= one && E.w <= eqW) return E; }
        return A;
    }
    const Layout B = rsLayoutP(rs, x0, y0, maxW, lineH, textW, rsHdr, 2, 2);
    return B.w > 0 && B.h < A.h ? B : A;
}
// the Cob box: centred on cx, its bottom edge ON `bottom`, inside [minX, maxX]; header "Cob", the chips newest-first left to right,
// wrapping onto more rows (the box grows upwards). No Cobs = no box (w 0).
inline Layout cobLayout(const std::vector<CobChip>& cobs, int cx, int bottom, int minX, int maxX, int lineH, const TextW& textW) {
    Layout Lo; const int maxW = maxX - minX; if (cobs.empty() || maxW < 80 || lineH < 8) return Lo;
    const int hdrW = textW("Cob", false) + 6, xs = PAD + hdrW, aw = std::max(6, lineH / 2), sp = textW(" ", true);
    std::vector<Item> it; it.reserve(cobs.size() * 4 + 1);
    int x = xs, y = 2, right = x;   // laid out at (0, 0), moved into place at the end
    it.push_back(Item{ 2, PAD, y, PAD + hdrW, y + lineH, C_DIM, "Cob", 0 });
    for (const CobChip& c : cobs) {
        const int wPre = textW(c.pre, true), wPost = textW(c.post, true), w = wPre + sp + aw + 1 + wPost + 2 * CPAD;
        if (x + w > maxW - PAD && x > xs) { x = xs; y += lineH + 2; }
        it.push_back(Item{ 0, x, y, x + w, y + lineH, c.bg, "", 0 });
        int tx = x + CPAD;
        it.push_back(Item{ 1, tx, y, tx + wPre, y + lineH, c.fg, c.pre, 0 }); tx += wPre + sp;
        it.push_back(Item{ 4, tx, y + 2, tx + aw, y + lineH - 2, c.fg, "", c.dir }); tx += aw + 1;
        it.push_back(Item{ 1, tx, y, tx + wPost, y + lineH, c.fg, c.post, 0 });
        x += w + GAP; right = std::max(right, x);
    }
    const int w = std::min(maxW, right - GAP + PAD), h = y + lineH + 3;
    const int l = std::max(minX, std::min(maxX - w, cx - w / 2)), t = bottom - h;
    Lo.l = l; Lo.t = t; Lo.w = w; Lo.h = h;
    Lo.items.reserve(it.size() + 1); Lo.items.push_back(Item{ 3, l, t, l + w, t + h, C_EDGE, "", 0 });
    for (Item i : it) { i.x0 += l; i.x1 += l; i.y0 += t; i.y1 += t; Lo.items.push_back(i); }
    return Lo;
}

} // namespace cbx
