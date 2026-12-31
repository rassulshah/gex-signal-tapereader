// PURPOSE (Rassul 2026-12-29 20:30 CT, keep it in mind whenever this is worked on, sharpened or improved): the options profile on the RIGHT finds the MAJOR CR and PS in the book, near levels, that can cause a trend reversal.
// Judge every change by that: does it name the strike big enough, and near enough to a key level, to turn the trend? The local CR / PS of a wave is the left profile's job (OptLeftLogic.h).
// LevelsProfLogic.h 1.3.0 (2026-12-26: + the liquidity bars) - 1.1.0 (2026-12-22, Limit Profile 2.99.0; 1.0.0 = 2026-12-21, 2.98.0; with the independent review REVIEW-298 fixes and his 18:01 picks) - THE LEVELS PROFILE: the Key Levels column redrawn as the Options Profile
// mirrored, with the key levels on it.
// Rassul 2026-12-21 16:30 CT "i want to redesign the levels profile so it is similar to the options profile but with key levels", 16:31 "make
// the lqiudity profile 25%smaller and this options key levels profile bigger 25%", 16:57 "lets start by just making it look like the options
// profile without key levels and then we will add step by step", 16:59 "the options profiel has the ps and cr badges and the amounts facing
// price so you need to do the same", 17:01 "get rid of the level like 7420 because we will use the price axis , so move the levels provile to
// the right of liquidity", 17:02 "the bars should be facing price", 17:06 "ok now add the key levels", 17:11 "this looks correct ... build"
// (mockup levels-profile-step2.html); his picks 17:20: PS / CR on every qualifying level (the 2.97.0 rule; one of each since 1.1.0) and V>OI only on
// the PS / CR rows.
// 1.1.0 (Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr and then they are mentioned in the read on top"): the host passes the
// one PS and the one CR (kol::walls); each gets its badge on its strike row when that is on screen, and both (1.5x or more, else none) are named in the read on
// top: "PS PFL 7350 7.3x - 34.8 pts" (its key level when one is within a strike step, the strike, the ratio, the distance of the strike).
//   column   [L, R] right of the Liquidity column, left of the price axis (the Limit Profile's Key Levels slot)
//   header   a dot (green = MenthorQ grid fresh) + "Levels" centred, "MenthorQ <grid time>" under it
//   rows     every MenthorQ strike whose price (strike + the chart's contract offset) is inside the band: from price outward (left to right)
//            [key level names][PS / CR badge (one of each, 1.1.0), ratio under it][tags][bars <- anchored at the right edge, pointing toward price].
//            No strike number - the price axis shows it. (1.7.0) a level that is not the PS / CR: its strike's ratio stands where their badge would
//   bars     calls above the row, puts below; dark = open interest (the bar's base), bright = traded today (the tip); one scale for the column
//   tags     (1.4.0: of every strike of the grid) mOI on the strike with the most open interest on each side (puts below price, calls above), mV the same for today's volume, both on
//            one strike = mV over OI; line 2: mG on the strike with the biggest net
//            GEX (max gamma). (V>OI until 2026-12-22: true on nearly every strike with 0DTE volume)
//   names    (1.8.0) each key level at its OWN price (was: on the nearest strike's row). Two at one price stand one over the other, half a badge up and down at most; more = the "+" of the nearest badge.
//            One behind the header or the edge markers: named by the host's edge marker. Its strike's ratio stays on the strike's row
//   fallback the host keeps the 2.97.0 badge column when this returns !ok: no grid, no price, a column under MIN_W, no room. (1.8.0) no strike on the screen (zoomed in between two) = the panel with the levels and no bars
//   density  as the Options Profile: rows under 26 px apart = no ratio under the badge and one tag; under 14 px = text only on rows that
//            carry a level, a PS / CR or mOI
//   liquidity (1.3.0) Rest (LRA_LQR_, the Liquidity column's record): each big order resting goes to its nearest level - a strike or a key level at its true price -
//            within LIQ_ATR (0.5) of the 3-minute ATR(13), a key level's to its strike row. The normal level = the middle one of the strikes that have any (at least
//            one big order); a bar only at LIQ_X (2.0x) and more of it. Its length = the lots against the biggest on screen. The orders near no level: the biggest price
//            first, with what rests within a quarter ATR of it, one bar at that price by the same rule
// SDK-free: the host passes its y mapping (chart price -> pixel) and text width; tests_lqz/t_lvp.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include "KeyOptLogic.h"

