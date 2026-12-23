// OptLiveLogic.h 1.0.0 (2026-12-22, Options Profile 2.6.0) - the read under "Options": who SELLS the puts at the pullback's put support, and what the
// calls do, from the live option trades (his Databento plan) that lra.options_live 1.0.0 writes to lsFlexLevels\LRA-OptLive-<ES|NQ>.csv.
// Rassul 2026-12-22: 18:20 "i want to identify put writing and then classify its magnitude and have somehting to compare with", 18:55 "so should i just stick
// with two lines , 1 for put writing and 1 for pro customer call buying ?" (all call buying: pro customers have no history), 20:03 "go and then lets finalize
// the design". MenthorQ gives the levels (PS / CR, SPX / NDX), this gives the side.
//
// THE RULE (as measured on 54 days of ES + NQ; up wave = buying the pullback, a down wave is the mirror: calls at the top, puts below):
//   strike   the future's OWN strike with the most put interest (open interest + today's volume) in the pullback: at / under price, at or beyond the
//            38.2% retracement, not past the wave's start. Its number is in the line, because it often is not the SPX / NDX PS badge's price
//   new      the puts traded there since the high are 2%+ of the interest it had at the high AND today's volume is over its open interest
//   written  since the high the same-day puts SOLD there (hit the bid) are 1.2x+ the puts bought (delta weighted; 1.1x keeps it), 100+ contracts (NQ 30+)
//            the whole chain (this file's rule on lra.options_live's own rows) on 356 pullbacks: line 1 green held 62 of 96 (65%, 50% normal), new
//            without it 100 of 172 (58%, 50% normal). The strikes beside it do not carry the read, so it is always the exact one
//   calls    the same-day calls from price up to half a normal day's range above it: bought v sold, 200+ contracts (NQ 60+). Context, not a signal
//   size     Light under 1.5x, Moderate 1.5-3x, Heavy 3-4x, Very Heavy 4x+
// "?" stays: measured in the past, not yet live.
//
// The file (every 5 s): VERSION| MKT| SESS| STATE|live / closed  SEEN|<Central key of the last message>  UND|ESH7  PX|  LEGS|  LK|strikes  LOP|key|put OI
//   LOC|key|call OI  LM|<minute's Central key>|i:pv:cv:ps:pb:cs:cb:pn:cn;..  END|<rows before it>. pv / cv = all expiries, any side; ps / pb / cs / cb =
//   same-day puts sold / bought, calls sold / bought, delta x 10; pn / cn = their contracts. SDK-free; tests_optprofile/t_oll.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace oll {

static const char* const VERSION = "1.0.0";
static const size_t MAX_K = 200, MAX_MIN = 1500, MAX_FILE = 8u << 20;
static const double FIB = 0.382, NEW_SHARE = 0.02, WRITE_X = 1.2, KEEP_X = 1.1, PX_TOL = 0.0002;
static const long long FRESH_S = 75;             // the file is rewritten at least every 20 s: older than this = the feed is down

struct Cell { int i = 0; double v[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }; };
struct Minute { long long t = 0; std::vector<Cell> c; };
struct Feed {
    bool ok = false; std::string why = "no live file", mkt, sess, state, und; long long seen = 0, oiT = 0; double px = 0; bool legs = false, oiOk = false;
    std::vector<double> k, op, oc; std::vector<Minute> m;
};

inline bool toNum(const std::string& s, double& v) { char* e = nullptr; v = std::strtod(s.c_str(), &e); return !s.empty() && e && *e == 0 && std::isfinite(v); }
inline bool toInt(const std::string& s, long long& v) { char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return !s.empty() && e && *e == 0; }
inline bool nums(const std::string& s, std::vector<double>& out)
{
    out.clear(); size_t i = 0;
    while (i <= s.size()) { const size_t j = std::min(s.find(',', i), s.size()); double x = 0; if (!toNum(s.substr(i, j - i), x)) return false;
        out.push_back(x); if (out.size() > MAX_K) return false; if (j == s.size()) break; i = j + 1; }
    return !out.empty();
}
// "i:8 numbers;.." into M (digits, ':' ';' and '-' only: read by hand, the file has thousands of these)
inline bool cells(const char* p, const char* e, size_t nk, Minute& M)
{
    while (p < e) {
        Cell c; long long x[9]; int n = 0;
        while (n < 9) { bool neg = false; if (p < e && *p == '-') { neg = true; ++p; } if (p >= e || *p < '0' || *p > '9') return false;
            long long v = 0; int dg = 0; while (p < e && *p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); if (++dg > 12) return false; ++p; }
            x[n++] = neg ? -v : v; if (n < 9) { if (p >= e || *p != ':') return false; ++p; } }
        if (p < e) { if (*p != ';') return false; ++p; if (p == e) return false; }
        if (x[0] < 0 || (size_t)x[0] >= nk || M.c.size() >= MAX_K) return false;
        c.i = (int)x[0]; for (int j = 0; j < 8; ++j) { if (x[j + 1] < 0) return false; c.v[j] = (double)x[j + 1]; }
        M.c.push_back(c);
    }
    return !M.c.empty();
}

