// OptProfileLogic.h 1.0.0 (2026-12-09 13:00 CT) - lsOptionsProfile, the separate OPTIONS PROFILE (SDK-free; tests_opf/t_opf.cpp).
// Rassul 2026-12-09: "lets make this part of the seperate options profile" (11:35), "the 30m change ... will indicate the change since the last 30 min"
// (11:12), "lets only use the poc in the opt vol column" (11:10), "for the opoc use cyan color with white outline" (11:13), "only keep these 3 lines,
// opres opsup and opoc" (11:15), the read under the column headers, support and resistance on separate lines, green / red when good (11:31-12:05),
// "lets build without gex" (12:50), "next to the key levels but to their left. show mockup first" (12:58), "ok build" (13:00).
// Mockup: claude.ai/artifact/9kwzPMNxoUgNgcQmmPcrx1.
//   Opt Vol   options traded today per strike (calls + puts, MenthorQ) = the newest OVH row; ratio = value / median of the strikes in the band
//   30m       contracts added in the last 30 minutes = newest row minus the last row at / before (newest - 30 min)
//   band      strikes within 1 expected move (the file's EM) of price
//   OpRes / OpSup   the biggest Opt Vol strike above / below price in the band
//   OPoc      the retracement POC of the Opt Vol column: the zone from the Rly / Cob origin to its 38.2% retracement (the 38.2% edge moved OUT to
//             the next strike toward the extreme), the first strike at 2.0x+ counting from the origin, else the biggest; none without a Rly / Cob
//   state     the 30m ratio: Building 2.0x+, Holding 1.0x+, Quiet under 1.0x
//   good      OpRes with 70%+ calls and not Quiet = red ("resistance to respect", the 20-day study: heavy calls above held 65-70% vs 58%);
//             OpSup Building = green (not yet proven - the nightly test decides)
#pragma once
#include "OptVolLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace opf {

static const char* const VERSION = "1.0.0";
static const long long WIN_S = 1800;            // the 30m change window
static const double STRONG = 2.0, GOOD_CALLS = 0.70, R38 = 0.382;

struct Row { double k = 0, px = 0, tot = 0, puts = -1, add = 0, rTot = 0, rAdd = 0; bool inBand = false; };
struct Ctx { int dir = 0; double org = 0, ext = 0; };   // chart prices (lsSweepCobZig's latest Rly / Cob)
struct Out {
    bool ok = false, hasAdd = false; std::string why;
    std::vector<Row> rows;                       // every strike, chart price ascending
    int up = -1, dn = -1, poc = -1;              // indexes into rows
    long long t1 = 0, t0 = 0;                    // the 30m window (CT keys): newest row and the row it is compared with
    double medTot = 0, medAdd = 0, below = 0, above = 0;
};

inline double med(std::vector<double> x) { return ovl::medianPos(std::move(x)); }

inline int stateOf(const Out& o, int i)   // 2 Building, 1 Holding, 0 Quiet, -1 unknown
{
    if (i < 0 || !o.hasAdd || !(o.medAdd > 0)) return -1;
    const double q = o.rows[(size_t)i].add / o.medAdd; return q >= STRONG ? 2 : q >= 1.0 ? 1 : 0;
}
inline const char* stateText(int s) { return s == 2 ? "Building" : s == 1 ? "Holding" : s == 0 ? "Quiet" : "-"; }
inline double putShare(const Row& r) { return (r.puts >= 0 && r.tot > 0) ? std::min(1.0, r.puts / r.tot) : -1; }

