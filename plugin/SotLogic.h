// SotLogic.h 1.3.0 (2026-12-18 09:18 CT Momentum 30 instead of 40); 1.2.1 (2026-12-14; 1.2.1 20:44 CT Momentum 80 removed, Momentum 40 grey again (1 px); 1.2.0 19:20-19:23 CT Momentum 40 green + Momentum 80 red, both 1 px; 1.1.0 11:49-11:53 CT Momentum 40 with 3-period smoothing, a dark grey line; 1.0.2 2026-12-13 13:02 CT "remove the ratios on top of the sot bars") - SDK-free engine of lsSOT "SOT" (shortening of thrust).
// Rassul 2026-12-13 04:43 CT "create an indicator called sot . it is the combination of 2 existing indicators" (his RTL custom indicators
// sot_Lows_wave and sot_highs_wave), 04:50 "i updated sot lows wave to be consistent with sot highs wave to use upto 3 waves", 04:55 "just
// build me the indicator".
//
// HIS TWO RTL FORMULAS (read from his IRT database 2026-12-13 04:51 CT), combined in one pane:
//   sot_highs_wave  ( Ups#1==0 and REF(HI,Ups#1) > SMAX( REF(HI,Ups#2), REF(HI,Ups#3) ) ) ? REF(HI,Ups#1) - SMAX(...) : 0
//   sot_Lows_wave   ( Dns#1==0 and REF(LO,Dns#1) < SMIN( REF(LO,Dns#2), REF(LO,Dns#3) ) ) ? REF(LO,Dns#1) - SMIN(...) : 0
//   Ups#k / Dns#k = bars since the k-th most recent up / down pivot of the ZigZag Oscillator signals zzo_uppivot_dynamic_HL_bar3 /
//   ZZO_Dnpivot_dynamic_HLBar3 (3-bar High / Low ZigZag, dynamic). So: on a pivot candle, the value is how far its high went ABOVE the
//   higher of the 2 pivot highs before it (up bar), or how far its low went BELOW the lower of the 2 pivot lows before it (down bar,
//   negative); 0 on every other candle. Shrinking bars on one side = the thrust is shortening.
// THE ZIGZAG: the same 3-bar High / Low ZigZag as Price Wave and lsMFI (a leg turns when a candle takes out the 3 candles before it;
//   pivot-for-pivot equal to swd::pivots / swc waves, t_sot). DYNAMIC as his ZZO: the running extreme of the leg still forming is a
//   pivot too - its bar moves (repaints) while the leg extends, as on his chart.
// ADDED (his standing IRT rules): the ratio of each thrust to the previous thrust of the same side above / below its bar ("0.6x" = this
//   push went 0.6 times as far = shortening), and the info box right of the last candle for the candle under the mouse (the latest thrust
//   at or before it): side, time, size in points and ticks, the ratio. (1.0.2, 13:02 "remove the ratios on top of the sot bars": the labels
//   are gone; the ratio stays in the status file and decides the box's Shortening / Lengthening line.)
// (review 2026-12-13, before delivery) prices to the tick's decimals (IRT hands the tick as a float: 0.01 -> 0.0099999998); a ratio label that
//   does not fit above / below its bar goes beside it; the box has no title row and repeats nothing the bars show (his pane-read rules):
//   line 1 = the thrust, line 2 = the conclusion (shortening / lengthening / the first of the session); the ratio compares within the
//   session (17:00 CT start); "0.05x" / "12x" formats.
// (1.1.0, Rassul 2026-12-14 11:49 CT "also for the sot indicator add a momentum 40 period on it also in darkgray . show mockup", 11:53 "use 3
//   period smoothing", 11:53 "build" - sot-mom-mockup.html v3, option A) MOMENTUM 40: the close minus the close 40 candles back (his
//   Momentum indicator's formula, interval 40), averaged over the last 3 candles (simple); a dark grey line on its OWN scale (+-the biggest
//   |value| on the visible candles fills the pane, a 4 px margin) that shares the SOT zero line; drawn under the bars; its value at the last
//   visible candle as a small dark grey label left of that candle (never on the box). The pane's axis stays the SOT points (scale()).
// (1.2.0, Rassul 2026-12-14 19:20 CT "also add 80 period momentum in red and turn the existing 40 momentum green .. show mockup", 19:22 "can
//   you make bot lines thinner", 19:23 "build" - sot-mom-mockup-v5.html) Momentum 40 turns GREEN and MOMENTUM 80 (the close minus the close 80
//   candles back, the same 3-candle simple average) is added in RED; both lines 1 px, under the bars, on ONE momentum scale (the biggest
//   |value| of either line on the visible candles fills the pane) so they compare; each line's value as a label in its colour left of the
//   last visible candle, placed where it touches no bar, no line, the box or the other label.
// (1.2.1, Rassul 2026-12-14 20:44 CT "on the sot indicator, get rid of the 80 period and go back to having 40 period in gray") the host no
//   longer computes or passes Momentum 80 (the engine still accepts a second line; unused); Momentum 40 is dark grey again, kept 1 px (his
//   19:22 "thinner").
#pragma once
#include <algorithm>
#include <cmath>
#include <climits>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace sot {

