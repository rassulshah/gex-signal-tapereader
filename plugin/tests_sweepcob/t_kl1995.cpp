// t_kl1995.cpp - Price Wave 1.99.5 (Rassul 2026-12-15 15:40 CT "remove levels that are not in play", 15:42 "Within 1 ATR of price", 15:43 "go";
// key-levels-in-play mockup v1.0): the 3-hour key-level lines only on candles within 1 ATR(14) of the candle's high / low; labels only in play
// at the last candle. Data: his ES 3-hour chart Dec 1 - Dec 15 4 PM (ChartView export, bar END stamps).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <ctime>
#include <map>
#include <algorithm>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static long long civ(int y, int m, int d, int H, int Mi) { struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = H; t.tm_min = Mi; return (long long)timegm(&t); }
static swc::Engine load(long long upto) { swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); std::ifstream in("htf_es3h_1215.txt"); long long t; double o, h, l, c, v;
    while (in >> t >> o >> h >> l >> c >> v) { if (t > upto) break; swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); } return E; }
static swc::View view(const swc::Engine& T) { swc::View v; v.l = 0; v.t = 0; v.r = 1240; v.b = 900; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 12; v.htf = true; v.textH = 14;
    v.X = [](int j) { return 10.0 + j * 12 + 6; }; v.Y = [](double p) { return 10 + (7480 - p) / (7480 - 6900) * 880; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    v.lastX = (int)v.X((int)T.B.size() - 1) + 7; return v; }
static double pxOf(int y) { return 7480 - (y - 10) / 880.0 * (7480 - 6900); }
static bool klCol(unsigned c) { static const unsigned K[5] = { 0x009CA3AF, 0x00A78BFA, 0x00FBBF24, 0x00F97316, 0x003B82F6 };
    for (unsigned k : K) if (c == k || c == swc::klDim(k)) return true; return false; }
int main() {
    chk(std::string(swc::VERSION) == "1.99.7", "version 1.99.5"); chk(swc::KL_REACH_ATR == 1.0, "reach = 1 ATR");
    const swc::Engine E = load(civ(2026, 12, 15, 16, 0)); const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)T.B.size();
    chk(n == 86, "86 three-hour candles Dec 1 - Dec 15 4 PM");
    const swc::View v = view(T); const std::vector<swc::Prim> K = swc::keyLevelLayout(T, v, 0.25); const std::vector<double> at = swc::wilderAtr(T, 14);
    int segs = 0, bad = 0, ticks = 0, orphan = 0, pwhLate = 0, labs = 0;
    const int iDec14 = [&] { for (int i = 0; i < n; ++i) if (T.B[(size_t)i].t >= civ(2026, 12, 14, 20, 0)) return i; return n; }();
    for (const swc::Prim& p : K) {
        if (p.k == 1) { ++labs; std::printf("label %s\n", p.s.c_str()); continue; }
        if (p.k != 2 || !klCol(p.col)) continue;
        if (p.x0 == p.x1) { ++ticks; bool end = false; for (const swc::Prim& q : K) if (q.k == 2 && q.y0 == q.y1 && q.x1 == p.x0 && std::abs(q.y0 - (p.y0 + 4)) <= 0 && klCol(q.col)) end = true; if (!end) ++orphan; continue; }
        if (p.y0 != p.y1) continue; ++segs; const double lv = pxOf(p.y0);
        if (std::fabs(lv - 7368) < 1.5 && p.x0 >= (int)v.X(iDec14) - 6) ++pwhLate;
        // every candle under the segment (not the sweep candle) is within 1 ATR (+ the pixel rounding of the level) of the level
        for (int i = 0; i < n; ++i) { const double cx = v.X(i); if (cx - 6 < p.x0 || cx + 6 > p.x1) continue; const swc::Bar& b = T.B[(size_t)i];
            if (b.l <= lv + 0.7 && b.h >= lv - 0.7) continue;   // traded through it (the sweep candle)
            double a = i > 0 ? at[(size_t)i - 1] : 0; if (!(a > 0)) a = at[(size_t)i]; if (!(a > 0)) continue;
            const double d = lv > b.h ? lv - b.h : b.l - lv; if (d > a + 0.7) { ++bad; if (bad < 4) std::printf("  out of play: level %.1f candle %d d %.1f atr %.1f\n", lv, i, d, a); } } }
    std::printf("segments %d ticks %d labels %d\n", segs, ticks, labs);
    chk(segs >= 20, "key-level lines still drawn"); chk(bad == 0, "every candle under a line is within 1 ATR of it");
    chk(pwhLate == 0, "his circle: PWH 7368 not drawn from Dec 14 8 PM on (7 ATR above price)");
    chk(ticks >= 5 && orphan == 0, "sweep ticks kept, each at the end of its line");
    chk(labs == 0, "Dec 15 4 PM: ONH/AHI 7126 and LHI 7116 are 1.9 ATR above the candle: no label");
    {   // labels exist from a session's first RTH candle: Dec 8 2 PM (price around them) keeps ONH 7277.50 / ONL/ALO / PDL; Dec 14 2 PM drops PWH 7368 (6 ATR away)
        auto labs = [&](long long upto) { const swc::Engine Ex = load(upto); const swc::Engine Tx = swc::liveView(Ex, nullptr); const swc::View vx = view(Tx); std::string L;
            for (const swc::Prim& p : swc::keyLevelLayout(Tx, vx, 0.25)) if (p.k == 1) L += p.s + "|"; return L; };
        const std::string d8 = labs(civ(2026, 12, 8, 14, 0)), d14 = labs(civ(2026, 12, 14, 14, 0)), d14b = labs(civ(2026, 12, 14, 16, 0));
        std::printf("Dec 8 2 PM [%s] Dec 14 2 PM [%s] 4 PM [%s]\n", d8.c_str(), d14.c_str(), d14b.c_str());
        chk(d8.find("ONH 7277.50") != std::string::npos && d8.find("PDL 7209.50") != std::string::npos, "Dec 8 2 PM: the in-play levels labelled");
        chk(d14.find("PWH") == std::string::npos && d14b.find("PWH") == std::string::npos, "Dec 14: PWH 7368 not labelled (out of play)");
        chk(d14b.find("PWL 6990.50") != std::string::npos, "Dec 14 4 PM: PWL 6990.50 (in play) labelled"); }
    {   // klInPlay: no ATR yet = as before; a high level 1 ATR above the high = in play, 1 tick more = out
        swc::Engine Q; Q.htfMode = true; Q.setMarket("ES", 0.25, 10800); for (int i = 0; i < 20; ++i) { swc::Bar b; b.t = civ(2026, 12, 1, 2, 0) + i * 10800LL; b.o = 100; b.h = 110; b.l = 100; b.c = 105; b.v = 1; Q.addBar(b); }
        const std::vector<double> a = swc::wilderAtr(Q, 14); chk(std::fabs(a[18] - 10) < 1e-9, "ATR 10");
        chk(swc::klInPlay(Q, a, 3, 999, true), "first candles (no ATR): in play");
        chk(swc::klInPlay(Q, a, 19, 120, true) && !swc::klInPlay(Q, a, 19, 120.25, true), "high level: 1 ATR above the high in play, a tick more not");
        chk(swc::klInPlay(Q, a, 19, 90, false) && !swc::klInPlay(Q, a, 19, 89.75, false), "low level: 1 ATR below the low in play, a tick more not");
        chk(!swc::klInPlay(Q, a, 20, 100, true) && !swc::klInPlay(Q, a, -1, 100, true), "out of range candle: no"); }
    {   // (review S2) TWO-WAY coverage on a view where y = the price in ticks: every in-play candle of a level is under its line, every
        // out-of-play one is not; ATR(14) re-computed here, through the candle before (4 cut-off times, his ES 3-hour Dec 1 - 15)
        const long long cuts[] = { civ(2026, 12, 3, 14, 0), civ(2026, 12, 8, 14, 0), civ(2026, 12, 11, 20, 0), civ(2026, 12, 15, 16, 0) }; int cand = 0, bad = 0, multi = 0;
        static const char* const NM[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PDH", "PDL", "PWH", "PWL" };
        for (long long cut : cuts) { const swc::Engine E0 = load(cut); const swc::Engine Tc = swc::liveView(E0, nullptr); const int nc = (int)Tc.B.size();
            std::vector<double> A(nc, 0.0); { double s0 = 0, c0 = 0; for (int j = 0; j < nc; ++j) { const swc::Bar& b = Tc.B[(size_t)j]; double tr = b.h - b.l;
                if (j) tr = std::max(tr, std::max(std::fabs(b.h - Tc.B[(size_t)j - 1].c), std::fabs(b.l - Tc.B[(size_t)j - 1].c)));
                if (j < 14) { s0 += tr; if (j == 13) c0 = s0 / 14; } else c0 = (c0 * 13 + tr) / 14; A[(size_t)j] = j >= 13 ? c0 : 0; } }
            const int bw = 12; swc::View vc; vc.l = 0; vc.t = -100000000; vc.r = 100000; vc.b = 100000000; vc.first = 0; vc.last = nc - 1; vc.bw = bw; vc.htf = true;
            vc.X = [bw](int j) { return (double)(j * bw + bw / 2); }; vc.Y = [](double p) { return (double)std::lround(p * 4); }; vc.textW = [](const std::string& t) { return (int)t.size() * 7; };
            vc.lastX = (int)vc.X(nc - 1) + bw / 2 + 1;
            std::map<int, std::vector<std::pair<int, int> > > seg; for (const swc::Prim& p : swc::keyLevelLayout(Tc, vc, 0.25)) if (p.k == 2 && p.y0 == p.y1 && klCol(p.col)) seg[p.y0].push_back(std::make_pair(p.x0, p.x1));
            const long long om = Tc.openMin >= 0 ? (long long)Tc.openMin * 60 : 8 * 3600 + 1800;
            for (const auto& kv : Tc.L) { int a = -1, z = -1; for (int i = 0; i < nc; ++i) if (Tc.cls[(size_t)i].sess == kv.first) { if (a < 0) a = i; z = i; } if (a < 0) continue;
                for (const char* nm0 : NM) { const auto it = kv.second.find(nm0); if (it == kv.second.end() || !std::isfinite(it->second)) continue; const std::string nm = nm0; const double x = it->second;
                    const bool hi = nm.back() == 'H' || nm.back() == 'I'; const int fam = nm.compare(0, 2, "ON") == 0 ? 0 : nm.compare(0, 3, "Lon") == 0 ? 1 : nm.compare(0, 4, "Asia") == 0 ? 2 : 3; int s0 = a;
                    if (fam == 2) { s0 = -1; for (int i = a; i <= z; ++i) { const long long st = (Tc.B[(size_t)i].t - Tc.perSec) % 86400; if (st >= 7200 && st < 17 * 3600) { s0 = i; break; } } }
                    if (fam <= 1) { s0 = -1; for (int i = a; i <= z; ++i) { const long long en = Tc.B[(size_t)i].t % 86400; if (en > om && en < 17 * 3600) { s0 = i; break; } } }
                    if (s0 < 0) continue; int sw = -1; for (int i = s0; i <= z; ++i) if (hi ? Tc.B[(size_t)i].h > x + 0.0625 : Tc.B[(size_t)i].l < x - 0.0625) { sw = i; break; }
                    const int iz = sw >= 0 ? sw : z; const std::vector<std::pair<int, int> >& Sg = seg[(int)std::lround(x * 4)]; int runs = 0; bool prev = false;
                    for (int i = s0; i <= iz; ++i) { const double at = i ? A[(size_t)i - 1] : 0; const double d = hi ? x - Tc.B[(size_t)i].h : Tc.B[(size_t)i].l - x; const bool in = !(at > 0) || d <= at;
                        if (in && !prev) ++runs; prev = in; const int cx = (int)vc.X(i); bool cov = false; for (const auto& q : Sg) if (q.first <= cx - 1 && q.second >= cx) cov = true;
                        ++cand; if (in != cov) { ++bad; if (bad < 5) std::printf("  coverage: %s %.2f candle %d in %d drawn %d\n", nm0, x, i, (int)in, (int)cov); } }
                    if (runs > 1) ++multi; } } }
        std::printf("coverage: %d candle x level pairs, %d mismatches, %d levels drawn in 2+ pieces\n", cand, bad, multi);
        chk(cand > 300 && bad == 0, "two-way: in play <=> under the line (run ends, comes back, last run)"); chk(multi >= 5, "levels that come back (2+ pieces) are in the data"); }
    {   // (review S1) scrolled back (the last candle off the view) and zoomed out: no sweep tick without its line
        auto lone = [&](const swc::View& vv) { const std::vector<swc::Prim> P = swc::keyLevelLayout(T, vv, 0.25); int n0 = 0;
            for (const swc::Prim& p : P) { if (p.k != 2 || p.x0 != p.x1 || !klCol(p.col)) continue; bool end = false;
                for (const swc::Prim& q : P) if (q.k == 2 && q.y0 == q.y1 && q.x1 == p.x0 && q.y0 == p.y0 + 4 && klCol(q.col)) end = true; if (!end) ++n0; } return n0; };
        swc::View vs = v; vs.lastX = (int)v.X(50); chk(lone(vs) == 0, "scrolled back: no lone sweep ticks");
        swc::View vz = v; vz.bw = 1; vz.X = [](int j) { return 10.0 + j; }; vz.lastX = 10 + n; chk(lone(vz) == 0, "1 pixel a candle: no lone sweep ticks"); }
    {   // (review L1) no look-ahead: a wide candle whose OWN range would put the level in reach is still out of play (ATR through the candle before)
        swc::Engine Q; Q.htfMode = true; Q.setMarket("ES", 0.25, 10800); for (int i = 0; i < 20; ++i) { swc::Bar b; b.t = civ(2026, 12, 1, 2, 0) + i * 10800LL; b.o = 100; b.h = 110; b.l = 100; b.c = 105; b.v = 1;
            if (i == 19) { b.h = 111; b.l = 0; } Q.addBar(b); }
        const std::vector<double> a = swc::wilderAtr(Q, 14); chk(a[19] > 15 && std::fabs(a[18] - 10) < 1e-9, "candle 19's own range lifts its ATR");
        chk(!swc::klInPlay(Q, a, 19, 125, true), "a high 14 above candle 19: out (1 ATR through candle 18 = 10), not in by its own range");
        chk(!swc::klInPlay(Q, a, 14, 999, true) && swc::klInPlay(Q, a, 13, 999, true), "ATR from candle 13 on is used at candle 14; candle 13 (no ATR before it) as before"); }
    { swc::View v3 = v; v3.htf = false; chk(swc::keyLevelLayout(T, v3, 0.25).empty(), "3-minute chart: still no key-level lines"); }
    std::printf("%s: %d checks, %d failed\n", nf ? "FAILED" : "ALL PASS", np + nf, nf); return nf ? 1 : 0;
}