inline Feed parse(const std::string& t)
{
    Feed F; size_t i = 0; long long rows = 0, end = -1; auto bad = [&](const char* w) { Feed B; B.why = w; return B; };
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        size_t z = j; if (z > i && t[z - 1] == '\r') --z;
        const size_t a = std::min(t.find('|', i), z);
        if (z > i) {
            if (end >= 0) return bad("text after the end row");
            const std::string tag = t.substr(i, a - i);
            if (tag == "LM") {
                const size_t b = t.find('|', a + 1); if (b == std::string::npos || b >= z || F.k.empty()) return bad("a broken minute row");
                Minute M; if (!toInt(t.substr(a + 1, b - a - 1), M.t) || M.t % 60 != 0 || (!F.m.empty() && M.t <= F.m.back().t)) return bad("minute rows out of order");
                if (!cells(t.data() + b + 1, t.data() + z, F.k.size(), M)) return bad("a broken minute row");
                if (F.m.size() >= MAX_MIN) return bad("too many minutes");
                F.m.push_back(std::move(M));
            } else {
                const std::string v = a < z ? t.substr(a + 1, z - a - 1) : std::string(); long long x = 0;
                if (tag == "MKT") F.mkt = v; else if (tag == "SESS") F.sess = v; else if (tag == "STATE") F.state = v; else if (tag == "UND") F.und = v; else if (tag == "LEGS") F.legs = v == "1";
                else if (tag == "SEEN") { if (!toInt(v, F.seen)) return bad("no time"); }
                else if (tag == "PX") { if (!toNum(v, F.px)) return bad("no price"); }
                else if (tag == "LK") { if (!nums(v, F.k)) return bad("bad strikes"); for (size_t q = 1; q < F.k.size(); ++q) if (!(F.k[q] > F.k[q - 1])) return bad("bad strikes"); }
                else if (tag == "LOP" || tag == "LOC") { const size_t b = v.find('|'); std::vector<double> o; if (b == std::string::npos || !toInt(v.substr(0, b), x) || !nums(v.substr(b + 1), o) || o.size() != F.k.size()) return bad("bad open interest");
                    for (double q : o) if (q < 0) return bad("bad open interest");
                    F.oiT = x; (tag == "LOP" ? F.op : F.oc).swap(o); }
                else if (tag == "END") { if (!toInt(v, end)) return bad("bad end row"); if (end != rows) return bad("half written"); }
            }
            ++rows;
        }
        i = j + 1;
    }
    if (end < 0) return bad(t.empty() ? "no live file" : "half written");
    if (F.k.empty() || F.m.empty()) return bad("no option trades yet");
    F.oiOk = F.op.size() == F.k.size() && F.oc.size() == F.k.size(); if (F.oiOk) { double s = 0; for (size_t q = 0; q < F.op.size(); ++q) s += F.op[q] + F.oc[q]; F.oiOk = s > 0; }
    F.ok = true; F.why.clear(); return F;
}