// H = the file's volume history, off = the contract offset (chart - MenthorQ), px = the chart's last price, em = the expected move
inline Out build(const ovl::Hist& H, double off, double px, double em, const Ctx& c)
{
    Out o;
    if (!H.ok()) { o.why = "no options volume in the dealer file"; return o; }
    if (!(px > 0) || !std::isfinite(px)) { o.why = "no price"; return o; }
    if (!(em > 0) || !std::isfinite(em)) em = 0.01 * px;
    const size_t n = H.k.size(), g = H.v.size() - 1;
    int a = -1; const long long want = H.t[g] - WIN_S;
    for (int j = (int)g - 1; j >= 0; --j) if (H.t[(size_t)j] <= want) { a = j; break; }
    o.t1 = H.t[g]; o.t0 = a >= 0 ? H.t[(size_t)a] : 0; o.hasAdd = a >= 0 && H.t[g] / 86400 == H.t[(size_t)a] / 86400;
    const bool pOk = H.p.size() == H.v.size() && H.p[g].size() == n;
    std::vector<double> bt, ba;
    for (size_t i = 0; i < n; ++i) {
        Row r; r.k = H.k[i]; r.px = H.k[i] + off; r.tot = H.v[g][i]; r.puts = pOk ? H.p[g][i] : -1;
        r.add = o.hasAdd ? std::max(0.0, H.v[g][i] - H.v[(size_t)a][i]) : 0;
        r.inBand = std::fabs(r.px - px) <= em + 1e-9;
        if (r.inBand) { bt.push_back(r.tot); ba.push_back(r.add); }
        o.rows.push_back(r);
    }
    o.medTot = med(bt); o.medAdd = med(ba);
    for (Row& r : o.rows) { r.rTot = o.medTot > 0 ? r.tot / o.medTot : 0; r.rAdd = o.medAdd > 0 ? r.add / o.medAdd : 0; }
    double bu = 0, bd = 0;
    for (size_t i = 0; i < o.rows.size(); ++i) { const Row& r = o.rows[i]; if (!r.inBand || !(r.tot > 0)) continue;
        if (r.px > px + 1e-9) { if (r.tot > bu) { bu = r.tot; o.up = (int)i; } o.above += r.add; }
        else if (r.px < px - 1e-9) { if (r.tot > bd) { bd = r.tot; o.dn = (int)i; } o.below += r.add; } }
    // OPoc: the retracement zone of the latest Rly / Cob, in strike terms (chart price - off)
    if ((c.dir == 1 || c.dir == -1) && c.org > 0 && c.ext > 0 && std::fabs(c.ext - c.org) > 0) {
        const double org = c.org - off, ext = c.ext - off, r38 = ext - R38 * (ext - org);
        const bool upw = ext > org;   // the wave went up (a Rly / bullish Cob): the pullback zone runs from the 38.2% DOWN to the origin
        double sp = 0; { std::vector<double> d; for (size_t i = 1; i < n; ++i) d.push_back(H.k[i] - H.k[i - 1]); sp = med(d); }
        if (!(sp > 0)) sp = 1;
        double edge = r38;   // the 38.2% edge moved OUT to the next strike toward the extreme
        if (upw) { for (size_t i = 0; i < n; ++i) if (H.k[i] >= r38 - 1e-9) { edge = H.k[i]; break; } }
        else { for (size_t i = n; i-- > 0;) if (H.k[i] <= r38 + 1e-9) { edge = H.k[i]; break; } }
        const double zlo = upw ? org - sp / 2 : edge, zhi = upw ? edge : org + sp / 2;
        std::vector<int> z; for (size_t i = 0; i < n; ++i) if (o.rows[i].k >= zlo - 1e-9 && o.rows[i].k <= zhi + 1e-9 && o.rows[i].tot > 0) z.push_back((int)i);
        std::sort(z.begin(), z.end(), [&](int x, int y) { return std::fabs(o.rows[(size_t)x].k - org) < std::fabs(o.rows[(size_t)y].k - org); });
        for (int i : z) if (o.medTot > 0 && o.rows[(size_t)i].tot / o.medTot >= STRONG) { o.poc = i; break; }
        if (o.poc < 0) { double b = 0; for (int i : z) if (o.rows[(size_t)i].tot > b) { b = o.rows[(size_t)i].tot; o.poc = i; } }
    }
    o.ok = true; return o;
}

