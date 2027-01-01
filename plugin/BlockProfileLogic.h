// BlockProfileLogic.h 1.0.0 (2026-12-08 05:40-05:46 CT) -- lsBlockProfile, the Block Profile DRAWING TOOL. Everything except the SDK calls.
// Rassul 05:40 CT "i want to create a box profile tool which allows me to select two points and profile them and also have the poc with the
// rules now that it follows"; 05:42 "i think the drawing tool is the best idea. i should also be allowed to adjust either point moving it left
// or right, up or down, modifying it as it want"; 05:46 "build, will i be able to create a button for the drawing tool and then slect the two
// points ?". Mockup: block-profile-tool.html (GC 2026-12-08, the 4:48 -> 5:15 AM wave).
//
// A TOOL = two points (candle END time, price). Point 1 = the start: the column sits on its candle; point 2 = the end. Between the two PRICES:
// 12 boxes of the volume traded by the candles from point 1's to point 2's (IRT volume at price) - the Price Wave block-profile rules
// (swc::waveBoxes: green / red at 1.5x+ the average box, cyan at a 1.9x+ jump from the box on the start side), bullish when point 2 is above
// point 1; P = the biggest row between point 1's price and the 50% retracement (swc::wavePocPick), its line to the right until a later candle
// touches it +- 0.2 ATR, closes through it, or 1 hour (swc::wavePocEnd). Saved per chart (market + bar size) in
// lsFlexLevels\BlockProfile\<MKT>-<spb>.txt, one tool per line "t1 p1 t2 p2". Tests: tests_blockprofile/t_bpt.cpp.
#pragma once
#include "SweepCobLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace bpt {

static const char* const VERSION = "1.6.3";   // 1.6.3: host only (SWC_WB_DRAW: the drawn tool keeps its boxes)   // was "1.6.2": 1.6.2: host only (the LPoc live). 1.6.0 (Rassul 2026-12-28 18:01 CT): host only - the point under the mouse is held by the tool's own window
// was VERSION = "1.5.0";   // 1.5.0 (Rassul 2026-12-28 16:46 CT): host only - the profile is rebuilt while a point is moved
// was VERSION = "1.4.2";   // 1.2.3 (2026-12-09 10:12 CT): host only - a dragged handle takes the candle under the mouse x
// was VERSION = "1.2.2";   // 1.2.2 (19:16 CT): host only - handles grabbed on the press, moved with the mouse, dropped on the release.
// was VERSION = "1.2.1";   // 1.2.1 (2026-12-08 19:05 CT, Rassul "it drew multiple", 3-hour ES screenshot: the profiles of 12-04 and earlier and their P lines 7409 / 7330 / 6942.25 still on the chart): on a 3-hour+ chart only the LATEST drawing is kept (oneOnly); the 3-minute chart unchanged.
// was VERSION = "1.2.0";   // 1.2.0 (2026-12-08 17:08 CT, Rassul "fix the seperate tool because it currently draws mutliple times especially on htf and i only wnat the ratio on htf"): a new drawing REPLACES every tool on the same move (overlaps: 2+ shared candles, or 1 shared candle the same way; a Rly and its pullback sharing only the turn candle both stay); saved overlapping repeats merged on load (the latest kept). 1.1.4 (12:45 CT): P from the first highlighted box from the origin (swc::wavePocPick 1.71.0).  1.1.3 (11:19 CT): cyan = a jump strictly above 1.75x; 1.1.2: the cyan jump box at 1.75x (SweepCobLogic WB_JUMP). 1.1.0: 1.1.0 (11:05 CT, Rassul "do 1-3"): (1) the contract roll - each tool keeps its contract and the closes of its two candles; on another contract it moves by the difference of those candles' closes (rollTo), hidden when the candles are not in the new history; (2) a candle that traded but has no volume at price yet = not loaded (no boxes, a grey "no VAP" tag, retried every 2 s); (3) handles move by IRT's drag event (E_DRAG_DROP: press on a handle, release where it goes) and Shift+click deletes by the click's own candle / price. 1.0.3: 1.0.3 (10:52 CT, Rassul on his 3-hour ES chart "it breaks by drawing multiple block profiles instead of the high and low i had it on"): a new drawing on the same two candles REPLACES the old one (addTool); duplicates already saved are merged on load (the latest kept); 1.0.2 (06:36 CT): host accepts IRT's drawn line (type 0); 1.0.1 (06:10 CT review): host only - volume-at-price cache, empty candles, retry throttle, clipping, only LINE events
static const int MAX_TOOLS = 20;        // per chart
static const int HIT_PX = 9;            // a click this close to a handle grabs it
static const int MID_PX = 9;            // ... to the middle handle (moves both points)

struct Tool { long long t1 = 0, t2 = 0; double p1 = 0, p2 = 0; double c1 = 0, c2 = 0; std::string sym; };   // (1.1.0) c1 / c2 = the closes of the two candles on contract sym (the roll anchor)
inline bool sameTool(const Tool& a, const Tool& b) { return a.t1 == b.t1 && a.t2 == b.t2 && a.p1 == b.p1 && a.p2 == b.p2; }

