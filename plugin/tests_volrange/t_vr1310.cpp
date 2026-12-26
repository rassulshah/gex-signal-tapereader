// t_vr1310.cpp - RangeRLogic 1.5.0 (Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for
// bullish and vice versa."): the R's 6th condition, the close past the candle's own volume POC, is on again. Made-up candles through the Range pane's
// engine (vrr::Engine): green - an R with the close one tick above its POC, none at / under it, an R when the POC is not known (NAN); red the mirror; a
// candle refused by its POC does not use up the pivot. Then on real candles (ES / HG Dec 11): the Range pane and Price Wave decide the same R's from the
// same POCs, every R closes past its POC, each candle's POC is asked at most once per engine, and an R decided without a POC stays when the POC loads later.
// Build: g++ -std=c++17 -w -I.. t_vr1310.cpp -o t && ./t   (run from tests_volrange)
// (2026-12-26, RangeRLogic 1.6.0) this file tests the 1.5.0 R; the rule in use now (demand / supply on a pullback) is tested by t_vr1330.cpp
#ifndef RGR_DS
#define RGR_DS false
#endif
#include "../VolRangeLogic.h"
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
static int np = 0, nf = 0;
static void C(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<vrr::Bar> load(const char* f) {
    std::vector<vrr::Bar> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; vrr::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); }
    return B;
}
// a 10-candle fall, then the pivot candle (the low) and candles after it; d = -1 mirrors every price around 200 (a rise into a high)
static const double T = 0.25;
static vrr::Bar mk(int d, long long t, double o, double h, double l, double c) {
    vrr::Bar b; b.t = t; b.v = 100; auto m = [d](double p) { return d > 0 ? p : 200 - p; }; b.o = m(o); b.c = m(c); b.h = d > 0 ? h : m(l); b.l = d > 0 ? l : m(h); return b; }
static std::vector<vrr::Bar> made(int d) {
    std::vector<vrr::Bar> B; long long t = 1797465600; double p = 110;
    for (int i = 0; i < 10; ++i, p -= 1) B.push_back(mk(d, t += 180, p, p + 0.5, p - 2.5, p - 1));   // none closes under the prior low (no R); the last one: 101 -> 100, low 98.5
    B.push_back(mk(d, t += 180, 100, 100.25, 97.5, 99));          // 10: the pivot candle (down), high 100.25
    B.push_back(mk(d, t += 180, 99, 101, 98.75, 100.75));         // 11: green, closes above the prior high 100.25 - the first candidate
    B.push_back(mk(d, t += 180, 100.25, 102, 99.25, 101.5));      // 12: green, closes above 101 - the second candidate
    return B;
}
static vrr::Engine run(const std::vector<vrr::Bar>& B, const std::map<int, double>& poc, std::map<int, int>* asks) {
    vrr::Engine E; E.mode = vrr::RANGE; E.tick = T; E.spb = 180; E.mkt = "ES"; E.hlOn = true;
    E.cpocAt = [&poc, asks](int j) -> double { if (asks) ++(*asks)[j]; const auto it = poc.find(j); return it == poc.end() ? NAN : it->second; };
    for (const vrr::Bar& b : B) E.addBar(b, b.t);
    E.cpocAt = nullptr; return E;
}
static std::vector<int> rs(const vrr::Engine& E) { std::vector<int> r; for (size_t i = 0; i < E.rv.size(); ++i) if (E.rv[i]) r.push_back((int)i * E.rv[i]); return r; }
static std::string txt(const std::vector<int>& r) { std::string s; for (int x : r) s += std::to_string(x) + " "; return s.empty() ? "none" : s; }

