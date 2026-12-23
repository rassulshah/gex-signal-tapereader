// OptLiveLogic.h 2.1.1 (2026-12-22, Options Profile 2.8.1; review: nothing about the day's options after they expired at 3:00 PM)
// 2.1.0 (2026-12-22, Options Profile 2.8.0) - the lines under "Options" from MenthorQ alone: are the puts at the pullback's put support
// SOLD, and what do the calls above price do. SPX for the ES charts, NDX for the NQ charts.
// Rassul 2026-12-22: 21:06 CT "i think we need to come to a solution that only uses menthorQ", 21:14 "yes"; before that 18:20 "i want to identify put writing
// and then classify its magnitude and have somehting to compare with", 18:55 "so should i just stick with two lines , 1 for put writing and 1 for pro customer
// call buying ?". (1.0.0, the evening's first version, read his Databento plan: the futures' own options.)
//
// THE RULE (up wave = buying the pullback; a down wave is the mirror: calls at the top, puts below)
//   strike   the PS badge's own strike (OptLeftLogic: the most put interest in the pullback), so the line needs no number
//   new      the puts there grew 2%+ since the high AND today's volume is over the open interest (measured, ES + NQ, 54 days: held 116 of 197 = 59%, 48% normal)
//   writing  new, and since the high the same-day puts there were sold 1.2x+ as many as bought (1.1x keeps the line), from Prism's market makers; 1,000+ traded
//            (NDX 50+) and a change bigger than the 4% a reading of their whole position can be off
//   calls    the same-day calls from price up to half a normal day's range: bought v sold. Context, not a signal
//   size     Light under 1.5x, Moderate 1.5-3x, Heavy 3-4x, Very Heavy 4x+
//   no Prism (old, missing, started after the high, after the 3:00 PM expiry): "Puts building ?" / "No new puts" only
//   dealers  (2.1.0, Rassul 22:28 "how can i use this ?  how can it be indicated?", 22:32 "yes") a down wave only, 8:30 AM - 3:00 PM: the ES / NQ options' own net
//            GEX is -20% or lower of all their GEX = "Dealers sell drops ?" red (they sell as price falls: the bounce held 71 of 92, 77%, 59% normal), else
//            "Dealers: no help" white (45 of 89, 51%, 58% normal); ES and NQ, 49 days, both halves. Up waves: not proven, no line. The row PZG|<sec>|<date>|<-0.50>
// "?" stays: SPX / NDX selling has no history to measure (Prism keeps none), it is scored from 2026-12-23 on (LRA-OptRead files, data/menthorq/prism).
//
// SOLD v BOUGHT: V = contracts traded there since the high, N = change of the market makers' net puts. A market maker who takes a put from a seller is one put
// longer: sold = (V + N) / 2, bought = (V - N) / 2. Trades without a market maker only pull the ratio toward 1. The rows come from lra.mq_prism, in
// LRA-Dealer-<MKT>.csv after the OV rows:  PZSRC|SPX|<ratio>|<sec>|<date>   PZK|<strikes, as OVK>   PZPV / PZPN / PZCV / PZCN|<sec>|<date>|<puts traded /
// net puts / calls traded / net calls, "-" = not known>, one set per Prism grid. SDK-free; tests_optprofile/t_oll.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "OptVolLogic.h"