// ---- the file ------------------------------------------------------------------------------------------------------------------
inline std::string fmt(const std::vector<Tool>& T) {
    std::string s = std::string("BlockProfile ") + VERSION + "\n"; char b[128];
    for (const Tool& t : T) { std::snprintf(b, sizeof b, "%lld %.10g %lld %.10g %.10g %.10g ", t.t1, t.p1, t.t2, t.p2, t.c1, t.c2); s += b;
        std::string sy; for (char ch : t.sym) if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) sy += ch; s += sy.empty() ? "-" : sy; s += "\n"; }   // (1.1.0) + c1 c2 contract
    return s;
}
// strict: a bad line is skipped (the rest kept); at most MAX_TOOLS
inline std::vector<Tool> parse(const std::string& s) {
    std::vector<Tool> out; size_t i = 0;
    while (i < s.size() && (int)out.size() < MAX_TOOLS) {
        size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size();
        std::string l = s.substr(i, e - i); i = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty() || l.compare(0, 12, "BlockProfile") == 0) continue;
        const char* p = l.c_str(); char* q = nullptr; Tool t;
        t.t1 = std::strtoll(p, &q, 10); if (q == p) continue; p = q;
        t.p1 = std::strtod(p, &q); if (q == p) continue; p = q;
        t.t2 = std::strtoll(p, &q, 10); if (q == p) continue; p = q;
        t.p2 = std::strtod(p, &q); if (q == p) continue; p = q;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p) {   // (1.1.0) the roll anchor: c1 c2 contract ("-" = none); a 1.0.x line has none
            t.c1 = std::strtod(p, &q); if (q == p) continue; p = q;
            t.c2 = std::strtod(p, &q); if (q == p) continue; p = q;
            while (*p == ' ' || *p == '\t') ++p; std::string sy; while (*p && *p != ' ' && *p != '\t' && sy.size() < 24) sy += *p++;
            while (*p == ' ' || *p == '\t') ++p; if (*p) continue;
            if (!std::isfinite(t.c1) || !std::isfinite(t.c2) || t.c1 < 0 || t.c2 < 0) continue;
            t.sym = sy == "-" ? std::string() : sy; }
        if (t.t1 <= 0 || t.t2 <= 0 || !std::isfinite(t.p1) || !std::isfinite(t.p2) || !(t.p1 > 0) || !(t.p2 > 0)) continue;
        out.push_back(t);
    }
    return out;
}

// (1.0.3) the same tool: both points on the same candles (within tol seconds = one bar), either way round
inline bool sameSpot(const Tool& a, const Tool& b, long long tol) {
    auto near = [&](long long x, long long y) { return (x > y ? x - y : y - x) <= tol; };
    return (near(a.t1, b.t1) && near(a.t2, b.t2)) || (near(a.t1, b.t2) && near(a.t2, b.t1));
}
// (1.2.0) two tools on the same move: they share 2+ candles (tol = one bar), or they share one candle and go the same way (his ES 3-hour
// 7320 -> 7206 drawn twice, one candle apart). A Rly and its pullback share only the turn candle and go opposite ways: both stay.
inline bool overlaps(const Tool& a, const Tool& b, long long tol) {
    const long long lo = std::max(std::min(a.t1, a.t2), std::min(b.t1, b.t2)), hi = std::min(std::max(a.t1, a.t2), std::max(b.t1, b.t2));
    if (hi < lo) return false;
    if (hi - lo >= (tol > 1 ? tol / 2 : 1)) return true;
    return (a.p2 >= a.p1) == (b.p2 >= b.p1);
}
// a new drawing replaces any tool on the same candles or overlapping it (1.2.0); at most MAX_TOOLS (the oldest goes)
inline void addTool(std::vector<Tool>& T, const Tool& t, long long tol) {
    for (size_t k = T.size(); k-- > 0;) if (sameSpot(T[k], t, tol) || overlaps(T[k], t, tol)) T.erase(T.begin() + (long)k);
    while ((int)T.size() >= MAX_TOOLS) T.erase(T.begin());
    T.push_back(t);
}
// (1.2.1) a 3-hour+ chart keeps only the latest drawing (the file lists them oldest first)
inline void oneOnly(std::vector<Tool>& T) { if (T.size() > 1) T.erase(T.begin(), T.end() - 1); }
// a saved list with repeats: each later one replaces the earlier
inline std::vector<Tool> dedupe(const std::vector<Tool>& in, long long tol) { std::vector<Tool> o; for (const Tool& t : in) addTool(o, t, tol); return o; }