// usable now? live = the feed wrote it in the last 75 s; closed = the last session's, until the next one opens (up to 3 days: a weekend)
inline bool fresh(const Feed& F, long long nowKey)
{
    if (!F.ok || nowKey <= 0 || F.seen <= 0) return false;
    const long long age = nowKey - F.seen; if (age < -300) return false;
    if (F.state == "live") return age <= FRESH_S;
    if (F.state != "closed" || age > 3 * 86400LL) return false;
    const long long s = nowKey % 86400, d = nowKey / 86400; const int wd = (int)(((d % 7) + 11) % 7);   // 0 = Sunday
    if (wd == 6 || (wd == 0 && s < 61200) || (wd == 5 && s >= 57600)) return true;                      // the weekend
    return s >= 57600 && s < 61200 + 120 && age <= 7200;                                                  // the daily hour 4 - 5 PM
}

struct Read {
    bool ok = false; std::string why = "not built";
    int dir = 0; double k = std::nan(""), interest = 0, share = 0, voi = 0, sold = 0, bought = 0, x = 0; double n = 0; bool isNew = false, written = false;
    double aSold = 0, aBought = 0, ax = 0, an = 0, avol = 0, aoi = 0; int aSide = 0;   // the other side's options: aSide +1 bought, -1 sold, 0 even / too few
    std::string l1, l2; int t1 = 0, t2 = 0;      // the two lines and their tone (+1 green, -1 red, 0 white)
    std::vector<std::string> l1s, l2s;            // the same line, shorter each time (the host draws the first that fits its column)
};

inline const char* sizeWord(double x) { const double r = std::floor(x * 10 + 0.5) / 10; return r < 1.5 ? "Light" : r < 3 ? "Moderate" : r < 4 ? "Heavy" : "Very Heavy"; }
inline std::string xText(double x) { char b[24]; const double r = std::floor(x * 10 + 0.5) / 10; std::snprintf(b, sizeof b, r >= 99.5 ? "%.0fx" : "%.1fx", r); return b; }
inline std::string kText(double k) { char b[32]; std::snprintf(b, sizeof b, std::fabs(k - std::round(k)) < 1e-6 ? "%.0f" : "%.2f", k); return b; }
inline const char* shortWord(double x) { const double r = std::floor(x * 10 + 0.5) / 10; return r < 1.5 ? "Light" : r < 3 ? "Mod" : r < 4 ? "Heavy" : "V Heavy"; }
inline std::vector<std::string> forms(const std::string& head, double x)
{
    const std::string t = " " + xText(x) + " ?"; return std::vector<std::string>{ head + ": " + sizeWord(x) + t, head + ": " + shortWord(x) + t, head + ":" + t };
}
struct Limits { double nKey = 100, nAway = 200; };
inline Limits limitsOf(const std::string& mkt) { Limits L; if (mkt == "NQ") { L.nKey = 30; L.nAway = 60; } return L; }

