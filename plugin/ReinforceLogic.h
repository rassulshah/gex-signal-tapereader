// ReinforceLogic.h 1.0.1 (2026-12-23, lsReinforce 1.0.1: a number never on a taller bar beside it) - the Reinforcement pane: who SELLS and who BUYS the options at the pullback's put support
// (a down wave: at its call resistance), candle by candle, from the live option trades (his Databento plan) that lra.options_live 1.1.0 writes to
// lsFlexLevels\LRA-OptLive-<ES|NQ|GC>.csv.
// Rassul 2026-12-23: 07:05 CT "I am more interested in the correct identifidcaiton of put writing call writing, and perhaps some type of indicator showing
// bullish reinforcement", 07:07 "yes" (the mockup), 07:13 "try databento  also test gc". (The reading and the rule were OptLiveLogic 1.0.0, Options
// Profile 2.6.0, the evening of 12-22.)
//
// THE RULE (up wave = buying the pullback, a down wave is the mirror: calls at the top, puts below):
//   strike   the future's OWN strike with the most put interest (open interest + today's volume) in the pullback: at / under price, at or beyond the
//            38.2% retracement, not past the wave's start
//   new      the puts traded there since the high are 2%+ of the interest it had at the high AND today's volume is over its open interest (ES / NQ: the
//            open interest really rose at 98% of such strikes, 854 cases; gold 80%, 1,249; under it 70% / 54%)
//   side     since the high the puts SOLD there (hit the bid) against the puts BOUGHT (paid the offer): 1.2x+ = a side, 1.1x keeps it
//            ES / NQ: same-day options, delta weighted; gold: every expiry, contracts (same-day is a fifth of its trading)
//   MEASURED (54 days, this file's own code on lra.options_live's rows, first time per pullback; normal = the odds of such a pullback):
//            ES + NQ, 356 pullbacks: writing held 62 of 96 (65%, 50% normal); new options BOUGHT 67 of 117 (57%, 48%); new, even / few 85 of 150 (57%, 48%)
//            -> new options at the level help whatever the side, written ones a little more. So bought is named in white: it is no warning in ES / NQ
//            gold, 118 pullbacks: writing 9 of 20 (45%, 48%) = no help, named in white; new options BOUGHT 3 of 15 (20%, 45%) = the warning (red, still "?")
//            the other side's options (calls above price) change nothing: shown as bars, white text
//   size     Light under 1.5x, Moderate 1.5-3x, Heavy 3-4x, Very Heavy 4x+
// SDK-free; tests_reinforce/t_rfl.cpp.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace rfl {

static const char* const VERSION = "1.0.2";   // (1.0.2, 2026-12-23 second opinion) a file with two strike rows or with puts' and calls' open interest of two times is refused; no read without a finite price
static const size_t MAX_K = 200, MAX_MIN = 1500, MAX_FILE = 8u << 20;
static const double FIB = 0.382, NEW_SHARE = 0.02, WRITE_X = 1.2, KEEP_X = 1.1, PX_TOL = 0.0002;
static const long long FRESH_S = 75;             // the file is rewritten at least every 20 s: older than this = the feed is down

inline long long ctKey(int y, int mo, int d, long long sod)      // days since 1970 x 86400 + second of the day (Central wall clock)
{
    long long Y = y - (mo <= 2 ? 1 : 0); const long long era = (Y >= 0 ? Y : Y - 399) / 400; const unsigned yoe = (unsigned)(Y - era * 400), doy = (153u * (unsigned)(mo + (mo > 2 ? -3 : 9)) + 2) / 5 + (unsigned)d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + (long long)doe - 719468) * 86400LL + sod;
}

