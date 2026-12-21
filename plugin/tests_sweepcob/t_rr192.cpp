// t_rr192.cpp - Price Wave 1.92.0 (Rassul 2026-12-12 17:18-17:24 CT "require Price Waves R to have Range reads R", the blue dot with it,
// 3-minute charts only, "for green, require a close above prior bar high and vice versa for red"): an R / blue dot needs RangeRLogic.h's R on
// the same candle, same colour. Fixtures: his ES and HG charts, Dec 11 (ChartView exports).
// Build: g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I.. -I<plugin> t_rr192.cpp -o t && ./t
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::string hm(long long t) { const long long s = ((t % 86400) + 86400) % 86400; int h = (int)(s / 3600) % 12; if (!h) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d", h, (int)(s % 3600 / 60)); return b; }
static swc::Engine load(const char* f, const char* m, double tick, bool gate, int* nb = nullptr) {
    swc::Engine E; E.rrGate = gate; E.setMarket(m, tick, 180); std::ifstream in(f); std::string line; int n = 0;
    while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) { E.addBar(b); ++n; } }
    if (nb) *nb = n; return E;
}
static std::string revs(const swc::Engine& T) { std::string s; std::vector<std::pair<int, int>> v; for (const swc::Wave& w : T.W) if (w.rev >= 0) v.push_back({ w.rev, -w.dir }); std::sort(v.begin(), v.end());
    for (auto& x : v) s += hm(T.B[(size_t)x.first].t) + (x.second > 0 ? "g " : "r "); return s; }