namespace oll {

static const char* const VERSION = "2.1.1";
static const size_t MAX_K = 200, MAX_G = 200;
static const double NEW_PCT = 2.0, WRITE_X = 1.2, KEEP_X = 1.1, PX_TOL = 0.0002, K_TOL = 1.01, ONE_WAY_MAX = 0.9, COUNT_ERR = 0.04, SHORT_G = -0.20, SHORT_KEEP = -0.17;
static const long long GAMMA_AGE = 30 * 60;

struct Grid { long long t = 0; std::vector<double> pv, pn, cv, cn; bool full() const { return !pv.empty() && !pn.empty() && !cv.empty() && !cn.empty(); } };
struct Feed { std::string src; std::vector<double> k; std::vector<Grid> g; bool bad = false; double gam = std::nan(""); long long gamT = 0;   // gam: the dealer gamma, on its own (a bad row beside it does not matter)
    void clear() { src.clear(); k.clear(); g.clear(); bad = false; gam = std::nan(""); gamT = 0; }
    bool ok() const { return !bad && !k.empty() && !g.empty() && g.back().full(); } };

// "12,-,-40" -> numbers, "-" alone = not known (NaN)
inline bool nums(const std::string& s, std::vector<double>& out)
{
    out.clear(); size_t i = 0;
    while (i <= s.size()) { const size_t j = std::min(s.find(',', i), s.size()); const std::string t = s.substr(i, j - i); double x = std::nan("");
        if (t != "-") { char* e = nullptr; x = std::strtod(t.c_str(), &e); if (t.empty() || !e || *e != 0 || !std::isfinite(x)) return false; }
        out.push_back(x); if (out.size() > MAX_K) return false; if (j == s.size()) break; i = j + 1; }
    return !out.empty();
}
inline bool isRow(const std::string& ln) { return ln.compare(0, 2, "PZ") == 0; }
// one PZ row into the feed; a row that does not fit marks the whole feed bad (it is then not used until the file is written again)
inline void parseLine(Feed& F, const std::string& ln)
{
    if (ln.compare(0, 4, "PZG|") == 0) {
        long long s = -1; int y = 0, m = 0, d = 0, used = 0; double v = 0; F.gam = std::nan(""); F.gamT = 0;
        if (std::sscanf(ln.c_str() + 4, "%lld|%d-%d-%d|%lf%n", &s, &y, &m, &d, &v, &used) == 5 && (size_t)used + 4 == ln.size() && s >= 0 && s < 86400 && y >= 2000 && m >= 1 && m <= 12 && d >= 1 && d <= 31 && std::fabs(v) <= 1.0) {
            F.gam = v; F.gamT = ovl::ctKey(y, m, d, s); }
        return; }
    if (F.bad) return;
    auto bad = [&]() { F.bad = true; };
    if (ln.compare(0, 6, "PZSRC|") == 0) { const size_t e = ln.find('|', 6); F.src = ln.substr(6, e == std::string::npos ? std::string::npos : e - 6); return; }
    if (ln.compare(0, 4, "PZK|") == 0) { std::vector<double> k; if (!F.k.empty() || !ovl::splitNums(ln.substr(4), k, MAX_K)) return bad();
        for (size_t i = 1; i < k.size(); ++i) if (!(k[i] > k[i - 1])) return bad();
        F.k.swap(k); return; }
    const std::string tag = ln.substr(0, 5); const int c = tag == "PZPV|" ? 0 : tag == "PZPN|" ? 1 : tag == "PZCV|" ? 2 : tag == "PZCN|" ? 3 : -1; if (c < 0) return;   // a row of a later version
    const size_t a = ln.find('|', 5), b = a == std::string::npos ? a : ln.find('|', a + 1); if (b == std::string::npos) return bad();
    char* e = nullptr; const std::string so = ln.substr(5, a - 5); const long long s = std::strtoll(so.c_str(), &e, 10); if (so.empty() || !e || *e != 0 || s < 0 || s >= 86400) return bad();
    int y = 0, m = 0, d = 0; if (std::sscanf(ln.substr(a + 1, b - a - 1).c_str(), "%d-%d-%d", &y, &m, &d) != 3 || y < 2000 || m < 1 || m > 12 || d < 1 || d > 31) return bad();
    std::vector<double> v; if (!nums(ln.substr(b + 1), v) || F.k.empty() || v.size() != F.k.size()) return bad();
    const long long t = ovl::ctKey(y, m, d, s);
    if (F.g.empty() || F.g.back().t != t) { if (!F.g.empty() && (t < F.g.back().t || !F.g.back().full())) return bad(); if (F.g.size() >= MAX_G) F.g.erase(F.g.begin()); F.g.push_back(Grid()); F.g.back().t = t; }
    Grid& G = F.g.back(); std::vector<double>& x = c == 0 ? G.pv : c == 1 ? G.pn : c == 2 ? G.cv : G.cn; if (!x.empty()) return bad();
    x.swap(v);
}

// how old its newest grid may be: SPX comes every minute, NDX every 10. (The day's options expire at 3:00 PM: nothing is said about them after that)
inline long long maxAge(const std::string& src) { return src == "NDX" ? 25 * 60 : 12 * 60; }
inline bool fresh(const Feed& F, long long nowKey)
{
    if (!F.ok() || nowKey <= 0 || nowKey % 86400 > 54000) return false;   // (2.1.1, review) the day's options are gone after 3:00 PM: a 2:59 grid says nothing at 3:10
    const long long t = F.g.back().t, age = nowKey - t; if (age < -300 || nowKey / 86400 != t / 86400) return false;
    return age <= maxAge(F.src);
}
// the grid at the extreme: the one nearest to it (never the newest). A high from before the first grid: the first one, when that one came at most 25 min after the high or
// after the 8:30 AM open. -1 = Prism started too late for this pullback
inline int baseAt(const Feed& F, long long tExt)
{
    if (!F.ok() || tExt <= 0) return -1;
    int b = -1; for (size_t i = 0; i < F.g.size() && F.g[i].t <= tExt; ++i) b = (int)i;
    if (b >= 0) { const size_t q = (size_t)b + 1; return q + 1 < F.g.size() && F.g[q].t - tExt < tExt - F.g[(size_t)b].t ? b + 1 : b; }
    const long long t = F.g.front().t, from = std::max(tExt, (t / 86400) * 86400 + 30600); return t - from <= 25 * 60 ? 0 : -1;
}

struct Read {
    bool ok = false; std::string why = "not built";
    int dir = 0; double k = std::nan(""), share = 0, voi = 0, sold = 0, bought = 0, x = 0, n = 0; bool isNew = false, written = false, side = false;   // side: Prism answered for the badge's strike
    double aSold = 0, aBought = 0, ax = 0, an = 0; int aSide = 0;   // the other side's options: aSide +1 bought, -1 sold, 0 even / too few
    std::string l1, l2, l3; int t1 = 0, t2 = 0, t3 = 0;   // the lines and their tone (+1 green, -1 red, 0 white); l3 = the dealers, a down wave only
    std::vector<std::string> l1s, l2s;            // the same line, shorter each time (the host draws the first that fits its column)
};

inline const char* sizeWord(double x) { const double r = std::floor(x * 10 + 0.5) / 10; return r < 1.5 ? "Light" : r < 3 ? "Moderate" : r < 4 ? "Heavy" : "Very Heavy"; }
inline std::string xText(double x) { char b[24]; const double r = std::floor(x * 10 + 0.5) / 10; if (r >= 10) return "10x+"; std::snprintf(b, sizeof b, "%.1fx", r); return b; }
inline std::string kText(double k) { char b[32]; std::snprintf(b, sizeof b, std::fabs(k - std::round(k)) < 1e-6 ? "%.0f" : "%.2f", k); return b; }
inline const char* shortWord(double x) { const double r = std::floor(x * 10 + 0.5) / 10; return r < 1.5 ? "Light" : r < 3 ? "Mod" : r < 4 ? "Heavy" : "V Heavy"; }
inline std::vector<std::string> forms(const std::string& head, double x)
{
    const std::string t = " " + xText(x) + " ?"; return std::vector<std::string>{ head + ": " + sizeWord(x) + t, head + ": " + shortWord(x) + t, head + ":" + t };
}
struct Limits { double nKey = 1000, nAway = 2000; };
inline Limits limitsOf(const std::string& src) { Limits L; if (src == "NDX") { L.nKey = 50; L.nAway = 100; } return L; }
// V traded and N of them net to the market makers -> sold / bought. false = it cannot be (nearly every trade the same way: the two grids do not belong together)
inline bool split(double V, double N, double& sold, double& bought)
{
    if (!(V > 0) || std::fabs(N) > ONE_WAY_MAX * V) return false;
    sold = (V + N) / 2; bought = (V - N) / 2; return true;
}
// one strike between two grids: traded V, the market makers' change N, m = the bigger of their two positions (what a reading's error grows with). puts or calls
inline bool step(const Feed& F, size_t a, size_t z, size_t i, bool puts, double& V, double& N, double& m)
{
    const Grid &A = F.g[a], &Z = F.g[z]; const double n0 = puts ? A.pn[i] : A.cn[i], n1 = puts ? Z.pn[i] : Z.cn[i], v0 = puts ? A.pv[i] : A.cv[i], v1 = puts ? Z.pv[i] : Z.cv[i];
    if (!std::isfinite(n0) || !std::isfinite(n1) || !std::isfinite(v0) || !std::isfinite(v1)) return false;
    V = std::max(0.0, v1 - v0); N = n1 - n0; m = std::max(std::fabs(n0), std::fabs(n1)); return true;
}
// line 1's strike from grid a on. A strike far from price cannot be read: then from its first readable grid to its last one that is still fresh, when that
// covers at least half of what traded there since the high
inline bool window(const Feed& F, size_t a, size_t i, bool puts, long long nowKey, double& V, double& N, double& m)
{
    size_t s = a, z = F.g.size() - 1; double q = 0, w = 0, u = 0; auto known = [&](size_t j) { return step(F, j, j, i, puts, q, w, u); };
    while (s < z && !known(s)) ++s;
    while (z > s && !known(z)) --z;
    if (s >= z || nowKey - F.g[z].t > maxAge(F.src) || !step(F, s, z, i, puts, V, N, m)) return false;
    const double all = puts ? F.g.back().pv[i] - F.g[a].pv[i] : F.g.back().cv[i] - F.g[a].cv[i]; return !(all > 0) || V >= 0.5 * all;
}

// What the badge's strike says (OptLeftLogic's topRead) comes in: kBadge = its strike (NaN: none), known = its growth can be told, grew in %, voi = today's
// volume / open interest. off = the contract offset (chart price = strike + off). adr = a normal day's range. was / wasSide = the strike whose writing line
// was on and the calls' side, the last time for this same pullback (both stay down to 1.1x); wasShort: the dealers line was red (it stays to -17%)
inline Read build(const Feed& F, int dir, double kBadge, bool known, double grew, double voi, long long tExt, double price, double adr, double off, long long nowKey, double was = std::nan(""), int wasSide = 0, bool wasShort = false)
{
    Read R; R.dir = dir; if (dir == 0 || tExt <= 0 || !(price > 0)) { R.why = "no wave"; return R; }
    const std::string side = dir > 0 ? "Put" : "Call", Sides = dir > 0 ? "Puts" : "Calls", sides = dir > 0 ? "puts" : "calls", o = dir > 0 ? "Call" : "Put"; const Limits L = limitsOf(F.src);
    const bool fr = fresh(F, nowKey); const int b = fr ? baseAt(F, tExt) : -1; const bool use = b >= 0 && b + 1 < (int)F.g.size();
    R.why = !F.ok() ? (F.bad ? "bad Prism rows" : "no Prism rows") : !fr ? "Prism is old (" + std::to_string((nowKey - F.g.back().t) / 60) + " min)" : b < 0 ? "Prism started after the extreme" : !use ? "no Prism grid since the extreme" : "ok";
    R.k = kBadge; R.share = grew / 100; R.voi = voi;
    if (dir < 0 && std::isfinite(F.gam) && nowKey - F.gamT >= -300 && nowKey - F.gamT <= GAMMA_AGE && nowKey % 86400 >= 30600 && nowKey % 86400 <= 54000) {
        if (F.gam <= (wasShort ? SHORT_KEEP : SHORT_G) + 1e-9) { R.l3 = "Dealers sell drops ?"; R.t3 = -1; } else R.l3 = "Dealers: no help"; }
    if (known && std::isfinite(kBadge)) {
        R.isNew = grew >= NEW_PCT && voi > 1; int p = -1;
        if (use) for (size_t i = 0; i < F.k.size(); ++i) if (std::fabs(F.k[i] - kBadge) <= K_TOL && (p < 0 || std::fabs(F.k[i] - kBadge) < std::fabs(F.k[(size_t)p] - kBadge))) p = (int)i;
        double N = 0, m = 0; if (p >= 0 && window(F, (size_t)b, (size_t)p, dir > 0, nowKey, R.n, N, m)) { R.side = split(R.n, N, R.sold, R.bought); if (R.side) R.x = (R.sold + 1) / (R.bought + 1); }
        const bool keep = std::isfinite(was) && std::fabs(was - kBadge) <= K_TOL;
        R.written = R.isNew && R.side && R.n >= L.nKey && N > COUNT_ERR * m && R.x >= (keep ? KEEP_X : WRITE_X) - 1e-9;
        if (R.written) { R.l1s = forms(side + " writing", R.x); R.l1 = R.l1s[0]; R.t1 = dir; }
        else R.l1 = R.isNew ? Sides + (R.side ? " building" : " building ?") : "No new " + sides; }
    if (use) {   // the other side: calls above price (up wave) / puts below it (down wave)
        const double tol = PX_TOL * price, far_ = 0.5 * (adr > 0 ? adr : 0.009 * price); double V = 0, N = 0, m2 = 0, all = 0; int seen = 0;
        for (size_t i = 0; i < F.k.size(); ++i) { const double g = dir * (F.k[i] + off - price); if (g < -tol || g > far_) continue;
            all += std::max(0.0, dir > 0 ? F.g.back().cv[i] - F.g[(size_t)b].cv[i] : F.g.back().pv[i] - F.g[(size_t)b].pv[i]);
            double v = 0, c = 0, m = 0; if (!step(F, (size_t)b, F.g.size() - 1, i, dir < 0, v, c, m)) continue; ++seen; V += v; N += c; m2 += m * m; }   // a strike that cannot be read is left out, trades and all
        if (V < 0.7 * all) seen = 0;   // too much of it traded at strikes that cannot be read: say nothing
        const bool sure = std::fabs(N) > COUNT_ERR * std::sqrt(m2); R.an = V;
        if (seen > 0 && V < L.nAway) R.l2 = "Few " + std::string(dir > 0 ? "calls" : "puts");
        else if (seen > 0 && split(V, N, R.aSold, R.aBought)) { R.ax = (R.aBought + 1) / (R.aSold + 1);
            if (sure && R.ax >= (wasSide > 0 ? KEEP_X : WRITE_X) - 1e-9) { R.aSide = 1; R.l2s = forms(o + " buying", R.ax); R.l2 = R.l2s[0]; R.t2 = dir; }
            else if (sure && R.ax <= 1 / (wasSide < 0 ? KEEP_X : WRITE_X) + 1e-9) { R.aSide = -1; R.l2s = forms(o + " writing", 1 / R.ax); R.l2 = R.l2s[0]; R.t2 = -dir; }
            else { const double e = std::floor((R.ax >= 1 ? R.ax : 1 / R.ax) * 10 + 1e-9) / 10; R.l2 = o + "s even" + (e <= WRITE_X ? " " + xText(e) : std::string()); } } }   // rounded down: "even 1.2x" next to "buying 1.2x" made no sense
    if (R.l1s.empty() && !R.l1.empty()) R.l1s.push_back(R.l1);
    if (R.l2s.empty() && !R.l2.empty()) R.l2s.push_back(R.l2);
    R.ok = !R.l1.empty() || !R.l2.empty() || !R.l3.empty(); return R;
}

// a normal day's range: the middle of the last 10 finished 8:30 AM - 3:00 PM ranges; rows newest first or last, any order inside a day. 0 = under 4 days
struct DayRange { long long day = 0; double hi = 0, lo = 0; int n = 0; };
inline void addBar(std::vector<DayRange>& D, long long key, double hi, double lo)   // key = the candle's END
{
    const long long s = key % 86400, d = key / 86400; if (s <= 30600 || s > 54000 || !(hi >= lo) || !(lo > 0)) return;
    if (D.empty() || D.back().day != d) { DayRange r; r.day = d; r.hi = hi; r.lo = lo; r.n = 1; D.push_back(r); return; }
    DayRange& r = D.back(); r.hi = std::max(r.hi, hi); r.lo = std::min(r.lo, lo); ++r.n;
}
inline double normalRange(const std::vector<DayRange>& D, long long today, long long barS)
{
    std::vector<double> v; const double need = 0.6 * 23400.0 / (double)std::max(1LL, barS); std::vector<DayRange> q = D;
    std::sort(q.begin(), q.end(), [](const DayRange& a, const DayRange& b) { return a.day > b.day; });
    for (const DayRange& r : q) { if (r.day >= today || r.n < need) continue; v.push_back(r.hi - r.lo); if (v.size() == 10) break; }
    if (v.size() < 4) return 0;
    std::sort(v.begin(), v.end()); const size_t n = v.size(); return n % 2 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

} // namespace oll