struct Cell { int i = 0; double v[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; };
struct Minute { long long t = 0; std::vector<Cell> c; };
struct Feed {
    bool ok = false; std::string why = "No live options file", mkt, sess, state, und; long long seen = 0, oiT = 0, start = 0; double px = 0; bool legs = false, oiOk = false;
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
// "i:12 numbers;.." into M (digits, ':' ';' and '-' only: read by hand, the file has thousands of these)
inline bool cells(const char* p, const char* e, size_t nk, Minute& M)
{
    while (p < e) {
        Cell c; long long x[13]; int n = 0;
        while (n < 13) { bool neg = false; if (p < e && *p == '-') { neg = true; ++p; } if (p >= e || *p < '0' || *p > '9') return false;
            long long v = 0; int dg = 0; while (p < e && *p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); if (++dg > 12) return false; ++p; }
            x[n++] = neg ? -v : v; if (n < 13) { if (p >= e || *p != ':') return false; ++p; } }
        if (p < e) { if (*p != ';') return false; ++p; if (p == e) return false; }
        if (x[0] < 0 || (size_t)x[0] >= nk || M.c.size() >= MAX_K) return false;
        c.i = (int)x[0]; for (int j = 0; j < 12; ++j) { if (x[j + 1] < 0) return false; c.v[j] = (double)x[j + 1]; }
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
                else if (tag == "LK") { if (!F.k.empty()) return bad("two strike rows"); if (!nums(v, F.k)) return bad("bad strikes"); for (size_t q = 1; q < F.k.size(); ++q) if (!(F.k[q] > F.k[q - 1])) return bad("bad strikes"); }
                else if (tag == "LOP" || tag == "LOC") { const size_t b = v.find('|'); std::vector<double> o; if (b == std::string::npos || !toInt(v.substr(0, b), x) || !nums(v.substr(b + 1), o) || o.size() != F.k.size()) return bad("bad open interest");
                    for (double q : o) if (q < 0) return bad("bad open interest");
                    if (!(tag == "LOP" ? F.oc : F.op).empty() && x != F.oiT) return bad("open interest of two times");
                    F.oiT = x; (tag == "LOP" ? F.op : F.oc).swap(o); }
                else if (tag == "END") { if (!toInt(v, end)) return bad("bad end row"); if (end != rows) return bad("half written"); }
            }
            ++rows;
        }
        i = j + 1;
    }
    if (end < 0) return bad(t.empty() ? "No live options file" : "half written");
    if (F.k.empty() || F.m.empty()) return bad("No option trades yet");
    F.oiOk = F.op.size() == F.k.size() && F.oc.size() == F.k.size(); if (F.oiOk) { double s = 0; for (size_t q = 0; q < F.op.size(); ++q) s += F.op[q] + F.oc[q]; F.oiOk = s > 0; }
    int y = 0, mo = 0, d = 0; F.start = std::sscanf(F.sess.c_str(), "%d-%d-%d", &y, &mo, &d) == 3 && y > 2000 && mo >= 1 && mo <= 12 && d >= 1 && d <= 31 ? ctKey(y, mo, d, 0) - 86400 + 61200 : F.m.front().t;   // 5 PM the evening before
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

struct Mode { double nKey = 100, nAway = 200; bool allExp = false; };
inline Mode modeOf(const std::string& mkt)
{
    Mode L; if (mkt == "NQ") { L.nKey = 30; L.nAway = 60; } else if (mkt == "GC") { L.nKey = 10; L.nAway = 20; L.allExp = true; } return L;
}
inline bool known(const std::string& mkt) { return mkt == "ES" || mkt == "NQ" || mkt == "GC"; }

struct Wave { int dir = 0; double org = 0, ext = 0; long long tExt = 0; };   // tExt = the extreme candle's END (Central key)
inline bool okWave(const Wave& w) { return (w.dir == 1 || w.dir == -1) && w.tExt > 0 && std::isfinite(w.org) && std::isfinite(w.ext) && w.org > 0 && w.dir * (w.ext - w.org) > 0; }