namespace lvp {

static const char* const VERSION = "1.9.0";   // 1.9.0 (2026-12-31, Rassul 09:28 CT "im not seeing the liquidity in the options lelvesl profile"): every big order of the exchange that rested an hour can show, at its own price
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (2026-12-31, Rassul 08:32 CT, LonHI circled on his copper chart, "the levels should not move from their actual place"): every level name at its own price; behind the header = the edge marker names it
// was static const char* const VERSION = "1.7.2";   // 1.7.2 (2026-12-29 19:58 CT, Rassul "you cannot have ps so close to the top , so it was cr"): the ratio beside a level close to the top of the last hour is its calls', close to the bottom its puts' (kol::endSide). 1.7.0 (2026-12-29, Rassul 18:25 CT on his gold chart "add the ratio to the levels also"): the strike's ratio beside every level, where the PS / CR has its badge - the same number as the Options Profile's: puts at / under price, calls over it, against the average strike; bold in its colour from 2.0x, else grey
// was static const char* const VERSION = "1.6.4";   // 1.6.4 (2026-12-29 15:47 CT): the prior session's POC / LPoc by the session's name
// was static const char* const VERSION = "1.6.3";   // 1.6.3 (2026-12-29, Rassul 13:42 CT on his NQ chart "i dont see ratios for some of the PS and CR") the ratio is always at the badge, tight rows too: under it, over it when the other badge or a tag stands there; 1.6.2 (2026-12-29, Rassul 12:05 CT "for the CR and PS coming from the options levels profile, only have the shaded region gcoming from the right,without all the writing"): the band without its line
// was static const char* const VERSION = "1.6.1";   // 1.6.1 (2026-12-29, Rassul 11:28 CT "use ATR instead so i know how many atr the support and resistance is from price", the "7.0 pts" circled): In.atr - the read on top says "1.6 ATR"
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (2026-12-29, Rassul 09:38 CT "i want some band for this put support or call resistant level", 09:39 "yes buyild"): In.band = the PS / CR band behind the rows
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (2026-12-27, Rassul 15:13 CT "did you make sure that the levels are also in the options levels profile too ?", 15:16 "fix"): the bars come from every order of the exchange (Rest::one), the same orders and lots as the session chart's lines (Rest::O::line, always shown)
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (2026-12-26, Rassul 19:19 CT "need to make this less wider , if there is more than 1 indication like mv and oi , just put it on top of each other instead of next to each other.  have upto two badges max like open and phrh ontop of each other instead of next to each other, then you can bring the bades closer to the right") mV over OI, at most two level names per strike and one over the other, the liquidity bar under its strike's bars (was: 76 px of its own left of them), the column 194 px (was 326)
// was static const char* const VERSION = "1.3.2";   // 1.3.2 (2026-12-26, the review Rassul asked for at 16:23 CT): with fewer than 3 strikes that have big orders the normal level is one big order (a big one was its own yardstick and never showed); why there are no bars
// was static const char* const VERSION = "1.3.1";   // (1.3.1, Rassul 2026-12-26 16:21 CT "its too noisey .  just keep it simple  with the ratio  and the amount") the liquidity bar reads "17x-874" - no time; narrower. was "1.3.0": (1.3.0, Rassul 2026-12-26 15:23 CT "i also want to merge the lquidity profile with the options levels profile looking for significant liqudity around levels .  so it would just show the liquidity to the left of the bars that are already there", 15:33 "yes, go", 15:34 "you can put the liquidity ratio in the liquidity bar also") THE LIQUIDITY BAR: the big orders resting within half an ATR of a level, purple, left of its option bars; inside it "17x-1h50m-874" (16:01 "put a dash like 17x-1h50m-874"): the ratio in whole numbers, how long at least half of the lots have rested, the lots (15:42 "put the number and the ratio inside", 15:58 "include the time in the the bar so make the font smaller", "round the liqudiity to an integer"). Big orders too far from every level get a bar of their own at their price (15:58 "any significant liqudity that stands out , show it because many times it may exceed a level"). was "1.2.2":   // (1.2.2, Rassul 2026-12-25 09:24 CT "yes ,  lets just keep it simple") no mG tag, as the Options Profile (OptLeftLogic 1.9.0). (1.2.1, Rassul 2026-12-24 08:21 CT) the read: resistance (CR) on top, support (PS) under it. (1.2.0, Rassul 2026-12-23 19:06 CT "keep the tags , get rid of the amounts", 19:54 "this will be our base line") no amount: the badge and the tags sit next to the bars, the names get its room. was "1.1.2": (1.1.2, Rassul 2026-12-23 10:24 CT, his ES chart, 7391: a red "62.7k" beside a longer green bar) the number = the longer bar, in its colour, as the Options Profile (a PS / CR badge keeps its own side). was "1.1.1", was "1.0.0"
static const int NAME_W = 54;       // (1.4.0) the names' room: one name wide ("AsiaHI+"), two stacked   // was PROF_W = 123: the part right of the names, which took all the rest (up to 3 names side by side)
static const int TAG_W = 27;        // (1.4.0) the tags' room ("mOI", or mV over OI)
static const int MIN_W = 160;       // narrower than this: the host keeps the 2.97.0 badge column   // was 220
static const int BAR_W = 60, BAR_H = 6, BADGE_W = 22, HEAD_H = 40;
static const unsigned C_PUT_OI = 0x00166534, C_PUT = 0x0022C55E, C_CALL_OI = 0x007F1D1D, C_CALL = 0x00EF4444, C_TXT = 0x00E6E8EB,
                      C_MUT = 0x009AA3AD, C_AMBER = 0x00EAB308, C_BADGE_TXT_G = 0x00101A10, C_BADGE_TXT_R = 0x001A0B0B;

static const int LIQ_W = 0 /* (1.4.0) no room of its own any more; was 76 */, LIQ_BAR = 64, LIQ_BH = 14, LIQ_FS = 9; static const double LIQ_X = 2.0, LIQ_ATR = 0.5, LIQ_CROWD = 1.5; static const int LIQ_CROWD_N = 5;   /* (1.9.0) where five or more big orders stand around one strike (the euro): this many times the middle one */   // (1.3.0) the room for the bar and its gaps; the longest bar; its height and text size
static const unsigned C_LIQ = 0x00A78BFA, C_LIQ_TXT = 0x00140F26;
// (1.3.0) the Liquidity column's record LRA_LQR_ (lqn::encRest): on = the entry is there (the column is on this chart), t = as of (0 = no order record), at = price, lots
struct Rest { bool on = false, one = false; long long ms = 0, t = 0, big = 0; double atr = 0; struct O { double px = 0; long long n = 0, since = 0; bool line = false; };   // (1.5.0) one: every entry = all the orders resting at one price (the exchange's book), a level shows its biggest price, not a sum; line: a line of the session chart stands on it
    std::vector<O> at; std::string why = "no Liquidity column"; };
inline Rest decRest(const std::string& s, long long nowMs, long long maxAgeMs)
{
    Rest r; if (s.empty()) return r;
    const auto inum = [](const std::string& x, long long& v) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; v = std::strtoll(x.c_str(), &e, 10); return e && *e == '\0'; };
    const auto num = [](const std::string& x, double& v) { if (x.empty() || x.size() > 32) return false; char* e = nullptr; v = std::strtod(x.c_str(), &e); return e && *e == '\0' && std::isfinite(v); };
    std::vector<std::string> f; size_t a = 0; while (f.size() < 4) { const size_t e = s.find('|', a); if (e == std::string::npos) break; f.push_back(s.substr(a, e - a)); a = e + 1; }
    r.on = true; if (f.size() != 4 || s.size() > 32000 || !inum(f[0], r.ms) || !inum(f[1], r.t) || !inum(f[2], r.big) || !num(f[3], r.atr) || r.big < 0 || r.atr < 0) { r.t = 0; r.why = "unreadable"; return r; }
    if (nowMs < r.ms || nowMs - r.ms > maxAgeMs) { r.t = 0; r.why = "old"; return r; }
    while (a < s.size()) { size_t e = s.find(',', a); if (e == std::string::npos) e = s.size(); const std::string q = s.substr(a, e - a); a = e + 1; const size_t k = q.find('='), m = q.find('@'); Rest::O x;
        if (k == std::string::npos || m == std::string::npos || m < k || !num(q.substr(0, k), x.px) || !inum(q.substr(k + 1, m - k - 1), x.n) || !inum(q.substr(m + 1), x.since) || x.n <= 0 || r.at.size() >= 500) { r.at.clear(); r.t = 0; r.why = "unreadable"; return r; } r.at.push_back(x); }
    r.why = r.t > 0 ? "live" : "no order record"; return r;
}

struct Lvl {                        // one shown key-level row of the host (already merged / named)
    std::string name;               // compact badge text ("PFH+", "AsiaHI")
    double px = std::nan("");       // the level's chart price
    bool chip = false;              // (1.1.0) it names the PS or the CR: it sits on that strike's row, first
    double chipK = std::nan("");    // that strike (MenthorQ's terms)
    bool key = true;                // a key level (filled chip) - placed before the gamma / volume outlines on a shared row
};
// (1.5.0) which names a strike with more than two of them shows: the day / week / overnight / Asia / London levels, then the last session's VPoc and LPoc, then Open and the prior hour, then the volume ones
inline int classOf(const Lvl& v) { std::string n = v.name.substr(0, v.name.find('/')); while (!n.empty() && n.back() == '+') n.pop_back();
    if (n == "VPoc" || n == "LPoc" || n == "APoc" || n == "ALPoc" || n == "LnPoc" || n == "LnLPoc" || n == "DyPoc" || n == "DyLPoc") return 1;   // (1.6.4) + the session's name in them (SessPocs.h)
    if (!v.key) return 3;
    return n == "Open" || n == "PhrH" || n == "PhrL" || n == "PHH" || n == "PHL" ? 2 : 0; }