static const char* const VERSION = "1.4.0";   // 1.4.0 (Rassul 2026-12-27 05:38 CT "update the momentum to be [g]reen when above 0 and red to be below 0 in the sot pane"): the Momentum line and its number are green over the zero line, red under it (cut where it crosses); 1.3.1 (Rassul 2026-12-23 08:18 CT "the sot dn needs to be compared with a consecutive sot dn"): the box says shortening / lengthening only when the thrust just before was on the same side; 1.3.0 (2026-12-18 09:18 CT "update the momentum to be 30 period instead of 40 period"): Momentum 30 (3-candle smoothing, grey, 1 px)
// was static const char* const VERSION = "1.2.1";   // 1.2.1 (2026-12-14 20:44 CT "get rid of the 80 period and go back to having 40 period in gray")
// was VERSION = "1.2.0";   // 1.2.0 (2026-12-14 19:20-19:23 CT "add 80 period momentum in red and turn the existing 40 momentum green", "make bot lines thinner", "build")
// was VERSION = "1.1.0";   // 1.1.0 (2026-12-14 11:49-11:53 CT "add a momentum 40 period on it also in darkgray", "use 3 period smoothing", "build"): Momentum 40 (3-period simple smoothing), a dark grey line on its own scale sharing the zero line
// was VERSION = "1.0.2";   // 1.0.2 (2026-12-13 13:02 CT Rassul "remove the ratios on top of the sot bars"): the ratio labels above / below the bars are gone (the bars and the box stay)
// was VERSION = "1.0.1";   // 1.0.1 (2026-12-13 12:50 CT Rassul "also for the sot line create a subtle gray 0 line"): a 1 px dark grey zero line across the pane, under the bars
// was VERSION = "1.0.0";
static const int ZZ = 3;                 // the 3-bar High / Low ZigZag
static const double AXIS_PAD = 1.25;     // the pane's value axis = +-1.25 x the biggest visible thrust (headroom; the ratio labels it made room for went in 1.0.2); bars use the same scale
static const unsigned C_UPB = 0x003D8BFF, C_DNB = 0x00E04848;   // his RTL: Up blue, Dn red (IRT COLOR = 0x00RRGGBB)
static const unsigned C_TXT = 0x00FFFFFF, C_LABEL = 0x0094A3B8, C_BOXBG = 0x000D0D0D, C_BOXLN = 0x00888888;
static const unsigned C_ZERO = 0x00404040;   // (1.0.1) the subtle grey zero line
static const unsigned C_MOM = 0x00808080;    // (1.2.1) Momentum 40: dark grey again (1.2.0: green 0x0026C35A)
static const unsigned C_MOMUP = 0x0022C55E, C_MOMDN = 0x00EF4444;   // (1.4.0) over / under zero; exactly on it = C_MOM
static const unsigned C_MOM80 = 0x00E04848;  // (1.2.0) Momentum 80: red - (1.2.1) not drawn: the host passes no Momentum 80
static const int MOM_N = 30, MOM_SMOOTH = 3, MOM_W = 1;   // (1.3.0, Rassul 2026-12-18 09:18 CT "update the momentum to be 30 period instead of 40 period") interval 30 (1.1.0 - 1.2.1: 40), a 3-candle simple average; (1.2.0) 1 px lines (were 2 px)
static const int MOM80_N = 80;               // (1.2.0) the second line's interval

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0; };      // t = the candle's END in Central time, seconds (for the box text)
struct Piv { int bar = 0, side = 0; double px = 0; bool live = false; long long t = 0; };   // t = its candle's time (the session) // side +1 = a pivot high, -1 = a pivot low; live = the forming leg's extreme
struct Th { int bar = -1, side = 0; double pts = 0, ref = 0, px = 0, prev = 0; bool live = false, cons = false; };   // (1.3.1) cons = the thrust just before it (either side, this session) was on the same side; pts signed (+ up, - down); ref = the
                                                                                                        // pivot it went beyond; prev = the previous same-side |pts| (0 = none)