// (1.1.0) the contract roll: a tool drawn on contract t.sym moves to contract sym by the difference of its two candles' closes there (n1 / n2 =
// the new contract's closes of the same candles, <= 0 = not in its history). Returns 1 = moved, 0 = nothing to do, -1 = cannot (keep it hidden).
inline int rollTo(Tool& t, const std::string& sym, double n1, double n2, double tick) {
    if (sym.empty() || t.sym == sym) return 0;
    auto snap = [&](double p) { return tick > 0 ? std::round(p / tick) * tick : p; };
    if (t.sym.empty()) { if (!(n1 > 0) || !(n2 > 0)) return -1; t.sym = sym; t.c1 = n1; t.c2 = n2; return 1; }   // a 1.0.x tool: adopt this contract
    if (!(t.c1 > 0) || !(t.c2 > 0) || !(n1 > 0) || !(n2 > 0)) return -1;
    t.p1 = snap(t.p1 + (n1 - t.c1)); t.p2 = snap(t.p2 + (n2 - t.c2)); t.c1 = n1; t.c2 = n2; t.sym = sym; return 1;
}

// ---- candles by time -----------------------------------------------------------------------------------------------------------
// the candle ending at t, else the last candle ending before it; -1 = before the history
inline int barAtOrBefore(const std::vector<long long>& T, long long t) {
    size_t lo = 0, hi = T.size(); while (lo < hi) { const size_t m = (lo + hi) / 2; if (T[m] <= t) lo = m + 1; else hi = m; }
    return lo == 0 ? -1 : (int)lo - 1;
}

// ---- the profile ---------------------------------------------------------------------------------------------------------------
// D: the candles (closed + forming) as an Engine's B (no waves needed); i1 / i2 = the points' candles in D; rows = (price, volume) of
// candles min(i1,i2)..max(i1,i2). The column sits on i1; P's end is looked for after max(i1,i2).
inline swc::WavePoc build(const swc::Engine& D, const Tool& t, int i1, int i2, const std::vector<std::pair<double, double> >& rows, double tick) {
    swc::WavePoc P; P.why = "no profile";
    if (i1 < 0 || i2 < 0 || i1 == i2 || !(tick > 0) || std::fabs(t.p2 - t.p1) < tick * 1.5) { P.why = "points too close"; return P; }
    P.s = i1; P.e = std::max(i1, i2); P.dir = t.p2 >= t.p1 ? 1 : -1; P.org = t.p1; P.ext = t.p2;
    P.ts = i1 < (int)D.B.size() ? D.B[(size_t)i1].t : 0; P.te = i2 < (int)D.B.size() ? D.B[(size_t)i2].t : 0;
    P.rows = rows;
    if (!swc::wavePocPick(P, tick)) return P;
    P.endBar = swc::wavePocEnd(D, P, &P.endWhy);
    return P;
}

// ---- handles and the mouse ----------------------------------------------------------------------------------------------------
struct Handle { int x = 0, y = 0; };
struct Hand { Handle a, b, m; bool ok = false; };   // point 1, point 2, the middle (moves both)
// which handle of which tool a click at (x, y) grabs: k = tool, w = 1 / 2 / 3 (middle); the nearest wins
struct Grab { int k = -1, w = 0; };
inline Grab hit(const std::vector<Hand>& H, int x, int y) {
    Grab g; long long best = 1LL << 40;
    for (size_t k = 0; k < H.size(); ++k) { if (!H[k].ok) continue;
        const Handle* hs[3] = { &H[k].a, &H[k].b, &H[k].m }; const int lim[3] = { HIT_PX, HIT_PX, MID_PX };
        for (int w = 0; w < 3; ++w) { const long long dx = hs[w]->x - x, dy = hs[w]->y - y, d = dx * dx + dy * dy;
            if (d <= (long long)lim[w] * lim[w] && d < best) { best = d; g.k = (int)k; g.w = w + 1; } } }
    return g;
}
// a drag of handle w from (bar0, px0) to (bar1, px1), bar times by index T; the price snapped to the tick
inline Tool dragged(const Tool& t, int w, const std::vector<long long>& T, int i1, int i2, int bar0, double px0, int bar1, double px1, double tick) {
    Tool o = t; if (T.empty()) return o;
    auto clampI = [&](int i) { return std::max(0, std::min((int)T.size() - 1, i)); };
    auto snap = [&](double p) { return tick > 0 ? std::round(p / tick) * tick : p; };
    if (w == 1) { o.t1 = T[(size_t)clampI(bar1)]; o.p1 = snap(px1); }
    else if (w == 2) { o.t2 = T[(size_t)clampI(bar1)]; o.p2 = snap(px1); }
    else if (w == 3) { int d = bar1 - bar0; const int lo = std::min(i1, i2), hi = std::max(i1, i2);
        if (lo + d < 0) d = -lo; if (hi + d > (int)T.size() - 1) d = (int)T.size() - 1 - hi;
        const double dp = snap(px1 - px0);
        o.t1 = T[(size_t)clampI(i1 + d)]; o.t2 = T[(size_t)clampI(i2 + d)]; o.p1 = snap(t.p1 + dp); o.p2 = snap(t.p2 + dp); }
    return o;
}

}   // namespace bpt
