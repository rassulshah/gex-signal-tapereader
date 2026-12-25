// BullOptionsLogic.h 1.0.0 (2026-12-25, lsBullOptions 1.0.0) - the pane "Bullish Options": how many bullish option contracts traded in each candle, as volume bars.
// Rassul 2026-12-25: 13:33 CT "the idea of putselling + callbuying + put unwinding is something im trying to detect on the bullish side first ... as price is coming down to
// a level like put support, puts will be unwinding (profit taking), puts will be sold (establishing a floor) and calls will be bought", 13:39 "im trying to quantify the
// amount just like comparing volume bars", 13:41 "this is good , use different shades of green" (= mockup es_bullish_options_greens.png); 13:25 "i dont want to update the
// profile, can you carea a seperate pane below".
//
// TWO PANES, ONE RULE  dir +1 = this one (puts at PS, greens); dir -1 = lsBearOptions, "Bearish Options" (13:45 CT "now add another pane for calls"; mockup
//   es_bearish_options_reds.png): the mirror for price coming up to CR, three reds: calls sold at CR, calls unwound (bought earlier under price, sold back), puts bought.
//   Measured (277 times price came to CR, it turned down first 44%): heavy call selling at CR 11 of 23, unwinding 7 of 22, puts bought 32 of 83: no edge, amounts only.
//
// A BAR (one candle, up from zero, three greens on each other)
//   puts sold at PS   puts that hit the bid at the Options Profile's PS strike and the strike on each side
//   puts unwound      puts bought earlier today at the strikes over price (now worth more) and sold back: how far each strike's net bought contracts since 8:30 AM fell in
//                     the candle, while they were over zero. Strikes from price up to half a normal day's range, without the three PS strikes. An estimate: a trade does not
//                     say if it opens or closes a position
//   calls bought      calls that paid the offer from price up to 0.4 of a normal day's range
// THE RATIO  the bar against the average of the 20 candles before it (from 8:30 AM on, 5 at least): shown with the amount from 2.0x on and minOf() contracts. Green when the
//            bullish contracts are 1.2x+ the opposite trades (puts bought at PS, puts newly bought over price, calls sold), else white. The dashed line is that average.
// A candle is decided once, when it closes, with the PS of that moment: it never changes after.
// MEASURED   (ES + NQ, 155 days, 278 times price came to PS; the bounce came first 57%) the 15 minutes before: all three together 2 times; volume 2x+ and mostly bullish 6 of
//            8; unwinding alone 15 of 28, calls bought alone 51 of 94: no edge. Heavy put selling at PS 18 of 21. So the pane shows amounts, no signal.
// THE COUNT  single options only, no spread legs (13:47 CT "so the 4.4x was closing out call positions": 500 of the 659 were one leg of a call spread): the rows
//            LS|<minute>|<strike no.>:<puts sold>:<puts bought>:<calls sold>:<calls bought>;.. of lra.options_live 1.3.0 - ES and NQ the same-day options, gold and crude
//            every expiry. A file from before 1.3.0: NQ, gold and crude from its LM rows (they never had the legs), ES not at all.
// PS         from the profile's own status file, so the profile stays as it is. SDK-free; tests_bullopt/t_bop.cpp.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "ReinforceLogic.h"