inline bool fin(double x) { return std::isfinite(x); }

// the 3-bar High / Low ZigZag pivots (= swd::pivots), and with live = true the running extreme of the leg still forming
inline std::vector<Piv> pivots(const std::vector<Bar>& B, bool live = true) {
    std::vector<Piv> P; const int n = (int)B.size(); if (n < 2) return P;
    int d = B[1].h >= B[0].h ? 1 : -1, ext = 0;
    for (int j = 1; j < n; ++j) {
        if (d > 0) {
            if (B[j].h > B[ext].h) ext = j;
            else if (j >= ZZ && j != ext) { double m = B[j - 1].l; for (int q = 2; q <= ZZ; ++q) m = std::min(m, B[j - q].l);
                if (B[j].l < m) { Piv p; p.bar = ext; p.side = 1; p.px = B[ext].h; p.t = B[ext].t; P.push_back(p); ext = j; d = -1; } }
        } else {
            if (B[j].l < B[ext].l) ext = j;
            else if (j >= ZZ && j != ext) { double m = B[j - 1].h; for (int q = 2; q <= ZZ; ++q) m = std::max(m, B[j - q].h);
                if (B[j].h > m) { Piv p; p.bar = ext; p.side = -1; p.px = B[ext].l; p.t = B[ext].t; P.push_back(p); ext = j; d = 1; } }
        }
    }
    if (live) { Piv p; p.bar = ext; p.side = d; p.px = d > 0 ? B[ext].h : B[ext].l; p.live = true; p.t = B[ext].t; P.push_back(p); }
    return P;
}

// the futures session a time belongs to (17:00 CT start): the ratio only compares thrusts of one session
inline long long sessionOf(long long t) { const long long s = t + 7 * 3600; return s >= 0 ? s / 86400 : (s - 86399) / 86400; }
// his formulas on the pivots: a pivot beyond BOTH of the 2 same-side pivots before it -> a thrust on its candle
inline std::vector<Th> thrusts(const std::vector<Piv>& P) {
    std::vector<Th> T; std::vector<double> hi, lo; double lastUp = 0, lastDn = 0; long long sesUp = -1, sesDn = -1;
    for (const Piv& p : P) {
        std::vector<double>& S = p.side > 0 ? hi : lo;
        if (S.size() >= 2) {
            const double a = S[S.size() - 1], b = S[S.size() - 2];
            const double ref = p.side > 0 ? std::max(a, b) : std::min(a, b);
            if (p.side > 0 ? p.px > ref : p.px < ref) {
                Th t; t.bar = p.bar; t.side = p.side; t.px = p.px; t.ref = ref; t.pts = p.px - ref; t.live = p.live;
                double& last = p.side > 0 ? lastUp : lastDn; long long& ses = p.side > 0 ? sesUp : sesDn; const long long ss = sessionOf(p.t);
                t.prev = ss == ses ? last : 0.0; t.cons = t.prev > 0 && !T.empty() && T.back().side == p.side; last = std::fabs(t.pts); ses = ss; T.push_back(t);
            }
        }
        S.push_back(p.px);
    }
    return T;
}

