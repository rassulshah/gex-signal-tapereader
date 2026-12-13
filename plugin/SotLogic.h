// SotLogic.h 1.0.0 (2026-12-13) - SDK-free engine of lsSOT "SOT" (shortening of thrust).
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
//   at or before it): side, time, size in points and ticks, the ratio.
// (review 2026-12-13, before delivery) prices to the tick's decimals (IRT hands the tick as a float: 0.01 -> 0.0099999998); a ratio label that
//   does not fit above / below its bar goes beside it; the box has no title row and repeats nothing the bars show (his pane-read rules):
//   line 1 = the thrust, line 2 = the conclusion (shortening / lengthening / the first of the session); the ratio compares within the
//   session (17:00 CT start); "0.05x" / "12x" formats.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace sot {

static const char* const VERSION = "1.0.1";   // 1.0.1 (2026-12-13 12:50 CT Rassul "also for the sot line create a subtle gray 0 line"): a 1 px dark grey zero line across the pane, under the bars
// was VERSION = "1.0.0";
static const int ZZ = 3;                 // the 3-bar High / Low ZigZag
static const double AXIS_PAD = 1.25;     // the pane's value axis = +-1.25 x the biggest visible thrust (room for the ratio labels); bars use the same scale
static const unsigned C_UPB = 0x003D8BFF, C_DNB = 0x00E04848;   // his RTL: Up blue, Dn red (IRT COLOR = 0x00RRGGBB)
static const unsigned C_TXT = 0x00FFFFFF, C_LABEL = 0x0094A3B8, C_BOXBG = 0x000D0D0D, C_BOXLN = 0x00888888;
static const unsigned C_ZERO = 0x00404040;   // (1.0.1) the subtle grey zero line

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0; };      // t = the candle's END in Central time, seconds (for the box text)
struct Piv { int bar = 0, side = 0; double px = 0; bool live = false; long long t = 0; };   // t = its candle's time (the session) // side +1 = a pivot high, -1 = a pivot low; live = the forming leg's extreme
struct Th { int bar = -1, side = 0; double pts = 0, ref = 0, px = 0, prev = 0; bool live = false; };   // pts signed (+ up, - down); ref = the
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
                t.prev = ss == ses ? last : 0.0; last = std::fabs(t.pts); ses = ss; T.push_back(t);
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

// the info box rows for the candle under the mouse (pick < 0 = the latest): the latest thrust at or before it
// pick = -1: the latest; pick <= -2: a candle older than the candles kept (no thrust known there). Two lines, no title (his pane rules):
// the thrust, then the conclusion - nothing the bars already show (the ratio number is on the bar)
inline std::vector<std::pair<std::string, unsigned> > boxRows(const std::vector<Bar>& B, const std::vector<Th>& T, int pick, double tick) {
    std::vector<std::pair<std::string, unsigned> > R;
    const Th* best = nullptr; if (pick >= -1) for (const Th& t : T) if (pick < 0 || t.bar <= pick) best = &t;
    if (!best) { R.push_back({ "No thrust yet", C_LABEL }); return R; }
    const Th& t = *best; const bool up = t.side > 0; const long ticks = tick > 0 ? std::lround(std::fabs(t.pts) / tick) : 0;
    const std::string when = (t.bar >= 0 && t.bar < (int)B.size()) ? clock12(B[(size_t)t.bar].t) : std::string();
    R.push_back({ std::string(up ? "Up thrust " : "Down thrust ") + when + (t.live ? " (forming)" : "") + ": " + (up ? "+" : "-") + fmtPts(std::fabs(t.pts), tick) +
                  " (" + std::to_string(ticks) + " ticks) past " + fmtPts(t.ref, tick), up ? C_UPB : C_DNB });
    if (t.prev > 0) { const bool sh = ratio(t) < 1.0; R.push_back({ std::string(sh ? "Shortening: less than the last " : "Lengthening: further than the last ") + (up ? "up" : "down") + " thrust", sh ? C_TXT : C_LABEL }); }
    else R.push_back({ std::string("First ") + (up ? "up" : "down") + " thrust of the session", C_LABEL });
    return R;
}

// ---- layout: the pane ----
struct View { int l = 0, t = 0, r = 800, b = 100, first = 0, last = -1, bw = 6, textH = 11, readX = -1; std::function<double(int)> X; std::function<int(const std::string&)> textW; };
struct Prim { int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string text; bool fill = false, bold = false; };

