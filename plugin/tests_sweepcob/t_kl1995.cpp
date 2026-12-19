// t_kl1995.cpp - Price Wave 1.99.5 (Rassul 2026-12-15 15:40 CT "remove levels that are not in play", 15:42 "Within 1 ATR of price", 15:43 "go";
// key-levels-in-play mockup v1.0): the 3-hour key-level lines only on candles within 1 ATR(14) of the candle's high / low; labels only in play
// at the last candle. (2.7.4, Rassul 2026-12-18 08:15 CT "only display when they are being swept because they are in play then") a level is drawn
// only where a candle sweeps it: the sweep candle and the 2 before it, the sweep tick at its end; labels only while being swept (the last 2
// candles). Data: his ES 3-hour chart Dec 1 - Dec 15 4 PM (ChartView export, bar END stamps).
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
    chk(std::string(swc::VERSION) == "2.12.7", "version 1.99.5"); chk(swc::KL_REACH_ATR == 1.0, "reach = 1 ATR");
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
        // (2.7.4) the segment ends on a candle that traded through the level and spans at most 3 candles
        int iEnd = -1; for (int i = 0; i < n; ++i) if ((int)std::lround(v.X(i)) == p.x1) iEnd = i;
        if (iEnd < 0) { ++bad; std::printf("  line not ending on a candle: %.1f\n", lv); continue; }
        if (p.x0 < (int)std::lround(v.X(iEnd - 2) - 6) - 1) { ++bad; std::printf("  line longer than 3 candles at %.1f\n", lv); } }
    std::printf("segments %d ticks %d labels %d\n", segs, ticks, labs);
    chk(segs >= 10, "swept key levels drawn"); chk(bad == 0, "(2.7.4) every line ends on a candle and spans at most 3 candles (the walk below checks it is the sweep candle)");
    chk(pwhLate == 0, "PWH 7368 (never swept) not drawn");
    chk(ticks >= 5 && orphan == 0, "sweep ticks kept, each at the end of its line");
    chk(labs == 2, "Dec 15 4 PM: ONL 7007 and PWL 6990.50 being swept by the last candles: labelled (the walk below checks every cut)");
    {   // klInPlay: no ATR yet = as before; a high level 1 ATR above the high = in play, 1 tick more = out
        swc::Engine Q; Q.htfMode = true; Q.setMarket("ES", 0.25, 10800); for (int i = 0; i < 20; ++i) { swc::Bar b; b.t = civ(2026, 12, 1, 2, 0) + i * 10800LL; b.o = 100; b.h = 110; b.l = 100; b.c = 105; b.v = 1; Q.addBar(b); }
        const std::vector<double> a = swc::wilderAtr(Q, 14); chk(std::fabs(a[18] - 10) < 1e-9, "ATR 10");
        chk(swc::klInPlay(Q, a, 3, 999, true), "first candles (no ATR): in play");
        chk(swc::klInPlay(Q, a, 19, 120, true) && !swc::klInPlay(Q, a, 19, 120.25, true), "high level: 1 ATR above the high in play, a tick more not");
        chk(swc::klInPlay(Q, a, 19, 90, false) && !swc::klInPlay(Q, a, 19, 89.75, false), "low level: 1 ATR below the low in play, a tick more not");
        chk(!swc::klInPlay(Q, a, 20, 100, true) && !swc::klInPlay(Q, a, -1, 100, true), "out of range candle: no"); }
    {   // (review S2) TWO-WAY coverage on a view where y = the price in ticks: every in-play candle of a level is under its line, every
        // out-of-play one is not; ATR(14) re-computed here, through the candle before (4 cut-off times, his ES 3-hour Dec 1 - 15)
        const long long cuts[] = { civ(2026, 12, 3, 14, 0), civ(2026, 12, 8, 14, 0), civ(2026, 12, 8, 11, 0), civ(2026, 12, 9, 11, 0), civ(2026, 12, 10, 11, 0), civ(2026, 12, 11, 20, 0), civ(2026, 12, 14, 14, 0), civ(2026, 12, 15, 11, 0), civ(2026, 12, 15, 16, 0) }; int cand = 0, bad = 0, multi = 0, labCut = 0, labOkAll = 0, labBad = 0;
        static const char* const NM[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PDH", "PDL", "PWH", "PWL" };
        for (long long cut : cuts) { const swc::Engine E0 = load(cut); const swc::Engine Tc = swc::liveView(E0, nullptr); const int nc = (int)Tc.B.size();
            std::vector<double> A(nc, 0.0); { double s0 = 0, c0 = 0; for (int j = 0; j < nc; ++j) { const swc::Bar& b = Tc.B[(size_t)j]; double tr = b.h - b.l;
                if (j) tr = std::max(tr, std::max(std::fabs(b.h - Tc.B[(size_t)j - 1].c), std::fabs(b.l - Tc.B[(size_t)j - 1].c)));
                if (j < 14) { s0 += tr; if (j == 13) c0 = s0 / 14; } else c0 = (c0 * 13 + tr) / 14; A[(size_t)j] = j >= 13 ? c0 : 0; } }
            const int bw = 12; swc::View vc; vc.l = 0; vc.t = -100000000; vc.r = 100000; vc.b = 100000000; vc.first = 0; vc.last = nc - 1; vc.bw = bw; vc.htf = true;
            vc.X = [bw](int j) { return (double)(j * bw + bw / 2); }; vc.Y = [](double p) { return (double)std::lround(p * 4); }; vc.textW = [](const std::string& t) { return (int)t.size() * 7; };
            vc.lastX = (int)vc.X(nc - 1) + bw / 2 + 1;
            std::map<int, std::vector<std::pair<int, int> > > seg; for (const swc::Prim& p : swc::keyLevelLayout(Tc, vc, 0.25)) if (p.k == 2 && p.y0 == p.y1 && klCol(p.col)) seg[p.y0].push_back(std::make_pair(p.x0, p.x1));
            const long long om = Tc.openMin >= 0 ? (long long)Tc.openMin * 60 : 8 * 3600 + 1800; std::vector<std::string> wantLab; int gotLab = 0, labOk = 0;
            for (const auto& kv : Tc.L) { int a = -1, z = -1; for (int i = 0; i < nc; ++i) if (Tc.cls[(size_t)i].sess == kv.first) { if (a < 0) a = i; z = i; } if (a < 0) continue;
                for (const char* nm0 : NM) { const auto it = kv.second.find(nm0); if (it == kv.second.end() || !std::isfinite(it->second)) continue; const std::string nm = nm0; const double x = it->second;
                    const bool hi = nm.back() == 'H' || nm.back() == 'I'; const int fam = nm.compare(0, 2, "ON") == 0 ? 0 : nm.compare(0, 3, "Lon") == 0 ? 1 : nm.compare(0, 4, "Asia") == 0 ? 2 : 3; int s0 = a;
                    if (fam == 2) { s0 = -1; for (int i = a; i <= z; ++i) { const long long st = (Tc.B[(size_t)i].t - Tc.perSec) % 86400; if (st >= 7200 && st < 17 * 3600) { s0 = i; break; } } }
                    if (fam <= 1) { s0 = -1; for (int i = a; i <= z; ++i) { const long long en = Tc.B[(size_t)i].t % 86400; if (en > om && en < 17 * 3600) { s0 = i; break; } } }
                    if (s0 < 0) continue; int sw = -1; for (int i = s0; i <= z; ++i) if (hi ? Tc.B[(size_t)i].h > x + 0.0625 : Tc.B[(size_t)i].l < x - 0.0625) { sw = i; break; }
                    const std::vector<std::pair<int, int> >& Sg = seg[(int)std::lround(x * 4)]; bool drawn = false;
                    for (const auto& q : Sg) if (sw >= 0 && q.second == (int)vc.X(sw) && q.first == (int)vc.X(std::max(s0, sw - 2)) - bw / 2) drawn = true;
                    ++cand; if (drawn != (sw >= 0)) { ++bad; if (bad < 5) std::printf("  sweep line: %s %.2f sw %d drawn %d\n", nm0, x, sw, (int)drawn); }
                    if (sw >= 0) ++multi;
                    if (kv.first == Tc.cls[(size_t)nc - 1].sess && sw >= nc - 2) wantLab.push_back(nm0);
                    } }
            for (const swc::Prim& p : swc::keyLevelLayout(Tc, vc, 0.25)) if (p.k == 1) { ++gotLab; for (const std::string& w : wantLab) if (p.s.find(w.substr(0, 2)) != std::string::npos || p.s.find(w.size() > 4 ? (w.compare(0, 4, "Asia") == 0 ? (w.back() == 'I' ? "AHI" : "ALO") : (w.back() == 'I' ? "LHI" : "LLO")) : w.c_str()) != std::string::npos) { ++labOk; break; } }
            labCut += gotLab; labOkAll += labOk; if (wantLab.empty() != (gotLab == 0) || labOk != gotLab) { ++labBad; std::printf("  labels at cut %lld: want %zu got %d ok %d\n", cut, wantLab.size(), gotLab, labOk); } }
        std::printf("coverage: %d candle x level pairs, %d mismatches, %d levels drawn in 2+ pieces\n", cand, bad, multi);
        std::printf("labels: %d at the cuts, %d matched\n", labCut, labOkAll);
        chk(cand > 40 && bad == 0, "(2.7.4) two-way: a swept level <=> its 3-candle line ending on the sweep candle; an unswept level is not drawn"); chk(multi >= 10, "swept levels are in the data");
        chk(labBad == 0, "(2.7.4) labels only for current-session levels swept by the last 2 candles"); }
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