// the value of every candle (0 = none), as his two RTL indicators added together
inline std::vector<double> values(int n, const std::vector<Th>& T) {
    std::vector<double> v((size_t)std::max(0, n), 0.0);
    for (const Th& t : T) if (t.bar >= 0 && t.bar < n) v[(size_t)t.bar] = t.pts;
    return v;
}

// the biggest |thrust| on candles a..b (engine indexes) - the pane's scale
inline double maxIn(const std::vector<Th>& T, int a, int b) { double m = 0; for (const Th& t : T) if (t.bar >= a && t.bar <= b) m = std::max(m, std::fabs(t.pts)); return m; }
inline double ratio(const Th& t) { return t.prev > 0 ? std::fabs(t.pts) / t.prev : 0.0; }
inline std::string fmtX(double r) { char b[32]; if (r < 0.1) std::snprintf(b, sizeof b, "%.2fx", r); else if (r >= 10) std::snprintf(b, sizeof b, "%.0fx", r); else std::snprintf(b, sizeof b, "%.1fx", r); return b; }
inline std::string clock12(long long t) {   // the candle's end, Central, "10:24 AM"
    long long s = ((t % 86400) + 86400) % 86400; int h = (int)(s / 3600), m = (int)(s % 3600 / 60);
    const char* ap = h < 12 ? "AM" : "PM"; h %= 12; if (h == 0) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, ap); return b;
}
// the tick's decimals; IRT hands the tick as a float (0.01 -> 0.0099999998, 0.0005 -> 0.00050000002): a tolerance of 1e-5 of a unit
inline int decimalsFor(double tick) { int d = 0; double x = tick; while (d < 7 && std::fabs(x - std::round(x)) > 1e-5) { x *= 10; ++d; } return d; }
// the tick snapped to its decimals (0.0099999998 -> 0.01)
inline double cleanTick(double tick) { if (!(tick > 0) || !fin(tick)) return 0; const int d = decimalsFor(tick); const double k = std::pow(10.0, d); return std::round(tick * k) / k; }
inline std::string fmtPts(double v, double tick) { char b[48]; std::snprintf(b, sizeof b, "%.*f", decimalsFor(tick > 0 ? tick : 0.01), v); return b; }

// (1.1.0) Momentum: the close minus the close n candles back, averaged over the last sm candles (simple); NaN until defined (n + sm - 1 candles)
inline double momentumAt(const std::vector<Bar>& B, int i, int n = MOM_N, int sm = MOM_SMOOTH) {   // candle i's value (NaN if not defined)
    if (n < 1 || sm < 1 || i < n + sm - 1 || i >= (int)B.size()) return std::nan("");
    double s = 0;
    for (int k = 0; k < sm; ++k) { const double a = B[(size_t)(i - k)].c, b = B[(size_t)(i - k - n)].c;
        if (!fin(a) || !fin(b) || !(a > 0) || !(b > 0)) return std::nan("");   // (review) a broken (0) close is no value, not a full-price spike
        s += a - b; }
    return s / sm;
}
inline std::vector<double> momentum(const std::vector<Bar>& B, int n = MOM_N, int sm = MOM_SMOOTH) {
    const int N = (int)B.size(); std::vector<double> out((size_t)std::max(0, N), std::nan(""));
    for (int i = 0; i < N; ++i) out[(size_t)i] = momentumAt(B, i, n, sm);
    return out;
}
// (review) to the tick's decimals; a value that rounds to zero shows "0.00" with no sign (never "+0.00" / "-0.00")
inline std::string fmtMom(double v, double tick) {
    const std::string a = fmtPts(std::fabs(v), tick); bool zero = true; for (char c : a) if (c >= '1' && c <= '9') zero = false;
    return zero ? a : std::string(v > 0 ? "+" : "-") + a;
}

