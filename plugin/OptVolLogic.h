// OptVolLogic.h 1.1.0 (2026-12-04 21:02 CT, Limit Profile 2.86.0) - + the PUTS part of each grid (OVP rows), the call resistance / put support strikes
// (PS / CR) and their side read for the Options box: calls (CR) or puts (PS) added since the Rly / Cob extreme, their share of the strike's new volume,
// the pace (per minute over the last 5+ min of grids vs the 5+ min before) and Building (pace 1.2x+ and 60%+ on that side) / Steady / Fading (under 0.8x).
// Rassul 2026-12-04 20:35 CT "lets go with 1 and 2 to help identify if it is put support and traders defending by measuring the building of putsupport
// as price comes to it", 21:00 "add PS and CR to the opt vol and opt since cob columns", 21:01 "put it in green and red", 21:02 "build all".
// was: OptVolLogic.h 1.0.0 (2026-12-04) - the Limit Profile's two OPTIONS VOLUME columns (Limit Profile 2.84.0)
// Rassul 2026-12-04 14:01-14:25 CT: "show the change ... since the rally high ... to see which new level is building up",
// "can you show the profile and change profile for volume", "put the amount in the bars", "justify right",
// "we might as well just show volume", "i also think we can remove the gex column", "lets go with 90px. build"
// (mockup claude.ai/artifact/GZ9GMjnREj7u7Fn5gCeyRc).
//   TODAY  options traded today per strike (calls + puts, MenthorQ) = the newest OVH row
//   ADDED  contracts traded since the Rly high = the newest row minus the row at / before the Rly's extreme candle
//   ratio  each value / the median of the strikes with volume; the biggest of each column is outlined; the biggest ADDED
//          strike carries "?" until the nightly scoring proves it (ovol_score)
// File rows (LRA-Dealer-<MKT>.csv, dealer_irt.py file 2.5):
//   OVK|<strike>,<strike>,...                    OVH|<CT sec-of-day>|<yyyy-mm-dd>|<vol>,<vol>,...   (oldest first)
// SDK-free; tests_lqz/t_ovl.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ovl {

static const char* const VERSION = "1.1.1";   // (1.1.1, 2026-12-23 review) closedGrid: the last session's closing grid, with the holidays and the noon closes
static const size_t MAX_K = 200, MAX_ROWS = 400;

inline long long daysFromCivil(int y, int m, int d)   // days since 1970-01-01 (Howard Hinnant's algorithm)
{
    y -= m <= 2 ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}
inline long long ctKey(int y, int mo, int d, long long sod) { return daysFromCivil(y, mo, d) * 86400LL + sod; }

// (1.1.1, 2026-12-23 review; 12-24 closes at noon, 12-25 is closed: the columns would have been empty until Monday's first grid) the option market's days, 2026 - 2028 (= EventCalLogic's lists)
inline bool holiday(long long day)
{
    static const int H[][3] = { {2026,1,1},{2026,1,19},{2026,2,16},{2026,4,3},{2026,5,25},{2026,6,19},{2026,7,3},{2026,9,7},{2026,11,26},{2026,12,25},
        {2027,1,1},{2027,1,18},{2027,2,15},{2027,3,26},{2027,5,31},{2027,6,18},{2027,7,5},{2027,9,6},{2027,11,25},{2027,12,24},
        {2028,1,17},{2028,2,21},{2028,4,14},{2028,5,29},{2028,6,19},{2028,7,4},{2028,9,4},{2028,11,23},{2028,12,25} };
    for (const auto& h : H) if (daysFromCivil(h[0], h[1], h[2]) == day) return true;
    return false;
}
inline bool earlyClose(long long day) { static const int H[][3] = { {2026,11,27},{2026,12,24},{2027,11,26},{2028,11,24} }; for (const auto& h : H) if (daysFromCivil(h[0], h[1], h[2]) == day) return true; return false; }
inline bool tradeDay(long long day) { const int w = (int)(((day % 7) + 11) % 7); return w >= 1 && w <= 5 && !holiday(day); }   // 0 = Sunday (day 0 = 1970-01-01, a Thursday)
inline long long closeSec(long long day) { return earlyClose(day) ? 43200 : 54000; }                                            // noon / 3:00 PM Central
// the market is closed now and the grid is its last session's close (from two hours before that close on). Keys = ctKey
inline bool closedGrid(long long gridKey, long long nowKey)
{
    if (gridKey <= 0 || nowKey <= 0) return false;
    const long long dN = nowKey / 86400, sN = nowKey % 86400, dG = gridKey / 86400, sG = gridKey % 86400; const bool td = tradeDay(dN);
    if (td && sN >= 30600 && sN < closeSec(dN) + 900) return false;                                                               // open: the 30-minute rule alone
    long long last = dN; if (!(td && sN >= closeSec(dN))) { do --last; while (!tradeDay(last)); }
    return dG == last && sG >= closeSec(last) - 7200;
}