namespace bop {

static const char* const VERSION = "1.0.0";
static const double BIG_X = 2.0, SIDE_X = 1.2, OVER = 0.5, CALLS = 0.4;
static const int AVG_N = 20, AVG_MIN = 5;
static const long long RTH0 = 30600, EVENING = 61200;
inline bool known(const std::string& m) { return m == "ES" || m == "NQ" || m == "GC" || m == "CL"; }
inline bool sameDay(const std::string& m) { return m == "ES" || m == "NQ"; }
inline double minOf(const std::string& m) { return m == "ES" ? 100 : 30; }          // contracts a bar needs for its number

// ---- the profile's PS (dir +1) or CR (dir -1): "OUT,down wave, since 11:45 AM, strikes 37 (5 in the wave), PS 7488 (interest 175623, 3.5x), CR 7493 (.."
enum { PS_NOFILE = 0, PS_NONE = 1, PS_OK = 2 };
inline const char* nameOf(int dir) { return dir > 0 ? "PS" : "CR"; }
inline int parsePs(const std::string& t, double& k, int dir = 1)
{
    k = std::nan(""); size_t i = t.compare(0, 4, "OUT,") == 0 ? 0 : t.find("\nOUT,"); if (i == std::string::npos) return PS_NOFILE;
    if (t[i] == '\n') ++i;
    const size_t j = t.find('\n', i); if (j == std::string::npos) return PS_NOFILE;                      // a half written file
    const std::string l = t.substr(i, j - i); const size_t a = l.find(dir > 0 ? ", PS " : ", CR "); if (a == std::string::npos) return PS_NONE;
    const char* b = l.c_str() + a + 5; char* e = nullptr; const double v = std::strtod(b, &e); if (e == b || !std::isfinite(v) || v <= 0 || (*e != ' ' && *e != ',' && *e != 0 && *e != '\r')) return PS_NONE;
    k = v; return PS_OK;
}
// the PS strikes: the one nearest to PS and its neighbours. An ES badge is an SPX strike at the ES price, so it can be up to half a step away; further = not listed
struct Win { bool ok = false; int a = 0, z = -1; };
inline Win winOf(const std::vector<double>& k, double ps)
{
    Win w; if (k.size() < 3 || !std::isfinite(ps)) return w;
    size_t q = 0; for (size_t i = 1; i < k.size(); ++i) if (std::fabs(k[i] - ps) < std::fabs(k[q] - ps)) q = i;
    const double step = std::max(q > 0 ? k[q] - k[q - 1] : 0.0, q + 1 < k.size() ? k[q + 1] - k[q] : 0.0); if (std::fabs(k[q] - ps) > 0.75 * step) return w;
    w.ok = true; w.a = (int)q - (q > 0 ? 1 : 0); w.z = (int)std::min(k.size() - 1, q + 1); return w;
}
struct Cell { int i = 0; double v[4] = { 0, 0, 0, 0 }; };                                              // puts sold, puts bought, calls sold, calls bought
struct Minute { long long t = 0; std::vector<Cell> c; };
struct Flow { bool ok = false, own = false; std::string why; std::vector<Minute> m; };                 // own = from the LS rows
inline Flow flowOf(const std::string& t, const rfl::Feed& F, const std::string& mkt)
{
    Flow R; auto bad = [](const char* w) { Flow B; B.why = w; return B; }; if (!F.ok) return bad(F.why.c_str());
    size_t i = 0; while (i < t.size()) { size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        if (t.compare(i, 3, "LS|") == 0) { const char *p = t.c_str() + i + 3, *e = t.c_str() + j; if (e > p && e[-1] == '\r') --e;
            auto whole = [&](long long& x, char end) { x = 0; int d = 0; while (p < e && *p >= '0' && *p <= '9') { x = x * 10 + (*p++ - '0'); if (++d > 12) return false; } if (!d) return false; if (end) { if (p >= e || *p != end) return false; ++p; } return true; };
            Minute M; if (!whole(M.t, '|') || M.t % 60 != 0 || (!R.m.empty() && M.t <= R.m.back().t) || R.m.size() >= rfl::MAX_MIN) return bad("a broken minute row");
            while (p < e) { Cell c; long long x = 0; if (!whole(x, ':') || (size_t)x >= F.k.size() || M.c.size() >= rfl::MAX_K) return bad("a broken minute row"); c.i = (int)x;
                for (int q = 0; q < 4; ++q) { if (!whole(x, q < 3 ? ':' : 0)) return bad("a broken minute row"); c.v[q] = (double)x; }
                M.c.push_back(c); if (p < e) { if (*p != ';' || p + 1 == e) return bad("a broken minute row"); ++p; } }
            if (M.c.empty()) return bad("a broken minute row"); R.m.push_back(std::move(M)); }
        i = j + 1; }
    if (!R.m.empty()) { R.ok = R.own = true; return R; }
    const size_t vp = t.find("options_live "); int v1 = 0, v2 = 0; if (vp == std::string::npos || vp >= 40 || std::sscanf(t.c_str() + vp + 13, "%d.%d", &v1, &v2) != 2) v1 = v2 = 0;
    if (v1 > 1 || (v1 == 1 && v2 >= 3)) { R.ok = R.own = true; return R; }                                                  // 1.3.0 on, nothing with a side has traded yet
    if (F.legs) return bad("The option recorder needs its update");                                    // ES before 1.3.0: the spread legs cannot be taken out
    const bool same = sameDay(mkt); auto split = [](double n, double a, double b, double& A, double& B) { const double f = a + b > 0 ? a / (a + b) : 0.5; A = n * f; B = n * (1 - f); };
    for (const rfl::Minute& m : F.m) { Minute M; M.t = m.t; for (const rfl::Cell& q : m.c) { Cell c; c.i = q.i;
            if (same) { split(q.v[6], q.v[2], q.v[3], c.v[0], c.v[1]); split(q.v[7], q.v[4], q.v[5], c.v[2], c.v[3]); } else for (int z = 0; z < 4; ++z) c.v[z] = q.v[8 + z];   // same-day contracts are together there: split by their delta-weighted sides
            if (c.v[0] + c.v[1] + c.v[2] + c.v[3] > 0) M.c.push_back(c); }
        if (!M.c.empty()) R.m.push_back(std::move(M)); }
    R.ok = true; return R;
}
// since when a position counts: 8:30 AM; before it (the night) the session's start
inline long long baseOf(long long start, long long a) { const long long sod = ((a % 86400) + 86400) % 86400; return sod >= RTH0 && sod < EVENING ? a - sod + RTH0 : start; }

// ---- one candle (a, z]: what traded in it
struct Row { long long key = 0; double ps = std::nan(""), s = 0, b = 0, u = 0, n = 0, cb = 0, cs = 0, close = 0, avg = std::nan(""); bool late = false;   // ps = the level (PS / CR). s / b: sold / bought at it, u: unwound, n: newly bought beyond price, cb / cs: the other side's bought / sold; bull() = the pane's own direction
    double bull() const { return s + u + cb; } double bear() const { return b + n + cs; }
    double x() const { return std::isfinite(avg) && avg > 0 ? bull() / avg : std::nan(""); } double side() const { return (bull() + 1) / (bear() + 1); } };
inline Row candle(const Flow& W, const std::vector<double>& k, long long start, long long a, long long z, double close, double ps, double adr, int dir = 1)
{
    Row r; r.key = z; r.close = close; r.ps = ps; if (!W.ok || !(close > 0) || a >= z) return r;
    const Win w = winOf(k, ps); const int ks = dir > 0 ? 0 : 2, os = 2 - ks;                         // the level's own options' columns, the other side's
    if (!w.ok) r.ps = std::nan(""); if (!(adr > 0)) adr = 0.008 * close; const long long base = baseOf(start, a); const size_t K = k.size(); std::vector<double> net(K, 0), was;
    for (const Minute& m : W.m) { if (m.t < base) continue; if (m.t >= z) break;
        const bool in = m.t >= a; if (in && was.empty()) was = net;
        for (const Cell& c : m.c) { if (c.i < 0 || (size_t)c.i >= K) continue; const double far = (k[(size_t)c.i] - close) * dir; net[(size_t)c.i] += c.v[ks + 1] - c.v[ks];
            if (!in) continue;
            if (w.ok && c.i >= w.a && c.i <= w.z) { r.s += c.v[ks]; r.b += c.v[ks + 1]; }
            if (far >= -1e-9 && far <= CALLS * adr + 1e-9) { r.cb += c.v[os + 1]; r.cs += c.v[os]; } } }
    if (was.empty()) return r;
    for (size_t i = 0; i < K; ++i) { const double far = (k[i] - close) * dir; if (!(far > 1e-9) || far > OVER * adr + 1e-9 || (w.ok && (int)i >= w.a && (int)i <= w.z)) continue; const double d = std::max(net[i], 0.0) - std::max(was[i], 0.0); if (d < 0) r.u -= d; else r.n += d; }
    return r;
}
// the average of the 20 candles before it: the day's own (8:30 AM on) or, in the night, the session's own
inline double averageOf(const std::map<long long, Row>& R, long long key, long long start, int spb)
{
    const long long base = baseOf(start, key - spb); double s = 0; int n = 0; auto it = R.lower_bound(key);
    while (it != R.begin() && n < AVG_N) { --it; if (it->first - spb < base) break; s += it->second.bull(); ++n; }
    return n >= AVG_MIN ? s / n : std::nan("");
}
inline bool big(const Row& r, const std::string& mkt) { const double x = r.x(); return std::isfinite(x) && x >= BIG_X && r.bull() >= minOf(mkt) - 1e-6; }

// ---- the record's line: "B,<end>,<PS>,<puts sold>,<puts bought>,<unwound>,<new puts over price>,<calls bought>,<calls sold>,<close>,<average>,<late>"  (late = it closed before the pane was started, or the feed came late)
inline std::string rowText(const Row& r) { char c[300]; std::snprintf(c, sizeof c, "B,%lld,%.10g,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.10g,%.3f,%d", r.key, std::isfinite(r.ps) ? r.ps : 0.0, r.s, r.b, r.u, r.n, r.cb, r.cs, r.close, std::isfinite(r.avg) ? r.avg : -1.0, r.late ? 1 : 0); return c; }
inline bool rowParse(const std::string& l, Row& r)
{
    r = Row(); if (l.compare(0, 2, "B,") != 0) return false;
    std::vector<std::string> f; size_t i = 2; for (;;) { const size_t j = l.find(',', i); f.push_back(l.substr(i, j == std::string::npos ? std::string::npos : j - i)); if (j == std::string::npos) break; i = j + 1; if (f.size() > 11) return false; }
    double v[10]; if (f.size() != 11 || !rfl::toInt(f[0], r.key) || r.key <= 0) return false;
    for (int q = 0; q < 10; ++q) if (!rfl::toNum(f[(size_t)q + 1], v[q]) || (v[q] < 0 && q != 8)) return false;
    if (!(v[7] > 0) || (v[9] != 0 && v[9] != 1)) return false;
    r.ps = v[0] > 0 ? v[0] : std::nan(""); r.s = v[1]; r.b = v[2]; r.u = v[3]; r.n = v[4]; r.cb = v[5]; r.cs = v[6]; r.close = v[7]; r.avg = v[8] >= 0 ? v[8] : std::nan(""); r.late = v[9] == 1; return true;
}

// ---- texts
inline std::string num(double v) { const long long n = (long long)std::floor(std::max(0.0, v) + 0.5); std::string s = std::to_string(n); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, ","); return s; }
inline std::string xText(double x) { if (!std::isfinite(x)) return "-"; const double r = std::floor(x * 10 + 1e-6) / 10; char b[32]; std::snprintf(b, sizeof b, r >= 99.5 ? "%.0fx" : "%.1fx", r); return b; }   // cut, not rounded: 1.97 never reads 2.0x
inline std::string hoverText(const Row& r, int dir = 1) { return rfl::clock12(r.key) + (dir > 0 ? "  Puts sold " : "  Calls sold ") + num(r.s) + (std::isfinite(r.ps) ? " at " + rfl::kText(r.ps) : std::string()) + "  Unwound " + num(r.u) + (dir > 0 ? "  Calls bought " : "  Puts bought ") + num(r.cb) + (dir > 0 ? "  Bullish: " : "  Bearish: ") + xText(r.x()) + " (2.0x)" + (dir > 0 ? "  v bearish: " : "  v bullish: ") + xText(r.side()) + " (1.2x)"; }