struct Read {
    bool ok = false; std::string why = "not built"; int dir = 0;
    double k = std::nan(""), interest = 0, share = 0, voi = 0, sold = 0, bought = 0, n = 0, x = 0; bool isNew = false, few = true; int side = 0;   // side +1 = sold leads, -1 = bought leads, 0 even / few
    double aSold = 0, aBought = 0, an = 0, ax = 0; bool aFew = true; int aSide = 0;   // the other side's options (calls above in an up wave): aSide +1 = bought leads (with the wave), -1 = sold leads
    bool written() const { return ok && isNew && side > 0; }
};

// the read at a moment: only the minutes before tEnd (Central key, a full minute), price then, adr = a normal day's range (points). wasK / wasSide / wasA =
// the strike and the two sides one candle earlier in the same pullback: a side stays down to 1.1x
inline Read at(const Feed& F, const Wave& W, long long tEnd, double price, double adr, double wasK = std::nan(""), int wasSide = 0, int wasA = 0, const Mode* force = nullptr)
{
    Read R; R.dir = W.dir;
    if (!F.ok) { R.why = F.why; return R; }
    if (!F.oiOk) { R.why = "No open interest yet"; return R; }
    if (!okWave(W) || !std::isfinite(price) || !(price > 0) || tEnd <= W.tExt) { R.why = "no wave"; return R; }
    if (W.tExt < F.start) { R.why = "This pullback began before the options session (5 PM)"; return R; }   // (last session's trades are not in the file)
    const size_t n = F.k.size(); const Mode L = force ? *force : modeOf(F.mkt);
    { const long long s = tEnd % 86400; if (!L.allExp && s > 54000 && s <= 61200) { R.why = "Today's options expired at 3:00 PM"; return R; } }   // (review) ES / NQ count the same-day options only
    const int dir = W.dir, A = dir > 0 ? 0 : 1, B = 1 - A;   // A = the defended side (puts in an up wave)
    const int sa = L.allExp ? 8 + 2 * A : 2 + 2 * A, sb = L.allExp ? 8 + 2 * B : 2 + 2 * B; const double w = L.allExp ? 1.0 : 0.1;
    std::vector<double> va(n, 0), v0(n, 0), sA(n, 0), bA(n, 0), nA(n, 0), sB(n, 0), bB(n, 0), nB(n, 0);
    for (const Minute& M : F.m) { if (M.t >= tEnd) break; const bool in = M.t >= W.tExt;
        for (const Cell& c : M.c) { const size_t i = (size_t)c.i; va[i] += c.v[A]; if (!in) { v0[i] += c.v[A]; continue; }
            sA[i] += c.v[sa] * w; bA[i] += c.v[sa + 1] * w; nA[i] += L.allExp ? c.v[sa] + c.v[sa + 1] : c.v[6 + A]; sB[i] += c.v[sb] * w; bB[i] += c.v[sb + 1] * w; nB[i] += L.allExp ? c.v[sb] + c.v[sb + 1] : c.v[6 + B]; } }
    const std::vector<double>& oA = dir > 0 ? F.op : F.oc; const double f38 = W.ext - FIB * (W.ext - W.org); int p = -1; double best = 0;
    for (size_t i = 0; i < n; ++i) { const double k = F.k[i]; if (dir * (k - price) > 1e-9 || dir * (k - f38) > 1e-9 || dir * (k - W.org) < -1e-9) continue;
        const double q = oA[i] + va[i]; if (q > best) { best = q; p = (int)i; } }
    R.ok = true; R.why.clear();
    if (p >= 0) { const size_t i = (size_t)p; R.k = F.k[i]; R.interest = best; R.share = (va[i] - v0[i]) / std::max(1.0, oA[i] + v0[i]); R.voi = va[i] / std::max(1.0, oA[i]);
        R.sold = sA[i]; R.bought = bA[i]; R.n = nA[i]; R.x = (R.sold + 1) / (R.bought + 1); R.isNew = R.share >= NEW_SHARE && R.voi >= 1; R.few = R.n < L.nKey;
        const int was = std::isfinite(wasK) && std::fabs(wasK - R.k) < 1e-9 ? wasSide : 0;
        if (!R.few) R.side = R.x >= (was > 0 ? KEEP_X : WRITE_X) - 1e-9 ? 1 : R.x <= 1 / (was < 0 ? KEEP_X : WRITE_X) + 1e-9 ? -1 : 0; }
    // the other side: calls above price (up wave) / puts below it (down wave), half a normal day's range
    const double tol = PX_TOL * price, far_ = 0.5 * (adr > 0 ? adr : 0.009 * price);
    for (size_t i = 0; i < n; ++i) { const double g = dir * (F.k[i] - price); if (g < -tol || g > far_) continue; R.aSold += sB[i]; R.aBought += bB[i]; R.an += nB[i]; }
    R.ax = (R.aBought + 1) / (R.aSold + 1); R.aFew = R.an < L.nAway;
    if (!R.aFew) R.aSide = R.ax >= (wasA > 0 ? KEEP_X : WRITE_X) - 1e-9 ? 1 : R.ax <= 1 / (wasA < 0 ? KEEP_X : WRITE_X) + 1e-9 ? -1 : 0;
    return R;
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

// ---------------------------------------------------------------- the pane
struct Row { long long key = 0, tExt = 0; int dir = 0; double k = std::nan(""), x = 0; int side = 0; bool isNew = false, few = true; double ax = 0; int aSide = 0; bool aFew = true; };   // key = the candle's END
inline Row rowOf(const Read& R, const Wave& W, long long key)
{
    Row r; r.key = key; r.tExt = W.tExt; r.dir = W.dir; r.k = R.k; r.x = R.x; r.side = R.side; r.isNew = R.isNew; r.few = R.few; r.ax = R.ax; r.aSide = R.aSide; r.aFew = R.aFew; return r;
}
inline bool hasK(const Row& r) { return std::isfinite(r.k); }

// one line of the day's record: "R,key,tExt,dir,k,x,side,new,few,ax,aSide,aFew" - what the pane showed when the candle closed (the pane after a restart, and the scoring)
inline std::string rowText(const Row& r)
{
    char b[220]; std::snprintf(b, sizeof b, "R,%lld,%lld,%d,%.10g,%.5g,%d,%d,%d,%.5g,%d,%d", r.key, r.tExt, r.dir, hasK(r) ? r.k : 0.0, r.x, r.side, r.isNew ? 1 : 0, r.few ? 1 : 0, r.ax, r.aSide, r.aFew ? 1 : 0); return b;
}
inline bool rowParse(const std::string& s, Row& r)
{
    std::vector<std::string> f; size_t i = 0; while (i <= s.size() && f.size() < 14) { const size_t j = std::min(s.find(',', i), s.size()); f.push_back(s.substr(i, j - i)); if (j == s.size()) break; i = j + 1; }
    if (f.size() != 12 || f[0] != "R") return false;
    long long v[7]; double d[3]; const int I[7] = { 1, 2, 3, 6, 7, 8, 10 }, D[3] = { 4, 5, 9 }; long long last = 0;
    for (int q = 0; q < 7; ++q) if (!toInt(f[(size_t)I[q]], v[q])) return false;
    for (int q = 0; q < 3; ++q) if (!toNum(f[(size_t)D[q]], d[q]) || d[q] < 0) return false;
    if (!toInt(f[11], last) || (last != 0 && last != 1) || v[0] <= 0 || v[1] <= 0 || v[1] >= v[0] || (v[2] != 1 && v[2] != -1) || v[3] < -1 || v[3] > 1 || v[6] < -1 || v[6] > 1) return false;
    r = Row(); r.key = v[0]; r.tExt = v[1]; r.dir = (int)v[2]; r.k = d[0] > 0 ? d[0] : std::nan(""); r.x = d[1]; r.side = (int)v[3]; r.isNew = v[4] == 1; r.few = v[5] == 1; r.ax = d[2]; r.aSide = (int)v[6]; r.aFew = last == 1; return true;
}

inline std::string dayText(long long day)                         // 1970-based day number -> 2026-12-23
{
    long long z = day + 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const unsigned doe = (unsigned)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9; char b[64]; std::snprintf(b, sizeof b, "%04lld-%02u-%02u", (long long)yoe + era * 400 + (m <= 2 ? 1 : 0), m, d); return b;
}
inline long long sessionDay(long long key) { return (key - 1 + 25200) / 86400; }   // the trade date (a candle's END at 5:00 PM is still the old one)

inline double lead(double x) { return x >= 1 ? x : x > 0 ? 1 / x : 0; }
inline double down1(double x) { return std::floor(x * 10 + 0.05) / 10; }                       // rounded down: "1.2x" is never under the 1.2x line
inline std::string xText(double x) { char b[24]; const double r = down1(x); std::snprintf(b, sizeof b, r >= 99.5 ? "%.0fx" : "%.1fx", r); return b; }
inline const char* sizeWord(double x) { const double r = down1(x); return r < 1.5 ? "Light" : r < 3 ? "Moderate" : r < 4 ? "Heavy" : "Very Heavy"; }
inline std::string kText(double k) { char b[32]; std::snprintf(b, sizeof b, std::fabs(k - std::round(k)) < 1e-6 ? "%.0f" : "%.2f", k); return b; }
inline std::string clock12(long long key) { const long long s = ((key % 86400) + 86400) % 86400; const int h = (int)(s / 3600), m = (int)(s % 3600 / 60); char b[24]; std::snprintf(b, sizeof b, "%d:%02d %s", (h + 11) % 12 + 1, m, h < 12 ? "AM" : "PM"); return b; }

struct Line { std::string text; int tone = 0; };   // tone +1 green, -1 red, 0 white, 2 amber (something is wrong)
// the line on top: only what was measured to matter has a colour (writing in ES / NQ; gold: buying, the warning)
inline Line headline(const Row& r, const std::string& mkt)
{
    Line L; const bool up = r.dir > 0, gold = mkt == "GC"; const std::string side = up ? "put" : "call", Side = up ? "Put" : "Call", Bull = up ? "bullish" : "bearish"; const std::string at_ = hasK(r) ? " at " + kText(r.k) : std::string();
    const double v = lead(r.x); const std::string size = std::string(sizeWord(v)) + " " + xText(v) + " ?", none = gold ? Side + "s" + at_ : "No " + Bull + " reinforcement" + at_;
    if (!hasK(r)) { L.text = std::string("No ") + side + "s in the pullback's zone yet"; return L; }
    if (r.few) { L.text = "Few " + side + "s traded" + at_; return L; }
    if (r.side == 0) { L.text = none + ": " + (gold ? "" : side + "s ") + "even " + xText(v); return L; }
    if (!r.isNew) { L.text = none + ": " + (gold ? "" : side + "s ") + (r.side > 0 ? "sold " : "bought ") + xText(v) + ", not new contracts"; return L; }
    if (gold) { L.text = Side + (r.side > 0 ? " writing" : " buying") + at_ + ": " + size; if (r.side < 0) L.tone = up ? -1 : 1; return L; }
    if (r.side > 0) { L.text = std::string(up ? "Bullish" : "Bearish") + " reinforcement" + at_ + ": " + side + " writing, " + size; L.tone = up ? 1 : -1; return L; }
    L.text = none + ": " + side + " buying " + xText(v) + " ?"; return L;
}
// the two short lines, also for the Options Profile's read (its wording: "Put writing: Moderate 2.0x ?", "Calls even: 1.1x")
inline Line keyLine(const Row& r, const std::string& mkt)
{
    Line L; const bool up = r.dir > 0; const std::string S = up ? "Put" : "Call"; const double v = lead(r.x); const std::string size = std::string(sizeWord(v)) + " " + xText(v) + " ?";
    if (!hasK(r) || r.few) { L.text = std::string("Few new ") + (up ? "puts" : "calls"); return L; }
    if (r.side == 0) { L.text = S + "s even: " + xText(v); return L; }
    if (!r.isNew) { L.text = S + (r.side > 0 ? "s sold: " : "s bought: ") + xText(v) + " ?"; return L; }
    L.text = S + (r.side > 0 ? " writing: " : " buying: ") + size; if ((r.side > 0) != (mkt == "GC")) L.tone = (r.side > 0) == up ? 1 : -1; return L;
}
inline Line otherLine(const Row& r)
{
    Line L; const bool up = r.dir > 0; const std::string S = up ? "Call" : "Put"; const double v = lead(r.ax);
    if (r.aFew) L.text = std::string("Few ") + (up ? "calls" : "puts");
    else L.text = S + (r.aSide == 0 ? "s even: " : r.aSide > 0 ? "s bought: " : "s sold: ") + xText(v);
    return L;
}

// ---------------------------------------------------------------- between the two plugins of one chart (process environment, BannerBoard keys)
//   LRA_RFL_  this pane -> Options Profile: "<ms>|<tExt>|<dir>|<line 1>|<tone>|<line 2>|<tone>"        its two lines are then the pane's (one read on the chart)
//   LRA_OPL_  Options Profile -> this pane: "<ms>|<tExt>|<dir>|<SPX / NDX>|<PS / CR at the future's price>|<x>|<side>|<new>"   MenthorQ's Prism: the second opinion
static const long long PEER_MS = 30000;
inline std::vector<std::string> bars(const std::string& s) { std::vector<std::string> f; size_t i = 0; while (f.size() < 10) { const size_t j = std::min(s.find('|', i), s.size()); f.push_back(s.substr(i, j - i)); if (j == s.size()) break; i = j + 1; } return f; }
inline std::string encLines(long long ms, const Row& r, const std::string& mkt)
{
    const Line a = keyLine(r, mkt), b = otherLine(r); return std::to_string(ms) + "|" + std::to_string(r.tExt) + "|" + std::to_string(r.dir) + "|" + a.text + "|" + std::to_string(a.tone) + "|" + b.text + "|" + std::to_string(b.tone);
}
inline bool decLines(const std::string& s, long long nowMs, long long tExt, int dir, Line& a, Line& b)
{
    const std::vector<std::string> f = bars(s); long long ms = 0, x = 0, d = 0, ta = 0, tb = 0;
    if (f.size() != 7 || !toInt(f[0], ms) || !toInt(f[1], x) || !toInt(f[2], d) || !toInt(f[4], ta) || !toInt(f[6], tb) || f[3].empty() || f[3].size() > 60 || f[5].size() > 60) return false;
    if (nowMs < ms || nowMs - ms > PEER_MS || x != tExt || d != dir || ta < -1 || ta > 2 || tb < -1 || tb > 2) return false;
    a.text = f[3]; a.tone = (int)ta; b.text = f[5]; b.tone = (int)tb; return true;
}
inline std::string encIndex(long long ms, long long tExt, int dir, const std::string& chain, double px, double x, int side, bool isNew)
{
    char b[200]; std::snprintf(b, sizeof b, "%lld|%lld|%d|%s|%.10g|%.5g|%d|%d", ms, tExt, dir, chain.substr(0, 6).c_str(), px, x, side, isNew ? 1 : 0); return b;
}
// "SPX 7317: put writing 1.8x ?" (white: it has no history yet)
inline bool decIndex(const std::string& s, long long nowMs, long long tExt, int dir, Line& L)
{
    const std::vector<std::string> f = bars(s); long long ms = 0, xt = 0, d = 0, side = 0, nw = 0; double px = 0, x = 0;
    if (f.size() != 8 || !toInt(f[0], ms) || !toInt(f[1], xt) || !toInt(f[2], d) || f[3].empty() || !toNum(f[4], px) || !toNum(f[5], x) || !toInt(f[6], side) || !toInt(f[7], nw)) return false;
    if (nowMs < ms || nowMs - ms > PEER_MS || xt != tExt || d != dir || !(px > 0) || !(x > 0)) return false;
    const std::string S = dir > 0 ? "put" : "call"; L = Line();
    L.text = f[3] + " " + kText(std::round(px)) + ": " + (side == 0 ? S + "s even " : nw ? S + (side > 0 ? " writing " : " buying ") : S + (side > 0 ? "s sold " : "s bought ")) + xText(lead(x)) + (side ? " ?" : ""); return true;
}

static const unsigned C_GREEN = 0x0022C55E, C_RED = 0x00EF4444, C_EVEN = 0x006B7480, C_WHITE = 0x00E6E8EB, C_DIM = 0x009AA3AD, C_AMBER = 0x00F5B942, C_LINE = 0x00303840, C_BACK = 0x00000000;
static const double CAP = 4.0;                    // a bar is full at 4x
inline unsigned toneCol(int t) { return t == 1 ? C_GREEN : t == -1 ? C_RED : t == 2 ? C_AMBER : C_WHITE; }
// a row's bar colours: puts sold = bullish (green), puts bought = bearish (red); calls sold = red, bought = green
inline unsigned keyCol(const Row& r) { return r.side == 0 ? C_EVEN : (r.side > 0) == (r.dir > 0) ? C_GREEN : C_RED; }
inline unsigned otherCol(const Row& r) { return r.aSide == 0 ? C_EVEN : (r.aSide > 0) == (r.dir > 0) ? C_GREEN : C_RED; }

struct PBar { int i = 0; Row r; };                // i = the chart's candle index
struct View { int l = 0, t = 0, r = 0, b = 0, bw = 6, textH = 14, headH = 20; int lastX = 0; std::function<double(int)> X; std::function<int(const std::string&, bool)> W; };   // lastX = right edge of the last visible candle
struct Prim { bool fill = false; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string text; bool bold = false; };   // text: its box, drawn from the left
struct Axis { double lo = 0, hi = CAP; };         // the pane's axis = the upper row's ratios

// B = the candles to draw, oldest first; head / extra = the line on top and the second opinion after it; cur = the row the labels at the right are about
inline std::vector<Prim> layout(const std::vector<PBar>& B, const Line& head, const Line& extra, const Row* cur, const std::string& mkt, const View& v, Axis* ax = nullptr)
{
    std::vector<Prim> P; if (v.r - v.l < 60 || v.b - v.t < 60 || !v.X || !v.W) return P;
    auto fill = [&](int x0, int y0, int x1, int y1, unsigned c) { Prim p; p.fill = true; p.x0 = std::max(v.l, std::min(x0, x1)); p.x1 = std::min(v.r, std::max(x0, x1)); p.y0 = std::max(v.t, std::min(y0, y1)); p.y1 = std::min(v.b, std::max(y0, y1)); p.col = c; if (p.x1 >= p.x0 && p.y1 >= p.y0) P.push_back(p); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool b) { const int w = v.W(s, b); if (s.empty() || x < v.l || x + w > v.r || y < v.t || y + v.textH > v.b) return false; Prim p; p.x0 = x; p.y0 = y; p.x1 = x + w; p.y1 = y + v.textH; p.col = c; p.text = s; p.bold = b; P.push_back(p); return true; };
    const int top = v.t + v.headH, H = v.b - 2 - top, h1 = H * 55 / 100, y1 = top + h1, y2 = v.b - 2; const int pad = v.textH + 2, f1 = std::max(6, h1 - pad - 3), f2 = std::max(6, H - h1 - pad - 3);
    if (ax) { const double per = CAP / f1; ax->lo = -(v.b - y1) * per; ax->hi = (y1 - v.t) * per; }
    for (int q = 0; q < 2; ++q) { const int y = q ? y2 : y1, f = q ? f2 : f1; fill(v.l, y, v.r, y, C_LINE); const int t = y - (int)std::lround(WRITE_X / CAP * f); fill(v.l, t, v.r, t, C_LINE); }
    const int hw = v.bw >= 4 ? std::max(1, (int)std::lround(v.bw * 0.42)) : 0;
    int lab[2] = { INT_MAX, INT_MAX }; struct Lab { int q, x, w; std::string s; }; std::vector<Lab> labs; struct Top { int x, y; }; std::vector<Top> tops[2];          // the numbers go over the bars, newest first, none on another
    for (size_t j = B.size(); j-- > 0;) { const Row& r = B[j].r; const int x = (int)std::lround(v.X(B[j].i)); if (x + hw < v.l || x - hw > v.r) continue;
        for (int q = 0; q < 2; ++q) { if (q ? r.aFew : r.few || !hasK(r)) continue;
            const double u = lead(q ? r.ax : r.x); const int y = q ? y2 : y1, f = q ? f2 : f1; const int hgt = std::max(2, (int)std::lround(std::min(u, CAP) / CAP * f));
            fill(x - hw, y - hgt, x + hw, y - 1, q ? otherCol(r) : keyCol(r)); tops[q].push_back(Top{ x, y - hgt });
            const std::string s = xText(u); const int w = v.W(s, true), lx = x - w / 2; if (lx + w + 3 <= lab[q] && lx >= v.l && lx + w <= v.r) { labs.push_back(Lab{ q, lx, w, s }); lab[q] = lx; } } }
    for (const Lab& a : labs) { int y = INT_MAX; for (const Top& t : tops[a.q]) if (t.x + hw >= a.x - 1 && t.x - hw <= a.x + a.w) y = std::min(y, t.y); if (y != INT_MAX) text(a.x, y - v.textH - 1, a.s, C_WHITE, true); }   // (1.0.1) over every bar it spans, never on a taller neighbour
    // the labels right of the last candle (its own space), else at the left edge on a black box
    if (cur) { const bool up = cur->dir > 0; std::string a[2] = { std::string(up ? "Puts" : "Calls") + (hasK(*cur) ? " at " + kText(cur->k) : std::string()), up ? "Calls above" : "Puts below" };
        for (int q = 0; q < 2; ++q) { const Line L = q ? otherLine(*cur) : keyLine(*cur, mkt); const int w = std::max(v.W(a[q], true), v.W(L.text, false)); int x = v.lastX + 14; const int y = q ? y1 + 3 : top + 2;
            if (x + w > v.r - 2) { x = v.l + 6; if (x + w > v.r - 2) continue; fill(x - 3, y, x + w + 3, y + 2 * v.textH + 1, C_BACK); }
            text(x, y, a[q], C_WHITE, true); if (y + 2 * v.textH + 1 <= (q ? y2 : y1)) text(x, y + v.textH + 1, L.text, toneCol(L.tone), false); } }
    const int hx = v.l + 6; std::string ht = head.text; while (!ht.empty() && hx + v.W(ht, true) > v.r) { const size_t q = ht.rfind(' '); ht = q == std::string::npos ? std::string() : ht.substr(0, q); }   // (review) a narrow pane: as many words as fit
    if (text(hx, v.t + 3, ht, toneCol(head.tone), true) && ht == head.text && !extra.text.empty()) text(hx + v.W(head.text, true) + 24, v.t + 3, extra.text, toneCol(extra.tone), false);
    return P;
}

} // namespace rfl