struct Hist {
    std::vector<double> k;                 // strikes (MenthorQ's, before the contract offset)
    std::vector<long long> t;              // CT time key of each row (ctKey)
    std::vector<std::vector<double> > v;   // cumulative volume per strike, one row per grid
    std::vector<std::vector<double> > p;   // (1.1.0) the puts part of each row (empty = no OVP row for it)
    bool ok() const { return !k.empty() && !v.empty(); }
    void clear() { k.clear(); t.clear(); v.clear(); p.clear(); }
};

inline bool splitNums(const std::string& s, std::vector<double>& out, size_t cap)
{
    out.clear(); size_t i = 0;
    while (i <= s.size()) {
        const size_t j = std::min(s.find(',', i), s.size());
        const std::string tok = s.substr(i, j - i); if (tok.empty()) return false;
        char* e = nullptr; const double x = std::strtod(tok.c_str(), &e);
        if (!e || *e != 0 || !std::isfinite(x)) return false;
        out.push_back(x); if (out.size() > cap) return false;
        i = j + 1; if (j == s.size()) break;
    }
    return !out.empty();
}

// one file line into H; returns false for a malformed OVK / OVH row (the caller drops the volume columns), true otherwise
inline bool parseLine(Hist& H, const std::string& ln)
{
    if (ln.compare(0, 4, "OVK|") == 0) { std::vector<double> k; if (!splitNums(ln.substr(4), k, MAX_K)) return false;
        for (size_t i = 1; i < k.size(); ++i) if (!(k[i] > k[i - 1])) return false;
        H.k.swap(k); H.t.clear(); H.v.clear(); H.p.clear(); return true; }
    const bool put = ln.compare(0, 4, "OVP|") == 0;   // (1.1.0) the puts part of the OVH row just before it; a bad OVP row is ignored (never drops the columns)
    if (ln.compare(0, 4, "OVH|") != 0 && !put) return true;
    const size_t a = ln.find('|', 4); if (a == std::string::npos) return put;
    const size_t b = ln.find('|', a + 1); if (b == std::string::npos) return put;
    const std::string sodS = ln.substr(4, a - 4), dateS = ln.substr(a + 1, b - a - 1);
    char* e = nullptr; const long long sod = std::strtoll(sodS.c_str(), &e, 10);
    if (!e || *e != 0 || a == 4 || sod < 0 || sod >= 86400) return put;
    int y = 0, mo = 0, d = 0; if (std::sscanf(dateS.c_str(), "%d-%d-%d", &y, &mo, &d) != 3 || y < 2000 || mo < 1 || mo > 12 || d < 1 || d > 31) return put;
    std::vector<double> v;
    if (!splitNums(ln.substr(b + 1), v, MAX_K)) return put;
    if (H.k.empty() || v.size() != H.k.size()) return put;
    for (double x : v) if (x < 0) return put;
    const long long key = ctKey(y, mo, d, sod);
    if (put) { if (H.t.empty() || key != H.t.back() || !H.p.back().empty()) return true;
        for (size_t i = 0; i < v.size(); ++i) if (v[i] > H.v.back()[i] + 1e-9) return true;   // puts can never exceed calls + puts
        H.p.back().swap(v); return true; }
    if (!H.t.empty() && key <= H.t.back()) return false;
    if (H.v.size() >= MAX_ROWS) { H.v.erase(H.v.begin()); H.t.erase(H.t.begin()); H.p.erase(H.p.begin()); }
    H.t.push_back(key); H.v.push_back(std::move(v)); H.p.push_back(std::vector<double>()); return true;
}

struct Bar { double px = 0, val = 0, ratio = 0; bool top = false; };
struct Col { std::vector<Bar> bars; bool ok = false; std::string why; };