// (1.6.0) k = 3: a translucent fill (fill), under everything of the rows
struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; unsigned col = 0, fill = 0; bool bold = false; int fs = 10; int align = 0; std::string s; };   // k: 0 fill, 1 text (align 0 left / 1 right / 2 centre, l,t = anchor, t = middle), 2 line
// a level's name badge: left x, middle y, width. merged = its name is inside another badge's "+" (the host draws no chip for it but keeps
// its line, tick and record); plus = this badge ends with "+" (more levels on its row); tickX = where the tick from its true price ends
struct Pos { bool on = false; int x = 0, y = 0, w = 0; int row = -1; bool moved = false, merged = false, plus = false; int tickX = 0; };
// (1.6.2) a PS (strike .. strike + pts) or CR (strike - pts .. strike) zone in chart prices; pull = the pullback's (Options Profile), else the day's
struct Zone { double k = 0, pts = 0; bool ps = true, pull = false; Zone(double a = 0, double b = 0, bool c = true, bool d = false) : k(a), pts(b), ps(c), pull(d) {} };
struct In {
    const kol::Grid* G = nullptr;
    double off = 0;                 // chart price - MenthorQ price
    double last = std::nan("");     // the last chart price
    int L = 0, R = 0, top = 0, bot = 0;   // the column and the band under the IRT title row
    int fs = 10, kf = 9, bh = 16;   // profile text pt, name badge pt, badge height
    std::string gridTime;           // "2:33 PM"
    int upRows = 0, dnRows = 0;     // edge-marker rows the host draws at the band's top / bottom (bh + 2 each)
    std::vector<std::pair<std::string, unsigned> > head;   // extra read lines under the title (text, colour)
    kol::Chip ps, cr;               // (1.1.0) the one PS and the one CR (kol::walls; .on = false: none) - badges and the header's read lines
    std::string psName, crName;     // (1.1.0) the key level that names each ("PFL", "LonHI+"; "" = none within a strike step)
    bool stale = false;             // (review 1.4) the grid is not fresh: the profile stays, the dot is amber (no PS / CR - the host passes none)
    int dec = 2;                    // price decimals (the distance text)
    const Rest* rest = nullptr;     // (1.3.0) the big orders resting (null / not on: no liquidity room)
    double typP = 0, typC = 0;      // (1.7.0) the average strike's puts / calls near price (kol::walls; 0 = no ratios at the levels)
    double close1 = std::nan("");   // (1.7.0) the last completed candle's close: decides the side while price stands on a strike
    double hTop = std::nan(""), hBot = std::nan(""), leftPs = std::nan(""), leftCr = std::nan(""), endAtr = 0;   // (1.7.2) endAtr: the ATR kol::walls used; leftPs / leftCr = the Options column's PS / CR; the last hour's high / low (chart prices)
    double atr = 0;                 // (1.6.1) the 3-minute ATR in points: the distance of the PS / CR in the read on top (0 = not known: in points)
    std::vector<Zone> zones;        // (1.6.0; 1.6.2: a list) the PS / CR zones that go through the column (the day's)
};
struct Out {
    bool ok = false; std::string why;
    std::vector<Item> items; std::vector<Pos> pos; std::vector<char> edge; int edges = 0;   // (1.8.0) edge: a level whose own price is behind the header / the edge markers (1 above, 2 below): no badge, the host's edge marker names it
    int rows = 0, rowsText = 0, hidden = 0, moved = 0, ps = 0, cr = 0, voi = 0, moi = 0, mv = 0, mg = 0, namesCut = 0;
    int bandTop = 0, bandBot = 0, upY = 0, dnY = 0; double mx = 0; int gap = 0;
    std::string liqWhy;   // (1.3.2) why no liquidity bar can be drawn
    int bands = 0;   // (1.6.0) PS / CR bands drawn
    int lvR = 0, lvRhid = 0;   // (1.7.0) ratios drawn at the levels, left out for room
    int liq = 0, liqHid = 0, liqOwn = 0; double liqNorm = 0; long long liqMax = 0;   // (1.3.0) liquidity bars drawn, texts / bars left out for room, bars away from every level, the normal level, the biggest on screen
};

static const double BIG_X = 2.0, SIDE_STEP = 0.25;   // (1.7.0) as the Options Profile (OptLeftLogic.h)
inline std::string sizeText(double r) { char b[16]; if (r >= 9.95) std::snprintf(b, sizeof b, "%.0fx", r); else std::snprintf(b, sizeof b, "%.1fx", std::floor(r * 10 + 0.5 + 1e-9) / 10); return b; }
inline std::string ratioText(double r) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", std::floor(r * 10.0 + 0.5) / 10.0); return b; }
// a merged name for the badge: the first name, "+" when more ("PFH/PDH/VAH/PWH" -> "PFH+"); more chips on the row add the "+" too
inline std::string shortName(const std::string& first, bool moreChips)
{
    std::string t = first; const size_t sl = t.find('/');
    if (sl != std::string::npos) return t.substr(0, sl) + "+";
    return moreChips ? t + "+" : t;
}

// (1.6.0) the band of a PS (strike .. strike + pts) or a CR (strike - pts .. strike) between two pixel rows: its top, bottom and the strike's row; false = none of it is there
static const unsigned C_ZONE_PUT = 0x000A3B1C, C_ZONE_CALL = 0x00481414;   // 30% of the badge colours, as the Options Profile's zone (translucent)
static const double BAND_ATR = 0.5;   // half a normal candle (ATR 13)
template <class Y> bool bandY(double k, double pts, bool ps, Y yOf, int lo, int hi, int& t, int& b, int& ys) {
    if (!(k > 0) || !(pts > 0) || !std::isfinite(k) || !std::isfinite(pts)) return false;
    ys = yOf(k); const int yf = yOf(ps ? k + pts : k - pts); t = std::min(ys, yf); b = std::max(ys, yf); if (b - t < 3) { if (ps) t = b - 3; else b = t + 3; }   // never thinner than 3 px
    t = std::max(t, lo); b = std::min(b, hi); return b > t; }