// bars from the zero line (middle of the pane): up blue above, down red below; the ratio vs the last same-side thrust above / below
// each bar when it fits; the box right of the last candle (or at the left edge when the last candle is off screen)
inline std::vector<Prim> layout(const std::vector<Bar>& B, const std::vector<Th>& T, const View& v, int pick, double tick) {
    std::vector<Prim> P; const int n = (int)B.size(); if (n < 1 || v.r - v.l < 20 || v.b - v.t < 24 || !v.X) return P;
    const int a = std::max(0, v.first), z = std::min(n - 1, v.last);
    const double mx = maxIn(T, a, z);
    const int y0 = (v.t + v.b) / 2, half = std::max(4, (int)std::lround((v.b - v.t) / 2.0 / AXIS_PAD));   // = IRT's axis (scale(): +-AXIS_PAD x mx)
    const int hw = std::max(1, (int)std::lround(v.bw * 0.35));
    { Prim z; z.fill = true; z.x0 = v.l; z.x1 = v.r; z.y0 = y0; z.y1 = y0; z.col = C_ZERO; P.push_back(z); }   // (1.0.1) the zero line, first = under the bars
    int lastLblR = -100000, lastLblRd = -100000;
    if (mx > 0) for (const Th& t : T) {
        if (t.bar < a || t.bar > z) continue;
        const int x = (int)std::lround(v.X(t.bar)); const int h = std::max(1, (int)std::lround(std::fabs(t.pts) / mx * half));
        Prim f; f.fill = true; f.x0 = x - hw; f.x1 = x + hw; f.col = t.side > 0 ? C_UPB : C_DNB;
        if (t.side > 0) { f.y0 = y0 - h; f.y1 = y0; } else { f.y0 = y0; f.y1 = y0 + h; }
        P.push_back(f);
        if (t.prev > 0 && v.textW) {
            const std::string s = fmtX(ratio(t)); const int w = v.textW(s), lx = x - w / 2;
            Prim L; L.text = s; L.col = C_TXT; L.x0 = lx; L.x1 = lx + w;
            if (t.side > 0) { L.y1 = f.y0 - 1; L.y0 = L.y1 - v.textH; } else { L.y0 = f.y1 + 1; L.y1 = L.y0 + v.textH; }
            if (L.y0 < v.t || L.y1 > v.b) {   // (review) no room above / below (the tallest bar in a short pane): beside the bar's end, toward the zero line
                L.x0 = f.x1 + 2; L.x1 = L.x0 + w;
                if (t.side > 0) { L.y0 = std::max(v.t, f.y0); L.y1 = L.y0 + v.textH; } else { L.y1 = std::min(v.b, f.y1); L.y0 = L.y1 - v.textH; }
            }
            int& lastR = t.side > 0 ? lastLblR : lastLblRd;   // (review) one tracker per side: an up label never blocks a down label
            if (L.x0 > lastR + 2 && L.x0 >= v.l && L.x1 <= v.r && L.y0 >= v.t && L.y1 <= v.b) { P.push_back(L); lastR = L.x1; }
        }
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
    return P;
}

inline std::string statusText(const std::string& host, const std::string& mkt, const std::string& sym, int spb, const std::vector<Bar>& B, const std::vector<Piv>& P, const std::vector<Th>& T, double tick) {
    std::string s = "VERSION," + host + "\nENGINE,SotLogic " + VERSION + "\nMARKET," + mkt + "\nSYMBOL," + sym + "\nSPB," + std::to_string(spb) +
        "\nBARS," + std::to_string(B.size()) + "\nPIVOTS," + std::to_string(P.size()) + "\nTHRUSTS," + std::to_string(T.size()) +
        "\nRULE,a 3-bar High / Low ZigZag pivot beyond both of the 2 same-side pivots before it (= his sot_highs_wave + sot_Lows_wave); dynamic last leg\n";
    for (size_t i = T.size() > 10 ? T.size() - 10 : 0; i < T.size(); ++i) { const Th& t = T[i];
        s += "TH," + (t.bar >= 0 && t.bar < (int)B.size() ? clock12(B[(size_t)t.bar].t) : std::string("?")) + "," + (t.side > 0 ? "up" : "down") + "," + fmtPts(t.pts, tick) +
             ",beyond " + fmtPts(t.ref, tick) + "," + (t.prev > 0 ? fmtX(ratio(t)) : std::string("first")) + (t.live ? ",forming" : "") + "\n"; }
    return s;
}

}  // namespace sot