inline double medianPos(std::vector<double> x)
{
    x.erase(std::remove_if(x.begin(), x.end(), [](double q) { return !(q > 0); }), x.end());
    if (x.empty()) return 0;
    std::sort(x.begin(), x.end()); const size_t n = x.size();
    return n % 2 ? x[n / 2] : 0.5 * (x[n / 2 - 1] + x[n / 2]);
}
inline Col make(const std::vector<double>& k, const std::vector<double>& val, double off)
{
    Col c; c.ok = true; const double med = medianPos(val); size_t top = val.size(); double best = 0;
    for (size_t i = 0; i < val.size(); ++i) { Bar b; b.px = k[i] + off; b.val = val[i]; b.ratio = med > 0 ? val[i] / med : 0; c.bars.push_back(b);
        if (val[i] > best) { best = val[i]; top = i; } }
    if (top < c.bars.size()) c.bars[top].top = true;
    return c;
}
// the TODAY column: the newest row
inline Col today(const Hist& H, double off)
{
    if (!H.ok()) { Col c; c.why = "no options volume in the dealer file"; return c; }
    return make(H.k, H.v.back(), off);
}
// the ADDED column: newest minus the last row at / before tExt (the Rly's extreme candle, CT key); no row that old = not shown
inline Col added(const Hist& H, long long tExt, double off)
{
    Col c; if (!H.ok()) { c.why = "no options volume in the dealer file"; return c; }
    if (tExt <= 0) { c.why = "no Rly"; return c; }
    int r = -1; for (int i = (int)H.t.size() - 1; i >= 0; --i) if (H.t[(size_t)i] <= tExt) { r = i; break; }
    if (r < 0) { c.why = "the Rly high is older than the volume history"; return c; }
    const std::vector<double>& a = H.v[(size_t)r]; const std::vector<double>& z = H.v.back(); std::vector<double> d(z.size(), 0.0);
    for (size_t i = 0; i < z.size(); ++i) d[i] = std::max(0.0, z[i] - a[i]);   // a reset (new session) never shows a negative bar
    c = make(H.k, d, off); bool any = false; for (double x : d) if (x > 0) any = true;
    if (!any) { for (Bar& b : c.bars) b.top = false; c.why = "no grid since the Rly high yet"; }
    return c;
}

inline std::string amountText(double v)   // "153k" from 100,000 up (2026-12-22: SPX's "153.3k" ran into the tags), "17.8k" from 10,000, "4,486" below
{
    char b[32]; const long long n = (long long)std::llround(v);
    if (n >= 999500) { std::snprintf(b, sizeof b, "%.1fM", (double)n / 1000000.0); return b; }
    if (n >= 99950) { std::snprintf(b, sizeof b, "%.0fk", (double)n / 1000.0); return b; }
    if (n >= 10000) { std::snprintf(b, sizeof b, "%.1fk", (double)n / 1000.0); return b; }
    if (n >= 1000) { std::snprintf(b, sizeof b, "%lld,%03lld", n / 1000, n % 1000); return b; }
    std::snprintf(b, sizeof b, "%lld", n < 0 ? 0 : n); return b;
}
inline std::string ratioText(double r, bool q) { char b[24]; std::snprintf(b, sizeof b, "%.1fx%s", r, q ? "?" : ""); return b; }