// the info box rows for the candle under the mouse (pick < 0 = the latest): the latest thrust at or before it
// pick = -1: the latest; pick <= -2: a candle older than the candles kept (no thrust known there). Two lines, no title (his pane rules):
// the thrust, then the conclusion (1.0.2: the bars carry no ratio number any more; the box keeps its two lines)
inline std::vector<std::pair<std::string, unsigned> > boxRows(const std::vector<Bar>& B, const std::vector<Th>& T, int pick, double tick) {
    std::vector<std::pair<std::string, unsigned> > R;
    const Th* best = nullptr; if (pick >= -1) for (const Th& t : T) if (pick < 0 || t.bar <= pick) best = &t;
    if (!best) { R.push_back({ "No thrust yet", C_LABEL }); return R; }
    const Th& t = *best; const bool up = t.side > 0; const long ticks = tick > 0 ? std::lround(std::fabs(t.pts) / tick) : 0;
    const std::string when = (t.bar >= 0 && t.bar < (int)B.size()) ? clock12(B[(size_t)t.bar].t) : std::string();
    R.push_back({ std::string(up ? "Up thrust " : "Down thrust ") + when + (t.live ? " (forming)" : "") + ": " + (up ? "+" : "-") + fmtPts(std::fabs(t.pts), tick) +
                  " (" + std::to_string(ticks) + " ticks) past " + fmtPts(t.ref, tick), up ? C_UPB : C_DNB });
    if (t.prev > 0 && !t.cons) R.push_back({ std::string("First ") + (up ? "up" : "down") + " thrust after " + (up ? "a down" : "an up") + " thrust", C_LABEL });   // (1.3.1)
    else if (t.prev > 0) { const bool sh = ratio(t) < 1.0; R.push_back({ std::string(sh ? "Shortening: less than the last " : "Lengthening: further than the last ") + (up ? "up" : "down") + " thrust", sh ? C_TXT : C_LABEL }); }
    else R.push_back({ std::string("First ") + (up ? "up" : "down") + " thrust of the session", C_LABEL });
    return R;
}

// ---- layout: the pane ----
struct View { int l = 0, t = 0, r = 800, b = 100, first = 0, last = -1, bw = 6, textH = 11, readX = -1; std::function<double(int)> X; std::function<int(const std::string&)> textW; };
struct Prim { int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string text; bool fill = false, bold = false, line = false; int w = 1; };   // (1.1.0) line = a segment (x0,y0)-(x1,y1), w px