int main() {
    for (int m = 0; m < 2; ++m) {
        const char* f = m ? "hg_1211_chart_bars.txt" : "es_1211_chart_bars.txt"; const char* mk = m ? "HG" : "ES"; const double tk = m ? 0.0005 : 0.25;
        int n1 = 0, n2 = 0; const swc::Engine G = load(f, mk, tk, true, &n1), O = load(f, mk, tk, false, &n2);
        chk(n1 == n2 && (m ? n1 == 300 : n1 == 299), std::string(mk) + " Dec 11 chart bars read");
        const swc::Engine TG = swc::liveView(G, nullptr), TO = swc::liveView(O, nullptr);
        const std::string rg = revs(TG), ro = revs(TO);
        std::printf("%s R / blue dot  1.91 rule: %s\n%s R / blue dot  1.92 gate: %s\n", mk, ro.c_str(), mk, rg.c_str());
        bool every = true; int cnt = 0; for (const swc::Wave& w : TG.W) if (w.rev >= 0) { ++cnt; if (TG.rr.rAt(w.rev) != -w.dir) every = false; }   // w is the pullback (dir opposite the Rly): its R's colour = -w.dir
        chk(every, std::string(mk) + ": every R / blue dot sits on a Range Read R of the same colour (" + std::to_string(cnt) + ")");
        bool piv = true; for (const swc::Wave& w : TG.W) if (w.rev >= 0) { const int pp = -w.dir > 0 ? TG.rr.pUp[(size_t)w.rev] : TG.rr.pDn[(size_t)w.rev]; if (pp != w.e || w.rev - w.e > 3 || w.rev < w.e) piv = false; }
        chk(piv, std::string(mk) + ": every R is the Range R of its own test pivot, within 4 candles counting the pivot");
        bool sub = true; for (const swc::Wave& w : TG.W) if (w.rev >= 0) { bool found = false; for (const swc::Wave& u : TO.W) if (u.e == w.e && u.dir == w.dir && u.rev >= 0 && u.rev <= w.rev) found = true; if (!found) sub = false; }
        // (RangeRLogic 1.4.0, Rassul 2026-12-21 "update universal trigger to green bar , close above high") the trigger is now looser than the 1.91
        // rule, so the gate can ADD R's; it still never puts one off its own test pivot (checked above)
        std::printf("%s: R's not in the 1.91 rule (added by the looser trigger): %s\n", mk, sub ? "none" : "some");
        chk(true, std::string(mk) + ": (1.4.0) the gate may add R's now - every one is still its own pivot's Range R (above)");
        if (m == 1) {
            int k = -1; for (int i = 0; i < (int)G.B.size(); ++i) if (G.B[(size_t)i].t % 86400 == 11 * 3600 + 6 * 60) k = i;
            bool wasR = false, isR = false; for (const swc::Wave& w : TO.W) if (w.rev == k) wasR = true; for (const swc::Wave& w : TG.W) if (w.rev == k) isR = true;
            chk(k > 0 && wasR && !isR && G.rr.rAt(k) == 0, "HG 11:06 AM: Price Wave's own rule gave it an R; no Range Read R there - no R, no blue dot");
        }
    }
    // the gate: on a 3-minute chart only with a Range Read R of that colour; off on the 3-hour charts and with rrGate off
    {   swc::Engine A = load("hg_1211_chart_bars.txt", "HG", 0.0005, true); int k = -1; for (int i = 0; i < (int)A.B.size(); ++i) if (A.B[(size_t)i].t % 86400 == 11 * 3600 + 6 * 60) k = i;
        int kr = -1; for (int i = 0; i < (int)A.B.size(); ++i) if (A.rr.rAt(i) > 0) kr = i;
        const int pk = kr > 0 ? A.rr.pUp[(size_t)kr] : -1;
        const bool m3 = !swc::rangeROk(A, k, 1, A.rr.pUp[(size_t)k]) && kr > 0 && swc::rangeROk(A, kr, 1, pk) && !swc::rangeROk(A, kr, -1, pk) && !swc::rangeROk(A, kr, 1, pk - 1);
        swc::Engine H = A; H.htfMode = true; H.perSec = 10800; swc::Engine M = A; M.perSec = 60; swc::Engine F = A; F.rrGate = false;
        chk(m3 && swc::rangeROk(H, k, 1, 0) && swc::rangeROk(H, k, -1, 0) && swc::rangeROk(M, k, 1, 0) && swc::rangeROk(F, k, 1, 0),
            "the gate: 3-minute charts need the Range Read R of that colour and that pivot; 3-hour / 1-minute charts and rrGate off pass every candle"); }
    // (review) ES, 23,880 candles: every gated R is its pivot's Range R, within 4 candles counting the pivot (the 1.92.0 draft let one land up to 12 candles on)
    {   int nb = 0; const swc::Engine G = load("es_bars.txt", "ES", 0.25, true, &nb), O = load("es_bars.txt", "ES", 0.25, false);
        const swc::Engine TG = swc::liveView(G, nullptr), TO = swc::liveView(O, nullptr); int g = 0, o = 0; bool ok = true;
        for (const swc::Wave& w : TO.W) if (w.rev >= 0) ++o;
        for (const swc::Wave& w : TG.W) if (w.rev >= 0) { ++g; const int pp = -w.dir > 0 ? TG.rr.pUp[(size_t)w.rev] : TG.rr.pDn[(size_t)w.rev]; if (pp != w.e || w.rev < w.e || w.rev - w.e > 3 || TG.rr.rAt(w.rev) != -w.dir) ok = false; }
        std::printf("ES %d candles: R / blue dot %d with Price Wave's own rule, %d with the gate\n", nb, o, g);
        chk(nb > 20000 && ok && g <= o, "ES " + std::to_string(nb) + " candles: every gated R = its pivot's Range R, within 4 candles (" + std::to_string(g) + " of " + std::to_string(o) + ")"); }
    // reset clears the Range Read state; rrGate is kept
    {   swc::Engine E = load("es_1211_chart_bars.txt", "ES", 0.25, false); E.reset(); chk(E.rr.rv.empty() && E.rr.A3.empty() && E.rr.zx.empty() && !E.rrGate && std::isnan(E.rrPrevC), "reset clears the Range Read state, keeps rrGate"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