inline bool goodRes(const Out& o) { if (o.up < 0) return false; const double p = putShare(o.rows[(size_t)o.up]); return p >= 0 && (1 - p) >= GOOD_CALLS && stateOf(o, o.up) >= 1; }
inline bool goodSup(const Out& o) { return o.dn >= 0 && stateOf(o, o.dn) == 2; }

inline std::string fmtPx(double v, int dec) { char b[32]; std::snprintf(b, sizeof b, "%.*f", std::max(0, std::min(6, dec)), v); return b; }
inline std::string strikeTxt(double k) { char b[32]; if (std::fabs(k - std::round(k)) < 1e-6) std::snprintf(b, sizeof b, "%.0f", k); else std::snprintf(b, sizeof b, "%g", k); return b; }
inline std::string cpText(const Row& r) { const double p = putShare(r); if (p < 0) return ""; char b[16]; std::snprintf(b, sizeof b, p >= 0.5 ? "P%.0f%%" : "C%.0f%%", (p >= 0.5 ? p : 1 - p) * 100.0); return b; }
// the line label: "OpRes 3850" or, on another contract, "OpRes 7369.25 (7300)"
inline std::string levelName(const char* tag, const Row& r, double off, int dec) { std::string s = std::string(tag) + " " + fmtPx(r.px, dec); if (std::fabs(off) > 1e-9) s += " (" + strikeTxt(r.k) + ")"; return s; }
inline std::string hhmm(long long key) { const long long s = ((key % 86400) + 86400) % 86400; const int h = (int)(s / 3600), m = (int)(s % 3600 / 60); char b[16]; std::snprintf(b, sizeof b, "%d:%02d", (h + 11) % 12 + 1, m); return b; }

// the read: 3 lines, each with a colour (0 white, 1 red, 2 green); dot = the separator ("\xB7" in the plugin)
struct Line { std::string text; int col = 0; };
inline std::vector<Line> read(const Out& o, double px, double off, int dec, const char* dot)
{
    std::vector<Line> L; if (!o.ok) { Line a; a.text = "OPTIONS READ - " + o.why; L.push_back(a); return L; }
    const std::string D = std::string(" ") + dot + " ";
    Line l1; l1.text = "OPTIONS READ - " + fmtPx(px, dec);
    const double tot = o.below + o.above;
    if (o.hasAdd && tot > 0) { const bool dn = o.below >= o.above; char b[48]; std::snprintf(b, sizeof b, "New $ %s %.0f%%", dn ? "down" : "up", 100.0 * (dn ? o.below : o.above) / tot); l1.text += D + b; }
    if (o.poc >= 0) l1.text += D + "OPoc " + fmtPx(o.rows[(size_t)o.poc].px, dec) + " " + stateText(stateOf(o, o.poc));
    L.push_back(l1);
    if (o.up >= 0) { const Row& r = o.rows[(size_t)o.up]; Line l; l.text = levelName("OpRes", r, off, dec) + " +" + fmtPx(r.px - px, dec) + " (" + stateText(stateOf(o, o.up));
        const std::string cp = cpText(r);
        if (!cp.empty()) { l.text += ", " + cp; }
        l.text += ")"; l.col = goodRes(o) ? 1 : 0; L.push_back(l); }
    if (o.dn >= 0) { const Row& r = o.rows[(size_t)o.dn]; Line l; l.text = levelName("OpSup", r, off, dec) + " -" + fmtPx(px - r.px, dec) + " (" + stateText(stateOf(o, o.dn));
        if (o.hasAdd) { l.text += " +" + ovl::intText(r.add); }
        const std::string cp = cpText(r);
        if (!cp.empty()) { l.text += ", " + cp; }
        l.text += ")"; l.col = goodSup(o) ? 2 : 0; L.push_back(l); }
    return L;
}

}  // namespace opf