// yOf(chart price) -> pixel; tw(text, pt, bold) -> pixels
template <class Y, class TW>
Out layout(const In& in, const std::vector<Lvl>& lv, Y yOf, TW tw)
{
    Out o; o.pos.assign(lv.size(), Pos());
    const int W = in.R - in.L;
    if (!in.G || !in.G->ok()) { o.why = "no grid"; return o; }
    if (W < MIN_W) { o.why = "column too narrow"; return o; }
    if (!std::isfinite(in.last) || !(in.last > 0) || !std::isfinite(in.off)) { o.why = "no price"; return o; }
    const kol::Grid& G = *in.G; const size_t n = G.k.size();
    const double lastM = in.last - in.off;   // price in MenthorQ's terms
    auto add = [&](int k, int l, int t, int r, int b, unsigned col, unsigned fill, bool bold, int fs, int al, const std::string& s) {
        Item it; it.k = k; it.l = l; it.t = t; it.r = r; it.b = b; it.col = col; it.fill = fill; it.bold = bold; it.fs = fs; it.align = al; it.s = s; o.items.push_back(it); };
    // header: dot + "Levels" centred, "MenthorQ <time>" under it
    const int cx = (in.L + in.R) / 2, ty = in.top + 9, sy = in.top + 26;
    {   const int tw0 = tw("Levels", in.fs + 1, true);
        const int dl = cx - tw0 / 2 - 14; const unsigned dot = in.stale ? C_AMBER : C_PUT; add(0, dl, ty - 4, dl + 8, ty + 4, dot, dot, false, in.fs, 0, "");
        add(1, cx, ty, 0, 0, C_TXT, 0, true, in.fs + 1, 2, "Levels");
        add(1, cx, sy, 0, 0, C_MUT, 0, false, in.fs, 2, (G.src.empty() ? std::string("MenthorQ") : G.src) + " " + in.gridTime); }   // (2026-12-22) "SPX 2:41 PM" when the numbers are the SPX chain's (NQ: NDX)
    int headH = HEAD_H;
    std::vector<std::pair<std::string, unsigned> > head;
    for (int sd = 1; sd >= 0; --sd) {   // the read on top, always, on screen or not: (1.2.1, Rassul 2026-12-24 08:21 CT "put the red resistnace value on top and the support below so swap ps with CR") the CR, then the PS
        const kol::Chip& c = sd == 0 ? in.ps : in.cr; if (!c.on || !std::isfinite(c.k)) continue;
        const std::string nm = sd == 0 ? in.psName : in.crName, a0 = sd == 0 ? "PS " : "CR ", rt = ratioText(c.ratio), kt = kol::strikeText(c.k);
        char d[48]; const double ds = std::fabs(c.k + in.off - in.last); const bool at = in.atr > 0 && std::isfinite(in.atr);
        if (at) std::snprintf(d, sizeof d, " \xB7 %.1f ATR", ds / in.atr); else std::snprintf(d, sizeof d, " \xB7 %.*f pts", std::max(0, std::min(6, in.dec)), ds);   // (1.6.1) was always in points
        std::string t = a0 + (nm.empty() ? std::string() : nm + " ") + kt + " " + rt + d;
        if (tw(t, in.fs, false) > W - 12 && !at) { std::string e = d; const size_t z = e.find(" pts"); if (z != std::string::npos) e.erase(z); t = a0 + (nm.empty() ? std::string() : nm + " ") + kt + " " + rt + e; }   // (1.4.0) too long: without "pts"
        if (tw(t, in.fs, false) > W - 12) t = a0 + (nm.empty() ? kt : nm) + " " + rt + d;   // too long: the name without the strike
        if (tw(t, in.fs, false) > W - 12) t = a0 + kt + " " + rt;
        head.push_back(std::make_pair(t, sd == 0 ? C_PUT : C_CALL)); }
    for (const std::pair<std::string, unsigned>& h : in.head) head.push_back(h);
    if (!head.empty()) {   // the read lines, left-aligned, a rule under them (as the Options Profile)
        int y = in.top + HEAD_H + 2;
        for (const std::pair<std::string, unsigned>& h : head) { add(1, in.L + 6, y, 0, 0, h.second, 0, false, in.fs, 0, h.first); y += 19; }
        add(2, in.L + 4, y - 6, in.R - 4, y - 6, 0x003A4350, 0, false, in.fs, 0, ""); headH = y - in.top + 2; }
    const int rowH = in.bh + 2;
    o.bandTop = in.top + headH + in.upRows * rowH; o.bandBot = in.bot - in.dnRows * rowH;
    o.upY = in.top + headH + rowH / 2; o.dnY = in.bot - rowH / 2;
    if (o.bandBot - o.bandTop < 30) { o.why = "no room"; o.items.clear(); return o; }
    // the strikes in the band
    struct Row { size_t i; int y; double putOI, putV, callOI, callV, putI, callI; bool below; };
    std::vector<Row> rows;
    for (size_t i = 0; i < n; ++i) {
        const double px = G.k[i] + in.off; const int y = yOf(px);
        if (y - 14 < o.bandTop || y + 22 > o.bandBot) continue;   // (review minor) room for the two-tag stack and the ratio under the badge
        Row r; r.i = i; r.y = y; r.putOI = std::max(0.0, G.oiP[i]); r.putV = std::max(0.0, G.put[i]); r.callOI = std::max(0.0, G.oiC[i]);
        r.callV = std::max(0.0, G.vol[i] - G.put[i]); r.putI = r.putOI + r.putV; r.callI = r.callOI + r.callV; r.below = G.k[i] <= lastM; rows.push_back(r);
    }
    for (const Zone& z : in.zones) {   // (1.6.0) the zones go on through the column to its right edge; the rows stand on them. (1.6.2) only the shading: no line at the strike
        int t = 0, b = 0, ys = 0; if (bandY(z.k, z.pts, z.ps, yOf, o.bandTop, o.bandBot, t, b, ys)) { add(3, in.L + 1, t, in.R, b, 0, z.ps ? C_ZONE_PUT : C_ZONE_CALL, false, in.fs, 0, ""); ++o.bands; } }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.y < b.y; });   // top first
    // (1.8.0) zoomed in between two strikes: the panel stays, with the levels at their prices and no bars. Was: "no strike on screen", the host's 2.97.0 badges, which push one another away from their lines
    int gap = 1000; for (size_t i = 1; i < rows.size(); ++i) gap = std::min(gap, std::abs(rows[i].y - rows[i - 1].y));
    o.gap = gap;
    const int h = std::max(2, std::min(BAR_H, gap / 2 - 1));
    const bool oneTag = gap < 26, keyOnly = gap < 14;
    double mx = 0; for (const Row& r : rows) mx = std::max(mx, std::max(r.putI, r.callI)); o.mx = mx;
    // mOI: the most open interest on each side
    long moiP = -1, moiC = -1, mvP = -1, mvC = -1;   // mvP / mvC: (2026-12-22 16:02 "lets use mG, mV and mOI") the most volume today, puts below / calls above
    {   // (1.4.0, Rassul 2026-12-26 19:23 CT "why do multiple levels have the smae tags lik mV OI ?", 19:29 "only have two indication , for mv and oi and move the mg to the gamma profile instead") ONE mV and ONE OI:
        // the strike of the WHOLE grid with the most volume today and the one with the most open interest (calls + puts); a tag only when that strike is on the screen. Was: the biggest of the rows on
        // screen on each side of price - with one row over price that row always had both. (moiP / mvP hold them, moiC / mvC stay -1)
        long gO = -1, gV = -1; const auto oi = [&](size_t i) { return std::max(0.0, G.oiP[i]) + std::max(0.0, G.oiC[i]); }; const auto vo = [&](size_t i) { return std::max(0.0, G.vol[i]); };
        for (size_t i = 0; i < n; ++i) { if (vo(i) > 0 && (gV < 0 || vo(i) > vo((size_t)gV))) gV = (long)i; if (oi(i) > 0 && (gO < 0 || oi(i) > oi((size_t)gO))) gO = (long)i; }
        for (size_t j = 0; j < rows.size(); ++j) { if ((long)rows[j].i == gO) moiP = (long)j; if ((long)rows[j].i == gV) mvP = (long)j; } }
    // each level -> its strike row
    double step = 0; for (size_t i = 1; i < n; ++i) { const double d = G.k[i] - G.k[i - 1]; if (d > 0 && (step <= 0 || d < step)) step = d; }
    const double eps = step > 0 ? step * 1e-6 : 1e-9;
    std::vector<long> rowOf(lv.size(), -1);   // (1.8.0) the strike whose ratio and orders a level takes; its name stands at its own price (lvY)
    static const int NOY = -2147483647; std::vector<int> lvY(lv.size(), NOY); o.edge.assign(lv.size(), 0);
    for (size_t L = 0; L < lv.size(); ++L) {
        const Lvl& x = lv[L]; if (!std::isfinite(x.px)) continue;
        lvY[L] = yOf(x.px); if (lvY[L] < o.bandTop || lvY[L] > o.bandBot) { o.edge[L] = lvY[L] < o.bandTop ? 1 : 2; ++o.edges; continue; }
        long best = -1;
        if (x.chip && std::isfinite(x.chipK)) for (size_t j = 0; j < rows.size(); ++j) if (std::fabs(G.k[rows[j].i] - x.chipK) <= eps) { best = (long)j; break; }
        if (best < 0) {
            const double m = x.px - in.off; const bool ps = x.px <= in.last;
            for (size_t j = 0; j < rows.size(); ++j) {
                if (best < 0) { best = (long)j; continue; }
                const double d = std::fabs(G.k[rows[j].i] - m), db = std::fabs(G.k[rows[(size_t)best].i] - m);
                const double ij = ps ? rows[j].putI : rows[j].callI, ib = ps ? rows[(size_t)best].putI : rows[(size_t)best].callI;
                if (d < db - eps || (std::fabs(d - db) <= eps && ij > ib)) best = (long)j; }
            if (best >= 0) { double nk = 1e300; for (const double k : G.k) nk = std::min(nk, std::fabs(k - m)); const double hs = 0.5 * kol::usualStep(G.k) + eps; if (std::fabs(G.k[rows[(size_t)best].i] - m) > nk + eps || m > G.k.back() + hs || m < G.k.front() - hs) best = -1; } }   // (1.8.0) its own strike has no row (under the header) or the grid ends before it: no other strike's ratio beside it
        rowOf[L] = best;
    }
    std::vector<std::vector<size_t> > names(rows.size()); for (size_t L = 0; L < lv.size(); ++L) if (rowOf[L] >= 0) names[(size_t)rowOf[L]].push_back(L);   // the levels at each strike
    std::vector<const kol::Chip*> wallOf(rows.size(), nullptr);   // (1.1.0) the PS / CR strike's row
    for (size_t j = 0; j < rows.size(); ++j) { if (in.ps.on && std::fabs(G.k[rows[j].i] - in.ps.k) <= eps) wallOf[j] = &in.ps; else if (in.cr.on && std::fabs(G.k[rows[j].i] - in.cr.k) <= eps) wallOf[j] = &in.cr; }
    struct Bar { int y = 0; long long n = 0; bool own = false, line = false; }; std::vector<Bar> liqB;
    // (1.3.0) the liquidity of every strike of the grid (on screen or not: the normal level does not change with the zoom)
    std::vector<long long> lots(n, 0); std::vector<char> ln(n, 0); std::vector<Rest::O> lone, top(n); double norm = 0; const bool liqOn = in.rest && in.rest->on;
    if (liqOn && !in.rest->one && in.rest->t > 0 && in.rest->atr > 0) {
        const double reach = LIQ_ATR * in.rest->atr + eps;
        std::vector<double> nearK(lv.size(), 1e300); for (size_t L = 0; L < lv.size(); ++L) for (const double k : G.k) nearK[L] = std::min(nearK[L], std::fabs(k + in.off - lv[L].px));   // (review) a level whose own strike has no row (under the header) sits on a far row: its orders do not go there
        for (const Rest::O& q : in.rest->at) {
            const double m = q.px - in.off; long bi = -1; double bd = 1e300;
            {   const size_t hi = (size_t)(std::lower_bound(G.k.begin(), G.k.end(), m) - G.k.begin()); for (size_t c = hi > 0 ? hi - 1 : 0; c <= hi && c < n; ++c) { const double d = std::fabs(G.k[c] - m); if (d < bd - eps) { bd = d; bi = (long)c; } } }
            for (size_t L = 0; L < lv.size(); ++L) { if (rowOf[L] < 0 || !std::isfinite(lv[L].px) || std::fabs(G.k[rows[(size_t)rowOf[L]].i] + in.off - lv[L].px) > std::max(step, nearK[L]) + eps) continue; const double d = std::fabs(lv[L].px - q.px); if (d < bd - eps) { bd = d; bi = (long)rows[(size_t)rowOf[L]].i; } }
            if (!(bi >= 0 && bd <= reach)) lone.push_back(q);
            else if (!in.rest->one) lots[(size_t)bi] += q.n;
            else if (q.line == (ln[(size_t)bi] != 0) ? q.n > lots[(size_t)bi] : q.line) {
                if (ln[(size_t)bi]) lone.push_back(top[(size_t)bi]);   // two of the session chart's lines at one level: the smaller one keeps a bar at its own price
                lots[(size_t)bi] = q.n; ln[(size_t)bi] = q.line; top[(size_t)bi] = q; }
            else if (q.line) lone.push_back(q); }   // (1.5.0) the price with the most; the session chart's line before any other
        std::vector<long long> v; for (const long long x : lots) if (x > 0) v.push_back(x);
        if (v.size() >= 3) { std::sort(v.begin(), v.end()); norm = v.size() % 2 ? (double)v[v.size() / 2] : 0.5 * (double)(v[v.size() / 2 - 1] + v[v.size() / 2]); }
        norm = std::max(norm, (double)std::max(1LL, in.rest->big)); }
    // (1.9.0, Rassul 2026-12-31 09:28 CT on copper "im not seeing the liquidity in the options lelvesl profile", 09:29 "in other markets too ... alot of the times") THE EXCHANGE'S ORDERS: every one on the list (big for its market, an hour or
    // more at its price) can show; the biggest of each strike and of each key level (within LIQ_ATR of it), at its own price. Was: only at twice the middle one of these big orders - a bar on 4% to 18% of the day session's candles (gold 44%), now
    // 57% to 90%, one or two at a time (the exchange's records of Dec 22, 23 and 29). "2x-" in its text = twice the usual big one or more. A line of the session chart always has its bar
    if (liqOn && in.rest->one && in.rest->t > 0) {
        const double us = kol::usualStep(G.k), reach = in.rest->atr > 0 ? LIQ_ATR * in.rest->atr + eps : 0; std::vector<const Rest::O*> atK(n, nullptr), atL(lv.size(), nullptr), show; std::vector<long long> lnK(n, 0), lnL(lv.size(), 0); std::map<long long, const Rest::O*> atX; std::map<long long, std::vector<long long> > cell; std::map<const Rest::O*, long long> cellOf;
        for (const Rest::O& q : in.rest->at) { if (q.n <= 0 || !std::isfinite(q.px)) continue; const double m = q.px - in.off; long bk = -1, bl = -1; double dk = 1e300, dl = 1e300;
            {   const size_t hi = (size_t)(std::lower_bound(G.k.begin(), G.k.end(), m) - G.k.begin()); for (size_t c = hi > 0 ? hi - 1 : 0; c <= hi && c < n; ++c) { const double d = std::fabs(G.k[c] - m); if (d < dk - eps) { dk = d; bk = (long)c; } } }
            for (size_t L = 0; L < lv.size(); ++L) { const double d = std::isfinite(lv[L].px) ? std::fabs(lv[L].px - q.px) : 1e300; if (d <= reach && d < dl - eps) { dl = d; bl = (long)L; } }
            const bool past = m > G.k.back() + 0.5 * us + eps || m < G.k.front() - 0.5 * us - eps;   // beyond the grid's last strike: a strike's width at a time
            if (!past && bk >= 0) lots[(size_t)bk] = std::max(lots[(size_t)bk], q.n);
            const long long ck = past || bk < 0 ? 1000000 + (long long)(us > 0 ? std::floor(m / us + 0.5) : 0) : bk; cell[ck].push_back(q.n); cellOf[&q] = ck; const int yq = yOf(q.px); if (yq - LIQ_BH / 2 < o.bandTop || yq + LIQ_BH / 2 > o.bandBot) continue;   // off the screen: it counts for the usual size, it does not hide a smaller one that is on it
            if (q.line) { show.push_back(&q); if (bl >= 0 && dl < dk - eps) lnL[(size_t)bl] = std::max(lnL[(size_t)bl], q.n); else if (!past && bk >= 0) lnK[(size_t)bk] = std::max(lnK[(size_t)bk], q.n); continue; }
            const Rest::O*& c = bl >= 0 && dl < dk - eps ? atL[(size_t)bl] : past || bk < 0 ? atX[us > 0 ? (long long)std::floor(m / us + 0.5) : 0] : atK[(size_t)bk];
            if (!c || q.n > c->n || (q.n == c->n && std::fabs(q.px - in.last) < std::fabs(c->px - in.last))) c = &q; }
        std::vector<long long> v; for (const long long x : lots) if (x > 0) v.push_back(x);
        if (v.size() >= 3) { std::sort(v.begin(), v.end()); norm = v.size() % 2 ? (double)v[v.size() / 2] : 0.5 * (double)(v[v.size() / 2 - 1] + v[v.size() / 2]); }
        norm = std::max(norm, (double)std::max(1LL, in.rest->big));
        for (auto& x : cell) std::sort(x.second.begin(), x.second.end());
        for (size_t c = 0; c < n; ++c) if (atK[c] && atK[c]->n > lnK[c]) show.push_back(atK[c]);   // beside a line of the session chart: only a bigger one
        for (size_t L = 0; L < lv.size(); ++L) if (atL[L] && atL[L]->n > lnL[L]) { const std::vector<long long>& c = cell[cellOf[atL[L]]]; if ((int)c.size() < LIQ_CROWD_N || (double)atL[L]->n >= std::min(LIQ_X * norm, LIQ_CROWD * (double)c[(c.size() - 1) / 2])) show.push_back(atL[L]); }   // orders at price after price (the euro: 100 lots every half pip): a level's only when it stands out; a strike's biggest always shows
        for (const auto& x : atX) show.push_back(x.second);
        for (const Rest::O* q : show) {
            Bar b; b.y = yOf(q->px); b.n = q->n; b.line = q->line; b.own = true; const int y0 = b.y; int best = 4; for (const Row& r : rows) if (std::abs(r.y - y0) < best) { best = std::abs(r.y - y0); b.own = false; b.y = r.y; }   // on its strike: under the strike's bars, as before
            if (b.own && (b.y - LIQ_BH / 2 < o.bandTop || b.y + LIQ_BH / 2 > o.bandBot)) continue; liqB.push_back(b); } }
    o.liqNorm = norm;
    if (norm > 0 && !in.rest->one) for (const Row& r : rows) if ((double)lots[r.i] >= LIQ_X * norm || (ln[r.i] && lots[r.i] > 0)) { Bar b; b.y = r.y; b.n = lots[r.i]; b.line = ln[r.i] != 0; liqB.push_back(b); }
    if (norm > 0 && !in.rest->one) {   // (1.3.0) the orders near no level: the price with the most first, what rests within a quarter ATR of it with it
        std::map<double, long long> at; std::map<double, char> sl; for (const Rest::O& q : lone) { at[q.px] += q.n; if (q.line) sl[q.px] = 1; } const double near4 = 0.25 * in.rest->atr + eps;
        while (!at.empty()) { double px = 0; long long top = 0; bool tl = false; for (const auto& q : at) { const bool z = sl.count(q.first) != 0; if (z == tl ? q.second > top : z) { top = q.second; px = q.first; tl = z; } }
            Bar b; b.own = true; b.line = tl && in.rest->one; if (in.rest->one) b.n = top; else for (const Rest::O& q : lone) if (at.count(q.px) && std::fabs(q.px - px) <= near4) b.n += q.n;
            for (auto it = at.begin(); it != at.end();) { if (it->first == px || (std::fabs(it->first - px) <= near4 && !(in.rest->one && sl.count(it->first)))) it = at.erase(it); else ++it; }   // (1.5.0) another line of the session chart keeps its own
            if ((double)b.n < LIQ_X * norm && !tl) continue;
            b.y = yOf(px); if (b.y - LIQ_BH / 2 < o.bandTop || b.y + LIQ_BH / 2 > o.bandBot) continue;
            liqB.push_back(b); } }
    for (const Bar& b : liqB) o.liqMax = std::max(o.liqMax, b.n);
    // geometry (left to right, from price outward): names [L+4, xP-4) | badge [xP, xP+BADGE_W] | tags | bars <- R-6
    // (1.4.0) the liquidity bar has no room of its own: it goes under its strike's bars
    const int xP = in.L + 4 + NAME_W + 2, bL = xP, bR = xP + BADGE_W, tagX = bR + 1;   // (1.4.0) the names' room is fixed   // (1.1.1) was + 4: IRT draws left text about 4 px further right
    const int barR = in.R - 6, barW = std::max(20, std::min(BAR_W, barR - (tagX + TAG_W) - 4));
    std::vector<int> tagY; const bool oneL = in.rest && in.rest->one;   // (1.9.0) the rows with a tag: elsewhere its room is free for a liquidity bar
    std::vector<int> optW(rows.size(), 0);   // (1.4.0) how far each row's option bars reach
    std::vector<std::pair<int, int> > badgeY;   // (1.7.0) top / bottom of what stands in the badge column
    // the rows
    for (size_t j = 0; j < rows.size(); ++j) {
        const Row& r = rows[j]; const int y = r.y; const kol::Chip* wl = wallOf[j];
        const bool moiRow = (long)j == moiP || (long)j == moiC, mvRow = (long)j == mvP || (long)j == mvC, keyRow = wl || moiRow || mvRow || !names[j].empty();
        const bool txt = !keyOnly || keyRow; ++o.rows; if (txt) ++o.rowsText;
        const double m = mx > 0 ? mx : 1.0;
        const int wcO = (int)std::lround(barW * r.callOI / m), wcV = (int)std::lround(barW * r.callV / m), wpO = (int)std::lround(barW * r.putOI / m), wpV = (int)std::lround(barW * r.putV / m);
        optW[j] = std::max(wcO + wcV, wpO + wpV);
        if (wcO > 0) add(0, barR - wcO, y - h - 1, barR, y - 1, C_CALL_OI, C_CALL_OI, false, in.fs, 0, "");   // (review minor) no zero-width boxes
        if (wcV > 0) add(0, barR - wcO - wcV, y - h - 1, barR - wcO, y - 1, C_CALL, C_CALL, false, in.fs, 0, "");
        if (wpO > 0) add(0, barR - wpO, y + 1, barR, y + h + 1, C_PUT_OI, C_PUT_OI, false, in.fs, 0, "");
        if (wpV > 0) add(0, barR - wpO - wpV, y + 1, barR - wpO, y + h + 1, C_PUT, C_PUT, false, in.fs, 0, "");
        if (!txt) continue;
        std::vector<std::string> tg; if (wl && kol::vOverOi(*wl)) ++o.voi;   // (2026-12-22) V>OI: counted for the status file, no longer drawn (true nearly everywhere)
        if (moiRow && mvRow) { tg.push_back("mV"); tg.push_back("OI"); } else if (moiRow || mvRow) tg.push_back(mvRow ? "mV" : "OI");   // (1.4.0) one over the other; was "mV,OI", "mOI"
        o.moi += moiRow; o.mv += mvRow;
        if (oneTag && tg.size() > 1) for (size_t q = 0; q < rows.size(); ++q) if (q != j && std::abs(rows[q].y - y) < 27 && ((long)q == moiP || (long)q == moiC || (long)q == mvP || (long)q == mvC)) { tg.resize(1); break; }   // (1.4.0) close rows: two only where no other tag is near
        int ty2 = y; if (tg.size() == 1 && moiP >= 0 && mvP >= 0 && moiP != mvP) { const int oy = rows[(size_t)(moiRow ? mvP : moiP)].y, dd = std::abs(oy - y); if (dd < 13) ty2 += (y < oy ? -1 : 1) * ((13 - dd) / 2 + 1); }   // (review) mV and OI on neighbours of a tight grid: a little apart
        if (!tg.empty()) tagY.push_back(y);
        if (tg.size() == 1) add(1, tagX, ty2, 0, 0, C_TXT, 0, false, in.fs, 0, tg[0]);
        else if (tg.size() == 2) { add(1, tagX, y - 6, 0, 0, C_TXT, 0, false, in.fs, 0, tg[0]); add(1, tagX, y + 7, 0, 0, C_TXT, 0, false, in.fs, 0, tg[1]); }
        if (wl) { const kol::Chip& c = *wl; const unsigned cc = c.ps ? C_PUT : C_CALL;
            add(0, bL, y - 8, bR, y + 7, cc, cc, false, in.fs, 0, "");
            add(1, (bL + bR) / 2, y, 0, 0, c.ps ? C_BADGE_TXT_G : C_BADGE_TXT_R, 0, true, in.fs, 2, c.ps ? "PS" : "CR");
            {   // (1.6.3) was: only when every row of the grid stood 26 px apart
                int cost[2] = { 0, 0 }; for (int q = 0; q < 2; ++q) { const int ry = y + (q ? -16 : 16); if (ry - 8 < o.bandTop || ry + 8 > o.bandBot) cost[q] += 4;
                    for (size_t u = 0; u < rows.size(); ++u) { if (u == j) continue; const int d = std::abs(rows[u].y - ry); if (wallOf[u] && d < 15) cost[q] += 8; if (d < 13 && ((long)u == moiP || (long)u == moiC || (long)u == mvP || (long)u == mvC)) cost[q] += 1; if (d < 13 && !names[u].empty()) cost[q] += 1; } }
                const int q = cost[1] < cost[0] ? 1 : 0; add(1, (bL + bR) / 2, y + (q ? -16 : 16), 0, 0, cc, 0, true, in.fs, 2, ratioText(c.ratio)); badgeY.push_back(std::make_pair(y - 8, y + 7)); badgeY.push_back(std::make_pair(y + (q ? -23 : 9), y + (q ? -9 : 23))); }
            if (c.ps) ++o.ps; else ++o.cr; }
    }
    if (in.typP > 0 || in.typC > 0) {   // (1.7.0) every other level's ratio on its strike's row, in the badge column; no room (tight rows): the one nearer to price stays
        std::vector<size_t> q; for (size_t j = 0; j < rows.size(); ++j) if (!wallOf[j] && !names[j].empty()) q.push_back(j);
        std::stable_sort(q.begin(), q.end(), [&](size_t a, size_t b) { return std::fabs(G.k[rows[a].i] - lastM) < std::fabs(G.k[rows[b].i] - lastM); });
        const double us = kol::usualStep(G.k);
        for (const size_t j : q) { const Row& r = rows[j]; const double k = G.k[r.i], c = std::fabs(k - lastM) <= SIDE_STEP * us + 1e-9 && std::isfinite(in.close1) && in.close1 > 0 ? in.close1 - in.off : lastM;
            const double sq = 0.25 * us; const int es = std::fabs(k + in.off - in.leftCr) <= sq ? -1 : std::fabs(k + in.off - in.leftPs) <= sq ? 1 : kol::endSide(k, in.endAtr, in.hTop - in.off, in.hBot - in.off); const bool put = es ? es > 0 : k <= c + 1e-9; const double typ = put ? in.typP : in.typC, x = put ? r.putI : r.callI; if (!(typ > 0) || !std::isfinite(x)) continue;
            bool ok = true; for (const std::pair<int, int>& u : badgeY) if (r.y - 6 < u.second && u.first < r.y + 6) ok = false;   // 13 px between two lines of 10 pt
            if (!ok) { ++o.lvRhid; continue; }
            const std::string t = sizeText(x / typ); const bool big = std::floor(x / typ * 10 + 0.5 + 1e-9) / 10 >= BIG_X - 1e-9;
            add(1, (bL + bR) / 2, r.y, 0, 0, big ? (put ? C_PUT : C_CALL) : C_MUT, 0, big, in.fs, 2, t); badgeY.push_back(std::make_pair(r.y - 7, r.y + 7)); ++o.lvR; } }
    // (1.3.0) the liquidity bars, the biggest first: (1.4.0) under the option bars of its strike, from the same right edge, the text inside; one away from every level at its
    // own price. Rows too close, or a bar already there: left of its row's option bars, with the text when it fits there, else a thin one
    if (o.liqMax > 0) {
        std::stable_sort(liqB.begin(), liqB.end(), [](const Bar& a, const Bar& b) { return a.line != b.line ? a.line : a.n > b.n; });   // (1.5.0) the session chart's lines first
        struct Box4 { int l, t, r, b; }; std::vector<Box4> put; for (size_t j = 0; j < rows.size(); ++j) put.push_back(Box4{ barR - optW[j], rows[j].y - h - 1, barR, rows[j].y + h + 1 });
        const auto clear = [&](const Box4& q) { if (q.t < o.bandTop || q.b > o.bandBot) return false; for (const Box4& u : put) if (q.l < u.r && u.l < q.r && q.t < u.b && u.t < q.b) return false; return true; };
        for (const Bar& b : liqB) {
            const std::string rt = ((double)b.n >= LIQ_X * norm ? std::to_string((long long)std::llround((double)b.n / norm)) + "x-" : std::string()) + (b.n >= 10000 ? std::to_string((b.n + 500) / 1000) + "k" : std::to_string(b.n));
            const int room = barR - (tagX + TAG_W), need = tw(rt, LIQ_FS, true) + 6, w = std::min(room, std::min(std::max((int)std::lround((double)LIQ_BAR * (double)b.n / (double)o.liqMax), need), std::max(LIQ_BAR, need)));
            const int bh2 = b.own ? LIQ_BH : std::max(12, std::min(LIQ_BH, gap - 2 * h - 4));   // between its strike's option bars and the next strike's
            const int t0 = b.own ? b.y - LIQ_BH / 2 : b.y + h + 3; Box4 q{ barR - w, t0, barR, t0 + bh2 };
            const auto drawn = [&](const Box4& z) { add(0, z.l, z.t, z.r, z.b, C_LIQ, C_LIQ, false, in.fs, 0, ""); add(1, z.l + (z.r - z.l) / 2, (z.t + z.b) / 2, 0, 0, C_LIQ_TXT, 0, true, LIQ_FS, 2, rt); ++o.liq; o.liqOwn += b.own; put.push_back(z); };
            const auto shifted = [&]() { if (need > room || !b.own) return false; for (int s = 1; s <= (b.line && !oneL ? 2 * LIQ_BH : 8); ++s) for (int g : { -s, s }) { q.t = t0 + g; q.b = q.t + LIQ_BH; if (clear(q)) return true; } return false; };
            if ((need <= room && (!oneL || !b.own) && clear(q)) || (!oneL && shifted())) { drawn(q); continue; }
            const auto side = [&](int cy, int& xe, int& x0) { int own = 0; for (size_t j = 0; j < rows.size(); ++j) if (rows[j].y == cy || (oneL && std::abs(rows[j].y - cy) <= LIQ_BH / 2 + h)) own = oneL ? std::max(own, optW[j]) : optW[j];
                bool tagHere = !oneL; for (const int t : tagY) if (std::abs(t - cy) < LIQ_BH / 2 + 14) tagHere = true; xe = barR - own - 3; x0 = tagHere ? tagX + TAG_W : tagX + 8; };
            int xe = 0, x0 = 0; bool got = false;
            if (oneL) {   // (1.9.0) at its own height: from the right edge, else left of the option bars there; no room = the nearest height with room, 8 px away at most (its strike's row: 14, as far as under the bars)
                for (int s = 0; s <= (b.own ? 8 : LIQ_BH) && !got; ++s) for (int k = 0; k < (s ? 2 : 1) && !got; ++k) { const int cy = b.y + (k ? s : -s); Box4 z{ barR - w, cy - LIQ_BH / 2, barR, cy - LIQ_BH / 2 + LIQ_BH };
                    if (need <= room && clear(z)) { drawn(z); got = true; break; }
                    side(cy, xe, x0); if (xe - need >= x0) { z.r = xe; z.l = xe - std::min(std::max(w, need), xe - x0); if (clear(z)) { drawn(z); got = true; } } }
                if (got) continue; }
            side(b.y, xe, x0);
            if (!oneL && gap >= LIQ_BH + 1 && xe - need >= x0) { const int w3 = std::min(w, xe - x0); const Box4 z{ xe - w3, b.y - LIQ_BH / 2, xe, b.y - LIQ_BH / 2 + LIQ_BH }; if (clear(z)) { drawn(z); continue; } }
            const int w2 = std::max(3, std::min(xe - x0, (int)std::lround(24.0 * (double)b.n / (double)o.liqMax))); q = Box4{ xe - w2, b.y - 3, xe, b.y + 3 };
            if (xe - w2 >= x0 && clear(q)) { add(0, q.l, q.t, q.r, q.b, C_LIQ, C_LIQ, false, in.fs, 0, ""); ++o.liq; o.liqOwn += b.own; put.push_back(q); }
            ++o.liqHid; } }
    // (1.8.0, Rassul 2026-12-31 08:32 CT on his copper chart "the levels should not move from their actual place") THE NAMES: each at its own price, not on a strike's row. A badge shifts by half its height at most, so it
    // always stands on its own line: two at one price stand one over the other (his 12-26 rule). One with no such room goes into the "+" of the nearest badge: which one stays = the one that names the PS / CR, its class
    // (classOf), the nearer to price, the higher. One behind the header or an edge marker (in.edge) has no badge here: the host names it at the edge
    const int nL = in.L + 4, nR = xP - 4, plusW = tw("+", in.kf, true), D = (in.bh + 1) / 2;
    std::vector<size_t> ord; for (size_t L = 0; L < lv.size(); ++L) if (lvY[L] != NOY) { if (o.edge[L]) continue; ord.push_back(L); }
    std::vector<int> cl(lv.size(), 0); for (const size_t L : ord) { cl[L] = classOf(lv[L]); if (cl[L] == 2) { cl[L] = 0; for (const size_t q : ord) if (classOf(lv[q]) == 1 && std::abs(lvY[q] - lvY[L]) < 2 * in.bh) cl[L] = 2; } }   // Open and the prior hour step back only for a VPoc / LPoc next to them
    std::stable_sort(ord.begin(), ord.end(), [&](size_t a, size_t b) { if (lv[a].chip != lv[b].chip) return lv[a].chip; if (cl[a] != cl[b]) return cl[a] < cl[b];
        const double da = std::fabs(lv[a].px - in.last), db = std::fabs(lv[b].px - in.last); if (std::fabs(da - db) > 1e-9) return da < db; return lv[a].px > lv[b].px; });
    std::vector<size_t> kept, out; std::vector<int> lo, hi;
    const auto fits = [&](const std::vector<size_t>& v) { const int n2 = (int)v.size(); lo.assign(v.size(), 0); hi.assign(v.size(), 0);
        for (int q = 0; q < n2; ++q) { lo[q] = std::max(lvY[v[q]] - D, o.bandTop + in.bh / 2); if (q) lo[q] = std::max(lo[q], lo[q - 1] + in.bh); }
        for (int q = n2 - 1; q >= 0; --q) { hi[q] = std::min(lvY[v[q]] + D, o.bandBot - in.bh / 2); if (q + 1 < n2) hi[q] = std::min(hi[q], hi[q + 1] - in.bh); if (hi[q] < lo[q]) return false; }
        return true; };
    for (const size_t L : ord) { std::vector<size_t> v = kept; size_t at = 0; while (at < v.size() && (lvY[v[at]] < lvY[L] || (lvY[v[at]] == lvY[L] && lv[v[at]].px >= lv[L].px))) ++at; v.insert(v.begin() + (long)at, L); if (fits(v)) kept.swap(v); else out.push_back(L); }
    if (fits(kept) && !kept.empty()) {   // as near to their prices as they can stand together (least squares), inside their limits
        std::vector<std::pair<double, int> > bl; for (size_t q = 0; q < kept.size(); ++q) { bl.push_back(std::make_pair((double)(lvY[kept[q]] - (int)q * in.bh), 1));
            while (bl.size() > 1 && bl[bl.size() - 2].first > bl.back().first) { const std::pair<double, int> z = bl.back(); bl.pop_back(); std::pair<double, int>& y = bl.back(); y.first = (y.first * y.second + z.first * z.second) / (y.second + z.second); y.second += z.second; } }
        size_t q = 0; for (const std::pair<double, int>& b : bl) for (int c = 0; c < b.second; ++c, ++q) { const size_t L = kept[q]; Pos& p = o.pos[L]; p.on = true; p.x = nL; p.tickX = nL; p.y = std::max(lo[q], std::min(hi[q], (int)std::lround(b.first) + (int)q * in.bh));
            p.w = std::min(tw(lv[L].name, in.kf, true) + 12, nR - nL);   // (1.8.0) was + 8: IRT draws the text about 4 px further right, "LonHI" stood on the badge's edge
            p.row = (int)rowOf[L]; p.moved = std::abs(p.y - lvY[L]) > 1; o.moved += p.moved; } }
    for (const size_t L : out) { long into = -1; for (const size_t q : kept) if (into < 0 || std::abs(o.pos[q].y - lvY[L]) < std::abs(o.pos[(size_t)into].y - lvY[L])) into = (long)q;
        if (into < 0) { ++o.hidden; continue; }
        Pos& d = o.pos[(size_t)into]; Pos& p = o.pos[L]; p = d; p.merged = true; p.plus = false; p.moved = true; p.row = (int)rowOf[L];
        if (!d.plus) { d.plus = true; if (lv[(size_t)into].name.empty() || lv[(size_t)into].name.back() != '+') d.w += plusW; }
        if (d.x + d.w > nR) d.w = std::max(0, nR - d.x);
        ++o.namesCut; }
    o.ok = true; o.why = "ok";
    return o;
}

}   // namespace lvp