// dir +1 up / -1 down, org / ext = the wave, tExt = the extreme candle's END (Central key), price, adr = a normal day's range (points);
// wasK / wasSide = the strike whose writing line was on, and the other side's call (+1 / -1), the last time for this same pullback: both stay down to 1.1x
inline Read build(const Feed& F, int dir, double org, double ext, long long tExt, double price, double adr, double wasK = std::nan(""), int wasSide = 0)
{
    Read R; R.dir = dir;
    if (!F.ok) { R.why = F.why; return R; }
    if (!F.oiOk) { R.why = "no open interest"; return R; }
    if (dir == 0 || tExt <= 0 || !std::isfinite(org) || !std::isfinite(ext) || !(price > 0) || !(dir * (ext - org) > 0)) { R.why = "no wave"; return R; }
    if (F.m.front().t > tExt) { R.why = "the feed starts after the extreme"; return R; }   // (a high before 5 PM: last session's trades are not in the file)
    const size_t n = F.k.size(); const Limits L = limitsOf(F.mkt); const int A = dir > 0 ? 0 : 1, B = 1 - A;   // A = the defended side (puts in an up wave)
    std::vector<double> va(n, 0), v0(n, 0), vb(n, 0), sA(n, 0), bA(n, 0), nA(n, 0), sB(n, 0), bB(n, 0), nB(n, 0);
    for (const Minute& M : F.m) { const bool in = M.t >= tExt;
        for (const Cell& c : M.c) { const size_t i = (size_t)c.i; va[i] += c.v[A]; vb[i] += c.v[B]; if (!in) { v0[i] += c.v[A]; continue; }
            sA[i] += c.v[2 + 2 * A] / 10; bA[i] += c.v[3 + 2 * A] / 10; nA[i] += c.v[6 + A]; sB[i] += c.v[2 + 2 * B] / 10; bB[i] += c.v[3 + 2 * B] / 10; nB[i] += c.v[6 + B]; } }
    const std::vector<double>& oA = dir > 0 ? F.op : F.oc; const std::vector<double>& oB = dir > 0 ? F.oc : F.op;
    const double f38 = ext - FIB * (ext - org); int p = -1; double best = 0;
    for (size_t i = 0; i < n; ++i) { const double k = F.k[i]; if (dir * (k - price) > 1e-9 || dir * (k - f38) > 1e-9 || dir * (k - org) < -1e-9) continue;
        const double q = oA[i] + va[i]; if (q > best) { best = q; p = (int)i; } }
    const char* side = dir > 0 ? "Put" : "Call"; const char* sides = dir > 0 ? "puts" : "calls"; const char* Sides = dir > 0 ? "Puts" : "Calls";
    R.ok = true; R.why.clear();
    if (p < 0) R.l1 = std::string("No new ") + sides;
    else { const size_t i = (size_t)p; R.k = F.k[i]; R.interest = best; R.share = (va[i] - v0[i]) / std::max(1.0, oA[i] + v0[i]); R.voi = va[i] / std::max(1.0, oA[i]);
        R.sold = sA[i]; R.bought = bA[i]; R.n = nA[i]; R.x = (R.sold + 1) / (R.bought + 1); R.isNew = R.share >= NEW_SHARE && R.voi >= 1;
        const bool was = std::isfinite(wasK) && std::fabs(wasK - R.k) < 1e-9;
        R.written = R.isNew && R.n >= L.nKey && R.x >= (was ? KEEP_X : WRITE_X) - 1e-9;
        if (R.written) { R.l1s = forms(std::string(side) + " writing " + kText(R.k), R.x); R.l1 = R.l1s[0]; R.t1 = dir; }
        else if (R.isNew) R.l1 = std::string(Sides) + " building " + kText(R.k); else R.l1 = std::string("No new ") + sides; }
    // the other side: calls above price (up wave) / puts below it (down wave), half a normal day's range
    const double tol = PX_TOL * price, far_ = 0.5 * (adr > 0 ? adr : 0.009 * price);
    for (size_t i = 0; i < n; ++i) { const double g = dir * (F.k[i] - price); if (g < -tol || g > far_) continue; R.aSold += sB[i]; R.aBought += bB[i]; R.an += nB[i]; R.avol += vb[i]; R.aoi += oB[i]; }
    const char* o = dir > 0 ? "Call" : "Put"; const std::string os = std::string(o) + "s"; R.ax = (R.aBought + 1) / (R.aSold + 1);
    if (R.an < L.nAway) R.l2 = std::string("Few ") + (dir > 0 ? "calls" : "puts");
    else if (R.ax >= (wasSide > 0 ? KEEP_X : WRITE_X) - 1e-9) { R.aSide = 1; R.l2s = forms(std::string(o) + " buying", R.ax); R.l2 = R.l2s[0]; R.t2 = dir; }
    else if (R.ax <= 1 / (wasSide < 0 ? KEEP_X : WRITE_X) + 1e-9) { R.aSide = -1; const double s = 1 / R.ax; R.l2s = forms(std::string(o) + (R.avol > R.aoi ? " writing" : " selling"), s); R.l2 = R.l2s[0]; R.t2 = -dir; }
    else R.l2 = os + " even " + xText(std::floor((R.ax >= 1 ? R.ax : 1 / R.ax) * 10 + 1e-9) / 10);   // rounded down: "even 1.2x" next to "buying 1.2x" made no sense
    if (R.l1s.empty()) R.l1s.push_back(R.l1);
    if (R.l2s.empty()) R.l2s.push_back(R.l2);
    return R;
}

// without the live feed (or in its place when it is down): only that new options build at the badge, from MenthorQ's own rows - no side
inline void fallback(int dir, bool known, double grewPct, double voi, std::string& l1)
{
    l1.clear(); if (!known || dir == 0) return;
    l1 = grewPct >= 100 * NEW_SHARE && voi > 1 ? std::string(dir > 0 ? "Puts building ?" : "Calls building ?") : std::string(dir > 0 ? "No new puts" : "No new calls");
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