// bars from the zero line (middle of the pane): up blue above, down red below (1.0.2: no ratio labels on them); the box right of the last candle (or at the left edge when the last candle is off screen)
inline std::vector<Prim> layout(const std::vector<Bar>& B, const std::vector<Th>& T, const View& v, int pick, double tick, const std::vector<double>* mom = nullptr,
                                const std::vector<double>* mom80 = nullptr) {   // (1.2.0) mom80 = Momentum 80 (red)
    std::vector<Prim> P; const int n = (int)B.size(); if (n < 1 || v.r - v.l < 20 || v.b - v.t < 24 || !v.X) return P;
    const int a = std::max(0, v.first), z = std::min(n - 1, v.last);
    const double mx = maxIn(T, a, z);
    const int y0 = (v.t + v.b) / 2, half = std::max(4, (int)std::lround((v.b - v.t) / 2.0 / AXIS_PAD));   // = IRT's axis (scale(): +-AXIS_PAD x mx)
    const int hw = std::max(1, (int)std::lround(v.bw * 0.35));
    { Prim z; z.fill = true; z.x0 = v.l; z.x1 = v.r; z.y0 = y0; z.y1 = y0; z.col = C_ZERO; P.push_back(z); }   // (1.0.1) the zero line, first = under the bars
    // (1.1.0) Momentum on its own scale (the biggest |value| on the visible candles fills the pane less 4 px), sharing the zero line; under the bars.
    // (1.2.0) two lines, Momentum 80 red and Momentum 40 green, on ONE scale (the biggest |value| of either); 80 drawn first, 40 over it
    struct MomL { const std::vector<double>* m; unsigned col; int n; int last = -1; double val = 0; int y = 0; };
    MomL ML[2] = { { mom80, C_MOM80, MOM80_N }, { mom, C_MOM, MOM_N } };
    double momMax = 0;
    const int halfM = std::max(4, (v.b - v.t) / 2 - 4);
    for (const MomL& L : ML) if (L.m && (int)L.m->size() == n)
        for (int i = a; i <= z; ++i) { const double x = (*L.m)[(size_t)i]; if (fin(x)) momMax = std::max(momMax, std::fabs(x)); }
    if (momMax > 0) for (MomL& L : ML) {
        if (!L.m || (int)L.m->size() != n) continue;
        auto my = [&](double x) { return y0 - (int)std::lround(x / momMax * halfM); };
        // (review) one point per candle; candles that fall in the same pixel column (zoomed out) become one vertical stroke from the end nearer
        // the line's previous point to the other: at most 2 segments per pixel column however many candles it holds
        int px = 0, py = 0; bool have = false;
        const bool sign = L.m == mom;   // (1.4.0) this line by the side of zero it is on; a stroke that crosses zero is cut there
        auto put = [&](int xa, int ya, int xb, int yb) { if (xa == xb && ya == yb) return; const int lo = std::min(ya, yb), hi = std::max(ya, yb); Prim sg; sg.line = true; sg.x0 = xa; sg.y0 = ya; sg.x1 = xb; sg.y1 = yb; sg.col = !sign ? L.col : lo < y0 ? C_MOMUP : hi > y0 ? C_MOMDN : C_MOM; sg.w = MOM_W; P.push_back(sg); };
        auto seg = [&](int x1, int y1) { if (have && (x1 != px || y1 != py)) {
                if (sign && ((py < y0 && y1 > y0) || (py > y0 && y1 < y0))) { const int xm = px + (int)std::lround((double)(y0 - py) * (x1 - px) / (y1 - py)); put(px, py, xm, y0); put(xm, y0, x1, y1); }
                else put(px, py, x1, y1); }
            px = x1; py = y1; have = true; };
        int colX = INT_MIN, cMin = 0, cMax = 0;
        auto flush = [&]() { if (colX == INT_MIN) return;
            if (have && std::abs(py - cMax) < std::abs(py - cMin)) { seg(colX, cMax); seg(colX, cMin); } else { seg(colX, cMin); seg(colX, cMax); }
            colX = INT_MIN; };
        for (int i = a; i <= z; ++i) { const double x = (*L.m)[(size_t)i];
            if (!fin(x)) { flush(); have = false; continue; }
            const int cx = (int)std::lround(v.X(i)), cy = my(x);
            if (cx != colX) { flush(); colX = cx; cMin = cMax = cy; }
            else { cMin = std::min(cMin, cy); cMax = std::max(cMax, cy); }
            L.last = i; L.val = x; L.y = cy; }
        flush();
    }
    if (mx > 0) for (const Th& t : T) {
        if (t.bar < a || t.bar > z) continue;
        const int x = (int)std::lround(v.X(t.bar)); const int h = std::max(1, (int)std::lround(std::fabs(t.pts) / mx * half));
        Prim f; f.fill = true; f.x0 = x - hw; f.x1 = x + hw; f.col = t.side > 0 ? C_UPB : C_DNB;
        if (t.side > 0) { f.y0 = y0 - h; f.y1 = y0; } else { f.y0 = y0; f.y1 = y0 + h; }
        P.push_back(f);
        // (1.0.2, Rassul 13:02 "remove the ratios on top of the sot bars") no ratio label
    }
    // the info box
    const std::vector<std::pair<std::string, unsigned> > R = boxRows(B, T, pick, tick);
    int w = 0; for (const auto& r : R) w = std::max(w, v.textW ? v.textW(r.first) : (int)r.first.size() * 6);
    const int bw = w + 8, bh = (int)R.size() * (v.textH + 2) + 6;
    int bx = v.readX >= 0 ? v.readX : v.l + 4; if (bx + bw > v.r - 2) bx = std::max(v.l + 2, v.r - 2 - bw);
    const int by = v.t + 4;
    if (bh <= v.b - v.t - 4) {
        Prim bg; bg.fill = true; bg.x0 = bx; bg.y0 = by; bg.x1 = bx + bw; bg.y1 = by + bh; bg.col = C_BOXBG; P.push_back(bg);
        const int E4[4][4] = { { bx, by, bx + bw, by }, { bx, by + bh, bx + bw, by + bh }, { bx, by, bx, by + bh }, { bx + bw, by, bx + bw, by + bh } };
        for (const auto& e : E4) { Prim ln; ln.fill = true; ln.x0 = e[0]; ln.y0 = e[1]; ln.x1 = e[2]; ln.y1 = e[3]; ln.col = C_BOXLN; P.push_back(ln); }
        int yy = by + 4;
        for (size_t i = 0; i < R.size(); ++i) { Prim tx; tx.text = R[i].first; tx.col = R[i].second; tx.bold = false; tx.x0 = bx + 4; tx.x1 = bx + 4 + (v.textW ? v.textW(R[i].first) : 0); tx.y0 = yy; tx.y1 = yy + v.textH; P.push_back(tx); yy += v.textH + 2; }
    }
    // (1.1.0) Momentum's value at the last visible candle, left of it. (review) placed where it touches nothing: no SOT bar, no Momentum
    // segment, not the box - tried above the line over the label's width, below it, the top / bottom edge of the pane, then the left corners.
    // (1.2.0) one label per line in its colour (Momentum 40 first), each also clear of the other label
    for (int li = 1; li >= 0; --li) { const MomL& L = ML[li]; if (L.last < 0) continue;
        Prim lb; lb.text = "Mom " + std::to_string(L.n) + " (" + std::to_string(MOM_SMOOTH) + ") " + fmtMom(L.val, tick); lb.col = L.m != mom ? L.col : L.val > 0 ? C_MOMUP : L.val < 0 ? C_MOMDN : C_MOM; lb.bold = false;
        const int tw = v.textW ? v.textW(lb.text) : (int)lb.text.size() * 6, th = v.textH, lx = (int)std::lround(v.X(L.last));
        auto clear = [&](int x0, int y0) {
            const int x1 = x0 + tw, y1 = y0 + th;
            if (x0 < v.l + 1 || x1 > v.r - 1 || y0 < v.t + 1 || y1 > v.b - 1) return false;
            for (const Prim& q : P) {
                if (q.fill && (q.col == C_UPB || q.col == C_DNB || q.col == C_BOXBG)) { if (x0 <= q.x1 + 1 && x1 >= q.x0 - 1 && y0 <= q.y1 + 1 && y1 >= q.y0 - 1) return false; }
                else if (!q.fill && !q.line && q.text.compare(0, 4, "Mom ") == 0) { if (x0 <= q.x1 + 2 && x1 >= q.x0 - 2 && y0 <= q.y1 + 1 && y1 >= q.y0 - 1) return false; }   // (1.2.0) the other label
                else if (q.line) {   // the segment's y over the label's x-range, with a 2 px margin
                    const int sx0 = std::min(q.x0, q.x1), sx1 = std::max(q.x0, q.x1); const int ox0 = std::max(sx0, x0 - 2), ox1 = std::min(sx1, x1 + 2); if (ox0 > ox1) continue;
                    double ya, yb; if (q.x1 == q.x0) { ya = q.y0; yb = q.y1; }
                    else { const double k = (double)(q.y1 - q.y0) / (q.x1 - q.x0); ya = q.y0 + k * (ox0 - q.x0); yb = q.y0 + k * (ox1 - q.x0); }
                    const double lo = std::min(ya, yb) - 2, hi = std::max(ya, yb) + 2; if (hi >= y0 && lo <= y1) return false; } }
            return true; };
        int lineTop = L.y, lineBot = L.y;   // both lines' extent under the label's x-range at its anchor
        const int ax0 = std::max(v.l + 2, lx - 3 - tw), ax1 = ax0 + tw;
        for (const Prim& q : P) if (q.line && std::max(q.x0, q.x1) >= ax0 && std::min(q.x0, q.x1) <= ax1) { lineTop = std::min(lineTop, std::min(q.y0, q.y1)); lineBot = std::max(lineBot, std::max(q.y0, q.y1)); }
        // (1.2.0 review) the spots near the last candle first, then the same rows one and two label-widths further left (beside the other
        // label), and only then the pane's left corners - so a crowded edge moves the label sideways, not to the far left
        const int ys[8] = { lineTop - th - 4, lineBot + 4, L.val >= 0 ? v.b - 2 - th : v.t + 2, L.val >= 0 ? v.t + 2 : v.b - 2 - th,
                            lineTop - 2 * th - 6, lineBot + th + 6, L.val >= 0 ? v.b - 4 - 2 * th : v.t + 4 + th, L.val >= 0 ? v.t + 4 + th : v.b - 4 - 2 * th };
        std::vector<std::pair<int, int> > cand;
        for (int k = 0; k < 3; ++k) { const int cx = ax0 - k * (tw + 8); if (k && cx < v.l + 2) break; for (int y : ys) cand.push_back({ cx, y }); }
        const int corners[4][2] = { { v.l + 2, v.t + 2 }, { v.l + 2, v.b - 2 - th }, { v.l + 2, v.t + 4 + th }, { v.l + 2, v.b - 4 - 2 * th } };
        for (const auto& c : corners) cand.push_back({ c[0], c[1] });
        for (const auto& c : cand) if (clear(c.first, c.second)) { lb.x0 = c.first; lb.x1 = c.first + tw; lb.y0 = c.second; lb.y1 = c.second + th; P.push_back(lb); break; }
    }
    return P;
}