// ---- (1.1.0) PS / CR and the Options box ----
// the biggest ADDED strike between lo and hi (prices with the contract offset): support = at or below price, resistance = above it; -1 = none
inline int pickStrike(const Col& A, double price, double lo, double hi, bool support)
{
    if (!A.ok) return -1;
    int best = -1; double bv = 0; const double a = std::min(lo, hi) - 1e-9, b = std::max(lo, hi) + 1e-9;
    for (size_t i = 0; i < A.bars.size(); ++i) { const Bar& x = A.bars[i]; if (!(x.val > 0) || x.px < a || x.px > b) continue;
        if (support ? x.px > price + 1e-9 : x.px <= price + 1e-9) continue;
        if (x.val > bv) { bv = x.val; best = (int)i; } }
    return best;
}
static const double PACE_MAX_S = 1800;   // (2026-12-22, review) grids further apart than 30 min give no pace: the zero row at the session's start read "28.9x Building" at 8:36
static const double PACE_GAP_S = 290, BUILD_PACE = 1.2, BUILD_SHARE = 0.6, FADE_PACE = 0.8;
struct SideRead { bool ok = false, split = false; double px = 0, side = 0, total = 0, share = 0, pace = 0; int word = 0; std::string why; };   // word 1 Building, 0 Steady, -1 Fading
// strike index i of H.k; puts = the PS side (else calls = the CR side); tExt = the Rly / Cob extreme (CT key); pace from the newest row back
inline SideRead sideRead(const Hist& H, size_t i, long long tExt, bool puts)
{
    SideRead r;
    if (!H.ok() || i >= H.k.size()) { r.why = "no options volume"; return r; }
    int a = -1; for (int j = (int)H.t.size() - 1; j >= 0; --j) if (H.t[(size_t)j] <= tExt) { a = j; break; }
    if (tExt <= 0 || a < 0) { r.why = "the high is older than the volume history"; return r; }
    const int g = (int)H.t.size() - 1; r.ok = true; r.total = std::max(0.0, H.v[(size_t)g][i] - H.v[(size_t)a][i]);
    auto has = [&](int j) { return j >= 0 && j < (int)H.p.size() && H.p[(size_t)j].size() == H.k.size(); };
    auto sideAt = [&](int j) { const double pv = H.p[(size_t)j][i]; return puts ? pv : std::max(0.0, H.v[(size_t)j][i] - pv); };
    if (!has(g) || !has(a)) { r.why = "no calls / puts split"; return r; }
    r.split = true; r.side = std::max(0.0, sideAt(g) - sideAt(a)); r.share = r.total > 0 ? std::min(1.0, r.side / r.total) : 0;
    auto back = [&](int j) { for (int q = j - 1; q >= 0; --q) if (has(q) && (double)(H.t[(size_t)j] - H.t[(size_t)q]) >= PACE_GAP_S) return (double)(H.t[(size_t)j] - H.t[(size_t)q]) <= PACE_MAX_S ? q : -1; return -1; };
    const int p1 = back(g), p0 = p1 >= 0 ? back(p1) : -1;
    if (p0 < 0) { r.word = 0; r.why = "pace needs 10+ min of grids"; return r; }
    const double r1 = std::max(0.0, sideAt(g) - sideAt(p1)) / ((double)(H.t[(size_t)g] - H.t[(size_t)p1]) / 60.0),
                 r0 = std::max(0.0, sideAt(p1) - sideAt(p0)) / ((double)(H.t[(size_t)p1] - H.t[(size_t)p0]) / 60.0);
    r.pace = r0 > 0 ? std::round(r1 / r0 * 10.0) / 10.0 : (r1 > 0 ? 9.9 : 0.0);
    r.word = (r.pace >= BUILD_PACE && r.share >= BUILD_SHARE) ? 1 : r.pace < FADE_PACE ? -1 : 0;
    return r;
}
inline const char* wordText(int w) { return w > 0 ? "Building" : w < 0 ? "Fading" : "Steady"; }
inline std::string intText(double v)   // "1,451"
{
    char b[32]; const long long n = std::max(0LL, (long long)std::llround(v));
    if (n >= 1000000) std::snprintf(b, sizeof b, "%lld,%03lld,%03lld", n / 1000000, n / 1000 % 1000, n % 1000);
    else if (n >= 1000) std::snprintf(b, sizeof b, "%lld,%03lld", n / 1000, n % 1000); else std::snprintf(b, sizeof b, "%lld", n);
    return b;
}
// "Call resistance 7425: +1,451 calls since the high (90%) · 5.7x pace · Building" (pxText = the strike as the chart prints it; dot = the separator)
inline std::string sideLine(bool puts, const std::string& pxText, const SideRead& r, bool bull, const char* dot)
{
    std::string s = std::string(puts ? "Put support " : "Call resistance ") + pxText + ": ";
    const std::string since = bull ? " since the high" : " since the low";
    if (!r.ok) return s + r.why;
    if (!r.split) return s + "+" + intText(r.total) + since + " (no calls / puts split yet)";
    char sh[16]; std::snprintf(sh, sizeof sh, "%.0f%%", r.share * 100.0);
    s += "+" + intText(r.side) + (puts ? " puts" : " calls") + since + " (" + sh + ")";
    if (r.why.empty()) { char pc[24]; std::snprintf(pc, sizeof pc, "%.1fx pace", r.pace); s += std::string(" ") + dot + " " + pc + " " + dot + " " + wordText(r.word); }
    else s += std::string(" ") + dot + " " + r.why;
    return s;
}

}  // namespace ovl