int main() {
    C(std::string(rgr::VERSION) == "1.7.0" && rgr::POC_ON && !rgr::EXPANSION_ON, "RangeRLogic 1.5.0: the POC check on, no expansion");
    // the check itself (whole ticks; IRT's POC is a float)
    C(rgr::closePastPoc(100.25, 100, 1, T) && !rgr::closePastPoc(100, 100, 1, T) && !rgr::closePastPoc(99.75, 100, 1, T) && rgr::closePastPoc(99.75, 100, -1, T) && !rgr::closePastPoc(100, 100, -1, T) && !rgr::closePastPoc(100.25, 100, -1, T)
        && rgr::closePastPoc(100, NAN, 1, T) && rgr::closePastPoc(100, NAN, -1, T) && rgr::closePastPoc(4143.4, (float)4143.3, 1, 0.1) && !rgr::closePastPoc(4143.4, (float)4143.4, 1, 0.1) && !rgr::closePastPoc(4143.4, (float)4143.4, -1, 0.1),
        "closePastPoc: one whole tick past; equal = no; a POC not known = passes; a float POC equal to the close is equal");
    for (int d : { 1, -1 }) { const std::string tag = d > 0 ? "green: " : "red: ", ab = d > 0 ? "above" : "under", un = d > 0 ? "under" : "above";
        const std::vector<vrr::Bar> B = made(d); const double c11 = B[11].c, c12 = B[12].c;
        auto go = [&](double p11, double p12, std::map<int, int>* a) { std::map<int, double> P; P[11] = p11; P[12] = p12; return rs(run(B, P, a)); };
        const std::vector<int> r11{ 11 * d }, r12{ 12 * d }, none;
        std::map<int, int> asks;
        const auto a = go(c11 - d * T, NAN, &asks); C(a == r11, tag + "the close one tick " + ab + " its POC: R on that candle (" + txt(a) + ")");
        C(asks.size() == 1 && asks[11] == 1, tag + "the POC asked once, only for the candle that passed the other rules");
        const auto b = go(c11, c12, nullptr); C(b == none, tag + "the close equal to its POC: no R (" + txt(b) + ")");
        const auto c = go(c11 + d * T, c12 + d * T, nullptr); C(c == none, tag + "the close " + un + " its POC: no R (" + txt(c) + ")");
        const auto e = go(NAN, NAN, nullptr); C(e == r11, tag + "the POC not known (NAN): the check is skipped, R (" + txt(e) + ")");
        asks.clear(); const auto f = go(c11, c12 - d * T, &asks); C(f == r12 && asks.size() == 2 && asks[11] == 1 && asks[12] == 1, tag + "a candle refused by its POC does not use up the pivot: the next good candle gets the R (" + txt(f) + ")");
        std::vector<vrr::Bar> B2 = B; B2.push_back(mk(d, B.back().t + 180, 101.25, 103, 99.25, 102.75)); std::map<int, double> P2; P2[11] = c11 - d * T; P2[12] = c12 - d * T; P2[13] = B2[13].c - d * T;
        const auto g = rs(run(B2, P2, nullptr)); C(g == r11, tag + "one R per pivot still (" + txt(g) + ")"); }
    // real candles: a made-up POC per candle (a third of the candles at the low, the middle, the close) - the Range pane = Price Wave
    struct Fx { const char* f; const char* m; double tick; } fx[] = { { "es_1211.txt", "ES", 0.25 }, { "hg_1211.txt", "HG", 0.0005 } };
    for (const Fx& x : fx) { const std::vector<vrr::Bar> B = load(x.f); const std::string tag = std::string(x.m) + " (" + std::to_string(B.size()) + " candles): ";
        auto poc = [&](int j) { const vrr::Bar& b = B[(size_t)j]; return j % 3 == 0 ? b.l : j % 3 == 1 ? std::round((b.h + b.l) / 2 / x.tick) * x.tick : b.c; };
        std::map<int, int> aV, aS; bool loaded = true;
        auto rangeE = [&](int sw) { vrr::Engine E; E.mode = vrr::RANGE; E.tick = x.tick; E.spb = 180; E.mkt = x.m; E.hlOn = true; E.cpocAt = [&](int j) { ++aV[j]; return loaded ? poc(j) : NAN; };
            for (size_t i = 0; i < B.size(); ++i) { if ((int)i == sw) loaded = true; E.addBar(B[i], B[i].t); } E.cpocAt = nullptr; return E; };
        const vrr::Engine E = rangeE(-1);
        swc::Engine S; S.setMarket(x.m, x.tick, 180); S.cpocAt = [&](int j) { ++aS[j]; return poc(j); };
        for (const vrr::Bar& b : B) { swc::Bar q; q.t = b.t; q.o = b.o; q.h = b.h; q.l = b.l; q.c = b.c; q.v = b.v; S.addBar(q); }
        const int asked = (int)aS.size(); bool once = !aV.empty(); for (const auto& k : aV) if (k.second != 1) once = false; for (const auto& k : aS) if (k.second != 1) once = false;
        const swc::Engine V = swc::liveView(S, nullptr);
        bool viewQuiet = (int)aS.size() == asked; for (const auto& k : aS) if (k.second != 1) viewQuiet = false;
        int n = 0, bad = 0; for (size_t i = 0; i < E.rv.size(); ++i) if (E.rv[i]) { ++n; const long long ct = std::llround(B[i].c / x.tick), pt = std::llround(poc((int)i) / x.tick); if (!(E.rv[i] > 0 ? ct > pt : ct < pt)) ++bad; }
        C(n > 0 && E.rv == S.rr.rv, tag + "the Range pane and Price Wave decide the same " + std::to_string(n) + " R's from the same POCs");
        C(bad == 0, tag + "every R closes past its own POC");
        C(once && viewQuiet, tag + "each candidate candle's POC asked exactly once per engine (" + std::to_string(asked) + " candles); the closed-candle live view asks none");
        int bs = 0, off = 0; for (const swc::Wave& w : V.W) if (w.rev >= 0) { ++bs; if (E.rAt(w.rev) != -w.dir) ++off; }
        C(off == 0, tag + "every Price Wave Buy / Sell (" + std::to_string(bs) + ") is a Range pane R of the same colour");
        // the volume at price loads later: the R's already decided without a POC stay (decided once); a run on any prefix = the start of the full run
        loaded = false; const vrr::Engine N = rangeE(-1), L = ([&] { loaded = false; return rangeE((int)B.size() / 2); })(); bool keep = true; for (size_t i = 0; i < B.size() / 2; ++i) if (L.rv[i] != N.rv[i]) keep = false;
        C(keep, tag + "R's decided while the POCs were not loaded do not change when they load later");
        bool pre = true; for (size_t m = 20; m < B.size(); m += 20) { loaded = true; vrr::Engine P; P.mode = vrr::RANGE; P.tick = x.tick; P.spb = 180; P.mkt = x.m; P.hlOn = true; P.cpocAt = [&](int j) { return poc(j); }; for (size_t i = 0; i < m; ++i) P.addBar(B[i], B[i].t); for (size_t i = 0; i < m; ++i) if (P.rv[i] != E.rv[i]) pre = false; }
        C(pre, tag + "no repaint: every prefix run gives the full run's R's"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