inline std::string statusText(const std::string& host, const std::string& mkt, const std::string& sym, int spb, const std::vector<Bar>& B, const std::vector<Piv>& P, const std::vector<Th>& T, double tick, const std::vector<double>* mom = nullptr,
                              const std::vector<double>* mom80 = nullptr) {
    std::string s = "VERSION," + host + "\nENGINE,SotLogic " + VERSION + "\nMARKET," + mkt + "\nSYMBOL," + sym + "\nSPB," + std::to_string(spb) +
        "\nBARS," + std::to_string(B.size()) + "\nPIVOTS," + std::to_string(P.size()) + "\nTHRUSTS," + std::to_string(T.size()) +
        "\nRULE,a 3-bar High / Low ZigZag pivot beyond both of the 2 same-side pivots before it (= his sot_highs_wave + sot_Lows_wave); dynamic last leg\n";
    if (mom) { double last = std::nan(""); for (size_t i = mom->size(); i-- > 0;) if (fin((*mom)[i])) { last = (*mom)[i]; break; }
        s += "MOM,close - close " + std::to_string(MOM_N) + " candles back, " + std::to_string(MOM_SMOOTH) + "-candle simple average, green over 0 / red under it," + (fin(last) ? fmtMom(last, tick) : std::string("not enough candles")) + "\n"; }
    if (mom80) { double last = std::nan(""); for (size_t i = mom80->size(); i-- > 0;) if (fin((*mom80)[i])) { last = (*mom80)[i]; break; }   // (1.2.0)
        s += "MOM80,close - close " + std::to_string(MOM80_N) + " candles back, " + std::to_string(MOM_SMOOTH) + "-candle simple average, red," + (fin(last) ? fmtMom(last, tick) : std::string("not enough candles")) + "\n"; }
    for (size_t i = T.size() > 10 ? T.size() - 10 : 0; i < T.size(); ++i) { const Th& t = T[i];
        s += "TH," + (t.bar >= 0 && t.bar < (int)B.size() ? clock12(B[(size_t)t.bar].t) : std::string("?")) + "," + (t.side > 0 ? "up" : "down") + "," + fmtPts(t.pts, tick) +
             ",beyond " + fmtPts(t.ref, tick) + "," + (t.prev > 0 ? fmtX(ratio(t)) : std::string("first")) + (t.live ? ",forming" : "") + "\n"; }
    return s;
}

}  // namespace sot