// ---- the picture
static const unsigned C_AVG = 0x00F97316, C_PART[2][3] = { { 0x0015803D, 0x0022C55E, 0x00BBF7D0 }, { 0x00B91C1C, 0x00F87171, 0x00FEE2E2 } };   // 13:43 CT "the bottom should be the darkest representing puts sold at put support"
struct Bar { int i = 0; Row r; };
struct Head { std::string note, hover; int dir = 1; };                            // note: why there is nothing / what is wrong
struct View { int l = 0, t = 0, r = 0, b = 0, bw = 6, textH = 14, headH = 20; std::function<double(int)> X; std::function<int(const std::string&, bool)> W; };
struct Prim { bool fill = false; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string text; bool bold = false; };
struct Axis { double lo = 0, hi = 100, fl = 0, fh = 0; };              // fl / fh: the same per contract of the highest bar (scale() asks before the draw)

inline std::vector<Prim> layout(const std::vector<Bar>& B, const Head& H, const std::string& mkt, const View& v, Axis* ax = nullptr)
{
    std::vector<Prim> P; if (v.r - v.l < 60 || v.b - v.t < 50 || !v.X || !v.W) return P;
    auto fill = [&](int x0, int y0, int x1, int y1, unsigned c) { Prim p; p.fill = true; p.x0 = std::max(v.l, std::min(x0, x1)); p.x1 = std::min(v.r, std::max(x0, x1)); p.y0 = std::max(v.t, std::min(y0, y1)); p.y1 = std::min(v.b, std::max(y0, y1)); p.col = c; if (p.x1 >= p.x0 && p.y1 >= p.y0) P.push_back(p); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool b) { const int w = v.W(s, b); if (s.empty() || x < v.l || x + w > v.r || y < v.t || y + v.textH > v.b) return false; Prim p; p.x0 = x; p.y0 = y; p.x1 = x + w; p.y1 = y + v.textH; p.col = c; p.text = s; p.bold = b; P.push_back(p); return true; };
    // the line on top: the legend (what is wrong after it); the candle under the mouse at the right, in place of the legend when both do not fit
    const unsigned* const col = C_PART[H.dir > 0 ? 0 : 1]; const int hy = v.t + 3, sq = std::max(6, v.textH - 4); int x = v.l + 6, right = v.r - 6; std::string h = H.hover;
    if (!h.empty()) { while (!h.empty() && v.W(h, false) > v.r - v.l - 12) { const size_t q = h.rfind("  "); h = q == std::string::npos ? std::string() : h.substr(0, q); } const int w = v.W(h, false); if (text(right - w, hy, h, rfl::C_WHITE, false)) right -= w + 14; }
    auto item = [&](const char* s, unsigned c, bool dash) { const int bw = dash ? 24 : sq; if (x + bw + 5 + v.W(s, false) > right) return false;
        if (dash) for (int q = 0; q < 3; ++q) fill(x + q * 9, hy + v.textH / 2, x + q * 9 + 5, hy + v.textH / 2, c); else fill(x, hy + (v.textH - sq) / 2, x + sq - 1, hy + (v.textH - sq) / 2 + sq - 1, c);
        x += bw + 5; text(x, hy, s, rfl::C_WHITE, false); x += v.W(s, false) + 16; return true; };
    const bool all = item(H.dir > 0 ? "Puts sold at PS" : "Calls sold at CR", col[0], false) && item(H.dir > 0 ? "Puts unwound" : "Calls unwound", col[1], false) && item(H.dir > 0 ? "Calls bought" : "Puts bought", col[2], false) && item("average", C_AVG, true); (void)all;
    int top = v.t + v.headH; if (!H.note.empty()) { std::string n = H.note; int y = hy, nx = x, room = right - x; if (v.W(n, true) > room) { y = hy + v.textH + 2; top += v.textH + 2; nx = v.l + 6; room = v.r - nx - 6; } while (!n.empty() && v.W(n, true) > room) { const size_t q = n.rfind(' '); n = q == std::string::npos ? std::string() : n.substr(0, q); } text(nx, y, n, rfl::C_WHITE, true); }
    // the bars: room over the highest one for its two numbers
    const int y0 = v.b - 2, above = std::min(2 * v.textH + 3, std::max(0, (y0 - top) / 2)), full = std::max(8, y0 - top - above); double mx = 0; for (const Bar& b : B) mx = std::max(mx, b.r.bull());
    if (!(mx >= 1)) mx = 1;
    if (ax) { const double per = mx / full; ax->lo = -(v.b - y0) * per; ax->hi = (y0 - v.t) * per; ax->fl = -(double)(v.b - y0) / full; ax->fh = (double)(y0 - v.t) / full; }
    fill(v.l, y0, v.r, y0, rfl::C_LINE);
    const int hw = std::min((int)std::lround(v.bw * 0.38), std::max(0, (v.bw - 2) / 2)); struct Top { int x, y; size_t j; }; std::vector<Top> T; std::vector<Prim> avg;
    auto hOf = [&](double q) { return (int)std::lround(q / mx * full); };
    for (size_t j = 0; j < B.size(); ++j) { const Row& r = B[j].r; const int c = (int)std::lround(v.X(B[j].i)); if (c - hw < v.l || c + hw > v.r) continue;
        double run = 0; int y = y0; const double q[3] = { r.s, r.u, r.cb }; 
        for (int i = 0; i < 3; ++i) { run += q[i]; const int yn = y0 - hOf(run); if (yn < y) { fill(c - hw, yn, c + hw, y - 1, col[i]); y = yn; } }                          // each edge from the running sum: the pieces add up to the bar
        T.push_back(Top{ c, y, j });
        if (std::isfinite(r.avg)) { const int ya = y0 - std::min(hOf(r.avg), full), da = std::max(0, (int)std::lround(v.bw * 0.3)); Prim p; p.fill = true; p.x0 = std::max(v.l, c - da); p.x1 = std::min(v.r, c + da); p.y0 = p.y1 = ya; p.col = C_AVG; avg.push_back(p); } }
    for (const Prim& p : avg) P.push_back(p);
    // the numbers: the biggest first, over every bar they span, none on another
    struct Box { int x0, y0, x1, y1; }; std::vector<Box> used; std::vector<size_t> o; for (size_t i = 0; i < T.size(); ++i) if (big(B[T[i].j].r, mkt)) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [&](size_t a, size_t b) { return B[T[a].j].r.bull() > B[T[b].j].r.bull(); });
    for (size_t i : o) { const Row& r = B[T[i].j].r; const std::string s = num(r.bull()), q = xText(r.x()); const int ws = v.W(s, false), wq = v.W(q, true), w = std::max(ws, wq), a = std::max(v.l, std::min(T[i].x - w / 2, v.r - w)); int y = T[i].y;
        for (const Top& t : T) if (t.x + hw >= a - 1 && t.x - hw <= a + w + 1) y = std::min(y, t.y);
        const int yn = y - v.textH - 1, yq = yn - v.textH; const Box b{ a, yq, a + w, yn + v.textH }; if (yq < top - 1) continue;
        bool free = true; for (const Box& u : used) if (b.x0 < u.x1 + 2 && u.x0 < b.x1 + 2 && b.y0 < u.y1 && u.y0 < b.y1) { free = false; break; } if (!free) continue;
        used.push_back(b); text(a + (w - ws) / 2, yn, s, rfl::C_WHITE, false); text(a + (w - wq) / 2, yq, q, r.side() >= SIDE_X ? (H.dir > 0 ? rfl::C_GREEN : rfl::C_RED) : rfl::C_WHITE, true); }
    return P;
}

} // namespace bop
